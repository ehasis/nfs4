/* seg012: traffic AI (aitraf_*): speed caps, matching the car ahead, spawn placement, lane scoring, state machine. */
#include "nfs4.h"
#include <math.h>

/* raw field access on a Car given as an address */
#define FLD(car, T, off) (*(T *)((char *)(car) + (off)))


/* speed cap: 17.8812 when car+0x66c == 0 and the flag is set, else 37.99755 */
/* 0x4180f0 */
float aitraf_get_speed_cap(Car *car)
{
    unsigned int bits;

    if (FLD(car, int, 0x66c) == 0 && g_opt_mir != 0)
        bits = 0x418f0cb3;
    else
        bits = 0x4217fd7e;
    return *(float *)&bits;
}

/* adjust target speed (+0x804) to the car ahead in the middle lane */
/* 0x418130 */
void aitraf_match_car_ahead_speed(Car *car)
{
    char *ahead = (*(char * *)&g_ahead_mid);
    CC_F32 float diff, f;
    int lim, n;

    if (ahead == 0)
        return;
    if ((FLD(ahead, float, 0x820) < 0.0f) != (FLD(car, float, 0x820) < 0.0f)) {
        f = FLD(car, float, 0x804) * DAT_00591e28;
        FLD(car, float, 0x804) = f;
        return;
    }
    diff = fabs(FLD(car, float, 0x804)) - FLD(ahead, float, 0x824);
    lim = (int)((FLD(car, float, 0x98) + FLD(ahead, float, 0x98) + DAT_00591e30) * DAT_00591e38);
    if (g_ahead_mid_dist <= lim) {
        FLD(car, float, 0x804) = FLD(ahead, float, 0x820) * DAT_00591e40;
        return;
    }
    if (!(0.0f < diff))
        return;
    n = cc_fistp(FLD(ahead, float, 0x820) * DAT_00591e48 + DAT_00591e50);
    n = (int)fabs((double)n);
    if (n < 4)
        n = 4;
    if (g_ahead_mid_dist > n)
        return;
    if (!(FLD(ahead, float, 0x824) >= DAT_00591e58))
        return;
    f = ((double)(n - g_ahead_mid_dist) * DAT_00591e60) / (double)n;
    if (0.0f < FLD(car, float, 0x804))
        FLD(car, float, 0x804) = FLD(ahead, float, 0x820) - f;
    else
        FLD(car, float, 0x804) = FLD(ahead, float, 0x820) + f;
}

/* empty */
/* 0x4182f0 */
void aitraf_noop_b(void)
{
}

/* empty */
/* 0x418300 */
void aitraf_noop_c(void)
{
}

/* pick a segment ~0x97 nodes from the reference racer (+0x67c), walking on until it is free */
/* 0x418310 */
void aitraf_choose_spawn_segment(Car *car)
{
    int dir = 1, step, eff, seg;
    Car *ref;

    ref = FLD(car, Car *, 0x67c);
    if (ref != 0) {
        if (FLD(ref, int, 0x554) != 0) {
            if ((FLD(car, unsigned char, 0x5a9) & 2) == 0)
                dir = -1;
            else
                dir = (FLD(ref, float, 0x824) > DAT_00591e68) ? -1 : 1;
        } else {
            if ((FLD(car, unsigned char, 0x5a9) & 2) != 0)
                dir = 1;
            else
                dir = (FLD(ref, float, 0x824) > DAT_00591e68) ? 1 : -1;
        }
    }
    step = dir * 0x97;
    do {
        ref = FLD(car, Car *, 0x67c);
        eff = (((FLD(ref, unsigned char, 0x5a9) & 2) == 0) == g_reverse_dir) ? -step : step;
        seg = eff + FLD(ref, int, 0xf8);
        if (eff < 0) {
            if (seg < 0)
                seg += g_track_node_count;
        } else {
            if (seg >= g_track_node_count)
                seg -= g_track_node_count;
        }
        step += dir * 0x14;
    } while (aitrack_segment_area_has_lane_gap(seg) != 0 || aicop_find_car_near_segment(seg) != 0);
    FLD(car, int, 0xf8) = seg;
}

