/* seg004: police dispatch (copdisp_*): order blocks of cops and helicopters, roadblock slots, pursuit
   groups and radio events.
   Layouts discovered (all raw offsets):
   - order block (cop: Car+0x774 -> table 0x5cb428 stride 0x14; heli: Car+0x298): +0 type, +1 latch,
     +2 seg (unsigned short), +4 len (unsigned short), +6 dir, +8 a (roadblock slot / heli target group), +0xc b (group),
     +0x10 c (car). Types: 0/1/2 patrol, 3 escort ahead, 4 roadblock, 5 pursue, 6, 7, 8.
   - saved default orders: 0x5cb4c8 stride 0x14 (type, seg, len, dir) indexed by Car.cop_index.
   - pursuit group (Car.cop_group, table 0x5cb588 stride 0x68): +0 state, +4 time, +0x10 leader car,
     +0x3c member count, +0x40 member cars.
   - roadblock slot (0x5cbd4c, 4 x 0x210): +0 state (0 free, 1 used, 2 finished), +4 segment, +8 cop count,
     +0xc cops, +0x2c 3 flares (stride 0x9c, timer at flare+4), +0x200 prop count, +0x204 3 prop handles.
   - helicopter Car: +0x1e8 own index, +0x288 state, +0x28c / +0x290 event masks, +0x298 order block,
     +0x330 flag. */
#include "nfs4.h"
#include <string.h>

#define DAT_0087f39c_at(i) (*(int *)((char *)&DAT_0087f39c + (i) * 0x50))

#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define U32(p, off) (*(unsigned int *)((char *)(p) + (off)))
#define U8(p, off) (*(unsigned char *)((char *)(p) + (off)))
/* pointer fields read by raw offset (layout slots, symbols/ptr64/slots.tsv; spec R09b): every base is an object
   of the data block (the order blocks 0x5cb428/0x5cbc44, the pursuit groups 0x5cb588, the roadblock slots 0x5cbd4c,
   the copters of the pool 0x6818cc), so the pointers are read through the mirror */
#define PP(p, off) (*(void **)PSLOT_DATA((char *)(p) + (off)))
#define PC(p, off) (*(char **)PSLOT_DATA((char *)(p) + (off)))
#define PCAR(p, off) (*(Car **)PSLOT_DATA((char *)(p) + (off)))
#define CAR_NODE(c) I32(c, 0xf8)
#define CAR_STATUS(c) U32(c, 0x5ac)
#define CAR_GROUP(c) ((c)->cop_group)
#define CAR_ORDER(c) ((char *)(c)->cop_slot)
#define HELI_ORDER(h) PC(h, 0x298)

/* step of the game's LCG: returns bits 8..23 of seed*mult, stores the product and the new seed */
static unsigned int lcg_next(void)
{
    g_rand_prod = g_lcg_state * g_rand_mult;
    g_lcg_state = g_rand_prod & 0xffff;
    return (g_rand_prod & 0xffff00) >> 8;
}

/* segment `node` moved by `delta` (sign selects the wrap direction), wrapped to the track length */
static int wrap_node(int node, int delta)
{
    int s = node + delta;
    if (delta < 0) {
        if (s < 0)
            s += g_track_node_count;
    } else if (s >= g_track_node_count) {
        s -= g_track_node_count;
    }
    return s;
}

/* writes the order block of heli number heli_index */
/* 0x407aa0 */
void copdisp_set_heli_order(int heli_index, unsigned char type, void *target, unsigned short seg, unsigned short len, unsigned char dir)
{
    unsigned char *o = (unsigned char *)HELI_ORDER((((char * *)&g_heli_cars))[heli_index]);

    *o = type;
    *(unsigned short *)(o + 2) = seg;
    *(unsigned short *)(o + 4) = len;
    o[6] = dir;
    PP(o, 8) = target;
    o[1] = 0;
}

