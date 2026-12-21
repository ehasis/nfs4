/* seg128: rigid body physics (rbody_*): orientation/velocity integration, ground contact, corner
   points and track-node placement. The "body" is a Car or any other simulated object (heli, props):
   raw offsets are used because several fields are only meaningful for some object kinds.
   Float notes (from the original asm): every float variable is rounded to 32 bits when stored; the
   matrix * vector products are the compiler's inline mat3 expansion: (x + y) + z in x87, one
   rounding on the store, all three results computed before any store. */
#include "nfs4.h"
#include <math.h>
#include <string.h>

/* field access on `body` (raw offsets) */
#define BF(off)  (*(float *)((char *)body + (off)))
#define BI(off)  (*(int *)((char *)body + (off)))
#define BB(off)  (*(unsigned char *)((char *)body + (off)))
#define BS(off)  (*(short *)((char *)body + (off)))
#define BP(off)  ((float *)((char *)body + (off)))
#define BTP(off) ((TrackPos *)((char *)body + (off)))
#define BPTR(off) (*(char **)PSLOT(Car, body, off))   /* pointer field of a body (car, copter, prop): PSLOT */

/* constants (.data) and globals */
#define DAT_0059a4cd (*(double *)((char *)&DAT_0059a4c5 + 0x8))

#define SIGNBIT(f) (*(int *)&(f))

static float bits_to_float(unsigned int b)
{
    union { unsigned int u; float f; } x;
    x.u = b;
    return x.f;
}

/* out = v * m (row vector times row-major 3x3): the inline expansion in the original */
static void vec_mat3(float *out, const float *v, const float *m)
{
    CC_F32 float a = v[0] * m[0] + v[1] * m[3] + v[2] * m[6];
    CC_F32 float b = v[0] * m[1] + v[1] * m[4] + v[2] * m[7];
    CC_F32 float c = v[0] * m[2] + v[1] * m[5] + v[2] * m[8];
    out[0] = a;
    out[1] = b;
    out[2] = c;
}

/* x87 "clamp" idiom of the original: NaN gives lo */
static float clamp_lo_hi(float v, float lo, float hi)
{
    if (!(v >= lo))
        return lo;
    if (v > hi)
        return hi;
    return v;
}

/* surface type of a track position: cell byte 8 & 0x1f, 1 when there is no quad */
#define SURF_OF(tp_quad, tp_cell) ((((tp_quad) == 0) ? 1 : (int)(tp_cell)[8]) & 0x1f)

/* up vector (+0xb0) expressed in the body axes (+0x34) -> +0x7c..0x84 */
/* 0x4f3640 */
void rbody_calc_up_in_local_axes(void *body)
{
    BF(0x7c) = vec3_dot(BP(0x34), BP(0xb0));
    BF(0x80) = vec3_dot(BP(0x40), BP(0xb0));
    BF(0x84) = vec3_dot(BP(0x4c), BP(0xb0));
}

/* 1 when the body is lying settled on the ground (flat enough for its box shape) */
/* 0x4f36b0 */
int rbody_is_settled_on_ground(Car *body)
{
    CC_F32 float x, y, z, v1, v2, v3, v4, v5, v6;
    CC_F32 float hx, hy, hz;

    if ((((BB(6) && g_rbody_sim_flag && (BB(0x1f8) & 4))) || ((BB(0x1f8) & 2) && !(BB(0x1f8) & 1))) &&
        fabs(BF(0x80)) > DAT_0059a455)
        return 1;
    if (BI(0xa0) == 2)
        return rbody_corners_below_ground(body);
    x = fabs(BF(0x7c)) * DAT_0059a45d;
    y = fabs(BF(0x80)) * DAT_0059a45d;
    z = fabs(BF(0x84)) * DAT_0059a45d;
    hx = BF(0x90);
    hy = BF(0x94);
    hz = BF(0x98);
    v1 = math_atan2(z * hy, y * hz);
    v2 = math_atan2(x * hy, y * hx);
    v3 = math_atan2(y * hz, z * hy);
    v4 = math_atan2(x * hz, z * hx);
    v5 = math_atan2(y * hx, x * hy);
    v6 = math_atan2(z * hx, x * hz);

#define GE(v) (fabs(v) >= DAT_0059a465)
    switch ((unsigned int)BI(0xa0)) {
    case 1:
        if (!GE(v1) && !GE(v2))
            return 1;
        if (GE(v5))
            return 0;
        if (!GE(v6))
            return 1;
        return 0;
    case 3:
        if (!(hz > hx))
            return 0;
        if (!GE(v5) && !GE(v6))
            return 1;
        if (GE(v3))
            return 0;
        if (!GE(v4))
            return 1;
        return 0;
    default:
        if (!GE(v5) && !GE(v6))
            return 1;
        if (!GE(v1) && !GE(v2))
            return 1;
        if (GE(v3))
            return 0;
        if (!GE(v4))
            return 1;
        return 0;
    }
#undef GE
}

/* damp velocity (+0x14) and angular velocity (+0x58) in the ground frame (+0xa4): x/z of the
   velocity and y of the spin are scaled */
/* 0x4f39c0 */
void rbody_damp_velocity_in_ground_frame(void *body)
{
    float m[9], t[3];
    CC_F32 float a, b;

    if (BI(0xdc) <= 0x3e4ccccd && BF(0xb4) >= DAT_0059a46d && BS(0x1a4) == 0) {
        a = BF(0x2c) * DAT_0059a475;
        b = BF(0x2c);
        if (BB(5)) {
            a = a * DAT_0059a46d;
            b = b * DAT_0059a47d;
        }
        mat3_transpose(BP(0xa4), m);
        vec_mat3(t, BP(0x14), m);
        t[0] = t[0] * a;
        t[2] = t[2] * a;
        vec_mat3(BP(0x14), t, BP(0xa4));
        vec_mat3(t, BP(0x58), m);
        t[1] = t[1] * b;
        vec_mat3(BP(0x58), t, BP(0xa4));
    }
}

/* remember the last position that was on a drivable surface (+0xe4) */
/* 0x4f3bf0 */
void rbody_save_last_valid_pos(void *body)
{
    int surf;

    if (bworldsm_locate_pos_on_track(BP(8), BTP(0xf8)) != 0) {
        TrackPos *tp = BTP(0xf8);
        surf = SURF_OF(PFIELD(TrackPos, tp, quad_ptr), PFIELD(TrackPos, tp, cell_ptr));
        if (PFIELD(TrackPos, tp, quad_ptr) != 0 && surf != 0 && surf != 0xe && tp->edge_side == 0)
            memcpy(BP(0xe4), BP(8), 12);
    }
}

