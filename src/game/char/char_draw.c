/* char_draw.c - CHAR: looks. There are four ways to show a character
 * (CHAR_GetDisplayType): one looping i_npc animation, one mirrored view, views
 * by direction with a palette for the whole sprite, and frames built from
 * costume pieces, each with a palette of its own. */
#include "game/char/char.h"

#include <string.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/core/appinfo.h"
#include "game/char/charsystem.h"
#include "game/char/herolook.h"
#include "game/char/player.h"
#include "game/char/bossparry.h"
#include "game/char/truesight.h"
#include "game/core/core_extern.h"
#include "game/core/map.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/char/weaponfx.h"
#include "game/char/element.h"
#include "game/event/trial.h"
#include "game/hud/lifebar.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/sys/color.h"
#include "game/ui/ui.h"
#include "platform/platform.h"

#define ACT_DASH 0x17 /* leaves two images behind */

/* pixels to the next image of ACT_DASH by direction (DAT_000ad480, _ad780, _ad700) */
static const int8_t s_aDashX[4] = { 0, 20, 0, -20 };
static const int8_t s_aDashY[4] = { -20, 0, 0, 0 };

/* ---- what to show ------------------------------------------------------------- */

/* 0x001a2fa8 size 260 */
void CHAR_MakeDisplayInfo(CHAR *pChar)
{
    if (pChar == NULL) {
        return;
    }
    pChar->nDisplayType = -1;
    pChar->nDisplayInfo = -1;
    switch (pChar->nType) {
    case CHAR_TYPE_PLAYER:
        pChar->nDisplayType = CHAR_DISPLAY_COSTUME;
        pChar->nDisplayInfo = 0;
        break;
    case CHAR_TYPE_MONSTER:
        pChar->nDisplayType = MONDATABASE_GET(pChar->nID)->nDisplay;
        pChar->nDisplayInfo = MONDATABASE_GET(pChar->nID)->nDisplay2;
        break;
    case CHAR_TYPE_NPC:
        pChar->nDisplayType = NPCINFOBASE_GET(pChar->nID)->nClass;
        pChar->nDisplayInfo = NPCINFOBASE_GET(pChar->nID)->unk_4;
        break;
    }
}

/* 0x0018836c size 52 */
int CHAR_GetDisplayType(CHAR *pChar)
{
    if (pChar->nDisplayType == CHAR_DISPLAY_UNKNOWN) {
        CHAR_MakeDisplayInfo(pChar);
    }
    return pChar->nDisplayType;
}

/* 0x001883a0 size 56 */
int CHAR_GetDisplayInfo(CHAR *pChar)
{
    if (pChar->nDisplayInfo == CHAR_DISPLAY_UNKNOWN) {
        CHAR_MakeDisplayInfo(pChar);
    }
    return pChar->nDisplayInfo;
}

/* 0x00189e90 size 144 */
int CHAR_GetAnimationType(const CHAR *pChar)
{
    switch (pChar->nType) {
    case CHAR_TYPE_PLAYER:
        return 0;
    case CHAR_TYPE_MONSTER:
        return MONDATABASE_GET(pChar->nID)->nAnimType;
    case CHAR_TYPE_NPC:
        return NPCINFOBASE_GET(pChar->nID)->nAnimType;
    default:
        return -1;
    }
}

/* 0x00189f2c size 120 */
int CHAR_GetPaletteID(const CHAR *pChar)
{
    switch (pChar->nType) {
    case CHAR_TYPE_MONSTER:
        return MONDATABASE_GET(pChar->nID)->nPalette;
    case CHAR_TYPE_NPC:
        return NPCINFOBASE_GET(pChar->nID)->nPalette;
    default:
        return -1;
    }
}

/* 0x0019b970 size 292 */
void CHAR_SetAreaType(CHAR *pChar)
{
    int nType = CHAR_GetAnimationType(pChar);

    if (CHAR_GetDisplayType(pChar) != CHAR_DISPLAY_AREA) {
        pChar->nAreaType = (int8_t)nType;
        return;
    }
    pChar->nAreaType = -1;
    for (int i = 0; i < ANIMATIONAREABASE_nRecordCount; i++) {
        if (ANIMATIONAREABASE_GET(i)->nAnimType == nType) {
            pChar->nAreaType = (int8_t)i;
            return;
        }
    }
}

/* 0x0018b91c size 8 */
int CHAR_GetAreaType(const CHAR *pChar)
{
    return pChar->nAreaType;
}

/* 0x0018b80c size 272 */
int CHAR_GetFaceOffset(CHAR *pChar, int *pnX, int *pnY)
{
    if (pChar->nAreaType < 0) {
        *pnX = 0;
        *pnY = 10;
        return 0;
    }
    if (CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_AREA) {
        *pnX = ANIMATIONAREABASE_GET(pChar->nAreaType)->nFaceX;
        *pnY = ANIMATIONAREABASE_GET(pChar->nAreaType)->nFaceY;
    } else {
        *pnX = ANIMATIONTYPEBASE_GET(pChar->nAreaType)->nFaceX;
        *pnY = ANIMATIONTYPEBASE_GET(pChar->nAreaType)->nFaceY;
    }
    return 1;
}

/* ---- costumes ------------------------------------------------------------------ */

/* 0x00188180 size 492 : the item class (ITEMCLASSBASE) the costume of an NPC or
 * monster shows in an equipment slot, -1 none */
