/* seg043: 3D clip / projection layer (clip_*): window + projection setup, vertex projection,
   outcode based trivial accept/reject and polygon clipping before the THRASH draw calls.
   Vertices are 0x20 bytes: x y z(depth) w(1/z) color outcode(+0x14) u v. */
#include "nfs4.h"
#include <math.h>
#include <string.h>

/* window / projection state (.bss) */

/* vertex access */
#define VF(v, i)  (((float *)(v))[i])
#define VU(v, i)  (((unsigned int *)(v))[i])
#define VI(v, i)  (((int *)(v))[i])
#define VB(v, o)  (((unsigned char *)(v))[o])
#define OUTC(v)   VB(v, 0x14)

/* depth of a projected vertex from its 1/z: z = (1 - w) * scale + bias (w outside [0,1] -> 0) */
#define DEPTH_FIX(v) do { \
        float t_; \
        if ((VB(v, 0xf) & 0x80) == 0 && VI(v, 3) <= 0x3f800000) t_ = 1.0f - VF(v, 3); \
        else t_ = 0.0f; \
        VF(v, 2) = t_; \
        VF(v, 2) = g_k_depth_scale * VF(v, 2); \
        VF(v, 2) = g_k_depth_bias + VF(v, 2); \
    } while (0)

/* NaN-ish pattern check used before handing vertices to the rasterizer */
#define NANP(x)  (((x) | 0x80000000u) == 0xffc00000u)
static int vtx_bad(unsigned int *v)
{
    return NANP(v[0]) || NANP(v[1]) || NANP(v[2]) || NANP(v[3]) || NANP(v[6]) || NANP(v[7]);
}

typedef void (__stdcall *draw2_fn)(void *, void *);
typedef void (__stdcall *draw3_fn)(void *, void *, void *);
typedef void (__stdcall *draw4_fn)(void *, void *, void *, void *);
typedef void (__stdcall *meshfn)(int, void *, void *);
typedef void (__stdcall *fanfn)(int, void *, void *);

#define DRAWLINE   ((draw2_fn)p_THRASH_drawline)
#define DRAWTRI    ((draw3_fn)p_THRASH_drawtri)
#define DRAWQUAD   ((draw4_fn)p_THRASH_drawquad)
#define DRAWTRIMESH ((meshfn)p_THRASH_drawtrimesh)
#define DRAWQUADMESH ((meshfn)p_THRASH_drawquadmesh)
#define DRAWTRIFAN ((fanfn)p_THRASH_drawtrifan)
/* the drivers export drawtrifan as @8 (2 arguments) but the game pushes a third (0x5b0838) and restores ESP with lea
   after the call; code from a compiler that trusts ESP after a __stdcall call would be 4 bytes off and return into
   data (spec R08b T05): there the call passes the 2 arguments the driver takes */
typedef void (__stdcall *fan2fn)(int, void *);
#define FAN_CALL(n, v) ((fan2fn)p_THRASH_drawtrifan)((n), (v))

/* table of reciprocal mantissas: bits 0x7e800000 | (1/f(i) mantissa), f = 1.0 + i/256 + tiny */
/* 0x453db0 */
void clip_init_recip_table(void)
{
    int i;
    unsigned int bits;
    CC_F32 float f;
    CC_F32 float r;

    for (i = 0; i < 0x100; i++) {
        bits = ((unsigned int)i << 15) | 0x3f804000u;
        f = *(float *)&bits;
        r = 1.0f / f;
        (&g_recip_tab)[i] = (*(unsigned int *)&r & 0x7fffffu) | 0x7e800000u;
    }
}

/* s = n * k (or a tiny constant for 0); *recip_out = 1/s; *bias_out = (s + k2) * k3 */
/* 0x453e00 */
void clip_calc_depth_scale(int n, float *bias_out, float *recip_out)
{
    CC_F32 float s;

    if (n == 0)
        *(unsigned int *)&s = 0x322bcc77u;
    else
        s = (float)n * DAT_005938c1;
    *recip_out = 1.0f / s;
    *bias_out = (s + DAT_005938c5) * DAT_005938c9;
}

/* set the clip window (x0,y0,x1,y1) and the depth range; clears the 0x46 scratch vertex flags */
/* 0x453e60 */
void clip_set_window(float x0, float y0, float x1, float y1, float znear, float zfar)
{
    int i;

    g_win_x0 = x0;
    g_win_x1 = x1;
    g_win_y0 = y0;
    g_win_y1 = y1;
    g_zfar = zfar;
    g_znear = znear;
    *(float *)&g_oc_xmin = x0;
    *(float *)&g_oc_xmax = x1;
    *(float *)&g_oc_ymin = y0;
    *(float *)&g_oc_ymax = y1;
    g_one = 1.0f;
    g_izfar = *(int *)&g_zfar;
    g_clip_zmax = *(int *)&g_znear;
    for (i = 0; i < 0x46; i++)
        (*(unsigned int *)((char *)&DAT_0067fdb4 + i * 0x20)) = 0;
}

/* projection scale/offset from the viewport (x,y,w,h) and the field of view `cx`; mirror flips x */
/* 0x453f10 */
void clip_set_projection(float x, float y, float w, float h, float cx, float cy, int mirror)
{
    CC_F32 float half = DAT_005938cd;

    g_lens_scale_x = w * half;
    g_lens_scale_y = h * half;
    g_proj_ox = w * half + x;
    g_proj_oy = half * h + y;
    if ((*(unsigned int *)&cx & 0x7fffffffu) != 0)
        g_lens_x = w / cc_tan(cx * DAT_005938d1);
    else
        g_lens_x = w;
    g_lens_x = g_lens_x * half;
    g_lens_y = -g_lens_x;
    if (mirror)
        g_lens_x = g_lens_y;
    cy = 1.0f + cy;     /* dead store to the by-value argument */
}

/* screen position from camera-space x,y and 1/z; the unrounded product sx*rw feeds the multiply */
#define PROJECT(dst, rw, x_, y_) do {         VF(dst, 3) = (rw);         VF(dst, 0) = g_proj_ox + g_lens_x * (rw) * (x_);         VF(dst, 1) = g_proj_oy + g_lens_y * (rw) * (y_);     } while (0)

