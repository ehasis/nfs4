/* seg332: platform library, screen projection setup (origin, field of view, scale factors). */
#include "nfs4.h"


/* table sine of a 10-bit angle (bits 0-7 index, bit 8 mirrors, bit 9 negates) */
static int sin_tbl_lookup(int a)
{
    int ix = a & 0xff;
    int v;

    if ((a & 0x100) != 0)
        ix = 0x100 - ix;
    v = (&g_sin_tbl)[ix];
    return (a & 0x200) != 0 ? -v : v;
}

/* set the projection origin; the centre is origin + half extents */
/* 0x560320 */
void screenproj_set_origin(int x, int y)
{
    g_proj_org_x = x;
    DAT_005c39d8 = x + g_proj_half_w;
    g_proj_org_y = y;
    DAT_005c39dc = y + g_proj_half_h;
}

/* set the field of view (angles in 1/1024 turn) for a width x height viewport: half extents, centre and
   per-axis scale = half_extent * cos / sin. vfov == 0: derive the vertical scale from the aspect ratio
   (hscale * aspect, rounded 16.16) and the vertical fov from it */
/* 0x560350 */
void screenproj_set_fov(unsigned int hfov, unsigned int vfov, int width, int height)
{
    g_proj_vfov = (int)vfov;
    g_proj_half_w = width >> 1;
    g_proj_hfov = (int)hfov;
    DAT_005c39d8 = g_proj_org_x + g_proj_half_w;
    g_proj_half_h = height >> 1;
    DAT_005c39dc = g_proj_org_y + g_proj_half_h;
    g_proj_scale_x = (g_proj_half_w * sin_tbl_lookup((int)hfov + 0x100)) / sin_tbl_lookup((int)hfov);
    if (vfov != 0) {
        g_proj_scale_y = -(sin_tbl_lookup(g_proj_vfov + 0x100) * g_proj_half_h) / sin_tbl_lookup(g_proj_vfov);
    } else {
        long long p = (long long)g_proj_scale_x * g_proj_aspect;
        unsigned int lo = (unsigned int)p;
        int hi = (int)(p >> 32);
        int v = (int)((unsigned int)(hi << 16) + (lo >> 16) + ((lo >> 15) & 1));

        g_proj_scale_y = -v;
        g_proj_vfov = snd_dispatch_by_octant(-v, g_proj_half_h);
    }
}

/* same as screenproj_set_fov with the angles given in degrees (x * 1024 / 360) */
/* 0x560490 */
void screenproj_set_fov_degrees(int hfov_deg, int vfov_deg, int width, int height)
{
    int v = (vfov_deg << 10) / 360;
    int h = (hfov_deg << 10) / 360;

    screenproj_set_fov((unsigned int)h, (unsigned int)v, width, height);
}

