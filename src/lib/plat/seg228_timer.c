/* seg228: software timer table: 16 slots of {callback, period, due tick, running flag}, driven by the tick counter. */
#include "nfs4.h"


typedef struct TimerSlot {            /* laid over the data block (16 x 0x10): its pointer by DPTR (ptr64, R09b) */
    DFIELD(void *, callback);   /* 0 = free (R09a: pointer slot) */
    int period;
    int due;
    int running;
} TimerSlot;
typedef char timerslot_size_check[(sizeof(TimerSlot) == 0x10) ? 1 : -1];
#define g_slots ((TimerSlot *)NFS4_BLK(DAT_009e7064))   /* 16 slots */

typedef unsigned int (*timer_cb_fn)(int arg, int late);

/* store callback/period/due in a free slot (or the slot already holding callback; the last match wins) */
/* 0x54a6a0 */
void timer_register(void *callback, int period, int delay)
{
    int busy = g_reg_busy++;
    int idx = -1;
    int i;

    for (i = 0; i < 16; i++) {
        void *cb = DPTR(void *, g_slots[i].callback);

        if (callback == cb) {
            idx = i;
        } else if (cb == 0 && idx == -1) {
            if (busy == 0)
                idx = i;
            else
                busy--;     /* skip as many free slots as there are registrations in progress */
        }
    }
    if (idx != -1) {
        DPTR(void *, g_slots[idx].callback) = callback;
        g_slots[idx].period = period;
        g_slots[idx].due = delay + g_ms_count;
        g_slots[idx].running = 0;
    }
    g_reg_busy--;
}

/* free the first slot holding callback */
/* 0x54a740 */
void timer_unregister(void *callback)
{
    int i = 0;

    if (callback != DPTR(void *, g_slots[0].callback)) {
        do {
            i++;
            if (i * 16 >= 0x100)
                break;
        } while (callback != DPTR(void *, g_slots[i].callback));
    }
    if (i < 16 && callback == DPTR(void *, g_slots[i].callback))
        DPTR(void *, g_slots[i].callback) = 0;
}

/* once per new tick value: run the callbacks that are due (callback(arg, ticks late)), re-arm them, OR the results */
/* 0x54a790 */
int timer_dispatch(int arg)
{
    int result = 0;
    int i;

    if (DAT_005c3ab8 == g_ms_count)
        return 0;
    DAT_005c3ab8 = g_ms_count;
    for (i = 0; i < 16; i++) {
        TimerSlot *s = &g_slots[i];
        void *cb = DPTR(void *, s->callback);

        if (cb != 0 && g_ms_count >= s->due && s->running == 0) {
            s->running = 1;
            result |= (int)((timer_cb_fn)cb)(arg, g_ms_count - s->due);
            s->due = g_ms_count + s->period;
            s->running = 0;
        }
    }
    return result;
}

/* dispatch until the tick counter has advanced by ticks, or a callback returned nonzero */
/* 0x54a830 */
unsigned int timer_run_ticks(int ticks)
{
    int target = ticks + g_ticks;
    unsigned int result = 0;

    while (g_ticks < target && result == 0)
        result = (unsigned int)timer_dispatch(0);
    return result;
}
