/* seg126: network session layer (host/join/enumerate sessions, provider list, player slots, peer queue). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include "plat_win32.h"

/* ---- globals (unnamed in nfs4_globals.h) ---- */
#define NET_SESS         ((void *)&DAT_00823d48)      /* transport session object */
#define NET_SESS_NAME    ((char *)&DAT_00823d14)
#define NET_SESS_ADDR    ((NetPeerAddr *)&DAT_00823d6c)
#define NET_VERSIONS     ((char *)&DAT_00823cb0)
#define PROV(i)          ((NetProviderEntry *)&g_net_providers + (i))
#define SLIST(i)         ((NetSessionEntry *)&g_net_session_list + (i))
#define PEER(i)          ((NetPeerAddr *)&g_net_peer_addrs + (i))
#define CONN(i)          (&g_packet_conns[i])
#define GUID_COMMON      ((void *)&DAT_005bd03c)
#define TEXT_NET_ERROR   0x2f9

/* net_reset_state: (re)initialise the session layer in "NPS online" mode; returns room_connect_game_server() */
/* 0x4f15a0 */
int net_reset_state(void)
{
    int i;
    g_d6518 = 3;
    g_d651c = 2;
    g_net_flag_7c4d40 = 1;
    g_conntype = 4;
    g_net_provider = 0;
    g_packet_session_info.type = 1;
    g_packet_session_info.slot_ids[0] = 0;
    for (i = 1; i < 8; i++)
        g_packet_session_info.slot_ids[i] = -1;
    net_init_packet_queue();
    g_net_paused = 1;
    packet_init();
    return room_connect_game_server();
}

/* net_join_game: join a session, polling poll_fn until the host answers; 1 = joined */
/* 0x4f1630 */
int net_join_game(void *poll_fn)
{
    int start;
    packet_reset_state(1);
    g_is_host = 0;
    g_packet_session_info.num_players = 0;
    g_packet_session_info.local_slot = -2;
    if (net_reset_state() == 0)
        return 0;
    npsq_show_wait_dialog(1, "Contacting game host.");
restart:
    start = g_ticks;
    while (g_flag_6514 == 0) {
        if (((int (*)(void))poll_fn)() != 0 || g_net_abort != 0)
            return 0;
        if (g_ticks > start + 0x80) {
            packet_send_type2(0);
            goto restart;
        }
    }
    g_d651c = g_packet_session_info.net_mode;
    return 1;
}

/* net_host_game: start hosting; 1 = ok */
/* 0x4f16d0 */
int net_host_game(void)
{
    packet_reset_state(1);
    g_net_deadline = 0x0fffffff;
    g_is_host = 1;
    g_packet_session_info.num_players = 1;
    g_packet_session_info.local_slot = 0;
    if (net_reset_state() != 0)
        return 1;
    return 0;
}

/* net_select_provider: 1 if a provider of this type is in the list (gathering the list first if needed) */
/* 0x4f1720 */
int net_select_provider(int type)
{
    int i;
    for (i = 0; i < g_net_prov_count; i++)
        if (PROV(i)->type == type)
            return 1;
    net_init_providers();
    for (i = 0; i < g_net_prov_count; i++)
        if (PROV(i)->type == type)
            return 1;
    return 0;
}

/* net_enum_sessions: open the provider, enumerate the sessions (net_add_session_if_new) and sort them by name.
   Returns the ADDRESS of the session counter (0x823f3c). Original bug: the heap flags are "saved" into a local
   that is overwritten with 0x10 before use, so the global ends up as 0x10 on every path. */
