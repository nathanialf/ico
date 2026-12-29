/* The Chinese system font library: a GB18030 code's glyph from the console's
 * font ROM (rom2:GB18030 and rom2:FNTHANCH), drawn as 4-bit pixels and kept in
 * a red-black tree cache.  Only this build links it, between libsndn2 and libm,
 * and the game calls one function of it, fontRomCheck, from boot.  Nothing on
 * the disc names the library, its files or its functions: every name here is
 * derived. */
#include "include_asm.h"

/* .bss: the glyph cache's hit and miss counts */
static long cacheHit; /* derived name */

static long cacheMiss; /* derived name */

/* .rodata: the font file names, the jump table of fontCodeToSlot and the
   cache's print formats */
INCLUDE_ASM(fontRodata);

/* .data: the glyph count of each code class, the two font file descriptors
   and the ROM version string */
INCLUDE_ASM(fontData);

INCLUDE_ASM(fontCacheHitGet);

INCLUDE_ASM(fontCacheMissGet);

INCLUDE_ASM(fontCacheCountClear);

INCLUDE_ASM(fontRomCheck);

INCLUDE_ASM(fontFileOpen);

INCLUDE_ASM(fontFileClose);

INCLUDE_ASM(fontOpenGB18030);

INCLUDE_ASM(fontOpenFNTHANCH);

INCLUDE_ASM(fontCloseGB18030);

INCLUDE_ASM(fontCloseFNTHANCH);

INCLUDE_ASM(fontCloseAny);

INCLUDE_ASM(isRomverT);

INCLUDE_ASM(fontCodeToIndex);

INCLUDE_ASM(fontLoadExpanded);

INCLUDE_ASM(fontLoadRaw);

INCLUDE_ASM(fontReadChars);

INCLUDE_ASM(fontReadRange);

INCLUDE_ASM(fontClassCount);

INCLUDE_ASM(fontCodeToClass);

INCLUDE_ASM(fontRawSize);

INCLUDE_ASM(fontFormatSize);

INCLUDE_ASM(fontInit);

INCLUDE_ASM(fontGetGlyph);

INCLUDE_ASM(fontFlagSet);

INCLUDE_ASM(fontFlagClear);

INCLUDE_ASM(fontCacheSize);

INCLUDE_ASM(fontCacheReset);

INCLUDE_ASM(fontCacheAdd);

INCLUDE_ASM(gb4ToIndex);

INCLUDE_ASM(gbk3ToIndex);

INCLUDE_ASM(gbk1ToIndex);

INCLUDE_ASM(gbk2ToIndex);

INCLUDE_ASM(asciiToIndex);

INCLUDE_ASM(fontCodeToSlot);

INCLUDE_ASM(fontPathGB18030);

INCLUDE_ASM(fontPathFNTHANCH);

INCLUDE_ASM(fontPathWipe);

INCLUDE_ASM(fontConvert);

INCLUDE_ASM(glyphExpand);

INCLUDE_ASM(cacheInit);

INCLUDE_ASM(cacheFind);

INCLUDE_ASM(cacheData);

INCLUDE_ASM(cacheAdd);

INCLUDE_ASM(cacheSize);

INCLUDE_ASM(lruInit);

INCLUDE_ASM(lruNilInit);

INCLUDE_ASM(lruReset);

INCLUDE_ASM(lruFind);

INCLUDE_ASM(lruData);

INCLUDE_ASM(lruAdd);

INCLUDE_ASM(rbDelete);

INCLUDE_ASM(rbNodeSet);

INCLUDE_ASM(rbSuccessor);

INCLUDE_ASM(rbMinimum);

INCLUDE_ASM(rbRotateLeft);

INCLUDE_ASM(rbRotateRight);

INCLUDE_ASM(rbInsertFixup);

INCLUDE_ASM(rbDeleteFixup);

INCLUDE_ASM(lruOldest);

INCLUDE_ASM(rbDepth);

INCLUDE_ASM(rbDepthSub);

INCLUDE_ASM(lruCount);

INCLUDE_ASM(rbPrintSub);

INCLUDE_ASM(rbPrint);

INCLUDE_ASM(lruHead);

INCLUDE_ASM(lruNodes);

INCLUDE_ASM(lruDataTop);

INCLUDE_ASM(lruNodeIndex);
