/* seg437: shape allocation (shape_alloc). Platform library. */
#include "nfs4.h"
#include <stdio.h>

/* Allocates a shape: 16-byte header (+0 format byte from img_format_for_bpp, +4 width, +6 height
   as shorts) followed by the pixels (pitch*height). depth 0 = default depth (global) or 8.
   NULL on bad size/depth or allocation failure (counted when the global flag is set).
   The original's tag buffer is 16 bytes and a 16-character tag ("SHP16384x8192x32") would overwrite
   the spilled height; unreachable in practice, not reproduced (buffer here is larger). */
/* 0x5748e0 */
unsigned int *shape_alloc(int width, int height, unsigned int depth, unsigned int flags)
{
    char tag[24];
    int step, pitch;
    unsigned int fmt;
    unsigned int *shp;

    if (depth == 0)
        depth = (*(unsigned int *)&g_default_bpp);
    if (depth == 0)
        depth = 8;
    if (depth == 15)
        step = 16;
    else
        step = depth;
    if (width < 0 || width > 0x4000 || height < 0 || height > 0x2000 || img_format_for_bpp(depth) == 0)
        return NULL;
    pitch = ((((width * step + 7) & ~7) / step) * step) >> 3;
    sprintf(tag, "SHP%dx%dx%d", width, height, depth);
    shp = mem_alloc(tag, pitch * height + 0x10, flags);
    if (shp == NULL) {
        if ((*(int *)&g_quiet_flag) != 0)
            g_alloc_fail_cnt++;
        return NULL;
    }
    memclear(shp, 0x10);
    fmt = img_format_for_bpp(depth);
    *(unsigned char *)shp = 0;
    *(short *)(shp + 1) = (short)width;
    *shp = *shp | (fmt & 0xff);
    *(short *)((char *)shp + 6) = (short)height;
    return shp;
}
