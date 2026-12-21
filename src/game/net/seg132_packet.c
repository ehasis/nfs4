/* seg132: network packet layer (game\packet.c: packet_*, session info, acks, version exchange) and car dynamics (cardyn_*). */
#include "nfs4.h"
#include "plat_win32.h"
#include <strings.h>
#include <math.h>
#include <ctype.h>
#include <string.h>
#include "plat_ini.h"

/* ---- packet layer globals ---- */

typedef void (*PktHandler)(NetConn *conn, unsigned char *msg, int len);

#define PKT_LOCK(cs)   CS_ENTER((LPCRITICAL_SECTION)(cs))
#define PKT_UNLOCK(cs) CS_LEAVE((LPCRITICAL_SECTION)(cs))

/* Sends msg (len < 0xfa unless NPS mode) on conn, or on every active connection when conn is NULL;
   retries with growing sleeps for up to 2000 ms, then sets the error flags (or asks for the player slot). */
/* 0x4fb400 */
void packet_send(NetConn *conn, char *msg, unsigned int len)
{
    int remaining, tries, i, ok;

    if (g_net_abort != 0)
        return;
    if (len >= 0xfa && g_d651c != 2) {
        g_net_abort = 1;
        return;
    }
    if (g_d651c == 2) {
        if (msg[0] == 0x0e)
            npsq_send_message_async(conn, msg, len);
        else
            npsq_send_message(conn, msg, len);
        return;
    }
    if (g_is_host == 0 || g_d651c == 0) {
        /* client: single connection */
        if (g_packet_conns[0].active == 0)
            return;
        if (netconn_forward_masked_word(&g_packet_conns[0], msg, len) != 0)
            return;
        if (msg[0] == 9 && g_d651c == 1)
            return;
        remaining = 2000;
        tries = 0;
        while (remaining > 0 && g_packet_conns[0].active != 0 && g_net_abort == 0) {
            thread_sleep(tries * 50 + 10);
            if (netconn_forward_masked_word(&g_packet_conns[0], msg, len) != 0)
                return;
            tries++;
            remaining -= tries * 50 + 10;
        }
        g_net_abort = 1;
        g_net_abort2 = 1;
        return;
    }
    if (conn != NULL) {
        if (conn->active == 0)
            return;
        if (netconn_forward_masked_word(conn, msg, len) != 0)
            return;
        remaining = 2000;
        tries = 0;
        while (remaining > 0 && conn->active != 0 && g_net_abort == 0) {
            thread_sleep(tries * 50 + 10);
            if (netconn_forward_masked_word(conn, msg, len) != 0)
                return;
            tries++;
            remaining -= tries * 50 + 10;
        }
        if (g_d6518 == 3) {
            net_request_player_slot((short)packet_find_conn_index(conn));
            return;
        }
        g_net_abort = 1;
        g_net_abort2 = 1;
        return;
    }
    /* host, conn == NULL: broadcast to the 7 peer connections */
    for (i = 0; i < 7; i++) {
        if (g_packet_conns[i].active == 0)
            continue;
        if (netconn_forward_masked_word(&g_packet_conns[i], msg, len) != 0)
            continue;
        if (msg[0] == 0x0e)
            continue;
        ok = 0;
        remaining = 2000;
        tries = 0;
        while (remaining > 0 && g_packet_conns[i].active != 0 && g_net_abort == 0) {
            thread_sleep(tries * 50 + 10);
            if (netconn_forward_masked_word(&g_packet_conns[i], msg, len) != 0) {
                ok = 1;
                break;
            }
            tries++;
            remaining -= tries * 50 + 10;
        }
        if (!ok) {
            if (g_d6518 == 3)
                net_request_player_slot((short)packet_find_conn_index(&g_packet_conns[i]));
            else {
                g_net_abort = 1;
                g_net_abort2 = 1;
            }
        }
    }
}

/* Clears the ack/flag tables, re-inits the 8 connection callback sets, back to host-idle state. */
/* 0x4fb790 */
void packet_reset_state(int clear_error)
{
    int i;

    g_packet_session_info.num_players = 1;
    memset(&g_pkt_tbl_c0, 0, 0x2c);
    memset(((char *)&g_peer_slots), 0, 0x10);
    memset(((char *)&g_net_pending), 0, 0x10);
    for (i = 0; i < 8; i++)
        packet_init_conn_callbacks(&g_packet_conns[i]);
    g_is_host = 1;
    g_net_abort = 0;
    g_d6518 = 0;
    if (clear_error != 0)
        g_net_abort2 = 0;
}

/* Stores the packet layer callbacks in a connection record. */
/* 0x4fb840 */
void packet_init_conn_callbacks(NetConn *conn)
{
    if (conn != NULL) {
        conn->cancel_cb = (void (*)(void))(uintptr_t)packet_should_cancel;
        conn->on_closed_cb = (void (*)(void))(uintptr_t)packet_on_conn_closed;
        conn->dispatch_cb = (void (*)(void))(uintptr_t)packet_dispatch_message;
        conn->aux_cb = NULL;
    }
}

/* Connection callback +0x24: calls the handler for msg[0] (< 0x16) from the table at 0x5bd284. */
/* 0x4fb880 */
int packet_dispatch_message(NetConn *conn, unsigned char *msg, int len)
{
    if (g_net_abort == 0 && msg[0] < 0x16)
        (((PktHandler *)&DAT_005bd284))[msg[0]](conn, msg, len);
    return 1;
}

/* Connection callback +0x1c: the connection closed. */
/* 0x4fb8e0 */
int packet_on_conn_closed(NetConn *conn)
{
    int idx;

    g_net_conns_dirty = 1;
    if (g_d6518 == 3 && g_is_host != 0) {
        idx = (short)packet_find_conn_index(conn);
        if (idx > -1)
            net_request_player_slot(idx);
        if (g_d651c == 2 && conn != NULL)
            conn->active = 0;
    } else {
        g_net_abort = 1;
        g_net_abort2 = 1;
    }
    return 0;
}

/* Connection callback +0x18: 1 if the session deadline passed (connected host) or the abort key is set. */
/* 0x4fb960 */
int packet_should_cancel(void)
{
    if (g_is_host != 0 && g_d6518 == 3) {
        if (net_get_deadline() < g_ticks)
            return 1;
    }
    if (g_key_abort != 0)
        return 1;
    return 0;
}

/* Resets the packet tables and the 8 connection records. */
/* 0x4fb9c0 */
void packet_init(void)
{
    int i;

    chat_init_lists();
    (&g_peer_version)[0] = 0;
    g_net_timeout = 0xc80;
    for (i = 0; i < 0x16; i++)
        (((short *)&g_pkt_tbl_c0))[i] = 0;
    for (i = 0; i < 8; i++) {
        (&g_peer_slots)[i] = 0;
        (&g_net_pending)[i] = 0;
    }
    g_latency = 0;
    g_flag_6514 = 0;
    menucom_init();
    if (g_d651c != 2) {
        (*(int *)&g_heap_default_flags) = 0x10;
        netconn_init_lists();
        (*(int *)&g_heap_default_flags) = 0;
    }
    memclear(g_packet_conns, sizeof(g_packet_conns));   /* 0x380 on i686; the NetConn blocks too on x86-64 */
    for (i = 0; i < 8; i++)
        packet_init_conn_callbacks(&g_packet_conns[i]);
}

/* Pumps timers; if cancelling, waits for the abort key to be released. Returns the cancel state. */
/* 0x4fbab0 */
int packet_poll_cancel(void)
{
    int r;

    timer_dispatch(0);
    r = packet_should_cancel();
    if (r != 0) {
        do {
        } while (g_key_abort != 0);
    }
    return r;
}

/* Tells the peers we leave (type 7, value 0xc), closes the transport, resets the layer. */
/* 0x4fbae0 */
void packet_shutdown(void)
{
    char msg[4];

    if (g_is_host != 0) {
        if (g_d651c != 2 || npsq_get_state(5) != 0) {
            msg[0] = 7;
            msg[1] = 0;     /* uninitialised in the original */
            *(short *)(msg + 2) = 0xc;
            packet_send(NULL, msg, 4);
        }
    }
    if (g_d651c != 2) {
        net_close_session();
        netconn_close_all();
    }
    menucom_shutdown();
    packet_reset_state(0);
    g_net_flag_7c4d40 = 0;
}

/* Index (1..num_players-1) of conn in the peer table, or -1. */
/* 0x4fbb50 */
int packet_find_conn_index(NetConn *conn)
{
    int i;

    if (conn != NULL) {
        for (i = 1; (short)i < g_packet_session_info.num_players; i++) {
            if (g_packet_peer_conns[(short)i] == conn)
                return i;
        }
    }
    return -1;
}

/* Index of id in the 8 slot ids of the session info, or -1. */
/* 0x4fbba0 */
int packet_find_slot_by_id(short id)
{
    int i;

    for (i = 0; (short)i < 8; i++) {
        if (g_packet_session_info.slot_ids[(short)i] == id)
            return i;
    }
    return -1;
}

/* Host: builds the session info (player list, peer table), sends it to every peer, then the session options. */
/* 0x4fbbf0 */
void packet_broadcast_session_info(void)
{
    short i;
    int j;
    PktSessionInfo buf;

    g_packet_session_info.local_slot = 0;
    g_packet_session_info.num_players = 1;
    g_packet_session_info.type = 1;
    g_packet_session_info.net_mode = g_d651c;
    g_net_conns_dirty = 0;
    g_packet_session_info.user_ids[0] = npsq_get_game_user_id();
    for (i = 0; i < 7; i++) {
        if (g_packet_conns[i].active != 0) {
            int n = g_packet_session_info.num_players;
            g_packet_peer_conns[n] = &g_packet_conns[i];
            if (g_d651c == 2)
                g_packet_session_info.user_ids[n] = *(unsigned int *)g_packet_conns[i].addr.raw;
            g_packet_session_info.num_players++;
        }
    }
    g_packet_session_info.slot_ids[0] = 0;
    (&g_net_pending)[0] = 0;
    for (j = 1; (short)j < 8; j++) {
        (&g_net_pending)[(short)j] = 0;
        g_packet_session_info.slot_ids[(short)j] = (short)packet_find_conn_index(&g_packet_conns[(short)j - 1]);
    }
    memcpy(&buf, &g_packet_session_info, 0x3c);
    PKT_LOCK(g_crit_sect);
    for (j = 1; (short)j < g_packet_session_info.num_players; j++) {
        buf.local_slot = (short)j;
        packet_send(g_packet_peer_conns[(short)j], (char *)&buf, 0x3c);
    }
    PKT_UNLOCK(g_crit_sect);
    menucom_send_session_options();
}

/* Handler type 1: copies the received session info over the local one and rebuilds the connection ids (NPS mode). */
/* 0x4fbdc0 */
void packet_on_session_info(NetConn *conn, PktSessionInfo *msg, int len)
{
    int i, k;
    unsigned int zero;

    (void)conn; (void)len;

    if (g_flag_6514 != 0)
        PKT_LOCK(g_crit_sect);
    for (i = 0; i < 8; i++)
        (&g_net_pending)[i] = 0;
    memcpy(&g_packet_session_info, msg, 0x3c);
    g_net_conns_dirty = 1;
    if (g_d651c == 2) {
        k = 0;
        for (i = 0; i < 8; i++) {
            if ((unsigned int)npsq_get_game_user_id() != g_packet_session_info.user_ids[i]) {
                const unsigned int *src;
                if (i < g_packet_session_info.num_players) {
                    g_packet_conns[k].active = 1;
                    src = &g_packet_session_info.user_ids[i];
                } else {
                    zero = 0;
                    g_packet_conns[k].active = 0;
                    src = &zero;
                }
                *(unsigned int *)g_packet_conns[k].addr.raw = *src;
                k++;
            }
        }
    }
    if (g_flag_6514 != 0)
        PKT_UNLOCK(g_crit_sect);
    g_flag_6514 = 1;
}

/* If a session-info-pending flag is set, clears it (under the lock) and returns 1. */
/* 0x4fbf40 */
int packet_clear_pending_flag(void)
{
    if (g_net_conns_dirty == 0)
        return 0;
    PKT_LOCK(g_crit_sect);
    g_net_conns_dirty = 0;
    PKT_UNLOCK(g_crit_sect);
    return 1;
}

/* Sends a type-7 sync message with seq and waits (pumping timers) until every peer (host) or the host (client)
   echoes it; timeout = seconds * 128 ticks (0 = none); cancel_cb can abort the wait. */
