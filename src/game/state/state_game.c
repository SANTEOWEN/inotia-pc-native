/* STATE_GAME and its inner state machine GAMESTATE_*: playing, events and the
 * change of map, which also loads a saved game. */
#include "game/state/state.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/char/autoassist.h"
#include "game/char/element.h"
#include "game/char/teleport.h"
#include "game/event/trial.h"
#include "game/event/trialtrap.h"
#include "game/core/autosave.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/event/event.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/hud/hud.h"
#include "game/hud/fightinfo.h"
#include "game/item/armortrait.h"
#include "game/menu/achievementmenu.h"
#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/state/devoptions.h"
#include "game/state/gameplay.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/app.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/securevar.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

#define SYMBOLBASE_HERO_NAME 0x82 /* name invented */
#define KEYSET_SAVE          0x20 /* KEYSET_MENU elsewhere; saves here */
#define KEYSET_CALLMENU      0xe  /* name invented */

uint8_t GAMESTATE_bNewGame;               /* 0x305fe8 */
static void (*GAMESTATE_fpPressKey)(int); /* 0x305ff0 */
static void (*GAMESTATE_fpProcess)(void); /* 0x305ff8 */
static void (*GAMESTATE_fpDraw)(void);    /* 0x306000 */
static void (*GAMESTATE_fpEnter)(void);   /* 0x306008 */
static void (*GAMESTATE_fpExit)(void);    /* 0x306010 */
static void (*GAMESTATE_fpResume)(void);  /* 0x306018 */
uint8_t GAMESTATE_wasEventSkipped;        /* 0x306024 */

static ControlObject *s_pEventSkip;       /* 0x2deb40 */
static ControlObject *s_pEventGroup;      /* 0x2deb48 */
static ControlObject *s_pEventOK;         /* 0x2deb50 */

static struct {                           /* 0x2deb5c */
    int16_t nMapID, nX, nY, nDirection;
} MAPCHANGE_Info;
uint8_t MAPCHANGE_bKeyLock;
static int MAPCHANGE_nFrame;
static int MAPCHANGE_nAlpha;

/* ---- the event state --------------------------------------------------------------- */

/* 0x13be1c size 36 */
static int64_t Event_ButtonSkipExe(ControlObject *pControl)
{
    (void)pControl;
    EVTSYSTEM_PressKey(KEYSET_nData[KEYSET_BACK][0]);
    return CONTROL_HANDLED;
}

/* 0x13be40 size 36 */
static int64_t Event_ButtonOKExe(ControlObject *pControl)
{
    (void)pControl;
    EVTSYSTEM_PressKey(KEYSET_nData[KEYSET_OK][0]);
    return CONTROL_HANDLED;
}

/* 0x13bcec size 12 */
ControlObject *EVENT_GetSkipControl(void)
{
    return s_pEventSkip;
}

/* 0x13bcf8 size 292. PORT: without the store's achievements. */
static void GAMESTATE_EnterEvent(void)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();

    s_pEventGroup = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pEventSkip = ControlButton_Create(s_pEventGroup, Event_ButtonSkipExe);
    ControlObject_SetControlEventCallType(s_pEventSkip, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pEventSkip, nWidth - 0x91, 0x1e, 0x87, 0x32);
    s_pEventOK = ControlButton_Create(s_pEventGroup, Event_ButtonOKExe);
    ControlObject_SetControlEventCallType(s_pEventOK, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pEventOK, 0, 0, nWidth, nHeight);
    ACTTRANSSYSTEM_RemoveAll();
    TELEPORT_Stop(); /* PORT */
    SOUNDSYSTEM_Stop();
}

/* 0x13be64 size 76 */
static void GAMESTATE_ExitEvent(void)
{
    TouchHandle_DeleteControl(s_pEventGroup);
    if (STATE_bNeedBGM() && SOUNDSYSTEM_bBGM)
        SOUNDSYSTEM_SetBGM(SOUNDSYSTEM_nBGMID, 10);
    UIPortrait_UnloadEvent();
}

/* 0x13beb0 size 40 */
static void GAMESTATE_ProcessEvent(void)
{
    EFFECTSYSTEM_Process();
    EVTSYSTEM_Process();
    CHARSYSTEM_Process();
    ACTTRANSSYSTEM_Process();
    INSTANTMSGSYSTEM_Process();
    GOBJSYSTEM_Process();
    WEATHERSYSTEM_Process();
}

