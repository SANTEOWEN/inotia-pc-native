/* The Clet: staged start-up, the frame loop, events, pause and resume. */
#include "game/state/clet.h"

#include <stdlib.h>
#include <string.h>

#include <stddef.h>
#include <string.h>

#include "game/core/appinfo.h"
#include "game/core/filepack.h"
#include "game/core/mem.h"
#include "game/sgl/csfb.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/axis_input.h"
#include "game/sys/checktime.h"
#include "game/sys/color.h"
#include "game/sys/flurry.h"
#include "game/sys/hub.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "platform/cs/jni.h"

#define MINIMAP_MEMORY_SIZE 0x128e00

int64_t g_nGlobalFrame;
int64_t g_nGlobalCoolTimeCount;
EVENT_PARAM g_Pointer;
void (*callback)(void *pParam);
unsigned char NW_bResumeFlag;

static char *s_pCallbackParam;            /* 0x2ea938 */
static unsigned char s_bAgeMessageShown;  /* 0x2ea94c */
static uint8_t *s_pMiniMapMemory;         /* 0x2e8578 */

/* 0x17f0e4 size 120: fpEvent runs in the next frame with a pointer to a copy of
 * the data (NULL without data). A second event before that replaces the first. */
void PushMainThreadEvent(void (*fpEvent)(void *pParam), const MAINTHREADDATA *pData)
{
    callback = fpEvent;
    free(s_pCallbackParam);
    s_pCallbackParam = NULL;
    if (pData != NULL) {
        s_pCallbackParam = malloc((size_t)pData->nSize + 1);
        if (s_pCallbackParam != NULL) {
            memcpy(s_pCallbackParam, pData->pData, (size_t)pData->nSize);
            s_pCallbackParam[pData->nSize] = '\0';
        }
    }
}

/* ---- start-up --------------------------------------------------------------- */

/* 0x17fc0c size 424: one stage per 100 ms */
void StartCletProcess(CS_Timer *pTimer, void *pParam)
{
    static const unsigned char aFilter[] = { 5, 6, 1, 11, 15, 16, 17, 18, 19 };
    char szLanguage[16] = { 0 };
    size_t i;

    switch (g_StartCletCnt++) {
    case 0:
        Flurry_Start();
        CS_UserAgreeSetCallback(UserAgreeCallback);
        CS_ActiveUserSetCallback(ActiveUserCallback);
        CS_hlpGetLanguageCodeEx(0, szLanguage, sizeof szLanguage); /* unused */
        break;
    case 1:
        if (!GRP_Initialize()) {
            CS_knlExit(0);
            return;
        }
        break;
    case 2:
        for (i = 0; i < sizeof aFilter; i++)
            GRP_MakeDefinedFilter(aFilter[i]);
        COLOR_Initialize();
        FONT_Load();
        GRPX_Init();
        break;
    case 3:
        MATH_SetRandom(CS_knlCurrentTime());
        KEYSYSTEM_Create(0);
        break;
    case 4:
        CS_knlUnsetTimer(&g_StartTimer);
        /* a timer callback without its two parameters in the original */
        CS_knlDefTimer(&g_MainTimer, (CS_TimerCB)(void (*)(void))DelegateCall_startClet);
        CS_knlSetTimer(&g_MainTimer, 100, NULL);
        break;
    default:
        break;
    }
    CS_knlSetTimer(pTimer, 100, pParam);
}

/* 0x1700a8 size 60 */
void UIPlay_CreateMiniMapMemory(void)
{
    s_pMiniMapMemory = MEM_Malloc(MINIMAP_MEMORY_SIZE);
    if (s_pMiniMapMemory != NULL)
        memset(s_pMiniMapMemory, 0, MINIMAP_MEMORY_SIZE);
}

/* 0x1700e4 size 44 */
void UIPlay_DestroyMiniMapMemory(void)
{
    if (s_pMiniMapMemory != NULL) {
        MEM_Free(s_pMiniMapMemory);
        s_pMiniMapMemory = NULL;
    }
}

/* 0x1b28b4 size 28 */
void GAME_Destory(void)
{
    GRP_Destroy();
    FILEPACK_Destroy();
    MEM_Destroy();
    IMGSYS_UnloadPreImg();
}

/* 0x180068 size 52 */
void installtimerset(void)
{
    CS_knlUnsetTimer(&g_MainTimer);
    CS_knlSetTimer(&g_MainTimer, 1, NULL);
}

/* 0x18009c size 52 */
void installtimerunset(void)
{
    CS_knlUnsetTimer(&g_MainTimer);
    CS_knlSetTimer(&g_MainTimer, 10, NULL);
}

/* ---- the frame loop ------------------------------------------------------------ */

