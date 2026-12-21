/* seg098: frontend slider widget (slider_*): single-knob and two-knob ("dual") sliders with arrows and
   a track, in normal and "alt render" mode. Original module between fefx.c and menucom.c.
   Slider fields (`slider` = the widget): +8 flags (1 disabled, 0x20 dragging), +0xc x, +0xe y (shorts),
   +0x24..+0x2c rect, +0x58 show-value flag, +0x59 anchored, +0x5a/+0x5b anchor index / alpha,
   +0x5c anchor table index, +0x5e kind (2 = dual), +0x60 step, +0x64/+0x68 arrow steps, +0x70/+0x74
   values (floats), +0x7c/+0x80/+0x84 labels, +0x88 callback, +0x8c.. per-part rects (8 bytes each:
   y, x, w, h), +0xc4 repeat timer, +0xc8 drag state, +0xca arrow repeat state. Part tables:
   0x5b9920 (normal images) and 0x5b9680 (alt mode) indexed [kind * 7 + part]. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define SB(s, o)    (*(unsigned char *)((char *)(s) + (o)))
#define SS(s, o)    (*(short *)((char *)(s) + (o)))
#define SD(s, o)    (*(int *)((char *)(s) + (o)))
#define SF(s, o)    (*(float *)((char *)(s) + (o)))
#define HI(s, o)    SS(s, (o) + 2)      /* the original reads the int at +o and shifts it right by 16 */
#define PW(p, o)    (*(short *)((char *)(p) + (o)))
#define PD(p, o)    (*(unsigned int *)((char *)(p) + (o)))

#define PARTS(kind, part)      (((void **)&DAT_005b9920)[(kind) * 7 + (part)])
#define PARTS_ALT(kind, part)  (((void **)&DAT_005b9680)[(kind) * 7 + (part)])
#define KIND(s)     SS(s, 0x5e)

typedef void (*slider_cb_t)(void *, void *);
/* pointer slots: the labels (+0x7c/+0x80/+0x84) and the callback (+0x88) */
#define SLABEL(s, o) (*(unsigned char **)PSLOT(MenuEntry, s, o))   /* the slider: a menu entry (R09b) */
#define SCB(s)      (*(slider_cb_t *)PSLOT(MenuEntry, s, 0x88))
typedef short (__stdcall *getkeystate_t)(int);
#include "sdl_plat.h"
#define ASYNC_KEY(vk) ((short)sdlp_async_key_state(vk))      /* camada 2: SDL's keyboard state */

/* half of a short, rounding toward zero (the compiler's signed /2) */
#define HALF(v)     ((v) / 2)

/* call the +0x88 callback: the original passes the slider in both EAX and EDX */
#define CALL_CB(s)  do { if (SCB(s) != 0) SCB(s)((s), (s)); } while (0)

/* step for the arrows: +0x60 when it is in (0, 1], else the fallback field */
#define STEP_OF(s, alt, out) do { \
        if (0.0f >= SF(s, 0x60) || SD(s, 0x60) > 0x3f800000) out = SF(s, alt); else out = SF(s, 0x60); \
    } while (0)

/* place the parts of a slider: rect of each part from the image sizes (normal) or the alt rect table */
/* 0x4b8de0 */
void slider_layout_parts(void *slider)
{
    int i;
    short w, h;
    unsigned char *p;
    short *pa;

    for (i = 0; i < (&g_part_count)[KIND(slider)]; i++) {
        if (g_fe_alt_render_mode == 0) {
            p = (unsigned char *)PARTS(KIND(slider), i);
            if (p != NULL) {
                if (PW(p, 4) == -1) {
                    thrashed_get_image_size(PW(p, 0x10), &w, &h);
                    SS(slider + i * 8, 0x8e) = SS(slider, 0xc) + PW(p, 0x12);
                    SS(slider + i * 8, 0x8c) = SS(slider, 0xe) + PW(p, 0x14);
                } else {
                    thrashed_get_image_size(PW(p, 4), &w, &h);
                    SS(slider + i * 8, 0x8e) = SS(slider, 0xc) + PW(p, 6);
                    SS(slider + i * 8, 0x8c) = SS(slider, 0xe) + PW(p, 8);
                }
                SS(slider + i * 8, 0x90) = w;
                SS(slider + i * 8, 0x92) = h;
            }
        } else {
            pa = (short *)PARTS_ALT(KIND(slider), i);
            if (pa != NULL) {
                SS(slider + i * 8, 0x8e) = SS(slider, 0xc) + pa[2];
                SS(slider + i * 8, 0x8c) = SS(slider, 0xe) + pa[3];
                SS(slider + i * 8, 0x90) = pa[0];
                SS(slider + i * 8, 0x92) = pa[1];
            }
        }
    }
}

/* resolve the 3 image names of each part into image slots (normal mode only) */
/* 0x4b8fc0 */
void slider_load_images(void *slider)
{
    int i;
    unsigned char *p;

    if (g_fe_alt_render_mode == 0) {
        for (i = 0; i < (&g_part_count)[KIND(slider)]; i++) {
            p = (unsigned char *)PARTS(KIND(slider), i);
            if (p != NULL) {
                PW(p, 4) = (short)thrashed_find_or_load_image_noflush(*(char **)PSLOT_DATA(p));   /* p: a part record of the data block */
                PW(p, 0x10) = (short)thrashed_find_or_load_image_noflush(*(char **)PSLOT_DATA(p + 0xc));
                PW(p, 0x1c) = (short)thrashed_find_or_load_image_noflush(*(char **)PSLOT_DATA(p + 0x18));
            }
        }
    }
}

/* mouse strictly inside the rect of part `part` */
/* 0x4b9060 */
int slider_hit_test_part(void *slider, int part)
{
    if (HI(slider + part * 8, 0x8c) < cl_mouse_x
        && cl_mouse_x < HI(slider + part * 8, 0x8e) + HI(slider + part * 8, 0x8c)
        && HI(slider + part * 8, 0x8a) < cl_mouse_y
        && cl_mouse_y < HI(slider + part * 8, 0x90) + HI(slider + part * 8, 0x8a))
        return 1;
    return 0;
}

/* last part under the mouse (scans from the highest part down), or -1 */
/* 0x4b9110 */
int slider_find_part_under_mouse(void *slider)
{
    int part = (&g_part_count)[KIND(slider)];

    do {
        part--;
        if (part < 0)
            return -1;
    } while (slider_hit_test_part(slider, part) == 0);
    return part;
}

/* left end of the track */
/* 0x4b9170 */
int slider_get_track_left(void *slider)
{
    if (g_fe_alt_render_mode != 0)
        return HI(slider, 0x8c) + 0xc;
    if (KIND(slider) == 1)
        return HI(slider, 0x8c) + 0x1d;
    return HI(slider, 0x94) + 8;
}

