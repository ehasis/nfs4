/* seg110: in-race HUD drawing (hud_*): panels, speedometer, tachometer, banners, damage panel,
   standings/roster, track map, pursuit bar, menu buttons. */
#include "nfs4.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

/* data access: float / unsigned int / int at a fixed address of the game image */


/* THRASH entry points are __stdcall function pointers */
typedef void (__stdcall *thr_draw2_t)(void *, void *);
typedef void (__stdcall *thr_draw3_t)(void *, void *, void *);
typedef void (__stdcall *thr_draw4_t)(void *, void *, void *, void *);
typedef void (__stdcall *thr_mesh_t)(int, void *, void *);

/* font metrics of fixed strings give the row heights / column widths of the roster and standings panels */
/* 0x4d24c0 */
void hud_measure_layout(void)
{
    char buf1[128], buf2[128];
    CC_F32 float local_40, local_44, m, m2, t1, add;
    char *pick;
    char *t386, *t387, *t38e;
    int i;
    float *p;

    font_set_scale(g_scale_msg);
    DAT_0080bafc = mm_b08c * DAT_0059989f + font_measure_text_width_c((&DAT_00599863));
    t1 = (float)g_661a64 * DAT_0080bafc;
    t1 = mm_b07c + mm_b080 + t1;
    local_40 = t1 / (float)g_scr_h;

    m = font_measure_text_width_b((&DAT_00599865));
    pick = font_measure_text_width_b((&DAT_00599867)) >= m ? (&DAT_0059986b) : (&DAT_00599869);
    DAT_0080baf4 = font_measure_text_width_b(pick);
    hud_format_time(buf1, 0);
    DAT_0080baf8 = font_measure_text_width_b(buf1);
    strcpy((&DAT_0080bb10), (&DAT_0059986d));
    while (font_measure_text_width_b((&DAT_0080bb10)) < DAT_0080baf8)
        strcat((&DAT_0080bb10), (&DAT_0059986f));
    i = (int)strlen((&DAT_0080bb10));
    DAT_0080baf0 = 0.0f;
    DAT_0080baf8 = mm_b088 * DAT_005998a3 + DAT_0080baf8;
    (&DAT_0080bb0f)[i] = 0;             /* drops the last character of the filler string */

    for (i = 0; i < g_661a64; i++) {
        Car *car = g_car_ptrs_racers[i];
        if (car != 0 && car->setup != 0 && car->setup != 0) {
            m = font_measure_text_width_b(car->setup->name);
            if (m >= DAT_0080baf0)
                m2 = font_measure_text_width_b(car->setup->name);
            else
                m2 = DAT_0080baf0;
            DAT_0080baf0 = m2;
        }
    }
    add = mm_b088 * DAT_005998a3;
    DAT_0080baf0 = DAT_0080baf0 + add;
    if ((*(unsigned int *)&g_net_flag_7c4d40) == 0) {
        (*(unsigned int *)&DAT_0080bb04) = (*(unsigned int *)&g_net_flag_7c4d40);
        (*(unsigned int *)&DAT_0080bb00) = (*(unsigned int *)&g_net_flag_7c4d40);
    } else {
        DAT_0080bb00 = add;
        DAT_0080bb04 = mm_b08c * DAT_005998a3;
    }
    local_44 = DAT_0080baf0 + DAT_0080baf4 + DAT_0080baf8 + DAT_0080bb00 + mm_b088 * DAT_005998a7;
    local_44 = local_44 / (float)g_scr_w;
    for (i = 0; i < 5; i++) {
        p = hud_get_pos_ptr(7, i);
        p[3] = p[1] + local_44;
        p[2] = p[0];
        p[0] = p[2] - local_40;
    }

    DAT_0080bb08 = font_measure_text_width_b(text_get(0x37a));
    m = font_measure_text_width_b(text_get(0x37b));
    if (m >= DAT_0080bb08)
        m2 = font_measure_text_width_b(text_get(0x37b));
    else
        m2 = DAT_0080bb08;
    DAT_0080bb08 = m2;
    sprintf(buf1, (&DAT_00599871), text_get(0x37d));
    m = font_measure_text_width_b(buf1);
    if (m >= DAT_0080bb08)
        m2 = font_measure_text_width_b(buf1);
    else
        m2 = DAT_0080bb08;
    DAT_0080bb08 = m2;
    t38e = text_get(0x38e);
    t386 = text_get(0x386);
    sprintf(buf1, (&DAT_00599877), t386, t386, t38e);
    t38e = text_get(0x38e);
    t387 = text_get(0x387);
    sprintf(buf2, (&DAT_0059988a), t387, t387, t38e);
    m = font_measure_text_width_b(buf1);
    pick = font_measure_text_width_b(buf2) >= m ? buf2 : buf1;
    m2 = font_measure_text_width_b(pick);
    local_44 = DAT_0080baf0 + DAT_0080bb08 + DAT_0080bb00 + mm_b088 * DAT_005998a7 + m2;
    local_44 = local_44 / (float)g_scr_w;
    for (i = 0; i < 5; i++) {
        p = hud_get_pos_ptr(8, i);
        p[3] = p[1] + local_44;
        p[2] = p[0];
        p[0] = p[2] - local_40;
    }
}

/* bordered panel: dark body + corner/edge quad meshes; falls back to hud_draw_panel_corners */
/* 0x4d2960 */
void hud_draw_panel_frame(float x, float y, float w, float h, unsigned int color, int flag)
{
    CC_F32 float top, dy, dx;

    if (mm_b0b8 == 0 && ((*(unsigned int *)&g_render_flags) & 1) == 0) {
        top = flag != 0 ? mm_b07c : mm_b080;
        dy = mm_b080;
        dx = DAT_007cb084;
    render_setstate(1, 0);
    DAT_005ba664 = color;
    DAT_005ba684 = color;
    DAT_005ba6a4 = color;
    DAT_005ba6c4 = color;
    DAT_005ba654 = x;
    DAT_005ba658 = y + top;
    DAT_005ba674 = x + w;
    DAT_005ba678 = y + top;
    DAT_005ba694 = x + w;
    DAT_005ba698 = (y + h) - dy;
    DAT_005ba6b4 = x;
    DAT_005ba6b8 = (y + h) - dy;
    DAT_005ba6d4 = x + dx;
    DAT_005ba6d8 = y;
    DAT_005ba6f4 = (x + w) - dx;
    DAT_005ba6f8 = y;
    DAT_005ba714 = (x + w) - dx;
    DAT_005ba718 = y + dy;
    DAT_005ba734 = x + dx;
    DAT_005ba738 = y + dy;
    DAT_005ba754 = x;
    DAT_005ba758 = y + dy;
    DAT_005ba774 = x + w;
    DAT_005ba778 = y + dy;
    DAT_005ba794 = x + w;
    DAT_005ba798 = y + top;
    DAT_005ba7b4 = x;
    DAT_005ba7b8 = y + top;
    DAT_005ba7d4 = x + dx;
    DAT_005ba7d8 = (y + h) - dy;
    DAT_005ba7f4 = (x + w) - dx;
    DAT_005ba7f8 = (y + h) - dy;
    DAT_005ba814 = (x + w) - dx;
    DAT_005ba818 = y + h;
    DAT_005ba834 = x + dx;
    DAT_005ba838 = y + h;
    ((thr_mesh_t)(p_THRASH_drawquadmesh))((4), (void *)&DAT_005ba654, (void *)&DAT_005bac54);
    render_setstate(1, (*(unsigned int *)&g_tex_ui));
    DAT_005ba854 = x;
    DAT_005ba858 = y;
    DAT_005ba874 = x + dx;
    DAT_005ba878 = y;
    (*(float *)&DAT_005ba894) = x + dx;
    (*(float *)&DAT_005ba898) = y + dy;
    DAT_005ba8b4 = x;
    DAT_005ba8b8 = y + dy;
    DAT_005ba8d4 = (x + w) - dx;
    DAT_005ba8d8 = y;
    DAT_005ba8f4 = x + w;
    DAT_005ba8f8 = y;
    DAT_005ba914 = x + w;
    DAT_005ba918 = y + dy;
    (*(float *)&DAT_005ba934) = (x + w) - dx;
    (*(float *)&DAT_005ba938) = y + dy;
    (*(float *)&DAT_005ba954) = (x + w) - dx;
    (*(float *)&DAT_005ba958) = (y + h) - dy;
    DAT_005ba974 = x + w;
    DAT_005ba978 = (y + h) - dy;
    DAT_005ba994 = x + w;
    DAT_005ba998 = y + h;
    DAT_005ba9b4 = (x + w) - dx;
    DAT_005ba9b8 = y + h;
    DAT_005ba9d4 = x;
    DAT_005ba9d8 = (y + h) - dy;
    (*(float *)&DAT_005ba9f4) = x + dx;
    (*(float *)&DAT_005ba9f8) = (y + h) - dy;
    DAT_005baa14 = x + dx;
    DAT_005baa18 = y + h;
    DAT_005baa34 = x;
    DAT_005baa38 = y + h;
    ((thr_mesh_t)(p_THRASH_drawquadmesh))((4), (void *)&DAT_005ba854, (void *)&DAT_005bac54);
    DAT_005baa54 = (*(unsigned int *)&DAT_005ba874);
    DAT_005baa58 = (*(unsigned int *)&DAT_005ba878);
    DAT_005baa74 = (*(unsigned int *)&DAT_005ba8d4);
    DAT_005baa78 = (*(unsigned int *)&DAT_005ba8d8);
    DAT_005baa94 = DAT_005ba934;
    DAT_005baa98 = DAT_005ba938;
    DAT_005baab4 = DAT_005ba894;
    DAT_005baab8 = DAT_005ba898;
    DAT_005baad4 = DAT_005ba9f4;
    DAT_005baad8 = DAT_005ba9f8;
    DAT_005baaf4 = DAT_005ba954;
    DAT_005baaf8 = DAT_005ba958;
    DAT_005bab14 = (*(unsigned int *)&DAT_005ba9b4);
    DAT_005bab18 = (*(unsigned int *)&DAT_005ba9b8);
    DAT_005bab34 = (*(unsigned int *)&DAT_005baa14);
    DAT_005bab38 = (*(unsigned int *)&DAT_005baa18);
    DAT_005bab54 = (*(unsigned int *)&DAT_005ba8b4);
    DAT_005bab58 = (*(unsigned int *)&DAT_005ba8b8);
    DAT_005bab74 = DAT_005ba894;
    DAT_005bab78 = DAT_005ba898;
    DAT_005bab94 = DAT_005ba9f4;
    DAT_005bab98 = DAT_005ba9f8;
    DAT_005babb4 = (*(unsigned int *)&DAT_005ba9d4);
    DAT_005babb8 = (*(unsigned int *)&DAT_005ba9d8);
    DAT_005babd4 = DAT_005ba934;
    DAT_005babd8 = DAT_005ba938;
    DAT_005babf4 = (*(unsigned int *)&DAT_005ba914);
    DAT_005babf8 = (*(unsigned int *)&DAT_005ba918);
    DAT_005bac14 = (*(unsigned int *)&DAT_005ba974);
    DAT_005bac18 = (*(unsigned int *)&DAT_005ba978);
    DAT_005bac34 = DAT_005ba954;
    DAT_005bac38 = DAT_005ba958;
    ((thr_mesh_t)(p_THRASH_drawquadmesh))((4), (void *)&DAT_005baa54, (void *)&DAT_005bac54);
    } else {
        hud_draw_panel_corners(x, y, w, h, color, flag);
    }
}

/* border drawn when textures are unavailable / low detail */
/* 0x4d2f10 */
void hud_draw_panel_corners(float x, float y, float w, float h, unsigned int color, int flag)
{
    CC_F32 float top, dy;

    top = flag != 0 ? mm_b07c : mm_b080;
    dy = mm_b080;
    render_setstate(1, 0);
    DAT_005baca4 = color;
    DAT_005bacc4 = color;
    DAT_005bace4 = color;
    DAT_005bad04 = color;
    DAT_005bac94 = x;
    DAT_005bac98 = (y + top) - mm_b08c;
    DAT_005bacb4 = x + w;
    DAT_005bacb8 = (y + top) - mm_b08c;
    DAT_005bacd4 = x + w;
    DAT_005bacd8 = (y + h) - dy;
    DAT_005bacf4 = x;
    DAT_005bacf8 = (y + h) - dy;
    DAT_005bad14 = x;
    DAT_005bad18 = y;
    DAT_005bad34 = x + w;
    DAT_005bad38 = y;
    DAT_005bad54 = x + w;
    DAT_005bad58 = y + top;
    DAT_005bad74 = x;
    DAT_005bad78 = y + top;
    DAT_005bad94 = x;
    DAT_005bad98 = ((y + h) - dy) - mm_b08c;
    DAT_005badb4 = x + w;
    DAT_005badb8 = ((y + h) - dy) - mm_b08c;
    DAT_005badd4 = x + w;
    DAT_005badd8 = y + h;
    DAT_005badf4 = x;
    DAT_005badf8 = y + h;
    ((thr_mesh_t)(p_THRASH_drawquadmesh))((3), (void *)&DAT_005bac94, (void *)&DAT_005bae94);
    DAT_005bae14 = x;
    DAT_005bae18 = y;
    DAT_005bae34 = x + w;
    DAT_005bae38 = y;
    DAT_005bae54 = x + w;
    DAT_005bae58 = y + h;
    DAT_005bae74 = x;
    DAT_005bae78 = y + h;
    ((thr_mesh_t)(p_THRASH_drawlinemesh))((4), (void *)&DAT_005bae14, (void *)&DAT_005baec4);

}

/* "lap" label + two numbers inside a panel rect */
/* 0x4d3110 */
void hud_draw_lap_text(int num2, int num1, float *rect)
{
    char buf[64];
    int a, b;
    CC_F32 float w;

    a = (int)(mm_b088 * DAT_005998b3 + rect[1]);
    b = (int)rect[0];
    g_font_color = 0xff084ac6;
    font_set_scale(g_scale_b);
    font_draw_text(text_get(0x145), a, b);
    sprintf(buf, (&DAT_005998ab), num1);
    w = font_measure_text_width_b(buf);
    a = (int)(rect[3] - w - mm_b088 * DAT_005998b7);
    g_font_color = 0xff808080;
    font_draw_text(buf, a, b);
    sprintf(buf, (&DAT_005998af), num2);
    font_set_scale(g_scale_title);
    a = (int)(a - font_measure_text_width_b(buf));
    b = (int)(b - mm_b08c * DAT_005998bb);
    g_font_color = 0xffc0c0c0;
    font_draw_text(buf, a, b);
}

