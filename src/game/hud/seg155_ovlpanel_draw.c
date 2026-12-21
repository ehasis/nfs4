/* seg155: ovlpanel_* race overlay panel (results/points/standings tables drawn over the 3D view):
   2D quad drawing helpers, bevel frame, slide animation, input and the per-mode table drawers. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>


#define VF(v, i, off)       (*(float *)((char *)(v) + 0x20 * (i) + (off)))
#define VI(v, i, off)       (*(int *)((char *)(v) + 0x20 * (i) + (off)))
#define VB(v, i, off)       (*((unsigned char *)(v) + 0x20 * (i) + (off)))

#define COL_HEAD   0xff00ffff
#define COL_DIM    0xffaa0000
#define COL_NONE   0xffaaaaaa

/* clip outcode of vertex i: 0x10 = behind/too far, else bit0 x<min, bit1 x>max, bit2 y>max, bit3 y<min.
   The comparisons use the raw float bits as integers (as the original does). */
static unsigned char vertex_outcode(char *v, int i)
{
    int z = VI(v, i, 0xc);
    int y;
    int x;
    unsigned char oc;
    if ((z & 0x80000000) != 0 || z >= g_clip_zmax)
        return 0x10;
    oc = 0;
    y = VI(v, i, 4);
    if ((y & 0x80000000) == 0 && g_oc_ymin <= y) {
        if (g_oc_ymax < y)
            oc = 4;
    } else {
        oc = 8;
    }
    x = VI(v, i, 0);
    if ((x & 0x80000000) == 0 && g_oc_xmin <= x) {
        if (g_oc_xmax < x)
            oc |= 2;
    } else {
        oc |= 1;
    }
    return oc;
}

/* flat colored quad from 4 corners (optionally scaled from 640-wide units to the screen) */
/* 0x51dc70 */
void ovlpanel_draw_flat_quad(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3,
                             unsigned int color, int scale_to_screen)
{
    char v[0x80];
    int sx, sy, sw, sh;

    memcpy(v, &DAT_005bf168, 0x80);
    if (scale_to_screen != 0) {
        screen_rect_get((&g_screen_rect), &sx, &sy, &sw, &sh);
        x0 = (x0 * sw) / 0x280;
        x1 = (x1 * sw) / 0x280;
        x2 = (x2 * sw) / 0x280;
        x3 = (x3 * sw) / 0x280;
        y0 = (y0 * sw) / 0x280;
        y1 = (y1 * sw) / 0x280;
        y2 = (y2 * sw) / 0x280;
        y3 = (y3 * sw) / 0x280;
    }
    VF(v, 0, 0) = (float)x0;
    VF(v, 0, 4) = (float)y0;
    VI(v, 0, 0x10) = (int)color;
    VF(v, 1, 0) = (float)x1;
    VF(v, 1, 4) = (float)y1;
    VI(v, 1, 0x10) = (int)color;
    VF(v, 2, 0) = (float)x2;
    VF(v, 2, 4) = (float)y2;
    VI(v, 2, 0x10) = (int)color;
    VF(v, 3, 0) = (float)x3;
    VF(v, 3, 4) = (float)y3;
    VI(v, 3, 0x10) = (int)color;
    render_setstate(1, 0);
    VB(v, 0, 0x14) = vertex_outcode(v, 0);
    VB(v, 1, 0x14) = vertex_outcode(v, 1);
    VB(v, 2, 0x14) = vertex_outcode(v, 2);
    VB(v, 3, 0x14) = vertex_outcode(v, 3);
    clip_draw_quad((unsigned int *)v, (unsigned int *)(v + 0x20), (unsigned int *)(v + 0x40), (unsigned int *)(v + 0x60));
}

