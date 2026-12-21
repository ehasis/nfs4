/* seg050: police helicopter (game\copter.c): reset, resources, drawing, flight physics. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* A copter is a rigid body (first 0x1dc bytes of Car, rbody_*) plus extra fields; the model (Mrc) of
   the copter is at +0x44c. Raw offsets are used for the copter-specific fields. */
#define CF(c, o)   (*(float *)((char *)(c) + (o)))
#define CI(c, o)   (*(int *)((char *)(c) + (o)))
#define CU(c, o)   (*(unsigned int *)((char *)(c) + (o)))
#define CB(c, o)   (*(unsigned char *)((char *)(c) + (o)))
#define CP(c, o)   ((float *)((char *)(c) + (o)))

#define g_copter_pool   ((char *)&DAT_006818cc)                     /* copters, 0x508 bytes each */

/* pointer slots (R09a): the copter table (int words of the data block) and the model of a copter; a copter lives in
   the pool of the data block, so its pointers are in the mirror (PSLOT_DATA, spec R09b) */
#define HELI(i)         (((char **)&g_heli_cars)[i])
#define CMODEL(c)       (*(Mrc **)PSLOT_DATA((char *)(c) + 0x44c))

/* Model (Mrc) field accessors */
#define M_NPARTS(m)     CI(m, 0x58)
#define M_PARTPOS(m, i) CP(m, 0x5c + (i) * 12)
#define M_PARTNAME(m, i, k) CB(m, 0xa28 + ((i) << 6) + (k))

/* Row-vector times 3x3 matrix, x87-style: the three products of each group stay unrounded in the
   register and the sum is rounded only when stored. Component j of v*m. */
static double xf_d(const float *v, const float *m, int j)
{
    return ((double)v[0] * m[j] + (double)v[1] * m[3 + j]) + (double)v[2] * m[6 + j];
}

/* for each copter: reset the rigid body, put it on the track start, reset the AI unit */
/* 0x460ca0 */
void copter_reset_to_track_start(void)
{
    int i, node;
    float pos[3];
    void *c;

    for (i = 0; i < g_copter_count; i++) {
        c = HELI(i);
        rbody_reset_state(c);
        aitrack_get_track_start_point(&node, pos);
        rbody_place_on_track_node(c, node, pos, g_reverse_dir);
        CI(c, 0xf0) = CI(c, 0xf8);
        aiheli_reset_unit(c);
    }
}

/* 0x460d20 */
void copter_reset(void)
{
    aiheli_noop();
    copter_reset_to_track_start();
}

/* free the models of all copters and the temporary archive */
/* 0x460d30 */
void copter_free_resources(void)
{
    int i;

    for (i = 0; i < g_copter_count; i++) {
        if (CMODEL(HELI(i)) != 0) {
            mrc_free_object(CMODEL(HELI(i)));
            CMODEL(HELI(i)) = 0;
        }
    }
    if (g_copter_viv != NULL) {
        mem_free(g_copter_viv);
        g_copter_viv = NULL;
    }
}

/* heading angle (revolutions) of a basis matrix: atan2(m[6], m[8]) */
/* 0x460db0 */
float copter_calc_angle_wrapper(float *mat)
{
    return math_atan2(mat[6], mat[8]);
}

/* pitch and roll of the copter matrix after removing the yaw */
/* 0x460de0 */
void copter_calc_pitch_roll(float *mat, float angle, float *pitch_out, float *roll_out)
{
    CC_F32 float yaw;
    float rot[9], m[9];
    CC_F32 float a, b, c, d;
    CC_F32 float t;
    CC_F32 float inv, e;

    yaw = -angle;
    if (yaw < 0.0f)
        yaw = 1.0f + yaw;
    mat3_make_rot_y(rot, yaw);
    mat3_mul(mat, rot, m);
    e = m[6];
    t = math_fpass((float)(1.0 - (double)e * e));
    if ((*(unsigned int *)&t & 0x7fffffff) == 0) {
        a = -m[5];
        b = m[4];
        c = 0.0f;
        d = 1.0f;
    } else {
        inv = 1.0f / t;
        a = m[7] * inv;
        b = m[8] * inv;
        c = m[3] * inv;
        d = m[0] * inv;
    }
    *pitch_out = -math_atan2(a, b);
    *roll_out = -math_atan2(c, d);
}

