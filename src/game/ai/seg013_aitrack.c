/* seg013: AI track following (aitrack_*): lane scoring, steering target vectors, speed file and section tables.
   Notes from the original asm: bare fistp (round to nearest) is cc_fistp(); (int)x is __CHP (truncate);
   float constants at 0x591xxx are read with the width the original uses (dword = float, qword = double);
   functions returning a Vec3f use the hidden pointer in ESI (struct return, see sigfix/seg013.tsv). */
#include "nfs4.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <math.h>

/* raw access to Car fields that the generated struct does not name */
#define CI(c, o)  (*(int *)((char *)(c) + (o)))
#define CU(c, o)  (*(unsigned int *)((char *)(c) + (o)))
#define CF(c, o)  (*(float *)((char *)(c) + (o)))
#define CB(c, o)  (*(unsigned char *)((char *)(c) + (o)))

/* globals of the AI module (all unnamed in nfs4_globals.h) */


/* circular add of a signed step to a segment index (wrap by the node count) */
static int wrap_add(int seg, int step)
{
    int r = seg + step;
    if (step < 0) {
        if (r < 0)
            r += g_track_node_count;
    } else if (r >= g_track_node_count) {
        r -= g_track_node_count;
    }
    return r;
}

/* clear the lane-ahead/behind tables and the traffic counter */
/* 0x4194b0 */
void aitrack_reset_lane_state(void)
{
    memset(((char *)NFS4_BLK(g_aicar_lane_car_ahead)), 0, 0x48); DATA_CLEARED(NFS4_BLK(g_aicar_lane_car_ahead), 0x48);
    g_aicar_traffic_removed_count = 0;
}

/* 0x4194e0 */
void aitrack_init_clear_counter(void)
{
    g_aicar_traffic_removed_count = 0;
}

/* 0x4194f0 */
void aitrack_init_car(Car *car)
{
    aitrack_reset_car_state(car);
    aidrv_init_car_params(car);
    if ((car->flags & 1) != 0) {
        airace_init_car_flags(car);
    }
}

/* reset the AI state blocks of a car */
/* 0x419530 */
void aitrack_reset_car_state(Car *car)
{
    car->gate_state = 0;
    memset((char *)car + 0x5bc, 0, 200); PCLEARED_RANGE(Car, car, 0x5bc, 200);
    car->traffic_state = 0;
    memset(&car->cop_ai_state, 0, 0x34);
    memset(&car->cop_state, 0, 0xbc); PCLEARED_RANGE(Car, car, 0x6bc, 0xbc);
    memset(&car->sync, 0, 0x8c);
    car->unk_2b0 = 0;
    car->target_lateral = 0.0;
    car->target_speed = 0.0;
    car->unk_80c[0] = 0.0;
    car->unk_80c[1] = 0.0;
    car->unk_80c[2] = 0.0;
    car->speed = 0.0;
    car->abs_speed = 0.0;
    car->speed_scale = 1.0;
    car->lateral_pos = 0.0;
    car->lane_offset_214 = 0.0;
    car->lateral_cur = 0.0;
    car->target = (Car *)0x0;
    car->cop_group = (void *)0x0;
    car->recovery_active = 0;
    car->recovery_end_tick = 0;
    car->ai_flags = 0;
    car->status_events = 0;
    if ((car->flags & 0x10) != 0) {
        *(unsigned char *)&car->ai_flags = (unsigned char)car->ai_flags | 2;
    }
    if (((car->flags & 0x20) != 0) && ((car->flags & 4) == 0)) {
        *(unsigned char *)&car->ai_flags = (unsigned char)car->ai_flags | 2;
    }
    if ((car->flags & 4) != 0) {
        *(unsigned char *)&car->flags = (unsigned char)car->flags & 0xfd;
    }
    if ((car->flags & 0x20) != 0) {
        car->speed_cap = car->perf->top_speed_cap;
    }
    car->signal_state = 0;
    PFIELD(CarAuxXform, &car->aux_xform_b, ptr_74) = (void *)0x0;
    car->aux_a_enable = 0;
    PFIELD(CarAuxXform, &car->aux_xform_a, ptr_74) = (void *)0x0;
    if (g_opt_dir != 0) {
        car->signal_state = 1;
    }
    if (g_opt_mir != 0) {
        if ((car->flags & 4) == 0) {
            car->signal_state = 1;
        } else {
            car->signal_state = 2;
        }
    }
}

/* put the car on the road at its target lateral offset and give it the road direction * speed as velocity */
/* 0x419780 */
void aitrack_place_on_road_and_set_velocity(Car *car)
{
    float off[3];
    float v[3];
    CC_F32 float spd;
    int flip;

    memcpy(off, &DAT_005ccf28, 12);
    flip = g_reverse_dir ^ ((CB(car, 0x5a9) & 2) != 0);
    off[0] = CF(car, 0x808);
    off[1] = 1.0f;
    rbody_place_on_track_node((void *)car, CI(car, 0xf8), off, flip);
    memcpy(v, (char *)car + 0x4c, 12);
    spd = CF(car, 0x824);
    v[0] = v[0] * spd;
    v[1] = v[1] * spd;
    v[2] = v[2] * spd;
    memcpy((char *)car + 0x14, v, 12);
    CI(car, 0x58) = 0;
    CI(car, 0x5c) = 0;
    CI(car, 0x60) = 0;
    *(short *)((char *)car + 0x1a4) = 0;
    CI(car, 0x510) = 0;
    CI(car, 0x514) = 0;
    CI(car, 0x5d8) = 0;
}

/* wake a grounded car up: reset drivetrain, full brake, damp velocity */
/* 0x419880 */
void aitrack_try_activate_car(Car *car)
{
    if ((car->airborne_count == 0) && (DAT_00591ed8 < car->up[1])) {
        car->gear_timer = 0;
        cardyn_reset_drivetrain_state(car);
        car->brake = 0xff;
        rbody_damp_velocity_in_ground_frame(car);
    }
}

/* add lane votes (+1 / -3) to the three neighbour lanes depending on lane side and driving direction */
/* 0x4198e0 */
void aitrack_vote_lanes_by_direction(Car *car)
{
    int *r = (&g_aicar_lane_score_rows);
    int lane;

    if (g_aicar_flag_tracks_7_9 != 0)
        return;
    lane = CI(car, 0x5c4);
    if (((((CB(car, 0x5a9) & 2) == 0) == g_reverse_dir) || (g_aicar_track_dir_sign != 1)) &&
        ((((CB(car, 0x5a9) & 2) != 0) == g_reverse_dir) || (g_aicar_track_dir_sign != -1))) {
        if (lane - 1 < 7) {
            r[0] = r[0] + 1;
        }
        if (lane < 7) {
            r[1] = r[1] + 1;
        } else {
            r[1] = r[1] - 3;
        }
        if (lane + 1 < 7) {
            r[2] = r[2] + 1;
            return;
        }
        r[2] = r[2] - 3;
    } else {
        if (lane - 1 < 7) {
            r[0] = r[0] - 3;
        } else {
            r[0] = r[0] + 1;
        }
        if (lane < 7) {
            r[1] = r[1] - 3;
        } else {
            r[1] = r[1] + 1;
        }
        if (6 < lane + 1) {
            r[2] = r[2] + 1;
            return;
        }
    }
}

/* find the nearest car ahead / behind in each of the three lanes around this car */
/* 0x4199f0 */
void aitrack_scan_nearby_cars(Car *car)
{
    Car *cars[16];
    int dists[16];
    int n = 0;
    int window, dir, node, i, l, d;
    int lo, mid, hi;
    Car *other;

    window = cc_ftoi(CF(car, 0x824) * DAT_00591ee0 * DAT_00591ee8);
    if (window < 10) {
        window = 10;
    }
    if (((CB(car, 0x5a9) & 2) == 0) == g_reverse_dir) {
        dir = -1;
    } else {
        dir = 1;
    }
    node = CI(car, 0xf8);
    for (i = 0; i < g_all_car_count; i++) {
        if (i != CI(car, 0x1e8)) {
            other = g_car_ptrs_all[i];
            if (other->active != 0) {
                d = dir * aitrack_segment_delta((other->track_pos).node, node);
                if ((d > 0 ? d : -d) <= window) {
                    cars[n] = other;
                    dists[n] = d;
                    n++;
                }
            }
        }
    }
    (&g_aicar_lane_dist_ahead)[0] = window;
    (&g_aicar_lane_dist_ahead)[1] = window;
    (&g_aicar_lane_dist_ahead)[2] = window;
    (&g_aicar_lane_dist_behind)[0] = -window;
    (&g_aicar_lane_dist_behind)[1] = -window;
    (&g_aicar_lane_dist_behind)[2] = -window;
    for (i = 0; i < n; i++) {
        Car *c = cars[i];
        if (CI(c, 0x5c8) == CI(c, 0x5cc)) {
            lo = CI(c, 0x5c4) - CI(car, 0x5c4) + 1;
            mid = lo;
            hi = lo;
        } else {
            lo = CI(c, 0x5c8) - CI(car, 0x5c4) + 1;
            mid = CI(c, 0x5c4) - CI(car, 0x5c4) + 1;
            hi = CI(c, 0x5cc) - CI(car, 0x5c4) + 1;
        }
        for (l = lo; l <= hi; l++) {
            if ((-1 < l) && (l < 3)) {
                if (dists[i] < 0) {
                    if ((&g_aicar_lane_dist_behind)[l] < dists[i]) {
                        (&g_aicar_lane_dist_behind)[l] = dists[i];
                        (((Car **)&g_aicar_lane_car_behind))[l] = c;
                        (((unsigned short *)&g_lane_behind_flag))[l] = (unsigned short)(l == mid);
                        if ((CB((((Car **)&g_aicar_lane_car_behind))[l], 0x1f8) & 0x20) != 0) {
                            g_behind_is_cop = 1;
                        }
                    }
                } else if (dists[i] < (&g_aicar_lane_dist_ahead)[l]) {
                    (&g_aicar_lane_dist_ahead)[l] = dists[i];
                    (((Car **)&g_aicar_lane_car_ahead))[l] = c;
                    (&g_lane_ahead_flag)[l] = (unsigned short)(l == mid);
                }
            }
        }
    }
}