/* heading (turns*scale, rounded) of the track from node to node+1 */
/* 0x4f3c90 */
int rbody_scale_float_to_int(int node)
{
    int i1;
    CC_F32 float dx, dz;

    i1 = node + 1;
    if (!(i1 < g_track_node_count))
        i1 = i1 - g_track_node_count;
    dx = g_track_nodes[i1].pos[0] - g_track_nodes[node].pos[0];
    i1 = node + 1;
    if (!(i1 < g_track_node_count))
        i1 = i1 - g_track_node_count;
    dz = g_track_nodes[i1].pos[2] - g_track_nodes[node].pos[2];
    return cc_fistp(math_atan2(dx, dz) * DAT_0059a485);
}

/* ground point (+0xc8) and heading (+0xd4) of the current track node */
/* 0x4f3d60 */
void rbody_update_ground_point(void *body)
{
    Vec3f v;

    if (BB(4)) {
        v = bworldsm_get_node_frame(BTP(0xf8), (unsigned int *)BP(0xa4));
        memcpy(BP(0xc8), &v, 12);
        BI(0xd4) = rbody_scale_float_to_int(BI(0xf8));
    }
}

/* height of the body above the ground plane, -32000 when the plane is nearly vertical */
/* 0x4f3dd0 */
float rbody_height_above_ground_plane(void *body)
{
    CC_F32 float r;

    if (BI(0xb4) <= 0x3dcccccd)
        r = -32000.0f;
    else
        r = vmath_point_height_in_frame(BP(0xa4), BP(0xc8), BP(8));
    return r;
}

/* off the drivable surface: record an impact, put the body back at the last valid position */
/* 0x4f3e40 */
void rbody_restore_last_pos_when_offtrack(void *body)
{
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    int surf;
    CC_F32 float k;

    if (!BB(7)) {
        PCOPY(TrackPos, &tp, BP(0xf8));
        bworldsm_locate_pos_on_track(BP(8), (TrackPos *)&tp);
        surf = SURF_OF(PFIELD(TrackPos, &tp, quad_ptr), PFIELD(TrackPos, &tp, cell_ptr));
        if (PFIELD(TrackPos, &tp, quad_ptr) == 0 || surf == 0 || surf == 0xe || tp.edge_side != 0) {
            if ((BI(0x1ac) & 0x7fffffff) == 0) {
                k = DAT_0059a48d;
                BF(0x1ac) = vec3_length(BP(0x14)) * k;
                BI(0x1c8) = 0x30001;
                BPTR(0x1a8) = 0;
                memcpy(BP(0x1bc), BP(8), 12);
                BF(0x1b0) = -BF(0x14) * k * BF(0x20);
                BF(0x1b4) = -BF(0x18) * k * BF(0x20);
                BF(0x1b8) = -BF(0x1c) * k * BF(0x20);
            }
            memcpy(BP(8), BP(0xe4), 12);
            BI(0x14) = 0;
            BI(0x1c) = 0;
            if (BB(6) && (BB(0x1f9) & 2))
                aisync_resync_segment_from_lag((Car *)body);
        }
    }
}

/* lowest point of the box relative to the ground plane (shape 2: min corner depth) */
/* 0x4f3fc0 */
float rbody_calc_lowest_point_height(void *body)
{
    float up[3], pos[3], diff[3];
    CC_F32 float t1, t2, t3, d, r;
    int s1, s2, s3;

    if (BI(0xa0) == 2) {
        r = rbody_min_corner_depth(body);
        return r;
    }
    memcpy(up, BP(0xb0), 12);
    t1 = vec3_dot(up, BP(0x34)) * BF(0x90);
    t2 = vec3_dot(up, BP(0x40)) * BF(0x94);
    t3 = vec3_dot(up, BP(0x4c)) * BF(0x98);
    s1 = (0.0f > t1) ? 1 : -1;
    s2 = (0.0f > t2) ? 1 : -1;
    s3 = (0.0f > t3) ? 1 : -1;
    memcpy(pos, BP(8), 12);
    diff[0] = pos[0] - BF(0xc8);
    diff[1] = pos[1] - BF(0xcc);
    diff[2] = pos[2] - BF(0xd0);
    d = vec3_dot(up, diff);
    r = (double)s2 * t2 + (double)s1 * t1 + (double)s3 * t3 + d;
    return r;
}

/* load the ground basis (+0xa4), ground point and heading from the current track node */
/* 0x4f4130 */
void rbody_load_track_node_state(void *body)
{
    TrackNode *n;

    if (BB(4)) {
        rbody_save_last_valid_pos(body);
        if (BPTR(0x138) == 0 || (BI(0x144) == 0 && BS(0x140) != 0)) {
            n = &g_track_nodes[BI(0xf8)];
            BF(0xa4) = n->right[0];
            BF(0xa8) = n->right[1];
            BF(0xac) = n->right[2];
            BF(0xb0) = n->up[0];
            BF(0xb4) = n->up[1];
            BF(0xb8) = n->up[2];
            BF(0xbc) = n->forward[0];
            BF(0xc0) = n->forward[1];
            BF(0xc4) = n->forward[2];
            memcpy(BP(0xc8), n->pos, 12);
            BI(0xd4) = rbody_scale_float_to_int(BI(0xf8));
        }
        BI(0x1d4) = 1;
        BI(0x1d8) = BI(0x1d4) & 0x1f;
    }
}

/* refresh weather flag, last valid position, ground point and surface type */
/* 0x4f4310 */
void rbody_update_ground_state(void *body)
{
    unsigned int surf;

    if (BB(4)) {
        if (g_opt_dir == 0) {
            BI(0xe0) = 0;
        } else {
            BI(0xe0) = weather_get_type();
            if (bworldsm_node_side_test_obj(BP(8), BI(0xf8), BTP(0xf8)) != 0)
                BI(0xe0) = 0;
        }
        rbody_save_last_valid_pos(body);
        if (BS(0x142) != 0)
            rbody_update_ground_point(body);
        if (BPTR(0x138) == 0)
            surf = 1;
        else
            surf = (*(unsigned char **)PSLOT(Car, body, 0x13c))[8];
        BI(0x1d4) = surf;
        BI(0x1d8) = BI(0x1d4) & 0x1f;
    }
}