/* 0x17f38c size 8 */
static void Clet_ExitCallback(intptr_t nParam)
{
    (void)nParam;
    CS_knlExit(0);
}

/* Inlined in MainProcess. Age range 3: the guardian refused; 5: unknown. */
static void Clet_ShowAgeMessage(int nAgeRange)
{
    static const struct {
        const char *szVerify;
        const char *szRefused;
    } aText[LANGUAGE_COUNT] = {
        [LANGUAGE_ENGLISH] = {
            "You must verify your age and share your age range in your device settings.",
            "Your guardian has denied approval. Approval is required to run the app." },
        [LANGUAGE_KOREAN] = {
            "기기 설정에서 연령 정보 확인 및 연령대 공유가 필요합니다.",
            "보호자가 승인을 거절하였습니다. 승인이 완료되어야 앱을 실행할 수 있습니다." },
        [LANGUAGE_CHINESE_SIMPLIFIED] = {
            "需要在设备设置中确认年龄信息并共享年龄段。",
            "监护人已拒绝批准。必须完成批准后才能运行应用。" },
        [LANGUAGE_CHINESE_TRADITIONAL] = {
            "需要在裝置設定中確認年齡資訊並分享年齡層。",
            "監護人已拒絕批准。必須完成批准後才能執行遊戲。" },
        [LANGUAGE_JAPANESE] = {
            "端末の設定で年齢情報の確認と年齢範囲の共有が必要です。",
            "保護者が承認を拒否しました。承認が完了しないとアプリを実行できません。" },
        [LANGUAGE_FRENCH] = {
            "Vous devez vérifier votre âge et partager votre tranche d'âge dans les paramètres "
            "de l'appareil.",
            "Votre tuteur a refusé l'approbation. L'approbation est requise pour lancer "
            "l'application." },
        [LANGUAGE_GERMAN] = {
            "Sie müssen Ihr Alter überprüfen und Ihre Altersgruppe in den Geräteeinstellungen "
            "freigeben.",
            "Ihr Erziehungsberechtigter hat die Genehmigung verweigert. Die Genehmigung ist zum "
            "Starten der App erforderlich." }
    };
    int nLanguage = Extend_GetConfigLanguage();

    UIPopupMsg_CreateOK(nAgeRange == 3 ? aText[nLanguage].szRefused : aText[nLanguage].szVerify,
                        1, 0, Clet_ExitCallback, 0);
}

/* 0x17fff0 size 4: empty in the original too; MainProcess draws the frame */
void paintClet(void)
{
}

/* 0x17f170 size 540: one frame; re-arms its timer so that frames start
 * APPINFO_nTimer ms apart */
void MainProcess(CS_Timer *pTimer, void *pParam)
{
    int64_t nStart, nDelay;
    int nFrameTime;

    SGL_PollPendingRelayout();
    nStart = CS_knlCurrentTime();
    nFrameTime = APPINFO_nTimer;
    CHECKTIME_nCurrentTime = nStart;

    if (Inotia_IsAgeRangeBlocked() && !s_bAgeMessageShown) {
        s_bAgeMessageShown = 1;
        CloseActivity();
        Clet_ShowAgeMessage(Inotia_GetBlockedAgeRange());
    }

    UI_PopupProcess();
    STATE_NextStartProcess();
    if (callback != NULL) {
        callback(&s_pCallbackParam);
        callback = NULL;
    }
    if (UIPopupMsg_bOn)
        UIPopupMsg_Process();
    if (POPUPSTATE_Exist()) {
        POPUPSTATE_Process();
    } else if (STATE_fpProcess != NULL) {
        STATE_fpProcess();
        NOTIFIER_Process(2);
    }
    SOUNDSYSTEM_Process();
    g_nGlobalFrame++;

    nDelay = nStart + nFrameTime - CS_knlCurrentTime();
    if (nDelay < 10)
        nDelay = 10;
    CS_knlSetTimer(pTimer, nDelay, pParam);
}

/* ---- events ---------------------------------------------------------------------- */

static int Clet_IsPointerEvent(int nType)
{
    return nType >= EVENT_POINTER_PRESS && nType <= EVENT_POINTER_26;
}

static int Clet_IsKeyEvent(int nType)
{
    return nType == EVENT_KEY_PRESS || nType == EVENT_KEY_RELEASE;
}

