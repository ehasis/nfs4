/* seg097: rotating 3D car widget of the frontend menus (car3d_*): loads 3dobj.fsh, builds light glow
   quads, draws the car / diamond model with the mrc_* code, handles drag-spin, camera path and the
   asynchronous load of the car from the .viv archives. The widget is an untyped record accessed by
   raw offsets (W*() macros below). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

/* ---- raw widget / record access ---- */
#define WI(w, o)  (*(int *)((char *)(w) + (o)))
#define WU(w, o)  (*(unsigned int *)((char *)(w) + (o)))
#define WS(w, o)  (*(short *)((char *)(w) + (o)))
#define WB(w, o)  (*(unsigned char *)((char *)(w) + (o)))
#define WF(w, o)  (*(float *)((char *)(w) + (o)))
/* pointer fields (layout slots, symbols/ptr64; spec R09b): WP of the widget, an Obj3d entry of the menu
   (MenuEntryObj3d: model 0x5c, mirror model 0x60, camera path 0x64/0x68, model file 0xf8, texture file 0xfc,
   load state 0x108, load callback 0x10c, draw callback 0x110, car physics record 0x114); SP of its load state
   (Car3dLoadState, mem_alloc(0x1a0): viv directory 0x188, model 0x18c, texture 0x190, fedata.fsh 0x194) */
#define WP(w, o)  (*(void **)PSLOT(MenuEntryObj3d, w, o))
#define SP(s, o)  (*(void **)PSLOT(Car3dLoadState, s, o))

/* Mrc.dummy_pos / part_pos are declared [3][N] in nfs4_types.h but are really N x vec3 (12-byte stride) */
#define DUMMY_POS(m, k) (((float *)(m)->dummy_pos) + 3 * (k))
#define PART_POS(m, k)  (((float *)(m)->part_pos) + 3 * (k))

/* ---- globals ---- */
/* pointer slots of the data block (spec R09a, symbols/ptr64): the render arena's cursor and base are ints there */
#define ARENA_CUR       (*(char **)&g_arena_cursor)
#define ARENA_BASE      (*(char **)&g_node_base)


/* ---- helpers ---- */

/* outcode of a projected vertex v[0..3] = (sx, sy, z, 1/z): 0x10 behind/far, 1/2 left/right, 4/8 below/above;
   the original compares the float bit patterns as signed ints */
static unsigned char outcode(const float *v)
{
    unsigned int w = ((const unsigned int *)v)[3];
    unsigned int y, x;
    unsigned char c;

    if ((w & 0x80000000) == 0 && (int)w < g_clip_zmax) {
        c = 0;
        y = ((const unsigned int *)v)[1];
        if ((y & 0x80000000) == 0 && (int)y >= g_oc_ymin) {
            if ((int)y > g_oc_ymax)
                c = 4;
        } else {
            c = 8;
        }
        x = ((const unsigned int *)v)[0];
        if ((x & 0x80000000) == 0 && (int)x >= g_oc_xmin) {
            if ((int)x > g_oc_xmax)
                c |= 2;
        } else {
            c |= 1;
        }
    } else {
        c = 0x10;
    }
    return c;
}

/* clamp a rounded float to 0..255 (the original rounds with fistp up to three times) */
#define CLAMP_BYTE(f) (cc_fistp(f) < 0 ? 0 : (cc_fistp(f) > 0xff ? 0xff : cc_fistp(f)))

/* scale the ARGB colour `c` by `flag` (0..255) the way the game does: both channel pairs at once */
static unsigned int scale_color(unsigned int c, int a)
{
    unsigned int m = (unsigned int)(a << 8);

    if ((int)m >= 0x10000)
        m = 0xffff;
    m = (m >> 8) & 0xff;
    return (((c & 0xff00ff00) >> 8) * m & 0xff00ff00) | (((c & 0x00ff00ff) * m >> 8) & 0x00ff00ff);
}

/* darken a 256x256 ARGB image (16-byte header) by max(r,g,b)/256 per channel, alpha kept */
/* 0x4b3180 */
void car3d_darken_image_by_max_channel(unsigned int *image)
{
    unsigned int *p = image + 4;
    int i, j;
    unsigned int r, g, b, m1, m;

    for (i = 0; i < 0x100; i++) {
        for (j = 0; j < 0x100; j++) {
            r = (int)*p >> 16 & 0xff;
            g = (int)*p >> 8 & 0xff;
            b = *p & 0xff;
            m1 = b;
            if (b < g)
                m1 = g;
            m = r;
            if (r <= m1) {
                m = b;
                if (b < g)
                    m = g;
            }
            *p = ((int)*p >> 0x18) << 0x18 | ((int)(r * m) >> 8) << 0x10 | ((int)(g * m) >> 8) << 8 |
                 (int)(b * m) >> 8;
            p++;
        }
    }
}

/* load "<dir 0xb>3dobj.fsh" once */
/* 0x4b32c0 */
void car3d_load_3dobj_archive(void)
{
    char path[264];
    char *dir;

    if (g_car3d_3dobj_archive == 0) {
        dir = main_get_dir_string(0xb);
        sprintf(path, "%s3dobj.fsh", dir);
        g_car3d_3dobj_archive = file_load_alloc(path, 0x10);
    }
}

/* create the light/glow/exhaust textures from the entries of 3dobj.fsh */
/* 0x4b3320 */
void car3d_create_light_textures(void)
{
    unsigned int *img;
    int fmt;
    int tmp[2];

    DAT_00741bb0 = 0;
    g_car3d_glow_tex = 0;
    g_car3d_car_tex = 0;
    g_car3d_exhaust_tex = 0;
    g_car3d_tex_256 = 0;
    if (g_car3d_3dobj_archive != 0) {
        img = (unsigned int *)(fsh_find_entry_by_tag(g_car3d_3dobj_archive, (int *)&DAT_0059873e));
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            car3d_darken_image_by_max_channel(img);
        g_car3d_tex_256 = 0;
        if (((*(unsigned int *)&g_render_flags) & 1) == 0)
            fmt = 7;
        else
            fmt = 4;
        thrashed_create_texture_from_image(&g_car3d_tex_256, img, 0x100, fmt);
        img = (unsigned int *)(fsh_find_entry_by_tag(g_car3d_3dobj_archive, (int *)&DAT_00598743));
        if (img == 0 || (short)img[1] != 0x20 || *(short *)((char *)img + 6) != 0x20) {
            g_car3d_glow_tex = 0;
        } else {
            thrashed_create_texture_from_image(tmp, img, 0x20, 0);
            g_car3d_glow_tex = tmp[0];
            DAT_00741bc0 = 0xc;
        }
        if (g_trackmode == 4) {
            img = (unsigned int *)(fsh_find_entry_by_tag(g_car3d_3dobj_archive, (int *)&DAT_00598748));
            DAT_00741bb0 = 0;
            if (img != 0 && (short)img[1] == 0x40 && *(short *)((char *)img + 6) == 0x40) {
                if (((*(unsigned int *)&g_render_flags) & 1) == 0)
                    fmt = 7;
                else
                    fmt = 4;
                thrashed_create_texture_from_image(&DAT_00741bb0, img, 0x40, fmt);
            }
            img = (unsigned int *)(fsh_find_entry_by_tag(g_car3d_3dobj_archive, (int *)&DAT_0059874d));
            g_car3d_exhaust_tex = 0;
            if (img != 0 && (short)img[1] == 0x20 && *(short *)((char *)img + 6) == 0x20)
                thrashed_create_texture_from_image(&g_car3d_exhaust_tex, img, 0x20, 7);
        }
    }
}

/* free the 3dobj.fsh image */
/* 0x4b34e0 */
void car3d_free_3dobj_archive(void)
{
    if (g_car3d_3dobj_archive != 0) {
        mem_free(g_car3d_3dobj_archive);
        g_car3d_3dobj_archive = 0;
    }
}

/* forget the light textures */
/* 0x4b3520 */
void car3d_clear_light_textures(void)
{
    DAT_00741bb0 = 0;
    g_car3d_glow_tex = 0;
    g_car3d_car_tex = 0;
    g_car3d_tex_256 = 0;
}

/* the glow quad node in the render arena: the RPoly header, then 4 vertices of 0x20 (on i686 at +0x40; on x86-64
   past the header's block of pointers, PSIZE(RPoly) = 0x50, so the vertices do not overlap it) */
#define GLOW_VTX (PSIZE(RPoly) + 0x20)

/* project (x,y,z) and build a camera-facing glow quad of the given size/colour in the render arena;
   returns the node or NULL when culled */
/* 0x4b3560 */
RPoly *car3d_build_glow_quad(float x, float y, float z, unsigned int color, float size)
{
    float pt[8];
    CC_F32 float inv;
    unsigned char oc;
    unsigned char *node, *start;
    float *v0, *v1, *v2, *v3;
    CC_F32 float sx, sy, rot, s, c;

    if (g_car3d_glow_tex == 0 || 0.0f >= size || 0.0f >= z)
        return 0;
    if ((*(unsigned int *)&z & 0x7fffffff) == 0)
        *(unsigned int *)&z = 0x37800080;
    inv = 1.0f / z;
    pt[3] = inv;
    pt[0] = g_proj_ox + g_lens_x * inv * x;
    pt[1] = g_proj_oy + g_lens_y * inv * y;
    pt[2] = z;
    *(unsigned int *)&pt[4] = color;
    pt[5] = pt[6] = pt[7] = 0.0f;   /* the original leaves pt[5] (above the outcode byte), pt[6], pt[7] uninitialised */
    oc = outcode(pt);
    if (oc != 0)
        return 0;
    start = (unsigned char *)ARENA_CUR;
    node = start;
    ARENA_CUR = (char *)(((uintptr_t)start + (GLOW_VTX + 0x9f)) & ~(uintptr_t)0x1f);
    if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit) {
        fatal_error(&DAT_00598752);
        return 0;
    }
    sx = g_lens_x * inv * size;
    sy = g_lens_y * inv * size;
    v0 = (float *)(start + GLOW_VTX);
    v1 = (float *)(start + (GLOW_VTX + 0x20));
    v2 = (float *)(start + (GLOW_VTX + 0x40));
    v3 = (float *)(start + (GLOW_VTX + 0x60));
    rot = x / z;
    rot = (1.0f + rot) * DAT_00598772;
    *(short *)(node + 4) = 0;
    *(RPoly **)PSLOT(RPoly, node, 0x0) = 0;      /* next */
    *(short *)(node + 6) = 1;
    *(void **)PSLOT(RPoly, node, 0x18) = &g_glow_handle;
    *(float **)PSLOT(RPoly, node, 0x8) = v0;
    *(float **)PSLOT(RPoly, node, 0xc) = v1;
    *(float **)PSLOT(RPoly, node, 0x10) = v2;
    *(float **)PSLOT(RPoly, node, 0x14) = v3;
    *(unsigned int *)(node + 0x1c) = *(unsigned int *)&pt[2];   /* depth */
    memcpy(v3, pt, 0x20);
    memcpy(v2, v3, 0x20);
    memcpy(v1, v2, 0x20);
    memcpy(v0, v1, 0x20);
    s = sin_rev(rot) * sx;
    c = cos_rev(rot) * sy;
    v0[0] = v0[0] - s;
    v0[1] = v0[1] + c;
    v1[0] = v1[0] + c;
    v1[1] = v1[1] + s;
    v2[0] = v2[0] + s;
    v2[1] = v2[1] - c;
    v3[0] = v3[0] - c;
    v3[1] = v3[1] - s;
    *((unsigned char *)v0 + 0x14) = outcode(v0);
    *((unsigned char *)v1 + 0x14) = outcode(v1);
    *((unsigned char *)v2 + 0x14) = outcode(v2);
    *((unsigned char *)v3 + 0x14) = outcode(v3);
    return (RPoly *)node;
}