/* writes the order block of a cop */
/* 0x407b10 */
void copdisp_set_cop_order(Car *cop, unsigned char type, void *a, void *b, Car *c, unsigned short seg, unsigned short len, unsigned char dir)
{
    unsigned char *o = (unsigned char *)CAR_ORDER(cop);

    PP(o, 8) = a;
    PP(o, 0xc) = b;
    PCAR(o, 0x10) = c;
    *o = type;
    *(unsigned short *)(o + 2) = seg;
    *(unsigned short *)(o + 4) = len;
    o[6] = dir;
    o[1] = 0;
}

/* clears the "event sent" latch of the cop's order */
/* 0x407b80 */
void copdisp_clear_order_latch(Car *cop)
{
    U8(CAR_ORDER(cop), 1) = 0;
}

/* first pursuit of the first racer: set up its group, announce, send heli 0 */
/* 0x407ba0 */
void copdisp_begin_first_pursuit(void)
{
    int now = g_frame_tick;
    Car *car = g_car_ptrs_racers[0];
    int *g = (int *)car->cop_group;

    if (g[0] == 0) {
        g[0] = 1;
        g[1] = now;
        g[2] = 0xffffff;
        g[0xf] = 0;
        (*(Car **)PSLOT_DATA((unsigned int *)g + (0x19))) = 0;   /* 0x64: the leader of the pursuit (a pointer) */
        g[0x18] = 0;
        PCAR(g, 0x10) = car;
    }
    g[9] = g[9] + 1;
    g[10] = 0;
    g[5] = 0;
    airadio_cop_start_announce(PCAR(g, 0x10));
    if (g_copter_count != 0 && g_racers_active != 0) {
        airadio_announce_suspect_location(PCAR(g, 0x10));
        copdisp_set_heli_order(0, 4, g, 0, 0, 0);
    }
}

/* restores the cop's default (saved) order */
/* 0x407c60 */
void copdisp_restore_cop_order(Car *cop)
{
    unsigned char *s = (&g_saved_orders) + cop->cop_index * 0x14;

    copdisp_set_cop_order(cop, s[0], 0, 0, 0, *(unsigned short *)(s + 2), *(unsigned short *)(s + 4), s[6]);
}

/* gives the cop a patrol order over its slice of the track and saves it as the default */
/* 0x407cd0 */
void copdisp_assign_patrol_order(Car *cop)
{
    int idx = cop->cop_index;
    unsigned char *saved = (&g_saved_orders) + idx * 0x14;
    unsigned char *o = (unsigned char *)cop->cop_slot;
    int slice = g_track_node_count / (g_num_cops + 1);
    int third = (slice * 2) / 3;
    unsigned int r = lcg_next();
    int seg, start;

    if (g_lap_mode == 1) {
        seg = idx * slice + (int)(((slice / 2) * r) >> 16);
        start = aitrack_get_start_segment() - third / 2;
        if (start < 0)
            start = 0;
        if (aitrack_segment_in_range(seg, start, third) != 0) {
            r = lcg_next();
            seg = g_num_cops * slice + (int)(((slice / 2) * r) >> 16);
        }
        if (idx == 0)
            copdisp_set_cop_order(cop, 2, 0, 0, 0, (unsigned short)seg, (unsigned short)slice, 1);
        else
            copdisp_set_cop_order(cop, 1, 0, 0, 0, (unsigned short)seg, (unsigned short)slice, (unsigned char)(idx & 1));
    } else {
        int n = idx + 1;

        seg = n * slice + (int)(((slice / 2) * r) >> 16);
        r = lcg_next();
        copdisp_set_cop_order(cop, (unsigned char)(((r * 5) >> 16) != 0), 0, 0, 0, (unsigned short)seg, (unsigned short)slice,
                              (unsigned char)(n & 1));
    }
    saved[0] = o[0];
    *(unsigned short *)(saved + 2) = *(unsigned short *)(o + 2);
    *(unsigned short *)(saved + 4) = *(unsigned short *)(o + 4);
    saved[6] = o[6];
}

/* roadblock timers of the 3 flares: now + rand*0x40 + 0x140; slot state = 2 */
/* 0x407f30 */
void copdisp_randomize_roadblock_timers(unsigned int *slot)
{
    int i;

    for (i = 0; i < 3; i++) {
        unsigned int r = lcg_next();
        slot[i * 0x27 + 0xc] = g_frame_tick + ((r * 0x1e) >> 16) * 0x40 + 0x140;
    }
    *slot = 2;
}