/* load traffic\choppers\<..>\<..>.viv through the file loader */
/* 0x460ee0 */
short *copter_load_viv_archive(void)
{
    char path[252];
    short *viv = NULL;

    sprintf(path, "%straffic\\choppers\\%s\\%s.viv", main_get_dir_string(4), (&DAT_00593ae1), (&DAT_00593add));
    viv = file_load_alloc(path, 0x10);
    main_poll_load_abort();
    return viv;
}

/* copy car.fce out of the viv and keep the texture handle of the copter that already has a model */
/* 0x460f40 */
Mrc *copter_load_car_fce(char *copter, char *viv)
{
    Mrc *mrc;
    unsigned int off, size;
    void *src;

    archive_find_entry_wrap((unsigned int *)viv, (unsigned int *)(&DAT_00593b03), 0, &off, &size);
    src = (void *)(viv + off);
    mrc = mem_alloc((&DAT_00593b0b), size, 0);
    bcopy(src, mrc, size);
    mrc_init_object(mrc);
    CI(mrc, 0x1f38) = CI(CMODEL(copter), 0x1f38);
    return mrc;
}

/* copy hel.fce out of the viv and load the hel00.tga texture */
/* 0x460fc0 */
Mrc *copter_load_hel_fce(int tex_size, char *viv)
{
    Mrc *mrc;
    unsigned int off, size;
    void *src;
    unsigned char *tga;

    archive_find_entry_wrap((unsigned int *)viv, (unsigned int *)(&DAT_00593b0c), 0, &off, &size);
    src = (void *)(viv + off);
    mrc = mem_alloc((&DAT_00593b14), size, 0);
    bcopy(src, mrc, size);
    mrc_init_object(mrc);
    archive_find_entry_wrap((unsigned int *)viv, (unsigned int *)(&DAT_00593b15), 0, &off, &size);
    tga = (unsigned char *)(viv + off);
    mrc_init_object_tga(mrc, tga, tex_size, 0, NULL, 1, NULL);
    return mrc;
}

/* model of a copter: reuse the car.fce path when another copter with the same +0x1ec already has one */
/* 0x461060 */
void copter_load_model(char *copter, char *viv)
{
    int i;
    char *other;
    Mrc *model;

    for (i = 0;; i++) {
        if (i >= g_copter_count) {
            model = copter_load_hel_fce(0x80, viv);
            break;
        }
        other = HELI(i);
        if (CMODEL(other) != 0 && CI(other, 0x1ec) == CI(copter, 0x1ec)) {
            model = copter_load_car_fce(other, viv);
            break;
        }
    }
    CMODEL(copter) = model;
}

/* create the copters (g_num_copters of them), load their models and init the rigid bodies */
/* 0x4610e0 */
void copter_init_all(void)
{
    int i;
    char *body;
    Mrc *model;
    char *name;

    for (i = 0; i < 1; i++)
        HELI(i) = 0;
    g_copter_count = 0;
    memclear((void *)(g_copter_pool), 0x508); DATA_CLEARED(g_copter_pool, 0x508);
    for (i = 0; i < g_num_copters; i++) {
        HELI(i) = (g_copter_pool) + i * 0x508;
        body = HELI(i);
        g_copter_count = g_copter_count + 1;
        CI(body, 0x1e8) = i;
        g_copter_viv = copter_load_viv_archive();
        if (g_copter_viv == NULL) {
            if (strrchr((&DAT_00593b1f), '\\') != NULL)
                name = strrchr((&DAT_00593b33), '\\') + 1;
            else
                name = (&DAT_00593b47);
            fatal_error((&DAT_00593b5b), 0x32, name, 299);
        }
        copter_load_model(body, g_copter_viv);
        if (CMODEL(body) != 0) {
            model = CMODEL(body);
            rbody_init(body, i, 2000.0f, CF(model, 0x4c), CF(model, 0x50), CF(model, 0x54), 0, 0, 0.87f);
        }
        CB(body, 7) = 1;
        CB(body, 6) = 0;
        mem_free(g_copter_viv);
        g_copter_viv = NULL;
    }
    copter_reset();
}

