/* seg121: frontend multiplayer lobby / session sync (menucom_*): session options, player info and car
   attribute packets, car file transfer between peers. */
#include "nfs4.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include "plat_io.h"
#include "plat_win32.h"

#define g_local_rgba(i)  (*(unsigned char *)((char *)&cl_my_col0 + (i)))
#define PUMP_CB          ((void *)(uintptr_t)npsq_pump_ui_frame)          /* npsq_pump_ui_frame */
#define CS_PATH_FILE     "\\nfs4\\frontend\\MenuCom.c"

/* session option variables (apply/send/poll) */

/* create the three critical sections if needed, clear the player table */
/* 0x4e9db0 */
void menucom_init(void)
{
    if ((*(CRITICAL_SECTION * *)&g_cs_options) == 0)
        (*(CRITICAL_SECTION * *)&g_cs_options) = cs_create();
    if ((*(CRITICAL_SECTION * *)&g_crit_sect) == 0)
        (*(CRITICAL_SECTION * *)&g_crit_sect) = cs_create();
    if ((*(CRITICAL_SECTION * *)&g_ack_lock) == 0)
        (*(CRITICAL_SECTION * *)&g_ack_lock) = cs_create();
    memclear(&g_menucom_player_info, 0x1e0);
}

/* 0x4e9e00 */
void menucom_shutdown(void)
{
    cs_destroy((*(CRITICAL_SECTION * *)&g_cs_options));
    (*(CRITICAL_SECTION * *)&g_cs_options) = 0;
    cs_destroy((*(CRITICAL_SECTION * *)&g_crit_sect));
    (*(CRITICAL_SECTION * *)&g_crit_sect) = 0;
    cs_destroy((*(CRITICAL_SECTION * *)&g_ack_lock));
    (*(CRITICAL_SECTION * *)&g_ack_lock) = 0;
    memclear(&g_menucom_local_player_pkt, 0x3c);
}

/* unpack the received session options packet into the game's option variables */
/* 0x4e9e50 */
void menucom_apply_session_settings(void)
{
    PktSessionOptions *o = &g_menucom_session_options;

    g_trackmode = o->opt_02;
    g_track = o->opt_03;
    g_opt_d38 = o->opt_04;
    g_lap_count = o->opt_05;
    g_opt_ce8 = (short)raceres_map_value_a(o->opt_05);
    g_opt_d04 = o->car_select;
    g_opt_d00 = o->opt_08;
    g_opt_d0c = o->option_bits & 1;
    g_mirror = (o->option_bits >> 1) & 1;
    g_opt_dir = (o->option_bits >> 2) & 1;
    g_opt_mir = (o->option_bits >> 3) & 1;
    g_reverse_dir = (o->option_bits >> 4) & 1;
    g_rand_seed = o->opt_0c;
    g_opt_c9c = o->opt_10;
    memcpy((((char *)&g_cb4)), &o->opt_14, 20);
    if (g_opt_d04 >= 5)
        g_opt_d04 = cardb_id_to_index(o->car_id) + 5;
}

/* 0x4ea5b0 */
void menucom_toggle_slot_flag(int slot)
{
    (&g_slot_flags)[slot] = (&g_slot_flags)[slot] == 0 ? 1 : 0;
}

/* host/client: build the local player info packet, store it in the table and send it */
/* 0x4ea5e0 */
void menucom_send_local_player_info(void)
{
    PktPlayerInfo *p = &g_menucom_local_player_pkt;
    int slot;
    int *idp;
    CarRecord *rec;
    unsigned char b;

    p->type = 5;
    slot = (short)packet_find_slot_by_id(g_packet_session_info.local_slot);
    p->slot = slot;
    if (slot == -1)
        return;
    p->unk_08 = (unsigned char)g_d4d3c;
    p->latency = g_latency;
    strcpy(p->name, (&g_gamename));
    idp = cardb_get_id_ptr(g_cur_caridx);
    p->car_id = *(unsigned char *)idp;
    strncpy(p->car_name, cardb_get_string(g_cur_caridx, 2), 0x1e);
    p->name_term = 0;
    game_apply_player_colors();
    p->color_rgba[0] = g_local_rgba(0);
    p->color_rgba[1] = g_local_rgba(1);
    p->color_rgba[2] = g_local_rgba(2);
    p->color_rgba[3] = g_local_rgba(3);
    rec = cardb_get_by_index(g_cur_caridx);
    b = (unsigned char)((p->flags & ~2) | (((rec->flags & 0x10) != 0) << 1));
    b = (unsigned char)((b & ~1) | (cl_my_flag48 & 1));
    p->flags = b;
    bcopy(p, &g_menucom_player_info[slot], 0x3c);
    packet_send(0, (char *)p, 0x3c);
}