/* body axes (+0x34) = ground basis (+0xa4), with the x and z rows negated when flip */
/* 0x4f43f0 */
void rbody_set_axes_from_orient(void *body, int flip)
{
    if (flip == 0) {
        memcpy(BP(0x34), BP(0xa4), 36);
    } else {
        BF(0x34) = -BF(0xa4);
        BF(0x38) = -BF(0xa8);
        BF(0x3c) = -BF(0xac);
        BF(0x40) = BF(0xb0);
        BF(0x44) = BF(0xb4);
        BF(0x48) = BF(0xb8);
        BF(0x4c) = -BF(0xbc);
        BF(0x50) = -BF(0xc0);
        BF(0x54) = -BF(0xc4);
    }
}

/* same as rbody_set_axes_from_orient, destination +0x148 (heading basis) */
/* 0x4f44c0 */
void rbody_set_axes2_from_orient(void *body, int flip)
{
    if (flip == 0) {
        memcpy(BP(0x148), BP(0xa4), 36);
    } else {
        BF(0x148) = -BF(0xa4);
        BF(0x14c) = -BF(0xa8);
        BF(0x150) = -BF(0xac);
        BF(0x154) = BF(0xb0);
        BF(0x158) = BF(0xb4);
        BF(0x15c) = BF(0xb8);
        BF(0x160) = -BF(0xbc);
        BF(0x164) = -BF(0xc0);
        BF(0x168) = -BF(0xc4);
    }
}

/* put the body on a track node at the lateral/vertical offset `offset` (in the node frame) */
/* 0x4f4590 */
void rbody_place_on_track_node(void *body, int node, float *offset, int flip)
{
    TrackNode *n;
    float t[9];
    CC_F32 float loc[3];

    bworldsm_init_track_pos(node, BTP(0xf8));
    BI(0xf4) = node;
    n = &g_track_nodes[node];
    BF(0xa4) = n->right[0];
    BF(0xa8) = n->right[1];
    BF(0xac) = n->right[2];
    BF(0xb0) = n->up[0];
    BF(0xb4) = n->up[1];
    BF(0xb8) = n->up[2];
    BF(0xbc) = n->forward[0];
    BF(0xc0) = n->forward[1];
    BF(0xc4) = n->forward[2];
    vmath_vec3_normalize(BP(0xa4));
    vmath_vec3_normalize(BP(0xb0));
    vmath_vec3_normalize(BP(0xbc));
    mat3_transpose(BP(0xa4), t);
    BF(0x1a0) = offset[0];
    loc[0] = vec3_dot(offset, t);
    loc[1] = vec3_dot(offset, t + 3);
    loc[2] = vec3_dot(offset, t + 6);
    n = &g_track_nodes[node];
    BF(8) = n->pos[0] + loc[0];
    BF(0xc) = n->pos[1] + loc[1];
    BF(0x10) = n->pos[2] + loc[2];
    memcpy(BP(0xe4), BP(8), 12);
    rbody_update_ground_state(body);
    rbody_update_ground_point(body);
    rbody_set_axes_from_orient(body, flip);
    rbody_set_axes2_from_orient(body, flip);
    BI(0x7c) = 0;
    BI(0x80) = 0x3f800000;
    BI(0x84) = 0;
    BF(0xd8) = g_track_nodes[node].pos[1];
    BF(0xdc) = rbody_calc_lowest_point_height(body);
    BF(0xc) = BF(0xc) - BF(0xdc);
    BI(0xdc) = 0;
    if (BPTR(0x138) == 0)
        BI(0x1d4) = 1;
    else
        BI(0x1d4) = (*(unsigned char **)PSLOT(Car, body, 0x13c))[8];
    BI(0x1d8) = BI(0x1d4) & 0x1f;
}

/* reset velocities, impact data and flags */
/* 0x4f48d0 */
void rbody_reset_state(void *body)
{
    BI(0x14) = 0;
    BI(0x18) = 0;
    BI(0x1c) = 0;
    BI(0x58) = 0;
    BI(0x5c) = 0;
    BI(0x60) = 0;
    BI(0x7c) = 0;
    BI(0x80) = 0x3f800000;
    BI(0x84) = 0;
    BS(0x1a4) = 0;
    BB(0x1a6) = 0;
    BI(0x1d4) = 1;
    BI(0x1d8) = BI(0x1d4);
    BI(0xdc) = 0;
    BI(0x1a0) = 0;
    BI(0x1ac) = 0;
    memcpy(BP(0x1b0), (((unsigned int *)&g_zero_vec)), 12);
    BPTR(0x1a8) = 0;
    BI(0x1c8) = 0;
    BI(0x1cc) = 0;
    BI(0x1d0) = 0;
    BB(0x88) = 0;
    BB(4) = 1;
    BB(5) = 0;
    BI(0x8c) = 0;
}

/* init a body: id, shape (0/1/3 box-like, 2 flat), half extents, mass, inertia tensor and inverse */
/* 0x4f4a20 */
void rbody_init(void *body, int id, float mass, float hx, float hy, float hz, int shape, int sel, float f)
{
    CC_F32 float a, b, c;

    memclear(body, 0x1dc); PCLEARED_RANGE(Car, body, 0, 0x1dc);
    BI(0) = id;
    BI(0xa0) = shape;
    BI(0x30) = sel;
    BF(0x28) = f;
    BF(0x90) = hx;
    BF(0x94) = hy;
    BF(0x98) = hz;
    BF(0x9c) = vec3_length(BP(0x90));
    BI(0x2c) = 0x3f7ae148;
    BF(0x20) = mass;
    if ((BI(0x20) & 0x7fffffff) == 0)
        BI(0x20) = 0x447a0000;
    BF(0x24) = 1.0 / BF(0x20);
    a = hx * hx * DAT_0059a495;
    b = hy * hy * DAT_0059a495;
    c = hz * hz * DAT_0059a495;
    switch (shape) {
    case 0:
    case 1:
    case 3:
        BF(0x64) = (BF(0x20) * DAT_0059a49d) * (b + c);
        BF(0x68) = (BF(0x20) * DAT_0059a49d) * (a + c);
        BF(0x6c) = (DAT_0059a49d * BF(0x20)) * (a + b);
        break;
    case 2:
        BF(0x64) = (c * DAT_0059a4a5 + b * DAT_0059a4a9) * (BF(0x20) * DAT_0059a4ad);
        BF(0x68) = (BF(0x20) * DAT_0059a4b1) * (a + c);
        BF(0x6c) = (DAT_0059a4a5 * a + DAT_0059a4a9 * b) * (DAT_0059a4ad * BF(0x20));
        break;
    }
    BF(0x70) = 1.0 / BF(0x64);
    BF(0x74) = 1.0 / BF(0x68);
    BF(0x78) = 1.0 / BF(0x6c);
    BPTR(0x138) = 0;
    rbody_reset_state(body);
}

