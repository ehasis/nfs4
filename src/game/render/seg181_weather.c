/* seg181: weather (rain / snow, splashes). Particle state is per view (2 views). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>


#define w_tex_splash        ((void *)&DAT_008b1c30)
#define w_tex_drop          ((void *)&DAT_008b1c3c)

/* render node arena (rframe): the cursor and the base are pointers kept in data words */
#define ARENA_CUR           (*(char **)&g_arena_cursor)
#define ARENA_BASE          (*(char **)&g_node_base)
#define NODE(n)             ((RPoly *)(n))
/* the nodes are RPoly records (quads of 0xc0, rain triangles of 0xa0; option B of spec R09b, D33, as seg059 reads
   them): the header pointers are the members of RPoly, the body (the vertices at +0x40.., int words 0x10..) is
   shifted by RP_SHIFT (0 on i686, 0x30 on x86-64). RP_BODYW(w) is the int word of the body of i686 word w, RP_SIZE(n)
   the arena step of a node of i686 size n (0xc0 -> 0x100, 0xa0 -> 0xe0 on x86-64), RP_SIZEW(n) that step in int
   words, RP_NODE(n) the size asked of rframe_alloc_node (which rounds it to 32) */
#define RP_SHIFT            (PSIZE(RPoly) - 0x20)
#define RP_BODYW(w)         ((w) + RP_SHIFT / 4)
#define RP_SIZE(n)          (((n) + RP_SHIFT + 0x1f) & ~0x1f)
#define RP_SIZEW(n)         (RP_SIZE(n) / 4)
#define RP_NODE(n)          ((n) + RP_SHIFT)


#define PSTATE(view, i)     ((&w_pstate) + (view) * 0x2580 + (i) * 12)
#define PPOS(view, i)       ((float *)((&w_ppos) + (view) * 0x2580 + (i) * 12))
#define SPLASH(view, i)     ((int *)((&w_splash) + (view) * 400 + (i) * 0x14))
#define PROJ(i)             ((float *)((&w_proj) + (i) * 0x20))
#define WTAB(kind, off)     (*(int *)((char *)&DAT_005c3814 + (kind) * 0x34 + (off)))    /* weather parameter table, 13 dwords per kind */

/* random 0..1 (rand_step_keep_arg returns (rand & 0xffff) / 65536 in ST0) */
#define RND()               rand_step_keep_arg()

/* clip outcode of a render vertex {x, y, z, w, color, flags}: 0x10 behind/too far, else bit0/1 x, bit2/3 y */
static unsigned char vtx_outcode(int *v)
{
    unsigned int w = v[3], y = v[1], x = v[0];
    unsigned char f = 0;

    if ((w & 0x80000000u) != 0 || (int)w >= g_clip_zmax)
        return 0x10;
    if ((y & 0x80000000u) != 0 || (int)y < g_oc_ymin)
        f = 8;
    else if ((int)y > g_oc_ymax)
        f = 4;
    if ((x & 0x80000000u) != 0 || (int)x < g_oc_xmin)
        f |= 1;
    else if ((int)x > g_oc_xmax)
        f |= 2;
    return f;
}

/* thin wrapper (rframe_reset_modules) */
/* 0x542510 */
void weather_reset(void)
{
    weather_init_params();
}

/* loads <dir>weather.fsh and the textures DRP<id> / SPL<id> */
/* 0x542520 */
void weather_load_textures(void)
{
    char path[256];
    unsigned int name[16];
    short *fsh;
    int id;

    fsh = NULL;
    sprintf(path, "%sweather.fsh", main_get_dir_string(3));
    fsh = file_load_alloc(path, 0);
    id = g_weather_id;
    if (id != 0) {
        sprintf((char *)name, "DRP%d", id);
        texture_load_named_texture(fsh, (char *)name, 0x20, w_tex_drop, 0);
        sprintf((char *)name, "SPL%d", id);
        texture_load_named_texture(fsh, (char *)name, 0x20, w_tex_splash, 0);
    }
    if (fsh != NULL) {
        mem_free(fsh);
        fsh = NULL;
    }
}

