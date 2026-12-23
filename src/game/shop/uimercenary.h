/* uimercenary.h - UIMercenary_* and UIMerc_*: the list of mercenaries of the game
 * menu: who is in the party, who waits, their values, equipment and skills. */
#ifndef INOTIA_GAME_SHOP_UIMERCENARY_H
#define INOTIA_GAME_SHOP_UIMERCENARY_H

#include "game/char/char.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* UIMercenary_GetState (names invented) */
    UIMERCENARY_INFO  = 0,
    UIMERCENARY_EQUIP = 1,
    UIMERCENARY_SKILL = 2,
    UIMERCENARY_NONE  = 3 /* nobody is chosen */
};

enum { /* UIMerc_GetCursorState: where the arrow keys are (names invented) */
    UIMERC_CURSOR_EQUIP = 1,
    UIMERC_CURSOR_SKILL = 2,
    UIMERC_CURSOR_LIST  = 3
};

#define UIMERCENARY_PAGE_SIZE 9
#define UIMERCENARY_COUNT     18 /* two pages */

uint8_t UIMercenary_GetState(void);
void UIMercenary_SetSceneSubControl(ControlObject *pSub); /* for the descriptions */
void UIMercenary_SetSubControl(int64_t nState);           /* nothing calls it */
void UIMercenary_CreateMain(ControlObject *pMain);
void UIMercenary_Enter(void);
void UIMercenary_Process(void);
void UIMercenary_Draw(void);
void UIMercenary_CreateList(void);
void UIMercenary_DestroyList(void); /* forgets it; the characters stay in the pool */
CHAR *UIMercenary_GetSelectedCharList(void);

void    UIMerc_Terminate(void);
void    UIMerc_PressButtonEvent(void);
void    UIMerc_ReleaseButtonEvent(void);
uint8_t UIMerc_GetCursorState(void);

#ifdef __cplusplus
}
#endif
#endif
