/* seg007: police AI for cops and racers (aicop_*): lead racer, cop focus/swap, spikes, radar target, pursuit state machine, traffic respawn. */
#include "nfs4.h"
#include <stdlib.h>

#define SPIKE_ACTIVE(i) (*(int *)((char *)&g_spike_slots + (i) * 0x50))
#define SPIKE_NODE(i)   (*(int *)((char *)&DAT_0087f398 + (i) * 0x50))
#define SPIKE_EXPIRE(i) (*(int *)((char *)&DAT_0087f3b0 + (i) * 0x50))
#define CAR_FLAGS_B1(c) (*((unsigned char *)&(c)->cop_flags + 1))   /* byte 0x6c5 */
#define AI_FLAGS_B1(c)  (*((unsigned char *)&(c)->ai_flags + 1))    /* byte 0x5a9 */
#define FLAGS_B0(c)     (*(unsigned char *)&(c)->flags)
/* pointer fields read by raw offset (layout slots, symbols/ptr64/slots.tsv; spec R09b): PCAR of an object of the
   data block (the cop order blocks 0x5cb428), through the mirror; NEAR_CAR of a car, by PSLOT(Car) */
#define PCAR(p, off)    (*(Car **)PSLOT_DATA((char *)(p) + (off)))
#define NEAR_CAR(c)     (*(Car **)PSLOT(Car, c, 0x67c))   /* Car.near_car (+0x67c) */

/* empty function (called from level init) */
/* 0x40b1d0 */
void aicop_noop(void)
{
}

/* level reset: catch speed limit depends on DAT_007c4d4c < DAT_007c4d54; clears focus state */
/* 0x40b1e0 */
void aicop_reset_state(void)
{
    if (g_ai_car_limit < g_ai_car_count)
        *(unsigned int *)&DAT_005cca1c = 0x41a0ee49;
    else
        *(unsigned int *)&DAT_005cca1c = 0x4132cfdf;
    (&g_focus_cop)[0] = 0;
    (&g_focus_cop)[1] = 0;
    (&g_focus_timer)[0] = 0;
    (&g_focus_timer)[1] = 0;
    DAT_005cca18 = 0;
    g_leader = 0;
}

/* when the car is the last setup racer: finds the setup racer with the highest progress (node) */
/* 0x40b240 */
void aicop_find_lead_racer(Car *car)
{
    Car *r;
    int best = 0;
    int i, ahead;

    if (g_ai_car_base - 1 == car->racer_index) {
        g_leader = 0;
        for (i = 0; i < g_ai_car_base; i++) {
            r = g_car_ptrs_setup_racers[i];
            if ((r->flags & 0x20) == 0) {
                if (best <= r->node) {
                    best = r->node;
                    g_leader = r;
                }
            } else {
                r->node = 1;
            }
        }
        DAT_005cca18 = 0;
        if (g_leader != 0 && g_ai_racer_count != 0) {
            ahead = 0;
            for (i = 0; i < g_ai_racer_count; i++) {
                if (best < g_car_ptrs_ai_racers[i]->node) {
                    DAT_005cca18 = 1;
                    ahead++;
                }
            }
            if (g_ai_racer_count == ahead)
                DAT_005cca18 = 2;
        }
    }
}

