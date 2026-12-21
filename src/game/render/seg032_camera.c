/* seg032: camera mode updaters (track/chase/orbit/anim cameras), the per-mode dispatcher and the
   per-frame camera update. `cam` is the camera object of one viewer (pos +0x14, matrix +0x2c,
   target car +4, viewer index +0xc), `car` the followed Car.
   Float notes: every float variable is rounded to 32 bits when stored; the vector * 3x3 matrix
   products are sums of three products evaluated left to right, rounded once when stored. */
#include "nfs4.h"
#include <stdio.h>
#include <math.h>

#define FL(p, o) (*(float *)((char *)(p) + (o)))
#define CI(p, o) (*(int *)((char *)(p) + (o)))
/* pointer slots read as char * (symbols/ptr64/slots.tsv; spec R09b): CP of an object of the data block (the camera
   objects at 0x65a9f0, +4/+8 cars; the helicopters of the pool 0x6818cc, +0x29c), through the mirror; CARP of a Car
   (+0x474, +0xa14), by PSLOT(Car) */
#define CP(p, o) (*(char **)PSLOT_DATA((char *)(p) + (o)))
#define CARP(c, o) (*(char **)PSLOT(Car, c, o))

#define TCAM(i) ((char *)&DAT_00660fbc + (i) * 0x44)   /* track cam table, 0x44-byte records */

/* o = v * m (v is a row vector, m a row-major 3x3), each sum rounded once */
static void mat_vec(const float *m, const float *v, float *o)
{
    o[0] = v[0] * m[0] + v[1] * m[3] + v[2] * m[6];
    o[1] = v[0] * m[1] + v[1] * m[4] + v[2] * m[7];
    o[2] = v[0] * m[2] + v[1] * m[5] + v[2] * m[8];
}

/* cam position = car position + o */
static void set_pos_car_plus(char *cam, const float *carpos, const float *o)
{
    FL(cam, 0x14) = carpos[0] + o[0];
    FL(cam, 0x18) = carpos[1] + o[1];
    FL(cam, 0x1c) = carpos[2] + o[2];
}

/* index i + dir wrapped into [0, track_node_count) */
static int wrap_idx(int base, int dir)
{
    int x = base + dir;
    if (dir >= 0)
        return x < g_track_node_count ? x : x - g_track_node_count;
    return x < 0 ? x + g_track_node_count : x;
}

static unsigned short node_lane_mask(int node)
{
    return *(unsigned short *)((char *)g_track_nodes + node * 0x54 + 0x4c);
}

/* anim_start result sign-extended from AL (-1 = no free instance) */
static int anim_start_i(int file)
{
    signed char r = (signed char)anim_start(file);
    return r;
}

/* after a failed/finished animation: switch to the next mode of the cycle (or the default one) */
static void anim_leave(char *cam)
{
    int m = (&g_cycle_modes)[CI(cam, 0xc)];
    if (camera_mode_in_cycle(m) == 0)
        camera_begin_transition(g_mode_next, CI(cam, 0xc));
    else
        camera_begin_transition((&g_cycle_modes)[CI(cam, 0xc)], CI(cam, 0xc));
}

/* index of the record of the track cam table (0x660fbc, 0x44 bytes each) whose sector range
   contains the followed car's sector; -1 if none */
/* 0x43e1d0 */
int camera_find_track_cam_index(unsigned int viewer)
{
    unsigned int v;
    int sector;
    int i;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    sector = CI(CP((&g_cam_e80)[v], 4), 0xf8);
    for (i = 0; i < DAT_00660fb8; i++) {
        if (sector < CI(TCAM(i), 0x38))
            continue;
        if (sector > CI(TCAM(i), 0x40))
            continue;
        return i;
    }
    return -1;
}

/* v unchanged when the camera has no target, else v scaled by a constant */
/* 0x43e270 */
float camera_scale_if_target(void *cam, float v)
{
    CC_F32 float r;

    if (CP(cam, 4) != 0)
        r = v * DAT_00592a5a;
    else
        r = v;
    return r;
}

/* 1 if the set bits of mask are not one contiguous run starting at the lowest set bit */
/* 0x43e2a0 */
int camera_bits_gap_check(unsigned short mask)
{
    unsigned short m = mask;
    unsigned short b = m & (m - 1);
    unsigned short c = m - b;

    while (m != 0) {
        if ((unsigned int)m - (unsigned int)b != (unsigned int)c)
            return 1;
        c = c * 2;
        m = b;
        b = b & (b - 1);
    }
    return 0;
}

/* scale vec by a speed dependent drag factor (y gets it squared) */
/* 0x43e310 */
void camera_apply_drag(void *car, float k, float *vec)
{
    CC_F32 float t, f, g;

    if ((*(int *)&k & 0x7fffffff) != 0) {
        t = FL(car, 0x430);
        if (t > DAT_00592a5e)
            t = DAT_00592a5e;
        if (!(t >= DAT_00592a62))
            t = DAT_00592a62;
        f = 1.0f - (t + DAT_00592a5e) * DAT_00592a66;
        g = 1.0f - f * k;
        vec[0] = vec[0] * g;
        vec[1] = g * g * vec[1];
        vec[2] = vec[2] * g;
    }
}

/* mode 1: driver's seat (dash camera) when the dash is loaded, else the mount view */
/* 0x43e3b0 */
void camera_update_mode1(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float v[3], o[3], pos[3];
    Vec3f e;
    int look;

    memcpy(v, c + 0xec, 12);
    pos[0] = FL(car, 8);
    pos[1] = FL(car, 0xc);
    pos[2] = FL(car, 0x10);
    if (car[6] == 0 || g_dash_loaded == 0 || car != (char *)g_car_ptrs_all[g_local_slot]
        || g_conntype == 1 || ((&g_look_dir)[CI(c, 0xc)] == 1 && dash_car_supports_dash() == 0)) {
        camera_update_mount_view(cam);
        return;
    }
    e = dash_get_eye_offset();
    memcpy(v, &e, 12);
    look = (&g_look_dir)[CI(c, 0xc)];
    if (look == 1) {
        FL(c, 0xf8) = 0.5f;
    } else if (look == 3) {
        if (0.0f > FL(c, 0xf8) || CI(c, 0xf8) >= 0x3e800000)
            CI(c, 0xf8) = 0x3e800000;
        else
            FL(c, 0xf8) = FL(c, 0xf8) + DAT_00592a6a;
    } else if (look == 2) {
        if (0.0f < FL(c, 0xf8) || FL(c, 0xf8) <= DAT_00592a6e)
            CI(c, 0xf8) = 0xbe800000;
        else
            FL(c, 0xf8) = FL(c, 0xf8) + DAT_00592a72;
    } else {
        CI(c, 0xf8) = 0;
    }
    mat3_rotate_y((float *)(car + 0x34), FL(c, 0xf8), (float *)(c + 0x2c));
    mat_vec((float *)(car + 0x34), v, o);
    set_pos_car_plus(c, pos, o);
}