/* out = matrix * dummy_pos[index] + (tx,ty,tz); returns index < num_dummies */
/* 0x4b3a20 */
int car3d_transform_light_point(Mrc *model, int index, float *out, float *matrix, float tx, float ty, float tz)
{
    float *p;
    CC_F32 float x, y, z;
    CC_F32 float r[3];

    if (index < model->num_dummies) {
        p = DUMMY_POS(model, index);
        x = p[0];
        y = p[1];
        z = p[2];
        r[0] = x * matrix[0] + y * matrix[3] + z * matrix[6];
        r[1] = x * matrix[1] + y * matrix[4] + z * matrix[7];
        r[2] = x * matrix[2] + y * matrix[5] + z * matrix[8];
        out[0] = r[0] + tx;
        out[1] = r[1] + ty;
        out[2] = r[2] + tz;
        return 1;
    }
    return 0;
}

/* append a built glow quad to the list */
static void append_glow(RList *list, float *p, unsigned int color, float size)
{
    RPoly *poly;
    RList r;

    poly = car3d_build_glow_quad(p[0], p[1], p[2], color, size);
    if (poly != 0) {
        r = rframe_make_list_range(poly);
        *list = rframe_select_list_range(*list, r);
    }
}

/* headlight glow (light kind 'H') */
/* 0x4b3af0 */
void car3d_add_headlight_glow(RList *list, Mrc *model, float *matrix, float *pos, int index, unsigned char flag,
                              unsigned int color, float scale)
{
    float p[3], d[3];
    CC_F32 float lo, k, v, t, sz, gf, a;
    CC_F32 double g;
    int ia;
    unsigned int col;

    if (!car3d_transform_light_point(model, index, p, matrix, pos[0], pos[1], pos[2]))
        return;
    lo = -0.2f;
    k = 0.8333333f;
    d[0] = p[0] - pos[0];
    d[1] = p[1] - pos[1];
    d[2] = p[2] - pos[2];
    vec3_normalize(d, d);
    v = -d[2];
    if (mrc_find_part_by_name(model, &DAT_00598776) >= 0) {
        lo = 0.2f;
        k = 1.25f;
    }
    if (v > lo) {
        v = v - lo;
        v = v * k;
        if (DAT_0059877a > v)
            t = 0.25f;
        else
            t = v;
        sz = t * DAT_00598782 * DAT_0059878a * scale;
        if (v > DAT_00598792)
            g = 1.0;
        else
            g = v * DAT_0059879a;
        gf = g;
        a = gf * DAT_005987a2 * DAT_005987a6;
        ia = CLAMP_BYTE(a);
        col = color | ia << 24;
        col = scale_color(col, flag);
        append_glow(list, p, col, sz);
    }
}

/* tail / brake light glow: also used for the 'P' lights with the constants at +0x70 */
static void tail_glow(RList *list, Mrc *model, float *matrix, float *pos, int index, unsigned char flag,
                      unsigned int color, float scale, const char *kb)
{
    float p[3], d[3];
    CC_F32 float v;
    CC_F32 float t, sz, gf, a;
    CC_F32 double g;
    int ia;
    unsigned int col;

    if (!car3d_transform_light_point(model, index, p, matrix, pos[0], pos[1], pos[2]))
        return;
    d[0] = p[0] - pos[0];
    d[1] = p[1] - pos[1];
    d[2] = p[2] - pos[2];
    vec3_normalize(d, d);
    v = -d[2];
    if (*(int *)&v > 0x3ecccccd) {
        v = v + (*(float *)(kb));
        v = v * (*(double *)(kb + 8));
        if (v > (*(double *)(kb + 0x10)))
            g = 1.0;
        else
            g = v * (*(double *)(kb + 0x18));
        gf = g;
        if ((*(float *)(kb + 0x20)) > v)
            t = 0.25f;
        else
            t = v;
        sz = t * (*(double *)(kb + 0x28)) * (*(double *)(kb + 0x30)) * scale;
        a = gf * (*(float *)(kb + 0x38)) * (*(float *)(kb + 0x3c));
        ia = CLAMP_BYTE(a);
        col = color | ia << 24;
        col = scale_color(col, flag);
        append_glow(list, p, col, sz);
    }
}

/* 0x4b3d20 */
void car3d_add_tail_light_glow(RList *list, Mrc *model, float *matrix, float *pos, int index, unsigned char flag,
                               unsigned int color, float scale)
{
    tail_glow(list, model, matrix, pos, index, flag, color, scale, (const char *)&DAT_005987aa);
}

/* turn-signal / blinking light glow (light kind 'S'): blink phase from the tick and the digits in the name */
/* 0x4b3f30 */
void car3d_add_signal_light_glow(RList *list, Mrc *model, float *matrix, float *pos, int index, unsigned char flag,
                                 unsigned int color, float scale)
{
    float p[3];
    CC_F32 float ph, size, al;
    CC_F32 double w, t;
    int half, off, period, ia;
    unsigned int col;
    char *name;

    half = g_ticks >> 1;
    if (!car3d_transform_light_point(model, index, p, matrix, pos[0], pos[1], pos[2]))
        return;
    name = model->dummy_names[index].text;
    if (((&g_ctype_tbl)[(unsigned char)(name[6] + 1)] & 0x20) != 0)
        off = (unsigned char)name[6] - 0x30;
    else
        off = 0;
    off = off * 3;
    if (((&g_ctype_tbl)[(unsigned char)(name[5] + 1)] & 0x20) != 0)
        period = 1 << ((unsigned char)name[5] - 0x30 & 0x1f);
    else
        period = 1 << 5;
    ph = (float)((half + off) % period) / (float)period;
    ph = ph * DAT_005987ea;
    if (1.0 < ph)
        ph = DAT_005987f2 - ph;
    if (((&g_ctype_tbl)[(unsigned char)(name[3] + 1)] & 0xc0) != 0 && name[3] == 'O') {
        t = ph;
        if (DAT_005987fa >= t)
            t = DAT_005987fa;
        size = t * DAT_00598802 * scale;
        al = ph * DAT_0059880a;
        ia = CLAMP_BYTE(al);
    } else {
        w = 1.0 - ph;
        t = w;
        if (DAT_005987fa >= w)
            t = DAT_005987fa;
        size = t * DAT_00598802 * scale;
        al = (1.0 - ph) * DAT_00598812;
        ia = CLAMP_BYTE(al);
    }
    col = color | ia << 24;
    col = scale_color(col, flag);
    append_glow(list, p, col, size);
}

/* 0x4b4210 */
void car3d_add_p_light_glow(RList *list, Mrc *model, float *matrix, float *pos, int index, unsigned char flag,
                            unsigned int color, float scale)
{
    tail_glow(list, model, matrix, pos, index, flag, color, scale, (const char *)&DAT_0059881a);
}

/* colour of a light by the letter at name[1] (B blue, R red, O orange, W white, Y yellow) */
static unsigned int light_color(unsigned char c)
{
    unsigned int col = 0xffffff;

    if (c < 0x52) {
        if (c > 0x41) {
            if (c < 0x43)
                col = 0xff;
            else if (c == 0x4f)
                col = 0xe4a400;
        }
    } else if (c < 0x53) {
        col = 0xff0000;
    } else if (c > 0x56) {
        if (c < 0x58)
            col = 0xffffff;
        else if (c == 0x59)
            col = 0xffff00;
    }
    return col;
}

/* glow quads for the 'S' lights of the model; returns the new list range */
/* 0x4b4420 */
RList car3d_add_s_lights(void *widget, Mrc *model, float *matrix, float *pos, unsigned char flag)
{
    RList list;
    int i, digit;
    unsigned int col;
    CC_F32 float scale;
    char *name;

    list = *(&g_empty_list);
    for (i = 0; i < model->num_dummies; i++) {
        col = 0xffffff;
        if (WP(widget, 0x114) == 0 || *((char *)WP(widget, 0x114) + i) == 0) {
            name = model->dummy_names[i].text;
            if (((&g_ctype_tbl)[(unsigned char)(name[4] + 1)] & 0x20) != 0)
                digit = (unsigned char)name[4] - 0x30;
            else
                digit = 5;
            scale = (float)digit * DAT_0059885a;
            col = light_color((unsigned char)name[1]);
            if (name[0] == 'S')
                car3d_add_signal_light_glow(&list, model, matrix, pos, i, flag, col, scale);
        }
    }
    return list;
}

/* glow quads for the headlights / tail lights / P lights of the model */
/* 0x4b45a0 */
RList car3d_add_all_lights(void *widget, Mrc *model, float *matrix, float *pos, unsigned char flag)
{
    RList list;
    int i, digit;
    unsigned int col;
    CC_F32 float scale;
    char *name;
    int kind;

    list = *(&g_empty_list);
    for (i = 0; i < model->num_dummies; i++) {
        col = 0xffffff;
        scale = 1.0f;
        name = model->dummy_names[i].text;
        kind = (unsigned char)name[0];
        if (WP(widget, 0x114) == 0 || *((char *)WP(widget, 0x114) + i) == 0) {
            if (((&g_ctype_tbl)[(unsigned char)(name[4] + 1)] & 0x20) != 0)
                digit = (unsigned char)name[4] - 0x30;
            else
                digit = 5;
            scale = (float)digit * DAT_0059885e;
            col = light_color((unsigned char)name[1]);
            if (kind == 'H')
                car3d_add_headlight_glow(&list, model, matrix, pos, i, flag, col, scale);
            if (kind == 'T' || kind == 'B')
                car3d_add_tail_light_glow(&list, model, matrix, pos, i, flag, col, scale);
            if (kind == 'P')
                car3d_add_p_light_glow(&list, model, matrix, pos, i, flag, col, scale);
        }
    }
    return list;
}