/* textured quad; the uv values are copied bit for bit */
/* 0x51e030 */
void ovlpanel_draw_textured_quad(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3,
                                 float u0, float v0, float u1, float v1, float u2, float v2,
                                 float u3, float v3, int texture, unsigned int color, int scale_to_screen)
{
    char v[0x80];
    int sx, sy, sw, sh;

    memcpy(v, &DAT_005bf1e8, 0x80);
    if (scale_to_screen != 0) {
        screen_rect_get((&g_screen_rect), &sx, &sy, &sw, &sh);
        x0 = (x0 * sw) / 0x280;
        x1 = (x1 * sw) / 0x280;
        x2 = (x2 * sw) / 0x280;
        x3 = (x3 * sw) / 0x280;
        y0 = (y0 * sw) / 0x280;
        y1 = (y1 * sw) / 0x280;
        y2 = (y2 * sw) / 0x280;
        y3 = (y3 * sw) / 0x280;
    }
    VF(v, 0, 0) = (float)x0;
    VF(v, 0, 4) = (float)y0;
    VI(v, 0, 0x10) = (int)color;
    VI(v, 0, 0x18) = *(int *)&u0;
    VI(v, 0, 0x1c) = *(int *)&v0;
    VF(v, 1, 0) = (float)x1;
    VF(v, 1, 4) = (float)y1;
    VI(v, 1, 0x10) = (int)color;
    VI(v, 1, 0x18) = *(int *)&u1;
    VI(v, 1, 0x1c) = *(int *)&v1;
    VF(v, 2, 0) = (float)x2;
    VF(v, 2, 4) = (float)y2;
    VI(v, 2, 0x18) = *(int *)&u2;
    VI(v, 2, 0x1c) = *(int *)&v2;
    VI(v, 2, 0x10) = (int)color;
    VF(v, 3, 0) = (float)x3;
    VF(v, 3, 4) = (float)y3;
    VI(v, 3, 0x18) = *(int *)&u3;
    VI(v, 3, 0x1c) = *(int *)&v3;
    VI(v, 3, 0x10) = (int)color;
    render_setstate(1, texture);
    VB(v, 0, 0x14) = vertex_outcode(v, 0);
    VB(v, 1, 0x14) = vertex_outcode(v, 1);
    VB(v, 2, 0x14) = vertex_outcode(v, 2);
    VB(v, 3, 0x14) = vertex_outcode(v, 3);
    clip_draw_quad((unsigned int *)v, (unsigned int *)(v + 0x20), (unsigned int *)(v + 0x40), (unsigned int *)(v + 0x60));
}

/* x,y,w,h in 640-wide units, scaled by screen width / 640, drawn as a textured quad */
/* 0x51e420 */
void ovlpanel_draw_textured_rect(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
                                 float u2, float v2, float u3, float v3, int texture, unsigned int color)
{
    int sx, sy, sw, sh;
    int x0, y0, rw, rh;

    screen_rect_get((&g_screen_rect), &sx, &sy, &sw, &sh);
    x0 = (x * sw) / 0x280;
    y0 = (y * sw) / 0x280;
    rw = (w * sw) / 0x280;
    rh = (h * sw) / 0x280;
    ovlpanel_draw_textured_quad(x0, y0, x0 + rw, y0, x0 + rw, y0 + rh, x0, y0 + rh,
                                u0, v0, u1, v1, u2, v2, u3, v3, texture, color, 0);
}

/* flat colored rectangle, same scaling */
/* 0x51e530 */
void ovlpanel_draw_flat_rect(int x, int y, int w, int h, unsigned int color)
{
    int sx, sy, sw, sh;
    int x0, y0, rw, rh;

    screen_rect_get((&g_screen_rect), &sx, &sy, &sw, &sh);
    x0 = (x * sw) / 0x280;
    y0 = (y * sw) / 0x280;
    rw = (w * sw) / 0x280;
    rh = (h * sw) / 0x280;
    ovlpanel_draw_flat_quad(x0, y0, x0 + rw, y0, x0 + rw, y0 + rh, x0, y0 + rh, color, 0);
}