/* register the per-frame callbacks of every copter */
/* 0x461260 */
void copter_register_callbacks(void)
{
    int i;
    char *arg;

    for (i = 0; i < g_copter_count; i++) {
        arg = HELI(i);
        cblist_insert(g_sim_cblist_a, rbody_load_track_node_state, arg, 6);
        cblist_insert(g_sim_cblist_a, aiheli_update, arg, 0x15);
        cblist_insert(g_sim_cblist_a, copter_update_physics, arg, 0x1e);
        cblist_insert(g_sim_cblist_a, rbody_integrate_orientation_32, arg, 0x1e);
        cblist_insert(g_cblist, rbody_integrate_position, arg, 0x1e);
    }
}

/* low-detail effect: draw the body polys with the stored scale (+0x33c) */
/* 0x461320 */
void copter_draw_fallback_effect(char *copter, char *ctx)
{
    cardraw_draw_body_polys(copter, (int *)ctx, CF(copter, 0x33c), (void *)&DAT_008aa36c);
}

/* world position of the first 'H' (headlight/searchlight) part, stored at +0x27c */
/* 0x461350 */
void copter_find_searchlight_pos(char *copter)
{
    Mrc *model = CMODEL(copter);
    float *p, *m, *o;
    int i;

    for (i = 0; i < M_NPARTS(model); i++) {
        if (M_PARTNAME(model, i, 0) != 'H')
            continue;
        m = CP(copter, 0x34);
        o = CP(copter, 8);
        p = M_PARTPOS(model, i);
        CF(copter, 0x27c) = (float)(xf_d(p, m, 0) + o[0]);
        CF(copter, 0x27c + 4) = (float)(xf_d(p, m, 1) + o[1]);
        CF(copter, 0x27c + 8) = (float)(xf_d(p, m, 2) + o[2]);
        break;                      /* the original stops at the first 'H' part */
    }
}

