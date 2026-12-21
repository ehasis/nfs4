/* seg305: MAD (EA movie codec) video decoder: VLC tables, bit reader, macroblock decoding. */
#include "nfs4.h"

/* bit reader state */
#define MAD_REC1(o)     (*(unsigned int *)((char *)&DAT_005c4884 + (o)))
#define MAD_REC2(o)     (*(unsigned int *)((char *)&DAT_005c4e74 + (o)))

/* build the clamp table and the VLC lookup tables (once) */
/* 0x556540 */
void madcodec_init_tables(void)
{
    int i, k, n, s, bits;
    unsigned int val, f4, fc;

    for (i = -128; i < 0x7f; i++) {
        int v = i < -64 ? -64 : (i > 63 ? 63 : i);
        (&g_mad_clamp)[i & 0xff] = (unsigned char)(v + 0x40);
    }
    (&g_mad_tab0)[0] = 0x0f;
    for (i = 1; i <= 7; i++) (&g_mad_tab0)[i] = 0x1f;
    for (i = 8; i <= 15; i++) (&g_mad_tab0)[i] = 0x2f;
    for (i = 256; i < 384; i++) (&g_mad_tab0)[i] = 0x3f;

    for (k = 0x10; k != 0x5f0; k += 0x10) {
        bits = (int)MAD_REC1(k);
        f4 = MAD_REC1(k + 4);
        fc = MAD_REC1(k + 0xc);
        val = ((f4 & 0xfc00) << 6) | ((f4 & 0x3ff) << 22);
        if (fc & 0xfc00) {
            val |= (unsigned int)bits;
            n = 1 << ((9 - bits) & 31);
            s = (int)fc >> 7;
            for (i = 0; i < n; i++) (&g_mad_tab0)[s + i] = val;
        } else {
            bits -= 6;
            val |= (unsigned int)bits;
            n = 1 << ((8 - bits) & 31);
            s = (int)fc >> 2;
            for (i = 0; i < n; i++) (&g_mad_tab2)[s + i] = val;
        }
    }
    for (k = 0; k != 0x800; k += 0x10) {
        bits = (int)MAD_REC2(k) + 8;
        f4 = MAD_REC2(k + 4);
        fc = MAD_REC2(k + 0xc);
        val = ((f4 & 0xfc00) << 6) | ((f4 & 0x3ff) << 22);
        if (!(fc & 0x8000)) {
            bits -= 9;
            val |= (unsigned int)bits;
            n = 1 << ((8 - bits) & 31);
            s = (int)fc >> 7;
            for (i = 0; i < n; i++) (&g_mad_tab1)[s + i] = val;
        } else {
            bits -= 6;
            val |= (unsigned int)bits;
            n = 1 << ((8 - bits) & 31);
            s = (int)fc >> 10;
            for (i = 0; i < n; i++) (&g_mad_tab2)[s + i] = val;
        }
    }
    for (i = 0; i < 32; i++) (&g_mad_vlc)[i] = 1;
    for (i = 0; i < 16; i++) {
        (&g_mad_vlc)[32 + i] = (0x400000u * (i + 1)) | 6;
        (&g_mad_vlc)[48 + i] = (0xfc000000u + 0x400000u * i) | 6;
    }
    g_mad_ready = 1;
}

/* consume n bits from the stream, refilling 16 bits when fewer than 16 remain */
/* 0x5567b0 */
void madcodec_skip_bits(int n)
{
    unsigned int buf = g_mad_bitbuf;
    int cnt = g_mad_bitcnt - n;

    buf <<= (n & 31);
    if (cnt < 16) {
        unsigned int w = *g_mad_ptr;
        g_mad_ptr++;
        buf |= w << ((16 - cnt) & 31);
        cnt += 16;
    }
    g_mad_bitbuf = buf;
    g_mad_bitcnt = cnt;
}

/* read one short VLC symbol (6-bit lookup) */
/* 0x556810 */
int madcodec_read_vlc(void)
{
    unsigned int e = (&g_mad_vlc)[g_mad_bitbuf >> 26];

    madcodec_skip_bits(e & 0xff);
    return (int)e >> 22;
}

/* fill an 8x8 block of ints (row stride `stride` ints) with the DC value */
/* 0x556840 */
void madcodec_fill_block(unsigned int *dst, int stride)
{
    int r, c;

    for (r = 0; r < 8; r++) {
        for (c = 0; c < 8; c++) dst[c] = g_idct_coef;
        dst += stride;
    }
}

/* add bias to 8x8 source bytes, writing byte 2 of each dst int (optionally transposed pairs) */
/* 0x556880 */
void madcodec_add_block_dc(const void *src, int transposed, int stride, void *dst, char bias)
{
    const unsigned char *s = src;
    unsigned char *d = dst;
    int r;

    for (r = 0; r < 8; r++) {
        if (transposed) {
            d[2] = s[2] + bias;  d[6] = s[7] + bias;  d[0xa] = s[6] + bias;  d[0xe] = s[0xb] + bias;
            d[0x12] = s[0xa] + bias;  d[0x16] = s[0xf] + bias;  d[0x1a] = s[0xe] + bias;  d[0x1e] = s[0x13] + bias;
        } else {
            d[2] = s[3] + bias;  d[6] = s[2] + bias;  d[0xa] = s[7] + bias;  d[0xe] = s[6] + bias;
            d[0x12] = s[0xb] + bias;  d[0x16] = s[0xa] + bias;  d[0x1a] = s[0xf] + bias;  d[0x1e] = s[0xe] + bias;
        }
        d += 0x40;
        s += stride * 4;
    }
}