/* 0x4fbf90 */
void packet_wait_all_acks(int seconds, int seq, int (*cancel_cb)(void))
{
    int timeout, i;
    char msg[4];

    if (g_d6518 == 0)
        return;
    timeout = seconds << 7;
    if (g_net_abort != 0)
        return;
    if (timeout != 0)
        timeout += g_ticks;
    msg[0] = 7;
    msg[1] = 0;     /* uninitialised in the original */
    *(short *)(msg + 2) = (short)seq;
    if (g_is_host == 0) {
        /* client: wait for the host's echo */
        while (g_hs_flag_ce != seq) {
            timer_dispatch(0);
            if (g_net_abort != 0 || g_packet_conns[0].active == 0) {
                g_net_abort = 1;
                g_net_abort2 = 1;
                g_hs_flag_ce = 0;
                return;
            }
            if (timeout != 0 && g_ticks > timeout) {
                g_net_abort = 1;
                g_net_abort2 = 1;
                g_hs_flag_ce = 0;
                return;
            }
            if (cancel_cb != NULL && cancel_cb() != 0) {
                g_net_abort = 1;
                g_net_abort2 = 1;
                return;
            }
        }
        PKT_LOCK(g_ack_lock);
        if (g_hs_flag_ce == seq)
            g_hs_flag_ce = 0;
        PKT_UNLOCK(g_ack_lock);
        packet_send(&g_packet_conns[0], msg, 4);
    } else {
        packet_send(NULL, msg, 4);
        for (i = 1; i < g_packet_session_info.num_players; i++) {
            if (g_packet_peer_conns[i]->active == 0 || (&g_net_pending)[i] != 0) {
                (&g_peer_slots)[i] = 0;
                continue;
            }
            while ((&g_peer_slots)[i] != seq) {
                short err;
                timer_dispatch(0);
                err = g_net_abort;
                if (err != 0) {
                    (&g_peer_slots)[i] = 0;
                    return;
                }
                if (g_packet_peer_conns[i]->active == 0) {
                    (&g_peer_slots)[i] = err;
                    net_request_player_slot(i);
                    break;
                }
                if (timeout != 0 && g_ticks > timeout) {
                    (&g_peer_slots)[i] = 0;
                    *(short *)(msg + 2) = 0xc;
                    packet_send(g_packet_peer_conns[i], msg, 4);
                    net_request_player_slot(i);
                    break;
                }
                if (cancel_cb != NULL && cancel_cb() != 0) {
                    g_net_abort = 1;
                    g_net_abort2 = 1;
                    return;
                }
            }
            PKT_LOCK(g_ack_lock);
            if ((&g_peer_slots)[i] == seq)
                (&g_peer_slots)[i] = 0;
            PKT_UNLOCK(g_ack_lock);
        }
    }
}

/* Handler type 7: records the echoed sync seq (client: single value, host: per peer); 0xc on a client = disconnect. */
/* 0x4fc260 */
void packet_on_ack(NetConn *conn, PktAck *msg, int len)
{
    int idx;

    (void)len;

    if (g_is_host != 0) {
        PKT_LOCK(g_ack_lock);
        idx = (short)packet_find_conn_index(conn);
        if (idx < 0) {
            PKT_UNLOCK(g_ack_lock);
            return;
        }
        (&g_peer_slots)[idx] = msg->seq;
    } else {
        if (msg->seq == 0xc) {
            if (g_net_abort == 0) {
                g_net_abort = 1;
                g_net_abort2 = 1;
            }
            return;
        }
        PKT_LOCK(g_ack_lock);
        g_hs_flag_ce = msg->seq;
    }
    PKT_UNLOCK(g_ack_lock);
}

/* Sends an 8-byte type-2 message {2, value} to the host connection. */
/* 0x4fc340 */
void packet_send_type2(int value)
{
    int msg[2];

    msg[0] = 2;     /* bytes 1..3 uninitialised in the original (zeroed here) */
    msg[1] = value;
    packet_send(&g_packet_conns[0], (char *)msg, 8);
}

/* Handler: host only; msg[1] == 0 broadcasts the session info, == 1 starts the version exchange. */
/* 0x4fc370 */
void packet_on_connect_request(NetConn *conn, unsigned int *msg, int len)
{
    (void)len;
    if (g_is_host != 0) {
        if (msg[1] == 0)
            packet_broadcast_session_info();
        else if (msg[1] == 1)
            packet_exchange_version(conn, NULL, NULL);
    }
}

/* Host: sends our version string to conn; client: waits for the host's version and compares it with ours
   (fatal_error "Game Versions Differ" unless out_versions is given, which then receives both strings).
   Returns 1 if equal / not cancelled. */
/* 0x4fc3f0 */
int packet_exchange_version(NetConn *conn, int (*cancel_cb)(void), unsigned char *out_versions)
{
    int result, last;
    char msg[0x33];
    char *file;

    result = 1;
    last = g_ticks;
    if (out_versions != NULL) {
        out_versions[0] = 0;
        out_versions[0x32] = 0;
    }
    msg[0] = 0;
    strncpy(&msg[1], (&g_local_version), 0x32);
    msg[0x32] = 0;
    if (g_is_host != 0) {
        packet_send(conn, msg, 0x33);
    } else {
        while ((&g_peer_version)[0] == 0) {
            timer_dispatch(0);
            if (cancel_cb != NULL && cancel_cb() != 0) {
                result = 0;
                break;
            }
            if (g_key_abort != 0) {
                result = 0;
                break;
            }
            if (g_net_abort != 0) {
                result = 0;
                break;
            }
            if (cancel_cb() != 0 || g_net_abort != 0)   /* unconditional call: crashes if cancel_cb is NULL (original) */
                return 0;
            if (g_d651c == 2 && last + 0x40 < g_ticks) {
                packet_send_type2(1);
                last = g_ticks;
            }
        }
        if (result != 0 && strcmp((&g_peer_version), &msg[1]) != 0) {
            if (out_versions == NULL) {
                file = strrchr(&DAT_0059b9bd, 0x5c);
                if (file == NULL)
                    file = &DAT_0059b9e5;
                else
                    file = strrchr(&DAT_0059b9d1, 0x5c) + 1;
                fatal_error(&DAT_0059b9f9, 0, file, 0x588, (&g_local_version), (&g_peer_version));
            } else {
                strncpy((char *)out_versions, (&g_local_version), 0x32);
                out_versions[0x31] = 0;
                strncpy((char *)out_versions + 0x32, (&g_peer_version), 0x32);
                out_versions[0x63] = 0;
            }
            result = 0;
        }
    }
    (&g_peer_version)[0] = 0;
    return result;
}

/* Handler type 0: stores the peer's version string. */
/* 0x4fc5b0 */
void packet_on_version_message(NetConn *conn, PktVersion *msg, int len)
{
    (void)conn; (void)len;
    bcopy(msg->version, (&g_peer_version), 0x32);
}

/* Client: sends a type-3 time request {3, now} to the host. */
/* 0x4fc5e0 */
void packet_send_time_request(void)
{
    int msg[2];

    if (g_is_host == 0) {
        msg[0] = 3;     /* bytes 1..3 uninitialised in the original (zeroed here) */
        msg[1] = g_ticks;
        packet_send(NULL, (char *)msg, 8);
    }
}

/* Type-3 reply: client computes the round trip in ms (min 1); host relays the message to conn. */
/* 0x4fc620 */
void packet_update_latency(NetConn *conn, PktWordMsg *msg, int len)
{
    int now;

    (void)len;

    if (g_is_host != 0) {
        if (conn != NULL)
            packet_send(conn, (char *)msg, 8);
        return;
    }
    now = g_ticks;
    if (now < msg->value) {
        g_latency = 0;
        return;
    }
    g_latency = (short)((now - msg->value) * 1000 >> 7);
    if (g_latency == 0)
        g_latency = 1;
}

/* String of the directory table at 0x5bd2dc. */
/* 0x4fc9d0 */
char *main_get_dir_string(int idx)
{
    return (&DAT_005bd2dc)[idx];
}

/* [NFS4] Language (default "english"), lowercased, looked up in the 6 names at 0x5bd160 (english, german, french,
   spanish, italian, swedish) -> language index 0x8287b8 (0 when unknown). Modern Patch asm: keeps every register
   but EAX (left as the last strcmp result, not used by main_run_app_loop). */
/* 0x4fc9d8 */
void lang_read_setting(void)
{
    char buf[0x10];
    char *p;
    int i;

    re_ini_get_string(&g_ini_nfs4, &DAT_0059a718, &DAT_005bd35c, buf, 0x10);
    for (p = buf;; p++) {               /* rt_strlower_regs: NUL included */
        *p = (char)tolower((unsigned char)*p);
        if (*p == 0)
            break;
    }
    for (i = 0; i < 6; i++)
        if (strcmp((&DAT_005bd160)[i], buf) == 0)
            break;
    if (i == 6)
        i = 0;
    g_language = i;
}

/* ======================= car dynamics (cardyn_*) ======================= */
#define PF(p, off)   (*(float *)((char *)(p) + (off)))      /* float at byte offset */
#define PI(p, off)   (*(int *)((char *)(p) + (off)))
#define PB(p, off)   (*(unsigned char *)((char *)(p) + (off)))


/* tuning applies unless the game mode is 1 or 2 or the level is >= 2 */
#define TUNE_ALLOWED()   (g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2)

/* Applies the RacerSetup tuning values (engine, gearing, brakes, grip...) to the car performance block and
   derives the per-gear helper tables and engine_derived. */
/* 0x4fcad0 */
void cardyn_apply_tuning_to_car_params(Car *car)
{
    float *tune;
    CarPerf *perf;
    CC_F32 float tmp, v, lo, hi;
    int i, a, b;

    car->tuned_flag = 0;
    if (car->setup->car_index >= 0 && car->setup->car_index <= 0x31) {
        if (g_trackmode == 4 && car->setup->variant != 0)
            car->tuned_flag = 1;
        if (cardb_get_class(cardb_id_to_index(car->setup->car_id)) == 0)
            car->tuned_flag = 1;
        if (cardb_flag_0x01_by_id(&car->setup->car_id) != 0)
            car->tuned_flag = 1;
    }
    car->perf->top_speed_cap = car->perf->max_velocity;
    if ((car->flags & 2) != 0)
        memcpy(car->setup->tuning, (((float *)&g_default_data)), 7 * sizeof(float));
    if (g_trackmode == 1 || g_trackmode == 2 || g_conntype > 1)
        memcpy(car->setup->tuning, (((float *)&g_default_data)), 7 * sizeof(float));
    tune = car->setup->tuning;
    car->tuning_scale[0] = (float)cardyn_tuning_to_scale(&car->setup->tuning[6], 0);
    car->tuning_scale[1] = (float)cardyn_tuning_to_scale(&car->setup->tuning[6], 1);
    car->tuning_scale[2] = (float)cardyn_tuning_to_scale(&car->setup->tuning[6], 2);
    car->tuning_scale[3] = (float)cardyn_tuning_to_scale4(&car->setup->tuning[6]);
    if (g_racer_setups[car->car_id].trans_mode == 1 && ((*(unsigned int *)&g_flags_d30) & 4) == 0) {
        /* automatic transmission: use the automatic gear tables */
        perf = car->perf;
        perf->gear_count = perf->gear_count_auto;
        perf->final_gear = perf->final_gear_auto;
        for (i = 0; i < 8; i++) {
            car->perf->gear_ratios[i] = car->perf->gear_ratios_auto[i];
            car->perf->gear_efficiency[i] = car->perf->gear_efficiency_auto[i];
            car->perf->vel_to_rpm_ratio[i] = car->perf->vel_to_rpm_ratio_auto[i];
        }
    }
    if (tune[2] != DAT_005ba270 && TUNE_ALLOWED()) {
        perf = car->perf;
        perf->min_steer_accel = tune[2] * perf->min_steer_accel;
        tmp = (tune[2] - DAT_005ba270) * DAT_0059bb70 + DAT_005ba270;
        perf = car->perf;
        perf->front_grip_bias = perf->front_grip_bias * tmp;
        lo = DAT_0059bb74;
        v = perf->front_grip_bias;
        perf->front_grip_bias = v >= lo ? v : lo;
        hi = DAT_0059bb78;
        v = perf->front_grip_bias;
        perf->front_grip_bias = v <= hi ? v : hi;
        tmp = (1.0f - tune[2]) * DAT_0059bb7c;
        tmp = tmp * perf->turning_circle_radius;
        perf->turning_circle_radius = perf->turning_circle_radius + tmp;
    }
    if (tune[1] != DAT_005ba26c && TUNE_ALLOWED()) {
        perf = car->perf;
        perf->front_brake_bias = perf->front_brake_bias - tune[1];
    }
    if (g_tune_nitro != 0 && TUNE_ALLOWED()) {
        perf = car->perf;
        perf->front_brake_bias = perf->front_brake_bias + DAT_0059bb80;
    }
    perf = car->perf;
    hi = DAT_0059bb84;
    v = perf->front_brake_bias;
    perf->front_brake_bias = v <= hi ? v : hi;
    perf = car->perf;
    lo = DAT_0059bb88;
    v = perf->front_brake_bias;
    perf->front_brake_bias = v >= lo ? v : lo;
    if (tune[4] != DAT_005ba278 && TUNE_ALLOWED()) {
        perf = car->perf;
        perf->g_transfer_factor = tune[4] * perf->g_transfer_factor;
        lo = DAT_0059bb88;
        v = perf->g_transfer_factor;
        perf->g_transfer_factor = v >= lo ? v : lo;
        perf = car->perf;
        hi = DAT_0059bb8c;
        v = perf->g_transfer_factor;
        perf->g_transfer_factor = v <= hi ? v : hi;
        perf = car->perf;
        perf->pitch_roll_factor = perf->pitch_roll_factor / math_fpass(tune[4]);
    }
    if (g_tune_nitro != 0 && TUNE_ALLOWED()) {
        perf = car->perf;
        perf->g_transfer_factor = perf->g_transfer_factor + DAT_0059bb90;
    }
    if (tune[5] != DAT_005ba27c && TUNE_ALLOWED()) {
        tmp = (tune[5] + DAT_0059bb94) * DAT_0059bb98 + 1.0f;
        perf = car->perf;
        perf->aero_downforce_mult = perf->aero_downforce_mult * tmp;
        perf = car->perf;
        perf->max_velocity = perf->max_velocity / ((tune[5] - (*(float *)&g_default_data)) * DAT_0059bb80 + 1.0f);
    }
    if (tune[0] != (*(float *)&g_default_data) && TUNE_ALLOWED()) {
        perf = car->perf;
        a = (perf->engine_redline_rpm + perf->engine_min_rpm) / 2 / 500 + 3;
        b = perf->engine_redline_rpm / 500 + 3;
        for (i = 0; i < 0x15; i++) {
            perf = car->perf;
            tmp = (tune[0] + DAT_0059bb94) * DAT_0059bb9c * perf->torque_curve[i];
            tmp = ((double)(a - i) / (double)(b - a)) * tmp;
            perf = car->perf;
            perf->torque_curve[i] = perf->torque_curve[i] + tmp;
        }
        perf = car->perf;
        perf->max_velocity = ((tune[0] - (*(float *)&g_default_data)) * DAT_0059bba0 + 1.0f) * perf->max_velocity;
    }
    if (((*(unsigned int *)&g_flags_d30) & 1) != 0) {
        for (i = 0; i < 0x15; i++) {
            perf = car->perf;
            perf->torque_curve[i] = perf->torque_curve[i] * DAT_0059bba4;
        }
        perf = car->perf;
        perf->max_velocity = perf->max_velocity * DAT_0059bba4;
    }
    for (i = 0; i < car->perf->gear_count; i++) {
        if (((*(unsigned int *)&g_flags_d30) & 1) != 0) {
            perf = car->perf;
            v = perf->gear_efficiency[i];
            perf->gear_efficiency[i] = v >= 1.0f ? v : 1.0f;
        }
        if (tune[3] != DAT_005ba274 && g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2) {
            perf = car->perf;
            perf->vel_to_rpm_ratio[i] = tune[3] * perf->vel_to_rpm_ratio[i];
        }
        perf = car->perf;
        if ((*(unsigned int *)&perf->vel_to_rpm_ratio[i] & 0x7fffffff) == 0)
            car->gear_ratio_inv[i] = 0.01f;
        else
            car->gear_ratio_inv[i] = 1.0f / perf->vel_to_rpm_ratio[i];
        perf = car->perf;
        car->gear_scale[i] = (perf->vel_to_rpm_ratio[i] / perf->mass) * DAT_0059bba0;
        perf = car->perf;
        car->gear_scale[i] = perf->gear_efficiency[i] * car->gear_scale[i];
        perf = car->perf;
        car->gear_inv_ratio[i] = 1.0f / ((float)perf->engine_redline_rpm * car->gear_ratio_inv[i]);
    }
    perf = car->perf;
    if (tune[3] != DAT_005ba274 && TUNE_ALLOWED())
        perf->max_velocity = perf->max_velocity / tune[3];
    perf = car->perf;
    i = cc_fistp((double)perf->max_velocity * (double)PF(perf, 0x94 + perf->gear_count * 4));
    {
        CC_F32 float tq;
        perf = car->perf;
        tq = perf->torque_curve[i / 500];
        tq = tq * PF(car, 0x4b4 + perf->gear_count * 4);
        perf = car->perf;
        tq = tq / PF(perf, 0xd4 + perf->gear_count * 4);
        if (g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2)
            car->engine_derived = tq / ((1.0f + car->setup->tuning[5]) * DAT_0059bba8);
        else
            car->engine_derived = tq * DAT_0059bbac;
    }
    perf = car->perf;
    car->engine_derived = car->engine_derived / (perf->max_velocity * DAT_0059bbb0 * perf->max_velocity * perf->max_velocity);
    car->engine_derived = car->engine_derived * DAT_0059bbb4;
}

