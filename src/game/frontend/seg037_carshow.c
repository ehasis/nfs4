/* seg037: car showroom display (carshow_*): the light-row patterns, glow flares and the showroom car. */
#include "nfs4.h"
#include <string.h>
#include <math.h>

/* unnamed globals */

#define COL_DIM 0xff2f2f7f
#define COL_RED 0xffff0000
#define COL_WHITE 0xff9f9fff
#define COL_ON() (g_trackmode == 3 ? COL_RED : COL_WHITE)

/* light sequence entry: pattern function and its duration. The tables are in the data block (DAT_005b0528,
   DAT_005b0538, DAT_005b0590) with the i686 layout: the function through DPTR (ptr64) */
typedef int (*CsSeqFn)(int init);
typedef struct {
    DFIELD(CsSeqFn, fn);
    int duration;
} CsSeq;

/* 24 lamps, one lit dot (counter 0x671184) running around */
/* 0x445e90 */
int carshow_pattern_chase_dot(int init)
{
    int i, n;

    if (init == 0) {
        for (i = 0; i < 0x18; i++) {
            (&g_lamp_level)[i] = 0;
            (&g_lamp_color)[i] = 0xff5f5f9f;
        }
        n = (DAT_00671184 + 1) % 0x18;
        (&g_lamp_color)[DAT_00671184] = 0xff1f1f5f;
        DAT_00671184 = n;
    } else {
        n = 1;
        DAT_00671184 = 0;
    }
    return n;
}

/* two mirrored lit lamps (counter 0x671188, mod 12); other colours are left alone */
/* 0x445f10 */
int carshow_pattern_mirror_chase(int init)
{
    int i, n;

    if (init == 0) {
        for (i = 0; i < 0x18; i++)
            (&g_lamp_level)[i] = 0;
        (&g_lamp_color)[12 + DAT_00671188] = COL_ON();
        (&g_lamp_color)[11 - DAT_00671188] = COL_ON();
        n = (DAT_00671188 + 1) % 0xc;
        DAT_00671188 = n;
    } else {
        n = 1;
        DAT_00671188 = 0;
    }
    return n;
}

/* same with the dim colour at n and 23-n (counter 0x67118c, mod 12) */
/* 0x445fc0 */
int carshow_pattern_mirror_chase_dim(int init)
{
    int i, n;

    if (init == 0) {
        for (i = 0; i < 0x18; i++)
            (&g_lamp_level)[i] = 0;
        (&g_lamp_color)[DAT_0067118c] = 0xff2f2f7f;
        (&g_lamp_color)[23 - DAT_0067118c] = 0xff2f2f7f;
        n = (DAT_0067118c + 1) % 0xc;
        DAT_0067118c = n;
    } else {
        n = 1;
        DAT_0067118c = 0;
    }
    return n;
}

/* all lamps at level 3-counter/4; counters 0x671190 (mod 16) and 0x671194 (mod 4) */
/* 0x446040 */
unsigned int carshow_pattern_fade_down(int init)
{
    int i;
    unsigned int ret;

    if (init == 0) {
        for (i = 0; i < 0x18; i++) {
            (&g_lamp_level)[i] = 3 - DAT_00671190 / 4;
            if ((&g_lamp_level)[i] == 0)
                (&g_lamp_color)[i] = COL_DIM;
            else
                (&g_lamp_color)[i] = COL_ON();
        }
        DAT_00671190 = (DAT_00671190 + 1) % 0x10;
        if (DAT_00671190 == 0)
            DAT_00671194 = (DAT_00671194 + 1) % 4;
        ret = DAT_00671190 | DAT_00671194;
    } else {
        ret = 1;
        DAT_00671194 = 0;
        DAT_00671190 = 0;
    }
    return ret;
}

/* all lamps at level counter/4; counters 0x671198 (mod 16) and 0x67119c (mod 4) */
/* 0x446120 */
unsigned int carshow_pattern_fade_up(int init)
{
    int i;
    unsigned int ret;

    if (init == 0) {
        for (i = 0; i < 0x18; i++) {
            (&g_lamp_level)[i] = DAT_00671198 / 4;
            if ((&g_lamp_level)[i] == 0)
                (&g_lamp_color)[i] = COL_DIM;
            else
                (&g_lamp_color)[i] = COL_ON();
        }
        DAT_00671198 = (DAT_00671198 + 1) % 0x10;
        if (DAT_00671198 == 0)
            DAT_0067119c = (DAT_0067119c + 1) % 4;
        ret = DAT_00671198 | DAT_0067119c;
    } else {
        ret = 1;
        DAT_0067119c = 0;
        DAT_00671198 = 0;
    }
    return ret;
}

/* blend the two floats 0x6760c4/c8 toward the table entries by a 0..1 ramp (counter 0x6711a0,
   max 0x40), then run carshow_pattern_fade_up. The original ends with that call and leaves its EAX
   alone, so the sequence (carshow_run_light_sequence) sees the pattern's value: returned here (spec A10) */
