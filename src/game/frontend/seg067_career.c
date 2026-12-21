/* seg067: career mode frontend logic (career_*): event list, event text, player cash, opponent list. */
#include "nfs4.h"
#include <stdio.h>
#include <stdlib.h>

#define WIDGET_TBL(i)   ((unsigned char *)(*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b3640) + ((i) + 4) * 0x1c)))   /* event widgets */

/* sscanf of the circuit number out of obj+0x18 ("CIRCUIT%d"); menu callback, returns 5 */
/* 0x475e90 */
int career_parse_circuit_name(MenuEntry *obj)
{
    int n;

    sscanf(PFIELD(MenuEntryHeader, &obj->hdr, codelink), "CIRCUIT%d", &n);
    DAT_0068ab04 = n;
    return 5;
}

/* selects the event of the current list position and refreshes the widgets */
/* 0x475ed0 */
int career_select_event_slot(void)
{
    g_tier_id = (&g_cardb_event_ids)[g_cur_event_sel];
    career_fill_event_entries();
    return 0;
}

/* builds the description text of the selected event for circuit `slot` */
/* 0x475f10 */
void career_fill_event_text(int slot)
{
    if (0 < g_tier_id)
        career_format_event_text((&g_entry_text), g_tier_id, slot);
}

/* fills the 5 circuit widgets of the selected event (flags, trophy, label, kind) */
/* 0x475f40 */
void career_fill_event_entries(void)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTrophy trophy;
    CdbTierDef tdef;
    int found_tier, i, v;
    char *kind_text;
    char *fmt;

    DAT_0068ab04 = 0;
    if (g_tier_id < 1)
        return;
    career_fill_event_text(0);
    cdb_find_tierdef(&g_tier_id, 0, &tdef);
    found_tier = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    cdb_find_trophy(&g_player_id, &g_tier_id, 0, &trophy);
    for (i = 0; i < 5; i++)
        (&g_entry_enabled)[i] = (unsigned short)(i < tdef.circuit_count);
    for (i = 0; i < 5; i++) {
        WIDGET_TBL(i)[0x76] = 0xfe;
        if (i < tdef.circuit_count) {
            v = cdb_get_trophy_clamped_value(g_player_id, g_tier_id, i);
            if (v != -1)
                WIDGET_TBL(i)[0x76] = (unsigned char)v;
            WIDGET_TBL(i)[8] &= 0xfe;
            if (found_tier != 0 && tier.current_circuit != -1 && i != tier.current_circuit)
                WIDGET_TBL(i)[8] |= 1;
            cdb_find_circdef(&tdef.circdef_ids[i], 0, &circ);
            if (circ.event_count == 1) {
                kind_text = cdb_get_kind_text(&circ);
                fmt = text_get(0xa9);
            } else {
                kind_text = cdb_get_kind_text(&circ);
                fmt = text_get(0xaa);
            }
            sprintf((&g_entry_labels) + i * 0x40, fmt, circ.event_count, kind_text);
            *(short *)(WIDGET_TBL(i) + 0x7a) = (short)cdb_get_record_kind(&circ);
        } else {
            WIDGET_TBL(i)[8] |= 1;
            (&g_entry_labels)[i * 0x40] = 0;
            WIDGET_TBL(i)[0x76] = 0xff;
        }
    }
}

/* menu init callback: installs the widget table at obj+0x2c */
/* 0x476190 */
int career_set_handler_table(MenuScreen *obj)
{
    obj->uibind_table = NFS4_BLK(DAT_005b3640);   /* the table lies in the data block, and the name reads the mirror: its block address (R09b T06) */
    return 0;
}

/* enters the event screen after a race: selects the slot, enables the widgets, plays the result
   jingle/sound when a result is pending, then clears the pending state */
