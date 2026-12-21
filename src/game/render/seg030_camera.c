/* seg030: camera views, hooks and per-viewer camera state (camera_*). */
#include "nfs4.h"
#include <math.h>
#include <string.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* raw field access on the camera / mode objects (layouts not fully known) */
#define W(p, off)   (*(unsigned int *)((char *)(p) + (off)))
#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define F32(p, off) (*(float *)((char *)(p) + (off)))
#define B(p, off)   (*(unsigned char *)((char *)(p) + (off)))


#define g_view_slot(v)  (*(int * *)PSLOT_DATA((char *)NFS4_BLK(g_cam_active) + (v) * 4))   /* per viewer: current camera object */
#define g_view_alt(v)   (*(int * *)PSLOT_DATA((char *)NFS4_BLK(g_cam_obj_a) + (v) * 4))   /* per viewer: override camera object */
#define g_mode_obj(m, v) (*(int * *)PSLOT_DATA((char *)NFS4_BLK(g_cam_objs) + (v) * 4 + (m) * 8))  /* [mode][viewer] camera objects */
#define g_viewer_state(v) (*(char * *)PSLOT_DATA((char *)NFS4_BLK(g_cam_e88) + (v) * 4))
#define g_dirty(v)      (*(int *)((char *)&g_cam_dirty + (v) * 4))
#define g_view_cache(v) (((char *)((char *)&DAT_0066183c + (v) * 0x60)))
#define g_track_node(n) ((char *)g_track_nodes + (n) * 0x54)

/* pointer slots of a camera object (layout slots, symbols/ptr64/slots.tsv). The camera objects live in the data
   block (800 bytes per mode at 0x65a9f0, two viewers of 400), so their pointers, those of the TrackPos at +0x78
   included, are in the mirror of the block (spec R09b): PSLOT_DATA, and PFIELD / PCOPY find the mirror by themselves */
#define OCAR(o)  (*(Car **)PSLOT_DATA((char *)(o) + 4))   /* the car the camera follows */
#define OCAR2(o) (*(Car **)PSLOT_DATA((char *)(o) + 8))   /* the secondary car */
#define OTP(o)   ((TrackPos *)((char *)(o) + 0x78)) /* the camera's track position */
#define HELI0    (*(Car **)&g_heli_cars)            /* first helicopter (int slot of the data block) */

/* current camera object of a viewer: override if set, else the normal one */
static int *view_sel(int v)
{
    return g_view_alt(v) ? g_view_alt(v) : g_view_slot(v);
}

/* mode (+0) of the current camera object, 0 if none */
static int view_kind(int v)
{
    if (g_view_alt(v))
        return *g_view_alt(v);
    return g_view_slot(v) ? *g_view_slot(v) : 0;
}

/* camera object whose pose is in use: for transition objects (kind 0x13) the one of the mode being left */
static int *view_active_obj(int v)
{
    if (view_kind(v) == 0x13)
        return g_mode_obj(I32(g_viewer_state(v), 0x170), v);
    return view_sel(v);
}

/* surface kind (&0x1f) of the track cell under camera cam: 1 when off any quad */
static unsigned int cam_surface_kind(void *cam)
{
    unsigned int kind;

    if (PFIELD(TrackPos, OTP(cam), quad_ptr) == 0 || PFIELD(TrackPos, OTP(cam), quad_ptr) == 0)
        kind = 1;
    else
        kind = PFIELD(TrackPos, OTP(cam), cell_ptr)[8];
    return kind & 0x1f;
}

/* 0x43a600 */
void camera_stub_nop_a(void)
{
}

/* 0x43a610 */
void camera_stub_nop_b(void)
{
}

/* viewer redraw callback (kind 0): fetch the view matrix/pos and apply it */
/* 0x43a620 */
void camera_view_pre_callback(int *view)
{
    camera_get_view(view[1], (float *)(view + 2), view[0]);
    camview_apply_camera_view(view);
}

/* viewer redraw callback (kind 2): restore the cached pose of a mode-8 camera */
/* 0x43a650 */
void camera_view_post_restore(int *view)
{
    int *obj;

    camview_apply_camera_view(view);
    obj = g_view_slot(view[1]);
    if (obj && *obj == 8) {
        g_lens_x = DAT_00660fa8;
        g_lens_y = DAT_00660fac;
        g_proj_ox = DAT_00660fb0;
        g_proj_oy = DAT_00660fb4;
        g_proj_scale_x = DAT_00660f98;
        g_proj_scale_y = DAT_00660f9c;
        DAT_005c39d8 = DAT_00660fa0;
        DAT_005c39dc = DAT_00660fa4;
    }
    g_dirty(view[1]) = 0;
}

/* 0x43a6f0 */
void camera_view_hook(int *view, int kind)
{
    *(int **)&DAT_0065a9ec = view;      /* pointer in an int slot of the data block (slots.tsv) */
    if (kind == 0)
        camera_view_pre_callback(view);
    else if (kind == 2)
        camera_view_post_restore(view);
}

/* 0x43a730 */
void camera_stub_nop_c(void)
{
}

/* mode 9 (track-following camera): pick the track node ahead of the car from its speed bucket */
/* 0x43a740 */
void camera_pick_mode9_path_start(unsigned int viewer)
{
    int nodes = g_track_node_count;
    float tbl[8];
    int v, i, d, n;
    char *car;
    CC_F32 float speed;

    memcpy(tbl, &DAT_005b0434, sizeof(tbl));
    car = (char *)OCAR(g_view_slot(viewer));
    speed = F32(car, 0x820);
    if (*(char *)(car + 6) != 0) {
        if (g_conntype == 1)
            v = viewer & 1;
        else
            v = 0;
        i = 0;
        while (tbl[i + 1] < speed)
            i++;
        (&g_fly_seg)[v] = i;
        d = (int)(speed - tbl[(&g_fly_seg)[v]]);
        if (0 <= d) {
            if ((float)d < DAT_005929fd) {
                n = I32(car, 0xf8) + 3;
                if (n >= nodes)
                    n -= nodes;
            } else if ((float)d < DAT_00592a01) {
                n = I32(car, 0xf8) + 5;
                if (n >= nodes)
                    n -= nodes;
            } else {
                n = I32(car, 0xf8) + 7;
                if (n >= nodes)
                    n -= nodes;
            }
        } else {
            n = I32(car, 0xf8) - 3;
            if (n < 0)
                n += nodes;
        }
        (&g_fly_node)[v] = n;
        (&g_fly_cnt)[v] = 0;
    }
    g_track_node_count = nodes;
}

