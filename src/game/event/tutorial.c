/* tutorial.c - see tutorial.h. */
#define _POSIX_C_SOURCE 200809L /* strtok_r */
#include "game/event/tutorial.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/player.h"
#include "game/core/hubsave.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/imgsys.h"
#include "game/draw/map_draw.h"
#include "game/draw/spr_draw.h"
#include "game/event/event_extern.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/memorytext.h"
#include "game/ui/textctrl.h"
#include "platform/cs/cs.h"

#define QUEUE_COUNT ((int)(sizeof pretutorialstate / sizeof pretutorialstate[0]))

#define IMAGE_ICONS  0x11
#define LOC_HINT     0x10
#define IMAGE_SKILL  0x16
#define LOC_SKILL_ON 0x11
#define FRAME_FOCUS  0xf5 /* of the sprite pack 8 */

#define ITEM_POTION     5
#define SHORTCUTS_SHOWN 6
#define LEVEL_BEGINNER  0x10 /* below: the lesson that goes on is kept as well */

#define FILE_VERSION   2
#define FILE_SLOTS     SAVE_SLOT_COUNT
#define FILE_NAME_SIZE 256
#define FILE_KEY_SIZE  0x80
#define FILE_DATA_SIZE 256
#define FLAG_COUNT     6

int64_t tutorialstate = TUTORIAL_NONE;
int64_t pretutorialstate[5];
uint8_t tutorialdraw;
uint8_t tutorialpotion;
uint8_t tutorialhpotioncheck;
int64_t tutorialsaveslot;
int64_t tutorial_tempX;
int64_t tutorial_tempY;
uint8_t t_hpsaveinfo;
uint8_t t_levelupsaveinfo;
uint8_t t_inappitemsaveinfo;
uint8_t t_barricadesaveinfo;
uint8_t t_dealersaveinfo;
uint8_t t_inappmarketinfo;
uint8_t t_inappitemcheck;
uint8_t t_inappmarketcheck;
uint8_t t_barricadecheck;
uint8_t t_dealercheck;

static uint8_t *const s_apFlag[FLAG_COUNT] = { /* in the order of the file */
    &t_hpsaveinfo, &t_levelupsaveinfo, &t_inappitemsaveinfo, &t_barricadesaveinfo, &t_dealersaveinfo,
    &t_inappmarketinfo
};

/* ---- the queue ----------------------------------------------------------------------- */

/* All of it was unrolled in the original; names invented */
static void tutorial_ClearQueue(void)
{
    for (int i = 0; i < QUEUE_COUNT; i++)
        pretutorialstate[i] = TUTORIAL_NONE;
}

static void tutorial_RemoveAt(int nIndex)
{
    for (int i = nIndex; i < QUEUE_COUNT - 1; i++)
        pretutorialstate[i] = pretutorialstate[i + 1];
    pretutorialstate[QUEUE_COUNT - 1] = TUTORIAL_NONE;
}

/* 0x00228b28 size 284 */
void TutorialInit(void)
{
    tutorial_ClearQueue();
    tutorialstate = TUTORIAL_NONE;
    tutorialpotion = 0;
    t_inappitemcheck = 0;
    t_barricadecheck = 0;
    t_dealercheck = 0;
    t_inappmarketinfo = 0;
    t_inappmarketcheck = 0;
    if (!Tutorialcheckload()) {
        for (int i = 0; i < FLAG_COUNT - 1; i++)
            *s_apFlag[i] = 0;
    }
    tutorialdraw = 1;
    /* PORT: offline, TUTORIAL_2 while the lesson about the shop was not done */
    tutorialstate = Tutorialgetstate();
}

/* 0x00228c44 size 176 */
void TutorialStart(void)
{
    tutorialstate = TUTORIAL_MOVE;
    tutorialdraw = 1;
    for (int i = 0; i < FLAG_COUNT; i++)
        *s_apFlag[i] = 0;
    t_inappitemcheck = 0;
    t_inappmarketcheck = 1;
    t_barricadecheck = 0;
    t_dealercheck = 0;
    tutorial_ClearQueue();
}

/* 0x00229fdc size 128: only the later lessons, each once; a full queue loses its
 * last one */
