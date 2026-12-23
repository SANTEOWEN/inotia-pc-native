/* test_hud.c - the display in play and the game menu (src/game/hud,
 * src/game/menu) on the original tables and pictures.
 *
 *   test_hud --data RAW_DIR --save DIR --frames 3 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". Loads what the game loads, starts a
 * new game and then uses the menu by touches: buttons are found by what they
 * do, touched in their middle, and the hero is looked at. The picture shows the
 * skills over the game. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/draw/draw_extern.h"
#include "game/draw/imgsys.h"
#include "game/hud/hud.h"
#include "game/hud/imgfont.h"
#include "game/hud/instantmsg.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/securevar.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uidesc.h"
#include "platform/platform.h"
#include "test_platform.h"

#include <stdio.h>
#include <string.h>

static int s_nFailed;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);     \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)
#define CHECK_EQ(value, expected)                                                        \
    do {                                                                                 \
        int v_ = (int)(value);                                                           \
        int e_ = (int)(expected);                                                        \
        if (v_ != e_) {                                                                  \
            fprintf(stderr, "%s:%d: %s is %d, expected %d\n", __FILE__, __LINE__, #value, v_, e_); \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)

/* ---- using the menu ------------------------------------------------------------------ */

/* one frame of MainProcess */
static void Frame(void)
{
    UI_PopupProcess();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Process();
    if (POPUPSTATE_Exist())
        POPUPSTATE_Process();
    g_nGlobalFrame++;
}

static CONTROL_EXECUTEPROC GetExecute(const ControlObject *pControl)
{
    switch (ControlObject_GetUserType(pControl)) {
    case CONTROL_USERTYPE_BUTTON: return ControlButton_GetExecuteProc(pControl);
    case CONTROL_USERTYPE_SKILL: return ControlSkill_GetExecuteProc(pControl);
    default: return NULL;
    }
}

/* The *pnSkip-th control below pParent that does fpExecute */
static ControlObject *FindControl(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute, int *pnSkip)
{
    for (int i = 0; i < ControlObject_GetCount(pParent); i++) {
        ControlObject *pChild = ControlObject_GetChild(pParent, (unsigned)i);
        ControlObject *pFound;

        if (GetExecute(pChild) == fpExecute && (*pnSkip)-- == 0)
            return pChild;
        pFound = FindControl(pChild, fpExecute, pnSkip);
        if (pFound != NULL)
            return pFound;
    }
    return NULL;
}

static ControlObject *Find(CONTROL_EXECUTEPROC fpExecute, int nIndex)
{
    return FindControl(ControlObject_GetRoot(), fpExecute, &nIndex);
}

static void TouchAt(ControlObject *pControl)
{
    UIRECT     rect = ControlObject_GetAbsoluteRect(pControl);
    TOUCHPOINT point = {rect.nX + rect.nW / 2, rect.nY + rect.nH / 2, 0};

    KEY_usingInputCategory = 1;
    for (int nType = CONTROL_INPUT_PRESS; nType <= CONTROL_INPUT_RELEASE; nType++) {
        if (UIPopupMsg_bOn)
            UIPopupMsg_Event(nType, (intptr_t)&point, 0);
        else
            CHECK(POPUPSTATE_Event(nType, (intptr_t)&point, 0));
    }
    Frame();
}

#define TOUCH(fpExecute, nIndex)                                                         \
    do {                                                                                 \
        ControlObject *pTouched_ = Find(fpExecute, nIndex);                              \
        CHECK(pTouched_ != NULL);                                                        \
        if (pTouched_ != NULL)                                                           \
            TouchAt(pTouched_);                                                          \
    } while (0)

/* Yes or OK in the message box */
static void Confirm(void)
{
    CHECK(UIPopupMsg_bOn);
    for (int i = 0; i < 5; i++) /* some take no input at first */
        Frame();
    if (UIPopupMsg_bOn)
        TouchAt(UIPopupMsg_GetOKButtonControl());
    CHECK(!UIPopupMsg_bOn);
}

/* ---- the game up to a new hero on a map -------------------------------------------------- */

