#include "st08a.h"
#include "debug.h"
#include "layout_texture.h"
#include "pad.h"
#include "thread.h"
#include "adpcm_init.h"
#include "s_init.h"
#include "act.h"
#include "gobj_process.h"
#include "commonact.h"
#include "way_llf.h"
#include "camera-root.h"
#include "generator.h"
#include "lws_kyomi.h"
#include "gflag.h"
#include "Shadow.h"
#include "StageAnimation.h"
#include "typedef.h"
#include "main.h"
#include "script.h"

#ifdef VERSION_JUN26
static ActMail ene1_mes[2] = {{377}, {376}}; /* derived name */

static ActMail ene2_mes[2] = {{377}, {376}}; /* derived name */

static ActMail door_main_mes[2] = {{357, actSt08aDoorSwitch}, {376}}; /* derived name */

static ActMail door_mes[2] = {{377}, {376}}; /* derived name */

static ActMail door_switch_mes[2] = {{377}, {376}}; /* derived name */

static float door_up_sound_pos[4] = {-3092.0f, -2727.0f, 3711.0f, 0.0f}; /* derived name */

void actSt08aDoor(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(66) == 0) {
        stage_SetAnimation(81, 0, 0);
        door_mes[0].func = actSt08aDoorMain;
        act->mail = door_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    } else {
        SetWayGroupActive(11, 1);
        stage_SetAnimation(81, 0, -1);
    }
}

void actSt08aEne1(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(67) == 0) {
        ene1_mes[0].func = actSt08aEne1Chk;
        act->mail = ene1_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    }
}

void actSt08aEne2(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(68) == 0) {
        ene2_mes[0].func = actSt08aEne2Chk;
        act->mail = ene2_mes;
        ACTSendMailCorrect(self, 377);
        _ACTWait(0);
    }
}

void actSt08aEnemy1(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(69) == 0) {
        _ACTWait(1);
    }

    _ACTWait(116);

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy2(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(69) == 0) {
        _ACTWait(1);
    }

    _ACTWait(100);

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy3(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(70) == 0) {
        _ACTWait(1);
    }

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy4(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(70) == 0) {
        _ACTWait(1);
    }

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aInit(void)
{
    float f = 0.95f;

    scpSetCageVelocityFriction(327, f);
    scpSetCageVelocityFriction(326, f);

    if (gflagChk(71) != 0) {
        stage_SetAnimation(301, 0, 510);
        scpSearchGobj(327)->active = 0;
    } else {
        stage_SetAnimation(301, 0, 0);
        scpSearchGobj(326)->active = 0;
    }
}

void actSt08aEne1Chk(GObj *volatile self)
{
    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while ((scpTriggerFloorAttr(girlGObj, 0x1000000) &
            scpTriggerFloorAttr(scpSearchGobj(322), 0x1000000)) == 0) {
        _ACTWait(1);
    }

    _ACTWait(30);
    gflagOn(67);
    gflagOn(69);
}

void actSt08aEne2Chk(GObj *volatile self)
{
    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerFloorAttr(girlGObj, 0x5000000) == 0) {
        _ACTWait(1);
    }

    gflagOn(68);
    gflagOn(70);
    _ACTWait(60);

    stage_SetAnimation(80, 1, 0);

    while (stage_CheckAnimationFinish(80) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);
}
#else
#ifdef VERSION_NTSC
static ActMail ene1_mes[2] = {{397}, {396}}; /* derived name */

static ActMail ene2_mes[2] = {{397}, {396}}; /* derived name */

static ActMail door_main_mes[2] = {{377, actSt08aDoorSwitch}, {396}}; /* derived name */

static ActMail door_mes[2] = {{397}, {396}}; /* derived name */

static ActMail door_switch_mes[2] = {{397}, {396}}; /* derived name */
#else
#ifdef VERSION_AUG6
static ActMail ene1_mes[2] = {{393}, {392}}; /* derived name */

static ActMail ene2_mes[2] = {{393}, {392}}; /* derived name */

static ActMail door_main_mes[2] = {{373, actSt08aDoorSwitch}, {392}}; /* derived name */

static ActMail door_mes[2] = {{393}, {392}}; /* derived name */

