/* achievementmenu.c - see achievementmenu.h. The frame, the title and the back button are those
 * of the settings, the pictures those of the skills. */
#include "game/menu/achievementmenu.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/achievements.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* Places on the screen */
#define SIDE_MIN    90 /* for the back button */
#define FRAME_W_MAX 860
#define FRAME_TOP   84
#define FRAME_END   26
#define TITLE_Y     46
#define VIEW_PAD_X  16
#define VIEW_PAD_Y  12
#define BAR_SPACE   26 /* right of the rows */

/* Places in a row */
#define ROW_HEIGHT 96
#define ICON_MID   50
#define TEXT_LEFT  104
#define MARK_RIGHT 48 /* from the right end to the middle of the check mark */
#define BAR_W      250
#define BAR_H      13

/* Pictures */
#define LOC_TITLE  0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_CHECK  25   /* of IMGSYS_UI_003 */
#define LOC_DISC   5    /* of IMGSYS_UI_015 */
#define LOC_RING   11
#define LOC_BACK_ON   2 /* of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK      3
#define LOC_SEPARATOR 14 /* of the title buttons */

/* The middle one of the three stars in IMGSYS_UI_014, which hangs upside down there */
#define STAR_X     386
#define STAR_Y     461
#define STAR_W     30
#define STAR_H     28
#define STAR_SCALE 135

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_DIM   0x8d8577
#define COLOR_DIM_2 0x77726a

/* The notice: below the life of the enemy, above the messages */
#define NOTICE_Y     128
#define NOTICE_H     58
#define NOTICE_TIME  50 /* frames */
#define NOTICE_FADE  6  /* of them at each end */
#define NOTICE_SOUND 9  /* something was made */

static ControlObject *s_pScene;
static ControlObject *s_pBack;
static ControlObject *s_pScroll;
static int64_t s_nScreenW;
static int64_t s_nScreenH;

static struct {
    int nTime; /* frames left */
    int nID;
    int nCount;
} s_Notice;

void ACHIEVEMENTMENU_DrawEmblem(int nMidX, int nMidY)
{
    GAMEMENU_DrawPicture(IMGSYS_UI_015, LOC_DISC, nMidX, nMidY, 80, 1, 0);
    GAMEMENU_DrawPicture(IMGSYS_UI_015, LOC_RING, nMidX, nMidY, 80, 1, 0);
    SGL_DrawTexturePartFlip(IMGSYS_GetGroup(IMGSYS_UI_014), nMidX - STAR_W * STAR_SCALE / 200,
                            nMidY - 2 + STAR_H * STAR_SCALE / 200, STAR_X, STAR_Y, STAR_W, STAR_H, 0, 0, 1, 0,
                            STAR_SCALE, -STAR_SCALE, 0);
}

/* A skill's picture, nAlpha: transparency in percent */
static void achievementmenu_DrawIcon(int nID, int nMidX, int nMidY, int nScale, int nAlpha)
{
    const ACHIEVEMENT *pInfo = ACHIEVEMENTS_Get(nID);
    const GRPX_PART *pPart = IMGSYS_GetLoc(pInfo->nImage, pInfo->nLoc);
    const intptr_t nOld = GRPX_Scale;

    if (pPart == NULL || IMGSYS_GetGroup(pInfo->nImage) == NULL) {
        return;
    }
    GRPX_Scale = nScale;
    GRPX_DrawPart(IMGSYS_GetGroup(pInfo->nImage), nMidX - pPart->nWidth * nScale / 200,
                  nMidY - pPart->nHeight * nScale / 200, pPart, GRPX_ALIGN_LEFT, 1, nAlpha);
    GRPX_Scale = nOld;
}

/* 1234567 becomes "1,234,567" */
static void achievementmenu_FormatNumber(char *szText, size_t nSize, uint32_t nValue)
{
    if (nValue >= 1000000) {
        snprintf(szText, nSize, "%u,%03u,%03u", (unsigned)(nValue / 1000000), (unsigned)(nValue / 1000 % 1000),
                 (unsigned)(nValue % 1000));
    } else if (nValue >= 1000) {
        snprintf(szText, nSize, "%u,%03u", (unsigned)(nValue / 1000), (unsigned)(nValue % 1000));
    } else {
        snprintf(szText, nSize, "%u", (unsigned)nValue);
    }
}

/* ---- the list --------------------------------------------------------------------------- */

