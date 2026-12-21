/* seg085: race results screen (results_*): sheets (performance, cop, tournament, records),
   speech queue, career progress messages, records.dat load/save and the records table. */
#include "nfs4.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat_io.h"
#include <sys/stat.h>

/* ---- unnamed globals ---- */


#define RECORDS_FILE_SIZE   0x7268c
#define REC_SIZE            0x324

/* byte-wise field access on a menu entry */
#define ME_FLAGB(e)         (*(unsigned char *)((char *)(e) + 8))
#define ME_U16(e, off)      (*(unsigned short *)((char *)(e) + (off)))
#define ME_PTR(e, off)      (*(void **)PSLOT(MenuEntry, e, off))   /* pointer slot of a menu entry (spec R09b) */

/* sheet cell callback: int cb(int what, unsigned mode, int *rect) */
typedef int (*CellCb)(int, unsigned int, int *);

/* a record entry passed by value on the stack (0xc9 dwords) */
typedef struct { int d[0xc9]; } ResultRec;

/* text id into the shared message slot, then the one-line message box */
/* 0x497440 */
void results_show_message_text(int text_id)
{
    (&g_msg_ptrs)[0] = text_get(text_id);
    ui_show_message(1, &g_msg_ptrs, 0x400, 1, 0);
}

/* 0x497480 */
void results_clear_pending_tier(void)
{
    g_pending_tier_b = 0xffffffff;
    g_pending_tier_a = 0xffffffff;
}

/* remembers the (player, tierdef) key of a finished tier */
/* 0x4974a0 */
void results_set_pending_tier(unsigned int *tier_id)
{
    g_pending_tier_a = tier_id[0];
    g_pending_tier_b = tier_id[1];
}

/* 0x4974d0 */
void results_delete_pending_tier(void)
{
    if (g_pending_tier_a != 0xffffffff) {
        cdb_delete_tier(g_player_id, (int)g_pending_tier_b);
        results_clear_pending_tier();
    }
}

/* career: unlocks tierdefs after a circuit and builds the one-line progress message */
/* 0x497500 */
int results_process_career_progress(void)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTrophy trophy;
    CdbTierDef tierdef;
    CdbPlayer player;
    CdbUnlocked found;
    CdbUnlocked unlock_a, unlock_b;
    Car *racer;
    int rc, slot, best, kind;
    int *key = &g_player_id;

    results_clear_pending_tier();
    unlock_a.player_id = g_player_id;
    unlock_a.tierdef_id = -1;
    unlock_b.player_id = g_player_id;
    unlock_b.tierdef_id = -1;
    *(unsigned char *)(&g_career_msg_buf) = 0;
    memset((((char *)NFS4_BLK(g_career_msg_ptr))), 0, 0x28); DATA_CLEARED(NFS4_BLK(g_career_msg_ptr), 0x28);   /* block bytes with pointers */
    racer = fe_find_racer_by_id(0, 0);
    kind = 0;
    if (racer == NULL)
        return kind;

    rc = cdb_find_player(key, 0, &player);
    rc = cdb_find_tier(key, &g_tier_id, 0, &tier);
    rc = cdb_find_tierdef(&tier.tierdef_id, 0, &tierdef);
    rc = cdb_find_trophy(key, &tier.tierdef_id, 0, &trophy);
    slot = cdb_find_free_tier_slot(&tier);
    if (slot == -1) {
        rc = cdb_find_circdef(tierdef.circdef_ids + trophy.unk_34, 0, &circ);
        best = cdb_get_trophy_best(g_player_id, g_tier_id);
        if (trophy.unk_40 == 0) {
            if (trophy.unk_30 != 0 &&
                (trophy.unk_3c == -1 || best < trophy.unk_3c) && best < 3) {
                unlock_a.tierdef_id = tierdef.unlock_ids[best * 3];
                unlock_b.tierdef_id = tierdef.unlock_ids[best * 3 + 1];
                cdb_set_pending_e(best);
                cdb_set_pending_cd(tierdef.unlock_ids[best * 3], tierdef.unlock_ids[best * 3 + 1]);
            }
        } else if (best < 3) {
            unlock_a.tierdef_id = tierdef.unlock_ids[best * 3];
            unlock_b.tierdef_id = tierdef.unlock_ids[best * 3 + 1];
            cdb_set_pending_e(best);
            cdb_set_pending_cd(tierdef.unlock_ids[best * 3], tierdef.unlock_ids[best * 3 + 1]);
        }
        if (trophy.unk_30 != 0 || trophy.unk_40 != 0)
            results_set_pending_tier((unsigned int *)&tier);
        if (0 < unlock_a.tierdef_id &&
            cdb_find_unlocked(key, &unlock_a.tierdef_id, 0, &found) == 0) {
            rc = cdb_put_unlocked(&unlock_a);
            career_build_event_list(2);
        }
        if (0 < unlock_b.tierdef_id &&
            cdb_find_unlocked(key, &unlock_b.tierdef_id, 0, &found) == 0) {
            rc = cdb_put_unlocked(&unlock_b);
            career_build_event_list(2);
        }
        kind = cdb_get_record_kind(&circ);
        if (kind == 2) {
            kind = 0;
            g_career_msg_ptr = (&g_career_msg_buf);
            *(unsigned char *)(&g_career_msg_buf) = 0;
            if (trophy.last_result[trophy.unk_34] != 0)
                return sprintf(g_career_msg_ptr, text_get(0x19b));
            if (cdb_record_flag2(&player) == 0)
                sprintf(g_career_msg_ptr, text_get(0x19a));
            else
                sprintf(g_career_msg_ptr, text_get(0x199));
            g_career_msg_end = g_career_msg_ptr + strlen(g_career_msg_ptr) + 1;
        }
    } else {
        rc = cdb_find_circdef(tierdef.circdef_ids + tier.current_circuit, 0, &circ);
        kind = cdb_get_record_kind(&circ);
        if (kind == 2) {
            kind = 0;
            g_career_msg_ptr = (&g_career_msg_buf);
            *(unsigned char *)(&g_career_msg_buf) = 0;
            sprintf(g_career_msg_ptr, "%s:  %d", text_get(0x195), circ.event_count - slot);
            g_career_msg_end = g_career_msg_ptr + strlen(g_career_msg_ptr) + 1;
            return kind;
        }
    }
    (void)rc;
    return kind;
}

/* Save_KO button: save dialog 0 */
/* 0x497930 */
unsigned int results_save_ko_cb(void)
{
    ui_show_save_dialog(0);
    return 2;
}

/* Save_Tourny button: save dialog 1 */
/* 0x497960 */
unsigned int results_save_tourny_cb(void)
{
    ui_show_save_dialog(1);
    return 2;
}

/* Save_Ghost button: save dialog 3 */
/* 0x497990 */
unsigned int results_save_ghost_cb(void)
{
    ui_show_save_dialog(3);
    return 2;
}

/* leaves the network session when playing a net game that has not been left yet */
/* 0x4979c0 */
void results_leave_net_session(void)
{
    char *saved;

    if (g_conntype > 1 && g_d6518 != 0 && (*(unsigned short *)&g_net_abort) == 0) {
        if ((*(unsigned short *)&g_is_host) == 0) {
            if (g_d651c == 2) {
                (*(unsigned short *)&g_net_abort) = 1;
                npsq_post_command(0x17, NULL, 0);
            } else {
                saved = (char *)(intptr_t)g_net_flag_7c4d40;   /* an int flag, kept across packet_shutdown (R09b T07) */
                packet_shutdown();
                g_net_flag_7c4d40 = (int)(intptr_t)saved;
            }
        } else {
            packet_wait_all_acks(0x3c, 0x21, NULL);
            if (g_d651c == 2)
                npsq_post_command(0x17, NULL, 0);
        }
    }
}

/* leave-confirm menu callback: button 1 = stay, other = leave */
/* 0x497a60 */
unsigned int results_leave_confirm_cb(int event, unsigned char *handled)
{
    *handled = 0;
    if (event == 3) {
        *handled = 1;
    } else if (event == 1) {
        if (ui_get_selected_button() == 1) {
            *handled = 1;
            return 0;
        }
        *handled = 1;
        results_leave_net_session();
        return 0xb;
    }
    return 0;
}

/* two-button "leave?" menu with the given title text */
/* 0x497ac0 */
void results_show_leave_confirm(int title_text_id)
{
    (&g_msg_ptrs)[3] = text_get(title_text_id);
    (&g_msg_ptrs)[1] = text_get(0x32e);
    (&g_msg_ptrs)[2] = text_get(0x2fd);
    ui_show_menu(1, (char **)&DAT_0072ae0c, 2, (char **)&DAT_0072ae04, 0, 1, 0,
                 results_leave_confirm_cb);
}

/* Main_Menu button, local game: confirm for tournament/KO/cop mode, else leave (0xb) */
/* 0x497b30 */
unsigned int results_main_menu_cb_local(int a)
{
    (void)a;
    if (raceres_can_continue() != 0) {
        switch ((*(unsigned int *)&g_trackmode)) {
        case 1:
        case 4:
            results_show_leave_confirm(0x10e);
            return 2;
        case 2:
            results_show_leave_confirm(0x10f);
            return 2;
        }
    }
    return 0xb;
}