int CHAR_GetCostumeItemClass(CHAR *pChar, int nSlot)
{
    /* part -> class, in the order they are looked at */
    static const int8_t s_aHead[][2] = { { 2, 0xc }, { 12, 0x14 }, { -1, -1 } };
    static const int8_t s_aHand[][2] = { { 3, 0x11 }, { -1, -1 } };
    static const int8_t s_aBody[][2] = { { 1, 9 }, { 11, 9 }, { -1, -1 } };
    static const int8_t s_aWeapon[][2] = { { 4, 1 }, { 6, 7 },  { 7, 6 },  { 9, 4 },
                                           { 10, 8 }, { 13, 0 }, { 15, 5 }, { -1, -1 } };
    static const int8_t s_aOffhand[][2] = { { 5, 0x10 }, { 8, 1 }, { 14, 0 }, { -1, -1 } };
    const int8_t(*pRow)[2];
    const CHARACTERCOSTUMEBASE_Record *pCostume;

    if (pChar == NULL || CHAR_GetDisplayType(pChar) != CHAR_DISPLAY_COSTUME || CHAR_GetDisplayInfo(pChar) < 0) {
        return -1;
    }
    switch (nSlot) {
    case 0:
        pRow = s_aHead;
        break;
    case 2:
        pRow = s_aHand;
        break;
    case CHAR_EQUIP_BODY:
        pRow = s_aBody;
        break;
    case CHAR_EQUIP_WEAPON:
        pRow = s_aWeapon;
        break;
    case CHAR_EQUIP_OFFHAND:
        pRow = s_aOffhand;
        break;
    default:
        return -1;
    }
    pCostume = CHARACTERCOSTUMEBASE_GET(CHAR_GetDisplayInfo(pChar));
    for (; (*pRow)[0] >= 0; pRow++) {
        if (pCostume->nPiece[(*pRow)[0]] >= 0) {
            return (*pRow)[1];
        }
    }
    return -1;
}

/* 0x00189928 size 1372 : the piece of a costume part (0..15) and its palette,
 * -1 none */
int CHAR_CalculateCostumePieceIndex(CHAR *pChar, int nPart, int *pnPalette)
{
    const CHARACTERCOSTUMEBASE_Record *pCostume;
    const ITEMDATABASE_Record *pData;
    const ITEM *pItem;
    int nInfo;
    int nPiece;
    int nSlot;
    int bFixed = 0;

    *pnPalette = -1;
    if (pChar == NULL) {
        return -1;
    }
    nInfo = CHAR_GetDisplayInfo(pChar);
    if (nInfo < 0) {
        return -1;
    }
    switch (CHAR_GetDisplayType(pChar)) {
    case 3: { /* not used in version 1.4.2 */
        const uint8_t *pRow = MONSTERCOSTUMEBASE_pData + (size_t)nInfo * MONSTERCOSTUMEBASE_nRecordSize;

        return nPart >= 0 && nPart <= 6 ? (int8_t)pRow[nPart == 0 ? 0 : nPart - 1] : -1;
    }
    case CHAR_DISPLAY_ONEVIEW: { /* the body of the one-view NPCs */
        int nType = CHAR_GetAnimationType(pChar);

        if (pChar->nType == CHAR_TYPE_PLAYER) {
            return -1;
        }
        if ((nType == 1 && nPart == 0) || (nType == 0x2f && nPart == 1)) {
            return *(NPCCOSTUMEBASE_pData + (size_t)nInfo * NPCCOSTUMEBASE_nRecordSize);
        }
        return -1;
    }
    }
    if (nPart < 0 || nPart >= CHAR_COSTUME_PARTS) {
        return -1;
    }
    pCostume = CHARACTERCOSTUMEBASE_GET(nInfo);
    nPiece = pCostume->nPiece[nPart];
    switch (nPart) {
    case 0: /* the skin */
        return nPiece < 0 ? 0 : nPiece;
    case 1:
    case 11: /* body: never bare */
        nPiece = nPiece < 0 ? 0 : nPiece;
        *pnPalette = pCostume->nPalette2;
        bFixed = pCostume->nFlags >> 1 & 1;
        break;
    case 2: /* head */
        *pnPalette = pCostume->nPalette;
        bFixed = pCostume->nFlags & 1;
        break;
    case 3:
        bFixed = pCostume->nFlags >> 1 & 1;
        break;
    case 12:
        bFixed = pCostume->nFlags & 1;
        break;
    }
    if (bFixed) {
        return nPiece;
    }
    nSlot = CHARACTERCOSTUMEGROUPBASE_GET(nPart)->nEquipSlot;
    if (nSlot < 0) {
        return -1;
    }
    pItem = CHAR_GetEquipItem(pChar, nSlot);
    if (pItem == NULL) {
        return nPiece;
    }
    pData = ITEM_GetData(pItem);
    if (!(CHARACTERCOSTUMEGROUPBASE_GET(nPart)->nItemClassMask >> pData->nItemClass & 1)) {
        return nPiece;
    }
    *pnPalette = pData->nCostumePalette;
    return (uint8_t)(nPart == 11 ? pData->nCostumePiece2 : pData->nCostumePiece);
}

/* 0x00189e84 size 12 */
int CHAR_GetCostumePieceIndex(const CHAR *pChar, int nPart)
{
    return pChar->aCostumePiece[nPart];
}

/* 0x00189f20 size 12 */
int CHAR_GetCostumePaletteID(const CHAR *pChar, int nPart)
{
    return pChar->aCostumePalette[nPart];
}

/* 0x00188dac size 592 */
void CHAR_UpdateCostumePieceIndex(CHAR *pChar)
{
    int nDisplayType;

    if (pChar == NULL) {
        return;
    }
    for (int i = 0; i < CHAR_COSTUME_PARTS; i++) {
        pChar->aCostumePiece[i] = -1;
        pChar->aCostumePalette[i] = -1;
    }
    nDisplayType = CHAR_GetDisplayType(pChar);
    if (nDisplayType != CHAR_DISPLAY_ONEVIEW && nDisplayType != 3 && nDisplayType != CHAR_DISPLAY_COSTUME) {
        return;
    }
    for (int i = 0; i < CHAR_COSTUME_PARTS; i++) {
        int nPalette;

        pChar->aCostumePiece[i] = (int8_t)CHAR_CalculateCostumePieceIndex(pChar, i, &nPalette);
        pChar->aCostumePalette[i] = (int16_t)nPalette;
    }
}

/* 0x001a3ca0 size 28 */
void CHAR_SetShowHelmet(CHAR *pChar, int bShow)
{
    if (bShow) {
        pChar->nDisplayFlags |= CHAR_DISPLAYFLAG_HELMET;
    } else {
        pChar->nDisplayFlags &= (uint8_t)~CHAR_DISPLAYFLAG_HELMET;
    }
    CHAR_UpdateCostumePieceIndex(pChar);
}

/* ---- the frame of the action --------------------------------------------------- */

