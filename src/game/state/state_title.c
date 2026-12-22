/* STATE_TITLE: the title animation of the phone version. No state enters it
 * in this release; STATE_MAINMENU is the title screen. */
#include "game/state/state.h"

#include <stddef.h>

#include "game/core/snasys.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/clet.h"
#include "game/state/state_extern.h"
#include "game/sys/soundsystem.h"
#include "platform/cs/cs.h"

#define TITLE_PACK 8             /* SNASYS pack */
#define TITLE_MANI 0x365
#define TITLE_ANI_TOUCH 0x353    /* "touch the screen" (names invented) */
#define TITLE_ANI_KEY 0x354
#define TITLE_SCENE_TICK 80      /* ms */

static ControlObject *s_pTitleGroup;  /* 0x3061a8 */
static ControlObject *s_pTitleButton; /* 0x3061b0 */
static int64_t s_nScene;              /* 0x3061b8 */
static int64_t s_nSceneCount;         /* 0x3061c0 */
static int64_t s_nStartTime;          /* 0x3061c8 */
static int64_t s_nPromptAnimation;    /* 0x3061d0 */
static int64_t s_nPromptY;            /* 0x3061d8 */
static int64_t s_nPromptFrame;        /* 0x3061e0: -1 until the last scene */
static int64_t s_nPromptFrameCount;   /* 0x3061e8 */

/* 0x20c4e8 size 28 */
static int64_t Title_ButtonExe(ControlObject *pButton)
{
    (void)pButton;
    STATE_Set(STATE_MAINMENU);
    return 1;
}

/* 0x20c358 size 400 */
void STATE_EnterTitle(void)
{
    int nFrame = 0x2c9;
    int x = GRP_nDisplayW > 400 ? (GRP_nDisplayW - 400) >> 1 : 0;
    int bTouch;

    InputLayer_Create();
    s_pTitleGroup = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, 960, 640);
    s_pTitleButton = ControlButton_Create(s_pTitleGroup, Title_ButtonExe);
    ControlObject_SetControlEventCallType(s_pTitleButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pTitleButton, 0, 0, 960, 640);

    s_nSceneCount = SNASYS_GetMani(TITLE_PACK, TITLE_MANI)->nScenes;
    s_nScene = 0;
    s_nStartTime = CS_knlCurrentTime();
    bTouch = TouchInfo_IsSupport();
    s_nPromptAnimation = bTouch ? TITLE_ANI_TOUCH : TITLE_ANI_KEY;
    s_nPromptY = GRP_nDisplayH - (bTouch ? 32 : 45);
    s_nPromptFrameCount = SNASYS_GetAnimation(TITLE_PACK, (int)s_nPromptAnimation)->nFrames;
    s_nPromptFrame = -1;
    if (!SOUNDSYSTEM_bBGM)
        SOUNDSYSTEM_SetBGM(0x55, 0);

    TITLE_nFrame = 0;
    if (GRP_nDisplayW <= 240)
        nFrame = 0x2c8;
    else if (GRP_nDisplayW <= 320)
        nFrame = 0x2ca;
    SNASYS_DrawFrame(TITLE_PACK, nFrame, x, 0, 0, 100);
    GRP_SaveLCD();
}

/* 0x20c504 size 28 */
void STATE_ExitTitle(void)
{
    TouchHandle_DeleteControl(s_pTitleGroup);
    InputLayer_Destroy();
}

/* 0x20cf98 size 216 */
void STATE_DrawTitle(void)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pTitleGroup);

    TITLE_nFrame++;
    GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_01), 0, 0,
                  IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, 0), GRPX_ALIGN_LEFT, 1, 0);
    DrawClouds_Title();
    DrawTitle_Title();
    if (s_nPromptFrame >= 0)
        SNASYS_DrawAnimationAsPaletteID(TITLE_PACK, (int)s_nPromptAnimation, (int)s_nPromptFrame,
                                        (int)(rect.nW / 2), (int)s_nPromptY, 0, -1);
}

/* 0x20c520 size 716 */
void STATE_ProcessTitle(void)
{
    /* 0xb4188: length of each scene in ticks */
    static const uint8_t aSceneTicks[30] = {
        2, 2, 2, 2, 2, 3, 1, 1, 3, 2, 2, 2, 2, 2, 5,
        1, 1, 1, 1, 3, 1, 1, 1, 2, 2, 2, 2, 2, 10, 10
    };
    int64_t nElapsed, nEnd = 0;
    int i;

    GRPX_Start();
    STATE_DrawTitle();
    GRP_RestoreLCD();
    GRPX_End();

    if (s_nScene < s_nSceneCount - 1) {
        nElapsed = CS_knlCurrentTime() - s_nStartTime;
        for (i = 0; i <= s_nScene && i < 30; i++)
            nEnd += aSceneTicks[i] * TITLE_SCENE_TICK;
        if (nElapsed >= nEnd)
            s_nScene++;
    } else if (s_nScene == s_nSceneCount - 1) {
        if ((g_nGlobalFrame & 1) == 0)
            s_nPromptFrame++;
        if (s_nPromptFrame >= s_nPromptFrameCount)
            s_nPromptFrame = 0;
    }
}

/* 0x20c7ec size 60: any key works like the button */
void STATE_PressKeyTitle(int nKey)
{
    (void)nKey;
    ControlObject_GetControlProc(s_pTitleButton)(s_pTitleButton, CONTROL_EVENT_PRESS, NULL, NULL);
}