/* grid slot position of a cop racer, shifted back/forward by its index; lateral offset from the track node lanes */
/* 0x40b340 */
void aicop_get_slot_segment_and_offset(Car *car, int *seg_out, float *pos_out)
{
    float slot_pos[3];
    int slot_seg;
    int i, d, n, base;
    CC_F32 float v;

    slot_pos[0] = (&g_slot_pos0)[0];
    slot_pos[1] = (&g_slot_pos0)[1];
    slot_pos[2] = (&g_slot_pos0)[2];
    *pos_out = 0.0f;
    for (i = 0; i < g_flag_661a84; i++) {
        if (car == g_car_ptrs_cop_racers[i]) {
            carsetup_get_grid_slot((int)((uintptr_t)car ^ (uintptr_t)g_car_ptrs_cop_racers[i]), &slot_seg, slot_pos);
            base = (i / 2) * 2 + 2;
            if (g_reverse_dir == 0) {
                n = slot_seg - base;
                d = slot_seg - base;
                if (-base < 0) {
                    if (n < 0)
                        d += g_track_node_count;
                } else if (n >= g_track_node_count) {
                    d -= g_track_node_count;
                }
            } else {
                n = slot_seg + base;
                d = base + slot_seg;
                if (base < 0) {
                    if (n < 0)
                        d += g_track_node_count;
                } else if (n >= g_track_node_count) {
                    d -= g_track_node_count;
                }
            }
            *seg_out = d;
            if ((g_aicar_track_dir_sign > 0) == (i % 2 == 0))
                v = (float)g_track_nodes[*seg_out].right_lanes * g_track_nodes[*seg_out].right_lane_width;
            else
                v = -((float)g_track_nodes[*seg_out].left_lanes * g_track_nodes[*seg_out].left_lane_width);
            *pos_out = v * DAT_005914a0;
        }
    }
    pos_out[2] = 0.0f;
    pos_out[1] = 0.5f;
}

/* pushes target messages (kinds 1/2) to the cops that chase this car */
/* 0x40b510 */
void aicop_dispatch_target_messages(Car *car)
{
    Car *other;
    int i, cnt = 0;

    if (g_conntype == 0) {
        if (car->input_cmd_46c != 0) {
            for (i = 0; i < g_num_cops; i++) {
                if (g_car_ptrs_cops[i]->target == car) {
                    aidrv_queue_push(car, 1, g_car_ptrs_cops[i]);
                    cnt++;
                }
            }
            if (cnt == 0 && (car->flags & 4) != 0
                && (other = (&g_focus_cop)[car->racer_index]) != 0
                && other != car && (other->cop_flags & 0x400) == 0) {
                copdisp_cop_event(car, 0x19, other);
                (&g_focus_timer)[car->racer_index] = 0;
            }
        }
        if (car->input_cmd_46e != 0) {
            for (i = 0; i < g_num_cops; i++) {
                if (g_car_ptrs_cops[i]->target == car)
                    aidrv_queue_push(car, 2, g_car_ptrs_cops[i]);
            }
        }
    }
}

/* qsort comparator on Car **: by track segment (+0xf8), direction flipped by DAT_007c4cf0; never returns 0 */
/* 0x40b640 */
int aicop_compare_cars_by_segment(int *a, int *b)
{
    Car *ca = *(Car **)a;
    Car *cb = *(Car **)b;

    if (cb->track_pos.node < ca->track_pos.node) {
        if (g_reverse_dir == 0)
            return 1;
    } else if (g_reverse_dir != 0) {
        return 1;
    }
    return -1;
}

/* next cop after car in the segment-sorted cop list (wraps); NULL when fewer than 2 cops */
/* 0x40b6a0 */
Car *aicop_next_cop_by_segment(Car *car)
{
    Car *list[8];   /* the original has room for only 8 entries */
    int i;

    if (g_num_cops < 2)
        return 0;
    for (i = 0; i < g_num_cops; i++)
        list[i] = g_car_ptrs_cops[i];
    nfs4_qsort(list, g_num_cops, sizeof(Car *), (int (*)(const void *, const void *))aicop_compare_cars_by_segment);
    for (i = 0; i < g_num_cops && car != list[i]; i++)
        ;
    i++;
    if (g_num_cops <= i)
        i = 0;
    return list[i];
}

/* ends the pursuit of car: cops targeting it drop it, then the player swaps to another cop */
/* 0x40b750 */
void aicop_end_pursuit(Car *car, Car *other)
{
    Car *cop;
    int i;

    for (i = 0; i < g_num_cops; i++) {
        cop = g_car_ptrs_cops[i];
        if (cop != car && cop->target == car) {
            copdisp_cop_event(cop, 0x15, cop);
            cop->target = 0;
        }
    }
    copdisp_cop_event(car, 0x1d, car);
    if (*(int *)((char *)other + 0x6ec) != 0 && (*((unsigned char *)other + 0x6c4) & 0x10) == 0)
        *(int *)((char *)other + 0x6ec) = 0;
    aicop_swap_player_cop(car, other);
}

