/* The Chinese system font library: a GB18030 code's glyph from the console's
 * font ROM (rom2:GB18030 and rom2:FNTHANCH), 24 x 24 at 1 bit per pixel, given
 * as it is or drawn with an outline at 32 x 28 and 4 bits per pixel, and kept
 * in memory or in a least-recently-used cache on a red-black tree.  Only this
 * build links it, between libsndn2 and libm, and the game calls one function
 * of it, fontRomCheck, from boot.  Nothing on the disc names the library, its
 * files or its functions: every name here is derived. */
#include <eekernel.h>
#include <sifdev.h>
#include <sifrpc.h>
#include <string.h>
#include "fontlib.h"

/* the file names are stored XORed with this string */
static const char key[] = "Copyright (C) 2003 Sony Computer Entertainment Inc. "; /* derived name */

/* rom0:ROMVER */
static const unsigned char romverName[12] /* derived name */ = {49, 0,  29, 73,  72,  59,
                                                                40, 37, 34, 101, 122, 67};

/* rom0:ADDROM2 */
static const unsigned char addrom2Name[13] /* derived name */ = {49, 0,  29,  73,  72,  40, 35,
                                                                 44, 38, 111, 101, 113, 41};

/* host2:/usr/local/sce/data/font/GB18030 */
static const unsigned char hostGB18030[38] /* derived name */ = {
    43, 0,  3,  13, 64, 83, 72, 29, 7,  82, 7, 47, 70, 67, 83,  92, 31, 64, 67,
    54, 64, 10, 24, 84, 34, 64, 11, 31, 27, 0, 74, 53, 98, 116, 86, 68, 86, 66};

/* rom2:GB18030 */
static const unsigned char romGB18030[12] /* derived name */ = {49, 0,  29, 75, 72, 46,
                                                                37, 89, 76, 16, 27, 115};

/* host2:/usr/local/sce/data/font/FNTHANCH */
static const unsigned char hostFNTHANCH[39] /* derived name */ = {
    43, 0,  3,  13, 64, 83, 72, 29, 7,  82, 7,  47, 70,  67, 83, 92, 31, 64, 67, 54,
    64, 10, 24, 84, 34, 64, 11, 31, 27, 0,  74, 52, 110, 17, 38, 53, 43, 49, 60};

/* rom2:FNTHANCH */
static const unsigned char romFNTHANCH[13] /* derived name */ = {49, 0,  29, 75,  72, 47, 41,
                                                                 60, 60, 97, 102, 0,  97};

/* the glyphs of each class in GB18030, in file order: GBK/1, GBK/2, GBK/3, GBK/4, the four-byte
   ideographs and GBK/5.  Class n is bit n of a class mask; bit 6 is the 96 ASCII glyphs, which
   are FNTHANCH.  A glyph index counts through the classes in that order: 28591 glyphs in
   GB18030, then FNTHANCH's up to 28687 */
static unsigned int classNum[7] = {846, 6768, 6080, 8160, 6530, 207, 0}; /* derived name */

/* the files fontFileOpen holds open, -1 for none */
static int fdGB18030 = -1; /* derived name */

static int fdFNTHANCH = -1; /* derived name */

static char romver[16] = {0}; /* derived name */ /* rom0:ROMVER, read once */

/* glyphs found in the cache and glyphs read into it */
static long cacheHit; /* derived name */

static long cacheMiss; /* derived name */

long fontCacheHitGet(void) /* derived name */
{
    return cacheHit;
}

long fontCacheMissGet(void) /* derived name */
{
    return cacheMiss;
}

void fontCacheCountClear(void) /* derived name */
{
    cacheHit = cacheMiss = 0;
}

/* the glyph cache; an expanded font has glyphExpand's work area, three planes of 448 bytes,
   before it */
static inline unsigned char *fontCacheTop(FONT *font) /* derived name */
{
    if (font->format == 0)
        return font->cache;
    return font->cache + 1344;
}

/* bit 0: a glyph can be read from both font files; bit 1: a TOOL console */
int fontRomCheck(void) /* derived name */
{
    char path[48];
    char head0[16];
    char head1[16];
    int dev, fd0, fd1, ok0, ok1;

    dev = isRomverT();
    fontPathGB18030(path);
    fd0 = sceOpen(path, 1);
    ok0 = fd0 >= 0;
    if (ok0 && sceLseek(fd0, 72, 0) < 0)
        ok0 = 0;
    if (ok0 && sceRead(fd0, head0, 16) < 0)
        ok0 = 0;
    if (ok0)
        sceClose(fd0);
    fontPathFNTHANCH(path);
    fd1 = sceOpen(path, 1);
    ok1 = fd1 >= 0;
    if (ok1 && sceLseek(fd1, 72, 0) < 0)
        ok1 = 0;
    if (ok1 && sceRead(fd1, head1, 16) < 0)
        ok1 = 0;
    if (ok1)
        sceClose(fd1);
    return (ok0 & ok1) | (dev << 1);
}

void fontFileOpen(void) /* derived name */
{
    char path[48];

    fontPathGB18030(path);
    fdGB18030 = sceOpen(path, 1);
    fontPathWipe(path);
    fontPathFNTHANCH(path);
    fdFNTHANCH = sceOpen(path, 1);
    fontPathWipe(path);
}

void fontFileClose(void) /* derived name */
{
    sceClose(fdGB18030);
    sceClose(fdFNTHANCH);
}

