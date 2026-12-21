/* seg044: input worker thread and its periodic timer tick (tick_*). */
#include "nfs4.h"
#include "plat_win32.h"

#define TICK_EVENT_ARG   ((void *)&DAT_008287a4)  /* address of a global, constant first argument of event_set_arg2 */

/* worker thread body: create the event, then poll the input devices once per signal, forever */
/* 0x459dd0 */
void tick_worker_thread_loop(void)
{
    (*(HANDLE *)&g_tick_event) = event_create();
    for (;;) {
        event_wait((*(HANDLE *)&g_tick_event));
        ctrlpoll_poll_inputs();
    }
}

/* wake the worker thread */
/* 0x459df0 */
void tick_signal_worker(void)
{
    event_set_arg2(TICK_EVENT_ARG, (*(HANDLE *)&g_tick_event));
}

/* timer callback: counts calls, signals the worker on every 4th one */
/* 0x459e10 */
void tick_timer_callback(void)
{
    g_tick_count_a++;
    g_tick_total++;
    if (!(g_tick_count_a & 1)) {
        g_tick_b0++;
        if (!(g_tick_b0 & 1)) {
            g_tick_b4++;
#ifdef NFS4_HEADLESS
            if (hl_det)
                ctrlpoll_poll_inputs();     /* deterministic clock: the worker's poll, here and now */
            else
#endif
            event_set_arg2(TICK_EVENT_ARG, (*(HANDLE *)&g_tick_event));
        }
    }
}

/* start the periodic tick (once) */
/* 0x459e60 */
void tick_start_timer(void)
{
    g_tick_total = 0;
    if (g_tick_active == 0) {
        g_tick_active = 1;
        tickreg_add(tick_timer_callback);
        g_tick_count_a = 0;
        g_tick_b0 = 0;
        g_tick_b4 = 0;
        g_frame_timer = 0;
    }
}

/* stop the periodic tick */
/* 0x459eb0 */
void tick_stop_timer(void)
{
    if (g_tick_active != 0) {
        g_tick_active = 0;
        tickreg_remove(tick_timer_callback);
    }
}
