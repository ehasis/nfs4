/* seg199: 3x3 rotation about the X/Y/Z axes and the 6-word carry-add random generator. */
#include "nfs4.h"

/* generator state: six dwords at 0x5c3a68..0x5c3a7c, w[0] = most significant, w[5] = counter */

/* dst = rotation of the 3x3 matrix src about X by `turns` revolutions (src may equal dst) */
/* 0x547270 */
void mat3_rotate_x(float *src, float turns, float *dst)
{
    float tmp[9], s, c;
    if (src == dst) {
        memcpy(tmp, dst, sizeof(tmp));
        src = tmp;
    }
    sincos_rev(&turns, &s, &c);
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3] * c + src[6] * s;
    dst[4] = src[4] * c + src[7] * s;
    dst[5] = src[5] * c + src[8] * s;
    dst[6] = src[6] * c - src[3] * s;
    dst[7] = src[7] * c - src[4] * s;
    dst[8] = src[8] * c - src[5] * s;
}

/* same about Y */
/* 0x547340 */
void mat3_rotate_y(float *src, float turns, float *dst)
{
    float tmp[9], s, c;
    if (src == dst) {
        memcpy(tmp, dst, sizeof(tmp));
        src = tmp;
    }
    sincos_rev(&turns, &s, &c);
    dst[0] = src[0] * c - src[6] * s;
    dst[1] = src[1] * c - src[7] * s;
    dst[2] = src[2] * c - src[8] * s;
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
    dst[6] = src[6] * c + src[0] * s;
    dst[7] = src[7] * c + src[1] * s;
    dst[8] = src[8] * c + src[2] * s;
}

/* same about Z */
/* 0x547410 */
void mat3_rotate_z(float *src, float turns, float *dst)
{
    float tmp[9], s, c;
    if (src == dst) {
        memcpy(tmp, dst, sizeof(tmp));
        src = tmp;
    }
    sincos_rev(&turns, &s, &c);
    dst[0] = src[3] * s + src[0] * c;
    dst[1] = src[1] * c + src[4] * s;
    dst[2] = src[2] * c + src[5] * s;
    dst[3] = src[3] * c - src[0] * s;
    dst[4] = src[4] * c - src[1] * s;
    dst[5] = src[5] * c - src[2] * s;
    dst[6] = src[6];
    dst[7] = src[7];
    dst[8] = src[8];
}

/* one generator step: ripple-carry add of the counter into the state, then increment the counter */
/* 0x5474d8 */
unsigned int rand_step(void)
{
    unsigned int *w = (&DAT_005c3a68);
    unsigned int r = w[5];
    unsigned long long t;
    unsigned int carry;
    int i;

    r += w[4];
    carry = r < w[5];
    w[4] = r;
    for (i = 3; i >= 1; i--) {
        t = (unsigned long long)r + w[i] + carry;
        r = (unsigned int)t;
        carry = (unsigned int)(t >> 32);
        w[i] = r;
    }
    r = r + w[0] + carry;
    if (++w[5] == 0 && ++w[4] == 0 && ++w[3] == 0 && ++w[2] == 0 && ++w[1] == 0)
        r++;
    w[0] = r;
    return r;
}

/* seed the six state words with a running sum of seed and constants */
/* 0x54753e */
void rand_set_seed(int seed)
{
    unsigned int *w = (&DAT_005c3a68);
    unsigned int v = (unsigned int)seed;
    v += 0xf22d0e56u; w[0] = v;
    v += 0x96041893u; w[1] = v;
    v += 0x3df3b646u; w[2] = v;
    v += 0x40dde76du; w[3] = v;
    v += 0x97327ae1u; w[4] = v;
    v += 0xd1a9fbe7u; w[5] = v;
}