/* in-race panel frame: fill, dark/light bevels and the three header-strip pieces (screen units) */
/* 0x51e5f0 */
void ovlpanel_draw_bevel_frame(void)
{
    int x, y, w, h;
    int strip_h, strip_w, side_w, bevel;

    screen_rect_get((&g_screen_rect), &x, &y, &w, &h);
    strip_h = (h << 5) / 0x3c0;
    strip_w = (w * 0x15) / 0x280;
    side_w = (w << 4) / 0x280;
    bevel = (w * 3 + 0x140) / 0x280;
    x = x + w / 0x14;
    y = strip_h + h / 0x14 + y;
    w = (w * 0x12) / 0x14;
    h = (h * 0x12) / 0x14;
    ovlpanel_draw_flat_quad(x, y, x + w, y, x + w, y + h, x, y + h, 0x3f10063f, 0);
    ovlpanel_draw_flat_quad(x + bevel, (y + h) - bevel, (x + w) - bevel, (y + h) - bevel, x + w, y + h, x, y + h,
                            0x20000000, 0);
    ovlpanel_draw_flat_quad((x + w) - bevel, y + bevel, x + w, y, x + w, y + h, (x + w) - bevel, (y + h) - bevel,
                            0x20000000, 0);
    ovlpanel_draw_flat_quad(x, y, x + w, y, (x + w) - bevel, y + bevel, x + bevel, y + bevel, 0x20ffffff, 0);
    ovlpanel_draw_flat_quad(x, y, x + bevel, y + bevel, x + bevel, (y + h) - bevel, x, y + h, 0x20ffffff, 0);
    y = y - strip_h;
    x = x - side_w;
    w = w + side_w * 2;
    ovlpanel_draw_textured_quad(x, y - strip_h, x + strip_w, y - strip_h, x + strip_w, y + strip_h, x, y + strip_h,
                                0.26171875f, 0.703125f, 0.34765625f, 0.703125f, 0.34765625f, 0.83203125f,
                                0.26171875f, 0.83203125f, g_tex_ui, 0xffffffff, 0);
    ovlpanel_draw_textured_quad(x + strip_w, y - strip_h, (x + w) - strip_w, y - strip_h, (x + w) - strip_w,
                                y + strip_h, x + strip_w, y + strip_h,
                                0.34765625f, 0.703125f, 0.375f, 0.703125f, 0.375f, 0.83203125f,
                                0.34765625f, 0.83203125f, g_tex_ui, 0xffffffff, 0);
    ovlpanel_draw_textured_quad((x + w) - strip_w, y - strip_h, x + w, y - strip_h, x + w, y + strip_h,
                                (x + w) - strip_w, y + strip_h,
                                0.376953125f, 0.703125f, 0.51171875f, 0.703125f, 0.51171875f, 0.83203125f,
                                0.376953125f, 0.83203125f, g_tex_ui, 0xffffffff, 0);
}

/* career-style panel at the slide offset: body, bevels (when slid in) and header pieces; returns the
   y of the list top in screen units */
/* 0x51e990 */
int ovlpanel_draw_frame_and_header(void)
{
    int x, y, w, h;
    CC_F32 float v0, v1, v2, v3;

    screen_rect_get((&g_screen_rect), &x, &y, &w, &h);
    if (g_slide == 0) {
        ovlpanel_draw_flat_rect(g_slide_x + 0x24, 0x28, 0x238, 0x188, 0x3f10063f);
        ovlpanel_draw_flat_quad(g_slide_x + 0x28, 0x1ac, g_slide_x + 600, 0x1ac, g_slide_x + 0x25c, 0x1b0,
                                g_slide_x + 0x24, 0x1b0, 0x20000000, 1);
        ovlpanel_draw_flat_quad(g_slide_x + 600, 0x2c, g_slide_x + 0x25c, 0x28, g_slide_x + 0x25c, 0x1b0,
                                g_slide_x + 600, 0x1ac, 0x20000000, 1);
        ovlpanel_draw_flat_quad(g_slide_x + 0x24, 0x28, g_slide_x + 0x25c, 0x28, g_slide_x + 600, 0x2c,
                                g_slide_x + 0x28, 0x2c, 0x20ffffff, 1);
        ovlpanel_draw_flat_quad(g_slide_x + 0x24, 0x28, g_slide_x + 0x28, 0x2c, g_slide_x + 0x28, 0x1ac,
                                g_slide_x + 0x24, 0x1b0, 0x20ffffff, 1);
    }
    ovlpanel_draw_textured_rect(g_slide_x + 0x10, 8, 0x14, 0x20, 0.26171875f, 0.703125f, 0.34765625f, 0.703125f,
                                0.34765625f, 0.83203125f, 0.26171875f, 0.83203125f, g_tex_ui, 0xffffffff);
    ovlpanel_draw_textured_rect(g_slide_x + 0x24, 8, 0x224, 0x20, 0.34765625f, 0.703125f, 0.375f, 0.703125f,
                                0.375f, 0.83203125f, 0.34765625f, 0.83203125f, g_tex_ui, 0xffffffff);
    ovlpanel_draw_textured_rect(g_slide_x + 0x248, 8, 0x28, 0x20, 0.376953125f, 0.703125f, 0.51171875f, 0.703125f,
                                0.51171875f, 0.83203125f, 0.376953125f, 0.83203125f, g_tex_ui, 0xffffffff);
    if (g_slide == 0) {
        v3 = 1.0f;
        v2 = 1.0f;
        v1 = 0.921875f;
        v0 = 0.921875f;
    } else {
        v3 = 0.91796875f;
        v2 = 0.91796875f;
        v1 = 0.83984375f;
        v0 = 0.83984375f;
    }
    ovlpanel_draw_textured_rect(g_slide_x + 0x256, 0xe, 0x14, 0x14, 0.2578125f, v0, 0.3359375f, v1,
                                0.3359375f, v2, 0.2578125f, v3, g_tex_ui, 0xffffffff);
    return (w * 0x1ac) / 0x280;
}