static int StartGame(int nWidth, int nHeight)
{
    /* startClet and StartCletProcess without their timers */
    test_platform_init(nWidth, nHeight);
    SGL_grpInitialize((void *)(intptr_t)OriginalDisplay_Info.nWidth,
                      (void *)(intptr_t)OriginalDisplay_Info.nHeight, NULL);
    MEM_Create();
    CHECK(APPINFO_Initialize());
    GRPX_ReSetClip();
    GMAELOADER_LanguageSetting();
    IMGSYS_LoadTitleImg();
    CHECK(GRP_Initialize());
    COLOR_Initialize();
    FONT_Load();
    GRPX_Init();
    KEYSYSTEM_Create(0);
    POPUPSTATE_Create(5);
    UI_PopupProcessCreate();
    SecureVariableInit();
    UIPlay_CreateMiniMapMemory();
    STATE_EnterInit();
    for (int i = 0; i < 400 && INITSTATE_nState != INITSTATE_DONE; i++) {
        STATE_ProcessInit();
        if (INITSTATE_nState == INITSTATE_ERROR)
            break;
    }
    CHECK_EQ(INITSTATE_nState, INITSTATE_DONE);
    if (s_nFailed != 0)
        return 0;

    MATH_SetRandom(1);
    InputLayer_Create(); /* as the main menu; the opening scene hangs its buttons there */
    GAME_StartNewGame(0, 0, "Tester");
    CHECK(PLAYER_pMainPlayer != NULL);
    if (PLAYER_pMainPlayer == NULL)
        return 0;
    GAMESTATE_bNewGame = 0; /* or the class selection would be put away first */
    STATE_Set(STATE_GAME);
    STATE_NextStartProcess(); /* makes the controls */
    CHECK(UIPlay_GetInstance() != NULL);
    MAP_nID = -1;
    MAP_Load(20, 0);
    CHECK_EQ(MAP_nID, 20);
    PLAYER_pMainPlayer->nX = 408;
    PLAYER_pMainPlayer->nY = 200;
    CHAR_SetSituation(PLAYER_pMainPlayer, CHAR_STATE_NORMAL);
    GAMESTATE_SetState(GAMESTATE_PLAY);
    PLAYER_MakeShortcut(PLAYER_pMainPlayer);
    return 1;
}

/* ---- checks ------------------------------------------------------------------------------ */

/* From the tables of the branches at 0xb3d7c and of CONVERTSKILL_GetIconIndex */
static void CheckTables(void)
{
    static const struct { int nIcon, nImage, nLoc; } aIcon[] = {
        {0, IMGSYS_UI_ICONSKILL75_001, 0},    {15, IMGSYS_UI_ICONSKILL75_001, 19},
        {30, IMGSYS_UI_ICONSKILL75_002, 2},   {60, IMGSYS_UI_ICONSKILL75_003, 4},
        {88, IMGSYS_UI_ICONSKILL75_004, 0},   {203, IMGSYS_UI_ICONSKILL75_004, 5},
        {204, -1, -1},
    };

    for (size_t i = 0; i < sizeof aIcon / sizeof aIcon[0]; i++) {
        CHECK_EQ(CONVERTSKILL_GetIconGroup(aIcon[i].nIcon), aIcon[i].nImage);
        CHECK_EQ(CONVERTSKILL_GetIconIndex(aIcon[i].nIcon), aIcon[i].nLoc);
    }
    CHECK_EQ(IMGFONT_GetIndex('7', 0), 7);
    CHECK_EQ(IMGFONT_GetIndex('B', 1), 36 + 11);
    CHECK_EQ(IMGFONT_GetIndex('z', 0), 35);
    CHECK_EQ(IMGFONT_GetIndex('%', 1), 73);
    CHECK_EQ(IMGFONT_GetIndex('!', 0), -1);
    CHECK_EQ(IMGFONT_nSpriteSize, IMGFONT_SPRITE_COUNT);
    CHECK_EQ(IMGFONT_GetStringLength("", 0), -1);
    CHECK_EQ(IMGFONT_GetStringLength("12", 0),
             IMGFONT_GetStringLength("1", 0) + IMGFONT_GetStringLength("2", 0) + 1);
}