/* picks the best pursuit group for the heli (closest, human, chasing, human members) */
/* 0x407fd0 */
void copdisp_assign_heli_target(void *heli)
{
    int best = 0, i, j, score, d;
    char *target = 0;
    int type, len, index;

    for (i = 0; i < g_661a64; i++) {
        Car *car = g_car_ptrs_racers[i];
        char *g = (char *)car->cop_group;

        if (g != NULL) {
            d = aitrack_segment_delta(I32((char *)heli, 0xf8), I32(PC(g, 0x10), 0xf8));
            if (d < 1)
                d = -d;
            score = 2000 - d;
            if ((car->flags & 4) != 0)
                score = 0x898 - d;
            if (I32(g, 0) == 1)
                score += 1000;
            for (j = 0; j < I32(g, 0x3c); j++) {
                if ((U8(PC(g, 0x40 + j * 4), 0x1f8) & 4) != 0)
                    score += 200;
            }
            if (best < score) {
                best = score;
                target = g;
            }
        }
    }
    index = I32((char *)heli, 0x1e8);
    if (best < 1) {
        len = 0;
        type = 3;
        target = 0;
    } else {
        if (I32((char *)heli, 0x330) != 0)
            airadio_announce_suspect_location(PCAR(target, 0x10));
        len = 100;
        type = 5;
    }
    copdisp_set_heli_order(index, (unsigned char)type, target, 0, (unsigned short)len, 0);
    /* original quirk: the order is immediately overwritten with type 3 */
    copdisp_set_heli_order(I32((char *)heli, 0x1e8), 3, 0, 0, 0, 0);
}

/* re-issues the type 5 order of the helis that follow cop's group and are in state 3 */
/* 0x408150 */
void copdisp_refresh_heli_orders(Car *cop)
{
    int i;

    for (i = 0; i < g_copter_count; i++) {
        char *o = (char *)HELI_ORDER((((char * *)&g_heli_cars))[i]);

        if (PP(o, 8) == CAR_GROUP(cop) && *o == 5 && I32((((char * *)&g_heli_cars))[i], 0x288) == 3)
            copdisp_set_heli_order(i, 5, CAR_GROUP(cop), 0, 100, 0);
    }
}

/* heli 0: if its order is not type 5 yet, announce and send it to the group */
/* 0x4081d0 */
void copdisp_send_first_heli(void *group)
{
    int go = 0;
    char *h = (((char * *)&g_heli_cars))[0];

    if (0 < g_copter_count && HELI_ORDER(h) != 0 && *HELI_ORDER(h) != 5)
        go = 1;
    if (go) {
        if (I32(h, 0x330) != 0)
            airadio_announce_suspect_location(PCAR(group, 0x10));
        copdisp_set_heli_order(0, 5, group, 0, 100, 0);
    }
}

/* the cops and helis that work for cop's group get their orders restored / recomputed */
/* 0x408260 */
void copdisp_reassign_group_units(Car *cop)
{
    void *g = CAR_GROUP(cop);
    int i;

    if (g != 0) {
        for (i = 0; i < g_num_cops; i++) {
            Car *c = g_car_ptrs_cops[i];
            char *o = (char *)c->cop_slot;

            if (PP(o, 0xc) == g) {
                char t = *o;

                if (t == 3 || t == 5) {
                    copdisp_restore_cop_order(c);
                } else if (t == 4) {
                    if (*(unsigned int **)PSLOT_DATA(o + 8) != NULL)
                        copdisp_randomize_roadblock_timers(*(unsigned int **)PSLOT_DATA(o + 8));
                    copdisp_restore_cop_order(c);
                } else if (t == 7) {
                    copdisp_clear_order_latch(c);
                }
            }
        }
        for (i = 0; i < g_copter_count; i++) {
            char *o = (char *)HELI_ORDER((((char * *)&g_heli_cars))[i]);

            if (PP(o, 8) == g && *o == 5)
                copdisp_assign_heli_target((((char * *)&g_heli_cars))[i]);
        }
    }
}

