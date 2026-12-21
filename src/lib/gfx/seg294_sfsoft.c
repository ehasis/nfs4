/* seg294: software font renderer (sfsoft_*): glyph ramp, premultiplied ARGB / 565 palettes, 4bpp glyph blit,
   font objects. (Misfiled under sound by the triage.) */
#include "nfs4.h"

/* font object, 0x94 bytes (SOFTFONT heap tag): [0]=pitch in bytes of the 4bpp glyph image, [1]=b, [2]=depth,
   [3]=glyph image data, [4]=ramp (8bpp 16x256 table), +0x14 = 16 premultiplied ARGB colors,
   +0x54 = the same 16 colors packed as 565 (alpha kept) */

/* pointer slots of the font object (SoftFont, symbols/types/ptr64.tsv; by PSLOT, spec R09b): [3] glyph image
   data, [4] ramp */
#define SF_IMG(o)   (*(unsigned char **)PSLOT(SoftFont, o, 0xc))
#define SF_RAMP(o)  (*(unsigned char **)PSLOT(SoftFont, o, 0x10))
/* surface base address: an int of the data block holding a pointer (R09a) */
#define FB_BASE     (*(char **)&g_fb_base)


/* builds the 16 x 256 ramp: every glyph color blended over every system palette entry, mapped to a pixel */
/* 0x5548a0 */
void sfsoft_build_glyph_ramp(unsigned char *rgba16, unsigned char *dst)
{
    unsigned char rgb[768];
    int i, j;

    for (i = 0; i < 256; i++) {
        unsigned int c = (&g_palette)[i];
        rgb[i * 3] = (unsigned char)(c >> 16);
        rgb[i * 3 + 1] = (unsigned char)(c >> 8);
        rgb[i * 3 + 2] = (unsigned char)c;
    }
    for (i = 0; i < 256; i++) {
        unsigned int pr = rgb[i * 3], pg = rgb[i * 3 + 1], pb = rgb[i * 3 + 2];
        unsigned char *px = rgba16;

        for (j = 0; j < 16; j++) {
            unsigned int a = px[3];
            unsigned int val = (unsigned int)i;

            if (a != 0) {
                int inv = 0xff - (int)a;
                int r = (int)(pr * inv) / 0xff + px[2];
                int g = (int)(pg * inv) / 0xff + px[1];
                int b = px[0] + (int)(pb * inv) / 0xff;

                if (r > 0xff) r = 0xff;
                if (g > 0xff) g = 0xff;
                if (b > 0xff) b = 0xff;
                val = img_color_to_pixel(a << 24 | r << 16 | g << 8 | b);
            }
            *(char *)(dst + ((j << 8) | i)) = (char)val;
            px += 4;
        }
    }
}

/* 16-bit 565 pixel d blended under color c (alpha in the top byte, premultiplied) */
static unsigned int blend565(unsigned int c, unsigned int d)
{
    unsigned int m = (((d << 16) | (d & 0xff)) & 0xf800001f) + ((d & 0x7e0) << 8);
    unsigned __int64 p = (unsigned __int64)m * ((~c) >> 24);
    unsigned int lo = (unsigned int)p;
    unsigned int hi = (unsigned int)(p >> 32);

    return c + ((hi << 8) & 0xf800) + ((lo >> 16) & 0x7e0) + ((lo >> 8) & 0x1f);
}

/* same for a 15-bit 555 pixel; the result is the packed pixel */
static unsigned int blend555(unsigned int c, unsigned int d)
{
    unsigned int m = ((d & 0x7c00) << 17) + ((d & 0x3e0) << 9) + (d & 0x1f);
    unsigned __int64 p = (unsigned __int64)m * ((c >> 24) ^ 0xff);
    unsigned int lo = (unsigned int)p;
    unsigned int hi = (unsigned int)(p >> 32);

    return c + (hi << 16) + ((lo >> 5) & 0xff) + ((lo >> 11) & 0xff00);
}

static unsigned short pack555(unsigned int c)
{
    return (unsigned short)(((c & 0xf80000) >> 9) + ((c >> 3) & 0x1f) + 0x8000 + ((c & 0xf800) >> 6));
}

