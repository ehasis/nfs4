/* seg172: texture helpers (texture_*): image alpha classification, scaling/format converters between the
   FSH image tags (0x6d 4444, 0x78 565, 0x7a 4bpp, 0x7b 8-bit palette, 0x7d 8888, 0x7e 1555) and the
   texture formats of the video driver, texture loading by name and the sfx texture set. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* 256-entry RGBA palette (4 bytes per entry, B G R A) used by the 8-bit palette converters */
/* palette handed to the video driver together with 8-bit paletted textures */
/* running index handed out to textures without the additive flag */

/* THRASH driver entry points (stdcall, all arguments on the stack) */
typedef char *(__stdcall *about_fn)(void);
typedef int (__stdcall *talloc_fn)(int, int, int, int, int);
typedef void (__stdcall *tupdate_fn)(int, void *, void *);

/* image header: tag byte at +0, width (short) at +4, height (short) at +6, pixels at +0x10 */
#define IMG_W(img) (*(short *)((char *)(img) + 4))
#define IMG_H(img) (*(short *)((char *)(img) + 6))

/* returns 8 for format 2, 32 for format 6, 16 otherwise */
/* 0x5300e0 */
int texture_format_bits_per_pixel(unsigned int fmt)
{
    int bits = 16;

    if (fmt == 2)
        bits = 8;
    else if (fmt == 6)
        bits = 32;
    return bits;
}

/* alpha class of 4444 pixels: 0 all opaque, 1 some fully transparent (none partial), 2 partial alpha */
/* 0x530120 */
int texture_classify_alpha_4444(unsigned short *px, int a, int b)
{
    int found = 0, i, j;

    for (i = 0; i < a; i++)
        for (j = 0; j < b; j++, px++) {
            unsigned int alpha = *px & 0xf000;

            if (alpha == 0xf000)
                continue;
            if (alpha == 0) {
                found = 1;
                continue;
            }
            return 2;
        }
    return found ? 1 : 0;
}

/* alpha class of 8888 pixels: 0 all opaque, 1 some fully transparent (none partial), 2 partial alpha */
/* 0x5301b0 */
int texture_classify_alpha_8888(unsigned int *px, int a, int b)
{
    int found = 0, i, j;

    for (i = 0; i < a; i++)
        for (j = 0; j < b; j++, px++) {
            unsigned int alpha = *px & 0xff000000;

            if (alpha == 0xff000000)
                continue;
            if (alpha == 0) {
                found = 1;
                continue;
            }
            return 2;
        }
    return found ? 1 : 0;
}

/* 1 if a packed 4bpp image has a zero nibble. Original bug kept: the inner loop condition
   ((w&1) > j ? w+1 : w) is only tested for non-zero, so the scan never leaves the row loop's first
   row unless w == 0 (then every row ends at once): it runs over the data until a zero nibble. */
/* 0x530240 */
int texture_has_zero_nibble_4bpp(unsigned char *p, int w, int h)
{
    int i, j;

    for (i = 0; i < h; i++)
        for (j = 0; ((w & 1) > j ? w + 1 : w) != 0; j += 2, p++)
            if ((*p & 0x0f) == 0 || (*p & 0xf0) == 0)
                return 1;
    return 0;
}

/* 8-bit indexed image: 1 if any texel is index 0xff or has palette alpha 0, 2 if partial alpha, else 0 */
/* 0x5302b0 */
int texture_classify_alpha_8bit_palette(unsigned char *p, int a, int b)
{
    int found = 0, i, j;

    if (g_clut_ptr == 0)
        return 2;
    for (i = 0; i < a; i++)
        for (j = 0; j < b; j++, p++) {
            unsigned char alpha;

            if (*p == 0xff) {
                found = 1;
                continue;
            }
            alpha = g_clut_ptr[*p * 4 + 3];
            if (alpha == 0) {
                found = 1;
                continue;
            }
            if (alpha < 0xff)
                return 2;
        }
    return found ? 1 : 0;
}

/* 1 if any 1555 pixel has the alpha bit clear */
/* 0x530360 */
int texture_has_transparent_1555(unsigned short *px, int a, int b)
{
    int i, j;

    for (i = 0; i < a; i++)
        for (j = 0; j < b; j++, px++)
            if ((((unsigned char *)px)[1] & 0x80) == 0)
                return 1;
    return 0;
}

/* 1 if any 565 pixel is one of the green colour keys 0x07c0 / 0x07e0 */
/* 0x5303c0 */
int texture_has_colorkey_565(unsigned short *px, int a, int b)
{
    int i, j;

    for (i = 0; i < a; i++)
        for (j = 0; j < b; j++, px++)
            if (*px == 0x07c0 || *px == 0x07e0)
                return 1;
    return 0;
}

/* nearest-neighbour copy of 4444 pixels; *flag = 1 if a pixel has alpha nibble 0 */
/* 0x530430 */
void texture_scale_4444_to_4444(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int y, x;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (y = 0; y < dsth; y++) {
        unsigned short *row;

        xpos = 0.0f;
        row = src + (int)(y * ys) * srcw;
        for (x = 0; x < dstw; x++) {
            if ((((unsigned char *)&row[(int)xpos])[1] & 0xf0) == 0)
                *flag = 1;
            *dst++ = row[(int)xpos];
            xpos = xpos + xs;
        }
    }
}

/* nearest-neighbour copy of 8888 pixels. Original bug kept: the alpha test compares the masked
   alpha (a multiple of 0x1000000) with 0xff, so *flag is always set when a pixel is copied. */
/* 0x530530 */
void texture_scale_8888_to_8888(unsigned int *dst, unsigned int *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int y, x;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (y = 0; y < dsth; y++) {
        unsigned int *row;

        xpos = 0.0f;
        row = src + (int)(y * ys) * srcw;
        for (x = 0; x < dstw; x++) {
            if ((row[(int)xpos] & 0xff000000) != 0xff)
                *flag = 1;
            *dst++ = row[(int)xpos];
            xpos = xpos + xs;
        }
    }
}

