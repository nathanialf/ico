#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
#include "gobj.h"
#include "kanbanBoot.h"
#else
#include "StageManager.h"
#include "layout_texture.h"
#include "gobj.h"
#include "kanbanBoot.h"

#if !defined(VERSION_JPN) && !defined(VERSION_KOR) && !defined(VERSION_CN) && !defined(VERSION_CHN)
#include <libscf.h>
#endif
#endif

#include "kanban.h"
#include "GsBase.h"
#include "main.h"
#include "Basic.h"

#if defined(VERSION_PAL) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
#include "debug.h"
#endif
#endif

/* .sdata: the boot sequence's step, the
   card check's step, the start request, the card retry count, the boot sign's
   done flag (PAL) and kanbanBootEnd. */
static int bootStep = 0; /* derived name */

static int mcCheckStep = 0; /* derived name */

static int bootStarted = 0; /* derived name */

#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
static int mcRetryCount = 10; /* derived name */

#if !defined(VERSION_JPN) && !defined(VERSION_KOR) && !defined(VERSION_CN) && !defined(VERSION_CHN)
static int bootKanbanDone = 0; /* derived name */
#endif
#endif

int kanbanBootEnd = 0;

inline void kanbanBootInit(void)
{
    bootStep = 0;
    systemStatus[11] = 0;
    kanbanBootEnd = 0;
    fadeStatus = 0;
    bootStarted = 0;
}

/* .bss: the boot-time memory-card request block */
static McMgr bootMcReq; /* derived name */

/* .sbss */
static Kanban *bootKanban; /* derived name */ /* the sign the boot sequence is showing */

static Kanban *bootKanbanSub; /* derived name */ /* the second sign shown beside it */

/* the sign id the card check picked: PAL 3 none, 0 ok, 4 full, -1 clear;
   JPN, KOR, CN and CHN 1 no card, 2 full */
static int mcKanbanId; /* derived name */

static int mcPort; /* derived name */ /* the card slot being checked, 0 then 1 */

#if defined(VERSION_PAL) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
static int bootVideoMode; /* derived name */ /* the video mode in force when the sign went up */
#endif
#endif

/* mcard.c's request entry points; they return iosMsgSend's result, which
   this TU reads only from iosMcSync: it declares the others void, which its
   calls pin, so it does not include mcard.h */
extern void iosMcChdirProduct(McMgr *mp);
extern int iosMcSync(McMgr *mp);