/* pack the option variables into the session options packet and send it (host) */
/* 0x4ea750 */
void menucom_send_session_options(void)
{
    PktSessionOptions *o = &g_menucom_session_options;
    unsigned char bits;

    o->type = 4;
    o->opt_02 = (unsigned char)g_trackmode;
    o->opt_03 = (unsigned char)g_track;
    o->opt_04 = (unsigned char)g_opt_d38;
    o->opt_05 = (unsigned char)g_lap_count;
    o->car_select = (unsigned char)g_opt_d04;
    o->opt_08 = (unsigned char)g_opt_d00;
    bits = o->option_bits;
    bits = (unsigned char)((bits & ~1) | (g_opt_d0c & 1));
    bits = (unsigned char)((bits & ~2) | ((g_mirror & 1) << 1));
    bits = (unsigned char)((bits & ~4) | ((g_opt_dir & 1) << 2));
    bits = (unsigned char)((bits & ~8) | ((g_opt_mir & 1) << 3));
    bits = (unsigned char)((bits & ~0x10) | ((g_reverse_dir & 1) << 4));
    o->option_bits = bits;
    o->opt_0c = g_rand_seed;
    o->opt_10 = (unsigned char)g_opt_c9c;
    memcpy(&o->opt_14, (((char *)&g_cb4)), 20);
    if (o->car_select >= 5)
        o->car_id = *(unsigned char *)cardb_get_id_ptr(o->car_select - 5);
    packet_send(0, (char *)o, 0x28);
}

/* resend local info / options when they differ from the stored copies; returns 1 if anything changed */
/* 0x4e9f60 */
int menucom_poll_state_changes(void)
{
    int changed = 0;
    int polled = net_poll_session();
    int slot;

    if (g_d651c == 2 && (npsq_get_state(5) == 0 || (g_is_host == 0 && g_flag_6514 == 0)))
        return 1;
    slot = (short)packet_find_slot_by_id(g_packet_session_info.local_slot);
    if (slot != -1) {
        unsigned char color[4];
        CarRecord *rec;
        int *idp;
        PktPlayerInfo *p = &g_menucom_local_player_pkt;

        game_apply_player_colors();
        color[0] = g_local_rgba(0);
        color[1] = g_local_rgba(1);
        color[2] = g_local_rgba(2);
        color[3] = g_local_rgba(3);
        rec = cardb_get_by_index(g_cur_caridx);
        idp = cardb_get_id_ptr(g_cur_caridx);
        if ((p->flags & 1) != cl_my_flag48
            || ((p->flags >> 1) & 1) != ((rec->flags & 0x10) != 0)
            || p->unk_08 != g_d4d3c
            || p->latency != g_latency
            || p->car_id != *(unsigned char *)idp
            || strcmp(p->name, (&g_gamename)) != 0
            || polled != 0
            || (g_menucom_player_info[slot].flags & 1) != cl_my_flag48
            || g_menucom_player_info[slot].unk_08 != g_d4d3c
            || memcmp(p->color_rgba, color, 4) != 0) {
            menucom_send_local_player_info();
            changed = 1;
        }
    }
    if (g_is_host != 0) {
        PktSessionOptions *o = &g_menucom_session_options;

        if (o->opt_02 != g_trackmode
            || o->opt_03 != g_track
            || o->opt_04 != g_opt_d38
            || o->opt_05 != g_lap_count
            || o->car_select != g_opt_d04
            || o->opt_08 != g_opt_d00
            || (o->option_bits & 1) != g_opt_d0c
            || ((o->option_bits >> 1) & 1) != g_mirror
            || ((o->option_bits >> 2) & 1) != g_opt_dir
            || ((o->option_bits >> 3) & 1) != g_opt_mir
            || ((o->option_bits >> 4) & 1) != g_reverse_dir
            || o->opt_0c != g_rand_seed
            || o->opt_10 != g_opt_c9c
            || memcmp(&o->opt_14, (((char *)&g_cb4)), 20) != 0
            || polled != 0) {
            menucom_send_session_options();
            changed = 1;
        }
    }
    if (g_dirty_8264da != 0) {
        g_dirty_8264da = 0;
        changed = 1;
    }
    if (g_dirty_players != 0) {
        CS_ENTER((*(CRITICAL_SECTION * *)&g_crit_sect));
        g_dirty_players = 0;
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
        changed = 1;
    }
    if (g_is_host == 0 && g_dirty_options != 0) {
        CS_ENTER((*(CRITICAL_SECTION * *)&g_cs_options));
        g_dirty_options = 0;
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_cs_options));
        menucom_apply_session_settings();
        changed = 1;
    }
    return changed;
}

