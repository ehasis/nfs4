/* seg279: software surface allocation (surf_alloc*). Library module of the platform layer. */
#include "nfs4.h"
#include <stdio.h>


/* Allocates a 0x48-byte surface header plus pixels (pitch*h) and two row tables. Header: +0 magic
   "DNIW", +4/+0x14 width, +8/+0x18 height, +0x1c bpp, +0x1d format, +0x20 -> +0x38 (format dword,
   width/height shorts), +0x28 pitch, +0x2c/+0x30 row tables. NULL on any failure. */
/* The image header (0x10 bytes: format dword, width/height shorts) and the pixels right after it: on i686 at +0x38,
   the last 0x10 bytes of the 0x48 of the header; on x86-64 with the layout past the pointer block of the SoftSurf
   (symbols/types/ptr64.tsv), like the body of an RPoly (D33). Everyone reaches them through the +0x20 pointer (the
   row table counts from it: base 0x10). */
#define SURF_IMG      PSIZE(SoftSurf)
#define SURF_HDR      (SURF_IMG + 0x10)   /* header + image header: 0x48 on i686 */
/* 0x5517b0 */
short *surf_alloc_ex(int w, int h, int bpp, unsigned int flags, int count_fail)
{
    char tag[16];
    int step, pitch, size;
    unsigned int fmt;
    char *dst;
    unsigned int *hdr2;

    if (bpp == 0)
        bpp = g_default_bpp;
    if (bpp == 0) {
        bpp = 8;
        step = bpp;
    } else {
        step = bpp;
        if (bpp == 15)
            step = 16;
    }
    if (w < 0 || w > 0x4000 || h < 0 || h > 0x2000 || img_format_for_bpp(bpp) == 0)
        return NULL;
    pitch = ((((w * step + 7) & ~7) / step) * step) >> 3;
    size = pitch * h;
    sprintf(tag, "%dx%dx%d", w, h, bpp);
    dst = mem_alloc(tag, size + SURF_HDR, flags);
    if (dst == NULL) {
        if (count_fail != 0)
            g_alloc_fail_cnt++;
        return NULL;
    }
    memclear(dst, SURF_HDR);
    fmt = img_format_for_bpp(bpp);
    hdr2 = (unsigned int *)(dst + SURF_IMG);
    *(unsigned char *)hdr2 = 0;
    *(short *)(dst + (SURF_IMG + 6)) = (short)h;
    *hdr2 = *hdr2 | (fmt & 0xff);
    *(short *)(dst + (SURF_IMG + 4)) = (short)w;
    *(unsigned int *)dst = 0x57494e44;
    *(int *)(dst + 8) = h;
    *(int *)(dst + 0x18) = h;
    *(int *)(dst + 4) = w;
    *(int *)(dst + 0x14) = w;
    *(char *)(dst + 0x1c) = (char)bpp;
    *(unsigned int **)PSLOT(SoftSurf, dst, 0x20) = hdr2;
    *(char *)(dst + 0x1d) = (char)*hdr2;
    if ((*(int *)&g_rowtbl_pool) == 0) {
        mem_free(dst);
        return NULL;
    }
    *(int *)(dst + 0x28) = pitch;
    *(int **)PSLOT(SoftSurf, dst, 0x2c) = rowtbl_alloc(0x10, pitch, 0, h);
    *(int **)PSLOT(SoftSurf, dst, 0x30) = rowtbl_alloc(0, step, 3, w);
    if (*(int **)PSLOT(SoftSurf, dst, 0x2c) != 0 && *(int **)PSLOT(SoftSurf, dst, 0x30) != 0)
        return (short *)dst;
    mem_free(dst);
    return NULL;
}

/* surf_alloc_ex with the global "count failures" flag */
/* 0x551970 */
unsigned int *surf_alloc(int w, int h, int bpp, unsigned int flags)
{
    return (unsigned int *)surf_alloc_ex(w, h, bpp, flags, (*(int *)&g_quiet_flag));
}

/* surf_alloc_ex without failure counting; EAX = surface (tail call) */
/* 0x551980 */
short *surf_alloc_quiet(int w, int h, int bpp, unsigned int flags)
{
    return surf_alloc_ex(w, h, bpp, flags, 0);
}