/* weather kind (0 none, 1 rain, 2 snow) if enabled */
/* 0x5425f0 */
int weather_get_type(void)
{
    if (g_opt_dir != 0)
        return g_weather_kind;
    return 0;
}

/* clears the state, picks kind = id % 3, loads the parameters of that kind from the table and seeds the particles */
/* 0x542610 */
void weather_init_params(void)
{
    int kind, i, bits;
    CC_F32 float f, ang, scale;

    memclear(&g_weather_kind, 0x5c);
    memclear((&w_pstate), 0x4b00);
    memclear((&w_splash), 800);
    (&w_coverage)[0] = 0;
    (&w_coverage)[1] = 0;
    kind = g_weather_id % 3;
    g_weather_kind = kind;
    if (kind == 0)
        return;

    w_zone_start = (*(short *)&w_zone_a);
    w_zone_end = (*(short *)&w_zone_b);
    w_zone_ramp = w_zone_c;
    w_fade_base = g_frame_tick;
    w_max_count = ((((int)((unsigned int)WTAB(kind, 8) << 16)) / 100) * 800) / 65536;
    w_p_size = (*(float *)((char *)&DAT_005c3818 + kind * 0x34));
    bits = WTAB(kind, 0xc);
    if (bits > 0x3f800000)
        f = *(float *)&bits;
    else
        f = 1.0f;
    w_inv_far = 1.0f / f;
    w_far = f;
    w_box_top = (*(float *)((char *)&DAT_005c3824 + kind * 0x34));
    w_box_bottom_neg = (*(float *)((char *)&DAT_005c3828 + kind * 0x34));
    ang = (float)(((int)((unsigned int)WTAB(kind, 0x18) << 16)) / 360) * DAT_005a9d87;
    scale = (*(float *)((char *)&DAT_005c3830 + kind * 0x34)) * DAT_005a9d8b;
    (&w_velocity)[2] = cc_cos(ang * DAT_005a9d8f);
    (&w_velocity)[0] = cc_sin(ang * DAT_005a9d8f);
    (&w_velocity)[1] = 0.0f;
    (&w_velocity)[0] = (&w_velocity)[0] * scale;
    (&w_velocity)[1] = (&w_velocity)[1] * scale;
    (&w_velocity)[2] = (&w_velocity)[2] * scale;
    w_color = WTAB(kind, 0x20);
    w_wind_off = 0;
    (&w_last_update)[0] = g_frame_tick;
    (&w_last_update)[1] = g_frame_tick;
    w_splash_count = ((((int)((unsigned int)WTAB(kind, 0x30) << 16)) / 100) * 20) / 65536;
    (&w_velocity)[1] = -((*(float *)((char *)&DAT_005c3814 + kind * 0x34)) * DAT_005a9d8b);
    w_box_ymin = -w_box_bottom_neg;
    w_box_ymax = w_box_top;
    w_box_yrange = w_box_top - w_box_ymin;
    w_box_half = f;
    w_splash_size = (*(float *)((char *)&DAT_005c383c + kind * 0x34));
    w_splash_life = WTAB(kind, 0x24);
    w_splash_alpha = WTAB(kind, 0x2c);

    for (i = 0; i < 800; i++) {
        PPOS(0, i)[0] = RND() * w_box_half * DAT_005a9d93 - w_box_half;
        PPOS(0, i)[1] = RND() * w_box_yrange + w_box_ymin;
        PPOS(0, i)[2] = RND() * w_box_half * DAT_005a9d93 - w_box_half;
        PPOS(1, i)[0] = RND() * w_box_half * DAT_005a9d93 - w_box_half;
        PPOS(1, i)[1] = RND() * w_box_yrange + w_box_ymin;
        PPOS(1, i)[2] = RND() * w_box_half * DAT_005a9d93 - w_box_half;
        *(int *)(PSTATE(0, i)) = 0xbf800000;
        *(int *)(PSTATE(0, i) + 4) = 0xbf800000;
        *(int *)(PSTATE(1, i)) = 0xbf800000;
        *(int *)(PSTATE(1, i) + 4) = 0xbf800000;
        PSTATE(0, i)[9] = 0;
        PSTATE(1, i)[9] = 0;
        PSTATE(0, i)[8] = 0;
        PSTATE(1, i)[8] = 0;
    }
    for (i = 0; i < 20; i++) {
        SPLASH(0, i)[2] = 0;
        SPLASH(1, i)[2] = 0;
    }
}