/* item pushed to the UI list per connected player (size 0x50; the original leaves the unwritten
   bytes as stack garbage: string tails, flags bit 0 and 5..7, padding) */
typedef struct PubRec {
    int flag;                   /* 0x00 g_slot_flags[i] */
    int index;                  /* 0x04 slot index */
    char name[0x20];            /* 0x08 */
    char car_name[0x1f];        /* 0x28 */
    unsigned char rgba[4];      /* 0x47 */
    unsigned char flags;        /* 0x4b bit1 ready, bit2 trans, bit3 car flag, bit4 host */
    unsigned char pad[2];       /* 0x4c */
    short latency;              /* 0x4e */
} PubRec;

/* copy the player table under the lock and push one record per connected player to the UI list */
/* 0x4ea310 */
int menucom_publish_players_to_ui(int unused, void **list)
{
    PktPlayerInfo pl[8];
    short ids[8];
    PubRec rec;
    int i;
    unsigned char b;

    (void)unused;
    list_clear(list);
    CS_ENTER((*(CRITICAL_SECTION * *)&g_crit_sect));
    bcopy(&g_menucom_player_info, pl, 0x1e0);
    bcopy(g_packet_session_info.slot_ids, ids, 16);
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
    for (i = 0; i < 8; i++) {
        if (ids[i] == -1) {
            (&g_slot_flags)[i] = 0;
        } else if (pl[i].slot == i) {
            memset(&rec, 0, sizeof(rec));
            rec.index = i;
            rec.flag = (&g_slot_flags)[i];
            b = 0;
            b = (unsigned char)((b & ~2) | ((pl[i].unk_08 & 1) << 1));
            b = (unsigned char)((b & ~4) | ((pl[i].flags & 1) << 2));
            b = (unsigned char)((b & ~8) | (((pl[i].flags >> 1) & 1) << 3));
            b = (unsigned char)((b & ~0x10) | ((i == 0) << 4));
            rec.flags = b;
            rec.latency = pl[i].latency;
            strcpy(rec.name, pl[i].name);
            strcpy(rec.car_name, pl[i].car_name);
            bcopy(pl[i].color_rgba, rec.rgba, 4);
            list_push(list, &rec);
        } else {
            (&g_slot_flags)[i] = 0;
        }
    }
    return 7;      /* the original leaves the last loop index in EAX */
}

/* 1 if the session is up and every remote peer has its ready flag set */
/* 0x4ea890 */
int menucom_all_peers_ready(void)
{
    int i, slot;

    if (g_d6518 == 0)
        return 0;
    if (g_packet_session_info.num_players < 2)
        return 0;
    for (i = 1; g_packet_session_info.num_players > i; i++) {
        slot = (short)packet_find_slot_by_id((short)i);
        if (slot == -1)
            return 0;
        if (g_menucom_player_info[slot].unk_08 == 0)
            return 0;
    }
    return 1;
}

