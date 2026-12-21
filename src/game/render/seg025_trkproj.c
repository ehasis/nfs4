/* seg025: track vertex projection (trkproj_*): view-matrix transform + perspective divide of track vertices, depth range. */
#include "nfs4.h"
#include <math.h>


/* projected vertex record (0x1c bytes) */
typedef struct {
    float w;                 /* +0x00 depth scale */
    unsigned short oc_front; /* +0x04 outcode, vertex in front */
    unsigned short oc_back;  /* +0x06 outcode, vertex behind (mirrored) */
    DFIELD(char *, src);     /* +0x08 pointer into the destination vertex array (read through PR_SRC) */
    float sx, sy;            /* +0x0c, +0x10 screen x/y */
    unsigned int col_front;  /* +0x14 */
    unsigned int col_back;   /* +0x18 */
} ProjRec;
/* the records lie in the data block (g_proj_buf of seg026: fixed memory, step 0x1c, the pointer +8 in the mirror) or
   in the render arena (world_build_car_polys: step PSIZE(ProjVtx), the pointer in the block of the type); PSLOT
   looks where the record is, and PR_NEXT steps by the size of the place of `out` (spec R09b T06) */
#define PR_SRC(r)      (*(char **)PSLOT(ProjVtx, r, 0x8))
#define PR_IN_DATA(p)  ((char *)(p) >= (char *)&nfs4_data_org && (char *)(p) < (char *)&nfs4_data_org + sizeof(nfs4_data_org))
#define PR_NEXT(rec, out) ((rec) = (ProjRec *)((char *)(rec) + (PR_IN_DATA(out) ? 0x1c : PSIZE(ProjVtx))))

/* outcode bits: 1/2 = x left/right, 4/8 = y, 0x10 = nearer than near plane, 0x20 = beyond far plane */
static unsigned short outcode(float x, float y, float z, float lim)
{
    unsigned short f = 0;

    if (!(z >= g_depth_min)) f |= 0x10;
    if (z > g_depth_far) f |= 0x20;
    if (y > lim) f |= 8;
    else if (-lim > y) f |= 4;
    if (x > lim) f |= 2;
    else if (-lim > x) f |= 1;
    return f;
}

static float clamp01(float x)
{
    if (!(x >= 0.0f)) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}

/* distance-fade of a color: scales both 8-bit lanes pairs by a 0..255 factor */
static unsigned int fade_color(unsigned int col, float x, float y, float z)
{
    CC_F32 float a = 1.0f, r, s;
    int n;
    unsigned int k;

    r = 1.0f / z;
    x = (float)fabs(x);
    y = (float)fabs(y);
    x = x * r;
    y = y * r;
    if (z > g_depth_near)
        a = 1.0f - (z - g_depth_near) * g_depth_recip;
    x = clamp01(x);
    y = clamp01(y);
    s = x + y;
    s = s * DAT_00592865;
    a = (1.0f - s) * a;
    n = cc_fistp(a * g_k_65536);
    if (n >= 0x10000) n = 0xffff;
    k = ((unsigned int)n >> 8) & 0xff;
    return (((col & 0xff00ff00) >> 8) * k & 0xff00ff00) | (((col & 0x00ff00ff) * k >> 8) & 0x00ff00ff);
}

