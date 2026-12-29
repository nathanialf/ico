#include "st24a.h"
#include "layout_texture.h"
#include "thread.h"
#include "adpcm_init.h"
#include "s_init.h"
#include "act.h"
#include "gobj_process.h"
#include "commonact.h"
#include "camera-root.h"
#include "gflag.h"
#include "StageAnimation.h"
#include <libvu0.h>
#include "typedef.h"
#include "script.h"
#include "main.h"

#ifdef VERSION_NTSC
static ActMail sword_mes[2] = {{397}, {396}}; /* derived name */
#else
#ifdef VERSION_AUG6
static ActMail sword_mes[2] = {{393}, {392}}; /* derived name */
#else
#ifdef VERSION_JUN26
static ActMail sword_mes[2] = {{377}, {376}}; /* derived name */
#else
static void actSt24aSwordSub(GObj *volatile self);

static ActMail sword_mes[2] = {{430}, {429}}; /* derived name */

static ActMail demoCam_mes[2] = {{430}, {429}}; /* derived name */

/* .sbss: the demo's own end flag, raised by the subthread the wait loop below
   spins for. */
static int demoEnd;
#endif
#endif
#endif

static const Vec16 swordChkPos = {{1685.0f, -1080.0f, -1000.0f, 1.0f}}; /* derived name */

/* .sdata: the sword's object. */
SqEntry *sword = 0;

