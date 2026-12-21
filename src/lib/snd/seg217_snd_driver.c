/* seg217: sound driver glue (eacsnd.dll loading, driver callbacks, start/stop of the driver). */
#include "nfs4.h"
#include <stdarg.h>
#include <stdio.h>
#include "plat_win32.h"
#if defined(NFS4_HEADLESS)
/* the headless build: the null sound driver of src/headless/headless.c, run by the deterministic clock */
void *hls_driver_load(void);
void *hls_driver_proc(const char *name);
void hls_driver_unload(void);
#define SND_DLL_LOAD()          ((HMODULE)hls_driver_load())
#define SND_DLL_PROC(name)      ((FARPROC)hls_driver_proc(name))
#define SND_DLL_FREE()          hls_driver_unload()
#else
#include "sdl_plat.h"
/* the SDL build: the driver functions come from src/platform/sdl_snd.c, not from eacsnd.dll */
#define SND_DLL_LOAD()          ((HMODULE)sdls_driver_load())
#define SND_DLL_PROC(name)      ((FARPROC)sdls_driver_proc(name))
#define SND_DLL_FREE()          sdls_driver_unload()
#endif


typedef int (__stdcall *fn_dllversion)(void);
typedef void (__stdcall *fn_setfunctions)(void *, void *, int, int, void *, void *, void *, void *);
typedef int (__stdcall *fn_caps)(void *);
typedef void (__stdcall *fn_serve)(void);
typedef int (__stdcall *fn_stopbuf)(int);
typedef int (__stdcall *win_msg_set_fn)(int, void *);
typedef int (__stdcall *fn_start)(int, void *);
typedef int (__stdcall *fn_stop)(void);
typedef void (*fn_cb_v)(void);
typedef void (*fn_cb_i)(int);

#define g_voice_type(i)     (*(char *)((char *)&DAT_009e6dc5 + (i) * 16))

/* driver callback: releases a voice state */
/* 0x548be0 */
void __stdcall snd_voice_update_thunk(int voice)
{
    sndeng_release_voice_state(voice);
}

/* driver callback: angles -> 3 pan gains */
/* 0x548bec */
void __stdcall snd_calc_pan_vector_thunk(unsigned int ang_a, unsigned int ang_b, float *out)
{
    sndeng_calc_pan_gains(ang_a, ang_b, out);
}

/* driver callback: renders nframes of the mix into out. spec R06 T08: it was assembly (orig_entries) */
/* 0x548c04 */
void __stdcall snd_drv_render_cb(void *out, int nframes)
{
    mixer_render(out, nframes);
}

/* driver callback: debug printf + fflush(0x5c4556) */
/* 0x548c14 */
void plat_wprintf_flush(char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vprintf(fmt, ap);                        /* the original: its own vprintf(fmt, pointer to the arg pointer) */
    va_end(ap);
    fflush((FILE *)NFS4_STDOUT);
}

/* driver callback: runs g_snd_update_cb (snd_update_voices). spec R06 T08: it was assembly (orig_entries) */
/* 0x548c50 */
void __stdcall snd_drv_update_cb(void)
{
    (*(fn_cb_v *)&g_snd_update_cb)();
}

/* driver callback: decodes `count` frames of s16 / u8 / XA ADPCM source into a float scratch buffer,
   optionally duplicates mono to stereo, then converts the float frames to s16 mono in dst.
   Reproduced bug: with skip > 0 the shifted pointer is passed to VirtualFree (fails). */