/* 0x446200 */
unsigned int carshow_pattern_fade_up_blend(int init)
{
    CC_F32 float t;

    if (init == 0) {
        t = (float)DAT_006711a0 * DAT_00593055;
        if (t >= 0.0f) {
            if (t > 1.0f)
                t = 1.0f;
        } else {
            t = 0.0f;
        }
        g_blend_a = (&g_blend_tbl_a)[g_blend_idx] * t + (1.0f - t) * g_blend_a;
        DAT_006711a0 = DAT_006711a0 + 1;
        g_blend_b = (&g_blend_tbl_b)[g_blend_idx] * t + (1.0f - t) * g_blend_b;
        if (DAT_006711a0 < 0)
            DAT_006711a0 = 0;
        else if (DAT_006711a0 > 0x40)
            DAT_006711a0 = 0x40;
    } else {
        DAT_006711a0 = 0;
        g_blend_idx = (g_blend_idx + 1) % 4;
    }
    return carshow_pattern_fade_up(init);
}

/* two bright lamps sweeping toward each other (counters 0x6711a4 mod 24 and 0x6711a8 mod 3) */
/* 0x4462f0 */
unsigned int carshow_pattern_sweep(int init)
{
    int i;
    unsigned int ret;

    if (init == 0) {
        for (i = 0; i < 0x18; i++) {
            (&g_lamp_level)[i] = 0;
            if ((i + 0xc) % 0x18 == DAT_006711a4 || (i + 0xc) % 0x18 == 0x17 - DAT_006711a4)
                (&g_lamp_color)[i] = COL_ON();
            else
                (&g_lamp_color)[i] = COL_DIM;
        }
        DAT_006711a4 = (DAT_006711a4 + 1) % 0x18;
        if (DAT_006711a4 == 0)
            DAT_006711a8 = (DAT_006711a8 + 1) % 3;
        ret = DAT_006711a4 | DAT_006711a8;
    } else {
        ret = 1;
        DAT_006711a8 = 0;
        DAT_006711a4 = 0;
    }
    return ret;
}

/* two opposite bright lamps rotating (counters 0x6711ac mod 24 and 0x6711b0 mod 3); no name yet */
/* 0x4463e0 */
unsigned int carshow_pattern_rotate_pair(int init)
{
    int i;
    unsigned int ret;

    if (init == 0) {
        for (i = 0; i < 0x18; i++) {
            (&g_lamp_level)[i] = 0;
            if (DAT_006711ac == i || (DAT_006711ac + 0xc) % 0x18 == i)
                (&g_lamp_color)[i] = COL_ON();
            else
                (&g_lamp_color)[i] = COL_DIM;
        }
        DAT_006711ac = (DAT_006711ac + 1) % 0x18;
        if (DAT_006711ac == 0)
            DAT_006711b0 = (DAT_006711b0 + 1) % 3;
        ret = DAT_006711ac | DAT_006711b0;
    } else {
        ret = 1;
        DAT_006711b0 = 0;
        DAT_006711ac = 0;
    }
    return ret;
}

/* colour wipe across the lamp row between two colours of the table at 0x5b0500
   (counters 0x6711b4 mod 8, 0x6711b8 mod 24, colour index 0x6711bc) */
/* 0x4464c0 */
unsigned int carshow_pattern_color_wipe(int init)
{
    int w, n, t;
    unsigned int ret, c;

    if ((DAT_006711c0 & 1) == 0) {
        DAT_006711c0 |= 1;
        (&g_col_table)[0] = COL_ON();
    }
    if (init == 0) {
        w = (int)((DAT_006711b8 + DAT_006711b4 * 0x18) * 0x10000) / 0xc0;
        if (DAT_006711b4 == 7)
            w = 0x10000;
        c = vmath_lerp_argb((&g_col_table)[DAT_006711bc],
                (&g_col_table)[DAT_006711bc == 0], w);
        (&g_lamp_color)[DAT_006711b8] = c;
        c = vmath_lerp_argb((&g_col_table)[DAT_006711bc],
                (&g_col_table)[DAT_006711bc == 0], (w + 0x10000) >> 1);
        n = (DAT_006711b8 + 1) % 0x18;
        (&g_lamp_color)[n] = c;
        t = DAT_006711b8 + 2;
        DAT_006711b8 = n;
        (&g_lamp_color)[t % 0x18] = (&g_col_table)[DAT_006711bc];
        if (n == 0) {
            DAT_006711b4 = (DAT_006711b4 + 1) % 8;
            if (DAT_006711b4 == 0)
                DAT_006711bc = (DAT_006711bc == 0);
        }
        ret = DAT_006711b4 | DAT_006711b8 | DAT_006711bc;
    } else {
        (&g_col_table)[0] = COL_ON();
        DAT_006711b4 = 0;
        ret = 1;
        DAT_006711b8 = 0;
        (*(int *)&DAT_006711bc) = 0;
    }
    return ret;
}

/* all lamps pulse between the car colour and the dim colour (counters 0x6711c4 mod 4, 0x6711c8
   mod 32); on init reads the car colour from the HSV at 0x6760e0 */
