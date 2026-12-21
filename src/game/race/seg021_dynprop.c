/* seg021: dynamic props (dynprop_*): rigid bodies at 0x5cf3b0 (stride 0x224, count 0x5e05b0) with per-frame callbacks. */
#include "nfs4.h"
#include <math.h>
#include <string.h>

#define DYN_STRIDE      0x224

#define F(p, off)  (*(float *)((char *)(p) + (off)))
#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define BODY(i)    ((&g_dyn_bodies) + (i) * DYN_STRIDE)

/* ground state of every active body */
/* 0x430e60 */
int dynprop_cb_update_ground_state(int arg)
{
    int i;
    char *b;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] != 0)
            rbody_update_ground_state(b);
    }
    return arg;
}

/* step every active body, damp velocity in the ground frame, scale x/z velocity by 0.8 for shape 2 */
/* 0x430ed0 */
int dynprop_cb_step_bodies(int arg)
{
    int i;
    char *b;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] == 0)
            continue;
        rbody_step(b);
        if (*(short *)(b + 0x1a4) != 0)
            continue;
        rbody_damp_velocity_in_ground_frame(b);
        if (I32(b, 0xa0) == 2) {
            F(b, 0x58) = F(b, 0x58) * DAT_00592814;
            F(b, 0x60) = F(b, 0x60) * DAT_00592814;
        }
    }
    return arg;
}

/* apply the accumulated impulse (+0x1ac) of shape-2 bodies to +0x18 and +0x58, then clear accumulators */
/* 0x430f90 */
int dynprop_cb_apply_impulse_accum(int arg)
{
    int i;
    char *b;
    CC_F32 double acc;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] == 0)
            continue;
        if (I32(b, 0xa0) == 2) {
            acc = F(b, 0x1ac);
            if (acc > DAT_0059281c) {
                F(b, 0x18) = acc * DAT_00592824 + F(b, 0x18);
                if (0.0f > F(b, 0x58))
                    F(b, 0x58) = F(b, 0x58) - F(b, 0x1ac) * DAT_0059282c;
                else
                    F(b, 0x58) = F(b, 0x1ac) * DAT_0059282c + F(b, 0x58);
            }
        }
        I32(b, 0x1ac) = 0;
        *(void **)PSLOT_DATA(b + 0x1a8) = 0;   /* the other body of the last impact (pointer slot; the bodies are in the data block) */
        I32(b, 0x1c8) = 0;
    }
    return arg;
}

/* collide every active body */
/* 0x4310a0 */
int dynprop_cb_collide_bodies(int arg)
{
    int i;
    char *b;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] != 0)
            collide_update_car((Car *)b);
    }
    return arg;
}

/* integrate orientation of every active body */
/* 0x431110 */
int dynprop_cb_integrate_orientation(int arg)
{
    int i;
    char *b;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] != 0)
            rbody_integrate_orientation_32(b);
    }
    return arg;
}

/* integrate position of every active body */
/* 0x431180 */
int dynprop_cb_integrate_position(int arg)
{
    int i;
    char *b;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] != 0)
            rbody_integrate_position(b);
    }
    return arg;
}

/* wake sleeping (inactive) bodies near cars / other active bodies / world objects; when tick&7 != 0
   and nothing woke up, put still, slow bodies to sleep.
   Original quirk: if (tick & 7) == 0 the return value is the body count (stale EAX), not arg. */
/* 0x4311f0 */
int dynprop_cb_update_active_flags(int arg)
{
    int i, j, woke = 0;
    char *b, *o;
    CC_F32 float r;

    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        if (b[4] != 0)
            continue;
        for (j = 0; j < g_cdb_racer_count; j++) {
            Car *c = g_car_ptrs_all[j];
            r = F(b, 0x9c) + F(c, 0x9c);
            if (vmath_vec3_distance((float *)((char *)c + 8), (float *)(b + 8)) < r) {
                b[4] = 1;
                woke = 1;
            }
        }
        if (b[4] == 0) {
            int k;
            for (k = 0; k < g_dyn_count; k++) {
                char *ob = BODY(k);
                if (k == i || ob[4] == 0)
                    continue;
                r = F(b, 0x9c) + F(ob, 0x9c);
                if (vmath_vec3_distance((float *)(ob + 8), (float *)(b + 8)) < r) {
                    b[4] = 1;
                    woke = 1;
                }
            }
        }
        if (b[4] == 0) {
            int m;
            for (m = 0; m < g_obj_tbl_count; m++) {
                o = (*(char * *)&g_moving_objs) + m * PSIZE(MovingObj);
                if (*(void **)PSLOT(MovingObj, o, 0x5c) == 0)
                    continue;
                r = vec3_length((float *)(o + 0x38)) + F(b, 0x9c);
                if (vmath_vec3_distance((float *)(b + 8), (float *)o) < r) {
                    b[4] = 1;
                    woke = 1;
                }
            }
        }
    }

    if (((*(unsigned int *)&g_frame_tick) & 7) == 0)
        return g_dyn_count;
    if (woke == 0) {
        for (i = 0; i < g_dyn_count; i++) {
            b = BODY(i);
            if (b[4] == 0)
                continue;
            if (*(short *)(b + 0x1a4) != 0)
                continue;
            if (I32(b, 0x19c) < 0x3e19999a) {
                if (fabs(F(b, 0x5c)) < DAT_00592834 &&
                    fabs(F(b, 0x58)) < DAT_0059283c &&
                    fabs(F(b, 0x60)) < DAT_0059283c)
                    b[4] = 0;   /* original stores DH of +0x1a4 (== 0 here) */
            }
        }
    }
    return arg;
}