/* right end of the track */
/* 0x4b91d0 */
int slider_get_track_right(void *slider)
{
    if (g_fe_alt_render_mode != 0)
        return HI(slider, 0x8e) + HI(slider, 0x8c) - 0x1d;
    if (KIND(slider) == 1)
        return HI(slider, 0x8e) + HI(slider, 0x8c) - 0x1e;
    return HI(slider, 0x96) + HI(slider, 0x94) - 7;
}

/* 0x4b9260 */
int slider_get_track_length(void *slider)
{
    int right = slider_get_track_right(slider);
    int left = slider_get_track_left(slider);

    return right - left;
}

/* knob offset in pixels: track length * value (+0x70), truncated */
/* 0x4b9290 */
int slider_get_track_pixels(void *slider)
{
    int len = slider_get_track_length(slider);

    return (int)(len * SF(slider, 0x70));
}

/* snap `value` to a multiple of `step` (0 = no snapping), clamped to 0..1.
   Original bug reproduced: the lower clamp of the step looks at `value` instead of `step`. */
/* 0x4b92c0 */
float slider_quantize_value(float step, float value)
{
    CC_F32 float q, fl;
    CC_F32 float frac, res;

    res = 0.0f;
    q = 0.0f;
    fl = 0.0f;
    frac = 0.0f;
    if (*(int *)&step > 0x3f800000) {
        step = 1.0f;
    } else if (0.0f > value) {
        step = 0.0f;
    }
    if ((*(unsigned int *)&step & 0x7fffffff) != 0) {
        q = value / step;
        fl = (float)floor(q);
        frac = (float)fabs(q - fl);
        if ((*(unsigned int *)&frac & 0x7fffffff) != 0) {
            if (*(int *)&frac >= 0x3f000000)
                res = (1.0f + fl) * step;
            else
                res = fl * step;
        } else {
            res = value;
        }
    } else {
        res = value;
    }
    if (*(int *)&res > 0x3f800000)
        res = 1.0f;
    else if (0.0f > res)
        res = 0.0f;
    return res;
}

/* set the (single) value 0..1, move the knob, call the callback */
/* 0x4b9390 */
void slider_set_single_value(void *slider, float value, int unused)
{
    (void)unused;
    if (!(1.0f >= value))
        value = 1.0f;
    else if (value < 0.0f)
        value = 0.0f;
    value = slider_quantize_value(SF(slider, 0x60), value);
    SF(slider, 0x70) = value;
    SS(slider, 0x9e) = (short)(slider_get_track_left(slider) + slider_get_track_pixels(slider)
                               - HALF(HI(slider, 0x9e)));
    CALL_CB(slider);
}

/* set the value from a pixel offset along the track */
/* 0x4b9450 */
void slider_set_single_pixel(void *slider, int pixel, int unused)
{
    CC_F32 float value = 0.0f;
    int len;
    short px;

    (void)unused;
    px = (short)pixel;
    len = slider_get_track_length(slider);
    if (px < 0)
        value = 0.0f;
    else if (px > len)
        value = 1.0f;
    else
        value = (float)px / (float)len;
    value = slider_quantize_value(SF(slider, 0x60), value);
    SF(slider, 0x70) = value;
    SS(slider, 0x9e) = (short)(slider_get_track_left(slider) + slider_get_track_pixels(slider)
                               - HALF(HI(slider, 0x9e)));
    CALL_CB(slider);
}


/* alt-render draw of a single slider: textured quads for the parts, flat quad + clip for the fill,
   labels and the "%d%c" value text */