/* dst = src with rows 0 and 2 negated (mirror) */
/* 0x43a8a0 */
void camera_mat3_flip_axes(float *src, float *dst)
{
    dst[0] = -src[0];
    dst[1] = -src[1];
    dst[2] = -src[2];
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
    dst[6] = -src[6];
    dst[7] = -src[7];
    dst[8] = -src[8];
}

/* dst = src rotated -0.25 turns around Y */
/* 0x43a930 */
void camera_mat3_turn_side_a(float *mat, float *dst)
{
    mat3_rotate_y(mat, -0.25f, dst);
}

/* dst = src rotated +0.25 turns around Y */
/* 0x43a960 */
void camera_mat3_turn_side_b(float *mat, float *dst)
{
    mat3_rotate_y(mat, 0.25f, dst);
}

/* point the viewer's cameras at car number car_index (negative = special car list) */
/* 0x43a990 */
void camera_set_target_car(unsigned int viewer, int car_index)
{
    int neg, v, i, idx;
    int *obj, *o;
    char *st;

    neg = (g_num_copters > 0 && car_index < 0) ? 1 : 0;
    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    if (car_index < g_all_car_count) {
        if (view_kind(v) == 0x11) {
            st = (*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_00660e78) + v * 4));    /* camera object of mode 0x11 */
            if (I32(st, 0x150) != -1) {
                anim_stop(I32(st, 0x150));
                I32(st, 0x150) = -1;
            }
        }
        camera_end_transition(v);
        if (neg) {
            g_dirty(v) = 1;
        } else {
            obj = view_sel(v);
            DAT_00660f78 = car_index;
            if (OCAR2(obj) != g_car_ptrs_all[car_index])
                g_dirty(v) = 1;
            obj = view_sel(v);
            if (OCAR(obj) != g_car_ptrs_all[car_index])
                g_dirty(v) = 1;
            (&DAT_00661d08p)[v] = g_car_ptrs_all[car_index];
            I32((&DAT_00661d08p)[v], 0x1f0) = v;
        }
        for (i = 0; i < 0x20; i++) {
            o = g_mode_obj(i, v);
            if (o == 0)
                continue;
            if (neg) {
                idx = car_index + 1;
                if (idx <= 0)
                    idx = -idx;
                OCAR(o) = ((Car **)&g_heli_cars)[idx];
                OCAR2(o) = ((Car **)&g_heli_cars)[idx];
            } else {
                OCAR(o) = g_car_ptrs_all[car_index];
                OCAR2(o) = g_car_ptrs_all[car_index];
            }
            F32(o, 0x14) = F32(OCAR(o), 8);
            F32(o, 0x18) = F32(OCAR(o), 0xc);
            F32(o, 0x1c) = F32(OCAR(o), 0x10);
            memcpy((char *)o + 0x2c, (char *)OCAR(o) + 0x34, 36);
        }
        racesnd_stop_most_voice_slots();
        if (!neg) {
            if (g_net != 2)
                camera_set_mode(v, 3);
            camera_set_override_mode(v, 0);
        }
    }
}

/* 1 if track sector `sector` is in the visible-sector list of any viewer */
/* 0x43ac40 */
int camera_slot_in_view_list(int sector)
{
    int n, i, j;
    short *list;

    n = (g_conntype == 1) ? 2 : 1;
    for (i = 0; i < n; i++) {
        list = (short *)((char *)&g_sector_base + (camera_get_sector_index(i) >> 3) * 0x5e8 + 0xb4);
        if (list == 0)
            continue;
        for (j = 0; j <= g_max_sector; j++) {
            if (list[j * 2] == sector)
                return 1;
        }
    }
    return 0;
}

/* address of the track-position record (obj+0x78) of the viewer's active camera object */
/* 0x43acf0 */
TrackPos *camera_get_sector_cache(int viewer)
{
    return OTP(view_active_obj(viewer));
}

/* track sector index of the viewer's camera: obj+0xc8 when >= 0, else the node at obj+0x78 */
/* 0x43adc0 */
int camera_get_sector_index(int viewer)
{
    int *obj = view_active_obj(viewer);

    if (I32(obj, 0xc8) >= 0)
        return I32(obj, 0xc8);
    return I32(obj, 0x78);
}

/* copy the target car's track position into the camera and re-locate pos on the track */
/* 0x43aea0 */
void camera_update_track_position(void *cam, float *pos)
{
    PCOPY(TrackPos, (char *)cam + 0x78, (char *)OCAR(cam) + 0xf8);
    bworldsm_locate_pos_on_track(pos, OTP(cam));
}

/* if pos is inside the (inflated) box of an object, push it out along the box's Y axis */
/* 0x43aee0 */
void camera_push_out_of_box(float *pos, float *center, float *halfext, float *basis)
{
    float *bas = basis;
    float d[3];
    CC_F32 float a, b, c;
    CC_F32 float ex, ey, ez;
    CC_F32 float ax;
    float ay, az;
    CC_F32 float sign, t, hy;
    float r[3], tr[9];
    CC_F32 float x, y, z;

    d[0] = pos[0] - center[0];
    d[1] = pos[1] - center[1];
    d[2] = pos[2] - center[2];
    a = vec3_dot(d, bas);
    b = vec3_dot(d, bas + 3);
    c = vec3_dot(d, bas + 6);
    ex = halfext[0] + DAT_00592a05;
    ey = halfext[1] + DAT_00592a05;
    ez = DAT_00592a05 + halfext[2];
    ax = fabs(a);
    ay = fabs(b);
    az = fabs(c);
    if (ax < ex && ay < ey && az < ez) {
        if (b <= 0.0f)
            sign = -1.0f;
        else
            sign = 1.0f;
        t = 1.0f - ((c * c) / (ez * ez) + (a * a) / (ex * ex));
        if (!(0.0f > t)) {
            hy = math_fpass(ey * ey * t);
            if (ay < hy) {
                r[0] = a;
                r[1] = hy * sign;
                r[2] = c;
                mat3_transpose(bas, tr);
                a = vec3_dot(r, tr);
                b = vec3_dot(r, tr + 3);
                c = vec3_dot(r, tr + 6);
                b = fabs(b);
                x = a + center[0];
                y = b + center[1];
                z = c + center[2];
                pos[2] = z;
                pos[1] = y;
                pos[0] = x;
            }
        }
    }
}

