/* seg009: AI race / pursuit state (airace_*): per-car AI state machine, lane scoring, target speed.
   Most data is accessed by raw offsets into Car (the game never exposed names for these fields):
   0x5a8..0x5ab ai_flags bytes, 0x688 state, 0x68c previous state, 0x804 target speed, 0x818 lateral,
   0x820 speed, 0x824 |speed|, 0x81c speed scale, 0x5b4 cop group, 0x5c4 lane. */
#include "nfs4.h"
#include <math.h>

#define PI(c, o)  (*(int *)((char *)(c) + (o)))
#define PF(c, o)  (*(float *)((char *)(c) + (o)))
#define PB(c, o)  (*(unsigned char *)((char *)(c) + (o)))
#define PS(c, o)  (*(short *)((char *)(c) + (o)))
/* pointer fields read by raw offset (layout slots, symbols/ptr64/slots.tsv; spec R09b): PP of a car, by PSLOT(Car);
   PCAR of a pursuit group (the table 0x5cb588 of the data block), through the mirror */
#define PP(c, o)  (*(char **)PSLOT(Car, c, o))
#define PCAR(c, o) (*(Car **)PSLOT_DATA((char *)(c) + (o)))

/* globals (unnamed in nfs4_globals.h) */
#define g_tbl_5cc590     ((char *)&DAT_005cc590)
#define PROF(c)          (*(int *)(PP(c, 0x218) + 0x6c))   /* car->setup->ai_profile */
#define AIP_8C(c)        (*(int *)((char *)&DAT_005abc8c + PROF(c) * 0x20))
#define AIP_90(c)        (*(int *)((char *)&DAT_005abc90 + PROF(c) * 0x20))

typedef int    (*fn_i_ii)(int, int);
typedef int    (*fn_i_pp)(void *, void *);
/* the callees return float; the original (and the i686 build until spec R09c) calls them as double (both come back
   in ST0 there), but on x86-64 the return places differ and the double read 0 (R09b T11) */
typedef float  (*fn_d_ii)(int, int);
typedef float  (*fn_f_v)(void);
/* callees whose real register/ST0 conventions differ from the generated prototypes: call them the way
   the original does (the extra EDX argument is a flag that the callees ignore) */
#define call_return_one(a, b)         ((fn_i_pp)aitrack_return_one)((a), (b))
#define call_speed_file_lane(s, f)    ((fn_i_ii)aitrack_get_speed_file_lane)((s), (f))
#define call_speed_file_lateral(s, f) ((fn_d_ii)aitrack_get_speed_file_lateral)((s), (f))
#define call_speed_file_speed(s, f)   ((fn_d_ii)aitrack_get_speed_file_speed)((s), (f))
#define call_identity_stub()          ((fn_f_v)aitrack_identity_stub)()
#define call_track_special()          ((fn_f_v)aitrack_track_special_stub)()

/* flip the sign bit of the float at +0x804 (byte 0x807) */
#define FLIP_TARGET_SIGN(c)   (PB(c, 0x807) ^= 0x80)

/* 0x410260 */
void airace_noop(void)
{
}

/* 0x410270 */
void airace_reset_state(void)
{
    memclear((void *)&DAT_005ccb48, 0x4c); DATA_CLEARED(&DAT_005ccb48, 0x4c);   /* g_behind_list, g_ahead_list: pointers */
}

/* set ai_flags byte 0x5aa bit0 (cleared first, then set; again for class 0 cars and car id 0x2a) */
/* 0x410290 */
void airace_init_car_flags(Car *car)
{
    int idx, cls;

    PB(car, 0x5aa) &= 0xfe;
    PB(car, 0x5aa) |= 1;
    idx = cardb_id_to_index(car->setup->car_id);
    cls = cardb_get_class(idx);
    if (cls == 0)
        PB(car, 0x5aa) |= 1;
    if (car->setup->car_id == 0x2a)
        PB(car, 0x5aa) |= 1;
}

/* non-cop car with an active cop group: if a group member is within 13 segments, group state = 2 */
/* 0x4102f0 */
void airace_arm_pursuit_if_near(Car *car)
{
    int *grp = (int *)PP(car, 0x5b4);
    int i, d;

    if (grp != 0 && grp[0] != 0 && (PB(car, 0x1f8) & 0x20) == 0) {
        for (i = 0; i < grp[0xf]; i++) {
            if (aitrack_segment_delta(PI(car, 0xf8), PI(PCAR(grp, 0x40 + i * 4), 0xf8)) > 0)
                d = aitrack_segment_delta(PI(car, 0xf8), PI(PCAR(grp, 0x40 + i * 4), 0xf8));
            else
                d = -aitrack_segment_delta(PI(car, 0xf8), PI(PCAR(grp, 0x40 + i * 4), 0xf8));
            if (d < 0xd) {
                grp[0] = 2;
                grp[2] = g_frame_tick + 0x140;
                return;
            }
        }
    }
}

/* 0x4103e0 */
void airace_set_pursuit_state_2(Car *car)
{
    int *grp = (int *)PP(car, 0x5b4);

    if (grp != 0) {
        grp[0] = 2;
        grp[2] = g_frame_tick + 0x280;
    }
}

/* 0x410420 */
void airace_stop_if_flagged(Car *car)
{
    if ((PB(car, 0x5a9) & 1) != 0)
        PI(car, 0x804) = 0;
}

