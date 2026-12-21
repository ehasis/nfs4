/* seg405: image (SHP) format conversion and blitting rows (img_*) and the pix_row_* pixel row
   packers/unpackers. Row converters are watcall (src EAX, dst EDX, count EBX). */
#include "nfs4.h"
#include <stdio.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

typedef void (*pix_row_fn)(void *src, void *dst, int n);

/* row routine i of a blitter table (words [0..6] are function pointers, [7] and [8] integers); the tables are in the
   data block (0x5c4430, 0x5c4858, 0x5c5f1c, the ones of 0x5c4420): the pointer words in its mirror (spec R09b) */
#define BLIT_FN(b, i)   (*(pix_row_fn *)PSLOT_DATA((unsigned int *)(b) + (i)))   /* block words: 4 bytes apart (R09b T10) */
/* g_fb_base (int in the data block): the frame buffer base pointer */
#define FB_BASE         (*(unsigned char **)&g_fb_base)


/* 0x568d33: unnamed row converter (1555 -> 565, same register convention) */
void pix_row_1555_to_565(int, int, int);
#define pix_row_1555_to_565_hidden ((pix_row_fn)(uintptr_t)pix_row_1555_to_565)

/* runs the row converter DAT_00a11338 into a stack row, then the real blitter DAT_00a11334 */
/* 0x56b110 */
void img_run_convert_then_draw(void *src, void *dst, int n)
{
    char tmp[0x1900];

    (*(pix_row_fn *)&DAT_00a11338)(src, tmp, n);
    (*(pix_row_fn *)&DAT_00a11334)(tmp, dst, n);
}

/* blit an image into the current surface row by row, clipped to the clip rectangle. The blitter table
   holds one row routine per destination bpp (4, 8, 15, 16, 24, 32 at [0..5]), [6] a forced row
   routine, [7] the conversion mode (1/2/other) and [8] a forced destination format tag. */
/* 0x56b140 */
void img_blit_rows(unsigned int *img, int x, int y, unsigned int *blitter)
{
    unsigned int fmt = g_surface_flags;
    pix_row_fn draw_fn = BLIT_FN(blitter, 6);
    pix_row_fn fn;
    unsigned int *converted = 0;
    int w, h, pbits, rowb, pad, srcrow, dstrow, dpad, dpitch, spitch, off, t, s;
    unsigned char *srcp;

    (*(pix_row_fn *)&DAT_00a11338) = 0;
    if (blitter[8] != 0)
        fmt = blitter[8];
    if (draw_fn == 0 && (*img & 0xff) != fmt) {
        int flag = (blitter[7] == 2) ? 0 : 1;

        draw_fn = (pix_row_fn)img_find_row_converter(img, fmt, flag);
        if (draw_fn == 0) {
            if (blitter[7] == 1)
                img = img_convert_format(img, fmt, 1, 1);
            else
                img = img_convert_format(img, fmt, 0, flag);
            converted = img;
        } else if (blitter[7] != 2) {
            (*(pix_row_fn *)&DAT_00a11338) = draw_fn;
            draw_fn = 0;
        }
    }
    srcp = (unsigned char *)(img + 4);
    w = *(short *)((char *)img + 4);
    h = *(short *)((char *)img + 6);
    pbits = ((&g_bpp_tbl)[*img & 0x7f] + 1) & 0xfe;
    rowb = (w * pbits) >> 3;
    pad = shp_get_pixel_data_size(img) - rowb;
    t = g_clip_top - y;                       /* clip top */
    if (t > 0) {
        srcp += rowb * t;
        y += t;
        h -= t;
    }
    t = y + h - g_clip_bottom;                   /* clip bottom */
    if (t > 0)
        h -= t;
    t = g_clip_left - x;                       /* clip left */
    if (t > 0) {
        s = (t * pbits) >> 3;
        srcp += s;
        w -= t;
        x += t;
        pad += s;
    }
    t = x + w - g_clip_right;                   /* clip right */
    if (t > 0) {
        s = (t * pbits) >> 3;
        w -= t;
        pad += s;
    }
    if (w > 0 && h > 0) {
        int cnt;

        srcrow = (pbits * w) >> 3;
        dstrow = (((g_surface_bpp + 1) & 0xfe) * w) >> 3;
        off = g_fd_rowtab[y] + g_fd_coltab[x];
        dpad = g_fd_pitch - dstrow;
        cnt = h;
        if (draw_fn != 0) {
            fn = draw_fn;
        } else {
            unsigned int bpp = g_surface_bpp;

            fn = 0;
            if (bpp == 4) fn = BLIT_FN(blitter, 0);
            else if (bpp == 8) fn = BLIT_FN(blitter, 1);
            else if (bpp == 15) fn = BLIT_FN(blitter, 2);
            else if (bpp == 16) fn = BLIT_FN(blitter, 3);
            else if (bpp == 24) fn = BLIT_FN(blitter, 4);
            else if (bpp == 32) fn = BLIT_FN(blitter, 5);
            if ((*(pix_row_fn *)&DAT_00a11338) != 0) {
                (*(pix_row_fn *)&DAT_00a11334) = fn;
                fn = (pix_row_fn)(uintptr_t)img_run_convert_then_draw;
            }
        }
        dpitch = dstrow + dpad;
        spitch = srcrow + pad;
        if (DAT_005c44a4 != 0) {
            int acc = 0;

            do {
                fn(srcp, (void *)(FB_BASE + off), w);
                off += dpitch;
                srcp += spitch;
                acc += w;
                if (acc > DAT_005c3990) {
                    acc = 0;
                    if (vid_update_hooked_or_ddraw() == 0)
                        return;
                }
            } while (--cnt != 0);
        } else if (dpad != 0 || pad != 0 || fn == (pix_row_fn)(uintptr_t)img_run_convert_then_draw) {
            do {
                fn(srcp, (void *)(FB_BASE + off), w);
                off += dpitch;
                srcp += spitch;
            } while (--cnt != 0);
        } else {
            /* contiguous in source and destination: one call for the whole block */
            fn(srcp, (void *)(FB_BASE + off), w * cnt);
        }
    }
    if (converted != 0)
        mem_free(converted);
}

