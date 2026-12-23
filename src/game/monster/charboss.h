/* charboss.h - CHARBOSS: filters over the whole picture and effects for the
 * skills of bosses. Of all this v1.4.2 only calls CHARBOSS_AddEffectHolyBless,
 * which is empty; bosses fight with MONSTERAI like everybody else. */
#ifndef INOTIA_GAME_MONSTER_CHARBOSS_H
#define INOTIA_GAME_MONSTER_CHARBOSS_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/item/acttrans.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*CHARBOSS_FILTERADD)(int nParam);
typedef void (*CHARBOSS_FILTERREMOVE)(void);

#define CHARBOSS_FILTER_COUNT 5

/* fpFilterFuncList, 0x18 bytes (type and field names invented) */
typedef struct CHARBOSSFILTER {
    int32_t               nParam;    /* +0 */
    CHARBOSS_FILTERADD    pfnAdd;    /* +8 NULL: not in use */
    CHARBOSS_FILTERREMOVE pfnRemove; /* +0x10 */
} CHARBOSSFILTER;

/* What the functions with a parameter get; nobody makes one, so only the
 * second member is known (type names invented). */
typedef struct CHARBOSSEVENT {
    void *unk_0;
    union {
        int64_t                nGamma;   /* percent, 100 changes nothing */
        struct CHARBOSSCASTING *pCasting; /* MEM_Malloc; freed by whoever gets it */
    } data; /* +8 */
} CHARBOSSEVENT;

typedef struct CHARBOSSCASTING {
    CHAR   *pChar;     /* +0 */
    int32_t nEffectID; /* +8 EFFECTINFOBASE row */
} CHARBOSSCASTING;

extern CHARBOSSFILTER fpFilterFuncList[CHARBOSS_FILTER_COUNT];

void CHARBOSS_PushFilter(CHARBOSS_FILTERADD pfnAdd, int nParam, CHARBOSS_FILTERREMOVE pfnRemove);
void CHARBOSS_PopFilter(void);
void CHARBOSS_AddFilter(void);    /* before drawing: puts all of them on */
void CHARBOSS_RemoveFilter(void); /* after drawing */
void CHARBOSS_SetGamma(int nPercent);
void CHARBOSS_AddGammaFilter(const CHARBOSSEVENT *pEvent);
void CHARBOSS_DeleteGammaFilter(void);
void CHARBOSS_DeleteHolyBless(CHARBOSSEVENT *pEvent);
void CHARBOSS_ActiveHolyBless(void);
void CHARBOSS_AddEffectHolyBless(ACTTRANS *pTrans);
void CHARBOSS_AddEffectForCasting(CHARBOSSEVENT *pEvent);

#ifdef __cplusplus
}
#endif
#endif