/* 1 when the respawn counter (+0x5dc) runs out and there are few enough traffic cars */
/* 0x4185c0 */
int aitraf_should_spawn_traffic(Car *car)
{
    if (g_frame_start + 0x580 <= g_frame_tick && FLD(car, int, 0x5dc) > 0) {
        FLD(car, int, 0x5dc)--;
        if (FLD(car, int, 0x5dc) == 0) {
            if (DAT_00661a78 - g_aicar_traffic_removed_count < aitrack_get_track_param_a())
                return 1;
        }
    }
    return 0;
}

/* target speed (+0x804) = 1 + speed limit of the segment, capped; sign flipped by direction */
/* 0x418630 */
void aitraf_set_target_speed_from_limit(Car *car)
{
    unsigned int idx;
    CC_F32 float cap;

    car->target_speed = 1.0 + aitrack_get_speed_limit(car->track_pos.node);
    if ((car->flags & 0x10) != 0) {
        idx = car->setup->car_index;
        if (idx >= 0x3f) {
            if (idx < 0x40) {
                if (car->target_speed > DAT_00591e70)
                    car->target_speed = DAT_00591e70;
            } else if (idx == 0x40) {
                if (car->target_speed > DAT_00591e74)
                    car->target_speed = DAT_00591e74;
            }
        }
    }
    cap = aitraf_get_speed_cap(car);
    if (car->target_speed > cap)
        car->target_speed = cap;
    if (g_reverse_dir != 0)
        FLD(car, unsigned char, 0x807) ^= 0x80;
    if ((FLD(car, unsigned char, 0x5a9) & 2) != 0)
        FLD(car, unsigned char, 0x807) ^= 0x80;
}

/* lateral offset from the road edge lane widths plus random jitter, then speed and placement */
/* 0x418740 */
void aitraf_init_lane_offset_and_speed(Car *car)
{
    int seg;
    CC_F32 float w;
    CC_F32 float v;
    int idx;

    carsetup_clear_damage_state(car);
    seg = FLD(car, int, 0xf8);
    if (((((FLD(car, unsigned char, 0x5a9) & 2) == 0) ? 1 : 0) != g_reverse_dir && g_aicar_track_dir_sign == 1) ||
        ((((FLD(car, unsigned char, 0x5a9) & 2) != 0) ? 1 : 0) != g_reverse_dir && g_aicar_track_dir_sign == -1)) {
        w = g_track_nodes[seg].right_lane_width;
        v = (float)g_track_nodes[seg].right_lanes * w - w * DAT_00591e78;
    } else {
        w = g_track_nodes[seg].left_lane_width;
        v = (float)g_track_nodes[seg].left_lanes * -w + w * DAT_00591e78;
    }
    FLD(car, float, 0x808) = v;
    g_rand_prod = g_lcg_state * g_rand_mult;
    g_lcg_state = g_rand_prod & 0xffff;
    idx = (int)((((g_rand_prod & 0xffff00) >> 8) << 2) >> 16);
    FLD(car, float, 0x5e0) = (&g_jitter_tbl)[idx];
    FLD(car, float, 0x808) = FLD(car, float, 0x5e0) + FLD(car, float, 0x808);
    aitraf_set_target_speed_from_limit(car);
    FLD(car, float, 0x820) = FLD(car, float, 0x804);
    FLD(car, float, 0x824) = fabs(FLD(car, float, 0x820));
    aitrack_place_on_road_and_set_velocity(car);
}

/* the setup racer covered by the fewest traffic cars (ties: first) */
/* 0x4188e0 */
Car *aitraf_pick_least_covered_racer(void)
{
    int counts[50];
    int i, j, best;
    Car *res;
    int n = g_ai_car_base;

    res = g_car_ptrs_all[0];
    for (i = 0; i < n; i++)
        counts[i] = 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < DAT_00661a78; j++) {
            if ((g_car_ptrs_traffic[j]->ai_flags & 4) == 0 &&
                FLD(g_car_ptrs_traffic[j], Car *, 0x67c) == g_car_ptrs_setup_racers[i])
                counts[i]++;
        }
    }
    best = 10000;
    for (i = 0; i < n; i++) {
        if (counts[i] < best) {
            best = counts[i];
            res = g_car_ptrs_setup_racers[i];
        }
    }
    return res;
}

