/* seg253: 3x3 rotation builders (duplicates) and the gfx surface descriptor selection. */
#include "nfs4.h"

typedef int (*surf_hook_fn)(unsigned int *);


/* 0x54c7d0 */
void mat3_make_rot_x_54c7d0(float *m, float angle)
{
    float s, c;

    sincos_rev(&angle, &s, &c);
    m[0] = 1.0f;
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = c;
    m[6] = 0.0f;
    m[5] = -s;
    m[7] = s;
    m[8] = c;
}

/* 0x54c830 */
void mat3_make_rot_y_54c830(float *m, float angle)
{
    float s, c;

    sincos_rev(&angle, &s, &c);
    m[0] = c;
    m[1] = 0.0f;
    m[3] = 0.0f;
    m[4] = 1.0f;
    m[5] = 0.0f;
    m[2] = s;
    m[7] = 0.0f;
    m[6] = -s;
    m[8] = c;
}

/* 0x54c890 */
void mat3_make_rot_z_54c890(float *m, float angle)
{
    float s, c;

    sincos_rev(&angle, &s, &c);
    m[0] = c;
    m[2] = 0.0f;
    m[1] = -s;
    m[3] = s;
    m[5] = 0.0f;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 1.0f;
    m[4] = c;
}

/* Rodrigues rotation about a (normalized) axis; angle 0 (either sign) copies the identity.
   x87 temporaries stay unrounded as in the original, except X = (float)((1-cos)*nx). */
/* 0x54c8f0 */
void mat3_make_axis_angle_54c8f0(float *axis, float angle, float *dst)
{
    float s, c, n[3];
    CC_F32 float x;
    CC_F32 float nx, ny, nz;

    if ((*(unsigned int *)&angle & 0x7fffffff) == 0) {
        memcpy(dst, (((unsigned int *)&g_identity3)), 36);
        return;
    }
    sincos_rev(&angle, &s, &c);
    vec3_normalize(axis, n);
    nx = n[0];
    ny = n[1];
    nz = n[2];
    x = (1.0f - c) * nx;
    dst[0] = (1.0f - c) * nx * nx + c;
    dst[1] = x * ny - s * nz;
    dst[2] = x * nz + s * ny;
    dst[3] = s * nz + (1.0f - c) * ny * nx;
    dst[4] = (1.0f - c) * ny * ny + c;
    dst[5] = (1.0f - c) * ny * nz - s * nx;
    dst[6] = (1.0f - c) * nz * nx - s * ny;
    dst[7] = s * nx + (1.0f - c) * nz * ny;
    dst[8] = (1.0f - c) * nz * nz + c;
}

/* 0x54ca10 */
int gfx_set_surface_a(void)
{
    return gfx_set_surface((&g_vidwnd_static_a));
}

/* 0x54ca20 */
int gfx_set_surface_default(void)
{
    return gfx_set_surface((&g_vidwnd_static_b));
}

/* 0x54ca30 */
int gfx_reset_surface(void)
{
    return gfx_set_surface(0);
}

/* select the active surface descriptor: lock it (through the hook or DirectDraw) and copy 0x38
   bytes into g_vidwnd_main; NULL unlocks and clears it. Returns the lock result (1 for NULL). */
/* 0x54ca40 */
int gfx_set_surface(unsigned int *desc)
{
    int res = 1;
    unsigned int *from;
    int i;

    if ((*(surf_hook_fn *)&g_hook_update) != 0) {
        res = (*(surf_hook_fn *)&g_hook_update)(desc);
    } else if (desc == 0) {
        ddraw_unlock_surface((&g_com_obj));
    } else {
        res = ddraw_lock_surface((&g_com_obj), *(int **)PSLOT(SoftSurf, desc, 0x34), (int *)desc);   /* SoftSurf +0x34 */
    }
    if (desc == 0) {
        memclear((&g_vidwnd_main), 0x38); DATA_CLEARED(NFS4_BLK(g_vidwnd_main), 0x38);
        ((unsigned char *)(&g_vidwnd_main))[0x1c] = ((unsigned char *)(&g_vidwnd_main))[0x54];
        ((unsigned char *)(&g_vidwnd_main))[0x1d] = ((unsigned char *)(&g_vidwnd_main))[0x55];
        ((unsigned char *)(&g_vidwnd_main))[0x1e] = ((unsigned char *)(&g_vidwnd_main))[0x56];
        *(int **)PSLOT_DATA((unsigned int *)NFS4_BLK(g_vidwnd_main) + 0xc) =
            *(int **)PSLOT_DATA((unsigned int *)NFS4_BLK(g_vidwnd_main) + 0x1a);   /* column table (pointer) */
        return res;
    }
    from = desc;
    if (res == 0) {
        if (g_dummy_surf == 0)
            g_dummy_surf = surf_alloc(8, 8, g_default_bpp, g_heap_default_flags);
        from = g_dummy_surf;
    }
    for (i = 0; i < 14; i++)
        (&g_vidwnd_main)[i] = from[i];
    /* the pointer words of the descriptor (a SoftSurf, on the heap or in the block) into the mirror of g_vidwnd_main */
    *(void **)PSLOT_DATA((char *)NFS4_BLK(g_vidwnd_main) + 0x20) = *(void **)PSLOT(SoftSurf, from, 0x20);
    *(void **)PSLOT_DATA((char *)NFS4_BLK(g_vidwnd_main) + 0x2c) = *(void **)PSLOT(SoftSurf, from, 0x2c);
    *(void **)PSLOT_DATA((char *)NFS4_BLK(g_vidwnd_main) + 0x30) = *(void **)PSLOT(SoftSurf, from, 0x30);
    *(void **)PSLOT_DATA((char *)NFS4_BLK(g_vidwnd_main) + 0x34) = *(void **)PSLOT(SoftSurf, from, 0x34);
    return res;
}

/* 0x54cb20 */
void *gfx_get_surface_desc_a(void)
{
    return (&g_vidwnd_static_a);
}

/* 0x54cb30 */
void *gfx_get_surface_desc_b(void)
{
    return (&g_vidwnd_static_b);
}
