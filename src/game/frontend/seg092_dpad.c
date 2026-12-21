/* seg092: frontend direction-pad widget (dpad_*): hit tests, hover, input, draw, layout, image loading. */
#include "nfs4.h"
#include <string.h>

/* four tables of 9 shorts (offsets of the two overlays per direction, index 8 = centre) */

/* widget screen position: (int)*(w+10)>>16 = short at w+12 (x), w+14 (y) */
#define WIDGET_X(w) (*(int *)((char *)(w) + 10) >> 16)
#define WIDGET_Y(w) (*(int *)((char *)(w) + 12) >> 16)

/* index 0..7 of the arrow within manhattan distance < 16 of the mouse, else -1 */
/* 0x4a7b20 */
int dpad_hit_test_arrow(void *w)
{
    int i, dx, dy;

    for (i = 0; i < 8; i++) {
        dx = cl_mouse_x - ((&tbl_ax)[i] + WIDGET_X(w) + 8);
        if (dx <= 0)
            dx = -dx;
        dy = cl_mouse_y - ((&tbl_ay)[i] + WIDGET_Y(w) + 8);
        if (dy <= 0)
            dy = -dy;
        if (dx + dy < 16)
            return i;
    }
    return -1;
}

/* 1 if the mouse is within manhattan distance < 16 of the base image centre */
/* 0x4a7c40 */
int dpad_hit_test_center(void *w)
{
    short iw, ih, cx, cy;
    int dx, dy;

    thrashed_get_image_size(g_dpad_base, &iw, &ih);
    cx = iw / 2 + WIDGET_X(w);
    cy = ih / 2 + WIDGET_Y(w);
    dx = cl_mouse_x - cx;
    if (dx <= 0)
        dx = -dx;
    dy = cl_mouse_y - cy;
    if (dy <= 0)
        dy = -dy;
    return dx + dy < 16;
}

/* hovered arrow index or -1 */
/* 0x4a7d10 */
int dpad_get_hover_dir(void *w)
{
    int r;

    r = dpad_hit_test_arrow(w);
    return r;
}

/* direction 0..7 (or -1) -> unit vector passed to carview_set_spin */
/* 0x4a7d50 */
void dpad_send_direction(int dir)
{
    CC_F32 float x, y;

    switch (dir) {
    case 0: x = 0.0f;  y = 1.0f;  break;
    case 1: x = -1.0f; y = 1.0f;  break;
    case 2: x = -1.0f; y = 0.0f;  break;
    case 3: x = -1.0f; y = -1.0f; break;
    case 4: x = 0.0f;  y = -1.0f; break;
    case 5: x = 1.0f;  y = -1.0f; break;
    case 6: x = 1.0f;  y = 0.0f;  break;
    case 7: x = 1.0f;  y = 1.0f;  break;
    case -1: x = 0.0f; y = 0.0f;  break;
    }
    carview_set_spin(x, y);   /* other dir values: uninitialized in the original */
}

/* draws the base image and the highlight images of the hovered arrow / centre */
/* 0x4a7e10 */
int dpad_draw(void *w, int active)
{
    int dir;

    g_dpad_active = active;
    thrashed_draw_image(g_dpad_base, WIDGET_X(w), WIDGET_Y(w));
    dir = dpad_hit_test_arrow(w);
    if (dir != -1) {
        thrashed_draw_image((&g_dpad_img_a)[dir], (&tbl_ax)[dir] + WIDGET_X(w), WIDGET_Y(w) + (&tbl_ay)[dir]);
        thrashed_draw_image((&g_dpad_img_b)[dir], (&tbl_bx)[dir] + WIDGET_X(w), WIDGET_Y(w) + (&tbl_by)[dir]);
        return 0;
    }
    if (dpad_hit_test_center(w) != 0) {
        thrashed_draw_image((&g_dpad_img_a)[8], (&tbl_ax)[8] + WIDGET_X(w), WIDGET_Y(w) + (&tbl_ay)[8]);
        thrashed_draw_image((&g_dpad_img_b)[8], (&tbl_bx)[8] + WIDGET_X(w), WIDGET_Y(w) + (&tbl_by)[8]);
    }
    return 0;
}

/* keyboard: Enter sends the hovered direction (or 0,0 on the centre); returns 2 for left/right/space */
/* 0x4a7f60 */
int dpad_input(void *w, int unused, short key)
{
    int r = 0, dir;

    (void)unused;

    if (g_dpad_active != 0) {
        if (key == 0x4b00)
            r = 2;
        if (key == 0x4d00)
            r = 2;
        if (key == 0x20)
            r = 2;
        if (key == 0xd) {
            dir = dpad_hit_test_arrow(w);
            if (dir == -1) {
                if (dpad_hit_test_center(w) != 0)
                    carview_set_spin(0.0f, 0.0f);
            } else {
                dpad_send_direction(dir);
            }
        }
    }
    return r;
}

/* 0x4a8000 */
int dpad_get_cursor_mode(void)
{
    return -3;
}

/* hit rect at w+0x26..0x2c from the widget position and the base image size */
/* 0x4a8020 */
int dpad_layout(void *w)
{
    short iw, ih;

    thrashed_get_image_size(g_dpad_base, &iw, &ih);
    *(short *)((char *)w + 0x28) = *(short *)((char *)w + 0xc);
    *(short *)((char *)w + 0x26) = *(short *)((char *)w + 0xe);
    *(short *)((char *)w + 0x2a) = iw;
    *(short *)((char *)w + 0x2c) = ih;
    return 0;
}

/* 0x4a8080 */
int dpad_return_arg_a(int v)
{
    return v;
}

/* 0x4a80a0 */
int dpad_return_arg_b(int v)
{
    return v;
}

/* loads the 9+9 arrow images (name templates with digit '0'+i at byte 3) and the base image */
/* 0x4a80c0 */
int dpad_load_images(int v)
{
    char name_a[8], name_b[8];
    int i;

    memcpy(name_a, &DAT_005b8bf8, 5);
    memcpy(name_b, &DAT_005b8c00, 5);
    for (i = 0; i < 9; i++) {
        name_a[3] = (char)(i + '0');
        (&g_dpad_img_a)[i] = (short)thrashed_find_or_load_image(name_a);
        name_b[3] = (char)(i + '0');
        (&g_dpad_img_b)[i] = (short)thrashed_find_or_load_image(name_b);
        g_dpad_base = (short)thrashed_find_or_load_image(&DAT_0059804a);
    }
    return v;
}