/* new traffic car: random direction (70%), reference racer, spawn segment, lane offset */
/* 0x4189f0 */
void aitraf_place_new_car(Car *car)
{
    Car *ref;
    int i;

    g_rand_prod = g_lcg_state * g_rand_mult;
    g_lcg_state = g_rand_prod & 0xffff;
    if ((((g_rand_prod & 0xffff00) >> 8) * 100u >> 16) <= 0x45 && g_aicar_flag_tracks_7_9 == 0)
        FLD(car, unsigned char, 0x5a9) |= 2;
    else
        FLD(car, unsigned char, 0x5a9) &= 0xfd;
    if (g_ai_car_base < 2) {
        ref = g_car_ptrs_setup_racers[0];
        if (g_flag_661a84 != 0) {
            FLD(car, Car *, 0x67c) = g_car_ptrs_setup_racers[0];
            for (i = 0; i < g_ai_racer_count; i++) {
                if (((g_car_ptrs_ai_racers[i]->flags & 1) == 0 || g_car_ptrs_ai_racers[i]->race_state != 3) &&
                    ((g_car_ptrs_ai_racers[i]->flags & 1) == 0 || g_car_ptrs_ai_racers[i]->race_state != 4))
                    FLD(car, Car *, 0x67c) = g_car_ptrs_ai_racers[i];
            }
            goto placed;
        }
    } else {
        ref = aitraf_pick_least_covered_racer();
    }
    FLD(car, Car *, 0x67c) = ref;
placed:
    aitraf_choose_spawn_segment(car);
    aitraf_init_lane_offset_and_speed(car);
}

/* lanes whose car ahead (close, flag 0x20, +0x6ec == 1) slow us down and lose 7 points */
/* 0x418b30 */
void aitraf_penalize_lanes_flagged_car_ahead(Car *car)
{
    int i;
    char *ahead;

    for (i = 0; i < 3; i++) {
        ahead = (&g_aicar_lane_car_ahead)[i];
        if (ahead != 0 && (&g_aicar_lane_dist_ahead)[i] < 8 && (FLD(ahead, unsigned char, 0x1f8) & 0x20) != 0 &&
            FLD(ahead, int, 0x6ec) == 1) {
            FLD(car, float, 0x804) = FLD(car, float, 0x804) * DAT_00591e80;
            (&g_score_speed_same)[i] -= 7;
        }
    }
}

/* start/end the turn-signal logic depending on the cars ahead (opposite direction, flag 4) */
/* 0x418bb0 */
void aitraf_update_signal_trigger(Car *car)
{
    CC_F32 float diff;
    int i;
    char *ahead;

    if ((FLD(car, unsigned char, 0x5a8) & 8) != 0) {
        aitrack_end_timed_signal(car);
        return;
    }
    if ((FLD(car, unsigned char, 0x5a9) & 2) == 0)
        return;
    ahead = (*(char * *)&g_ahead_mid);
    if (ahead != 0 && g_ahead_mid_dist == 7 &&
        (FLD(ahead, float, 0x820) < 0.0f) != (FLD(car, float, 0x820) < 0.0f) &&
        (FLD(ahead, unsigned char, 0x1f8) & 4) != 0) {
        diff = FLD(car, float, 0x820) - FLD(ahead, float, 0x820);
        if (fabs(diff) > DAT_00591e88)
            aitrack_start_timed_signal(car);
        if (fabs(diff) > DAT_00591e90)
            aidrv_queue_signal_pattern(car, &DAT_00591e84);
    }
    if (g_behind_is_cop != 0) {
        for (i = 0; i < 3; i++) {
            ahead = (&g_aicar_lane_car_ahead)[i];
            if (ahead != 0 && (FLD(ahead, unsigned char, 0x1f8) & 4) != 0) {
                aitrack_start_timed_signal(car);
                return;
            }
        }
    }
}

/* fixed cruise speed 13.2 (bits 0x4156930c) capped, sign flipped by direction */
/* 0x418ce0 */
void aitraf_set_fixed_cruise_speed(Car *car)
{
    CC_F32 float cap;

    FLD(car, unsigned int, 0x804) = 0x4156930c;
    cap = aitraf_get_speed_cap(car);
    if (cap < FLD(car, float, 0x804))
        FLD(car, float, 0x804) = cap;
    if (g_reverse_dir != 0)
        FLD(car, unsigned char, 0x807) ^= 0x80;
    if ((FLD(car, unsigned char, 0x5a9) & 2) != 0)
        FLD(car, unsigned char, 0x807) ^= 0x80;
}