/* keeps the per-team focus cop, advances it on the focus buttons; returns a cop to switch to or 0 */
/* 0x40b800 */
Car *aicop_update_focus_cop(Car *car)
{
    Car *result = 0;
    int idx = car->racer_index;

    if ((&g_focus_cop)[idx] == 0)
        (&g_focus_cop)[idx] = car;
    if (g_conntype == 0) {
        if (car->input_cmd_focus_cop != 0) {
            do {
                (&g_focus_cop)[car->racer_index] = aicop_next_cop_by_segment((&g_focus_cop)[car->racer_index]);
                idx = car->racer_index;
            } while ((&g_focus_cop)[idx] == car);
            (&g_focus_timer)[idx] = g_frame_tick + 0x280;
        }
        if (*(char *)car->cop_slot == 8) {
            *(char *)car->cop_slot = 2;
            result = PCAR(car->cop_slot, 0x10);
        } else if (car->input_cmd_46d != 0) {
            if ((&g_focus_cop)[car->racer_index] == car)
                (&g_focus_cop)[car->racer_index] = aicop_next_cop_by_segment((&g_focus_cop)[car->racer_index]);
            (&g_focus_timer)[car->racer_index] = 0;
            result = (&g_focus_cop)[car->racer_index];
        }
    }
    return result;
}

/* spikes: deploy/remove for the cop slot, with sound for the local player */
/* 0x40b920 */
void aicop_update_spikes(Car *car)
{
    int is_player = (car == DAT_00661d08p);
    int d, expire;

    if (car->input_cmd_spikes == 0) {
        if (SPIKE_ACTIVE(car->cop_index) != 0) {
            if (g_frame_tick < SPIKE_EXPIRE(car->cop_index))
                return;
            if (aitrack_segment_delta(car->track_pos.node, SPIKE_NODE(car->cop_index)) > 0)
                d = aitrack_segment_delta(car->track_pos.node, SPIKE_NODE(car->cop_index));
            else
                d = -aitrack_segment_delta(car->track_pos.node, SPIKE_NODE(car->cop_index));
            if (d > 0x1e) {
                CAR_FLAGS_B1(car) &= 0xf7;
                spikes_remove(car->cop_index);
                if (is_player)
                    siren_play_bank_sample(0x11);
            }
        }
    } else {
        if (SPIKE_ACTIVE(car->cop_index) == 0) {
            expire = g_frame_tick + 0xc0;
            CAR_FLAGS_B1(car) |= 8;
            spikes_deploy(car->cop_index, car->track_pos.node, car->lane_center, expire);
            copdisp_cop_event(car, 0x10, car);
            if (is_player)
                siren_play_bank_sample(0x10);
        } else if (g_frame_tick < SPIKE_EXPIRE(car->cop_index)) {
            if (is_player)
                siren_play_bank_sample(0x12);
        } else {
            CAR_FLAGS_B1(car) &= 0xf7;
            spikes_remove(car->cop_index);
            if (is_player)
                siren_play_bank_sample(0x11);
        }
    }
}

/* siren button edge-triggered toggle of cop_flags 0x10 and aux_a_enable */
/* 0x40bb50 */
void aicop_update_siren_flag(Car *car)
{
    char *c = (char *)car;

    if (*(char *)(c + 0x456) == 0) {
        *(unsigned char *)(c + 0x5a8) &= 0xef;
    } else if ((*(unsigned char *)(c + 0x5a8) & 0x10) == 0) {
        if ((*(unsigned char *)(c + 0x6c4) & 0x10) == 0) {
            *(unsigned char *)(c + 0x6c4) |= 0x10;
            *(int *)(c + 0x6ec) = 1;
        } else {
            *(unsigned char *)(c + 0x6c4) &= 0xef;
            *(int *)(c + 0x6ec) = 0;
        }
        *(unsigned char *)(c + 0x5a8) |= 0x10;
    }
}

