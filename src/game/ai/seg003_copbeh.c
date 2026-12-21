/* seg003: police behaviour (copbeh_*) and police helicopter behaviour (aiheli_*).
   Layouts (raw offsets; see the header of seg004.c for the order blocks / groups / roadblock slots):
   - cop order block (Car.cop_slot, table 0x5cb428 stride 0x14): +0 type, +2 seg (short), +4 len (short),
     +6 dir, +8 a (roadblock slot / group), +0xc b (group), +0x10 c (car).
   - pursuit group (Car.cop_group, table 0x5cb588 stride 0x68): +0 state (0 none, 1 chasing, 2 caught),
     +4 start time, +8 timer, +0xc time, +0x14 catch count, +0x18 best score, +0x24/+0x28/+0x2c/+0x30 counters,
     +0x38 cool-down, +0x3c member count, +0x40 members, +0x64 leader.
   - relation of cop and target (copbeh_compute_target_relation): 0x5cb414 target moves forward, 0x5cb418 target
     direction flag, 0x5cb41c segment delta (signed, towards the target), 0x5cb420 lane side (0/1/2),
     0x5cb424 target is ahead XOR direction. */
#include "nfs4.h"
#include <string.h>
#include <math.h>

#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define U32(p, off) (*(unsigned int *)((char *)(p) + (off)))
#define U8(p, off) (*(unsigned char *)((char *)(p) + (off)))
#define S16(p, off) (*(short *)((char *)(p) + (off)))
#define U16(p, off) (*(unsigned short *)((char *)(p) + (off)))
#define F32(p, off) (*(float *)((char *)(p) + (off)))
#define PP(p, off) (*(void **)PSLOT_DATA((char *)(p) + (off)))   /* object of the data block: group, order, copter */
#define FP(p, off) ((float *)((char *)(p) + (off)))
/* pointer fields read by raw offset (layout slots, symbols/ptr64/slots.tsv; spec R09b): PC/PCAR/PP of an object
   of the data block (the pursuit groups 0x5cb588, the order blocks 0x5cb428 and 0x5cbc44, the copters of the pool
   0x6818cc), through the mirror; CPP/CPC of a car, by PSLOT(Car) */
#define PC(p, off) (*(char **)PSLOT_DATA((char *)(p) + (off)))
#define PCAR(p, off) (*(Car **)PSLOT_DATA((char *)(p) + (off)))
#define CPP(c, off) (*(void **)PSLOT(Car, c, off))
#define CPC(c, off) (*(char **)PSLOT(Car, c, off))
#define HORDER(h) PC(h, 0x298)      /* helicopter: its order block (0x5cbc44 + i * 0xc) */
#define HTARGET(h) PCAR(h, 0x29c)   /* helicopter: the tracked racer */



#define CAR(x) ((Car *)(x))
#define NODES g_track_nodes
#define NODE_COUNT g_track_node_count

/* (car travels with the track direction flag): ((ai_flags & 0x200) == 0) == DAT_007c4cf0 */
#define DIR_MATCH(flags) ((((flags) & 0x200) == 0) == g_reverse_dir)
/* same on the byte 0x5a9 bit 1 test used by the older code */
#define DIR_MATCH9(c) ((((U8(c, 0x5a9)) & 2) == 0) == g_reverse_dir)

/* node + delta wrapped into [0, track_node_count) (one wrap step, like the original) */
static int wrap_node(int node, int delta)
{
    int n = node + delta;
    if (delta < 0) {
        if (n < 0)
            n += NODE_COUNT;
    } else if (n >= NODE_COUNT) {
        n -= NODE_COUNT;
    }
    return n;
}

/* ---------------------------------------------------------------------------------------------- */

/* clears the cop tables, binds a pursuit group to every racer and an order block to every cop */
/* 0x4013b0 */
void copbeh_level_init(void)
{
    int i, t;

    memset((void *)&DAT_005cb414, 0, 0x14);
    memset((void *)&DAT_005cb588, 0, 0x680);
    memset((void *)&DAT_005cb428, 0, 0xa0);
    memset((void *)&g_saved_orders, 0, 0xa0);
    memset((void *)&g_prio_masks, 0, 0x20);
    if (g_lap_mode == 1)
        t = 0;
    else
        t = g_frame_tick + 0x280;
    for (i = 0; i < g_661a64; i++) {
        char *grp = (char *)&DAT_005cb588 + i * 0x68;
        g_car_ptrs_racers[i]->cop_group = grp;
        *(Car **)PSLOT_DATA(grp + 0x10) = g_car_ptrs_racers[i];
        *(int *)(grp + 0x38) = t;
    }
    for (i = 0; i < g_num_cops; i++) {
        Car *cop = g_car_ptrs_cops[i];
        RacerSetup *setup;

        cop->cop_slot = (char *)&DAT_005cb428 + i * 0x14;
        cop->cop_index = i;
        setup = cop->setup;
        if (setup->car_index < 500 && cardb_id_to_index(0x16) != setup->car_index)
            U8(&cop->cop_flags, 1) |= 1;
    }
    DAT_005cbc08 = 0x4132cfdf;
}

/* 0x401520 */
void copbeh_noop(void)
{
}

/* racer that can be chased: racing, not finished/wrecked, has a group whose cool-down passed and that has
   a nonzero speed excess (0x2c, compared as an int) or counters 0x30/0x24 */
/* 0x401530 */
int copbeh_is_valid_target(Car *car)
{
    int ok = 0;
    void *grp;

    if ((car->flags & 1) != 0 && car->race_state != 3 && car->race_state != 4
        && (grp = car->cop_group, grp != 0) && I32(grp, 0x38) < g_frame_tick
        && (0x40000000 < I32(grp, 0x2c) || I32(grp, 0x30) != 0 || I32(grp, 0x24) != 0))
        ok = 1;
    return ok;
}

/* 0x4015d0 */
void copbeh_dec_level(Car *car)
{
    if (0 < I32(car, 0x6d0))
        I32(car, 0x6d0) = I32(car, 0x6d0) - 1;
}

/* 0x401600 */
void copbeh_inc_level(Car *car)
{
    if (U32(car, 0x6d0) < 8)
        I32(car, 0x6d0) = I32(car, 0x6d0) + 1;
}

/* speed cap of a cop: 26.8218 (60 mph in m/s) in the first pursuit mode, else Car.speed_cap */
/* 0x401630 */
float copbeh_get_speed_cap(Car *car)
{
    CC_F32 float cap;

    if (*(void **)PSLOT(Car, car, 0x66c) == 0 && g_opt_mir != 0)   /* a pointer slot (R09b T11) */
        cap = 26.8218f;
    else
        cap = F32(car, 0x6e4);
    return cap;
}

/* target speed = limit of the car's segment * scale + add, clamped to the cap, sign flipped for reverse */
/* 0x401670 */
void copbeh_set_target_speed(Car *car, float scale, float add)
{
    CC_F32 float cap;

    F32(car, 0x804) = aitrack_get_speed_limit(I32(car, 0xf8)) * scale + add;
    cap = copbeh_get_speed_cap(car);
    if (F32(car, 0x804) > cap)
        F32(car, 0x804) = cap;
    if (g_reverse_dir != 0)
        U8(car, 0x807) ^= 0x80;
    if ((U8(car, 0x5a9) & 2) != 0)
        U8(car, 0x807) ^= 0x80;
}

/* group excess speed (0x2c) = max(group excess speed, car speed - limit of its segment) */
/* 0x401710 */
void copbeh_raise_group_excess_speed(Car *car)
{
    if (car != 0) {
        float d = (float)(F32(car, 0x824) - aitrack_get_speed_limit(I32(car, 0xf8)));
        float g = F32(CPP(car, 0x5b4), 0x2c);

        if (!(g >= d))
            g = d;
        F32(CPP(car, 0x5b4), 0x2c) = g;
    }
}

/* 0x401770 */
int copbeh_group_state_is_2(Car *car)
{
    if (**(int **)PSLOT(Car, car, 0x5b4) == 2)
        return 1;
    return 0;
}

/* stub that returns its second argument */
/* 0x4017a0 */
Car *copbeh_return_arg2(Car *a, Car *b)
{
    return b;
}

/* 0x4017d0 */
void copbeh_play_impact_sound(Car *car, Car *other)
{
    racesnd_play_car_impact_sound(car, (&g_impact_sounds)[I32(car, 0x6d0)], DAT_007c4cac - I32(other, 0x2b0));
}

/* fills the relation block 0x5cb414.. between a cop and its target */
/* 0x401810 */
void copbeh_compute_target_relation(Car *car)
{
    Car *t = car->target;
    int lane;

    if (t != 0) {
        DAT_005cb414 = (0.0f < t->local_vel[2]);
        if ((t->flags & 4) == 0) {
            if ((t->ai_flags & 0x200) == 0)
                DAT_005cb418 = 1;
            else
                DAT_005cb418 = 0;
        } else if (t->lane_flag_554 == 0) {
            DAT_005cb418 = 1;
        } else {
            DAT_005cb418 = 0;
        }
        DAT_005cb41c = aitrack_segment_delta(car->target->track_pos.node, car->track_pos.node);
        if (g_reverse_dir != 0)
            DAT_005cb41c = -DAT_005cb41c;
        DAT_005cb424 = (-1 < DAT_005cb41c) ^ DAT_005cb418;
        lane = car->target->lane_center;
        if (lane < car->lane_center) {
            DAT_005cb420 = 0;
        } else {
            if (lane == car->lane_center) {
                DAT_005cb420 = 1;
                return;
            }
            DAT_005cb420 = 2;
        }
    }
}

/* cop joins the pursuit of `target` as `role` (0 patrol pick, 1 hand-over, 2 radar, 3 order) */
/* 0x401940 */
void copbeh_join_pursuit(unsigned int role, Car *cop, Car *target, float speed)
{
    int now = g_frame_tick;
    int *grp;

    if (cop->cop_group != 0)
        return;
    grp = *(int **)PSLOT(Car, target, 0x5b4);
    if (*grp == 0) {
        *grp = 1;
        grp[1] = now;
        grp[2] = 0xffffff;
        grp[0xf] = 0;
        (*(Car **)PSLOT_DATA((unsigned int *)grp + (0x19))) = 0;
    }
    cop->target = CAR(target);
    U8(&cop->cop_flags, 0) |= 0x10;
    cop->aux_a_enable = 1;
    cop->cop_group = grp;
    (*(Car **)PSLOT_DATA((unsigned int *)grp + (grp[0xf] + 0x10))) = cop;      /* member list: pointers in int slots (slots.tsv) */
    grp[0xf] = grp[0xf] + 1;
    grp[role + 6] = grp[role + 6] + 1;
    if (role != 0) {
        if (role < 2) {
            I32(CPP(CAR(target), 0x5b4), 0x30) = I32(CPP(CAR(target), 0x5b4), 0x30) + 1;
            goto event;
        }
        if (role == 3)
            goto event;
    }
    {
        float d = (float)(speed - aitrack_get_speed_limit(I32(target, 0xf8)));
        float g = F32(CPP(CAR(target), 0x5b4), 0x2c);

        if (!(g >= d))
            g = d;
        F32(CPP(CAR(target), 0x5b4), 0x2c) = g;
    }
event:
    if (grp[0xf] == 1) {
        copdisp_cop_event(cop, grp[10] == 0 ? 4 : 5, target);
    } else {
        copdisp_cop_event(cop, 6, target);
    }
}