/* nearest-neighbour copy of 8-bit texels; *flag = 1 if a texel is 0xff (transparent index) */
/* 0x530630 */
void texture_scale_8bit_to_8bit(unsigned char *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int y, x;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (y = 0; y < dsth; y++) {
        unsigned char *row;

        xpos = 0.0f;
        row = src + (int)(y * ys) * srcw;
        for (x = 0; x < dstw; x++) {
            if (row[(int)xpos] == 0xff)
                *flag = 1;
            *dst++ = row[(int)xpos];
            xpos = xpos + xs;
        }
    }
}

/* nearest-neighbour copy of 565 pixels (flag only cleared) */
/* 0x530720 */
void texture_scale_565_to_565(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int y, x;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (y = 0; y < dsth; y++) {
        unsigned short *row;

        xpos = 0.0f;
        row = src + (int)(y * ys) * srcw;
        for (x = 0; x < dstw; x++) {
            *dst++ = row[(int)xpos];
            xpos = xpos + xs;
        }
    }
}

/* nearest-neighbour copy of 1555 pixels; *flag = 1 if a pixel has the alpha bit clear */
/* 0x5307f0 */
void texture_scale_1555_to_1555(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int y, x;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (y = 0; y < dsth; y++) {
        unsigned short *row;

        xpos = 0.0f;
        row = src + (int)(y * ys) * srcw;
        for (x = 0; x < dstw; x++) {
            if ((((unsigned char *)&row[(int)xpos])[1] & 0x80) == 0)
                *flag = 1;
            *dst++ = row[(int)xpos];
            xpos = xpos + xs;
        }
    }
}

/* 16-bit copy: plain copy when the sizes match, else nearest-neighbour scaling */
/* 0x5308f0 */
void texture_copy_or_scale_16bpp(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth)
{
    CC_F32 float xs, ys, xpos;
    int y, x;

    if (srcw == dstw && srch == dsth) {
        memcpy(dst, src, srcw * srch * 2);
        return;
    }
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (y = 0; y < dsth; y++) {
        unsigned short *row;

        xpos = 0.0f;
        row = src + (int)(y * ys) * srcw;
        for (x = 0; x < dstw; x++) {
            *dst++ = row[(int)xpos];
            xpos = xpos + xs;
        }
    }
}

/* 4bpp (high nibble first, rows padded to bytes) -> 1555 grey ramp; nibble 0 -> 0 and *flag = 1.
   Copies min(srcw,dstw) texels per row and skips dstw-srcw output texels. */
/* 0x5309f0 */
void texture_convert_4bpp_to_1555(unsigned short *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    int t = (srcw & 1) ? srcw + 1 : srcw;
    int stride = t / 2;
    int row, col, n;

    (void)dsth;     /* unused (the original returns it in EAX) */
    *flag = 0;
    n = srcw >= dstw ? dstw : srcw;
    for (row = 0; row < srch; row++) {
        unsigned char *rp = src + row * stride;

        for (col = 0; n > col; col++) {
            unsigned char v = (col & 1) ? (rp[col / 2] & 0x0f) : ((rp[col / 2] & 0xf0) >> 4);

            if (v != 0) {
                unsigned char a = (unsigned char)(v * 2);

                *dst++ = (unsigned short)((a << 10) | 0x8000 | (a << 5) | a);
            } else {
                *flag = 1;
                *dst++ = 0;
            }
        }
        if (dstw > srcw)
            dst += dstw - srcw;
    }
}

/* 4bpp -> 565 grey ramp; nibble 0 -> 0 and *flag = 1. Original bug kept: the scaled x position is
   accumulated but the nibble is read at the unscaled column. */
/* 0x530b40 */
void texture_scale_4bpp_to_565(unsigned short *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    int t = (srcw & 1) ? srcw + 1 : srcw;
    int stride = t / 2;
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned char *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * stride;
        for (col = 0; col < dstw; col++) {
            unsigned char v = (col & 1) ? (rp[col / 2] & 0x0f) : ((rp[col / 2] & 0xf0) >> 4);

            if (v != 0) {
                unsigned char r = (unsigned char)(v * 2), g = (unsigned char)(v << 2), b = (unsigned char)(v * 2);

                *dst++ = (unsigned short)((r << 11) | (g << 5) | b);
            } else {
                *flag = 1;
                *dst++ = 0;
            }
            xpos = xpos + xs;
        }
    }
}

/* 4bpp -> 4444: nibble v -> (v << 12) | 0xfff (the nibble is the alpha), nibble 0 -> 0; *flag = 1 */
/* 0x530cb0 */
void texture_convert_4bpp_to_4444(unsigned short *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    int t = (srcw & 1) ? srcw + 1 : srcw;
    int stride = t / 2;
    int row, col;

    (void)dstw;     /* unused (the original returns it in EAX) */
    (void)dsth;
    *flag = 1;
    for (row = 0; row < srch; row++) {
        unsigned char *rp = src + row * stride;

        for (col = 0; col < srcw; col++) {
            unsigned char v = (col & 1) ? (rp[col / 2] & 0x0f) : ((rp[col / 2] & 0xf0) >> 4);

            if (v != 0)
                *dst++ = (unsigned short)((v << 12) | 0x0fff);
            else
                *dst++ = 0;
        }
    }
}

/* 4bpp -> 8888: nibble v -> alpha (v | v << 4), white; nibble 0 -> 0; *flag = 1 */
/* 0x530de0 */
void texture_convert_4bpp_to_8888(unsigned int *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    int t = (srcw & 1) ? srcw + 1 : srcw;
    int stride = t / 2;
    int row, col;

    (void)dstw;     /* unused (the original returns it in EAX) */
    (void)dsth;
    *flag = 1;
    for (row = 0; row < srch; row++) {
        unsigned char *rp = src + row * stride;

        for (col = 0; col < srcw; col++) {
            unsigned char v = (col & 1) ? (rp[col / 2] & 0x0f) : ((rp[col / 2] & 0xf0) >> 4);

            if (v != 0) {
                unsigned char a = (unsigned char)(v | (v << 4));

                *dst++ = ((unsigned int)a << 24) | 0x00ffffff;
            } else {
                *dst++ = 0;
            }
        }
    }
}

/* 8-bit paletted -> 1555 (palette >> 3 per channel, alpha bit from A >> 7), sampled with integer
   steps (round-to-nearest ratios, bare fistp); *flag = 1 if any alpha bit is set. No palette: nothing. */