/* 0x4b9540 */
int slider_draw_single_alt(void *slider, int active)
{
    char buf[32];
    unsigned int tcolor, base, qcolor, c1, c2;
    int part, x0, y0, w, h, x, y, x2, y2, gfx1, lineh;
    int X, Y, WID, HGT, midy, ty, tx;
    int cx, cy, cw, ch, xm, x3, a, b, t1, t2, t3, t4;
    unsigned int *pt;
    unsigned char *p;
    CC_F32 float q, t;

    memcpy(buf, &DAT_00741bf0, 32);
    lineh = 14;
    if (g_quit_type != 0 && (SB(slider, 0x24) & 1) == 0)
        SB(slider, 8) |= 1;
    if ((SB(slider, 8) & 1) != 0) {
        tcolor = 0xff908080;
        base = 0x444444;
    } else {
        tcolor = active ? 0xffffffff : 0xff34f9d5;
        base = 0xffffff;
    }
    gfx1 = (g_render_flags & 1) != 0 ? 1 : 0;
    for (part = 0; part < (&g_part_count)[KIND(slider)]; part++) {
        p = (unsigned char *)PARTS_ALT(KIND(slider), part);
        x0 = SS(slider, 0xc);
        y0 = SS(slider, 0xe);
        w = HI(slider + part * 8, 0x8e);
        h = HI(slider + part * 8, 0x90);
        if (SB(slider, 0x5a) != 0 && (g_render_flags & 1) == 0)
            qcolor = base | (unsigned int)SB(slider, 0x5b) << 24;
        else
            qcolor = base - 0x1000000;
        switch (part) {
        case 0:
            x = x0 + PW(p, 4);
            y = y0 + PW(p, 6);
            x2 = gfx1 + (HALF(w) + x0);
            y2 = y0 + h;
            thrashed_draw_transformed_quad_tex(x, y, x2, y0, x2, y2, x, y2,
                PD(p, 8), PD(p, 0xc), PD(p, 0x10), PD(p, 0x14), PD(p, 0x18), PD(p, 0x1c), PD(p, 0x20),
                PD(p, 0x24), g_tex_ui, qcolor);
            xm = x0 + HALF(w);
            x3 = gfx1 + (HALF(w) + xm);
            thrashed_draw_transformed_quad_tex(x3, y, xm, y0, xm, y2, x3, y2,
                PD(p, 8), PD(p, 0xc), PD(p, 0x10), PD(p, 0x14), PD(p, 0x18), PD(p, 0x1c), PD(p, 0x20),
                PD(p, 0x24), g_tex_ui, qcolor);
            x = HI(slider, 0x8c) + 0x10;
            y = HI(slider, 0x8a) + 2;
            x2 = HI(slider, 0x8e) + HI(slider, 0x8c) - 0x10;
            a = HI(slider, 0x8e) + HI(slider, 0x8c) - 1;
            y2 = HI(slider, 0x90) + HI(slider, 0x8a) - 2;
            b = HI(slider, 0x8c) + 1;
            if (SB(slider, 0x5a) != 0 && (g_render_flags & 1) == 0) {
                c1 = (unsigned int)SB(slider, 0x5b) << 24 | 0x15052d;
                c2 = (unsigned int)SB(slider, 0x5b) << 24 | 0xff40;
            } else {
                c1 = 0xff15052d;
                c2 = 0xff00ff40;
            }
            screen_get_clip_rect(&cx, &cy, &cw, &ch);
            t1 = (int)(DAT_00598a57 * ((HI(slider, 0x90) + 4) * g_scr_h));
            t2 = (int)(DAT_00598a5f * ((HI(slider, 0x9c) + HALF(HI(slider, 0x9e)) - x0) * g_scr_w));
            t3 = (int)(DAT_00598a57 * ((y0 - 2) * g_scr_h));
            t4 = (int)(DAT_00598a5f * (x0 * g_scr_w));
            screen_set_clip_rect(t4, t3, t2, t1);
            thrashed_draw_transformed_quad_flat(x, y, x2, y, a, y2, b, y2, c1, c2, c2, c1);
            screen_set_clip_rect(cx, cy, cw, ch);
            break;
        case 2:
        case 3:
        case 4:
            if (part == 2)
                x0 = HI(slider, 0x9c);
            if (slider_hit_test_part(slider, part) != 0 && (SB(slider, 8) & 1) == 0) {
                x = x0 + PW(p, 0x28);
                y = y0 + PW(p, 0x2a);
            } else {
                x = x0 + PW(p, 4);
                y = y0 + PW(p, 6);
            }
            x2 = x + w;
            y2 = y + h;
            if (part == 4) {
                int tmp = x2;
                x2 = x;
                x = tmp;
            }
            if (slider_hit_test_part(slider, part) != 0 && (SB(slider, 8) & 1) == 0)
                pt = (unsigned int *)((char *)p + 0x2c);
            else
                pt = (unsigned int *)((char *)p + 8);
            thrashed_draw_transformed_quad_tex(x, y, x2, y, x2, y2, x, y2,
                pt[0], pt[1], pt[2], pt[3], pt[4], pt[5], pt[6], pt[7], g_tex_ui, qcolor);
            break;
        default:
            break;
        }
    }
    X = HI(slider, 0x26);
    Y = HI(slider, 0x24);
    WID = HI(slider, 0x28);
    HGT = HI(slider, 0x2a);
    midy = Y + HALF(HGT);
    if (SLABEL(slider, 0x80) != 0 || SLABEL(slider, 0x84) != 0) {
        fe_text_select_font(0);
        ty = Y - lineh;
        if (SLABEL(slider, 0x80) != 0)
            fe_draw_text_aligned(SLABEL(slider, 0x80), HI(slider, 0xa4), ty, 0, 0, tcolor);
        if (SLABEL(slider, 0x84) != 0)
            fe_draw_text_aligned(SLABEL(slider, 0x84), HI(slider, 0xac) + HI(slider, 0xae), ty, 0, 1,
                                 tcolor);
    }
    if (SLABEL(slider, 0x7c) != 0) {
        fe_text_select_font(0);
        fe_draw_text_aligned(SLABEL(slider, 0x7c), X - 0x28, midy - HALF(lineh), 0, 1, tcolor);
    }
    if (SB(slider, 0x58) != 1)
        return 0;
    ty = midy - HALF(lineh);
    tx = X + WID + 10;
    q = slider_quantize_value(0.01f, SF(slider, 0x70));
    t = -(DAT_00598a67 - q) * DAT_00598a6b * DAT_00598a6f;
    if (0.0f > t)
        t = t + DAT_00598a73;
    else
        t = t + DAT_00598a77;
    sprintf(buf, "%d%c", (int)t, 0x25);
    fe_draw_text_aligned((unsigned char *)buf, tx, ty, 0, 0, tcolor);
    return 0;
}

/* normal (non alt) draw of a single slider: image parts, label texts, value in percent.
   ORIGINAL BUG: for the sliders that are neither kind 1 nor anchored (+0x59 == 0) the y of the label text
   (and of the "NN%" value text, which reuses it) is `uninitialised stack local - 7`; the alt-mode twin
   (slider_draw_single_alt) uses (top + height / 2) - 7 there, so the local was meant to be the vertical
   middle. The garbage value cannot be reproduced; we use that middle (0 would put the texts off screen). */