int fontOpenGB18030(void) /* derived name */
{
    char path[48];
    int fd;

    if (fdGB18030 > 0) {
        sceLseek(fdGB18030, 0, 0);
        return fdGB18030;
    }
    fontPathGB18030(path);
    fd = sceOpen(path, 1);
    fontPathWipe(path);
    return fd;
}

int fontOpenFNTHANCH(void) /* derived name */
{
    char path[48];
    int fd;

    if (fdFNTHANCH > 0) {
        sceLseek(fdFNTHANCH, 0, 0);
        return fdFNTHANCH;
    }
    fontPathFNTHANCH(path);
    fd = sceOpen(path, 1);
    fontPathWipe(path);
    return fd;
}

int fontCloseGB18030(int fd) /* derived name */
{
    if (fdGB18030 != fd)
        return sceClose(fd);
    return 0;
}

int fontCloseFNTHANCH(int fd) /* derived name */
{
    if (fdFNTHANCH != fd)
        return sceClose(fd);
    return 0;
}

int fontCloseAny(int fd) /* derived name */
{
    if (fdGB18030 != fd && fdFNTHANCH != fd)
        return sceClose(fd);
    return 0;
}

/* the ROM version's region letter is T, a TOOL console.  On any other the first call loads
   rom0:ADDROM2, the driver of rom2: */
int isRomverT(void) /* derived name */
{
    if (romver[0] == 0) {
        char path[16];
        unsigned int i;
        int fd;

        for (i = 0; i < sizeof(romverName); i++)
            path[i] = romverName[i] ^ key[i];
        fd = sceOpen(path, 1);
        if (fd >= 0) {
            sceRead(fd, romver, 14);
            sceClose(fd);
        }
        if (romver[4] != 'T') {
            int retry = 0;

            for (i = 0; i < sizeof(addrom2Name); i++)
                path[i] = addrom2Name[i] ^ key[i];
            while (retry < 256) {
                if (sceSifLoadModule(path, 0, 0) >= 0)
                    break;
                retry++;
            }
        }
        for (i = 0; i < sizeof(path); i++)
            path[i] = 0;
    }
    return romver[4] == 'T';
}

/* a character code to its glyph index, -1 for a code outside the font */
int fontCodeToIndex(unsigned int code) /* derived name */
{
    int index = -1;

    if (code >= 0x80 && code < 0x8140)
        return -1;
    if (code >= 0x20 && code <= 0x7f)
        index = asciiToIndex(code);
    else if (code >= 0x81308130 && code <= 0xfe39fe39)
        index = gb4ToIndex(code);
    else if (code >= 0x8140 && code <= 0xa0fe)
        index = gbk3ToIndex(code);
    else if (code >= 0xa140 && code <= 0xa9fe)
        index = gbk1ToIndex(code);
    else if (code >= 0xaa40 && code <= 0xfefe)
        index = gbk2ToIndex(code);
    return index;
}

/* read the classes in mask, expanded, to buf; the bytes written or an error */
int fontLoadExpanded(unsigned char *buf, int mask, int format, /* derived name */
                     unsigned char *work)
{
    GLYPH raw;
    char path[48]; /* unused: the open functions build the path */
    int fd, i, j, ret, size;
    int bit;
    int num = 0;

    fd = fontOpenGB18030();
    if (fd < 0)
        return fd;
    for (i = 0, bit = 1; i < 6; i++, bit <<= 1) {
        size = classNum[i] * 72;
        if (mask & bit) {
            for (j = 0; j < classNum[i]; j++) {
                ret = sceRead(fd, &raw, 72);
                if (ret < 0) {
                    fontCloseGB18030(fd);
                    return ret;
                }
                fontConvert(buf + num * 448, 1, &raw, work);
                num++;
            }
        } else {
            ret = sceLseek(fd, size, 1);
            if (ret < 0) {
                fontCloseGB18030(fd);
                return ret;
            }
        }
    }
    ret = fontCloseGB18030(fd);
    if (ret < 0)
        return ret;
    fd = fontOpenFNTHANCH();
    if (fd < 0)
        return fd;
    if (mask & 64) {
        for (j = 0; j < 96; j++) {
            ret = sceRead(fd, &raw, 72);
            if (ret < 0) {
                fontCloseFNTHANCH(fd);
                return ret;
            }
            fontConvert(buf + num * 448, 1, &raw, work);
            num++;
        }
    }
    ret = fontCloseFNTHANCH(fd);
    if (ret < 0)
        return ret;
    return num * 448;
}

/* read the classes in mask as they are to buf; the bytes written or an error */
int fontLoadRaw(unsigned char *buf, int mask) /* derived name */
{
    char path[48]; /* unused: the open functions build the path */
    int fd, i, ret, size;
    int bit;
    int total = 0;

    fd = fontOpenGB18030();
    if (fd < 0)
        return fd;
    for (i = 0, bit = 1; i < 6; i++, bit <<= 1) {
        size = classNum[i] * 72;
        if (mask & bit) {
            ret = sceRead(fd, buf + total, size);
            if (ret < 0) {
                fontCloseGB18030(fd);
                return ret;
            }
            total += size;
        } else {
            ret = sceLseek(fd, size, 1);
            if (ret < 0) {
                fontCloseGB18030(fd);
                return ret;
            }
        }
    }
    ret = fontCloseGB18030(fd);
    if (ret < 0)
        return ret;
    if (mask & 64) {
        fd = fontOpenFNTHANCH();
        if (fd < 0)
            return fd;
        ret = sceRead(fd, buf + total, 6912);
        if (ret < 0) {
            fontCloseFNTHANCH(fd);
            return ret;
        }
        ret = fontCloseFNTHANCH(fd);
        if (ret < 0)
            return ret;
        total += 6912;
    }
    return total;
}