/* picks the nearest racer (within 0x33 segments) as radar target and reports blips to the HUD */
/* 0x40bbd0 */
void aicop_update_radar_target(Car *car)
{
    int best = 100000;
    int view, show, i, b, kind, d;
    int best_idx = 0;
    Car *r;
    CC_F32 float dist;

    if (g_conntype == 1)
        view = car->car_id;
    else
        view = 0;
    if (g_conntype == 1 || (Car *)(camera_get_secondary_car(0)) == car)
        show = 1;
    else
        show = 0;
    car->radar_target = 0;
    b = car->track_pos.node;
    for (i = 0; i < g_661a64; i++) {
        r = g_car_ptrs_racers[i];
        kind = 3;
        if ((r->flags & 1) != 0 && r->race_state == 3) {
            if (show)
                hud_set_target_entry(view, i, 2, r);
            continue;
        }
        if ((r->flags & 1) != 0 && r->race_state == 4) {
            if (show)
                hud_set_target_entry(view, i, 1, r);
            continue;
        }
        if (aitrack_segment_delta(r->track_pos.node, b) > 0)
            d = aitrack_segment_delta(r->track_pos.node, b);
        else
            d = -aitrack_segment_delta(r->track_pos.node, b);
        if (d < 0x33) {
            kind = 4;
            if (d < best) {
                best = d;
                car->radar_target = r;
                best_idx = i;
            } else if (d == best) {
                dist = vmath_vec3_distance(r->pos, car->pos);
                if (vmath_vec3_distance(car->radar_target->pos, car->pos) > dist) {
                    best = d;
                    car->radar_target = r;
                    best_idx = i;
                }
            }
        }
        if (car->target == r)
            kind = 7;
        if (show)
            hud_set_target_entry(view, i, kind, r);
    }
    if (car->radar_target != 0 && car->target == 0 && show)
        hud_set_target_entry(view, best_idx, 5, car->radar_target);
}

/* the player takes over cop_b from cop_a: swaps roles, states, racer slots and list entries */
/* 0x40bdf0 */
void aicop_swap_player_cop(Car *cop_a, Car *cop_b)
{
    unsigned int s;
    int t, i;

    if ((cop_a->flags & 0x20) == 0)
        return;
    if ((cop_b->flags & 0x20) == 0)
        return;
    DAT_00660f78 = cop_b->car_id;
    camera_set_target_car(0, DAT_00660f78);
    cop_a->callbacks[2] = (void *)(uintptr_t)copbeh_update_car_state;   /* original address, not the thunk */
    FLAGS_B0(cop_a) &= 0xf9;
    FLAGS_B0(cop_a) |= 2;
    s = cop_a->cop_ai_state;
    if (s < 3) {
        if (s == 2)
            cop_a->cop_state = 1;
        else
            cop_a->cop_state = 0;
    } else if (s < 4) {
        cop_a->cop_state = 6;
    } else if (s == 4) {
        cop_a->cop_state = 8;
    } else {
        cop_a->cop_state = 0;
    }
    s = cop_b->cop_state;
    if (s > 5 && s < 7)
        cop_b->cop_ai_state = 3;
    else if (s > 5 && s == 8)
        cop_b->cop_ai_state = 4;
    else
        cop_b->cop_ai_state = 0;
    if (ffb_is_active_for_car(cop_a) != 0)
        ffb_set_target_car(cop_b);
    t = cop_a->racer_index;
    cop_a->racer_index = cop_b->racer_index;
    cop_b->racer_index = t;
    if (cop_a->lane_flag_554 == 0)
        AI_FLAGS_B1(cop_a) &= 0xfd;
    else
        AI_FLAGS_B1(cop_a) |= 2;
    cop_b->lane_flag_554 = (cop_b->ai_flags & 0x200) != 0;
    if (cop_b->gear == 0) {
        cop_b->gear = 2;
        cop_b->gear_request = cop_b->gear;
    }
    cop_b->callbacks[2] = (void *)(uintptr_t)input_apply_state_to_car;   /* original address, not the thunk */
    FLAGS_B0(cop_b) &= 0xf9;
    FLAGS_B0(cop_b) |= 4;
    for (i = 0; i < g_flag_661a84; i++)
        if (g_car_ptrs_cop_racers[i] == cop_a)
            g_car_ptrs_cop_racers[i] = cop_b;
    for (i = 0; i < g_ai_car_base; i++)
        if (g_car_ptrs_setup_racers[i] == cop_a)
            g_car_ptrs_setup_racers[i] = cop_b;
    for (i = 0; i < g_cops_a; i++)
        if (g_car_ptrs_ai[i] == cop_b)
            g_car_ptrs_ai[i] = cop_a;
    (&DAT_00661d10p)[cop_b->racer_index] = cop_b;
}

