/* seg091: event description screen (evdesc_*) and the car color selector widget (colorsel_*). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* ---- evdesc state (all dwords/shorts in .bss at 0x741428..0x74147c) ---- */
#define TBL_PAGE_NAME(ev, i)  ((*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b8a68) + (ev) * 16 + (i) * 4)))   /* page image tag per event */
#define TBL_PAGE_COUNT(ev)    ((*(int *)((char *)&DAT_005b8b88 + (ev) * 4)))
#define TBL_PAGE_TAG(ev, i)   ((*(int * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b8af8) + (ev) * 16 + (i) * 4)))
#define TBL_TITLE_A(ev)       ((*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b89d8) + (ev) * 4)))
#define TBL_TITLE_B(ev)       ((*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b89fc) + (ev) * 4)))
#define TBL_TITLE_C(ev)       ((*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b8a20) + (ev) * 4)))
#define TBL_QFS_NAME(ev)      ((*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b89b4) + (ev) * 4)))
#define TBL_ROT_X(ev)         ((*(short *)((char *)&DAT_005b8a44 + (ev) * 2)))
#define TBL_ROT_Y(ev)         ((*(short *)((char *)&DAT_005b8a56 + (ev) * 2)))
/* DAT_0074146c: the cached QFS (fsh) of the event (pointer slot; int in datasyms.tsv) */
#define G_QFS                 (*(char **)&DAT_0074146c)


/* the game's FUN_00551990(value): sets the fill color of the current surface (no name in the headers) */
typedef void (*surf_fill_fn)(unsigned int);
void gfx_fill_clip_rect(int);
#define surf_set_fill  ((surf_fill_fn)(uintptr_t)gfx_fill_clip_rect)

/* load the page images of the current event into the atlas and cache their rectangles */
/* 0x4a62c0 */
void evdesc_load_page_images(void)
{
    int i;
    unsigned int *img;
    char name[80];

    if (g_track >= 9 || (g_d6518 != 0 && g_track == 0)) {
        (&g_pg_id)[0] = 0;
        (&g_pg_id)[1] = 0;
        (&g_pg_id)[2] = 0;
        (&g_pg_id)[3] = 0;
        return;
    }
    for (i = 0; i < TBL_PAGE_COUNT(g_track); i++) {
        sprintf(name, TBL_PAGE_NAME(g_track, i));
        img = (unsigned int *)(fsh_find_entry_by_tag_b(G_QFS, (int *)name));
        (&g_pg_id)[i] = (short)thrashed_load_image_into_atlas(img, (g_render_flags & 1) ? -1 : 0);
        (&g_pg_u)[i] = (short)(img[3] & 0xfff);
        (&g_pg_v)[i] = (short)((img[3] << 4) >> 20);
        (&g_pg_x1)[i] = (short)((*(short *)((char *)img + 4)) / 2 + (img[3] & 0xfff));
        (&g_pg_y1)[i] = (short)((*(short *)((char *)img + 6)) / 2 + ((img[3] << 4) >> 20));
    }
}

/* ramps the fade value (+12 per call in, -20 out) and draws up to 15 stretched gradient images; returns 1 when idle */
/* 0x4a6410 */
int evdesc_update_fade(int obj)
{
    int ret = 1, i, size, cx, cy, xs, ys;
    float f = 0.0f;
    CC_F32 float g;
    unsigned int color;

    if (g_fade_state == 0) {
        g_fade_val += 1;
        f = 0.0f;
    } else if (g_fade_state == 1) {
        if (g_fade_val < 0x100) {
            g_fade_val += 12;
            if (g_fade_val > 0x100)
                g_fade_val = 0x100;
        }
        ret = 0;
        f = (float)g_fade_val * g_fade_k0;
        f = f + g_fade_k1;
    } else if (g_fade_state == 2) {
        if (g_fade_val != 0) {
            g_fade_val -= 0x14;
            if (g_fade_val > 0)
                ret = 0;
            else
                g_fade_val = 0;
        }
        f = (float)g_fade_val * g_fade_k0;
        f = f + g_fade_k2;
    }
    xs = (&g_pg_x1)[DAT_00741470 - 1] > 0x140 ? 0x80 : 0x200;
    ys = 0xfa;
    for (i = 0; i < 15; i++) {
        if (g_fade_state == 0) {
            if (g_fade_val == 0x3c) {
                g_fade_val = 0;
                g_fade_state = 1;
            }
            f = 0.0f;
            i = 14;
        } else if (g_fade_state == 1) {
            if (g_fade_val == 0x100) {
                f = 1.0f;
                i = 14;
            } else {
                f = f + g_fade_k3;
            }
            if (obj != 0)
                g_fade_state += 1;
        } else if (g_fade_state == 2) {
            f = f + g_fade_k4;
        }
        if (0.0f <= f && f <= 1.0f) {
            g = 1.0f - f;
            cx = (int)((&g_pg_x1)[DAT_00741470 - 1] * g + xs * f);
            cy = (int)((&g_pg_y1)[DAT_00741470 - 1] * g + ys * f);
            size = (int)(f * g_fade_k5 + g_fade_k6);
            color = (i == 14) ? 0xffffffff : 0x40ffffff;
            thrashed_draw_image_stretched_gradient(g_img_slot, cx - size / 2, cy - size / 2,
                                                   cx + size / 2, cy + size / 2, color, color);
        }
    }
    return ret;
}