/* removes the car from the member list of its group (shifting the later members down) */
/* 0x401aa0 */
void copbeh_remove_from_group_list(Car *car)
{
    int *grp = *(int **)PSLOT(Car, car, 0x5b4);
    int found, i;

    if (grp != 0) {
        found = 8;      /* 8 doubles as "not found yet" (sic) */
        for (i = 0; i < grp[0xf]; i++) {
            if (found == 8) {
                if ((*(Car **)PSLOT_DATA((unsigned int *)grp + (0x10 + i))) == car)
                    found = i;
            } else {
                (*(Car **)PSLOT_DATA((unsigned int *)grp + (0xf + i))) = (*(Car **)PSLOT_DATA((unsigned int *)grp + (0x10 + i)));
            }
        }
        grp[0xf] = grp[0xf] - 1;
        (*(Car **)PSLOT_DATA((unsigned int *)grp + (0x10 + grp[0xf]))) = 0;
    }
}

/* 0x401b30 */
void copbeh_remove_spikes(Car *car)
{
    if (I32((((unsigned char *)&g_spike_slots)), car->cop_index * 0x50) != 0) {
        U8(&car->cop_flags, 1) &= 0xf7;
        spikes_remove(car->cop_index);
        if (car == DAT_00661d08p)
            siren_play_bank_sample(0x11);
    }
}

/* 0x401b90 */
void copbeh_clear_target(Car *car)
{
    car->cop_group = 0;
    car->target = 0;
    car->cop_flags = car->cop_flags & 0xf31f;
    U8(&car->ai_flags, 1) &= 0xc3;
    U8(&car->cop_flags, 0) &= 0xef;
    car->aux_a_enable = 0;
    copbeh_remove_spikes(car);
}

/* leaves the group; when it becomes empty counts a lost pursuit and resets the group */
/* 0x401bf0 */
void copbeh_leave_group(Car *car)
{
    int *grp = car->cop_group;

    if (car->target != 0 && grp != 0) {
        copbeh_remove_from_group_list(car);
        if (grp[0xf] == 0) {
            int v;

            grp[10] = grp[10] + 1;
            v = (int)*(float *)&grp[0xb];
            if (v < grp[6])
                v = grp[6];
            grp[6] = v;
            *grp = 0;
            (*(Car **)PSLOT_DATA((unsigned int *)grp + (0x19))) = 0;
        }
        copbeh_clear_target(car);
    }
}

/* 0x401c90 */
void copbeh_abort_pursuit(Car *car)
{
    if (car->cop_group != 0) {
        copdisp_cop_event(CAR(car), 7, car);
        copbeh_leave_group(CAR(car));
        copbeh_inc_level(car);
    }
}

/* world position 2.0 to the side of the car (rotated by its heading +-0.2) into car+0x960 */
/* 0x401cd0 */
void copbeh_compute_side_point(Car *car, int side)
{
    float off[3];
    CC_F32 double ang;
    CC_F32 float sx, sa, fa;

    if (I32(car, 0x208) < 1)
        ang = (double)(I32(car, 0x208) + 0x200) * DAT_0059105f + DAT_00591067;
    else
        ang = (double)I32(car, 0x208) * DAT_00591057;
    if (side == 0) {
        sx = 2.0f;
        sa = 0.2f;
    } else {
        sx = -2.0f;
        sa = -0.2f;
    }
    fa = ang;
    mat3_make_rot_y(FP(car, 0x93c), fa + sa);
    vec3_array_scale(1, FP(car, 0x148), sx, off);
    vec3_array_sub(1, FP(car, 8), off, FP(car, 0x960));
    F32(car, 0x964) = F32(car, 0x964) - F32(car, 0x94);
}

/* picks the side (0/1) from which a cop approaches the racer and validates the point on the road */
/* 0x401dc0 */
void copbeh_choose_approach_side(Car *car)
{
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    float pn[3], pos[3], fwd[3], right[3];
    int side = 0;
    int node = I32(car, 0xf8);
    int i;
    float *src = (float *)&g_identity3;
    TrackNode *tn;

    for (i = 0; i < 9; i++)
        F32(car, 0x93c + i * 4) = src[i];
    right[0] = NODES[node].right[0];
    right[1] = NODES[node].right[1];
    right[2] = NODES[node].right[2];
    fwd[0] = NODES[node].forward[0];
    fwd[1] = NODES[node].forward[1];
    fwd[2] = NODES[node].forward[2];
    tn = NODES + node;
    pos[0] = tn->pos[0];
    pos[1] = tn->pos[1];
    pos[2] = tn->pos[2];
    vec3_array_sub(1, pos, FP(car, 8), pn);
    if ((float)0 < vec3_dot(pn, right))
        side ^= 1;
    if (vec3_dot(FP(car, 0x160), fwd) < (float)0)
        side ^= 1;
    copbeh_compute_side_point(car, side);
    bworldsm_init_pos_and_height((TrackPos *)&tp, FP(car, 0x960), node);
    if (tp.edge_side == 0 && PFIELD(TrackPos, &tp, quad_ptr) != 0 && (PFIELD(TrackPos, &tp, cell_ptr)[8] & 0x1f) != 0
        && (PFIELD(TrackPos, &tp, cell_ptr)[8] & 0x1f) != 0xe) {
        /* this side is on the road */
    } else {
        side ^= 1;
        copbeh_compute_side_point(car, side);
        bworldsm_init_pos_and_height((TrackPos *)&tp, FP(car, 0x960), node);
    }
    I32(car, 0x930) = 1;
    I32(car, 0x934) = 1;
    I32(car, 0x938) = side;
}

/* 0x401fd0 */
void copbeh_clear_approach_side(Car *car)
{
    I32(car, 0x930) = 0;
    I32(car, 0x934) = 0;
}

/* links cop and racer to each other (the cop plays the impact sound for a human racer) */
/* 0x402000 */
void copbeh_link_cars(Car *cop, Car *racer)
{
    if ((racer->flags & 4) != 0)
        copbeh_play_impact_sound(cop, racer);
    copbeh_choose_approach_side(racer);
    racer->linked_car = CAR(cop);
    *(Car **)PSLOT(Car, cop, 0xa14) = racer;
}

/* first cop of the group to engage elects the leader (nearest human member, else nearest member) */
/* 0x402050 */
void copbeh_elect_leader_and_engage(Car *car)
{
    char *grp = car->cop_group;
    Car *racer = car->target;
    int i;
    CC_F32 float best;

    if (PP(grp, 0x64) == 0) {
        best = 10000.0f;
        for (i = 0; i < I32(grp, 0x3c); i++) {
            if ((U8(PP(grp, 0x40 + i * 4), 0x1f8) & 4) != 0) {
                float d = vmath_vec3_distance(FP(PP(grp, 0x40 + i * 4), 8), racer->pos);

                if (d < best) {
                    PP(grp, 0x64) = PP(grp, 0x40 + i * 4);
                    best = d;
                }
            }
        }
        if (PP(grp, 0x64) == 0) {
            for (i = 0; i < I32(grp, 0x3c); i++) {
                if ((U8(PP(grp, 0x40 + i * 4), 0x1f8) & 4) == 0) {
                    float d = vmath_vec3_distance(FP(PP(grp, 0x40 + i * 4), 8), racer->pos);

                    if (d < best) {
                        PP(grp, 0x64) = PP(grp, 0x40 + i * 4);
                        best = d;
                    }
                }
            }
        }
        I32(grp, 8) = g_frame_tick + 0x180;
    }
    U8(&car->cop_flags, 0) |= 0x80;
    U8(&car->cop_flags, 0) &= 0xef;
    copdisp_cop_event(car, 9, car);
    if (car == PP(grp, 0x64)) {
        int mode;

        copdisp_cop_event(car, 10, car);
        copbeh_link_cars(car, racer);
        mode = g_lap_mode;
        I32(grp, 0xc) = g_frame_tick;
        if (mode == 1)
            g_sim_net_quit = mode;
    } else if ((car->flags & 4) != 0) {
        copbeh_leave_group(car);
    }
}

/* the leader catches the racer: score counters, race states, events, unlink and reset the group */
/* 0x402210 */
void copbeh_complete_catch(Car *car)
{
    int *grp = car->cop_group;
    Car *other;
    int v;

    if ((*(Car **)PSLOT_DATA((unsigned int *)grp + (0x19))) == car) {
        if (grp[0xf] == 1) {
            other = car->target;
            grp[5] = grp[5] + 1;
            grp[10] = 0;
            v = (int)*(float *)&grp[0xb];
            if (v < grp[6])
                v = grp[6];
            grp[6] = v;
            I32(car, 0x2b4) = I32(car, 0x2b4) + 1;
            if (DAT_007c4ca8 == I32(car, 0x2b4)) {
                I32(car, 0x2bc) = grp[3] - g_frame_start;
                car->race_state = 7;
            }
            I32(other, 0x2b0) = I32(other, 0x2b0) + 1;
            I32(car, 0x2b8) = I32(car, 0x2b8) + (int)*(float *)&grp[0xb];
            if (I32(other, 0x2b0) < DAT_007c4cac) {
                copdisp_cop_event(car, 0xb, other);
            } else {
                other->race_state = 4;
                copdisp_cop_event(car, 0xc, other);
                I32(other, 0x2bc) = grp[3] - g_frame_start;
            }
            other->linked_car = 0;
            car->linked_car = 0;
            other->skip_force_step = 0;
            copbeh_clear_approach_side(other);
            grp[0xe] = g_frame_tick + 0x380;
            grp[0xb] = 0;
            grp[0xc] = 0;
            grp[0xf] = 0;
            *grp = 0;
            (*(Car **)PSLOT_DATA((unsigned int *)grp + (0x19))) = 0;
            copbeh_clear_target(car);
            copbeh_remove_spikes(car);
            return;
        }
    } else {
        copbeh_remove_from_group_list(car);
        copbeh_clear_target(car);
    }
    copbeh_remove_spikes(car);
}

/* the cop is engaged with its target: speed, distance and stillness checks with a grace timer;
   returns 1 when the catch can start */
/* 0x402400 */
int copbeh_check_engage_conditions(Car *car)
{
    int *grp;
    Car *t;
    CC_F32 float lim;
    CC_F32 float d;
    int now;
    int ok;

    if (car->target == 0)
        return 0;
    if (car->cop_group == 0)
        return 0;
    grp = car->cop_group;
    if (*grp == 2 && car->target->cop_ai_state == 6) {
        if (vmath_vec3_distance(car->target->pos, car->pos) < DAT_0059106f)
            return 1;
    }
    lim = 20.0f;
    d = vmath_vec3_distance(car->target->pos, car->pos);
    now = g_frame_tick;
    ok = (d < lim) && !(car->target->abs_speed > (*(float *)&DAT_005cbc08));
    ok = ok && car->airborne_count == 0 && car->up[1] > DAT_00591077;
    if (ok) {
        if ((car->cop_flags & 0x40) == 0) {
            copbeh_return_arg2(car, car->target);
            car->engage_timer = g_frame_tick + 0xc0;
            U8(&car->cop_flags, 0) |= 0x40;
            return 0;
        }
        if (car->engage_timer < g_frame_tick) {
            *grp = 2;
            grp[2] = now + 0x140;
            t = car->target;
            if (t->cop_ai_state == 6)
                return 1;
        } else if ((car->target->flags & 4) != 0 && car->target->throttle < 0xc) {
            car->engage_timer = car->engage_timer - 2;
        }
    } else {
        U8(&car->cop_flags, 0) &= 0xbf;
        if (*grp == 2) {
            t = car->target;
            if (t->cop_ai_state == 6 && grp[2] < g_frame_tick)
                return 1;
        }
    }
    return 0;
}

/* chase speed: compares the cop with its target along the track (relation block 0x5cb41c/0x5cb424);
   mode 0 = far chase, 1 = close chase */
