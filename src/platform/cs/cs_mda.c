/* cs_mda.c - CS_mda*: media API. The sound calls forward to the j*Sound*
 * helpers (cs_audio.c); the legacy "clip" API (MMF clips of the feature-phone
 * era) is empty in the Android build and stays empty here. Results: 0 on
 * success, -9 (CS_E_INVALID) when the helper reports failure. */
#include "cs_internal.h"

static intptr_t ok_or_invalid(int ok) { return ok ? 0 : CS_E_INVALID; }

/* SoundSystem error (-7..0) -> CS error, the table at 0xd0550. */
static const intptr_t kSoundSystemError[8] = { -3, -17, -9, -9, -9, -16, -1, 0 };

/* 0x00269c8c size 8 */
intptr_t CS_mdaClipCreate(void) { return 0; }
/* 0x00269c94 size 8 */
intptr_t CS_mdaClipFree(void) { return 0; }
/* 0x00269c9c size 8 */
intptr_t CS_mdaClipClearData(void) { return 0; }
/* 0x00269ca4 size 8 */
intptr_t CS_mdaClipPutData(intptr_t clip, const void *data, intptr_t size)
{
    (void)clip; (void)data;
    return size;
}
/* 0x00269cac size 8 */
intptr_t CS_mdaClipPutDataEx(void) { return 0; }

/* 0x00269cb4 size 168
 * Reads the file into a scratch buffer and drops it (there is no clip player);
 * returns `size` if anything could be read. */
intptr_t CS_mdaClipPutDataByFile(intptr_t clip, const char *name, intptr_t size, intptr_t access)
{
    intptr_t fd, n;
    void *buf;

    if (!clip || !name || size < 1) return CS_E_INVALID;
    fd = CS_fsOpen(name, CS_FS_READ, access);
    if (fd < 1) return CS_E_ERROR;
    buf = CS_GETDPTR(CS_knlCalloc_Internal((size_t)size));
    if (!buf) {
        CS_fsClose(fd);
        return CS_E_ERROR;
    }
    n = CS_fsRead(fd, buf, (size_t)size);
    CS_knlFree_Internal(buf);
    CS_fsClose(fd);
    return n < 1 ? CS_E_ERROR : size;
}

/* 0x00269d5c size 8 */
intptr_t CS_mdaClipGetVolume(void) { return 0; }
/* 0x00269d64 size 8 */
intptr_t CS_mdaClipGetVolumeEx(void) { return 0; }
/* 0x00269d6c size 4 */
void CS_mdaClipSetVolume(void) {}
/* 0x00269d70 size 4 */
void CS_mdaClipSetVolumeEx(void) {}
/* 0x00269d74 size 8 */
intptr_t CS_mdaPlay(void) { return 0; }
/* 0x00269d7c size 8 */
intptr_t CS_mdaPause(void) { return 0; }
/* 0x00269d84 size 8 */
intptr_t CS_mdaResume(void) { return 0; }
/* 0x00269d8c size 8 */
intptr_t CS_mdaStop(void) { return 0; }

/* 0x00269d94 size 36 */
intptr_t CS_mdaVibrator(intptr_t on, intptr_t ms)
{
    if (on > 0) jStartVibrate(ms);
    return 0;
}

/* 0x00269db8 size 8 */
intptr_t CS_mdaSetMuteState(void) { return CS_E_ERROR; }
/* 0x00269dc0 size 8 */
intptr_t CS_mdaGetMuteState(void) { return 0xf0; }

/* 0x00269dc8 size 36 */
intptr_t CS_mdaGetErrorFromSoundSystemError(intptr_t err)
{
    if ((uintptr_t)(err + 7) < 8) return kSoundSystemError[err + 7];
    return CS_E_ERROR;
}

/* 0x00269dec size 64: *id_out = id; 0 on success, -1 if the id is negative. */
intptr_t CS_mdaSoundCreate(intptr_t *id_out, const char *name, intptr_t unused1, intptr_t unused2,
                           int streaming)
{
    (void)unused1; (void)unused2;
    if (!id_out || !name) return CS_E_INVALID;
    intptr_t id = jSoundCreate(name, streaming);
    *id_out = id;
    return id < 0 ? -1 : 0;
}

/* 0x00269e2c size 32 */
intptr_t CS_mdaSoundDestroy(intptr_t id) { return ok_or_invalid(jSoundDestroy(id)); }
/* 0x00269e4c size 32 */
intptr_t CS_mdaSoundPrepare(intptr_t id) { return ok_or_invalid(jSoundPrepare(id)); }
/* 0x00269e6c size 32 */
intptr_t CS_mdaSoundPlay(intptr_t id, int loop) { return ok_or_invalid(jSoundPlay(id, loop)); }
/* 0x00269e8c size 32 */
intptr_t CS_mdaSoundPause(intptr_t id) { return ok_or_invalid(jSoundPause(id)); }
/* 0x00269eac size 32 */
intptr_t CS_mdaSoundResume(intptr_t id) { return ok_or_invalid(jSoundResume(id)); }
/* 0x00269ecc size 32 */
intptr_t CS_mdaSoundStop(intptr_t id) { return ok_or_invalid(jSoundStop(id)); }

/* Getter pattern shared by GetCurrentPlaying/GetVolume/SoundGetVolume:
 * -9 for a NULL out pointer or a -1 answer, else 0 (or -1 if negative). */
static intptr_t getter_result(intptr_t v)
{
    if (v == -1) return CS_E_INVALID;
    return v < 0 ? -1 : 0;
}

/* 0x00269eec size 64 */
intptr_t CS_mdaGetCurrentPlaying(intptr_t *id_out, int streaming)
{
    if (!id_out) return CS_E_INVALID;
    *id_out = jGetCurrentPlaying(streaming);
    return getter_result(*id_out);
}

/* 0x00269f2c size 4 */
void CS_mdaStopCurrent(int streaming) { jStopCurrent(streaming); }
/* 0x00269f30 size 4 */
void CS_mdaStopAll(int streaming) { jStopAll(streaming); }

/* 0x00269f34 size 64 */
intptr_t CS_mdaGetVolume(intptr_t *vol_out, int streaming)
{
    if (!vol_out) return CS_E_INVALID;
    *vol_out = jGetVolume(streaming);
    return getter_result(*vol_out);
}

/* 0x00269f74 size 32 */
intptr_t CS_mdaSetVolume(intptr_t vol, int streaming) { return ok_or_invalid(jSetVolume(vol, streaming)); }

/* 0x00269f94 size 60 */
intptr_t CS_mdaSoundGetVolume(intptr_t id, intptr_t *vol_out)
{
    if (!vol_out) return CS_E_INVALID;
    *vol_out = jSoundGetVolume(id);
    return getter_result(*vol_out);
}

/* 0x00269fd0 size 32 */
intptr_t CS_mdaSoundSetVolume(intptr_t id, intptr_t vol) { return ok_or_invalid(jSoundSetVolume(id, vol)); }

/* 0x00269ff0 size 4 */
void CS_mdaRun(void) { jRun(); }

/* 0x002726f8 size 4: CSoundManager had no per-tick work. */
void jRun(void) {}