/* mode 2 and the fallback of several modes: seat behind/above the car, look-side variants */
/* 0x43e5d0 */
void camera_update_mount_view(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float v[3], o[3], pos[3];
    int look;

    memcpy(v, c + 0xec, 12);
    pos[0] = FL(car, 8);
    pos[1] = FL(car, 0xc);
    pos[2] = FL(car, 0x10);
    v[1] = v[1] * FL(CP(c, 8), 0x80);
    v[2] = FL(car, 0x98) * DAT_00592a7a;
    if (v[2] > FL(car, 0x98) + DAT_00592a82)
        v[2] = FL(car, 0x98) + DAT_00592a82;
    v[0] = 0.0f;
    if ((&g_look_dir)[CI(c, 0xc)] == 1)
        *(unsigned int *)&v[2] ^= 0x80000000u;
    if ((&g_look_dir)[CI(c, 0xc)] == 3)
        v[0] = FL(car, 0x90) * DAT_00592a86;
    if ((&g_look_dir)[CI(c, 0xc)] == 2)
        v[0] = -FL(car, 0x90) * DAT_00592a86;
    mat_vec((float *)(car + 0x34), v, o);
    set_pos_car_plus(c, pos, o);
    look = (&g_look_dir)[CI(c, 0xc)];
    if (look == 1) {
        camera_mat3_flip_axes((float *)(car + 0x34), (float *)(c + 0x2c));
    } else if (look == 3) {
        camera_mat3_turn_side_b((float *)(car + 0x34), (float *)(c + 0x2c));
    } else if (look == 2) {
        camera_mat3_turn_side_a((float *)(car + 0x34), (float *)(c + 0x2c));
    } else {
        memcpy(c + 0x2c, car + 0x34, 36);
    }
}

/* shared tail of the two chase cameras: rotate the offset into the car frame and smooth it */
static void chase_finish(char *c, char *car, float *v, float scale)
{
    float o[3], prev[3];
    CC_F32 float d[3], s[3];
    const float *out;
    int look = (&g_look_dir)[CI(c, 0xc)];

    if (look == 1) {
        *(unsigned int *)&v[2] ^= 0x80000000u;
        mat_vec((float *)(car + 0x34), v, o);
        out = o;
    } else if (look == 3) {
        v[0] = v[2];
        v[2] = 0.0f;
        mat_vec((float *)(car + 0x34), v, o);
        out = o;
    } else if (look == 2) {
        v[0] = -v[2];
        v[2] = 0.0f;
        mat_vec((float *)(car + 0x34), v, o);
        out = o;
    } else {
        mat_vec((float *)(car + 0x34), v, o);
        if (CI(c, 0xe8) == 1) {
            memcpy(prev, o, 12);
            CI(c, 0xe8) = 0;
        } else if ((&g_cam_busy)[CI(c, 0xc) * 2] == 0) {
            memcpy(prev, c + 0x20, 12);
        } else {
            memcpy(prev, o, 12);
        }
        d[0] = o[0] - prev[0];
        d[1] = o[1] - prev[1];
        d[2] = o[2] - prev[2];
        s[0] = d[0] * scale;
        s[1] = d[1] * scale;
        s[2] = d[2] * scale;
        FL(c, 0x20) = prev[0] + s[0];
        FL(c, 0x24) = prev[1] + s[1];
        FL(c, 0x28) = prev[2] + s[2];
        out = (const float *)(c + 0x20);
    }
    FL(c, 0x14) = FL(car, 8) + out[0];
    FL(c, 0x18) = FL(car, 0xc) + out[1];
    FL(c, 0x1c) = FL(car, 0x10) + out[2];
}

/* mode 4 and 6: chase behind the car, speed dependent smoothing */
/* 0x43e7d0 */
void camera_update_chase_b(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float v[3];
    CC_F32 float scale, m;

    memcpy(v, c + 0xec, 12);
    if (CI(car, 0x80) < 0x3f34fdf4) {
        if (CI(c, 0xe8) == 0)
            CI(c, 0xd8) = CI(car, 0xa08) > 0;
        CI(c, 0xe8) = 3;
        goto decay;
    } else if (CI(c, 0xe8) != 0) {
decay:
        CI(c, 0xe8) = CI(c, 0xe8) - 1;
        scale = 0.0f;
    } else {
        scale = camera_scale_if_target(cam, FL(c, 0xfc));
        if ((&g_look_dir)[CI(c, 0xc)] != 1 && (&g_look_dir)[CI(c, 0xc)] != 3 && (&g_look_dir)[CI(c, 0xc)] != 2)
            camera_apply_drag(car, FL(c, 0x100), v);
    }
    m = FL(CARP(car, 0x474), 0x278);
    if (m > DAT_00592a8a)
        m = DAT_00592a8a;
    v[1] = m + v[1];
    v[1] = FL(car, 0x94) * DAT_00592a8e + v[1];
    v[2] = v[2] - DAT_00592a8e * FL(car, 0x98);
    chase_finish(c, car, v, scale);
}

/* mode 0x15: orbit around the car with the frame counter as angle */
/* 0x43ebc0 */
void camera_update_orbit_timer(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    char *tgt;
    CC_F32 float pos[3];
    CC_F32 float t, cs, sn;

    if ((car[0x1f8] & 0x20) != 0)
        tgt = CARP(car, 0xa14);
    else
        tgt = car;
    pos[0] = FL(tgt, 8);
    pos[1] = FL(tgt, 0xc);
    pos[2] = FL(tgt, 0x10);
    CP(c, 8) = tgt;
    t = (float)g_frame_tick * DAT_00592a92;
    CP(c, 4) = CP(c, 8);
    cs = cc_cos(t * DAT_00592a96);
    sn = cc_sin(t * DAT_00592a96);
    FL(c, 0x14) = cs * DAT_00592a9a + pos[0];
    FL(c, 0x18) = sn * DAT_00592a9e + pos[1];
    FL(c, 0x1c) = sn * DAT_00592aa2 + pos[2];
}

/* cam position = pos; zoom (+0x54) = distance(target car, pos) / max_dist when farther, else 0 */
/* 0x43eca0 */
void camera_set_pos_and_zoom(void *cam, float *pos, float max_dist)
{
    char *c = (char *)cam;
    CC_F32 float d;

    FL(c, 0x14) = pos[0];
    FL(c, 0x18) = pos[1];
    FL(c, 0x1c) = pos[2];
    d = vmath_vec3_distance((float *)(CP(c, 8) + 8), pos);
    if (d > max_dist && (*(int *)&max_dist & 0x7fffffff) != 0)
        FL(c, 0x54) = d / max_dist;
    else
        CI(c, 0x54) = 0;
}

/* mode 0x1f: follow the special car (DAT_00681dd4) */
/* 0x43ed10 */
void camera_update_follow_special(void *cam)
{
    char *c = (char *)cam;
    char *sp = (*(char * *)&g_heli_cars);
    char *tgt;
    CC_F32 float zoom;

    if (sp != 0) {
        tgt = CP(sp, 0x29c);
        if (tgt != 0)
            CP(c, 8) = tgt;
        else
            CP(c, 8) = CP(c, 4);
        if (g_opt_mir != 0)
            zoom = 10.0f;
        else
            zoom = 8.0f;
        camera_set_pos_and_zoom(cam, (float *)((*(char * *)&g_heli_cars) + 0x27c), zoom);
    }
}

