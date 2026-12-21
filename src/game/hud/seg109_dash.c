/* seg109: cockpit dashboard (dash_*): loads dash.fce / dash texture, parses the gauge ranges from the
   part names and draws the dash model (needles, lights, glare) for first-person views. */
#include "nfs4.h"
#include <string.h>
#include <math.h>
#include <stdio.h>


/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* Mrc.dummy_pos / part_pos are declared [3][N] in nfs4_types.h but are really N x vec3 (12-byte stride) */
#define DUMMY_POS(m, k) (((float *)(m)->dummy_pos) + 3 * (k))
#define PART_POS(m, k)  (((float *)(m)->part_pos) + 3 * (k))

typedef int (__stdcall *talloc5_fn)(int, int, int, int, int);
typedef void (__stdcall *tupdate_fn)(int, void *, void *);

/* read the "(a to b)" ranges of the _MPH / _RPM needle parts from the part names */
/* 0x4d1580 */
void dash_parse_part_ranges(void)
{
    int i;
    char *name, *p;

    DAT_0080bae0 = 0;
    DAT_0080bae4 = 0;
    DAT_0080bae8 = 0;
    DAT_0080badc = 0;
    for (i = 0; i < g_dash_model->num_parts; i++) {
        name = g_dash_model->part_names[i].text;
        if (strstr(name, "_MPH") != 0) {
            p = strchr(name, '(');
            if (p != 0)
                sscanf(p, "(%f to %f)", &DAT_0080bae4, &DAT_0080bae8);
        }
        if (strstr(name, "_RPM") != 0) {
            p = strchr(name, '(');
            if (p != 0)
                sscanf(p, "(%f to %f)", &DAT_0080badc, &DAT_0080bae0);
        }
    }
}

/* nonzero once dash_load succeeded */
/* 0x4d1690 */
int dash_is_loaded(void)
{
    if (g_dash_loaded != 0)
        return 1;
    return 0;
}

int __stdcall render_talloc(int, int, int, int, int);
/* load dash.fce from the archive, copy the car colour tables and upload the dash texture */
/* 0x4d16b0 */
void dash_load(unsigned char *archive, int tex_slot, Mrc *car, unsigned char *palette)
{
    unsigned int offset, size;
    Mrc *blob;
    char *fsh;
    int bitmap, w;
    unsigned int *chunk;
    unsigned char *pixels;

    g_dash_loaded = 0;
    g_dash_model = 0;
    DAT_007cbad4 = 0;
    if (archive_find_entry((unsigned int *)archive, (unsigned int *)"dash.fce", 0, &offset, &size) != 0
        && offset != 0 && size != 0) {
        blob = mem_alloc(&DAT_005997e8, size, 0);
        bcopy(archive + offset, blob, size);
        g_dash_model = mrc_init_object(blob);
        if (g_mirror != 0)
            mrc_mirror_model_x(g_dash_model);
        g_dash_model->num_colors = car->num_colors;
        memcpy(g_dash_model->colors_hsva, car->colors_hsva, 0x40);
        memcpy(g_dash_model->tint_table_a, car->tint_table_a, 0x40);
        memcpy(g_dash_model->tint_table_b, car->tint_table_b, 0x40);
        memcpy(g_dash_model->tint_table_c, car->tint_table_c, 0x40);
        if (g_dash_model != 0) {
            DAT_007cbad8 = tex_slot;
            if (((*(unsigned int *)&g_render_flags) & 1) != 0) {
                archive_find_entry_wrap((unsigned int *)archive, (unsigned int *)"dash.fsh", 0, &offset, &size);
                fsh = (char *)(fsh_get_entry_data(archive + offset, 0));
                chunk = img_find_bitmap_chunk((unsigned int *)fsh);
                pixels = (unsigned char *)(chunk + 4);
                mrc_tint_palette256((unsigned char *)g_dash_model, pixels, palette);
                w = *(int *)(fsh + 2) >> 16;
                bitmap = ((talloc5_fn)(uintptr_t)render_talloc)(w, *(int *)(fsh + 4) >> 16, 2, 4, 0);
                g_dash_model->texture_handles[0] = bitmap;
                ((tupdate_fn)p_THRASH_tupdate)(g_dash_model->texture_handles[0], fsh + 0x10, pixels);
            } else {
                archive_find_entry_wrap((unsigned int *)archive, (unsigned int *)"dash00.tga", 0, &offset, &size);
                mrc_init_object_tga(g_dash_model, archive + offset, 0x100, DAT_007cbad8,
                                    palette, 0, (&g_dash_pix_on));
            }
            DAT_007cbad4 = 0;
            g_dash_loaded = 1;
            dash_parse_part_ranges();
        }
    }
}