/* puff of exhaust smoke at the back of the car (variant of the car from the car DB) */
/* 0x4b4780 */
void car3d_spawn_exhaust_particle(Mrc *model, float *matrix, float *pos)
{
    int particle[17];
    CC_F32 float zoff = 0.0f;      /* the original leaves this uninitialised for a variant above 2 */
    float v[3];
    CC_F32 float off[3];
    unsigned int variant = 0;
    int car = g_cur_caridx;

    memcpy(particle, &DAT_005b9318, 0x44);
    if (car >= 0 && car <= 0x31)
        variant = (unsigned char)cardb_get_field_3b9(car);
    if (variant == 0)
        zoff = model->dims[2] * DAT_00598862;
    else if (variant < 2)
        zoff = -model->dims[2] * DAT_0059886a;
    else if (variant == 2)
        zoff = -model->dims[2] * DAT_00598862;
    v[0] = 0;
    v[1] = 0;
    v[2] = zoff;
    off[0] = v[0] * matrix[0] + v[1] * matrix[3] + v[2] * matrix[6];
    off[1] = v[0] * matrix[1] + v[1] * matrix[4] + v[2] * matrix[7];
    off[2] = v[0] * matrix[2] + v[1] * matrix[5] + v[2] * matrix[8];
    *(float *)&particle[7] = rand_step_keep_arg();
    *(float *)&particle[1] = pos[0] + off[0];
    *(float *)&particle[2] = pos[1] + off[1];
    *(float *)&particle[3] = pos[2] + off[2];
    particle[12] = g_car3d_exhaust_tex;
    fxpart_spawn(particle);
}

/* clamp a float between lo and hi (the original: below lo gives lo, above hi gives hi) */
#define CLAMPF(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

/* wheel rotation matrices (angles at model+0x60..0x6c) and the body pitch/roll matrix `out` from the
   values at model+0x50..0x5c; `model` is the car's physics-side record (raw offsets) */
/* 0x4b48b0 */
void car3d_build_orient_matrix(void *model, float *m0, float *m1, float *m2, float *m3, float *out)
{
    CC_F32 float a = 0.0f, b = 0.0f;
    float rz[9], rx[9];
    CC_F32 float lo, hi;

    if (model == 0)
        return;
    if ((WU(model, 0x60) & 0x7fffffff) != 0)
        mat3_make_rot_z(m0, WF(model, 0x60) * DAT_00598872);
    if ((WU(model, 0x64) & 0x7fffffff) != 0)
        mat3_make_rot_z(m1, WF(model, 0x64) * DAT_00598872);
    if ((WU(model, 0x68) & 0x7fffffff) != 0)
        mat3_make_rot_z(m3, WF(model, 0x68) * DAT_00598872);
    if ((WU(model, 0x6c) & 0x7fffffff) != 0)
        mat3_make_rot_z(m2, WF(model, 0x6c) * DAT_00598872);
    if (WF(model, 0x50) > WF(model, 0x54))
        a = WF(model, 0x50) * DAT_0059887a + a;
    else
        a = a - WF(model, 0x54) * DAT_0059887a;
    if (WF(model, 0x5c) > WF(model, 0x58))
        a = WF(model, 0x5c) * DAT_0059887a + a;
    else
        a = a - WF(model, 0x58) * DAT_0059887a;
    if (WF(model, 0x50) > WF(model, 0x5c))
        b = WF(model, 0x50) * DAT_0059887e + b;
    else
        b = b - WF(model, 0x5c) * DAT_0059887e;
    if (WF(model, 0x54) > WF(model, 0x58))
        b = WF(model, 0x54) * DAT_0059887e + b;
    else
        b = b - WF(model, 0x58) * DAT_0059887e;
    hi = DAT_00598882;
    lo = DAT_00598886;
    b = CLAMPF(b, lo, hi);
    hi = DAT_0059888a;
    lo = DAT_0059888e;
    a = CLAMPF(a, lo, hi);
    mat3_make_rot_z(rz, b);
    mat3_make_rot_x(rx, a);
    mat3_mul(rz, rx, out);
}

/* camera path animation: interpolate between 28-byte keyframes (position, rotation, duration at +0x18) */
/* 0x4b4ad0 */
void car3d_animate_camera_path(void *widget)
{
    int tick = g_ticks;
    float *pk, *pn;
    int rem, dur;
    CC_F32 float s, s1;
    CC_F32 float d0, d1, d2;

    if (WP(widget, 0x68) == 0) {
        WP(widget, 0x68) = WP(widget, 0x64);
        WI(widget, 0x6c) = *(int *)((char *)WP(widget, 0x68) + 0x18) + tick;
    }
    pk = (float *)WP(widget, 0x68);
    pn = pk + 7;
    if (*(int *)(pn + 6) == 0)
        pn = (float *)WP(widget, 0x64);
    rem = WI(widget, 0x6c) - tick;
    if (rem <= 0) {
        WP(widget, 0x68) = pn;
        WI(widget, 0x6c) = *(int *)(pn + 6) + tick;
    } else {
        dur = *(int *)((char *)WP(widget, 0x68) + 0x18);
        if (dur == 0)
            return;
        if (dur < rem)
            rem = dur;
        s = (float)rem / (float)*(int *)((char *)WP(widget, 0x68) + 0x18);
        s = sin_rev(s * DAT_00598892);
        s1 = 1.0f - s;
        d0 = pn[3] - pk[3];
        d1 = pn[4] - pk[4];
        d2 = pn[5] - pk[5];
        if (*(int *)&d0 > 0x3f000000)
            d0 = d0 + DAT_0059889a;
        if (*(int *)&d1 > 0x3f000000)
            d1 = d1 + DAT_0059889a;
        if (*(int *)&d2 > 0x3f000000)
            d2 = d2 + DAT_0059889a;
        if (d0 < DAT_0059889e)
            d0 = 1.0f + d0;
        if (d1 < DAT_0059889e)
            d1 = 1.0f + d1;
        if (d2 < DAT_0059889e)
            d2 = 1.0f + d2;
        WF(widget, 0xb0) = s1 * d0 + pk[3];
        WF(widget, 0xb4) = s1 * d1 + pk[4];
        WF(widget, 0xb8) = s1 * d2 + pk[5];
        WF(widget, 0x98) = pk[0] * s + pn[0] * s1;
        WF(widget, 0x9c) = pk[1] * s + pn[1] * s1;
        WF(widget, 0xa0) = pk[2] * s + pn[2] * s1;
    }
}

/* mouse drag spin (polled every 4 ticks): the horizontal drag turns the car and sets its spin speed */
/* 0x4b4d00 */
void car3d_update_drag_spin(void *widget, int active)
{
    int tick = g_ticks;
    CC_F32 float dd;

    if (WI(widget, 0xe0) + 4 <= tick) {
        WI(widget, 0xe0) = tick;
        if (WS(widget, 0xcc) != 0) {
            if (mouse_poll_click_key() == 0xd && WB(widget, 0x104) == 0) {
                if (active != 0 && WB(widget, 0xd0) == 0) {
                    WB(widget, 8) |= 0x20;
                    WS(widget, 0xd2) = (short)cl_mouse_x;
                    WB(widget, 0xd0) = 1;
                    WI(widget, 0xc0) = 0;
                }
                if (WB(widget, 0xd0) != 0) {
                    dd = (float)(cl_mouse_x - ((int)WI(widget, 0xd0) >> 16)) * DAT_005988a2;
                    WF(widget, 0xb4) = WF(widget, 0xb4) - dd;
                    WF(widget, 0xc0) = -(dd * DAT_005988a6) * DAT_005988aa;
                    WS(widget, 0xd2) = (short)cl_mouse_x;
                    return;
                }
            } else {
                WB(widget, 8) &= 0xdf;
                WB(widget, 0xd0) = 0;
            }
        }
    }
}

/* screen-space bounding rect (top, left, width, height as shorts) of the model's bounding box, projected
   at the widget position (+0x8c) with the widget rotation (+0xb0..0xb8) */
/* 0x4b4e30 */
void car3d_compute_screen_bounds(void *widget, short *rect)
{
    char *mdl = (char *)WP(widget, 0x5c);
    float pos[3];
    CC_F32 float sp[8];
    CC_F32 float inv;
    float m[9];
    float c[24], t[24];
    float sv[8][8];
    CC_F32 float minx, maxx, miny, maxy;
    CC_F32 float X, Y, Z;
    int i;

    pos[0] = WF(widget, 0x8c);
    pos[1] = WF(widget, 0x90);
    pos[2] = WF(widget, 0x94);
    if ((*(unsigned int *)&pos[2] & 0x7fffffff) == 0)
        *(unsigned int *)&pos[2] = 0x37800080;
    inv = 1.0f / pos[2];
    sp[3] = inv;
    sp[0] = g_proj_ox + g_lens_x * inv * pos[0];
    sp[1] = g_proj_oy + g_lens_y * inv * pos[1];
    sp[2] = pos[2];
    minx = maxx = sp[0];
    miny = maxy = sp[1];
    mat3_make_rot_x(m, WF(widget, 0xb0));
    mat3_rotate_y(m, WF(widget, 0xb4), m);
    mat3_rotate_z(m, WF(widget, 0xb8), m);
    X = WF(mdl, 0x4c);
    Y = WF(mdl, 0x50);
    Z = WF(mdl, 0x54);
    c[0] = -X;  c[1] = Y;   c[2] = Z;
    c[3] = X;   c[4] = Y;   c[5] = Z;
    c[6] = X;   c[7] = Y;   c[8] = -Z;
    c[9] = -X;  c[10] = Y;  c[11] = -Z;
    c[12] = -X; c[13] = -Y; c[14] = Z;
    c[15] = X;  c[16] = -Y; c[17] = Z;
    c[18] = X;  c[19] = -Y; c[20] = -Z;
    c[21] = -X; c[22] = -Y; c[23] = -Z;
    mat3_xform_vec3_array_add(8, c, m, pos, t);
    for (i = 0; i < 8; i++) {
        if ((*(unsigned int *)&t[i * 3 + 2] & 0x7fffffff) == 0)
            *(unsigned int *)&t[i * 3 + 2] = 0x37800080;
        inv = 1.0f / t[i * 3 + 2];
        sv[i][3] = inv;
        sv[i][0] = g_proj_ox + g_lens_x * inv * t[i * 3];
        sv[i][1] = g_proj_oy + g_lens_y * inv * t[i * 3 + 1];
        sv[i][2] = t[i * 3 + 2];
        *((unsigned char *)&sv[i][5]) = outcode(sv[i]);
    }
    for (i = 0; i < 8; i++) {
        if (sv[i][0] > maxx)
            maxx = sv[i][0];
        if (sv[i][0] < minx)
            minx = sv[i][0];
        if (sv[i][1] > maxy)
            maxy = sv[i][1];
        if (sv[i][1] < miny)
            miny = sv[i][1];
    }
    rect[0] = (short)(int)miny;
    rect[1] = (short)(int)minx;
    rect[2] = (short)(int)(maxx - minx);
    rect[3] = (short)(int)(maxy - miny);
}