/* orthonormal heading basis at +0x148 from the body axes and the ground up vector `dir`;
   up_y is the up vector's local y (+0x80), compared as an int like the original does */
/* 0x4f4c00 */
void rbody_build_heading_basis(void *body, float *dir, float up_y)
{
    int flag = 0;
    int bits = SIGNBIT(up_y);

    if (BB(6) && (BB(0x1f8) & 4))
        flag = 1;
    if (bits > 0x3f666666 && flag == 0) {
        memcpy(BP(0x148), BP(0x34), 36);
        BF(0x154) = dir[0];
        BF(0x158) = dir[1];
        BF(0x15c) = dir[2];
        return;
    }
    BF(0x154) = dir[0];
    BF(0x158) = dir[1];
    BF(0x15c) = dir[2];
    if (bits < 0x3f000000 && fabs(vec3_dot(BP(0x34), dir)) > DAT_0059a4b5) {
        vec3_cross(BP(0x154), BP(0x4c), BP(0x148));
        vmath_vec3_normalize(BP(0x148));
        vec3_cross(BP(0x148), BP(0x154), BP(0x160));
        vmath_vec3_normalize(BP(0x160));
    } else {
        vec3_cross(BP(0x34), BP(0x154), BP(0x160));
        vmath_vec3_normalize(BP(0x160));
        vec3_cross(BP(0x154), BP(0x160), BP(0x148));
        vmath_vec3_normalize(BP(0x148));
    }
}

/* four box corner points (+0x16c..0x198) from the half extents and the heading basis */
/* 0x4f4d90 */
void rbody_calc_corner_points(void *body)
{
    CC_F32 float sz[3], sx[3], u[3];
    float ctr[3];
    CC_F32 float p[3];
    float pos[3];
    CC_F32 double td;

    sz[0] = BF(0x160) * BF(0x98);
    sz[1] = BF(0x164) * BF(0x98);
    sz[2] = BF(0x168) * BF(0x98);
    sx[0] = BF(0x148) * BF(0x90);
    sx[1] = BF(0x14c) * BF(0x90);
    sx[2] = BF(0x150) * BF(0x90);
    if (BI(0x80) > 0x3f4ccccd) {
        td = -(double)BF(0x94) - BF(0xdc);
        u[0] = BF(0xb0) * td;
        u[1] = BF(0xb4) * td;
        u[2] = BF(0xb8) * td;
        memcpy(pos, BP(8), 12);
        ctr[0] = pos[0] + u[0];
        ctr[1] = pos[1] + u[1];
        ctr[2] = pos[2] + u[2];
    } else {
        memcpy(ctr, BP(8), 12);
        ctr[1] = BF(0xd8);
    }
    p[0] = ctr[0] + sz[0];
    p[1] = ctr[1] + sz[1];
    p[2] = ctr[2] + sz[2];
    BF(0x16c) = p[0] - sx[0];
    BF(0x170) = p[1] - sx[1];
    BF(0x174) = p[2] - sx[2];
    BF(0x178) = p[0] + sx[0];
    BF(0x17c) = p[1] + sx[1];
    BF(0x180) = p[2] + sx[2];
    p[0] = ctr[0] - sz[0];
    p[1] = ctr[1] - sz[1];
    p[2] = ctr[2] - sz[2];
    BF(0x184) = p[0] - sx[0];
    BF(0x188) = p[1] - sx[1];
    BF(0x18c) = p[2] - sx[2];
    BF(0x190) = p[0] + sx[0];
    BF(0x194) = p[1] + sx[1];
    BF(0x198) = p[2] + sx[2];
}

/* test the 8 world-space box corners against the track surface; resolve plane contacts.
   Returns 1 when a contact was resolved. */
/* 0x4f4f90 */
unsigned int rbody_collide_corners_with_ground(void *body)
{
    float corners[42], world[24], d[3], vtx[3];
    CC_F32 float depth;
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    unsigned int hit = 0;
    int i, surf;
    float *m = BP(0x34), *p = BP(8), *c, *w;

    collide_get_box_corners(body, corners);
    for (i = 0; i < 8; i++) {
        PCOPY(TrackPos, &tp, BP(0xf8));
        c = &corners[i * 3];
        w = &world[i * 3];
        w[0] = c[0] * m[0] + c[1] * m[3] + c[2] * m[6] + p[0];
        w[1] = c[0] * m[1] + c[1] * m[4] + c[2] * m[7] + p[1];
        w[2] = c[0] * m[2] + c[1] * m[5] + c[2] * m[8] + p[2];
        bworldsm_locate_pos_on_track(w, (TrackPos *)&tp);
        surf = SURF_OF(PFIELD(TrackPos, &tp, quad_ptr), PFIELD(TrackPos, &tp, cell_ptr));
        if (PFIELD(TrackPos, &tp, quad_ptr) == 0 || tp.edge_side != 0 || surf == 0 || surf == 0xe)
            continue;
        memcpy(vtx, PFIELD(TrackPos, &tp, quad_v0), 12);
        d[0] = w[0] - vtx[0];
        d[1] = w[1] - vtx[1];
        d[2] = w[2] - vtx[2];
        depth = vec3_dot(d, &tp.quad_param_0);
        if (0.0f > depth) {
            if (collide_resolve_plane_contact(body, w, &tp.quad_param_0, vtx,
                                              (&g_surface_restitution)[BI(0x1d8)]) != 0)
                hit = 1;
        }
    }
    return hit;
}

/* signed distances of 5 box points above the track plane into out[5] (zeros when off the road).
   The original's return value is junk (out, or 4 after the loop); reproduced. */
/* 0x4f51a0 */
float *rbody_get_corner_depths(void *body, float *out)
{
    float corners[42], world[42], d[3];
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    int i;

    PCOPY(TrackPos, &tp, BP(0xf8));
    collide_get_box_corners(body, corners);
    mat3_xform_vec3_array_add(5, corners, BP(0x34), BP(8), world);
    if (PFIELD(TrackPos, &tp, quad_ptr) == 0 || tp.edge_side != 0) {
        out[4] = 0.0f;
        out[3] = 0.0f;
        out[2] = 0.0f;
        out[1] = 0.0f;
        out[0] = 0.0f;
        return out;
    }
    for (i = tp.edge_side; i < 5; i++) {
        d[0] = world[i * 3] - PFIELD(TrackPos, &tp, quad_v0)[0];
        d[1] = world[i * 3 + 1] - PFIELD(TrackPos, &tp, quad_v0)[1];
        d[2] = world[i * 3 + 2] - PFIELD(TrackPos, &tp, quad_v0)[2];
        out[i] = vec3_dot(d, &tp.quad_param_0);
    }
    return (float *)(uintptr_t)(i - 1);
}