/* 0x0018b924 size 512 : -1 when the action is over */
int CHAR_GetAnimationFrame(CHAR *pChar)
{
    const ACT *pAct = pChar->pAction;
    int nFlags;
    int nLength;

    if (!pChar->bActFrameNew) {
        return pChar->nAniFrame;
    }
    nFlags = ACTDATABASE_GET(pAct->nID)->nFlags;
    if (pChar->pDefaultAttack == pAct || (nFlags & ACT_FLAG_ATTACK)) {
        int nSpeed;
        int nLeast = 10;

        nLength = CHAR_GetAttr(pChar, CHAR_ATTR_ATTACK_FRAME);
        nSpeed = CHAR_GetAttr(pChar, CHAR_ATTR_ATTACK_SPEED);
        nLength += (1000 - nSpeed) * nLength / 1000;
        if (pAct->nAnimation != -1) {
            int nHitFrame = ANIMATIONDEFINEBASE_GET(pAct->nAnimation)->nHitFrame;

            nLeast = nHitFrame == -1 ? pAct->nFrameCount : nHitFrame + 1;
        }
        if (nLength < nLeast) {
            nLength = nLeast;
        }
    } else {
        nLength = pAct->nFrameCount + (nFlags & ACT_FLAG_SKILL ? 5 : 0);
    }
    if (pChar->nActFrame >= nLength) {
        return -1;
    }
    pChar->bActFrameNew = 0;
    pChar->nAniFrame = (int8_t)(pChar->nActFrame >= pAct->nFrameCount ? pAct->nFrameCount - 1 : pChar->nActFrame);
    return pChar->nAniFrame;
}

/* ---- drawing -------------------------------------------------------------------- */

/* 0x0018bb24 size 160 */
int CHAR_IsAlpha(CHAR *pChar)
{
    if (pChar->nStateMask >> 5 & 1) {
        return 1;
    }
    if (pChar->nType == CHAR_TYPE_MONSTER) {
        return MONDATABASE_GET(pChar->nID)->nDrawFlags >> 3 & 1;
    }
    return pChar->nType == CHAR_TYPE_NPC && (NPCINFOBASE_GET(pChar->nID)->nFlags >> 4 & 1);
}

/* 0x001a3cbc size 160 */
int CHAR_IsDrawShadow(CHAR *pChar)
{
    if (pChar->nType == CHAR_TYPE_MONSTER) {
        return !(MONDATABASE_GET(pChar->nID)->nDrawFlags & 0x80);
    }
    if (pChar->nType == CHAR_TYPE_NPC) {
        return !(NPCINFOBASE_GET(pChar->nID)->nFlags & 0x40);
    }
    return 1;
}

/* ---- PORT: a light glow around weapons of the better grades, not in the original ----
 * "Light Effect" in the settings turns it off too. */

#define GLOW_REACH 4
#define GLOW_MAX   200 /* a larger picture gets none */
#define GLOW_KEY   0xf81f /* no weapon has this colour */

/* The colour of the grade as 0xRRGGBB, 0 none */
static unsigned CHAR_GetGlowColor(const ITEM *pItem)
{
    static const unsigned s_aColor[] = {0, 0x50ff50, 0x50b0ff, 0xffd040, 0xc050ff};
    const int nRarity = pItem != NULL ? ITEMSYSTEM_GetRarity(pItem) : 0;

    return nRarity >= 1 && nRarity <= 4 ? s_aColor[nRarity] : 0;
}

