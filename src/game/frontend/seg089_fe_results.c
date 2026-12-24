/* seg089: frontend race results / standings / racer sorting (fe_*). */
#include "nfs4.h"
#include "quickrace.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <strings.h>

#define RACER(list, i) (&g_fe_racers[0] + (list) * 16 + (i))

/* nonzero for a human racer on a remote machine (network race) */
/* 0x4a33e0 */
int fe_racer_is_remote_human(Car *racer)
{
    if (racer != NULL && (racer->flags & 4) != 0 && g_conntype > 1 &&
        (&g_net_pending)[racer->car_id] != 0)
        return 1;
    return 0;
}

/* race finished: add the points of the player's racer to DAT_007c4bd8 and send message 0x1a once */
/* 0x4a3430 */
void fe_award_race_points(void)
{
    int pos = 8;
    int cls = 0;
    int award = 0;
    int i;
    Car *racer;
    unsigned int mode;

    racer = fe_find_racer_by_id(0, g_local_slot);
    if (racer == NULL)
        return;
    if (g_d651c != 2)
        return;
    mode = (*(unsigned int *)&g_trackmode);
    if (mode == 0) {
        pos = racer->place - 1;
        if (pos <= 7 && pos >= 0) {
            if (g_ai_car_count == 0) {
                cls = g_d651c;
            } else if (g_opt_d10 == 0) {
                cls = g_opt_d10;
            } else if (g_opt_d10 == 1) {
                cls = g_opt_d10;
            } else {
                cls = g_d651c;
            }
            DAT_007c4bd8 = ((*(int *)((char *)&DAT_005b8808 + 4 * (pos) + 0x20 * (cls))));
        }
    } else if (mode == 1) {
        pos = racer->place - 1;
        if (pos <= 7 && pos >= 0) {
            if (g_opt_c9c == 2)
                cls = g_opt_c9c;
            else if (g_opt_c9c == 1)
                cls = g_opt_c9c;
            else
                cls = 0;
            DAT_007c4bd8 = DAT_007c4bd8 + ((*(int *)((char *)&DAT_005b8868 + 4 * (pos) + 0x20 * (cls))));
            if ((*(unsigned int *)&g_track) == (*(unsigned int *)((char *)&g_ko_tab_cmp + g_opt_c9c * 0xa8))) {
                fe_sort_racers(0, 4, 1);
                for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
                    if (fe_get_sorted_racer(0, i, 0, 0) == racer) {
                        DAT_007c4bd8 = DAT_007c4bd8 + ((*(int *)((char *)&DAT_005b88c8 + 4 * (i) + 0x20 * (cls))));
                        break;
                    }
                }
                pos = i;
            }
        }
    } else if (mode == 2) {
        pos = g_ko_ev_b - 1;
        if (pos <= 7 && pos >= 0) {
            if (g_ko_ev_b != 0) {
                if (g_opt_c9c == 2)
                    cls = g_opt_c9c;
                else if (g_opt_c9c == 1)
                    cls = g_opt_c9c;
                else
                    cls = 0;
                if (racer->race_state == 3 && pos == 6)
                    pos++;
                if ((racer->race_state == 2 && rs_car_skip != racer->setup->car_index) ||
                    (racer->race_state == 3 && pos == 7))
                    DAT_007c4bd8 = ((*(int *)((char *)&DAT_005b8928 + 4 * (pos) + 0x20 * (cls))));
            }
        }
    }
    if (mode == 0) {
        award = 1;
    } else if (mode == 1) {
        if ((*(unsigned int *)&g_track) == (*(unsigned int *)((char *)&g_ko_tab_cmp + g_opt_c9c * 0xa8)))
            award = 1;
    } else if (mode == 2) {
        if (racer->race_state == 2 && rs_car_skip != racer->setup->car_index)
            award = 1;
        if (racer->race_state == 3 && pos == 7)
            award = 1;
    }
    if (award && DAT_007c4bdc == 0) {
        (*(int *)&g_payload) = 2;
        DAT_007c4bdc = 1;
        if (DAT_007c4bd8 > 0x7fff)
            DAT_007c4bd8 = DAT_007c4bd8 & 0x7fff;
        g_payname = (short)DAT_007c4bd8;
        npsq_post_command(0x1a, (unsigned int *)((int *)&g_payload), 0);
    }
}

/* clear the per-race score tables */
/* 0x4a37d0 */
void fe_clear_race_tables(void)
{
    memclear(((char *)&g_ko_ev_b), 0x42);
    memclear(((char *)&g_ko_ev_a), 0x62);
    memclear(((char *)&DAT_007c4bd8), 8);
}

