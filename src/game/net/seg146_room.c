/* seg146: RaceNet game room screen (room init/update, create/join/host/connect sessions, race settings pack/unpack). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include "plat_win32.h"
#define Sleep(ms) thread_sleep(ms)      /* R03 T03: the platform's sleep (seg191), not Win32 */

/* address of an original function as a value stored/passed for the game */
/* npsq_post_command (seg147) takes the callback as void * */
#define CBF(name, a)        ((void *)(uintptr_t)(name))   /* CB with the function name (the function itself) */
/* menu entry +0x84: click callback (pointer slot, slots.tsv) */
#define ECALLBACK(e)  (*(void **)PSLOT(MenuEntry, e, 0x84))



/* room_screen_init: set connection type, post the ready command per role, hook escape->room_leave, build the title */
/* 0x516170 */
int room_screen_init(MenuScreen *rec)
{
    MenuEntry *e;

    (*(unsigned int *)&g_d6518) = 3;
    (*(unsigned int *)&g_conntype) = 4;
    if (npsq_get_state(5) == 0) {
        if ((*(unsigned short *)&g_is_host) == 0) {
            (*(unsigned int *)&g_d4d3c) = g_ready;
            g_8535ac = g_ready;
            npsq_post_command(0x13, (unsigned int *)(&g_payload), 0);
        }
    } else {
        if ((*(unsigned short *)&g_net_abort) == 0 && (*(unsigned short *)&g_is_host) == 0) {
            g_8535ac = 1;
            npsq_post_command(0x13, (unsigned int *)(&g_payload), 0);
        }
        npsq_post_command(0x17, (unsigned int *)0, 0);
        packet_init();
    }
    if ((*(unsigned short *)&g_is_host) != 0) {
        g_8535ac = 1;
        npsq_post_command(0x13, (unsigned int *)(&g_payload), 0);
    }
    e = ui_find_entry_by_name(rec, "escape");
    if (e != NULL)
        ECALLBACK(e) = (void *)room_leave;
    sprintf((&g_title), "%s %s", (&g_roomname), text_get(0x5d));
    e = ui_find_entry_by_name(rec, "shiftme");
    if (e != NULL)
        *(char **)PSLOT(MenuEntry, e, 0x58) = (&g_title);
    chatlist_set_tab(0);
    chatpnl_toggle_visible();
    room_save_selected_track();
    return 0;
}

/* room_screen_update: per frame; leave the room when a connection state drops */
/* 0x5162c0 */
int room_screen_update(MenuScreen *rec)
{
    room_update_option_enables(rec);
    if (npsq_get_state(4) != 0 && npsq_get_state(2) != 0 && npsq_get_state(3) != 0) {
        if (g_saved_track != g_track)
            room_save_selected_track();
        return 0;
    }
    return room_leave(0);
}

/* room_noop_ret0: empty callback */
/* 0x516330 */
int room_noop_ret0(void)
{
    return 0;
}

/* room_leave: clear host state, drop the room/server connections, announce it in chat; returns 3 */
/* 0x516340 */
int room_leave(int a)
{
    char msg[80];

    (void)a;
    (*(unsigned int *)&g_d4d3c) = 0;
    (*(unsigned short *)&g_is_host) = 0;
    g_ready = 0;
    g_8535ac = 0;
    if (npsq_get_state(5) != 0)
        npsq_post_command(0x17, (unsigned int *)0, 0);
    if (npsq_get_state(4) != 0)
        npsq_post_command(0xf, (unsigned int *)0, 0);
    while (npsq_get_state(4) != 0)
        Sleep(100);
    sprintf(msg, "Leaving -> \"%s\"", (&g_title));
    chat_add_system_message(msg);
    npsq_end_wait(1);
    return 3;
}