/* ---- more globals ---- */
#define K_PART_TMP       ((float *)&DAT_00741b9c)

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* transform one part of a model with the given matrices (the callers ignore the double result) */
#define TPART(model, part, rot0, pos0, m1, t1, env) \
    mrc_transform_part((model), (part), (rot0), (pos0), (m1), (t1), 0, K_PART_TMP, (env))

/* draw callback (widget+0x110) of the car modes: lit car with wheels, mirror image, glow quads */
/* 0x4b5330 */
int car3d_draw_car(void *widget)
{
    float light[3];
    float mw[4][9];         /* wheel matrices FL, FR, RL, RR (identity unless set by the orient matrix) */
    float m4[9];            /* body pitch/roll matrix */
    float c4[9];            /* widget rotation */
    float e8[9];            /* m4 * c4 */
    float a0[9];            /* c4 with the second row negated (mirror image) */
    float pos2[3];
    RList lmain, lrefl, llights, ls;
    int tex256, special, part, alpha, k;
    Mrc *mdl;

    memcpy(light, &DAT_005b93e8, 12);
    lmain = *(&g_empty_list);
    lrefl = *(&g_empty_list);
    llights = *(&g_empty_list);
    ls = *(&g_empty_list);
    memcpy(pos2, (char *)widget + 0x98, 12);
    for (k = 0; k < 4; k++)
        memcpy(mw[k], (&g_identity3), 36);
    memcpy(m4, (&g_identity3), 36);
    tex256 = g_car3d_tex_256;
    if (g_flag_7c3d38 == 0)
        tex256 = 0;
    if (WI(widget, 0xec) >= 0) {
        mat3_make_rot_x(c4, WF(widget, 0xb0));
        mat3_rotate_y(c4, WF(widget, 0xb4), c4);
        mat3_rotate_z(c4, WF(widget, 0xb8), c4);
        render_init_states();
        render_setstate(0x15, 0);
        mrc_init_light_defaults();
        mrc_set_lighting_mode(1);
        vec3_normalize(light, light);
        mrc_set_light_dir(light);
        mrc_set_ambient_color(0xffafafaf);
        mrc_set_override_texture(DAT_00741bb0);
        mrc_set_poly_default_colors(scale_color(0x7f7f7f7f, WI(widget, 0xd4)), scale_color(0xff9f9f9f, WI(widget, 0xd4)));
        mrc_set_backface_flip(0);
        if (WP(widget, 0x114) != 0) {
            car3d_build_orient_matrix(WP(widget, 0x114), mw[0], mw[1], mw[2], mw[3], m4);
            if (WF(WP(widget, 0x114), 0x74) > DAT_00598912 && WB(widget, 0x104) == 0)
                car3d_spawn_exhaust_particle((Mrc *)WP(widget, 0x5c), c4, (float *)((char *)widget + 0x98));
        }
        mat3_mul(m4, c4, e8);
        memcpy(a0, c4, 36);
        ((unsigned int *)a0)[3] ^= 0x80000000;
        ((unsigned int *)a0)[4] ^= 0x80000000;
        ((unsigned int *)a0)[5] ^= 0x80000000;
        memcpy(pos2, (char *)widget + 0x98, 12);
        mdl = (Mrc *)WP(widget, 0x5c);
        pos2[1] = pos2[1] - WF(mdl, 0x50) * DAT_0059891a;
        mrc_reset_draw_list();
        mrc_set_poly_alphas((unsigned char)WI(widget, 0xd4), (unsigned char)(WI(widget, 0xd4) >> 2));
        if (g_edit_align == 0 || (g_flag_5b04e0 != 0 && g_flag_66197c == 0)) {
            if (WS(widget, 0xc8) == 0xb) {
                int car = car3d_lookup_car_index(widget);
                if (cardb_flag_0x200(car) != 0 || (cardb_flag_0x100(car) != 0 && cardb_get_user_value_a(car, 0) != 0))
                    special = 1;
                else
                    special = 0;
            } else {
                special = cardb_flag_0x200(WI(widget, 0xec));
            }
            if (special != 0 || ((*(unsigned int *)&g_render_flags) & 1) == 0) {
                part = mrc_find_part_by_name(mdl, &DAT_005988b2);
                if (part >= 0)
                    TPART(mdl, part, 0, PART_POS(mdl, part), e8, (float *)((char *)widget + 0x98), 0);
                part = mrc_find_part_by_name(mdl, &DAT_005988b6);
                if (part >= 0)
                    TPART(mdl, part, 0, PART_POS(mdl, part), e8, (float *)((char *)widget + 0x98), 0);
                part = mrc_find_part_by_name(mdl, &DAT_005988ba);
                if (part >= 0)
                    TPART(mdl, part, m4, PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), 0);
            }
            part = mrc_find_part_by_name(mdl, &DAT_005988be);
            if (part >= 0)
                TPART(mdl, part, m4, PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), tex256);
            if (special == 0) {
                part = mrc_find_part_by_name(mdl, &DAT_005988c2);
                if (part >= 0)
                    TPART(mdl, part, m4, PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), tex256);
            }
            part = mrc_find_part_by_name(mdl, &DAT_005988c6);
            if (part >= 0 && (WP(widget, 0x114) == 0 || *((char *)WP(widget, 0x114) + part + 0x10) == 0))
                TPART(mdl, part, m4, PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), tex256);
            part = mrc_find_part_by_name(mdl, &DAT_005988cb);
            if (part >= 0 && (WP(widget, 0x114) == 0 || *((char *)WP(widget, 0x114) + part + 0x10) == 0))
                TPART(mdl, part, m4, PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), tex256);
            part = mrc_find_part_by_name(mdl, &DAT_005988d0);
            if (part >= 0)
                TPART(mdl, part, 0, PART_POS(mdl, part), e8, (float *)((char *)widget + 0x98), tex256);
            part = mrc_find_part_by_name(mdl, &DAT_005988d4);
            if (part >= 0)
                TPART(mdl, part, 0, PART_POS(mdl, part), e8, (float *)((char *)widget + 0x98), tex256);
            part = mrc_find_part_by_name(mdl, &DAT_005988d8);
            if (part >= 0)
                TPART(mdl, part, mw[0], PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), 0);
            part = mrc_find_part_by_name(mdl, &DAT_005988de);
            if (part >= 0)
                TPART(mdl, part, mw[1], PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), 0);
            part = mrc_find_part_by_name(mdl, &DAT_005988e4);
            if (part >= 0)
                TPART(mdl, part, mw[2], PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), 0);
            part = mrc_find_part_by_name(mdl, &DAT_005988ea);
            if (part >= 0)
                TPART(mdl, part, mw[3], PART_POS(mdl, part), c4, (float *)((char *)widget + 0x98), 0);
            lmain = mrc_get_draw_list();
            mrc_reset_draw_list();
            if ((g_edit_align == 0 || g_flag_66197c != 0) && WS(widget, 0xca) != 0 && ((*(unsigned int *)&g_render_flags) & 1) == 0) {
                alpha = (WI(widget, 0xd4) * 0x9b) / 256;
                mrc_set_poly_alphas((unsigned char)alpha, (unsigned char)(alpha >> 2));
                mrc_set_ambient_color(0xff4f5f7f);
                ((unsigned int *)light)[1] ^= 0x80000000;
                mrc_set_light_dir(light);
                mrc_set_backface_flip(1);
                part = mrc_find_part_by_name(mdl, &DAT_005988f0);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, tex256);
                part = mrc_find_part_by_name(mdl, &DAT_005988f4);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
                part = mrc_find_part_by_name(mdl, &DAT_005988fa);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
                part = mrc_find_part_by_name(mdl, &DAT_00598900);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
                part = mrc_find_part_by_name(mdl, &DAT_00598906);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
                part = mrc_find_part_by_name(mdl, &DAT_0059890c);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
                mrc_set_backface_flip(0);
                mrc_set_poly_alphas(0xff, 0x7f);
                lrefl = mrc_get_draw_list();
            }
            if (g_edit_align == 0 || (g_flag_5b04e0 == 0 && g_flag_66197c == 0))
                llights = car3d_add_all_lights(widget, mdl, c4, (float *)((char *)widget + 0x98), WB(widget, 0xd4));
            ls = car3d_add_s_lights(widget, mdl, c4, (float *)((char *)widget + 0x98), WB(widget, 0xd4));
            llights = rframe_select_list_range(llights, ls);
            if (g_render_mode == 0) {
                lrefl = zsort_sort_poly_list(lrefl);
                lmain = zsort_sort_poly_list(lmain);
                lmain = rframe_select_list_range(lrefl, lmain);
            } else {
                lmain = rframe_select_list_range(lrefl, lmain);
            }
        }
        render_run_draw_list((int *)lmain.head);
        render_setstate(4, 0);
        render_run_draw_list((int *)llights.head);
        render_setstate(4, g_render_mode);
        rframe_reset_arena();
        render_set_states_default_c();
    }
    return 0;
}

