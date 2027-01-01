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
#include "game/char/act.h"
#include "game/char/herolook.h"
#include "game/char/player.h"
#include "game/char/skillreset.h"
#include "game/core/appinfo.h"
#include "game/core/autosave.h"
#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/draw_extern.h"
#include "game/draw/imgsys.h"
#include "game/hud/controllayout.h"
#include "game/hud/hud.h"
#include "game/hud/imgfont.h"
#include "game/hud/instantmsg.h"
#include "game/hud/lifebar.h"
#include "game/item/item.h"
#include "game/menu/controlsedit.h"
#include "game/menu/entername.h"
#include "game/menu/gamemenu.h"
#include "game/menu/heroface.h"
#include "game/menu/herolookmenu.h"
#include "game/menu/menu.h"
#include "game/menu/patchnotes.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/sys/checktime.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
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
static void PressOK(void)
{
    CHECK(UIPopupMsg_bOn);
    for (int i = 0; i < 5; i++) /* some take no input at first */
        Frame();
    if (UIPopupMsg_bOn)
        TouchAt(UIPopupMsg_GetOKButtonControl());
}

static void Confirm(void)
{
    PressOK();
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

static void SendKey(int bPress, int nCode);

/* Another name and look for the hero, with only the pictures that the running game has. L and N: Android's codes */
static void CheckNewNameAndLook(void)
{
    enum { CODE_L = 40, CODE_N = 42 };
    const TOUCHPOINT back = {20, 40, 0};
    const HEROLOOK   before = *HEROLOOK_Get();

    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_CHARACTER);
    Frame();
    HERONAME_Set("Ann");
    for (int i = 0; i < 2; i++) { /* the look screen loads one of these pictures for itself */
        if (i == 0) {
            IMGSYS_UnLoadTitleImg();
            IMGSYS_UnitUnload(IMGSYS_UI_TITLESLOT_01);
        }
        SendKey(0, CODE_N);
        Frame();
        CHECK(ENTERNAME_IsOpen() && strcmp(MAINMENU_szHeroName, "Ann") == 0);
        POPUPSTATE_Event(CONTROL_INPUT_PRESS, (intptr_t)&back, 0);
        Frame(); /* also the light of the button */
        POPUPSTATE_Event(CONTROL_INPUT_RELEASE, (intptr_t)&back, 0);
        Frame();
        CHECK(!ENTERNAME_IsOpen() && strcmp(HERONAME_Get(), "Ann") == 0);

        SendKey(0, CODE_L);
        Frame();
        CHECK(HEROLOOKMENU_IsOpen());
        SendKey(1, KEYSET_nData[KEYSET_RIGHT][0]);
        Frame();
        if (i == 0) {
            SendKey(0, KEYSET_nData[KEYSET_BACK][0]);
            CHECK(memcmp(&before, HEROLOOK_Get(), sizeof before) == 0);
        } else {
            SendKey(1, KEYSET_nData[KEYSET_OK][0]);
            CHECK_EQ(HEROLOOK_Get()->aStyle[HEROLOOK_HAIR], before.aStyle[HEROLOOK_HAIR] + 1);
            SendKey(0, KEYSET_nData[KEYSET_OK][0]); /* does not reach the tab */
            CHECK(Find(CharacterInfo_ButtonOpenAdjustExe, 0) != NULL);
        }
        Frame();
        CHECK(!HEROLOOKMENU_IsOpen());
        CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_CHARACTER_INFO);
    }
    HEROLOOK_Set(&before);
    HERONAME_Set("");
    IMGSYS_LoadTitleImg();
}

/* The heads of mercenaries: two of one class differ by what they wear, as they do in the game */
static void CheckMercenaryHeads(void)
{
    enum { NPC_WARLOCK = 21, NPC_ORC = 249, NPC_ONE_VIEW = 498, HAT = 305, SWORD = 1 };
    static HEROSNAP aSnap[5];
    CHAR *pBare = CHARSYSTEM_Produce(CHAR_TYPE_NPC, NPC_WARLOCK), *pHat = CHARSYSTEM_Produce(CHAR_TYPE_NPC, NPC_WARLOCK);
    CHAR *pOrc = CHARSYSTEM_Produce(CHAR_TYPE_NPC, NPC_ORC), *pOther = CHARSYSTEM_Produce(CHAR_TYPE_NPC, NPC_ONE_VIEW);
    CHAR  before;

    CHECK(pBare != NULL && pHat != NULL && pOrc != NULL && pOther != NULL);
    if (pBare == NULL || pHat == NULL || pOrc == NULL || pOther == NULL)
        return;
    CHECK(!HEROLOOK_IsHero(pBare));
    CHECK(HEROLOOK_SnapAsWorn(pBare, &aSnap[0]) && HEROLOOK_SnapAsWorn(pHat, &aSnap[1]));
    CHECK(memcmp(&aSnap[0], &aSnap[1], sizeof aSnap[0]) == 0);
    pHat->pEquip[0] = ITEMSYSTEM_CreatePerfectItem(HAT);
    before = *pHat;
    CHECK(HEROLOOK_SnapAsWorn(pHat, &aSnap[2]) && memcmp(&aSnap[2], &aSnap[0], sizeof aSnap[0]) != 0);
    CHECK(memcmp(&before, pHat, sizeof before) == 0);
    pHat->pEquip[CHAR_EQUIP_WEAPON] = ITEMSYSTEM_CreatePerfectItem(SWORD); /* not in the picture */
    CHECK(HEROLOOK_SnapAsWorn(pHat, &aSnap[3]) && memcmp(&aSnap[3], &aSnap[2], sizeof aSnap[0]) == 0);
    CHECK(HEROLOOK_SnapAsWorn(pOrc, &aSnap[4]) && memcmp(&aSnap[4], &aSnap[0], sizeof aSnap[0]) != 0);

    /* drawn: more pictures than there is room for, and the painted one for those without costume parts */
    GRPX_Start();
    for (int i = 0; i < 80; i++) {
        uint8_t aStyle[HEROLOOK_STYLE_COUNT] = {(uint8_t)(i % 10), (uint8_t)(i / 10)};

        CHECK(HEROFACE_Draw(PLAYER_pMainPlayer, aStyle, 0, 0, 58, 0, 0, 0));
        CHECK(HEROFACE_DrawMember(i & 1 ? pHat : pBare, 0, 0, 58, i >> 1 & 1, i >> 2 & 1, 0));
        CHECK(HEROFACE_DrawMember(PLAYER_pMainPlayer, 0, 0, 58, 1, 0, 0));
    }
    CHECK(!HEROFACE_DrawMember(pOther, 0, 0, 58, 1, 0, 0));
    UIPortrait_DrawPortPlayUI(pOther, 100, 100, 5);
    GRPX_End();
    CHARSYSTEM_Free(pBare);
    CHARSYSTEM_Free(pHat);
    CHARSYSTEM_Free(pOrc);
    CHARSYSTEM_Free(pOther);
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


/* ---- no item twice ------------------------------------------------------------------------ */

#define FUZZ_EVENTS 4000

/* Every ITEM the hero has, and how many pieces of each kind; 0 when one of them is in two places */
static int CountItems(int *pnCount)
{
    const ITEM *apItem[INVEN_BAG_COUNT * (INVEN_SLOT_COUNT + 1) + CHAR_EQUIP_COUNT];
    int nItems = 0;

    memset(pnCount, 0, (size_t)ITEMDATABASE_nRecordCount * sizeof *pnCount);
    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        apItem[nItems++] = INVEN_pBagSlot[nBag];
        for (int i = 0; i < INVEN_SLOT_COUNT; i++)
            apItem[nItems++] = INVEN_pItem[nBag][i];
    }
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++)
        apItem[nItems++] = CHAR_GetEquipItem(PLAYER_pMainPlayer, i);
    for (int i = 0; i < nItems; i++) {
        if (apItem[i] == NULL)
            continue;
        pnCount[ITEM_GetID(apItem[i])] += ITEM_GetCumulateCount(apItem[i]);
        for (int k = 0; k < i; k++) {
            if (apItem[k] == apItem[i])
                return 0;
        }
    }
    return 1;
}