/* speedometer: bar style (4: hud_draw_speedo_alt), digital panel style or needle gauge */
/* 0x4d3250 */
void hud_draw_speedometer(int view, Car *racer)
{
    unsigned int *st;
    CC_F32 float value;
    float rect[4];
    CC_F32 float hgt, wid, ox, oy;
    int style_a, style_b, split, mode;
    char *units;
    CC_F32 float scale;
    char buf[32];
    int w1, w2, x, y;

    st = hud_get_view_state(view);
    if (st[0x16] == 4) {
        hud_draw_speedo_alt(view, racer);
    } else if (st[2] != 0) {
        if (st[1] == 1)
            return;
        if (fabs(racer->local_vel[2]) >= racer->perf->top_speed_cap)
            value = racer->perf->top_speed_cap;
        else
            value = fabs(racer->local_vel[2]);
        style_a = (st[0x16] == 3 || st[0x16] == 1) ? 1 : 0;
        style_b = (st[0x16] == 3 || st[0x16] == 2) ? 1 : 0;
        mode = st[1];
        split = g_conntype == 1 ? 1 : 0;
        hud_get_rect(0, mode, (unsigned int *)rect);
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_005998c3;
            rect[2] = (float)g_scr_h * DAT_005998c3 + rect[2];
        }
        hgt = rect[2] - rect[0];
        wid = rect[3] - rect[1];
        if (style_a) {
            hud_draw_panel_frame(rect[1], rect[0], wid, hgt, 0xff100020, 0);
            if (style_b) {
                DAT_005baf00 = 0x3e810000;
                DAT_005baf20 = 0x3e810000;
                DAT_005baf40 = 0x3efd0000;
                DAT_005baf60 = 0x3efd0000;
            } else {
                DAT_005baf00 = 0x3b000000;
                DAT_005baf20 = 0x3b000000;
                DAT_005baf40 = 0x3e7a0000;
                DAT_005baf60 = 0x3e7a0000;
            }
            DAT_005baf5c = 0x3b000000;
            DAT_005baf3c = 0x3e7a0000;
            DAT_005baf1c = 0x3e7a0000;
            DAT_005baefc = 0x3b000000;
            ox = (rect[3] - rect[1]) * DAT_005998c3 - (float)g_scr_w * DAT_005998c7 * DAT_005998cb;
            oy = (rect[2] - rect[0]) * DAT_005998c3 - DAT_005998c7 * (float)g_scr_h * DAT_005998cf;
            rect[0] = rect[0] + oy;
            rect[1] = rect[1] + ox;
            rect[3] = (float)g_scr_w * DAT_005998d3 * DAT_005998cb + rect[1];
            rect[2] = (float)g_scr_h * DAT_005998d3 * DAT_005998cf + rect[0];
            DAT_005baee4 = rect[1];
            DAT_005baee8 = rect[0];
            DAT_005baf04 = rect[3];
            DAT_005baf08 = rect[0];
            DAT_005baf24 = rect[3];
            DAT_005baf28 = rect[2];
            DAT_005baf44 = rect[1];
            DAT_005baf48 = rect[2];
            render_setstate(1, (*(unsigned int *)&g_tex_ui));
            ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005baee4, (void *)&DAT_005baf04, (void *)&DAT_005baf24, (void *)&DAT_005baf44);
            hud_draw_speedo_needle_a(rect, value);
            return;
        }
        hud_draw_panel_frame(rect[1], rect[0], wid, hgt, 0x5f10063f, 1);
        if (style_b) {
            units = text_get(0x387);
            scale = DAT_005998d7;
        } else {
            units = text_get(0x386);
            scale = DAT_005998db;
        }
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        w1 = (int)font_measure_text_width_b(units);
        x = (int)((rect[3] - rect[1]) * DAT_005998c3 + rect[1] - (w1 / 2));
        y = (int)rect[0];
        font_draw_text(units, x, y);
        font_set_scale((*(float *)&DAT_007cb068));
        g_font_color = 0xffc0c0c0;
        sprintf(buf, (&DAT_005998bf), cc_fistp(value * scale));
        w1 = (int)font_measure_text_width_b(buf);
        w2 = (int)font_measure_text_width_c(buf);
        x = (int)((rect[3] - rect[1]) * DAT_005998c3 + rect[1] - (w1 / 2));
        y = (int)((rect[2] - rect[0]) * DAT_005998c3 + rect[0] - (w2 / 2));
        font_draw_text(buf, x, y);
    }
}

/* The four gauge needles share one routine; k[] = addresses of its float constants:
   0 length, 1 center-x factor, 2 center-y factor, 3 value scale, 4 value offset, 5 angle scale,
   6/7 head factors, 8 half-width factor, 9 shadow y offset. vb = address of its 3-vertex buffer. */
static void hud_needle(float *rect, float value, const float *const *k, char *vb)
{
    CC_F32 float len, cx, cy, ang, cs;
    CC_F32 float sn;
    CC_F32 float hyp, d1, d2, one, neg;

    len = (rect[3] - rect[1]) * (*k[0]);
    cx = (rect[3] - rect[1]) * (*k[1]) + rect[1];
    cy = (rect[2] - rect[0]) * (*k[2]) + rect[0];
    ang = value * (*k[3]) + (*k[4]);
    cs = cc_cos(ang * (*k[5]));
    sn = cc_sin(ang * (*k[5]));
    (*(float *)(vb)) = len * (*k[6]) * (*k[7]) * cs + cx;
    (*(float *)(vb + 4)) = (*k[7]) * len * (*k[6]) * sn + cy;
    if ((*(unsigned int *)&sn & 0x7fffffff) == 0)
        *(unsigned int *)&sn = 0x00800000;          /* FLT_MIN: avoid dividing by zero */
    hyp = cc_sqrt(1.0 * 1.0 + (cs / sn) * (cs / sn));
    one = 1.0f;
    neg = -(cs / sn);
    d1 = (len * (*k[8]) * (*k[1])) / hyp * one;
    d2 = (len * (*k[8]) * (*k[1])) / hyp * neg;
    (*(float *)(vb + 0x20)) = cx + d1;
    (*(float *)(vb + 0x24)) = cy + d2;
    (*(float *)(vb + 0x40)) = cx - d1;
    (*(float *)(vb + 0x44)) = cy - d2;
    (*(float *)(vb + 0x20)) = (*(float *)(vb + 0x20)) - cs * (*k[7]) * (*k[1]);
    (*(float *)(vb + 0x24)) = (*(float *)(vb + 0x24)) - sn * (*k[7]) * (*k[1]);
    (*(float *)(vb + 0x40)) = (*(float *)(vb + 0x40)) - cs * (*k[7]) * (*k[1]);
    (*(float *)(vb + 0x44)) = (*(float *)(vb + 0x44)) - sn * (*k[7]) * (*k[1]);
    render_setstate(1, 0);
    (*(unsigned int *)(vb + 0x10)) = 0xff202020;
    (*(unsigned int *)(vb + 0x30)) = 0xff202020;
    (*(unsigned int *)(vb + 0x50)) = 0xff202020;
    (*(float *)(vb + 4)) = (*(float *)(vb + 4)) + (*k[9]);
    (*(float *)(vb + 0x24)) = (*(float *)(vb + 0x24)) + (*k[9]);
    (*(float *)(vb + 0x44)) = (*(float *)(vb + 0x44)) + (*k[9]);
    ((thr_draw3_t)p_THRASH_drawtri)((void *)(vb), (void *)(vb + 0x20), (void *)(vb + 0x40));
    (*(unsigned int *)(vb + 0x10)) = 0xffff0000;
    (*(unsigned int *)(vb + 0x30)) = 0xffff0000;
    (*(unsigned int *)(vb + 0x50)) = 0xffff0000;
    (*(float *)(vb + 4)) = (*(float *)(vb + 4)) + 1.0f;
    (*(float *)(vb + 0x24)) = (*(float *)(vb + 0x24)) + 1.0f;
    (*(float *)(vb + 0x44)) = (*(float *)(vb + 0x44)) + 1.0f;
    ((thr_draw3_t)p_THRASH_drawtri)((void *)(vb), (void *)(vb + 0x20), (void *)(vb + 0x40));
}

/* 0x4d36d0 */
void hud_draw_speedo_needle_a(float *rect, float value)
{
    static const float *const k[10] = { (const float *)&DAT_005998df, (const float *)&DAT_005998e3, (const float *)&DAT_005998e3, (const float *)&DAT_005998e7, (const float *)&DAT_005998eb, (const float *)&DAT_005998ef,
                                        (const float *)&DAT_005998f3, (const float *)&DAT_005998f7, (const float *)&DAT_005998fb, (const float *)&DAT_005998ff };
    hud_needle(rect, value, k, (char *)&DAT_005baf64);
}

/* bar-style speedometer (style 4) */
/* 0x4d3950 */
void hud_draw_speedo_alt(int view, Car *racer)
{
    unsigned int *st;
    CC_F32 float value;
    unsigned int r[4];

    st = hud_get_view_state(view);
    if (st[4] != 0 && st[1] == 1) {
        if (fabs(racer->local_vel[2]) >= racer->perf->top_speed_cap)
            value = racer->perf->top_speed_cap;
        else
            value = fabs(racer->local_vel[2]);
        hud_get_rect(2, st[1], r);
        DAT_005bafc4 = r[1];
        DAT_005bafc8 = r[0];
        DAT_005bafe4 = r[3];
        DAT_005bafe8 = r[0];
        DAT_005bb004 = r[3];
        DAT_005bb008 = r[2];
        DAT_005bb024 = r[1];
        DAT_005bb028 = r[2];
        render_setstate(1, (*(unsigned int *)&g_tex_ui));
        ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bafc4, (void *)&DAT_005bafe4, (void *)&DAT_005bb004, (void *)&DAT_005bb024);
        hud_draw_speedo_needle_b((float *)r, value);
    }
}

/* 0x4d3a70 */
void hud_draw_speedo_needle_b(float *rect, float value)
{
    static const float *const k[10] = { (const float *)&DAT_00599903, (const float *)&DAT_00599907, (const float *)&DAT_0059990b, (const float *)&DAT_0059990f, (const float *)&DAT_00599913, (const float *)&DAT_00599917,
                                        (const float *)&DAT_0059991b, (const float *)&DAT_0059991f, (const float *)&DAT_00599923, (const float *)&DAT_00599927 };
    hud_needle(rect, value, k, (char *)&DAT_005bb044);
}

/* rpm gauge: panel style 1 = needle gauge, style 2 = hud_draw_tach_alt, otherwise digital readout */
/* 0x4d3cf0 */
void hud_draw_tachometer(int view, Car *racer)
{
    unsigned int *st;
    CC_F32 float rpm;
    float rect[4];
    CC_F32 float hgt, wid, ox, oy, af, liney;
    CC_F32 double b;
    int rpm_i, thr, flag84, style1, split, gear, w1, w2, x, y, wa, wb, u90, u92;
    unsigned int autog, mode;
    char gc[4], buf[16];
    char *t;

    st = hud_get_view_state(view);
    if (st[0x14] == 2) {
        hud_draw_tach_alt(view, racer);
    } else if (st[3] != 0) {
        if (st[1] == 1)
            return;
        rpm_i = racer->rpm < racer->perf->engine_redline_rpm ? racer->rpm : racer->perf->engine_redline_rpm;
        rpm = (float)rpm_i;
        style1 = st[0x14] == 1;
        thr = (racer->perf->engine_redline_rpm * 5) / 6;
        flag84 = (float)thr < rpm;
        mode = st[1];
        split = g_conntype == 1 ? 1 : 0;
        hud_get_rect(1, mode, (unsigned int *)rect);
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_0059993b;
            rect[2] = (float)g_scr_h * DAT_0059993b + rect[2];
        }
        gear = (int)racer->gear - 1;
        autog = cardyn_pick_auto_gear(racer);
        hgt = rect[2] - rect[0];
        wid = rect[3] - rect[1];
        if (style1) {
            hud_draw_panel_frame(rect[1], rect[0], wid, hgt, 0xff100020, 0);
            u90 = (*(unsigned short *)&DAT_007cb090);
            u92 = DAT_007cb092;
            af = (float)(1.0 / ((double)u92 * DAT_0059993f));
            b = 1.0 / ((double)u90 * DAT_0059993f);
            DAT_005bb0bc = b + DAT_00599943;
            DAT_005bb0dc = (DAT_00599947 / (double)u90 - b) + DAT_00599943;
            DAT_005bb0e0 = af;
            DAT_005bb0c0 = af;
            DAT_005bb120 = DAT_00599947 / (double)u92 - af;
            DAT_005bb11c = (*(unsigned int *)&DAT_005bb0bc);
            DAT_005bb0fc = (*(unsigned int *)&DAT_005bb0dc);
            (*(unsigned int *)&DAT_005bb100) = (*(unsigned int *)&DAT_005bb120);
            if (view == 1) {
                DAT_005bb0e0 = af + DAT_00599943;
                DAT_005bb100 = DAT_005bb100 + DAT_00599943;
                DAT_005bb120 = DAT_005bb120 + DAT_00599943;
                DAT_005bb0c0 = DAT_005bb0c0 + DAT_00599943;
            }
            font_set_scale(g_scale_b);
            g_font_color = 0xffc0c0c0;
            if (autog != 0 && g_local_slot == racer->car_id && ((*(unsigned int *)&g_frame_tick) & 0x10) == 0) {
                if ((int)(autog - 1) < gear)
                    g_font_color = 0x9ffafa00;
                else
                    g_font_color = 0x9ffa0000;
            }
            if (flag84 && ((*(unsigned int *)&g_frame_tick) & 0x10) == 0 && racer->perf->gear_count - 2 != gear)
                g_font_color = 0x9ffa0000;
            gc[1] = 0;
            if (gear > 0)
                gc[0] = (char)(gear + '0');
            else if (gear == -1)
                gc[0] = 'R';
            else
                gc[0] = 'N';
            w1 = (int)(font_measure_text_width_b((&DAT_0059992b)) + mm_b088 * DAT_0059994b);
            w2 = (int)(font_measure_text_width_c((&DAT_0059992d)) + mm_b08c * DAT_0059994b);
            x = (int)(rect[3] - w1);
            y = (int)(rect[2] - w2);
            font_draw_text(gc, x, y);
            ox = (rect[3] - rect[1]) * DAT_0059993b - (float)g_scr_w * DAT_0059994f * DAT_00599953;
            oy = (rect[2] - rect[0]) * DAT_0059993b - DAT_0059994f * (float)g_scr_h * DAT_00599957;
            rect[1] = rect[1] + ox;
            rect[0] = rect[0] + oy;
            rect[3] = (float)g_scr_w * DAT_00599947 * DAT_00599953 + rect[1];
            rect[2] = (float)g_scr_h * DAT_00599947 * DAT_00599957 + rect[0];
            DAT_005bb0a4 = rect[1];
            DAT_005bb0a8 = rect[0];
            DAT_005bb0c4 = rect[3];
            DAT_005bb0c8 = rect[0];
            DAT_005bb0e4 = rect[3];
            DAT_005bb0e8 = rect[2];
            DAT_005bb104 = rect[1];
            DAT_005bb108 = rect[2];
            render_setstate(1, (*(unsigned int *)&g_tex_ui));
            ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb0a4, (void *)&DAT_005bb0c4, (void *)&DAT_005bb0e4, (void *)&DAT_005bb104);
            hud_draw_tach_needle_a(rect, rpm);
            return;
        }
        hud_draw_panel_frame(rect[1], rect[0], wid, hgt, 0x5f10063f, 1);
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        t = text_get(0x38c);
        x = (int)(mm_b088 * DAT_0059995b + rect[1]);
        y = (int)rect[0];
        font_draw_text(t, x, y);
        if (mm_b0b8 == 0) {
            wa = (int)(font_measure_text_width_b(t) + rect[1]);
            t = text_get(0x38d);
            wb = (int)font_measure_text_width_b(t);
            x = (int)(rect[3] - wb - mm_b088 * DAT_0059995b);
            if (x > wa)
                font_draw_text(t, x, y);
        }
        liney = (rect[2] - rect[0]) * DAT_0059995f + rect[0];
        x = cc_fistp(rpm) / 1000;
        y = (cc_fistp(rpm) / 100) % 10;
        font_set_scale(g_scale_title);
        if (flag84 && racer->perf->gear_count - 2 != gear)
            g_font_color = 0x9ffa0000;
        else
            g_font_color = 0xffc0c0c0;
        if (g_lang == 1 || g_lang == 2 || g_lang == 5)
            sprintf(buf, (&DAT_0059992f), x, y);
        else
            sprintf(buf, (&DAT_00599935), x, y);
        w1 = (int)font_measure_text_width_b(buf);
        w2 = (int)font_measure_text_width_c(buf);
        x = (int)((rect[3] - rect[1]) * DAT_0059993b + rect[1] - (w1 / 2));
        y = (int)((rect[2] - rect[0]) * DAT_00599963 + rect[0] - w2 * DAT_0059993b);
        font_draw_text(buf, x, y);
        DAT_005bb124 = rect[1];
        DAT_005bb128 = liney;
        DAT_005bb144 = rect[3];
        DAT_005bb148 = liney;
        render_setstate(1, 0);
        ((thr_draw2_t)p_THRASH_drawline)((void *)&DAT_005bb124, (void *)&DAT_005bb144);
        hud_draw_gear_column(racer->perf->gear_count - 2, gear, g_local_slot == racer->car_id ? (int)autog : 0,
                             mm_b088 * DAT_0059995b + rect[1], rect[3] - mm_b088 * DAT_0059993f,
                             liney + mm_b088 * DAT_0059993f);
    }
}

