/* seg285: tick counter helpers (elapsed, delta, deadline, busy waits) on top of the timer table (seg228). */
#include "nfs4.h"


/* 0x552130 */
int timer_get_ticks(void)
{
    return g_ticks;
}

/* 0x552140 */
int timer_elapsed_since(int start)
{
    return timer_get_ticks() - start;
}

/* ticks since the previous call */
/* 0x552150 */
int timer_get_delta(void)
{
    int last = DAT_005c445c;

    DAT_005c445c = timer_get_ticks();
    return DAT_005c445c - last;
}

/* 0x552170 */
void timer_reset(void)
{
    g_ticks = 0;
    DAT_005c445c = g_ticks;
    g_deadline = DAT_005c445c;
}

/* 0x552190 */
void timer_set_deadline(int delta)
{
    g_deadline = timer_get_ticks() + delta;
}

/* dispatch timers until the deadline is reached */
/* 0x5521b0 */
void timer_wait_deadline(void)
{
    while (timer_deadline_reached() == 0)
        timer_dispatch(0);
}

/* 1 when ticks - deadline >= 0 */
/* 0x5521c0 */
int timer_deadline_reached(void)
{
    return timer_get_ticks() - g_deadline >= 0;
}

/* dispatch timers until ticks have elapsed */
/* 0x5521e0 */
void timer_wait_ticks(int ticks)
{
    int target = ticks + timer_get_ticks();

    while (timer_get_ticks() - target < 0)
        timer_dispatch(0);
}