/* 0x13bed8 size 212 */
static void GAMESTATE_DrawEvent(void)
{
    /* PORT: a new game starts here before the first map is loaded. The original leaves
     * what the screen of the classes drew; that would show once more, enlarged. */
    if (MAP_nID == -1) {
        GRP_nColor = 0;
        GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    } else {
        if (MAP_nBaseEffect == 1)
            GRP_AddColorTone(2, 0);
        MAP_FitDisplay(); /* PORT */
        MAP_DrawBase();
        EFFECTSYSTEM_DrawGround();
        MAP_DrawLayer();
        ACTTRANSSYSTEM_Draw();
        EFFECTSYSTEM_DrawTop();
        MAP_DrawTopLayer();
        WEATHERSYSTEM_Draw();
        if (MAP_nBaseEffect == 1)
            GRP_RemoveColorTone();
    }
    if (((const uint8_t *)EVTINFOBASE_GET(EVTSYSTEM_nID))[7] >> 1 & 1)
        UIPlay_Draw();
    GRPX_Start();
    INSTANTMSGSYSTEM_Draw();
    EVTSYSTEMPorting_Draw();
    if (SURFACE_nType != 0)
        SURFACEPorting_Process();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x13bfac size 224 */
static void GAMESTATE_ResumeEvent(void)
{
    MAP_nPaintType = 0;
    GAMESTATE_DrawEvent();
}

/* 0x13c08c size 4 */
static void GAMESTATE_PressKeyEvent(int nCode)
{
    EVTSYSTEM_PressKey(nCode);
}

/* ---- the change of map ------------------------------------------------------------------ */

/* 0x13c090 size 28 */
void MAPCHANGE_Set(int nMapID, int nX, int nY, int nDirection)
{
    MAPCHANGE_Info.nMapID = (int16_t)nMapID;
    MAPCHANGE_Info.nX = (int16_t)nX;
    MAPCHANGE_Info.nY = (int16_t)nY;
    MAPCHANGE_Info.nDirection = (int16_t)nDirection;
}

/* 0x13c0ac size 128. PORT: the original does not lock the keys in a network game. */
static void GAMESTATE_EnterMapChange(void)
{
    MAPCHANGE_bKeyLock = GAMESTATE_nState == GAMESTATE_PLAY;
    if (MAPCHANGE_bKeyLock)
        KEY_ResetActive();
    MAPCHANGE_nFrame = 0;
    MAPCHANGE_nAlpha = 0;
    TouchHandel_Reset();
    KEY_bPressed = 0;
    KEY_ResetReleased();
    KEY_SetCode(-11);
}

/* 0x13c3d0 size 236 */
static void GAMESTATE_ProcessPlay(void)
{
    if (tutorialpotion)
        return;
#ifdef INOTIA_DEV_OPTIONS
    if (GAMESTATE_nState == GAMESTATE_PLAY)
        DEVOPTIONS_Process();
#endif
    MAP_ProcessSkillEffect();
    EFFECTSYSTEM_Process();
    if (MAP_bFocusMove)
        MAP_MoveFocus();
    if (GENSYSTEM_nCheckTime < g_nGlobalCoolTimeCount) {
        GENSYSTEM_Process();
        GENSYSTEM_nCheckTime = g_nGlobalCoolTimeCount + 0x96;
    }
    GOBJSYSTEM_Process();
    CHARSYSTEM_Process();
    if (MAPITEMSYSTEM_bCheck && PLAYER_pActivePlayer != NULL) { /* PORT: second check */
        MAPITEMSYSTEM_MakeMsg(PLAYER_pActivePlayer->nX, PLAYER_pActivePlayer->nY);
        MAPITEMSYSTEM_bCheck = 0;
    }
    MAPITEMSYSTEM_ProcessMsg();
    MAPITEMSYSTEM_ProcessPickupMsg();
    FIGHTINFO_Process(); /* PORT */
    MAPITEMSYSTEM_ProcessDrop();
    ACTTRANSSYSTEM_Process();
    INSTANTMSGSYSTEM_Process();
    if (MAP_nShakeType != 0)
        MAP_ProcessShake();
    WEATHERSYSTEM_Process();
    AUTOSAVE_Process(); /* PORT */
    FAIRY_Process();      /* PORT */
    AUTOASSIST_Process(); /* PORT */
    TELEPORT_Process();   /* PORT */
    ELEMENT_Process(); /* PORT */
    ARMORTRAIT_Process(); /* PORT */
    TRIAL_Process();      /* PORT */
    NOTIFIER_Process(1);
    g_nGlobalCoolTimeCount++;
}

/* 0x13c12c size 372: fades out, loads in frame 4, fades in */
static void GAMESTATE_ProcessMapChange(void)
{
    if (TELEPORT_IsCasting()) { /* PORT */
        TELEPORT_ProcessCast();
        return;
    }
    if (MAPCHANGE_nFrame < 4) {
        MAPCHANGE_nAlpha += 25;
    } else if (MAPCHANGE_nFrame < 8) {
        MAPCHANGE_nAlpha = 100;
        if (MAPCHANGE_nFrame == 4) {
            int nMapID = MAPCHANGE_Info.nMapID;

            if (nMapID < 0) {
                if (!SAVE_Load()) {
                    GAMESTATE_ExitByLoadFail();
                    return;
                }
                nMapID = MAP_nID;
                AUTOSAVE_Cancel(); /* PORT */
            } else {
                MAPSYSTEM_ChangeMap(nMapID, MAPCHANGE_Info.nX, MAPCHANGE_Info.nY,
                                    MAPCHANGE_Info.nDirection);
                TELEPORT_OnMapChanged(); /* PORT */
            }
            INSTANTMSGSYSTEM_Add(3, MEMORYTEXT_GetText(MAPINFOBASE_GET(nMapID)->nNameText), 0, 0, 5, 0x15,
                                 0, 0);
        } else {
            GAMESTATE_ProcessPlay();
        }
    } else if (MAPCHANGE_nFrame != 11) {
        MAPCHANGE_nAlpha -= 25;
    } else {
        GAMESTATE_SetState(GAMESTATE_PLAY);
    }
    MAPCHANGE_nAlpha = MAPCHANGE_nAlpha < 0 ? 0 : MAPCHANGE_nAlpha > 100 ? 100 : MAPCHANGE_nAlpha;
    MAPCHANGE_nFrame++;
}

/* 0x13c2a0 size 4: empty */
static void GAMESTATE_PressKeyMapChange(int nCode)
{
    (void)nCode;
}

/* 0x13c2a4 size 116 */
static void GAMESTATE_DrawMapChange(void)
{
    if (MAP_nID != -1)
        GAMESTATE_DrawPlay();
    GRP_AddAlpha(MAPCHANGE_nAlpha);
    GRP_nColor = 0; /* COLOR_nValue[1], black */
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
}

/* 0x13c318 size 48 */
static void GAMESTATE_ExitMapChange(void)
{
    if (MAPCHANGE_bKeyLock) {
        KEY_SetActive();
        MAPCHANGE_bKeyLock = 0;
    }
}

/* ---- playing -------------------------------------------------------------------------------- */

/* 0x13c348 size 132 */
static void GAMESTATE_EnterPlay(void)
{
    if (PLAYER_pMainPlayer == NULL)
        return;
    if ((int8_t)MAP_nBGM >= 0)
        SOUNDSYSTEM_SetBGM(MAP_nBGM, 20);
    GAMEPLAY_nFillTrans = 100;
    UIPlay_Init();
    UIPlayPorting_bDrawFlag = 1;
    SV_TSkillPointSet(CHAR_GetSkillPoint(PLAYER_pMainPlayer));
    SV_TStatPointSet(CHAR_GetStatusPoint(PLAYER_pMainPlayer));
}

/* 0x13c3cc size 4: empty */
static void GAMESTATE_ExitPlay(void)
{
}

/* 0x13c4bc size 260 */
void GAMESTATE_DrawPlay(void)
{
    if (MAP_nBaseEffect == 1)
        GRP_AddColorTone(2, 0);
    MAP_FitDisplay(); /* PORT */
    MAP_DrawBase();
    MAP_ApplySkillEffect();
    EFFECTSYSTEM_DrawGround();
    TRIALTRAP_Draw(0); /* PORT */
    TELEPORT_Draw(0); /* PORT */
    MAP_DrawLayer();
    ACTTRANSSYSTEM_Draw();
    MAP_DrawTopLayer();
    if (!TELEPORT_IsHidden(PLAYER_pActivePlayer)) /* PORT */
        FAIRY_Draw();
    TELEPORT_Draw(1); /* PORT */
    TRIALTRAP_Draw(1); /* PORT */
    ELEMENTFX_Draw(); /* PORT */
    EFFECTSYSTEM_DrawTop();
    WEATHERSYSTEM_Draw();
    if (GAMEPLAY_nFillTrans != 100) {
        GRP_nColor = (uint64_t)GAMEPLAY_nFillColor;
        GRP_AddAlpha(100 - GAMEPLAY_nFillTrans);
        GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
        GRP_RemoveFilter();
    }
    if (MAP_nBaseEffect == 1)
        GRP_RemoveColorTone();
    if (!UIPlayPorting_bDrawFlag)
        return;
    UIPlay_Draw();
    GRPX_Start();
    UIPlayPorting_Draw();
    if (GAMESTATE_nState == GAMESTATE_PLAY) /* PORT: not in the dark between two maps */
        ACHIEVEMENTMENU_DrawNotice();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x13c5c0 size 16 */
static void GAMESTATE_ResumePlay(void)
{
    MAP_nPaintType = 0;
    GAMESTATE_DrawPlay();
}

/* ---- GAMESTATE -------------------------------------------------------------------------------- */

/* Leaves the state (inlined in the original, name invented) */
static void GAMESTATE_Leave(void)
{
    if (GAMESTATE_fpExit != NULL)
        GAMESTATE_fpExit();
    GAMESTATE_fpEnter = NULL;
    GAMESTATE_fpProcess = NULL;
    GAMESTATE_fpPressKey = NULL;
    GAMESTATE_fpDraw = NULL;
    GAMESTATE_fpExit = NULL;
    GAMESTATE_fpResume = NULL;
}

/* 0x20a4fc size 148 */
void GAMESTATE_ExitByLoadFail(void)
{
    GAMESTATE_Leave();
    GAME_Exit();
    STATE_Set(STATE_MAINMENU);
    GAMESTATE_nState = GAMESTATE_EXIT;
}

/* 0x20a590 size 596 */
void GAMESTATE_SetState(int nState)
{
    if (nState == GAMESTATE_PLAY && PLAYER_pMainPlayer == NULL) {
        GAMESTATE_ExitByLoadFail();
        return;
    }
    if (nState == GAMESTATE_CHOICE) { /* keeps the procs of the state below */
        GAMESTATE_nState = nState;
        UIPlayPorting_bDrawFlag = 0;
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_CHOICE);
        return;
    }
    GAMESTATE_Leave();
    switch (nState) {
    case GAMESTATE_PLAY:
        GAMESTATE_fpEnter = GAMESTATE_EnterPlay;
        GAMESTATE_fpExit = GAMESTATE_ExitPlay;
        GAMESTATE_fpPressKey = GAMESTATE_PressKeyPlay;
        GAMESTATE_fpDraw = GAMESTATE_DrawPlay;
        GAMESTATE_fpProcess = GAMESTATE_ProcessPlay;
        GAMESTATE_fpResume = GAMESTATE_ResumePlay;
        break;
    case GAMESTATE_EVENT:
        GAMESTATE_fpEnter = GAMESTATE_EnterEvent;
        GAMESTATE_fpExit = GAMESTATE_ExitEvent;
        GAMESTATE_fpPressKey = GAMESTATE_PressKeyEvent;
        GAMESTATE_fpDraw = GAMESTATE_DrawEvent;
        GAMESTATE_fpProcess = GAMESTATE_ProcessEvent;
        GAMESTATE_fpResume = GAMESTATE_ResumeEvent;
        break;
    case GAMESTATE_MAPCHANGE:
        GAMESTATE_fpEnter = GAMESTATE_EnterMapChange;
        GAMESTATE_fpExit = GAMESTATE_ExitMapChange;
        GAMESTATE_fpPressKey = GAMESTATE_PressKeyMapChange;
        GAMESTATE_fpDraw = GAMESTATE_DrawMapChange;
        GAMESTATE_fpProcess = GAMESTATE_ProcessMapChange;
        break;
    case GAMESTATE_EXIT:
        GAME_Exit();
        STATE_Set(STATE_MAINMENU);
        break;
    default:
        break;
    }
    if (GAMESTATE_fpEnter != NULL)
        GAMESTATE_fpEnter();
    GAMESTATE_nState = nState;
}

/* One of the four directions (inlined, name invented) */
static int GAMESTATE_IsDirectionKey(int64_t nCode)
{
    return KEYSET_HasCodeImpl(nCode, KEYSET_LEFT) || KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT) ||
           KEYSET_HasCodeImpl(nCode, KEYSET_DOWN) || KEYSET_HasCodeImpl(nCode, KEYSET_UP);
}