/* target speed 0 on the outermost lanes or when flagged, else 11.0; sign flips with direction */
/* 0x410450 */
void airace_set_creep_speed_by_lane(Car *car)
{
    TrackNode *tn = &g_track_nodes[PI(car, 0xf8)];

    if (6 - tn->left_lanes == PI(car, 0x5c4) || tn->right_lanes + 7 == PI(car, 0x5c4) ||
        (PB(car, 0x5a9) & 1) != 0)
        PI(car, 0x804) = 0;
    else
        PI(car, 0x804) = 0x41300000;
    if (g_reverse_dir != 0)
        FLIP_TARGET_SIGN(car);
    if (PI(car, 0x554) != 0)
        FLIP_TARGET_SIGN(car);
}

/* +150 to one of the three lane counters depending on the lane position */
/* 0x410510 */
void airace_bias_lane_counters(Car *car)
{
    TrackNode *tn = &g_track_nodes[PI(car, 0xf8)];

    if (6 - tn->left_lanes == PI(car, 0x5c4) || tn->right_lanes + 7 == PI(car, 0x5c4)) {
        (&g_score_edge)[1] += 0x96;
    } else {
        if (PI(car, 0x5c4) < 7) {
            (&g_score_edge)[0] += 0x96;
            return;
        }
        (&g_score_edge)[2] += 0x96;
    }
}

/* creep speed 11.0 if both car edges (lateral +- half width) are inside the road and not near the track end */
/* 0x4105a0 */
void airace_set_creep_speed_if_inside_road(Car *car)
{
    int node = PI(car, 0xf8);
    int near_end;
    CC_F32 float edge_l, edge_r, lo, hi;
    int a, b;
    TrackNode *tn;

    if (g_reverse_dir != 0)
        near_end = node < g_track_node_count - 0x14;
    else
        near_end = node > 0x14;
    edge_l = PF(car, 0x818) - PF(car, 0x90);
    edge_r = PF(car, 0x818) + PF(car, 0x90);
    tn = &g_track_nodes[node];
    lo = -((float)tn->left_lanes * tn->left_lane_width);
    a = cc_fistp(edge_l * DAT_005917b0);
    if ((double)a >= lo) {
        tn = &g_track_nodes[node];
        hi = (float)tn->right_lanes * tn->right_lane_width;
        a = cc_fistp(edge_l * DAT_005917b0);
        if ((double)a <= hi) {
            tn = &g_track_nodes[node];
            lo = -((float)tn->left_lanes * tn->left_lane_width);
            b = cc_fistp(edge_r * DAT_005917b0);
            if ((double)b >= lo) {
                tn = &g_track_nodes[node];
                hi = (float)tn->right_lanes * tn->right_lane_width;
                b = cc_fistp(edge_r * DAT_005917b0);
                if ((double)b <= hi && near_end == 0) {
                    PI(car, 0x804) = 0x41300000;
                    goto done;
                }
            }
        }
    }
    PI(car, 0x804) = 0;
done:
    if (g_reverse_dir != 0)
        FLIP_TARGET_SIGN(car);
}

/* speed factor from the AI profile level, game mode and a tick-based wobble */
/* 0x4107b0 */
float airace_get_difficulty_speed_factor(Car *car)
{
    CC_F32 float f = 1.0f;
    unsigned int lvl, ph;
    int p;

    if (g_d651c == 2) {
        lvl = aidrv_get_profile_level_clamped(car);
        if (lvl == 0)
            f = f * DAT_005917b4;
        else if (lvl > 1)
            f = f * DAT_005917b8;
    } else {
        lvl = aidrv_get_profile_level_clamped(car);
        if (lvl == 0)
            f = f * DAT_005917bc;
        else if (lvl > 1)
            f = f * DAT_005917c0;
        else
            f = f * DAT_005917b4;
    }
    ph = (unsigned int)(g_frame_tick >> 7) & 3;
    if (AIP_8C(car) == 0) {
        if (ph == 1)
            f = f * DAT_005917c8;
        if (ph == 3)
            f = f * DAT_005917d0;
    }
    p = AIP_90(car);
    if (p == 0)
        f = f * DAT_005917d0;
    else if (p == 1)
        f = f * DAT_005917d8;
    return f;
}

/* grip-like scale from table 0x5bfce0[surface * 3 + index]; (v + 1) * k when +0x4dc is set */
/* 0x4108e0 */
float airace_get_surface_speed_scale(Car *car)
{
    CC_F32 float v = 1.0f;

    v = v * (*(float *)((char *)&DAT_005bfce0 + PI(car, 0xe0) * 4 + PI(car, 0x1d8) * 0xc));
    if (PI(car, 0x4dc) != 0)
        v = (1.0f + v) * DAT_005917e0;
    return v;
}