/* mode 4 (career circuit): scores into the tier record, trophy/unlock bookkeeping, saves car and tier */
/* 0x4a3810 */
void fe_update_race_results_mode4(void)
{
    CdbCar car;
    CdbTier tier;
    CdbTierDef tdef;
    CdbCircDef circ;
    CdbTrophy trophy;
    CdbPlayer player;
    CdbUnlocked unl;
    int sums[3];
    int max_out;
    int i, j, slot, free_slot, outcome, win, res, all_done, code;
    int key_a = -1, key_b = -1;
    Car *racer;

#define CIRC_SCORE(k) (*(float *)((char *)&circ + 0x20 + (k) * 4))
    cdb_clear_pending_state();
    if (raceres_peek_flag_0x10() != 0) {
        for (i = 1; i < g_cdb_racer_count; i++) {
            if (g_fe_racers[0].place < g_fe_racers[i].place)
                g_fe_racers[i].place--;
        }
        g_fe_racers[0].place = g_cdb_racer_count;
        for (i = 0; i < g_cdb_racer_count; i++)
            g_fe_racers[i].lap_start_time = g_fe_racers[i].place * 0x3c;
    }
    res = cdb_find_car(&g_player_id, &g_cur_carid, 0, &car);
    res = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    res = cdb_find_tierdef(&tier.tierdef_id, 0, &tdef);
    res = cdb_find_circdef(&tdef.circdef_ids[tier.current_circuit], 0, &circ);
    free_slot = cdb_find_free_tier_slot(&tier);
    if (circ.kind == 0)
        fe_update_points_mode1(1);
    else if (circ.kind == 1)
        fe_update_points_mode2();
    fe_sort_racers(0, 1, 0);
    for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        tier.cells[racer->setup->slot_index + tier.current_circuit * 0x80 + free_slot * 0x10] = i;
    }
    if (tier.cells[tier.current_circuit * 0x80 + free_slot * 0x10] == 0)
        car.stat_values[0]++;
    else if (tier.cells[free_slot * 0x10 + tier.current_circuit * 0x80] == 1)
        car.stat_values[1]++;
    else if (tier.cells[tier.current_circuit * 0x80 + free_slot * 0x10] == 2)
        car.stat_values[2]++;
    else
        car.stat_values[3]++;
    cdb_put_car(&car);
    memcpy((char *)&tier + 0xa0c, &g_backup_hdr, 0x18a4);
    free_slot = cdb_find_free_tier_slot(&tier);
    outcome = 0;
    win = 0;
    if (circ.kind == 2) {
        cdb_sum_tier_scores(&tier, tier.current_circuit, sums, &max_out, -1);
        win = 1;
        if (circ.event_count / 2 + 1 > sums[0]) {
            if (circ.event_count / 2 + 1 <= sums[2])
                outcome = circ.kind;
        } else {
            outcome = 1;
            win = 0;
        }
        if (outcome != 0) {
            res = cdb_record_trophy_result(g_player_id, g_tier_id, tier.current_circuit,
                                           car.car_id, outcome != 1, 50000.0f);
            cdb_set_pending_ab(tier.current_circuit, outcome != 1);
        }
    } else if (free_slot == -1 || (circ.kind == 1 && g_t_c1a == 0)) {
        outcome = 1;
        if (circ.kind == 1) {
            if (free_slot == -1) {
                if (g_t_c1a == 0)
                    win = 1;
                else
                    win = 0;
            } else {
                win = circ.event_count - (free_slot - 1);
            }
        } else {
            res = cdb_rank_tier_score(&tier, tier.current_circuit, 0, &win);
        }
        res = cdb_record_trophy_result_simple(g_player_id, g_tier_id, tier.current_circuit,
                                              car.car_id, win, CIRC_SCORE(win));
    }
    if (outcome != 0) {
        res = cdb_purge_tier_entities(&tier);
        if (win == 0 && cdb_map_scaled_value_to_code(&circ) != 0) {
            cdb_find_player(&g_player_id, 0, &player);
            code = cdb_map_scaled_value_to_code(&circ);
            cdb_create_car_record(&player, code, &car);
            cdb_set_pending_f(car.serial);
        } else {
            if (cdb_map_type2_value_to_code(&circ) == -1) {
                cdb_set_pending_ab(tier.current_circuit, win);
                career_adjust_career_value(g_player_id, CIRC_SCORE(win));
                evpanel_update_cash_text();
            }
        }
        cdb_set_pending_cd(key_a, key_b);
        i = 0;
        res = cdb_find_tierdef(NULL, i, &tdef);
        all_done = 1;
        while (res != 0) {
            if (tdef.id != g_last_tier) {
                res = cdb_find_trophy(&g_player_id, &tdef.id, 0, &trophy);
                if (res == 0) {
                    all_done = 0;
                    break;
                }
                for (j = 0; j < tdef.circuit_count; j++) {
                    slot = cdb_get_trophy_clamped_value(g_player_id, tdef.id, j);
                    if (slot != 0) {
                        all_done = 0;
                        break;
                    }
                }
            }
            i++;
            res = cdb_find_tierdef(NULL, i, &tdef);
        }
        if (all_done != 0) {
            res = cdb_find_unlocked(&g_player_id, &g_last_tier, 0, &unl);
            if (res == 0) {
                unl.player_id = g_player_id;
                unl.tierdef_id = g_last_tier;
                cdb_put_unlocked(&unl);
                career_build_event_list(2);
            }
        }
        tier.current_circuit = -1;
    }
    cdb_put_tier(&tier);
}