/* Main_Menu button, network game */
/* 0x497ba0 */
unsigned int results_main_menu_cb_net(int a)
{
    (void)a;
    if ((*(unsigned short *)&g_is_host) == 0) {
        if (g_d6518 == 0 || (*(unsigned short *)&g_net_abort) != 0)
            return 0xb;
        results_show_leave_confirm(0x333);
        return 2;
    }
    if (raceres_can_continue() == 0) {
        results_leave_net_session();
        return 0xb;
    }
    if ((*(unsigned int *)&g_trackmode) == 1) {
        results_show_leave_confirm(0x10e);
        return 2;
    }
    if ((*(unsigned int *)&g_trackmode) == 2) {
        results_show_leave_confirm(0x10f);
        return 2;
    }
    results_show_leave_confirm(0x331);
    return 2;
}

/* callback of the "Quit" entry: returns 10 */
/* 0x497c40 */
unsigned int results_stub_return_10(void)
{
    return 10;
}

/* savereplay button: save dialog 2 */
/* 0x497c60 */
unsigned int results_save_replay_cb(void)
{
    ui_show_save_dialog(2);
    return 2;
}

/* savereplay button when saving is not possible: two-line message */
/* 0x497c90 */
unsigned int results_show_replay_unavailable_msg(void)
{
    (&g_msg_ptrs)[4] = text_get(0x3f0);
    (&g_msg_ptrs)[5] = text_get(0x3f1);
    ui_show_message(2, (char **)&DAT_0072ae10, 0x400, 1, 0);
    return 2;
}

/* viewreplay button: loads the replay with the race state saved around it; 7 = playing, 2 = failed */
/* 0x497cf0 */
unsigned int results_view_replay_cb(int a)
{
    (void)a;
    unsigned char save_a[0x42];
    unsigned char save_b[0x62];
    unsigned int result = 2;

    memcpy(save_a, ((char *)&g_ko_ev_b), 0x42);
    memcpy(save_b, ((char *)&g_ko_ev_a), 0x62);
    if (replay_load_file(NULL) != 0) {
        result = 7;
        replay_begin_playback();
    } else {
        ui_show_message_text_id(0x24c);
    }
    memcpy(((char *)&g_ko_ev_b), save_a, 0x42);
    memcpy(((char *)&g_ko_ev_a), save_b, 0x62);
    return result;
}

/* TOGGLE_SHEETS button: next sheet of the mode's table (0-terminated shorts), wraps to 0 */
/* 0x497d90 */
unsigned int results_toggle_sheet_cb(void)
{
    int next = g_cur_sheet + 1;

    if ((((short *)&g_sheet_titles))[1 + g_cur_sheet] == 0)
        next = 0;
    g_cur_sheet = next;
    return 2;
}

/* 0x497dd0 */
void results_clear_speech_flags(void)
{
    memclear((&g_speech_flags), 0x68);
}

/* flag table: dword at [kind * 2 + player] */
/* 0x497df0 */
void results_set_speech_flag(int kind, int player)
{
    (&g_speech_flags)[kind * 2 + player] = 1;
}

/* picks the comment kind for a player from the race outcome (by game mode) */
/* 0x497e40 */
void results_queue_speech_for_player(int player)
{
    Car *racer;
    int id = g_local_slot;
    int kind;

    if (player == 1)
        id = 1;
    racer = fe_find_racer_by_id(0, id);
    if (racer == NULL) {
        racer = fe_find_racer_by_id(1, id);
        if (racer == NULL)
            return;
    }
    switch ((*(unsigned int *)&g_trackmode)) {
    case 0:
        if (g_fe_racer_count > 1) {
            fe_sort_racers(0, 1, 0);
            if (fe_get_sorted_racer(0, 0, 0, 0) == racer)
                results_set_speech_flag(10, player);
        }
        break;
    case 1: {
        int ref = *(int *)((&g_ko_tab_cmp) + g_opt_c9c * 0xa8);
        if (g_track == ref) {
            fe_sort_racers(g_track ^ ref, 4, 1);
            if (fe_get_sorted_racer(0, 0, 0, 0) == racer) {
                kind = 7;
            } else {
                if (fe_get_sorted_racer(0, 1, 0, 0) == racer) {
                    results_set_speech_flag(8, player);
                    return;
                }
                if (fe_get_sorted_racer(0, 2, 0, 0) != racer)
                    return;
                kind = 9;
            }
            results_set_speech_flag(kind, player);
        }
        break;
    }
    case 2:
        if (rs_car_skip != racer->setup->car_index) {
            if (g_track == *(int *)((&g_hp_tab_a) + g_opt_c9c * 0xc4)) {
                fe_sort_racers(0, 1, 0);
                kind = (fe_get_sorted_racer(0, 0, 0, 0) == racer) ? 6 : 3;
                results_set_speech_flag(kind, player);
                return;
            }
            if (racer->race_state == 2) {
                kind = 3;
            } else {
                if (g_track == *(int *)((&g_hp_tab_b) + g_opt_c9c * 0xc4)) {
                    results_set_speech_flag(5, player);
                    return;
                }
                kind = 4;
            }
            results_set_speech_flag(kind, player);
        }
        break;
    case 3:
        if (g_hp_mode == 0) {
            switch (g_hp_stage) {
            case 3:
            case 5:
                results_set_speech_flag(0xb, player);
                break;
            case 7:
            case 9:
                results_set_speech_flag(0xc, player);
                break;
            }
        }
        break;
    }
}

/* plays at most one queued comment of the group per player and clears its flag(s) */
/* 0x4980c0 */
void results_play_queued_speech(int group)
{
    int *f = (&g_speech_flags);
    int players = (g_conntype == 1) ? 2 : 1;
    int i;

    if (sound_speech_sound_state() == 0)
        return;
    for (i = 0; i < players; i++) {
        switch (group) {
        case 0:
            if (f[i + 2] != 0 && f[i] != 0) {
                sound_play_bank_sound_a(3, i);
                f[i + 2] = 0;
                f[i] = 0;
                return;
            }
            if (f[i + 4] != 0 && f[i] != 0) {
                sound_play_bank_sound_a(4, i);
                f[i + 4] = 0;
                f[i] = 0;
                return;
            }
            if (f[i + 4] != 0) {
                sound_play_bank_sound_a(1, i);
                f[i + 4] = 0;
                return;
            }
            if (f[i + 2] != 0) {
                sound_play_bank_sound_a(0, i);
                f[i + 2] = 0;
                return;
            }
            if (f[i] != 0) {
                sound_play_bank_sound_a(2, i);
                f[i] = 0;
                return;
            }
            break;
        case 1:
            if (f[0x50 / 4 + i] != 0) {
                sound_play_bank_sound_a(10, i);
                f[0x50 / 4 + i] = 0;
                return;
            }
            break;
        case 2:
            if (f[0x38 / 4 + i] != 0) {
                sound_play_bank_sound_a(5, i);
                f[0x38 / 4 + i] = 0;
                return;
            }
            if (f[0x40 / 4 + i] != 0) {
                sound_play_bank_sound_a(6, i);
                f[0x40 / 4 + i] = 0;
                return;
            }
            if (f[0x48 / 4 + i] != 0) {
                sound_play_bank_sound_a(7, i);
                f[0x48 / 4 + i] = 0;
                return;
            }
            break;
        case 3:
            if (f[0x18 / 4 + i] != 0) {
                sound_play_bank_sound_a(0xf, i);
                f[0x18 / 4 + i] = 0;
                return;
            }
            if (f[0x30 / 4 + i] != 0) {
                sound_play_bank_sound_a(0xe, i);
                f[0x30 / 4 + i] = 0;
                return;
            }
            if (f[0x20 / 4 + i] != 0) {
                sound_play_bank_sound_a(0xc, i);
                f[0x20 / 4 + i] = 0;
                return;
            }
            if (f[0x28 / 4 + i] != 0) {
                sound_play_bank_sound_a(0xd, i);
                f[0x28 / 4 + i] = 0;
                return;
            }
            break;
        case 4:
            if (f[0x58 / 4 + i] != 0) {
                sound_play_bank_sound_a(8, i);
                f[0x58 / 4 + i] = 0;
                return;
            }
            if (f[0x60 / 4 + i] != 0) {
                sound_play_bank_sound_a(9, i);
                f[0x60 / 4 + i] = 0;
                return;
            }
            break;
        }
    }
}

/* per-frame callback of PG_SPEECH: plays the queued comments of the visible sheet */
/* 0x498440 */
unsigned int results_speech_update_cb(void)
{
    switch (g_cur_sheet) {
    case 0:
        if ((*(unsigned int *)&g_trackmode) > 1) {
            if ((*(unsigned int *)&g_trackmode) < 3) {
                results_play_queued_speech(3);
                return 0;
            }
            if ((*(unsigned int *)&g_trackmode) == 3) {
                results_play_queued_speech(4);
                return 0;
            }
        }
        results_play_queued_speech(1);
        break;
    case 1:
        results_play_queued_speech(0);
        break;
    case 3:
        if ((*(unsigned int *)&g_trackmode) == 1)
            results_play_queued_speech(2);
        break;
    }
    return 0;
}