/* 0x4b9df0 */
int slider_draw_single(void *slider, int active)
{
    char buf[32];
    unsigned int tcolor, qcolor, c_pulse;
    int alpha, part, x0, y0, X, Y, WID, ty, tx, align, xend, xg, yg;
    int cx, cy, cw, ch;
    int lineh = 14;
    int midy;                  /* original: uninitialised */
    unsigned char *p;
    CC_F32 float q, t;

    memcpy(buf, &DAT_00741c10, 32);
    if (g_quit_type != 0 && (SB(slider, 0x24) & 1) == 0)
        SB(slider, 8) |= 1;
    if (SB(slider, 0x59) != 0 && fewid_trans_is_idle() == 0)
        alpha = fewid_calc_slot_alpha(HI(slider, 0xc));
    else if (SB(slider, 0x5a) != 0 && (g_render_flags & 1) == 0)
        alpha = SB(slider, 0x5b);
    else
        alpha = 255;
    qcolor = (unsigned int)alpha << 24 | 0xffffff;
    if ((SB(slider, 8) & 1) != 0)
        tcolor = 0x908080;
    else if (active != 0)
        tcolor = 0xffffff;
    else
        tcolor = 0x34f9d5;
    tcolor |= (unsigned int)alpha << 24;
    for (part = 0; part < (&g_part_count)[KIND(slider)]; part++) {
        p = (unsigned char *)PARTS(KIND(slider), part);
        if (p == 0)
            continue;
        x0 = SS(slider, 0xc);
        y0 = SS(slider, 0xe);
        switch (part) {
        case 0:
            if (slider_hit_test_part(slider, part) != 0 && (SB(slider, 8) & 1) == 0) {
                c_pulse = fewid_pulse_color(0xff);
                if (KIND(slider) == 1) {
                    thrashed_draw_image_tinted(PW(p, 0x10), PW(p, 0x12) + x0, y0 + PW(p, 0x14), qcolor);
                    thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x0, y0 + PW(p, 8), qcolor);
                } else {
                    thrashed_draw_image_tinted(PW(p, 0x10), PW(p, 0x12) + x0, y0 + PW(p, 0x14), qcolor);
                    fewid_pulse_tick();
                    if ((g_render_flags & 1) == 0)
                        thrashed_draw_image_tinted(PW(p, 0x1c), PW(p, 0x1e) + x0, y0 + PW(p, 0x20), c_pulse);
                }
            } else {
                thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x0, y0 + PW(p, 8), qcolor);
            }
            break;
        case 1:
            if ((g_render_flags & 1) != 0) {
                xend = HI(slider, 0x9c) + 10;
                xg = SS(slider, 0xc) + PW(p, 6);
                yg = SS(slider, 0xe) + PW(p, 8);
                if (xend > xg)
                    thrashed_fill_rect_gradient_xy(xg, yg, xend, yg + 10, 0xffff0000, 0xff00ff00, 0xff00ff00, 0xffff0000);
            } else {
                screen_get_clip_rect(&cx, &cy, &cw, &ch);
                screen_set_clip_rect(0, 0, HI(slider, 0x9c) + 10, 0x1e0);
                thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x0, y0 + PW(p, 8), qcolor);
                screen_set_clip_rect(cx, cy, cw, ch);
            }
            break;
        case 2:
        case 3:
        case 4:
            if (part == 2)
                x0 = HI(slider, 0x9c);
            if (slider_hit_test_part(slider, part) != 0 && (SB(slider, 8) & 1) == 0) {
                thrashed_draw_image_tinted(PW(p, 0x10), PW(p, 0x12) + x0, y0 + PW(p, 0x14), qcolor);
                if (mouse_poll_click_key() != 0 && (g_render_flags & 1) == 0)
                    thrashed_draw_image_tinted(PW(p, 0x1c), PW(p, 0x1e) + x0, y0 + PW(p, 0x20), qcolor);
            } else {
                thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x0, y0 + PW(p, 8), qcolor);
            }
            break;
        default:
            break;
        }
    }
    X = HI(slider, 0x26);
    Y = HI(slider, 0x24);
    WID = HI(slider, 0x28);
    midy = Y + HALF(HI(slider, 0x2a));      /* original: never written */
    if (SLABEL(slider, 0x80) != 0 || SLABEL(slider, 0x84) != 0) {
        fe_text_select_font(0);
        ty = Y - lineh - 2;
        if (SLABEL(slider, 0x80) != 0)
            fe_draw_text_aligned(SLABEL(slider, 0x80), HI(slider, 0xa4), ty, 0, 0, tcolor);
        if (SLABEL(slider, 0x84) != 0)
            fe_draw_text_aligned(SLABEL(slider, 0x84), HI(slider, 0xac) + HI(slider, 0xae), ty, 0, 1,
                                 tcolor);
    }
    fe_text_select_font(0);
    if (KIND(slider) == 1) {
        ty = HI(slider, 0xc) - 0x14;
        tx = HI(slider, 0xa);
        align = 0;
    } else if (SB(slider, 0x59) != 0) {
        ty = (&g_anchor_y)[HI(slider, 0x5a)];
        tx = fewid_calc_slot_x(ty) + 0x12;
        align = 0;
    } else {
        ty = midy - HALF(lineh);
        tx = X - 10;
        align = 1;
    }
    if (SLABEL(slider, 0x7c) != 0)
        fe_draw_text_aligned(SLABEL(slider, 0x7c), tx, ty, 0, align, tcolor);
    if (alpha <= 10 || SB(slider, 0x58) != 1)
        return 0;
    tx = X + WID - 0xf;
    align = 0;
    q = slider_quantize_value(0.01f, SF(slider, 0x70));
    t = -(DAT_00598a83 - q) * DAT_00598a87 * DAT_00598a8b;
    if (0.0f > t)
        t = t + DAT_00598a8f;
    else
        t = t + DAT_00598a93;
    sprintf(buf, "%d%c", (int)t, 0x25);
    fe_draw_text_aligned((unsigned char *)buf, tx, ty, 0, align, tcolor);
    return 0;
}

/* mouse handling of a single slider: track drag and arrow auto-repeat */
/* 0x4ba4b0 */
void slider_update_mouse_single(void *slider)
{
    int part = -1, pixel = 0;
    CC_F32 float step;
    unsigned int d;

    if (mouse_poll_click_key() == 0) {
        SB(slider, 8) &= 0xdf;
        SS(slider, 0xc8) = 0;
        SB(slider, 0xca) = 0xff;
        return;
    }
    if (SS(slider, 0xc8) != 0)
        part = 2;
    else
        part = slider_find_part_under_mouse(slider);
    if (part == 2) {
        SB(slider, 8) |= 0x20;
        SS(slider, 0xc8) = 1;
    } else {
        if (part == 3 && SB(slider, 0xca) != 3) {
            SD(slider, 0xc4) = g_ticks;
            SB(slider, 8) |= 0x20;
            SB(slider, 0xca) = 3;
        } else if (part == 4 && SB(slider, 0xca) != 4) {
            SD(slider, 0xc4) = g_ticks;
            SB(slider, 8) |= 0x20;
            SB(slider, 0xca) = 4;
        }
        if (SS(slider, 0xc8) == 0)
            goto steps;
    }
    if (part == 2) {
        if (slider_get_track_right(slider) < cl_mouse_x) {
            pixel = slider_get_track_length(slider);
        } else if (slider_get_track_left(slider) > cl_mouse_x) {
            pixel = 0;
        } else {
            pixel = cl_mouse_x - slider_get_track_left(slider);
        }
        if (slider_get_track_pixels(slider) != pixel)
            slider_set_single_pixel(slider, pixel, 0);
    } else {
        SS(slider, 0xc8) = 0;
    }
steps:
    STEP_OF(slider, 0x64, step);
    if (SB(slider, 0xca) == 3 && part == 3) {
        d = (unsigned int)(g_ticks - SD(slider, 0xc4));
        if (d >= 0x20) {
            SF(slider, 0x70) = SF(slider, 0x70) - step;
            if (SF(slider, 0x70) < 0.0f)
                SD(slider, 0x70) = 0;
            slider_set_single_value(slider, SF(slider, 0x70), 0);
            SD(slider, 0xc4) = g_ticks;
        }
        return;
    }
    if (SB(slider, 0xca) == 4 && part == 4) {
        d = (unsigned int)(g_ticks - SD(slider, 0xc4));
        if (d >= 0x20) {
            SF(slider, 0x70) = SF(slider, 0x70) + step;
            if (!(1.0f >= SF(slider, 0x70)))
                SD(slider, 0x70) = 0x3f800000;
            slider_set_single_value(slider, SF(slider, 0x70), 0);
            SD(slider, 0xc4) = g_ticks;
        }
        return;
    }
    SB(slider, 0xca) = 0xff;
}

/* keys: left (0x4b00) / right (0x4d00) change the value by a step, Enter acts on the arrow under the mouse */
/* 0x4ba7a0 */
int slider_handle_key_single(void *slider, int unused, unsigned short key)
{
    int ret = 0, part;
    CC_F32 float step;

    (void)unused;
    STEP_OF(slider, 0x64, step);
    if (SS(slider, 0xc8) == 0) {
        if (key < 0x4b00) {
            if (key == 0xd) {
                part = slider_find_part_under_mouse(slider);
                if (part == 3) {
                    SF(slider, 0x70) = SF(slider, 0x70) - step;
                    if (SF(slider, 0x70) < 0.0f)
                        SD(slider, 0x70) = 0;
                    slider_set_single_value(slider, SF(slider, 0x70), 0);
                    ret = 2;
                } else if (part == 4) {
                    SF(slider, 0x70) = SF(slider, 0x70) + step;
                    if (!(1.0f >= SF(slider, 0x70)))
                        SD(slider, 0x70) = 0x3f800000;
                    slider_set_single_value(slider, SF(slider, 0x70), 0);
                    ret = 2;
                }
            }
        } else if (key < 0x4b01) {
            SF(slider, 0x70) = SF(slider, 0x70) - step;
            if (SF(slider, 0x70) < 0.0f)
                SD(slider, 0x70) = 0;
            slider_set_single_value(slider, SF(slider, 0x70), 0);
            ret = 2;
        } else if (key == 0x4d00) {
            SF(slider, 0x70) = SF(slider, 0x70) + step;
            if (!(1.0f >= SF(slider, 0x70)))
                SD(slider, 0x70) = 0x3f800000;
            slider_set_single_value(slider, SF(slider, 0x70), 0);
            ret = 2;
        }
    }
    return ret;
}

