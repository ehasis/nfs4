/* seg390: read a pixel of the current video window. */
#include "nfs4.h"


/* pixel at (x, y) of the current video window in its native format; 0 outside the clip rect or for an
   unsupported depth. The 24-bit case reads the dword that ends at the pixel's last byte (one byte before
   the pixel) and shifts the extra byte out, as the original does. */
/* 0x568c00 */
unsigned int vidwnd_get_pixel(int x, int y)
{
    unsigned char *p;
    unsigned int bpp;

    if (x < g_clip_left || x >= g_clip_right || y < g_clip_top || y >= g_clip_bottom)
        return 0;
    p = *(unsigned char **)&g_fb_base + (g_fd_rowtab[y] + g_fd_coltab[x]);   /* g_fb_base: the frame buffer (pointer) */
    bpp = g_surface_bpp;
    if (bpp >= 0xf) {
        if (bpp == 0xf || bpp == 0x10)
            return *(unsigned short *)p;
        if (bpp == 0x18)
            return *(unsigned int *)(p - 1) >> 8;
        if (bpp == 0x20)
            return *(unsigned int *)p;
        return 0;
    }
    if (bpp == 4) {
        if (x & 1)
            return (*p >> 4) & 0xf;
        return *p & 0xf;
    }
    if (bpp == 8)
        return *p;
    return 0;
}
