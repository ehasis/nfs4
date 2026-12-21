/* seg084: frontend "bar" widget (barw_*): a horizontal bar with a value/compare marker, used by the
   car pick / repair screens. Original module between fefx.c and menucom.c.
   Widget (int `widget` = pointer) fields: +0xb flags (0x10 small/green, 0x20 compare bar, 0x40 no
   animation, 0x80 frozen), +0xc x (short), +0xe y (short), +0x26..+0x2c hit rect (y,x,w,h),
   +0x58 value, +0x5c second value, +0x64 bar offset, +0x6c text id, +0x70 size index, +0x74 text. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

#define WB(w, o)    (*(unsigned char *)((char *)(w) + (o)))
#define WS(w, o)    (*(short *)((char *)(w) + (o)))
#define WD(w, o)    (*(int *)((char *)(w) + (o)))
#define WF(w, o)    (*(float *)((char *)(w) + (o)))
#define WTEXT(w)    (*(char **)PSLOT(MenuEntry, w, 0x74))   /* pointer slot: the literal text (ptr64) */
#define WX(w)       WS(w, 0xc)       /* original reads (int at +0xa) >> 16 */
#define WY(w)       WS(w, 0xe)       /* original reads (int at +0xc) >> 16 */




/* load the bar images (compare.qfs / circuit.qfs variants, 16 animation frames hi01..hi16) */
/* 0x4964f0 */
int barw_load_images(void *widget)
{
    char path2[260];
    char path1[260];
    char name[8];
    int i, ret, slot;
    char *fsh;
    void *saved;
    short sh;

    if ((WB(widget, 0xb) & 0x10) == 0) {
        g_img_fill_a = (short)thrashed_find_or_load_image((&DAT_005b81d8));
        g_img_fill_b = (short)thrashed_find_or_load_image((&DAT_005b81e0));
        sh = (short)thrashed_find_or_load_image((&DAT_005b81d0));
    } else {
        sprintf(path1, "%scompare.qfs", main_get_dir_string(0xb));
        fsh = (char *)(menu_load_cached_file(path1));
        g_img_fill_a = (short)thrashed_load_image_into_atlas(
            (unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)(&DAT_005975c2))), 0);
        g_img_fill_b = (short)thrashed_load_image_into_atlas(
            (unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)(&DAT_005975c7))), 0);
        sh = (short)thrashed_load_image_into_atlas(
            (unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)(&DAT_005975cc))), 0);
    }
    g_img_frame = sh;
    g_img_edge_bot = (short)thrashed_find_or_load_image((&DAT_005b81c0));
    g_img_edge_top = (short)thrashed_find_or_load_image((&DAT_005b81c8));
    g_bar_color2 = 0xffff0004;
    if ((WB(widget, 0xb) & 0x20) != 0) {
        saved = g_cached_qfs;
        sprintf(path2, "%s%s", main_get_dir_string(0xb), "circuit.qfs");
        g_cached_qfs = menu_load_cached_file(path2);
        g_img_bar_l = (short)thrashed_find_or_load_image((&DAT_005975e2));
        g_img_bar_r = (short)thrashed_find_or_load_image((&DAT_005975e7));
        g_img_bar_g = (short)thrashed_find_or_load_image((&DAT_005975ec));
        if (nfs4_stricmp(menu_get_current_screen()->name, (&DAT_005975f1)) == 0) {
            g_img_fill_b = (short)thrashed_find_or_load_image((&DAT_005975fa));
            g_bar_color2 = 0xffecd92e;
        }
        g_cached_qfs = saved;
    }
    ret = 0;
    for (i = 0; i < 16; i++) {
        sprintf(name, "hi%02d", i + 1);
        slot = (short)thrashed_find_or_load_image(name);
        (&g_img_anim)[i] = slot;
        ret = i;
    }
    return ret;
}

/* clamp v to 0..1 (the upper test compares the float's bits as a signed int) and store at +0x58 */
/* 0x4966e0 */
int barw_set_value(void *widget, float v)
{
    if (*(int *)&v > 0x3f800000)
        v = 1.0f;
    if (v < 0.0f)
        v = 0.0f;
    WF(widget, 0x58) = v;
    return 1;
}