/* mode 1 (championship points): per-slot points and totals from the sorted racers */
/* 0x4a3e20 */
void fe_update_points_mode1(int force)
{
    short i;
    int j, cls;
    short rank;
    Car *racer;
    short v;

    if (force != 0 || raceres_peek_flag_0x10() == 0) {
        fe_sort_racers(0, 1, 0);
        for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
            racer = fe_get_sorted_racer(0, i, 0, 0);
            if (racer != NULL) {
                if (g_d651c == 2) {
                    cls = 0;
                    if (g_opt_c9c == 2)
                        cls = 2;
                    else if (g_opt_c9c == 1)
                        cls = 1;
                    v = (*(short *)((char *)&DAT_005b8868 + cls * 0x20 + i * 4));
                } else {
                    v = (*(short *)((char *)&DAT_005b87f8 + i * 2));
                }
                (&g_t_c5c)[racer->setup->slot_index] = v;
                (&g_t_c7c)[racer->setup->slot_index] += v;
            }
        }
        memclear(((char *)&g_t_c3c), 0x20);
        fe_sort_racers(0, 1, 1);
        rank = 0;
        for (j = 0; j < 9; j++) {
            racer = fe_get_sorted_racer(0, j, 0, 0);
            if (racer != NULL) {
                (&g_t_c3c)[racer->setup->slot_index] = rank;
                rank++;
            }
        }
        if (raceres_can_continue() != 0)
            g_ko_ev_a++;
    }
}

/* mode 2: the last racer is eliminated; rank the others */
/* 0x4a3fc0 */
void fe_update_points_mode2(void)
{
    Car *racer;
    short rank;
    int j;

    fe_sort_racers(0, 1, 1);
    racer = fe_get_sorted_racer(0, 0, 0x20, 2);
    if (racer != NULL && (&g_fe_racer_count)[0] > 1) {
        (&g_t_c1a)[racer->setup->slot_index] = 0;
        racer->race_state = 2;
    }
    memclear(((char *)&g_t_bfa), 0x20);
    fe_sort_racers(0, 1, 1);
    rank = 0;
    for (j = 0; j < 9; j++) {
        racer = fe_get_sorted_racer(0, j, 0, 0);
        if (racer != NULL && ((racer->flags & 8) == 0 || (&g_t_c1a)[racer->setup->slot_index] != 0)) {
            (&g_t_bfa)[racer->setup->slot_index] = rank;
            rank++;
        }
    }
    g_ko_ev_b++;
}