/* 0x548c58 */
int __stdcall snd_decode_to_pcm16(unsigned char *src, int mode, int channels, int skip, int end,
                                  int count, short *dst, int no_output, int unused)
{
    float *buf, *p;
    int st[PSIZE(XaStereoSt) / 4];   /* the decoder state (XaMonoSt or XaStereoSt, R09b) */
    int i;

    (void)unused;
    buf = (float *)VM_ALLOC(NULL, count * 8 + 20000, 0x3000, 4);
    p = buf;
    if (mode == 0) {
        mixer_convert_s16_to_float(count * channels, (short *)src, buf);
    } else if (mode == 2) {
        mixer_convert_u8_to_float(count * channels, src, buf);
    } else if (mode == 3) {
        if (channels == 1) {
            st[0] = count;
            st[1] = 0;
            st[2] = 0;
            *(unsigned char **)PSLOT(XaMonoSt, st, 0xc) = src;     /* pointer slots of the decoder state (R09b) */
            *(float **)PSLOT(XaMonoSt, st, 0x10) = buf;
            mixer_decode_xa_adpcm_mono(st);
        } else if (channels == 2) {
            st[0] = count;
            st[1] = 0;
            st[2] = 0;
            st[3] = 0;
            st[4] = 0;
            *(unsigned char **)PSLOT(XaStereoSt, st, 0x14) = src;
            *(float **)PSLOT(XaStereoSt, st, 0x18) = buf;
            mixer_decode_xa_adpcm_stereo(st);
        }
    }
    if (channels == 1) {
        /* mono -> stereo, backwards in place */
        for (i = count - 1; i >= 0; i--) {
            buf[i * 2 + 1] = buf[i];
            *(unsigned int *)&buf[i * 2] = *(unsigned int *)&buf[i];
        }
    }
    if (end > 0) {
        p = (float *)((char *)buf + skip * 8);
        count = end - skip + 1;
    }
    if (no_output == 0)
        mixer_float_stereo_to_s16_mono(count, p, dst);
    VM_FREE(p, 0, 0x8000);
    return 0;
}

/* g_abort_cb1 while the driver runs (fatal_error): leaves the sound critical section as many times as
   g_snd_lock_depth says (a signed byte). spec R06 T08: it was assembly (orig_entries) */
/* 0x548dac */
void snd_abort_unlock(void)
{
    while ((signed char)g_snd_lock_depth > 0) {
        g_snd_lock_depth--;
        CS_LEAVE_IAT(g_snd_cs);
    }
}

/* the window activate callback while the driver runs: restarts the driver (active) or stops it, under the
   sound critical section. spec R06 T08: it was assembly (orig_entries) */
/* 0x548dd8 */
void snd_on_activate(int active)
{
    CS_ENTER_IAT(g_snd_cs);
    if (active != 0)
        ((fn_start)p_iSNDdirectstart)(g_snd_drv_flags, win_get_hwnd());
    else
        ((fn_stop)p_iSNDdirectstop)();
    CS_LEAVE_IAT(g_snd_cs);
}

/* loads eacsnd.dll, checks its version (0x120005), hands it the callbacks and fetches its exports.
   Returns 0 ok (also when already loaded), -1 load/version-export failure, -11 wrong version. */
/* 0x548e2c */
int snd_load_driver(void)
{
    FARPROC fp;

    if ((*(HMODULE *)&g_snd_driver_module) != NULL)
        return 0;
    (*(HMODULE *)&g_snd_driver_module) = SND_DLL_LOAD();
    if ((*(HMODULE *)&g_snd_driver_module) == NULL)
        return -1;
    fp = SND_DLL_PROC("_iSNDdllversion@0");
    if (fp == NULL)
        return -1;
    if (((fn_dllversion)fp)() != 0x120005)
        return -11;
    fp = SND_DLL_PROC("_iSNDdirectsetfunctions@32");
    ((fn_setfunctions)fp)((void *)(uintptr_t)snd_drv_render_cb, (void *)(uintptr_t)snd_voice_update_thunk, 0, 0,
                          (void *)(uintptr_t)snd_drv_update_cb, (void *)(uintptr_t)plat_wprintf_flush,
                          (void *)(uintptr_t)snd_calc_pan_vector_thunk, (void *)(uintptr_t)snd_decode_to_pcm16);
    p_iSNDdirectcaps = (void *)SND_DLL_PROC("_iSNDdirectcaps@4");
    p_iSNDdirectstart = (void *)SND_DLL_PROC("_iSNDdirectstart@8");
    p_iSNDdirectstop = (void *)SND_DLL_PROC("_iSNDdirectstop@0");
    p_iSNDdirectmixlatency = (void *)SND_DLL_PROC("_iSNDdirectmixlatency@0");
    p_iSNDdirectfxinit = (void *)SND_DLL_PROC("_iSNDdirectfxinit@12");
    p_iSNDdirectrecordstart = (void *)SND_DLL_PROC("_iSNDdirectrecordstart@16");
    p_iSNDdirectrecordpacket = (void *)SND_DLL_PROC("_iSNDdirectrecordpacket@4");
    p_iSNDdirectrecordstop = (void *)SND_DLL_PROC("_iSNDdirectrecordstop@0");
    p_iSNDdirectserve = (void *)SND_DLL_PROC("_iSNDdirectserve@0");
    p_iSNDdirectcreate3dbuf = (void *)SND_DLL_PROC("_iSNDdirectcreate3dbuf@28");
    p_iSNDdirectremovebuf = (void *)SND_DLL_PROC("_iSNDdirectremovebuf@4");
    p_iSNDdirectplay3d = (void *)SND_DLL_PROC("_iSNDdirectplay3d@32");
    p_iSNDdirectpos3d = (void *)SND_DLL_PROC("_iSNDdirectpos3d@12");
    p_iSNDdirectvol = (void *)SND_DLL_PROC("_iSNDdirectvol@8");
    p_iSNDdirectfxlevel = (void *)SND_DLL_PROC("_iSNDdirectfxlevel@8");
    p_iSNDdirectrate = (void *)SND_DLL_PROC("_iSNDdirectrate@8");
    p_iSNDdirectstopbuf = (void *)SND_DLL_PROC("_iSNDdirectstopbuf@4");
    return 0;
}