/* 0x4026b0 */
void copbeh_update_chase_speed(Car *car, int mode)
{
    Car *t;
    CC_F32 float cap;

    if (car->target == 0)
        return;
    if (car->recovery_active == 1) {
        if (DAT_005cb424 == 0) {
            CC_F32 float m = DAT_005cb41c * DAT_00591087 + 1.0;

            car->target_speed = car->target->speed;
            car->target_speed = car->target_speed * m;
            aiphys_set_recovery_state(car, 1, 0);
        } else {
            car->target_speed = DAT_005cb41c * DAT_0059107f;
        }
    } else {
        t = car->target;
        if (t->up[1] >= DAT_0059108f || t->airborne_count != 0 || 1 < DAT_005cb41c) {
            if (DAT_005cb424 == 0) {
                cap = copbeh_get_speed_cap(car);
                if (DAT_005cb41c <= 10 && !(car->target->abs_speed > cap)) {
                    if (mode == 0) {
                        car->target_speed = car->target->abs_speed * DAT_005910af;
                    } else {
                        car->target_speed = (cap - car->target->abs_speed) * DAT_005cb41c;
                        car->target_speed = car->target_speed * DAT_0059109f;
                        car->target_speed = car->target->abs_speed + DAT_005910a7 + car->target_speed;
                    }
                    if (!(car->target_speed > cap))
                        goto done;
                }
                car->target_speed = cap;
            } else {
                if (g_blocker_car == car->target)
                    car->target_speed = car->target->abs_speed * DAT_0059108f;
                else
                    car->target_speed = 12.06981f;
                if (car->target->abs_speed < DAT_00591097) {
                    int dl = DAT_005cb41c;

                    if (dl < 1)
                        dl = -dl;
                    if (dl < 5 && ((*(Car * *)&g_aicar_lane_car_behind) == car->target || g_blocker_car == car->target
                                   || DAT_005cce4c == car->target)) {
                        aiphys_set_recovery_state(car, 0, 0);
                        car->target_speed = -9.83466f;
                    }
                }
            }
        } else {
            car->target_speed = t->abs_speed * DAT_0059108f;
        }
    }
done:
    if (g_reverse_dir != 0)
        U8(&car->target_speed, 3) ^= 0x80;
    if ((car->ai_flags & 0x200) != 0)
        U8(&car->target_speed, 3) ^= 0x80;
}

/* how attractive a racer is as a target (0 = not a valid target) */
/* 0x402970 */
int copbeh_score_target_priority(Car *cop, Car *racer)
{
    void *grp = racer->cop_group;
    int score = 1;
    char *slot;

    if (racer->race_state == 4)
        return 0;
    if (PP(grp, 0x64) != 0)
        return 0;
    if (copbeh_is_valid_target(racer) == 0)
        return 0;
    if (cop != 0 && CPC(cop, 0x774) != 0 && (slot = PC(CPC(cop, 0x774), 0xc)) != 0
        && PCAR(slot, 0x10) == racer)
        score = 0x65;
    if (I32(grp, 0x24) != 0)
        score = score + 100;
    if ((racer->flags & 4) != 0)
        score = score + 10;
    if ((racer->ai_flags & 0x100) != 0)
        score = score + 200;
    if (I32(grp, 0x3c) < 8) {
        score = score + I32(grp, 0x28) * 3;
        score = score + I32(grp, 0x14) * 4;
        score = (int)(score + F32(grp, 0x2c));
    }
    return score;
}

/* 1 when the cop should give up its target: target finished, or too far (0x4e/0x5b segments), or this
   cop is the farthest member of a big group while another racer needs attention */
/* 0x402a70 */
int copbeh_should_drop_target(Car *car)
{
    Car *t = car->target;
    void *grp = car->cop_group;
    Car *racer;
    Car *far_car = 0;
    int far_d;
    int d, lim, i, found;

    if (t == 0)
        return 0;
    if ((t->flags & 1) == 0 || t->race_state != 3) {
        d = DAT_005cb41c;
        if (d < 1)
            d = -d;
        if ((car->cop_flags & 0x100) == 0)
            lim = 0x4e;
        else
            lim = 0x5b;
        if (d <= lim) {
            if (1 < g_661a64 && 3 < I32(grp, 0x3c)) {
                found = 0;
                for (i = 0; i < g_661a64; i++) {
                    if (g_car_ptrs_racers[i] != t) {
                        racer = g_car_ptrs_racers[i];
                        d = aitrack_segment_delta(car->track_pos.node, racer->track_pos.node);
                        if (d < 1)
                            d = -d;
                        if (d < 0x1a) {
                            copbeh_raise_group_excess_speed(racer);
                            if (copbeh_score_target_priority(car, racer) != 0) {
                                found = 1;
                                break;
                            }
                        }
                    }
                }
                if (found) {
                    int tnode = t->track_pos.node;

                    far_d = 0;
                    for (i = 0; i < I32(grp, 0x3c); i++) {
                        Car *m = *(Car **)PSLOT_DATA((char *)grp + 0x40 + i * 4);
                        int dd = DAT_005cb41c;

                        if (m != car)
                            dd = aitrack_segment_delta(tnode, m->track_pos.node);
                        if (dd < 1)
                            dd = -dd;
                        if (far_d < dd) {
                            far_car = m;
                            far_d = dd;
                        }
                    }
                    if (far_car == car)
                        return 1;
                }
            }
            return 0;
        }
    }
    return 1;
}

/* speed control of a cop that is close to its target */
/* 0x402c40 */
void copbeh_chase_speed_close(Car *car)
{
    int d;
    CC_F32 float scale;

    if (car->target == 0 || car->cop_group == 0) {
        scale = 1.19f;
    } else {
        if (*(int *)car->cop_group != 2) {
            d = DAT_005cb41c;
            if (d < 1)
                d = -d;
            if (0xd < d) {
                aiphys_set_recovery_state(car, 1, 0);
                if (DAT_005cb424 == 0) {
                    car->target_speed = copbeh_get_speed_cap(car);
                    aiphys_set_recovery_state(car, 1, 0);
                    if (g_reverse_dir != 0)
                        U8(&car->target_speed, 3) ^= 0x80;
                    if ((car->ai_flags & 0x200) != 0)
                        U8(&car->target_speed, 3) ^= 0x80;
                    if (g_opt_mir == 0)
                        return;
                    if ((car->target->flags & 4) == 0)
                        return;
                    if (car->target->signal_state != 0)
                        return;
                    car->target_speed = car->target_speed * DAT_005910b7;
                    return;
                }
                scale = 0.8f;
                goto set;
            }
        }
        copbeh_update_chase_speed(car, 1);
        return;
    }
set:
    copbeh_set_target_speed(car, scale, 0.0f);
}

/* handles the signal queued for this cop (events 0x15/0x1a/0x1c/0x16); arg == 0 copies state from the target */
/* 0x402d90 */
void copbeh_handle_queued_signal(Car *car, int arg)
{
    int kind, r;
    void *subject;
    Car *other;
    int ev;

    if (car->target != 0 && car->cop_group == 0) {
        r = aidrv_queue_pop(car, &kind, &subject);
        if (r == 0) {
            if ((car->target->cop_flags & 0x800) != 0) {
                copdisp_cop_event(car, 0x16, car->target);
                car->target = 0;
            }
        } else if (kind == 1) {
            if (car->target->cop_group == 0) {
                ev = 0x15;
                other = car;
            } else {
                ev = 0x1a;
                other = car->target;
            }
            copdisp_cop_event(car, ev, other);
            car->target = 0;
        } else if (kind == 2) {
            car->target = 0;
            copdisp_cop_event(car, 0x1c, car);
        }
        if (arg == 0 && car->target != 0) {
            car->signal_state = car->target->signal_state;
            car->aux_a_enable = car->target->aux_a_enable;
            if ((car->target->cop_flags & 0x10) == 0)
                U8(&car->cop_flags, 0) &= 0xef;
            else
                U8(&car->cop_flags, 0) |= 0x10;
        }
    }
}

/* speed control of a cop that is far from its target */
/* 0x402ed0 */
void copbeh_chase_speed_far(Car *car)
{
    int d;
    CC_F32 float scale;

    if (car->target == 0) {
        scale = 1.19f;
    } else {
        d = DAT_005cb41c;
        if (d < 1)
            d = -d;
        if (d < 0xe) {
            copbeh_update_chase_speed(car, 0);
            return;
        }
        aiphys_set_recovery_state(car, 1, 0);
        if (DAT_005cb424 == 0) {
            car->target_speed = copbeh_get_speed_cap(car);
            aiphys_set_recovery_state(car, 1, 0);
            if (g_reverse_dir != 0)
                U8(&car->target_speed, 3) ^= 0x80;
            if ((car->ai_flags & 0x200) == 0)
                return;
            U8(&car->target_speed, 3) ^= 0x80;
            return;
        }
        scale = 0.8f;
    }
    copbeh_set_target_speed(car, scale, 0.0f);
}

/* adds votes to the lane counters (0x5ccec8 / 0x5ccf1c) for the pursuit; may set the "blocked" flag */
/* 0x402fb0 */
void copbeh_vote_lanes_for_pursuit(Car *car)
{
    int *grp = car->cop_group;
    int d;

    if (car->target != 0 && grp != 0) {
        if (car->target->abs_speed < DAT_005910bf && car->recovery_active == 0) {
            d = DAT_005cb41c;
            if (d < 1)
                d = -d;
            if (d < 5)
                U8(&car->ai_flags, 1) |= 4;
        }
        if (DAT_005cb424 == 0) {
            if (DAT_005cb41c == 0 && aitrack_segment_lane_mask_has_gap(car->track_pos.node) == 0) {
                U8(&car->ai_flags, 1) |= 4;
                return;
            }
            if ((car->speed < 0.0f) != (car->target->speed < 0.0f)) {
                (&g_score_speed_opp)[DAT_005cb420] = (&g_score_speed_opp)[DAT_005cb420] + 0x46;
                return;
            }
            if (DAT_005cb41c < 7 && *grp != 2) {
                if (DAT_005cb420 == 0) {
                    (&g_vote_b)[1] = (&g_vote_b)[1] + 0x1e;
                    (&g_vote_b)[0] = (&g_vote_b)[0] + 10;
                    return;
                }
                if (1 < DAT_005cb420) {
                    if (DAT_005cb420 == 2) {
                        (&g_vote_b)[2] = (&g_vote_b)[2] + 10;
                        (&g_vote_b)[1] = (&g_vote_b)[1] + 0x1e;
                        return;
                    }
                    return;
                }
                (&g_vote_b)[1] = (&g_vote_b)[1] + 10;
                (&g_vote_b)[2] = (&g_vote_b)[2] + 0x1e;
                (&g_vote_b)[0] = (&g_vote_b)[0] + 0x1e;
                return;
            }
            (&g_vote_b)[DAT_005cb420] = (&g_vote_b)[DAT_005cb420] + 10;
            return;
        }
        (&g_vote_b)[DAT_005cb420] = (&g_vote_b)[DAT_005cb420] + 10;
    }
}

/* toggles the travel direction bit (0x5a9 bit 1) and sets bit 0x10 */
/* 0x4031b0 */
void copbeh_flip_direction(Car *car)
{
    if ((U8(car, 0x5a9) & 2) == 0)
        U8(car, 0x5a9) |= 2;
    else
        U8(car, 0x5a9) &= 0xfd;
    U8(car, 0x5a9) |= 0x10;
}

/* 0x4031f0 */
void copbeh_push_state_3(Car *car)
{
    I32(car, 0x6c0) = I32(car, 0x6bc);
    I32(car, 0x6bc) = 3;
}

/* 1 when the car faces the wrong way relative to the segment `seg` */
/* 0x403220 */
int copbeh_dir_mismatch(Car *car, int seg)
{
    int r = 0;
    int d = aitrack_segment_delta(seg, I32(car, 0xf8));

    if ((-1 < d) == g_reverse_dir) {
        if ((U8(car, 0x5a9) & 2) == 0)
            r = 1;
    } else if ((U8(car, 0x5a9) & 2) != 0) {
        r = 1;
    }
    return r;
}