/* glows and the searchlight beam for the parts tagged H,T,S,R,B,P of the model */
/* 0x461430 */
void copter_draw_light_glows(char *copter, char *ctx, float scale)
{
    Mrc *model = CMODEL(copter);
    int i, n, bit, flag2;
    CC_F32 float size;
    CC_F32 float dot;
    CC_F32 float pos[3];
    float dir[3];
    unsigned int rgb, color;
    float *p, *m, *o;
    unsigned char t, k;

    for (i = 0; i < M_NPARTS(model); i++) {
        t = M_PARTNAME(model, i, 0);
        if (!(t == 'H' || t == 'T' || t == 'S' || t == 'R' || t == 'B' || t == 'P'))
            continue;
        k = M_PARTNAME(model, i, 4);
        n = ((&g_ctype_tbl)[(unsigned char)(k + 1)] & 0x20) ? (int)k - 0x30 : 5;
        size = (float)n * DAT_00593b6d;

        m = CP(copter, 0x34);
        o = CP(copter, 8);
        p = M_PARTPOS(model, i);
        pos[0] = (float)(xf_d(p, m, 0) + o[0]);
        pos[1] = (float)(xf_d(p, m, 1) + o[1]);
        pos[2] = (float)(xf_d(p, m, 2) + o[2]);

        switch (M_PARTNAME(model, i, 1)) {
        case 'B': rgb = 0xff; break;
        case 'O': rgb = 0xe4a400; break;
        case 'R': rgb = 0xff0000; break;
        case 'Y': rgb = 0xffff00; break;
        default: rgb = 0xffffff; break;
        }
        color = rgb | 0xf0000000;

        switch (t) {
        case 'H':
            if (CB(copter, 0x1f0) & 1)
                glow_queue_billboard(ctx, pos[0], pos[1], pos[2], color, size, scale, 0.0f);
            break;
        case 'S':
            k = M_PARTNAME(model, i, 5);
            n = ((&g_ctype_tbl)[(unsigned char)(k + 1)] & 0x20) ? (int)k - 0x30 : 5;
            bit = ((1 << n) &g_frame_tick) != 0;
            k = M_PARTNAME(model, i, 3);
            flag2 = (((&g_ctype_tbl)[(unsigned char)(k + 1)] & 0xc0) && k == 'O') ? 1 : 0;
            if (bit ^ flag2)
                glow_queue_billboard(ctx, pos[0], pos[1], pos[2], color, size, scale, 0.0f);
            break;
        case 'R':
            o = CP(ctx, 8);
            dir[0] = o[0] - pos[0];
            dir[1] = o[1] - pos[1];
            dir[2] = o[2] - pos[2];
            vmath_vec3_normalize(dir);
            dot = (float)vec3_dot(CP(copter, 0x34), dir);
            if (M_PARTPOS(model, i)[0] < 0.0f) {
                *(unsigned int *)&dot ^= 0x80000000u;
                color = 0xf000ff00;
            }
            if (dot > DAT_00593b75)
                glow_queue_billboard(ctx, pos[0], pos[1], pos[2], color, size, scale, 0.0f);
            break;
        case 'B':
        case 'P':
        case 'T':
            glow_queue_billboard(ctx, pos[0], pos[1], pos[2], color, size, scale, 0.0f);
            break;
        default:
            break;
        }

        if (M_PARTNAME(model, i, 0) == 'H' && (CB(copter, 0x1f0) & 1)) {
            CF(copter, 0x240) = pos[0];
            CF(copter, 0x244) = pos[1];
            CF(copter, 0x248) = pos[2];
            glow_queue_beam_polys(ctx, pos[0], pos[1], pos[2], CP(copter, 0x1f8), rgb | 0xff000000,
                                  CU(copter, 0xdc), 0.1f, 5.0f, 0.0f, -0.4f);
        }
    }
}

/* rotor matrices: spinning (by the frame counter) when the flag is set, a fixed pose otherwise */
/* 0x4618d0 */
void copter_build_rotor_matrices(int flag, float *mat_a, void *mat_b)
{
    int n;

    if (flag) {
        n = -(g_frame_tick & 0x3f);
        mat3_make_rot_y(mat_a, (float)((double)n * DAT_00593b7d));
        n = g_frame_tick & 0x3f;
        mat3_make_rot_x((float *)mat_b, (float)((double)n * DAT_00593b7d));
    } else {
        mat3_make_rot_y(mat_a, 0.1f);
        mat3_make_rot_x((float *)mat_b, 0.2f);
    }
}

/* draw the body part part_main plus two rotor parts (part_a, part_b), then the glows or fallback */
/* 0x461950 */
void copter_draw_rotors(char *copter, char *ctx, char *part_main, char *part_a, char *part_b)
{
    float rot_a[9], rot_b[9];
    CC_F32 float scale;
    Mrc *model;
    int idx;

    idx = mrc_find_part_by_name(CMODEL(copter), part_main);
    if (idx < 0)
        return;
    CI(copter, 0x3c0) = (int)0xff7f7f7f;
    cardraw_set_lighting(CU(copter, 0x3c0));
    model = CMODEL(copter);
    scale = (float)mrc_transform_part(model, idx, NULL, CP(model, 0x120 + idx * 12), CP(copter, 0x34),
                                      CP(copter, 8), CP(ctx, 0x44), CP(ctx, 0x38), 0);
    CF(copter, 0x33c) = scale;
    copter_build_rotor_matrices(CI(copter, 0x330), rot_a, rot_b);
    idx = mrc_find_part_by_name(CMODEL(copter), part_a);
    if (idx >= 0) {
        model = CMODEL(copter);
        mrc_transform_part(model, idx, rot_a, CP(model, 0x120 + idx * 12), CP(copter, 0x34),
                           CP(copter, 8), CP(ctx, 0x44), CP(ctx, 0x38), 0);
    }
    idx = mrc_find_part_by_name(CMODEL(copter), part_b);
    if (idx >= 0) {
        model = CMODEL(copter);
        mrc_transform_part(model, idx, rot_b, CP(model, 0x120 + idx * 12), CP(copter, 0x34),
                           CP(copter, 8), CP(ctx, 0x44), CP(ctx, 0x38), 0);
    }
    copter_find_searchlight_pos(copter);
    if (CI(copter, 0x330) != 0 && (g_opt_mir != 0 || g_opt_dir != 0))
        copter_draw_light_glows(copter, ctx, scale);
    else if (CF(copter, 0xdc) < DAT_00593b85)
        copter_draw_fallback_effect(copter, ctx);
}