/* respawn point: segment behind the last-placed active racer (after a delay), then respawn offset 6 */
/* 0x40c0a0 */
void aicop_place_behind_last_racer(Car *car)
{
    Car *r;
    int best = -1, best_place = 10000;
    int i, seg;

    for (i = 0; i < g_661a64; i++) {
        r = g_car_ptrs_racers[i];
        if (((r->flags & 1) == 0 || r->race_state != 3)
            && ((r->flags & 1) == 0 || r->race_state != 4)
            && r->place < best_place) {
            best = i;
            best_place = r->place;
        }
    }
    if (g_frame_start + 0x280 < g_frame_tick && best > -1) {
        if (g_car_ptrs_racers[best]->track_pos.node - 1 < 0)
            seg = g_car_ptrs_racers[best]->track_pos.node - 1 + g_track_node_count;
        else
            seg = g_car_ptrs_racers[best]->track_pos.node - 1;
        car->track_pos.node = seg;
    }
    carupd_respawn_car_offset(car, 6);
}

/* flags nearby racers (cop_flags byte1 bit 2) and raises the group's float +0x2c to their speed over the limit */
/* 0x40c1b0 */
void aicop_update_nearby_racers(Car *car)
{
    Car *c = car;
    Car *r;
    int i, b, d;
    CC_F32 float diff, cur;

    CAR_FLAGS_B1(c) &= 0xfd;
    b = c->track_pos.node;
    for (i = 0; i < g_661a64; i++) {
        r = g_car_ptrs_racers[i];
        if (((r->flags & 1) == 0 || r->race_state != 3)
            && ((r->flags & 1) == 0 || r->race_state != 4)) {
            d = aitrack_segment_delta(r->track_pos.node, b);
            if (d <= 0)
                d = -d;
            if (d < 0x42)
                CAR_FLAGS_B1(c) |= 2;
            if (d < 0x33) {
                diff = r->abs_speed - aitrack_get_speed_limit(r->track_pos.node);
                cur = *(float *)((char *)r->cop_group + 0x2c);
                *(float *)((char *)r->cop_group + 0x2c) = (cur >= diff) ? cur : diff;
            }
        }
    }
}

/* starts a pursuit of the radar target when the siren is on and the car has no target */
/* 0x40c2b0 */
void aicop_try_start_attack(Car *car)
{
    if ((car->cop_flags & 0x10) != 0 && car->target == 0 && car->radar_target != 0) {
        if (copbeh_is_valid_target(car->radar_target) != 0)
            copbeh_join_pursuit(2, car, car->radar_target, 0.0f);
    }
}

/* true when the target is close, slow and the cop is upright for long enough; updates the group state/timers */
/* 0x40c310 */
int aicop_check_target_caught(Car *car)
{
    int *grp = car->cop_group;
    Car *t;
    CC_F32 float dist;
    int ok;

    if (car->target == 0)
        return 0;
    if (grp == 0)
        return 0;
    if (*grp == 2) {
        t = car->target;
        if (t->cop_ai_state == 6) {
            if (vmath_vec3_distance(car->target->pos, car->pos) < DAT_005914a8)
                return 1;
        }
    }
    dist = vmath_vec3_distance(car->target->pos, car->pos);
    ok = dist < DAT_005914b0;
    if (ok)
        ok = !(car->target->abs_speed > DAT_005cca1c);
    if (ok)
        ok = car->airborne_count == 0 && car->up[1] > DAT_005914b8;
    if (ok) {
        if ((car->cop_flags & 0x40) == 0) {
            racesnd_noop(car);
            car->engage_timer = g_frame_tick + 0x18;
            *(unsigned char *)&car->cop_flags |= 0x40;
        } else if (g_frame_tick > car->engage_timer) {
            *grp = 2;
            grp[2] = g_frame_tick + 0x280;
            if (car->target->cop_ai_state == 6)
                return 1;
        }
    } else {
        *(unsigned char *)&car->cop_flags &= 0xbf;
        if (*grp == 2) {
            if (car->target->cop_ai_state == 6 && grp[2] < g_frame_tick)
                return 1;
        }
    }
    return 0;
}