/* outcode byte of a projected vertex: 1/2 = left/right, 8/4 = top/bottom, 0x10 = depth */
#define SET_OUTCODE(dst) do {         unsigned char oc_;         if ((VU(dst, 3) & 0x80000000u) == 0 && VI(dst, 3) < g_clip_zmax) {             oc_ = 0;             if ((VU(dst, 1) & 0x80000000u) == 0 && VI(dst, 1) >= g_oc_ymin) {                 if (VI(dst, 1) > g_oc_ymax) oc_ = 4;             } else oc_ = 8;             if ((VU(dst, 0) & 0x80000000u) == 0 && VI(dst, 0) >= g_oc_xmin) {                 if (VI(dst, 0) > g_oc_xmax) oc_ |= 2;             } else oc_ |= 1;         } else {             oc_ = 0x10;         }         OUTC(dst) = oc_;     } while (0)

/* project `count` camera-space vertices (3 floats each) to 0x20-byte screen vertices */
/* 0x453fb0 */
float *clip_project_verts(int count, float *src, float *dst)
{
    float *ret = (float *)(uintptr_t)count;    /* original quirk: count comes back (EAX) when count <= 0 */
    CC_F32 float rw;
    int n;

    if (count > 0) {
        if ((VU(src, 2) & 0x7fffffffu) == 0)
            VU(src, 2) = 0x37800080u;
        rw = 1.0f / src[2];
        ret = src;
        n = count;
        while (--n != -1) {
            CC_F32 float x_ = src[0], y_ = src[1];
            PROJECT(dst, rw, x_, y_);
            VU(dst, 2) = VU(src, 2);
            if (n > 1) {          /* original quirk: the last vertex reuses the previous 1/z */
                if ((VU(src, 5) & 0x7fffffffu) == 0)
                    VU(src, 5) = 0x37800080u;
                rw = 1.0f / src[5];
            }
            SET_OUTCODE(dst);
            src += 3;
            ret = dst;
            dst += 8;
        }
    }
    return ret;
}

/* dst = mat3^T-style product: dst_j = s0*m[j] + s1*m[3+j] + s2*m[6+j] + trans[j] */
#define XFORM(dst, src, mat3, trans) do {         CC_F32 float tx_, ty_, tz_;         tx_ = (src)[0] * (mat3)[0] + (src)[1] * (mat3)[3] + (src)[2] * (mat3)[6] + (trans)[0];         ty_ = (src)[0] * (mat3)[1] + (src)[1] * (mat3)[4] + (src)[2] * (mat3)[7] + (trans)[1];         tz_ = (src)[0] * (mat3)[2] + (src)[1] * (mat3)[5] + (src)[2] * (mat3)[8] + (trans)[2];         (dst)[0] = tx_; (dst)[1] = ty_; (dst)[2] = tz_;         if (VU(dst, 2) == 0x3f800000u) VU(dst, 2) = 0x37800080u;     } while (0)

/* transform `count` vertices by mat3 + trans, then project them (pipelined: the 1/z of the next
   vertex is computed while projecting the current one) */
/* 0x454100 */
void clip_transform_project_verts(int count, float *src, float *mat3, float *trans, float *dst)
{
    CC_F32 float rw;
    int n;
    CC_F32 float x_, y_;

    if (count <= 0)
        return;
    XFORM(dst, src, mat3, trans);
    rw = 1.0f / dst[2];
    n = count - 1;
    while (n > 0) {
        XFORM(dst + 8, src + 3, mat3, trans);
        x_ = dst[0]; y_ = dst[1];
        PROJECT(dst, rw, x_, y_);
        rw = 1.0f / dst[10];
        SET_OUTCODE(dst);
        src += 3;
        dst += 8;
        n--;
    }
    x_ = dst[0]; y_ = dst[1];
    PROJECT(dst, rw, x_, y_);
    SET_OUTCODE(dst);
}

/* clip and draw a line between two projected vertices */
/* 0x4543d0 */
void clip_draw_line(float *v0, unsigned int *v1)
{
    float pts[16];      /* the two vertices copied (0x20 bytes each) */
    float out[16];      /* clipped result */
    int k;

    if ((OUTC(v0) & OUTC(v1)) != 0)
        return;
    if (OUTC(v0) == 0 && OUTC(v1) == 0) {
        DEPTH_FIX(v0);
        DEPTH_FIX(v1);
        if (!vtx_bad((unsigned int *)v0) && !vtx_bad(v1))
            DRAWLINE(v0, v1);
        return;
    }
    memcpy(pts, v0, 32);        /* raw copies: a float copy would quiet signalling NaN payloads */
    memcpy(pts + 8, v1, 32);
    for (k = 0; k < 2; k++) {
        float *cur = pts + k * 8;
        float *oth = pts + (k == 0) * 8;
        float *o = out + k * 8;
        CC_F32 float t;

        memcpy(o, cur, 32);
        /* the differences are stored as floats (rounded) before the multiply by t */
        if (VU(cur, 5) & 0x10) {
            CC_F32 float dx, dy;
            t = (cur[3] - g_znear) / (cur[3] - oth[3]);
            dx = cur[0] - oth[0];
            dy = cur[1] - oth[1];
            o[0] = cur[0] - dx * t;
            o[1] = cur[1] - dy * t;
            o[3] = g_znear;
        }
        if (VU(cur, 5) & 1) {
            CC_F32 float dy, dw;
            t = (cur[0] - g_win_x0) / (cur[0] - oth[0]);
            dy = cur[1] - oth[1];
            dw = cur[3] - oth[3];
            o[0] = g_win_x0;
            o[1] = cur[1] - dy * t;
            o[3] = cur[3] - dw * t;
        }
        if (VU(cur, 5) & 2) {
            CC_F32 float dy, dw;
            t = (cur[0] - g_win_x1) / (cur[0] - oth[0]);
            dy = cur[1] - oth[1];
            dw = cur[3] - oth[3];
            o[0] = g_win_x1;
            o[1] = cur[1] - dy * t;
            o[3] = cur[3] - dw * t;
        }
        if (VU(cur, 5) & 8) {
            CC_F32 float dx, dw;
            t = (cur[1] - g_win_y0) / (cur[1] - oth[1]);
            dx = cur[0] - oth[0];
            dw = cur[3] - oth[3];
            o[0] = cur[0] - dx * t;
            o[1] = g_win_y0;
            o[3] = cur[3] - dw * t;
        }
        if (VU(cur, 5) & 4) {
            CC_F32 float dx, dw;
            t = (cur[1] - g_win_y1) / (cur[1] - oth[1]);
            dx = cur[0] - oth[0];
            dw = cur[3] - oth[3];
            o[0] = cur[0] - dx * t;
            o[1] = g_win_y1;
            o[3] = cur[3] - dw * t;
        }
        if (o[1] < g_win_y0) return;
        if (g_win_y1 < o[1]) return;
        if (o[0] < g_win_x0) return;
        if (g_win_x1 < o[0]) return;
        if (o[3] < 0.0f) return;
        if (0x3f800000 < VI(o, 3)) return;
    }
    VU(out, 5) = 0;
    VU(out, 13) = 0;
    DEPTH_FIX(out);
    DEPTH_FIX(out + 8);
    DRAWLINE(out, out + 8);
}