/* 0x530f20 */
void texture_convert_8bit_palette_to_1555(unsigned short *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    unsigned char *pal;
    unsigned char *rowbase, *p;
    int xstep, ystep, row, col;

    *flag = 0;
    pal = g_clut_ptr;
    if (pal == 0)
        return;
    xstep = cc_fistp((double)srcw / (double)dstw);
    ystep = cc_fistp((double)srch / (double)dsth * (double)srcw);
    rowbase = src;
    p = src;
    for (row = 0; row < dsth; row++) {
        p = rowbase;
        for (col = 0; col < dstw; col++) {
            unsigned char idx = *p;
            unsigned char a = (unsigned char)(((unsigned int)pal[idx * 4 + 3] >> 7) & 1);
            unsigned char r = (unsigned char)(((unsigned int)pal[idx * 4 + 2] >> 3) & 0x1f);
            unsigned char g = (unsigned char)(((unsigned int)pal[idx * 4 + 1] >> 3) & 0x1f);
            unsigned char b = (unsigned char)(((unsigned int)pal[idx * 4] >> 3) & 0x1f);

            *dst++ = (unsigned short)((a << 15) | (r << 10) | (g << 5) | b);
            if (a)
                *flag = 1;
            p += xstep;
        }
        rowbase += ystep;
    }
}

/* 8-bit paletted -> 565 (nearest scaling); no palette: nothing */
/* 0x5310b0 */
void texture_convert_8bit_palette_to_565(unsigned short *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    unsigned char *pal;
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    pal = g_clut_ptr;
    if (pal == 0)
        return;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned char *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            unsigned char r = (unsigned char)(pal[rp[(int)xpos] * 4 + 2] >> 3);
            unsigned char g = (unsigned char)(pal[rp[(int)xpos] * 4 + 1] >> 2);
            unsigned char b = (unsigned char)(pal[rp[(int)xpos] * 4] >> 3);

            *dst++ = (unsigned short)((r << 11) | (g << 5) | b);
            xpos = xpos + xs;
        }
    }
}

/* 8-bit paletted -> 4444; index 0xff -> 0 and *flag = 1; *flag = 1 if alpha != 0xf */
/* 0x531220 */
void texture_convert_8bit_palette_to_4444(unsigned short *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    unsigned char *pal;
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    pal = g_clut_ptr;
    if (pal == 0)
        return;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned char *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0xff) {
                *flag = 1;
                *dst++ = 0;
            } else {
                unsigned char r = (unsigned char)(pal[rp[(int)xpos] * 4 + 2] >> 4);
                unsigned char g = (unsigned char)(pal[rp[(int)xpos] * 4 + 1] >> 4);
                unsigned char b = (unsigned char)(pal[rp[(int)xpos] * 4] >> 4);
                unsigned char a = (unsigned char)(pal[rp[(int)xpos] * 4 + 3] >> 4);

                *dst++ = (unsigned short)((a << 12) | (r << 8) | (g << 4) | b);
                if (a != 0x0f)
                    *flag = 1;
            }
            xpos = xpos + xs;
        }
    }
}

/* 8-bit paletted -> 8888; index 0xff -> 0 and *flag = 1; *flag = 1 if alpha != 0xff */
/* 0x531400 */
void texture_convert_8bit_palette_to_8888(unsigned int *dst, unsigned char *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    unsigned char *pal;
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    pal = g_clut_ptr;
    if (pal == 0)
        return;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned char *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0xff) {
                *flag = 1;
                *dst++ = 0;
            } else {
                unsigned char r = pal[rp[(int)xpos] * 4 + 2];
                unsigned char g = pal[rp[(int)xpos] * 4 + 1];
                unsigned char b = pal[rp[(int)xpos] * 4];
                unsigned char a = pal[rp[(int)xpos] * 4 + 3];

                *dst++ = ((unsigned int)a << 24) | ((unsigned int)r << 16) | ((unsigned int)g << 8) | b;
                if (a != 0xff)
                    *flag = 1;
            }
            xpos = xpos + xs;
        }
    }
}

/* 8888 -> 4444 (top nibble of each channel; source column = col * xscale, not accumulated); colour keys 0xff00f800 / 0xff00fb00 -> 0 and *flag = 1;
   *flag = 1 if the alpha nibble is not 0xf */
/* 0x5315d0 */
void texture_convert_8888_to_4444(unsigned short *dst, unsigned int *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned int *rp;

        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            unsigned int px = rp[(int)(col * xs)];

            if (px == 0xff00f800 || px == 0xff00fb00) {
                *flag = 1;
                *dst++ = 0;
            } else {
                unsigned int a = (px & 0xf0000000) >> 16;
                unsigned int r = (px & 0x00f00000) >> 12;
                unsigned int g = (px & 0x0000f000) >> 8;
                unsigned int b = (px & 0x000000f0) >> 4;

                *dst++ = (unsigned short)(a | r | g | b);
                if (a != 0xf000)
                    *flag = 1;
            }
        }
    }
}

/* 8888 -> 565 with every channel multiplied by alpha; colour keys 0xff00f800 / 0xff00fb00 -> 0, *flag = 1 */
/* 0x531730 */
void texture_convert_8888_to_565_premul(unsigned short *dst, unsigned int *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned int *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0xff00f800 || rp[(int)xpos] == 0xff00fb00) {
                *flag = 1;
                *dst++ = 0;
            } else {
                unsigned int a = (rp[(int)xpos] & 0xff000000) >> 24;
                unsigned int r = ((rp[(int)xpos] & 0x00ff0000) * a) >> 27;
                unsigned int g = ((rp[(int)xpos] & 0x0000ff00) * a) >> 18;
                unsigned int b = ((rp[(int)xpos] & 0x000000ff) * a) >> 11;

                *dst++ = (unsigned short)((r << 11) | (g << 5) | b);
            }
            xpos = xpos + xs;
        }
    }
}