/* A popup window is open. Returns 1 when the event is used up. */
static int Clet_PopupEvent(int nType, intptr_t *pnParam, intptr_t nParam2)
{
    if (Clet_IsKeyEvent(nType)) {
        *pnParam = KEY_SwaptoAndroid(*pnParam);
        KEY_SetCode((int)*pnParam);
        if (nType == EVENT_KEY_PRESS) {
            KEY_ResetReleased();
            KEY_bPressed = 1;
        } else {
            KEY_bPressed = 0;
            KEY_bReleased = 1;
        }
    }
    if (!KEY_bActive)
        return 1;
    if (UIPopupMsg_bOn) {
        UIPopupMsg_Event(nType, *pnParam, nParam2);
        return 1;
    }
    if (POPUPSTATE_Event(nType, *pnParam, nParam2)) {
        KEY_bPressed = 0;
        KEY_ResetReleased();
        KEY_SetCode(KEY_CANCEL);
        return 1;
    }
    if (nType == EVENT_KEY_RELEASE) {
        KEY_bPressed = 0;
        KEY_bReleased = 1;
        return 1;
    }
    if (nType == EVENT_KEY_PRESS) {
        KEY_bPressed = 1;
        KEY_ResetReleased();
        return 1;
    }
    return 0;
}

/* 0x17f55c size 1124 */
void handleCletEventImpl(int nType, intptr_t nParam1, intptr_t nParam2)
{
    /* a key code, or the address of g_Pointer for pointer events */
    intptr_t nParam = (int)nParam1;
    EVENT_PARAM global = { 0 };

    if (nType == EVENT_MOTION) {
        SettingMotionInputValue((unsigned)nParam1, (float)(int16_t)nParam2 / 1000.0f);
        ConvertMotionInputToKeyInput((unsigned)nParam1);
        return;
    }
    if (Clet_IsPointerEvent(nType)) {
        if (STATE_fpTouch != NULL)
            STATE_fpTouch();
        g_Pointer.nX = (int64_t)((nParam >> 16) & 0xffff) * SGL_GetScreenWidth() / 480;
        g_Pointer.nY = (int64_t)(nParam & 0xffff) * SGL_GetScreenHeight() / 320;
        nParam = (intptr_t)&g_Pointer;
    }
    global.nX = nParam;
    GLOBAL_SetPointer(&nType, &global);

    if (!KEY_bActive)
        return;
    if (TEXTINPUTSYSTEM_bOn && TEXTINPUTSYSTEM_OnEvent(nType, nParam))
        return;
    if (!KEY_bActive) /* the text input may have switched the keys off */
        return;

    if (UIPopupMsg_bOn) {
        /* As in the original this is not limited to key events; pointer
         * addresses match no key code. */
        nParam = KEY_SwaptoAndroid(nParam);
        KEY_SetCode((int)nParam);
        if (nType == EVENT_KEY_PRESS)
            KEY_ResetReleased();
        else
            KEY_bReleased = 1;
        UIPopupMsg_Event(nType, nParam, (int)nParam2);
        KEY_ResetReleased();
        return;
    }
    if (POPUPSTATE_Exist() && Clet_PopupEvent(nType, &nParam, (int)nParam2))
        return;
    if (Clet_IsKeyEvent(nType) && !KEY_FilterHeldDirection(&nType, &nParam))
        return;

    switch (nType) {
    case EVENT_KEY_PRESS:
        if (!KEY_bActive)
            break;
        KEY_usingInputCategory = 0;
        nParam = KEY_SwaptoAndroid(nParam);
        KEY_ResetReleased();
        KEY_SetCode((int)nParam);
        KEY_bPressed = 1;
        if (STATE_fpPressKey != NULL)
            STATE_fpPressKey(KEY_nCode);
        break;
    case EVENT_KEY_RELEASE:
        if (!KEY_bActive)
            break;
        KEY_bPressed = 0;
        KEY_bReleased = 1;
        /* PORT: the original passes the Android code, so that Enter does nothing
         * in the main menu (a gamepad's A button does, both codes are in KEYSET) */
        if (STATE_fpReleaseKey != NULL)
            STATE_fpReleaseKey((int)KEY_SwaptoAndroid(nParam));
        break;
    case EVENT_POINTER_PRESS:
    case EVENT_POINTER_RELEASE:
    case EVENT_POINTER_MOVE:
    case EVENT_POINTER_26:
        if (!KEY_bActive)
            break;
        if (UIPopupMsg_bOn)
            UIPopupMsg_Event(nType, nParam, (int)nParam2);
        else if (!TouchHandle_Event(InputLayer_GetRoot(), nType, (const void *)nParam, NULL) &&
                 nType == EVENT_POINTER_MOVE)
            ControlObject_EventProc(InputLayer_GetRoot(), nType, (const void *)nParam, NULL);
        break;
    case EVENT_PAUSE:
        ProcessPause(&g_nPauseResumeFlag);
        break;
    case EVENT_RESUME:
        ProcessResume(&g_nPauseResumeFlag);
        break;
    default:
        break;
    }
}

/* Window position -> position in the wrapper's original screen, as the
 * viewport is placed and turned (inlined six times in the original). */