/* host/client handshake before the race: returns 1 when ready (or no session) */
/* 0x4ea920 */
int menucom_start_session_handshake(void)
{
    if (g_d6518 != 0) {
        if (g_is_host != 0) {
            if (g_d4d3c == 0)
                return 0;
            if (menucom_all_peers_ready() == 0)
                return 0;
            net_resume_session();
            if (net_queue_is_empty() == 0 || g_dirty_players != 0) {
                net_pause_session();
                return 0;
            }
            menucom_send_session_options();
        } else {
            if (g_hs_flag_ce != 1)
                return 0;
        }
        g_d4d3c = 1;
        menucom_send_local_player_info();
        memclear(((char *)&g_net_pending), 0x10);
        packet_wait_all_acks(0x3c, 1, g_d651c == 2 ? PUMP_CB : 0);
    }
    return 1;
}

/* end of the lobby: send car attributes, transfer cars, copy every player into the racer setups */
/* 0x4ea9f0 */
void menucom_finalize_lobby(void)
{
    int i;
    int slot;

    menucom_send_car_attrs();
    g_flags_d30 &= 2;
    if (g_d651c != 2) {
        menucom_transfer_cars_to_peers();
        packet_wait_all_acks(0x1e, 0x1f, 0);
    }
    for (i = 0; g_packet_session_info.num_players > i; i++) {
        PktPlayerInfo *pl;
        RacerSetup *rs;
        PktCarAttrs *ca;

        slot = (short)packet_find_slot_by_id((short)i);
        if ((short)slot == -1)
            continue;
        slot = (short)slot;
        rs = &g_racer_setups[i];
        strcpy(rs->name, g_menucom_player_info[slot].name);
        if ((g_menucom_car_attrs[slot].color_table[2] & 0x7fffffff) == 0)
            slot = 0;
        pl = &g_menucom_player_info[slot];
        ca = &g_menucom_car_attrs[slot];
        rs->car_index = cardb_id_to_index(pl->car_id);
        rs->trans_mode = pl->flags & 1;
        rs->paint_rgba[0] = pl->color_rgba[0];
        rs->paint_rgba[1] = pl->color_rgba[1];
        rs->paint_rgba[2] = pl->color_rgba[2];
        rs->paint_rgba[3] = pl->color_rgba[3];
        rs->flag_24 = (ca->option_bits >> 1) & 1;
        rs->net_flag_2c = (ca->option_bits >> 2) & 1;
        rs->net_flag_30 = (ca->option_bits >> 3) & 1;
        rs->net_flag_34 = (ca->option_bits >> 4) & 1;
        rs->net_flag_38 = ca->option_bits & 1;
        memcpy(rs->dims, ca->color_table, 12);
    }
    for (i = 0; i < 8; i++) {
        g_menucom_player_info[i].unk_08 = 0;
        g_menucom_player_info[i].slot = 0;
    }
    ui_close();
}

/* number of connected players whose table entry is in place and has flag bit 1 set */
/* 0x4ead30 */
int menucom_count_ready_players(void)
{
    int count = 0;
    int i, id;

    for (i = 0; i < 8; i++) {
        id = g_packet_session_info.slot_ids[i];
        if (id >= 0 && g_menucom_player_info[i].slot == i && (g_menucom_player_info[i].flags & 2) != 0)
            count++;
    }
    return count;
}

/* build and send the car attributes packet (type 6) for the local player */
/* 0x4eada0 */
void menucom_send_car_attrs(void)
{
    PktCarAttrs pkt;      /* the original leaves the padding and the upper option bits as stack garbage */
    CarRecord *rec;
    unsigned char bits;

    rec = cardb_get_by_index(g_cur_caridx);
    memset(&pkt, 0, sizeof(pkt));
    pkt.type = 6;
    pkt.slot = (short)packet_find_slot_by_id(g_packet_session_info.local_slot);
    pkt.car_flags = rec->flags;
    memcpy(pkt.color_table, (void *)cardb_get_color_table_ptr(g_cur_caridx), 12);
    bits = pkt.option_bits;
    bits = (unsigned char)((bits & ~2) | ((g_s_val_b4c & 1) << 1));
    bits = (unsigned char)((bits & ~1) | (g_confirm_a & 1));
    bits = (unsigned char)((bits & ~4) | ((g_stat_a & 1) << 2));
    bits = (unsigned char)((bits & ~8) | ((DAT_007c4b58 & 1) << 3));
    bits = (unsigned char)((bits & ~0x10) | ((DAT_007c4b5c & 1) << 4));
    pkt.option_bits = bits;
    bcopy(&pkt, &g_menucom_car_attrs[pkt.slot], 0x1c);
    packet_send(0, (char *)&pkt, 0x1c);
}

