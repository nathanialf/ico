#include "st13c.h"
#include "StageManager.h"
#include "debug.h"
#include "layout_texture.h"
#include "pad.h"
#include "thread.h"
#include "gobj_process.h"
#include "obj_manager.h"
#include "adpcm_init.h"
#include "s_init.h"
#include "act-game.h"
#include "act.h"
#include "commonact.h"
#include "enemy_act.h"
#include "way_llf.h"
#include "camera-ico2.h"
#include "camera-root.h"
#include "fightSound.h"
#include "generator.h"

#ifdef VERSION_JUN26
#include "geometryManager.h"
#endif

#include "gflag.h"
#include "script.h"
#include "GsBase.h"
#include "StageAnimation.h"
#include "motionManager2.h"
#include "weapon.h"
#include <libvu0.h>
#include <string.h>
#include "e3.h"
#include "typedef.h"
#include "main.h"
#include "jimaku.h"

#if !defined(VERSION_NTSC) && !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
static void actSt13cHandSub(GObj *volatile self);
#endif

#ifdef VERSION_JUN26
/* .sbss: the flag each demo raises when it is over (this build keeps no boss
   generator word after it). */
static int demoEnd;
#else
/* the stage-animation number sets the contes play; two functions keep one
   in their frame as the scratch vector they hand scpPlayMotDir or
   DirectCallEnemy. */
typedef struct AnimSet { /* field names derived */
    int anim[5];         /* 0x00 */
} AnimSet;               /* derived name */

typedef struct AnimSet16 { /* field names derived */
    int anim[16];          /* 0x00 */
} AnimSet16;               /* derived name */

/* .sbss: the flag each demo raises when it is over, and the generator the boss
   fight calls through. */
static int demoEnd;

static GObj *bossGenerator; /* derived name */
#endif

/* .data: actor mail packets. */

#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
void actSt13cSleep(GObj *volatile self);
void actSt13cCageDown(GObj *volatile self);
void actSt13cCageFallReady(GObj *volatile self);
void actSt13cEnemy(GObj *volatile self);
void actSt13cEnemyNull(GObj *volatile self);
void actSt13cSekizo(GObj *volatile self);
void actSt13cSekizoJimaku(GObj *volatile self);
void actSt13cHand(GObj *volatile self);
void actSt13cGirlCarry(GObj *volatile self);
void actSt13cRescue(GObj *volatile self);
void actSt13cBuki(GObj *volatile self);
void actSt13cBmg1Event(int x);
void actSt13cSleepEvent(int x);

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
inline void actSt13cSleepChk(GObj *volatile self);
inline void actSt13cCageDownMain(GObj *volatile self);
inline void actSt13cCageDownSwitch(GObj *volatile self);
inline void actSt13cCage1stDownDemo(GObj *volatile self);
inline void actSt13cCageFallReadyChk(GObj *volatile self);
void actSt13cCageFallEvent(int x);
void actE3St13cSekizoEvent(int x);
inline void actSt13cSekizoJimakuChk(GObj *volatile self);
inline void actSt13cSekizoJimakuEff(GObj *volatile self);
inline void actSt13cGirlCarryAgainChk(GObj *volatile self);
inline void actSt13cRescueChk(GObj *volatile self);
void actSt13cBukiEvent(int x);
inline void actSt13cBukiChk(GObj *volatile self);
#else
void actSt13cSleepChk(GObj *volatile self);
void actSt13cCageDownMain(GObj *volatile self);
void actSt13cCageDownSwitch(GObj *volatile self);
void actSt13cCage1stDownDemo(GObj *volatile self);
void actSt13cCageFallReadyChk(GObj *volatile self);
void actSt13cCageFallEvent(int x);
void actE3St13cSekizoEvent(int x);
void actSt13cSekizoJimakuChk(GObj *volatile self);
void actSt13cSekizoJimakuEff(GObj *volatile self);
void actSt13cGirlCarryAgainChk(GObj *volatile self);
void actSt13cRescueChk(GObj *volatile self);
void actSt13cBukiEvent(int x);
void actSt13cBukiChk(GObj *volatile self);
#endif
#else
static ActMail bmg1_mes[2] = {{430}, {429}}; /* derived name */

static ActMail sleep_mes[2] = {{430}, {429}}; /* derived name */

static ActMail cageDownMain_mes[2] = {{406, actSt13cCageDownSwitch}, {429}}; /* derived name */

static ActMail cageDown_mes[2] = {{430}, {429}}; /* derived name */

static ActMail cageDownSwitch_mes[2] = {{430}, {429}}; /* derived name */

static ActMail cageFallReady_mes[2] = {{430}, {429}}; /* derived name */

static ActMail cageFall_mes[2] = {{430}, {429}}; /* derived name */

static ActMail cageFall2_mes[2] = {{430}, {429}}; /* derived name */

static ActMail sekizoJimaku_mes[2] = {{430}, {429}}; /* derived name */

static ActMail sekizo_mes[2] = {{430}, {429}}; /* derived name */

static ActMail girlCarry_mes[2] = {{430}, {429}}; /* derived name */

static ActMail girlCarryChk_mes[2] = {{430}, {429}}; /* derived name */

static ActMail girlCarryAgainChk_mes[2] = {{430}, {429}}; /* derived name */

static ActMail hand_mes[2] = {{430}, {429}}; /* derived name */

static ActMail rescue_mes[2] = {{430}, {429}}; /* derived name */

static ActMail buki_mes[2] = {{430}, {429}}; /* derived name */
#endif

/* .sdata: bmg and hand around the two scene streams, then a word no code
   uses, a shake and its volume. */
SqEntry *bmg = 0;

static SqEntry *st13c_adpcm = 0; /* derived name */

#ifdef VERSION_JUN26
SqEntry *hand = 0;
#else
static SqEntry *st13c_adpcm2 = 0; /* derived name */

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
static SqEntry *st13c_reserved = 0; /* derived name */
#else
SqEntry *hand = 0;
#endif
#endif

#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
void actSt13cInit(void)
{
#ifdef VERSION_JUN26
    if (gflagChk(19)) {
#else
    if (gflagChk(20)) {
#endif
        SetWayGroupActive(9, 0);
    }
}

void actSt13cEnd(void)
{
    if (gflagChk(29) == 0) {
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
        gflagOn(340);
    } else {
        gflagOff(340);
#else
        gflagOn(356);
    } else {
        gflagOff(356);
#endif
#else
        debug_StdPrintfDummy("BackStageOff\n");
        gflagOn(357);
#endif
    }
}
#else
static SqEntry *st13c_reserved = 0; /* derived name */

static int st13c_yure = 0; /* derived name */

static unsigned char st13c_yure_vol = 0; /* derived name */

void actSt13cInit(void)
{
    if (gflagChk(21)) {
        SetWayGroupActive(9, 0);
    }
}

void actSt13cEnd(void)
{
    if (gflagChk(31) == 0) {
        debug_StdPrintfDummy("BackStageOff\n");
        gflagOn(390);
    }
}
#endif

/* A 16-byte constant vector template: the float view carries the values,
   the long long view is the one the copy reads. */
typedef union { /* field names derived */
    float f[4];
    long long d[2];
} __attribute__((aligned(16))) ConstVecSt13c; /* derived name */

#ifdef VERSION_JUN26
/* Where actSt13cSleepChk turns the sleeping girl to face. */
static const ConstVecSt13c sleepFacePos = {{-800.0f, 0.0f, -1000.0f, 1.0f}}; /* derived name */
#else
/* The animations actSt13cConte04 steps through. */
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
static const AnimSet conte04Anims = {{621, 622, 623, 624, 625}}; /* derived name */
#else
#ifdef VERSION_NTSC
static const AnimSet conte04Anims = {{554, 555, 556, 557, 558}}; /* derived name */
#else
#ifdef VERSION_AUG6
static const AnimSet conte04Anims = {{553, 554, 555, 556, 557}}; /* derived name */
#else
static const AnimSet conte04Anims = {{625, 626, 627, 628, 629}}; /* derived name */
#endif
#endif
#endif

/* Where actSt13cSleepChk turns the sleeping girl to face. */
static const ConstVecSt13c sleepFacePos = {{-800.0f, 0.0f, -1000.0f, 1.0f}}; /* derived name */

#ifdef VERSION_NTSC
/* The animations actSt13cConte05 steps through. */
static const AnimSet16 conte05Anims = {
    /* derived name */
    {559, 560, 561, 562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573, 574}};
#else
#ifdef VERSION_AUG6
/* The animations actSt13cConte05 steps through. */
static const AnimSet16 conte05Anims = {
    /* derived name */
    {558, 559, 560, 561, 562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573}};
#else
/* The animations actSt13cConte05 steps through. */
static const AnimSet16 conte05Anims = {
/* derived name */
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    {626, 627, 628, 629, 630, 631, 632, 633, 634, 635, 636, 637, 638, 639, 640, 641}};

#else
    {630, 631, 632, 633, 634, 635, 636, 637, 638, 639, 640, 641, 642, 643, 644, 645}};
#endif
#endif
#endif

#endif

