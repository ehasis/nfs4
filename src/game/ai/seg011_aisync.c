/* seg011: aisync_*: AI speed/pose synchronisation of network-synced cars (state machine, speed targets, snap/blend to remote pose). */
#include "nfs4.h"
#include <string.h>



#define BITS(f) (*(int *)&(f))
#define FLIP_SIGN(f) (*(unsigned char *)((char *)&(f) + 3) ^= 0x80)

/* clamp the target speed like the original: integer compare of the float bit pattern */
#define CLAMP_BITS(car, lim, out) do { \
        if (BITS((car)->target_speed) <= (lim)) (out) = (car)->target_speed; \
        else { int _c = (lim); (out) = *(float *)&_c; } } while (0)

/* 0x4168c0 */
void aisync_init_stub(void)
{
    aisync_noop_a();
}

/* 0x4168d0 */
void aisync_noop_a(void)
{
}

/* target speed from the speed file scaled by the lag; stops the car after the last lap */
/* 0x4168e0 */
void aisync_apply_synced_speed_a(Car *car)
{
    int lag = car->sync.seg_lag;
    CC_F32 float v;

    if (car->lap - car->start_lap < g_lap_count) {
        if (car->race_state == 3 && car->sync.seg_lag != 0)
            car->sync_hold = 0;
    } else {
        car->brake = 0xff;
        car->target_speed = 0.0f;
        if (car->sync.seg_lag == 0)
            aisync_blend_pose_to_synced(car);
        if (car->race_state == 3)
            car->sync_hold = 1;
    }
    if (lag > 100) lag = 100;
    if (lag < -99) lag = -100;
    car->target_speed = aitrack_get_speed_file_speed(car->track_pos.node, 1);
    if (lag <= 0) lag = -lag;
    car->target_speed = ((float)lag * g_k_scale_a1 * g_k_scale_a2 + 1.0) * car->target_speed;
    if (car->flags & 0x80) { CLAMP_BITS(car, 0x41d6930c, v); }
    else { CLAMP_BITS(car, 0x428f0cb3, v); }
    car->target_speed = v;
    car->recovery_active = 0;
    if (car->gear < 2) car->gear = 2;
    if ((float)car->sync.seg_lag > g_k_lag_a) car->ai_flags |= 0x200;
    else car->ai_flags &= ~0x200u;
    if (g_reverse_dir != 0) FLIP_SIGN(car->target_speed);
    if (car->ai_flags & 0x200) FLIP_SIGN(car->target_speed);
}

/* 0x416b30 */
void aisync_apply_synced_speed_b(Car *car)
{
    int lag = car->sync.seg_lag, alag;
    CC_F32 float v;

    if (car->lap - car->start_lap < g_lap_count) {
        if (car->race_state == 3 && car->sync.seg_lag != 0)
            car->sync_hold = 0;
        car->target_speed = aitrack_get_speed_file_speed(car->track_pos.node, 1);
        alag = lag;
        if (lag <= 0) alag = -lag;
        if (alag < 3)
            car->target_speed = car->sync.speed;
        if (lag < 6) {
            car->target_speed = ((float)(-lag) * g_k_scale_b1 * g_k_scale_b2 + 1.0) * car->target_speed;
        } else {
            car->target_speed = 0.0f;
            if (car->speed <= 0.0f) v = -car->speed; else v = car->speed;
            if (v < g_k_stop_b2) {
                car->vel[0] = 0.0f; car->vel[1] = 0.0f; car->vel[2] = 0.0f;
                car->sync.speed = 0.0f;
            }
        }
        if (car->flags & 0x80) { CLAMP_BITS(car, 0x41d6930c, v); }
        else { CLAMP_BITS(car, 0x428f0cb3, v); }
        car->target_speed = v;
        car->recovery_active = 0;
        if (car->gear < 2) car->gear = 2;
        car->ai_flags &= ~0x200u;
        if (g_reverse_dir != 0) FLIP_SIGN(car->target_speed);
        if (car->ai_flags & 0x200) FLIP_SIGN(car->target_speed);
    } else {
        if (car->sync.seg_lag == 0 && car->sync.sync_counter < 0x101)
            aisync_blend_pose_to_synced(car);
        car->brake = 0xff;
        car->target_speed = 0.0f;
        if (car->speed <= 0.0f) v = -car->speed; else v = car->speed;
        if (v < g_k_stop_b) {
            car->vel[0] = 0.0f; car->vel[1] = 0.0f; car->vel[2] = 0.0f;
            car->sync.speed = 0.0f;
        }
        if (car->race_state == 3)
            car->sync_hold = 1;
    }
}