/* sheet cell rectangle: s[0] = y, s[1] = x, s[2] = width, s[3] = height */
#define CELL_X(r, al, pad)  (((al) == 5) ? (r)[1] + (r)[2] / 2 : (r)[1] + (pad))
#define CELL_Y(r)           ((r)[3] / 2 + (r)[0])

/* PERFORMANCE_SHEET cell callback: what = 1 width, 2/8 rows, 3 columns, 4 height, 5 header, 6 cell */
/* 0x498530 */
int results_draw_performance_sheet_cell(int a, unsigned int mode, int *info)
{
    int align[3];
    int alt = 0;
    short *r = (short *)info;
    unsigned int idx, col, row, color;
    int x, y, max_w;
    unsigned char buf[256];
    Car *racer;
    int *src = &DAT_005b82fc;

    align[0] = src[0];
    align[1] = src[1];
    align[2] = src[2];
    if (rs_cam_cfg == 2 || rs_cam_cfg == 3 || (rs_cam_cfg == 4 && g_lang != 0))
        alt = 1;
    switch (a) {
    case 1:
        if (mode == 0)
            return 0x96;
        if (mode < 2 || mode == 2)
            return 0x78;
        return 0;
    case 2:
    case 8:
        return 5;
    case 3:
        if (g_conntype != 1)
            return 2;
        return 3;
    case 4:
        return 0x1e;
    case 5: {
        unsigned char *text = ((unsigned char *)&g_gamename);

        idx = mode & 0xffff;
        x = CELL_X(r, align[idx], 5);
        if (idx == 0)
            return 0;
        if (idx >= 2)
            text = ((unsigned char *)&g_name2);
        color = (((mode >> 16) & 2) == 0) ? 0xff34f9d5 : 0xff004a96;
        fe_draw_text_aligned(text, x, CELL_Y(r) - 5, 0, align[idx], color);
        return 0;
    }
    case 6:
        row = (mode & 0xffff) >> 8;
        col = mode & 0xff;
        x = CELL_X(r, align[col], 5);
        y = CELL_Y(r);
        max_w = r[2];
        color = (((mode >> 16) & 2) == 0) ? 0xff1a7c6b : 0xff004a96;
        if (col != 0) {
            int t;

            if (col > 2)
                return 0;
            racer = fe_find_racer_by_id(0, (col - 1) + g_local_slot);
            if (racer == NULL)
                racer = fe_find_racer_by_id(1, (col - 1) + g_local_slot);
            switch (row) {
            case 0:
                fe_get_racer_car_info0(racer, (char *)buf);
                fe_draw_text_truncated((char *)buf, x, y - 15, 0, align[col], color, max_w);
                fe_get_racer_car_info1(racer, (char *)buf);
                fe_draw_text_truncated((char *)buf, x, y, 0, align[col], color, max_w);
                return 0;
            case 1:
            case 2:
            case 3:
            case 4:
                t = racer->speed_timers[alt + (row - 1) * 2];
                if (t == 0) {
                    color = 0xff004a96;
                    fe_draw_text_aligned((unsigned char *)((char *)((char *)&DAT_00597650 + (row - 1) * 4)),
                                         x, y - 5, 0, align[col], color);
                } else {
                    raceres_format_time(t, (char *)buf);
                    fe_draw_text_aligned(buf, x, y - 5, 0, align[col], color);
                }
                return 0;
            }
            return 0;
        }
        if (row <= 4) {
            int id = (alt == 0) ? 0x43c + row : 0x441 + row;
            unsigned char *text = (unsigned char *)text_get(id);

            fe_draw_text_aligned(text, x, y - 5, 0, align[0], color);
        }
        return 0;
    }
    return 0;
}

/* COP_SHEET cell callback (hot pursuit / cop mode standings) */
/* 0x498bc0 */
int results_draw_cop_sheet_cell(int a, unsigned int mode, int *info)
{
    int align[3];
    short titles[3];
    short *r = (short *)info;
    unsigned int idx, col, row, color, hi, flag;
    int x, y, max_w;
    char buf[256];
    Car *racer;
    int *src = &DAT_005b8308;

    align[0] = src[0];
    align[1] = src[1];
    align[2] = src[2];
    switch (a) {
    case 1:
        if (mode == 0)
            return 0xb4;
        if (mode > 1) {
            if (mode != 2)
                return 0;
            return 100;
        }
        return 0x78;
    case 2:
        return 8;
    case 3:
        return 3;
    case 4:
        return 0x1e;
    case 8:
        return g_fe_racer_count + g_racer_count1;
    case 5:
        memcpy(titles, &DAT_005b8314, 6);
        idx = mode & 0xffff;
        x = CELL_X(r, align[idx], 5);
        sprintf(buf, "%s", text_get(titles[idx]));
        buf[0] = (char)char_to_upper((unsigned char)buf[0]);
        color = (((mode >> 16) & 2) != 0) ? 0xff004a96 : 0xff34f9d5;
        fe_draw_text_aligned((unsigned char *)buf, x, CELL_Y(r) - 5, 0, align[idx], color);
        return 0;
    case 6:
        break;
    default:
        return 0;
    }
    row = (mode & 0xffff) >> 8;
    col = mode & 0xff;
    flag = (mode >> 16) & 2;
    racer = fe_get_sorted_racer(0, row, 0, 0);
    if (racer == NULL)
        racer = fe_get_sorted_racer(1, row - g_fe_racer_count, 0, 0);
    if (racer == NULL)
        return 0;
    x = CELL_X(r, align[col], 5);
    y = CELL_Y(r);
    max_w = r[2];
    color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
    hi = color;
    if (g_local_slot == racer->car_id || (g_conntype == 1 && racer->car_id == 1))
        hi = 0xffffffff;
    if (g_results_flag10 == 0) {
        if (col == 0) {
            fe_get_racer_name(racer, buf);
            fe_draw_text_aligned((unsigned char *)buf, x, y - 15, 0, align[0], hi);
            fe_get_racer_car_name(racer, buf);
            fe_draw_text_truncated(buf, x, y, 0, align[0], color, max_w);
            return 0;
        }
        if (col < 2) {
            int v;
            const char *fmt;

            if ((racer->flags & 0x20) == 0) {
                v = racer->unk_2b0;
                fmt = "%d";
            } else {
                v = racer->unk_2b4;
                fmt = "%d";
            }
            sprintf(buf, fmt, v);
            fe_draw_text_aligned((unsigned char *)buf, x, y - 5, 0, align[col], color);
            return 0;
        }
        if (col == 2) {
            raceres_format_time(racer->unk_2bc, buf);
            fe_draw_text_aligned((unsigned char *)buf, x, y - 5, 0, align[2], color);
            return 0;
        }
        return 0;
    }
    if (col == 0) {
        fe_get_racer_name(racer, buf);
        fe_draw_text_aligned((unsigned char *)buf, x, y - 15, 0, align[0], hi);
        fe_get_racer_car_name(racer, buf);
        fe_draw_text_truncated(buf, x, y, 0, align[0], color, max_w);
        return 0;
    }
    if (col < 2) {
        unsigned char *text = (unsigned char *)text_get(0x321);

        color = (flag == 0) ? 0xff800000 : 0xff004a96;
        fe_draw_text_aligned(text, x, y - 5, 0, align[col], color);
        return 0;
    }
    if (col == 2) {
        unsigned char *text = (unsigned char *)text_get(0x31f);

        color = (flag == 0) ? 0xff800000 : 0xff004a96;
        fe_draw_text_aligned(text, x, y - 5, 0, align[2], color);
        return 0;
    }
    return 0;
}

