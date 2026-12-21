/* seg166: race standings (standing_*): sort/rank racers, lap and speed timers, race-over checks. */
#include "nfs4.h"
#include <stdlib.h>
#include <math.h>


/* clears the ranked list and re-sorts */
/* 0x52adf0 */
void standing_reset_and_sort(void)
{
    int i;

    for (i = 0; i < g_661a64; i++)
        (&DAT_00898ad4)[i] = 0;
    g_ranked_count = 0;
    standing_sort_racers();
}

/* qsort comparator on Car **: finished racers first (by total time), then by progress, then time */
/* 0x52ae40 */
int standing_compare_racers(int *a, int *b)
{
    Car *ca = *(Car **)a;
    Car *cb = *(Car **)b;
    int a_fin = (ca->flags & 1) && ca->race_state == 3;
    int b_fin = (cb->flags & 1) && cb->race_state == 3;

    if (a_fin && b_fin)
        return (ca->lap_start_time < cb->lap_start_time) ? -1 : 1;
    if (a_fin)
        return -1;
    if (!b_fin) {
        if (cb->progress_total < ca->progress_total)
            return -1;
        if (ca->progress_total == cb->progress_total)
            return (ca->progress_time < cb->progress_time) ? -1 : 1;
    }
    return 1;
}

/* builds the ranked list from g_car_ptrs_racers, sorts it and stores place (1-based) in each car */
/* 0x52af70 */
void standing_sort_racers(void)
{
    int i, n;
    Car *car;

    g_ranked_count = 0;
    for (i = 0; i < g_661a64; i++)
        g_car_ptrs_racers[i]->place = 0;
    n = 0;
    for (i = 0; i < g_661a64; i++) {
        car = g_car_ptrs_racers[i];
        if ((car->flags & 0x80) == 0
            && ((car->flags & 1) == 0 || car->race_state != 4)
            && ((car->flags & 4) == 0 || g_conntype < 2 || (&g_net_pending)[car->car_id] == 0))
            (&DAT_00898ad4)[n++] = car;
    }
    if (n != 0) {
        g_ranked_count = n;
        nfs4_qsort((&DAT_00898ad4), n, sizeof(Car *), (int (*)(const void *, const void *))standing_compare_racers);   /* the name reads the mirror: elements of a pointer size (R09b) */
        n = g_ranked_count;
        for (i = 0; i < n; i++)
            (&DAT_00898ad4)[i]->place = i + 1;
    }
    g_ranked_count = n;
}

/* 0x52b0a0 */
int standing_get_racer_place(Car *racer)
{
    return racer->place;
}

/* 0x52b0c0 */
int standing_get_ranked_count(void)
{
    return g_ranked_count;
}

/* BUG reproduced: the table base is 0x898acc (list - 8), so place 2 returns ranked[0] */
/* 0x52b0d0 */
Car *standing_get_racer_by_place(int place)
{
    if (1 < place)
        return (*(Car * *)PSLOT_DATA((char *)NFS4_BLK(DAT_00898acc) + place * 4));
    return NULL;
}

/* records the time (since start of the run) at which speed/distance thresholds are first reached */
/* 0x52b100 */
void standing_update_speed_timers(Car *racer)
{
    float v[3];
    CC_F32 float dist_a, dist_b;
    int speed_bits;

    v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f;
    if (racer->flags & 2) {
        standing_reset_speed_timers(racer);
        return;
    }
    if (racer->race_state != 0)
        return;
    if (!(fabs(racer->local_vel[2]) >= DAT_0059f058)) {
        racer->speed_timer_start = g_frame_tick;
        return;
    }
    /* speed thresholds are compared as integers on the float bit pattern */
    speed_bits = *(int *)&racer->local_vel[2];
    if (speed_bits >= 0x41d651ec && racer->speed_timers[0] == 0)
        racer->speed_timers[0] = g_frame_tick - racer->speed_timer_start;
    if (speed_bits >= 0x41dde76d && racer->speed_timers[1] == 0)
        racer->speed_timers[1] = g_frame_tick - racer->speed_timer_start;
    if (speed_bits >= 0x42328f5c && racer->speed_timers[2] == 0)
        racer->speed_timers[2] = g_frame_tick - racer->speed_timer_start;
    if (speed_bits >= 0x4231851f && racer->speed_timers[3] == 0)
        racer->speed_timers[3] = g_frame_tick - racer->speed_timer_start;
    dist_a = 402.3f;
    dist_b = 400.0f;
    vec3_array_scale(1, racer->local_vel, 0.03125f, v);
    racer->distance_traveled = vec3_length(v) + racer->distance_traveled;
    if (racer->distance_traveled >= dist_a && racer->speed_timers[4] == 0)
        racer->speed_timers[4] = g_frame_tick - racer->speed_timer_start;
    if (racer->distance_traveled >= dist_b && racer->speed_timers[5] == 0)
        racer->speed_timers[5] = g_frame_tick - racer->speed_timer_start;
    dist_a = 1609.3f;
    dist_b = 1000.0f;
    if (racer->distance_traveled >= dist_a && racer->speed_timers[6] == 0)
        racer->speed_timers[6] = g_frame_tick - racer->speed_timer_start;
    if (racer->distance_traveled >= dist_b) {
        if (racer->speed_timers[7] != 0)
            return;
        racer->speed_timers[7] = g_frame_tick - racer->speed_timer_start;
    }
}