/* Returns its argument (reads two unrelated globals, no effect). */
/* 0x4fd550 */
int cardyn_identity_int(int x)
{
    return x;
}

/* Test/AI driver: computes throttle (0x468 accumulator, 0x450) and brake (0x451) for the car from the look-ahead
   target speed, with steering smoothing in 0x20c/0x210. */
/* 0x4fd580 */
void cardyn_ai_update_throttle_brake(Car *car)
{
    int brake_adj = 0, dir = 7, steer_in, steer_n, n, t, v, heading;
    CC_F32 float scale = 1.0f, spd;
    CC_F32 float f1;
    CC_F32 float ratio;
    CC_F32 float cutoff;

    if (g_reverse_dir != 0)
        dir = -7;
    steer_in = (car->input_steer + 0x100) - car->input_steer_b;
    t = car->ground_heading - car->heading_angle;
    if (t < 0)
        t = -t;
    if (0x400 - t < t)
        t = 0x400 - t;
    if (t > 0x100) {
        n = car->track_pos.node - 10;
        if (n < 0)
            n += g_track_node_count;
    } else {
        n = car->track_pos.node + 10;
        if (n >= g_track_node_count)
            n -= g_track_node_count;
    }
    heading = rbody_scale_float_to_int(n);
    g_tmp_828610 = heading - car->ground_heading;
    if (g_tmp_828610 > 0x200)
        g_tmp_828610 = g_tmp_828610 - 0x400;
    else if (g_tmp_828610 < -0x200)
        g_tmp_828610 = g_tmp_828610 + 0x400;
    g_tmp_828610 = (g_tmp_828610 + car->unk_20c * 7) / 8;
    car->unk_20c = g_tmp_828610;
    cutoff = (float)car->perf->gradual_turn_cutoff;
    if (fabs((double)g_tmp_828610) > cutoff) {
        cutoff = (float)car->perf->medium_turn_cutoff;
        if (fabs((double)g_tmp_828610) >= cutoff) {
            cutoff = (float)car->perf->sharp_turn_cutoff;
            if (fabs((double)g_tmp_828610) >= cutoff)
                scale = car->perf->extreme_turn_speed_mod;
            else
                scale = car->perf->sharp_turn_speed_mod;
        } else {
            scale = car->perf->medium_turn_speed_mod;
        }
    }
    if (dir >= 0) {
        n = car->track_pos.node + dir;
        if (n >= g_track_node_count)
            n = car->track_pos.node + dir - g_track_node_count;
    } else {
        n = car->track_pos.node + dir;
        if (n < 0)
            n = car->track_pos.node + dir + g_track_node_count;
    }
    spd = aitrack_get_speed_file_speed(n, 0);
    spd = spd * scale;
    f1 = spd - car->local_vel[2];
    steer_n = steer_in;
    if (steer_in > car->unk_210) {
        v = car->unk_210 + 0x20;
        steer_n = v > steer_in ? steer_in : v;
    } else if (steer_in < car->unk_210) {
        v = car->unk_210 - 0x20;
        steer_n = v > steer_in ? v : steer_in;
    }
    car->unk_210 = steer_n;
    if ((f1 < 0.0f && car->throttle_accum > 0x100) || (*(int *)&f1 > 0x3f800000 && car->throttle_accum < 0x100))
        car->throttle_accum = 0x100;
    if (*(int *)&f1 > 0x3f800000) {
        t = cc_fistp((double)f1 * (double)DAT_0059bbb8);
        brake_adj = t + 4 > 0x10 ? 0x10 : t + 4;
    } else if (0.0f > f1) {
        t = cc_fistp((double)f1 * (double)DAT_0059bbbc);
        brake_adj = t - 8 > -0x18 ? t - 8 : -0x18;
    } else {
        int rp = cc_fistp((double)car->local_vel[2] * (double)car->perf->vel_to_rpm_ratio[car->gear]);
        if (car->rpm > car->perf->engine_min_rpm)
            ratio = (float)((rp - car->perf->engine_min_rpm) / (car->perf->engine_redline_rpm - car->perf->engine_min_rpm));
        else
            ratio = 0.0f;
        car->throttle_accum = cc_fistp((double)ratio * (double)DAT_0059bbc0) + 0x100;
    }
    v = car->throttle_accum + brake_adj;
    car->throttle_accum = v > steer_n ? steer_n : v;
    car->throttle_accum = car->throttle_accum > 0 ? car->throttle_accum : 0;
    if (car->throttle_accum >= 0xff) {
        v = car->throttle_accum - 0x100;
        if (v < 0)
            v = 0;
        car->throttle = (unsigned char)v;
        car->brake = 0;
    } else {
        car->throttle = 0;
        car->brake = (unsigned char)(0xff - (unsigned char)car->throttle_accum);
    }
}

/* Torque table entry idx (clamped 0..20). */
/* 0x4fda70 */
float cardyn_get_torque_table_entry(Car *car, int idx)
{
    if (idx > 0x14)
        idx = 0x14;
    if (idx <= 0)
        idx = 0;
    return car->perf->torque_curve[idx];
}

/* Engine torque at rpm: linear interpolation in the 21-entry table (500 rpm steps), scaled by engine damage. */
/* 0x4fdac0 */
float cardyn_lookup_engine_torque(Car *car, int rpm)
{
    CC_F32 float x;
    CC_F32 float fl;
    CC_F32 float diff;
    CC_F32 float a, b, slope, c, result;
    int idx;

    x = (float)rpm * DAT_0059bbc4;
    if (*(int *)&x > 0x41a00000)
        *(int *)&x = 0x41a00000;
    else if (0.0f > x)
        x = 0.0f;
    fl = (float)floor(x);
    diff = (float)fabs(x - fl);
    if ((*(unsigned int *)&diff & 0x7fffffff) != 0) {
        idx = cc_fistp(fl);
        a = car->perf->torque_curve[idx];
        b = car->perf->torque_curve[idx + 1];
        slope = b - a;
        c = a - (float)idx * slope;
        result = slope * x + c;
    } else {
        result = car->perf->torque_curve[cc_fistp(x)];
    }
    if (g_damage_mode == 0 || g_damage_mode == 2)
        result = (1.0f - car->damage_d * DAT_0059bbc8) * result;
    return result;
}

/* Which gear the automatic gearbox would pick from the rpm thresholds (0 = keep), without applying it. */
/* 0x4fdbf0 */
unsigned int cardyn_pick_auto_gear(Car *car)
{
    int A, B, half, over, g, up, dn1, dn2, r0, r2, r3;
    float slip;
    int slipbits;
    CarPerf *perf;
    int cond11;

    perf = car->perf;
    A = perf->engine_redline_rpm - perf->engine_redline_rpm / 6;
    perf = car->perf;
    B = perf->engine_redline_rpm - perf->engine_redline_rpm / 8;
    g = car->gear;
    if (g < 2)
        return 0;
    if (car->sync_hold != 0)
        return 2;
    slip = (float)fabs(car->slip_lateral);
    slipbits = *(int *)&slip;
    perf = car->perf;
    over = (double)perf->engine_redline_rpm * (double)PF(car, 0x478 + (perf->gear_count + 6) * 4) > (double)perf->max_velocity ? 1 : 0;
    perf = car->perf;
    up = g < perf->gear_count - 1 - over ? g + 1 : g;
    dn1 = g > 2 ? g - 1 : g;
    dn2 = g > 3 ? g - 2 : g;
    perf = car->perf;
    r0 = cc_fistp((double)PF(car, 0x4f4) * (double)perf->vel_to_rpm_ratio[g]);
    perf = car->perf;
    r2 = cc_fistp((double)PF(car, 0x4f4) * (double)perf->vel_to_rpm_ratio[dn1]);
    perf = car->perf;
    r3 = cc_fistp((double)PF(car, 0x4f4) * (double)perf->vel_to_rpm_ratio[dn2]);
    half = car->perf->engine_redline_rpm / 2;
    cond11 = PI(car, 0x550) > 0x3f666666;
    if (!cond11) {
        float rl = (float)car->perf->engine_redline_rpm;
        if (fabs((double)r0) > rl)
            cond11 = 1;
    }
    if (cond11) {
        if (r0 > B && g < car->perf->gear_count - 1 - over) {
            if (g == up)
                return 0;
            return up;
        }
        if ((half > r3 && dn2 == 2 && slipbits < 0x3d4ccccd) || (r3 < A && dn2 > 2 && slipbits < 0x3d4ccccd)) {
            if (g == dn2)
                goto L15;
            return dn2;
        }
L15:
        if (half > r2 && dn1 == 2 && slip < DAT_0059bbd0)
            goto L18;
        if (r2 >= A)
            return 0;
        if (dn1 <= 2)
            return 0;
        if (slipbits >= 0x3d4ccccd)
            return 0;
L18:
        if (g == dn1)
            return 0;
        return dn1;
    }
    if (half > r2 && dn1 == 2)
        goto L24;
    if (r2 >= A)
        return 0;
    if (dn1 <= 2)
        return 0;
    if (slipbits >= 0x3dcccccd)
        return 0;
L24:
    if (g == dn1)
        return 0;
    return dn1;
}


/* Adds overrev damage (damage_d) when the rpm is above 95% of the redline, scaled by amount. */
/* 0x4fe020 */
void cardyn_add_overrev_wear(Car *car, float amount)
{
    int thr;
    CC_F32 float r;

    if (g_damage_mode != 0 && g_damage_mode != 2)
        return;
    if ((*(unsigned int *)&amount & 0x7fffffff) == 0)
        return;
    if ((car->flags & 0x20) != 0)
        return;
    if (g_frame_start >= g_frame_tick)
        return;
    if ((car->flags & 1) != 0 && car->race_state == 3)
        return;
    if ((car->flags & 1) != 0 && car->race_state == 4)
        return;
    if (car->gear == 1)
        return;
    thr = car->perf->engine_redline_rpm * 0x5f / 100;
    if (car->rpm <= thr)
        return;
    r = (float)((double)car->rpm / (double)thr);
    car->damage_d = amount * r * DAT_0059bbd8 + car->damage_d;
}

/* Gear change helper of cardyn_apply_auto_shift: records the shift and plays the shift sound/jolt. */
static void auto_shift_to(Car *car, int newgear, int downflag, int snd)
{
    car->unk_454 = (unsigned char)downflag;
    car->prev_gear = car->gear;
    car->gear = (unsigned char)newgear;
    *(unsigned short *)((char *)car + 0x458) = *(unsigned short *)((char *)car->perf + 0x14);
    if (g_conntype >= 2) {
        if (g_local_slot == car->car_id)
            racesnd_update_surface_sound(-1, 0xf, 0, 0, 0, snd);
    } else {
        racesnd_update_surface_sound(-1, 0xf, 0, 0, 0, snd);
    }
}