/* TOURNAMENT_SHEET cell callback (standings with bonus points) */
/* 0x4991a0 */
int results_draw_tournament_sheet_cell(int a, unsigned int mode, int *info)
{
    int align[3];
    short *r = (short *)info;
    unsigned int idx, col, row, color, hi, flag;
    int x, y, max_w;
    char buf[256];
    char pos[256];
    Car *racer;
    int s0, s1, bonus;
    int *src = &DAT_005b831c;

    align[0] = src[0];
    align[1] = src[1];
    align[2] = src[2];
    switch (a) {
    case 1:
        if (mode == 0)
            return 0xb4;
        if (mode < 2 || mode == 2)
            return 0x6e;
        return 0;
    case 2:
        return 4;
    case 3:
        return 3;
    case 4:
        return 0x1e;
    case 5: {
        unsigned char *text = NULL;

        idx = mode & 0xffff;
        x = CELL_X(r, align[idx], 5);
        if (idx == 0)
            text = (unsigned char *)text_get(0x2ff);
        else if (idx < 2)
            text = (unsigned char *)text_get(0x323);
        else if (idx == 2)
            text = (unsigned char *)text_get(0x324);
        color = (((mode >> 16) & 2) == 0) ? 0xff34f9d5 : 0xff004a96;
        fe_draw_text_aligned(text, x, CELL_Y(r) - 5, 0, align[idx], color);
        return 0;
    }
    case 6:
        col = mode & 0xff;
        flag = (mode >> 16) & 2;
        row = (mode & 0xffff) >> 8;
        racer = fe_get_sorted_racer(0, row, 0, 0);
        if (racer == NULL)
            return 0;
        x = CELL_X(r, align[col], 5);
        y = CELL_Y(r);
        max_w = r[2];
        if (g_results_flag10 != 0) {
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            hi = color;
            if (g_local_slot == racer->car_id || (g_conntype == 1 && racer->car_id == 1))
                hi = 0xffffffff;
            if (col == 0) {
                fe_get_racer_name(racer, buf);
                fe_draw_text_aligned((unsigned char *)buf, x, y - 15, 0, align[0], hi);
                fe_get_racer_car_name(racer, buf);
                fe_draw_text_truncated(buf, x, y, 0, align[0], color, max_w);
                return 0;
            }
            if (col < 2) {
                unsigned char *text = (unsigned char *)text_get(0x31f);

                color = (flag == 0) ? 0xff800000 : 0xff004a96;
                fe_draw_text_aligned(text, x, y - 5, 0, align[col], color);
                return 0;
            }
            if (col != 2)
                return 0;
            fe_get_racer_scores(racer, &s0, &s1);
            if (g_d651c == 2 && g_track == *(int *)((&g_ko_tab_cmp) + g_opt_c9c * 0xa8)) {
                fe_get_racer_bonus_points(racer, &bonus);
                sprintf(buf, "%d(+%d)", s1, bonus);
            } else {
                sprintf(buf, "%d", s1);
            }
            fe_draw_text_aligned((unsigned char *)buf, x, y - 5, 0, align[2], color);
            return 0;
        }
        if (flag == 0)
            color = (racer->race_state == 2) ? 0xff800000 : 0xff1a7c6b;
        else
            color = 0xff004a96;
        hi = color;
        if (g_local_slot == racer->car_id || (g_conntype == 1 && racer->car_id == 1))
            hi = 0xffffffff;
        if (col == 0) {
            fe_get_racer_name(racer, buf);
            fe_draw_text_aligned((unsigned char *)buf, x, y - 15, 0, align[0], hi);
            fe_get_racer_car_name(racer, buf);
            fe_draw_text_truncated(buf, x, y, 0, align[0], color, max_w);
            return 0;
        }
        if (col < 2) {
            fe_get_racer_scores(racer, &s0, &s1);
            fe_get_position_text(racer, pos);
            sprintf(buf, "%d (%s)", s0, pos);
            fe_draw_text_aligned((unsigned char *)buf, x, y - 5, 0, align[col], color);
            return 0;
        }
        if (col != 2)
            return 0;
        fe_get_racer_scores(racer, &s0, &s1);
        if (g_d651c == 2 && g_track == *(int *)((&g_ko_tab_cmp) + g_opt_c9c * 0xa8)) {
            fe_get_racer_bonus_points(racer, &bonus);
            sprintf(buf, "%d(+%d)", s1, bonus);
        } else {
            sprintf(buf, "%d", s1);
        }
        fe_draw_text_aligned((unsigned char *)buf, x, y - 5, 0, align[2], color);
        return 0;
    case 7:
        if (mode == 0) {
            fe_sort_racers(0, 8, 0);
            return 0;
        }
        if (mode > 1) {
            if (mode != 2)
                return 0;
            fe_sort_racers(0, 4, 1);
            return 0;
        }
        fe_sort_racers(0, 3, 1);
        return 0;
    case 8:
        return g_fe_racer_count;
    case 9:
        if (g_fe_racer_count > 1)
            return 1;
        return 0;
    }
    return 0;
}

/* per-frame callback of the results screen: net quit message, racenow, only the current sheet shown */
/* 0x499910 */
unsigned int results_screen_update_cb(MenuScreen *screen)
{
    MenuEntry *racenow;
    MenuEntry *tourn, *perf, *cop, *rec, *hp, *summary;

    sound_tick();
    if (g_conntype > 1 && (*(unsigned short *)&g_net_abort) != 0 && g_d6518 != 0) {
        char *saved;

        (&g_msg_ptrs)[6] = text_get(0x346);
        ui_show_message(1, (char **)&DAT_0072ae18, 0x200, 1, 0);
        (*(unsigned short *)&g_net_abort2) = 0;
        if (g_d651c == 2) {
            (*(unsigned short *)&g_net_abort) = 1;
            g_d6518 = 0;
            npsq_post_command(0x17, NULL, 0);
        } else {
            saved = (char *)(intptr_t)g_net_flag_7c4d40;   /* an int flag, kept across packet_shutdown (R09b T07) */
            packet_shutdown();
            g_net_flag_7c4d40 = (int)(intptr_t)saved;
        }
    }
    if (raceres_can_continue() == 0) {
        racenow = ui_find_entry_by_name(screen, "racenow");
        if (racenow != NULL) {
            ME_FLAGB(racenow) |= 1;
            g_d4d3c = 0;
        }
    }
    if (g_sheet_summary == NULL || g_sheet_toggle == NULL || g_sheet_cascade == NULL ||
        g_sheet_hp == NULL || g_sheet_records == NULL || g_sheet_tourn == NULL ||
        g_sheet_cop == NULL)
        return 0;
    perf = g_sheet_perf;
    if (perf == NULL)
        return 0;
    if (ME_U16(g_sheet_perf, 0xec) != 3)
        ME_U16(g_sheet_perf, 0xec) = 2;
    if (ME_U16(g_sheet_hp, 0xec) != 3)
        ME_U16(g_sheet_hp, 0xec) = 2;
    if (ME_U16(g_sheet_records, 0xec) != 3)
        ME_U16(g_sheet_records, 0xec) = 2;
    if (ME_U16(g_sheet_summary, 0xa6) != 3)
        ME_U16(g_sheet_summary, 0xa6) = 2;
    if (ME_U16(g_sheet_tourn, 0xec) != 3)
        ME_U16(g_sheet_tourn, 0xec) = 2;
    if (ME_U16(g_sheet_cop, 0xec) != 3)
        ME_U16(g_sheet_cop, 0xec) = 2;
    hp = g_sheet_hp;
    rec = g_sheet_records;
    ME_FLAGB(hp) |= 1;
    ME_FLAGB(rec) |= 1;
    ME_FLAGB(perf) |= 1;
    summary = g_sheet_summary;
    ME_FLAGB(summary) |= 1;
    tourn = g_sheet_tourn;
    ME_FLAGB(tourn) |= 1;
    cop = g_sheet_cop;
    ME_FLAGB(cop) |= 1;
    switch (g_cur_sheet) {
    case 0:
        if ((*(unsigned int *)&g_trackmode) == 3) {
            ME_U16(cop, 0xec) = 1;
            ME_FLAGB(cop) &= 0xfe;
            return 0;
        }
        ME_U16(summary, 0xa6) = 1;
        ME_FLAGB(summary) &= 0xfe;
        return 0;
    case 1:
        if ((*(unsigned int *)&g_trackmode) == 3) {
            ME_U16(hp, 0xec) = 1;
            ME_FLAGB(hp) &= 0xfe;
            return 0;
        }
        ME_U16(rec, 0xec) = 1;
        ME_FLAGB(rec) &= 0xfe;
        return 0;
    case 2:
        ME_U16(perf, 0xec) = 1;
        ME_FLAGB(perf) &= 0xfe;
        return 0;
    case 3:
        if ((*(unsigned int *)&g_trackmode) == 0)
            return 0;
        if ((*(unsigned int *)&g_trackmode) > 1 && (*(unsigned int *)&g_trackmode) != 4)
            return 0;
        ME_U16(tourn, 0xec) = 1;
        ME_FLAGB(tourn) &= 0xfe;
    }
    return 0;
}

