/* sdl_snd.c: the sound driver of the SDL build (camada 2): the 19 iSND* functions of eacsnd.dll on an SDL3 audio
   stream, interface in src/include/platform/sdl_plat.h (sdls_*). Contract: docs/platform/sound-contract.md (what eacsnd.dll does)
   and docs/platform/sound-game-contract.md (what the game passes and expects); plan: docs/platform/sound-plan.md.
   Compiled like sdl_plat.c (Open Watcom, -ei -zp4).

   The game mixes everything itself: the driver only pulls the mixed audio through callback 1 (mixer_render(out,
   frames)) and gives the sound engine its tick through callback 5 (snd_update_voices: envelopes, voice ends, the
   car engine), exactly 100 times per second of audio produced, each 1/100 s chunk rendered after its tick and
   never across a tick boundary (eacsnd 0x402940). serve (128 Hz timer thread, under the game's g_snd_cs) keeps the
   stream's queue at LATENCY_MS; SDL feeds the default device from it and follows device changes.

   No direct (DirectSound3D) buffers: eacsnd only offers them with hardware 3D, which no Windows since Vista has, and
   without them the game plays those sounds through its own mixer. So caps never reports 0x20000, create3dbuf returns
   0 and the other direct-buffer functions are no-ops. No EAX (fxinit -1) and no recording (stubs, as eacsnd). */
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "sdl_plat.h"

#define LATENCY_MS   40                 /* queued audio kept ahead of the device (plano-som.md, decision 2) */
#define MAX_FRAMES   4096               /* largest fill: 40 ms at 44100 Hz is 1764 frames */

typedef void (__stdcall *render_fn)(void *out, int frames);    /* cb1 = 0x548c04 -> mixer_render */
typedef void (__stdcall *voice_fn)(int voice);                 /* cb2 = 0x548be0 */
typedef void (__cdecl *tick_fn)(void);                         /* cb5 = 0x548c50 -> snd_update_voices */

static render_fn g_cb_render;
static voice_fn g_cb_voice;
static tick_fn g_cb_tick;

static int g_audio_up;                  /* SDL audio subsystem initialized */
static SDL_AudioStream *g_stream;       /* open between start and stop */
static int g_rate;                      /* frames per second */
static int g_shift;                     /* log2(bytes per frame) */
static int g_target;                    /* frames to keep queued */
static int g_tick_left;                 /* frames left in the current 1/100 s tick */
static int g_tick_n;                    /* ticks since start */
static int g_tick_acc;                  /* frames handed out over those ticks */
static int g_underruns;                 /* serve found the queue empty (the device starved) */
static unsigned char g_buf[MAX_FRAMES * 4];

/* caps bits (docs/platform/sound-contract.md, "The caps") */
#define CAPS_FORMATS 0x000f             /* u8 mono, u8 stereo, s16 mono, s16 stereo */
#define CAPS_RATES   0x3e00             /* 11025, 16000, 22050, 32000, 44100 */

static int audio_init(void)
{
    if (g_audio_up)
        return 1;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        sdlp_log("snd: SDL_Init(AUDIO): %s", SDL_GetError());
        return 0;
    }
    sdlp_log("snd: audio driver %s", SDL_GetCurrentAudioDriver());
    g_audio_up = 1;
    return 1;
}

static int __stdcall snd_dllversion(void)
{
    return 0x120005;
}

static int __stdcall snd_setfunctions(void *cb1, void *cb2, void *cb3, void *cb4, void *cb5, void *cb6, void *cb7,
                                      void *cb8)
{
    (void)cb3; (void)cb4; (void)cb6; (void)cb7; (void)cb8;
    g_cb_render = (render_fn)cb1;
    g_cb_voice = (voice_fn)cb2;
    g_cb_tick = (tick_fn)cb5;
    return 0;
}

/* fixed: SDL converts any of these to the device. SDL is not touched here: caps also runs on the main thread,
   possibly while the window thread runs SDL_Init; start and stop run on the window thread (message 0x8200 and
   window activation), and a missing device makes start fail, which turns the game's sound off */
static int __stdcall snd_caps(void *hwnd)
{
    (void)hwnd;
    return CAPS_FORMATS | CAPS_RATES;
}