/* penalize lanes whose lane-mask bit is blocked on the way to target_seg (plus per-track hacks) */
/* 0x419d10 */
void aitrack_penalize_blocked_lanes(Car *car, int target_seg)
{
    int path[20];
    unsigned int bit[3];
    int node, k, l, m, step;
    int *score = (&g_score_blocked);

    bit[0] = aitrack_lane_to_mask_bit(car->lane_center - 1);
    bit[1] = aitrack_lane_to_mask_bit(car->lane_center);
    bit[2] = aitrack_lane_to_mask_bit(car->lane_center + 1);
    node = (car->track_pos).node;
    if (node == target_seg)
        return;
    for (k = 1; k < 0x14; k++) {
        step = k;
        if (((car->ai_flags & 0x200) == 0) == g_reverse_dir) {
            step = -k;
        }
        path[k] = wrap_add((car->track_pos).node, step);
        if (path[k] == target_seg)
            break;
    }
    for (l = 0; l < 3; l++) {
        if ((bit[l] & g_track_nodes[node].lane_mask) == 0) {
            score[l] = score[l] - 200;
            if (l == 0) {
                g_lane_shift = 1;
            } else if (l == 2) {
                g_lane_shift = -1;
            } else {
                g_lane_shift = 0;
            }
            break;
        }
        for (m = 1; m < k; m++) {
            if ((bit[l] & g_track_nodes[path[m]].lane_mask) == 0) {
                score[l] = score[l] - 0x41;
                break;
            }
        }
    }
    if ((g_track == 0xf) &&
        (((0x4af < (car->track_pos).node && ((car->track_pos).node < 0x4ed)) ||
          ((0x589 < (car->track_pos).node && ((car->track_pos).node < 0x5af)))))) {
        if (car->lane_center == 3) {
            score[2] = score[2] - 0x41;
        }
        if (car->lane_center == 5) {
            score[2] = score[2] - 0x41;
            score[0] = score[0] - 0x41;
        }
        if (car->lane_center == 7) {
            score[0] = score[0] - 0x41;
        }
    }
    if (((((car->flags & 1) != 0) && (g_track == 10)) && (g_reverse_dir != 0)) &&
        ((0x208 < (car->track_pos).node && ((car->track_pos).node < 0x21d)))) {
        if (car->lane_center == 7) {
            score[0] = score[0] - 0x41;
        }
        if (car->lane_center == 6) {
            score[1] = score[1] - 0x41;
        }
        if (car->lane_center == 5) {
            score[2] = score[2] - 0x41;
        }
    }
    if ((((car->flags & 1) != 0) && (g_track == 0x10)) &&
        ((g_reverse_dir == 0 && ((0x127 < (car->track_pos).node && ((car->track_pos).node < 0x141)))))) {
        if (car->lane_center < 7) {
            if (car->lane_center == 6) {
                score[2] = score[2] - 0x41;
            }
        } else {
            score[2] = score[2] - 0x41;
            score[1] = score[1] - 0x41;
        }
    }
}

/* penalize the side lanes when the car is outside the road lane range of seg */
/* 0x41a180 */
void aitrack_penalize_lanes_outside_road(Car *car, int seg)
{
    int lane;
    int node;

    lane = car->lane_center;
    if (((((car->flags & 1) == 0) || (g_reverse_dir != 0)) || (g_track != 0x10)) ||
        (((car->track_pos).node < 0x127 || (0x168 < (car->track_pos).node)))) {
        if (((lane < 7 - g_track_nodes[seg].left_lanes) || (g_track_nodes[seg].right_lanes + 6 < lane)) &&
            (node = (car->track_pos).node, 7 - g_track_nodes[node].left_lanes <= lane)) {
            if (g_track_nodes[node].right_lanes + 6 < lane) {
                return;
            }
            if (lane < 7) {
                DAT_005cce94 = DAT_005cce94 + 0x28;
                return;
            }
            DAT_005cce8c = DAT_005cce8c + 0x28;
        }
    } else {
        DAT_005cce8c = DAT_005cce8c - 0x28;
    }
}

/* penalize lanes at or beyond the road edge */
/* 0x41a290 */
void aitrack_penalize_lanes_near_edge(Car *car)
{
    int *s = (&g_score_edge);
    int orig_mid = s[1];
    int node = CI(car, 0xf8);
    int lane = CI(car, 0x5c4);
    TrackNode *n = &g_track_nodes[node];
    TrackNode *m;
    int l1 = lane - 1;
    int v;

    if ((l1 == 6 - n->left_lanes) || (l1 == n->right_lanes + 7)) {
        m = &g_track_nodes[CI(car, 0xf8)];
        v = s[0] - 0x1e;
        if (m->left_edge - (float)m->left_lanes * m->left_lane_width < CF(car, 0x90)) {
            v = s[0] - 0x50;
        }
    } else {
        v = s[0];
    }
    s[0] = v;
    if ((6 - n->left_lanes == lane) || (n->right_lanes + 7 == lane)) {
        s[1] = s[1] - 0x1e;
        if (((lane < 7) &&
             (m = &g_track_nodes[CI(car, 0xf8)],
              m->left_edge - (float)m->left_lanes * m->left_lane_width < CF(car, 0x90))) ||
            ((6 < lane) &&
             (m = &g_track_nodes[CI(car, 0xf8)],
              m->right_edge - (float)m->right_lanes * m->right_lane_width < CF(car, 0x90)))) {
            s[1] = orig_mid - 0x50;
        }
    }
    {
        int l2 = lane + 1;
        if ((l2 == 6 - n->left_lanes) || (l2 == n->right_lanes + 7)) {
            m = &g_track_nodes[CI(car, 0xf8)];
            v = s[2] - 0x1e;
            if (m->right_edge - (float)m->right_lanes * m->right_lane_width < CF(car, 0x90)) {
                v = s[2] - 0x50;
            }
        } else {
            v = s[2];
        }
        s[2] = v;
    }
    l1 = CI(car, 0x5c4) - 1;
    if ((l1 < 6 - n->left_lanes) || (n->right_lanes + 7 < l1)) {
        s[0] = s[0] - 200;
    }
    if ((CI(car, 0x5c4) < 6 - n->left_lanes) || (n->right_lanes + 7 < CI(car, 0x5c4))) {
        s[1] = s[1] - 200;
    }
    l1 = CI(car, 0x5c4) + 1;
    if ((l1 < 6 - n->left_lanes) || (n->right_lanes + 7 < l1)) {
        s[2] = s[2] - 200;
    }
}

/* penalize the lanes of static obstacles within 14 segments ahead */
/* 0x41a5c0 */
void aitrack_penalize_lanes_obstacles(Car *car)
{
    int i, l, sgn, d, lane;
    char *obj;
    int *score = (&g_score_obstacle);

    for (i = 0; i < g_prop_count; i++) {
        obj = (((char **)&g_prop_table))[i];
        if (CB(obj, 4) != 0) {
            if (((CB(car, 0x5a9) & 2) == 0) == g_reverse_dir) {
                sgn = -1;
            } else {
                sgn = 1;
            }
            d = sgn * aitrack_segment_delta(CI(obj, 0xf8), CI(car, 0xf8));
            if ((0 < d) && (d < 0xe)) {
                lane = aitrack_lane_from_world_pos((float *)(obj + 8), CI(obj, 0xf8));
                for (l = 0; l < 3; l++) {
                    if (l - 1 + CI(car, 0x5c4) == lane) {
                        score[l] = score[l] - 0x13;
                    }
                }
            }
        }
    }
}

/* penalize the lanes of the 8 hazard entries (stride 0x50) within 16 segments ahead */
/* 0x41a6b0 */
void aitrack_penalize_lanes_hazards(Car *car)
{
    int k, l, sgn, d;
    char *e;
    int *score = (&g_score_hazard);

    for (k = 0; k < 8; k++) {
        e = &g_spike_slots + k * 0x50;
        if (*(int *)e != 0) {
            if (((CB(car, 0x5a9) & 2) == 0) == g_reverse_dir) {
                sgn = -1;
            } else {
                sgn = 1;
            }
            d = sgn * aitrack_segment_delta(*(int *)(e + 0x34), CI(car, 0xf8));
            if ((0 < d) && (d < 0x10)) {
                for (l = 0; l < 3; l++) {
                    if (l + CI(car, 0x5c4) - 1 == *(int *)(e + 0x38)) {
                        score[l] = score[l] - 0x50;
                        if (l == 1) {
                            CF(car, 0x804) = CF(car, 0x804) * DAT_00591ef0;
                        }
                    }
                }
            }
        }
    }
}

/* penalize the lanes of the moving objects (stride 0x224) within 16 segments ahead */
/* 0x41a7d0 */
void aitrack_penalize_lanes_moving_objects(Car *car)
{
    int i, l, sgn, d, lane, seg;
    char *o;
    CC_F32 float fm;
    int *score = (&g_score_blocked);

    for (i = 0; i < g_dyn_count; i++) {
        o = &g_dyn_bodies + i * 0x224;
        if (((car->mass * DAT_00591ef8) > *(float *)(o + 0x20)) && ((car->flags & 0x10) == 0))
            continue;
        seg = *(int *)(o + 0xf8);
        lane = aitrack_lane_from_lateral(seg, *(float *)(o + 0x1a0));
        fm = *(float *)(o + 0x20) * car->inv_mass;
        if (((car->ai_flags & 0x200) == 0) == g_reverse_dir) {
            sgn = -1;
        } else {
            sgn = 1;
        }
        d = sgn * aitrack_segment_delta(seg, (car->track_pos).node);
        if ((0 < d) && (d < 0x10)) {
            for (l = 0; l < 3; l++) {
                if (l - 1 + car->lane_center == lane) {
                    score[l] = score[l] + (int)(fm * DAT_00591efc);
                    if ((l == 1) && (0x3f400000 < *(int *)&fm)) {
                        car->target_speed = car->target_speed * DAT_00591f00;
                    }
                }
            }
        }
    }
}