#define VERT(verts, i)  ((char *)(verts) + (i) * 0x20)

/* triangle list: whole mesh to the rasterizer when every vertex is inside, else per triangle */
/* 0x4549c0 */
void clip_draw_tri_mesh(int count, void *verts, int *idx)
{
    unsigned char oc_or, oc_and;
    int *p;
    int i;

    oc_or = OUTC(VERT(verts, idx[0])) | OUTC(VERT(verts, idx[1])) | OUTC(VERT(verts, idx[2]));
    oc_and = OUTC(VERT(verts, idx[0])) & OUTC(VERT(verts, idx[1])) & OUTC(VERT(verts, idx[2]));
    p = idx + 3;
    for (i = 1; i < count; i++) {
        oc_or = oc_or | OUTC(VERT(verts, p[0])) | OUTC(VERT(verts, p[1])) | OUTC(VERT(verts, p[2]));
        oc_and = oc_and & OUTC(VERT(verts, p[0])) & OUTC(VERT(verts, p[1])) & OUTC(VERT(verts, p[2]));
        p += 3;
    }
    if (oc_and != 0)
        return;
    p = idx;
    if (oc_or == 0) {
        for (i = 0; i < count; i++) {
            DEPTH_FIX(VERT(verts, p[0]));
            DEPTH_FIX(VERT(verts, p[1]));
            DEPTH_FIX(VERT(verts, p[2]));
            p += 3;
        }
        DRAWTRIMESH(count, verts, idx);
    } else {
        for (i = 0; i < count; i++) {
            clip_draw_tri(VERT(verts, p[0]), VERT(verts, p[1]), VERT(verts, p[2]));
            p += 3;
        }
    }
}

/* one triangle: accept (draw), reject, or clip into a fan */
/* 0x454cd0 */
void clip_draw_tri(void *v0, void *v1, void *v2)
{
    unsigned char oc[4];
    void *tv[3];
    unsigned char oc_or;

    oc[0] = OUTC(v0);
    oc[1] = OUTC(v1);
    oc[2] = OUTC(v2);
    if ((oc[2] & oc[0] & oc[1]) != 0)
        return;
    oc_or = oc[2] | oc[0] | oc[1];
    if (oc_or == 0) {
        DEPTH_FIX((char *)v0);
        DEPTH_FIX((char *)v1);
        DEPTH_FIX((char *)v2);
        DRAWTRI(v0, v1, v2);
        return;
    }
    tv[0] = v0;
    tv[1] = v1;
    tv[2] = v2;
    clip_tri_to_fan(tv, oc, oc_or);
}

/* one quad: draw whole when inside, else as two triangles (v0,v1,v2) (v0,v2,v3) */
/* 0x454e60 */
void clip_draw_quad(unsigned int *v0, unsigned int *v1, unsigned int *v2, unsigned int *v3)
{
    unsigned char oc[4];
    void *tv[3];
    unsigned char c;

    oc[0] = (unsigned char)v0[5];
    oc[1] = (unsigned char)v1[5];
    oc[2] = (unsigned char)v2[5];
    oc[3] = (unsigned char)v3[5];
    if ((oc[3] & oc[0] & oc[1] & oc[2]) != 0)
        return;
    if (oc[3] == 0 && oc[0] == 0 && oc[1] == 0 && oc[2] == 0) {
        DEPTH_FIX(v0);
        DEPTH_FIX(v1);
        DEPTH_FIX(v2);
        DEPTH_FIX(v3);
        DRAWQUAD(v0, v1, v2, v3);
        return;
    }
    if ((oc[2] & oc[0] & oc[1]) == 0) {
        c = oc[2] | oc[0] | oc[1];
        if (c == 0) {
            DEPTH_FIX(v0);
            DEPTH_FIX(v1);
            DEPTH_FIX(v2);
            if (!vtx_bad(v0) && !vtx_bad(v1) && !vtx_bad(v2))
                DRAWTRI(v0, v1, v2);
        } else {
            tv[0] = v0; tv[1] = v1; tv[2] = v2;
            clip_tri_to_fan(tv, oc, c);
        }
    }
    if ((oc[3] & oc[0] & oc[2]) == 0) {
        c = oc[3] | oc[0] | oc[2];
        if (c == 0) {
            DEPTH_FIX(v0);
            DEPTH_FIX(v2);
            DEPTH_FIX(v3);
            if (!vtx_bad(v0) && !vtx_bad(v2) && !vtx_bad(v3))
                DRAWTRI(v0, v2, v3);
        } else {
            oc[1] = oc[2];
            oc[2] = oc[3];
            tv[0] = v0; tv[1] = v2; tv[2] = v3;
            clip_tri_to_fan(tv, oc, c);
        }
    }
}

/* quad: whole quad when inside (no depth fix), else its two triangles */
/* 0x455600 */
void clip_draw_quad_or_split(void *v0, void *v1, void *v2, void *v3)
{
    unsigned char oc[4];
    void *tv[3];
    unsigned char c;

    oc[0] = OUTC(v0);
    oc[1] = OUTC(v1);
    oc[2] = OUTC(v2);
    oc[3] = OUTC(v3);
    if ((oc[3] & oc[0] & oc[1] & oc[2]) != 0)
        return;
    if (oc[3] == 0 && oc[0] == 0 && oc[1] == 0 && oc[2] == 0) {
        DRAWQUAD(v0, v1, v2, v3);
        return;
    }
    if ((oc[2] & oc[0] & oc[1]) == 0) {
        c = oc[2] | oc[0] | oc[1];
        if (c == 0) {
            DRAWTRI((void *)v0, (void *)v1, (void *)v2);
        } else {
            tv[0] = v0; tv[1] = v1; tv[2] = v2;
            clip_tri_to_fan(tv, oc, c);
        }
    }
    if ((oc[3] & oc[0] & oc[2]) == 0) {
        c = oc[3] | oc[0] | oc[2];
        if (c == 0) {
            DRAWTRI((void *)v0, (void *)v2, (void *)v3);
            return;
        }
        oc[1] = oc[2];
        oc[2] = oc[3];
        tv[0] = v0; tv[1] = v2; tv[2] = v3;
        clip_tri_to_fan(tv, oc, c);
    }
}

