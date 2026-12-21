/* seg124: frontend mouse state (mouse_*): button flags, position, wheel/click to key, cursor type and images, hit tests. */
#include "nfs4.h"
#include <stdio.h>


/* 24-byte rectangle passed by value on the stack: left, top, right, bottom (+2 unused ints) */
typedef struct MouseRect6 { int left, top, right, bottom, extra0, extra1; } MouseRect6;

/* 0x4ec6f0 */
void mouse_add_button_flags(unsigned int flags)
{
    g_mouse_evt |= flags;
}

/* sets the mouse position (optionally relative to a menu entry's screen) and warps the DirectInput mouse */
/* 0x4ec710 */
void mouse_set_position(void *widget, int x, int y)
{
    char *screen;

    if (widget != 0) {
        screen = (char *)menu_get_entry_screen(widget);
        x += *(short *)(screen + 0x22);
        y += *(short *)(screen + 0x24);
    }
    cl_mouse_x = x;
    cl_mouse_y = y;
    if (g_fe_alt_render_mode != 0) {
        x = fe_scale_x_to_screen(x);
        y = fe_scale_y_to_screen(y);
    }
    dinput_set_mouse_pos(x, y);
}

/* polls the mouse and turns wheel / buttons into a key code (0xd enter, 0x4800 up, 0x5000 down) */
/* 0x4ec790 */
int mouse_poll_wheel_key(void)
{
    unsigned char hi;

    fe_get_rect_640(&g_mouse_poll_btn, &cl_mouse_x, &cl_mouse_y, &DAT_00821c48);
    if (g_wheel_enabled == 0)
        return 0;
    hi = *(unsigned char *)((char *)&g_mouse_evt + 1);
    if (hi & 0x0f) {
        g_mouse_evt = 0;
        if (hi & 1)
            return 0x0d;
        return 0;
    }
    if (DAT_00821c48 == 0)
        return 0;
    if (DAT_00821c48 > 0)
        return 0x4800;
    return 0x5000;
}

/* polls the mouse; a click in the low nibble of the poll buttons gives 0xd (bit 0) or 0x1b (other) */
/* 0x4ec810 */
int mouse_poll_click_key(void)
{
    unsigned char hi;

    fe_get_rect_640(&g_mouse_poll_btn, &cl_mouse_x, &cl_mouse_y, &DAT_00821c48);
    hi = *(unsigned char *)&g_mouse_poll_btn;   /* low byte (the original loads AH from 0x821c44) */
    if (hi & 0x0f) {
        g_mouse_evt = 0;
        if (hi & 1)
            return 0x0d;
        return 0x1b;
    }
    return 0;
}

/* 0x4ec870 */
int mouse_get_cursor_type(void)
{
    return g_thrashed_cursor_type;
}

/* code -3: keep; -1: swap back to previous; otherwise remember current and set code % 9.
   Return value is code (-3, -1) or code / 9 (leftover EAX of the original's idiv). */
/* 0x4ec880 */
int mouse_set_cursor_type(unsigned int code)
{
    int cur = g_thrashed_cursor_type;
    int prev = g_cursor_prev;
    int r = (int)code;

    if (code == 0xfffffffd) {
        /* unchanged */
    } else if (code == 0xffffffff) {
        cur = prev;
    } else {
        prev = cur;
        cur = (int)code % 9;
        r = (int)code / 9;
    }
    g_cursor_prev = prev;
    g_thrashed_cursor_type = cur;
    return r;
}

/* loads mouse.fsh (once) into the THRASH cursor images, frees it and resets the cursor type */
/* 0x4ec8e0 */
void mouse_load_cursor_images(void)
{
    if (g_mouse_fsh == NULL) {
        sprintf((&g_mouse_path), "%smouse.fsh", main_get_dir_string(11));
        g_mouse_fsh = file_load_alloc((&g_mouse_path), 0x10);
    }
    thrashed_load_cursor_images(g_mouse_fsh);
    mem_free(g_mouse_fsh);
    g_mouse_fsh = NULL;
    g_thrashed_cursor_type = 0;
    g_cursor_prev = 0;
}

/* row index of the mouse y below top, or -1 if above */
/* 0x4ec950 */
int mouse_get_row_at_y(int top, int row_height)
{
    int y = cl_mouse_y;

    if (y < top)
        return -1;
    return (y - top - 1) / row_height;
}

/* rect of 4 shorts {top, left, width, height} */
/* 0x4ec990 */
int mouse_point_in_packed_rect(short *r)
{
    int left = r[1];

    if (left < cl_mouse_x && left + r[2] > cl_mouse_x) {
        int top = r[0];

        if (top < cl_mouse_y && top + r[3] > cl_mouse_y)
            return 1;
    }
    return 0;
}

/* 0x4eca00 */
int mouse_point_in_xywh(int x, int y, int w, int h)
{
    if (cl_mouse_y > y && y + h > cl_mouse_y && cl_mouse_x > x && x + w > cl_mouse_x)
        return 1;
    return 0;
}

/* rect struct by value (24 bytes on the stack, callee pops) */
/* 0x4eca60 */
int mouse_point_in_ltrb(MouseRect6 r)
{
    if (cl_mouse_y > r.top && cl_mouse_y < r.bottom && cl_mouse_x > r.left && cl_mouse_x < r.right)
        return 1;
    return 0;
}

/* 0x4eca90 */
void mouse_free_cursor_data(void)
{
    if (g_mouse_fsh != NULL) {
        mem_free(g_mouse_fsh);
        g_mouse_fsh = NULL;
    }
}
