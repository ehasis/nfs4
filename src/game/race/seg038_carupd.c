/* seg038: per-frame car update (carupd_*): lane/respawn handling, stuck timer, surface wear and
   damage, tire sound/skid/particle effects, body lean, race progress (lap/segment/rank), aux
   light transforms, car list sort and reinit.
   Float notes (from the original asm): every float variable is rounded to 32 bits when stored,
   expression temporaries stay in x87 registers; the clamp macros mirror the original fcom/jae
   sequences (a NaN falls on the lower bound). */
#include "nfs4.h"
#include <stdlib.h>
#include <math.h>

/* Mrc position tables are float[n][3] (the generated type declares them transposed) */
#define MRC_DUMMY_POS(m, i) ((float *)((char *)(m) + 0x5c + (i) * 12))
#define MRC_PART_POS(m, i) ((float *)((char *)(m) + 0x120 + (i) * 12))
/* integer view of a float (the original compares floats as ints in many places) */
#define IB(x) (*(int *)&(x))
/* float constants of the .rdata pool (0x593xxx) */
#define PF(p, off) (*(float *)((char *)(p) + (off)))
#define PI(p, off) (*(int *)((char *)(p) + (off)))
#define PB(p, off) (*(unsigned char *)((char *)(p) + (off)))

#define REC_TABLE_BASE ((char *)&g_dyn_bodies)                    /* records of stride 0x224: +0xf8 node, +0x1a0 lateral */
#define SURF_TABLE(w, s, off) (*(int *)((char *)&DAT_005bfe00 + (w) * 0x360 + (s) * 0x24 + (off)))
#define SURF_TABLE_F(w, s, off) (*(float *)((char *)&DAT_005bfe00 + (w) * 0x360 + (s) * 0x24 + (off)))
#define SURF_TABLE_B(w, s, off) (*(unsigned char *)((char *)&DAT_005bfe00 + (w) * 0x360 + (s) * 0x24 + (off)))

/* world position of a car-local vector (rotated by the orientation + car position) */
#define CAR_LOCAL_TO_WORLD(c, v, out) do { \
        (out)[0] = (v)[0] * (c)->orient[0] + (v)[1] * (c)->orient[3] + (v)[2] * (c)->orient[6] + (c)->pos[0]; \
        (out)[1] = (v)[0] * (c)->orient[1] + (v)[1] * (c)->orient[4] + (v)[2] * (c)->orient[7] + (c)->pos[1]; \
        (out)[2] = (v)[0] * (c)->orient[2] + (v)[1] * (c)->orient[5] + (v)[2] * (c)->orient[8] + (c)->pos[2]; \
    } while (0)

/* transform of a car-local row-vector matrix product: out[i] = v[0]*T[i] + v[1]*T[3+i] + v[2]*T[6+i] */
#define MAT_TRANSFORM3(out, v, T) do { \
        (out)[0] = (v)[0] * (T)[0] + (v)[1] * (T)[3] + (v)[2] * (T)[6]; \
        (out)[1] = (v)[0] * (T)[1] + (v)[1] * (T)[4] + (v)[2] * (T)[7]; \
        (out)[2] = (v)[0] * (T)[2] + (v)[1] * (T)[5] + (v)[2] * (T)[8]; \
    } while (0)

/* calls the input/ai callback stored at car+0x588 with the car in EAX */
/* 0x448520 */
void carupd_call_input_callback(Car *car)
{
    ((void (*)(Car *))car->callbacks[2])(car);
}

/* appends a 0x18-byte effect record to car->effect_events (max 8); level clamped to 0..1, scaled by 65536 */
/* 0x448540 */
void carupd_queue_effect_event(Car *car, int type, int a, int b, int c, float level, int d)
{
    Car *cr = car;
    CarEffectEvent *ev;

    if (cr->effect_event_count < 8) {
        if (!(level >= 0.0f))
            level = 0.0f;
        else if (level > DAT_00593115)
            level = DAT_00593115;
        ev = &cr->effect_events[cr->effect_event_count];
        ev->type = type;
        ev->a = a;
        ev->b = b;
        ev->c = c;
        ev->value_scaled = cc_fistp(level * DAT_00593119);
        ev->d = d;
        cr->effect_event_count++;
    }
}

/* resets the dynamic state of a car (velocities, lane, impact data, timers) and recomputes lap/progress */
/* 0x448680 */
void carupd_reset_car_state(Car *car)
{
    car->ang_vel[0] = 0.0f;
    car->ang_vel[1] = 0.0f;
    car->ang_vel[2] = 0.0f;
    car->local_ang_vel[0] = 0.0f;
    car->local_ang_vel[1] = 0.0f;
    car->local_ang_vel[2] = 0.0f;
    car->local_force[0] = 0.0f;
    car->local_force[1] = 0.0f;
    car->local_force[2] = 0.0f;
    car->respawn_lock = 0;
    car->lane_center = aitrack_lane_from_lateral(car->track_pos.node, car->lateral_offset);
    memclear((char *)car + 0x1a8, 0x2c); PCLEARED_RANGE(Car, car, 0x1a8, 0x2c);   /* from the pointer impact_other: by the i686 offset, its member is in the block on x86-64 (R09b T11) */
    car->airborne_count = 1;
    car->impact_strength = 0.0f;
    car->impact_normal[0] = g_zero_vec;
    car->impact_normal[1] = DAT_005c3a34;
    car->impact_normal[2] = DAT_005c3a38;
    car->impact_other = 0;
    car->unk_1cc = DAT_00676128;
    car->unk_1d0 = DAT_00676128;
    car->just_left_ground = 0;
    ((unsigned char *)&car->ai_flags)[1] &= 0xfe;
    car->flat_tire_mask = 0;
    car->tire_event_counter = 0;
    car->crash_timer = 0;
    car->shake_timer_b = 0;
    car->body_pitch_96c = 0.0f;
    car->unk_970 = 0.0f;
    car->body_pitch = 0.0f;
    car->body_roll = 0.0f;
    car->body_pitch_vel = 0.0f;
    car->body_roll_vel = 0.0f;
    car->shake_timer_a = 0;
    memclear(car->unk_9a4, 0x10);
    cardyn_reset_drivetrain_state(car);
    airace_arm_pursuit_if_near(car);
    carupd_update_lap_count(car);
    carupd_calc_race_progress(car);
}

/* 0 if another car/record is in this segment (+-1) in a nearby lane, or the spot (segment, lateral,
   forward offset) is off-road; 1 if the spot is free. Returns 0 early when the lane has no blocked mask. */
/* 0x448870 */
unsigned int carupd_find_blocking_car(Car *car, unsigned int segment, float lateral, float unused, float fwd)
{
    int lane, i, ln, node, cnt;
    unsigned int mask;
    Car *o;
    float right[3], fwdv[3], pos[3], at[3];
    PVAR(TrackPos) tp;                  /* the room of its block on x86-64 (spec R09b) */
    unsigned char b;

    (void)unused;
    lane = aitrack_lane_from_lateral(segment, lateral);
    mask = aitrack_lane_blocked_mask(segment, lane);
    if (mask == 0)
        return 0;
    for (i = 0; i < g_all_car_count; i++) {
        o = g_car_ptrs_all[i];
        node = o->track_pos.node;
        ln = o->lane_center;
        if (o == car || o->active == 0)
            continue;
        if (ln == lane || ln - 1 == lane || ln + 1 == lane) {
            if (segment == (unsigned int)node)
                return 0;
            cnt = node - 1;
            if (cnt < 0)
                cnt += g_track_node_count;
            if ((unsigned int)cnt == segment)
                return 0;
            cnt = node + 1;
            if (cnt >= g_track_node_count)
                cnt -= g_track_node_count;
            if ((unsigned int)cnt == segment)
                return 0;
        }
    }
    for (i = 0; i < g_dyn_count; i++) {
        char *rec = (char *)(REC_TABLE_BASE) + i * 0x224;
        node = *(int *)(rec + 0xf8);
        ln = aitrack_lane_from_lateral(node, *(float *)(rec + 0x1a0));
        if (ln == lane || ln - 1 == lane || ln + 1 == lane) {
            if (segment == (unsigned int)node)
                return 0;
            cnt = node - 1;
            if (cnt < 0)
                cnt += g_track_node_count;
            if ((unsigned int)cnt == segment)
                return 0;
            cnt = node + 1;
            if (cnt >= g_track_node_count)
                cnt -= g_track_node_count;
            if ((unsigned int)cnt == segment)
                return 0;
        }
    }
    memcpy(pos, g_track_nodes[segment].pos, 12);
    memcpy(right, g_track_nodes[segment].right, 12);
    memcpy(fwdv, g_track_nodes[segment].forward, 12);
    right[0] = right[0] * lateral;
    right[1] = right[1] * lateral;
    right[2] = right[2] * lateral;
    fwdv[0] = fwdv[0] * fwd;
    fwdv[1] = fwdv[1] * fwd;
    fwdv[2] = fwdv[2] * fwd;
    at[0] = right[0] + fwdv[0] + pos[0];
    at[1] = right[1] + fwdv[1] + pos[1];
    at[2] = right[2] + fwdv[2] + pos[2];
    bworldsm_init_pos_and_height((TrackPos *)&tp, at, segment);
    if (PFIELD(TrackPos, &tp, quad_ptr) == NULL)
        return 0;
    b = PFIELD(TrackPos, &tp, cell_ptr)[8];
    if ((b & 0x40) || (b & 0x80) || (b & 0x1f) == 0 || (b & 0x1f) == 0xe || !(tp.quad_param_1 >= DAT_0059311d))
        return 0;
    return 1;
}

/* searches up to 5 segments along the road for a free spot (lane positions outwards from the centre)
   and places the car there; falls back to the speed-file lateral at the original segment */
/* 0x448c20 */
void carupd_find_free_spot(Car *car, unsigned int segment)
{
    float off[3];
    int tries = 5;
    int flip = g_reverse_dir;
    unsigned int seg = segment;
    int left, right, i, bound;
    CC_F32 float lw, rw;

    memcpy(off, &DAT_00676148, 12);
    if (g_trackmode == 2 && rs_car_skip == car->setup->car_index)
        flip = g_reverse_dir ^ (car->lane_flag_554 == 0);
    while (--tries != -1) {
        left = g_track_nodes[seg].left_lanes;
        right = g_track_nodes[seg].right_lanes;
        lw = g_track_nodes[seg].left_lane_width;
        rw = g_track_nodes[seg].right_lane_width;
        i = 0;
        for (;;) {
            bound = left > right ? left : right;
            if (bound <= i)
                break;
            if (i <= right) {
                off[0] = (float)i * rw + rw * DAT_00593125;
                if (carupd_find_blocking_car(car, seg, off[0], off[1], off[2])) {
                    rbody_place_on_track_node(car, seg, off, flip);
                    return;
                }
            }
            if (i <= left) {
                off[0] = -(float)i * lw - lw * DAT_00593125;
                if (carupd_find_blocking_car(car, seg, off[0], off[1], off[2])) {
                    rbody_place_on_track_node(car, seg, off, flip);
                    return;
                }
            }
            i++;
        }
        if (g_reverse_dir != 0) {
            seg = seg - 1;
            if ((int)seg < 0)
                seg += g_track_node_count;
        } else {
            seg = seg + 1;
            if ((int)seg >= g_track_node_count)
                seg -= g_track_node_count;
        }
        off[0] = 0.0f;
        off[1] = 0.0f;
        off[2] = 0.0f;
    }
    off[0] = aitrack_get_speed_file_lateral(segment, 0);
    off[1] = 0.0f;
    off[2] = 0.0f;
    rbody_place_on_track_node(car, segment, off, flip);
}

