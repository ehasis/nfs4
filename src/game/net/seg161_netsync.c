/* seg161: in-race network sync (car state packets 0x0e, finish 0x10, final car data 0x0f, remote car table at 0x87e3b4). */
#include "nfs4.h"
#include <string.h>
#include <strings.h>
#include "plat_win32.h"



/* Creates the sync lock once and (NPS online) posts the two NPS commands. */
/* 0x5239f0 */
void netsync_init_lock_and_nps(void)
{
    if (g_netsync_state.lock == (void *)0)
        g_netsync_state.lock = cs_create();
    if (g_d651c == 2) {
        if (!(g_d651c == g_trackmode && g_ko_ev_b != 0 && g_trackmode == 1 && g_ko_ev_a == 0)) {
            (*(unsigned int *)&g_payload) = 0;
            g_payname = 0;
            npsq_post_command(0x1a, ((unsigned int *)&g_payload), 0);
        }
        (*(unsigned int *)&g_payload) = 1;
        npsq_post_command(0x22, ((unsigned int *)&g_payload), 0);
    }
}

/* Clears the per-car sync blocks and the remote table, keeping the lock. */
/* 0x523a80 */
void netsync_clear_remote_state(void)
{
    void *lock = g_netsync_state.lock;
    int i;

    g_clear_3c = 0;
    g_clear_40 = 0;
    for (i = 0; i < g_cdb_racer_count; i++)
        memclear(&g_car_ptrs_all[i]->sync, 0x8c);
    CS_ENTER((LPCRITICAL_SECTION)g_netsync_state.lock);
    memclear(&g_netsync_state, 0xa88); PCLEARED(NetRemoteState, &g_netsync_state);
    g_netsync_state.lock = lock;
    CS_LEAVE((LPCRITICAL_SECTION)lock);
}

/* Drops the lock under itself and destroys it; tells NPS (online). */
/* 0x523b00 */
void netsync_shutdown(void)
{
    void *lock = g_netsync_state.lock;

    CS_ENTER((LPCRITICAL_SECTION)lock);
    g_netsync_state.lock = (void *)0;
    CS_LEAVE((LPCRITICAL_SECTION)lock);
    cs_destroy(lock);
    if (g_d651c == 2) {
        (*(unsigned int *)&g_payload) = 0;
        npsq_post_command(0x22, ((unsigned int *)&g_payload), 0);
    }
}

/* Every 8th tick: sends type 0x0e packet with the local car (and the AI cars when host). */
/* 0x523b60 */
void netsync_send_car_state(int time)
{
    char buf[0x27 + 16 * 0x21 + 8];
    unsigned int len;
    int i;

    if (g_net > 1 || g_net_flag_7c4d40 == 0 || (g_net_time & 7) != 7)
        return;
    if (g_car_ptrs_all[g_local_slot]->race_state == 3 && g_is_host == 0 && (g_net_time & 0x1f) != 0x1f)
        return;
    memset(buf, 0, sizeof(buf));
    netsync_signal_if_remote_ahead();
    buf[0] = 0x0e;
    *(int *)(buf + 2) = time;
    buf[1] = (char)g_packet_session_info.local_slot;
    netsync_pack_car_state((NetCarStateRec *)(buf + 6), g_car_ptrs_all[g_local_slot]);
    if (g_is_host == 0) {
        len = 0x27;
    } else {
        for (i = 0; i < g_ai_car_count; i++)
            netsync_pack_car_state((NetCarStateRec *)(buf + 0x27 + i * 0x21), g_car_ptrs_all[i + g_ai_car_base]);
        len = g_ai_car_count * 0x21 + 0x27;
    }
    packet_send((NetConn *)0, buf, len);
    if (g_car_ptrs_all[g_local_slot]->race_state == 3)
        netsync_send_finish_packet(g_local_slot);
}