/* quad as two triangles (v0,v1,v2) (v0,v2,v3) */
/* 0x455750 */
void clip_draw_quad_split(void *v0, void *v1, void *v2, void *v3)
{
    unsigned char oc[4];
    void *tv[3];
    unsigned char c;

    oc[0] = OUTC(v0);
    oc[1] = OUTC(v1);
    oc[2] = OUTC(v2);
    oc[3] = OUTC(v3);
    if ((oc[3] & oc[0] & oc[1] & oc[2]) != 0)
        return;
    if ((oc[2] & oc[0] & oc[1]) == 0) {
        c = oc[2] | oc[0] | oc[1];
        if (c == 0) {
            DRAWTRI((void *)v0, (void *)v1, (void *)v2);
        } else {
            tv[0] = v0; tv[1] = v1; tv[2] = v2;
            clip_tri_to_fan(tv, oc, c);
        }
    }
    if ((oc[3] & oc[0] & oc[2]) == 0) {
        c = oc[3] | oc[0] | oc[2];
        if (c == 0) {
            DRAWTRI((void *)v0, (void *)v2, (void *)v3);
            return;
        }
        oc[1] = oc[2];
        oc[2] = oc[3];
        tv[0] = v0; tv[1] = v2; tv[2] = v3;
        clip_tri_to_fan(tv, oc, c);
    }
}

/* depth fix for the checked variants: w = 1/z (65535 if z==0), outcode word cleared,
   z = (1 - w) * scale + bias */
static void checked_fix(unsigned int *v)
{
    CC_F32 float w;
    CC_F32 float d;

    if ((v[2] & 0x7fffffffu) == 0)
        w = 65535.0f;
    else
        w = 1.0f / *(float *)&v[2];
    v[5] = 0;
    if ((*(unsigned int *)&w & 0x80000000u) == 0 && *(int *)&w <= 0x3f800000)
        d = 1.0f - w;
    else
        d = 0.0f;
    *(float *)&v[2] = d;
    *(float *)&v[2] = g_k_depth_scale * *(float *)&v[2];
    *(float *)&v[2] = g_k_depth_bias + *(float *)&v[2];
}

/* triangle with raw depth in +8: temporarily rewrites the depth, draws, restores */
static void checked_tri_inside(unsigned int *v0, unsigned int *v1, unsigned int *v2)
{
    unsigned int s0 = v0[2], s1 = v1[2], s2 = v2[2];

    checked_fix(v0);
    checked_fix(v1);
    checked_fix(v2);
    if (!vtx_bad(v0) && !vtx_bad(v1) && !vtx_bad(v2))
        DRAWTRI(v0, v1, v2);
    v0[2] = s0;
    v1[2] = s1;
    v2[2] = s2;
}

/* 0x455870 */
void clip_draw_tri_checked(unsigned int *v0, unsigned int *v1, unsigned int *v2)
{
    unsigned char oc[4];
    void *tv[3];
    unsigned char c;

    oc[0] = (unsigned char)v0[5];
    oc[1] = (unsigned char)v1[5];
    oc[2] = (unsigned char)v2[5];
    if ((oc[2] & oc[0] & oc[1]) != 0)
        return;
    c = oc[2] | oc[0] | oc[1];
    if (c == 0) {
        checked_tri_inside(v0, v1, v2);
        return;
    }
    tv[0] = v0; tv[1] = v1; tv[2] = v2;
    clip_tri_checked_to_tris(tv, oc, c);
}

/* quad list: like clip_draw_tri_mesh with 4 indices per face */
/* 0x455c30 */
void clip_draw_quad_mesh(int count, void *verts, int *idx)
{
    unsigned char oc_or, oc_and;
    int *p;
    int i;

    oc_or = OUTC(VERT(verts, idx[3])) | OUTC(VERT(verts, idx[2])) | OUTC(VERT(verts, idx[0]))
            | OUTC(VERT(verts, idx[1]));
    oc_and = OUTC(VERT(verts, idx[3])) & OUTC(VERT(verts, idx[0])) & OUTC(VERT(verts, idx[1]))
             & OUTC(VERT(verts, idx[2]));
    p = idx + 4;
    for (i = 1; i < count; i++) {
        oc_or = oc_or | OUTC(VERT(verts, p[0])) | OUTC(VERT(verts, p[1])) | OUTC(VERT(verts, p[2]))
                | OUTC(VERT(verts, p[3]));
        oc_and = oc_and & OUTC(VERT(verts, p[0])) & OUTC(VERT(verts, p[1])) & OUTC(VERT(verts, p[2]))
                 & OUTC(VERT(verts, p[3]));
        p += 4;
    }
    if (oc_and != 0)
        return;
    p = idx;
    if (oc_or == 0) {
        for (i = 0; i < count; i++) {
            DEPTH_FIX(VERT(verts, p[0]));
            DEPTH_FIX(VERT(verts, p[1]));
            DEPTH_FIX(VERT(verts, p[2]));
            DEPTH_FIX(VERT(verts, p[3]));
            p += 4;
        }
        DRAWQUADMESH(count, verts, idx);
    } else {
        for (i = 0; i < count; i++) {
            clip_draw_quad((unsigned int *)VERT(verts, p[0]), (unsigned int *)VERT(verts, p[1]),
                           (unsigned int *)VERT(verts, p[2]), (unsigned int *)VERT(verts, p[3]));
            p += 4;
        }
    }
}