/* draw callback (widget+0x110) of the non-car modes: the track pieces and the diamond, with a mirror pass */
/* 0x4b5fe0 */
int car3d_draw_diamond_model(void *widget)
{
    float light[3];
    float rot[9], a0[9];
    float pos2[3], light2[3];
    char *tracks[5];
    RList lmain, lx, ly;
    int fx, i, part;
    unsigned char alpha;
    Mrc *mdl;

    memcpy(light, &DAT_005b93f4, 12);
    lmain = *(&g_empty_list);
    lx = *(&g_empty_list);
    ly = *(&g_empty_list);
    memcpy(tracks, &DAT_005b9400, sizeof(tracks));   /* 5 names of the mirror (R09b T06) */
    (void)lx;
    if (WI(widget, 0xec) >= 0) {
        if (g_playing == 0) {
            WS(widget, 0xcc) = 1;
        } else {
            WS(widget, 0xcc) = 0;
            WB(widget, 0xd0) = 0;
            WF(widget, 0xc0) = WF(widget, 0xc0) * DAT_00598932;
            if (fabs(WF(widget, 0xc0)) < DAT_0059893a)
                WI(widget, 0xc0) = 0;
        }
        mat3_make_rot_x(rot, WF(widget, 0xb0));
        mat3_rotate_y(rot, WF(widget, 0xb4), rot);
        mat3_rotate_z(rot, WF(widget, 0xb8), rot);
        render_init_states();
        render_setstate(0x15, 0);
        mrc_init_light_defaults();
        mrc_set_backface_flip(0);
        mrc_set_lighting_mode(1);
        vec3_normalize(light, light);
        mrc_set_ambient_color(0xffafafaf);
        mrc_set_poly_alphas((unsigned char)WI(widget, 0xd4), (unsigned char)(WI(widget, 0xd4) >> 1));
        mrc_reset_draw_list();
        fx = fx_sin((unsigned int)((g_ticks % 0x200) << 6));
        if (fx < 0)
            fx = 0;
        else if (fx > 0x10000)
            fx = 0x10000;
        memcpy(a0, rot, 36);
        ((unsigned int *)a0)[3] ^= 0x80000000;
        ((unsigned int *)a0)[4] ^= 0x80000000;
        ((unsigned int *)a0)[5] ^= 0x80000000;
        memcpy(pos2, (char *)widget + 0x98, 12);
        mdl = (Mrc *)WP(widget, 0x5c);
        pos2[1] = pos2[1] - WF(mdl, 0x50) * DAT_00598942;
        memcpy(light2, light, 12);
        ((unsigned int *)light2)[1] ^= 0x80000000;
        if (WS(widget, 0xca) != 0 && ((*(unsigned int *)&g_render_flags) & 1) == 0) {
            mrc_set_backface_flip(1);
            mrc_set_ambient_color(0xff1f1f3f);
            mrc_set_light_dir(light2);
            for (i = 0; i < 5; i++) {
                if (i == g_seg)
                    alpha = WB(widget, 0xd4);
                else if (g_seg == 0)
                    alpha = WB(widget, 0xd4);
                else if (g_playing == 0)
                    alpha = WB(widget, 0xd4);
                else
                    alpha = (unsigned char)(WI(widget, 0xd4) >> 2);
                mrc_set_poly_alphas(alpha, alpha);
                part = mrc_find_part_by_name((Mrc *)WP(widget, 0x60), tracks[i]);
                if (part >= 0)
                    TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
            }
            mrc_set_poly_alphas(WB(widget, 0xd4), WB(widget, 0xd4));
            part = mrc_find_part_by_name((Mrc *)WP(widget, 0x60), &DAT_00598922);
            if (part >= 0)
                TPART((Mrc *)WP(widget, 0x60), part, 0, PART_POS(mdl, part), a0, pos2, 0);
        }
        mrc_set_backface_flip(0);
        mrc_set_ambient_color(0xffffffff);
        mrc_set_light_dir(light);
        for (i = 0; i < 5; i++) {
            if (i == g_seg)
                alpha = WB(widget, 0xd4);
            else if (g_seg == 0)
                alpha = WB(widget, 0xd4);
            else if (g_playing == 0)
                alpha = WB(widget, 0xd4);
            else
                alpha = (unsigned char)(WI(widget, 0xd4) >> 2);
            mrc_set_poly_alphas(alpha, alpha);
            part = mrc_find_part_by_name(mdl, tracks[i]);
            if (part >= 0)
                TPART(mdl, part, 0, PART_POS(mdl, part), rot, (float *)((char *)widget + 0x98), 0);
        }
        mrc_set_ambient_color(vmath_lerp_argb(0xff00ff7f, 0xffffffff, fx));
        mrc_set_poly_alphas(WB(widget, 0xd4), WB(widget, 0xd4));
        part = mrc_find_part_by_name(mdl, &DAT_0059892a);
        if (part >= 0)
            TPART(mdl, part, 0, PART_POS(mdl, part), rot, (float *)((char *)widget + 0x98), 0);
        lmain = mrc_get_draw_list();
        render_run_draw_list((int *)lmain.head);
        render_setstate(4, 0);
        render_run_draw_list((int *)ly.head);
        render_setstate(4, g_render_mode);
        rframe_reset_arena();
        render_set_states_default_c();
    }
    return 0;
}

/* per-frame update of the widget: async load step, spin / camera path, draw callback, bounds */
/* 0x4b64f0 */
int car3d_update(void *widget, int active)
{
    int tick, i;
    CC_F32 float elapsed, a;
    unsigned int color;

    if (WS(widget, 0xc8) == 8 && g_opt_d04 == 0) {
        WI(widget, 0xe8) = -1;
        if (WP(widget, 0xf8) != 0) {
            mrc_free_object((Mrc *)WP(widget, 0xf8));
            WP(widget, 0xf8) = 0;
            WP(widget, 0x5c) = 0;
        }
    } else {
        car3d_step_async_load(widget);
        if (WP(widget, 0x5c) != 0) {
            if (WB(widget, 0x106) != 0) {
                WB(widget, 0x106) = 0;
                car3d_init_model_and_textures(widget);
            }
            tick = g_ticks;
            if (WI(widget, 0xd8) == 0)
                WI(widget, 0xd8) = tick;
            elapsed = (float)(tick - WI(widget, 0xd8));
            WI(widget, 0xd8) = tick;
            if (WP(widget, 0x64) == 0) {
                car3d_update_drag_spin(widget, active);
                a = fabs(WF(widget, 0xc0));
                if (fabs(WF(widget, 0x84) * DAT_0059894a) < a) {
                    for (i = 0; i < (int)elapsed; i++)
                        WF(widget, 0xc0) = WF(widget, 0xc0) * DAT_0059894e;
                }
                if (g_edit_align == 0) {
                    if (WB(widget, 0xd0) == 0) {
                        WF(widget, 0xb0) = elapsed * WF(widget, 0xbc) * DAT_00598952 + WF(widget, 0xb0);
                        WF(widget, 0xb4) = elapsed * WF(widget, 0xc0) * DAT_00598952 + WF(widget, 0xb4);
                        WF(widget, 0xb8) = elapsed * WF(widget, 0xc4) * DAT_00598952 + WF(widget, 0xb8);
                    }
                } else {
                    if (g_flag_5b04e0 != 0 && g_flag_66197c == 0)
                        color = 0xff00ff00;
                    else
                        color = 0xff000000;
                    thrashed_fill_rect_hgradient_wh(0, 0, 0x27f, 0x1df, color);
                    WF(widget, 0xb4) = DAT_00661978;
                }
            } else {
                car3d_animate_camera_path(widget);
            }
            memcpy((char *)widget + 0x8c, (char *)widget + 0x98, 12);
            if (WP(widget, 0x110) != 0)
                ((int (*)(void *))WP(widget, 0x110))(widget);
            car3d_update_bounds(widget);
        }
    }
    return 0;
}

/* unused widget table slot: returns 0 */
/* 0x4b6760 */
int car3d_return_zero(void)
{
    return 0;
}

/* 0 = nothing to show, 2 = loading, 5 = idle, 6 = being dragged */
/* 0x4b67a0 */
int car3d_get_load_mode(void *widget)
{
    if (WP(widget, 0x64) != 0 || (WS(widget, 0xc8) == 8 && g_opt_d04 == 0))
        return 0;
    if (WB(widget, 0x104) == 0 && WB(widget, 0x103) == 0) {
        if (WB(widget, 0xd0) != 0)
            return 6;
        return 5;
    }
    return 2;
}

/* flag the widget rect as dirty and recompute it (or clear it when there is no model) */
/* 0x4b6820 */
int car3d_update_bounds(void *widget)
{
    WB(widget, 8) |= 8;
    if ((WS(widget, 0xc8) == 8 && g_opt_d04 == 0) || WP(widget, 0x5c) == 0) {
        WS(widget, 0x26) = 0;
        WS(widget, 0x28) = 0;
        WS(widget, 0x2a) = 0;
        WS(widget, 0x2c) = 0;
    } else {
        car3d_compute_screen_bounds(widget, (short *)((char *)widget + 0x26));
        if (WS(widget, 0xcc) != 0)
            WB(widget, 8) &= 0xf7;
    }
    return 0;
}

/* load-step callback of the widget: always ready */
/* 0x4b68b0 */
int car3d_return_true(void)
{
    return 1;
}

/* unused widget table slot: returns its argument */
/* 0x4b68e0 */
int car3d_return_arg(int x)
{
    return x;
}

/* reset the widget state, choose the draw callback by mode and start the first load */
/* 0x4b6900 */
void car3d_init_widget(void *widget)
{
    int r;
    void *p;

    WB(widget, 8) |= 0x10;
    WP(widget, 0x114) = 0;
    WP(widget, 0x10c) = (void *)(uintptr_t)car3d_return_true;
    memcpy((char *)widget + 0x98, (char *)widget + 0xa4, 12);
    if (((WS(widget, 0xc8) < 1 || WS(widget, 0xc8) > 3) && (WS(widget, 0xc8) < 8 || WS(widget, 0xc8) > 10)) &&
        (WS(widget, 0xc8) != 0xb && WS(widget, 0xc8) != 0xc && WS(widget, 0xc8) != 0xd))
        WP(widget, 0x110) = (void *)(uintptr_t)car3d_draw_diamond_model;
    else
        WP(widget, 0x110) = (void *)(uintptr_t)car3d_draw_car;
    if (WS(widget, 0x70) == 0)
        WP(widget, 0x64) = 0;
    else if (WP(widget, 0x64) == 0)
        WP(widget, 0x64) = (void *)&DAT_005b935c;
    WI(widget, 0xf4) = 0;
    WI(widget, 0xd4) = 0xff;
    WB(widget, 0x106) = 0;
    WB(widget, 0x104) = 0;
    WB(widget, 0x103) = 0;
    WB(widget, 0x105) = 1;
    WB(widget, 0xd0) = 0;
    WS(widget, 0x26) = -1;
    WS(widget, 0x28) = -1;
    WS(widget, 0x2a) = 0;
    WS(widget, 0x2c) = 0;
    WB(widget, 8) |= 8;
    WI(widget, 0xe8) = -1;
    WI(widget, 0xec) = -1;
    WI(widget, 0xf0) = 0;
    WI(widget, 0xe4) = -1;
    WB(widget, 0x107) = 0;
    if (WP(widget, 0x108) != 0) {
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        mem_free(WP(widget, 0x108));
        WP(widget, 0x108) = 0;
    }
    if (WP(widget, 0xf8) != 0) {
        mrc_free_object((Mrc *)WP(widget, 0xf8));
        WP(widget, 0xf8) = 0;
        WP(widget, 0x5c) = 0;
    }
    if (WP(widget, 0x60) != 0) {
        mrc_free_object((Mrc *)WP(widget, 0x60));
        WP(widget, 0x60) = 0;
    }
    if (WP(widget, 0xfc) != 0) {
        mem_free(WP(widget, 0xfc));
        WP(widget, 0xfc) = 0;
    }
    p = mem_alloc(&DAT_0059895a, PSIZE(Car3dLoadState), 0x10);
    WP(widget, 0x108) = p;
    if (WP(widget, 0x108) != 0) {
        WI(widget, 0xf4) = mrc_alloc_texture(0x100, 0x100);
        if (WI(widget, 0xf4) != 0) {
            memset(WP(widget, 0x108), 0, PSIZE(Car3dLoadState));
            WB(widget, 0x103) = 1;
            do {
                r = car3d_step_async_load(widget);
                if (WB(widget, 0x104) == 0 || r == 0)
                    break;
                HL_IDLE();                  /* headless: the load steps on the timer dispatch */
            } while (WI(WP(widget, 0x108), 0x19c) != 8);
        }
        WF(widget, 0xb0) = WF(widget, 0x74) * DAT_00598962;
        WF(widget, 0xb4) = WF(widget, 0x78) * DAT_00598962;
        WF(widget, 0xb8) = WF(widget, 0x7c) * DAT_00598962;
        WF(widget, 0xbc) = WF(widget, 0x80) * DAT_00598962;
        WF(widget, 0xc0) = WF(widget, 0x84) * DAT_00598962;
        WF(widget, 0xc4) = DAT_00598962 * WF(widget, 0x88);
        if (g_edit_align != 0) {
            if (WS(widget, 0xc8) != 5)
                WI(widget, 0x9c) = 0x3f3d70a4;
            WI(widget, 0xbc) = 0;
            WI(widget, 0xc0) = 0;
            WI(widget, 0xc4) = 0;
        }
        memcpy((char *)widget + 0x8c, (char *)widget + 0xa4, 12);
        WI(widget, 0xd8) = 0;
        WI(widget, 0xe0) = 0;
        WI(widget, 0xdc) = 0;
    }
}