/* per lane: closing speed to the car ahead -> penalty (opposite direction / same direction) */
/* 0x41a950 */
void aitrack_adjust_lanes_for_speed_diff(Car *car)
{
    int i, pen, dist;
    Car *other;
    CC_F32 float diff, t;

    for (i = 0; i < 3; i++) {
        other = (((Car **)&g_aicar_lane_car_ahead))[i];
        if (other == 0)
            continue;
        if ((CF(other, 0x820) < 0.0) == (CF(car, 0x820) < 0.0)) {
            t = (float)fabs(CF(car, 0x804));
            diff = t - (float)fabs(CF(other, 0x820));
            if ((0.0 < diff) && (dist = (&g_aicar_lane_dist_ahead)[i], dist < 10)) {
                if (diff < DAT_00591f28) {
                    pen = cc_fistp(diff * DAT_00591f30 * DAT_00591f38 +
                                   DAT_00591f20) - 3;
                } else {
                    pen = -8;
                }
                if (dist - 5 > 0) {
                    pen += dist - 5;
                }
                if ((&g_lane_ahead_flag)[i] == 0) {
                    pen = pen / 2;
                }
                if (pen < 0) {
                    (&g_score_speed_same)[i] = (&g_score_speed_same)[i] + pen;
                }
            }
        } else {
            diff = CF(car, 0x820) - CF(other, 0x820);
            if (1.0 < fabs(diff)) {
                float q = (float)((double)(&g_aicar_lane_dist_ahead)[i] * DAT_00591f08);
                CC_F32 float r = q / diff;
                pen = -0x23 - cc_fistp(r * DAT_00591f10 * DAT_00591f18 +
                                       DAT_00591f20);
                if ((&g_lane_ahead_flag)[i] == 0) {
                    pen = pen / 2;
                }
                if (pen < 0) {
                    (&g_score_speed_opp)[i] = (&g_score_speed_opp)[i] + pen;
                }
            }
        }
    }
}

/* penalize the left / right lane when a car is within 2 segments ahead */
/* 0x41ab40 */
Car *aitrack_penalize_adjacent_close_cars(Car *a)
{
    if (((((Car **)&g_aicar_lane_car_ahead))[0] != 0) && ((&g_aicar_lane_dist_ahead)[0] < 2)) {
        g_lane_pen_c = g_lane_pen_c - 4;
    }
    if (((((Car **)&g_aicar_lane_car_ahead))[2] != 0) && ((&g_aicar_lane_dist_ahead)[2] < 2)) {
        DAT_005cce88 = DAT_005cce88 - 4;
    }
    return a;
}

/* sum the 15 score rows per lane and pick the best of lane-1 / lane / lane+1 */
/* 0x41ab90 */
void aitrack_choose_target_lane(Car *car)
{
    int sum_l = 0, sum_m = 0, sum_r = 0;
    int best, i;
    int *r = (&g_aicar_lane_score_rows);

    for (i = 0; i < 0xf; i++) {
        sum_l = sum_l + r[i * 3];
        sum_m = sum_m + r[i * 3 + 1];
        sum_r = sum_r + r[i * 3 + 2];
    }
    g_aicar_target_lane = CI(car, 0x5c4);
    best = sum_m;
    if (sum_m < sum_l) {
        g_aicar_target_lane = CI(car, 0x5c4) - 1;
        best = sum_l;
    }
    if (best < sum_r) {
        g_aicar_target_lane = CI(car, 0x5c4) + 1;
    }
    if (g_aicar_target_lane < 0) {
        g_aicar_target_lane = 0;
        return;
    }
    if (0xd < g_aicar_target_lane) {
        g_aicar_target_lane = 0xd;
    }
}

/* clear flag 0x10 of the car when its heading is 200..300 away from the road heading */
/* 0x41ac70 */
void aitrack_clear_flag_when_aligned(Car *car)
{
    int a;

    if ((CB(car, 0x5a9) & 0x10) != 0) {
        if ((CU(car, 0x5a8) & 0x200) == (unsigned int)g_reverse_dir) {
            a = CI(car, 0xd4);
        } else {
            a = vmath_angle_diff_1024(CI(car, 0xd4), -0x200);
        }
        a = vmath_angle_diff_1024(a, CI(car, 0x208));
        if (a < 1) {
            a = -a;
        }
        if ((200 < a) && (a < 300)) {
            CB(car, 0x5a9) = CB(car, 0x5a9) & 0xef;
        }
    }
}

/* convert the target lane (7 = center) to a lateral offset in car+0x808, clamped to the road edges */
/* 0x41ad10 */
void aitrack_compute_target_lateral_offset(Car *car)
{
    int node = CI(car, 0xf8);
    TrackNode *n = &g_track_nodes[node];
    int tl = g_aicar_target_lane;
    CC_F32 float r;

    if ((6 - n->left_lanes == tl) || (n->right_lanes + 7 == tl)) {
        if (tl < 7) {
            CF(car, 0x808) = (float)(-(6 - tl)) * n->left_lane_width;
            r = CF(car, 0x90);
            r = CF(car, 0x808) - r;
        } else {
            CF(car, 0x808) = (float)(tl - 7) * n->right_lane_width;
            r = CF(car, 0x90) + CF(car, 0x808);
        }
        CF(car, 0x808) = r;
    } else {
        if (tl < 7) {
            CF(car, 0x808) = (float)(-(6 - tl)) * n->left_lane_width;
            r = CF(car, 0x808) - n->left_lane_width * DAT_00591f40;
        } else {
            CF(car, 0x808) = (float)(tl - 7) * n->right_lane_width;
            r = n->right_lane_width * DAT_00591f40 + CF(car, 0x808);
        }
        CF(car, 0x808) = r;
    }
    if (n->right_edge - CF(car, 0x90) < CF(car, 0x808)) {
        CF(car, 0x808) = n->right_edge - CF(car, 0x90);
    }
    if (CF(car, 0x808) < CF(car, 0x90) - n->left_edge) {
        CF(car, 0x808) = CF(car, 0x90) - n->left_edge;
    }
    if (g_lane_shift != 0) {
        int s = g_lane_shift;
        if ((CB(car, 0x5a9) & 2) != 0) {
            s = -g_lane_shift;
        }
        CF(car, 0x808) = (float)s * CF(car, 0x90) + CF(car, 0x808);
    }
}

/* 0x41afd0 */
void aitrack_begin_lane_scan(Car *car)
{
    memset(((char *)&g_aicar_lane_score_rows), 0, 0xb4);
    memset(((char *)NFS4_BLK(g_aicar_lane_car_ahead)), 0, 0x48); DATA_CLEARED(NFS4_BLK(g_aicar_lane_car_ahead), 0x48);
    aitrack_update_car_lane_indices(car);
    aitrack_vote_lanes_by_direction(car);
    aitrack_scan_nearby_cars(car);
}

/* lookahead segment, then all lane penalty passes */
/* 0x41b020 */
void aitrack_evaluate_lanes(Car *car)
{
    int seg;

    seg = aitrack_lookahead_segment(car, 2.5f, 9, 0x32);
    aitrack_penalize_lanes_outside_road(car, seg);
    aitrack_penalize_blocked_lanes(car, seg);
    aitrack_penalize_lanes_near_edge(car);
    if ((car->flags & 4) == 0) {
        aitrack_penalize_lanes_hazards(car);
        aitrack_penalize_lanes_obstacles(car);
        aitrack_adjust_lanes_for_speed_diff(car);
        aitrack_penalize_adjacent_close_cars(car);
        aitrack_penalize_lanes_moving_objects(car);
    }
}

/* vector from the car to the car it targets (+0x5b0); copies that car's lateral to +0x828 */
/* 0x41b0a0 */
Vec3f aitrack_vec_to_target_car(Car *car)
{
    Vec3f v;
    float *t = (float *)((char *)car->target + 8);
    float *p = (float *)((char *)car + 8);

    v.x = t[0] - p[0];
    v.y = t[1] - p[1];
    v.z = t[2] - p[2];
    CF(car, 0x828) = CF(car->target, 0x818);
    return v;
}

/* like vec_to_target_car, aiming at the target position + its velocity * const */
/* 0x41b110 */
Vec3f aitrack_vec_to_target_car_lead(Car *car)
{
    Vec3f v;
    CC_F32 float lead[3];
    float *vel = (float *)((char *)car->target + 0x14);
    float *t;
    float *p = (float *)((char *)car + 8);
    CC_F32 float k = DAT_00591f44;

    lead[0] = vel[0] * k;
    lead[1] = vel[1] * k;
    lead[2] = vel[2] * k;
    t = (float *)((char *)car->target + 8);
    lead[0] = t[0] + lead[0];
    lead[1] = t[1] + lead[1];
    lead[2] = t[2] + lead[2];
    v.x = lead[0] - p[0];
    v.y = lead[1] - p[1];
    v.z = lead[2] - p[2];
    CF(car, 0x828) = CF(car->target, 0x818);
    return v;
}

/* vector from the car to the road node it is on */
/* 0x41b1d0 */
Vec3f aitrack_vec_to_road_node(Car *car)
{
    Vec3f v;
    TrackNode *n = g_track_nodes + CI(car, 0xf8);
    float *p = (float *)((char *)car + 8);

    v.x = n->pos[0] - p[0];
    v.y = n->pos[1] - p[1];
    v.z = n->pos[2] - p[2];
    return v;
}