/* FreeLibrary(eacsnd.dll) and clear the handle */
/* 0x549068 */
int snd_unload_driver(void)
{
    if ((*(HMODULE *)&g_snd_driver_module) != NULL)
        SND_DLL_FREE();
    (*(HMODULE *)&g_snd_driver_module) = NULL;
    return 0;
}

/* loads the driver and returns its capability bits (| 0x10000 when > 0), -1 when it cannot load */
/* 0x54909c */
unsigned int snd_open_driver_get_caps(void)
{
    unsigned int caps;

    if (g_snd_update_cb == 0)
        g_snd_update_cb = (uintptr_t)snd_update_voices;        /* snd_update_voices */
    if (snd_load_driver() < 0)
        return 0xffffffff;
    caps = ((fn_caps)p_iSNDdirectcaps)(win_get_hwnd());
    if ((int)caps > 0)
        caps |= 0x10000;
    return caps;
}

/* 0x5490e0 */
int snd_return_zero(void)
{
    return 0;
}

/* 0x5490e4 */
int snd_set_word_9e6d72(short v)
{
    g_snd_word_9e6d72 = v;
    return 0;
}

/* runs the driver's serve function under the sound critical section */
/* 0x5490f0 */
void snd_serve_locked(void)
{
    CS_ENTER((*(CRITICAL_SECTION * *)&g_snd_cs));
    ((fn_serve)p_iSNDdirectserve)();
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_snd_cs));
}

/* the handler of window message 0x8200 (snd_start_driver / snd_stop_driver), run by the window thread.
   lparam != 0: stops the driver (timer and activate callbacks off). 0: checks the driver's caps for the window,
   picks the mix rate from the flags of g_snd_start_arg (0x800 22050, 0x400 16000, 0x1000 32000, 0x2000 44100,
   0x200 11025, none: -8), registers snd_shutdown at exit once, starts the mixer and the driver, and arms the
   timer (snd_serve_locked) and the activate callback (snd_on_activate). Leaves the result in
   g_snd_thread_result (0 ok, caps <= 0, -8 or the driver's error) and sets g_snd_thread_flag.
   spec R06 T08: it was assembly (orig_entries) */