/* 8888 -> 1555 (alpha = top bit); a transparent pixel becomes 0 and sets *flag; colour keys likewise */
/* 0x5318f0 */
void texture_convert_8888_to_1555(unsigned short *dst, unsigned int *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned int *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0xff00f800 || rp[(int)xpos] == 0xff00fb00) {
                *flag = 1;
                *dst++ = 0;
            } else {
                unsigned int a = (rp[(int)xpos] & 0x80000000) >> 31;
                unsigned int r = (rp[(int)xpos] & 0x00f80000) >> 19;
                unsigned int g = (rp[(int)xpos] & 0x0000f800) >> 11;
                unsigned int b = (rp[(int)xpos] & 0x000000f8) >> 3;

                *dst = (unsigned short)((a << 15) | (r << 10) | (g << 5) | b);
                if ((unsigned short)a == 0) {
                    *dst = (unsigned short)a;
                    *flag = 1;
                }
                dst++;
            }
            xpos = xpos + xs;
        }
    }
}

/* 565 -> 1555 (keeps the upper 5 green bits, alpha set); green keys 0x07c0 / 0x07e0 -> 0 and *flag = 1 */
/* 0x531ac0 */
void texture_convert_565_to_1555(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned short *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0x07c0 || rp[(int)xpos] == 0x07e0) {
                *dst++ = 0;
                *flag = 1;
            } else {
                int r = (rp[(int)xpos] & 0xf800) >> 11;
                int g = (rp[(int)xpos] & 0x07c0) >> 6;
                int b = rp[(int)xpos] & 0x1f;

                *dst++ = (unsigned short)((r << 10) | 0x8000 | (g << 5) | b);
            }
            xpos = xpos + xs;
        }
    }
}

/* 565 -> 4444 (red/green/blue reduced to 4 bits the way the original does it); green keys -> 0 */
/* 0x531c50 */
void texture_convert_565_to_4444(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned short *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0x07c0 || rp[(int)xpos] == 0x07e0) {
                *dst++ = 0;
                *flag = 1;
            } else {
                int r = (rp[(int)xpos] & 0x7800) >> 11;
                int g = (rp[(int)xpos] & 0x03c0) >> 6;
                int b = rp[(int)xpos] & 0x0f;

                *dst++ = (unsigned short)((r << 8) | 0xf000 | (g << 4) | b);
            }
            xpos = xpos + xs;
        }
    }
}

/* 565 -> 8888 (opaque; channel extraction as in the original); green keys -> 0 and *flag = 1 */
/* 0x531de0 */
void texture_convert_565_to_8888(unsigned int *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned short *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0x07c0 || rp[(int)xpos] == 0x07e0) {
                *dst++ = 0;
                *flag = 1;
            } else {
                unsigned short r = (unsigned short)((rp[(int)xpos] & 0xf800) >> 8);
                unsigned short g = (unsigned short)((rp[(int)xpos] & 0x0fc0) >> 3);
                unsigned short b = (unsigned short)((rp[(int)xpos] & 0x1f) << 3);

                *dst++ = ((unsigned int)r << 16) | 0xff000000 | ((unsigned int)g << 8) | b;
            }
            xpos = xpos + xs;
        }
    }
}

/* 1555 -> 565; keys 0x83e0 / 0x83c0 -> 0 and *flag = 1 */
/* 0x531f80 */
void texture_convert_1555_to_565(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned short *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0x83e0 || rp[(int)xpos] == 0x83c0) {
                *dst++ = 0;
                *flag = 1;
            } else {
                int r = (rp[(int)xpos] & 0x7c00) >> 10;
                int g = (rp[(int)xpos] & 0x03e0) >> 4;
                int b = rp[(int)xpos] & 0x1f;

                *dst++ = (unsigned short)((r << 11) | (g << 5) | b);
            }
            xpos = xpos + xs;
        }
    }
}

/* 1555 -> 4444 (alpha forced to 0xf); keys 0x83e0 / 0x83c0 -> 0 and *flag = 1 */
/* 0x532110 */
void texture_convert_1555_to_4444(unsigned short *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned short *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0x83e0 || rp[(int)xpos] == 0x83c0) {
                *dst++ = 0;
                *flag = 1;
            } else {
                int r = (rp[(int)xpos] & 0x7c00) >> 11;
                int g = (rp[(int)xpos] & 0x03e0) >> 6;
                int b = (rp[(int)xpos] & 0x1f) >> 1;

                *dst++ = (unsigned short)((r << 8) | 0xf000 | (g << 4) | b);
            }
            xpos = xpos + xs;
        }
    }
}

/* 1555 -> 8888 (opaque); keys 0x83e0 / 0x83c0 -> 0 and *flag = 1 */
/* 0x5322b0 */
void texture_convert_1555_to_8888(unsigned int *dst, unsigned short *src, int srcw, int srch, int dstw, int dsth, int *flag)
{
    CC_F32 float xs, ys, xpos;
    int row, col;

    *flag = 0;
    xs = (float)srcw / (float)dstw;
    ys = (float)srch / (float)dsth;
    for (row = 0; row < dsth; row++) {
        unsigned short *rp;

        xpos = 0.0f;
        rp = src + (int)(row * ys) * srcw;
        for (col = 0; col < dstw; col++) {
            if (rp[(int)xpos] == 0x83e0 || rp[(int)xpos] == 0x83c0) {
                *dst++ = 0;
                *flag = 1;
            } else {
                unsigned short r = (unsigned short)((rp[(int)xpos] & 0x7c00) >> 7);
                unsigned short g = (unsigned short)((rp[(int)xpos] & 0x03e0) >> 2);
                unsigned short b = (unsigned short)((rp[(int)xpos] & 0x1f) << 3);

                *dst++ = ((unsigned int)r << 16) | 0xff000000 | ((unsigned int)g << 8) | b;
            }
            xpos = xpos + xs;
        }
    }
}

/* image tag 0x7b (8-bit) -> tag 0x6d (4444) through a 256-entry ARGB table; index 0xff -> 0 */
/* 0x532450 */
void texture_expand_8bit_palette_to_4444(unsigned int *image, unsigned short *dst, unsigned int *table)
{
    unsigned char *data = (unsigned char *)image + 0x10;
    int n = IMG_W(image) * IMG_H(image);
    int i;

    for (i = 0; i < n; i++) {
        unsigned int c = table[*data];

        if (*data == 0xff)
            *dst = 0;
        else
            *dst = (unsigned short)((((int)(c & 0x00f00000)) >> 12) | 0x8000 | (((int)(c & 0x0000f000)) >> 8) | (((int)(c & 0x000000f0)) >> 4));
        data++;
        dst++;
    }
    *(unsigned char *)image = 0;
    *(unsigned char *)image |= 0x6d;
}