/* minimum of the 5 corner depths */
/* 0x4f52c0 */
float rbody_min_corner_depth(void *body)
{
    float d[5];
    CC_F32 float m;
    int i;

    rbody_get_corner_depths(body, d);
    m = d[0];
    for (i = 1; i < 5; i++) {
        if (!(d[i] >= m))
            m = d[i];
    }
    return m;
}

/* 1 when the corners (or two neighbouring corners) are below the threshold */
/* 0x4f5320 */
unsigned int rbody_corners_below_ground(void *body)
{
    float d[5];

    rbody_get_corner_depths(body, d);
#define LT(x) (!((double)(x) >= DAT_0059a4bd))
    if (LT(d[0]) && LT(d[1]) && LT(d[2]) && LT(d[3]))
        return 1;
    if (!LT(d[4]))
        return 0;
    if (LT(d[0]) && LT(d[1]))
        return 1;
    if (LT(d[1]) && LT(d[2]))
        return 1;
    if (LT(d[2]) && LT(d[3]))
        return 1;
    if (LT(d[3]) && LT(d[0]))
        return 1;
    return 0;
#undef LT
}

/* probe the ground ahead of the body, blend the ground frame, bounce the vertical velocity and
   correct the spin when the box is tilted; n = ground up vector (by value) */
/* 0x4f5480 */
void rbody_resolve_ground_contact(void *body, float nx, float ny, float nz)
{
    float m[9], mt[9], mf[9], vn[3], ax[3], bv[3], s[3], probe[3], nrm[3], t[3];
    CC_F32 float sign = 0.0f, da, dc, g, d;
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    int surf, flag = 0;
    CC_F32 float f0, f1, f2;

    memcpy(m, BP(0xa4), 36);
    memcpy(vn, BP(0x14), 12);
    vmath_vec3_normalize(vn);
    ax[0] = BF(0x34) * BF(0x90);
    ax[1] = BF(0x38) * BF(0x90);
    ax[2] = BF(0x3c) * BF(0x90);
    bv[0] = BF(0x4c) * BF(0x98);
    bv[1] = BF(0x50) * BF(0x98);
    bv[2] = BF(0x54) * BF(0x98);
    s[0] = vec3_dot(vn, ax);
    s[1] = -BF(0x94);
    s[2] = vec3_dot(vn, bv);
    vec_mat3(s, s, BP(0x34));
    probe[0] = BF(8) + s[0] + BF(0x14) * DAT_0059a4c5;
    probe[1] = BF(0xc) + s[1] + BF(0x18) * DAT_0059a4c5;
    probe[2] = BF(0x10) + s[2] + BF(0x1c) * DAT_0059a4c5;
    PCOPY(TrackPos, &tp, BP(0xf8));
    bworldsm_locate_pos_on_track(probe, (TrackPos *)&tp);
    surf = SURF_OF(PFIELD(TrackPos, &tp, quad_ptr), PFIELD(TrackPos, &tp, cell_ptr));
    if (PFIELD(TrackPos, &tp, quad_ptr) != 0 && tp.quad_changed != 0 && surf != 0 && surf != 0xe && tp.edge_side == 0) {
        Vec3f nf = bworldsm_get_node_frame((TrackPos *)&tp, (unsigned int *)mf);
        (void)nf;
        nrm[0] = mf[3];
        nrm[1] = mf[4];
        nrm[2] = mf[5];
        g = 1.0 - fabs(ny - nrm[1]);
        d = vec3_dot(BP(0x14), nrm);
        if (!(g >= DAT_00676134) && 0.0f > d && ny > nrm[1]) {
            nrm[1] = 0.0f;
            vmath_vec3_normalize(nrm);
            collide_body_vs_plane(body, nrm, probe, BF(0x19c) * DAT_0059a4c5,
                                  (&g_surface_restitution)[BI(0x1d8)]);
        } else {
            mat3_slerp(BP(0xa4), mf, 0.5f, m);
        }
    }
    if (BF(0xdc) <= 0.0f) {
        nx = m[3];
        ny = m[4];
        nz = m[5];
        f0 = nx * -BF(0xdc);
        f1 = ny * -BF(0xdc);
        f2 = nz * -BF(0xdc);
        BF(8) = BF(8) + f0;
        BF(0xc) = BF(0xc) + f1;
        BF(0x10) = BF(0x10) + f2;
        BI(0xdc) = 0;
        mat3_transpose(m, mt);
        vec_mat3(t, BP(0x14), mt);
        if (!(t[1] >= DAT_00676138))
            t[1] = 0.0f;
        vec_mat3(BP(0x14), t, m);
    }
    if (BI(0xa0) == 2)
        return;
    if (!(fabs(BF(0x80)) > DAT_0059a4d5) && !(fabs(BF(0x7c)) > DAT_0059a4d5) &&
        !(fabs(BF(0x84)) > DAT_0059a4d5))
        return;
    if (fabs(BF(0x80)) > DAT_0059a4d5) {
        sign = (0.0f >= BF(0x80)) ? -1.0f : 1.0f;
        da = sign * BF(0x40) - nx;
        dc = nz - sign * BF(0x48);
    } else if (fabs(BF(0x7c)) > DAT_0059a4d5) {
        sign = (0.0f >= BF(0x7c)) ? -1.0f : 1.0f;
        da = sign * BF(0x34) - nx;
        dc = nz - sign * BF(0x3c);
    } else {
        sign = (0.0f >= BF(0x84)) ? -1.0f : 1.0f;
        da = sign * BF(0x4c) - nx;
        dc = nz - sign * BF(0x54);
    }
    if (fabs(da) > DAT_0059a4dd || fabs(dc) > DAT_0059a4dd)
        flag = 2;
    if (flag == 0) {
        BI(0x60) = 0;
        BI(0x58) = 0;
    } else {
        da = clamp_lo_hi(da, DAT_0059a4e9, DAT_0059a4e5);
        dc = clamp_lo_hi(dc, DAT_0059a4e9, DAT_0059a4e5);
        BF(0x60) = da;
        BF(0x58) = dc;
    }
}