/* anchored sliders: x/y come from the anchor tables */
/* 0x4ba960 */
void slider_apply_anchor_pos(void *slider)
{
    if (SB(slider, 0x59) != 0) {
        SS(slider, 0xe) = (&g_anchor_y)[SS(slider, 0x5c)];
        SS(slider, 0xc) = (&g_anchor_x)[SS(slider, 0x5c)];
    }
}

/* hit rect of a single slider: position, width over the track part, tallest part */
/* 0x4ba9c0 */
void slider_update_bounds_single(void *slider)
{
    short hgt;

    SS(slider, 0x28) = SS(slider, 0xc);
    SS(slider, 0x26) = SS(slider, 0xe);
    SS(slider, 0x2a) = SS(slider, 0x90) + SS(slider, 0xb0) + SS(slider, 0xb0);
    hgt = SS(slider, 0xa2);
    if (hgt < SS(slider, 0x92))
        hgt = SS(slider, 0x92);
    if (hgt < SS(slider, 0xaa))
        hgt = SS(slider, 0xaa);
    if (hgt < SS(slider, 0xb2))
        hgt = SS(slider, 0xb2);
    SS(slider, 0x2c) = hgt;
}

/* span (start, end, length, pixels = (short)(length * value[which])) of the track of a dual slider
   knob `part` (3,5 left knobs, 4,6 right knobs, 2 the whole track) */
/* 0x4baaa0 */
void slider_get_part_span(void *slider, int which, int part, int *start, int *end, int *length, int *pixels)
{
    int saved = g_fe_alt_render_mode;
    int hw;

    if (which == 0 || which == 1) {
        switch (part) {
        case 3:
        case 5:
            hw = HALF(HI(slider + part * 8, 0x8e));
            if (g_fe_alt_render_mode == 0) {
                *start = HI(slider, 0x94) + hw;
                *end = HI(slider, 0x94) + (HALF(HI(slider, 0x96)) - HALF(HI(slider + part * 8, 0x8e)));
            } else {
                *start = HI(slider, 0x8c) + 0xc + hw;
                *end = HI(slider, 0x8c) + (HALF(HI(slider, 0x8e)) - HALF(HI(slider + part * 8, 0x8e)));
            }
            break;
        case 4:
        case 6:
            if (g_fe_alt_render_mode == 0) {
                *start = HI(slider, 0x94) + HALF(HI(slider, 0x96)) + HALF(HI(slider + part * 8, 0x8e));
                *end = HI(slider, 0x94) + (HI(slider, 0x96) - HALF(HI(slider + part * 8, 0x8e)));
            } else {
                *start = HI(slider, 0x8c) + HALF(HI(slider, 0x8e)) + HALF(HI(slider + part * 8, 0x8e));
                *end = HI(slider, 0x8c) + ((HI(slider, 0x8e) - 0xc) - HALF(HI(slider + part * 8, 0x8e)));
            }
            break;
        default:
            g_fe_alt_render_mode = saved;
            return;
        }
        *length = *end - *start;
        *pixels = (short)(int)(*length * SF(slider + which * 4, 0x70));
    } else if (part == 2) {
        if (g_fe_alt_render_mode == 0) {
            *start = HI(slider, 0x94) + HI(slider, 0xa6);
            *end = (HI(slider, 0x96) + HI(slider, 0x94)) - HI(slider, 0xae);
        } else {
            *start = HI(slider, 0x8c) + 0xc;
            *end = HI(slider, 0x8c) + HI(slider, 0x8e) - 0xc;
        }
        *length = *end - *start;
        *pixels = (short)(int)(*length * SF(slider + which * 4, 0x70));
    }
    g_fe_alt_render_mode = saved;
}

/* set value `index` (0, 1: the two ends, 2: the single track knob) of a dual slider and move the knobs */
/* 0x4bae50 */
void slider_set_dual_value(void *slider, float value, unsigned int index)
{
    int start, end, len, pix;

    if (*(int *)&value > 0x3f800000)
        value = 1.0f;
    if (value < 0.0f)
        value = 0.0f;
    value = slider_quantize_value(SF(slider, 0x60), value);
    SF(slider, 0x70 + index * 4) = value;
    if (index == 0) {
        slider_get_part_span(slider, index, 3, &start, &end, &len, &pix);
        SS(slider, 0xa6) = (short)(start + pix - HALF(HI(slider, 0xa6)));
        slider_get_part_span(slider, index, 4, &start, &end, &len, &pix);
        pix = len - pix;
        SS(slider, 0xae) = (short)(start + pix - HALF(HI(slider, 0xae)));
    } else if (index < 2) {
        slider_get_part_span(slider, index, 5, &start, &end, &len, &pix);
        pix = len - pix;
        SS(slider, 0xb6) = (short)(start + pix - HALF(HI(slider, 0xb6)));
        slider_get_part_span(slider, index, 6, &start, &end, &len, &pix);
        SS(slider, 0xbe) = (short)(start + pix - HALF(HI(slider, 0xbe)));
    } else if (index == 2) {
        slider_get_part_span(slider, 2, 2, &start, &end, &len, &pix);
        pix = len - pix;
        SS(slider, 0x9e) = (short)(start + pix - HALF(HI(slider, 0x9e)));
    }
    CALL_CB(slider);
}

/* clamp a pixel offset into 0..len */
#define CLAMP_PX(px, len)   ((px) < 0 ? 0 : ((px) > (len) ? (len) : (px)))