static ActMail door_switch_mes[2] = {{393}, {392}}; /* derived name */
#else
static void actSt08aDoorUpSub(GObj *volatile self);
static void actSt08aGirlPosChk(GObj *volatile self);
static void actSt08aHasiMain(GObj *volatile self);
static void actSt08aHasiSwitch(GObj *volatile self);
static void actSt08aHint1Chk(GObj *volatile self);
static void actSt08aTorchOffChk(GObj *volatile self);

static ActMail ene1_mes[2] = {{430}, {429}}; /* derived name */

static ActMail ene2_mes[2] = {{430}, {429}}; /* derived name */

static ActMail door_main_mes[2] = {{407, actSt08aDoorSwitch}, {429}}; /* derived name */

static ActMail door_mes[2] = {{430}, {429}}; /* derived name */

static ActMail door_switch_mes[2] = {{430}, {429}}; /* derived name */
#endif
#endif

static float door_up_sound_pos[4] = {-3092.0f, -2727.0f, 3711.0f, 0.0f}; /* derived name */

#ifdef VERSION_NTSC
static ActMail intro_mes[2] = {{397}, {396}}; /* derived name */

void actSt08aEnd(void)
{
    if (girlGObj != 0) {
        if (gflagChk(69) == 0) {
            gflagOn(358);
        }
    }
}