/* 0x416e00 */
void aisync_apply_synced_speed_c(Car *car)
{
    CC_F32 float v;

    if (car->lap - car->start_lap < g_lap_count) {
        if (car->race_state == 3 && car->sync.seg_lag != 0)
            car->sync_hold = 0;
        car->target_speed = aitrack_get_speed_file_speed(car->track_pos.node, 1);
        if (car->flags & 0x80) {
            CLAMP_BITS(car, 0x41d6930c, v);
            car->target_speed = v;
        }
        car->recovery_active = 0;
        car->ai_flags &= ~0x200u;
        if (car->gear < 2) car->gear = 2;
        if (g_reverse_dir != 0) FLIP_SIGN(car->target_speed);
        if (car->speed < 0.0f) FLIP_SIGN(car->target_speed);
        car->ai_flags &= ~0x4000u;
        car->ahead_node = 0;
    } else {
        if (car->sync.seg_lag == 0 && car->sync.sync_counter < 0x101)
            aisync_blend_pose_to_synced(car);
        car->brake = 0xff;
        car->target_speed = 0.0f;
        if (car->speed <= 0.0f) v = -car->speed; else v = car->speed;
        if (v < g_k_stop_c) {
            car->vel[0] = 0.0f; car->vel[1] = 0.0f; car->vel[2] = 0.0f;
            car->sync.speed = 0.0f;
        }
        if (car->race_state == 3)
            car->sync_hold = 1;
    }
}

/* copies the direction bit and sets target speed from the synced speed; sets recovery_active */
/* 0x416fe0 */
void aisync_apply_synced_dir_and_speed(Car *car)
{
    CC_F32 float a;

    if (car->sync.remote_flags & 2) car->ai_flags |= 0x200;
    else car->ai_flags &= ~0x200u;
    if (car->sync.speed <= 0.0f) a = -car->sync.speed; else a = car->sync.speed;
    if (a < g_k_small) {
        BITS(car->target_speed) = 0x400f0cb3;
        if ((car->ai_flags & 0x200) ^ g_reverse_dir)
            FLIP_SIGN(car->target_speed);
        if (car->sync.seg_lag > 0 && (car->ai_flags & 0x200))
            car->recovery_active = 1;
        else
            car->recovery_active = 0;
    } else {
        car->target_speed = car->sync.speed;
        if ((((car->ai_flags & 0x200) == 0) ^ g_reverse_dir) == 0 || !(0.0f < car->target_speed))
            car->recovery_active = 1;
        else
            car->recovery_active = 0;
    }
}

/* snap pos/orientation/velocity to the remote state, or resync by segment when lag is large */
/* 0x417100 */
void aisync_snap_to_synced_state(Car *car)
{
    int lag;

    if (g_net_sync_on == 0) return;
    lag = car->sync.seg_lag;
    if (lag <= 0) lag = -lag;
    if (lag < 100) {
        car->pos[0] = car->sync.pos[0];
        car->pos[1] = car->sync.pos[1];
        car->pos[2] = car->sync.pos[2];
        memcpy(car->orient, car->sync.orient, 9 * sizeof(float));
        carupd_reset_car_state(car);
        car->vel[0] = car->sync.vel[0];
        car->vel[1] = car->sync.vel[1];
        car->vel[2] = car->sync.vel[2];
        car->target_speed = car->sync.speed;
        car->unk_1cc = 0x100;
        car->unk_1d0 = 0x100;
        car->respawn_lock = 0x100;
        if (car->sync.remote_flags & 2) car->ai_flags |= 0x200;
        else car->ai_flags &= ~0x200u;
        car->sync.seg_lag = 0;
    } else {
        aisync_resync_segment_from_lag(car);
    }
}