/* 0x4761b0 */
int career_enter_event_results(int arg)
{
    CdbCircDef circ;
    CdbTierDef tdef;
    int kind, t;

    (void)arg;   /* spilled by the original, never used */
    (&g_entry_text)[0] = 0;
    g_trackmode = 4;
    career_select_event_slot();
    DAT_005b373c[8] &= 0xfe;
    DAT_005b3758[8] &= 0xfe;
    DAT_005b3774[8] &= 0xfe;
    DAT_005b3790[8] &= 0xfe;
    if (g_cdb_pending_flag != 0) {
        cdb_find_tierdef(&g_tier_id, 0, &tdef);
        cdb_find_circdef(&tdef.circdef_ids[g_pend_circuit], 0, &circ);
        kind = cdb_get_record_kind(&circ);
        sound_play_stream_file((*(int *)((char *)&DAT_005b2484 + kind * 4)));
        t = cdb_get_trophy_clamped_value(g_player_id, g_tier_id, g_pend_circuit);
        if (t != -1 && t < 3)
            sound_play_bank_sound_b(0x1c, 0);
    }
    cdb_clear_pending_state();
    return 0;
}

/* menu callback stubs of the original (the arguments are ignored) */
/* 0x4762b0 */
int career_stub_ret0_a(void)
{
    return 0;
}

/* 0x4762d0 */
int career_stub_ret0_b(void)
{
    return 0;
}

/* 0x4762f0 */
int career_stub_identity(int x)
{
    return x;
}

/* 0x476310 */
int cardb_identity_a(int x)
{
    return x;
}

/* 0x476330 */
int cardb_identity_b(int x)
{
    return x;
}

/* 0x476350 */
int cardb_identity_c(int x)
{
    return x;
}

/* 0x476370 */
int cardb_nop_ret0_c(void)
{
    return 0;
}

/* 0x476390 */
int career_stub_ret0_c(void)
{
    return 0;
}

/* 0x4763c0 */
int career_stub_ret0_d(void)
{
    return 0;
}

/* 0x476400 */
int career_stub_ret0_e(void)
{
    return 0;
}

/* 0x476420 */
int career_stub_ret0_f(void)
{
    return 0;
}

/* circuit in progress of the selected event (tier record), else the remembered circuit clamped to the event */
/* 0x476460 */
int career_get_current_event_entry(void)
{
    CdbTier tier;
    CdbTierDef tdef;
    int found, cur;

    cdb_find_tierdef(&g_tier_id, 0, &tdef);
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    cur = 0;
    if (found != 0)
        cur = tier.current_circuit;
    if (found == 0 || cur == -1) {
        cur = DAT_0068ab04;
        if (tdef.circuit_count - 1 < cur) {
            DAT_0068ab04 = 0;
            cur = 0;
        }
    }
    return cur;
}

/* description text of circuit `slot` of event `event`: attempts, best and last result with car, prize */
/* 0x4764e0 */
void career_format_event_text(char *out, int event, int slot)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTrophy trophy;
    CdbTierDef tdef;
    char money[64];
    int found;
    char *name, *res, *fmt;

    if (event < 1)
        return;
    cdb_find_tierdef(&event, 0, &tdef);
    cdb_find_tier(&g_player_id, &event, 0, &tier);
    found = cdb_find_trophy(&g_player_id, &event, 0, &trophy);
    cdb_find_circdef(&tdef.circdef_ids[slot], 0, &circ);
    out[0] = 0;
    if (found == 0 || trophy.best_result[slot] == -1) {
        sprintf(out + strlen(out), text_get(0x194), 0);
    } else {
        int attempts = trophy.attempts[slot];
        sprintf(out + strlen(out), text_get(0x194), attempts);
        strcat(out, "  ");
        name = cardb_get_display_name(cardb_id_ptr_to_index(&trophy.best_aux[slot]));
        res = text_get(trophy.best_result[slot] + 0x23b);
        fmt = text_get(0x193);
        sprintf(out + strlen(out), fmt, res, name);
        strcat(out, "  ");
        name = cardb_get_display_name(cardb_id_ptr_to_index(&trophy.last_aux[slot]));
        res = text_get(trophy.last_result[slot] + 0x23b);
        fmt = text_get(0x192);
        sprintf(out + strlen(out), fmt, res, name);
        strcat(out, "  ");
        /* the prize is a float stored in a field typed int */
        fe_format_currency(money, *(float *)&trophy.unk_80[slot]);
        sprintf(out + strlen(out), text_get(0x191), money);
    }
}