/* bar style tachometer (style 2) */
/* 0x4d4490 */
void hud_draw_tach_alt(int view, Car *racer)
{
    unsigned int *st;
    int rpm, thr, flag, gear;
    unsigned int autog, r[4];
    float *rect = (float *)r;
    CC_F32 float fx, fy, fa, fb, w1, w2;
    char buf[4];

    st = hud_get_view_state(view);
    if (st[5] != 0 && st[1] == 1) {
        rpm = racer->rpm < racer->perf->engine_redline_rpm ? racer->rpm : racer->perf->engine_redline_rpm;
        thr = (racer->perf->engine_redline_rpm * 5) / 6;
        flag = thr < rpm;
        hud_get_rect(3, st[1], r);
        DAT_005bb164 = r[1];
        DAT_005bb168 = r[0];
        DAT_005bb184 = r[3];
        DAT_005bb188 = r[0];
        DAT_005bb1a4 = r[3];
        DAT_005bb1a8 = r[2];
        DAT_005bb1c4 = r[1];
        DAT_005bb1c8 = r[2];
        fx = mm_b088 * DAT_00599967 + rect[1];
        fy = mm_b08c * DAT_0059996b + rect[0];
        fa = mm_b088 * DAT_0059996f;
        fb = mm_b08c * DAT_00599973;
        DAT_005bb1e4 = fx;
        DAT_005bb1e8 = fy;
        DAT_005bb204 = fx + fa;
        DAT_005bb208 = fy;
        DAT_005bb224 = fx + fa;
        DAT_005bb228 = fy + fb;
        DAT_005bb244 = fx;
        DAT_005bb248 = fy + fb;
        DAT_005bb264 = DAT_00599977 * fa + fx;
        DAT_005bb268 = fy;
        DAT_005bb284 = fa * DAT_00599977 + fx;
        DAT_005bb288 = fy + fb;
        render_setstate(1, (*(unsigned int *)&g_tex_ui));
        ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb164, (void *)&DAT_005bb184, (void *)&DAT_005bb1a4, (void *)&DAT_005bb1c4);
        ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb1e4, (void *)&DAT_005bb204, (void *)&DAT_005bb224, (void *)&DAT_005bb244);
        ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb204, (void *)&DAT_005bb264, (void *)&DAT_005bb284, (void *)&DAT_005bb224);
        hud_draw_tach_needle_b(rect, (float)rpm);
        fx = fa + mm_b088 + fx;
        fy = fb * DAT_0059997b - mm_b08c + fy;
        font_set_scale(g_scale_msg);
        g_font_color = 0xffc0c0c0;
        gear = (int)racer->gear - 1;
        autog = cardyn_pick_auto_gear(racer);
        if (autog != 0 && g_local_slot == racer->car_id && ((*(unsigned int *)&g_frame_tick) & 0x10) == 0) {
            if ((int)(autog - 1) < gear)
                g_font_color = 0x9ffafa00;
            else
                g_font_color = 0x9ffa0000;
        }
        if (flag && ((*(unsigned int *)&g_frame_tick) & 0x10) == 0 && racer->perf->gear_count - 2 != gear)
            g_font_color = 0x9ffa0000;
        buf[1] = 0;
        if (gear > 0)
            buf[0] = (char)(gear + '0');
        else if (gear == -1)
            buf[0] = 'R';
        else
            buf[0] = 'N';
        w1 = font_measure_text_width_b(buf);
        w2 = font_measure_text_width_c(buf);
        font_draw_text(buf, (int)(fx - DAT_0059997b * w1), (int)(fy - DAT_0059997b * w2));
    }
}

/* gear letters stacked along a line: R, n..1, N; the current gear bright, the suggested one flashes */
/* 0x4d47f0 */
void hud_draw_gear_column(int num_gears, int cur_gear, int shift_hint, float x0, float x1, float y)
{
    CC_F32 float pos, step;
    int n;
    char buf[4];

    pos = x1;
    step = (x1 - x0) / (num_gears + 2);
    font_set_scale(g_scale_b);
    g_font_color = cur_gear == -1 ? 0xffc0c0c0 : 0xff808080;
    pos = pos - font_measure_text_width_b(text_get(0x38b));
    font_draw_text(text_get(0x38b), (int)pos, (int)y);
    pos = pos - step;
    n = num_gears + 1;
    buf[1] = 0;
    while (--n != 0) {
        if (n == cur_gear) {
            g_font_color = 0xffc0c0c0;
        } else if (shift_hint - 1 == n) {
            if (((*(unsigned int *)&g_frame_tick) & 0x10) == 0)
                g_font_color = 0x9ffafa00;
            else
                g_font_color = 0x9ffa0000;
        } else {
            g_font_color = 0xff808080;
        }
        buf[0] = (char)(n + '0');
        font_draw_text(buf, (int)pos, (int)y);
        pos = pos - step;
    }
    g_font_color = cur_gear == 0 ? 0xffc0c0c0 : 0xff808080;
    font_draw_text(text_get(0x38a), (int)pos, (int)y);
}

/* 0x4d4980 */
void hud_draw_tach_needle_a(float *rect, float rpm)
{
    static const float *const k[10] = { (const float *)&DAT_0059997f, (const float *)&DAT_00599983, (const float *)&DAT_00599983, (const float *)&DAT_00599987, (const float *)&DAT_0059998b, (const float *)&DAT_0059998f,
                                        (const float *)&DAT_00599993, (const float *)&DAT_00599997, (const float *)&DAT_0059999b, (const float *)&DAT_0059999f };
    hud_needle(rect, rpm, k, (char *)&DAT_005bb2a4);
}

/* 0x4d4c00 */
void hud_draw_tach_needle_b(float *rect, float rpm)
{
    static const float *const k[10] = { (const float *)&DAT_005999a3, (const float *)&DAT_005999a7, (const float *)&DAT_005999a7, (const float *)&DAT_005999ab, (const float *)&DAT_005999af, (const float *)&DAT_005999b3,
                                        (const float *)&DAT_005999b7, (const float *)&DAT_005999bb, (const float *)&DAT_005999bf, (const float *)&DAT_005999c3 };
    hud_needle(rect, rpm, k, (char *)&DAT_005bb304);
}

/* lap-time panel: header text, current time and (when blink) a second time (remaining/best) */
/* 0x4d4e80 */
void hud_draw_time_panel(int view, int ticks, unsigned int color, int blink, int remaining, unsigned int color2)
{
    unsigned int *st;
    float rect[4];
    int split, w1, w2, x, y;
    char *text;
    char buf1[32], buf2[32];

    st = hud_get_view_state(view);
    split = g_conntype == 1 ? 1 : 0;
    hud_get_rect(10, st[1], (unsigned int *)rect);
    if (st[0xc] != 0) {
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_005999c7;
            rect[2] = (float)g_scr_h * DAT_005999c7 + rect[2];
        }
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0x5f10063f, 1);
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        text = text_get(0x146);
        w1 = (int)font_measure_text_width_b(text);
        x = (int)((rect[3] - rect[1]) * DAT_005999c7 + rect[1] - (w1 / 2));
        y = (int)rect[0];
        font_draw_text(text, x, y);
        g_font_color = color;
        hud_format_time(buf1, ticks);
        w1 = (int)font_measure_text_width_b(buf1);
        w2 = (int)font_measure_text_width_c(buf1);
        x = (int)((rect[3] - rect[1]) * DAT_005999c7 + rect[1] - (w1 / 2));
        y = (int)((rect[2] - mm_b080 - rect[0]) * DAT_005999c7 + rect[0] - (w2 / 2));
        font_draw_text(buf1, x, y);
        if (blink != 0) {
            g_font_color = color2;
            hud_format_time(buf2, remaining);
            w1 = (int)font_measure_text_width_b(buf2);
            w2 = (int)font_measure_text_width_c(buf2);
            x = (int)((rect[3] - rect[1]) * DAT_005999c7 + rect[1] - (w1 / 2));
            y = (int)(rect[2] - mm_b080 - w2);
            font_draw_text(buf2, x, y);
        }
    }
}

/* "mm:ss.hh" from 1/64 s ticks, format taken from the table at 0x5bb364 */
/* 0x4d5100 */
void hud_format_time(char *buf, int ticks)
{
    int a = ticks > 0 ? ticks : -ticks;
    int secs = a / 64;
    int hund = (a % 64) * 100 / 64;

    sprintf(buf, (&DAT_005bb364)[g_lang], secs / 60, secs % 60, hund);
}

/* one flashing strip of the finish banner: size and alpha follow a triangle wave of (base+offs)%period */
/* 0x4d51c0 */
void hud_draw_banner_quad(int base, float x, float y, float hw, float hh, int period, int offs, unsigned int color)
{
    CC_F32 float t, s;
    CC_F32 double a, mx;
    int v, alpha;
    unsigned int c;

    t = (float)((base + offs) % period) / (float)period;
    t = t * DAT_00599a1f;
    if (1.0 < t)
        t = DAT_00599a23 - t;
    a = 1.0 - t;
    mx = DAT_00599a2b >= a ? (double)DAT_00599a2b : a;
    s = mx * DAT_00599a2f;
    v = (int)((1.0 - t) * DAT_00599a33);
    if (v < 0)
        alpha = 0;
    else if (v < 0x100)
        alpha = v;
    else
        alpha = 0xff;
    c = (color & 0xffffff) | ((unsigned int)alpha << 24);
    hw = hw * s;
    hh = hh * s;
    DAT_005bb37c = x - hw;
    DAT_005bb380 = y - hh;
    DAT_005bb38c = c;
    DAT_005bb39c = x + hw;
    DAT_005bb3a0 = y - hh;
    DAT_005bb3ac = c;
    DAT_005bb3bc = x + hw;
    DAT_005bb3c0 = y + hh;
    DAT_005bb3cc = c;
    DAT_005bb3dc = x - hw;
    DAT_005bb3e0 = y + hh;
    DAT_005bb3ec = c;
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_set_modulate_color(c);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb37c, (void *)&DAT_005bb39c, (void *)&DAT_005bb3bc, (void *)&DAT_005bb3dc);
}