/* 1 unless the siren is on and the target is within range and not finished */
/* 0x40c570 */
int aicop_is_target_lost(Car *car)
{
    if ((car->cop_flags & 0x10) != 0) {
        if (!(vmath_vec3_distance(car->target->pos, car->pos) > DAT_005914c0)
            && ((car->target->flags & 1) == 0 || car->target->race_state != 3))
            return 0;
    }
    return 1;
}

/* cop state machine (cop_ai_state 1..6) */
/* 0x40c5f0 */
void aicop_update_car(Car *car)
{
    Car *f;

    aicop_find_lead_racer(car);
    switch (car->cop_ai_state) {
    default:
        if ((car->flags & 0x20) == 0) {
            car->cop_ai_state = 1;
            return;
        }
        car->cop_ai_state = 2;
        car->target = 0;
        car->cop_group = 0;
        break;
    case 1:
        aitrack_update_car_lane_indices(car);
        airace_collect_nearby_cops(car);
        airace_update_cop_nearby_flag(car);
        if (copbeh_group_state_is_2(car) != 0) {
            car->cop_ai_state = 5;
            *(int *)((char *)car->cop_group + 0x34) = g_frame_tick + 0x140;
            FLAGS_B0(car) |= 2;
            return;
        }
        break;
    case 2:
        f = aicop_update_focus_cop(car);
        if (f != 0) {
            aicop_end_pursuit(car, f);
            return;
        }
        aitrack_update_car_lane_indices(car);
        aicop_update_nearby_racers(car);
        aicop_update_radar_target(car);
        aicop_update_siren_flag(car);
        aicop_update_spikes(car);
        aicop_try_start_attack(car);
        aicop_dispatch_target_messages(car);
        if (car->cop_group != 0) {
            car->cop_ai_state = 3;
            return;
        }
        break;
    case 3:
        f = aicop_update_focus_cop(car);
        if (f != 0) {
            aicop_end_pursuit(car, f);
            return;
        }
        aitrack_update_car_lane_indices(car);
        aicop_update_nearby_racers(car);
        aicop_update_radar_target(car);
        aicop_update_siren_flag(car);
        aicop_update_spikes(car);
        aicop_dispatch_target_messages(car);
        if (aicop_check_target_caught(car) != 0) {
            car->cop_ai_state = 4;
            copbeh_elect_leader_and_engage(car);
            return;
        }
        if (aicop_is_target_lost(car) != 0) {
            copbeh_abort_pursuit(car);
            car->cop_ai_state = 2;
            return;
        }
        copbeh_check_chase_timeout(car);
        return;
    case 4:
        car->target_speed = 0.0f;
        aitrack_try_activate_car(car);
        if (car->airborne_count == 0 && 0x3f666666 < *(int *)&car->up[1])
            car->skip_force_step = 1;
        if (car->cop_group != 0 && *(int *)((char *)car->cop_group + 8) < g_frame_tick)
            copbeh_complete_catch(car);
        if (car->target == 0) {
            copdisp_cop_event(car, 0xd, car);
            car->cop_ai_state = 2;
            car->skip_force_step = 0;
            return;
        }
        break;
    case 5:
        aitrack_update_car_lane_indices(car);
        airace_set_creep_speed_by_lane(car);
        airace_bias_lane_counters(car);
        aitrack_choose_lane_and_offset(car);
        if (car->airborne_count == 0) {
            if (car->up[1] <= DAT_005914c8)
                return;
            if (car->abs_speed < DAT_005914d0 || *(int *)((char *)car->cop_group + 0x34) < g_frame_tick) {
                car->cop_ai_state = 6;
                return;
            }
        }
        break;
    case 6:
        car->target_speed = 0.0f;
        aitrack_try_activate_car(car);
        if (car->airborne_count == 0 && 0x3f666666 < *(int *)&car->up[1])
            car->skip_force_step = 1;
        if (copbeh_group_state_is_2(car) == 0 || *(int *)((char *)car->cop_group + 0x3c) == 0) {
            FLAGS_B0(car) &= 0xfd;
            *(int *)car->cop_group = 0;
            AI_FLAGS_B1(car) &= 0xfe;
            if (((car->flags & 1) == 0 || car->race_state != 3)
                && ((car->flags & 1) == 0 || car->race_state != 4))
                carupd_respawn_car_offset(car, 6);
            car->cop_ai_state = 1;
            car->skip_force_step = 0;
        }
    }
}