/* car attributes packet received: store it, the host relays it */
/* 0x4eae90 */
void menucom_on_car_attrs_packet(int unused, PktCarAttrs *pkt)
{
    (void)unused;
    if (g_net_abort == 0) {
        bcopy(pkt, &g_menucom_car_attrs[pkt->slot], 0x1c);
        if (g_is_host != 0 && g_d651c != 2)
            packet_send(0, (char *)pkt, 0x1c);
    }
}

/* session options packet received: copy it under the lock and flag it for apply */
/* 0x4eaf00 */
void menucom_on_session_options_packet(int unused, PktSessionOptions *pkt)
{
    (void)unused;
    if (g_net_abort == 0) {
        CS_ENTER((*(CRITICAL_SECTION * *)&g_cs_options));
        memcpy(&g_menucom_session_options, pkt, 0x28);
        g_dirty_options = 1;
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_cs_options));
    }
}

/* player info packet received: store it (unless it is about ourselves), the host relays it */
/* 0x4eaf70 */
void menucom_on_player_info_packet(int unused, PktPlayerInfo *pkt)
{
    (void)unused;
    if (g_net_abort != 0)
        return;
    CS_ENTER((*(CRITICAL_SECTION * *)&g_crit_sect));
    if (g_packet_session_info.local_slot >= 0
        && (short)packet_find_slot_by_id(g_packet_session_info.local_slot) == pkt->slot) {
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
        return;
    }
    memcpy(&g_menucom_player_info[pkt->slot], pkt, 0x3c);
    g_dirty_players = 1;
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
    if (g_is_host != 0) {
        if (g_d651c == 2)
            return;
        packet_send(0, (char *)pkt, 0x3c);
    }
}

/* car header packet (only handled when g_is_host != 0): remember the car, open a transfer if it is unknown */
/* 0x4eb050 */
void menucom_on_car_header_host(int unused, PktCarHeader *pkt, int len)
{
    (void)unused; (void)len;
    g_menucom_car_transfer.done = 0;
    if (g_is_host == 0) {
        g_menucom_car_transfer.done = 1;
        return;
    }
    g_xfer_car_id = pkt->car_id;
    g_xfer_flags = pkt->car_flags;
    g_xfer_3b9 = pkt->car_field_3b9;
    g_xfer_class = pkt->car_class;
    if (cardb_id_to_index(g_xfer_car_id) != -1) {
        g_menucom_car_transfer.done = 1;
        return;
    }
    menucom_open_car_transfer(&g_menucom_car_transfer, 0, pkt->data_size);
}

/* same as the host variant, but only handled when g_is_host == 0 */
/* 0x4eb100 */
void menucom_on_car_header_client(int unused, PktCarHeader *pkt, int len)
{
    (void)unused; (void)len;
    g_menucom_car_transfer.done = 0;
    if (g_is_host != 0) {
        g_menucom_car_transfer.done = 1;
        return;
    }
    g_xfer_car_id = pkt->car_id;
    g_xfer_flags = pkt->car_flags;
    g_xfer_3b9 = pkt->car_field_3b9;
    g_xfer_class = pkt->car_class;
    if (cardb_id_to_index(g_xfer_car_id) != -1) {
        g_menucom_car_transfer.done = 1;
        return;
    }
    menucom_open_car_transfer(&g_menucom_car_transfer, 0, pkt->data_size);
}

/* 0x4eb1b0 */
void menucom_on_car_chunk_host(int unused, unsigned char *pkt, int len)
{
    (void)unused;
    menucom_receive_car_chunk(&g_menucom_car_transfer, pkt + 1, len - 1);
}

/* 0x4eb1e0 */
void menucom_on_car_chunk_client(int unused, unsigned char *pkt, int len)
{
    (void)unused;
    menucom_receive_car_chunk(&g_menucom_car_transfer, pkt + 1, len - 1);
}