/* finish banner: blue and red flashing strips with the text centred on top (text ids 0x3ce/0x3cf) */
/* 0x4d5370 */
void hud_draw_finish_banner(unsigned int view, char *text)
{
    CC_F32 float f1, f2;
    CC_F32 float x0, y0;
    CC_F32 float bx, by, tx;
    int i, half, ty, cx;

    font_set_scale(g_scale_title);
    f1 = mm_b088 * DAT_00599a3b;
    f2 = mm_b08c * DAT_00599a3f;
    x0 = ((float)g_scr_w - f1 * DAT_00599a43) * DAT_00599a47;
    y0 = (double)g_scr_h * DAT_00599a4b;
    if (view == 1)
        y0 = (double)g_scr_h * DAT_00599a53 + y0;
    for (i = 0; i < 6; i++)
        (*(unsigned int *)((char *)&DAT_005bb40c + i * 0x20)) = 0xff0000ff;
    for (i = 0; i < 4; i++)
        (*(unsigned int *)((char *)&DAT_005bb54c + i * 0x20)) = 0x800000ff;
    DAT_005bb53c = *(unsigned int *)&x0;
    DAT_005bb540 = *(unsigned int *)&y0;
    DAT_005bb55c = f1 * DAT_00599a5b + x0;
    DAT_005bb560 = *(unsigned int *)&y0;
    DAT_005bb57c = (*(unsigned int *)&DAT_005bb55c);
    DAT_005bb580 = y0 + f2;
    DAT_005bb59c = *(unsigned int *)&x0;
    DAT_005bb5a0 = y0 + f2;
    render_setstate(1, 0);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb53c, (void *)&DAT_005bb55c, (void *)&DAT_005bb57c, (void *)&DAT_005bb59c);
    render_setstate(1, (*(unsigned int *)&g_tex_ui));
    for (i = 0; i < 3; i++) {
        DAT_005bb3fc = *(unsigned int *)&x0;
        DAT_005bb400 = *(unsigned int *)&y0;
        DAT_005bb41c = x0 + f1;
        DAT_005bb420 = *(unsigned int *)&y0;
        DAT_005bb43c = x0 + f1;
        DAT_005bb440 = y0 + f2;
        DAT_005bb45c = *(unsigned int *)&x0;
        DAT_005bb460 = y0 + f2;
        DAT_005bb47c = DAT_00599a5f * f1 + x0;
        DAT_005bb480 = *(unsigned int *)&y0;
        DAT_005bb49c = f1 * DAT_00599a5f + x0;
        DAT_005bb4a0 = y0 + f2;
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(0x2bf, 1);
        ((thr_mesh_t)(p_THRASH_drawquadmesh))((2), (void *)&DAT_005bb3fc, (void *)&DAT_005bb5bc);
        x0 = f1 * DAT_00599a5f + x0;
    }
    DAT_005bb4bc = *(unsigned int *)&x0;
    DAT_005bb4c0 = *(unsigned int *)&y0;
    DAT_005bb4dc = DAT_00599a5f * f1 + x0;
    DAT_005bb4e0 = *(unsigned int *)&y0;
    DAT_005bb4fc = f1 * DAT_00599a5f + x0;
    DAT_005bb500 = y0 + f2;
    DAT_005bb51c = *(unsigned int *)&x0;
    DAT_005bb520 = y0 + f2;
    x0 = f1 * DAT_00599a5f + x0;
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb4bc, (void *)&DAT_005bb4dc, (void *)&DAT_005bb4fc, (void *)&DAT_005bb51c);
    for (i = 0; i < 6; i++)
        (*(unsigned int *)((char *)&DAT_005bb40c + i * 0x20)) = 0xffff0000;
    for (i = 0; i < 4; i++)
        (*(unsigned int *)((char *)&DAT_005bb54c + i * 0x20)) = 0x80ff0000;
    DAT_005bb540 = *(unsigned int *)&y0;
    DAT_005bb55c = f1 * DAT_00599a5b + x0;
    DAT_005bb560 = *(unsigned int *)&y0;
    DAT_005bb57c = (*(unsigned int *)&DAT_005bb55c);
    DAT_005bb580 = y0 + f2;
    DAT_005bb5a0 = y0 + f2;
    DAT_005bb53c = *(unsigned int *)&x0;
    DAT_005bb59c = *(unsigned int *)&x0;
    render_setstate(1, 0);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bb53c, (void *)&DAT_005bb55c, (void *)&DAT_005bb57c, (void *)&DAT_005bb59c);
    render_setstate(1, (*(unsigned int *)&g_tex_ui));
    for (i = 0; i < 3; i++) {
        DAT_005bb3fc = *(unsigned int *)&x0;
        DAT_005bb400 = *(unsigned int *)&y0;
        DAT_005bb41c = x0 + f1;
        DAT_005bb420 = *(unsigned int *)&y0;
        DAT_005bb43c = x0 + f1;
        DAT_005bb440 = y0 + f2;
        DAT_005bb45c = *(unsigned int *)&x0;
        DAT_005bb460 = y0 + f2;
        DAT_005bb47c = f1 * DAT_00599a5f + x0;
        DAT_005bb480 = *(unsigned int *)&y0;
        DAT_005bb49c = f1 * DAT_00599a5f + x0;
        DAT_005bb4a0 = y0 + f2;
        ((thr_mesh_t)(p_THRASH_drawquadmesh))((2), (void *)&DAT_005bb3fc, (void *)&DAT_005bb5bc);
        x0 = f1 * DAT_00599a5f + x0;
    }
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(0x2bf, 0);
    half = g_ticks >> 1;
    render_setstate(0x68, 1);
    render_setstate(1, (*(unsigned int *)&DAT_008aa3c8));
    bx = mm_b08c * DAT_00599a3f;
    by = f2 * DAT_00599a47 + y0;
    tx = ((float)g_scr_w - f1 * DAT_00599a43) * DAT_00599a47 + f1;
    hud_draw_banner_quad(half, tx, by, bx, bx, 0x20, 0, 0x477dfc);
    tx = f1 * DAT_00599a5f + tx;
    hud_draw_banner_quad(half, tx, by, bx, bx, 0x20, 6, 0x477dfc);
    tx = f1 * DAT_00599a5f + tx;
    hud_draw_banner_quad(half, tx, by, bx, bx, 0x20, 0xc, 0x477dfc);
    tx = f1 * DAT_00599a63 + ((float)g_scr_w - f1 * DAT_00599a43) * DAT_00599a47;
    hud_draw_banner_quad(half, tx, by, bx, bx, 0x20, 0x15, 0xf73030);
    tx = f1 * DAT_00599a5f + tx;
    hud_draw_banner_quad(half, tx, by, bx, bx, 0x20, 0xf, 0xf73030);
    tx = f1 * DAT_00599a5f + tx;
    hud_draw_banner_quad(half, tx, by, bx, bx, 0x20, 9, 0xf73030);
    render_setstate(0x68, 0);
    g_font_color = 0xffffffff;
    x0 = ((float)g_scr_w - font_measure_text_width_b(text)) * DAT_00599a47;
    y0 = mm_b08c * DAT_00599a5f + f2 + y0;
    ty = (int)y0;
    cx = (int)x0;
    font_draw_text(text, cx, ty);
    font_flush_queued_text();
}

/* "wrong way"-style warning: text_get(0x381) flashing red/yellow while racer+0xa08 > 0x3f */
/* 0x4d5a60 */
void hud_draw_flash_warning(unsigned int view, Car *racer)
{
    char *text;
    int x, y, split;
    unsigned int color;
    int timer = *(int *)((char *)racer + 0xa08);

    split = g_conntype == 1 ? 1 : 0;
    if (timer >= 0x40) {
        if (timer < 0x94 && (timer & 0x1f) < 0x10)
            color = 0x9ffa0000;
        else
            color = 0x9ffafa00;
        font_set_scale(g_scale_a);
        g_font_color = color;
        text = text_get(0x381);
        x = (g_scr_w - (int)font_measure_text_width_b(text)) / 2;
        y = (int)((float)g_scr_h - mm_b08c * DAT_00599a67);
        if (split && view == 0)
            y = y - g_scr_h / 2;
        font_draw_text(text, x, y);
    }
}

/* mirror frame: element 4 rect drawn as a 4-corner quad mesh (only when not split screen) */
/* 0x4d5b60 */
void hud_draw_frame_box(void)
{
    float rect[4];
    CC_F32 float fw, fh;
    int ix, iy, iw, ih;

    if ((*(int *)&g_view_ok) != 0 && g_conntype != 1) {
        fw = (float)g_scr_w * DAT_00599a6b;
        fh = (float)g_scr_h * DAT_00599a6f;
        hud_get_rect(4, g_hud_mode, (unsigned int *)rect);
        ix = cc_fistp(rect[1] - fw);
        iy = cc_fistp(rect[0] - fh);
        iw = cc_fistp((rect[3] - rect[1]) + fw * DAT_00599a73 + mm_b088);
        ih = cc_fistp((rect[2] - rect[0]) + fh * DAT_00599a73 + mm_b08c);
    render_setstate(1, (*(unsigned int *)&g_tex_ui));
    DAT_005bb5dc = (float)ix;
    DAT_005bb5e0 = (float)iy;
    DAT_005bb5fc = (float)ix + fw;
    DAT_005bb600 = (float)iy;
    (*(float *)&DAT_005bb61c) = (float)ix + fw;
    (*(float *)&DAT_005bb620) = (float)iy + fh;
    DAT_005bb63c = (float)ix;
    DAT_005bb640 = (float)iy + fh;
    DAT_005bb65c = (float)(ix + iw) - fw;
    DAT_005bb660 = (float)iy;
    DAT_005bb67c = (float)(ix + iw);
    DAT_005bb680 = (float)iy;
    DAT_005bb69c = (float)(ix + iw);
    DAT_005bb6a0 = (float)iy + fh;
    (*(float *)&DAT_005bb6bc) = (float)(ix + iw) - fw;
    (*(float *)&DAT_005bb6c0) = (float)iy + fh;
    (*(float *)&DAT_005bb6dc) = (float)(ix + iw) - fw;
    (*(float *)&DAT_005bb6e0) = (float)(iy + ih) - fh;
    DAT_005bb6fc = (float)(ix + iw);
    DAT_005bb700 = (float)(iy + ih) - fh;
    DAT_005bb71c = (float)(ix + iw);
    DAT_005bb720 = (float)(iy + ih);
    DAT_005bb73c = (float)(ix + iw) - fw;
    DAT_005bb740 = (float)(iy + ih);
    DAT_005bb75c = (float)ix;
    DAT_005bb760 = (float)(iy + ih) - fh;
    (*(float *)&DAT_005bb77c) = (float)ix + fw;
    (*(float *)&DAT_005bb780) = (float)(iy + ih) - fh;
    DAT_005bb79c = (float)ix + fw;
    DAT_005bb7a0 = (float)(iy + ih);
    DAT_005bb7bc = (float)ix;
    DAT_005bb7c0 = (float)(iy + ih);
    ((thr_mesh_t)(p_THRASH_drawquadmesh))((4), (void *)&DAT_005bb5dc, (void *)&DAT_005bb9dc);
    DAT_005bb7dc = (*(unsigned int *)&DAT_005bb5fc);
    DAT_005bb7e0 = (*(unsigned int *)&DAT_005bb600);
    DAT_005bb7fc = (*(unsigned int *)&DAT_005bb65c);
    DAT_005bb800 = (*(unsigned int *)&DAT_005bb660);
    DAT_005bb81c = DAT_005bb6bc;
    DAT_005bb820 = DAT_005bb6c0;
    DAT_005bb83c = DAT_005bb61c;
    DAT_005bb840 = DAT_005bb620;
    DAT_005bb85c = DAT_005bb77c;
    DAT_005bb860 = DAT_005bb780;
    DAT_005bb87c = DAT_005bb6dc;
    DAT_005bb880 = DAT_005bb6e0;
    DAT_005bb89c = (*(unsigned int *)&DAT_005bb73c);
    DAT_005bb8a0 = (*(unsigned int *)&DAT_005bb740);
    DAT_005bb8bc = (*(unsigned int *)&DAT_005bb79c);
    DAT_005bb8c0 = (*(unsigned int *)&DAT_005bb7a0);
    DAT_005bb8dc = (*(unsigned int *)&DAT_005bb63c);
    DAT_005bb8e0 = (*(unsigned int *)&DAT_005bb640);
    DAT_005bb8fc = DAT_005bb61c;
    DAT_005bb900 = DAT_005bb620;
    DAT_005bb91c = DAT_005bb77c;
    DAT_005bb920 = DAT_005bb780;
    DAT_005bb93c = (*(unsigned int *)&DAT_005bb75c);
    DAT_005bb940 = (*(unsigned int *)&DAT_005bb760);
    DAT_005bb95c = DAT_005bb6bc;
    DAT_005bb960 = DAT_005bb6c0;
    DAT_005bb97c = (*(unsigned int *)&DAT_005bb69c);
    DAT_005bb980 = (*(unsigned int *)&DAT_005bb6a0);
    DAT_005bb99c = (*(unsigned int *)&DAT_005bb6fc);
    DAT_005bb9a0 = (*(unsigned int *)&DAT_005bb700);
    DAT_005bb9bc = DAT_005bb6dc;
    DAT_005bb9c0 = DAT_005bb6e0;
    ((thr_mesh_t)(p_THRASH_drawquadmesh))((4), (void *)&DAT_005bb7dc, (void *)&DAT_005bb9dc);
    }
}

/* damage panel (shown for DAT_007c4cd4 in {0,2}): damage percentages of the 4 sides from racer+0x558..0x57c;
   style 1 = bars, style 2 = colored text, style 0 = small gauges. Original returns a stale EAX, unused. */
