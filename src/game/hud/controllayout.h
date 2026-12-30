/* controllayout.h - PORT: where the controls of the play screen are, how large and how opaque, and
 * which of them are there, chosen by the player (menu/controlsedit.h). Kept with the settings of the
 * app in a file of its own, controls.dat in the save folder; no hero has a part in it. Nothing of it
 * is in the original. */
#ifndef INOTIA_GAME_HUD_CONTROLLAYOUT_H
#define INOTIA_GAME_HUD_CONTROLLAYOUT_H

#include <stdint.h>

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* also the order in the file */
    CONTROLLAYOUT_PAD   = 0,
    CONTROLLAYOUT_OK    = 1,
    CONTROLLAYOUT_SKILL = 2, /* and the next five */
    CONTROLLAYOUT_SWAP  = 8,
    CONTROLLAYOUT_SAVE  = 9,
    CONTROLLAYOUT_MENU  = 10,
    CONTROLLAYOUT_EXTRA = 11, /* and the next five: more skill buttons, for the page of the bar that
                               * the first six do not show. Hidden until the player adds them. */
    CONTROLLAYOUT_MAP   = 17, /* the small map */
    CONTROLLAYOUT_PARRY = 18, /* only seen while a boss fights in Master Mode */
    CONTROLLAYOUT_COUNT = 19
};
#define CONTROLLAYOUT_EXTRA_COUNT 6

enum { /* CONTROLPLACE nEdge: which edges it is held to; without a bit the left and the upper */
    CONTROLPLACE_RIGHT  = 1,
    CONTROLPLACE_BOTTOM = 2
};

#define CONTROLPLACE_PERCENT_MIN 60
#define CONTROLPLACE_PERCENT_MAX 160
#define CONTROLPLACE_PERCENT_MAX_MAP 200
#define CONTROLPLACE_OPACITY_MIN 20 /* it must still be found */

typedef struct CONTROLPLACE {
    uint8_t nEdge;    /* CONTROLPLACE_* */
    uint8_t nPercent; /* of its usual size */
    int16_t nX, nY;   /* from those edges of the usable screen to the nearest edges of the control */
    uint8_t nOpacity; /* percent */
    uint8_t bHidden;  /* only CONTROLLAYOUT_CanHide */
} CONTROLPLACE;

#define CONTROLLAYOUT_FILE "controls.dat"

CONTROLPLACE CONTROLLAYOUT_GetDefault(int nControl);
CONTROLPLACE CONTROLLAYOUT_Get(int nControl); /* the first call reads the file */
void CONTROLLAYOUT_Set(int nControl, CONTROLPLACE place);
int  CONTROLLAYOUT_IsDefault(int nControl); /* its place and size */
int  CONTROLLAYOUT_CanHide(int nControl); /* the small map and the skill buttons that were added */
int  CONTROLLAYOUT_GetPercentMax(int nControl);
void CONTROLLAYOUT_Reset(void);
/* pPlace: of all controls. The parry button leaves its usual place when another button is there */
void CONTROLLAYOUT_ClearParry(CONTROLPLACE *pPlace);
/* No file, or one that is damaged: all are at their usual places; result 0 */
int  CONTROLLAYOUT_Load(void);
int  CONTROLLAYOUT_Save(void);

/* A key of the skill buttons that were added: 0 to 5, or -1 when it is another one or the button is
 * not there. The buttons send these codes too. */
int  CONTROLLAYOUT_FindExtraKey(int nCode);
int  CONTROLLAYOUT_GetExtraKey(int nExtra);
const char *CONTROLLAYOUT_GetExtraKeyName(int nExtra);

/* The small map has another size on each map */
void CONTROLLAYOUT_SetMapSize(int nWidth, int nHeight);
/* The size at 100 percent */
void CONTROLLAYOUT_GetSize(int nControl, int *pnWidth, int *pnHeight);
/* On the screen as it is now, never beyond its edges. bInset: with the shift for the safe area,
 * which InputLayer_ApplySafeInsets otherwise adds */
UIRECT CONTROLLAYOUT_GetRect(int nControl, CONTROLPLACE place, int bInset);
/* The anchor that belongs to it, for ControlObject_SetAnchor */
int64_t CONTROLLAYOUT_GetAnchor(CONTROLPLACE place);
/* The place of a control with this size and its middle there (or as near as it fits); it is opaque
 * and not hidden */
CONTROLPLACE CONTROLLAYOUT_MakePlace(int nControl, int nMidX, int nMidY, int nPercent);

#ifdef __cplusplus
}
#endif
#endif