/* 0x52b360 */
void standing_reset_speed_timers(Car *racer)
{
    Car *car = racer;

    car->speed_timer_start = g_frame_tick;
    car->speed_timers[0] = 0;
    car->speed_timers[2] = 0;
    car->speed_timers[4] = 0;
    car->speed_timers[6] = 0;
    car->speed_timers[1] = 0;
    car->speed_timers[3] = 0;
    car->speed_timers[5] = 0;
    car->speed_timers[7] = 0;
    car->distance_traveled = 0;
}

/* per-frame lap bookkeeping: best speed of the lap, lap times, race finish, progress counters */
/* 0x52b400 */
void standing_record_lap_result(Car *racer)
{
    int finish_blocked;
    int lead_lap_time;
    int i, count;
    int r;
    CC_F32 double penalty, cap;

    if (racer->lap_recorded < 8 && racer->lap_best_speed[racer->lap_recorded] < racer->local_vel[2]) {
        if ((racer->flags & 8) == 0) {
            racer->lap_best_speed[racer->lap_recorded] = racer->local_vel[2];
        } else {
            /* AI racers: speed capped at top_speed_cap minus a random / per-car penalty */
            if (g_conntype < 2) {
                r = nfs4_rand();
                penalty = (double)r * (double)DAT_0059f060 * (double)DAT_0059f064;
            } else {
                penalty = (double)racer->car_id * (double)DAT_0059f05c;
            }
            cap = (double)racer->perf->top_speed_cap - penalty;
            if (racer->local_vel[2] > cap)
                racer->lap_best_speed[racer->lap_recorded] = (float)cap;
            else
                racer->lap_best_speed[racer->lap_recorded] = racer->local_vel[2];
        }
        if (racer->top_speed < racer->lap_best_speed[racer->lap_recorded])
            racer->top_speed = racer->lap_best_speed[racer->lap_recorded];
    }
    if ((racer->flags & 1) && racer->lap_recorded != racer->lap && racer->race_state != 3) {
        lead_lap_time = 0;
        finish_blocked = (g_trackmode == 3 && g_lap_mode == 1);
        racer->lap_times[racer->lap_recorded] = g_frame_tick - racer->lap_start_time;
        racer->lap_start_time = g_frame_tick;
        count = g_ai_car_limit + g_ai_car_count;
        for (i = 0; i < count; i++) {
            if (g_car_ptrs_all[i]->place == 1)
                lead_lap_time = g_car_ptrs_all[i]->lap_times[racer->lap_recorded];
        }
        racer->lap_delta = racer->lap_times[racer->lap_recorded] - lead_lap_time;
        racer->lap_recorded = racer->lap;
        if (!finish_blocked && g_lap_count == racer->lap_recorded
            && (racer->flags & 0x80) == 0 && racer->race_state != 4
            && ((racer->flags & 0x200) == 0 || (racer->flags & 8) != 0)) {
            racer->race_state = 3;
            racer->progress_time = g_frame_tick;
            racer->progress_total = g_lap_count * g_track_node_count;
            racer->lap_start_time = racer->lap_start_time - g_frame_start;
            racer->sync_hold = 1;
        }
    }
    if (racer->last_node != racer->track_pos.node) {
        racer->last_node = racer->track_pos.node;
        if ((racer->flags & 1) && racer->race_state == 3)
            return;
        if ((racer->flags & 1) && racer->race_state == 4)
            return;
        racer->progress_time = g_frame_tick;
        if (racer->flags & 0x200) {
            racer->progress_total = racer->sync.seg_index;
        } else {
            int node;
            if (g_reverse_dir != 0)
                node = g_track_node_count - racer->last_node;
            else
                node = racer->last_node;
            racer->progress_total = g_track_node_count * (racer->lap_recorded - racer->start_lap) + node;
        }
    }
}