/* mode 3 (cop chase): set the racers' states, the result code DAT_0074140c and the best-time table */
/* 0x4a40d0 */
void fe_update_race_standings(void)
{
    Car *car;
    Car *c0;
    int any = 0;
    int i, st, t, n3, better, cls;
    int *rec;

    if (g_conntype == 0) {
        for (i = 0; i < g_661a64; i++) {
            if ((unsigned int)(g_car_ptrs_racers[i]->race_state - 2) > 3)
                any = 1;
        }
        if (any != 0 && g_sim_net_quit == 0) {
            for (i = 0; i < g_all_car_count; i++)
                g_car_ptrs_all[i]->race_state = 1;
            return;
        }
        if (g_lap_mode == 1) {
            car = g_car_ptrs_racers[0];
            if (any != 0)
                car->unk_2bc = (g_frame_tick - g_frame_start) + 2;
            t = car->unk_2bc;
            if (g_race_end_time - g_frame_start < t) {
                car->race_state = 6;
                st = 7;
            } else {
                st = 6;
                car->race_state = 4;
            }
            for (i = 0; i < g_num_cops; i++) {
                car = g_car_ptrs_cops[i];
                if (car != NULL) {
                    car->race_state = st;
                    car->unk_2bc = t;
                }
            }
        }
        g_hp_stage = 1;
        if (g_racers_active == 0) {
            if (g_flag_661a84 != 0) {
                car = g_car_ptrs_cop_racers[0];
                g_hp_stage = 2;
                if (car->race_state == 6) {
                    g_hp_stage = 3;
                } else if (g_lap_mode != 1) {
                    t = car->unk_2bc;
                    n3 = 0;
                    for (i = 0; i < g_661a64; i++) {
                        if (g_car_ptrs_racers[i]->race_state == 3)
                            n3++;
                    }
                    if (n3 == 0) {
                        g_hp_stage = 3;
                        for (i = 0; i < g_num_cops; i++) {
                            car = g_car_ptrs_cops[i];
                            car->race_state = 7;
                            car->unk_2bc = t;
                        }
                    }
                }
            }
        } else {
            car = g_car_ptrs_racers_nontraffic[0];
            if (car->race_state == 6 || (car->race_state == 3 && car->place == 1))
                g_hp_stage = 7;
            else
                g_hp_stage = 6;
        }
        if (g_lap_mode == 1) {
            better = 0;
            cls = g_flag_661a84 > 0 ? 1 : 0;
            rec = (int *)((char *)((char *)&g_hp_table + cls * 0x17c + (*(unsigned int *)&g_track) * 0x14));
            c0 = g_car_ptrs_all[0];
            if (c0 != NULL) {
                t = rec[1];
                if (cls != 0) {
                    if (t == 0)
                        t = 100000;
                    if (c0->unk_2bc < t)
                        better = 1;
                } else {
                    if (c0->unk_2bc > t)
                        better = 1;
                }
                if (better) {
                    strncpy((char *)(rec + 2), c0->setup->name, 0xb);
                    rec[1] = c0->unk_2bc;
                    *(int **)PSLOT_DATA(rec) = cardb_get_id_ptr(c0->setup->car_index);   /* +0: pointer to the car id (slot); rec: in the data block */
                }
            }
        }
    }
}

/* number of tiers (0..2) whose two unlock masks have all 7 low bits set */
/* 0x4a4470 */
int fe_count_full_tiers(void)
{
    int n = 0;
    int i;

    for (i = 0; i <= 2; i++) {
        if (((*(unsigned int *)((char *)&g_s_mask_4818 + i * 4)) & 0x7f) == 0x7f && ((*(unsigned int *)((char *)&g_s_mask_4824 + i * 4)) & 0x7f) == 0x7f)
            n++;
    }
    return n;
}

/* n = 1/2/3: set bit 8/0x10/0x20 of the unlock flags; returns 0xf0 (unlock message) or 0 */
/* 0x4a44d0 */
int fe_set_tier_unlock_flag(unsigned int n)
{
    int code = 0;

    if (n < 2) {
        if (n == 1) {
            code = 0xf0;
            DAT_007c480c |= 0x08;
        }
    } else if (n <= 2) {
        code = 0xf0;
        DAT_007c480c |= 0x10;
    } else if (n == 3) {
        code = 0xf0;
        DAT_007c480c |= 0x20;
    }
    return code;
}

