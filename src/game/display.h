/* The game's logical display description (OriginalDisplay_*). */
#ifndef INOTIA_DISPLAY_H
#define INOTIA_DISPLAY_H

/* Filled by OriginalDisplay_ConfigInfo (0x14b18c, 16 bytes): the size the
 * game world is drawn at. */
typedef struct CS_DisplayInfo {
    signed char nWhich;     /* +0x00: the first argument of ConfigInfo */
    signed char unk_1;
    short nWidth;           /* +0x02 */
    short nHeight;          /* +0x04 */
    short unk_6;
    float fScale;           /* +0x08: always 1.0 */
    int   unk_c;            /* +0x0c: always 0 */
} CS_DisplayInfo;

#endif
