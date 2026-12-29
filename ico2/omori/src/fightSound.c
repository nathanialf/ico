#include "fightSound.h"
#include "adpcm_init.h"
#include "s_init.h"
#include "act-game.h"
#include "debug_exception.h"
#include "main.h"
#include "gamesys.h"
#include <assert.h>

/* set while the fight music is paused */
static int fightSoundPause = 0; /* derived name */

/* the fight loop's ADPCM handle, its volume and the open request */
static struct { /* field names derived */
    SqEntry *handle;
    int volume;
    AdpcmOpenReq req;
} fightSnd; /* derived name */

/* the fight music's step: 1 once the open is requested, 2 after it */
static int fightSoundState = 0; /* derived name */

/* set while the girl is held (status 9) or taken off the stage */
static int fightSoundGirlTaken = 0; /* derived name */

#ifdef VERSION_NTSC
static void fightSoundProcessMain(void)
{
    int req;
    int cond = 0;
    int step;

    req = 0x110001;
    fightSnd.handle = soundDataAreaSearch(&req);
    if (fightSnd.handle == 0) {
        fightSnd.volume = 0;
        if (fightSoundPause == 1) {
            return;
        }
    }
    if (systemStatus[6] != 0) {
        return;
    }
    if (systemStatus[5] == 0 && fightSoundPause != 1) {
        if (boyGObj != 0) {
            cond = 0;
            if (_ACTCharStatus_Check(boyGObj, 15) != 0) {
                cond = 1;
            }
        }
        if (systemStatus[6] == 0) {
            fightSoundGirlTaken = 0;
            if ((girlGObj != 0 && _ACTCharStatus_Check(girlGObj, 9) != 0) ||
                gamesysAnotherStageTsuresari != 0) {
                fightSoundGirlTaken = 1;
            }
        }
    } else {
        fightSoundGirlTaken = 0;
        cond = 0;
    }
    if (fightSnd.handle == 0) {
        if (cond != 0 || fightSoundGirlTaken != 0) {
            if (systemStatus[6] == 0) {
                soundDataOpen(&fightSnd.req, 2, 1, 2, 0);
                if (fightSnd.req.iopBuf != 0) {
                    fightSoundState = 1;
                }
            }
        }
    }
    if (fightSnd.handle == 0) {
        return;
    }
    step = 96;
    if (fightSoundPause == 1) {
        step = 1024;
    }
    if (cond == 0 && fightSoundGirlTaken == 0) {
        fightSnd.volume -= step;
        if (fightSnd.volume < 0) {
            fightSnd.volume = 0;
        }
    } else {
        fightSnd.volume += step;
        if (fightSnd.volume > 6144) {
            fightSnd.volume = 6144;
        }
    }
    AdpcmVolumeSet(fightSnd.handle, fightSnd.volume);
    if (fightSnd.volume == 0) {
        fightSoundState = 2;
    }
}
#else
static void fightSoundProcessMain(void)
{
    int req;
    int cond = 0;
#ifdef VERSION_JUN26

    req = 0x110004;
#else
    int step;

    req = 0x110001;
#endif
    fightSnd.handle = soundDataAreaSearch(&req);
    if (fightSnd.handle == 0) {
        fightSnd.volume = 0;
        if (fightSoundPause == 1) {
            return;
        }
    }
    if (systemStatus[6] != 0) {
        return;
    }
    if (systemStatus[5] == 0 && fightSoundPause != 1) {
        if (boyGObj != 0) {
            cond = 0;
#ifdef VERSION_AUG6
            if (_ACTCharStatus_Check(boyGObj, 15) != 0) {
#else
#ifdef VERSION_JUN26
            if (_ACTCharStatus_Check(boyGObj, 13) != 0) {
#else
            if (_ACTCharStatus_Check(boyGObj, 17) != 0) {
#endif
#endif
                cond = 1;
            }
        }
        if (systemStatus[6] == 0) {
            fightSoundGirlTaken = 0;
#ifdef VERSION_JUN26
            if ((girlGObj != 0 && _ACTCharStatus_Check(girlGObj, 7) != 0) ||
                gamesysAnotherStageTsuresari != 0) {
#else
            if ((girlGObj != 0 && _ACTCharStatus_Check(girlGObj, 9) != 0) ||
                gamesysAnotherStageTsuresari != 0) {
#endif
                fightSoundGirlTaken = 1;
            }
        }
    } else {
        fightSoundGirlTaken = 0;
        cond = 0;
    }
    if (fightSnd.handle == 0) {
        if (cond != 0 || fightSoundGirlTaken != 0) {
            if (systemStatus[6] == 0) {
#ifdef VERSION_JUN26
                soundDataOpen(&fightSnd.req, 2, 4, 2, 0);
                fightSoundState = 1;
#else
                soundDataOpen(&fightSnd.req, 2, 1, 2, 0);
                if (fightSnd.req.iopBuf != 0) {
                    fightSoundState = 1;
                }
#endif
            }
        }
    }
    if (fightSnd.handle == 0) {
        return;
    }
#ifdef VERSION_JUN26
    if (cond == 0 && fightSoundGirlTaken == 0) {
        fightSnd.volume -= 96;
#else
    step = 96;
    if (fightSoundPause == 1) {
        step = 1024;
    }
    if (cond == 0 && fightSoundGirlTaken == 0) {
        fightSnd.volume -= step;
#endif
        if (fightSnd.volume < 0) {
            fightSnd.volume = 0;
        }
    } else {
#ifdef VERSION_JUN26
        fightSnd.volume += 96;
#else
        fightSnd.volume += step;
#endif
        if (fightSnd.volume > 6144) {
            fightSnd.volume = 6144;
        }
    }
    AdpcmVolumeSet(fightSnd.handle, fightSnd.volume);
    if (fightSnd.volume == 0) {
        fightSoundState = 2;
    }
}
#endif

void fightSoundProcess(void)
{
    SqEntry *h;

    switch (fightSoundState) {
    case 0:
        fightSoundProcessMain();
        break;
    case 1:
        h = soundDataOpenSync(&fightSnd.req);
        fightSnd.handle = h;
        if (h != (SqEntry *)-1) {
            if (h != 0) {
                AdpcmPlay(h->stream);
            }
            fightSoundState = 0;
        }
        break;
    case 2:
        if (fightSnd.handle != 0) {
            soundDataClose(fightSnd.handle);
        }
        fightSnd.handle = 0;
        fightSoundState = 0;
        break;
    default:
        debug_assert("src/fightSound.c", LN(255, 255, 255, 255, 255, 248, 255, 255));
        __assert("src/fightSound.c", LN(255, 255, 255, 255, 255, 248, 255, 255), "0");
    }
}

void fightSoundProcessRequestPause(void)
{
    fightSoundPause = 1;
}

void fightSoundClose(void)
{
    if (fightSnd.handle != 0) {
        soundDataClose(fightSnd.handle);
        fightSnd.handle = 0;
    }
}

void fightSoundProcessRequestStart(void)
{
    fightSoundPause = 0;
}

int fightSoundProcessRequestStatus(void)
{
    return fightSoundPause;
}

SqEntry *fightSoundPlayChk(void)
{
    return fightSnd.handle;
}