/* free the dash model and clear the whole dash state block */
/* 0x4d1910 */
void dash_unload(void)
{
    if (g_dash_model != 0 && g_dash_loaded != 0) {
        mrc_free_object(g_dash_model);
        memclear(&g_dash_loaded, 0x40020);
        g_dash_model = 0;
    }
}

/* draw one dash part: part matrix from the car/view orientation, eye offset, then queue and submit */
/* 0x4d1950 */
void dash_draw_part(int *view, Car *car, int part, void *rot, int lighting, int extra)
{
    float m1[9], m2[9], tm[9];
    float pos0[3];
    Vec3f eye;
    float vec[3];
    CC_F32 float ex, ey, ez;
    RList list;
    int i;

    for (i = 0; i < 9; i++)
        m1[i] = (&g_identity3)[i];
    for (i = 0; i < 9; i++)
        m2[i] = (&g_identity3)[i];
    vec[0] = (&g_zero_vec)[0];
    vec[1] = (&g_zero_vec)[1];
    vec[2] = (&g_zero_vec)[2];
    pos0[0] = PART_POS(g_dash_model, part)[0];
    pos0[1] = PART_POS(g_dash_model, part)[1];
    pos0[2] = PART_POS(g_dash_model, part)[2];
    mrc_reset_draw_list();
    for (i = 0; i < 9; i++)
        m1[i] = m1[i] * 77.0;
    mat3_transpose(car->orient, tm);
    mat3_mul((float *)(view + 5), tm, m2);
    mat3_transpose(m2, m2);
    eye = dash_get_eye_offset();
    eye.x = eye.x * -77.0f;
    eye.y = eye.y * -77.0f;
    eye.z = eye.z * -77.0f;
    ex = eye.x * m2[0] + eye.y * m2[3] + eye.z * m2[6];
    ey = eye.x * m2[1] + eye.y * m2[4] + eye.z * m2[7];
    ez = eye.x * m2[2] + eye.y * m2[5] + eye.z * m2[8];
    vec[0] = ex;
    vec[1] = ey;
    vec[2] = ez;
    mrc_transform_part(g_dash_model, part, rot, pos0, m1, 0, m2, vec, extra);
    list = mrc_get_draw_list();
    if (lighting != 0)
        list = zsort_sort_poly_list(list);
    render_submit_draw_list(view, list);
}

/* eye position: dummy 0 of the dash model (dummy 1 when view mode 1), default unit vector */
/* 0x4d1b00 */
Vec3f dash_get_eye_offset(void)
{
    Vec3f r;
    float tmp[3];
    float *src;

    if (g_dash_model == 0 || g_dash_model->num_dummies == 0) {
        src = (&g_zero_vec);
    } else {
        tmp[0] = DUMMY_POS(g_dash_model, 0)[0];
        tmp[1] = DUMMY_POS(g_dash_model, 0)[1];
        tmp[2] = DUMMY_POS(g_dash_model, 0)[2];
        if ((&g_look_dir)[0] == 1) {
            if (g_dash_model->num_dummies < 2) {
                tmp[0] = 0.0f;                 /* only x is cleared, y/z keep dummy 0 */
            } else {
                tmp[0] = DUMMY_POS(g_dash_model, 1)[0];
                tmp[1] = DUMMY_POS(g_dash_model, 1)[1];
                tmp[2] = DUMMY_POS(g_dash_model, 1)[2];
            }
        }
        src = tmp;
    }
    r.x = src[0];
    r.y = src[1];
    r.z = src[2];
    return r;
}

/* single-player, view car == camera target, camera mode 1, not paused, dash loaded */
/* 0x4d1b70 */
int dash_is_active(void)
{
    Car *c;
    int idx = g_local_slot;

    if (g_conntype != 1) {
        c = (Car *)camera_get_target_car(0);
        if (c == g_car_ptrs_all[idx] && camera_get_mode(0) == 1 && mm_hud_flag2 == 0 && g_dash_loaded != 0)
            return 1;
    }
    return 0;
}