/* 0x461b40 */
void copter_draw_rotor_set_a(char *copter, char *ctx)
{
    copter_draw_rotors(copter, ctx, (&DAT_00593b97), (&DAT_00593b92), (&DAT_00593b8d));
}

/* 0x461b70 */
void copter_draw_rotor_set_l(char *copter, char *ctx)
{
    copter_draw_rotors(copter, ctx, (&DAT_00593baa), (&DAT_00593ba3), (&DAT_00593b9c));
}

/* speed state (+0x2c4, 0..5) from |target speed (+0x2a0) - speed (+0x19c)| */
/* 0x461ba0 */
void copter_select_speed_state(char *copter)
{
    CC_F32 float d, v;

    d = fabs(CF(copter, 0x2a0) - CF(copter, 0x19c));
    if (DAT_00593bb5 < d) {
        CI(copter, 0x2c4) = 5;
        return;
    }
    if (DAT_00593bbd < d) {
        CI(copter, 0x2c4) = 4;
        return;
    }
    if (DAT_00593bc5 < d) {
        CI(copter, 0x2c4) = 3;
        return;
    }
    v = CF(copter, 0x2a0);
    if (v < DAT_00593bcd) {
        CI(copter, 0x2c4) = 1;
        return;
    }
    if (v < 1.0) {
        CI(copter, 0x2c4) = 0;
        return;
    }
    CI(copter, 0x2c4) = 2;
}

/* torque control (+0x2e4/+0x2ec) for the speed state */
/* 0x461c90 */
void copter_apply_speed_state_torque(char *copter)
{
    CC_F32 float k;

    if (CI(copter, 0x330) == 0)
        return;
    switch (CI(copter, 0x2c4)) {
    case 0:
        k = DAT_005b215c;
        CF(copter, 0x2e4) = (float)((double)CF(copter, 0x2e4) - (double)k * CF(copter, 0x31c));
        CF(copter, 0x2ec) = (float)((double)CF(copter, 0x2ec) - (double)k * CF(copter, 0x314));
        break;
    case 1:
        if (CF(copter, 0x32c) < DAT_005b217c)
            CF(copter, 0x2e4) = CF(copter, 0x2e4) - DAT_005b2174;
        break;
    case 3:
        if (CF(copter, 0x32c) < DAT_005b2180)
            CF(copter, 0x2e4) = DAT_005b2174 + CF(copter, 0x2e4);
        break;
    case 4:
        if (CF(copter, 0x32c) < DAT_005b217c)
            CF(copter, 0x2e4) = DAT_005b2174 + CF(copter, 0x2e4);
        break;
    case 5:
        if (CF(copter, 0x32c) < DAT_005b2178)
            CF(copter, 0x2e4) = DAT_005b2174 + CF(copter, 0x2e4);
        break;
    default:
        break;
    }
}