/* mode&1: all events; mode&2: only the events unlocked by the player. Fills the name/id/color tables */
/* 0x476730 */
void career_build_event_list(unsigned int mode)
{
    CdbTierDef tdef;
    CdbUnlocked unl;
    int n, i, r;

    if (mode & 1) {
        cdb_count_matching(5, NULL, NULL, &g_cardb_event_count);
        for (n = 0; n < g_cardb_event_count; n++) {
            cdb_find_tierdef(NULL, n, &tdef);
            strcpy((&g_cev_names) + n * 0x28, tdef.name);
            (&g_cev_id_short)[n] = (short)(n + 0x9b2);
            (&g_cev_enabled)[n] = 1;
            (&g_cev_colors)[n] = 0xff1a7c6b;
            (&g_cardb_event_ids)[n] = tdef.id;
        }
        (&g_cev_id_short)[n] = 0;
    } else if (mode & 2) {
        cdb_count_matching(5, NULL, NULL, &g_cardb_event_count);
        n = 0;
        for (i = 1; i < g_cardb_event_count + 1; i++) {
            r = cdb_find_tierdef(&i, 0, &tdef);
            r = cdb_find_unlocked(&g_player_id, &tdef.id, 0, &unl);
            if (r != 0) {
                strcpy((&g_cev_names) + n * 0x28, tdef.name);
                (&g_cev_id_short)[n] = (short)(n + 0x9b2);
                (&g_cev_enabled)[n] = 1;
                (&g_cev_colors)[n] = 0xff1a7c6b;
                (&g_cardb_event_ids)[n] = unl.tierdef_id;
                n++;
            }
        }
        (&g_cev_id_short)[n] = 0;
    }
}

/* greys out the events that do not match the filter mask (4: locked, 8: unlocked, 0x20: no tier record, 0x10: has one) */
/* 0x476930 */
void career_filter_event_list(unsigned int mask)
{
    CdbTier tier;
    CdbUnlocked unl;
    int i, r;

    /* byte fill: every enabled short becomes 0x0101 (original behaviour) */
    memset((&g_cev_enabled), 1, 0xca);
    for (i = 0; i < g_cardb_event_count; i++)
        (&g_cev_colors)[i] = 0xff1a7c6b;
    if (mask & 4) {
        for (i = 0; i < g_cardb_event_count; i++) {
            r = cdb_find_unlocked(&g_player_id, &(&g_cardb_event_ids)[i], 0, &unl);
            if (r == 0) {
                (&g_cev_enabled)[i] = 0;
                (&g_cev_colors)[i] = 0xff908080;
            }
        }
    }
    if (mask & 8) {
        for (i = 0; i < g_cardb_event_count; i++) {
            r = cdb_find_unlocked(&g_player_id, &(&g_cardb_event_ids)[i], 0, &unl);
            if (r != 0) {
                (&g_cev_enabled)[i] = 0;
                (&g_cev_colors)[i] = 0xff908080;
            }
        }
    }
    if (mask & 0x20) {
        for (i = 0; i < g_cardb_event_count; i++) {
            r = cdb_find_tier(&g_player_id, &(&g_cardb_event_ids)[i], 0, &tier);
            if (r != 0) {
                (&g_cev_enabled)[i] = 0;
                (&g_cev_colors)[i] = 0xff908080;
            }
        }
    }
    if (mask & 0x10) {
        for (i = 0; i < g_cardb_event_count; i++) {
            r = cdb_find_tier(&g_player_id, &(&g_cardb_event_ids)[i], 0, &tier);
            if (r == 0) {
                (&g_cev_enabled)[i] = 0;
                (&g_cev_colors)[i] = 0xff908080;
            }
        }
    }
}