static void CheckMessages(void)
{
    INSTANTMSGSYSTEM_Unload();
    CHECK_EQ(INSTANTMSGSYSTEM_nCount, 0);
    CHECK_EQ(INSTANTMSGSYSTEM_GetOldestSlot(), -1);
    /* a second notice takes the place of the first, tips add up */
    INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, "one", 0, 0, 0, 3, UTIL_TEXT_COPY, NULL);
    INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, "two", 0, 0, 2, 3, UTIL_TEXT_COPY, NULL);
    CHECK_EQ(INSTANTMSGSYSTEM_nCount, 1);
    CHECK(strcmp(INSTANTMSGSYSTEM_pPool[0].szText, "two") == 0);
    for (int i = 0; i < 2 + 3; i++) { /* waits two frames, shows for three */
        INSTANTMSGSYSTEM_Process();
        CHECK_EQ(INSTANTMSGSYSTEM_nCount, 1);
    }
    INSTANTMSGSYSTEM_Process();
    CHECK_EQ(INSTANTMSGSYSTEM_nCount, 0);
    for (int i = 0; i < INSTANTMSGSYSTEM_POOL_SIZE; i++)
        INSTANTMSGSYSTEM_Add(INSTANTMSG_TIP, "tip", 0, 0, 0, 3, UTIL_TEXT_COPY, NULL);
    CHECK_EQ(INSTANTMSGSYSTEM_nCount, INSTANTMSGSYSTEM_POOL_SIZE);
    CHECK_EQ(INSTANTMSGSYSTEM_nTipCount, INSTANTMSGSYSTEM_POOL_SIZE);
    INSTANTMSGSYSTEM_Unload();
    CHECK_EQ(INSTANTMSGSYSTEM_nCount, 0);
}

/* The six tabs one after the other and back */
static void CheckTabs(void)
{
    static const int aScreen[GAMEMENU_COUNT] = {
        POPUP_SC_CHARACTER_INFO, POPUP_SC_EQUIP,     POPUP_SC_SKILL,
        POPUP_SC_MERCENARY_MANAGER, POPUP_SC_QUESTMENU, POPUP_SC_SYSTEMMENU,
    };

    for (int i = 0; i < GAMEMENU_COUNT; i++) {
        TOUCH(UIGameMenu_ButtonMenuExe, i);
        Frame();
        CHECK_EQ(POPUPSTATE_GetCurrentID(), aScreen[i]);
        CHECK_EQ(UIGameMenu_GetCurrentMenu(), i);
    }
}

/* Two points on strength, one taken back and put on intelligence */
static void CheckStats(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    int   aBefore[CHAR_STAT_COUNT];

    CHAR_SetStatusPoint(pHero, 5);
    SV_TStatPointSet(5);
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_CHARACTER);
    Frame();
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        aBefore[i] = CHAR_GetStat(pHero, i);
    TOUCH(CharacterInfo_ButtonOpenAdjustExe, 0);
    TOUCH(CharacterInfo_ButtonStatPlusExe, 0);
    TOUCH(CharacterInfo_ButtonStatPlusExe, 0);
    TOUCH(CharacterInfo_ButtonStatMinusExe, 0);
    TOUCH(CharacterInfo_ButtonStatPlusExe, 3);
    CHECK(StatDivide_IsStatPlus());
    for (int i = 0; i < CHAR_STAT_COUNT; i++) /* nothing counts yet */
        CHECK_EQ(CHAR_GetStat(pHero, i), aBefore[i]);
    CHECK_EQ(CHAR_GetStatusPoint(pHero), 5);
    TOUCH(CharacterInfo_ButtonCloseAdjustExe, 0);
    Confirm();
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        CHECK_EQ(CHAR_GetStat(pHero, i), aBefore[i] + (i == 0 || i == 3));
    CHECK_EQ(CHAR_GetStatusPoint(pHero), 3);
}

/* The box of the equipment tab that shows pItem */
static ControlObject *FindItem(ControlObject *pParent, CONTROL_CONTROLPROC fpProc, const ITEM *pItem)
{
    for (int i = 0; i < ControlObject_GetCount(pParent); i++) {
        ControlObject *pChild = ControlObject_GetChild(pParent, (unsigned)i);
        ControlObject *pFound;

        if (ControlObject_GetUserType(pChild) == CONTROL_USERTYPE_ITEM &&
            ControlObject_GetControlProc(pChild) == fpProc && ControlItem_GetItem(pChild) == pItem)
            return pChild;
        pFound = FindItem(pChild, fpProc, pItem);
        if (pFound != NULL)
            return pFound;
    }
    return NULL;
}

