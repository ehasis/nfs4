/* seg111: in-race minimap (minimap_*): track outline, car markers, zoom/mode handling. */
#include "nfs4.h"
#include <math.h>

/* ---- globals (unnamed in nfs4_globals.h) ---- */

#define mm_cop_node(ci) (*(int *)((char *)&DAT_0087f398 + (ci) * 0x50))
#define mm_cop_live(ci) (*(int *)((char *)&g_spike_slots + (ci) * 0x50))

#define NANP(x)  ((*(unsigned int *)&(x) | 0x80000000u) == 0xffc00000u)
#define CPW(dst, src) (*(unsigned int *)&(dst) = *(unsigned int *)&(src))

/* NaN-fixed rotation of an outline point by the map heading */
#define MM_ROT(x, z, rx, rz) do { \
        rx = (x) * mm_cos - (z) * mm_sin; \
        rz = mm_sin * (x) + (z) * mm_cos; \
        if (NANP(rx)) rx = 0.0f; \
        if (NANP(rz)) rz = 0.0f; \
    } while (0)

typedef void (__stdcall *mm_mesh_fn)(int, void *, void *);

/* clip the segment P = (x0,y0,x1,y1) to the view rect (when clipping is on) and append it to the
   line buffer with the given color */
static void mm_emit_line(int vp, float *P, unsigned int color)
{
    CC_F32 float Q[4];
    float *rect;
    float *res;
    unsigned char flags[4];
    float tmp[2];
    int missing;
    int *list;
    float *v;

    if ((&mm_clip_flag)[vp] == 0) {
        CPW(Q[0], P[0]); CPW(Q[1], P[1]); CPW(Q[2], P[2]); CPW(Q[3], P[3]);
    } else {
        rect = (&g_rects)[vp];
        flags[0] = flags[1] = flags[2] = flags[3] = 0;
        missing = 0;
        if (((P[0] < rect[1] && P[2] < rect[1]) || (rect[3] < P[0] && rect[3] < P[2])) ||
            ((P[1] < rect[0] && P[3] < rect[0]) || (rect[2] < P[1] && rect[2] < P[3]))) {
            missing = 1;
        } else {
            if (P[0] < rect[1] || rect[3] < P[0] || P[1] < rect[0] || rect[2] < P[1]) {
                tmp[0] = P[0]; tmp[1] = P[1];
                res = hudclip_line_to_rect(tmp, P, rect, 1, flags);
                if (res == NULL) {
                    missing = 1;
                } else {
                    CPW(Q[0], res[0]); CPW(Q[1], res[1]);
                }
            } else {
                CPW(Q[0], P[0]); CPW(Q[1], P[1]);
            }
            if (missing == 0) {
                if (P[2] < rect[1] || rect[3] < P[2] || P[3] < rect[0] || rect[2] < P[3]) {
                    tmp[0] = P[2]; tmp[1] = P[3];
                    res = hudclip_line_to_rect(tmp, P, rect, 1, flags);
                    if (res == NULL) {
                        missing = 1;
                    } else {
                        CPW(Q[2], res[0]); CPW(Q[3], res[1]);
                    }
                } else {
                    CPW(Q[2], P[2]); CPW(Q[3], P[3]);
                }
            }
        }
        if (missing != 0)
            return;
    }
    list = (&mm_lines);
    v = (float *)(list + list[0] * 8 + 1);
    list[0] = list[0] + 2;
    CPW(v[0], Q[0]);
    CPW(v[1], Q[1]);
    CPW(v[8], Q[2]);
    CPW(v[9], Q[3]);
    *(unsigned int *)&v[4] = color;
    *(unsigned int *)&v[0xc] = color;
}

/* outline point (x,z) (already normalized) -> screen */
static void mm_outline_to_screen(int vp, float x, float z, float *sx, float *sy)
{
    unsigned int *vs;
    CC_F32 float px, pz, sgn;

    vs = hud_get_view_state(vp);
    if (vs[0x13] == 0 || vs[0x13] == 2) {
        MM_ROT(x, z, px, pz);
    } else {
        CPW(px, x);
        CPW(pz, z);
    }
    if (g_mirror == 0)
        sgn = 1.0f;
    else
        sgn = -1.0f;
    *sx = sgn * (&mm_scale)[vp] * px + (&mm_cx)[vp];
    *sy = (&mm_cy)[vp] - (&mm_scale)[vp] * pz;
}

/* outside-the-rect code of a screen point (windowed minimap: segments touching outside are dropped) */
static unsigned int mm_outcode(int vp, float x, float y)
{
    unsigned int code = 0;
    float *r = &(&mm_rect)[vp * 4];

    if (x < r[1])
        code |= 1;
    else if (!(x < r[3]))
        code |= 2;
    if (y < r[0])
        code |= 8;
    else if (!(y < r[2]))
        code |= 4;
    return code;
}