/* 8-bit pixels (low nibble) -> two per byte, even index in the low nibble (read-modify-write) */
/* 0x56b580 */
void pix_row_pack_8_to_4(unsigned char *src, unsigned char *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned char *p = dst + (i >> 1);

        if (i & 1)
            *p = (unsigned char)(((src[i] & 0x0f) << 4) | (*p & 0x0f));
        else
            *p = (unsigned char)((*p & 0xf0) | (src[i] & 0x0f));
    }
}

/* 0x56b5e0 */
void pix_row_unpack_4_to_8(unsigned char *src, unsigned char *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned char b = src[i >> 1];

        dst[i] = (i & 1) ? (unsigned char)(b >> 4) : (unsigned char)(b & 0x0f);
    }
}

/* RGB565 -> 8-bit: through the 15-bit lookup table when set, else the nearest colour of the surface */
/* 0x56b630 */
void pix_row_565_to_8(unsigned short *src, unsigned char *dst, int count)
{
    int i;

    if (g_invmap == 0) {
        for (i = 0; i < count; i++) {
            unsigned int v = src[i];
            unsigned int argb = ((v >> 11 & 0x1f) << 19) | 0xff000000u | ((v >> 5 & 0x3f) << 10) | ((v & 0x1f) << 3);

            dst[i] = (unsigned char)img_color_to_pixel(argb);
        }
    } else {
        for (i = 0; i < count; i++) {
            unsigned int v = src[i];
            unsigned int idx = ((v >> 11 & 0x1f) << 10) | (((v >> 5 & 0x3f) >> 1) << 5) | (v & 0x1f);

            dst[i] = g_invmap[idx];
        }
    }
}

/* ARGB8888 -> 1555, bit 15 set when alpha >= 0x40 (colour key style) */
/* 0x56b700 */
void pix_row_8888_to_1555_keyed(unsigned int *src, short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];
        unsigned int r = 0;

        if (v >= 0x40000000u)
            r = ((v & 0xf80000) >> 9) + ((v >> 3) & 0x1f) + ((v & 0xf800) >> 6) + 0x8000;
        dst[i] = (short)r;
    }
}

/* ARGB8888 -> 1555, bit 15 set for every nonzero pixel */
/* 0x56b760 */
void pix_row_8888_to_1555(unsigned int *src, short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        if (v != 0)
            v = ((v & 0xf80000) >> 9) + ((v >> 3) & 0x1f) + ((v & 0xf800) >> 6) + 0x8000;
        dst[i] = (short)v;
    }
}