/* read the glyphs of num consecutive codes, 72 bytes apart; a code with no glyph leaves its
   place as it was */
int fontReadChars(unsigned char *buf, unsigned int code, unsigned int num) /* derived name */
{
    char path[48]; /* unused: the open functions build the path */
    int fd, index, size, ret;
    int file = 0;
    unsigned char *p = buf;
    int total = 0;
    unsigned int i;

    for (i = 0; i < num; i++) {
        size = 0;
        index = fontCodeToIndex(code + i);
        if (index >= 0 && index < 28591) {
            if (file != 0 && file != 1) {
                ret = fontCloseAny(fd);
                if (ret < 0)
                    return ret;
                file = 0;
            }
            if (file != 1) {
                fd = fontOpenGB18030();
                if (fd < 0)
                    return fd;
                file = 1;
            }
            size = 72;
        } else if (index < 28687) {
            if (file != 2 && file != 0) {
                ret = fontCloseAny(fd);
                if (ret < 0)
                    return ret;
                file = 0;
            }
            if (file != 2) {
                fd = fontOpenFNTHANCH();
                if (fd < 0)
                    return fd;
                file = 2;
            }
            index -= 28591;
            size = 72;
        }
        if (size > 0) {
            ret = sceLseek(fd, index * 72, 1);
            if (ret < 0) {
                fontCloseAny(fd);
                return ret;
            }
            ret = sceRead(fd, p, size);
            if (ret < 0) {
                fontCloseAny(fd);
                return ret;
            }
        }
        total += size;
        p += 72;
    }
    if (file != 0) {
        ret = fontCloseAny(fd);
        if (ret < 0)
            return ret;
    }
    return total;
}

/* read num glyphs from glyph index on.  The second file is sought at the whole font's index,
   not its own */
int fontReadRange(unsigned char *buf, unsigned int index, int num) /* derived name */
{
    char path[48]; /* unused: the open functions build the path */
    int fd, n, size, ret;
    int total = 0;
    unsigned char *p = buf;

    if (index < 28591) {
        if (index + num >= 28591)
            n = 28591 - index;
        else
            n = num;
        fd = fontOpenGB18030();
        if (fd < 0)
            return fd;
        size = n * 72;
        ret = sceLseek(fd, index * 72, 1);
        if (ret < 0)
            return ret;
        ret = sceRead(fd, p, size);
        if (ret < 0)
            return ret;
        ret = fontCloseGB18030(fd);
        if (ret < 0)
            return ret;
        index += num;
        total += size;
        num -= n;
        p = buf + total;
    }
    if (index >= 28591) {
        if (index + num >= 28687)
            n = 28687 - index;
        else
            n = num;
        fd = fontOpenFNTHANCH();
        if (fd < 0)
            return fd;
        size = n * 72;
        ret = sceLseek(fd, index * 72, 1);
        if (ret < 0)
            return ret;
        ret = sceRead(fd, p, size);
        if (ret < 0)
            return ret;
        ret = fontCloseFNTHANCH(fd);
        if (ret < 0)
            return ret;
        total += size;
    }
    return total;
}

/* the glyphs in the classes of mask */
int fontClassCount(int mask) /* derived name */
{
    int num = 0;

    if (mask & 1)
        num = 846;
    if (mask & 2)
        num += 6768;
    if (mask & 4)
        num += 6080;
    if (mask & 8)
        num += 8160;
    if (mask & 16)
        num += 6530;
    if (mask & 32)
        num += 207;
    if (mask & 64)
        num += 96;
    return num;
}

/* the class mask bit of a code, 0 for a code outside the font */
int fontCodeToClass(unsigned int code) /* derived name */
{
    int index = fontCodeToIndex(code);

    if (index < 0)
        return 0;
    if (index < 846)
        return 1;
    if (index < 7614)
        return 2;
    if (index < 13694)
        return 4;
    if (index < 21854)
        return 8;
    if (index < 28384)
        return 16;
    if (index < 28591)
        return 32;
    if (index >= 28687)
        return 0;
    return 64;
}

/* the bytes num glyphs take, as the ROM has them and in a format */
int fontRawSize(int num) /* derived name */
{
    return fontFormatSize(num, 0);
}

int fontFormatSize(int num, int format) /* derived name */
{
    switch (format) {
    case 0:
        return num * 72;
    case 1:
        return num * 448;
    }
    return 0;
}

/* set a font up and load its classes.  The expanded glyphs are loaded at buffer + 2688;
   fontGetGlyph reads them from buffer + 1344 */
