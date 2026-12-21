/* seg136: 3D car presentation screen callbacks plus quaternion / 3x3 matrix math (16.16 fixed point and float). */
#include "nfs4.h"
#include <math.h>
#include <string.h>


/* float copy through the FPU (fld/fstp like the original: a signaling NaN comes out quieted) */

/* 16.16 multiply with rounding (imul + shl/shr/adc in the original) */
static int fxmul(int a, int b)
{
    return (int)(((long long)a * b + 0x8000) >> 16);
}

/* fixed-point sqrt: bsr + table lookup (the original inlines it) */
static unsigned int fx_sqrt(unsigned int x)
{
    int c;
    if (x == 0)
        return 0;
    c = 31;
    while (!(x >> c))
        c--;
    return (unsigned int)(((unsigned long long)x * (&g_sqrt_mul)[c]) >> 16) + (&g_sqrt_add)[c];
}

/* presentation screen callback that does nothing */
/* 0x506380 */
int pres3d_cb_return_0(void)
{
    return 0;
}

/* init of the "PRESENTATION_3DCAR" screen: sets up the car show entry and starts the car description speech */
/* 0x5063a0 */
int pres3d_init_screen(MenuScreen *screen)
{
    char *obj;

    audio_noop_b();
    obj = (char *)ui_find_entry_by_name(screen, "PRESENTATION_3DCAR");
    carshow_init(obj, 1);
    *(float **)PSLOT(MenuEntryObj3d, obj, 0x64) = &DAT_005beb64;   /* pointer field of the PRESENTATION_3DCAR entry */
    *(void **)PSLOT(MenuEntryObj3d, obj, 0x68) = 0;                  /* the current keyframe (cam_key) */
    cc_fcopy_s(((float *)&DAT_00741b84), &DAT_005beb64);
    cc_fcopy_s(((float *)&DAT_00741b88), &DAT_005beb68);
    cc_fcopy_s(((float *)&DAT_00741b8c), &DAT_005beb6c);
    cc_fcopy_s(&DAT_00741b90, &DAT_005beb70);
    cc_fcopy_s(&DAT_00741b94, &DAT_005beb74);
    cc_fcopy_s(&DAT_00741b98, &DAT_005beb78);
    sound_start_description_speech(g_scenecar2, 0x32, g_lang);
    return 0;
}

/* 0x506450 */
int pres3d_cb_return_0_b(void)
{
    return 0;
}

/* screen exit callback: stops the description speech */
/* 0x506470 */
int pres3d_finish_speech(void)
{
    sound_finish_speech();
    return 0;
}

/* lerp of two fixed-point quaternions (4 shorts) and two positions (3 ints); t is 16.16 */
/* 0x506490 */
void quat_fx_lerp_pose(int *q0, int *q1, int *p0, int *p1, int t, short *qout, int *pout)
{
    short *a = (short *)q0, *b = (short *)q1;
    int it = 0x10000 - t;

    qout[0] = (short)(fxmul(a[0], it) + fxmul(b[0], t));
    qout[1] = (short)(fxmul(a[1], it) + fxmul(b[1], t));
    qout[2] = (short)(fxmul(a[2], it) + fxmul(b[2], t));
    qout[3] = (short)(fxmul(a[3], it) + fxmul(b[3], t));
    pout[0] = fxmul(p0[0], it) + fxmul(p1[0], t);
    pout[1] = fxmul(p0[1], it) + fxmul(p1[1], t);
    pout[2] = fxmul(p0[2], it) + fxmul(p1[2], t);
}

/* lerp of two fixed-point quaternions (4 shorts); t is 16.16 */
/* 0x506620 */
void quat_fx_lerp(int *q0, int *q1, int t, short *qout)
{
    short *a = (short *)q0, *b = (short *)q1;
    int it = 0x10000 - t;

    qout[0] = (short)(fxmul(a[0], it) + fxmul(b[0], t));
    qout[1] = (short)(fxmul(a[1], it) + fxmul(b[1], t));
    qout[2] = (short)(fxmul(a[2], it) + fxmul(b[2], t));
    qout[3] = (short)(fxmul(a[3], it) + fxmul(b[3], t));
}