/* room_join_selected: join the room named in the selection; 5 = joined, 0 = failed/cancelled */
/* 0x5163f0 */
int room_join_selected(unsigned char *close_flag)
{
    npsq_show_wait_dialog(0, (char *)0);
    while (npsq_is_queue_idle() == 0) {
        if (npsq_pump_ui_frame() != 0) {
            npsq_end_wait(1);
            return 0;
        }
    }
    if (npsq_get_state(4) != 0) {
        npsq_post_command(0xf, (unsigned int *)0, 0);
        while (npsq_get_state(4) != 0) {
            if (npsq_pump_ui_frame() != 0) {
                if (close_flag != NULL)
                    *close_flag = 1;
                npsq_end_wait(0);
                return 0;
            }
        }
    }
    (*(unsigned short *)&g_is_host) = 0;
    g_ready = 0;
    (*(unsigned int *)&g_2edc) = 0;
    (*(unsigned int *)&g_d4d3c) = 0;
    (*(unsigned int *)&g_flag_6514) = 0;
    strcpy((&g_payload), (&g_roomname));
    strcpy((&g_payload) + 0x20, (&g_roompass));
    g_err = 0;
    npsq_post_command(0xe, (unsigned int *)(&g_payload), CBF(npsq_set_result, 0x517a70));
    do {
        if (npsq_get_state(4) != 0) {
            npsq_end_wait(0);
            if (close_flag != NULL)
                *close_flag = 1;
            room_post_ready_state(0);
            return 5;
        }
        if (g_err != 0) {
            npsq_end_wait(0);
            npsq_show_error(g_err);
            return 0;
        }
    } while (npsq_pump_ui_frame() == 0);
    npsq_post_command(0xf, (unsigned int *)0, 0);
    if (close_flag != NULL)
        *close_flag = 1;
    npsq_end_wait(0);
    return 0;
}

/* room_create_hosted: create a room as host; 5 = created, 0 = failed/cancelled */
/* 0x516570 */
int room_create_hosted(void)
{
    char msg[80];
    unsigned int settings[10];

    room_pack_race_settings(settings);
    sprintf(msg, text_get(0x2a), (&g_roomname));
    npsq_show_wait_dialog(1, msg);
    while (npsq_is_queue_idle() == 0) {
        if (npsq_pump_ui_frame() != 0) {
            npsq_end_wait(1);
            return 0;
        }
    }
    if (npsq_get_state(4) != 0) {
        npsq_post_command(0xf, (unsigned int *)0, 0);
        while (npsq_get_state(4) != 0) {
            if (npsq_pump_ui_frame() != 0) {
                npsq_end_wait(1);
                return 0;
            }
        }
    }
    (*(unsigned short *)&g_is_host) = 1;
    g_ready = 0;
    (*(unsigned int *)&g_2edc) = 0;
    (*(unsigned int *)&g_d4d3c) = 0;
    strcpy((&g_payload), (&g_roomname));
    strcpy((&g_payload) + 0x20, (&g_roompass));
    memmove((&g_settings_tx), settings, 0x28);
    memmove((&g_settings_cur), settings, 0x28);
    g_err = 0;
    npsq_post_command(0xd, (unsigned int *)(&g_payload), CBF(npsq_set_result, 0x517a70));
    do {
        if (npsq_get_state(4) != 0) {
            npsq_end_wait(1);
            memclear((&g_settings_cur), 0x28);
            return 5;
        }
        if (g_err != 0) {
            npsq_end_wait(1);
            npsq_show_error(g_err);
            return 0;
        }
    } while (npsq_pump_ui_frame() == 0);
    npsq_post_command(0xf, (unsigned int *)0, 0);
    npsq_end_wait(0);
    return 0;
}

/* room_post_ready_state: toggle/post our ready flag (the parameter is spilled but never read) */
/* 0x516730 */
int room_post_ready_state(void *a)
{
    (void)a;
    if (g_demo != 0) {
        g_ready = (g_ready == 0);
        (*(unsigned int *)&g_d4d3c) = g_ready;
    } else if ((*(unsigned short *)&g_is_host) != 0) {
        if (g_ready == 0) {
            g_8535ac = 1;
            npsq_post_command(0x13, (unsigned int *)(&g_payload), 0);
            return 0;
        }
        (*(unsigned int *)&g_d4d3c) = 1;
        return 0;
    } else {
        g_8535ac = (g_ready == 0);
        npsq_post_command(0x13, (unsigned int *)(&g_payload), 0);
        if (g_8535ac == 0 && npsq_get_state(5) != 0) {
            npsq_post_command(0x17, (unsigned int *)0, 0);
            packet_init();
        }
    }
    return 0;
}