void actSt08aEne1Chk(GObj *volatile self)
{
    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while ((scpTriggerFloorAttr(girlGObj, 0x1000000) == 0 ||
            scpTriggerFloorAttr(boyGObj, 0x6000000) == 0) &&
           (scpTriggerFloorAttr(girlGObj, 0x1000000) &
            scpTriggerFloorAttr(scpSearchGobj(331), 0x1000000)) == 0) {
        _ACTWait(1);
    }

    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
    scpSleepEnemyOne(3453);
    gflagOn(68);
    gflagOn(70);
    stage_SetAnimation(89, 1, 0);

    while (stage_CheckAnimationFinish(89) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
    scpWakeupEnemyOne(3453);
}

void actSt08aEne2Chk(GObj *volatile self)
{
    int save;

    if (girlGObj == 0) {
        _ACTWait(0);
    }

    while (scpTriggerFloorAttr(girlGObj, 0x5000000) == 0) {
        _ACTWait(1);
    }

    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
    scpSleepEnemyOne(3453);
    gflagOff(358);
    gflagOn(69);
    gflagOn(71);
    _ACTWait(60);

    save = iosPadActRequestEnable;
    iosPadActRequestEnable = 0;

    scpKillEnemyOne(304);
    scpKillEnemyOne(305);
    scpKillEnemyOne(306);
    scpKillSpiderGroup(307);

    stage_SetAnimation(90, 1, 0);

    while (stage_CheckAnimationFinish(90) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    iosPadActRequestEnable = save;
    lt_switch_layout(50);
    scpBoyControlReadDisable = 0;
    scpWakeupEnemyOne(3453);
}

void actSt08aDoorUp(GObj *volatile self)
{
    lt_switch_layout(51);
    gflagOn(67);
    scpSleepEnemyAll();

    _ACTWait(60);

    stage_SetAnimation(91, 1, 0);

    soundSeDefPlay(1197, 0, door_up_sound_pos, 1);
    _ACTWait(30);
    soundSeDefPlay(1198, 0, door_up_sound_pos, 1);

    while (stage_CheckAnimationFinish(91) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    SetWayGroupActive(11, 1);
    scpWakeupEnemyAll();
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
}

void actSt08aDoor(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(67) == 0) {
        stage_SetAnimation(91, 0, 0);
        door_mes[0].func = actSt08aDoorMain;
        act->mail = door_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    } else {
        SetWayGroupActive(11, 1);
        stage_SetAnimation(91, 0, -1);
    }
}

void actSt08aEne1(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(68) == 0) {
        ene1_mes[0].func = actSt08aEne1Chk;
        act->mail = ene1_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

void actSt08aEne2(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(69) == 0) {
        ene2_mes[0].func = actSt08aEne2Chk;
        act->mail = ene2_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

void actSt08aEnemy1(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(70) == 0) {
        _ACTWait(1);
    }

    _ACTWait(116);

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy2(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(70) == 0) {
        _ACTWait(1);
    }

    _ACTWait(100);

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy3(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(71) == 0) {
        _ACTWait(1);
    }

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy4(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

    while (gflagChk(71) == 0) {
        _ACTWait(1);
    }

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aIntro(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(72) == 0) {
        intro_mes[0].func = actSt08aIntroChk;
        act->mail = intro_mes;
        ACTSendMailCorrect(self, 397);
        _ACTWait(0);
    }
}

void actSt08aInit(void)
{
    float f = 0.95f;

    scpSetCageVelocityFriction(336, f);
    scpSetCageVelocityFriction(335, f);

    if (gflagChk(73) != 0) {
        stage_SetAnimation(335, 0, 510);
        scpSearchGobj(336)->active = 0;
    } else {
        stage_SetAnimation(335, 0, 0);
        scpSearchGobj(335)->active = 0;
    }
}
#else
#ifdef VERSION_AUG6
static ActMail intro_mes[2] = {{393}, {392}}; /* derived name */
#else
static ActMail intro_mes[2] = {{430}, {429}}; /* derived name */

static ActMail girl_pos_mes[2] = {{430}, {429}}; /* derived name */

static ActMail hint1_mes[2] = {{430}, {429}}; /* derived name */

static ActMail hasi_main_mes[2] = {{408, actSt08aHasiSwitch}, {429}}; /* derived name */

static ActMail hasi_mes[2] = {{430}, {429}}; /* derived name */

static ActMail hasi_switch_mes[2] = {{430}, {429}}; /* derived name */

static ActMail torch_mes[2] = {{430}, {429}}; /* derived name */

static ActMail torch_on_mes[2] = {{430}, {429}}; /* derived name */

static ActMail torch_off_mes[2] = {{430}, {429}}; /* derived name */

/* .sbss: the demo's own end flag, raised by the subthreads the wait loops
   below spin for, and the flag actSt08aDoorUpSub raises when the door is all
   the way up. */
static int demoEnd;

static int doorUpDone; /* derived name */
#endif

void actSt08aEnd(void)
{
    if (girlGObj != 0) {
#ifdef VERSION_AUG6
        if (gflagChk(69) == 0) {
            gflagOn(357);
#else
        if (gflagChk(73) == 0) {
            gflagOn(391);
#endif
        }
    }
}

void actSt08aEne1Chk(GObj *volatile self)
{
    if (girlGObj == 0) {
        _ACTWait(0);
    }

#ifdef VERSION_AUG6
    while ((scpTriggerFloorAttr(girlGObj, 0x1000000) == 0 ||
            scpTriggerFloorAttr(boyGObj, 0x6000000) == 0) &&
           (scpTriggerFloorAttr(girlGObj, 0x1000000) &
            scpTriggerFloorAttr(scpSearchGobj(330), 0x1000000)) == 0) {
#else
    while (gflagChk(71) == 0 || (scpTriggerFloorAttr(boyGObj, 0x6000000) == 0 &&
                                 scpTriggerFloorAttr(girlGObj, 0x1000000) == 0)) {
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
    scpSleepEnemyOne(3415);
    gflagOn(68);
    gflagOn(70);
    stage_SetAnimation(88, 1, 0);

    while (stage_CheckAnimationFinish(88) == 0) {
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
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    scpSleepEnemyOne(3734);
#else
    scpSleepEnemyOne(3757);
#endif
    gflagOn(72);
    gflagOn(74);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(99, 1, 0);
#else
    stage_SetAnimation(103, 1, 0);
#endif

    if (scpTriggerFloorAttr(boyGObj, 0x6000000) == 0 &&
        scpTriggerFloorAttr(boyGObj, 0x1000000) == 0) {
        SetCameraFlag_LwsCutBack();
    }

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(99) == 0) {
#else
    while (stage_CheckAnimationFinish(103) == 0) {
#endif
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

#ifdef VERSION_AUG6
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
    scpWakeupEnemyOne(3415);
#else
    scpPlayMot(boyGObj, 0);
    scpBoyControlReadDisable = 0;
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
    scpWakeupEnemyOne(3734);
#else
    lt_switch_layout(54);
    scpWakeupEnemyOne(3757);
#endif
#endif
}

void actSt08aEne2Chk(GObj *volatile self)
{
#ifndef VERSION_AUG6
    int save;
#endif

    if (girlGObj == 0) {
        _ACTWait(0);
    }

#ifdef VERSION_AUG6
    while (scpTriggerFloorAttr(girlGObj, 0x5000000) == 0) {
#else
    while (gflagChk(72) == 0 || scpTriggerFloorAttr(girlGObj, 0x5000000) == 0) {
#endif
        _ACTWait(1);
    }

#ifdef VERSION_AUG6
    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
    scpSleepEnemyOne(3415);
    gflagOff(357);
    gflagOn(69);
    gflagOn(71);
    _ACTWait(60);

    scpKillEnemyOne(303);
    scpKillEnemyOne(304);
    scpKillEnemyOne(305);
    scpKillSpiderGroup(306);

    stage_SetAnimation(89, 1, 0);

    while (stage_CheckAnimationFinish(89) == 0) {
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
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    scpSleepEnemyOne(3734);
#else
    scpSleepEnemyOne(3757);
#endif
    gflagOff(391);
    gflagOn(73);
    gflagOn(75);
    _ACTWait(60);

    save = iosPadActRequestEnable;
    iosPadActRequestEnable = 0;

    scpKillEnemyOne(334);
    scpKillEnemyOne(335);
    scpKillEnemyOne(336);
    scpKillSpiderGroup(337);
    Generator_Delete(scpSearchGobj(338));
    Generator_Delete(scpSearchGobj(339));

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(100, 1, 0);
#else
    stage_SetAnimation(104, 1, 0);
#endif

    if (scpTriggerFloorAttr(boyGObj, 0x5000000) == 0) {
        SetCameraFlag_LwsCutBack();
    }

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(100) == 0) {
#else
    while (stage_CheckAnimationFinish(104) == 0) {
#endif
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

#ifdef VERSION_AUG6
    lt_switch_layout(50);
    scpBoyControlReadDisable = 0;
    scpWakeupEnemyOne(3415);
#else
    iosPadActRequestEnable = save;
    scpPlayMot(boyGObj, 0);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
    lt_switch_layout(54);
#endif
    scpBoyControlReadDisable = 0;
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    scpWakeupEnemyOne(3734);
#else
    scpWakeupEnemyOne(3757);
#endif
#endif
}

void actSt08aDoorUp(GObj *volatile self)
{
#ifdef VERSION_AUG6
    lt_switch_layout(51);
    gflagOn(67);
    scpSleepEnemyAll();

    _ACTWait(60);

    stage_SetAnimation(90, 1, 0);

    soundSeDefPlay(1197, 0, door_up_sound_pos, 1);
    _ACTWait(30);
    soundSeDefPlay(1198, 0, door_up_sound_pos, 1);

    while (stage_CheckAnimationFinish(90) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);
#else
    GProc *th;

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
    gflagOn(71);
    scpSleepEnemyAll();

    th = actCreateSubThread(actSt08aDoorUpSub, 21);
    demoEnd = 0;
    doorUpDone = 0;

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    iosThreadSetPri(&th->thread, 34);

    if (demoEnd == 0) {
        scpFadeOut(16.0f, 0, 0, 0);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
        while (lt_fade_status() != 2) {
            _ACTWait(1);
        }
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(101, 0, -1);
#else
        stage_SetAnimation(105, 0, -1);
#endif
        scpFadeIn(3.0f);
        if (doorUpDone == 0) {
            soundSeDefPlay(1222, 0, 0, 1);
        }
    }
#endif

    SetWayGroupActive(11, 1);
    scpWakeupEnemyAll();
    scpBoyControlReadDisable = 0;
#ifdef VERSION_AUG6
    lt_switch_layout(50);
#else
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

/* .sdata: the scene's stream handle. */
static SqEntry *st08a_adpcm = 0; /* derived name */

static void actSt08aHasiUpSub(GObj *volatile self)
{
    _ACTWait(60);

    while (st08a_adpcm == 0) {
        _ACTWait(1);
    }

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(102, 1, 0);
#else
    stage_SetAnimation(106, 1, 0);
#endif

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(102, 30, 0) == 0) {
#else
    while (stage_CheckAnimationFrame(106, 30, 0) == 0) {
#endif
        _ACTWait(1);
    }

    _ACTWait(1);
    AdpcmPlay(st08a_adpcm->stream);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(102, 180, 0) == 0) {
#else
    while (stage_CheckAnimationFrame(106, 180, 0) == 0) {
#endif
        _ACTWait(1);
    }

    _ACTWait(1);
    iosPadActRequest(boyPad, 17);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(102) == 0) {
#else
    while (stage_CheckAnimationFinish(106) == 0) {
#endif
        _ACTWait(1);
    }

    _ACTWait(1);
    demoEnd = 1;
    _ACTWait(0);
}

static void actSt08aHasiUp(GObj *volatile self)
{
    GProc *th;

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(53);
#else
    lt_switch_layout(52);
#endif
#else
    lt_switch_layout(55);
#endif
    gflagOn(79);
    SetWayGroupActive(30, 1);
    scpSleepEnemyAll();

    demoEnd = 0;
    scpAdpcmPlayRequestFunc(98, &st08a_adpcm, 1, 1, 0);

    th = actCreateSubThread(actSt08aHasiUpSub, 21);

    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }

    iosThreadSetPri(&th->thread, 34);

    if (demoEnd == 0) {
        scpFadeOut(16.0f, 0, 0, 0);
        while (st08a_adpcm == 0) {
            _ACTWait(1);
        }
        scpAdpcmFadeCloseFunc(&st08a_adpcm, 512);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
        while (lt_fade_status() != 2) {
            _ACTWait(1);
        }
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(102, 0, -1);
#else
        stage_SetAnimation(106, 0, -1);
#endif
        scpFadeIn(3.0f);
    }

    scpWakeupEnemyAll();
    scpSearchGobj(369)->active = 0;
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

static void actSt08aTorchOnChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);

    while (scpTriggerFloorAttr(boyGObj, 0x5000000) != 0 ||
           scpTriggerFloorAttr(boyGObj, 0x7000000) != 0 ||
           scpTriggerFloorAttr(boyGObj, 0xA000000) != 0) {
        _ACTWait(1);
    }

    ((unsigned int *)scpSearchGobj(350))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(351))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(352))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(353))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(354))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(355))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(356))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(357))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(358))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(359))[80 / 4] = 0xFFFFFFFF;
    ((unsigned int *)scpSearchGobj(348))[80 / 4] = 0xFFFFFFFF;

    torch_on_mes[0].func = actSt08aTorchOffChk;
    act->mail = torch_on_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);
}

static void actSt08aTorchOffChk(GObj *volatile self)
{
    Act *act = GOBJ_ACT(self);

    while (scpTriggerFloorAttr(boyGObj, 0x5000000) == 0 &&
           scpTriggerFloorAttr(boyGObj, 0x7000000) == 0 &&
           scpTriggerFloorAttr(boyGObj, 0xA000000) == 0) {
        _ACTWait(1);
    }

    ((int *)scpSearchGobj(350))[80 / 4] = 0;
    ((int *)scpSearchGobj(351))[80 / 4] = 0;
    ((int *)scpSearchGobj(352))[80 / 4] = 0;
    ((int *)scpSearchGobj(353))[80 / 4] = 0;
    ((int *)scpSearchGobj(354))[80 / 4] = 0;
    ((int *)scpSearchGobj(355))[80 / 4] = 0;
    ((int *)scpSearchGobj(356))[80 / 4] = 0;
    ((int *)scpSearchGobj(357))[80 / 4] = 0;
    ((int *)scpSearchGobj(358))[80 / 4] = 0;
    ((int *)scpSearchGobj(359))[80 / 4] = 0;
    ((int *)scpSearchGobj(348))[80 / 4] = 0;

    torch_off_mes[0].func = actSt08aTorchOnChk;
    act->mail = torch_off_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);
#endif
}

