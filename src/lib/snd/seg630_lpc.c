/* seg630: LPC speech codec core: bit reader, code unpacking, reflection->LPC, synthesis filter,
   frame header init and frame decode. The decoder object `dec` (int/float words): [0] byte ptr,
   [1] bit accumulator, [2] bits held, [3] interleave flag, [4] threshold, [5..0x44] gain table,
   [0x45..0x50] coefficient state, [0x51..0x5c] filter ring, [0x5d..0x1a0] excitation history,
   [0x1a1..0x350] decoded output (432 samples). */
#include "nfs4.h"

/* word 0 of the decoder object / bit stream: the byte pointer of the reader (R09a); the object is in the mixer
   channel (g_mx_chans + 0xc, data block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define BS_PTR(b) (*(unsigned char **)PSLOT_DATA(b))


typedef void (*lpc_hook_fn)(void);

/* read nbits (LSB first) from the byte stream */
/* 0x5880d0 */
unsigned int lpc_get_bits(int *bs, int nbits)
{
    unsigned int r = (&g_bit_mask)[nbits] & (unsigned int)bs[1];

    bs[2] -= nbits;
    bs[1] = (unsigned int)bs[1] >> nbits;
    if (bs[2] >= 8)
        return r;
    bs[1] |= (unsigned int)*BS_PTR(bs) << bs[2];
    BS_PTR(bs) = BS_PTR(bs) + 1;
    bs[2] += 8;
    return r;
}

/* drop nbits from the stream */
/* 0x58812c */
void lpc_skip_bits(int *bs, int nbits)
{
    bs[1] = (unsigned int)bs[1] >> nbits;
    bs[2] -= nbits;
    if (bs[2] >= 8)
        return;
    bs[1] |= (unsigned int)*BS_PTR(bs) << bs[2];
    BS_PTR(bs) = BS_PTR(bs) + 1;
    bs[2] += 8;
}

/* unpack the 108 excitation values (every `stride`-th word of dst) from the stream */
/* 0x588188 */
void lpc_unpack_codes(int *bs, int mode, void *dst, int stride)
{
    unsigned int *out = dst;
    int i = 0;

    if (mode == 0) {
        do {
            int n;
            switch (bs[1] & 3) {
            case 1:  n = 2; out[i] = 0xc0000000; break;
            case 3:  n = 2; out[i] = 0x40000000; break;
            default: n = 1; out[i] = 0; break;
            }
            lpc_skip_bits(bs, n);
            i += stride;
        } while (i < 0x6c);
        return;
    }
    {
        int ctx = 0;
        do {
            unsigned int code = (&g_code_next)[ctx * 256 + (bs[1] & 0xff)];
            int *row = (&g_code_row) + code * 3;

            ctx = row[0];
            lpc_skip_bits(bs, row[1]);
            if ((int)code > 3) {
                out[i] = row[2];
                i += stride;
            } else if (code > 1) {              /* run of zeros */
                int cnt = lpc_get_bits(bs, 6) + 7;
                int k;
                if (cnt * stride + i > 0x6c)
                    cnt = (0x6c - i) / stride;
                for (k = 0; k < cnt; k++) {
                    out[i] = 0;
                    i += stride;
                }
            } else {                            /* escape: unary magnitude + sign */
                int m = 7;
                while (lpc_get_bits(bs, 1) == 1)
                    m++;
                if (lpc_get_bits(bs, 1) == 1)
                    ((float *)out)[i] = (float)m;
                else
                    ((float *)out)[i] = (float)-m;
                i += stride;
            }
        } while (i < 0x6c);
    }
}

/* 6-tap symmetric smoothing of every other sample (54 outputs) */
/* 0x58832c */
void lpc_smooth_samples(float *p)
{
    float *q;

    for (q = p; q != p + 0x6c; q += 2)
        *q = (q[-1] + q[1]) * g_k_smooth0 + (q[-3] + q[3]) * g_k_smooth1 + (q[-5] + q[5]) * g_k_smooth2;
}

/* 12 reflection coefficients (coefs[0..11]) -> 12 LPC filter values (step-up recursion) */
/* 0x588378 */
void lpc_reflection_to_lpc(float *coefs, float *out)
{
    float *c = coefs;
    CC_F32 float r[12];
    float w[12];
    int n, m, j;

    for (m = 0; m < 11; m++)
        w[m + 1] = c[m];
    w[0] = 1.0f;
    for (n = 0; n < 12; n++) {
        CC_F32 double t = -c[11] * w[11];
        CC_F32 float tf;

        for (m = 10; m >= 0; m--) {
            t = t - c[m] * w[m];
            w[m + 1] = c[m] * t + w[m];
        }
        tf = (float)t;
        w[0] = tf;
        r[n] = tf;
        if (n > 0) {
            t = tf;
            for (j = 0; j < n; j++)
                t = t - out[j] * r[n - 1 - j];
            tf = (float)t;
        }
        out[n] = tf;
    }
}

/* one filter step: w[(11-i)] = sum; out[i] = sum + bias (sum kept in the x87 register) */
#define TERM(i, j) a[j] * w[((j) - (i) + 12) % 12]
#define SUM(i) (o[i] + TERM(i, 0) + TERM(i, 1) + TERM(i, 2) + TERM(i, 3) + TERM(i, 4) + TERM(i, 5) + \
                TERM(i, 6) + TERM(i, 7) + TERM(i, 8) + TERM(i, 9) + TERM(i, 10) + TERM(i, 11))
