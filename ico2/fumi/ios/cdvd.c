#include "cdvd.h"
#include <ctype.h>
#include <eekernel.h>
#include "debug.h"
#include "debug_exception.h"
#include "inflate.h"
#include "memory.h"
#include "message.h"
#include "pad.h"
#include "StageManager.h"
#include "main.h"
#include <stdio.h>
#include <string.h>
#include "thread.h"
#include "ios.h"
#include <assert.h>
#include <libcdvd.h>
#include <sifrpc.h>
#include <sound.h>

#ifndef VERSION_NTSC
static inline void iosCdvdDiskReadyBlock(void);
#endif

static void iosCdvdBackGroundMgrInit(void);
static void iosCdvdBackGroundMgr(void);

#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
/* a handle's control doubleword: bit 0 asks for the inflating read, word 1
   is the command */
union IosCdvdCtl { /* field names derived */
    long long ll;
    int i[2];
}; /* derived name */
#endif

/* The record sceCdSearchFile fills in: it writes 0x24 bytes of it (lsn, size,
 * the name column and the date), and the stack slot it is given is 0x30.  */
typedef struct sceCdlFILE {
    unsigned int lsn;
    unsigned int size;
    char name[16];
    unsigned char date[8];
    unsigned int reserved;
} sceCdlFILE;

#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
/* The cdvd handle a load request is made with (iosCdvd is the manager's own,
 * 33216 bytes): the command word, the result, the sector cursor and the
 * sectors left that the stream manager advances, the read handler and its
 * argument, the pack segment, the read counters, the file's name and its
 * directory record, the sceCdRead mode, the inflate handle, the stream
 * buffer, the 32 KB sector buffer and the streamed file's size. */
typedef struct IosCdvdHandle { /* field names derived */
    union IosCdvdCtl ctl;      /* 0x00, bit 0 asks for the inflating read; word 1 is
                            the command: 0 wait for the disc, 1 load, 2 pack
                            load */
    char pad8[4];
    int result; /* 0x0C */
    char pad10[4];
    int lsn; /* 0x14 */
#ifdef VERSION_NTSC
    int (*handler)(struct IosCdvdHandle *self, int arg); /* 0x18 */
    int handlerArg;                                      /* 0x1C */
    int seg;                                             /* 0x20, the pack's segment id */
    int readBytes;                                       /* 0x24 */
    int readSectorCnt;                                   /* 0x28 */
    int sectors;                                         /* 0x2C, the sectors still to stream */
    int buffCnt;                                         /* 0x30 */
    char name[256];                                      /* 0x34 */
    sceCdlFILE file;                                     /* 0x134 */
    CdRMode mode;                                        /* 0x158 */
    InflateHandler *inflate;                             /* 0x15C */
    int stMem;                                           /* 0x160 */
    int stBuf;                                           /* 0x164, stMem rounded up to 16 */
    char pad168[24];
#else
    int left;                                            /* 0x18 */
    int (*handler)(struct IosCdvdHandle *self, int arg); /* 0x1C */
    int handlerArg;                                      /* 0x20 */
    int seg;                                             /* 0x24, the pack's segment id */
    int readBytes;                                       /* 0x28 */
    int readSectorCnt;                                   /* 0x2C */
    int sectors;                                         /* 0x30, the sectors still to stream */
    int buffCnt;                                         /* 0x34 */
    char name[256];                                      /* 0x38 */
    sceCdlFILE file;                                     /* 0x138 */
    CdRMode mode;                                        /* 0x15C */
    InflateHandler *inflate;                             /* 0x160 */
    int stMem;                                           /* 0x164 */
    int stBuf;                                           /* 0x168, stMem rounded up to 16 */
    char pad16C[20];
#endif
    unsigned char buf[32768]; /* 0x180 */
    int stSize;               /* 0x8180 */
    char pad8184[60];
} IosCdvdHandle; /* derived name */

#ifndef VERSION_NTSC
/* The streaming request iosCdvdMgrStStart hands to the cdvd thread: the
 * request record stReq and the preload window it describes. */
typedef struct {          /* field names derived */
    IosCdvdHandle *owner; /* 0x00 */
    int state;    /* 0x04, 0 stopped, 1 reading, 2 buffer full; printed as "stream mode error" */
    int command;  /* 0x08, 0 start, 1 stop, 2 resume when the buffer drains */
    char *buf;    /* 0x0C */
    int size;     /* 0x10 */
    int writePos; /* 0x14, the ring sector the next read lands at */
    int count;    /* 0x18, sectors in the ring */
    int readPos;  /* 0x1C, the ring sector iosCdStRead copies from */
} CdStReq;        /* derived name */
#endif
#endif

/* .data, all zero.  iosCdvd is the manager's cdvd handle (33216 bytes, as
   unifileHandle), the two queues take the 48-byte message queue record,
   iosCdvdSrhBuff is the 200-entry directory cache; the stream manager's
   acknowledge queue and its request record follow them. */
/* the handle's 32 KB sector buffer at 0x180 is a DMA target, so the handle
   is 64-byte aligned (as jimaku's buffers are); that alignment is the
   48 bytes of fill before this TU's .data */
IosCdvdHandle iosCdvd __attribute__((aligned(64))) = {{0}};

IosMsgQueue CdvdMsgQ = {0};

IosMsgQueue CdvdMsgQ_LoadEnd = {0};

CdSrhEnt iosCdvdSrhBuff[200] = {0};

#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
static IosMsgQueue stAckQ = {0}; /* derived name */

static CdStReq stReq = {0}; /* derived name */
#endif

/* .sdata, the objects before the first string: the sleep flag, the
   directory cache count, the media mode (PAL, KOR, CN and CHN 2, DVD; JPN 1, CD), the
   disc type the drive must report (PAL, KOR, CN and CHN 20, a PlayStation 2 DVD; JPN
   18, a PlayStation 2 CD), the spindle control byte copied into
   each handle's read mode, the background read mode record (a record, so
   8-aligned after the byte), the background drive state and the stream
   load-end wait flag. */
int IosCdvdMgrSleep = 0;

static int srhBuffCnt = 0; /* derived name */

#ifdef VERSION_NTSC
int iosCdvdMediaType = 1;

static CdRMode bgReadMode = {2}; /* derived name */
#else
#ifdef VERSION_AUG6
int iosCdvdMediaType = 1;

static CdRMode bgReadMode = {8, 1, 0}; /* derived name */
#else
#ifdef VERSION_JUN26
/* this build's media type word is 1 */
int iosCdvdMediaType = 1;

/* 0 in the demo's .sdata, and no word of its .text reads it (the disc
   checks below compare against 18) */
static int cdDiskType = 0; /* derived name */

/* no spindle control byte of its own in this build: the background read
   mode record carries the spindle control (1) */
static CdRMode bgReadMode = {0, 1}; /* derived name */
#else
#ifdef VERSION_JPN
int iosCdvdMediaType = 1;
#else
int iosCdvdMediaType = 2;
#endif

#ifdef VERSION_JPN
static int cdDiskType = 18; /* derived name */
#else
static int cdDiskType = 20; /* derived name */
#endif

static unsigned char cdSpindlCtrl = 1; /* derived name */

static CdRMode bgReadMode = {0}; /* derived name */
#endif
#endif
#endif

static int bgDriveState = 0; /* derived name */

#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
static int stLoadEndWait = 0; /* derived name */

/* unifileHandle is the cdvd handle iosCdvdUnifileInfoGet loads the unifile
   through (a handle is 33216 bytes: the 0x180 header, the 32 KB sector
   buffer and the size word at 0x8180, the same size iosCdvdManager's reply
   buffer and mv_main's stream file take); bgReqTable the seven 300-byte
   background requests; skipBuf the 1 KB sink iosCdvdHandlerRead reads into
   when the caller passes no buffer; stThread, stStack and stReqQ the stream
   manager's thread record, its 16 KB stack and its request queue. */
static IosCdvdHandle unifileHandle; /* derived name */
#endif

static CdvdBgReq bgReqTable[7]; /* derived name */

static unsigned char skipBuf[1024]; /* derived name */

#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
static char stThread[120]; /* derived name */

static char stStack[16384]; /* derived name */

static IosMsgQueue stReqQ; /* derived name */
#endif

/* cdvdMsgRing and cdvdLoadEndRing are the two-slot rings of the manager's
   request queue and its load-end queue, stPreLoadCnt the preloaded sector
   count iosCdvdMgrStStart hands the stream, bgRunning the background request
   iosCdvdBackGroundMgr is running, stReqRing and stAckRing the rings of the
   stream manager's request and acknowledge queues.  stReqRing's queue is
   created with one slot; no code reads its second word. */
static int cdvdMsgRing[2]; /* derived name */

static int cdvdLoadEndRing[2]; /* derived name */

static int stPreLoadCnt; /* derived name */

static int bgRunning; /* derived name */

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
/* Declared inline: iosCdvdMgrLoad, iosCdvdMgrPackLoad, iosCdvdManager and
 * iosCdvdDirectStOpen expand it, and no out-of-line body is written; its two
 * strings come before getFileLsn's in .rodata.  August waits on the product
 * file at the disc's root (June: "CUS97113\SCUS_971.13"). */
static inline void iosCdvdDiskReadyBlock(void)
{
    if (sceCdDiskReady(1) != 2) {
        sceCdlFILE fp;
        char file[32];
#ifdef VERSION_JUN26
        strcpy(file, "CUS97113\\SCUS_971.13");
#else
        strcpy(file, "SCUS_971.13");
#endif
        iosCdvdChgFileName(file);
        do {
            debug_StdPrintfDummy("wait insert ico disk\n");
            sceCdDiskReady(0);
#ifdef VERSION_JUN26
        } while (sceCdGetDiskType() != 18 || sceCdSearchFile(&fp, file) == 0);
#else
        } while (sceCdGetDiskType() != 18 ||
                 sceCdSearchFile(&fp, file) == 0); /* a PlayStation CD */
#endif
    }
}
#else
#ifndef VERSION_NTSC
static int stReqRing[2]; /* derived name */