/* respawns the car on a free spot of the road when it is flipped/off-road/airborne; always bumps
   the respawn counter */
/* 0x448e60 */
void carupd_respawn_car(Car *car)
{
    CC_F32 float lift;

    car->respawn_count++;
    car->crash_timer = 0;
    if (IB(car->up[1]) <= 0x3f400000 || IB(car->ang_vel[0]) >= 0x3f800000 || IB(car->ang_vel[2]) >= 0x3f800000 ||
        car->surface_type == 0xe || car->surface_type == 0 || (unsigned short)car->airborne_count > 5 ||
        IB(car->lowest_point_height) >= 0x3f19999a) {
        carupd_find_free_spot(car, car->track_pos.node);
        lift = g_spot_height;
        if (bworldsm_node_side_test_obj(car->pos, car->track_pos.node, &car->track_pos) != 0)
            lift = lift * DAT_0059312d;
        car->pos[1] = car->pos[1] + lift;
        car->vel[0] = 0.0f;
        car->vel[1] = 0.0f;
        car->vel[2] = 0.0f;
        carupd_reset_car_state(car);
        car->unk_1cc = 0x40;
        car->unk_1d0 = 0x40;
    } else {
        car->crash_timer = 0;
    }
}

/* moves the car segment_offset segments along the road (direction by the track-reverse flag),
   finds a free spot and resets its state; sets the 0x20 respawn lock */
/* 0x448fc0 */
void carupd_respawn_car_offset(Car *car, int segment_offset)
{
    int dir, step, node, seg;
    CC_F32 float lift;

    dir = g_reverse_dir == 0 ? 1 : -1;
    if (car->respawn_lock == 0 && car->sync_hold == 0 && g_net_sync_on != 0) {
        if (g_trackmode == 3) {
            if ((car->flags & 0x20) && car->target != NULL && (car->target->flags & 1) &&
                copbeh_group_state_is_2(car->target) != 0)
                return;
            if ((car->flags & 1) && copbeh_group_state_is_2(car) != 0)
                return;
        }
        node = car->track_pos.node;
        step = segment_offset * dir;
        seg = step + node;
        if (step < 0) {
            if (seg < 0)
                seg += g_track_node_count;
        } else if (seg >= g_track_node_count) {
            seg -= g_track_node_count;
        }
        carupd_find_free_spot(car, seg);
        lift = g_spot_height;
        if (bworldsm_node_side_test_obj(car->pos, car->track_pos.node, &car->track_pos) != 0)
            lift = lift * DAT_00593131;
        car->pos[1] = car->pos[1] + lift;
        car->vel[0] = 0.0f;
        car->vel[1] = 0.0f;
        car->vel[2] = 0.0f;
        carupd_reset_car_state(car);
        car->unk_1cc = 0x40;
        car->unk_1d0 = 0x40;
        car->respawn_lock = 0x20;
    }
}

/* counts the stuck timer down while the car is slow/flipped/off-road and respawns it at 0 */
/* 0x449160 */
void carupd_update_stuck_timer(Car *car)
{
    int surf;
    CC_F32 float k;

    if (car->stuck_timer > 0) {
        if (PFIELD(TrackPos, &car->track_pos, quad_ptr) != NULL)
            surf = PFIELD(TrackPos, &car->track_pos, cell_ptr)[8] & 0x1f;
        else
            surf = 1;
        if (IB(car->up[1]) < 0x3dcccccd || (car->flags & 4) == 0)
            car->stuck_timer--;
        if (PFIELD(TrackPos, &car->track_pos, quad_ptr) == NULL || surf == 0 || surf == 0xe)
            car->stuck_timer -= 2;
        if (IB(car->lowest_point_height) < 0x40a00000 && car->airborne_count == 0 && IB(car->up[1]) < 0x3f000000) {
            k = DAT_00593135;
            car->ang_vel[0] = car->ang_vel[0] - car->ang_vel[0] * k;
            car->ang_vel[1] = car->ang_vel[1] - car->ang_vel[1] * k;
            car->ang_vel[2] = car->ang_vel[2] - k * car->ang_vel[2];
        }
        if (fabs(car->vel[1]) + car->speed_xz < 1.0f && car->airborne_count == 0)
            car->stuck_timer -= 8;
        if ((car->flags & 4) && car->input_steer > 200 && IB(car->up[1]) < 0x3dcccccd)
            car->stuck_timer--;
        if ((car->flags & 0x200) && car->sync.sync_state == 1) {
            car->stuck_timer = 0;
            goto expired;
        }
        if (car->stuck_timer > 0)
            goto refill;
expired:
        car->stuck_timer = 0;
        if (!(car->flags & 0x10)) {
            if ((car->flags & 2) && (car->ai_flags & 1))
                return;
            carupd_respawn_car(car);
            return;
        }
    }
refill:
    if (IB(car->up[1]) < 0x3f400000 || car->surface_type == 0 || car->surface_type == 0xe) {
        if (car->stuck_timer <= 0) {
            car->stuck_timer = (*(int *)&DAT_00676120);
            if (car->flags & 4) {
                if (g_rbody_sim_flag != 0)
                    car->stuck_timer = (*(int *)&DAT_00676124);
            }
        }
    } else if (car->airborne_count == 0) {
        if (IB(car->up[1]) <= 0x3f666666)
            return;
        car->stuck_timer = 0;
    }
}

/* wheel_blend = surface bumpiness * road_bumpiness * cc_sin(clamped speed) */
/* 0x4493f0 */
void carupd_calc_surface_drag_factor(Car *car)
{
    CC_F32 float t, s;

    car->wheel_blend = SURF_TABLE_F(car->weather_type, car->surface_type, 0x18) * car->perf->road_bumpiness;
    t = car->speed_xz * DAT_00593139;
    if (!(t >= 0.0f))
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    s = t * DAT_0059313d;
    s = sin_rev(s);
    car->wheel_blend = car->wheel_blend * s;
}

/* when the last impact was strong, sets the two shake amplitudes/timers with random signs */
/* 0x4494b0 */
void carupd_set_speed_shake(Car *car, int a, int b)
{
    CC_F32 float amp_a, amp_b, k;

    amp_a = DAT_0067613c * car->perf->pitch_roll_factor * DAT_00593145;
    amp_b = DAT_00676140 * car->perf->pitch_roll_factor * DAT_00593145;
    if (IB(car->impact_strength) >= 0x40a00000) {
        k = car->impact_strength * DAT_00593149;
        if (!(k >= 0.0f))
            k = 0.0f;
        else if (k > DAT_0059314d)
            k = DAT_0059314d;
        car->shake_timer_a = a;
        car->shake_scale_a = k * amp_a;
        if (nfs4_rand() % 0x100 > 0x80)
            ((unsigned char *)&car->shake_scale_a)[3] ^= 0x80;
        car->shake_timer_b = b;
        car->shake_scale_b = k * amp_b;
        if (nfs4_rand() % 0x100 > 0x80)
            ((unsigned char *)&car->shake_scale_b)[3] ^= 0x80;
    }
}

/* small random shake while standing nearly upside down is not the case: up[1] <= -0.9 and no airborne count */
/* 0x4495e0 */
void carupd_reset_idle_shake(Car *car)
{
    if (!(car->up[1] > DAT_00593155) && car->airborne_count == 0) {
        car->shake_scale_a = 0.004166667f;
        car->shake_timer_a = nfs4_rand() % 0xc + 0x18;
        if (nfs4_rand() % 0x100 > 0x80)
            ((unsigned char *)&car->shake_scale_a)[3] ^= 0x80;
        car->shake_scale_b = 0.004166667f;
        car->shake_timer_b = nfs4_rand() % 0xc + 0x18;
        if (nfs4_rand() % 0x100 > 0x80)
            ((unsigned char *)&car->shake_scale_b)[3] ^= 0x80;
    }
}

/* flares hit the car; spikes puncture wheels (flat tire mask, pursuit state, damage_b floor 0.8) */
/* 0x4496d0 */
void carupd_test_flares_and_spikes(Car *car)
{
    int slot, i;
    unsigned int mask;

    if (g_num_cops != 0)
        flare_collide_with_car(car);
    if (car->up[1] > DAT_0059315d && car->airborne_count == 0 && copbeh_is_valid_target(car) != 0) {
        mask = spikes_test_car_wheels(car, &slot);
        if (mask != 0) {
            spikes_remove(slot);
            ((unsigned char *)&car->ai_flags)[1] |= 1;
            car->flat_tire_mask |= mask;
            airace_set_pursuit_state_2(car);
            if (g_damage_mode == 0 || g_damage_mode == 2) {
                for (i = 0; i < 4; i++) {
                    if (mask & (1 << i)) {
                        CC_F32 float lo = DAT_00593165, v = car->damage_b[i];
                        if (!(v >= lo))
                            v = lo;
                        car->damage_b[i] = v;
                    }
                }
            }
        }
    }
}

/* volume (0..1, floor = wheel_slip) of the tire sound of one wheel; pitch_out gets the blended pitch */
/* 0x4497d0 */
float carupd_calc_tire_sound_params(Car *car, int wheel, float *pitch_out)
{
    Car *c = car;
    float v[3], rot[9], m[9], w[3];
    CC_F32 float spd, f, vol;
    int front, iv;

    memcpy(v, c->vel, 12);
    spd = vec3_length(c->ang_vel) + c->speed_xz;
    vol = 1.0f;
    front = wheel < 2;
    vmath_vec3_normalize(v);
    if (front) {
        mat3_make_rot_y(rot, (double)c->steer_feedback * DAT_0059316d);
        mat3_mul(c->orient, rot, m);
        memcpy(w, m + 6, 12);
    } else {
        memcpy(w, c->orient + 6, 12);
    }
    f = vec3_dot(v, w);
    f = 1.0 - fabs(f);
    *pitch_out = f * PF(c, 0xa34 + wheel * 12) * DAT_00593175 + (1.0 - f) * PF(c, 0xa2c + wheel * 12);
    iv = front ? c->unk_4e8 : c->unk_4e4;
    vol = (fabs((double)iv) * DAT_0059317d + DAT_0059317d) + spd * DAT_00593181 * f;
    {
        CC_F32 float lo = c->wheel_slip[wheel];
        if (!(vol >= lo))
            vol = lo;
        else if (vol > 1.0f)
            vol = 1.0f;
    }
    return vol;
}

/* places the 4 wheel probe points (body corners + velocity lead) on the track and stores the height deltas */
/* 0x449960 */
void carupd_update_wheel_contacts(Car *car)
{
    Car *c = car;
    float h[3], p[12], at[3], out[12];
    CC_F32 float hx, hy, hz;
    int i;

    memcpy(h, c->half_extents, 12);
    hx = h[0];
    hy = h[1];
    hz = h[2];
    p[0] = -hx * DAT_00593185;
    p[1] = -hy;
    p[2] = hz * DAT_0059318d;
    p[3] = hx * DAT_00593185;
    p[4] = -hy;
    p[5] = DAT_0059318d * hz;
    p[6] = hx * DAT_00593185;
    p[7] = -hy;
    p[8] = -hz * DAT_00593195;
    p[9] = -hx * DAT_00593185;
    p[10] = -hy;
    p[11] = DAT_00593195 * -hz;
    at[0] = c->vel[0] * DAT_0059319d + c->pos[0];
    at[1] = c->vel[1] * DAT_0059319d + c->pos[1];
    at[2] = DAT_0059319d * c->vel[2] + c->pos[2];
    mat3_xform_vec3_array_add(4, p, c->orient, at, out);
    for (i = 0; i < 4; i++) {
        bworldsm_init_pos_and_height(&c->wheels[i], &out[i * 3], c->track_pos.node);
        ((float *)c->unk_9a4)[i] = out[i * 3 + 1] - c->wheels[i].pos[1];
        memcpy(c->wheels[i].pos, &out[i * 3], 12);
    }
}