/* 0x4466b0 */
unsigned int carshow_pattern_pulse_car_color(int init)
{
    int i, w, s;
    int hsv[4], rgb[4];
    unsigned int *pcol = &DAT_006711cc;

    if ((DAT_006711d0 & 1) == 0) {
        DAT_006711d0 |= 1;
        *pcol = COL_ON();
    }
    if (init != 0) {
        memcpy(hsv, &DAT_006760e0, 16);
        if (*(void **)&g_cs_obj == 0 || car3d_pick_car_color(*(void **)&g_cs_obj, (unsigned int *)hsv) == 0) {
            *pcol = COL_ON();
        } else {
            if (hsv[2] < 0x95)
                hsv[2] = 0x94;
            mrc_hsv_to_rgb(hsv, rgb);
            *pcol = (rgb[0] & 0xff) << 16 | 0xff000000 | (rgb[1] & 0xff) << 8 | (rgb[2] & 0xff);
        }
        DAT_006711c4 = 0;
        DAT_006711c8 = 0;
        return 1;
    }
    for (i = 0; i < 0x18; i++) {
        w = (int)(DAT_006711c8 << 0x10) / 0x1f;
        s = fx_sin(w / 2);
        (&g_lamp_color)[i] = vmath_lerp_argb(*pcol, COL_DIM, s);
    }
    DAT_006711c8 = (DAT_006711c8 + 1) % 0x20;
    if (DAT_006711c8 == 0)
        DAT_006711c4 = (DAT_006711c4 + 1) % 4;
    return DAT_006711c4 | DAT_006711c8;
}

/* like carshow_pattern_fade_up_blend (counter 0x6711d4, max 0x80) but runs the pulse pattern, whose
   value it returns too (the EAX of the original's last call, spec A10) */
/* 0x446870 */
unsigned int carshow_pattern_pulse_blend(int init)
{
    CC_F32 float t;

    if (init == 0) {
        t = (float)DAT_006711d4 * DAT_00593059;
        if (t >= 0.0f) {
            if (t > 1.0f)
                t = 1.0f;
        } else {
            t = 0.0f;
        }
        g_blend_a = (&g_blend_tbl_a)[g_blend_idx] * t + (1.0f - t) * g_blend_a;
        DAT_006711d4 = DAT_006711d4 + 1;
        g_blend_b = (&g_blend_tbl_b)[g_blend_idx] * t + (1.0f - t) * g_blend_b;
        if (DAT_006711d4 < 0)
            DAT_006711d4 = 0;
        else if (DAT_006711d4 > 0x80)
            DAT_006711d4 = 0x80;
    } else {
        DAT_006711d4 = 0;
        g_blend_idx = (g_blend_idx + 1) % 4;
    }
    return carshow_pattern_pulse_car_color(init);
}

/* run the current pattern of the sequence table (entries: function, duration); when its time is
   up call it with init=0 and, if it returns 0, advance to the next entry (wrapping at the end) */
/* 0x446960 */
void carshow_run_light_sequence(void)
{
    CsSeq *e;
    int now, idx;

    now = g_ticks;
    e = &(*(CsSeq * *)&g_seq_table)[g_seq_idx];
    if (g_seq_last + e->duration < now) {
        g_seq_last = now;
        if (DPTR(CsSeqFn, e->fn)(0) == 0) {
            if (DPTR(CsSeqFn, (*(CsSeq * *)&g_seq_table)[g_seq_idx + 1].fn) == NULL)
                idx = 0;
            else
                idx = g_seq_idx + 1;
            g_seq_idx = idx;
            DPTR(CsSeqFn, (*(CsSeq * *)&g_seq_table)[idx].fn)(1);
        }
    }
}

/* textured quad around a centre point: half extents l/r (x) and t/b (z) are added to the centre,
   the 4 corners are projected with `mat` and `trans` and drawn with the given colour */
/* 0x4469d0 */
void carshow_draw_billboard_quad(float l, float r, float t, float b, Vec3f trans, Vec3f ctr,
        unsigned int color, float *mat)
{
    float src[12];
    unsigned int v[4][8];

    src[0] = ctr.x - l;
    src[1] = ctr.y;
    src[2] = t + ctr.z;
    src[3] = r + ctr.x;
    src[4] = ctr.y;
    src[5] = t + ctr.z;
    src[6] = r + ctr.x;
    src[7] = ctr.y;
    src[8] = ctr.z - b;
    src[9] = ctr.x - l;
    src[10] = ctr.y;
    src[11] = ctr.z - b;
    clip_transform_project_verts(4, src, mat, &trans.x, (float *)v);
    v[0][4] = color;
    v[0][6] = 0;
    v[0][7] = 0;
    v[1][4] = color;
    v[1][6] = 0x3f800000;
    v[1][7] = 0;
    v[2][4] = color;
    v[2][6] = 0x3f800000;
    v[2][7] = 0x3f800000;
    v[3][4] = color;
    v[3][6] = 0;
    v[3][7] = 0x3f800000;
    clip_draw_quad(v[0], v[1], v[2], v[3]);
}

/* 3x3 matrix passed by value (9 floats on the stack) */
typedef struct {
    float m[9];
} CsMat3;