/* order type 3 -> back to the default order */
/* 0x408350 */
void copdisp_restore_if_order3(Car *cop)
{
    if (*CAR_ORDER(cop) == 3)
        copdisp_restore_cop_order(cop);
}

/* patrol orders for every cop, order type 1 for the helis */
/* 0x408380 */
void copdisp_init_unit_orders(void)
{
    int i;

    for (i = 0; i < g_num_cops; i++) {
        copdisp_assign_patrol_order(g_car_ptrs_cops[i]);
        copdisp_restore_cop_order(g_car_ptrs_cops[i]);
    }
    for (i = 0; i < g_copter_count; i++)
        copdisp_set_heli_order(0, 1, 0, 0x32, 1, 0);   /* original: always heli 0 */
}

/* builds the event bit tables, clears the roadblock slots, initialises the unit orders */
/* 0x408400 */
void copdisp_level_init(void)
{
    int i;

    for (i = 0; i < 0x1e; i++)
        (&g_event_bit)[i] = 1 << (i & 0x1f);
    for (i = 0; i < 0xb; i++)
        (&g_heli_event_bit)[i] = 1 << (i & 0x1f);
    for (i = 0; i < 0x13; i++)
        (&g_racer_event_bit)[i] = 1 << (i & 0x1f);
    memset((((unsigned char *)&g_owners)), 0, 0x840); DATA_CLEARED(&g_owners, 0x840);
    copdisp_init_unit_orders();
}

/* returns a free roadblock slot (state set to 1), or recycles a finished one; NULL if none */
/* 0x4084b0 */
unsigned int *copdisp_alloc_roadblock_slot(void)
{
    unsigned int *found = NULL;
    int i, j;

    for (i = 0; i < 4; i++) {
        unsigned int *s = (unsigned int *)((((unsigned char *)&g_owners)) + i * 0x210);

        if (s[0] == 0) {
            found = s;
            s[2] = 0;
            s[0] = 1;
            break;
        }
    }
    if (found == NULL) {
        for (i = 0; i < 4; i++) {
            unsigned int *s = (unsigned int *)((((unsigned char *)&g_owners)) + i * 0x210);

            if (s[0] == 2) {
                for (j = 0; j < (int)s[0x80]; j++)
                    U8(PC(s, 0x204 + j * 4), 4) = 0;
                s[0x80] = 0;
                s[2] = 0;
                s[0] = 1;
                return s;
            }
        }
    }
    return found;
}

/* best idle cop (order type 0..2, no group, not human) to join a group or roadblock slot */
/* 0x4085c0 */
Car *copdisp_pick_free_cop(void *group, void *slot)
{
    Car *best = NULL;
    int best_score = 0;
    int i;

    if (group != 0) {
        for (i = 0; i < g_num_cops; i++) {
            Car *c = g_car_ptrs_cops[i];
            int score = 0, d;
            char t = *(char *)c->cop_slot;
            int idle = (t == 0 || t == 1 || t == 2);

            if (c->cop_group == NULL && idle && (c->flags & 4) == 0) {
                if (slot == 0) {
                    int a = aitrack_lookahead_segment(PCAR(group, 0x10), 8.0, 0, 0x3c);

                    d = aitrack_segment_delta(a, c->track_pos.node);
                    if (d < 0)
                        score = 200;
                } else {
                    d = aitrack_segment_delta(I32((char *)slot, 4), c->track_pos.node);
                }
                if (d < 1)
                    d = -d;
                if (999 < d)
                    d = 1000;
                score += 1000 - d;
                if ((c->cop_flags & 0x100) != 0)
                    score += 0x28;
            }
            if (best_score < score) {
                best_score = score;
                best = c;
            }
        }
    }
    return best;
}

