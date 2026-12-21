/* seg216: multimedia timer (winmm timeSetEvent) and its worker threads: 16.16 fixed-point tick accumulator,
   up to 8 tick callbacks (tickreg table), user callback thread. */
#include "nfs4.h"
#include "sdl_plat.h"           /* camada 2: the tick from an SDL timer (docs/platform/timer.md) */

/* ---- Win32 imports, called through the game's import table ---- */
typedef unsigned int (__stdcall *iat_tick_fn)(void);                                   /* GetTickCount */
typedef unsigned int (__stdcall *iat_u_fn)(unsigned int);                              /* timeBeginPeriod/timeEndPeriod/timeKillEvent */
typedef unsigned int (__stdcall *iat_caps_fn)(void *, unsigned int);                   /* timeGetDevCaps */
typedef unsigned int (__stdcall *iat_setev_fn)(unsigned int, unsigned int, void *, unsigned int, unsigned int); /* timeSetEvent */

typedef void (*vfn_t)(void);

/* pointer slots in the data block (R09a): the user callback and the clear hook read by fatal_error */
#define USER_CB     (*(void **)&g_timer_user_callback)
#define CLEAR_HOOK  (*(void **)&g_abort_cb3)

/* timer thread: every wake-up adds one tick, scales the elapsed ms to PIT ticks and runs the tick callbacks */
/* 0x5486c0 */
void timer_thread_main(void)
{
    unsigned int prev = TICKS_IAT();
    int acc = 0;
    int i;

    g_timer_event = event_create();
    for (;;) {
        event_wait(g_timer_event);
        if (g_running == 0)
            break;
        g_ticks++;
        g_ms_count++;
        sdlp_tick_probe();
        {
            unsigned int now = TICKS_IAT();
            acc += (int)(now - prev) * 0x4a9;
            prev = now;
        }
        if (acc > 0xffff) {
            g_pit_accum += acc >> 16;
            acc &= 0xffff;
        }
        for (i = 0; i < 8; i++)
            if ((((vfn_t *)&g_tickreg))[i] != 0)
                (((vfn_t *)&g_tickreg))[i]();
    }
    event_close(g_timer_event);
    g_timer_event = 0;
    g_timer_rate_hz = 0;
}

/* user-callback thread: runs the user callback, then sleeps on its event, until the callback is cleared */
/* 0x548770 */
void timer_callback_thread_main(void)
{
    g_cb_event = event_create();
    if (USER_CB != 0) {
        do {
            ((void (*)(void))USER_CB)();
            event_wait(g_cb_event);
        } while (USER_CB != 0);
    }
    event_close(g_cb_event);
    g_cb_event = 0;
}

/* set (or clear) the user callback; starts the callback thread on demand, or wakes it so it can end */
/* 0x5487c0 */
void timer_set_callback(void *fn)
{
    USER_CB = fn;
    if (fn != 0 && g_cb_event == 0) {
        thread_create((void *)timer_callback_thread_main, 0, 3, -1, (&g_cbthread));
        if (g_cb_event != 0)
            return;
        do {
            thread_sleep(0);
        } while (g_cb_event == 0);
        return;
    }
    if (USER_CB != 0)
        return;
    if (g_cb_event == 0)
        return;
    event_set(g_cb_event);
    if (g_cb_event == 0)
        return;
    do {
        thread_sleep(0);
    } while (g_cb_event != 0);
}

static int timer_sdl_fire(void);

/* timeSetEvent callback (stdcall, 5 args unused): accumulates the period, re-arms a one-shot timeSetEvent
   with the delay left until the next due time, wakes the threads */
/* 0x548850 */
void __stdcall timer_mm_callback(unsigned int id, unsigned int msg, unsigned int user, unsigned int dw1, unsigned int dw2)
{
    /* no winmm timer in the SDL build (spec R03 T05): the SDL timer calls timer_sdl_fire, which wakes the threads */
    (void)id; (void)msg; (void)user; (void)dw1; (void)dw2;
    timer_sdl_fire();
}

/* the SDL clock: sdlp_timer_start calls this every period, on an absolute schedule (it re-arms itself, so the
   due-time bookkeeping of timer_mm_callback is not needed); wakes the threads as timer_mm_callback does */
static int timer_sdl_fire(void)
{
    if (g_running == 0)
        return 0;
    if (g_timer_event != 0 && g_timer_pause_count == 0)
        event_set(g_timer_event);
    if (g_cb_event != 0)
        event_set(g_cb_event);
    timer_wake_thread();
    return 1;
}

/* decrement the pause counter if nonzero */
/* 0x548960 */
void timer_dec_pause(void)
{
    if (g_timer_pause_count != 0)
        g_timer_pause_count--;
}

/* stop the multimedia timer, wait until the timer thread has ended, clear the state */
/* 0x548980 */
void timer_stop(void)
{
    if (g_running != 0) {
        unsigned int id = g_timer_mm_id;

        g_running = 0;
        g_timer_rate_hz = 0;
        if (id != 0) {
            sdlp_timer_stop((int)id);
        }
        if (g_timer_event != 0)
            event_set(g_timer_event);
        while (g_timer_mm_id != 0 && g_timer_event != 0)
            thread_sleep(1);
    }
    g_timer_pause_count = 0;
    g_resolution = 0;
    g_timer_mm_id = 0;
    g_abort_cb3 = 0;
    g_frac = 0;
}

/* start the timer at rate_hz (1..10000, else 100): above 1000 Hz only the state is set up (no thread) */
/* 0x548a20 */
void timer_start(int rate_hz)
{
    int start;
    unsigned int deadline;

    timer_stop();
    if (rate_hz == 0 || rate_hz < 1 || rate_hz > 10000)
        rate_hz = 100;
    g_period16 = 0x3e80000 / rate_hz;
    g_frac = 0;
    g_ticks = 0;
    g_pit_accum = 0;
    g_resolution = 1;
    if ((unsigned int)g_period16 < 0x10000u) {
        g_running = 0;
        g_timer_rate_hz = 0;
        return;
    }
    if (thread_create((void *)timer_thread_main, 0, 2, -1, (&g_timer_thread)) == 0) {
        g_running = 0;
        g_timer_rate_hz = 0;
        return;
    }
    plat_register_exit_handler((void *)(uintptr_t)timer_stop);
    g_timer_rate_hz = rate_hz;
    g_running = rate_hz;
    if (g_timer_mm_id == 0) {
        int saved = g_timer_pause_count;

        g_timer_pause_count = 1;                /* as the original's first call: wake all but the tick thread */
        timer_sdl_fire();
        g_timer_pause_count = saved;
        g_timer_mm_id = sdlp_timer_start(rate_hz, timer_sdl_fire);
        if (g_timer_mm_id == 0) {
            g_timer_rate_hz = 0;
            g_running = 0;
        }
    }
    start = g_ticks;
    deadline = TICKS_IAT() + g_timer_rate_hz * 5;
    while (TICKS_IAT() < deadline && start == g_ticks)
        thread_sleep(1);
    if (start == g_ticks)
        timer_stop();
    if (g_timer_rate_hz != 0)
        CLEAR_HOOK = (void *)tickreg_clear;
}
