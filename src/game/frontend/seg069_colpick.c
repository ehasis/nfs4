/* seg069: car colour picker widget (colpick_*), used by the car showroom screens. */
#include "nfs4.h"
#include <string.h>

/* unnamed globals */

/* obj is the widget (MenuEntry-like) address. HI(K) is Ghidra's `*(int *)(obj + K) >> 16`, the
   signed 16-bit field at obj+K+2; SH(K) is the 16-bit field at obj+K; IV(K) the int at obj+K. */
#define SH(K) (*(short *)((char *)obj + (K)))
#define HI(K) (*(short *)((char *)obj + (K) + 2))
#define IV(K) (*(int *)((char *)obj + (K)))
#define FLAGS8 (*(unsigned char *)((char *)obj + 8))
#define FLAGSB (*(unsigned char *)((char *)obj + 0xb))

/* car index the picker edits: the showroom car on screen "Cr_show", else by colour slot */
static int colpick_car(void *obj)
{
    int car;

    if (strcmp(menu_get_current_screen_name(), "Cr_show") == 0)
        return g_car_mode12;
    car = g_s_carsel2;
    if (IV(0x80) == 0)
        car = g_cur_caridx;
    return car;
}

/* 256x256 hue ramp texture (one row per hue, full S and V) */
/* 0x47a0f0 */
void colpick_build_hue_texture(void)
{
    int hsv[4], i, j;
    unsigned int argb;
    unsigned int *img, *px;

    img = mem_alloc(&DAT_005947e6, 0x40014, 0x10);
    px = img + 4;
    *(unsigned char *)img = 0;
    *(unsigned char *)img |= 0x7d;
    *(unsigned short *)(img + 1) = 0x100;
    ((unsigned char *)img + 6)[0] = 0;
    ((unsigned char *)img + 6)[1] = 1;
    for (i = 0; i < 0x100; i++) {
        hsv[0] = i;
        hsv[1] = 0xff;
        hsv[2] = 0xff;
        hsv[3] = 0xff;
        colpick_hsv_to_argb(hsv, &argb);
        for (j = 0; j < 0x100; j++)
            *px++ = argb | 0xff000000;
    }
    thrashed_create_texture_from_image(&g_hue_texture, img, 0x40, 0);
    mem_free(img);
}

/* read the colour of the slot into HSV (+0x60..0x6c) and keep a backup (+0x70..0x7c) */
/* 0x47a1d0 */
void colpick_load_current_color(void *obj)
{
    int car, count;
    unsigned char r, g, b, a;
    int rgba[4], hsv[4];

    car = colpick_car(obj);
    count = cardb_get_color_count_minus1(car);
    cardb_get_color_rgba(car, count, IV(0x80), &r, &g, &b, &a);
    rgba[0] = r;
    rgba[1] = g;
    rgba[2] = b;
    rgba[3] = 0xff;
    mrc_rgb_to_hsv(rgba, hsv);
    IV(0x60) = hsv[0];
    IV(0x70) = IV(0x60);
    IV(0x64) = hsv[1];
    IV(0x74) = IV(0x64);
    IV(0x68) = hsv[2];
    IV(0x78) = IV(0x68);
    IV(0x6c) = 0xff;
    IV(0x7c) = IV(0x6c);
}

/* 1 while the picker is usable; without a colour table it flags itself closed (0x80) */
/* 0x47a2d0 */
int colpick_validate_state(void *obj)
{
    int car, n;

    if ((FLAGS8 & 0x20) == 0)
        return 1;
    if ((FLAGS8 & 0x80) != 0)
        return 1;
    if ((FLAGS8 & 1) != 0)
        return 1;
    car = colpick_car(obj);
    if (cardb_flag_0x10(car) == 0 && cardb_get_color_count(car) != 0 &&
            (n = cardb_get_color_count_minus1(car)) >= 0) {
        if (cardb_get_user_value_b(car, IV(0x80)) != n) {
            cardb_set_user_value_b(car, IV(0x80), (short)n);
            hook_stub_identity_a(&DAT_005947f7);
        }
        return 1;
    }
    FLAGS8 |= 0x80;
    FLAGS8 &= 0xdf;
    return 0;
}