/* places 3 flares and up to 3 props 3/5/7 (1/2/3) nodes ahead of the roadblock segment */
/* 0x408730 */
void copdisp_setup_roadblock_flares(void *slot)
{
    int i;

    for (i = 0; i < 3; i++) {
        int dir = (g_reverse_dir == 0) ? -1 : 1;
        int node = wrap_node(I32((char *)slot, 4), dir * (i * 2 + 3));
        CC_F32 float t;
        CC_F32 float right[3], pos[3];
        TrackNode *n;

        t = (float)((double)i * g_k_flare_a * g_k_flare_b + g_k_flare_c);
        n = &g_track_nodes[node];
        t = (float)n->right_lanes * n->right_lane_width * t;
        pos[0] = n->pos[0];
        pos[1] = n->pos[1];
        pos[2] = n->pos[2];
        right[0] = n->right[0];
        right[1] = n->right[1];
        right[2] = n->right[2];
        right[0] = right[0] * t;
        right[1] = right[1] * t;
        right[2] = right[2] * t;
        pos[0] = pos[0] + right[0];
        pos[1] = pos[1] + right[1];
        pos[2] = pos[2] + right[2];
        flare_init((unsigned int *)((char *)slot + 0x2c + i * 0x9c), pos[0], pos[1], pos[2], node);
    }
    I32((char *)slot, 0x200) = 0;
    for (i = 0; i < 3; i++) {
        void *prop = prop_find_free_slot();

        PP(slot, 0x204 + i * 4) = prop;
        if (prop != NULL) {
            int dir = (g_reverse_dir == 0) ? -1 : 1;
            int node = wrap_node(I32((char *)slot, 4), dir * (i + 1));
            float p[3];
            TrackNode *n;
            CC_F32 float t;

            p[1] = 0;
            p[2] = 0;
            t = (float)((double)i * g_k_prop_a * g_k_flare_b + g_k_prop_c);
            n = &g_track_nodes[node];
            t = (float)n->right_lanes * n->right_lane_width * t;
            p[0] = t;
            prop_place_on_track_node(prop, node, p);
            I32((char *)slot, 0x200) = I32((char *)slot, 0x200) + 1;
        }
    }
}

/* one cop starts a roadblock alone; returns whether a slot was available */
/* 0x408bb0 */
int copdisp_start_single_roadblock(Car *cop)
{
    unsigned int *a = copdisp_alloc_roadblock_slot();

    if (a == NULL) {
        copdisp_restore_cop_order(cop);
    } else {
        a[1] = CAR_NODE(cop);
        PCAR(a, 0xc + a[2] * 4) = cop;
        a[2] = a[2] + 1;
        copdisp_set_cop_order(cop, 4, a, 0, 0, (unsigned short)a[1], 9, 0);
        copdisp_setup_roadblock_flares(a);
    }
    return a != NULL;
}

/* random chance to start a roadblock with the cop and a second free cop */
/* 0x408c40 */
int copdisp_try_start_roadblock_pair(Car *cop)
{
    int started = 0;
    int chance = (g_lap_mode == 1) ? 4 : 2;
    unsigned int r = lcg_next();
    unsigned int *a;

    if ((r * chance) >> 16 == 0 && (a = copdisp_alloc_roadblock_slot()) != NULL) {
        int delta = (((U8((char *)cop, 0x5a9) & 2) == 0) == g_reverse_dir) ? -3 : 3;
        void *group;
        Car *second;

        a[1] = wrap_node(CAR_NODE(cop), delta);
        PCAR(a, 0xc + a[2] * 4) = cop;
        a[2] = a[2] + 1;
        group = PP(CAR_ORDER(cop), 0xc);
        copdisp_set_cop_order(cop, 4, a, group, 0, (unsigned short)a[1], 2, 0);
        second = copdisp_pick_free_cop(group, a);
        if (second != 0) {
            copdisp_set_cop_order(second, 4, a, group, 0, (unsigned short)a[1], 2, 0);
            PCAR(a, 0xc + a[2] * 4) = second;
            a[2] = a[2] + 1;
        }
        copdisp_setup_roadblock_flares(a);
        started = 1;
    }
    return started;
}