/* push the camera position away from every nearby object (props, track objects, scenery, cars) */
/* 0x43b0e0 */
void camera_avoid_objects(float *pos, int sector)
{
    int i;
    char *o;
    CC_F32 double lim;
    CC_F32 float len;
    float c[3], off[3], ext[3];

    for (i = 0; i < g_prop_count; i++) {
        o = (&g_prop_table)[i];
        if (*(char *)(o + 4) == 0)
            continue;
        lim = F32(o, 0x9c) + DAT_00592a0d;
        if (vmath_vec3_distance((float *)(o + 8), pos) <= lim)
            camera_push_out_of_box(pos, (float *)(o + 8), (float *)(o + 0x90), (float *)(o + 0x34));
    }
    for (i = 0; i < g_dyn_count; i++) {
        o = &g_dyn_bodies + i * 0x224;
        lim = F32(o, 0x9c) + DAT_00592a0d;
        if (vmath_vec3_distance((float *)(o + 8), pos) <= lim)
            camera_push_out_of_box(pos, (float *)(o + 8), (float *)(o + 0x90), (float *)(o + 0x34));
    }
    for (i = 0; i < g_obj_tbl_count; i++) {
        o = (*(char * *)&g_moving_objs) + i * PSIZE(MovingObj);
        if (*(void **)PSLOT(MovingObj, o, 0x5c) != 0 && I32(o, 0x30) != 0
            && bworldsm_sectors_adjacent(sector, I32(o, 0x34) >> 3) != 0) {
            memcpy(c, o, 12);
            memcpy(off, o + 0x18, 12);
            off[0] = off[0] * F32(o, 0x3c);
            off[1] = off[1] * F32(o, 0x3c);
            off[2] = off[2] * F32(o, 0x3c);
            c[0] = F32(o, 0) + off[0];
            c[1] = F32(o, 4) + off[1];
            c[2] = F32(o, 8) + off[2];
            ext[0] = F32(o, 0x38) + DAT_00592a15;
            ext[1] = F32(o, 0x3c) * DAT_00592a19 + DAT_00592a1d;
            ext[2] = DAT_00592a15 + F32(o, 0x40);
            len = vec3_length((float *)(o + 0x38));
            if (vmath_vec3_distance(pos, c) < len + DAT_00592a21)
                camera_push_out_of_box(pos, c, ext, (float *)(o + 0xc));
        }
    }
    for (i = 0; i < g_all_car_count; i++) {
        o = (char *)g_car_ptrs_all[i];
        if (*(char *)(o + 4) == 0)
            continue;
        lim = F32(o, 0x9c) + DAT_00592a0d;
        if (vmath_vec3_distance((float *)(o + 8), pos) <= lim)
            camera_push_out_of_box(pos, (float *)(o + 8), (float *)(o + 0x90), (float *)(o + 0x34));
    }
}

/* keep the camera at most (road height + margin) high: pos.y = min(pos.y, road + margin) */
/* 0x43b390 */
void camera_limit_height_to_road(void *cam, float *pos)
{
    int node = I32(cam, 0x78);
    unsigned int kind = cam_surface_kind(cam);
    CC_F32 float margin, height, h, y;

    if (bworldsm_node_side_test_obj(pos, node, (TrackPos *)((char *)cam + 0x78)) != 0)
        margin = (*(float * *)&g_node_heights)[node];
    else if (g_num_copters > 0)
        margin = 125.0f;
    else
        margin = 25.0f;
    if (PFIELD(TrackPos, OTP(cam), quad_ptr) != 0 && I32(cam, 0xc4) == 0 && kind != 0 && kind != 0xe) {
        float tri[12], basis[9];

        memcpy(tri, PFIELD(TrackPos, OTP(cam), quad_v0), 12);
        memcpy(tri + 3, PFIELD(TrackPos, OTP(cam), quad_v1), 12);
        memcpy(tri + 6, PFIELD(TrackPos, OTP(cam), quad_v2), 12);
        memcpy(tri + 9, PFIELD(TrackPos, OTP(cam), quad_v3), 12);
        vmath_triangle_to_basis(tri, basis);
        height = vmath_point_height_in_frame(basis, PFIELD(TrackPos, OTP(cam), quad_v0), pos);
    } else {
        height = F32(g_track_node(node), 4);
    }
    h = height + margin + DAT_00592a25;
    y = pos[1];
    pos[1] = (y < h) ? y : h;
}

/* binary search (10 steps) between the camera position and a point for the last spot still on the road */
/* 0x43b500 */
void camera_bisect_clear_path(void *cam, float *pos, float x, float y, float z)
{
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    float a[3], b[3], c[3], prev[3];
    unsigned int kind = cam_surface_kind(cam);
    int n, edge, node;

    a[0] = x;
    a[1] = y;
    a[2] = z;
    memcpy(b, pos, 12);
    memcpy(c, pos, 12);
    PCOPY(TrackPos, &tp, (char *)cam + 0x78);
    if (I32(cam, 0xc4) == 0) {
        if (PFIELD(TrackPos, OTP(cam), quad_ptr) != 0 && kind != 0 && kind != 0xe)
            return;
    } else {
        if (I32(cam, 0xc4) == 2) {
            node = I32(OCAR(cam), 0xf8);
            if (*(short *)(g_track_node(node) + 0x40) >= 0)
                return;
        }
        if (I32(cam, 0xc4) == 8) {
            node = I32(OCAR(cam), 0xf8);
            if (*(short *)(g_track_node(node) + 0x42) >= 0)
                return;
        }
    }
    n = 10;
    do {
        memcpy(prev, c, 12);
        c[0] = (b[0] + a[0]) * DAT_00592a2d;
        c[1] = (b[1] + a[1]) * DAT_00592a2d;
        c[2] = (b[2] + a[2]) * DAT_00592a2d;
        bworldsm_locate_pos_on_track(c, (TrackPos *)&tp);
        edge = tp.edge_side;
        if (edge == 0) {
            if (PFIELD(TrackPos, &tp, quad_ptr) == 0 || PFIELD(TrackPos, &tp, quad_ptr) == 0)
                kind = 1;
            else
                kind = PFIELD(TrackPos, &tp, cell_ptr)[8];
            kind &= 0x1f;
        }
        if (edge == 0 && kind != 0 && kind != 0xe && PFIELD(TrackPos, &tp, quad_ptr) != 0) {
            memcpy(a, c, 12);
            memcpy(b, prev, 12);
            memcpy(c, b, 12);
        } else {
            memcpy(b, c, 12);
        }
        n--;
    } while (n != 0);
    memcpy(pos, a, 12);
    camera_update_track_position(cam, pos);
}