/* wind offset of the zone: sine of the frame counter, on odd frames */
/* 0x542ab0 */
void weather_update_wind_offset(void)
{
    if ((g_frame_tick & 1) != 0)
        w_wind_off = (fx_sin(g_frame_tick << 2) * 200) / 65536;
}

/* reseeds all particles around the view position and clears the splash timers */
/* 0x542af0 */
void weather_reset_view_particles(int *view)
{
    int side, i;

    side = view[1];
    if (g_weather_kind == 0)
        return;
    if (bworldsm_check_node_ahead(view) == 0) {
        for (i = 0; i < w_max_count; i++) {
            PSTATE(side, i)[9] = 0;
            PPOS(side, i)[0] = RND() * w_box_half * DAT_005a9d97 - w_box_half + *(float *)((char *)view + 8);
            PPOS(side, i)[1] = RND() * w_box_yrange + w_box_ymin + *(float *)((char *)view + 0xc);
            PPOS(side, i)[2] = RND() * w_box_half * DAT_005a9d97 - w_box_half + *(float *)((char *)view + 0x10);
        }
    }
    for (i = 0; i < w_splash_count; i++)
        SPLASH(side, i)[2] = 0;
}

/* scales amount by the fade phase: fade in, zero, fade out, then restarts */
/* 0x542c90 */
int weather_apply_fade(int amount)
{
    int a, b, c, d, t, r;

    a = w_fade_a;
    b = w_fade_b;
    c = w_fade_c;
    d = w_fade_d;
    t = g_frame_tick - w_fade_base;
    if (a != 0 && b != 0 && c != 0 && d != 0 && t >= a) {
        if (t < b) {
            r = (amount * (b - t)) / (b - a);
            return r;
        }
        if (t < c)
            return 0;
        if (t < d) {
            r = amount - (amount * (d - t)) / (d - c);
            return r;
        }
        w_fade_base = g_frame_tick;
    }
    return amount;
}

/* particle count at a track position: full inside the zone [start, end] (wind shifted), ramping over zone_ramp at both ends */
/* 0x542d90 */
int weather_zone_intensity(int track_pos)
{
    int nodes, a, b, ramp, c, d, r;

    nodes = g_track_node_count;
    a = w_wind_off + w_zone_start;
    b = w_wind_off + w_zone_end;
    ramp = w_zone_ramp;
    c = a + ramp;
    d = b - ramp;
    r = w_max_count;
    if (a != b || ramp != 0) {
        if (a > b) {
            if (track_pos < b)
                track_pos += nodes;
            b += nodes;
            d += nodes;
        }
        if (track_pos < a || track_pos > b)
            return 0;
        if (ramp != 0 && (track_pos <= c || track_pos >= d)) {
            if (track_pos < c) {
                r = w_max_count - (w_max_count * (c - track_pos)) / ramp;
                return r;
            }
            if (track_pos > d) {
                r = w_max_count - (w_max_count * (track_pos - d)) / ramp;
                return r;
            }
        }
    }
    return r;
}

/* coverage[view] = count * 100 / total */
/* 0x542ef0 */
void weather_store_coverage_pct(int count, int view)
{
    if (w_max_count == 0 || count == 0)
        (&w_coverage)[view] = 0;
    else
        (&w_coverage)[view] = (count * 100) / w_max_count;
}