/* sends cop to the segment half way between it and the group's leader, ahead of the leader */
/* 0x408f00 */
void copdisp_order_cop_ahead_of(Car *cop, void *group)
{
    if (cop != 0 && group != 0 && PCAR(group, 0x10) != 0) {
        Car *leader = PCAR(group, 0x10);
        int d = aitrack_segment_delta(CAR_NODE(cop), CAR_NODE(leader));
        int half = d / 2;
        int delta = (g_reverse_dir == ((U8((char *)leader, 0x5a9) & 2) == 0)) ? -half : half;
        unsigned short seg;

        if (delta < 0) {
            if (delta + CAR_NODE(leader) < 0)
                seg = (unsigned short)(delta + CAR_NODE(leader) + g_track_node_count);
            else
                seg = (unsigned short)(delta + CAR_NODE(leader));
        } else {
            if (delta + CAR_NODE(leader) < g_track_node_count)
                seg = (unsigned short)(delta + CAR_NODE(leader));
            else
                seg = (unsigned short)(delta + CAR_NODE(leader) - g_track_node_count);
        }
        copdisp_set_cop_order(cop, 3, 0, group, 0, seg, 0x14, 0);
    }
}

/* every 0x3c0 ticks a pursuing cop or an idle cop plays random radio chatter */
/* 0x409170 */
void copdisp_random_radio_chatter(void)
{
    int played = 0;
    int i;
    Car *idle[8];
    int n;

    if (DAT_005bf2b4 + 0x3c0 < g_frame_tick) {
        unsigned int r = rand_step() % 6;

        if (r < 4) {
            for (i = 0; i < g_661a64; i++) {
                int *g = (int *)g_car_ptrs_racers[i]->cop_group;

                if (g[0] == 1 && g[0] <= g[0xf]) {
                    airadio_play_random_chatter(PCAR(g, 0x40));
                    played = 1;
                    break;
                }
            }
            if (played != 0)
                return;
        }
        n = 0;
        for (i = 0; i < g_num_cops; i++) {
            if ((g_car_ptrs_cops[i]->flags & 4) == 0 && g_car_ptrs_cops[i]->cop_group == NULL)
                idle[n++] = g_car_ptrs_cops[i];
        }
        if (n != 0) {
            unsigned int k = rand_step() % (unsigned int)n;

            airadio_play_random_chatter(idle[k]);
        }
    }
}

/* once-per-order latch of a heli */
/* 0x4092a0 */
int copdisp_latch_heli_order(void *heli)
{
    if (U8(HELI_ORDER(heli), 1) == 0) {
        U8(HELI_ORDER(heli), 1) = 1;
        return 1;
    }
    return 0;
}

/* dispatches an event to the heli's radio; returns 0 when masked */
/* 0x409300 */
int copdisp_send_heli_event(void *heli, int event, Car *target)
{
    Car *cop;

    if (((&g_heli_event_bit)[event] & U32((char *)heli, 0x28c)) != 0)
        return 0;
    if (target != 0) {
        switch (event) {
        case 4:
            airadio_player_event_4(heli, target);
            break;
        case 5:
            airadio_player_event_5(heli, target);
            if (CAR_GROUP(target) != 0) {
                if (I32(CAR_GROUP(target), 0x3c) != 0)
                    return 1;
                for (;;) {
                    cop = copdisp_pick_free_cop(CAR_GROUP(target), 0);
                    copdisp_order_cop_ahead_of(cop, CAR_GROUP(target));
                    if (g_lap_mode != 1)
                        break;
                    if (cop == 0)
                        return 1;
                }
            }
            break;
        case 6:
            airadio_player_event_6(heli, target);
            copdisp_assign_heli_target(heli);
            return 1;
        case 7:
            airadio_player_event_7(heli, target);
            return 1;
        case 8:
            airadio_player_event_8(heli, target);
            return 1;
        case 9:
            airadio_player_event_9(heli, target);
            return 1;
        case 10:
            airadio_player_event_10(heli, target);
            return 1;
        default:
            return 1;
        }
        return 1;
    }
    switch (event) {
    case 0:
        airadio_player_event_0(heli);
        return 1;
    case 1:
        airadio_player_event_1();
        return 1;
    case 2:
        airadio_player_event_2(heli);
        return 1;
    case 3:
        airadio_player_event_3(heli);
    }
    return 1;
}

