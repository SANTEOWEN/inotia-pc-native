/* hubsave.c - HubSave_* key and folder helpers. Source: /tmp/work/decomp_raw/src/HubSave.c. */
#include "game/core/hubsave.h"

#include <string.h>

#include "game/core/appinfo.h"
#include "game/core/core_extern.h"

uint8_t HubSave_keyType;
char    HubSave_key[HUBSAVE_KEY_SIZE];

/* 0x0012d3c8 size 16 */
void HubSave_InitializeKey(void)
{
    HubSave_keyType = HUBSAVE_KEY_NONE;
}

/* 0x0012d3d8 size 324 */
int HubSave_LoadKey(void)
{
    char szKey[HUBSAVE_KEY_SIZE];
    const char *szDevice;

    memset(szKey, 0, sizeof szKey);
    if (CS_hlpGetAppProperty("Hub2uniqueUserId", szKey, sizeof szKey, NULL) == 0 && szKey[0] != '\0') {
        HubSave_keyType = HUBSAVE_KEY_HUB;
        szKey[HUBSAVE_KEY_SIZE - 1] = '\0';
        memcpy(HubSave_key, szKey, sizeof HubSave_key);
        return 1;
    }
    memset(szKey, 0, sizeof szKey);
    szDevice = APPINFO_EnsureKey();
    if (szDevice != NULL && szDevice[0] != '\0') {
        strncpy(szKey, szDevice, HUBSAVE_KEY_SIZE - 1);
        if (szKey[0] != '\0') {
            HubSave_keyType = HUBSAVE_KEY_DEVICE;
            memcpy(HubSave_key, szKey, sizeof HubSave_key);
            return 1;
        }
    }
    memset(HubSave_key, 0, sizeof HubSave_key);
    HubSave_keyType = HUBSAVE_KEY_DEVICE;
    return 0;
}

/* 0x0012d51c size 160: loads the key on first use (key types 0 and 2 only). */
char *HubSave_GetKey(void)
{
    if (HubSave_key[0] == '\0' && (HubSave_keyType & 0xfd) == 0)
        HubSave_LoadKey();
    return HubSave_key;
}

/* 0x0012d5bc size 584: lower-case hex MD5 of the key (same as APPINFO_MD5). */
int HubSave_GetFolderName(const char *szKey, char *szOut, int nOutSize)
{
    szOut[0] = '\0';
    if (szKey == NULL || nOutSize <= 32)
        return 0;
    return APPINFO_MD5(szKey, szOut, nOutSize);
}

/* 0x0012d804 size 68 */
int HubSave_MakeFolder(const char *szFolder)
{
    return CS_fsIsExist(szFolder, 1) == 0 || CS_fsMkDir(szFolder, 1) == 0;
}

/* 0x0012d848 size 48 */
void HubSave_MakeFullName(char *szOut, const char *szFolder, const char *szName)
{
    if (szFolder == NULL || szFolder[0] == '\0')
        CS_knlSprintk(szOut, "%s", szName);
    else
        CS_knlSprintk(szOut, "%s/%s", szFolder, szName);
}