/* title line "<name> <text 0x20f>" or "<name> km" at a position that depends on the event */
/* 0x4a66c0 */
void evdesc_draw_title(void)
{
    int x, y;
    char buf[80];

    if (g_track == 4) {
        x = 200;
        y = 0x1ae;
    } else if (g_track == 0 || g_track == 7 || g_track == 8) {
        x = 0xfa;
        y = 0x19a;
    } else {
        x = 0x1d1;
        y = 0x186;
    }
    if (g_lang == 0) {
        char *t = text_get(0x20f);
        sprintf(buf, "%s %s", TBL_TITLE_A(g_track), t);
    } else if (g_lang == 1 || g_lang == 2 || g_lang == 5) {
        sprintf(buf, "%s km", TBL_TITLE_B(g_track));
    } else {
        sprintf(buf, "%s km", TBL_TITLE_C(g_track));
    }
    fe_draw_text_aligned((unsigned char *)buf, x, y, 0, 0, 0x488cfd);
}

/* per-frame draw: title, rotating flag, page image with fade; advances to the next page when speech ends */
/* 0x4a67b0 */
int evdesc_draw(void)
{
    int ret = 0, pulse, alpha, n;

    if (fewid_trans_is_idle() == 0)
        return 0;
    if (g_track != g_event_shown)
        return 9;
    evdesc_draw_title();
    g_angle += 4;
    thrashed_draw_image_rotated(g_flag_slot, TBL_ROT_X(g_track), TBL_ROT_Y(g_track), 0, g_angle, 1.0f);
    DAT_00741478 = (DAT_00741478 + 0x10) % 0x200;
    pulse = DAT_00741478;
    if (pulse >= 0x100)
        pulse = 0x1ff - pulse;
    if (sound_speech_is_playing() != 0 && DAT_00741428 != 0) {
        DAT_00741470 += 1;
        n = DAT_00741470;
        if (n < 5)
            g_img_slot = (short)evdesc_render_page_image(g_img_slot, n - 1);
        g_fade_state = 0;
        g_fade_val = 0;
        if (DAT_00741470 <= TBL_PAGE_COUNT(g_track))
            sound_start_description_speech(DAT_00741470, 0x33, g_lang);
    }
    alpha = (int)((unsigned int)pulse << 24) + 0xffffff;
    DAT_00741428 = 1;
    if (DAT_00741470 <= TBL_PAGE_COUNT(g_track) && DAT_00741470 > 0) {
        if ((&g_pg_id)[DAT_00741470 - 1] != 0)
            thrashed_draw_image_tinted((&g_pg_id)[DAT_00741470 - 1], (&g_pg_u)[DAT_00741470 - 1], (&g_pg_v)[DAT_00741470 - 1], (unsigned int)alpha);
        DAT_00741428 = evdesc_update_fade(sound_speech_is_playing());
    }
    return ret;
}

/* render the 256x256 image of one page (QFS entry tag) into a surface and load it into the atlas slot */
/* 0x4a6950 */
int evdesc_render_page_image(int slot, int page)
{
    unsigned int *desc;
    int result;

    desc = surf_alloc(0x100, 0x100, 0x10, 0x10);
    gfx_set_surface(desc);
    surf_set_fill((*(char *)&g_surface_bpp) == 8 ? 0xff : 0);
    if (G_QFS != NULL)
        gfx_draw_sprite_at_origin((unsigned int *)(fsh_find_entry_by_tag(G_QFS, TBL_PAGE_TAG(g_track, page))));
    gfx_reset_surface();
    result = thrashed_load_image_into_atlas(*(unsigned int **)PSLOT(SoftSurf, desc, 0x20), slot);   /* pointer slot: the pixels (+0x20) */
    surf_free(desc);
    return result;
}