/* 0x4f17c0 */
short *net_enum_sessions(int a, void *b, int provider, void *c)
{
    unsigned char opt[10];
    unsigned char flag;
    int saved_flags;
    int idx, count, i, j, min;
    char name[0x40];
    NetSessionEntry tmp;

    memcpy(opt, (void *)&DAT_008244e0, 10);
    flag = DAT_005bd05c;
    saved_flags = 0x10;
    g_net_sess_count = 0;
    idx = net_find_provider_index(provider);
    if (g_net_provider != provider) {
        if (g_net_provider != 0)
            ntrans_close_session(NET_SESS);
        g_net_provider = 0;
        if (ntrans_open_session(NET_SESS, 0, GUID_COMMON, (int *)PROV(idx)->guid, 0, opt, b) == 0)
            goto done;
        g_net_provider = provider;
    }
    if (c != 0)
        timer_register(c, 4, 0);
    if (ntrans_sess_vcall_10(NET_SESS, net_add_session_if_new, a, &flag) == 0) {
        if (c != 0)
            timer_unregister(c);
        goto done;
    }
    if (c != 0)
        timer_unregister(c);
    if (g_net_sess_count > 1) {
        count = g_net_sess_count;
        /* selection sort of the session list by name */
        for (i = 0; i < count; i++) {
            min = i;
            strcpy(name, SLIST(i)->name);
            for (j = i; j < count; j++) {
                if (strcmp(name, SLIST(j)->name) > 0) {
                    min = j;
                    strcpy(name, SLIST(j)->name);
                }
            }
            if (min != i) {
                tmp = *SLIST(i);
                *SLIST(i) = *SLIST(min);
                *SLIST(min) = tmp;
            }
        }
    }
done:
    (*(int *)&g_heap_default_flags) = saved_flags;
    return &g_net_sess_count;
}

/* net_create_session: open the transport session for hosting a game named `name` on provider `type` */
/* 0x4f1a30 */
int net_create_session(char *name, int type)
{
    unsigned char flag;
    int idx, i, opts, saved;
    void *cb;
    int outbuf[3];

    flag = DAT_005bd05d;
    idx = net_find_provider_index(type);
    packet_reset_state(1);
    g_d6518 = 3;
    g_net_deadline = 0x0fffffff;
    g_packet_session_info.type = 1;
    g_packet_session_info.local_slot = 0;
    g_packet_session_info.num_players = 1;
    g_packet_session_info.slot_ids[0] = 0;
    for (i = 1; i < 8; i++)
        g_packet_session_info.slot_ids[i] = -1;
    net_init_packet_queue();
    strcpy(NET_SESS_NAME, name);
    if (g_d651c == 0)
        g_net_sess_opt = 2;
    else
        g_net_sess_opt = 8;
    if (g_net_provider != 0)
        ntrans_close_session(NET_SESS);
    g_net_provider = 0;
    if (PROV(idx)->unk_14 != 0) {
        cb = 0;
        opts = 0;
    } else {
        cb = (void *)net_on_player_join_callback;       /* net_on_player_join_callback */
        opts = 0x406;
    }
    if (ntrans_open_session(NET_SESS, cb, GUID_COMMON, (int *)PROV(idx)->guid, opts, outbuf, name) == 0) {
        ui_show_message_text_id(TEXT_NET_ERROR);
        packet_reset_state(0);
        return 0;
    }
    g_net_provider = type;
    packet_init();
    if (PROV(idx)->unk_14 != 0) {
        saved = (*(int *)&g_heap_default_flags);
        (*(int *)&g_heap_default_flags) = 0x10;
        if (ntrans_sess_vcall_1c(NET_SESS, NET_SESS_NAME, &flag, net_enqueue_if_room) == 0) {
            (*(int *)&g_heap_default_flags) = 0;              /* original bug: stores the (zero) result instead of the saved flags */
            ui_show_message_text_id(TEXT_NET_ERROR);
            netconn_close_all();
            menucom_shutdown();
            packet_reset_state(0);
            return 0;
        }
        (*(int *)&g_heap_default_flags) = saved;
    }
    g_net_paused = 1;
    return 1;
}

