/* seg195: vec3 array helpers (add/sub/scale) and vec3_distance. */
#include "nfs4.h"

/* dst[i] = src[i] + vec for n vec3s; returns the advanced src pointer (EAX leftover) */
/* 0x546e80 */
float *vec3_array_add(int n, float *src, float *vec, float *dst)
{
    float *p = src;
    for (; n > 0; n--) {
        CC_F32 float x = p[0] + vec[0], y = p[1] + vec[1], z = p[2] + vec[2];
        p += 3;
        dst[0] = x; dst[1] = y; dst[2] = z;
        dst += 3;
    }
    return p;
}

/* dst[i] = src[i] - vec; returns the advanced src pointer */
/* 0x546ed0 */
float *vec3_array_sub(int n, float *src, float *vec, float *dst)
{
    float *p = src;
    for (; n > 0; n--) {
        CC_F32 float x = p[0] - vec[0], y = p[1] - vec[1], z = p[2] - vec[2];
        p += 3;
        dst[0] = x; dst[1] = y; dst[2] = z;
        dst += 3;
    }
    return p;
}

/* dst[i] = src[i] * s */
/* 0x546f20 */
void vec3_array_scale(int n, float *src, float s, float *dst)
{
    for (; n > 0; n--) {
        dst[0] = src[0] * s;
        dst[1] = src[1] * s;
        dst[2] = src[2] * s;
        src += 3; dst += 3;
    }
}

/* |b - a| (the difference is rounded to float; the length stays in ST0) */
/* 0x546f60 */
double vec3_distance(float *a, float *b)
{
    float d[3];
    d[0] = b[0] - a[0];
    d[1] = b[1] - a[1];
    d[2] = b[2] - a[2];
    return vec3_length(d);
}