/* damage accumulation: dst = clamp01(dst + P*0.2) when dst*0.2 < P (P = impact term of the zone) */
#define WEAR(dst, P) do { \
        float d_ = (dst); \
        if (d_ * DAT_005931ad < (P)) { \
            float v_ = (P) * DAT_005931ad + d_; \
            if (!(v_ >= 0.0)) v_ = 0.0f; else if (v_ > 1.0) v_ = 1.0f; \
            (dst) = v_; \
        } \
    } while (0)

/* turns the last impact (strength, position, normal) into body damage: damage_a/b per corner,
   damage_c (front), damage_d (rear/engine); skipped in some game modes/states */
/* 0x449b30 */
void carupd_update_surface_wear(Car *car)
{
    CC_F32 float str = car->impact_strength;
    unsigned int zone = car->impact_flags & 0xefff0000;
    unsigned int sub = car->impact_flags & 0xff;
    float T[9];
    CC_F32 float rel[3];
    float p[3], n[3], nn[3];
    int extra, i;

    if (car->unk_1cc != 0)
        return;
    if (!(g_damage_mode == 0 || g_damage_mode == 2))
        return;
    if ((car->flags & 1) && car->race_state == 3)
        return;
    if ((car->flags & 1) && car->race_state == 4)
        return;
    if ((IB(str) & 0x7fffffff) == 0)
        return;
    if (zone < 0x10000) {
        if (zone == 0)
            return;
    } else if (zone == 0x10000) {
        if (IB(str) <= 0x41200000)
            return;
        WEAR(car->damage_a[0], str * DAT_005931b5 * DAT_005931bd);
        WEAR(car->damage_a[1], str * DAT_005931b5 * DAT_005931bd);
        WEAR(car->damage_a[2], str * DAT_005931b5 * DAT_005931bd);
        WEAR(car->damage_a[3], str * DAT_005931b5 * DAT_005931bd);
        return;
    } else if (zone == 0x60000) {
        if (sub == 0xb || sub == 9)
            return;
        str = str * DAT_005931a5;
    }
    mat3_transpose(car->orient, T);
    for (i = 0; i < 3; i++)
        rel[i] = car->impact_pos[i] - car->pos[i];
    for (i = 0; i < 3; i++)
        p[i] = rel[0] * T[i] + rel[1] * T[3 + i] + rel[2] * T[6 + i];
    for (i = 0; i < 3; i++)
        n[i] = car->impact_normal[0] * T[i] + car->impact_normal[1] * T[3 + i] + car->impact_normal[2] * T[6 + i];
    vec3_normalize(n, nn);
    extra = 0;
    if (car->setup->car_index >= 0 && car->setup->car_index <= 0x31)
        extra = (unsigned char)cardb_get_field_3b9(cardb_id_ptr_to_index(&car->setup->car_id));
    /* nn is a NaN when the impact normal is zero (vec3_normalize of 0): its "<" tests keep Open Watcom's result,
       true (CC_ULT); its ">" tests are false in both */
    if (IB(str) > 0x40a00000)
        WEAR(car->damage_c, str * DAT_005931c5);
    if (p[0] < 0.0f && p[2] > 0.0f) {
        if (nn[0] > DAT_005931a5 && p[1] < 0.0f) {
            WEAR(car->damage_a[0], str * DAT_005931bd);
            WEAR(car->damage_b[0], str * DAT_005931cd);
        }
        if (CC_ULT(nn[2], DAT_005931d5) && extra == 0)
            WEAR(car->damage_d, str * DAT_005931dd);
    }
    if (p[0] > 0.0f && p[2] > 0.0f) {
        if (CC_ULT(nn[0], DAT_005931d5) && p[1] < 0.0f) {
            WEAR(car->damage_a[1], str * DAT_005931bd);
            WEAR(car->damage_b[1], str * DAT_005931cd);
        }
        if (CC_ULT(nn[2], DAT_005931d5) && extra == 0)
            WEAR(car->damage_d, str * DAT_005931dd);
    }
    if (p[0] > 0.0f && p[2] < 0.0f) {
        if (CC_ULT(nn[0], DAT_005931d5) && p[1] < 0.0f) {
            WEAR(car->damage_a[2], str * DAT_005931bd);
            WEAR(car->damage_b[2], str * DAT_005931cd);
        }
        if (nn[2] > DAT_005931a5 && extra != 0)
            WEAR(car->damage_d, str * DAT_005931dd);
    }
    if (p[0] < 0.0f && p[2] < 0.0f) {
        if (nn[0] > DAT_005931a5 && p[1] < 0.0f) {
            WEAR(car->damage_a[3], str * DAT_005931bd);
            WEAR(car->damage_b[3], str * DAT_005931cd);
        }
        if (nn[2] > DAT_005931a5 && extra != 0)
            WEAR(car->damage_d, str * DAT_005931dd);
    }
}

/* applies a collision impact (world position x,y,z, strength w clamped to 0..1, radius v) to the car
   model: damage spheres on the :HB/:MB/:LB/:OL/:OT parts, detaches :OLM/:ORM parts, :LICENSE and
   light dummies (with particles and effect events) */
/* 0x44a510 */
void carupd_apply_impact_damage(Car *car, float x, float y, float z, float w, float v)
{
    unsigned int hit = 0;
    float T[9], p[3], dirdef[3], base[3];
    CC_F32 float v1[3], v2[3];
    float dir[3];
    CC_F32 float b[3], q[3];
    CC_F32 float len;
    int part, d, first, i;
    Mrc *m;
    static const char *const part_names[5] = { ":HB", ":MB", ":LB", ":OL", ":OT" };

    memcpy(dirdef, &DAT_005b0690, 12);
    if (!(g_damage_mode == 0 || g_damage_mode == 1))
        return;
    if (car->unk_1cc != 0)
        return;
    if ((car->flags & 1) && car->race_state == 3)
        return;
    if ((car->flags & 1) && car->race_state == 4)
        return;
    if ((g_damage_mode == 0 || g_damage_mode == 2) && (IB(car->damage_c) & 0x7fffffff) == 0)
        return;
    if (!(w >= 0.0f))
        w = 0.0f;
    else if (w > 1.0f)
        w = 1.0f;
    mat3_transpose(car->orient, T);
    p[0] = x - car->pos[0];
    p[1] = y - car->pos[1];
    p[2] = z - car->pos[2];
    {
        float r[3];
        memcpy(r, p, 12);
        for (i = 0; i < 3; i++)
            p[i] = r[0] * T[i] + r[1] * T[3 + i] + r[2] * T[6 + i];
    }
    for (i = 0; i < 5; i++) {
        part = mrc_find_part_by_name(car->model, (char *)part_names[i]);
        if (part >= 0)
            hit |= mrc_apply_damage_sphere(car->model, part, p[0], p[1], p[2], w, v);
    }
    part = mrc_find_part_by_name(car->model, ":OLM");
    if (part >= 0 && car->part_detached[part] == 0 && vmath_vec3_distance(p, MRC_PART_POS(car->model, part)) < v) {
        car->part_detached[part] = 1;
        carupd_queue_effect_event(car, 1, -1, 5, 0xd, 1.0f, 0);
    }
    part = mrc_find_part_by_name(car->model, ":ORM");
    if (part >= 0 && car->part_detached[part] == 0 && vmath_vec3_distance(p, MRC_PART_POS(car->model, part)) < v) {
        car->part_detached[part] = 1;
        carupd_queue_effect_event(car, 1, -1, 5, 0xd, 1.0f, 0);
    }
    if (hit & 1) {
        memcpy(base, car->pos, 12);
        v1[0] = car->orient[0] * (car->half_extents[0] * DAT_0059320d);
        v1[1] = car->orient[1] * (car->half_extents[0] * DAT_0059320d);
        v1[2] = car->orient[2] * (car->half_extents[0] * DAT_0059320d);
        v2[0] = car->orient[3] * (car->half_extents[1] * DAT_0059320d);
        v2[1] = car->orient[4] * (car->half_extents[1] * DAT_0059320d);
        v2[2] = car->orient[5] * (car->half_extents[1] * DAT_0059320d);
        base[0] = base[0] + v2[0];
        base[1] = base[1] + v2[1];
        base[2] = base[2] + v2[2];
        memcpy(dir, p, 12);
        len = vmath_vec3_normalize(dir);
        if (len == 0.0f)
            memcpy(dir, dirdef, 12);
        dir[1] = (float)fabs(dir[1]);
        particle_emit_for_type(car, base[0], base[1], base[2], 0xe, 1.0f, dir[0], dir[1], dir[2]);
        b[0] = base[0] + v1[0];
        b[1] = base[1] + v1[1];
        b[2] = base[2] + v1[2];
        particle_emit_for_type(car, b[0], b[1], b[2], 0xe, 1.0f, dir[0], dir[1], dir[2]);
        b[0] = base[0] - v1[0];
        b[1] = base[1] - v1[1];
        b[2] = base[2] - v1[2];
        particle_emit_for_type(car, b[0], b[1], b[2], 0xe, 1.0f, dir[0], dir[1], dir[2]);
        carupd_queue_effect_event(car, 1, -1, 5, 0xc, 1.0f, 0);
    }
    if (w > DAT_00593215) {
        d = mrc_find_dummy_by_name(car->model, ":LICENSE");
        if (d >= 0 && vmath_vec3_distance(p, MRC_DUMMY_POS(car->model, d)) < v)
            car->dummy_detached[d] = 1;
    }
    if (w > DAT_00593215) {
        first = 0;
        for (i = 0; i < car->model->num_dummies; i++) {
            m = car->model;
            if (car->dummy_detached[i] != 0)
                continue;
            if (!(m->dummy_names[i].text[0] == 'H' || m->dummy_names[i].text[0] == 'T' || m->dummy_names[i].text[0] == 'S' ||
                  m->dummy_names[i].text[0] == 'R' || m->dummy_names[i].text[0] == 'B' || m->dummy_names[i].text[0] == 'P'))
                continue;
            if (car->model->dummy_names[i].text[0] == 'S')
                continue;
            if (!(vmath_vec3_distance(p, MRC_DUMMY_POS(car->model, i)) < v))
                continue;
            {
                float *dp = MRC_DUMMY_POS(car->model, i);
                q[0] = dp[0] * car->orient[0] + dp[1] * car->orient[3] + dp[2] * car->orient[6] + car->pos[0];
                q[1] = dp[0] * car->orient[1] + dp[1] * car->orient[4] + dp[2] * car->orient[7] + car->pos[1];
                q[2] = dp[0] * car->orient[2] + dp[1] * car->orient[5] + dp[2] * car->orient[8] + car->pos[2];
            }
            particle_emit_for_type(car, q[0], q[1], q[2], 0xe, 0.5f, dirdef[0], dirdef[1], dirdef[2]);
            car->dummy_detached[i] = 1;
            if (first == 0) {
                carupd_queue_effect_event(car, 1, -1, 5, 0xd, 1.0f, 0);
                first = 1;
            }
        }
    }
}