/* clipped blit of a 4bpp glyph rectangle (x,y: destination, u,v: source, w,h: size) through the font object's
   16-color table. Depth 16/15: blends into the frame buffer; depth 8: swgfx_expand_4bpp_rows; anything else or
   a rectangle outside the clip: plot every non-zero nibble with swgfx_plot_pixel_blend.
   The fast loops are do-whiles like the original (h = 0 or width = 0 would run ~2^32 times). */
/* 0x554a80 */
void sfsoft_blit_glyph_4bpp(int x, int y, int u, int v, int w, int h)
{
    int *font = g_font_obj;
    int pitch = font[0] / 2;
    unsigned char *src = SF_IMG(font) + v * pitch + u / 2;
    int width = (w + 1) >> 1;
    unsigned int *pal = (unsigned int *)(font + 5);

    if ((g_fd_nofast == 0 || g_flag_eda94 == 0)
        && x >= g_clip_left && x < g_clip_right && y >= g_clip_top && y < g_clip_bottom
        && x + w >= g_clip_left && x + w < g_clip_right && y + h >= g_clip_top && y + h < g_clip_bottom) {
        int skip = pitch - width;

        if (g_surface_bpp == 16) {
            unsigned int *pal565 = (unsigned int *)(font + 21);

            do {
                unsigned short *dst = (unsigned short *)(FB_BASE + g_fd_coltab[x] + g_fd_rowtab[y]);
                int n = width;

                do {
                    unsigned int c = pal565[*src >> 4];

                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            c = blend565(c, *dst);
                        *dst = (unsigned short)c;
                    }
                    dst++;
                    c = pal565[*src & 0xf];
                    src++;
                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            c = blend565(c, *dst);
                        *dst = (unsigned short)c;
                    }
                    dst++;
                } while (--n != 0);
                y++;
                src += skip;
            } while (--h != 0);
            return;
        }
        if (g_surface_bpp == 15) {
            do {
                unsigned short *dst = (unsigned short *)(FB_BASE + g_fd_coltab[x] + g_fd_rowtab[y]);
                int n = width;

                do {
                    unsigned int c = pal[*src >> 4];

                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            c = blend555(c, *dst);
                        *dst = pack555(c);
                    }
                    dst++;
                    c = pal[*src & 0xf];
                    if (c >= 0x10000000) {
                        if (c < 0xfc000000)
                            c = blend555(c, *dst);
                        *dst = pack555(c);
                    }
                    dst++;
                    src++;
                } while (--n != 0);
                y++;
                src += skip;
            } while (--h != 0);
            return;
        }
        if (g_surface_bpp == 8) {
            swgfx_expand_4bpp_rows(SF_RAMP(font), src, (unsigned char *)(FB_BASE + g_fd_rowtab[y] + x),
                                   width, h, skip, g_fd_pitch - width * 2);
            return;
        }
    }
    /* slow path: per-pixel blend */
    if (h > 0) {
        int yy = y;

        do {
            int i = 0;

            if (w > 0) {
                int xx = x + 1;

                do {
                    unsigned int b = *src++;

                    if ((b >> 4) != 0)
                        swgfx_plot_pixel_blend(x + i, yy, pal[b >> 4]);
                    if ((b & 0xf) != 0)
                        swgfx_plot_pixel_blend(xx, yy, pal[b & 0xf]);
                    i += 2;
                    xx += 2;
                } while (i < w);
            }
            src += pitch - width;
            yy++;
        } while (yy < y + h);
    }
}

/* premultiplies R,G,B by alpha/255 (+0x80 rounding). EAX on return is the last blue value (src pointer when
   count <= 0); nothing uses it */