/* when the view's mode flag changes (or the view was reset) forget the particles' rain state */
/* 0x542f50 */
void weather_check_view_state(int view)
{
    int state, i;

    state = 0;
    if ((&g_look_dir)[view] == 1)
        state = 1;
    if (state != (&w_view_state)[view] || (&g_cam_dirty)[view] != 0) {
        for (i = 0; i < w_max_count; i++)
            PSTATE(view, i)[9] = 0;
    }
    (&w_view_state)[view] = state;
}

/* ages the splashes, moves the particles and respawns those that left the box around the view */
/* 0x542ff0 */
void weather_update_particles(int *view, int count)
{
    int side, ahead, i, angle;
    float *p;
    char *st;
    CC_F32 float d0, d1, d2;
    float *vp;

    side = view[1];
    ahead = 0;
    if (g_frame_tick - (&w_last_update)[side] > 1) {
        ahead = bworldsm_check_node_ahead(view);
        (&w_last_update)[side] = g_frame_tick;
        for (i = 0; i < w_splash_count; i++) {
            if (SPLASH(side, i)[2] != 0)
                SPLASH(side, i)[2]--;
        }
        vec3_array_add(w_max_count, PPOS(side, 0), (&w_velocity), PPOS(side, 0));
        vp = (float *)((char *)view + 8);
        for (i = 0; i < count; i++) {
            st = PSTATE(side, i);
            p = PPOS(side, i);
            if (g_weather_kind == 2 && st[8] == 0) {
                angle = g_frame_tick * 0x100 + i * 0x100;
                p[0] = (float)(fx_sin(angle) >> 4) * DAT_005a9d9b + p[0];
                p[2] = (float)(fx_cos(angle) >> 4) * DAT_005a9d9b + p[2];
            }
            d0 = p[0] - vp[0];
            d1 = p[1] - vp[1];
            d2 = p[2] - vp[2];
            if (d1 < w_box_ymin || d1 > w_box_ymax || fabs(d0) > w_box_half || fabs(d2) > w_box_half) {
                st[8] = (char)ahead;
                if (d0 > w_box_half) {
                    st[9] = 0;
                    d0 = -w_box_half;
                    goto respawn_yz;
                } else if (-w_box_half > d0) {
                    st[9] = 0;
                    d0 = w_box_half;
                  respawn_yz:
                    d1 = RND() * w_box_yrange + w_box_ymin;
                    d2 = RND() * w_box_half * DAT_005a9d9f - w_box_half;
                }
                if (d2 > w_box_half) {
                    st[9] = 0;
                    d2 = -w_box_half;
                    goto respawn_yz2;
                } else if (-w_box_half > d2) {
                    st[9] = 0;
                    d2 = w_box_half;
                  respawn_yz2:
                    d1 = RND() * w_box_yrange + w_box_ymin;
                    d2 = RND() * w_box_half * DAT_005a9d9f - w_box_half;
                }
                if (d1 > w_box_ymax) {
                    st[9] = 0;
                    d1 = w_box_ymin;
                    goto respawn_xz;
                } else if (d1 < w_box_ymin) {
                    st[9] = 0;
                    d1 = w_box_ymax;
                  respawn_xz:
                    d0 = RND() * w_box_half * DAT_005a9d9f - w_box_half;
                    d2 = RND() * w_box_half * DAT_005a9d9f - w_box_half;
                }
                p[0] = vp[0] + d0;
                p[1] = vp[1] + d1;
                p[2] = vp[2] + d2;
            }
        }
    }
}