/* world (x,z) -> minimap screen position out[0..1] */
/* 0x4dba60 */
void minimap_world_to_screen(int vp, float x, float z, float *out)
{
    CC_F32 float px, pz, sgn, rx, rz;
    unsigned int *vs;

    px = (x + mm_off_x) * mm_norm_scale;
    pz = (z + mm_off_z) * mm_norm_scale;
    vs = hud_get_view_state(vp);
    if (vs[0x13] == 0 || vs[0x13] == 2) {
        MM_ROT(px, pz, rx, rz);
        px = rx;
        pz = rz;
    }
    if (g_mirror == 0)
        sgn = 1.0f;
    else
        sgn = -1.0f;
    out[0] = sgn * (&mm_scale)[vp] * px + (&mm_cx)[vp];
    out[1] = (&mm_cy)[vp] - (&mm_scale)[vp] * pz;
}

/* textured dot of size half_w x half_h (screen units) centered at (x,y), with the given color */
/* 0x4dbb70 */
int minimap_draw_marker(int vp, unsigned int color, float x, float y, float half_w, float half_h)
{
    CC_F32 float q0, q1, q2, q3;
    int r;

    q0 = y - half_h * DAT_00599c63;
    q1 = x - half_w * DAT_00599c63;
    q2 = half_h * DAT_00599c63 + y;
    q3 = DAT_00599c63 * half_w + x;
    r = hudclip_draw_textured_quad(vp, q0, q1, q2, q3, 0.015625f, 0.015625f, 0.984375f, 0.984375f, color, 0);
    return r;
}

/* short line through a cop's spike-strip node (right vector), only when enabled */
/* 0x4dbc20 */
void minimap_draw_car_heading(int vp, Car *car, int enabled)
{
    int node;
    unsigned int *vs;
    float sc[2];
    CC_F32 float dx, dz, sgn;
    float P[4];
    TrackNode *n;

    node = mm_cop_node(car->cop_index);
    vs = hud_get_view_state(vp);
    if (enabled == 0)
        return;
    if (mm_cop_live(car->cop_index) == 0)
        return;
    n = &g_track_nodes[node];
    minimap_world_to_screen(vp, n->pos[0], n->pos[2], sc);
    n = &g_track_nodes[node];
    if (vs[0x13] == 0 || vs[0x13] == 2) {
        dx = n->right[0] * mm_cos - n->right[2] * mm_sin;
        dz = mm_sin * n->right[0] + n->right[2] * mm_cos;
    } else {
        dx = n->right[0];
        dz = n->right[2];
    }
    if (g_mirror == 0)
        sgn = 1.0f;
    else
        sgn = -1.0f;
    P[0] = sgn * DAT_00599c67 * dx + sc[0];
    P[1] = sc[1] - DAT_00599c67 * dz;
    if (g_mirror == 0)
        sgn = 1.0f;
    else
        sgn = -1.0f;
    P[2] = sc[0] - sgn * DAT_00599c67 * dx;
    P[3] = DAT_00599c67 * dz + sc[1];
    mm_emit_line(vp, P, 0xff339955);
}

/* draw a car's marker (color by role/flashing, size by role); returns the quad result */
/* 0x4dc000 */
int minimap_draw_car_marker(int vp, Car *car, float *out_pos, float *out_w, float *out_h)
{
    unsigned int color;
    CC_F32 float w, h;
    CC_F32 float q0, q1, q2, q3;

    if ((&DAT_00661d08p)[vp] == car)
        color = 0xff000000;
    else
        color = 0xff3f3fff;
    if ((car->cop_flags & 0x10) != 0) {
        if ((car->car_id + g_frame_tick / 32) % 2 == 0)
            color = 0xfff80000;
        else
            color = 0xff0000f8;
    } else {
        if (*(char *)car->cop_slot == 7)
            color = 0xff00f800;
    }
    if ((&DAT_00661d08p)[vp] == car) {
        w = mm_sz_5e8;
        h = mm_sz_5ec;
    } else if ((&DAT_00661d10p)[vp] == car) {
        w = mm_sz_5e0;
        h = mm_sz_5e4;
    } else if ((&g_focus_cop)[vp] == car && g_frame_tick < (&g_focus_timer)[vp]) {
        color = 0xffffff00;
        w = mm_sz_5e8;
        h = mm_sz_5ec;
    } else {
        w = mm_sz_5d8;
        h = mm_sz_5dc;
    }
    *out_w = w;
    *out_h = h;
    minimap_world_to_screen(vp, car->pos[0], car->pos[2], out_pos);
    q0 = out_pos[1] - *out_h * DAT_00599c6b;
    q1 = out_pos[0] - *out_w * DAT_00599c6b;
    q2 = *out_h * DAT_00599c6b + out_pos[1];
    q3 = DAT_00599c6b * *out_w + out_pos[0];
    return hudclip_draw_textured_quad(vp, q0, q1, q2, q3, 0.015625f, 0.015625f, 0.984375f, 0.984375f, color, 1);
}