static void SendTouch(int nType, int64_t nX, int64_t nY)
{
    TOUCHPOINT point = {nX, nY, 0};

    KEY_usingInputCategory = 1;
    POPUPSTATE_Event(nType, (intptr_t)&point, 0);
}

static void SendKey(int bPress, int nCode)
{
    KEY_usingInputCategory = 0;
    KEY_SetCode(nCode);
    KEY_ResetReleased();
    KEY_bPressed = bPress;
    if (!bPress)
        KEY_bReleased = 1;
    POPUPSTATE_Event(bPress ? CONTROL_INPUT_KEYPRESS : CONTROL_INPUT_KEYRELEASE, nCode, 0);
    KEY_bPressed = 0;
    KEY_ResetReleased();
    KEY_SetCode(KEY_CANCEL);
}

/* The middle of something in the equipment tab */
static void PickTarget(int64_t *pnX, int64_t *pnY)
{
    static const CONTROL_CONTROLPROC s_afpProc[] = {UIEquip_InvenItemControlEventProc, UIEquip_InvenBagControlEventProc,
                                                    UIEquip_EquipControlEventProc, UIEquip_CharacterControlEvent};
    ControlObject *apFound[256];
    int nFound = 0;
    int nKind = MATH_GetRandom(0, 109);
    const CONTROL_CONTROLPROC fpProc = s_afpProc[nKind < 50 ? 0 : nKind < 90 ? 1 : nKind < 95 ? 2 : 3];
    ControlObject *apStack[512];
    int nStack = 0;
    UIRECT rect;

    if (nKind >= 100) { /* beside the menu */
        *pnX = *pnY = 5;
        return;
    }
    apStack[nStack++] = ControlObject_GetRoot();
    while (nStack > 0) {
        ControlObject *pControl = apStack[--nStack];

        if (ControlObject_GetControlProc(pControl) == fpProc && nFound < 256)
            apFound[nFound++] = pControl;
        for (int i = 0; i < ControlObject_GetCount(pControl) && nStack < 512; i++)
            apStack[nStack++] = ControlObject_GetChild(pControl, (unsigned)i);
    }
    if (nFound == 0)
        return;
    rect = ControlObject_GetAbsoluteRect(apFound[MATH_GetRandom(0, nFound - 1)]);
    *pnX = rect.nX + rect.nW / 2 + MATH_GetRandom(-30, 30);
    *pnY = rect.nY + rect.nH / 2 + MATH_GetRandom(-30, 30);
}

static void SendTouchAt(int nType, ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    SendTouch(nType, rect.nX + rect.nW / 2, rect.nY + rect.nH / 2);
}

/* A finger beside the menu, one on a button of the description, and a third opens the quest bag
 * before the second lets go: the button worked on the bag that was open then, and a bag that was
 * put on stayed in its old place as well. */
static void CheckThreeFingers(CONTROL_EXECUTEPROC fpExecute, int nItemID)
{
    static int anBefore[2048], anNow[2048];
    ITEM *pItem = ITEMSYSTEM_CreateItem(nItemID);
    ITEM *pOther = ITEMSYSTEM_CreateItem(507);
    ControlObject *pButton, *pBag;

    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int i = 0; i < INVEN_SLOT_COUNT; i++)
            INVEN_RemoveItemDirect(nBag, i);
        if (nBag != 0 && nBag != INVEN_BAG_QUEST)
            INVEN_pBagSlot[nBag] = NULL;
    }
    CHECK(INVEN_SaveItemOnEmpty(pItem, 0) && INVEN_SaveItemOnEmpty(pOther, INVEN_BAG_QUEST));
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_CHARACTER);
    Frame();
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_EQUIP);
    Frame();
    CHECK(CountItems(anBefore));
    TouchAt(FindItem(ControlObject_GetRoot(), UIEquip_InvenItemControlEventProc, pItem));
    pButton = Find(fpExecute, 0);
    pBag = FindItem(ControlObject_GetRoot(), UIEquip_InvenBagControlEventProc, INVEN_pBagSlot[INVEN_BAG_QUEST]);
    CHECK(pButton != NULL && pBag != NULL);
    if (pButton == NULL || pBag == NULL)
        return;
    SendTouch(CONTROL_INPUT_PRESS, 5, 5);
    SendTouchAt(CONTROL_INPUT_PRESS, pButton);
    SendTouchAt(CONTROL_INPUT_PRESS, pBag);
    SendTouchAt(CONTROL_INPUT_RELEASE, pBag);
    Frame();
    SendTouchAt(CONTROL_INPUT_RELEASE, pButton);
    SendTouch(CONTROL_INPUT_RELEASE, 5, 5);
    Frame();
    if (UIPopupMsg_bOn) { /* destroy it? */
        Confirm();
        CHECK(CountItems(anNow));
        CHECK_EQ(anNow[nItemID], anBefore[nItemID] - 1);
        CHECK_EQ(anNow[507], anBefore[507]);
        return;
    }
    CHECK(CountItems(anNow) && memcmp(anNow, anBefore, sizeof anNow) == 0);
}