void fontInit(FONT *font, int format, int loadMask, int cacheMask, /* derived name */
              int directMask, int cacheNum, unsigned char *buffer, unsigned char *cache)
{
    font->format = format;
    font->flags = 0;
    font->loadMask = loadMask;
    font->cacheMask = cacheMask;
    font->directMask = directMask;
    font->cacheNum = cacheNum;
    font->buffer = buffer;
    font->cache = cache;
    font->noneMask = ~(loadMask | cacheMask | directMask) & 0x7f;
    if (format == 0) {
        if (fontLoadRaw(buffer, loadMask) < 0)
            return;
    } else {
        if (fontLoadExpanded(buffer + 2688, loadMask, format, buffer) < 0)
            return;
    }
    if (font->cacheNum != 0) {
        int size = 72;
        unsigned char *nodes = format == 0 ? cache : cache + 1344;

        if (format != 0)
            size = 448;
        cacheInit(nodes, cacheNum, size);
    }
}

/* copy a code's glyph to dst from the loaded classes, the cache or the file, 0 when it has none */
void *fontGetGlyph(FONT *font, void *dst, unsigned int code) /* derived name */
{
    GLYPH raw;
    GLYPH4 exp;
    unsigned char *glyph;
    int bit = fontCodeToClass(code);

    if (font->loadMask & bit) {
        int slot;
        unsigned char *buffer = font->buffer;

        slot = fontCodeToSlot(code, font->loadMask);
        if (font->format == 0) {
            glyph = buffer + slot * 72;
            *(GLYPH *)dst = *(GLYPH *)glyph;
        } else {
            glyph = buffer + slot * 448 + 1344;
            *(GLYPH4 *)dst = *(GLYPH4 *)glyph;
        }
    } else if (font->cacheMask & bit) {
        int slot;

        slot = cacheFind(fontCacheTop(font), code);
        if (slot != -1) {
            glyph = cacheData(fontCacheTop(font), slot);
            cacheHit++;
        } else {
            if ((font->flags & 1) || fontReadChars((unsigned char *)&raw, code, 1) < 0)
                return 0;
            switch (font->format) {
            case 0:
                cacheAdd(font->cache, code, &raw);
                glyph = (unsigned char *)&raw;
                break;
            case 1:
                fontConvert(&exp, 1, &raw, font->cache);
                cacheAdd(fontCacheTop(font), code, &exp);
                glyph = (unsigned char *)&exp;
                break;
            }
            cacheMiss++;
        }
        if (font->format == 0)
            *(GLYPH *)dst = *(GLYPH *)glyph;
        else
            *(GLYPH4 *)dst = *(GLYPH4 *)glyph;
    } else if (font->directMask & bit) {
        if (fontReadChars(dst, code, 1) < 0)
            return 0;
        glyph = dst;
    } else {
        return 0;
    }
    return glyph;
}

/* set: a glyph the cache does not hold is not read from the file */
void fontFlagSet(FONT *font) /* derived name */
{
    font->flags |= 1;
}

void fontFlagClear(FONT *font) /* derived name */
{
    font->flags &= ~1;
}

/* the bytes fontInit needs at cache for num glyphs */
int fontCacheSize(int num, int format) /* derived name */
{
    switch (format) {
    case 0:
        return cacheSize(num, 72);
    case 1:
        return cacheSize(num, 448) + 1344;
    }
    return 0;
}

void fontCacheReset(FONT *font) /* derived name */
{
    switch (font->format) {
    case 0:
        lruReset((LRU *)font->cache, font->cacheNum, 72);
        break;
    case 1:
        lruReset((LRU *)(font->cache + 1344), font->cacheNum, 448);
        break;
    }
}

/* read a code's glyph from the file into the cache */
void fontCacheAdd(FONT *font, unsigned int code) /* derived name */
{
    GLYPH raw;
    unsigned char exp[448];
    int fd;
    int index = fontCodeToIndex(code);

    if (index < 0)
        return;
    if (index < 28591) {
        fd = fontOpenGB18030();
        if (sceLseek(fd, index * 72, 0) < 0) {
            fontCloseGB18030(fd);
            return;
        }
        if (sceRead(fd, &raw, 72) < 0) {
            fontCloseGB18030(fd);
            return;
        }
        fontCloseGB18030(fd);
    } else {
        index -= 28591;
        fd = fontOpenFNTHANCH();
        if (sceLseek(fd, index * 72, 0) < 0) {
            fontCloseFNTHANCH(fd);
            return;
        }
        if (sceRead(fd, &raw, 72) < 0) {
            fontCloseFNTHANCH(fd);
            return;
        }
        fontCloseFNTHANCH(fd);
    }
    switch (font->format) {
    case 0:
        cacheAdd(font->cache, code, &raw);
        break;
    case 1:
        fontConvert(exp, 1, &raw, font->cache);
        cacheAdd(fontCacheTop(font), code, exp);
        break;
    }
}

/* four-byte codes: the 6530 ideographs 0x8139ee39-0x82358738 */
int gb4ToIndex(unsigned int code) /* derived name */
{
    int b3 = code & 0xff;
    int b2 = (code >> 8) & 0xff;
    int b1 = (code >> 16) & 0xff;
    int b0 = code >> 24;
    int index, row, page;

    if (code < 0x8139ee39 || code > 0x82358738)
        return -1;
    if (b3 < 0x30 || b3 > 0x39)
        return -1;
    if (b2 < 0x81 || b2 > 0xfe)
        return -1;
    if (b1 != 0x39 && (b1 < 0x30 || b1 > 0x35))
        return -1;
    /* the range is the first byte's, the upper test reads the second */
    if (b0 < 0x81 || b1 > 0x82)
        return -1;
    b3 -= 0x30;
    row = b1 == 0x39 ? b2 - 0xee : b2 - 0x81;
    page = b1 == 0x39 ? 0 : b1 - 0x30 + 1;
    index = b3 + row * 10;
    if (b1 != 0x39)
        index += (page - 1) * 1260 + 170;
    return index + 21845;
}