/* finds a free splash slot, projects (x,y,z) with the view matrix (+0x38 translation, +0x44 3x3) and sets life, size, angle */
/* 0x5433d0 */
int weather_spawn_splash(int *view, float x, float y, float z)
{
    int side, i;
    int *slot;
    float *m, *t;
    CC_F32 float r0, r1;
    CC_F32 float r2;
    CC_F32 float sc, sz, rr;
    CC_F32 double d;
    unsigned int range;

    side = view[1];
    if (g_nav_enable_a != 0)
        return 0;
    for (i = 0; i < w_splash_count; i++) {
        slot = SPLASH(side, i);
        if (slot[2] != 0)
            continue;
        m = (float *)((char *)view + 0x44);
        t = (float *)((char *)view + 0x38);
        r0 = x * m[0] + y * m[3] + z * m[6];
        r1 = x * m[1] + y * m[4] + z * m[7];
        r2 = x * m[2] + y * m[5] + z * m[8];
        r0 = r0 + t[0];
        r1 = r1 + t[1];
        r2 = r2 + t[2];
        if ((*(unsigned int *)&r2 & 0x7fffffffu) == 0)
            d = 65535.0;
        else
            d = 1.0 / r2;
        sc = (float)d;
        range = (unsigned int)(w_splash_life >> 2);
        if ((int)range < 2)
            range = 1;
        slot[2] = w_splash_life - rand_step() % range;
        ((float *)slot)[0] = r0 * sc;
        ((float *)slot)[1] = r1 * sc;
        rr = RND() * w_splash_size;
        {
            double lo = (double)w_splash_size * DAT_005a9da3;

            if (rr < lo)
                rr = (float)lo;
            else if (rr > w_splash_size)
                rr = w_splash_size;
        }
        sz = rr;
        ((float *)slot)[3] = sz;
        ((float *)slot)[4] = RND();
        return 1;
    }
    return 0;
}

/* draws the live splashes of the view as rotated quads (node 0xc0, SPL texture) */
/* 0x543640 */
void weather_draw_splashes(int *view)
{
    int side, i, alpha, ok;
    CC_F32 float size, ang, px, py, c, s;
    CC_F32 float qa, qb, qc, qd, qe, qf, qg, qh;
    int *sl, *node, *v0, *v1, *v2, *v3;
    unsigned int color;

    side = view[1];
    for (i = 0; i < w_splash_count; i++) {
        sl = SPLASH(side, i);
        size = ((float *)sl)[3];
        ang = ((float *)sl)[4];
        px = ((float *)sl)[0];
        py = ((float *)sl)[1];
        if (sl[2] == 0)
            continue;
        alpha = (w_splash_alpha * sl[2]) / w_splash_life;
        if (g_weather_kind == 1)
            size = ((float)sl[2] * size) / (float)w_splash_life;
        c = cos_rev(ang) * size;
        s = sin_rev(ang) * size;
        qa = (px - s) * g_lens_x + g_proj_ox;
        qb = (py + c) * g_lens_y + g_proj_oy;
        qc = (px + c) * g_lens_x + g_proj_ox;
        qd = (py + s) * g_lens_y + g_proj_oy;
        qe = (px + s) * g_lens_x + g_proj_ox;
        qf = (py - c) * g_lens_y + g_proj_oy;
        qg = (px - c) * g_lens_x + g_proj_ox;
        qh = (py - s) * g_lens_y + g_proj_oy;
        ok = rframe_alloc_node(&node, RP_NODE(0xc0));
        if (ok == 0)
            return;
        v0 = node + RP_BODYW(0x10);
        v1 = node + RP_BODYW(0x18);
        v2 = node + RP_BODYW(0x20);
        v3 = node + RP_BODYW(0x28);
        color = alpha | (alpha << 8) | (alpha << 24) | (alpha << 16);
        *(short *)(node + 1) = 0;
        *((short *)node + 3) = 1;
        NODE(node)->mat = w_tex_splash;
        NODE(node)->verts[0] = v0;
        NODE(node)->verts[1] = v1;
        NODE(node)->verts[2] = v2;
        NODE(node)->verts[3] = v3;
        ((float *)v0)[0] = qc;
        ((float *)v0)[1] = qd;
        v0[2] = 0x3dcccccd;
        v0[3] = 0x3f666666;
        *((unsigned char *)v0 + 0x14) = vtx_outcode(v0);
        v0[4] = color;
        ((float *)v1)[0] = qa;
        ((float *)v1)[1] = qb;
        v1[2] = 0x3dcccccd;
        v1[3] = 0x3f666666;
        *((unsigned char *)v1 + 0x14) = vtx_outcode(v1);
        v1[4] = color;
        ((float *)v2)[0] = qg;
        ((float *)v2)[1] = qh;
        v2[2] = 0x3dcccccd;
        v2[3] = 0x3f666666;
        *((unsigned char *)v2 + 0x14) = vtx_outcode(v2);
        v2[4] = color;
        ((float *)v3)[0] = qe;
        ((float *)v3)[1] = qf;
        v3[2] = 0x3dcccccd;
        v3[3] = 0x3f666666;
        *((unsigned char *)v3 + 0x14) = vtx_outcode(v3);
        v3[4] = color;
    }
}