/* Fingers and the keys (bKeys) do anything in the equipment tab: nothing may appear or go */
static void CheckNoCopies(int nSeed, int nFingers, int bKeys)
{
    static const int s_anKey[] = {19, 20, 21, 22, 19, 20, 21, 22, 23, 23, 66, 46};
    static const int s_anItem[] = {28, 28, 29, 507, 507, 508, 530, 545, 5, 5, 6, 16, 42, 372, 390, 280, 3, 4};
    static const CONTROL_EXECUTEPROC s_afpButton[] = {UIEquip_ButtonEquipExe, UIEquip_ButtonEquipExe,
                                                      UIEquip_ButtonUnequipExe, UIEquip_ButtonUnequipExe,
                                                      UIEquip_ButtonDestroyExe};
    static int anBefore[2048], anNow[2048];
    struct { int bDown; int64_t nX, nY; } aFinger[3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
    char aszLog[24][80];
    int nLog = 0;

    memset(aszLog, 0, sizeof aszLog);
    CHECK(ITEMDATABASE_nRecordCount <= 2048);
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_EQUIP);
    Frame();
    MATH_SetRandom(nSeed);
    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int i = 0; i < INVEN_SLOT_COUNT; i++)
            INVEN_RemoveItemDirect(nBag, i);
        if (nBag == 1 || nBag == 2) { /* 16 places, and as few as the first */
            INVEN_pBagSlot[nBag] = ITEMSYSTEM_CreateItem(nBag == 1 ? 1 : 4);
            ITEM_SetValueBits(INVEN_pBagSlot[nBag], 24, 0, nBag == 1 ? 16 : 8);
        }
    }
    for (size_t i = 0; i < sizeof s_anItem / sizeof s_anItem[0]; i++) {
        ITEM *pItem = ITEMSYSTEM_CreateItem(s_anItem[i]);

        if (ITEMDATABASE_GET(s_anItem[i])->nFlags & ITEMDATA_STACK)
            ITEM_SetCount(pItem, MATH_GetRandom(1, 99));
        if (!INVEN_SaveItemOnEmpty(pItem, ITEM_GetClass(pItem)->nFlags & ITEMCLASS_QUEST ? INVEN_BAG_QUEST : i % 2) &&
            !INVEN_SaveItem(pItem))
            ITEMPOOL_Free(pItem);
    }
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_CHARACTER);
    Frame();
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_EQUIP);
    Frame();
    CHECK(CountItems(anBefore));
    for (int n = 0; n < FUZZ_EVENTS; n++) {
        const int i = MATH_GetRandom(0, nFingers - 1);
        char *pszLog = aszLog[nLog++ % 24];

        if (UIPopupMsg_bOn) { /* also "destroy?" */
            for (int k = 0; k < 5; k++)
                Frame();
            if (UIPopupMsg_bOn)
                TouchAt(UIPopupMsg_GetCancelButtonControl() != NULL ? UIPopupMsg_GetCancelButtonControl()
                                                                   : UIPopupMsg_GetOKButtonControl());
            snprintf(pszLog, 80, "popup");
        } else if (bKeys && MATH_GetRandom(0, 2) == 0) {
            const int nCode = s_anKey[MATH_GetRandom(0, (int)(sizeof s_anKey / sizeof s_anKey[0]) - 1)];
            const int bPress = MATH_GetRandom(0, 1);

            SendKey(bPress, nCode);
            snprintf(pszLog, 80, "key %d %d", nCode, bPress);
        } else if (!aFinger[i].bDown) {
            PickTarget(&aFinger[i].nX, &aFinger[i].nY);
            if (UIDesc_IsOn() && MATH_GetRandom(0, 3) == 0) {
                ControlObject *pButton = Find(s_afpButton[MATH_GetRandom(0, 4)], 0);

                if (pButton != NULL) {
                    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);

                    aFinger[i].nX = rect.nX + rect.nW / 2;
                    aFinger[i].nY = rect.nY + rect.nH / 2;
                }
            }
            aFinger[i].bDown = 1;
            SendTouch(CONTROL_INPUT_PRESS, aFinger[i].nX, aFinger[i].nY);
            snprintf(pszLog, 80, "f%d press %d,%d", i, (int)aFinger[i].nX, (int)aFinger[i].nY);
        } else if (MATH_GetRandom(0, 1) == 0) {
            if (MATH_GetRandom(0, 3) != 0)
                PickTarget(&aFinger[i].nX, &aFinger[i].nY);
            SendTouch(CONTROL_INPUT_MOVE, aFinger[i].nX, aFinger[i].nY);
            snprintf(pszLog, 80, "f%d move %d,%d", i, (int)aFinger[i].nX, (int)aFinger[i].nY);
        } else {
            aFinger[i].bDown = 0;
            SendTouch(CONTROL_INPUT_RELEASE, aFinger[i].nX, aFinger[i].nY);
            snprintf(pszLog, 80, "f%d release %d,%d", i, (int)aFinger[i].nX, (int)aFinger[i].nY);
        }
        if (n % 32 == 0)
            Frame();
        if (!POPUPSTATE_Exist() || POPUPSTATE_GetCurrentID() != POPUP_SC_EQUIP) {
            fprintf(stderr, "seed %d event %d: left the tab\n", nSeed, n);
            s_nFailed++;
            return;
        }
        if (!CountItems(anNow) || memcmp(anNow, anBefore, sizeof anNow) != 0) {
            fprintf(stderr, "seed %d fingers %d keys %d event %d: an item was %s\n", nSeed, nFingers, bKeys, n,
                    CountItems(anNow) ? "lost or made" : "copied");
            for (int k = 0; k < 2048; k++)
                if (anNow[k] != anBefore[k])
                    fprintf(stderr, "  item %d: %d -> %d\n", k, anBefore[k], anNow[k]);
            for (int k = nLog; k < nLog + 24; k++)
                fprintf(stderr, "  %s\n", aszLog[k % 24]);
            s_nFailed++;
            return;
        }
    }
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

    /* with enough points up to level 8, and then no further */
    nLevel = SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart + 7)->nTotalPoint -
             SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart)->nTotalPoint;
    CHAR_SetSkillPoint(pHero, nLevel + 5);
    SV_TSkillPointSet(nLevel + 5);
    UISkill_MakeSkillInfo(pHero);
    UISkill_ResetSkillControlState();
    TouchAt(pSkill);
    for (int i = 2; i <= 8; i++) {
        TOUCH(UISkill_ButtonLearnExe, 0);
        Confirm();
        CHECK_EQ(CHAR_FindAction(pHero, pTrain->nActID)->nLevel, i);
    }
    CHECK_EQ(CHAR_GetSkillPoint(pHero), 5);
    CHECK(pInfo->nFlags & SKILLINFO_MAXED);
    CHECK(UIDesc_GetNextText()[0] == '\0');
    TOUCH(UISkill_ButtonLearnExe, 0);
    CHECK(!UIPopupMsg_bOn);
    CHECK_EQ(CHAR_FindAction(pHero, pTrain->nActID)->nLevel, 8);
}