/* modes 0x19, 0x1b-0x1d: car position + offset rotated by the car matrix (side by look dir) */
/* 0x43ed80 */
void camera_update_special_offset(void *cam)
{
    char *c = (char *)cam;
    char *car;
    float v[3], o[3], pos[3];
    int look;

    memcpy(v, c + 0xec, 12);
    look = (&g_look_dir)[CI(c, 0xc)];
    if (look == 1) {
        *(unsigned int *)&v[2] ^= 0x80000000u;
    } else if (look == 3) {
        v[0] = v[2];
        v[2] = 0.0f;
    } else if (look == 2) {
        v[0] = -v[2];
        v[2] = 0.0f;
    }
    car = CP(c, 4);
    mat_vec((float *)(car + 0x34), v, o);
    pos[0] = FL(car, 8);
    pos[1] = FL(car, 0xc);
    pos[2] = FL(car, 0x10);
    set_pos_car_plus(c, pos, o);
}

/* modes 3 and 5: chase behind the car, speed dependent distance */
/* 0x43ee70 */
void camera_update_chase_a(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float v[3];
    CC_F32 float scale;
    CC_F32 float sp;

    memcpy(v, c + 0xec, 12);
    if ((&g_cam_busy)[CI(c, 0xc) * 2 + 1] > 0x20) {
        v[0] = 0.0f;
        v[1] = 1.0f;
        v[2] = -3.25f;
    }
    if (CI(car, 0x80) < 0x3f34fdf4) {
        if (CI(c, 0xe8) == 0)
            CI(c, 0xd8) = CI(car, 0xa08) > 0;
        CI(c, 0xe8) = 3;
        goto decay;
    } else if (CI(c, 0xe8) != 0) {
decay:
        CI(c, 0xe8) = CI(c, 0xe8) - 1;
        scale = 0.0f;
    } else {
        scale = camera_scale_if_target(cam, FL(c, 0xfc));
        if ((&g_look_dir)[CI(c, 0xc)] != 1 && (&g_look_dir)[CI(c, 0xc)] != 3 && (&g_look_dir)[CI(c, 0xc)] != 2)
            camera_apply_drag(car, FL(c, 0x100), v);
    }
    v[1] = FL(car, 0x94) * DAT_00592aa6 + v[1];
    v[2] = v[2] - DAT_00592aa6 * FL(car, 0x98);
    sp = cc_sqrt(FL(car, 0x43c) * FL(car, 0x43c) + FL(car, 0x434) * FL(car, 0x434));
    sp = sp * DAT_00592aaa;
    if (*(int *)&sp > 0x40c00000)
        sp = 6.0f;
    v[2] = v[2] - sp;
    chase_finish(c, car, v, scale);
}

/* mode 7: orbit around the car (angle +0x11c advanced by +0x110 every +0x114 frames) */
/* 0x43f2c0 */
void camera_update_mode7_orbit(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float pos[3], v[3], o[3];
    CC_F32 float cs, sn;
    int t;

    pos[0] = FL(car, 8);
    pos[1] = FL(car, 0xc);
    pos[2] = FL(car, 0x10);
    if (car[6] != 0 && CI(car, 0x80) < 0x3f34fdf4) {
        if (CI(c, 0xe8) == 0) {
            CI(c, 0xd8) = CI(car, 0xa08) > 0;
            FL(c, 0x28) = pos[2] - FL(c, 0x1c);
            FL(c, 0x24) = pos[1] - FL(c, 0x18);
            FL(c, 0x20) = pos[0] - FL(c, 0x14);
        }
        CI(c, 0xe8) = 0x40;
    }
    if (g_sim_audio_off == 0) {
        t = CI(c, 0x118);
        CI(c, 0x118) = t + 1;
        if (t > CI(c, 0x114)) {
            CI(c, 0x118) = 0;
            FL(c, 0x11c) = FL(c, 0x110) + FL(c, 0x11c);
        }
    }
    cs = cc_cos(FL(c, 0x11c) * DAT_00592aae);
    sn = cc_sin(FL(c, 0x11c) * DAT_00592aae);
    v[0] = FL(c, 0x104) * cs;
    v[2] = FL(c, 0x10c) * sn;
    v[1] = FL(c, 0x108) + sn;
    car = CP(c, 4);
    mat_vec((float *)(car + 0x34), v, o);
    set_pos_car_plus(c, pos, o);
}

/* mode 0x17: like mode 7 but the angle comes from the input state, every other frame */
/* 0x43f4a0 */
void camera_update_mode23_orbit(void *cam)
{
    char *c = (char *)cam;
    char *car;
    float v[3], o[3], pos[3];
    CC_F32 float cs, sn;
    int tick = g_ticks;
    int in_a;

    if (tick - CI(c, 0x120) >= 2) {
        CI(c, 0x120) = tick;
        in_a = g_dbg_flag;
        if (in_a == 0 || g_dbg_val != 0) {
            CI(c, 0x118) = 0;
            if (g_dbg_flag == 0) {
                if (g_dbg_val == -1)
                    FL(c, 0x11c) = FL(c, 0x11c) + DAT_00592ab2;
                else
                    FL(c, 0x11c) = FL(c, 0x11c) + DAT_00592ab6;
            } else {
                FL(c, 0x11c) = g_dbg_val * DAT_00592aba + FL(c, 0x11c);
            }
        }
        cs = cc_cos(FL(c, 0x11c) * DAT_00592abe);
        sn = cc_sin(FL(c, 0x11c) * DAT_00592abe);
        v[0] = FL(c, 0x104) * cs;
        v[2] = FL(c, 0x10c) * sn;
        v[1] = FL(c, 0x108) + sn;
        car = CP(c, 4);
        mat_vec((float *)(car + 0x34), v, o);
        pos[0] = FL(car, 8);
        pos[1] = FL(car, 0xc);
        pos[2] = FL(car, 0x10);
        set_pos_car_plus(c, pos, o);
    }
}

/* mode 0x18: orbit with the angle from car +0x470, mirrored by a car flag */
/* 0x43f630 */
void camera_update_mode24_orbit(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float v[3], o[3];
    CC_F32 float sign, cs, sn;

    if (car[6] == 0) {
        camera_update_mount_view(cam);
        return;
    }
    FL(c, 0x11c) = (float)CI(car, 0x470) * DAT_00592ac2 + DAT_00592ac6;
    if ((car[0xf8] & 1) != 0)
        sign = 1.0f;
    else
        sign = -1.0f;
    cs = cc_cos(FL(c, 0x11c) * DAT_00592aca);
    sn = cc_sin(FL(c, 0x11c) * DAT_00592aca);
    v[0] = cs * sign * FL(c, 0x104);
    v[2] = FL(c, 0x10c) * sn;
    v[1] = FL(c, 0x108);
    car = CP(c, 4);
    mat_vec((float *)(car + 0x34), v, o);
    FL(c, 0x14) = FL(car, 8) + o[0];
    FL(c, 0x18) = FL(car, 0xc) + o[1];
    FL(c, 0x1c) = FL(car, 0x10) + o[2];
    memcpy(c + 0x20, o, 12);
}