static uint16_t *CHAR_GetGlowLine(int x, int y)
{
    return (uint16_t *)(void *)((uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * y + 2 * (ptrdiff_t)x);
}

/* The layer is drawn alone to find its outline, then what was there comes back with the glow on it */
static void CHAR_DrawWeaponGlow(CHAR *pChar, const SNAFRAMELAYER *pLayer, const SPR *pSpr, int x, int y, int bMirror)
{
    static const uint8_t s_aStrength[GLOW_REACH + 1] = {12, 40, 26, 15, 7}; /* percent by distance */
    static uint16_t s_aBack[GLOW_MAX * GLOW_MAX];
    static uint8_t s_aNear[GLOW_MAX * GLOW_MAX]; /* distance + 1, 0 far */
    const int nPart = pLayer->nSpriteID >> 8;
    const int nSlot = CHARACTERCOSTUMEGROUPBASE_GET(nPart)->nEquipSlot;
    const int nPhase = (int)(plat_time() * 50) % 128;
    const int nPulse = 70 + (nPhase < 64 ? nPhase : 127 - nPhase) * 40 / 64;
    unsigned nColor;
    int nSize, nX, nY, nW, nH, nMidX, nMidY;

    if (GRP_nFilterCount > 0 || !APPINFO_GetWeather()) { /* nothing around who is half transparent */
        return;
    }
    if (pSpr == NULL || GRP_nBPP != 2 || (nSlot != CHAR_EQUIP_WEAPON && nSlot != CHAR_EQUIP_OFFHAND) ||
        (nColor = CHAR_GetGlowColor(CHAR_GetEquipItem(pChar, nSlot))) == 0) {
        return;
    }
    if (nSlot == CHAR_EQUIP_OFFHAND && !(ITEM_GetClass(CHAR_GetEquipItem(pChar, nSlot))->nFlags & ITEMCLASS_ONEHANDED)) {
        return; /* a shield */
    }
    nSize = pSpr->nWidth + pSpr->nHeight + GLOW_REACH + 1;
    nMidX = GRP_nDisplayBX + x + (bMirror ? -pLayer->nX : pLayer->nX);
    nMidY = GRP_nDisplayBY + y + pLayer->nY;
    nX = MATH_Max(nMidX - nSize, GRP_nClipBX);
    nY = MATH_Max(nMidY - nSize, GRP_nClipBY);
    nW = MATH_Min(nMidX + nSize, GRP_nClipEX) - nX + 1;
    nH = MATH_Min(nMidY + nSize, GRP_nClipEY) - nY + 1;
    if (nW <= 0 || nH <= 0 || nW > GLOW_MAX || nH > GLOW_MAX) {
        return;
    }
    for (int j = 0; j < nH; j++) {
        uint16_t *pLine = CHAR_GetGlowLine(nX, nY + j);

        memcpy(s_aBack + j * nW, pLine, (size_t)nW * 2);
        for (int i = 0; i < nW; i++) {
            pLine[i] = GLOW_KEY;
        }
    }
    if (bMirror) {
        FRAMELAYER_DrawEx(pLayer, pSpr, x, y, 1);
    } else {
        FRAMELAYER_Draw(pLayer, pSpr, x, y);
    }
    memset(s_aNear, 0, (size_t)(nW * nH));
    for (int j = 0; j < nH; j++) {
        const uint16_t *pLine = CHAR_GetGlowLine(nX, nY + j);

        for (int i = 0; i < nW; i++) {
            if (pLine[i] == GLOW_KEY) {
                continue;
            }
            for (int v = MATH_Max(0, j - GLOW_REACH); v <= MATH_Min(nH - 1, j + GLOW_REACH); v++) {
                for (int u = MATH_Max(0, i - GLOW_REACH); u <= MATH_Min(nW - 1, i + GLOW_REACH); u++) {
                    const int d2 = (u - i) * (u - i) + (v - j) * (v - j);
                    const int d = d2 == 0 ? 0 : d2 <= 2 ? 1 : d2 <= 5 ? 2 : d2 <= 10 ? 3 : d2 <= 18 ? 4 : 5;
                    uint8_t *pNear = &s_aNear[v * nW + u];

                    if (d <= GLOW_REACH && (*pNear == 0 || *pNear > d + 1)) {
                        *pNear = (uint8_t)(d + 1);
                    }
                }
            }
        }
    }
    for (int j = 0; j < nH; j++) {
        uint16_t *pLine = CHAR_GetGlowLine(nX, nY + j);

        for (int i = 0; i < nW; i++) {
            const int nNear = s_aNear[j * nW + i];
            const unsigned nBack = s_aBack[j * nW + i];
            unsigned r = nBack >> 11, g = nBack >> 5 & 0x3f, b = nBack & 0x1f;

            if (nNear != 0) { /* screen: never darker, never white */
                const unsigned nStrength = (unsigned)(s_aStrength[nNear - 1] * nPulse);

                r += (31 - r) * (nColor >> 16) * nStrength / 2550000;
                g += (63 - g) * (nColor >> 8 & 0xff) * nStrength / 2550000;
                b += (31 - b) * (nColor & 0xff) * nStrength / 2550000;
            }
            pLine[i] = (uint16_t)(r << 11 | g << 5 | b);
        }
    }
}

/* ---- PORT: fire on a weapon with an element (weaponfx.h), in place of the glow of its grade ---- */

static WEAPONFX_VIEW s_FxView;
static int s_nFxEffect;

/* What burns behind the weapon. 0: this layer has none, else CHAR_EndWeaponFx when the weapon is drawn */
static int CHAR_BeginWeaponFx(CHAR *pChar, const SNAFRAMELAYER *pLayer, const SPR *pSpr, int x, int y, int bMirror)
{
    static uint16_t s_aBack[WEAPONFX_MAX * WEAPONFX_MAX];
    static uint8_t s_aShape[WEAPONFX_MAX * WEAPONFX_MAX];
    const int nPart = pLayer->nSpriteID >> 8;
    const int nSlot = CHARACTERCOSTUMEGROUPBASE_GET(nPart)->nEquipSlot;
    const ITEM *pItem;
    int nClass, nSize, nX, nY, nW, nH, nMidX, nMidY;

    if (GRP_nFilterCount > 0 || !APPINFO_GetWeather() || pSpr == NULL || GRP_nBPP != 2 ||
        (nSlot != CHAR_EQUIP_WEAPON && nSlot != CHAR_EQUIP_OFFHAND) || (pItem = CHAR_GetEquipItem(pChar, nSlot)) == NULL) {
        return 0;
    }
    s_nFxEffect = ELEMENT_FromItem(pItem) + 1;
    nClass = ITEMDATABASE_GET(ITEM_GetID(pItem))->nItemClass;
    if (s_nFxEffect == WEAPONFX_NONE || nClass > WEAPONFX_CLASS_LAST) {
        return 0;
    }
    nSize = pSpr->nWidth + pSpr->nHeight + WEAPONFX_REACH + 1;
    nMidX = GRP_nDisplayBX + x + (bMirror ? -pLayer->nX : pLayer->nX);
    nMidY = GRP_nDisplayBY + y + pLayer->nY;
    nSize = MATH_Min(nSize, WEAPONFX_MAX / 2 - 1);
    nX = MATH_Max(nMidX - nSize, GRP_nClipBX);
    nY = MATH_Max(nMidY - nSize, GRP_nClipBY);
    nW = MATH_Min(nMidX + nSize, GRP_nClipEX) - nX + 1;
    nH = MATH_Min(nMidY + nSize, GRP_nClipEY) - nY + 1;
    if (nW <= 0 || nH <= 0) {
        return 0;
    }
    for (int j = 0; j < nH; j++) {
        uint16_t *pLine = CHAR_GetGlowLine(nX, nY + j);

        memcpy(s_aBack + j * nW, pLine, (size_t)nW * 2);
        for (int i = 0; i < nW; i++) {
            pLine[i] = GLOW_KEY;
        }
    }
    if (bMirror) {
        FRAMELAYER_DrawEx(pLayer, pSpr, x, y, 1);
    } else {
        FRAMELAYER_Draw(pLayer, pSpr, x, y);
    }
    for (int j = 0; j < nH; j++) {
        uint16_t *pLine = CHAR_GetGlowLine(nX, nY + j);

        for (int i = 0; i < nW; i++) {
            s_aShape[j * nW + i] = pLine[i] == GLOW_KEY ? 0 : pLine[i] == 0xffff ? 2 : 1;
        }
        memcpy(pLine, s_aBack + j * nW, (size_t)nW * 2);
    }
    WEAPONFX_Mark(s_aShape, nW * nH, nClass == WEAPONFX_CLASS_BOW);
    s_FxView.pLine = CHAR_GetGlowLine(nX, nY);
    s_FxView.nStride = GRP_nBPL / 2;
    s_FxView.nW = nW;
    s_FxView.nH = nH;
    s_FxView.pCover = s_aShape;
    WEAPONFX_DrawUnder(&s_FxView, s_nFxEffect, (int)(plat_time() * 1000 / WEAPONFX_TICK_MS), WEAPONFX_POWER);
    return 1;
}

static void CHAR_EndWeaponFx(void)
{
    WEAPONFX_DrawOver(&s_FxView, s_nFxEffect, (int)(plat_time() * 1000 / WEAPONFX_TICK_MS), WEAPONFX_POWER);
}

/* A frame whose layers take their sprites from the costume (name invented) */
static void CHAR_DrawCostumeFrame(CHAR *pChar, int x, int y, int nPack, int nAnimation, int nFrame, int bMirror)
{
    const SNAANI *pAni = SNASYS_GetAnimation(nPack, nAnimation);
    const SNAANIFRAME *pKey;
    const SNAFRAME *pFrame;
    int nCostumeBase;

    if (pAni == NULL) {
        return;
    }
    pKey = SNAANI_GetAniFrame(pAni, nFrame);
    if (pKey == NULL) {
        return;
    }
    pFrame = SNASYS_GetFrame(nPack, pKey->nFrameID);
    if (pFrame == NULL) {
        return;
    }
    if (pKey->nFlags & SNAANIFRAME_FLIP_X) {
        bMirror = !bMirror;
    }
    nCostumeBase = SNASYS_GetOffset(nPack, SNASYS_TYPE_COSTUME);
    for (int i = 0; i < pFrame->nLayers; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        SNAPAL *pPalette = NULL;
        SPR *pSpr;
        int bRecoloured = 0, bFx = 0; /* PORT */

        if (pLayer == NULL) {
            continue;
        }
        if (pLayer->nFlags & SNAFRAMELAYER_COSTUME) {
            int nPart = pLayer->nSpriteID >> 8;

            if (nPart >= CHAR_COSTUME_PARTS || pChar->aCostumePiece[nPart] == -1) {
                continue;
            }
            pSpr = SNASYS_GetSprite(nPack, SNASYS_GetSpriteIDFromCostume(nPack, nCostumeBase + nPart,
                                                                        pChar->aCostumePiece[nPart],
                                                                        pLayer->nSpriteID & 0xff));
            if (pChar->aCostumePalette[nPart] >= 0) {
                pPalette = SNASYS_GetPalette(nPack, pChar->aCostumePalette[nPart]);
            }
        } else {
            pSpr = SNASYS_GetSprite(nPack, pLayer->nSpriteID);
        }
        if (pPalette != NULL) {
            SPR_SetPalette(pSpr, pPalette->pColors);
        }
        if (pSpr != NULL && HEROLOOK_IsHero(pChar) && (pLayer->nFlags & SNAFRAMELAYER_COSTUME)) { /* PORT */
            const void *pColors = HEROLOOK_GetPalette(pChar, pLayer->nSpriteID >> 8, pSpr, pSpr->pPalette);

            if (pColors != NULL) {
                SPR_SetPalette(pSpr, (void *)pColors);
                bRecoloured = 1;
            }
        }
        if (pLayer->nAlpha < 100) {
            GRP_AddAlpha(pLayer->nAlpha);
        }
        if (pLayer->nFlags & SNAFRAMELAYER_COSTUME) { /* PORT */
            bFx = CHAR_BeginWeaponFx(pChar, pLayer, pSpr, pKey->nX + x, pKey->nY + y, bMirror);
            if (!bFx) {
                CHAR_DrawWeaponGlow(pChar, pLayer, pSpr, pKey->nX + x, pKey->nY + y, bMirror);
            }
        }
        if (bMirror) {
            FRAMELAYER_DrawEx(pLayer, pSpr, pKey->nX + x, pKey->nY + y, 1);
        } else {
            FRAMELAYER_Draw(pLayer, pSpr, pKey->nX + x, pKey->nY + y);
        }
        if (bFx) { /* PORT */
            CHAR_EndWeaponFx();
        }
        if (pPalette != NULL || bRecoloured) {
            SPR_ResetPalette(pSpr);
        }
        if (pLayer->nAlpha < 100) {
            GRP_RemoveFilter();
        }
    }
}

/* 0x0018a094 size 1360 : nAnimation is an ANIMATIONDEFINEBASE row */
void CHAR_DrawEx(CHAR *pChar, int x, int y, int nDirection, int nAnimation, int nFrame)
{
    const ANIMATIONDEFINEBASE_Record *pDefine;
    int nDisplayType = CHAR_GetDisplayType(pChar);
    uint8_t bMirror = 0;
    int nView = 0;

    if (nDisplayType == CHAR_DISPLAY_AREA) {
        TRIAL_BeginCloak(pChar, 10, CHAR_GetAnimationType(pChar), pChar->nActFrame); /* PORT */
        SNASYS_DrawAnimationAsPaletteID(10, CHAR_GetAnimationType(pChar), pChar->nActFrame, x, y,
                                        pChar->nDirection == DIR_RIGHT, -1);
        TRIAL_EndCloak(); /* PORT */
        return;
    }
    if (nAnimation < 0 || nAnimation >= ANIMATIONDEFINEBASE_nRecordCount) {
        return;
    }
    pDefine = ANIMATIONDEFINEBASE_GET(nAnimation);
    if (nDisplayType == CHAR_DISPLAY_ONEVIEW) {
        bMirror = pChar->nDirection == DIR_RIGHT;
    } else {
        nView = UTIL_GetDirectionFrameEx(UTIL_GetDirectionType(nAnimation), (unsigned)nDirection,
                                         (unsigned)pChar->nDirection3, &bMirror);
    }
    if (nDisplayType == CHAR_DISPLAY_PALETTE) {
        int nPalette = CHAR_GetPaletteID(pChar);

        if (TRIAL_BeginTint(pChar, pDefine->nSprite, nView + pDefine->nAnimation, nFrame, nPalette)) { /* PORT */
            nPalette = -1;
        }
        SNASYS_DrawAnimationAsPaletteID(pDefine->nSprite, nView + pDefine->nAnimation, nFrame, x, y, bMirror, nPalette);
        TRIAL_EndCloak(); /* PORT */
    } else {
        if (HEROLOOK_IsHero(pChar)) { /* PORT: each time, since the look may have changed */
            CHAR_UpdateCostumePieceIndex(pChar);
            HEROLOOK_Dress(pChar);
        }
        CHAR_DrawCostumeFrame(pChar, x, y, pDefine->nSprite, nView + pDefine->nAnimation, nFrame, bMirror);
    }
}

/* 0x00189fa4 size 240 : the armed stand, seen from the front */
void CHAR_DrawDefault(CHAR *pChar, int x, int y)
{
    int bTown = (pChar->nTownFlags & CHAR_TOWNFLAG_TOWN) != 0;
    int8_t nDirection3 = pChar->nDirection3;
    const ACT *pAct;

    pChar->nDirection3 = 0;
    pChar->nTownFlags &= (uint8_t)~CHAR_TOWNFLAG_TOWN;
    pAct = CHAR_FindAction(pChar, ACT_STAND);
    CHAR_DrawEx(pChar, x, y, DIR_DOWN, pAct != NULL ? pAct->nAnimation : -1, 0);
    if (bTown) {
        pChar->nTownFlags |= CHAR_TOWNFLAG_TOWN;
    }
    pChar->nDirection3 = nDirection3;
}

/* 0x0018bc80 size 200 : keeps moving, for menus */
void CHAR_DrawStand(CHAR *pChar, int x, int y)
{
    const ACT *pAct = CHAR_FindAction(pChar, ACT_STAND);

    if (pAct != NULL && pAct->nAnimation >= 0 && pAct->nFrameCount != 0) {
        CHAR_DrawEx(pChar, x, y, DIR_DOWN, pAct->nAnimation, (int)((g_nGlobalFrame >> 1) % pAct->nFrameCount));
    }
}

/* 0x0018bd48 size 376 : (x, y) is where the face goes */
void CHAR_DrawFace(CHAR *pChar, int x, int y, int bStill)
{
    int nFaceX;
    int nFaceY;

    if (!CHAR_GetFaceOffset(pChar, &nFaceX, &nFaceY) || bStill) {
        CHAR_DrawDefault(pChar, nFaceX + x, nFaceY + y);
    } else {
        CHAR_DrawStand(pChar, nFaceX + x, nFaceY + y);
    }
}

/* 0x0018a5e4 size 220 */
void CHAR_DrawRevive(CHAR *pChar, int x, int y, int nFrame)
{
    if (nFrame >= SNASYS_GetFrameSize(8, 0x352)) {
        CHAR_Draw(pChar, x, y);
        return;
    }
    if (nFrame >= 30) {
        CHAR_Draw(pChar, x, y);
    }
    SNASYS_DrawAnimationAsPaletteID(8, 0x352, nFrame, x, y, 0, -1);
    if (nFrame < 30) { /* without effect: nothing is drawn in between */
        GRP_SetGamma(nFrame * 10 > 99 ? 100 : nFrame * 10);
        GRP_RemoveColorTone();
    }
}

/* 0x0019fc00 size 344 */
void CHAR_DrawDying(CHAR *pChar, int x, int y, int nFrame)
{
    static const int16_t s_aObjectAnimation[3] = { 0x81b, 0x81d, 0x84a };

    if (!CHAR_IsNormalDying(pChar)) {
        SNASYS_DrawAnimationAsPaletteID(4, s_aObjectAnimation[pChar->nID], nFrame, x, y, 0, -1);
        return;
    }
    if (pChar->nMercenarySlot < 1) {
        GRP_AddAlpha(110 - nFrame * 10);
        CHAR_DrawEx(pChar, x, y, pChar->nDirection, pChar->pAction->nAnimation, pChar->nAniFrame);
    } else {
        int nLength = SNASYS_GetFrameSize(6, 0xf7c);

        if (pChar->nStateFrame < nLength) {
            CHAR_Draw(pChar, x, y);
            return;
        }
        GRP_AddAlpha(110 - (nFrame - nLength) * 10);
        CHAR_DrawEx(pChar, x, y, DIR_DOWN, pChar->pAction->nAnimation, nLength - 1);
    }
    GRP_RemoveFilter();
}

/* 0x0018b574 size 196 */
void CHAR_SetColorRate(int nColorRate, int nFrame)
{
    const COLORRATEBASE_Record *pRate = COLORRATEBASE_GET(nColorRate);
    const COLORRATEDATABASE_Record *pColor;

    if (pRate->nCount != 0) {
        nFrame %= pRate->nCount;
    }
    pColor = COLORRATEDATABASE_GET(pRate->nStart + nFrame);
    GRP_SetColorRate(pColor->nRed, pColor->nGreen, pColor->nBlue);
}

/* 0x0018b638 size 4 */
void CHAR_RemoveColorRate(void)
{
    GRP_RemoveColorTone();
}

/* 0x0018b63c size 212 */
int CHAR_ApplyColorRate(CHAR *pChar)
{
    CHAR_SetColorRate(pChar->nColorRate, (int)g_nGlobalFrame);
    return 1;
}

/* 0x0018b710 size 68 */
void CHAR_SetToxicFilter(int nFrame)
{
    static const uint8_t s_aColor[3][3] = { { 84, 135, 60 }, { 69, 176, 19 }, { 74, 121, 73 } };

    GRP_SetColorRate(s_aColor[nFrame % 3][0], s_aColor[nFrame % 3][1], s_aColor[nFrame % 3][2]);
}

/* 0x0018b754 size 4 */
void CHAR_RemoveToxicFilter(void)
{
    GRP_RemoveColorTone();
}

/* 0x0018b758 size 68 */
void CHAR_SetBloodFilter(int nFrame)
{
    static const uint8_t s_aColor[3][3] = { { 120, 56, 53 }, { 195, 10, 0 }, { 129, 68, 65 } };

    GRP_SetColorRate(s_aColor[nFrame % 3][0], s_aColor[nFrame % 3][1], s_aColor[nFrame % 3][2]);
}

/* 0x0018b79c size 4 */
void CHAR_RemoveBloodFilter(void)
{
    GRP_RemoveColorTone();
}

/* 0x0018b7a0 size 68 */
void CHAR_SetDestructionFilter(int nFrame)
{
    static const uint8_t s_aColor[3][3] = { { 56, 68, 138 }, { 2, 30, 192 }, { 74, 2, 192 } };

    GRP_SetColorRate(s_aColor[nFrame % 3][0], s_aColor[nFrame % 3][1], s_aColor[nFrame % 3][2]);
}

/* 0x0018b7e4 size 4 */
void CHAR_RemoveDestructionFilter(void)
{
    GRP_RemoveColorTone();
}

/* 0x0018b7e8 size 32 */
void CHAR_SetInternalDarknessFilter(int nFrame)
{
    static const int8_t s_aGamma[4] = { -40, -50, -60, -50 };

    GRP_SetGamma(s_aGamma[nFrame & 3]);
}

/* 0x0018b808 size 4 */
void CHAR_RemoveInternalDarknessFilter(void)
{
    GRP_RemoveColorTone();
}

/* An effect that goes on as long as a buff or state (name invented) */
static void CHAR_DrawLoopEffect(int nEffectID, int nFrame, int x, int y, int nFaceY)
{
    const EFFECTINFOBASE_Record *pInfo;
    int nFrameCount;

    if (nEffectID < 0 || nEffectID >= EFFECTINFOBASE_nRecordCount) {
        return;
    }
    pInfo = EFFECTINFOBASE_GET(nEffectID);
    nFrameCount = SNASYS_GetFrameSize(pInfo->nSprite, pInfo->nAnimation);
    if (nFrameCount > 0) {
        SNASYS_DrawAnimationAsPaletteID(pInfo->nSprite, pInfo->nAnimation, nFrame % nFrameCount, x,
                                        pInfo->nFlags & 0x10 ? y - (nFaceY - 18) : y, 0, pInfo->nPalette);
    }
}

/* Draws the character's effects and moves them on (name invented) */
static void CHAR_DrawEffect(CHAR *pChar, int x, int y, int nFaceY)
{
    EFFECT *pPrev = NULL;
    EFFECT *pEffect = pChar->pEffectList;

    while (pEffect != NULL) {
        const EFFECTINFOBASE_Record *pInfo = EFFECTINFOBASE_GET(pEffect->nEffectID);
        const SNAANI *pAni = SNASYS_GetAnimation(pInfo->nSprite, pInfo->nAnimation);

        if (pAni != NULL) {
            int nX = x;
            int nY = y;

            if (pInfo->nFlags & 0x10) {
                nY = y - nFaceY + 18;
            } else if (pInfo->nFlags & 0x20) {
                nX = MAP_SCREEN_X(pEffect->nX);
                nY = MAP_SCREEN_Y(pEffect->nY);
            }
            SNASYS_DrawAnimationAsPaletteID(pInfo->nSprite, pInfo->nAnimation, pEffect->nFrame, nX, nY, 0,
                                            pInfo->nPalette);
            pEffect->nFrame++;
            if (pEffect->nFrame < pAni->nFrames) {
                pPrev = pEffect;
                pEffect = pEffect->pNext;
                continue;
            }
        }
        pEffect = EFFECTLIST_RemoveNode(&pChar->pEffectList, pPrev, pEffect);
    }
}

/* PORT: one of them: two pixels high, light above */
static void CHAR_DrawSmallGauge(int x, int y, int nValue, int nMax, const unsigned *pRGB)
{
    const int nWidth = LIFEBAR_GetFill(nValue, nMax, 3 * 16) / 3; /* at least one pixel */

    for (int i = 0; i < 2; i++) {
        GRP_nColor = GRP_procGetPixelFromRGB((int)(pRGB[2] >> 16), (int)(pRGB[2] >> 8 & 0xff), (int)(pRGB[2] & 0xff));
        GRP_FillRect(x, y + i, 16, 1);
        GRP_nColor = GRP_procGetPixelFromRGB((int)(pRGB[i] >> 16), (int)(pRGB[i] >> 8 & 0xff), (int)(pRGB[i] & 0xff));
        GRP_FillRect(x, y + i, nWidth, 1);
    }
}

/* The two bars above a member of the party (name invented). PORT: red and blue in a silver frame, as in
 * hud/lifebar.h; the original has a green and a blue one in a black frame, of the same size. */
static void CHAR_DrawPartyGauge(CHAR *pChar, int nHeadX, int nHeadY)
{
    static const unsigned aLife[3] = { 0xee4a44, 0xa81c32, 0x38141e }, aMana[3] = { 0x58aef0, 0x2468cc, 0x142038 },
                          aStay[3] = { 0xffc04a, 0xd07a20, 0x33200f };
    const CHARSTATE *pSummoned = NULL;
    const int        x = nHeadX - 8, y = nHeadY - 19;

    GRP_nColor = GRP_procGetPixelFromRGB(0x0c, 0x0a, 0x14);
    GRP_FillRect(x - 1, y - 1, 18, 7);
    GRP_nColor = GRP_procGetPixelFromRGB(0x8c, 0x92, 0xb4);
    GRP_FillRect(x - 1, y, 1, 5);
    GRP_FillRect(x + 16, y, 1, 5);
    GRP_nColor = GRP_procGetPixelFromRGB(0xf4, 0xf4, 0xfb); /* the points of the ends */
    GRP_FillRect(x - 2, y + 2, 1, 1);
    GRP_FillRect(x + 17, y + 2, 1, 1);
    CHAR_DrawSmallGauge(x, y, pChar->nLife, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP), aLife);
    if (pChar->nStateMask >> CHARSTATE_SUMMONED & 1) {
        pSummoned = CHAR_FindCharState(pChar, CHARSTATE_SUMMONED);
    }
    if (pSummoned != NULL) { /* how long it stays */
        CHAR_DrawSmallGauge(x, y + 3, pSummoned->nDuration - pSummoned->nFrame, pSummoned->nDuration, aStay);
    } else {
        CHAR_DrawSmallGauge(x, y + 3, pChar->nMana, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP), aMana);
    }
    if (PLAYER_pMainPlayer == pChar) {
        SPR_Draw(SNASYS_GetSprite(8, 0xb5), nHeadX - 16, nHeadY - 20);
    }
}

