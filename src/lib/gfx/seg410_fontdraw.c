/* seg410: font blitters (fontdraw_*): 4bpp glyph blits, 1bpp masks, ramp builders, init/free. */
#include "nfs4.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* software surface state (shared with the swgfx_/shp_ routines) */
/* font state */

typedef void *(*span_fn)(unsigned int mask, unsigned int color, void *dst);

/* ints of the data block holding pointers (R09a): the surface base address and the current blitter */
#define FB_BASE   (*(char **)&g_fb_base)
#define FD_BLITFN (*(void **)&g_fd_blitfn)

/* blends a 565 pixel under colour c (alpha in the top byte) the way the original does */
static unsigned short blend565(unsigned int c, unsigned short pix)
{
    unsigned int v = ((unsigned int)pix << 16);
    unsigned long long prod;
    unsigned int lo, hi;

    v = (v & 0xffffff00u) | (pix & 0xff);
    v &= 0xf800001fu;
    v += (unsigned int)(pix & 0x7e0) << 8;
    prod = (unsigned long long)v * ((~c) >> 24);
    lo = (unsigned int)prod;
    hi = (unsigned int)(prod >> 32);
    c = c + (hi << 16) + ((lo >> 5) & 0xff) + ((lo >> 11) & 0xff00);
    return (unsigned short)(((c & 0x00f80000) >> 8) + ((c >> 3) & 0x1f) + ((c & 0xfc00) >> 5));
}

/* same for a 555 pixel; result has the alpha bit set */
static unsigned short blend555(unsigned int c, unsigned short pix)
{
    unsigned int v = ((unsigned int)(pix & 0x7c00) << 17) + ((unsigned int)(pix & 0x3e0) << 9) + (pix & 0x1f);
    unsigned long long prod;
    unsigned int lo, hi;

    prod = (unsigned long long)v * ((c >> 24) ^ 0xff);
    lo = (unsigned int)prod;
    hi = (unsigned int)(prod >> 32);
    c = c + (hi << 16) + ((lo >> 5) & 0xff) + ((lo >> 11) & 0xff00);
    return (unsigned short)(((c & 0x00f80000) >> 9) + ((c >> 3) & 0x1f) + 0x8000 + ((c & 0xf800) >> 6));
}

/* 4bpp glyph (two pixels per byte at glyph+0x10) alpha blended through the 16 entry ramp */
/* 0x56cec0 */
void fontdraw_blit_4bpp_blend16(int x, int y, unsigned char *glyph, int src_x, int src_y, int w, int h, int stride)
{
    unsigned char *src = glyph + 0x10 + src_y * stride + src_x / 2;
    int half = (w + 1) >> 1;
    unsigned int *ramp = g_fd_ramp;
    int n, row, ypos;
    unsigned int c;

    if (g_fd_nofast == 0 && x >= g_clip_left && x < g_clip_right && y >= g_clip_top && y < g_clip_bottom &&
        x + w >= g_clip_left && x + w < g_clip_right && y + h >= g_clip_top && y + h < g_clip_bottom) {
        if (g_surface_bpp == 0x10) {
            do {
                unsigned short *p = (unsigned short *)(FB_BASE + g_fd_coltab[x] + g_fd_rowtab[y]);
                for (n = half; n != 0; n--) {
                    c = ramp[*src >> 4];
                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            *p = blend565(c, *p);
                        else
                            *p = (unsigned short)(((c & 0xf80000) >> 8) + ((c >> 3) & 0x1f) + ((c & 0xfc00) >> 5));
                    }
                    p++;
                    c = ramp[*src & 0xf];
                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            *p = blend565(c, *p);
                        else
                            *p = (unsigned short)(((c & 0xf80000) >> 8) + ((c >> 3) & 0x1f) + ((c & 0xfc00) >> 5));
                    }
                    p++;
                    src++;
                }
                y++;
                src += stride - half;
                h--;
            } while (h != 0);
            return;
        }
        if (g_surface_bpp == 0x0f) {
            do {
                unsigned short *p = (unsigned short *)(FB_BASE + g_fd_coltab[x] + g_fd_rowtab[y]);
                unsigned short *p0 = p;
                for (n = half; n != 0; n--) {
                    p0 = p;
                    c = ramp[*src >> 4];
                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            *p = blend555(c, *p);
                        else
                            *p = (unsigned short)(((c & 0xf80000) >> 9) + ((c >> 3) & 0x1f) + 0x8000 + ((c & 0xf800) >> 6));
                    }
                    p++;
                    c = ramp[*src & 0xf];
                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            *p = blend555(c, *p);
                        else
                            *p = (unsigned short)(((c & 0xf80000) >> 9) + ((c >> 3) & 0x1f) + 0x8000 + ((c & 0xf800) >> 6));
                    }
                    p++;
                    src++;
                    *(unsigned int *)p0 |= 0x80008000u;
                }
                y++;
                src += stride - half;
                h--;
            } while (h != 0);
            return;
        }
        if (g_surface_bpp == 8) {
            /* the asm routine expands 4bpp nibbles through the byte map after the 16 ramp entries */
            swgfx_expand_4bpp_rows((unsigned char *)ramp + 0x40, src,
                                   (unsigned char *)(FB_BASE + g_fd_rowtab[y] + x), half, h,
                                   stride - half, g_fd_pitch - half * 2);
            return;
        }
    }
    if (h <= 0)
        return;
    ypos = y;
    for (row = 0; row < h; row++, ypos++) {
        int i;
        for (i = 0; i < w; i += 2) {
            unsigned char b = *src++;
            if ((b >> 4) != 0)
                swgfx_plot_pixel_blend(x + i, ypos, ramp[b >> 4]);
            if ((b & 0xf) != 0)
                swgfx_plot_pixel_blend(x + i + 1, ypos, ramp[b & 0xf]);
        }
        src += stride - half;
    }
}