/* Automatic gearbox decision (same rpm/slip thresholds as cardyn_pick_auto_gear) and the actual gear change. */
/* 0x4fe130 */
void cardyn_apply_auto_shift(Car *car)
{
    int A, B, half, over, g, up, dn1, dn2, r0, r2, r3, snd;
    float slip;
    int slipbits;
    CarPerf *perf;
    int cond11;

    perf = car->perf;
    A = perf->engine_redline_rpm - perf->engine_redline_rpm / 6;
    perf = car->perf;
    B = perf->engine_redline_rpm - perf->engine_redline_rpm / 8;
    g = car->gear;
    if (g < 2)
        return;
    slip = (float)fabs(car->slip_lateral);
    slipbits = *(int *)&slip;
    if (g_conntype == 1)
        snd = car->car_id != 0 ? 0xc000 : 0x3fff;
    else
        snd = 0;
    perf = car->perf;
    over = (double)perf->engine_redline_rpm * (double)PF(car, 0x478 + (perf->gear_count + 6) * 4) > (double)perf->max_velocity ? 1 : 0;
    perf = car->perf;
    up = g < perf->gear_count - 1 - over ? g + 1 : g;
    dn1 = g > 2 ? g - 1 : g;
    dn2 = g > 3 ? g - 2 : g;
    perf = car->perf;
    r0 = cc_fistp((double)PF(car, 0x4f4) * (double)perf->vel_to_rpm_ratio[g]);
    perf = car->perf;
    r2 = cc_fistp((double)PF(car, 0x4f4) * (double)perf->vel_to_rpm_ratio[dn1]);
    perf = car->perf;
    r3 = cc_fistp((double)PF(car, 0x4f4) * (double)perf->vel_to_rpm_ratio[dn2]);
    half = car->perf->engine_redline_rpm / 2;
    cond11 = PI(car, 0x550) > 0x3f666666;
    if (!cond11) {
        float rl = (float)car->perf->engine_redline_rpm;
        if (fabs((double)r0) > rl)
            cond11 = 1;
    }
    if (cond11) {
        if (r0 > B && g < car->perf->gear_count - 1 - over) {
            if (g == up)
                return;
            auto_shift_to(car, up, 0, snd);
            return;
        }
        if ((half > r3 && dn2 == 2 && slipbits < 0x3d4ccccd) || (r3 < A && dn2 > 2 && slipbits < 0x3d4ccccd)) {
            if (g != dn2) {
                auto_shift_to(car, dn2, 1, snd);
                return;
            }
        }
        if (half > r2 && dn1 == 2 && slip < DAT_0059bbe0)
            goto L21;
        if (r2 >= A)
            return;
        if (dn1 <= 2)
            return;
        if (slipbits >= 0x3d4ccccd)
            return;
L21:
        if (g == dn1)
            return;
        auto_shift_to(car, dn1, 1, snd);
        return;
    }
    if (half > r2 && dn1 == 2)
        goto L27;
    if (r2 >= A)
        return;
    if (dn1 <= 2)
        return;
    if (slipbits >= 0x3dcccccd)
        return;
L27:
    if (g == dn1)
        return;
    auto_shift_to(car, dn1, 1, snd);
}

/* Forces gear 4 when the car is slower than redline * gear_ratio_inv[2] (the original returns EDX untouched: junk). */
/* 0x4fe7a0 */
void cardyn_limit_gear_by_speed(Car *car)
{
    if ((double)car->perf->engine_redline_rpm * (double)car->gear_ratio_inv[2] > (double)car->local_vel[2] && car->gear > 4) {
        car->gear = 4;
        car->prev_gear = 3;
    }
}

/* Manual/automatic gear request state machine (reverse/neutral handling); returns unk_44f. */
/* 0x4fe800 */
unsigned int cardyn_update_desired_gear(Car *car)
{
    unsigned char sh;

    if (car->setup->net_flag_38 == 0 || g_racer_setups[car->car_id].trans_mode != 1 || car->sync_hold != 0
        || g_net_sync_on == 0 || g_frame_start + 0x3c > g_frame_tick) {
        car->unk_44f = 0;
        return 0;
    }
    sh = car->sync_hold;
    if (car->gear != 0)
        car->unk_44f = sh;
    if (car->gear_request != car->gear) {
        car->unk_44f = 0;
        return car->unk_44f;
    }
    if (fabs(vec3_length(car->local_vel)) < (double)DAT_0059bbe8 && car->input_steer_b > 0x80 && car->throttle == 0
        && (car->gear == 2 || car->gear == 1) && car->sync_hold == 0 && car->unk_44f == 0) {
        car->gear_request = car->sync_hold;
        car->unk_44f = 1;
        goto L14;
    }
    if (fabs(vec3_length(car->local_vel)) < (double)DAT_0059bbe8) {
        if ((car->input_steer > 0x80 && car->gear == 0) || (car->input_steer != 0 && car->gear == 1)) {
            if (car->throttle == 0) {
                if ((car->gear == 0 && car->unk_44f != 0) || (car->gear == 1 && car->unk_44f == 0)) {
                    car->gear_request = 2;
                    car->unk_44f = 0;
                    goto L14;
                }
            }
        }
    }
    if (car->input_steer != 0 && car->gear == 1 && car->throttle == 0 && g_racer_setups[car->car_id].trans_mode == 1) {
        car->gear_request = 2;
        car->unk_44f = 0;
        goto L14;
    }
    if (fabs(vec3_length(car->local_vel)) < (double)DAT_0059bbe8 && car->throttle == 0 && car->unk_44f == 0
        && car->input_steer < 8 && (car->gear == 0 || car->gear == 2)
        && car->perf->engine_min_rpm + 0x32 > car->rpm) {
        car->gear_request = 1;
        car->unk_44f = 0;
        car->brake = 0xff;
        car->local_vel[0] = 0.0f;
        car->local_vel[1] = 0.0f;
        car->local_vel[2] = 0.0f;
    }
L14:
    if (car->unk_44f != 0) {
        if (car->gear != 0)
            return car->unk_44f;
        sh = car->input_steer;
        car->input_steer = car->input_steer_b;
        car->input_steer_b = sh;
    }
    return car->unk_44f;
}

/* Steps the gearbox, pedals and steering feedback of the car one tick: throttle/brake ramps, shift requests,
   steering ramps, and the throttle/brake/steer values used by the grip code (0x548..0x550). */
/* 0x4feb60 */
void cardyn_update_gearbox(Car *car)
{
    int snd, d, v, idx, t, i, newg;
    unsigned char lim_up, lim_dn;
    int trans;
    CC_F32 float p;

    if (g_conntype == 1)
        snd = car->car_id != 0 ? 0xc000 : 0x3fff;
    else
        snd = 0;
    cardyn_update_desired_gear(car);
    if (car->sync_hold != 0) {
        car->steer_feedback = 0;
        car->throttle = 0;
        car->unk_454 = 0;
        car->input_steer = 0;
        car->gear_request = 1;
        car->gear = 1;
        car->input_flag_455 = 1;
        car->input_steer_b = 0xff;
        car->brake = 0xff;
        if (car->airborne_count == 0) {
            car->vel[0] = car->vel[0] * DAT_0059bbec;
            car->vel[1] = car->vel[1] * DAT_0059bbec;
            car->vel[2] = car->vel[2] * DAT_0059bbec;
            car->ang_vel[0] = car->ang_vel[0] * DAT_0059bbec;
            car->ang_vel[1] = car->ang_vel[1] * DAT_0059bbec;
            car->ang_vel[2] = car->ang_vel[2] * DAT_0059bbec;
        }
        goto tail;
    }
    lim_up = 0x10;
    lim_dn = 0x10;
    if (*(int *)&car->setup->tuning[2] > 0x3f800000 && g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2)
        lim_dn = (unsigned char)(lim_dn + (unsigned char)cc_fistp(((double)car->setup->tuning[2] + (double)DAT_0059bbf0) * (double)DAT_0059bbf4));
    d = (int)car->input_steer - (int)car->throttle;
    if (d >= 0) {
        v = (int)lim_up > d ? d : (int)lim_up;
        car->throttle = (unsigned char)(car->throttle + v);
    } else {
        v = (int)lim_dn > -d ? -d : (int)lim_dn;
        car->throttle = (unsigned char)(car->throttle - v);
    }
    if (car->setup->net_flag_34 != 0) {
        d = (int)car->input_steer_b - (int)car->brake;
        idx = car->brake >> 5;
        if (d >= 0) {
            t = cc_fistp(car->perf->brake_inc_curve[idx]);
            v = t > d ? d : t;
            car->brake = (unsigned char)(car->brake + v);
        } else {
            t = cc_fistp(car->perf->brake_dec_curve[idx]);
            v = t > -d ? -d : t;
            car->brake = (unsigned char)(car->brake - v);
        }
    } else {
        car->brake = car->input_steer_b;
    }
    if (*(short *)((char *)car + 0x458) > 0)
        (*(short *)((char *)car + 0x458))--;
    if (g_net_sync_on != 0) {
        if (g_racer_setups[car->car_id].trans_mode == 1 && g_frame_start + 0x3c > g_frame_tick)
            car->gear_request = 2;
        if (car->gear_request != car->gear) {
            trans = g_racer_setups[car->car_id].trans_mode;
            if (trans == 1) {
                if (car->gear_request < 2) {
                    if (g_local_slot == car->car_id || trans == g_conntype)
                        racesnd_update_surface_sound(-1, 0xf, 0, 0, 0, snd);
                    car->unk_454 = 0;
                    car->prev_gear = car->gear;
                    car->gear = car->gear_request;
                    *(unsigned short *)((char *)car + 0x458) = *(unsigned short *)((char *)car->perf + 0x14);
                } else if (car->gear_request == 2 && car->gear < 2) {
                    if (g_local_slot == car->car_id || g_conntype == 1)
                        racesnd_update_surface_sound(-1, 0xf, 0, 0, 0, snd);
                    car->prev_gear = car->gear;
                    newg = 2;
                    for (i = 2; i < car->perf->gear_count; i++) {
                        if (!((double)car->perf->engine_redline_rpm * (double)car->gear_ratio_inv[i] >= (double)car->local_vel[2]))
                            newg = i;
                    }
                    car->unk_454 = 0;
                    car->gear = (unsigned char)newg;
                    *(unsigned short *)((char *)car + 0x458) = *(unsigned short *)((char *)car->perf + 0x14);
                }
            } else {
                if (g_local_slot == car->car_id || g_conntype == 1)
                    racesnd_update_surface_sound(-1, 0xf, 0, 0, 0, snd);
                if (car->gear <= car->gear_request || car->gear_request <= 1)
                    car->unk_454 = 0;
                else
                    car->unk_454 = 1;
                car->prev_gear = car->gear;
                car->gear = car->gear_request;
                *(unsigned short *)((char *)car + 0x458) = *(unsigned short *)((char *)car->perf + 0x14);
                ffb_play_gear_shift_jolt(car);
            }
        }
    }
    if (car->setup->net_flag_2c != 0) {
        if ((car->input_top_byte >= 0 && car->steer_feedback < 0) || (car->input_top_byte <= 0 && car->steer_feedback > 0)) {
            d = -car->steer_feedback;
            t = cc_fistp(car->perf->turn_out_ramp);
        } else {
            d = car->input_top_byte - car->steer_feedback;
            t = cc_fistp(car->perf->turn_in_ramp);
        }
        if (d >= 0)
            car->steer_feedback += t > d ? d : t;
        else
            car->steer_feedback -= -d >= t ? t : -d;
    } else {
        car->steer_feedback = car->input_top_byte;
    }
tail:
    if (g_net_sync_on == 0)
        car->brake = 0xff;
    if (PI(car, 0x2cc) == 2)
        car->throttle = 0;
    p = (float)car->throttle * DAT_0059bbf8;
    car->unk_550 = p < 1.0f ? p : 1.0f;
    p = (float)car->brake * DAT_0059bbf8;
    car->unk_54c = p < 1.0f ? p : 1.0f;
    car->unk_548 = (float)fabs((double)(car->steer_feedback + 1)) * DAT_0059bbfc;
}

/* Body-frame velocity from the world velocity: lateral (x) and forward (z); clears the slip fields.
   (The original also contains an rpm update that can never run: it tests gear == 1 && gear != gear.) */
/* 0x4ff350 */
void cardyn_update_local_velocity(Car *car)
{
    if ((car->flags & 1) != 0 && car->race_state == 3)
        return;
    if ((car->flags & 1) != 0 && car->race_state == 4)
        return;
    car->local_vel[0] = (float)vec3_dot(car->vel, &car->heading_basis[0]);
    car->local_vel[2] = (float)vec3_dot(car->vel, &car->heading_basis[6]);
    car->unk_4e4 = 0;
    car->slip_lateral = 0.0f;
    car->slip_front = 0.0f;
    car->slip_rear = 0.0f;
}

/* Sets the forward speed from the world velocity and the engine rpm from it (not in first gear), clears slips. */
/* 0x4ff4b0 */
void cardyn_init_speed_and_rpm_limit(Car *car)
{
    car->local_vel[2] = (float)vec3_dot(car->vel, &car->heading_basis[6]);
    if (car->gear != 1) {
#define RPM_PROD ((double)car->local_vel[2] * (double)car->gear_inv_ratio[car->gear] * (double)car->perf->engine_redline_rpm)
        if (RPM_PROD >= (double)car->perf->engine_min_rpm)
            car->rpm = cc_ftoi(RPM_PROD);
        else
            car->rpm = (int)((double)car->perf->engine_min_rpm);
#undef RPM_PROD
    }
    car->unk_4e4 = 0;
    car->slip_lateral = 0.0f;
    car->slip_front = 0.0f;
    car->slip_rear = 0.0f;
}

