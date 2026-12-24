/* GAMELOADER: installs the packed data into the save folder on the first
 * start, then loads it step by step while drawing a progress bar. */
#ifndef INOTIA_GAME_STATE_GAMELOADER_H
#define INOTIA_GAME_STATE_GAMELOADER_H

#include <stdint.h>

#include "game/sgl/sgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GAMELOADER_PROGRESS_MAX 60 /* of the load phase (name invented) */

/* Parts of IMGSYS_UI_TITLEMAIN_01 and _02, shared with the main menu (names
 * invented) */
enum {
    TITLEMAIN1_LEFT = 0, /* left half of the picture */
    TITLEMAIN1_LOGO = 1,
    TITLEMAIN1_SUBTITLE_LEFT = 2,
    TITLEMAIN1_SUBTITLE_RIGHT = 5
};
enum {
    TITLEMAIN2_RIGHT = 0, /* right half of the picture */
    TITLEMAIN2_LIGHT_1 = 1,
    TITLEMAIN2_LIGHT_2 = 2
};

extern unsigned char GAMELOADER_bInstalled; /* 0x2d72e4 */
extern int   GAMELOADER_nProgressCount;     /* 0x2eb570 */
extern char *GAMELOADER_pText;              /* 0x2eb560: error message, 256 bytes */
extern int   nFilePackIndex;                /* 0x2eb568 */
extern int   nInstallIndex;                 /* 0x2eb56c */

int  GAMELOADER_ProcessPreLoad(void);
int  GAMELOADER_Install(const char *szFile, int bUnwrap);
int  GAMELOADER_CheckFile(const char *szFile); /* 0 good, 1 missing, 2 too short */
int  GAMELOADER_GetInstallSize(void);
int  GAMELOADER_CheckInstallAll(void);
void GAMELOADER_RemoveInstallFileAll(void);
int  GAMELOADER_GetTitleScale(void);                 /* PORT */
void GAMELOADER_DrawTitlePicture(void);              /* PORT */
void GAMELOADER_PlaceOnTitle(int *pnX, int *pnY);    /* PORT */
void GAMELOADER_DrawBackGround(int bLights, int bLogo);
void GAMELOADER_DrawBackGroundMore(void);
void GAMELOADER_DrawProgress(int x, int y, int nProgress, int nMax);
SGL_Texture *GAMELOADER_LOGO(void);
SGL_Texture *GAMELOADER_GRP(void);
/* Draws a whole frame; no bar when nProgress is -1. szText is not drawn. */
void GAMELOADER_FlushProgress(const char *szText, int nProgress, int nMax);
int  GAMELOADER_ProcessInstall(int nStep); /* 0 = failed */
void GAMELOADER_ProcessLoad(void);

/* "GMAE" is the original spelling */
void GMAELOADER_LanguageLoad(int nLanguage, int bShowProgress);
void GMAELOADER_LanguageSetting(void);
void GMAELOADER_SetLanguage(unsigned nLanguage);

#ifdef __cplusplus
}
#endif
#endif