static int __stdcall snd_stop(void)
{
    if (g_stream != NULL) {
        SDL_DestroyAudioStream(g_stream);   /* also closes the device opened with it */
        g_stream = NULL;
        sdlp_log("snd: stop (%d underruns, thread %u)", g_underruns, (unsigned)SDL_GetCurrentThreadID());
    }
    return 0;
}

/* opens the output in the format of caps, chosen in eacsnd's order; 0 ok, -1 failure */
static int __stdcall snd_start(int caps, void *hwnd)
{
    SDL_AudioSpec spec;

    (void)hwnd;
    snd_stop();
    if (!audio_init())
        return -1;
    if (caps & 0x800)
        g_rate = 22050;
    else if (caps & 0x400)
        g_rate = 16000;
    else if (caps & 0x1000)
        g_rate = 32000;
    else if (caps & 0x2000)
        g_rate = 44100;
    else if (caps & 0x200)
        g_rate = 11025;
    else {
        sdlp_log("snd: start 0x%x: no valid rate", caps);
        return -1;
    }
    if (caps & 0x8) {
        spec.format = SDL_AUDIO_S16;
        spec.channels = 2;
        g_shift = 2;
    } else if (caps & 0x2) {
        spec.format = SDL_AUDIO_U8;
        spec.channels = 2;
        g_shift = 1;
    } else if (caps & 0x4) {
        spec.format = SDL_AUDIO_S16;
        spec.channels = 1;
        g_shift = 1;
    } else if (caps & 0x1) {
        spec.format = SDL_AUDIO_U8;
        spec.channels = 1;
        g_shift = 0;
    } else {
        sdlp_log("snd: start 0x%x: no valid format", caps);
        return -1;
    }
    spec.freq = g_rate;
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (g_stream == NULL) {
        sdlp_log("snd: SDL_OpenAudioDeviceStream: %s", SDL_GetError());
        return -1;
    }
    g_target = (g_rate * LATENCY_MS / 1000 + 15) & ~15;
    g_tick_left = 0;
    g_tick_n = 0;
    g_tick_acc = 0;
    g_underruns = 0;
    SDL_ResumeAudioStreamDevice(g_stream);
    sdlp_log("snd: start 0x%x: %d Hz, %d channel(s), %d bits, %d frames queued (thread %u)", caps, g_rate,
             spec.channels, spec.format == SDL_AUDIO_S16 ? 16 : 8, g_target, (unsigned)SDL_GetCurrentThreadID());
    return 0;
}

/* renders `frames` frames into out: the tick before each 1/100 s of audio, chunks within a tick (eacsnd 0x402940) */
static void fill(unsigned char *out, int frames)
{
    int k;

    while (frames > 0) {
        if (g_tick_left <= 0) {
            g_tick_n++;
            g_cb_tick();
            g_tick_left = (int)(((unsigned)g_tick_n * (unsigned)g_rate / 100 - (unsigned)g_tick_acc) & 0xffffff0);
            g_tick_acc += g_tick_left;
            if (g_tick_n > 30000) {
                g_tick_n = 0;
                g_tick_acc = 0;
            }
        }
        k = g_tick_left < frames ? g_tick_left : frames;
        g_tick_left -= k;
        g_cb_render(out, k);
        out += k << g_shift;
        frames -= k;
    }
}

/* tops the queue up to g_target frames, in multiples of 16 frames as eacsnd; a no-op while stopped (the game's
   timer keeps calling it when the window is inactive) */
static void __stdcall snd_serve(void)
{
    int queued, need;

    if (g_stream == NULL)
        return;
    queued = SDL_GetAudioStreamQueued(g_stream);
    if (queued < 0)
        return;
    if (queued == 0 && g_tick_n > 0 && (++g_underruns <= 10 || g_underruns % 100 == 0))
        sdlp_log("snd: underrun %d (tick %d)", g_underruns, g_tick_n);
    need = (g_target - (queued >> g_shift) + 15) & ~15;
    if (need <= 0)
        return;
    if (need > MAX_FRAMES)
        need = MAX_FRAMES;
    fill(g_buf, need);
    SDL_PutAudioStreamData(g_stream, g_buf, need << g_shift);
}

static int __stdcall snd_mixlatency(void)
{
    int queued;

    if (g_stream == NULL || (queued = SDL_GetAudioStreamQueued(g_stream)) < 0)
        return 0;
    return (queued >> g_shift) * 1000 / g_rate;
}

