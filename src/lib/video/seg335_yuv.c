/* seg335: YUV row converters (hand-written integer asm in the original; Watcom runtime part is not recompiled). */
#include "nfs4.h"

/* the original keeps its loop counter and the previous averaged pixel in these globals */

/* packs a summed YUV value into an RGB pixel through the three channel tables */
static unsigned int yuv_pack(unsigned int s)
{
    return (&g_yuv_r)[s >> 23] + (&g_yuv_g)[(s >> 11) & 0x1ff] + (&g_yuv_b)[s & 0x1ff];
}

/* two pixels from the pair (s0, s1) for the 2x horizontal upscale: out[0], out[1] */
static void yuv_up2(unsigned int s0, unsigned int s1, unsigned int *out)
{
    unsigned int hi = (s0 << 8) & 0x7f000000;
    unsigned int mid = (((s1 & 0x7f7f) | hi | ((s1 >> 8) & 0x7f0000)) + s0) >> 1;
    out[1] = (mid & 0x7f7f7f) | hi;
    out[0] = (s0 & 0x7f007f7f) | ((mid >> 8) & 0x7f0000);
}

/* each source dword = Y1 V Y0... packed pixel pair -> two 16-bit pixels in one dword */
/* 0x56070c */
void yuv_row_to_rgb16(unsigned int *src, unsigned int *dst, int count)
{
    unsigned int p, uv, s1, s2, o1, o2;

    g_yuv_counter = count;
    do {
        p = *src++;
        uv = (&g_yuv_t7)[p & 0xff] + (&g_yuv_t5)[(p >> 8) & 0xff];
        s1 = (&g_yuv_t3)[p >> 24] + uv;
        s2 = (&g_yuv_t3)[(p >> 16) & 0xff] + uv;
        o1 = yuv_pack(s1);
        o2 = yuv_pack(s2);
        g_yuv_counter--;
        *dst++ = (o2 & 0xffff0000) | (o1 & 0xffff);
    } while (g_yuv_counter != 0);
}

/* same, two 32-bit pixels per source dword */
/* 0x5607df */
void yuv_row_to_rgb32(unsigned int *src, int *dst, int count)
{
    unsigned int p, uv, s1, s2;

    g_yuv_counter = count;
    do {
        p = *src++;
        uv = (&g_yuv_t7)[p & 0xff] + (&g_yuv_t5)[(p >> 8) & 0xff];
        s1 = (&g_yuv_t3)[p >> 24] + uv;
        s2 = (&g_yuv_t3)[(p >> 16) & 0xff] + uv;
        dst[0] = (int)yuv_pack(s1);
        g_yuv_counter--;
        dst[1] = (int)yuv_pack(s2);
        dst += 2;
    } while (g_yuv_counter != 0);
}

/* averages two source rows (per-byte halving), then converts like yuv_row_to_rgb32 */
/* 0x5608a6 */
void yuv_rows_avg_to_rgb32(int *row_a, int *row_b, int *dst, int count)
{
    unsigned int p, uv, s1, s2;

    g_yuv_counter = count;
    do {
        p = (((unsigned int)*row_a++ + (unsigned int)*row_b++) >> 1) & 0x7f7f7f7f;
        uv = (&g_yuv_t7)[p & 0xff] + (&g_yuv_t5)[(p >> 8) & 0xff];
        s1 = (&g_yuv_t3)[p >> 24] + uv;
        s2 = (&g_yuv_t3)[(p >> 16) & 0xff] + uv;
        dst[0] = (int)yuv_pack(s1);
        g_yuv_counter--;
        dst[1] = (int)yuv_pack(s2);
        dst += 2;
    } while (g_yuv_counter != 0);
}

/* horizontal 2x upscale of an RGB row (reads count+1 source dwords, writes 2*count) */
/* 0x560982 */
void yuv_rgb_upscale2x_row(unsigned int *src, unsigned int *dst, int count)
{
    do {
        yuv_up2(src[0], src[1], dst);
        src++;
        dst += 2;
        count--;
    } while (count != 0);
}

/* same, on the per-byte average of two rows */
/* 0x5609de */
void yuv_rgb_upscale2x_avg_row(int *row_a, int *row_b, unsigned int *dst, int count)
{
    unsigned int prev, cur;

    g_yuv_counter = count;
    prev = (((unsigned int)*row_a++ + (unsigned int)*row_b++) >> 1) & 0x7f7f7f7f;
    g_yuv_prev = prev;
    do {
        cur = (((unsigned int)*row_a++ + (unsigned int)*row_b++) >> 1) & 0x7f7f7f7f;
        prev = g_yuv_prev;
        g_yuv_prev = cur;
        yuv_up2(prev, cur, dst);
        dst += 2;
        g_yuv_counter--;
    } while (g_yuv_counter != 0);
}

/* brightens (x*2 - x/4 + 0x10 per byte) and swaps the outer bytes; two pixels per iteration */
/* 0x560a7c */
void yuv_rgb_brighten_swap_rb_row(unsigned int *src, unsigned int *dst, int count)
{
    unsigned int v;

    do {
        v = *src++;
        v = v * 2 - ((v >> 2) & 0x1f1f1f1f) + 0x10101010;
        *dst++ = (v & 0x00ffff00) | (v >> 24) | (v << 24);
        v = *src++;
        v = v * 2 - ((v >> 2) & 0x1f1f1f1f) + 0x10101010;
        *dst++ = (v & 0x00ffff00) | (v >> 24) | (v << 24);
        count -= 2;
    } while (count > 0);
}