/* surface type under a wheel: the road cell type when the car is grounded on a quad, else the car's */
static int carupd_wheel_surface(Car *c, int wheel)
{
    if (c->airborne_count == 0 && PFIELD(TrackPos, &c->wheels[wheel], quad_ptr) != NULL)
        return PFIELD(TrackPos, &c->wheels[wheel], cell_ptr)[8] & 0x1f;
    return c->surface_type;
}

/* ends the skid/tire loop sound of a wheel (final mark segment) and clears its flags */
/* 0x44ada0 */
void carupd_stop_tire_loop_sound(Car *car, int wheel)
{
    Car *c = car;
    float pitch;
    CC_F32 float vol;
    float pos[3];

    if (c->wheel_skid_active[wheel] != 0) {
        pitch = 0.18f;
        vol = carupd_calc_tire_sound_params(car, wheel, &pitch);
        memcpy(pos, (char *)c + 0x9d0 + wheel * 12, 12);
        if (PFIELD(TrackPos, &c->wheels[wheel], quad_ptr) != NULL)
            skidemit_update_wheel_mark(c->frame_skip_id, wheel, pos, &c->wheels[wheel].quad_param_0, 1, vol, pitch, 1,
                                       c->wheels[wheel].sector);
        c->wheel_skid_active[wheel] = 0;
        c->wheel_effect_flags[wheel] = 0;
    }
}

/* starts/updates the tire loop sound (mode 1 = skid, 2 = slide) of a wheel and records the surface effect flag */
/* 0x44aea0 */
void carupd_update_tire_loop_sound(Car *car, int wheel, int mode)
{
    Car *c = car;
    float pitch;
    CC_F32 float vol;
    float pos[3];
    int surf;

    pitch = 0.18f;
    vol = carupd_calc_tire_sound_params(car, wheel, &pitch);
    surf = carupd_wheel_surface(c, wheel);
    memcpy(pos, c->wheels[wheel].pos, 12);
    if (c->wheel_skid_active[wheel] != 0 && c->wheel_skid_active[wheel] != (unsigned char)mode)
        skidemit_clear_wheel_chain(c->frame_skip_id, wheel);
    if (PFIELD(TrackPos, &c->wheels[wheel], quad_ptr) == NULL) {
        skidemit_clear_wheel_chain(c->frame_skip_id, wheel);
        c->wheel_skid_active[wheel] = 0;
        c->wheel_effect_flags[wheel] = 0;
    } else {
        if (mode == 2) {
            pitch = pitch * DAT_0059321d;
            vol = 1.0f;
        }
        skidemit_update_wheel_mark(c->frame_skip_id, wheel, pos, &c->wheels[wheel].quad_param_0, 0, vol, pitch, mode,
                                   c->wheels[wheel].sector);
        memcpy((char *)c + 0x9d0 + wheel * 12, pos, 12);
        c->wheel_skid_active[wheel] = (unsigned char)mode;
        c->wheel_effect_flags[wheel] = SURF_TABLE_B(c->weather_type, surf, 0x1c);
    }
}

/* turns the per-wheel effect flags into sound/effect events (front pair 2/3, rear pair 4/5) */
/* 0x44b0f0 */
void carupd_queue_wheel_effect_events(Car *car)
{
    Car *c = car;
    CC_F32 float t;

    if (c->wheel_effect_flags[0] != 0 && c->wheel_effect_flags[1] != 0) {
        t = (c->wheel_slip[0] + c->wheel_slip[1]) * DAT_00593221;
        carupd_queue_effect_event(car, 2, 8, 6, c->wheel_effect_flags[0], t * DAT_00593225, 0);
        c->effect_flag_a04 = 1;
    } else if (c->wheel_effect_flags[0] != 0) {
        t = c->wheel_slip[0];
        carupd_queue_effect_event(car, 2, 8, 6, c->wheel_effect_flags[0], t * DAT_00593225, 0);
        c->effect_flag_a04 = 1;
    } else if (c->wheel_effect_flags[1] != 0) {
        t = c->wheel_slip[1];
        carupd_queue_effect_event(car, 2, 8, 6, c->wheel_effect_flags[1], t * DAT_00593225, 0);
        c->effect_flag_a04 = 1;
    } else if (c->effect_flag_a04 != 0) {
        carupd_queue_effect_event(car, 3, 8, 6, 0, 0.0f, 0);
        c->effect_flag_a04 = 0;
    }
    if (c->wheel_effect_flags[2] != 0 && c->wheel_effect_flags[3] != 0) {
        t = (c->wheel_slip[2] + c->wheel_slip[3]) * DAT_00593221;
        carupd_queue_effect_event(car, 2, 10, 6, c->wheel_effect_flags[3], t * DAT_00593225, 0);
        c->effect_flag_a05 = 1;
    } else if (c->wheel_effect_flags[2] != 0) {
        t = c->wheel_slip[2];
        carupd_queue_effect_event(car, 4, 10, 6, c->wheel_effect_flags[2], t * DAT_00593225, 0);
        c->effect_flag_a05 = 1;
    } else if (c->wheel_effect_flags[3] != 0) {
        t = c->wheel_slip[3];
        carupd_queue_effect_event(car, 4, 10, 6, c->wheel_effect_flags[3], t * DAT_00593225, 0);
        c->effect_flag_a05 = 1;
    } else if (c->effect_flag_a05 != 0) {
        carupd_queue_effect_event(car, 5, 10, 6, 0, 0.0f, 0);
        c->effect_flag_a05 = 0;
    }
}

/* flat tire: smoke/spark particles and an effect event when the wheel's puncture bit is set and the car is fast enough */
/* 0x44b3e0 */
void carupd_emit_flat_tire_particles(Car *car, int wheel)
{
    if ((car->flat_tire_mask & (1 << wheel)) != 0 && car->airborne_count == 0 && car->up[1] >= DAT_0059322d) {
        if (car->speed_xz > DAT_00593235)
            particle_emit_scaled_by_speed(car, wheel, 6);
        if (car->speed_xz > DAT_0059323d)
            particle_emit_scaled_by_speed(car, wheel, 9);
        if (car->speed_xz > DAT_00593245) {
            particle_emit_directed_spray(car, car->wheels[wheel].pos[0], car->wheels[wheel].pos[1],
                                         car->wheels[wheel].pos[2], car->speed_xz * DAT_0059324d);
            carupd_queue_effect_event(car, 1, -1, 5, 0x14, 0.0f, 0);
        }
    }
}

/* surface particles of a wheel from the surface table (thresholds on slip and speed); sets wheel_effect_flags */
/* 0x44b500 */
void carupd_emit_surface_particles(Car *car, int wheel)
{
    int surf, front, ptype, w;
    CC_F32 float thr, rng, s;

    surf = carupd_wheel_surface(car, wheel);
    front = wheel < 2;
    w = car->weather_type;
    if (car->unk_90c != 0) {
        ptype = SURF_TABLE(w, surf, 0xc);
        if (ptype != 0) {
            thr = SURF_TABLE_F(w, surf, 0x4);
            rng = SURF_TABLE_F(w, surf, 0x8);
            if (car->wheel_slip[wheel] > SURF_TABLE_F(w, surf, 0x0)) {
                particle_emit_scaled_by_speed(car, wheel, ptype);
                if (SURF_TABLE(w, surf, 0x10) != 1)
                    car->wheel_effect_flags[wheel] = SURF_TABLE_B(w, surf, 0x1c);
            } else {
                if ((IB(thr) & 0x7fffffff) == 0)
                    return;
                if ((IB(rng) & 0x7fffffff) == 0)
                    return;
                if (!(car->speed_xz > thr))
                    return;
                particle_emit_scaled_by_speed(car, wheel, ptype);
                if (!front)
                    car->wheel_effect_flags[wheel] = SURF_TABLE_B(w, surf, 0x20);
                car->wheel_slip[wheel] = ((car->speed_xz - thr) / rng) * DAT_00593255;
                s = car->wheel_slip[wheel];
                if (!(s >= 0.0f))
                    s = 0.0f;
                else if (s > DAT_0059325d)
                    s = DAT_0059325d;
                car->wheel_slip[wheel] = s;
            }
        }
    }
}

/* picks the tire loop sound mode (1/2) from the surface table and updates/stops the wheel's loop sound */
/* 0x44b820 */
void carupd_update_wheel_skid_sound(Car *car, int wheel)
{
    Car *c = car;
    int surf, front, kind;

    front = wheel < 2;
    surf = carupd_wheel_surface(c, wheel);
    kind = SURF_TABLE(c->weather_type, surf & 0xf, 0x10);
    if ((IB(c->wheel_slip[wheel]) & 0x7fffffff) != 0 && kind == 1) {
        carupd_update_tire_loop_sound(car, wheel, 1);
        if (!front && c->wheel_slip[wheel] > DAT_00593265)
            particle_emit_scaled_by_speed(car, wheel, 6);
    } else if ((IB(c->wheel_slip[wheel]) & 0x7fffffff) != 0 && kind == 2) {
        carupd_update_tire_loop_sound(car, wheel, 2);
    } else {
        carupd_stop_tire_loop_sound(car, wheel);
    }
}

/* skid level (0..1) of a wheel from lateral/longitudinal slip; remote (synced) cars use their reported flags */
/* 0x44b9f0 */
float carupd_calc_wheel_slip_level(Car *car, int wheel)
{
    CC_F32 float s20, a, m, r;

    if (car->airborne_count != 0 || !(IB(car->up[1]) >= 0x3f666666))
        return 0.0f;
    if (wheel < 2)
        s20 = car->slip_front * DAT_0059326d;
    else
        s20 = car->slip_rear;
    a = (float)fabs(car->slip_lateral);
    a = a + DAT_00593275;
    a = a * DAT_00593279;
    m = (s20 >= a) ? s20 : a;
    r = m * DAT_0059327d;
    if (!(r >= 0.0f))
        r = 0.0f;
    else if (r > 1.0f)
        r = 1.0f;
    if (g_conntype > 1 && (car->flags & 0x200) && car->sync.sync_state == 2) {
        if ((car->sync.remote_flags & 0x20) && car->sync.sync_state > wheel) {
            r = car->speed_xz * DAT_00593281;
            if (!(r >= 0.0f))
                r = 0.0f;
            else if (r > 1.0f)
                r = 1.0f;
        }
        if ((car->sync.remote_flags & 0x40) && wheel >= 2) {
            r = car->speed_xz * DAT_00593281;
            if (!(r >= 0.0f))
                r = 0.0f;
            else if (r > 1.0f)
                r = 1.0f;
            if (car->sync.remote_flags & 0x10) {
                r = r * DAT_00593285;
                if (r > 1.0f)
                    r = 1.0f;
            }
        }
    }
    return r;
}

