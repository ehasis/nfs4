/* seg221: sound library init / shutdown / output format selection. */
#include "nfs4.h"

typedef void (*hook_i_fn)(int);
typedef void (*hook_v_fn)(void);


/* initialises the sound library once: critical section, driver start; a negative driver error is returned */
/* 0x549a40 */
int snd_init(unsigned int wanted, int b)
{
    unsigned int fmt;
    int r;

    if (snd_ready_flag == 0) {
        if (g_snd_byte_9ef372 == 0)
            g_snd_byte_9ef372 = 0x10;
        if (g_snd_update_cb == 0)
            g_snd_update_cb = (uintptr_t)snd_update_voices;    /* snd_update_voices */
        g_snd_cs = cs_create();
        g_snd_dword_9ef378 = 0;
        g_snd_dword_9ef37c = 0;
        g_snd_master_vol = 0x7f;
        fmt = snd_pick_output_format(wanted, b);
        r = snd_start_driver((int)fmt);
        if (r < 0) {
            snd_stop_driver();
            return r;
        }
        snd_ready_flag = 1;
    }
    return 0;
}

/* runs the registered shutdown hooks, stops voices and driver, clears the init flag */
/* 0x549ac4 */
int snd_shutdown(void)
{
    int r;

    if (snd_ready_flag == 0)
        return -10;
    if ((*(hook_v_fn *)&g_snd_hook_b0) != NULL)
        (*(hook_v_fn *)&g_snd_hook_b0)();
    if ((*(hook_v_fn *)&g_snd_hook_b4) != NULL)
        (*(hook_v_fn *)&g_snd_hook_b4)();
    if ((*(hook_v_fn *)&g_snd_hook_a8) != NULL)
        (*(hook_v_fn *)&g_snd_hook_a8)();
    if ((*(hook_v_fn *)&g_snd_hook_ac) != NULL)
        (*(hook_v_fn *)&g_snd_hook_ac)();
    if ((*(hook_v_fn *)&g_snd_hook_a4) != NULL)
        (*(hook_v_fn *)&g_snd_hook_a4)();
    snd_stop_all_voices();
    if ((*(hook_i_fn *)&g_snd_hook_a0) != NULL)
        (*(hook_i_fn *)&g_snd_hook_a0)(-1);
    r = snd_stop_driver();
    snd_ready_flag = 0;
    cs_destroy(g_snd_cs);
    return r;
}

/* picks one bit per class (low byte, high byte, 0x20000) out of the wanted formats that the driver
   supports; 0 when the low or the high byte has no common bit */
/* 0x549b64 */
unsigned int snd_pick_output_format(unsigned int wanted, int b)
{
    unsigned int caps, m, lo, hi, ext, r;

    (void)b;
    caps = snd_open_driver_get_caps();
    m = (wanted != 0xffffffff) ? wanted : caps;
    m &= caps;
    lo = m & 0xff;
    hi = m & 0xff00;
    ext = m & 0xff0000;
    if (wanted == 0xffffffff)
        ext = 0;
    if (lo == 0 || hi == 0)
        return 0;
    if (lo & 8)
        r = 8;
    else if (lo & 2)
        r = 2;
    else if (lo & 4)
        r = 4;
    else
        r = 1;
    if (hi & 0x800)
        r |= 0x800;
    else if (hi & 0x1000)
        r |= 0x1000;
    else if (hi & 0x400)
        r |= 0x400;
    else if (hi & 0x2000)
        r |= 0x2000;
    else if (hi & 0x200)
        r |= 0x200;
    else
        r |= 0x100;
    if (ext & 0x20000)
        r |= 0x20000;
    return r;
}
