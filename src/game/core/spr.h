/* spr.h - SPR_* sprite records and the other SNA pack entry types
 * (FIG, SNAPAL, SNAFRAME, SNAANI, MANI, COSTUME, COSTUMEPARTS): parsing and
 * lifetime only. Drawing (SPR_Draw*, FIG_Draw, SNASYS_Draw*) belongs to the
 * renderer. Entry formats: docs/formats.md section 3. */
#ifndef INOTIA_GAME_CORE_SPR_H
#define INOTIA_GAME_CORE_SPR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SPR.nFlags */
#define SPR_FLAG_PALETTED     0x01 /* pixels are palette indices */
#define SPR_FLAG_EXT_PALETTE  0x02 /* no palette in the entry (SPR_AssignPalette) */
#define SPR_FLAG_FIG          0x04 /* solid figure, parsed by FIG_Create */
#define SPR_FLAG_TRANSPARENT  0x80 /* has a colour-key entry */

#define SPR_NO_TRANSPARENT 0xff

/* 40 bytes in the original. Colour counts are stored as u8 with 0 = 256. */
typedef struct SPR {
    uint16_t nWidth;
    uint16_t nHeight;
    int16_t  nOriginX;
    int16_t  nOriginY;
    uint8_t  nFlags;
    uint8_t  nColors;       /* palette size, 0 means 256 */
    uint8_t  nTransparent;  /* transparent palette index, SPR_NO_TRANSPARENT if none */
    uint8_t  bOwnPalette;   /* pPalette was allocated by SPR_Create */
    void    *pPalette;      /* current palette, GRP_nBPP bytes per colour */
    void    *pBasePalette;  /* palette restored by SPR_ResetPalette */
    uint8_t *pPixels;       /* packed rows; FIG: a FIGDATA */
} SPR;

#define SPR_COLOR_COUNT(pSpr) ((pSpr)->nColors != 0 ? (int)(pSpr)->nColors : 256)

/* What FIG_Create stores in SPR.pPixels (6 bytes). */
typedef struct FIGDATA {
    uint8_t  nType;
    uint8_t  reserved;
    uint16_t nColor1; /* GRP pixel values */
    uint16_t nColor2;
} FIGDATA;

/* A pack palette (16 bytes). */
typedef struct SNAPAL {
    uint16_t nColors;
    uint8_t  nTransparent;
    void    *pColors; /* GRP_nBPP bytes per colour */
} SNAPAL;

/* One sprite layer of a frame (14 bytes). */
typedef struct SNAFRAMELAYER {
    uint8_t  nFlags;    /* flip and draw-mode bits */
    uint16_t nRotate;   /* stored *10 */
    uint8_t  nScale;    /* stored *10, 100 = 1:1 */
    uint8_t  nAlpha;
    uint16_t nSpriteID; /* global pack index */
    int16_t  nX;
    int16_t  nY;
    uint8_t  nFilter;   /* GRP filter bits, see SNASYS_ApplyFrameFilter */
} SNAFRAMELAYER;

typedef struct SNAFRAME {
    uint8_t        nLayers;
    SNAFRAMELAYER *pLayers;
} SNAFRAME;

/* One key of an animation (8 bytes). */
typedef struct SNAANIFRAME {
    uint8_t  nFlags;
    uint8_t  nTime;
    uint16_t nFrameID; /* global pack index */
    int16_t  nX;
    int16_t  nY;
} SNAANIFRAME;

typedef struct SNAANI {
    uint8_t      nFrames;
    SNAANIFRAME *pFrames;
} SNAANI;

/* MANI: tracks ("scenes") of keys (12 bytes each). */
typedef struct MANIKEY {
    uint8_t  nA;
    uint16_t nB;
    uint8_t  nC;
    uint8_t  nD;
    uint16_t nID;
    int16_t  nX;
    int16_t  nY;
} MANIKEY;

typedef struct MANISCENE {
    uint8_t  nKeys;
    MANIKEY *pKeys;
} MANISCENE;

typedef struct MANI {
    uint8_t    nScenes;
    MANISCENE *pScenes;
} MANI;

typedef struct COSTUMEPARTS {
    uint8_t   nSprites;
    uint16_t *pSpriteIDs;
} COSTUMEPARTS;

typedef struct COSTUME {
    uint8_t       nParts;
    COSTUMEPARTS *pParts;
} COSTUME;

void SPR_Initialize(SPR *pSpr);
int  SPR_FindTransparentIndex(const void *pPalette, int nColors);
void SPR_AssignPalette(SPR *pSpr, const SNAPAL *pPal);
int  SPR_Create(SPR *pSpr, const uint8_t *pData, int nSize);
void SPR_Destroy(SPR *pSpr);
void SPR_SetPalette(SPR *pSpr, void *pPalette);
void SPR_ResetPalette(SPR *pSpr);
int  SPR_GetPixel(const SPR *pSpr, int x, int y);
int  SPR_GetPaletteIndex(SPR *pSpr, int nColor);
int  SPR_CreateFromMemory(SPR *pSpr, int nWidth, int nHeight);
void SPR_SetPixel(SPR *pSpr, int x, int y, int nColor);
void SPR_FillRect(SPR *pSpr, int x, int y, int nWidth, int nHeight, int nColor);

int  FIG_Create(SPR *pSpr, const uint8_t *pData);

void SNAPAL_Initialize(SNAPAL *pPal);
int  SNAPAL_Create(SNAPAL *pPal, const uint8_t *pData);
void SNAPAL_Destroy(SNAPAL *pPal);

SNAFRAMELAYER *SNAFRAME_GetLayer(const SNAFRAME *pFrame, int nLayer);
int  SNAFRAME_Create(SNAFRAME *pFrame, const uint8_t *pData);
void SNAFRAME_Destroy(SNAFRAME *pFrame);

SNAANIFRAME *SNAANI_GetAniFrame(const SNAANI *pAni, int nFrame);
int  SNAANI_Create(SNAANI *pAni, const uint8_t *pData);
void SNAANI_Destroy(SNAANI *pAni);

MANISCENE *MANI_GetScene(const MANI *pMani, int nScene);
int  MANI_Create(MANI *pMani, const uint8_t *pData);
void MANI_Destroy(MANI *pMani);

int  COSTUMEPARTS_Create(COSTUMEPARTS *pParts, const uint8_t **ppData);
void COSTUMEPARTS_Destroy(COSTUMEPARTS *pParts);
uint16_t COSTUMEPARTS_GetSpriteID(const COSTUMEPARTS *pParts, int nIndex);
int  COSTUME_Create(COSTUME *pCostume, const uint8_t *pData);
COSTUMEPARTS *COSTUME_GetParts(const COSTUME *pCostume, int nPart);
void COSTUME_Destroy(COSTUME *pCostume);

#ifdef __cplusplus
}
#endif
#endif
