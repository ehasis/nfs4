/* seg036: race car setup (carsetup_*): load all cars, per-car reset/register/place, car lists, callbacks. */
#include "nfs4.h"
#include "autodrive.h"
#include "quickrace.h"
#include <stdio.h>
#include <string.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* unnamed globals */

/* grid slot table: segment + lateral offset per start slot */
typedef struct GridSlot { int segment; float lateral; } GridSlot;

/* per-car callbacks live in the original image: keep their original addresses */
typedef void (*cb_fn)(void);
#define CBF(name, addr)       ((cb_fn)(uintptr_t)name)   /* CB with the function name (the function itself) */

/* loading sequence of the race cars; returns 1 if the user aborted the load */
/* 0x444220 */
int carsetup_load_all(void)
{
    int rc;

    main_poll_load_abort();
    if (g_load_abort == 0) {
        cardraw_init_session();
        main_poll_load_abort();
        if (g_load_abort == 0) {
            carsetup_set_default_constants();
            main_poll_load_abort();
            if (g_load_abort == 0 && (rc = carsetup_setup_all_cars(), rc == 0)) {
                main_poll_load_abort();
                if (g_load_abort == 0) {
                    carupd_init_time_constant();
                    main_poll_load_abort();
                    if (g_load_abort == 0)
                        return 0;
                }
            }
        }
    }
    return 1;
}

/* zeroes the race state fields +0x21c..+0x2c8 of a car */
/* 0x4442a0 */
void carsetup_reset_car_state(Car *car)
{
    int *p;
    int t;
    int i;

    p = &car->progress_total;
    *p = 0;
    car->progress_time = 0;
    car->last_node = 0;
    car->unk_228 = 0;
    t = g_frame_start;
    car->lap_recorded = 0;
    car->lap_start_time = t;
    car->speed_timer_start = 0;
    car->speed_timers[0] = 0;
    car->speed_timers[2] = 0;
    car->speed_timers[4] = 0;
    car->speed_timers[6] = 0;
    car->speed_timers[1] = 0;
    car->speed_timers[3] = 0;
    car->speed_timers[5] = 0;
    car->speed_timers[7] = 0;
    car->distance_traveled = 0.0f;
    for (i = 0; i < 8; i++) {
        p[i + 7] = 0;
        p[i + 0x18] = 0;
    }
    car->top_speed = 0.0f;
    car->place = 0;
    car->respawn_count = 0;
    car->race_state = 0;
    car->unk_2b4 = 0;
    car->unk_2b8 = 0;
    car->unk_2bc = 0;
    car->unk_2c0 = 0;
    car->unk_2c4 = 0;
    car->unk_2c8 = 0;
}

/* appends the car to the global car lists according to setup->kind (1 human, 2 AI racer, 4 traffic, 8 cop) */
/* 0x444420 */
void carsetup_register_car(Car *car)
{
    unsigned int kind;
    int n_ai;
    int idx;
    char *src;

    n_ai = g_cops_a;
    kind = car->setup->kind;
    g_car_ptrs_all[g_all_car_count] = car;
    g_car_ptrs_all_b[g_all_car_count] = car;
    g_car_ptrs_all_c[g_all_car_count] = car;
    car->car_id = g_all_car_count;
    car->flags = 0;
    car->racer_index = -1;
    g_all_car_count = g_all_car_count + 1;
    src = cardb_get_folder_name(car->setup->car_index);
    strcpy(car->folder_name, src);
    if (kind & 1) {
        n_ai = g_cops_a;
        idx = g_ai_car_base;
        car->racer_index = idx;
        car->racer_index2 = idx;
        g_car_ptrs_setup_racers[idx] = car;
        g_ai_car_base = g_ai_car_base + 1;
        car->flags |= 4;
        if (kind & 8) {
            g_car_ptrs_cops[g_num_cops] = car;
            g_car_ptrs_cop_racers[g_flag_661a84] = car;
            car->flags |= 0x20;
            g_num_cops = g_num_cops + 1;
            g_flag_661a84 = g_flag_661a84 + 1;
        } else {
            g_car_ptrs_racers[g_661a64] = car;
            g_661a64 = g_661a64 + 1;
            g_car_ptrs_racers_nontraffic[g_racers_active] = car;
            g_racers_active = g_racers_active + 1;
            car->flags |= 1;
        }
        g_cops_a = n_ai;
    }
    n_ai = g_cops_a;
    if (kind & 2) {
        g_car_ptrs_ai[n_ai] = car;
        car->flags |= 2;
        n_ai++;
        g_car_ptrs_ai_racers[g_ai_racer_count] = car;
        car->flags |= 8;
        g_ai_racer_count = g_ai_racer_count + 1;
        g_car_ptrs_racers[g_661a64] = car;
        car->flags |= 1;
        g_661a64 = g_661a64 + 1;
    }
    if (kind & 4) {
        g_car_ptrs_ai[n_ai] = car;
        car->flags |= 2;
        idx = DAT_00661a78;
        n_ai++;
        g_car_ptrs_traffic[idx] = car;
        DAT_00661a78 = idx + 1;
        car->flags |= 0x10;
    }
    if ((kind & 8) && !(kind & 1)) {
        g_car_ptrs_ai[n_ai] = car;
        car->flags |= 2;
        n_ai++;
        g_car_ptrs_cops[g_num_cops] = car;
        car->flags |= 0x20;
        g_num_cops = g_num_cops + 1;
    }
    if (rs_car_skip == car->setup->car_index && g_trackmode == 2)
        car->flags |= 0x80;
    g_cops_a = n_ai;
}