static void Clet_DeviceToOriginal(int xDevice, int yDevice, int *pnX, int *pnY)
{
    int px = xDevice - (int)__DEVICE_X;
    int py = yDevice - (int)__DEVICE_Y;
    int x = px;
    int y = py;

    switch (__viewType) {
    case 1:
        x = py;
        y = (int)__VIEWPORT_HEIGHT - px;
        break;
    case 2:
        x = (int)__VIEWPORT_WIDTH - px;
        y = (int)__VIEWPORT_HEIGHT - py;
        break;
    case 3:
        x = (int)__VIEWPORT_WIDTH - py;
        y = px;
        break;
    default:
        break;
    }
    *pnX = __VIEWPORT_WIDTH != 0 ? (int)(__ORIGIN_WIDTH * x / __VIEWPORT_WIDTH) : 0;
    *pnY = __VIEWPORT_HEIGHT != 0 ? (int)(__ORIGIN_HEIGHT * y / __VIEWPORT_HEIGHT) : 0;
}

/* 0x2384e8 size 1592: nothing calls it */
void handleCletEventOriginal2Device(int nType, unsigned nParam1, int nParam2)
{
    enum { TOUCH_DOWN = INT32_MIN + 1, TOUCH_MOVE = INT32_MIN + 2, TOUCH_UP = INT32_MIN + 3 };
    static int s_nLastX, s_nLastY; /* 0x330c80, 0x330c84 */
    int x, y;

    switch (nType) {
    case TOUCH_DOWN:
        Clet_DeviceToOriginal((int)nParam1, nParam2, &x, &y);
        handleCletEvent(nType, x, y);
        s_nLastX = x;
        s_nLastY = y;
        break;
    case TOUCH_MOVE: /* sends the distance moved */
        Clet_DeviceToOriginal((int)nParam1, nParam2, &x, &y);
        handleCletEvent(nType, x - s_nLastX, y - s_nLastY);
        s_nLastX = x;
        s_nLastY = y;
        break;
    case TOUCH_UP:
        Clet_DeviceToOriginal((int)nParam1, nParam2, &x, &y);
        s_nLastX = 0;
        s_nLastY = 0;
        handleCletEvent(nType, x, y);
        break;
    case EVENT_POINTER_PRESS:
    case EVENT_POINTER_MOVE:
        Clet_DeviceToOriginal((int)(nParam1 >> 16), (int)(nParam1 & 0xffff), &x, &y);
        handleCletEvent(nType, (int)((unsigned)x << 16 | ((unsigned)y & 0xffff)), 0);
        s_nLastX = x;
        s_nLastY = y;
        break;
    case EVENT_POINTER_RELEASE:
        Clet_DeviceToOriginal((int)(nParam1 >> 16), (int)(nParam1 & 0xffff), &x, &y);
        s_nLastX = 0;
        s_nLastY = 0;
        handleCletEvent(nType, (int)((unsigned)x << 16 | ((unsigned)y & 0xffff)), 0);
        break;
    default:
        break;
    }
}

/* ---- pause and resume ---------------------------------------------------------------- */

/* 0x17f9c0 size 220 */
void ProcessPause(int *pnPauseResumeFlag)
{
    if (*pnPauseResumeFlag != 0)
        return;
    if (STATE_nState == STATE_GAME && GAMESTATE_nState == 0 && !POPUPSTATE_Exist()) {
        UIPlayPorting_bDrawFlag = 0;
        UIGameMenu_SetGamePlayShortcutIndex(PLAYER_nShortcutIndex);
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 8); /* the game menu */
    }
    KEY_ResetActive();
    SOUNDSYSTEM_Stop();
    SOUNDSYSTEM_Pause();
    CS_knlUnsetTimer(&g_MainTimer);
    if (TEXTINPUTSYSTEM_pActiveTextInput != NULL)
        TEXTINPUTSYSTEM_FocusOff();
    NW_bResumeFlag = Network_GetState() != 0;
    if (NW_bResumeFlag)
        Network_PingObserver_End();
    (*pnPauseResumeFlag)++;
}

/* 0x17fa9c size 180 */
void ProcessResume(int *pnPauseResumeFlag)
{
    if (*pnPauseResumeFlag != 1)
        return;
    if (STATE_bNeedBGM()) {
        if (STATE_nState == STATE_TITLE || STATE_nState == STATE_MAINMENU) {
            if (!POPUPSTATE_Exist())
                SOUNDPLAY_MainMenu();
        } else if (SOUNDSYSTEM_bBGM) {
            SOUNDSYSTEMPorting_SetBGM(10);
        }
    }
    if (NW_bResumeFlag) {
        Network_PingObserver_Start();
        NW_bResumeFlag = 0;
    }
    KEY_SetActive();
    CS_knlSetTimer(&g_MainTimer, 10, NULL);
    (*pnPauseResumeFlag)--;
}
