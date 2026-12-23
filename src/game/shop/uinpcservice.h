/* uinpcservice.h - UINpcRest_* and UINpcRevive_*: what an innkeeper and a priest do
 * for money, with the scenes NPC_REST and NPC_REVIVE that fade the game meanwhile. */
#ifndef INOTIA_GAME_SHOP_UINPCSERVICE_H
#define INOTIA_GAME_SHOP_UINPCSERVICE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- resting: the NPC's task asks with _Confirm, or shows _NoMoney_Confirm ---- */
void    UINpcRest_Init(void);
void    UINpcRest_DrawRest(void);
uint8_t UINpcRest_ProcessRest(void); /* 0: over */
void    UINpcRest_Rest_Confirm(void);
void    UINpcRest_NoMoney_Confirm(void);

/* ---- bringing the dead members of the party back -------------------------------- */
extern uint8_t UINpcRevive_bSave; /* save the game afterwards; cleared then */
void    UINpcRevive_EnterRevive(void);
uint8_t UINpcRevive_ProcessRevive(void); /* 0: over */
void    UINpcRevive_DrawRevive(void);
void    UINpcRevive_Revive_Confirm(void);
void    UINpcRevive_NoTargetConfirm(void);
void    UINpcRevive_NoMoney_Confirm(void);

#ifdef __cplusplus
}
#endif
#endif