/* fills the start grid table (segment index + lateral offset), slots 3 segments apart */
/* 0x444700 */
void carsetup_build_grid_slots(void)
{
    int last;
    int i;
    int seg;
    CC_F32 double lat;

    last = g_ai_car_limit + g_ai_car_count - 1;
    for (i = 0; i <= last; i++) {
        if (g_ai_car_limit + g_ai_car_count == 2)
            seg = -1;
        else
            seg = (i - last) * 3 - 1;
        if (g_reverse_dir == 0) {
            if (seg < 0) {
                if (seg < 0)
                    seg = seg + g_track_node_count;
            } else if (g_track_node_count <= seg) {
                seg = seg - g_track_node_count;
            }
        } else {
            seg = -seg;
        }
        seg = quickrace_grid_segment(i, seg);           /* spec A13: --node */
        (((GridSlot *)&g_grid_slots))[i].segment = seg;
        if ((i & 1) == 0)
            lat = -0.5 - (double)g_track_nodes[seg].left_lane_width * 0.5;
        else
            lat = (double)g_track_nodes[seg].right_lane_width * 0.5 + 0.5;
        (((GridSlot *)&g_grid_slots))[i].lateral = (float)lat;
    }
}

/* reads grid slot: segment and offset (x = lateral, y = 0.5, z = 0), sign flipped if DAT_007c3c00 == 1 */
/* 0x444820 */
void carsetup_get_grid_slot(int slot, int *segment_out, float *pos_out)
{
    *segment_out = (((GridSlot *)&g_grid_slots))[slot].segment;
    *pos_out = (((GridSlot *)&g_grid_slots))[slot].lateral;
    pos_out[2] = 0.0f;
    pos_out[1] = 0.5f;
    if (g_loaded_flag == 1)
        ((unsigned char *)pos_out)[3] ^= 0x80;
}

/* clears the damage arrays of a car and restores the base geometry of its model */
/* 0x444880 */
void carsetup_clear_damage_state(Car *car)
{
    memclear(car->damage_a, 0x28);
    memclear(car->dummy_detached, 0x50);
    mrc_restore_base_geometry(car->model);
}