/* impact against the ground: corner collision, suspension damping of the velocity, impact record */
/* 0x4f5b20 */
void rbody_resolve_impact(Car *body, float *normal)
{
    CC_F32 float d, k, kc;
    float t[3], mt[9];
    CC_F32 float u1[3], u2[3];
    char *perf;

    d = vec3_dot(BP(0x14), normal);
    if (0.0f > d && rbody_collide_corners_with_ground(body) != 0) {
        BI(0xdc) = 0;
        if (BB(6) && BF(0x80) > DAT_0059a4ed) {
            perf = (char *)body->perf;
            if (perf != 0) {
                k = 0.0f;
                if (g_conntype > 1 || g_trackmode == 1 || g_trackmode == 4 || g_trackmode == 2)
                    k = *(float *)(perf + 0x298) * DAT_0059a4f5;
                else
                    k = *(float *)((char *)body->setup + 0x4c) * DAT_0059a4f5 * *(float *)(perf + 0x298);
                k = (BF(0x558) + BF(0x55c) + BF(0x560) + BF(0x564)) * DAT_0059a4fd * DAT_0059a505 + k;
                kc = k;
                if (!(kc >= 0.0f))
                    kc = 0.0f;
                else if (kc > DAT_0059a50d)
                    kc = DAT_0059a50d;
                k = kc + DAT_0059a511;
                mat3_transpose(BP(0xa4), mt);
                vec_mat3(t, BP(0x14), mt);
                t[1] = t[1] * k;
                vec_mat3(BP(0x14), t, BP(0xa4));
                BF(0x58) = BF(0x58) * k;
                BF(0x5c) = BF(0x5c) * k;
                BF(0x60) = BF(0x60) * k;
            }
            BF(0x1ac) = fabs(d) * DAT_0059a515;
            BI(0x1c8) = BI(0x1d8) | 0x10000;
            BPTR(0x1a8) = 0;
            u1[0] = BF(0x40) * (BF(0x94) * DAT_0059a51d);
            u1[1] = BF(0x44) * (BF(0x94) * DAT_0059a51d);
            u1[2] = BF(0x48) * (BF(0x94) * DAT_0059a51d);
            u2[0] = BF(0x4c) * (BF(0x98) * DAT_0059a51d);
            u2[1] = BF(0x50) * (BF(0x98) * DAT_0059a51d);
            u2[2] = BF(0x54) * (BF(0x98) * DAT_0059a51d);
            BF(0x1bc) = BF(8) - u2[0];
            BF(0x1c0) = BF(0xc) - u2[1];
            BF(0x1c4) = BF(0x10) - u2[2];
            BF(0x1bc) = BF(0x1bc) - u1[0];
            BF(0x1c0) = BF(0x1c0) - u1[1];
            BF(0x1c4) = BF(0x1c4) - u1[2];
        }
    }
    d = vec3_dot(BP(0x14), normal);
    if (!(d >= DAT_00676138)) {
        if (fabs(BF(0x58)) >= DAT_0059a511 || fabs(BF(0x60)) >= DAT_0059a511 ||
            rbody_is_settled_on_ground(body) == 0 || !(0.0f >= BF(0xdc))) {
            if (BB(6) && BF(0x80) > DAT_0059a4ed) {
                BF(0x510) = BF(0x5c) * DAT_0059a525;
                BF(0x514) = DAT_0059a525 * BF(0x5c);
            }
        } else {
            BS(0x1a4) = 0;
            if (BB(6))
                carupd_reset_idle_shake(body);
        }
    }
}

/* clamp the angular velocity components (+0x58..0x60) */
/* 0x4f5f20 */
void rbody_clamp_angular_velocity(void *body)
{
    BF(0x58) = clamp_lo_hi(BF(0x58), DAT_0059a531, DAT_0059a52d);
    BF(0x5c) = clamp_lo_hi(BF(0x5c), DAT_0059a531, DAT_0059a52d);
    BF(0x60) = clamp_lo_hi(BF(0x60), DAT_0059a531, DAT_0059a52d);
}

/* if the body is below the track floor height of its node, collide it with the floor plane */
/* 0x4f5fd0 */
void rbody_check_ground_penetration(void *body)
{
    CC_F32 float h = 0.0f;
    float n[3], pt[3];
    int node = BI(0xf8);

    if (BI(0x1cc) == 0) {
        if (bworldsm_node_side_test_obj(BP(8), node, BTP(0xf8)) != 0) {
            h = ((*(float * *)&g_node_heights))[node];
            memcpy(n, BP(0xb0), 12);
            n[0] = -n[0];
            n[1] = -n[1];
            n[2] = -n[2];
            if (BF(0xd8) + h < BF(0xc)) {
                memcpy(pt, BP(0xc8), 12);
                pt[1] = pt[1] + h;
                collide_body_vs_plane(body, n, pt, 0.0f, DAT_005b0974);
                rbody_clamp_angular_velocity(body);
            }
        }
    }
}

/* downforce along the body's forward axis and low-speed air drag on x/z while airborne */
/* 0x4f60a0 */
void rbody_apply_damping_and_wheelie_limits(Car *body)
{
    CC_F32 float k, m, d;
    float t[3], tm[9], av[3], ax[3], ay[3], az[3];
    CC_F32 float l0, l1, l2, px, pz, tmp;

    if (BB(6) && body->perf != 0) {
        if (!(BB(0x1f8) & 0x10) && BF(0x80) > DAT_0059a535 && BI(0x19c) > 0x41200000) {
            k = *(float *)((char *)body->perf + 0x204);
            if ((BI(0x578) & 0x7fffffff) != 0) {
                m = 1.0 - BF(0x578) * DAT_0059a53d;
                k = k * m;
            }
            d = vec3_dot(BP(0x14), BP(0x4c));
            if (BB(0x1f9) & 2)
                k = k * DAT_0059a545;
            mat3_transpose(BP(0x34), tm);
            vec_mat3(t, BP(0x14), tm);
            if (!(0.0f >= d))
                t[1] = t[1] - k * d;
            vec_mat3(BP(0x14), t, BP(0x34));
        }
        if (BS(0x1a4) != 0) {
            memcpy(av, BP(0x14), 12);
            l0 = bits_to_float(0x3b83126f);
            l1 = bits_to_float(0x3bc49ba6);
            if (BB(0x1f8) & 0x10)
                l2 = bits_to_float(0x3b83126f);
            else
                l2 = bits_to_float(0x3b03126f);
            memcpy(ax, BP(0x34), 12);
            memcpy(ay, BP(0x40), 12);
            memcpy(az, BP(0x4c), 12);
            ax[0] = fabs(ax[0]);
            ax[1] = fabs(ax[1]);
            ax[2] = fabs(ax[2]);
            ay[0] = fabs(ay[0]);
            ay[1] = fabs(ay[1]);
            ay[2] = fabs(ay[2]);
            az[0] = fabs(az[0]);
            az[1] = fabs(az[1]);
            az[2] = fabs(az[2]);
            px = (l1 * ay[0] + l0 * ax[0] + l2 * az[0]) * (av[0] * av[0]) * DAT_0059a54d;
            pz = (l1 * ay[2] + l0 * ax[2] + l2 * az[2]) * (av[2] * av[2]) * DAT_0059a54d;
            if (0.0f >= BF(0x14))
                tmp = px;
            else
                tmp = -px;
            BF(0x14) = BF(0x14) + tmp;
            if (0.0f >= BF(0x1c))
                tmp = pz;
            else
                tmp = -pz;
            BF(0x1c) = BF(0x1c) + tmp;
        }
    }
}

