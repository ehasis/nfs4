/* seg020: road flares (flare_*): 4 owners x 3 flare records (0x9c bytes) thrown by cop cars. */
#include "nfs4.h"
#include <stdio.h>
#include <math.h>

/* flare record (dword index): 0 active, 1 expire time, 2..10 matrix (3x3 float), 0xb..0xd position,
   0xe..0x10 velocity, 0x11 ground y, 0x12.. TrackPos, 0x26 Mrc model.
   Owner block: 0x210 bytes at 0x5cbd4c ({active flag, ...}); its three records start at +0x2c. */
#define OWNER_ON(o)        (*(int *)((&g_owners) + (o) * 0x210))
#define FLARE_REC(o, i)    ((int *)((&g_owners) + 0x2c + (o) * 0x210 + (i) * 0x9c))
/* record word 0x26: the Mrc model (pointer slot, symbols/ptr64/slots.tsv); the records lie in the data block
   (g_owners), so the pointer is read through the mirror (spec R09b), and so is the embedded TrackPos (rec + 0x12),
   whose pointers its callees read by PFIELD */
#define FLARE_MRC(rec)     (*(Mrc **)PSLOT_DATA((rec) + 0x26))


/* initialise a flare record at a position; loads the shared model on first use */
/* 0x4302a0 */
void flare_init(unsigned int *flare, float x, float y, float z, int orient)
{
    char path[512];
    float *f = (float *)flare;

    flare[0] = 0;
    flare[1] = g_frame_tick + 100000;
    flare[2] = 0x3f800000;
    flare[3] = 0;
    flare[4] = 0;
    flare[5] = 0;
    flare[6] = 0x3f800000;
    flare[7] = 0;
    flare[8] = 0;
    flare[9] = 0;
    flare[10] = 0x3f800000;
    f[0xb] = x;
    f[0xc] = y;
    f[0xd] = z;
    f[0xc] = f[0xc] + DAT_005927a4;
    if (g_flare_mrc == NULL) {
        sprintf(path, "%sflare.art", main_get_dir_string(3));
        g_flare_art = (int *)file_load_alloc(path, 0x10);
        sprintf(path, "%sflare.fce", main_get_dir_string(3));
        g_flare_mrc = (Mrc *)file_load_alloc(path, 0x10);
        mrc_init_object(g_flare_mrc);
        mrc_build_car_textures(g_flare_mrc, g_flare_art, 0x20, NULL);
    }
    FLARE_MRC(flare) = g_flare_mrc;
    f[0x11] = f[0xc];
    bworldsm_init_track_pos(orient, (TrackPos *)(flare + 0x12));
}

/* free the shared flare model and textures */
/* 0x430410 */
void flare_free_shared_assets(void)
{
    if (g_flare_mrc != NULL) {
        mrc_free_object(g_flare_mrc);
        g_flare_mrc = NULL;
    }
    if (g_flare_art != NULL) {
        mem_free(g_flare_art);
        g_flare_art = NULL;
    }
}

/* flares of every active owner against the car's box: a hit kicks the flare away from the car and
   makes it active; may also start the car's flare-hit effect (car+0x1a8..0x1c8). The original
   leaves a garbage value in EAX (no result). */