static int stAckRing[1]; /* derived name */
#endif

/* The stream's TTY traces of a drive recovery, built only when DEBUG is
   defined; the retail build leaves each helper without a body.  The traces
   read the drive's own state, which is why they take no argument.  The two
   recovery prints below are compiled out; their strings ("get error fail",
   "st cd read error %d\n") stay in .rodata. */
static __inline__ void stDebugPrintError(void) /* derived name */
{
#ifdef DEBUG
    scePrintf("cd error %d\n", sceCdGetError());
#endif
}

static __inline__ void stDebugPrintStatus(void) /* derived name */
{
#ifdef DEBUG
    scePrintf("cd status %d\n", sceCdStatus());
#endif
}

static __inline__ void stDebugPrintMode(void) /* derived name */
{
#ifdef DEBUG
    scePrintf("cd media mode %d\n", iosCdvdMediaType);
#endif
}

#ifdef VERSION_NTSC
/* Declared inline: iosCdvdMgrLoad, iosCdvdMgrPackLoad, iosCdvdManager,
 * iosCdvdDirectStOpen and cdWait expand it.  Until the disc is back it prints
 * the request on every pass and waits for a PlayStation 2 CD (disc type 18)
 * that holds the boot file. */
static inline void iosCdvdDiskReadyBlock(void)
{
    if (sceCdDiskReady(1) != 2) {
        sceCdlFILE fp;
        char file[32];
        strcpy(file, "SCUS_971.13");
        iosCdvdChgFileName(file);
        do {
            debug_StdPrintfDummy("wait insert ico disk\n");
            sceCdDiskReady(0);
        } while (sceCdGetDiskType() != 18 || sceCdSearchFile(&fp, file) == 0);
    }
}
#else
static void iosCdvdStManager(void)
{
    char buf[128];
    char buf2[256];
    CdStReq *req;
    char *p;
    int n;
    unsigned int err;
    int mode;

    stReq.state = 0;
    iosMsgQueueCreate(&stReqQ, stReqRing, 1);
    iosMsgQueueCreate(&stAckQ, stAckRing, 1);

    while (1) {
        req = &stReq;
        mode = 0;
        if (req->state != 1) {
            mode = 1;
        }
        if (iosMsgRecv(&stReqQ, (int *)&req, mode) == -1) {
            if (req->state != 1) {
                sprintf(buf, "stream mode error %d\n", req->state);
                debug_assertMessage(__FILE__, LN(518, 513, 518, 518, 518, 518, 518, 518), buf);
                __assert(__FILE__, LN(518, 513, 518, 518, 518, 518, 518, 518), "e");
            }
            if (req->readPos > req->writePos) {
                n = req->readPos - req->writePos;
            } else if (req->readPos < req->writePos || req->count == 0) {
                n = req->size - req->writePos;
            } else {
                n = 0;
                if (req->count != req->size) {
                    sprintf(buf2, "stream size illigual %d\n", req->count);
                    debug_assertMessage(__FILE__, LN(546, 541, 546, 546, 546, 546, 546, 546), buf2);
                    __assert(__FILE__, LN(546, 541, 546, 546, 546, 546, 546, 546), "e");
                }
            }
            if (n > 16) {
                n = 16;
            }
            if (req->owner->left < n) {
                n = req->owner->left;
            }
            if (n != 0) {
                p = req->buf + (req->writePos << 11);
            retry:
                if (sceCdRead(req->owner->lsn, n, p, &req->owner->mode) == 0) {
                    sprintf(buf2, "read command fail\n");
                    debug_assertMessage(__FILE__, LN(569, 564, 569, 569, 569, 569, 569, 569), buf2);
                    __assert(__FILE__, LN(569, 564, 569, 569, 569, 569, 569, 569), "e");
                }
                sceCdSync(0);
                err = sceCdGetError();
                if ((int)err == -1) {
                    sceCdInit(0);
                    sceCdMmode(iosCdvdMediaType);
                    stDebugPrintError();
                    stDebugPrintStatus();
                    stDebugPrintMode();
                    if (0) {
                        debug_StdPrintfDummy("get error fail");
                    }
                }
                if (err >= 2) {
                    if (0) {
                        debug_StdPrintfDummy("st cd read error %d\n", err);
                    }
                    iosCdvdDiskReadyBlock();
                    goto retry;
                }
                if (stLoadEndWait != 0) {
                    iosMsgSend(&stAckQ, 1, 0);
                    stLoadEndWait = 0;
                }
                req->owner->lsn += n;
                req->owner->left -= n;
                req->writePos += n;
                req->count += n;
                if (req->writePos >= req->size) {
                    req->writePos = 0;
                }
            } else {
                req->state = 2;
            }
        } else {
            switch (req->command) {
            case 0:
            case 2:
                req->state = 1;
                break;
            case 1:
                iosMsgSend(&stAckQ, 2, 0);
                req->state = 0;
                break;
            }
        }
    }
}

/* The definition between the stream manager and the directory search.
 * Declared inline: iosCdvdMgrLoad, iosCdvdMgrPackLoad, iosCdvdManager and
 * iosCdvdDirectStOpen expand it, the stream manager above calls it, and the
 * out-of-line body goes to the end of the object.  Its two strings follow the
 * stream manager's in .rodata. */
static inline void iosCdvdDiskReadyBlock(void)
{
    if (sceCdDiskReady(1) != 2) {
        sceCdlFILE fp;
        char file[32];
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#if defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CN
        strcpy(file, "SCPS_550.01");
#else
#ifdef VERSION_CHN
        strcpy(file, "SCCS_400.05");
#else
        strcpy(file, "SCPS_560.01");
#endif
#endif
#else
        strcpy(file, "SCPS_110.03");
#endif
#else
        strcpy(file, "SCES_507.60");
#endif
        iosCdvdChgFileName(file);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#if defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CN
        debug_StdPrintfDummy("wait insert ico disk %s %s\n", "SCPS_550.01", file);
#else
#ifdef VERSION_CHN
        debug_StdPrintfDummy("wait insert ico disk %s %s\n", "SCCS_400.05", file);
#else
        debug_StdPrintfDummy("wait insert ico disk %s %s\n", "SCPS_560.01", file);
#endif
#endif
#else
        debug_StdPrintfDummy("wait insert ico disk %s %s\n", "SCPS_110.03", file);
#endif
#else
        debug_StdPrintfDummy("wait insert ico disk %s %s\n", "SCES_507.60", file);
#endif
        do {
            sceCdDiskReady(0);
        } while (sceCdGetDiskType() != cdDiskType || sceCdSearchFile(&fp, file) == 0);
    }
}
#endif
#endif

/* the search-cache lookup of a file's sector, which iosCdvdGetFileLsn and
 * iosCdvdBackGroundMgrAdd inline */
static inline int getFileLsn(char *name, int *size) /* derived name */
{
    int i;

    for (i = 0; i < srhBuffCnt; i++) {
        if (strcmp(name, iosCdvdSrhBuff[i].name) == 0)
            goto found;
    }
    debug_assert(__FILE__, LN(749, 744, 749, 483, 470, 458, 749, 749));
    __assert(__FILE__, LN(749, 744, 749, 483, 470, 458, 749, 749), "0");
found:
    *size = iosCdvdSrhBuff[i].size;
    return iosCdvdSrhBuff[i].lsn;
}