/* The points of all skills come back for money, and nothing else changes */
static void CheckSkillReset(void)
{
    CHAR         *pHero = PLAYER_pMainPlayer;
    const int     nStartAct = CHARCLASSBASE_GET(pHero->nClass)->nStartAct;
    const int64_t nMoney = INVEN_GetMoney();
    int           anStat[CHAR_STAT_COUNT], nMaxHP, nSpent = 0, nOther = 0, nAct = 0;
    int64_t       nPrice;

    /* as a new hero, to compare with */
    SKILLRESET_Do(pHero);
    CHECK_EQ(SKILLRESET_GetPoints(pHero), 0);
    CHECK(CHAR_FindActionForce(pHero, nStartAct) != NULL);
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        anStat[i] = CHAR_GetStat(pHero, i);
    nMaxHP = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    for (const ACT *p = pHero->pActList; p != NULL; p = p->pNext)
        nOther++;
    TOUCH(UISkill_ButtonResetExe, 0); /* nothing to give back */
    Confirm();
    CHECK(!UIPopupMsg_bOn);
    CHECK_EQ(INVEN_GetMoney(), nMoney);

    /* everything up to level 8, 7 points left */
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *p = SKILLTRAINBASE_GET(i);

        if (p->nClass != pHero->nClass || p->nMaxLevel == 0)
            continue;
        CHECK(CHAR_LearnAction(pHero, p->nActID, 8) != NULL);
        for (int k = p->nActID == nStartAct ? 1 : 0; k < 8; k++)
            nSpent += SKILLTRAINPOINTBASE_GET(p->nTrainPointStart + k)->nNeedPoint;
    }
    CHAR_SetSkillPoint(pHero, 7);
    SV_TSkillPointSet(7);
    CHECK_EQ(SKILLRESET_GetPoints(pHero), nSpent);
    nPrice = SKILLRESET_GetPrice(pHero);
    CHECK_EQ(nPrice, nSpent * 50);
    UISkill_MakeSkillInfo(pHero);

    INVEN_SetMoney(nPrice - 1);
    TOUCH(UISkill_ButtonResetExe, 0);
    Confirm();
    CHECK_EQ(CHAR_GetSkillPoint(pHero), 7);
    CHECK_EQ(INVEN_GetMoney(), nPrice - 1);

    /* in the middle of the last skill */
    INVEN_SetMoney(nPrice + 3);
    for (ACT *p = pHero->pActList; p != NULL; p = p->pNext)
        if (p->nID != nStartAct && (ACTDATABASE_GET(p->nID)->nFlags & ACT_FLAG_SKILL))
            pHero->pAction = pHero->pNextAction = p;
    TOUCH(UISkill_ButtonResetExe, 0);
    PressOK();
    CHECK(UIPopupMsg_bOn); /* done */
    Confirm();
    CHECK_EQ(INVEN_GetMoney(), 3);
    CHECK_EQ(CHAR_GetSkillPoint(pHero), 7 + nSpent);
    CHECK(SV_TSkillPointGet(7 + nSpent));
    CHECK_EQ(SKILLRESET_GetPoints(pHero), 0);
    CHECK_EQ(CHAR_FindActionForce(pHero, nStartAct)->nLevel, 1);
    for (const ACT *p = pHero->pActList; p != NULL; p = p->pNext) {
        nAct++;
        CHECK(p->nID == nStartAct || !(ACTDATABASE_GET(p->nID)->nFlags & ACT_FLAG_SKILL));
    }
    CHECK_EQ(nAct, nOther);
    CHECK_EQ(pHero->pAction->nID, ACT_STAND);
    CHECK_EQ(pHero->pNextAction->nID, ACT_STAND);
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++)
        CHECK(PLAYER_ShortcutBar[i].nType != CHAR_SHORTCUT_ACT || PLAYER_ShortcutBar[i].nID == nStartAct);
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        CHECK_EQ(CHAR_GetStat(pHero, i), anStat[i]);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP), nMaxHP);
    INVEN_SetMoney(nMoney);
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

/* ---- the player's own places for the controls -------------------------------------------------- */

static UIRECT GetPlayRect(ControlObject *pLayer, int nID)
{
    ControlObject *pControl = ControlObject_FindByID(pLayer, nID);
    static const UIRECT rcNone;

    CHECK(pControl != NULL);
    return pControl != NULL ? ControlObject_GetAbsoluteRect(pControl) : rcNone;
}

static UIRECT GetUIRect(int nID)
{
    return GetPlayRect(InputLayer_GetUI(), nID);
}

static UIRECT GetKeyRect(int nID)
{
    return GetPlayRect(InputLayer_GetVirtualKey(), nID);
}

#define CHECK_RECT(rect, x, y, w, h)                                                     \
    do {                                                                                 \
        const UIRECT rc_ = (rect);                                                       \
        CHECK_EQ(rc_.nX, x);                                                             \
        CHECK_EQ(rc_.nY, y);                                                             \
        CHECK_EQ(rc_.nW, w);                                                             \
        CHECK_EQ(rc_.nH, h);                                                             \
    } while (0)

/* The numbers of the original's UIPlay_Create */
static void CheckUsualPlaces(void)
{
    static const int16_t anSkill[UIPLAY_SKILL_COUNT][2] = {
        {0x1ce, 0x59}, {0x16a, 0x59}, {0x106, 0x59}, {0xf9, 0xb3}, {0xb5, 0xf2}, {0x57, 0xf5}};
    const int w = SGL_GetScreenWidth(), h = SGL_GetScreenHeight();

    for (int i = 0; i < UIPLAY_SKILL_COUNT; i++)
        CHECK_RECT(GetUIRect(UIPLAY_ID_SKILL + i), w - 3 - anSkill[i][0], h + 2 - anSkill[i][1], 0x50, 0x50);
    CHECK_RECT(GetUIRect(UIPLAY_ID_SWAP), w - 0x4e, h - 0x147, 0x4b, 0x4b);
    CHECK_RECT(GetUIRect(UIPLAY_ID_SAVE), 1, 0x9b, 0x4b, 0x4b);
    CHECK_RECT(GetUIRect(UIPLAY_ID_MENU), 1, 0xe8, 0x4b, 0x4b);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_OK), w - 0xa2, h - 0xa0, 0x9f, 0xa0);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_DIRECTION), 10, h - 0xfc, 0xfc, 0xfc);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_PADAREA), 10, h - 0x17c, 0x17c, 0x17c);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_RIGHT), 0xb1, h - 0xab, 0x46, 0x5a);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_DOWN), 0x5b, h - 0x55, 0x5a, 0x46);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_LEFT), 0x19, h - 0xab, 0x46, 0x5a);
    CHECK_RECT(GetKeyRect(UIPLAY_ID_UP), 0x5b, h - 0xed, 0x5a, 0x46);
}

static void Drag(int64_t nX, int64_t nY, int64_t nToX, int64_t nToY)
{
    SendTouch(CONTROL_INPUT_PRESS, nX, nY);
    SendTouch(CONTROL_INPUT_MOVE, (nX + nToX) / 2, (nY + nToY) / 2);
    SendTouch(CONTROL_INPUT_MOVE, nToX, nToY);
    SendTouch(CONTROL_INPUT_RELEASE, nToX, nToY);
    Frame();
}

/* In the editor: a control by its middle to another place */
static void DragControl(UIRECT rect, int nToX, int nToY)
{
    Drag(rect.nX + rect.nW / 2, rect.nY + rect.nH / 2, nToX, nToY);
}

static void OpenEditor(void)
{
    KEY_usingInputCategory = 1;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_OPTION_MMENU);
    Frame();
    TOUCH(UIOption_ButtonTabExe, 0);
    TOUCH(UIOption_ButtonListExe, UIOPTION_BUTTON_CONTROLS);
    CHECK(CONTROLSEDIT_IsOpen());
}