/* clip the camera against the left side of the road (offset by the node's side vector) */
/* 0x43b700 */
void camera_clip_side_minus(void *cam, float *pos)
{
    float scale = F32(cam, 0xd4);
    char *node = g_track_node(I32(cam, 0x78));
    float off[3], a[3], b[3], c[3];

    off[0] = F32(node, 0x24) * scale;
    off[1] = F32(node, 0x28) * scale;
    off[2] = F32(node, 0x2c) * scale;
    a[0] = pos[0] - off[0];
    a[1] = pos[1] - off[1];
    a[2] = pos[2] - off[2];
    b[0] = pos[0] + off[0];
    b[1] = pos[1] + off[1];
    b[2] = pos[2] + off[2];
    camera_update_track_position(cam, b);
    memcpy(c, a, 12);
    camera_bisect_clear_path(cam, b, c[0], c[1], c[2]);
    pos[0] = b[0] - off[0];
    pos[1] = b[1] - off[1];
    pos[2] = b[2] - off[2];
    camera_update_track_position(cam, pos);
}

/* clip the camera against the right side of the road */
/* 0x43b820 */
void camera_clip_side_plus(void *cam, float *pos)
{
    float scale = F32(cam, 0xd4);
    char *node = g_track_node(I32(cam, 0x78));
    float off[3], a[3], b[3], c[3];

    off[0] = F32(node, 0x24) * scale;
    off[1] = F32(node, 0x28) * scale;
    off[2] = F32(node, 0x2c) * scale;
    a[0] = pos[0] + off[0];
    a[1] = pos[1] + off[1];
    a[2] = pos[2] + off[2];
    b[0] = pos[0] - off[0];
    b[1] = pos[1] - off[1];
    b[2] = pos[2] - off[2];
    camera_update_track_position(cam, b);
    memcpy(c, a, 12);
    camera_bisect_clear_path(cam, b, c[0], c[1], c[2]);
    pos[0] = b[0] + off[0];
    pos[1] = b[1] + off[1];
    pos[2] = b[2] + off[2];
    camera_update_track_position(cam, pos);
}

/* keep the camera at least (road height + 1.5) high: pos.y = max(pos.y, road + 1.5) */
/* 0x43b940 */
void camera_keep_above_road(void *cam, float *pos)
{
    int node = I32(cam, 0x78);
    unsigned int kind = cam_surface_kind(cam);
    float basis[9];
    CC_F32 float h, y;

    if (PFIELD(TrackPos, OTP(cam), quad_ptr) != 0 && kind != 0 && kind != 0xe) {
        float tri[12];

        memcpy(tri, PFIELD(TrackPos, OTP(cam), quad_v0), 12);
        memcpy(tri + 3, PFIELD(TrackPos, OTP(cam), quad_v1), 12);
        memcpy(tri + 6, PFIELD(TrackPos, OTP(cam), quad_v2), 12);
        memcpy(tri + 9, PFIELD(TrackPos, OTP(cam), quad_v3), 12);
        vmath_triangle_to_basis(tri, basis);
        h = vmath_point_height_in_frame(basis, PFIELD(TrackPos, OTP(cam), quad_v0), pos) + DAT_00592a35;
    } else {
        char *nd = g_track_node(node);
        float org[3];

        memcpy(org, nd, 12);
        basis[0] = F32(nd, 0x24);
        basis[1] = F32(nd, 0x28);
        basis[2] = F32(nd, 0x2c);
        basis[3] = F32(nd, 0xc);
        basis[4] = F32(nd, 0x10);
        basis[5] = F32(nd, 0x14);
        basis[6] = F32(nd, 0x18);
        basis[7] = F32(nd, 0x1c);
        basis[8] = F32(nd, 0x20);
        h = vmath_point_height_in_frame(basis, org, pos) + DAT_00592a35;
    }
    y = pos[1];
    pos[1] = (y > h) ? y : h;
}

/* build the camera's orientation (rows at +0x2c, +0x38, +0x44) looking from pos at the target car */
/* 0x43bb50 */
void camera_build_look_at(int *cam, float *pos)
{
    float up[3], t[3], dot;
    float *right = (float *)((char *)cam + 0x2c);
    float *upv = (float *)((char *)cam + 0x38);
    float *fwd = (float *)((char *)cam + 0x44);

    memcpy(up, &DAT_005b0454, 12);
    memcpy(t, (char *)OCAR2(cam) + 8, 12);
    fwd[0] = t[0] - pos[0];
    fwd[1] = t[1] - pos[1];
    fwd[2] = t[2] - pos[2];
    vec3_normalize(fwd, fwd);
    vec3_array_dot(1, up, fwd, &dot);
    if (fabs(dot) > DAT_00592a3d)
        memcpy(up, upv, 12);
    vec3_cross_normalize(up, fwd, right);
    vec3_cross(fwd, right, upv);
    mat3_rotate_x_54c560(right, F32(cam, 0x50), right);
    if (cam[0] == 10)
        mat3_rotate_y(right, F32((*(int * *)PSLOT_DATA((char *)NFS4_BLK(DAT_00660e40) + cam[3] * 4)), 0x160), right);
}

/* blend the transition pose (orient, pos) with the stored one of the viewer's transition state */
/* 0x43bca0 */
void camera_blend_transition_pose(float *orient, float *pos, int viewer, int flag)
{
    char *st = g_viewer_state(viewer);
    CC_F32 float w, w2;
    float q[4], q2[4], q3[4], m1[9], m2[9];
    CC_F32 float a[3], b[3], c[3];
    float *carpos;

    if (I32(st, 0x16c) != 0 && I32(st, 0x170) != 0) {
        w = 1.0 / (cc_exp((F32(st, 0x164) + DAT_00592a45) * DAT_00592a49) + 1.0);
        w2 = 1.0f - w;
        memcpy(q, st + 0x174, 16);
        if (flag == 1) {
            quat_to_mat3(q, m1);
            camera_mat3_flip_axes(m1, m2);
            quat_from_mat3(m2, q);
        }
        quat_from_mat3(orient, q2);
        quat_flip_to_shortest(q, q2);
        quat_slerp(q, q2, w, q3);
        quat_to_mat3(q3, orient);
        carpos = (float *)((char *)OCAR(g_mode_obj(I32(st, 0x170), viewer)) + 8);
        a[0] = F32(st, 0x184) + carpos[0];
        a[1] = F32(st, 0x188) + carpos[1];
        a[2] = F32(st, 0x18c) + carpos[2];
        b[0] = a[0] * w2;
        b[1] = a[1] * w2;
        b[2] = a[2] * w2;
        c[0] = pos[0] * w;
        c[1] = pos[1] * w;
        c[2] = pos[2] * w;
        pos[0] = b[0] + c[0];
        pos[1] = b[1] + c[1];
        pos[2] = b[2] + c[2];
    }
}