static void achievementmenu_DrawProgress(int nID, int x, int nMidY)
{
    const uint32_t nGoal = ACHIEVEMENTS_Get(nID)->nGoal;
    const uint32_t nValue = ACHIEVEMENTS_GetProgress(nID);
    char szValue[16], szGoal[16], szText[40];

    GRPX_FillRectRGBAlpha(x, nMidY - BAR_H / 2, BAR_W, BAR_H, 120, 104, 80, 35);
    UIGameMenu_DrawCharacterInfoValueBar(x, nMidY - BAR_H / 2, BAR_W, 2, nValue, nGoal);
    achievementmenu_FormatNumber(szValue, sizeof szValue, nValue);
    achievementmenu_FormatNumber(szGoal, sizeof szGoal, nGoal);
    snprintf(szText, sizeof szText, "%s / %s", szValue, szGoal);
    SELECTMODE_DrawText(szText, x + BAR_W + 14, GAMEMENU_GetTextTop(nMidY, 0), GRPX_ALIGN_LEFT, 0, COLOR_DIM);
}

static void achievementmenu_DrawRow(int nID, int x, int y, int w)
{
    const ACHIEVEMENT *pInfo = ACHIEVEMENTS_Get(nID);
    const int bUnlocked = ACHIEVEMENTS_IsUnlocked(nID);
    const int bProgress = !bUnlocked && pInfo->nGoal > 1;
    const int nMidY = y + ROW_HEIGHT / 2;
    const int nTextY = nMidY - (bProgress ? 28 : 15);

    achievementmenu_DrawIcon(nID, x + ICON_MID, nMidY, 100, bUnlocked ? 0 : 65);
    SELECTMODE_DrawText(pInfo->szTitle, x + TEXT_LEFT, GAMEMENU_GetTextTop(nTextY, 1), GRPX_ALIGN_LEFT, 1,
                        bUnlocked ? COLOR_GOLD : COLOR_DIM);
    SELECTMODE_DrawText(pInfo->szText, x + TEXT_LEFT, GAMEMENU_GetTextTop(nTextY + 29, 0), GRPX_ALIGN_LEFT, 0,
                        bUnlocked ? COLOR_TEXT : COLOR_DIM_2);
    if (bUnlocked) {
        MENU_DrawLoc(IMGSYS_UI_003, LOC_CHECK, x + w - MARK_RIGHT, nMidY, GRPX_ALIGN_CENTER, 1);
    } else if (bProgress) {
        achievementmenu_DrawProgress(nID, x + TEXT_LEFT, nTextY + 54);
    }
}

static void achievementmenu_DrawList(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        const int y = (int)(rect.nY + nPosition) + i * ROW_HEIGHT;

        if (y + ROW_HEIGHT < rect.nY || y > rect.nY + rect.nH) {
            continue;
        }
        if (i > 0) {
            MENU_DrawLoc(GetGroupTitleImgType(), LOC_SEPARATOR, (int)(rect.nX + (rect.nW + BAR_SPACE) / 2), y,
                         GRPX_ALIGN_CENTER, 1);
        }
        achievementmenu_DrawRow(i, (int)rect.nX, y, (int)rect.nW);
    }
}

/* ---- the scene ------------------------------------------------------------------------------ */

static int64_t achievementmenu_Close(ControlObject *pControl)
{
    (void)pControl;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    STATE_ShowModuleMainMenu();
    return CONTROL_HANDLED;
}

static void achievementmenu_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

/* Again when the screen has another size */
static void achievementmenu_Layout(void)
{
    int64_t nFrameW, nViewH;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nFrameW = s_nScreenW - 2 * SIDE_MIN < FRAME_W_MAX ? s_nScreenW - 2 * SIDE_MIN : FRAME_W_MAX;
    nViewH = s_nScreenH - FRAME_TOP - FRAME_END - 2 * VIEW_PAD_Y;
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    ControlObject_SetRect(s_pScroll, (s_nScreenW - nFrameW) / 2 + VIEW_PAD_X, FRAME_TOP + VIEW_PAD_Y,
                          nFrameW - 2 * VIEW_PAD_X - BAR_SPACE, nViewH);
    ControlScroll_SetOption(s_pScroll, ACHIEVEMENT_COUNT * ROW_HEIGHT, nViewH);
    ControlScroll_SetMinVariation(s_pScroll, 12);
    ControlScroll_SetKeyStepVariation(s_pScroll, ROW_HEIGHT);
    ControlScroll_SetBarData(s_pScroll, nFrameW - 2 * VIEW_PAD_X - 14, 8, nViewH - 16);
}

void Scene_Init_POPUP_SC_ACHIEVEMENTS(void)
{
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01);
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        IMGSYS_UnitLoad(ACHIEVEMENTS_Get(i)->nImage);
    }
    s_pScene = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = ControlButton_Create(s_pScene, achievementmenu_Close);
    ControlObject_SetControlEventCallType(s_pBack, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pBack, 0, 11, 74, 81);
    ControlButton_SetDrawType(s_pBack, 5);
    ControlButton_SetDrawProc(s_pBack, achievementmenu_DrawBack);
    s_pScroll = ControlScroll_Create(s_pScene, CONTROLSCROLL_VERTICAL, achievementmenu_DrawList);
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    achievementmenu_Layout();
}