/* GBK/3: 0x81-0xa0, 0x40-0xfe */
int gbk3ToIndex(unsigned int code) /* derived name */
{
    int lo = code & 0xff;
    int hi = (code >> 8) & 0xff;
    int index;

    if (lo < 0x40)
        return -1;
    if (lo == 0xff)
        return -1;
    if (lo == 0x7f)
        return -1;
    if (lo >= 0x80)
        lo--;
    index = lo - 0x40 + (hi - 0x81) * 190 + 7614;
    return index;
}

/* GBK/1: 0xa1-0xa9, 0xa1-0xfe; GBK/5: 0xa8-0xa9, 0x40-0xa0 */
int gbk1ToIndex(unsigned int code) /* derived name */
{
    int lo = code & 0xff;
    int hi = (code >> 8) & 0xff;
    int index;

    if (lo < 0x40)
        return -1;
    if (lo == 0xff)
        return -1;
    if (lo == 0x7f)
        return -1;
    if (lo < 0xa1) {
        if (hi >= 0xa8) {
            if (lo >= 0x80)
                lo--;
            index = lo - 0x40 + (hi - 0xa8) * 96 + 28384;
        } else {
            return -1;
        }
    } else {
        index = lo - 0xa1 + (hi - 0xa1) * 94;
    }
    return index;
}

/* GBK/4: 0xaa-0xfe, 0x40-0xa0; GBK/2: 0xb0-0xf7, 0xa1-0xfe */
int gbk2ToIndex(unsigned int code) /* derived name */
{
    int lo = code & 0xff;
    int hi = (code >> 8) & 0xff;
    int index, col;

    if (lo < 0x40)
        return -1;
    if (lo == 0xff)
        return -1;
    if (lo == 0x7f)
        return -1;
    if (lo < 0xa1) {
        if (lo >= 0x80)
            lo--;
        index = lo - 0x40 + (hi - 0xaa) * 96 + 13694;
    } else if (hi >= 0xb0) {
        col = lo - 0xa1;
        if (col < 0 || col >= 94)
            return -1;
        index = col + (hi - 0xb0) * 94 + 846;
    } else {
        return -1;
    }
    return index;
}

int asciiToIndex(unsigned int code) /* derived name */
{
    return code - 0x20 + 28591;
}

/* a code's place among the loaded glyphs: its index less the classes before it that mask
   leaves out */
int fontCodeToSlot(unsigned int code, int mask) /* derived name */
{
    int index, bit;

    index = fontCodeToIndex(code);
    if (index == -1)
        return -1;
    bit = fontCodeToClass(code);
    if (bit == 0)
        return -1;
    if (!(mask & bit))
        return -1;
    switch (bit) {
    case 64:
        if (!(mask & 32))
            index -= 207;
    case 32:
        if (!(mask & 16))
            index -= 6530;
    case 16:
        if (!(mask & 8))
            index -= 8160;
    case 8:
        if (!(mask & 4))
            index -= 6080;
    case 4:
        if (!(mask & 2))
            index -= 6768;
    case 2:
        if (!(mask & 1))
            index -= 846;
    case 1:
        return index;
    }
    return -1;
}

void fontPathGB18030(char *path) /* derived name */
{
    int i = 0;

    if (!isRomverT()) {
        for (i = 0; i < sizeof(romGB18030); i++)
            path[i] = romGB18030[i] ^ key[i];
    } else {
        for (i = 0; i < sizeof(hostGB18030); i++)
            path[i] = hostGB18030[i] ^ key[i];
    }
    path[i] = 0;
}

void fontPathFNTHANCH(char *path) /* derived name */
{
    int i = 0;

    if (!isRomverT()) {
        for (i = 0; i < sizeof(romFNTHANCH); i++)
            path[i] = romFNTHANCH[i] ^ key[i];
    } else {
        for (i = 0; i < sizeof(hostFNTHANCH); i++)
            path[i] = hostFNTHANCH[i] ^ key[i];
    }
    path[i] = 0;
}

/* blank the path so that the name does not stay in memory */
void fontPathWipe(char *path) /* derived name */
{
    int i;

    for (i = 0; path[i]; i++)
        path[i] = ' ';
}

void fontConvert(void *dst, int format, void *src, void *work) /* derived name */
{
    if (format == 1)
        glyphExpand(src, dst, work);
}