/* Handler of type 0x0e: relays (host), stores the record(s) into the rx slots under the lock. */
/* 0x523ca0 */
void netsync_on_car_state_packet(int unused, NetPktCarState *pkt, unsigned int len)
{
    unsigned int slot = pkt->car_slot;
    int i;
    char *p = (char *)pkt;

    (void)unused;

    if ((int)g_netsync_state.rx[slot].timestamp > pkt->time)
        return;
    if (g_is_host != 0 && g_d651c != 2) {
        for (i = 1; i < g_packet_session_info.num_players; i++) {
            if ((unsigned int)i != slot)
                packet_send(g_packet_peer_conns[i], p, len);
        }
    }
    if (g_netsync_state.lock != (void *)0) {
        CS_ENTER((LPCRITICAL_SECTION)g_netsync_state.lock);
        bcopy(p + 6, &g_netsync_state.rx[slot], 0x21);
        g_netsync_state.rx[slot].timestamp = pkt->time;
        if (slot == 0) {
            for (i = 0; i < g_ai_car_count; i++) {
                bcopy(p + 0x27 + i * 0x21, &g_netsync_state.rx[i + g_ai_car_base], 0x21);
                g_netsync_state.rx[i + g_ai_car_base].timestamp = pkt->time;
            }
        }
        CS_LEAVE((LPCRITICAL_SECTION)g_netsync_state.lock);
    }
}

/* Sends the type 0x10 "finished" packet once. */
/* 0x523e20 */
void netsync_send_finish_packet(int car)
{
    char buf[0x10];

    if (g_netsync_state.finish_sent == 0) {
        g_netsync_state.finish_sent = 1;
        buf[0] = 0x10;
        buf[1] = (char)car;
        *(int *)(buf + 2) = g_car_ptrs_all[car]->progress_time;
        *(int *)(buf + 6) = g_car_ptrs_all[car]->lap_start_time;
        packet_send((NetConn *)0, buf, 10);
    }
}

/* Handler of type 0x10: relays (host) and marks the car finished. */
/* 0x523e90 */
void netsync_on_finish_packet(int unused, NetPktFinish *pkt, unsigned int len)
{
    unsigned int i;

    (void)unused;
    if (g_is_host != 0 && g_d651c != 2) {
        for (i = 1; (int)i < g_packet_session_info.num_players; i++) {
            if (pkt->car_slot != i)
                packet_send(g_packet_peer_conns[i], (char *)pkt, len);
        }
    }
    g_car_ptrs_all[pkt->car_slot]->race_state = 3;
    g_car_ptrs_all[pkt->car_slot]->progress_time = pkt->finish_time;
    g_car_ptrs_all[pkt->car_slot]->progress_total = g_track_node_count * g_lap_count;
    g_car_ptrs_all[pkt->car_slot]->lap_start_time = pkt->finish_aux;
    g_car_ptrs_all[pkt->car_slot]->sync_hold = 1;
}

/* Sends the final car data (type 0x0f, 0xb0 bytes at car+0x21c) of the local car and, as host, the AI cars. */
/* 0x523fa0 */
void netsync_broadcast_final_car_data(void)
{
    char buf[0xb2];
    int i;

    if (g_net_flag_7c4d40 != 0 && g_conntype > 1) {
        packet_wait_all_acks(0x5a, 0x22, (int (*)(void))0);
        buf[0] = 0x0f;
        buf[1] = (char)g_local_slot;
        bcopy(&g_car_ptrs_all[g_local_slot]->progress_total, buf + 2, 0xb0);
        packet_send((NetConn *)0, buf, 0xb2);
        if (g_is_host != 0) {
            for (i = g_net_slots; i < g_cdb_racer_count; i++) {
                buf[1] = (char)i;
                if (g_car_ptrs_all[i] != (Car *)0) {
                    bcopy(&g_car_ptrs_all[i]->progress_total, buf + 2, 0xb0);
                    timer_dispatch(0);
                    packet_send((NetConn *)0, buf, 0xb2);
                }
            }
        }
        packet_wait_all_acks(0x5a, 0x23, (int (*)(void))0);
    }
}

