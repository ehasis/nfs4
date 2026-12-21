/* seg498: shape library: pixel value to 8888 ARGB by current surface depth. */
#include "nfs4.h"


/* 0x57cde0 */
unsigned int shp_pixel_to_argb(unsigned int pixel)
{
    unsigned char depth = g_surface_bpp;
    unsigned int a;

    if (depth == 15) {
        a = (pixel & 0x8000) ? 0xff : 0;
        return (a << 24) | (((pixel >> 10) & 0x1f) << 19) | (((pixel >> 5) & 0x1f) << 11) | ((pixel & 0x1f) << 3);
    }
    if (depth == 16) {
        a = (pixel != 0) ? 0xff : 0;
        return (a << 24) | (((pixel >> 11) & 0x1f) << 19) | (((pixel >> 5) & 0x3f) << 10) | ((pixel & 0x1f) << 3);
    }
    if (depth == 24 || depth == 32)
        return pixel;
    return (&g_palette)[pixel];
}