/* sets up the results screen: finds the sheets/buttons, hooks the callbacks, picks the sheet set by mode */
/* 0x499c20 */
unsigned int results_screen_init(MenuScreen *scr)
{
    MenuEntry *e, *perf;
    char *title = &DAT_0072ae20;
    int i, height;

    g_results_flag10 = raceres_peek_flag_0x10();
    if (g_results_flag10 == 0) {
        int id = g_msg_id;

        if (id != 0)
            results_show_message_text(id);
        g_msg_id = 0;
    }
    e = ui_find_entry_by_name(scr, "PG_SPEECH");
    if (e != NULL)
        ME_PTR(e, 0x44) = (void *)results_speech_update_cb;
    e = ui_find_entry_by_name(scr, "TRACK_AND_LAPS");
    if (e != NULL) {
        char *t_track = text_get(g_track + 0x12d);
        char *t_laps = text_get(0x20e);

        sprintf(title, "%d %s %s", g_lap_count, t_laps, t_track);
        if (raceres_can_continue() != 0 && ((*(unsigned int *)&g_trackmode) == 1 || (*(unsigned int *)&g_trackmode) == 2)) {
            char tmp[256];
            int ev;

            if ((*(unsigned int *)&g_trackmode) == 1)
                ev = *(int *)((&g_ko_tab_a) + g_ko_ev_a * 0x1c + g_opt_c9c * 0xa8);
            else
                ev = *(int *)((&g_ko_tab_b) + g_ko_ev_b * 0x1c + g_opt_c9c * 0xc4);
            t_track = text_get(ev + 0x12d);
            t_laps = text_get(399);
            sprintf(tmp, " (%s: %s)", t_laps, t_track);
            strcat(title, tmp);
        }
        ME_PTR(e, 0x58) = title;
    }
    g_sheet_hp = ui_find_entry_by_name(scr, "HP_RECORDS_SHEET");
    g_sheet_records = ui_find_entry_by_name(scr, "RECORDS_SHEET");
    g_sheet_summary = ui_find_entry_by_name(scr, "RACESUMMARY_SHEET");
    g_sheet_tourn = ui_find_entry_by_name(scr, "TOURNAMENT_SHEET");
    g_sheet_cop = ui_find_entry_by_name(scr, "COP_SHEET");
    g_sheet_toggle = ui_find_entry_by_name(scr, "TOGGLE_SHEETS");
    g_sheet_toggle = ui_find_entry_by_name(scr, "TOGGLE_SHEETS");
    g_sheet_cascade = ui_find_entry_by_name(scr, "TOGGLE_CASCADE");
    perf = ui_find_entry_by_name(scr, "PERFORMANCE_SHEET");
    g_sheet_perf = perf;
    if (g_sheet_summary == NULL || g_sheet_toggle == NULL || g_sheet_cascade == NULL ||
        g_sheet_records == NULL || g_sheet_hp == NULL || g_sheet_tourn == NULL ||
        g_sheet_cop == NULL || perf == NULL)
        return 0;

    ME_PTR(g_sheet_toggle, 0x84) = (void *)results_toggle_sheet_cb;
    ME_U16(perf, 0xec) = 3;
    ME_U16(perf, 0xee) = 0x2a8;
    ME_PTR(perf, 0x74) = (void *)results_draw_performance_sheet_cell;
    ME_U16(g_sheet_records, 0xec) = 3;
    ME_U16(g_sheet_records, 0xee) = 0x2a8;
    ME_PTR(g_sheet_records, 0x74) = (void *)results_draw_records_sheet_cell;
    results_init_records_sheet_scroll(g_sheet_records);
    ME_U16(g_sheet_hp, 0xec) = 3;
    ME_U16(g_sheet_hp, 0xee) = 0x2a8;
    ME_PTR(g_sheet_hp, 0x74) = (void *)results_draw_hp_records_sheet_cell;
    g_img_weel = (short)thrashed_find_or_load_image("weel");
    g_img_badg = (short)thrashed_find_or_load_image("badg");
    ME_U16(g_sheet_summary, 0xa6) = 3;
    ME_U16(g_sheet_summary, 0xa8) = 0x2a8;
    ME_U16(g_sheet_tourn, 0xec) = 3;
    ME_U16(g_sheet_tourn, 0xee) = 0x2a8;
    ME_PTR(g_sheet_tourn, 0x74) = (void *)results_draw_tournament_sheet_cell;
    ME_U16(g_sheet_tourn, 0xea) = 2;
    fe_sort_racers(0, 4, 1);
    height = ((CellCb)ME_PTR(g_sheet_tourn, 0x74))(2, 0, NULL);
    for (i = 0; i < g_fe_racer_count; i++) {
        Car *racer = fe_get_sorted_racer(0, i, 0, 0);

        if (racer == NULL)
            break;
        if ((g_local_slot == racer->car_id || (g_conntype == 1 && racer->car_id == 1)) &&
            height <= i) {
            ME_U16(g_sheet_tourn, 0xe8) = (unsigned short)(i - height + 1);
            break;
        }
    }
    ME_U16(g_sheet_cop, 0xec) = 3;
    ME_U16(g_sheet_cop, 0xee) = 0x2a8;
    ME_PTR(g_sheet_cop, 0x74) = (void *)results_draw_cop_sheet_cell;

    switch ((*(unsigned int *)&g_trackmode)) {
    case 1:
        memmove(&g_sheet_titles, &DAT_005b8294, 0x20);
        g_cur_sheet = 3;
        break;
    case 3:
        memmove(&g_sheet_titles, &DAT_005b82d4, 0x20);
        g_cur_sheet = 0;
        if (g_conntype == 0 && g_pursuit == 1) {
            ME_FLAGB(g_sheet_cascade) &= 0x7e;
            ME_FLAGB(g_sheet_toggle) &= 0x7e;
        } else {
            ME_FLAGB(g_sheet_cascade) |= 0x81;
            ME_FLAGB(g_sheet_toggle) |= 0x81;
        }
        break;
    case 4:
        memmove(&g_sheet_titles, &DAT_005b8274, 0x20);
        g_cur_sheet = 3;
        break;
    default:
        memmove(&g_sheet_titles, &DAT_005b82b4, 0x20);
        g_cur_sheet = 0;
        break;
    }

    e = ui_find_entry_by_name(scr, "viewreplay");
    if (e != NULL) {
        ME_FLAGB(e) &= 0x7e;
        if (g_be8 == 0)
            ME_FLAGB(e) |= 1;
        else if (g_conntype < 2)
            ME_PTR(e, 0x84) = (void *)results_view_replay_cb;
        else
            ME_FLAGB(e) |= 0x81;
    }
    e = ui_find_entry_by_name(scr, "savereplay");
    if (e != NULL) {
        ME_FLAGB(e) &= 0x7e;
        if (g_be8 == 0) {
            ME_FLAGB(e) |= 1;
        } else if (raceres_any_player_flag() == 0) {
            if (g_conntype < 2 || g_net_flag_7c4d40 == 0)
                ME_PTR(e, 0x84) = (void *)results_save_replay_cb;
            else
                ME_FLAGB(e) |= 0x81;
        } else {
            ME_PTR(e, 0x84) = (void *)results_show_replay_unavailable_msg;
        }
    }
    e = ui_find_entry_by_name(scr, "racenow");
    if (e != NULL) {
        if (raceres_can_continue() == 0) {
            g_d4d3c = 0;
            ME_FLAGB(e) |= 1;
        }
        ME_PTR(e, 0x5c) = text_get(0x326);
        if ((*(unsigned int *)&g_trackmode) == 2)
            ME_PTR(e, 0x5c) = text_get(399);
        if ((*(unsigned int *)&g_trackmode) == 1)
            ME_PTR(e, 0x5c) = text_get(399);
    }
    e = ui_find_entry_by_name(scr, "Save_Ghost");
    if (e != NULL) {
        if ((*(unsigned int *)&g_trackmode) == 3) {
            ME_FLAGB(e) |= 0x81;
        } else if (g_be8 == 0 || g_conntype != 0 || (*(unsigned int *)&g_trackmode) == 1 ||
                   (*(unsigned int *)&g_trackmode) == 2) {
            ME_FLAGB(e) |= 1;
        } else {
            ME_PTR(e, 0x84) = (void *)results_save_ghost_cb;
            ME_FLAGB(e) &= 0xfe;
        }
    }
    e = ui_find_entry_by_name(scr, "Save_Tourny");
    if (e != NULL) {
        if ((*(unsigned int *)&g_trackmode) == 1 && g_conntype < 2) {
            ME_PTR(e, 0x84) = (void *)results_save_tourny_cb;
            ME_FLAGB(e) &= 0x7e;
            if (raceres_can_continue() == 0)
                ME_FLAGB(e) |= 1;
        } else {
            ME_FLAGB(e) |= 0x81;
        }
    }
    e = ui_find_entry_by_name(scr, "Save_KO");
    if (e != NULL) {
        if ((*(unsigned int *)&g_trackmode) == 2 && g_conntype < 2) {
            ME_PTR(e, 0x84) = (void *)results_save_ko_cb;
            ME_FLAGB(e) &= 0x7e;
            if (raceres_can_continue() == 0)
                ME_FLAGB(e) |= 1;
        } else {
            ME_FLAGB(e) |= 0x81;
        }
    }
    e = ui_find_entry_by_name(scr, "Main_Menu");
    if (e != NULL) {
        int id;

        if (g_conntype < 2)
            ME_PTR(e, 0x84) = (void *)results_main_menu_cb_local;
        else
            ME_PTR(e, 0x84) = (void *)results_main_menu_cb_net;
        if (g_conntype < 2) {
            ME_PTR(e, 0x5c) = text_get(0x337);
        } else if ((*(unsigned short *)&g_is_host) == 0) {
            id = (g_d651c == 2) ? 0x5c : 2;
            ME_PTR(e, 0x5c) = text_get(id);
        } else {
            id = (g_d651c == 2) ? 0x5c : 0x337;
            ME_PTR(e, 0x5c) = text_get(id);
        }
    }
    e = ui_find_entry_by_name(scr, "Quit");
    if (e != NULL)
        ME_PTR(e, 0x84) = (void *)results_stub_return_10;
    scr = menu_get_current_screen();
    e = ui_find_entry_by_name(scr, "RACESUMMARY_SHEET");
    if (e != NULL)
        ME_FLAGB(e) &= 0x7e;
    return 0;
}