/* write the edited HSV colour to the car and flag the 3D preview entry for reload */
/* 0x47a3f0 */
void colpick_apply_color(void *obj)
{
    int car;
    int hsv[4], rgb[4];
    MenuEntry *entry = NULL;

    car = colpick_car(obj);
    hsv[0] = IV(0x60);
    hsv[1] = IV(0x64);
    hsv[2] = IV(0x68);
    hsv[3] = IV(0x6c);
    mrc_hsv_to_rgb(hsv, rgb);
    cardb_set_user_color(car, IV(0x80), (unsigned char)rgb[0], (unsigned char)rgb[1], (unsigned char)rgb[2], 0x80);
    if (IV(0x80) == 0)
        entry = ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP1");
    if (entry != NULL)
        *((char *)entry + 0x106) = 1;
    if (IV(0x80) == 1)
        entry = ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP2");
    if (entry != NULL)
        *((char *)entry + 0x106) = 1;
}

/* open the picker for colour slot `slot` */
/* 0x47a500 */
void colpick_open(void *obj, int slot)
{
    IV(0x80) = slot;
    colpick_load_current_color(obj);
    menu_select_entry((MenuEntry *)obj);
    FLAGS8 &= 0x5f;
    FLAGS8 |= 0x20;
    SH(0xc) = 0x23;
    SH(0xe) = (&g_anchor_y)[HI(0x5a)] + 0x10;
}

/* accept: close and apply the edited colour */
/* 0x47a570 */
void colpick_accept(void *obj)
{
    FLAGS8 |= 0x80;
    FLAGS8 &= 0xdf;
    colpick_apply_color(obj);
}

/* revert: close, restore the backup HSV and apply it */
/* 0x47a5a0 */
void colpick_revert(void *obj)
{
    FLAGS8 |= 0x80;
    FLAGS8 &= 0xdf;
    IV(0x60) = IV(0x70);
    IV(0x64) = IV(0x74);
    IV(0x68) = IV(0x78);
    IV(0x6c) = IV(0x7c);
    colpick_apply_color(obj);
}

/* HSV -> opaque 0xAARRGGBB */
/* 0x47a600 */
void colpick_hsv_to_argb(int *hsv, unsigned int *out_argb)
{
    unsigned int rgb[4];

    mrc_hsv_to_rgb(hsv, (int *)rgb);
    *out_argb = (rgb[0] & 0xff) << 16 | 0xff000000 | (rgb[1] & 0xff) << 8 | (rgb[2] & 0xff);
}

/* saturation/value -> position inside the SV triangle of the given size */
/* 0x47a650 */
void colpick_sv_to_triangle_pos(int width, int height, int s, int v, int *x, int *y)
{
    int half, lo, hi;

    half = width / 2;
    *y = ((0xff - v) * height) / 0xff;
    lo = half - (v * half) / 0xff;
    hi = half + (v * half) / 0xff;
    *x = lo + ((0xff - s) * (hi - lo)) / 0xff;
    if (lo <= *x) {
        if (hi < *x) {
            *x = hi;
            return;
        }
        lo = *x;
    }
    *x = lo;
}

/* inverse of colpick_sv_to_triangle_pos (position clamped into the triangle) */
/* 0x47a730 */
void colpick_triangle_pos_to_sv(int width, int height, int *s, int *v, int x, int y)
{
    int half, lo, hi, cx;

    half = width / 2;
    if (y < 0)
        y = 0;
    else if (height < y)
        y = height;
    *v = 0xff - (y * 0xff) / height;
    lo = half - (*v * half) / 0xff;
    hi = half + (*v * half) / 0xff;
    cx = lo;
    if (lo <= x) {
        cx = x;
        if (hi < x)
            cx = hi;
    }
    if (hi - lo == 0)
        *s = 0x80;
    else
        *s = 0xff - ((cx - lo) * 0xff) / (hi - lo);
}