/* clip flag per view: 0 (no clipping) only for zoom 1.0 and a windowed minimap */
/* 0x4dc200 */
void minimap_update_clip_flag(int vp)
{
    unsigned int *vs;

    vs = hud_get_view_state(vp);
    if (vs[0x12] == 0x3f800000) {
        if (minimap_is_windowed(vp) != 0) {
            (&mm_clip_flag)[vp] = 0;
            return;
        }
    }
    (&mm_clip_flag)[vp] = 1;
}

/* copy ~128 track nodes (x,z) into the outline buffer, center + normalize them, clamp the zoom
   levels and build the 16 racer colors (value*4 in HSV) */
/* 0x4dc260 */
void minimap_init_outline_and_colors(void)
{
    CC_F32 float minx, maxx, minz, maxz, maxr2;
    float *zoom;
    int i, n;
    CC_F32 float x, z, r2;
    int rgba[4];
    int hsv[4];

    *(unsigned int *)&minx = 0x7f7fffff;
    *(unsigned int *)&maxx = 0x00800000;
    *(unsigned int *)&minz = 0x7f7fffff;
    *(unsigned int *)&maxz = 0x00800000;   /* sic: smallest positive float, not -FLT_MAX */
    *(unsigned int *)&maxr2 = 0x00800000;
    vbuf_init_line_buffer((&mm_lines));
    zoom = &DAT_007c3db0;
    if (*(int *)zoom < 0x3f800000)
        *(int *)zoom = 0x3f800000;
    else if (*(int *)zoom > 0x40800000)
        *(int *)zoom = 0x40800000;
    if (g_conntype == 1) {
        zoom = &DAT_007c3e10;
        if (*(int *)zoom < 0x3f800000)
            *(int *)zoom = 0x3f800000;
        else if (*(int *)zoom > 0x40800000)
            *(int *)zoom = 0x40800000;
        zoom = &DAT_007c3e70;
        if (*(int *)zoom < 0x3f800000)
            *(int *)zoom = 0x3f800000;
        else if (*(int *)zoom > 0x40800000)
            *(int *)zoom = 0x40800000;
    }
    i = 0;
    mm_npts = 0;
    for (; i < g_track_node_count; i += g_track_node_count / 128, mm_npts++) {
        CPW(x, g_track_nodes[i].pos[0]);
        CPW((&mm_pts)[mm_npts * 2], x);
        CPW(z, g_track_nodes[i].pos[2]);
        CPW((&mm_pts)[mm_npts * 2 + 1], z);
        if (x < minx)
            minx = x;
        if (x > maxx)
            maxx = x;
        if (z < minz)
            minz = z;
        if (z > maxz)
            maxz = z;
    }
    mm_npts = mm_npts + 1;
    n = mm_npts;
    CPW((&mm_pts)[(n - 1) * 2], (&mm_pts)[0]);       /* close the loop: pt[n-1] = pt[0] */
    CPW((&mm_pts)[(n - 1) * 2 + 1], (&mm_pts)[1]);
    mm_off_x = -(maxx + minx) * DAT_00599c73;
    mm_off_z = -(maxz + minz) * DAT_00599c73;
    for (i = 0; i < mm_npts; i++) {
        (&mm_pts)[i * 2] = mm_off_x + (&mm_pts)[i * 2];
        (&mm_pts)[i * 2 + 1] = mm_off_z + (&mm_pts)[i * 2 + 1];
        CPW(x, (&mm_pts)[i * 2]);
        CPW(z, (&mm_pts)[i * 2 + 1]);
        r2 = x * x + z * z;
        if (r2 > maxr2)
            maxr2 = r2;
    }
    mm_norm_scale = 1.0 / math_fpass(maxr2);
    for (i = 0; i < mm_npts; i++) {
        (&mm_pts)[i * 2] = mm_norm_scale * (&mm_pts)[i * 2];
        (&mm_pts)[i * 2 + 1] = mm_norm_scale * (&mm_pts)[i * 2 + 1];
    }
    for (i = 0; i < 16; i++) {
        rgba[0] = g_racer_setups[i].paint_rgba[0];
        rgba[1] = g_racer_setups[i].paint_rgba[1];
        rgba[2] = g_racer_setups[i].paint_rgba[2];
        rgba[3] = g_racer_setups[i].paint_rgba[3];
        mrc_rgb_to_hsv(rgba, hsv);
        hsv[2] = hsv[2] << 2;
        if (hsv[2] > 0xff)
            hsv[2] = 0xff;
        if (hsv[2] < 0x18)
            hsv[2] = 0x18;
        mrc_hsv_to_rgb(hsv, rgba);
        (&g_car_colors)[i] = ((unsigned int)(rgba[0] << 16) | 0xff000000u) | (unsigned int)(rgba[1] << 8) | (unsigned int)rgba[2];
    }
}