/* heading basis + corner points, then the signed offset along the node's right vector (+0x1a0).
   The original reads right[0] three times (bug reproduced). */
/* 0x4f63d0 */
void rbody_update_basis_and_corners(void *body)
{
    float up[3], npos[3], d[3], r[3];

    if (BB(4)) {
        memcpy(up, BP(0xb0), 12);
        rbody_build_heading_basis(body, up, BF(0x80));
        rbody_calc_corner_points(body);
        memcpy(npos, g_track_nodes[BI(0xf8)].pos, 12);
        d[0] = BF(8) - npos[0];
        d[1] = BF(0xc) - npos[1];
        d[2] = BF(0x10) - npos[2];
        r[0] = g_track_nodes[BI(0xf8)].right[0];
        r[1] = g_track_nodes[BI(0xf8)].right[0];
        r[2] = g_track_nodes[BI(0xf8)].right[0];
        BF(0x1a0) = vec3_dot(d, r);
    }
}

/* per-frame update of one body: damping, ground checks, forces, contact resolution */
/* 0x4f64e0 */
void rbody_step(void *body)
{
    float up[3], up2[3];
    CC_F32 float k, a0, a1, a2;
    CC_F32 float v1[3], v2[3], v3[3];

    if (g_frame_start > g_frame_tick)
        return;
    if (BB(4) == 0)
        return;
    rbody_apply_damping_and_wheelie_limits((Car *)body);
    BF(0xd8) = rbody_height_above_ground_plane(body);
    if (BB(7) == 0)
        rbody_check_ground_penetration(body);
    BF(0xdc) = rbody_calc_lowest_point_height(body);
    memcpy(up, BP(0xb0), 12);
    if (BS(0x1a4) == 0) {
        if (rbody_is_settled_on_ground((Car *)body) == 0 || !((double)up[1] >= DAT_0059a555))
            BS(0x1a4) = BS(0x1a4) + 1;
    }
    BF(0x19c) = cc_sqrt((double)BF(0x1c) * BF(0x1c) + (double)BF(0x14) * BF(0x14));
    if (BS(0x1a4) != 0) {
        if ((*(int *)&g_flags_d30) & 8)
            BF(0x18) = BF(0x18) + DAT_0059a55d;
        else
            BF(0x18) = BF(0x18) + DAT_0059a561;
    } else if (BB(5) == 0) {
        k = DAT_0059a561;
        a0 = BF(0x14c) * k;
        a1 = BF(0x158) * k;
        a2 = BF(0x164) * k;
        v1[0] = BF(0x148) * a0;
        v1[1] = BF(0x14c) * a0;
        v1[2] = BF(0x150) * a0;
        v2[0] = BF(0x154) * a1;
        v2[1] = BF(0x158) * a1;
        v2[2] = BF(0x15c) * a1;
        v3[0] = BF(0x160) * a2;
        v3[1] = BF(0x164) * a2;
        v3[2] = BF(0x168) * a2;
        BF(0x14) = BF(0x14) + v2[0];
        BF(0x18) = BF(0x18) + v2[1];
        BF(0x1c) = BF(0x1c) + v2[2];
        if (!(up[1] >= DAT_00676134)) {
            BF(0x14) = v1[0] + v3[0] + BF(0x14);
            BF(0x18) = v1[1] + v3[1] + BF(0x18);
            BF(0x1c) = v1[2] + v3[2] + BF(0x1c);
        } else if (BI(0x80) > 0x3f666666) {
            BF(0x14) = BF(0x14) + v3[0];
            BF(0x18) = BF(0x18) + v3[1];
            BF(0x1c) = BF(0x1c) + v3[2];
        }
    }
    BB(0x1a6) = 0;
    if (BI(0xdc) < 0x3f19999a) {
        if (BS(0x1a4) == 0) {
            memcpy(up2, up, 12);
            rbody_resolve_ground_contact(body, up2[0], up2[1], up2[2]);
        } else {
            if (BB(6) && (BB(0x1f8) & 4))
                cardyn_update_local_velocity((Car *)body);
            rbody_resolve_impact((Car *)body, up);
        }
    } else {
        if (BS(0x1a4) == 0)
            BB(0x1a6) = 1;
        BS(0x1a4) = BS(0x1a4) + 1;
        rbody_clamp_angular_velocity(body);
    }
    if (BB(7) == 0)
        rbody_update_basis_and_corners(body);
}

/* height of the body above the plane of its track node */
/* 0x4f67d0 */
float rbody_height_over_track_node(void *body)
{
    float p[3], d[3];

    memcpy(p, g_track_nodes[BI(0xf8)].pos, 12);
    d[0] = BF(8) - p[0];
    d[1] = BF(0xc) - p[1];
    d[2] = BF(0x10) - p[2];
    return vec3_dot(BP(0xa4), d);
}

/* pos += vel * dt */
/* 0x4f6850 */
void rbody_integrate_position(void *body)
{
    if (BB(4)) {
        BF(8) = BF(0x14) * DAT_0059a565 + BF(8);
        BF(0xc) = BF(0x18) * DAT_0059a565 + BF(0xc);
        BF(0x10) = DAT_0059a565 * BF(0x1c) + BF(0x10);
    }
}

/* |slot| > |lim| -> slot = +-lim (the x87 idiom of the original) */
#define LIMIT_TO(slot, lim) do { float l_ = (lim); float al_ = fabs(l_); \
    if (fabs(slot) > al_) slot = (0.0f >= (slot)) ? -l_ : l_; } while (0)