/* once per screen: open the track speech file and start the intro description */
/* 0x4a69f0 */
int evdesc_start_intro_speech(void)
{
    if (DAT_0074147c != 0) {
        DAT_0074147c = 0;
        sound_open_track_speech(g_lang, g_track);
        sound_start_description_speech(0, 0x33, g_lang);
    }
    return 0;
}

/* 0x4a6a50 */
int evdesc_screen_init(MenuScreen *screen)
{
    char path[260];

    (void)screen;
    DAT_00741470 = 0;
    DAT_00741478 = 0;
    g_fade_val = 0;
    g_event_shown = g_track;
    DAT_0074147c = 1;
    g_flag_slot = (short)thrashed_find_or_load_image("flag");
    sprintf(path, "%s%s.qfs", main_get_dir_string(0xd), TBL_QFS_NAME(g_track));
    G_QFS = (char *)(menu_load_cached_file(path));
    g_img_slot = (short)evdesc_render_page_image(0, 0);
    evdesc_load_page_images();
    return 0;
}

/* 0x4a6b00 */
int evdesc_screen_exit(void)
{
    sound_close_speech();
    return 0;
}

/* ---- colorsel: car color selector widget (a menu entry); raw field access ----
   +0x08 flags (0x20 = list open)   +0x0c x, +0x0e y (shorts)   +0x18 codelink   +0x26..+0x2c hit rect (y, x, w, h)
   +0x5c slot (0 = player 1, 1 = player 2)   +0x5e table index   +0x60 last y   +0x64 current color index
   +0x68 hover index   +0x6c color count   +0x70 color rgba   +0x74 pointer to the car id variable   +0x78..+0x80 images
   +0x7a list open flag (short)   +0x84 car id the state was loaded for */
#define WS(w, off)   (*(short *)((unsigned char *)(w) + (off)))
#define WI(w, off)   (*(int *)((unsigned char *)(w) + (off)))
#define WF(w)        (*((unsigned char *)(w) + 8))
#define WCARP(w)     (*(int **)PSLOT(MenuEntry, w, 0x74))   /* pointer slot: the car id variable */
#define WCAR(w)      (*WCARP(w))
#define TBL_X(idx)   ((*(short *)((char *)&g_anchor_x + (idx) * 2)))     /* x per table index */
#define TBL_Y(idx)   ((*(short *)((char *)&g_anchor_y + (idx) * 2)))     /* y per table index */

/* width of the list = widest of "<text 0x235>..." and the color names, + 0x2d */
/* 0x4a6b20 */
void colorsel_calc_width(void *w)
{
    char buf[256];
    int i, tw;
    char *s;

    sprintf(buf, "%s...", text_get(0x235));
    WS(w, 0x2a) = (short)fe_text_width(buf, 0);
    for (i = 0; i < WI(w, 0x6c); i++) {
        s = cardb_get_string_off31(WCAR(w), i);
        tw = (short)fe_text_width(s, 0);
        if (WS(w, 0x2a) < tw)
            WS(w, 0x2a) = (short)tw;
    }
    WS(w, 0x2a) += 0x2d;
}

/* pick the car variable (player 1/2 or the showroom one) and reload color index / count / rgba from the car DB */
/* 0x4a6bc0 */
void colorsel_reload_from_car(void *w)
{
    unsigned char r, g, b, a2;
    unsigned char alpha = 0xff;
    CarRecord *rec = NULL;
    int *var;
    int slot;

    if (w == NULL)
        return;
    if (WS(w, 0x5c) != 0) {
        var = &g_s_carsel2;
        slot = 1;
    } else if (strcmp(menu_get_current_screen_name(), "Cr_show") == 0) {
        var = &g_car_mode12;
        slot = 0;
    } else {
        var = &g_cur_caridx;
        slot = 0;
    }
    rec = cardb_get_by_index(*var);
    if (rec != NULL) {
        WCARP(w) = var;
        WI(w, 0x84) = WCAR(w);
        WI(w, 0x64) = cardb_get_user_value_b(WCAR(w), slot);
        WI(w, 0x68) = WI(w, 0x64);
        cardb_get_color_rgba(WCAR(w), WI(w, 0x64), slot, &r, &g, &b, &a2);
        WI(w, 0x6c) = cardb_get_color_count(WCAR(w));
        WI(w, 0x70) = ((unsigned int)alpha << 24) | ((unsigned int)r << 16) | ((unsigned int)g << 8) | b;
    }
}