/* panel background, side bars and decorations */
/* 0x47a840 */
void colpick_draw_frame(void *obj)
{
    int y, t;

    y = HI(0xc);
    thrashed_fill_rect_gradient_wh(HI(10), y, 0xa3, 0xbb, 0xc0120b37, 0xc015113c, 0xc00f0532, 0xc0120b37);
    thrashed_fill_rect_gradient_wh(0xc6, y - 8, 0x10, 0x5a, 0xff0851c5, 0xff0851c5, 0xff0a1a5a, 0xff0a1a5a);
    thrashed_fill_rect_gradient_wh(0xc6, y + 0x52, 0x10, 0x5a, 0xff0a1a5a, 0xff0a1a5a, 0xff0851c5, 0xff0851c5);
    t = (&g_slot_x)[HI(0x5a) + 1];
    thrashed_fill_rect_gradient_wh(t + 0x8c, y - 0x10, 0xc6 - (t + 0x80), 0x10, 0xff0851c5, 0xff0851c5, 0xff0851c5, 0xff0851c5);
    thrashed_draw_image(HI(0xae), 0xc6, y - 0x10);
    thrashed_draw_image(HI(0xb0), 0xc0, y - 0x16);
    thrashed_draw_image(HI(0xb2), 0xc6, y + 0xac);
}

/* colour swatch with a black shadow */
/* 0x47a9c0 */
void colpick_draw_swatch(void *obj)
{
    unsigned int argb;

    colpick_hsv_to_argb((int *)((char *)obj + 0x60), &argb);
    thrashed_fill_rect_hgradient_wh(HI(0x94) + HI(10) + 3, HI(0x92) + HI(0xc) + 3, HI(0x96), HI(0x98), 0xff000000);
    thrashed_fill_rect_hgradient_wh(HI(0x94) + HI(10), HI(0xc) + HI(0x92), HI(0x96), HI(0x98), argb);
}

/* the two buttons (second one hidden when flag 0x20 of +0xb is set) */
/* 0x47aa90 */
void colpick_draw_buttons(void *obj)
{
    int img, x, y;
    unsigned int color;

    if ((FLAGSB & 0x20) == 0) {
        thrashed_draw_image(HI(0xb4), HI(10) + HI(0xa4), HI(0xc) + HI(0xa2));
        y = HI(0xc) + HI(0xa2);
        x = HI(10) + HI(0xa4);
        img = (SH(0xac) == 2) ? HI(0xb6) : HI(0xb8);
        thrashed_draw_image(img, x, y);
        color = (SH(0xac) == 2) ? 0xffffffff : 0xff34f9d5;
        fe_draw_text_aligned(*(unsigned char **)PSLOT(MenuEntry, obj, 0xc4), HI(10) + HI(0xa4) + 0xf, HI(0xc) + HI(0xa2), 0, 0, color);
    }
    thrashed_draw_image(HI(0xb4), HI(10) + HI(0x9c), HI(0xc) + HI(0x9a));
    y = HI(0xc) + HI(0x9a);
    x = HI(10) + HI(0x9c);
    img = (SH(0xac) == 1) ? HI(0xb6) : HI(0xb8);
    thrashed_draw_image(img, x, y);
    color = (SH(0xac) == 1) ? 0xffffffff : 0xff34f9d5;
    fe_draw_text_aligned(*(unsigned char **)PSLOT(MenuEntry, obj, 0xc0), HI(0x9c) + HI(10) + 0xf, HI(0xc) + HI(0x9a), 0, 0, color);
}