/* in-place 1555 (tag 0x7e) -> 4444 (tag 0x6d); transparent pixels become 0; other tags: untouched */
/* 0x532510 */
void texture_convert_1555_to_4444_inplace(unsigned int *image)
{
    int n = IMG_W(image) * IMG_H(image);
    unsigned short *px = (unsigned short *)((char *)image + 0x10);
    int i;

    if ((*image & 0xff) != 0x7e)
        return;
    for (i = 0; i < n; i++) {
        int v = px[i];

        if (v & 0x8000)
            px[i] = (unsigned short)((((v + 0x400) >> 3) & 0xf00) | 0x8000 | (((v + 0x20) >> 2) & 0xf0) | (((v + 1) >> 1) & 0xf));
        else
            px[i] = 0;
    }
    *(unsigned char *)image = 0;
    *(unsigned char *)image |= 0x6d;
}

/* blurs the opaque pixels of a 1555 image (tag 0x7e) with its 4 opaque neighbours (centre weight 8,
   neighbours 1), writing through 'scratch' and copying the result back */
/* 0x5325e0 */
void texture_blur_1555_opaque_pixels(unsigned int *image, unsigned int *scratch)
{
    int w = IMG_W(image);
    int h = IMG_H(image);
    unsigned short *src = (unsigned short *)((char *)image + 0x10);
    unsigned short *dst = (unsigned short *)scratch;
    int y, x;

    if ((*image & 0xff) != 0x7e)
        return;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++, src++, dst++) {
            int v = *src;

            if (v & 0x8000) {
                int b = (v & 0x1f) << 5;
                int g = v & 0x3e0;
                int r = (v & 0x7c00) >> 5;
                int cnt = 0x20;

                if (y > 0) {
                    v = src[-w];
                    if (v & 0x8000) {
                        b += (v & 0x1f) << 2;
                        g += (v & 0x3e0) >> 3;
                        r += (v & 0x7c00) >> 8;
                        cnt += 4;
                    }
                }
                if (h - 1 > y) {
                    v = src[w];
                    if (v & 0x8000) {
                        b += (v & 0x1f) << 2;
                        g += (v & 0x3e0) >> 3;
                        r += (v & 0x7c00) >> 8;
                        cnt += 4;
                    }
                }
                if (x > 0) {
                    v = src[-1];
                    if (v & 0x8000) {
                        b += (v & 0x1f) << 2;
                        g += (v & 0x3e0) >> 3;
                        r += (v & 0x7c00) >> 8;
                        cnt += 4;
                    }
                }
                if (w - 1 > x) {
                    v = src[1];
                    if (v & 0x8000) {
                        b += (v & 0x1f) << 2;
                        g += (v & 0x3e0) >> 3;
                        r += (v & 0x7c00) >> 8;
                        cnt += 4;
                    }
                }
                v = ((r / cnt) << 10) | 0x8000 | ((g / cnt) << 5) | (b / cnt);
            }
            *dst = (unsigned short)v;
        }
    }
    memcpy((char *)image + 0x10, scratch, w * h * 2);
}

/* converts the FSH image 'src' to a texture format: picks the destination format *fmt from the
   driver capabilities (THRASH about table) and the image's alpha class, clamps/scales the size
   ('size' = max texture size, 0 = keep) and runs the matching converter into 'dst' (+0x10).
   Sets the destination width/height; *flag is set by the converters when transparency was found. */