/* racer-side event: speech, and set/clear of the event bit in heli+0x290 */
/* 0x4094d0 */
int copdisp_send_racer_event(void *heli, int event, Car *target)
{
    if (((&g_racer_event_bit)[event] & U32((char *)heli, 0x290)) == 0) {
        airadio_play_racer_event_speech(heli, target, event);
        switch (event) {
        case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
        case 0xb: case 0xc: case 0xd: case 0xe: case 0xf: case 0x10: case 0x11:
            U32((char *)heli, 0x290) = U32((char *)heli, 0x290) | (&g_racer_event_bit)[event];
            break;
        default:
            U32((char *)heli, 0x290) = U32((char *)heli, 0x290) & ~(&g_racer_event_bit)[event];
        }
        return 1;
    }
    return 0;
}

/* once-per-order latch of a cop */
/* 0x409550 */
int copdisp_latch_cop_order(Car *cop)
{
    if (U8(CAR_ORDER(cop), 1) == 0) {
        U8(CAR_ORDER(cop), 1) = 1;
        return 1;
    }
    return 0;
}

/* cop event dispatcher: raises the event bit on `other`, updates orders/roadblocks, radio calls */
/* 0x409600 */
int copdisp_cop_event(Car *cop, int event, Car *other)
{
    int iVar3;
    Car *free_cop;
    void *grp;
    unsigned char type;
    unsigned short len, seg;

    if (((&g_event_bit)[event] & CAR_STATUS(other)) != 0)
        return 0;
    CAR_STATUS(other) |= (&g_event_bit)[event];
    switch (event) {
    case 0:
        airadio_cop_event_0(cop);
        copdisp_set_cop_order(other, 6, 0, 0, 0, (unsigned short)CAR_NODE(other), 6, 1);
        return 1;
    case 1:
        airadio_cop_event_1(cop);
        return 1;
    default:
        airadio_cop_event_default(cop, other);
        return 1;
    case 3:
        airadio_cop_event_3(cop, other);
        copdisp_refresh_heli_orders(other);
    case 8:
        CAR_STATUS(other) &= ~(&g_event_bit)[event];
        return 1;
    case 4:
        airadio_cop_event_4(cop);
        CAR_STATUS(other) &= ~DAT_005cbcbc;
        return 1;
    case 5:
        airadio_cop_event_5(cop);
        CAR_STATUS(other) &= ~DAT_005cbcbc;
        copdisp_refresh_heli_orders(other);
        return 1;
    case 6:
        airadio_cop_event_6(cop);
        CAR_STATUS(other) &= ~DAT_005cbcbc;
        copdisp_refresh_heli_orders(other);
        return 1;
    case 7:
        if ((cop->cop_flags & 0x10) != 0)
            airadio_cop_event_7(cop);
        copdisp_restore_if_order3(cop);
        copdisp_clear_order_latch(cop);
        if ((cop->target->flags & 1) != 0 && cop->target->race_state == 3)
            copdisp_reassign_group_units(cop);
        cop->status_events = 0;
        return 1;
    case 9:
        airadio_cop_event_9(cop);
        cop->status_events = 0;
        return 1;
    case 10:
        airadio_cop_event_10(cop);
        cop->status_events = 0;
        if ((cop->flags & 4) == 0) {
            if (g_lap_mode != 1)
                return 1;
            if (g_flag_661a84 == 0)
                return 1;
            copdisp_set_cop_order(g_car_ptrs_cop_racers[0], 8, 0, 0, cop, 0, 0, 0);
            return 1;
        }
        break;
    case 0xb:
    case 0xc:
        airadio_cop_event_0xb(cop);
        copdisp_reassign_group_units(cop);
        CAR_STATUS(other) = 0;
        return 1;
    case 0xd:
        copdisp_restore_if_order3(cop);
        copdisp_clear_order_latch(cop);
        cop->status_events = 0;
        return 1;
    case 0xe:
        airadio_cop_event_0xe(cop);
        return 1;
    case 0xf:
        airadio_cop_event_0xf(cop);
        return 1;
    case 0x10: {
        int level;

        if (DAT_0087f39c_at(cop->cop_index) < 6)
            level = 0;
        else if (DAT_0087f39c_at(cop->cop_index) < 8)
            level = 1;
        else
            level = 2;
        if (g_reverse_dir != 0)
            level = 2 - level;
        airadio_cop_event_0x10(cop, level);
        CAR_STATUS(other) &= ~DAT_005cbca0;
        cop->status_events = cop->status_events & ~DAT_005cbca4;
        return 1;
    }
    case 0x11:
        airadio_cop_event_0x11(cop);
        copdisp_restore_cop_order(cop);
        cop->status_events = cop->status_events & ~DAT_005cbc9c;
        return 1;
    case 0x13:
        airadio_cop_event_0x13(cop);
        return 1;
    case 0x14:
        airadio_cop_event_0x14(cop);
    case 0x12:
        copdisp_restore_cop_order(cop);
        cop->status_events = 0;
        return 1;
    case 0x15:
        copdisp_restore_cop_order(other);
        CAR_STATUS(other) &= ~(&g_event_bit)[event];
        return 1;
    case 0x16:
        copdisp_set_cop_order(cop, 5, 0, PP(CAR_ORDER(other), 0xc), 0,
                              (unsigned short)cop->track_pos.node, 4, 0);
        CAR_STATUS(other) &= ~(&g_event_bit)[event];
        return 1;
    case 0x17:
        if (g_lap_mode == 1)
            copdisp_begin_first_pursuit();
        CAR_STATUS(other) &= ~(&g_event_bit)[event];
        return 1;
    case 0x18:
        airadio_cop_event_0x18(cop);
        copdisp_send_first_heli(cop->cop_group);
        do {
            free_cop = copdisp_pick_free_cop(cop->cop_group, 0);
            copdisp_order_cop_ahead_of(free_cop, cop->cop_group);
            if (g_lap_mode != 1)
                break;
        } while (free_cop != 0);
        CAR_STATUS(other) &= ~DAT_005cbcc8;
        CAR_STATUS(other) &= ~DAT_005cbccc;
        return 1;
    case 0x19:
        copdisp_set_cop_order(other, 7, 0, 0, cop, 0, 0, 0);
        airadio_cop_event_0x19(cop, other);
        CAR_STATUS(other) &= ~(&g_event_bit)[event];
        return 1;
    case 0x1a:
        copdisp_order_cop_ahead_of(cop, CAR_GROUP(other));
        CAR_STATUS(other) &= ~(&g_event_bit)[event];
        return 1;
    case 0x1b: {
        int chance = (g_lap_mode == 1) ? 6 : 3;
        unsigned int r = lcg_next();

        if ((r * chance) >> 16 == 0) {
            int delta;

            airadio_cop_event_0x1b(1, cop);
            delta = (((cop->ai_flags & 0x200) == 0) == g_reverse_dir) ? -10 : 10;
            seg = (unsigned short)wrap_node(cop->track_pos.node, delta);
            copdisp_set_cop_order(cop, 5, 0, PP(cop->cop_slot, 0xc), 0, seg, 4, 0);
        } else {
            airadio_cop_event_0x1b(0, cop);
        }
        cop->status_events = cop->status_events & ~DAT_005cbc9c;
        return 1;
    }
    case 0x1c:
        if (cop->cop_slot == NULL || *(char *)cop->cop_slot != 3) {
            if (cop->cop_slot != NULL && *(char *)cop->cop_slot == 7) {
                iVar3 = copdisp_start_single_roadblock(cop);
                airadio_cop_event_0x1c(iVar3 != 0, cop);
            }
        } else {
            iVar3 = copdisp_try_start_roadblock_pair(cop);
            airadio_cop_event_0x1c(iVar3 != 0, cop);
        }
        cop->status_events = cop->status_events & ~DAT_005cbca8;
        return 1;
    case 0x1d:
        if ((cop->cop_flags & 0x800) == 0) {
            len = 10;
            seg = (unsigned short)cop->track_pos.node;
            type = 2;
            grp = 0;
        } else {
            seg = (unsigned short)cop->track_pos.node;
            len = 4;
            type = 5;
            grp = PP(CAR_ORDER(other), 0xc);
        }
        copdisp_set_cop_order(cop, type, 0, grp, 0, seg, len, 0);
    }
    return 1;
}