/* 4bpp glyph drawn pixel by pixel with shp_put_pixel and the colours at 0x5c70d4 */
/* 0x56d3b0 */
void fontdraw_blit_4bpp_generic(int x, int y, unsigned char *glyph, int src_x, int src_y, int w, int h, int stride)
{
    unsigned char *rowp;
    int yend, row;

    if (h <= 0)
        return;
    rowp = glyph + 0x10 + stride * src_y;
    yend = y + h;
    for (row = y; row < yend; row++) {
        unsigned char *s = rowp + src_x / 2;
        int i;
        for (i = 0; i < w; i += 2) {
            unsigned int b = *s++;
            if ((int)b >> 4 != 0)
                shp_put_pixel(x + i, row, (&g_fd_pal16)[(int)b >> 4]);
            if ((b & 0xf) != 0)
                shp_put_pixel(x + i + 1, row, (&g_fd_pal16)[b & 0xf]);
        }
        rowp += stride;
    }
}

void *fontdraw_span_8bit_mask(unsigned int mask, unsigned int color, unsigned char *dst);
/* 1bpp glyph (bit mask rows) drawn in the current colour, 8 pixels at a time through the span routines */
/* 0x56d4a0 */
void fontdraw_blit_1bpp(int x, int y, unsigned char *glyph, int src_x, int src_y, int w, int h, int stride)
{
    span_fn fn;
    int cut = 0, ytop = 0, aligncut, wrem, nbytes, rem, row;
    unsigned char *srow, *sptr, *dst;
    unsigned char firstmask, lastmask;
    unsigned char bpp = g_surface_bpp;

    if (bpp >= 0x10) {
        if (bpp == 0x10)
            fn = (span_fn)(uintptr_t)fontdraw_span_16bit_mask;
        else if (bpp < 0x18)
            return;
        else if (bpp == 0x18)
            fn = (span_fn)(uintptr_t)fontdraw_span_24bit_mask;
        else if (bpp == 0x20)
            fn = (span_fn)(uintptr_t)fontdraw_span_32bit_mask;
        else
            return;
    } else {
        if (bpp < 8)
            return;
        if (bpp == 8)
            fn = (span_fn)(uintptr_t)fontdraw_span_8bit_mask;
        else if (bpp == 0x0f)
            fn = (span_fn)(uintptr_t)fontdraw_span_16bit_mask;
        else
            return;
    }
    if (x < g_clip_left)
        cut = g_clip_left - x;
    if (y < g_clip_top)
        ytop = g_clip_top - y;
    if (x + w > g_clip_right)
        w = g_clip_right - x;
    if (y + h > g_clip_bottom)
        h = g_clip_bottom - y;
    if (w < 0 || h < 0)
        return;
    if (cut >= w)
        return;
    if (ytop >= h)
        return;
    srow = glyph + 0x10 + (src_y + ytop) * stride;
    aligncut = cut & ~7;
    sptr = srow + ((src_x + aligncut) >> 3);
    dst = (unsigned char *)(FB_BASE + g_fd_rowtab[y + ytop] + g_fd_coltab[1] * (x + aligncut));
    wrem = w - aligncut;
    nbytes = wrem >> 3;
    rem = wrem - (nbytes << 3);
    firstmask = (unsigned char)(0xff >> (cut & 7));
    lastmask = (unsigned char)(0xff << (8 - rem));
    for (row = ytop; row < h; row++) {
        unsigned char m = firstmask;
        unsigned char *sp = sptr;
        unsigned char *d = dst;
        int n = nbytes;

        if (n != 0) {
            d = (unsigned char *)fn(*sp & m, g_fd_color, d);
            m = 0xff;
            sp++;
            while (--n != 0)
                d = (unsigned char *)fn(*sp++, g_fd_color, d);
        }
        if (rem != 0)
            fn(*sp & m & lastmask, g_fd_color, d);
        sptr += stride;
        dst += g_fd_pitch;
    }
}