/* 0x403290 */
void copbeh_try_turnaround(Car *car, int flip)
{
    if (copbeh_dir_mismatch(car, S16(CPP(CAR(car), 0x774), 2)) != 0) {
        if (aitrack_segment_is_clear(I32(car, 0xf8)) != 0) {
            if (flip != 0) {
                copbeh_flip_direction(car);
                return;
            }
            copbeh_push_state_3(car);
        }
    }
}

/* flips the direction when the target drives the opposite way fast enough and the segment is clear */
/* 0x4032f0 */
void copbeh_flip_for_target(Car *car)
{
    int node = car->track_pos.node;

    if (car->target != 0 && !(car->target->abs_speed < DAT_005910c7)
        && ((car->speed < 0.0f) != (car->target->speed < 0.0f))) {
        CC_F32 float s = car->target->abs_speed + car->abs_speed;
        int lim;

        if (s > DAT_005910cf)
            s = DAT_005910cf;
        lim = (int)(s * DAT_005910d3 * DAT_005910d7 * DAT_005910df);
        if (DAT_005cb418 == 0) {
            if (DAT_005cb41c < lim && aitrack_segment_is_clear(node) != 0 && (car->ai_flags & 0x200) == 0)
                copbeh_flip_direction(car);
        } else if (-lim < DAT_005cb41c && aitrack_segment_is_clear(node) != 0 && (car->ai_flags & 0x200) != 0) {
            copbeh_flip_direction(car);
        }
    }
}

/* puts a cop back on the road at its order's start segment (first segment without lane gap, stepping 10),
   resets its speed/target and rolls its level with the game's LCG; the last cop announces event 0x17 */
/* 0x403430 */
void copbeh_respawn_car(Car *car)
{
    char *slot = car->cop_slot;
    int node, i;
    CC_F32 float top, cap;
    TrackNode *tn;

    car->track_pos.node = S16(slot, 2);
    for (;;) {
        node = car->track_pos.node;
        if (aitrack_segment_area_has_lane_gap(node) == 0)
            break;
        car->track_pos.node = wrap_node(node, DIR_MATCH(car->ai_flags) ? -10 : 10);
    }
    if (*(unsigned char *)(slot + 6) == 0)
        U8(&car->ai_flags, 1) &= 0xfd;
    else
        U8(&car->ai_flags, 1) |= 2;
    if (g_aicar_flag_tracks_7_9 != 0)
        U8(&car->ai_flags, 1) &= 0xfd;
    tn = NODES + node;
    if ((DIR_MATCH(car->ai_flags) || g_aicar_track_dir_sign != 1)
        && ((((car->ai_flags & 0x200) != 0) == g_reverse_dir) || g_aicar_track_dir_sign != -1)) {
        car->target_lateral = tn->left_lane_width * DAT_005910e7 + -tn->left_lane_width * (float)tn->left_lanes;
    } else {
        car->target_lateral = (float)tn->right_lanes * tn->right_lane_width - tn->right_lane_width * DAT_005910e7;
    }
    car->speed_offset = 1.0f;
    car->target_lateral = car->speed_offset + car->target_lateral;
    copbeh_set_target_speed(car, 1.19f, 0.0f);
    car->speed = car->target_speed;
    car->abs_speed = fabs(car->speed);
    car->target = 0;
    U8(&car->cop_flags, 0) &= 0xef;
    car->aux_a_enable = 0;
    aitrack_place_on_road_and_set_velocity(car);
    g_rand_prod = g_lcg_state * g_rand_mult;
    g_lcg_state = g_rand_prod & 0xffff;
    car->cop_level = (((g_rand_prod & 0xffff00) >> 8) * 3) >> 16;
    top = 0.0f;
    for (i = 0; i < g_racers_active; i++) {
        CC_F32 float c = g_car_ptrs_racers_nontraffic[i]->perf->top_speed_cap;

        if (top < c)
            top = c;
    }
    if (0.0f < top) {
        cap = car->perf->top_speed_cap;
        if (top > cap)
            top = cap;
        car->speed_cap = top;
    }
    if (g_num_cops - 1 == car->cop_index)
        copdisp_cop_event(car, 0x17, car);
}

/* 0x4038a0 */
void copbeh_respawn_car_entry(Car *car)
{
    copbeh_respawn_car(CAR(car));
}

/* 0x4038c0 */
int copbeh_should_respawn(Car *car)
{
    return car != 0;
}

/* raises the status events of the target and of the cop itself when thresholds are met (otherwise clears
   the pending bits) */
/* 0x4038f0 */
void copbeh_raise_status_events(Car *car)
{
    Car *a = car->target;

    if (a != 0) {
        if (aitrack_cars_within_range(a, car) != 0) {
            if (DAT_005910ef <= a->up[1] || a->airborne_count != 0)
                a->status_events = a->status_events & ~DAT_005cbc94;
            else
                copdisp_cop_event(car, 0xe, a);
            if (a->up[1] <= DAT_005910f7 || a->lowest_point_height <= DAT_005910ff
                || a->abs_speed <= DAT_00591107 || a->airborne_count == 0)
                a->status_events = a->status_events & ~DAT_005cbc98;
            else
                copdisp_cop_event(car, 0xf, a);
        }
    }
    if (DAT_005910ef <= car->up[1] || DAT_0059110f <= car->abs_speed || car->airborne_count != 0)
        car->status_events = car->status_events & ~g_event_bit;
    else
        copdisp_cop_event(car, 0, car);
}

/* sets bit 2 of byte 0x6c5 when some unfinished racer is within 0x40 segments */
/* 0x403a30 */
void copbeh_update_near_traffic_flag(Car *car)
{
    int b = I32(car, 0xf8);
    int i, d;
    Car *r;

    U8(car, 0x6c5) &= 0xfd;
    for (i = 0; i < g_661a64; i++) {
        r = g_car_ptrs_racers[i];
        if (((r->flags & 1) == 0 || r->race_state != 3) && ((r->flags & 1) == 0 || r->race_state != 4)) {
            d = aitrack_segment_delta(r->track_pos.node, b);
            if (d < 1)
                d = -d;
            if (d < 0x41)
                U8(car, 0x6c5) |= 2;
        }
    }
}

/* called from the catch-up code: counts attention on a human racer and may switch this cop to him */
/* 0x403af0 */
void copbeh_consider_target(Car *cop, Car *racer)
{
    if ((racer->flags & 1) != 0 && (cop->cop_flags & 0x80) == 0 && (cop->flags & 4) == 0
        && (cop->abs_speed < 1.0f || DAT_00591117 < racer->abs_speed / cop->abs_speed)) {
        if (cop->target == 0) {
            if (racer->cop_group != 0 && PP(racer->cop_group, 0x64) == 0)
                I32(racer->cop_group, 0x30) = I32(racer->cop_group, 0x30) + 1;
        } else if (cop->target != racer && (racer->flags & 4) != 0) {
            I32(racer->cop_group, 0x30) = I32(racer->cop_group, 0x30) + 1;
        }
        if (copbeh_is_valid_target(racer) == 0) {
            I32(racer->cop_group, 0x30) = 0;
        } else if (cop->target != 0 && cop->target != racer && (racer->flags & 4) != 0
                   && (cop->target->flags & 4) == 0) {
            if (cop->cop_group != 0)
                copbeh_abort_pursuit(cop);
            copbeh_inc_level(cop);
            copbeh_join_pursuit(1, cop, racer, 0.0f);
        }
    }
}

/* adds 100 votes to the lane counter (outside / left / right of the middle lane) for the car's lane */
/* 0x403c50 */
void copbeh_vote_lane_by_position(Car *car)
{
    if (I32(car, 0x5c4) < 6 - NODES[I32(car, 0xf8)].left_lanes
        || NODES[I32(car, 0xf8)].right_lanes + 7 < I32(car, 0x5c4)) {
        DAT_005cce9c = DAT_005cce9c + 100;
    } else {
        if (I32(car, 0x5c4) < 7) {
            g_score_edge = g_score_edge + 100;
            return;
        }
        DAT_005ccea0 = DAT_005ccea0 + 100;
    }
}

/* lays a spike strip behind the cop (once) and flags it in the high byte of cop_flags */
/* 0x403cd0 */
void copbeh_deploy_spikes(Car *car)
{
    int lane;

    if (I32((((unsigned char *)&g_spike_slots)), car->cop_index * 0x50) == 0) {
        if ((car->cop_index & 1) == 0)
            lane = 7;
        else
            lane = 6;
        if (g_reverse_dir != 0)
            lane = 0xe - lane;
        spikes_deploy(car->cop_index, car->track_pos.node, lane, g_frame_tick);
        if (car == DAT_00661d08p)
            siren_play_bank_sample(0x10);
        copdisp_cop_event(car, 0x10, car);
    }
    U8(&car->cop_flags, 1) |= 8;
}

/* while the strip is out: tells racers that just passed over it (event 0x11); removes it when the cop left */
/* 0x403d90 */
void copbeh_update_spike_strip(Car *car)
{
    int base = car->cop_index * 0x50;
    int seg, d, i, dl;
    Car *other;

    if (I32((((unsigned char *)&g_spike_slots)), base) != 0) {
        seg = I32((((unsigned char *)&g_spike_slots)), base + 0x34);
        d = aitrack_segment_delta(seg, car->track_pos.node);
        if (d < 1)
            d = -d;
        if (d < 0x28) {
            for (i = 0; i < g_661a64; i++) {
                other = g_car_ptrs_racers[i];
                dl = aitrack_segment_delta(seg, other->track_pos.node);
                d = dl;
                if (dl < 1)
                    d = -dl;
                if (d < 0x82) {
                    if (g_reverse_dir != 0)
                        dl = -dl;
                    if (dl < 0 && -0x27 < dl)
                        copdisp_cop_event(car, 0x11, other);
                }
            }
        } else {
            copbeh_remove_spikes(car);
        }
    }
}

/* looks for the best racer to chase within range; joins its pursuit (returns 1 when a target is set) */
/* 0x403e80 */
int copbeh_pick_target(Car *car)
{
    Car *best = 0;
    int best_score = 0;
    int range, node, i, d, r, score;
    Car *racer;

    if (*(char *)car->cop_slot != 7) {
        if ((car->cop_flags & 0x800) == 0) {
            if ((car->cop_flags & 0x400) == 0)
                range = 0x1a;
            else
                range = 3;
        } else {
            range = 3;
        }
        node = car->track_pos.node;
        for (i = 0; i < g_661a64; i++) {
            racer = g_car_ptrs_racers[i];
            if (I32(racer->cop_group, 0x38) < g_frame_tick
                && ((racer->flags & 1) == 0 || racer->race_state != 3)
                && ((racer->flags & 1) == 0 || racer->race_state != 4)) {
                d = aitrack_segment_delta(racer->track_pos.node, node);
                r = range;
                if ((racer->ai_flags & 0x100) != 0)
                    r = 0x34;
                if (d < 1)
                    d = -d;
                if (d <= r && ((racer->prox_flags & 1) != 0 || (racer->prox_flags & 2) != 0)) {
                    copbeh_raise_group_excess_speed(racer);
                    score = copbeh_score_target_priority(car, racer);
                    if (best_score < score) {
                        best = racer;
                        best_score = score;
                    }
                }
            }
        }
        if (best == 0) {
            (&g_prio_masks)[car->cop_index] = 0;
        } else if (best_score < 2) {
            if (((&g_prio_masks)[car->cop_index] & (1 << ((unsigned char)best->car_id & 0x1f))) == 0) {
                copdisp_cop_event(car, 3, best);
                (&g_prio_masks)[car->cop_index] =
                    (&g_prio_masks)[car->cop_index] | (1 << ((unsigned char)best->car_id & 0x1f));
            }
        } else {
            copbeh_join_pursuit(0, car, best, 0.0f);
        }
        if (car->target != 0)
            return 1;
    }
    return 0;
}

