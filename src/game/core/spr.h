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

/* FIGDATA.nType */
#define FIG_TYPE_LINE 1 /* (0, 0) to (nWidth, nHeight) in nColor1 */
#define FIG_TYPE_RECT 2 /* nColor1 frame filled with nColor2 */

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

/* SNAFRAMELAYER.nFlags */
#define SNAFRAMELAYER_COSTUME 0x01 /* the sprite comes from a costume, see nSpriteID */
#define SNAFRAMELAYER_FLIP_X  0x40
#define SNAFRAMELAYER_FLIP_Y  0x80

/* SNAFRAMELAYER.nFilter: bits 1-6 each add a GRP filter (SNASYS_ApplyFrameFilter) */
#define SNAFRAMELAYER_FILTER_MULTIPLY   0x02
#define SNAFRAMELAYER_FILTER_ADD        0x04
#define SNAFRAMELAYER_FILTER_SCREEN     0x08
#define SNAFRAMELAYER_FILTER_HARDLIGHT  0x10
#define SNAFRAMELAYER_FILTER_COLORDODGE 0x20
#define SNAFRAMELAYER_FILTER_OVERLAY    0x40

/* One sprite layer of a frame (14 bytes). */
typedef struct SNAFRAMELAYER {
    uint8_t  nFlags;
    uint16_t nRotate;   /* degrees clockwise */
    uint8_t  nScale;    /* percent, 0 also means 100. QUIRK: file values over 25 wrap */
    uint8_t  nAlpha;    /* opacity in percent */
    uint16_t nSpriteID; /* global pack index; SNAFRAMELAYER_COSTUME: the high byte is the
                         * costume slot, the low byte the part within the costume */
    int16_t  nX;
    int16_t  nY;
    uint8_t  nFilter;   /* GRP filter bits, see SNASYS_ApplyFrameFilter */
} SNAFRAMELAYER;

typedef struct SNAFRAME {
    uint8_t        nLayers;
    SNAFRAMELAYER *pLayers;
} SNAFRAME;

/* SNAANIFRAME.nFlags */
#define SNAANIFRAME_FLIP_X 0x40 /* only CHAR_* drawing looks at it */

/* One key of an animation (8 bytes). Every key lasts one game frame. */
typedef struct SNAANIFRAME {
    uint8_t  nFlags;
    uint8_t  nAlpha;   /* opacity in percent */
    uint16_t nFrameID; /* global pack index */
    int16_t  nX;
    int16_t  nY;
} SNAANIFRAME;

typedef struct SNAANI {
    uint8_t      nFrames;
    SNAANIFRAME *pFrames;
} SNAANI;

/* MANI: scenes of layers, each one a sprite or a frame (12 bytes). Drawing
 * uses only nAlpha (frames only), nID, nX and nY. */
typedef struct MANILAYER {
    uint8_t  nA;     /* unused, meaning unknown */
    uint16_t nB;     /* unused, meaning unknown */
    uint8_t  nAlpha; /* opacity in percent */
    uint8_t  nD;     /* unused, always 10: probably the scale in tenths */
    uint16_t nID;    /* global pack index: a sprite below the sprite count, else a frame */
    int16_t  nX;
    int16_t  nY;
} MANILAYER;

typedef struct MANISCENE {
    uint8_t    nLayers;
    MANILAYER *pLayers;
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

MANILAYER *MANISCENE_GetLayer(const MANISCENE *pScene, int nLayer);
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