/* Handler of type 0x0f: stores the 0xb0 bytes into the car, relays when host. */
/* 0x5240a0 */
void netsync_on_car_data_packet(int unused, NetPktCarData *pkt, unsigned int len)
{
    (void)unused;
    (void)len;
    bcopy(pkt->data, &g_car_ptrs_all[pkt->car_slot]->progress_total, 0xb0);
    if (g_is_host != 0)
        packet_send((NetConn *)0, (char *)pkt, 0xb2);
}

/* Copies the newest received record of the car's slot into the unpacked table; 1 when it was new. */
/* 0x524100 */
unsigned int netsync_refresh_remote_car(Car *car)
{
    NetRxCarSlot tmp;

    if (g_netsync_state.rx[car->car_id].timestamp == (unsigned int)car->sync.remote_stamp)
        return 0;
    CS_ENTER((LPCRITICAL_SECTION)g_netsync_state.lock);
    bcopy(&g_netsync_state.rx[car->car_id], &tmp, 0x28);
    CS_LEAVE((LPCRITICAL_SECTION)g_netsync_state.lock);
    netsync_unpack_car_state(&tmp.state, &g_netsync_state.cars[car->car_id]);
    g_netsync_state.cars[car->car_id].timestamp = tmp.timestamp;
    return 1;
}

/* lap difference of the car clamped to -10..10 */
static int netsync_lap_diff(Car *c)
{
    int d = c->lap - c->start_lap;

    if (d > -10 && d > 10)
        return 10;
    d = c->lap - c->start_lap;
    if (d <= -10)
        return -10;
    return d;
}

/* Applies the remote state of the car's slot to its sync block (position, matrices, speed, lag). */
/* 0x5241c0 */
int netsync_apply_remote_state_to_car(Car *car)
{
    unsigned int fresh;
    int extrap, tmp, lag_pos;
    NetRemoteCar *rc;
    Car *rcar;

    fresh = netsync_refresh_remote_car(car);
    car->sync.remote_stamp = g_netsync_state.cars[car->car_id].timestamp;
    if (car->sync.remote_stamp == 0) {
        car->sync.speed = aitrack_get_speed_file_speed(g_car_ptrs_all[car->car_id]->track_pos.node, 0) * g_k_speed_scale;
        if (g_reverse_dir != 0)
            car->sync.speed = car->sync.speed * g_k_speed_rev;
        car->sync.seg_lag = 0;
    }
    rc = &g_netsync_state.cars[car->car_id];
    if (fresh != 0) {
        memcpy(car->sync.pos, rc->pos, 12);
        memcpy(car->sync.orient, rc->orient, 36);
        memcpy(car->sync.vel, rc->vel, 12);
        memcpy(car->sync.orient2, rc->road_frame, 36);
        memcpy(car->sync.vel, rc->vel, 12);
        memcpy(car->sync.vec_7bc, rc->angvel, 12);
        car->sync.speed = rc->road_speed;
        car->sync.remote_flags = rc->flags;
        rcar = g_car_ptrs_all[car->car_id];
        rcar->siren_flag = (unsigned char)(rc->flags & 1);
        rcar->signal_state = (unsigned short)(rc->flags << 12) >> 14;
        car->sync.remote_short_77c = (short)rc->lap_pos;
        ((unsigned char *)car)[0x77f] |= 0x20;
    } else {
        ((unsigned char *)car)[0x77f] &= 0xdf;
    }
    car->sync.sync_counter = g_net_time - car->sync.remote_stamp;
    extrap = cc_fistp((double)car->sync.speed * g_k_extrap * (double)car->sync.sync_counter);
    if (g_reverse_dir != 0)
        extrap = -extrap;
    car->sync.seg_index = g_netsync_state.cars[car->car_id].lap_pos + extrap;
    rcar = g_car_ptrs_all[car->car_id];
    tmp = netsync_lap_diff(rcar) * g_track_node_count;
    if (g_reverse_dir != 0)
        lag_pos = g_track_node_count - g_car_ptrs_all[car->car_id]->track_pos.node;
    else
        lag_pos = g_car_ptrs_all[car->car_id]->track_pos.node;
    tmp += lag_pos;
    car->sync.seg_lag = (short)(tmp - (short)car->sync.seg_index);
    if (car->sync.seg_lag < -100 || car->sync.seg_lag > 100) {
        if (car->sync.seg_lag < (-g_track_node_count) / 2 || car->sync.seg_lag > g_track_node_count / 2) {
            while (car->sync.seg_lag > g_track_node_count / 2)
                car->sync.seg_lag -= (short)g_track_node_count;
            while (car->sync.seg_lag < (-g_track_node_count) / 2)
                car->sync.seg_lag += (short)g_track_node_count;
        }
    }
    return 1;
}