/* fixed-point quaternion (4 shorts, 1.14) -> 3x3 matrix of 16.16 ints */
/* 0x506720 */
void quat_fx_to_mat3(int *q, int *m)
{
    short *s = (short *)q;
    int one = 0x10000000;
    int x2 = s[0] * 2, y2 = s[1] * 2, z2 = s[2] * 2;
    int wx = x2 * s[3], wy = y2 * s[3], wz = z2 * s[3];
    int xx = x2 * s[0], xy = y2 * s[0], xz = z2 * s[0];
    int yy = y2 * s[1], yz = z2 * s[1], zz = z2 * s[2];

    m[0] = (one - yy - zz) >> 12;
    m[1] = (xy + wz) >> 12;
    m[2] = (xz - wy) >> 12;
    m[3] = (xy - wz) >> 12;
    m[4] = (one - xx - zz) >> 12;
    m[5] = (yz + wx) >> 12;
    m[6] = (xz + wy) >> 12;
    m[7] = (yz - wx) >> 12;
    m[8] = (one - xx - yy) >> 12;
}

/* negates q1 when q0 is closer to -q1 than to q1 (4 shorts each) */
/* 0x506890 */
void quat_fx_flip_to_shortest(int *q0, int *q1)
{
    short *a = (short *)q0, *b = (short *)q1;
    int d0 = a[0] - b[0], d1 = a[1] - b[1], d2 = a[2] - b[2], d3 = a[3] - b[3];
    int s0 = a[0] + b[0], s1 = a[1] + b[1], s2 = a[2] + b[2], s3 = a[3] + b[3];
    int dsub = (d0 * d0 + d1 * d1 + d2 * d2 + d3 * d3) >> 14;
    int dadd = (s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3) >> 14;

    if (dsub > dadd) {
        b[0] = -b[0];
        b[1] = -b[1];
        b[2] = -b[2];
        b[3] = -b[3];
    }
}

/* 16.16 rotation matrix -> fixed-point quaternion (4 shorts); uses a fixed-point sqrt table */
/* 0x5069c0 */
void quat_fx_from_mat3(int *m, short *q)
{
    int idx[3];
    int *r[3];
    int qq[4];
    int tr, i, j, k;
    unsigned int s;

    idx[0] = (&g_idx_fx)[0]; idx[1] = (&g_idx_fx)[1]; idx[2] = (&g_idx_fx)[2];
    r[0] = m; r[1] = m + 3; r[2] = m + 6;
    tr = r[0][0] + r[1][1] + r[2][2];
    if (tr > 0) {
        s = fx_sqrt(tr + 0x10000);
        qq[3] = (int)s >> 1;
        s = 0x80000000u / s;
        qq[0] = fxmul(r[1][2] - r[2][1], s);
        qq[1] = fxmul(r[2][0] - r[0][2], s);
        qq[2] = fxmul(r[0][1] - r[1][0], s);
    } else {
        i = 0;
        if (r[1][1] > r[0][0])
            i = 1;
        if (r[2][2] > r[i][i])
            i = 2;
        j = idx[i];
        k = idx[j];
        s = fx_sqrt(r[i][i] - (r[j][j] + r[k][k]) + 0x10000);
        qq[i] = (int)s >> 1;
        if (s != 0)
            s = 0x80000000u / s;
        qq[3] = fxmul(r[j][k] - r[k][j], s);
        qq[j] = fxmul(r[i][j] + r[j][i], s);
        qq[k] = fxmul(r[i][k] + r[k][i], s);
    }
    q[0] = (short)(qq[0] >> 2);
    q[1] = (short)(qq[1] >> 2);
    q[2] = (short)(qq[2] >> 2);
    q[3] = (short)(qq[3] >> 2);
}

/* fixed-point matrix lerp through quaternions */
/* 0x506c50 */
void mat3_fx_lerp_via_quat(int *m0, int *m1, int t, int *mout)
{
    short qa[4], qb[4], qc[4];

    quat_fx_from_mat3(m0, qa);
    quat_fx_from_mat3(m1, qb);
    quat_fx_lerp((int *)qa, (int *)qb, t, qc);
    quat_fx_to_mat3((int *)qc, mout);
}

/* float quaternion lerp (4 floats) + position lerp (3 floats) */
/* 0x506ca0 */
void quat_lerp_pose(float *q0, float *q1, float *p0, float *p1, float t, float *qout, float *pout)
{
    CC_F32 float it = 1.0f - t;

    qout[0] = q0[0] * it + q1[0] * t;
    qout[1] = q0[1] * it + q1[1] * t;
    qout[2] = q0[2] * it + q1[2] * t;
    qout[3] = q0[3] * it + q1[3] * t;
    pout[0] = p0[0] * it + p1[0] * t;
    pout[1] = p0[1] * it + p1[1] * t;
    pout[2] = p0[2] * it + p1[2] * t;
}