/* one row: optional color swatch + name ("<text 0x235>..." for the last, custom entry) */
/* 0x4a6de0 */
void colorsel_draw_row(void *w, int color, int x, int y, int selected, int swatch)
{
    unsigned char r, g, b, a;
    unsigned int c, tc;
    int align;
    char buf[256];
    unsigned char *s;

    if (swatch != 0) {
        cardb_get_color_rgba(WCAR(w), color, WS(w, 0x5c), &r, &g, &b, &a);
        c = ((unsigned int)r << 16) | 0xff000000 | ((unsigned int)g << 8) | b;
        thrashed_fill_rect_hgradient_wh(x, y + 1, 0x10, 0xd, c);
        thrashed_draw_rect_outline_wrap(x, y + 1, 0x10, 0xc, selected != 0 ? 0xffffffff : 0xff7b8ab5);
        x += 0x13;
    }
    if (swatch == 0) {
        tc = 0xff0b5bc8;
        if (menu_is_editing_text() != 0)
            tc = (tc & 0x00ffffff) | 0x66000000;
        else
            tc |= 0xff000000;
    } else {
        tc = selected != 0 ? 0xffffffff : 0xff1a7c6b;
        tc |= 0xff000000;
    }
    align = g_edit_align;
    if (align == 0) {
        if (cardb_get_color_count_minus1(WCAR(w)) == color) {
            if (swatch != 0) {
                sprintf(buf, "%s...", text_get(0x235));
                s = (unsigned char *)buf;
            } else {
                s = (unsigned char *)text_get(0x235);
            }
        } else {
            s = (unsigned char *)cardb_get_string_off31(WCAR(w), color);
        }
        fe_draw_text_aligned(s, x, y, 0, align, tc);
    }
}

/* draws the closed widget (button + current color) or the open drop-down list; highlight = focused */
/* 0x4a6f90 */
int colorsel_draw(void *w, int highlight)
{
    int alpha, t, y, i, half, row, x0, y0;
    unsigned int c;

    if (WCARP(w) == NULL)
        return 0;
    if (WS(w, 0x7a) != 0)
        WF(w) |= 0x20;
    else
        WF(w) &= 0xdf;
    if (WI(w, 0x84) != WCAR(w))
        colorsel_reload_from_car(w);
    alpha = fewid_calc_slot_alpha(WS(w, 0xe));
    t = TBL_X(WS(w, 0x5e)) + 0x8c;
    c = (unsigned int)alpha * 0x1000000 + 0x851c5;
    thrashed_fill_rect_gradient_wh(t, WS(w, 0xe), WS(w, 0xc) - t, 0x10, c, c, c, c);
    c = (unsigned int)alpha * 0x1000000 + 0x43b97;
    thrashed_fill_rect_gradient_wh(t, WS(w, 0xe) + 0xf, WS(w, 0xc) - t, 1, c, c, c, c);
    if (fewid_trans_is_idle() != 0)
        colorsel_draw_row(w, WI(w, 0x64), TBL_X(WS(w, 0x5e)) + 0x48, WS(w, 0xe) + 0xd, 0, 0);
    if (highlight != 0) {
        if (WS(w, 0x7a) != 0) {
            if (mouse_point_in_packed_rect((short *)((unsigned char *)w + 0x26)) != 0) {
                row = mouse_get_row_at_y(WS(w, 0x26), 0x10);
                if (row >= 0 && row < WI(w, 0x6c) && row != WI(w, 0x68))
                    WI(w, 0x68) = row;
            }
            thrashed_fill_rect_gradient_wh(WS(w, 0x28), WS(w, 0x26) - 1, WS(w, 0x2a), WS(w, 0x2c),
                                           0xc0120b37, 0xc015113c, 0xc00f0532, 0xc0120b37);
            half = (WS(w, 0x2c) - 0xf) / 2;
            thrashed_fill_rect_gradient_wh(WS(w, 0xc), WS(w, 0x26) - 1, 0x10, half,
                                           0xff0851c5, 0xff0851c5, 0xff0a1a5a, 0xff0a1a5a);
            thrashed_fill_rect_gradient_wh(WS(w, 0xc), WS(w, 0x26) - 1 + half, 0x10, half,
                                           0xff0a1a5a, 0xff0a1a5a, 0xff0851c5, 0xff0851c5);
            thrashed_draw_image(WS(w, 0x80), WS(w, 0xc), WS(w, 0x26) - 1 + WS(w, 0x2c) - 0x10);
            y = WS(w, 0x26) + 5;
            x0 = WS(w, 0x28) + 0xf;
            for (i = 0; i < WI(w, 0x6c); i++) {
                if (i == WI(w, 0x68))
                    thrashed_fill_rect_gradient_wh(WS(w, 0x28), y, WS(w, 0x2a), 0x10,
                                                   0x800851c5, 0x800851c5, 0x800851c5, 0x800851c5);
                colorsel_draw_row(w, i, x0, y, i == WI(w, 0x68), 1);
                y = (short)(y + 0x10);
            }
            x0 = WS(w, 0xc);
            y0 = WS(w, 0xe);
            thrashed_draw_image(WS(w, 0x7e), x0, y0);
            thrashed_draw_image(WS(w, 0x78), x0 - 6, y0 - 6);
            return 0;
        }
        x0 = WS(w, 0xc);
        y0 = WS(w, 0xe);
        if (menu_is_editing_text() != 0) {
            thrashed_draw_image_tinted(WS(w, 0x7e), WS(w, 0xc), WS(w, 0xe), 0xff303030);
            return 0;
        }
        if (alpha < 0xff) {
            thrashed_draw_image_tinted(WS(w, 0x7e), x0, y0, (unsigned int)alpha * 0x1000000 + 0xffffff);
            return 0;
        }
        thrashed_draw_image(WS(w, 0x7e), x0, y0);
        return 0;
    }
    x0 = WS(w, 0xc);
    y0 = WS(w, 0xe);
    if (menu_is_editing_text() != 0) {
        thrashed_draw_image_tinted(WS(w, 0x7c), WS(w, 0xc), WS(w, 0xe), 0);
        return 0;
    }
    if (alpha < 0xff) {
        thrashed_draw_image_tinted(WS(w, 0x7c), x0, y0, (unsigned int)alpha * 0x1000000 + 0xffffff);
        return 0;
    }
    thrashed_draw_image(WS(w, 0x7c), x0, y0);
    return 0;
}