/* networked car (mode +0x800 is 2 or 6): steer position/velocity toward the received state */
/* 0x4f68b0 */
void rbody_integrate_position_remote(void *body)
{
    CC_F32 float dt, tx, ty, tz, dx, dy, dz, ax, az, dh, adh, nvx, nvz, spd, t;

    if ((BI(0x800) == 2 || BI(0x800) == 6) && !(BB(0x77f) & 8)) {
        dt = (double)(g_net_time - BI(0x778)) * DAT_0059a56d;
        tx = BF(0x7b0) * dt + BF(0x780);
        ty = BF(0x7b4) * dt + BF(0x784);
        tz = BF(0x7b8) * dt + BF(0x788);
        dx = tx - BF(8);
        dy = ty - BF(0xc);
        dz = tz - BF(0x10);
        BF(0x2d0) = dx * DAT_0059a575;
        DAT_005bd060 = 0x41800000;
        BF(0x2d8) = dz * DAT_0059a575;
        BF(0x2d4) = dy * DAT_0059a579;
        LIMIT_TO(BF(0x2d0), 10.0f);
        LIMIT_TO(BF(0x2d8), 10.0f);
        LIMIT_TO(BF(0x2d4), 3.0f);
        ax = (0.0f >= dx) ? -dx : dx;
        if (!(ax >= DAT_005bd064))
            BI(0x14) = *(int *)&BF(0x7b0);
        az = (0.0f >= dz) ? -dz : dz;
        if (!(az >= DAT_005bd064))
            BI(0x1c) = *(int *)&BF(0x7b8);
        dh = cc_sqrt((double)dz * dz + (double)dx * dx);
        adh = (0.0f >= dh) ? -dh : dh;
        if (!(adh >= DAT_005bd064) && !(fabs(dy) >= DAT_0059a57d))
            BI(0x18) = *(int *)&BF(0x7b4);
        if (fabs(dh) > DAT_0059a581 && BI(0x1cc) == 0)
            BI(0x1cc) = BI(0x1cc) + 2;
        BF(0x18) = BF(0x2d4) * DAT_0059a56d + BF(0x18);
        BF(0x18) = BF(0x18) + DAT_0059a585;
        if ((0.0f > BF(0x18)) != (0.0f > dy))
            BF(0x18) = dy;
        nvx = BF(0x14) + BF(0x2d0);
        nvz = BF(0x1c) + BF(0x2d8);
        spd = cc_sqrt((double)nvz * nvz + (double)nvx * nvx);
        if (SIGNBIT(spd) < 0x437a0000) {
            BF(0x14) = nvx;
            BF(0x1c) = nvz;
        } else {
            t = fabs(BF(0x14) + BF(0x2d0));
            if (fabs(BF(0x14)) > t)
                BF(0x14) = BF(0x2d0) + BF(0x14);
            t = fabs(BF(0x1c) + BF(0x2d8));
            if (fabs(BF(0x1c)) > t)
                BF(0x1c) = BF(0x2d8) + BF(0x1c);
        }
        LIMIT_TO(BF(0x14), 245.0f);
        LIMIT_TO(BF(0x18), 245.0f);
        LIMIT_TO(BF(0x1c), 245.0f);
        BF(8) = BF(0x14) * DAT_0059a56d + BF(8);
        BF(0xc) = BF(0x18) * DAT_0059a56d + BF(0xc);
        BF(0x10) = DAT_0059a56d * BF(0x1c) + BF(0x10);
        return;
    }
    rbody_integrate_position(body);
}

/* rotation matrix from three small angles (turns): rot_y, then rot_x, then rot_z; skipped when
   the total angle is tiny. *sum accumulates the total angle. Returns 1 when `out` was written. */
/* 0x4f6dd0 */
int rbody_build_rotation_from_angles(float *out, float a, float b, float c, float *sum)
{
    CC_F32 float ax, ay, az, total;
    float y[9], x[9], z[9], r1[9];

    ax = fabs(a);
    ay = fabs(b);
    az = fabs(c);
    total = ax + ay + az;
    if (SIGNBIT(total) < 0x37fba882)
        return 0;
    *sum = *sum + total;
    mat3_make_rot_y(y, b);
    if (SIGNBIT(ax) > 0x37fba882) {
        mat3_make_rot_x(x, a);
        mat3_mul(x, y, r1);
    } else {
        memcpy(r1, y, 36);
    }
    if (SIGNBIT(az) > 0x37fba882) {
        mat3_make_rot_z(z, c);
        mat3_mul(r1, z, out);
    } else {
        memcpy(out, r1, 36);
    }
    return 1;
}

/* rotate the body axes by angvel / substeps; renormalize every N calls */
/* 0x4f6ef0 */
void rbody_integrate_orientation(void *body, int substeps)
{
    float rot[9];
    CC_F32 float s;

    if (BB(4) && !(g_frame_start > g_frame_tick)) {
        if (substeps == 0x40)
            s = bits_to_float(0x3c800000);
        else if (substeps == 0x20)
            s = bits_to_float(0x3d000000);
        else
            s = 1.0f / (float)substeps; /* original divides an uninitialized stack slot (callers only pass 32/64) */
        if (rbody_build_rotation_from_angles(rot, BF(0x58) * s, BF(0x5c) * s, BF(0x60) * s, BP(0x8c)) != 0) {
            mat3_mul(BP(0x34), rot, BP(0x34));
            if (BF(0x8c) > DAT_0059a58d || (BB(0x88) = BB(0x88) - 1, BB(0x88) == 0)) {
                mat3_orthonormalize(BP(0x34), 10);
                BB(0x88) = (unsigned char)substeps;
                BI(0x8c) = 0;
            }
        }
        rbody_calc_up_in_local_axes(body);
    }
}

/* 0x4f7000 */
void rbody_integrate_orientation_32(void *body)
{
    rbody_integrate_orientation(body, 0x20);
}

/* 0x4f7020 */
void rbody_integrate_orientation_64(void *body)
{
    rbody_integrate_orientation(body, 0x40);
}

/* networked car: blend angvel and axes toward the received ones (+0x7bc, +0x78c), else normal */
/* 0x4f7040 */
void rbody_integrate_orientation_remote(void *body)
{
    CC_F32 float d0, d1, d2;

    if (BI(0x800) != 2 && BI(0x800) != 6) {
        rbody_integrate_orientation_64(body);
        return;
    }
    d0 = BF(0x7bc) - BF(0x58);
    d1 = BF(0x7c0) - BF(0x5c);
    d2 = BF(0x7c4) - BF(0x60);
    BF(0x58) = d0 * DAT_0059a595 + BF(0x58);
    BF(0x5c) = d1 * DAT_0059a595 + BF(0x5c);
    BF(0x60) = DAT_0059a595 * d2 + BF(0x60);
    /* (the original also computes three vec3_dot() of received axis vs. own axis and drops them) */
    mat3_slerp(BP(0x34), BP(0x78c), 0.06f, BP(0x34));
    mat3_orthonormalize(BP(0x34), 10);
}