/* snow: projects the particles and emits one 0xc0 quad node per visible flake; returns the new node list */
/* 0x543ba0 */
RList weather_draw_snow(int *view, int count)
{
    RList res;
    int side, i, made, hit_respawn;
    char *start;
    unsigned int color;
    int *node;
    CC_F32 float size, t;
    float *pv, *vp;
    int *v0, *v1, *v2, *v3;
    char *ps;

    side = view[1];
    made = 0;
    color = w_color | (w_color << 8) | (w_color << 24) | (w_color << 16);
    start = ARENA_CUR;
    if ((int)(ARENA_CUR + count * RP_SIZE(0xc0) - ARENA_BASE) <= g_node_limit) {
        node = (int *)ARENA_CUR;
        clip_transform_project_verts(count, PPOS(side, 0), (float *)((char *)view + 0x44), (float *)((char *)view + 0x38), (float *)(&w_proj));
        for (i = 0; i < count; i++) {
            ps = PSTATE(side, i);
            if (ps[8] != 0)
                continue;
            pv = PROJ(i);
            hit_respawn = 0;
            if (pv[2] > DAT_005a9dcb && 0.0f > pv[2]) {
                hit_respawn = 1;
            } else {
                if (0.0f >= pv[2])
                    continue;
                if (pv[2] > w_far)
                    continue;
                if (*((unsigned char *)pv + 0x14) != 0)
                    continue;
                if (pv[2] < DAT_005a9ddb) {
                    if (weather_spawn_splash(view, PPOS(side, i)[0], PPOS(side, i)[1], PPOS(side, i)[2]) != 0)
                        hit_respawn = 1;
                }
            }
            if (hit_respawn) {
                vp = (float *)((char *)view + 8);
                PPOS(side, i)[1] = vp[1] + w_box_ymax;
                PPOS(side, i)[0] = RND() * w_box_half * DAT_005a9dd3 - w_box_half + vp[0];
                PPOS(side, i)[2] = RND() * w_box_half * DAT_005a9dd3 - w_box_half + vp[2];
                continue;
            }
            t = w_p_size - pv[2] * w_p_size * w_inv_far;
            t = (float)(t * DAT_005a9de3);
            if (1.0f > t)
                size = 1.0f;
            else
                size = t;
            v0 = node + RP_BODYW(0x10);
            v1 = node + RP_BODYW(0x18);
            v2 = node + RP_BODYW(0x20);
            v3 = node + RP_BODYW(0x28);
            NODE(node)->verts[0] = v0;
            NODE(node)->verts[1] = v1;
            NODE(node)->verts[2] = v2;
            NODE(node)->verts[3] = v3;
            *(short *)(node + 1) = 0;
            NODE(node)->next = NODE(node + RP_SIZEW(0xc0));
            NODE(node)->mat = w_tex_drop;
            *((short *)node + 3) = 1;
            ((float *)v0)[0] = pv[0];
            ((float *)v0)[1] = pv[1];
            ((float *)v0)[2] = pv[2];
            ((float *)v0)[3] = pv[3];
            v0[4] = color;
            *((unsigned char *)v0 + 0x14) = vtx_outcode(v0);
            ((float *)v1)[0] = pv[0] + size;
            ((float *)v1)[1] = pv[1];
            ((float *)v1)[2] = pv[2];
            ((float *)v1)[3] = pv[3];
            v1[4] = color;
            *((unsigned char *)v1 + 0x14) = vtx_outcode(v1);
            ((float *)v2)[0] = pv[0] + size;
            ((float *)v2)[1] = pv[1] + size;
            ((float *)v2)[2] = pv[2];
            ((float *)v2)[3] = pv[3];
            v2[4] = color;
            *((unsigned char *)v2 + 0x14) = vtx_outcode(v2);
            ((float *)v3)[0] = pv[0];
            ((float *)v3)[1] = pv[1] + size;
            ((float *)v3)[2] = pv[2];
            ((float *)v3)[3] = pv[3];
            v3[4] = color;
            *((unsigned char *)v3 + 0x14) = vtx_outcode(v3);
            made++;
            node += RP_SIZEW(0xc0);
        }
        if (made != 0) {
            node -= RP_SIZEW(0xc0);
            start = ARENA_CUR;
            ARENA_CUR = start + made * RP_SIZE(0xc0);
            ARENA_CUR = ARENA_CUR + 0x1f;
            ARENA_CUR = (char *)((uintptr_t)ARENA_CUR & ~(uintptr_t)0x1f);
            if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit)
                fatal_error(&DAT_005a9dab);
            NODE(node)->next = 0;
            res.head = (RPoly *)start;
            res.tail = (RPoly *)node;
            return res;
        }
    }
    res = g_empty_list;
    return res;
}