/* turn the camera matrix into a quaternion and slerp it with the stored one (+0x128) */
/* 0x43f790 */
void camera_smooth_orientation(void *cam)
{
    char *c = (char *)cam;
    float q[4], r[4];
    CC_F32 float t;

    quat_from_mat3((float *)(c + 0x2c), q);
    if (CI(c, 0x138) == 0) {
        memcpy(c + 0x128, q, 16);
        CI(c, 0x138) = 1;
    } else {
        t = FL(c, 0x13c);
        if (g_playback_mode == 2 && g_playback_mode > g_playback_speed) {
            CI(c, 0x138) = 0;
        } else {
            quat_slerp((float *)(c + 0x128), q, t, r);
            memcpy(c + 0x128, r, 16);
            quat_to_mat3(r, (float *)(c + 0x2c));
        }
    }
}

/* picks track node (sector + 15, rounded to a multiple of 30) and returns a point beside the road
   (left or right edge) lifted by the node's up vector; returns the node index */
/* 0x43f860 */
int camera_get_trackcam_pos(int *sector, float *out, int side)
{
    int count = g_track_node_count;
    int i = *sector + 15;
    int m, x;
    char *n;
    float p[3];

    if (i >= count)
        i -= count;
    m = (-i) % 30;
    if (m >= 0) {
        x = m + i;
        if (x >= count)
            x -= count;
    } else {
        x = m + i;
        if (x < 0)
            x += count;
    }
    i = x;
    n = (char *)g_track_nodes + i * 0x54;
    memcpy(p, n, 12);
    if (side != 0) {
        p[0] = CI(n, 0x48) * FL(n, 0x3c) * FL(n, 0x24) + p[0];
        p[1] = CI(n, 0x48) * FL(n, 0x3c) * FL(n, 0x28) + p[1];
        p[2] = CI(n, 0x48) * FL(n, 0x3c) * FL(n, 0x2c) + p[2];
    } else {
        p[0] = p[0] - CI(n, 0x44) * FL(n, 0x38) * FL(n, 0x24);
        p[1] = p[1] - CI(n, 0x44) * FL(n, 0x38) * FL(n, 0x28);
        p[2] = p[2] - CI(n, 0x44) * FL(n, 0x38) * FL(n, 0x2c);
    }
    p[0] = FL(n, 0xc) * DAT_00592ace + p[0];
    p[1] = FL(n, 0x10) * DAT_00592ace + p[1];
    p[2] = DAT_00592ace * FL(n, 0x14) + p[2];
    memcpy(out, p, 12);
    g_track_node_count = count;
    return i;
}

/* mode 8: trackside camera */
/* 0x43fb50 */
void camera_update_trackside(int *cam)
{
    char *c = (char *)cam;
    int *sector = (int *)(CP(c, 4) + 0xf8);
    float pos[3];
    int side, node, cnt;

    if (replay_camera_hold_expired(CI(c, 0xc)) != 0 && CP(c, 4)[6] != 0
        && (camera_bits_gap_check(node_lane_mask(CI(c, 0x78))) != 0
            || camera_bits_gap_check(node_lane_mask(*sector)) != 0)) {
        CI(c, 0x144) = CI(CP(c, 4), 0x5c4) < 7;
    }
    side = CI(c, 0x144);
    node = camera_get_trackcam_pos(sector, pos, side);
    if (FL(c, 0x14) != pos[0] || FL(c, 0x18) != pos[1] || FL(c, 0x1c) != pos[2]) {
        cnt = DAT_00661960 + 1;
        CI(c, 0x138) = 0;
        DAT_00661960 = cnt;
        if (cnt < 3) {
            CI(c, 0x140) = 1;
        } else {
            CI(c, 0x140) = 0;
            CI(c, 0x54) = 0;
            DAT_00661960 = 0;
        }
        replay_next_camera(CI(c, 0xc));
    }
    camera_set_pos_and_zoom(c, pos, FL(c, 0x124));
    CI(c, 0xc8) = node;
    camera_build_look_at((int *)c, (float *)(c + 0x14));
    camera_smooth_orientation(c);
}

/* mode 0x12: pose from the track cam table record that contains the car's sector */
/* 0x43fd10 */
void camera_update_track_cam_table(int *cam)
{
    char *c = (char *)cam;
    int i = camera_find_track_cam_index(CI(c, 0xc));
    char *r;

    if (i == -1) {
        camera_set_mode(CI(c, 0xc), 8);
        camera_update_mode(8, CI(c, 0xc));
        return;
    }
    r = TCAM(i);
    CI(c, 0xc8) = CI(r, 0x3c);
    CI(c, 0x14) = CI(r, 4);
    CI(c, 0x18) = CI(r, 8);
    CI(c, 0x1c) = CI(r, 0xc);
    switch (CI(r, 0)) {
    case 1:
        CI(c, 0xe4) = 1;
        CP(c, 8) = CP(c, 4);
        memcpy(c + 0x2c, (&g_identity3), 36);
        camera_build_look_at((int *)c, (float *)(c + 0x14));
        CI(c, 0x54) = CI(r, 0x34);
        return;
    case 2:
        CI(c, 0xe4) = 0;
        memcpy(c + 0x2c, r + 0x10, 36);
        CI(c, 0x54) = CI(r, 0x34);
        camera_set_pos_and_zoom(c, (float *)(c + 0x14), 6.0f);
        return;
    case 3:
        CI(c, 0xe4) = 1;
        CP(c, 8) = CP(c, 4);
        memcpy(c + 0x2c, (&g_identity3), 36);
        camera_build_look_at((int *)c, (float *)(c + 0x14));
        camera_set_pos_and_zoom(c, (float *)(c + 0x14), 6.0f);
        return;
    case 4:
        camera_set_mode(CI(c, 0xc), 9);
        camera_update_mode(9, CI(c, 0xc));
        return;
    case 5:
        camera_set_mode(CI(c, 0xc), 2);
        camera_update_mode(2, CI(c, 0xc));
        return;
    case 6:
        camera_set_mode(CI(c, 0xc), 7);
        camera_update_mode(7, CI(c, 0xc));
        return;
    case 7:
        camera_set_mode(CI(c, 0xc), 10);
        camera_update_mode(10, CI(c, 0xc));
        return;
    case 8:
        camera_set_mode(CI(c, 0xc), 0xc);
        camera_update_mode(0xc, CI(c, 0xc));
        return;
    case 9:
        camera_set_mode(CI(c, 0xc), 0xd);
        camera_update_mode(0xd, CI(c, 0xc));
        return;
    case 10:
        camera_set_mode(CI(c, 0xc), 0xe);
        camera_update_mode(0xe, CI(c, 0xc));
        return;
    default:
        CI(c, 0xe4) = 0;
        memcpy(c + 0x2c, r + 0x10, 36);
        CI(c, 0x54) = CI(r, 0x34);
        return;
    }
}