/* row vector times 3x3 matrix: out = v * m (sum order as in the original) */
static void cs_vec_mat(const float *v, const float *m, float *out)
{
    CC_F32 float x, y, z;

    x = v[0] * m[0] + v[1] * m[3] + v[2] * m[6];
    y = v[0] * m[1] + v[1] * m[4] + v[2] * m[7];
    z = v[0] * m[2] + v[1] * m[5] + v[2] * m[8];
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

/* Project the light position (a + b*m) to the screen, compare the direction to the camera with a
   threshold and ramp the two flare angles 0x6760fc / 0x676100 up or down with the frame time;
   writes the resulting rotation (rot_y(0x6760fc) then rot_x(0x676100)) to `out`. */
/* 0x446ae0 */
void carshow_update_flare_visibility(Vec3f a, Vec3f b, CsMat3 m, float *out)
{
    CC_F32 float now, dt;
    CC_F32 float w;
    CC_F32 float inv;
    CC_F32 float lc;
    CC_F32 float ang1, ang2;
    CC_F32 float scr[3];
    float d[3], tm[9], rot[9], bv[3];
    CC_F32 double r;

    now = (float)g_ticks * DAT_0059305d;
    dt = now - DAT_006711d8;
    DAT_006711d8 = now;
    bv[0] = b.x;
    bv[1] = b.y;
    bv[2] = b.z;
    cs_vec_mat(bv, m.m, bv);
    a.x = a.x + bv[0];
    a.y = a.y + bv[1];
    a.z = a.z + bv[2];
    w = a.z + DAT_00593061;
    if ((*(unsigned int *)&w & 0x7fffffff) == 0)
        r = 65535.0;
    else
        r = 1.0 / w;
    inv = (float)r;
    lc = inv;
    if ((*(unsigned int *)&lc & 0x7fffffff) == 0)
        lc = 1.5259022e-05f;
    scr[0] = ((float)cl_mouse_x - g_proj_ox) / (lc * g_lens_x);
    scr[1] = ((float)cl_mouse_y - g_proj_oy) / (lc * g_lens_y);
    scr[2] = 1.0f / lc;
    scr[1] = scr[1] + a.y;
    mat3_transpose(m.m, tm);
    d[0] = scr[0] - a.x;
    d[1] = scr[1] - a.y;
    d[2] = scr[2] - a.z;
    vec3_normalize(d, d);
    cs_vec_mat(d, tm, d);
    ang1 = (float)math_atan2(d[0], d[2]);
    if (!(scr[2] <= 0.0f) && !(fabs(ang1) >= DAT_00593065)) {
        if (ang1 > DAT_006760fc)
            DAT_006760fc = dt * DAT_0059306d + DAT_006760fc;
        if (ang1 < DAT_006760fc)
            DAT_006760fc = DAT_006760fc - dt * DAT_0059306d;
        ang2 = (float)math_atan2(-d[1], math_fpass(d[2] * d[2] + d[0] * d[0]));
        if (ang2 > DAT_00676100)
            DAT_00676100 = dt * DAT_0059306d + DAT_00676100;
        if (ang2 < DAT_00676100)
            DAT_00676100 = DAT_00676100 - dt * DAT_0059306d;
    } else {
        if (DAT_00676100 > 0.0f)
            DAT_00676100 = DAT_00676100 - dt * DAT_0059306d;
        if (DAT_00676100 < 0.0f)
            DAT_00676100 = dt * DAT_0059306d + DAT_00676100;
        if (DAT_006760fc > 0.0f)
            DAT_006760fc = DAT_006760fc - dt * DAT_0059306d;
        if (DAT_006760fc < 0.0f)
            DAT_006760fc = dt * DAT_0059306d + DAT_006760fc;
    }
    /* clamp both angles to their ranges */
    {
        CC_F32 float v = DAT_006760fc;
        CC_F32 float lo = DAT_00593075, hi = DAT_00593065;

        if (v < lo)
            v = lo;
        else if (v > hi)
            v = hi;
        DAT_006760fc = v;
        v = DAT_00676100;
        lo = DAT_0059307d;
        hi = DAT_00593079;
        if (v < lo)
            v = lo;
        else if (v > hi)
            v = hi;
        DAT_00676100 = v;
    }
    mat3_make_rot_y(rot, DAT_006760fc);
    mat3_rotate_x(rot, DAT_00676100, out);
}

/* Draw the showroom glow: a billboard at the light position, a car-sized billboard scaled by the
   car's extents and the lamp ring (192 quads of 4 ring points each, textured by lamp level). */
/* 0x446ed0 */
void carshow_draw_flares(char *obj)
{
    Vec3f pos, dir, ctr;
    float rot_x[9], rot_y[9], rot_xy[9], rot_t[9];
    CC_F32 float ax, ay;
    float v16[3];
    int i, a, b, c, d, grp;
    unsigned int *va, *vb, *vc, *vd;
    float *vert = &DAT_006723f4;            /* 384 projected vertices of 0x20 bytes */
#define VERT(n) ((unsigned int *)((char *)vert + (n) * 0x20))

    pos = *(Vec3f *)(obj + 0x98);
    ax = *(float *)(obj + 0xb0);
    ay = *(float *)(obj + 0xb4);
    carshow_run_light_sequence();
    mat3_make_rot_x(rot_x, ax);
    mat3_make_rot_y(rot_y, ay);
    mat3_mul(rot_y, rot_x, rot_xy);
    mat3_transpose(rot_xy, rot_t);
    dir.x = DAT_006760b8;
    dir.y = DAT_006760bc;
    dir.z = DAT_006760c0;
    cs_vec_mat(&dir.x, rot_t, v16);
    if ((g_render_flags & 1) == 0) {
        ctr.x = DAT_006760b8;
        ctr.y = 0.0f;
        ctr.z = DAT_006760c0;
        render_setstate(0xd, 0);
        render_setstate(1, DAT_006711ec);
        render_setstate(0x68, 1);
        carshow_draw_billboard_quad(3.5f, 3.5f, 3.5f, 3.5f, pos, ctr, 0x7fffffff, rot_x);
    }
    if (*(char **)PSLOT(MenuEntry, obj, 0x5c) != NULL) {
        char *mrc = *(char **)PSLOT(MenuEntry, obj, 0x5c);
        CC_F32 float l, r, t, bt, scale;
        int al;
        unsigned int col;

        l = *(float *)(mrc + 0x4c);
        r = *(float *)(mrc + 0x4c);
        bt = *(float *)(mrc + 0x54);
        t = *(float *)(mrc + 0x54);
        al = *(int *)(obj + 0xd4) * 0x100;
        if (al >= 0x10000)
            al = 0xffff;
        al = (int)((unsigned int)al >> 8 & 0xff);
        col = ((0x6f00ffu * (unsigned int)al) & 0xff00ff00u) | (((0xff00ffu * (unsigned int)al) >> 8) & 0x00ff00ffu);
        scale = *(float *)(mrc + 0x50);
        /* the original keeps the products unrounded (x87), so do them in double */
        if (v16[0] > 0.0f)
            l = (double)v16[0] * scale + l;
        else
            r = r - (double)v16[0] * scale;
        if (v16[2] > 0.0f)
            bt = (double)v16[2] * scale + bt;
        else
            t = t - (double)v16[2] * scale;
        render_setstate(0xd, 0);
        render_setstate(1, DAT_006711f0);
        render_setstate(0x68, 0);
        ctr.x = g_zero_vec;
        ctr.y = DAT_005c3a34;
        ctr.z = DAT_005c3a38;
        carshow_draw_billboard_quad(l, r, t, bt, pos, ctr, col, rot_xy);
    }
    clip_transform_project_verts(0x180, &DAT_006711f4, rot_xy, &pos.x, vert);
    for (i = 0; i < 0xc0; i++) {
        grp = i >> 3;
        a = i;
        b = (i + 1) % 0xc0;
        c = (i + 1) % 0xc0 + 0xc0;
        d = i + 0xc0;
        va = VERT(a);
        vb = VERT(b);
        vc = VERT(c);
        vd = VERT(d);
        va[4] = (&g_lamp_color)[grp];
        *(float *)&va[6] = (&DAT_006753f4)[a];
        *(float *)&va[7] = (&DAT_006759f4)[a];
        vb[4] = (&g_lamp_color)[grp];
        *(float *)&vb[6] = (&DAT_006753f4)[b];
        *(float *)&vb[7] = (&DAT_006759f4)[b];
        vc[4] = (&g_lamp_color)[grp];
        *(float *)&vc[6] = (&DAT_006753f4)[c];
        *(float *)&vc[7] = (&DAT_006759f4)[c];
        vd[4] = (&g_lamp_color)[grp];
        *(float *)&vd[6] = (&DAT_006753f4)[d];
        *(float *)&vd[7] = (&DAT_006759f4)[d];
        render_setstate(1, (&DAT_006711dc)[(&g_lamp_level)[grp]]);
        render_setstate(0x68, 1);
        if ((g_render_flags & 1) != 0)
            render_set_modulate_color((&g_lamp_color)[grp]);
        clip_draw_quad(va, vb, vc, vd);
    }
#undef VERT
}

/* queue the car's parts (body, wheels, windows...) with the given transforms and return the
   resulting draw list. p2/p4 are rotation/matrix pairs shared with p3 (translation); p5..p10 are the
   per-part rotation matrices (p6 body-ish, p7..p10 the wheels); p11 skips the first group when set. */
/* 0x447390 */
RList carshow_draw_car_parts(char *obj, float *p2, float *p3, float *p4, void *p5, void *p6, void *p7, void *p8, void *p9, void *p10, int p11)
{
    int env_tex, part;

#define CS_XFORM(ROT, M1, ENV)     mrc_transform_part(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), part, (ROT), (float *)((char *)*(Mrc **)PSLOT(MenuEntry, obj, 0x5c) + 0x120 + part * 12),             (M1), p3, NULL, NULL, (ENV))
    env_tex = g_car3d_tex_256;
    if (g_flag_7c3d38 == 0)
        env_tex = 0;
    mrc_reset_draw_list();
    if (p11 != 0 || (g_render_flags & 1) == 0) {
        part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_00593081));
        if (part >= 0)
            CS_XFORM(NULL, p4, 0);
        part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_00593085));
        if (part >= 0)
            CS_XFORM(p5, p4, 0);
        part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_00593089));
        if (part >= 0)
            CS_XFORM(p6, p2, 0);
        part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_0059308d));
        if (part >= 0)
            CS_XFORM(p6, p2, 0);
    }
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_00593092));
    if (part >= 0 && (*(char **)PSLOT(MenuEntry, obj, 0x114) == NULL || *(*(char **)PSLOT(MenuEntry, obj, 0x114) + part + 0x10) == 0))
        CS_XFORM(p6, p2, env_tex);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_00593097));
    if (part >= 0 && (*(char **)PSLOT(MenuEntry, obj, 0x114) == NULL || *(*(char **)PSLOT(MenuEntry, obj, 0x114) + part + 0x10) == 0))
        CS_XFORM(p6, p2, env_tex);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_0059309c));
    if (part >= 0)
        CS_XFORM(NULL, p4, env_tex);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930a0));
    if (part >= 0)
        CS_XFORM(NULL, p4, env_tex);
    if (g_render_mode != 0 && (part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930a4))) >= 0)
        CS_XFORM(NULL, p2, 0);
    if (g_render_mode != 0 && (part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930a9))) >= 0)
        CS_XFORM(NULL, p2, 0);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930ae));
    if (part >= 0)
        CS_XFORM(p8, p2, 0);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930b4));
    if (part >= 0)
        CS_XFORM(p7, p2, 0);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930ba));
    if (part >= 0)
        CS_XFORM(p10, p2, 0);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930c0));
    if (part >= 0)
        CS_XFORM(p9, p2, 0);
    part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930c6));
    if (part >= 0)
        CS_XFORM(p6, p2, env_tex);
    if (p11 == 0 && (part = (mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930ca))) >= 0)
        CS_XFORM(p6, p2, env_tex);