/* The shield off and on again; his defense is VIT and the shield */
static void CheckEquipment(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    ITEM *pShield = CHAR_GetEquipItem(pHero, CHAR_EQUIP_OFFHAND);
    int   nDefense = CHAR_GetAttr(pHero, CHAR_ATTR_DEFENSE);
    int   nVIT = CHAR_GetStat(pHero, 2);
    ControlObject *pBox;

    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_EQUIP);
    Frame();
    CHECK(pShield != NULL);
    CHECK(nDefense > nVIT);
    pBox = FindItem(ControlObject_GetRoot(), UIEquip_EquipControlEventProc, pShield);
    CHECK(pBox != NULL);
    if (pShield == NULL || pBox == NULL)
        return;
    TouchAt(pBox);
    CHECK(UIDesc_IsOn() && UIDesc_GetData() == pShield);
    TOUCH(UIEquip_ButtonUnequipExe, 0);
    CHECK(CHAR_GetEquipItem(pHero, CHAR_EQUIP_OFFHAND) == NULL);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_DEFENSE), nVIT);
    CHECK(FindItem(ControlObject_GetRoot(), UIEquip_EquipControlEventProc, pShield) == NULL);

    pBox = FindItem(ControlObject_GetRoot(), UIEquip_InvenItemControlEventProc, pShield);
    CHECK(pBox != NULL);
    if (pBox == NULL)
        return;
    TouchAt(pBox);
    CHECK(UIDesc_IsOn() && UIDesc_GetData() == pShield);
    TOUCH(UIEquip_ButtonEquipExe, 0);
    CHECK(CHAR_GetEquipItem(pHero, CHAR_EQUIP_OFFHAND) == pShield);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_DEFENSE), nDefense);
    CHECK(FindItem(ControlObject_GetRoot(), UIEquip_InvenItemControlEventProc, pShield) == NULL);
}

/* The first skills of the class from SKILLTRAINBASE, a point spent on one */
static void CheckSkills(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    const SKILLTRAINBASE_Record *pTrain = NULL;
    ControlObject *pSkill;
    const SKILLINFO *pInfo;
    int nLevel, nNeed;

    CHAR_SetSkillPoint(pHero, 9);
    SV_TSkillPointSet(9);
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_SKILL);
    Frame();
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) { /* a slot he may learn at once */
        const SKILLTRAINBASE_Record *p = SKILLTRAINBASE_GET(i);

        if (p->nClass != pHero->nClass || p->nSlot >= UISKILL_TRAIN_COUNT)
            continue;
        pInfo = ControlSkill_GetSkillInfo(Find(UISkill_SkillMainExe, p->nSlot));
        CHECK(pInfo != NULL);
        if (pInfo == NULL)
            return;
        CHECK_EQ((pInfo->nFlags & SKILLINFO_VALID) != 0, CHAR_IsSkillOpen(pHero, p->nSlot) != 0);
        if (!(pInfo->nFlags & SKILLINFO_VALID))
            continue;
        CHECK_EQ(pInfo->nActID, p->nActID);
        CHECK_EQ((pInfo->nFlags & SKILLINFO_LEARNED) != 0,
                 CHAR_FindAction(pHero, p->nActID) != NULL);
        if (p->nLevelStep > UISkill_GetLearnedPoint()) /* too few points spent so far */
            CHECK(!(pInfo->nFlags & SKILLINFO_CAN_LEARN));
        else if (pTrain == NULL && CHAR_FindAction(pHero, p->nActID) == NULL)
            pTrain = p;
    }
    CHECK(pTrain != NULL);
    if (pTrain == NULL)
        return;

    pSkill = Find(UISkill_SkillMainExe, pTrain->nSlot);
    pInfo = ControlSkill_GetSkillInfo(pSkill);
    nLevel = pInfo->nLevel;
    nNeed = SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart + nLevel)->nNeedPoint;
    CHECK_EQ(nLevel, 0);
    CHECK(nNeed > 0);
    CHECK(pInfo->nFlags & SKILLINFO_CAN_LEARN);
    TouchAt(pSkill);
    CHECK(UIDesc_IsOn());
    TOUCH(UISkill_ButtonLearnExe, 0);
    Confirm();
    CHECK(CHAR_FindAction(pHero, pTrain->nActID) != NULL);
    CHECK_EQ(CHAR_FindAction(pHero, pTrain->nActID)->nLevel, 1);
    CHECK_EQ(CHAR_GetSkillPoint(pHero), 9 - nNeed);
    CHECK_EQ(pInfo->nLevel, 1);

    /* without points the button does nothing */
    CHAR_SetSkillPoint(pHero, 0);
    SV_TSkillPointSet(0);
    UISkill_MakeSkillInfo(pHero);
    UISkill_ResetSkillControlState();
    TouchAt(pSkill);
    TOUCH(UISkill_ButtonLearnExe, 0);
    CHECK(!UIPopupMsg_bOn);
    CHECK_EQ(CHAR_FindAction(pHero, pTrain->nActID)->nLevel, 1);

    /* CHAR_AddAction has put it on the bar. Off, to the third place of the second
     * page, off again. */
    if (pInfo->nFlags & SKILLINFO_SHORTCUT) {
        int nPlace;

        CHECK(PLAYER_FindShortcut(CHAR_SHORTCUT_ACT, pTrain->nActID) >= 0);
        TOUCH(UISkill_ButtonRemoveShortcutExe, 0);
        CHECK_EQ(PLAYER_FindShortcut(CHAR_SHORTCUT_ACT, pTrain->nActID), -1);
        TOUCH(UISkill_ButtonShortcutExe, 0);
        Frame();
        CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_SHORTCUT_MENU);
        CHECK(UIShortcutMenu_GetBaseControl() != NULL);
        TOUCH(UIShortcutMenu_ButtonScrollExe, 0); /* the second page */
        nPlace = 6 + 2;
        {
            ControlObject *pGroup = NULL;

            for (int i = 0; i < ControlObject_GetCount(UIShortcutMenu_GetBaseControl()); i++) {
                ControlObject *p = ControlObject_GetChild(UIShortcutMenu_GetBaseControl(), (unsigned)i);
                if (ControlObject_GetCount(p) == 6)
                    pGroup = p;
            }
            CHECK(pGroup != NULL);
            if (pGroup != NULL)
                TouchAt(ControlObject_GetChild(pGroup, 2));
        }
        Frame();
        CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_SKILL);
        CHECK_EQ(PLAYER_ShortcutBar[nPlace].nType, CHAR_SHORTCUT_ACT);
        CHECK_EQ(PLAYER_ShortcutBar[nPlace].nID, pTrain->nActID);
        CHECK_EQ(CHAR_GetShortcutID(pHero, nPlace), pTrain->nActID);
        TOUCH(UISkill_ButtonRemoveShortcutExe, 0);
        CHECK_EQ(PLAYER_FindShortcut(CHAR_SHORTCUT_ACT, pTrain->nActID), -1);
    } else {
        printf("skill %d takes no shortcut\n", pTrain->nActID);
    }
}