/* initializes the rigid body from the tuning, picks the start position and resets the car dynamics */
/* 0x4448d0 */
void carsetup_place_car_at_start(Car *car, int index)
{
    float pos[3];
    int seg = 0;
    CC_F32 float scale;
    int shape;
    int i;

    pos[0] = (&g_start_pos)[0];
    pos[1] = (&g_start_pos)[1];
    pos[2] = (&g_start_pos)[2];
    shape = 1;
    if (car->flags & 0x10)
        shape = 0;
    if (car->flags & 4) {
        scale = 1.0f;
        if (g_rbody_sim_flag != 0) {
            scale = DAT_0067611c;
        } else if (g_conntype == 0 && (car->flags & 0x20)) {
            scale = 1.1f;
        }
        if ((*(unsigned int *)&g_flags_d30) & 2) {
            car->setup->dims[0] = car->model->dims[0];
            car->setup->dims[1] = car->model->dims[1];
            car->setup->dims[2] = car->model->dims[2];
        }
    } else {
        scale = 1.0f;
        if (car->flags & 1)
            scale = 1.0f / DAT_00676118;
        car->setup->dims[0] = car->model->dims[0];
        car->setup->dims[1] = car->model->dims[1];
        car->setup->dims[2] = car->model->dims[2];
    }
    rbody_init(car, index, car->perf->mass * scale, car->setup->dims[0], car->setup->dims[1],
               car->setup->dims[2], shape, 0, 0.87f);
    car->is_simulated = 1;
    if ((car->flags & 4) && (car->flags & 0x20)) {
        aicop_get_slot_segment_and_offset(car, &seg, pos);
        seg = quickrace_player_segment(seg);            /* spec A13: --node */
    } else if (car->flags & 0x10) {
        seg = 100;
        pos[0] = 0.0f;
        pos[1] = 0.0f;
        pos[2] = 0.0f;
    } else if (car->flags & 0x20) {
        seg = 100;
        pos[0] = 0.0f;
        pos[1] = 0.0f;
        pos[2] = 0.0f;
    } else if (g_trackmode == 3 && g_conntype == 0 && g_lap_mode == 1) {
        seg = quickrace_player_segment(aitrack_get_start_segment());
        pos[0] = 0.0f;
        pos[1] = 0.0f;
        pos[2] = 0.0f;
    } else {
        for (i = 0; i < g_661a64; i++) {
            if (g_car_ptrs_racers[i] == car)
                carsetup_get_grid_slot((&g_start_order)[i], &seg, pos);
        }
    }
    rbody_place_on_track_node(car, seg, pos, g_reverse_dir);
    car->lap = 0;
    car->start_lap = quickrace_start_lap(car->track_pos.node);  /* 1; spec A13: --node */
    car->start_node = car->track_pos.node;
    carupd_calc_race_progress(car);
    car->unk_204 = 1.0f;
    car->heading_angle = 0;
    car->unk_20c = 0;
    car->unk_2cc = 0;
    car->unk_210 = 0x100;
    car->wrong_way_timer = 0;
    car->node_offset_1f4 = 0;
    car->lane_flag_554 = 0;
    car->accel[0] = 0.0f;
    car->accel[1] = 0.0f;
    car->accel[2] = 0.0f;
    car->ang_accel[0] = 0.0f;
    car->ang_accel[1] = 0.0f;
    car->ang_accel[2] = 0.0f;
    car->local_force[0] = 0.0f;
    car->local_force[1] = 0.0f;
    car->local_force[2] = 0.0f;
    car->local_vel[0] = 0.0f;
    car->local_vel[1] = 0.0f;
    car->local_vel[2] = 0.0f;
    car->local_ang_vel[0] = 0.0f;
    car->local_ang_vel[1] = 0.0f;
    car->local_ang_vel[2] = 0.0f;
    car->unk_2cc = 0;
    car->rpm = 0;
    car->unk_4e4 = 0;
    car->unk_4e8 = 0;
    car->flags_4ec = 0;
    car->unk_4f0 = 0;
    car->unk_4f4 = 0;
    car->unk_4f8 = 0;
    car->unk_4fc = 0;
    car->slip_lateral = 0.0f;
    car->unk_504 = 0;
    car->unk_508 = 0;
    car->unk_50c = 0;
    car->slip_front = 0.0f;
    car->slip_rear = 0.0f;
    car->wheel_longi_grip[0] = 0.0f;
    car->wheel_longi_grip[1] = 0.0f;
    car->wheel_longi_grip[3] = 0.0f;
    car->wheel_longi_grip[2] = 0.0f;
    car->wheel_surface_grip[0] = 0.0f;
    car->wheel_surface_grip[1] = 0.0f;
    car->wheel_surface_grip[3] = 0.0f;
    car->wheel_surface_grip[2] = 0.0f;
    car->unk_548 = 0.0f;
    car->unk_54c = 0.0f;
    car->unk_550 = 0.0f;
    car->speed = 0.0f;
    car->abs_speed = 0.0f;
    memclear(car->wheels, 0x140); PCLEARED_RANGE(Car, car, 0x2e8, 0x140);   /* the TrackPos of the wheels: their pointers too (R09b T11) */
    car->respawn_lock = 0;
    car->input_steer = 0;
    car->input_steer_b = 0;
    car->gear_request = 1;
    car->input_top_byte = 0;
    car->unk_44f = 0;
    memclear(&car->input_steer, 0x24);
    car->gear = 1;
    car->prev_gear = 1;
    car->throttle_accum = 0x100;
    car->wheel_skid_active[0] = 0;
    car->wheel_skid_active[1] = 0;
    car->wheel_skid_active[2] = 0;
    car->wheel_skid_active[3] = 0;
    car->effect_flag_a04 = 0;
    car->effect_flag_a05 = 0;
    car->effect_flag_a06 = 0;
    car->wheel_slip[0] = 0.0f;
    car->wheel_slip[1] = 0.0f;
    car->wheel_slip[2] = 0.0f;
    car->wheel_slip[3] = 0.0f;
    car->wheel_effect_flags[0] = 0;
    car->wheel_effect_flags[1] = 0;
    car->wheel_effect_flags[2] = 0;
    car->wheel_effect_flags[3] = 0;
    car->unk_9a4[0] = 0;
    car->unk_9a4[1] = 0;
    car->unk_9a4[2] = 0;
    car->unk_9a4[3] = 0;
    car->unk_504 = 0;
    car->unk_508 = 0;
    memclear(&car->gate_state, 4);
    memclear((char *)car + 0x5bc, 200); PCLEARED_RANGE(Car, car, 0x5bc, 200);    /* its pointers too (R09b T11) */
    memclear(&car->traffic_state, 4);
    memclear(&car->cop_ai_state, 0x34);
    memclear(&car->cop_state, 0xbc); PCLEARED_RANGE(Car, car, 0x6bc, 0xbc);
    car->effect_event_count = 0;
    memclear(car->effect_events, 0xc0);
    car->unk_838 = 0;
    car->stuck_timer = 0;
    memclear(&car->lod_level, 0x114); PCLEARED_RANGE(Car, car, 0x904, 0x114);
}