/* rubber-band speed multiplier (1.0 + bonus) from the rank/progress gap to the race leader */
/* 0x410950 */
float airace_get_rubberband_factor(Car *car)
{
    float *tbl = (float *)((char *)&DAT_005ac580 + g_mode_d18 * 0x10);
    int ranked = standing_get_ranked_count();
    CC_F32 float res, t, w, local;
    int lead_prog, n;

    if ((*(char * *)&g_leader) == 0 || g_racers_active == 0 || ranked < 2)
        return 1.0f;
    if (PI(car, 0x2a4) < 1 || PI(car, 0x2a4) > ranked)
        return 1.0f;
    t = (float)(PI((*(char * *)&g_leader), 0x2a4) - PI(car, 0x2a4)) * DAT_005917e4;
    if (t < DAT_005917e8)
        t = DAT_005917e8;
    else if (t > 1.0f)
        t = 1.0f;
    w = 1.0f - fabs(t);
    lead_prog = PI((*(char * *)&g_leader), 0xf4);
    if (PI(car, 0xf4) > lead_prog) {
        local = tbl[0];
        n = (int)(tbl[1] * DAT_005917f0);
        if (lead_prog + n > PI(car, 0xf4))
            local = 0.0f;
        else
            local = local * w;
    } else {
        local = tbl[2];
        n = (int)(tbl[3] * DAT_005917f0);
        if (lead_prog - n < PI(car, 0xf4))
            local = 0.0f;
        else
            local = local * w;
    }
    if (PI((*(char * *)&g_leader), 0x2a4) == 1)
        local = local * DAT_005917f8;
    if (g_conntype > 1) {
        if (local > DAT_005917fc)
            local = DAT_005917fc;
    }
    res = 1.0f + local;
    return res;
}

/* target speed = 20.1 (sign flips with direction and flag bit 0x200) */
/* 0x410b10 */
void airace_set_default_target_speed(Car *car)
{
    int rev = g_reverse_dir;

    PI(car, 0x804) = 0x41a0ee49;
    if (rev != 0)
        FLIP_TARGET_SIGN(car);
    if ((PB(car, 0x5a9) & 2) != 0)
        FLIP_TARGET_SIGN(car);
}

/* target speed = track speed limit of the car's segment, then adapt to the car ahead */
/* 0x410b70 */
void airace_set_target_speed_to_limit(Car *car)
{
    int rev;
    double lim = aitrack_get_speed_limit(PI(car, 0xf8));

    rev = g_reverse_dir;
    PF(car, 0x804) = (float)lim;
    if (rev != 0)
        FLIP_TARGET_SIGN(car);
    if ((PB(car, 0x5a9) & 2) != 0)
        FLIP_TARGET_SIGN(car);
    aitraf_match_car_ahead_speed(car);
}

/* random behavior choice 0..3 (10/40/40/10 percent) when mode 3 and 7c4ca0 == 1, else 0 */
/* 0x410be0 */
int airace_roll_behavior_choice(void)
{
    int res = 0;
    unsigned int pct;
    unsigned int prod;

    if (g_trackmode == 3 && g_lap_mode == 1) {
        prod = g_lcg_state * g_rand_mult;
        g_rand_prod = prod;
        g_lcg_state = prod & 0xffff;
        pct = (((prod & 0xffff00) >> 8) * 100) >> 16;
        if (pct < 10) {
            res = 0;
        } else {
            if (pct < 0x32)
                return 1;
            if (pct < 0x5a)
                return 2;
            res = 3;
        }
    }
    return res;
}

/* decide whether the AI should leave its current state, from the nearby cops (collected lists) */
/* 0x410cd0 */
int airace_should_change_state(Car *car)
{
    int res = 0;
    int sa = 0, sb = 0;     /* sb: score of the behind list, sa: score of the ahead list */
    int i, thr;
    char *c;

    if (g_trackmode == 3) {
        if (g_ahead_count != 0) {
            for (i = 0; i < 3; i++) {
                (&g_score_speed_opp)[i] = (&g_score_speed_opp)[i] * 3;
                (&g_lane_pen_b)[i] = (&g_lane_pen_b)[i] * 3;
                (&g_lane_pen_c)[i] = (&g_lane_pen_c)[i] * 3;
                (&g_score_hazard)[i] = (&g_score_hazard)[i] * 3;
                (&g_score_speed_same)[i] = (&g_score_speed_same)[i] * 3;
            }
        }
        if (g_lap_mode == 1 && PI(car, 0x698) != 0 && g_frame_tick > PI(car, 0x6a0)) {
            for (i = 0; i < g_behind_count; i++) {
                c = (&g_behind_list)[i];
                if ((PB(c, 0x6c4) & 0x80) == 0) {
                    if ((PB(c, 0x6c5) & 1) == 0)
                        sb += 10;
                    else
                        sb += 0x1e;
                } else {
                    sb += 1;
                }
            }
            for (i = 0; i < g_ahead_count; i++) {
                c = (&g_ahead_list)[i];
                if ((PB(c, 0x6c4) & 0x80) == 0) {
                    if ((PB(c, 0x6c5) & 4) == 0) {
                        if ((PB(c, 0x6c5) & 8) == 0) {
                            if ((PB(c, 0x6c5) & 1) == 0)
                                sa += 10;
                            else
                                sa += 0x14;
                        } else {
                            sa += 0x10;
                        }
                    } else {
                        sa += 100;
                    }
                } else {
                    sa += 1;
                }
            }
            if ((PB(car, 0x5a9) & 2) != 0)
                sa += 0xf;
            if (PI(car, 0x688) == 3)
                sa += 0x2d;
            if ((PB(car, 0x5a8) & 0x20) != 0)
                sb = sb * 2;
            else
                sa = sa * 2;
            if (g_cop_dist_min < 0x1a)
                sa = sa / 4;
            switch (AIP_90(car)) {
            case 0: thr = 0x1e; break;
            case 1: thr = 0x23; break;
            default: thr = 0x28; break;
            case 3: thr = 0x2d; break;
            case 4: thr = 0x32; break;
            case 5: thr = 0x37; break;
            }
            if ((PB(car, 0x5a9) & 2) == 0)
                sa = sa - sb;
            else
                sa = sb - sa;
            if (sa > thr)
                res = 1;
        }
    }
    return res;
}