/* identical copy of vec_to_road_node (used for flag +0x5a9 & 8) */
/* 0x41b250 */
Vec3f aitrack_vec_to_road_node_b(Car *car)
{
    Vec3f v;
    TrackNode *n = g_track_nodes + CI(car, 0xf8);
    float *p = (float *)((char *)car + 8);

    v.x = n->pos[0] - p[0];
    v.y = n->pos[1] - p[1];
    v.z = n->pos[2] - p[2];
    return v;
}

/* lookahead segment for steering: speed based point, then walks along the road while it turns little */
/* 0x41b2d0 */
int aitrack_find_lookahead_segment(Car *car)
{
    int dir, seg_a, b, cur;
    CC_F32 float dot;

    if (((CB(car, 0x5a9) & 2) != 0) == g_reverse_dir) {
        dir = 1;
    } else {
        dir = -1;
    }
    seg_a = CI(car, 0xf8);
    b = aitrack_lookahead_segment(car, 1.7f, 4, 0x14);
    if (((g_track != 10) || (seg_a < 0x225)) || (cur = b, 0x235 < seg_a)) {
        cur = wrap_add(seg_a, dir * 4);
        dot = 1.0f;
        while ((aitrack_segment_delta(cur, b) != 0) && (DAT_00591f48 < fabs(dot))) {
            cur = wrap_add(cur, dir);
            dot = aitrack_segment_dir_dot(seg_a, cur);
        }
    }
    return cur;
}

/* vector to the racing-line point ahead (speed file lateral offset) */
/* 0x41b400 */
Vec3f aitrack_vec_to_racing_line_point(Car *car)
{
    Vec3f v;
    int dir, n, seg, d;
    CC_F32 double lat;
    CC_F32 float right[3], p[3], off[3];
    TrackNode *nd;

    if (((CB(car, 0x5a9) & 2) != 0) == g_reverse_dir) {
        dir = 1;
    } else {
        dir = -1;
    }
    lat = aitrack_get_speed_file_lateral(CI(car, 0xf8), 0);
    n = cc_fistp((double)CF(car, 0x818) - lat);
    if (n < 1) {
        n = -n;
    }
    n = n * 2;
    if (n < 4) {
        n = 4;
    }
    seg = aitrack_find_lookahead_segment(car);
    d = wrap_add(seg, -CI(car, 0xf8));
    if (n <= d) {
        seg = wrap_add(CI(car, 0xf8), dir * n);
    }
    while (aitrack_get_speed_file_lane(seg, 0) == 0) {
        seg = wrap_add(seg, dir);
    }
    nd = &g_track_nodes[seg];
    p[0] = nd->pos[0];
    p[1] = nd->pos[1];
    p[2] = nd->pos[2];
    right[0] = CF(car, 0xa4);
    right[1] = CF(car, 0xa8);
    right[2] = CF(car, 0xac);
    lat = aitrack_get_speed_file_lateral(seg, 0);
    off[0] = (float)((double)right[0] * lat);
    off[1] = (float)((double)right[1] * lat);
    off[2] = (float)((double)right[2] * lat);
    off[0] = p[0] + off[0];
    off[1] = p[1] + off[1];
    off[2] = p[2] + off[2];
    v.z = off[2] - CF(car, 0x10);
    v.y = off[1] - CF(car, 0xc);
    v.x = off[0] - CF(car, 8);
    return v;
}

/* vector to the lookahead segment point, offset sideways by the lateral in +0x828 */
/* 0x41b6d0 */
Vec3f aitrack_vec_to_lookahead_point(Car *car)
{
    Vec3f v;
    int seg;
    CC_F32 float extra = 0.0f;
    CC_F32 float p[3], right[3], off[3];
    CC_F32 double lat;
    TrackNode *nd;

    seg = aitrack_find_lookahead_segment(car);
    if ((((seg < 0x210) && (0x204 < seg)) && (g_track == 10)) && (CF(car, 0x828) < 0.0)) {
        extra = -10.0f;
    }
    nd = &g_track_nodes[seg];
    p[0] = nd->pos[0];
    p[1] = nd->pos[1];
    p[2] = nd->pos[2];
    right[0] = CF(car, 0xa4);
    right[1] = CF(car, 0xa8);
    right[2] = CF(car, 0xac);
    lat = (double)CF(car, 0x828) + (double)extra;
    off[0] = (float)((double)right[0] * lat);
    off[1] = (float)((double)right[1] * lat);
    off[2] = (float)((double)right[2] * lat);
    off[0] = p[0] + off[0];
    off[1] = p[1] + off[1];
    off[2] = p[2] + off[2];
    v.x = off[0] - CF(car, 8);
    v.z = off[2] - CF(car, 0x10);
    v.y = off[1] - CF(car, 0xc);
    return v;
}

/* vector to waypoint segment +0x5ec plus right * lateral +0x828 */
/* 0x41b7e0 */
Vec3f aitrack_vec_to_waypoint(Car *car)
{
    Vec3f v;
    TrackNode *n = g_track_nodes + CI(car, 0x5ec);
    CC_F32 float off[3], p[3];
    double lat = CF(car, 0x828);

    off[0] = (float)((double)CF(car, 0xa4) * lat);
    off[1] = (float)((double)CF(car, 0xa8) * lat);
    off[2] = (float)((double)CF(car, 0xac) * lat);
    p[0] = n->pos[0] + off[0];
    p[1] = n->pos[1] + off[1];
    p[2] = n->pos[2] + off[2];
    v.x = p[0] - CF(car, 8);
    v.y = p[1] - CF(car, 0xc);
    v.z = p[2] - CF(car, 0x10);
    return v;
}

/* steering target vector: picks the helper by the AI flag bits; default = lookahead point with stuck handling.
   Original bug reproduced: after a respawn (hit_count > 8) the result vector is never written (stack garbage). */
/* 0x41b8b0 */
Vec3f aitrack_get_steer_target_vector(Car *car)
{
    Vec3f v;
    int node;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    if ((CB(car, 0x5a9) & 0x40) != 0) {
        v = aitrack_vec_to_target_car(car);
    } else if ((CB(car, 0x5a9) & 4) != 0) {
        v = aitrack_vec_to_target_car_lead(car);
    } else if ((CB(car, 0x5a9) & 0x10) != 0) {
        v = aitrack_vec_to_road_node(car);
    } else if ((CB(car, 0x5a9) & 8) != 0) {
        v = aitrack_vec_to_road_node_b(car);
    } else if ((CB(car, 0x5a9) & 0x80) != 0) {
        v = aitrack_vec_to_racing_line_point(car);
    } else if ((CI(car, 0x5ec) != 0) && (CI(car, 0x5ec) != CI(car, 0xf8)) &&
               (CF(car, 0x824) < DAT_00591f50)) {
        v = aitrack_vec_to_waypoint(car);
    } else if (aitrack_car_lane_invalid(car) != 0) {
        if (fabs(CF(car, 0x43c)) < DAT_00591f58) {
            CI(car, 0x838) = CI(car, 0x838) + 1;
        }
        if ((CI(car, 0x838) & 0x20) != 0) {
            v = aitrack_vec_to_road_node(car);
        } else {
            v = aitrack_vec_to_lookahead_point(car);
        }
        if (1000 < CI(car, 0x838)) {
            CI(car, 0x838) = 0;
            if ((CB(car, 0x5a8) & 1) == 0) {
                carupd_respawn_car_offset(car, 6);
            }
        }
    } else {
        CI(car, 0x838) = 0;
        if (CF(car, 0x824) > DAT_00591f50) {
            CI(car, 0x5e4) = 0;
            v = aitrack_vec_to_lookahead_point(car);
        } else if (8 < CI(car, 0x5e4)) {
            carupd_respawn_car_offset(car, 6);
            CI(car, 0x5e4) = 0;
        } else {
            node = CI(car, 0xf8);
            if ((4 < CI(car, 0x5e4)) &&
                ((CI(car, 0x5c4) < 6 - g_track_nodes[node].left_lanes) ||
                 (g_track_nodes[node].right_lanes + 7 < CI(car, 0x5c4)))) {
                v = aitrack_vec_to_road_node(car);
            } else {
                v = aitrack_vec_to_lookahead_point(car);
            }
        }
    }
    return v;
}

/* 0x41bb10 */
void aitrack_choose_lane_and_offset(Car *car)
{
    aitrack_choose_target_lane(car);
    aitrack_compute_target_lateral_offset(car);
}

/* flag +0x5a8 |= 8, timeout +0x5d0, cycle the signal state +0x5f4 0 -> 1 -> 2 -> 0 */
/* 0x41bb30 */
void aitrack_start_timed_signal(Car *car)
{
    CB(car, 0x5a8) = CB(car, 0x5a8) | 8;
    CI(car, 0x5d0) = g_frame_tick + 0x40;
    if (CU(car, 0x5f4) == 0) {
        CI(car, 0x5f4) = 1;
        return;
    }
    if (CU(car, 0x5f4) < 2) {
        CI(car, 0x5f4) = 2;
        return;
    }
    CI(car, 0x5f4) = 0;
}

/* after the timeout clear flag 8 and step the signal state back (2 -> 1, 1 -> 0) */
/* 0x41bbc0 */
void aitrack_end_timed_signal(Car *car)
{
    unsigned int s;

    if (((CB(car, 0x5a8) & 8) != 0) && (CI(car, 0x5d0) < g_frame_tick)) {
        CB(car, 0x5a8) = CB(car, 0x5a8) & 0xf7;
        s = CU(car, 0x5f4);
        if (s != 0) {
            if (s < 2) {
                CI(car, 0x5f4) = 0;
                return;
            }
            if (s == 2) {
                CI(car, 0x5f4) = 1;
                return;
            }
        }
    }
}

