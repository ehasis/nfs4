/* seg301: software image helpers: palette search, color conversion, memmove-style blit copies, image dims. Platform library. */
#include "nfs4.h"

#define g_pal_rgb(i, c)     (*(unsigned char *)((char *)&g_palette + (i) * 4 + (c)))   /* 256 palette entries, 4 bytes each */
#define g_pal_used(i)       (*(unsigned char *)((char *)&g_used_flags + (i)))

/* index of the used palette entry with the smallest squared RGB distance to rgb (pal is not read) */
/* 0x555540 */
int sfsoft_find_nearest_palette(void *pal, unsigned int rgb)
{
    int best = 99999, best_idx = 0, i;
    int r = rgb & 0xff, g = (rgb >> 8) & 0xff, b = (rgb >> 16) & 0xff;
    int dr, dg, db, d;

    (void)pal;
    for (i = 0; i < 0x100; i++) {
        if (g_pal_used(i) != 0) {
            dg = g - g_pal_rgb(i, 1);
            db = b - g_pal_rgb(i, 2);
            dr = r - g_pal_rgb(i, 0);
            d = dr * dr + dg * dg + db * db;
            if (d < best) {
                best = d;
                best_idx = i;
            }
        }
    }
    return best_idx;
}

/* converts 0x00RRGGBB (a=0..) to a pixel of the current surface depth (8: palette, 15: 1555, 16: 565, >=24: as is) */
/* 0x5555e0 */
unsigned int img_color_to_pixel(unsigned int argb)
{
    unsigned char bpp = g_surface_bpp;

    if (bpp <= 8) {
        if (g_invmap == NULL)
            return sfsoft_find_nearest_palette((void *)&g_palette, argb);
        return g_invmap[((argb >> 3) & 0x1f) + ((argb & 0xf80000) >> 9) + ((argb & 0xf800) >> 6)];
    }
    if (bpp == 0xf) {
        if (argb == 0)
            return 0;
        return ((argb & 0xf80000) >> 9) + ((argb >> 3) & 0x1f) + 0x8000 + ((argb & 0xf800) >> 6);
    }
    if (bpp == 0x10)
        return ((argb & 0xf80000) >> 8) + ((argb >> 3) & 0x1f) + ((argb & 0xfc00) >> 5);
    if (bpp < 0x18)
        return 0;
    return argb;
}

/* forward copy: head bytes, then n>>2 dwords (unrolled by 16 in the original), then n&3 bytes; n counts from the start (head included) */
/* 0x5556f0 */
void blit_copy_forward_unrolled(void *src, void *dst, int n, int head)
{
    unsigned char *s = (unsigned char *)src, *d = (unsigned char *)dst;
    int words, i;

    if (head != 0) {
        n -= head;
        for (i = head; i-- != 0; )
            *d++ = *s++;
    }
    words = n >> 2;
    for (i = 0; i < words; i++) {
        *(unsigned int *)d = *(unsigned int *)s;
        d += 4;
        s += 4;
    }
    for (i = n & 3; i-- != 0; )
        *d++ = *s++;
}

/* memmove: bytes backward when n < 4 or when dst overlaps the end of src, else aligned forward copy */
/* 0x555810 */
void blit_memmove(void *src, void *dst, int n)
{
    unsigned char *s = (unsigned char *)src, *d = (unsigned char *)dst;

    if (n >= 4 && !((uintptr_t)d > (uintptr_t)s && (uintptr_t)d < (uintptr_t)s + n)) {
        blit_copy_forward_unrolled(src, dst, n, (4 - ((unsigned int)(uintptr_t)s & 3)) & 3);
        return;
    }
    d += n;
    s += n;
    while (n-- != 0)
        *--d = *--s;
}

/* copy n/2 bytes */
/* 0x555860 */
void blit_copy_half(void *dst, void *src, int n)
{
    blit_memmove(src, dst, n >> 1);
}

/* copy n pixels of 8bpp */
/* 0x555870 */
void blit_copy_8bpp(void *dst, void *src, unsigned int n)
{
    blit_memmove(src, dst, n);
}

/* copy n pixels of 16bpp */
/* 0x555880 */
void blit_copy_16bpp(void *dst, void *src, int n)
{
    blit_memmove(src, dst, n * 2);
}

/* copy n pixels of 24bpp */
/* 0x555890 */
void blit_copy_24bpp(void *dst, void *src, int n)
{
    blit_memmove(src, dst, n * 3);
}

/* copy n pixels of 32bpp */
/* 0x5558b0 */
void blit_copy_32bpp(void *dst, void *src, int n)
{
    blit_memmove(src, dst, n * 4);
}

/* runs the row blitter 0x5c4858 over the image, then stores w,h (12 bits each) at rec+0xc..0xf */
/* 0x5558d0 */
void img_set_dims(void *rec, unsigned int w, unsigned int h)
{
    img_blit_rows((unsigned int *)rec, w, h, (unsigned int *)NFS4_BLK(DAT_005c4858));   /* a table of the block; the name reads the mirror (R09b) */
    *(unsigned short *)((char *)rec + 0xc) &= 0xf000;
    *(unsigned int *)((char *)rec + 0xc) |= w & 0xfff;
    *(unsigned short *)((char *)rec + 0xe) &= 0xf000;
    *(unsigned int *)((char *)rec + 0xc) |= (h & 0xfff) << 16;
}

/* img_set_dims with the current (sign-extended 12-bit) fields at rec+0xc */
/* 0x555920 */
void img_refresh_dims_a(void *rec)
{
    img_set_dims(rec, (*(int *)((char *)rec + 0xc) << 20) >> 20, (*(int *)((char *)rec + 0xc) << 4) >> 20);
}

/* img_set_dims with the hotspot (shorts at rec+8, rec+0xa) subtracted */
/* 0x555940 */
void img_set_dims_rel_a(void *rec, int x, int y)
{
    img_set_dims(rec, x - *(short *)((char *)rec + 8), y - *(short *)((char *)rec + 0xa));
}

/* duplicate of img_refresh_dims_a */
/* 0x555960 */
void img_refresh_dims_b(void *rec)
{
    img_set_dims(rec, (*(int *)((char *)rec + 0xc) << 20) >> 20, (*(int *)((char *)rec + 0xc) << 4) >> 20);
}

/* duplicate of img_set_dims_rel_a */
/* 0x555980 */
void img_set_dims_rel_b(void *rec, int x, int y)
{
    img_set_dims(rec, x - *(short *)((char *)rec + 8), y - *(short *)((char *)rec + 0xa));
}
