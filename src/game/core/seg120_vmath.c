/* seg120: vector / color math helpers (vmath_*). Pilot of the segment-by-segment recompilation.
   Float notes (from the original asm): every float variable is rounded to 32 bits when stored;
   sqrt/sin/cos are inline x87 (fsqrt/fsin/fcos); float args go on the stack (callee pops). */
#include "nfs4.h"
#include <math.h>


/* per-channel blend of two packed 32-bit colors: (c2*(0x10000-w) + c1*w) >> 16 */
/* 0x4e9740 */
unsigned int vmath_lerp_argb(unsigned int c1, unsigned int c2, int weight)
{
    unsigned int inv = 0x10000 - weight;
    unsigned int w = (unsigned int)weight;
    unsigned int b, g, r, a;

    b = (unsigned int)((int)((c2 & 0xff) * inv + w * (c1 & 0xff)) >> 16) & 0xff;
    g = (unsigned int)((int)(((c2 >> 8) & 0xff) * inv + w * ((c1 >> 8) & 0xff)) >> 16) & 0xff;
    r = (unsigned int)((int)(((c2 >> 16) & 0xff) * inv + w * ((c1 >> 16) & 0xff)) >> 16) & 0xff;
    a = (unsigned int)((int)((c2 >> 24) * inv + (c1 >> 24) * w) >> 16);
    return b | (g << 8) | (r << 16) | (a << 24);
}

/* |a - b| for float[3] */
/* 0x4e9830 */
float vmath_vec3_distance(float *a, float *b)
{
    float d[3];
    CC_F32 float len;

    d[0] = a[0] - b[0];
    d[1] = a[1] - b[1];
    d[2] = a[2] - b[2];
    len = vec3_length(d);
    return len;
}

/* rotate v in the YZ, XY and XZ planes by the given angles (turns), then normalize */
/* 0x4e9880 */
void vmath_rotate_vec3_by_axes(float *v, float ax, float ay, float az)
{
    CC_F32 float r, t;

    if (ax != 0.0f) {
        r = cc_sqrt(v[1] * v[1] + v[2] * v[2]);
        t = math_atan2(v[2], v[1]) + ax;
        v[2] = sin_rev(t) * r;
        v[1] = cos_rev(t) * r;
    }
    if (ay != 0.0f) {
        r = cc_sqrt(v[1] * v[1] + v[0] * v[0]);
        t = math_atan2(v[0], v[1]) + ay;
        v[0] = sin_rev(t) * r;
        v[1] = cos_rev(t) * r;
    }
    if (az != 0.0f) {
        r = cc_sqrt(v[2] * v[2] + v[0] * v[0]);
        t = math_atan2(v[0], v[2]) + az;
        v[0] = sin_rev(t) * r;
        v[2] = cos_rev(t) * r;
    }
    vmath_vec3_normalize(v);
}

/* wrap *p into [0, 1]; the NaN pattern 0x7fc00000/0xffc00000 becomes 0 */
/* 0x4e99d0 */
void vmath_wrap_unit_float(float *p)
{
    CC_F32 float v;

    if ((*(unsigned int *)p | 0x80000000u) == 0xffc00000u) {
        *p = 0.0f;
        return;
    }
    v = *p;
    if (*(int *)&v > 0x3f800000) {          /* v > 1.0 (as an int: positive floats only) */
        *p = *p - floor(v);
    } else if (0.0f > v) {
        *p = ceil(fabs(v)) + *p;
    }
}

/* height of `point` over the plane of the frame `mat` (3x3) placed at `origin` */
/* 0x4e9a50 */
float vmath_point_height_in_frame(float *mat, float *origin, float *point)
{
    float t[9];
    CC_F32 float d[3], q[3];
    CC_F32 float h;
    int i;

    d[0] = point[0] - origin[0];
    d[1] = point[1] - origin[1];
    d[2] = point[2] - origin[2];
    mat3_transpose(mat, t);
    for (i = 0; i < 3; i++)
        q[i] = d[0] * t[i] + d[1] * t[3 + i] + d[2] * t[6 + i];
    q[1] = 0.0f;
    for (i = 0; i < 3; i++)
        d[i] = q[0] * mat[i] + q[1] * mat[3 + i] + q[2] * mat[6 + i];
    h = d[1] + origin[1];
    return h;
}

/* orthonormal basis from a triangle (3 points): rows e1 = p0-p1, n = e1 x e2, e2 = p2-p1 */
/* 0x4e9b50 */
void vmath_triangle_to_basis(float *tri, float *out_mat3)
{
    float e1[3], n[3], e2[3];

    e1[0] = tri[0] - tri[3];
    e1[1] = tri[1] - tri[4];
    e1[2] = tri[2] - tri[5];
    e2[0] = tri[6] - tri[3];
    e2[1] = tri[7] - tri[4];
    e2[2] = tri[8] - tri[5];
    vec3_cross(e1, e2, n);
    if (vmath_vec3_normalize(e1) != 0.0f && vmath_vec3_normalize(n) != 0.0f
        && vmath_vec3_normalize(e2) != 0.0f) {
        memcpy(out_mat3, e1, sizeof(e1));
        memcpy(out_mat3 + 3, n, sizeof(n));
        memcpy(out_mat3 + 6, e2, sizeof(e2));
    } else {
        memcpy(out_mat3, &g_identity3, 9 * sizeof(float));
    }
}

/* rotate (x, y) by `angle` (scaled by DAT_0059a15b) */
/* 0x4e9c30 */
void vmath_rotate_2d(float x, float y, float angle, float *out_x, float *out_y)
{
    CC_F32 float s, c;

    s = cc_sin(angle * DAT_0059a15b);
    c = cc_cos(DAT_0059a15b * angle);
    *out_x = c * x - s * y;
    *out_y = s * x + c * y;
}

/* normalize v in place; returns the length (0 and v unchanged if the length is 0) */
/* 0x4e9c80 */
float vmath_vec3_normalize(float *v)
{
    CC_F32 float sq, len, inv, ret;

    sq = v[1] * v[1] + v[0] * v[0] + v[2] * v[2];
    len = cc_sqrt(sq);
    if (len == 0.0f) {
        ret = 0.0f;
    } else {
        inv = 1.0f / len;
        v[0] = v[0] * inv;
        v[1] = v[1] * inv;
        v[2] = v[2] * inv;
        ret = len;
    }
    return ret;
}

/* 0x4e9d00 */
int vmath_identity_int(int x)
{
    return x;
}

/* a - b for angles in a 1024-unit circle, taking the short way when the signs differ */
/* 0x4e9d20 */
int vmath_angle_diff_1024(int a, int b)
{
    int d;

    if (a < 0) {
        if (b >= 0) {
            d = b - a;
            if (d <= 0x200)
                return -d;
            return 0x400 - d;
        }
    } else if (b < 0) {
        d = a - b;
        if (d <= 0x200)
            return d;
        return d - 0x400;
    }
    return a - b;
}