/* 0x0018a6c0 size 2376 */
void CHAR_Draw(CHAR *pChar, int x, int y)
{
    static const int16_t s_aInfoAnimation[4] = { 832, 831, 838, 833 }; /* DAT_000ad3e0, nInfoState 2..5 */
    int nDirection = pChar->nDirection;
    int nAnimation = -1;
    int nFrame = 0;
    int bAfterImage = 0;
    int nFaceX = 0;
    int nFaceY = 0;
    int bAlpha;

    if (pChar->pAction != NULL) {
        const ACT *pStand = NULL;

        nAnimation = pChar->pAction->nAnimation;
        if (pChar->nActFrame >= pChar->pAction->nFrameCount) {
            pStand = CHAR_FindAction(pChar, ACT_STAND);
        }
        if (pStand != NULL) { /* it is over: stand */
            nAnimation = pStand->nAnimation;
            nFrame = pStand->nFrameCount != 0 ? pChar->nActFrame % pStand->nFrameCount : pChar->nActFrame;
        } else {
            nFrame = CHAR_GetAnimationFrame(pChar);
        }
        if (nFrame < 0) {
            nFrame = 0;
        }
        bAfterImage = pChar->pAction->nID == ACT_DASH && pChar->nActFrame == 2;
    }
    if (bAfterImage && nDirection != DIR_UP) {
        int dx = nDirection < 4 ? s_aDashX[nDirection] : 0;
        int dy = nDirection < 4 ? s_aDashY[nDirection] : 0;

        GRP_AddAlpha(50);
        CHAR_DrawEx(pChar, x + dx, y + dy, nDirection, nAnimation, nFrame);
        CHAR_DrawEx(pChar, x + dx / 2, y + dy / 2, nDirection, nAnimation, nFrame);
        GRP_RemoveFilter();
    }
    if (pChar->nFlags & 2) {
        GRP_SetColorRate(0x80, 0, 0);
    }
    bAlpha = CHAR_IsAlpha(pChar);
    if (bAlpha) {
        GRP_AddAlpha(50);
    }
    if (pChar->nStateMask >> 12 & 1) {
        GRP_SetGamma(-50);
    }
    if (pChar->bHit & 1) {
        GRP_SetGamma(50);
    }
    if (pChar->nColorRate == -1) {
        CHAR_DrawEx(pChar, x, y, nDirection, nAnimation, nFrame);
    } else {
        CHAR_ApplyColorRate(pChar);
        CHAR_DrawEx(pChar, x, y, nDirection, nAnimation, nFrame);
        CHAR_RemoveColorRate();
    }
    if (pChar->bHit & 1) {
        pChar->bHit &= 0xfe;
        GRP_RemoveColorTone();
    }
    if (pChar->nStateMask >> 12 & 1) {
        GRP_RemoveColorTone();
    }
    if (bAlpha) {
        GRP_RemoveFilter();
    }
    if (pChar->nFlags & 2) {
        GRP_RemoveColorTone();
    }
    if (bAfterImage && nDirection == DIR_UP) {
        GRP_AddAlpha(50);
        CHAR_DrawEx(pChar, x, y + 10, DIR_UP, nAnimation, nFrame);
        CHAR_DrawEx(pChar, x, y + 20, DIR_UP, nAnimation, nFrame);
        GRP_RemoveFilter();
    }
    if (pChar->bOnWater) {
        GRP_AddFilter(GRP_FILTER_MULTIPLY);
        GRP_AddAlpha(50);
        SPR_Draw(SNASYS_GetSprite(8, 0xd1), x, y);
        GRP_RemoveFilter();
        GRP_RemoveFilter();
    }
    CHAR_GetFaceOffset(pChar, &nFaceX, &nFaceY);
    if (GAMESTATE_nState != 1) {
        if (pChar->nTeam == CHAR_TEAM_PARTY || CHAR_GetPartyIndex(pChar) >= 0) {
            CHAR_DrawPartyGauge(pChar, x - nFaceX, y - nFaceY);
        }
        if (pChar->nType == CHAR_TYPE_NPC) {
            int nInfoState = CHAR_GetInfoState(pChar);

            if (nInfoState >= 2 && nInfoState <= 5) {
                int nMark = s_aInfoAnimation[nInfoState - 2];
                int nFrameCount = SNASYS_GetFrameSize(8, nMark);

                if (nFrameCount > 0) {
                    SNASYS_DrawAnimationAsPaletteID(8, nMark, (int)(g_nGlobalFrame % nFrameCount), x - nFaceX,
                                                    y - nFaceY, 0, -1);
                }
            }
        }
    }
    CHAR_DrawEffect(pChar, x, y, nFaceY);
    if (GAMESTATE_nState != 1) {
        for (const BUFF *pBuff = pChar->pBuffList; pBuff != NULL; pBuff = pBuff->pNext) {
            const BUFFDATABASE_Record *pData = BUFFDATABASE_GET(pBuff->nID);
            int nStartFrames = 0;

            if (pData->nEffectID >= 0) { /* shown by CHAR_DrawEffect */
                nStartFrames = SNASYS_GetFrameSize(EFFECTINFOBASE_GET(pData->nEffectID)->nSprite,
                                                   EFFECTINFOBASE_GET(pData->nEffectID)->nAnimation);
            }
            if ((uint16_t)pBuff->nFrame > nStartFrames) {
                CHAR_DrawLoopEffect(pData->nEffectID2, (uint16_t)pBuff->nFrame, x, y, nFaceY);
                if (pBuff->nID == 0) { /* this buff has two */
                    CHAR_DrawLoopEffect(0x1a, (uint16_t)pBuff->nFrame, x, y, nFaceY);
                }
            }
        }
    }
    for (const CHARSTATE *pState = pChar->pStateList; pState != NULL; pState = pState->pNext) {
        CHAR_DrawLoopEffect(CHARACTERSTATEBASE_GET(pState->nID)->nEffectID, pState->nFrame, x, y, nFaceY);
    }
    if (BOSSPARRY_Get(pChar) != NULL && BOSSPARRY_Get(pChar)->nOpen > 0) { /* PORT: as if stunned */
        CHAR_DrawLoopEffect(CHARACTERSTATEBASE_GET(CHARSTATE_STUN)->nEffectID, BOSSPARRY_Get(pChar)->nParried, x, y,
                            nFaceY);
    }
    if (GAMESTATE_nState != 1) {
        TRUESIGHT_Draw(pChar, x, y); /* PORT */
    }
    /* PORT: the original draws a bar of 16x2 with the life of the player's target here,
     * see FIGHTINFO_Draw */
}