/* collect cops near the car: fills the behind/ahead lists, tracks the nearest distance, sets +0x698 */
/* 0x410f90 */
void airace_collect_nearby_cops(Car *car)
{
    int node = PI(car, 0xf8);
    int i, d, neg, lim;
    char *cop;

    PB(car, 0x5a8) &= 0xdf;
    g_behind_count = 0;
    g_ahead_count = 0;
    g_cop_dist_min = 10000;
    for (i = 0; i < g_num_cops; i++) {
        cop = (char *)g_car_ptrs_cops[i];
        if (*(Car **)PSLOT(Car, cop, 0x5b0) == car)
            PB(car, 0x5a8) |= 0x20;
        if (PB(cop, 4) == 0)
            continue;
        d = aitrack_segment_delta(PI(cop, 0xf8), node);
        neg = d < 0;
        if (d <= 0)
            d = -d;
        if (d < g_cop_dist_min)
            g_cop_dist_min = d;
        if ((PB(cop, 0x1f8) & 2) != 0) {
            lim = 0x20;
            if (g_opt_dir != 0)
                lim = lim / 2;
            if (g_opt_mir != 0 && PI(cop, 0x5f4) == 0)
                lim = lim / 2;
            if ((PB(cop, 0x6c4) & 0x10) != 0)
                lim = 0x20;
            if (d < lim && call_return_one(car, cop) != 0) {
                if (neg)
                    (&g_behind_list)[g_behind_count++] = cop;
                else
                    (&g_ahead_list)[g_ahead_count++] = cop;
            }
        }
    }
    PI(car, 0x698) = 4 - (g_cop_dist_min - 0xf) / 10;
    if (PI(car, 0x698) < 0)
        PI(car, 0x698) = 0;
    else if (PI(car, 0x698) > 4)
        PI(car, 0x698) = 4;
}

/* if the lateral offset to the speed-file line exceeds 5, scale the target speed down (min 13.4).
   The final clamp compares the float bits as a signed int (reproduced). */
/* 0x411190 */
void airace_slow_for_lateral_offset(Car *car)
{
    double lat = call_speed_file_lateral(PI(car, 0xf8), (PB(car, 0x5aa) & 1) ? 1 : 0);
    CC_F32 float dev;

    dev = (float)cc_fistp(PF(car, 0x818) - lat);
    dev = fabs(dev);
    if (*(int *)&dev > 0x40a00000) {
        PF(car, 0x804) = (1.0f - dev * DAT_00591800) * PF(car, 0x804);
        if (PI(car, 0x804) < 0x4156930c)
            PI(car, 0x804) = 0x4156930c;
    }
}

/* target speed from the speed file, capped by the car's top speed, times difficulty/rubber-band/surface scales */
/* 0x411230 */
void airace_compute_target_speed(Car *car)
{
    int node = PI(car, 0xf8);
    CC_F32 float k, cap, diff, rub, special, surf, hi, scale;

    k = call_identity_stub();
    if (g_d651c == 2)
        k = k * DAT_00591804;
    if ((PB(car, 0x5a9) & 2) == 0) {
        PF(car, 0x804) = (float)call_speed_file_speed(node, (PB(car, 0x5aa) & 1) ? 1 : 0);
        if (PF(car, 0x804) > DAT_00591808 && 1.0 < PF(car, 0x6b0)) {
            PF(car, 0x804) = (PF(car, 0x804) + DAT_00591810) * PF(car, 0x6b0) + DAT_00591808;
        }
    } else {
        PF(car, 0x804) = g_cop_cmp_speed;
    }
    cap = *(float *)(PP(car, 0x474) + 0x180) * k;
    if (PF(car, 0x804) > cap)
        PF(car, 0x804) = cap;
    if (g_d651c == 2)
        PF(car, 0x804) = PF(car, 0x804) * DAT_00591804;
    diff = airace_get_difficulty_speed_factor(car);
    rub = airace_get_rubberband_factor(car);
    special = call_track_special();
    PF(car, 0x81c) = diff * rub * k * special;
    if (g_d651c == 2) {
        PF(car, 0x81c) = PF(car, 0x81c) * DAT_00591804;
        hi = DAT_00591818;
    } else {
        hi = 1.0f;
    }
    if (PF(car, 0x81c) > hi)
        PF(car, 0x81c) = hi;
    if (((*(int *)&g_flags_d30) & 0x10) != 0)
        PI(car, 0x81c) = 0x3f800000;
    surf = airace_get_surface_speed_scale(car);
    scale = PF(car, 0x81c) * surf;       /* a local: the original reloads the rounded float from memory */
    PF(car, 0x81c) = scale;
    PF(car, 0x804) = scale * PF(car, 0x804);
    if (g_reverse_dir != 0)
        FLIP_TARGET_SIGN(car);
    if ((PB(car, 0x5a9) & 2) != 0)
        FLIP_TARGET_SIGN(car);
}