/* rain: like snow but streaks (0xa0 triangle nodes between the previous and the current position), splash sounds and *out_hit = particles in the hit zone */
/* 0x544280 */
RList weather_draw_rain(int *view, int count, int *out_hit)
{
    RList res;
    int side, i, made, hits, hit_respawn;
    char *start;
    unsigned int color;
    int *node;
    float *pv, *vp, *pp;
    int *v0, *v1, *v2;
    char *ps;
    CC_F32 float x0, y0;
    CC_F32 float a, b;

    made = 0;
    hits = 0;
    side = view[1];
    color = w_color | (w_color << 8) | (w_color << 16) | (w_color << 24);
    *out_hit = 0;
    if ((int)(ARENA_CUR + count * RP_SIZE(0xa0) - ARENA_BASE) <= g_node_limit) {
        node = (int *)ARENA_CUR;
        clip_transform_project_verts(count, PPOS(side, 0), (float *)((char *)view + 0x44), (float *)((char *)view + 0x38), (float *)(&w_proj));
        for (i = 0; i < count; i++) {
            ps = PSTATE(side, i);
            if (ps[8] != 0)
                continue;
            hits++;
            pv = PROJ(i);
            hit_respawn = 0;
            if (pv[2] > DAT_005a9deb && 0.0f > pv[2]) {
                hit_respawn = 1;
            } else {
                if (0.0f >= pv[2] || pv[2] > w_far) {
                    ps[9] = 0;
                    continue;
                }
                if (*((unsigned char *)pv + 0x14) != 0) {
                    ps[9] = 0;
                    continue;
                }
                if (pv[2] < DAT_005a9dfb) {
                    if (weather_spawn_splash(view, PPOS(side, i)[0], PPOS(side, i)[1], PPOS(side, i)[2]) != 0) {
                        racesnd_play_random_sfx_c8(side, 0xffffffff);
                        hit_respawn = 1;
                    }
                }
            }
            if (hit_respawn) {
                vp = (float *)((char *)view + 8);
                PPOS(side, i)[1] = vp[1] + w_box_ymax;
                PPOS(side, i)[0] = RND() * w_box_half * DAT_005a9df3 - w_box_half + vp[0];
                PPOS(side, i)[2] = RND() * w_box_half * DAT_005a9df3 - w_box_half + vp[2];
                ps[9] = 0;
                continue;
            }
            pp = (float *)ps;
            x0 = pv[0];
            y0 = pv[1];
            if (ps[9] != 0) {
                a = (float)((x0 + pp[0]) * DAT_005a9e03);
                b = (float)((y0 + pp[1]) * DAT_005a9e03);
            } else {
                a = x0;
                b = y0;
                pp[0] = x0;
                pp[1] = y0;
            }
            pp[0] = (float)((x0 + pp[0]) * DAT_005a9e03);
            pp[1] = (float)((y0 + pp[1]) * DAT_005a9e03);
            ps[9] = 1;
            v0 = node + RP_BODYW(0x10);
            v1 = node + RP_BODYW(0x18);
            v2 = node + RP_BODYW(0x20);
            NODE(node)->verts[0] = v0;
            NODE(node)->verts[1] = v1;
            NODE(node)->verts[2] = v2;
            *(short *)(node + 1) = 1;
            NODE(node)->next = NODE(node + RP_SIZEW(0xa0));
            NODE(node)->mat = w_tex_drop;
            *((short *)node + 3) = 1;
            ((float *)v0)[0] = a;
            ((float *)v0)[1] = b;
            ((float *)v0)[2] = pv[2];
            ((float *)v0)[3] = pv[3];
            v0[4] = color;
            *((unsigned char *)v0 + 0x14) = vtx_outcode(v0);
            v1[0] = *(int *)&x0;
            v1[1] = *(int *)&y0;
            ((float *)v1)[2] = pv[2];
            ((float *)v1)[3] = pv[3];
            v1[4] = color;
            *((unsigned char *)v1 + 0x14) = vtx_outcode(v1);
            memcpy(v2, v1, 0x20);
            ((float *)v2)[0] = ((float *)v2)[0] + DAT_005a9df3;
            *((unsigned char *)v2 + 0x14) = vtx_outcode(v2);
            made++;
            node += RP_SIZEW(0xa0);
        }
        *out_hit = hits;
        if (made != 0) {
            node -= RP_SIZEW(0xa0);
            start = ARENA_CUR;
            ARENA_CUR = start + made * RP_SIZE(0xa0);
            ARENA_CUR = ARENA_CUR + 0x1f;
            ARENA_CUR = (char *)((uintptr_t)ARENA_CUR & ~(uintptr_t)0x1f);
            if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit)
                fatal_error(&DAT_005a9dab);
            NODE(node)->next = 0;
            res.head = (RPoly *)start;
            res.tail = (RPoly *)node;
            return res;
        }
    }
    res = g_empty_list;
    return res;
}

