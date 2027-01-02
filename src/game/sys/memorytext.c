/* MEMORYTEXT: the text tables (current language, _E common, _Def default). */
#include "game/sys/memorytext.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/element.h"
#include "game/item/armortrait.h"
#include "game/core/exceldata.h"
#include "game/event/trial.h"
#include "game/sys/heroname.h"

static uint8_t *MEMORYTEXT_pData; /* 0x3012e0 */
static uint16_t MEMORYTEXT_nRecordCount;
static uint8_t *MEMORYTEXT_pData_E; /* 0x3012f0 */
static uint16_t MEMORYTEXT_nRecordCount_E;
static uint8_t *MEMORYTEXT_pData_Def; /* 0x301300 */
static uint16_t MEMORYTEXT_nRecordCount_Def;

/* ---- PORT: offline ------------------------------------------------------------------
 * Three texts also speak of what is not there any more. Each is made shorter in
 * place, in the same way in every language. */

#define TEXT_HUD_BUTTONS 35309 /* the help: "save, the shop, the menu" */
#define TEXT_DELETE_SLOT 35329 /* a question, then a word about bought items */
#define TEXT_SLOT_INFO   35487 /* three lines, the last about the data backup */
#define LINE_BREAK       "&N"

/* The first of the separators in the text; its length goes to *pnLength */
static char *memorytext_Find(char *szText, const char *const *pszSeparator, size_t *pnLength)
{
    char *pFirst = NULL;

    for (; *pszSeparator != NULL; pszSeparator++) {
        char *pFound = strstr(szText, *pszSeparator);

        if (pFound != NULL && (pFirst == NULL || pFound < pFirst)) {
            pFirst = pFound;
            *pnLength = strlen(*pszSeparator);
        }
    }
    return pFirst;
}

static void memorytext_RemoveOnline(void)
{
    static const char *const aszComma[] = { ",", "\xe3\x80\x81", "\xef\xbc\x8c", NULL }; /* U+3001, U+FF0C */
    static const char *const aszQuestion[] = { "?", "\xef\xbc\x9f", NULL };                /* U+FF1F */
    char *pText, *pFirst, *pSecond;
    size_t nLength;

    if (MEMORYTEXT_nRecordCount <= TEXT_SLOT_INFO)
        return;
    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, TEXT_HUD_BUTTONS);
    pFirst = memorytext_Find(pText, aszComma, &nLength);
    pSecond = pFirst == NULL ? NULL : memorytext_Find(pFirst + nLength, aszComma, &nLength);
    if (pSecond != NULL)
        memmove(pFirst, pSecond, strlen(pSecond) + 1);

    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, TEXT_DELETE_SLOT);
    pFirst = memorytext_Find(pText, aszQuestion, &nLength);
    if (pFirst != NULL)
        pFirst[nLength] = '\0';

    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, TEXT_SLOT_INFO);
    pFirst = strstr(pText, LINE_BREAK);
    pSecond = pFirst == NULL ? NULL : strstr(pFirst + strlen(LINE_BREAK), LINE_BREAK);
    if (pSecond != NULL)
        *pSecond = '\0';
}

/* ---- PORT: skill points go to level 8 ---------------------------------------------------
 * The English help and the skill book say that they stop at 4. Shorter words in place. */

#define TEXT_HELP_SKILLS 35560
#define TEXT_SKILL_BOOK  35688

static void memorytext_Shorten(int nTextID, const char *szOld, const char *szNew)
{
    char *pText, *pFound;

    if (nTextID >= MEMORYTEXT_nRecordCount)
        return;
    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, nTextID);
    pFound = strstr(pText, szOld);
    if (pFound == NULL || strlen(szNew) > strlen(szOld))
        return;
    memcpy(pFound, szNew, strlen(szNew));
    memmove(pFound + strlen(szNew), pFound + strlen(szOld), strlen(pFound + strlen(szOld)) + 1);
}

static void memorytext_RaiseSkillLevel(void)
{
    memorytext_Shorten(TEXT_HELP_SKILLS,
                       "Maximum level of skill that can be learned with skill point is 4 (certain skills are 3) and "
                       "you need skill book to enhance further.",
                       "Skill points raise every skill up to level 8.");
    for (int i = 0; i < 2; i++)
        memorytext_Shorten(i == 0 ? TEXT_HELP_SKILLS : TEXT_SKILL_BOOK,
                           "Only can be used on maximum leveled skills, and enhance skills below level 8",
                           "For skills from level 4, some from level 3, up to level 8");
    memorytext_Shorten(TEXT_HELP_SKILLS, "has learned maximum level skill", "has the skill at that level");
}