/* set value 0/1 of a dual slider from a pixel offset along the track and move both knobs of the pair */
/* 0x4bb080 */
void slider_set_dual_pixel(void *slider, int pixel, int index)
{
    int start, end, len, pix;
    short px = (short)pixel;
    CC_F32 float value = 0.0f;

    if ((unsigned int)index == 0) {
        slider_get_part_span(slider, index, 3, &start, &end, &len, &pix);
        pix = CLAMP_PX(px, len);
        value = (float)pix / (float)len;
        SF(slider, 0x70) = slider_quantize_value(SF(slider, 0x60), value);
        slider_get_part_span(slider, index, 3, &start, &end, &len, &pix);
        SS(slider, 0xa6) = (short)(start + pix - HALF(HI(slider, 0xa6)));
        slider_get_part_span(slider, index, 4, &start, &end, &len, &pix);
        pix = CLAMP_PX(px, len);
        value = (float)pix / (float)len;
        SF(slider, 0x70) = slider_quantize_value(SF(slider, 0x60), value);
        slider_get_part_span(slider, index, 4, &start, &end, &len, &pix);
        pix = len - pix;
        SS(slider, 0xae) = (short)(start + pix - HALF(HI(slider, 0xae)));
    } else if (index == 1) {
        slider_get_part_span(slider, index, 5, &start, &end, &len, &pix);
        pix = CLAMP_PX(px, len);
        value = (float)pix / (float)len;
        SF(slider, 0x74) = slider_quantize_value(SF(slider, 0x60), value);
        slider_get_part_span(slider, index, 5, &start, &end, &len, &pix);
        pix = len - pix;
        SS(slider, 0xb6) = (short)(start + pix - HALF(HI(slider, 0xb6)));
        slider_get_part_span(slider, index, 6, &start, &end, &len, &pix);
        pix = CLAMP_PX(px, len);
        value = (float)pix / (float)len;
        SF(slider, 0x74) = slider_quantize_value(SF(slider, 0x60), value);
        slider_get_part_span(slider, index, 6, &start, &end, &len, &pix);
        SS(slider, 0xbe) = (short)(start + pix - HALF(HI(slider, 0xbe)));
    }
    CALL_CB(slider);
}

/* alt-render draw of a two-value slider: quads for the parts and the "(%02d%c, %02d%c)" value text */
/* 0x4bb410 */
int slider_draw_dual_alt(void *slider, int active)
{
    char buf[64];
    unsigned int tcolor, *pt;
    int part, hit, x0, y0, w, h, x, y, x2, y2, xa, ya, xb, yb;
    CC_F32 float v1, v2, t1, t2;
    unsigned char *p;

    memcpy(buf, &DAT_00741c30, 64);
    if (g_quit_type != 0 && (SB(slider, 0x24) & 1) == 0)
        SB(slider, 8) |= 1;
    tcolor = active ? 0xffffffff : 0xff34f9d5;
    for (part = 0; part < (&g_part_count)[KIND(slider)]; part++) {
        p = (unsigned char *)PARTS_ALT(KIND(slider), part);
        hit = slider_hit_test_part(slider, part);
        x0 = SS(slider, 0xc);
        y0 = SS(slider, 0xe);
        w = HI(slider + part * 8, 0x8e);
        h = HI(slider + part * 8, 0x90);
        switch (part) {
        case 0:
            x = x0 + HALF(w);
            y2 = y0 + h;
            thrashed_draw_transformed_quad_tex(x0, y0, x, y0, x, y2, x0, y2,
                PD(p, 8), PD(p, 0xc), PD(p, 0x10), PD(p, 0x14), PD(p, 0x18), PD(p, 0x1c), PD(p, 0x20),
                PD(p, 0x24), g_tex_ui, 0xffffffff);
            x2 = x + HALF(w);
            thrashed_draw_transformed_quad_tex(x2, y0, x, y0, x, y2, x2, y2,
                PD(p, 8), PD(p, 0xc), PD(p, 0x10), PD(p, 0x14), PD(p, 0x18), PD(p, 0x1c), PD(p, 0x20),
                PD(p, 0x24), g_tex_ui, 0xffffffff);
            xa = HI(slider, 0x8c) + 0x10;
            ya = HI(slider, 0x8a) + 4;
            xb = HI(slider, 0xa6) + HI(slider, 0xa4) - 3;
            yb = HI(slider, 0x90) + HI(slider, 0x8a) - 4;
            thrashed_draw_transformed_quad_flat(xa, ya, xb, ya, xb, yb, xa, yb,
                0x98900010, 0x98900010, 0x98900010, 0x98900010);
            x2 = HI(slider, 0xb6) + HI(slider, 0xb4) - 3;
            thrashed_draw_transformed_quad_flat(xb, ya, x2, ya, x2, yb, xb, yb,
                0x98186a02, 0x98186a02, 0x98186a02, 0x98186a02);
            xb = HI(slider, 0xbc) + 3;
            thrashed_draw_transformed_quad_flat(x2, ya, xb, ya, xb, yb, x2, yb,
                0x98900010, 0x98900010, 0x98900010, 0x98900010);
            x2 = HI(slider, 0xac) + 3;
            thrashed_draw_transformed_quad_flat(xb, ya, x2, ya, x2, yb, xb, yb,
                0x98186a02, 0x98186a02, 0x98186a02, 0x98186a02);
            x2 = HI(slider, 0xac) + 3;
            xb = HI(slider, 0x8e) + HI(slider, 0x8c) - 0x10;
            thrashed_draw_transformed_quad_flat(x2, ya, xb, ya, xb, yb, x2, yb,
                0x98900010, 0x98900010, 0x98900010, 0x98900010);
            break;
        case 2:
            x0 = HI(slider + part * 8, 0x8c);
            x = x0 + PW(p, 4);
            y = y0 + PW(p, 6);
            thrashed_draw_transformed_quad_tex(x, y, x + w, y, x + w, y + h, x, y + h,
                PD(p, 8), PD(p, 0xc), PD(p, 0x10), PD(p, 0x14), PD(p, 0x18), PD(p, 0x1c), PD(p, 0x20),
                PD(p, 0x24), g_tex_ui, 0xffffffff);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            x0 = HI(slider + part * 8, 0x8c);
            if (hit == 0) {
                x = PW(p, 4);
                y = PW(p, 6);
                pt = (unsigned int *)((char *)p + 8);
            } else {
                x = PW(p, 0x28);
                y = PW(p, 0x2a);
                pt = (unsigned int *)((char *)p + 0x2c);
            }
            x = x0 + x;
            y = y0 + y;
            thrashed_draw_transformed_quad_tex(x, y, x + w, y, x + w, y + h, x, y + h,
                pt[0], pt[1], pt[2], pt[3], pt[4], pt[5], pt[6], pt[7], g_tex_ui, 0xffffffff);
            break;
        default:
            break;
        }
    }
    if (SLABEL(slider, 0x7c) != 0) {
        x0 = HI(slider, 0x26);
        y0 = HI(slider, 0x24);
        w = HI(slider, 0x28);
        h = HI(slider, 0x2a);
        fe_text_select_font(0);
        fe_draw_text_aligned(SLABEL(slider, 0x7c), x0 - 10, y0 + HALF(h) - 7, 0, 1, tcolor);
    }
    v1 = slider_quantize_value(0.01f, SF(slider, 0x70));
    t1 = v1 * DAT_00598aab;
    if (0.0f > t1)
        t1 = t1 + DAT_00598aaf;
    else
        t1 = t1 + DAT_00598ab3;
    v2 = slider_quantize_value(0.01f, SF(slider, 0x74));
    t2 = v2 * DAT_00598aab;
    if (0.0f > t2)
        t2 = t2 + DAT_00598aaf;
    else
        t2 = t2 + DAT_00598ab3;
    sprintf(buf, "(%02d%c, %02d%c)", (int)t2, 0x25, (int)t1, 0x25);
    fe_draw_text_aligned((unsigned char *)buf, x0 + w + 10, y0, 0, 0, tcolor);
    return 0;
}