/* "<text 0x4c>: <cash>" into the career title buffer */
/* 0x476b20 */
void career_format_career_title(void)
{
    CdbPlayer pl;
    char *text;

    cdb_find_player_by_id(g_player_id, &pl);
    fe_format_currency((&g_cash_text), pl.cash);
    text = text_get(0x4c);
    sprintf((&g_career_title), "%s: %s", text, (&g_cash_text));
}

/* the x87 clamp of the original: NaN and negative -> 0, above max -> max */
static float career_clamp_cash(double v, float max)
{
    if (!(v >= 0.0))
        return 0.0f;
    if (v > max)
        return max;
    return (float)v;
}

/* adds delta to the player's cash (clamped to [0, max]); -1 if it would go negative, else 1 */
/* 0x476b80 */
int career_adjust_career_value(int career, float delta)
{
    CdbPlayer pl;
    CC_F32 double v;

    cdb_find_player_by_id(career, &pl);
    v = (double)pl.cash + (double)delta;
    if (0.0 > v)
        return -1;
    pl.cash = career_clamp_cash(v, DAT_00594682);
    cdb_put_player(&pl);
    career_format_career_title();
    return 1;
}

/* cash of a player */
/* 0x476bf0 */
float career_get_career_value(int career)
{
    CdbPlayer pl;

    cdb_find_player_by_id(career, &pl);
    return pl.cash;
}

/* sets the player's cash (clamped to [0, max]); -1 if value < 0, else 1 */
/* 0x476c20 */
int career_set_career_value_clamped(int career, float value)
{
    CdbPlayer pl;

    cdb_find_player_by_id(career, &pl);
    if (0.0 > value)
        return -1;
    pl.cash = career_clamp_cash(value, DAT_00594686);
    cdb_put_player(&pl);
    career_format_career_title();
    return 1;
}

/* "<restriction type text>" and, for types 0/1/3/4, " - <detail>" (rec = CdbCircDef) */
/* 0x476cb0 */
void career_format_player_desc_suffix(char *out, CdbCircDef *rec)
{
    char *p;

    sprintf(out, "%s", cdb_get_indexed_text(*(int *)((char *)rec + 0x18)));
    p = out + strlen(out);
    switch (*(int *)((char *)rec + 0x18)) {
    case 0:
        sprintf(p, " - %s", text_get(*(int *)((char *)rec + 0x1c) + 0x2f4));
        break;
    case 1:
        sprintf(p, " - %s", text_get(*(int *)((char *)rec + 0x1c) + 0x2f4));
        break;
    case 3:
        sprintf(p, " - %s", cardb_get_string(cardb_id_ptr_to_index((int *)((char *)rec + 0x1c)), 2));
        break;
    case 4:
        sprintf(p, " - %s", cdb_get_man_line(*(int *)((char *)rec + 0x1c)));
        break;
    }
}

/* does the car satisfy the restriction (req = CdbCircDef: type at +0x18, value at +0x1c)? */
/* 0x476dd0 */
int career_car_meets_requirement(int car, int *req)
{
    switch (req[6]) {
    case 0:
        if (cardb_get_class(car) != req[7])
            return 0;
        break;
    case 1:
        if (cardb_get_class(car) < req[7])
            return 0;
        break;
    case 3:
        if (*cardb_get_id_ptr(car) != req[7])
            return 0;
        break;
    case 4:
        if (cardb_get_field_320(car) != req[7])
            return 0;
        break;
    case 6:
        return 0;
    }
    return 1;
}

/* number of used (car != 0xff) entries of the opponent table */
/* 0x476e60 */
int career_count_opponent_slots(void)
{
    int n = 0;
    unsigned int i;

    for (i = 0; i < 200; i++)
        if ((&g_cardb_opponent_table)[i * 4] != 0xff)
            n++;
    return n;
}

