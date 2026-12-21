/* seg154: network race setup / pause sync (netsetup_*): pause handshake, per-frame input exchange, setup-table transfer. */
#include "nfs4.h"
#include "plat_win32.h"
#include <string.h>


#define NS_LOCK(cs)   CS_ENTER((LPCRITICAL_SECTION)(cs))
#define NS_UNLOCK(cs) CS_LEAVE((LPCRITICAL_SECTION)(cs))

/* Mark every setup car as race_state 1. */
static void ns_set_cars_ready(void)
{
    int i;
    for (i = 0; i < g_ai_car_base; i++)
        g_car_ptrs_setup_racers[i]->race_state = 1;
}

/* Creates the lock and enables input sync. */
/* 0x51cc50 */
void netsetup_init_lock(void)
{
    g_ns_lock = cs_create();
    g_ns_active = 1;
}

/* Clears the pause handshake state. */
/* 0x51cc70 */
void netsetup_clear_state(void)
{
    memclear(&g_ns_pause_flag, 0x10);
    g_ns_frame_limit = 0x20;
}

/* Waits for all acks, disables input sync, destroys the lock, closes connections after an error. */
/* 0x51cc90 */
void netsetup_shutdown(void)
{
    packet_wait_all_acks(0x3c, 7, 0);
    g_ns_active = 0;
    cs_destroy(g_ns_lock);
    if (g_net_abort != 0 || g_853b38 == 1)
        netconn_close_all();
}

/* Pause request/handshake. Returns 1 once all peers agreed to the pause, else 0 (or request when not in a net race). */
/* 0x51cce0 */
int netsetup_pause_sync(int request)
{
    int mode;

    if (g_conntype != 0 && g_conntype != 1 && g_net < 2) {
        mode = g_d651c;
        if (mode == 2) {
            if (request != 0) {
                g_no_send = 1;
                g_nav_enable_a = 0;
                g_race_over = 1;
                g_sim_quit = 0;
                g_sim_restart = 0;
                standing_finish_race(1);
                g_853b38 = mode;
                g_net_abort = 1;
                npsq_post_command(0x17, 0, 0);
            }
        } else {
            if (request != 0 && g_ns_lead_frames == 0 && g_ns_pause_flag == 0
                && g_ns_frame_limit + 0x20 < inpsync_get_consumed_count()) {
                int pkt[3];   /* PktPause; padding bytes zeroed (uninitialised stack in the original) */
                pkt[0] = 0x0b;
                pkt[1] = g_ns_lead_frames;
                chat_send_message(0, "<--- Paused the game.", 0);
                if (g_is_host == 0) {
                    pkt[2] = g_ns_lead_frames;
                    g_ns_pause_flag = 1;
                    packet_send(&g_packet_conns[0], (char *)pkt, 0xc);
                } else {
                    NS_LOCK(g_ns_lock);
                    g_ns_lead_frames = inpsync_get_lead_frames();
                    pkt[2] = g_ns_lead_frames;
                    g_ns_pause_flag = 1;
                    packet_send(0, (char *)pkt, 0xc);
                    NS_UNLOCK(g_ns_lock);
                }
            }
            if (g_ns_pause_flag != 0) {
                if (g_ns_lead_frames == 0)
                    return 0;
                if (inpsync_get_consumed_count() < g_ns_lead_frames)
                    return 0;
                g_no_send = 1;
                g_ns_frame_limit = inpsync_get_queued_count();
                if (inpsync_get_consumed_count() > g_ns_frame_limit)
                    g_ns_frame_limit = inpsync_get_consumed_count();
                g_ns_resume_flag = 0;
                packet_wait_all_acks(0x1e, 8, 0);
                g_ns_lead_frames = 0;
                g_ns_pause_flag = 0;
                while (plat_call_poll_callback() != 0)
                    timer_dispatch(0);
                return 1;
            }
        }
        request = 0;
    }
    return request;
}