/* unused widget table slot: returns its argument */
/* 0x4b6cf0 */
int car3d_return_arg2(int x)
{
    return x;
}

/* remember the camera in globals and release everything the widget owns */
/* 0x4b6d10 */
void car3d_close_widget(void *widget)
{
    DAT_00741b84 = WI(widget, 0x98);
    DAT_00741b88 = WI(widget, 0x9c);
    DAT_00741b8c = WI(widget, 0xa0);
    (*(int *)&DAT_00741b90) = WI(widget, 0xb0);
    (*(int *)&DAT_00741b94) = WI(widget, 0xb4);
    (*(int *)&DAT_00741b98) = WI(widget, 0xb8);
    vmath_wrap_unit_float(&DAT_00741b90);
    vmath_wrap_unit_float(&DAT_00741b94);
    vmath_wrap_unit_float(&DAT_00741b98);
    WB(widget, 8) &= 0xdf;
    WB(widget, 0xd0) = 0;
    if (WP(widget, 0x108) != 0) {
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        mem_free(WP(widget, 0x108));
        WP(widget, 0x108) = 0;
    }
    if (WP(widget, 0xf8) != 0) {
        mrc_free_object((Mrc *)WP(widget, 0xf8));
        WP(widget, 0xf8) = 0;
        WP(widget, 0x5c) = 0;
    }
    if (WP(widget, 0x60) != 0) {
        mrc_free_object((Mrc *)WP(widget, 0x60));
        WP(widget, 0x60) = 0;
    }
    if (WP(widget, 0xfc) != 0) {
        mem_free(WP(widget, 0xfc));
        WP(widget, 0xfc) = 0;
    }
    WI(widget, 0xf4) = 0;
    WP(widget, 0x5c) = 0;
}

/* clear the load state record and free its buffers */
/* 0x4b6e70 */
void car3d_reset_load_state(unsigned char *state)
{
    async_queue_open_file(&DAT_0059896a);
    memset(state + 0x160, 0, 16);
    state[0] = 0;
    state[0x100] = 0;
    state[0x120] = 0;
    state[0x140] = 0;
    memset(state + 0x198, 0, 8);
    memset(state + 0x174, 0, 0x10);
    if (SP(state, 0x188) != 0) {
        mem_free(SP(state, 0x188));
        SP(state, 0x188) = 0;
    }
    if (SP(state, 0x18c) != 0) {
        mem_free(SP(state, 0x18c));
        SP(state, 0x18c) = 0;
    }
    if (SP(state, 0x190) != 0) {
        mem_free(SP(state, 0x190));
        SP(state, 0x190) = 0;
    }
    if (SP(state, 0x194) != 0) {
        mem_free(SP(state, 0x194));
        SP(state, 0x194) = 0;
    }
}

/* "<dir 0xb>gengo.viv" */
/* 0x4b6fb0 */
void car3d_build_gengo_viv_path(char *out)
{
    char *dir = main_get_dir_string(0xb);

    sprintf(out, "%sgengo.viv", dir);
}

/* "go%02d" into a static buffer */
/* 0x4b6fe0 */
char *car3d_format_go_name(int index)
{
    sprintf((&g_name_go), "go%02d", index);
    return (&g_name_go);
}

/* "<dir 0xd>trkgo.viv" */
/* 0x4b7010 */
void car3d_build_trkgo_viv_path(char *out)
{
    char *dir = main_get_dir_string(0xd);

    sprintf(out, "%strkgo.viv", dir);
}

/* name of track `index` from the table at 0x5b9414 (format string at 0x59898d) */
/* 0x4b7040 */
char *car3d_format_track_go_name(int index)
{
    sprintf((&g_name_trk), &DAT_0059898d, (&DAT_005b9414)[index]);
    return (&g_name_trk);
}

/* car file path of player 1 (which == 0) or player 2 */
/* 0x4b7080 */
void car3d_build_car_path(int which, char *out)
{
    int car = g_s_carsel2;

    if (which == 0)
        car = g_cur_caridx;
    cardb_build_car_file_path(car, out);
}

/* path suffix of the car of player 1 (which == 0) or player 2 */
/* 0x4b70b0 */
char *car3d_get_path_suffix(int which)
{
    int car = g_s_carsel2;

    if (which == 0)
        car = g_cur_caridx;
    return cardb_get_path_suffix(car);
}

/* index in the car DB of the car id stored at widget+0xec */
/* 0x4b70e0 */
int car3d_lookup_car_index(void *widget)
{
    CdbCar rec;
    int key = WU(widget, 0xec) & 0xffff;

    cdb_find_car(0, &key, 0, &rec);
    return cardb_id_ptr_to_index(&rec.car_id);
}

/* id of the career car (key at 0x7c4cdc) | upgrade level << 16 */
/* 0x4b7130 */
unsigned int car3d_get_custom_car_id(void)
{
    CdbCar rec;

    cdb_find_car(0, (&g_cur_carid), 0, &rec);
    return *(&g_cur_carid) | rec.upgrade_level << 16;
}

/* path suffix of the career car, with the upgrade level appended when it is not 0 */
/* 0x4b7170 */
char *car3d_format_car_name_suffix(void)
{
    CdbCar rec;
    int car = g_cur_caridx;
    char *suffix;

    cdb_find_car(0, (&g_cur_carid), 0, &rec);
    if (rec.upgrade_level == 0) {
        suffix = cardb_get_path_suffix(car);
        sprintf((&g_name_car), &DAT_00598995, suffix);
    } else {
        suffix = cardb_get_path_suffix(car);
        sprintf((&g_name_car), &DAT_00598990, suffix, rec.upgrade_level);
    }
    return (&g_name_car);
}

/* next selectable car of the class after the current one (wrapping around the whole DB) */
/* 0x4b71f0 */
int car3d_next_selectable_car_in_class(int class_id)
{
    int count = cardb_get_count();

    do {
        do {
            g_sel_car = (g_sel_car + 1) % count;
        } while (cardb_get_class(g_sel_car) != class_id);
    } while (cardb_is_car_selectable(g_sel_car) == 0);
    return g_sel_car;
}

/* fill the load state (file / entry names) for the widget mode; returns 0 when there is nothing to load */
/* 0x4b7290 */
int car3d_prepare_load_request(void *widget)
{
    char *suffix;
    unsigned char *state;
    unsigned int n, pick;
    int car, sel;

    car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
    sel = g_opt_d04;
    state = (unsigned char *)WP(widget, 0x108);
    switch (WS(widget, 0xc8)) {
    case 1:
        car3d_build_car_path(0, (char *)WP(widget, 0x108));
        suffix = car3d_get_path_suffix(0);
        WI(widget, 0xe4) = g_cur_caridx;
        break;
    case 2:
        car3d_build_car_path(1, (char *)WP(widget, 0x108));
        suffix = car3d_get_path_suffix(1);
        WI(widget, 0xe4) = g_s_carsel2;
        break;
    case 3:
        pick = 0;
        n = cardb_get_count();
        if (n != 0) {
            pick = rand_step();
            pick = pick % n;
            if ((int)n > 2) {
                do {
                    pick = rand_step();
                    pick = pick % n;
                } while ((int)pick == g_last_rand_car);
            }
        }
        g_last_rand_car = pick;
        cardb_build_car_file_path(pick, (char *)WP(widget, 0x108));
        suffix = cardb_get_path_suffix(pick);
        WU(widget, 0xe4) = pick;
        break;
    case 4:
    case 6:
        car3d_build_gengo_viv_path((char *)WP(widget, 0x108));
        suffix = car3d_format_go_name(WI(widget, 0xcc) >> 16);
        break;
    case 5:
        car3d_build_trkgo_viv_path((char *)WP(widget, 0x108));
        suffix = car3d_format_track_go_name(g_track);
        WI(widget, 0xe4) = g_track;
        break;
    default:
        return 0;
    case 8:
        if (g_opt_d04 == 0) {
            WI(widget, 0xe4) = 0;
            g_bd0 = sel;
            WI(widget, 0xec) = 0;
            return 0;
        }
        if (g_opt_d04 < 5) {
            car = car3d_next_selectable_car_in_class(g_opt_d04 - 1);
            cardb_build_car_file_path(car, (char *)WP(widget, 0x108));
            suffix = cardb_get_path_suffix(car);
        } else {
            car = g_opt_d04 - 5;
            cardb_build_car_file_path(car, (char *)WP(widget, 0x108));
            suffix = cardb_get_path_suffix(car);
        }
        WI(widget, 0xe4) = car + 5;
        g_bd0 = WI(widget, 0xe4);
        break;
    case 9:
        cardb_build_car_file_path(g_cmpcar1, (char *)WP(widget, 0x108));
        suffix = cardb_get_path_suffix(g_cmpcar1);
        WI(widget, 0xe4) = g_cmpcar1;
        break;
    case 10:
        cardb_build_car_file_path(g_cmpcar2, (char *)WP(widget, 0x108));
        suffix = cardb_get_path_suffix(g_cmpcar2);
        WI(widget, 0xe4) = g_cmpcar2;
        break;
    case 0xb:
        car3d_build_car_path(0, (char *)WP(widget, 0x108));
        suffix = car3d_format_car_name_suffix();
        WU(widget, 0xe4) = car3d_get_custom_car_id();
        break;
    case 0xc:
        cardb_build_car_file_path(g_car_mode12, (char *)WP(widget, 0x108));
        suffix = cardb_get_path_suffix(g_car_mode12);
        WI(widget, 0xe4) = g_car_mode12;
        break;
    case 0xd:
        cardb_build_car_file_path(g_scenecar2, (char *)WP(widget, 0x108));
        suffix = cardb_get_path_suffix(g_scenecar2);
        WI(widget, 0xe4) = g_scenecar2;
        break;
    }
    sprintf((char *)state + 0x100, &DAT_0059899d, suffix, &DAT_00598998);
    if (WS(widget, 0xc8) == 5)
        strcpy((char *)state + 0x120, &DAT_005989a2);
    else
        sprintf((char *)state + 0x120, &DAT_005989b0, suffix, "00.TGA");
    sprintf((char *)state + 0x140, "fedata.fsh");
    return 1;
}