/* the cop's order target (order+0xc group leader) is 1..0x67 segments ahead of the cop,
   looking 10.0 ahead of it */
/* 0x4040a0 */
int copbeh_target_ahead_10(Car *car)
{
    char *grp = PC(CPC(car, 0x774), 0xc);
    int seg;

    if (grp != 0 && PCAR(grp, 0x10) != 0) {
        seg = aitrack_lookahead_segment(PCAR(grp, 0x10), 10.0f, 0, 400);
        seg = aitrack_segment_delta(I32(car, 0xf8), seg);
        if (0 < seg && seg < 0x68)
            return 1;
    }
    return 0;
}

/* same with a 30.0 look-ahead, only on roads of fewer than 4 lanes */
/* 0x404120 */
int copbeh_target_ahead_30(Car *car)
{
    char *grp = PC(CPC(car, 0x774), 0xc);
    int a = I32(car, 0xf8);
    int seg;

    if (grp != 0 && PCAR(grp, 0x10) != 0 && NODES[a].left_lanes + NODES[a].right_lanes < 4) {
        seg = aitrack_lookahead_segment(PCAR(grp, 0x10), 30.0f, 0, 400);
        seg = aitrack_segment_delta(a, seg);
        if (0 < seg && seg < 0x68)
            return 1;
    }
    return 0;
}

/* 1 when the car's lane is outside the valid lanes of its segment (type 5 orders also check the car edges) */
/* 0x4041e0 */
int copbeh_lane_out_of_range(Car *car)
{
    int n = I32(car, 0xf8);

    if (I32(car, 0x5c4) < 6 - NODES[n].left_lanes || NODES[n].right_lanes + 7 < I32(car, 0x5c4))
        return 1;
    if (**(char **)PSLOT(Car, car, 0x774) == 5
        && (I32(car, 0x5c8) < 6 - NODES[n].left_lanes || NODES[n].right_lanes + 7 < I32(car, 0x5c8)
            || I32(car, 0x5cc) < 6 - NODES[n].left_lanes || NODES[n].right_lanes + 7 < I32(car, 0x5cc)
            || 6 - NODES[n].left_lanes == I32(car, 0x5c4) || NODES[n].right_lanes + 7 == I32(car, 0x5c4)))
        return 1;
    return 0;
}

/* 0x404360 */
int copbeh_in_order_range(Car *car)
{
    void *o = CPP(CAR(car), 0x774);

    return aitrack_segment_in_range(I32(car, 0xf8), S16(o, 2), S16(o, 4));
}

/* formation slot: puts the cop 4 segments per slot behind the roadblock/escort segment and checks heading */
/* 0x4043a0 */
int copbeh_update_formation_slot(Car *car)
{
    char *order = CPP(CAR(car), 0x774);
    char *slot = PP(order, 8);
    short seg = 0;
    int i, dir, ang, diff;

    if (I32(slot, 8) < 2) {
        seg = (short)I32(slot, 4);
    } else {
        for (i = 0; i < I32(slot, 8); i++) {
            if (PCAR(slot, 0xc + i * 4) == car) {
                dir = g_reverse_dir == 0 ? 1 : -1;
                if (dir * i * 4 < 0) {
                    if (I32(slot, 4) + i * 4 * dir < 0)
                        seg = (short)(dir * i * 4 + (short)I32(slot, 4) + (short)NODE_COUNT);
                    else
                        seg = (short)(dir * i * 4 + (short)I32(slot, 4));
                } else if (I32(slot, 4) + i * 4 * dir < NODE_COUNT) {
                    seg = (short)((short)I32(slot, 4) + i * 4 * dir);
                } else {
                    seg = (short)((short)I32(slot, 4) + i * 4 * dir - (short)NODE_COUNT);
                }
                break;
            }
        }
    }
    S16(order, 2) = seg;
    S16(order, 4) = 3;
    if (copbeh_in_order_range(car) != 0) {
        if ((I32(car, 0x5a8) & 0x200) == g_reverse_dir)
            ang = I32(car, 0xd4);
        else
            ang = vmath_angle_diff_1024(I32(car, 0xd4), -0x200);
        diff = vmath_angle_diff_1024(ang, I32(car, 0x208));
        if (diff < 1)
            diff = -vmath_angle_diff_1024(ang, I32(car, 0x208));
        else
            diff = vmath_angle_diff_1024(ang, I32(car, 0x208));
        if (0xaf < diff && diff < 0x10e && 7 - NODES[I32(car, 0xf8)].left_lanes <= I32(car, 0x5c4)
            && I32(car, 0x5c4) <= NODES[I32(car, 0xf8)].right_lanes + 6)
            return 1;
    }
    return 0;
}

/* 0x404650 */
void copbeh_flag_if_in_order_range(Car *car)
{
    if (copbeh_in_order_range(car) != 0)
        U8(car, 0x5a9) |= 8;
}

/* event 0x18 when the chase takes too long (0x280 ticks, or 0x500 per extra member) against a fast target */
/* 0x404680 */
void copbeh_check_chase_timeout(Car *car)
{
    void *grp = car->cop_group;
    int timeout = 0;

    if (grp != 0 && car->target != 0 && DAT_0059111f < car->target->abs_speed) {
        if (I32(grp, 0x3c) < 2) {
            if (0x280 < g_frame_tick - I32(grp, 4))
                timeout = 1;
        } else if ((I32(grp, 0x3c) - 1) * 0x500 < g_frame_tick - I32(grp, 4)) {
            timeout = 1;
        }
    }
    if (timeout)
        copdisp_cop_event(car, 0x18, car->target);
}

/* 0x404740 */
int copbeh_order_type0_in_range(Car *car)
{
    if (*(char **)PSLOT(Car, car, 0x774) != 0 && **(char **)PSLOT(Car, car, 0x774) == 0) {
        if (copbeh_in_order_range(car) != 0)
            return 1;
    }
    return 0;
}

/* a new order was latched: clears the target flags and sets the cop state (0x6bc) for the order type */
/* 0x4047a0 */
void copbeh_apply_order(Car *car)
{
    unsigned char *slot = car->cop_slot;
    unsigned char type;

    U8(&car->cop_flags, 0) &= 0xef;
    car->aux_a_enable = 0;
    copbeh_remove_spikes(car);
    type = *slot;
    if (type == 6 || type == 7 || type == 8) {
        if (car->cop_group != 0 && (car->cop_flags & 0x80) == 0)
            copbeh_abort_pursuit(car);
    }
    if (car->target != 0 && car->cop_group == 0)
        car->target = 0;
    switch (type) {
    case 0:
        if (copbeh_in_order_range(car) == 0) {
            car->cop_state = 1;
            copbeh_try_turnaround(car, 0);
            return;
        }
        car->cop_state = 4;
        return;
    case 1:
        car->cop_state = 2;
        return;
    default:
        car->cop_state = 1;
        if ((car->ai_flags & 0x200) != (unsigned int)slot[6]) {
            copbeh_push_state_3(car);
            return;
        }
        break;
    case 3:
        if (copbeh_in_order_range(car) == 0) {
            copbeh_try_turnaround(car, 0);
            car->cop_state = 9;
            U8(&car->cop_flags, 0) |= 0x10;
            car->aux_a_enable = 1;
        }
        copdisp_cop_event(car, 1, car);
        return;
    case 4:
        copdisp_cop_event(car, 1, car);
        if (copbeh_in_order_range(car) != 0) {
            U8(&car->cop_flags, 0) &= 0xef;
            car->aux_a_enable = 1;
            car->cop_state = 10;
            return;
        }
        U8(&car->cop_flags, 0) |= 0x10;
        car->aux_a_enable = 1;
        car->cop_state = 9;
        copbeh_try_turnaround(car, 0);
        return;
    case 5:
        if (copdisp_cop_event(car, 1, car) != 0)
            car->aux_a_enable = 1;
        if (copbeh_in_order_range(car) != 0) {
            car->cop_state = 4;
            return;
        }
        car->cop_state = 9;
        copbeh_try_turnaround(car, 0);
        return;
    case 6:
        if (car->damage_d <= DAT_00591127)
            car->order_timer = g_frame_tick + 0x180;
        else
            car->order_timer = 0;
        car->cop_state = 0xb;
        return;
    case 7:
        if ((car->cop_flags & 0x80) == 0) {
            car->target = *(Car **)PSLOT_DATA(slot + 0x10);
            S16(slot, 2) = (short)wrap_node(car->target->track_pos.node, DIR_MATCH(car->target->ai_flags) ? 0x30 : -0x30);
            slot[4] = 0x41;
            slot[5] = 0;
            if (copbeh_in_order_range(car) != 0) {
                car->cop_state = 7;
                return;
            }
            car->cop_state = 9;
            copbeh_try_turnaround(car, 0);
        }
    }
}