/* follow / brake behind the car ahead in our lane (DAT_005cce30 = lane_car_ahead[1]) */
/* 0x411470 */
void airace_match_speed_of_car_ahead(Car *car)
{
    char *o = (&g_aicar_lane_car_ahead)[1];
    int n, lim, dist, m;
    CC_F32 float dspd, base, t, w, tmp;

    if (o == 0)
        return;
    if ((PB(o, 0x1f8) & 0x20) != 0)
        return;
    if (PI(car, 0x690) != 0 && car->target != 0 && (char *)car->target == o)
        return;
    if ((PF(car, 0x820) < 0.0f) != (PF(o, 0x820) < 0.0f))
        return;
    n = (int)((PF(car, 0x98) + PF(o, 0x98)) * DAT_00591820);
    lim = n > 1 ? n : 1;
    dist = (&g_aicar_lane_dist_ahead)[1];
    if (lim > dist)
        return;
    dspd = PF(car, 0x824) - PF(o, 0x824);
    m = (int)((PF(car, 0x98) + PF(o, 0x98) + DAT_00591828) * DAT_00591820);
    if (dist <= m) {
        if ((PB(o, 0x1f8) & 2) != 0) {
            PF(car, 0x804) = PF(o, 0x820) * DAT_0059182c;
            return;
        }
        if (AIP_90(car) < 5) {
            if (AIP_90(car) >= 3)
                PF(car, 0x804) = PF(o, 0x820);
            else
                PF(car, 0x804) = PF(o, 0x820) * DAT_0059182c;
            return;
        }
    }
    if (!(0.0f < dspd))
        return;
    base = 20.0f;
    t = (float)((double)(&g_aicar_lane_dist_ahead)[1] * DAT_00591830);
    switch ((unsigned int)AIP_90(car)) {
    case 0: base = 32.0f; break;
    case 1: base = 24.0f; break;
    case 2: base = 20.0f; break;
    case 3:
    case 4:
    case 5: base = 12.0f; break;
    }
    base = base + dspd;
    if (t > base)
        return;
    w = 1.0f - t / base;
    if (AIP_8C(car) == 1)
        w = w * DAT_00591838;
    if (AIP_8C(car) == 0)
        w = w * DAT_00591840;
    tmp = dspd * w;
    if (0.0f < PF(car, 0x804)) {
        PF(car, 0x804) = PF(car, 0x804) - tmp;
        return;
    }
    PF(car, 0x804) = PF(car, 0x804) + tmp;
}

/* add 15 to a lane's penalty when a car is close behind it (skipped on hazardous road / low profiles).
   The original leaves leftovers in EAX (not a real return value). */
/* 0x411720 */
void airace_penalize_lanes_behind_cars(Car *car)
{
    int saved;
    int i, d, thr;
    char *o;

    if (aitrack_road_ahead_hazardous(car) != 0)
        return;
    if (AIP_90(car) <= 2)
        return;
    if (aitrack_check_progress_threshold(car, 0) != 0)
        return;
    saved = g_661a64;   /* the original reloads and stores it back unchanged at the end */
    for (i = 0; i < 3; i++) {
        o = (&g_aicar_lane_car_behind)[i];
        if (o == 0)
            continue;
        if ((&g_lane_behind_flag)[i] == 0)
            continue;
        if (g_opt_d10 == 2 && (PB(o, 0x1f8) & 4) == 0)
            continue;
        if (g_opt_d10 == 1 && (PB(o, 0x1f8) & 4) == 0 && saved / 2 > PI(car, 0x2a4))
            return;
        if (g_opt_d10 == 0 && saved / 2 > PI(car, 0x2a4))
            return;
        d = -(&g_aicar_lane_dist_behind)[i];
        if (d >= 0xd)
            continue;
        thr = (int)((PF(o, 0x98) + PF(car, 0x98) + DAT_00591844) * DAT_00591848);
        if (d > thr)
            (&g_lane_pen_f10)[i] += 0xf;
    }
}

/* 0x411890 */
Car *airace_clear_lane_counters(Car *a)
{
    (&g_score_edge)[1] = 0;
    (&g_score_edge)[2] = 0;
    (&g_score_edge)[0] = 0;
    return a;
}

/* flag +0x5a9 bit7 (follow the racing line) when all lane scores are zero and the speed-file lane is the target lane */
/* 0x4118c0 */
void airace_check_follow_speedfile_lane(Car *car)
{
    int node = PI(car, 0xf8);
    int d1 = g_aicar_target_lane - PI(car, 0x5c4) + 1;
    int sum = 0;
    int lane;
    CC_F32 float fl;

    PB(car, 0x5a9) &= 0x7f;
    sum += (&g_score_speed_opp)[0] + (&g_score_speed_opp)[1] + (&g_score_speed_opp)[2];
    sum += (&g_lane_pen_b)[0] + (&g_lane_pen_b)[1] + (&g_lane_pen_b)[2];
    sum += (&g_lane_pen_c)[0] + (&g_lane_pen_c)[1] + (&g_lane_pen_c)[2];
    sum += (&g_score_hazard)[0] + (&g_score_hazard)[1] + (&g_score_hazard)[2];
    sum += (&g_score_speed_same)[0] + (&g_score_speed_same)[1] + (&g_score_speed_same)[2];
    if (g_opt_d10 != 0 && aitrack_check_progress_threshold(car, 0) == 0 &&
        (PB(car, 0x5a9) & 2) == 0 && sum == 0) {
        fl = (float)call_speed_file_lateral(node, (PB(car, 0x5aa) & 1) ? 1 : 0);
        lane = aitrack_lane_from_lateral(node, fl);
        if (lane != g_aicar_target_lane)
            return;
        if (fl > PF(car, 0x818) || d1 == 2) {
            if (fl < PF(car, 0x818))
                return;
            if (d1 == 0)
                return;
        }
        PB(car, 0x5a9) |= 0x80;
    }
}