/* view-matrix transform of count vertices into projected records; view+0x80 selects fixed-w (nonzero) or per-vertex 1/z */
/* 0x432fe0 */
void trkproj_transform_project_verts(char *view, int count, float *in, unsigned int *out, char *ptr)
{
    ProjRec *rec = (ProjRec *)out;
    int nocl = ((*(unsigned int *)&g_render_flags) & 6) == 0;
    float *m = (float *)(view + 0x28);
    float *t = (float *)(view + 0x58);
    CC_F32 float p[3];

    if (*(int *)(view + 0x80) != 0) {
        /* fixed w = clamp(view+0x84) */
        CC_F32 float c;
        CC_F32 float inv, t1, t2;
        unsigned int cbits = *(unsigned int *)(view + 0x84);

        if ((int)cbits > 0x37800080) *(unsigned int *)&c = cbits;
        else *(unsigned int *)&c = 0x37800080;
        inv = 1.0f / c;
        while (--count != -1) {
            PR_SRC(rec) = ptr;
            rec->oc_back = 0x10;
            rec->oc_front = rec->oc_back;
            rec->col_back = 0;
            rec->col_front = rec->col_back;
            p[0] = in[0] * m[0] + in[1] * m[3] + in[2] * m[6];
            p[1] = in[0] * m[1] + in[1] * m[4] + in[2] * m[7];
            p[2] = in[0] * m[2] + in[1] * m[5] + in[2] * m[8];
            p[0] = p[0] + t[0];
            p[1] = p[1] + t[1];
            p[2] = p[2] + t[2];
            t1 = p[0] * inv * g_depth_sign;
            t2 = p[1] * inv;
            rec->sx = (1.0f + t1) * DAT_00592865;
            rec->sy = (1.0f + t2) * DAT_00592865;
            rec->w = *(float *)(PR_SRC(rec) + 0xc);
            if (0.0f >= p[2]) {
                if (*(int *)(view + 0x74) != 0) {
                    p[0] = -p[0]; p[1] = -p[1]; p[2] = -p[2];
                    rec->oc_back = outcode(p[0], p[1], p[2], p[2]);
                    if (!(p[2] >= g_depth_far))
                        rec->col_back = *(unsigned int *)(view + 0x74);
                }
            } else {
                rec->oc_front = outcode(p[0], p[1], p[2], c);
                if (!(p[2] >= g_depth_far))
                    rec->col_front = *(unsigned int *)(view + 0x70);
            }
            in += 3;
            PR_NEXT(rec, out);
            ptr += 0x20;
        }
    } else {
        CC_F32 float inv, zp, t1, t2;

        while (--count != -1) {
            PR_SRC(rec) = ptr;
            rec->oc_back = 0x10;
            rec->oc_front = rec->oc_back;
            rec->col_back = 0;
            rec->col_front = rec->col_back;
            p[0] = in[0] * m[0] + in[1] * m[3] + in[2] * m[6];
            p[1] = in[0] * m[1] + in[1] * m[4] + in[2] * m[7];
            p[2] = in[0] * m[2] + in[1] * m[5] + in[2] * m[8];
            p[0] = p[0] + t[0];
            p[1] = p[1] + t[1];
            p[2] = p[2] + t[2];
            if ((*(unsigned int *)&p[2] & 0x7fffffff) == 0)
                *(unsigned int *)&p[2] = 0x37800080;
            inv = 1.0f / p[2];
            zp = p[2];
            if (nocl && *(int *)&p[2] < 0x3f800000) {
                zp = 1.0f;
                inv = 1.0f;
            }
            t1 = p[0] * inv * g_depth_sign;
            t2 = p[1] * inv;
            rec->sx = (1.0f + t1) * DAT_00592865;
            rec->sy = (1.0f + t2) * DAT_00592865;
            rec->w = *(float *)(PR_SRC(rec) + 0xc) * zp;
            if (0.0f >= p[2]) {
                if (*(int *)(view + 0x74) != 0) {
                    p[0] = -p[0]; p[1] = -p[1]; p[2] = -p[2];
                    rec->oc_back = outcode(p[0], p[1], p[2], p[2]);
                    if (!(p[2] >= g_depth_far))
                        rec->col_back = fade_color(*(unsigned int *)(view + 0x74), p[0], p[1], p[2]);
                }
            } else {
                rec->oc_front = outcode(p[0], p[1], p[2], p[2]);
                if (!(p[2] >= g_depth_far))
                    rec->col_front = fade_color(*(unsigned int *)(view + 0x70), p[0], p[1], p[2]);
            }
            in += 3;
            PR_NEXT(rec, out);
            ptr += 0x20;
        }
    }
}

/* depth range from view fields (near/far scaled by 'scale', 1/(far-near), mirror sign); returns 'ret' unchanged */
/* 0x4337d0 */
void *trkproj_set_depth_range(char *view, float scale, void *ret)
{
    CC_F32 float lim, far_;

    (*(unsigned int *)&g_depth_min) = *(unsigned int *)(view + 0x64);
    g_depth_near = *(float *)(view + 0x68) * scale;
    g_depth_far = *(float *)(view + 0x6c) * scale;
    lim = g_depth_near + 1.0f;
    far_ = (g_depth_far > lim) ? g_depth_far : lim;
    g_depth_far = far_;
    g_depth_recip = 1.0f / (far_ - g_depth_near);
    /* the texture pointer of the view block (CarAuxXform at view + 4, ptr_74) into the pointer word g_quad_tex */
    *(void **)PSLOT_DATA(NFS4_BLK(g_quad_tex)) = *(void **)PSLOT(CarAuxXform, view + 4, 0x74);
    if (*(int *)(view + 0x7c) != 0)
        g_depth_sign = -1.0f;
    else
        g_depth_sign = 1.0f;
    return ret;
}