/* number of active traffic cars (ai_flags & 4 == 0) in state 4 */
/* 0x418d60 */
int aitraf_count_cars_mode4(void)
{
    int i, n = 0;

    for (i = 0; i < DAT_00661a78; i++) {
        if ((g_car_ptrs_traffic[i]->ai_flags & 4) == 0 && g_car_ptrs_traffic[i]->traffic_state == 4)
            n++;
    }
    return n;
}

/* 1 if any wheel/damage float exceeds its threshold (compared as signed ints), only in modes 0 and 2 */
/* 0x418dc0 */
int aitraf_check_wheel_values_high(Car *car)
{
    int res = 0, i;

    if (g_damage_mode == 0 || g_damage_mode == 2) {
        for (i = 0; i < 4; i++) {
            if (FLD(car, int, 0x568 + i * 4) > 0x3ecccccd)
                res = 1;
            if (FLD(car, int, 0x558 + i * 4) > 0x3ecccccd)
                res = 1;
        }
        if (FLD(car, int, 0x57c) > 0x3f000000)
            res = 1;
        if (FLD(car, int, 0x578) > 0x3f000000)
            res = 1;
    }
    return res;
}

/* 1 if a cop with flag 0x10 is within margin+0x16+2*count segments of the car */
/* 0x418e70 */
int aitraf_is_near_flagged_car(Car *car, int margin)
{
    int b = FLD(car, int, 0xf8);
    int cnt = aitraf_count_cars_mode4();
    int i, d;

    for (i = 0; i < g_num_cops; i++) {
        if ((g_car_ptrs_cops[i]->cop_flags & 0x10) != 0) {
            d = aitrack_segment_delta(g_car_ptrs_cops[i]->track_pos.node, b);
            if (d < 1)
                d = -d;
            if (d < margin + 0x16 + cnt * 2)
                return 1;
        }
    }
    return 0;
}

/* lane votes *= 10; returns its argument */
/* 0x418f10 */
Car *aitraf_scale_lane_votes_x10(Car *a)
{
    int i;

    for (i = 0; i < 3; i++)
        (&g_aicar_lane_score_rows)[i] = (&g_aicar_lane_score_rows)[i] * 10;
    return a;
}

/* +100 to the lane bias slot chosen from the car's lane (+0x5c4) vs the road's lane limits */
/* 0x418f60 */
void aitraf_bias_lane_scores_by_lane(Car *car)
{
    int seg = FLD(car, int, 0xf8);
    int lane = FLD(car, int, 0x5c4);

    if (lane < 6 - g_track_nodes[seg].left_lanes || g_track_nodes[seg].right_lanes + 7 < lane) {
        (&g_score_edge)[1] += 100;
    } else {
        if (lane < 7) {
            (&g_score_edge)[0] += 100;
            return;
        }
        (&g_score_edge)[2] += 100;
    }
}

/* 1 if the lateral position (+0x818) is outside the road edges (with margins) */
/* 0x418fe0 */
int aitraf_is_off_road_lateral(Car *car)
{
    int seg = FLD(car, int, 0xf8);
    float lat = FLD(car, float, 0x818);

    if (-((float)g_track_nodes[seg].left_lanes * g_track_nodes[seg].left_lane_width) + DAT_00591e98 > lat ||
        !((float)g_track_nodes[seg].right_lanes * g_track_nodes[seg].right_lane_width + DAT_00591e9c >= lat))
        return 1;
    return 0;
}

/* lane scores from speed differences to the cars ahead (skipped on hazardous road) */
/* 0x419090 */
void aitraf_score_lanes_vs_speed_diff(Car *car)
{
    int lim, i;
    CC_F32 float d2, d3, aspeed;

    if (aitrack_road_ahead_hazardous(car) != 0)
        return;
    lim = cc_fistp(FLD(car, float, 0x824) * DAT_00591ea0 * DAT_00591ea8);
    for (i = 0; i < 3; i++) {
        if ((&g_aicar_lane_car_ahead)[i] == 0)
            continue;
        aspeed = FLD((&g_aicar_lane_car_ahead)[i], float, 0x820);
        d2 = FLD(car, float, 0x820) - aspeed;
        d3 = FLD(car, float, 0x804) - aspeed;
        if (0.0f < d2)
            (&g_lane_pen_ee0)[i] += cc_fistp(d2 * DAT_00591eb0);
        if (0.0f < d3)
            (&g_lane_pen_ee0)[i] += cc_fistp(d3 * DAT_00591eb8);
        if ((&g_aicar_lane_dist_ahead)[i] < lim) {
            if (0.0f < d2)
                (&g_lane_pen_ee0)[i] += cc_fistp(d2 * DAT_00591ec0);
            if (0.0f < d3)
                (&g_lane_pen_ee0)[i] += cc_fistp(d3 * DAT_00591eb0);
        }
    }
}