/* zero the lane counters whose blocked flag is set */
/* 0x411ac0 */
Car *airace_clear_blocked_lane_counters(Car *a)
{
    if (g_blk_left != 0 && (&g_score_edge)[0] != 0)
        (&g_score_edge)[0] = 0;
    if (g_blk_mid != 0 && (&g_score_edge)[1] != 0)
        (&g_score_edge)[1] = 0;
    if (g_blk_right != 0 && (&g_score_edge)[2] != 0)
        (&g_score_edge)[2] = 0;
    return a;
}

/* look 4 segments ahead (wrapping) at the speed-file lane and bias the left/middle/right blocked counters */
/* 0x411b30 */
void airace_scan_segments_ahead(Car *car)
{
    int seg, lane, w;
    int nf;

    if ((PB(car, 0x5a9) & 2) != 0 || PI(car, 0xf4) <= 0)
        return;
    nf = (PB(car, 0x5a9) & 2) == 0;
    if ((nf ^ g_reverse_dir) == 0) {
        seg = -4 + PI(car, 0xf8);
        if (seg < 0)
            seg = seg + g_track_node_count;
    } else {
        seg = 4 + PI(car, 0xf8);
        if (seg >= g_track_node_count)
            seg = seg - g_track_node_count;
    }
    lane = call_speed_file_lane(seg, (PB(car, 0x5aa) & 1) ? 1 : 0);
    if (lane == 0)
        return;
    if ((PB(car, 0x1f8) & 4) != 0 && (PB(car, 0x1f9) & 2) == 0) {
        /* clamp the lane into the segment's valid lanes (loops forever for lane < 7, as in the original) */
        while (7 - g_track_nodes[seg].left_lanes > lane || g_track_nodes[seg].right_lanes + 6 < lane) {
            lane--;
            if (lane < 7)
                lane++;
        }
        w = 2;
    } else {
        w = 10;
        if (aidrv_get_profile_level_clamped(car) == 0)
            w = 6;
        else if (AIP_90(car) > 2)
            w = 0xc;
    }
    if (lane < PI(car, 0x5c4)) {
        g_blk_left += w;
    } else {
        if (PI(car, 0x5c4) == lane) {
            g_blk_mid += w;
            return;
        }
        if (PI(car, 0x5c4) < lane)
            g_blk_right += w;
    }
}

/* lane scores from the cars ahead/behind each lane */
/* 0x411e20 */
Car *airace_score_lanes_cars_ahead(Car *a)
{
    int i, v, thr;
    char *ahead, *behind;

    for (i = 0; i < 3; i++) {
        ahead = (&g_aicar_lane_car_ahead)[i];
        behind = (&g_aicar_lane_car_behind)[i];
        if (i != 1 && behind != 0) {
            thr = (int)((PF(a, 0x98) + PF(behind, 0x98) + DAT_00591850) * DAT_00591858);
            if (!(-(&g_aicar_lane_dist_behind)[i] > thr)) {
                (&g_lane_pen_b)[i] += -0x12;
                continue;
            }
        }
        if (ahead == 0) {
            (&g_lane_pen_eec)[i] += 5;
        } else {
            v = -6;
            if ((&g_aicar_lane_dist_ahead)[i] < 3)
                v -= 6;
            if ((((short *)&g_lane_ahead_flag))[i] == 0)
                v = v / 2;
            (&g_lane_pen_b)[i] += v;
        }
    }
    return a;
}

/* set +0x5a9 bit6 when our pursuit target is one of the cars ahead (0..5 segments) */
/* 0x411f30 */
void airace_flag_target_car_ahead(Car *car)
{
    int i;

    if (AIP_90(car) > 2 && PI(car, 0x690) > 0 && PI(car, 0x834) == 0 && car->target != 0 &&
        g_mode_d14 == 0) {
        for (i = 0; i < 3; i++) {
            if ((&g_aicar_lane_car_ahead)[i] == (char *)car->target && (&g_aicar_lane_dist_ahead)[i] >= 0 &&
                (&g_aicar_lane_dist_ahead)[i] < 6) {
                PB(car, 0x5a9) |= 0x40;
                return;
            }
        }
    }
}