void Tutorialaddstate(int64_t nState)
{
    if (nState <= TUTORIAL_5 || nState == TUTORIAL_NONE)
        return;
    for (int i = 0; i < QUEUE_COUNT; i++) {
        if (pretutorialstate[i] == nState)
            return;
    }
    for (int i = QUEUE_COUNT - 1; i > 0; i--)
        pretutorialstate[i] = pretutorialstate[i - 1];
    pretutorialstate[0] = nState;
}

/* 0x0022a05c size 64. PORT: offline, an empty queue brought TUTORIAL_2, the lesson
 * about the shop, until it was done */
int64_t Tutorialgetstate(void)
{
    const int64_t nState = pretutorialstate[0];

    tutorial_RemoveAt(0);
    return nState;
}

/* PORT: offline, after the lesson about saving came the one about the shop. On
 * the first map the one about the gate followed it. */
int64_t TutorialGetStateAfterSave(void)
{
    return t_inappmarketcheck && MAP_nID == 0 ? TUTORIAL_3 : Tutorialgetstate();
}

/* 0x0022a09c size 184 */
void TutorialDelstate(int64_t nState)
{
    for (int i = 0; i < QUEUE_COUNT; i++) {
        if (pretutorialstate[i] == nState) {
            tutorial_RemoveAt(i);
            return;
        }
    }
}

/* 0x0022a22c size 200 */
int Tutorialpotioncheck(void)
{
    for (int i = 0; i < SHORTCUTS_SHOWN; i++) {
        const PLAYERSHORTCUT *pShortcut = &PLAYER_ShortcutBar[PLAYER_nShortcutIndex + i];

        /* does not ask for the type (sic) */
        if (pShortcut->nID == ITEM_POTION && pShortcut->u.nCount != 0)
            return 1;
    }
    return 0;
}

/* ---- the texts ------------------------------------------------------------------------------- */

/* The TEXTDATABASE row of a lesson, 0 none (inlined, names invented) */
static int tutorial_GetPlayText(void)
{
    if (tutorialstate >= TUTORIAL_MOVE && tutorialstate <= TUTORIAL_LEVELUP)
        return 0xae + (int)tutorialstate;
    switch (tutorialstate) {
    case TUTORIAL_INAPP_ITEM:
        return 0xb6;
    case TUTORIAL_BARRICADE:
        return 0xb7;
    case TUTORIAL_DEALER:
        return 0xb8;
    default:
        return 0;
    }
}

static int tutorial_GetMenuText(void)
{
    switch (tutorialstate) {
    case TUTORIAL_LEVELUP_8:
        return 0xb9;
    case TUTORIAL_LEVELUP_9:
        return 0xba;
    case TUTORIAL_INAPP_11:
        return 0xbb;
    case TUTORIAL_INAPP_12:
        return 0xbc;
    default:
        return 0;
    }
}

/* A strip with the text, its upper edge at y (inlined, name invented) */
static void tutorial_DrawText(int nText, int nWidth, int y)
{
    static X_TEXTCTRL s_Text; /* on the stack in the original */
    const GRPX_ZOOM   zoom = GRPX_SetZoom(GRPX_ZOOM_NONE); /* PORT: drawn while a button is */
    const int         nOpacity = GRPX_SetOpacity(100);

    X_TEXTCTRL_InitTextControl(&s_Text);
    X_TEXTCTRL_SetTextControl(&s_Text, nText == 0 ? "" : MEMORYTEXT_GetText(TEXTDATABASE_GET(nText)->nText), nWidth,
                              0, 1, 0xffffffffu);
    GRPX_FillRectRGBAlpha(0x50, y, SGL_GetScreenWidth() - 0xa0, s_Text.nHeight + 0x14, 0, 0, 0, 0x3c);
    MENU_DrawLoc(IMAGE_ICONS, LOC_HINT, 0x4b, y - 10 + s_Text.nHeight / 2, GRPX_ALIGN_LEFT, 2);
    X_TEXTCTRL_DrawTextControl(&s_Text, 0x6e, y + 10);
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    GRPX_SetZoom(zoom);
    GRPX_SetOpacity(nOpacity);
}

/* 0x00228d78 size 664 */
int TutorialDescription(void)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nText = tutorial_GetPlayText();

    if (INSTANTMSGSYSTEM_nTipCount > 0 || (nText == 0 && tutorialstate != TUTORIAL_NONE))
        return 0;
    /* TUTORIAL_NONE gets an empty strip (sic) */
    tutorial_DrawText(nText, nWidth - ((float)nWidth / (float)SGL_GetScreenHeight() <= 1.85f ? 200 : 250), 0x98);
    return 1;
}

