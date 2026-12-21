/* seg157: network input synchronization (inpsync_*): per-player ring queues of 4-byte input states. */
#include "nfs4.h"

#define g_sync_queue(p)   (&DAT_008554d0 + (p) * 128)   /* [8][128] states */
#define g_sync_ready(p)   (&DAT_008564d0 + (p) * 128)            /* [8][128] flags */

/* starts the sync session (only in the net modes that use it); a, b, c are unused */
/* 0x521030 */
void inpsync_init_session(int a, int b, int c)
{
    (void)a; (void)b; (void)c;
    if (g_net < 2) {
        g_no_send = 1;
        g_flag_5bf270 = 1;
        netsync_init_lock_and_nps();
        netsetup_init_lock();
        inpsync_init_lag_thresholds();
    }
}

/* waits for acks, clears all 8 player queues (4 slots pre-filled as ready), resets counters */
/* 0x521060 */
void inpsync_reset_queues(void)
{
    int p, i;

    if (g_net > 1) {
        g_idle_count = 0;
        return;
    }
    g_no_send = 1;
    g_flag_5bf270 = 1;
    packet_wait_all_acks(0x3c, 5, NULL);
    netsync_clear_remote_state();
    for (p = 0; p < 8; p++) {
        for (i = 0; i < 0x80; i++) {
            g_sync_ready(p)[i] = i < 4 ? 1 : 0;
            g_sync_queue(p)[i] = 0;
        }
        (&g_sync_queued)[p] = 4;
    }
    g_sync_consumed = 0;
    g_idle_count = 3;
    netsetup_clear_state();
    g_sync_peak_lag = 0;
    g_flag_5bf270 = 0;
    packet_wait_all_acks(0x3c, 6, NULL);
    g_no_send = 0;
}

/* tears the session down unless aborted */
/* 0x5211a0 */
void inpsync_shutdown(void)
{
    if (g_load_abort == 0 && g_net < 2) {
        g_no_send = 1;
        g_flag_5bf270 = 1;
        netsync_shutdown();
        netsetup_shutdown();
    }
}

/* pushes a local input state into the player's queue; returns 1 if accepted */
/* 0x5211f0 */
int inpsync_push_input(int player, unsigned int *state)
{
    unsigned int slot = (&g_sync_queued)[player] & 0x7f;

    if (g_net_abort != 0) {
        g_no_send = 1;
        return 0;
    }
    if (inpsync_queue_is_full(player) != 0)
        return 0;
    if (g_sync_ready(player)[slot] != 0) {
        if (g_conntype > 1 && g_net_flag_7c4d40 == 0) {
            g_net_abort = 1;
            g_net_abort2 = 1;
        }
        return 0;
    }
    g_sync_queue(player)[slot] = *state;
    g_sync_ready(player)[slot] = 1;
    (&g_sync_queued)[player]++;
    switch (g_conntype) {
    case 0:
        g_idle_count++;
        break;
    case 1:
        if (player != 0) {
            g_idle_count++;
            return 1;
        }
        break;
    case 2:
    case 3:
    case 4:
        if (g_net_flag_7c4d40 == 0 || player != g_local_slot) {
            if (g_d651c != 1) {
                int m = (&g_sync_queued)[1];
                if ((&g_sync_queued)[0] < m)
                    m = (&g_sync_queued)[0];
                g_idle_count = m - 1;
                return 1;
            }
            if (player == 0 && g_local_slot != 0) {
                g_idle_count += g_d651c;
                return 1;
            }
        } else {
            g_idle_count++;
        }
        break;
    }
    return 1;
}

/* like push_input, but when the queue runs ahead of player 0 it drops the oldest entry */
/* 0x5213d0 */
void inpsync_push_input_catchup(int player, unsigned int *state)
{
    unsigned int slot = (&g_sync_queued)[player] & 0x7f;
    int i;

    if (inpsync_queue_is_full(player) != 0)
        return;
    if (g_sync_ready(player)[slot] != 0)
        return;
    if ((&g_sync_queued)[0] + g_sync_thr_c < (&g_sync_queued)[player]) {
        (&g_sync_queued)[player]--;
        for (i = (&g_sync_queued)[0]; i < (&g_sync_queued)[player]; i++)
            g_sync_queue(player)[i & 0x7f] = g_sync_queue(player)[(i + 1) & 0x7f];
        slot = (&g_sync_queued)[player] & 0x7f;
    }
    g_sync_queue(player)[slot] = *state;
    g_sync_ready(player)[slot] = 1;
    (&g_sync_queued)[player]++;
}

/* copies the inputs of slot (frame & 0x7f) to the "current" array and frees the slot */
/* 0x521520 */
void inpsync_commit_frame(unsigned int frame)
{
    unsigned int slot = frame & 0x7f;
    int i;

    if (g_net > 1)
        return;
    for (i = 0; i < g_net_slots; i++) {
        if (g_net_flag_7c4d40 == 0 || i == g_local_slot)
            (&g_sync_current)[i] = g_sync_queue(i)[slot];
    }
    for (i = 0; i < g_net_slots; i++)
        g_sync_ready(i)[slot] = 0;
    g_sync_consumed++;
}