/* low 16 bits of each 32-bit source pixel */
/* 0x56b7d0 */
void pix_row_32_to_16_lowword(unsigned short *src, unsigned short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++)
        dst[i] = src[i * 2];
}

/* ARGB8888 -> 565; alpha < 0x40 gives 0 and a converted 0 is forced to 1 so it differs from "empty" */
/* 0x56b800 */
void pix_row_8888_to_565_keyed(unsigned int *src, short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];
        unsigned int r = 0;

        if (v >= 0x40000000u) {
            r = ((v & 0xf80000) >> 8) + ((v >> 3) & 0x1f) + ((v & 0xfc00) >> 5);
            if ((unsigned short)r == 0)
                r = 1;
        }
        dst[i] = (short)r;
    }
}

/* 0x56b860 */
void pix_row_8888_to_565(unsigned int *src, short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        dst[i] = (short)(((v & 0xf80000) >> 8) + ((v >> 3) & 0x1f) + ((v & 0xfc00) >> 5));
    }
}

/* top nibble of each of the 4 bytes: ARGB4444 */
/* 0x56b8c0 */
void pix_row_8888_to_4444(unsigned char *src, unsigned short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int a = src[3] >> 4, r = src[2] >> 4, g = src[1] >> 4, b = src[0] >> 4;

        dst[i] = (unsigned short)((a << 12) | (r << 8) | (g << 4) | b);
        src += 4;
    }
}

/* 1555 -> 4444: pixels equal to the colour key become 0, others get alpha 0xf */
/* 0x56b930 */
void pix_row_1555_to_4444_keyed(unsigned short *src, unsigned short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        if ((int)v == DAT_005c6d80)
            dst[i] = 0;
        else
            dst[i] = (unsigned short)((((v >> 12) & 0xf) << 8) | 0xf000 | (((v >> 7) & 0xf) << 4) | ((v >> 1) & 0xf));
    }
}

/* ARGB8888 -> alpha byte kept, low 24 bits replaced by the 565 value */
/* 0x56b9b0 */
void pix_row_8888_to_565_keep_alpha(unsigned int *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        dst[i] = (v & 0xff000000u) | (((v & 0xf80000) >> 8) + ((v >> 3) & 0x1f) + ((v & 0xfc00) >> 5));
    }
}

/* 8-bit indices -> 3 bytes per pixel from the 4-byte palette DAT_005c6d88 */
/* 0x56ba10 */
void pix_row_8_to_24_pal(unsigned char *src, unsigned char *dst, int count)
{
    unsigned char *pal = DAT_005c6d88;
    int i;

    for (i = 0; i < count; i++) {
        unsigned char *e = pal + src[i] * 4;

        dst[0] = e[0];
        dst[1] = e[1];
        dst[2] = e[2];
        dst += 3;
    }
}

/* 565 -> 3 bytes (b, g, r) */
/* 0x56ba60 */
void pix_row_565_to_24(unsigned short *src, unsigned char *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        dst[0] = (unsigned char)((v & 0x1f) << 3);
        dst[1] = (unsigned char)(((v >> 5) & 0x3f) << 2);
        dst[2] = (unsigned char)(((v >> 11) & 0x1f) << 3);
        dst += 3;
    }
}

/* 0x56bad0 */
void pix_row_copy_24(void *src, void *dst, int count)
{
    bcopy(src, dst, count * 3);
}

/* 4-byte pixels -> first 3 bytes of each */
/* 0x56baf0 */
void pix_row_32_to_24(unsigned char *src, unsigned char *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        src += 4;
        dst += 3;
    }
}

/* 1555 -> ARGB8888, colour key -> 0, else alpha 0xff */
/* 0x56bb50 */
void pix_row_1555_to_8888_keyed(unsigned short *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        if ((int)v == DAT_005c6d80)
            dst[i] = 0;
        else
            dst[i] = (((v >> 5) & 0x1f) << 11) | (((v >> 10) & 0x1f) << 19) | 0xff000000u | ((v & 0x1f) << 3);
    }
}

/* 565 -> ARGB8888, colour key -> 0, else alpha 0xff */
/* 0x56bbc0 */
void pix_row_565_to_8888_keyed(unsigned short *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];

        if ((int)v == DAT_005c6d80)
            dst[i] = 0;
        else
            dst[i] = ((v & 0x1f) << 3) | (((v >> 11) & 0x1f) << 19) | 0xff000000u | (((v >> 5) & 0x3f) << 10);
    }
}