/* normal draw of a two-value slider: part images, gradient bar between the knobs, "(%02d%c, %02d%c)" */
/* 0x4bbc50 */
int slider_draw_dual(void *slider, int active)
{
    char buf[64];
    unsigned int tcolor, pc, c1, c2;
    int part, i, x0, y0, xs, xe, x;
    CC_F32 float v1, v2, t1, t2;
    unsigned char *p;

    memcpy(buf, &DAT_00741c70, 64);
    if (g_quit_type != 0 && (SB(slider, 0x24) & 1) == 0)
        SB(slider, 8) |= 1;
    tcolor = active ? 0xffffffff : 0xff34f9d5;
    for (part = 0; part < (&g_part_count)[KIND(slider)]; part++) {
        p = (unsigned char *)PARTS(KIND(slider), part);
        x0 = SS(slider, 0xc);
        y0 = SS(slider, 0xe);
        switch (part) {
        case 0:
            if (slider_hit_test_part(slider, part) == 0) {
                thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x0, y0 + PW(p, 8), 0xffffffff);
            } else {
                pc = fewid_pulse_color(0xff);
                thrashed_draw_image(PW(p, 0x10), PW(p, 0x12) + x0, y0 + PW(p, 0x14));
                fewid_pulse_tick();
                if ((g_render_flags & 1) == 0)
                    thrashed_draw_image_tinted(PW(p, 0x1c), PW(p, 0x1e) + x0, y0 + PW(p, 0x20), pc);
            }
            break;
        case 1:
            thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x0, y0 + PW(p, 8), 0xffffffff);
            xs = HI(slider, 0xa4) + HALF(HI(slider, 0xa6));
            xe = HI(slider, 0xb4) + HALF(HI(slider, 0xb6));
            for (i = 0; i < 14; i++) {
                c1 = (&DAT_005b99c8)[i];
                c2 = (&DAT_005b9a00)[i];
                thrashed_fill_rect_gradient_xy(xs, y0 + i + 1, xe, y0 + i + 2, c1, c2, c2, c1);
            }
            xe = HI(slider, 0xac) + HALF(HI(slider, 0xae));
            xs = HI(slider, 0xbc) + HALF(HI(slider, 0xbe));
            for (i = 0; i < 14; i++) {
                c1 = (&DAT_005b99c8)[i];
                c2 = (&DAT_005b9a00)[i];
                thrashed_fill_rect_gradient_xy(xs, y0 + i + 1, xe, y0 + i + 2, c1, c2, c2, c1);
            }
            break;
        case 2:
            thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + HI(slider + part * 8, 0x8c), y0 + PW(p, 8),
                                       0xffffffff);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            x = HI(slider + part * 8, 0x8c);
            if (slider_hit_test_part(slider, part) == 0) {
                thrashed_draw_image_tinted(PW(p, 4), PW(p, 6) + x, y0 + PW(p, 8), 0xffffffff);
            } else {
                thrashed_draw_image_tinted(PW(p, 0x10), PW(p, 0x12) + x, y0 + PW(p, 0x14), 0xffffffff);
                if (mouse_poll_click_key() != 0)
                    thrashed_draw_image_tinted(PW(p, 0x1c), PW(p, 0x1e) + x, y0 + PW(p, 0x20), 0xffffffff);
            }
            break;
        default:
            break;
        }
    }
    if (SLABEL(slider, 0x7c) != 0) {
        fe_text_select_font(0);
        fe_draw_text_aligned(SLABEL(slider, 0x7c), SS(slider, 0xc) + 0x12, SS(slider, 0xe), 0, 0,
                             tcolor);
    }
    v1 = slider_quantize_value(0.01f, SF(slider, 0x70));
    t1 = v1 * DAT_00598acb;
    if (0.0f > t1)
        t1 = t1 + DAT_00598acf;
    else
        t1 = t1 + DAT_00598ad3;
    v2 = slider_quantize_value(0.01f, SF(slider, 0x74));
    t2 = v2 * DAT_00598acb;
    if (0.0f > t2)
        t2 = t2 + DAT_00598acf;
    else
        t2 = t2 + DAT_00598ad3;
    sprintf(buf, "(%02d%c, %02d%c)", (int)t2, 0x25, (int)t1, 0x25);
    fe_draw_text_aligned((unsigned char *)buf, HI(slider, 0x26) + HI(slider, 0x28) + 10, y0, 0, 0, tcolor);
    return 0;
}

/* mouse handling of a dual slider: pick one of the knobs 3..6 and drag it */
/* 0x4bc240 */
void slider_update_mouse_dual(void *slider)
{
    int which = -1, part, start, end, len, pix, px;

    if (mouse_poll_click_key() == 0) {
        if (SS(slider, 0xc8) != -1) {
            SB(slider, 8) &= 0xdf;
            SS(slider, 0xc8) = -1;
        }
        return;
    }
    if (SS(slider, 0xc8) == -1) {
        part = slider_find_part_under_mouse(slider);
        switch (part) {
        case 3:
        case 4:
        case 5:
        case 6:
            SB(slider, 8) |= 0x20;
            SS(slider, 0xc8) = (short)part;
            break;
        default:
            break;
        }
    }
    if (SS(slider, 0xc8) == -1)
        return;
    if (HI(slider, 0xc6) < 3)
        return;
    if (SS(slider, 0xc8) >= (&g_part_count)[SS(slider, 0x5e)])
        return;
    switch (SS(slider, 0xc8)) {
    case 3:
    case 4:
        which = 0;
        break;
    case 5:
    case 6:
        which = 1;
        break;
    default:
        break;
    }
    switch (SS(slider, 0xc8)) {
    case 3:
    case 4:
    case 5:
    case 6:
        slider_get_part_span(slider, which, HI(slider, 0xc6), &start, &end, &len, &pix);
        if (cl_mouse_x > end) {
            px = len;
        } else if (cl_mouse_x < start) {
            px = 0;
        } else {
            px = cl_mouse_x - start;
        }
        if (px == pix)
            return;
        if (SS(slider, 0xc8) == 4 || SS(slider, 0xc8) == 5)
            px = len - px;
        slider_set_dual_pixel(slider, px, which);
        break;
    default:
        break;
    }
}