static void iosCdvdMgrSearchFile(IosCdvdHandle *self)
{
    /* The walk index stays in its stack slot and is re-read after every
     * strcmp: the directory cache it indexes is the table the cdvd thread
     * also fills, so the counter is volatile. */
    volatile int i;
    int r = 1;

    if (strlen(self->name) < 0x28) {
        for (i = 0; i < srhBuffCnt; i++) {
            r = strcmp(self->name, iosCdvdSrhBuff[i].name);
            if (r == 0) {
                break;
            }
        }
    } else {
        debug_StdPrintfDummy("iosCdvdMgrSearchFile: warning filename length over\n");
    }
    if (r == 0) {
        self->file.lsn = iosCdvdSrhBuff[i].lsn;
        self->file.size = iosCdvdSrhBuff[i].size;
    } else {
        self->result = 0;
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
        if (sceCdSearchFile((sceCdlFILE *)&self->file, self->name) == 0) {
#else
        if (sceCdSearchFile(&self->file, self->name) == 0) {
#endif
            self->result = 100;
        }
#if defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        /* On the Korean, Asian and Chinese discs the archive's header, which opens
         * DATA.DF on the Japanese disc, lies 153600 sectors (300 MB) into the file.
         * PAL's listing has seven code-less lines here (789-795), and every
         * assert line of these builds equals PAL's: the block is in PAL's
         * source, compiled out. */
        if (strcmp("\\DFDATAS\\DATA.DF;1", self->name) == 0) {
            self->file.lsn += 153600;
        }
#endif
        if (srhBuffCnt < 200) {
            iosCdvdSrhBuff[srhBuffCnt].lsn = self->file.lsn;
            iosCdvdSrhBuff[srhBuffCnt].size = self->file.size;
            strncpy(iosCdvdSrhBuff[srhBuffCnt].name, self->name, 0x28);
            srhBuffCnt++;
        } else {
            debug_StdPrintfDummy("iosCdvdMgrSearchFile: warning iosCdvdSrhBuff over\n");
        }
    }
}

#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
/* The stream is the library's (iosCdvdManager set its ring up once): the
 * preloaded sectors the stage manager left are skipped and the stream starts
 * only when the preload does not already hold the whole file. */
static inline void iosCdvdMgrStStart(IosCdvdHandle *self)
{
    int cnt = stagePreLoadSectorCnt;
    int lsn = self->file.lsn;

    stPreLoadCnt = cnt;
    self->buffCnt = 0;
    self->result = 0;
    if (lsn == stagePreLoadLsn) {
        lsn += cnt;
    } else {
        stPreLoadCnt = 0;
    }
    if ((stPreLoadCnt << 11) < self->file.size) {
        self->lsn = lsn;
        if (sceCdStStart(lsn, &self->mode) == 0) {
            self->result = sceCdGetError();
        }
    }
    self->inflate = open_inflate_handler(inflate_cd_read_func, self);
}
#else
/* The stream is the library's: the preloaded sectors the stage
 * manager left are skipped, sceCdStInit gets an 80-sector ring in IOP memory
 * and the stream starts only when the preload does not already hold the whole
 * file. */
static void iosCdvdMgrStStart(IosCdvdHandle *self)
{
    int cnt = stagePreLoadSectorCnt;
    int lsn = self->file.lsn;
    int mem;

    stPreLoadCnt = cnt;
    self->buffCnt = 0;
    self->result = 0;
    if (lsn == stagePreLoadLsn) {
        lsn += cnt;
    } else {
        stPreLoadCnt = 0;
    }
    mem = iosSifAllocIopHeapDebug(80 * 2048 + 16, __FILE__, 565);
    /* an allocation check compiled out of the retail build; its message
     * stays in .rodata */
    if (0) {
        debug_StdPrintfDummy("\nCan't alloc cd stream buff %d \n", 80 * 2048 + 16);
    }
    self->stMem = mem;
    self->stBuf = (mem + 15) & 0xFFFFFFF0;
    sceCdStInit(80, 5, (void *)((mem + 15) & 0xFFFFFFF0));
    if ((stPreLoadCnt << 11) < self->file.size) {
        self->lsn = lsn;
        if (sceCdStStart(lsn, &self->mode) == 0) {
            self->result = sceCdGetError();
        }
    }
    self->inflate = open_inflate_handler(inflate_cd_read_func, self);
}
#endif

static void iosCdvdMgrStStop(IosCdvdHandle *self)
{
    self->result = 0;
    if (sceCdStStop() == 0) {
        self->result = sceCdGetError();
    }
#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
    sceSifFreeIopHeap(self->stMem);
#endif
    close_inflate_handler(self->inflate);
}
#else
static void iosCdvdMgrStStart(IosCdvdHandle *self)
{
    int total;
    int rest;
    int cnt = stagePreLoadSectorCnt;
    int prelsn = stagePreLoadLsn;
    int lsn = self->file.lsn;

    stPreLoadCnt = cnt;
    self->buffCnt = 0;
    self->result = 0;
    if (lsn == prelsn) {
        lsn += cnt;
    } else {
        stagePreLoadSectorCnt = 0;
        stPreLoadCnt = 0;
    }
    stReq.owner = (IosCdvdHandle *)self;
    stReq.buf = stagePreLoadBuff;
    stReq.size = 0x380;
    stReq.count = stPreLoadCnt;
    stReq.writePos = stPreLoadCnt;
    if (stPreLoadCnt >= 0x380) {
        stReq.writePos = 0;
    }
    stReq.readPos = 0;
    self->lsn = lsn;
    total = (self->file.size - 1) >> 11;
    rest = lsn - self->file.lsn - 1;
    self->left = total - rest;
    stReq.command = 0;
    iosMsgSend(&stReqQ, (int)&stReq, 1);
    self->inflate = open_inflate_handler(inflate_cd_read_func, self);
}

static void iosCdvdMgrStStop(IosCdvdHandle *self)
{
    char buf[128];
    int msg;
    int pri;

    pri = iosThreadGetPri(0);
    iosThreadSetPri(0, 27);
    stReq.command = 1;
    iosMsgSend(&stReqQ, (int)&stReq, 1);
    if (stReq.state == 1) {
        sceCdBreak();
    }
    iosThreadSetPri(0, pri);
    iosMsgRecv(&stAckQ, &msg, 1);
    if (msg != 2) {
        sprintf(buf, "stream manager stop command error %d\n", msg);
        debug_assertMessage(__FILE__, LN(906, 896, 906, 906, 906, 906, 906, 906), buf);
        __assert(__FILE__, LN(906, 896, 906, 906, 906, 906, 906, 906), "e");
    }
    self->result = 0;
    close_inflate_handler(self->inflate);
}
#endif

/* a file name in the disc's form (a leading backslash, upper case, ";1"),
 * which iosCdvdChgFileName and the load paths inline */
static inline char *chgFileName(char *name) /* derived name */
{
    char buf[256];
    char *p = buf;
    char c;

    sprintf(buf, "\\%s;1", name);

    do {
        if ((c = *p) == '/') {
            *p = '\\';
        } else {
            *p = toupper(c);
        }
        p++;
    } while (*p != 0);
    return strcpy(name, buf);
}

static void iosCdvdMgrLoad(IosCdvdHandle *self)
{
    int rv;

    chgFileName(self->name);
    self->mode.trycount = 0;
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
    self->mode.spindlctrl = 1;
#else
    self->mode.spindlctrl = cdSpindlCtrl;
#endif
    self->mode.datapattern = 0;
    self->readBytes = 0;
    iosCdvdDiskReadyBlock();
    self->result = 0;
    iosCdvdMgrSearchFile(self);
    if (self->result != 0) {
        debug_StdPrintfDummy("file %s not found\n", self->name);
        return;
    }
    self->sectors = ((unsigned int)(self->file.size - 1) >> 11) + 1;
    iosCdvdMgrStStart(self);
    if (self->result != 0) {
        return;
    }
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
    debug_StdPrintfDummy("handler");
#else
    /* a print compiled out of the retail build; its string stays in
     * .rodata */
    if (0) {
        debug_StdPrintfDummy("handler");
    }
#endif
    if (self->handler != 0) {
        rv = (self->handler)(self, self->handlerArg);
        if (rv != 0) {
            self->result = 102;
        }
    }
    debug_StdPrintfDummy("read done\n");
    iosCdvdMgrStStop(self);
    if (self->result == 0) {
        self->result = 0;
    }
}

void temp_loadfunc(IosCdvdHandle *self, char *name, int size, int id, int kind, int word08, int seg)
{
    void *p = (void *)iosMallocDebug(ios_partition_seki, size, __FILE__,
                                     LN(1102, 1092, 1102, 828, 802, 790, 1102, 1102));

    iosCdvdHandlerRead(self, p, size);
    debug_StdPrintfDummy("temp_loadfunc::%s  (size:%d)(segid=%d)\n", name, size, seg);
    iosFree(p);
}

/* One entry of a .PAK archive's directory: the four words the loader passes
 * on and the member's name, 0x224 bytes per entry. */
typedef struct PackEnt { /* field names derived */
    int id;              /* 0x00, the loader's file number */
    int kind;            /* 0x04, the sound loaders' bank */
    int word08;          /* 0x08, passed on; no loader reads it */
    int size;            /* 0x0C */
    char name[532];      /* 0x10 */
} PackEnt;               /* derived name */

typedef void (*PackFunc)(IosCdvdHandle *self, char *name, int size, int id, int kind, int word08,
                         int seg);

/* the extension lookup, expanded inside the scan below */
static inline PackFunc findPackKind(char *ext, int *kind) /* derived name */
{
    int i;

#ifdef VERSION_JUN26
    for (i = 0; i < 25; i++) {
#else
    for (i = 0; i < 26; i++) {
#endif
        if (strcmp(ext, initFunc[i].ext) == 0) {
            *kind = i;
            return initFunc[i].func;
        }
    }
    *kind = -1;
    return 0;
}

/* the loader lookup, expanded inside iosCdvdMgrPackLoad */
static inline PackFunc getPackLoader(char *name, int *kind) /* derived name */
{
    int len;
    char *p;
    int i;

    inflateSec = 0;
    len = strlen(name);
    p = name + (len - 1);
    for (i = 0; i < len; i++, p--) {
        if (*p == '.') {
            p++;
            return findPackKind(p, kind);
        }
    }
    return 0;
}

/* Three prints are compiled out here: the file count, each member's name and
 * the load time.  Their format strings stay in .rodata after "try load %s\n",
 * and the timer and DMA status calls whose values only the prints used
 * stay. */
static void iosCdvdMgrPackLoad(IosCdvdHandle *self)
{
#ifdef VERSION_AUG6
    int start = GlobalTimer;
    float total = 0;
    float sec;
    PackEnt *pk;
    int seg;
#else
#ifdef VERSION_JUN26
    int start = GlobalTimer;
    float total = 0;
#else
    int start = lock_execIcoMisc;
#endif
#if defined(VERSION_NTSC) || defined(VERSION_AUG6)
    float total = 0;
#endif
    float sec;
#endif

    chgFileName(self->name);
    self->mode.trycount = 0;
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
    self->mode.spindlctrl = 1;
#else
    self->mode.spindlctrl = cdSpindlCtrl;
#endif
    self->mode.datapattern = 0;
    self->readBytes = 0;
    iosCdvdDiskReadyBlock();
    self->result = 0;
    iosCdvdMgrSearchFile(self);
    if (self->result != 0) {
        debug_StdPrintfDummy("file %s not found\n", self->name);
        return;
    }
    self->sectors = ((unsigned int)(self->file.size - 1) >> 11) + 1;
    iosCdvdMgrStStart(self);
    if (self->result != 0) {
        return;
    }
    /* The pack pass runs in its own scope: the two inlined helpers above have
     * released their stack buffers by here, so the header lands in the slot
     * the sprintf buffer used. */
    {
        int hdr[4];
        PackEnt *ent;
        int *num;
#ifdef VERSION_AUG6
        PackFunc f;
        int kind;
#else
        PackEnt *pk;
        PackFunc f;
        int kind;
        int seg;
#endif
        int size;
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
        float time;
#endif

        debug_StdPrintfDummy("try load %s\n", self->name);
        iosCdvdHandlerRead(self, hdr, 16);
        /* The entry count is the header's first word; the loop re-reads it
         * through this view after every member call. */
        num = hdr;
        debug_StdPrintfDummy("n=%d\n", *num);
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
        debug_StdPrintfDummy("------------------------------------------------files %d -----\n",
                             *num);
#else
        if (0) {
            debug_StdPrintfDummy("------------------------------------------------files %d -----\n",
                                 *num);
        }
#endif
        systemStatus[7] = *num;
        systemStatus[8] = 0;
        size = *num * sizeof(PackEnt);
        ent = (PackEnt *)iosMallocDebug(ios_partition_seki, size, __FILE__,
                                        LN(1174, 1164, 1174, 898, 872, 860, 1174, 1174));
        iosCdvdHandlerRead(self, ent, size);
        pk = ent;
        for (seg = 0; seg < *num; seg++, pk++) {
            debug_BeginTimer(3);
            f = getPackLoader(pk->name, &kind);
#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
            if (0) {
                debug_StdPrintfDummy("load %s\n", pk->name);
            }
#endif
            if (f != 0) {
                f(self, pk->name, pk->size, pk->id, pk->kind, pk->word08, self->seg);
            } else {
                temp_loadfunc(self, pk->name, pk->size, pk->id, pk->kind, pk->word08, self->seg);
            }
            debugCdvdLoadInfoSegAdd(self->seg, kind, pk->size);
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
            time = debug_GetTimerSec();
            total += time;
            debug_StdPrintfDummy("file id %s %d time %f read %d \n", pk->name, pk->size, time,
                                 self->readBytes);
            debug_StdPrintfDummy("inflate time %f\n", inflateSec);
#endif
        }
        iosFree(ent);
    }
    sec = debug_GetTimerSec();
    SgGetDmaTransferStatus(1);
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    debug_StdPrintfDummy("load time %d %f Sec\n", GlobalTimer - start, total + sec);
#else
    debug_StdPrintfDummy("load time %d %f Sec\n", lock_execIcoMisc - start, total + sec);
#endif
#else
    if (0) {
        debug_StdPrintfDummy("load time %d %f Sec\n", lock_execIcoMisc - start, sec);
    }
#endif
    debug_StdPrintfDummy("read done\n");
    iosCdvdMgrStStop(self);
    iosCdvdBackGroundMgr();
    if (self->result == 0) {
        self->result = 0;
    }
#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
}

static int iosCdStRead(unsigned int n, int *buf, int flag, int *result, char *self)
{
    char msgbuf[128];
    int msg;
    CdStReq *req = &stReq;
    int pri = iosThreadGetPri(0);
    int total = 0;
    int size;
    int bytes;

    while (n != 0) {
        iosThreadSetPri(0, 27);
        if (req->readPos + n > req->size) {
            size = req->size - req->readPos;
        } else {
            size = n;
        }
        if (flag == 0) {
            size = req->count;
        } else {
            while (req->count < size) {
                stLoadEndWait = 1;
                iosMsgRecv(&stAckQ, &msg, 1);
                if (msg != 1) {
                    sprintf(msgbuf, "stream manager load end command error %d\n", msg);
                    debug_assertMessage(__FILE__,
                                        LN(1304, 1294, 1304, 1304, 1304, 1304, 1304, 1304), msgbuf);
                    __assert(__FILE__, LN(1304, 1294, 1304, 1304, 1304, 1304, 1304, 1304), "e");
                }
            }
        }
        if (size != 0) {
            bytes = size << 11;
            memcpy((char *)buf, (char *)((req->readPos << 11) + (int)req->buf), bytes);
            if (req->readPos + size >= req->size) {
                req->readPos = 0;
            } else {
                req->readPos = req->readPos + size;
            }
            req->count -= size;
            buf += bytes;
            n -= size;
            total += size;
            if (stReq.state == 2) {
                stReq.command = 2;
                iosMsgSend(&stReqQ, (int)&stReq, 1);
            }
        }
        iosThreadSetPri(0, pri);
    }
    return total;
#endif
}

/* The read-retry sleep: IosCdvdMgrSleep marks the cdvd thread asleep, as
   cdWait and iosCdvdManager set it around their own sleeps. */
static inline void cdvdSleep(void) /* derived name */
{
    IosCdvdMgrSleep = 1;
    iosThreadSleep();
    IosCdvdMgrSleep = 0;
}

#ifdef VERSION_JUN26
/* The stream read: on a drive error the stream is stopped, the disc waited
 * for and the stream restarted at the handle's sector. */
static inline int iosCdStRead(unsigned int n, int *buf, int flag, int *result, IosCdvdHandle *self)
{
    int r;

    do {
        r = sceCdStRead(n, buf, flag, result);
        if (*result == 0) {
            break;
        }
        debug_StdPrintfDummy("out %d\n", r);
        sceCdStStop();
        while (sceCdDiskReady(1) != 2) {
            cdvdSleep();
        }
        sceCdStStart(self->lsn, &self->mode);
    } while (1);
    self->lsn += r;
    return r;
}
#endif

#if defined(VERSION_NTSC) || defined(VERSION_AUG6)
/* The stream read: on a drive error the stream is stopped, the disc waited
 * for and the stream restarted at the handle's sector. */
static inline int iosCdStRead(unsigned int n, int *buf, int flag, int *result, IosCdvdHandle *self)
{
    int r;

    do {
        r = sceCdStRead(n, buf, flag, result);
        if (*result == 0) {
            break;
        }
        debug_StdPrintfDummy("out %d\n", r);
        sceCdStStop();
        while (sceCdDiskReady(1) != 2) {
            cdvdSleep();
        }
        sceCdStStart(self->lsn, &self->mode);
    } while (1);
    self->lsn += r;
    return r;
}

/* self is the cdvd handle: the result word the stream read is handed, the
   bytes consumed, readSectorCnt and buffCnt, the sectors still to stream and
   the 32 KB sector buffer.  The sectors the stage manager preloaded are
   taken first, and the preload ring is refilled behind them; ofs is where in
   the buffer the stream's sectors follow the preloaded ones. */
void iosCdvdHandlerReadNoInflate(IosCdvdHandle *self, void *buf, int n)
{
    int total = n;
    int ofs = 0;
    int cnt;
    int size;
    int rest;
    int sz;

    while (n > 0) {
        if (self->buffCnt == 0) {
            cnt = ((unsigned int)self->sectors > 15) ? 16 : self->sectors;
            if (stPreLoadCnt != 0) {
                if (stPreLoadCnt >= cnt) {
                    self->readSectorCnt = cnt;
                    size = cnt << 11;
                    stPreLoadCnt -= cnt;
                    cnt = 0;
                } else {
                    self->readSectorCnt = stPreLoadCnt;
                    ofs = stPreLoadCnt << 11;
                    cnt -= stPreLoadCnt;
                    stPreLoadCnt = 0;
                    size = ofs;
                }
                memcpy(self->buf, stagePreLoadBuff + stagePreLoadReadOffset, size);
                stagePreLoadReadOffset += size;
                self->sectors -= self->readSectorCnt;
                rest = stagePreLoadReadOffset - stagePreLoad2ndReadOffset;
                if (self->sectors - stPreLoadCnt - stagePreLoad2ndReadOffset / 2048 > 0 &&
                    rest > 32768) {
                    FlushCache(0);
                    stagePreLoad2ndReadOffset +=
                        iosCdStRead(rest / 2048,
                                    (int *)(stagePreLoadBuff + stagePreLoad2ndReadOffset), 0,
                                    &self->result, self)
                        << 11;
                } else {
                    debug_StdPrintfDummy("skip !!!!");
                }
                if (stPreLoadCnt == 0) {
                    debug_StdPrintfDummy("RING %d\n", stagePreLoad2ndReadOffset);
                    stPreLoadCnt = stagePreLoad2ndReadOffset / 2048;
                    stagePreLoad2ndReadOffset = 0;
                    stagePreLoadReadOffset = 0;
                }
            } else {
                ofs = 0;
            }
            if (cnt != 0) {
                FlushCache(0);
                while ((self->readSectorCnt = iosCdStRead(cnt, (int *)(self->buf + ofs), 0,
                                                          &self->result, self)) == 0) {
                    cdvdSleep();
                }
                self->sectors -= self->readSectorCnt;
            }
        }
        sz = n;
        if (sz > (self->readSectorCnt << 11) - self->buffCnt) {
            sz = (self->readSectorCnt << 11) - self->buffCnt;
        }
        memcpy(buf, self->buf + self->buffCnt, sz);
        self->buffCnt += sz;
        if ((unsigned int)self->buffCnt >= (unsigned int)(self->readSectorCnt << 11)) {
            self->buffCnt = 0;
        }
        buf += sz;
        n -= sz;
    }
    self->readBytes += total;
}
#else
/* self is the cdvd handle: the result word iosCdStRead is handed, the bytes
   consumed, readSectorCnt and buffCnt (the assert format names both), the
   sectors still to stream and the 32 KB sector buffer.  buf is advanced in
   place.  ofs is the byte offset in the buffer the sectors are read to, zero
   because a read only happens once the buffer is drained. */
#ifdef VERSION_JUN26
void iosCdvdHandlerReadNoInflate(IosCdvdHandle *self, void *buf, int n);

/* self is the cdvd handle: the result word the stream read is handed, the
   bytes consumed, readSectorCnt and buffCnt, the sectors still to stream and
   the 32 KB sector buffer.  The sectors the stage manager preloaded are
   taken first, and the preload ring is refilled behind them; ofs is where in
   the buffer the stream's sectors follow the preloaded ones. */
void iosCdvdHandlerReadNoInflate(IosCdvdHandle *self, void *buf, int n)
{
    int total = n;
    int ofs = 0;
    int cnt;
    int size;
    int rest;
    int sz;

    while (n > 0) {
        if (self->buffCnt == 0) {
            cnt = ((unsigned int)self->sectors > 15) ? 16 : self->sectors;
            if (stPreLoadCnt != 0) {
                if (stPreLoadCnt >= cnt) {
                    self->readSectorCnt = cnt;
                    size = cnt << 11;
                    stPreLoadCnt -= cnt;
                    cnt = 0;
                } else {
                    self->readSectorCnt = stPreLoadCnt;
                    ofs = stPreLoadCnt << 11;
                    cnt -= stPreLoadCnt;
                    stPreLoadCnt = 0;
                    size = ofs;
                }
                memcpy(self->buf, stagePreLoadBuff + stagePreLoadReadOffset, size);
                stagePreLoadReadOffset += size;
                self->sectors -= self->readSectorCnt;
                rest = stagePreLoadReadOffset - stagePreLoad2ndReadOffset;
                if (self->sectors - stPreLoadCnt - stagePreLoad2ndReadOffset / 2048 > 0 &&
                    rest > 32768) {
                    FlushCache(0);
                    stagePreLoad2ndReadOffset +=
                        iosCdStRead(rest / 2048,
                                    (int *)(stagePreLoadBuff + stagePreLoad2ndReadOffset), 0,
                                    &self->result, self)
                        << 11;
                } else {
                    debug_StdPrintfDummy("skip !!!!");
                }
                if (stPreLoadCnt == 0) {
                    debug_StdPrintfDummy("RING %d\n", stagePreLoad2ndReadOffset);
                    stPreLoadCnt = stagePreLoad2ndReadOffset / 2048;
                    stagePreLoad2ndReadOffset = 0;
                    stagePreLoadReadOffset = 0;
                }
            } else {
                ofs = 0;
            }
            if (cnt != 0) {
                FlushCache(0);
                while ((self->readSectorCnt = iosCdStRead(cnt, (int *)(self->buf + ofs), 0,
                                                          &self->result, self)) == 0) {
                    cdvdSleep();
                }
                self->sectors -= self->readSectorCnt;
            }
        }
        sz = n;
        if (sz > (self->readSectorCnt << 11) - self->buffCnt) {
            sz = (self->readSectorCnt << 11) - self->buffCnt;
        }
        memcpy(buf, self->buf + self->buffCnt, sz);
        self->buffCnt += sz;
        if ((unsigned int)self->buffCnt >= (unsigned int)(self->readSectorCnt << 11)) {
            self->buffCnt = 0;
        }
        buf += sz;
        n -= sz;
    }
    self->readBytes += total;
}

void iosCdvdHandlerReadInflate(IosCdvdHandle *self, void *buf, int n);
#else
void iosCdvdHandlerReadNoInflate(IosCdvdHandle *self, void *buf, int n)
{
    int left = n;
    char msg[256];
    int sz;
    int r;
    int cnt;

    while (left > 0) {
        self->readSectorCnt = 0;
        if (self->buffCnt == 0) {
            cnt = ((unsigned int)self->sectors > 15) ? 16 : self->sectors;
            if (cnt != 0) {
                int ofs = 0;

                while ((r = iosCdStRead(cnt, (int *)(self->buf + ofs), 1, &self->result,
                                        (char *)self)) == 0) {
                    cdvdSleep();
                }
                self->readSectorCnt = self->readSectorCnt + r;
                self->sectors = self->sectors - self->readSectorCnt;
            }
        }
        if (self->buffCnt != 0) {
            sz = 32768 - self->buffCnt;
        } else {
            sz = self->readSectorCnt << 11;
        }
        if (sz == 0) {
            sprintf(msg, "CDVD read buff empty readSectorCnt:%d buffCnt%d\n", self->readSectorCnt,
                    self->buffCnt);
            debug_assertMessage(__FILE__, LN(1417, 1407, 1417, 1417, 1417, 1417, 1417, 1417), msg);
            __assert(__FILE__, LN(1417, 1407, 1417, 1417, 1417, 1417, 1417, 1417), "e");
        }
        if (sz >= left) {
            sz = left;
        }
        memcpy(buf, self->buf + self->buffCnt, sz);
        self->buffCnt = self->buffCnt + sz;
        if ((unsigned int)self->buffCnt > 32767) {
            self->buffCnt = 0;
        }
        left -= sz;
        buf += sz;
    }
    self->readBytes = self->readBytes + n;
}
#endif
#endif

void iosCdvdHandlerReadInflate(IosCdvdHandle *self, void *buf, int n)
{
    char *p;
    long long len;

    p = buf;
    while ((len = inflate(self->inflate, p, n)) > 0) {
        p += (int)len;
        n -= (int)len;
    }
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
    debug_StdPrintfDummy("iosCdvdHandlerReadInflate size %d\n", self->readBytes);
#endif
    if (len < 0) {
        debug_StdPrintfDummy("Decompression error\n");
    }
}

void iosCdvdHandlerRead(IosCdvdHandle *self, void *dst, int size)
{
    if (dst != 0) {
        if ((self->ctl.ll & 1) == 1) {
            iosCdvdHandlerReadInflate(self, dst, size);
        } else {
            iosCdvdHandlerReadNoInflate(self, dst, size);
        }
        return;
    }
    while (size > 0) {
        int n = (size < 0x401) ? size : 0x400;
        void *buf = skipBuf;
        if ((self->ctl.ll & 1) == 1) {
            iosCdvdHandlerReadInflate(self, buf, n);
        } else {
            iosCdvdHandlerReadNoInflate(self, buf, n);
        }
        size -= n;
    }
}

static int unifile_read_func(IosCdvdHandle *self, int arg)
{
    char work[32];
    int cnt;
    int lsn;

    iosCdvdHandlerRead(self, &cnt, 4);
    while (cnt-- > 0) {
        iosCdvdHandlerRead(self, work, 32);
        sprintf(self->name, "DFDATAS/%s", work);
        chgFileName(self->name);
        strcpy(iosCdvdSrhBuff[srhBuffCnt].name, self->name);
        iosCdvdHandlerRead(self, &lsn, 4);
        iosCdvdSrhBuff[srhBuffCnt].lsn = lsn / 2048 + self->file.lsn;
        iosCdvdHandlerRead(self, &iosCdvdSrhBuff[srhBuffCnt].size, 4);
        srhBuffCnt++;
    }
    return 1;
}

#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
/* The unifile request is a handle on the stack: it always loads the fixed
 * disc path "DFDATAS/DATA.DF", whose directory unifile_read_func reads into
 * the search cache. */
static inline void iosCdvdUnifileInfoGet(void)
{
    IosCdvdHandle unifile;

    unifile.ctl.ll &= ~1LL;
#ifdef VERSION_JUN26
    strcpy(unifile.name, "CUS97113/DFDATAS/DATA.DF");
#else
    strcpy(unifile.name, "DFDATAS/DATA.DF");
#endif
    unifile.handler = unifile_read_func;
    iosCdvdMgrLoad(&unifile);
}
#else
/* The 0x38 name column of a cdvd request is written 16 bytes at a time, so it
 * is typed as an 8-byte-aligned pair: the unifile request always loads the
 * fixed disc path "DFDATAS/DATA.DF", copied as two doublewords. */
typedef struct { /* field names derived */
    long long lo;
    long long hi;
} CdvdName16; /* derived name */

static void iosCdvdUnifileInfoGet(void)
{
    unifileHandle.ctl.ll &= ~1LL;
    *(CdvdName16 *)unifileHandle.name = *(CdvdName16 *)"DFDATAS/DATA.DF";
    unifileHandle.handler = unifile_read_func;
    iosCdvdMgrLoad(&unifileHandle);
}
#endif

int iosCdvdBackGroundMgrRunning = 0;

/* stThread is a 120-byte buffer, 8 bytes more than an IOSThread: typed as
   one, the object's .bss is 8 bytes shorter (measured) */

/* The cdvd manager thread, with iosCdvdDiskReadyBlock expanded in case 0.
   The reply buffer's block opens after the switch.  req is the request the
   switch dispatches on, held across case 0's calls; the default arm reads
   msg again.  The LoadEnd receivers never read the reply value. */
void iosCdvdManager(void)
{
    IosCdvdHandle *msg;
    IosCdvdHandle *req;

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    iosCdvd.stMem = (iosCdvd.stMem + 15) & 0xFFFFFFF0;
#endif
    sceCdInit(0);
    sceCdMmode(iosCdvdMediaType);
    sceFsReset();

#ifdef VERSION_NTSC
    iosCdvdBackGroundMgrInit();
    debug_StdPrintfDummy("CD MANAGER START");
#else
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    /* an allocation check compiled out of the retail build; its message
     * stays in .rodata */
    if (0) {
        debug_StdPrintfDummy("\nCan't alloc cd stream buff %d \n", 80 * 2048 + 16);
    }
    sceCdStInit(80, 5, (void *)iosCdvd.stMem);

    iosCdvdBackGroundMgrInit();
    debug_StdPrintfDummy("CD MANAGER START");
#else
    iosThreadCreate((IOSThread *)stThread, 6, iosCdvdStManager, 0, stStack, 16384, 27);
    iosThreadStart((IOSThread *)stThread);

    iosCdvdBackGroundMgrInit();
    /* the start banner, compiled out; its string stays in .rodata */
    if (0) {
        debug_StdPrintfDummy("CD MANAGER START");
    }
#endif
#endif

    iosMsgQueueCreate(&CdvdMsgQ, cdvdMsgRing, 2);
    iosMsgQueueCreate(&CdvdMsgQ_LoadEnd, cdvdLoadEndRing, 2);

    iosCdvdUnifileInfoGet();

    SignalSema(IosCdLock);

    while (1) {
        while (iosMsgRecv(&CdvdMsgQ, (int *)&msg, 0) == -1) {
            iosCdvdBackGroundMgrRunning = 1;
            iosCdvdBackGroundMgr();
            iosCdvdBackGroundMgrRunning = 0;
            IosCdvdMgrSleep = 1;
            iosThreadSleep();
            IosCdvdMgrSleep = 0;
        }
        req = msg;
        switch (req->ctl.i[1]) {
        case 0:
            iosCdvdDiskReadyBlock();
            req->result = 0;
            break;
        case 1:
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
            debug_StdPrintfDummy("load");
            iosCdvdMgrLoad(msg);
#else
            /* a print compiled out of the retail build; its string stays in
             * .rodata */
            if (0) {
                debug_StdPrintfDummy("load");
            }
            iosCdvdMgrLoad(req);
#endif
            break;
        case 2:
            iosCdvdMgrPackLoad(req);
            break;
        default:
            debug_StdPrintfDummy("iosMcManager: recv command %d error.", msg->ctl.i[1]);
            break;
        }
        {
            char reply[33216];
            iosMsgSend(&CdvdMsgQ_LoadEnd, (int)reply, 0);
        }
    }
}

void iosCdvdDiskReady(int req)
{
    union IosCdvdCtl *p = (union IosCdvdCtl *)req;
    p->i[1] = 0;
    iosMsgSend(&CdvdMsgQ, req, 0);
}

void iosCdvdLoad(int req, int inflate)
{
    union IosCdvdCtl *p = (union IosCdvdCtl *)req;
    p->i[1] = 1;
    p->ll = (p->ll & ~1LL) | (inflate & 1);
    iosMsgSend(&CdvdMsgQ, req, 0);
}

static void iosCdvdPackLoad(IosCdvdHandle *cdvd)
{
    cdvd->ctl.i[1] = 2;
    iosMsgSend(&CdvdMsgQ, (int)cdvd, 0);
}

#ifdef VERSION_JUN26
/* The rest of the .sdata run, after iosCdvdManager's strings: the saved
   system parameter word cdWait restores after a drive recovery and the flag
   that it is saved, inflateSec (iosCdvdMgrPackLoad's word, 0x679A30) and the
   stream motion late count streamMotionManager keeps.  This build has two
   words here where PAL has four: PAL's background read and retry counts and
   its stream load-end wait flag are not in the demo's .sdata. */
static int cdWaitParamSet = 0; /* derived name */

static int cdWaitParamSave = 0; /* derived name */

float inflateSec = 0;

int iosCdvdStDelayCnt = 0; /* derived name */

typedef int (*BgFunc)(CdvdBgReq *self, void *arg);
#endif

#ifdef VERSION_NTSC
CdvdBgReq *iosCdvdBackGroundMgrAdd(const char *name, void *readFunc, void *readArg, void *readyFunc,
                                   void *resumeFunc, void *cbArg, void *closeFunc, void *closeArg)
{
    char buf[256];
    int size;
    int i;
    CdvdBgReq *bg;
    char *p;

    for (i = 0; i < 7; i++) {
        if (bgReqTable[i].name[0] == 0)
            goto found;
    }
    for (i = 0; i < 7; i++) {
        debug_StdPrintfDummy("** %d %s %p\n", i, bgReqTable[i].name, bgReqTable[i].readFunc);
    }
    debug_assert(__FILE__, LN(1571, 1571, 1571, 1571, 1571, 1571, 1571, 1571));
    __assert(__FILE__, LN(1571, 1571, 1571, 1571, 1571, 1571, 1571, 1571), "0");
found:
    bg = &bgReqTable[i];
    bg->flags.busy = 1;
    bg->flags.del = 0;
    bg->flags.noPause = 0;
    bg->flags.ready = 1;
    strcpy(bg->name, name);
    bg->readFunc = readFunc;
    bg->readArg = readArg;
    bg->readyFunc = readyFunc;
    bg->resumeFunc = resumeFunc;
    bg->cbArg = cbArg;
    bg->closeFunc = closeFunc;
    bg->closeArg = closeArg;
    p = strrchr(bg->name, '/');
    if (p != 0) {
        p = p + 1;
    } else {
        p = bg->name;
    }
    sprintf(buf, "DFDATAS/%s", p);
    chgFileName(buf);
    bg->lsn = getFileLsn(buf, &size);
    bg->size = size;
    debug_StdPrintfDummy("%s lsn:%d handler:%p\n", buf, bg->lsn, readFunc);
    bg->pos = 0;
    bg->flags.busy = 0;
    return bg;
}
#else
CdvdBgReq *iosCdvdBackGroundMgrAdd(const char *name, void *readFunc, void *readArg, void *readyFunc,
                                   void *resumeFunc, void *cbArg, void *closeFunc, void *closeArg)
{
    char buf[256];
    int size;
    int i;
    CdvdBgReq *bg;
    char *p;

    for (i = 0; i < 7; i++) {
        if (bgReqTable[i].name[0] == 0)
            goto found;
    }
    for (i = 0; i < 7; i++) {
#ifdef VERSION_AUG6
        debug_StdPrintfDummy("** %d %s %p\n", i, bgReqTable[i].name, bgReqTable[i].readFunc);
    }
    debug_assert(__FILE__, LN(749, 744, 749, 483, 1545, 749, 749, 749));
    __assert(__FILE__, LN(749, 744, 749, 483, 1545, 749, 749, 749), "0");
#else
#ifdef VERSION_JUN26
        debug_StdPrintfDummy("** %d %s %p\n", i, bgReqTable[i].name, bgReqTable[i].readFunc);
    }
    debug_assert(__FILE__, LN(749, 744, 749, 483, 470, 1533, 749, 749));
    __assert(__FILE__, LN(749, 744, 749, 483, 470, 1533, 749, 749), "0");
#else
        /* the table print, compiled out of the retail build: its format string
         * stays and the countdown is left empty */
        if (0) {
            debug_StdPrintfDummy("** %d %s %p\n", i, bgReqTable[i].name, bgReqTable[i].readFunc);
        }
    }
    debug_assert(__FILE__, LN(1890, 1880, 1890, 1890, 1890, 1890, 1890, 1890));
    __assert(__FILE__, LN(1890, 1880, 1890, 1890, 1890, 1890, 1890, 1890), "0");
#endif
#endif
found:
    bg = &bgReqTable[i];
    bg->flags.busy = 1;
    bg->flags.del = 0;
    bg->flags.noPause = 0;
    bg->flags.ready = 1;
    strcpy(bg->name, name);
    bg->readFunc = readFunc;
    bg->readArg = readArg;
    bg->readyFunc = readyFunc;
    bg->resumeFunc = resumeFunc;
    bg->cbArg = cbArg;
    bg->closeFunc = closeFunc;
    bg->closeArg = closeArg;
    p = strrchr(bg->name, '/');
    if (p != 0) {
        p = p + 1;
    } else {
        p = bg->name;
    }
    sprintf(buf, "DFDATAS/%s", p);
    chgFileName(buf);
    bg->lsn = getFileLsn(buf, &size);
    bg->size = size;
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    debug_StdPrintfDummy("%s lsn:%d handler:%p\n", buf, bg->lsn, readFunc);
#else
    /* a print compiled out of the retail build; its string stays in
     * .rodata */
    if (0) {
        debug_StdPrintfDummy("%s lsn:%d handler:%p\n", buf, bg->lsn, readFunc);
    }
#endif
    bg->pos = 0;
    bg->flags.busy = 0;
    return bg;
}
#endif

