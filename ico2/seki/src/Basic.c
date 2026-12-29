#include "debug.h"
#include "Matrix.h"
#include <assert.h>
#include <string.h>

/* The allocator's partition (none selected yet) and the running total of
   what partition 0 has handed out. */
static int mallocPartition = -1; /* derived name */

static int mallocTotal = 0; /* derived name */

/* memory.h is not included: its iosFree and iosReallocDebug disagree with
   the calls below (see them); iosMallocDebug as memory.h declares it */
struct IosMemPart;

extern void *iosMallocDebug(struct IosMemPart *part, int size, const char *file, int line);
/* int () here, void * (void *) in memory.h */
extern int iosFree();
/* int (int, int, const char *, int) here, void * (void *, unsigned int) in memory.h */
extern int iosReallocDebug(int size, int align, const char *file, int line);

#include "Basic.h"
#include "ios.h"
#include "main.h"
#include "debug_exception.h"
#include <libdma.h>

void dma_init(void)
{
    union U { /* field names derived */
        int i;
    } *p;

    sceDmaReset(1);
    dmaVif = sceDmaGetChan(1);
    p = (union U *)dmaVif;
    p->i |= 0x40;
    dmaGif = sceDmaGetChan(2);
    p = (union U *)dmaGif;
    p->i |= 0x40;
    dmaFSp = sceDmaGetChan(8);
    p = (union U *)dmaFSp;
    p->i |= 0x40;
    debug_SetDmaCallback();
}

void matrix_init(void)
{
    matrixptr = (char *)0x70000000;
    _UnitMatrix(matrixptr);
}

inline void malloc_SetPartition(int val)
{
    mallocPartition = val;
}

inline int malloc_GetPartition(void)
{
    return mallocPartition;
}

inline void resetmallocseki(void) {}

inline void *mallocseki(int size)
{
    void *ptr = 0;

    if (mallocPartition == -1) {
        debug_StdPrintfDummy("set partition first!\n");
        debug_assert("src/Basic.c", LN(372, 372, 372, 372, 372, 366, 372, 372));
        __assert("src/Basic.c", LN(372, 372, 372, 372, 372, 366, 372, 372), "0");
    }

    switch (mallocPartition) {
    case 0:
        mallocTotal += size + 0x30;
        ptr = iosMallocDebug(ios_partition_common, size, "src/Basic.c",
                             LN(379, 379, 379, 379, 379, 373, 379, 379));
        break;
    case 1:
        ptr = iosMallocDebug(ios_partition_seki, size, "src/Basic.c",
                             LN(382, 382, 382, 382, 382, 376, 382, 382));
        break;
    }
    return ptr;
}

inline void *mallocsekistage(int size)
{
    int save = mallocPartition;
    void *r;

    mallocPartition = 1;
    r = mallocseki(size);
    mallocPartition = save;
    return r;
}

inline int reallocseki(int size, int align)
{
#ifdef VERSION_JUN26
    return iosReallocDebug(size, align, "src/Basic.c", 418);
#else
    return iosReallocDebug(size, align, "src/Basic.c", 424);
#endif
}

inline int freeseki(void *ptr)
{
    if (ptr != 0) {
        return iosFree(ptr);
    }
}

void malloc_MemCpy(void *dst, void *src, int size)
{
    memcpy(dst, src, size);
}

/* The DMA channel handles and the screen fade state. */
DmaChan *dmaVif = 0;

DmaChan *dmaGif = 0;

DmaChan *dmaFSp = 0;

int fadeStatus = 0;

float fadeSpeed = 0.0f;

int fadeContinue = 0;

unsigned char fadeColor[4] = {0};
