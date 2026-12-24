/* devoptions.h - PORT: start options for testing, only with the CMake option
 * INOTIA_DEV_OPTIONS. Not part of the original.
 *
 *   INOTIA_START_MAP=<map>[,<x>,<y>]  the first frame of play goes to this map (cells)
 *   INOTIA_START_LEVEL=<level>        the hero gets this level first
 *   INOTIA_START_ITEMS=<id>[,<id>...] these items are in the bags
 *   INOTIA_START_MONSTER=<id>         this one stands beside the hero
 *   INOTIA_START_POPUP=<POPUP_SC_*>   opens this popup after 60 frames (19: world map)
 *   INOTIA_LOG_HERO=1                 prints level, life and experience when they change */
#ifndef INOTIA_GAME_STATE_DEVOPTIONS_H
#define INOTIA_GAME_STATE_DEVOPTIONS_H

#ifdef __cplusplus
extern "C" {
#endif

void DEVOPTIONS_Process(void);

#ifdef __cplusplus
}
#endif
#endif
