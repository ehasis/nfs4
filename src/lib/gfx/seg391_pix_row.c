/* seg391: hand-optimised pixel row converters (565->1555, 8bpp->16bpp palette, 24->8888, red/blue swap).
   All take (src, dst, count) in EAX, EDX, EBX; the originals work two pixels per dword with alignment
   heads/tails, but the result is the same as a plain per-pixel loop. */
#include "nfs4.h"


/* RGB565 -> ARGB1555 (alpha bit left 0): (v & 0xffc0) >> 1 | v & 0x1f */
/* 0x568cb8 */
void pix_row_565_to_1555(unsigned int *src, unsigned int *dst, int count)
{
    unsigned short *s = (unsigned short *)src;
    unsigned short *d = (unsigned short *)dst;
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = s[i];
        d[i] = (unsigned short)(((v & 0xffc0) >> 1) | (v & 0x1f));
    }
}

/* 8bpp indices -> 16-bit pixels through the palette at 0xa1173c */
/* 0x568dd0 */
void pix_row_8_to_16_pal(unsigned char *src, unsigned short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++)
        dst[i] = (((unsigned short *)&g_pal16))[src[i]];
}

/* 24bpp (b,g,r bytes) -> 0xff000000 | b<<16 | g<<8 | r, i.e. the 3 bytes in reverse significance */
/* 0x568e5d */
void pix_row_24_to_8888_swap(unsigned char *src, unsigned int *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        dst[i] = 0xff000000u | ((unsigned int)src[0] << 16) | ((unsigned int)src[1] << 8) | src[2];
        src += 3;
    }
}

/* 1555 pixel: swap the 5-bit fields at bits 10-14 and 0-4, keep bit 15 and the green bits 5-9 */
/* 0x568ec4 */
void pix_row_swap_rb_1555(unsigned int *src, unsigned int *dst, int count)
{
    unsigned short *s = (unsigned short *)src;
    unsigned short *d = (unsigned short *)dst;
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = s[i];
        d[i] = (unsigned short)(((v & 0x7c00) >> 10) | (v & 0x83e0) | ((v & 0x1f) << 10));
    }
}

/* spec R06 T07: the three row converters below were assembly. The table of row converters (0x5c6c..) points to
   them; same convention (src, dst, count) in EAX, EDX, EBX. */

/* ARGB1555 -> RGB565: (v & 0x7fe0) << 1 | v & 0x1f */
/* 0x568d33 */
void pix_row_1555_to_565(unsigned short *src, unsigned short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i];
        dst[i] = (unsigned short)(((v & 0x7fe0) << 1) | (v & 0x1f));
    }
}

/* 8bpp indices -> 32-bit pixels through the palette DAT_005c6d88 points to; like the original, one pixel even
   when count <= 0 */
/* 0x568dae */
void pix_row_8_to_32_pal(unsigned char *src, unsigned int *dst, int count)
{
    const unsigned int *pal = (const unsigned int *)DAT_005c6d88;

    do {
        *dst++ = pal[*src++];
    } while (--count > 0);
}

/* 4bpp (two pixels a byte, low nibble first) -> 16-bit pixels through g_pal16, as the original: two bytes a turn
   while 4 or more pixels are left and dst is dword aligned, then a byte a turn, then a lone low nibble. The
   original reads one byte ahead. When dst is not dword aligned it starts with the byte value 0 instead of src[0]
   (and then goes on from src[1]): kept as it is. */
/* 0x568f35 */
void pix_row_4_to_16(unsigned char *src, unsigned short *dst, int count)
{
    const unsigned short *t = (const unsigned short *)&g_pal16;
    unsigned char *s = src;
    unsigned int *d = (unsigned int *)dst;
    unsigned int a = 0, b, d0, d1;
    int k = count - 4;

    if (((uintptr_t)dst & 2) == 0 && k >= 0) {
        a = s[0];
        b = s[1];
        do {
            d0 = t[a & 15] | (unsigned int)t[a >> 4] << 16;
            s += 2;
            d1 = t[b & 15] | (unsigned int)t[b >> 4] << 16;
            a = s[0];
            b = s[1];
            d[0] = d0;
            d[1] = d1;
            d += 2;
            k -= 4;
        } while (k >= 0);
    }
    k += 2;
    if (k >= 0) {
        do {
            d0 = t[a & 15] | (unsigned int)t[a >> 4] << 16;
            s++;
            a = *s;
            *d++ = d0;
            k -= 2;
        } while (k >= 0);
    }
    if (k + 1 >= 0)
        *(unsigned short *)d = t[a & 15];
}
