/* NetworkStoreConfirm: the store purchase waiting for its confirmation, kept
 * in StoreConFirm.sav (one encrypted 64-bit value). */
#ifndef INOTIA_GAME_SYS_STORECONFIRM_H
#define INOTIA_GAME_SYS_STORECONFIRM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int      NetworkStoreConfirm_Check(void); /* 1 = one is waiting */
int64_t *NetworkStoreConfirm_Load(void);
void     NetworkStoreConfirm_Save(int64_t nConfirm);
void     NetworkStoreConfirm_Remove(void);

#ifdef __cplusplus
}
#endif
#endif