/* lane penalties by closing speed on the car ahead (only low profiles) */
/* 0x411fe0 */
void airace_penalize_lanes_closing_speed(Car *car)
{
    int lim, i, dist;
    CC_F32 float spd, d1, d2;

    if (aitrack_road_ahead_hazardous(car) != 0)
        return;
    if (aitrack_check_progress_threshold(car, 0) != 0)
        return;
    if (AIP_90(car) > 2)
        return;
    lim = cc_fistp(PF(car, 0x824) * DAT_00591860);
    for (i = 0; i < 3; i++) {
        if ((&g_aicar_lane_car_ahead)[i] == 0)
            continue;
        spd = PF((&g_aicar_lane_car_ahead)[i], 0x820);
        dist = (&g_aicar_lane_dist_ahead)[i];
        d1 = PF(car, 0x820) - spd;
        d2 = PF(car, 0x804) - spd;
        if (0.0f < d1)
            (&g_lane_pen_ee0)[i] += cc_fistp(d1 * DAT_00591868);
        if (0.0f < d2)
            (&g_lane_pen_ee0)[i] += cc_fistp(d2 * DAT_00591870);
        if (dist < lim) {
            if (0.0f < d1)
                (&g_lane_pen_ee0)[i] += cc_fistp(d1 * DAT_00591878);
            if (0.0f < d2)
                (&g_lane_pen_ee0)[i] += cc_fistp(d2 * DAT_00591868);
        }
    }
}

/* waypoint (+0x5ec) = segment of a slower lane car ahead, when this car is slow */
/* 0x412150 */
void airace_pick_waypoint_slow_car_ahead(Car *car)
{
    int i;

    PI(car, 0x5ec) = 0;
    if (PF(car, 0x824) < DAT_00591880 && aitrack_check_progress_threshold(car, 0) == 0) {
        for (i = 0; i < 3; i++) {
            if ((&g_aicar_lane_car_ahead)[i] != 0 && PF((&g_aicar_lane_car_ahead)[i], 0x820) < DAT_00591888 &&
                (&g_aicar_lane_dist_ahead)[i] > 0 && (&g_aicar_lane_dist_ahead)[i] < 6)
                PI(car, 0x5ec) = PI((&g_aicar_lane_car_ahead)[i], 0xf8);
        }
    }
}

/* 0x412210 */
int airace_has_proximity_flags(Car *car)
{
    if ((PB(car, 0x69c) & 1) == 0 && (PB(car, 0x69c) & 2) == 0)
        return 0;
    return 1;
}

/* +0x69c bit0 = any cop within range of this car */
/* 0x412240 */
void airace_update_cop_nearby_flag(Car *car)
{
    int i;

    PB(car, 0x69c) &= 0xfe;
    for (i = 0; i < g_num_cops; i++) {
        if (aitrack_cars_within_range(car, g_car_ptrs_cops[i]) != 0) {
            PB(car, 0x69c) |= 1;
            return;
        }
    }
}

/* track the best progress; no progress for 0x280 ticks while slow -> respawn the car */
/* 0x4122a0 */
void airace_check_stuck_and_reset(Car *car)
{
    if (g_trackmode != 3 || g_lap_mode != 1) {
        if (PI(car, 0xf4) > PI(car, 0x6b8) || *(int *)(PP(car, 0x5b4) + 0x3c) != 0 ||
            PF(car, 0x824) >= DAT_00591890 || g_frame_start + 0x280 >= g_frame_tick) {
            if (PI(car, 0xf4) > PI(car, 0x6b8)) {
                PI(car, 0x6b8) = PI(car, 0xf4);
                PI(car, 0x6b4) = g_frame_tick;
            }
        } else if (PI(car, 0x6b4) + 0x280 < g_frame_tick) {
            PI(car, 0x6b4) = g_frame_tick;
            carupd_respawn_car_offset(car, 1);
        }
    }
}

