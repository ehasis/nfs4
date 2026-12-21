/* seg108: HUD clipping against a per-slot rectangle (hudclip_*): line clip, rect setup, clipped textured quad. */
#include "nfs4.h"


typedef void (__stdcall *drawquad_fn)(void *, void *, void *, void *);

/* clips the line pt/line against rect; returns &g_clip_t (result) unless nothing is visible and 'force' is set (then NULL);
   edge_flags gets bit 1/2/4/8 for the rect edge hit */
/* 0x4d0ef0 */
float *hudclip_line_to_rect(float *pt, float *line, float *rect, int force, unsigned char *edge_flags)
{
    int ok = 1;
    CC_F32 float da, db, dc;
    CC_F32 float dx, slope;
    CC_F32 float intercept;

    da = pt[0] - rect[1];
    db = rect[3] - pt[0];
    dc = pt[1] - rect[0];
    dx = line[0] - line[2];
    if (*(unsigned int *)&dx & 0x7fffffff)
        slope = (line[1] - line[3]) / dx;
    else
        slope = 0.0f;
    intercept = line[3] - slope * line[2];

    if (0.0f > da) {
        g_clip_c = slope * rect[1] + intercept;
        if (g_clip_c >= rect[0]) goto L5;
        g_clip_t_u = (rect[0] - intercept) / slope;
        if (!(g_clip_t_u >= rect[1])) goto L4;
        if (g_clip_t_u > rect[3]) goto L4;
L3:
        (*(unsigned int *)&g_clip_c) = *(unsigned int *)&rect[0];
        *edge_flags |= 1;
        goto L24;
L4:
        ok = 0;
        goto L24;
L5:
        if (!(g_clip_c > rect[2])) goto L7;
        g_clip_t_u = (rect[2] - intercept) / slope;
        if (!(g_clip_t_u >= rect[1])) goto L6;
        if (!(g_clip_t_u > rect[3])) goto L19;
L6:
        ok = 0;
        goto L24;
L7:
        (*(unsigned int *)&g_clip_t_u) = *(unsigned int *)&rect[1];
        *edge_flags |= 4;
        goto L24;
    }
    if (0.0f > db) {
        g_clip_c = slope * rect[3] + intercept;
        if (g_clip_c >= rect[0]) goto L10;
        g_clip_t_u = (rect[0] - intercept) / slope;
        if (!(g_clip_t_u >= rect[1])) goto L9;
        if (!(g_clip_t_u > rect[3])) goto L3;
L9:
        ok = 0;
        goto L24;
L10:
        if (!(g_clip_c > rect[2])) goto L12;
        g_clip_t_u = (rect[2] - intercept) / slope;
        if (!(g_clip_t_u >= rect[1])) goto L11;
        if (!(g_clip_t_u > rect[3])) goto L19;
L11:
        ok = 0;
        goto L24;
L12:
        (*(unsigned int *)&g_clip_t_u) = *(unsigned int *)&rect[3];
        *edge_flags |= 8;
        goto L24;
    }
    if (0.0f > dc) {
        if ((*(unsigned int *)&slope & 0x7fffffff) == 0) {
            (*(unsigned int *)&g_clip_t_u) = *(unsigned int *)&line[0];
            (*(unsigned int *)&g_clip_c) = *(unsigned int *)&rect[0];
            goto L17;
        }
        (*(unsigned int *)&g_clip_c) = *(unsigned int *)&rect[0];
        g_clip_t_u = (rect[0] - intercept) / slope;
        if (!(g_clip_t_u >= rect[1]) || g_clip_t_u > rect[3])
            ok = 0;
        else
            ok = 1;
        if (!ok) goto L24;
L17:
        *edge_flags |= 1;
        goto L24;
    }
    if ((*(unsigned int *)&slope & 0x7fffffff) == 0) {
        (*(unsigned int *)&g_clip_t_u) = *(unsigned int *)&line[0];
        goto L19;
    }
    (*(unsigned int *)&g_clip_c) = *(unsigned int *)&rect[2];
    g_clip_t_u = (rect[2] - intercept) / slope;
    if (!(g_clip_t_u >= rect[1]) || g_clip_t_u > rect[3])
        ok = 0;
    else
        ok = 1;
    if (!ok) goto L24;
    goto L23;
L19:
    (*(unsigned int *)&g_clip_c) = *(unsigned int *)&rect[2];
L23:
    *edge_flags |= 2;
L24:
    if (ok || !force)
        return &g_clip_t_u;
    return 0;
}

/* stores the rect pointer for the slot; an edge equal to the screen height/width is pulled in by one pixel */
/* 0x4d1240 */
void hudclip_set_rect(int slot, float *rect)
{
    (&g_rects)[slot] = rect;
    if ((double)g_scr_w == (double)(&g_rects)[slot][3])
        (&g_rects)[slot][3] = (float)(g_scr_w - 1);
    if ((double)g_scr_h == (double)(&g_rects)[slot][2])
        (&g_rects)[slot][2] = (float)(g_scr_h - 1);
}

/* clips the quad (x0,y0)-(x1,y1) and its UVs to the slot rect and draws it; returns 1 if fully clipped away */
/* 0x4d12c0 */
int hudclip_draw_textured_quad(int slot, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, unsigned int color, int alt_tex)
{
    int clipped = 1;
    CC_F32 float a0, a1, b0, b1, du, dv, dy, dx;
    float *rect = (&g_rects)[slot];
    float *q;

    a0 = (x0 > rect[0]) ? x0 : rect[0];
    a1 = (rect[2] + g_k_edge > x1) ? x1 : rect[2] + g_k_edge;
    b0 = (y0 > rect[1]) ? y0 : rect[1];
    b1 = (rect[3] + g_k_edge > y1) ? y1 : rect[3] + g_k_edge;
    if (!(a0 >= a1) && !(b0 >= b1)) {
        dv = v1 - v0;
        du = u1 - u0;
        dy = y1 - y0;
        dx = x1 - x0;
        u0 = (a0 - x0) * du / dx + u0;
        u1 = (a1 - x1) * du / dx + u1;
        v0 = (b0 - y0) * dv / dy + v0;
        v1 = (b1 - y1) * dv / dy + v1;
        clipped = 0;
        q = (&DAT_005ba5d4);
        ((unsigned int *)q)[4] = color;
        q[0] = b0; q[1] = a0; q[6] = v0; q[7] = u0;
        q += 8;
        ((unsigned int *)q)[4] = color;
        q[0] = b1; q[1] = a0; q[6] = v1; q[7] = u0;
        q += 8;
        ((unsigned int *)q)[4] = color;
        q[0] = b1; q[1] = a1; q[6] = v1; q[7] = u1;
        q += 8;
        ((unsigned int *)q)[4] = color;
        q[0] = b0; q[1] = a1; q[6] = v0; q[7] = u1;
        render_setstate(1, alt_tex == 0 ? g_tex_default : g_tex_alt);
        if ((*(unsigned int *)&g_render_flags) & 1)
            render_setstate(0x2bf, 1);
        ((drawquad_fn)p_THRASH_drawquad)(&(&DAT_005ba5d4)[0], &(&DAT_005ba5d4)[8], &(&DAT_005ba5d4)[16], &(&DAT_005ba5d4)[24]);
        if ((*(unsigned int *)&g_render_flags) & 1)
            render_setstate(0x2bf, 0);
    }
    return clipped;
}