/* set the unlock bits earned by the race (per mode); returns the message code 0xf0/0xf1/0x122/0x123 */
/* 0x4a4540 */
int fe_check_race_unlocks(void)
{
    int last = (g_conntype == 1) ? 1 : 0;
    int code = 0;
    int i, j, id, slot, before, after;
    unsigned int bit;
    Car *racer;
    Car *peek;
    int sc_a, sc_b, sc_c;

    fe_sort_racers(0, 0, 0);
    for (i = 0; i <= last; i++) {
        id = g_local_slot + i;
        switch ((*(unsigned int *)&g_trackmode)) {
        case 1:
            racer = fe_find_racer_by_id(0, id);
            if (racer == NULL)
                break;
            if ((*(unsigned int *)&g_track) != (*(unsigned int *)((char *)&g_ko_tab_cmp + g_opt_c9c * 0xa8)))
                break;
            peek = fe_peek_sorted_racer(0, 0, 4, 1, 0, 0);
            sc_c = 0;
            sc_a = 0;
            sc_b = 0;
            fe_get_racer_scores(peek, &sc_a, &sc_b);
            fe_get_racer_scores(racer, &sc_a, &sc_c);
            if (sc_c < sc_b)
                break;
            if ((unsigned int)g_opt_c9c == 0) {
                /* only the lowest bit */
            } else if ((unsigned int)g_opt_c9c == 1) {
                if ((DAT_007c480c & 2) == 0) {
                    DAT_007c480c |= 2;
                    code = (code == 0) ? 0xf0 : 0xf1;
                }
            } else if ((unsigned int)g_opt_c9c == 2) {
                if ((DAT_007c480c & 4) == 0) {
                    DAT_007c480c |= 4;
                    code = (code == 0) ? 0xf0 : 0xf1;
                }
                if ((DAT_007c480c & 2) == 0) {
                    DAT_007c480c |= 2;
                    code = (code == 0) ? 0xf0 : 0xf1;
                }
            } else {
                break;
            }
            if ((DAT_007c480c & 1) == 0) {
                DAT_007c480c |= 1;
                code = (code == 0) ? 0xf0 : 0xf1;
            }
            break;
        case 2:
            racer = fe_find_racer_by_id(0, id);
            if (racer == NULL)
                break;
            if ((*(unsigned int *)&g_track) != (*(unsigned int *)((char *)&g_hp_tab_a + g_opt_c9c * 0xc4)))
                break;
            if (racer->race_state == 2)
                break;
            for (j = 0; j < g_opt_c9c + 1; j++) {
                slot = (*(int *)((char *)&g_hp_tab_a + j * 0xc4));
                ui_list_enable_slot(slot);
                if (((1 << (slot & 0x1f)) &g_s_mask_4810) == 0) {
                    g_s_mask_4810 |= 1 << (slot & 0x1f);
                    code = (code == 0) ? 0x122 : 0x123;
                }
            }
            break;
        case 3:
            if (g_hp_mode == 0 && g_conntype == 0) {
                before = fe_count_full_tiers();
                bit = 1u << ((*(unsigned int *)&g_track) & 0x1f);
                if (g_hp_stage == 3)
                    (*(unsigned int *)((char *)&g_s_mask_4818 + g_pursuit * 4)) |= bit;
                else if (g_hp_stage == 7)
                    (*(unsigned int *)((char *)&g_s_mask_4824 + g_pursuit * 4)) |= bit;
                after = fe_count_full_tiers();
                if (before < after)
                    code = fe_set_tier_unlock_flag(after);
            }
            break;
        case 4:
            results_process_career_progress();
            break;
        }
    }
    return code;
}

/* copy the racers with role bit 0 (and not remote humans) into dst; count */
/* 0x4a4850 */
void fe_collect_active_racers(void *dst, int *count)
{
    int i;

    *count = 0;
    for (i = 0; i < g_all_car_count; i++) {
        if ((g_car_ptrs_all[i]->flags & 1) != 0 && fe_racer_is_remote_human(g_car_ptrs_all[i]) == 0) {
            PCOPY(Car, (char *)dst + *count * PSIZE(Car), g_car_ptrs_all[i]);
            (*count)++;
        }
    }
}

/* same for the cops (role bit 0x20) */
/* 0x4a4900 */
void fe_collect_racers_flag20(void *dst, int *count)
{
    int i;

    *count = 0;
    for (i = 0; i < g_all_car_count; i++) {
        if ((g_car_ptrs_all[i]->flags & 0x20) != 0 && fe_racer_is_remote_human(g_car_ptrs_all[i]) == 0) {
            PCOPY(Car, (char *)dst + *count * PSIZE(Car), g_car_ptrs_all[i]);
            (*count)++;
        }
    }
}

/* final ordering: mode 2 marks eliminated racers, then lap_start_time is renumbered and place assigned */
/* 0x4a49b0 */
void fe_assign_final_positions(void)
{
    Car *racer = NULL;
    Car *r1 = NULL, *r2 = NULL, *r3 = NULL;
    int i, t, rank;

    if ((*(unsigned int *)&g_trackmode) == 2) {
        fe_sort_racers(0, 1, 1);
        for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
            racer = fe_get_sorted_racer(0, i, 0, 0);
            if (racer != NULL && (racer->flags & 0x80) != 0)
                racer->race_state = 2;
        }
    }
    fe_sort_racers(0, 1, 1);
    racer = fe_get_sorted_racer(0, 0, 0x20, 2);
    if (racer != NULL) {
        t = racer->lap_start_time + 0x3c;
        for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
            r2 = fe_get_sorted_racer(0, i, 0x10, 2);
            if (r2 != NULL) {
                t++;
                r2->lap_start_time = t;
            }
        }
        for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
            r3 = fe_get_sorted_racer(0, i, 0x10, 4);
            if (r3 != NULL) {
                t++;
                r3->lap_start_time = t;
            }
        }
    }
    fe_sort_racers(0, 1, 0);
    rank = 1;
    for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
        r1 = fe_get_sorted_racer(0, i, 0, 0);
        if (r1 != NULL)
            r1->place = rank;
        rank++;
    }
}