/* a 24 x 24 glyph to 32 x 28 at 4 bits per pixel, with an outline and an edge around it */
void glyphExpand(unsigned char *src, unsigned long *dst, unsigned long *work) /* derived name */
{
    unsigned long *plane0 = work;
    unsigned long *plane1 = work + 56;
    unsigned long *plane2 = work + 112;
    unsigned char *out = (unsigned char *)work;
    unsigned long lo, hi, lo2, hi2;
    unsigned char c;
    int i, j;

    /* plane0: the glyph with two blank lines above and below, one pixel per nibble */
    *(unsigned long *)out = 0;
    out += 8;
    *(unsigned long *)out = 0;
    out += 8;
    *(unsigned long *)out = 0;
    out += 8;
    *(unsigned long *)out = 0;
    out += 8;
    for (j = 0; j < 24; j++) {
        c = *src++;
        *out++ = (c >> 7) << 4;
        for (i = 0;;) {
            *out++ = ((c >> 6) & 1) | ((c >> 1) & 16);
            *out++ = ((c >> 4) & 1) | ((c << 1) & 16);
            *out++ = ((c >> 2) & 1) | ((c << 3) & 16);
            i++;
            if (i < 3) {
                *out = c & 1;
                c = *src++;
                *out++ |= (c >> 7) << 4;
            } else {
                *(unsigned int *)out = c & 1;
                out += 4;
                break;
            }
        }
    }
    *(unsigned long *)out = 0;
    out += 8;
    *(unsigned long *)out = 0;
    out += 8;
    *(unsigned long *)out = 0;
    out += 8;
    *(unsigned long *)out = 0;
    out += 8;

    /* plane1: each pixel spread two to each side and onto the lines around it */
    lo = plane0[0];
    hi = plane0[1];
    lo2 = lo | (lo << 8) | (lo << 4) | (lo >> 4) | (lo >> 8) | (hi << 56) | (hi << 60);
    hi = hi | (hi << 8) | (hi << 4) | (hi >> 4) | (hi >> 8) | (lo >> 56) | (lo >> 60);
    plane1[0] = lo2;
    plane1[1] = hi;
    plane1[2] = lo2;
    plane1[3] = hi;
    for (i = 1;;) {
        hi = plane0[i * 2 + 1];
        lo = plane0[i * 2];
        lo2 = lo | (lo << 8) | (lo << 4) | (lo >> 4) | (lo >> 8) | (hi << 56) | (hi << 60);
        hi = hi | (hi << 8) | (hi << 4) | (hi >> 4) | (hi >> 8) | (lo >> 56) | (lo >> 60);
        plane1[i * 2 - 2] |= lo2;
        plane1[i * 2 - 1] |= hi;
        plane1[i * 2] |= lo2;
        plane1[i * 2 + 1] |= hi;
        i++;
        if (i >= 28)
            break;
        plane1[i * 2] = lo2;
        plane1[i * 2 + 1] = hi;
    }
    /* spread it one line up, then one line down */
    for (i = 0; i < 27; i++) {
        plane1[i * 2] |= plane1[i * 2 + 2] & ~1L;
        plane1[i * 2 + 1] |= plane1[i * 2 + 3] & ~(1L << 36);
    }
    for (i = 26; i >= 0; i--) {
        plane1[i * 2 + 2] |= plane1[i * 2] & ~1L;
        plane1[i * 2 + 3] |= plane1[i * 2 + 1] & ~(1L << 36);
    }
    /* plane2: plane1 spread one more to each side and one line down */
    for (i = 0; i < 28; i++) {
        lo = plane1[i * 2];
        hi = plane1[i * 2 + 1];
        lo2 = lo | (lo << 4) | (lo >> 4) | (hi << 60);
        hi = hi | (hi << 4) | (hi >> 4) | (lo >> 60);
        plane2[i * 2] = lo2;
        plane2[i * 2 + 1] = hi;
    }
    for (i = 26; i >= 0; i--) {
        plane2[i * 2 + 2] |= plane1[i * 2];
        plane2[i * 2 + 3] |= plane1[i * 2 + 1];
    }
    /* outer edge 2, outline 4, the pixels next to the glyph 11, the glyph 15 */
    for (i = 0; i < 28; i++) {
        lo2 = plane0[i * 2];
        hi = plane0[i * 2 + 1];
        hi2 = 0;
        lo = 0;
        if (i * 2 >= 2) {
            if (i < 27) {
                lo = plane0[i * 2 - 2] | plane0[i * 2 + 2];
                hi2 = plane0[i * 2 - 1] | plane0[i * 2 + 3];
            } else {
                lo = plane0[i * 2 - 2];
                hi2 = plane0[i * 2 - 1];
            }
        }
        dst[i * 2] = (plane2[i * 2] ^ plane1[i * 2]) << 1;
        dst[i * 2 + 1] = (plane2[i * 2 + 1] ^ plane1[i * 2 + 1]) << 1;
        dst[i * 2] |= plane1[i * 2] << 2;
        dst[i * 2 + 1] |= plane1[i * 2 + 1] << 2;
        dst[i * 2] &= ~((lo2 << 4) * 15);
        dst[i * 2 + 1] &= ~(((hi << 4) | (lo2 >> 60)) * 15);
        dst[i * 2] |= (lo2 << 4) * 11;
        dst[i * 2 + 1] |= ((hi << 4) | (lo2 >> 60)) * 11;
        dst[i * 2] &= ~(((lo2 >> 4) | (hi << 60)) * 15);
        dst[i * 2 + 1] &= ~((hi >> 4) * 15);
        dst[i * 2] |= ((lo2 >> 4) | (hi << 60)) * 11;
        dst[i * 2 + 1] |= (hi >> 4) * 11;
        dst[i * 2] &= ~(lo * 15);
        dst[i * 2 + 1] &= ~(hi2 * 15);
        dst[i * 2] |= (lo * 11) | (lo2 * 15);
        dst[i * 2 + 1] |= (hi2 * 11) | (hi * 15);
    }
}

void cacheInit(void *cache, int max, int dataSize) /* derived name */
{
    lruInit(cache, max, dataSize);
}