/* 0x00229010 size 444 */
void TutorialMenuDescription(void)
{
    const int nText = tutorial_GetMenuText();

    if (nText == 0 && tutorialstate != TUTORIAL_NONE)
        return;
    tutorial_DrawText(nText, SGL_GetScreenWidth() - 200, CalcResolutionHeight() + 0x5a);
}

/* 0x002291cc size 176 */
void TutorialSkillButtonDraw(int x, int y)
{
    if (INSTANTMSGSYSTEM_nTipCount > 0)
        return;
    TutorialDescription();
    if (g_nGlobalFrame % 10 < 4)
        MENU_DrawLoc(IMAGE_SKILL, LOC_SKILL_ON, x, y, GRPX_ALIGN_CENTER, 2);
}

/* 0x0022927c size 224 */
void TutorialDrawFocusing(int64_t nTarget)
{
    if ((nTarget == 1 && g_nGlobalFrame % 10 < 4) || nTarget == 0) {
        GRP_AddFilter(5);
        SPR_Draw(SNASYS_GetSprite(8, FRAME_FOCUS), MAP_nDisplayBX + (int)tutorial_tempX - MAP_nDisplayBTX * 16,
                 MAP_nDisplayBY + (int)tutorial_tempY - MAP_nDisplayBTY * 16);
        GRP_RemoveFilter();
    }
}

/* ---- the file --------------------------------------------------------------------------------------- */

/* Key and folder of the files; 0: no folder (inlined, name invented) */
static int tutorial_GetFolder(char szKey[FILE_KEY_SIZE], char szFolder[FILE_KEY_SIZE + 1])
{
    snprintf(szKey, FILE_KEY_SIZE, "%s", HubSave_LoadKey() ? HubSave_GetKey() : "394572");
    memset(szFolder, 0, FILE_KEY_SIZE + 1);
    if (!HubSave_GetFolderName(szKey, szFolder, FILE_KEY_SIZE))
        return 0;
    strcat(szFolder, "A");
    return 1;
}

static void tutorial_GetFileName(char szName[FILE_NAME_SIZE], const char *szFolder, int64_t nSlot)
{
    snprintf(szName, FILE_NAME_SIZE, "%s/thpcheckslot%d.dat", szFolder, (int)nSlot + 1);
}

/* What the file will hold (inlined, name invented) */
static void tutorial_MakeData(char szData[FILE_DATA_SIZE])
{
    char szFlag[FLAG_COUNT + 1];
    int64_t anState[5];
    /* the lesson that goes on comes first, except those before the potion */
    const int bCurrent = (PLAYER_pMainPlayer == NULL || PLAYER_pMainPlayer->nLevel < LEVEL_BEGINNER) &&
                         tutorialstate >= TUTORIAL_POTION && tutorialstate < TUTORIAL_NONE;

    for (int i = 0; i < FLAG_COUNT; i++)
        szFlag[i] = *s_apFlag[i] ? '1' : '0';
    szFlag[FLAG_COUNT] = '\0';
    for (int i = 0; i < QUEUE_COUNT; i++)
        anState[i] = !bCurrent ? pretutorialstate[i] : i == 0 ? tutorialstate : pretutorialstate[i - 1];
    snprintf(szData, FILE_DATA_SIZE, "%d|%s|%d|%d|%d|%d|%d|END|", FILE_VERSION, szFlag, (int)anState[0],
             (int)anState[1], (int)anState[2], (int)anState[3], (int)anState[4]);
}

/* 0x0022a154 size 216 */
int64_t Tutorialbufsize(void)
{
    char szText[FILE_DATA_SIZE];
    int nLength = snprintf(szText, sizeof szText, "%d", FILE_VERSION);

    nLength += snprintf(szText, sizeof szText, "|%ld|%ld|%ld|%ld|%ld|", (long)pretutorialstate[0],
                        (long)pretutorialstate[1], (long)pretutorialstate[2], (long)pretutorialstate[3],
                        (long)pretutorialstate[4]);
    return nLength + 12;
}

/* 0x0022935c size 556 */
int Tutorialchecksave(void)
{
    char szData[FILE_DATA_SIZE];

    tutorial_MakeData(szData);
    return Tutorialdatasave(szData);
}