/* screen callback: stops the speech sound */
/* 0x49a470 */
unsigned int results_call_00526630(void)
{
    sound_stop_speech_sound();
    return 0;
}

/* writes the records image to <dir>records.dat (read-only attribute cleared first) */
/* 0x49a490 */
void results_save_records(void)
{
    char path[256];

    if (results_records_loaded() != 0 && g_rec_file != NULL) {
        sprintf(path, "%srecords.dat", main_get_dir_string(1));
        if (file_exists(path) != 0)
            nfs4_chmod(path, 0x180);
        file_save_buffer(path, g_rec_file, RECORDS_FILE_SIZE);
    }
}

/* loads records.dat (magic 0x25) or starts an empty image; selects table 0 and best-lap block 0 */
/* 0x49a510 */
void results_load_records(void)
{
    char path[256];

    if (g_rec_file == NULL) {
        sprintf(path, "%srecords.dat", main_get_dir_string(1));
        if (file_exists(path) != 0) {
            g_rec_file = (int *)file_load_alloc(path, 0);
            if (*g_rec_file != 0x25) {
                mem_free(g_rec_file);
                g_rec_file = NULL;
            }
        }
        if (g_rec_file == NULL) {
            g_rec_file = (int *)mem_alloc("", RECORDS_FILE_SIZE, 0);
            memclear(g_rec_file, RECORDS_FILE_SIZE);
            *g_rec_file = 0x25;
        }
        g_rec_table = g_rec_file + 0x9e0;
        g_rec_best = g_rec_file + 1;
    }
}

/* 0x49a5d0 */
int results_records_loaded(void)
{
    if (g_rec_file == NULL)
        return 0;
    return 1;
}

/* saves records.dat, frees the image */
/* 0x49a5f0 */
void results_save_and_free_records(void)
{
    char path[256];

    if (g_rec_file != NULL) {
        sprintf(path, "%srecords.dat", main_get_dir_string(1));
        if (file_exists(path) != 0)
            nfs4_chmod(path, 0x180);
        file_save_buffer(path, g_rec_file, RECORDS_FILE_SIZE);
        mem_free(g_rec_file);
        g_rec_file = NULL;
    }
}

/* selects the table of (track, variant % 3) and the best-lap block of the track */
/* 0x49a680 */
void results_select_records_table(int track, int variant)
{
    char *base = (char *)g_rec_file;

    g_rec_table = (int *)(base + 0x2780 + (variant % 3) * 0x25504 + track * 0x1f6c);
    g_rec_best = (int *)(base + 4 + track * 0x214);
}

/* qsort comparator over pointers to record entries; key in g_rec_key; ties by the +0x310 field */
/* 0x49a710 */
int results_compare_records(int *a, int *b)
{
    char *ea = *(char **)a;
    char *eb = *(char **)b;
    int res = 0;

    switch (g_rec_key) {
    case 1:
    case 4:
        if (*(int *)(ea + 0x310) < *(int *)(eb + 0x310))
            res = -1;
        if (*(int *)(eb + 0x310) < *(int *)(ea + 0x310))
            res = 1;
        if (*(int *)(ea + 0x310) == *(int *)(eb + 0x310))
            res = 0;
        break;
    case 2:
        res = nfs4_stricmp(ea + 4, eb + 4);
        break;
    case 3:
        res = nfs4_stricmp(ea + 0xf, eb + 0xf);
        break;
    case 5:
        res = *(float *)(ea + 0x314) < *(float *)(eb + 0x314);
        if (*(float *)(eb + 0x314) < *(float *)(ea + 0x314))
            res = -1;
        if (*(float *)(ea + 0x314) == *(float *)(eb + 0x314))
            res = 0;
        break;
    case 6:
        res = *(short *)(ea + 0x318) < *(short *)(eb + 0x318);
        if (*(short *)(eb + 0x318) < *(short *)(ea + 0x318))
            res = -1;
        if (*(short *)(ea + 0x318) == *(short *)(eb + 0x318))
            res = 0;
        break;
    case 7:
        res = *(int *)(ea + 0x31c) < *(int *)(eb + 0x31c);
        if (*(int *)(eb + 0x31c) < *(int *)(ea + 0x31c))
            res = -1;
        if (*(int *)(ea + 0x31c) == *(int *)(eb + 0x31c))
            res = 0;
        break;
    }
    if (res == 0) {
        if (*(int *)(ea + 0x310) < *(int *)(eb + 0x310))
            res = -1;
        if (*(int *)(eb + 0x310) < *(int *)(ea + 0x310))
            res = 1;
        if (*(int *)(ea + 0x310) == *(int *)(eb + 0x310))
            res = 0;
    }
    return res;
}

/* sorts the selected table by key; g_rec_rank[rank] = entry index */
/* 0x49a940 */
void results_sort_records(int key)
{
    int *ptrs[10];
    int i, j;

    for (i = 0; i < 10; i++) {
        (&g_rec_rank)[i] = -1;
        ptrs[i] = (int *)((char *)g_rec_table + 4 + i * REC_SIZE);
    }
    g_rec_key = key;
    nfs4_qsort(ptrs, *g_rec_table, sizeof(int *), (int (*)(const void *, const void *))results_compare_records);
    for (i = 0; i < *g_rec_table; i++)
        for (j = 0; j < *g_rec_table; j++)
            if ((int *)((char *)g_rec_table + 4 + j * REC_SIZE) == ptrs[i])
                (&g_rec_rank)[i] = (short)j;
}

/* 0x49aa10 */
int results_get_record_count(int track, int variant)
{
    return *(int *)((char *)g_rec_file + (variant % 3) * 0x25504 + track * 0x1f6c + 0x2780);
}

/* entry of the given rank (after results_sort_records), NULL if none */
/* 0x49aa50 */
int *results_get_sorted_record(int rank)
{
    int idx;

    if (g_rec_file == NULL || rank > 10)
        return NULL;
    idx = (&g_rec_rank)[rank];
    if (idx < 0 || idx > *g_rec_table)
        return NULL;
    return (int *)((char *)g_rec_table + 4 + idx * REC_SIZE);
}

/* true if the score would enter the table (not full, or better than the last entry) */
/* 0x49aac0 */
unsigned int results_record_qualifies(int score)
{
    int *worst;

    if (*g_rec_table < 10)
        return 1;
    results_sort_records(4);
    worst = results_get_sorted_record(*g_rec_table - 1);
    if (worst == NULL)
        return 1;
    if (score < worst[0xc4])
        return 1;
    return 0;
}

/* clears the "new record" flag of every entry of the 3 variants x 19 tracks (and best-lap +4) */
/* 0x49ab30 */
int results_clear_new_record_flags(void)
{
    int variant, track, rank;
    int *rec;

    for (variant = 0; variant < 3; variant++) {
        for (track = 0; track < 0x13; track++) {
            results_select_records_table(track, variant);
            g_rec_best[1] = 0;
            results_sort_records(4);
            for (rank = 0; rank < 10; rank++) {
                rec = results_get_sorted_record(rank);
                if (rec != NULL)
                    *(short *)(rec + 200) = 0;
            }
        }
    }
    return variant - 1;
}

/* inserts a record (passed by value on the stack): replaces the last entry of a full table or
   appends, then renumbers the rank field of the sorted entries */
/* 0x49abe0 */
void results_insert_record(ResultRec rec)
{
    int *dst;
    int i;

    results_sort_records(4);
    if (*g_rec_table == 10) {
        dst = results_get_sorted_record(9);
        memcpy(dst, &rec, REC_SIZE);
    } else {
        dst = (int *)((char *)g_rec_table + 4 + *g_rec_table * REC_SIZE);
        memcpy(dst, &rec, REC_SIZE);
        (*g_rec_table)++;
    }
    results_sort_records(4);
    for (i = 0; i < 10; i++) {
        dst = results_get_sorted_record(i);
        if (dst == NULL)
            break;
        *dst = i;
    }
}

/* copies the best-lap strings (driver, car, track) of the selected block; returns its first dword */
/* 0x49ac80 */
int results_get_best_lap_record(char *name, char *car, char *track)
{
    if (*g_rec_best != 0) {
        strcpy(name, (char *)(g_rec_best + 2));
        strcpy(car, (char *)g_rec_best + 0x13);
        strcpy(track, (char *)g_rec_best + 0x113);
    }
    return *g_rec_best;
}

/* 0x49ad20 */
int results_get_best_lap_value(void)
{
    return g_rec_best[1];
}