/* how a car's marker is shown: 0 hidden, 1 small, 2 normal (by game mode and car flags) */
/* 0x4dc610 */
int minimap_get_car_marker_mode(Car *car_a, Car *car_b)
{
    int r = 0;

    if ((car_a->flags & 0x10) != 0 || (car_b->flags & 0x10) != 0)
        return 0;
    if (g_net == 2)
        return 2;
    if ((*(unsigned int *)&g_trackmode) >= 2) {
        if ((*(unsigned int *)&g_trackmode) <= 2) {
            if (rs_car_skip == car_b->setup->car_index) {
                if (rs_car_skip != g_car_ptrs_all[g_local_slot]->setup->car_index)
                    return 0;
            }
            return 2;
        }
        if ((*(unsigned int *)&g_trackmode) == 3) {
            if ((g_car_ptrs_all[g_local_slot]->flags & 1) != 0 && g_car_ptrs_all[g_local_slot]->race_state == 3)
                return 2;
            if ((g_car_ptrs_all[g_local_slot]->flags & 1) != 0 && g_car_ptrs_all[g_local_slot]->race_state == 4)
                return 2;
            if ((car_b->flags & 1) != 0 && car_b->race_state == 4)
                return 0;
            if ((car_a->flags & 1) != 0) {
                if ((car_b->flags & 1) != 0)
                    r = 2;
                if ((car_b->cop_flags & 0x200) != 0)
                    return 1;
                return r;
            }
            if ((car_b->flags & 1) != 0) {
                if ((car_b->prox_flags & 1) != 0 || (car_b->prox_flags & 2) != 0)
                    r = 1;
                else
                    r = 0;
                return r;
            }
        }
    }
    return 2;
}

/* click-rect table entry for a marker (when the mouse hud is active) */
#define MM_CLICK(vp, X0, Y0, X1, Y1, ID) do { \
        (&mm_click)[(vp) * 80 + (&mm_click_n)[vp] * 5 + 0] = (X0); \
        (&mm_click)[(vp) * 80 + (&mm_click_n)[vp] * 5 + 1] = (Y0); \
        (&mm_click)[(vp) * 80 + (&mm_click_n)[vp] * 5 + 2] = (X1); \
        (&mm_click)[(vp) * 80 + (&mm_click_n)[vp] * 5 + 3] = (Y1); \
        ((int *)(&mm_click))[(vp) * 80 + (&mm_click_n)[vp] * 5 + 4] = (ID); \
        (&mm_click_n)[vp] = (&mm_click_n)[vp] + 1; \
    } while (0)

