/* cs_audio.c - CSoundManager replacement: the j*Sound* helpers behind
 * CS_mda*, on SDL audio with stb_vorbis.
 *
 * Android used MediaPlayer for streaming sounds (BGM) and SoundPool for the
 * rest (SE). Here:
 *   - one SDL audio device (44.1 kHz stereo s16) with a software mixer;
 *   - a streaming sound keeps its Ogg file in memory and decodes on the fly
 *     (stb_vorbis_open_memory) in the audio callback;
 *   - a non-streaming sound is decoded completely at create time
 *     (stb_vorbis_decode_memory);
 *   - every sound has its own volume 0..100; CSoundManager.setVolume(v,
 *     streaming) sets the class volume and overwrites the volume of every
 *     sound of that class, as the Java code did.
 * Ids are small positive ints, -1 is failure (CSoundManager.soundCreate). If
 * no audio device can be opened (headless runs) everything still works,
 * silently. */
#include "cs_internal.h"
#include "platform/vfs.h"

#include <SDL.h>
#include <stdlib.h>
#include <string.h>

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#define TAG "cs_audio"
#define AUDIO_RATE 44100
#define MAX_SOUNDS 256

typedef enum { SND_STOPPED = 0, SND_PLAYING, SND_PAUSED } snd_state;

typedef struct {
    int          used;
    int          streaming;
    int          volume;     /* 0..100 */
    int          loop;
    snd_state    state;
    /* streaming */
    unsigned char *file;     /* whole Ogg file (owned) */
    int          file_size;
    stb_vorbis  *vorbis;
    short        sbuf[4096 * 2]; /* decoded stereo frames not yet mixed */
    int          sbuf_frames, sbuf_pos;
    int          stream_ended;
    /* non-streaming */
    short       *pcm;        /* interleaved, `channels` per frame */
    int          frames;
    int          channels;
    /* common */
    int          rate;
    uint64_t     pos_fp;     /* frame position, 48.16 (non-streaming); 32 bits hold only 1.5 seconds */
    uint32_t     frac;       /* resampler fraction (streaming) */
} cs_sound;

static cs_sound g_snd[MAX_SOUNDS];
static SDL_AudioDeviceID g_dev;
static int g_streamVolume = 100, g_seVolume = 100;
static int g_curStream = -1, g_curSE = -1;
static int g_audioInit;

static void lock(void)   { if (g_dev) SDL_LockAudioDevice(g_dev); }
static void unlock(void) { if (g_dev) SDL_UnlockAudioDevice(g_dev); }

static cs_sound *get(intptr_t id)
{
    if (id < 1 || id >= MAX_SOUNDS || !g_snd[id].used) return NULL;
    return &g_snd[id];
}

static int clamp100(intptr_t v) { return v < 0 ? 0 : v > 100 ? 100 : (int)v; }

/* ---- mixer ------------------------------------------------------------------ */

static void stream_refill(cs_sound *s)
{
    s->sbuf_pos = 0;
    s->sbuf_frames = stb_vorbis_get_samples_short_interleaved(s->vorbis, 2, s->sbuf,
                                                              (int)(sizeof s->sbuf / sizeof s->sbuf[0]));
    if (s->sbuf_frames == 0) {
        if (s->loop) {
            stb_vorbis_seek_start(s->vorbis);
            s->sbuf_frames = stb_vorbis_get_samples_short_interleaved(
                s->vorbis, 2, s->sbuf, (int)(sizeof s->sbuf / sizeof s->sbuf[0]));
        }
        if (s->sbuf_frames == 0) s->stream_ended = 1;
    }
}

static void mix_stream(cs_sound *s, int *acc, int frames)
{
    uint32_t step = (uint32_t)(((uint64_t)s->rate << 16) / AUDIO_RATE);
    for (int i = 0; i < frames; i++) {
        if (s->sbuf_pos >= s->sbuf_frames) {
            stream_refill(s);
            if (s->stream_ended) { s->state = SND_STOPPED; return; }
        }
        const short *f = &s->sbuf[s->sbuf_pos * 2];
        acc[2 * i]     += f[0] * s->volume / 100;
        acc[2 * i + 1] += f[1] * s->volume / 100;
        s->frac += step;
        s->sbuf_pos += (int)(s->frac >> 16);
        s->frac &= 0xffff;
    }
}