/* stores v0, v1 and the three strings in the selected best-lap block */
/* 0x49ad30 */
void results_set_best_lap_record(char *name, char *car, char *track, int v0, int v1)
{
    g_rec_best[0] = v0;
    g_rec_best[1] = v1;
    strcpy((char *)(g_rec_best + 2), name);
    strcpy((char *)g_rec_best + 0x13, car);
    strcpy((char *)g_rec_best + 0x113, track);
}

/* 0x49add0 */
void results_clear_current_records(void)
{
    *g_rec_table = 0;
    *g_rec_best = 0;
}

/* two-button menu callback of RECORD_DELETE: button 0 clears the selected table */
/* 0x49adf0 */
unsigned int results_delete_records_cb(unsigned int event, unsigned char *handled)
{
    unsigned int result = 0;

    if (event == 1) {
        if (ui_get_selected_button() == 0)
            results_clear_current_records();
        if (handled != NULL)
            *handled = 1;
        result = 2;
    } else if (event == 3) {
        if (handled != NULL)
            *handled = 1;
        result = 2;
    } else if (handled != NULL) {
        *handled = 0;
    }
    return result;
}

/* RECORD_DELETE button: asks for confirmation */
/* 0x49ae70 */
unsigned int results_show_delete_records_menu(void)
{
    char **slots = &DAT_0072b3d8;

    slots[0] = text_get(0x2fb);
    slots[1] = text_get(0x2fc);
    slots[2] = text_get(0x378);
    ui_show_menu(1, (char **)&DAT_0072b3e0, 2, (char **)&DAT_0072b3d8, 0, 1, 0,
                 results_delete_records_cb);
    return 2;
}

/* enables or disables RECORD_DELETE depending on the records of the current track */
/* 0x49aef0 */
unsigned int results_update_delete_button(void)
{
    if ((*(unsigned int *)&g_trackmode) != 3 && g_rec_delbtn != NULL) {
        if (results_records_loaded() == 0 || results_get_record_count(g_rec_track, g_rec_variant) == 0)
            ME_FLAGB(g_rec_delbtn) |= 1;
        else
            ME_FLAGB(g_rec_delbtn) &= 0xfe;
    }
    return 0;
}

/* 0x49b760..0x49bc10: jump-table fragments of results_draw_records_sheet_cell (no own code) */

/* HP_RECORDS_SHEET cell callback (hot pursuit records: image, name, car, time) */
/* 0x49afa0 */
int results_draw_hp_records_sheet_cell(int a, unsigned int mode, int *info)
{
    int align[4];
    short *r = (short *)info;
    unsigned int idx, col, row, color;
    int x, y, y0, w;
    unsigned char buf[256];
    int *ent;

    align[0] = 5;
    align[1] = 3;
    align[2] = 3;
    align[3] = 5;
    switch (a) {
    case 1:
        switch (mode) {
        case 0:
            return 0x2d;
        case 1:
            return 0x46;
        case 2:
            return 100;
        case 3:
            return 0x48;
        }
        break;
    case 2:
        return 5;
    case 3:
        return 4;
    case 4:
        return 0x1e;
    case 5:
        idx = mode & 0xffff;
        x = CELL_X(r, align[idx], 3);
        y = CELL_Y(r) - 5;
        color = (((mode >> 16) & 2) == 0) ? 0xff34f9d5 : 0xff004a96;
        if (idx < 2) {
            if (idx != 1)
                return 0;
            fe_draw_text_aligned((unsigned char *)text_get(0x2fa), x, y, 0, 3, color);
        } else if (idx < 3) {
            fe_draw_text_aligned((unsigned char *)text_get(0x20a), x, y, 0, align[idx], color);
        } else if (idx == 3) {
            fe_draw_text_aligned((unsigned char *)text_get(0x232), x, y, 0, 5, color);
            return 0;
        }
        break;
    case 6:
        row = (mode & 0xffff) >> 8;
        ent = (int *)((&g_hp_table) + g_rec_track * 0x14 + row * 0x17c);
        if (info == NULL)
            return 0;
        if (ent[1] == 0)
            return 0;
        col = mode & 0xff;
        x = CELL_X(r, align[col], 3);
        y0 = CELL_Y(r);
        y = y0 - 5;
        w = r[2];
        color = (((mode >> 16) & 2) == 0) ? 0xff1a7c6b : 0xff004a96;
        switch (col) {
        case 0:
            if (row == 0) {
                if (g_img_weel != 0)
                    thrashed_draw_image((int)g_img_weel, x - 7, y);
            } else if (row == 1) {
                if (g_img_badg != 0)
                    thrashed_draw_image((int)g_img_badg, x - 7, y);
            }
            return 0;
        case 1:
            fe_draw_text_truncated((char *)(ent + 2), x, y, 0, 3, color, w - 3);
            return 0;
        case 2:
            if (*(int **)PSLOT_DATA(ent) != NULL) {   /* +0: pointer to the car id (slot); ent: in the data block */
                int car = cardb_id_ptr_to_index(*(int **)PSLOT_DATA(ent));

                strcpy((char *)buf, cardb_get_string(car, 0));
                fe_draw_text_truncated((char *)buf, x, y0 - 15, 0, align[2], color, w - 3);
                strcpy((char *)buf, cardb_get_string(car, 1));
                fe_draw_text_truncated((char *)buf, x, y0, 0, align[2], color, w - 3);
            }
            return 0;
        case 3:
            raceres_format_time(ent[1], (char *)buf);
            fe_draw_text_aligned(buf, x, y, 0, align[3], color);
            return 0;
        }
        return 0;
    case 8:
        return 2;
    }
    return 0;
}

/* RECORDS_SHEET cell callback (records table: best lap line, ranks, names, cars, times) */
/* 0x49b540 */
int results_draw_records_sheet_cell(int a, unsigned int mode, int *info)
{
    static const int align[6] = { 5, 3, 3, 5, 5, 5 };
    short *r = (short *)info;
    unsigned int idx, col, color, flag;
    int x, y, y0, w, key;
    char name[256], car[256], track[256], timebuf[256];
    char line[256];
    char buf[256];
    int *rec;
    int lap, editing;

    switch (a) {
    case 0:
        lap = results_get_best_lap_record(name, car, track);
        editing = menu_is_editing_text();
        if (lap != 0) {
            raceres_format_time(lap, timebuf);
            /* the car string is fetched but not printed (original behaviour) */
            sprintf(line, "%s:  %s   %s   %s", text_get(0x31e), name, track, timebuf);
            x = r[1] + r[2];
            y = r[0] + r[3] + 0x18;
            if (g_demo != 0 && (results_get_best_lap_value() & 1) != 0 &&
                g_ticks % 0x80 < 0x40)
                color = (editing == 0) ? 0xffffffff : 0xff004a96;
            else
                color = (editing == 0) ? 0xff34f9d5 : 0xff004a96;
            fe_draw_text_aligned((unsigned char *)line, x, y, 0, 4, color);
        }
        return 0;
    case 1:
        if (g_lang == 1) {
            switch (mode) {
            case 0: return 0x2d;
            case 1: return 0x46;
            case 2: return 100;
            case 3: return 0x48;
            case 4: return 0x4d;
            case 5: return 0x4b;
            }
        } else if (g_lang == 3) {
            switch (mode) {
            case 0: return 0x2d;
            case 1:
            case 3: return 0x46;
            case 2: return 0x5f;
            case 4: return 0x48;
            case 5: return 0x56;
            }
        } else {
            switch (mode) {
            case 0: return 0x2d;
            case 1: return 0x46;
            case 2: return 100;
            case 3: return 0x48;
            case 4:
            case 5: return 0x4b;
            }
        }
        return 0;
    case 2:
        return 5;
    case 3:
        return 6;
    case 4:
        return 0x1e;
    case 5: {
        char *text;

        idx = mode & 0xffff;
        flag = (mode >> 16) & 2;
        x = CELL_X(r, align[idx], 3);
        switch (idx) {
        case 0: text = text_get(0x317); break;
        case 1: text = text_get(0x2fa); break;
        case 2: text = text_get(0x20a); break;
        case 3: text = text_get(0x232); break;
        case 4: text = text_get(0x233); break;
        case 5: text = text_get(0x182); break;
        default: return 0;
        }
        if (flag != 0)
            color = 0xff004a96;
        else
            color = 0xff34f9d5;
        fe_draw_text_aligned((unsigned char *)text, x, CELL_Y(r) - 5, 0, align[idx], color);
        return 0;
    }
    case 6:
        flag = (mode >> 16) & 2;
        rec = results_get_sorted_record((mode & 0xffff) >> 8);
        if (rec == NULL)
            return 0;
        if (info == NULL)
            return 0;
        col = mode & 0xff;
        x = CELL_X(r, align[col], 3);
        y0 = CELL_Y(r);
        y = y0 - 5;
        w = r[2];
        switch (col) {
        case 0:
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            fe_draw_text_aligned((unsigned char *)text_get(*rec + 0x23b), x, y, 0, align[0], color);
            return 0;
        case 1:
            if (g_demo == 0 || (short)rec[200] == 0)
                color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            else
                color = (flag == 0) ? 0xffffffff : 0xff004a96;
            fe_draw_text_truncated((char *)(rec + 1), x, y, 0, align[1], color, w - 3);
            return 0;
        case 2:
            strcpy(buf, (char *)rec + 0x10f);
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            fe_draw_text_truncated(buf, x, y0 - 15, 0, align[2], color, w - 3);
            strcpy(buf, (char *)rec + 0x20f);
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            fe_draw_text_truncated(buf, x, y0, 0, align[2], color, w - 3);
            return 0;
        case 3:
            raceres_format_time(rec[0xc4], buf);
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            fe_draw_text_aligned((unsigned char *)buf, x, y, 0, align[3], color);
            return 0;
        case 4:
            raceres_format_scaled_value(*(float *)(rec + 0xc5), buf);
            strcat(buf, " ");
            if (rs_cam_cfg == 2 || rs_cam_cfg == 3 || (rs_cam_cfg == 4 && g_lang != 0))
                strcat(buf, text_get(0x387));
            else
                strcat(buf, text_get(0x386));
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            fe_draw_text_aligned((unsigned char *)buf, x, y, 0, align[4], color);
            return 0;
        case 5:
            color = (flag == 0) ? 0xff1a7c6b : 0xff004a96;
            x += align[5];
            fe_draw_text_aligned((unsigned char *)text_get((rec[199] == 0) ? 0x179 : 0x1ba), x, y, 0, 5,
                                 color);
            return 0;
        }
        return 0;
    case 7:
        results_select_records_table(g_rec_track, g_rec_variant);
        switch (mode) {
        case 0: key = 1; break;
        case 1: key = 2; break;
        case 2: key = 3; break;
        case 3: key = 4; break;
        case 4: key = 5; break;
        case 5: key = 7; break;
        default: key = 0; break;
        }
        results_sort_records(key);
        return 0;
    case 8:
        return results_get_record_count(g_rec_track, g_rec_variant);
    case 9:
        if (results_get_record_count(g_rec_track, g_rec_variant) > 1)
            return 1;
        return 0;
    }
    return 0;
}