static void achievementmenu_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pScroll);
    const int nMidX = (int)(s_nScreenW / 2);
    const int x = (int)rect.nX - VIEW_PAD_X, y = (int)rect.nY - VIEW_PAD_Y;
    const int w = (int)(s_nScreenW - 2 * x), h = (int)rect.nH + 2 * VIEW_PAD_Y;
    char szCount[24];

    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 50);
    ControlScroll_Draw(s_pScroll);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, TITLE_Y, 100, 1, 0);
    SELECTMODE_DrawText("Achievements", nMidX, GAMEMENU_GetTextTop(TITLE_Y, 1), GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    snprintf(szCount, sizeof szCount, "%d / %d", ACHIEVEMENTS_GetUnlockedCount(), ACHIEVEMENT_COUNT);
    SELECTMODE_DrawText(szCount, x + w - 12, GAMEMENU_GetTextTop(TITLE_Y, 1), GRPX_ALIGN_RIGHT, 1, COLOR_GOLD);
}

void Scene_Process_POPUP_SC_ACHIEVEMENTS(void)
{
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        achievementmenu_Layout();
    }
    ControlScroll_Process(s_pScroll);
    GRPX_Start();
    GAMELOADER_DrawBackGround(0, 0);
    GRPX_Clear(0, 0, 0, 0x55);
    ControlButton_Draw(s_pBack);
    achievementmenu_Draw();
    if (UIPopupMsg_bOn) {
        UIPopupMsg_Draw();
    }
    GRPX_End();
}

void Scene_Terminate_POPUP_SC_ACHIEVEMENTS(void)
{
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    TouchHandle_DeleteControl(s_pScene);
    s_pScene = NULL;
    s_pBack = NULL;
    s_pScroll = NULL;
}

void Scene_Resume_POPUP_SC_ACHIEVEMENTS(void)
{
}

int64_t Scene_Event_POPUP_SC_ACHIEVEMENTS(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pScene, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            achievementmenu_Close(NULL);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
            ControlScroll_Scroll(s_pScroll, 0);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
            ControlScroll_Scroll(s_pScroll, 1);
        }
        KEY_bPressed = 0;
    }
    return 1;
}

/* ---- the notice ------------------------------------------------------------------------------ */

int ACHIEVEMENTMENU_IsNoticeShown(void)
{
    return s_Notice.nTime > 0;
}

void ACHIEVEMENTMENU_DrawNotice(void)
{
    static const uint8_t aTop[3] = {46, 38, 28}, aBottom[3] = {14, 12, 12};
    static const uint8_t aGold[3] = {214, 180, 120}, aGoldEnd[3] = {112, 84, 48};
    const char *szHead = "Achievement unlocked";
    char szText[64];
    int nShown, nTextW, w, x;

    if (s_Notice.nTime == 0) {
        if (!ACHIEVEMENTS_TakeNotice(&s_Notice.nID, &s_Notice.nCount)) {
            return;
        }
        s_Notice.nTime = NOTICE_TIME;
        SOUNDSYSTEM_Play(NOTICE_SOUND);
        IMGSYS_UnitLoad(ACHIEVEMENTS_Get(s_Notice.nID)->nImage);
    }
    s_Notice.nTime--;
    nShown = MATH_Min(NOTICE_FADE, MATH_Min(NOTICE_TIME - s_Notice.nTime, s_Notice.nTime + 1)) * 100 / NOTICE_FADE;
    if (s_Notice.nCount > 1) {
        szHead = "Achievements unlocked";
        snprintf(szText, sizeof szText, "%d new ones, see the start menu", s_Notice.nCount);
    } else {
        snprintf(szText, sizeof szText, "%s", ACHIEVEMENTS_Get(s_Notice.nID)->szTitle);
    }
    nTextW = MATH_Max(GRPX_GetTextWidthWithFont(szHead, (int)strlen(szHead), 0),
                      GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 1));
    w = nTextW + 96;
    x = (int)(SGL_GetScreenWidth() - w) / 2;

    SELECTMODE_FillCard(x - 2, NOTICE_Y - 2, w + 4, NOTICE_H + 4, aGold, aGoldEnd, 80 * nShown / 100);
    SELECTMODE_FillCard(x, NOTICE_Y, w, NOTICE_H, aTop, aBottom, 85 * nShown / 100);
    achievementmenu_DrawIcon(s_Notice.nID, x + 36, NOTICE_Y + NOTICE_H / 2, 64, 100 - nShown);
    GRPX_SetFontAlpha(nShown);
    SELECTMODE_DrawText(szHead, x + 70, GAMEMENU_GetTextTop(NOTICE_Y + 17, 0), GRPX_ALIGN_LEFT, 0, COLOR_GOLD);
    SELECTMODE_DrawText(szText, x + 70, GAMEMENU_GetTextTop(NOTICE_Y + 40, 1), GRPX_ALIGN_LEFT, 1, COLOR_TEXT);
    GRPX_SetFontAlpha(100);
}
