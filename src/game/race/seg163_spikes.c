/* seg163: police spike strips (spikes_*): 8 strip slots of 0x50 bytes at 0x87f364 (active flag,
   4 corner verts, road node/lane, normal, blink size, expiry frame); lane/edge geometry on the track,
   deploy/remove/clear, drawing and the wheel test. Float notes: every float variable is rounded to
   32 bits when stored; intermediate x87 values inside one expression keep extended precision. */
#include "nfs4.h"

#define SLOT(i)             ((&g_spike_slots) + (i) * 0x50)

/* the strips are drawn as RPoly nodes of 0xc0 (option B of spec R09b, D33, as seg059 reads them): the header
   pointers are the members of RPoly, the body (the 4 vertices at +0x40..+0xa0, int words 0x10..0x28 of the node) is
   shifted by RP_SHIFT (0 on i686, 0x30 on x86-64); RP_BODYW(w) is the int word of the body of i686 word w, and a node
   asks rframe_alloc_node for RP_NODE(0xc0) (0x100 on x86-64 after its rounding) */
#define RP_SHIFT            (PSIZE(RPoly) - 0x20)
#define RP_BODYW(w)         ((w) + RP_SHIFT / 4)
#define RP_NODE(n)          ((n) + RP_SHIFT)



/* lateral offset of lane idx on road node seg, clamped to the road edges */
/* 0x5266d0 */
float spikes_calc_lane_offset(int seg, int idx)
{
    TrackNode *n = &g_track_nodes[seg];
    CC_F32 float off = 0;

    if (6 - n->left_lanes == idx || n->right_lanes + 7 == idx) {
        if (idx < 7)
            off = (float)-(6 - idx) * n->left_lane_width + g_k_lane_edge_r;
        else
            off = (float)(idx - 7) * n->right_lane_width + g_k_lane_edge_l;
    } else if (idx < 7) {
        off = (float)-(6 - idx) * n->left_lane_width - n->left_lane_width * g_k_lane_half;
    } else {
        off = n->right_lane_width * g_k_lane_half + (float)(idx - 7) * n->right_lane_width;
    }
    if (n->right_edge + g_k_lane_edge_r < off)
        off = n->right_edge + g_k_lane_edge_r;
    if (off < -n->left_edge + g_k_lane_edge_l)
        off = -n->left_edge + g_k_lane_edge_l;
    return off;
}

/* world point of lane `lane` on node seg, moved to one end (side) of the strip, then height-fixed */
/* 0x5268b0 */
Vec3f spikes_calc_edge_point(int seg, int lane, int side)
{
    CC_F32 float pos[3], right[3], tmp[3];
    float p[3];
    PVAR(TrackPos) state;
    Vec3f r;
    CC_F32 float off, half;
    TrackNode *n;

    pos[0] = g_track_nodes[seg].pos[0];
    pos[1] = g_track_nodes[seg].pos[1];
    pos[2] = g_track_nodes[seg].pos[2];
    right[0] = g_track_nodes[seg].right[0];
    right[1] = g_track_nodes[seg].right[1];
    right[2] = g_track_nodes[seg].right[2];
    off = spikes_calc_lane_offset(seg, lane);
    tmp[0] = right[0] * off;
    tmp[1] = right[1] * off;
    tmp[2] = right[2] * off;
    p[0] = pos[0] + tmp[0];
    p[1] = pos[1] + tmp[1];
    p[2] = pos[2] + tmp[2];
    n = &g_track_nodes[seg];
    half = ((float)n->left_lanes * n->left_lane_width + (float)n->right_lanes * n->right_lane_width)
           * g_k_half_width_scale;
    if (side == 0)
        half = -half;
    /* the scaled half width stays an unrounded x87 value in the original */
    tmp[0] = right[0] * (half * g_k_edge_scale);
    tmp[1] = right[1] * (half * g_k_edge_scale);
    tmp[2] = right[2] * (half * g_k_edge_scale);
    p[0] = p[0] + tmp[0];
    p[1] = p[1] + tmp[1];
    p[2] = p[2] + tmp[2];
    bworldsm_init_pos_and_height((TrackPos *)&state, p, seg);
    r.x = p[0];
    r.y = p[1];
    r.z = p[2];
    return r;
}

/* empty all 8 slots (three identical copies exist in the original) */
/* 0x526ab0 */
void spikes_clear_all_a(void)
{
    memclear((&g_spike_slots), 0x280);
}

/* 0x526ad0 */
void spikes_clear_all_b(void)
{
    memclear((&g_spike_slots), 0x280);
}

