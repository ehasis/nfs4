/* seg324: platform state block, mouse limits/position and NEC keyboard detection. */
#include "nfs4.h"

typedef void (*mouse_notify_fn)(int);

#define g_state_block     ((void *)&DAT_005c70a0)    /* 0xb8 bytes */
#define STATE_SIZE        0xb8

/* once: clear the 0xb8-byte state block and register its shutdown */
/* 0x55c940 */
void plat_init_state_block(void)
{
    if (g_state_init != 0)
        return;
    memclear(g_state_block, STATE_SIZE);
    g_state_init = 1;
    plat_register_exit_handler((void *)(uintptr_t)plat_shutdown_state_block);
}

/* exit handler of the state block: free the font drawing state, clear the block */
/* 0x55c980 */
void plat_shutdown_state_block(void)
{
    if (g_state_init == 0)
        return;
    fontdraw_free();
    memclear(g_state_block, STATE_SIZE);
    g_state_init = 0;
}

/* spec R06 T05: the mouse callbacks of mouse_init_limits (were assembly) */
/* 0x55c9b0 */
int mouse_cb_snapshot(void)
{
    *(int *)&DAT_005c3910 = DAT_009edad4;
    *(int *)&DAT_005c3914 = DAT_009edad0;
    *(int *)&DAT_005c3918 = g_mouse_extra;
    return *(int *)&DAT_005c3918;
}

/* 0x55c9e0 */
void mouse_cb_inc(void)
{
    g_mouse_zero++;
}

/* 0x55c9f0 */
void mouse_cb_dec(void)
{
    g_mouse_zero--;
}

/* mouse clip limits = screen size, position zero, callbacks installed; returns 1 */
/* 0x55ca00 */
int mouse_init_limits(void)
{
    g_mouse_max_x = g_disp_w;
    g_mouse_min_y = 0;
    g_mouse_zero = 0;
    g_mouse_min_x = 0;
    DAT_005c390c = 1;
    g_mouse_cb0 = (void *)(uintptr_t)mouse_cb_dec;
    g_mouse_cb1 = (void *)(uintptr_t)mouse_cb_dec;
    g_mouse_max_y = g_disp_h;
    g_mouse_cb3 = (void *)(uintptr_t)mouse_cb_snapshot;
    g_mouse_cb2 = (void *)(uintptr_t)mouse_cb_inc;
    return 1;
}

/* clamp (x, y) to the mouse limits under the mouse lock; warp the cursor when it was clamped, remember the
   position, and call the notify hook (with a3) when `notify` is set */
/* 0x55caa0 */
void plat_mouse_set_position(int x, int y, int a3, int notify)
{
    int nx, ny;

    if (DAT_005c390c == 0)
        return;
    if (g_mouse_cs == NULL)
        return;
    nx = (g_mouse_min_x < x) ? x : g_mouse_min_x;
    if (nx < g_mouse_max_x)
        nx = (g_mouse_min_x < x) ? x : g_mouse_min_x;
    else
        nx = g_mouse_max_x;
    ny = (g_mouse_min_y < y) ? y : g_mouse_min_y;
    if (ny < g_mouse_max_y)
        ny = (g_mouse_min_y < y) ? y : g_mouse_min_y;
    else
        ny = g_mouse_max_y;
    CS_ENTER_IAT(g_mouse_cs);
    g_mouse_extra = a3;
    if (nx != x || ny != y)
        win_warp_cursor(&g_com_obj, nx, ny);
    if (nx != DAT_009edad4 || ny != DAT_009edad0) {
        DAT_009edad4 = nx;
        DAT_009edad0 = ny;
    }
    CS_LEAVE_IAT(g_mouse_cs);
    if (notify != 0 && (*(mouse_notify_fn *)&g_mouse_cb) != NULL)
        (*(mouse_notify_fn *)&g_mouse_cb)(a3);
}

/* Japanese keyboard (type 7) with a NEC PC-98 subtype (0xd01..0xd04): install the NEC scan code table */
/* 0x55cde0 */
int kbd_detect_nec_keyboard(void)
{
    int sub;

    if (KBD_TYPE_IAT(0) != 7)
        return 0;
    sub = KBD_TYPE_IAT(1);
    if (sub < 0xd01 || sub > 0xd04)
        return 0;
    (*(void * *)&g_scan_remap) = (void *)&DAT_005c5d2c;
    return 1;
}