/* at race end: estimate the total time of an unfinished racer, fill missing lap times (random split) */
/* 0x52b7c0 */
void standing_finalize_racer_time(Car *racer)
{
    Car *car = racer;
    int total, remaining, missing, i, n;
    unsigned int add;
    CC_F32 float per_lap;

    if (car->progress_total < 1 || car->progress_time <= g_frame_start)
        total = 0x2a3000;
    else
        total = (g_lap_count * ((car->progress_time - g_frame_start) * g_track_node_count)) / car->progress_total;
    car->lap_start_time = total;
    remaining = car->lap_start_time;
    missing = 0;
    for (i = 0; i < g_lap_count; i++) {
        remaining -= car->lap_times[i];
        if (car->lap_times[i] == 0)
            missing++;
    }
    if (missing != 0 && remaining > 0) {
        for (i = 0; i < g_lap_count; i++) {
            if (car->lap_times[i] == 0) {
                g_rand_prod = g_lcg_state * g_rand_mult;
                g_lcg_state = g_rand_prod & 0xffff;
                add = (unsigned int)((remaining / (missing * 0x14)) * ((g_rand_prod & 0xffff00) >> 8)) >> 16;
                car->lap_start_time += add;
                car->lap_times[i] = add + remaining / missing;
            }
        }
    }
    per_lap = (float)((double)g_track_node_count * DAT_0059f068);
    car->top_speed = car->lap_best_speed[0];
    for (i = 0; i < g_lap_count; i++) {
        if ((*(unsigned int *)&car->lap_best_speed[i] & 0x7fffffff) == 0 && car->lap_times[i] != 0)
            car->lap_best_speed[i] = (float)((double)per_lap * DAT_0059f070 / (double)car->lap_times[i]);
        if (!(car->top_speed >= car->lap_best_speed[i]))
            car->top_speed = car->lap_best_speed[i];
    }
    if (g_trackmode == 3) {
        n = (car->unk_2b0 * missing) / ((g_lap_count + 1) - missing);
        for (i = 0; i < n; i++) {
            g_rand_prod = g_lcg_state * g_rand_mult;
            g_lcg_state = g_rand_prod & 0xffff;
            if ((((g_rand_prod & 0xffff00) >> 8) * 3) >> 16 == 0 && car->unk_2b0 < DAT_007c4cac - 1)
                car->unk_2b0++;
        }
        car->unk_2bc = car->lap_start_time;
    }
}

/* ends the race for every racer: unfinished ones get state 1 (humans) or are finalized (AI) */
/* 0x52bae0 */
void standing_finish_race(int state)
{
    Car *car;
    int i;
    int all_fin = 1;

    for (i = 0; i < g_ai_car_base; i++) {
        car = g_car_ptrs_setup_racers[i];
        if ((car->flags & 0x80) == 0) {
            if (car->race_state < 2 || car->race_state > 5) {
                car->race_state = 1;
                all_fin = 0;
            }
        } else {
            car->race_state = state;
        }
    }
    for (i = 0; i < g_ai_racer_count; i++) {
        car = g_car_ptrs_ai_racers[i];
        if (car->race_state < 2 || car->race_state > 5) {
            standing_finalize_racer_time(car);
            if (all_fin)
                car->race_state = 3;
            else
                car->race_state = state;
        }
    }
}

/* 1 when every non-0x80 setup racer is done (finished for 0x1c0 ticks, or flagged in the skip table) */
/* 0x52bbd0 */
int standing_check_all_human_done(void)
{
    Car *car;
    int i, special = 0, done = 0;

    for (i = 0; i < g_ai_car_base; i++) {
        car = g_car_ptrs_setup_racers[i];
        if ((car->flags & 0x80) == 0) {
            if (((car->flags & 1) && car->race_state == 3 && car->progress_time + 0x1c0 < g_frame_tick)
                || (g_conntype == 4 && (&g_net_pending)[car->car_id] != 0))
                done++;
        } else {
            special++;
        }
    }
    if (g_ai_car_base - special == done && done > 0)
        return 1;
    return 0;
}