/* ---- PORT: the player's name for the hero -------------------------------------------------
 * The texts with the hero's name, once more with the name of the player: one block of
 * memory that begins with a pointer for each text, NULL where the original is right. Behind
 * these is one more: the block of the name before, as pointers to it may still be around. */

static char **s_ppNamed;
static char **s_ppNamedBefore;
#define NAMED_BEFORE_MAX 8 /* each takes about 250 KB, not of the game's pool */

static const char *memorytext_GetOriginal(int nTextID)
{
    return EXCELDATA_GetMemoryText(MEMORYTEXT_pData, nTextID);
}

static char **memorytext_CreateNamed(const char *szName)
{
    const size_t nPointers = (MEMORYTEXT_nRecordCount + 1) * sizeof(char *);
    size_t nSize = nPointers;
    char **ppNamed;
    char *p;

    if (szName[0] == '\0' || MEMORYTEXT_nRecordCount == 0)
        return NULL;
    for (int i = 0; i < MEMORYTEXT_nRecordCount; i++)
        if (HERONAME_IsIn(memorytext_GetOriginal(i)))
            nSize += HERONAME_Replace(NULL, 0, memorytext_GetOriginal(i), szName);
    ppNamed = malloc(nSize);
    if (ppNamed == NULL)
        return NULL;
    memset(ppNamed, 0, nPointers);
    p = (char *)ppNamed + nPointers;
    for (int i = 0; i < MEMORYTEXT_nRecordCount; i++) {
        if (HERONAME_IsIn(memorytext_GetOriginal(i))) {
            ppNamed[i] = p;
            p += HERONAME_Replace(p, nSize - (size_t)(p - (char *)ppNamed), memorytext_GetOriginal(i), szName);
        }
    }
    return ppNamed;
}

/* With those of the names before it */
static void memorytext_FreeNamed(char ***pppNamed)
{
    while (*pppNamed != NULL) {
        char **ppNamed = *pppNamed;

        *pppNamed = (char **)(void *)ppNamed[MEMORYTEXT_nRecordCount];
        free(ppNamed);
    }
}

void MEMORYTEXT_ApplyHeroName(int bKeep)
{
    char **ppLast;

    if (!bKeep)
        memorytext_FreeNamed(&s_ppNamedBefore);
    if (s_ppNamed != NULL) {
        s_ppNamed[MEMORYTEXT_nRecordCount] = (char *)(void *)s_ppNamedBefore;
        s_ppNamedBefore = s_ppNamed;
    }
    ppLast = s_ppNamedBefore;
    for (int i = 1; ppLast != NULL && i < NAMED_BEFORE_MAX; i++)
        ppLast = (char **)(void *)ppLast[MEMORYTEXT_nRecordCount];
    if (ppLast != NULL) {
        char **ppRest = (char **)(void *)ppLast[MEMORYTEXT_nRecordCount];

        ppLast[MEMORYTEXT_nRecordCount] = NULL;
        memorytext_FreeNamed(&ppRest);
    }
    s_ppNamed = memorytext_CreateNamed(HERONAME_Get());
}

/* ---- PORT: texts of ours --------------------------------------------------------------------- */