/* 0x456000 */
void clip_draw_quad_checked(unsigned int *v0, unsigned int *v1, unsigned int *v2, unsigned int *v3)
{
    unsigned char oc[4];
    void *tv[3];
    unsigned char c;

    oc[0] = (unsigned char)v0[5];
    oc[1] = (unsigned char)v1[5];
    oc[2] = (unsigned char)v2[5];
    oc[3] = (unsigned char)v3[5];
    if ((oc[3] & oc[0] & oc[1] & oc[2]) != 0)
        return;
    if (oc[3] == 0 && oc[0] == 0 && oc[1] == 0 && oc[2] == 0) {
        unsigned int s0 = v0[2], s1 = v1[2], s2 = v2[2], s3 = v3[2];

        checked_fix(v0);
        checked_fix(v1);
        checked_fix(v2);
        checked_fix(v3);
        if (!vtx_bad(v0) && !vtx_bad(v1) && !vtx_bad(v2) && !vtx_bad(v3))
            DRAWQUAD(v0, v1, v2, v3);
        v0[2] = s0;
        v1[2] = s1;
        v2[2] = s2;
        v3[2] = s3;
        return;
    }
    if ((oc[2] & oc[0] & oc[1]) == 0) {
        c = oc[2] | oc[0] | oc[1];
        if (c == 0) {
            checked_tri_inside(v0, v1, v2);
        } else {
            tv[0] = v0; tv[1] = v1; tv[2] = v2;
            clip_tri_checked_to_tris(tv, oc, c);
        }
    }
    if ((oc[3] & oc[0] & oc[2]) == 0) {
        c = oc[3] | oc[0] | oc[2];
        if (c == 0) {
            checked_tri_inside(v0, v2, v3);
            return;
        }
        oc[1] = oc[2];
        oc[2] = oc[3];
        tv[0] = v0; tv[1] = v2; tv[2] = v3;
        clip_tri_checked_to_tris(tv, oc, c);
    }
}

/* ---- polygon clipping scratch (all in .bss/.data of the original) ---- */
#define g_clip_verts    ((float *)&DAT_0067f3c8)   /* interpolated vertices, 9 floats each */
#define g_fan_out       ((unsigned int *)&DAT_00680660)  /* output fan, 8 dwords per vertex */

typedef struct {
    float **in;             /* vertex pointers of the current polygon */
    unsigned char *inc;     /* their outcodes */
    int n;
    float **out;            /* free area of the pointer / outcode arrays */
    unsigned char *outc;
    int nv;                 /* interpolated vertices used so far */
    int colmode;            /* 0: colors identical, no interpolation */
    int fa, fc;             /* interpolate alpha / rgb */
} FanSt;

/* color channels of an interpolated vertex: copied, or interpolated by t */
#define FAN_COLORS(O, P6, P7, t) do { \
        if (s->colmode == 0) { \
            (O)[5] = (P6)[5]; (O)[6] = (P6)[6]; (O)[7] = (P6)[7]; (O)[8] = (P6)[8]; \
        } else { \
            float ca_, cd_; \
            if (s->fa) ca_ = (P6)[5] - ((P6)[5] - (P7)[5]) * (t); else ca_ = (P6)[5]; \
            (O)[5] = ca_; \
            if (s->fc) { \
                (O)[6] = (P6)[6] - ((P6)[6] - (P7)[6]) * (t); \
                (O)[7] = (P6)[7] - ((P6)[7] - (P7)[7]) * (t); \
                cd_ = (P6)[8] - ((P6)[8] - (P7)[8]) * (t); \
            } else { \
                (O)[6] = (P6)[6]; (O)[7] = (P6)[7]; cd_ = (P6)[8]; \
            } \
            (O)[8] = cd_; \
        } \
    } while (0)

/* one Sutherland-Hodgman pass of the polygon against the plane `bit` (0x10 depth, 4/8 bottom/top,
   1/2 left/right). Returns the new vertex count or -1 when fewer than 3 remain. */
static int fan_pass(FanSt *s, int bit)
{
    int nout = 0, cur = s->n - 1, nxt = 0, cnt = s->n;
    float *p6, *p7, *o;
    CC_F32 float t;
    CC_F32 float t1;
    unsigned char *oc;

    do {
        if ((s->inc[cur] & bit) == 0) {
            s->out[nout] = s->in[cur];
            s->outc[nout] = s->inc[cur];
            nout++;
        }
        if (((s->inc[nxt] ^ s->inc[cur]) & bit) != 0) {
            p6 = s->in[cur];
            p7 = s->in[nxt];
            o = g_clip_verts + s->nv * 9;
            if (bit == 0x10) {
                t1 = 1.0f / (p6[2] - p7[2]);
                t = (p6[2] - g_znear) * t1;
                o[0] = p6[0] - (p6[0] - p7[0]) * t;
                o[1] = p6[1] - (p6[1] - p7[1]) * t;
                o[3] = p6[3] - (p6[3] - p7[3]) * t;
                o[4] = p6[4] - (p6[4] - p7[4]) * t;
                if (0x3f800000 < *(int *)&t || t < 0.0f)
                    t = p6[2] * t1;
                FAN_COLORS(o, p6, p7, t);
                o[2] = g_znear;
                oc = &s->outc[nout];
                *oc = 0x10;
                if (o[1] >= g_win_y0) { if (o[1] > g_win_y1) *oc |= 4; } else *oc |= 8;
                oc = &s->outc[nout];
                if (o[0] >= g_win_x0) { if (o[0] > g_win_x1) *oc |= 2; } else *oc |= 1;
            } else if (bit == 4 || bit == 8) {
                float lim = (bit == 4) ? g_win_y1 : g_win_y0;
                t = (p6[1] - lim) / (p6[1] - p7[1]);
                o[0] = p6[0] - (p6[0] - p7[0]) * t;
                o[2] = p6[2] - (p6[2] - p7[2]) * t;
                o[3] = p6[3] - (p6[3] - p7[3]) * t;
                o[4] = p6[4] - (p6[4] - p7[4]) * t;
                FAN_COLORS(o, p6, p7, t);
                o[1] = lim;
                oc = &s->outc[nout];
                *oc = (unsigned char)((s->inc[cur] & 0xf0) | bit);
                if (o[0] >= g_win_x0) { if (o[0] > g_win_x1) *oc |= 2; } else *oc |= 1;
            } else {
                float lim = (bit == 1) ? g_win_x0 : g_win_x1;
                t = (p6[0] - lim) / (p6[0] - p7[0]);
                o[1] = p6[1] - (p6[1] - p7[1]) * t;
                o[2] = p6[2] - (p6[2] - p7[2]) * t;
                o[3] = p6[3] - (p6[3] - p7[3]) * t;
                o[4] = p6[4] - (p6[4] - p7[4]) * t;
                FAN_COLORS(o, p6, p7, t);
                o[0] = lim;
                s->outc[nout] = (unsigned char)((s->inc[cur] & 0xfc) | bit);
            }
            s->out[nout] = o;
            s->nv++;
            nout++;
        }
        cur = nxt;
        cnt--;
        nxt++;
    } while (cnt > 0);
    if (nout < 3)
        return -1;
    s->in = s->out;
    s->inc = s->outc;
    s->n = nout;
    s->out += nout;
    s->outc += nout;
    return nout;
}

