/* seg167: race results helpers (raceres_*): value/time formatting, flag queries, race-continue check. */
#include "nfs4.h"

#include <stdio.h>


/* "%5.2f" of v * unit factor; "---" when v <= 1.0 */
/* 0x52c1f0 */
int raceres_format_scaled_value(float v, char *buf)
{
    if (1.0 >= v)
        return sprintf(buf, "---");
    if (rs_cam_cfg == 2 || rs_cam_cfg == 3 || (rs_cam_cfg == 4 && g_lang != 0))
        return sprintf(buf, "%5.2f", (double)v * (double)DAT_0059f088);
    return sprintf(buf, "%5.2f", (double)v * (double)DAT_0059f08c);
}

/* hundredths of a second -> "m<sep>ss<sep>cc" (time scaled by a double constant first) */
/* 0x52c270 */
int raceres_format_time(int t, char *buf)
{
    int x;
    short mins, secs, cs;

    x = (int)((double)t * DAT_0059f0a8);
    mins = (short)(x / 6000);
    x -= mins * 6000;
    secs = (short)(x / 100);
    x -= secs * 100;
    cs = (short)x;
    return sprintf(buf, "%01d%c%02d%c%02d", (int)mins, (unsigned int)(&g_sep1)[g_lang],
                   (int)secs, (unsigned int)(&g_sep2)[g_lang], (int)cs);
}

/* records lookup for a track id (scratch buffer reused for all three arguments, as in the original) */
/* 0x52c340 */
int raceres_get_string_by_id(int id)
{
    char buf[256];

    results_select_records_table(id, 0);
    return results_get_best_lap_record(buf, buf, buf);
}

/* 1 if a racer with flag 0x10 (state 1) exists */
/* 0x52c380 */
int raceres_peek_flag_0x10(void)
{
    return fe_peek_sorted_racer(0, 0, 0, 0, 0x10, 1) != NULL ? 1 : 0;
}

/* number of leading racers that have flag 0x20 (state 2) */
/* 0x52c3c0 */
int raceres_count_leading_flag_0x20(void)
{
    int i;

    for (i = 0; i < g_fe_racer_count; i++) {
        if (fe_peek_sorted_racer(0, i, 0, 0, 0x20, 2) == NULL)
            break;
    }
    return i;
}

/* 1 if a racer with flag 0x28 exists (single player: any; else must match a slot in the rank table) */
/* 0x52c410 */
int raceres_any_racer_flag_0x28(void)
{
    int i, j;
    Car *car;

    for (i = 0; i < g_fe_racer_count; i++) {
        car = fe_peek_sorted_racer(0, i, 0, 0, 0x28, 2);
        if (car == NULL)
            continue;
        if (g_conntype <= 1)
            return 1;
        for (j = 0; j < 8; j++) {
            int idx = *(int *)(*(char **)PSLOT(Car, car, 0x218) + 0x68);   /* car->setup (RacerSetup, in the data block) */
            if ((&g_rank_tbl)[idx] == j)
                return 1;
        }
    }
    return 0;
}

/* 1 if any player entry (stride 0x70 at 0x7c4dc8) is nonzero, multiplayer only */
/* 0x52c4a0 */
int raceres_any_player_flag(void)
{
    int i;

    if (g_conntype > 1) {
        for (i = 0; i < g_cdb_racer_count; i++) {
            if (*(int *)((char *)&DAT_007c4dc8 + i * 0x70) != 0)
                return 1;
        }
    }
    return 0;
}

/* whether the race can continue (mode-dependent) */
/* 0x52c4f0 */
unsigned int raceres_can_continue(void)
{
    unsigned int ok = 1;
    int r;
    CdbTier tier;
    CdbTierDef tierdef;
    CdbCircDef circdef;
    int circ_key;

    switch ((*(unsigned int *)&g_trackmode)) {
    case 1:
        if (g_track == *(int *)((char *)((int *)&g_ko_tab_cmp) + g_opt_c9c * 0xa8))
            ok = 0;
        if (raceres_any_racer_flag_0x28() == 0 || raceres_peek_flag_0x10() != 0)
            ok = 0;
        break;
    case 2:
        ok = g_track != *(int *)((char *)((int *)&g_hp_tab_a) + g_opt_c9c * 0xc4);
        if (raceres_any_racer_flag_0x28() == 0 || raceres_peek_flag_0x10() != 0)
            ok = 0;
        break;
    case 4:
        if (cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier) == 0)
            return 0;
        cdb_find_tierdef(&g_tier_id, 0, &tierdef);
        circ_key = tierdef.circdef_ids[tier.current_circuit];
        cdb_find_circdef(&circ_key, 0, &circdef);
        r = cdb_find_free_tier_slot(&tier);
        if (r == -1)
            ok = 0;
        if (raceres_any_racer_flag_0x28() == 0 || raceres_peek_flag_0x10() != 0)
            ok = 0;
        break;
    default:
        break;
    }
    if (g_conntype > 1 && (g_d6518 == 0 || g_net_abort != 0))
        ok = 0;
    return ok;
}

/* race mode code -> flag (2 -> 0, 4 -> 1, else 2) */
/* 0x52c680 */
int raceres_map_value_a(int v)
{
    if (v == 2)
        return 0;
    if (v == 4)
        return 1;
    return 2;
}

/* 0 -> 2, 1 -> 4, else 8 */
/* 0x52c6c0 */
int raceres_map_value_b(short v)
{
    if (v == 0)
        return 2;
    if (v == 1)
        return 4;
    return 8;
}