#ifdef VERSION_JUN26
static void iosCdvdBackGroundMgr(void)
{
    sceCdlFILE fp;
    char file[32];
    CdvdBgReq *bg = bgReqTable;
    int i;
    int pause = 0;
    BgFunc func;

    switch (bgDriveState) {
    case 0:
        if (sceCdDiskReady(1) == 2) {
            break;
        }
        bgDriveState = 1;
        cdWaitParamSave = systemStatus[0x14 / 4];
    case 1:
        bg = bgReqTable;
        for (i = 0; i < 7; i++, bg++) {
            if (bg->name[0] == 0)
                continue;
            if (bg->readyFunc != 0) {
                (bg->readyFunc)(bg, bg->cbArg, bg->flags.ready);
                bg->flags.ready = 0;
            }
            if (bg->flags.noPause == 0) {
                pause++;
            }
        }
        if (pause != 0) {
            iosPadDisable();
            systemStatus[0x14 / 4] = 1;
            cdWaitParamSet = 1;
        }
        strcpy(file, "CUS97113\\SCUS_971.13");
        chgFileName(file);
        if (sceCdDiskReady(1) == 2 && sceCdGetDiskType() == 18 && sceCdSearchFile(&fp, file) != 0) {
            bg = bgReqTable;
            for (i = 6; i >= 0; i--, bg++) {
                if (bg->name[0] == 0)
                    continue;
                bg->flags.ready = 1;
                if (bg->resumeFunc != 0) {
                    (bg->resumeFunc)(bg, bg->cbArg);
                }
            }
            bgDriveState = 2;
            if (cdWaitParamSet != 0) {
                iosPadEnable();
                cdWaitParamSet = 0;
                systemStatus[0x14 / 4] = cdWaitParamSave;
            }
        }
        return;
    case 2:
        bgDriveState = 0;
        break;
    }
    bg = bgReqTable;
    for (i = 6; i >= 0; i--, bg++) {
        if (bg->name[0] == 0 || bg->flags.busy)
            continue;
        bgRunning = (int)bg;
        if (bg->flags.del == 0) {
            if ((func = bg->readFunc) != 0) {
                if (func(bg, bg->readArg) > 0)
                    bg->readFunc = 0;
            }
        } else {
            if ((func = bg->closeFunc) != 0)
                func(bg, bg->closeArg);
            bg->name[0] = 0;
        }
        bgRunning = 0;
    }
}
#else
/* The rest of the .sdata run, after iosCdvdManager's strings: the saved
   system parameter word cdWait restores after a drive recovery and the flag
   that it is saved, the background read and read retry counts, the stream
   motion late count streamMotionManager keeps, and inflateSec. */