/* start reading the 16-byte header of the .viv file named in the state */
/* 0x4b7640 */
int car3d_start_read_header(char *state)
{
    memset((void *)(state + 0x174), 0, 0x10);
    async_queue_open_file((char *)state);
    WI(state, 0x160) = async_queue_read_a(0, state + 0x174, 0x10);
    return WI(state, 0x160) != 0;
}

/* swap the big-endian header, allocate the directory and start reading it */
/* 0x4b76a0 */
int car3d_start_read_viv_directory(char *state)
{
    unsigned int *p;
    void *buf;

    if (WI(state, 0x160) != 0) {
        p = (unsigned int *)(state + 0x174);
        *p = (*p & 0xff0000) >> 8 | (*p & 0xff00) << 8 | *p << 0x18 | *p >> 0x18;
        WU(state, 0x180) = WU(state, 0x180) << 0x18 | (WU(state, 0x180) & 0xff00) << 8 |
                           (WU(state, 0x180) & 0xff0000) >> 8 | WU(state, 0x180) >> 0x18;
        WU(state, 0x17c) = WU(state, 0x17c) << 0x18 | (WU(state, 0x17c) & 0xff00) << 8 |
                           (WU(state, 0x17c) & 0xff0000) >> 8 | WU(state, 0x17c) >> 0x18;
        buf = mem_alloc(&DAT_005989c0, WI(state, 0x180) + 0x20, 0x10);
        SP(state, 0x188) = buf;
        if (SP(state, 0x188) != 0) {
            async_queue_open_file((char *)state);
            WI(state, 0x164) = async_queue_read_a(0, SP(state, 0x188), WI(state, 0x180) + 0x20);
            if (WI(state, 0x164) != 0)
                return 1;
        }
    }
    return 0;
}

/* swap the directory header, find the model entry and start reading it */
/* 0x4b7810 */
int car3d_start_read_model_entry(char *state)
{
    unsigned int *h;
    void *buf;
    unsigned int off, size;

    if (SP(state, 0x188) != 0) {
        h = (unsigned int *)SP(state, 0x188);
        h[0] = (h[0] & 0xff00) << 8 | h[0] << 0x18 | (h[0] & 0xff0000) >> 8 | h[0] >> 0x18;
        h[3] = (h[3] & 0xff00) << 8 | h[3] << 0x18 | (h[3] & 0xff0000) >> 8 | h[3] >> 0x18;
        h[2] = h[2] << 0x18 | (h[2] & 0xff00) << 8 | (h[2] & 0xff0000) >> 8 | h[2] >> 0x18;
        viv_find_entry_by_path(h, (char *)state + 0x100, &off, &size);
        if (off != 0 && size != 0) {
            buf = mem_alloc(&DAT_005989c1, size, 0x10);
            SP(state, 0x18c) = buf;
            WU(state, 0x184) = size;
            if (SP(state, 0x18c) != 0) {
                async_queue_open_file((char *)state);
                WI(state, 0x168) = async_queue_read_a(off, SP(state, 0x18c), size);
                if (WI(state, 0x168) != 0)
                    return 1;
            }
        }
    }
    return 0;
}

/* same for the texture entry */
/* 0x4b79a0 */
int car3d_start_read_texture_entry(char *state)
{
    unsigned int *h;
    void *buf;
    unsigned int off, size;

    if (SP(state, 0x188) != 0) {
        h = (unsigned int *)SP(state, 0x188);
        h[0] = (h[0] & 0xff00) << 8 | h[0] << 0x18 | (h[0] & 0xff0000) >> 8 | h[0] >> 0x18;
        h[3] = (h[3] & 0xff00) << 8 | h[3] << 0x18 | (h[3] & 0xff0000) >> 8 | h[3] >> 0x18;
        h[2] = h[2] << 0x18 | (h[2] & 0xff00) << 8 | (h[2] & 0xff0000) >> 8 | h[2] >> 0x18;
        viv_find_entry_by_path(h, (char *)state + 0x120, &off, &size);
        if (off != 0 && size != 0) {
            buf = mem_alloc(&DAT_005989c2, size, 0x10);
            SP(state, 0x190) = buf;
            if (SP(state, 0x190) != 0) {
                async_queue_open_file((char *)state);
                WI(state, 0x16c) = async_queue_read_a(off, SP(state, 0x190), size);
                if (WI(state, 0x16c) != 0)
                    return 1;
            }
        }
    }
    return 0;
}

/* load step that does nothing (always 0) */
/* 0x4b7b20 */
int car3d_step_noop_ok(void)
{
    return 0;
}

/* put the fedata.fsh image into the car texture and take over the loaded model / texture buffers */
/* 0x4b7b40 */
int car3d_install_loaded_assets(void *widget)
{
    char *fsh;
    int result;
    unsigned int *image;

    if (widget == 0 || WP(widget, 0x108) == 0) {
        result = 0;
    } else {
        WB(widget, 0x107) = 0;
        fsh = SP(WP(widget, 0x108), 0x194);
        if (fsh != 0 && g_car3d_car_tex != 0 &&
            (image = (unsigned int *)(fsh_find_entry_by_tag_b(fsh, (int *)&DAT_005989c3))) != 0) {
            DAT_00741bc4 = image[3] & 0xfff;
            DAT_00741bc8 = (image[3] & 0xfffffff) >> 0x10;
            thrashed_update_texture_from_image(g_car3d_car_tex, image, 0x100, g_exh_mode_fmt);
            WB(widget, 0x107) = 1;
        }
        result = 0;
        if (SP(WP(widget, 0x108), 0x18c) != 0 && SP(WP(widget, 0x108), 0x190) != 0) {
            if (WP(widget, 0xf8) != 0) {
                mrc_free_object((Mrc *)WP(widget, 0xf8));
                WP(widget, 0xf8) = 0;
                WP(widget, 0x5c) = 0;
            }
            if (WP(widget, 0x60) != 0) {
                mrc_free_object((Mrc *)WP(widget, 0x60));
                WP(widget, 0x60) = 0;
            }
            if (WP(widget, 0xfc) != 0) {
                mem_free(WP(widget, 0xfc));
                WP(widget, 0xfc) = 0;
            }
            WP(widget, 0xf8) = SP(WP(widget, 0x108), 0x18c);
            WP(widget, 0xfc) = SP(WP(widget, 0x108), 0x190);
            SP(WP(widget, 0x108), 0x18c) = 0;
            SP(WP(widget, 0x108), 0x190) = 0;
            result = 1;
        }
    }
    return result;
}

/* alpha += 0x10 once per tick; returns 1 when fully visible */
/* 0x4b7cf0 */
int car3d_fade_in_step(void *widget)
{
    int tick = g_ticks;
    int a;

    if (g_ticks != WI(widget, 0xdc)) {
        a = WI(widget, 0xd4) + 0x10;
        if (a < 0)
            a = 0;
        else if (a > 0xff)
            a = 0xff;
        WI(widget, 0xd4) = a;
        WI(widget, 0xdc) = tick;
    }
    if (WI(widget, 0xd4) == 0xff)
        return 1;
    return 0;
}

/* alpha -= 0x10 once per tick; returns 1 when fully faded out */
/* 0x4b7d70 */
int car3d_fade_out_step(void *widget)
{
    int tick = g_ticks;
    int a;

    if (g_ticks != WI(widget, 0xdc)) {
        a = WI(widget, 0xd4) - 0x10;
        if (a < 0)
            a = 0;
        else if (a > 0xff)
            a = 0xff;
        WI(widget, 0xd4) = a;
        WI(widget, 0xdc) = tick;
    }
    if (WI(widget, 0xd4) == 0)
        return 1;
    return 0;
}