/* same clamp, stored at +0x5c (second marker value) */
/* 0x496720 */
int barw_set_value2(void *widget, float v)
{
    if (*(int *)&v > 0x3f800000)
        v = 1.0f;
    if (v < 0.0f)
        v = 0.0f;
    WF(widget, 0x5c) = v;
    return 1;
}

/* text id (text_get) shown on the bar */
/* 0x496760 */
int barw_set_text_id(void *widget, int text_id)
{
    WD(widget, 0x6c) = text_id;
    return 1;
}

/* literal text shown when the text id is < 1 */
/* 0x496780 */
int barw_set_text_ptr(void *widget, char *text)
{
    WTEXT(widget) = text;
    return 1;
}

/* store the hit rect: +0x28 x, +0x26 y, +0x2a w, +0x2c h */
/* 0x4967a0 */
void barw_set_hit_rect(void *widget, short x, short y, short w, short h)
{
    WS(widget, 0x28) = x;
    WS(widget, 0x26) = y;
    WS(widget, 0x2a) = w;
    WS(widget, 0x2c) = h;
}

/* compare bar (flag 0x20): frame (when size index 0), fill up to +0x58, marker +0x5c, label.
   edx is forwarded by barw_draw_bar and ignored here. */
/* 0x4967e0 */
unsigned int barw_draw_compare_bar(void *widget, int unused)
{
    int i, len, x, y, xa;
    unsigned char *s;
    CC_F32 float v58, v5c;

    (void)unused;
    if (WD(widget, 0x70) == 0) {
        thrashed_draw_image(g_img_edge_top, 0xff, 0x41);
        thrashed_fill_rect_hgradient(0x108, 0x41, 0x26c, 0x42, 0x40ffffff, 0x40ffffff);
        thrashed_fill_rect_hgradient(0x108, 0xe9, 0x26c, 0xea, 0x40ffffff, 0x40ffffff);
        thrashed_fill_rect_hgradient(0xff, 0x4a, 0x100, 0xe1, 0x40ffffff, 0x40ffffff);
        thrashed_fill_rect_hgradient(0x274, 0x4a, 0x275, 0xe1, 0x40ffffff, 0x40ffffff);
        thrashed_draw_image(g_img_edge_bot, 0xff, 0xe1);
        thrashed_draw_image_mirrored(g_img_edge_top, 0x26c, 0x41);
        thrashed_draw_image_mirrored(g_img_edge_bot, 0x26c, 0xe1);
        for (i = 0; i < 11; i++) {
            thrashed_draw_image(g_img_edge_top, i * 0x19 + 0x162, 0x41);
            thrashed_draw_image(g_img_edge_bot, i * 0x19 + 0x162, 0xe1);
            thrashed_fill_rect_hgradient(i * 0x19 + 0x162, 0x4a, i * 0x19 + 0x163, 0xe1, 0x40ffffff, 0x40ffffff);
        }
    }
    x = WX(widget);
    y = WY(widget);
    thrashed_draw_image(g_img_frame, x - 5, y - 3);
    thrashed_draw_image(g_img_bar_g, x + 100, y + 1);
    len = 250;
    xa = x + WD(widget, 0x64);
    thrashed_fill_rect_hgradient((int)(xa + len * WF(widget, 0x58) + g_cf_m7), y + 1, xa + len - 6, y + 0xe,
                                 0xff10007b, 0xff2020de);
    if (WF(widget, 0x58) != WF(widget, 0x5c)) {
        if (!(len * WF(widget, 0x58) >= g_cf_p7)) {
            int x2 = (int)(len * WF(widget, 0x5c) + xa + g_cf_m7);
            int x1 = (int)(xa + len * WF(widget, 0x58) + g_cf_p6);
            thrashed_fill_rect_hgradient(x1, y + 1, x2, y + 0xe, 0xff6d0000, g_bar_color2);
        } else {
            int x2 = (int)(len * WF(widget, 0x5c) + xa + g_cf_m7);
            int x1 = (int)(xa + len * WF(widget, 0x58) + g_cf_m6);
            thrashed_fill_rect_hgradient(x1, y + 1, x2, y + 0xe, 0xff6d0000, g_bar_color2);
        }
        thrashed_draw_image(g_img_fill_b, (int)(xa + len * WF(widget, 0x5c) + g_cf_m7), y + 1);
    }
    thrashed_draw_image(g_img_bar_l, x + WD(widget, 0x64), y + 1);
    if (!(len * WF(widget, 0x58) >= g_cf_p6))
        thrashed_draw_image(g_img_bar_r, x + WD(widget, 0x64) + 7, y + 1);
    else
        thrashed_draw_image(g_img_bar_r, (int)(xa + len * WF(widget, 0x58) + g_cf_m7), y + 1);
    v5c = WF(widget, 0x5c);
    v58 = WF(widget, 0x58);
    barw_set_hit_rect(widget, (short)(int)(xa + len * WF(widget, 0x58) + g_cf_m2), (short)y,
                      (short)(int)((v5c - v58) * len + 1.0f), 0xd);
    if (WD(widget, 0x6c) > 0)
        s = (unsigned char *)text_get(WD(widget, 0x6c));
    else
        s = (unsigned char *)WTEXT(widget);
    fe_text_set_param1(0.3f);
    if (s != NULL)
        fe_draw_text_aligned(s, x + 0xb, y - 2, 0x12, 0, 0xffffffff);
    fe_text_set_param1(0.0f);
    if ((WB(widget, 0xb) & 0x40) == 0)
        thrashed_draw_image((&g_img_anim)[g_anim_frame], (int)(xa + len * WF(widget, 0x5c)), y - 1);
    return 0;
}

