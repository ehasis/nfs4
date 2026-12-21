/* seg054: career circuit standings screen (cr_circ.c): current tier, circuit definition, standings grid. */
#include "nfs4.h"
#include <stdio.h>


/* number of racers of a tier record: two counters at +0x1b50 and +0x1b5c */
#define TIER_RACERS(t)  (*(int *)((char *)(t) + 0x1b50) + *(int *)((char *)(t) + 0x1b5c))

/* reads the player's tier record of the selected event into the buffer and returns the current circuit */
/* 0x464bb0 */
void crcirc_get_current_tier(CdbTier *tier_out, int *event_out)
{
    cdb_find_tier(&g_player_id, &g_tier_id, 0, tier_out);
    *event_out = career_get_current_event_entry();
}

/* loads the circuit definition circ_index of the tier record's event into g_crcirc_circdef and returns it */
/* 0x464bf0 */
void *crcirc_load_circdef(CdbTier *tier_rec, int circ_index)
{
    CdbTierDef tdef;

    memset(&g_crcirc_circdef, 0, 0x150);
    cdb_find_tierdef(&tier_rec->tierdef_id, 0, &tdef);
    cdb_find_circdef(&tdef.circdef_ids[circ_index], 0, &g_crcirc_circdef);
    return &g_crcirc_circdef;
}

/* fills the standings grid (position, driver, car, score/rank, points) for round `round` (-1 = current) */
/* 0x464c40 */
void crcirc_fill_standings_list(void *list, int round, int show_points)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTierDef tdef;
    int sums[40];               /* pairs from cdb_sum_tier_scores */
    char buf_a[12], buf_b[12];
    int cur, rows_left = 0, i, row, cell, max_out, v1, v2, r2;

    grid_clear_rows(list);
    crcirc_get_current_tier(&tier, &cur);
    cdb_find_tierdef(&tier.tierdef_id, 0, &tdef);
    cdb_find_circdef(&tdef.circdef_ids[cur], 0, &circ);
    grid_set_column_title_id(list, 3, cdb_get_record_kind(&circ) == 0 ? 0x324 : 0x38f);
    cdb_sum_tier_scores(&tier, cur, sums, &max_out, round);
    if (cdb_get_record_kind(&circ) == 1) {
        rows_left = circ.num_racers + 1;
        r2 = round;
        if (round == -1)
            r2 = cdb_find_free_tier_slot(&tier) - 1;
        rows_left -= r2;
    }
    for (i = 0; TIER_RACERS(&tier) > i; i++) {
        if (cdb_get_record_kind(&circ) == 1) {
            r2 = round;
            if (round < 0)
                r2 = cdb_find_free_tier_slot(&tier) - 1;
            cell = cdb_get_tier_cell(tier.tierdef_id, cur, r2, i);
            if (cell == -1)
                continue;
        }
        grid_add_row(list, &row, i);
        /* racer name at racers[i-1]+0x64, car id at racers[i]+8 */
        grid_set_cell_text_copy(list, row, 1, (char *)&tier + 0x1b6c + i * 0x70);
        grid_set_cell_text_copy(list, row, 2,
                                cardb_get_string(*(int *)((char *)&tier + 0x1b80 + i * 0x70), 2));
        switch (cdb_get_record_kind(&circ)) {
        case 0:
            grid_set_cell_text_printf(list, row, 3, "%d", sums[i * 2]);
            grid_set_column_sort_type(list, 3, 1);
            break;
        case 1:
            grid_set_column_sort_type(list, 3, 0);
            grid_set_cell_text_id(list, row, 3, 0x3c4);
            r2 = round;
            if (round < 0)
                r2 = cdb_find_free_tier_slot(&tier) - 1;
            cell = cdb_get_tier_cell(tier.tierdef_id, cur, r2, i);
            grid_set_cell_text_id_offset(list, row, 0, cell);
            if (rows_left - 1 == cell)
                grid_set_cell_text_id(list, row, 3, 0x320);
            break;
        case 2:
            grid_set_cell_text_printf(list, row, 3, "%d", sums[i * 2]);
            grid_set_column_sort_type(list, 3, 1);
            break;
        }
        if (show_points != 0) {
            if (round == 0) {
                grid_set_cell_text_printf(list, row, 4, "%d", TIER_RACERS(&tier) - i);
            } else {
                cell = cdb_get_tier_cell(tier.tierdef_id, cur, round, i);
                grid_set_cell_text_printf(list, row, 4, "%d", cell);
            }
            grid_set_column_sort_type(list, 4, 1);
        }
    }
    grid_set_sort_column(list, 0, 1);
    grid_set_sort_column(list, 1, 1);
    grid_set_sort_column(list, 2, 1);
    if (show_points != 0)
        grid_set_sort_column(list, 4, 1);
    if (cdb_get_record_kind(&circ) != 1) {
        grid_set_sort_column(list, 3, 0);
        for (i = 0; TIER_RACERS(&tier) > i; i++)
            grid_set_cell_text_id_offset(list, i, 0, i);
    }
    grid_set_sort_column(list, 0, 1);
    if (cdb_get_record_kind(&circ) != 1) {
        for (i = 1; TIER_RACERS(&tier) > i; i++) {
            grid_get_cell_text(list, i, 3, buf_a);
            sscanf(buf_a, "%d", &v1);
            grid_get_cell_text(list, i - 1, 3, buf_b);
            sscanf(buf_b, "%d", &v2);
            if (v1 == v2) {
                grid_get_cell_text(list, i - 1, 0, buf_a);
                sscanf(buf_a, "%d", &v1);
                grid_set_cell_text_id_offset(list, i, 0, v1);
            }
        }
    }
    grid_find_row_by_user_data(list, &row, 0);
    grid_set_selection(list, row, 0);
}