/* OR of all outcodes of the current polygon */
static unsigned char fan_or(FanSt *s)
{
    int i = s->n - 1;
    unsigned char r = s->inc[i];
    do {
        i--;
        r |= s->inc[i];
    } while (i > 0);
    return r;
}

/* clip a triangle (3 vertex pointers, their outcodes, or of the outcodes) against the window and
   emit the result as a triangle fan; -1 when nothing is left */
/* 0x456c00 */
int clip_tri_to_fan(void **tri_verts, unsigned char *outcodes, unsigned char or_code)
{
    FanSt st;
    unsigned int *src;
    float *w;
    int i, cnt;
    unsigned int c0, c1, c2;
    unsigned int *o8;
    unsigned char orc;

    st.in = (&g_fan_tab);
    st.n = 3;
    st.nv = 0;
    st.colmode = 1;
    st.fa = 1;
    st.fc = 1;
    for (i = 0; i < 3; i++) {
        unsigned int c;
        src = (unsigned int *)tri_verts[i];
        w = (float *)((char *)&DAT_0067f060 + i * 0x24);
        w[3] = ((float *)src)[6] * ((float *)src)[3];
        w[4] = ((float *)src)[7] * ((float *)src)[3];
        w[0] = ((float *)src)[0];
        w[1] = ((float *)src)[1];
        w[2] = ((float *)src)[3];
        c = src[4];
        w[5] = (float)(c >> 24);
        w[6] = (float)((c & 0xff0000u) >> 16);
        w[7] = (float)((c & 0xff00u) >> 8);
        w[8] = (float)(c & 0xffu);
    }
    c0 = ((unsigned int *)tri_verts[0])[4];
    c1 = ((unsigned int *)tri_verts[1])[4];
    c2 = ((unsigned int *)tri_verts[2])[4];
    if (c0 == c1 && c0 == c2) {
        st.colmode = c0 ^ c2;
    } else {
        if ((c0 & 0xff000000u) == (c1 & 0xff000000u) && (c0 & 0xff000000u) == (c2 & 0xff000000u))
            st.fa = 0;
        if ((c0 & 0xffffffu) == (c1 & 0xffffffu) && (c0 & 0xffffffu) == (c2 & 0xffffffu))
            st.fc = 0;
    }
    st.inc = outcodes;
    st.out = (&g_clip_vptr);
    st.outc = (&g_clip_codes);
    orc = or_code;
    if (orc & 0x10) {
        if (fan_pass(&st, 0x10) < 0)
            return -1;
        orc = fan_or(&st);
    }
    if (orc & 0xc) {
        if (orc & 4)
            if (fan_pass(&st, 4) < 0)
                return -1;
        if (orc & 8)
            if (fan_pass(&st, 8) < 0)
                return -1;
        orc = fan_or(&st);
    }
    if (orc & 3) {
        if (orc & 1)
            if (fan_pass(&st, 1) < 0)
                return -1;
        if (orc & 2)
            if (fan_pass(&st, 2) < 0)
                return -1;
    }
    cnt = 0;
    o8 = g_fan_out;
    if (st.n != 0) {
        unsigned int *p = (unsigned int *)st.in[0];
        int left = st.n;
        float **ip = st.in;

        if (NANP(p[0]) || NANP(p[1]) || NANP(p[2]))
            return 0;
        do {
            CC_F32 float rw, d, rcp;
            p = (unsigned int *)*ip;
            rw = *(float *)&p[2];
            rcp = 1.0f / rw;
            ((float *)o8)[3] = rw;
            if ((((unsigned char *)p)[0xb] & 0x80) == 0 && (int)p[2] <= 0x3f800000)
                d = 1.0f - rw;
            else
                d = 0.0f;
            ((float *)o8)[2] = d;
            ((float *)o8)[0] = ((float *)p)[0];
            ((float *)o8)[2] = g_k_depth_scale * ((float *)o8)[2];
            ((float *)o8)[1] = ((float *)p)[1];
            ((float *)o8)[6] = ((float *)p)[3] * rcp;
            o8[4] = ((unsigned int)cc_fistp(((float *)p)[5]) << 24)
                    | (((unsigned int)cc_fistp(((float *)p)[6]) & 0xffu) << 16)
                    | (((unsigned int)cc_fistp(((float *)p)[7]) & 0xffu) << 8)
                    | ((unsigned int)cc_fistp(((float *)p)[8]) & 0xffu);
            ((float *)o8)[7] = ((float *)p)[4] * rcp;
            ((float *)o8)[2] = g_k_depth_bias + ((float *)o8)[2];
            o8[5] = 0;
            ip++;
            if (!NANP(o8[0]) && !NANP(o8[1]) && !NANP(o8[2]) && !NANP(o8[3])) {
                cnt++;
                o8 += 8;
            }
            left--;
        } while (left != 0);
    }
    FAN_CALL(cnt - 2, g_fan_out);
    return 0;
}

/* polygon record (3 vertex pointers at +8/+0xc/+0x10, uv at +0x20.., optional second texture
   uv at +0x54.. with texture id at +0x50): clip against the near plane only and draw as a fan,
   with render_setstate calls around it (second pass for the second texture) */
/* poly is a draw-list command of seg059 (an RPoly, type 3 node): its header pointers by PSLOT, and its body (from
   +0x20) by RP_BODY, which on x86-64 with the layout lies past the block of the header (as in seg059; spec R09b) */
#define RP_BODY(o)    ((o) + (PSIZE(RPoly) - 0x20))