/* normal bar: frame, filled part up to +0x58 (red or green by flag 0x10), hit rect, label */
/* 0x496d90 */
unsigned int barw_draw_bar(void *widget, int unused)
{
    int len, x, y, xa, yy;
    unsigned char *s;
    unsigned int color;

    if ((WB(widget, 0xb) & 0x20) != 0)
        return barw_draw_compare_bar(widget, unused);
    len = 250;
    x = WX(widget);
    y = WY(widget);
    if ((WB(widget, 0xb) & 0x10) == 0) {
        thrashed_draw_image(g_img_frame, x - 5, y - 3);
        thrashed_draw_image(g_img_fill_a, x + WD(widget, 0x64), y + 1);
        xa = x + WD(widget, 0x64);
        yy = y + 1;
    } else {
        len = 0xa0;
        thrashed_draw_image(g_img_frame, x, y);
        thrashed_draw_image(g_img_fill_a, x + WD(widget, 0x64) + 0x69, y + 3);
        xa = x + WD(widget, 0x64) + 0x69;
        yy = y + 3;
    }
    thrashed_draw_image(g_img_fill_b, (int)(xa + len * WF(widget, 0x58) + g_cf_m7b), yy);
    if ((WB(widget, 0xb) & 0x10) != 0) {
        xa = x + WD(widget, 0x64) + 0x6e;
        thrashed_fill_rect_gradient_xy(xa, y + 3, (int)(xa + len * WF(widget, 0x58) + g_cf_m10), y + 0xc,
                                       0xff006d01, 0xff02fe01, 0xff02fe01, 0xff006d01);
        if ((g_render_flags & 1) == 0) {
            xa = x + WD(widget, 0x64) + 0x6e;
            thrashed_fill_rect_gradient_xy(xa, y + 4, (int)(xa + len * WF(widget, 0x58) + g_cf_m10), y + 5,
                                           0x19ffffff, 0x19ffffff, 0x19ffffff, 0x19ffffff);
            thrashed_fill_rect_gradient_xy(xa, y + 5, (int)(xa + len * WF(widget, 0x58) + g_cf_m10), y + 6,
                                           0x32ffffff, 0x32ffffff, 0x32ffffff, 0x32ffffff);
            thrashed_fill_rect_gradient_xy(xa, y + 6, (int)(xa + len * WF(widget, 0x58) + g_cf_m10), y + 7,
                                           0x19ffffff, 0x19ffffff, 0x19ffffff, 0x19ffffff);
        }
    } else {
        xa = x + WD(widget, 0x64) + 7;
        thrashed_fill_rect_hgradient(xa, y + 1, (int)(xa + len * WF(widget, 0x58) + g_cf_m14), y + 0xe,
                                     0xff6d0000, 0xffff0004);
    }
    xa = x + WD(widget, 0x64);
    barw_set_hit_rect(widget, (short)(int)(xa + len * WF(widget, 0x5c) + g_cf_m2b), (short)y, 6, 0xd);
    if (WD(widget, 0x6c) > 0 && (WB(widget, 0xb) & 0x10) == 0)
        s = (unsigned char *)text_get(WD(widget, 0x6c));
    else
        s = (unsigned char *)WTEXT(widget);
    fe_text_set_param1((WB(widget, 0xb) & 0x10) ? 0.0f : 0.3f);
    color = menu_is_editing_text() ? 0xff0b5bc8 : 0xffffffff;
    if (s != NULL) {
        if ((WB(widget, 0xb) & 0x10) != 0)
            fe_draw_text_aligned(s, x + WD(widget, 0x64) + 0x55, y - 2, 0x12, 1, color);
        else
            fe_draw_text_aligned(s, x + 0xb, y - 2, 0x12, 0, 0xffffffff);
    }
    fe_text_set_param1(0.0f);
    return 0;
}