#define STEP_X(i) o[i] = (w[11 - (i)] = SUM(i)) + bias
#define STEP_R(i) w[11 - (i)] = SUM(i); o[i] = w[11 - (i)] + bias

/* run the 12-tap all-pole filter over `count` groups of 12 output samples at dec+0x684+offset;
   round_to_int adds 1.5*2^23 so the mantissa holds the rounded integer */
/* 0x588438 */
void lpc_synthesis_filter(int *dec, int offset, int count, int round_to_int)
{
    float a[12];
    CC_F32 float bias;
    float *w = (float *)dec + 0x51;
    float *o = (float *)dec + 0x1a1 + offset;
    int k;

    if (round_to_int)
        *(unsigned int *)&bias = 0x4b400000;
    else
        *(unsigned int *)&bias = 0;
    lpc_reflection_to_lpc((float *)((char *)dec + 0x114), a);
    for (k = 0; k < count; k++) {
        STEP_X(0);
        STEP_X(1);
        STEP_X(2);
        STEP_R(3);
        STEP_X(4);
        STEP_X(5);
        STEP_X(6);
        STEP_X(7);
        STEP_X(8);
        STEP_X(9);
        STEP_R(10);
        STEP_X(11);
        o += 12;
    }
}

/* start decoding a frame at src: header fields, gain table, clears the state */
/* 0x588bf4 */
void lpc_init_frame_header(unsigned char *src, int *dec)
{
    float *df = (float *)dec;
    unsigned int v;
    CC_F32 double ratio;
    int i;

    (*(lpc_hook_fn *)&g_lpc_hook)();
    dec[2] = 8;
    dec[1] = *src;
    BS_PTR(dec) = src + 1;
    dec[3] = lpc_get_bits(dec, 1);
    dec[4] = 0x20 - lpc_get_bits(dec, 4);
    v = lpc_get_bits(dec, 4);
    df[5] = (float)((double)(v + 1) * g_k_hdr_gain);
    v = lpc_get_bits(dec, 6);
    ratio = (double)v * g_k_hdr_ratio0 + g_k_hdr_ratio1;
    for (i = 5; i < 0x44; i++)
        df[i + 1] = df[i] * ratio;
    for (i = 0; i < 12; i++) {
        dec[0x45 + i] = 0;
        dec[0x51 + i] = 0;
    }
    for (i = 0; i < 0x144; i++)
        dec[0x5d + i] = 0;
}

/* decode one frame (4 subframes of 108 samples) into dec[0x1a1..]; to_int selects integer output */
/* 0x588ce0 */
void lpc_decode_frame(int *dec, int to_int)
{
    float *df = (float *)dec;
    float pad[5 + 108 + 5];
    float *buf = pad + 5;
    CC_F32 float d[12];
    unsigned int thr, idx;
    int mode, sub, k;

    (*(lpc_hook_fn *)&g_lpc_hook)();
    idx = lpc_get_bits(dec, 6);
    thr = dec[4];
    d[0] = ((&g_coef_tbl_a)[idx] - df[0x45]) * g_k_coef_step;
    for (k = 1; k < 4; k++) {
        unsigned int u = lpc_get_bits(dec, 6);
        d[k] = ((&g_coef_tbl_a)[u] - df[0x45 + k]) * g_k_coef_step;
    }
    for (k = 4; k < 12; k++) {
        unsigned int u = lpc_get_bits(dec, 5);
        d[k] = ((&g_coef_tbl_b)[u] - df[0x45 + k]) * g_k_coef_step;
    }
    mode = idx < thr;
    for (sub = 0; sub < 4; sub++) {
        int hidx = 0xd8 + 0x6c * sub - (int)lpc_get_bits(dec, 8);
        unsigned int u4 = lpc_get_bits(dec, 4);
        float pg = (float)((double)u4 * g_k_pitch_gain);
        float g = df[5 + lpc_get_bits(dec, 6)];

        if (dec[3] == 0) {
            lpc_unpack_codes(dec, mode, buf, 1);
        } else {
            unsigned int phase = lpc_get_bits(dec, 1);
            unsigned int smooth = lpc_get_bits(dec, 1);

            lpc_unpack_codes(dec, mode, buf + phase, 2);
            if (smooth == 0) {
                for (k = 0; k < 5; k++) {
                    pad[k] = 0;
                    buf[108 + k] = 0;
                }
                lpc_smooth_samples(buf + 1 - phase);
                g = g * g_k_smooth_gain;
            } else {
                for (k = 0; k < 54; k++)
                    buf[1 - phase + 2 * k] = 0;
            }
        }
        for (k = 0; k < 108; k++)
            df[0x1a1 + 108 * sub + k] = g * buf[k] + pg * df[0x5d + hidx + k];
    }
    for (k = 0; k < 0x144; k++)
        dec[0x5d + k] = dec[0x20d + k];
    for (k = 0; k < 12; k++)
        df[0x45 + k] = d[k] + df[0x45 + k];
    lpc_synthesis_filter(dec, 0, 1, to_int);
    for (k = 0; k < 12; k++)
        df[0x45 + k] = d[k] + df[0x45 + k];
    lpc_synthesis_filter(dec, 0xc, 1, to_int);
    for (k = 0; k < 12; k++)
        df[0x45 + k] = d[k] + df[0x45 + k];
    lpc_synthesis_filter(dec, 0x18, 1, to_int);
    for (k = 0; k < 12; k++)
        df[0x45 + k] = d[k] + df[0x45 + k];
    lpc_synthesis_filter(dec, 0x24, 0x21, to_int);
}
