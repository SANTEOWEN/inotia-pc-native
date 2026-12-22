/* hubsave.c - HubSave_* key and folder helpers. Source: /tmp/work/decomp_raw/src/HubSave.c. */
#include "game/core/hubsave.h"

#include <string.h>

#include "game/core/appinfo.h"
#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/save.h"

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

/* 0x0012d878 size 600: re-encrypts a slot file for another user. A file that
 * does not load (also: does not exist) stays where it is. */
int HubSave_MoveFile(const char *szName, const char *szOldFolder, const char *szOldKey,
                     const char *szNewFolder, const char *szNewKey)
{
    char szOld[128];
    char szNew[128];
    char szTemporary[132];
    uint8_t *pData = NULL;
    int nSize = 0;

    if (!HubSave_MakeFolder(szNewFolder))
        return 0;
    HubSave_MakeFullName(szOld, szOldFolder, szName);
    if (!SAVE_LoadDataAsNameAndKey(szOld, &pData, &nSize, szOldKey)) {
        MEM_Free(pData);
        return 0;
    }
    HubSave_MakeFullName(szNew, szNewFolder, szName);
    if (!SAVE_SaveDataAsNameAndKey(szNew, pData, nSize, szNewKey)) {
        MEM_Free(pData);
        return 0;
    }
    /* the original leaks the data here */
    MEM_Free(pData);
    CS_fsRemove(szOld, 1);
    CS_knlSprintk(szTemporary, "%s%s", szOld, ".tmp");
    if (FILE_IsExist(szTemporary))
        CS_fsRemove(szTemporary, 1);
    return 1;
}

/* 0x0012dad0 size 224: renames it to name.bak, or .bak1 to .bak99 */
int HubSave_BackupFile(const char *szName)
{
    char szBackup[128];
    int i;

    if (szName == NULL || strlen(szName) >= 0x78)
        return 0;
    CS_knlSprintk(szBackup, "%s.bak", szName);
    for (i = 1; FILE_IsExist(szBackup); i++) {
        if (i == 100)
            return 0;
        CS_knlSprintk(szBackup, "%s.bak%d", szName, i);
    }
    return CS_fsRename(szName, szBackup, 1) == 0;
}

/* 0x0012e290 size 1092: after a login the slots saved without one go to the
 * user's folder.
 * PORT: the original first looks for slot files of older app versions
 * (sub_0012e6d4: other folders, other keys); a PC install never had one. */
int HubSave_ProcessLogin(void)
{
    char szOldKey[HUBSAVE_KEY_SIZE];
    char szOldFolder[128];
    char szNewFolder[128];
    char szName[32];
    int nOldType, i;

    memcpy(szOldKey, HubSave_GetKey(), sizeof szOldKey);
    nOldType = HubSave_keyType;
    if (!HubSave_LoadKey() || !HubSave_GetFolderName(szOldKey, szOldFolder, sizeof szOldFolder) ||
        !HubSave_GetFolderName(HubSave_GetKey(), szNewFolder, sizeof szNewFolder) ||
        !HubSave_MakeFolder(szNewFolder))
        return 0;
    if ((nOldType == 1 || nOldType == HUBSAVE_KEY_DEVICE) && strcmp(szOldKey, HubSave_key) != 0) {
        for (i = 0; i < SAVE_SLOT_COUNT; i++) {
            CS_knlSprintk(szName, "save%d.dat", i);
            HubSave_MoveFile(szName, szOldFolder, szOldKey, szNewFolder, HubSave_key);
        }
    }
    return 1;
}

/* 0x0012df0c size 900: the key and the save folder at start-up.
 * PORT: without the search for files of older app versions, as above. */
void HubSave_ProcessInitialize(void)
{
    char szFolder[128];

    if (HubSave_LoadKey() && HubSave_GetFolderName(HubSave_GetKey(), szFolder, sizeof szFolder))
        HubSave_MakeFolder(szFolder);
}
