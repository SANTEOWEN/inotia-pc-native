/* hubsave.h - HubSave_*: the save-file key and folder (the part SAVE needs).
 * The key is the Hub user id, or else the install key (APPINFO_EnsureKey);
 * slot files live in a folder named after the key's MD5.
 * Source: /tmp/work/decomp_raw/src/HubSave.c. Login, migration and backup
 * (HubSave_ProcessLogin & co) are not here. */
#ifndef INOTIA_GAME_CORE_HUBSAVE_H
#define INOTIA_GAME_CORE_HUBSAVE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HUBSAVE_KEY_SIZE 64

/* HubSave_keyType */
enum {
    HUBSAVE_KEY_NONE   = 0,
    HUBSAVE_KEY_DEVICE = 2, /* APPINFO install key */
    HUBSAVE_KEY_HUB    = 3  /* "Hub2uniqueUserId" app property */
};

extern uint8_t HubSave_keyType;
extern char    HubSave_key[HUBSAVE_KEY_SIZE];

void  HubSave_InitializeKey(void);
int   HubSave_LoadKey(void);
char *HubSave_GetKey(void);
int   HubSave_GetFolderName(const char *szKey, char *szOut, int nOutSize);
int   HubSave_MakeFolder(const char *szFolder);
void  HubSave_MakeFullName(char *szOut, const char *szFolder, const char *szName);

#ifdef __cplusplus
}
#endif
#endif