/* height above ground, lowest point, horizontal speed, vertical velocity clamp */
/* 0x461dc0 */
void copter_update_ground_contact(char *copter)
{
    CC_F32 float v;

    if (g_frame_tick < g_frame_start || CB(copter, 4) == 0)
        return;
    CF(copter, 0xd8) = vmath_point_height_in_frame(CP(copter, 0xa4), CP(copter, 0xc8), CP(copter, 8));
    CF(copter, 0xdc) = rbody_calc_lowest_point_height(copter);
    CF(copter, 0x19c) = (float)cc_sqrt((double)CF(copter, 0x1c) * CF(copter, 0x1c) +
                                    (double)CF(copter, 0x14) * CF(copter, 0x14));
    if (CI(copter, 0xdc) < 0x3f19999a) {
        if (CI(copter, 0x330) != 0) {
            v = CF(copter, 0x18);
            CF(copter, 0x18) = (v > 0.0f) ? v : 0.0f;
        } else {
            CI(copter, 0x18) = 0;
        }
    } else {
        CF(copter, 0x18) = CF(copter, 0x18) + DAT_00593bd5;
        rbody_clamp_angular_velocity(copter);
    }
    if (CI(copter, 0x138) != 0 && CI(copter, 0x144) == 0)
        rbody_update_basis_and_corners(copter);
}

/* yaw steering towards the target heading, and velocity damping */
/* 0x461ed0 */
void copter_damp_velocity_and_yaw(char *copter)
{
    CC_F32 float damp, t;
    int a, b, d;

    if (CI(copter, 0xdc) < 0x3f19999a) {
        damp = 0.8f;
    } else {
        t = CF(copter, 0x2a4);
        if (t > DAT_00593bdd)
            t = (float)((double)t + DAT_00593be5);
        a = (int)(CF(copter, 0x328) * DAT_00593bed);
        b = (int)(DAT_00593bed * t);
        d = vmath_angle_diff_1024(b, a);
        if ((d > 0 ? d : -d) > 5) {
            CC_F32 float v = DAT_005b2170;
            if (d > 0) {
                CF(copter, 0x2e8) = v + CF(copter, 0x2e8);
                CF(copter, 0x2ec) = (float)((double)CF(copter, 0x2ec) - (double)v * DAT_00593bdd);
            } else {
                CF(copter, 0x2e8) = CF(copter, 0x2e8) - v;
                CF(copter, 0x2ec) = (float)((double)v * DAT_00593bdd + CF(copter, 0x2ec));
            }
        }
        CF(copter, 0x2e8) = (float)((double)CI(copter, 0x2d0) * DAT_005b2154 + CF(copter, 0x2e8));
        damp = DAT_005b216c;
    }
    CF(copter, 0x58) = CF(copter, 0x58) * damp;
    CF(copter, 0x5c) = CF(copter, 0x5c) * damp;
    CF(copter, 0x60) = CF(copter, 0x60) * damp;
}

/* vertical-rate controller (+0x2c0 selects the target), control values and tilt compensation */
/* 0x462030 */
void copter_update_flight_control(char *copter)
{
    CC_F32 float local = 0.0f, cs, t;
    CC_F32 float damp = 0.9f;

    if (CI(copter, 0x330) != 0) {
        switch (CI(copter, 0x2c0)) {
        case -2: local = (float)(DAT_00593bf5 - CF(copter, 0x18)); break;
        case -1: local = (float)(DAT_00593bfd - CF(copter, 0x18)); break;
        case 0: local = -CF(copter, 0x18); break;
        case 1: local = (float)(DAT_00593c05 - CF(copter, 0x18)); break;
        case 2: local = (float)(DAT_00593c0d - CF(copter, 0x18)); break;
        default: break;
        }
        if (local > DAT_005b214c) {
            local = DAT_005b214c;
        } else if (local < -DAT_005b2150) {
            local = -DAT_005b2150;
        }
        local = local + DAT_00593c15;
        CF(copter, 0x30c) = CF(copter, 0x30c) + local;
        cs = (float)cos_rev(CF(copter, 0x32c));
        if (cs > DAT_00593c1d)
            CF(copter, 0x30c) = (float)(((1.0 - (double)cs) / cs * local) + CF(copter, 0x30c));
    }
    if (CI(copter, 0xdc) < 0x3f19999a) {
        CF(copter, 0x14) = CF(copter, 0x14) * damp;
        CF(copter, 0x1c) = CF(copter, 0x1c) * damp;
        return;
    }
    copter_select_speed_state(copter);
    copter_apply_speed_state_torque(copter);
    CF(copter, 0x2ec) = (float)((double)CI(copter, 0x2cc) * DAT_005b2154 + CF(copter, 0x2ec));
    CF(copter, 0x2e4) = (float)((double)DAT_005b2154 * CI(copter, 0x2c8) + CF(copter, 0x2e4));
    CF(copter, 0x2e4) = (float)((double)CF(copter, 0x2e4) - (double)DAT_005b2158 * CF(copter, 0x320));
    CF(copter, 0x2ec) = (float)((double)CF(copter, 0x2ec) - (double)DAT_005b2158 * CF(copter, 0x324));
    t = (float)((double)DAT_005b2160 * CF(copter, 0x314));
    CF(copter, 0x308) = (float)((double)CF(copter, 0x308) - fabs((double)CF(copter, 0x314)) * t);
    t = (float)((double)DAT_005b2164 * CF(copter, 0x31c));
    CF(copter, 0x310) = (float)((double)CF(copter, 0x310) - fabs((double)CF(copter, 0x31c)) * t);
}

