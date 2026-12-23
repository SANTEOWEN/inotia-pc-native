/* uiworldmap.h - UIWorldMap_*: the world map screen. */
#ifndef INOTIA_GAME_WORLDMAP_UIWORLDMAP_H
#define INOTIA_GAME_WORLDMAP_UIWORLDMAP_H

#include "game/core/menustateutil.h"
#include "game/ui/control.h"
#include "game/worldmap/worldmapbuilder.h"

#ifdef __cplusplus
extern "C" {
#endif

extern WORLDMAPNODE *g_psWorldmapBuilder; /* the chosen area */
extern SIMPLEMOVE    g_sMoveType;         /* 0x2ea890: where the picture is */

void UIWorldMap_CreateMainControl(ControlObject *pParent);
void UIWorldMap_Enter(void);
void UIWorldMap_Exit(void);
void UIWorldMap_Process(void);
void UIWorldMap_Draw(void);
int  UIWorldMap_KeyEventProc(int64_t nCode);

#ifdef __cplusplus
}
#endif
#endif