/* the two 6x6 markers: hue position on the bar, S/V position in the triangle */
/* 0x47ad00 */
void colpick_draw_cursors(void *obj)
{
    int hue, sat, val, py, px, ty, tx;

    hue = IV(0x60);
    sat = IV(100);
    val = IV(0x68);
    ty = (hue * HI(0x90)) / 0xff + HI(0x8a) + HI(0xc);
    py = ty - 3;
    tx = HI(10) + HI(0x8c);
    px = tx - 3;
    thrashed_draw_rect_outline(tx - 2, ty - 2, HI(0x8e) + 6, 6, 0x7f000000);
    thrashed_draw_rect_outline(px, py, HI(0x8e) + 6, 6, 0xff7f7fff);
    colpick_sv_to_triangle_pos(HI(0x86), HI(0x88), sat, val, &px, &py);
    px = px + HI(10) - 3 + HI(0x84);
    py = HI(0xc) + py - 3 + HI(0x82);
    thrashed_draw_rect_outline(px + 1, py + 1, 6, 6, 0x7f000000);
    thrashed_draw_rect_outline(px, py, 6, 6, 0xff7f7fff);
}

/* S/V triangle: shadow, outline and gradient fill */
/* 0x47ae70 */
void colpick_draw_sv_triangle(void *obj)
{
    int hsv[4], x, y, w, y2;
    unsigned int rgb[4], col;

    hsv[0] = IV(0x60);
    hsv[1] = 0xff;
    hsv[2] = 0xff;
    hsv[3] = 0xff;
    mrc_hsv_to_rgb(hsv, (int *)rgb);
    col = (rgb[1] & 0xff) << 8 | (rgb[0] & 0xff) << 16 | (rgb[2] & 0xff);
    y = HI(0x82) + HI(0xc);
    x = HI(0x84) + HI(10);
    w = HI(0x86);
    y2 = y + 3;
    thrashed_fill_triangle_gradient_wrap(x + 3, y2, x + w + 3, y2, w / 2 + x + 3, HI(0x88) + y + 3,
            0xff000000, 0xff000000, 0xff000000);
    y = HI(0x82) + HI(0xc);
    x = HI(10) + HI(0x84);
    w = HI(0x86);
    y2 = y - 1;
    thrashed_fill_triangle_gradient_wrap(x - 1, y2, x + w + 1, y2, w / 2 + x, HI(0x88) + y + 1,
            col | 0xaf000000, 0xafffffff, 0xaf000000);
    y = HI(0xc) + HI(0x82);
    x = HI(10) + HI(0x84);
    w = HI(0x86);
    thrashed_fill_triangle_gradient_wrap(x, y, x + w, y, w / 2 + x, HI(0x88) + y,
            col | 0xff000000, 0xffffffff, 0xff000000);
}

/* clip vertex of the renderer (32 bytes) */
typedef struct {
    float x, y;
    unsigned int z, w;
    unsigned int color;
    unsigned char flags, pad[3];
    float u, v;
} CpVert;

/* clip outcode: float screen coordinates compared as raw integer bit patterns, like the original */
static void colpick_vert_flags(CpVert *p)
{
    unsigned int w = p->w;
    unsigned int yb = *(unsigned int *)&p->y;
    unsigned int xb = *(unsigned int *)&p->x;
    unsigned char f;

    if ((w & 0x80000000) == 0 && (int)w < g_clip_zmax) {
        f = 0;
        if ((yb & 0x80000000) == 0 && g_oc_ymin <= (int)yb) {
            if (g_oc_ymax < (int)yb)
                f = 4;
        } else
            f = 8;
        if ((xb & 0x80000000) == 0 && g_oc_xmin <= (int)xb) {
            if (g_oc_xmax < (int)xb)
                f |= 2;
        } else
            f |= 1;
    } else {
        f = 0x10;
    }
    p->flags = f;
}