/* space bar leaves the race screen; a click on the toggle button flips the slide state */
/* 0x51ec70 */
void ovlpanel_handle_input(void)
{
    int sx, sy, sw, sh;
    int mx, my;
    int action;

    if (g_nav_enable_a == 0 && g_net == 2 && g_ovlpanel != 0) {
        screen_rect_get((&g_screen_rect), &sx, &sy, &sw, &sh);
        mx = (g_sim_mouse_xx * 0x280) / sw;
        my = (g_sim_mouse_yy * 0x280) / sw;
        if (g_slide == 0) {
            if (ctrlpoll_key_pressed(0x39, 1) != 0) {
                action = g_trackmode;
                if (action != 4)
                    action = 3;
                sim_handle_exit_action(action);
            }
        }
        if (g_sim_mouse_btn != 0 && g_click_prev == 0 && g_slide_x + 0x256 < mx && mx < g_slide_x + 0x26a
            && 0xe < my && my < 0x22) {
            if (g_slide == 0)
                g_slide = g_slide - 1;
            else
                g_slide = -g_slide;
        }
        g_click_prev = g_sim_mouse_btn;
    }
}

/* true when the panel is fully slid out (state <= -0x4a) */
/* 0x51eda0 */
int ovlpanel_is_slid_out(void)
{
    if (g_slide <= -0x4a)
        return 1;
    return 0;
}

/* advance the slide state by the elapsed frame time toward 0 (positive) and clamp to +-0x4a;
   resets immediately when the UI flag bit 0 is set */
/* 0x51edc0 */
void ovlpanel_update_slide(void)
{
    int now = g_ticks;
    int delta = now - g_slide_prev_time;
    int cur;
    int s;

    g_slide_prev_time = now;
    cur = g_slide;
    if (cur != 0) {
        if (((*(unsigned int *)&g_render_flags) & 1) != 0) {
            if (cur < 0)
                g_slide = -0x4a;
            else
                g_slide = 0;
        } else if (delta > 0) {
            int n = cur - delta;
            if (cur >= 0) {
                if (n <= 0)
                    n = 0;
            }
            g_slide = n;
        }
    }
    s = g_slide;
    if (s < -0x4a) {
        g_slide = -0x4a;
    } else if (s > 0x4a) {
        g_slide = 0x4a;
        return;
    } else {
        g_slide = s;
    }
}

/* the whole overlay: slide update, panel, title, hint line, then the table for the current mode */
/* 0x51eea0 */
void ovlpanel_draw(void)
{
    char buf[64];
    int x, y, w, h;
    int frame;
    int shown;
    int ty;
    int a;

    if (DAT_00825d88 != 0)
        return;
    ovlpanel_update_slide();
    a = g_slide;
    if (a <= 0)
        a = -a;
    g_slide_x = -(a * 8);
    if (g_nav_enable_a != 0)
        return;
    memset((&g_layout), 0, 0x2c);
    screen_rect_get((&g_screen_rect), &x, &y, &w, &h);
    (&g_layout)[0] = (int)((double)w * DAT_0059ec71);
    (&g_layout)[1] = (int)((double)w * DAT_0059ec79);
    (&g_layout)[2] = (int)((double)w * DAT_0059ec81);
    (&g_layout)[3] = (int)((double)w * DAT_0059ec89);
    (&g_layout)[4] = (int)((double)w * DAT_0059ec91);
    (&g_layout)[5] = (int)((double)w * DAT_0059ec99);
    (&g_layout)[8] = (int)((double)h * DAT_0059eca1);
    (&g_layout)[6] = (int)((double)h * DAT_0059eca9);
    (&g_layout)[7] = (int)((double)h * DAT_0059ecb1);
    (&g_layout)[9] = (int)((double)h * DAT_0059ecb9);
    frame = ovlpanel_draw_frame_and_header();
    if (g_trackmode == 3) {
        sprintf(buf, text_get(0x32a));
        (&g_layout)[1] = (int)((double)w * DAT_0059ecc1);
        (&g_layout)[2] = (int)((double)w * DAT_0059ecc9);
    } else {
        sprintf(buf, text_get(0x271));
    }
    x = x + (g_slide_x * w) / 0x280;
    ty = (int)((double)h * DAT_0059ecb9);
    ovlpanel_draw_text(buf, g_scale_title, 0xffffff00, x, x + w, ty, 4);
    if (g_slide == 0) {
        shown = 0;
        if ((g_ticks & 0x80) != 0) {
            switch (g_trackmode) {
            case 1:
            case 2:
            case 3:
                if (g_msg_id != 0) {
                    ty = (int)((double)frame - (double)h * DAT_0059ecd1);
                    ovlpanel_draw_text(text_get(g_msg_id), g_scale_msg, 0xff7f7fff, x, x + w, ty, 4);
                    shown = 1;
                }
                break;
            }
        }
        if (shown == 0) {
            sprintf(buf, text_get(0x11a));
            ty = (int)((double)frame - (double)h * DAT_0059ecd1);
            ovlpanel_draw_text(buf, g_scale_msg, 0xff7f7fff, x, x + w, ty, 4);
        }
        g_peek_flag = raceres_peek_flag_0x10();
        fe_sort_racers(0, 1, 0);
        switch (g_trackmode) {
        case 0:
            ovlpanel_draw_race_stats_table((&g_layout));
            break;
        case 1:
            ovlpanel_draw_points_table((&g_layout));
            break;
        case 2:
            ovlpanel_draw_results_table((&g_layout));
            break;
        case 3:
            if (g_conntype == 0)
                ovlpanel_draw_results_table_b((&g_layout));
            else
                ovlpanel_draw_results_table_c((&g_layout));
            break;
        case 4:
            ovlpanel_draw_tournament_table((&g_layout));
            break;
        }
    }
    font_flush_queued_text();
}