/* room_join_game_session: connect to the game host and check versions; 1 = ok */
/* 0x516810 */
int room_join_game_session(void)
{
    npsq_show_wait_dialog(1, text_get(0x2b));
    if (net_join_game((void *)npsq_pump_ui_frame) == 0) {
        npsq_end_wait(1);
        if (g_err == 0)
            g_err = -2;
        npsq_show_error(g_err);
        npsq_post_command(0x17, (unsigned int *)0, 0);
        return 0;
    }
    npsq_show_wait_dialog(1, "Verifying game version.");
    if (packet_exchange_version((NetConn *)0, (int (*)(void))npsq_pump_ui_frame, (&g_versions)) == 0) {
        npsq_end_wait(1);
        netmenu_show_version_mismatch((char *)(&g_versions));
        return 0;
    }
    npsq_show_wait_dialog(1, text_get(0x347));
    return 1;
}

/* room_host_game_session: start the game server, host the game and wait for the racers; 1 = ok */
/* 0x5168d0 */
int room_host_game_session(void)
{
    char msg[80];
    int t1, last, total, s;

    npsq_show_wait_dialog(1, text_get(0x2c));
    if (npsq_has_server_connection() != 0) {
        npsq_post_command(0x17, (unsigned int *)0, 0);
        while (npsq_has_server_connection() != 0) {
            if (npsq_pump_ui_frame() != 0) {
                npsq_end_wait(1);
                return 0;
            }
        }
    }
    npsq_post_command(0x15, (unsigned int *)0, CBF(npsq_set_result, 0x517a70));
    while (npsq_has_server_connection() == 0) {
        if (g_err != 0)
            goto fail;
        if (npsq_pump_ui_frame() != 0) {
            npsq_post_command(0x17, (unsigned int *)0, 0);
            npsq_end_wait(1);
            return 0;
        }
    }
    if (net_host_game() == 0)
        goto fail;
    t1 = g_ticks + 0x1680;
    last = 1;
    total = chatlist_count_players();
    sprintf(msg, "Contacted %d of %d racers.", (g_sesscount >> 16) - 1, total - 1);
    npsq_show_wait_dialog(1, msg);
    while (g_ticks < t1) {
        if (npsq_pump_ui_frame() != 0)
            goto abort;
        s = g_sesscount >> 16;
        if (s == total) {
            npsq_show_wait_dialog(1, text_get(0x347));
            return 1;
        }
        if (s != last) {
            last = g_sesscount >> 16;
            sprintf(msg, "Contacted %d of %d racers.", s - 1, total - 1);
            npsq_show_wait_dialog(1, msg);
        }
        menucom_poll_state_changes();
    }
    if ((g_sesscount >> 16) > 1) {
        npsq_show_wait_dialog(1, text_get(0x347));
        return 1;
    }
abort:
    npsq_post_command(0x17, (unsigned int *)0, 0);
    npsq_end_wait(1);
    return 0;
fail:
    npsq_end_wait(1);
    npsq_show_error(g_err);
    return 0;
}

/* room_connect_game_server: (re)connect to the game server; 1 = connected. Result is passed through by net_reset_state */
/* 0x516ad0 */
int room_connect_game_server(void)
{
    g_err = 0;
    if (npsq_get_state(5) != 0) {
        npsq_show_wait_dialog(1, "Closing old game connection.");
        npsq_post_command(0x17, (unsigned int *)0, 0);
        while (npsq_get_state(5) != 0) {
            if (npsq_pump_ui_frame() != 0)
                return 0;
        }
    }
    npsq_show_wait_dialog(1, "Connecting to game server.");
    npsq_post_command(0x16, (unsigned int *)0, CBF(npsq_set_result, 0x517a70));
    for (;;) {
        if (npsq_get_state(5) != 0)
            return 1;
        if (g_err != 0)
            return 0;
        if ((*(unsigned short *)&g_net_abort) == 1 || npsq_pump_ui_frame() != 0)
            break;
    }
    npsq_post_command(0x17, (unsigned int *)0, 0);
    return 0;
}