/* A direction key was let go: the walk ends on a multiple of 8 (inlined, name
 * invented) */
static void GAMESTATE_StopWalk(void)
{
    CHAR *pChar = PLAYER_pActivePlayer;

    if (GAMESTATE_fpPressKey != NULL)
        GAMESTATE_fpPressKey(KEY_nCode);
    KEY_bPressed = 0;
    if (pChar == NULL || !CHAR_IsCurrentActionWalk(pChar)) /* PORT: first check */
        return;
    pChar->bActionPending = 0;
    if ((pChar->nX & 7) == 0 && (pChar->nY & 7) == 0)
        CHAR_SetActionID(pChar, 0, NULL);
    else
        pChar->bWaitCoord = 1;
}

/* A key let go while playing (inlined, name invented) */
static void GAMESTATE_ReleaseKeyPlay(void)
{
    if (UIGameMenu_OpenFromPlay(UIGameMenu_GetShortcutMenuIndex(KEY_nCode)) != 0)
        return;
    if (KEY_nCode == UIPLAY_KEY_WORLDMAP && APP_IsGooglePlayGamesPC()) { /* PORT */
        UIPlay_CallWorldMap(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_CALLMENU)) {
        UIPlay_CallMenu(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
        UIPlayPorting_bDrawFlag = 0;
        UIGameMenu_SetGamePlayShortcutIndex(PLAYER_nShortcutIndex);
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_SYSTEMMENU);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_SAVE)) {
        if (AUTOSAVE_IsOn()) /* PORT */
            return;
        SOUNDSYSTEM_Play(0);
        if (tutorialstate == 1)
            tutorialdraw = 0;
        SAVE_ProcessSave(NULL);
    } else if (GAMESTATE_IsDirectionKey(KEY_nCode)) {
        GAMESTATE_StopWalk();
    }
}