/* mode 0x10: animation driven camera (anim_start / anim_update_instance) */
/* 0x440030 */
void camera_update_anim_a(void *cam)
{
    char *c = (char *)cam;
    char *car;
    float pos[3], mat[9], mat2[9], rot[3], v[3], cp[3];
    CC_F32 float len;

    if (CI(c, 0x148) == 0) {
        CI(c, 0x150) = anim_start_i(CI(c, 0x14c));
        if (CI(c, 0x150) == -1) {
            anim_leave(c);
            return;
        }
        CI(c, 0x148) = 1;
    }
    if (CI(c, 0x150) == -1)
        CI(c, 0x150) = anim_start_i(CI(c, 0x14c));
    if (CI(c, 0x150) == -1)
        return;
    anim_update_instance(CI(c, 0x150), pos, mat);
    if (anim_instance_is_active(CI(c, 0x150)) == 0) {
        anim_stop(CI(c, 0x150));
        CI(c, 0x150) = -1;
        anim_leave(c);
        return;
    }
    car = CP(c, 4);
    if (CI(c, 0x14c) == 5 || CI(c, 0x14c) == 4) {
        mat3_mul(mat, (float *)(car + 0xa4), mat2);
        mat_vec((float *)(car + 0xa4), pos, rot);
        memcpy(v, rot, 12);
        len = vmath_vec3_normalize(v);
        if (1.0 + FL(car, 0x9c) > len) {
            v[0] = v[0] * (1.0 + FL(car, 0x9c));
            v[1] = v[1] * (1.0 + FL(car, 0x9c));
            v[2] = v[2] * (1.0 + FL(car, 0x9c));
            memcpy(rot, v, 12);
        }
    } else {
        memcpy(mat2, mat, 36);
        memcpy(rot, pos, 12);
    }
    cp[0] = FL(car, 8);
    cp[1] = FL(car, 0xc);
    cp[2] = FL(car, 0x10);
    set_pos_car_plus(c, cp, rot);
    memcpy(c + 0x20, rot, 12);
    memcpy(c + 0x2c, mat2, 36);
}

/* mode 0x11: key-frame camera (crash cam); when the animation ends pick the next car */
/* 0x440300 */
void camera_update_anim_b(void *cam)
{
    char *c = (char *)cam;
    float pos[3], mat[9];
    int ipos[3], imat[9];
    int i, k;
    char *car;

    CI(c, 0x54) = 0x3f99999a;
    if (CI(c, 0x150) != -1) {
        anim_update_instance(CI(c, 0x150), pos, mat);
        if (anim_instance_is_active(CI(c, 0x150)) == 0) {
            anim_stop(CI(c, 0x150));
            k = g_conntype;
            CI(c, 0x150) = -1;
            if (k > 1) {
                for (i = 0; i < g_ai_car_limit; i++) {
                    car = (char *)g_car_ptrs_all[i];
                    if (((car[0x1f8] & 4) == 0 || g_conntype < 2 || (&g_net_pending)[CI(car, 0x1e8)] == 0)
                        && CI(car, 0x2ac) == 0 && (car[0x1f8] & 0x80) == 0 && (car[0x1f8] & 1) != 0)
                        break;
                }
                if (i >= g_ai_car_limit)
                    return;
                (&g_local_slot2)[0] = i;
                camera_set_target_car(0, i);
                if (g_sim_minimap_sv != 0)
                    return;
                minimap_save_and_show_full();
                g_sim_minimap_sv = 1;
                return;
            }
            goto keyframe;
        }
        goto place;
    }
keyframe:
    anim_get_key_transform_inst(CI(c, 0x14c), 2, 1, ipos, imat);
    pos[0] = ipos[0] * DAT_00592ad2;
    pos[1] = ipos[1] * DAT_00592ad2;
    pos[2] = ipos[2] * DAT_00592ad2;
    for (i = 0; i < 9; i++)
        mat[i] = imat[i] * DAT_00592ad2;
place:
    car = CP(c, 4);
    FL(c, 0x14) = FL(car, 8) + pos[0];
    FL(c, 0x18) = FL(car, 0xc) + pos[1];
    FL(c, 0x1c) = FL(car, 0x10) + pos[2];
    memcpy(c + 0x2c, mat, 36);
}

/* mode 10: offset in the car frame; crash recovery like mode 7; looking back flips the sign */
/* 0x440550 */
void camera_update_mode10(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float pos[3], o[3], v[3];

    pos[0] = FL(car, 8);
    pos[1] = FL(car, 0xc);
    pos[2] = FL(car, 0x10);
    if (car[6] != 0 && CI(car, 0x80) < 0x3f34fdf4) {
        if (CI(c, 0xe8) == 0) {
            CI(c, 0xd8) = CI(car, 0xa08) > 0;
            FL(c, 0x20) = FL(c, 0x14) - pos[0];
            FL(c, 0x24) = FL(c, 0x18) - pos[1];
            FL(c, 0x28) = FL(c, 0x1c) - pos[2];
        }
        CI(c, 0xe8) = 0x40;
    }
    if ((&g_look_dir)[CI(c, 0xc)] == 1)
        *(unsigned int *)(c + 0xf4) ^= 0x80000000u;
    car = CP(c, 4);
    memcpy(v, c + 0xec, 12);
    mat_vec((float *)(car + 0x34), v, o);
    set_pos_car_plus(c, pos, o);
}

/* modes 0xb and 0xd: car position + (+0xec,+0xf0,+0xf4) in the car frame */
/* 0x4406c0 */
void camera_update_car_offset(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float o[3], pos[3];

    mat_vec((float *)(car + 0x34), (float *)(c + 0xec), o);
    pos[0] = FL(car, 8);
    pos[1] = FL(car, 0xc);
    pos[2] = FL(car, 0x10);
    set_pos_car_plus(c, pos, o);
}

/* mode 0xc: default offset clamped to the car's extents, then car_offset */
/* 0x440770 */
void camera_update_clamped_offset(void *cam)
{
    char *c = (char *)cam;
    char *car;
    CC_F32 float t;

    CI(c, 0xec) = 0xc0200000;
    CI(c, 0xf0) = 0x3fa978d5;
    CI(c, 0xf4) = 0xc0200000;
    car = CP(c, 4);
    t = -FL(car, 0x90) + DAT_00592ad6;
    if (!(FL(c, 0xec) >= -FL(car, 0x90) + DAT_00592ad6))
        FL(c, 0xec) = t;
    t = FL(car, 0x94) + DAT_00592ad6;
    if (FL(c, 0xf0) > FL(car, 0x94) + DAT_00592ad6)
        FL(c, 0xf0) = t;
    t = -FL(car, 0x98) + DAT_00592ad6;
    if (!(FL(c, 0xf4) >= -FL(car, 0x98) + DAT_00592ad6))
        FL(c, 0xec) = t;
    else
        FL(c, 0xec) = FL(c, 0xf4);
    camera_update_car_offset(cam);
}

/* cam position = pos; zoom = distance(target car, pos) * k + base; every 5th call formats a debug
   string that nobody reads */