/* top level: collect, sort, per-mode scoring, unlocks, speech/records, points message */
/* 0x4a4b50 */
void fe_process_race_results(void)
{
    if (g_net == 0) {
        netsync_broadcast_final_car_data();
        results_clear_speech_flags();
        memclear(&g_hp_stage, 8);
        if ((*(unsigned int *)&g_trackmode) == 3)
            fe_update_race_standings();
        fe_collect_active_racers(&g_fe_racers, &(&g_fe_racer_count)[0]);
        fe_collect_racers_flag20(RACER(1, 0), &(&g_fe_racer_count)[1]);
        fe_sort_racers(0, 0, 0);
        fe_sort_racers(1, 0, 0);
        fe_assign_final_positions();
        if ((*(unsigned int *)&g_trackmode) == 1)
            fe_update_points_mode1(0);
        else if ((*(unsigned int *)&g_trackmode) == 2)
            fe_update_points_mode2();
        else if ((*(unsigned int *)&g_trackmode) == 4)
            fe_update_race_results_mode4();
        if (quickrace_active()) {               /* spec A13: a race of the command line unlocks and records nothing */
            g_msg_id = 0;
            if (raceres_peek_flag_0x10() == 0) {
                results_queue_speech_for_player(0);
                if (g_conntype == 1)
                    results_queue_speech_for_player(1);
            }
            return;
        }
        g_msg_id = fe_check_race_unlocks();
        results_clear_new_record_flags();
        if (raceres_peek_flag_0x10() == 0) {
            if ((*(unsigned int *)&g_trackmode) != 3)
                results_flag_record_speech();
            results_queue_speech_for_player(0);
            if (g_conntype == 1)
                results_queue_speech_for_player(1);
        }
        results_save_records();
        if (raceres_peek_flag_0x10() == 0)
            fe_award_race_points();
    }
}

/* racer of list `list` whose id (+0x1e8) equals `id`, or NULL */
/* 0x4a4c50 */
Car *fe_find_racer_by_id(int list, int id)
{
    int i;

    for (i = 0; i < (&g_fe_racer_count)[list]; i++) {
        if (RACER(list, i)->car_id == id)
            return RACER(list, i);
    }
    return NULL;
}

/* points of the mode-1 final-position bonus table for this racer (0 when not found) */
/* 0x4a4d10 */
void fe_get_racer_bonus_points(Car *racer, int *out)
{
    int cls = 0;
    int i;

    if (racer != NULL) {
        if (g_opt_c9c == 2 || g_opt_c9c == 1)
            cls = g_opt_c9c;
        *out = 0;
        fe_sort_racers(0, 4, 1);
        for (i = 0; i < (&g_fe_racer_count)[0]; i++) {
            if (fe_get_sorted_racer(0, i, 0, 0) == racer) {
                *out = ((*(int *)((char *)&DAT_005b88c8 + 4 * (i) + 0x20 * (cls))));
                break;
            }
        }
    }
}

/* points for the racer's place (1..8) */
/* 0x4a4db0 */
void fe_get_position_points(Car *racer, int *out)
{
    int pos, cls, v;

    if (racer != NULL) {
        pos = *(int *)((char *)racer + 0x2a4) - 1;
        if (pos <= 7 && pos >= 0) {
            if (g_d651c == 2) {
                cls = g_d651c;
                if (g_ai_car_count != 0 && (g_opt_d10 == 0 || g_opt_d10 == 1))
                    cls = g_opt_d10;
                v = ((*(int *)((char *)&DAT_005b8808 + 4 * (pos) + 0x20 * (cls))));
            } else {
                v = (*(short *)((char *)&DAT_005b87f8 + pos * 2));
            }
            *out = v;
        }
    }
}

/* per-slot score and total of the racer */
/* 0x4a4e40 */
void fe_get_racer_scores(Car *racer, int *a, int *b)
{
    if (racer != NULL) {
        *a = (&g_t_c5c)[racer->setup->slot_index];
        *b = (&g_t_c7c)[racer->setup->slot_index];
    }
}

/* copy the racer's name ("" for NULL) */
/* 0x4a4e90 */
void fe_get_racer_name(Car *racer, char *out)
{
    *out = '\0';
    if (racer != NULL)
        strcpy(out, g_racer_setups[racer->car_id].name);
}

/* copy the ordinal text of the racer's place */
/* 0x4a4ef0 */
void fe_get_position_text(Car *racer, char *out)
{
    char *s;

    s = text_get(*(int *)((char *)racer + 0x2a4) + 0x23a);
    strcpy(out, s);
}

/* copy the display name of the racer's car */
/* 0x4a4f40 */
void fe_get_racer_car_name(Car *racer, char *out)
{
    *out = '\0';
    if (racer != NULL)
        strcpy(out, cardb_get_display_name(g_racer_setups[racer->car_id].car_index));
}