/* ramp (16 ARGB entries) -> byte map out[k*256 + j]: palette index j blended under ramp colour k, nearest pixel */
/* 0x56d6e0 */
void fontdraw_build_ramp_8bit(unsigned int *ramp, unsigned char *out)
{
    unsigned char rgb[768];
    int i, k;

    for (i = 0; i < 256; i++) {
        rgb[i * 3] = (unsigned char)((&g_palette)[i] >> 16);
        rgb[i * 3 + 1] = (unsigned char)((&g_palette)[i] >> 8);
        rgb[i * 3 + 2] = (unsigned char)(&g_palette)[i];
    }
    for (i = 0; i < 256; i++) {
        int pr = rgb[i * 3], pg = rgb[i * 3 + 1], pb = rgb[i * 3 + 2];
        for (k = 0; k < 16; k++) {
            unsigned char *e = (unsigned char *)&ramp[k];
            int alpha = e[3];
            unsigned int val;
            if (alpha == 0) {
                val = (unsigned int)i;
            } else {
                int inv = 255 - alpha;
                int r, g, b;

                r = pr * inv / 255 + e[2];
                if (r > 255) r = 255;
                g = pg * inv / 255 + e[1];
                if (g > 255) g = 255;
                b = pb * inv / 255 + e[0];
                if (b > 255) b = 255;
                val = img_color_to_pixel(((unsigned int)alpha << 24) | ((unsigned int)r << 16) |
                                         ((unsigned int)g << 8) | (unsigned int)b);
            }
            out[(k << 8) | i] = (unsigned char)val;
        }
    }
}

/* 16 entry ramp: channel*i/15 and alpha 255*i/15, from colour (converted through shp_pixel_to_argb) */
/* 0x56d8c0 */
void fontdraw_build_ramp_rgba(unsigned int color)
{
    unsigned int c = shp_pixel_to_argb(color);
    unsigned int *ramp = g_fd_ramp;
    int b = c & 0xff, g = (c >> 8) & 0xff, r = (c >> 16) & 0xff;
    int ab = 0, ag = 0, ar = 0, aa = 0;
    int i;

    for (i = 0; i < 16; i++) {
        unsigned char *e = (unsigned char *)&ramp[i];
        e[3] = (unsigned char)(aa / 15);
        e[2] = (unsigned char)(ar / 15);
        e[1] = (unsigned char)(ag / 15);
        e[0] = (unsigned char)(ab / 15);
        aa += 0xff;
        ab += b;
        ag += g;
        ar += r;
    }
    if (g_surface_bpp <= 8)
        fontdraw_build_ramp_8bit(ramp, (unsigned char *)ramp + 0x40);
}