static void mix_static(cs_sound *s, int *acc, int frames)
{
    uint32_t step = (uint32_t)(((uint64_t)s->rate << 16) / AUDIO_RATE);
    for (int i = 0; i < frames; i++) {
        uint64_t idx = s->pos_fp >> 16;
        if (idx >= (uint64_t)s->frames) {
            if (!s->loop) { s->state = SND_STOPPED; s->pos_fp = 0; return; }
            s->pos_fp = 0;
            idx = 0;
        }
        const short *f = &s->pcm[idx * s->channels];
        int l = f[0], r = s->channels > 1 ? f[1] : f[0];
        acc[2 * i]     += l * s->volume / 100;
        acc[2 * i + 1] += r * s->volume / 100;
        s->pos_fp += step;
    }
}

/* The next frames of everything that plays, stereo s16. Not at the same time as the device. */
void cs_audio_mix(int16_t *out, int frames)
{
    static int acc[8192 * 2];
    while (frames > 0) {
        int n = frames > 8192 ? 8192 : frames;
        memset(acc, 0, (size_t)n * 2 * sizeof acc[0]);
        for (int i = 1; i < MAX_SOUNDS; i++) {
            cs_sound *s = &g_snd[i];
            if (!s->used || s->state != SND_PLAYING) continue;
            if (s->streaming) mix_stream(s, acc, n);
            else mix_static(s, acc, n);
        }
        for (int i = 0; i < n * 2; i++) {
            int v = acc[i];
            out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        out += n * 2;
        frames -= n;
    }
}

static void SDLCALL audio_callback(void *ud, Uint8 *stream, int len)
{
    (void)ud;
    cs_audio_mix((int16_t *)stream, len / 4);
}

int cs_audio_init(void)
{
    SDL_AudioSpec want, have;
    if (g_audioInit) return 0;
    g_audioInit = 1;
    if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        plat_log_warn(TAG, "no audio: %s", SDL_GetError());
        return -1;
    }
    SDL_zero(want);
    want.freq = AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audio_callback;
    g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!g_dev) {
        plat_log_warn(TAG, "cannot open audio device: %s", SDL_GetError());
        return -1;
    }
    SDL_PauseAudioDevice(g_dev, 0);
    plat_log_info(TAG, "audio %d Hz", have.freq);
    return 0;
}

static void sound_free(cs_sound *s)
{
    if (s->vorbis) stb_vorbis_close(s->vorbis);
    free(s->file);
    free(s->pcm);
    memset(s, 0, sizeof *s);
}

void cs_audio_shutdown(void)
{
    if (g_dev) { SDL_CloseAudioDevice(g_dev); g_dev = 0; }
    for (int i = 1; i < MAX_SOUNDS; i++)
        if (g_snd[i].used) sound_free(&g_snd[i]);
    g_audioInit = 0;
}

/* Focus loss: SDL keeps running, so pause the device itself. */
void cs_audio_pause_all(int paused)
{
    if (g_dev) SDL_PauseAudioDevice(g_dev, paused);
}

/* ---- CSoundManager ---------------------------------------------------------- */

/* 0x0027218c size 168 */
intptr_t jSoundCreate(const char *name, int streaming)
{
    size_t size = 0;
    unsigned char *data;
    int id;

    if (!g_audioInit) cs_audio_init();
    data = (unsigned char *)cs_asset_read_all(name, &size);
    if (!data) {
        plat_log_warn(TAG, "sound %s not found", name);
        return -1;
    }
    for (id = 1; id < MAX_SOUNDS && g_snd[id].used; id++) {}
    if (id == MAX_SOUNDS) { free(data); return -1; }

    cs_sound tmp;
    memset(&tmp, 0, sizeof tmp);
    tmp.streaming = streaming != 0;
    tmp.volume = streaming ? g_streamVolume : g_seVolume;
    if (tmp.streaming) {
        int err = 0;
        tmp.vorbis = stb_vorbis_open_memory(data, (int)size, &err, NULL);
        if (!tmp.vorbis) { free(data); plat_log_warn(TAG, "bad ogg %s (%d)", name, err); return -1; }
        tmp.file = data;
        tmp.file_size = (int)size;
        tmp.rate = (int)stb_vorbis_get_info(tmp.vorbis).sample_rate;
    } else {
        int channels = 0, rate = 0;
        short *pcm = NULL;
        int frames = stb_vorbis_decode_memory(data, (int)size, &channels, &rate, &pcm);
        free(data);
        if (frames <= 0 || !pcm) { plat_log_warn(TAG, "bad ogg %s", name); return -1; }
        tmp.pcm = pcm;
        tmp.frames = frames;
        tmp.channels = channels;
        tmp.rate = rate;
    }
    tmp.used = 1;
    lock();
    g_snd[id] = tmp;
    unlock();
    return id;
}