/* 0x457ef0 */
int clip_poly_with_state(void *poly, unsigned char or_code)
{
    unsigned char codes[4];
    float **vp = (&g_poly_tab);
    unsigned char *inc = codes;
    int n = 3, nv = 0, i, cnt, has2;
    float **outp = (&g_clip_vptr);
    unsigned char *outc = (&g_clip_codes);
    unsigned int *o8;

    has2 = (*(int *)((char *)poly + RP_BODY(0x50)) != 0 && (*(unsigned char *)((char *)poly + 7) & 0x40) != 0) ? 1 : 0;
    for (i = 0; i < 3; i++) {
        float *pv = *(float **)PSLOTN(RPoly, poly, 0x8, i);     /* vertex pointer slots +8, +0xc, +0x10 */
        float *w = (float *)((char *)&DAT_0067f0cc + i * 0x24);

        codes[i] = OUTC(pv);
        w[0] = pv[0];
        w[1] = pv[1];
        w[2] = pv[3];
        w[3] = *(float *)((char *)poly + RP_BODY(0x20 + i * 8)) * pv[3];
        w[4] = *(float *)((char *)poly + RP_BODY(0x24 + i * 8)) * pv[3];
        w[5] = *(float *)((char *)poly + RP_BODY(0x54 + i * 8)) * pv[3];
        w[6] = *(float *)((char *)poly + RP_BODY(0x58 + i * 8)) * pv[3];
    }
    if (or_code & 0x10) {
        int cur = n - 1, nxt = 0, left = n, nout = 0;

        do {
            if ((inc[cur] & 0x10) == 0) {
                outp[nout] = vp[cur];
                outc[nout] = inc[cur];
                nout++;
            }
            if (((inc[nxt] ^ inc[cur]) & 0x10) != 0) {
                float *p6 = vp[cur], *p7 = vp[nxt];
                float *o = g_clip_verts + nv * 9;
                CC_F32 float t, t1;
                unsigned char *oc;

                t1 = 1.0f / (p6[2] - p7[2]);
                t = (p6[2] - g_znear) * t1;
                o[0] = p6[0] - (p6[0] - p7[0]) * t;
                o[1] = p6[1] - (p6[1] - p7[1]) * t;
                o[3] = p6[3] - (p6[3] - p7[3]) * t;
                o[4] = p6[4] - (p6[4] - p7[4]) * t;
                if (has2) {
                    o[5] = p6[5] - (p6[5] - p7[5]) * t;
                    o[6] = p6[6] - (p6[6] - p7[6]) * t;
                }
                o[2] = g_znear;
                oc = &outc[nout];
                *oc = 0x10;
                if (o[1] >= g_win_y0) { if (o[1] > g_win_y1) *oc |= 4; } else *oc |= 8;
                oc = &outc[nout];
                if (o[0] >= g_win_x0) { if (o[0] > g_win_x1) *oc |= 2; } else *oc |= 1;
                outp[nout] = o;
                nv++;
                nout++;
            }
            cur = nxt;
            left--;
            nxt++;
        } while (left > 0);
        if (nout < 3)
            return -1;
        vp = outp;
        n = nout;
    }
    cnt = 0;
    o8 = g_fan_out;
    if (n != 0) {
        unsigned int *p = (unsigned int *)vp[0];

        if (NANP(p[0]) || NANP(p[1]) || NANP(p[2]))
            return 0;
        do {
            CC_F32 float rcp;

            p = (unsigned int *)*vp;
            rcp = 1.0f / ((float *)p)[2];
            ((float *)o8)[0] = ((float *)p)[0];
            ((float *)o8)[1] = ((float *)p)[1];
            ((float *)o8)[6] = ((float *)p)[3] * rcp;
            ((float *)o8)[7] = ((float *)p)[4] * rcp;
            o8[5] = 0;
            o8[4] = 0xffffffffu;
            if (has2) {
                ((float *)o8)[3] = ((float *)p)[5] * rcp;
                ((float *)o8)[2] = ((float *)p)[6] * rcp;
            }
            vp++;
            if (!NANP(o8[0]) && !NANP(o8[1])) {
                cnt++;
                o8 += 8;
            }
            n--;
        } while (n != 0);
    }
    render_setstate(0x68, 0);
    render_setstate(1, *(int *)((char *)poly + 0x18));
    FAN_CALL(cnt - 2, g_fan_out);
    if (has2) {
        render_setstate(0x68, 1);
        render_setstate(1, *(int *)((char *)poly + RP_BODY(0x50)));
        for (i = 0; i < cnt; i++) {
            g_fan_out[i * 8 + 6] = g_fan_out[i * 8 + 3];
            g_fan_out[i * 8 + 7] = g_fan_out[i * 8 + 2];
        }
    }
    FAN_CALL(cnt - 2, g_fan_out);
    return 0;
}

/* ---- clip_tri_checked_to_tris: same pass structure as clip_tri_to_fan, vertices keep the
   0x20-byte layout (x y 1/z w color outcode u/w v/w), colors are interpolated per channel ---- */
#define g_chk_verts     ((float *)&DAT_0067fda0)   /* interpolated vertices, 8 floats each */

/* one color channel: c6 - round((c6 - c7) * t) */
#define CHAN(c6, c7, sh, t) \
    ((int)(((c6) >> (sh)) & 0xffu) - cc_fistp((float)((int)(((c6) >> (sh)) & 0xffu) - (int)(((c7) >> (sh)) & 0xffu)) * (t)))

static unsigned int chk_color(unsigned int c6, unsigned int c7, float t)
{
    int a, r, g, b;

    a = CHAN(c6, c7, 24, t);
    r = CHAN(c6, c7, 16, t);
    g = CHAN(c6, c7, 8, t);
    b = (int)(c6 & 0xffu) - cc_fistp((float)((int)(c6 & 0xffu) - (int)(c7 & 0xffu)) * t);
    return ((unsigned int)r << 16 | (unsigned int)a << 24) | (unsigned int)g << 8 | (unsigned int)b;
}