/* hue bar: shadow, then the hue texture as a textured quad */
/* 0x47b040 */
void colpick_draw_hue_bar(void *obj)
{
    CpVert q[4];
    int x0, x1, y0, y1, i;

    x0 = HI(0x8c) + HI(10);
    x1 = HI(0x8e) + HI(0x8c) + HI(10);
    y0 = HI(0x8a) + HI(0xc);
    y1 = HI(0x8a) + HI(0x90) + HI(0xc);
    thrashed_fill_rect_hgradient_wh(HI(0x8c) + HI(10) + 3, HI(0xc) + HI(0x8a) + 3, HI(0x8e), HI(0x90), 0xff000000);
    for (i = 0; i < 4; i++) {
        q[i].z = (*(unsigned int *)&g_draw_f_a);
        q[i].w = (*(unsigned int *)&g_draw_f_b);
        q[i].color = 0xffffffff;
        q[i].pad[0] = q[i].pad[1] = q[i].pad[2] = 0;
    }
    q[0].u = 0;
    q[0].v = 0;
    q[1].u = 1.0f;
    q[1].v = 0;
    q[2].u = 1.0f;
    q[2].v = 1.0f;
    q[3].u = 0;
    q[3].v = 1.0f;
    q[0].x = (float)x0;
    q[1].x = (float)x1;
    q[0].y = (float)y0;
    q[1].y = q[0].y;
    q[2].y = (float)y1;
    q[2].x = q[1].x;
    q[3].x = q[0].x;
    q[3].y = q[2].y;
    render_setstate(1, g_hue_texture);
    for (i = 0; i < 4; i++)
        colpick_vert_flags(&q[i]);
    clip_draw_quad((unsigned int *)&q[0], (unsigned int *)&q[1], (unsigned int *)&q[2], (unsigned int *)&q[3]);
}

/* dragging: state 3 = SV triangle, 4 = hue bar; clamps H, S, V to 0..255 */
/* 0x47b400 */
void colpick_update_drag(void *obj)
{
    int h, s, v;
    unsigned short state;

    h = IV(0x60);
    s = IV(100);
    v = IV(0x68);
    state = (unsigned short)SH(0xae);
    if (state < 3)
        return;
    if (state < 4) {
        colpick_triangle_pos_to_sv(HI(0x86), HI(0x88), &s, &v,
                (cl_mouse_x - HI(10)) - HI(0x84), (cl_mouse_y - HI(0xc)) - HI(0x82));
    } else {
        if (state != 4)
            return;
        h = (((cl_mouse_y - HI(0xc)) - HI(0x8a)) * 0xff) / HI(0x90);
    }
    if (h < 0)
        h = 0;
    else if (h > 0xff)
        h = 0xff;
    if (s < 0)
        s = 0;
    else if (s > 0xff)
        s = 0xff;
    if (v < 0)
        v = 0;
    else if (v > 0xff)
        v = 0xff;
    IV(0x60) = h;
    IV(100) = s;
    IV(0x68) = v;
}

/* which part of the picker is under the mouse: 1/2 buttons, 3 triangle, 4 hue bar, 5 outside */
/* 0x47b5b0 */
int colpick_hit_test(void *obj)
{
    int mx, my, a, half, dy, v, h;

    mx = cl_mouse_x - HI(10);
    my = cl_mouse_y - HI(0xc);
    if (mouse_point_in_packed_rect((short *)((char *)obj + 0x26)) == 0)
        return 5;
    a = HI(0x9c);
    if (a < mx && mx < a + HI(0x9e) && (a = HI(0x9a)) < my && my < a + HI(0xa0))
        return 1;
    if ((FLAGSB & 0x20) == 0 && (a = HI(0xa4)) < mx && mx < a + HI(0xa6) &&
            (a = HI(0xa2)) < my && my < a + HI(0xa8))
        return 2;
    a = HI(0x84);
    if (a < mx && mx < a + HI(0x86) && (a = HI(0x82)) < my && my < a + HI(0x88)) {
        half = HI(0x86) / 2;
        a = HI(0x82);
        if (my - a < 0) {
            dy = 0;
        } else {
            dy = HI(0x88);
            if (my - a <= dy)
                dy = my - a;
        }
        v = 0xff - (dy * 0xff) / HI(0x88);
        if ((half - (v * half) / 0xff) + HI(0x84) <= mx && mx <= half + (v * half) / 0xff + HI(0x84))
            return 3;
    }
    h = HI(0x8c);
    if (h < mx && mx < h + HI(0x8e) && (h = HI(0x8a)) < my && my < h + HI(0x90))
        return 4;
    return 0;
}

