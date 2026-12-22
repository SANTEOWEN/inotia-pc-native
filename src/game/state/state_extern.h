/* state_extern.h - foreign functions and globals src/game/state and
 * src/game/sys use whose owners have no header yet. state_fallback.c holds a
 * stand-in for each one that no other fallback file defines (see AGENTS.md,
 * "Merging lanes"). Where an owner's header exists it is used instead. */
#ifndef INOTIA_GAME_STATE_EXTERN_H
#define INOTIA_GAME_STATE_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#include "game/core/core_extern.h"
#include "game/sgl/grpx.h"
#include "game/ui/control.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/textinput.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uidesc.h"
#include "platform/cs/cs_extern.h"

#include "game/draw/imgsys.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/title_draw.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Name invented: GetData with the button's type */
static inline CONTROLBUTTON *ControlButton_GetData(ControlObject *pButton)
{
    return (CONTROLBUTTON *)ControlObject_GetData(pButton);
}

/* ---- in-game interface ------------------------------------------------------------ */
extern unsigned char UIPlayPorting_bDrawFlag;
void UIGameMenu_SetGamePlayShortcutIndex(int nIndex);
void UIGameMenu_RealignBackButtons(void);
void UIGameMenu_RefreshForScreenChange(void);
void NOTIFIER_Process(int nKind);

/* ---- online ------------------------------------------------------------------------- */
int64_t Network_GetState(void);
void Network_PingObserver_End(void);
void Network_NextInterrup(void);
int64_t NetworkStore_GetType(void);
void NetworkStore_SetState(int64_t nState);
void SAVE_UnMerge(void);

/* ---- game systems created while loading (GAMELOADER_ProcessLoad) ------------------------ */
extern void *PLAYER_pMainPlayer; /* a CHAR */
extern uint8_t PLAYER_nShortcutIndex;
void MAP_ReapplyDisplaySize(void);
void IMGFONT_Create(void);
void OBJVIEWPOOL_Create(void);
void CHARSYSTEM_Create(void);
void MAPSYSTEM_Create(void);
void ACTSYSTEM_Create(void);
void ITEMSYSTEM_Create(void);
void BUFFSYSTEM_Create(void);
void HATESYSTEM_Create(void);
void PATHPOOL_Create(void);
void CHARSTATEPOOL_Create(void);
void EFFECTSYSTEM_Create(void);
void MONSYSTEM_Create(void);
void GOBJSYSTEM_Create(void);
void ASSYSTEM_Create(void);
void EVTSYSTEM_Create(void);
void QUESTSYSTEM_Create(void);
void NPCSYSTEM_Create(void);
void INSTANTMSGSYSTEM_Create(void);
void POS_Initialize(void);
void GENSYSTEM_Create(void);
void CHARLOCSYSTEM_Create(void);
void MAPTRASHSYSTEM_Create(void);
void NAMEHIDESYSTEM_Create(void);
void DROPSYSTEM_Create(void);
void PLAYUI_Create(void);
void MERCENARYGROUPSKILLSYSTEM_Initialize(void);

#ifdef __cplusplus
}
#endif
#endif