/* wraps the lag by the track length, moves the car back by lag segments and sets its velocity along the road */
/* 0x417260 */
void aisync_resync_segment_from_lag(Car *car)
{
    int dir, lag, node, neg, seg, prod, n;
    CC_F32 float height, speed;
    TrackNode *nodes;

    dir = (g_reverse_dir == 0) ? 1 : -1;
    if (g_net_sync_on == 0) return;
    lag = car->sync.seg_lag;
    if (lag <= 0) lag = -lag;
    if (lag >= 100) {
        while (car->sync.seg_lag > g_track_node_count / 2)
            car->sync.seg_lag -= (short)g_track_node_count;
        while (car->sync.seg_lag < -g_track_node_count / 2)
            car->sync.seg_lag += (short)g_track_node_count;
        lag = car->sync.seg_lag;
        if (lag > -100 && lag > 100) {
            lag = 100;
        } else {
            lag = car->sync.seg_lag;
            if (lag <= -100) lag = -100;
        }
        car->sync.seg_lag = (short)lag;
    }
    node = car->track_pos.node;
    neg = -car->sync.seg_lag;
    prod = dir * neg;
    seg = prod + node;
    if (prod < 0) {
        if (seg < 0) seg += g_track_node_count;
    } else if (seg >= g_track_node_count) {
        seg -= g_track_node_count;
    }
    if (seg > car->track_pos.node) {
        if (car->track_pos.node <= 0x96 && seg > 500)
            return;
    } else if (car->track_pos.node > 500 && seg <= 0x96) {
        return;
    }
    carupd_find_free_spot(car, seg);
    height = g_spot_height;
    if (bworldsm_node_side_test_obj(car->pos, car->track_pos.node, &car->track_pos) != 0)
        height = height * g_k_height;
    car->pos[1] = car->pos[1] + height;
    if (car->race_state == 3) {
        car->vel[0] = 0.0f; car->vel[1] = 0.0f; car->vel[2] = 0.0f;
    } else {
        if (car->sync.seg_lag > 0 && car->car_id < g_ai_car_limit) {
            speed = car->sync.speed;
        } else {
            speed = aitrack_get_speed_file_speed(car->track_pos.node, 1);
            if (dir == -1) speed = -speed;
        }
        nodes = g_track_nodes;
        n = car->track_pos.node;
        car->vel[0] = nodes[n].forward[0] * speed;
        car->vel[1] = nodes[car->track_pos.node].forward[1] * speed;
        car->vel[2] = nodes[car->track_pos.node].forward[2] * speed;
    }
    carupd_reset_car_state(car);
    car->unk_1cc = 0x100;
    car->unk_1d0 = 0x100;
    car->respawn_lock = 0x100;
    car->ai_flags &= ~0x200u;
    car->sync.seg_lag = 0;
}

/* 1 if the synced car is (nearly) stopped and in sync, or has finished */
/* 0x417570 */
int aisync_sync_is_stopped(Car *car)
{
    CC_F32 float a;
    int lag;

    if (car->sync.speed <= 0.0f) a = -car->sync.speed; else a = car->sync.speed;
    if (a < g_k_stopped) {
        lag = car->sync.seg_lag;
        if (lag <= 0) lag = -lag;
        if (lag < 2) return 1;
    }
    if (car->race_state == 3) return 1;
    return 0;
}

/* true after 8 ticks without progress */
/* 0x4175f0 */
int aisync_sync_stuck_timer_expired(Car *car)
{
    int d, lag;
    CC_F32 float a;

    d = car->stuck_node - car->node;
    if (d <= 0) d = -d;
    if (d < 2) {
        lag = car->sync.seg_lag;
        if (lag <= 0) lag = -lag;
        if (lag > 2) {
            if (car->speed <= 0.0f) a = -car->speed; else a = car->speed;
            if (a < g_k_stuck) goto done;
        }
    }
    car->stuck_time = g_frame_tick;
    car->stuck_node = car->node;
done:
    return car->stuck_time + 8 < g_frame_tick;
}