/* per-frame tire effects: flat tire effects/particles, then per wheel slip level, skid sound and particles */
/* 0x44bb90 */
void carupd_update_tire_effects(Car *car)
{
    Car *c = car;
    int w;

    if (!(((unsigned char *)&c->ai_flags)[1] & 1)) {
        c->flat_tire_mask = 0;
        c->tire_event_counter = 0;
    } else {
        c->tire_event_counter++;
    }
    if (c->airborne_count == 0 && c->up[1] > DAT_0059328d && c->flat_tire_mask != 0 && c->tire_event_counter < 3) {
        if (c->tire_event_counter == 1)
            carupd_queue_effect_event(c, c->tire_event_counter, -1, 6, 0x16, 10.0f, 0);
        if (c->flat_tire_mask & 1)
            particle_emit_scaled_by_speed(c, 0, 0xd);
        if (c->flat_tire_mask & 2)
            particle_emit_scaled_by_speed(c, 1, 0xd);
        if (c->flat_tire_mask & 4)
            particle_emit_scaled_by_speed(c, 2, 0xd);
        if (c->flat_tire_mask & 8)
            particle_emit_scaled_by_speed(c, 3, 0xd);
    }
    for (w = 0; w < 4; w++) {
        c->wheel_effect_flags[w] = 0;
        if (c->airborne_count == 0 && c->up[1] >= DAT_0059328d) {
            c->wheel_slip[w] = carupd_calc_wheel_slip_level(c, w);
            carupd_update_wheel_skid_sound(car, w);
            carupd_emit_surface_particles(c, w);
            carupd_emit_flat_tire_particles(c, w);
        } else {
            skidemit_clear_wheel_chain(c->frame_skip_id, w);
            c->wheel_skid_active[w] = 0;
            c->wheel_slip[w] = 0.0f;
        }
    }
    carupd_queue_wheel_effect_events(car);
}

/* body pitch/roll lean: filters the pitch/roll velocities toward the lateral forces, adds shake, damage
   lean and random road noise; counts the shake timers down */
/* 0x44bd80 */
void carupd_update_body_lean(Car *car)
{
    CC_F32 float f1, f2;
    float lf[3];
    CC_F32 float inv_hx, inv_hz, t;

    car->body_roll = 0.0f;
    car->body_pitch = 0.0f;
    car->wheel_blend = 0.0f;
    if (car->unk_90c == 0)
        return;
    if (car->airborne_count == 0) {
        f1 = DAT_0067613c * car->perf->pitch_roll_factor;
        f2 = DAT_00676140 * car->perf->pitch_roll_factor;
        memcpy(lf, car->local_force, 12);
        lf[2] = lf[2] - car->orient[7] * DAT_00593295;
        lf[0] = lf[0] - DAT_00593295 * car->orient[1];
        car->body_pitch_vel = car->body_pitch_vel * DAT_0059329d;
        if (lf[2] < DAT_005932a5)
            car->body_pitch_vel = car->body_pitch_vel - lf[2] * f1 * DAT_005932ad;
        t = car->body_pitch_vel;
        if (!(-f1 <= t)) t = -f1; else if (f1 < t) t = f1;
        car->body_pitch_vel = t;
        car->body_roll_vel = car->body_roll_vel * DAT_0059329d;
        if (fabs(lf[0]) > DAT_005932b5)
            car->body_roll_vel = lf[0] * f2 * DAT_005932ad + car->body_roll_vel;
        t = car->body_roll_vel;
        if (!(-f2 <= t)) t = -f2; else if (f2 < t) t = f2;
        car->body_roll_vel = t;
        car->body_roll = car->body_roll_vel;
        if (car->shake_timer_b != 0)
            car->body_roll = sin_rev(car->shake_timer_b * DAT_005932bd) * car->shake_scale_b * (double)car->shake_timer_b *
                             DAT_005932bd + car->body_roll;
        car->body_pitch = car->body_pitch_vel;
        if (car->shake_timer_a != 0)
            car->body_pitch = sin_rev(car->shake_timer_a * DAT_005932bd) * car->shake_scale_a * (double)car->shake_timer_a *
                              DAT_005932bd + car->body_pitch;
        t = car->body_pitch;
        if (!(-f2 <= t)) t = -f2; else if (f2 < t) t = f2;
        car->body_pitch = t;
        t = car->body_roll;
        if (!(-f2 <= t)) t = -f2; else if (f2 < t) t = f2;
        car->body_roll = t;
        carupd_calc_surface_drag_factor(car);
    } else {
        car->body_pitch_vel = 0.0f;
        car->body_roll_vel = 0.0f;
    }
    if (g_damage_mode == 0 || g_damage_mode == 1) {
        inv_hx = 1.0f / car->half_extents[0];
        inv_hz = 1.0f / car->half_extents[2];
        if (car->damage_a[0] > car->damage_a[1])
            car->body_roll = car->damage_a[0] * DAT_00676140 * DAT_005932c1 * inv_hx + car->body_roll;
        else
            car->body_roll = car->body_roll - car->damage_a[1] * DAT_00676140 * DAT_005932c1 * inv_hx;
        if (car->damage_a[3] > car->damage_a[2])
            car->body_roll = car->damage_a[3] * DAT_00676140 * DAT_005932c1 * inv_hx + car->body_roll;
        else
            car->body_roll = car->body_roll - car->damage_a[2] * DAT_00676140 * DAT_005932c1 * inv_hx;
        if (car->damage_a[0] > car->damage_a[3])
            car->body_pitch = car->damage_a[0] * DAT_0067613c * inv_hz + car->body_pitch;
        else
            car->body_pitch = car->body_pitch - car->damage_a[3] * DAT_0067613c * inv_hz;
        if (car->damage_a[1] > car->damage_a[2])
            car->body_pitch = car->damage_a[1] * DAT_0067613c * inv_hz + car->body_pitch;
        else
            car->body_pitch = car->body_pitch - car->damage_a[2] * DAT_0067613c * inv_hz;
        car->wheel_blend = ((car->damage_a[0] + car->damage_a[1] + car->damage_a[2] + car->damage_a[3]) * DAT_005932c5 + 1.0) *
                           car->wheel_blend;
        car->wheel_blend = car->damage_d * DAT_005932cd + car->wheel_blend;
    }
    if ((car->flags & 4) == 0 || g_conntype > 1 || g_trackmode == 1 || g_trackmode == 2) {
        car->body_pitch = (rand_step_keep_arg() * car->wheel_blend - car->wheel_blend * DAT_005932d5) * DAT_005932dd +
                          car->body_pitch;
        car->body_roll = (rand_step_keep_arg() * car->wheel_blend - car->wheel_blend * DAT_005932d5) * DAT_005932e5 +
                         car->body_roll;
    } else {
        car->body_pitch = (rand_step_keep_arg() * car->wheel_blend - car->wheel_blend * DAT_005932d5) * DAT_005932dd *
                              car->setup->tuning[4] + car->body_pitch;
        car->body_roll = (rand_step_keep_arg() * car->wheel_blend - car->wheel_blend * DAT_005932d5) * DAT_005932e5 *
                             car->setup->tuning[4] + car->body_roll;
    }
    if (car->shake_timer_a > 0) {
        if (IB(car->perf->pitch_roll_factor) < 0x3f000000) {
            if (car->shake_timer_a > 1)
                car->shake_timer_a -= 2;
            else
                car->shake_timer_a--;
        } else {
            car->shake_timer_a--;
        }
    }
    if (car->shake_timer_b > 0) {
        if (IB(car->perf->pitch_roll_factor) < 0x3f000000) {
            if (car->shake_timer_b > 1)
                car->shake_timer_b -= 2;
            else
                car->shake_timer_b--;
        } else {
            car->shake_timer_b--;
        }
    }
}

/* per-frame particle/effect emitters of a car: collision sparks/smoke by impact zone, scrape and
   flip effects, :SMOKE/:SNOW/:WATER dummies, impact damage dispatch and the steering wheel angle */
