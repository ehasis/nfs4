/* seg152: network session start (modem/serial link setup, role negotiation, peer list). */
#include "nfs4.h"
#include <string.h>
#include "plat_win32.h"

/* g_msg_text_a/b: the two lines of the message (pointer slots; int in datasyms.tsv) */
#define MSG_TEXT     ((char **)&g_msg_text_a)
/* NetConn +0x6c: the phone number of the modem link (pointer slot, NetConn.phone) */
#define CONN_PHONE(c) (*(char **)PSLOT(NetConn, c, 0x6c))

/* Start a modem/serial session: show "connecting" message, open the link, negotiate who hosts. */
/* 0x51b210 */
int netstart_begin_session(int arg)
{
    int ok = 0;
    unsigned int saved = g_heap_default_flags;
    int i;

    g_heap_default_flags = 0x10;
    if ((*(unsigned int *)&g_conntype) > 1) {
        if ((*(unsigned int *)&g_conntype) < 3) {
            (*(unsigned int *)&g_d6518) = 1;
        } else if ((*(unsigned int *)&g_conntype) == 3) {
            g_net_flag_7c4d40 = 0;
            g_d651c = 0;
            (*(unsigned int *)&g_d6518) = 2;
        }
    }
    MSG_TEXT[0] = text_get(0x216);
    MSG_TEXT[1] = text_get(0x215);
    ui_show_message(2, MSG_TEXT, 0x14d, 1, 0);
    for (i = 0; i < 15; i++)
        menu_redraw_frame();
    netstart_init_packet_session(arg);
    if ((*(unsigned int *)&g_d6518) != 0) {
        if ((*(unsigned int *)&g_d6518) < 2) {
            if (g_is_host == 0)
                audio_stop_music_wait_b();
            ok = modem_link_open(&g_packet_conns[0], 0xfa, 7);
            if (g_is_host == 0)
                audio_start_music(0x5d, g_music_vol, 1);
        } else if ((*(unsigned int *)&g_d6518) == 2) {
            ok = serial_link_open(&g_packet_conns[0], 0xfa, 7);
        }
    }
    if (ok != 0) {
        CS_ENTER((*(CRITICAL_SECTION * *)&g_crit_sect));
        if (netstart_negotiate_roles() == 0) {
            g_net_abort = 1;
            g_net_abort2 = 1;
            netconn_close_all();
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
            ok = 0;
        } else if (g_is_host == 0) {
            /* joiner: wait until the host's session info arrives */
            do {
                if (g_net_conns_dirty != 0)
                    goto done_wait;
                timer_dispatch(0);
                if (packet_poll_cancel() != 0) {
                    g_net_abort = 1;
                    g_net_abort2 = 1;
                    netconn_close_all();
                    ok = 0;
                    goto done_wait;
                }
            } while (g_net_abort == 0);
            netconn_close_all();
            ok = 0;
done_wait:
            g_d651c = g_packet_session_info.net_mode;
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
        } else {
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_crit_sect));
            packet_broadcast_session_info();
        }
    }
    if (ok == 0) {
        while ((*(char *)&g_key_abort) != 0)
            timer_dispatch(0);
        ui_show_message_text_id(0x2f9);
        packet_shutdown();
    }
    g_heap_default_flags = saved;
    return ok;
}

/* Handshake reply received: keep the peer's 20-byte info once (3rd register arg is unused but clobbered). */
/* 0x51b460 */
void netstart_store_peer_info(int a, int *info, int c)
{
    (void)a; (void)c;
    if (g_peer_reply == 0) {
        memcpy((&g_peer_info), info, 20);
        g_peer_reply = 1;
    }
}

/* Fill list (count + 15 names of 30 bytes) with the modem device names. */
/* 0x51b4b0 */
void netstart_fill_name_list(int *list)
{
    char *name;

    if (list == NULL)
        return;
    memclear(list, 0x1c8);
    while (*list < 15) {
        name = modem_get_device_name(*list);
        if (name == NULL)
            return;
        strcpy((char *)list + *list * 0x1e + 4, name);
        *list = *list + 1;
    }
}

/* Reset the packet layer and set up connection 0 for a modem (1) or serial (2) link. */
/* 0x51b530 */
void netstart_init_packet_session(int arg)
{
    NetConn *c = &g_packet_conns[0];
    int rate;   /* the original keeps the (re-read) rate in ECX and stores it back at the end: a no-op */

    packet_init();
    g_packet_session_info.num_players = 2;
    if ((*(unsigned int *)&g_d6518) == 1) {
        rate = g_timer_rate_hz;
        *(int *)&c->addr.raw[8] = arg;
        *(int *)((char *)c + 0x68) = 0;
        CONN_PHONE(c) = NULL;
        if (g_is_host == 0)
            CONN_PHONE(c) = &g_phone;
    } else {
        *(int *)&c->addr.raw[4] = g_port;
        rate = g_timer_rate_hz;
    }
    c->timeout_a = (unsigned short)(rate / 16);
    c->timeout_b = (unsigned short)(rate / ((*(unsigned int *)&g_d6518) == 1 ? 5 : 10));
    c->timeout_c = c->timeout_b;
    *(int *)&c->addr.raw[0x10] = 0;
    c->recv_state = 0;
    c->provider_ref = (void *)3;
    *(int *)&c->addr.raw[0xc] = 9;
    g_timer_rate_hz = rate;
}

/* Exchange a type-0x0a packet (time + player name) with the peer; the earlier time (then name) becomes the host. */
/* 0x51b610 */
int netstart_negotiate_roles(void)
{
    char msg[0x40];
    int t0, n, cmp;

    msg[0] = 0x0a;
    memset(msg + 1, 0, 3);
    t0 = g_ticks;
    *(int *)(msg + 4) = t0;
    strcpy(msg + 8, (&g_gamename));
    packet_send(NULL, msg, 0x14);
    n = 1;
    while (g_peer_reply == 0) {
        if (packet_poll_cancel() != 0)
            return 0;
        if (g_net_abort != 0)
            return 0;
        if (g_ticks - t0 - n * 0x80 > 0) {   /* resend every 0x80 ticks */
            packet_send(NULL, msg, 0x14);
            n++;
        }
    }
    g_peer_reply = 0;
    if ((*(unsigned int *)&g_d6518) != 2)
        return 1;
    if (t0 <= g_peer_time) {
        if (g_peer_time > t0) {
            g_is_host = 0;
            g_local_slot = 1;
            goto set_slot;
        }
        cmp = strcmp(msg + 8, (&g_peer_name));
        if (cmp < 0) {
            g_is_host = 0;
            g_local_slot = 1;
            goto set_slot;
        }
        if (cmp <= 0)
            return 0;   /* identical time and name: negotiation fails */
    }
    g_is_host = 1;
    g_local_slot = 0;
set_slot:
    g_packet_session_info.local_slot = (short)g_local_slot;
    return 1;
}