/* each 4-bit channel n -> n | n << 4 */
/* 0x56bc40 */
void pix_row_4444_to_8888(unsigned short *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];
        unsigned int a = (v >> 12) & 0xf, r = (v >> 8) & 0xf, g = (v >> 4) & 0xf, b = v & 0xf;

        a |= a << 4;
        r |= r << 4;
        g |= g << 4;
        b |= b << 4;
        dst[i] = (a << 24) | (r << 16) | (g << 8) | b;
    }
}

/* source stride 4 bytes: 16-bit 1555 colour + alpha byte at +3; result alpha << 24 | 888 colour */
/* 0x56bcd0 */
void pix_row_1555_to_8888_alpha_byte(unsigned short *src, unsigned int *dst, int count)
{
    unsigned char *s = (unsigned char *)src;
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = *(unsigned short *)s;

        dst[i] = (((v >> 10) & 0x1f) << 19) | ((unsigned int)s[3] << 24) | (((v >> 5) & 0x1f) << 11) | ((v & 0x1f) << 3);
        s += 4;
    }
}

/* same with a 565 colour */
/* 0x56bd50 */
void pix_row_565_to_8888_alpha_byte(unsigned short *src, unsigned int *dst, int count)
{
    unsigned char *s = (unsigned char *)src;
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = *(unsigned short *)s;

        dst[i] = (((v >> 11) & 0x1f) << 19) | ((unsigned int)s[3] << 24) | (((v >> 5) & 0x3f) << 10) | ((v & 0x1f) << 3);
        s += 4;
    }
}

/* 3-byte pixels -> 0xff000000 | src[2] << 16 | src[1] << 8 | src[0] */
/* 0x56bdd0 */
void pix_row_24_to_8888(unsigned char *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        dst[i] = ((unsigned int)src[2] << 16) | 0xff000000u | ((unsigned int)src[1] << 8) | src[0];
        src += 3;
    }
}

/* image tag -> index 0..7 into the converter tables (-1 when unknown). The original jumps into the
   code of an unnamed bits-per-pixel helper at 0x56be30 for some tags; this is just the tag switch. */
/* 0x56be80 */
int img_format_index(unsigned int tag)
{
    switch (tag) {
    case 0x40: return 0;
    case 0x41: return 1;
    case 0x42: return 7;
    case 0x43: return 4;
    case 0x6d: return 6;
    case 0x78: return 3;
    case 0x7a: return 0;
    case 0x7b: return 1;
    case 0x7d: return 5;
    case 0x7e: return 2;
    case 0x7f: return 4;
    }
    return -1;
}

/* palette of an image as 256 ARGB8888 entries (written to out, or a pointer into the image/default) */
/* 0x56bee0 */
unsigned int *img_palette_to_8888(unsigned int *img, unsigned int *out)
{
    unsigned int *chunk = img_find_bitmap_chunk(img);
    unsigned char *data;
    unsigned int tag;
    int count;
    unsigned short tmp[256];

    if (chunk == 0)
        return (&g_palette);
    tag = *chunk & 0xff;
    data = (unsigned char *)(chunk + 4);
    if (tag == 0x2a)
        return (unsigned int *)data;
    count = *(short *)((char *)chunk + 4);
    out[255] = 0;
    switch (tag) {
    case 0x24: pal_rgb_to_bgra(count, data, (unsigned char *)out); break;
    case 0x29: pix_row_565_to_8888_keyed((unsigned short *)data, out, count); break;
    case 0x2d: pix_row_1555_to_8888_keyed((unsigned short *)data, out, count); break;
    case 0x2c: pix_row_565_to_8888_alpha_byte((unsigned short *)data, out, count); break;
    case 0x2e: pix_row_1555_to_8888_alpha_byte((unsigned short *)data, out, count); break;
    case 0x22: pal_6bit_to_8bit_bgra(count, data, (unsigned char *)out); break;
    case 0x23:
        pix_row_swap_rb_1555((unsigned int *)data, (unsigned int *)tmp, 0x100);
        pix_row_1555_to_8888_keyed(tmp, out, 0x100);
        break;
    }
    return out;
}