static int cdWaitParamSet = 0; /* derived name */

static int cdWaitParamSave = 0; /* derived name */

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
float inflateSec = 0;

typedef int (*BgFunc)(CdvdBgReq *self, void *arg);

static void iosCdvdBackGroundMgr(void)
{
    sceCdlFILE fp;
    char file[32];
    CdvdBgReq *bg = bgReqTable;
    int i;
    int pause = 0;
    BgFunc func;

    switch (bgDriveState) {
    case 0:
        if (sceCdDiskReady(1) == 2) {
            break;
        }
        bgDriveState = 1;
        cdWaitParamSave = systemStatus[0x14 / 4];
    case 1:
        bg = bgReqTable;
        for (i = 0; i < 7; i++, bg++) {
            if (bg->name[0] == 0)
                continue;
            if (bg->readyFunc != 0) {
                (bg->readyFunc)(bg, bg->cbArg, bg->flags.ready);
                bg->flags.ready = 0;
            }
            if (bg->flags.noPause == 0) {
                pause++;
            }
        }
        if (pause != 0) {
            iosPadDisable();
            systemStatus[0x14 / 4] = 1;
            cdWaitParamSet = 1;
        }
        strcpy(file, "SCUS_971.13");
        chgFileName(file);
        if (sceCdDiskReady(1) == 2 && sceCdGetDiskType() == 18 && sceCdSearchFile(&fp, file) != 0) {
            bg = bgReqTable;
            for (i = 6; i >= 0; i--, bg++) {
                if (bg->name[0] == 0)
                    continue;
                bg->flags.ready = 1;
                if (bg->resumeFunc != 0) {
                    (bg->resumeFunc)(bg, bg->cbArg);
                }
            }
            bgDriveState = 2;
            if (cdWaitParamSet != 0) {
                iosPadEnable();
                cdWaitParamSet = 0;
                systemStatus[0x14 / 4] = cdWaitParamSave;
            }
        }
        return;
    case 2:
        bgDriveState = 0;
        break;
    }
    bg = bgReqTable;
    for (i = 6; i >= 0; i--, bg++) {
        if (bg->name[0] == 0 || bg->flags.busy)
            continue;
        bgRunning = (int)bg;
        if (bg->flags.del == 0) {
            if ((func = bg->readFunc) != 0) {
                if (func(bg, bg->readArg) > 0)
                    bg->readFunc = 0;
            }
        } else {
            if ((func = bg->closeFunc) != 0)
                func(bg, bg->closeArg);
            bg->name[0] = 0;
        }
        bgRunning = 0;
    }
}
#else
static int bgReadCnt = 0; /* derived name */