/* net_start_client_session: join through the chosen provider; 1 = connected and versions exchanged */
/* 0x4f1c50 */
int net_start_client_session(void *host_arg)
{
    unsigned char flag;
    int idx, n;
    NetConn *rec;

    flag = DAT_005bd05e;
    idx = net_find_provider_index(g_net_provider);
    packet_reset_state(1);
    g_packet_session_info.local_slot = -2;
    g_packet_session_info.type = 1;
    g_is_host = 0;
    g_d6518 = 3;
    g_d651c = 1;
    if (PROV(idx)->unk_14 != 0) {
        n = ntrans_sess_vcall_14(NET_SESS, host_arg, &flag);
        if (n <= 0) {
            ui_show_message_text_id(TEXT_NET_ERROR);
            packet_reset_state(0);
            return 0;
        }
        while (g_net_waitflag == 0) {
            if (packet_poll_cancel() != 0) {
                net_close_session();
                packet_reset_state(0);
                return 0;
            }
        }
    }
    packet_init();
    g_net_deadline = g_ticks + 0x1e00;
    rec = net_fill_player_record(NET_SESS_ADDR, 0);
    if (netconn_attach_provider(rec, 0xfa, 7, NET_SESS) == 0) {
        ui_show_message_text_id(TEXT_NET_ERROR);
        g_net_abort = 1;
        packet_shutdown();
        g_net_deadline = -1;
        return 0;
    }
    while (g_net_conns_dirty == 0) {
        if (packet_poll_cancel() != 0 || g_net_abort != 0) {
            ui_show_message_text_id(TEXT_NET_ERROR);
            g_net_abort = 1;
            packet_shutdown();
            g_net_deadline = -1;
            return 0;
        }
    }
    g_net_deadline = -1;
    g_d651c = g_packet_session_info.net_mode;
    if (packet_exchange_version(0, 0, (unsigned char *)NET_VERSIONS) == 0) {
        if (NET_VERSIONS[0] != 0)
            netmenu_show_version_mismatch(NET_VERSIONS);
        else
            ui_show_message_text_id(TEXT_NET_ERROR);
        g_net_abort = 1;
        packet_shutdown();
        return 0;
    }
    return 1;
}

/* net_open_provider_2: open the transport session on provider type 2; 1 = open */
/* 0x4f1e40 */
int net_open_provider_2(void *a)
{
    unsigned char opt[10];
    memcpy(opt, (void *)&DAT_008244f0, 10);
    if (g_net_provider == 2)
        return 1;
    if (g_net_provider != 0)
        ntrans_close_session(NET_SESS);
    g_net_provider = 0;
    if (ntrans_open_session(NET_SESS, 0, GUID_COMMON, (int *)PROV(net_find_provider_index(2))->guid, 0x406, opt, a) == 0) {
        ui_show_message_text_id(TEXT_NET_ERROR);
        return 0;
    }
    g_net_provider = 2;
    return 1;
}

/* net_copy_session_addr: resolve addr_in through the provider and copy the 20 byte session address to out */
/* 0x4f1ef0 */
int net_copy_session_addr(char *addr_in, void *out)
{
    if (g_net_provider == 2 && addr_in != 0) {
        if (ntrans_prov_vcall_38_opt(NET_SESS, addr_in, 0x406, NET_SESS_ADDR) != 0) {
            memcpy(out, NET_SESS_ADDR, 0x14);
            return 1;
        }
        ui_show_message_text_id(TEXT_NET_ERROR);
    }
    return 0;
}

/* net_poll_session: per-frame session pump; returns the "connections changed" flag (low 16 bits sign-extended) */
/* 0x4f1f70 */
int net_poll_session(void)
{
    short result = 0;
    short i;
    NetQueueEntry e;
    NetConn *rec;

    if (g_d6518 != 3)
        return 0;
    if (g_is_host == 0)
        return packet_clear_pending_flag();
    if (g_d651c != 2) {
        for (i = 0; i < 7; i++) {
            if (CONN(i)->active == 0 && CONN(i)->link_state != 0) {
                net_send_player_state(CONN(i));
                result = 1;
            }
        }
    }
    while (net_queue_is_empty() == 0) {
        if (list_pop((&g_net_queue), 0, &e) == 0)
            return 0;
        for (i = 0; i < 8; i++)
            if (CONN(i)->active == 0)
                break;
        g_net_deadline = g_ticks + 0x280;
        rec = net_fill_player_record(&e.addr, i);
        if (g_d651c != 2 && netconn_attach_provider(rec, 0xfa, 7, NET_SESS) == 0) {
            net_poll_receive(&e.addr);
        } else {
            g_packet_session_info.num_players++;
            result = 1;
            packet_exchange_version(rec, 0, 0);
        }
        g_net_deadline = 0x0fffffff;
    }
    result |= g_net_conns_dirty;
    if (result != 0)
        packet_broadcast_session_info();
    return result;
}

/* net_resend_pending_players: re-send the state of every peer whose slot request is still "requested" (2) */
/* 0x4f2110 */
void net_resend_pending_players(void)
{
    int i;
    for (i = 1; i < g_net_slots; i++) {
        if ((&g_net_pending)[i] == 2) {
            net_send_player_state(g_packet_peer_conns[i]);
            (&g_net_pending)[i] = 1;
        }
    }
}