/* hover state (+0xac) and drag state (+0xae) from the mouse */
/* 0x47b850 */
void colpick_update_mouse(void *obj)
{
    if (SH(0xae) == 0)
        SH(0xac) = (short)colpick_hit_test(obj);
    if (SH(0xac) != 0 && mouse_poll_click_key() == 0xd)
        SH(0xae) = SH(0xac);
    if (SH(0xae) != 0) {
        if (mouse_poll_click_key() != 0xd) {
            colpick_hit_test(obj);
            SH(0xae) = 0;
            return;
        }
        colpick_update_drag(obj);
    }
}

/* draw the whole picker */
/* 0x47b920 */
int colpick_draw(void *obj)
{
    if (colpick_validate_state(obj) != 0) {
        colpick_copy_rect_fields(obj);
        colpick_update_mouse(obj);
        colpick_draw_frame(obj);
        colpick_draw_swatch(obj);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 1);
        colpick_draw_sv_triangle(obj);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 0);
        colpick_draw_hue_bar(obj);
        colpick_draw_cursors(obj);
        colpick_draw_buttons(obj);
    }
    return 0;
}

/* add d to the int field at +off, clamped to 0..255 */
static void colpick_nudge(void *obj, int off, int d)
{
    int v = *(int *)((char *)obj + off) + d;

    if (v < 0)
        v = 0;
    else if (v > 0xff)
        v = 0xff;
    *(int *)((char *)obj + off) = v;
}

/* keyboard: Tab moves between buttons (warping the mouse), Enter activates, Esc reverts,
   cursor keys nudge H/S/V by 10 */
/* 0x47b9c0 */
int colpick_input_handler(void *obj, int arg, unsigned short key)
{
    (void)arg;
    if (colpick_validate_state(obj) == 0)
        return 0;
    if (key < 0x4900) {
        if (key < 0xd) {
            if (key == 9) {
                if ((FLAGSB & 0x20) != 0) {
                    SH(0xac) = 1;
                    return 2;
                }
                if (SH(0xac) == 1)
                    SH(0xac) = 2;
                else
                    SH(0xac) = 1;
                if ((unsigned short)SH(0xac) < 2) {
                    cl_mouse_x = HI(10) + HI(0x9c) + HI(0x9e) / 2;
                    cl_mouse_y = HI(0xc) + HI(0x9a) + HI(0xa0) / 2;
                    racesnd_play_frontend_sfx(0x25, 0x7f);
                    mouse_set_position(0, cl_mouse_x, cl_mouse_y);
                    return 2;
                }
                if ((unsigned short)SH(0xac) == 2) {
                    cl_mouse_x = HI(10) + HI(0xa4) + HI(0xa6) / 2;
                    cl_mouse_y = HI(0xc) + HI(0xa2) + HI(0xa8) / 2;
                    racesnd_play_frontend_sfx(0x25, 0x7f);
                    mouse_set_position(0, cl_mouse_x, cl_mouse_y);
                }
                return 2;
            }
            return 0;
        }
        if (key < 0xe) {
            unsigned short st = (unsigned short)SH(0xac);

            if (st < 2) {
                if (st == 1) {
                    racesnd_play_frontend_sfx(0x24, 0x7f);
                    colpick_accept(obj);
                }
            } else if (st < 3) {
                if ((FLAGSB & 0x20) == 0) {
                    racesnd_play_frontend_sfx(0x24, 0x7f);
                    colpick_apply_color(obj);
                }
            } else if (st == 5) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                colpick_revert(obj);
            }
            return 2;
        }
        if (0x1a < key) {
            if (key < 0x1c) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                colpick_revert(obj);
                return 2;
            }
            if (key == 0x4800) {
                colpick_nudge(obj, 0x68, 10);
                return 2;
            }
        }
        return 0;
    }
    if (key < 0x4901) {
        colpick_nudge(obj, 0x60, -10);
        return 2;
    }
    if (key < 0x4d00) {
        if (key != 0x4b00)
            return 0;
        colpick_nudge(obj, 100, 10);
        return 2;
    }
    if (key < 0x4d01) {
        colpick_nudge(obj, 100, -10);
        return 2;
    }
    if (0x4fff < key) {
        if (key < 0x5001) {
            colpick_nudge(obj, 0x68, -10);
            return 2;
        }
        if (key == 0x5100) {
            colpick_nudge(obj, 0x60, 10);
            return 2;
        }
    }
    return 0;
}