/* slide the widget toward its target (+-12 per call), then recompute the hit rect */
/* 0x4a7470 */
int colorsel_update(void *w)
{
    short t;
    int idx = WS(w, 0x5e);

    WS(w, 0xe) = TBL_Y(idx);
    if (WS(w, 0x60) != WS(w, 0xe)) {
        WS(w, 0x60) = WS(w, 0xe);
        WS(w, 0xc) = (short)(TBL_X(idx) + 0x8c);
    }
    if (WS(w, 0x7a) != 0) {
        t = (short)(0xd6 - WS(w, 0x2a));
        if (t < TBL_X(WS(w, 0x5e)))
            t = TBL_X(WS(w, 0x5e));
        if (WS(w, 0x28) < t) {
            WS(w, 0x28) = (short)(WS(w, 0x28) + 0xc);
            if (WS(w, 0x28) > t)
                WS(w, 0x28) = t;
            WS(w, 0xc) = (short)(WS(w, 0x28) + WS(w, 0x2a));
        }
    } else {
        t = (short)(TBL_X(WS(w, 0x5e)) + 0x8c);
        if (WS(w, 0xc) > t) {
            WS(w, 0xc) = (short)(WS(w, 0xc) - 0xc);
            if (WS(w, 0xc) < t)
                WS(w, 0xc) = t;
        }
    }
    colorsel_layout(w);
    return 0;
}

/* 0x4a75d0 */
int colorsel_return_arg_a(int v)
{
    return v;
}

/* load the four images, clear the list state, load colors from the car and measure the list */
/* 0x4a75f0 */
void colorsel_init(void *w)
{
    WS(w, 0x7c) = (short)thrashed_find_or_load_image("but4");
    WS(w, 0x7e) = (short)thrashed_find_or_load_image("but5");
    WS(w, 0x7a) = 0;
    WS(w, 0x78) = (short)thrashed_find_or_load_image("32bi");
    WS(w, 0x80) = (short)thrashed_find_or_load_image("dda3");
    WI(w, 0x64) = 0;
    WI(w, 0x6c) = 0;
    WCARP(w) = NULL;
    WI(w, 0x70) = 0;
    WI(w, 0x68) = 0;
    colorsel_reload_from_car(w);
    colorsel_calc_width(w);
}