/* room_save_selected_track: remember the selected track and refresh the track movies */
/* 0x516b90 */
void room_save_selected_track(void)
{
    g_saved_track = g_track;
    vidwall_show_track_movies();
}

/* room_pack_race_settings: pack the option globals into the 0x28-byte room settings block (also copied to 0x853260) */
/* 0x516bc0 */
void room_pack_race_settings(unsigned int *out)
{
    unsigned char *o = (unsigned char *)out;
    unsigned char b;

    memclear(out, 0x28);
    switch ((*(unsigned int *)&g_opt_d38)) {
    default: (*(unsigned int *)&g_opt_d04) = 1; break;
    case 1:  (*(unsigned int *)&g_opt_d04) = 2; break;
    case 2:  (*(unsigned int *)&g_opt_d04) = 3; break;
    case 3:  (*(unsigned int *)&g_opt_d04) = 4; break;
    }
    if ((*(unsigned int *)&g_opt_c9c) == 0)
        (*(unsigned int *)&g_opt_d10) = 0;
    else if ((*(unsigned int *)&g_opt_c9c) == 1)
        (*(unsigned int *)&g_opt_d10) = 1;
    else
        (*(unsigned int *)&g_opt_d10) = 2;
    (*(unsigned int *)&g_opt_d0c) = 0;
    (*(unsigned int *)&g_opt_d00) = 7;
    b = (unsigned char)((*(unsigned int *)&g_opt_d0c) & 1);
    b |= (unsigned char)(((*(unsigned int *)&g_mirror) & 1) << 1);
    b |= (unsigned char)(((*(unsigned int *)&g_opt_dir) & 1) << 2);
    b |= (unsigned char)(((*(unsigned int *)&g_opt_mir) & 1) << 3);
    b |= (unsigned char)(((*(unsigned int *)&g_reverse_dir) & 1) << 4);
    b |= (unsigned char)(((*(unsigned int *)&g_d4d3c) & 1) << 5);
    o[1] = b;
    o[2] = (unsigned char)(*(unsigned int *)&g_trackmode);
    o[3] = (unsigned char)g_track;
    o[4] = (unsigned char)(*(unsigned int *)&g_opt_d38);
    o[5] = (unsigned char)(*(unsigned int *)&g_lap_count);
    o[6] = (unsigned char)(*(unsigned int *)&g_opt_d04);
    o[8] = (unsigned char)(*(unsigned int *)&g_opt_d00);
    o[0x10] = (unsigned char)(*(unsigned int *)&g_opt_c9c);
    o[1] = (unsigned char)(o[1] | ((g_opt_27c4 & 1) << 6));
    o[0] = 4;
    memcpy((&g_settings_rx), o, 0x28);
}

/* room_unpack_race_settings: inverse of the pack (reads 0x853260). On a bad block returns byte 2 and changes nothing;
   otherwise returns the value of the 0x7c4c9c option. */