static const char *memorytext_GetExtra(int nTextID)
{
    static const char *const aszText[MEMORYTEXT_EXTRA_END - MEMORYTEXT_LIGHT_NAME] = {
        "A Light in the Grass",
        "Defeat $R8 slimes$B of any kind and return to $SBusybody Luna$B. Slimes live in $RHanun Forest$B and in "
        "$RHakan Desert$B.",
        "Psst! I am $SLuna$B, and this is brand new gossip! &NThere is a little $Sblue light$B flying in the grass "
        "outside, but it hides because of all the slimes. &NCan you defeat $R8 slimes$B? Any slime will do!",
        "You did it! And look, it came out of the grass and followed you all the way here. &NIt is a $Sfairy$B! "
        "It seems to like you better than me, so take good care of it. Hohoho, just wait until everybody hears "
        "about this!",
        "Materials Dealer",
        "Crafting Materials",
        "Mithril, leather, magic cloth! I dig it, I skin it, I weave it. Take it to a $SFusion Machine$B and make "
        "something of it. I have $Srecipes$B, too.",
        "Portal Scroll",
        "Takes the party to a village where you have already been.",
        "Movement speed while hidden:",
        "Nerissa the Elementalist",
        "You smell of dust and small victories. &NCome back at $Rlevel 55$B. The elements would only laugh at you now.",
        "Each weapon can hold $Sone element$B, and there are $Sthirteen$B of them. &NClear the $Strial$B of an element, "
        "bring what you find to the $SFusion Machine$B, and spend what you learned on its $Stalents$B. &NYou have "
        "$R3 minutes$B to beat each boss. If they run out, $RI come for you myself$B. &N$RNo potion works in there.$B Look "
        "for the red gems that the monsters leave.",
        "Is it too much for you? I can take you back. You keep everything that you have found.",
        "Elements and talents",
        "Leave the trial",
        "Trained by the Elements",
        "Clear all $R10 waves$B of $Sany trial$B, then put $Sits element$B into a weapon at the $SFusion Machine$B "
        "(Chaos). It takes 15 of what its monsters drop and 1 Blank Rune. Return to $SNerissa the Elementalist$B.",
        "No, I am not the merchant. She wears purple and sells things. I wear black and teach. &NYou have come far "
        "with plain steel, but what waits for you ahead will not fear it. &NChoose a $Strial$B, defeat the $Rboss of "
        "its tenth wave$B, and make your first $Sweapon with an element$B. Which one will it be?",
        "Look at that blade. It breathes! &NEach trial that you clear teaches you something new about its element, and "
        "each one is harder than the last. In $RMist Village$B you can come to me as often as you like.",
        "Weapon with an element",
        "Blank Rune",
        "It takes any element and holds it in a weapon. Found in the last chest of a trial.",
        "Health Gem",
        "", /* TRIAL_GetWayText */
        "a20*", /* for each level of the weapon; Chaos takes 700 */
    };

    if (nTextID == MEMORYTEXT_TRIAL_WAY)
        return TRIAL_GetWayText();
    if (nTextID >= MEMORYTEXT_ARMOR)
        return ARMORTRAIT_GetText(nTextID - MEMORYTEXT_ARMOR);
    if (nTextID >= MEMORYTEXT_ELEMENTS)
        return ELEMENT_GetText(nTextID - MEMORYTEXT_ELEMENTS);
    return nTextID >= MEMORYTEXT_LIGHT_NAME && nTextID < MEMORYTEXT_EXTRA_END ? aszText[nTextID - MEMORYTEXT_LIGHT_NAME]
                                                                              : NULL;
}

/* 0x1cb120 size 20 */
void MEMORYTEXT_Create(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData, &MEMORYTEXT_nRecordCount);
    memorytext_RemoveOnline(); /* PORT: offline */
    memorytext_RaiseSkillLevel(); /* PORT */
    MEMORYTEXT_ApplyHeroName(0); /* PORT */
}

/* 0x1cb134 size 20 */
void MEMORYTEXT_Destroy(void)
{
    memorytext_FreeNamed(&s_ppNamed); /* PORT */
    memorytext_FreeNamed(&s_ppNamedBefore);
    EXCELDATA_FreeMemoryText(&MEMORYTEXT_pData, &MEMORYTEXT_nRecordCount);
}

/* 0x1cb148 size 48 */
const char *MEMORYTEXT_GetText(int nTextID)
{
    if (nTextID < MEMORYTEXT_nRecordCount && nTextID >= 0 && s_ppNamed != NULL && s_ppNamed[nTextID] != NULL)
        return s_ppNamed[nTextID]; /* PORT */
    if (nTextID < MEMORYTEXT_nRecordCount)
        return EXCELDATA_GetMemoryText(MEMORYTEXT_pData, nTextID);
    return memorytext_GetExtra(nTextID); /* PORT: NULL in the original */
}

/* 0x1cb178 size 20 */
void MEMORYTEXT_Create_E(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData_E, &MEMORYTEXT_nRecordCount_E);
}

/* 0x1cb18c size 20 */
void MEMORYTEXT_Destroy_E(void)
{
    EXCELDATA_FreeMemoryText(&MEMORYTEXT_pData_E, &MEMORYTEXT_nRecordCount_E);
}

/* 0x1cb1a0 size 48 */
const char *MEMORYTEXT_GetText_E(int nTextID)
{
    if (nTextID < MEMORYTEXT_nRecordCount_E)
        return EXCELDATA_GetMemoryText(MEMORYTEXT_pData_E, nTextID);
    return memorytext_GetExtra(nTextID); /* PORT: NULL in the original */
}

/* 0x1cb1d0 size 20 */
void MEMORYTEXT_Create_Def(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData_Def, &MEMORYTEXT_nRecordCount_Def);
}

/* 0x1cb1e4 size 20 */
void MEMORYTEXT_Destroy_Def(void)
{
    EXCELDATA_FreeMemoryText(&MEMORYTEXT_pData_Def, &MEMORYTEXT_nRecordCount_Def);
}

/* 0x1cb1f8 size 48 */
const char *MEMORYTEXT_GetText_Def(int nTextID)
{
    if (nTextID < MEMORYTEXT_nRecordCount_Def)
        return EXCELDATA_GetMemoryText(MEMORYTEXT_pData_Def, nTextID);
    return NULL;
}