/* net_flush_player_queue: drop the connection of a peer slot */
/* 0x4f2160 */
void net_flush_player_queue(int slot)
{
    g_net_conns_dirty = 1;
    netconn_close(g_packet_peer_conns[slot]);
    ntrans_sess_vcall_34(NET_SESS, &g_packet_peer_conns[slot]->addr);
}

/* net_request_player_slot: poll the peer and, once, ask the host for the slot (packet 0x11 + slot table) */
/* 0x4f21a0 */
void net_request_player_slot(int slot)
{
    char msg[18];
    net_poll_receive(&g_packet_peer_conns[slot]->addr);
    if (g_net_paused == 0 && slot <= 7 && slot >= 0) {
        CS_ENTER((LPCRITICAL_SECTION)g_net_cs);
        if ((&g_net_pending)[slot] == 0) {
            (&g_net_pending)[slot] = 2;
            CS_LEAVE((LPCRITICAL_SECTION)g_net_cs);
            msg[0] = 0x11;
            msg[1] = 0;                     /* uninitialised in the original */
            memcpy(&msg[2], (&g_net_pending), 16);
            g_net_conns_dirty = 1;
            packet_send(0, msg, 0x12);
        } else {
            CS_LEAVE((LPCRITICAL_SECTION)g_net_cs);
        }
    }
}

/* net_store_pending_guid: copy the 16 byte slot table out of a packet (pkt+2) */
/* 0x4f2270 */
void net_store_pending_guid(int unused, void *pkt, int unused2)
{
    (void)unused;
    (void)unused2;
    memcpy((&g_net_pending), (char *)pkt + 2, 16);
}

/* net_pause_session */
/* 0x4f22b0 */
void net_pause_session(void)
{
    if (g_is_host != 0 && g_net_abort == 0 && g_net_paused == 0 && g_d6518 == 3) {
        if (g_d651c != 2) {
            if (PROV(net_find_provider_index(g_net_provider))->unk_14 != 0)
                ntrans_sess_vcall_28(NET_SESS);
        }
        g_net_paused = 1;
    }
}

/* net_resume_session */
/* 0x4f2320 */
void net_resume_session(void)
{
    if (g_is_host != 0 && g_net_abort == 0 && g_net_paused != 0 && g_d6518 == 3) {
        if (g_d651c != 2) {
            if (PROV(net_find_provider_index(g_net_provider))->unk_14 != 0)
                ntrans_sess_vcall_24(NET_SESS, 0);
        }
        g_net_paused = 0;
    }
}

/* net_close_session */
/* 0x4f23a0 */
void net_close_session(void)
{
    int i;
    if (g_d6518 == 3) {
        if (g_d651c != 2) {
            if (g_is_host != 0) {
                for (i = 0; i < 7; i++)
                    if (CONN(i)->link_state != 0)
                        net_send_player_state(CONN(i));
                if (g_net_paused != 0 && PROV(net_find_provider_index(g_net_provider))->unk_14 != 0)
                    ntrans_sess_vcall_24(NET_SESS, 1);
            }
            if (PROV(net_find_provider_index(g_net_provider))->unk_14 != 0)
                ntrans_sess_vcall_2c_checked(NET_SESS);
        }
        g_net_paused = 0;
    }
}

/* net_get_deadline */
/* 0x4f2490 */
int net_get_deadline(void)
{
    return g_net_deadline;
}

/* net_fill_player_record: initialise connection slot `slot` for a peer address */
/* 0x4f24a0 */
NetConn *net_fill_player_record(NetPeerAddr *addr, short slot)
{
    NetConn *rec = CONN(slot);
    rec->timeout_a = (short)(g_timer_rate_hz / 4);
    rec->timeout_b = rec->timeout_a;
    rec->timeout_c = rec->timeout_b;
    memcpy(&rec->addr, addr, 0x14);
    if (g_d651c == 2)
        rec->active = 1;
    return rec;
}

/* net_send_player_state: close (or deactivate) a connection that has a link */
/* 0x4f2540 */
void net_send_player_state(NetConn *rec)
{
    if (rec != 0 && rec->link_state != 0) {
        if (g_d651c == 2) {
            rec->active = 0;
        } else {
            netconn_close(rec);
            ntrans_sess_vcall_34(NET_SESS, &rec->addr);
        }
        g_net_conns_dirty = 1;
    }
}