/* From the settings back into the game */
static void LeaveMenu(void)
{
    CHECK(!CONTROLSEDIT_IsOpen());
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0); /* its button wants the start screen behind it */
    Frame();
    CHECK(!POPUPSTATE_Exist());
}

/* A finger on the play screen; the key that it presses, or 0 */
static int PressPlay(int64_t nX, int64_t nY)
{
    const TOUCHPOINT point = {nX, nY, 0};
    int nCode;

    KEY_bPressed = 0;
    KEY_SetCode(KEY_CANCEL);
    TouchHandle_Event(InputLayer_GetRoot(), CONTROL_INPUT_PRESS, &point, NULL);
    nCode = KEY_bPressed ? KEY_nCode : 0;
    TouchHandle_Event(InputLayer_GetRoot(), CONTROL_INPUT_RELEASE, &point, NULL);
    TouchHandel_Reset();
    KEY_bPressed = 0;
    KEY_ResetReleased();
    return nCode;
}

static int PressPlayAt(UIRECT rect)
{
    return PressPlay(rect.nX + rect.nW / 2, rect.nY + rect.nH / 2);
}

static void WriteLayoutFile(const uint8_t *pData, int nSize)
{
    const int hFile = FILE_Open(CONTROLLAYOUT_FILE, 4, 1);

    CHECK(hFile >= 0);
    if (nSize > 0)
        CHECK_EQ(FILE_Write(hFile, pData, nSize), nSize);
    FILE_Close(hFile);
}

static void CheckOnScreen(void)
{
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        const UIRECT rect = CONTROLLAYOUT_GetRect(i, CONTROLLAYOUT_Get(i), 1);

        CHECK(rect.nX >= 0 && rect.nY >= 0 && rect.nX + rect.nW <= SGL_GetScreenWidth() &&
              rect.nY + rect.nH <= SGL_GetScreenHeight());
    }
}

static void CheckControlLayout(void)
{
    const int w = SGL_GetScreenWidth(), h = SGL_GetScreenHeight();
    const int nSkillKey = KEYSET_nData[KEYSET_SHORTCUT][0];
    UIRECT skill, ok, pad, area;
    uint8_t *pFile = NULL, aFile[256];
    int nSize = 0;

    CS_fsRemove(CONTROLLAYOUT_FILE, 1); /* of an earlier run */
    CHECK_EQ(CONTROLLAYOUT_Load(), 0);
    UIPlay_ApplyLayout();
    CheckUsualPlaces();
    skill = GetUIRect(UIPLAY_ID_SKILL);
    ok = GetKeyRect(UIPLAY_ID_OK);
    pad = GetKeyRect(UIPLAY_ID_DIRECTION);
    CHECK_EQ(PressPlayAt(skill), nSkillKey);

    /* "Cancel" */
    OpenEditor();
    DragControl(skill, 400, 250);
    {
        const UIRECT done = ControlObject_GetAbsoluteRect(Find(CONTROLSEDIT_ButtonDoneExe, 0));

        Drag(400, 250, done.nX + done.nW / 2, done.nY + done.nH / 2); /* let go over a button */
        CHECK(CONTROLSEDIT_IsOpen());
    }
    TOUCH(CONTROLSEDIT_ButtonPlusExe, 0);
    TOUCH(CONTROLSEDIT_ButtonCancelExe, 0);
    CheckUsualPlaces();
    CHECK(!FILE_IsExist(CONTROLLAYOUT_FILE));
    LeaveMenu();

    /* moved, larger and smaller; it counts at once */
    OpenEditor();
    DragControl(skill, 400, 250);
    for (int i = 0; i < 4; i++)
        TOUCH(CONTROLSEDIT_ButtonPlusExe, 0);
    DragControl(pad, 600, 300);
    for (int i = 0; i < 20; i++)
        TOUCH(CONTROLSEDIT_ButtonMinusExe, 0);
    TOUCH(CONTROLSEDIT_ButtonDoneExe, 0);
    LeaveMenu();
    for (int i = 0; i < 2; i++) { /* and again when it was read from the file */
        CHECK_RECT(GetUIRect(UIPLAY_ID_SKILL), 400 - 48, 250 - 48, 96, 96);
        CHECK_RECT(GetKeyRect(UIPLAY_ID_DIRECTION), 600 - 75, 300 - 75, 151, 151);
        CHECK_RECT(GetUIRect(UIPLAY_ID_SKILL + 1), skill.nX + 100, skill.nY, skill.nW, skill.nH);
        CONTROLLAYOUT_Reset();
        UIPlay_ApplyLayout();
        CheckUsualPlaces();
        CHECK_EQ(CONTROLLAYOUT_Load(), 1);
        UIPlay_ApplyLayout();
    }

    /* the finger: at the new places, not at the old ones */
    CHECK_EQ(PressPlay(400 - 44, 250 - 44), nSkillKey);
    CHECK_EQ(PressPlayAt(skill), 0);
    CHECK_EQ(PressPlay(pad.nX + 200, pad.nY + 126), 0);
    CHECK_EQ(PressPlayAt(GetKeyRect(UIPLAY_ID_RIGHT)), KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK_EQ(PressPlayAt(GetKeyRect(UIPLAY_ID_DOWN)), KEYSET_nData[KEYSET_DOWN][0]);
    CHECK_EQ(PressPlayAt(GetKeyRect(UIPLAY_ID_LEFT)), KEYSET_nData[KEYSET_LEFT][0]);
    CHECK_EQ(PressPlayAt(GetKeyRect(UIPLAY_ID_UP)), KEYSET_nData[KEYSET_UP][0]);
    CHECK_EQ(PressPlay(600 + 60, 300 + 10), KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK_EQ(PressPlay(600 + 10, 300 - 60), KEYSET_nData[KEYSET_UP][0]);
    area = GetKeyRect(UIPLAY_ID_PADAREA); /* as far beyond it on each side */
    CHECK_RECT(area, 600 - 75 - 76, 300 - 75 - 76, 151 + 152, 151 + 152);

    /* a button in the corner of the pad's square */
    CONTROLLAYOUT_Set(CONTROLLAYOUT_SKILL, CONTROLLAYOUT_MakePlace(CONTROLLAYOUT_SKILL, 600 - 70, 300 - 70, 60));
    UIPlay_ApplyLayout();
    CHECK_EQ(PressPlay(600 - 65, 300 - 65), nSkillKey);

    /* not beyond the edges, neither by moving nor by growing */
    OpenEditor();
    DragControl(ok, w + 300, -300);
    for (int i = 0; i < 20; i++)
        TOUCH(CONTROLSEDIT_ButtonPlusExe, 0);
    DragControl(GetUIRect(UIPLAY_ID_SWAP), w / 2, h + 500);
    TOUCH(CONTROLSEDIT_ButtonDoneExe, 0);
    LeaveMenu();
    CHECK_RECT(GetKeyRect(UIPLAY_ID_OK), w - 254, 0, 254, 256);
    CHECK_RECT(GetUIRect(UIPLAY_ID_SWAP), w / 2 - 37, h - 75, 75, 75);
    CheckOnScreen();

    /* a file that is damaged, cut or empty counts as none */
    CHECK(UTIL_ReadFile(CONTROLLAYOUT_FILE, &pFile, &nSize) && nSize <= (int)sizeof aFile);
    memcpy(aFile, pFile, (size_t)nSize);
    MEM_Free(pFile);
    for (int i = 0; i < nSize; i++) {
        aFile[i] ^= 0x10;
        WriteLayoutFile(aFile, nSize);
        aFile[i] ^= 0x10;
        CHECK_EQ(CONTROLLAYOUT_Load(), 0);
        CHECK(CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_OK) && CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_SWAP));
    }
    for (int i = 0; i < nSize; i += 7) {
        WriteLayoutFile(aFile, i);
        CHECK_EQ(CONTROLLAYOUT_Load(), 0);
        CHECK(CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_OK));
    }
    WriteLayoutFile(aFile, nSize);
    CHECK_EQ(CONTROLLAYOUT_Load(), 1);
    CHECK(!CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_OK));

    /* whole, but made on a much wider screen */
    CONTROLLAYOUT_Set(CONTROLLAYOUT_MENU, (CONTROLPLACE){0, 255, 30000, 30000, 0, 1});
    CONTROLLAYOUT_Set(CONTROLLAYOUT_SAVE, (CONTROLPLACE){CONTROLPLACE_RIGHT, 0, 30000, -5, 255, 0});
    CHECK(CONTROLLAYOUT_Save() && CONTROLLAYOUT_Load());
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MENU).nPercent, CONTROLPLACE_PERCENT_MAX);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_SAVE).nPercent, CONTROLPLACE_PERCENT_MIN);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MENU).nOpacity, CONTROLPLACE_OPACITY_MIN);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_SAVE).nOpacity, 100);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MENU).bHidden, 0); /* the way into the menu stays */
    CheckOnScreen();

    /* "Reset"; the back key saves */
    OpenEditor();
    TOUCH(CONTROLSEDIT_ButtonResetExe, 0);
    SendKey(0, KEYSET_nData[KEYSET_BACK][0]);
    KEY_usingInputCategory = 1;
    LeaveMenu();
    CheckUsualPlaces();
    CHECK_EQ(CONTROLLAYOUT_Load(), 1);
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++)
        CHECK(CONTROLLAYOUT_IsDefault(i));
    CHECK_EQ(PressPlayAt(skill), nSkillKey);
    CS_fsRemove(CONTROLLAYOUT_FILE, 1);
}

