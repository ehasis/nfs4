/* seg177: camera view / projection setup (camview_*). */
#include "nfs4.h"

#define g_view_rects    ((char *)&DAT_00853a30)               /* split-screen view rects, stride 0x20 */
#define g_view_full     ((int *)&DAT_00853a10)      /* full-screen view rect */
#define g_view_mirror   ((int *)&DAT_00853a70)      /* rear-mirror view rect */

/* field of view in degrees: 90 (or 75 for mode 1), +15 when the wide flag is set */
/* 0x539e10 */
int camview_get_fov_degrees(void)
{
    int fov = 90;

    if ((*(unsigned int *)&g_fov_mode) == 1)
        fov = 75;
    if (g_fov_wide != 0)
        fov += 15;
    return fov;
}

/* sets origin, half-fov (and vfov = hfov * 13/16) for the viewport and clip projection */
/* 0x539e60 */
void camview_setup_projection(int x, int y, int w, int h, int fov, int mirror)
{
    int hfov_deg, vfov_deg;

    fov = fov / 2;
    hfov_deg = fov;
    vfov_deg = fov * 13 / 16;
    screenproj_set_origin(x, y);
    screenproj_set_fov_degrees(hfov_deg, vfov_deg, w, h);
    clip_set_projection((float)x, (float)y, (float)w, (float)h, (float)hfov_deg, (float)vfov_deg, mirror);
}

/* applies the player's view rect (split-screen or full) with fixed fov 0x78 */
/* 0x539f30 */
void camview_apply_player_view(int *cam)
{
    int *view;

    if (g_conntype == 1)
        view = (int *)(g_view_rects + cam[1] * 0x20);
    else
        view = g_view_full;
    screen_apply_view_and_clip(view, 0x78, g_mirror);
}

/* applies the view rect of camera cam (cam[0]==1: rear mirror; cam[1] = player) and, for normal
   cameras, sets the lens shift (g_lens_x/y) from the camera object's float at +0x54 */
/* 0x539f80 */
void camview_apply_camera_view(int *cam)
{
    int *view;
    char *obj;

    if (cam[0] == 1) {
        screen_apply_view_and_clip(g_view_mirror, camview_get_fov_degrees(), g_mirror == 0);
        return;
    }
    if (g_conntype == 1)
        view = (int *)(g_view_rects + cam[1] * 0x20);
    else
        view = g_view_full;
    screen_apply_view_and_clip(view, camview_get_fov_degrees(), g_mirror);

    obj = (char *)(&g_cam_obj_a)[cam[1]];
    if (obj == 0)
        obj = (char *)(&g_cam_active)[cam[1]];
    if ((*(unsigned int *)(obj + 0x54) & 0x7fffffff) != 0) {
        obj = (char *)(&g_cam_obj_a)[cam[1]];
        if (obj == 0)
            obj = (char *)(&g_cam_active)[cam[1]];
        g_lens_x = g_lens_scale_x * *(float *)(obj + 0x54);
        obj = (char *)(&g_cam_obj_a)[cam[1]];
        if (obj == 0)
            obj = (char *)(&g_cam_active)[cam[1]];
        g_lens_y = -g_lens_scale_y * *(float *)(obj + 0x54) * g_lens_k;
        if (g_mirror != 0)
            *(unsigned int *)&g_lens_x ^= 0x80000000u;     /* flips the sign of g_lens_x */
    }
}

/* transforms count vertices (src, 3 floats each) by 3x3 matrix mat + translation trans, projects them
   to screen (out: x, y, z, 1/z, attr, outcode byte; stride 8 floats) and copies attr[i] to out[4].
   More than 20 vertices go through the generic clip_transform_project_verts. */
/* 0x53a0a0 */
void camview_project_verts_with_attr(float *mat, float *trans, int count, float *src, float *attr, float *out)
{
    float v[3];
    CC_F32 float inv;
    unsigned int *vi = (unsigned int *)v;
    unsigned int *outi = (unsigned int *)out;
    unsigned int oc, bits;

    if (count > 20) {
        clip_transform_project_verts(count, src, mat, trans, out);
        while (--count != -1) {
            outi[4] = *(unsigned int *)attr;
            attr++;
            out += 8;
            outi += 8;
        }
        return;
    }
    while (--count != -1) {
        v[0] = src[0] * mat[0] + src[1] * mat[3] + src[2] * mat[6];
        v[1] = src[0] * mat[1] + src[1] * mat[4] + src[2] * mat[7];
        v[2] = src[0] * mat[2] + src[1] * mat[5] + src[2] * mat[8];
        v[0] = v[0] + trans[0];
        v[1] = v[1] + trans[1];
        v[2] = v[2] + trans[2];
        if ((vi[2] & 0x7fffffff) == 0)
            vi[2] = 0x37800080;         /* tiny non-zero depth */
        inv = 1.0f / v[2];
        out[3] = inv;
        out[0] = g_lens_x * inv * v[0] + g_proj_ox;
        out[1] = g_lens_y * inv * v[1] + g_proj_oy;
        outi[2] = vi[2];
        /* outcode from the float bit patterns (ints): 1/2 = x low/high, 4/8 = y high/low, 0x10 = behind/far */
        bits = outi[3];
        if ((bits & 0x80000000u) != 0 || (int)bits >= g_clip_zmax) {
            oc = 0x10;
        } else {
            oc = 0;
            bits = outi[1];
            if ((bits & 0x80000000u) != 0 || (int)bits < g_oc_ymin)
                oc |= 8;
            else if ((int)bits > g_oc_ymax)
                oc |= 4;
            bits = outi[0];
            if ((bits & 0x80000000u) != 0 || (int)bits < g_oc_xmin)
                oc |= 1;
            else if ((int)bits > g_oc_xmax)
                oc |= 2;
        }
        *(unsigned char *)&outi[5] = (unsigned char)oc;
        outi[4] = *(unsigned int *)attr;
        attr++;
        src += 3;
        out += 8;
        outi += 8;
    }
}