/* tournament: looks up the current circuit of the tier and draws the points table (kind 0), the
   results table (kind 1) or the tier standings with the per-racer tier scores (kind 2).
   The original keeps the scores in a 2-int stack array (head-to-head: 2 racers). */
/* 0x51f270 */
void ovlpanel_draw_tournament_table(int *layout)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTrophy trophy;
    CdbTierDef tdef;
    int sums[16];
    int pts[2];
    int max;
    int idx;
    unsigned int kind;
    int i;
    Car *racer;

    cdb_find_trophy(&g_player_id, &g_tier_id, 0, &trophy);
    cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    cdb_find_tierdef(&g_tier_id, 0, &tdef);
    idx = trophy.unk_34;
    if (tier.current_circuit != -1)
        idx = tier.current_circuit;
    cdb_find_circdef(&tdef.circdef_ids[idx], 0, &circ);
    kind = (unsigned int)cdb_get_record_kind(&circ);
    if (kind == 0) {
        ovlpanel_draw_points_table(layout);
    } else if (kind < 2) {
        ovlpanel_draw_results_table(layout);
    } else if (kind == 2) {
        cdb_sum_tier_scores(&tier, idx, sums, &max, -1);
        for (i = 0; i < g_fe_racer_count; i++) {
            racer = fe_get_sorted_racer(0, i, 0, 0);
            pts[i] = sums[racer->setup->slot_index * 2];
        }
        ovlpanel_draw_tier_standings(layout, pts);
    }
}

/* column headers of the tables: text id, columns xi..xri of the layout */
static void header_cell(int *layout, int text_id, int xi, int xri, char *buf)
{
    sprintf(buf, text_get(text_id));
    ovlpanel_draw_text(buf, g_scale_b, COL_HEAD, layout[xi], layout[xri], layout[8], 1);
}

/* standings of the tournament tier: position, name, car, time and tier points per racer, then the
   extra text lines */
/* 0x51f3d0 */
void ovlpanel_draw_tier_standings(int *layout, int *points)
{
    char buf[128];
    int i;
    int y;
    int color;
    Car *racer;

    header_cell(layout, 0x317, 0, 1, buf);
    header_cell(layout, 0x2fa, 1, 3, buf);
    header_cell(layout, 0x232, 3, 4, buf);
    header_cell(layout, 0x14f, 4, 5, buf);
    for (i = 0; i < g_fe_racer_count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        y = layout[6] + layout[7] * i;
        if (racer != NULL) {
            if (racer->race_state == 1) {
                strcpy(buf, text_get(0x321));
                color = COL_NONE;
            } else {
                fe_get_position_text(racer, buf);
                color = -1;
            }
            ovlpanel_draw_text(buf, g_scale_b, color, layout[0], layout[1], y, 1);
            fe_get_racer_name(racer, buf);
            color = -1;
            if ((racer->flags & 4) != 0)
                color = 0xffffff00;
            ovlpanel_draw_text(buf, g_scale_b, color, layout[1], layout[3], y - layout[9], 1);
            fe_get_racer_car_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
            if (racer->race_state == 1) {
                strcpy(buf, text_get(0x31f));
                color = COL_DIM;
            } else {
                raceres_format_time(racer->lap_start_time, buf);
                color = -1;
            }
            ovlpanel_draw_text(buf, g_scale_b, color, layout[3], layout[4], y, 1);
            sprintf(buf, "%d", points[i]);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 1);
        }
    }
    /* y is the row of the last racer (undefined when there are none) */
    y = y + layout[7];
    if ((&g_career_msg_ptr)[0] != NULL)
        ovlpanel_draw_text((&g_career_msg_ptr)[0], g_scale_a, 0xffffff00, layout[0], layout[5], y, 4);
    y = y + layout[7];
    for (i = 1; (&g_career_msg_ptr)[i] != NULL; i++) {
        ovlpanel_draw_text((&g_career_msg_ptr)[i], g_scale_b, -1, i == 2 ? layout[1] : layout[0], 0, y, 1);
        y = y + layout[9] * 2;
    }
}