/* shows the round selector or the standings list depending on the round widget; returns arg */
/* 0x465110 */
int crcirc_update_standings_view(int arg)
{
    unsigned char *round_w, *a, *list;
    short round;

    round_w = DAT_005b2778;
    round = *(short *)(round_w + 0x76);
    a = DAT_005b2740;
    a[8] |= 0x80;
    list = DAT_005b275c;
    list[8] |= 0x80;
    if (round == 0) {
        a[8] &= 0x7f;
    } else {
        list[8] &= 0x7f;
        crcirc_fill_standings_list(list, round - 1, 1);
    }
    return arg;
}

/* installs the widget table of the screen */
/* 0x465180 */
int crcirc_bind_widget_table(MenuScreen *screen)
{
    screen->uibind_table = &DAT_005b2708;
    return 0;
}

/* screen init: round selector of the circuit, then the standings */
/* 0x4651a0 */
int crcirc_init_screen(MenuScreen *screen)
{
    CdbTier tier;
    CdbCircDef *circ;
    int cur, nev, free_slot, i;

    (void)screen;   /* spilled by the original, never used */
    crcirc_get_current_tier(&tier, &cur);
    circ = (CdbCircDef *)crcirc_load_circdef(&tier, cur);
    nev = circ->event_count;
    free_slot = cdb_find_free_tier_slot(&tier);
    if (free_slot == -1)
        free_slot = 0;
    for (i = 1; i < nev; i++) {
        (&g_round_ids)[i] = (short)(i + 0x2b9);
        (&g_round_enabled)[i] = (unsigned short)(i - 1 < free_slot);
    }
    (&g_round_ids)[i] = 0;
    (&g_round_enabled)[i] = 0;
    if (cdb_get_record_kind(circ) == 1)
        (&g_round_ids)[1] = 0;
    *(short *)(DAT_005b2778 + 0x76) = 0;
    crcirc_update_standings_view(0);
    crcirc_fill_standings_list(DAT_005b2740, -1, 0);
    return 0;
}

/* menu callback stubs of the original (argument ignored) */
/* 0x4652a0 */
int crcirc_stub_return0(void)
{
    return 0;
}

/* 0x4652c0 */
int crcirc_stub_return0_b(void)
{
    return 0;
}
