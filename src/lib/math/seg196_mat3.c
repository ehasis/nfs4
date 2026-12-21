/* seg196: 3x3 matrix helpers (scale columns, transpose). */
#include "nfs4.h"

/* dst = m with column j (3 consecutive floats) multiplied by scale3[j] */
/* 0x546f90 */
void mat3_scale_columns(float *m, float *scale3, float *dst)
{
    dst[0] = m[0] * scale3[0]; dst[1] = m[1] * scale3[0]; dst[2] = m[2] * scale3[0];
    dst[3] = m[3] * scale3[1]; dst[4] = m[4] * scale3[1]; dst[5] = m[5] * scale3[1];
    dst[6] = m[6] * scale3[2]; dst[7] = m[7] * scale3[2]; dst[8] = m[8] * scale3[2];
}

/* dst = transpose(src); works in place (reads before writes). Elements 3,6,7 go through the
   x87 (fld/fstp, which quiets signalling NaNs), the others are plain dword moves. */
/* 0x546fe0 */
void mat3_transpose(float *src, float *dst)
{
    unsigned int *si = (unsigned int *)src, *di = (unsigned int *)dst;
    unsigned int a, b, c;
    volatile double f3, f6, f7;  /* the double round trip quiets sNaNs like fld/fstp */

    di[0] = si[0];
    di[4] = si[4];
    di[8] = si[8];
    f3 = src[3]; a = si[1]; dst[1] = (float)f3; di[3] = a;
    f6 = src[6]; b = si[2]; dst[2] = (float)f6; di[6] = b;
    f7 = src[7]; c = si[5]; dst[5] = (float)f7; di[7] = c;
}
