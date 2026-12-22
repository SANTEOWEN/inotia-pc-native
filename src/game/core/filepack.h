/* filepack.h - FILEPACK_*: the installed sprite-pack file "i_pack.dat".
 *
 * On first start every SNA pack listed in IMAGEFILEBASE is copied out of the
 * APK (unwrapped per its INSTALLBASE flags) and appended to one file in the
 * private dir. Layout:
 *   u8  bInstalled   (1 once FILEPACK_CreateComplete ran)
 *   u16 nCount       (IMAGEFILEBASE_nRecordCount - 1)
 *   u32 offset[nCount]  start of pack i inside the file
 *   ... the packs (docs/formats.md 3)
 * SNASYS reads pack entries through FILEPACK_Seek + FILEPACK_hFile. */
#ifndef INOTIA_GAME_CORE_FILEPACK_H
#define INOTIA_GAME_CORE_FILEPACK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FILEPACK_FILE_NAME "i_pack.dat"

extern uint8_t   FILEPACK_bInstalled;
extern int       FILEPACK_hFile;
extern uint16_t  FILEPACK_nCount;
extern uint32_t *FILEPACK_pOffset;

int  FILEPACK_Load(void);
int  FILEPACK_Create(void);
int  FILEPACK_Install(int nPack);
void FILEPACK_CreateComplete(void);
void FILEPACK_Destroy(void);
void FILEPACK_Seek(int nPack, int nOffset, int nWhence);
void FILEPACK_Remove(void);
void FILEPACK_Reset(void);

#ifdef __cplusplus
}
#endif
#endif