/* Puts the drivetrain in neutral (gear 2) and zeroes accelerations, local velocities and slip. */
/* 0x4ff580 */
void cardyn_reset_drivetrain_state(void *carp)
{
    Car *car = (Car *)carp;
    int i;

    car->gear_request = 2;
    car->gear = 2;
    car->unk_44f = 0;
    for (i = 0; i < 3; i++) {
        car->accel[i] = 0.0f;
        car->ang_accel[i] = 0.0f;
        car->local_vel[i] = 0.0f;
        car->local_ang_vel[i] = 0.0f;
    }
    car->unk_4e4 = 0;
    car->slip_lateral = 0.0f;
    car->slip_front = 0.0f;
    car->slip_rear = 0.0f;
    PI(car, 0x2cc) = 0;
}

/* Per-wheel surface grip (0x528..) from the road surface type table and weather, plus the longitudinal grip
   values (0x518..0x524) from forward speed and aerodynamics. */
/* 0x4ff6b0 */
void cardyn_compute_wheel_surface_grip(Car *car)
{
    CC_F32 float aero;
    CC_F32 float up;
    CC_F32 float base, t;
    int w, s;

    aero = car->perf->aero_downforce_mult;
    up = car->ground_orient[4];
    if (*(int *)&up > 0x3f800000)
        up = 1.0f;
    else if (*(int *)&up < 0x3f400000)
        up = 0.75f;
    car->wheel_surface_grip[0] = up;
    car->wheel_surface_grip[1] = up;
    car->wheel_surface_grip[3] = up;
    car->wheel_surface_grip[2] = up;
    for (w = 0; w < 4; w++) {
        if (car->airborne_count == 0 && PFIELD(TrackPos, &car->wheels[w], quad_ptr) != NULL)
            s = PFIELD(TrackPos, &car->wheels[w], cell_ptr)[8] & 0x1f;
        else
            s = car->surface_type;
        base = (&DAT_005c0820)[s];
        if (car->tuned_flag != 0)
            base = (1.0f + base) * DAT_0059bc00;
        t = base * up;
        if (car->weather_type == 2)
            car->wheel_surface_grip[w] = t * DAT_0059bc08 * DAT_0059bc10 + car->wheel_surface_grip[w];
        else if (car->weather_type == 1)
            car->wheel_surface_grip[w] = t * DAT_0059bc08 * DAT_0059bc18 + car->wheel_surface_grip[w];
        else
            car->wheel_surface_grip[w] = t * DAT_0059bc08 + car->wheel_surface_grip[w];
        car->wheel_surface_grip[w] = car->wheel_surface_grip[w] * base;
        if (DAT_007c4cd0 != 0 || ((*(unsigned int *)&g_flags_d30) & 1) != 0)
            car->wheel_surface_grip[w] = car->wheel_surface_grip[w] * DAT_0059bc20;
    }
    aero = (1.0f - car->damage_c * DAT_0059bc00) * aero;
    if (fabs((double)car->local_vel[2]) > (double)DAT_0059bc24) {
        CC_F32 float k;
        if (DAT_007c4cd0 != 0)
            aero = aero * DAT_0059bc20;
        car->wheel_longi_grip[0] = car->local_vel[2] * aero + 1.0f;
        car->wheel_longi_grip[1] = car->local_vel[2] * aero + 1.0f;
        if (PI(car, 0x54c) > 0x3e19999a && car->perf->spoiler_type == 1) {
            car->unk_970 = 0.25f;
            k = DAT_0059bc28;
        } else {
            k = DAT_0059bc2c;
        }
        car->wheel_longi_grip[3] = car->local_vel[2] * aero * k + 1.0f;
        car->wheel_longi_grip[2] = car->local_vel[2] * aero * k + 1.0f;
    } else {
        if (DAT_007c4cd0 != 0)
            car->wheel_longi_grip[0] = aero * DAT_0059bc20 + 1.0f;
        else
            car->wheel_longi_grip[0] = 1.0f + aero;
        car->wheel_longi_grip[2] = car->wheel_longi_grip[0];
        car->wheel_longi_grip[3] = car->wheel_longi_grip[2];
        car->wheel_longi_grip[1] = car->wheel_longi_grip[3];
    }
}

/* Engine model: updates the rpm (car->rpm 0x4e0) toward the target from throttle / road speed, applies the
   auto shift or gear limit, and returns the driving force of the engine (before the wheel split).
   Locals are volatile because the original keeps each float local in memory (store rounds, use reloads). */
/* 0x4ffa20 */
float cardyn_update_engine(Car *car)
{
    CarPerf *perf;
    volatile float eng, cd, F, v38, t4, tmpf, res;
    int over, target, rpm_s, diff, delta, r6, t30, v14, v10, i, inc;
    int T[8];
    CC_F32 float c;

    over = 0;
    diff = 0;
    delta = 0;
    F = 0.0f;
    v38 = 0.0f;
    perf = car->perf;
    eng = car->engine_derived;
    cd = 0.0f;
    r6 = perf->engine_redline_rpm / 6;
    if (car->rpm > perf->engine_redline_rpm) {
        over = 1;
        if (perf->engine_redline_rpm + perf->engine_redline_rpm / 3 < car->rpm)
            car->input_flag_455 = 1;
        car->rpm = perf->engine_redline_rpm;
    }
    if (g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2)
        cd = (1.0f + car->setup->tuning[5]) * DAT_0059bc30 * DAT_0059bc34;
    else
        *(unsigned int *)&cd = 0x3e7aedcb;
    eng = (car->damage_c * DAT_0059bc38 + 1.0f) * eng;
    cd = eng * car->local_vel[2] * car->local_vel[2] * car->local_vel[2] * cd;
    if (fabs(car->local_vel[2]) > perf->max_velocity) {
        tmpf = 0.0f;
        tmpf = (float)fabs(car->local_vel[2]) - perf->max_velocity;
        tmpf = tmpf * tmpf;
        tmpf = tmpf * DAT_0059bc3c;
        cd = cd + tmpf;
    }
    /* target rpm from the throttle (unk_550), limited to [idle, redline] */
    target = cc_ftoi(((double)perf->engine_redline_rpm * (double)car->unk_550) >= (double)perf->engine_min_rpm
                       ? ((double)perf->engine_redline_rpm * (double)car->unk_550)
                       : (double)perf->engine_min_rpm);
    target = (int)((double)perf->engine_redline_rpm <= (double)target ? (double)perf->engine_redline_rpm : (double)target);
    if (car->sync_hold != 0) {
        car->rpm -= 0x96;
        car->rpm = car->rpm > perf->engine_min_rpm ? car->rpm : perf->engine_min_rpm;
        car->unk_4e8 = 0;
        car->unk_4e4 = 0;
        return 0.0f;
    }
    if (car->gear == 1 || *(short *)((char *)car + 0x458) > 0 || car->airborne_count != 0) {
        if (car->airborne_count != 0)
            target += *(int *)((char *)perf + 0x20);
        if (car->rpm < target && *(short *)((char *)car + 0x458) == 0) {
            car->rpm += 0xfa;
            t30 = car->rpm > target ? target : car->rpm;
            car->rpm = t30 > perf->engine_min_rpm ? t30 : perf->engine_min_rpm;
        } else if (*(short *)((char *)car + 0x458) > 0) {
            if (car->unk_454 != 0) {
                if (0.0f < car->unk_550) {
                    if (car->brake > 0x40)
                        v14 = *(int *)((char *)perf + 0x38 + car->gear_request * 4);
                    else
                        v14 = *(int *)((char *)perf + 0x18 + car->gear_request * 4);
                    car->rpm += v14;
                }
                t30 = car->rpm > perf->engine_redline_rpm ? perf->engine_redline_rpm : car->rpm;
                car->rpm = t30 > perf->engine_min_rpm ? t30 : perf->engine_min_rpm;
            } else {
                v14 = 0;
                if (car->perf->spoiler_type == 8)
                    v14 -= 0x19;
                else if (perf->shift_delay > 4)
                    v14 -= 0x32;
                else
                    v14 -= 0x4b;
                if (over != 0)
                    v14 = v14 + v14;
                car->rpm -= v14;
                car->rpm = car->rpm > perf->engine_min_rpm ? car->rpm : perf->engine_min_rpm;
            }
        } else {
            if (car->rpm >= target) {
                car->rpm -= 0x96;
                t30 = car->rpm > target ? car->rpm : target;
                car->rpm = t30 > perf->engine_min_rpm ? t30 : perf->engine_min_rpm;
            }
        }
        car->unk_4e8 = 0;
        car->unk_4e4 = 0;
        goto tail;
    }
    if (g_racer_setups[car->car_id].trans_mode == 1)
        cardyn_apply_auto_shift(car);
    else
        cardyn_limit_gear_by_speed(car);
    rpm_s = cc_fistp((double)car->local_vel[2] * (double)perf->vel_to_rpm_ratio[car->gear]);
    rpm_s = (int)fabs((double)rpm_s);
    F = cardyn_lookup_engine_torque(car, over != 0 ? perf->engine_redline_rpm : car->rpm) * car->gear_scale[car->gear];
    if (car->gear == 2) {
        c = car->setup->car_id == 2 ? DAT_0059bc40 : DAT_0059bc44;
        F = F <= c ? F : c;
    } else if (car->gear == 0) {
        F = F >= DAT_0059bc48 ? F : DAT_0059bc48;
    } else {
        c = car->setup->car_id == 2 ? DAT_0059bc44 : DAT_0059bc4c;
        F = F <= c ? F : c;
    }
    diff = target - rpm_s;
    if (fabs((double)diff) < DAT_0059bc50 && perf->engine_redline_rpm - 300 > target)
        diff = 0;
    delta = car->rpm - rpm_s;
    car->unk_4e4 = 0;
    car->unk_4e8 = 0;
    if ((delta > r6 && *(short *)((char *)car + 0x458) == 0 && car->gear <= 4)
        || (car->gear > 1 && PF(car, 0x4f4) < DAT_0059bc54 && car->throttle > 8)
        || (car->gear == 0 && PI(car, 0x4f4) > 0x3e99999a && car->throttle > 8)) {
        memcpy(T, &DAT_005bd3dc, 32);
        car->unk_4e4 = 1;
        if ((car->gear > 1 && PF(car, 0x4f4) < DAT_0059bc54 && car->throttle > 8)
            || (car->gear == 0 && PI(car, 0x4f4) > 0x3e99999a && car->throttle > 8))
            cardyn_add_overrev_wear(car, 0.03f);
        if (target < 2000)
            v10 = 0x7d;
        else
            v10 = T[car->gear];
        car->rpm -= delta > v10 ? v10 : delta;
    } else if (diff < 0) {
        F = -F * perf->gas_off_factor;
        if (car->gear > 1 && 0.0f > car->local_vel[2])
            F = (float)fabs(F);
        else if (car->gear < 1 && 0.0f < car->local_vel[2])
            F = -(float)fabs(F);
        i = (int)(car->gear_ratio_inv[car->gear] * DAT_0059bc4c * DAT_0059bc58);
        car->rpm += -delta > i ? i : -delta;
        if (over == 0) {
            t30 = car->rpm > target ? car->rpm : target;
            car->rpm = t30 > perf->engine_min_rpm ? t30 : perf->engine_min_rpm;
        } else {
            car->rpm = perf->engine_redline_rpm;
        }
        t4 = (float)perf->engine_redline_rpm * car->gear_ratio_inv[car->gear] * DAT_0059bc5c;
        if (fabs(car->local_vel[2]) > t4 && car->gear > 1) {
            if (car->setup->trans_mode != 1)
                cardyn_add_overrev_wear(car, 0.01f);
            car->unk_4e4 = 1;
            t4 = (float)perf->engine_redline_rpm * car->gear_ratio_inv[car->gear];
            F = (t4 / (float)fabs(car->local_vel[2])) * F;
            car->input_flag_455 = 1;
            inc = car->weather_type == 1 ? 3 : (car->weather_type == 2 ? 4 : 1);
            i = PI(car, 0x45c) + inc;
            PI(car, 0x45c) = i < 0x180 ? i : 0x180;
        } else if (car->input_flag_455 == 0) {
            PI(car, 0x45c) = 0;
        }
    } else if (diff == 0) {
        car->rpm = rpm_s > perf->engine_min_rpm ? rpm_s : perf->engine_min_rpm;
        F = cd;
    } else {
        if (delta > 200)
            car->rpm -= 0x28;
        else if (delta < -300)
            car->rpm += 0x28;
        else
            car->rpm = rpm_s > perf->engine_min_rpm ? rpm_s : perf->engine_min_rpm;
        t30 = car->rpm > target ? target : car->rpm;
        car->rpm = t30 > perf->engine_min_rpm ? t30 : perf->engine_min_rpm;
        F = F * car->unk_550;
        v38 = (float)fabs(car->slip_lateral) * DAT_0059bc60 + 1.0f;
        v38 = DAT_0059bc64 <= v38 ? DAT_0059bc64 : v38;
        F = F * v38;
    }
    if (car->rpm < perf->engine_min_rpm) {
        car->unk_4e4 = 0;
        F = cardyn_lookup_engine_torque(car, perf->engine_min_rpm) * car->gear_scale[car->gear];
        car->rpm = perf->engine_min_rpm;
        if (car->gear == 2) {
            c = car->setup->car_id == 2 ? DAT_0059bc40 : DAT_0059bc44;
            F = F <= c ? F : c;
        } else if (car->gear == 0) {
            F = F >= DAT_0059bc48 ? F : DAT_0059bc48;
        } else {
            c = car->setup->car_id == 2 ? DAT_0059bc44 : DAT_0059bc4c;
            F = F <= c ? F : c;
        }
    }
tail:
    if (car->airborne_count != 0) {
        if (0.0f > car->local_vel[2])
            res = cd;
        else
            res = -cd * DAT_0059bc38;
    } else {
        if (0.0f > car->local_vel[2])
            res = cd * DAT_0059bc68 + F;
        else
            res = F - cd;
    }
    return res;
}