/* net_gather_providers: build the provider list (transport providers + TCP + EA NPS) */
/* 0x4f25a0 */
void net_gather_providers(int a, int b, unsigned int c)
{
    NetProviderEntry *p;
    timer_dispatch(0);
    g_net_prov_count = 0;
    if (ntrans_foreach_provider((void *)(uintptr_t)net_provider_enum_callback, a, b, c) == 0)
        return;
    if (g_net_tcp_ok != 0) {
        p = PROV(g_net_prov_count);
        p->type = 2;
        strncpy(p->name, "TCP", 15);
        p->name[14] = 0;
        memcpy(p->guid, (void *)&DAT_005bd04c, 16);
        p->unk_14 = 0;
        g_net_prov_count++;
    }
    if (ras_has_network_connection() == 0) {
        g_net_prov_count = 0;                 /* original: the whole list is dropped */
        return;
    }
    p = PROV(g_net_prov_count);
    p->type = 3;
    strncpy(p->name, "EA NPS", 15);
    p->name[14] = 0;
    memcpy(p->guid, (void *)&DAT_005bd04c, 16);
    p->unk_14 = 0;
    g_net_prov_count++;
}

/* net_init_providers: create the slot-table lock and gather the provider list once */
/* 0x4f2790 */
void net_init_providers(void)
{
    int saved = (*(int *)&g_heap_default_flags);
    (*(int *)&g_heap_default_flags) = 0x10;
    if (g_net_cs == 0)
        g_net_cs = cs_create();
    if (g_net_prov_count == 0) {
        g_d651c = 1;
        ipx_register_provider("IPX");
        if (tcp_register_provider("TCP gather") != 0)
            g_net_tcp_ok = 1;
        net_gather_providers(0x2580, 100, 8);
    }
    (*(int *)&g_heap_default_flags) = saved;
}

/* net_find_provider_index: index of the provider of this type, or -1 */
/* 0x4f2830 */
int net_find_provider_index(int type)
{
    int i;
    for (i = 0; i < g_net_prov_count; i++)
        if (PROV(i)->type == type)
            return i;
    return -1;
}

/* net_provider_enum_callback: ntrans_foreach_provider callback; appends one provider (max 7) */
/* 0x4f2890 */
int net_provider_enum_callback(unsigned char *guid, char *name, int c, int d)
{
    NetProviderEntry *p;
    (void)c;
    (void)d;
    timer_dispatch(0);
    if (g_net_prov_count >= 7)
        return 0;
    p = PROV(g_net_prov_count);
    if (strstr(name, "DirectPlay") != 0) {
        /* original: p->type is not set on this path */
        if (strstr(name, "IPX") != 0)
            strncpy(p->name, "DirectPlay IPX", 15);
        else if (strstr(name, "TCP") != 0)
            strncpy(p->name, "DirectPlay TCP", 15);
    } else {
        p->type = 1;
        strncpy(p->name, name, 15);
    }
    p->name[14] = 0;
    memcpy(p->guid, guid, 16);
    p->unk_14 = 1;
    g_net_prov_count++;
    return 1;
}

/* net_add_session_if_new: session enumeration callback; adds (name, 4 info bytes, addr) when the addr is new */
/* 0x4f2a20 */
int net_add_session_if_new(void *sess, char *rec, int c, NetPeerAddr *addr)
{
    int i, n;
    NetSessionEntry *e;
    (void)c;
    if (g_net_sess_count >= 20)
        return 0;
    for (i = 0; g_net_sess_count > i; i++)
        if (ntrans_prov_vcall_40(sess, addr, &SLIST(i)->addr) != 0)
            return 1;
    n = g_net_sess_count;
    e = SLIST(n);
    strcpy(e->name, rec);
    for (i = 0; i < 4; i++)
        e->info[i] = (unsigned char)rec[0x20 + i];
    memcpy(&e->addr, addr, 0x14);
    g_net_sess_count++;
    return 1;
}

/* net_enqueue_if_room: callback; queue rec (addr at +0, name at +0x48) while the session has room */
/* 0x4f2b30 */
int net_enqueue_if_room(int a, char *rec, int c, int d)
{
    (void)a;
    (void)c;
    (void)d;
    if (g_net_paused != 0 && list_count((&g_net_queue)) + g_packet_session_info.num_players < 8) {
        net_enqueue_packet(rec + 0x48, (NetPeerAddr *)rec);
        return 1;
    }
    return 0;
}