/* 0x526af0 */
void spikes_clear_all_c(void)
{
    memclear((&g_spike_slots), 0x280);
}

/* fill slot: two end points of the strip across the lane at node seg, strip normal, blink size, expiry */
/* 0x526b10 */
void spikes_deploy(int slot, int seg, int lane, int expire)
{
    float up[3], dir[3];
    CC_F32 float scale;
    float *s;
    Vec3f a, b;
    TrackNode *n;

    up[0] = (&g_up_vec)[0];
    up[1] = (&g_up_vec)[1];
    up[2] = (&g_up_vec)[2];
    n = &g_track_nodes[seg];
    scale = ((float)n->left_lanes * n->left_lane_width + (float)n->right_lanes * n->right_lane_width)
            * g_k_strip_scale;
    a = spikes_calc_edge_point(seg, lane, 0);
    *(Vec3f *)(SLOT(slot) + 0x28) = a;
    b = spikes_calc_edge_point(seg, lane, 1);
    *(Vec3f *)(SLOT(slot) + 0x1c) = b;
    *(Vec3f *)(SLOT(slot) + 4) = *(Vec3f *)(SLOT(slot) + 0x28);
    s = (float *)(SLOT(slot) + 4);
    s[1] = s[1] + g_k_height_offset;
    *(Vec3f *)(SLOT(slot) + 0x10) = *(Vec3f *)(SLOT(slot) + 0x1c);
    s = (float *)(SLOT(slot) + 0x10);
    s[1] = g_k_height_offset + s[1];
    *(int *)SLOT(slot) = 1;
    *(float *)(SLOT(slot) + 0x48) = scale * g_k_blink_scale;
    *(int *)(SLOT(slot) + 0x34) = seg;
    *(int *)(SLOT(slot) + 0x38) = lane;
    *(int *)(SLOT(slot) + 0x4c) = expire;
    dir[0] = *(float *)(SLOT(slot) + 0x10) - *(float *)(SLOT(slot) + 4);
    dir[1] = *(float *)(SLOT(slot) + 0x14) - *(float *)(SLOT(slot) + 8);
    dir[2] = *(float *)(SLOT(slot) + 0x18) - *(float *)(SLOT(slot) + 0xc);
    vmath_vec3_normalize(dir);
    vec3_cross(dir, up, (float *)(SLOT(slot) + 0x3c));
}

/* deactivate one slot */
/* 0x526d90 */
void spikes_remove(int slot)
{
    *(int *)SLOT(slot) = 0;
}

/* draw all active strips as textured quads (blinking during the last frames before expiry) */
/* 0x526dc0 */
void spikes_draw(int *view)
{
    unsigned int v[4][8];       /* projected corners: +8 z, +0x10 color, +0x14 clip flags, +0x18/0x1c u,v */
    RList list;
    int *node;
    int i, k;

    list.head = g_empty_list.head;
    list.tail = DAT_0082905c;
    rframe_clear_list();
    for (i = 0; i < 8; i++) {
        if (*(int *)SLOT(i) == 0)
            continue;
        if (*(int *)(SLOT(i) + 0x4c) > g_frame_tick && (((unsigned int)(*(int *)(SLOT(i) + 0x4c) - g_frame_tick)) & 0x10) != 0)
            continue;       /* blink off */
        clip_transform_project_verts(4, (float *)(SLOT(i) + 4), (float *)((char *)view + 0x44),
                                     (float *)((char *)view + 0x38), (float *)v[0]);
        if (*(float *)&v[0][2] > g_k_near_z)
            continue;
        if (((unsigned char)v[1][5] & (unsigned char)v[0][5] & (unsigned char)v[2][5] & (unsigned char)v[3][5]) != 0)
            continue;
        if (rframe_alloc_node(&node, RP_NODE(0xc0)) == 0)
            continue;
        v[0][6] = 0;
        v[0][7] = 0x3ca3d70a;
        v[0][4] = 0xffffffff;
        for (k = 0; k < 8; k++) ((unsigned int *)(node + RP_BODYW(0x10)))[k] = v[0][k];
        v[1][6] = *(unsigned int *)(SLOT(i) + 0x48);
        v[1][7] = 0x3ca3d70a;
        v[1][4] = 0xffffffff;
        for (k = 0; k < 8; k++) ((unsigned int *)(node + RP_BODYW(0x18)))[k] = v[1][k];
        v[2][6] = *(unsigned int *)(SLOT(i) + 0x48);
        v[2][7] = 0x3f7ae148;      /* overwritten at once by the next store in the original (dead) */
        v[2][7] = 0x3f800000;
        v[2][4] = 0xffffffff;
        for (k = 0; k < 8; k++) ((unsigned int *)(node + RP_BODYW(0x20)))[k] = v[2][k];
        v[3][6] = 0;
        v[3][7] = 0x3f7ae148;
        v[3][4] = 0xffffffff;
        for (k = 0; k < 8; k++) ((unsigned int *)(node + RP_BODYW(0x28)))[k] = v[3][k];
        *(short *)(node + 1) = 0;
        *(short *)((char *)node + 6) = 0x52;
        ((RPoly *)node)->mat = &DAT_0087f358;
        ((RPoly *)node)->verts[0] = node + RP_BODYW(0x10);
        ((RPoly *)node)->verts[1] = node + RP_BODYW(0x18);
        ((RPoly *)node)->verts[2] = node + RP_BODYW(0x20);
        ((RPoly *)node)->verts[3] = node + RP_BODYW(0x28);
    }
    list = rframe_get_list();
    rframe_submit_list_or_alt(view, (int *)&list, DAT_0086fa94);
}

