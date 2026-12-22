/* NetworkStoreConfirm: the store purchase waiting for its confirmation. */
#include "game/sys/storeconfirm.h"

#include <stdlib.h>
#include <string.h>

#include "game/core/encrypt.h"
#include "game/core/util.h"
#include "platform/cs/cs.h"

#define STORECONFIRM_FILE "StoreConFirm.sav"

static int64_t s_nConfirm; /* 0x30e370 */

/* 0x2182f4 size 40 */
int NetworkStoreConfirm_Check(void)
{
    return CS_fsIsExist(STORECONFIRM_FILE, 1) == 0;
}

/* 0x21831c size 252. The original trusts the file size; a file of another
 * size is ignored here. */
int64_t *NetworkStoreConfirm_Load(void)
{
    CS_FileAttribute attribute = { 0 };
    uint8_t aBuffer[sizeof s_nConfirm + ENCRYPT_TRAILER_SIZE] = { 0 };
    intptr_t hFile;

    s_nConfirm = 0;
    CS_fsFileAttribute(STORECONFIRM_FILE, &attribute, 1);
    if (attribute.size != (int64_t)sizeof aBuffer)
        return &s_nConfirm;
    hFile = CS_fsOpen(STORECONFIRM_FILE, 1, 1);
    CS_fsSeek(hFile, 0, 0);
    CS_fsRead(hFile, aBuffer, sizeof aBuffer);
    CS_fsClose(hFile);
    ENCRYPT_Process2(aBuffer, sizeof s_nConfirm, 1, UTIL_GetUDID());
    memcpy(&s_nConfirm, aBuffer, sizeof s_nConfirm);
    return &s_nConfirm;
}

/* 0x218418 size 152 */
void NetworkStoreConfirm_Save(int64_t nConfirm)
{
    uint8_t aBuffer[sizeof s_nConfirm + ENCRYPT_TRAILER_SIZE] = { 0 };
    intptr_t hFile = CS_fsOpen(STORECONFIRM_FILE, 4, 1);

    CS_fsSeek(hFile, 0, 0);
    s_nConfirm = nConfirm;
    memcpy(aBuffer, &nConfirm, sizeof nConfirm);
    ENCRYPT_Process2(aBuffer, sizeof nConfirm, 0, UTIL_GetUDID());
    CS_fsWrite(hFile, aBuffer, sizeof aBuffer);
    CS_fsClose(hFile);
}

/* 0x2184b0 size 68 */
void NetworkStoreConfirm_Remove(void)
{
    if (CS_fsIsExist(STORECONFIRM_FILE, 1) == 0)
        CS_fsRemove(STORECONFIRM_FILE, 1);
}