/* results table: position, name, car, time and a status text per racer (dimmed for finished AI) */
/* 0x51f800 */
void ovlpanel_draw_results_table(int *layout)
{
    char buf[128];
    int i;
    int y;
    int vis;
    int color;
    int c;
    Car *racer;
    int id;

    header_cell(layout, 0x317, 0, 1, buf);
    header_cell(layout, 0x2fa, 1, 3, buf);
    header_cell(layout, 0x232, 3, 4, buf);
    header_cell(layout, 0x38f, 4, 5, buf);
    for (i = 0; i < g_fe_racer_count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        y = layout[6] + layout[7] * i;
        if (racer == NULL || rs_car_skip == racer->setup->car_index)
            continue;
        vis = 1;
        if (racer->race_state == 2)
            vis = 0;
        if (racer->race_state == 1) {
            strcpy(buf, text_get(0x321));
            color = COL_NONE;
        } else {
            fe_get_position_text(racer, buf);
            color = -1;
        }
        ovlpanel_draw_text(buf, g_scale_b, vis ? color : COL_DIM, layout[0], layout[1], y, 1);
        fe_get_racer_name(racer, buf);
        c = -1;
        if ((racer->flags & 4) != 0)
            c = 0xffffff00;
        ovlpanel_draw_text(buf, g_scale_b, (vis != 0 || g_peek_flag != 0) ? c : COL_DIM, layout[1], layout[3],
                           y - layout[9], 1);
        fe_get_racer_car_name(racer, buf);
        ovlpanel_draw_text(buf, g_scale_b, vis ? -1 : COL_DIM, layout[2], layout[3], y + layout[9], 1);
        if (racer->race_state == 1 || g_peek_flag != 0) {
            strcpy(buf, text_get(0x31f));
            color = COL_DIM;
        } else {
            raceres_format_time(racer->lap_start_time, buf);
            color = -1;
        }
        ovlpanel_draw_text(buf, g_scale_b, vis ? color : COL_DIM, layout[3], layout[4], y, 1);
        if (racer->race_state != 1 && g_peek_flag == 0) {
            if (vis == 0) {
                strcpy(buf, text_get(0x320));
            } else {
                id = (g_track == *(int *)((char *)&g_hp_tab_a + g_opt_c9c * 0xc4))
                         ? 0x737 : 0x3c4;
                strcpy(buf, text_get(id));
            }
            ovlpanel_draw_text(buf, g_scale_b, vis ? -1 : COL_DIM, layout[4], layout[5], y, 1);
        }
    }
}

/* results table of a normal (non network) race: finished/out states per racer, human lines from the
   second racer list and the totals */