/* 0x440840 */
void camera_set_pos_dist_zoom(void *cam, float *pos, float base, float k)
{
    char *c = (char *)cam;
    char buf[256];
    CC_F32 float d;

    FL(c, 0x14) = pos[0];
    FL(c, 0x18) = pos[1];
    FL(c, 0x1c) = pos[2];
    d = vmath_vec3_distance((float *)(CP(c, 8) + 8), pos);
    DAT_00661964 = DAT_00661964 + 1;
    FL(c, 0x54) = d * k + base;
    if (DAT_00661964 == 5) {
        sprintf(buf, &DAT_00592ada, (double)d, (double)FL(c, 0x54));
        DAT_00661964 = 0;
    }
}

/* mode 0xe: like the trackside camera but with a distance based zoom */
/* 0x4408d0 */
void camera_update_trackside_b(int *cam)
{
    char *c = (char *)cam;
    int *sector = (int *)(CP(c, 4) + 0xf8);
    float pos[3];
    int side, node;

    if (replay_camera_hold_expired(CI(c, 0xc)) != 0
        && (camera_bits_gap_check(node_lane_mask(CI(c, 0x78))) != 0
            || camera_bits_gap_check(node_lane_mask(*sector)) != 0)) {
        CI(c, 0x144) = 6 < CI(CP(c, 4), 0x5c4);
    }
    side = CI(c, 0x144);
    node = camera_get_trackcam_pos(sector, pos, side);
    if (FL(c, 0x14) != pos[0] || FL(c, 0x18) != pos[1] || FL(c, 0x1c) != pos[2])
        replay_next_camera(CI(c, 0xc));
    camera_set_pos_dist_zoom(c, pos, FL(c, 0x158), FL(c, 0x15c));
    CI(c, 0xc8) = node;
    camera_build_look_at((int *)c, (float *)(c + 0x14));
    camera_smooth_orientation(c);
}

/* weighted average of five speed-file points (idx-4, idx-2, idx, idx+2, idx+4) */
/* 0x440a10 */
Vec3f camera_sample_track_path(int idx)
{
    Vec3f p0, p1, p2, p3, p4, r;
    int n = g_track_node_count;
    int i;

    i = idx - 4;
    if (idx - 4 < 0)
        i += n;
    p0 = aitrack_vec_to_speedfile_point(i, 0);
    i = idx - 2;
    if (idx - 2 < 0)
        i += n;
    p1 = aitrack_vec_to_speedfile_point(i, 0);
    p2 = aitrack_vec_to_speedfile_point(idx, 0);
    i = idx + 2;
    if (idx + 2 >= n)
        i -= n;
    p3 = aitrack_vec_to_speedfile_point(i, 0);
    i = idx + 4;
    if (idx + 4 >= n)
        i -= n;
    p4 = aitrack_vec_to_speedfile_point(i, 0);
    r.x = (p0.x * DAT_00592ae2 + p4.x * DAT_00592ae2) * DAT_00592ae6
        + (p1.x * DAT_00592ae2 + p3.x * DAT_00592ae2) * DAT_00592ae6 + p2.x * DAT_00592ae6;
    r.y = (p0.y * DAT_00592ae2 + p4.y * DAT_00592ae2) * DAT_00592ae6
        + (p1.y * DAT_00592ae2 + p3.y * DAT_00592ae2) * DAT_00592ae6 + p2.y * DAT_00592ae6;
    r.z = (p0.z * DAT_00592ae2 + p4.z * DAT_00592ae2) * DAT_00592ae6
        + (p1.z * DAT_00592ae2 + p3.z * DAT_00592ae2) * DAT_00592ae6 + p2.z * DAT_00592ae6;
    return r;
}

/* mode 9: fly-by along the track between speed-file points */
/* 0x440b50 */
void camera_update_track_flyby(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    float *tf;
    int *ti;
    int dir, move, v, seg, n, k;
    CC_F32 float f1;
    float f2;
    Vec3f pa, pb;
    CC_F32 float st[3];
    CC_F32 float dist, m, t;

    if (car[6] == 0) {
        camera_update_mount_view(cam);
        return;
    }
    if (g_reverse_dir != 0) {
        tf = &DAT_005b0480;
        ti = &DAT_005b04c0;
        dir = -1;
    } else {
        tf = &DAT_005b0460;
        ti = &DAT_005b04a0;
        dir = 1;
    }
    move = 0;
    v = CI(c, 0xc);
    if (g_sim_audio_off == 0)
        (&g_fly_cnt)[v]++;
    if ((&g_fly_cnt)[v] == ti[(&g_fly_seg)[v]]) {
        (&g_fly_cnt)[v] = 0;
        (&g_fly_node)[CI(c, 0xc)] = wrap_idx((&g_fly_node)[CI(c, 0xc)], dir);
        f1 = FL(car, 0x820);
        n = CI(car, 0xf8) - (&g_fly_node)[CI(c, 0xc)];
        f2 = f1 - tf[(&g_fly_seg)[CI(c, 0xc)]];
        if (n > 7 || (n > 4 && *(int *)&f2 < 0x40a00000 && 0.0f < f2)) {
            move = 1;
        } else if (n < -6 || (n < -4 && f2 > DAT_00592aea && f2 < 0.0f)) {
            move = -1;
        }
        if (move != 0) {
            seg = 0;
            do {
                if (f1 <= tf[seg])
                    break;
                seg++;
            } while (seg != 7);
            (&g_fly_seg)[CI(c, 0xc)] = seg;
            f2 = f1 - tf[(&g_fly_seg)[CI(c, 0xc)]];
            if (replay_camera_hold_expired(CI(c, 0xc)) != 0) {
                if (move == 1) {
                    if (*(int *)&f2 < 0x40400000)
                        k = 3;
                    else if (*(int *)&f2 < 0x41700000)
                        k = 5;
                    else
                        k = 7;
                    n = CI(car, 0xf8) + k;
                    if (n >= g_track_node_count)
                        n -= g_track_node_count;
                } else {
                    if (f2 > DAT_00592aee)
                        k = 3;
                    else
                        k = 5;
                    n = CI(car, 0xf8) - k;
                    if (n < 0)
                        n += g_track_node_count;
                }
                (&g_fly_node)[CI(c, 0xc)] = n;
                replay_start_camera_hold(CI(c, 0xc), 9);
            }
        }
    }
    if (replay_camera_hold_expired(CI(c, 0xc)) != 0) {
        if (move != 0 || camera_bits_gap_check(node_lane_mask(CI(c, 0x78))) != 0
            || camera_bits_gap_check(node_lane_mask(CI(car, 0xf8))) != 0) {
            replay_next_camera(CI(c, 0xc));
            return;
        }
    }
    n = wrap_idx((&g_fly_node)[CI(c, 0xc)], dir);
    pa = camera_sample_track_path(n);
    pb = camera_sample_track_path((&g_fly_node)[CI(c, 0xc)]);
    st[0] = (pa.x - pb.x) / ti[(&g_fly_seg)[CI(c, 0xc)]];
    st[1] = (pa.y - pb.y) / ti[(&g_fly_seg)[CI(c, 0xc)]];
    st[2] = (pa.z - pb.z) / ti[(&g_fly_seg)[CI(c, 0xc)]];
    FL(c, 0x14) = (&g_fly_cnt)[CI(c, 0xc)] * st[0] + pb.x;
    FL(c, 0x18) = (&g_fly_cnt)[CI(c, 0xc)] * st[1] + pb.y;
    FL(c, 0x1c) = (&g_fly_cnt)[CI(c, 0xc)] * st[2] + pb.z;
    dist = cc_sqrt((FL(CP(c, 4), 0x10) - FL(c, 0x1c)) * (FL(CP(c, 4), 0x10) - FL(c, 0x1c))
                + (FL(CP(c, 4), 8) - FL(c, 0x14)) * (FL(CP(c, 4), 8) - FL(c, 0x14)));
    if (dist * DAT_00592af2 > DAT_00592af6)
        m = 3.5f;
    else
        m = dist * DAT_00592af2;
    t = DAT_00592afa - m;
    FL(c, 0x18) = FL(c, 0x18) + t;
}