/* finds <name> in the loaded .viv, parses it as tuning text into car->perf; 0 ok, -1 fail */
/* 0x444fd0 */
int carsetup_parse_viv_tuning(Car *car, char *name)
{
    unsigned int size = 0;
    unsigned int offset = 0;
    char *src;
    char *text;

    if (archive_find_entry_wrap((unsigned int *)DAT_00661a5c, (unsigned int *)name, 0, &offset, &size) == 0)
        return -1;
    src = (char *)DAT_00661a5c + offset;
    text = mem_alloc(&DAT_00592fcc, size, 0x10);
    if (text == NULL)
        return -1;
    bcopy(src, text, size);
    cfgtbl_parse_text(car->perf, text, size, 0, car->setup->car_index);
    mem_free(text);
    return 0;
}

/* loads one car: tuning from the .viv, 3D model, start placement, AI track init; 0 ok, -1 fail */
/* 0x445090 */
int carsetup_load_car(Car *car, CarPerf *cfg, int index)
{
    char *suffix;
    int variant;
    char name[20];
    char path[260];

    if (index >= g_cdb_racer_count)
        return 0;
    carsetup_reset_car_state(car);
    car->perf = cfg;
    if (g_trackmode == 4 && (variant = car->setup->variant) != 0) {
        suffix = cardb_get_path_suffix(car->setup->car_index);
        sprintf(name, &DAT_00592fcd, suffix, variant);
    } else {
        suffix = cardb_get_path_suffix(car->setup->car_index);
        sprintf(name, &DAT_00592fd3, suffix);
    }
    sprintf(path, &DAT_00592fd7, name);
    if (carsetup_parse_viv_tuning(car, path) != 0)
        return -1;
    main_poll_load_abort();
    if ((car->flags & 0x40) == 0)
        cardyn_apply_tuning_to_car_params(car);
    main_poll_load_abort();
    if (cardraw_load_car(car, DAT_00661a5c) != 0)
        return -1;
    main_poll_load_abort();
    carsetup_place_car_at_start(car, index);
    carsetup_clear_damage_state(car);
    main_poll_load_abort();
    aitrack_init_car(car);
    return 0;
}