/* per-car AI state machine; state at +0x688 (1..7), previous state at +0x68c */
/* 0x4123a0 */
void airace_update_car(unsigned int *carp)
{
    Car *car = (Car *)carp;
    int r;

    if (aitrack_update_spawn_state(carp) == 0)
        return;
    PB(car, 0x5a9) &= 0xbf;
    PI(car, 0x5ec) = 0;
    airace_update_cop_nearby_flag(car);
    aitrack_clear_flag_when_aligned(car);
    switch (PI(car, 0x688)) {
    case 1:
        goto case1;
    case 2:
        airace_check_stuck_and_reset(car);
        aitrack_begin_lane_scan(car);
        airace_set_default_target_speed(car);
        aitrack_penalize_lanes_hazards(car);
        aitrack_penalize_lanes_obstacles(car);
        aitrack_adjust_lanes_for_speed_diff(car);
        aitrack_penalize_adjacent_close_cars(car);
        aitrack_choose_lane_and_offset(car);
        if (PF(car, 0x824) > DAT_005918a8)
            return;
        if (aitrack_segment_is_clear(PI(car, 0xf8)) == 0)
            return;
        if ((PB(car, 0x5a9) & 2) == 0)
            PB(car, 0x5a9) |= 2;
        else
            PB(car, 0x5a9) &= 0xfd;
        PB(car, 0x5a9) |= 0x10;
        g_rand_prod = g_lcg_state * g_rand_mult;
        g_lcg_state = g_rand_prod & 0xffff;
        PI(car, 0x6a0) = g_frame_tick + 0x280 + ((((g_rand_prod & 0xffff00) >> 8) * 0x140) >> 16);
        PI(car, 0x688) = PI(car, 0x68c);
        return;
    case 3:
        aitrack_begin_lane_scan(car);
        airace_check_stuck_and_reset(car);
        airace_collect_nearby_cops(car);
        airace_set_target_speed_to_limit(car);
        aitrack_evaluate_lanes(car);
        aitrack_choose_lane_and_offset(car);
        if (copbeh_group_state_is_2(car) != 0) {
            PI(car, 0x688) = 5;
            *(int *)(PP(car, 0x5b4) + 0x34) = g_frame_tick + 0x140;
        }
        if (((PB(car, 0x1f8) & 1) != 0 && PI(car, 0x2ac) == 3) ||
            ((PB(car, 0x1f8) & 1) != 0 && PI(car, 0x2ac) == 4))
            PI(car, 0x688) = 4;
        if (airace_has_proximity_flags(car) != 0)
            PI(car, 0x688) = 1;
        if (airace_should_change_state(car) == 0)
            return;
        PI(car, 0x68c) = PI(car, 0x688);
        PI(car, 0x688) = 2;
        return;
    case 4:
        airace_set_creep_speed_if_inside_road(car);
        aitrack_begin_lane_scan(car);
        aitrack_choose_lane_and_offset(car);
        PI(car, 0x6b4) = g_frame_tick;
        return;
    case 5:
        aitrack_update_car_lane_indices(car);
        airace_set_creep_speed_by_lane(car);
        airace_bias_lane_counters(car);
        aitrack_choose_lane_and_offset(car);
        if (PS(car, 0x1a4) == 0 && PF(car, 0x80) > DAT_005918b0 &&
            (PF(car, 0x824) < DAT_005918b8 || g_frame_tick > *(int *)(PP(car, 0x5b4) + 0x34))) {
            int *e = (int *)(g_tbl_5cc590 + PI(car, 0x1e8) * 0x18);

            r = *e + 1;
            if (r > 5)
                r = 5;
            *e = r;
            PI(car, 0x688) = 6;
        }
        PI(car, 0x6b4) = g_frame_tick;
        return;
    case 6:
        PI(car, 0x804) = 0;
        aitrack_try_activate_car(car);
        if (PS(car, 0x1a4) == 0 && PI(car, 0x80) > 0x3f666666)
            PB(car, 5) = 1;
        if (copbeh_group_state_is_2(car) == 0 || *(int *)(PP(car, 0x5b4) + 0x3c) == 0) {
            PI(car, 0x688) = 1;
            PB(car, 0x5a9) &= 0xfe;
            PB(car, 5) = 0;
        }
        /* falls into case 7 */
    case 7:
        PI(car, 0x6b4) = g_frame_tick;
        return;
    }
    /* default (state 0 or out of range): pick a new state */
    PF(car, 0x6b0) = (*(float *)(PP(car, 0x474) + 0x180) + DAT_00591898) * DAT_005918a0;
    r = airace_roll_behavior_choice();
    if (r == 1) {
        PI(car, 0x688) = 3;
        return;
    }
    if (r == 2) {
        PI(car, 0x68c) = 3;
        PI(car, 0x688) = 2;
        return;
    }
    if (r == 3) {
        PI(car, 0x68c) = 1;
        PI(car, 0x688) = 2;
        return;
    }
    PI(car, 0x688) = 1;
case1:
    if (aidrv_maybe_slow_for_player(car) != 0)
        return;
    aitrack_begin_lane_scan(car);
    airace_check_stuck_and_reset(car);
    if (PI(car, 0x834) == 0) {
        airace_collect_nearby_cops(car);
        aidrv_update_signal_to_blockers(car);
        airace_compute_target_speed(car);
        airace_stop_if_flagged(car);
        airace_match_speed_of_car_ahead(car);
        airace_penalize_lanes_closing_speed(car);
        airace_flag_target_car_ahead(car);
        airace_score_lanes_cars_ahead(car);
        airace_scan_segments_ahead(car);
        airace_penalize_lanes_behind_cars(car);
        if ((PB(car, 0x5a9) & 0x80) == 0) {
            aitrack_evaluate_lanes(car);
            airace_clear_blocked_lane_counters(car);
            if (PI(car, 0x698) != 0)
                airace_clear_lane_counters(car);
        } else {
            airace_slow_for_lateral_offset(car);
            aitrack_penalize_lanes_hazards(car);
            aitrack_penalize_lanes_obstacles(car);
            aitrack_adjust_lanes_for_speed_diff(car);
            aitrack_penalize_adjacent_close_cars(car);
            aitrack_penalize_lanes_moving_objects(car);
        }
        airace_pick_waypoint_slow_car_ahead(car);
        if (airace_should_change_state(car) != 0) {
            PI(car, 0x68c) = PI(car, 0x688);
            PI(car, 0x688) = 2;
        }
        aitrack_choose_lane_and_offset(car);
        airace_check_follow_speedfile_lane(car);
    } else {
        aitrack_choose_lane_and_offset(car);
    }
    if (copbeh_group_state_is_2(car) != 0) {
        PI(car, 0x688) = 5;
        *(int *)(PP(car, 0x5b4) + 0x34) = g_frame_tick + 0x140;
        if ((PB(car, 0x5a9) & 1) != 0)
            *(int *)(PP(car, 0x5b4) + 0x34) += 0x280;
    }
    if (((PB(car, 0x1f8) & 1) != 0 && PI(car, 0x2ac) == 3) ||
        ((PB(car, 0x1f8) & 1) != 0 && PI(car, 0x2ac) == 4))
        PI(car, 0x688) = 4;
}