/* 0x532920 */
void texture_convert_image_to_texture_format(void *dst, unsigned int *src, unsigned int *out, int size, int *fmt)
{
    int *flag = (int *)out;     /* EBX: converter flag (NULL ok); sigfix seg173 calls it 'out' */
    char fake[0x104];       /* stand-in caps when the driver gives none (only 4 fields set; rest is stack junk) */
    char *caps;
    unsigned int *tab;
    int dummy_flag;
    int srcw = IMG_W(src), srch = IMG_H(src);
    int dw, dh;
    int kind = 0;           /* 1 4bpp, 2 8bit, 3 1555, 4 565, 6 8888, 7 4444 (0 for unknown tags: junk in the original) */
    unsigned int cls = 0;   /* alpha class: 0 opaque, 1 colour-key/transparent, 2 partial alpha */
    unsigned char *sp = (unsigned char *)src + 0x10;
    unsigned char *dp = (unsigned char *)dst + 0x10;

#define CAP(o) (*(int *)(caps + (o)))
    caps = (char *)((about_fn)p_THRASH_about)();
    if (flag == 0)
        flag = &dummy_flag;
    if (*fmt != 3 && *fmt != 4 && *fmt != 7 && *fmt != 6 && *fmt != 0)
        *fmt = 0;
    if (caps == 0) {
        caps = fake;
        CAP(0x1c) = 2;
        CAP(0x10) = CAP(0x1c);
        CAP(0x20) = 0x100;
        CAP(0x14) = CAP(0x20);
    }
    if (size != 0) {
        int lo = CAP(0x10) > CAP(0x1c) ? CAP(0x10) : CAP(0x1c);
        int hi = CAP(0x14) < CAP(0x20) ? CAP(0x14) : CAP(0x20);
        int v = (short)hi < size ? (short)hi : size;

        while ((short)v > srcw && (short)v >= (short)lo)
            v = (short)v >> 1;
        if ((short)v < (short)lo)
            v = lo;
        dw = v;
        dh = v;
    } else {
        dw = IMG_W(src);
        dh = IMG_H(src);
    }
    tab = *(unsigned int **)PSLOT(ThAbout, caps, 0x30);   /* the stand-in has junk here too */
    if (*fmt != 0 && tab[*fmt] == 0)
        *fmt = 0;
    switch (*src & 0xff) {
    case 0x6d:
        kind = 7;
        cls = texture_classify_alpha_4444((unsigned short *)sp, srcw, srch);
        break;
    case 0x78:
        kind = 4;
        cls = texture_has_colorkey_565((unsigned short *)sp, srcw, srch);
        break;
    case 0x7a:
        kind = 1;
        cls = texture_has_zero_nibble_4bpp(sp, srcw, srch);
        break;
    case 0x7b:
        kind = 2;
        cls = texture_classify_alpha_8bit_palette(sp, srcw, srch);
        break;
    case 0x7d:
        kind = 6;
        cls = texture_classify_alpha_8888((unsigned int *)sp, srcw, srch);
        break;
    case 0x7e:
        kind = 3;
        cls = texture_has_transparent_1555((unsigned short *)sp, srcw, srch);
        break;
    }
    if (*fmt != 0 && cls != 0 && (tab[*fmt] & 4)) {
        *fmt = 0;
    } else if (*fmt != 0) {
        goto convert;
    }
    if (kind == 6 && (tab[6] & 1)
        && ((caps[0x75] & 0x80) || ((CAP(0x74) & 0xf) == 1 && CAP(0x70) > 0x200000) || CAP(0x70) > 0x400000))
        goto fmt6;
    if (kind == 2 && tab[2] != 0) {
        *fmt = 2;
    } else if (kind == 7) {
        *fmt = 7;
    } else if (cls == 0) {
        if (tab[4] & 1)
            *fmt = 4;
        else if (tab[0xb] & 1)
            *fmt = 0xb;
        else if (tab[3] & 1)
            *fmt = 3;
        else if (tab[7] & 1)
            *fmt = 7;
    } else if (cls == 1) {
        if (tab[3] != 0 && !(tab[3] & 4))
            *fmt = 3;
        else if (tab[7] != 0 && !(tab[7] & 4))
            *fmt = 7;
        else if (tab[6] != 0 && !(tab[6] & 4))
            *fmt = 6;
    } else if (cls == 2) {
        if (tab[7] != 0 && !(tab[7] & 4))
            *fmt = 7;
        else if (tab[6] != 0 && !(tab[6] & 4))
            *fmt = 6;
    }
    if (*fmt == 0) {
        if (tab[4] != 0)
            *fmt = 4;
        else if (tab[0xb] != 0)
            *fmt = 0xb;
        else if (tab[3] != 0)
            *fmt = 3;
        else if (tab[7] != 0)
            *fmt = 7;
        else if (tab[6] != 0)
            goto fmt6;
    }
    goto convert;
fmt6:
    *fmt = 6;
convert:
    switch (kind) {
    case 1:
        switch (*fmt) {
        case 3: case 0xb:
            texture_convert_4bpp_to_1555((unsigned short *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 4:
            texture_scale_4bpp_to_565((unsigned short *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 6:
            texture_convert_4bpp_to_8888((unsigned int *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 7:
            texture_convert_4bpp_to_4444((unsigned short *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        }
        break;
    case 2:
        switch (*fmt) {
        case 2:
            texture_scale_8bit_to_8bit(dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 3: case 0xb:
            texture_convert_8bit_palette_to_1555((unsigned short *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 4:
            texture_convert_8bit_palette_to_565((unsigned short *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 6:
            texture_convert_8bit_palette_to_8888((unsigned int *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 7:
            texture_convert_8bit_palette_to_4444((unsigned short *)dp, sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        }
        break;
    case 3:
        switch (*fmt) {
        case 3: case 0xb:
            if (&dummy_flag == flag)
                texture_copy_or_scale_16bpp((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh);
            else
                texture_scale_1555_to_1555((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 4:
            texture_convert_1555_to_565((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 6:
            texture_convert_1555_to_8888((unsigned int *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 7:
            texture_convert_1555_to_4444((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        }
        break;
    case 4:
        switch (*fmt) {
        case 3: case 0xb:
            texture_convert_565_to_1555((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 4:
            texture_scale_565_to_565((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 6:
            texture_convert_565_to_8888((unsigned int *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 7:
            texture_convert_565_to_4444((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        }
        break;
    case 6:
        switch (*fmt) {
        case 3: case 0xb:
            texture_convert_8888_to_1555((unsigned short *)dp, (unsigned int *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 4:
            texture_convert_8888_to_565_premul((unsigned short *)dp, (unsigned int *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 6:
            texture_scale_8888_to_8888((unsigned int *)dp, (unsigned int *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        case 7:
            texture_convert_8888_to_4444((unsigned short *)dp, (unsigned int *)sp, srcw, srch, (short)dw, (short)dh, flag);
            break;
        }
        break;
    case 7:
        if (*fmt == 7)
            texture_scale_4444_to_4444((unsigned short *)dp, (unsigned short *)sp, srcw, srch, (short)dw, (short)dh, flag);
        break;
    }
    IMG_W(dst) = (short)dw;
    IMG_H(dst) = (short)dh;
#undef CAP
}

/* converts 'img' to a texture format (see above) into a temporary buffer, allocates a driver texture
   of the converted size and uploads the pixels; returns the driver texture handle (0 on failure).
   'info' (texture record) gets its flag byte at +8 cleared; *handle2 is cleared. */
/* 0x533370 */
int texture_create_texture_from_image(void *img, int *handle, void *info, int size, int mode, int *handle2)
{
    int tex = 0;
    char *caps;
    unsigned int *buf;

    caps = (char *)((about_fn)p_THRASH_about)();
    *handle2 = 0;
    if (size != 0) {
        int lo = *(int *)(caps + 0x10) > *(int *)(caps + 0x1c) ? *(int *)(caps + 0x10) : *(int *)(caps + 0x1c);
        int hi = *(int *)(caps + 0x14) < *(int *)(caps + 0x20) ? *(int *)(caps + 0x14) : *(int *)(caps + 0x20);

        if (size < lo)
            size = lo;
        else if (size > hi)
            size = hi;
    }
    buf = (unsigned int *)mem_alloc(&DAT_005a9584, size * size * 4 + 0x14, 0);
    texture_convert_image_to_texture_format(buf, (unsigned int *)img, (unsigned int *)handle, size, &mode);
    if (mode == 2) {
        tex = ((talloc_fn)p_THRASH_talloc)(IMG_W(buf), IMG_H(buf), mode, 4, 0);
        if (tex != 0) {
            *handle2 = 0;
            ((tupdate_fn)p_THRASH_tupdate)(tex, (char *)buf + 0x10, g_tex_palette);
        }
    } else {
        tex = ((talloc_fn)p_THRASH_talloc)(IMG_W(buf), IMG_H(buf), mode, 0, 0);
        if (tex != 0) {
            *handle2 = 0;
            ((tupdate_fn)p_THRASH_tupdate)(tex, (char *)buf + 0x10, 0);
        }
    }
    *((char *)info + 8) = 0;
    mem_free(buf);
    return tex;
}

/* finds image 'name' in the FSH archive 'fsh' (or takes 'name' itself as the image when fsh is NULL),
   fills the 12-byte texture record 'out' (w, h, driver handle at +4, flags byte at +8, index at +9)
   and creates the driver texture; an "<additive>"-tagged image gets flags 0x42|4 and index 0xff.
   Tag 0x7b images are first expanded to 1555 through their palette. Always returns 0 (found) or 0. */
/* 0x5334f0 */
int texture_load_named_texture(void *fsh, char *name, int size, void *out, int flag)
{
    int fmtout = 0;
    int has_flag;
    unsigned int *entry;
    unsigned int *buf;
    unsigned int *chunk;
    char *rec = (char *)out;

    has_flag = 0;
    if (fsh)
        entry = (unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)name));
    else
        entry = (unsigned int *)name;
    if (entry == 0)
        return 0;
    *(short *)rec = IMG_W(entry);
    *(short *)(rec + 2) = IMG_H(entry);
    rec[8] = 0;
    if ((*entry & 0xff) == 0x7b) {
        int n = IMG_W(entry) * IMG_H(entry);
        unsigned char *s;
        unsigned short *d, *pal;
        int i;

        buf = (unsigned int *)mem_alloc(&DAT_005a9585, n * 2 + 0x14, 0x10);
        memcpy(buf, entry, 0x14);
        *(unsigned char *)buf = 0;
        *(unsigned char *)buf |= 0x7e;
        chunk = img_find_bitmap_chunk(entry);
        pal = (unsigned short *)((char *)chunk + 0x10);
        d = (unsigned short *)((char *)buf + 0x10);
        s = (unsigned char *)entry + 0x10;
        for (i = 0; i < n; i++)
            *d++ = pal[*s++];
        *(int *)(rec + 4) = texture_create_texture_from_image(buf, &has_flag, out, size, flag, &fmtout);
        mem_free(buf);
    } else {
        *(int *)(rec + 4) = texture_create_texture_from_image(entry, &has_flag, out, size, flag, &fmtout);
    }
    chunk = fsh_find_chunk_6f(entry);
    if (chunk != 0 && strstr((char *)chunk, &DAT_005a9586) != 0) {
        rec[8] |= 0x42;
        has_flag = 1;
    }
    if (has_flag != 0) {
        rec[8] |= 4;
        rec[9] = (char)0xff;
    } else {
        rec[9] = g_tex_index++;
    }
    return fmtout;
}

/* largest power of two <= min(a, b), at most 256 and at least 1 */
/* 0x5336c0 */
int texture_pow2_floor_min_clamped(int a, int b)
{
    int m = a > b ? b : a;

    if (m >= 0x100)
        return 0x100;
    if (m >= 0x80)
        return 0x80;
    if (m >= 0x40)
        return 0x40;
    if (m >= 0x20)
        return 0x20;
    if (m >= 0x10)
        return 0x10;
    if (m >= 8)
        return 8;
    if (m >= 4)
        return 4;
    if (m >= 2)
        return 2;
    return 1;
}

/* loads a 1555-palette 8-bit image (tag 0x7b) as a driver texture: scales it in place to a power of
   two, then uploads it as 8-bit paletted, or (for "<...>"-tagged images) expands it to 4444 first */
/* 0x533770 */
void texture_load_paletted_texture(unsigned int *img, void *out)
{
    unsigned int pal32[256];
    char *rec = (char *)out;
    int p, i, tmpflag;
    unsigned short *pal;
    unsigned int *chunk;
    int tex;

    *(short *)rec = IMG_W(img);
    *(short *)(rec + 2) = IMG_H(img);
    rec[8] = 0;
    rec[9] = 0;
    p = texture_pow2_floor_min_clamped(IMG_H(img), IMG_W(img));
    texture_scale_8bit_to_8bit((unsigned char *)img + 0x10, (unsigned char *)img + 0x10, IMG_W(img), IMG_H(img),
                               (unsigned short)p, (unsigned short)p, &tmpflag);
    *(unsigned short *)rec = (unsigned short)p;
    *(unsigned short *)(rec + 2) = (unsigned short)p;
    chunk = img_find_bitmap_chunk(img);
    pal = (unsigned short *)((char *)chunk + 0x10);
    for (i = 0; i < 256; i++) {
        unsigned int a = 0;
        unsigned int r, g, b;

        if (((unsigned char *)&pal[i])[1] & 0x80)
            a = 0xff;
        r = (pal[i] & 0x7c00) >> 7;
        g = (pal[i] & 0x03e0) >> 2;
        b = (unsigned short)(pal[i] & 0x1f) << 3;
        pal32[i] = (a << 24) | (r << 16) | (g << 8) | b;
    }
    chunk = fsh_find_chunk_6f(img);
    if (chunk != 0 && strstr((char *)chunk, &DAT_005a9591) != 0) {
        unsigned int *buf;

        rec[8] |= 0x46;
        buf = (unsigned int *)mem_alloc(&DAT_005a959c,
                                        (int)(*(unsigned short *)rec * (unsigned int)*(unsigned short *)(rec + 2)) * 2, 0x10);
        texture_expand_8bit_palette_to_4444(img, (unsigned short *)buf, pal32);
        tex = ((talloc_fn)p_THRASH_talloc)(*(unsigned short *)rec, *(unsigned short *)(rec + 2), 7, 0, 0);
        *(int *)(rec + 4) = tex;
        ((tupdate_fn)p_THRASH_tupdate)(tex, buf, 0);
        mem_free(buf);
        return;
    }
    rec[8] |= 0x10;
    tex = ((talloc_fn)p_THRASH_talloc)(*(unsigned short *)rec, *(unsigned short *)(rec + 2), 2, 4, 0);
    *(int *)(rec + 4) = tex;
    ((tupdate_fn)p_THRASH_tupdate)(tex, (char *)img + 0x10, pal32);
}

/* fills the 1555 image 'name' of archive 'fsh' with one colour (r, g, b are 8-bit) */
/* 0x5339e0 */
void texture_fill_image_solid_1555(void *fsh, int *name, unsigned char r, unsigned char g, unsigned char b)
{
    unsigned int *entry = (unsigned int *)(fsh_find_entry_by_tag(fsh, name));
    unsigned short *px = (unsigned short *)((char *)entry + 0x10);
    int n = IMG_W(entry) * IMG_H(entry);
    int i;

    r >>= 3;
    g >>= 3;
    b >>= 3;
    for (i = 0; i < n; i++)
        px[i] = (unsigned short)((r << 10) | 0x8000 | (g << 5) | b);
}

/* loads "<dir>sfx.fsh" and the sfx textures (lin0..9 and the fixed names) into their global records */
/* 0x533a80 */
void texture_load_sfx_textures(void)
{
    char path[0x100];
    int rec[3];         /* local texture record: w/h, driver handle at +4, flags */
    short *fsh;
    int i;
    char *dir;

#define SFX_PROGRESS(k) loadscr_draw_progress_bar(g_p0 + g_p1 + g_p2 \
                                                  + g_p3 * (*(double *)(k)))
    dir = main_get_dir_string(3);
    sprintf(path, "%ssfx.fsh", dir);
    fsh = file_load_alloc(path, 0);
    SFX_PROGRESS((uintptr_t)&DAT_005a962c);
    for (i = 0; i <= 9; i++) {
        main_poll_load_abort();
        sprintf(path, "lin%d", i);
        texture_load_named_texture(fsh, path, 0x20, (void *)((char *)&g_tex_table + (i + 0x800) * 12), 0);
        *((unsigned char *)&DAT_0064f9d8 + i * 12) |= 4;      /* (sic: not the record just loaded) */
    }
    render_setstate(0xd, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95ad), 0x40, (void *)&DAT_008aa360, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95b2), 0x40, (void *)&DAT_008aa36c, 7);
    render_setstate(0xd, 1);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95b7), 0x20, (void *)&g_skid_palette, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95bc), 0x20, (void *)&DAT_008aa384, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95c1), 0x20, (void *)&DAT_008aa390, 7);
    SFX_PROGRESS((uintptr_t)&DAT_005a9634);
    main_poll_load_abort();
    texture_load_named_texture(fsh, ((char *)&DAT_005a95c6), 0x40, (void *)&DAT_008aa3a0, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95cb), 0x20, (void *)&DAT_008aa3ac, 7);
    render_setstate(0xd, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95d0), 0x80, (void *)&DAT_008aa3b8, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95d5), 0x40, (void *)&DAT_008aa3dc, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95da), 0x80, (void *)&DAT_008aa3e8, 3);
    render_setstate(0xd, 1);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95df), 0x20, (void *)&DAT_008aa3c4, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95e4), 0x40, (void *)&DAT_008aa3d0, 7);
    texture_load_named_texture(fsh, ((char *)&DAT_005a95e9), 0x40, (void *)&DAT_008aa3f4, 7);
    if (g_render_flags & 1)
        texture_load_named_texture(fsh, ((char *)&DAT_005a95ee), 0x20, (void *)&DAT_008aa46c, 4);
    else
        texture_load_named_texture(fsh, ((char *)&DAT_005a95f3), 0x20, (void *)&DAT_008aa46c, 7);
    if (g_render_flags & 1)
        texture_load_paletted_texture((unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)((char *)&DAT_005a95f8))), (void *)&DAT_0087f358);
    else
        texture_load_named_texture(fsh, ((char *)&DAT_005a95fd), 0x20, (void *)&DAT_0087f358, 0);
    SFX_PROGRESS((uintptr_t)&DAT_005a963c);
    particle_load_textures(fsh);
    SFX_PROGRESS((uintptr_t)&DAT_005a9644);
    texture_load_named_texture(fsh, ((char *)&DAT_005a9602), 0x20, (void *)&DAT_008aa400, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a9607), 0x20, (void *)&DAT_008aa460, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a960c), 0x20, (void *)&DAT_008aa46c, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a9611), 0x20, (void *)&DAT_008aa478, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a9616), 0x20, (void *)&DAT_008aa484, 0);
    texture_load_named_texture(fsh, ((char *)&DAT_005a961b), 0x40, rec, 7);
    mrc_set_override_texture(rec[1]);
    {
        int idx = g_local_slot * 0x70;

        texture_fill_image_solid_1555(fsh, (int *)((char *)&DAT_005a9620), (*(unsigned char *)((char *)&DAT_007c4d8c + idx)),
                                      (*(unsigned char *)((char *)&DAT_007c4d8d + idx)), (*(unsigned char *)((char *)&DAT_007c4d8e + idx)));
    }
    texture_load_named_texture(fsh, ((char *)&DAT_005a9625), 8, (void *)&DAT_008aa354, 3);
    if (fsh != 0) {
        mem_free(fsh);
        fsh = 0;
    }
    DAT_008aa3cc |= 8;
    DAT_008aa3a8 |= 8;
    DAT_008aa3d8 |= 8;
#undef SFX_PROGRESS
#undef NAME
#undef REC
}

/* empty */
/* 0x533f60 */
void texture_nop_a(void)
{
}

/* always -1 (the original spills and increments three register arguments it never uses) */
/* 0x533f70 */
int texture_stub_return_minus1_a(void)
{
    return -1;
}

/* always -1 (the original spills and increments four register arguments it never uses) */
/* 0x533fa0 */
int texture_stub_return_minus1_b(void)
{
    return -1;
}

/* empty */
/* 0x533fe0 */
void texture_nop_b(void)
{
}

/* clears the texture index counter and loads the sfx textures (polling for a load abort around it) */
/* 0x533ff0 */
void texture_init_sfx_textures(void)
{
    g_tex_index = 0;
    main_poll_load_abort();
    texture_load_sfx_textures();
    main_poll_load_abort();
}

/* calls render_set_background_color */
/* 0x534020 */
void texture_call_46cea0(void)
{
    render_set_background_color();
}

/* calls texture_nop_a */
/* 0x534030 */
void texture_call_nop_a(void)
{
    texture_nop_a();
}