/* compute the pose (orientation out_mat, position out_pos) of a camera object */
/* 0x43be50 */
void camera_compute_pose(int *cam, float *out_mat, float *out_pos, int mirror)
{
    char *c = (char *)cam;
    char *car;

    memcpy(out_pos, c + 0x14, 12);
    camera_update_track_position(cam, out_pos);
    if (I32(c, 0xcc) != 0) {
        camera_clip_side_minus(cam, out_pos);
        camera_clip_side_plus(cam, out_pos);
        car = (char *)OCAR(cam);
        camera_bisect_clear_path(cam, out_pos, F32(car, 8), F32(car, 0xc), F32(car, 0x10));
        camera_limit_height_to_road(cam, out_pos);
        if (I32(c, 0xcc) != 2 || F32(OCAR(cam), 0x80) < DAT_00592a4d)
            camera_keep_above_road(cam, out_pos);
    }
    if (I32(c, 0xd0) != 0)
        camera_avoid_objects(out_pos, I32(c, 0x7c));
    if (I32(c, 0xe4) != 0)
        camera_build_look_at(cam, out_pos);
    if (mirror == 1)
        camera_mat3_flip_axes((float *)((char *)OCAR(cam) + 0x34), out_mat);
    else
        memcpy(out_mat, c + 0x2c, 36);
    camera_update_track_position(cam, out_pos);
}

/* start a smooth transition of viewer to new_mode (or switch immediately when not possible) */
/* 0x43bf60 */
void camera_begin_transition(int new_mode, int viewer)
{
    char *st = g_viewer_state(viewer);
    int cur, ci;
    float mat[9], pos1[3], pos2[3], q2[4];
    float *carpos;

    cur = g_view_slot(viewer) ? *g_view_slot(viewer) : 0;
    ci = (g_conntype == 1) ? viewer : g_local_slot;
    if (*(char *)((char *)g_mode_obj(cur, viewer) + new_mode + 0x58) == 0
        || OCAR(g_mode_obj(new_mode, viewer)) != OCAR(g_view_slot(viewer))
        || OCAR2(g_mode_obj(new_mode, viewer)) != OCAR2(g_view_slot(viewer))
        || OCAR2(g_view_slot(viewer)) != g_car_ptrs_all[ci]
        || cur == 0x13) {
        camera_set_mode(viewer, new_mode);
    } else {
        I32(st, 0x170) = new_mode;
        if (cur != 0x10 && cur != 0x18)
            camera_update_mode(cur, viewer);
        camera_compute_pose(g_mode_obj(cur, viewer), mat, pos1, 0);
        quat_from_mat3(mat, (float *)(st + 0x174));
        camera_update_mode(new_mode, viewer);
        camera_compute_pose(g_mode_obj(new_mode, viewer), mat, pos2, 0);
        carpos = (float *)((char *)OCAR(g_mode_obj(cur, viewer)) + 8);
        F32(st, 0x184) = pos1[0] - carpos[0];
        F32(st, 0x188) = pos1[1] - carpos[1];
        F32(st, 0x18c) = pos1[2] - carpos[2];
        quat_from_mat3(mat, q2);
        quat_flip_to_shortest(q2, (float *)(st + 0x174));
        camera_set_mode(viewer, 0x13);
        F32(st, 0x164) = 0.0f;
        I32(st, 0x16c) = cur;
    }
}

/* zoom factor of the viewer's camera (1.0 when unset) */
/* 0x43c150 */
float camera_get_zoom_scale(int *cam)
{
    CC_F32 float r;
    int *obj;

    if (cam[0] == 0 && (I32(view_sel(cam[1]), 0x54) & 0x7fffffff) != 0) {
        obj = view_sel(cam[1]);
        r = F32(obj, 0x54);
    } else {
        r = 1.0f;
    }
    return r;
}

/* view[12..14] = -pos rotated by the transposed matrix; view[15..23] = transpose(view[3..11]) */
/* 0x43c1c0 */
void camera_build_view_inverse(float *view)
{
    float n[3];
    float *t = view + 15;
    int j;

    mat3_transpose(view + 3, t);
    n[0] = -view[0];
    n[1] = -view[1];
    n[2] = -view[2];
    for (j = 0; j < 3; j++)
        view[12 + j] = n[0] * t[j] + n[1] * t[3 + j] + n[2] * t[6 + j];
}

/* fetch the viewer's camera pose (view[0..2] pos, view[3..11] orientation) and its inverse */
/* 0x43c260 */
void camera_get_view(unsigned int viewer, float *view, int mirror)
{
    int switched = 0;
    int mode;
    int *saved;
    int v;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    if (g_view_slot(v) != 0 && *g_view_slot(v) == 0x13) {
        switched = 1;
        mode = I32(g_viewer_state(v), 0x170);
        saved = g_view_slot(v);
        g_view_slot(v) = g_mode_obj(mode, v);
    }
    camera_compute_pose(view_sel(v), view + 3, view, mirror);
    if (switched) {
        camera_blend_transition_pose(view + 3, view, v, mirror);
        g_view_slot(v) = saved;
    }
    camera_build_view_inverse(view);
    if (mirror == 0)
        memcpy(g_view_cache(v), view, 0x60);
}

/* copy the cached view of a viewer; the first 3 floats are replaced by the active camera's +0x14 vector */
/* 0x43c380 */
void camera_copy_view_cache(unsigned int viewer, unsigned int *out)
{
    int v;
    int *obj;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    memcpy(out, g_view_cache(v), 0x60);
    obj = view_active_obj(v);
    memcpy(out, (char *)obj + 0x14, 12);
}