#undef CS_PART
#undef CS_XFORM
    return mrc_copy_draw_list_to_temp();
}

/* colour * (scale 0..255) per channel pair, the packed-multiply idiom of the original */
static unsigned int cs_scale_color(unsigned int c, unsigned int s)
{
    unsigned int hi = ((c & 0xff00ff00) >> 8) * s;
    unsigned int lo = (c & 0x00ff00ff) * s;

    return (hi & 0xff00ff00) | ((lo >> 8) & 0x00ff00ff);
}

typedef int (__stdcall *cs_setstate_fn)(int, intptr_t);
#define CS_THRASH_SETSTATE(a, b) (((cs_setstate_fn)p_THRASH_setstate)((a), (b)))

/* display draw callback installed at obj+0x110 by carshow_init: orientation and light direction,
   lighting set-up, body pass, optional mirrored (reflection) pass, then draws the queued lists */
/* 0x447980 */
int carshow_draw_car(char *obj)
{
    RList l_parts = g_empty_list;
    RList l_parts_mir = g_empty_list;
    RList l_all = g_empty_list;
    RList l_s = g_empty_list;
    RList l_s_mir = g_empty_list;
    RList l_all_mir = g_empty_list;
    float m_a[9], m_b[9], m_c[9], m_d[9], m_e[9];       /* orient matrices: parts p8, p7, p10, p9, p6 */
    float m_ry[9], m_rxy[9];
    float mrot[9];                                       /* car rotation */
    float m_flare[9];                                    /* flare rotation (p5) */
    float m_b8[9];                                       /* m_e * mrot */
    float m_mir[9];
    float pos[3], mpos[3];
    CC_F32 float step[3];
    float dir[3];
    int part, v, s;
    unsigned int c1, c2;
    Mrc *mrc;
    char *model;

    memcpy(m_a, &g_identity3, 36);
    memcpy(m_b, &g_identity3, 36);
    memcpy(m_c, &g_identity3, 36);
    memcpy(m_d, &g_identity3, 36);
    memcpy(m_e, &g_identity3, 36);
    mat3_make_rot_y(m_ry, g_blend_a);
    mat3_rotate_x(m_ry, g_blend_b, m_rxy);
    memcpy(&DAT_006760b8, &m_rxy[3], 12);       /* light direction */
    if (*(short *)(obj + 0xc8) == 0xb) {
        if (car3d_get_custom_car_id() == *(unsigned int *)(obj + 0xec))
            DAT_00676104 = g_s_val_b4c;
    } else if (*(short *)(obj + 0xc8) == 1) {
        if (g_cur_caridx == *(int *)(obj + 0xec))
            DAT_00676104 = g_s_val_b4c;
    } else if (*(short *)(obj + 0xc8) == 2) {
        if (g_s_carsel2 == *(int *)(obj + 0xec))
            DAT_00676104 = g_s_val_ba0;
    } else if (*(short *)(obj + 0xc8) == 8) {
        if (*(int *)(obj + 0xec) >= 5)
            DAT_00676104 = cardb_flag_0x200(*(int *)(obj + 0xec) - 5);
    } else if (*(short *)(obj + 0xc8) == 0xd) {
        if (*(int *)(obj + 0xec) == g_scenecar2)
            DAT_00676104 = cardb_flag_0x200(*(int *)(obj + 0xec));
    } else if (*(short *)(obj + 0xc8) == 0xc) {
        if (*(int *)(obj + 0xec) == g_car_mode12)
            DAT_00676104 = cardb_flag_0x200(*(int *)(obj + 0xec));
    } else {
        DAT_00676104 = 0;
    }
    memcpy(pos, obj + 0x98, 12);
    mat3_make_rot_x(mrot, *(float *)(obj + 0xb0));
    mat3_rotate_y(mrot, *(float *)(obj + 0xb4), mrot);
    mat3_rotate_z(mrot, *(float *)(obj + 0xb8), mrot);
    part = mrc_find_part_by_name(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), &DAT_005930ce);
    if (part >= 0) {
        if (*(short *)(obj + 0xcc) == 0) {
            memcpy(m_flare, &g_identity3, 36);
        } else {
            CsMat3 cm;
            Vec3f fa, fb;

            memcpy(&cm, mrot, 36);
            mrc = *(Mrc **)PSLOT(MenuEntry, obj, 0x5c);
            fb = *(Vec3f *)((char *)mrc + 0x120 + part * 12);
            fa = *(Vec3f *)pos;
            carshow_update_flare_visibility(fa, fb, cm, m_flare);
        }
    } else {
        /* the original leaves this matrix uninitialised (stack garbage); zeroed here */
        memset(m_flare, 0, 36);
    }
    mrc = *(Mrc **)PSLOT(MenuEntry, obj, 0x5c);
    {
        float sc = *(float *)((char *)mrc + 0x50);

        step[0] = mrot[3] * sc;
        step[1] = mrot[4] * sc;
        step[2] = mrot[5] * sc;
    }
    pos[0] = pos[0] + step[0];
    pos[1] = pos[1] + step[1];
    pos[2] = pos[2] + step[2];
    memcpy(obj + 0x8c, pos, 12);
    render_init_states();
    render_setstate(0x15, 0);
    mrc_init_light_defaults();
    mrc_set_lighting_mode(1);
    vec3_normalize(&DAT_006760b8, &DAT_006760b8);
    mrc_set_light_dir(&DAT_006760b8);
    mrc_set_ambient_color(0xffafafaf);
    mrc_set_override_texture(DAT_00741bb0);
    v = *(int *)(obj + 0xd4);
    mrc_set_poly_alphas((unsigned char)v, (unsigned char)(v >> 2));
    s = (int)((unsigned int)v << 8);
    if (s >= 0x10000)
        s = 0xffff;
    c1 = cs_scale_color(0xff9f9f9f, (unsigned int)s >> 8 & 0xff);
    s = (int)((unsigned int)*(int *)(obj + 0xd4) << 8);
    if (s >= 0x10000)
        s = 0xffff;
    c2 = cs_scale_color(0x7f7f7f7f, (unsigned int)s >> 8 & 0xff);
    mrc_set_poly_default_colors(c2, c1);
    mrc_set_backface_flip(0);
    model = *(char **)PSLOT(MenuEntry, obj, 0x114);
    if (model != NULL) {
        car3d_build_orient_matrix(model, m_a, m_b, m_c, m_d, m_e);
        if ((double)*(float *)(model + 0x74) > DAT_005930d5)
            car3d_spawn_exhaust_particle(*(Mrc **)PSLOT(MenuEntry, obj, 0x5c), mrot, pos);
    }
    mat3_mul(m_e, mrot, m_b8);
    l_parts = carshow_draw_car_parts(obj, mrot, pos, m_b8, m_flare, m_e, m_b, m_a, m_d, m_c, DAT_00676104);
    l_all = car3d_add_all_lights(obj, *(Mrc **)PSLOT(MenuEntry, obj, 0x5c), m_b8, pos, (unsigned char)*(int *)(obj + 0xd4));
    l_s = car3d_add_s_lights(obj, *(Mrc **)PSLOT(MenuEntry, obj, 0x5c), m_b8, pos, (unsigned char)*(int *)(obj + 0xd4));
    l_all = rframe_select_list_range(l_all, l_s);
    if (*(short *)(obj + 0xca) != 0 && (g_render_flags & 1) == 0) {
        mrc_set_ambient_color(0xff3f3f7f);
        memcpy(dir, &DAT_006760b8, 12);
        dir[1] = -DAT_006760bc;
        mrc_set_light_dir(dir);
        mrc_set_backface_flip(1);
        memcpy(m_mir, mrot, 36);
        *(unsigned int *)&m_mir[3] ^= 0x80000000u;
        *(unsigned int *)&m_mir[4] ^= 0x80000000u;
        *(unsigned int *)&m_mir[5] ^= 0x80000000u;
        memcpy(mpos, pos, 12);
        mpos[1] = mpos[1] - *(float *)((char *)*(Mrc **)PSLOT(MenuEntry, obj, 0x5c) + 0x50) * DAT_005930dd;
        mat3_mul(m_e, m_mir, m_b8);
        l_parts_mir = carshow_draw_car_parts(obj, m_mir, mpos, m_b8, m_flare, m_e, m_b, m_a, m_d, m_c, DAT_00676104);
        g_backface = 0;
        mrc_set_poly_alphas(0xff, 0x7f);
        l_s_mir = car3d_add_s_lights(obj, *(Mrc **)PSLOT(MenuEntry, obj, 0x5c), m_b8, mpos, (unsigned char)(*(int *)(obj + 0xd4) * 3 / 4));
        l_all_mir = car3d_add_all_lights(obj, *(Mrc **)PSLOT(MenuEntry, obj, 0x5c), m_b8, mpos, (unsigned char)(*(int *)(obj + 0xd4) * 3 / 4));
    }
    render_setstate(4, 0);
    render_run_draw_list((int *)l_s_mir.head);
    render_setstate(4, g_render_mode);
    CS_THRASH_SETSTATE(0x15, 0);
    if (g_render_mode == 0) {
        l_parts_mir = zsort_sort_poly_list(l_parts_mir);
        l_parts = zsort_sort_poly_list(l_parts);
    }
    render_run_draw_list((int *)l_parts_mir.head);
    render_setstate(4, 0);
    render_run_draw_list((int *)l_all_mir.head);
    render_setstate(4, g_render_mode);
    CS_THRASH_SETSTATE(0x15, 0);
    render_setstate(4, 0);
    carshow_draw_flares(obj);
    render_setstate(4, g_render_mode);
    CS_THRASH_SETSTATE(0x15, 0);
    render_run_draw_list((int *)l_parts.head);
    render_setstate(4, 0);
    render_run_draw_list((int *)l_all.head);
    render_setstate(4, g_render_mode);
    CS_THRASH_SETSTATE(0x15, 0);
    rframe_reset_arena();
    render_set_states_default_c();
    return 0;
}