/* net_on_player_join_callback: a peer showed up; queue it as "P n" when new */
/* 0x4f2b90 */
int net_on_player_join_callback(int a, NetPeerAddr *addr)
{
    char name[12];
    (void)a;
    if (g_net_paused != 0 && list_count((&g_net_queue)) + g_packet_session_info.num_players < 8) {
        if (net_add_peer_addr_if_new(addr) == 0)
            return 1;
        sprintf(name, "P %d", list_count((&g_net_queue)) + g_packet_session_info.num_players);
        net_enqueue_packet(name, addr);
        return 1;
    }
    return 0;
}

/* net_enqueue_name_if_room: queue `name` with an address made of the 32-bit `id` (rest zero) */
/* 0x4f2c20 */
int net_enqueue_name_if_room(char *name, unsigned int id)
{
    NetPeerAddr addr;
    memset(&addr, 0, sizeof(addr));
    *(unsigned int *)&addr = id;
    if (g_net_paused != 0 && list_count((&g_net_queue)) + g_packet_session_info.num_players < 8) {
        net_enqueue_packet(name, &addr);
        return 1;
    }
    return 0;
}

/* net_poll_receive: forget the peer address entries that match addr (non-NPS, no DirectPlay-style provider) */
/* 0x4f2ca0 */
void net_poll_receive(NetPeerAddr *addr)
{
    int i;
    if (g_d651c != 2 && g_d6518 == 3) {
        if (PROV(net_find_provider_index(g_net_provider))->unk_14 == 0) {
            for (i = 0; i < 7; i++)
                if (ntrans_prov_vcall_40(NET_SESS, addr, PEER(i)) != 0)
                    memclear(PEER(i), 0x14);
        }
    }
}

/* net_add_peer_addr_if_new: store addr in the first empty peer slot unless it is already known */
/* 0x4f2d50 */
int net_add_peer_addr_if_new(NetPeerAddr *addr)
{
    int i;
    unsigned int j;
    int empty;
    for (i = 0; i < 7; i++)
        if (ntrans_prov_vcall_40(NET_SESS, addr, PEER(i)) != 0)
            return 0;
    for (i = 0; i < 7; i++) {
        empty = 1;
        for (j = 0; j < 0x14; j++) {
            if (PEER(i)->raw[j] != 0) {
                empty = 0;
                break;
            }
        }
        if (empty) {
            memcpy(PEER(i), addr, 0x14);
            return 1;
        }
    }
    return 0;
}

/* net_init_packet_queue: create/clear the join queue (item 0x1f bytes, compare = net_peer_addr_equals) */
/* 0x4f2e40 */
void net_init_packet_queue(void)
{
    unsigned int desc[PSIZE(ListDesc) / 4];   /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */
    memset(desc, 0, sizeof(desc));
    *(void **)PSLOT(ListDesc, desc, 0x4) = (void *)net_peer_addr_equals;   /* descriptor +0x04: match callback */
    desc[4] = 0x1f;
    desc[5] = 0;
    desc[6] = 1;
    list_create((&g_net_queue), desc);
    list_clear((&g_net_queue));
    memclear(PEER(0), 0x8c);
}

/* net_queue_is_empty */
/* 0x4f2ea0 */
int net_queue_is_empty(void)
{
    if (list_count((&g_net_queue)) > 0)
        return 0;
    return 1;
}

/* net_peer_addr_equals: list match function, compares the 20 byte address with rec+0xb */
/* 0x4f2ec0 */
int net_peer_addr_equals(NetPeerAddr *addr, NetQueueEntry *rec)
{
    return memcmp(addr, &rec->addr, 0x14) == 0;
}

/* net_enqueue_packet: replace any queued entry with the same address by (name, addr) */
/* 0x4f2f10 */
void net_enqueue_packet(char *name, NetPeerAddr *addr)
{
    NetQueueEntry e;
    memset(&e, 0, sizeof(e));
    strcpy(e.name, name);
    memcpy(&e.addr, addr, 0x14);
    while (list_remove((&g_net_queue), addr) != 0)
        ;
    list_push((&g_net_queue), &e);
}