/* mode 0x14: nothing, returns its argument */
/* 0x4410a0 */
void *camera_update_nop_id(void *cam)
{
    return cam;
}

/* mode 0x13: blend towards the target mode (+0x170), switch when the progress passes 1.0 */
/* 0x4410c0 */
void camera_update_transition(void *cam)
{
    char *c = (char *)cam;

    if (CI(c, 0x16c) != 0 && CI(c, 0x170) != 0) {
        if (CI(c, 0x164) > 0x3f800000) {
            camera_set_mode(CI(c, 0xc), CI(c, 0x170));
            camera_update_mode(CI(c, 0x170), CI(c, 0xc));
            CI(c, 0x164) = 0;
            return;
        }
        camera_update_mode(CI(c, 0x170), CI(c, 0xc));
        FL(c, 0x164) = FL(c, 0x168) + FL(c, 0x164);
    }
}

/* if the active mode is 0x13 (transition), switch to its target mode now */
/* 0x441170 */
void camera_end_transition(int viewer)
{
    int mode;

    if ((((char * *)&g_cam_active))[viewer] != 0 && CI((((char * *)&g_cam_active))[viewer], 0) == 0x13) {
        camera_set_mode(viewer, CI((&g_cam_e88)[viewer], 0x170));
        if ((((char * *)&g_cam_active))[viewer] == 0)
            mode = 0;
        else
            mode = CI((((char * *)&g_cam_active))[viewer], 0);
        camera_update_mode(mode, viewer);
    }
}

/* counts frames in which both the car and the camera resolve to a track node */
/* 0x4411e0 */
void camera_count_sector_hits(void *cam, int viewer)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);

    if (car != 0) {
        if (bworldsm_node_side_test_obj((float *)(car + 8), CI(car, 0xf8), (TrackPos *)(car + 0xf8)) != 0
            && bworldsm_node_side_test_obj((float *)(c + 0x14), CI(c, 0x78), (TrackPos *)(c + 0x78)) != 0) {
            (&g_cam_busy)[viewer * 2 + 1] = (&g_cam_busy)[viewer * 2 + 1] + 1;
            return;
        }
        (&g_cam_busy)[viewer * 2 + 1] = 0;
    }
}

/* camera shake: x/y/z rotation matrices from car state multiplied into the camera matrix */
/* 0x441250 */
void camera_apply_shake(void *cam)
{
    char *c = (char *)cam;
    char *car = CP(c, 4);
    CC_F32 float x = 0.0f, y = 0.0f, z = 0.0f;
    float m1[9], m2[9], m3[9], m4[9];

    if (car[6] != 0) {
        if (CI(c, 0xe0) == 1) {
            x = FL(car, 0x974);
            z = FL(car, 0x978);
            y = FL(car, 0x444) * DAT_00592b02;
            if (!(y >= DAT_00592b0e))
                y = DAT_00592b0e;
            else if (y > DAT_00592b0a)
                y = DAT_00592b0a;
        } else {
            x = FL(car, 0x974);
            z = FL(car, 0x978) * DAT_00592b12;
        }
        if (CI(car, 0x4f4) > 0x42700000)
            z = z * DAT_00592b12;
        mat3_make_rot_x_54c7d0(m1, x + FL(c, 0x50));
        mat3_make_rot_y_54c830(m2, y);
        mat3_make_rot_z_54c890(m3, z);
        mat3_mul(m1, m3, m4);
        mat3_mul(m4, m2, m4);
        mat3_mul(m4, (float *)(c + 0x2c), (float *)(c + 0x2c));
    }
}

/* override modes 0x19..0x1f (when DAT_007c4d30 & 0x20 for most of them) */
/* 0x4413c0 */
int camera_update_special_view(int a, int viewer)
{
    int id;
    char *cam;

    if ((((char * *)&g_cam_obj_a))[viewer] != 0)
        id = CI((((char * *)&g_cam_obj_a))[viewer], 0);
    else
        id = 0;
    if (id == 0)
        return 0;
    cam = (((char * *)&g_cam_objs))[id * 2 + viewer];
    if (cam == 0)
        return 0;
    if (((*(unsigned int *)&g_flags_d30) & 0x20) != 0) {
        switch (id) {
        case 0x19:
            if ((*(char * *)&g_heli_cars) != 0 && CP((*(char * *)&g_heli_cars), 0x29c) != 0)
                camera_update_follow_special(cam);
            else
                camera_update_special_offset(cam);
            break;
        case 0x1b:
        case 0x1c:
        case 0x1d:
            camera_update_special_offset(cam);
            break;
        case 0x1a:
            camera_update_mount_view(cam);
            break;
        case 0x1e:
            camera_update_mode7_orbit(cam);
            break;
        case 0x1f:
            camera_update_follow_special(cam);
            break;
        }
    } else if (id == 0x1f) {
        camera_update_follow_special(cam);
    }
    return a;
}

/* dispatcher: run the update of camera mode `mode` for the viewer, then the shake */
/* 0x4414e0 */
void camera_update_mode(int mode, int viewer)
{
    int *cam = (int *)(((char * *)&g_cam_objs))[mode * 2 + viewer];
    char *base;

    if (cam != 0) {
        if (mode == 8)
            base = (&g_cam_ec8)[viewer];
        else
            base = (&g_cam_e30)[viewer];
        CI(base, 0x138) = 0;
        if (CP(cam, 4) != 0 && CP(cam, 4)[6] == 0) {
            camera_update_special_view(mode, viewer);
            return;
        }
        camera_count_sector_hits(cam, viewer);
        switch (mode) {
        case 1:
            camera_update_mode1(cam);
            break;
        case 2:
            camera_update_mount_view(cam);
            break;
        case 3:
        case 5:
            camera_update_chase_a(cam);
            break;
        case 4:
        case 6:
            camera_update_chase_b(cam);
            break;
        case 7:
            camera_update_mode7_orbit(cam);
            break;
        case 8:
            camera_update_trackside(cam);
            break;
        case 9:
            camera_update_track_flyby(cam);
            break;
        case 10:
            camera_update_mode10(cam);
            break;
        case 0xb:
        case 0xd:
            camera_update_car_offset(cam);
            break;
        case 0xc:
            camera_update_clamped_offset(cam);
            break;
        case 0xe:
            camera_update_trackside_b(cam);
            break;
        case 0x10:
            camera_update_anim_a(cam);
            break;
        case 0x11:
            camera_update_anim_b(cam);
            break;
        case 0x12:
            camera_update_track_cam_table(cam);
            break;
        case 0x13:
            camera_update_transition(cam);
            break;
        case 0x14:
            camera_update_nop_id(cam);
            break;
        case 0x15:
            camera_update_orbit_timer(cam);
            break;
        case 0x17:
            camera_update_mode23_orbit(cam);
            break;
        case 0x18:
            camera_update_mode24_orbit(cam);
            break;
        }
        if (cam[0x38] != 0)
            camera_apply_shake(cam);
    }
}