static int bgReadRetryCnt = 0; /* derived name */

int iosCdvdStDelayCnt = 0; /* derived name */

float inflateSec = 0;

#ifdef VERSION_NTSC
static void cdWait(int *busy)
{
    sceCdlFILE fp;
    char file[32];
    CdvdBgReq *self;
    int r;

    IosCdvdMgrSleep = 1;
    iosThreadSleep();
    IosCdvdMgrSleep = 0;
    while (1) {
        self = (CdvdBgReq *)bgRunning;
        switch (bgDriveState) {
        case 0:
            if (sceCdStatus() != 1) {
                break;
            }
            bgDriveState = 1;
            cdWaitParamSave = systemStatus[0x14 / 4];
        case 1:
            if (self->readyFunc != 0) {
                (self->readyFunc)(self, self->cbArg, self->flags.ready);
                self->flags.ready = 0;
            }
            if (self->flags.noPause == 0) {
                iosPadDisable();
                systemStatus[0x14 / 4] = 1;
                cdWaitParamSet = 1;
            }
            strcpy(file, "SCUS_971.13");
            chgFileName(file);
            r = sceCdDiskReady(1);
            if (r == 2 && sceCdGetDiskType() == 18 && sceCdSearchFile(&fp, file) != 0) {
                self->flags.ready = 1;
                if (self->resumeFunc != 0) {
                    (self->resumeFunc)(self, self->cbArg);
                }
                bgDriveState = r;
                if (cdWaitParamSet != 0) {
                    iosPadEnable();
                    cdWaitParamSet = 0;
                    systemStatus[0x14 / 4] = cdWaitParamSave;
                }
            }
            break;
        case 2:
            bgDriveState = 0;
            break;
        }
        if (bgDriveState == 0) {
            break;
        }
        *busy = 1;
        IosCdvdMgrSleep = 1;
        iosThreadSleep();
        IosCdvdMgrSleep = 0;
    }
}