/* stores the per-car update callbacks (+0x580..+0x5a4); AI and remote cars get their own variants */
/* 0x4451c0 */
void carsetup_set_update_callbacks(Car *car)
{
    car->callbacks[0] = CBF(rbody_update_ground_state, 0x4f4310);
    car->callbacks[1] = CBF(replay_process_car, 0x512d00);
    car->callbacks[2] = CBF(input_apply_state_to_car, 0x460a90);
    car->callbacks[3] = CBF(standing_record_lap_result, 0x52b400);
    car->callbacks[4] = CBF(cardyn_step_physics, 0x502370);
    car->callbacks[5] = CBF(rbody_step, 0x4f64e0);
    car->callbacks[6] = CBF(rbody_integrate_position, 0x4f6850);
    car->callbacks[7] = CBF(rbody_integrate_orientation_64, 0x4f7020);
    car->callbacks[8] = CBF(collide_update_car, 0x45e2b0);
    car->callbacks[9] = CBF(carupd_update_car, 0x44ddd0);
    if (car->flags & 2) {
        car->callbacks[1] = NULL;
        car->callbacks[2] = CBF(airace_update_car, 0x4123a0);
        if (car->flags & 0x10)
            car->callbacks[2] = CBF(aitraf_update_car_ai, 0x419300);
        if (car->flags & 0x20)
            car->callbacks[2] = CBF(copbeh_update_car_state, 0x404cc0);
    }
    if (g_net_flag_7c4d40 != 0 && g_conntype > 1 && g_local_slot != car->car_id &&
        g_net_slots + g_ai_car_count > car->car_id &&
        ((*(unsigned short *)&g_is_host) == 0 || g_net_slots > car->car_id)) {
        ((unsigned char *)&car->flags)[1] |= 2;
        car->callbacks[2] = CBF(aisync_update_synced_car, 0x418020);
        car->callbacks[4] = CBF(aiphys_step_car, 0x40ff70);
        car->callbacks[6] = CBF(rbody_integrate_position_remote, 0x4f68b0);
        car->callbacks[7] = CBF(rbody_integrate_orientation_remote, 0x4f7040);
    }
    autodrive_car_setup(car);   /* spec A02: mode 1 makes the player's car an AI racer */
}

/* frees a car's renderer data and returns its second argument (used as a loop counter) */
/* 0x445350 */
int carsetup_free_car_return_arg(Car *car, int ret)
{
    cardraw_free_car(car);
    return ret;
}

/* stores the default physics tweak constants (bit patterns of floats and ints) */
/* 0x445380 */
void carsetup_set_default_constants(void)
{
    DAT_00676108 = 0x3f800000;
    DAT_00676118 = 1.0f;
    DAT_0067611c = 3.0f;
    DAT_0067610c = 0xbd23d70a;
    DAT_00676110 = 0x3e19999a;
    DAT_00676114 = 0xbb67ff58;
    (*(unsigned int *)&DAT_00676128) = 0;
    DAT_00676120 = 700;
    DAT_00676124 = 0xaf;
    (*(unsigned int *)&g_spot_height) = 0x3fc00000;
    DAT_00676130 = 0x3f7ae148;
    (*(unsigned int *)&DAT_00676134) = 0x3f5eb852;
    (*(unsigned int *)&DAT_0067613c) = 0x3bfa4fa5;
    (*(unsigned int *)&DAT_00676138) = 0x3f000000;
    DAT_00676144 = 0x41200000;
    (*(unsigned int *)&DAT_00676140) = 0x3c4ccccd;
}

/* empties the car lists: counters at 0x661a60..0x661a84 and the 0x40 byte pointer arrays */
/* 0x445440 */
void carsetup_clear_car_lists(void)
{
    g_all_car_count = 0;
    g_661a64 = 0;
    g_cops_a = 0;
    DAT_00661a6c = 0;
    g_ai_car_base = 0;
    g_ai_racer_count = 0;
    DAT_00661a78 = 0;
    g_num_cops = 0;
    g_racers_active = 0;
    g_flag_661a84 = 0;
    memclear(NFS4_BLK(g_car_ptrs_all), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_all), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_racers), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_racers), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_ai), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_ai), 0x40);
    memclear((&DAT_00661b48), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_setup_racers), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_setup_racers), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_ai_racers), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_ai_racers), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_traffic), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_traffic), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_cops), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_cops), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_racers_nontraffic), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_racers_nontraffic), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_cop_racers), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_cop_racers), 0x40);
    memclear(((char *)NFS4_BLK(DAT_00661d08p)), 8); DATA_CLEARED(NFS4_BLK(DAT_00661d08p), 8);
    memclear(((char *)NFS4_BLK(DAT_00661d10p)), 8); DATA_CLEARED(NFS4_BLK(DAT_00661d10p), 8);
    memclear(NFS4_BLK(g_car_ptrs_all_b), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_all_b), 0x40);
    memclear(NFS4_BLK(g_car_ptrs_all_c), 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_all_c), 0x40);
}