/* put the mouse on the hovered row of the open list */
/* 0x4a76a0 */
void colorsel_warp_mouse_to_item(void *w)
{
    int y = WS(w, 0x26) + WI(w, 0x68) * 0x10 + 0x10;
    int x = WS(w, 0x28) + WS(w, 0x2a) / 2;

    mouse_set_position(0, x, y);
}

/* 0x4a7700 */
void colorsel_open(void *w)
{
    WI(w, 0x68) = WI(w, 0x64);
    WS(w, 0x7a) = 1;
    colorsel_layout(w);
}

/* 0x4a7740 */
void colorsel_close(void *w)
{
    WI(w, 0x68) = WI(w, 0x64);
    WS(w, 0x7a) = 0;
    colorsel_layout(w);
}

/* accept the hovered color; flag the car preview objects dirty when it changed (not on the "rnet" screens) */
/* 0x4a7780 */
void colorsel_commit(void *w)
{
    int changed = 0;
    unsigned char *e;

    if (WI(w, 0x64) != WI(w, 0x68))
        changed = 1;
    if (ui_str_list_contains(*(char **)PSLOT(MenuEntry, w, 0x18), "rnet") != 0)
        changed = 0;
    WI(w, 0x64) = WI(w, 0x68);
    WS(w, 0x7a) = 0;
    cardb_set_user_value_b(WCAR(w), WS(w, 0x5c), (short)WI(w, 0x68));
    colorsel_layout(w);
    if (changed != 0) {
        if (WS(w, 0x5c) == 0) {
            e = (unsigned char *)ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP1");
            e[0x106] = 1;
        }
        if (WS(w, 0x5c) == 1) {
            e = (unsigned char *)ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP2");
            e[0x106] = 1;
        }
    }
}

/* keys: Enter/Right open; Up/Down move the hover; Enter/Left click commits (or closes outside); Esc closes.
   Returns 2 when handled. */
/* 0x4a7860 */
int colorsel_input(void *w, int unused, unsigned short key)
{
    int ret = 0, v;
    unsigned char *e;

    (void)unused;
    if (WCARP(w) == NULL)
        return 0;
    if (WS(w, 0x7a) == 0) {
        if (key == 0xd || key == 0x4d00) {
            ret = 2;
            colorsel_open(w);
            racesnd_play_frontend_sfx(0x25, 0x7f);
        }
        return ret;
    }
    if (key == 0x4800 || key == 0x5000) {
        v = WI(w, 0x68) + (key == 0x4800 ? -1 : 1);
        if (v < 0)
            v = 0;
        else if (v > WI(w, 0x6c) - 1)
            v = WI(w, 0x6c) - 1;
        WI(w, 0x68) = v;
        colorsel_warp_mouse_to_item(w);
        racesnd_play_frontend_sfx(0x25, 0x7f);
        return 2;
    }
    if (key == 0xd || key == 0x4b00) {
        if (mouse_point_in_packed_rect((short *)((unsigned char *)w + 0x26)) != 0) {
            racesnd_play_frontend_sfx(0x25, 0x7f);
            colorsel_commit(w);
            if (cardb_get_color_count_minus1(WCAR(w)) == WI(w, 0x68)) {
                e = (unsigned char *)ui_find_entry_by_name(menu_get_current_screen(), "COLOR_EDIT");
                colpick_open(e, WS(w, 0x5c));
            }
            return 2;
        }
        racesnd_play_frontend_sfx(0x25, 0x7f);
        colorsel_close(w);
        return 2;
    }
    if (key == 0x1b) {
        racesnd_play_frontend_sfx(0x25, 0x7f);
        colorsel_close(w);
        return 2;
    }
    return 0;
}

/* hit rect: small when closed, list size when open */
/* 0x4a7a60 */
int colorsel_layout(void *w)
{
    if (WS(w, 0x7a) != 0) {
        colorsel_calc_width(w);
        WS(w, 0x2c) = (short)(WS(w, 0x6c) * 0x10 + 5);
        WS(w, 0x28) = (short)(WS(w, 0xc) - WS(w, 0x2a));
        WS(w, 0x26) = (short)(WS(w, 0xe) + 0x11);
    } else {
        WS(w, 0x28) = (short)(WS(w, 0xc) - 10);
        WS(w, 0x26) = WS(w, 0xe);
        WS(w, 0x2c) = 0x1b;
        WS(w, 0x2a) = 0x1e;
    }
    return 0;
}

/* 0x4a7b00 */
int colorsel_return_arg_b(int v)
{
    return v;
}