/* qsort comparator on the signed byte at +2 */
/* 0x476ea0 */
int career_compare_by_byte2(char *a, char *b)
{
    signed char x = (signed char)a[2], y = (signed char)b[2];   /* plain char is unsigned here, the original's was signed */

    if (x < y)
        return -1;
    if (x == y)
        return 0;
    return 1;
}

/* fills the opponent table (car, variant, scaled stat) with the cars that satisfy the circuit
   restriction req (a CdbCircDef), sorted by the stat byte. Returns 1 if any car was found */
/* 0x476ef0 */
int career_build_opponent_list(int *req, int round)
{
    int count2, code, n, car, ok, nvar, v, i;
    int ids[6];
    CarRecord *rec;

    g_opp_seq_mode = 0;
    g_opp_seq_pos = 0;
    cdb_count_matching(2, &g_player_id, NULL, &count2);
    memset((&g_cardb_opponent_table), -1, 800);
    code = cdb_map_type2_value_to_code((CdbCircDef *)req);
    n = 0;
    car = 0;
    while ((rec = cardb_get_by_index(car)) != NULL) {
        ok = 0;
        if (code == -1) {
            ids[0] = 0x29;
            ids[1] = 0x2a;
            ids[2] = 0x27;
            ids[3] = 0x18;
            ids[4] = 0x12;
            ids[5] = 2;
            if (req[0] == 0x20) {
                g_opp_seq_mode = 1;
                if (cardb_id_ptr_to_index(&ids[4]) == car || cardb_id_ptr_to_index(&ids[5]) == car
                    || cardb_id_ptr_to_index(&ids[1]) == car)
                    ok = 1;
            } else {
                if (cardb_id_ptr_to_index(&ids[0]) == car || cardb_id_ptr_to_index(&ids[1]) == car
                    || cardb_id_ptr_to_index(&ids[2]) == car || cardb_id_ptr_to_index(&ids[3]) == car) {
                    ok = 0;
                } else if (cardb_flag_0x10(car) != 0 || cardb_flag_8_or_is_special(car) != 0) {
                    ok = 0;
                } else {
                    ok = career_car_meets_requirement(car, req);
                }
            }
        } else if (cardb_id_ptr_to_index(&code) == car) {
            ok = 1;
        }
        if (ok != 0) {
            nvar = 1;
            if (cardb_has_single_variant(car) != 0)
                nvar = 4;
            for (v = 0; v < nvar; v++) {
                (&g_cardb_opponent_table)[n * 4] = (unsigned char)car;
                (&g_cardb_opponent_table)[n * 4 + 1] = (unsigned char)v;
                i = (int)(cardb_get_stat4_scaled(car, v) * DAT_005946a6);
                (&g_cardb_opponent_table)[n * 4 + 2] = (unsigned char)i;
                if (v > 0 && (req[0] == 1 || req[0] == 2) && count2 == 1) {
                    (&g_cardb_opponent_table)[n * 4] = 0xff;
                } else if (req[6] == 2 && (signed char)(&g_cardb_opponent_table)[n * 4 + 2] > round + 1) {
                    (&g_cardb_opponent_table)[n * 4] = 0xff;
                } else {
                    n++;
                }
            }
        }
        car++;
    }
    i = career_count_opponent_slots();
    if (i != 0) {
        nfs4_qsort((&g_cardb_opponent_table), n, 4, (int (*)(const void *, const void *))career_compare_by_byte2);
    }
    return i != 0;
}

/* picks an opponent entry (position r in [0,1] of the list, or sequentially in mode 1) */
/* 0x477180 */
void career_pick_opponent(float r, int *out_car, int *out_variant)
{
    int cnt, idx;

    *out_car = -1;
    *out_variant = 0;
    cnt = career_count_opponent_slots();
    idx = (int)((double)(cnt - 1) * r + DAT_005946ae);
    if (cnt - 1 < idx)
        idx = cnt - 1;
    if (idx < 0)
        idx = 0;
    if (g_opp_seq_mode != 0) {
        idx = g_opp_seq_pos;
        g_opp_seq_pos = idx + 1;
    }
    *out_car = (signed char)(&g_cardb_opponent_table)[idx * 4];
    *out_variant = (signed char)(&g_cardb_opponent_table)[idx * 4 + 1];
}