/* draw one viewport's minimap: outline, start line, headings, grid, car markers, hover name */
/* 0x4dc790 */
void minimap_draw(unsigned int vp, Car *player_car)
{
    unsigned int *vs;
    CC_F32 float xlo, xhi, ylo, yhi;       /* rect[1], rect[3], rect[0], rect[2] */
    int is_cop;
    int zoom_bits;
    float psp[2];                   /* player screen position */
    float pos[2];
    float w, h;
    float P[4];
    float cur[2], prev[2];
    CC_F32 float sgn;
    int i, b, mode, res;
    unsigned int old_code, new_code;
    int found;
    int mx, my;
    int ghost_pos[3];
    char ghost_rot[40];
    unsigned int col;

    res = 0;
    xlo = (&mm_rect)[vp * 4 + 1];
    xhi = (&mm_rect)[vp * 4 + 3];
    ylo = (&mm_rect)[vp * 4 + 0];
    yhi = (&mm_rect)[vp * 4 + 2];
    vs = hud_get_view_state(vp);
    is_cop = (player_car->flags & 0x20) != 0;
    zoom_bits = vs[0x12];
    (&mm_click_n)[vp] = 0;
    if (zoom_bits > 0x3f800000) {
        (&mm_cx)[vp] = (xlo + xhi) * DAT_00599c77;
        (&mm_cy)[vp] = (ylo + yhi) * DAT_00599c77;
    }
    if (vs[0x13] == 0 || vs[0x13] == 2) {
        int node = player_car->track_pos.node;
        int cnt = g_track_node_count;
        CC_F32 float sx = 0.0f, sz = 0.0f;
        CC_F32 float ang;
        int k;

        for (k = 0; k < 12; k++) {
            sx = sx + g_track_nodes[node].forward[0];
            sz = sz + g_track_nodes[node].forward[2];
            if (node + 1 < cnt)
                node = node + 1;
            else
                node = 0;
        }
        node = player_car->track_pos.node;
        for (k = 0; k < 12; k++) {
            sx = sx + g_track_nodes[node].forward[0];
            sz = sz + g_track_nodes[node].forward[2];
            if (node - 1 >= 0)
                node = node - 1;
            else
                node = cnt - 1;
        }
        ang = math_atan2(sx, sz);
        if (player_car->wrong_way_timer >= 0x94) {
            ang = ang + DAT_00599c77;
            if (*(int *)&ang >= 0x3f800000)
                ang = ang + DAT_00599c7b;
        }
        if (g_reverse_dir != 0) {
            ang = ang + DAT_00599c77;
            if (*(int *)&ang >= 0x3f800000)
                ang = ang + DAT_00599c7b;
        }
        mm_cos = cc_cos(ang * DAT_00599c7f);
        mm_sin = cc_sin(ang * DAT_00599c7f);
    }
    minimap_world_to_screen(vp, player_car->pos[0], player_car->pos[2], psp);
    if (zoom_bits > 0x3f800000) {
        psp[0] = psp[0] - (&mm_cx)[vp];
        psp[1] = psp[1] - (&mm_cy)[vp];
        (&mm_cx)[vp] = (&mm_cx)[vp] - psp[0];
        (&mm_cy)[vp] = (&mm_cy)[vp] - psp[1];
        psp[0] = psp[0] + (&mm_cx)[vp];
        psp[1] = psp[1] + (&mm_cy)[vp];
    }
    if (g_cursor_timer != 0) {
        MM_CLICK(vp, psp[0] - mm_sz_5e8 * DAT_00599c77, psp[1] - mm_sz_5ec * DAT_00599c77,
                 mm_sz_5e8 * DAT_00599c77 + psp[0], mm_sz_5ec * DAT_00599c77 + psp[1],
                 player_car->car_id);
    }
    if (minimap_is_windowed(vp) != 0 && g_scr_w < 0x280) {
        /* small windowed minimap: drop outline segments that touch outside the rect */
        new_code = 0;
        old_code = 0;
        mm_outline_to_screen(vp, (&mm_pts)[0], (&mm_pts)[1], &cur[0], &cur[1]);
        new_code = mm_outcode(vp, cur[0], cur[1]);
        for (i = 1; i < mm_npts; i++) {
            old_code = new_code;
            new_code = 0;
            prev[0] = cur[0];
            prev[1] = cur[1];
            mm_outline_to_screen(vp, (&mm_pts)[i * 2], (&mm_pts)[i * 2 + 1], &cur[0], &cur[1]);
            new_code = mm_outcode(vp, cur[0], cur[1]);
            if (new_code == 0 && old_code == 0) {
                P[0] = prev[0]; P[1] = prev[1]; P[2] = cur[0]; P[3] = cur[1];
                mm_emit_line(vp, P, 0xffffffff);
            }
        }
    } else {
        mm_outline_to_screen(vp, (&mm_pts)[0], (&mm_pts)[1], &prev[0], &prev[1]);
        for (i = 1; i < mm_npts; i++) {
            mm_outline_to_screen(vp, (&mm_pts)[i * 2], (&mm_pts)[i * 2 + 1], &cur[0], &cur[1]);
            P[0] = prev[0]; P[1] = prev[1]; P[2] = cur[0]; P[3] = cur[1];
            mm_emit_line(vp, P, 0xffffffff);
            prev[0] = cur[0];
            prev[1] = cur[1];
        }
    }
    /* start/finish line: short segment across track node 0 */
    {
        CC_F32 float dx, dz;
        float sc[2];

        minimap_world_to_screen(vp, g_track_nodes->pos[0], g_track_nodes->pos[2], sc);
        if (vs[0x13] == 0 || vs[0x13] == 2) {
            dx = g_track_nodes->right[0] * mm_cos - g_track_nodes->right[2] * mm_sin;
            dz = g_track_nodes->right[0] * mm_sin + g_track_nodes->right[2] * mm_cos;
        } else {
            dx = g_track_nodes->right[0];
            dz = g_track_nodes->right[2];
        }
        if (g_mirror == 0)
            sgn = 1.0f;
        else
            sgn = -1.0f;
        P[0] = sgn * DAT_00599c83 * dx + sc[0];
        P[1] = sc[1] - DAT_00599c83 * dz;
        if (g_mirror == 0)
            sgn = 1.0f;
        else
            sgn = -1.0f;
        P[2] = sc[0] - sgn * DAT_00599c83 * dx;
        P[3] = DAT_00599c83 * dz + sc[1];
        mm_emit_line(vp, P, 0xffffffff);
    }
    minimap_draw_car_heading(vp, player_car, is_cop);
    minimap_draw_grid(vp);
    vbuf_flush_lines((&mm_lines));
    for (b = 0; b < g_num_cops; b++) {
        Car *car = g_car_ptrs_cops[b];

        if (car == NULL || car == player_car)
            continue;
        mode = minimap_get_car_marker_mode(player_car, car);
        if (mode > 0) {
            minimap_draw_car_heading(vp, car, is_cop);
            res = minimap_draw_car_marker(vp, car, pos, &w, &h);
        }
        if (mode > 1 && g_cursor_timer != 0 && res == 0) {
            MM_CLICK(vp, pos[0] - w * DAT_00599c8b, pos[1] - h * DAT_00599c8b,
                     w * DAT_00599c8b + pos[0], pos[1] + h * DAT_00599c8b, car->car_id);
        }
    }
    for (b = 0; b < g_661a64; b++) {
        Car *car = g_car_ptrs_racers[b];

        if (car == player_car)
            continue;
        mode = minimap_get_car_marker_mode(player_car, car);
        if (mode > 0) {
            minimap_world_to_screen(vp, car->pos[0], car->pos[2], pos);
            res = minimap_draw_marker(vp, (&g_car_colors)[car->car_id], pos[0], pos[1], mm_sz_5f8, mm_sz_5fc);
        }
        if (mode > 1 && g_cursor_timer != 0 && res == 0) {
            MM_CLICK(vp, pos[0] - mm_sz_5f8 * DAT_00599c77, pos[1] - mm_sz_5fc * DAT_00599c77,
                     mm_sz_5f8 * DAT_00599c77 + pos[0], mm_sz_5fc * DAT_00599c77 + pos[1],
                     car->car_id);
        }
    }
    if (g_loaded_flag == 1) {
        col = ((&g_car_colors)[0] & 0xffffff) | 0x7f000000;
        ghost_get_interpolated_pose(ghost_pos, ghost_rot);
        minimap_world_to_screen(vp, ghost_pos[0] * DAT_00599c93, ghost_pos[2] * DAT_00599c93, pos);
        minimap_draw_marker(vp, col, pos[0], pos[1], mm_sz_5f0, mm_sz_5f4);
    }
    if (is_cop == 0)
        minimap_draw_marker(vp, (&g_car_colors)[player_car->car_id], psp[0], psp[1], mm_sz_5e8, mm_sz_5ec);
    else
        minimap_draw_car_marker(vp, player_car, psp, &w, &h);
    if (g_cursor_timer != 0 && mm_hud_flag2 == 0) {
        found = -1;
        mx = g_sim_mouse_xx;
        g_thrashed_cursor_type = mm_hud_flag2;
        my = g_sim_mouse_yy;
        for (i = 0; i < (&mm_click_n)[vp]; i++) {
            float *e = &(&mm_click)[vp * 80 + i * 5];

            if (mx < e[0])
                continue;
            if (my < e[1])
                continue;
            if (mx > e[2])
                continue;
            if (my > e[3])
                continue;
            found = i;
            break;
        }
        if (found != -1) {
            int id = ((int *)(&mm_click))[vp * 80 + found * 5 + 4];

            if ((g_mouse_evt & 0x100) != 0) {
                CC_F32 float t0, t1, t2, t3;

                t0 = g_scr_w * DAT_00599c9b;
                t1 = g_scr_w * DAT_00599ca3;
                t2 = g_scr_h * DAT_00599cab;
                t3 = g_scr_h * DAT_00599cb3;
                if ((g_net < 2 || mx < t0 || mx > t1 || my < t2 || my > t3) &&
                    (g_net != 2 || g_ui_toggle == 0)) {
                    g_mouse_evt = 0;
                    (&g_local_slot2)[vp] = id;
                    camera_set_target_car(vp, (&g_local_slot2)[vp]);
                }
            }
            if (id >= 0) {
                int tw;

                font_set_scale(0.6f);
                tw = (int)font_measure_text_width_b((char *)g_car_ptrs_all[id]->setup);
                if (mx + tw >= g_scr_w)
                    mx = (g_scr_w - 8) - tw;
                font_draw_text((char *)g_car_ptrs_all[id]->setup, mx, my - 0x10);
            }
        }
    }
}