/* 1 if the viewer is in a driver-view style mode (modes 1..6) and the camera may be used */
/* 0x43c490 */
int camera_driver_view_active(unsigned int viewer)
{
    int active = 0;
    int v, mode;
    char *car;

    if (g_frame_start - 0xc0 > g_frame_tick)
        return 0;
    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    car = camera_get_target_car(v);
    if (car == 0 || *(char *)(car + 6) == 0 || (*(unsigned char *)(car + 0x1f8) & 2) != 0)
        return 0;
    if (g_net == 2)
        return 0;
    if ((&g_look_dir)[v] == 1)
        return 0;
    if ((&g_look_dir)[v] == 3)
        return 0;
    if ((&g_look_dir)[v] == 2)
        return 0;
    if (DAT_00828fcc != 0)
        return 0;
    mode = camera_get_mode(v);
    if (g_view_slot(v) != 0 && *g_view_slot(v) == 0x13)
        mode = I32(g_viewer_state(v), 0x170);
    if ((unsigned int)(mode - 1) <= 5)
        active = 1;
    else
        active = 0;
    return active;
}

/* animation instance id (+0x14c) of the viewer's camera */
/* 0x43c5d0 */
int camera_get_anim_id(unsigned int viewer)
{
    int v;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    return I32(g_view_slot(v), 0x14c);
}

/* the car the viewer's camera follows (car 0 if that slot is inactive) */
/* 0x43c610 */
void *camera_get_target_car(unsigned int viewer)
{
    int v;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    if (*(char *)((char *)OCAR(g_view_slot(v)) + 6) != 0)
        return OCAR(g_view_slot(v));
    return g_car_ptrs_all[0];
}

/* the secondary car (+8) of the viewer's camera (car 0 if inactive) */
/* 0x43c660 */
void *camera_get_secondary_car(unsigned int viewer)
{
    int v;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    if (*(char *)((char *)OCAR2(g_view_slot(v)) + 6) != 0)
        return OCAR2(g_view_slot(v));
    return g_car_ptrs_all[0];
}

/* 0x43c6b0 */
void camera_set_target_car_ptr(unsigned int viewer, Car *car)
{
    int v;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    if (OCAR(g_view_slot(v)) != car)
        g_dirty(v) = 1;
    OCAR(g_view_slot(v)) = car;
}

/* 0x43c710 */
void camera_set_secondary_car_ptr(unsigned int viewer, Car *car)
{
    int v;

    if (g_conntype == 1)
        v = viewer & 1;
    else
        v = 0;
    if (OCAR2(g_view_slot(v)) != car)
        g_dirty(v) = 1;
    OCAR2(g_view_slot(v)) = car;
}

/* pick the per-viewer special render buffers for modes >= 0x19; returns 1 if any was set */
/* 0x43c770 */
int camera_select_special_buffers(void)
{
    int found = 0;
    int n, i, mode, idx;

    if (g_num_copters != 0 && (g_flags_d30 & 0x20)) {
        n = (g_conntype == 1) ? 2 : 1;
        for (i = 0; i < n; i++) {
            if (g_view_alt(i))
                mode = *g_view_alt(i);
            else
                mode = 0;
            if (mode >= 0x19) {
                idx = (&g_mode_after_finish)[mode];
                ((char **)&DAT_005b03ac)[i] = (char *)&DAT_0065a9f0 + idx * 800 + i * 400;
                found = 1;
            }
        }
    }
    return found;
}

/* reset the per-mode parameters of a special camera object (modes 0x19..0x1f) */
/* 0x43c870 */
void camera_init_special_mode(void *cam, int mode)
{
    Car *b;

    if (cam != 0 && g_num_copters != 0) {
        switch ((unsigned int)(mode - 0x19)) {
        case 0:
            W(cam, 0xe4) = 1;
            F32(cam, 0xec) = F32(HELI0, 0x27c);
            F32(cam, 0xf0) = F32(HELI0, 0x280);
            F32(cam, 0xf4) = F32(HELI0, 0x284);
            break;
        case 2:
            W(cam, 0x124) = 0x40c00000;
            W(cam, 0x140) = 1;
            W(cam, 0x138) = 0;
            W(cam, 0x13c) = 0x3e4ccccd;
            W(cam, 0x144) = 1;
            break;
        case 3:
            W(cam, 0x158) = 0x3fc00000;
            W(cam, 0x15c) = 0x3ba3d70a;
            W(cam, 0x140) = 1;
            W(cam, 0x144) = 1;
            W(cam, 0x50) = 0;
            W(cam, 0xe4) = 1;
            break;
        case 4:
            W(cam, 0xec) = 0x3f800000;
            W(cam, 0xf0) = 0x40800000;
            W(cam, 0xf4) = 0xc0a00000;
            W(cam, 0xfc) = 0x3e800000;
            W(cam, 0x100) = 0x3e4ccccd;
            W(cam, 0x50) = 0;
            W(cam, 0xe4) = 1;
            break;
        case 5:
            W(cam, 0x104) = 0x4099999a;
            W(cam, 0x108) = 0x3fcccccd;
            W(cam, 0x10c) = 0x4099999a;
            W(cam, 0x110) = 0x3a83126f;
            W(cam, 0x114) = 0xffffffff;
            W(cam, 0x118) = 0;
            W(cam, 0x11c) = 0;
            W(cam, 0x50) = 0;
            W(cam, 0xe4) = 1;
            break;
        case 6:
            b = HELI0;
            if (b != 0) {
                W(cam, 0xe4) = 1;
                OCAR(cam) = b;
                OCAR2(cam) = OCAR(cam);
                F32(cam, 0x14) = F32(b, 0x27c);
                F32(cam, 0x18) = F32(b, 0x280);
                F32(cam, 0x1c) = F32(b, 0x284);
                memcpy((char *)cam + 0x2c, (char *)OCAR(cam) + 0x34, 36);
            }
            break;
        default:
            W(cam, 0xec) = 0;
            W(cam, 0xf0) = 0x3f000000;
            W(cam, 0xf4) = 0x3f400000;
            W(cam, 0x50) = 0;
            break;
        }
    }
}