/* sets the look direction of the viewer (0 fwd, 1 back, 2 right, 3 left) from the input flags */
/* 0x441670 */
void camera_update_look_direction(int viewer)
{
    char *rec;
    unsigned int id;
    int old;
    int full = 0;

    if ((((char * *)&g_cam_obj_a))[viewer] != 0)
        rec = (((char * *)&g_cam_obj_a))[viewer];
    else
        rec = (((char * *)&g_cam_active))[viewer];
    old = (&g_look_dir)[viewer];
    id = *(unsigned int *)rec;
    if ((id >= 1 && id <= 6) || id == 0x16 || id == 0x1a || id == 0x1d) {
        full = 1;
    } else if (id == 10) {
        (&g_look_dir)[viewer] = 0;
        if ((&g_in_a0)[viewer] != 0 && (&g_in_b0)[viewer] == 0 && (&g_in_a8)[viewer] == 0)
            (&g_look_dir)[viewer] = 1;
        goto done;
    } else if (id == 0x13) {
        goto done;
    }
    if (full) {
        (&g_look_dir)[viewer] = 0;
        if ((&g_in_a0)[viewer] != 0 && (&g_in_b0)[viewer] == 0 && (&g_in_a8)[viewer] == 0)
            (&g_look_dir)[viewer] = 1;
        if ((&g_in_a0)[viewer] == 0 && (&g_in_b0)[viewer] == 0 && (&g_in_a8)[viewer] != 0)
            (&g_look_dir)[viewer] = 2;
        if ((&g_in_a0)[viewer] == 0 && (&g_in_b0)[viewer] != 0 && (&g_in_a8)[viewer] == 0)
            (&g_look_dir)[viewer] = 3;
    } else {
        (&g_look_dir)[viewer] = 0;
    }
done:
    if ((&g_look_dir)[viewer] != old)
        (&g_cam_dirty)[viewer] = 1;
}

/* picks the override mode (0x1f, 0x17, 0x18, 7, 0x15 or none) from the car state */
/* 0x441840 */
void camera_update_auto_override(int viewer)
{
    char *rec, *car;
    int id, newm, m;

    if ((((char * *)&g_cam_obj_a))[viewer] != 0)
        rec = (((char * *)&g_cam_obj_a))[viewer];
    else
        rec = (((char * *)&g_cam_active))[viewer];
    car = CP(rec, 4);
    newm = 0;
    if ((((char * *)&g_cam_obj_a))[viewer] != 0)
        id = CI((((char * *)&g_cam_obj_a))[viewer], 0);
    else
        id = 0;
    if (car[6] == 0) {
        camera_end_transition(viewer);
        if (id == 0x1f) {
            if (g_nav_enable_a == 0)
                newm = id;
            else
                newm = 0x17;
        } else {
            newm = 0;
        }
    } else if (g_nav_enable_a != 0) {
        camera_end_transition(viewer);
        newm = 0x17;
    } else if (CARP(car, 0xa14) != 0) {
        camera_end_transition(viewer);
        newm = 0x15;
        if ((((char * *)&g_cam_obj_a))[viewer] != 0)
            rec = (((char * *)&g_cam_obj_a))[viewer];
        else
            rec = (((char * *)&g_cam_active))[viewer];
        CP((&g_cam_e98)[viewer], 4) = CP(rec, 4);
    } else if (CI(car, 0xa0c) != 0) {
        camera_end_transition(viewer);
        newm = 7;
    } else if (CI(car, 0x470) != 0 && g_local_slot + viewer == (&g_local_slot2)[viewer]) {
        camera_end_transition(viewer);
        newm = 0x18;
    }
    camera_set_override_mode(viewer, newm);
    if (id == 0x18 && newm == 0) {
        if ((((char * *)&g_cam_active))[viewer] != 0)
            m = CI((((char * *)&g_cam_active))[viewer], 0);
        else
            m = 0;
        camera_set_mode(viewer, 0x18);
        camera_begin_transition(m, viewer);
    }
}

/* per frame: for each viewer start the crash animation when needed, update the look direction,
   the override mode and the camera of the active mode */
/* 0x441a00 */
void camera_update_all(void)
{
    int last = g_conntype == 1;
    int v, id, anim_flag;
    char *rec, *car, *cam;

    for (v = 0; v <= last; v++) {
        anim_flag = 0;
        car = CP((((char * *)&g_cam_active))[v], 4);
        if ((((char * *)&g_cam_active))[v] == 0)
            id = 0;
        else
            id = CI((((char * *)&g_cam_active))[v], 0);
        if (id == 0x10 || id == 0x11)
            anim_flag = CI((((char * *)&g_cam_active))[v], 0x154);
        if (car[6] != 0 && anim_flag == 0
            && (((car[0x1f8] & 1) != 0 && CI(car, 0x2ac) == 3) || car[0x46f] != 0)) {
            camera_begin_transition(0x11, v);
            cam = (((char * *)&g_cam_active))[v];
            CI(cam, 0x154) = 1;
            if (CI(cam, 0x150) != -1) {
                anim_stop(CI(cam, 0x150));
                CI(cam, 0x150) = -1;
            }
            if (g_reverse_dir != 0) {
                CI(cam, 0x14c) = 6;
                id = 6;
            } else {
                CI(cam, 0x14c) = 1;
                id = 1;
            }
            CI(cam, 0x150) = anim_start_i(id);
        }
        camera_update_look_direction(v);
        camera_update_auto_override(v);
        if ((((char * *)&g_cam_obj_a))[v] == 0) {
            if ((((char * *)&g_cam_active))[v] == 0)
                id = 0;
            else
                id = CI((((char * *)&g_cam_active))[v], 0);
        } else if ((((char * *)&g_cam_obj_a))[v] == 0) {
            id = 0;
        } else {
            id = CI((((char * *)&g_cam_obj_a))[v], 0);
        }
        camera_update_mode(id, v);
        if ((((char * *)&g_cam_obj_a))[v] == 0)
            rec = (((char * *)&g_cam_active))[v];
        else
            rec = (((char * *)&g_cam_obj_a))[v];
        camera_update_track_position(rec, (float *)(rec + 0x14));
    }
}