#if defined(VERSION_NTSC) || defined(VERSION_AUG6)
static int kanbanBootMcCheck(void)
{
    McMgr *mc = &bootMcReq;
    int ret = 0;

    switch (mcCheckStep) {
    case 0:
        bootKanbanSub = 0;
        /* fallthrough */
    case 1:
        mcPort = 0;
        mcKanbanId = 1;
        mcCheckStep++;
        /* fallthrough */
    case 2:
        fbKeep = 1;
        mc->port = mcPort;
        mc->slot = 0;
        mc->flags.ll &= ~2;
        iosMcChdirProduct(mc);
        mcCheckStep++;
        /* fallthrough */
    case 3:
        if (iosMcSync(mc) != 0) {
            mcCheckStep++;
        }
        break;
    case 4:
        if (mc->type == 2) {
            if (mc->format == 0 || mc->result == 0 || mc->free >= 360) {
                mcCheckStep = -1;
                break;
            }
            mcKanbanId = 2;
        }
        if (mcPort == 0) {
            mcPort = 1;
            mcCheckStep = 2;
        } else {
            mcCheckStep = 100;
        }
        break;
    case 100:
        fbKeep = 0;
        fadeStatus = 0;
        bootKanban = kanbanReqAdd(3, 2);
        if (bootKanbanSub != 0) {
            kanbanReqDel(bootKanbanSub);
        }
        bootKanbanSub = kanbanReqAdd(mcKanbanId, 1);
        mcCheckStep++;
        break;
    case 101:
        if (bootKanban->key != 1) {
            break;
        }
        if (bootKanban->layout->curItem == 5) {
            mcCheckStep = -1;
            break;
        }
        kanbanReqDelFade(bootKanbanSub);
        kanbanReqDelFade(bootKanban);
        mcCheckStep = 1;
        break;
    default:
        fbKeep = 0;
        fadeStatus = 0;
        ret = 1;
        break;
    }
    return ret;
}
#else
#if !defined(VERSION_JPN) && !defined(VERSION_KOR) && !defined(VERSION_JUN26)
#if !defined(VERSION_CN) && !defined(VERSION_CHN)
extern void iosMcLoadProductBlock(McMgr *mp);
#endif
#endif

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
static int kanbanBootMcCheck(void)
{
    McMgr *mc = &bootMcReq;
    int ret = 0;

    switch (mcCheckStep) {
    case 0:
        bootKanbanSub = 0;
        /* fallthrough */
    case 1:
        mcPort = 0;
        mcKanbanId = 1;
        mcCheckStep++;
        /* fallthrough */
    case 2:
        fbKeep = 1;
        mc->port = mcPort;
        mc->slot = 0;
        mc->flags.ll &= ~2;
        iosMcChdirProduct(mc);
        mcCheckStep++;
        /* fallthrough */
    case 3:
        if (iosMcSync(mc) != 0) {
            mcCheckStep++;
        }
        break;
    case 4:
        if (mc->type == 2) {
            if (mc->format == 0 || mc->result == 0 || mc->free >= 360) {
                mcCheckStep = -1;
                break;
            }
            mcKanbanId = 2;
        }
        if (mcPort == 0) {
            mcPort = 1;
            mcCheckStep = 2;
        } else {
            mcCheckStep = 90;
        }
        break;
    case 90:
        if (mcKanbanId == 1) {
            if (--mcRetryCount > 0) {
                mcCheckStep = 1;
                break;
            }
        }
        mcRetryCount = 0;
        mcCheckStep = 100;
        /* fallthrough */
    case 100:
        fbKeep = 0;
        fadeStatus = 0;
        bootKanban = kanbanReqAdd(3, 2);
        if (bootKanbanSub != 0) {
            kanbanReqDel(bootKanbanSub);
        }
        bootKanbanSub = kanbanReqAdd(mcKanbanId, 1);
        mcCheckStep++;
        break;
    case 101:
        if (bootKanban->key != 1) {
            break;
        }
#if defined(VERSION_KOR) || defined(VERSION_CHN)
#ifdef VERSION_CHN
        if (bootKanban->layout->curItem == 12) {
#else
        if (bootKanban->layout->curItem == 5) {
#endif
#else
        if (bootKanban->layout->curItem == 11) {
#endif
            mcCheckStep = -1;
            kanbanReqDelFade(bootKanbanSub);
            kanbanReqDelFade(bootKanban);
            break;
        }
        kanbanReqDelFade(bootKanbanSub);
        kanbanReqDelFade(bootKanban);
        mcCheckStep = 1;
        break;
    default:
        fbKeep = 0;
        fadeStatus = 0;
        ret = 1;
        break;
    }
    return ret;
}
#else
static int kanbanBootMcCheck(void)
{
    McMgr *mc = &bootMcReq;
#ifndef VERSION_JUN26
    McProductFile *r;
    int *lp;
    int lang;
#endif
    int ret = 0;

    switch (mcCheckStep) {
    case 0:
        bootKanbanSub = 0;
        /* fallthrough */
    case 1:
        mcPort = 0;
#ifdef VERSION_JUN26
        mcKanbanId = 1;
#else
        mcKanbanId = 3;
#endif
        mcCheckStep++;
        /* fallthrough */
    case 2:
        fbKeep = 1;
        mc->port = mcPort;
        mc->slot = 0;
        mc->flags.ll &= ~2;
        iosMcChdirProduct(mc);
        mcCheckStep++;
        /* fallthrough */
    case 3:
        if (iosMcSync(mc) != 0) {
            mcCheckStep++;
        }
        break;
    case 4:
        if (mc->type == 2) {
#ifdef VERSION_JUN26
            if (mc->format == 0 || mc->result == 0 || mc->free >= 256) {
                mcCheckStep = -1;
                break;
            }
            mcKanbanId = 2;
#else
            mcKanbanId = 0;
            if (mc->result == 0 && bootKanbanDone == 0) {
                mcCheckStep = 95;
                break;
            }
            if (mc->format == 0 || mc->result == 0 || mc->free >= 360) {
                mcCheckStep = 100;
                break;
            }
            mcKanbanId = 4;
#endif
        }
        if (mcPort == 0) {
            mcPort = 1;
            mcCheckStep = 2;
        } else {
#ifdef VERSION_JUN26
            mcCheckStep = 100;
        }
        break;
    case 100:
        fbKeep = 0;
        bootKanban = kanbanReqAdd(3, 2);
#else
            mcCheckStep = 90;
        }
        break;
    case 90:
        if (mcKanbanId == 3) {
            if (--mcRetryCount > 0) {
                mcCheckStep = 1;
                break;
            }
        }
        mcRetryCount = 0;
        mcCheckStep = 100;
        break;
    case 95:
        iosMcLoadProductBlock(mc);
        mcCheckStep++;
        break;
    case 96:
        if (iosMcSync(mc) == 0) {
            break;
        }
        if (mc->result != 0) {
            mcCheckStep = 100;
            break;
        }
        mcCheckStep++;
        r = &IosMcProductFile[mc->port];
        NonLinearCameraMove = r->cameraMove;
        systemStatus[0] = r->palMode;
        gsResetFunc(0);
        break;
    case 97:
        if (systemStatus[6] != 0) {
            break;
        }
        mcCheckStep = 190;
        break;
    case 100:
        if (systemStatus[6] != 0) {
            break;
        }
        mcCheckStep = 101;
        break;
    case 101:
        if (bootKanbanDone != 0) {
            mcCheckStep = 300;
            break;
        }
        mcKanbanId = -1;
        lang = sceScfGetLanguage();
        lp = &texLayout[0].defaultItem;
        switch (lang) {
        case 1:
            *lp = 26;
            break;
        case 2:
            *lp = 27;
            break;
        case 3:
            *lp = 30;
            break;
        case 4:
            *lp = 28;
            break;
        case 5:
            *lp = 29;
            break;
        }
        bootKanban = kanbanReqAdd(0, 2);
        mcCheckStep++;
        break;
    case 102:
        if (bootKanban->key != 1) {
            break;
        }
        switch (bootKanban->layout->curItem) {
        case 26:
            NonLinearCameraMove = 2;
            break;
        case 27:
            NonLinearCameraMove = 3;
            break;
        case 28:
            NonLinearCameraMove = 4;
            break;
        case 29:
            NonLinearCameraMove = 5;
            break;
        case 30:
            NonLinearCameraMove = 6;
            break;
        }
        kanbanReqDelFade(bootKanban);
        mcCheckStep = 190;
        bootKanbanDone = 1;
        break;
    case 190:
        mcCheckStep = 191;
        break;
    case 191:
        stgmgrForceSwitchWithFade(1, 255.0f, 0.0f);
        lt_switch_layout(7);
        /* fallthrough */
    case 192:
    case 193:
        mcCheckStep++;
        break;
    case 194:
        if (systemStatus[6] != 0) {
            break;
        }
        if (mcKanbanId != 0) {
            mcCheckStep = 200;
        } else {
            mcCheckStep = 300;
        }
        isysGObjActiveLink(0, 1);
        break;
    case 200:
        bootKanban = kanbanReqAdd(1, 2);
        bootVideoMode = systemStatus[0];
        mcCheckStep++;
        break;
    case 201:
        switch (bootKanban->layout->curItem) {
        case 33:
            systemStatus[0] = 1;
            break;
        case 34:
            systemStatus[0] = 0;
            break;
        }
        if (bootVideoMode != systemStatus[0]) {
            bootVideoMode = systemStatus[0];
            gsResetFunc(0);
        }
        if (bootKanban->key != 1) {
            break;
        }
        kanbanReqDelFade(bootKanban);
        mcCheckStep++;
        break;
    case 202:
        if (mcKanbanId != 0) {
            mcCheckStep = 1;
        } else {
            mcCheckStep = 300;
        }
        isysGObjActiveLink(0, 1);
        break;
    case 300:
        if (mcKanbanId == 0) {
            mcCheckStep = -1;
            break;
        }
        mcCheckStep = 301;
        /* fallthrough */
    case 301:
        fbKeep = 0;
        fadeStatus = 0;
        bootKanban = kanbanReqAdd(5, 2);
#endif
        if (bootKanbanSub != 0) {
            kanbanReqDel(bootKanbanSub);
        }
        bootKanbanSub = kanbanReqAdd(mcKanbanId, 1);
        mcCheckStep++;
        break;
#ifdef VERSION_JUN26
    case 101:
#else
    case 302:
#endif
        if (bootKanban->key != 1) {
            break;
        }
#ifdef VERSION_JUN26
        if (bootKanban->layout->curItem == 5) {
            mcCheckStep = -1;
            break;
        }
        kanbanReqDel(bootKanban);
#else
        if (bootKanban->layout->curItem == 41) {
            mcCheckStep = -1;
            kanbanReqDelFade(bootKanbanSub);
            kanbanReqDelFade(bootKanban);
            break;
        }
        kanbanReqDelFade(bootKanbanSub);
        kanbanReqDelFade(bootKanban);
#endif
        mcCheckStep = 1;
        break;
    default:
        fbKeep = 0;
#ifndef VERSION_JUN26
        fadeStatus = 0;
#endif
        ret = 1;
        break;
    }
    return ret;
}
#endif
#endif

static Kanban *waitKanban; /* derived name */ /* the "please wait" sign (CHN: the sign on show) */

static int waitTimer; /* derived name */ /* frames left on that sign */

void kanbanBootMain(void)
{
    switch (bootStep) {
    case 0:
        isysGObjActiveLink(0, 1);
        systemStatus[5] = 0;
        mcCheckStep = 0;
        bootStep++;
        /* fallthrough */
    case 1:
#ifdef VERSION_JUN26
        if (bootStarted == 0) {
            break;
        }
        bootStep++;
        /* fallthrough */
    case 2:
        waitKanban = kanbanReqAdd(0, 1);
#else
        if (bootStarted != 0) {
            bootStep++;
        }
        break;
    case 2:
#ifdef VERSION_CHN
        fbKeep = 0;
        fadeStatus = 0;
        waitKanban = kanbanReqAdd(4, 1);
        bootStep++;
        break;
    case 3:
        waitTimer = (60 - systemStatus[0] * 10) / systemStatus[1] * 5;
        bootStep++;
        /* fallthrough */
    case 4:
        waitTimer--;
        if (waitTimer != -1) {
            break;
        }
        kanbanReqAllDelFade();
        bootStep++;
        /* fallthrough */
    case 5:
#endif
        if (kanbanBootMcCheck() == 0) {
            return;
        }
        kanbanReqAllDelFade();
#if !defined(VERSION_PAL) && !defined(VERSION_JUN26)
        waitKanban = kanbanReqAdd(0, 1);
#else
        waitKanban = kanbanReqAdd(2, 1);
#endif
#endif
        bootStep++;
        break;
#ifdef VERSION_CHN
    case 6:
#else
    case 3:
#endif
#ifdef VERSION_JUN26
        waitTimer = (60 - systemStatus[0] * 10) / systemStatus[1] * 3;
        fbKeep = 0;
#else
        waitTimer = (60 - systemStatus[0] * 10) / systemStatus[1] * 5;
#endif
        bootStep++;
        /* fallthrough */
#ifdef VERSION_CHN
    case 7:
#else
    case 4:
#endif
        waitTimer--;
        if (waitTimer != -1) {
            break;
        }
        bootStep++;
        /* fallthrough */
#ifdef VERSION_CHN
    case 8:
#else
    case 5:
#endif
        if (systemStatus[6] != 0) {
            return;
        }
        bootStep++;
        break;
#ifdef VERSION_CHN
    case 9:
#else
    case 6:
#endif
        kanbanReqAllDelFade();
        bootStep++;
        break;
#ifdef VERSION_CHN
    case 10:
#else
    case 7:
#endif
        if (waitKanban->layout != 0) {
            return;
        }
        kanbanBootEnd = 1;
        bootStep++;
        break;
    }
}

inline void kanbanBootStart(void)
{
    bootStarted = 1;
}
