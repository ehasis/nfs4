/* seg114: light glows (glow_*): glow table (INI load/save), sprites, billboards, beams, flares. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "plat_win32.h"

/* glow table entry (32 entries at 0x81acf4, defaults at 0x5bcaf8) */
typedef struct GlowEntry {
    unsigned int color;         /* +0x00 ARGB */
    short blink;                /* +0x04 nonzero: blink with bit `shift` of (time + phase) */
    unsigned char shift;        /* +0x06 */
    unsigned char phase;        /* +0x07 */
    float size;                 /* +0x08 */
    int on;                     /* +0x0c on period (units of 1/64 in the INI) */
    int off;                    /* +0x10 off period */
    int mode;                   /* +0x14 0 = always, 1..4 = only when g_glow_mode == mode-1 */
} GlowEntry;


/* render node allocator (bump pointer, nodes of 0xe0 bytes aligned to 0x20) */
#define MAT_GLOW_SPRITE    ((void *)&DAT_008aa3a0)
#define MAT_GLOW_QUAD      ((void *)&DAT_008aa3c4)
#define MAT_GLOW_GROUND    ((void *)&DAT_008aa3d0)

/* render node arena (rframe): the cursor and base are pointers kept in int words of the data block (slots.tsv) */
#define ARENA_CUR          (*(unsigned char **)&g_arena_cursor)
#define ARENA_BASE         (*(unsigned char **)&g_node_base)

/* the pointer words of a render node header (RPoly: +0 next, +8..+0x14 verts, +0x18 material) */
#define NODE_HDR(n)        ((RPoly *)(n))
/* the nodes are RPoly records of 0xc0 (option B of spec R09b, D33, as seg059 reads them): the header pointers are
   the members of RPoly (on x86-64 with the layout in the block of the type, right after the header), and the body
   (the 4 vertices at +0x40..+0xa0) is shifted by RP_SHIFT (0 on i686, 0x30 on x86-64); a node takes RP_NODE(0xc0)
   rounded to 32 (0xc0 -> 0x100 on x86-64) */
#define RP_SHIFT           (PSIZE(RPoly) - 0x20)
#define RP_BODY(o)         ((o) + RP_SHIFT)
#define RP_NODE(n)         ((n) + RP_SHIFT)

/* projection constants and clip limits */

/* ---- glow table ---- */

/* writes the 32 glow entries as "glowN=[r,g,b,a], ..." to the [track glows] section of the INI; returns 31 */
/* 0x4e1890 */
int glow_save_table_to_ini(void)
{
    int i;
    char key[256];
    char val[256];
    GlowEntry *e;

    for (i = 0; i < 32; i++) {
        sprintf(key, "glow%d", i);
        e = &(((GlowEntry *)&g_glow_tbl))[i];
        sprintf(val, "[%d,%d,%d,%d], %d, %d, %d, %0.2f, (%d, %d), T%d",
                (e->color >> 24) & 0xff, (e->color >> 16) & 0xff, (e->color >> 8) & 0xff, e->color & 0xff,
                e->blink, e->shift, e->phase, (double)e->size, e->on / 64, e->off / 64, e->mode);
        INI_WRITE("track glows", key, val, (&DAT_00825830));
    }
    return i - 1;
}

/* loads the defaults, then overrides each entry from the INI (same text format as the save) */
/* 0x4e1a40 */
void glow_load_table_from_ini(void)
{
    int i;
    char key[256];
    char raw[256];
    char val[256];
    int ca, cb, cc, cd, blink, shift, phase, on, off, mode;
    unsigned int sizebits;
    GlowEntry *e;

    memcpy((((GlowEntry *)&g_glow_tbl)), (&g_glow_defaults), 0x300);
    for (i = 0; i < 32; i++) {
        val[0] = '\0';
        sprintf(key, "glow%d", i);
        if (INI_STR("track glows", key, "", raw, 0x100, (&DAT_00825830)) != 0)
            strcpy(val, raw);
        if (val[0] != '\0') {
            e = &(((GlowEntry *)&g_glow_tbl))[i];
            ca = (e->color >> 24) & 0xff;
            cb = (e->color >> 16) & 0xff;
            cc = (e->color >> 8) & 0xff;
            cd = e->color & 0xff;
            blink = e->blink;
            shift = e->shift;
            phase = e->phase;
            sizebits = *(unsigned int *)&e->size;
            on = e->on / 64;
            off = e->off / 64;
            mode = e->mode;
            sscanf(val, "[%d,%d,%d,%d], %d, %d, %d, %f, (%d, %d), T%d",
                   &ca, &cb, &cc, &cd, &blink, &shift, &phase, (float *)&sizebits, &on, &off, &mode);
            e->color = ((ca & 0xff) << 24) | ((cb & 0xff) << 16) | ((cc & 0xff) << 8) | (cd & 0xff);
            e->blink = (short)blink;
            e->shift = (unsigned char)shift;
            e->phase = (unsigned char)phase;
            *(unsigned int *)&e->size = sizebits;
            e->on = on << 6;
            e->off = off << 6;
            e->mode = mode;
        }
    }
}