/* 0x506d70 */
void quat_lerp(float *q0, float *q1, float t, float *qout)
{
    CC_F32 float it = 1.0f - t;

    qout[0] = q0[0] * it + q1[0] * t;
    qout[1] = q0[1] * it + q1[1] * t;
    qout[2] = q0[2] * it + q1[2] * t;
    qout[3] = q0[3] * it + q1[3] * t;
}

/* matrix slerp through quaternions, taking the shortest arc */
/* 0x506df0 */
void mat3_slerp_shortest(float *m0, float *m1, float t, float *mout)
{
    float qa[4], qb[4], qc[4];

    quat_from_mat3(m0, qa);
    quat_from_mat3(m1, qb);
    quat_flip_to_shortest(qa, qb);
    quat_slerp(qa, qb, t, qc);
    quat_to_mat3(qc, mout);
}

/* spherical lerp of two float quaternions (q1 negated first if the dot is negative); plain lerp for tiny angles */
/* 0x506e50 */
void quat_slerp(float *q0, float *q1, float t, float *qout)
{
    CC_F32 double dot, theta, inv, w0, w1;
    float neg[4];
    float *b;

    dot = q0[1] * q1[1] + q0[0] * q1[0] + q0[2] * q1[2] + q0[3] * q1[3];
    if (dot < 0.0) {
        dot = -dot;
        neg[0] = -q1[0];
        neg[1] = -q1[1];
        neg[2] = -q1[2];
        neg[3] = -q1[3];
        b = neg;
    } else {
        b = q1;
    }
    if (1.0 - dot > DAT_0059e0ff) {
        theta = cc_acos(dot);
        inv = 1.0 / cc_sin(theta);
        w0 = cc_sin((1.0 - t) * theta) * inv;
        w1 = cc_sin(t * theta) * inv;
    } else {
        w0 = 1.0 - t;
        w1 = t;
    }
    qout[0] = q0[0] * w0 + b[0] * w1;
    qout[1] = q0[1] * w0 + b[1] * w1;
    qout[2] = q0[2] * w0 + b[2] * w1;
    qout[3] = q0[3] * w0 + b[3] * w1;
}

/* negates q1 (sign bit of every component) when q0 is closer to -q1 than to q1 */
/* 0x506fb0 */
void quat_flip_to_shortest(float *q0, float *q1)
{
    CC_F32 float d0 = q0[0] - q1[0], d1 = q0[1] - q1[1], d2 = q0[2] - q1[2], d3 = q0[3] - q1[3];
    CC_F32 float s0 = q0[0] + q1[0], s1 = q0[1] + q1[1], s2 = q0[2] + q1[2], s3 = q0[3] + q1[3];
    CC_F32 float dsub = d1 * d1 + d0 * d0 + d2 * d2 + d3 * d3;
    CC_F32 float dadd = s1 * s1 + s0 * s0 + s2 * s2 + s3 * s3;

    if (dsub > dadd) {
        ((unsigned int *)q1)[0] ^= 0x80000000u;
        ((unsigned int *)q1)[1] ^= 0x80000000u;
        ((unsigned int *)q1)[2] ^= 0x80000000u;
        ((unsigned int *)q1)[3] ^= 0x80000000u;
    }
}

/* float rotation matrix -> quaternion (x, y, z, w) */
/* 0x5070b0 */
void quat_from_mat3(float *m, float *q)
{
    int idx[3];
    float *r[3];
    float qq[4];
    CC_F32 float tr;
    CC_F32 float s;
    int i, j, k;

    idx[0] = (&g_idx_fl)[0]; idx[1] = (&g_idx_fl)[1]; idx[2] = (&g_idx_fl)[2];
    r[0] = m; r[1] = m + 3; r[2] = m + 6;
    tr = r[0][0] + r[1][1] + r[2][2];
    if (tr > 0.0f) {
        s = math_fpass(1.0f + tr);
        q[3] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (r[1][2] - r[2][1]) * s;
        q[1] = (r[2][0] - r[0][2]) * s;
        q[2] = (r[0][1] - r[1][0]) * s;
    } else {
        i = 0;
        if (r[1][1] > r[0][0])
            i = 1;
        if (r[2][2] > r[i][i])
            i = 2;
        j = idx[i];
        k = idx[j];
        s = math_fpass(r[i][i] - (r[j][j] + r[k][k]) + 1.0f);
        qq[i] = s * 0.5f;
        if (*(unsigned int *)&s & 0x7fffffff)
            s = 0.5f / s;
        qq[3] = (r[j][k] - r[k][j]) * s;
        qq[j] = (r[i][j] + r[j][i]) * s;
        qq[k] = (r[i][k] + r[k][i]) * s;
        ((unsigned int *)q)[0] = ((unsigned int *)qq)[0];
        ((unsigned int *)q)[1] = ((unsigned int *)qq)[1];
        ((unsigned int *)q)[2] = ((unsigned int *)qq)[2];
        ((unsigned int *)q)[3] = ((unsigned int *)qq)[3];
    }
}