/* 0x51fc50 */
void ovlpanel_draw_results_table_b(int *layout)
{
    char buf[64];
    char buf2[64];
    int i;
    int y;
    int sum = 0;
    int finished = 0;       /* racers in state 3 */
    int shown_out = 0;      /* some racer is out (state 1) */
    int shown_dnf = 0;      /* some racer in state 6 / no finisher */
    int found_human = 0;
    int color;
    Car *racer;

    header_cell(layout, 0x317, 0, 1, buf);
    header_cell(layout, 0x2fa, 1, 3, buf);
    header_cell(layout, 0x232, 3, 4, buf);
    header_cell(layout, 0x3bb, 4, 5, buf);
    y = layout[6];
    for (i = 0; i < g_fe_racer_count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        if (racer != NULL) {
            fe_get_racer_name(racer, buf);
            color = -1;
            if ((racer->flags & 4) != 0)
                color = 0xffffff00;
            ovlpanel_draw_text(buf, g_scale_b, color, layout[1], layout[3], y - layout[9], 1);
            fe_get_racer_car_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
            sum = sum + racer->unk_2b0;
            sprintf(buf, "%d", racer->unk_2b0);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 4);
            if (racer->race_state == 3) {
                finished++;
                fe_get_position_text(racer, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[0], layout[1], y, 1);
                raceres_format_time(racer->unk_2bc, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 1);
            } else if (racer->race_state == 1) {
                ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[0], layout[1], y, 1);
                ovlpanel_draw_text(text_get(0x31f), g_scale_b, COL_DIM, layout[3], layout[4], y, 1);
                shown_out = 1;
            } else if (racer->race_state == 2) {
                ovlpanel_draw_text(text_get(0x320), g_scale_b, COL_DIM, layout[0], layout[1], y, 1);
                ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[3], layout[4], y, 1);
            } else if (racer->race_state == 6) {
                ovlpanel_draw_text(text_get(0x737), g_scale_b, COL_DIM, layout[0], layout[1], y, 1);
                raceres_format_time(racer->unk_2bc, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 1);
            } else if (racer->race_state == 4) {
                if (g_lap_mode == 1) {
                    ovlpanel_draw_text(text_get(0x738), g_scale_b, COL_DIM, layout[0], layout[1], y, 1);
                    ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[3], layout[4], y, 1);
                } else {
                    ovlpanel_draw_text(text_get(0x37a), g_scale_b, COL_DIM, layout[0], layout[1], y, 1);
                    raceres_format_time(racer->unk_2bc, buf);
                    ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 1);
                }
            }
        }
        y = y + layout[7];
    }
    for (i = 0; i < g_racer_count1; i++) {
        racer = fe_get_sorted_racer(1, i, 0, 0);
        if (racer != NULL) {
            if (racer->car_id == 0) {
                found_human = 1;
                fe_get_racer_name(racer, buf);
                sprintf(buf2, "%s %s", buf, text_get(0x733));
                ovlpanel_draw_text(buf2, g_scale_b, 0xffffff00, layout[1], layout[3], y - layout[9], 1);
                fe_get_racer_car_name(racer, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
                if (racer->race_state == 1)
                    shown_out = 1;
                if (racer->race_state == 6)
                    shown_dnf = 1;
            } else if (racer->race_state == 6) {
                shown_dnf = 1;
            }
        }
    }
    /* note: `racer` still holds the last pointer of the loops above (the original reads its +0x2bc) */
    if (found_human == 0)
        ovlpanel_draw_text(text_get(0x733), g_scale_b, -1, layout[1], layout[3], y - layout[9], 1);
    if (g_hp_stage == 3)
        shown_dnf = 1;
    if (g_lap_mode != 1 && finished == 0)
        shown_dnf = 1;
    if (shown_out != 0) {
        ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[0], layout[1], y, 1);
        ovlpanel_draw_text(text_get(0x31f), g_scale_b, COL_DIM, layout[3], layout[4], y, 1);
    } else if (shown_dnf != 0) {
        ovlpanel_draw_text(text_get(0x737), g_scale_b, COL_DIM, layout[0], layout[1], y, 1);
        raceres_format_time(racer->unk_2bc, buf);
        ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 1);
    } else {
        ovlpanel_draw_text(text_get(0x738), g_scale_b, COL_DIM, layout[0], layout[1], y, 1);
        ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[3], layout[4], y, 1);
    }
    sprintf(buf, "%d", sum);
    ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 4);
}

/* results table of a network race */
/* 0x5203d0 */
void ovlpanel_draw_results_table_c(int *layout)
{
    char buf[64];
    int i;
    int y;
    int idx;
    Car *racer;

    header_cell(layout, 0x317, 0, 1, buf);
    header_cell(layout, 0x2fa, 1, 3, buf);
    header_cell(layout, 0x232, 3, 4, buf);
    header_cell(layout, 0x3bb, 4, 5, buf);
    y = layout[6];
    for (i = 0; i < g_fe_racer_count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        if (racer != NULL) {
            if (racer->race_state == 1) {
                ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[0], layout[1], y, 1);
            } else if (racer->race_state == 3) {
                fe_get_position_text(racer, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[0], layout[1], y, 1);
            }
            fe_get_racer_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, 0xffffff00, layout[1], layout[3], y - layout[9], 1);
            fe_get_racer_car_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
            switch (racer->race_state) {
            case 1:
                ovlpanel_draw_text(text_get(0x31f), g_scale_b, COL_DIM, layout[3], layout[4], y, 1);
                break;
            case 3:
                raceres_format_time(racer->unk_2bc, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 1);
                break;
            case 4:
                ovlpanel_draw_text(text_get(0x37a), g_scale_b, COL_DIM, layout[3], layout[4], y, 1);
                break;
            default:
                ovlpanel_draw_text(text_get(0x320), g_scale_b, COL_DIM, layout[3], layout[4], y, 1);
                break;
            }
            sprintf(buf, "%d", racer->unk_2b0);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 4);
        }
        y = y + layout[7];
    }
    for (i = 0; i < g_racer_count1; i++) {
        racer = fe_get_sorted_racer(1, i, 0, 0);
        if (racer != NULL) {
            idx = racer->setup->car_index;
            fe_get_racer_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, 0xffffff00, layout[1], layout[3], y - layout[9], 1);
            if (idx < 500 || idx > 599) {
                fe_get_racer_car_name(racer, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
            }
            sprintf(buf, "%d", racer->unk_2b4);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 4);
            y = y + layout[7];
        }
    }
}