/* 0x516dc0 */
unsigned int room_unpack_race_settings(void)
{
    unsigned char buf[0x28];
    unsigned char fl;

    memcpy(buf, (&g_settings_rx), 0x28);
    if (buf[0] != 4 || buf[5] > 8 || buf[3] > 0x12 || buf[2] > 4)
        return buf[2];
    fl = buf[1];
    (*(unsigned int *)&g_opt_d0c) = fl & 1;
    (*(unsigned int *)&g_mirror) = (fl >> 1) & 1;
    (*(unsigned int *)&g_opt_dir) = (fl >> 2) & 1;
    (*(unsigned int *)&g_opt_mir) = (fl >> 3) & 1;
    (*(unsigned int *)&g_reverse_dir) = (fl >> 4) & 1;
    (*(unsigned int *)&g_trackmode) = buf[2];
    g_track = buf[3];
    (*(unsigned int *)&g_opt_d38) = buf[4];
    (*(unsigned int *)&g_lap_count) = buf[5];
    g_opt_ce8 = (short)raceres_map_value_a((int)(*(unsigned int *)&g_lap_count));
    (*(unsigned int *)&g_opt_d04) = buf[6];
    (*(unsigned int *)&g_opt_d00) = buf[8];
    g_opt_27c4 = (fl >> 6) & 1;
    (*(unsigned int *)&g_opt_c9c) = buf[0x10];
    if ((*(unsigned int *)&g_opt_c9c) == 0) {
        (*(unsigned int *)&g_opt_d10) = 0;
        return 0;
    }
    if ((*(unsigned int *)&g_opt_c9c) != 1) {
        (*(unsigned int *)&g_opt_d10) = 2;
        return (*(unsigned int *)&g_opt_c9c);
    }
    (*(unsigned int *)&g_opt_d10) = (*(unsigned int *)&g_opt_c9c);
    return 1;
}

/* room_post_settings_if_changed: host only; when the packed settings differ from the current options, repack and post cmd 0x10 */
/* 0x516f30 */
void room_post_settings_if_changed(void)
{
    unsigned char *cur = (&g_settings_cur);
    unsigned char fl = cur[1];

    if ((*(unsigned short *)&g_is_host) == 0)
        return;
    if ((fl & 1) != (unsigned char)(*(unsigned int *)&g_opt_d0c)
        || ((fl >> 1) & 1) != (unsigned char)(*(unsigned int *)&g_mirror)
        || ((fl >> 2) & 1) != (unsigned char)(*(unsigned int *)&g_opt_dir)
        || ((fl >> 3) & 1) != (unsigned char)(*(unsigned int *)&g_opt_mir)
        || ((fl >> 4) & 1) != (unsigned char)(*(unsigned int *)&g_reverse_dir)
        || ((fl >> 5) & 1) != (unsigned char)(*(unsigned int *)&g_d4d3c)
        || (unsigned char)(*(unsigned int *)&g_trackmode) != cur[2]
        || cur[3] != (unsigned char)g_track
        || (unsigned char)(*(unsigned int *)&g_opt_d38) != cur[4]
        || (unsigned char)(*(unsigned int *)&g_lap_count) != cur[5]
        || ((fl >> 6) & 1) != (unsigned char)g_opt_27c4
        || (unsigned char)(*(unsigned int *)&g_opt_c9c) != cur[0x10]) {
        room_pack_race_settings((unsigned int *)cur);
        memcpy((&g_settings_tx), cur, 0x28);
        npsq_post_command(0x10, (unsigned int *)(&g_payload), 0);
    }
}

/* room_update_option_enables: disable host-only entries for clients; for the host re-enable everything and disable
   the LOCATION_* controls when option 0x7c4bf4 is set */
/* 0x517070 */
void room_update_option_enables(MenuScreen *rec)
{
    short i = rec->first_entry;

    while (g_menu_entries[i].hdr.kind != 0) {
        MenuEntry *e = &g_menu_entries[i];

        if ((*(unsigned short *)&g_is_host) == 0) {
            if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "hostonly") != 0)
                *(unsigned char *)&e->hdr.flags |= 1;
        } else {
            *(unsigned char *)&e->hdr.flags &= 0xfe;
            if ((*(unsigned int *)&g_trackmode) != 0
                && (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_TRACKS_LIST") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_LAPS_BUTTON") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_LAPS_CASCADE") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_DIR_BUTTON") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_DIR_CASCADE") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_MIR_BUTTON") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_MIR_CASCADE") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_NIGHT_BUTTON") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_NIGHT_CASCADE") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_WEATHER_BUTTON") != 0
                    || ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "LOCATION_WEATHER_CASCADE") != 0))
                *(unsigned char *)&e->hdr.flags |= 1;
        }
        i++;
    }
}