/* returns 7 when the mouse is inside the hit rect, else 0 */
/* 0x497210 */
unsigned int barw_hit_test(void *widget)
{
    return mouse_point_in_packed_rect((short *)((char *)widget + 0x26)) ? 7 : 0;
}

/* 0x497240 */
unsigned int barw_stub_return_0_497240(void)
{
    return 0;
}

/* 0x497280 */
unsigned int barw_stub_return_0_497280(void)
{
    return 0;
}

/* load the images, restart the animation, return the widget */
/* 0x4972a0 */
void *barw_init_widget(void *widget)
{
    barw_load_images(widget);
    g_anim_frame = 0;
    return widget;
}

/* default size (+0xc/+0xe words) from 4-byte tables indexed by +0x70, table by flags 0x20/0x10 */
/* 0x4972e0 */
void barw_set_default_size(void *widget)
{
    if ((WB(widget, 0xb) & 0x20) != 0) {
        WS(widget, 0xc) = *(short *)(&DAT_005b81e6 + WD(widget, 0x70) * 4);
        WS(widget, 0xe) = *(short *)(&DAT_005b81e8 + WD(widget, 0x70) * 4);
        return;
    }
    if ((WB(widget, 0xb) & 0x10) != 0) {
        WS(widget, 0xc) = *(short *)(&DAT_005b81fe + WD(widget, 0x70) * 4);
        WS(widget, 0xe) = *(short *)(&DAT_005b8200 + WD(widget, 0x70) * 4);
        return;
    }
    hook_stub_return_arg3(0xe, 1, &DAT_0059762c);   /* logs "nothing?!?\n" */
}

/* advance the animation frame while *timer > 0.1, wrapping modulo 16 */
/* 0x497380 */
unsigned int barw_tick_animation(void *widget, int unused, float *timer)
{
    int frame = g_anim_frame;

    (void)unused;
    if ((WB(widget, 0xb) & 0x80) == 0) {
        while (DAT_0059763c < *timer) {
            frame++;
            *timer = *timer + DAT_00597644;
        }
        frame = frame % 16;
    }
    g_anim_frame = frame;
    return 0;
}

/* 0x497400 */
unsigned int barw_identity_497400(unsigned int v)
{
    return v;
}

/* 0x497420 */
unsigned int barw_identity_497420(unsigned int v)
{
    return v;
}