/* start receiving a car: in memory (buffer != 0) or into the temp file Data\Carp.txt (buffer == 0) */
/* 0x4eb210 */
int menucom_open_car_transfer(NetCarTransfer *xfer, void *buffer, unsigned int total_size)
{
    xfer->done = 0;
    xfer->total_size = total_size;
    xfer->received = 0;
    if (buffer != 0) {
        xfer->file = 0;
        xfer->buffer = buffer;
        return 0;
    }
    strcpy((&g_xfer_path), main_get_dir_string(0));
    fe_path_add_backslash((&g_xfer_path));
    strcat((&g_xfer_path), "Data\\Carp.txt");
    xfer->file = nfs4_fopen((&g_xfer_path), "wb");
    if (xfer->file == 0) {
        char *name = strrchr(CS_PATH_FILE, '\\') != 0 ? strrchr(CS_PATH_FILE, '\\') + 1 : CS_PATH_FILE;

        fatal_error("AMF=%d %s(%d) '%s'.\n", 0x32, name, 0x45a, (&g_xfer_path));
        return -1;
    }
    return 0;
}

/* append a received chunk; when complete, install the transferred car (or switch to the memory pass) */
/* 0x4eb320 */
int menucom_receive_car_chunk(NetCarTransfer *xfer, void *data, unsigned int len)
{
    char dir[300];
    char path[300];
    char *p;

    if (xfer->done != 0)
        return 0;
    if (xfer->file != 0) {
        if (fwrite(data, len, 1, (FILE *)xfer->file) == 0) {
            fclose((FILE *)xfer->file);
            xfer->file = 0;
            xfer->done = 1;
            return -1;
        }
    } else {
        memcpy(xfer->buffer + xfer->received, data, len);
    }
    xfer->received += len;
    if (xfer->received != xfer->total_size)
        return 0;
    if (xfer->file != 0) {
        /* the temp file with the car name/attributes is complete: now receive the VIV in memory */
        fclose((FILE *)xfer->file);
        xfer->file = 0;
        menucom_open_car_transfer(&g_menucom_car_transfer, (&g_xfer_name), 300);
        return 0;
    }
    xfer->done = 1;
    strcpy(dir, main_get_dir_string(1));
    fe_path_add_backslash(dir);
    strcat(dir, "Cars");
    fe_path_add_backslash(dir);
    p = strrchr(dir, '\\');
    cardb_alloc_user_car_dir_name(p + 1);
    nfs4_mkdir(dir);
    fe_path_add_backslash(dir);
    strcat(dir, "Carp.txt");
    fe_copy_file(dir, (&g_xfer_path));
    nfs4_unlink((&g_xfer_path));
    strcpy(path, dir);
    p = strrchr(path, '\\') + 1;
    strcpy(p, "car.viv");
    fe_copy_file(path, cardb_get_plac_viv_path());
    cardb_append_carp_txt(path);
    cardb_load_all_cars();
    cardb_cur_set_id(&g_xfer_car_id);
    cardb_cur_set_name((&g_xfer_name));
    cardb_cur_set_flags(g_xfer_flags);
    cardb_cur_set_3b9((unsigned char)g_xfer_3b9);
    cardb_cur_set_class(g_xfer_class);
    cardb_cur_set_flag8();
    cardb_load_all_cars();
    return 0;
}

/* fill and send the car header packet (pkt[0] = type set by the caller); opens the car VIV and
   positions it at the car's data; returns the opened FILE* */
/* 0x4eb5d0 */
void *menucom_send_car_header(unsigned char *pkt, int car)
{
    char dir[300];
    char path[300];
    CarRecord *rec;
    int *idp;
    void *file;
    unsigned int offset, size;
    char *p;

    rec = cardb_get_by_index(car);
    idp = cardb_get_id_ptr(car);
    pkt[1] = (unsigned char)*idp;
    cardb_build_car_dir_path(car, dir);
    fe_path_add_backslash(dir);
    strcat(dir, "carp.txt");
    strcpy(path, dir);
    p = strrchr(path, '\\');
    p++;
    sprintf(p, "car.VIV");
    g_viv_header = viv_load_header(path, (void **)&file);
    p = strrchr(dir, '\\');
    p++;
    viv_find_entry_by_path(g_viv_header, p, &offset, &size);
    fseek(file, offset, 0);
    *(unsigned int *)(pkt + 8) = size;
    *(unsigned int *)(pkt + 4) = rec->flags;
    pkt[2] = cardb_get_field_3b9(car);
    pkt[3] = (unsigned char)cardb_get_class(car);
    strcpy((&g_xfer_name), cardb_get_display_name(car));
    packet_send(0, (char *)pkt, 0xc);
    return file;
}