/* apply a mode (0/1 corner window, 2/3 full screen) + zoom to a viewport; enable == 0 just disables */
/* 0x4ddf90 */
void minimap_set_mode(int vp, float zoom, int mode, int enable)
{
    unsigned int *vs;
    CC_F32 float old_zoom;
    int hud;
    int split;
    float *r;
    CC_F32 float x0, x1, y0, y1, m;

    vs = hud_get_view_state(vp);
    old_zoom = *(float *)&vs[0x12];
    hud = vs[1];
    split = (g_conntype == 1);
    if (enable == 0) {
        vs[8] = enable;
        return;
    }
    vs[8] = 1;
    vs[0x13] = mode;
    *(float *)&vs[0x12] = zoom;
    r = &(&mm_rect)[vp * 4];
    if (mode == 0 || mode == 1) {
        hud_get_rect(6, hud, (unsigned int *)r);
        r[1] = mm_b088 + r[1];
        r[3] = r[3] - mm_b088;
        r[0] = (mm_b08c + mm_b07c) + r[0];
        r[2] = r[2] - (mm_b08c + mm_b080);
    } else {
        *(unsigned int *)&r[1] = 0;
        r[3] = g_scr_w;
        *(unsigned int *)&r[0] = 0;
        r[2] = g_scr_h;
        if (split)
            r[2] = r[2] * DAT_00599cbb;
    }
    if (split && vp == split) {
        r[0] = r[0] + g_scr_h * DAT_00599cc3;
        r[2] = g_scr_h * DAT_00599cc3 + r[2];
    }
    CPW(x0, r[1]);
    CPW(x1, r[3]);
    CPW(y0, r[0]);
    CPW(y1, r[2]);
    (&mm_cx)[vp] = (x0 + x1) * DAT_00599cbb;
    (&mm_cy)[vp] = (y0 + y1) * DAT_00599cbb;
    if (x1 - x0 <= y1 - y0)
        m = x1 - x0;
    else
        m = y1 - y0;
    (&mm_scale)[vp] = m * DAT_00599cbb * old_zoom;
    minimap_update_clip_flag(vp);
    hudclip_set_rect(vp, r);
    minimap_adjust_zoom(vp, 0);
    minimap_adjust_zoom(vp, 1);
    mm_sz_5d8 = g_scr_w * DAT_00599ccb * DAT_00599ccf;
    mm_sz_5e0 = g_scr_w * DAT_00599cd3 * DAT_00599ccf;
    mm_sz_5e8 = g_scr_w * DAT_00599cd7 * DAT_00599ccf;
    mm_sz_5f8 = g_scr_w * DAT_00599cdb * DAT_00599ccf;
    mm_sz_5dc = mm_sz_5d8;
    mm_sz_5e4 = mm_sz_5e0;
    mm_sz_5ec = mm_sz_5e8;
    mm_sz_5fc = mm_sz_5f8;
    CPW(mm_sz_5f0, mm_sz_5ec);
    CPW(mm_sz_5f4, mm_sz_5f0);
}