/* Polls keyboard repeat and peer state; returns the action to take (1 resume, 2, 3, 4, 5) or 0. */
/* 0x51cf00 */
int netsetup_poll_peers(int action)
{
    int tick, key, i;

    if (g_conntype == 0 || g_conntype == 1 || g_net >= 2)
        return action;
    tick = g_ticks;
    key = (int)(kbd_queue_get() & 0xffff);
    if (key < 0xff)
        key = char_to_upper(key);
    /* key repeat filter (the filtered key itself is not used afterwards) */
    if (key == 0 || (key == g_ns_last_key && tick <= g_ns_key_repeat)) {
        g_ns_last_key = key;
        key = 0;
        g_ns_key_repeat = 0;
    } else {
        g_ns_key_repeat = (key == g_ns_last_key) ? tick + 5 : tick + 0xf;
        g_ns_last_key = key;
    }

    if (g_is_host != 0) {
        for (i = 1; i < g_net_slots; i++) {
            if (g_ns_resume_flag != 0) {
                action = 1;
                break;
            }
            if ((((unsigned short *)&g_peer_slots))[i] != 0) {
                if ((((unsigned short *)&g_peer_slots))[i] == 0x0b) {
                    if (g_d651c == 0)
                        action = 3;
                    else
                        net_request_player_slot(i);
                    NS_LOCK(g_ack_lock);
                    if ((((unsigned short *)&g_peer_slots))[i] == 0x0b)
                        (((unsigned short *)&g_peer_slots))[i] = 0;
                    NS_UNLOCK(g_ack_lock);
                } else {
                    NS_LOCK(g_ack_lock);
                    if ((((unsigned short *)&g_peer_slots))[i] != 0x0b)
                        (((unsigned short *)&g_peer_slots))[i] = 0;
                    NS_UNLOCK(g_ack_lock);
                }
            }
        }
        switch (action) {
        case 1:
            packet_wait_all_acks(0x14, 9, 0);
            g_flag_5bf270 = 0;
            g_ns_resume_flag = 0;
            chat_clear_lists();
            packet_wait_all_acks(0x14, 1, 0);
            return 1;
        case 2:
            packet_wait_all_acks(0x14, 10, 0);
            chat_clear_lists();
            return 2;
        case 3:
            ns_set_cars_ready();
            packet_wait_all_acks(0x14, 0x0b, 0);
            chat_clear_lists();
            return 3;
        case 4:
            ns_set_cars_ready();
            packet_wait_all_acks(0x14, 0x20, 0);
            chat_clear_lists();
            return 4;
        case 5:
            ns_set_cars_ready();
            packet_wait_all_acks(0x14, 0x0b, 0);
            chat_clear_lists();
            g_net_abort = 1;
            return 5;
        }
        return 0;
    }

    /* client */
    if (action != 5) {
        unsigned short st = (*(unsigned short *)&g_hs_flag_ce);
        if (st < 0x0a) {
            if (st == 9) {
                packet_wait_all_acks(0x14, 9, 0);
                g_flag_5bf270 = 0;
                chat_clear_lists();
                packet_wait_all_acks(0x14, 1, 0);
                return 1;
            }
        } else if (st == 0x0a) {
            packet_wait_all_acks(0x14, 10, 0);
            chat_clear_lists();
            return 2;
        } else if (st <= 0x0b) {
            ns_set_cars_ready();
            packet_wait_all_acks(0x14, 0x0b, 0);
            chat_clear_lists();
            return 3;
        } else if (st == 0x20) {
            ns_set_cars_ready();
            packet_wait_all_acks(0x14, 0x20, 0);
            chat_clear_lists();
            return 4;
        }
    }
    if (action == 1) {
        int pkt[3];   /* PktPause; padding and +8 were uninitialised in the original: zeroed */
        pkt[0] = 0x0b;
        pkt[1] = action;
        pkt[2] = 0;
        packet_send(0, (char *)pkt, 0xc);
    } else if (action == 3 || action == 4 || action == 5) {
        int pkt[3];
        pkt[0] = 0x0b;
        pkt[1] = 3;
        pkt[2] = 0;
        packet_send(0, (char *)pkt, 0xc);
        if (g_d651c != 0 || action == 5) {
            g_net_abort = 1;
            g_net_abort2 = 1;
            return action;
        }
    }
    return 0;
}

