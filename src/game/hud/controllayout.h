/* controllayout.h - PORT: where the controls of the play screen are and how large, chosen by the
 * player (menu/controlsedit.h). Kept with the settings of the app in a file of its own,
 * controls.dat in the save folder; no hero has a part in it. Nothing of it is in the original. */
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
    CONTROLLAYOUT_COUNT = 11
};

enum { /* CONTROLPLACE nEdge: which edges it is held to; without a bit the left and the upper */
    CONTROLPLACE_RIGHT  = 1,
    CONTROLPLACE_BOTTOM = 2
};

#define CONTROLPLACE_PERCENT_MIN 60
#define CONTROLPLACE_PERCENT_MAX 160

typedef struct CONTROLPLACE {
    uint8_t nEdge;    /* CONTROLPLACE_* */
    uint8_t nPercent; /* of its usual size */
    int16_t nX, nY;   /* from those edges of the usable screen to the nearest edges of the control */
} CONTROLPLACE;

#define CONTROLLAYOUT_FILE "controls.dat"

CONTROLPLACE CONTROLLAYOUT_GetDefault(int nControl);
CONTROLPLACE CONTROLLAYOUT_Get(int nControl); /* the first call reads the file */
void CONTROLLAYOUT_Set(int nControl, CONTROLPLACE place);
int  CONTROLLAYOUT_IsDefault(int nControl);
void CONTROLLAYOUT_Reset(void);
/* No file, or one that is damaged: all are at their usual places; result 0 */
int  CONTROLLAYOUT_Load(void);
int  CONTROLLAYOUT_Save(void);

/* The size at 100 percent */
void CONTROLLAYOUT_GetSize(int nControl, int *pnWidth, int *pnHeight);
/* On the screen as it is now, never beyond its edges. bInset: with the shift for the safe area,
 * which InputLayer_ApplySafeInsets otherwise adds */
UIRECT CONTROLLAYOUT_GetRect(int nControl, CONTROLPLACE place, int bInset);
/* The anchor that belongs to it, for ControlObject_SetAnchor */
int64_t CONTROLLAYOUT_GetAnchor(CONTROLPLACE place);
/* The place of a control with this size and its middle there (or as near as it fits) */
CONTROLPLACE CONTROLLAYOUT_MakePlace(int nControl, int nMidX, int nMidY, int nPercent);

#ifdef __cplusplus
}
#endif
#endif