int cacheFind(void *cache, int key) /* derived name */
{
    return lruFind(cache, key);
}

void *cacheData(void *cache, int slot) /* derived name */
{
    return lruData(cache, slot);
}

void cacheAdd(void *cache, int key, void *data) /* derived name */
{
    lruAdd(cache, key, data);
}

int cacheSize(int max, int dataSize) /* derived name */
{
    return (dataSize + sizeof(NODE)) * max + sizeof(LRU);
}

void lruInit(LRU *lru, int max, int dataSize) /* derived name */
{
    lruReset(lru, max, dataSize);
    lruNilInit(lru);
}

void lruNilInit(LRU *lru) /* derived name */
{
    lru->nil.color = 1;
}

void lruReset(LRU *lru, int max, int dataSize) /* derived name */
{
    lru->root = &lru->nil;
    lru->dataSize = dataSize;
    lru->max = max;
    lru->num = 0;
}

/* the slot of a key, -1 when the cache does not hold it */
int lruFind(void *lru, int key) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *node = head->root;

    if (node == &head->nil)
        return -1;
    while (node != &head->nil && node->key != key) {
        if (key < node->key)
            node = node->left;
        else
            node = node->right;
    }
    if (node == &head->nil)
        return -1;
    if (node->life != 0x7fffffff)
        node->life += 100;
    return lruNodeIndex(lru, node);
}

void *lruData(void *lru, int slot) /* derived name */
{
    LRU *head = lruHead(lru);

    return lruDataTop(lru) + head->dataSize * slot;
}

/* insert a key; a full cache gives up its least used one */
void lruAdd(void *lru, int key, void *data) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *node, *p, *parent;
    int slot;

    if (head->root == &head->nil) {
        rbNodeSet(lru, 0, key, data);
        head->root = lruNodes(lru);
        head->num++;
        head->root->color = 1;
        return;
    }
    if (head->num >= head->max)
        slot = rbDelete(lru, lruOldest(lru));
    else {
        slot = head->num;
        head->num = slot + 1;
    }
    rbNodeSet(lru, slot, key, data);
    node = &lruNodes(lru)[slot];
    p = head->root;
    while (p != &head->nil) {
        parent = p;
        if (node->key < p->key)
            p = p->left;
        else
            p = p->right;
    }
    node->parent = parent;
    if (node->key < parent->key)
        parent->left = node;
    else
        parent->right = node;
    rbInsertFixup(lru, node);
}

/* take a slot's node out of the tree and give the slot that is now free: when the node has two
   children, its successor's key and glyph move into it and the successor's slot is freed */
int rbDelete(void *lru, int slot) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *node = &lruNodes(lru)[slot];
    NODE *y, *x;
    int index;

    if (node->left == &head->nil || node->right == &head->nil)
        y = node;
    else
        y = rbSuccessor(head, node);
    if (y->left != &head->nil)
        x = y->left;
    else
        x = y->right;
    x->parent = y->parent;
    if (y->parent != &head->nil) {
        if (y == y->parent->left)
            y->parent->left = x;
        else
            y->parent->right = x;
    } else {
        head->root = x;
    }
    if (y != node) {
        index = lruNodeIndex(lru, y);
        node->key = y->key;
        node->life = y->life;
        memcpy(lruDataTop(lru) + head->dataSize * slot, lruDataTop(lru) + head->dataSize * index,
               head->dataSize);
        slot = index;
    }
    if (y->color == 1)
        rbDeleteFixup(lru, x);
    return slot;
}

void rbNodeSet(void *lru, int slot, int key, void *data) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *node = &lruNodes(lru)[slot];
    unsigned char *p = lruDataTop(lru) + head->dataSize * slot;

    node->key = key;
    node->life = head->max;
    node->parent = node->left = node->right = &head->nil;
    node->color = 0;
    memcpy(p, data, head->dataSize);
}

NODE *rbSuccessor(LRU *head, NODE *node) /* derived name */
{
    NODE *p;

    if (node == &head->nil)
        return node;
    if (node->right != &head->nil)
        return rbMinimum(head, node->right);
    p = node->parent;
    while (p != &head->nil && node == p->right) {
        node = p;
        p = p->parent;
    }
    return p;
}

NODE *rbMinimum(LRU *head, NODE *node) /* derived name */
{
    if (node != &head->nil)
        while (node->left != &head->nil)
            node = node->left;
    return node;
}

void rbRotateLeft(void *lru, NODE *x) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *y = x->right;
    NODE *a = x->left;
    NODE *b = y->left;
    NODE *c = y->right;
    NODE *p = x->parent;

    x->parent = y;
    y->left = x;
    x->left = a;
    x->right = b;
    if (a != &head->nil)
        a->parent = x;
    if (b != &head->nil)
        b->parent = x;
    if (c != &head->nil)
        c->parent = y;
    y->right = c;
    y->parent = p;
    if (p != &head->nil) {
        if (p->left == x)
            p->left = y;
        else
            p->right = y;
    } else {
        head->root = y;
    }
}