/* 0x430450 */
void flare_collide_with_car(Car *car_addr)
{
    char *car = (char *)car_addr;
    CC_F32 float ext[3];
    CC_F32 float d[3], loc[3];
    float axis[3];
    CC_F32 float ax, ay, az;
    CC_F32 double s, add;
    float *cm;
    int owner, i;
    int *rec;
    float *f;

    ext[0] = *(float *)(car + 0x90);
    ext[1] = *(float *)(car + 0x94);
    ext[2] = *(float *)(car + 0x98);
    if (*(float *)(car + 0x19c) > DAT_005927ac) {
        for (owner = 0; owner < 4; owner++) {
            if (OWNER_ON(owner) == 0)
                continue;
            for (i = 0; i < 3; i++) {
                rec = FLARE_REC(owner, i);
                f = (float *)rec;
                if (*rec != 0)
                    continue;
                d[0] = *(float *)(car + 8) - f[0xb];
                d[1] = *(float *)(car + 0xc) - f[0xc];
                d[2] = *(float *)(car + 0x10) - f[0xd];
                cm = (float *)(car + 0x34);
                loc[0] = d[0] * cm[0] + d[1] * cm[3] + d[2] * cm[6];
                loc[1] = d[0] * cm[1] + d[1] * cm[4] + d[2] * cm[7];
                loc[2] = d[0] * cm[2] + d[1] * cm[5] + d[2] * cm[8];
                ax = loc[0];
                if (loc[0] <= 0.0f)
                    ax = -loc[0];
                if (!(ax < ext[0]))
                    continue;
                ay = loc[1];
                if (loc[1] <= 0.0f)
                    ay = -loc[1];
                if (!(ay < ext[1]))
                    continue;
                az = loc[2];
                if (loc[2] <= 0.0f)
                    az = -loc[2];
                if (!(az < ext[2]))
                    continue;
                /* hit: axis = car's X axis scaled, flipped when the flare is on the -X side */
                axis[0] = cm[0];
                axis[1] = cm[1];
                axis[2] = cm[2];
                axis[0] = axis[0] * DAT_005927b4;
                axis[1] = axis[1] * DAT_005927b4;
                axis[2] = axis[2] * DAT_005927b4;
                if (0.0f > loc[0]) {
                    axis[0] = axis[0] * DAT_005927b8;
                    axis[1] = axis[1] * DAT_005927b8;
                    axis[2] = axis[2] * DAT_005927b8;
                }
                f[0xe] = axis[0] + *(float *)(car + 0x14);
                f[0xf] = axis[1] + *(float *)(car + 0x18);
                f[0x10] = axis[2] + *(float *)(car + 0x1c);
                s = *(float *)(car + 0x19c) * DAT_005927bc;
                if (s > DAT_005927ac)
                    add = 2.0;
                else
                    add = s;
                f[0xf] = add * DAT_005927c4 + f[0xf];
                *rec = 1;
                mat3_rotate_x(f + 2, rand_step_keep_arg(), f + 2);
                mat3_rotate_y(f + 2, rand_step_keep_arg(), f + 2);
                mat3_rotate_z(f + 2, rand_step_keep_arg(), f + 2);
                if ((*(unsigned int *)(car + 0x1ac) & 0x7fffffff) == 0) {
                    *(unsigned int *)(car + 0x1ac) = 0x41700000;
                    *(float *)(car + 0x1b0) = (&g_zero_vec)[0];
                    *(float *)(car + 0x1b4) = (&g_zero_vec)[1];
                    *(float *)(car + 0x1b8) = (&g_zero_vec)[2];
                    *(unsigned int *)(car + 0x1c8) = 0x60009;
                    *(void **)PSLOT(Car, car, 0x1a8) = 0;
                    *(float *)(car + 0x1bc) = *(float *)(car + 8);
                    *(float *)(car + 0x1c0) = *(float *)(car + 0xc);
                    *(float *)(car + 0x1c4) = *(float *)(car + 0x10);
                }
            }
        }
    }
}

/* integrate the thrown flares: velocity/gravity, ground bounce, drag, spin; they stop when slow */
/* 0x4307c0 */
void flare_update_all(void)
{
    CC_F32 float g[3];
    int owner, i;
    int *rec;
    float *f;

    g[0] = (&DAT_005aef24)[0];
    g[1] = (&DAT_005aef24)[1];
    g[2] = (&DAT_005aef24)[2];
    for (owner = 0; owner < 4; owner++) {
        if (OWNER_ON(owner) == 0)
            continue;
        for (i = 0; i < 3; i++) {
            rec = FLARE_REC(owner, i);
            f = (float *)rec;
            if (*rec == 0)
                continue;
            f[0xb] = f[0xe] * DAT_005927cc + f[0xb];
            f[0xc] = f[0xf] * DAT_005927cc + f[0xc];
            f[0xd] = DAT_005927cc * f[0x10] + f[0xd];
            f[0xe] = f[0xe] + g[0];
            f[0xf] = f[0xf] + g[1];
            f[0x10] = f[0x10] + g[2];
            if (f[0xc] < f[0x11])
                f[0xf] = -(f[0xf] * DAT_005927d4);
            f[0xe] = f[0xe] * DAT_005927dc;
            f[0x10] = DAT_005927dc * f[0x10];
            mat3_rotate_x(f + 2, 0.025f, f + 2);
            mat3_rotate_y(f + 2, -0.025f, f + 2);
            mat3_rotate_z(f + 2, 0.015f, f + 2);
            /* original compares the sum of the X velocity three times */
            if (f[0xe] + f[0xe] + f[0xe] < DAT_005927e4) {
                bworldsm_init_pos_and_height((TrackPos *)(rec + 0x12), (float *)(rec + 0xb), rec[0x12]);
                f[0xc] = f[0xc] + DAT_005927ec;
                f[0x11] = f[0xc];
                *rec = 0;
            }
        }
    }
}