/* squared xz distance between pos and car+8 within a constant; 0 for a null car */
/* 0x40c9e0 */
int aicop_pos_within_range_xz(float *pos, Car *car)
{
    CC_F32 float dx, dz;

    if (car != 0) {
        dx = *pos - *(float *)((char *)car + 8);
        dz = pos[2] - *(float *)((char *)car + 0x10);
        if (!(dz * dz + dx * dx > DAT_005914d8))
            return 1;
    }
    return 0;
}

/* first racer/cop car whose position is within range of car */
/* 0x40ca40 */
Car *aicop_find_car_near_car(Car *car)
{
    int i;

    for (i = 0; i < g_all_car_count; i++) {
        if ((g_car_ptrs_all[i]->flags & 1) != 0 || (g_car_ptrs_all[i]->flags & 0x20) != 0) {
            if (aicop_pos_within_range_xz(car->pos, g_car_ptrs_all[i]) != 0)
                return g_car_ptrs_all[i];
        }
    }
    return 0;
}

/* first racer/cop car within 0x30 segments of seg */
/* 0x40cac0 */
Car *aicop_find_car_near_segment(int seg)
{
    Car *c;
    int i, d;

    for (i = 0; i < g_all_car_count; i++) {
        c = g_car_ptrs_all[i];
        if ((c->flags & 1) != 0 || (c->flags & 0x20) != 0) {
            d = aitrack_segment_delta(c->track_pos.node, seg);
            if (d <= 0)
                d = -d;
            if (d < 0x31)
                return c;
        }
    }
    return 0;
}

/* traffic car out of range of its cached nearby car: look for a new one; 1 when none is near */
/* 0x40cb50 */
int aicop_check_respawn_needed(Car *car)
{
    if ((car->ai_flags & 2) != 0 && (car->flags & 0x10) != 0
        && aicop_pos_within_range_xz(car->pos, NEAR_CAR(car)) == 0) {
        NEAR_CAR(car) = aicop_find_car_near_car(car);
        if (NEAR_CAR(car) == 0)
            return 1;
    }
    return 0;
}

/* deactivates a traffic car: random respawn delay from an LCG, counts it as removed */
/* 0x40cbd0 */
void aicop_despawn_traffic_car(Car *car)
{
    unsigned int v;
    int mul = (*(int *)&g_rand_mult);

    NEAR_CAR(car) = 0;
    (*(int *)&g_rand_prod) = (*(int *)&g_lcg_state) * mul;
    (*(int *)&g_lcg_state) = (*(int *)&g_rand_prod) & 0xffff;
    v = (*(int *)&g_rand_prod) & 0xffff00;
    mul = aitrack_get_track_param_b();
    *(unsigned int *)((char *)car + 0x5dc) = ((v >> 8) * mul >> 16) + 1;
    *((unsigned char *)car + 4) = 0;
    g_aicar_traffic_removed_count++;
    *((unsigned char *)car + 0x5a8) |= 4;
}

/* re-activates a removed car: traffic is placed again, cops go through their respawn entry */
/* 0x40cc60 */
void aicop_respawn_car(Car *car)
{
    *(unsigned char *)&car->ai_flags &= 0xfb;
    g_aicar_traffic_removed_count--;
    car->active = 1;
    if ((car->flags & 0x10) != 0)
        aitraf_place_new_car(car);
    if ((car->flags & 0x20) != 0)
        copbeh_respawn_car_entry(car);
}

/* traffic: aitraf_should_spawn_traffic; cop: copbeh_should_respawn; else 0 */
/* 0x40ccc0 */
int aicop_should_respawn(Car *car)
{
    if ((car->flags & 0x10) != 0)
        return aitraf_should_spawn_traffic(car);
    if ((car->flags & 0x20) != 0)
        return copbeh_should_respawn(car);
    return 0;
}
