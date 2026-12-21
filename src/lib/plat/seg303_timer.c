/* seg303: background callback timer thread: up to 8 callbacks run under a critical section each time the event of
   the thread is signalled (the signal comes from timer_mm_callback via timer_wake_thread). */
#include "nfs4.h"

typedef unsigned int (__stdcall *iat_tick_fn)(void);        /* GetTickCount */
typedef void (__stdcall *iat_vp_fn)(void *);                /* Enter/LeaveCriticalSection */

typedef void (*vfn_t)(void);

/* 0x556150 */
unsigned int timer_get_tick_ms(void)
{
    return TICKS_IAT();
}

/* thread body: wait for the event, run the callbacks under the lock, until g_quit */
/* 0x556160 */
void timer_thread_proc(void)
{
    g_event = event_create();
    if (g_timer_quit == 0) {
        do {
            event_wait(g_event);
            CS_ENTER_IAT(g_timer_cs);
            if ((((vfn_t *)&g_timer_callbacks))[0] != 0) {
                int i = 0;

                do {
                    (((vfn_t *)&g_timer_callbacks))[i++]();
                } while (i < 8 && (((vfn_t *)&g_timer_callbacks))[i] != 0);
            }
            CS_LEAVE_IAT(g_timer_cs);
        } while (g_timer_quit == 0);
    }
    event_close(g_event);
    g_event = 0;
}

/* stop the thread (waits for it unless called from it) and destroy the lock */
/* 0x5561e0 */
void timer_shutdown(void)
{
    if (g_timer_cs == 0)
        return;
    g_timer_quit = 1;
    event_set(g_event);
    if (thread_is_current((&g_thread)) == 0)
        event_wait(*(void **)PSLOT_DATA(NFS4_BLK(g_thread)));
    cs_destroy(g_timer_cs);
    g_timer_cs = 0;
}

/* create the lock, register timer_shutdown for exit, start the thread (priority 1) */
/* 0x556230 */
void timer_init(void)
{
    plat_register_exit_handler((void *)(uintptr_t)timer_shutdown);
    g_timer_cs = cs_create();
    g_timer_quit = 0;
    CS_ENTER_IAT(g_timer_cs);
    if (thread_create((void *)timer_thread_proc, 0, 1, -1, (&g_thread)) == 0) {
        /* the original destroys the lock while still holding it */
        cs_destroy(g_timer_cs);
        g_timer_cs = 0;
        return;
    }
    CS_LEAVE_IAT(g_timer_cs);
}

/* add fn in the first free slot unless present (starts the thread on first use) */
/* 0x5562a0 */
void timer_add_callback(void *fn)
{
    int free_idx = -1;
    int i;

    if (g_timer_cs == 0)
        timer_init();
    CS_ENTER_IAT(g_timer_cs);
    for (i = 0; i < 8; i++) {
        if ((((vfn_t *)&g_timer_callbacks))[i] == 0 && free_idx < 0) {
            free_idx = i;
            continue;
        }
        if (fn == (void *)(((vfn_t *)&g_timer_callbacks))[i]) {
            CS_LEAVE_IAT(g_timer_cs);
            return;
        }
    }
    if (free_idx != -1)
        (((vfn_t *)&g_timer_callbacks))[free_idx] = (vfn_t)fn;
    CS_LEAVE_IAT(g_timer_cs);
}

/* remove fn (shifting the rest down); shuts the thread down when no callback is left */
/* 0x556320 */
void timer_remove_callback(void *fn)
{
    int idx = 0;
    int i;

    if (g_timer_cs == 0)
        return;
    CS_ENTER_IAT(g_timer_cs);
    if (fn != (void *)(((vfn_t *)&g_timer_callbacks))[0]) {
        do {
            idx++;
            if (idx * 4 >= 0x20)
                break;
        } while (fn != (void *)(((vfn_t *)&g_timer_callbacks))[idx]);
    }
    if (idx < 8 && fn == (void *)(((vfn_t *)&g_timer_callbacks))[idx]) {
        for (i = idx; i < 7; i++)
            (((vfn_t *)&g_timer_callbacks))[i] = (((vfn_t *)&g_timer_callbacks))[i + 1];
        (((vfn_t *)&g_timer_callbacks))[7] = 0;
    }
    CS_LEAVE_IAT(g_timer_cs);
    for (i = 0; i < 8; i++)
        if ((((vfn_t *)&g_timer_callbacks))[i] != 0)
            return;
    timer_shutdown();
}

/* 0x5563d0 */
void timer_wake_thread(void)
{
    if (g_event != 0)
        event_set(g_event);
}