/* step the view's mode: off -> mode 3 on; 0 -> off; 1 -> 0; 2 -> 1; 3 -> 2 */
/* 0x4de2c0 */
void minimap_cycle_mode(int vp)
{
    unsigned int *vs;
    CC_F32 float zoom;

    vs = hud_get_view_state(vp);
    CPW(zoom, vs[0x12]);
    if (vs[8] == 0) {
        minimap_set_mode(vp, zoom, 3, 1);
        return;
    }
    switch (vs[0x13]) {
    case 0:
        minimap_set_mode(vp, zoom, 3, 0);
        break;
    case 1:
        minimap_set_mode(vp, zoom, 0, 1);
        return;
    case 2:
        minimap_set_mode(vp, zoom, 1, 1);
        return;
    case 3:
        minimap_set_mode(vp, zoom, 2, 1);
        return;
    }
}

/* cycle the mode of view 0; in split screen also reapply view 1 from its saved config */
/* 0x4de380 */
void minimap_cycle_mode_all(void)
{
    minimap_cycle_mode(0);
    if (g_conntype == 1)
        minimap_set_mode(g_conntype, DAT_007c3e10, DAT_007c3e14, DAT_007c3de8);
}

/* zoom in (dir 0, max 4.0) or out (dir 1, min 1.0) and recompute the scale/center */
/* 0x4de3c0 */
void minimap_adjust_zoom(int vp, int dir)
{
    CC_F32 float x0, x1, y0, y1, m;
    unsigned int *vs;
    float *z;

    CPW(x0, (&mm_rect)[vp * 4 + 1]);
    CPW(x1, (&mm_rect)[vp * 4 + 3]);
    CPW(y0, (&mm_rect)[vp * 4 + 0]);
    CPW(y1, (&mm_rect)[vp * 4 + 2]);
    vs = hud_get_view_state(vp);
    z = (float *)&vs[0x12];
    if (dir == 0) {
        *z = *z + DAT_00599cdf;
        if (*(int *)z > 0x40800000)
            *(int *)z = 0x40800000;
    } else if (dir == 1) {
        *z = *z + DAT_00599ce3;
        if (*(int *)z < 0x3f800000)
            *(int *)z = 0x3f800000;
    }
    if (x1 - x0 <= y1 - y0)
        m = x1 - x0;
    else
        m = y1 - y0;
    (&mm_scale)[vp] = m * DAT_00599ce7 * *z;
    if (*(int *)z == 0x3f800000) {
        (&mm_cx)[vp] = (x0 + x1) * DAT_00599ce7;
        (&mm_cy)[vp] = (y0 + y1) * DAT_00599ce7;
    }
    minimap_update_clip_flag(vp);
}

/* zoom view 0 (and view 1 in split screen) */
/* 0x4de4f0 */
void minimap_adjust_zoom_all(int dir)
{
    minimap_adjust_zoom(0, dir);
    if (g_conntype == 1)
        minimap_adjust_zoom(1, dir);
}