/* The next field of the file as a number (inlined, name invented) */
static int tutorial_ReadNumber(char **ppNext, int nDefault)
{
    const char *szField = strtok_r(NULL, "|", ppNext);

    return szField == NULL ? nDefault : atoi(szField);
}

/* 0x0022988c size 560. PORT: the original does not expect a damaged file. */
int Tutorialcheckload(void)
{
    char *szData, *pNext, *szField;
    int nVersion;

    if (!Tutorialdataload(&szData))
        return 0;
    szField = strtok_r(szData, "|", &pNext);
    nVersion = szField == NULL ? 0 : atoi(szField);
    if (nVersion < 1 || nVersion > 0x200) {
        free(szData);
        return 0;
    }
    szField = strtok_r(NULL, "|", &pNext);
    for (int i = 0; i < (nVersion > 1 ? FLAG_COUNT : FLAG_COUNT - 1); i++)
        *s_apFlag[i] = szField != NULL && strlen(szField) > (size_t)i && szField[i] == '1';
    for (int i = 0; i < QUEUE_COUNT; i++)
        pretutorialstate[i] = tutorial_ReadNumber(&pNext, TUTORIAL_NONE);
    free(szData);
    return 1;
}

/* 0x002296c4 size 456 */
int Tutorialdatasave(const char *szData)
{
    char szKey[FILE_KEY_SIZE], szFolder[FILE_KEY_SIZE + 1], szName[FILE_NAME_SIZE];
    uint8_t aData[FILE_DATA_SIZE]; /* the saving encrypts it in place */
    const size_t nSize = strlen(szData);

    if (nSize >= sizeof aData || !tutorial_GetFolder(szKey, szFolder))
        return 0;
    if (CS_fsIsExist(szFolder, 1) != 0 && !HubSave_MakeFolder(szFolder))
        return 0;
    if (tutorialsaveslot < 0 || tutorialsaveslot >= FILE_SLOTS)
        return 0;
    memset(aData, 0, sizeof aData);
    memcpy(aData, szData, nSize);
    tutorial_GetFileName(szName, szFolder, tutorialsaveslot);
    return SAVE_SaveDataAsNameAndKey(szName, aData, (int)nSize, szKey);
}

/* 0x00229abc size 476 */
int Tutorialdataload(char **pszData)
{
    char szKey[FILE_KEY_SIZE], szFolder[FILE_KEY_SIZE + 1], szName[FILE_NAME_SIZE];
    uint8_t *pData = NULL;
    int nSize = 0;
    int bOk;

    if (!tutorial_GetFolder(szKey, szFolder) || tutorialsaveslot < 0 || tutorialsaveslot >= FILE_SLOTS)
        return 0;
    tutorial_GetFileName(szName, szFolder, tutorialsaveslot);
    if (CS_fsIsExist(szName, 1) != 0)
        return 0;
    bOk = SAVE_LoadDataAsNameAndKey(szName, &pData, &nSize, szKey);
    if (bOk) {
        *pszData = calloc((size_t)nSize + 1, 1);
        bOk = *pszData != NULL;
        if (bOk)
            memcpy(*pszData, pData, (size_t)nSize);
    }
    if (pData != NULL)
        MEM_Free(pData);
    return bOk;
}

/* 0x00229d34 size 596 */
void TutorialAllfiledelete(void)
{
    char szKey[FILE_KEY_SIZE], szFolder[FILE_KEY_SIZE + 1], szName[FILE_NAME_SIZE];

    if (!tutorial_GetFolder(szKey, szFolder))
        return;
    for (int i = 0; i < FILE_SLOTS; i++) {
        tutorial_GetFileName(szName, szFolder, i);
        if (CS_fsIsExist(szName, 1) == 0)
            CS_fsRemove(szName, 1);
    }
}

/* 0x00228cf4 size 132 : a loaded hero of level 16 and up has no more lessons */
void T_Mainplayerset(void)
{
    if (PLAYER_pMainPlayer == NULL || PLAYER_pMainPlayer->nLevel < 16)
        return;
    t_hpsaveinfo = 1;
    t_levelupsaveinfo = 1;
    t_inappitemsaveinfo = 1;
    t_barricadesaveinfo = 1;
    t_dealersaveinfo = 1;
    tutorialdraw = 0;
    for (int i = 0; i < QUEUE_COUNT; i++)
        pretutorialstate[i] = TUTORIAL_NONE;
}