/* float quaternion (x, y, z, w) -> 3x3 rotation matrix */
/* 0x5072d0 */
void quat_to_mat3(float *q, float *m)
{
    CC_F32 float x2 = q[0] * 2.0f, y2 = q[1] * 2.0f, z2 = 2.0f * q[2];
    CC_F32 float wx = q[3] * x2, wy = q[3] * y2, wz = q[3] * z2;
    CC_F32 float xx = q[0] * x2, xy = q[0] * y2, xz = q[0] * z2;
    CC_F32 float yy = q[1] * y2, yz = q[1] * z2, zz = q[2] * z2;

    m[0] = 1.0f - yy - zz;
    m[1] = xy + wz;
    m[2] = xz - wy;
    m[3] = xy - wz;
    m[4] = 1.0f - xx - zz;
    m[5] = yz + wx;
    m[6] = xz + wy;
    m[7] = yz - wx;
    m[8] = 1.0f - xx - yy;
}

/* matrix slerp through quaternions (no shortest-arc flip) */
/* 0x5073f0 */
void mat3_slerp(float *m0, float *m1, float t, float *mout)
{
    float qa[4], qb[4], qc[4];

    quat_from_mat3(m0, qa);
    quat_from_mat3(m1, qb);
    quat_slerp(qa, qb, t, qc);
    quat_to_mat3(qc, mout);
}

/* matrix lerp through quaternions */
/* 0x507440 */
void mat3_lerp_via_quat(float *m0, float *m1, float t, float *mout)
{
    float qa[4], qb[4], qc[4];

    quat_from_mat3(m0, qa);
    quat_from_mat3(m1, qb);
    quat_lerp(qa, qb, t, qc);
    quat_to_mat3(qc, mout);
}

/* 0x507490 */
void mat3_sub(float *a, float *b, float *out)
{
    int i;

    for (i = 0; i < 9; i++)
        out[i] = a[i] - b[i];
}

/* 0x507550 */
void mat3_add(float *a, float *b, float *out)
{
    int i;

    for (i = 0; i < 9; i++)
        out[i] = a[i] + b[i];
}

/* 0x507610 */
void mat3_scale(float *m, float s, float *out)
{
    int i;

    for (i = 0; i < 9; i++)
        out[i] = m[i] * s;
}

/* iterative orthonormalization: m = m * (I + sum coef[i] * E^i), E = (m^T m) - I; iterations is clamped to at least 10 (original quirk) */
/* 0x5076b0 */
void mat3_orthonormalize(float *m, int iterations)
{
    float t[9], ident[9], err[9], pw[9], acc[9];
    int n, i;
    CC_F32 float nf;

    n = iterations > 10 ? iterations : 10;
    nf = (float)n;
    mat3_transpose(m, t);
    mat3_mul(t, m, t);
    memcpy(ident, (&g_identity3), sizeof(ident));
    mat3_sub(t, ident, err);
    memcpy(pw, (&g_identity3), sizeof(pw));
    memcpy(acc, (&g_identity3), sizeof(acc));
    for (i = 1; (float)i < nf; i++) {
        mat3_mul(pw, err, pw);
        mat3_scale(pw, (&g_series_coef)[i], t);
        mat3_add(acc, t, acc);
    }
    mat3_mul(m, acc, m);
}

/* normalizes the three rows (each as a vec3) */
/* 0x5077b0 */
void mat3_normalize_rows(float *m, float *out)
{
    float in[9], res[9];

    memcpy(in, m, sizeof(in));
    vec3_normalize(&in[0], &res[0]);
    vec3_normalize(&in[3], &res[3]);
    vec3_normalize(&in[6], &res[6]);
    memcpy(out, res, sizeof(res));
}

/* rotates rows 1 and 2 by 90 degrees: row1 = row2, row2 = -row1 */
/* 0x507890 */
void mat3_rotate_rows12_90(float *m)
{
    CC_F32 float tmp;

    tmp = m[3]; m[3] = m[6]; m[6] = -tmp;
    tmp = m[4]; m[4] = m[7]; m[7] = -tmp;
    tmp = m[5]; m[5] = m[8]; m[8] = -tmp;
}
