/* seg197: vec3 cross / dot / normalize helpers. */
#include "nfs4.h"

/* dst = a x b (all reads before the stores); returns a + 3 (EAX leftover) */
/* 0x547030 */
float *vec3_cross(float *a, float *b, float *dst)
{
    CC_F32 float x = a[1] * b[2] - a[2] * b[1];
    CC_F32 float y = a[2] * b[0] - a[0] * b[2];
    CC_F32 float z = a[0] * b[1] - a[1] * b[0];
    dst[0] = x; dst[1] = y; dst[2] = z;
    return a + 3;
}

/* dst = normalize(a x b) */
/* 0x547070 */
void vec3_cross_normalize(float *a, float *b, float *dst)
{
    float t[3];
    vec3_cross(a, b, t);
    vec3_normalize(t, dst);
}

/* dst = src * (1 / |src|): the reciprocal stays unrounded in x87 (0 vector -> inf/NaN) */
/* 0x547090 */
void vec3_normalize(float *src, float *dst)
{
    double inv = 1.0 / vec3_length(src);
    dst[0] = src[0] * inv;
    dst[1] = src[1] * inv;
    dst[2] = src[2] * inv;
}

/* a . b, returned unrounded in ST0: (a0*b0 + a1*b1) + a2*b2 */
/* 0x5470c0 */
double vec3_dot(float *a, float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* out[i] = vecs[i] . v for n vec3s */
/* 0x5470e0 */
void vec3_array_dot(int n, float *vecs, float *v, float *out)
{
    for (; n > 0; n--) {
        *out++ = vecs[0] * v[0] + vecs[1] * v[1] + vecs[2] * v[2];
        vecs += 3;
    }
}

/* dst = normalize(v) * s */
/* 0x547120 */
void vec3_normalize_scale(float *v, float s, float *dst)
{
    float t[3];
    vec3_normalize(v, t);
    vec3_array_scale(1, t, s, dst);
}