/* 0x4d6080 */
void hud_draw_damage_panel(int view, Car *racer)
{
    unsigned int *st;
    float rect[4];
    CC_F32 float fa, fb;
    CC_F32 float x0, y0;
    CC_F32 float xt, cw, w2, xr;
    int d[4], split, i, j, w;
    unsigned int color;
    char *pb;
    char buf[64];

    st = hud_get_view_state(view);
    if (st[7] == 0 || !(g_damage_mode == 0 || g_damage_mode == 2))
        return;
    split = g_conntype == 1 ? 1 : 0;
    hud_get_rect(5, st[1], (unsigned int *)rect);
    if (split == 1 && split == view) {
        rect[0] = rect[0] + (float)g_scr_h * DAT_00599a87;
        rect[2] = (float)g_scr_h * DAT_00599a87 + rect[2];
    }
    d[0] = cc_fistp(*(float *)((char *)racer + 0x57c) * DAT_00599a8b);
    d[1] = cc_fistp((*(float *)((char *)racer + 0x568) + *(float *)((char *)racer + 0x56c) + *(float *)((char *)racer + 0x570) +
                     *(float *)((char *)racer + 0x574)) * DAT_00599a8f * DAT_00599a8b);
    d[2] = cc_fistp(*(float *)((char *)racer + 0x578) * DAT_00599a8b);
    d[3] = cc_fistp((*(float *)((char *)racer + 0x558) + *(float *)((char *)racer + 0x55c) + *(float *)((char *)racer + 0x560) +
                     *(float *)((char *)racer + 0x564)) * DAT_00599a8f * DAT_00599a8b);
    for (i = 0; i < 4; i++)
        if (d[i] >= 100)
            d[i] = 100;

    if (st[0x17] == 1) {
        fa = DAT_00599a93 * mm_b088;
        fb = DAT_00599a93 * mm_b08c;
        strcpy(buf, text_get(0x11d));
        if (g_lang != 1)
            strcat(buf, (&DAT_00599a77));
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        w = (int)font_measure_text_width_b(buf);
        xt = (rect[3] - rect[1]) * DAT_00599a87 + rect[1] - (w / 2);
        y0 = rect[0];
        font_draw_text(buf, (int)xt, (int)y0);
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0x5f10063f, 1);
        y0 = mm_b08c * DAT_00599a97 + mm_b07c + y0;
        x0 = mm_b088 * DAT_00599a9b + rect[1];
        for (i = 0; i < 3; i++) {
            pb = (char *)&DAT_005bba1c + i * 0xc0;
            (*(unsigned int *)(pb)) = *(unsigned int *)&x0;
            (*(unsigned int *)(pb + 4)) = *(unsigned int *)&y0;
            (*(float *)(pb + 0x20)) = DAT_00599a87 * fa + x0;
            (*(unsigned int *)(pb + 0x24)) = *(unsigned int *)&y0;
            (*(float *)(pb + 0x40)) = fa * DAT_00599a87 + x0;
            (*(float *)(pb + 0x44)) = y0 + fb;
            (*(unsigned int *)(pb + 0x60)) = *(unsigned int *)&x0;
            (*(float *)(pb + 0x64)) = y0 + fb;
            (*(float *)(pb + 0x80)) = x0 + fa;
            (*(unsigned int *)(pb + 0x84)) = *(unsigned int *)&y0;
            (*(float *)(pb + 0xa0)) = x0 + fa;
            (*(float *)(pb + 0xa4)) = y0 + fb;
            x0 = mm_b088 * DAT_00599a97 + fa + x0;
        }
        DAT_005bbc5c = *(unsigned int *)&x0;
        DAT_005bbc60 = *(unsigned int *)&y0;
        DAT_005bbc7c = DAT_00599a87 * fa + x0;
        DAT_005bbc80 = *(unsigned int *)&y0;
        DAT_005bbc9c = DAT_00599a87 * fa + x0;
        DAT_005bbca0 = y0 + fb;
        DAT_005bbcbc = *(unsigned int *)&x0;
        DAT_005bbcc0 = y0 + fb;
        DAT_005bbcdc = (*(unsigned int *)&DAT_005bbc7c);
        DAT_005bbce0 = DAT_005bbc80;
        DAT_005bbcfc = x0 + fa;
        DAT_005bbd00 = *(unsigned int *)&y0;
        DAT_005bbd1c = x0 + fa;
        DAT_005bbd20 = y0 + fb;
        DAT_005bbd3c = (*(unsigned int *)&DAT_005bbc9c);
        DAT_005bbd40 = (*(unsigned int *)&DAT_005bbca0);
        render_setstate(1, 0);
        for (j = 0; j < 4; j++) {
            if (d[j] < 0x43)
                color = d[j] < 0x21 ? 0xff686274 : 0xffb35600;
            else
                color = 0xffb30000;
            for (i = 0; i < 6; i++)
                (*(unsigned int *)((char *)&DAT_005bba2c + (j * 6 + i) * 0x20)) = color;
            if (j == 3) {
                DAT_005bbd2c = color;
                DAT_005bbd4c = color;
            }
        }
        ((thr_mesh_t)(p_THRASH_drawquadmesh))((8), (void *)&DAT_005bba1c, (void *)&DAT_005bbddc);
        render_setstate(1, (*(unsigned int *)&g_tex_ui));
        for (i = 0; i < 0x1a; i++)
            (*(unsigned int *)((char *)&DAT_005bba2c + i * 0x20)) = 0xff000000;
        ((thr_mesh_t)(p_THRASH_drawquadmesh))((8), (void *)&DAT_005bba1c, (void *)&DAT_005bbddc);
        y0 = mm_b08c * DAT_00599a97 + fb + y0;
        x0 = mm_b088 * DAT_00599a9b + rect[1];
        for (j = 0; j < 4; j++) {
            if (d[j] < 0x43)
                g_font_color = d[j] < 0x21 ? 0xff9c9c9c : 0xffff7b00;
            else
                g_font_color = 0xffff0000;
            xt = fa * DAT_00599a87 + x0;
            sprintf(buf, (&DAT_00599a7a), d[j]);
            w = (int)font_measure_text_width_b(buf);
            xt = xt - (float)w * DAT_00599a87;
            font_draw_text(buf, (int)xt, (int)y0);
            x0 = mm_b088 * DAT_00599a97 + fa + x0;
        }
    } else if (st[0x17] == 2) {
        strcpy(buf, text_get(0x11d));
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        w = (int)font_measure_text_width_b(buf);
        xt = (rect[3] - rect[1]) * DAT_00599a87 + rect[1] - (w / 2);
        y0 = rect[0];
        font_draw_text(buf, (int)xt, (int)y0);
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0x5f10063f, 1);
        if (mm_b0b8 == 0)
            y0 = mm_b08c * DAT_00599a9b + mm_b07c + y0;
        else
            y0 = mm_b07c + mm_b08c + y0;
        x0 = mm_b088 * DAT_00599a9b + rect[1];
        font_set_scale(g_scale_msg);
        cw = font_measure_text_width_c((&DAT_00599a7d));
        for (j = 0; j < 4; j++) {
            if (d[j] < 0x43)
                g_font_color = d[j] < 0x21 ? 0xff9c9c9c : 0xffff7b00;
            else
                g_font_color = 0xffff0000;
            font_draw_text(text_get((*(int *)((char *)&DAT_005bbe5c + j * 4))), (int)x0, (int)y0);
            sprintf(buf, (&DAT_00599a7f), d[j]);
            w = (int)font_measure_text_width_b(buf);
            xr = rect[3] - mm_b08c * DAT_00599a9b - w;
            font_draw_text(buf, (int)xr, (int)y0);
            y0 = cw + mm_b08c + y0;
        }
    } else if (st[0x17] == 0) {
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0xff100020, 0);
        font_set_scale(g_scale_msg);
        fa = mm_b088 * DAT_00599a9f;
        g_font_color = 0xff9c9c9c;
        fb = mm_b08c * DAT_00599a9b;
        cw = font_measure_text_width_c((&DAT_00599a84));
        x0 = rect[1] + DAT_007cb084;
        if (mm_b0b8 == 0)
            y0 = mm_b08c * DAT_00599a9b + rect[0];
        else
            y0 = rect[0] + mm_b08c;
        render_setstate(1, ((*(unsigned int *)&g_render_flags) & 1) != 0 ? 0 : (*(unsigned int *)&g_tex_ui));
        for (j = 0; j < 4; j++) {
            font_draw_text(text_get((*(int *)((char *)&DAT_005bbe6c + j * 4))), (int)x0, (int)y0);
            y0 = y0 + cw;
            DAT_005bbd5c = *(unsigned int *)&x0;
            DAT_005bbd60 = *(unsigned int *)&y0;
            DAT_005bbd6c = 0xff0000ff;
            DAT_005bbd7c = x0 + fa;
            DAT_005bbd80 = *(unsigned int *)&y0;
            DAT_005bbd8c = 0xff0000ff;
            DAT_005bbd9c = x0 + fa;
            DAT_005bbda0 = y0 + fb;
            DAT_005bbdac = 0xff0000ff;
            DAT_005bbdbc = *(unsigned int *)&x0;
            DAT_005bbdc0 = y0 + fb;
            DAT_005bbdcc = 0xff0000ff;
            ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bbd5c, (void *)&DAT_005bbd7c, (void *)&DAT_005bbd9c, (void *)&DAT_005bbdbc);
            w2 = (float)d[j] * fa * DAT_00599aa3;
            DAT_005bbd5c = *(unsigned int *)&x0;
            DAT_005bbd60 = *(unsigned int *)&y0;
            DAT_005bbd6c = 0xffff8010;
            DAT_005bbd7c = x0 + w2;
            DAT_005bbd80 = *(unsigned int *)&y0;
            DAT_005bbd8c = 0xffff0000;
            DAT_005bbd9c = x0 + w2;
            DAT_005bbda0 = y0 + fb;
            DAT_005bbdac = 0xffff0000;
            DAT_005bbdbc = *(unsigned int *)&x0;
            DAT_005bbdc0 = y0 + fb;
            DAT_005bbdcc = 0xffff8010;
            ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bbd5c, (void *)&DAT_005bbd7c, (void *)&DAT_005bbd9c, (void *)&DAT_005bbdbc);
            y0 = fb + mm_b08c + y0;
        }
    }
}

/* label + "cur/total" counter inside element elem (race laps: elem 0xc, pursuit: elem 0xd) */
/* 0x4d6bf0 */
void hud_draw_counter(int view, int elem, int cur, int total)
{
    unsigned int *st;
    float rect[4], rect2[4];
    CC_F32 float t, w, m;
    unsigned int mode;
    int split, x, y;
    char buf[64];

    st = hud_get_view_state(view);
    if (st[elem + 2] != 0) {
        mode = st[1];
        split = g_conntype == 1 ? 1 : 0;
        hud_get_rect(elem, mode, (unsigned int *)rect);
        if (st[7] == 0) {
            hud_get_rect(5, mode, (unsigned int *)rect2);
            t = rect[2] - rect[0];
            *(unsigned int *)&rect[0] = *(unsigned int *)&rect2[0];
            rect[2] = rect[0] + t;
        }
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_00599aaf;
            rect[2] = (float)g_scr_h * DAT_00599aaf + rect[2];
        }
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0xff100020, 1);
        x = (int)(mm_b088 * DAT_00599ab3 + rect[1]);
        y = (int)rect[0];
        g_font_color = 0xff084ac6;
        font_set_scale(g_scale_b);
        if (g_lang == 5)
            font_set_scale(g_scale_msg);
        font_draw_text(text_get(0x113), x, y);
        font_set_scale(g_scale_b);
        sprintf(buf, (&DAT_00599aa7), total);
        w = font_measure_text_width_b(buf);
        x = (int)(rect[3] - w - mm_b088 * DAT_00599ab7);
        g_font_color = 0xff808080;
        if (total > 0)
            font_draw_text(buf, x, y);
        sprintf(buf, (&DAT_00599aab), cur);
        font_set_scale(g_scale_title);
        m = font_measure_text_width_b(buf);
        x = (int)(x - m);
        y = (int)(y - mm_b08c * DAT_00599abb);
        g_font_color = 0xffc0c0c0;
        font_draw_text(buf, x, y);
    }
}

/* small framed box with an inner quad (element 0xf, or derived from elements 5 and 0xd) */
/* 0x4d6e40 */
void hud_draw_box_a(int view)
{
    unsigned int *st;
    float rect[4], ra[4], rb[4];
    CC_F32 float h, w;
    unsigned int mode;
    int split;

    st = hud_get_view_state(view);
    if (st[0x11] != 0) {
        mode = st[1];
        split = g_conntype == 1 ? 1 : 0;
        hud_get_rect(0xf, mode, (unsigned int *)rect);
        if (st[7] == 0) {
            hud_get_rect(5, mode, (unsigned int *)ra);
            hud_get_rect(0xd, mode, (unsigned int *)rb);
            h = rect[2] - rect[0];
            w = rb[2] - rb[0];
            rect[0] = ra[0] + w;
            rect[2] = rect[0] + h;
        }
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_00599abf;
            rect[2] = (float)g_scr_h * DAT_00599abf + rect[2];
        }
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0xff100020, 0);
        DAT_005bbe7c = rect[1] + mm_b088 * DAT_00599ac3;
        DAT_005bbe80 = rect[0] + mm_b08c * DAT_00599ac3;
        DAT_005bbe9c = rect[3] - mm_b088 * DAT_00599ac3;
        DAT_005bbec0 = rect[2] - mm_b08c * DAT_00599ac3;
        DAT_005bbea0 = (*(unsigned int *)&DAT_005bbe80);
        DAT_005bbebc = (*(unsigned int *)&DAT_005bbe9c);
        DAT_005bbedc = (*(unsigned int *)&DAT_005bbe7c);
        DAT_005bbee0 = (*(unsigned int *)&DAT_005bbec0);
        render_setstate(1, (*(unsigned int *)&g_tex_ui));
        ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bbe7c, (void *)&DAT_005bbe9c, (void *)&DAT_005bbebc, (void *)&DAT_005bbedc);
    }
}

/* standings: header, ranked rows built by hud_build_standings (table at 0x8108bc, stride 0x1c) */
#define ROWC(i, off) (*(unsigned int *)((char *)&DAT_008108bc + (i) * 0x1c + (off)))
#define ROWNAME(i)   (*(char **)PSLOT_DATA((char *)NFS4_BLK(DAT_008108bc) + (i) * 0x1c))     /* +0: racer setup pointer (name first) */

/* 0x4d6fe0 */
void hud_draw_standings_panel(int view, int place)
{
    unsigned int *st;
    float rect[4];
    CC_F32 float rowx, rowy;
    unsigned int mode, s1, s3;
    int split, i, x, y, idx;
    char *base;

    st = hud_get_view_state(view);
    mode = st[1];
    split = g_conntype == 1 ? 1 : 0;
    hud_get_rect(7, mode, (unsigned int *)rect);
    if (split == 1 && split == view) {
        rect[0] = rect[0] + (float)g_scr_h * DAT_00599acb;
        rect[2] = (float)g_scr_h * DAT_00599acb + rect[2];
    }
    if (st[9] == 0 || (split == 1 && mm_b0b8 != 0)) {
        s1 = *(unsigned int *)&rect[1];
        s3 = *(unsigned int *)&rect[3];
        hud_get_rect(0xb, mode, (unsigned int *)rect);
        *(unsigned int *)&rect[1] = s1;
        *(unsigned int *)&rect[3] = s3;
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_00599acb;
            rect[2] = (float)g_scr_h * DAT_00599acb + rect[2];
        }
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0xff100020, 0);
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        x = (int)(mm_b088 * DAT_00599acf + rect[1]);
        y = (int)rect[0];
        font_draw_text(text_get(0x112), x, y);
    } else {
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0x5f10063f, 1);
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        x = (int)(mm_b088 * DAT_00599acf + rect[1]);
        y = (int)rect[0];
        font_draw_text(text_get(0x112), x, y);
        font_set_scale(g_scale_msg);
        rowx = mm_b088 * DAT_00599acf + rect[1];
        rowy = rect[0] + mm_b07c;
        (*(int *)((char *)&DAT_00810630 + view * 4)) = 0;
        for (i = 0; i < g_hud_standings_count; i++) {
            if ((*(unsigned int *)&g_net_flag_7c4d40) != 0) {
                rowx = mm_b088 * DAT_00599acf + rect[1];
                render_setstate(1, (*(unsigned int *)&g_tex_ui));
                DAT_005bbefc = *(unsigned int *)&rowx;
                DAT_005bbf00 = rowy + mm_b08c * DAT_00599ad3;
                DAT_005bbf0c = ROWC(i, 0x18);
                DAT_005bbf1c = DAT_0080bb00 + rowx;
                DAT_005bbf20 = rowy + mm_b08c * DAT_00599ad3;
                DAT_005bbf2c = ROWC(i, 0x18);
                DAT_005bbf3c = DAT_0080bb00 + rowx;
                DAT_005bbf40 = rowy + DAT_0080bb04 + mm_b08c * DAT_00599ad3;
                DAT_005bbf4c = ROWC(i, 0x18);
                DAT_005bbf5c = *(unsigned int *)&rowx;
                DAT_005bbf60 = DAT_0080bb04 + rowy + mm_b08c * DAT_00599ad3;
                DAT_005bbf6c = ROWC(i, 0x18);
                ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bbefc, (void *)&DAT_005bbf1c, (void *)&DAT_005bbf3c, (void *)&DAT_005bbf5c);
                rowx = DAT_0080bb00 + mm_b088 + rowx;
            }
            g_font_color = ROWC(i, 4);
            y = (int)rowy;
            x = (int)rowx;
            font_draw_text(ROWNAME(i), x, y);
            g_font_color = ROWC(i, 0xc);
            if (ROWC(i, 0x10) != 0) {
                y = (int)rowy;
                x = (int)(rowx + DAT_0080baf0);
                font_draw_text(text_get(0x37a), x, y);
            } else if (ROWC(i, 8) == 0) {
                y = (int)rowy;
                x = (int)(rowx + DAT_0080baf0 + DAT_0080baf4);
                font_draw_text((&DAT_0080bb10), x, y);
            } else {
                char tb[32];
                hud_format_time(tb, (int)ROWC(i, 8));
                if ((int)ROWC(i, 8) > 0) {
                    y = (int)rowy;
                    x = (int)(rowx + DAT_0080baf0);
                    font_draw_text((&DAT_00599ac7), x, y);
                }
                if ((int)ROWC(i, 8) < 0) {
                    y = (int)rowy;
                    x = (int)(rowx + DAT_0080baf0);
                    font_draw_text((&DAT_00599ac9), x, y);
                }
                y = (int)rowy;
                x = (int)(rowx + DAT_0080baf0 + DAT_0080baf4);
                font_draw_text(tb, x, y);
            }
            idx = (*(int *)((char *)&DAT_00810630 + view * 4));
            base = (char *)&DAT_00810638 + view * 0x140 + idx * 0x14;
            (*(unsigned int *)(base)) = *(unsigned int *)&rowx;
            (*(unsigned int *)(base + 4)) = *(unsigned int *)&rowy;
            (*(float *)(base + 8)) = rowx + DAT_0080baf0;
            rowy = rowy + DAT_0080bafc;
            (*(unsigned int *)(base + 0xc)) = *(unsigned int *)&rowy;
            (*(unsigned int *)(base + 0x10)) = ROWC(i, 0x14);
            (*(int *)((char *)&DAT_00810630 + view * 4)) = (*(int *)((char *)&DAT_00810630 + view * 4)) + 1;
        }
    }
    hud_draw_count_text(place, standing_get_ranked_count(), rect);
}