/* main per-cop update (called every tick): runs the state machine on Car.cop_state (0x6bc) */
/* 0x404cc0 */
void copbeh_update_car_state(Car *car)
{
    char type;

    if (aitrack_update_spawn_state((unsigned int *)car) == 0)
        return;
    memset((void *)&DAT_005cb414, 0, 0x14);
    U8(car, 0x5a9) &= 0xf3;
    aitrack_clear_flag_when_aligned(car);
    copbeh_update_near_traffic_flag(car);
    U8(car, 0x6c5) &= 0xfb;
    copbeh_update_spike_strip(CAR(car));
    if (copdisp_latch_cop_order(car) != 0)
        copbeh_apply_order(CAR(car));
    switch (I32(car, 0x6bc)) {
    default:
        I32(car, 0x6bc) = 1;
        I32(car, 0x6c0) = 1;
        /* fall through */
    case 1:
        copbeh_set_target_speed(car, 1.19f, 0.0f);
        aitrack_begin_lane_scan(car);
        aitraf_match_car_ahead_speed(car);
        aitrack_evaluate_lanes(CAR(car));
        aitrack_choose_lane_and_offset(car);
        if (copbeh_pick_target(CAR(car)) != 0)
            I32(car, 0x6bc) = 6;
        if (copbeh_order_type0_in_range(car) != 0) {
            I32(car, 0x6bc) = 4;
            return;
        }
        break;
    case 2:
        copbeh_set_target_speed(car, 1.19f, 0.0f);
        aitrack_begin_lane_scan(car);
        aitraf_match_car_ahead_speed(car);
        aitrack_evaluate_lanes(CAR(car));
        aitrack_choose_lane_and_offset(car);
        if (copbeh_pick_target(CAR(car)) != 0)
            I32(car, 0x6bc) = 6;
        if (copbeh_in_order_range(car) != 0) {
            U8(car, 0x6c4) &= 0xdf;
            return;
        }
        if ((U8(car, 0x6c4) & 0x20) == 0) {
            copbeh_try_turnaround(car, 0);
            U8(car, 0x6c4) |= 0x20;
            return;
        }
        break;
    case 3:
        aitrack_begin_lane_scan(car);
        copbeh_set_target_speed(car, 0.0f, 17.8812f);
        aitrack_penalize_lanes_hazards(car);
        aitrack_penalize_lanes_obstacles(car);
        aitrack_adjust_lanes_for_speed_diff(car);
        aitrack_penalize_adjacent_close_cars(car);
        aitrack_choose_lane_and_offset(car);
        if (copbeh_pick_target(CAR(car)) == 0) {
            if (F32(car, 0x824) <= DAT_0059112f) {
                if (aitrack_segment_is_clear(I32(car, 0xf8)) == 0) {
                    copbeh_raise_status_events(CAR(car));
                    return;
                }
                copbeh_flip_direction(car);
                I32(car, 0x6bc) = I32(car, 0x6c0);
            }
        } else {
            I32(car, 0x6bc) = 6;
        }
        copbeh_raise_status_events(CAR(car));
        return;
    case 4:
        aitrack_begin_lane_scan(car);
        copbeh_set_target_speed(car, 0.0f, 6.5f);
        copbeh_vote_lane_by_position(car);
        aitrack_penalize_lanes_hazards(car);
        aitrack_penalize_lanes_obstacles(car);
        aitrack_adjust_lanes_for_speed_diff(car);
        aitrack_penalize_adjacent_close_cars(car);
        aitrack_choose_lane_and_offset(car);
        if (copbeh_lane_out_of_range(car) == 0) {
            if (copbeh_pick_target(CAR(car)) != 0)
                I32(car, 0x6bc) = 6;
        } else {
            I32(car, 0x6bc) = 5;
        }
        copbeh_raise_status_events(CAR(car));
        return;
    case 5:
        aitrack_begin_lane_scan(car);
        I32(car, 0x804) = 0;
        aitrack_try_activate_car(CAR(car));
        if (**(char **)PSLOT(Car, car, 0x774) == 5)
            copbeh_deploy_spikes(CAR(car));
        if (copbeh_pick_target(CAR(car)) != 0) {
            I32(car, 0x6bc) = 6;
            return;
        }
        if (copbeh_lane_out_of_range(car) == 0) {
            I32(car, 0x6bc) = 4;
            return;
        }
        break;
    case 6:
        aitrack_begin_lane_scan(car);
        copbeh_compute_target_relation(CAR(car));
        if (copbeh_check_engage_conditions(CAR(car)) == 0) {
            if (copbeh_should_drop_target(CAR(car)) != 0) {
                copbeh_abort_pursuit(car);
                I32(car, 0x6bc) = 1;
                copbeh_raise_status_events(CAR(car));
                return;
            }
            copbeh_flip_for_target(CAR(car));
            copbeh_chase_speed_close(CAR(car));
            copbeh_raise_group_excess_speed(car->target);
            aitrack_evaluate_lanes(CAR(car));
            copbeh_vote_lanes_for_pursuit(CAR(car));
            aitrack_choose_lane_and_offset(car);
            copbeh_check_chase_timeout(CAR(car));
        } else {
            I32(car, 0x6bc) = 8;
            copbeh_elect_leader_and_engage(CAR(car));
        }
        copbeh_raise_status_events(CAR(car));
        return;
    case 7:
        aitrack_begin_lane_scan(car);
        copbeh_compute_target_relation(CAR(car));
        copbeh_flip_for_target(CAR(car));
        copbeh_chase_speed_far(CAR(car));
        aitrack_evaluate_lanes(CAR(car));
        aitrack_choose_lane_and_offset(car);
        copbeh_handle_queued_signal(CAR(car), 0);
        copbeh_raise_status_events(CAR(car));
        return;
    case 8:
        I32(car, 0x804) = 0;
        aitrack_try_activate_car(CAR(car));
        if (S16(car, 0x1a4) == 0 && 0x3f666666 < I32(car, 0x80))
            U8(car, 5) = 1;
        if (car->cop_group != 0 && I32(car->cop_group, 8) < g_frame_tick)
            copbeh_complete_catch(CAR(car));
        if (car->target == 0) {
            copdisp_cop_event(CAR(car), 0xd, car);
            I32(car, 0x6bc) = 1;
            U8(car, 5) = 0;
            return;
        }
        break;
    case 9: {
        int ev;

        copbeh_set_target_speed(car, 2.0f, 0.0f);
        aitrack_begin_lane_scan(car);
        aitraf_match_car_ahead_speed(car);
        aitrack_evaluate_lanes(CAR(car));
        aitrack_choose_lane_and_offset(car);
        type = **(char **)PSLOT(Car, car, 0x774);
        if (type == 7 && car->target != 0) {
            Car *t = car->target;
            char *slot = CPP(CAR(car), 0x774);

            S16(slot, 2) = (short)wrap_node(I32(t, 0xf8), DIR_MATCH9(t) ? 0x30 : -0x30);
            S16(slot, 4) = 0x41;
            copbeh_handle_queued_signal(CAR(car), 1);
        } else {
            if (copbeh_pick_target(CAR(car)) != 0) {
                I32(car, 0x6bc) = 6;
                return;
            }
        }
        if (copbeh_in_order_range(car) == 0) {
            copbeh_try_turnaround(car, 0);
            if (**(char **)PSLOT(Car, car, 0x774) != 3)
                goto raise9;
            if (copbeh_target_ahead_30(car) == 0) {
                if (copbeh_target_ahead_10(car) == 0)
                    goto raise9;
                ev = 0x1b;
            } else {
                ev = 0x1c;
            }
        } else {
            U8(car, 0x6c4) &= 0xef;
            I32(car, 0x6ec) = 1;
            type = **(char **)PSLOT(Car, car, 0x774);
            if (type == 4) {
                I32(car, 0x6bc) = 10;
            } else if (type == 5) {
                I32(car, 0x6bc) = 4;
            } else if (type == 7) {
                I32(car, 0x6bc) = 7;
            } else {
                I32(car, 0x6bc) = 1;
            }
            ev = 8;
        }
        copdisp_cop_event(CAR(car), ev, car);
    raise9:
        copbeh_raise_status_events(CAR(car));
        return;
    }
    case 10:
        U8(car, 0x6c5) |= 4;
        if (copbeh_update_formation_slot(car) == 0) {
            copbeh_set_target_speed(car, 0.0f, 6.5f);
            copbeh_try_turnaround(car, 1);
            copbeh_flag_if_in_order_range(car);
        } else {
            I32(car, 0x804) = 0;
            aitrack_try_activate_car(CAR(car));
            aitrack_try_activate_car(CAR(car));
            copdisp_cop_event(CAR(car), 0x13, car);
        }
        aitrack_begin_lane_scan(car);
        aitrack_choose_lane_and_offset(car);
        if (copbeh_pick_target(CAR(car)) != 0)
            I32(car, 0x6bc) = 6;
        copbeh_raise_status_events(CAR(car));
        return;
    case 0xb:
        if (car->cop_group != 0)
            copbeh_abort_pursuit(car);
        I32(car, 0x804) = 0;
        aitrack_try_activate_car(CAR(car));
        I32(car, 0x838) = 0;
        if (I32(car, 0x6e0) != 0) {
            if (g_frame_tick <= I32(car, 0x6e0))
                return;
            carupd_respawn_car_offset(CAR(car), 6);
            I32(car, 0x6bc) = 5;
        }
    }
}

/* ================================ police helicopters (aiheli_*) ================================
   Helicopter Car (raw offsets): +0x144 flag, +0x1f0 bit0 searchlight on / bit1 / bit2 target isnear, +0x288 state,
   +0x28c/+0x290 event masks, +0x294 time, +0x298 order block, +0x29c target car, +0x2a0 follow speed,
   +0x2a4 heading (revolutions), +0x2ac cruise speed, +0x2b0, +0x2c0 throttle level (-2..2), +0x330 flag.
   Shared scratch: 0x5cbc0c vector to target ahead, 0x5cbc30 vector to target, 0x5cbc3c distance (float bits
   compared as ints), 0x5cbc40 segment delta. */

/* binds the order blocks (0x5cbc44, 0xc each) to the helicopters and clears their event masks */
/* 0x405630 */
void aiheli_reset_state(void)
{
    int i;

    memset((void *)&DAT_005cbc44, 0, 0xc);
    memset((void *)&DAT_005cbc0c, 0, 0x38);
    for (i = 0; i < g_copter_count; i++) {
        PP((((char * *)&g_heli_cars))[i], 0x298) = (char *)&DAT_005cbc44 + i * 0xc;
        I32((((char * *)&g_heli_cars))[i], 0x28c) = 0;
        I32((((char * *)&g_heli_cars))[i], 0x290) = 0;
    }
}

/* 0x4056d0 */
void aiheli_noop(void)
{
}

/* 0x4056e0 */
void aiheli_reset_unit(char *heli)
{
    I32(heli, 0x288) = 0;
    HORDER(heli) = 0;
    HTARGET(heli) = 0;
    I32(heli, 0x2a0) = 0;
    I32(heli, 0x2a4) = 0;
    I32(heli, 0x2a8) = 0;
    I32(heli, 0x2ac) = 0;
    I32(heli, 0x2b0) = 0;
    I32(heli, 0x2b4) = 0;
    I32(heli, 0x2b8) = 0;
    I32(heli, 700) = 0;
    I32(heli, 0x330) = 0;
}

/* heading (0x2a4) towards the nearest of the order's start / middle / end road nodes */
/* 0x405790 */
void aiheli_pick_nearest_order_point(char *heli)
{
    CC_F32 float v[6];
    CC_F32 float d0, d1, d2, best;
    int mid, end, idx;
    void *o;

    if (HORDER(heli) != 0) {
        o = PP(CAR(heli), 0x298);
        v[0] = NODES[S16(o, 2)].pos[0] - F32(heli, 8);
        v[3] = NODES[S16(o, 2)].pos[2] - F32(heli, 0x10);
        d0 = v[3] * v[3] + v[0] * v[0];
        o = PP(CAR(heli), 0x298);
        mid = wrap_node(S16(o, 2), S16(o, 4) / 2);
        v[1] = NODES[mid].pos[0] - F32(heli, 8);
        v[4] = NODES[mid].pos[2] - F32(heli, 0x10);
        d1 = v[4] * v[4] + v[1] * v[1];
        o = PP(CAR(heli), 0x298);
        end = wrap_node(S16(o, 2), S16(o, 4));
        v[2] = NODES[end].pos[0] - F32(heli, 8);
        v[5] = NODES[end].pos[2] - F32(heli, 0x10);
        d2 = v[5] * v[5] + v[2] * v[2];
        best = d0;
        if (d1 < d0)
            best = d1;
        idx = (d1 < d0);
        if (d2 < best) {
            idx = 2;
            best = d2;
        }
        F32(heli, 0x2a4) = (float)math_atan2(v[idx], v[idx + 3]);
    }
}

/* +0x144 == 0 and the helicopter's segment is inside its order range */
/* 0x4059a0 */
int aiheli_in_order_range(char *heli)
{
    void *o;

    if (I32(heli, 0x144) == 0) {
        o = PP(CAR(heli), 0x298);
        if (aitrack_segment_in_range(I32(heli, 0xf8), S16(o, 2), S16(o, 4)) != 0)
            return 1;
    }
    return 0;
}

