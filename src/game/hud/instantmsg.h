/* instantmsg.h - INSTANTMSGSYSTEM_*: texts that show for some frames while the
 * game goes on: notices, speech balloons, names of maps and NPCs. */
#ifndef INOTIA_GAME_HUD_INSTANTMSG_H
#define INOTIA_GAME_HUD_INSTANTMSG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

enum { /* INSTANTMSG.nType; there is one of each but for tips and balloons */
    INSTANTMSG_NOTICE  = 0, /* white, a third down the screen */
    INSTANTMSG_TIP     = 1, /* wrapped, on a dark strip */
    INSTANTMSG_BALLOON = 2, /* over pChar, or at a place of the map */
    INSTANTMSG_MAPNAME = 3, /* 21 frames */
    INSTANTMSG_NPCNAME = 4,
    INSTANTMSG_STRIP   = 5  /* at the top of the screen */
};

typedef struct INSTANTMSG { /* 0x20 bytes */
    char        *szText;    /* 0x00 */
    uint8_t      nTextFlags; /* 0x08 UTIL_TEXT_* */
    uint8_t      nType;     /* 0x09 */
    int16_t      nWait;     /* 0x0a frames before it shows */
    uint8_t      nFrames;   /* 0x0c how long */
    uint8_t      nFrame;    /* 0x0d */
    int16_t      nX;        /* 0x0e tips: left edge; balloons: map pixels */
    int16_t      nY;        /* 0x10 */
    struct CHAR *pChar;     /* 0x18 balloons, or NULL */
} INSTANTMSG;

#define INSTANTMSGSYSTEM_POOL_SIZE 8
#define INSTANTMSG_MAPNAME_FRAMES  21

extern INSTANTMSG *INSTANTMSGSYSTEM_pPool;
extern uint8_t     INSTANTMSGSYSTEM_nCount;
extern int8_t      INSTANTMSGSYSTEM_nTipCount;

void INSTANTMSG_Destroy(INSTANTMSG *pMsg);
void INSTANTMSG_Initialize(INSTANTMSG *pMsg);
void INSTANTMSG_Copy(const INSTANTMSG *pSrc, INSTANTMSG *pDst);
void INSTANTMSG_Draw(const INSTANTMSG *pMsg);
/* y: the middle; percentages; nSpread: the text twice, so far to either side */
void INSTANTMSGPorting_DrawNameFrame(const char *szText, int y, int nHeight, int nBackAlpha,
                                     int nSpread, int nTextAlpha);
void INSTANTMSGPorting_DrawMapName(const char *szText, unsigned nFrame);
void INSTANTMSGPorting_DrawNPCName(const char *szText, int nFrame, int nFrames);
/* the same with the software renderer */
void INSTANTMSG_DrawNameFrame(const char *szText, int y, int nHeight, int nBackAlpha, int nSpread,
                              int nTextAlpha);
void INSTANTMSG_DrawMapName(const char *szText, unsigned nFrame);
void INSTANTMSG_DrawNPCName(const char *szText, int nFrame, int nFrames);

void INSTANTMSGSYSTEM_Initialize(void);
void INSTANTMSGSYSTEM_Create(void);
void INSTANTMSGSYSTEM_Destroy(void);
void INSTANTMSGSYSTEM_Unload(void);
int  INSTANTMSGSYSTEM_GetOldestSlot(void); /* the one shown the shortest, -1 none */
int  INSTANTMSGSYSTEM_AllocateSlot(void);
int  INSTANTMSGSYSTEM_RemoveSlot(unsigned nSlot); /* keeps the text */
void INSTANTMSGSYSTEM_CopySlot(int nSrc, int nDst);
int  INSTANTMSGSYSTEM_DestroySlot(unsigned nSlot);
int  INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nWait, int nFrames,
                          int nTextFlags, void *pChar);
void INSTANTSYSTEM_DestroyType(int nType);
void INSTANTMSGSYSTEM_Process(void);
void INSTANTMSGSYSTEM_Draw(void);

#ifdef __cplusplus
}
#endif
#endif