/* Receiver of pause packets (type 0x0b): switch on pkt->cmd. Returns ret unchanged. */
/* 0x51d380 */
int netsetup_handle_pause_packet(NetConn *conn, PktPause *pkt, int ret)
{
    int idx;

    switch (pkt->cmd) {
    case 0:
        if (g_is_host == 0) {
            g_ns_lead_frames = pkt->lead_frames;
        } else {
            NS_LOCK(g_ns_lock);
            if (g_ns_lead_frames == 0) {
                g_ns_lead_frames = inpsync_get_lead_frames();
                pkt->lead_frames = g_ns_lead_frames;
                packet_send(0, (char *)pkt, 0xc);
            }
            NS_UNLOCK(g_ns_lock);
        }
        g_ns_pause_flag = 1;
        return ret;
    case 1:
        if (g_is_host == 0)
            (*(unsigned short *)&g_hs_flag_ce) = 9;
        else
            g_ns_resume_flag = 1;
        return ret;
    case 2:
        (*(unsigned short *)&g_hs_flag_ce) = 10;
        return ret;
    case 3:
        if (g_is_host == 0) {
            (*(unsigned short *)&g_hs_flag_ce) = 0x0b;
            return ret;
        }
        NS_LOCK(g_ack_lock);
        idx = (short)packet_find_conn_index(conn);
        if (idx >= 0 && idx < 8)
            (((unsigned short *)&g_peer_slots))[idx] = 0x0b;
        NS_UNLOCK(g_ack_lock);
        return ret;
    default:
        return ret;
    }
}

typedef void (__stdcall *ns_thrash_int_fn)(int);
typedef void (__stdcall *ns_thrash_void_fn)(void);

/* Draws the "waiting" box (text_get(0x347) + suffix, centered on the clip rect, behind a black quad) on both
   pages of the front/back buffer, in the menu modes below 2. The clip rect is only read (no restore). */
/* 0x51d4f0 */
void netsetup_draw_waiting_text(void)
{
    char buf[40];
    int cx, cy, cw, ch, tw, th, tx, ty;
    CC_F32 float x1, x2, y1, y2;

    screen_get_clip_rect(&cx, &cy, &cw, &ch);
    if (g_net > 1)
        return;
    render_sync_window();
    strcpy(buf, text_get(0x347));
    strcat(buf, &DAT_0059ec5a);
    font_set_scale((float)cw * DAT_0059ec60 * DAT_0059ec64);
    tw = (int)font_measure_text_width_b(buf);
    th = font_measure_char_width_c('W');
    th = th + font_measure_char_width_a('W');
    tx = cw / 2 - tw / 2;
    ty = ch / 2 - th / 2;
    x1 = (float)(cw / 2 - tw * 3 / 4);
    x2 = (float)(cw / 2 + tw * 3 / 4);
    y1 = (float)(ch / 2 - th);
    y2 = (float)(ch / 2 + th);
    ((ns_thrash_int_fn)p_THRASH_window)(2);
    hud_draw_map_shape_a(x1, y1, x2, y1, x2, y2, x1, y2, 1, 0x7f000000);
    font_draw_text(buf, tx, ty);
    font_flush_queued_text();
    ((ns_thrash_void_fn)p_THRASH_flushwindow)();
    ((ns_thrash_void_fn)p_THRASH_pageflip)();
    hud_draw_map_shape_a(x1, y1, x2, y1, x2, y2, x1, y2, 1, 0x7f000000);
    font_draw_text(buf, tx, ty);
    font_flush_queued_text();
    ((ns_thrash_void_fn)p_THRASH_flushwindow)();
    ((ns_thrash_void_fn)p_THRASH_pageflip)();
    render_set_background_color();
}