/* selects the garage car whose id is `id` (first one if not found) */
/* 0x477220 */
void career_select_event_by_id(int id)
{
    CdbCar car;
    int count, found, i;

    cdb_count_matching(1, &g_player_id, NULL, &count);
    if (count == 0) {
        g_cur_caridx = count;
        g_cur_carid = -1;
        return;
    }
    g_cur_caridx = 0;
    g_cur_carid = -1;
    for (i = 0; i < count; i++) {
        if ((&g_garage_carids)[i] == id) {
            g_cur_carid = id;
            g_cur_garage_sel = i;
            break;
        }
    }
    if (g_cur_carid == -1) {
        g_cur_carid = (&g_garage_carids)[0];
        return;
    }
    found = cdb_find_car(NULL, &g_cur_carid, 0, &car);
    if (found != 0)
        g_cur_caridx = cardb_id_ptr_to_index(&car.car_id);
    if (g_cur_caridx == -1)
        g_cur_caridx = 0;
}

/* selects the garage car at the current position */
/* 0x477320 */
void career_select_current_event(void)
{
    CdbCar car;
    int found;

    g_cur_carid = (&g_garage_carids)[g_cur_garage_sel];
    found = cdb_find_car(NULL, &g_cur_carid, 0, &car);
    g_cur_caridx = 0;
    if (found != 0)
        g_cur_caridx = cardb_id_ptr_to_index(&car.car_id);
}

/* status line of the selected event (text ids 0x1b8 / 0x1b0 no money / 0x1a6 / 0x1ab no valid car / 0x17a) */
/* 0x477380 */
char *career_get_event_status_text(void)
{
    CdbTier tier;
    CdbTierDef tdef;
    CdbCircDef circ;
    int found, cur, n;

    if (g_tier_id < 1)
        return &DAT_005946b6;
    cdb_find_tierdef(&g_tier_id, 0, &tdef);
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    if (found != 0 && tier.current_circuit != -1)
        return text_get(0x1b8);
    cur = career_get_current_event_entry();
    cdb_find_circdef(&tdef.circdef_ids[cur], 0, &circ);
    if (!(career_get_career_value(g_player_id) >= *(float *)((char *)&circ + 8)))
        return text_get(0x1b0);
    cdb_count_matching(1, &g_player_id, NULL, &n);
    if (circ.kind == 2 && n < 2)
        return text_get(0x1a6);
    if (career_car_meets_requirement(g_cur_caridx, (int *)&circ) == 0)
        return text_get(0x1ab);
    return text_get(0x17a);
}

/* sums the 8 float entries at +0x20 of the circuit definition (truncating after every step),
   skipping entry 0 under the conditions below */
/* 0x4774a0 */
int career_calc_event_reward(CdbCircDef *a)
{
    int acc = 0, c1, c2, i;

    c1 = cdb_map_scaled_value_to_code(a);
    c2 = cdb_map_type2_value_to_code(a);
    for (i = 0; i < 8; i++) {
        if (i == 0 && c1 != 0)
            continue;
        if (i == 0 && c2 != -1)
            continue;
        acc = (int)((double)acc + *(float *)((char *)a + 0x20 + i * 4));
    }
    return acc;
}

/* menu callback: toggles the event panel slide, returns 0 */
/* 0x477520 */
int career_call_5060d0_ret0(void)
{
    evpanel_toggle_slide();
    return 0;
}

/* selects the event with id `id` in the event list (position unchanged if not found) */
/* 0x477540 */
void career_select_event_index_by_id(int id)
{
    int i;

    for (i = 0; i < g_cardb_event_count; i++) {
        if (id == (&g_cardb_event_ids)[i]) {
            g_cur_event_sel = i;
            break;
        }
    }
    g_tier_id = (&g_cardb_event_ids)[g_cur_event_sel];
}
