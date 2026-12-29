/*
 * sce/libgb18030/fontlib.h
 *
 * The Chinese system font library: its records and the entry points of its one
 * member, fontlib.c.  Nothing on the disc names the library, this header or
 * anything in it: every type, field and function name is derived.
 */
#ifndef SCE_LIBGB18030_FONTLIB_H
#define SCE_LIBGB18030_FONTLIB_H

/* A font: which glyph classes it holds and how.  A class mask has bit 0 GBK/1, bit 1 GBK/2,
   bit 2 GBK/3, bit 3 GBK/4, bit 4 the four-byte ideographs, bit 5 GBK/5, bit 6 ASCII. */
typedef struct { /* field names derived */
    int format;     /* 0: glyphs as the ROM has them, 1: expanded */
    int flags;      /* bit 0: a glyph that is not in the cache is not read */
    int loadMask;   /* classes held in buffer */
    int cacheMask;  /* classes read through the cache */
    int directMask; /* classes read from the file each time */
    unsigned char *buffer;
    int cacheNum; /* glyphs the cache holds */
    unsigned char *cache;
    int noneMask; /* classes in none of the three masks */
} FONT;

/* one glyph as the ROM has it: 24 x 24, 1 bit per pixel */
typedef struct { /* field names derived */
    unsigned char data[72];
} GLYPH;

/* one glyph expanded: 32 x 28, 4 bits per pixel */
typedef struct { /* field names derived */
    unsigned char data[448];
} GLYPH4;

/* one cached glyph's node in the red-black tree, keyed by character code */
typedef struct NODE { /* field names derived */
    int key;
    struct NODE *left;
    struct NODE *right;
    struct NODE *parent;
    char color;        /* 0: red, 1: black */
    unsigned int life; /* up 100 at each find, down 1 at each lruOldest; the lowest is replaced */
} NODE;

/* the cache: this head, then max nodes, then max glyphs of dataSize bytes */
typedef struct { /* field names derived */
    NODE *root;
    NODE nil; /* the tree's leaf */
    unsigned short dataSize;
    unsigned short max;
    unsigned short num;
} LRU;

long fontCacheHitGet(void);
long fontCacheMissGet(void);
void fontCacheCountClear(void);
int fontRomCheck(void);
void fontFileOpen(void);
void fontFileClose(void);
int fontOpenGB18030(void);
int fontOpenFNTHANCH(void);
int fontCloseGB18030(int fd);
int fontCloseFNTHANCH(int fd);
int fontCloseAny(int fd);
int isRomverT(void);
int fontCodeToIndex(unsigned int code);
int fontLoadExpanded(unsigned char *buf, int mask, int format, unsigned char *work);
int fontLoadRaw(unsigned char *buf, int mask);
int fontReadChars(unsigned char *buf, unsigned int code, unsigned int num);
int fontReadRange(unsigned char *buf, unsigned int index, int num);
int fontClassCount(int mask);
int fontCodeToClass(unsigned int code);
int fontRawSize(int num);
int fontFormatSize(int num, int format);
void fontInit(FONT *font, int format, int loadMask, int cacheMask, int directMask, int cacheNum,
              unsigned char *buffer, unsigned char *cache);
void *fontGetGlyph(FONT *font, void *dst, unsigned int code);
void fontFlagSet(FONT *font);
void fontFlagClear(FONT *font);
int fontCacheSize(int num, int format);
void fontCacheReset(FONT *font);
void fontCacheAdd(FONT *font, unsigned int code);
int gb4ToIndex(unsigned int code);
int gbk3ToIndex(unsigned int code);
int gbk1ToIndex(unsigned int code);
int gbk2ToIndex(unsigned int code);
int asciiToIndex(unsigned int code);
int fontCodeToSlot(unsigned int code, int mask);
void fontPathGB18030(char *path);
void fontPathFNTHANCH(char *path);
void fontPathWipe(char *path);
void fontConvert(void *dst, int format, void *src, void *work);
void glyphExpand(unsigned char *src, unsigned long *dst, unsigned long *work);

void cacheInit(void *cache, int max, int dataSize);
int cacheFind(void *cache, int key);
void *cacheData(void *cache, int slot);
void cacheAdd(void *cache, int key, void *data);
int cacheSize(int max, int dataSize);

void lruInit(LRU *lru, int max, int dataSize);
void lruNilInit(LRU *lru);
void lruReset(LRU *lru, int max, int dataSize);
int lruFind(void *lru, int key);
void *lruData(void *lru, int slot);
void lruAdd(void *lru, int key, void *data);
int rbDelete(void *lru, int slot);
void rbNodeSet(void *lru, int slot, int key, void *data);
NODE *rbSuccessor(LRU *head, NODE *node);
NODE *rbMinimum(LRU *head, NODE *node);
void rbRotateLeft(void *lru, NODE *x);
void rbRotateRight(void *lru, NODE *x);
void rbInsertFixup(void *lru, NODE *x);
void rbDeleteFixup(void *lru, NODE *x);
int lruOldest(void *lru);
int rbDepth(LRU *head);
int rbDepthSub(LRU *head, NODE *node, int depth);
int lruCount(LRU *head);
void rbPrintSub(LRU *head, NODE *node, int depth);
void rbPrint(LRU *head);
LRU *lruHead(void *lru);
NODE *lruNodes(void *lru);
unsigned char *lruDataTop(void *lru);
int lruNodeIndex(void *lru, NODE *node);

#endif /* SCE_LIBGB18030_FONTLIB_H */