/* palette of an image as 16-bit 565 entries */
/* 0x56bfd0 */
unsigned int *img_palette_to_16bit(unsigned int *img, unsigned int *out)
{
    unsigned int *chunk = img_find_bitmap_chunk(img);
    unsigned char *data;
    unsigned int tag;
    int count;
    unsigned int tmp[256];

    if (chunk == 0) {
        pix_row_8888_to_565_keyed((&g_palette), (short *)out, 0x100);
        return out;
    }
    tag = *chunk & 0xff;
    data = (unsigned char *)(chunk + 4);
    if (tag == 0x29)
        return (unsigned int *)data;
    count = *(short *)((char *)chunk + 4);
    *(short *)((char *)out + 0x1fe) = 0;
    switch (tag) {
    case 0x24:
        pal_rgb_to_bgra(count, data, (unsigned char *)tmp);
        pix_row_8888_to_565_keyed(tmp, (short *)out, count);
        break;
    case 0x2c: pix_row_32_to_16_lowword((unsigned short *)data, (unsigned short *)out, count); break;
    case 0x2e:
        pix_row_32_to_16_lowword((unsigned short *)data, (unsigned short *)tmp, count);
        pix_row_1555_to_565_hidden(tmp, out, count);
        break;
    case 0x2d: pix_row_1555_to_565_hidden(data, out, count); break;
    case 0x2a: pix_row_8888_to_565_keyed((unsigned int *)data, (short *)out, count); break;
    case 0x22:
        pal_6bit_to_8bit_bgra(count, data, (unsigned char *)tmp);
        pix_row_8888_to_565_keyed(tmp, (short *)out, count);
        break;
    case 0x23: pix_row_swap_rb_1555((unsigned int *)data, out, count); break;
    }
    return out;
}

/* palette as ARGB entries whose colour part is the 565 value (alpha kept) */
/* 0x56c0d0 */
unsigned int *img_palette_to_8888_565(unsigned int *img, unsigned int *out)
{
    unsigned int *chunk = img_find_bitmap_chunk(img);
    unsigned char *data;
    unsigned int tag;
    int count;
    unsigned int tmp[256];

    if (chunk == 0) {
        pix_row_8888_to_565_keep_alpha((&g_palette), out, 0x100);
        return out;
    }
    tag = *chunk & 0xff;
    data = (unsigned char *)(chunk + 4);
    if (tag == 0x2c)
        return (unsigned int *)data;
    count = *(short *)((char *)chunk + 4);
    out[255] = 0;
    switch (tag) {
    case 0x24:
        pal_rgb_to_bgra(count, data, (unsigned char *)tmp);
        pix_row_8888_to_565_keep_alpha(tmp, out, count);
        break;
    case 0x29:
        pix_row_565_to_8888_keyed((unsigned short *)data, tmp, count);
        pix_row_8888_to_565_keep_alpha(tmp, out, count);
        break;
    case 0x2d:
        pix_row_1555_to_8888_keyed((unsigned short *)data, tmp, count);
        pix_row_8888_to_565_keep_alpha(tmp, out, count);
        break;
    case 0x2e:
        pix_row_1555_to_8888_alpha_byte((unsigned short *)data, tmp, count);
        pix_row_8888_to_565_keep_alpha(tmp, out, count);
        break;
    case 0x2a: pix_row_8888_to_565_keep_alpha((unsigned int *)data, out, count); break;
    case 0x22:
        pal_6bit_to_8bit_bgra(count, data, (unsigned char *)tmp);
        pix_row_8888_to_565_keep_alpha(tmp, out, count);
        break;
    case 0x23:
        pix_row_swap_rb_1555((unsigned int *)data, out, count);
        pix_row_565_to_8888_keyed((unsigned short *)out, tmp, count);
        pix_row_8888_to_565_keep_alpha(tmp, out, count);
        break;
    }
    return out;
}

/* converts the 8888 palette in DAT_005c6d88 (n entries) into the packed form of the destination
   format, into g_palwork; keyed selects the keyed packers */