/* race statistics table: position, name, car, time and a float/unit value per racer */
/* 0x520880 */
void ovlpanel_draw_race_stats_table(int *layout)
{
    char buf[64];
    int i;
    int y;
    int color;
    Car *racer;

    header_cell(layout, 0x317, 0, 1, buf);
    header_cell(layout, 0x2fa, 1, 3, buf);
    header_cell(layout, 0x232, 3, 4, buf);
    header_cell(layout, 0x233, 4, 5, buf);
    for (i = 0; i < g_fe_racer_count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        y = layout[6] + layout[7] * i;
        if (racer != NULL) {
            if (racer->race_state == 1) {
                ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_NONE, layout[0], layout[1], y, 1);
            } else {
                fe_get_position_text(racer, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[0], layout[1], y, 1);
            }
            fe_get_racer_name(racer, buf);
            color = -1;
            if ((racer->flags & 4) != 0)
                color = 0xffffff00;
            ovlpanel_draw_text(buf, g_scale_b, color, layout[1], layout[3], y - layout[9], 1);
            fe_get_racer_car_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
            if (racer->race_state == 1) {
                ovlpanel_draw_text(text_get(0x31f), g_scale_b, COL_DIM, layout[3], layout[4], y, 1);
            } else {
                raceres_format_time(racer->lap_start_time, buf);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 1);
            }
            fe_format_racer_float_unit(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 1);
        }
    }
}

/* points table: name, car and the two score columns (or "out" text) per racer */
/* 0x520b90 */
void ovlpanel_draw_points_table(int *layout)
{
    char buf[64];
    int i;
    int y;
    int color;
    int a, b;
    Car *racer;

    header_cell(layout, 0x2fa, 1, 3, buf);
    header_cell(layout, 0x323, 3, 4, buf);
    header_cell(layout, 0x324, 4, 5, buf);
    for (i = 0; i < g_fe_racer_count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        y = layout[6] + layout[7] * i;
        if (racer != NULL) {
            fe_get_racer_name(racer, buf);
            color = -1;
            if ((racer->flags & 4) != 0)
                color = 0xffffff00;
            ovlpanel_draw_text(buf, g_scale_b, color, layout[1], layout[3], y - layout[9], 1);
            fe_get_racer_car_name(racer, buf);
            ovlpanel_draw_text(buf, g_scale_b, -1, layout[2], layout[3], y + layout[9], 1);
            if (racer->race_state == 1) {
                ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_DIM, layout[3], layout[4], y, 4);
                ovlpanel_draw_text(text_get(0x321), g_scale_b, COL_DIM, layout[4], layout[5], y, 4);
            } else {
                fe_get_racer_scores(racer, &a, &b);
                sprintf(buf, "%d", a);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[3], layout[4], y, 4);
                sprintf(buf, "%d", b);
                ovlpanel_draw_text(buf, g_scale_b, -1, layout[4], layout[5], y, 4);
            }
        }
    }
}

/* draw a text line with the table font: mode 1 clamps x so the text fits on screen, mode 2 draws
   right-aligned at x_right, else centered between x and x_right */
/* 0x520e40 */
void ovlpanel_draw_text(char *text, float scale, int color, int x, int x_right, int y, int mode)
{
    CC_F32 float w;
    CC_F32 float limit;

    if (*text != '\0') {
        (*(int *)&g_font_color) = color;
        font_set_scale(scale);
        if (mode == 1) {
            w = font_measure_text_width_b(text);
            limit = (float)g_scr_w;
            if ((double)x + w >= limit)
                x = (int)((double)limit - w + DAT_0059ecf5);
            font_draw_text(text, x, y);
        } else if (mode == 2) {
            font_draw_text_measured(text, x_right, y);
        } else {
            w = font_measure_text_width_b(text);
            x = (int)(((double)(x + x_right) - w) * DAT_0059ecf9);
            font_draw_text(text, x, y);
        }
    }
}