#if defined(VERSION_NTSC) || defined(VERSION_AUG6) || defined(VERSION_JUN26)
void actSt24aSwordChk(GObj *volatile self)
{
    float v[4];
    float dir[4];

    while (scpGameStat_BoyWeaponkind() != 5 || scpTriggerBall(self, boyGObj, 300.0f) == 0) {
        _ACTWait(1);
    }
    lt_switch_layout(51);
    scpBoyControlReadDisable = 1;
    scpPlayStart(boyGObj);
#ifdef VERSION_JUN26
    scpPlayMot(boyGObj, 0);
    gflagOn(285);
    soundSeDefPlay(1285, 0, 0, 1);
    _ACTWait(60);
    scpAdpcmPlayRequestFunc(36, &sword, 1, 1, 1);
#else
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    scpPlayMot(boyGObj, 0);
    gflagOn(299);
#else
    gflagOn(300);
#endif
    soundSeDefPlay(1316, 0, 0, 1);
    _ACTWait(60);
    scpAdpcmPlayRequestFunc(33, &sword, 1, 1, 1);
#endif
    while (sword == 0) {
        _ACTWait(1);
    }
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
    stage_SetAnimation(119, 1, 0);
#else
    stage_SetAnimation(132, 1, 0);
#endif
#else
    stage_SetAnimation(133, 1, 0);
#endif
    scpPlayPosSet(boyGObj, 1685.0f, -1080.0f, -550.0f);
    *(Vec16 *)v = swordChkPos;
    sceVu0SubVector(dir, v, test_CURRENTROOT(boyGObj));
    scpPlayMotDir(boyGObj, dir);
    _ACTWait(300);
#ifdef VERSION_JUN26
    scpPlayMot(boyGObj, 253);
    while (stage_CheckAnimationFinish(119) == 0) {
#else
    scpPlayMot(boyGObj, 246);
#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    while (stage_CheckAnimationFinish(132) == 0) {
#else
    while (stage_CheckAnimationFinish(133) == 0) {
#endif
#endif
        _ACTWait(1);
    }
    _ACTWait(1);
    scpPlayMot(boyGObj, 0);
    scpPlayEnd(boyGObj);
    lt_switch_layout(50);
    scpBoyControlReadDisable = 0;
}

void actSt24aSword(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

#ifdef VERSION_JUN26
    if (gflagChk(285) == 0) {
        sword_mes[0].func = actSt24aSwordChk;
        act->mail = sword_mes;
        ACTSendMailCorrect(self, 377);
#else
    ScpCallCameraSetTarget(363.0f, 1307.0f, -3297.0f);

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
    if (gflagChk(299) == 0) {
        sword_mes[0].func = actSt24aSwordChk;
        act->mail = sword_mes;
        ACTSendMailCorrect(self, 393);
#else
    if (gflagChk(300) == 0) {
        sword_mes[0].func = actSt24aSwordChk;
        act->mail = sword_mes;
        ACTSendMailCorrect(self, 397);
#endif
#endif
        _ACTWait(0);
    }
}

void actSt24aSaku(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

#if defined(VERSION_AUG6) || defined(VERSION_JUN26)
#ifdef VERSION_JUN26
    stage_SetAnimation(117, 0, 0);
#else
    stage_SetAnimation(130, 0, 0);
#endif
#else
    stage_SetAnimation(131, 0, 0);
#endif
}
#else
void actSt24aSwordChk(GObj *volatile self)
{
    float v[4];
    float dir[4];
    GProc *th;

    while ((GOBJ_ACT(boyGObj)->pad.trg & 0x20) == 0 || scpTriggerBall(self, boyGObj, 100.0f) == 0) {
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
    scpPlayStart(boyGObj);
    gflagOn(329);
    soundSeDefPlay(1343, 0, 0, 1);
    scpAdpcmPlayRequestFunc(34, &sword, 1, 1, 0);
    th = actCreateSubThread(actSt24aSwordSub, 21);
    demoEnd = 0;
    while (demoEnd == 0 && ((pad[0].flags & 0x800) == 0 || scpAdpcmPlayRequestNum() != 0)) {
        _ACTWait(1);
    }
    iosThreadSetPri(&th->thread, 34);
    if (demoEnd == 0) {
        scpFadeOut(16.0f, 0, 0, 0);
        while (sword == 0) {
            _ACTWait(1);
        }
        scpAdpcmFadeCloseFunc(&sword, 512);
        while (scpFadeChk() != 0) {
            _ACTWait(1);
        }
        while (lt_fade_status() != 2) {
            _ACTWait(1);
        }
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
        stage_SetAnimation(149, 0, -1);
#else
        stage_SetAnimation(153, 0, -1);
#endif
        scpPlayPosSet(boyGObj, 1685.0f, -1080.0f, -550.0f);
        *(Vec16 *)v = swordChkPos;
        sceVu0SubVector(dir, v, test_CURRENTROOT(boyGObj));
        scpPlayMotDir(boyGObj, dir);
        SetCameraFlag_LwsCutBack();
        scpSetBoyWeaponGObj(scpSearchGobj(2098));
        scpFadeIn(3.0f);
    }
    scpPlayMot(boyGObj, 0);
    scpPlayEnd(boyGObj);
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

static void actSt24aDemoCamChk(GObj *volatile self)
{
    while (scpTriggerBall(self, boyGObj, 700.0f) == 0) {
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
    gflagOn(330);
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(150, 1, 0);
#else
    stage_SetAnimation(154, 1, 0);
#endif
    SetCameraFlag_LwsCutBack();
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(150) == 0) {
#else
    while (stage_CheckAnimationFinish(154) == 0) {
#endif
        if (pad[0].flags & 0x800) {
            if (scpAdpcmPlayRequestNum() == 0) {
                scpFadeOut(16.0f, 0, 0, 0);
                while (scpFadeChk() != 0) {
                    _ACTWait(1);
                }
                while (lt_fade_status() != 2) {
                    _ACTWait(1);
                }
#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
                stage_SetAnimation(150, 0, -1);
#else
                stage_SetAnimation(154, 0, -1);
#endif
                scpFadeIn(3.0f);
                break;
            }
        }
        _ACTWait(1);
    }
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

void actSt24aSword(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    ScpCallCameraSetTarget(363.0f, 1307.0f, -3297.0f);

    if (gflagChk(329) == 0) {
        sword_mes[0].func = actSt24aSwordChk;
        act->mail = sword_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

void actSt24aSaku(GObj *volatile self)
{
    GObj *x = self;
    actInitialize(self);
    _ACTWait(1);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(147, 0, 0);
#else
    stage_SetAnimation(151, 0, 0);
#endif
}

void actSt24aDemoCam(GObj *volatile self)
{
    GObj *x = self;
    Act *act = actInitialize(self);
    _ACTWait(1);

    if (gflagChk(330) == 0) {
        demoCam_mes[0].func = actSt24aDemoCamChk;
        act->mail = demoCam_mes;
        ACTSendMailCorrect(self, 430);
        _ACTWait(0);
    }
}

static void actSt24aSwordSub(GObj *volatile self)
{
    while (sword == 0) {
        _ACTWait(1);
    }
    AdpcmPlay(sword->stream);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    stage_SetAnimation(149, 1, 0);
#else
    stage_SetAnimation(153, 1, 0);
#endif

    scpPlayMot(boyGObj, 250);

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFrame(149, 21, 0) == 0) {
#else
    while (stage_CheckAnimationFrame(153, 21, 0) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    scpSetBoyWeaponGObj(scpSearchGobj(2098));

#if defined(VERSION_JPN) || defined(VERSION_KOR) || defined(VERSION_CN) || defined(VERSION_CHN)
    while (stage_CheckAnimationFinish(149) == 0) {
#else
    while (stage_CheckAnimationFinish(153) == 0) {
#endif
        _ACTWait(1);
    }
    _ACTWait(1);

    demoEnd = 1;
    _ACTWait(0);
}
#endif