/* copy car string 0 of the racer's car */
/* 0x4a4fb0 */
void fe_get_racer_car_info0(Car *racer, char *out)
{
    *out = '\0';
    if (racer != NULL)
        strcpy(out, cardb_get_string(g_racer_setups[racer->car_id].car_index, 0));
}

/* copy car string 1 of the racer's car */
/* 0x4a5020 */
void fe_get_racer_car_info1(Car *racer, char *out)
{
    *out = '\0';
    if (racer != NULL)
        strcpy(out, cardb_get_string(g_racer_setups[racer->car_id].car_index, 1));
}

/* "%5.2f %s": top speed converted to mph/kph with the unit text, or "---" when <= 1 */
/* 0x4a5090 */
void fe_format_racer_float_unit(Car *racer, char *out)
{
    CC_F32 float speed;
    char *unit;
    char *fmt;
    CC_F32 float k;

    speed = *(float *)((char *)racer + 0x29c);
    if (speed <= 1.0f) {
        sprintf(out, &DAT_00597d6b);
        return;
    }
    if (rs_cam_cfg == 2 || rs_cam_cfg == 3 || (rs_cam_cfg == 4 && g_lang != 0)) {
        unit = text_get(0x387);
        fmt = &DAT_00597d6f;
        k = DAT_00597d83;
    } else {
        unit = text_get(0x386);
        fmt = &DAT_00597d78;
        k = DAT_00597d87;
    }
    sprintf(out, fmt, (double)speed * (double)k, unit);
}

/* does the racer pass the filter `mask` (bits 1/2/4/8: role flags, 0x10/0x20: state ==/!= state) */
/* 0x4a5140 */
unsigned int fe_racer_filter_match(Car *racer, unsigned int mask, unsigned int state)
{
    if ((mask & 4) != 0 && (racer->flags & 2) == 0)
        return 0;
    if ((mask & 8) != 0 && (racer->flags & 4) == 0)
        return 0;
    if ((mask & 1) != 0 && (racer->flags & 2) != 0)
        return 0;
    if ((mask & 2) != 0 && (racer->flags & 4) != 0)
        return 0;
    if ((mask & 0x10) != 0 && racer->race_state != state)
        return 0;
    if ((mask & 0x20) != 0 && racer->race_state == state)
        return racer->race_state ^ state;   /* 0 */
    return 1;
}

/* qsort comparator on Car ** by key DAT_005b8988, tie-broken by lap_start_time */
/* 0x4a5220 */
int fe_racer_compare(int *a, int *b)
{
    char *ra = *(char **)a;
    char *rb = *(char **)b;
    int res = 0;

#define IF(f) (*(int *)(ra + (f)))
#define IG(f) (*(int *)(rb + (f)))
#define CMP3(f) do { if (IF(f) < IG(f)) res = -1; if (IF(f) > IG(f)) res = 1; if (IF(f) == IG(f)) res = 0; } while (0)
#define SLOT(r) (*(int *)(*(char **)PSLOT(Car, r, 0x218) + 0x68))
    switch (DAT_005b8988) {
    case 1:
        CMP3(0x230);
        break;
    case 2:
        if (*(float *)(ra + 0x29c) < *(float *)(rb + 0x29c))
            res = -1;
        if (*(float *)(ra + 0x29c) > *(float *)(rb + 0x29c))
            res = 1;
        if (*(float *)(ra + 0x29c) == *(float *)(rb + 0x29c))
            res = 0;
        break;
    case 3:
        if ((&g_t_c5c)[SLOT(ra)] < (&g_t_c5c)[SLOT(rb)])
            res = -1;
        if ((&g_t_c5c)[SLOT(ra)] > (&g_t_c5c)[SLOT(rb)])
            res = 1;
        if ((&g_t_c5c)[SLOT(ra)] == (&g_t_c5c)[SLOT(rb)])
            res = 0;
        if (res == 0) {
            if ((*(unsigned char *)(ra + 0x1f8) & 4) != 0 && (*(unsigned char *)(rb + 0x1f8) & 4) == 0)
                res = 1;
            if ((*(unsigned char *)(ra + 0x1f8) & 4) == 0 && (*(unsigned char *)(rb + 0x1f8) & 4) != 0)
                res = -1;
        }
        break;
    case 4:
        if ((&g_t_c7c)[SLOT(ra)] < (&g_t_c7c)[SLOT(rb)])
            res = -1;
        if ((&g_t_c7c)[SLOT(ra)] > (&g_t_c7c)[SLOT(rb)])
            res = 1;
        if ((&g_t_c7c)[SLOT(ra)] == (&g_t_c7c)[SLOT(rb)])
            res = 0;
        if (res == 0) {
            if ((*(unsigned char *)(ra + 0x1f8) & 4) != 0 && (*(unsigned char *)(rb + 0x1f8) & 4) == 0)
                res = 1;
            if ((*(unsigned char *)(ra + 0x1f8) & 4) == 0 && (*(unsigned char *)(rb + 0x1f8) & 4) != 0)
                res = -1;
        }
        break;
    case 5:
        if (IF(0x2b4) < IG(0x2b4))
            res = -1;
        if (IF(0x2b4) > IG(0x2b4))
            res = 1;
        if (IF(0x2b4) == IG(0x2b4))
            res = 0;
        break;
    case 6:
        if (IF(0x2b0) < IG(0x2b0))
            res = -1;
        if (IF(0x2b0) > IG(0x2b0))
            res = 1;
        if (IF(0x2b0) == IG(0x2b0))
            res = 0;
        break;
    case 7:
        if (IG(0x2bc) == 0 || IF(0x2bc) == 0) {
            if (IF(0x2bc) != 0) {
                res = -1;
            } else if (IG(0x2bc) != 0) {
                res = 1;
            } else {
                if (IF(0x2b4) < IG(0x2b4))
                    res = 1;
                if (IF(0x2b4) > IG(0x2b4))
                    res = -1;
                if (IF(0x2b4) == IG(0x2b4))
                    res = 0;
            }
        } else {
            if (IF(0x2bc) < IG(0x2bc))
                res = -1;
            if (IF(0x2bc) > IG(0x2bc))
                res = 1;
            if (IF(0x2bc) == IG(0x2bc))
                res = 0;
        }
        break;
    case 8:
        res = nfs4_stricmp(*(char **)PSLOT(Car, ra, 0x218), *(char **)PSLOT(Car, rb, 0x218));
        break;
    }
    if (DAT_00741414 == 1)
        res = -res;
    if (res == 0) {
        if (IF(0x230) < IG(0x230))
            res = -1;
        if (IF(0x230) > IG(0x230))
            res = 1;
        if (IF(0x230) == IG(0x230))
            res = 0;
    }
    return res;
}