/* Scale factor from one tuning value (which = 0..2: 1/clamped linear function); also resets the tuning value
   to 1.0 when the tuning is disabled (level >= 2 or game mode 1/2). */
/* 0x500750 */
float cardyn_tuning_to_scale(float *tune, int which)
{
    CC_F32 float r = 0.0f;
    CC_F32 float lo;
    CC_F32 double v;

    if (!(g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2))
        *tune = 1.0f;
    if (which == 2) {
        lo = DAT_0059bc6c;
        v = (double)DAT_0059bc78 - ((double)*tune + (double)DAT_0059bc70) * (double)DAT_0059bc74;
        r = (float)(1.0 / (v >= (double)lo ? v : (double)lo));
        r = r * DAT_0059bc7c;
    } else if (which == 1) {
        lo = DAT_0059bc80;
        v = (double)DAT_0059bc88 - ((double)*tune + (double)DAT_0059bc70) * (double)DAT_0059bc84;
        r = (float)(1.0 / (v >= (double)lo ? v : (double)lo));
        r = r * DAT_0059bc7c;
    } else {
        lo = DAT_0059bc88;
        v = (double)DAT_0059bc90 - ((double)*tune + (double)DAT_0059bc70) * (double)DAT_0059bc8c;
        r = (float)(1.0 / (v >= (double)lo ? v : (double)lo));
    }
    return r;
}

/* Fourth tuning scale: linear in tune[0]. */
/* 0x500860 */
float cardyn_tuning_to_scale4(float *tune)
{
    CC_F32 float r = 0.0f;

    if (!(g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2))
        *tune = 1.0f;
    r = DAT_0059bc98 - *tune * DAT_0059bc94;
    return r;
}

/* Tire friction limit, variant a (wheel record w: 0x28 = front flag, 0x2c = slip result): limits the slip
   force of the wheel and builds the steering force pair w[0x1c]/w[0x24]. */
/* 0x5008c0 */
void cardyn_apply_tire_friction_limit_a(Car *car, float *w)
{
    CC_F32 float limit, hyp, k, tmp, ratio, absh, s;

    if (PI(w, 0x28) != 0)
        PI(car, 0x4ec) = PI(car, 0x4ec) + 1;
    else
        PI(car, 0x4ec) = PI(car, 0x4ec) + 2;
    if (PI(w, 0x28) != 0)
        PF(w, 0x2c) = car->slip_front;
    else
        PF(w, 0x2c) = car->slip_rear;
    limit = PF(w, 4) * PF(w, 8);
    hyp = (float)cc_sqrt((double)PF(w, 0x18) * PF(w, 0x18) + (double)PF(w, 0x10) * PF(w, 0x10));
    if (hyp > limit) {
        if (g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2)
            k = DAT_0059bca0 - car->setup->tuning[6] * DAT_0059bc9c;
        else
            k = 0.7f;
        k = k >= DAT_0059bca4 ? k : DAT_0059bca4;
        PF(w, 0x2c) = PF(w, 0x2c) * k + (hyp - limit) * k;
    } else {
        PF(w, 0x2c) = 0.0f;
    }
    PF(w, 0x2c) = PF(w, 0x2c) <= car->tuning_scale[3] ? PF(w, 0x2c) : car->tuning_scale[3];
    s = car->tuning_scale[car->weather_type];
    tmp = limit - limit * s;
    absh = (float)fabs(hyp);
    if (fabs(tmp) < absh)
        ratio = (float)fabs(tmp / hyp);
    else
        ratio = 0.75f;
    absh = PF(w, 0x10) * ratio;
    PF(w, 0x1c) = cardyn_get_steer_curve(car) * absh;
    PI(w, 0x20) = 0;
    PF(w, 0x24) = PF(w, 0) * ratio;
    if (car->gear == 1) {
        PF(w, 0x1c) = PF(w, 0x1c) * DAT_0059bca8;
        PF(w, 0x24) = DAT_0059bca8 * PF(w, 0x24);
    }
    if (PI(w, 0x28) != 0)
        car->slip_front = PF(w, 0x2c);
    else
        car->slip_rear = PF(w, 0x2c);
}

/* Tire friction limit, variant b: like variant a for the other wheel type, with weather scaling and the
   traction-control style damping of the grip forces. */
/* 0x500ad0 */
void cardyn_apply_tire_friction_limit_b(Car *car, float *w)
{
    CC_F32 float hyp;
    CC_F32 float lim, scale, diff, r, ratio, k, m;
    CC_F32 double x, y;

    ratio = 0.0f;
    hyp = (float)cc_sqrt((double)PF(w, 0x24) * PF(w, 0x24) + (double)PF(w, 0x1c) * PF(w, 0x1c));
    if (PI(w, 0x28) != 0)
        PF(w, 0x2c) = car->slip_front;
    else
        PF(w, 0x2c) = car->slip_rear;
    lim = PF(w, 4);
    lim = lim - lim * car->tuning_scale[car->weather_type];
    scale = car->tuning_scale[car->weather_type];
    PI(w, 0x2c) = 0;
    if (hyp > lim) {
        if (PI(w, 0x28) == 0 && DAT_007c4cd0 != 0) {
            if (fabs(car->slip_lateral) <= DAT_0059bcac)
                goto L24;
            if ((*(unsigned int *)&hyp & 0x7fffffff) != 0)
                ratio = lim / hyp;
            else
                ratio = 1.0f;
            if (g_frame_tick % 4 == 0)
                PI(w, 0x2c) = 0;
            else
                PF(w, 0x2c) = lim * DAT_0059bcb0;
            if (car->gear > 2)
                PF(w, 0x1c) = PF(w, 0x1c) * ratio;
            PF(w, 0x24) = PF(w, 0x24) * ratio;
            goto L24;
        }
        if (fabs(car->local_vel[2]) > DAT_0059bcb4 || car->unk_4e4 != 0)
            PF(w, 0x2c) = hyp - lim;
        diff = hyp - lim;
        if (car->weather_type == 1) {
            x = (double)diff * (double)scale;
            y = (double)lim * (double)scale;
            r = (float)((y <= x ? y : x) * (double)DAT_0059bcb8);
        } else if (car->weather_type == 2) {
            x = (double)diff * (double)scale;
            y = (double)lim * (double)scale;
            r = (float)((y <= x ? y : x) * (double)DAT_0059bcb0);
        } else {
            x = (double)diff * (double)scale;
            y = (double)lim * (double)scale;
            r = (float)(y <= x ? y : x);
        }
        m = lim - r;
        if (fabs(hyp) > m && (*(unsigned int *)&hyp & 0x7fffffff) != 0)
            ratio = m / fabs(hyp);
        else
            ratio = 1.0f;
        if (g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2)
            k = DAT_0059bcc0 - car->setup->tuning[6] * DAT_0059bcbc;
        else
            k = 0.7f;
        k = k >= DAT_0059bcc4 ? k : DAT_0059bcc4;
        PF(w, 0x2c) = PF(w, 0x2c) * k + (hyp - lim) * k;
        if (PI(w, 0x28) == 0 && car->gear == 2 && PI(car, 0x204) >= 0x3f733333 && PI(car, 0x550) >= 0x3f59999a
            && !((double)car->rpm < (double)car->perf->engine_redline_rpm * (double)DAT_0059bcc8)) {
            PF(w, 0x1c) = PF(w, 0x1c) * ratio;
            if (DAT_007c4cd0 != 0)
                PF(w, 0x24) = PF(w, 0x24) * ratio;
            else
                PF(w, 0x24) = ratio * DAT_0059bcc4 * PF(w, 0x24);
        }
    }
L24:
    if (PI(w, 0x28) == 0 && car->unk_4e4 == 1)
        PF(w, 0x2c) = hyp;
    PF(w, 0x2c) = PF(w, 0x2c) <= car->tuning_scale[3] ? PF(w, 0x2c) : car->tuning_scale[3];
}

/* Logistic-style steering curve of x: 1 - c / (exp((x + a) * b) + 1). */
/* 0x500e60 */
float cardyn_exp2_curve(float x)
{
    return (float)(1.0 - DAT_0059bce0 / (cc_exp((x + DAT_0059bcd0) * DAT_0059bcd8) + 1.0));
}

/* Steering force curve factor: 1.0, or the exp2 curve of 0x45c / 0x180 while steering input is held. */
/* 0x500eb0 */
float cardyn_get_steer_curve(void *carp)
{
    Car *car = (Car *)carp;
    CC_F32 float r = 1.0f;

    if (PI(car, 0x45c) > 0) {
        r = (float)((double)PI(car, 0x45c) / (double)0x180);
        r = cardyn_exp2_curve(r);
        r = r * DAT_0059bce8;
    }
    return r;
}

/* Lateral/longitudinal tire force of one wheel record (w[0x1c], w[0x24]) from its slip inputs, with the
   ABS / traction logic; stores slip in car->0x510 (front) or 0x514 (rear). */
/* 0x500f20 */
void cardyn_compute_wheel_force(Car *car, float *w)
{
    CC_F32 float lim, x20, hyp, ang, r, neg, mv, m;
    int flag24 = 0, v, inc, enter16;

    PI(w, 0x2c) = 0;
    lim = PF(w, 4);
    lim = lim - lim * car->tuning_scale[car->weather_type];
    if ((PI(w, 0xc) & 0x7fffffff) != 0)
        vmath_rotate_2d(PF(w, 0x10), PF(w, 0x18), PF(w, 0xc), &PF(w, 0x10), &PF(w, 0x18));
    if (0.0f > PF(w, 0) && 0.0f > PF(w, 0x18)) {
        if (PI(car, 0x550) <= 0x3e800000 || car->gear != 0) {
            PF(w, 0) = PF(w, 0) >= PF(w, 0x18) ? PF(w, 0) : PF(w, 0x18);
            flag24 = 1;
        }
    } else if (0.0f < PF(w, 0) && 0.0f < PF(w, 0x18)) {
        if (PI(car, 0x550) <= 0x3e800000 || car->gear <= 1) {
            PF(w, 0) = PF(w, 0) <= PF(w, 0x18) ? PF(w, 0) : PF(w, 0x18);
            flag24 = 1;
        }
    }
    PF(w, 0) = car->perf->lateral_grip_mult * PF(w, 0);
    if (car->input_flag_455 != 0) {
        inc = car->weather_type == 1 ? 3 : (car->weather_type == 2 ? 4 : 1);
        v = PI(car, 0x45c) + inc;
        PI(car, 0x45c) = v >= 0x180 ? 0x180 : v;
    } else {
        PI(car, 0x45c) = 0;
    }
    enter16 = 0;
    if (car->input_flag_455 != 0 && PI(w, 0x28) == 0)
        enter16 = 1;
    else if (car->input_flag_455 != 0 && PI(w, 0x28) != 0 && flag24 != 0 && fabs(PF(w, 0)) > PF(w, 4))
        enter16 = 1;
    if (enter16) {
        cardyn_apply_tire_friction_limit_a(car, w);
        if (PI(car, 0x19c) > 0x400f0cb3)
            return;
    }
    if (flag24 != 0 && fabs(PF(w, 0)) > PF(w, 4) && car->input_flag_455 == 0 && car->perf->abs_enabled != 0) {
        if (PF(w, 0) > PF(w, 4)) {
            PF(w, 0) = PF(w, 4);
        } else {
            neg = -PF(w, 4);
            if (!(PF(w, 0) >= neg))
                PF(w, 0) = neg;
        }
        if (g_frame_tick % 4 == 0)
            PI(w, 0x2c) = 0x40400000;
        else
            PI(w, 0x2c) = 0;
    }
    ang = (float)math_atan2(PF(w, 0x10), (float)fabs(PF(w, 0x18)));
    r = ang * DAT_0059bcec;
    if (car->gear == 0)
        x20 = (float)fabs(sin_rev(r) * lim * DAT_0059bcf0);
    else
        x20 = (float)fabs(sin_rev(r) * lim * DAT_0059bcf4);
    m = car->perf->min_steer_accel * DAT_0059bcf0;
    x20 = x20 <= m ? x20 : m;
    mv = car->local_vel[2];
    if ((fabs(car->unk_550) < DAT_0059bcf8 && fabs(mv) < DAT_0059bcfc && fabs((double)car->steer_feedback) >= DAT_0059bd00)
        || (fabs(car->unk_550) < DAT_0059bd08 && fabs(mv) < DAT_0059bcfc))
        x20 = x20 * DAT_0059bd04;
    if (PI(w, 0x28) != 0) {
        if (0.0f > PF(w, 0x10)) {
            neg = -x20;
            x20 = PF(w, 0x10) >= neg ? PF(w, 0x10) : neg;
        } else {
            x20 = PF(w, 0x10) <= x20 ? PF(w, 0x10) : x20;
        }
        if (car->input_flag_455 != 0 && fabs(car->local_vel[2]) < DAT_0059bcec)
            x20 = 0.0f;
        PF(w, 0x1c) = x20 * DAT_0059bd0c * car->perf->understeer_gradient;
    } else {
        if (0.0f > PF(w, 0x10)) {
            neg = -x20;
            x20 = PF(w, 0x10) >= neg ? PF(w, 0x10) : neg;
        } else {
            x20 = PF(w, 0x10) <= x20 ? PF(w, 0x10) : x20;
        }
        PF(w, 0x1c) = x20 * DAT_0059bd10 / car->perf->understeer_gradient;
    }
    PI(w, 0x20) = 0;
    PF(w, 0x24) = PF(w, 0);
    cardyn_apply_tire_friction_limit_b(car, w);
    if ((PI(w, 0xc) & 0x7fffffff) != 0)
        vmath_rotate_2d(PF(w, 0x1c), PF(w, 0x24), PF(w, 0xc), &PF(w, 0x1c), &PF(w, 0x24));
    if (PI(w, 0x28) != 0) {
        car->slip_front = PF(w, 0x2c);
    } else {
        hyp = (float)cc_sqrt((double)PF(w, 0x24) * PF(w, 0x24) + (double)PF(w, 0x1c) * PF(w, 0x1c));
        if (car->input_flag_455 == 0 || fabs(hyp) > DAT_0059bd14)
            car->slip_rear = PF(w, 0x2c);
    }
}