/* 0x44c430 */
void carupd_update_particle_effects(Car *car)
{
    Car *c = car;
    int surf[9];
    int zone, sub;
    int ev_a = 0, ev_c = 0;                     /* effect event b / c of the impact (local_50 / local_44) */
    CC_F32 float imp_a, imp_b, level;         /* local_20, local_58, local_5c */
    float bpos[3];                              /* impact point handed to the damage code */
    float P[3], Q[3], v1[3], v2[3], v3[3], dirdef2[3], dir0[3];
    CC_F32 float t;
    int i, kind;
    Car *other;
    CC_F32 float lean_lim;
    int snow;

    zone = c->impact_flags & 0xefff0000;
    sub = c->impact_flags & 0xff;
    imp_a = c->impact_strength * DAT_00593301;
    imp_b = c->impact_strength * DAT_00593305;
    memcpy(bpos, c->impact_pos, 12);
    c->phase_990 = PF(c, 0x43c) * DAT_00593309 + c->phase_990;
    vmath_wrap_unit_float(&c->phase_990);
    if (c->unk_970 > c->body_pitch_96c)
        c->body_pitch_96c = c->body_pitch_96c + DAT_0059330d;
    if (c->unk_970 < c->body_pitch_96c)
        c->body_pitch_96c = c->body_pitch_96c + DAT_00593311;
    if (fabs(c->unk_970 - c->body_pitch_96c) < DAT_0059330d)
        c->body_pitch_96c = c->unk_970;
    if (ffb_is_active_for_car(car) != 0 && (IB(c->impact_strength) & 0x7fffffff) != 0 && zone != 0x60000)
        ffb_play_collision_kick(car, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2], c->impact_strength);
    memcpy(surf, &SURF_TABLE(c->weather_type, c->surface_type, 0), 36);
    kind = surf[5];
    if (IB(c->impact_strength) > 0x40a00000) {
        ev_c = 0;
        ev_a = 0;
        level = c->impact_strength * DAT_00593315;
        ev_a = (*(int *)((char *)&DAT_005b0674 + ((int)zone >> 16) * 4));
        if (((c->flags & 0x10) != 0 || IB(c->impact_strength) > 0x41f00000) && c->crash_timer == 0)
            c->crash_timer = c->crash_timer + cc_fistp(fabs(c->impact_strength) * DAT_0059331d);
        if (zone < 0x40000) {
            if (zone < 0x10000)
                return;
            if (zone == 0x10000) {
                ev_c = surf[7];
                if (c->unk_90c != 0) {
                    if (kind == 3)
                        particle_emit_directed_spray(car, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2], c->speed_xz);
                    else
                        particle_emit_random_spin(kind, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
                }
                imp_a = 0.0f;
                imp_b = 0.0f;
                carupd_set_speed_shake(c, 0x24, nfs4_rand() % 8 + 0x10);
                replay_note_event(2, c->car_id);
            } else {
                if (zone != 0x30000)
                    return;
                ev_c = surf[7];
                if (IB(c->up[1]) < 0x3f666666)
                    ev_a = 5;
                carupd_set_speed_shake(c, 0x23, nfs4_rand() % 8 + 0x10);
                replay_note_event(3, c->car_id);
            }
        } else if (zone == 0x40000) {
            ev_c = (*(int *)((char *)&DAT_005b0654 + sub * 4));
            carupd_set_speed_shake(c, nfs4_rand() % 8 + 0x10, 0x23);
            if (c->unk_90c != 0)
                particle_emit_random_spin((*(int *)((char *)&DAT_005b0634 + sub * 4)), c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
            replay_note_event(5, c->car_id);
        } else {
            if (zone < 0x50000)
                return;
            if (zone == 0x50000) {
                replay_note_event(4, c->car_id);
                level = level * DAT_00593325;
                if (c->impact_other == 0) {
                    ev_c = 5;
                } else {
                    switch (PI((Car *)c->impact_other, 0x30)) {
                    case 0:
                        ev_c = 5;
                        break;
                    case 1:
                    case 2:
                        ev_c = 10;
                        break;
                    case 3:
                        ev_c = 9;
                        break;
                    }
                }
                if (c->unk_90c != 0) {
                    carupd_set_speed_shake(c, 0x23, nfs4_rand() % 8 + 0x18);
                    if (c->impact_other == 0 || PI((Car *)c->impact_other, 0x30) == 0)
                        particle_emit_directed_spray(car, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2],
                                                     c->impact_strength * DAT_0059332d);
                    else
                        particle_emit_random_spin(2, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
                }
            } else {
                if (zone != 0x60000)
                    return;
                ev_c = sub;
                if (ev_c == 0xb || ev_c == 9) {
                    imp_b = 0.0f;
                    imp_a = 0.0f;
                } else if (c->unk_90c != 0) {
                    carupd_set_speed_shake(c, 0x23, nfs4_rand() % 8 + 0x10);
                    particle_emit_random_spin(2, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
                }
            }
        }
        if (ev_a != 0 && ev_c != 0)
            carupd_queue_effect_event(car, 1, -1, ev_a, ev_c, level, 0);
    } else {
        imp_b = 0.0f;
        imp_a = 0.0f;
    }
    /* car-vs-car collision: other car's speed based effect events */
    if (zone == 0x50000 && c->impact_other != 0 && PB((Car *)c->impact_other, 6) == 0) {
        other = (Car *)c->impact_other;
        if (other->impact_strength > other->speed_xz) {
            switch (PI(other, 0x30)) {
            case 0:
                break;
            case 1:
                memcpy(dirdef2, &DAT_005b069c, 12);
                t = c->speed_xz * DAT_00593335;
                if (!(t >= 0.0f))
                    t = 0.0f;
                else if (t > 1.0f)
                    t = 1.0f;
                memcpy(dir0, dirdef2, 12);
                particle_emit_for_type(car, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2], 0xe, t, dir0[0], dir0[1],
                                       dir0[2]);
                carupd_queue_effect_event(car, 1, -1, 5, 0xc, t, 0);
                break;
            case 2:
                if (IB(PF(other, 0x9c)) > 0x3f800000)
                    particle_emit_random_spin(1, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
                break;
            default:
                break;
            }
            if (IB(PF(other, 0x20)) < 0x42c80000 || PI(other, 0x30) == 3)
                carupd_queue_effect_event(car, 1, -1, 5, 9, c->speed_xz * DAT_0059333d, 0);
            else if (IB(PF(other, 0x20)) < 0x43fa0000)
                carupd_queue_effect_event(car, 1, -1, 5, 0x13, c->speed_xz * DAT_0059333d, 0);
            else if (IB(PF(other, 0x20)) < 0x447a0000)
                carupd_queue_effect_event(car, 1, -1, 5, 0x12, c->speed_xz * DAT_0059333d, 0);
            else
                carupd_queue_effect_event(car, 1, -1, 5, 5, c->speed_xz * DAT_0059333d, 0);
        }
    }
    lean_lim = DAT_00676140 * c->perf->pitch_roll_factor * DAT_00593345;
    if (fabs(c->body_roll) > lean_lim && c->speed_xz >= C_5b0980 && c->airborne_count == 0 &&
        c->up[1] > DAT_0059334d) {
        P[1] = -c->half_extents[1] * DAT_00593355;
        if (0.0f >= c->body_roll)
            P[0] = c->half_extents[0];
        else
            P[0] = -c->half_extents[0];
        P[0] = P[0] * DAT_00593355;
        P[2] = (rand_step_keep_arg() * c->half_extents[2] * DAT_00593325 - c->half_extents[2]) * DAT_00593359;
        {
            float pv[3];
            memcpy(pv, P, 12);
            CAR_LOCAL_TO_WORLD(c, pv, P);
        }
        if (kind == 3) {
            if (c->unk_90c != 0) {
                particle_emit_directed_spray(car, P[0], P[1], P[2], c->speed_xz * DAT_00593315);
                if (ffb_is_active_for_car(car) != 0)
                    ffb_play_collision_kick(car, P[0], P[1], P[2], c->speed_xz * DAT_00593315);
            }
            carupd_queue_effect_event(car, 1, -1, 5, 0x15, 0.0f, 0);
        } else if (c->unk_90c != 0) {
            particle_emit_random_spin(kind, P[0], P[1], P[2]);
        }
    }
    if ((IB(c->impact_strength) & 0x7fffffff) != 0 && zone == 0x40000) {
        if (c->speed_xz >= C_5b0980) {
            if (IB(c->lowest_point_height) < 0x40400000) {
                if ((*(int *)((char *)&DAT_005b0634 + sub * 4)) == 3) {
                    if (c->unk_90c != 0)
                        particle_emit_directed_spray(car, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2],
                                                     c->speed_xz * DAT_00593359);
                    carupd_queue_effect_event(car, 1, -1, 5, 0x14, 0.0f, 0);
                } else if (c->unk_90c != 0) {
                    particle_emit_random_spin((*(int *)((char *)&DAT_005b0634 + sub * 4)), c->impact_pos[0], c->impact_pos[1],
                                              c->impact_pos[2]);
                }
            } else if (c->unk_90c != 0) {
                particle_emit_random_spin(2, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
            }
        } else if (c->unk_90c != 0) {
            if (c->speed_xz > DAT_0059335d || c->impact_strength > DAT_0059335d)
                particle_emit_random_spin(6, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
        }
    }
    if (c->lowest_point_height < DAT_00593365) {
        if (c->up[1] < DAT_0059334d) {
            if (c->speed_xz > DAT_0059332d && c->up[1] < DAT_0059334d) {
                carupd_queue_effect_event(car, 4, 10, 5, surf[7], c->speed_xz, 0);
                c->effect_flag_a06 = 1;
            } else if (c->effect_flag_a06 != 0) {
                carupd_queue_effect_event(car, 5, 10, 5, 1, 0.0f, 0);
                c->effect_flag_a06 = 0;
            }
            if (c->up[1] >= DAT_0059336d) {
                if ((IB(c->impact_strength) & 0x7fffffff) != 0 && zone == 0x30000) {
                    t = c->speed_xz + c->impact_strength;
                    if (t > DAT_00593375 && c->unk_90c != 0) {
                        if (kind == 3)
                            particle_emit_directed_spray(car, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2], t);
                        else
                            particle_emit_random_spin(kind, c->impact_pos[0], c->impact_pos[1], c->impact_pos[2]);
                    }
                }
            } else {
                if (IB(c->speed_xz) > 0x40000000 && c->unk_90c != 0) {
                    v1[0] = c->orient[3] * c->half_extents[1];
                    v1[1] = c->orient[4] * c->half_extents[1];
                    v1[2] = c->orient[5] * c->half_extents[1];
                    P[0] = c->pos[0] + v1[0];
                    P[1] = c->pos[1] + v1[1];
                    P[2] = c->pos[2] + v1[2];
                    if (kind == 3)
                        particle_emit_directed_spray(car, P[0], P[1], P[2], c->speed_xz);
                    else
                        particle_emit_random_spin(kind, P[0], P[1], P[2]);
                }
                bpos[0] = c->orient[3] * c->half_extents[1] + c->pos[0];
                bpos[1] = c->orient[4] * c->half_extents[1] + c->pos[1];
                bpos[2] = c->orient[5] * c->half_extents[1] + c->pos[2];
                imp_b = 1.0f;
                imp_a = 1.0f;
            }
        } else if (c->effect_flag_a06 != 0) {
            carupd_queue_effect_event(car, 5, 10, 5, 1, 0.0f, 0);
            c->effect_flag_a06 = 0;
        }
    } else if (c->effect_flag_a06 != 0) {
        carupd_queue_effect_event(car, 5, 10, 5, 1, 0.0f, 0);
        c->effect_flag_a06 = 0;
    }
    if (0.0f < imp_a && 0.0f < imp_b) {
        if (c->half_diag < imp_b)
            imp_b = c->half_diag;
        carupd_apply_impact_damage(c, bpos[0], bpos[1], bpos[2], imp_a, imp_b);
    }
    if (c->unk_90c != 0 && c->airborne_count == 0 && c->model->num_dummies != 0) {
        for (i = 0; i < c->model->num_dummies; i++) {
            if (strstr((char *)&c->model->dummy_names[i], ":SMOKE") != NULL &&
                (((c->flags & 4) != 0 && *(unsigned short *)((char *)c + 0x458) != 0) ||
                 ((c->flags & 4) == 0 && c->gear_timer != 0))) {
                CAR_LOCAL_TO_WORLD(c, MRC_DUMMY_POS(c->model, i), Q);
                particle_emit_for_type(car, Q[0], Q[1], Q[2], 9, 1.0f, g_zero_vec, DAT_005c3a34,
                                       DAT_005c3a38);
            }
            if (IB(PF(c, 0x43c)) > 0x40d6930c && strstr((char *)&c->model->dummy_names[i], ":SNOW") != NULL) {
                snow = 0;
                if (g_track == 6 && c->weather_type != 0)
                    snow = 1;
                if (g_track == 0x11 && c->weather_type != 0)
                    snow = 1;
                if (snow != 0 || SURF_TABLE(c->weather_type, c->surface_type, 0xc) == 1) {
                    memcpy(v2, c->orient, 12);
                    memcpy(v1, c->orient, 12);
                    memcpy(v3, c->vel, 12);
                    CAR_LOCAL_TO_WORLD(c, MRC_DUMMY_POS(c->model, i), Q);
                    particle_spawn(&DAT_005b05a4, (int *)Q, 1.0f, v1, v2, v3);
                }
            }
            if (strstr((char *)&c->model->dummy_names[i], ":WATER") != NULL) {
                CAR_LOCAL_TO_WORLD(c, MRC_DUMMY_POS(c->model, i), Q);
                particle_emit_for_type(car, Q[0], Q[1], Q[2], 10, 1.0f, g_zero_vec, DAT_005c3a34,
                                       DAT_005c3a38);
            }
        }
    }
    if ((c->flags & 0x10) == 0) {
        CC_F32 float ang = 0.0f;
        float tv[3], T[9], r[3];
        CC_F32 float s;

        aidrv_get_offset_target_point(c, tv);
        tv[0] = tv[0] - c->pos[0];
        tv[1] = tv[1] - c->pos[1];
        tv[2] = tv[2] - c->pos[2];
        vmath_vec3_normalize(tv);
        mat3_transpose(c->orient, T);
        MAT_TRANSFORM3(r, tv, T);
        memcpy(tv, r, 12);
        if (0.0f < tv[2])
            ang = math_atan2(tv[0], tv[2]);
        if (fabs(PF(c, 0x43c)) > DAT_0059337d)
            ang = (double)(c->steer_feedback * 0x18) * DAT_00593385 + ang;
        if (ang > c->steer_angle_988)
            c->steer_angle_988 = c->steer_angle_988 + DAT_00593389;
        if (ang < c->steer_angle_988)
            c->steer_angle_988 = c->steer_angle_988 + DAT_0059338d;
        s = c->steer_angle_988;
        if (!(DAT_00593395 <= s))
            s = DAT_00593395;
        else if (DAT_00593391 < s)
            s = DAT_00593391;
        c->steer_angle_988 = s;
    }
}

/* crash smoke at the driver position while the crash timer runs, damage smoke, and crash timer reset */
/* 0x44d7e0 */
void carupd_update_crash_particles(Car *car)
{
    int emit, idx;
    float p[3], q[3];

    if (car->unk_90c == 0)
        return;
    if (car->crash_timer > 0)
        car->crash_timer++;
    if (car->crash_timer != 0) {
        emit = 1;
        idx = car->setup->car_index;
        if (idx >= 0 && idx <= 0x31) {
            if (cardb_flag_0x80(cardb_id_ptr_to_index(&car->setup->car_id)) != 0)
                emit = 0;
        }
        if (emit != 0) {
            CAR_LOCAL_TO_WORLD(car, car->driver_offset, p);
            if (car->crash_timer > 0x40)
                particle_emit_double_burst(car, p[0], p[1], p[2]);
            else if (car->crash_timer > 0x10)
                particle_emit_random_spin(9, p[0], p[1], p[2]);
            else
                particle_emit_random_spin(6, p[0], p[1], p[2]);
        }
    }
    if ((g_damage_mode == 0 || g_damage_mode == 1) && car->damage_d > DAT_0059339d) {
        CAR_LOCAL_TO_WORLD(car, car->driver_offset, q);
        particle_emit_speed_scaled(car, q[0], q[1], q[2], car->damage_d);
    }
    if (car->crash_timer != 0 && (unsigned short)car->airborne_count == 0 && IB(car->up[1]) >= 0x3f000000 &&
        fabs(car->ang_vel[0]) < DAT_005933a5 && fabs(car->ang_vel[2]) < DAT_005933a5)
        car->crash_timer = 0;
}

/* stops all wheel loop sounds/effects (car inactive or removed) and clears the lean/shake state */
/* 0x44da70 */
void carupd_stop_wheel_effects(Car *car)
{
    Car *c = car;
    int w;

    for (w = 0; w < 4; w++) {
        skidemit_clear_wheel_chain(c->frame_skip_id, w);
        c->wheel_skid_active[w] = 0;
        c->wheel_effect_flags[w] = 0;
    }
    if (c->effect_flag_a04 != 0) {
        carupd_queue_effect_event(c, 3, 8, 6, 1, 0.0f, 0);
        c->effect_flag_a04 = 0;
    }
    if (c->effect_flag_a05 != 0) {
        carupd_queue_effect_event(c, 5, 10, 6, 1, 0.0f, 0);
        c->effect_flag_a05 = 0;
    }
    if (c->effect_flag_a06 != 0) {
        carupd_queue_effect_event(c, 5, 10, 5, 1, 0.0f, 0);
        c->effect_flag_a06 = 0;
    }
    c->body_pitch_96c = 0.0f;
    c->unk_970 = 0.0f;
    c->body_pitch = 0.0f;
    c->body_roll = 0.0f;
    c->body_pitch_vel = 0.0f;
    c->body_roll_vel = 0.0f;
    c->wheel_blend = 0.0f;
    c->shake_timer_a = 0;
    c->shake_timer_b = 0;
    c->shake_scale_a = 0.0f;
    c->shake_scale_b = 0.0f;
}

/* per-frame visual effects of one car: visibility flags, crash/particle/tire/lean updates */
/* 0x44dbf0 */
void carupd_update_effects(Car *car)
{
    Car *c = car;

    c->unk_90c = camera_slot_in_view_list(c->track_pos.sector);
    c->unk_910 = bworldsm_node_side_test_obj(c->pos, c->track_pos.node, &c->track_pos);
    carupd_update_crash_particles(c);
    carupd_update_particle_effects(car);
    carupd_update_tire_effects(car);
    carupd_update_body_lean(c);
}

/* while resting on the ground with no impact: rebuilds the world velocity from the (scaled) local velocity */
/* 0x44dc60 */
void carupd_update_ground_velocity(Car *car)
{
    Car *c = car;
    float T[9];

    if (c->just_left_ground != 0 && (IB(c->impact_strength) & 0x7fffffff) == 0) {
        if (0.0 < vec3_dot(c->vel, (float *)((char *)c + 0xb0))) {
            PF(c, 0x440) = vec3_dot(c->ang_vel, c->orient);
            PF(c, 0x444) = vec3_dot(c->ang_vel, c->orient + 3);
            PF(c, 0x448) = vec3_dot(c->ang_vel, c->orient + 6);
            PF(c, 0x440) = (*(float *)&DAT_00676110) * PF(c, 0x440);
            PF(c, 0x448) = (*(float *)&DAT_00676108) * PF(c, 0x448);
            if (c->flags & 4) {
                PF(c, 0x440) = c->local_force[2] * (*(float *)&DAT_00676114) + PF(c, 0x440);
                PF(c, 0x448) = PF(c, 0x448) - c->local_force[0] * (*(float *)&DAT_0067610c);
            }
            mat3_transpose(c->orient, T);
            c->ang_vel[0] = vec3_dot((float *)((char *)c + 0x440), T);
            c->ang_vel[1] = vec3_dot((float *)((char *)c + 0x440), T + 3);
            c->ang_vel[2] = vec3_dot((float *)((char *)c + 0x440), T + 6);
        }
    }
}

/* post-collision callback of a car: inactive cars stop their effects, active ones update contacts,
   spikes, stuck timer, wear and effects; then the impact record is cleared */
/* 0x44ddd0 */
void carupd_update_car(Car *car)
{
    Car *c = car;

    c->effect_event_count = 0;
    if (c->respawn_lock != 0)
        c->respawn_lock--;
    if (c->active == 0) {
        if (c->stuck_timer > 0) {
            c->stuck_timer = 0;
            carupd_respawn_car(c);
        }
        c->crash_timer = 0;
        carupd_stop_wheel_effects(car);
        c->respawn_lock = 0;
        memclear((char *)c + 0x1a8, 0x2c); PCLEARED_RANGE(Car, c, 0x1a8, 0x2c);   /* R09b T11 */
        return;
    }
    carupd_update_wheel_contacts(car);
    if ((IB(c->impact_strength) & 0x7fffffff) != 0 && c->impact_other != 0) {
        aiphys_check_recovery_from_velocity(c);
        aidrv_update_catchup_time(c);
    }
    carupd_update_ground_velocity(car);
    carupd_test_flares_and_spikes(c);
    carupd_update_stuck_timer(c);
    carupd_update_surface_wear(c);
    carupd_update_effects(car);
    c->impact_strength = 0.0f;
    c->impact_other = 0;
    c->impact_flags = 0;
}

/* lap counter from the node index wrapping around the thirds of the track */
/* 0x44def0 */
void carupd_update_lap_count(Car *car)
{
    int n = g_track_node_count;
    int node = car->track_pos.node;
    int prev = car->start_node;
    int third = n / 3;
    int third2 = third * 2;
    int dir;

    if (node != prev) {
        car->start_node = node;
        if (node < third && prev > third2) {
            dir = 1;
        } else {
            if (node > third2 && prev < third)
                dir = -1;
            else
                goto done;
        }
        if (g_reverse_dir != 0)
            dir = -dir;
        if (dir > 0) {
            if (car->start_lap != 0)
                car->start_lap--;
            else
                car->lap++;
        } else {
            car->start_lap++;
        }
    }
done:
    g_track_node_count = n;
}

/* sum of |dot(v, axis)| * half extent over the three car axes */
/* 0x44dfd0 */
float carupd_calc_projected_extent(Car *car)
{
    Car *c = car;
    CC_F32 float t, d;

    t = vec3_dot((float *)((char *)c + 0xa4), c->orient);
    t = fabs(t) * c->half_extents[0];
    d = vec3_dot((float *)((char *)c + 0xa4), c->orient + 3);
    t = fabs(d) * c->half_extents[1] + t;
    d = vec3_dot((float *)((char *)c + 0xa4), c->orient + 6);
    t = fabs(d) * c->half_extents[2] + t;
    return t;
}

/* dot product of the vectors at car+0x14 and car+0xbc */
/* 0x44e070 */
float carupd_dot_vec_14_bc(Car *car)
{
    CC_F32 float t;

    t = PF(car, 0x14) * PF(car, 0xbc);
    t = PF(car, 0x18) * PF(car, 0xc0) + t;
    t = PF(car, 0x1c) * PF(car, 0xc4) + t;
    return t;
}

/* race progress counter: laps * node count + node (mirrored on a reversed track); 0 while start_lap > 0 */
/* 0x44e0d0 */
void carupd_calc_race_progress(Car *car)
{
    int n = g_track_node_count;

    if (car->start_lap > 0) {
        car->node = 0;
    } else if (g_reverse_dir != 0) {
        car->node = car->lap * n + (n - car->track_pos.node);
    } else {
        car->node = car->lap * n + car->track_pos.node;
    }
    g_track_node_count = n;
}

/* per-frame race bookkeeping of every active car (extent, lane, heading, speed, lap, progress), then ranking */
/* 0x44e150 */
int carupd_update_race_state(int a)
{
    int i, lap0, flag;
    Car *c;
    float fwd[3];

    for (i = 0; i < g_all_car_count; i++) {
        c = g_car_ptrs_all[i];
        if (c->active == 0)
            continue;
        c->lane_offset_214 = carupd_calc_projected_extent(c);
        c->lateral_pos = rbody_height_over_track_node(c);
        c->lane_center = aitrack_lane_from_lateral(c->track_pos.node, c->lateral_pos);
        c->heading_angle = cc_fistp(math_atan2(c->heading_basis[6], c->heading_basis[8]) * DAT_005933ad);
        c->speed = carupd_dot_vec_14_bc(c);
        c->abs_speed = (float)fabs(c->speed);
        fwd[0] = g_track_nodes[c->track_pos.node].forward[0];
        fwd[1] = g_track_nodes[c->track_pos.node].forward[1];
        fwd[2] = g_track_nodes[c->track_pos.node].forward[2];
        flag = vec3_dot(c->orient + 6, fwd) <= 0.0;
        c->lane_flag_554 = g_reverse_dir ^ flag;
        if (c->track_pos.node_changed != 0) {
            lap0 = c->lap;
            carupd_update_lap_count(c);
            if (lap0 != c->lap && g_local_slot == c->car_id)
                DAT_008290a8 = c->lap;
            carupd_calc_race_progress(c);
        }
    }
    carupd_sort_cars_by_position();
    return a;
}

/* 0..31 phase of the frame counter (scaled by 1/32) used to spin the aux light */
/* 0x44e330 */
float carupd_calc_frame_phase(void)
{
    CC_F32 float v;

    v = (g_frame_tick % 0x20) * DAT_005933b5;
    return v;
}

/* model dummy kinds that count for the light dummies (first letter of the dummy name) */
#define DUMMY_KIND_OK(ch) ((ch) == 'H' || (ch) == 'T' || (ch) == 'S' || (ch) == 'R' || (ch) == 'B' || (ch) == 'P')

/* the siren/aux light transform block at car+0x6f0 (cops): position above the roof, rotating matrix by the frame phase */
/* 0x44e380 */
void carupd_update_aux_camera_a(Car *car)
{
    CC_F32 float phase;
    float neg[3];
    int found = 0, i;

    if ((car->flags & 0x20) && car->aux_a_enable != 0 && g_opt_mir != 0) {
        phase = carupd_calc_frame_phase();
        car->aux_xform_a.pos[0] = car->pos[0] + car->orient[3];
        car->aux_xform_a.pos[1] = car->pos[1] + car->orient[4];
        car->aux_xform_a.pos[2] = car->pos[2] + car->orient[5];
        memcpy(car->aux_xform_a.mat, car->orient, 36);
        PI(&car->aux_xform_a, 0x60) = 0x40600000;
        PI(&car->aux_xform_a, 0x64) = 0x41700000;
        PI(&car->aux_xform_a, 0x68) = 0x41f00000;
        car->aux_xform_a.color = car->siren_color_a;
        PI(&car->aux_xform_a, 0x70) = (int)car->siren_color_b;
        PI(&car->aux_xform_a, 0x7c) = 0;
        PI(&car->aux_xform_a, 0x80) = 0x3f800000;
        mat3_rotate_y(car->aux_xform_a.mat, phase, car->aux_xform_a.mat);
        mat3_transpose(car->aux_xform_a.mat, car->aux_xform_a.mat_t);
        neg[0] = -car->aux_xform_a.pos[0];
        neg[1] = -car->aux_xform_a.pos[1];
        neg[2] = -car->aux_xform_a.pos[2];
        MAT_TRANSFORM3(car->aux_xform_a.neg_pos_local, neg, car->aux_xform_a.mat_t);
        PFIELD(CarAuxXform, &car->aux_xform_a, ptr_74) = &DAT_008aa3b8;
        PI(&car->aux_xform_a, 0x78) = 0;
        for (i = 0; i < car->model->num_dummies; i++) {
            if (car->dummy_detached[i] != 0)
                continue;
            if (DUMMY_KIND_OK(car->model->dummy_names[i].text[0]) && car->model->dummy_names[i].text[0] == 'S')
                found = 1;
        }
        if (!found)
            PFIELD(CarAuxXform, &car->aux_xform_a, ptr_74) = 0;
    }
}

/* ctype table of the original C runtime (Watcom _IsTable): index c+1, 0xc0 = letter, 0x20 = digit */
#define ISTAB(ch) (*(unsigned char *)((char *)&g_ctype_tbl + (unsigned char)((ch) + 1)))

/* blink state of a light dummy: 'O' or 'E' from the frame counter and the pattern in the dummy name */
static char carupd_dummy_blink(Mrc *m, int i)
{
    int off, sh, n, t;
    CC_F32 float ratio;

    off = ((ISTAB(m->dummy_names[i].text[6]) & 0x20) ? (unsigned char)m->dummy_names[i].text[6] - 0x30 : 0) * 3;
    sh = (ISTAB(m->dummy_names[i].text[5]) & 0x20) ? (unsigned char)m->dummy_names[i].text[5] - 0x30 : 5;
    n = 1 << sh;
    t = (g_frame_tick + off) % n;
    ratio = (float)t / (float)n;
    return ratio > DAT_005933c5 ? 'E' : 'O';
}

/* the rear/side light transform block at car+0x5f8 (all cars): position, rotating matrix, light pattern pointer */
/* 0x44e620 */
void carupd_update_aux_camera_b(Car *car)
{
    float P[3];
    CC_F32 float tmp[3];
    float neg[3];
    CC_F32 float turns;
    int left = 0, right = 0, i;
    Mrc *m;
    char want, kind;

    if (car->signal_state != 0 && g_opt_mir != 0) {
        P[0] = car->pos[0];
        P[1] = car->pos[1];
        P[2] = car->pos[2];
        tmp[0] = car->orient[3] * car->up[1];
        tmp[1] = car->orient[4] * car->up[1];
        tmp[2] = car->orient[5] * car->up[1];
        P[0] = P[0] + tmp[0];
        P[1] = P[1] + tmp[1];
        P[2] = P[2] + tmp[2];
        tmp[0] = car->aux_xform_b.mat[6] * (car->half_extents[2] * DAT_005933bd);
        tmp[1] = car->aux_xform_b.mat[7] * (car->half_extents[2] * DAT_005933bd);
        tmp[2] = car->aux_xform_b.mat[8] * (car->half_extents[2] * DAT_005933bd);
        P[0] = P[0] + tmp[0];
        P[1] = P[1] + tmp[1];
        P[2] = P[2] + tmp[2];
        memcpy(car->aux_xform_b.pos, P, 12);
        memcpy(car->aux_xform_b.mat, car->orient, 36);
        if (car->signal_state == 2) {
            if (DAT_007c3d4c == 1 && g_render_mode != 0) {
                PI(&car->aux_xform_b, 0x60) = 0x3f800000;
                PI(&car->aux_xform_b, 0x64) = 0x41a00000;
                PI(&car->aux_xform_b, 0x68) = 0x42700000;
                car->aux_xform_b.color = 0xe0e0e0e0;
            } else {
                PI(&car->aux_xform_b, 0x60) = 0x3f800000;
                PI(&car->aux_xform_b, 0x64) = 0x42200000;
                PI(&car->aux_xform_b, 0x68) = 0x42700000;
                car->aux_xform_b.color = 0xffffffff;
            }
            turns = 0.03125f;
        } else {
            if (DAT_007c3d4c == 1 && g_render_mode != 0) {
                PI(&car->aux_xform_b, 0x60) = 0x3f800000;
                PI(&car->aux_xform_b, 0x64) = 0x41200000;
                PI(&car->aux_xform_b, 0x68) = 0x42200000;
                car->aux_xform_b.color = 0xb0b0b0b0;
            } else {
                PI(&car->aux_xform_b, 0x60) = 0x3f800000;
                PI(&car->aux_xform_b, 0x64) = 0x41a00000;
                PI(&car->aux_xform_b, 0x68) = 0x42200000;
                car->aux_xform_b.color = 0xffffffff;
            }
            turns = 0.0625f;
        }
        mat3_rotate_x(car->aux_xform_b.mat, turns, car->aux_xform_b.mat);
        PI(&car->aux_xform_b, 0x70) = 0;
        PI(&car->aux_xform_b, 0x7c) = 0;
        PI(&car->aux_xform_b, 0x80) = 0x3f800000;
        mat3_transpose(car->aux_xform_b.mat, car->aux_xform_b.mat_t);
        neg[0] = -car->aux_xform_b.pos[0];
        neg[1] = -car->aux_xform_b.pos[1];
        neg[2] = -car->aux_xform_b.pos[2];
        MAT_TRANSFORM3(car->aux_xform_b.neg_pos_local, neg, car->aux_xform_b.mat_t);
        for (i = 0; i < car->model->num_dummies; i++) {
            m = car->model;
            if (car->dummy_detached[i] != 0)
                continue;
            if (!DUMMY_KIND_OK(m->dummy_names[i].text[0]))
                continue;
            if (car->model->dummy_names[i].text[0] != 'H')
                continue;
            if (MRC_DUMMY_POS(car->model, i)[0] < 0.0f) {
                left = 1;
                if ((car->flags & 0x20) && car->aux_a_enable != 0 && (ISTAB(car->model->dummy_names[i].text[3]) & 0xc0) &&
                    car->model->dummy_names[i].text[3] != 'N') {
                    want = carupd_dummy_blink(car->model, i);
                    kind = (ISTAB(car->model->dummy_names[i].text[3]) & 0xc0) ? car->model->dummy_names[i].text[3] : 'N';
                    if (kind != want)
                        left = 0;
                }
            }
            if (!(0.0f > MRC_DUMMY_POS(car->model, i)[0])) {
                right = 1;
                if ((car->flags & 0x20) && car->aux_a_enable != 0 && (ISTAB(car->model->dummy_names[i].text[3]) & 0xc0) &&
                    car->model->dummy_names[i].text[3] != 'N') {
                    want = carupd_dummy_blink(car->model, i);
                    kind = (ISTAB(car->model->dummy_names[i].text[3]) & 0xc0) ? car->model->dummy_names[i].text[3] : 'N';
                    if (kind != want)
                        right = 0;
                }
            }
        }
        if (!right && !left) {
            PFIELD(CarAuxXform, &car->aux_xform_b, ptr_74) = 0;
        } else if (!right) {
            PFIELD(CarAuxXform, &car->aux_xform_b, ptr_74) = &DAT_008aa3dc;
            PI(&car->aux_xform_b, 0x78) = 0;
        } else if (!left) {
            PFIELD(CarAuxXform, &car->aux_xform_b, ptr_74) = &DAT_008aa3dc;
            PI(&car->aux_xform_b, 0x78) = 1;
        } else {
            PFIELD(CarAuxXform, &car->aux_xform_b, ptr_74) = &DAT_008aa3b8;
            PI(&car->aux_xform_b, 0x78) = 0;
        }
    }
}

/* insertion sorts the car lists: by track node (g_car_ptrs_all_b, reversed on a reversed track, rank
   stored in node_offset_1f4) and by race progress (g_car_ptrs_all_c) */
/* 0x44ee00 */
void carupd_sort_cars_by_position(void)
{
    int n = g_all_car_count;
    int i, j, key;
    Car *cur;
    Car *tmp[20];

    for (i = 1; i < n; i++) {
        key = g_car_ptrs_all_b[i]->track_pos.node;
        cur = g_car_ptrs_all_b[i];
        for (j = i - 1; j >= 0 && key < g_car_ptrs_all_b[j]->track_pos.node; j--)
            g_car_ptrs_all_b[j + 1] = g_car_ptrs_all_b[j];
        g_car_ptrs_all_b[j + 1] = cur;
    }
    if (g_reverse_dir != 0) {
        for (i = 0; i < n; i++)
            tmp[i] = g_car_ptrs_all_b[n - 1 - i];
        for (i = 0; i < n; i++)
            g_car_ptrs_all_b[i] = tmp[i];
    }
    for (i = 0; i < n; i++)
        g_car_ptrs_all_b[i]->node_offset_1f4 = i;
    for (i = 1; i < n; i++) {
        key = g_car_ptrs_all_c[i]->node;
        cur = g_car_ptrs_all_c[i];
        for (j = i - 1; j >= 0 && key < g_car_ptrs_all_c[j]->node; j--)
            g_car_ptrs_all_c[j + 1] = g_car_ptrs_all_c[j];
        g_car_ptrs_all_c[j + 1] = cur;
    }
    g_all_car_count = n;
}

/* time constant 0x5b05a0: 0.1, or 0.001 when the three config bytes share a set bit */
/* 0x44efa0 */
void carupd_init_time_constant(void)
{
    DAT_005b05a0 = 0x3dcccccd;
    if ((DAT_005c3b06 &DAT_005c3af2) &DAT_005c3b08)
        DAT_005b05a0 = 0x3a83126f;
}

/* re-places all cars at their start slots after a restart: resets list order, track state and damage */
/* 0x44efe0 */
void carupd_reinit_all_cars(void)
{
    int i;
    Car *car;

    DAT_00661d08p = g_conntype == 1 ? g_car_ptrs_all[0] : g_car_ptrs_all[g_local_slot];
    if (g_car_ptrs_all[0]->racer_index != 0) {
        aicop_swap_player_cop(DAT_00661d10p, DAT_00661d08p);
        carsetup_rebuild_car_lists();
    }
    for (i = 0; i < g_all_car_count; i++) {
        g_car_ptrs_all_b[i] = g_car_ptrs_all[i];
        g_car_ptrs_all_c[i] = g_car_ptrs_all[i];
    }
    for (i = 0; i < g_all_car_count; i++) {
        car = g_car_ptrs_all[i];
        carsetup_place_car_at_start(car, i);
        aitrack_init_car(car);
        carsetup_reset_car_state(car);
        if (g_trackmode != 4)
            carsetup_clear_damage_state(car);
    }
    if (g_trackmode == 4 && g_net >= 2)
        replay_load_car_damage();
}

/* only calls carsetup_unregister_callbacks */
/* 0x44f0e0 */
void carupd_unregister_cars_wrapper(void)
{
    carsetup_unregister_callbacks();
}