/* draw every flare model and its blinking red glow sprites */
/* 0x4309a0 */
void flare_draw_all(void *view)
{
    int owner, i;
    int *rec;
    float *f, *m, *v;
    float scr[3];
    CC_F32 float p[3];
    CC_F32 float size, ang;
    int tr_int, weight;
    unsigned int color;
    unsigned int amb;
    RList lst;
    char *mrc;

    mrc_reset_draw_list();
    for (owner = 0; owner < 4; owner++) {
        if (OWNER_ON(owner) == 0)
            continue;
        for (i = 0; i < 3; i++) {
            rec = FLARE_REC(owner, i);
            f = (float *)rec;
            mat3_xform_vec3_array_add(1, f + 0xb, (float *)((char *)view + 0x44), (float *)((char *)view + 0x38), scr);
            if (!(scr[2] >= DAT_005927f4))
                continue;
            if (scr[2] > DAT_005927fc)
                continue;
            if (!(fabs(scr[0]) <= DAT_005927fc))
                continue;
            if (FLARE_MRC(rec) == 0)
                continue;
            if (*rec != 0)
                m = (float *)(rec + 2);
            else
                m = (&g_identity3);
            if (((*(unsigned int *)&g_render_flags) & 1) == 0) {
                mrc_set_lighting_mode(1);
                amb = 0xffff3040;
            } else {
                mrc_set_lighting_mode(0);
                amb = 0xffffffff;
            }
            mrc_set_ambient_color(amb);
            tr_int = (int)mrc_transform_all_parts(FLARE_MRC(rec), m, f + 0xb, (float *)((char *)view + 0x44),
                                                  (float *)((char *)view + 0x38), 0);
            lst = mrc_copy_draw_list_to_temp();
            mrc_flush_draw_list(view, &lst, scr[2] - DAT_0086fa98);
            mrc_reset_draw_list();
            mrc = (char *)FLARE_MRC(rec);
            if (*(int *)(mrc + 0x58) != 0 && g_frame_tick < rec[1]) {
                if ((owner & 2) != 0)
                    size = 1.0f;
                else
                    size = 0.5f;
                ang = (float)(owner % 12) * DAT_00592804;
                weight = cc_fistp(sin_rev(ang) * DAT_00592808);
                color = vmath_lerp_argb(0xffff7f7f, 0x7fffff00, weight);
                v = (float *)(mrc + 0x5c);
                p[0] = v[0] * m[0] + v[1] * m[3] + v[2] * m[6] + f[0xb];
                p[1] = v[0] * m[1] + v[1] * m[4] + v[2] * m[7] + f[0xc];
                p[2] = v[0] * m[2] + v[1] * m[5] + v[2] * m[8] + f[0xd];
                glow_queue_billboard(view, p[0], p[1], p[2], color, size, (float)tr_int, 0.0f);
                glow_queue_billboard(view, p[0], p[1], p[2], 0xffffffff, 0.2f, (float)tr_int, 0.0f);
            }
        }
    }
    mrc_set_lighting_mode(1);
}

/* spark particles from every ready flare that is near a viewer. Original bug: the "near" flag is
   never cleared, so once one flare is near, every later ready flare spawns. EAX is leftover. */
/* 0x430cd0 */
void flare_spawn_particles(void)
{
    float viewbuf[32];
    float a[3], b[3];
    int near_flag;
    int owner, i;
    int *rec;
    CC_F32 float dist;

    near_flag = 0;
    a[0] = cos_rev(0.2f);
    a[2] = sin_rev(0.2f);
    a[1] = 0.0f;
    b[1] = 0.0f;
    b[2] = a[0];
    b[0] = a[2];
    for (owner = 0; owner < 4; owner++) {
        if (OWNER_ON(owner) == 0)
            continue;
        for (i = 0; i < 3; i++) {
            rec = FLARE_REC(owner, i);
            if (g_frame_tick + 0x3c <= rec[1]) {
                camera_copy_view_cache(0, (unsigned int *)viewbuf);
                dist = vmath_vec3_distance(viewbuf, (float *)(rec + 0xb));
                if (dist < DAT_0059280c) {
                    near_flag = 1;
                } else if (g_conntype == 1) {
                    camera_copy_view_cache(1, (unsigned int *)viewbuf);
                    dist = vmath_vec3_distance(viewbuf, (float *)(rec + 0xb));
                    if (!(dist >= DAT_0059280c))
                        near_flag = 1;
                }
                if (near_flag != 0) {
                    particle_spawn(&DAT_005aee94, rec + 0xb, 1.0f, a, b, (&g_zero_vec));
                    particle_spawn(&DAT_005aee04, rec + 0xb, 1.0f, (float *)(rec + 5), b,
                                   (&g_zero_vec));
                }
            }
        }
    }
}