/* per view: updates and draws the rain / snow of the player view; returns the new node list (empty if nothing drawn) */
/* 0x5448e0 */
RList weather_draw_view(int *view)
{
    RList list;
    int n, hit;

    list = g_empty_list;
    n = 0;
    hit = 0;
    if (view[0] == 0 && g_weather_kind != 0) {
        if ((&g_cam_dirty)[view[1]] != 0)
            weather_reset_view_particles(view);
        n = weather_zone_intensity(*(int *)((char *)camera_get_target_car(view[1]) + 0xf8));
        n = weather_apply_fade(n);
        if (g_glow_disable == 1)
            n = n / 2;
        if (g_glow_disable == 2)
            n = n / 4;
        weather_update_particles(view, n);
        n = (n * g_weather_pct) / 100;
        camview_apply_player_view(view);
        if (g_weather_kind != 0) {
            if (g_weather_kind < 2) {
                weather_check_view_state(view[1]);
                if (n != 0)
                    list = weather_draw_rain(view, n, &hit);
                weather_store_coverage_pct(hit, view[1]);
            } else if (g_weather_kind == 2 && n != 0) {
                list = weather_draw_snow(view, n);
            }
        }
        camview_apply_camera_view(view);
    }
    return list;
}

/* clears the node list, draws the splashes (not in detail level 2) and returns the list */
/* 0x544a40 */
RList weather_draw_splash_layer(int *view)
{
    RList r;

    rframe_clear_list();
    if (view[0] == 0 && g_weather_kind != 0) {
        if (g_glow_disable == 2)
            return rframe_get_list();
        camview_apply_player_view(view);
        if (g_weather_kind != 0 && (g_weather_kind < 2 || g_weather_kind == 2))
            weather_draw_splashes(view);
        camview_apply_camera_view(view);
        r = rframe_get_list();
    } else {
        r = rframe_get_list();
    }
    return r;
}