/* The file of 1.17.1 for a screen of 960x640: the first skill at 120 percent with its middle at
 * (400, 250), the pad at 60 percent at (600, 300) */
static const uint8_t s_aLayoutVersion1[] = {
    0x49, 0x34, 0x43, 0x4c, 0x01, 0x0b, 0x01, 0x3c, 0x1c, 0x01, 0xe1, 0x00, 0x03, 0x64, 0x03, 0x00,
    0x00, 0x00, 0x00, 0x78, 0x60, 0x01, 0xca, 0x00, 0x03, 0x64, 0x1d, 0x01, 0x07, 0x00, 0x03, 0x64,
    0xb9, 0x00, 0x07, 0x00, 0x03, 0x64, 0xac, 0x00, 0x61, 0x00, 0x03, 0x64, 0x68, 0x00, 0xa0, 0x00,
    0x03, 0x64, 0x0a, 0x00, 0xa3, 0x00, 0x03, 0x64, 0x03, 0x00, 0xfc, 0x00, 0x00, 0x64, 0x01, 0x00,
    0x9b, 0x00, 0x00, 0x64, 0x01, 0x00, 0xe8, 0x00, 0x6e, 0x5b, 0x76, 0x3a};

static void CheckOldLayoutFile(void)
{
    CONTROLPLACE place;

    WriteLayoutFile(s_aLayoutVersion1, sizeof s_aLayoutVersion1);
    for (int i = 0; i < 2; i++) { /* and again when this version has written it */
        CHECK_EQ(CONTROLLAYOUT_Load(), 1);
        place = CONTROLLAYOUT_Get(CONTROLLAYOUT_SKILL);
        CHECK(place.nEdge == 0 && place.nPercent == 120 && place.nX == 352 && place.nY == 202);
        place = CONTROLLAYOUT_Get(CONTROLLAYOUT_PAD);
        CHECK(place.nEdge == CONTROLPLACE_RIGHT && place.nPercent == 60 && place.nX == 284 && place.nY == 225);
        CHECK(CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_MAP) && CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_MENU));
        for (int k = 0; k < CONTROLLAYOUT_COUNT; k++) {
            CHECK_EQ(CONTROLLAYOUT_Get(k).nOpacity, 100);
            CHECK_EQ(CONTROLLAYOUT_Get(k).bHidden, CONTROLLAYOUT_CanHide(k) && k != CONTROLLAYOUT_MAP);
        }
        CHECK(CONTROLLAYOUT_Save());
    }
    CS_fsRemove(CONTROLLAYOUT_FILE, 1);
    CONTROLLAYOUT_Load();
    UIPlay_ApplyLayout();
}

/* A potion on a place of the bar: how many are left after that key */
static int UsePotion(int nPlace, int nCode)
{
    enum { POTION = 5 };
    CHAR *pHero = PLAYER_pActivePlayer;

    PLAYER_MakeShortcut(pHero);
    PLAYER_PutShortcut(pHero, nPlace, CHAR_SHORTCUT_ITEM, POTION);
    pHero->nLife = 1;
    CHECKTIME_nPotionTick = 0;
    CHAR_ProcessShortcut(pHero, nCode);
    PLAYER_RemoveShortcut(pHero, nPlace);
    return INVEN_GetItemCount(POTION);
}