/* traffic car spawn state machine on car+0x5bc */
/* 0x41bc40 */
int aitrack_update_spawn_state(unsigned int *car)
{
    Car *c = (Car *)car;
    float pos[3];

    if (aispawn_gate_update(car) == 0)
        return 0;
    aidrv_step_signal_queue(c);
    if (CU(c, 0x5bc) != 0) {
        if (CU(c, 0x5bc) < 2) {
            if (aicop_should_respawn(c) != 0) {
                aicop_respawn_car(c);
                CI(c, 0x5bc) = 2;
                return 1;
            }
            return 0;
        }
        if (CU(c, 0x5bc) == 2) {
            if (aicop_check_respawn_needed(c) == 0) {
                return 1;
            }
            aicop_despawn_traffic_car(c);
            CI(c, 0x5bc) = 1;
            return 0;
        }
    }
    CI(c, 0x5bc) = 2;
    if ((c->ai_flags & 2) != 0) {
        memcpy(pos, &DAT_005acea0, 12);
        rbody_place_on_track_node(c, 0, pos, g_reverse_dir);
        aicop_despawn_traffic_car(c);
        CI(c, 0x5bc) = 1;
    }
    return 0;
}

/* build the per-segment section table (4 bytes per segment) from the per-track descriptor tables */
/* 0x41bd90 */
void aitrack_build_track_section_table(void)
{
    unsigned char *tbl;          /* descriptors: 16 bytes each */
    int ndesc;
    int i, k, thr;
    short sv;
    unsigned char cls;
    int in_run, run_start = 0, run_end = 0, j;
    unsigned char *e;

    switch (g_track) {
    case 0:  tbl = &DAT_005ad058; ndesc = 0xb;  break;
    case 1:  tbl = &DAT_005ad228; ndesc = 10;   break;
    case 2:  tbl = &DAT_005aceb8; ndesc = 0xd;  break;
    case 3:  tbl = &DAT_005ad108; ndesc = 8;    break;
    case 4:  tbl = &DAT_005ad2c8; ndesc = 0xb;  break;
    case 5:  tbl = &DAT_005ad188; ndesc = 10;   break;
    case 6:  tbl = &DAT_005acf88; ndesc = 0xd;  break;
    default: tbl = (unsigned char *)0; ndesc = 0;                break;
    case 10: tbl = &DAT_005ad378; ndesc = 0xb;  break;
    case 0xb: tbl = &DAT_005ad4e8; ndesc = 0x16; break;
    case 0xc: tbl = &DAT_005ad778; ndesc = 0xf;  break;
    case 0xd: tbl = &DAT_005ad988; ndesc = 0xf;  break;
    case 0xe: tbl = &DAT_005ad428; ndesc = 0xc;  break;
    case 0xf: tbl = &DAT_005ad648; ndesc = 0x13; break;
    case 0x10: tbl = &DAT_005ad868; ndesc = 0x12; break;
    case 0x11: tbl = &DAT_005ada78; ndesc = 0xc;  break;
    case 0x12: tbl = &DAT_005adb38; ndesc = 0x1a; break;
    }
    g_aicar_section_table = (unsigned char *)mem_alloc(&DAT_00591f60, g_track_node_count * 4, 0x10);
    for (i = 0; i < g_track_node_count; i++) {
        g_aicar_section_table[i * 4 + 3] = 0;
        g_aicar_section_table[i * 4 + 2] = 1;
        *(unsigned short *)(g_aicar_section_table + i * 4) = 0xffff;
    }
    if ((ndesc != 0) && (*(short *)(tbl + ndesc * 0x10 - 0xe) <= g_track_node_count)) {
        for (k = 0; k < ndesc; k++) {
            for (i = *(short *)(tbl + k * 0x10); i < (*(int *)(tbl + k * 0x10) >> 0x10); i++) {
                g_aicar_section_table[i * 4 + 3] = (unsigned char)(k + 1);
                g_aicar_section_table[i * 4 + 2] = 0;
            }
        }
        sv = 1;
        cls = 1;
        for (i = 0; i < g_track_node_count; i++) {
            if (g_aicar_section_table[i * 4 + 2] == 0) {
                cls = g_aicar_section_table[i * 4 + 3];
                sv = 1;
            } else {
                g_aicar_section_table[i * 4 + 3] = cls;
                *(short *)(g_aicar_section_table + i * 4) = sv;
                sv++;
            }
        }
        thr = 0;
        cls = (unsigned char)ndesc;
        sv = 0x400;
        i = g_track_node_count;
        while (i = i - 1, -1 < i) {
            if (*(short *)(g_aicar_section_table + i * 4) < 1) {
                sv = 1;
                thr = 0;
                cls = g_aicar_section_table[i * 4 + 3];
            } else {
                if (thr == 0) {
                    thr = (*(short *)(g_aicar_section_table + i * 4) + 1) / 2;
                }
                if (thr < *(short *)(g_aicar_section_table + i * 4)) {
                    g_aicar_section_table[i * 4 + 3] = cls;
                    *(short *)(g_aicar_section_table + i * 4) = sv;
                    sv++;
                }
            }
        }
        for (i = 0; i < g_track_node_count - 1; i++) {
            if (0 < *(short *)(g_aicar_section_table + i * 4)) {
                sv = *(short *)(g_aicar_section_table + i * 4);
                if (g_aicar_track_flag == 1) {
                    if (sv < 0x1f5) {
                        if (sv < 0x178) {
                            if (sv < 0xfb) {
                                if (sv < 0x7e) {
                                    g_aicar_section_table[i * 4 + 2] = 1;
                                } else {
                                    g_aicar_section_table[i * 4 + 2] = 6;
                                }
                            } else {
                                g_aicar_section_table[i * 4 + 2] = 7;
                            }
                        } else {
                            g_aicar_section_table[i * 4 + 2] = 8;
                        }
                    } else {
                        g_aicar_section_table[i * 4 + 2] = 9;
                    }
                } else if (sv < 0x193) {
                    if (sv < 0x12e) {
                        if (sv < 0xca) {
                            if (sv < 0x65) {
                                g_aicar_section_table[i * 4 + 2] = 1;
                            } else {
                                g_aicar_section_table[i * 4 + 2] = 2;
                            }
                        } else {
                            g_aicar_section_table[i * 4 + 2] = 3;
                        }
                    } else {
                        g_aicar_section_table[i * 4 + 2] = 4;
                    }
                } else {
                    g_aicar_section_table[i * 4 + 2] = 5;
                }
            }
        }
        for (i = 0; i < g_track_node_count; i++) {
            int dk = g_aicar_section_table[i * 4 + 3] - 1;
            char kind = g_aicar_section_table[i * 4 + 2];
            unsigned short *rec = (unsigned short *)(g_aicar_section_table + i * 4);
            unsigned short u;

            if (kind == 0) {
                if ((i & 1) == 0) {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 6);
                } else {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 4);
                }
                *rec = u;
            } else if (kind == 1) {
                if ((i & 1) == 0) {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 10);
                } else {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 8);
                }
                *rec = u;
            } else if (*(short *)(tbl + dk * 0x10 + 0xc) == -1) {
                g_aicar_section_table[i * 4 + 2] = 1;
                if ((i & 1) == 0) {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 10);
                } else {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 8);
                }
                *(unsigned short *)(g_aicar_section_table + i * 4) = u;
            } else {
                if ((i & 1) == 0) {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 0xe);
                } else {
                    u = *(unsigned short *)(tbl + dk * 0x10 + 0xc);
                }
                *(unsigned short *)(g_aicar_section_table + i * 4) = u;
            }
            if ((g_track_nodes[i].left_side_type == 2) || (g_track_nodes[i].right_side_type == 2)) {
                g_aicar_section_table[i * 4 + 1] = g_aicar_section_table[i * 4 + 1] | 2;
            }
        }
        in_run = 0;
        for (i = 0; i < g_track_node_count; i++) {
            if (in_run) {
                e = g_aicar_section_table + i * 4 + 1;
                if ((*e & 2) == 0) {
                    if (run_end - run_start < 0x14) {
                        for (j = run_start; j <= run_end; j++) {
                            g_aicar_section_table[j * 4 + 1] = g_aicar_section_table[j * 4 + 1] & 0xfd;
                        }
                    }
                    in_run = 0;
                } else {
                    run_end = run_end + 1;
                }
            } else if ((g_aicar_section_table[i * 4 + 1] & 2) != 0) {
                in_run = 1;
                run_end = i;
                run_start = i;
            }
        }
    }
}

/* load a speed file into the three speed-file tables; the file size must be 5.5 * segments */
/* 0x41c360 */
void aitrack_load_speed_file(char *path)
{
    short *src;
    int half, total, i, n;

    src = file_load_alloc(path, 0x10);
    half = (g_track_node_count + 1) / 2;
    total = half + g_track_node_count * 5;
    if (src != (short *)0x0) {
        g_aicar_speedfile_lane = (unsigned char *)src + half;
        g_aicar_speedfile_lateral = (float *)(g_aicar_speedfile_lane + g_track_node_count);
        g_aicar_speedfile_speed = (unsigned char *)src;
        if (heap_get_block_size(src) < total) {
            g_aicar_speedfile_speed = (unsigned char *)mem_alloc(&DAT_00591f61,
                                                         (g_track_node_count + 1) / 2 + g_track_node_count * 5, 0x10);
            half = (g_track_node_count + 1) / 2;
            g_aicar_speedfile_lane = g_aicar_speedfile_speed + half;
            g_aicar_speedfile_lateral = (float *)(g_aicar_speedfile_lane + g_track_node_count);
            n = half + g_track_node_count;
            bcopy(src, g_aicar_speedfile_speed, n);
            mem_free(src);
            for (i = 0; i < g_track_node_count; i++) {
                g_aicar_speedfile_lateral[i] = aitrack_lane_to_lateral(aitrack_get_speed_file_lane(i, 0), i, 2.0f);
            }
        }
    }
    if (heap_get_block_size(g_aicar_speedfile_speed) != total) {
        fatal_error(&DAT_00591f62);
    }
}

/* 0x41c4c0 */
void aitrack_load_track_speed_file(void)
{
    char *name;

    if (g_reverse_dir == 0) {
        name = &DAT_00591f89;
    } else {
        name = &DAT_00591f7f;
    }
    name = world_make_track_file_path(name);
    aitrack_load_speed_file(name);
    g_aicar_speedfile_disabled = 0;
}