static int chk_pass(FanSt *s, int bit)
{
    int nout = 0, cur = s->n - 1, nxt = 0, cnt = s->n;
    float *p6, *p7, *o;
    CC_F32 float t;
    CC_F32 float d0, d1, d2, d3, d4;
    unsigned char *oc;

    do {
        if ((s->inc[cur] & bit) == 0) {
            s->out[nout] = s->in[cur];
            s->outc[nout] = s->inc[cur];
            nout++;
        }
        if (((s->inc[nxt] ^ s->inc[cur]) & bit) != 0) {
            p6 = s->in[cur];
            p7 = s->in[nxt];
            o = g_chk_verts + s->nv * 8;
            if (bit == 0x10) {
                t = (p6[2] - g_znear) / (p6[2] - p7[2]);
                d0 = p6[0] - p7[0];
                d1 = p6[1] - p7[1];
                d2 = p6[3] - p7[3];
                d3 = p6[6] - p7[6];
                d4 = p6[7] - p7[7];
                o[0] = p6[0] - d0 * t;
                o[1] = p6[1] - d1 * t;
                o[3] = p6[3] - d2 * t;
                o[6] = p6[6] - d3 * t;
                o[7] = p6[7] - d4 * t;
                if (0x3f800000 < *(int *)&t || t < 0.0f)
                    t = p6[2] / (p6[2] - p7[2]);
                ((unsigned int *)o)[4] = chk_color(((unsigned int *)p6)[4], ((unsigned int *)p7)[4], t);
                o[2] = g_znear;
                oc = &s->outc[nout];
                *oc = 0x10;
                if (o[1] >= g_win_y0) { if (o[1] > g_win_y1) *oc |= 4; } else *oc |= 8;
                if (o[0] >= g_win_x0) { if (o[0] > g_win_x1) *oc |= 2; } else *oc |= 1;
            } else if (bit == 4 || bit == 8) {
                float lim = (bit == 4) ? g_win_y1 : g_win_y0;
                t = (p6[1] - lim) / (p6[1] - p7[1]);
                d0 = p6[0] - p7[0];
                d1 = p6[2] - p7[2];
                d2 = p6[3] - p7[3];
                d3 = p6[6] - p7[6];
                d4 = p6[7] - p7[7];
                o[0] = p6[0] - d0 * t;
                o[3] = p6[3] - d2 * t;
                o[2] = p6[2] - d1 * t;
                o[6] = p6[6] - d3 * t;
                o[7] = p6[7] - d4 * t;
                ((unsigned int *)o)[4] = chk_color(((unsigned int *)p6)[4], ((unsigned int *)p7)[4], t);
                o[1] = lim;
                oc = &s->outc[nout];
                *oc = (unsigned char)((s->inc[cur] & 0xf0) | bit);
                if (o[0] >= g_win_x0) { if (o[0] > g_win_x1) *oc |= 2; } else *oc |= 1;
            } else {
                float lim = (bit == 1) ? g_win_x0 : g_win_x1;
                t = (p6[0] - lim) / (p6[0] - p7[0]);
                d0 = p6[1] - p7[1];
                d1 = p6[2] - p7[2];
                d2 = p6[3] - p7[3];
                d3 = p6[6] - p7[6];
                d4 = p6[7] - p7[7];
                o[1] = p6[1] - d0 * t;
                o[3] = p6[3] - d2 * t;
                o[2] = p6[2] - d1 * t;
                o[6] = p6[6] - d3 * t;
                o[7] = p6[7] - d4 * t;
                ((unsigned int *)o)[4] = chk_color(((unsigned int *)p6)[4], ((unsigned int *)p7)[4], t);
                o[0] = lim;
                s->outc[nout] = (unsigned char)((s->inc[cur] & 0xfc) | bit);
            }
            s->out[nout] = o;
            s->nv++;
            nout++;
        }
        cur = nxt;
        cnt--;
        nxt++;
    } while (cnt > 0);
    if (nout < 3)
        return -1;
    s->in = s->out;
    s->inc = s->outc;
    s->n = nout;
    s->out += nout;
    s->outc += nout;
    return nout;
}

/* clip a triangle (copied to scratch vertices) against the window and draw the result as
   triangles with p_THRASH_drawtri; returns the number of triangles, -1 when nothing is left */
/* 0x4584f0 */
int clip_tri_checked_to_tris(void **tri_verts, unsigned char *outcodes, unsigned char or_code)
{
    FanSt st;
    unsigned char codes[4];
    unsigned char orc;
    int i, ntri = 0;
    float **vp;
    unsigned int *a1, *b1, *c1;

    st.in = (&g_chk_tab);
    st.n = 3;
    st.nv = 0;
    memcpy((void *)&DAT_0067f138, tri_verts[0], 32);
    memcpy((void *)&DAT_0067f158, tri_verts[1], 32);
    memcpy((void *)&DAT_0067f178, tri_verts[2], 32);
    codes[0] = outcodes[0];
    codes[1] = outcodes[1];
    codes[2] = outcodes[2];
    for (i = 0; i < 3; i++) {
        float *v = (&g_chk_tab)[i];
        v[6] = v[3] * v[6];
        v[7] = v[3] * v[7];
    }
    for (i = 0; i < 3; i++) {
        float *v = (&g_chk_tab)[i];
        v[2] = 1.0f / v[2];
        ((unsigned int *)v)[5] = 0;
    }
    st.inc = codes;
    st.out = &DAT_0067f198;
    st.outc = (&g_clip_codes);
    orc = or_code;
    if (orc & 0x10) {
        if (chk_pass(&st, 0x10) < 0)
            return -1;
        orc = fan_or(&st);
    }
    if (orc & 0xc) {
        if (orc & 4)
            if (chk_pass(&st, 4) < 0)
                return -1;
        if (orc & 8)
            if (chk_pass(&st, 8) < 0)
                return -1;
        orc = fan_or(&st);
    }
    if (orc & 3) {
        if (orc & 1)
            if (chk_pass(&st, 1) < 0)
                return -1;
        if (orc & 2)
            if (chk_pass(&st, 2) < 0)
                return -1;
    }
    vp = st.in;
    for (i = 0; i < st.n; i++) {
        float *v = vp[i];
        CC_F32 float rcp = 1.0f / v[3];
        CC_F32 float d;

        v[6] = v[6] * rcp;
        v[7] = v[7] * rcp;
        ((unsigned int *)v)[5] = 0;
        if ((((unsigned char *)v)[0xb] & 0x80) == 0 && *(int *)&v[2] <= 0x3f800000)
            d = 1.0f - v[2];
        else
            d = 0.0f;
        v[2] = d;
        v[2] = g_k_depth_scale * v[2];
        v[2] = g_k_depth_bias + v[2];
    }
    a1 = (unsigned int *)vp[0];
    c1 = (unsigned int *)vp[st.n - 1];
    st.n -= 2;
    b1 = (unsigned int *)vp[st.n];
    do {
        ntri++;
        if (!vtx_bad(a1) && !vtx_bad(b1) && !vtx_bad(c1))
            DRAWTRI(a1, b1, c1);
        c1 = b1;
        st.n--;
        b1 = (unsigned int *)vp[st.n];
    } while (st.n > 0);
    return ntri;
}