/* Clears a wheel force record (0x30 bytes). */
/* 0x5014c0 */
void cardyn_clear_wheel_force(void *w)
{
    memclear(w, 0x30);
}

/* Steering force of the car from the steer feedback, damage and slip, clamped to [K, 1]. */
/* 0x5014e0 */
float cardyn_calc_steer_force(Car *car)
{
    CC_F32 float r = 0.0f;
    CC_F32 float tmp = 0.0f;

    if (car->airborne_count != 0)
        return 0.0f;
    r = (float)car->steer_feedback;
    if (0.0f < r) {
        r = (1.0f - (PF(car, 0x56c) + PF(car, 0x574)) * DAT_0059bd18 * DAT_0059bd20) * r;
    } else if (0.0f > r) {
        r = (1.0f - (PF(car, 0x568) + PF(car, 0x570)) * DAT_0059bd18 * DAT_0059bd20) * r;
    }
    if (car->input_flag_455 != 0 && fabs(car->local_vel[2]) > 0.0) {
        if ((car->slip_lateral < 0.0f && 0.0f < r) || (car->slip_lateral > 0.0f && 0.0f > r)) {
            tmp = DAT_0059bd2c - (float)fabs(car->local_vel[2]) * DAT_0059bd28;
            r = (tmp >= DAT_0059bd30 ? tmp : DAT_0059bd30) * r;
        }
    } else if (PI(car, 0x43c) > 0x41d5999a) {
        if ((PI(car, 0x500) > 0x3d4ccccd && 0.0f < r) || (car->slip_lateral < DAT_0059bd34 && 0.0f > r)) {
            tmp = (float)fabs(car->slip_lateral) * DAT_0059bd38;
            if (*(int *)&tmp < 0x3f800000)
                r = r * tmp;
        }
    } else if (PI(car, 0x43c) > 0x41566666) {
        if ((PI(car, 0x500) > 0x3e19999a && 0.0f < r) || (car->slip_lateral < DAT_0059bd40 && 0.0f > r)) {
            tmp = (float)fabs(car->slip_lateral) * DAT_0059bd38;
            if (*(int *)&tmp < 0x3f800000)
                r = r * tmp;
        }
    }
    if (fabs(car->local_vel[2]) > DAT_0059bd48) {
        tmp = (float)(fabs(car->local_vel[2]) * DAT_0059bd50);
        tmp = tmp >= 1.0f ? tmp : 1.0f;
        tmp = tmp <= DAT_0059bd58 ? tmp : DAT_0059bd58;
        r = r / tmp;
    }
    r = r * DAT_0059bd5c;
    r = car->perf->min_steer_accel * DAT_0059bd58 * DAT_0059bd60 * r;
    if (r < DAT_0059bd64)
        r = DAT_0059bd64;
    else if (!(r <= 1.0f))
        r = 1.0f;
    return r;
}

/* Lateral slip ratio local_vel[0] / local_vel[2] into car->0x500 (0 below a speed threshold). */
/* 0x5017b0 */
void cardyn_calc_slip_ratio(void *carp)
{
    Car *car = (Car *)carp;

    if (fabs(car->local_vel[2]) > DAT_0059bd68)
        car->slip_lateral = car->local_vel[0] / car->local_vel[2];
    else
        car->slip_lateral = 0.0f;
}

/* Planar speed magnitude into car->0x4f4, negated when moving backwards. */
/* 0x501800 */
void cardyn_calc_speed_magnitude(void *carp)
{
    Car *car = (Car *)carp;

    PF(car, 0x4f4) = (float)cc_sqrt((double)car->local_vel[2] * car->local_vel[2] + (double)car->local_vel[0] * car->local_vel[0]);
    if (0.0f > car->local_vel[2])
        PB(car, 0x4f7) ^= 0x80;
}
/* local = v * m (3x3, row i of the result uses column i): out[i] = v0*m[i] + v1*m[3+i] + v2*m[6+i] */
#define MAT3_MULV(out, v, m)                                                     \
    do {                                                                         \
        (out)[0] = (v)[0] * (m)[0] + (v)[1] * (m)[3] + (v)[2] * (m)[6];          \
        (out)[1] = (v)[0] * (m)[1] + (v)[1] * (m)[4] + (v)[2] * (m)[7];          \
        (out)[2] = (v)[0] * (m)[2] + (v)[1] * (m)[5] + (v)[2] * (m)[8];          \
    } while (0)

#define VF(p, off)   (*(volatile float *)((char *)(p) + (off)))
#define VI(p, off)   (*(volatile int *)((char *)(p) + (off)))

/* Main dynamics step of one car: builds the four wheel force records (drag, engine, brakes), runs the tire
   model for each wheel, and integrates local forces into the accelerations, velocities and angular velocities.
   Wheel record (0x30 bytes): 0x00 drive/brake force, 0x04 grip limit, 0x08 longitudinal grip, 0x0c steer angle,
   0x10..0x18 input force vector, 0x1c..0x24 output force vector, 0x28 front flag, 0x2c slip. */
/* 0x501860 */
void cardyn_update_dynamics(Car *car)
{
    float m[9];
    /* volatile: the original keeps every local in memory (each store rounds to float and every use reloads it) */
    volatile float wh[4][12];
    volatile float P[4], Q[4];
    volatile float d[3], vecA[3];
    volatile float D, a, b, F, S, t, k, hb4;
    CarPerf *perf;
    int i;

    perf = car->perf;
    D = 0.0f;
    mat3_transpose(&car->heading_basis[0], m);
    PI(car, 0x428) = 0;
    PI(car, 0x42c) = 0;
    PI(car, 0x430) = 0;
    for (i = 0; i < 3; i++) {
        vecA[i] = 0.0f;
        d[i] = 0.0f;
    }
    for (i = 0; i < 4; i++)
        cardyn_clear_wheel_force((void *)wh[i]);
    VI(wh[0], 0x28) = 1;
    VI(wh[1], 0x28) = 1;
    VI(wh[2], 0x28) = 0;
    VI(wh[3], 0x28) = 0;
    VI(wh[2], 0xc) = 0;
    VI(wh[3], 0xc) = 0;
    d[0] = -(car->local_vel[0] * DAT_0059bd6c) * DAT_0059bd70;
    d[1] = -(car->local_vel[1] * DAT_0059bd6c) * DAT_0059bd70;
    d[2] = -(car->local_vel[2] * DAT_0059bd6c) * DAT_0059bd70;
    D = cardyn_calc_drag_force(car);
    if (perf->spoiler_type == 1) {
        PI(car, 0x970) = 0;
        if (PI(car, 0x43c) > 0x4132cfdf)
            PF(car, 0x970) = DAT_0059bd78 / (car->local_vel[2] + DAT_0059bd74) + DAT_0059bd7c;
    }
    if (car->airborne_count != 0) {
        for (i = 0; i < 4; i++) {
            VI(wh[i], 0x10) = 0;
            VI(wh[i], 0x14) = 0;
            VI(wh[i], 0x18) = 0;
        }
    } else {
        t = d[0] + D;
        VF(wh[1], 0x10) = t;
        VF(wh[0], 0x10) = t;
        VF(wh[1], 0x14) = d[1];
        VF(wh[0], 0x14) = d[1];
        VF(wh[1], 0x18) = d[2];
        VF(wh[0], 0x18) = d[2];
        t = d[0] - D;
        VF(wh[2], 0x10) = t;
        VF(wh[3], 0x10) = t;
        VF(wh[2], 0x14) = d[1];
        VF(wh[3], 0x14) = d[1];
        VF(wh[2], 0x18) = d[2];
        VF(wh[3], 0x18) = d[2];
    }
    cardyn_update_gearbox(car);
    S = cardyn_calc_steer_force(car);
    cardyn_damp_when_slow(car);
    F = cardyn_update_engine(car);
    VF(wh[1], 0) = F * PF(perf, 0x184);
    VF(wh[0], 0) = VF(wh[1], 0);
    VF(wh[2], 0) = F - VF(wh[0], 0);
    VF(wh[3], 0) = VF(wh[2], 0);
    if (!(car->airborne_count == 0 && PI(car, 0x470) == 0 && car->ground_orient[4] >= DAT_0059bd80)) {
        PI(car, 0x514) = 0;
        PF(car, 0x510) = PF(car, 0x514);
        PI(car, 0x2dc) = 0;
        PI(car, 0x2e0) = 0;
        PI(car, 0x2e4) = 0;
        PI(car, 0x2d0) = 0;
        PF(car, 0x2d8) = PF(car, 0x2d0);
        return;
    }
    PI(car, 0x2cc) = PI(car, 0x470);
    a = PF(car, 0x54c) * PF(perf, 0x18c);
    if (g_tune_nitro != 0)
        a = a * DAT_0059bd88;
    if (PI(car, 0x54c) > 0x3e19999a && perf->spoiler_type == 1)
        a = (float)fabs(car->local_vel[2]) * PF(perf, 0x204) + a;
    t = (float)fabs(car->local_vel[2] * DAT_0059bd6c);
    a = a <= t ? a : t;
    if (0.0f < car->local_vel[2])
        *(volatile unsigned int *)&a ^= 0x80000000u;
    if (car->input_flag_455 != 0)
        b = (PF(perf, 0x190) + DAT_0059bd90) * a;
    else
        b = a * PF(perf, 0x190);
    VF(wh[0], 0) = VF(wh[0], 0) + b;
    VF(wh[1], 0) = VF(wh[1], 0) + b;
    VF(wh[3], 0) = (a - b) + VF(wh[3], 0);
    VF(wh[2], 0) = (a - b) + VF(wh[2], 0);
    if (g_damage_mode == 0 || g_damage_mode == 2) {
        k = DAT_0059bd94;
        VF(wh[0], 0) = (1.0f - PF(car, 0x558) * k) * VF(wh[0], 0);
        VF(wh[1], 0) = (1.0f - PF(car, 0x55c) * k) * VF(wh[1], 0);
        VF(wh[3], 0) = (1.0f - PF(car, 0x564) * k) * VF(wh[3], 0);
        VF(wh[2], 0) = (1.0f - PF(car, 0x560) * k) * VF(wh[2], 0);
    }
    cardyn_compute_wheel_surface_grip(car);
    for (i = 0; i < 4; i++) {
        P[i] = -DAT_00828618 * PF(perf, 0x1fc);
        P[i] = PF(car, 0x528 + i * 4) * P[i];
        if (g_damage_mode == 0 || g_damage_mode == 2)
            P[i] = (1.0f - PF(car, 0x558 + i * 4) * DAT_0059bd94) * P[i];
    }
    if (!(0.0f < P[0] || 0.0f < P[1] || 0.0f < P[2] || 0.0f < P[3]))
        return;
    Q[0] = P[0] * PF(perf, 0x1e8);
    Q[1] = P[1] * PF(perf, 0x1e8);
    Q[3] = (1.0f - PF(perf, 0x1e8)) * P[3];
    Q[2] = (-PF(perf, 0x1e8) + 1.0f) * P[2];   /* written differently so that the compiler does not reuse a rounded (1 - bias) */
    cardyn_scale_brake_force(car);
    VF(wh[0], 4) = Q[0] - PF(car, 0x50c);
    VF(wh[0], 4) = VF(wh[0], 4) * PF(car, 0x518);
    VF(wh[1], 4) = Q[1] - PF(car, 0x50c);
    VF(wh[1], 4) = VF(wh[1], 4) * PF(car, 0x51c);
    VF(wh[3], 4) = (P[3] - Q[3]) + PF(car, 0x50c);
    VF(wh[3], 4) = VF(wh[3], 4) * PF(car, 0x524);
    VF(wh[2], 4) = (P[2] - Q[2]) + PF(car, 0x50c);
    VF(wh[2], 4) = VF(wh[2], 4) * PF(car, 0x520);
    VF(wh[1], 0xc) = S;
    VF(wh[0], 0xc) = S;
    PI(car, 0x4ec) = 0;
    for (i = 0; i < 4; i++) {
        VI(wh[i], 8) = PI(car, 0x518 + i * 4);
        cardyn_compute_wheel_force(car, (float *)wh[i]);
    }
    for (i = 0; i < 4; i++) {
        VF(wh[i], 0x1c) = PF(car, 0x158) * VF(wh[i], 0x1c);
        VF(wh[i], 0x24) = PF(car, 0x158) * VF(wh[i], 0x24);
    }
    hb4 = PF(car, 0x158);
    PF(car, 0x510) = (DAT_0059bd98 - hb4) * PF(car, 0x510);
    PF(car, 0x514) = (DAT_0059bd98 - hb4) * PF(car, 0x514);
    PF(car, 0x430) = (VF(wh[0], 0x24) + VF(wh[1], 0x24)) * DAT_0059bd70 + (VF(wh[3], 0x24) + VF(wh[2], 0x24)) * DAT_0059bd70;
    PF(car, 0x428) = (VF(wh[0], 0x1c) + VF(wh[1], 0x1c)) * DAT_0059bd70 + (VF(wh[3], 0x1c) + VF(wh[2], 0x1c)) * DAT_0059bd70;
    cardyn_scale_wheel_torque(car);
    t = -DAT_0082861c * DAT_0059bd9c;
    PF(car, 0x50c) = PF(car, 0x430) * PF(perf, 0x20c) + t;
    MAT3_MULV(&PF(car, 0x2d0), &PF(car, 0x428), &car->heading_basis[0]);
    car->vel[0] = PF(car, 0x2d0) * DAT_0059bda0 + car->vel[0];
    car->vel[1] = PF(car, 0x2d4) * DAT_0059bda0 + car->vel[1];
    car->vel[2] = DAT_0059bda0 * PF(car, 0x2d8) + car->vel[2];
    cardyn_stop_when_idle(car);
    MAT3_MULV(car->local_vel, car->vel, m);
    cardyn_damp_lateral_speed(car);
    cardyn_damp_forward_speed(car);
    MAT3_MULV(car->vel, car->local_vel, &car->heading_basis[0]);
    vecA[1] = (VF(wh[0], 0x1c) + VF(wh[1], 0x1c)) * DAT_0059bd70 - (VF(wh[3], 0x1c) + VF(wh[2], 0x1c)) * DAT_0059bd70;
    vecA[1] = car->mass * PF(car, 0x74) * DAT_0059bda8 * DAT_0059bdb0 * vecA[1];
    vecA[0] = 0.0f;
    vecA[2] = 0.0f;
    MAT3_MULV(&PF(car, 0x2dc), vecA, &car->heading_basis[0]);
    car->ang_vel[0] = PF(car, 0x2dc) * DAT_0059bda0 + car->ang_vel[0];
    car->ang_vel[1] = PF(car, 0x2e0) * DAT_0059bda0 + car->ang_vel[1];
    car->ang_vel[2] = DAT_0059bda0 * PF(car, 0x2e4) + car->ang_vel[2];
    MAT3_MULV(car->local_ang_vel, car->ang_vel, m);
    cardyn_damp_yaw_rate(car);
    MAT3_MULV(car->ang_vel, car->local_ang_vel, &car->heading_basis[0]);
    cardyn_damp_in_neutral(car);
}