/* checks the tracked racer and fires the radio events (copdisp_send_racer_event) */
/* 0x405a00 */
void aiheli_check_target_events(char *heli)
{
    Car *target = HTARGET(heli);
    char *grp;
    int ev = 0, changed = 0, i, sec, seg;
    Car *nearest = 0;
    CC_F32 float best;
    unsigned char b45, b46;

    if (target == 0)
        return;
    grp = target->cop_group;
    if (0x433dffff < DAT_005cbc3c)
        return;
    if ((U8(heli, 0x1f0) & 1) != 0)
        ev = copdisp_send_racer_event(heli, 7, target);
    if (0.0f <= target->up[1] || target->airborne_count != 0)
        U32(heli, 0x290) = U32(heli, 0x290) & ~DAT_005cbd14;
    else
        ev = copdisp_send_racer_event(heli, 5, target);
    if (aitrack_car_lane_invalid(target) == 0)
        U32(heli, 0x290) = U32(heli, 0x290) & ~DAT_005cbd0c;
    else
        ev = copdisp_send_racer_event(heli, 3, target);
    sec = aitrack_lookup_section_ahead(target);
    b45 = (unsigned char)((unsigned int)sec >> 24);
    b46 = (unsigned char)((unsigned int)sec >> 16);
    if (U8(target, 0x5f0) != b45
        || (U8(target, 0x5f1) != b46 && 1 < (unsigned int)U8(target, 0x5f1) + (unsigned int)b46))
        changed = 1;
    if (changed) {
        ev = copdisp_send_racer_event(heli, 1, target);
        U32(target, 0x5f0) = (int)(short)((unsigned short)sec & 0xff) << 16 | (unsigned int)b46 << 8 | b45;
    } else if (target->abs_speed > DAT_00591137) {
        ev = copdisp_send_racer_event(heli, 0xe, target);
    }
    if (ev != 0)
        return;
    best = 60.0f;
    for (i = 0; i < I32(grp, 0x3c); i++) {
        float d = vmath_vec3_distance(FP(PP(grp, 0x40 + i * 4), 8), target->pos);

        if (d < best) {
            nearest = *(Car **)PSLOT_DATA(grp + 0x40 + i * 4);
            best = d;
        }
    }
    if (nearest == 0) {
        for (i = 0; i < g_661a64; i++) {
            if (g_car_ptrs_racers[i] != target
                && vmath_vec3_distance(g_car_ptrs_racers[i]->pos, target->pos) < DAT_00591157
                && DAT_00591147 < target->abs_speed && DAT_00591147 < g_car_ptrs_racers[i]->abs_speed) {
                ev = copdisp_send_racer_event(heli, 0xd, target);
                break;
            }
        }
    } else {
        if (g_opt_mir != 0 && target->signal_state == 0)
            ev = copdisp_send_racer_event(heli, 6, target);
        if (ev == 0 && (nearest->cop_flags & 0x40) != 0 && target->abs_speed > DAT_0059113f)
            ev = copdisp_send_racer_event(heli, I32(grp, 0x28) < 3 ? 8 : 10, target);
        if (ev == 0 && target->abs_speed > DAT_00591147 && nearest->abs_speed + DAT_0059114f < target->abs_speed) {
            ev = copdisp_send_racer_event(heli, 0xb, target);
            if (ev != 0)
                return;
        }
    }
    if (ev != 0)
        return;
    for (i = 0; i < 4; i++) {
        char *slot = (char *)(((unsigned char *)&g_owners)) + i * 0x210;

        if (I32(slot, 0) == 1) {
            seg = wrap_node(I32(slot, 4), (g_reverse_dir == 0 ? 1 : -1) * 5);
            if (aitrack_segment_in_range(target->track_pos.node, seg, 10) != 0)
                copdisp_send_racer_event(heli, 0x10, target);
        }
    }
}

/* flags the target as "seen" (prox flag 4) when it lies inside the searchlight cone */
/* 0x405f30 */
void aiheli_note_target_in_view(char *heli)
{
    int dist = DAT_005cbc3c;
    Car *target = HTARGET(heli);
    float dir[3];
    float v[3];

    dir[0] = DAT_005abc2c;
    dir[1] = DAT_005abc30;
    dir[2] = DAT_005abc34;
    if (target != 0 && ((*(unsigned int *)&g_flags_d30) & 0x20) != 0) {
        U8(target, 0x69c) &= 0xfb;
        if (dist < 0x42700000 && F32(heli, 0x32c) < DAT_0059115f) {
            v[0] = F32(target, 8) - F32(heli, 8);
            v[1] = F32(target, 0xc) - F32(heli, 0xc);
            v[2] = F32(target, 0x10) - F32(heli, 0x10);
            vmath_vec3_normalize(v);
            if (DAT_00591167 < vec3_dot(dir, v)) {
                replay_note_event(10, I32(target, 0x1e8));
                U8(target, 0x69c) |= 4;
            }
        }
    }
}

/* aims the searchlight matrix (heli+0x1f8) at the target and fills the light block */
/* 0x406020 */
void aiheli_update_searchlight(char *heli)
{
    CC_F32 float pitch, yaw;
    CC_F32 float dx, dy, hy, dz, h;
    Car *t;
    CC_F32 float f1, f2, f3;

    if ((U8(heli, 0x1f0) & 1) != 0) {
        if (HTARGET(heli) != 0) {
            t = HTARGET(heli);
            if (bworldsm_node_side_test_obj(FP(t, 8), I32(t, 0xf8), &t->track_pos) != 0)
                return;
        }
        if (HTARGET(heli) == 0) {
            pitch = 0.24f;
            yaw = 0.0f;
        } else {
            t = HTARGET(heli);
            dx = F32(t, 8) - F32(heli, 0x240);
            dy = F32(t, 0xc);
            hy = F32(heli, 0x244);
            dz = F32(t, 0x10) - F32(heli, 0x248);
            h = math_fpass(dz * dz + dx * dx);
            yaw = (float)math_atan2(dx, dz);
            pitch = fabs((float)math_atan2(dy - hy, h));
        }
        mat3_make_rot_y(FP(heli, 0x1f8), yaw);
        mat3_rotate_x(FP(heli, 0x1f8), pitch, FP(heli, 0x1f8));
        if (DAT_007c3d4c == 1 && g_render_mode != 0) {
            I32(heli, 0x258) = 0x3f800000;
            I32(heli, 0x25c) = 0x42c80000;
            I32(heli, 0x260) = 0x43480000;
            U32(heli, 0x264) = 0xe0dbe0f0;
        } else {
            I32(heli, 0x258) = 0x3f800000;
            I32(heli, 0x25c) = 0x42c80000;
            I32(heli, 0x260) = 0x43480000;
            U32(heli, 0x264) = 0xffefefff;
        }
        I32(heli, 0x268) = 0;
        I32(heli, 0x274) = 1;
        I32(heli, 0x278) = 0x40c00000;
        mat3_transpose(FP(heli, 0x1f8), FP(heli, 0x21c));
        f1 = -F32(heli, 0x240);
        f2 = -F32(heli, 0x244);
        f3 = -F32(heli, 0x248);
        F32(heli, 0x24c) = f3 * F32(heli, 0x234) + f2 * F32(heli, 0x228) + f1 * F32(heli, 0x21c);
        F32(heli, 0x250) = f3 * F32(heli, 0x238) + f2 * F32(heli, 0x22c) + f1 * F32(heli, 0x220);
        F32(heli, 0x254) = f3 * F32(heli, 0x23c) + f2 * F32(heli, 0x230) + f1 * F32(heli, 0x224);
        PP(CAR(heli), 0x26c) = (void *)&DAT_008aa3e8;
        I32(heli, 0x270) = 0;
    }
}

/* prox flag 2 on the racers within the helicopter's range (190, scaled in the special modes) */
/* 0x4062d0 */
void aiheli_flag_nearby_cars(char *heli)
{
    CC_F32 float range = 190.0f;
    int i, isnear;
    Car *c;

    if (g_opt_dir != 0)
        range = range * DAT_0059116f;
    if (g_opt_mir != 0)
        range = range * DAT_00591177;
    for (i = 0; i < g_661a64; i++) {
        c = g_car_ptrs_racers[i];
        c->prox_flags = c->prox_flags & 0xfd;
        isnear = 0;
        if (HTARGET(heli) == c) {
            isnear = 1;
        } else if ((g_aicar_section_table[1 + c->track_pos.node * 4] & 2) == 0) {
            if (c->signal_state != 0)
                range = 190.0f;
            if (vmath_vec3_distance(c->pos, FP(heli, 8)) < range)
                isnear = 1;
        }
        if (isnear)
            c->prox_flags = c->prox_flags | 2;
    }
}

/* keeps the order range centred on the group leader: length from his speed and distance, start = half before */
/* 0x4063d0 */
void aiheli_update_range_around_target(int *heli)
{
    int *o = (int *)HORDER(heli);
    int *grp, half;
    Car *leader;
    float *v = (float *)&DAT_005cbc30;
    CC_F32 float f;

    if (o != 0) {
        grp = *(int **)PSLOT_DATA(o + 2);
        if (grp != 0 && *grp != 0 && grp[0xf] != 0) {
            leader = (*(Car **)PSLOT_DATA((unsigned int *)grp + (4)));
            vec3_array_sub(1, FP(leader, 8), (float *)(heli + 2), v);
            f = (float)(cc_sqrt((double)v[2] * v[2] + (double)v[0] * v[0]) * DAT_0059117f);
            S16(o, 4) = (short)cc_fistp(F32(leader, 0x824) * f * DAT_00591187 * DAT_0059118f) * 2;
            if (S16(o, 4) < 0x14)
                S16(o, 4) = 0x14;
            if (DIR_MATCH9(leader))
                half = -(-S16(o, 4) / 2);
            else
                half = -S16(o, 4) / 2;
            S16(o, 2) = (short)wrap_node(I32(leader, 0xf8), half);
        }
    }
}

/* target = the leader of the order's group when it is racing, on road and within 50 segments */
/* 0x4067a0 */
int aiheli_acquire_target(char *heli)
{
    int *grp;
    int node, d, flag4, r = 0;
    Car *leader;
    char *o;

    HTARGET(heli) = 0;
    U8(heli, 0x1f0) &= 0xfe;
    if (HORDER(heli) != 0 && (grp = *(int **)PSLOT_DATA(HORDER(heli) + 8), grp != 0) && *grp != 0) {
        leader = (*(Car **)PSLOT_DATA((unsigned int *)grp + (4)));
        node = I32(leader, 0xf8);
        if (leader != 0 && ((U8(leader, 0x1f8) & 1) == 0 || I32(leader, 0x2ac) != 3)
            && ((U8(leader, 0x1f8) & 1) == 0 || I32(leader, 0x2ac) != 4)
            && (g_aicar_section_table[1 + node * 4] & 2) == 0) {
            d = aitrack_segment_delta(I32(heli, 0xf8), node);
            flag4 = g_opt_mir;
            if (d < 1)
                d = -d;
            if (d < 0x32) {
                HTARGET(heli) = leader;
                if (flag4 != 0 || g_opt_dir != 0)
                    U8(heli, 0x1f0) |= 1;
            } else if (I32(PC(HORDER(heli), 8), 0x3c) != 0) {
                o = HORDER(heli);
                S16(o, 2) = (short)node;
                S16(o, 4) = 10;
                r = 1;
            }
        }
    }
    return r;
}

/* clears the searchlight flag when the target is too far or too steep relative to the helicopter */
/* 0x4068f0 */
void aiheli_update_track_flag(char *heli)
{
    float v[3];
    Car *t;

    if (HTARGET(heli) != 0) {
        v[0] = DAT_005cbc30;
        v[1] = DAT_005cbc34;
        v[2] = DAT_005cbc38;
        if (g_opt_mir != 0 || g_opt_dir != 0)
            U8(heli, 0x1f0) |= 1;
        t = HTARGET(heli);
        if (DAT_00591197 < cc_sqrt(((double)F32(heli, 0x10) - F32(t, 0x10)) * ((double)F32(heli, 0x10) - F32(t, 0x10))
                                + ((double)F32(heli, 8) - F32(t, 8)) * ((double)F32(heli, 8) - F32(t, 8))))
            U8(heli, 0x1f0) &= 0xfe;
        vmath_vec3_normalize(v);
        if (DAT_0059119b < v[1])
            U8(heli, 0x1f0) &= 0xfe;
    }
}

/* vector from the helicopter to the road node 15 segments ahead of the target (the stack float is unused) */
/* 0x4069b0 */
Vec3f aiheli_vec_to_target_ahead(char *heli, float unused)
{
    Vec3f r;
    float v[3];
    float p[3];
    int node;
    Car *t;
    TrackNode *tn;

    v[0] = DAT_005cbc50;
    v[1] = DAT_005cbc54;
    v[2] = DAT_005cbc58;
    if (HTARGET(heli) != 0) {
        t = HTARGET(heli);
        node = wrap_node(I32(t, 0xf8), DIR_MATCH9(t) ? -0xf : 0xf);
        tn = NODES + node;
        p[0] = tn->pos[0];
        p[1] = tn->pos[1];
        p[2] = tn->pos[2];
        vec3_array_sub(1, p, FP(heli, 8), v);
    }
    r.x = v[0];
    r.y = v[1];
    r.z = v[2];
    return r;
}