/* actSt13cCageFallEffect's nine effect spawns, in the frame order it fires them. */
static const EffectArg cageFallEffect1 = {{-88.0f, -50.0f, -1.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect2 = {{-96.0f, -45.0f, 34.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect3 = {{72.0f, -50.0f, 8.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect4 = {{80.0f, -50.0f, 2.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect5 = {{-27.0f, -50.0f, 100.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect6 = {{-56.0f, -50.0f, 66.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect7 = {{-5.0f, -50.0f, 42.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect8 = {{-10.0f, 0.0f, 466.0f, 1.0f}}; /* derived name */

static const EffectArg cageFallEffect9 = {{-25.0f, 0.0f, 450.0f, 1.0f}}; /* derived name */

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
inline void actSt13cBmg1Event(int x)
{
    volatile int local = x;
}

#ifdef VERSION_JUN26
static ActMail bmg1_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail bmg1_mes[2] = {{393}, {392}}; /* derived name */
#endif
#endif

#ifdef VERSION_NTSC
inline void actSt13cBmg1Event(int x)
{
    volatile int local = x;
}

static ActMail bmg1_mes[2] = {{397}, {396}}; /* derived name */

void actSt13cBmg1(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (girlGObj == 0) {
        return;
    }
    if (gflagChk(20) != 0) {
        return;
    }

    if (gflagChk(19) != 0) {
        scpPlayPosSet(girlGObj, -30.0f, -436.0f, -1.0f);
        scpPlayStart(girlGObj);
    } else if (gflagChk(17) == 0) {
        ScpCallCameraOff();
        scpPlayPosSet(girlGObj, -7.0f, -5725.0f, 18.0f);

        bmg1_mes[0].func = actSt13cBmg1Chk;
        act->mail = bmg1_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    } else {
        scpPlayPosSet(girlGObj, -7.0f, -5725.0f, 18.0f);
    }
}

void actSt13cBmg1Chk(GObj *volatile self)
{
    GProc *th1;
    GProc *th2;
    unsigned int i;

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, boyGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

    ScpCallCameraOn();
    lt_switch_layout(51);
    gflagOn(17);

    scpAdpcmPlayRequestFunc(13, &bmg, 1, 1, 1);

    while (bmg == 0) {
        _ACTWait(1);
    }

    scpBoyControlReadDisable = 1;
    _ACTWait(1);

    th1 = actCreateSubThread(actSt13cConte04, 21);
    th2 = actCreateSubThread(actSt13cConte04Jimaku, 21);

    demoEnd = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    if (demoEnd == 0) {
        scpAdpcmFadeClose(bmg, 256);

        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }

        iosThreadSetPri(&((GProc *)th1)->thread, 34);
        iosThreadSetPri(&((GProc *)th2)->thread, 34);

        {
            AnimSet w = conte04Anims;

            for (i = 0; i < 5; i++) {
                stage_SetAnimation(w.anim[i], 1, -1);
                _ACTWait(1);
            }
        }

        jimakuUndisp(&jimaku_msg);

        stage_SetAnimation(558, 1, -1);
        scpFadeIn(3.0f);
    } else {
        iosThreadSetPri(&((GProc *)th1)->thread, 34);
        iosThreadSetPri(&((GProc *)th2)->thread, 34);
    }

    scpPlayMot(boyGObj, 0);

    {
        sceVu0FVECTOR dir;

        sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
        scpPlayMotDir(boyGObj, dir);
    }
    scpPlayEnd(boyGObj);

    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
}

void actSt13cConte04(GObj *volatile self)
{
    scpPlayStart(boyGObj);

    stage_SetAnimation(554, 1, 0);

    scpPlayMot(boyGObj, 302);
    while (stage_ContinueAnimation(554, 555) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 303);
    while (stage_ContinueAnimation(555, 556) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 304);
    while (stage_ContinueAnimation(556, 557) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 305);
    while (stage_ContinueAnimation(557, 558) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 306);
    while (stage_CheckAnimationFinish(558) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    demoEnd = 1;
    _ACTWait(0);
}
#else
void actSt13cBmg1(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (girlGObj == 0) {
        return;
    }
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    if (gflagChk(20) != 0) {
#else
    if (gflagChk(21) != 0) {
#endif
        return;
    }

#ifdef VERSION_JUN26
    if (gflagChk(19) != 0) {
        scpPlayPosSet(girlGObj, -30.0f, -436.0f, -1.0f);
    } else if (gflagChk(17) == 0) {
#else
#ifdef VERSION_AUG6
    if (gflagChk(19) != 0) {
        scpPlayPosSet(girlGObj, -30.0f, -436.0f, -1.0f);
        scpPlayStart(girlGObj);
    } else if (gflagChk(17) == 0) {
#else
    GOBJ_ACT(boyGObj)->flags |= 0x100000;

    if (gflagChk(20) != 0) {
        scpPlayPosSet(girlGObj, -30.0f, -436.0f, -1.0f);
        _ACTWait(60);
        scpPlayStart(girlGObj);
    } else if (gflagChk(18) == 0) {
#endif
        ScpCallCameraOff();
#endif
        scpPlayPosSet(girlGObj, -7.0f, -5725.0f, 18.0f);

        bmg1_mes[0].func = actSt13cBmg1Chk;
        act->mail = bmg1_mes;
#ifdef VERSION_AUG6
        ACTSendMailCorrect(self, 393);
#else
#ifdef VERSION_JUN26
        ACTSendMailCorrect(self, 377);
#else
        ACTSendMailCorrect(self, 430);
#endif
#endif
        _ACTWait(0);
    } else {
        scpPlayPosSet(girlGObj, -7.0f, -5725.0f, 18.0f);
    }
}

void actSt13cBmg1Chk(GObj *volatile self)
{
    GProc *th1;
    GProc *th2;
#ifndef VERSION_JUN26
    unsigned int i;
#endif

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, boyGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

#ifdef VERSION_JUN26
    lt_switch_layout(51);
    gflagOn(17);

    scpAdpcmPlayRequestFunc(16, &bmg, 1, 1, 1);
#else
    ScpCallCameraOn();
#ifdef VERSION_AUG6
    lt_switch_layout(51);
    gflagOn(17);
#else
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
    gflagOn(18);
#endif

    scpAdpcmPlayRequestFunc(13, &bmg, 1, 1, 1);
#endif

    while (bmg == 0) {
        _ACTWait(1);
    }

    scpBoyControlReadDisable = 1;
    _ACTWait(1);

    th1 = actCreateSubThread(actSt13cConte04, 21);
    th2 = actCreateSubThread(actSt13cConte04Jimaku, 21);

    demoEnd = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    if (demoEnd == 0) {
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
        scpAdpcmFadeClose(bmg, 128);
#else
        scpAdpcmFadeCloseFunc(&bmg, 256);
#endif

        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }

        iosThreadSetPri(&((GProc *)th1)->thread, 34);
        iosThreadSetPri(&((GProc *)th2)->thread, 34);

#ifdef VERSION_JUN26
        jimakuUndisp(&jimaku_msg);

        stage_SetAnimation(508, 1, -1);
#else
        {
            AnimSet w = conte04Anims;

            for (i = 0; i < 5; i++) {
                stage_SetAnimation(w.anim[i], 1, -1);
                _ACTWait(1);
            }
        }

        jimakuUndisp(&jimaku_msg);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(625, 1, -1);
#else
#ifdef VERSION_AUG6
        stage_SetAnimation(557, 1, -1);
#else
        stage_SetAnimation(629, 1, -1);
#endif
#endif
#endif
        scpFadeIn(3.0f);
    } else {
        iosThreadSetPri(&((GProc *)th1)->thread, 34);
        iosThreadSetPri(&((GProc *)th2)->thread, 34);
    }

    scpPlayMot(boyGObj, 0);

    {
        sceVu0FVECTOR dir;

        sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
        scpPlayMotDir(boyGObj, dir);
    }
    scpPlayEnd(boyGObj);

    scpBoyControlReadDisable = 0;
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    lt_switch_layout(50);
#else
    lt_switch_layout(54);
#endif
#endif
}

void actSt13cConte04(GObj *volatile self)
{
    scpPlayStart(boyGObj);

#ifdef VERSION_JUN26
    stage_SetAnimation(504, 1, 0);

    scpPlayMot(boyGObj, 311);
    while (stage_ContinueAnimation(504, 505) == 0) {
#else
#ifdef VERSION_AUG6
    stage_SetAnimation(553, 1, 0);

    scpPlayMot(boyGObj, 302);
    while (stage_ContinueAnimation(553, 554) == 0) {
#else
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(621, 1, 0);
#else
    stage_SetAnimation(625, 1, 0);
#endif

    scpPlayMot(boyGObj, 308);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(621, 622) == 0) {
#else
    while (stage_ContinueAnimation(625, 626) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(boyGObj, 303);
    while (stage_ContinueAnimation(554, 555) == 0) {
#else
    scpPlayMot(boyGObj, 309);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(622, 623) == 0) {
#else
    while (stage_ContinueAnimation(626, 627) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(boyGObj, 304);
    while (stage_ContinueAnimation(555, 556) == 0) {
#else
    scpPlayMot(boyGObj, 310);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(623, 624) == 0) {
#else
    while (stage_ContinueAnimation(627, 628) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(boyGObj, 305);
    while (stage_ContinueAnimation(556, 557) == 0) {
#else
    scpPlayMot(boyGObj, 311);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(624, 625) == 0) {
#else
    while (stage_ContinueAnimation(628, 629) == 0) {
#endif
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(boyGObj, 306);
    while (stage_CheckAnimationFinish(557) == 0) {
#else
    scpPlayMot(boyGObj, 312);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(625) == 0) {
#else
#ifdef VERSION_JUN26
    while (stage_ContinueAnimation(505, 506) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 313);
    while (stage_ContinueAnimation(506, 507) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 314);
    while (stage_ContinueAnimation(507, 508) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 315);
    while (stage_CheckAnimationFinish(508) == 0) {
#else
    while (stage_CheckAnimationFinish(629) == 0) {
#endif
#endif
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    demoEnd = 1;
    _ACTWait(0);
}
#endif

void actSt13cConte04Jimaku(GObj *volatile self)
{
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 1:
            jimakuBegin(&jimaku_msg);
            break;
        case 290:
            jimaku_msg.sub.block = 2;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
#ifdef VERSION_JUN26
        case 850:
#else
        case 800:
#endif
            jimaku_msg.sub.block = 4;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        case 1070:
            jimaku_msg.sub.block = 5;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
    } while (t < 1400.0f);
    _ACTWait(0);
}

#ifdef VERSION_AUG6
inline void actSt13cSleepEvent(int x)
{
    volatile int local = x;
}

static ActMail sleep_mes[2] = {{393}, {392}}; /* derived name */

inline void actSt13cSleep(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(18) == 0) {
        sleep_mes[0].func = actSt13cSleepChk;
        act->mail = sleep_mes;
        ACTSendMailCorrect(self, 393);
        _ACTWait(0);
    }
}

inline void actSt13cSleepChk(GObj *volatile self)
{
    long long ofs[2];
    float dir[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, girlGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(girlGObj);
    _ACTWait(1);

    ofs[0] = sleepFacePos.d[0];
    ofs[1] = sleepFacePos.d[1];
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpPlayMotReq(girlGObj, 251);
}

static ActMail cageDownMain_mes[2] = {{372, actSt13cCageDownSwitch}, {392}}; /* derived name */

static ActMail cageDown_mes[2] = {{393}, {392}}; /* derived name */

static ActMail cageDownSwitch_mes[2] = {{393}, {392}}; /* derived name */

inline void actSt13cCageDown(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(19) == 0) {
        stage_SetAnimation(59, 0, 0);
        stage_SetAnimation(63, 0, 0);

        cageDown_mes[0].func = actSt13cCageDownMain;
        act->mail = cageDown_mes;
        ACTSendMailCorrect(self, 393);
        _ACTWait(0);
    }

    if (gflagChk(21) == 0 && gflagChk(19) != 0) {
        CameraSetCameraSet(37);
    }
}

inline void actSt13cCageDownMain(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    scpBoyControlReadDisable = 0;
    sub->mainMail = cageDownMain_mes;
    while (1) {
        _ACTWait(1);
    }
}

inline void actSt13cCageDownSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    if (gflagChk(19) == 0) {
        cageDownSwitch_mes[0].func = actSt13cCage1stDown;
        sub->mail = cageDownSwitch_mes;
        ACTSendMailCorrect(self, 393);
        _ACTWait(0);
    }
}
#endif

#ifdef VERSION_JUN26
inline void actSt13cSleepEvent(int x)
{
    volatile int local = x;
}

static ActMail sleep_mes[2] = {{377}, {376}}; /* derived name */

inline void actSt13cSleep(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(18) == 0) {
        sleep_mes[0].func = actSt13cSleepChk;
        act->mail = sleep_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    }
}

inline void actSt13cSleepChk(GObj *volatile self)
{
    long long ofs[2];
    float dir[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, girlGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(girlGObj);
    _ACTWait(1);

    ofs[0] = sleepFacePos.d[0];
    ofs[1] = sleepFacePos.d[1];
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpPlayMotReq(girlGObj, 240);
}

static ActMail cageDownMain_mes[2] = {{356, actSt13cCageDownSwitch}, {376}}; /* derived name */

static ActMail cageDown_mes[2] = {{377}, {376}}; /* derived name */

static ActMail cageDownSwitch_mes[2] = {{377}, {376}}; /* derived name */

inline void actSt13cCageDown(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(19) == 0) {
        stage_SetAnimation(53, 0, 0);
        stage_SetAnimation(57, 0, 0);

        cageDown_mes[0].func = actSt13cCageDownMain;
        act->mail = cageDown_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    }

    if (gflagChk(21) == 0 && gflagChk(19) != 0) {
        CameraSetCameraSet(37);
    }
}

inline void actSt13cCageDownMain(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    scpBoyControlReadDisable = 0;
    sub->mainMail = cageDownMain_mes;
    while (1) {
        _ACTWait(1);
    }
}

inline void actSt13cCageDownSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    if (gflagChk(19) == 0) {
        cageDownSwitch_mes[0].func = actSt13cCage1stDown;
        sub->mail = cageDownSwitch_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    }
}

void actSt13cCage1stDownDemoCancel(GObj *volatile self)
{
    float ofs[4];
    float dir[4];
    GProc *proc;

    demoEnd = 0;

    proc = (GProc *)actCreateSubThread(actSt13cCage1stDownDemo, 21);

    while (demoEnd == 0) {
        _ACTWait(1);
    }

    iosThreadSetPri(&proc->thread, 34);

    scpPlayMot(boyGObj, 317);
    scpPlayWaitMotEnd(boyGObj);

    while (stage_CheckAnimationFrame(54, 0, 1) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(boyGObj, 0);

    memset(ofs, 0, 16);
    ofs[3] = 1.0f;
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    scpPlayEnd(boyGObj);
    scpPlayEnd(girlGObj);

    CameraSetCameraSet(37);
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
}

void actSt13cCage1stDown(GObj *volatile self)
{
    int se;

    lt_switch_layout(51);
    gflagOn(19);

    scpAdpcmPlayRequestFunc(17, 0, 1, 1, 1);

    stage_SetAnimation(53, 1, 0);
    stage_SetAnimation(54, 1, 0);

    actCreateSubThread(actSt13cCage1stDownDemoCancel, 21);

    scpPlayStart(girlGObj);

    while (stage_CheckAnimationFrame(53, 15, 0) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMotReq(girlGObj, 241);

    while (stage_CheckAnimationFrame(53, 45, 0) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    se = soundSeDefPlay(1297, 0, 0, 1);

    while (stage_CheckAnimationFinish(53) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    soundSeDefStop(se);
}

inline void actSt13cCage1stDownDemo(GObj *volatile self)
{
    scpPlayStart(boyGObj);
    scpPlayMot(boyGObj, 316);
    scpPlayWaitMotEnd(boyGObj);
    _ACTWait(240);
    demoEnd = 1;
    _ACTWait(0);
}

static ActMail cageFallReady_mes[2] = {{377}, {376}}; /* derived name */

inline void actSt13cCageFallReady(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(21) == 0) {
        cageFallReady_mes[0].func = actSt13cCageFallReadyChk;
        act->mail = cageFallReady_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    }
}

inline void actSt13cCageFallReadyChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (scpTriggerFloorAttr(boyGObj, 0x2000000) == 0 || gflagChk(19) == 0) {
        _ACTWait(1);
    }

    scpAdpcmPlayRequestFunc(18, &st13c_adpcm, 1, 1, 0);
}

inline void actSt13cCageFallEvent(int x)
{
    volatile int local = x;
}

static ActMail cageFall_mes[2] = {{377}, {376}}; /* derived name */

static ActMail cageFall2_mes[2] = {{377}, {376}}; /* derived name */

void actSt13cCageFall(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(19) == 0) {
        stage_SetAnimation(53, -1, -2);

        scpSearchGobj(103)->active = 0;
        SetWeaponTorchChainReactionFlagAll(1);

        cageFall_mes[0].func = actSt13cCageFallChk;
        act->mail = cageFall_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    } else {
        if (gflagChk(21) == 0) {
            scpSearchGobj(103)->active = 0;

            stage_SetAnimation(53, 0, -1);
            stage_SetAnimation(57, 0, 0);

            cageFall2_mes[0].func = actSt13cCageFallChk;
            act->mail = cageFall2_mes;
            ACTSendMailCorrect(self, 377);
            _ACTWait(0);
        }

        scpSearchGobj(120)->active = 0;

        stage_SetAnimation(57, 0, -1);
        stage_SetAnimation(55, 0, -1);
        stage_SetAnimation(56, 0, -1);
    }
}

void actSt13cCageFallChk(GObj *volatile self)
{
    GProc *th1;
    GProc *th2;
    GProc *th3;
    float pos[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, boyGObj, 160.0f) == 0 || gflagChk(19) == 0) {
        _ACTWait(1);
    }

    gflagOn(332);
    CheckPoint();
    gflagOff(332);

    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;

    fightSoundProcessRequestPause();
    while (fightSoundPlayChk() != 0) {
        _ACTWait(1);
    }

    gflagOn(20);

    while (st13c_adpcm == 0) {
        _ACTWait(1);
    }

    AdpcmPlay(st13c_adpcm->stream);

    th1 = actCreateSubThread(actSt13cConte05, 21);

    stage_SetAnimation(55, 1, 0);
    stage_SetAnimation(56, 1, 0);
    stage_SetAnimation(57, 1, 0);

    th2 = actCreateSubThread(actSt13cConte05Jimaku, 21);
    th3 = actCreateSubThread(actSt13cCageFallEffect, 21);

    SetWayGroupActive(9, 0);

    demoEnd = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    iosThreadSetPri(&((GProc *)th1)->thread, 34);
    iosThreadSetPri(&((GProc *)th2)->thread, 34);
    iosThreadSetPri(&((GProc *)th3)->thread, 34);

    if (demoEnd == 0) {
        scpAdpcmFadeClose(st13c_adpcm, 128);

        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }

        jimakuUndisp(&jimaku_msg);

        stage_SetAnimation(57, 1, -1);
        scpSearchGobj(103)->active = 1;
        gflagOn(22);

        fightSoundProcessRequestStart();

        scpPlayMot(girlGObj, 717);
        stage_SetAnimation(526, 1, 0);
        scpPlayMot(boyGObj, 327);
        scpPlayMot(scpSearchGobj(104), 922);

        while (stage_CheckAnimationFinish(526) == 0) {
            _ACTWait(1);
        }
        _ACTWait(1);

        scpPlayWaitMotEnd(girlGObj);
        scpPlayWaitMotEnd(boyGObj);
        scpPlayWaitMotEnd(scpSearchGobj(104));

        GetRootPosition(pos, girlGObj);
        SetDirectRootPosition(scpSearchGobj(104), pos);
        _ACTWait(1);

        scpFadeIn(3.0f);
    }

    scpPlayMot(boyGObj, 0);
    scpPlayEnd(scpSearchGobj(104));
    scpWakeupEnemyAll();
    ACTEnemyForceSwitchToCarry(scpSearchGobj(104));
    scpTorchLightOff(120);

    scpSearchGobj(120)->active = 0;

    scpPlayEnd(boyGObj);
    scpPlayEnd(girlGObj);

    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);

    _ACTWait(30);
    gflagOn(24);
    SetWeaponTorchChainReactionFlagAll(0);
}

void actSt13cConte05(GObj *volatile self)
{
    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;

    scpPlayStart(boyGObj);
    scpPlayStart(girlGObj);

    stage_SetAnimation(509, 1, 0);

    scpPlayMot(boyGObj, 318);

    while (stage_ContinueAnimation(509, 510) == 0) {
        _ACTWait(1);
    }

    while (stage_ContinueAnimation(510, 511) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 707);

    while (stage_ContinueAnimation(511, 512) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 708);

    while (stage_ContinueAnimation(512, 513) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 319);

    while (stage_ContinueAnimation(513, 514) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 320);

    while (stage_ContinueAnimation(514, 515) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 709);

    scpSearchGobj(103)->active = 1;

    while (stage_ContinueAnimation(515, 516) == 0) {
        _ACTWait(1);
    }

    scpTorchLightOn(120);

    scpPlayMot(girlGObj, 710);

    while (stage_ContinueAnimation(516, 517) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 321);
    scpPlayMot(girlGObj, 711);

    while (stage_ContinueAnimation(517, 518) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 322);
    scpPlayMot(girlGObj, 712);

    _ACTWait(300);
    gflagOn(22);

    while (stage_ContinueAnimation(518, 519) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(scpSearchGobj(104));
    scpPlayMot(scpSearchGobj(104), 992);

    while (stage_ContinueAnimation(519, 520) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 323);
    scpPlayMot(girlGObj, 713);
    scpPlayMot(scpSearchGobj(104), 992);

    while (stage_ContinueAnimation(520, 521) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 324);
    scpPlayMot(girlGObj, 714);
    scpPlayMot(scpSearchGobj(104), 993);

    while (stage_ContinueAnimation(521, 522) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 325);
    scpPlayMot(girlGObj, 715);
    scpPlayMot(scpSearchGobj(104), 994);

    while (stage_ContinueAnimation(522, 523) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 716);
    scpPlayMot(scpSearchGobj(104), 995);

    while (stage_ContinueAnimation(523, 524) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 326);

    while (stage_ContinueAnimation(524, 525) == 0) {
        _ACTWait(1);
    }

    fightSoundProcessRequestStart();

    scpPlayMot(girlGObj, 717);
    scpPlayMot(scpSearchGobj(104), 996);

    while (stage_ContinueAnimation(525, 526) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 327);
    scpPlayMot(scpSearchGobj(104), 922);

    while (stage_CheckAnimationFinish(526) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    demoEnd = 1;
    _ACTWait(0);
}
#else
#ifdef VERSION_NTSC
inline void actSt13cSleepEvent(int x)
{
    volatile int local = x;
}

static ActMail sleep_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cSleep(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(18) == 0) {
        sleep_mes[0].func = actSt13cSleepChk;
        act->mail = sleep_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

inline void actSt13cSleepChk(GObj *volatile self)
{
    long long ofs[2];
    float dir[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, girlGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(girlGObj);
    _ACTWait(1);

    ofs[0] = sleepFacePos.d[0];
    ofs[1] = sleepFacePos.d[1];
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpPlayMotReq(girlGObj, 253);
}

static ActMail cageDownMain_mes[2] = {{376, actSt13cCageDownSwitch}, {396}}; /* derived name */

static ActMail cageDown_mes[2] = {{397}, {396}}; /* derived name */

static ActMail cageDownSwitch_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cCageDown(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(19) == 0) {
        stage_SetAnimation(59, 0, 0);
        stage_SetAnimation(63, 0, 0);

        cageDown_mes[0].func = actSt13cCageDownMain;
        act->mail = cageDown_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }

    if (gflagChk(19) != 0) {
        CameraSetCameraSet(37);
    }
}

inline void actSt13cCageDownMain(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = cageDownMain_mes;
    while (1) {
        _ACTWait(1);
    }
}

inline void actSt13cCageDownSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    if (gflagChk(19) == 0) {
        cageDownSwitch_mes[0].func = actSt13cCage1stDown;
        sub->mail = cageDownSwitch_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

void actSt13cCage1stDownDemoCancel(GObj *volatile self)
{
    float ofs[4];
    float dir[4];
    GProc *proc;

    demoEnd = 0;

    proc = (GProc *)actCreateSubThread(actSt13cCage1stDownDemo, 21);

    while (demoEnd == 0) {
        _ACTWait(1);
    }

    iosThreadSetPri(&proc->thread, 34);

    scpPlayMot(boyGObj, 308);
    scpPlayWaitMotEnd(boyGObj);

    while (stage_CheckAnimationFrame(60, 0, 1) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(boyGObj, 0);

    memset(ofs, 0, 16);
    ofs[3] = 1.0f;
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    scpPlayEnd(boyGObj);

    CameraSetCameraSet(37);
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
}

void actSt13cCage1stDown(GObj *volatile self)
{
    int se;

    lt_switch_layout(51);
    gflagOn(19);

    scpAdpcmPlayRequestFunc(14, &st13c_adpcm, 1, 1, 1);

    while (st13c_adpcm == 0) {
        _ACTWait(1);
    }

    stage_SetAnimation(59, 1, 0);
    stage_SetAnimation(60, 1, 0);

    actCreateSubThread(actSt13cCage1stDownDemoCancel, 21);

    scpPlayStart(girlGObj);

    while (stage_CheckAnimationFrame(59, 15, 0) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMotReq(girlGObj, 254);

    while (stage_CheckAnimationFrame(59, 45, 0) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    se = soundSeDefPlay(1328, 0, 0, 1);

    while (stage_CheckAnimationFinish(59) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    soundSeDefStop(se);

    while (stage_CheckAnimationFinish(59) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);
    scpPlayEnd(girlGObj);
}

inline void actSt13cCage1stDownDemo(GObj *volatile self)
{
    scpPlayStart(boyGObj);
    scpPlayMot(boyGObj, 307);
    scpPlayWaitMotEnd(boyGObj);
    _ACTWait(240);
    demoEnd = 1;
    _ACTWait(0);
}

static ActMail cageFallReady_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cCageFallReady(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(21) == 0) {
        cageFallReady_mes[0].func = actSt13cCageFallReadyChk;
        act->mail = cageFallReady_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

inline void actSt13cCageFallReadyChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (scpTriggerFloorAttr(boyGObj, 0x2000000) == 0 || gflagChk(19) == 0) {
        _ACTWait(1);
    }

    scpAdpcmPlayRequestFunc(15, &st13c_adpcm2, 1, 1, 0);
}

inline void actSt13cCageFallEvent(int x)
{
    volatile int local = x;
}

static ActMail cageFall_mes[2] = {{397}, {396}}; /* derived name */

static ActMail cageFall2_mes[2] = {{397}, {396}}; /* derived name */

void actSt13cCageFall(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(19) == 0) {
        stage_SetAnimation(59, -1, -2);

        scpSearchGobj(111)->active = 0;
        SetWeaponTorchChainReactionFlagAll(1);

        cageFall_mes[0].func = actSt13cCageFallChk;
        act->mail = cageFall_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    } else {
        if (gflagChk(21) == 0) {
            scpSearchGobj(111)->active = 0;
            SetWeaponTorchChainReactionFlagAll(1);

            stage_SetAnimation(59, 0, -1);
            stage_SetAnimation(63, 0, 0);

            cageFall2_mes[0].func = actSt13cCageFallChk;
            act->mail = cageFall2_mes;
            ACTSendMailCorrect(self, 397);
            _ACTWait(0);
        }

        scpSearchGobj(127)->active = 0;

        stage_SetAnimation(63, 0, -1);
        stage_SetAnimation(61, 0, -1);
        stage_SetAnimation(62, 0, -1);
    }
}

void actSt13cCageFallChk(GObj *volatile self)
{
    GProc *th1;
    GProc *th2;
    GProc *th3;
    int cancel;
    unsigned int i;

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, boyGObj, 160.0f) == 0 || gflagChk(19) == 0) {
        _ACTWait(1);
    }

    gflagOn(348);
    CheckPoint();
    gflagOff(348);

    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;

    fightSoundProcessRequestPause();
    while (fightSoundPlayChk() != 0) {
        _ACTWait(1);
    }

    gflagOn(20);

    while (st13c_adpcm2 == 0) {
        _ACTWait(1);
    }

    AdpcmPlay(st13c_adpcm2->stream);

    th1 = actCreateSubThread(actSt13cConte05, 21);
    th2 = actCreateSubThread(actSt13cConte05Jimaku, 21);
    th3 = actCreateSubThread(actSt13cCageFallEffect, 21);

    SetWayGroupActive(9, 0);
    _ACTWait(1);

    stage_SetAnimation(61, 1, 0);
    stage_SetAnimation(62, 1, 0);
    stage_SetAnimation(63, 1, 0);

    demoEnd = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    cancel = demoEnd ^ 1;

    if (cancel) {
        scpAdpcmFadeClose(st13c_adpcm2, 256);

        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
    }

    iosThreadSetPri(&((GProc *)th1)->thread, 34);
    iosThreadSetPri(&((GProc *)th2)->thread, 34);
    iosThreadSetPri(&((GProc *)th3)->thread, 34);

    if (cancel) {
        {
            AnimSet16 w = conte05Anims;

            for (i = 0; i < 16; i++) {
                stage_SetAnimation(w.anim[i], 1, -1);
                _ACTWait(1);
            }
        }

        jimakuUndisp(&jimaku_msg);

        scpSearchGobj(111)->active = 1;
        scpSearchGobj(112)->active = 1;
        scpSearchGobj(113)->active = 1;
        scpSearchGobj(51)->active = 1;

        scpTorchLightOn(127);
        gflagOn(22);
        _ACTWait(10);

        Generator_QuickCall(bossGenerator);
        Generator_MaskOff(bossGenerator);

        if (isEnemyActive(scpSearchGobj(133)) == 0) {
            sceVu0FVECTOR zero;

            memset(zero, 0, 16);
            DirectCallEnemy(scpSearchGobj(133), bossGenerator, zero, zero, 0);
            iosOmSendMail(scpSearchGobj(133), 242, scpSearchGobj(133));
            _ACTWait(1);
        }

        scpPlayStart(boyGObj);
        scpPlayStart(girlGObj);
        scpPlayStart(scpSearchGobj(133));

        fightSoundProcessRequestStart();

        stage_SetAnimation(61, 0, -1);
        stage_SetAnimation(62, 0, -1);
        stage_SetAnimation(63, 0, -1);
        stage_SetAnimation(576, 1, 0);

        scpPlayMot(scpSearchGobj(133), 887);
        SetCameraFlag_LwsCutBack();
        scpPlayEnd(scpSearchGobj(133));
        scpWakeupEnemyAll();

        _ACTWait(10);

        scpPlayMot(boyGObj, 317);
        stage_SetAnimation(575, 1, 0);
        scpTorchLightOff(127);
        scpFadeIn(3.0f);
    } else {
        Generator_MaskOff(bossGenerator);
    }

    scpPlayMot(girlGObj, 691);
    scpPlayMot(scpSearchGobj(133), 919);

    while (stage_ContinueAnimation(575, 576) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 318);
    scpPlayMot(scpSearchGobj(133), 887);

    while (stage_CheckAnimationFinish(576) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(boyGObj, 0);
    scpPlayEnd(scpSearchGobj(133));
    scpWakeupEnemyAll();
    ACTEnemyForceSwitchToCarry(scpSearchGobj(133));
    scpTorchLightOff(127);

    scpSearchGobj(127)->active = 0;

    scpPlayEnd(boyGObj);
    scpPlayEnd(girlGObj);

    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);

    _ACTWait(30);
    gflagOn(24);
    SetWeaponTorchChainReactionFlagAll(0);
}

void actSt13cConte05(GObj *volatile self)
{
    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;

    scpPlayStart(boyGObj);
    scpPlayStart(girlGObj);

    stage_SetAnimation(559, 1, 0);

    scpPlayMot(boyGObj, 309);

    while (stage_ContinueAnimation(559, 560) == 0) {
        _ACTWait(1);
    }

    while (stage_ContinueAnimation(560, 561) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 681);

    while (stage_ContinueAnimation(561, 562) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 682);

    while (stage_ContinueAnimation(562, 563) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 310);

    while (stage_ContinueAnimation(563, 564) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 311);

    while (stage_ContinueAnimation(564, 565) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 683);
    _ACTWait(1);

    scpSearchGobj(111)->active = 1;
    scpSearchGobj(112)->active = 0;
    scpSearchGobj(113)->active = 0;
    scpSearchGobj(51)->active = 0;

    while (stage_ContinueAnimation(565, 566) == 0) {
        _ACTWait(1);
    }

    scpTorchLightOn(127);

    scpPlayMot(girlGObj, 684);

    while (stage_ContinueAnimation(566, 567) == 0) {
        _ACTWait(1);
    }

    scpSearchGobj(51)->active = 1;

    scpPlayMot(boyGObj, 312);
    scpPlayMot(girlGObj, 685);

    while (stage_ContinueAnimation(567, 568) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 313);
    scpPlayMot(girlGObj, 686);

    scpSearchGobj(112)->active = 1;
    scpSearchGobj(113)->active = 1;

    _ACTWait(300);
    gflagOn(22);

    while (stage_ContinueAnimation(568, 569) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(scpSearchGobj(133));
    scpPlayMot(scpSearchGobj(133), 915);

    while (stage_ContinueAnimation(569, 570) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 314);
    scpPlayMot(girlGObj, 687);
    scpPlayMot(scpSearchGobj(133), 915);

    while (stage_ContinueAnimation(570, 571) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 315);
    scpPlayMot(girlGObj, 688);
    scpPlayMot(scpSearchGobj(133), 916);

    while (stage_ContinueAnimation(571, 572) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 316);
    scpPlayMot(girlGObj, 689);
    scpPlayMot(scpSearchGobj(133), 917);

    while (stage_ContinueAnimation(572, 573) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 690);
    scpPlayMot(scpSearchGobj(133), 918);

    while (stage_ContinueAnimation(573, 574) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 317);

    while (stage_ContinueAnimation(574, 575) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 691);
    scpPlayMot(scpSearchGobj(133), 919);

    fightSoundProcessRequestStart();

    demoEnd = 1;
    _ACTWait(0);
}
#else
#ifdef VERSION_AUG6
void actSt13cCage1stDownDemoCancel(GObj *volatile self)
{
    float ofs[4];
    float dir[4];
    GProc *proc;

    demoEnd = 0;

    proc = (GProc *)actCreateSubThread(actSt13cCage1stDownDemo, 21);

    while (demoEnd == 0) {
        _ACTWait(1);
    }

    iosThreadSetPri(&proc->thread, 34);

    scpPlayMot(boyGObj, 308);
    scpPlayWaitMotEnd(boyGObj);

    while (stage_CheckAnimationFrame(60, 0, 1) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(boyGObj, 0);

    memset(ofs, 0, 16);
    ofs[3] = 1.0f;
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    scpPlayEnd(boyGObj);

    CameraSetCameraSet(37);
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
}

void actSt13cCage1stDown(GObj *volatile self)
{
    int se;

    lt_switch_layout(51);
    gflagOn(19);

    scpAdpcmPlayRequestFunc(14, &st13c_adpcm, 1, 1, 1);

    while (st13c_adpcm == 0) {
        _ACTWait(1);
    }

    stage_SetAnimation(59, 1, 0);
    stage_SetAnimation(60, 1, 0);

    actCreateSubThread(actSt13cCage1stDownDemoCancel, 21);

    scpPlayStart(girlGObj);

    while (stage_CheckAnimationFrame(59, 15, 0) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMotReq(girlGObj, 252);

    while (stage_CheckAnimationFrame(59, 45, 0) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    se = soundSeDefPlay(1328, 0, 0, 1);

    while (stage_CheckAnimationFinish(59) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    soundSeDefStop(se);

    while (stage_CheckAnimationFinish(59) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);
    scpPlayEnd(girlGObj);
}

inline void actSt13cCage1stDownDemo(GObj *volatile self)
{
    scpPlayStart(boyGObj);
    scpPlayMot(boyGObj, 307);
    scpPlayWaitMotEnd(boyGObj);
    _ACTWait(240);
    demoEnd = 1;
    _ACTWait(0);
}

static ActMail cageFallReady_mes[2] = {{393}, {392}}; /* derived name */

inline void actSt13cCageFallReady(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(21) == 0) {
        cageFallReady_mes[0].func = actSt13cCageFallReadyChk;
        act->mail = cageFallReady_mes;
        ACTSendMailCorrect(self, 393);
        _ACTWait(0);
    }
}

inline void actSt13cCageFallReadyChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (scpTriggerFloorAttr(boyGObj, 0x2000000) == 0 || gflagChk(19) == 0) {
        _ACTWait(1);
    }

    scpAdpcmPlayRequestFunc(15, &st13c_adpcm2, 1, 1, 0);
}

inline void actSt13cCageFallEvent(int x)
{
    volatile int local = x;
}

static ActMail cageFall_mes[2] = {{393}, {392}}; /* derived name */

static ActMail cageFall2_mes[2] = {{393}, {392}}; /* derived name */
#else
void actSt13cCage1stDownDemoCancel(GObj *volatile self)
{
    float ofs[4];
    float dir[4];
    IOSThread *th;

    demoEnd = 0;

    th = &((GProc *)actCreateSubThread(actSt13cCage1stDownDemo, 21))->thread;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    iosThreadSetPri(th, 34);

    if (demoEnd == 0) {
        scpFadeOut(16.0f, 0, 0, 0);

        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
        while (lt_fade_status() != 2) {
            _ACTWait(1);
        }
    }

    scpPlayMot(boyGObj, 314);
    scpPlayWaitMotEnd(boyGObj);

    if (demoEnd == 0) {
        scpFadeIn(3.0f);
    }

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(69, 0, 1) == 0) {
#else
    while (stage_CheckAnimationFrame(73, 0, 1) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(boyGObj, 0);

    memset(ofs, 0, 16);
    ofs[3] = 1.0f;
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    scpPlayEnd(boyGObj);

    CameraSetCameraSet(37);
    scpBoyControlReadDisable = 0;
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
    lt_switch_layout(54);
#endif
}

void actSt13cCage1stDown(GObj *volatile self)
{
    int se;

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
    gflagOn(20);

    scpAdpcmPlayRequestFunc(14, &st13c_adpcm, 1, 1, 1);

    while (st13c_adpcm == 0) {
        _ACTWait(1);
    }

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(68, 1, 0);
    stage_SetAnimation(69, 1, 0);
#else
    stage_SetAnimation(72, 1, 0);
    stage_SetAnimation(73, 1, 0);
#endif

    actCreateSubThread(actSt13cCage1stDownDemoCancel, 21);

    scpPlayStart(girlGObj);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(68, 15, 0) == 0) {
#else
    while (stage_CheckAnimationFrame(72, 15, 0) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMotReq(girlGObj, 286);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(68, 45, 0) == 0) {
#else
    while (stage_CheckAnimationFrame(72, 45, 0) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    se = soundSeDefPlay(1355, 0, 0, 1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(68) == 0) {
#else
    while (stage_CheckAnimationFinish(72) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    soundSeDefStop(se);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(68) == 0) {
#else
    while (stage_CheckAnimationFinish(72) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);
}
#endif

void actSt13cCageFall(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

#ifdef VERSION_AUG6
    if (gflagChk(19) == 0) {
        stage_SetAnimation(59, -1, -2);

        scpSearchGobj(110)->active = 0;
#else
    if (gflagChk(20) == 0) {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(68, -1, -2);
#else
        stage_SetAnimation(72, -1, -2);
#endif

        scpSearchGobj(128)->active = 0;
#endif
        SetWeaponTorchChainReactionFlagAll(1);

        cageFall_mes[0].func = actSt13cCageFallChk;
        act->mail = cageFall_mes;
#ifdef VERSION_AUG6
        ACTSendMailCorrect(self, 393);
        _ACTWait(0);
    } else {
        if (gflagChk(21) == 0) {
            scpSearchGobj(110)->active = 0;
            SetWeaponTorchChainReactionFlagAll(1);

            stage_SetAnimation(59, 0, -1);
            stage_SetAnimation(63, 0, 0);
#else
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    } else {
        if (gflagChk(22) == 0) {
            scpSearchGobj(128)->active = 0;
            SetWeaponTorchChainReactionFlagAll(1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
            stage_SetAnimation(68, 0, -1);
            stage_SetAnimation(72, 0, 0);
#else
            stage_SetAnimation(72, 0, -1);
            stage_SetAnimation(76, 0, 0);
#endif
#endif

            cageFall2_mes[0].func = actSt13cCageFallChk;
            act->mail = cageFall2_mes;
#ifdef VERSION_AUG6
            ACTSendMailCorrect(self, 393);
#else
            ACTSendMailCorrect(self, 430);
#endif
            _ACTWait(0);
        }

#ifdef VERSION_AUG6
        scpSearchGobj(126)->active = 0;

        stage_SetAnimation(63, 0, -1);
        stage_SetAnimation(61, 0, -1);
        stage_SetAnimation(62, 0, -1);
#else
        scpSearchGobj(144)->active = 0;

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(72, 0, -1);
        stage_SetAnimation(70, 0, -1);
        stage_SetAnimation(71, 0, -1);
#else
        stage_SetAnimation(76, 0, -1);
        stage_SetAnimation(74, 0, -1);
        stage_SetAnimation(75, 0, -1);
#endif
#endif
    }
}

void actSt13cCageFallChk(GObj *volatile self)
{
    GProc *th1;
    GProc *th2;
    GProc *th3;
    int cancel;
    unsigned int i;

    if (girlGObj == 0) {
        _ACTWait(0);
    }

#ifdef VERSION_AUG6
    while (scpTriggerBall(self, boyGObj, 160.0f) == 0 || gflagChk(19) == 0) {
#else
    while (scpTriggerBall(self, boyGObj, 160.0f) == 0 || gflagChk(20) == 0) {
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    gflagOn(347);
    CheckPoint();
    gflagOff(347);

    lt_switch_layout(51);
#else
    gflagOn(381);
    CheckPoint();
    gflagOff(381);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
#endif
    scpBoyControlReadDisable = 1;

    fightSoundProcessRequestPause();
    while (fightSoundPlayChk() != 0) {
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    gflagOn(20);
#else
    gflagOn(21);
#endif

    while (st13c_adpcm2 == 0) {
        _ACTWait(1);
    }

    AdpcmPlay(st13c_adpcm2->stream);

    th1 = actCreateSubThread(actSt13cConte05, 21);
#ifdef VERSION_AUG6
    stage_SetAnimation(61, 1, 0);
    stage_SetAnimation(62, 1, 0);
    stage_SetAnimation(63, 1, 0);
#endif
    th2 = actCreateSubThread(actSt13cConte05Jimaku, 21);
    th3 = actCreateSubThread(actSt13cCageFallEffect, 21);

    SetWayGroupActive(9, 0);
#ifndef VERSION_AUG6
    _ACTWait(1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(70, 1, 0);
    stage_SetAnimation(71, 1, 0);
    stage_SetAnimation(72, 1, 0);
#else
    stage_SetAnimation(74, 1, 0);
    stage_SetAnimation(75, 1, 0);
    stage_SetAnimation(76, 1, 0);
#endif
#endif

    demoEnd = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    cancel = demoEnd ^ 1;

    if (cancel) {
#ifdef VERSION_AUG6
        scpAdpcmFadeClose(st13c_adpcm2, 192);
#else
        scpAdpcmFadeCloseFunc(&st13c_adpcm2, 256);
#endif

        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
    }

    iosThreadSetPri(&((GProc *)th1)->thread, 34);
    iosThreadSetPri(&((GProc *)th2)->thread, 34);
    iosThreadSetPri(&((GProc *)th3)->thread, 34);

    if (cancel) {
        {
            AnimSet16 w = conte05Anims;

            for (i = 0; i < 16; i++) {
                stage_SetAnimation(w.anim[i], 1, -1);
                _ACTWait(1);
            }
        }

        jimakuUndisp(&jimaku_msg);

#ifdef VERSION_AUG6
        scpSearchGobj(110)->active = 1;
        scpSearchGobj(111)->active = 1;
        scpSearchGobj(112)->active = 1;
        scpSearchGobj(50)->active = 1;

        scpTorchLightOn(126);
        gflagOn(22);
#else
        scpSearchGobj(128)->active = 1;
        scpSearchGobj(129)->active = 1;
        scpSearchGobj(130)->active = 1;
        scpSearchGobj(54)->active = 1;

        scpTorchLightOn(144);
        ResetHandCameraLimitInDemo();
        gflagOn(23);
#endif
        _ACTWait(10);

        Generator_QuickCall(bossGenerator);
        Generator_MaskOff(bossGenerator);

#ifdef VERSION_AUG6
        if (isEnemyActive(scpSearchGobj(132)) == 0) {
#else
        if (isEnemyActive(scpSearchGobj(150)) == 0) {
#endif
            sceVu0FVECTOR zero;

            memset(zero, 0, 16);
#ifdef VERSION_AUG6
            DirectCallEnemy(scpSearchGobj(132), bossGenerator, zero, zero, 0);
            iosOmSendMail(scpSearchGobj(132), 239, scpSearchGobj(132));
#else
            DirectCallEnemy(scpSearchGobj(150), bossGenerator, zero, zero, 0);
            iosOmSendMail(scpSearchGobj(150), 258, scpSearchGobj(150));
#endif
            _ACTWait(1);
        }

        scpPlayStart(boyGObj);
        scpPlayStart(girlGObj);
#ifdef VERSION_AUG6
        scpPlayStart(scpSearchGobj(132));
#else
        scpPlayStart(scpSearchGobj(150));
#endif

        fightSoundProcessRequestStart();

#ifdef VERSION_AUG6
        stage_SetAnimation(61, 0, -1);
        stage_SetAnimation(62, 0, -1);
        stage_SetAnimation(63, 0, -1);
        stage_SetAnimation(575, 1, 0);

        scpPlayMot(scpSearchGobj(132), 889);
        SetCameraFlag_LwsCutBack();
        scpPlayEnd(scpSearchGobj(132));
#else
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(70, 0, -1);
        stage_SetAnimation(71, 0, -1);
        stage_SetAnimation(72, 0, -1);
        stage_SetAnimation(643, 1, 0);
#else
        stage_SetAnimation(74, 0, -1);
        stage_SetAnimation(75, 0, -1);
        stage_SetAnimation(76, 0, -1);
        stage_SetAnimation(647, 1, 0);
#endif

        scpPlayMot(scpSearchGobj(150), 937);
        SetCameraFlag_LwsCutBack();
        scpPlayEnd(scpSearchGobj(150));
#endif
        scpWakeupEnemyAll();

        _ACTWait(10);

#ifdef VERSION_AUG6
        scpPlayMot(boyGObj, 317);
        stage_SetAnimation(574, 1, 0);
        scpTorchLightOff(126);
        scpFadeIn(3.0f);
    }

    scpPlayMot(girlGObj, 693);
    scpPlayMot(scpSearchGobj(132), 921);

    while (stage_ContinueAnimation(574, 575) == 0) {
#else
        scpPlayMot(boyGObj, 323);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(642, 1, 0);
#else
        stage_SetAnimation(646, 1, 0);
#endif
        scpTorchLightOff(144);
        scpFadeIn(3.0f);
    } else {
        Generator_MaskOff(bossGenerator);
    }

    scpPlayMot(girlGObj, 736);
    scpPlayStart(scpSearchGobj(150));
    scpPlayMot(scpSearchGobj(150), 968);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(642, 643) == 0) {
#else
    while (stage_ContinueAnimation(646, 647) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(boyGObj, 318);
    scpPlayMot(scpSearchGobj(132), 889);

    while (stage_CheckAnimationFinish(575) == 0) {
#else
    scpPlayMot(boyGObj, 324);
    scpPlayMot(scpSearchGobj(150), 937);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(643) == 0) {
#else
    while (stage_CheckAnimationFinish(647) == 0) {
#endif
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(boyGObj, 0);
#ifdef VERSION_AUG6
    scpPlayEnd(scpSearchGobj(132));
    scpWakeupEnemyAll();
    ACTEnemyForceSwitchToCarry(scpSearchGobj(132));
    scpTorchLightOff(126);

    scpSearchGobj(126)->active = 0;
#else
    scpPlayEnd(scpSearchGobj(150));
    scpWakeupEnemyAll();
    ACTEnemyForceSwitchToCarry(scpSearchGobj(150));
    scpTorchLightOff(144);

    scpSearchGobj(144)->active = 0;
#endif

    scpPlayEnd(boyGObj);
    scpPlayEnd(girlGObj);

#ifdef VERSION_AUG6
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);

    _ACTWait(30);
    gflagOn(24);
    SetWeaponTorchChainReactionFlagAll(0);
#else
    GOBJ_ACT(scpSearchGobj(150))->flags20.ll |= 0x20000;

    scpBoyControlReadDisable = 0;
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
    lt_switch_layout(54);
#endif

    _ACTWait(30);
    gflagOn(25);
    SetWeaponTorchChainReactionFlagAll(0);

    GOBJ_ACT(boyGObj)->flags &= ~0x100000;
#endif
}

void actSt13cConte05(GObj *volatile self)
{
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
#ifdef VERSION_AUG6
    lt_switch_layout(51);
#else
    lt_switch_layout(55);
#endif
#endif
    scpBoyControlReadDisable = 1;

    scpPlayStart(boyGObj);
    scpPlayStart(girlGObj);

#ifdef VERSION_AUG6
    stage_SetAnimation(558, 1, 0);

    scpPlayMot(boyGObj, 309);

    while (stage_ContinueAnimation(558, 559) == 0) {
#else
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(626, 1, 0);
#else
    stage_SetAnimation(630, 1, 0);
#endif

    scpPlayMot(boyGObj, 315);
    scpPlayMot(girlGObj, 726);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(626, 627) == 0) {
#else
    while (stage_ContinueAnimation(630, 631) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    while (stage_ContinueAnimation(559, 560) == 0) {
#else
    SetHandCameraLimitInDemo(0, 0);
    scpPlayMot(girlGObj, 726);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(627, 628) == 0) {
#else
    while (stage_ContinueAnimation(631, 632) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(girlGObj, 683);

    while (stage_ContinueAnimation(560, 561) == 0) {
#else
    ResetHandCameraLimitInDemo();
    scpPlayMot(girlGObj, 726);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(628, 629) == 0) {
#else
    while (stage_ContinueAnimation(632, 633) == 0) {
#endif
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    scpPlayMot(girlGObj, 684);

    while (stage_ContinueAnimation(561, 562) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 310);

    while (stage_ContinueAnimation(562, 563) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 311);

    while (stage_ContinueAnimation(563, 564) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 685);
    _ACTWait(1);

    scpSearchGobj(110)->active = 1;
    scpSearchGobj(111)->active = 0;
    scpSearchGobj(112)->active = 0;
    scpSearchGobj(50)->active = 0;

    while (stage_ContinueAnimation(564, 565) == 0) {
        _ACTWait(1);
    }

    scpTorchLightOn(126);

    scpPlayMot(girlGObj, 686);

    while (stage_ContinueAnimation(565, 566) == 0) {
        _ACTWait(1);
    }

    scpSearchGobj(50)->active = 1;

    scpPlayMot(boyGObj, 312);
    scpPlayMot(girlGObj, 687);

    while (stage_ContinueAnimation(566, 567) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 313);
    scpPlayMot(girlGObj, 688);

    scpSearchGobj(111)->active = 1;
    scpSearchGobj(112)->active = 1;

    _ACTWait(300);
    gflagOn(22);

    while (stage_ContinueAnimation(567, 568) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(scpSearchGobj(132));
    scpPlayMot(scpSearchGobj(132), 917);

    while (stage_ContinueAnimation(568, 569) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 314);
    scpPlayMot(girlGObj, 689);
    scpPlayMot(scpSearchGobj(132), 917);

    while (stage_ContinueAnimation(569, 570) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 315);
    scpPlayMot(girlGObj, 690);
    scpPlayMot(scpSearchGobj(132), 918);

    while (stage_ContinueAnimation(570, 571) == 0) {
#else
    scpPlayMot(girlGObj, 727);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(629, 630) == 0) {
#else
    while (stage_ContinueAnimation(633, 634) == 0) {
#endif
#endif
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 316);
#ifdef VERSION_AUG6
    scpPlayMot(girlGObj, 691);
    scpPlayMot(scpSearchGobj(132), 919);

    while (stage_ContinueAnimation(571, 572) == 0) {
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 692);
    scpPlayMot(scpSearchGobj(132), 920);

    while (stage_ContinueAnimation(572, 573) == 0) {
#else

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(630, 631) == 0) {
#else
    while (stage_ContinueAnimation(634, 635) == 0) {
#endif
#endif
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 317);

#ifdef VERSION_AUG6
    while (stage_ContinueAnimation(573, 574) == 0) {
        _ACTWait(1);
    }
#else
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(631, 632) == 0) {
#else
    while (stage_ContinueAnimation(635, 636) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 728);
    _ACTWait(1);

    scpSearchGobj(128)->active = 1;
    scpSearchGobj(129)->active = 0;
    scpSearchGobj(130)->active = 0;
    scpSearchGobj(54)->active = 0;

    scpTorchLightOn(144);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(632, 633) == 0) {
#else
    while (stage_ContinueAnimation(636, 637) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 729);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(633, 634) == 0) {
#else
    while (stage_ContinueAnimation(637, 638) == 0) {
#endif
        _ACTWait(1);
    }

    SetHandCameraLimitInDemo(5, 5);

    scpSearchGobj(54)->active = 1;

    scpPlayMot(boyGObj, 318);
    scpPlayMot(girlGObj, 730);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(634, 635) == 0) {
#else
    while (stage_ContinueAnimation(638, 639) == 0) {
#endif
        _ACTWait(1);
    }

    ResetHandCameraLimitInDemo();

    scpPlayMot(boyGObj, 319);
    scpPlayMot(girlGObj, 731);

    scpSearchGobj(129)->active = 1;
    scpSearchGobj(130)->active = 1;

    _ACTWait(300);
    gflagOn(23);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(635, 636) == 0) {
#else
    while (stage_ContinueAnimation(639, 640) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayStart(scpSearchGobj(150));
    scpPlayMot(scpSearchGobj(150), 964);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(636, 637) == 0) {
#else
    while (stage_ContinueAnimation(640, 641) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 320);
    scpPlayMot(girlGObj, 732);
    scpPlayMot(scpSearchGobj(150), 964);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(637, 638) == 0) {
#else
    while (stage_ContinueAnimation(641, 642) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 321);
    scpPlayMot(girlGObj, 733);
    scpPlayMot(scpSearchGobj(150), 965);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(638, 639) == 0) {
#else
    while (stage_ContinueAnimation(642, 643) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 322);
    scpPlayMot(girlGObj, 734);
    scpPlayMot(scpSearchGobj(150), 966);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(639, 640) == 0) {
#else
    while (stage_ContinueAnimation(643, 644) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 735);
    scpPlayMot(scpSearchGobj(150), 967);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(640, 641) == 0) {
#else
    while (stage_ContinueAnimation(644, 645) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(boyGObj, 323);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_ContinueAnimation(641, 642) == 0) {
#else
    while (stage_ContinueAnimation(645, 646) == 0) {
#endif
        _ACTWait(1);
    }

    scpPlayMot(girlGObj, 736);
    scpPlayMot(scpSearchGobj(150), 968);
#endif

    fightSoundProcessRequestStart();

    demoEnd = 1;
    _ACTWait(0);
}
#endif
#endif

void actSt13cConte05Jimaku(GObj *volatile self)
{
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 1:
            jimakuBegin(&jimaku_msg);
            break;
        case 1630:
            jimakuOn = 1;
            jimaku_msg.sub.block = 9;
            jimaku_msg.sub.jump = -1;
            jimakuJump(&jimaku_msg);
            break;
        case 2492:
            jimaku_msg.sub.block = 6;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        case 2760:
            jimaku_msg.sub.block = 7;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        case 3712:
            jimaku_msg.sub.block = 8;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
    } while (t < 4000.0f);
    _ACTWait(0);
}

void actSt13cCageFallEffect(GObj *volatile self)
{
    EffectArg b1;
    EffectArg b2;
    EffectArg b3;
    EffectArg b4;
    EffectArg b5;
    EffectArg b6;
    EffectArg b7;
    EffectArg b8;
    EffectArg b9;
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 0:
#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
            gflagOn(21);
#else
            gflagOn(22);
#endif
            break;
        case 64:
            iosPadActRequest(boyPad, 17);
            b1 = cageFallEffect1;
            scpEffectStart(&b1, 0);
            b2 = cageFallEffect2;
            scpEffectStart(&b2, 0);
            break;
        case 68:
            b3 = cageFallEffect3;
            scpEffectStart(&b3, 0);
            b4 = cageFallEffect4;
            scpEffectStart(&b4, 0);
            break;
        case 96:
            b5 = cageFallEffect5;
            scpEffectStart(&b5, 0);
            b6 = cageFallEffect6;
            scpEffectStart(&b6, 0);
            b7 = cageFallEffect7;
            scpEffectStart(&b7, 0);
            break;
        case 180:
            iosPadActRequest(boyPad, 15);
            break;
        case 300:
            b8 = cageFallEffect8;
            scpEffectStart(&b8, 0);
            b9 = cageFallEffect9;
            scpEffectStart(&b9, 0);
            break;
        case 380:
            iosPadActRequest(boyPad, 16);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
    } while (t < 400.0f);
    _ACTWait(0);
}

#ifdef VERSION_NTSC
inline void actSt13cEnemy(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    bossGenerator = self;
    Generator_Mask(self);

    while (gflagChk(22) == 0) {
        _ACTWait(1);
    }

    Generator_Call(scpSearchGobj(135));
    _ACTWait(180);

    Generator_Call(self);
    scpSleepEnemyAll();
    gflagOff(22);
}

inline void actE3St13cSekizoEvent(int x) /* derived name */
{
    volatile int local = x;
}

inline void actSt13cSekizo(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);
    _ACTWait(1);

    scpSekizou(self, 29, 64, 0, 17, -300.0f, -100.0f, 100.0f, -300.0f, -100.0f, 0.0f);

    if (gflagChk(29) == 0) {
        SetWayGroupActive(2, 0);
    } else {
        SetWayGroupActive(2, 1);
    }
}

static ActMail sekizoJimaku_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cSekizoJimaku(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(29) == 0) {
        sekizoJimaku_mes[0].func = actSt13cSekizoJimakuChk;
        act->mail = sekizoJimaku_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

inline void actSt13cSekizoJimakuChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (gflagChk(29) == 0) {
        _ACTWait(1);
    }

    gflagOff(357);
    actCreateSubThread(actSt13cSekizoJimakuEff, 21);
}

inline void actSt13cSekizoJimakuEff(GObj *volatile self)
{
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 1:
            jimakuBegin(&jimaku_msg);
            break;
        case 45:
            jimaku_msg.sub.block = 19;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
    } while (t < 500.0f);
}

static ActMail girlCarry_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cGirlCarry(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(26) == 0) {
        girlCarry_mes[0].func = actSt13cGirlCarryChk;
        act->mail = girlCarry_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

void actSt13cGirlCarryChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);
    static ActMail girlCarryChk_mes[2] = {{397}, {396}}; /* derived name */

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (gflagChk(24) == 0 || GOBJ_ACT(girlGObj)->actMode == 107 ||
           GOBJ_ACT(girlGObj)->actMode == 106 || gflagChk(27) != 0) {
        _ACTWait(1);
    }

    _ACTWait(15);

    scpPlayStart(girlGObj);
    scpPlayMot(girlGObj, 569);
    scpPlayWaitMotEnd(girlGObj);
    scpPlayMot(girlGObj, 552);

    gflagOn(25);

    girlCarryChk_mes[0].func = actSt13cGirlCarryAgainChk;
    act->mail = girlCarryChk_mes;
    ACTSendMailCorrect(self, 397);
    _ACTWait(0);

    _ACTWait(1);
}

static ActMail girlCarryAgainChk_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cGirlCarryAgainChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (GOBJ_ACT(girlGObj)->actMode != 107) {
        _ACTWait(1);
    }

    gflagOff(25);

    girlCarryAgainChk_mes[0].func = actSt13cGirlCarryChk;
    act->mail = girlCarryAgainChk_mes;
    ACTSendMailCorrect(self, 397);
    _ACTWait(0);

    _ACTWait(1);
}

static ActMail hand_mes[2] = {{397}, {396}}; /* derived name */

inline void actSt13cHand(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(26) == 0) {
        hand_mes[0].func = actSt13cHandChk;
        act->mail = hand_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

void actSt13cHandChk(GObj *volatile self)
{
    float dir[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (1) {
        if (scpActStatusDeathFall(boyGObj) == 0 && actEnemyFlagCheckDead(scpSearchGobj(133)) != 0 &&
            scpTriggerFloorAttr(boyGObj, 0x1000000) == 0 && gflagChk(25) != 0 &&
            scpTriggerBall(girlGObj, boyGObj, 550.0f) != 0 &&
            (GOBJ_ACT(boyGObj)->pad.trg & 8) != 0 && GOBJ_ACT(girlGObj)->actMode != 106) {
            break;
        }
        if (gflagChk(28) != 0) {
            break;
        }
        _ACTWait(1);
    }

    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
    scpSleepEnemyAll();

    fightSoundProcessRequestPause();

    while (fightSoundPlayChk() != 0) {
        _ACTWait(1);
    }

    gsb_SetZoom(2.0f, 1000.0f);
    gflagOn(26);
    _ACTWait(1);

    sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    sceVu0SubVector(dir, test_CURRENTROOT(boyGObj), test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpLockMaxRotate(boyGObj, 6.0f);
    _SCPMoveByWay_ToChar(boyGObj, girlGObj, 0, 6, 50.0f, 30.0f);
    scpUnLockMaxRotate(boyGObj);

    sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    sceVu0SubVector(dir, test_CURRENTROOT(boyGObj), test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpAdpcmPlayRequestFunc(16, &hand, 1, 1, 1);
    while (hand == 0) {
        _ACTWait(1);
    }

    ACTGame_ConnectHand();

    scpPlayStart(boyGObj);
    scpPlayStart(girlGObj);
    scpPlayMot(boyGObj, 256);
    scpPlayMot(girlGObj, 678);

    actCreateSubThread(actSt13cHandJimaku, 21);

    _ACTWait(100);
    scpPlayWaitMotEnd(boyGObj);

    scpPlayMot(boyGObj, 0);
    scpPlayEnd(boyGObj);
    scpPlayMot(girlGObj, 514);
    scpPlayEnd(girlGObj);

    GOBJ_SUB(boyGObj)->ctrl.blendFrames =
        (int)((float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f * 30.0f);

    _ACTWait(1);

    iosOmSendMail(girlGObj, 60, boyGObj);

    gsb_SetZoom(1.0f, 1000.0f);
    lt_switch_layout(50);

    scpBoyControlReadDisable = 0;
    scpWakeupEnemyAll();
    fightSoundProcessRequestStart();
}
#else
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
inline void actSt13cEnemy(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

#ifndef VERSION_JUN26
    bossGenerator = self;
#endif
    Generator_Mask(self);

    while (gflagChk(22) == 0) {
        _ACTWait(1);
    }

#ifndef VERSION_JUN26
    Generator_Call(scpSearchGobj(134));
    _ACTWait(180);
#endif

    Generator_Call(self);
    scpSleepEnemyAll();
    gflagOff(22);
}

#ifdef VERSION_JUN26
/* the Aug-6 listing's name (PAL renames it actE3St13cSekizoEvent) */
inline void actE3St13cSekizoEvent(int x)
{
    volatile int local = x;
}
#else
inline void
actE3St13cSekizoEvent(int x) /* the prototype's TRFILE.TXT spells it actSt13cSekizoEvent */
{
    volatile int local = x;
}
#endif

inline void actSt13cSekizo(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);
    _ACTWait(1);

#ifdef VERSION_JUN26
    scpSekizou(self, 29, 58, 0, 20, -300.0f, -100.0f, 100.0f, -300.0f, -100.0f, 0.0f);
#else
    scpSekizou(self, 29, 64, 0, 17, -300.0f, -100.0f, 100.0f, -300.0f, -100.0f, 0.0f);
#endif

    if (gflagChk(29) == 0) {
        SetWayGroupActive(2, 0);
    } else {
        SetWayGroupActive(2, 1);
    }
}

#ifdef VERSION_JUN26
static ActMail sekizoJimaku_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail sekizoJimaku_mes[2] = {{393}, {392}}; /* derived name */
#endif

inline void actSt13cSekizoJimaku(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(29) == 0) {
        sekizoJimaku_mes[0].func = actSt13cSekizoJimakuChk;
        act->mail = sekizoJimaku_mes;
#ifdef VERSION_JUN26
        ACTSendMailCorrect(self, 377);
#else
        ACTSendMailCorrect(self, 393);
#endif
        _ACTWait(0);
    }
}

inline void actSt13cSekizoJimakuChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (gflagChk(29) == 0) {
        _ACTWait(1);
    }

    actCreateSubThread(actSt13cSekizoJimakuEff, 21);
}

inline void actSt13cSekizoJimakuEff(GObj *volatile self)
{
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 1:
            jimakuBegin(&jimaku_msg);
            break;
#ifdef VERSION_JUN26
        case 60:
#else
        case 45:
#endif
            jimaku_msg.sub.block = 19;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
    } while (t < 500.0f);
}

#ifdef VERSION_JUN26
static ActMail girlCarry_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail girlCarry_mes[2] = {{393}, {392}}; /* derived name */
#endif

inline void actSt13cGirlCarry(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(26) == 0) {
        girlCarry_mes[0].func = actSt13cGirlCarryChk;
        act->mail = girlCarry_mes;
#ifdef VERSION_JUN26
        ACTSendMailCorrect(self, 377);
#else
        ACTSendMailCorrect(self, 393);
#endif
        _ACTWait(0);
    }
}

void actSt13cGirlCarryChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);
#ifdef VERSION_JUN26
    static ActMail girlCarryChk_mes[2] = {{377}, {376}}; /* derived name */
#else
    static ActMail girlCarryChk_mes[2] = {{393}, {392}}; /* derived name */
#endif

    if (girlGObj == 0) {
        _ACTWait(0);
    }

#ifdef VERSION_JUN26
    while (gflagChk(24) == 0 || GOBJ_ACT(girlGObj)->actMode == 106 ||
           GOBJ_ACT(girlGObj)->actMode == 105 || gflagChk(27) != 0) {
#else
    while (gflagChk(24) == 0 || GOBJ_ACT(girlGObj)->actMode == 107 ||
           GOBJ_ACT(girlGObj)->actMode == 106 || gflagChk(27) != 0) {
#endif
        _ACTWait(1);
    }

#ifdef VERSION_JUN26
    gflagOn(25);
#endif
    _ACTWait(15);

    scpPlayStart(girlGObj);
#ifdef VERSION_JUN26
    scpPlayMot(girlGObj, 581);
    scpPlayWaitMotEnd(girlGObj);
    scpPlayMot(girlGObj, 564);
#else
    scpPlayMot(girlGObj, 570);
    scpPlayWaitMotEnd(girlGObj);
    scpPlayMot(girlGObj, 553);

    gflagOn(25);
#endif

    girlCarryChk_mes[0].func = actSt13cGirlCarryAgainChk;
    act->mail = girlCarryChk_mes;
#ifdef VERSION_JUN26
    ACTSendMailCorrect(self, 377);
#else
    ACTSendMailCorrect(self, 393);
#endif
    _ACTWait(0);

    _ACTWait(1);
}

#ifdef VERSION_JUN26
static ActMail girlCarryAgainChk_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail girlCarryAgainChk_mes[2] = {{393}, {392}}; /* derived name */
#endif

inline void actSt13cGirlCarryAgainChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);

    if (girlGObj == 0) {
        _ACTWait(0);
    }

#ifdef VERSION_JUN26
    while (GOBJ_ACT(girlGObj)->actMode != 106) {
#else
    while (GOBJ_ACT(girlGObj)->actMode != 107) {
#endif
        _ACTWait(1);
    }

    gflagOff(25);

    girlCarryAgainChk_mes[0].func = actSt13cGirlCarryChk;
    act->mail = girlCarryAgainChk_mes;
#ifdef VERSION_JUN26
    ACTSendMailCorrect(self, 377);
#else
    ACTSendMailCorrect(self, 393);
#endif
    _ACTWait(0);

    _ACTWait(1);
}

#ifdef VERSION_JUN26
static ActMail hand_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail hand_mes[2] = {{393}, {392}}; /* derived name */
#endif

inline void actSt13cHand(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(26) == 0) {
        hand_mes[0].func = actSt13cHandChk;
        act->mail = hand_mes;
#ifdef VERSION_JUN26
        ACTSendMailCorrect(self, 377);
#else
        ACTSendMailCorrect(self, 393);
#endif
        _ACTWait(0);
    }
}
#else
static void actSt13cSekizoChk(GObj *volatile self)
{
    /* the SE handle, which the sound subsystem owns; here it is never
       written before soundSeDefStop reads it back */
    volatile int se;
    float dir[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, boyGObj, 200.0f) == 0 ||
           scpTriggerBall(self, girlGObj, 200.0f) == 0 || gflagChk(28) == 0) {
        _ACTWait(1);
    }

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
    scpBoyControlReadDisable = 1;
    SetWayGroupActive(2, 1);

    scpAdpcmPlayRequestFunc(17, &hand, 1, 1, 1);
    while (hand == 0) {
        _ACTWait(1);
    }

    scpKillEnemyAll();
    scpMaskGeneratorAll();

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(73, 1, 0);
#else
    stage_SetAnimation(77, 1, 0);
#endif

    st13c_yure = iosPadActRequest(boyPad, 9);
    st13c_yure_vol = 128;
    iosPadActVolumeSet(st13c_yure, 128);

    scpPlayStart(boyGObj);
    scpPlayStart(girlGObj);
    scpPlayMot(boyGObj, 0);
    scpPlayMot(girlGObj, 532);
    scpPlayPosSet(boyGObj, -300.0f, -100.0f, 100.0f);
    scpPlayPosSet(girlGObj, -300.0f, -100.0f, 0.0f);
    _ACTWait(1);

    sceVu0SubVector(dir, test_CURRENTROOT(self), test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpBoyControlReadDisable = 1;

    sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);

    scpSekizouCheckPoint();

    scpPlayMot(girlGObj, 645);
    scpPlayWaitMotEnd(girlGObj);

    gflagOn(31);

    soundSeDefStop(se);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(73, 180, 0) == 0) {
#else
    while (stage_CheckAnimationFrame(77, 180, 0) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    iosPadActStop(st13c_yure);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(73) == 0) {
#else
    while (stage_CheckAnimationFinish(77) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    scpPlayMot(girlGObj, 532);
    scpPlayEnd(girlGObj);
    scpPlayMot(boyGObj, 0);
    scpPlayEnd(boyGObj);

    scpBoyControlReadDisable = 0;
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
    lt_switch_layout(54);
#endif
}

void actSt13cGirlCarryChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (gflagChk(25) == 0 || GOBJ_ACT(girlGObj)->actMode == 111 ||
           GOBJ_ACT(girlGObj)->actMode == 110 || gflagChk(29) != 0) {
        _ACTWait(1);
    }

    _ACTWait(15);

    scpPlayStart(girlGObj);
    scpPlayMot(girlGObj, 595);
    scpPlayWaitMotEnd(girlGObj);
    scpPlayMot(girlGObj, 596);

    GOBJ_SUB(girlGObj)->ctrl.blendFrames =
        (int)((float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f * 30.0f);

    gflagOn(26);

    girlCarryChk_mes[0].func = actSt13cGirlCarryAgainChk;
    act->mail = girlCarryChk_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);

    _ACTWait(1);
}
#endif

void actSt13cHandChk(GObj *volatile self)
{
    float dir[4];
#if !defined(VERSION_AUG6) && !defined(VERSION_JUN26)
    GProc *th1;
    GProc *th2;
    int t;
#endif

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (1) {
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
        if (ForMotionViewer_GetCurrentMotion(boyGObj) != 83 &&
            actEnemyFlagCheckDead(scpSearchGobj(104)) != 0 &&
            scpTriggerFloorAttr(boyGObj, 0x1000000) == 0 && gflagChk(25) != 0 &&
            scpTriggerBall(girlGObj, boyGObj, 550.0f) != 0 &&
            (GOBJ_ACT(boyGObj)->pad.trg & 8) != 0 && GOBJ_ACT(girlGObj)->actMode != 105) {
#else
        if (scpActStatusDeathFall(boyGObj) == 0 && actEnemyFlagCheckDead(scpSearchGobj(132)) != 0 &&
            scpTriggerFloorAttr(boyGObj, 0x1000000) == 0 && gflagChk(25) != 0 &&
            scpTriggerBall(girlGObj, boyGObj, 550.0f) != 0 &&
            (GOBJ_ACT(boyGObj)->pad.trg & 8) != 0 && GOBJ_ACT(girlGObj)->actMode != 106) {
#endif
            break;
        }
        if (gflagChk(28) != 0) {
#else
        if (scpActStatusDeathFall(boyGObj) == 0 && actEnemyFlagCheckDead(scpSearchGobj(150)) != 0 &&
            scpTriggerFloorAttr(boyGObj, 0x1000000) == 0 &&
            scpTriggerFloorAttr(boyGObj, 0x3000000) != 0 && gflagChk(26) != 0 &&
            scpTriggerBall(girlGObj, boyGObj, 550.0f) != 0 &&
            (GOBJ_ACT(boyGObj)->pad.trg & 8) != 0 && GOBJ_ACT(girlGObj)->actMode != 110) {
            break;
        }
        if (gflagChk(30) != 0) {
#endif
            break;
        }
        _ACTWait(1);
    }

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
#ifdef VERSION_JUN26
    scpSearchGobj(104)->active = 0;
#else
    scpSearchGobj(132)->active = 0;
#endif
#else
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
    scpBoyControlReadDisable = 1;
    scpSleepEnemyAll();

    GOBJ_ACT(scpSearchGobj(150))->flags20.ll &= ~0x20000;
#endif

    fightSoundProcessRequestPause();

    while (fightSoundPlayChk() != 0) {
        _ACTWait(1);
    }

    gsb_SetZoom(2.0f, 1000.0f);
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    gflagOn(26);
#else
    gflagOn(27);
#endif
    _ACTWait(1);

    sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    sceVu0SubVector(dir, test_CURRENTROOT(boyGObj), test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    _SCPMoveByWay_ToChar(boyGObj, girlGObj, 0, 2, 50.0f, 30.0f);
#else
    scpLockMaxRotate(boyGObj, 6.0f);
    _SCPMoveByWay_ToChar(boyGObj, girlGObj, 0, 6, 50.0f, 30.0f);
    scpUnLockMaxRotate(boyGObj);
#endif

    sceVu0SubVector(dir, test_CURRENTROOT(girlGObj), test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    sceVu0SubVector(dir, test_CURRENTROOT(boyGObj), test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

#ifdef VERSION_JUN26
    scpAdpcmPlayRequestFunc(19, &hand, 1, 1, 1);
    while (hand == 0) {
#else
    scpAdpcmPlayRequestFunc(16, &st13c_reserved, 1, 1, 1);
    while (st13c_reserved == 0) {
#endif
        _ACTWait(1);
    }

    ACTGame_ConnectHand();

    scpPlayStart(boyGObj);
    scpPlayStart(girlGObj);
#ifdef VERSION_JUN26
    scpPlayMot(boyGObj, 265);
    scpPlayMot(girlGObj, 701);

    _ACTWait(100);
    actCreateSubThread(actSt13cHandJimaku, 21);

    scpPlayWaitMotEnd(boyGObj);

    scpPlayMot(boyGObj, 0);
    scpPlayEnd(boyGObj);
    scpPlayMot(girlGObj, 521);
    scpPlayEnd(girlGObj);
#else
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    scpPlayMot(boyGObj, 256);
    scpPlayMot(girlGObj, 680);

    actCreateSubThread(actSt13cHandJimaku, 21);

    _ACTWait(100);
    scpPlayWaitMotEnd(boyGObj);

    scpPlayMot(boyGObj, 0);
    scpPlayEnd(boyGObj);
    scpPlayMot(girlGObj, 514);
#else
    scpPlayMot(boyGObj, 261);
    scpPlayMot(girlGObj, 721);

    th1 = actCreateSubThread(actSt13cHandJimaku, 21);
    th2 = actCreateSubThread(actSt13cHandSub, 21);

    demoEnd = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    iosThreadSetPri(&((GProc *)th2)->thread, 34);
    iosThreadSetPri(&((GProc *)th1)->thread, 34);

    if (demoEnd == 0) {
        scpAdpcmFadeCloseFunc(&st13c_reserved, 512);

        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
        while (lt_fade_status() != 2) {
            _ACTWait(1);
        }

        jimakuUndisp(&jimaku_msg);
        scpFadeIn(3.0f);
    }

    scpPlayMot(boyGObj, 0);
    scpPlayMot(girlGObj, 532);

    gsb_SetZoom(1.0f, 1000.0f);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
    lt_switch_layout(54);
#endif

    t = (60 - systemStatus[0] * 10) / systemStatus[1];
    _ACTWait(t * 3);

    scpPlayEnd(boyGObj);
#endif
    scpPlayEnd(girlGObj);

    GOBJ_SUB(boyGObj)->ctrl.blendFrames =
        (int)((float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f * 30.0f);
#endif

    _ACTWait(1);

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
    iosOmSendMail(girlGObj, 58, boyGObj);
    _ACTWait(360);
#else
    iosOmSendMail(girlGObj, 59, boyGObj);
#endif

    gsb_SetZoom(1.0f, 1000.0f);
    lt_switch_layout(50);

    scpBoyControlReadDisable = 0;
#ifdef VERSION_JUN26
    scpSearchGobj(104)->active = 1;
#else
    scpSearchGobj(132)->active = 1;
#endif
    fightSoundProcessRequestStart();
#else
    iosOmSendMail(girlGObj, 63, boyGObj);

    scpBoyControlReadDisable = 0;
    scpWakeupEnemyAll();
    fightSoundProcessRequestStart();
    gflagOn(28);
#endif
}
#endif

void actSt13cHandJimaku(GObj *volatile self)
{
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 1:
            jimakuBegin(&jimaku_msg);
            break;
#ifdef VERSION_JUN26
        case 10:
#else
        case 110:
#endif
            jimaku_msg.sub.block = 11;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
#ifdef VERSION_JUN26
        case 130:
#else
        case 340:
#endif
            jimaku_msg.sub.block = 12;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
#ifdef VERSION_JUN26
        case 250:
#else
        case 580:
#endif
            jimaku_msg.sub.block = 13;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
#ifdef VERSION_JUN26
    } while (t < 500.0f);
#else
    } while (t < 800.0f);
#endif
}

#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
inline void actSt13cEnemyNull(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(24) == 0) {
        _ACTWait(1);
    }

    Generator_MaskOff(self);
}

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
static ActMail rescue_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail rescue_mes[2] = {{393}, {392}}; /* derived name */
#endif
#else
static ActMail rescue_mes[2] = {{397}, {396}}; /* derived name */
#endif

inline void actSt13cRescue(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

#ifdef VERSION_JUN26
    if (gflagChk(28) == 0) {
        rescue_mes[0].func = actSt13cRescueChk;
        act->mail = rescue_mes;
        ACTSendMailCorrect(self, 377);
#else
    if (gflagChk(28) == 0 && gflagChk(26) == 0) {
        rescue_mes[0].func = actSt13cRescueChk;
        act->mail = rescue_mes;
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
        ACTSendMailCorrect(self, 393);
#else
        ACTSendMailCorrect(self, 397);
#endif
#endif
        _ACTWait(0);
    }
}

inline void actSt13cRescueChk(GObj *volatile self)
{
    if (girlGObj == 0) {
        _ACTWait(0);
    }

#ifdef VERSION_JUN26
    while (GOBJ_ACT(girlGObj)->actMode != 105) {
#else
    while (GOBJ_ACT(girlGObj)->actMode != 106) {
#endif
        _ACTWait(1);
    }

    gflagOn(27);
    scpBoyControlReadDisable = 1;
    _ACTWait(200);

    scpPlayStart(girlGObj);
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
    scpPlayMot(girlGObj, 564);
#else
    scpPlayMot(girlGObj, 553);
#endif
#else
    scpPlayMot(girlGObj, 552);
#endif
    _ACTWait(120);

    gflagOn(28);
}

inline void actSt13cBukiEvent(int x)
{
    volatile int local = x;
}

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
static ActMail buki_mes[2] = {{377}, {376}}; /* derived name */
#else
static ActMail buki_mes[2] = {{393}, {392}}; /* derived name */
#endif
#else
static ActMail buki_mes[2] = {{397}, {396}}; /* derived name */
#endif

inline void actSt13cBuki(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    buki_mes[0].func = actSt13cBukiChk;
    act->mail = buki_mes;
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
    ACTSendMailCorrect(self, 377);
#else
    ACTSendMailCorrect(self, 393);
#endif
#else
    ACTSendMailCorrect(self, 397);
#endif
    _ACTWait(0);
}

inline void actSt13cBukiChk(GObj *volatile self)
{
#ifdef VERSION_JUN26
    while (ForMotionViewer_GetCurrentMotion(boyGObj) != 237) {
        _ACTWait(1);
    }
    stage_SetAnimation(57, -1, -2);
#else
    while (ForMotionViewer_GetCurrentMotion(boyGObj) != 227) {
        _ACTWait(1);
    }
    stage_SetAnimation(63, -1, -2);
#endif
}
#else
void actSt13cSleep(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(19) == 0) {
        sleep_mes[0].func = actSt13cSleepChk;
        act->mail = sleep_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cCageDown(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(20) == 0) {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(68, 0, 0);
#endif
        stage_SetAnimation(72, 0, 0);
#if !defined(VERSION_JPN) && !defined(VERSION_KOR) && !defined(VERSION_CN) && !defined(VERSION_CHN)
        stage_SetAnimation(76, 0, 0);
#endif

        cageDown_mes[0].func = actSt13cCageDownMain;
        act->mail = cageDown_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }

    if (gflagChk(20) != 0) {
        CameraSetCameraSet(37);
    }
}

void actSt13cCageFallReady(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(22) == 0) {
        cageFallReady_mes[0].func = actSt13cCageFallReadyChk;
        act->mail = cageFallReady_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cEnemy(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    bossGenerator = self;
    Generator_Mask(self);

    while (gflagChk(23) == 0) {
        _ACTWait(1);
    }

    Generator_Call(scpSearchGobj(152));
    _ACTWait(180);

    Generator_Call(self);
    scpSleepEnemyAll();
    gflagOff(23);
}

void actSt13cEnemyNull(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(25) == 0) {
        _ACTWait(1);
    }

    Generator_MaskOff(self);
}

void actSt13cSekizo(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(31) == 0) {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(73, 0, 0);
#else
        stage_SetAnimation(77, 0, 0);
#endif
        SetWayGroupActive(2, 0);

        sekizo_mes[0].func = actSt13cSekizoChk;
        act->mail = sekizo_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    } else {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(73, 0, -1);
#else
        stage_SetAnimation(77, 0, -1);
#endif
        SetWayGroupActive(2, 1);
    }
}

void actSt13cSekizoJimaku(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(31) == 0) {
        sekizoJimaku_mes[0].func = actSt13cSekizoJimakuChk;
        act->mail = sekizoJimaku_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cHand(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(27) == 0) {
        hand_mes[0].func = actSt13cHandChk;
        act->mail = hand_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cGirlCarry(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(27) == 0) {
        girlCarry_mes[0].func = actSt13cGirlCarryChk;
        act->mail = girlCarry_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cRescue(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    if (gflagChk(30) == 0 && gflagChk(27) == 0) {
        rescue_mes[0].func = actSt13cRescueChk;
        act->mail = rescue_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cBuki(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);

    _ACTWait(1);

    buki_mes[0].func = actSt13cBukiChk;
    act->mail = buki_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);
}

void actE3St13cSekizo(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);
    _ACTWait(1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    scpSekizou(self, 31, 73, 0, 17, -300.0f, -100.0f, 100.0f, -300.0f, -100.0f, 0.0f);
#else
    scpSekizou(self, 31, 77, 0, 17, -300.0f, -100.0f, 100.0f, -300.0f, -100.0f, 0.0f);
#endif

    if (gflagChk(31) == 0) {
        SetWayGroupActive(2, 0);
    } else {
        SetWayGroupActive(2, 1);
    }
}

void actSt13cBmg1Event(int x)
{
    volatile int local = x;
}

void actSt13cSleepEvent(int x)
{
    volatile int local = x;
}

void actSt13cSleepChk(GObj *volatile self)
{
    long long ofs[2];
    float dir[4];

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerBall(self, girlGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

    scpPlayStart(girlGObj);
    _ACTWait(1);

    ofs[0] = sleepFacePos.d[0];
    ofs[1] = sleepFacePos.d[1];
    sceVu0SubVector(dir, ofs, test_CURRENTROOT(girlGObj));
    scpPlayMotDir(girlGObj, dir);

    scpPlayMotReq(girlGObj, 285);
}

void actSt13cCageDownMain(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = cageDownMain_mes;
    while (1) {
        _ACTWait(1);
    }
}

void actSt13cCageDownSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    if (gflagChk(20) == 0) {
        cageDownSwitch_mes[0].func = actSt13cCage1stDown;
        sub->mail = cageDownSwitch_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt13cCage1stDownDemo(GObj *volatile self)
{
    scpPlayStart(boyGObj);
    scpPlayMot(boyGObj, 313);
    scpPlayWaitMotEnd(boyGObj);
    _ACTWait(240);
    demoEnd = 1;
    _ACTWait(0);
}

void actSt13cCageFallReadyChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (scpTriggerFloorAttr(boyGObj, 0x2000000) == 0 || gflagChk(20) == 0) {
        _ACTWait(1);
    }

    scpAdpcmPlayRequestFunc(15, &st13c_adpcm2, 1, 1, 0);
}

void actSt13cCageFallEvent(int x)
{
    volatile int local = x;
}

static void actE3St13cSekizoEvent(int x)
{
    volatile int local = x;
}

void actSt13cSekizoJimakuChk(GObj *volatile self)
{
    GObj *x = self;

    actInitialize(self);

    _ACTWait(1);

    while (gflagChk(31) == 0) {
        _ACTWait(1);
    }

    gflagOff(390);
    actCreateSubThread(actSt13cSekizoJimakuEff, 21);
}

void actSt13cSekizoJimakuEff(GObj *volatile self)
{
    float t;
    float tn;
    int n;

    t = 0.0f;
    do {
        switch ((int)t) {
        case 1:
            jimakuBegin(&jimaku_msg);
            break;
        case 45:
            jimaku_msg.sub.block = 19;
            jimaku_msg.sub.jump = -1;
            jimakuOn = 1;
            jimakuJump(&jimaku_msg);
            break;
        }

        n = (int)t;
        tn = t + (float)((60 - systemStatus[0] * 10) / systemStatus[1]) / 60.0f;
        if (n != (int)tn) {
            _ACTWait(1);
            t = tn;
        } else {
            t = tn + 1.0f;
        }
    } while (t < 500.0f);
}

void actSt13cGirlCarryAgainChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (GOBJ_ACT(girlGObj)->actMode != 111) {
        _ACTWait(1);
    }

    gflagOff(26);

    girlCarryAgainChk_mes[0].func = actSt13cGirlCarryChk;
    act->mail = girlCarryAgainChk_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);

    _ACTWait(1);
}

static void actSt13cHandSub(GObj *volatile self)
{
    _ACTWait(100);
    scpPlayWaitMotEnd(boyGObj);
    demoEnd = 1;
    _ACTWait(0);
}

void actSt13cRescueChk(GObj *volatile self)
{
    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (GOBJ_ACT(girlGObj)->actMode != 110) {
        _ACTWait(1);
    }

    gflagOn(29);
    scpBoyControlReadDisable = 1;
    _ACTWait(200);

    scpPlayStart(girlGObj);
    scpPlayMot(girlGObj, 596);
    _ACTWait(120);

    gflagOn(30);
}

void actSt13cBukiEvent(int x)
{
    volatile int local = x;
}

void actSt13cBukiChk(GObj *volatile self)
{
    while (ForMotionViewer_GetCurrentMotion(boyGObj) != 231) {
        _ACTWait(1);
    }
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(72, -1, -2);
#else
    stage_SetAnimation(76, -1, -2);
#endif
}
#endif