static int __stdcall snd_fxinit(int env, int a, int b)
{
    (void)env; (void)a; (void)b;
    return -1;                          /* no EAX */
}

static int __stdcall snd_fxlevel(int voice, int level)
{
    (void)voice; (void)level;
    return -1;
}

static int __stdcall snd_create3dbuf(int a, int b, int c, int d, int e, int f, int g)
{
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g;
    return 0;                           /* no direct buffer: the game plays the sound through its mixer */
}

static int __stdcall snd_removebuf(int buf)
{
    (void)buf;
    return -1;
}

static int __stdcall snd_play3d(int buf, int voice, int loop, int rate, int vol, int fx, int ang, int elev)
{
    (void)buf; (void)voice; (void)loop; (void)rate; (void)vol; (void)fx; (void)ang; (void)elev;
    return -1;
}

static int __stdcall snd_pos3d(int voice, int ang, int elev)
{
    (void)voice; (void)ang; (void)elev;
    return 0;
}

static int __stdcall snd_vol(int voice, int vol)
{
    (void)voice; (void)vol;
    return 0;
}

static int __stdcall snd_rate(int voice, int rate)
{
    (void)voice; (void)rate;
    return 0;
}

/* as eacsnd: the game is told the voice is free */
static int __stdcall snd_stopbuf(int voice)
{
    g_cb_voice(voice);
    return 0;
}

static int __stdcall snd_recordstart(int a, int b, int c, int d)
{
    (void)a; (void)b; (void)c; (void)d;
    return -1;
}

static int __stdcall snd_recordpacket(int a)
{
    (void)a;
    return 0;
}

static int __stdcall snd_recordstop(void)
{
    return 0;
}

static const struct {
    const char *name;
    void *fn;
} g_exports[] = {
    {"_iSNDdllversion@0", (void *)snd_dllversion},
    {"_iSNDdirectsetfunctions@32", (void *)snd_setfunctions},
    {"_iSNDdirectcaps@4", (void *)snd_caps},
    {"_iSNDdirectstart@8", (void *)snd_start},
    {"_iSNDdirectstop@0", (void *)snd_stop},
    {"_iSNDdirectmixlatency@0", (void *)snd_mixlatency},
    {"_iSNDdirectfxinit@12", (void *)snd_fxinit},
    {"_iSNDdirectrecordstart@16", (void *)snd_recordstart},
    {"_iSNDdirectrecordpacket@4", (void *)snd_recordpacket},
    {"_iSNDdirectrecordstop@0", (void *)snd_recordstop},
    {"_iSNDdirectserve@0", (void *)snd_serve},
    {"_iSNDdirectcreate3dbuf@28", (void *)snd_create3dbuf},
    {"_iSNDdirectremovebuf@4", (void *)snd_removebuf},
    {"_iSNDdirectplay3d@32", (void *)snd_play3d},
    {"_iSNDdirectpos3d@12", (void *)snd_pos3d},
    {"_iSNDdirectvol@8", (void *)snd_vol},
    {"_iSNDdirectfxlevel@8", (void *)snd_fxlevel},
    {"_iSNDdirectrate@8", (void *)snd_rate},
    {"_iSNDdirectstopbuf@4", (void *)snd_stopbuf},
};

#ifdef NFS4_HEADLESS
/* the debugging session in the window (spec A14) stops and goes on: the device plays nothing, and asks for nothing */
void sdls_hold(int on)
{
    SDL_AudioStream *s = g_stream;

    if (s == NULL)
        return;
    if (on)
        SDL_PauseAudioStreamDevice(s);
    else
        SDL_ResumeAudioStreamDevice(s);
}
#endif

void *sdls_driver_load(void)
{
    sdlp_log("snd: SDL sound driver in place of eacsnd.dll");
    return (void *)1;
}

void *sdls_driver_proc(const char *name)
{
    size_t i;

    for (i = 0; i < sizeof(g_exports) / sizeof(g_exports[0]); i++)
        if (strcmp(g_exports[i].name, name) == 0)
            return g_exports[i].fn;
    sdlp_log("snd: no export %s", name);
    return NULL;
}

/* the audio subsystem stays up (it was initialized on the window thread; this runs on the main thread) */
void sdls_driver_unload(void)
{
    snd_stop();
}