/* 0x554f50 */
unsigned int sfsoft_premultiply_argb(unsigned int *src, unsigned int *dst, int count)
{
    unsigned int res = (unsigned int)(uintptr_t)src;   /* garbage EAX, low half of the pointer (R09a) */
    int i;

    for (i = 0; i < count; i++) {
        unsigned int c = *src++;
        unsigned int a = c >> 24;
        unsigned int r = (((c >> 16) & 0xff) * a + 0x80) / 0xff;
        unsigned int g = (((c >> 8) & 0xff) * a + 0x80) / 0xff;
        unsigned int b = ((c & 0xff) * a + 0x80) / 0xff;

        *dst++ = a << 24 | r << 16 | g << 8 | b;
        res = b;
    }
    return res;
}

/* packs 8-bit R,G,B into 5/6/5 (with +0x80 rounding), keeps the alpha byte */
/* 0x554ff0 */
void sfsoft_argb_to_565(unsigned int *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int c = *src++;
        unsigned int r = (((c >> 16) & 0xff) * 0x1f + 0x80) / 0xff;
        unsigned int g = (((c >> 8) & 0xff) * 0x3f + 0x80) / 0xff;
        unsigned int b = ((c & 0xff) * 0x1f + 0x80) / 0xff;

        *dst++ = (c & 0xff000000) | r << 11 | g << 5 | b;
    }
}

/* allocates a font object; returns it (EAX) */
/* 0x555090 */
void *sfsoft_create_font_obj(int a, int b)
{
    int *obj = (int *)sfsoft_alloc(PSIZE(SoftFont));

    SF_RAMP(obj) = 0;
    obj[0] = a;
    obj[1] = b;
    return obj;
}

/* sets the 16 glyph colors (rgba16), converts them, builds the 8bpp ramp when the surface depth is <= 8 */
/* 0x5550b0 */
int sfsoft_set_font_palette(void *obj, unsigned char *p, unsigned int *rgba16)
{
    int *o = (int *)obj;

    SF_IMG(o) = p;
    o[2] = g_surface_bpp;
    sfsoft_premultiply_argb(rgba16, (unsigned int *)((char *)obj + 0x14), 0x10);
    sfsoft_argb_to_565((unsigned int *)((char *)obj + 0x14), (unsigned int *)((char *)obj + 0x54), 0x10);
    if (o[2] <= 8) {
        if (SF_RAMP(o) == 0)
            SF_RAMP(o) = (unsigned char *)sfsoft_alloc(0x1000);
        sfsoft_build_glyph_ramp((unsigned char *)obj + 0x14, SF_RAMP(o));
    }
    return 1;
}

/* frees the ramp and the object; EAX = mem_free's result (0 for a NULL object) */
/* 0x555120 */
int sfsoft_free_font_obj(void *obj)
{
    if (obj == NULL)
        return 0;
    if (SF_RAMP(obj) != 0)
        mem_free(SF_RAMP(obj));
    return mem_free(obj);
}

/* selects the font object used by the blit */
/* 0x555140 */
int sfsoft_set_surface(void *surface)
{
    g_font_obj = (int *)surface;
    return 1;
}

/* draws `count` glyph quads (32 floats each: x,y at [0],[1]; u,v at [6],[7]; right/bottom edges at [14],[23]) */
/* 0x555150 */
int sfsoft_draw_quads(int count, float *quads)
{
    int n4 = count * 4;
    int i = 0;

    if (n4 > 0) {
        do {
            int x = cc_fistp(quads[0]);
            int y = cc_fistp(quads[1]);
            int u = cc_fistp(quads[6]);
            int v = cc_fistp(quads[7]);
            float wf = quads[14] - (double)(unsigned int)u;
            int w = cc_fistp(wf);
            int h = cc_fistp(quads[23] - (double)(unsigned int)v);

            i += 4;
            sfsoft_blit_glyph_4bpp(x, y, u, v, w, h);
            quads += 0x20;
        } while (i < n4);
    }
    return 1;
}

/* mem_alloc with the SOFTFONT tag and the default heap flags */
/* 0x555210 */
void *sfsoft_alloc(int size)
{
    return mem_alloc(&DAT_005aa270, size, g_heap_default_flags);
}

/* spec R06 T05: was assembly (jmp mem_free), in a table of the driver */
/* 0x555230 */
int sfsoft_mem_free(void *p)
{
    return mem_free(p);
}