/* 0x52bca0 */
int standing_check_all_done_clear_times(void)
{
    Car *car;
    int i, done = 0;

    for (i = 0; i < g_ai_car_base; i++) {
        car = g_car_ptrs_setup_racers[i];
        if (((car->flags & 1) && car->race_state == 3 && car->progress_time + 0x1c0 < g_frame_tick)
            || (g_conntype == 4 && (&g_net_pending)[car->car_id] != 0))
            done++;
    }
    if (g_ai_car_base == done && done > 0) {
        standing_clear_short_timers();
        return 1;
    }
    return 0;
}

/* race-over test for game mode 3 */
/* 0x52bd50 */
int standing_check_race_over_mode3(void)
{
    Car *car;
    int over = 0;
    int humans_left = 0, cops_left = 0, ai_left = 0;
    int i;

    if (g_lap_mode == 2) {
        if ((g_frame_tick & ~1) == (g_race_end_time & ~1)) {
            racesnd_play_sfx_6_or_7(1);
            for (i = 0; i < g_all_car_count; i++)
                g_car_ptrs_all[i]->sync_hold = 1;
        }
        if (g_race_end_time + 0x1c0 < g_frame_tick)
            over = 1;
    }
    if (over == 0) {
        for (i = 0; i < g_ai_car_base; i++) {
            car = g_car_ptrs_setup_racers[i];
            if (g_conntype == 4 && (&g_net_pending)[car->car_id] != 0)
                car->race_state = 1;
            if (!((car->flags & 1) && car->race_state == 4)
                && !((car->flags & 1) && car->race_state == 3 && !(g_frame_tick <= car->progress_time + 0x1c0))
                && car->race_state != 1) {
                if ((car->flags & 0x20) == 0)
                    humans_left++;
                else
                    cops_left++;
            }
        }
        if (humans_left == 0 && cops_left == 0)
            over = 1;
    }
    if (over == 0) {
        for (i = 0; i < g_ai_racer_count; i++) {
            car = g_car_ptrs_ai_racers[i];
            if (!((car->flags & 1) && car->race_state == 4)
                && !((car->flags & 1) && car->race_state == 3 && !(g_frame_tick <= car->progress_time + 0x1c0))) {
                ai_left = 1;
                break;
            }
        }
        if (humans_left == 0 && ai_left == 0 && cops_left != 0)
            over = 1;
    }
    if (over != 0) {
        for (i = 0; i < g_all_car_count; i++) {
            car = g_car_ptrs_all[i];
            if ((car->flags & 1) && car->race_state == 3) {
                car->unk_2bc = car->lap_start_time;
            } else if (!((car->flags & 1) && car->race_state == 4)) {
                if (g_lap_mode == 2)
                    car->race_state = 2;
                car->unk_2bc = (g_frame_tick - g_frame_start) - 0x1c0;
            }
        }
    }
    return over;
}

/* once per frame: test the race-over condition of the current game mode, then finish the race */
/* 0x52c020 */
void standing_check_race_over(void)
{
    int over;

    if (g_race_over == 0) {
        over = 0;
        switch (g_trackmode) {
        case 0:
        case 1:
        case 4:
            over = standing_check_all_done_clear_times();
            break;
        case 2:
            over = standing_check_all_human_done();
            break;
        case 3:
            over = standing_check_race_over_mode3();
        }
        if (over != 0) {
            g_race_over = 1;
            if (g_trackmode != 3 || (*(char *)&DAT_007c4cb3) == 0 || g_race_end_time >= g_frame_tick)
                standing_finish_race(3);
            if (g_net == 0)
                g_853b38 = g_net;
        }
    }
}

/* zeroes the 402m/400m/1609m/1000m timers when they are implausibly short */
/* 0x52c0c0 */
void standing_clear_short_timers(void)
{
    Car *car;
    int i;

    for (i = 0; i < g_ai_car_base; i++) {
        car = g_car_ptrs_setup_racers[i];
        if (car->speed_timers[4] != 0 && car->speed_timers[4] < 0x2c0)
            car->speed_timers[4] = 0;
        if (car->speed_timers[6] != 0 && car->speed_timers[6] < 0x640)
            car->speed_timers[6] = 0;
        if (car->speed_timers[5] != 0 && car->speed_timers[5] < 0x2c0)
            car->speed_timers[5] = 0;
        if (car->speed_timers[7] != 0 && car->speed_timers[7] < 0x480)
            car->speed_timers[7] = 0;
    }
}

/* 0x52c1b0 */
void standing_mark_first_racer_done(void)
{
    Car *car = g_car_ptrs_racers[0];

    car->race_state = 4;
    car->unk_2bc = (g_race_end_time - g_frame_start) + 2;
}