/* swap the dash texture between the unlit and lit pixel sets when dash_is_active toggles */
/* 0x4d1bc0 */
void dash_update_texture(void)
{
    if (((*(unsigned int *)&g_render_flags) & 1) == 0) {
        if (dash_is_active() == 0) {
            if (DAT_007cbad4 != 0) {
                ((tupdate_fn)p_THRASH_tupdate)(DAT_007cbad8, (&g_dash_pix_off), 0);
                DAT_007cbad4 = 0;
            }
        } else if (DAT_007cbad4 == 0) {
            ((tupdate_fn)p_THRASH_tupdate)(DAT_007cbad8, (&g_dash_pix_on), 0);
            DAT_007cbad4 = 1;
            return;
        }
    } else {
        DAT_007cbad4 = 1;
    }
}

/* 0 for car types 0x12, 0x27, 0x31 and 2 (no dash model), else 1 */
/* 0x4d1c40 */
int dash_car_supports_dash(void)
{
    int id = g_car_ptrs_all[g_local_slot]->setup->car_id;

    if (id != 0x12 && id != 0x27 && id != 0x31 && id != 2)
        return 1;
    return 0;
}

/* draw the whole dash for a first-person view: needles (rpm/speed/steering), lights, glare */
/* 0x4d1c80 */
void dash_draw(int *view)
{
    int camv;
    int is_b, is_r, is_l;
    int show_orm, show_olm;
    Car *car;
    float dir[3];
    float tm[9];
    CC_F32 float lv[3];
    float ldir[3];
    float env[9], envm[9], envp[9];
    float rotm[9];
    unsigned int ambient;
    int p, i, lit;
    int alpha_i;
    int hsv_in[4], hsv_out[4];
    int extra;
    int partidx;
    char *name;
    CC_F32 float lo, hi, v, ang, d;
    float *envsrc;
    int found;

    camv = (&g_look_dir)[view[1]];
    is_b = camv == 1;
    is_r = camv == 3;
    is_l = camv == 2;
    if (g_mirror != 0) {
        is_r = camv == 2;
        is_l = camv == 3;
    }
    if ((is_b != 0 && dash_car_supports_dash() == 0) || dash_is_active() == 0 || DAT_007cbad4 == 0)
        return;

    show_orm = 1;
    show_olm = 1;
    car = g_car_ptrs_all[g_local_slot];
    dir[0] = car->orient[6];
    dir[1] = car->orient[7];
    dir[2] = car->orient[8];
    if (car->unk_910 != 0)
        extra = DAT_008aa470;
    else
        extra = *(int *)(*(char **)&DAT_008aa39c + 4);   /* DAT_008aa39c holds a pointer */
    ambient = cardraw_avg_wheel_ground_color(car);
    screen_apply_view_and_clip((int *)&DAT_00853a10, 0x50, g_mirror);
    if (g_opt_mir != 0) {
        ambient = cardraw_apply_object_lighting(car, ambient);
        ambient = cardraw_apply_track_lighting(car, ambient);
    }
    partidx = mrc_find_part_by_name(car->model, ":ORM");
    if (partidx >= 0 && car->part_detached[partidx] != 0)
        show_orm = 0;
    partidx = mrc_find_part_by_name(car->model, ":OLM");
    if (partidx >= 0 && car->part_detached[partidx] != 0)
        show_olm = 0;
    mrc_init_light_defaults();
    mat3_transpose(car->orient, tm);
    lv[0] = (&g_light_vec)[0] * tm[0] + (&g_light_vec)[1] * tm[3] + (&g_light_vec)[2] * tm[6];
    lv[1] = (&g_light_vec)[0] * tm[1] + (&g_light_vec)[1] * tm[4] + (&g_light_vec)[2] * tm[7];
    lv[2] = (&g_light_vec)[0] * tm[2] + (&g_light_vec)[1] * tm[5] + (&g_light_vec)[2] * tm[8];
    ldir[0] = lv[0] * g_k_light_scale;
    ldir[1] = lv[1] * g_k_light_scale;
    ldir[2] = lv[2] * g_k_light_scale;
    mrc_set_light_dir(ldir);
    envsrc = mrc_make_env_matrix_from_angles(dir);
    for (i = 0; i < 9; i++)
        env[i] = envsrc[i];
    mat3_rotate_y(env, -car->phase_990, envm);
    mat3_rotate_y(env, car->phase_990, envp);
    for (i = 0; i < 9; i++)
        envm[i] = envm[i] * g_k_env_scale;
    for (i = 0; i < 9; i++)
        envp[i] = envp[i] * g_k_env_scale;
    mrc_set_env_matrix((int *)envp);
    for (p = 0; p < g_dash_model->num_parts; p++) {
        name = g_dash_model->part_names[p].text;
        lit = strstr(name, ":S") != 0;
        mrc_set_poly_alphas(0xff, 0x3f);
        mrc_set_lighting_mode(1);
        mrc_set_ambient_color(ambient);
        if (car->setup->flag_24 != 0 && strstr(name, "_TOP") != 0)
            continue;
        if (is_b != 0)
            found = strstr(name, ":B") != 0;
        else if (is_r != 0)
            found = strstr(name, ":R") != 0;
        else if (is_l != 0)
            found = strstr(name, ":L") != 0;
        else
            found = strstr(name, ":F") != 0;
        if (!found)
            continue;
        if (strstr(name, "_LDASH") != 0) {
            if (car->setup->car_id != 1 && car->signal_state == 0)
                continue;
            mrc_set_lighting_mode(0);
            mrc_set_ambient_color(0xffffffff);
            hsv_in[0] = (ambient >> 16) & 0xff;
            hsv_in[1] = (ambient >> 8) & 0xff;
            hsv_in[2] = ambient & 0xff;
            hsv_in[3] = 0x7f;
            mrc_rgb_to_hsv(hsv_in, hsv_out);
            alpha_i = 0xff - cc_fistp((float)hsv_out[2] * (-lv[2] + 1.0) * 0.5);
            if (alpha_i < 0)
                mrc_set_poly_alphas(0, 0x3f);
            else if (alpha_i > 0xff)
                mrc_set_poly_alphas(0xff, 0x3f);
            else
                mrc_set_poly_alphas((unsigned char)alpha_i, 0x3f);
        }
        if (strstr(name, "_RPM") != 0) {
            lo = DAT_0080badc;
            hi = DAT_0080bae0;
            v = (hi - lo) * car->rpm / car->perf->engine_redline_rpm + lo;
            if (v < lo) v = lo;
            else if (v > hi) v = hi;
            ang = -v;
            if (g_mirror != 0)
                ang = -ang;
            mat3_make_rot_z(rotm, ang);
            if (car->signal_state != 0 || car->setup->car_id == 1) {
                mrc_set_lighting_mode(0);
                mrc_set_ambient_color(0xffffffff);
            }
            dash_draw_part(view, car, p, rotm, lit, 0);
        } else if (strstr(name, "_MPH") != 0) {
            lo = DAT_0080bae4;
            hi = DAT_0080bae8;
            d = hi - lo;
            v = fabs(car->local_vel[2]) * d / car->perf->max_velocity + lo;
            if (v < lo) v = lo;
            else if (v > hi) v = hi;
            ang = -v;
            if (g_mirror != 0)
                ang = -ang;
            mat3_make_rot_z(rotm, ang);
            if (car->signal_state != 0 || car->setup->car_id == 1) {
                mrc_set_lighting_mode(0);
                mrc_set_ambient_color(0xffffffff);
            }
            dash_draw_part(view, car, p, rotm, lit, 0);
        } else if (strstr(name, "_W") != 0) {
            ang = (float)(car->steer_feedback * -60) * 1.52587890625e-05f;
            mat3_make_rot_z(rotm, ang);
            dash_draw_part(view, car, p, rotm, lit, 0);
        } else if (strstr(name, "_DM") != 0) {
            if (show_olm != 0) {
                mrc_set_env_matrix((int *)envm);
                dash_draw_part(view, car, p, 0, lit, extra);
            }
        } else if (strstr(name, "_PM") != 0) {
            if (show_orm != 0) {
                mrc_set_env_matrix((int *)envp);
                dash_draw_part(view, car, p, 0, lit, extra);
            }
        } else {
            dash_draw_part(view, car, p, 0, lit, 0);
        }
    }
    camview_apply_camera_view(view);
}