static void img_pack_palette(unsigned int dst_fmt, int dstbpp, int keyed, int n)
{
    if (dst_fmt == 0x6d)
        pix_row_8888_to_4444(DAT_005c6d88, (unsigned short *)(&g_pal16), n);
    else if (dstbpp == 15) {
        if (keyed)
            pix_row_8888_to_1555_keyed((unsigned int *)DAT_005c6d88, (short *)(&g_pal16), n);
        else
            pix_row_8888_to_1555((unsigned int *)DAT_005c6d88, (short *)(&g_pal16), n);
    } else if (dstbpp == 16) {
        if (keyed)
            pix_row_8888_to_565_keyed((unsigned int *)DAT_005c6d88, (short *)(&g_pal16), n);
        else
            pix_row_8888_to_565((unsigned int *)DAT_005c6d88, (short *)(&g_pal16), n);
    }
}

/* row converter for img -> dst_fmt (NULL when the tables have none). Palettised sources going to a
   16-bit or 4444 target also prepare the palette (DAT_005c6d88 / g_palwork). */
/* 0x56c230 */
void *img_find_row_converter(unsigned int *img, unsigned int dst_fmt, int flag)
{
    int idx = img_format_index(*img & 0xff) * 8 + img_format_index(dst_fmt);
    unsigned int compat = (&g_compat_tbl)[idx];
    void *res;
    int srcbpp, dstbpp;

    if (dst_fmt != compat)
        return 0;
    idx = img_format_index(*img & 0xff) * 8 + img_format_index(dst_fmt);
    res = flag ? (&g_conv_tbl_alpha)[idx] : (&g_conv_tbl_plain)[idx];
    srcbpp = (&g_bpp_tbl)[*img & 0x7f];
    dstbpp = (&g_bpp_tbl)[compat & 0x7f];
    if (srcbpp > 8 || dstbpp <= 8)
        return res;
    DAT_005c6d88 = (unsigned char *)img_palette_to_8888(img, (&g_pal16));
    img_pack_palette(dst_fmt, dstbpp, flag != 0, 1 << srcbpp);
    return res;
}

/* convert an image to another format (new heap copy, row by row through the converter tables;
   repeats up to 10 times until the tag matches). Compressed (tag bit 0x80) images are unpacked first. */
/* 0x56c3a0 */
unsigned int *img_convert_format(unsigned int *img, unsigned int dst_fmt, int use_cur_palette, int alpha_mode)
{
    int retries = 10;
    unsigned int *prev = 0;
    unsigned int *chunk;
    char tagbuf[32];

    if ((*img & 0xff) & 0x80) {
        int wh = *(short *)((char *)img + 4) * *(short *)((char *)img + 6);
        int size = wh * (&g_bpp_tbl)[*img & 0x7f] + 0x14;
        void *buf = mem_alloc("packed", size, g_heap_default_flags);

        prev = (unsigned int *)buf;
        bcopy(img, buf, wh * (&g_bpp_tbl)[*img & 0x7f] + 0x14);
        img = shp_unpack_copy((unsigned int *)buf);
    }
    chunk = img_find_bitmap_chunk(img);
    for (;;) {
        int idx = img_format_index(*img & 0xff) * 8 + img_format_index(dst_fmt);
        pix_row_fn conv = (pix_row_fn)(alpha_mode ? (&g_conv_tbl_alpha)[idx] : (&g_conv_tbl_plain)[idx]);
        unsigned int compat;
        int srcbpp, dstbpp, e, w, h, srcstride, rowb, i;
        unsigned int *nimg;
        char *sp, *dp;

        idx = img_format_index(*img & 0xff) * 8 + img_format_index(dst_fmt);
        compat = (&g_compat_tbl)[idx];
        srcbpp = (&g_bpp_tbl)[*img & 0x7f];
        dstbpp = (&g_bpp_tbl)[compat & 0x7f];
        e = (dstbpp + 1) & 0xfe;
        w = *(short *)((char *)img + 4);
        h = *(short *)((char *)img + 6);
        srcstride = shp_get_pixel_data_size(img);
        rowb = ((w * e + 7) & ~7) >> 3;
        if (srcbpp <= 8 && dstbpp > 8) {
            int n = 1 << srcbpp;

            if (use_cur_palette != 0) {
                for (i = 0; i < n; i++)
                    (&g_pal16)[i] = (&g_palette)[(&g_pal_idx_tbl)[i]];
                DAT_005c6d88 = (unsigned char *)(&g_pal16);
            } else {
                DAT_005c6d88 = (unsigned char *)img_palette_to_8888(chunk, (&g_pal16));
            }
            img_pack_palette(dst_fmt, dstbpp, alpha_mode != 0, n);
            use_cur_palette = 0;
        }
        sprintf(tagbuf, "%dto%d", srcbpp, dstbpp);
        nimg = (unsigned int *)mem_alloc(tagbuf, h * rowb + 0x14, g_heap_default_flags);
        *(unsigned int *)((char *)nimg + h * rowb + 0x10) = 0x50485343;
        /* header: tag, size, 2 more shorts; bits 12-15 / 28-31 of the dword at +0xc keep the
           (uninitialised) heap contents, as in the original */
        nimg[0] = compat & 0xff;
        *(short *)((char *)nimg + 4) = (short)w;
        *(short *)((char *)nimg + 6) = (short)h;
        *(short *)((char *)nimg + 8) = *(short *)((char *)img + 8);
        *(short *)((char *)nimg + 10) = *(short *)((char *)img + 10);
        nimg[3] = (nimg[3] & 0xf000f000u) | (img[3] & 0x0fff0fffu);
        sp = (char *)img + 0x10;
        dp = (char *)nimg + 0x10;
        for (i = 0; i < h; i++) {
            conv(sp, dp, w);
            dp += rowb;
            sp += srcstride;
        }
        if (prev != 0)
            mem_free(prev);
        img = nimg;
        prev = nimg;
        if ((*nimg & 0xff) == dst_fmt)
            break;
        if (--retries == 0)
            break;
    }
    return img;
}