/* Simulates one car for one tick: AI cars use aiphys_step_car; others compute the local velocities, gravity in
   the body frame, slip and speed, then cardyn_update_dynamics. */
/* 0x502370 */
void cardyn_step_physics(Car *car)
{
    float m[9];
    float g[3];

    if ((car->flags & 2) != 0) {
        aiphys_step_car((unsigned int *)car);
        return;
    }
    if (car->skip_force_step != 0 || PI(car, 0x80) < 0x3f666666) {
        car->unk_4e4 = 0;
        car->slip_lateral = 0.0f;
        car->slip_front = 0.0f;
        car->slip_rear = 0.0f;
        if (car->perf->engine_min_rpm + 500 >= car->rpm)
            car->rpm = car->perf->engine_min_rpm;
        else
            car->rpm -= 500;
        rbody_damp_velocity_in_ground_frame(car);
        standing_update_speed_timers(car);
        return;
    }
    mat3_transpose(&car->heading_basis[0], m);
    if (g_frame_tick >= g_frame_start) {
        MAT3_MULV(car->local_vel, car->vel, m);
    } else {
        PI(car, 0x434) = 0;
        PI(car, 0x438) = 0;
        PI(car, 0x43c) = 0;
    }
    if (car->airborne_count == 0)
        MAT3_MULV(car->local_ang_vel, car->ang_vel, m);
    g[0] = 0.0f;
    *(unsigned int *)&g[1] = 0xc11cf5c3;
    g[2] = 0.0f;
    MAT3_MULV(&DAT_00828614, g, m);
    car->unk_204 = (&DAT_005c0820)[car->surface_type];
    cardyn_calc_slip_ratio(car);
    cardyn_calc_speed_magnitude(car);
    cardyn_update_dynamics(car);
    standing_update_speed_timers(car);
}

/* Scales the brake force (0x50c) by weather/ABS factors depending on its sign. */
/* 0x502600 */
void cardyn_scale_brake_force(void *carp)
{
    Car *car = (Car *)carp;

    if (0.0f > PF(car, 0x50c)) {
        PF(car, 0x50c) = PF(car, 0x50c) * DAT_0059bdb8;
        if (car->weather_type == 1 || car->weather_type == 2)
            PF(car, 0x50c) = PF(car, 0x50c) * DAT_0059bdbc;
    } else if (0.0f < PF(car, 0x50c)) {
        if (car->unk_4e4 == 1)
            PF(car, 0x50c) = PF(car, 0x50c) * DAT_0059bdc0;
        if (car->weather_type == 1 || car->weather_type == 2)
            PF(car, 0x50c) = PF(car, 0x50c) * DAT_0059bdc4;
    }
}

/* Divides the wheel torque (0x430) by the lateral grip multiplier and applies the tuning boost; clears 0x42c. */
/* 0x5026d0 */
void cardyn_scale_wheel_torque(Car *car)
{
    CarPerf *perf = car->perf;
    CC_F32 float t6;

    PF(car, 0x430) = PF(car, 0x430) / perf->lateral_grip_mult;
    if (car->weather_type != 1 && car->weather_type != 2 && g_conntype <= 1 && g_trackmode != 1 && g_trackmode != 2) {
        t6 = car->setup->tuning[6];
        if (*(int *)&t6 > 0x3f800000 && car->gear <= 3) {
            PF(car, 0x430) = (t6 * DAT_0059bdc8 + 1.0f) * PF(car, 0x430);
        } else if (*(int *)&t6 < 0x3f800000) {
            PF(car, 0x430) = ((t6 + DAT_0059bdcc) * DAT_0059bdc8 + 1.0f) * PF(car, 0x430);
        }
    }
    PI(car, 0x42c) = 0;
}

/* Zeroes the velocity when the car sits still with brake and throttle fully applied. */
/* 0x5027c0 */
void cardyn_stop_when_idle(void *carp)
{
    Car *car = (Car *)carp;

    if (PI(car, 0x550) >= 0x3f000000 && PI(car, 0x54c) >= 0x3f400000 && fabs((double)car->steer_feedback) > DAT_0059bdd0
        && !(fabs(car->local_vel[2]) > DAT_0059bdd4)) {
        car->vel[0] = car->vel[0] * DAT_005ba26c;    /* x * 0.0 keeps the sign of x */
        car->vel[1] = car->vel[1] * DAT_005ba26c;    /* x * 0.0 keeps the sign of x */
        car->vel[2] = car->vel[2] * DAT_005ba26c;    /* x * 0.0 keeps the sign of x */
    }
}

/* Damps the lateral local velocity by a speed dependent factor. */
/* 0x502840 */
void cardyn_damp_lateral_speed(void *carp)
{
    Car *car = (Car *)carp;
    CC_F32 float k = 0.0f;

    if (!(1.0 < fabs(car->local_vel[0]))) {
        *(unsigned int *)&k = 0x3f666666;
    } else if (fabs(car->local_vel[0]) > DAT_0059bdd8) {
        *(unsigned int *)&k = 0x3f7d70a4;
    } else {
        k = ((float)fabs(car->local_vel[0]) + DAT_0059bddc) * DAT_0059bde0;
        k = k + DAT_0059bde4;
        if (k < DAT_0059bde4)
            k = DAT_0059bde4;
        else if (k > DAT_0059bde8)
            k = DAT_0059bde8;
    }
    car->local_vel[0] = car->local_vel[0] * k;
}

/* Damps the forward local velocity when the handbrake flag (0x455) is set. */
/* 0x502900 */
void cardyn_damp_forward_speed(void *carp)
{
    Car *car = (Car *)carp;

    if (car->input_flag_455 != 0) {
        if (1.0 < fabs(car->local_vel[2])) {
            if (car->weather_type == 1 || car->weather_type == 2)
                car->local_vel[2] = car->local_vel[2] * DAT_0059bdec;
            else
                car->local_vel[2] = car->local_vel[2] * DAT_0059bdf0;
        } else if (1.0 > fabs(car->local_vel[2])) {
            if (car->gear == 1)
                car->local_vel[2] = car->local_vel[2] * DAT_0059bdf4;
        }
    }
}

/* Damps the yaw rate (local_ang_vel[1], 0x444) depending on speed, steering and slip; at very low speed damps the
   velocities too. */
/* 0x5029b0 */
void cardyn_damp_yaw_rate(Car *car)
{
    CC_F32 float a, t, q, r, m;

    if (PI(car, 0x550) >= 0x3f000000 && PI(car, 0x54c) >= 0x3f400000 && fabs((double)car->steer_feedback) > DAT_0059bdf8
        && !(fabs(car->local_vel[2]) > DAT_0059bdfc)) {
        PI(car, 0x444) = 0;
    } else if (fabs((double)car->steer_feedback) < DAT_0059be00 && car->gear == 0) {
        PF(car, 0x444) = PF(car, 0x444) * DAT_0059be04;
    }
    a = (float)fabs(car->local_vel[0]);
    if (fabs(car->local_vel[2]) > a) {
        t = (float)(fabs(PF(car, 0x444)) * DAT_0059be08 * car->perf->turning_circle_radius * DAT_0059be10);
        if (fabs(car->local_vel[2]) < t && fabs(car->local_vel[0]) < t) {
            q = car->local_vel[2] / t;
            q = (float)fabs(q);
            q = DAT_0059be18 <= q ? DAT_0059be18 : q;
            PF(car, 0x444) = PF(car, 0x444) * q;
        } else if (fabs(car->slip_lateral) < DAT_0059be1c) {
            PF(car, 0x444) = PF(car, 0x444) * DAT_0059be04;
        } else {
            PF(car, 0x444) = PF(car, 0x444) * DAT_0059be20;
        }
        return;
    }
    a = (float)fabs(car->local_vel[0]);
    if (fabs(car->local_vel[2]) >= a)
        return;
    if (!(vec3_length(car->local_vel) < DAT_0059be28))
        return;
    t = (float)(fabs(PF(car, 0x444)) * DAT_0059be08 * car->perf->turning_circle_radius * DAT_0059be10);
    if (fabs(car->local_vel[2]) < t && fabs(car->local_vel[0]) < t) {
        q = car->local_vel[2] / t;
        q = (float)fabs(q);
        q = DAT_0059be18 <= q ? DAT_0059be18 : q;
        r = PF(car, 0x444) * q;
    } else if (fabs(car->slip_lateral) < DAT_0059be1c) {
        r = PF(car, 0x444) * DAT_0059be30;
    } else {
        r = PF(car, 0x444) * DAT_0059be04;
    }
    PF(car, 0x444) = r;
    if (fabs(car->local_vel[2]) >= DAT_0059bdfc)
        m = DAT_0059be38;
    else
        m = DAT_0059be34;
    car->vel[0] = car->vel[0] * m;
    car->vel[1] = car->vel[1] * m;
    car->vel[2] = car->vel[2] * m;
}

/* Damps the velocities when nearly stopped with pedals released. */
/* 0x502ca0 */
void cardyn_damp_when_slow(Car *car)
{
    int apply = 0;

    if (car->airborne_count == 0 && car->throttle < 0x20 && car->brake < 0x20) {
        if (0.0 < fabs(car->local_vel[2]) && fabs(car->local_vel[2]) < DAT_0059be3c && car->gear < 1)
            apply = 1;
        else if (fabs(car->local_vel[2]) < DAT_0059be40 && car->gear > 1)
            apply = 1;
        if (apply) {
            car->vel[0] = car->vel[0] * DAT_0059be44;
            car->vel[1] = car->vel[1] * DAT_0059be44;
            car->vel[2] = car->vel[2] * DAT_0059be44;
            car->ang_vel[0] = car->ang_vel[0] * DAT_0059be44;
            car->ang_vel[1] = car->ang_vel[1] * DAT_0059be44;
            car->ang_vel[2] = car->ang_vel[2] * DAT_0059be44;
        }
    }
}

/* Damps the velocities while in neutral (gear 1) when DAT_0082861c is small. */
/* 0x502db0 */
void cardyn_damp_in_neutral(void *carp)
{
    Car *car = (Car *)carp;
    CC_F32 float k;

    if (car->gear == 1 && fabs(DAT_0082861c) < DAT_0059be48) {
        if (fabs(car->local_vel[2]) < DAT_0059be4c || fabs((double)car->steer_feedback) > DAT_0059be50)
            *(unsigned int *)&k = 0x3f7d70a4;
        else
            *(unsigned int *)&k = 0x3f7f7cee;
        car->vel[0] = car->vel[0] * k;
        car->vel[1] = car->vel[1] * k;
        car->vel[2] = car->vel[2] * k;
        car->ang_vel[0] = car->ang_vel[0] * k;
        car->ang_vel[1] = car->ang_vel[1] * k;
        car->ang_vel[2] = car->ang_vel[2] * k;
    }
}

/* Angular drag force from the yaw rate (0x5c), speed and gear; negated. */
/* 0x502e70 */
float cardyn_calc_drag_force(Car *car)
{
    CC_F32 float a = 0.0f, f4 = 0.0f, f10 = 0.0f, m;

    if (car->airborne_count != 0) {
        a = 0.0f;
    } else {
        m = car->mass * PF(car, 0x74);
        a = -(float)(fabs(PF(car, 0x5c)) * DAT_0059be54 * m);
        f4 = (float)fabs(PF(car, 0x4f4));
        f10 = (float)((double)DAT_0059be60 >= ((double)f4 * DAT_0059be58 + DAT_0059be5c) ? (double)DAT_0059be60 : ((double)f4 * DAT_0059be58 + DAT_0059be5c));
        a = (f10 <= 1.0f ? f10 : 1.0f) * a;
        if (car->gear == 0)
            a = a * DAT_0059be64;
    }
    return -a;
}