/* sync state machine (states 1..6) driven by the sync counter and the lag */
/* 0x4176e0 */
void aisync_step_sync_state_machine(Car *car)
{
    int lag, cnt;
    CC_F32 float a;
    unsigned int st;

    lag = car->sync.seg_lag; if (lag <= 0) lag = -lag;
    cnt = car->sync.sync_counter;
    switch (car->sync.sync_state) {
    case 1:
        if (cnt < 0x101) {
            if (cnt < 0x21) {
                if (aisync_sync_stuck_timer_expired(car) == 0) {
                    lag = car->sync.seg_lag; if (lag <= 0) lag = -lag;
                    if (lag < 6) car->sync.sync_state = 2;
                } else {
                    car->sync.sync_state = 3;
                }
            } else {
                car->sync.sync_state = 4;
            }
        } else {
            car->sync.sync_state = 5;
        }
        break;
    case 2:
        if (cnt < 0x101) {
            if (cnt < 0x21) {
                if (lag < 6) {
                    if (aisync_sync_is_stopped(car) != 0) car->sync.sync_state = 6;
                } else {
                    car->sync.sync_state = 1;
                }
            } else {
                car->sync.sync_state = 4;
            }
        } else {
            car->sync.sync_state = 5;
        }
        break;
    case 3:
        car->sync.sync_state = 1;
        break;
    case 4:
        if (cnt < 0x101) {
            if (cnt < 0x20) {
                car->sync.sync_state = 1;
            } else if (aisync_sync_is_stopped(car) != 0) {
                car->sync.sync_state = 6;
            }
        } else {
            car->sync.sync_state = 5;
        }
        break;
    case 5:
        if (cnt < 0x20) {
            if (cnt < 0x21) {
                if (lag < 6) {
                    if (aisync_sync_is_stopped(car) == 0) car->sync.sync_state = 2;
                    else car->sync.sync_state = 6;
                } else {
                    car->sync.sync_state = 1;
                }
            } else {
                car->sync.sync_state = 4;
            }
        }
        break;
    case 6:
        if (cnt > 0x100) {
            car->sync.sync_state = 5;
            break;
        }
        if (lag > 5) {
            car->sync.sync_state = 1;
            break;
        }
        if (car->sync.speed <= 0.0f) a = -car->sync.speed; else a = car->sync.speed;
        if (a <= g_k_state6) break;
        car->sync.sync_state = 2;
        break;
    default:
        car->sync.sync_state = 2;
        break;
    }
    st = car->sync.sync_state;
    if (g_prev_sync_state != (int)st && st != 0 && (st < 2 || st == 5)) {
        car->stuck_time = g_frame_tick;
        g_prev_sync_state = car->sync.sync_state;
        return;
    }
    g_prev_sync_state = car->sync.sync_state;
}

/* 0x417a10 */
void aisync_update_synced_car_a(Car *car)
{
    int lag;

    if (car->sync.last_stamp != car->sync.remote_stamp) {
        if ((car->sync.remote_flags & 0x800) && car->respawn_lock == 0) {
            aisync_snap_to_synced_state(car);
            return;
        }
        car->sync.last_stamp = car->sync.remote_stamp;
    }
    lag = car->sync.seg_lag;
    if (lag <= 0) lag = -lag;
    if (lag > 0x3c)
        aisync_snap_to_synced_state(car);
    aitrack_begin_lane_scan(car);
    aisync_apply_synced_speed_a(car);
    airace_penalize_lanes_closing_speed(car);
    airace_score_lanes_cars_ahead(car);
    airace_scan_segments_ahead(car);
    aitrack_evaluate_lanes(car);
    airace_clear_lane_counters(car);
    airace_pick_waypoint_slow_car_ahead(car);
    aitrack_choose_lane_and_offset(car);
}

/* 0x417ae0 */
void aisync_update_synced_car_b(Car *car)
{

    car->cop_ai_state = 1;
    aitrack_begin_lane_scan(car);
    aisync_apply_synced_speed_c(car);
    airace_penalize_lanes_closing_speed(car);
    airace_score_lanes_cars_ahead(car);
    airace_scan_segments_ahead(car);
    aitrack_evaluate_lanes(car);
    airace_clear_lane_counters(car);
    airace_pick_waypoint_slow_car_ahead(car);
    aitrack_choose_lane_and_offset(car);
}

/* 0x417b50 */
void aisync_update_synced_car_c(Car *car)
{

    car->cop_ai_state = 1;
    aitrack_begin_lane_scan(car);
    aisync_apply_synced_speed_b(car);
    airace_penalize_lanes_closing_speed(car);
    airace_score_lanes_cars_ahead(car);
    airace_scan_segments_ahead(car);
    aitrack_evaluate_lanes(car);
    airace_clear_lane_counters(car);
    airace_pick_waypoint_slow_car_ahead(car);
    aitrack_choose_lane_and_offset(car);
}