/* initialise the camera system: one camera object per mode per viewer, default parameters */
/* 0x43cba0 */
void camera_init_all(void)
{
    int nview = (g_conntype == 1) ? 1 : 0;
    unsigned int tp0[PSIZE(TrackPos) / 4];   /* a TrackPos (spec R09b: with its block on x86-64) */
    int v, k, ci, j;
    char *m;

    PCOPY(TrackPos, tp0, &DAT_006618fc);
    memclear(&DAT_0065a9f0, 0x6400); DATA_CLEARED(&DAT_0065a9f0, 0x6400);
    memcpy(&DAT_00661848, ((char *)&g_identity3), 36);
    memcpy(&DAT_0066183c, ((char *)&g_zero_vec), 12);
    memcpy(&DAT_006618a8, ((char *)&g_identity3), 36);
    memcpy(&DAT_0066189c, ((char *)&g_zero_vec), 12);
    camera_build_mode_cycle();
    for (v = 0; v <= nview; v++) {
        g_dirty(v) = 1;
        (&g_look_dir)[v] = 0;
        (&g_cam_busy)[v * 2] = 0;
        (&DAT_0065a9d8)[v * 2] = 0;
        camera_set_mode(v, 0x10);
        camera_set_override_mode(v, 0);
        for (k = 0; k < 0x20; k++) {
            if (k == 0) {
                g_mode_obj(k, v) = 0;
                continue;
            }
            m = (char *)&DAT_0065a9f0 + k * 800 + v * 400;
            g_mode_obj(k, v) = (int *)m;
            if (m == 0)
                continue;
            if (k < 0x19) {
                ci = nview ? v : g_local_slot;
                OCAR(m) = g_car_ptrs_setup_racers[ci];
                OCAR2(m) = g_car_ptrs_setup_racers[ci];
                if (*(unsigned char *)((char *)g_car_ptrs_setup_racers[ci] + 0x1f8) & 0x20)
                    g_view_slot(v) = (*(int * *)PSLOT_DATA((char *)NFS4_BLK(DAT_00660e08) + v * 4));
            } else {
                if (g_heli_cars == 0)
                    continue;
                ((char **)&DAT_005b03ac)[v] = (char *)&DAT_0065f810 + v * 400;
                OCAR(m) = HELI0;
                OCAR2(m) = HELI0;
            }
            I32(m, 0) = k;
            I32(m, 0xc) = v;
            I32(m, 0x10) = 0;
            PCOPY(TrackPos, m + 0x78, tp0);
            I32(m, 0xc8) = -1;
            memcpy(m + 0x2c, (char *)OCAR(m) + 0x34, 36);
            W(m, 0x50) = 0;
            F32(m, 0x14) = F32(OCAR(m), 8);
            F32(m, 0x18) = F32(OCAR(m), 0xc);
            F32(m, 0x1c) = F32(OCAR(m), 0x10);
            W(m, 0x20) = 0;
            W(m, 0x24) = 0;
            W(m, 0x28) = 0xc0400000;
            W(m, 0x54) = 0;
            for (j = 0; j < 0x20; j++)
                B(m, 0x58 + j) = 0;
            W(m, 0xd4) = 0x40200000;
            W(m, 0xcc) = 0;
            W(m, 0xd0) = 0;
            W(m, 0xd8) = 0;
            W(m, 0xe0) = 0;
            W(m, 0xe4) = 0;
            W(m, 0xe8) = 0;
            switch (k) {
        case 1:
            W(m, 0xec) = 0xbe99999a;
            W(m, 0xf0) = 0x3ecccccd;
            W(m, 0xf4) = 0xc0000000;
            W(m, 0xf8) = 0x00000000;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000001;
            W(m, 0xe4) = 0x00000000;
            W(m, 0xcc) = 0x00000002;
            W(m, 0xd4) = 0x3fc00000;
            B(m, 0x69) = 0x01;
            break;
        case 2:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x3f000000;
            W(m, 0xf4) = 0x3f400000;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000002;
            W(m, 0xe4) = 0x00000000;
            W(m, 0xcc) = 0x00000002;
            W(m, 0xd4) = 0x3fc00000;
            W(m, 0xd0) = 0x00000000;
            B(m, 0x69) = 0x01;
            break;
        case 3:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x3fb9999a;
            W(m, 0xf4) = 0xc0900000;
            W(m, 0xfc) = 0x3e800000;
            W(m, 0x100) = 0x3e4ccccd;
            W(m, 0x50) = 0x3d23d70a;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            B(m, 0x63) = 0x01;
            B(m, 0x5d) = 0x01;
            B(m, 0x5e) = 0x01;
            B(m, 0x5c) = 0x01;
            B(m, 0x69) = 0x01;
            B(m, 0x6d) = 0x01;
            B(m, 0x70) = 0x01;
            B(m, 0x64) = 0x01;
            B(m, 0x65) = 0x01;
            B(m, 0x5f) = 0x01;
            break;
        case 4:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x3fa66666;
            W(m, 0xf4) = 0xc0500000;
            W(m, 0xfc) = 0x3e800000;
            W(m, 0x100) = 0x00000000;
            W(m, 0x50) = 0x3cf5c28f;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            B(m, 0x5b) = 0x01;
            B(m, 0x5d) = 0x01;
            B(m, 0x5e) = 0x01;
            B(m, 0x69) = 0x01;
            B(m, 0x6d) = 0x01;
            B(m, 0x70) = 0x01;
            break;
        case 5:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x3fe66666;
            W(m, 0xf4) = 0xc0a66666;
            W(m, 0xfc) = 0x3e800000;
            W(m, 0x100) = 0x3e4ccccd;
            W(m, 0x50) = 0x3d6147ae;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            B(m, 0x5c) = 0x01;
            B(m, 0x5b) = 0x01;
            B(m, 0x5e) = 0x01;
            B(m, 0x69) = 0x01;
            B(m, 0x6d) = 0x01;
            B(m, 0x70) = 0x01;
            break;
        case 6:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x00000000;
            W(m, 0xf4) = 0xc04ccccd;
            W(m, 0xfc) = 0x3e800000;
            W(m, 0x100) = 0x3e4ccccd;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            B(m, 0x5b) = 0x01;
            B(m, 0x5d) = 0x01;
            B(m, 0x5c) = 0x01;
            B(m, 0x69) = 0x01;
            B(m, 0x6d) = 0x01;
            B(m, 0x70) = 0x01;
            break;
        case 7:
            W(m, 0x104) = 0x4099999a;
            W(m, 0x108) = 0x3fcccccd;
            W(m, 0x10c) = 0x4099999a;
            W(m, 0x110) = 0x3a83126f;
            W(m, 0x114) = 0xffffffff;
            W(m, 0x118) = 0x00000000;
            W(m, 0x11c) = 0x00000000;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            B(m, 0x64) = 0x01;
            B(m, 0x65) = 0x01;
            B(m, 0x63) = 0x01;
            B(m, 0x69) = 0x01;
            break;
        case 8:
            W(m, 0x124) = 0x40c00000;
            W(m, 0x140) = 0x00000001;
            W(m, 0x138) = 0x00000000;
            W(m, 0x13c) = 0x3e4ccccd;
            W(m, 0x144) = 0x00000001;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000000;
            W(m, 0xcc) = 0x00000000;
            W(m, 0xd0) = 0x00000001;
            break;
        case 9:
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            break;
        case 10:
            W(m, 0xec) = 0x40000000;
            W(m, 0xf0) = 0x3ed58106;
            W(m, 0xf4) = 0xc019999a;
            W(m, 0x160) = 0x3e0b4396;
            W(m, 0x50) = 0x3c23d70a;
            W(m, 0xe0) = 0x00000001;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000000;
            break;
        case 11:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x40000000;
            W(m, 0xf4) = 0x3f19999a;
            W(m, 0x160) = 0x00000000;
            W(m, 0x50) = 0x3e2e147b;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            B(m, 0x64) = 0x01;
            B(m, 0x65) = 0x01;
            B(m, 0x5b) = 0x01;
            B(m, 0x5f) = 0x01;
            B(m, 0x69) = 0x01;
            break;
        case 12:
            W(m, 0xec) = 0xc0200000;
            W(m, 0xf0) = 0x3fa978d5;
            W(m, 0xf4) = 0xc0200000;
            W(m, 0x160) = 0x00000000;
            W(m, 0x50) = 0x3c54fdf4;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            B(m, 0x63) = 0x01;
            B(m, 0x65) = 0x01;
            B(m, 0x5f) = 0x01;
            B(m, 0x69) = 0x01;
            break;
        case 13:
            W(m, 0xec) = 0xc0200000;
            W(m, 0xf0) = 0x3fa978d5;
            W(m, 0xf4) = 0x40200000;
            W(m, 0x160) = 0x00000000;
            W(m, 0x50) = 0x3c54fdf4;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            B(m, 0x63) = 0x01;
            B(m, 0x64) = 0x01;
            B(m, 0x5f) = 0x01;
            B(m, 0x69) = 0x01;
            break;
        case 14:
            W(m, 0x158) = 0x3fc00000;
            W(m, 0x15c) = 0x3ba3d70a;
            W(m, 0x140) = 0x00000001;
            W(m, 0x144) = 0x00000001;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000000;
            W(m, 0xd0) = 0x00000001;
            break;
        case 17:
            W(m, 0x148) = 0x00000000;
            W(m, 0x14c) = 0x00000000;
            W(m, 0x150) = 0xffffffff;
            W(m, 0x154) = 0x00000000;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000000;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            break;
        case 18:
            W(m, 0x140) = 0x00000001;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000000;
            W(m, 0xcc) = 0x00000000;
            W(m, 0xd0) = 0x00000001;
            break;
        case 19:
            W(m, 0x164) = 0x00000000;
            W(m, 0x168) = 0x3c23d70a;
            W(m, 0x16c) = 0x00000000;
            W(m, 0x170) = 0x00000000;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000000;
            W(m, 0xcc) = 0x00000000;
            W(m, 0xd0) = 0x00000001;
            break;
        case 22:
            W(m, 0xec) = 0x00000000;
            W(m, 0xf0) = 0x40400000;
            W(m, 0xf4) = 0xc1200000;
            /* fall through */
        case 21:
            W(m, 0x50) = 0x3a280000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            break;
        case 23:
            W(m, 0x104) = 0x40900000;
            W(m, 0x108) = 0x3fc00000;
            W(m, 0x10c) = 0x40900000;
            W(m, 0x118) = 0x00000000;
            W(m, 0x11c) = 0x00000000;
            W(m, 0x120) = 0x00000000;
            W(m, 0x50) = 0x00000000;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd4) = 0x40400000;
            W(m, 0xd0) = 0x00000001;
            break;
        case 24:
            W(m, 0x104) = 0x4099999a;
            W(m, 0x108) = 0x3fcccccd;
            W(m, 0x10c) = 0x4099999a;
            W(m, 0x118) = 0x00000000;
            W(m, 0x11c) = 0x00000000;
            W(m, 0x50) = 0x3cf5c28f;
            W(m, 0xe0) = 0x00000000;
            W(m, 0xe4) = 0x00000001;
            W(m, 0xcc) = 0x00000001;
            W(m, 0xd0) = 0x00000001;
            B(m, 0x5b) = 0x01;
            B(m, 0x5c) = 0x01;
            B(m, 0x5d) = 0x01;
            B(m, 0x5e) = 0x01;
            break;
        case 16:
            W(m, 0x148) = 0;
            W(m, 0x14c) = g_reverse_dir ? 5 : 4;
            W(m, 0x150) = 0xffffffff;
            W(m, 0x154) = 0;
            W(m, 0x50) = 0;
            W(m, 0xe0) = 0;
            W(m, 0xe4) = 0;
            W(m, 0xcc) = 0;
            B(m, 0x5d) = 1;
            B(m, 0x5e) = 1;
            B(m, 0x5b) = 1;
            B(m, 0x5c) = 1;
            break;
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
            camera_init_special_mode(m, k);
            break;
        default:
            break;
            }
        }
    }
    (&DAT_00660f84)[0] = 0;
    (&g_fly_node)[0] = 0;
    (&DAT_00660f8c)[0] = 0;
    (&g_fly_seg)[0] = 0;
    (&DAT_00660f94)[0] = 0;
    (&g_fly_cnt)[0] = 0;
}

/* load the track's .cam table (count + 0x44-byte entries, max 0x20) */
/* 0x43db00 */
void camera_load_track_camera_table(void)
{
    char *path = world_make_track_dir_path(".cam");
    int *f;

    DAT_00660fb8 = 0;
    f = file_load_alloc_nohook(path, 0x10);
    if (f != 0) {
        DAT_00660fb8 = f[0];
        if (DAT_00660fb8 > 0x20)
            DAT_00660fb8 = 0x20;
        bcopy(f + 1, &DAT_00660fbc, DAT_00660fb8 * 0x44);
        mem_free(f);
    }
}

/* 0x43db80 */
void camera_stub_nop_d(void)
{
}