/* speed byte of segment seg/2 as float, or 64.0 when the speed file is disabled */
/* 0x41c500 */
float aitrack_get_speed_file_speed(int seg, int flag)
{
    CC_F32 float r;

    (void)flag;
    if (g_aicar_speedfile_disabled == 0) {
        r = (float)g_aicar_speedfile_speed[seg / 2];
    } else {
        r = 64.0f;
    }
    return r;
}

/* preferred lane (high nibble of the lane byte), 7 when the speed file is disabled */
/* 0x41c550 */
int aitrack_get_speed_file_lane(int seg, int flag)
{
    (void)flag;
    if (g_aicar_speedfile_disabled != 0) {
        return 7;
    }
    return (int)(unsigned int)g_aicar_speedfile_lane[seg] >> 4;
}

/* 0x41c590 */
float aitrack_get_speed_file_lateral(int seg, int dir)
{
    CC_F32 float r;

    (void)dir;
    if (g_aicar_speedfile_disabled == 0) {
        r = g_aicar_speedfile_lateral[seg];
    } else {
        r = 0.0f;
    }
    return r;
}

/* 0x41c5d0 */
int aitrack_get_track_direction_sign(void)
{
    if ((g_track != 5) && (g_track != 0)) {
        return 1;
    }
    return -1;
}

/* 0x41c620 */
int aitrack_track_uses_section_ranks(void)
{
    int r;

    switch (g_track) {
    case 10:
    case 0xb:
    case 0xc:
    case 0xe:
    case 0xf:
    case 0x10:
    case 0x12:
        r = 0;
        break;
    default:
        r = 1;
    }
    return r;
}

/* start segment and start position (x, 0, 0) of the current track */
/* 0x41c6a0 */
void aitrack_get_track_start_point(int *seg_out, float *pos_out)
{
    CC_F32 float x;

    switch (g_track) {
    case 0:  *seg_out = 6;     x = -25.0f;  break;
    case 1:  *seg_out = 0x176; x = 50.0f;   break;
    case 2:  *seg_out = 1;     x = 200.0f;  break;
    case 3:  *seg_out = 0x33a; x = 90.0f;   break;
    case 4:  *seg_out = 0xaa;  x = 25.0f;   break;
    case 5:  *seg_out = 0x6e;  x = 200.0f;  break;
    case 6:  *seg_out = 7;     x = 80.0f;   break;
    default: *seg_out = 0x1e;  x = 80.0f;   break;
    case 10: *seg_out = 0x232; x = -200.0f; break;
    case 0xb:
    case 0xf: *seg_out = 0x69; x = -200.0f; break;
    case 0xc: *seg_out = 0x2a2; x = 70.0f;  break;
    case 0xd: *seg_out = 0x54d; x = -28.0f; break;
    case 0xe: *seg_out = 0x40e; x = 100.0f; break;
    case 0x10: *seg_out = 0x7e; x = 30.0f;  break;
    case 0x11: *seg_out = 0x63b; x = 100.0f; break;
    case 0x12: *seg_out = 0x2de; x = -40.0f; break;
    }
    pos_out[0] = x;
    pos_out[1] = 0.0f;
    pos_out[2] = 0.0f;
}

/* race time limit for the time-attack style modes */
/* 0x41c850 */
void aitrack_compute_mode_time_limit(void)
{
    unsigned short tv;
    int cls, base, i, mincls;

    g_race_end_time = 0;
    if (g_lap_mode == 1) {
        g_race_end_time = g_frame_start + 0x1e00;
    } else if (g_lap_mode == 2) {
        base = g_track_node_count / 10;
        tv = (&g_car_class_text_ids)[g_track];
        if (0x210 < tv) {
            if (tv < 0x212) {
                base = (base * 0x78) / 100;
            } else if (tv == 0x212) {
                base = (base * 0x82) / 100;
            }
        }
        mincls = 3;
        for (i = 0; i < g_661a64; i++) {
            cls = cardb_id_to_index(g_car_ptrs_racers[i]->setup->car_id);
            cls = cardb_get_class(cls);
            if (cls < mincls) {
                mincls = cls;
            }
        }
        base = (base / 0xf) * 0x3c0;
        switch (mincls) {
        case 1:
            base = base + 0x3c0;
            break;
        case 2:
            base = base + 0x780;
            break;
        case 3:
            base = base + 0xb40;
        }
        g_race_end_time = base * g_lap_count + g_frame_start;
    }
}

/* signed circular difference a - b, wrapped to +-count/2 */
/* 0x41c9c0 */
int aitrack_segment_delta(int a, int b)
{
    int half = g_track_node_count >> 1;
    int d = a - b;

    if (half < d) {
        d = d - g_track_node_count;
    } else if ((-d != half) && (d <= -half)) {
        d = d + g_track_node_count;
    }
    return d;
}

/* segment ahead of the car: clamp(speed * scale * const, min, max) steps along the road */
/* 0x41ca10 */
int aitrack_lookahead_segment(Car *car, float scale, int min_n, int max_n)
{
    int n, step;

    n = cc_fistp(CF(car, 0x824) * scale * DAT_00591f98);
    if (n < min_n) {
        n = min_n;
    }
    if (max_n < n) {
        n = max_n;
    }
    if (CI(car, 0x834) == 1) {
        n = -n;
    }
    step = n;
    if (((CB(car, 0x5a9) & 2) == 0) == g_reverse_dir) {
        step = -n;
    }
    return wrap_add(CI(car, 0xf8), step);
}

/* lane-mask bit of lane (clamped) at segment seg */
/* 0x41cc00 */
unsigned int aitrack_lane_blocked_mask(int seg, int lane)
{
    int x;

    x = 8 - (7 - lane);
    if (x < 0) {
        x = 0;
    }
    if (0xf < x) {
        x = 0xf;
    }
    return g_track_nodes[seg].lane_mask & (1 << ((0xfU - (unsigned char)x) & 0x1f));
}

/* 0x41cc80 */
int aitrack_lane_to_mask_bit(int lane)
{
    int x;

    x = 8 - (7 - lane);
    if (x < 0) {
        x = 0;
    }
    if (0xf < x) {
        x = 0xf;
    }
    return 1 << ((0xfU - (unsigned char)x) & 0x1f);
}

/* lane index 0..13 (7 = center) of a lateral offset on segment seg */
/* 0x41cce0 */
int aitrack_lane_from_lateral(int seg, float lateral)
{
    int lane;
    CC_F32 float width;
    CC_F32 float prod;

    if (0.0 <= lateral) {
        lane = 7;
        width = g_track_nodes[seg].right_lane_width;
        lateral = lateral - width * DAT_00591fa0;
    } else {
        lane = 6;
        width = g_track_nodes[seg].left_lane_width;
        lateral = width * DAT_00591fa0 + lateral;
    }
    prod = lateral * (&g_aicar_recip_table)[cc_fistp(width * DAT_00591fa4)];
    lane = lane + cc_fistp(prod);
    if (lane < 0) {
        lane = 0;
    }
    if (0xd < lane) {
        lane = 0xd;
    }
    return lane;
}

/* debug text: two 7-char rows of the lane mask ('S' edge, 'O' outside, 'P' on road) */
/* 0x41cdc0 */
void aitrack_format_lane_blocked_string(int section, char *out)
{
    char row1[8];
    char row2[8];
    int i;
    TrackNode *n;

    memcpy(row1, &DAT_005adcd8, 8);
    memcpy(row2, &DAT_005adce0, 8);
    for (i = 0; i < 7; i++) {
        row1[i] = '-';
        if (aitrack_lane_blocked_mask(section, i) != 0) {
            n = &g_track_nodes[section];
            if ((6 - n->left_lanes == i) || (n->right_lanes + 7 == i)) {
                row1[i] = 'S';
            }
            if ((i < 6 - n->left_lanes) || (n->right_lanes + 7 < i)) {
                row1[i] = 'O';
            }
            if ((7 - n->left_lanes <= i) && (i <= n->right_lanes + 6)) {
                row1[i] = 'P';
            }
        }
        row2[i] = '-';
        if (aitrack_lane_blocked_mask(section, i + 7) != 0) {
            n = &g_track_nodes[section];
            if ((i + 7 == 6 - n->left_lanes) || (i + 7 == n->right_lanes + 7)) {
                row2[i] = 'S';
            }
            if ((i + 7 < 6 - n->left_lanes) || (n->right_lanes + 7 < i + 7)) {
                row2[i] = 'O';
            }
            if ((7 - n->left_lanes <= i + 7) && (i + 7 <= n->right_lanes + 6)) {
                row2[i] = 'P';
            }
        }
    }
    sprintf(out, &DAT_00591fa8, row1, row2);
}

/* packed section-table dword at the segment ahead of the car, -1 without a car */
/* 0x41d060 */
int aitrack_lookup_section_ahead(Car *car)
{
    int seg;

    if (car == 0) {
        return -1;
    }
    seg = aitrack_lookahead_segment(car, (float)g_snd_qcount, 0, 0x96);
    return *(int *)(g_aicar_section_table + seg * 4);
}

/* car lane (+0x5c4) from the lateral +0x818, and lanes of the left/right body edges (+0x5c8/+0x5cc) */
/* 0x41d0d0 */
void aitrack_update_car_lane_indices(Car *car)
{
    int node = CI(car, 0xf8);

    CI(car, 0x5c4) = aitrack_lane_from_lateral(node, CF(car, 0x818));
    CI(car, 0x5c8) = aitrack_lane_from_lateral(node, (CF(car, 0x818) - CF(car, 0x214)) + DAT_00591fb0);
    CI(car, 0x5cc) = aitrack_lane_from_lateral(node, CF(car, 0x818) + CF(car, 0x214) + DAT_00591fb8);
}

