/* seg302: YUV video frame to 15/16 bpp surface conversion (lookup tables + blit driver). */
#include "nfs4.h"

/* g_fb_base (int in the data block): the frame buffer base pointer (R09a) */
#define FB_BASE (*(char **)&g_fb_base)




/* clamp 2*i+0x81 to 0..255 */
static int yuv_clamp(int i)
{
    int v = i * 2 + 0x81;
    if (v < 0) v = 0;
    else if (v > 0xff) v = 0xff;
    return v;
}

/* builds the Y/U/V contribution tables and the 5/6-bit channel pack tables for 15 or 16 bpp */
/* 0x5559a0 */
void yuv_build_tables(int bpp)
{
    int i, k, v, a, b;
    CC_F32 double d;
    int t1, t2, t3, t4;

    for (i = -0x40; i < 0x40; i++) {
        k = i + 0x40;
        d = (double)i + g_yuv_k0;
        (&g_yuv_t3)[k] = (0x2c800000 + 0x800000 * k + (0x21800 + 0x800 * k)) + (0x71 + k);
        t1 = cc_fistp(d * g_yuv_k1);
        t2 = cc_fistp(d * g_yuv_k2);
        t3 = cc_fistp(d * g_yuv_k3);
        t4 = cc_fistp(d * g_yuv_k4);
        (&g_yuv_t5)[k] = ((t1 & 0x1ff) << 11) + (t2 & 0x1ff);
        (&g_yuv_t7)[k] = ((t3 & 0x1ff) << 23) + ((t4 & 0x1ff) << 11);
    }
    for (i = -0x99, k = 0; i < 0x99; i++, k++) {
        v = yuv_clamp(i);
        a = (v + 4) >> 3;
        b = v >> 3;
        if (a > 0x1f) a = 0x1f;
        if (bpp == 0xf) { a <<= 10; b <<= 26; }
        else            { a <<= 11; b <<= 27; }
        (&g_yuv_r)[k] = a + b;
    }
    for (i = -0x83, k = 0; i < 0x83; i++, k++) {
        v = yuv_clamp(i);
        if (bpp == 0xf) {
            a = (v + 4) >> 3;
            b = v >> 3;
            if (a > 0x1f) a = 0x1f;
        } else {
            a = (v + 2) >> 2;
            b = v >> 2;
            if (a > 0x3f) a = 0x3f;
        }
        (&g_yuv_g)[k] = a * 0x20 + b * 0x200000;
    }
    for (i = -0xb1, k = 0; i < 0xb1; i++, k++) {
        v = yuv_clamp(i);
        a = (v + 4) >> 3;
        b = v >> 3;
        if (a > 0x1f) a = 0x1f;
        (&g_yuv_b)[k] = a + b * 0x10000;
    }
}

/* blits a YUV frame (b = source, c wide, d high, at x,a on the surface) with modes 0..3;
   returns 0, -1 for a bad mode, -2 for a bad depth */
/* 0x555c10 */
int yuv_blit_frame(unsigned int x, int a, void *frame, int c, int d, int mode)
{
    char *b = frame;
    unsigned int buf[640];
    int scale, x0, right, bottom, half, cnt, k, i;
    unsigned int bpp, xx;
    unsigned int *src;

    if (mode == 0) {
        scale = 1;
    } else {
        if (mode != 1 && mode != 2 && mode != 3)
            return -1;
        scale = 2;
    }
    bpp = g_surface_bpp;
    if (bpp != 0xf && bpp != 0x10)
        return -2;
    if (bpp != g_yuv_bpp_cached) {
        yuv_build_tables(bpp);
        g_yuv_bpp_cached = bpp;
    }
    xx = (x & 0xfffffffe) | (((unsigned int)(uintptr_t)(FB_BASE + g_fd_coltab[0] + g_fd_rowtab[0]) & 3) >> 1);
    right = (int)xx + scale * c;
    bottom = a + d * scale;
    half = c / 2;
    x0 = (int)xx;
    if (x0 < g_clip_left) {
        k = (scale * 2 - 1 + (g_clip_left - x0)) / (scale * 2);
        x0 += scale * 2 * k;
        b += k * 4;
    }
    if (right > g_clip_right) right = g_clip_right;
    if (a < g_clip_top) {
        k = (scale - 1 + (g_clip_top - a)) / scale;
        a += scale * k;
        b += k * half * 4;
    }
    if (bottom > g_clip_bottom) bottom = g_clip_bottom;
    cnt = (right - x0) / (scale * 2);
    if (cnt > 1) {
        src = (unsigned int *)b;
        if (mode == 0) {
            for (; a < bottom; a++) {
                yuv_row_to_rgb16((unsigned int *)b,
                                 (unsigned int *)(FB_BASE + g_fd_coltab[x0] + g_fd_rowtab[a]), cnt);
                b += half * 4;
            }
        } else if (mode == 3) {
            i = a;
            if (a < bottom) {
                do {
                    yuv_rgb_upscale2x_row(src, buf, cnt - 1);
                    k = g_fd_rowtab[i];
                    i += 2;
                    yuv_row_to_rgb16(buf, (unsigned int *)(FB_BASE + g_fd_coltab[x0] + k), cnt * 2 - 2);
                    src += half;
                } while (i < bottom);
            }
            if ((bottom - a) * (right - x0) > 0x25800 && vid_update_hooked_or_ddraw() == 0)
                return 0;
            i = a + 1;
            if (i < bottom - 1) {
                do {
                    yuv_rgb_upscale2x_avg_row((int *)b, (int *)(b + half * 4), buf, cnt - 1);
                    k = g_fd_rowtab[i];
                    i += 2;
                    yuv_row_to_rgb16(buf, (unsigned int *)(FB_BASE + g_fd_coltab[x0] + k), cnt * 2 - 2);
                    b += half * 4;
                } while (i < bottom - 1);
            }
            return 0;
        } else {
            for (i = a; i < bottom; i += 2) {
                yuv_row_to_rgb32(src, (int *)(FB_BASE + g_fd_coltab[x0] + g_fd_rowtab[i]), cnt);
                src += half;
            }
            if (mode == 2) {
                unsigned int *row;
                if ((right - x0) * (bottom - a) > 0x25800 && vid_update_hooked_or_ddraw() == 0)
                    return 0;
                i = a + 1;
                row = (unsigned int *)b;
                if (i < bottom - 1) {
                    do {
                        unsigned int *next;
                        k = g_fd_rowtab[i];
                        i += 2;
                        next = row + half;
                        yuv_rows_avg_to_rgb32((int *)row, (int *)next,
                                              (int *)(FB_BASE + g_fd_coltab[x0] + k), cnt);
                        row = next;
                    } while (i < bottom - 1);
                    return 0;
                }
            }
        }
    }
    return 0;
}
