/* The game's logical display description (OriginalDisplay_*). */
#ifndef INOTIA_DISPLAY_H
#define INOTIA_DISPLAY_H

/* Filled by OriginalDisplay_ConfigInfo (0x14b18c): shorts at +2 (width) and
 * +4 (height) are the game's logical resolution. */
typedef struct CS_DisplayInfo {
    short nUnknown0;
    short nWidth;
    short nHeight;
    short aUnknown6[5];
} CS_DisplayInfo;

#endif