/* difficulty (0/1/2) -> 0.83 / 0.88 / 0.95, clamped to [0,1] (other values: stack garbage in the original) */
/* 0x41d170 */
float aitrack_get_difficulty_scale(void)
{
    CC_F32 float v = 0.0f;
    unsigned int dif = (unsigned int)g_opt_d10;

    if (dif == 0) {
        v = 0.83f;
    } else if (dif < 2) {
        v = 0.88f;
    } else if (dif == 2) {
        v = 0.95f;
    }
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}

/* per-track float scale: 1.03 (tracks 12, 16), 1.06 (15), 1.07 (18, not reversed), else 1.0.
   Ghidra showed an int stub returning its argument; the asm returns a float through ST0 and takes no argument. */
/* 0x41d1f0 */
float aitrack_track_special_stub(void)
{
    CC_F32 float v = 1.0f;

    switch (g_track) {
    case 0xc:
    case 0x10:
        v = 1.03f;
        break;
    case 0xf:
        v = 1.06f;
        break;
    case 0x12:
        if (g_reverse_dir == 0) {
            v = 1.07f;
        }
        break;
    }
    return v;
}

/* per-track traffic parameters (+200 / +400 for the option flags) */
/* 0x41d290 */
void aitrack_init_track_traffic_params(void)
{
    int a, b;

    switch (g_track) {
    case 0:
        a = 7;
        b = 0x32;
        break;
    case 1:
    case 4:
    case 0xe:
        a = 7;
        b = 0x28;
        break;
    case 2:
    case 3:
        a = 7;
        b = 0x50;
        break;
    case 5:
        a = 7;
        b = 0x1e;
        break;
    case 6:
        a = 7;
        b = 0x78;
        break;
    case 7:
    case 8:
    case 9:
        a = 0;
        b = 100;
        break;
    default:
        a = 8;
        b = 0x28;
        break;
    case 0xb:
    case 0xf:
        a = 6;
        b = 0x78;
        break;
    case 0xc:
        a = 9;
        b = 0x50;
        break;
    case 0xd:
        a = 5;
        b = 100;
        break;
    case 0x10:
    case 0x11:
        a = 5;
        b = 0x50;
        break;
    case 0x12:
        a = 0xc;
        b = 0x14;
    }
    if (g_opt_dir != 0) {
        b = b + 200;
    }
    if (g_opt_mir != 0) {
        b = b + 400;
    }
    g_aicar_track_param_b = b;
    g_aicar_track_param_a = a;
}

/* 0x41d3b0 */
void aitrack_noop_d(void)
{
}

/* level init: difficulty, traffic params, reciprocal table, speed file, section table, start segment */
/* 0x41d3c0 */
void aitrack_level_init(void)
{
    int i, count;
    CC_F32 float s;
    unsigned int r;

    g_aicar_difficulty_scale = aitrack_get_difficulty_scale();
    aitrack_init_track_traffic_params();
    *(int *)&(&g_aicar_recip_table)[0] = 0;
    for (i = 1; i < 0x50; i++) {
        (&g_aicar_recip_table)[i] = 1.0 / ((float)i * DAT_00591fc0);
    }
    aitrack_load_track_speed_file();
    count = g_track_node_count;
    g_cop_cmp_speed = 0.0f;
    for (i = 0; i < count; i++) {
        s = aitrack_get_speed_file_speed(i, 0);
        if (g_cop_cmp_speed < s) {
            g_cop_cmp_speed = s;
        }
        s = aitrack_get_speed_file_speed(i, 0);
        if (g_cop_cmp_speed < s) {
            g_cop_cmp_speed = s;
        }
    }
    g_aicar_track_flag = aitrack_track_uses_section_ranks();
    aitrack_build_track_section_table();
    if (g_trackmode == 3) {
        aitrack_compute_mode_time_limit();
    }
    if (((g_track == 7) || (g_track == 8)) || (g_track == 9)) {
        g_aicar_flag_tracks_7_9 = 1;
    } else {
        g_aicar_flag_tracks_7_9 = 0;
    }
    g_aicar_track_dir_sign = aitrack_get_track_direction_sign();
    if (((g_trackmode == 3) && (g_conntype == 0)) && (g_lap_mode == 1)) {
        do {
            g_rand_prod = g_lcg_state * g_rand_mult;
            g_lcg_state = g_rand_prod & 0xffff;
            g_aicar_start_segment = (int)((((g_rand_prod & 0xffff00) >> 8) *
                                   (unsigned int)(g_track_node_count - 200)) >> 0x10) + 0x32;
            r = aitrack_segment_area_has_lane_gap(g_aicar_start_segment);
        } while (r != 0);
    }
}

/* 0x41d550 */
void aitrack_free_tables(void)
{
    if (g_aicar_section_table != (unsigned char *)0x0) {
        mem_free(g_aicar_section_table);
    }
    g_aicar_section_table = (unsigned char *)0x0;
    if (g_aicar_speedfile_speed != (unsigned char *)0x0) {
        mem_free(g_aicar_speedfile_speed);
        g_aicar_speedfile_speed = (unsigned char *)0x0;
    }
}

/* 0x41d590 */
int aitrack_track_is_10_to_18(void)
{
    if ((9 < g_track) && (g_track < 0x13)) {
        return 1;
    }
    return 0;
}

/* per-track/segment speed limit in m/s */
/* 0x41d600 */
float aitrack_get_speed_limit(int seg)
{
    switch (g_track) {
    case 0:
        if ((seg < 0x2a4) && (0x7e < seg)) {
            return 13.889f;
        }
        return 22.2224f;
    case 1:
        if (seg < 0x274) {
            if (0x189 < seg) {
                return 27.778f;
            }
            if ((seg < 0x147) && (0x1a < seg)) {
                return 27.778f;
            }
            return 13.889f;
        }
        return 13.889f;
    case 3:
    case 5:
        return 22.2224f;
    case 4:
        if ((0xec < seg) || (seg < 9)) {
            return 22.2224f;
        }
        return 13.889f;
    case 2:
        return 13.889f;
    case 6:
        return 18.0557f;
    case 7:
    case 8:
    case 9:
        return 111.7575f;
    case 10:
        if ((seg < 0x277) && (0x1e8 < seg)) {
            return 13.4109f;
        }
        return 22.3515f;
    case 0xc:
        return 22.3515f;
    case 0xb:
        if (seg < 0x3e9) {
            if (0x316 < seg) {
                return 31.2921f;
            }
            if (0xaa < seg) {
                return 29.05695f;
            }
        }
        return 24.58665f;
    case 0xd:
        if ((seg < 0x56f) && (0x528 < seg)) {
            return 13.889f;
        }
        return 22.2224f;
    case 0xe:
        if ((seg < 0x154) && (0x127 < seg)) {
            return 8.9406f;
        }
        return 22.3515f;
    case 0xf:
    case 0x10:
        return 22.3515f;
    case 0x11:
        if ((seg < 0x65f) && (0x60d < seg)) {
            return 13.889f;
        }
        return 22.2224f;
    case 0x12:
        if ((seg < 0x3e9) && (400 < seg)) {
            return 15.64605f;
        }
        return 20.11635f;
    default:
        return 20.11635f;
    }
}

/* returns g_aicar_difficulty_scale (0x5ccf48) as a float in ST0 (Ghidra showed an int identity stub) */
/* 0x41d820 */
float aitrack_identity_stub(void)
{
    return g_aicar_difficulty_scale;
}

/* 0x41d840 */
int aitrack_get_track_param_b(void)
{
    return g_aicar_track_param_b;
}

/* 0x41d850 */
int aitrack_get_track_param_a(void)
{
    return g_aicar_track_param_a;
}

/* heading of the road to the next segment minus the car heading (+0xd4), wrapped to +-0x200 */
/* 0x41d860 */
int aitrack_get_heading_delta(Car *car)
{
    int heading = CI(car, 0xd4);
    int next = CI(car, 0xf8) + 1;
    int d;

    if (next >= g_track_node_count) {
        next -= g_track_node_count;
    }
    d = rbody_scale_float_to_int(next);
    d = d - heading;
    if (0x200 < d) {
        d = d - 0x400;
    }
    if (d < -0x200) {
        d = d + 0x400;
    }
    return d;
}

/* xz dot product of the road directions of two segments (rounded to float) */
/* 0x41d8d0 */
float aitrack_segment_dir_dot(int seg_a, int seg_b)
{
    CC_F32 float r;

    r = g_track_nodes[seg_b].forward[0] * g_track_nodes[seg_a].forward[0] +
        g_track_nodes[seg_b].forward[2] * g_track_nodes[seg_a].forward[2];
    return r;
}

/* circular test: is seg within [start, start+count] */
/* 0x41d960 */
int aitrack_segment_in_range(int seg, int start, int count)
{
    int end = start + count;

    if (count < 0) {
        if (start + count < 0) {
            end = end + g_track_node_count;
        }
    } else if (g_track_node_count <= start + count) {
        end = end - g_track_node_count;
    }
    if (end < start) {
        if (seg < start) {
            if (end < seg)
                return 0;
        }
        return 1;
    }
    if (start <= seg) {
        if (end < seg)
            return 0;
        return 1;
    }
    return 0;
}

/* hard-coded segment ranges of tracks 0xf, 0xc and 0x10 */
/* 0x41d9e0 */
int aitrack_in_special_zone(Car *car)
{
    int node = CI(car, 0xf8);

    if (((((g_track != 0xf) || (node < 0x44c)) || (0x5cd < node)) &&
         ((g_track != 0xc || (((node < 800) || (0x389 < node)) && ((node < 0xdb) || (0x152 < node)))))) &&
        (((g_track != 0x10) || (node < 0x118)) || (0x17c < node))) {
        return 0;
    }
    return 1;
}