/* "num2" and "/num1" right-aligned in a rect (number of rows / place) */
/* 0x4d7650 */
void hud_draw_count_text(int num2, int num1, float *rect)
{
    char buf[64];
    int a, b;
    CC_F32 float w;

    font_set_scale(g_scale_b);
    sprintf(buf, (&DAT_00599ad7), num1);
    w = font_measure_text_width_b(buf);
    a = (int)(rect[3] - w - mm_b088 * DAT_00599adf);
    b = (int)rect[0];
    g_font_color = 0xff808080;
    font_draw_text(buf, a, b);
    sprintf(buf, (&DAT_00599adb), num2);
    font_set_scale(g_scale_title);
    a = (int)(a - font_measure_text_width_b(buf));
    b = (int)(b - mm_b08c * DAT_00599ae3);
    g_font_color = 0xffc0c0c0;
    font_draw_text(buf, a, b);
}

/* racer roster: header, one row per racer (name, status text, optional extra text); records the row
   rectangles at 0x810630.. for hud_handle_click when DAT_007c4be4 == 2 */
/* 0x4d7770 */
void hud_draw_roster_list(int view)
{
    unsigned int *st;
    float rect[4];
    CC_F32 float rx, ry;
    CC_F32 float rx1, rx2, rx3;
    unsigned int mode;
    int split, i, kind, idx;
    char *base, *rowb;
    char buf[24];

    st = hud_get_view_state(view);
    if (st[10] != 0) {
        mode = st[1];
        split = g_conntype == 1 ? 1 : 0;
        hud_get_rect(8, mode, (unsigned int *)rect);
        if (split == 1 && mm_b0b8 != 0)
            return;
        if (split == 1 && split == view) {
            rect[0] = rect[0] + (float)g_scr_h * DAT_00599aef;
            rect[2] = (float)g_scr_h * DAT_00599aef + rect[2];
        }
        hud_draw_panel_frame(rect[1], rect[0], rect[3] - rect[1], rect[2] - rect[0], 0x5f10063f, 1);
        font_set_scale(g_scale_b);
        g_font_color = 0xff084ac6;
        font_draw_text(text_get(0x112), (int)(mm_b088 * DAT_00599af3 + rect[1]), (int)rect[0]);
        font_set_scale(g_scale_msg);
        rx = mm_b088 * DAT_00599af3 + rect[1];
        ry = rect[0] + mm_b07c;
        if ((*(unsigned int *)&g_net_flag_7c4d40) != 0)
            rx1 = rx + DAT_0080bb00 + mm_b088;
        else
            rx1 = rx;
        rx2 = rx1 + DAT_0080baf0;
        rx3 = rx2 + DAT_0080bb08;
        (*(int *)((char *)&DAT_00810630 + view * 4)) = 0;
        for (i = 0; i < g_661a64; i++) {
            if ((*(char **)PSLOT_DATA((char *)NFS4_BLK(g_target_setup) + i * 4)) == 0)
                continue;
            if ((*(unsigned int *)&g_net_flag_7c4d40) != 0) {
                render_setstate(1, (*(unsigned int *)&g_tex_ui));
                DAT_005bbf7c = *(unsigned int *)&rx;
                DAT_005bbf80 = ry + mm_b08c * DAT_00599af7;
                DAT_005bbf8c = (*(unsigned int *)((char *)&DAT_008108d4 + i * 0x1c));
                DAT_005bbf9c = DAT_0080bb00 + rx;
                DAT_005bbfa0 = ry + mm_b08c * DAT_00599af7;
                DAT_005bbfac = (*(unsigned int *)((char *)&DAT_008108d4 + i * 0x1c));
                DAT_005bbfbc = DAT_0080bb00 + rx;
                DAT_005bbfc0 = ry + DAT_0080bb04 + mm_b08c * DAT_00599af7;
                DAT_005bbfcc = (*(unsigned int *)((char *)&DAT_008108d4 + i * 0x1c));
                DAT_005bbfdc = *(unsigned int *)&rx;
                DAT_005bbfe0 = DAT_0080bb04 + ry + mm_b08c * DAT_00599af7;
                DAT_005bbfec = (*(unsigned int *)((char *)&DAT_008108d4 + i * 0x1c));
                ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bbf7c, (void *)&DAT_005bbf9c, (void *)&DAT_005bbfbc, (void *)&DAT_005bbfdc);
            }
            rowb = (char *)&DAT_00810abc + view * 0x140 + i * 0x28;
            kind = (*(int *)(rowb));
            switch (kind) {
            case 4:
            case 5:
                g_font_color = 0xffc0c0c0;
                break;
            case 6:
            case 7:
                g_font_color = 0x9ffafa00;
                break;
            default:
                g_font_color = 0xff505050;
                break;
            }
            font_draw_text((*(char * *)PSLOT_DATA((char *)NFS4_BLK(g_target_setup) + i * 4)), (int)rx1, (int)ry);
            if (kind == 1)
                strcpy(buf, text_get(0x37a));
            else if (kind == 2)
                strcpy(buf, text_get(0x37b));
            else if ((*(int *)((char *)&g_target_unk + i * 4)) == 1)
                strcpy(buf, text_get(0x37c));
            else
                sprintf(buf, (&DAT_00599ae7), (*(int *)((char *)&g_target_unk + i * 4)), text_get(0x37d));
            font_draw_text(buf, (int)rx2, (int)ry);
            if (kind >= 4)
                font_draw_text(rowb + 4, (int)rx3, (int)ry);
            if (g_net == 2) {
                idx = (*(int *)((char *)&DAT_00810630 + view * 4));
                base = (char *)&DAT_00810638 + view * 0x140 + idx * 0x14;
                (*(unsigned int *)(base)) = *(unsigned int *)&rx;
                (*(unsigned int *)(base + 4)) = *(unsigned int *)&ry;
                (*(unsigned int *)(base + 8)) = *(unsigned int *)&rect[3];
                ry = ry + DAT_0080bafc;
                (*(unsigned int *)(base + 0xc)) = *(unsigned int *)&ry;
                (*(int *)(base + 0x10)) = *(int *)((*(char **)PSLOT_DATA(rowb + 0x24)) + 0x1e8);   /* the racer of the row (data block, R09b) */
                (*(int *)((char *)&DAT_00810630 + view * 4)) = (*(int *)((char *)&DAT_00810630 + view * 4)) + 1;
            } else {
                ry = ry + DAT_0080bafc;
            }
        }
    }
}

/* mouse click on one of the standings/roster rows recorded in 0x810630..: select that racer as the view target */
/* 0x4d7d40 */
void hud_handle_click(unsigned int view)
{
    int i, found, mx, my, row;
    char *base;
    Car *car;
    CC_F32 float xlo, xhi, ylo, yhi;

    if (g_cursor_timer != 0 && (g_mouse_evt & 0x100) != 0) {
        g_thrashed_cursor_type = 0;
        mx = g_sim_mouse_xx;
        my = g_sim_mouse_yy;
        found = -1;
        for (i = 0; i < (*(int *)((char *)&DAT_00810630 + view * 4)); i++) {
            base = (char *)&DAT_00810638 + view * 0x140 + i * 0x14;
            if (!((float)mx < (*(float *)(base))) && !((float)my < (*(float *)(base + 4))) && !((float)mx > (*(float *)(base + 8))) &&
                !((float)my > (*(float *)(base + 0xc)))) {
                found = i;
                break;
            }
        }
        if (found == -1)
            return;
        row = (*(int *)((char *)&DAT_00810648 + view * 0x140 + found * 0x14));
        car = g_car_ptrs_all[row];
        if ((car->flags & 1) != 0 && car->race_state == 3)
            return;
        car = g_car_ptrs_all[row];
        if ((car->flags & 1) != 0 && car->race_state == 4)
            return;
        if (g_net == 2 && g_ui_toggle != 0)
            return;
        xlo = (double)g_scr_w * DAT_00599afb;
        xhi = (double)g_scr_w * DAT_00599b03;
        ylo = (double)g_scr_h * DAT_00599b0b;
        yhi = (double)g_scr_h * DAT_00599b13;
        if (g_net < 2 || (float)mx < xlo || (float)mx > xhi || (float)my < ylo || !((float)my <= yhi)) {
            (*(int *)&g_mouse_evt) = 0;
            (*(int *)((char *)&g_local_slot2 + view * 4)) = (*(int *)((char *)&DAT_00810648 + view * 0x140 + found * 0x14));
            camera_set_target_car(view, (*(int *)((char *)&g_local_slot2 + view * 4)));
        }
    }
}

/* clip outcode of a vertex whose floats are examined as integers (original inlines this per vertex) */
static void hud_outcode(unsigned int *v)
{
    int code;

    if ((v[3] & 0x80000000) == 0 && (int)v[3] < g_clip_zmax) {
        code = 0;
        if ((v[1] & 0x80000000) == 0 && (int)v[1] >= g_oc_ymin) {
            if ((int)v[1] > g_oc_ymax)
                code = 4;
        } else {
            code = 8;
        }
        if ((v[0] & 0x80000000) == 0 && (int)v[0] >= g_oc_xmin) {
            if ((int)v[0] > g_oc_xmax)
                code |= 2;
        } else {
            code |= 1;
        }
    } else {
        code = 0x10;
    }
    *(unsigned char *)&v[5] = (unsigned char)code;
}

#define BITS(f) (*(unsigned int *)&(f))

/* target marker helpers: the 4 vertices of the marker quad live at 0x5bbffc (+0x20 each) */
static void tm_xy(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3)
{
    DAT_005bbffc = x0;
    DAT_005bc000 = y0;
    DAT_005bc01c = x1;
    DAT_005bc020 = y1;
    DAT_005bc03c = x2;
    DAT_005bc040 = y2;
    DAT_005bc05c = x3;
    DAT_005bc060 = y3;
}

static void tm_zw(unsigned int z, unsigned int w)
{
    int k;

    for (k = 0; k < 4; k++) {
        (*(unsigned int *)((char *)&DAT_005bc004 + k * 0x20)) = z;
        (*(unsigned int *)((char *)&DAT_005bc008 + k * 0x20)) = w;
    }
}

static void tm_draw(void)
{
    int k;

    for (k = 0; k < 4; k++)
        hud_outcode((unsigned int *)((char *)&DAT_005bbffc + k * 0x20));
    clip_draw_quad((unsigned int *)&DAT_005bbffc, (unsigned int *)&DAT_005bc01c,
                   (unsigned int *)&DAT_005bc03c, (unsigned int *)&DAT_005bc05c);
}

/* draws bracket marks around the screen position of the roster entry `slot` (a racer) when it is within
   300 units of the secondary camera car; `view` is a pointer to the camera/view block (+4 viewer index,
   +0x38 translation, +0x44 3x3 matrix) */