/* 0x20a22c size 720 */
void GAMESTATE_PressKey(void)
{
    if (SURFACE_nType != 0 && SURFACE_CheckPressKey())
        return;
    if (GAMESTATE_nState != GAMESTATE_PLAY) {
        if (KEY_bPressed) {
            if (GAMESTATE_fpPressKey != NULL)
                GAMESTATE_fpPressKey(KEY_nCode);
            KEY_bPressed = 0;
        }
    } else if (KEY_bReleased) {
        /* the release of the key that skipped an event does nothing */
        if (!(GAMESTATE_wasEventSkipped & 1))
            GAMESTATE_ReleaseKeyPlay();
        KEY_ResetReleased();
    } else if (KEY_bPressed) {
        if (GAMESTATE_fpPressKey != NULL)
            GAMESTATE_fpPressKey(KEY_nCode);
        if (!GAMESTATE_IsDirectionKey(KEY_nCode)) /* those repeat */
            KEY_bPressed = 0;
        GAMESTATE_wasEventSkipped = 0;
    }
}

/* ---- STATE_GAME -------------------------------------------------------------------------------- */

/* 0x20a020 size 144 */
void STATE_EnterGame(void)
{
    InputLayer_Create();
    if (GAMESTATE_bNewGame) {
        GAME_ExitSelectCharacter();
        GAME_StartNewGame(GAMEINFO_nActiveSlot, MAINMENU_ui8SelectedClass,
                          MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOLBASE_HERO_NAME)->nText));
    }
    UIPlay_Create(1);
}

/* 0x20a0b0 size 4 */
void STATE_ExitGame(void)
{
    InputLayer_Destroy();
}

/* 0x20a0b4 size 196 */
void STATE_ProcessGame(void)
{
    if (GAMESTATE_fpPressKey != NULL)
        GAMESTATE_PressKey();
    if (GAMESTATE_fpProcess != NULL && !(SURFACE_nType != 0 && SURFACE_CheckProcess()) &&
        !UIPopupMsg_bOn)
        GAMESTATE_fpProcess();
    if (GAMESTATE_fpDraw == NULL)
        return;
    if (GAMESTATE_nState > GAMESTATE_MAPCHANGE || GAMESTATE_nState == GAMESTATE_CHOICE)
        GAMESTATE_DrawPlay();
    GAMESTATE_fpDraw();
}

/* 0x20a178 size 4: empty; STATE_ProcessGame asks for the keys */
void STATE_PressKeyGame(int nKey)
{
    (void)nKey;
}

/* 0x20a17c size 4: empty */
void STATE_ReleaseKeyGame(int nKey)
{
    (void)nKey;
}

/* 0x20a180 size 24 */
void STATE_ResumeGame(void)
{
    if (GAMESTATE_fpResume != NULL)
        GAMESTATE_fpResume();
}
