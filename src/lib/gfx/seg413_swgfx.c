/* seg413: software gfx pixel helpers (swgfx_*): alpha-blended pixel plot and 4bpp row expansion. Platform library. */
#include "nfs4.h"


/* (v * k + 0x8000) >> 16, the fixed point multiply of the original (imul, shr 16, adc) */
static int fx_mul(int v, int k)
{
    return (v * k + 0x8000) >> 16;   /* v <= 255, k <= 0xff00: no overflow */
}

/* Plots an ARGB pixel with alpha blending, clipped to the rect. 565 surfaces (mode 0) are blended
   in place (alpha < 0x10: nothing, >= 0xfc: replace); other depths go through the pixel helpers. */
/* 0x56e660 */
void swgfx_plot_pixel_blend(int x, int y, unsigned int argb)
{
    unsigned int a;
    int R, G, B, k;

    if (x < g_clip_left || x >= g_clip_right || y < g_clip_top || y >= g_clip_bottom)
        return;
    if (g_surface_bpp == 0x10 && g_fd_nofast == 0) {
        unsigned short *p = (unsigned short *)(*(unsigned char **)&g_fb_base + (g_fd_coltab[x] + g_fd_rowtab[y]));   /* g_fb_base: frame buffer pointer */

        if (argb >= 0x10000000) {
            if (argb < 0xfc000000) {
                unsigned int px = *p;
                unsigned int sum = (((px << 16) | (px & 0xff)) & 0xf800001f) + ((px & 0x7e0) << 8);
                unsigned long long prod = (unsigned long long)sum * ((argb ^ 0xffffffff) >> 24);
                unsigned int lo = (unsigned int)prod, hi = (unsigned int)(prod >> 32);

                argb = argb + (hi << 16) + ((lo >> 5) & 0xff) + ((lo >> 11) & 0xff00);
            }
            *p = (unsigned short)(((argb & 0xf80000) >> 8) + ((argb >> 3) & 0x1f) + ((argb & 0xfc00) >> 5));
        }
        return;
    }
    a = argb >> 24;
    if (a == 0xff) {
        shp_put_pixel(x, y, img_color_to_pixel(argb));
        return;
    }
    if (a != 0) {
        unsigned int dst;
        int A2, R2, G2, B2, anew;

        R = (argb >> 16) & 0xff;
        B = argb & 0xff;
        G = (argb >> 8) & 0xff;
        k = 0x10000 - (int)a * 256;
        dst = shp_pixel_to_argb(vidwnd_get_pixel(x, y));
        A2 = (dst >> 24) & 0xff;
        B2 = dst & 0xff;
        G2 = (dst >> 8) & 0xff;
        R2 = (dst >> 16) & 0xff;
        anew = 0xff - ((0xff - (int)a) * (0xff - A2)) / 0xff;
        R2 = fx_mul(R2, k) + R;
        if (R2 > 0xff) R2 = 0xff;
        G2 = fx_mul(G2, k) + G;
        if (G2 > 0xff) G2 = 0xff;
        B2 = fx_mul(B2, k) + B;
        if (B2 > 0xff) B2 = 0xff;
        shp_put_pixel(x, y, img_color_to_pixel((unsigned int)B2 | ((unsigned int)anew << 24) | ((unsigned int)R2 << 16) | ((unsigned int)G2 << 8)));
    }
}

/* Expands 4bpp source rows into 8bpp through a 16x256 blend table indexed by (nibble << 8 | existing
   destination byte): every output byte is lut[(nibble << 8) | dst byte]. width pixels per row (an odd
   width ends with a 2-byte step), rows rows; src_skip/dst_skip are added after each row (odd width:
   +1 / +2 more). Stack arguments, caller pops (cdecl); eax, ecx, edx are clobbered. */
/* 0x56e8ec */
void swgfx_expand_4bpp_rows(unsigned char *lut, unsigned char *src, unsigned char *dst, int width, int rows, int src_skip, int dst_skip)
{
    int half, cnt;

    if (rows <= 0 || width < 1)
        return;
    half = width >> 1;
    if (width & 1) {
        src_skip += 1;
        dst_skip += 2;
    }
    do {
        cnt = half;
        if (!(width & 1) || cnt != 0) {
            do {
                unsigned int w = lut[((src[1] >> 4) << 8) | dst[2]] << 16;

                w |= lut[((src[1] & 0xf) << 8) | dst[3]] << 24;
                w |= lut[((src[0] >> 4) << 8) | dst[0]];
                w |= lut[((src[0] & 0xf) << 8) | dst[1]] << 8;
                *(unsigned int *)dst = w;
                src += 2;
                dst += 4;
            } while (--cnt > 0);
        }
        if (width & 1) {
            unsigned int w = lut[((src[0] >> 4) << 8) | dst[0]];

            w |= lut[((src[0] & 0xf) << 8) | dst[1]] << 8;
            *(unsigned short *)dst = (unsigned short)w;
        }
        src += src_skip;
        dst += dst_skip;
    } while (--rows != 0);
}