/* The sync wait's drive check: a drive that still reports seeking (status
   18) after five syncs has failed the read; any other status starts the
   count again. */
static inline int cdSeekErrorCheck(int *cnt) /* derived name */
{
    int err = 0;
    int st;

    while ((st = sceCdStatus()) == -1) {
        cdWait(&err);
    }
    if (st == 18) {
        if ((*cnt)++ >= 5) {
            err = 1;
        }
    } else if (st != -1) {
        *cnt = 0;
    }
    return err;
}
#else
static void cdWait(int *busy)
{
    sceCdlFILE fp;
    char file[32];
    CdvdBgReq *self;
    int r;

    IosCdvdMgrSleep = 1;
    iosThreadSleep();
    IosCdvdMgrSleep = 0;
    while (1) {
        self = (CdvdBgReq *)bgRunning;
        switch (bgDriveState) {
        case 0:
            if (sceCdStatus() != 1) {
                break;
            }
            bgDriveState = 1;
            cdWaitParamSave = systemStatus[0x14 / 4];
        case 1:
            if (self->readyFunc != 0) {
                (self->readyFunc)(self, self->cbArg, self->flags.ready);
                self->flags.ready = 0;
            }
            if (self->flags.noPause == 0) {
                iosPadDisable();
                systemStatus[0x14 / 4] = 1;
                cdWaitParamSet = 1;
            }
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#if defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CN
            strcpy(file, "SCPS_550.01");
#else
#ifdef VERSION_CHN
            strcpy(file, "SCCS_400.05");
#else
            strcpy(file, "SCPS_560.01");
#endif
#endif
#else
            strcpy(file, "SCPS_110.03");
#endif
#else
            strcpy(file, "SCES_507.60");
#endif
            chgFileName(file);
            r = sceCdDiskReady(1);
            if (r == 2 && sceCdGetDiskType() == cdDiskType && sceCdSearchFile(&fp, file) != 0) {
                self->flags.ready = 1;
                if (self->resumeFunc != 0) {
                    (self->resumeFunc)(self, self->cbArg);
                }
                bgDriveState = r;
                if (cdWaitParamSet != 0) {
                    iosPadEnable();
                    cdWaitParamSet = 0;
                    systemStatus[0x14 / 4] = cdWaitParamSave;
                }
            }
            break;
        case 2:
            bgDriveState = 0;
            break;
        }
        if (bgDriveState == 0) {
            break;
        }
        *busy = 1;
        IosCdvdMgrSleep = 1;
        iosThreadSleep();
        IosCdvdMgrSleep = 0;
    }
}
#endif