/* Signals the tick worker when some remote car is ahead of the local tick limit. */
/* 0x5245d0 */
void netsync_signal_if_remote_ahead(void)
{
    int i;

    for (i = 0; i < g_net_slots; i++) {
        if (i == g_local_slot)
            continue;
        if (g_sim_target_tick < (int)g_netsync_state.cars[i].timestamp) {
            tick_signal_worker();
            return;
        }
    }
}

/* v . (m + 0x18) as float; every partial sum is stored as float. */
/* 0x524620 */
float netsync_dot_vec3_at_0x18(float *v, float *m)
{
    CC_F32 float t;

    t = v[0] * m[6];
    t = v[1] * m[7] + t;
    t = v[2] * m[8] + t;
    return t;
}

/* Packs 3 floats as sign + 23-bit fixed point (low 16 / high 7 bits split) into 9 bytes. */
/* 0x524670 */
void netsync_pack_vec3_hi(float *v, unsigned short *out)
{
    unsigned char *p = (unsigned char *)out;
    CC_F32 float a;
    int r, i;

    for (i = 0; i < 3; i++) {
        if (v[i] > 0.0f)
            a = v[i];
        else
            a = -v[i];
        r = cc_fistp((double)a * g_k_pos_pack);
        *(unsigned short *)(p + i * 2) = (unsigned short)(((r >> 16) & 0x7fff) | ((v[i] < 0.0f) << 15));
        p[6 + i] = (unsigned char)(r >> 8);
    }
}

/* Inverse of netsync_pack_vec3_hi. */
/* 0x524840 */
void netsync_unpack_vec3_hi(unsigned short *in, float *out)
{
    unsigned char *p = (unsigned char *)in;
    int i, t;

    for (i = 0; i < 3; i++) {
        t = (p[6 + i] << 8) | ((*(unsigned short *)(p + i * 2) & 0x7fff) << 16);
        out[i] = (float)t * g_k_pos_unpack;
        if (p[i * 2 + 1] & 0x80)
            ((unsigned char *)out)[i * 4 + 3] ^= 0x80;
    }
}

/* Packs 3 floats as sign + saturating 7.8 fixed point into 6 bytes (bytes 0-2 = sign/high, 3-5 = low). */
/* 0x524950 */
void netsync_pack_vec3_lo(float *v, unsigned short *out)
{
    unsigned char *p = (unsigned char *)out;
    CC_F32 float a;
    int r, hi, i;

    for (i = 0; i < 3; i++) {
        if (v[i] > 0.0f)
            a = v[i];
        else
            a = -v[i];
        r = cc_fistp((double)a * g_k_vel_pack);
        hi = r >> 16;
        if (hi > 0x7f) {
            p[i] = 0x7f;
            p[3 + i] = 0xff;
        } else {
            p[i] = (unsigned char)(hi & 0x7f);
            p[3 + i] = (unsigned char)(r >> 8);
        }
        p[i] |= (unsigned char)((v[i] < 0.0f) << 7);
    }
}

/* Inverse of netsync_pack_vec3_lo. */
/* 0x524b90 */
void netsync_unpack_vec3_lo(unsigned short *in, float *out)
{
    unsigned char *p = (unsigned char *)in;
    int i, t;

    for (i = 0; i < 3; i++) {
        t = (p[3 + i] << 8) | ((p[i] & 0x7f) << 16);
        out[i] = (float)t * g_k_vel_unpack;
        if (p[i] & 0x80)
            ((unsigned char *)out)[i * 4 + 3] ^= 0x80;
    }
}