/* selects the current track's table, sorts by key 1 and scrolls the sheet to the first new record */
/* 0x49bd90 */
void results_init_records_sheet_scroll(MenuEntry *sheet)
{
    int count, height, i;
    int *rec;

    g_rec_track = g_track;
    g_rec_variant = (short)raceres_map_value_a(g_lap_count);
    count = results_get_record_count(g_rec_track, g_rec_variant);
    results_sort_records(1);
    height = ((CellCb)ME_PTR(sheet, 0x74))(2, 0, NULL);
    for (i = 0; i < count; i++) {
        rec = results_get_sorted_record(i);
        if (rec == NULL)
            break;
        if ((*(unsigned char *)(rec + 200) & 1) != 0 && height <= i) {
            ME_U16(sheet, 0xe8) = (unsigned short)(i - height + 1);
            return;
        }
    }
}

/* records screen: finds the delete button and the sheets, picks HP or normal records sheet */
/* 0x49be40 */
unsigned int results_records_screen_init(MenuScreen *scr)
{
    MenuEntry *btn_a, *btn_b, *hp, *rec, *lapbut, *lapcas;

    g_rec_track = g_track;
    btn_a = ui_find_entry_by_name(scr, "MMB00");
    btn_b = ui_find_entry_by_name(scr, "MMT00");
    ME_PTR(btn_a, 0x84) = (void *)career_call_5060d0_ret0;
    ME_FLAGB(btn_a) |= 0x80;
    ME_FLAGB(btn_b) |= 0x80;
    if ((*(unsigned int *)&g_trackmode) == 4) {
        ME_FLAGB(btn_a) &= 0x7f;
        ME_FLAGB(btn_b) &= 0x7f;
    }
    g_rec_delbtn = ui_find_entry_by_name(scr, "RECORD_DELETE");
    ME_PTR(g_rec_delbtn, 0x84) = (void *)results_show_delete_records_menu;
    hp = ui_find_entry_by_name(scr, "HP_RECORDS_SHEET");
    rec = ui_find_entry_by_name(scr, "RECORDS_SHEET");
    lapbut = ui_find_entry_by_name(scr, "RECORDS_LAPBUT");
    lapcas = ui_find_entry_by_name(scr, "RECORDS_LAPCAS");
    if ((*(unsigned int *)&g_trackmode) == 3) {
        if (hp != NULL) {
            ME_PTR(hp, 0x74) = (void *)results_draw_hp_records_sheet_cell;
            ME_U16(hp, 0xec) = 0;
        }
        g_img_weel = (short)thrashed_find_or_load_image("weel");
        g_img_badg = (short)thrashed_find_or_load_image("badg");
        if (rec != NULL)
            ME_U16(rec, 0xec) = 3;
        if (lapbut != NULL)
            ME_FLAGB(lapbut) |= 0x81;
        if (lapcas != NULL)
            ME_FLAGB(lapcas) |= 0x81;
    } else {
        if (rec != NULL) {
            ME_PTR(rec, 0x74) = (void *)results_draw_records_sheet_cell;
            ME_U16(rec, 0xec) = 0;
        }
        if (hp != NULL)
            ME_U16(hp, 0xec) = 3;
        if (lapbut != NULL)
            ME_FLAGB(lapbut) &= 0x7e;
        if (lapcas != NULL)
            ME_FLAGB(lapcas) &= 0x7e;
    }
    return 0;
}

/* 0x49bfe0 */
unsigned int results_save_records_cb(void)
{
    if ((*(unsigned int *)&g_trackmode) != 3)
        results_save_records();
    return 0;
}

/* checks a racer's race time / best lap against the tables: bit 1 = new best lap, 2 = beat the
   top record, 4 = entered the table (not first); 0 for the player car */
/* 0x49c010 */
unsigned int results_update_records_for_racer(Car *racer)
{
    RacerSetup *setup = &g_racer_setups[racer->car_id];
    int car_idx = setup->car_index;
    int best_lap = 0;
    unsigned int result = 0;
    int old_best, i;
    char buf[256];
    ResultRec rec;
    int *top;
    char *str;

    old_best = results_get_best_lap_record(buf, buf, buf);
    if (racer->setup->car_index == rs_car_skip)
        return 0;
    if ((racer->flags & 1) == 0)
        return 0;
    if (results_record_qualifies(racer->lap_start_time) != 0) {
        /* the original leaves unset fields of the new entry as stack garbage; zeroed here */
        memset(&rec, 0, sizeof(rec));
        strcpy((char *)&rec + 4, setup->name);
        strcpy((char *)&rec + 0xf, cardb_get_display_name(car_idx));
        str = cardb_get_string(car_idx, 0);
        strcpy((char *)&rec + 0x10f, str);
        str = cardb_get_string(car_idx, 1);
        strcpy((char *)&rec + 0x20f, str);
        *(int *)((char *)&rec + 0x310) = racer->lap_start_time;
        *(float *)((char *)&rec + 0x314) = racer->top_speed;
        *(unsigned int *)((char *)&rec + 0x31c) = ((*(unsigned int *)&g_trackmode) == 4);
        *(short *)((char *)&rec + 0x320) = 1;
        results_sort_records(4);
        top = results_get_sorted_record(0);
        if (top == NULL || top[0xc4] <= racer->lap_start_time)
            result |= 4;
        else
            result |= 2;
        results_insert_record(rec);
    }
    for (i = 0; i < g_lap_count; i++) {
        if (racer->lap_times[i] != 0 && (racer->lap_times[i] < best_lap || best_lap == 0))
            best_lap = racer->lap_times[i];
    }
    if (best_lap != 0 && (best_lap < old_best || old_best == 0)) {
        char name[256], car[256], track[256];

        strcpy(name, setup->name);
        strcpy(car, cardb_get_string(car_idx, 0));
        strcpy(track, cardb_get_string(car_idx, 1));
        results_set_best_lap_record(name, car, track, best_lap, 1);
        result |= 1;
    }
    return result;
}

/* selects the current track's records and queues the record comments for the local player(s) */
/* 0x49c330 */
void results_flag_record_speech(void)
{
    Car *racer;
    unsigned int mask;

    results_select_records_table(g_track, (short)raceres_map_value_a(g_lap_count));
    racer = fe_find_racer_by_id(0, g_local_slot);
    if (racer != NULL && racer->race_state != 4) {
        mask = results_update_records_for_racer(racer);
        if ((mask & 1) != 0)
            results_set_speech_flag(0, 0);
        if ((mask & 4) != 0)
            results_set_speech_flag(2, 0);
        if ((mask & 2) != 0)
            results_set_speech_flag(1, 0);
    }
    if (g_conntype == 1) {
        racer = fe_find_racer_by_id(0, 1);
        if (racer != NULL && racer->race_state != 4) {
            mask = results_update_records_for_racer(racer);
            if ((mask & 1) != 0)
                results_set_speech_flag(0, 1);
            if ((mask & 4) != 0)
                results_set_speech_flag(2, 1);
            if ((mask & 2) != 0)
                results_set_speech_flag(1, 1);
        }
    }
}