void actSt08aDoor(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

#ifdef VERSION_AUG6
    if (gflagChk(67) == 0) {
        stage_SetAnimation(90, 0, 0);
        door_mes[0].func = actSt08aDoorMain;
        act->mail = door_mes;
        ACTSendMailCorrect(self, 393);
#else
    if (gflagChk(71) == 0) {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(101, 0, 0);
#else
        stage_SetAnimation(105, 0, 0);
#endif
        door_mes[0].func = actSt08aDoorMain;
        act->mail = door_mes;
        ACTSendMailCorrect(self, 430);
#endif
        _ACTWait(0);
    } else {
        SetWayGroupActive(11, 1);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(101, 0, -1);
#else
#ifdef VERSION_AUG6
        stage_SetAnimation(90, 0, -1);
#else
        stage_SetAnimation(105, 0, -1);
#endif
#endif
    }
}

void actSt08aEne1(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

#ifdef VERSION_AUG6
    if (gflagChk(68) == 0) {
        ene1_mes[0].func = actSt08aEne1Chk;
        act->mail = ene1_mes;
        ACTSendMailCorrect(self, 393);
#else
    shadow_SetLength(scpSearchGobj(366)->dobj, 100.0f);
    shadow_SetLength(scpSearchGobj(367)->dobj, 100.0f);
    shadow_SetLength(scpSearchGobj(368)->dobj, 100.0f);

    if (gflagChk(72) == 0) {
        ene1_mes[0].func = actSt08aEne1Chk;
        act->mail = ene1_mes;
        ACTSendMailCorrect(self, 430);
#endif
        _ACTWait(0);
    }
}

void actSt08aEne2(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

#ifdef VERSION_AUG6
    if (gflagChk(69) == 0) {
        ene2_mes[0].func = actSt08aEne2Chk;
        act->mail = ene2_mes;
        ACTSendMailCorrect(self, 393);
#else
    if (gflagChk(73) == 0) {
        ene2_mes[0].func = actSt08aEne2Chk;
        act->mail = ene2_mes;
        ACTSendMailCorrect(self, 430);
#endif
        _ACTWait(0);
    }
}

void actSt08aEnemy1(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

#ifdef VERSION_AUG6
    while (gflagChk(70) == 0) {
#else
    while (gflagChk(74) == 0) {
#endif
        _ACTWait(1);
    }

    _ACTWait(116);

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy2(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

#ifdef VERSION_AUG6
    while (gflagChk(70) == 0) {
#else
    while (gflagChk(74) == 0) {
#endif
        _ACTWait(1);
    }

    _ACTWait(100);

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy3(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

#ifdef VERSION_AUG6
    while (gflagChk(71) == 0) {
#else
    while (gflagChk(75) == 0) {
#endif
        _ACTWait(1);
    }

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aEnemy4(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

    Generator_Mask(self);

#ifdef VERSION_AUG6
    while (gflagChk(71) == 0) {
#else
    while (gflagChk(75) == 0) {
#endif
        _ACTWait(1);
    }

    Generator_MaskOff(self);

    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
    _ACTWait(60);
    Generator_Call(self);
}

void actSt08aIntro(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

#ifdef VERSION_AUG6
    if (gflagChk(72) == 0) {
        intro_mes[0].func = actSt08aIntroChk;
        act->mail = intro_mes;
        ACTSendMailCorrect(self, 393);
        _ACTWait(0);
    }
#else
    if (gflagChk(76) == 0) {
        intro_mes[0].func = actSt08aIntroChk;
        act->mail = intro_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt08aHint1(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(77) == 0) {
        hint1_mes[0].func = actSt08aHint1Chk;
        act->mail = hint1_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    } else {
        FinishHint(2);
    }
}

void actSt08aGirlPos(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(78) == 0) {
        SleepHint(2);
        girl_pos_mes[0].func = actSt08aGirlPosChk;
        act->mail = girl_pos_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt08aHasi(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(79) == 0) {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(102, 0, 0);
#else
        stage_SetAnimation(106, 0, 0);
#endif
        hasi_mes[0].func = actSt08aHasiMain;
        act->mail = hasi_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    } else {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(102, 0, -1);
#else
        stage_SetAnimation(106, 0, -1);
#endif
        scpSearchGobj(369)->active = 0;
        SetWayGroupActive(30, 1);
    }
}

void actSt08aTorch(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    torch_mes[0].func = actSt08aTorchOffChk;
    act->mail = torch_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);
#endif
}

void actSt08aInit(void)
{
    float f = 0.95f;

#ifdef VERSION_AUG6
    scpSetCageVelocityFriction(335, f);
    scpSetCageVelocityFriction(334, f);

    if (gflagChk(73) != 0) {
        stage_SetAnimation(334, 0, 510);
        scpSearchGobj(335)->active = 0;
    } else {
        stage_SetAnimation(334, 0, 0);
        scpSearchGobj(334)->active = 0;
#else
    scpSetCageVelocityFriction(365, f);
    scpSetCageVelocityFriction(364, f);

    if (gflagChk(80) != 0) {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(366, 0, 510);
#else
        stage_SetAnimation(370, 0, 510);
#endif
        scpSearchGobj(365)->active = 0;
    } else {
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(366, 0, 0);
#else
        stage_SetAnimation(370, 0, 0);
#endif
        scpSearchGobj(364)->active = 0;
#endif
    }
}
#endif
#endif

void actSt08aDoorMain(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    scpBoyControlReadDisable = 0;

    sub->mainMail = door_main_mes;
    while (1) {
        _ACTWait(1);
    }
}

#ifdef VERSION_JUN26
void actSt08aDoorSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    door_switch_mes[0].func = actSt08aDoorUp;
    sub->mail = door_switch_mes;
    ACTSendMailCorrect(self, 377);
    _ACTWait(0);
}

void actSt08aDoorUp(GObj *volatile self)
{
    lt_switch_layout(51);
    gflagOn(66);

    _ACTWait(60);

    stage_SetAnimation(81, 1, 0);

    soundSeDefPlay(1171, 0, door_up_sound_pos, 1);
    _ACTWait(30);
    soundSeDefPlay(1172, 0, door_up_sound_pos, 1);

    while (stage_CheckAnimationFinish(81) == 0) {
        _ACTWait(1);
    }
    _ACTWait(1);

    SetWayGroupActive(11, 1);
    scpBoyControlReadDisable = 0;
    lt_switch_layout(50);
}
#else
void actSt08aDoorSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    door_switch_mes[0].func = actSt08aDoorUp;
    sub->mail = door_switch_mes;
#ifdef VERSION_NTSC
    ACTSendMailCorrect(self, 397);
#else
#ifdef VERSION_AUG6
    ACTSendMailCorrect(self, 393);
#else
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);
}

static void actSt08aDoorUpSub(GObj *volatile self)
{
    _ACTWait(60);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(101, 1, 0);
#else
    stage_SetAnimation(105, 1, 0);
#endif

    soundSeDefPlay(1221, 0, door_up_sound_pos, 1);
    _ACTWait(30);
    doorUpDone = 1;
    soundSeDefPlay(1222, 0, door_up_sound_pos, 1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(101) == 0) {
#else
    while (stage_CheckAnimationFinish(105) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    demoEnd = 1;
#endif
#endif
    _ACTWait(0);
}
#endif

#if defined(VERSION_NTSC) || defined(VERSION_AUG6)
void actSt08aIntroChk(GObj *volatile self)
{
    while (scpTriggerBall(self, boyGObj, 100.0f) == 0) {
        _ACTWait(1);
    }

    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;

    gflagOn(72);

#ifdef VERSION_AUG6
    stage_SetAnimation(114, 1, 0);
    while (stage_CheckAnimationFinish(114) == 0) {
#else
    stage_SetAnimation(115, 1, 0);
    while (stage_CheckAnimationFinish(115) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    lt_switch_layout(50);
    scpBoyControlReadDisable = 0;
}
#else
#ifndef VERSION_JUN26
void actSt08aIntroChk(GObj *volatile self)
{
    while (scpTriggerBall(self, boyGObj, 100.0f) == 0) {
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

    gflagOn(76);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(131, 1, 0);
    while (stage_CheckAnimationFinish(131) == 0) {
#else
    stage_SetAnimation(135, 1, 0);
    while (stage_CheckAnimationFinish(135) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
#ifdef VERSION_CHN
    lt_switch_layout(52);
#else
    lt_switch_layout(51);
#endif
#else
    lt_switch_layout(54);
#endif
    scpBoyControlReadDisable = 0;
}

static void actSt08aGirlPosChk(GObj *volatile self)
{
    while (girlGObj == 0 || scpTriggerBall(self, girlGObj, 200.0f) == 0) {
        _ACTWait(1);
    }

    gflagOn(78);
    WakeupHint(2);
}

static void actSt08aHint1Chk(GObj *volatile self)
{
    while (gflagChk(80) == 0) {
        _ACTWait(1);
    }

    debug_StdPrintfDummy("HINT1_FINISH!!!!!!!!!!!!!!!\n");

    gflagOn(77);
    FinishHint(2);
}

static void actSt08aHasiMain(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    scpBoyControlReadDisable = 0;

    sub->mainMail = hasi_main_mes;
    while (1) {
        _ACTWait(1);
    }
}

static void actSt08aHasiSwitch(GObj *volatile self)
{
    Act *sub = GOBJ_ACT(self);

    sub->mainMail = 0;
    scpBoyControlReadDisable = 1;

    hasi_switch_mes[0].func = actSt08aHasiUp;
    sub->mail = hasi_switch_mes;
    ACTSendMailCorrect(self, 430);
    _ACTWait(0);
}
#endif
#endif
