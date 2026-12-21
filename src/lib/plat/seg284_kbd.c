/* seg284: keyboard scancode translation, char queue wrappers, platform poll callback and poll waits. */
#include "nfs4.h"
#include <stdlib.h>

typedef int (*poll_fn)(void);

/* scancode -> char through the table for the current modifiers: 0x80..0x8f keep their code, >= 0x90 lose bit 7,
   both returned as code << 8 (extended keys); caps lock (0x3a) toggles the flag and returns 0 */
/* 0x551f20 */
unsigned int kbd_scancode_to_char(int scan)
{
    unsigned char *tbl;
    unsigned int c;

    if (scan == 0x3a) {
        g_caps_lock = (g_caps_lock == 0);
        return 0;
    }
    if (DAT_005c3b08 != 0) {
        tbl = &DAT_005c3cbc;
    } else if (g_ctrl != 0) {
        if (g_esc_exits != 0 && scan == 1)
            exit(0);
        tbl = &DAT_005c3c61;
    } else if (g_shift_l != 0 || DAT_005c3b06 != 0) {
        tbl = &DAT_005c3bab;
    } else if (g_caps_lock != 0) {
        tbl = &DAT_005c3c06;
    } else {
        tbl = &DAT_005c3b50;
    }
    c = tbl[scan];
    if (c >= 0x80) {
        if (c >= 0x90)
            c &= 0x7f;
        c <<= 8;
    }
    return c;
}

/* 0x551fe0 */
unsigned int kbd_get_char(void)
{
    return kbd_queue_get() & 0xffff;
}

/* next queued key passed to chrhook_dispatch(key); returns its result. Reads no register: EAX is
   overwritten before use, and EDX is preserved (kbd_queue_get and chrhook_dispatch both save it). */
/* 0x551ff0 */
int kbd_get_char_pass(void)
{
    return chrhook_dispatch((int)(kbd_queue_get() & 0xffff));
}

/* 0x552000 */
void plat_set_poll_callback(void *cb)
{
    (*(poll_fn *)&g_poll_cb) = (int (*)(void))cb;
}

/* 0x552010 */
int plat_call_poll_callback(void)
{
    if ((*(poll_fn *)&g_poll_cb) == 0)
        return 0;
    return (*(poll_fn *)&g_poll_cb)();
}

/* dispatch timers until the poll callback returns nonzero */
/* 0x552030 */
void plat_wait_poll_true(void)
{
    do {
        timer_dispatch(0);
    } while (plat_call_poll_callback() == 0);
}

/* original quirk: returns right after the first poll unless the deadline is already reached, then loops
   while the poll result is 0 */
/* 0x552050 */
int plat_wait_poll_or_deadline(void)
{
    int r;

    for (;;) {
        timer_dispatch(0);
        r = plat_call_poll_callback();
        if (timer_deadline_reached() == 0)
            return r;
        if (r != 0)
            return r;
    }
}

/* poll for up to ticks ticks; returns the poll result or 0 */
/* 0x552090 */
int plat_wait_poll_ticks(int ticks)
{
    int target = ticks + g_ticks;
    int r;

    for (;;) {
        r = plat_call_poll_callback();
        if (r != 0)
            return r;
        timer_dispatch(0);
        if (g_ticks - target >= 0)
            return 0;
    }
}

/* raw mode: scancode queue, key states cleared (lock created on first use) */
/* 0x5520c0 */
void kbd_init_raw(void)
{
    if (g_mouse_cs == 0)
        g_mouse_cs = cs_create();
    g_kbd_raw_mode = 1;
    memclear((&g_key_state), 0x80);
}

/* 0x552100 */
void kbd_clear_raw_mode(void)
{
    g_kbd_raw_mode = 0;
}

/* 0x552110 */
void kbd_flush_queue(void)
{
    while (kbd_queue_get() != 0)
        ;
}

/* 0x552120 */
unsigned int kbd_peek_char(void)
{
    return kbd_queue_peek() & 0xffff;
}
