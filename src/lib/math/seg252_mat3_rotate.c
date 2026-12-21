/* seg252: duplicate of the mat3_rotate_x/y/z routines (rotate a 3x3 matrix by an angle in turns). */
#include "nfs4.h"

/* dst = R_x(angle) * src: rows 1 and 2 mixed by cos/sin; src is copied first when it aliases dst */
/* 0x54c560 */
void mat3_rotate_x_54c560(float *src, float angle, float *dst)
{
    float s, c;
    float tmp[9];

    if (src == dst) {
        memcpy(tmp, src, sizeof(tmp));
        src = tmp;
    }
    sincos_rev(&angle, &s, &c);
    ((unsigned int *)dst)[0] = ((unsigned int *)src)[0];
    ((unsigned int *)dst)[1] = ((unsigned int *)src)[1];
    ((unsigned int *)dst)[2] = ((unsigned int *)src)[2];
    dst[3] = src[3] * c - src[6] * s;
    dst[4] = src[4] * c - src[7] * s;
    dst[5] = src[5] * c - src[8] * s;
    dst[6] = src[6] * c + src[3] * s;
    dst[7] = src[7] * c + src[4] * s;
    dst[8] = src[8] * c + src[5] * s;
}

/* rows 0 and 2 mixed */
/* 0x54c630 */
void mat3_rotate_y_54c630(float *src, float angle, float *dst)
{
    float s, c;
    float tmp[9];

    if (src == dst) {
        memcpy(tmp, src, sizeof(tmp));
        src = tmp;
    }
    sincos_rev(&angle, &s, &c);
    dst[0] = src[6] * s + src[0] * c;
    dst[1] = src[1] * c + src[7] * s;
    dst[2] = src[2] * c + src[8] * s;
    ((unsigned int *)dst)[3] = ((unsigned int *)src)[3];
    ((unsigned int *)dst)[4] = ((unsigned int *)src)[4];
    ((unsigned int *)dst)[5] = ((unsigned int *)src)[5];
    dst[6] = src[0] * s - src[6] * c;
    dst[7] = src[1] * s - src[7] * c;
    dst[8] = src[2] * s - src[8] * c;
}

/* rows 0 and 1 mixed */
/* 0x54c700 */
void mat3_rotate_z_54c700(float *src, float angle, float *dst)
{
    float s, c;
    float tmp[9];

    if (src == dst) {
        memcpy(tmp, src, sizeof(tmp));
        src = tmp;
    }
    sincos_rev(&angle, &s, &c);
    dst[0] = src[0] * c - src[3] * s;
    dst[1] = src[1] * c - src[4] * s;
    dst[2] = src[2] * c - src[5] * s;
    dst[3] = src[3] * c + src[0] * s;
    dst[4] = src[4] * c + src[1] * s;
    dst[5] = src[5] * c + src[2] * s;
    ((unsigned int *)dst)[6] = ((unsigned int *)src)[6];
    ((unsigned int *)dst)[7] = ((unsigned int *)src)[7];
    ((unsigned int *)dst)[8] = ((unsigned int *)src)[8];
}