/* 0x4d8050 */
void hud_draw_target_marker(int *view, int slot, int clip_w)
{
    unsigned char *vw = (unsigned char *)view;
    char *car, *sec;
    int iv, k;
    float pa[3], pb[3];
    CC_F32 float t[3];
    CC_F32 float fw, fh, dist, f2, f6;
    CC_F32 float inv;
    CC_F32 float lx, ly;
    unsigned int lz, lw;
    float *m;
    unsigned int color;

    car = (*(char **)PSLOT_DATA((char *)NFS4_BLK(DAT_00810ae0) + *(int *)(vw + 4) * 0x140 + slot * 0x28));
    sec = (char *)camera_get_secondary_car(*(unsigned int *)(vw + 4));
    for (k = 0; k < 3; k++) {
        ((unsigned int *)pa)[k] = ((unsigned int *)(car + 8))[k];
        ((unsigned int *)pb)[k] = ((unsigned int *)(sec + 8))[k];
    }
    fw = (float)clip_w * DAT_00599b1b * DAT_00599b1f;
    fh = (float)clip_w * DAT_00599b23 * DAT_00599b1f;
    dist = vmath_vec3_distance(pa, pb);
    iv = (int)((DAT_00599b2b - dist) * DAT_00599b33 * DAT_00599b3b);
    f2 = (DAT_00599b2b - dist) * DAT_00599b3b * fh;
    f6 = (float)clip_w * DAT_00599b43 * DAT_00599b1f + f2;
    if (dist > DAT_00599b2b)
        return;

    m = (float *)(vw + 0x44);
    t[0] = pa[0] * m[0] + pa[1] * m[3] + pa[2] * m[6];
    t[1] = pa[0] * m[1] + pa[1] * m[4] + pa[2] * m[7];
    t[2] = pa[0] * m[2] + pa[1] * m[5] + pa[2] * m[8];
    t[0] = *(float *)(vw + 0x38) + t[0];
    t[1] = *(float *)(vw + 0x3c) + t[1];
    t[2] = *(float *)(vw + 0x40) + t[2];
    if ((*(unsigned int *)&t[2] & 0x7fffffff) == 0)
        *(unsigned int *)&t[2] = 0x37800080;
    inv = 1.0f / t[2];
    lx = g_proj_ox + g_lens_x * inv * t[0];
    ly = g_proj_oy + g_lens_y * inv * t[1];
    lz = *(unsigned int *)&t[2];
    lw = *(unsigned int *)&inv;
    render_setstate(1, 0);
    screen_set_clip_from_rect(&DAT_00853a10);

    /* six bracket quads in the fixed size */
    tm_xy(lx - fw, ly - fh, lx - fw * DAT_00599b4b, ly - fh, lx - DAT_00599b4b * fw, ly - fw,
          lx - fw, ly - fw);
    tm_zw(lz, lw);
    tm_draw();
    tm_xy(fw * DAT_00599b4b + lx, ly - fh, lx + fw, ly - fh, lx + fw, ly - fw,
          DAT_00599b4b * fw + lx, ly - fw);
    tm_zw(lz, lw);
    tm_draw();
    tm_xy(lx + fh, ly - fh, lx + fw, ly - fh, lx + fw, ly + fh, lx + fh, ly + fh);
    tm_draw();
    tm_xy(lx - fw * DAT_00599b4b, ly + fh, lx - DAT_00599b4b * fw, ly + fw, lx - fw, ly + fw,
          lx - fw, ly + fh);
    tm_draw();
    tm_xy(lx + fw, ly + fh, lx + fw, ly + fw, fw * DAT_00599b4b + lx, ly + fw,
          DAT_00599b4b * fw + lx, ly + fh);
    tm_draw();
    tm_xy(lx - fh, ly + fh, lx - fw, ly + fh, lx - fw, ly - fh, lx - fh, ly - fh);
    tm_draw();

    /* four brackets scaled by the distance (flash off the last frames when very near) */
    if (iv < 200 || ((*(unsigned int *)&g_frame_tick) & 0x10) == 0) {
        color = (unsigned int)iv << 16 | 0xff000000u | (0xff - iv) * 0x100 | (0xffu - iv);
        DAT_005bc06c = color;
        DAT_005bc04c = color;
        DAT_005bc02c = color;
        DAT_005bc00c = color;
        tm_xy(lx - f2, ly - f2, lx + f2, ly - f2, lx + f2, ly - f6, lx - f2, ly - f6);
        tm_zw(lz, lw);
        tm_draw();
        tm_xy(lx + f2, ly - f2, lx + f6, ly - f2, lx + f6, ly + f2, lx + f2, ly + f2);
        tm_draw();
        tm_xy(lx + f2, ly + f2, lx + f2, ly + f6, lx - f2, ly + f6, lx - f2, ly + f2);
        tm_draw();
        tm_xy(lx - f2, ly + f2, lx - f6, ly + f2, lx - f6, ly - f2, lx - f2, ly - f2);
        tm_draw();
    }
    screen_set_clip_from_rect(&g_screen_rect);
}

/* smooth the left/right road-edge distances of all track nodes (4 passes of a 3-point average) */
/* 0x4d9b90 */
void hud_smooth_track_points(void)
{
    int i, pass, n, prev, nxt;
    float *a = &DAT_0080bb30;
    float *b = &DAT_0080e0b0;

    n = g_track_node_count;
    for (i = 0; i < n; i++) {
        a[i] = g_track_nodes[i].left_edge;
        b[i] = g_track_nodes[i].right_edge;
    }
    for (pass = 0; pass < 4; pass++) {
        prev = n - 1;
        for (i = 0; i < n; i++) {
            nxt = i + 1;
            if (nxt >= n)
                nxt = nxt - n;
            a[i] = a[prev] + a[i];
            a[i] = a[nxt] + a[i];
            a[i] = a[i] * DAT_00599b53;
            b[i] = b[prev] + b[i];
            b[i] = b[nxt] + b[i];
            b[i] = DAT_00599b53 * b[i];
            prev = i;
        }
    }
}

/* minimap of the track around `racer` with the position of `target`: framed panel (element 0xe),
   road-edge polyline of the nodes within range (shape_c lines) and rotated car boxes (shape_a quads) */
/* 0x4d9cf0 */
void hud_draw_track_map(int view, Car *racer, Car *target, unsigned int color)
{
    CC_F32 float dir, x0, y0, W, H, fp, td0, td1, l0, l2, r, s0, scale;
    CC_F32 float hw, hh;
    CC_F32 float sn, cs, ang, ang_t, cx, cy;
    CC_F32 float ax, ay, bx, by, pax, pay, pbx, pby;
    float rect[4], v[3], right[3], vpos[3];
    unsigned int *st;
    int clip_x, clip_y, clip_w, clip_h, split, node, step, i, first;
    unsigned char *tn;
    CC_F32 float e0, e1, e2;
    CC_F32 double t;

    dir = g_mirror == 0 ? 1.0f : -1.0f;
    st = hud_get_view_state(view);
    screen_get_clip_rect(&clip_x, &clip_y, &clip_w, &clip_h);
    split = g_conntype == 1 ? 1 : 0;
    hud_get_rect(0xe, st[1], (unsigned int *)rect);
    x0 = rect[1];
    y0 = rect[0];
    H = rect[2] - rect[0];
    W = rect[3] - rect[1];
    if (split == 1 && split == view)
        y0 = (float)g_scr_h * DAT_00599b57 + y0;
    fp = mm_b080 * DAT_00599b5b;
    if (mm_b0b8 == 0)
        hud_draw_panel_frame(x0 - mm_b088, y0 - mm_b080, mm_b088 * DAT_00599b5b + W, H + fp, 0, 0);
    else
        hud_draw_panel_frame(x0, y0 - mm_b080, W, H + fp, 0, 0);
    v[0] = *(float *)((char *)target + 8) - *(float *)((char *)racer + 8);
    v[1] = *(float *)((char *)target + 0xc) - *(float *)((char *)racer + 0xc);
    v[2] = *(float *)((char *)target + 0x10) - *(float *)((char *)racer + 0x10);
    td0 = vec3_dot((float *)((char *)racer + 0x148), v);
    td1 = vec3_dot((float *)((char *)racer + 0x160), v);
    if (fabs(td0) > DAT_00599b63 || fabs(td1) > DAT_00599b63)
        return;

    r = math_fpass(td0 * td0 + td1 * td1);
    t = r * DAT_00599b5b * DAT_00599b6b;
    s0 = 1.0 - (t < 1.0 ? t : 1.0);
    t = DAT_00599b73 * s0;
    scale = t < 1.0 ? 1.0 : (t > DAT_00599b73 ? (double)DAT_00599b73 : t);

    hud_draw_map_shape_a(x0, y0, x0 + W, y0, x0 + W, y0 + H, x0, y0 + H, 1, color);
    screen_set_clip_rect((int)x0, (int)y0, (int)W, (int)H);
    render_setstate(0x68, 1);
    hud_draw_map_shape_b(x0, y0, x0 + W, y0, DAT_00599b57 * W + x0, H * DAT_00599b57 + y0, 1, 0x2f007f00);

    node = *(int *)((char *)racer + 0xf8) - 200;
    if (node < 0)
        node = node + g_track_node_count;
    step = (cc_fistp(DAT_00599b73) + 1) - cc_fistp(scale);
    first = 1;
    ax = ay = bx = by = pax = pay = pbx = pby = 0.0f;
    for (i = -500; i < 500; i += step) {
        pax = ax;
        pay = ay;
        pbx = bx;
        pby = by;
        tn = (unsigned char *)g_track_nodes + node * 0x54;
        vpos[0] = ((float *)tn)[0];
        vpos[1] = ((float *)tn)[1];
        vpos[2] = ((float *)tn)[2];
        if (vmath_vec3_distance(vpos, (float *)((char *)racer + 8)) <= DAT_00599b7b) {
            right[0] = *(float *)(tn + 0x24);
            right[1] = *(float *)(tn + 0x28);
            right[2] = *(float *)(tn + 0x2c);
            e0 = (*(float *)((char *)&DAT_0080bb30 + node * 4));
            e1 = (*(float *)((char *)&DAT_0080e0b0 + node * 4));
            /* right-edge point */
            v[0] = right[0] * (e1 + DAT_00599b83);
            v[1] = right[1] * (e1 + DAT_00599b83);
            v[2] = right[2] * (e1 + DAT_00599b83);
            v[0] = vpos[0] + v[0];
            v[1] = vpos[1] + v[1];
            v[2] = vpos[2] + v[2];
            v[0] = v[0] - *(float *)((char *)racer + 8);
            v[1] = v[1] - *(float *)((char *)racer + 0xc);
            v[2] = v[2] - *(float *)((char *)racer + 0x10);
            l0 = vec3_dot(v, (float *)((char *)racer + 0x148));
            e2 = vec3_dot(v, (float *)((char *)racer + 0x154));
            l2 = vec3_dot(v, (float *)((char *)racer + 0x160));
            ax = l0 * scale * W * DAT_00599b8b * dir * DAT_00599b6b + (W * DAT_00599b57 + x0);
            ay = -l2 * scale * H * DAT_00599b8b * DAT_00599b6b + (H * DAT_00599b57 + y0);
            if (!first)
                hud_draw_map_shape_c(pax, pay, ax, ay, 0x8f00ff00);
            /* left-edge point */
            v[0] = right[0] * -(e0 + DAT_00599b83);
            v[1] = right[1] * -(e0 + DAT_00599b83);
            v[2] = right[2] * -(e0 + DAT_00599b83);
            v[0] = vpos[0] + v[0];
            v[1] = vpos[1] + v[1];
            v[2] = vpos[2] + v[2];
            v[0] = v[0] - *(float *)((char *)racer + 8);
            v[1] = v[1] - *(float *)((char *)racer + 0xc);
            v[2] = v[2] - *(float *)((char *)racer + 0x10);
            l0 = vec3_dot(v, (float *)((char *)racer + 0x148));
            e2 = vec3_dot(v, (float *)((char *)racer + 0x154));
            l2 = vec3_dot(v, (float *)((char *)racer + 0x160));
            bx = l0 * scale * W * DAT_00599b8b * dir * DAT_00599b6b + (W * DAT_00599b57 + x0);
            by = -l2 * scale * H * DAT_00599b8b * DAT_00599b6b + (H * DAT_00599b57 + y0);
            if (!first)
                hud_draw_map_shape_c(pbx, pby, bx, by, 0x8f00ff00);
            first = 0;
            node = node + step;
            if (step < 0) {
                if (node < 0)
                    node = node + g_track_node_count;
            } else if (node >= g_track_node_count) {
                node = node - g_track_node_count;
            }
        } else {
            first = 1;
            node = node + 1;
            if (node >= g_track_node_count)
                node = node - g_track_node_count;
        }
    }
    (void)e2;

    /* target marker: rotated box at the position of the target relative to the racer */
    cx = td0 * scale * W * DAT_00599b8b * dir * DAT_00599b6b + (W * DAT_00599b57 + x0);
    cy = -td1 * scale * H * DAT_00599b8b * DAT_00599b6b + (H * DAT_00599b57 + y0);
    hw = (double)*(float *)((char *)target + 0x90) * DAT_00599b8b * clip_w * DAT_00599b93 * scale;
    hh = DAT_00599b8b * *(float *)((char *)target + 0x98) * clip_h * DAT_00599b9b * scale;
    if (*(int *)&hw < 0x3f000000)
        hw = 0.5f;
    if (*(int *)&hh < 0x3f000000)
        hh = 0.5f;
    ang_t = math_atan2(dir * *(float *)((char *)target + 0x160), *(float *)((char *)target + 0x168));
    ang = (double)ang_t - math_atan2(dir * *(float *)((char *)racer + 0x160), *(float *)((char *)racer + 0x168));
    sn = sin_rev(ang);
    cs = cos_rev(ang);
    {
        CC_F32 float qx[4], qy[4];
        qx[0] = -hw * cs + cx - -hh * sn;
        qy[0] = -hw * sn + cy + -hh * cs;
        qx[1] = hw * cs + cx - -hh * sn;
        qy[1] = hw * sn + cy + -hh * cs;
        qx[2] = hw * cs + cx - hh * sn;
        qy[2] = hw * sn + cy + hh * cs;
        qx[3] = -hw * cs + cx - hh * sn;
        qy[3] = -hw * sn + cy + hh * cs;
        hud_draw_map_shape_a(qx[0], qy[0], qx[1], qy[1], qx[2], qy[2], qx[3], qy[3], 1, 0x8f00ff00);
    }

    /* the racer's own box, axis aligned at the map centre */
    cx = DAT_00599b57 * W + x0;
    cy = DAT_00599b57 * H + y0;
    hw = DAT_00599b8b * *(float *)((char *)racer + 0x90) * clip_w * DAT_00599b93 * scale;
    hh = DAT_00599b8b * *(float *)((char *)racer + 0x98) * clip_h * DAT_00599b9b * scale;
    if (*(int *)&hw < 0x3f000000)
        hw = 0.5f;
    if (*(int *)&hh < 0x3f000000)
        hh = 0.5f;
    hud_draw_map_shape_a(cx - hw, cy - hh, cx + hw, cy - hh, cx + hw, cy + hh, cx - hw, cy + hh, 1, 0x8f00ff00);
    screen_set_clip_rect(clip_x, clip_y, clip_w, clip_h);
    render_setstate(0x68, 0);
}

/* quad (or its 4 outline lines) with the given corner coordinates, drawn through the clipper */
/* 0x4da810 */
void hud_draw_map_shape_a(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                          int filled, unsigned int color)
{
    unsigned int *v0 = (unsigned int *)&DAT_005bc07c;
    unsigned int *v1 = (unsigned int *)&DAT_005bc09c;
    unsigned int *v2 = (unsigned int *)&DAT_005bc0bc;
    unsigned int *v3 = (unsigned int *)&DAT_005bc0dc;

    v0[0] = BITS(x0);
    v0[1] = BITS(y0);
    v0[4] = color;
    v1[0] = BITS(x1);
    v1[1] = BITS(y1);
    v1[4] = color;
    v2[0] = BITS(x2);
    v2[1] = BITS(y2);
    v2[4] = color;
    v3[0] = BITS(x3);
    v3[1] = BITS(y3);
    v3[4] = color;
    hud_outcode(v0);
    hud_outcode(v1);
    hud_outcode(v2);
    hud_outcode(v3);
    if (filled == 0) {
        render_setstate(1, 0);
        clip_draw_line((float *)v0, v1);
        clip_draw_line((float *)v1, v2);
        clip_draw_line((float *)v2, v3);
        clip_draw_line((float *)v3, v0);
    } else {
        render_setstate(1, 0);
        clip_draw_quad(v0, v1, v2, v3);
    }
}