/* 0x56c790 */
void img_convert_to_format(unsigned int *img, unsigned int dst_fmt)
{
    img_convert_format(img, dst_fmt, 0, 1);
}

/* 0x56c7b0 */
void img_convert_to_bpp(unsigned int *img, unsigned int bpp)
{
    img_convert_format(img, img_format_for_bpp(bpp), 0, 1);
}

/* 8-bit indices -> 16-bit pixels from DAT_009e9500; index 0xff is transparent (skipped) in the pair
   loop, but stops the unaligned head and tail loops. Mirrors the original control flow. */
/* 0x56c7d0 */
void pix_row_8_to_16_pal_skip_ff(unsigned char *src, unsigned int *dst, int count)
{
    unsigned int *tbl = DAT_009e9500;
    unsigned char *s = src;
    unsigned char *d = (unsigned char *)dst;
    int n = count;
    unsigned int a, b, c;

    if (((uintptr_t)d & 3) != 0) {
        n--;
        if (n >= 0) {
            do {
                c = *s;
                if (c == 0xff)
                    break;
                *(unsigned short *)d = (unsigned short)tbl[c];
                s++;
                d += 2;
                n--;
            } while (n >= 0);
        }
        n++;
    }
    n -= 2;
    if (n >= 0) {
        do {
            c = s[0];
            if (c == 0xff) {
                c = s[1];
                if (c != 0xff)
                    *(unsigned short *)(d + 2) = (unsigned short)tbl[c];
            } else {
                a = tbl[c];
                c = s[1];
                if (c == 0xff) {
                    *(unsigned short *)d = (unsigned short)a;
                } else {
                    b = tbl[c];
                    *(unsigned int *)d = (a & 0xffff) | (b << 16);
                }
            }
            s += 2;
            d += 4;
            n -= 2;
        } while (n >= 0);
    }
    n += 2;
    n--;
    if (n >= 0) {
        do {
            c = *s;
            if (c == 0xff)
                break;
            *(unsigned short *)d = (unsigned short)tbl[c];
            s++;
            d += 2;
            n--;
        } while (n >= 0);
    }
}

/* spec R06 T07: these were assembly. Row copiers of the blit table: n pixels of 4 bits ((n + 1) >> 1 bytes),
   8, 16 or 32 bits, through the game's bcopy(src, dst, n) */
/* 0x56b560 */
void img_copy_row4(void *src, void *dst, int n)
{
    bcopy(src, dst, (n + 1) >> 1);
}

/* 0x56b570 */
void img_copy_row8(void *src, void *dst, int n)
{
    bcopy(src, dst, n);
}

/* 0x56b7c0 */
void img_copy_row16(void *src, void *dst, int n)
{
    bcopy(src, dst, n * 2);
}

/* 0x56be20 */
void img_copy_row32(void *src, void *dst, int n)
{
    bcopy(src, dst, n << 2);
}