/* at speed: special zone, sharp turn ahead, narrowing road or a lane-mask gap -> hazardous */
/* 0x41da90 */
int aitrack_road_ahead_hazardous(Car *car)
{
    int node = CI(car, 0xf8);
    int seg, n, dir, k, cur;
    CC_F32 float dot;

    if (0x418f0cb2 < CI(car, 0x824)) {
        if (aitrack_in_special_zone(car) != 0) {
            return 1;
        }
        seg = aitrack_lookahead_segment(car, 3.0f, 6, 0x15);
        dot = (float)vec3_dot(g_track_nodes[node].forward, g_track_nodes[seg].forward);
        if (dot < DAT_00591fc8) {
            return 1;
        }
        n = cc_fistp(CF(car, 0x824) * DAT_00591fd0 * DAT_00591fd8);
        if (n < 1) {
            n = 1;
        } else if (0x32 < n) {
            n = 0x32;
        }
        if (CF(car, 0x820) <= 0.0) {
            dir = -1;
        } else {
            dir = 1;
        }
        for (k = 0; k < n; k++) {
            cur = wrap_add(node, dir * k);
            if ((float)g_track_nodes[cur].right_lanes * g_track_nodes[cur].right_lane_width +
                    (float)g_track_nodes[cur].left_lanes * g_track_nodes[cur].left_lane_width <
                CF(car, 0x90) * DAT_00591fe0) {
                return 1;
            }
            if (g_track_nodes[cur].right_lanes + g_track_nodes[cur].left_lanes <
                g_track_nodes[node].left_lanes + g_track_nodes[node].right_lanes) {
                return 1;
            }
            if (aitrack_segment_lane_mask_has_gap(cur) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* progress value (+0x1f4 * 0x12 + 0xf4) against a threshold that depends on the car count */
/* 0x41dd20 */
int aitrack_check_progress_threshold(Car *car, int extra)
{
    int limit = 0x208;

    if (g_ai_racer_count < 5) {
        limit = 0x104;
    }
    if (g_ai_racer_count < 2) {
        limit = 0x41;
    }
    if (g_reverse_dir != 0) {
        limit = limit - 0x21;
    }
    if (limit + extra < CI(car, 500) * 0x12 + CI(car, 0xf4)) {
        return 0;
    }
    return 1;
}

/* OR of the lane-mask gap test over segments seg-2 .. seg+2 */
/* 0x41dda0 */
unsigned int aitrack_segment_area_has_lane_gap(int seg)
{
    int s;
    unsigned int a, b, c, d, e;

    s = seg - 2;
    if (seg - 2 < 0) {
        s = s + g_track_node_count;
    }
    a = aitrack_segment_lane_mask_has_gap(s);
    s = seg - 1;
    if (seg - 1 < 0) {
        s = s + g_track_node_count;
    }
    b = aitrack_segment_lane_mask_has_gap(s);
    c = aitrack_segment_lane_mask_has_gap(seg);
    s = seg + 1;
    if (g_track_node_count <= seg + 1) {
        s = s - g_track_node_count;
    }
    d = aitrack_segment_lane_mask_has_gap(s);
    s = seg + 2;
    if (g_track_node_count <= seg + 2) {
        s = s - g_track_node_count;
    }
    e = aitrack_segment_lane_mask_has_gap(s);
    return a | b | c | d | e;
}

/* is there a zero bit between the first and last set bit of the segment lane mask? */
/* 0x41de40 */
int aitrack_segment_lane_mask_has_gap(int seg)
{
    int i, first = -1, last = -1;

    for (i = 0; i < 0x20; i++) {
        if ((g_track_nodes[seg].lane_mask & (1 << (i & 0x1f))) != 0) {
            first = i;
            break;
        }
    }
    for (i = 0x1f; i >= 0; i--) {
        if ((g_track_nodes[seg].lane_mask & (1 << (i & 0x1f))) != 0) {
            last = i;
            break;
        }
    }
    for (i = first; i < last; i++) {
        if ((g_track_nodes[seg].lane_mask & (1 << (i & 0x1f))) == 0) {
            return 1;
        }
    }
    return 0;
}

/* 0x41df30 */
int aitrack_return_one(Car *car, Car *cop)
{
    (void)car;
    (void)cop;
    return 1;
}

/* 1 if the car lane and its neighbours are all outside 0..13 or the road lane range (unless +0x1f9 & 2) */
/* 0x41df60 */
int aitrack_car_lane_invalid(Car *car)
{
    int node = CI(car, 0xf8);
    int lane = CI(car, 0x5c4);
    int l;

    if ((CB(car, 0x1f9) & 2) == 0) {
        if ((lane < 0) || (0xd < lane)) {
            return 1;
        }
        if ((((lane < 6 - g_track_nodes[node].left_lanes) || (g_track_nodes[node].right_lanes + 7 < lane)) &&
             ((l = lane - 1, l < 6 - g_track_nodes[node].left_lanes) ||
              (((g_track_nodes[node].right_lanes + 7 < l) || (l < 0)) || (0xd < l))))) {
            if (((l = lane + 1, l < 6 - g_track_nodes[node].left_lanes) ||
                 (g_track_nodes[node].right_lanes + 7 < l)) ||
                ((l < 0) || (0xd < l))) {
                return 1;
            }
        }
    }
    return 0;
}

/* lateral offset of a lane (7 = center) on segment seg, clamped to the road edges minus margin */
/* 0x41e0d0 */
float aitrack_lane_to_lateral(int lane, int seg, float margin)
{
    CC_F32 float r, t;
    TrackNode *n = &g_track_nodes[seg];

    if ((6 - n->left_lanes == lane) || (n->right_lanes + 7 == lane)) {
        if (lane < 7) {
            t = (float)(-(6 - lane)) * n->left_lane_width;      /* the original stores the product to a float first */
            r = t - margin;
        } else {
            t = (float)(lane - 7) * n->right_lane_width;
            r = t + margin;
        }
    } else if (lane < 7) {
        t = (float)(-(6 - lane)) * n->left_lane_width;
        r = t - n->left_lane_width * DAT_00591fe4;
    } else {
        t = (float)(lane - 7) * n->right_lane_width;
        r = n->right_lane_width * DAT_00591fe4 + t;
    }
    if (n->right_edge - margin < r) {
        r = n->right_edge - margin;
    }
    if (r < margin - n->left_edge) {
        r = margin - n->left_edge;
    }
    return r;
}

/* point on segment seg + right * speed-file lateral */
/* 0x41e2a0 */
Vec3f aitrack_vec_to_speedfile_point(int seg, int arg)
{
    Vec3f v;

    (void)arg;
    TrackNode *n = &g_track_nodes[seg];
    CC_F32 float pos[3], right[3], off[3];
    CC_F32 double lat;

    pos[0] = n->pos[0];
    pos[1] = n->pos[1];
    pos[2] = n->pos[2];
    right[0] = n->right[0];
    right[1] = n->right[1];
    right[2] = n->right[2];
    lat = aitrack_get_speed_file_lateral(seg, 0);
    off[2] = (float)((double)right[2] * lat);
    off[1] = (float)((double)right[1] * lat);
    off[0] = (float)((double)right[0] * lat);
    v.x = pos[0] + off[0];
    v.z = pos[2] + off[2];
    v.y = pos[1] + off[1];
    return v;
}

/* world position of a lane on segment seg */
/* 0x41e3c0 */
Vec3f aitrack_get_lane_world_pos(int seg, int lane)
{
    Vec3f v;
    TrackNode *n;
    CC_F32 float lat;
    CC_F32 float off[3];

    lat = aitrack_lane_to_lateral(lane, seg, 0.0f);
    n = &g_track_nodes[seg];
    off[2] = (float)((double)n->right[2] * lat);
    off[1] = (float)((double)n->right[1] * lat);
    off[0] = (float)((double)n->right[0] * lat);
    v.x = n->pos[0] + off[0];
    v.z = n->pos[2] + off[2];
    v.y = n->pos[1] + off[1];
    return v;
}

/* lane of a world position on segment seg (project on the right vector, then lane_from_lateral) */
/* 0x41e4e0 */
int aitrack_lane_from_world_pos(float *pos, int seg)
{
    float node_pos[3];
    float right[3];
    float rel[3];
    CC_F32 float d;

    node_pos[0] = g_track_nodes[seg].pos[0];
    node_pos[1] = g_track_nodes[seg].pos[1];
    node_pos[2] = g_track_nodes[seg].pos[2];
    right[0] = g_track_nodes[seg].right[0];
    right[1] = g_track_nodes[seg].right[1];
    right[2] = g_track_nodes[seg].right[2];
    vec3_array_sub(1, pos, node_pos, rel);
    d = (float)vec3_dot(right, rel);
    return aitrack_lane_from_lateral(seg, d);
}

/* heading (math_atan2 of the x/z difference) from node a to node b; unused in the game */
/* 0x41e570 */
float aitrack_index_to_float(int a, int b)
{
    CC_F32 float dx, dz;

    dx = g_track_nodes[b].pos[0] - g_track_nodes[a].pos[0];
    dz = g_track_nodes[b].pos[2] - g_track_nodes[a].pos[2];
    return (float)math_atan2(dx, dz);
}

/* 0x41e610 */
int aitrack_get_start_segment(void)
{
    return g_aicar_start_segment;
}

/* are the two cars closer than 150 (scaled by the option flags)? */
/* 0x41e620 */
int aitrack_cars_within_range(Car *car_a, Car *car_b)
{
    CC_F32 float limit = 150.0f;
    CC_F32 float dist;

    if (CI(car_a, 0x5f4) == 0) {
        if (g_opt_dir != 0) {
            limit = (float)(DAT_00591fe8 * 150.0);
        }
        if (g_opt_mir != 0) {
            limit = limit * DAT_00591ff0;
        }
    }
    dist = vmath_vec3_distance((float *)((char *)car_a + 8), (float *)((char *)car_b + 8));
    return (unsigned int)(dist < limit);
}

/* 0x41e6b0 */
int aitrack_segment_is_clear(int seg)
{
    int r = 1;

    if ((aitrack_segment_area_has_lane_gap(seg) != 0) || ((g_aicar_section_table[seg * 4 + 1] & 2) != 0)) {
        r = 0;
    }
    return r;
}