/* allocates the ramp buffer, builds the ramp and picks the blitter */
/* 0x56d9c0 */
void fontdraw_init(void)
{
    if (g_fd_ramp == 0) {
        g_fd_rampsize = 0x1040;
        g_fd_ramp = (unsigned int *)mem_alloc(&DAT_005aaa9c, 0x1040, g_heap_default_flags);
    }
    fontdraw_setup_ramp();
    if (g_fd_mode == 1) {
        FD_BLITFN = (void *)(uintptr_t)fontdraw_blit_1bpp;
    } else if (g_fd_flag == 0) {
        FD_BLITFN = (void *)(uintptr_t)fontdraw_blit_4bpp_generic;
    } else {
        FD_BLITFN = (void *)(uintptr_t)fontdraw_blit_4bpp_blend16;
    }
    g_fd_clr2 = 0;
    g_fd_clr1 = 0;
}

/* builds the ramp: from the 16 glyph colours (+ byte map for 8bpp) or from the colour at 0x5c70cc */
/* 0x56da50 */
void fontdraw_setup_ramp(void)
{
    if (g_fd_havepal != 0) {
        bcopy((&g_fd_pal16), g_fd_ramp, 0x40);
        if (g_surface_bpp <= 8)
            fontdraw_build_ramp_8bit(g_fd_ramp, (unsigned char *)g_fd_ramp + 0x40);
    } else if (g_fd_flag != 0 && g_fd_mode == 4) {
        fontdraw_build_ramp_rgba(g_fd_color);
    }
}

/* frees the ramp buffer and clears the blitter pointer */
/* 0x56dab0 */
void fontdraw_free(void)
{
    if (g_fd_ramp != 0) {
        mem_free(g_fd_ramp);
        g_fd_ramp = 0;
        g_fd_rampsize = 0;
    }
    FD_BLITFN = 0;
}

/* 16 bpp span: stores colour at dst[i] for every set bit of mask (bit 7 = pixel 0), returns dst+8 */
/* 0x56db40 */
unsigned short *fontdraw_span_16bit_mask(unsigned int mask, unsigned short color, unsigned short *dst)
{
    int i;

    for (i = 0; i < 8; i++)
        if (mask & (0x80 >> i))
            dst[i] = color;
    return dst + 8;
}

/* 24 bpp span: 3 bytes (colour bits 16..23, 8..15, 0..7) per set mask bit, returns dst+24 */
/* 0x56db90 */
unsigned char *fontdraw_span_24bit_mask(unsigned char mask, unsigned int color, unsigned char *dst)
{
    int i;

    for (i = 0; i < 8; i++)
        if (mask & (0x80 >> i)) {
            dst[i * 3] = (unsigned char)(color >> 16);
            dst[i * 3 + 1] = (unsigned char)(color >> 8);
            dst[i * 3 + 2] = (unsigned char)color;
        }
    return dst + 24;
}

/* 32 bpp span: stores colour at dst[i] for every set bit of mask, returns dst+8 */
/* 0x56dc20 */
unsigned int *fontdraw_span_32bit_mask(unsigned int mask, unsigned int color, unsigned int *dst)
{
    int i;

    for (i = 0; i < 8; i++)
        if (mask & (0x80 >> i))
            dst[i] = color;
    return dst + 8;
}

/* 8bpp span of a glyph: color into dst[i] for each set bit of mask, from bit 7 (dst[0]) to bit 0 (dst[7]);
   returns dst + 8. It starts at 0x56daf0 (the old function list put it at 0x56db00, inside it). spec R06 T07: it
   was assembly */
/* 0x56daf0 */
void *fontdraw_span_8bit_mask(unsigned int mask, unsigned int color, unsigned char *dst)
{
    int i;

    for (i = 0; i < 8; i++)
        if (mask & (0x80u >> i))
            dst[i] = (unsigned char)color;
    return dst + 8;
}