/* stream `size` bytes of the car file in 0xf8-byte packets, then the 300-byte name buffer; 0 ok, -1 read error */
/* 0x4eb760 */
int menucom_send_car_data(unsigned char *pkt, void *file, int size)
{
    int remaining = size;
    int n, off;

    while (remaining > 0) {
        n = remaining < 0xf8 ? remaining : 0xf8;
        if (fread(pkt + 1, n, 1, file) == 0)
            return -1;
        timer_dispatch(0);
        packet_send(0, (char *)pkt, n + 1);
        remaining -= n;
    }
    if (g_viv_header != 0)
        viv_close(g_viv_header, (void **)&file);
    else
        fclose(file);
    remaining = 300;
    off = 0;
    while (remaining > 0) {
        n = remaining < 0xf8 ? remaining : 0xf8;
        memcpy(pkt + 1, (&g_xfer_name) + off, n);
        off += n;
        timer_dispatch(0);
        packet_send(0, (char *)pkt, n + 1);
        remaining -= n;
    }
    return 0;
}

/* send our car (and, for the host, the cars the peers lack) and wait for the acks of every peer */
/* 0x4eb870 */
void menucom_transfer_cars_to_peers(void)
{
    unsigned char hdr[12];
    unsigned char buf[0xfc];
    unsigned char hdr2[12];
    unsigned char buf2[0xfc];
    int i, slot, s, idx;
    void *file;
    int *idp;

    if (g_is_host != 0) {
        for (i = 0; (short)i < g_packet_session_info.num_players; i++)
            packet_wait_all_acks(0x1e, (short)i + 0xf, g_d651c == 2 ? PUMP_CB : 0);
    } else {
        slot = (short)packet_find_slot_by_id(g_packet_session_info.local_slot);
        idp = cardb_get_id_ptr(g_cur_caridx);
        for (i = 0; (short)i < g_packet_session_info.num_players; i++) {
            s = packet_find_slot_by_id((short)i);
            if ((short)s != -1 && (short)s == slot && cardb_is_flag40_or_flag4_by_id(idp) != 0) {
                hdr[0] = 0x12;
                file = menucom_send_car_header(hdr, g_cur_caridx);
                buf[0] = 0x13;
                menucom_send_car_data(buf, file, *(int *)(hdr + 8));
            }
            packet_wait_all_acks(0x1e, (short)i + 0xf, g_d651c == 2 ? PUMP_CB : 0);
        }
    }
    if (g_is_host == 0) {
        for (i = 0; (short)i < g_packet_session_info.num_players; i++)
            packet_wait_all_acks(0x1e, (short)i + 0x17, g_d651c == 2 ? PUMP_CB : 0);
    } else {
        for (i = 0; (short)i < g_packet_session_info.num_players; i++) {
            s = packet_find_slot_by_id((short)i);
            if ((short)s == -1) {
                packet_wait_all_acks(0x1e, (short)i + 0x17, g_d651c == 2 ? PUMP_CB : 0);
                continue;
            }
            idx = cardb_id_to_index(g_menucom_player_info[(short)s].car_id);
            if ((short)idx == -1)
                fatal_error("host doesn't have car installed, But it should!!!");
            if (cardb_is_flag40_or_flag4_by_id_val(g_menucom_player_info[(short)s].car_id) != 0) {
                file = 0;
                hdr2[0] = 0x14;
                file = menucom_send_car_header(hdr2, (short)idx);
                buf2[0] = 0x15;
                menucom_send_car_data(buf2, file, *(int *)(hdr2 + 8));
            }
            packet_wait_all_acks(0x1e, (short)i + 0x17, g_d651c == 2 ? PUMP_CB : 0);
        }
    }
}
