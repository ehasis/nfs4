/* seg497: shape library: put one pixel into the current surface (clipped). */
#include "nfs4.h"


/* write `color` at (x, y) when inside the clip rectangle; storage by bit depth 4/8/15/16/24/32 */
/* 0x57cd30 */
void shp_put_pixel(int x, int y, int color)
{
    int *rows, *cols;
    unsigned char *p;
    unsigned char depth;

    if (x < g_clip_left || x >= g_clip_right || y < g_clip_top || y >= g_clip_bottom)
        return;
    rows = g_fd_rowtab;
    cols = g_fd_coltab;
    p = *(unsigned char **)&g_fb_base + (rows[y] + cols[x]);   /* g_fb_base: frame buffer pointer */
    depth = g_surface_bpp;
    if (depth < 15) {
        if (depth < 4)
            return;
        if (depth == 4) {
            if (x & 1)
                *p = (unsigned char)((*p & 0x0f) | (unsigned char)((unsigned char)color << 4));
            else
                *p = (unsigned char)((*p & 0xf0) | (unsigned char)color);
        } else if (depth == 8) {
            *p = (unsigned char)color;
        }
        return;
    }
    if (depth == 15 || depth == 16) {
        *(unsigned short *)p = (unsigned short)color;
    } else if (depth == 24) {
        *(unsigned short *)p = (unsigned short)color;
        p[2] = (unsigned char)((unsigned int)color >> 16);
    } else if (depth == 32) {
        *(int *)p = color;
    }
}
