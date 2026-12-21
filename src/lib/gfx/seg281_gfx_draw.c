/* seg281: color-keyed pixel copies per bpp and keyed sprite blits (gfx_copy_*_skip_*, gfx_draw_sprite_keyed*). Platform library. */
#include "nfs4.h"

#define g_img_kind_tbl(i)   (*(unsigned char *)((char *)&g_bpp_tbl + (i)))   /* image tag (low 7 bits) -> pixel format class */
#define g_pal(i)            (*(unsigned int *)((char *)&g_palette + (i) * 4))

/* copies the non-zero 4bpp pixels (nibbles; even index = low nibble) of src into dst */
/* 0x551bd0 */
void gfx_merge_4bpp_nonzero(unsigned char *src, unsigned char *dst, int n)
{
    int i, off;
    unsigned char v;

    for (i = 0; i < n; i++) {
        off = i >> 1;
        if (i & 1)
            v = (unsigned char)(src[off] >> 4);
        else
            v = src[off] & 0xf;
        if (v != 0) {
            if (i & 1)
                dst[off] = (unsigned char)((v << 4) | (dst[off] & 0x0f));
            else
                dst[off] = (unsigned char)(v | (dst[off] & 0xf0));
        }
    }
}

/* 8bpp copy: src 0xff is transparent (dst skipped); n >= 1 (the original runs away for 0) */
/* 0x551c40 */
void gfx_copy_8bpp_skip_ff(char *src, char *dst, int n)
{
    char c;

    do {
        c = *src++;
        if (c != (char)0xff)
            *dst = c;
        dst++;
    } while (--n != 0);
}

/* 16bpp copy skipping zero source pixels */
/* 0x551c60 */
void gfx_copy_16bpp_skip_zero(short *src, short *dst, int n)
{
    do {
        if (*src != 0)
            *dst = *src;
        dst++;
        src++;
    } while (--n != 0);
}

/* 24bpp copy skipping source pixels whose 3 bytes are zero (reads the dword at src-1, like the original) */
/* 0x551c90 */
void gfx_copy_24bpp_skip_zero(unsigned char *src, unsigned char *dst, int n)
{
    do {
        if ((*(unsigned int *)(src - 1) >> 8) != 0) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
        dst += 3;
        src += 3;
    } while (--n != 0);
}

/* 32bpp copy skipping source pixels with alpha 0 */
/* 0x551ce0 */
void gfx_copy_32bpp_skip_alpha0(unsigned int *src, unsigned int *dst, int n)
{
    do {
        if ((*src >> 24) != 0)
            *dst = *src;
        dst++;
        src++;
    } while (--n != 0);
}

/* Blits with the color-key blitter set 0x5c4430. Temporarily zeroes one palette entry (0 for kind
   4, else 255) so it acts as the transparent color; 8-bit images on a 16bpp surface get a 565 palette. */
/* 0x551d10 */
void gfx_draw_sprite_keyed(unsigned int *img, int x, int y)
{
    unsigned int pal8888[256];
    unsigned char kind;
    int idx;
    unsigned int saved;

    kind = g_img_kind_tbl(img[0] & 0x7f);
    if (kind == 4)
        idx = 0;
    else
        idx = 0xff;
    saved = g_pal(idx);
    g_blit_hook = 0;
    g_pal(idx) = 0;
    if (kind == 8 && g_surface_bpp == 0x10) {
        DAT_009e9500 = img_palette_to_8888_565(img, pal8888);
        g_blit_key = 0x7b;
        g_blit_hook = (uintptr_t)pix_row_8_to_16_pal_skip_ff;
    }
    img_blit_rows(img, x, y, &DAT_005c4430);
    g_blit_key = 0;
    g_pal(idx) = saved;
}

/* draw at the position stored in the image (sign-extended 12-bit fields of img[3]) */
/* 0x551dc0 */
void gfx_draw_sprite_keyed_at_origin(unsigned int *img)
{
    gfx_draw_sprite_keyed(img, (int)(img[3] << 20) >> 20, (int)(img[3] << 4) >> 20);
}

/* draw with the hotspot (shorts at img+8, img+0xa) subtracted */
/* 0x551de0 */
void gfx_draw_sprite_keyed_hot(unsigned int *img, int x, int y)
{
    gfx_draw_sprite_keyed(img, x - *(short *)((char *)img + 8), y - *(short *)((char *)img + 0xa));
}

/* duplicate of gfx_draw_sprite_keyed_at_origin */
/* 0x551e00 */
void gfx_draw_sprite_keyed_at_origin_b(unsigned int *img)
{
    gfx_draw_sprite_keyed(img, (int)(img[3] << 20) >> 20, (int)(img[3] << 4) >> 20);
}

/* duplicate of gfx_draw_sprite_keyed_hot */
/* 0x551e20 */
void gfx_draw_sprite_keyed_hot_b(unsigned int *img, int x, int y)
{
    gfx_draw_sprite_keyed(img, x - *(short *)((char *)img + 8), y - *(short *)((char *)img + 0xa));
}