/* Packs the 0x21-byte car record: quaternion, position, velocity, angular velocity, flag bits, lap position. */
/* 0x524cb0 */
void netsync_pack_car_state(NetCarStateRec *out, Car *car)
{
    float q[4];
    unsigned short f;
    int d, i;
    short node;

    quat_from_mat3(car->orient, q);
    for (i = 0; i < 4; i++)
        out->quat[i] = (short)(cc_fistp((double)q[i] * g_k_quat_pack) >> 2);
    netsync_pack_vec3_hi(car->pos, (unsigned short *)out);
    netsync_pack_vec3_lo(car->vel, (unsigned short *)out->vel_lo);
    netsync_pack_vec3_lo(car->ang_vel, (unsigned short *)out->angvel_lo);
    /* the original leaves flag bits 13-15 as stack garbage; zeroed here */
    f = 0;
    f |= (unsigned short)(car->siren_flag & 1);
    f |= (unsigned short)((car->wrong_way_timer > 0x3f) << 1);
    f |= (unsigned short)((car->signal_state & 3) << 2);
    f |= (unsigned short)((car->brake != 0) << 4);
    f |= (unsigned short)((*(int *)&car->slip_front > 0x3dcccccd) << 5);
    f |= (unsigned short)((*(int *)&car->slip_rear > 0x3dcccccd) << 6);
    f |= (unsigned short)((car->gear & 0xf) << 7);
    f |= (unsigned short)((car->respawn_lock != 0) << 11);
    f |= (unsigned short)((car->airborne_count != 0) << 12);
    out->flags = f;
    node = (short)g_track_node_count;
    d = netsync_lap_diff(car);
    out->lap_pos = (short)((short)d * node);
    if (g_reverse_dir == 0)
        out->lap_pos = out->lap_pos + (short)car->track_pos.node;
    else
        out->lap_pos = out->lap_pos + (short)(node - (short)car->track_pos.node);
}

/* Inverse of netsync_pack_car_state: rebuilds the matrices and the road frame speed of the remote car. */
/* 0x524f80 */
void netsync_unpack_car_state(NetCarStateRec *pkt, NetRemoteCar *out)
{
    float q[4];
    Vec3f pos, frame;
    PVAR(TrackPos) tp;
    int lap, t;

    q[0] = (float)(pkt->quat[0] << 2) * g_k_quat_unpack;
    q[1] = (float)(pkt->quat[1] << 2) * g_k_quat_unpack;
    q[2] = (float)(pkt->quat[2] << 2) * g_k_quat_unpack;
    q[3] = (float)(pkt->quat[3] << 2) * g_k_quat_unpack;
    quat_to_mat3(q, out->orient);
    netsync_unpack_vec3_hi((unsigned short *)pkt, out->pos);
    netsync_unpack_vec3_lo((unsigned short *)pkt->vel_lo, out->vel);
    netsync_unpack_vec3_lo((unsigned short *)pkt->angvel_lo, out->angvel);
    out->flags = pkt->flags;
    lap = pkt->lap_pos;
    out->lap_pos = lap;
    t = lap;
    if (!(t > 0))
        t = -t;
    /* unk_78 holds an int (node index), not a float */
    *(int *)&out->unk_78 = t % g_track_node_count;
    if ((lap < 0) != g_reverse_dir)
        *(int *)&out->unk_78 = (g_track_node_count - 1) - *(int *)&out->unk_78;
    pos.x = out->pos[0];
    pos.y = out->pos[1];
    pos.z = out->pos[2];
    tp.node = *(int *)&out->unk_78;
    PFIELD(TrackPos, &tp, quad_ptr) = (unsigned short *)0;
    bworldsm_locate_pos_on_track(&pos.x, (TrackPos *)&tp);
    frame = bworldsm_get_node_frame((TrackPos *)&tp, (unsigned int *)out->road_frame);
    out->road_speed = netsync_dot_vec3_at_0x18(out->vel, out->road_frame);
}