/* lane scores from the cars behind/ahead; returns its argument */
/* 0x4191e0 */
Car *aitraf_score_lanes_cars_behind(Car *a)
{
    int i, add, v;
    char *ahead, *behind;

    for (i = 0; i < 3; i++) {
        ahead = (&g_aicar_lane_car_ahead)[i];
        behind = (&g_aicar_lane_car_behind)[i];
        if (i != 1 && behind != 0) {
            v = (int)((FLD(a, float, 0x98) + FLD(behind, float, 0x98) + DAT_00591ec8) * DAT_00591ed0);
            if (!(-(&g_aicar_lane_dist_behind)[i] > v)) {
                (&g_lane_pen_b)[i] += -0x12;
                continue;
            }
        }
        if (ahead == 0) {
            (&g_lane_pen_eec)[i] += 5;
        } else if ((&g_aicar_lane_dist_ahead)[i] < 3) {
            add = -6;
            if ((FLD(ahead, unsigned char, 0x1f8) & 0x20) != 0)
                add -= 0x12;
            if ((((short *)&g_lane_ahead_flag))[i] == 0)
                add = add / 2;
            (&g_lane_pen_b)[i] += add;
        }
    }
    return a;
}

/* per-car traffic AI tick: state machine on car[0x1a1] (1 cruise, 3 avoid, 4 off-road) */
/* 0x419300 */
void aitraf_update_car_ai(unsigned int *car)
{
    if (aitrack_update_spawn_state(car) == 0)
        return;
    switch (car[0x1a1]) {
    default:
        car[0x1a1] = 1;
        /* fall through */
    case 1:
        aitraf_set_target_speed_from_limit((Car *)car);
        aitrack_begin_lane_scan((Car *)car);
        aitraf_scale_lane_votes_x10((Car *)car);
        aitraf_update_signal_trigger((Car *)car);
        aitraf_match_car_ahead_speed((Car *)car);
        aitraf_penalize_lanes_flagged_car_ahead((Car *)car);
        aitraf_score_lanes_vs_speed_diff((Car *)car);
        aitraf_score_lanes_cars_behind((Car *)car);
        aitrack_evaluate_lanes((Car *)car);
        aitrack_choose_lane_and_offset((Car *)car);
        if (aitraf_is_near_flagged_car((Car *)car, 0) != 0)
            car[0x1a1] = 3;
        if (aitraf_check_wheel_values_high((Car *)car) != 0)
            car[0x1a1] = 3;
        break;
    case 2:
    case 5:
        break;
    case 3:
        aitrack_begin_lane_scan((Car *)car);
        aitraf_set_fixed_cruise_speed((Car *)car);
        aitraf_bias_lane_scores_by_lane((Car *)car);
        aitrack_penalize_lanes_hazards((Car *)car);
        aitrack_penalize_lanes_obstacles((Car *)car);
        aitrack_adjust_lanes_for_speed_diff((Car *)car);
        aitrack_penalize_adjacent_close_cars((Car *)car);
        aitrack_choose_lane_and_offset((Car *)car);
        if (aitraf_is_near_flagged_car((Car *)car, 2) == 0 && aitraf_check_wheel_values_high((Car *)car) == 0) {
            car[0x1a1] = 1;
            return;
        }
        if (aitraf_is_off_road_lateral((Car *)car) != 0)
            car[0x1a1] = 4;
        break;
    case 4:
        if (aitraf_is_off_road_lateral((Car *)car) == 0) {
            car[0x1a1] = 3;
        } else {
            car[0x201] = 0;
            aitrack_try_activate_car((Car *)car);
            if (aitraf_is_near_flagged_car((Car *)car, 2) == 0) {
                if (aitraf_check_wheel_values_high((Car *)car) != 0)
                    return;
                car[0x1a1] = 1;
            }
        }
        break;
    }
}