/* add bias to 8x8 source bytes (every 4th byte), writing byte 2 of each dst int */
/* 0x556950 */
void madcodec_add_block_dc_b(const void *src, int off, int stride, void *dst, char bias)
{
    const unsigned char *s = (const unsigned char *)src + off;
    unsigned char *d = dst;
    int r, c;

    for (r = 0; r < 8; r++) {
        for (c = 0; c < 8; c++) d[2 + 4 * c] = s[4 * c] + bias;
        d += 0x20;
        s += stride * 8;
    }
}

/* start a frame: build tables once, load the bit reader, scale the dequant tables by quant */
/* 0x5569c0 */
void madcodec_begin_frame(unsigned short *data, int arg, int quant)
{
    int i;
    long long p;

    if (g_mad_ready == 0) madcodec_init_tables();
    g_mad_flag = arg;
    g_mad_bitcnt = 0x20;
    g_mad_ptr = data + 2;
    g_mad_bitbuf = ((unsigned int)data[0] << 16) | data[1];
    p = (long long)((&g_mad_quant)[0] << 15) * (&g_mad_scale)[0];
    (&g_mad_dcscale)[0] = (int)((p + 0x8000) >> 16);
    for (i = 1; i < 64; i++) {
        p = (long long)((&g_mad_quant)[i] * quant << 12) * (&g_mad_scale)[i];
        (&g_mad_dcscale)[i] = (int)((p + 0x8000) >> 16);
    }
}

/* decode one 16x16 macroblock (4 luma + 2 chroma 8x8 blocks, optional motion vector) into out;
   `dst` is really the previous-frame source pointer, `ctx` the output pixel buffer. */
/* 0x556a60 */
void madcodec_decode_macroblock(void *dst, unsigned int *ctx, int stride)
{
    char *src = dst;
    int half = stride >> 1;
    int flags = 0, mvx, mvy, transposed = 0, v, k;
    int *blk = &DAT_009ebee8;            /* luma blocks: 16 ints per row, 8 rows each */
    int *cb = &DAT_009eabe8, *cr = &DAT_009eace8;
    unsigned int *pk;

    if (g_mad_flag != 0) {
        unsigned char top = (unsigned char)(g_mad_bitbuf >> 24);
        if (!(top & 0xc0)) {
            madcodec_skip_bits(2);
        } else {
            if (top & 0x80) {
                madcodec_skip_bits(1);
                flags = 0x3ff;
            } else {
                flags = (int)(g_mad_bitbuf >> 24);
                madcodec_skip_bits(8);
            }
            mvx = madcodec_read_vlc();
            mvy = madcodec_read_vlc();
            transposed = mvx & 1;
            src += ((mvx >> 1) + mvy * half) * 4;
        }
    }

    /* luma block 0 */
    if (flags & 1) {
        v = madcodec_read_vlc();
        madcodec_add_block_dc(src, transposed, half, &blk[0], (char)(v - 0x40));
    } else if (mad_decode_block_coefs() != 1) mad_idct_8x8(&blk[0], 0x10);
    else madcodec_fill_block((unsigned int *)&blk[0], 0x10);
    /* luma block 1 */
    if (flags & 2) {
        v = madcodec_read_vlc();
        madcodec_add_block_dc(src + 0x10, transposed, half, &blk[8], (char)(v - 0x40));
    } else if (mad_decode_block_coefs() != 1) mad_idct_8x8(&blk[8], 0x10);
    else madcodec_fill_block((unsigned int *)&blk[8], 0x10);
    /* luma block 2 */
    if (flags & 4) {
        v = madcodec_read_vlc();
        madcodec_add_block_dc(src + (half << 5), transposed, half, &blk[0x80], (char)(v - 0x40));
    } else if (mad_decode_block_coefs() != 1) mad_idct_8x8(&blk[0x80], 0x10);
    else madcodec_fill_block((unsigned int *)&blk[0x80], 0x10);
    /* luma block 3 */
    if (flags & 8) {
        v = madcodec_read_vlc();
        madcodec_add_block_dc(src + (half << 5) + 0x10, transposed, half, &blk[0x88], (char)(v - 0x40));
    } else if (mad_decode_block_coefs() != 1) mad_idct_8x8(&blk[0x88], 0x10);
    else madcodec_fill_block((unsigned int *)&blk[0x88], 0x10);
    /* chroma blocks */
    if (flags & 0x10) {
        v = madcodec_read_vlc();
        madcodec_add_block_dc_b(src, 1, half, cb, (char)(v - 0x40));
    } else if (mad_decode_block_coefs() != 1) mad_idct_8x8(cb, 8);
    else madcodec_fill_block((unsigned int *)cb, 8);
    if (flags & 0x20) {
        v = madcodec_read_vlc();
        madcodec_add_block_dc_b(src, 0, half, cr, (char)(v - 0x40));
    } else if (mad_decode_block_coefs() != 1) mad_idct_8x8(cr, 8);
    else madcodec_fill_block((unsigned int *)cr, 8);

    /* pack 16 pixel rows; luma rows are 0x40 bytes apart, chroma rows are shared by two */
    pk = ctx;
    for (k = 0; k < 16; k++) {
        mad_pack_clamped_rows((char *)blk + k * 0x40, (char *)cb + (k >> 1) * 0x20, pk);
        pk += half;
    }
}