/* How often the first skill is used without the player; the default attack */
static void CheckSkillPages(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    int   nTested = 0;

    TOUCH(UISkill_ButtonTabExe, UISKILL_PAGE_AI);
    for (int i = 0; i < UISKILL_AI_COUNT; i++) {
        ControlObject   *pButton = Find(UISkill_ButtonAIExe, i);
        const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(Find(UISkill_AIMainExe, i));
        ACT             *pAct = CHAR_FindAction(pHero, pInfo->nActID);
        int              nUsage;

        if (!(pInfo->nFlags & SKILLINFO_LEARNED) || pAct == NULL)
            continue;
        nUsage = pAct->nUsage;
        TouchAt(pButton);
        CHECK_EQ(pAct->nUsage, (nUsage + 1) % 3);
        TouchAt(pButton);
        TouchAt(pButton);
        CHECK_EQ(pAct->nUsage, nUsage);
        nTested++;
        break;
    }
    CHECK_EQ(nTested, 1);
    TOUCH(UISkill_ButtonTabExe, UISKILL_PAGE_SETTING);
    for (int i = 2; i >= 0; i--) {
        TOUCH(UISkill_ButtonAutoExe, i);
        CHECK_EQ(CHAR_GetAutoAttack(pHero), i);
    }
    TOUCH(UISkill_ButtonTabExe, UISKILL_PAGE_SKILL);
}

/* ---- running ----------------------------------------------------------------------------- */

static int Scene_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    if (!StartGame(w, h))
        return -1;
    CheckTables();
    CheckMessages();
    KEY_usingInputCategory = 1;
    UIPlay_CallMenu(NULL);
    Frame();
    CHECK(POPUPSTATE_Exist());
    CheckTabs();
    CheckEquipment();
    CheckStats();
    CheckSkills();
    CheckSkillPages();
    return s_nFailed != 0 ? -1 : 0;
}

static void Scene_Update(void *user, double dt)
{
    (void)user;
    (void)dt;
    Frame();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = {0};
    char szPath[1024];
    FILE *f;
    int nResult;

    setvbuf(stdout, NULL, _IONBF, 0);
    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_hud";
    app.init = Scene_Init;
    app.update = Scene_Update;
    nResult = plat_run(&app, &cfg);
    if (s_nFailed == 0 && nResult == 0)
        printf("test_hud: ok\n");
    return s_nFailed != 0 ? 1 : nResult;
}