/* sort the 16 racers of `list` by `key`/`mode` (qsort with fe_racer_compare), store the index order */
/* 0x4a5700 */
void fe_sort_racers(int list, int key, int mode)
{
    Car *arr[16];
    int i;
    short j;

    for (i = 0; i < 16; i++) {
        (&g_fe_racer_order)[list * 16 + i] = (short)0xffff;
        arr[i] = RACER(list, i);
    }
    DAT_005b8988 = key;
    DAT_00741414 = mode;
    nfs4_qsort(arr, (&g_fe_racer_count)[list], sizeof(Car *), (int (*)(const void *, const void *))(uintptr_t)fe_racer_compare);
    for (i = 0; i < (&g_fe_racer_count)[list]; i++) {
        for (j = 0; j < (&g_fe_racer_count)[list]; j++) {
            if (RACER(list, j) == arr[i])
                (&g_fe_racer_order)[list * 16 + i] = j;
        }
    }
}

/* index-th racer of the sorted order (only those passing the filter when mask != 0) */
/* 0x4a5850 */
Car *fe_get_sorted_racer(int list, int index, unsigned int mask, unsigned int state)
{
    int counter = 0;
    int i;

    if (index <= 0x10) {
        if (mask == 0) {
            if ((&g_fe_racer_order)[list * 16 + index] >= 0 && (&g_fe_racer_order)[list * 16 + index] <= (&g_fe_racer_count)[list])
                return RACER(list, (&g_fe_racer_order)[list * 16 + index]);
        } else {
            for (i = 0; i < 16; i++) {
                if ((&g_fe_racer_order)[list * 16 + i] >= 0 && (&g_fe_racer_order)[list * 16 + i] <= (&g_fe_racer_count)[list]) {
                    if (fe_racer_filter_match(RACER(list, (&g_fe_racer_order)[list * 16 + i]), mask, state) != 0) {
                        if (counter == index)
                            return RACER(list, (&g_fe_racer_order)[list * 16 + i]);
                        counter++;
                    }
                }
            }
        }
    }
    return NULL;
}

/* like fe_get_sorted_racer but with a temporary sort (the order table is restored) */
/* 0x4a5a30 */
Car *fe_peek_sorted_racer(int list, int index, int key, int mode, unsigned int mask, unsigned int state)
{
    char saved[0x20];
    Car *racer;

    bcopy(&(&g_fe_racer_order)[list * 16], saved, 0x20);
    fe_sort_racers(list, key, mode);
    racer = fe_get_sorted_racer(list, index, mask, state);
    bcopy(saved, &(&g_fe_racer_order)[list * 16], 0x20);
    return racer;
}