/* 0x549118 */
int __stdcall snd_on_driver_msg(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    int flags, caps;
    unsigned short rate;

    (void)ctx; (void)msg; (void)wparam; (void)result;
    if (lparam != 0) {
        if (g_snd_timer_armed != 0) {
            g_snd_timer_armed = 0;
            timer_set_callback(0);
        }
        if (g_snd_activate_set != 0) {
            win_set_activate_callback(NULL);
            g_snd_activate_set = 0;
        }
        ((fn_stop)p_iSNDdirectstop)();
        g_snd_thread_result = 0;
        MEM_PUBLISH();
        g_snd_thread_flag = 1;
        return 0;
    }
    flags = g_snd_start_arg;
    caps = ((fn_caps)p_iSNDdirectcaps)(hwnd);
    if (caps <= 0) {
        g_snd_thread_result = caps;
        MEM_PUBLISH();
        g_snd_thread_flag = 1;
        return 0;
    }
    if (flags & 0x800)
        rate = 22050;
    else if (flags & 0x400)
        rate = 16000;
    else if (flags & 0x1000)
        rate = 32000;
    else if (flags & 0x2000)
        rate = 44100;
    else if (flags & 0x200)
        rate = 11025;
    else {
        g_snd_thread_result = -8;
        MEM_PUBLISH();
        g_snd_thread_flag = 1;
        return 0;
    }
    g_mix_rate = rate;
    g_snd_drv_flags = flags;
    if (g_snd_exit_registered == 0) {
        plat_register_exit_handler((void *)(uintptr_t)snd_shutdown);
        g_snd_exit_registered = 1;
    }
    mixer_init(g_snd_drv_flags, (void *)(uintptr_t)sndeng_release_voice_state);
    if (g_snd_pre_start_cb != NULL)
        (*(fn_cb_i *)&g_snd_pre_start_cb)(DAT_009f0338);
    g_snd_thread_result = ((fn_start)p_iSNDdirectstart)(flags, hwnd);
    if (g_snd_thread_result >= 0) {
        if (g_snd_timer_armed == 0) {
            timer_set_callback(snd_serve_locked);
            g_snd_timer_armed = 1;
        }
        if (g_snd_activate_set == 0) {
            win_set_activate_callback((void *)(uintptr_t)snd_on_activate);
            g_snd_activate_set = 1;
        }
        g_snd_thread_result = 0;
    }
    MEM_PUBLISH();
    g_snd_thread_flag = 1;
    return 0;
}

int __stdcall win_msg_handler_set(int, void *);
/* loads the driver and starts its worker through window message 0x8200, waiting for the reply flag.
   -1 load failure, -16 no timer rate / no window */
/* 0x5492b8 */
int snd_start_driver(int a)
{
    g_snd_start_arg = a;
    g_abort_cb1 = (uintptr_t)snd_abort_unlock;
    if (snd_load_driver() < 0)
        return -1;
    if (g_timer_rate_hz != 0 && win_get_hwnd() != 0) {
        ((win_msg_set_fn)(uintptr_t)win_msg_handler_set)(0x8200, (void *)(uintptr_t)snd_on_driver_msg);
        g_snd_thread_flag = 0;
        win_post_msg(0x8200, 0, 0, 0);
        while (g_snd_thread_flag == 0)
            thread_sleep(0);
        MEM_CONSUME();
        return g_snd_thread_result;
    }
    return -16;
}

/* asks the worker to stop (0x8200, 1) or tears the timer/activate callbacks down directly,
   unloads the driver and returns the worker result */
/* 0x54933c */
int snd_stop_driver(void)
{
    g_snd_thread_flag = 0;
    if (win_post_msg(0x8200, 1, 0, 0) != 0) {
        while (g_snd_thread_flag == 0)
            thread_sleep(0);
        MEM_CONSUME();
    } else {
        if (g_snd_timer_armed != 0) {
            g_snd_timer_armed = 0;
            timer_set_callback(0);
        }
        if (g_snd_activate_set != 0) {
            win_set_activate_callback(NULL);
            g_snd_activate_set = 0;
        }
        g_snd_thread_result = 0;
    }
    snd_unload_driver();
    g_abort_cb1 = 0;
    return g_snd_thread_result;
}

/* an empty function (a lone `ret` at the end of snd_stop_driver), called by snd_update_all. spec R06 T08: it was
   assembly (orig_entries) */
/* 0x54937c */
void snd_stop_driver_nop(void)
{
}

/* voice types 0..2 are mixed locally, type 3 belongs to the driver, others are invalid (-7) */
/* 0x5493c0 */
int snd_stop_buffer(int idx)
{
    char t = g_voice_type(idx);

    if (t == 0 || t == 1 || t == 2)
        return mixer_stop_channel(idx);
    if (t != 3)
        return -7;
    return ((fn_stopbuf)p_iSNDdirectstopbuf)(idx);
}