/* test the 4 wheels of a car (track node car+0xf8, wheel positions car+0x2f0) against the strips near
   its node; returns a bit mask of wheels touching a strip and the slot in *out_slot */
/* 0x527010 */
unsigned int spikes_test_car_wheels(Car *car, int *out_slot)
{
    unsigned int result = 0;
    int slot, w, j;
    int n0, n1, n2;
    float T[9];
    CC_F32 float wp[3];
    CC_F32 float q[3];
    unsigned int mask[4];
    char *c = (char *)car;

    for (slot = 0; slot < 8; slot++) {
        if (*(int *)SLOT(slot) == 0)
            continue;
        if (!(g_frame_tick >= *(int *)(SLOT(slot) + 0x4c)))
            continue;
        n0 = *(int *)(c + 0xf8) - 1;
        if (n0 < 0)
            n0 += g_track_node_count;
        n1 = *(int *)(c + 0xf8);
        n2 = *(int *)(c + 0xf8) + 1;
        if (n2 >= g_track_node_count)
            n2 -= g_track_node_count;
        if (*(int *)(SLOT(slot) + 0x34) != n0 && *(int *)(SLOT(slot) + 0x34) != n1
            && *(int *)(SLOT(slot) + 0x34) != n2)
            continue;
        mat3_transpose((float *)(c + 0x34), T);
        for (w = 0; w < 4; w++) {
            float *src = (float *)(c + 0x2f0 + w * 0x50);
            float *v;
            CC_F32 float t[3], u[3];

            u[0] = src[0];
            u[1] = src[1];
            u[2] = src[2];
            u[0] = -u[0];
            u[1] = -u[1];
            u[2] = -u[2];
            wp[0] = u[0] * T[0] + u[1] * T[3] + u[2] * T[6];
            wp[1] = u[0] * T[1] + u[1] * T[4] + u[2] * T[7];
            wp[2] = u[0] * T[2] + u[1] * T[5] + u[2] * T[8];
            for (j = 0; j < 4; j++) {
                mask[j] = 0;
                v = (float *)(SLOT(slot) + 4 + j * 12);
                t[0] = v[0] * T[0] + v[1] * T[3] + v[2] * T[6];
                t[1] = v[0] * T[1] + v[1] * T[4] + v[2] * T[7];
                t[2] = v[0] * T[2] + v[1] * T[5] + v[2] * T[8];
                q[0] = t[0] + wp[0];
                q[1] = t[1] + wp[1];
                q[2] = t[2] + wp[2];
                if (q[0] > g_k_hi) *(unsigned char *)&mask[j] |= 2;
                if (q[1] > g_k_hi) *(unsigned char *)&mask[j] |= 8;
                if (q[2] > g_k_hi) *(unsigned char *)&mask[j] |= 0x20;
                if (q[0] < g_k_lo) *(unsigned char *)&mask[j] |= 1;
                if (q[1] < g_k_lo) *(unsigned char *)&mask[j] |= 4;
                if (q[2] < g_k_lo) *(unsigned char *)&mask[j] |= 0x10;
            }
            if ((mask[3] & mask[0] & mask[1] & mask[2]) == 0)
                result |= 1 << (w & 0x1f);
        }
        if (result != 0) {
            *out_slot = slot;
            return result;
        }
    }
    return 0;
}