/* register the per-frame dynprop callbacks (cblist 0x853b94: six, cblist 0x853b90: integrate_position) */
/* 0x431490 */
void dynprop_register_callbacks(void)
{
    cblist_insert(g_sim_cblist_a, dynprop_cb_update_active_flags, 0, 0x32);
    cblist_insert(g_sim_cblist_a, dynprop_cb_update_ground_state, 0, 6);
    cblist_insert(g_sim_cblist_a, dynprop_cb_step_bodies, 0, 0x1e);
    cblist_insert(g_sim_cblist_a, dynprop_cb_collide_bodies, 0, 0x28);
    cblist_insert(g_sim_cblist_a, dynprop_cb_apply_impulse_accum, 0, 0x32);
    cblist_insert(g_sim_cblist_a, dynprop_cb_integrate_orientation, 0, 0x1e);
    cblist_insert(g_cblist, dynprop_cb_integrate_position, 0, 0x1e);
}

/* initialise a body from a spec record: pos(3) +0x0, mass +0xc, orient(9) +0x10, extents(3) +0x34,
   track node +0x40, shorts +0x44 (==2 -> v=2) / +0x46 (shape 0..3 selects damping factor and sel) */
/* 0x431550 */
void dynprop_init_body(void *body, void *spec)
{
    CC_F32 float f = 0.87f;      /* 0x3f5eb852 */
    int sel = 0, v = 0;
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    float vtx[3], off[3];
    char *s = (char *)spec;
    char *bd = (char *)body;
    unsigned short shape;
    int k;

    if (*(short *)(s + 0x44) == 2)
        v = 2;
    shape = *(unsigned short *)(s + 0x46);
    switch (shape) {
    case 0: f = 0.87f; sel = 0; break;
    case 1: f = 0.67f; sel = 2; break;       /* 0x3f2b851f */
    case 2: f = 0.75f; sel = 1; break;       /* 0x3f400000 */
    case 3: f = 0.8f;  sel = 3; break;       /* 0x3f4ccccd */
    default: break;
    }
    for (k = 0; k < 3; k++) I32(bd, 8 + 4 * k) = I32(s, 4 * k);
    F(bd, 0x20) = F(s, 0xc);
    for (k = 0; k < 9; k++) I32(bd, 0x34 + 4 * k) = I32(s, 0x10 + 4 * k);
    for (k = 0; k < 3; k++) I32(bd, 0x90 + 4 * k) = I32(s, 0x34 + 4 * k);

    rbody_init(bd, -2, F(bd, 0x20), F(bd, 0x90), F(bd, 0x94), F(bd, 0x98), v, sel, f);
    F(bd, 0x2c) = F(bd, 0x2c) * DAT_00592844;

    bworldsm_init_track_pos(I32(s, 0x40), (TrackPos *)&tp);
    bworldsm_locate_pos_on_track((float *)s, (TrackPos *)&tp);
    {
        char *node = (char *)g_track_nodes + tp.node * 0x54;
        for (k = 0; k < 3; k++) I32(vtx, 4 * k) = I32(node, 4 * k);
    }
    off[0] = F(s, 0) - vtx[0];
    off[1] = F(s, 4) - vtx[1];
    off[2] = F(s, 8) - vtx[2];
    rbody_place_on_track_node(bd, tp.node, off, 0);
    PCOPY(TrackPos, bd + 0xf8, &tp);   /* the body (in the data block) gets the TrackPos and its pointers */
    for (k = 0; k < 3; k++) I32(bd, 8 + 4 * k) = I32(s, 4 * k);
    for (k = 0; k < 9; k++) I32(bd, 0x34 + 4 * k) = I32(s, 0x10 + 4 * k);
    bd[6] = 0;
    bd[4] = 0;
}

/* initialise every dynprop body from the spec record stored at body+0x1dc */
/* 0x431730 */
void dynprop_init_all_bodies(void)
{
    int i;
    char *b;
    for (i = 0; i < g_dyn_count; i++) {
        b = BODY(i);
        dynprop_init_body(b, b + 0x1dc);
    }
}