/* More skill buttons, the small map, the opacity */
static void CheckMoreControls(void)
{
    const int nKey = CONTROLLAYOUT_GetExtraKey(0), nLast = CONTROLLAYOUT_GetExtraKey(CONTROLLAYOUT_EXTRA_COUNT - 1);
    const UIRECT map = GetUIRect(UIPLAY_ID_MINIMAP);
    const int nLife = PLAYER_pActivePlayer->nLife;
    ITEM *pPotion = ITEMSYSTEM_CreateItem(5);
    CHAR *pHero = PLAYER_pActivePlayer;
    UIRECT extra;
    const int w = SGL_GetScreenWidth(), h = SGL_GetScreenHeight();
    int nCount;

    /* as it always was: no more buttons, their keys do nothing */
    CHECK_RECT(map, 7, 7, UIPlay_nMiniMapRate * MAP_nW, UIPlay_nMiniMapRate * MAP_nH);
    CHECK_EQ(PressPlayAt(GetUIRect(UIPLAY_ID_EXTRA)), 0);
    CHECK_EQ(CHAR_ProcessShortcut(pHero, nKey), 0);

    /* the parry button makes room for the first one */
    CHECK_RECT(GetUIRect(UIPLAY_ID_PARRY), w - 272 - 80, h - 97 - 80, 80, 80);

    /* two more; the second one goes again; all buttons at 50 percent, the attack at 80 */
    OpenEditor();
    TOUCH(CONTROLSEDIT_ButtonAddExe, 0);
    TOUCH(CONTROLSEDIT_ButtonAddExe, 0);
    TOUCH(CONTROLSEDIT_ButtonRemoveExe, 0);
    for (int i = 0; i < 10; i++)
        TOUCH(CONTROLSEDIT_ButtonFainterExe, 0);
    DragControl(GetKeyRect(UIPLAY_ID_OK), SGL_GetScreenWidth() - 200, 400);
    for (int i = 0; i < 6; i++)
        TOUCH(CONTROLSEDIT_ButtonClearerExe, 0);
    /* the map: larger, to the lower edge, under the new button */
    DragControl(map, 480, 540);
    for (int i = 0; i < 20; i++)
        TOUCH(CONTROLSEDIT_ButtonPlusExe, 0);
    TOUCH(CONTROLSEDIT_ButtonDoneExe, 0);
    LeaveMenu();
    CHECK_EQ(CONTROLLAYOUT_Load(), 1);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_SKILL).nOpacity, 50);
    CHECK_RECT(GetUIRect(UIPLAY_ID_PARRY), w - 376 - 80, h - 187 - 80, 80, 80);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_EXTRA).nOpacity, 50);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_OK).nOpacity, 80);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MAP).nOpacity, 100);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MAP).nPercent, 200);
    CHECK_EQ(GetUIRect(UIPLAY_ID_MINIMAP).nW, 2 * map.nW);
    CHECK_EQ(GetUIRect(UIPLAY_ID_MAPNAME).nH, 2 * map.nH);
    CheckOnScreen();
    extra = GetUIRect(UIPLAY_ID_EXTRA);
    CHECK_EQ(PressPlayAt(extra), nKey);
    CHECK(ControlObject_GetActive(ControlObject_FindByID(InputLayer_GetUI(), UIPLAY_ID_EXTRA + 1)) !=
          CONTROL_ACTIVE_ON);

    /* it is the page that the first six do not show, whichever that is */
    CHECK(pPotion != NULL);
    ITEM_SetCount(pPotion, 9);
    CHECK(INVEN_SaveItem(pPotion));
    nCount = INVEN_GetItemCount(5);
    CHECK_EQ(UsePotion(6, nKey), nCount - 1);
    CHECK_EQ(UsePotion(0, nKey), nCount - 1);
    CHECK_EQ(UsePotion(6, KEYSET_nData[KEYSET_SHORTCUT][0]), nCount - 1);
    PLAYER_MakeShortcut(pHero);
    CHECK_EQ(CHAR_ProcessShortcut(pHero, nLast), 0);
    PLAYER_ScrollShortcut();
    PLAYER_PutShortcut(pHero, 0, CHAR_SHORTCUT_ITEM, 5);
    pHero->nLife = 1;
    CHECKTIME_nPotionTick = 0;
    CHECK_EQ(CHAR_ProcessShortcut(pHero, nKey), 1);
    CHECK_EQ(INVEN_GetItemCount(5), nCount - 2);
    PLAYER_RemoveShortcut(pHero, 0);
    PLAYER_MakeShortcut(pHero);
    pHero->nLife = nLife;

    /* no small map: the world map is in the menu; all six buttons */
    CHECK_EQ(GetExecute(ControlObject_FindByID(InputLayer_GetUI(), UIPLAY_ID_MAPNAME)) == UIPlay_CallWorldMap, 1);
    OpenEditor();
    TOUCH(CONTROLSEDIT_ButtonResetExe, 0);
    TOUCH(CONTROLSEDIT_ButtonRemoveExe, 0);
    for (int i = 0; i < 9; i++)
        TOUCH(CONTROLSEDIT_ButtonAddExe, 0);
    TOUCH(CONTROLSEDIT_ButtonDoneExe, 0);
    LeaveMenu();
    CHECK(ControlObject_GetActive(ControlObject_FindByID(InputLayer_GetUI(), UIPLAY_ID_MAPNAME)) != CONTROL_ACTIVE_ON);
    CHECK_EQ(CONTROLLAYOUT_Load(), 1);
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MAP).bHidden, 1);
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        const UIRECT a = GetUIRect(UIPLAY_ID_PARRY), b = CONTROLLAYOUT_GetRect(i, CONTROLLAYOUT_Get(i), 1);

        CHECK(i == CONTROLLAYOUT_PARRY || a.nX + a.nW <= b.nX || b.nX + b.nW <= a.nX || a.nY + a.nH <= b.nY ||
              b.nY + b.nH <= a.nY);
    }
    for (int i = 0; i < CONTROLLAYOUT_EXTRA_COUNT; i++)
        CHECK_EQ(PressPlayAt(GetUIRect(UIPLAY_ID_EXTRA + i)), CONTROLLAYOUT_GetExtraKey(i));
    for (int i = 0; i < UIPLAY_SKILL_COUNT; i++)
        CHECK_EQ(PressPlayAt(GetUIRect(UIPLAY_ID_SKILL + i)), KEYSET_nData[KEYSET_SHORTCUT + i][0]);
    UIPlay_CallMenu(NULL);
    Frame();
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_SYSTEM);
    Frame();
    TOUCH(SystemMenu_ButtonWorldMapExe, 0);
    Frame();
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_WORLDMAP);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    Frame();
    CHECK(!POPUPSTATE_Exist());

    /* and back */
    OpenEditor();
    TOUCH(CONTROLSEDIT_ButtonRemoveExe, 0);
    TOUCH(CONTROLSEDIT_ButtonDoneExe, 0);
    LeaveMenu();
    CHECK_EQ(CONTROLLAYOUT_Get(CONTROLLAYOUT_MAP).bHidden, 0);
    OpenEditor();
    TOUCH(CONTROLSEDIT_ButtonResetExe, 0);
    TOUCH(CONTROLSEDIT_ButtonDoneExe, 0);
    LeaveMenu();
    CheckUsualPlaces();
    CHECK_EQ(PressPlayAt(extra), 0);
    CHECK_RECT(GetUIRect(UIPLAY_ID_MINIMAP), 7, 7, map.nW, map.nH);
    CS_fsRemove(CONTROLLAYOUT_FILE, 1);
}

static int IsThere(int nButton)
{
    return ControlObject_GetActive(Find(UIOption_ButtonListExe, nButton)) == CONTROL_ACTIVE_ON;
}