/* inserts every car's callbacks into the two callback lists with their priorities */
/* 0x445560 */
void carsetup_register_callbacks(void)
{
    Car *car;
    int i;

    for (i = 0; i < g_cdb_racer_count; i++) {
        car = g_car_ptrs_all[i];
        cblist_insert(g_sim_cblist_a, car->callbacks[0], car, 6);
        cblist_insert(g_sim_cblist_a, carupd_call_input_callback, car, 0x15);
        if ((car->flags & 8) || (car->flags & 4))
            cblist_insert(g_cblist, car->callbacks[3], car, 0x19);
        cblist_insert(g_sim_cblist_a, car->callbacks[5], car, 0x1e);
        cblist_insert(g_sim_cblist_a, car->callbacks[4], car, 0x1e);
        cblist_insert(g_sim_cblist_a, car->callbacks[8], car, 0x28);
        cblist_insert(g_sim_cblist_a, car->callbacks[9], car, 0x32);
        cblist_insert(g_cblist, car->callbacks[6], car, 0x1e);
        if (car->flags & 0x20)
            cblist_insert(g_cblist, carupd_update_aux_camera_a, car, 100);
        cblist_insert(g_cblist, carupd_update_aux_camera_b, car, 100);
        cblist_insert(g_cblist, car->callbacks[7], car, 0x1e);
    }
}

/* builds the .viv path of a car entry (setup) and loads the archive into DAT_00661a5c */
/* 0x4456e0 */
void carsetup_load_viv_archive(RacerSetup *car_entry)
{
    char path[260];
    char *suffix;
    char *folder;
    char *dir;
    char *fmt;
    int car_index;

    car_index = car_entry->car_index;
    if (((*(unsigned int *)&g_flags_d30) & 2) == 0) {
        if (-1 < car_index && car_index < 0x32) {
            cardb_build_car_dir_path(car_index, path);
            suffix = cardb_get_path_suffix(car_index);
            sprintf(path + strlen(path), &DAT_0059301d, suffix);
            goto load;
        }
        if (car_index < 500 || 599 < car_index) {
            suffix = cardb_get_path_suffix(car_index);
            folder = cardb_get_folder_name(car_index);
            dir = main_get_dir_string(4);
            fmt = &DAT_00593041;
        } else {
            suffix = cardb_get_path_suffix(car_index);
            folder = cardb_get_folder_name(car_index);
            dir = main_get_dir_string(4);
            fmt = &DAT_00593025;
        }
    } else if (DAT_007c4d34 < 0xf) {
        suffix = cardb_get_path_suffix(DAT_007c4d34 + 0x32);
        folder = cardb_get_folder_name(DAT_007c4d34 + 0x32);
        dir = main_get_dir_string(4);
        fmt = &DAT_00592fde;
    } else {
        if (0x14 < DAT_007c4d34) {
            dir = main_get_dir_string(4);
            sprintf(path, &DAT_0059300e, dir);
            goto load;
        }
        suffix = cardb_get_path_suffix(DAT_007c4d34 + 0x1e3);
        folder = cardb_get_folder_name(DAT_007c4d34 + 0x1e3);
        dir = main_get_dir_string(4);
        fmt = &DAT_00592ff2;
    }
    sprintf(path, fmt, dir, folder, suffix);
load:
    DAT_00661a5c = file_load_alloc(path, 0x10);
}

/* frees the loaded .viv archive, if any */
/* 0x445880 */
void carsetup_free_viv_archive(void)
{
    if (DAT_00661a5c != NULL) {
        mem_free(DAT_00661a5c);
        DAT_00661a5c = NULL;
    }
}