int iosCdvdBackGroundRead(CdvdBgReq *self, void *buf, int size)
{
    int flag;
#ifdef VERSION_NTSC
    int cnt = 0;

    debug_StdPrintfDummy("lsn %d cnt %d size %d buf %p %s\n", self->lsn, self->pos, size, buf,
                         self->name);
#else

    /* a print compiled out of the retail build; its string stays in
     * .rodata */
    if (0) {
        debug_StdPrintfDummy("lsn %d cnt %d size %d buf %p %s\n", self->lsn, self->pos, size, buf,
                             self->name);
    }
#endif
    bgReadCnt++;
    while (1) {
        flag = 0;
#ifndef VERSION_NTSC
#ifdef VERSION_JPN
        while (sceCdStatus() != 10 || sceCdDiskReady(1) != 2) {
#else
        while ((iosCdvdMediaType == 1 && sceCdStatus() != 10) || sceCdDiskReady(1) != 2) {
#endif
            cdWait(&flag);
        }
#endif
        while (sceCdRead(self->lsn + self->pos / 2048, size / 2048, buf, &bgReadMode) == 0) {
            cdWait(&flag);
        }
        while (sceCdSync(1) != 0) {
#ifdef VERSION_NTSC
            if (cdSeekErrorCheck(&cnt) != 0) {
                flag = 1;
                break;
            }
#endif
            cdWait(&flag);
        }
        if (flag != 0) {
            bgReadRetryCnt++;
            while (sceCdBreak() == 0) {
                cdWait(&flag);
            }
        } else {
            if (sceCdGetError() != 0 && self->flags.noPause == 0) {
                while (sceCdBreak() == 0) {
                    cdWait(&flag);
                }
            } else {
                break;
            }
        }
        cdWait(&flag);
    }
    self->pos += size;
    return !(self->pos < self->size);
}

int iosCdvdBackGroundReadIOPm(CdvdBgReq *self, void *buf, int size)
{
    int flag;
#ifdef VERSION_NTSC
    int cnt = 0;

    debug_StdPrintfDummy("lsn %d cnt %d size %d iopbuf %p %s\n", self->lsn, self->pos, size, buf,
                         self->name);
#else

    /* the same print for the IOP buffer, compiled out */
    if (0) {
        debug_StdPrintfDummy("lsn %d cnt %d size %d iopbuf %p %s\n", self->lsn, self->pos, size,
                             buf, self->name);
    }
#endif
    bgReadCnt++;
    while (1) {
        flag = 0;
#ifndef VERSION_NTSC
#ifdef VERSION_JPN
        while (sceCdStatus() != 10 || sceCdDiskReady(1) != 2) {
#else
        while ((iosCdvdMediaType == 1 && sceCdStatus() != 10) || sceCdDiskReady(1) != 2) {
#endif
            cdWait(&flag);
        }
#endif
        while (sceCdReadIOPm(self->lsn + self->pos / 2048, size / 2048, buf, &bgReadMode) == 0) {
            cdWait(&flag);
        }
        while (sceCdSync(1) != 0) {
#ifdef VERSION_NTSC
            if (cdSeekErrorCheck(&cnt) != 0) {
                flag = 1;
                break;
            }
#endif
            cdWait(&flag);
        }
        if (flag != 0) {
            bgReadRetryCnt++;
            while (sceCdBreak() == 0) {
                cdWait(&flag);
            }
        } else {
            if (sceCdGetError() != 0 && self->flags.noPause == 0) {
                while (sceCdBreak() == 0) {
                    cdWait(&flag);
                }
            } else {
                break;
            }
        }
        cdWait(&flag);
    }
    self->pos += size;
    return !(self->pos < self->size);
}
#endif
#endif

void iosCdvdDirectStOpen(IosCdvdHandle *self)
{
    char buf[256];
    char *name;
#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
    int mem;
#endif

    name = strrchr(self->name, '/');
    if (name == 0) {
        name = self->name;
    } else {
        name = name + 1;
    }
    sprintf(buf, "DFDATAS/%s", name);
    strcpy(self->name, buf);
    chgFileName(self->name);
    self->mode.trycount = 0;
    self->mode.spindlctrl = 0;
    self->mode.datapattern = 0;
    self->readBytes = 0;
    iosCdvdDiskReadyBlock();
    self->result = 0;
    iosCdvdMgrSearchFile(self);
    self->sectors = ((unsigned int)(self->file.size - 1) >> 11) + 1;
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    sceCdStStart(self->file.lsn, &self->mode);
    self->stSize = self->file.size;
#else
    mem = iosSifAllocIopHeapDebug(576 * 2048 + 16, __FILE__,
                                  LN(2472, 2460, 2472, 2140, 2472, 2472, 2472, 2472));
    /* an allocation check compiled out of the retail build; its message
     * stays in .rodata */
    if (0) {
        debug_StdPrintfDummy("\nCan't alloc cd stream buff %d \n", 576 * 2048 + 16);
    }
    self->stMem = mem;
    self->stBuf = (mem + 15) & 0xFFFFFFF0;
    sceCdStInit(576, 36, (void *)((mem + 15) & 0xFFFFFFF0));
    sceCdStStart(self->file.lsn, &self->mode);
    self->stSize = self->file.size;
}

void iosCdvdDirectStClose(IosCdvdHandle *self)
{
    int err;
    self->result = 0;
    err = sceCdStStop();
    if (err == 0) {
        self->result = sceCdGetError();
    }
    sceSifFreeIopHeap(self->stMem);
#endif
}

/* The loop carries the next character in `c`, which the test assigns and
 * toupper reads. */
char *iosCdvdChgFileName(char *name)
{
    return chgFileName(name);
}

int iosCdvdGetFileLsn(char *name, int *size)
{
    return getFileLsn(name, size);
}

int iosCdvdSync(int msg)
{
    int local = msg;
    iosMsgRecv(&CdvdMsgQ_LoadEnd, &local, 1);
    return 1;
}

void iosCdvdLoadPackFile(int inflate, char *name, int seg)
{
    int buf[4];
    iosCdvd.ctl.ll = (iosCdvd.ctl.ll & ~1LL) | (inflate & 1);
    strcpy(iosCdvd.name, name);
    iosCdvd.seg = seg;
    iosCdvd.handler = 0;
    iosCdvd.handlerArg = 0;
    iosCdvdPackLoad(&iosCdvd);
    buf[0] = (int)&iosCdvd;
    iosMsgRecv(&CdvdMsgQ_LoadEnd, buf, 1);
}

int iosCdvdDiskStatusGet(void)
{
    return bgDriveState;
}

void iosCdvdBackGroundMgrDelete(CdvdBgReq *self)
{
    self->flags.del = 1;
}

int iosCdvdBackGroundMgrNotDiskReadyPauseSet(CdvdBgReq *req, int on)
{
    int *p = (int *)&req->flags;
    return *p = (*p & ~0x10) | ((on & 1) << 4);
}

int iosCdvdBackGroundMgrDeleteRequestGet(void)
{
    CdvdBgReq *p = bgReqTable;
    CdvdBgReq *limit = p + 7;
    int count = 0;
    do {
        if (p->name[0] != 0) {
            count += p->flags.del;
        }
        p++;
    } while ((int)p < (int)limit);
    return count;
}

int iosCdvdBackGroundMgrEntryNum(void)
{
    CdvdBgReq *p = bgReqTable;
    CdvdBgReq *limit = p + 7;
    int count = 0;
    do {
        char b = p->name[0];
        int new_count = count + 1;
        p++;
        if (b != 0) {
            count = new_count;
        }
    } while ((int)p < (int)limit);
    return count;
}

void iosCdvdBackGroundMgrSeek(CdvdBgReq *self, int val)
{
    self->pos = val;
}

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
int iosCdvdBackGroundRead(CdvdBgReq *self, void *buf, int size)
{
    int err;

    while (1) {
        sceCdRead(self->lsn + self->pos / 2048, size / 2048, buf, &bgReadMode);
        while (sceCdSync(1) != 0) {
            cdvdSleep();
        }
        err = sceCdGetError();
        if (err == 0 || self->flags.noPause != 0) {
            break;
        }
        debug_StdPrintfDummy("back ground cd read err %d\n", err);
#ifdef VERSION_JUN26
        iosCdvdBackGroundMgr();
        cdvdSleep();
#endif
    }
    self->pos += size;
    return !(self->pos < self->size);
}

int iosCdvdBackGroundReadIOPm(CdvdBgReq *self, void *buf, int size)
{
#ifdef VERSION_JUN26
    sceCdReadIOPm(self->lsn + self->pos / 2048, size / 2048, buf, &bgReadMode);
    while (sceCdSync(1) != 0) {
        cdvdSleep();
#else
    int err;

    while (1) {
        sceCdReadIOPm(self->lsn + self->pos / 2048, size / 2048, buf, &bgReadMode);
        while (sceCdSync(1) != 0) {
            cdvdSleep();
        }
        err = sceCdGetError();
        if (err == 0 || self->flags.noPause != 0) {
            break;
        }
        debug_StdPrintfDummy("back ground cd iop read err %d\n", err);
#endif
    }
    self->pos += size;
    return !(self->pos < self->size);
}
#endif

int iosCdvdBackGroundMgrGetRunning(void)
{
    return bgRunning;
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
}

void iosCdvdDirectStClose(IosCdvdHandle *self)
{
    int err;
    self->result = 0;
    err = sceCdStStop();
    if (err == 0) {
        self->result = sceCdGetError();
    }
#endif
}

int iosCdvdDirectStRead(IosCdvdHandle *stream, void *dst, int size, int *err)
{
    int local, result;
    *err = 0;
    result = sceCdStRead(size >> 11, dst, 1, &local) << 11;
    if (local != 0) {
        debug_StdPrintfDummy("cd read error %d\n", local);
        *err = 1;
    }
    return result;
}

/* The inflate handler's read callback (installed by iosCdvdMgrStStart): hand
 * the decoder at most as many bytes as are still left in the streamed file --
 * its total length at +0x13C minus the bytes already consumed at +0x28.  */
long long inflate_cd_read_func(void *buf, long long size, void *handle)
{
    IosCdvdHandle *self = handle;
    long long rest;
    long long len;

    rest = (unsigned int)(self->file.size - self->readBytes);

    if (rest < size)
        len = rest;
    else
        len = size;

    if (len != 0)
        iosCdvdHandlerReadNoInflate(self, buf, len);

    return len;
}

static void iosCdvdBackGroundMgrInit(void)
{
    CdvdBgReq *p = bgReqTable;
    int i;
    p += 6;
    for (i = 6; i >= 0; i--) {
        p->name[0] = 0;
        p--;
    }
    bgRunning = 0;
}

#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
typedef int (*BgFunc)(CdvdBgReq *self, void *arg);

static void iosCdvdBackGroundMgr(void)
{
    CdvdBgReq *bg = bgReqTable;
    int i;
    BgFunc func;

    for (i = 6; i >= 0; i--, bg++) {
        if (bg->name[0] == 0 || bg->flags.busy)
            continue;
        bgRunning = (int)bg;
        if (bg->flags.del == 0) {
            if ((func = bg->readFunc) != 0) {
                if (func(bg, bg->readArg) > 0)
                    bg->readFunc = 0;
            }
        } else {
            if ((func = bg->closeFunc) != 0)
                func(bg, bg->closeArg);
            bg->name[0] = 0;
        }
        bgRunning = 0;
    }
}
#endif