/* The settings: every row turns round to where it was; the categories; the fairies in the menu */
static void CheckSettings(void)
{
    enum { SOUND, EFFECT, AUTO_SAVE, LANGUAGE, FONT = 5 };
    static const int s_aTabOf[UIOPTION_BUTTON_NOTES / 2 + 1] = { 0, 1, 0, 0, 1, 1, 0, 2 };
    const APPENV old = g_sEnv;
    const int nFont = APPINFO_GetFont();
    int nFonts = 0;
    UIRECT rect;

    KEY_usingInputCategory = 1;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_OPTION_MMENU);
    Frame();
    /* every row is in one category, and inside the panel */
    for (int nTab = 0; nTab < UIOPTION_TAB_COUNT; nTab++) {
        TOUCH(UIOption_ButtonTabExe, nTab);
        for (int i = 0; i <= UIOPTION_BUTTON_NOTES / 2; i++)
            CHECK_EQ(IsThere(2 * i + 1), s_aTabOf[i] == nTab);
    }
    for (int i = SOUND; i <= AUTO_SAVE; i++) {
        TOUCH(UIOption_ButtonTabExe, s_aTabOf[i]);
        TOUCH(UIOption_ButtonListExe, 2 * i + 1);
        CHECK(memcmp(&g_sEnv, &old, sizeof old) != 0);
        TOUCH(UIOption_ButtonListExe, 2 * i + 1);
        CHECK(memcmp(&g_sEnv, &old, sizeof old) == 0);
    }
    TOUCH(UIOption_ButtonTabExe, s_aTabOf[LANGUAGE]);
    for (int k = 0; k < LANGUAGE_COUNT; k++)
        TOUCH(UIOption_ButtonListExe, 2 * LANGUAGE + 1);
    TOUCH(UIOption_ButtonListExe, 2 * LANGUAGE);
    TOUCH(UIOption_ButtonListExe, 2 * LANGUAGE + 1);
    TOUCH(UIOption_ButtonTabExe, s_aTabOf[FONT]);
    do {
        TOUCH(UIOption_ButtonListExe, 2 * FONT + 1);
        Frame();
        nFonts++;
    } while (APPINFO_GetFont() != nFont && nFonts < 5);
    CHECK(nFonts >= 1 && nFonts <= APPENV_FONT_COUNT);
    printf("%d fonts\n", nFonts);
    TOUCH(UIOption_ButtonTabExe, s_aTabOf[UIOPTION_BUTTON_CONTROLS / 2]);
    rect = ControlObject_GetAbsoluteRect(Find(UIOption_ButtonListExe, UIOPTION_BUTTON_CONTROLS));
    CHECK(rect.nY + rect.nH <= (SGL_GetScreenHeight() + UIOPTION_HEIGHT) / 2);

    /* the patch notes */
    TOUCH(UIOption_ButtonTabExe, 2);
    TOUCH(UIOption_ButtonListExe, UIOPTION_BUTTON_NOTES);
    CHECK(PATCHNOTES_IsOpen() && !PATCHNOTES_IsOffer());
    Frame();
    SendKey(1, KEYSET_nData[KEYSET_BACK][0]);
    CHECK(!PATCHNOTES_IsOpen() && POPUPSTATE_Exist());
    KEY_usingInputCategory = 1;
    /* a version to install opens them by itself, once */
    plat_set_update_offer("Version 9.9", "You have version 1.\n\n- One.\n- Two.");
    Frame();
    CHECK(PATCHNOTES_IsOffer());
    TOUCH(PATCHNOTES_ButtonUpdateExe, 0);
    Frame();
    CHECK(!PATCHNOTES_IsOpen());
    /* with the keys: from the tabs (a row is under the cursor, up leads there) to the first one, down
     * to the sound, changed by right and by OK; at the end the controls, only when OK is let go */
    KEY_usingInputCategory = 0;
    SendKey(1, KEYSET_nData[KEYSET_UP][0]);
    SendKey(1, KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK(IsThere(2 * SOUND + 1));
    SendKey(1, KEYSET_nData[KEYSET_DOWN][0]);
    SendKey(1, KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK(memcmp(&g_sEnv, &old, sizeof old) != 0);
    SendKey(1, KEYSET_nData[KEYSET_OK][0]);
    CHECK(memcmp(&g_sEnv, &old, sizeof old) != 0);
    SendKey(0, KEYSET_nData[KEYSET_OK][0]);
    CHECK(memcmp(&g_sEnv, &old, sizeof old) == 0);
    for (int i = 0; i < 3; i++)
        SendKey(1, KEYSET_nData[KEYSET_DOWN][0]);
    SendKey(1, KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK(!CONTROLSEDIT_IsOpen());
    SendKey(1, KEYSET_nData[KEYSET_OK][0]);
    SendKey(0, KEYSET_nData[KEYSET_OK][0]);
    CHECK(CONTROLSEDIT_IsOpen());
    SendKey(0, KEYSET_nData[KEYSET_OK][0]);
    CHECK(!CONTROLSEDIT_IsOpen());
    KEY_usingInputCategory = 1;
    LeaveMenu();

    UIPlay_CallMenu(NULL);
    Frame();
    TOUCH(UIGameMenu_ButtonMenuExe, GAMEMENU_SYSTEM);
    Frame();
    TOUCH(SystemMenu_ButtonFairyExe, 0);
    Frame();
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_FAIRIES);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    Frame();
    TOUCH(SystemMenu_ButtonBackExe, 0);
    Frame();
    CHECK(!POPUPSTATE_Exist());
}

/* ---- running ----------------------------------------------------------------------------- */

static void CheckLifeBar(void)
{
    CHECK(LIFEBAR_GetFill(0, 100, 192) == 0 && LIFEBAR_GetFill(-5, 100, 192) == 0);
    CHECK(LIFEBAR_GetFill(1, 5000, 192) > 0); /* alive: something is left */
    CHECK(LIFEBAR_GetFill(50, 100, 192) == 96);
    CHECK(LIFEBAR_GetFill(4999, 5000, 192) < 192);
    CHECK(LIFEBAR_GetFill(100, 100, 192) == 192 && LIFEBAR_GetFill(120, 100, 192) == 192);
    CHECK(LIFEBAR_GetFill(5, 0, 192) == 0);
}

static int Scene_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    if (!StartGame(w, h))
        return -1;
    CheckTables();
    CheckLifeBar();
    CheckMessages();
    CheckControlLayout();
    CheckOldLayoutFile();
    CheckMoreControls();
    CheckSettings();
    KEY_usingInputCategory = 1;
    UIPlay_CallMenu(NULL);
    Frame();
    CHECK(POPUPSTATE_Exist());
    CheckTabs();
    CheckEquipment();
    CheckStats();
    CheckNewNameAndLook();
    CheckMercenaryHeads();
    CheckSkills();
    CheckSkillReset();
    CheckSkillPages();
    CheckThreeFingers(UIEquip_ButtonEquipExe, 3);
    CheckThreeFingers(UIEquip_ButtonEquipExe, 372);
    CheckThreeFingers(UIEquip_ButtonDestroyExe, 372);
    for (int nFingers = 1; nFingers <= 3; nFingers++)
        CheckNoCopies(nFingers, nFingers, nFingers != 2);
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