void rbRotateRight(void *lru, NODE *x) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *y = x->left;
    NODE *a = x->right;
    NODE *b = y->right;
    NODE *c = y->left;
    NODE *p = x->parent;

    x->parent = y;
    y->right = x;
    x->left = b;
    x->right = a;
    if (b != &head->nil)
        b->parent = x;
    if (a != &head->nil)
        a->parent = x;
    if (c != &head->nil)
        c->parent = y;
    y->left = c;
    y->parent = p;
    if (p != &head->nil) {
        if (p->left == x)
            p->left = y;
        else
            p->right = y;
    } else {
        head->root = y;
    }
}

void rbInsertFixup(void *lru, NODE *x) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *p, *pp, *y;

    x->color = 0;
    while (x != head->root && x->parent->color == 0) {
        p = x->parent;
        pp = p->parent;
        if (pp->left == p) {
            y = pp->right;
            if (y != &head->nil && y->color == 0) {
                p->color = 1;
                y->color = 1;
                pp->color = 0;
                x = pp;
            } else {
                if (x == p->right) {
                    x = p;
                    rbRotateLeft(lru, x);
                    p = x->parent;
                    pp = p->parent;
                }
                p->color = 1;
                pp->color = 0;
                rbRotateRight(lru, pp);
            }
        } else {
            y = pp->left;
            if (y != &head->nil && y->color == 0) {
                p->color = 1;
                y->color = 1;
                pp->color = 0;
                x = pp;
            } else {
                if (x == p->left) {
                    x = p;
                    rbRotateRight(lru, x);
                    p = x->parent;
                    pp = p->parent;
                }
                p->color = 1;
                pp->color = 0;
                rbRotateLeft(lru, pp);
            }
        }
    }
    head->root->color = 1;
}

void rbDeleteFixup(void *lru, NODE *x) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *w;

    while (x != head->root && x->color == 1) {
        if (x == x->parent->left) {
            w = x->parent->right;
            if (w->color == 0) {
                w->color = 1;
                x->parent->color = 0;
                rbRotateLeft(lru, x->parent);
                w = x->parent->right;
            }
            if (w->left->color == 1 && w->right->color == 1) {
                w->color = 0;
                x = x->parent;
            } else {
                if (w->right->color == 1) {
                    w->left->color = 1;
                    w->color = 0;
                    rbRotateRight(lru, w);
                    w = x->parent->right;
                }
                w->color = x->parent->color;
                x->parent->color = 1;
                w->right->color = 1;
                rbRotateLeft(lru, x->parent);
                x = head->root;
            }
        } else {
            w = x->parent->left;
            if (w->color == 0) {
                w->color = 1;
                x->parent->color = 0;
                rbRotateRight(lru, x->parent);
                w = x->parent->left;
            }
            if (w->right->color == 1 && w->left->color == 1) {
                w->color = 0;
                x = x->parent;
            } else {
                if (w->left->color == 1) {
                    w->right->color = 1;
                    w->color = 0;
                    rbRotateLeft(lru, w);
                    w = x->parent->left;
                }
                w->color = x->parent->color;
                x->parent->color = 1;
                w->left->color = 1;
                rbRotateRight(lru, x->parent);
                x = head->root;
            }
        }
    }
    x->color = 1;
}

/* the slot with the lowest life; every node's life goes down by one */
int lruOldest(void *lru) /* derived name */
{
    LRU *head = lruHead(lru);
    NODE *node = lruNodes(lru);
    unsigned int min = 0x7fffffff;
    int index = -1;
    int i;

    for (i = 0; i < head->max; i++) {
        if (node[i].life <= min) {
            min = node[i].life;
            index = i;
        }
        if (node[i].life != 0)
            node[i].life--;
    }
    scePrintf("LRU INDEX = %d\n", index);
    return index != -1 ? index : 0;
}

/* the depth of the deepest leaf */
int rbDepth(LRU *head) /* derived name */
{
    return rbDepthSub(head, head->root, 0);
}

int rbDepthSub(LRU *head, NODE *node, int depth) /* derived name */
{
    int left, right;

    if (node != &head->nil) {
        left = rbDepthSub(head, node->left, depth + 1);
        right = rbDepthSub(head, node->right, depth + 1);
        return left > right ? left : right;
    }
    return depth;
}

int lruCount(LRU *head) /* derived name */
{
    return head->num;
}

/* print the tree on its side, right to left */
void rbPrintSub(LRU *head, NODE *node, int depth) /* derived name */
{
    int i;

    if (node == &head->nil)
        return;
    if (node->right != &head->nil)
        rbPrintSub(head, node->right, depth + 1);
    for (i = 0; i < depth * 2 - 1; i++)
        scePrintf(" ");
    if (node->color == 1)
        scePrintf("*");
    else
        scePrintf("-");
    scePrintf("0x%08x\n", node->key);
    if (node->left != &head->nil)
        rbPrintSub(head, node->left, depth + 1);
}

void rbPrint(LRU *head) /* derived name */
{
    rbPrintSub(head, head->root, 0);
}

LRU *lruHead(void *lru) /* derived name */
{
    return lru;
}

NODE *lruNodes(void *lru) /* derived name */
{
    return (NODE *)((LRU *)lru + 1);
}

unsigned char *lruDataTop(void *lru) /* derived name */
{
    LRU *head = lru;
    NODE *node = (NODE *)(head + 1);

    return (unsigned char *)(node + head->max);
}

int lruNodeIndex(void *lru, NODE *node) /* derived name */
{
    NODE *top = (NODE *)((LRU *)lru + 1);

    return ((unsigned char *)node - (unsigned char *)top) / sizeof(NODE);
}