/* debounced check whether the car shown differs from the car selected for the widget mode; starts a reload */
/* 0x4b7e20 */
void car3d_check_reload_needed(void *widget)
{
    int tick = g_ticks;
    int period = 0x80;
    int car, count;
    unsigned int id;

    if (WS(widget, 0xc8) == 8 && g_opt_d04 != 0 && g_opt_d04 < 5) {
        car = WI(widget, 0xe8) - 5;
        if (car >= 0) {
            count = cardb_get_count();
            if (car < count) {
                if (cardb_get_class(car) == g_opt_d04 - 1) {
                    if (cardb_is_car_selectable(car) != 0)
                        period = 0x280;
                }
            }
        }
    }
    if (WI(widget, 0xf0) + period < tick) {
        WI(widget, 0xf0) = tick;
        switch (WS(widget, 0xc8)) {
        case 1:
            if (g_cur_caridx != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 2:
            if (g_s_carsel2 != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 3:
            if (WB(widget, 0x104) == 0 && WB(widget, 0x103) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 5:
            if (g_track != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 8:
            if (g_opt_d04 != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 9:
            if (g_cmpcar1 != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 10:
            if (g_cmpcar2 != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 0xb:
            id = car3d_get_custom_car_id();
            if (id != WU(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 0xc:
            if (g_car_mode12 != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        case 0xd:
            if (g_scenecar2 != WI(widget, 0xe8) && WB(widget, 0x104) == 0)
                WB(widget, 0x103) = 1;
            break;
        }
    }
    if (WB(widget, 0x105) != 0 && WB(widget, 0x103) != 0 && WB(widget, 0x104) == 0) {
        WB(widget, 0x103) = 0;
        WB(widget, 0x104) = 1;
        WI(WP(widget, 0x108), 0x198) = 1;
    }
}

typedef int (*load_cb)(void *widget, int step);   /* load-step callback at widget+0x10c: (widget, step 1..9) */

/* state machine of the asynchronous load (load state at widget+0x108: step at +0x198, wait stage at +0x19c) */
/* 0x4b8160 */
int car3d_step_async_load(void *widget)
{
    int r = 0;
    char *state;
    int stage;

    if (WP(widget, 0x108) == 0)
        return 0;
    car3d_check_reload_needed(widget);
    if (WB(widget, 0x104) == 0)
        return 1;
    timer_dispatch(0);
    state = WP(widget, 0x108);
    switch (WI(state, 0x198)) {
    case 1:
        if (((load_cb)WP(widget, 0x10c))(widget, 1) != 0)
            r = car3d_prepare_load_request(widget);
        if (r != 0) {
            WI(WP(widget, 0x108), 0x198) = 2;
            break;
        }
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        WB(widget, 0x104) = 0;
        return 0;
    case 2:
        if (((load_cb)WP(widget, 0x10c))(widget, 2) != 0)
            r = car3d_start_read_header(WP(widget, 0x108));
        if (r != 0) {
            WI(WP(widget, 0x108), 0x198) = 0;
            WI(WP(widget, 0x108), 0x19c) = 1;
            break;
        }
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        WB(widget, 0x104) = 0;
        return 0;
    case 3:
        if (((load_cb)WP(widget, 0x10c))(widget, 3) != 0)
            r = car3d_start_read_viv_directory(WP(widget, 0x108));
        if (r != 0) {
            WI(WP(widget, 0x108), 0x198) = 0;
            WI(WP(widget, 0x108), 0x19c) = 2;
            break;
        }
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        WB(widget, 0x104) = 0;
        return 0;
    case 4:
        if (((load_cb)WP(widget, 0x10c))(widget, 4) != 0)
            r = car3d_start_read_model_entry(WP(widget, 0x108));
        if (r != 0) {
            WI(WP(widget, 0x108), 0x198) = 0;
            WI(WP(widget, 0x108), 0x19c) = 3;
            break;
        }
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        WB(widget, 0x104) = 0;
        return 0;
    case 5:
        if (((load_cb)WP(widget, 0x10c))(widget, 5) != 0)
            r = car3d_start_read_texture_entry(WP(widget, 0x108));
        if (r != 0) {
            WI(WP(widget, 0x108), 0x198) = 0;
            WI(WP(widget, 0x108), 0x19c) = 4;
            break;
        }
        car3d_reset_load_state((unsigned char *)WP(widget, 0x108));
        WB(widget, 0x104) = 0;
        return 0;
    case 6:
        if (((load_cb)WP(widget, 0x10c))(widget, 6) != 0)
            r = car3d_step_noop_ok();
        if (r != 0) {
            WI(WP(widget, 0x108), 0x198) = 0;
            WI(WP(widget, 0x108), 0x19c) = 5;
        } else {
            WI(WP(widget, 0x108), 0x198) = 7;
            WI(WP(widget, 0x108), 0x19c) = 0;
        }
        break;
    case 7:
        if (((load_cb)WP(widget, 0x10c))(widget, 7) == 0) {
            WB(widget, 0x104) = 0;
            return 0;
        }
        WI(WP(widget, 0x108), 0x198) = 0;
        WI(WP(widget, 0x108), 0x19c) = 6;
        break;
    case 8:
        if (((load_cb)WP(widget, 0x10c))(widget, 8) == 0) {
            WB(widget, 0x104) = 0;
            return 0;
        }
        WI(WP(widget, 0x108), 0x198) = 0;
        WI(WP(widget, 0x108), 0x19c) = 7;
        break;
    case 9:
        if (((load_cb)WP(widget, 0x10c))(widget, 9) == 0) {
            WB(widget, 0x104) = 0;
            return 0;
        }
        WI(WP(widget, 0x108), 0x198) = 0;
        WI(WP(widget, 0x108), 0x19c) = 8;
        break;
    }
    stage = WI(WP(widget, 0x108), 0x19c);
    switch (stage) {
    case 1:
        timer_dispatch(0);
        if (async_poll_completed(WI(WP(widget, 0x108), 0x160)) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 3;
            return 1;
        }
        break;
    case 2:
        timer_dispatch(0);
        if (async_poll_completed(WI(WP(widget, 0x108), 0x164)) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 4;
            return 1;
        }
        break;
    case 3:
        timer_dispatch(0);
        if (async_poll_completed(WI(WP(widget, 0x108), 0x168)) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 5;
            return 1;
        }
        break;
    case 4:
        timer_dispatch(0);
        if (async_poll_completed(WI(WP(widget, 0x108), 0x16c)) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 7;
            return 1;
        }
        break;
    case 5:
        timer_dispatch(0);
        if (async_poll_completed(WI(WP(widget, 0x108), 0x170)) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 7;
            return 1;
        }
        break;
    case 6:
        if (car3d_fade_out_step(widget) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 8;
            WI(widget, 0xec) = -1;
            return 1;
        }
        break;
    case 7:
        if (car3d_install_loaded_assets(widget) != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 9;
            car3d_init_model_and_textures(widget);
            return 1;
        }
        break;
    case 8:
        r = car3d_fade_in_step(widget);
        WI(widget, 0xec) = WI(widget, 0xe4);
        if (r != 0) {
            WI(WP(widget, 0x108), 0x19c) = 0;
            WI(WP(widget, 0x108), 0x198) = 0;
            WI(widget, 0xe8) = WI(widget, 0xe4);
            car3d_update_bounds(widget);
            WB(widget, 0x104) = 0;
            return 1;
        }
        break;
    default:
        return 1;
    }
    return 1;
}

/* colour of the car for the widget mode as hsv in hsv_out; returns 1 when a colour was chosen */
/* 0x4b8900 */
int car3d_pick_car_color(void *widget, unsigned int *hsv_out)
{
    unsigned int rgba[4];
    CdbCar rec;
    int r = 0, v;
    unsigned int n, pick;
    unsigned char *mdl;

    rgba[0] = DAT_00741bd4;
    rgba[1] = DAT_00741bd8;
    rgba[2] = DAT_00741bdc;
    rgba[3] = DAT_00741be0;
    switch (WS(widget, 0xc8)) {
    case 1:
        v = cardb_get_user_value_b(g_cur_caridx, 0);
        cardb_get_color_rgba(g_cur_caridx, v, 0, (unsigned char *)&rgba[0], (unsigned char *)&rgba[1],
                             (unsigned char *)&rgba[2], (unsigned char *)&rgba[3]);
        mrc_rgb_to_hsv((int *)rgba, (int *)hsv_out);
        return 1;
    case 2:
        v = cardb_get_user_value_b(g_s_carsel2, 1);
        cardb_get_color_rgba(g_s_carsel2, v, 1, (unsigned char *)&rgba[0], (unsigned char *)&rgba[1],
                             (unsigned char *)&rgba[2], (unsigned char *)&rgba[3]);
        mrc_rgb_to_hsv((int *)rgba, (int *)hsv_out);
        r = 1;
        break;
    case 3:
    case 8:
        mdl = (unsigned char *)WP(widget, 0x5c);
        if (WI(mdl, 0x820) != 0) {
            n = rand_step();
            pick = n % WU(mdl, 0x820);
            hsv_out[0] = ((unsigned char *)WP(widget, 0x5c))[0x824 + pick * 4];
            hsv_out[1] = ((unsigned char *)WP(widget, 0x5c))[0x825 + pick * 4];
            hsv_out[2] = ((unsigned char *)WP(widget, 0x5c))[0x826 + pick * 4];
            hsv_out[3] = ((unsigned char *)WP(widget, 0x5c))[pick * 4 + 0x827];
            return 1;
        }
        break;
    case 9:
    case 10:
    case 0xd:
        hsv_out[0] = ((unsigned char *)WP(widget, 0x5c))[0x824];
        hsv_out[1] = ((unsigned char *)WP(widget, 0x5c))[0x825];
        hsv_out[2] = ((unsigned char *)WP(widget, 0x5c))[0x826];
        hsv_out[3] = ((unsigned char *)WP(widget, 0x5c))[0x827];
        return 1;
    case 0xb:
        cdb_find_car(0, (&g_cur_carid), 0, &rec);
        rgba[0] = rec.color_rgba[0];
        rgba[1] = rec.color_rgba[1];
        rgba[2] = rec.color_rgba[2];
        rgba[3] = rec.color_rgba[3];
        mrc_rgb_to_hsv((int *)rgba, (int *)hsv_out);
        return 1;
    case 0xc:
        v = cardb_get_user_value_b(g_car_mode12, 0);
        cardb_get_color_rgba(g_car_mode12, v, 0, (unsigned char *)&rgba[0], (unsigned char *)&rgba[1],
                             (unsigned char *)&rgba[2], (unsigned char *)&rgba[3]);
        mrc_rgb_to_hsv((int *)rgba, (int *)hsv_out);
        return 1;
    }
    return r;
}

/* build the model objects from the loaded buffers, place the camera above the car and apply its colour */
/* 0x4b8bb0 */
void car3d_init_model_and_textures(void *widget)
{
    unsigned int color[6];
    int ok;
    CC_F32 float h;
    MenuScreen *screen;
    MenuEntry *entry;
    void *copy;

    if (WP(widget, 0xf8) != 0 && WP(widget, 0xfc) != 0 && WI(widget, 0xf4) != 0) {
        if (WP(widget, 0x5c) == 0)
            WP(widget, 0x5c) = mrc_init_object((Mrc *)WP(widget, 0xf8));
        if (WP(widget, 0x5c) != 0) {
            h = WF(WP(widget, 0x5c), 0x54) + 1.0f;
            if (WF(widget, 0xa0) < h)
                WF(widget, 0xa0) = h;
            if (WS(widget, 0xc8) == 9 || WS(widget, 0xc8) == 10) {
                memcpy((char *)widget + 0x98, (char *)widget + 0xa4, 12);
                WF(widget, 0xa0) = WF(WP(widget, 0x5c), 0x54) + WF(widget, 0xa0);
            }
            if (WS(widget, 0xc8) == 0xb && **(char **)PSLOT(MenuEntryObj3d, widget, 0x18) == 'O') {
                memcpy((char *)widget + 0x98, (char *)widget + 0xa4, 12);
                WF(widget, 0xa0) = WF(WP(widget, 0x5c), 0x54) * DAT_005989ca + DAT_005989ca +
                                   WF(widget, 0xa0);
            }
            if (WB(widget, 0x100) == 0) {
                ok = car3d_pick_car_color(widget, color);
                mrc_init_object_tga((Mrc *)WP(widget, 0x5c), (unsigned char *)WP(widget, 0xfc), 0x100,
                                    WI(widget, 0xf4), ok == 0 ? 0 : (unsigned char *)color, 1, 0);
            } else {
                screen = menu_get_current_screen();
                entry = ui_find_entry_by_name(screen, (char *)widget + 0x100);
                memcpy((char *)WP(widget, 0x5c) + 0x1f38, (char *)WP(entry, 0x5c) + 0x1f38, 0x100);
            }
            if (WP(widget, 0x60) == 0) {
                copy = mem_alloc(&DAT_005989c8, WI(WP(widget, 0x108), 0x184), 0x10);
                WP(widget, 0x60) = copy;
                bcopy(WP(widget, 0x5c), WP(widget, 0x60), WU(WP(widget, 0x108), 0x184));
                WP(widget, 0x60) = mrc_init_object((Mrc *)WP(widget, 0x60));
            }
        }
    }
}