/* Sends the 0x8c4-byte setup table (host) in 0xf8-byte type-8 chunks; the client copies back its player records. */
/* 0x51d7b0 */
void netsetup_send_setup_table(void)
{
    RacerSetup *tmp;
    int i;

    g_ns_chunk_buf = &DAT_007c4be0;
    g_ns_chunk_off = 0;
    if (g_is_host == 0) {
        tmp = (RacerSetup *)mem_alloc(&DAT_0059ec68, 0x700, 0x10);
        for (i = 0; i < 0x10; i++)
            memcpy(&tmp[i], &g_racer_setups[i], 0x70);
    }
    packet_wait_all_acks(0x3c, 3, 0);
    if (g_is_host != 0) {
        char buf[0xf9];
        int chunk = 0xf8;
        int remain = 0x8c4;   /* 0x7c54a4 - 0x7c4be0 */
        int n;

        buf[0] = 8;
        while (remain > 0) {
            n = remain < chunk ? remain : chunk;
            memcpy(buf + 1, g_ns_chunk_buf, n);
            packet_send(0, buf, n + 1);
            g_ns_chunk_buf += n;
            remain -= chunk;
        }
    }
    packet_wait_all_acks(0x3c, 4, 0);
    if (g_is_host == 0) {
        for (i = 0; i < 0x10; i++) {
            if (tmp[i].car_index >= 0 && tmp[i].car_index < 0x32)
                g_racer_setups[i].car_index = tmp[i].car_index;
            g_racer_setups[i].unk_64 = tmp[i].unk_64;
        }
        mem_free(tmp);
    }
    g_local_slot = (*(int *)&g_session_slot_word) >> 16;
    g_local_slot2 = g_local_slot;
    if (g_net_flag_7c4d40 != 0) {
        for (i = 0; i < g_net_slots; i++) {
            if (i != g_local_slot)
                g_racer_setups[i].trans_mode = 1;
        }
    }
}

/* Receiver of type-8 chunks: appends len-1 payload bytes to the setup table. */
/* 0x51da00 */
void netsetup_recv_setup_chunk(int a, char *pkt, int len)
{
    (void)a;
    memcpy(g_ns_chunk_buf + g_ns_chunk_off, pkt + 1, len - 1);
    g_ns_chunk_off += len - 1;
}

/* Pushes the local input state and sends it (type 9). */
/* 0x51da60 */
void netsetup_send_input(unsigned int *input)
{
    char buf[0x21];
    char *msg;
    unsigned int len;

    if (g_d651c == 1 && g_is_host != 0) {
        buf[0] = 9;
        NS_LOCK(g_ns_lock);
        if (inpsync_push_input(g_local_slot, input) == 0) {
            NS_UNLOCK(g_ns_lock);
            return;
        }
        if (g_net_flag_7c4d40 != 0) {
            NS_UNLOCK(g_ns_lock);
            return;
        }
        inpsync_collect_frame_inputs((unsigned int *)(buf + 1));
        NS_UNLOCK(g_ns_lock);
        len = 0x21;
        msg = buf;
    } else {
        if (g_net_flag_7c4d40 != 0) {
            inpsync_push_input(g_local_slot, input);
            return;
        }
        g_ns_in_lag = inpsync_get_queue_lag();
        if (g_d651c == 0 && inpsync_push_input(g_local_slot, input) == 0)
            return;
        g_ns_in_type = 9;
        memcpy(&g_ns_in_state, input, 4);
        len = 6;
        msg = &g_ns_in_type;
    }
    packet_send(0, msg, len);
}

/* Receiver of type-9 packets. Returns ret when sync is active, else conn (EAX is left untouched in the original). */
/* 0x51db80 */
uintptr_t netsetup_recv_input(NetConn *conn, char *pkt, int ret)
{
    int i;

    if (g_ns_active == 0)
        return (uintptr_t)conn; /* the original leaves conn in EAX; the packet dispatcher ignores it */
    if (g_is_host == 0 && g_d651c == 1) {
        for (i = g_net_slots - 1; i >= 0; i--)
            inpsync_push_input(i, (unsigned int *)(pkt + 1 + i * 4));
    } else {
        inpsync_note_peak_lag((signed char)pkt[1]);
        if (g_d651c == 1) {
            NS_LOCK(g_ns_lock);
            inpsync_push_input_catchup((short)packet_find_conn_index(conn), (unsigned int *)(pkt + 2));
            NS_UNLOCK(g_ns_lock);
        } else {
            inpsync_push_input(g_local_slot == 0, (unsigned int *)(pkt + 2));
        }
    }
    return ret;
}