/* reads the current input state of a player */
/* 0x5215e0 */
void inpsync_get_current_input(int player, unsigned int *out)
{
    *out = (&g_sync_current)[player];
}

/* gathers the newest slot of every player (repeating the previous input if missing) */
/* 0x521620 */
void inpsync_collect_frame_inputs(unsigned int *out)
{
    int slot = ((&g_sync_queued)[0] - 1) & 0x7f;
    int p;

    for (p = 0; p < g_net_slots; p++) {
        if (g_sync_ready(p)[slot] == 0) {
            int prev = slot == 0 ? 0x7f : slot - 1;
            (&g_sync_queued)[p]++;
            g_sync_ready(p)[slot] = 1;
            g_sync_queue(p)[slot] = g_sync_queue(p)[prev & 0x7f];
            ((unsigned char *)&g_sync_queue(p)[slot])[3] &= 0xf0;
        }
        out[p] = g_sync_queue(p)[slot];
    }
    g_idle_count++;
}

/* how many frames ahead the local queue should run */
/* 0x521740 */
int inpsync_get_lead_frames(void)
{
    if (g_local_slot != 0 && g_d651c != 0)
        return 0;
    if (g_d651c == 2)
        return (&g_sync_queued)[0] + 0x30;
    return (&g_sync_queued)[0] + 2;
}

/* 0x521780 */
int inpsync_get_consumed_count(void)
{
    return g_sync_consumed;
}

/* 0x521790 */
int inpsync_get_queued_count(void)
{
    return (&g_sync_queued)[0];
}

/* lag in frames (low byte only) between two queue counters */
/* 0x5217a0 */
char inpsync_get_queue_lag(void)
{
    if (g_d651c == 0) {
        int other = g_local_slot == 0 ? 1 : 0;
        return (char)((&g_sync_queued)[other] - (&g_sync_queued)[g_local_slot]);
    }
    return (char)((&g_sync_queued)[0] - g_sync_consumed);
}

/* keeps the maximum lag seen (stored as a byte) */
/* 0x5217f0 */
void inpsync_note_peak_lag(int v)
{
    int p = g_sync_peak_lag;

    if (p < v)
        p = v;
    g_sync_peak_lag = (unsigned char)p;
}

/* picks the queue-length thresholds for the current mode */
/* 0x521830 */
void inpsync_init_lag_thresholds(void)
{
    int a = g_sync_thr_a, b = g_sync_thr_b, c = g_sync_thr_c;

    switch (g_conntype) {
    case 0:
    case 1:
        a = 4;
        break;
    case 2:
        b = 0x10;
        a = 8;
        break;
    case 3:
        a = 4;
        b = 4;
        break;
    case 4:
        if (g_d651c == 1) {
            c = 2;
            b = 0x10;
            a = 8;
        } else if (g_d651c == 2) {
            a = 0x20;
            b = 0x20;
            c = 4;
        } else {
            a = 0x10;
            b = 0x20;
            c = 0x10;
        }
        break;
    }
    g_sync_thr_c = c;
    g_sync_thr_b = b;
    g_sync_thr_a = a;
}

/* 1 when the player's queue may not accept more input (may also halve the peak lag) */
/* 0x5218e0 */
int inpsync_queue_is_full(int player)
{
    int lim = g_sync_thr_b + g_sync_consumed;
    int r = 0;
    int m;

    switch (g_conntype) {
    case 1:
        if (player != 0)
            break;
        /* fall through */
    case 0:
        if (g_sync_consumed + g_sync_thr_a <= (&g_sync_queued)[0])
            r = 1;
        break;
    case 2:
    case 3:
    case 4:
        if (g_net_flag_7c4d40 != 0) {
            if (lim <= (&g_sync_queued)[player])
                r = 1;
        } else if (g_d651c == 1) {
            if (g_local_slot != 0)
                break;
            if (g_flag_5bf270 != 0 && player != 0) {
                r = 1;
                break;
            }
            if (player == 0 && g_sync_thr_b < (int)g_sync_peak_lag) {
                g_sync_peak_lag = g_sync_peak_lag >> 1;
                r = 1;
                break;
            }
            if (g_sync_consumed + g_sync_thr_a <= (&g_sync_queued)[0])
                r = 1;
        } else if (player == g_local_slot) {
            if (g_sync_peak_lag > 4) {
                g_sync_peak_lag >>= 1;
                r = 1;
                break;
            }
            if (lim <= (&g_sync_queued)[player]) {
                r = 1;
                break;
            }
            m = (&g_sync_queued)[0];
            if ((&g_sync_queued)[1] < m)
                m = (&g_sync_queued)[1];
            if (g_sync_consumed + g_sync_thr_a <= m)
                r = 1;
        }
        break;
    }
    return r;
}