/* decode the packed remote input bits (slip, gear, brake) and derive the rpm */
/* 0x417bc0 */
void aisync_update_synced_car_inputs(Car *car)
{
    CC_F32 float dot, redline, minrpm, rpm;
    unsigned short f;

    aitrack_begin_lane_scan(car);
    aisync_apply_synced_dir_and_speed(car);
    f = car->sync.remote_flags;
    BITS(car->slip_front) = ((f & 0x3f) >> 5) ? 0x41200000 : 0;
    BITS(car->slip_rear) = ((f & 0x7f) >> 6) ? 0x41200000 : 0;
    car->gear = (unsigned char)((unsigned short)(f << 5) >> 12);
    car->brake = (f & 0x10) ? 0xff : 0;
    dot = vec3_dot(car->vel, (float *)((char *)car + 0x160));
    redline = (float)car->perf->engine_redline_rpm;
    minrpm = (float)car->perf->engine_min_rpm;
    if (dot * car->gear_inv_ratio[car->gear] * redline > minrpm)
        rpm = dot * car->gear_inv_ratio[car->gear] * redline;
    else
        rpm = minrpm;
    car->rpm = cc_ftoi(rpm);
    if (car->sync.last_stamp != car->sync.remote_stamp) {
        if ((car->sync.remote_flags & 0x800) && car->respawn_lock == 0)
            aisync_snap_to_synced_state(car);
        else
            car->sync.last_stamp = car->sync.remote_stamp;
    }
}

/* 0x417d60 */
void aisync_update_synced_car_reset(Car *car)
{
    aitrack_begin_lane_scan(car);
    if (car->race_state == 3) {
        aisync_snap_to_synced_state(car);
        car->sync.sync_state = 6;
        return;
    }
    carupd_respawn_car_offset(car, 6);
    car->sync.sync_state = 1;
}

/* zero the velocity and move the pose towards the remote pose (at most 0.25 per axis, slerp 0.08) */
/* 0x417dc0 */
void aisync_blend_pose_to_synced(Car *car)
{
    unsigned short f;
    CC_F32 float d;
    int i;

    car->vel[0] = 0.0f; car->vel[1] = 0.0f; car->vel[2] = 0.0f;
    car->sync.speed = 0.0f;
    f = car->sync.remote_flags;
    car->gear = (unsigned char)((unsigned short)(f << 5) >> 12);
    car->brake = (f & 0x10) ? 0xff : 0;
    BITS(car->slip_front) = ((f & 0x3f) >> 5) ? 0x41000000 : 0;
    BITS(car->slip_rear) = ((f & 0x7f) >> 6) ? 0x41000000 : 0;
    for (i = 0; i < 3; i++) {
        d = car->sync.pos[i] - car->pos[i];
        if (d <= 0.0f) {
            if (d <= g_k_step) d = -0.25f;
        } else if (BITS(d) > 0x3e800000) {
            d = 0.25f;
        }
        car->pos[i] = car->pos[i] + d;
    }
    mat3_slerp(car->orient, car->sync.orient, 0.08f, car->orient);
}

/* 0x418020 */
void aisync_update_synced_car(Car *car)
{

    car->slip_front = 0.0f;
    car->slip_rear = 0.0f;
    memset(((char *)&DAT_005cb414), 0, 0x14);
    *(unsigned short *)&car->ai_flags &= 0xdf7f;
    car->ahead_node = 0;
    netsync_apply_remote_state_to_car(car);
    if (g_net_sync_on != 0 && car->sync.remote_stamp != 0) {
        aisync_step_sync_state_machine(car);
        switch (car->sync.sync_state) {
        default: aisync_update_synced_car_a(car); break;
        case 2: aisync_update_synced_car_inputs(car); break;
        case 3: aisync_update_synced_car_reset(car); break;
        case 4: aisync_update_synced_car_c(car); break;
        case 5: aisync_update_synced_car_b(car); break;
        case 6: aisync_blend_pose_to_synced(car); break;
        }
    }
}
