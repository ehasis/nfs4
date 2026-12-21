/* seg247: 3x3 matrix helpers (mat3_mul, vec3 array transforms, mat3 -> mat4). */
#include "nfs4.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* out = a * b (row-major 3x3); a temp copy is made when out aliases a or b */
/* 0x54b9e0 */
void mat3_mul(float *a, float *b, float *out)
{
    float tmp[9];

    if (a == out) {
        memcpy(tmp, a, sizeof(tmp));
        a = tmp;
    }
    if (b == out) {
        if (out != a)
            memcpy(tmp, b, sizeof(tmp));
        b = tmp;
    }
    out[0] = a[1] * b[3] + a[0] * b[0] + a[2] * b[6];
    out[1] = a[1] * b[4] + a[0] * b[1] + a[2] * b[7];
    out[2] = a[1] * b[5] + a[0] * b[2] + a[2] * b[8];
    out[3] = a[4] * b[3] + a[3] * b[0] + a[5] * b[6];
    out[4] = a[3] * b[1] + a[4] * b[4] + a[5] * b[7];
    out[5] = a[3] * b[2] + a[4] * b[5] + a[5] * b[8];
    out[6] = a[7] * b[3] + a[6] * b[0] + a[8] * b[6];
    out[7] = a[6] * b[1] + a[7] * b[4] + a[8] * b[7];
    out[8] = a[6] * b[2] + a[7] * b[5] + a[8] * b[8];
}

/* out[i] = in[i] * m for n vec3; returns the advanced input pointer */
/* 0x54bb10 */
float *mat3_xform_vec3_array(int n, float *in, float *m, float *out)
{
    for (; n > 0; n--) {
        out[0] = in[0] * m[0] + in[1] * m[3] + in[2] * m[6];
        out[1] = in[0] * m[1] + in[1] * m[4] + in[2] * m[7];
        out[2] = in[0] * m[2] + in[1] * m[5] + in[2] * m[8];
        in += 3;
        out += 3;
    }
    return in;
}

/* as above, then adds vec3 offset to each result; returns the advanced output pointer
   (n itself when n <= 0, as the original leaves n in EAX) */
/* 0x54bb90 */
float *mat3_xform_vec3_array_add(int n, float *in, float *m, float *offset, float *out)
{
    float *ret = (float *)(intptr_t)n;   /* n itself, as the original leaves it in EAX */

    for (; n > 0; n--) {
        out[0] = in[0] * m[0] + in[1] * m[3] + in[2] * m[6];
        out[1] = in[0] * m[1] + in[1] * m[4] + in[2] * m[7];
        out[2] = in[0] * m[2] + in[1] * m[5] + in[2] * m[8];
        in += 3;
        out[0] = out[0] + offset[0];
        out[1] = out[1] + offset[1];
        out[2] = out[2] + offset[2];
        ret = out + 3;
        out += 3;
    }
    return ret;
}

/* same, but the output pointer advances by out_stride vec3 per element */
/* 0x54bc40 */
float *mat3_xform_vec3_array_add_strided(int n, float *in, float *m, float *offset, float *out, int out_stride)
{
    float *ret = (float *)(intptr_t)n;   /* n itself, as the original leaves it in EAX */

    for (; n > 0; n--) {
        out[0] = in[0] * m[0] + in[1] * m[3] + in[2] * m[6];
        out[1] = in[0] * m[1] + in[1] * m[4] + in[2] * m[7];
        out[2] = in[0] * m[2] + in[1] * m[5] + in[2] * m[8];
        in += 3;
        out[0] = out[0] + offset[0];
        out[1] = out[1] + offset[1];
        out[2] = out[2] + offset[2];
        ret = out + 3;
        out += out_stride * 3;
    }
    return ret;
}

/* 3x3 -> 4x4: rows copied to stride 0x10, 4th column and translation zeroed, [3][3] = 1.0 */
/* 0x54bd10 */
void mat3_to_mat4(void *src, void *dst)
{
    unsigned int *d = (unsigned int *)dst;

    bcopy(src, dst, 12);
    bcopy((char *)src + 12, (char *)dst + 0x10, 12);
    bcopy((char *)src + 24, (char *)dst + 0x20, 12);
    d[14] = 0;
    d[15] = 0x3f800000;
    d[13] = 0;
    d[12] = 0;
    d[11] = 0;
    d[7] = 0;
    d[3] = 0;
}

/* mat3_to_mat4(rot, dst), then the 12-byte position goes to dst+0x30 */
/* 0x54bd80 */
void mat3_pos_to_mat4(void *rot, void *pos, void *dst)
{
    mat3_to_mat4(rot, dst);
    bcopy(pos, (char *)dst + 0x30, 12);
}