/* builds the grid, clears the lists and loads/registers every car (progress bar, damage restore) */
/* 0x4458b0 */
int carsetup_setup_all_cars(void)
{
    int i;
    int rc;
    int key;
    int serial;
    int size;
    void *data;
    CdbCar rec;
    CdbCar found;

    carsetup_build_grid_slots();
    carsetup_clear_car_lists();
    memset(NFS4_BLK(g_car_ptrs_all), 0, 0x40); DATA_CLEARED(NFS4_BLK(g_car_ptrs_all), 0x40);
    memset(g_cars, 0, sizeof(g_cars));     /* 0xad40 on i686; the moved object on x86-64 (R09b T11) */
    memset(g_carsetup_perf, 0, 0x4640);
    for (i = 0; i < g_cdb_racer_count; i++) {
        loadscr_draw_progress_bar(g_p0 + g_p1 + g_p2 + g_p3 +
                                  g_p4 + g_prog_base_5 +
                                  (float)(i * 2) * g_prog_scale / (float)(g_cdb_racer_count * 2));
        main_poll_load_abort();
        carsetup_load_viv_archive(g_racer_setups + i);
        g_cars[i].setup = g_racer_setups + i;
        carsetup_register_car(g_cars + i);
        loadscr_draw_progress_bar((float)(i * 2 + 1) * g_prog_scale / (float)(g_cdb_racer_count * 2) +
                                  (g_p0 + g_p1 + g_p2 + g_p3 +
                                   g_p4 + g_prog_base_5));
        rc = carsetup_load_car(g_car_ptrs_all[i], g_carsetup_perf + i, i);
        if (rc != 0)
            return -1;
        carsetup_free_viv_archive();
        if (g_trackmode == 4 && g_net == 0) {
            if (i == 0) {
                key = g_player_id;
                serial = g_cur_carid;
            } else {
                cdb_find_car(&g_racer_setups[i].cdb_key, NULL, 0, &found);
                serial = found.serial;
                key = g_racer_setups[i].cdb_key;
            }
            if (cdb_load_car_damage_file(key, serial, &rec, &data, &size) != 0) {
                if (size != 0)
                    mrc_apply_damage_state(g_car_ptrs_all[i]->model, (int *)data, 1.0f);
                memcpy(g_car_ptrs_all[i]->dummy_detached, rec.damage_state, 0x50);
                memcpy(g_car_ptrs_all[i]->damage_a, rec.damage_part, 0x28);
                cdb_save_tmp_file(i, data, size);
            }
        }
    }
    if (g_conntype == 1) {
        DAT_00661d10p = g_car_ptrs_all[0];
        DAT_00661d14 = g_car_ptrs_all[1];
        DAT_00661d0c = DAT_00661d14;
    } else {
        DAT_00661d10p = g_car_ptrs_all[g_local_slot];
        DAT_00661d0c = NULL;
        DAT_00661d14 = NULL;
    }
    DAT_00661d08p = DAT_00661d10p;
    cardraw_load_plate_textures();
    for (i = 0; i < g_cdb_racer_count; i++) {
        main_poll_load_abort();
        carsetup_set_update_callbacks(g_car_ptrs_all[i]);
    }
    return 0;
}

/* mirror of carsetup_register_callbacks: removes every car's callbacks, then frees the car */
/* 0x445c30 */
void carsetup_unregister_callbacks(void)
{
    int i;
    Car *car;

    for (i = 0; i < g_all_car_count; i++) {
        car = g_car_ptrs_all[i];
        cblist_remove(g_sim_cblist_a, car->callbacks[0], car);
        cblist_remove(g_sim_cblist_a, carupd_call_input_callback, car);
        if (car->flags & 1)
            cblist_remove(g_cblist, car->callbacks[3], car);
        cblist_remove(g_sim_cblist_a, car->callbacks[4], car);
        cblist_remove(g_sim_cblist_a, car->callbacks[5], car);
        cblist_remove(g_cblist, car->callbacks[6], car);
        cblist_remove(g_sim_cblist_a, car->callbacks[8], car);
        cblist_remove(g_sim_cblist_a, car->callbacks[9], car);
        if (ffb_is_active_for_car(car) != 0)
            cblist_remove(g_sim_cblist_a, ffb_update_frame, car);
        cblist_remove(g_cblist, car->callbacks[7], car);
        carsetup_free_car_return_arg(car, i);
    }
}

/* clears the lists and re-registers every car; recomputes the player pointers */
/* 0x445df0 */
void carsetup_rebuild_car_lists(void)
{
    int i;

    carsetup_clear_car_lists();
    for (i = 0; i < g_cdb_racer_count; i++)
        carsetup_register_car(g_cars + i);
    if (g_conntype == 1) {
        DAT_00661d10p = g_car_ptrs_all[0];
        DAT_00661d0c = g_car_ptrs_all[1];
    } else {
        DAT_00661d10p = g_car_ptrs_all[g_local_slot];
        DAT_00661d0c = NULL;
    }
    DAT_00661d14 = DAT_00661d0c;
    DAT_00661d08p = DAT_00661d10p;
}