/* set up the showroom: draw callback, light sequence table by pattern set, textures, circles */
/* 0x4481b0 */
void carshow_init(void *obj, unsigned int pattern_set)
{
    int i;
    unsigned int *fsh;
    CC_F32 float ang;
    float *ring = &DAT_006711f4;       /* 2 x 192 points (x, y=0, z) */
    float *u = &DAT_006753f4;
    float *u2 = &DAT_006756f4;
    float *vv = &DAT_006759f4;
    float *vv2 = &DAT_00675cf4;

    g_blend_b = (&g_blend_tbl_b)[0];
    g_blend_idx = 0;
    g_blend_a = (&g_blend_tbl_a)[0];
    *(void **)PSLOT(MenuEntry, obj, 0x110) = (void *)carshow_draw_car;   /* carshow_draw_car (pointer slot) */
    *(void **)&g_cs_obj = obj;   /* pointer slot (int in datasyms.tsv) */
    if (pattern_set < 1)
        (*(CsSeq * *)&g_seq_table) = (CsSeq *)NFS4_BLK(DAT_005b0528);
    else if (pattern_set <= 1)
        (*(CsSeq * *)&g_seq_table) = (CsSeq *)NFS4_BLK(DAT_005b0538);
    else if (pattern_set == 2)
        (*(CsSeq * *)&g_seq_table) = (CsSeq *)NFS4_BLK(DAT_005b0590);
    else
        (*(CsSeq * *)&g_seq_table) = (CsSeq *)NFS4_BLK(DAT_005b0528);
    g_seq_idx = 0;
    g_seq_last = g_ticks;
    DPTR(CsSeqFn, (*(CsSeq * *)&g_seq_table)[g_seq_idx].fn)(1);
    fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930e1));
    thrashed_create_texture_from_image(&DAT_006711dc, fsh, 0x20, 7);
    fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930e6));
    thrashed_create_texture_from_image(&DAT_006711e0, fsh, 0x20, 7);
    fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930eb));
    thrashed_create_texture_from_image(&DAT_006711e4, fsh, 0x20, 7);
    fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930f0));
    thrashed_create_texture_from_image(&DAT_006711e8, fsh, 0x20, 7);
    fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930f5));
    thrashed_create_texture_from_image(&DAT_006711ec, fsh, 0x40, 7);
    if ((g_render_flags & 1) != 0) {
        fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930fa));
        thrashed_create_texture_from_image(&DAT_006711f0, fsh, 0x40, 3);
    } else {
        fsh = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, &DAT_005930ff));
        thrashed_create_texture_from_image(&DAT_006711f0, fsh, 0x40, 7);
    }
    for (i = 0; i < 0x18; i++) {
        (&g_lamp_color)[i] = COL_DIM;
        (&g_lamp_level)[i] = 0;
    }
    ang = 0.0f;
    for (i = 0; i < 0xc0; i++) {
        ring[i * 3] = (float)(-sin_rev(ang) * DAT_00593109);
        ring[i * 3 + 2] = (float)(cos_rev(ang) * DAT_00593109);
        ring[i * 3 + 1] = 0;
        ring[(i + 0xc0) * 3] = (float)(-sin_rev(ang) * DAT_0059310d);
        ring[(i + 0xc0) * 3 + 2] = (float)(cos_rev(ang) * DAT_0059310d);
        ring[(i + 0xc0) * 3 + 1] = 0;
        u[i] = (float)(i % 8) * DAT_00593111;
        u2[i] = (float)(i % 8) * DAT_00593111;
        ((int *)vv)[i] = 0;
        vv2[i] = 1.0f;
        ang = ang + DAT_00593105;
    }
}