/* keys of a dual slider: left/right move value 0 (with Shift) or value 1 by a step */
/* 0x4bc400 */
int slider_handle_key_dual(void *slider, int unused, unsigned short key)
{
    int ret = 0;
    CC_F32 float step;

    (void)unused;
    if (SS(slider, 0xc8) == -1 && (SB(slider, 8) & 1) == 0) {
        if (key == 0x4b00) {
            if (ASYNC_KEY(0x10) < 0) {
                STEP_OF(slider, 0x64, step);
                SF(slider, 0x70) = SF(slider, 0x70) - step;
                if (SF(slider, 0x70) < 0.0f)
                    SD(slider, 0x70) = 0;
                slider_set_dual_value(slider, SF(slider, 0x70), 0);
            } else {
                STEP_OF(slider, 0x68, step);
                SF(slider, 0x74) = SF(slider, 0x74) - step;
                if (SF(slider, 0x74) < 0.0f)
                    SD(slider, 0x74) = 0;
                slider_set_dual_value(slider, SF(slider, 0x74), 1);
            }
            ret = 2;
        } else if (key == 0x4d00) {
            if (ASYNC_KEY(0x10) < 0) {
                STEP_OF(slider, 0x64, step);
                SF(slider, 0x70) = SF(slider, 0x70) + step;
                if (!(1.0f >= SF(slider, 0x70)))
                    SD(slider, 0x70) = 0x3f800000;
                slider_set_dual_value(slider, SF(slider, 0x70), 0);
            } else {
                STEP_OF(slider, 0x68, step);
                SF(slider, 0x74) = SF(slider, 0x74) + step;
                if (!(1.0f >= SF(slider, 0x74)))
                    SD(slider, 0x74) = 0x3f800000;
                slider_set_dual_value(slider, SF(slider, 0x74), 1);
            }
            ret = 2;
        }
    }
    return ret;
}

/* 0x4bc640 */
void slider_nop(void)
{
}

/* hit rect of a dual slider: position, track width, tallest of six part heights */
/* 0x4bc660 */
void slider_update_bounds_dual(void *slider)
{
    short hgt;

    SS(slider, 0x28) = SS(slider, 0xc);
    SS(slider, 0x26) = SS(slider, 0xe);
    SS(slider, 0x2a) = SS(slider, 0x90);
    hgt = SS(slider, 0xaa);
    if (hgt < SS(slider, 0xba))
        hgt = SS(slider, 0xba);
    if (hgt < SS(slider, 0xb2))
        hgt = SS(slider, 0xb2);
    if (hgt < SS(slider, 0xc2))
        hgt = SS(slider, 0xc2);
    if (hgt < SS(slider, 0xa2))
        hgt = SS(slider, 0xa2);
    if (hgt < SS(slider, 0x92))
        hgt = SS(slider, 0x92);
    SS(slider, 0x2c) = hgt;
}

/* set a value: kind 2 = dual (index selects which), else single */
/* 0x4bc770 */
void slider_set_value(void *slider, float value, int index)
{
    if (KIND(slider) == 2)
        slider_set_dual_value(slider, value, index);
    else
        slider_set_single_value(slider, value, 0);
}

/* current value (dual: value `index`) */
/* 0x4bc7e0 */
float slider_get_value(void *slider, int index)
{
    CC_F32 float v = 0.0f;

    if (KIND(slider) == 2)
        v = SF(slider + index * 4, 0x70);
    else
        v = SF(slider, 0x70);
    return v;
}

/* 0x4bc840 */
void slider_set_callback(void *slider, void *callback)
{
    SCB(slider) = (slider_cb_t)callback;
}

/* draw callback: update the mouse (active only), then draw by kind and render mode */
/* 0x4bc880 */
int slider_draw(void *slider, int active)
{
    int ret = 0;

    if (g_quit_type != 0 && (SB(slider, 0x24) & 1) == 0)
        SB(slider, 8) |= 1;
    if (KIND(slider) == 2) {
        if (active != 0)
            slider_update_mouse_dual(slider);
        if (g_fe_alt_render_mode == 0)
            ret = slider_draw_dual(slider, active);
        else
            ret = slider_draw_dual_alt(slider, active);
    } else {
        if (active != 0)
            slider_update_mouse_single(slider);
        if (g_fe_alt_render_mode == 0)
            ret = slider_draw_single(slider, active);
        else
            ret = slider_draw_single_alt(slider, active);
    }
    return ret;
}

/* anchored sliders: when the anchor position changed, move and re-layout */
/* 0x4bc940 */
int slider_update_layout(void *slider)
{
    if (g_fe_alt_render_mode == 0 && SB(slider, 0x59) != 0 && KIND(slider) != 2
        && (SS(slider, 0xe) != (&g_anchor_y)[SS(slider, 0x5c)] || (&g_anchor_x)[SS(slider, 0x5c)] != SS(slider, 0xc))) {
        SS(slider, 0xc) = (&g_anchor_x)[SS(slider, 0x5c)];
        SS(slider, 0xe) = (&g_anchor_y)[SS(slider, 0x5c)];
        if (KIND(slider) == 2) {
            slider_update_bounds_dual(slider);
            slider_layout_parts(slider);
            slider_set_dual_pixel(slider, slider_get_track_pixels(slider), 0);
            slider_set_dual_pixel(slider, slider_get_track_pixels(slider), 1);
        } else {
            slider_update_bounds_single(slider);
            slider_layout_parts(slider);
            slider_set_single_pixel(slider, slider_get_track_pixels(slider), 0);
        }
    }
    return 0;
}

/* 0x4bca90 */
int slider_handle_key(void *slider, int unused, unsigned short key)
{
    int ret;

    if (KIND(slider) == 2)
        ret = slider_handle_key_dual(slider, unused, key);
    else
        ret = slider_handle_key_single(slider, unused, key);
    return ret;
}

/* 0x4bcaf0 */
int slider_update_bounds(void *slider)
{
    if (KIND(slider) == 2)
        slider_update_bounds_dual(slider);
    else
        slider_update_bounds_single(slider);
    return 0;
}

/* 0x4bcb30 */
unsigned int slider_return_arg(unsigned int v)
{
    return v;
}

/* 0x4bcb50 */
void slider_stub_nop(void)
{
}

/* kind 2: nothing, else apply the anchor position */
/* 0x4bcb70 */
void slider_snap_position(void *slider)
{
    if (KIND(slider) == 2)
        slider_nop();
    else
        slider_apply_anchor_pos(slider);
}

/* 0x4bcbb0 */
void slider_init(void *slider)
{
    slider_load_images(slider);
    slider_layout_parts(slider);
}

/* anchor alpha (+0x5b) and anchor enable (+0x5a) */
/* 0x4bcbe0 */
void slider_set_anchor(void *slider, unsigned char a, unsigned char b)
{
    SB(slider, 0x5b) = a;
    SB(slider, 0x5a) = b;
}