/* faint grid over the windowed minimap: vertical then horizontal lines, up to 31 pairs */
/* 0x4de520 */
void minimap_draw_grid(int vp)
{
    float v[62 * 8];
    float *r;
    CC_F32 float A, B, C, D, f1, f2, s1, s2, x, y;
    int i;

    if (minimap_is_windowed(vp) == 0)
        return;
    if (mm_b0b8 != 0)
        return;
    r = &(&mm_rect)[vp * 4];
    A = r[0] + mm_b08c;
    B = r[1] + mm_b088;
    C = r[2] - mm_b08c;
    D = r[3] - mm_b088;
    i = mm_b0b8;
    f1 = (D - B) * DAT_00599ceb;
    f2 = (C - A) * DAT_00599cf3;
    if (g_scr_w < 0x280) {
        f1 = f1 * DAT_00599cfb;
        f2 = DAT_00599cfb * f2;
    }
    s1 = g_scr_w * (f1 * DAT_00599d03);
    s2 = g_scr_h * (f2 * DAT_00599d0b);
    s1 = cc_fistp(s1);
    s2 = cc_fistp(s2);
    x = s1 * DAT_00599d13 + B;
    for (; x < D && i < 0x3e; i += 2) {
        v[i * 8 + 0] = x;
        v[i * 8 + 1] = A;
        *(unsigned int *)&v[i * 8 + 2] = 0x37800080;
        *(unsigned int *)&v[i * 8 + 3] = 0x3f7fff00;
        *(unsigned int *)&v[i * 8 + 5] = 0;
        *(unsigned int *)&v[i * 8 + 6] = 0;
        *(unsigned int *)&v[i * 8 + 7] = 0;
        *(unsigned int *)&v[i * 8 + 4] = 0xff005000;
        v[(i + 1) * 8 + 0] = x;
        v[(i + 1) * 8 + 1] = C;
        *(unsigned int *)&v[(i + 1) * 8 + 2] = 0x37800080;
        *(unsigned int *)&v[(i + 1) * 8 + 3] = 0x3f7fff00;
        *(unsigned int *)&v[(i + 1) * 8 + 5] = 0;
        *(unsigned int *)&v[(i + 1) * 8 + 6] = 0;
        *(unsigned int *)&v[(i + 1) * 8 + 7] = 0;
        *(unsigned int *)&v[(i + 1) * 8 + 4] = 0xff005000;
        x = x + s1;
    }
    y = s2 * DAT_00599d13 + A;
    for (; y < C && i < 0x3e; i += 2) {
        v[i * 8 + 0] = B;
        v[i * 8 + 1] = y;
        *(unsigned int *)&v[i * 8 + 2] = 0x37800080;
        *(unsigned int *)&v[i * 8 + 3] = 0x3f7fff00;
        *(unsigned int *)&v[i * 8 + 5] = 0;
        *(unsigned int *)&v[i * 8 + 6] = 0;
        *(unsigned int *)&v[i * 8 + 7] = 0;
        *(unsigned int *)&v[i * 8 + 4] = 0xff005000;
        v[(i + 1) * 8 + 0] = D;
        v[(i + 1) * 8 + 1] = y;
        *(unsigned int *)&v[(i + 1) * 8 + 2] = 0x37800080;
        *(unsigned int *)&v[(i + 1) * 8 + 3] = 0x3f7fff00;
        *(unsigned int *)&v[(i + 1) * 8 + 5] = 0;
        *(unsigned int *)&v[(i + 1) * 8 + 6] = 0;
        *(unsigned int *)&v[(i + 1) * 8 + 7] = 0;
        *(unsigned int *)&v[(i + 1) * 8 + 4] = 0xff005000;
        y = y + s2;
    }
    render_setstate(1, 0);
    ((mm_mesh_fn)p_THRASH_drawlinemesh)(i / 2, v, &DAT_005bc794);
}

/* 1 when the view's minimap is enabled and in a corner window (mode 0 or 1) */
/* 0x4de8f0 */
int minimap_is_windowed(int vp)
{
    unsigned int *vs;

    vs = hud_get_view_state(vp);
    if (vs[8] != 0 && (vs[0x13] == 1 || vs[0x13] == 0))
        return 1;
    return 0;
}

/* remember view 0's zoom/mode/enable and show the full-screen map (mode 3) */
/* 0x4de930 */
void minimap_save_and_show_full(void)
{
    unsigned int *vs;

    vs = hud_get_view_state(0);
    CPW(mm_saved_zoom, vs[0x12]);
    mm_saved_mode = vs[0x13];
    mm_saved_enable = vs[8];
    minimap_set_mode(0, 1.0f, 3, 1);
}

/* restore what minimap_save_and_show_full saved */
/* 0x4de980 */
void minimap_restore_saved(void)
{
    minimap_set_mode(0, mm_saved_zoom, mm_saved_mode, mm_saved_enable);
}