/* distance / ahead vector / segment delta to the target; 0 when there is no (or a finished) target */
/* 0x406c00 */
int aiheli_update_target_geometry(char *heli)
{
    Car *t = HTARGET(heli);
    CC_F32 float len;
    Vec3f a;

    if (t != 0 && ((U8(t, 0x1f8) & 1) == 0 || I32(t, 0x2ac) != 3) && ((U8(t, 0x1f8) & 1) == 0 || I32(t, 0x2ac) != 4)) {
        float *dv = (float *)&DAT_005cbc30;
        float *av = (float *)&DAT_005cbc0c;

        vec3_array_sub(1, FP(t, 8), FP(heli, 8), dv);
        (*(float *)&DAT_005cbc3c) = (float)cc_sqrt((double)dv[2] * dv[2] + (double)dv[0] * dv[0]);
        a = aiheli_vec_to_target_ahead(heli, 1.0f);
        av[0] = a.x;
        av[1] = a.y;
        av[2] = a.z;
        len = (float)cc_sqrt((double)av[2] * av[2] + (double)av[0] * av[0]);
        if (*(int *)&len > 0x43fa0000)
            U8(heli, 0x1f0) &= 0xfb;
        else
            U8(heli, 0x1f0) |= 4;
        DAT_005cbc40 = aitrack_segment_delta(I32(heli, 0xf8), I32(t, 0xf8));
        return 1;
    }
    return 0;
}

/* 0x406d20 */
void aiheli_set_heading_from_yaw(char *heli)
{
    F32(heli, 0x2a4) = I32(heli, 0xd4) * DAT_0059119f;
    if (F32(heli, 0x2a4) < 0.0f)
        F32(heli, 0x2a4) = F32(heli, 0x2a4) + 1.0f;
}

/* heading from the yaw, or towards a road node ahead (speed based) when flying */
/* 0x406d70 */
void aiheli_update_heading_a(char *heli)
{
    int n;

    if (I32(heli, 0x144) != 0 || DAT_005911a7 <= fabs(F32(heli, 0x19c))) {
        n = (int)cc_fistp(fabs(F32(heli, 0x19c)) * DAT_005911af * DAT_005911b7);
        n = wrap_node(I32(heli, 0xf8), n);
        F32(heli, 0x2a4) = (float)math_atan2(NODES[n].pos[0] - F32(heli, 8), NODES[n].pos[2] - F32(heli, 0x10));
        if (F32(heli, 0x2a4) < 0.0f)
            F32(heli, 0x2a4) = F32(heli, 0x2a4) + 1.0f;
    } else {
        aiheli_set_heading_from_yaw(heli);
    }
}

/* 0x406ed0 */
void aiheli_update_heading_b(char *heli)
{
    if (HTARGET(heli) == 0 || DAT_005cbc40 < -0x6b) {
        aiheli_update_heading_a(heli);
    } else {
        F32(heli, 0x2a4) = (float)math_atan2(DAT_005cbc0c, DAT_005cbc14);
        if (F32(heli, 0x2a4) < 0.0f)
            F32(heli, 0x2a4) = F32(heli, 0x2a4) + 1.0f;
    }
}

/* follow speed (0x2a0): the target's speed (+const when far, 1.0 when 6+ segments away) */
/* 0x406f40 */
void aiheli_set_follow_speed(char *heli)
{
    if (HTARGET(heli) == 0) {
        I32(heli, 0x2a0) = 0;
        return;
    }
    if ((U8(heli, 0x1f0) & 4) != 0) {
        I32(heli, 0x2a0) = I32(HTARGET(heli), 0x824);
        return;
    }
    if (DAT_005cbc40 < 6) {
        F32(heli, 0x2a0) = F32(HTARGET(heli), 0x824) + DAT_005911bf;
        return;
    }
    I32(heli, 0x2a0) = 0x3f800000;
}

/* 0x406fd0 */
void aiheli_set_cruise_speed_a(char *heli)
{
    if ((U8(heli, 0x1f0) & 4) == 0 || I32(heli, 0x144) != 0)
        I32(heli, 0x2ac) = 0x41c80000;
    else
        I32(heli, 0x2ac) = 0x41200000;
    F32(heli, 0x2ac) = I32(heli, 0x2d4) * DAT_005911c7 + F32(heli, 0x2ac);
}

/* 0x407040 */
void aiheli_set_cruise_speed_b(char *heli)
{
    if (DAT_005911cf <= F32(heli, 0x2a0))
        I32(heli, 0x2ac) = 0x42480000;
    else
        I32(heli, 0x2ac) = 0x420c0000;
    F32(heli, 0x2ac) = I32(heli, 0x2d4) * DAT_005911d7 + F32(heli, 0x2ac);
}

/* throttle level (0x2c0, -2..2) from the ratio of the current speed (+0xdc) to the cruise speed */
/* 0x4070a0 */
void aiheli_select_throttle_level(char *heli)
{
    CC_F32 float cruise, speed;

    I32(heli, 0x330) = 1;
    cruise = F32(heli, 0x2ac);
    speed = F32(heli, 0xdc);
    if (cruise * DAT_005911df < speed) {
        I32(heli, 0x2c0) = 2;
        return;
    }
    if (cruise * DAT_005911e7 < speed) {
        I32(heli, 0x2c0) = 1;
        return;
    }
    if (cruise * DAT_005911ef < speed) {
        I32(heli, 0x2c0) = 0;
        return;
    }
    if (cruise * DAT_005911f7 < speed) {
        I32(heli, 0x2c0) = -1;
        return;
    }
    I32(heli, 0x2c0) = -2;
}

/* plans the order range (start segment / length) for the new order and sets the helicopter state */
/* 0x407180 */
void aiheli_plan_order_range(char *heli)
{
    unsigned char *o = PP(CAR(heli), 0x298);
    int len, half, start;
    Car *leader;
    CC_F32 float f;
    float *v = (float *)&DAT_005cbc30;

    switch (*o) {
    default:
        return;
    case 3:
        I32(heli, 0x288) = 3;
        PC(o, 8) = 0;
        return;
    case 4:
        leader = PCAR(PC(o, 8), 0x10);
        vec3_array_sub(1, FP(leader, 8), FP(heli, 8), v);
        f = (float)(cc_sqrt((double)v[2] * v[2] + (double)v[0] * v[0]) * DAT_005911ff);
        if (I32(heli, 0x330) == 0)
            f = f + DAT_00591207;
        len = cc_fistp(f * DAT_0059120f * DAT_00591217);
        if (DIR_MATCH9(leader))
            half = -(-len / 2);
        else
            half = -len / 2;
        S16(o, 2) = (short)wrap_node(I32(leader, 0xf8), half);
        S16(o, 4) = (short)len;
        if (aiheli_in_order_range(heli) != 0) {
            I32(heli, 0x288) = 3;
            return;
        }
        I32(heli, 0x288) = 4;
        return;
    case 5:
        break;
    }
    leader = PCAR(PC(o, 8), 0x10);
    vec3_array_sub(1, FP(leader, 8), FP(heli, 8), v);
    f = (float)(cc_sqrt((double)v[2] * v[2] + (double)v[0] * v[0]) * DAT_005911ff) * DAT_0059121f;
    if (I32(heli, 0x330) == 0)
        f = f + DAT_00591207;
    len = cc_fistp(F32(leader, 0x824) * f * DAT_00591217);
    if (g_lap_mode == 1) {
        S16(o, 4) = (short)len + (short)(len / 2);
        if (0.0f < F32(leader, 0x820))
            len = len / 2;
        start = DIR_MATCH9(leader) ? len : -len;
        S16(o, 2) = (short)wrap_node(I32(leader, 0xf8), start);
    } else {
        S16(o, 2) = (short)I32(leader, 0xf8);
        S16(o, 4) = (short)len;
    }
    copdisp_send_heli_event(heli, 2, 0);
    if (I32(heli, 0x288) == 3 && aiheli_in_order_range(heli) == 0)
        I32(heli, 0x288) = 4;
}

/* per-helicopter state machine: 3 cruise to the order, 4 move to the range, 2 follow target, 5 take off, 7 idle */
/* 0x4077a0 */
void aiheli_update(int *heli)
{
    int r;

    copdisp_random_radio_chatter();
    if (copdisp_latch_heli_order(heli) != 0)
        aiheli_plan_order_range((char *)heli);
    switch (heli[0xa2]) {
    default:
        heli[0xa2] = 7;
        /* fall through */
    case 7:
        heli[0xac] = 0;
        if (*HORDER(heli) != 1) {
            heli[0xa5] = g_frame_tick;
            copdisp_send_heli_event(heli, 0, 0);
            heli[0xa2] = 5;
            return;
        }
        break;
    case 1:
        break;
    case 2:
        if (aiheli_update_target_geometry((char *)heli) != 0) {
            if ((g_aicar_section_table[1 + I32(HTARGET(heli), 0xf8) * 4] & 2) == 0) {
                aiheli_update_heading_b((char *)heli);
                aiheli_set_follow_speed((char *)heli);
                aiheli_set_cruise_speed_a((char *)heli);
                aiheli_select_throttle_level((char *)heli);
                aiheli_note_target_in_view((char *)heli);
                aiheli_update_searchlight((char *)heli);
                aiheli_check_target_events((char *)heli);
                heli[0xa3] = heli[0xa3] & ~DAT_005cbd1c;
            } else {
                copdisp_send_racer_event(heli, 0x12, HTARGET(heli));
                HTARGET(heli) = 0;
                heli[0xa2] = 3;
            }
            aiheli_flag_nearby_cars((char *)heli);
            aiheli_update_track_flag((char *)heli);
            return;
        }
        copdisp_send_heli_event(heli, 6, 0);
        aiheli_update_track_flag((char *)heli);
        break;
    case 3:
        aiheli_update_heading_a((char *)heli);
        heli[0xa8] = 0x41f00000;
        aiheli_set_cruise_speed_b((char *)heli);
        aiheli_select_throttle_level((char *)heli);
        aiheli_flag_nearby_cars((char *)heli);
        r = aiheli_acquire_target((char *)heli);
        if (HTARGET(heli) != 0) {
            heli[0xa3] = 0;
            heli[0xa4] = 0;
            copdisp_send_heli_event(heli, 5, HTARGET(heli));
            heli[0xa2] = 2;
            return;
        }
        if (r != 0) {
            heli[0xa2] = 4;
            return;
        }
        break;
    case 4:
        heli[0xa8] = 0x42c80000;
        heli[0xab] = 0x42480000;
        heli[0xac] = 0x41200000;
        aiheli_select_throttle_level((char *)heli);
        aiheli_update_range_around_target(heli);
        if (aiheli_in_order_range((char *)heli) != 0) {
            heli[0xa2] = 3;
            return;
        }
        aiheli_pick_nearest_order_point((char *)heli);
        return;
    case 5:
        if (g_opt_mir != 0 || g_opt_dir != 0)
            U8(heli, 0x1f0) |= 2;
        aiheli_set_heading_from_yaw((char *)heli);
        heli[0xa8] = 0x40a00000;
        heli[0xab] = 0x420c0000;
        aiheli_select_throttle_level((char *)heli);
        if (DAT_00591227 <= F32(heli, 0xdc)) {
            copdisp_send_heli_event(heli, 1, 0);
            heli[0xa2] = 4;
            return;
        }
        break;
    case 6:
    case 8:
        heli[0xac] = 0;
        return;
    }
}