/* 0x002723e0 size 92 */
int jSoundDestroy(intptr_t id)
{
    cs_sound *s = get(id);
    if (!s) return 0;
    lock();
    sound_free(s);
    unlock();
    if (g_curStream == id) g_curStream = -1;
    if (g_curSE == id) g_curSE = -1;
    return 1;
}

/* 0x00272234 size 92: MediaPlayer.prepare; decoding is ready at create. */
int jSoundPrepare(intptr_t id) { return get(id) != NULL; }

/* 0x00272290 size 60 */
int jSoundPlay(intptr_t id, int loop)
{
    cs_sound *s = get(id);
    if (!s) return 0;
    if (s->streaming) g_curStream = (int)id; else g_curSE = (int)id;
    lock();
    s->loop = loop != 0;
    s->state = SND_PLAYING;
    s->pos_fp = 0;
    s->frac = 0;
    if (s->streaming) {
        stb_vorbis_seek_start(s->vorbis);
        s->sbuf_frames = s->sbuf_pos = 0;
        s->stream_ended = 0;
    }
    unlock();
    return 1;
}

/* 0x002722cc size 92 */
int jSoundPause(intptr_t id)
{
    cs_sound *s = get(id);
    if (!s) return 0;
    lock();
    if (s->state == SND_PLAYING) s->state = SND_PAUSED;
    unlock();
    return 1;
}

/* 0x00272328 size 92 */
int jSoundResume(intptr_t id)
{
    cs_sound *s = get(id);
    if (!s) return 0;
    lock();
    if (s->state == SND_PAUSED) s->state = SND_PLAYING;
    unlock();
    return 1;
}

/* 0x00272384 size 92 */
int jSoundStop(intptr_t id)
{
    cs_sound *s = get(id);
    if (!s) return 0;
    if (g_curStream == id) g_curStream = -1;
    else if (g_curSE == id) g_curSE = -1;
    lock();
    s->state = SND_STOPPED;
    s->pos_fp = 0;
    unlock();
    return 1;
}

/* The length in frames of the device, 0 for a stream */
int cs_audio_get_length(intptr_t id)
{
    const cs_sound *s = get(id);
    return s && s->rate ? (int)((int64_t)s->frames * AUDIO_RATE / s->rate) : 0;
}

int cs_audio_is_playing(intptr_t id)
{
    const cs_sound *s = get(id);
    return s && s->state == SND_PLAYING;
}

/* 0x002724a8 size 100 */
intptr_t jSoundGetVolume(intptr_t id)
{
    cs_sound *s = get(id);
    return s ? s->volume : -1;
}

/* 0x0027243c size 108 */
int jSoundSetVolume(intptr_t id, intptr_t volume)
{
    cs_sound *s = get(id);
    if (!s) return 0;
    s->volume = clamp100(volume);
    return 1;
}

/* 0x0027250c size 100 */
intptr_t jGetCurrentPlaying(int streaming) { return streaming ? g_curStream : g_curSE; }

/* 0x00272694 size 100 */
intptr_t jGetVolume(int streaming) { return streaming ? g_streamVolume : g_seVolume; }

/* 0x00272628 size 108 */
int jSetVolume(intptr_t volume, int streaming)
{
    int v = clamp100(volume);
    for (int i = 1; i < MAX_SOUNDS; i++)
        if (g_snd[i].used && g_snd[i].streaming == (streaming != 0)) g_snd[i].volume = v;
    if (streaming) g_streamVolume = v; else g_seVolume = v;
    return 1;
}

/* 0x002725cc size 92 */
void jStopAll(int streaming)
{
    lock();
    for (int i = 1; i < MAX_SOUNDS; i++)
        if (g_snd[i].used && g_snd[i].streaming == (streaming != 0)) {
            g_snd[i].state = SND_STOPPED;
            g_snd[i].pos_fp = 0;
        }
    unlock();
    if (streaming) g_curStream = -1; else g_curSE = -1;
}

/* 0x00272570 size 92 */
void jStopCurrent(int streaming)
{
    cs_sound *s = get(streaming ? g_curStream : g_curSE);
    if (!s) return;
    lock();
    s->state = SND_STOPPED;
    s->pos_fp = 0;
    unlock();
}

/* CFunction.startVibrate/stopVibrate: no motor on a PC. */
/* 0x0026ffa4 size 96 */
void jStartVibrate(intptr_t ms) { (void)ms; }
/* 0x00270004 size 80 */
void jStopVibrate(void) {}
