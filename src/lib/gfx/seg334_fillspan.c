/* seg334: span fill routines per bit depth (fillspan_*) and the rectangle fill setup. Platform library. */
#include "nfs4.h"


/* The span functions sit in a per-bpp table (0x5c5f1c) and are called as (x, dst, npixels) with the
   first argument unused; the color is the global g_fill_color. */

/* 4bpp: 2 pixels per byte */
/* 0x560570 */
void fillspan_4bpp(int unused, void *dst, int npixels)
{
    (void)unused;
    memfill(dst, npixels >> 1, g_fill_color);
}

/* 8bpp */
/* 0x560590 */
void fillspan_8bpp(int unused, void *dst, unsigned int npixels)
{
    (void)unused;
    memfill(dst, npixels, g_fill_color);
}

/* 16bpp */
/* 0x5605a0 */
void fillspan_16bpp(int unused, void *dst, int npixels)
{
    (void)unused;
    memfill(dst, npixels * 2, g_fill_color);
}

/* 24bpp. Original bug reproduced: it never reads the fill color; every pixel just rewrites its own 3
   bytes with the dword read at dst-1, so the span is left unchanged (it does read one byte before dst). */
/* 0x5605d0 */
void fillspan_24bpp(int unused, unsigned short *dst, int npixels)
{
    (void)unused;
    do {
        *dst = (unsigned short)(*(unsigned int *)((char *)dst - 1) >> 8);
        *(unsigned char *)(dst + 1) = (unsigned char)(*(unsigned int *)((char *)dst - 1) >> 24);
        dst = (unsigned short *)((char *)dst + 3);
    } while (--npixels != 0);
}

/* 32bpp */
/* 0x560610 */
void fillspan_32bpp(int unused, void *dst, int npixels)
{
    (void)unused;
    memfill(dst, npixels << 2, g_fill_color);
}

void fillspan_spin(int a, int b, unsigned int n);
/* Fills the rect (a,b,c,d) with a color: replicates the pixel value over a dword for 4/8/15/16 bpp,
   stores it in g_fill_color and runs the row blitter with the span table 0x5c5f1c over a temporary
   16-byte shape header (flags byte at +0, width c at +4, height d at +6). */
/* 0x560630 */
void fillspan_rect_setup(int a, int b, int c, int d, int color)
{
    unsigned int hdr[5];
    unsigned int t;
    unsigned char bpp = g_surface_bpp;

    if (bpp < 8) {
        if (bpp == 4) {
            color &= 0xf;
            color |= color << 4;
        }
    } else if (bpp == 8) {
        t = color & 0xff;
        t |= t << 8;
        color = t | (t << 16);
    } else if (bpp == 0xf || bpp == 0x10) {
        t = color & 0xffff;
        color = t | (t << 16);
    }
    g_fill_color = color;
    *(void **)&g_span_hook = NULL;          /* g_span_hook (unsigned int in the data block): a function pointer */
    if (g_surface_bpp == 0x10 && g_span_hook_ok != 0)
        *(void **)&g_span_hook = (void *)(uintptr_t)fillspan_spin;
    hdr[0] = g_surface_flags;
    hdr[1] = ((unsigned int)(unsigned short)d << 16) | (unsigned short)c;
    hdr[2] = 0;                     /* uninitialised stack bytes in the original */
    hdr[3] = 0;
    hdr[4] = 0;
    img_blit_rows(hdr, a, b, (unsigned int *)NFS4_BLK(DAT_005c5f1c));   /* a table of the block; the name reads the mirror (R09b) */
}

/* spec R06 T05: g_span_hook (0x5605c0, was assembly: dec ebx / jne / ret), a delay of n turns
   with n in EBX; nothing calls it */
/* 0x5605c0 */
void fillspan_spin(int a, int b, unsigned int n)
{
    volatile unsigned int k = n;

    (void)a;
    (void)b;
    while (--k != 0)
        ;
}