/* triangle (or its 3 outline lines) from template vertices at 0x5bc4fc */
/* 0x4daae0 */
void hud_draw_map_shape_b(float x0, float y0, float x1, float y1, float x2, float y2, int filled,
                          unsigned int color)
{
    unsigned int v[24];

    memcpy(v, (void *)&DAT_005bc4fc, sizeof(v));
    v[0] = BITS(x0);
    v[1] = BITS(y0);
    v[4] = color;
    v[8] = BITS(x1);
    v[9] = BITS(y1);
    v[12] = color;
    v[16] = BITS(x2);
    v[17] = BITS(y2);
    v[20] = color;
    hud_outcode(v);
    hud_outcode(v + 8);
    hud_outcode(v + 16);
    render_setstate(1, 0);
    if (filled != 0) {
        clip_draw_tri(v, (v + 8), (v + 16));
    } else {
        clip_draw_line((float *)v, v + 8);
        clip_draw_line((float *)(v + 8), v + 16);
        clip_draw_line((float *)(v + 16), v);
    }
}

/* single line from template vertices at 0x5bc55c */
/* 0x4dace0 */
void hud_draw_map_shape_c(float x0, float y0, float x1, float y1, unsigned int color)
{
    unsigned int v[24];

    memcpy(v, (void *)&DAT_005bc55c, sizeof(v));
    v[0] = BITS(x0);
    v[1] = BITS(y0);
    v[4] = color;
    v[8] = BITS(x1);
    v[9] = BITS(y1);
    v[12] = color;
    hud_outcode(v);
    hud_outcode(v + 8);
    render_setstate(1, 0);
    clip_draw_line((float *)v, v + 8);
}

/* one bar cell: quad of width A*K9ba7 starting at x, drawn from the vertex block at address pa */
static void hud_pursuit_cell(float *pa, float x, float y, float hh)
{
    float *p = pa;

    *(unsigned int *)&p[0] = *(unsigned int *)&x;
    *(unsigned int *)&p[1] = *(unsigned int *)&y;
    p[8] = mm_b088 * DAT_00599ba7 + p[0];
    *(unsigned int *)&p[9] = *(unsigned int *)&y;
    p[0x10] = p[8];
    p[0x11] = y + hh;
    p[0x18] = p[0];
    p[0x19] = p[0x11];
    ((thr_draw4_t)p_THRASH_drawquad)(p, p + 8, p + 0x10, p + 0x18);
}

/* pursuit/chase meter: frame cells along the top of element 4, `racer` of 8 cells lit */
/* 0x4dae30 */
void hud_draw_pursuit_bar(int view, int racer)
{
    unsigned int *st;
    float rect[4];
    CC_F32 float fc, hh;
    CC_F32 float x, y0, prev;
    int split, i;
    float *p;

    st = hud_get_view_state(view);
    split = g_conntype == 1 ? 1 : 0;
    hud_get_rect(4, st[1], (unsigned int *)rect);
    fc = mm_b088 * DAT_00599ba3;
    hh = mm_b08c * DAT_00599ba7;
    x = (rect[3] - rect[1]) * DAT_00599bab + rect[1] - fc * DAT_00599bab;
    if (st[6] != 0)
        y0 = mm_b08c * DAT_00599baf + rect[2];
    else
        y0 = mm_b08c * DAT_00599bb3;
    if (split == 1 && split == view)
        y0 = (float)g_scr_h * DAT_00599bab + y0;
    render_setstate(1, (*(unsigned int *)&g_tex_ui));
    DAT_005bc0fc = *(unsigned int *)&x;
    DAT_005bc100 = *(unsigned int *)&y0;
    DAT_005bc11c = mm_b088 * DAT_00599bb7 + x;
    DAT_005bc120 = *(unsigned int *)&y0;
    DAT_005bc13c = (*(unsigned int *)&DAT_005bc11c);
    DAT_005bc140 = y0 + hh;
    DAT_005bc15c = DAT_005bc0fc;
    DAT_005bc160 = (*(unsigned int *)&DAT_005bc140);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bc0fc, (void *)&DAT_005bc11c, (void *)&DAT_005bc13c, (void *)&DAT_005bc15c);

    hud_pursuit_cell((*(int *)&DAT_005ace20) != 0 ? (float *)&DAT_005bc17c : (float *)&DAT_005bc1fc, DAT_005bc11c, y0, hh);
    p = (*(int *)&DAT_005ace20) != 0 ? (float *)&DAT_005bc17c : (float *)&DAT_005bc1fc;

    DAT_005bc27c = *(unsigned int *)&p[8];
    DAT_005bc29c = mm_b088 * DAT_00599bbb + (*(float *)&DAT_005bc27c);
    DAT_005bc280 = *(unsigned int *)&y0;
    DAT_005bc2a0 = *(unsigned int *)&y0;
    DAT_005bc2c0 = y0 + hh;
    DAT_005bc2bc = (*(unsigned int *)&DAT_005bc29c);
    DAT_005bc2dc = DAT_005bc27c;
    DAT_005bc2e0 = (*(unsigned int *)&DAT_005bc2c0);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bc27c, (void *)&DAT_005bc29c, (void *)&DAT_005bc2bc, (void *)&DAT_005bc2dc);

    DAT_005bc47c = (*(float *)&DAT_005bc27c) + mm_b088 * DAT_00599bbf;
    DAT_005bc480 = mm_b08c * DAT_00599baf + y0;
    DAT_005bc49c = DAT_005bc47c + mm_b088 * DAT_00599bc3;
    DAT_005bc4c0 = DAT_005bc480 + mm_b08c * DAT_00599bb7;
    DAT_005bc4a0 = (*(unsigned int *)&DAT_005bc480);
    DAT_005bc4bc = (*(unsigned int *)&DAT_005bc49c);
    DAT_005bc4dc = (*(unsigned int *)&DAT_005bc47c);
    DAT_005bc4e0 = (*(unsigned int *)&DAT_005bc4c0);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bc47c, (void *)&DAT_005bc49c, (void *)&DAT_005bc4bc, (void *)&DAT_005bc4dc);

    prev = DAT_005bc29c;
    for (i = 0; i < 8; i++) {
        float *pa = i < racer * 2 ? (float *)&DAT_005bc2fc : (float *)&DAT_005bc37c;
        hud_pursuit_cell(pa, prev, y0, hh);
        prev = pa[8];
    }
    DAT_005bc3fc = *(unsigned int *)&prev;
    DAT_005bc400 = *(unsigned int *)&y0;
    DAT_005bc41c = mm_b088 * DAT_00599bb7 + prev;
    DAT_005bc420 = *(unsigned int *)&y0;
    DAT_005bc440 = y0 + hh;
    DAT_005bc45c = DAT_005bc3fc;
    DAT_005bc43c = (*(unsigned int *)&DAT_005bc41c);
    DAT_005bc460 = (*(unsigned int *)&DAT_005bc440);
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bc3fc, (void *)&DAT_005bc41c, (void *)&DAT_005bc43c, (void *)&DAT_005bc45c);
}

/* one menu button quad from the table at 0x5bc674 (0x30 bytes per button: corner factors + uv) */
/* 0x4db280 */
void hud_draw_menu_button(float x0, float x1, float y0, float y1, int idx, int selected, int disabled)
{
    float *e = (float *)((char *)&DAT_005bc674 + idx * 0x30);
    CC_F32 float dw, dh;
    unsigned int color;
    struct { float x, y; unsigned int z, w, color, spec; unsigned int u, v; } vt[4];

    dw = x1 - x0;
    dh = y1 - y0;
    color = selected == 0 ? 0xff797c93 : 0xffdcdb58;
    if (disabled != 0)
        color = 0xff666666;
    vt[0].x = e[0] * dw + x0;
    vt[0].y = e[1] * dh + y0;
    vt[0].u = ((unsigned int *)e)[4];
    vt[0].v = ((unsigned int *)e)[5];
    vt[0].color = color;
    vt[0].spec = 0;
    vt[0].z = 0x37800080;
    vt[0].w = 0x3f7fff00;
    vt[1].x = e[2] * dw + vt[0].x;
    vt[1].y = vt[0].y;
    vt[1].u = ((unsigned int *)e)[6];
    vt[1].v = ((unsigned int *)e)[7];
    vt[1].color = color;
    vt[1].spec = 0;
    vt[1].z = 0x37800080;
    vt[1].w = 0x3f7fff00;
    vt[2].x = vt[1].x;
    vt[2].y = e[3] * dh + vt[0].y;
    vt[2].u = ((unsigned int *)e)[8];
    vt[2].v = ((unsigned int *)e)[9];
    vt[2].color = color;
    vt[2].spec = 0;
    vt[2].z = 0x37800080;
    vt[2].w = 0x3f7fff00;
    vt[3].x = vt[0].x;
    vt[3].y = e[3] * dh + vt[0].y;
    vt[3].u = ((unsigned int *)e)[10];
    vt[3].v = ((unsigned int *)e)[11];
    vt[3].color = color;
    vt[3].spec = 0;
    vt[3].z = 0x37800080;
    vt[3].w = 0x3f7fff00;
    ((thr_draw4_t)p_THRASH_drawquad)(&vt[0], &vt[1], &vt[2], &vt[3]);
}

static float *hud_button_table(int idx)
{
    switch (idx) {
    case 0: return (float *)&DAT_005bc674;
    case 1: return (float *)&DAT_005bc6a4;
    case 2: return (float *)&DAT_005bc704;
    case 3: return (float *)&DAT_005bc734;
    case 4: return (float *)&DAT_005bc764;
    }
    return 0;
}

/* move the mouse pointer to the centre of menu button idx */
/* 0x4db430 */
void hud_set_mouse_to_button(int idx)
{
    CC_F32 float x0, x1, y0, y1, w, h, px, py;
    float *e;

    x0 = (double)g_scr_w * DAT_00599bc7;
    x1 = (double)g_scr_w * DAT_00599bcf;
    y0 = (double)g_scr_h * DAT_00599bd7;
    y1 = (double)g_scr_h * DAT_00599bdf;
    w = x1 - x0;
    h = y1 - y0;
    e = hud_button_table(idx);
    if (e != 0) {
        px = e[2] * w * DAT_00599be7 + (e[0] * w + x0);
        py = DAT_00599be7 * h + y0;
        mouse_set_position(0, cc_fistp(px), cc_fistp(py));
    }
}

/* which menu button (0..4) is under mouse (mx,my); returns 1 and stores the index when one is */
/* 0x4db530 */
int hud_hit_test_button(int *out_idx, int mx, int my)
{
    CC_F32 float x0, x1, y0, y1, w;
    float *e;
    int i;

    x0 = (double)g_scr_w * DAT_00599bef;
    x1 = (double)g_scr_w * DAT_00599bf7;
    y0 = (double)g_scr_h * DAT_00599bff;
    y1 = (double)g_scr_h * DAT_00599c07;
    w = x1 - x0;
    for (i = 0; i < 5; i++) {
        e = hud_button_table(i);
        if (e != 0 && (double)mx > (double)e[0] * w + x0 && (double)mx < (double)e[0] * w + x0 + (double)e[2] * w &&
            (double)my > y0 && (double)my < y1) {
            *out_idx = i;
            return 1;
        }
    }
    return 0;
}

/* empty */
/* 0x4db670 */
void hud_noop(void)
{
}

/* backing panel, 4 buttons (idx 0, 2|3, 4, 5) and the two captions of the replay/pause menu */
/* 0x4db680 */
void hud_draw_menu_buttons(void)
{
    CC_F32 float x0, x1, y0, y1, w, h, c_w, b_w, px, py;
    int sel, x, y;
    char *text, *tab;
    float *e;

    x0 = (double)g_scr_w * DAT_00599c37;
    x1 = (double)g_scr_w * DAT_00599c3f;
    y0 = (double)g_scr_h * DAT_00599c47;
    y1 = (double)g_scr_h * DAT_00599c4f;
    w = x1 - x0;
    h = y1 - y0;
    sel = g_ui_sel;
    if (((*(unsigned int *)&g_render_flags) & 1) != 0) {
        DAT_005bc624 = 0xff3e3058;
        DAT_005bc644 = 0xff3e3058;
        DAT_005bc664 = 0xff3e3058;
        DAT_005bc604 = 0xff3e3058;
    }
    render_setstate(1, 0);
    DAT_005bc5f4 = x0;
    DAT_005bc5f8 = y0;
    DAT_005bc614 = x0 + w;
    DAT_005bc618 = y0;
    DAT_005bc634 = x0 + w;
    DAT_005bc638 = y0 + h;
    DAT_005bc654 = x0;
    DAT_005bc658 = y0 + h;
    ((thr_draw4_t)p_THRASH_drawquad)((void *)&DAT_005bc5f4, (void *)&DAT_005bc614, (void *)&DAT_005bc634, (void *)&DAT_005bc654);
    render_setstate(1, (*(unsigned int *)&g_tex_ui));
    hud_draw_menu_button(x0, x1, y0, y1, 0, sel == 0, replay_camera_allowed() == 0);
    hud_draw_menu_button(x0, x1, y0, y1, g_ui_toggle == 0 ? 3 : 2, sel == 2, replay_camera_allowed() == 0);
    hud_draw_menu_button(x0, x1, y0, y1, 4, sel == 3, replay_camera_allowed() == 0);
    hud_draw_menu_button(x0, x1, y0, y1, 5, sel == 4, replay_camera_allowed() == 0);

    font_set_scale(g_scale_b);
    text = (&DAT_005bc5cc)[g_ui_cam];
    e = (float *)&DAT_005bc674;
    c_w = font_measure_text_width_c((&DAT_00599c2f));
    b_w = font_measure_text_width_b((&DAT_00599c31));
    px = e[2] * w * DAT_00599c57 + (e[0] * w + x0);
    py = h * DAT_00599c5f + y0;
    g_font_color = replay_camera_allowed() ? 0xff797c93 : 0xff666666;
    y = (int)(py - c_w * DAT_00599c5f);
    x = (int)(px - b_w * DAT_00599c5f);
    font_draw_text(text, x, y);

    font_set_scale(g_scale_a);
    text = (&DAT_005bc5bc)[g_playback_speed];
    tab = (char *)&DAT_005bc6a4;
    e = (float *)tab;
    c_w = font_measure_text_width_c(DAT_005bc5bc);
    b_w = font_measure_text_width_b(text);
    px = e[0] * w + x0 + e[2] * w;
    py = h * DAT_00599c5f + y0;
    g_font_color = sel == 1 ? 0xffdcdb58 : 0xff797c93;
    y = (int)(py - c_w * DAT_00599c5f);
    x = (int)(px - b_w);
    font_draw_text(text, x, y);
    font_flush_queued_text();
}