/* per-frame physics callback of a copter */
/* 0x462270 */
void copter_update_physics(char *copter)
{
    float dir[3], tr[9];
    CC_F32 float k;
    float *v;

    dir[0] = DAT_005b2184;
    dir[1] = DAT_005b2188;
    dir[2] = DAT_005b218c;
    CI(copter, 0x308) = 0;
    CI(copter, 0x30c) = 0;
    CI(copter, 0x310) = 0;
    CI(copter, 0x2e4) = 0;
    CI(copter, 0x2e8) = 0;
    CI(copter, 0x2ec) = 0;
    mat3_transpose(CP(copter, 0x34), tr);
    v = CP(copter, 0x14);
    CF(copter, 0x314) = (float)xf_d(v, tr, 0);
    CF(copter, 0x318) = (float)xf_d(v, tr, 1);
    CF(copter, 0x31c) = (float)xf_d(v, tr, 2);
    CF(copter, 0x328) = copter_calc_angle_wrapper(CP(copter, 0x34));
    copter_calc_pitch_roll(CP(copter, 0x34), CF(copter, 0x328), CP(copter, 0x320), CP(copter, 0x324));
    CF(copter, 0x32c) = (float)(1.0 - vec3_dot(dir, CP(copter, 0x40)));
    copter_update_flight_control(copter);
    copter_damp_velocity_and_yaw(copter);
    v = CP(copter, 0x308);
    CF(copter, 0x2fc) = (float)xf_d(v, CP(copter, 0x34), 0);
    CF(copter, 0x300) = (float)xf_d(v, CP(copter, 0x34), 1);
    CF(copter, 0x304) = (float)xf_d(v, CP(copter, 0x34), 2);
    v = CP(copter, 0x2e4);
    CF(copter, 0x2d8) = (float)xf_d(v, CP(copter, 0x34), 0);
    CF(copter, 0x2dc) = (float)xf_d(v, CP(copter, 0x34), 1);
    CF(copter, 0x2e0) = (float)xf_d(v, CP(copter, 0x34), 2);
    k = DAT_00593c25;
    CF(copter, 0x14) = (float)((double)CF(copter, 0x2fc) * k + CF(copter, 0x14));
    CF(copter, 0x18) = (float)((double)CF(copter, 0x300) * k + CF(copter, 0x18));
    CF(copter, 0x1c) = (float)((double)CF(copter, 0x304) * k + CF(copter, 0x1c));
    CF(copter, 0x58) = (float)((double)CF(copter, 0x2d8) * k + CF(copter, 0x58));
    CF(copter, 0x5c) = (float)((double)CF(copter, 0x2dc) * k + CF(copter, 0x5c));
    CF(copter, 0x60) = (float)((double)k * CF(copter, 0x2e0) + CF(copter, 0x60));
    copter_update_ground_contact(copter);
}