/* color of glow `index` now, or 0 when it is currently off (blink bit, on/off period, mode filter) */
/* 0x4e1db0 */
unsigned int glow_get_active_color(int index)
{
    GlowEntry *e;

    if (index < 0 || index > 0x1f)
        return 0;
    if (g_glow_disable == 2)
        return 0;
    e = &(((GlowEntry *)&g_glow_tbl))[index];
    if (e->blink != 0 && (((g_frame_tick + e->phase) >> (e->shift & 0x1f)) & 1) != 0)
        return 0;
    if (e->on > 0 && e->off > 0) {
        if (g_frame_tick % (e->on + e->off) >= e->on)
            return 0;
    }
    switch (e->mode) {
    case 1: if (g_glow_mode != 0) return 0; break;
    case 2: if (g_glow_mode != 1) return 0; break;
    case 3: if (g_glow_mode != 2) return 0; break;
    case 4: if (g_glow_mode != 3) return 0; break;
    default: break;
    }
    return e->color;
}

/* ---- shared helpers for the quad nodes ---- */

/* clip outcode of a projected vertex (8 dwords): bit0/1 x below/above, bit2/3 y, 0x10 = w out of range;
   stored in the low byte of v[5] */
static void glow_outcode(unsigned int *v)
{
    unsigned int code;

    if ((v[3] & 0x80000000u) == 0 && (int)v[3] < g_clip_zmax) {
        code = 0;
        if ((v[1] & 0x80000000u) == 0 && (int)v[1] >= g_oc_ymin) {
            if ((int)v[1] > g_oc_ymax)
                code |= 4;
        } else {
            code |= 8;
        }
        if ((v[0] & 0x80000000u) == 0 && (int)v[0] >= g_oc_xmin) {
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

/* claims a 0xe0-byte render node; returns the node (the cursor is advanced even when out of memory) and
   sets *ok = 0 after calling fatal_error when the arena is exhausted */
static unsigned char *glow_node_alloc(int *ok)
{
    unsigned char *p = ARENA_CUR;

    ARENA_CUR = (unsigned char *)(((uintptr_t)p + (RP_NODE(0xc0) + 0x1f)) & ~(uintptr_t)0x1f);
    *ok = 1;
    if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit) {
        fatal_error("Render_GetTm() raM out of raN\n");
        *ok = 0;
    }
    return p;
}

/* fills a render node with 4 copies of the template vertex t (8 dwords), offsets them by the rotated
   half-extents (sx, sy) at angle `ang` (revolutions) and computes their outcodes.
   t[6], t[7] (and the upper bytes of t[5]) were never initialised in the original (stack garbage). */
static void glow_build_quad(unsigned char *n, void *link, void *material, const unsigned int *t,
                            float ang, float sx, float sy)
{
    unsigned int *nn = (unsigned int *)n;
    float *v0 = (float *)(n + RP_BODY(0x40));
    float *v1 = (float *)(n + RP_BODY(0x60));
    float *v2 = (float *)(n + RP_BODY(0x80));
    float *v3 = (float *)(n + RP_BODY(0xa0));
    CC_F32 float s, c;

    *(unsigned short *)(n + 4) = 0;
    NODE_HDR(n)->next = link;
    *(unsigned short *)(n + 6) = 0x81;
    NODE_HDR(n)->mat = material;
    NODE_HDR(n)->verts[0] = v0;
    NODE_HDR(n)->verts[1] = v1;
    NODE_HDR(n)->verts[2] = v2;
    NODE_HDR(n)->verts[3] = v3;
    nn[7] = t[2];
    memcpy(v3, t, 0x20);
    memcpy(v2, v3, 0x20);
    memcpy(v1, v2, 0x20);
    memcpy(v0, v1, 0x20);
    s = (float)(sin_rev(ang) * sx);
    c = (float)(cos_rev(ang) * sy);
    v0[0] = v0[0] - s;
    v0[1] = v0[1] + c;
    v1[0] = v1[0] + c;
    v1[1] = v1[1] + s;
    v2[0] = v2[0] + s;
    v2[1] = v2[1] - c;
    v3[0] = v3[0] - c;
    v3[1] = v3[1] - s;
    glow_outcode((unsigned int *)v0);
    glow_outcode((unsigned int *)v1);
    glow_outcode((unsigned int *)v2);
    glow_outcode((unsigned int *)v3);
}

/* a glow at an integer world position: a dimmed and a full-colour square (two nodes), spun by the
   screen position */
/* 0x4e1f10 */
void glow_queue_sprite(void *cam, Vec3i pos, int index)
{
    float *cf = (float *)cam;               /* +0x38 translation, +0x44 3x3 matrix */
    CC_F32 float ax, ay, az, cx, cy;
    CC_F32 float cz;
    CC_F32 float rz, size, rz2, ang, sx, sy;
    unsigned int t[8];
    unsigned int color, shade, tint;
    unsigned char *n1, *n2;
    int ok, d;

    if (g_glow_disable == 2)
        return;
    color = glow_get_active_color(index);
    if (color == 0)
        return;
    size = (((GlowEntry *)&g_glow_tbl))[index].size;
    ax = (float)pos.x * 1.52587890625e-05f;
    ay = (float)pos.y * 1.52587890625e-05f;
    az = (float)pos.z * 1.52587890625e-05f;
    cx = ax * cf[17] + ay * cf[20] + az * cf[23];
    cy = ax * cf[18] + ay * cf[21] + az * cf[24];
    cz = ax * cf[19] + ay * cf[22] + az * cf[25];
    cx = cx + cf[14];
    cy = cy + cf[15];
    cz = cz + cf[16];
    if (*(int *)&cz > 0x43800000 || *(int *)&cz < 0x3f800000)
        return;
    rz = 1.0f / cz;
    memset(t, 0, sizeof(t));
    *(float *)&t[0] = g_lens_x * rz * cx + g_proj_ox;
    *(float *)&t[1] = g_lens_y * rz * cy + g_proj_oy;
    t[2] = *(unsigned int *)&cz;
    *(float *)&t[3] = (float)(rz * 1.05);
    glow_outcode(t);
    if ((unsigned char)t[5] != 0)
        return;
    /* first node: colour faded by distance */
    d = 0x100 - cc_fistp(cz);
    shade = (unsigned int)(d << 8);
    if ((int)shade >= 0x10000)
        shade = 0xffff;
    shade = (shade >> 8) & 0xff;
    tint = (((color & 0xff00ff00u) >> 8) * shade & 0xff00ff00u) | (((color & 0x00ff00ffu) * shade >> 8) & 0x00ff00ffu);
    t[4] = tint;
    n1 = glow_node_alloc(&ok);
    if (!ok)
        return;
    sx = g_lens_x * 0.025 * size;
    sy = 0.025 * g_lens_y * size;
    rz2 = 1.0f / cz;
    ang = -(cy * rz2 + cx * rz2) * 0.5f * 0.25f;
    glow_build_quad(n1, 0, MAT_GLOW_SPRITE, t, ang, sx, sy);
    /* second node: full colour, linked to the first */
    t[4] = color;
    n2 = glow_node_alloc(&ok);
    if (!ok)
        return;
    sx = g_lens_x * *(float *)&t[3] * size * 0.25;
    sy = g_lens_y * *(float *)&t[3] * size * 0.25;
    rz2 = 1.0f / cz;
    ang = (cy * rz2 + cx * rz2) * 0.5f * 0.25f;
    glow_build_quad(n2, n1, MAT_GLOW_QUAD, t, ang, sx, sy);
    zsort_insert_sorted_near(n2, DAT_0086fa9c);
}

/* a dark ground quad under a car (rain/wet weather), as one render node; returns the node or NULL.
   pos = point (x, y, z) in front of the car; d = vertex colour; e = size; f = lighting vectors (+0x18/+0x20); g = side flag */
/* 0x4e2960 */
void *glow_queue_car_ground_quad(int *cam, Vec3f pos, int d, TrackPos *car, float e, float *f, int g)
{
    float *cf = (float *)cam;
    CC_F32 float dx, dz;
    CC_F32 float len;
    CC_F32 float inv;
    CC_F32 float t;
    CC_F32 float px, pz, m;
    CC_F32 double s, sel;
    float P[12];                        /* 4 ground points (x,y,z) */
    unsigned int *Pu = (unsigned int *)P;
    float frame[9], tr[9];
    CC_F32 float q[3], r[3], r2[3];
    unsigned int V[4][8];               /* projected vertices */
    float *Vf = (float *)V;
    float *cp;
    unsigned int flags_and, flags_or;
    unsigned char *n;
    unsigned int *nn;
    int i, ok, c1, c2;

    if (g_glow_disable != 2 && g_opt_dir != 0 &&
        bworldsm_node_side_test_obj((float *)&pos, car->node, car) == 0 &&
        cam[0] != 1 && PFIELD(TrackPos, car, quad_ptr) != 0 && car->edge_side == 0 &&
        (&DAT_005bfe0c)[(weather_get_type() * 0x360 + (PFIELD(TrackPos, car, cell_ptr)[8] & 0x1f) * 0x24) / 4] == 10) {
        e = (float)(e * 0.5);
        dx = pos.x - cf[2];
        dz = pos.z - cf[4];
        len = (float)cc_sqrt(dz * dz + dx * dx);
        if ((*(unsigned int *)&len & 0x7fffffffu) == 0)
            return NULL;
        inv = 1.0f / len;
        dx = dx * inv;
        dz = dz * inv;
        t = -(f[8] * dz + f[6] * dx) * len;
        if (g == 0)
            *(unsigned int *)&t ^= 0x80000000u;
        px = -dz * e;
        pz = dx * e;
        s = (double)t * 0.75;
        if (s >= (double)e)
            sel = (s > (double)30.0f) ? (double)30.0f : s;
        else
            sel = (double)e;
        m = (float)-sel;
        dx = dx * m;
        dz = dz * m;
        P[0] = pos.x - px;  Pu[1] = *(unsigned int *)&pos.y;  P[2] = pos.z - pz;
        P[3] = pos.x + px;  Pu[4] = *(unsigned int *)&pos.y;  P[5] = pos.z + pz;
        P[6] = pos.x + px + dx;  Pu[7] = *(unsigned int *)&pos.y;  P[8] = pos.z + pz + dz;
        P[9] = pos.x - px + dx;  Pu[10] = *(unsigned int *)&pos.y;  P[11] = pos.z - pz + dz;
        bworldsm_get_node_frame(car, (unsigned int *)frame);
        mat3_transpose(frame, tr);
        cp = PFIELD(TrackPos, car, quad_v0);
        for (i = 0; i < 4; i++) {
            q[0] = P[i * 3] - cp[0];
            q[1] = P[i * 3 + 1] - cp[1];
            q[2] = P[i * 3 + 2] - cp[2];
            r[0] = q[0] * tr[0] + q[1] * tr[3] + q[2] * tr[6];
            r[1] = q[0] * tr[1] + q[1] * tr[4] + q[2] * tr[7];
            r[2] = q[0] * tr[2] + q[1] * tr[5] + q[2] * tr[8];
            r[1] = 0;
            r2[0] = r[0] * frame[0] + r[1] * frame[3] + r[2] * frame[6];
            r2[1] = r[0] * frame[1] + r[1] * frame[4] + r[2] * frame[7];
            r2[2] = r[0] * frame[2] + r[1] * frame[5] + r[2] * frame[8];
            P[i * 3 + 1] = r2[1] + cp[1] + DAT_005bee58;
        }
        clip_transform_project_verts(4, P, &cf[17], &cf[14], Vf);
        flags_and = (unsigned char)V[0][5] & (unsigned char)V[1][5] & (unsigned char)V[2][5] & (unsigned char)V[3][5];
        flags_or = (unsigned char)V[0][5] | (unsigned char)V[1][5] | (unsigned char)V[2][5] | (unsigned char)V[3][5];
        if (flags_and == 0) {
            c1 = ((Vf[17] - Vf[9]) * (Vf[0 + 0] - Vf[8]) > (Vf[16] - Vf[8]) * (Vf[1] - Vf[9]));
            c2 = ((Vf[25] - Vf[17]) * (Vf[0] - Vf[16]) > (Vf[24] - Vf[16]) * (Vf[1] - Vf[17]));
            if ((flags_or & 0x10) != 0 || ((c1 ^ g_backface) != 0 && (c2 ^ g_backface) != 0)) {
                n = glow_node_alloc(&ok);
                if (!ok)
                    return NULL;
                nn = (unsigned int *)n;
                *(unsigned short *)(n + 4) = 0;
                NODE_HDR(n)->next = 0;
                *(unsigned short *)(n + 6) = 0x81;
                NODE_HDR(n)->mat = MAT_GLOW_GROUND;
                NODE_HDR(n)->verts[0] = n + RP_BODY(0x40);
                NODE_HDR(n)->verts[1] = n + RP_BODY(0x60);
                NODE_HDR(n)->verts[2] = n + RP_BODY(0x80);
                NODE_HDR(n)->verts[3] = n + RP_BODY(0xa0);
                nn[7] = *(unsigned int *)&t;
                for (i = 0; i < 4; i++) {
                    unsigned int *nv = (unsigned int *)(n + RP_BODY(0x40) + 0x20 * i);
                    nv[0] = V[i][0];
                    nv[1] = V[i][1];
                    nv[2] = V[i][2];
                    nv[3] = V[i][3];
                    nv[5] = V[i][5];
                    nv[4] = (unsigned int)d;
                }
                return n;
            }
        }
    }
    return NULL;
}

/* a camera-facing quad of `size` at (x,y,z): colour `color`, depth a (or the view depth when a == 0) + b */
/* 0x4e3020 */
void glow_queue_billboard(void *cam, float x, float y, float z, unsigned int color, float size, float a, float b)
{
    float *cf = (float *)cam;
    CC_F32 float cx, cy;
    CC_F32 float cz, rz;
    CC_F32 float q, rz2, ang, sx, sy;
    unsigned int t[8];
    unsigned char *n;
    int ok;

    if (!(0.0f >= size)) {
        cx = x * cf[17] + y * cf[20] + z * cf[23];
        cy = x * cf[18] + y * cf[21] + z * cf[24];
        cz = x * cf[19] + y * cf[22] + z * cf[25];
        cx = cx + cf[14];
        cy = cy + cf[15];
        cz = cz + cf[16];
        if (*(int *)&cz > 0x43960000 || *(int *)&cz <= 0x3f800000)
            return;
        rz = 1.0f / cz;
        memset(t, 0, sizeof(t));
        *(float *)&t[0] = g_lens_x * rz * cx + g_proj_ox;
        *(float *)&t[1] = g_lens_y * rz * cy + g_proj_oy;
        t[2] = *(unsigned int *)&cz;
        t[3] = *(unsigned int *)&rz;
        q = rz;
        if ((*(unsigned int *)&a & 0x7fffffffu) == 0)
            a = *(float *)&t[2];
        a = a + b;
        t[2] = *(unsigned int *)&a;
        *(float *)&t[3] = 1.0f / a;
        glow_outcode(t);
        if ((unsigned char)t[5] != 0)
            return;
        t[4] = color;
        n = glow_node_alloc(&ok);
        if (ok) {
            sx = g_lens_x * q * size;
            sy = g_lens_y * q * size;
            rz2 = 1.0f / cz;
            ang = (cy * rz2 + cx * rz2) * 0.5f * 0.25f;
            glow_build_quad(n, 0, MAT_GLOW_QUAD, t, ang, sx, sy);
        }
        /* when out of memory the original still sorts the half-built node */
        zsort_insert_sorted_near(n, DAT_0086fa9c);
    }
}

/* one ring of projected vertices for the beam: n+1 points on a circle of `radius` in the plane of `basis`
   around (x,y,z), transformed to camera space and projected. V[i] = {sx, sy, depth, 1/depth, color, outcode, u, v}
   (u = i/n; the upper 3 bytes of V[i][5] were never initialised in the original) */
static void glow_beam_ring(unsigned int (*V)[8], int n, const float *cf, const float *basis, float x, float y, float z,
                           float ang0, float step, float radius, unsigned int zbits, unsigned int color, float vcoord)
{
    float pts[13 * 3], w1[13 * 3], w2[13 * 3];
    CC_F32 float a, rz;
    int i;

    a = ang0;
    for (i = 0; i < n + 1; i++) {
        pts[i * 3] = (float)(cos_rev(a) * radius);
        pts[i * 3 + 1] = (float)(sin_rev(a) * radius);
        *(unsigned int *)&pts[i * 3 + 2] = zbits;
        a = a + step;
    }
    mat3_xform_vec3_array(n + 1, pts, (float *)basis, w1);
    for (i = 0; i < n + 1; i++) {
        w1[i * 3] = w1[i * 3] + x;
        w1[i * 3 + 1] = w1[i * 3 + 1] + y;
        w1[i * 3 + 2] = w1[i * 3 + 2] + z;
    }
    mat3_xform_vec3_array(n + 1, w1, (float *)&cf[17], w2);
    for (i = 0; i < n + 1; i++) {
        w2[i * 3] = cf[14] + w2[i * 3];
        w2[i * 3 + 1] = cf[15] + w2[i * 3 + 1];
        w2[i * 3 + 2] = cf[16] + w2[i * 3 + 2];
        if ((*(unsigned int *)&w2[i * 3 + 2] & 0x7fffffffu) == 0)
            *(unsigned int *)&w2[i * 3 + 2] = 0x37800080u;
        rz = 1.0f / w2[i * 3 + 2];
        *(float *)&V[i][0] = g_lens_x * rz * w2[i * 3] + g_proj_ox;
        *(float *)&V[i][1] = g_lens_y * rz * w2[i * 3 + 1] + g_proj_oy;
        V[i][2] = *(unsigned int *)&w2[i * 3 + 2];
        *(float *)&V[i][3] = rz;
        V[i][5] = 0;
        glow_outcode(V[i]);
        V[i][4] = color;
        *(float *)&V[i][7] = vcoord;
        *(float *)&V[i][6] = (float)i / (float)n;
    }
}

/* a glowing cone/beam of light as n quads between two rings, lit by the angle between the view and the
   beam axis (basis); flags_a = ARGB colour, flags_b = length (float bits), p8/p9 = inner/outer radius */
/* 0x4e3610 */
void glow_queue_beam_polys(void *cam, float x, float y, float z, float *basis, unsigned int flags_a, unsigned int flags_b,
                           float p8, float p9, float p10, float p11)
{
    float *cf = (float *)cam;
    float d[3];
    CC_F32 float len;
    float dot0, dotb, dotc;
    CC_F32 float ang0, step, at, r, k;
    unsigned int VA[13][8], VB[13][8];
    unsigned char *node, *prev;
    unsigned int *nn;
    unsigned char *vp[4];
    int n, i, ok, ca, cb, cc, cd;
    CC_F32 float m23, m123, M;
    float *z0, *z1, *z2, *z3;

    if (g_glow_disable == 2 || (flags_b & 0x7fffffffu) == 0)
        return;
    d[0] = cf[2] - x;
    d[1] = cf[3] - y;
    d[2] = cf[4] - z;
    len = (float)vec3_length(d);
    if ((*(unsigned int *)&len & 0x7fffffffu) == 0 || *(int *)&len > 0x42c80000)
        return;
    d[0] = d[0] / len;
    d[1] = d[1] / len;
    d[2] = d[2] / len;
    vec3_array_dot(1, d, basis + 6, &dot0);
    vec3_array_dot(1, d, basis, &dotb);
    vec3_array_dot(1, d, basis + 3, &dotc);
    ang0 = ((-0.5f - dotb * 0.5f) - dotc * 0.5f) * 0.5f;
    n = (int)((1.0f - len * 0.01f) * 12.0f);
    if (n > 12) n = 12;
    else if (n < 3) n = 3;
    at = (float)(math_atan2(p9, *(float *)&flags_b) * 5.0f);
    if (1.0f >= at)
        r = (0.05f > at) ? 0.05f : at;
    else
        r = 1.0f;
    if (!((1.0f - r) >= dot0)) {
        /* fade the colour channels when the view is near the edge of the cone */
        k = 1.0f - ((dot0 - (1.0f - r)) * (1.0f / r));
        ca = (unsigned char)(int)((float)((int)flags_a >> 24 & 0xff) * k);
        cb = (unsigned char)(int)((float)((int)flags_a >> 16 & 0xff) * k);
        cc = (unsigned char)(int)((float)((int)flags_a >> 8 & 0xff) * k);
        cd = (unsigned char)(int)((float)(flags_a & 0xff) * k);
        flags_a = ((unsigned int)ca << 24) | ((unsigned int)cb << 16) | ((unsigned int)cc << 8) | (unsigned int)cd;
    }
    step = 1.0f / (float)n;
    glow_beam_ring(VA, n, cf, basis, x, y, z, ang0, step, p9, flags_b, 0, -p10);
    glow_beam_ring(VB, n, cf, basis, x, y, z, ang0, step, p8, 0, flags_a, 1.0f - p10);
    node = NULL;
    prev = NULL;
    for (i = 0; i < n; i++) {
        node = glow_node_alloc(&ok);
        if (!ok)
            return;
        vp[0] = node + RP_BODY(0x40);
        vp[1] = node + RP_BODY(0x60);
        vp[2] = node + RP_BODY(0x80);
        vp[3] = node + RP_BODY(0xa0);
        if (((unsigned char)VA[i + 1][5] & (unsigned char)VA[i][5] & (unsigned char)VB[i][5] & (unsigned char)VB[i + 1][5]) != 0) {
            node = prev;            /* fully off-screen on one side: the node stays unused */
            continue;
        }
        nn = (unsigned int *)node;
        *(unsigned short *)(node + 4) = 0;
        NODE_HDR(node)->next = (RPoly *)prev;
        *(unsigned short *)(node + 6) = 0xc3;
        NODE_HDR(node)->mat = &DAT_008aa3ac;
        NODE_HDR(node)->verts[0] = vp[0];
        NODE_HDR(node)->verts[1] = vp[1];
        NODE_HDR(node)->verts[2] = vp[2];
        NODE_HDR(node)->verts[3] = vp[3];
        memcpy(vp[0], VA[i + 1], 0x20);
        memcpy(vp[1], VA[i], 0x20);
        memcpy(vp[2], VB[i], 0x20);
        memcpy(vp[3], VB[i + 1], 0x20);
        z0 = (float *)(vp[0] + 8);
        z1 = (float *)(vp[1] + 8);
        z2 = (float *)(vp[2] + 8);
        z3 = (float *)(vp[3] + 8);
        m23 = (*z2 > *z3) ? *z2 : *z3;
        m123 = (*z1 > m23) ? *z1 : m23;
        M = (*z0 > m123) ? *z0 : m123;
        *(float *)(node + 0x1c) = M + p11;
        prev = node;
    }
    zsort_insert_sorted_near(node, DAT_0086fa9c);
}

/* flare quad vertex: (vx, vy, 1.0, 0.99998474) with colour; the whole dword v[5] is cleared before the outcode */
static void glow_flare_vertex(unsigned int *v, float vx, float vy, unsigned int color)
{
    *(float *)&v[0] = vx;
    *(float *)&v[1] = vy;
    v[2] = 0x3f800000u;
    v[3] = 0x3f7fff00u;
    v[5] = 0;
    v[4] = color;
    glow_outcode(v);
}

/* fills a flare node: header, 4 pointers, material, link */
static void glow_flare_node(unsigned char *n, void *link, void *material)
{
    *(unsigned short *)(n + 4) = 0;
    NODE_HDR(n)->next = link;
    *(unsigned short *)(n + 6) = 0x81;
    NODE_HDR(n)->mat = material;
    NODE_HDR(n)->verts[0] = n + RP_BODY(0x40);
    NODE_HDR(n)->verts[1] = n + RP_BODY(0x60);
    NODE_HDR(n)->verts[2] = n + RP_BODY(0x80);
    NODE_HDR(n)->verts[3] = n + RP_BODY(0xa0);
}

/* sun flare at screen position (x, y), only for a bright sky pixel: a disc-like quad plus 20 lens-flare
   quads along the line through the screen centre.  idx = base colour (ARGB), scale = flare size. */
/* 0x4e41b0 */
void glow_queue_sun_flare(unsigned int idx, float x, float y, float scale)
{
    unsigned int t[8];
    unsigned int color, shade, rgb, u;
    int rx, ry, rw, rh, i, ok, sel;
    CC_F32 float cx, cy, d1, ratio, c, ang, size, px, py, ex, ey, dxs, dys, fade;
    unsigned char *node = NULL, *prev = NULL;
    unsigned int *v;
    int *p1, *p2;

    rgb = g_render_sampled_pixel_rgb;
    if (g_conntype == 1 || g_cam_dirty != 0 || rgb == 0 ||
        ((int)rgb >> 16 & 0xff) < 0xe0 || ((int)rgb >> 8 & 0xff) < 0xe0 || (rgb & 0xff) < 0xc8)
        return;
    screen_rect_get_clip(&g_screen_rect, &rx, &ry, &rw, &rh);
    cx = (float)(rw * 0.5);
    cy = (float)(rh * 0.5);
    /* is the sun's screen position inside the clip rectangle? */
    *(float *)&t[0] = x;
    *(float *)&t[1] = y;
    t[2] = 0x3f800000u;
    t[3] = 0x3f7fff00u;
    t[4] = idx;
    t[5] = 0;
    glow_outcode(t);
    if ((unsigned char)t[5] != 0)
        return;
    idx |= 0xff000000u;
    d1 = (float)cc_sqrt((y - cy) * (y - cy) + (x - cx) * (x - cx));
    ratio = d1 / cc_sqrt(cy * cy + cx * cx);
    if (ratio >= -1.0f)
        c = (ratio <= 1.0f) ? ratio : 1.0f;
    else
        c = -1.0f;
    ang = c * 0.25f;
    /* main quad (spun by the distance from the centre) */
    node = glow_node_alloc(&ok);
    if (ok) {
        size = scale * 3.0f;
        glow_flare_node(node, prev, MAT_GLOW_SPRITE);
        v = (unsigned int *)(node + RP_BODY(0x40));
        glow_flare_vertex(v, x - sin_rev(ang) * size * g_lens_x, y - cos_rev(ang) * size * g_lens_y, idx);
        v = (unsigned int *)(node + RP_BODY(0x60));
        glow_flare_vertex(v, cos_rev(ang) * size * g_lens_x + x, y - sin_rev(ang) * size * g_lens_y, idx);
        v = (unsigned int *)(node + RP_BODY(0x80));
        glow_flare_vertex(v, sin_rev(ang) * size * g_lens_x + x, cos_rev(ang) * size * g_lens_y + y, idx);
        v = (unsigned int *)(node + RP_BODY(0xa0));
        glow_flare_vertex(v, x - cos_rev(ang) * size * g_lens_x, sin_rev(ang) * size * g_lens_y + y, idx);
        *(unsigned int *)(node + 0x1c) = 0;
        prev = node;
    }
    /* lens flare chain (not when the dashboard view is up) */
    p1 = g_cam_obj_a;
    p2 = g_cam_active;
    sel = (p1 != NULL) ? *p1 : ((p2 != NULL) ? *p2 : 0);
    if (sel != 1 || g_dash_loaded == 0 || DAT_007cbad4 == 0) {
        cx = (float)(rw / 2 + rx);
        cy = (float)(rh / 2 + ry);
        ex = (cx - x) + cx;
        ey = (cy - y) + cy;
        dxs = ex - x;
        dys = ey - y;
        for (i = 0; i < 20; i++) {
            fade = 1.0f - (1.0f - ratio) * (&DAT_005bce98)[i];
            u = (unsigned int)cc_fistp(fade * 65536.0f);
            if ((int)u >= 0x10000)
                u = 0xffff;
            shade = (u >> 8) & 0xff;
            color = (((idx & 0xff00ff00u) >> 8) * shade & 0xff00ff00u) | (((idx & 0x00ff00ffu) * shade >> 8) & 0x00ff00ffu);
            px = dxs * (&DAT_005bcdf8)[i] + x;
            py = dys * (&DAT_005bcdf8)[i] + y;
            size = scale * (&DAT_005bce48)[i] * (1.0f - ratio * 0.75f);
            node = glow_node_alloc(&ok);
            if (!ok)
                return;
            glow_flare_node(node, prev, &DAT_008aa3f4);
            glow_flare_vertex((unsigned int *)(node + RP_BODY(0x40)), px - size * g_lens_x, py - size * g_lens_y, color);
            glow_flare_vertex((unsigned int *)(node + RP_BODY(0x60)), size * g_lens_x + px, py - size * g_lens_y, color);
            glow_flare_vertex((unsigned int *)(node + RP_BODY(0x80)), size * g_lens_x + px, size * g_lens_y + py, color);
            glow_flare_vertex((unsigned int *)(node + RP_BODY(0xa0)), px - size * g_lens_x, size * g_lens_y + py, color);
            *(unsigned int *)(node + 0x1c) = 0;
            prev = node;
        }
    }
    zsort_insert_sorted_near(node, 0.0f);
}