/* mouse cursor shape: 6/7 while dragging, 5/7 while hovering the bar/triangle */
/* 0x47beb0 */
int colpick_get_cursor_kind(void *obj)
{
    if (colpick_validate_state(obj) != 0) {
        if (SH(0xae) == 4)
            return 6;
        if (SH(0xae) == 3)
            return 7;
        if (SH(0xac) == 4)
            return 5;
        if (SH(0xac) == 3)
            return 7;
    }
    return 0;
}

/* copy the widget rect (+0xc/+0xe/+0x58/+0x5a) into the hit area (+0x26..+0x2c) */
/* 0x47bf30 */
int colpick_copy_rect_fields(void *obj)
{
    SH(0x28) = SH(0xc);
    SH(0x26) = SH(0xe);
    SH(0x2c) = SH(0x5a);
    SH(0x2a) = SH(0x58);
    return 0;
}

/* returns its argument */
/* 0x47bf80 */
int colpick_stub_identity(int x)
{
    return x;
}

/* set the layout constants, default colour, images and the hue texture */
/* 0x47bfa0 */
void colpick_init(void *obj)
{
    if (SH(0x5a) == 0)
        SH(0x5a) = 0x50;
    if (SH(0x58) == 0)
        SH(0x58) = 0x50;
    SH(0x58) = 0xa3;
    SH(0x5a) = 0xbb;
    SH(0x86) = 0x28;
    SH(0x84) = 0x16;
    SH(0x88) = 100;
    SH(0x8a) = 100;
    SH(0x8e) = 0xf;
    SH(0x8c) = 0x16;
    SH(0x90) = 0xf;
    SH(0x92) = 100;
    SH(0x96) = 0x73;
    SH(0x94) = 0x6b;
    SH(0x98) = 0x28;
    SH(0x9a) = 0xf;
    SH(0x9e) = 0xf;
    SH(0x9c) = 0xa2;
    SH(0xa6) = 0xf;
    SH(0xa4) = 0x8a;
    IV(0x60) = 0x7f;
    IV(100) = 0xdf;
    IV(0x68) = 0x4f;
    IV(0x6c) = 0x7f;
    IV(0x80) = 0;
    SH(0xb0) = (short)thrashed_find_or_load_image(&DAT_0059484e);
    SH(0xb2) = (short)thrashed_find_or_load_image(&DAT_00594853);
    SH(0xb4) = (short)thrashed_find_or_load_image(&DAT_00594858);
    SH(0xb6) = (short)thrashed_find_or_load_image(&DAT_0059485d);
    SH(0xb8) = (short)thrashed_find_or_load_image(&DAT_00594862);
    SH(0xba) = (short)thrashed_find_or_load_image(&DAT_00594867);
    SH(0xac) = 0;
    SH(0xae) = 0;
    SH(0xa0) = (short)fe_text_width(*(char **)PSLOT(MenuEntry, obj, 0xc0), 0) + 0xf;
    SH(0xa2) = 0x12;
    SH(0xa8) = (short)fe_text_width(*(char **)PSLOT(MenuEntry, obj, 0xc4), 0) + 0xf;
    SH(0xaa) = 0x12;
    FLAGS8 |= 0x80;
    FLAGS8 &= 0xdf;
    colpick_build_hue_texture();
}

/* empty */
/* 0x47c1e0 */
void colpick_stub_empty(void)
{
}
