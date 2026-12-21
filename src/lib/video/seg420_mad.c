/* seg420: MAD video decoder: integer 8x8 IDCT, coefficient (RLE/VLC) decoding, row packing with clamping.
   mad_idct_column_pass (0x56eee0) and mad_idct_row_pass (0x56f03d) are LEFT OUT: private register
   convention (source pointer in ESI, clobber EDI/EBP/EBX/ECX/EDX, destination in a global); they are
   only called by mad_idct_8x8, whose recompiled version contains their logic as static helpers. They were
   kept as assembly (seg420.asm) until spec R06, which took them out: nothing calls them (T04). */
#include "nfs4.h"


/* high 32 bits of a*m (signed 64-bit product), doubled */
static unsigned int idct_mulhi2(int a)
{
    int hi = (int)(((long long)a * g_idct_mul) >> 32);
    return (unsigned int)hi << 1;
}

/* one 1-D 8-point pass over x[0..7]; results go to out[i * ostride]. check_zero: the column pass
   shortcut when x[1..7] are all zero (every output = x[0]). */
static void idct_pass(const int *x, int *out, int ostride, int check_zero)
{
    int a, b, s17, d, s53, ebp, i;
    unsigned int t, t2, lo_p, lo_q, u, w, y, z, p4, p0, p1;
    int e0, e1, e2, e3, e4, e5, e6, e7;
    double dp, dq;

    if (check_zero && !(x[1] | x[2] | x[3] | x[4] | x[5] | x[6] | x[7])) {
        for (i = 0; i < 8; i++) out[i * ostride] = x[0];
        return;
    }
    e5 = x[5]; e3 = x[3]; e1 = x[1]; e7 = x[7];
    s53 = e5 + e3;
    a = e5 - e3;
    s17 = e1 + e7;
    b = e1 - e7;
    ebp = s17 + s53;
    d = s17 - s53;
    g_mad_t68 = (unsigned int)a;
    g_mad_t6c = (unsigned int)b;
    dp = (double)a * g_idct_c1 + (double)(a + b) * g_idct_c3 + g_idct_magic;
    dq = (double)b * g_idct_c2 - (double)(a + b) * g_idct_c3 + g_idct_magic;
    t = idct_mulhi2(d);
    lo_p = ((unsigned int *)&dp)[0];
    lo_q = ((unsigned int *)&dq)[0];
    g_mad_t68 = lo_p;
    u = lo_p + t;
    y = lo_q + t;
    z = lo_q + (unsigned int)ebp;
    g_mad_t6c = u;
    g_mad_t70 = y;
    g_mad_t74 = z;
    w = lo_p;

    e2 = x[2]; e6 = x[6]; e0 = x[0]; e4 = x[4];
    t2 = idct_mulhi2(e2 - e6);
    p4 = (unsigned int)(e2 + e6) + t2;                 /* esi */
    p0 = (unsigned int)(e0 - e4);
    p1 = p0 + t2;                                      /* eax */
    p0 = p0 - t2;                                      /* ecx */
    {
        unsigned int sum04 = (unsigned int)(e0 + e4);
        unsigned int ea = sum04 + p4;                  /* edx */
        unsigned int eb = sum04 - p4;                  /* ebx */
        out[2 * ostride] = (int)(p0 + u);
        out[5 * ostride] = (int)(p0 - u);
        out[3 * ostride] = (int)(eb + w);
        out[4 * ostride] = (int)(eb - w);
        out[1 * ostride] = (int)(p1 + y);
        out[6 * ostride] = (int)(p1 - y);
        out[0] = (int)(ea + z);
        out[7 * ostride] = (int)(ea - z);
    }
}

/* 8x8 inverse DCT of the coefficient block (0x5c72ac) into dst (ints, row stride `stride` ints) */
/* 0x56f147 */
void mad_idct_8x8(int *dst, int stride)
{
    int k;

    g_mad_dststride = stride << 2;
    for (k = 0; k < 8; k++) {                          /* column passes: row k of coefs -> column k of tmp */
        g_mad_dst = (&g_idct_tmp) + k;
        idct_pass((&g_idct_coef) + k * 8, (&g_idct_tmp) + k, 9, 1);
    }
    g_mad_dst = dst;
    for (k = 0; k < 8; k++) {                          /* row passes into dst */
        idct_pass((&g_idct_tmp) + k * 9, g_mad_dst, 1, 0);
        if (k < 7) g_mad_dst = (int *)((char *)g_mad_dst + g_mad_dststride);
    }
}

/* refill 16 bits when fewer than 16 remain */
#define MAD_REFILL() do { if (cnt < 16) { unsigned int w_ = *p++; buf |= w_ << ((16 - cnt) & 31); cnt += 16; } } while (0)

/* decode one block's coefficients (DC + VLC run/level pairs) into the coefficient block,
   dequantised with the scale table; returns the number of coefficient slots used (1 = DC only) */
/* 0x56f2d0 */
int mad_decode_block_coefs(void)
{
    unsigned short *p = g_mad_ptr;
    unsigned int buf = g_mad_bitbuf, e;
    int cnt = g_mad_bitcnt, idx, i, off, cl;
    int *coef = (&g_idct_coef);

    coef[0] = (int)((unsigned int)((int)buf >> 24) * (unsigned int)(&g_mad_dcscale)[0]);
    buf <<= 8;
    cnt -= 8;
    MAD_REFILL();
    for (i = 1; i < 64; i++) coef[i] = 0;
    idx = 1;
    for (;;) {
        e = (&g_mad_tab0)[buf >> 23];
        if ((signed char)e > 9) {
            if ((unsigned char)e < 0x20) {
                if ((unsigned char)e < 0x10) {
                    buf <<= 9; cnt -= 9; MAD_REFILL();
                    e = (&g_mad_tab1)[buf >> 24];
                } else {
                    buf <<= 6; cnt -= 6; MAD_REFILL();
                    e = (&g_mad_tab2)[buf >> 24];
                }
            } else if ((unsigned char)e < 0x30) {
                buf <<= 6; cnt -= 6; MAD_REFILL();
                e = (buf & 0xffff0000u) | 0x10;
            } else {                                   /* end of block */
                buf <<= 2; cnt -= 2; MAD_REFILL();
                break;
            }
        }
        cl = e & 0xff;
        cnt -= cl;
        idx += (e >> 16) & 0x3f;
        buf <<= (cl & 31);
        MAD_REFILL();
        off = (&g_mad_zigzag)[idx];
        *(int *)((char *)coef + off) = (int)((unsigned int)((int)e >> 22) * *(unsigned int *)((char *)(&g_mad_dcscale) + off));
        idx++;
    }
    g_mad_ptr = p;
    g_mad_bitbuf = buf;
    g_mad_bitcnt = cnt;
    return idx;
}

/* pack one 8-wide row group: each dst dword = clamp(a byte 2) / clamp(a byte 6) / clamp(b byte 2) / clamp(b' byte 2) */
/* 0x56f480 */
int mad_pack_clamped_rows(const void *a, const void *b, unsigned int *dst)
{
    const unsigned char *pa = a, *pb = b;
    int k;

    for (k = 0; k < 8; k++) {
        unsigned int hi = ((unsigned int)(&g_mad_clamp)[pa[2 + 8 * k]] << 8) | (&g_mad_clamp)[pa[6 + 8 * k]];
        unsigned int lo = ((unsigned int)(&g_mad_clamp)[pb[2 + 4 * k]] << 8) | (&g_mad_clamp)[pb[0x102 + 4 * k]];
        dst[k] = (hi << 16) | lo;
    }
    return 0;
}
