/* seg016: race sound logic (racesnd_*): zone ambient loops, per-track ambient one-shots, engine/
   doppler/pan helpers, opponent and world object sounds. All behavior is reproduced from the asm. */
#include "nfs4.h"
#include <math.h>

/* ---- unnamed globals ---- */

#define CINT(c, off) (*(int *)((char *)(c) + (off)))
#define CFLT(c, off) (*(float *)((char *)(c) + (off)))
#define CSHT(c, off) (*(short *)((char *)(c) + (off)))
#define CPTR(c, off) (*(char **)PSLOT(Car, c, off))           /* pointer slot of a car (ptr64, spec R09b) */
/* the per-player sound block (0x5ced9c + player * 0xc4): +0xbc car, the listener velocity, the world sound table */
#define PL_CAR(pl)  (*(char **)PSLOT_DATA((char *)NFS4_BLK(DAT_005cee58) + (pl) * 0xc4))
#define LIS_VEL     (*(float **)&DAT_005ae5e0)
#define WSND_CFG    (*(char **)&DAT_005cefc0)

/* rolls the per-race random sound state */
/* 0x4217c0 */
unsigned int racesnd_roll_random_state(void)
{
    unsigned int r = rand_step();
    DAT_005cebb8s = r % (*(unsigned int *)&g_lap_count);
    (*(unsigned int *)&DAT_005cebbc_i) = 0;
    return r / (*(unsigned int *)&g_lap_count);
}

/* silences the two zone ambient loop voices */
/* 0x4217f0 */
void racesnd_silence_ambient_loops(void)
{
    if ((&rs_ann_b)[0] != 0)
        snd_set_volume((&DAT_005ceca0)[0], 0);
    if (g_conntype == 1 && (&rs_ann_b)[1] != 0)
        snd_set_volume((&DAT_005ceca0)[1], 0);
}

/* plays a random crowd/event sample if the point (x,y,z) is near the listener car(s) */
/* 0x421830 */
void racesnd_play_event_at_point(float x, float y, float z)
{
    float view[24];
    float pos[3];
    CC_F32 float dist;
    int idist = 0;
    unsigned int r_side, r_pick, r_pct;
    unsigned int vol;
    int pan;
    Car *car;

    r_side = rand_step() & 1;
    r_pick = rand_step() % 3;
    r_pct = rand_step() % 100;
    if (g_conntype == 1) {
        car = DAT_00661d0c;
        dist = cc_sqrt((car->pos[2] - z) * (car->pos[2] - z) + (car->pos[0] - x) * (car->pos[0] - x));
        idist = cc_fistp(dist);
        pan = 0xc000;
        vol = (unsigned int)((int)(g_sfx_volume * 0x3f01) >> 14);
        if (idist < 900) {
            if ((int)r_pct <= 0x32) {
                racesnd_play_sfx(pb_engine_bank, r_pick + 0x42, pan, vol, 0x40);
            } else {
                vol = (rand_step() & 0x1f) * (g_sfx_volume * 0x7f) + 0x20;
                vol >>= 14;
                racesnd_play_sfx(pb_engine_bank, r_side + 0x40, pan, vol, 0x40);
            }
        } else if (idist < 0x4b0) {
            racesnd_play_sfx(pb_engine_bank, r_pick + 0x42, pan, vol, 0x40);
        }
    }
    camera_copy_view_cache(0, (unsigned int *)view);
    car = DAT_00661d08p;
    dist = cc_sqrt((car->pos[2] - z) * (car->pos[2] - z) + (car->pos[0] - x) * (car->pos[0] - x));
    idist = cc_fistp(dist);
    if (g_conntype == 1) {
        pan = 0x3fff;
    } else {
        pos[0] = x; pos[1] = y; pos[2] = z;
        pan = racesnd_calc_pan_to_point(view, pos);
    }
    vol = (unsigned int)((int)(g_sfx_volume * 0x3f01) >> 14);
    if (idist < 900) {
        if ((int)r_pct <= 0x32) {
            racesnd_play_sfx(pb_engine_bank, r_pick + 0x42, pan, vol, 0x40);
        } else {
            vol = (rand_step() & 0x1f) * (g_sfx_volume * 0x7f) + 0x20;
            vol >>= 14;
            racesnd_play_sfx(pb_engine_bank, r_side + 0x40, pan, vol, 0x40);
        }
    } else if (idist < 0x4b0) {
        racesnd_play_sfx(pb_engine_bank, rand_step() % 3 + 0x42, pan, vol, 0x40);
    }
}

/* picks the delayed sample (6/7, +10 when the source is on the left) and arms the countdown */
/* 0x421a50 */
void racesnd_schedule_delayed_event(float x, float z)
{
    CC_F32 float dist;
    int idist;
    Car *car;

    if (DAT_005ae5cc == -1) {
        car = g_car_ptrs_setup_racers[g_local_slot];
        dist = cc_sqrt((car->pos[2] - z) * (car->pos[2] - z) + (car->pos[0] - x) * (car->pos[0] - x));
        idist = cc_fistp(dist);
        if (idist > 0x2ee)
            DAT_005ced20 = 6;
        else
            DAT_005ced20 = 7;
        if (car->pos[2] > z)
            DAT_005ced20 += 10;
        DAT_005ae5cc = idist >> 1;
    }
}

/* plays the delayed sample with a random pan on the left or right */
/* 0x421af0 */
void racesnd_play_delayed_event(void)
{
    int r, pan;

    if (g_opt_dir != 0) {
        r = rand_step() & 0x7fff;
        if (DAT_005ced20 > 7) {
            pan = r + 0x4000;
            DAT_005ced20 = DAT_005ced20 - 10;
        } else {
            pan = r - 0x4000;
            if (pan <= 0)
                pan = -pan;
        }
        racesnd_play_sfx(DAT_005cf0c8, DAT_005ced20, pan, (g_sfx_volume * 0x69) >> 7, 0x40);
    }
}

/* counts the delayed event down and fires it at 0 */
/* 0x421b80 */
void racesnd_tick_delayed_event(void)
{
    if (DAT_005ae5cc > 0) {
        DAT_005ae5cc--;
    } else if (DAT_005ae5cc == 0) {
        racesnd_play_delayed_event();
        DAT_005ae5cc = -1;
    }
}

/* sfx 0xf with a split-screen pan by player side */
/* 0x421bb0 */
void racesnd_play_sfx_0xf_panned(int side)
{
    int pan;

    if (g_conntype == 1)
        pan = (side != 0) ? 0xc000 : 0x3fff;
    else
        pan = 0;
    racesnd_play_sfx(pb_engine_bank, 0xf, pan, (g_sfx_volume * 0x7f) >> 7, 0x40);
}

/* sets a voice slot with pitch scaled by the doppler factor (16.16); the original leaves a stray
   value in EAX that no caller uses */
/* 0x421c10 */
void racesnd_set_voice_scaled(unsigned int slot, int sample, int pitch, int doppler, int volume, int pan, int player)
{
    int p;
    unsigned int r;

    if (pc_paused == 0) {
        if (g_conntype == 1) {
            if (player == 0) {
                p = 0x3fff;
            } else {
                p = 0xc000;
                slot += 0xe;
            }
        } else {
            p = pan;
        }
        if (g_track == 10 && sample == 4) {
            r = rand_step();
            if (r % 100 > 0x32)
                return;
        }
        racesnd_set_voice_slot(slot, sample, (pitch * doppler) / 0x10000, volume, p);
    }
}

/* plays a sample of bank 0xc8 (id < 0: random 0..3 with random volume) */
/* 0x421cc0 */
void racesnd_play_random_sfx_c8(unsigned int side, unsigned int id)
{
    int split = 0;
    int pan = 0;
    int vol;

    if (g_conntype == 1) {
        split = 1;
        pan = (side != 0) ? 0xc000 : 0x3fff;
    }
    if ((int)id < 0) {
        id = rand_step() & 3;
        vol = rand_step() % 0x1e + 0x5a;
    } else {
        vol = 0x77;
    }
    if (!split)
        pan = rand_step() % 0xffff;
    racesnd_play_sfx(DAT_005cf0c8, id, pan, ((g_sfx_volume * 0x37) * vol) >> 14, 0x40);
}

/* zone table entry: 7 ints {start, fade_in_end, fade_out_start, end, sample, pan, volume}; plays the
   entry that covers the car's section (car+0xf8) with a volume ramp; returns 1 if one matched */
/* 0x421d80 */
int racesnd_eval_section_zone_table(int slot, Car *car, int panofs, int *tbl, int player)
{
    int vol, dir;
    unsigned int pan;
    int t;
    int sec;

    if (tbl == 0)
        return 0;
    for (; tbl[0] > -1; tbl += 7) {
        sec = CINT(car, 0xf8);
        if (sec < tbl[0] || sec > tbl[3])
            continue;
        if (sec < tbl[1])
            vol = tbl[6] * (sec - tbl[0]) / (tbl[1] - tbl[0]);
        else if (sec > tbl[2])
            vol = tbl[6] * (tbl[3] - sec) / (tbl[3] - tbl[2]);
        else
            vol = tbl[6];
        dir = tbl[5];
        if (g_mirror != 0)
            dir = -dir;
        if (g_conntype == 1) {
            pan = (player != 0) ? 0xc000 : 0x3fff;
        } else {
            pan = vol * 0x100 - 0x3f00;
            if (dir < 0) {
                if (sec < tbl[1]) {
                    pan = (vol < 0x3f) ? 0 : 0x10000 - pan;
                    pan = (pan + panofs) & 0xffff;
                } else if (sec > tbl[2]) {
                    pan = (vol < 0x3f) ? 0x8000 : vol * 0x100 + 0x4100;
                    pan = (pan + panofs) & 0xffff;
                } else {
                    pan = 0xc000;
                    pan = (pan + panofs) & 0xffff;
                }
            } else if (dir > 0) {
                if (sec < tbl[1]) {
                    if (vol < 0x3f)
                        pan = 0;
                } else if (sec > tbl[2]) {
                    pan = (vol < 0x3f) ? 0x8000 : 0x8000 - pan;
                } else {
                    pan = 0x3fff;
                }
                pan = (pan + panofs) & 0xffff;
            } else {
                pan = 0;
            }
        }
        if (g_track == 2 && tbl[4] == 9) {
            t = CINT(car, 0x5c4) - 7;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) > 7) t = 0;
            vol = (vol * t) / 6;
            if (vol > 0x7f) vol = 0x7f;
        }
        if (g_track == 2 && tbl[4] == 0x46) {
            t = CINT(car, 0x5c4) - 6;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) > 8) t = 2;
            if (CINT(car, 0x5c4) < 6) t = 0;
            vol = (vol * t) / 2;
            if (vol > 0x7f) vol = 0x7f;
        }
        if (g_track == 1 && (tbl[4] == 0x33 || tbl[4] == 0x34)) {
            t = CINT(car, 0x5c4) - 3;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) < 1) t = 2;
            if (CINT(car, 0x5c4) > 3) t = 0;
            vol = (vol * t) / 2;
            if (vol > 0x7f) vol = 0x7f;
        }
        if (g_track == 1 && tbl[4] == 0x33 && g_lang == 2)
            vol = 0;
        if (g_track == 5 && tbl[4] == 0xc) {
            t = CINT(car, 0x5c4) - 6;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) > 8) t = 2;
            if (CINT(car, 0x5c4) < 6) t = 0;
            vol = (vol * t) / 2;
            if (vol > 0x7f) vol = 0x7f;
        }
        if (g_track == 5 && tbl[4] == 0xb) {
            t = CINT(car, 0x5c4) - 6;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) > 6) t = 0;
            if (CINT(car, 0x5c4) < 4) t = 2;
            vol = (vol * t) / 2;
            if (vol > 0x7f) vol = 0x7f;
        }
        if (g_track == 4 && tbl[4] == 0x33) {
            t = CINT(car, 0x5c4) - 7;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) > 7) t = 0;
            if (CINT(car, 0x5c4) < 5) t = 2;
            vol = (vol * t) / 2;
            if (vol > 0x7f) vol = 0x7f;
        }
        if (g_track == 10 && (tbl[4] == 8 || tbl[4] == 9)) {
            t = CINT(car, 0x5c4) - 7;
            if (t <= 0) t = -t;
            if (CINT(car, 0x5c4) > 9) t = 2;
            if (CINT(car, 0x5c4) < 8) t = 0;
            vol = (vol * t) / 2;
            if (vol > 0x7f) vol = 0x7f;
        }
        racesnd_set_voice_slot(slot, tbl[4], 0x40, vol, pan);
        return 1;
    }
    return 0;
}

/* per-car zone loop state (indexed by car id) */

/* restarts the zone ambient loop of a car on a voice slot (mask: pan jitter & 0x1ff vs % 0xffff) */
static void zone_loop_start(Car *car, int slot, int sample, int split, unsigned int pan, int mask)
{
    int id = CINT(car, 0x1e8);
    unsigned int v;

    if ((&rs_ann_c)[id] != 0) {
        racesnd_stop_voice_slot(slot);
        (&rs_ann_c)[id] = 0;
    }
    DAT_005ced18 = 0;
    (&zl_cnt)[id] = 1;
    (&zl_tgt)[id] = rand_step() & 0x7f;
    if (mask)
        DAT_005ced1c = rand_step() & 0x1ff;
    else
        DAT_005ced1c = rand_step() % 0xffff;
    v = DAT_005ced18;
    if (split != 0)
        v = pan;
    racesnd_set_voice_slot(slot, sample, (&zl_cnt)[id], (&zl_cnt)[id], v);
    (&rs_ann_a)[id] = 1;
}

/* track dependent: arm/disarm the loop of a car by its section range(s) (lo,hi pairs, inclusive) */
static void zone_loop_track(Car *car, int slot, int track, const int *rng, int n, int sample, int split, unsigned int pan, int mask)
{
    int id = CINT(car, 0x1e8);
    int sec = CINT(car, 0xf8);
    int i, in = 0;

    if (g_track != track)
        return;
    for (i = 0; i < n; i++)
        if (!(sec < rng[2 * i] || rng[2 * i + 1] < sec))
            in = 1;
    if (!in) {
        if ((&rs_ann_a)[id] != 0)
            (&rs_ann_a)[id] = 0;
    } else if ((&rs_ann_a)[id] == 0) {
        zone_loop_start(car, slot, sample, split, pan, mask);
    }
}

static int zone_loop_sample(void)
{
    int t = g_track;

    if (t == 0xd || t == 0x11) return 6;
    if (t == 0xe) return 3;
    if (t == 1 || t == 6 || t == 4 || t == 0 || t == 7 || t == 8 || t == 9) return 10;
    return 8;
}

/* per player: weather loop (bank 0xc8 sample 4) and per-track section-range ambient loops */
/* 0x422310 */
void racesnd_update_zone_ambient_loops(Car *car, int panofs, int player)
{
    float pt[3];
    int side, idx, lvl, split, slot, i, sample;
    unsigned int pan = 0;
    int pr;

    pt[0] = CFLT(car, 8);
    pt[1] = CFLT(car, 0xc);
    pt[2] = CFLT(car, 0x10);
    side = bworldsm_node_side_test_obj(pt, CINT(car, 0xf8), &car->track_pos);
    idx = player;
    if (g_conntype != 1)
        idx = 0;
    lvl = (&w_coverage)[idx];
    if (lvl > 100)
        lvl = 100;
    if ((&w_coverage)[idx] == 0 || (&rs_ann_b)[idx] != 0) {
        if ((&w_coverage)[idx] == 0 && (&rs_ann_b)[idx] != 0) {
            snd_fade_volume((&DAT_005ceca0)[idx], 5, -1);
            (&rs_ann_b)[idx] = 0;
        } else if ((&w_coverage)[idx] != 0 && (&rs_ann_b)[idx] != 0) {
            snd_set_volume((&DAT_005ceca0)[idx], (lvl * (g_sfx_volume * 0x37)) / 100 >> 7);
        }
    } else {
        if (g_conntype == 1)
            pr = (idx != 0) ? 0xc000 : 0x3fff;
        else
            pr = 0;
        (&DAT_005ceca0)[idx] = racesnd_play_sfx(DAT_005cf0c8, 4, pr, (lvl * (g_sfx_volume * 0x37)) / 100 >> 7, 0x40);
        (&rs_ann_b)[idx] = 1;
    }
    if (side != 0 || g_alt_flag_f2 == 0)
        snd_set_volume((&DAT_005ceca0)[idx], 0);
    if (g_conntype == 1) {
        split = g_conntype;
        if (player == 0) {
            pan = 0x3fff;
            slot = 0x1a;
        } else {
            pan = 0xc000;
            slot = 0x24;
        }
    } else {
        split = 0;
        slot = 0x1a;
    }
    {
        static const int r18[] = { 0x26c, 0x3a0 };
        static const int r13[] = { 0x28c, 0x3b1 };
        static const int r17[] = { 0x28a, 0x3ca };
        static const int r14[] = { 0x2c6, 0x2e4, 0x34c, 0x35a, 0x3b2, 0x3d8 };
        static const int r1[] = { 0x28a, 0x2f3 };
        static const int r6[] = { 0x78, 0x91, 0x1c7, 500, 0x23a, 0x267, 0x29e, 0x2c1, 0x32a, 0x398 };
        static const int r4[] = { 0x14a, 0x1d1, 0x285, 700 };
        static const int r0[] = { 0xa0, 0x154 };
        static const int r7[] = { 0x28, 0x104, 0x13b, 0x1c2, 0x203, 0x316 };
        static const int r8[] = { 0x50, 0x16d, 0x1a9, 0x230, 0x267, 0x2e9, 0x31b, 0x343 };
        static const int r9[] = { 0x2d, 0x163, 0x18b, 0x24e, 0x26c, 0x2da, 0x302, 0x366 };

        zone_loop_track(car, slot, 0x12, r18, 1, 8, split, pan, 0);
        zone_loop_track(car, slot, 0xd, r13, 1, 6, split, pan, 0);
        zone_loop_track(car, slot, 0x11, r17, 1, 6, split, pan, 1);
        zone_loop_track(car, slot, 0xe, r14, 3, 3, split, pan, 0);
        zone_loop_track(car, slot, 1, r1, 1, 10, split, pan, 0);
        zone_loop_track(car, slot, 6, r6, 5, 10, split, pan, 0);
        zone_loop_track(car, slot, 4, r4, 2, 10, split, pan, 0);
        zone_loop_track(car, slot, 0, r0, 1, 10, split, pan, 0);
        zone_loop_track(car, slot, 7, r7, 3, 10, split, pan, 0);
        zone_loop_track(car, slot, 8, r8, 4, 10, split, pan, 0);
        zone_loop_track(car, slot, 9, r9, 4, 10, split, pan, 0);
    }
    i = CINT(car, 0x1e8);
    sample = zone_loop_sample();
    if ((&rs_ann_a)[i] == 0) {
        if ((&zl_cnt)[i] != 0) {
            (&zl_cnt)[i]--;
            {
                unsigned int v = DAT_005ced18;
                if (split != 0)
                    v = pan;
                racesnd_set_voice_slot(slot, sample, (&zl_cnt)[i], (&zl_cnt)[i], v);
            }
            return;
        }
        if (racesnd_eval_section_zone_table(slot, car, panofs, (&zone_tables)[g_track], player) != 0) {
            (&rs_ann_c)[i] = 1;
            return;
        }
        if ((&rs_ann_c)[i] != 0) {
            racesnd_stop_voice_slot(slot);
            (&rs_ann_c)[i] = 0;
        }
    } else {
        if (side == 0) {
            if ((&zl_cnt)[i] != (&zl_tgt)[i]) {
                if (DAT_005ced18 == DAT_005ced1c) {
                    DAT_005ced1c = rand_step() & 0x1ff;
                } else {
                    if (DAT_005ced18 < DAT_005ced1c)
                        DAT_005ced18++;
                    else
                        DAT_005ced18--;
                    if (DAT_005ced18 < 0)
                        DAT_005ced18 = 0;
                    else if (DAT_005ced18 > 0x1ff)
                        DAT_005ced18 = 0x1ff;
                }
                if ((&zl_cnt)[i] < (&zl_tgt)[i])
                    (&zl_cnt)[i] = (&zl_cnt)[i] + 1;
                else
                    (&zl_cnt)[i] = (&zl_cnt)[i] - 1;
                if (split == 0)
                    pan = DAT_005ced18 << 7;
                racesnd_set_voice_slot(slot, sample, (&zl_cnt)[i], (&zl_cnt)[i], pan);
                return;
            }
            (&zl_tgt)[i] = rand_step() & 0x7f;
            return;
        }
        snd_fade_volume((((unsigned int *)&g_racesnd_voice_slots))[slot * 2], 0x32, 0);
        (&zl_cnt)[i] = 0;
        (&zl_tgt)[i] = 0;
    }
}

/* ---- per-track ambient one-shots (handler table 0x5adcf4 indexed by track id) ---- */

/* per car ambient burst state (stride 0x1c, indexed by car id) */
typedef struct AmbSlot {
    int cnt;                 /* remaining repeats */
    int pan;
    short timer;             /* countdown to the next one-shot */
    short reload;
    unsigned char sample, pitch, vol, pad;
    char rest[12];
} AmbSlot;

#define NODE(c)   CINT(c, 0xf8)
#define LANE(c)   CINT(c, 0x5c4)
#define CARID(c)  CINT(c, 0x1e8)

/* split screen pan of the player (valid only when split is set) */
#define AMB_SPLIT_INIT \
    int split = 0; unsigned int sp = 0; \
    if (g_conntype == 1) { split = 1; sp = (player == 0) ? 0x3fff : 0xc000; }

/* random pan jitter on the side of the track: (rand & 0x3fff) + base, then + pan_base (16-bit) */
static unsigned int amb_pan_jit(int base_fwd, int base_rev, int pan_base)
{
    unsigned int r = rand_step();
    return (unsigned short)(((unsigned short)(r & 0x3fff) + (g_mirror == 0 ? base_fwd : base_rev)) + (short)pan_base);
}
/* fixed pan next to the track: pan_base + 0x3fff / 0xc000 */
static unsigned int amb_pan_fix(int fwd0, int fwd1, int pan_base)
{
    return (unsigned short)((short)pan_base + (g_mirror == 0 ? fwd0 : fwd1));
}

/* 0x423630 */
void racesnd_ambient_track_10(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int r, v, pan;
    unsigned int pitch;
    int sec = NODE(car);

    if (((0xea < sec && sec < 0x1e6) || (0x243 < sec && sec < 0x353)) && rand_step() % 8000 > 0x1e78) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        r = rand_step();
        racesnd_play_sfx(pc_bank_ambient, r % 3 + 0xb, pan, v % 100 + 0x1c, pitch);
    }
    sec = NODE(car);
    if (0x41 < sec && sec < 0x55 && rand_step() % 5000 > 0x137e) {
        pan = sp;
        if (!split)
            pan = amb_pan_fix(0x3fff, 0xc000, pan_base);
        racesnd_play_sfx(pc_bank_ambient, 10, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if (0x3a7 < sec && sec < 0x3ac && 10 < LANE(car) && rand_step() % 5000 > 0x1374) {
        if (!split)
            sp = amb_pan_fix(0x3fff, 0xc000, pan_base);
        r = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (r & 1) + 0x10, sp, 0x7f, 0x40);
    }
}

/* 0x423830 */
void racesnd_ambient_track_11(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, pan, pitch;
    int sec = NODE(car);

    if ((sec == 0xa6 || sec == 0xa7) && CINT(car, 0x1d8) == 10 && CSHT(car, 0x140) != 0) {
        pan = 0;
        if (split)
            pan = sp;
        racesnd_play_sfx(pc_bank_ambient, 3, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if (0x408 < sec && sec < 0x44d && rand_step() % 4000 > 0xf96) {
        pan = sp;
        if (!split)
            pan = amb_pan_jit(0xc000, 0x2000, pan_base);
        pitch = (rand_step() & 0x1f) + 0x40;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0xb, pan, v % 0x28 + 0x32, pitch);
    }
    sec = NODE(car);
    if (200 < sec && sec < 0x13b && rand_step() % 5000 > 0x1356) {
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        racesnd_play_sfx(pc_bank_ambient, 0x12, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if (((0x168 < sec && sec < 0x1bd) || (0x355 < sec && sec < 0x3b6)) && rand_step() % 5000 > 0x137e) {
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        racesnd_play_sfx(pc_bank_ambient, 0x10, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if ((sec == 0xb || sec == 0xc) && LANE(car) < 5 && rand_step() % 5000 > 0x1324) {
        if (!split)
            sp = amb_pan_fix(0x3fff, 0xc000, pan_base);
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0xe, sp, 0x7f, v % 0x50);
    }
}

/* burst of one-shots with rising pitch (state in AMB[car id]) */
/* 0x423af0 */
void racesnd_ambient_track_12(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    AmbSlot *a;
    unsigned int v, pitch;
    unsigned char smp;
    unsigned int pan;

    (void)pan_base;
    if (0x397 < NODE(car) && NODE(car) < 0x42b) {
        a = &(((AmbSlot *)&g_amb))[CARID(car)];
        if (a->cnt != 0 && (--a->timer, a->timer == 0)) {
            racesnd_play_sfx(pc_bank_ambient, a->sample, (unsigned short)a->pan, a->vol, a->pitch);
            a->timer = a->reload;
            a->pitch += 4;
            if ((unsigned char)a->pitch > 0x7f)
                a->pitch = 0x7f;
            a->cnt--;
        }
        if (rand_step() % 8000 > 0x1edc) {
            smp = (unsigned char)(rand_step() % 5 + 0xb);
            if (smp >= 0xd && a->cnt == 0) {
                a->cnt = rand_step() % 7 + 1;
                a->reload = (rand_step() & 0xf) + 8 + (smp - 0xb) * 8;
                a->timer = a->reload;
                a->sample = smp;
                if (!split)
                    sp = rand_step() % 0xffff;
                a->pan = sp;
                a->pitch = (rand_step() & 0x3f) + 0x40;
                a->vol = (rand_step() & 0x3f) + 0x3a;
                return;
            }
            pitch = (rand_step() & 0x3f) + 0x40;
            v = rand_step();
            if (!split)
                pan = rand_step() % 0xffff;
            else
                pan = sp;
            racesnd_play_sfx(pc_bank_ambient, smp, pan, v % 0x30 + 0x30, pitch);
        }
    }
}

/* 0x423d30 */
void racesnd_ambient_track_13(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    AmbSlot *a;
    unsigned int v, pan, pitch;
    int sec = NODE(car);

    if (0x28b < sec && sec < 0x3b2 && rand_step() % 4000 > 0xf96) {
        pitch = (rand_step() & 0x3f) + 0x40;
        v = rand_step();
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        racesnd_play_sfx(pc_bank_ambient, 3, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if ((0x13 < sec && sec < 0x191) || (0x577 < sec && sec < 0x5c9)) {
        a = &(((AmbSlot *)&g_amb))[CARID(car)];
        if (a->cnt != 0 && (--a->timer, a->timer == 0)) {
            racesnd_play_sfx(pc_bank_ambient, a->sample, (unsigned short)a->pan, a->vol, a->pitch);
            a->timer = a->reload;
            a->pan += 4000;
            v = sp;
            if (!split)
                v = (unsigned int)a->pan & 0xffff;
            a->pan = v;
            a->vol -= 0xf;
            a->cnt--;
        }
        if (rand_step() % 8000 > 0x1f2c && a->cnt == 0) {
            a->cnt = rand_step() % 3 + 3;
            a->reload = (rand_step() & 0xf) + 0x10;
            a->timer = a->reload;
            a->sample = 10;
            v = sp;
            if (!split)
                v = rand_step() % 0xffff;
            a->pan = v;
            a->pitch = 0x40;
            a->vol = 0x7f;
        }
    }
    sec = NODE(car);
    if (((0x13 < sec && sec < 0x191) || (0x577 < sec && sec < 0x5c9)) && rand_step() % 5000 > 0x136f) {
        v = rand_step();
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        pitch = rand_step();
        racesnd_play_sfx(pc_bank_ambient, pitch % 3 + 0x11, pan, v % 0x2d + 0x50, 0x40);
    }
    sec = NODE(car);
    if (0x527 < sec && sec < 0x55d && rand_step() % 5000 > 0x1356 && DAT_005cebbc_i == 0 && (*(int *)&DAT_005cebb8s) <= CINT(car, 0x1fc)) {
        v = sp;
        if (!split)
            v = amb_pan_fix(0xc000, 0x3fff, pan_base);
        racesnd_play_sfx(pc_bank_ambient, 7, v, 0x7f, 0x40);
        DAT_005cebbc_i = 1;
    }
    sec = NODE(car);
    if (0x358 < sec && sec < 0x389 && rand_step() % 5000 > 0x1356 && DAT_005cebbc_i == 1) {
        if (!split)
            sp = amb_pan_fix(0xc000, 0x3fff, pan_base);
        racesnd_play_sfx(pc_bank_ambient, 8, sp, 0x7f, 0x40);
        DAT_005cebbc_i = 2;
    }
}

/* 0x424160 */
void racesnd_ambient_track_14(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    AmbSlot *a;
    unsigned int v, pan, r;
    float pt[3];
    int d, lim, vol, sec;

    if ((NODE(car) == 0x163 || NODE(car) == 0x164) && CINT(car, 0x1d8) == 10 && CSHT(car, 0x140) != 0) {
        a = &(((AmbSlot *)&g_amb))[CARID(car)];
        a->cnt = 0x140;
        a->timer = 0x10;
        pan = 0;
        if (split)
            pan = sp;
        racesnd_play_sfx(pc_bank_ambient, 10, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if (299 < sec && sec < 0x1f5) {
        a = &(((AmbSlot *)&g_amb))[CARID(car)];
        if (a->cnt != 0) {
            if (a->timer == 0) {
                r = rand_step();
                if (500 - a->cnt < (int)(r % 500)) {
                    pt[0] = DAT_005ae5d0 * DAT_005922bd;
                    pt[1] = DAT_005ae5d4 * DAT_005922bd;
                    pt[2] = DAT_005ae5d8 * DAT_005922bd;
                    d = racesnd_calc_distance((&g_racesnd_listener), pt);
                    d = d * d;
                    lim = (g_net == 0 ? 0x15f9 : 10000) >> 2;
                    if (d > lim)
                        vol = 0;
                    else
                        vol = ((lim - d) * 0x7f) / lim;
                    if (split)
                        pan = sp;
                    else
                        pan = racesnd_calc_pan_to_point((&g_racesnd_listener), pt);
                    r = rand_step();
                    racesnd_play_sfx(pc_bank_ambient, (r & 1) + 6, pan, vol, 0x40);
                }
            } else {
                a->timer--;
            }
            a->cnt--;
        }
    }
    sec = NODE(car);
    if (((0xea < sec && sec < 0x137) || (0x19e < sec && sec < 0x24f) || (0x261 < sec && sec < 0x3fb)) && rand_step() % 8000 > 0x1edc) {
        v = rand_step();
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        racesnd_play_sfx(pc_bank_ambient, 5, pan, v % 0x4b + 5, 0x40);
    }
    sec = NODE(car);
    if (((0xea < sec && sec < 0x137) || (0x19e < sec && sec < 0x24f) || (0x261 < sec && sec < 0x3fb)) && rand_step() % 8000 > 0x1f2c) {
        v = rand_step();
        pan = sp;
        if (!split)
            pan = rand_step() % 0xffff;
        r = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (r & 1) + 8, pan, v % 0x4b + 5, 0x40);
    }
    sec = NODE(car);
    if (0x13b < sec && sec < 0x143 && 9 < LANE(car) && DAT_005cebb0 == 0) {
        pan = sp;
        if (!split)
            pan = amb_pan_fix(0x3fff, 0xc000, pan_base);
        racesnd_play_sfx(pc_bank_ambient, 0xd, pan, 0x7f, 0x40);
        DAT_005cebb0 = 1;
    }
    sec = NODE(car);
    if ((sec < 0x13b || 0x143 < sec) && g_track == 0xe)
        DAT_005cebb0 = 0;
    if (NODE(car) == 0x161 && LANE(car) == 2 && DAT_005cebb4 == 0) {
        v = rand_step();
        pan = 0;
        if (split)
            pan = sp;
        racesnd_play_sfx(pc_bank_ambient, 0xf, pan, 0x7f, v & 0x3f);
        DAT_005cebb4 = 1;
    }
    if (NODE(car) == 0x189 && LANE(car) == 0xb)
        DAT_005cebb4 = 0;
}

/* 0x424620 */
void racesnd_ambient_track_15(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int r, v, pan;
    int sec = NODE(car);

    (void)pan_base;
    if ((sec == 0xa6 || sec == 0xa7) && CINT(car, 0x1d8) == 10 && CSHT(car, 0x140) != 0) {
        pan = sp;
        if (!split)
            pan = 0;
        racesnd_play_sfx(pc_bank_ambient, 3, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if (500 < sec && sec < 700 && rand_step() % 5000 > 0x1374) {
        r = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (v & 1) + 10, sp, r % 0x25 + 0x5a, 0x40);
    }
}

/* 0x424750 */
void racesnd_ambient_track_16(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    AmbSlot *a;
    float pt[3];
    int side, sec;
    unsigned int v, pan, pitch;
    unsigned char smp;

    pt[0] = car->pos[0];
    pt[1] = car->pos[1];
    pt[2] = car->pos[2];
    side = bworldsm_node_side_test_obj(pt, NODE(car), &car->track_pos);
    sec = NODE(car);
    if (0x2ef < sec && sec < 0x3df) {
        a = &(((AmbSlot *)&g_amb))[CARID(car)];
        if (a->cnt == 0) {
            if (rand_step() % 8000 > 0x1ef5) {
                smp = (unsigned char)(rand_step() % 3 + 0x11);
                if (smp == 0x13) {
                    rand_step();
                    a->cnt = 1;
                } else {
                    a->cnt = rand_step() % 5 + 3;
                }
                a->reload = (rand_step() & 0xf) + 0x10;
                a->timer = a->reload;
                a->sample = smp;
                a->pitch = (rand_step() & 0x3f) + 0x40;
                a->vol = (rand_step() & 0x3f) + 0x40;
                if (!split) {
                    if (g_mirror == 0)
                        a->pan = (rand_step() & 0x3fff) + 0x2000;
                    else
                        a->pan = (rand_step() & 0x3fff) + 0xc000;
                } else {
                    a->pan = sp;
                }
            }
        } else {
            a->timer--;
            if (a->timer == 0) {
                if (!split)
                    pan = (unsigned short)((short)a->pan + (short)pan_base);
                else
                    pan = (unsigned short)sp;
                racesnd_play_sfx(pc_bank_ambient, a->sample, pan, a->vol, a->pitch);
                a->timer = a->reload;
                a->cnt--;
            }
        }
    }
    sec = NODE(car);
    if (side == 0 &&
        ((0xdf < sec && sec < 0x13d) || (0x163 < sec && sec < 0x1a4) || (0x311 < sec && sec < 0x352)) &&
        rand_step() % 200 > 0xbe) {
        if (!split) {
            if (g_mirror == 0)
                v = (rand_step() & 0x3fff) + 0xc000;
            else
                v = (rand_step() & 0x3fff) + 0x2000;
            sp = (v + pan_base) & 0xffff;
        }
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 8, (unsigned short)sp, (v & 0x3f) + 0x40, pitch);
    }
}

/* 0x424a70 */
void racesnd_ambient_track_17(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, pitch;
    int sec = NODE(car);

    (void)pan_base;
    if (0x28b < sec && sec < 0x3b2 && rand_step() % 4000 > 0xf96) {
        pitch = (rand_step() & 0x3f) + 0x40;
        v = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        racesnd_play_sfx(pc_bank_ambient, 3, sp, (v & 0x3f) + 0x40, pitch);
    }
}

/* 0x424b40 */
void racesnd_ambient_track_18(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, pan, pitch;
    int sec = NODE(car);

    if (0x3d3 < sec && sec < 0x45c) {
        if (rand_step() % 8000 > 0x1f27) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            pan = sp;
            if (!split)
                pan = rand_step() % 0xffff;
            racesnd_play_sfx(pc_bank_ambient, 0xb, pan, v % 0x28 + 0x32, pitch);
        }
        if (rand_step() % 8000 > 0x1edc) {
            pitch = (rand_step() & 0x1f) + 0x40;
            v = rand_step();
            pan = sp;
            if (!split)
                pan = rand_step() % 0xffff;
            racesnd_play_sfx(pc_bank_ambient, 9, pan, v % 0x28 + 0x32, pitch);
        }
    }
    sec = NODE(car);
    if (0x4c2 < sec || sec < 0x49 || (0x7e < sec && sec < 0xb1)) {
        if (rand_step() % 8000 > 0x1e14) {
            pan = sp;
            if (!split)
                pan = amb_pan_jit(0x2000, 0xc000, pan_base);
            pitch = (rand_step() & 0x1f) + 0x40;
            v = rand_step();
            racesnd_play_sfx(pc_bank_ambient, 2, pan, v % 0x28 + 0x32, pitch);
        }
        if (rand_step() % 8000 > 0x1f2c) {
            if (!split)
                sp = amb_pan_jit(0x2000, 0xc000, pan_base);
            v = rand_step();
            racesnd_play_sfx(pc_bank_ambient, 1, sp, v % 0x28 + 0x1e, 0x40);
        }
    }
}

/* random pan over the whole range unless split screen (then the player's side) */
#define RAND_PAN() (split ? sp : (rand_step() % 0xffff))
/* pan from the side jitter unless split screen */
#define JIT_PAN(f, r) (split ? sp : amb_pan_jit(f, r, pan_base))

/* 0x424da0 */
void racesnd_ambient_track_01(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, s, pan, pitch;
    int sec = NODE(car);

    if (0x147 < sec && sec < 0x150 && 7 < LANE(car) && rand_step() % 2000 > 0x79e) {
        pan = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (s % 100 < 0x33) ? 0x43 : 0x30, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if (sec == 2 && LANE(car) < 4 && rand_step() % 2000 > 0x7c6) {
        pan = JIT_PAN(0xc000, 0x2000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0x31, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if (sec == 10 && LANE(car) < 4 && rand_step() % 2000 > 0x7c6) {
        pan = JIT_PAN(0xc000, 0x2000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0x32, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if (0x439 < sec && sec < 0x43d && LANE(car) < 4 && rand_step() % 2000 > 0x7c6) {
        pan = JIT_PAN(0xc000, 0x2000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0x35, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if (((0x13 < sec && sec < 0xdd) || (0x199 < sec && sec < 0x277)) && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 0xb + 0x10, pan, v % 0x5a + 0x1c, pitch);
    }
    sec = NODE(car);
    if (0xef < sec && sec < 0x12d && rand_step() % 8000 > 0x1f0e) {
        pan = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 3 + 0x40, pan, v % 0x28 + 0x1c, pitch);
    }
    sec = NODE(car);
    if (0x6d < sec && sec < 0x83 && rand_step() % 8000 > 0x1edc) {
        sp = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 7 + 0x44, sp, v % 0x46 + 0x30, pitch);
    }
}

/* 0x4252b0 */
void racesnd_ambient_track_00(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, s, pan, pitch;
    int sec = NODE(car);

    if (0x225 < sec && sec < 0x240) {
        pan = JIT_PAN(0xc000, 0x2000);
        if (rand_step() % 8000 > 0x1f0e) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x30, pan, v % 0x28 + 0x23, pitch);
        }
    }
    sec = NODE(car);
    if (0x1d < sec && sec < 0x33) {
        pan = JIT_PAN(0xc000, 0x2000);
        if (rand_step() % 8000 > 0x1f0e) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, (s & 3) + 0x10, pan, v % 0x5a + 0x1c, pitch);
        }
    }
    sec = NODE(car);
    if (2 < sec && sec < 0xb && LANE(car) < 6) {
        pan = JIT_PAN(0xc000, 0x2000);
        if (rand_step() % 8000 > 0x1e78) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 10 + 0x14, pan, v % 100 + 0x1c, pitch);
        }
    }
    sec = NODE(car);
    if (0x379 < sec && sec < 0x37e) {
        if (LANE(car) < 5) {
            pan = JIT_PAN(0xc000, 0x2000);
            if (rand_step() % 8000 > 0x1f0e) {
                pitch = rand_step() & 0x7f;
                v = rand_step();
                s = rand_step();
                racesnd_play_sfx(pc_bank_ambient, s % 6 + 0x40, pan, v % 100 + 0x1c, pitch);
            }
        }
        if (8 < LANE(car)) {
            pan = JIT_PAN(0x2000, 0xc000);
            if (rand_step() % 8000 > 0x1f0e) {
                pitch = rand_step() & 0x7f;
                v = rand_step();
                s = rand_step();
                racesnd_play_sfx(pc_bank_ambient, s % 6 + 0x40, pan, v % 100 + 0x1c, pitch);
            }
        }
    }
    sec = NODE(car);
    if (((0x3b < sec && sec < 0x97) || (0x15d < sec && sec < 0x218) || (0x243 < sec && sec < 0x29f) ||
         (0x2f7 < sec && sec < 0x367) || (0x392 < sec && sec < 0x42f)) && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 7 + 0x20, sp, v % 0x32 + 0x1c, pitch);
    }
}

/* 0x425770 */
void racesnd_ambient_track_04(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, s, pan, pitch;
    int sec = NODE(car);

    if (0x7c < sec && sec < 0x88 && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        racesnd_play_sfx(pc_bank_ambient, 0x39, pan, v % 0x50 + 0x1c, pitch);
        if (rand_step() % 100 > 0x32) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            pan = RAND_PAN();
            racesnd_play_sfx(pc_bank_ambient, 0x3a, pan, v % 0x50 + 0x1c, pitch);
        }
    }
    sec = NODE(car);
    if (0x9c < sec && sec < 0xa6 && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (s & 3) + 0x25, pan, v % 0x5a + 0x1c, pitch);
    }
    sec = NODE(car);
    if (499 < sec && sec < 0x1ff) {
        pan = JIT_PAN(0x2000, 0xc000);
        if (rand_step() % 8000 > 0x1edc) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x20, pan, v % 0x50 + 0x1c, pitch);
        }
    }
    sec = NODE(car);
    if (((-1 < sec && sec < 0x24) || (0xcc < sec && sec < 0x3cd)) && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x10, pan, v % 0x46 + 0x1c, pitch);
    }
    sec = NODE(car);
    if (((0x48 < sec && sec < 0x4c) || (0x78 < sec && sec < 0x7d) || (0x91 < sec && sec < 0x95)) &&
        LANE(car) < 6 && rand_step() % 2000 > 0x7c6) {
        sp = JIT_PAN(0xc000, 0x2000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 3 + 0x30, sp, (v & 0x3f) + 0x40, pitch);
    }
}

/* 0x425b60 */
void racesnd_ambient_track_05(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, s, pan, pitch;
    int sec = NODE(car);

    if (0x1fd < sec && sec < 0x231) {
        pan = JIT_PAN(0x2000, 0xc000);
        if (rand_step() % 8000 > 0x1edc) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 0xd + 0x30, pan, v % 0x3c + 0x19, pitch);
        }
    }
    sec = NODE(car);
    if (((-1 < sec && sec < 0xfb) || (299 < sec && sec < 0x1f5)) && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 0xf + 0x20, pan, v % 0x3c + 0x1c, pitch);
    }
    sec = NODE(car);
    if (0x2a9 < sec && sec < 0x2bd && LANE(car) < 6 && rand_step() % 2000 > 0x7c6) {
        pan = JIT_PAN(0xc000, 0x2000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 10, pan, (v & 0x3f) + 0x20, pitch);
    }
    sec = NODE(car);
    if (0x282 < sec && sec < 0x28a && 7 < LANE(car) && rand_step() % 2000 > 0x7c6) {
        sp = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0xd, sp, (v & 0x3f) + 0x40, pitch);
    }
}

/* 0x425e60 */
void racesnd_ambient_track_02(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    float pt[3];
    int side, sec;
    unsigned int v, s, pan, pitch, mod;

    pt[0] = CFLT(car, 8);
    pt[1] = CFLT(car, 0xc);
    pt[2] = CFLT(car, 0x10);
    side = bworldsm_node_side_test_obj(pt, NODE(car), &car->track_pos);
    sec = NODE(car);
    if (side == 0 &&
        ((0x348 < sec && sec < 0x3fc) || (0x3c < sec && sec < 0xe8) || (0x103 < sec && sec < 0x140)) &&
        rand_step() % 200 > 0xc3) {
        pan = JIT_PAN(0xc000, 0x2000);
        sec = NODE(car);
        if ((sec < 0x92 || 0x9b < sec) && (sec < 0xa9 || 0xc1 < sec))
            mod = 0x28;
        else
            mod = 0x10;
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 3 + 0x31, pan, v % mod + 0x22, pitch);
    }
    sec = NODE(car);
    if (((0x40f < sec && sec < 0x433) || (-1 < sec && sec < 0x16)) && rand_step() % 8000 > 0x1e78) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (s & 3) + 5, pan, v % 100 + 0x1c, pitch);
    }
    sec = NODE(car);
    if (((0x275 < sec && sec < 0x326) || (0x14e < sec && sec < 0x23b)) && rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 7 + 0x10, pan, v % 0x46 + 0x1c, pitch);
    }
    sec = NODE(car);
    if (0x264 < sec && sec < 0x26b && 8 < LANE(car) && rand_step() % 200 > 0xbe) {
        pan = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, (s & 3) + 0x20, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if (0x40b < sec && sec < 0x413 && 7 < LANE(car) && rand_step() % 200 > 0xc3) {
        pan = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 5 + 0x40, pan, (v & 0x3f) + 0x40, pitch);
    }
    sec = NODE(car);
    if (0x12 < sec && sec < 0x18 && 7 < LANE(car) && rand_step() % 2000 > 0x7cb) {
        sp = JIT_PAN(0x2000, 0xc000);
        pitch = rand_step() & 0x7f;
        v = rand_step();
        racesnd_play_sfx(pc_bank_ambient, 0x45, sp, (v & 0x3f) + 0x40, pitch);
    }
}

/* 0x426390 */
void racesnd_ambient_track_03(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    unsigned int v, s, pan, pitch;
    int sec = NODE(car);

    if ((0x59 < sec && sec < 0x97) || (0xbd < sec && sec < 0xdd) || (0x103 < sec && sec < 0x123)) {
        pan = JIT_PAN(0x2000, 0xc000);
        if (rand_step() % 8000 > 0x1f0e) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 5 + 0x10, pan, v % 100 + 0x1c, pitch);
        }
    }
    sec = NODE(car);
    if (0x59 < sec && sec < 0x123) {
        pan = JIT_PAN(0x2000, 0xc000);
        if (rand_step() % 8000 > 0x1f0e) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            racesnd_play_sfx(pc_bank_ambient, 0x15, pan, v % 0x18 + 0x68, pitch);
        }
    }
    sec = NODE(car);
    if (((-1 < sec && sec < 0x5b) || (0x15d < sec && sec < 0x1aa) || (599 < sec && sec < 0x353)) &&
        rand_step() % 8000 > 0x1edc) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        pan = RAND_PAN();
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 7 + 0x20, pan, v % 0x46 + 0x1c, pitch);
    }
    sec = NODE(car);
    if (0x1da < sec && sec < 0x22c && rand_step() % 8000 > 0x1f0e) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 5 + 0x30, sp, v % 0x50 + 0x1c, pitch);
    }
}

/* 0x4266b0 */
void racesnd_ambient_track_06(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    float pt[3];
    int side, sec, smp;
    unsigned int v, s, pan, pitch;

    (void)pan_base;
    pt[0] = CFLT(car, 8);
    pt[1] = CFLT(car, 0xc);
    pt[2] = CFLT(car, 0x10);
    side = bworldsm_node_side_test_obj(pt, NODE(car), &car->track_pos);
    sec = NODE(car);
    if ((sec == 0x19 || sec == 0x1a) && 0 < LANE(car) && LANE(car) < 4 && CSHT(car, 0x140) != 0) {
        pan = sp;
        if (!split)
            pan = 0;
        racesnd_play_sfx(pc_bank_ambient, 5, pan, 0x7f, 0x40);
    }
    sec = NODE(car);
    if ((sec < 0x78 || 0x91 < sec) && (sec < 0x1c7 || 500 < sec) && (sec < 0x23a || 0x267 < sec) &&
        (sec < 0x29e || 0x2c1 < sec) && (sec < 0x32a || 0x398 < sec)) {
        if (rand_step() % 8000 > 0x1f22) {
            if (side != 0)
                return;
            pitch = rand_step() & 0x7f;
            v = rand_step();
            if (!split)
                sp = rand_step() % 0xffff;
            s = rand_step();
            if (s % 100 < 0x33) {
                s = rand_step();
                smp = s % 9 + 0x20;
            } else {
                s = rand_step();
                smp = s % 7 + 0x12;
            }
            racesnd_play_sfx(pc_bank_ambient, smp, sp, v % 0x46 + 0x1c, pitch);
        }
    } else {
        if (rand_step() % 8000 > 0x1f22 && side == 0) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            if (!split)
                sp = rand_step() % 0xffff;
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, (s & 1) + 0x10, sp, v % 0x46 + 0x1c, pitch);
            return;
        }
    }
}

/* 0x426960 */
void racesnd_ambient_track_07(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    float pt[3];
    int side, sec;
    unsigned int v, s, pan, pitch;

    pt[0] = CFLT(car, 8);
    pt[1] = CFLT(car, 0xc);
    pt[2] = CFLT(car, 0x10);
    side = bworldsm_node_side_test_obj(pt, NODE(car), &car->track_pos);
    sec = NODE(car);
    if ((sec < 0x32b || 0x33f < sec) && (sec < 0 || 0xf < sec)) {
        if (sec < 0x118 || 0x128 < sec) {
            if (0x1dc < sec && sec < 0x1e9) {
                pan = JIT_PAN(0xc000, 0x2000);
                if (rand_step() % 8000 > 0x1ec3) {
                    pitch = rand_step() & 0x7f;
                    v = rand_step();
                    s = rand_step();
                    racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
                }
            }
        } else {
            pan = JIT_PAN(0x2000, 0xc000);
            if (rand_step() % 8000 > 0x1ec3) {
                pitch = rand_step() & 0x7f;
                v = rand_step();
                s = rand_step();
                racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
            }
        }
    } else {
        if (rand_step() % 8000 > 0x1eaa) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            pan = RAND_PAN();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
        }
    }
    if (side == 0 && rand_step() % 8000 > 0x1f0e) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 6, sp, v % 0x46 + 0x1c, pitch);
    }
}

/* 0x426c70 */
void racesnd_ambient_track_08(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    float pt[3];
    int side, sec;
    unsigned int v, s, pan, pitch;

    pt[0] = CFLT(car, 8);
    pt[1] = CFLT(car, 0xc);
    pt[2] = CFLT(car, 0x10);
    side = bworldsm_node_side_test_obj(pt, NODE(car), &car->track_pos);
    sec = NODE(car);
    if (sec < 0x31 || 0x3f < sec) {
        if (sec < 0x242 || 0x256 < sec) {
            if ((0x35f < sec && sec < 0x370) || (-1 < sec && sec < 0xf) || (0x182 < sec && sec < 0x197) ||
                (0x2fa < sec && sec < 0x2ff) || (0x309 < sec && sec < 0x30f)) {
                pan = JIT_PAN(0xc000, 0x2000);
                if (rand_step() % 8000 > 0x1eaa) {
                    pitch = rand_step() & 0x7f;
                    v = rand_step();
                    s = rand_step();
                    racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
                }
            }
        } else {
            pan = JIT_PAN(0x2000, 0xc000);
            if (rand_step() % 8000 > 0x1ec3) {
                pitch = rand_step() & 0x7f;
                v = rand_step();
                s = rand_step();
                racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
            }
        }
    } else {
        if (rand_step() % 8000 > 0x1ec3) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            pan = RAND_PAN();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
        }
    }
    if (side == 0 && rand_step() % 8000 > 0x1f0e) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 6, sp, v % 0x46 + 0x1c, pitch);
    }
}

/* ambient one-shots of track 9. ORIGINAL BUG: for the sections 0..0x23, 0x173..0x17d and 0x3a2..0x3b7 the
   original passes an UNINITIALISED stack local (frame slot -0x10) as the pan of the one-shot: its value
   is whatever the caller's stack held. It cannot be reproduced; we use pan 0. */
/* 0x426fe0 */
void racesnd_ambient_track_09(Car *car, int pan_base, int player)
{
    AMB_SPLIT_INIT
    float pt[3];
    int side, sec;
    unsigned int v, s, pan, pitch;

    pt[0] = CFLT(car, 8);
    pt[1] = CFLT(car, 0xc);
    pt[2] = CFLT(car, 0x10);
    side = bworldsm_node_side_test_obj(pt, NODE(car), &car->track_pos);
    sec = NODE(car);
    if ((sec < 0x3a2 || 0x3b7 < sec) && (sec < 0 || 0x23 < sec) && (sec < 0x173 || 0x17d < sec)) {
        if (((sec < 0x19 || 0x23 < sec) && (sec < 0x259 || 0x25d < sec)) && (sec < 0x372 || 0x37d < sec)) {
            if (0x2e8 < sec && sec < 0x2f6) {
                pan = JIT_PAN(0xc000, 0x2000);
                if (rand_step() % 8000 > 0x1ec3) {
                    pitch = rand_step() & 0x7f;
                    v = rand_step();
                    s = rand_step();
                    racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
                }
            }
        } else {
            pan = JIT_PAN(0x2000, 0xc000);
            if (rand_step() % 8000 > 0x1ec3) {
                pitch = rand_step() & 0x7f;
                v = rand_step();
                s = rand_step();
                racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
            }
        }
    } else {
        pan = 0;    /* original: uninitialised stack garbage */
        if (rand_step() % 8000 > 0x1eaa) {
            pitch = rand_step() & 0x7f;
            v = rand_step();
            s = rand_step();
            racesnd_play_sfx(pc_bank_ambient, s % 9 + 0x11, pan, v % 100 + 0x1c, pitch);
        }
    }
    if (side == 0 && rand_step() % 8000 > 0x1f0e) {
        pitch = rand_step() & 0x7f;
        v = rand_step();
        if (!split)
            sp = rand_step() % 0xffff;
        s = rand_step();
        racesnd_play_sfx(pc_bank_ambient, s % 6, sp, v % 0x46 + 0x1c, pitch);
    }
}

/* ---- listener velocity / doppler / pan helpers ---- */

/* listener velocity: (pos - previous pos) * scale in the modes 2/3, else the listener car's velocity */
/* 0x427320 */
void racesnd_get_listener_velocity(int player, float *pos, float **out_vel)
{
    float *prev = ((float *)((char *)&DAT_005ced30 + player * 0xc));
    float *vel = &DAT_005cef84;

    if (g_net != 2 && g_net != 3) {
        *out_vel = (float *)(PL_CAR(player) + 0x14);
        return;
    }
    vel[0] = (pos[0] - prev[0]) * DAT_005922c1;
    vel[1] = (pos[1] - prev[1]) * DAT_005922c1;
    vel[2] = (pos[2] - prev[2]) * DAT_005922c1;
    prev[0] = pos[0];
    prev[1] = pos[1];
    prev[2] = pos[2];
    *out_vel = &DAT_005cef84;
}

/* dot(car pos - listener pos, car direction) scaled */
/* 0x427440 */
int racesnd_calc_doppler_term(float *listener, Car *car)
{
    float d[3];

    d[0] = CFLT(car, 8) - listener[0];
    d[1] = CFLT(car, 0xc) - listener[1];
    d[2] = CFLT(car, 0x10) - listener[2];
    return cc_fistp(vec3_dot(d, (float *)((char *)car + 0x4c)) * DAT_005922c5);
}

/* pan from the car direction against the listener axes, through the octant table */
/* 0x4274a0 */
int racesnd_calc_pan_from_dir(float *listener, Car *car)
{
    int x, y;

    x = cc_fistp(vec3_dot((float *)((char *)car + 0xbc), (float *)((char *)listener + 0xc)) * DAT_005922c9);
    y = cc_fistp(vec3_dot((float *)((char *)car + 0xbc), (float *)((char *)listener + 0x24)) * DAT_005922c9);
    if (g_mirror != 0)
        x = -x;
    return (snd_dispatch_by_octant(x >> 8, y >> 8) << 6) & 0xffff;
}

/* doppler pitch factor from the radial velocity of the source and the listener */
/* 0x427520 */
int racesnd_calc_doppler_pitch(float *pos, float *src_vel, float *listener_vel)
{
    float *lis = (&g_racesnd_listener);
    float d[3];
    CC_F32 float lc;
    CC_F32 float q;

    d[0] = pos[0] - lis[0];
    d[1] = pos[1] - lis[1];
    d[2] = pos[2] - lis[2];
    vmath_vec3_normalize(d);
    lc = 0.0f;
    if (src_vel != NULL)
        lc = vec3_dot(d, src_vel) + lc;
    if (listener_vel != NULL)
        lc = lc - vec3_dot(d, listener_vel);
    q = DAT_005922d1 / (lc + DAT_005922d1);
    return cc_fistp(q * DAT_005922d9);
}

/* resets the race sound state at race start */
/* 0x4275d0 */
void racesnd_init_race_state(void)
{
    int i;

    g_glow_mode = 4;
    for (i = 0; i < 3; i++) {
        (*(int *)((char *)&g_airpm + i * 0x1c)) = 0;
        (*(int *)((char *)&DAT_005ced4c + i * 0x1c)) = 0;
    }
    WSND_CFG = NULL;
    if (DAT_0064f3c0 != 0)
        WSND_CFG = ((char **)&DAT_005ae910)[g_track];
    DAT_005ae5e0 = 0;
    memset(((char *)&g_racesnd_voice_state), 0, 0x27);
    memset(((char *)NFS4_BLK(DAT_005ced9c)), 0, 0x188);
    DATA_CLEARED(NFS4_BLK(DAT_005ced9c), 0x188);    /* the per-player records hold pointers (ptr64) */
}

/* siren volume from the squared distance; activates the siren the first time */
/* 0x427670 */
void racesnd_update_siren(int slot, int pan, int gain, int dist_sq)
{
    int lim, vol;

    lim = (g_net == 0) ? 0x15f9 : 10000;
    vol = ((lim - dist_sq) * 0x7f) / ((g_net == 0) ? 0x15f9 : 10000);
    if (vol < 0)
        vol = 0;
    if (siren_is_active(slot) == 0) {
        siren_activate(slot, 0);
        return;
    }
    siren_update(slot, vol, gain, pan);
}

/* counts the ticks the car drives against the track direction and beeps every 0x20 ticks */
/* 0x427710 */
void racesnd_check_wrong_way(Car *car)
{
    CC_F32 float dir;
    char *node;

    if (((CINT(car, 0x1f8) & 1) == 0 || CINT(car, 0x2ac) != 3) && (g_trackmode != 3 || g_lap_mode != 1)) {
        node = (char *)g_track_nodes + CINT(car, 0xf8) * 0x54;
        dir = vec3_dot((float *)((char *)car + 0x4c), (float *)(node + 0x18));
        if (g_reverse_dir != 0)
            dir = -dir;
        if (0.0f > dir) {
            if (CSHT(car, 0x1a4) != 0)
                return;
            if (CINT(car, 0x92c) != 0)
                return;
            if ((CINT(car, 0x1f8) & 0x20) != 0)
                return;
            CINT(car, 0xa08)++;
            if (CINT(car, 0xa08) < 0x40)
                return;
            if (CINT(car, 0xa08) >= 0x94)
                return;
            if ((CINT(car, 0xa08) & 0x1f) != 0)
                return;
            racesnd_play_wrong_way_beep();
            return;
        }
    }
    CINT(car, 0xa08) = 0;
}


/* sound of the car of one player: engine, doppler, effect events, horn or siren */
/* 0x427810 */
void racesnd_update_player_car(int player)
{
    int *entry = ((int *)((char *)&DAT_005ced9c + player * 0xc4 + 0xbc));   /* {car, horn playing} */
    Car *car = *(Car **)PSLOT_DATA(entry);     /* entry: in the data block (ptr64) */
    int doppler, pan, dist, approach, dist_sq, redline, i, slot, a, pan2;

    if (car == NULL)
        return;
    racesnd_check_wrong_way(car);
    doppler = racesnd_calc_doppler_pitch((float *)((char *)car + 8), (float *)((char *)car + 0x14), LIS_VEL);
    if (g_conntype == 1) {
        pan = (player != 0) ? 0xc000 : 0x3fff;
    } else if (camera_get_mode(player) == 1 || camera_get_mode(player) == 2) {
        pan = 0;
    } else {
        pan = racesnd_calc_pan_to_point((&g_racesnd_listener), (float *)((char *)car + 8));
    }
    dist = racesnd_calc_distance((&g_racesnd_listener), (float *)((char *)car + 8));
    approach = 0;
    if (dist != 0)
        approach = racesnd_calc_doppler_term((&g_racesnd_listener), car) / dist;
    dist_sq = dist * dist;
    if (CINT(car->setup, 0x20) == 1)
        redline = CINT(car->perf, 0x178) + 1000;
    else
        redline = CINT(car->perf, 0x178) + 2000;
    if ((unsigned short)CSHT(car, 0x1a4) > 5)
        redline -= 500;
    pan2 = racesnd_calc_pan_from_dir((&g_racesnd_listener), car);
    racesnd_update_car_engine(car, dist_sq, (CINT(car, 0x4e0) * 0x7f) / redline, doppler, pan, pan2, approach, player);
    for (i = 0; i < CINT(car, 0x83c); i++) {
        char *ev = (char *)car + 0x840 + i * 24;      /* {type, a, b, c, value, ...} */

        if (CINT(ev, 4) == 8)
            a = (player != 0) ? 9 : 8;
        else if (CINT(ev, 4) == 10)
            a = (player != 0) ? 0xb : 10;
        else
            a = CINT(ev, 4);
        if ((CINT(ev, 0) == 5 || CINT(ev, 0) == 3) && a > -1) {
            racesnd_stop_voice_slot(a);
        } else {
            if (a < 0 && g_conntype != 1)
                pan2 = racesnd_calc_pan_to_point((&g_racesnd_listener), (float *)((char *)car + 0x1bc));
            else
                pan2 = pan;
            racesnd_update_surface_sound(a, CINT(ev, 8), CINT(ev, 0xc), CINT(ev, 0x10), dist_sq, pan2);
        }
    }
    if ((CINT(car, 0x1f8) & 0x20) != 0) {
        if (g_conntype == 1)
            slot = (player != 0) ? 5 : 4;
        else
            slot = 4;
        if ((CINT(car, 0x6c4) & 0x10) != 0)
            racesnd_update_siren(slot, pan, doppler, dist_sq);
        else
            siren_deactivate(slot);
        sound_update_distance_sound(car, pan, doppler, dist_sq, player);
    } else {
        if (*((unsigned char *)car + 0x456) != 0) {
            racesnd_update_player_horn(player, dist_sq, (doppler * 0x40) / 0x10000, pan);
            entry[1] = 1;
            return;
        }
        if (entry[1] != 0) {
            racesnd_stop_player_horn(player);
            entry[1] = 0;
        }
    }
}

/* horn / siren voice of an opponent car (entry = {car, horn flag, dist_sq, slot base}) */
/* 0x427be0 */
void racesnd_update_opponent_horn(int *entry, int pan, int doppler, int player)
{
    int type = CINT(CPTR(*(char **)PSLOT_DATA(&entry[0]), 0x218), 0x14);
    int slot, pitch, sample, lim, vol;

    if (g_conntype == 1)
        slot = (player != 0) ? entry[3] + 0x1d : entry[3] + 0x1b;
    else
        slot = entry[3] + 0x1b;
    if ((CINT(*(char **)PSLOT_DATA(&entry[0]), 0x1f8) & 0x10) == 0) {
        if (type == rs_car_skip) {
            pitch = (doppler * 0x40) / 0x10000;
            sample = 0xb;
        } else {
            pitch = (doppler * 0x40) / 0x10000;
            sample = 3;
        }
    } else if (type == 0x3c || type == 0x38 || type == 0x3e || type == 0x3d || type == 0x3f || type == 0x40) {
        pitch = ((&tbl_5ae92e)[type] * doppler) / 0x10000;
        sample = 0xb;
    } else {
        pitch = ((&tbl_5ae92e)[type] * doppler) / 0x10000;
        sample = 10;
    }
    if (pitch > 0x7f)
        pitch = 0x7f;
    if (pitch < 0)
        pitch = 0;
    lim = (g_net == 0) ? 0x15f9 : 10000;
    vol = ((lim - entry[2]) * 0x7f) / ((g_net == 0) ? 0x15f9 : 10000);
    racesnd_set_voice_slot(slot, sample, pitch, vol, pan);
    (&g_racesnd_voice_state)[slot] = 1;
}

/* voices used last frame become stale (2) */
/* 0x427d90 */
void racesnd_mark_voices_stale(void)
{
    int i;

    for (i = 0; i < 0x27; i++)
        if ((&g_racesnd_voice_state)[i] == 1)
            (&g_racesnd_voice_state)[i] = 2;
}

/* stops the voices that stayed stale */
/* 0x427dd0 */
void racesnd_stop_stale_voices(void)
{
    int i;

    for (i = 0; i < 0x27; i++)
        if ((&g_racesnd_voice_state)[i] == 2) {
            racesnd_stop_voice_slot(i);
            (&g_racesnd_voice_state)[i] = 0;
        }
}

/* sound of a world object (entry = {obj, record, ?, dist_sq, slot base, pos[3], v20, v24}); the record is an
   array of shorts {radius, ..., zone ranges, sample ids}; picks the sample for the zone of the car and plays it */
/* 0x427e10 */
void racesnd_update_world_object_sound(int player, int *entry)
{
    short *p = *(short **)PSLOT_DATA(&entry[1]);   /* entry: in the data block (ptr64) */
    int *obj = *(int **)PSLOT_DATA(&entry[0]);
    float *epos = (float *)&entry[5];
    int r2, vol, pan, doppler, cand, slot, cur, t3, car34;
    int vel[3];

    r2 = p[0] * p[0];
    vol = ((r2 - entry[3]) * 0x7f) / r2;
    pan = racesnd_calc_pan_to_point((&g_racesnd_listener), epos);
    vel[0] = obj[0x11];
    vel[1] = obj[0x12];
    vel[2] = obj[0x13];
    doppler = racesnd_calc_doppler_pitch(epos, (float *)vel, LIS_VEL);
    cand = p[2];
    slot = entry[4] + (player != 0 ? 0x22 : 0x14);
    cur = (*(int *)((char *)&DAT_005cf1f8 + slot * 8));
    if ((p[7] == cur || p[8] == cur) && snd_handle_expired((*(unsigned int *)((char *)&g_racesnd_voice_slots + slot * 8))) == 0) {
        racesnd_set_voice_scaled(entry[4] + 0x14, cur, 0x40, doppler, vol, pan, player << 5);
        return;
    }
    if (p[7] == -2 && (p[4] == entry[8] || p[5] == entry[8] || p[6] == entry[8])) {
        racesnd_set_voice_scaled(0x13, -p[8], 0x40, vol != 0 ? doppler : 0, vol, pan, player << 5);
    } else if (p[7] == -3 && entry[8] % p[4] == 0) {
        racesnd_set_voice_scaled(0x13, -p[8], 0x40, vol != 0 ? doppler : 0, vol, pan, player << 5);
    } else if (p[7] > -1 && p[3] <= entry[8] && entry[8] < p[4]) {
        cand = p[7];
    } else if (p[8] > -1 && entry[9] - p[5] <= entry[8] && entry[9] - p[6] > entry[8]) {
        cand = p[8];
    } else {
        t3 = p[3];
        if (t3 > -1 && p[7] == -4) {
            car34 = CINT(obj, 0x34);
            if (t3 >= car34) {
                cand = -1;
            } else if (p[4] > car34) {
                vol = (vol * (car34 - t3)) / (p[4] - t3);
            } else if (p[6] <= car34) {
                cand = -1;
            } else if (p[5] < car34) {
                vol = ((p[6] - car34) * vol) / (p[6] - p[5]);
            }
            if (rand_step() % 200 > 0xc6 && p[8] != -1 && p[4] <= car34 && p[5] >= car34)
                racesnd_set_voice_scaled(0x13, -p[8], 0x40, vol != 0 ? doppler : 0, vol, pan, player << 5);
        } else if (t3 > -1) {
            if (t3 >= entry[8]) {
                cand = -1;
            } else if (p[4] > entry[8]) {
                vol = ((entry[8] - t3) * vol) / (p[4] - t3);
            } else if (entry[9] - p[6] > entry[8]) {
                if (entry[9] - p[5] < entry[8])
                    vol = ((entry[9] - p[6] - entry[8]) * vol) / (p[5] - p[6]);
            } else {
                cand = -1;
            }
        }
    }
    if (cand < 0) {
        racesnd_stop_voice_slot(slot);
        return;
    }
    (&g_racesnd_voice_state)[slot] = 1;
    racesnd_set_voice_scaled(entry[4] + 0x14, cand, 0x40, vol != 0 ? doppler : 0, vol, pan, player << 5);
}

/* one candidate / one output entry of racesnd_find_nearest_world_sounds (0x28 bytes) */
typedef struct WorldSnd {
    float *obj;              /* world object (stride 0x60) */
    short *cfg;              /* its sound config record (stride 0x12) */
    int dist;                /* distance to the listener */
    int dist_sq;             /* output only */
    int rank;                /* output only: position in the list */
    float pos[3];
    int v20, v24;
} WorldSnd;
/* the output entry, in the data block: the i686 layout, its two pointers through the mirror on x86-64 (ptr64) */
typedef struct WorldSndRec {
    DFIELD(float *, obj);
    DFIELD(short *, cfg);
    int dist, dist_sq, rank;
    float pos[3];
    int v20, v24;
} WorldSndRec;

/* keeps the `count` (<= 2, the only value the game uses; the original's local table has two slots) world
   objects with a sound config that are nearest to the listener and copies them to 0x5cee08 (+player*0xc4);
   the count goes to 0x5cee04. ORIGINAL BUG: the entry fields +0x20/+0x24 (read later as zone numbers by
   racesnd_update_world_object_sound) are copied from two UNINITIALISED stack locals; they are 0 here.
   The value left in EAX is the index of the last object (0 when there is none); no caller uses it. */
/* 0x428290 */
int racesnd_find_nearest_world_sounds(int player, int count)
{
    WorldSnd best[2];
    WorldSndRec *out;
    float pos[3];
    float *obj;
    short *cfg;
    int n, idx, dist, i, j, k, ret;
    int g20 = 0, g24 = 0;      /* original: uninitialised stack locals */

    memset(best, 0, sizeof(best));
    for (i = 0; i < 2; i++) {
        best[i].obj = 0;
        best[i].dist = 100000;
    }
    n = g_obj_tbl_count;
    idx = 0;
    ret = n;
    while (--n != -1) {
        obj = (float *)(g_moving_objs + idx * PSIZE(MovingObj));
        if (*(void **)PSLOT(MovingObj, obj, 0x5c) != 0 && (cfg = (short *)(WSND_CFG + idx * 0x12), cfg[2] >= 0)) {
            pos[0] = obj[0];
            pos[1] = obj[1];
            pos[2] = obj[2];
            dist = racesnd_calc_distance((&g_racesnd_listener), pos);
            if (dist < cfg[0]) {
                for (j = 0; j < count; j++) {
                    if (dist < best[j].dist) {
                        for (k = count - 1; k > j; k--) {
                            best[k].obj = best[k - 1].obj;
                            best[k].cfg = best[k - 1].cfg;
                            best[k].dist = best[k - 1].dist;
                            best[k].pos[0] = best[k - 1].pos[0];
                            best[k].pos[1] = best[k - 1].pos[1];
                            best[k].pos[2] = best[k - 1].pos[2];
                            best[k].v20 = best[k - 1].v20;
                            best[k].v24 = best[k - 1].v24;
                        }
                        best[j].obj = obj;
                        best[j].cfg = cfg;
                        best[j].dist = dist;
                        best[j].pos[0] = pos[0];
                        best[j].pos[1] = pos[1];
                        best[j].pos[2] = pos[2];
                        best[j].v20 = g20;
                        best[j].v24 = g24;
                        break;
                    }
                }
            }
        }
        (*(int *)((char *)&DAT_005cee04 + player * 0xc4)) = 0;
        for (i = 0; i < count; i++) {
            out = ((WorldSndRec *)((char *)&DAT_005cee08 + player * 0xc4 + i * 0x28));
            if (best[i].obj != 0) {
                DPTR(float *, out->obj) = best[i].obj;
                DPTR(short *, out->cfg) = best[i].cfg;
                out->dist = best[i].dist;
                out->dist_sq = best[i].dist * best[i].dist;
                out->rank = i;
                out->pos[0] = best[i].pos[0];
                out->pos[1] = best[i].pos[1];
                out->pos[2] = best[i].pos[2];
                out->v20 = best[i].v20;
                out->v24 = best[i].v24;
                (*(int *)((char *)&DAT_005cee04 + player * 0xc4))++;
            }
        }
        ret = idx;
        idx++;
    }
    return ret;
}

/* simulated engine rpm of an AI car (state per car index at 0x5ced48, stride 0x1c); returns the gain 0..0x7f */
typedef struct AiRpm {
    int rpm, delta, hi, lim, timer, cnt, tick;
} AiRpm;

/* 0x428640 */
int racesnd_sim_ai_engine_rpm(int idx, Car *car)
{
    AiRpm *a = &(((AiRpm *)&g_airpm))[idx];
    int redline, v;

    if (a->rpm == 0) {
        a->rpm = 1000;
        a->hi = rand_step() % 2000 + 3000;
        a->lim = CINT(car->perf, 0x178) + rand_step() % 3000 - 2000;
        if (a->hi > a->lim)
            a->hi = a->lim - 1000;
        a->delta = -100;
        a->timer = idx * ((rand_step() & 7) + 4) + 6;
        a->cnt = 0;
        a->tick = g_frame_start - 0xc0 + rand_step() % 0x7c;
        v = a->rpm + a->delta;
        return (v * 0x7f) / (CINT(car->perf, 0x178) + 2000);
    }
    if (a->timer == 0) {
        if (a->tick >= g_frame_tick) {
            v = a->rpm + a->delta;
            if (v > a->lim && a->delta > 0) {
                a->delta = -100;
                a->rpm = a->lim;
                a->cnt++;
                a->lim = CINT(car->perf, 0x178) + rand_step() % 3000 - 2000;
                if (a->hi > a->lim)
                    a->hi = a->lim - 1000;
                if ((rand_step() & 1) + 1 < (unsigned int)a->cnt) {
                    a->timer = rand_step() % 0x14 + 0x18;
                    a->cnt = 0;
                }
            } else if (v < a->hi && a->delta <= 0) {
                a->delta = rand_step() % 300 + 200;
            }
            redline = CINT(car->perf, 0x178);
            a->rpm = v;
            return (v * 0x7f) / (redline + 2000);
        }
        v = a->rpm + a->delta;
        if (v > a->lim && a->delta > 0)
            a->delta = -100;
        if (v < 1000 && a->delta <= 0)
            a->delta = 0;
        redline = CINT(car->perf, 0x178);
        a->rpm = v;
        return (v * 0x7f) / (redline + 2000);
    }
    v = a->rpm + a->delta;
    a->delta = -100;
    if (v < 1000 && a->delta < 0)
        a->delta = 0;
    redline = CINT(car->perf, 0x178);
    a->rpm = v;
    a->timer--;
    return (v * 0x7f) / (redline + 2000);
}


/* sound of one nearby opponent car of a player's view (entry = {car, ?, dist_sq, slot base, horn flag}):
   engine (rev from the AI rpm simulation or the car rpm), contact/surface events, siren or horn.
   ORIGINAL BUG: when the car's flag 0x10 is clear the engine sample is chosen by comparing the
   UNINITIALISED stack local that otherwise holds setup->car_index with DAT_00689fbc; that is never
   true in practice, so the sample is 0 here. */
/* 0x428c40 */
void racesnd_update_opponent_car_sound(int player, int *entry)
{
    char *car = *(char **)PSLOT_DATA(&entry[0]);
    int doppler, rev, sample, engine_slot, siren_slot, i, car_index;
    unsigned int pan;
    CC_F32 float speed;

    if (car == NULL)
        return;
    doppler = racesnd_calc_doppler_pitch((float *)(car + 8), (float *)(car + 0x14), LIS_VEL);
    if (doppler < 0)
        return;
    if (g_conntype == 1) {
        if (player != 0) {
            pan = 0xc000;
            engine_slot = entry[3] + 6;
            siren_slot = entry[3] + 2;
        } else {
            pan = 0x3fff;
            engine_slot = entry[3] + 4;
            siren_slot = entry[3];
        }
    } else {
        pan = racesnd_calc_pan_to_point((&g_racesnd_listener), (float *)(car + 8));
        engine_slot = entry[3] + 4;
        siren_slot = entry[3];
    }
    if (CINT(car, 0x1f8) & 0x10) {
        rev = 0x4a;
    } else if (g_frame_start > g_frame_tick && entry[3] < 3) {
        if (player == 0)
            rev = racesnd_sim_ai_engine_rpm(entry[3], (Car *)car);
        else
            rev = ((((AiRpm *)&g_airpm))[entry[3]].rpm * 0x7f) / (CINT(CPTR(car, 0x474), 0x178) + 2000);
    } else {
        if (g_frame_start - 0xc0 > g_frame_tick)
            rev = 0x40;
        else
            rev = (CINT(car, 0x4e0) * 0x7f) / (CINT(CPTR(car, 0x474), 0x178) + 2000);
        rev -= 10;
        if (rev < 0)
            rev = 0;
        if (rev > 0x7f)
            rev = 0x7f;
    }
    if (LIS_VEL != NULL) {
        speed = CFLT(car, 0x820) - CFLT(PL_CAR(player), 0x820);
        speed = (float)fabs(speed);
    } else {
        speed = CFLT(car, 0x824);
    }
    if (CINT(car, 0x1f8) & 0x10) {
        car_index = CINT(CPTR(car, 0x218), 0x14);
        if (car_index == 0x3c || car_index == 0x38 || car_index == 0x3e || car_index == 0x3d ||
            car_index == 0x3f || car_index == 0x40)
            sample = 0x4a;
        else
            sample = 1;
    } else {
        sample = 0;     /* original: uninitialised local == DAT_00689fbc ? 0x4a : 0 */
    }
    racesnd_update_opponent_engine(engine_slot, sample, rev, doppler, entry[2], pan, cc_fistp(speed * DAT_005922dd));
    (&g_racesnd_voice_state)[engine_slot] = 1;
    for (i = CINT(car, 0x83c) - 1; i >= 0; i--) {
        if (CINT(car, 0x844 + i * 0x18) > -1) {
            if (g_conntype == 1)
                engine_slot = (player != 0) ? entry[3] + 0x18 : entry[3] + 0x16;
            else
                engine_slot = entry[3] + 0x16;
            (&g_racesnd_voice_state)[engine_slot] = 1;
        } else {
            engine_slot = -1;
        }
        racesnd_update_opponent_surface_sound(engine_slot, CINT(car, 0x848 + i * 0x18), CINT(car, 0x84c + i * 0x18),
                                              CINT(car, 0x850 + i * 0x18), entry[2], pan);
    }
    if (CINT(car, 0x1f8) & 0x20) {
        if (siren_is_active(siren_slot) == 0)
            racesnd_stop_voice_slot(siren_slot + 0x1b);
        if (CINT(car, 0x6c4) & 0x10)
            racesnd_update_siren(siren_slot, pan, doppler, entry[2]);
        else
            siren_deactivate(siren_slot);
        sound_update_distance_sound(car, pan, doppler, entry[2], player);
        return;
    }
    if (siren_is_active(siren_slot) != 0)
        siren_deactivate(siren_slot);
    if (*(unsigned char *)(car + 0x456) != 0) {
        racesnd_update_opponent_horn(entry, pan, doppler, player);
        entry[4] = 1;
        return;
    }
    if (entry[4] != 0) {
        racesnd_stop_voice_slot((g_conntype == 1 && player != 0) ? entry[3] + 0x1d : entry[3] + 0x1b);
        entry[4] = 0;
    }
}

/* sound of the nearest listed object (entry = {obj, dist, dist_sq, slot}) */
/* 0x4290b0 */
void racesnd_update_listed_object_sound(int player, int *entry)
{
    char *obj = *(char **)PSLOT_DATA(&entry[0]);
    int doppler, pan;

    if (obj != NULL && CINT(obj, 0x330) != 0) {
        doppler = racesnd_calc_doppler_pitch((float *)(obj + 8), (float *)(obj + 0x14), LIS_VEL);
        if (doppler >= 0) {
            if (g_conntype == 1)
                pan = (player != 0) ? 0xc000 : 0x3fff;
            else
                pan = racesnd_calc_pan_to_point((&g_racesnd_listener), (float *)(obj + 8));
            racesnd_set_voice_by_distance(entry[3], 0x41, 0x40, doppler, entry[2], pan);
            (&g_racesnd_voice_state)[entry[3]] = 1;
        }
    }
}

/* picks the nearest of the listed objects (array 0x681dd4, count 0x681dd8) within distance 0x4b */
/* 0x429170 */
void racesnd_pick_nearest_listed_objects(int player, int count)
{
    struct { char *obj; int dist; } best[4];
    char *obj;
    int i, j, k, d, num;
    int *e;

    for (j = 0; j < 4; j++) {
        best[j].obj = NULL;
        best[j].dist = 100000;
    }
    for (i = 0; i < g_copter_count; i++) {
        obj = ((char **)&g_heli_cars)[i];
        d = racesnd_calc_distance((&g_racesnd_listener), (float *)(obj + 8));
        if (d < 0x4b) {
            for (j = 0; j < count; j++) {
                if (d < best[j].dist) {
                    for (k = count - 1; k > j; k--)
                        best[k] = best[k - 1];
                    best[j].obj = obj;
                    best[j].dist = d;
                    break;
                }
            }
        }
    }
    (*(int *)((char *)&DAT_005cedf0 + player * 0xc4)) = 0;
    num = 0;
    for (j = 0; j < count; j++) {
        e = ((int *)((char *)&DAT_005ced9c + player * 0xc4 + 0x58 + j * 16));
        if (best[j].obj == NULL)
            continue;
        *(char **)PSLOT_DATA(&e[0]) = best[j].obj;
        e[1] = best[j].dist;
        e[2] = best[j].dist * best[j].dist;
        e[3] = (player != 0) ? j + 0x26 : j + 0x25;
        (*(int *)((char *)&DAT_005cedf0 + player * 0xc4)) = ++num;
    }
}


/* pan (0..0xffff) of a world point against the listener axes */
/* 0x429350 */
int racesnd_calc_pan_to_point(float *listener, float *pos)
{
    float d[3];
    int x, y;

    d[0] = pos[0] - listener[0];
    d[1] = pos[1] - listener[1];
    d[2] = pos[2] - listener[2];
    x = cc_fistp(vec3_dot(d, listener + 3) * DAT_005922e1);
    y = cc_fistp(vec3_dot(d, listener + 9) * DAT_005922e1);
    if (g_mirror != 0)
        x = -x;
    return (snd_dispatch_by_octant(x >> 8, y >> 8) << 6) & 0xffff;
}

/* distance between two points rounded to an int */
/* 0x4293f0 */
int racesnd_calc_distance(float *a, float *b)
{
    return cc_fistp(vec3_distance(a, b));
}

/* cheap integer distance of an integer position to the listener plus pan/forward in 16.16 into out[2] */
/* 0x429420 */
int racesnd_calc_approx_dist_and_pan(float *listener, int *int_pos, int *out)
{
    int dx, dy, dz, d, q, r, v;
    float rel[3];

    dx = int_pos[0] - cc_fistp(listener[0] * DAT_005922e5);
    dy = int_pos[1] - cc_fistp(listener[1] * DAT_005922e5);
    dz = int_pos[2] - cc_fistp(listener[2] * DAT_005922e5);
    if (!(dx > 0)) dx = -dx;
    if (!(dy > 0)) dy = -dy;
    if (!(dz > 0)) dz = -dz;
    if (dx > dz)
        d = (dz >> 2) + dx;
    else
        d = (dx >> 2) + dz;
    if (dy > d)
        d = (d >> 2) + dy;
    else
        d = (dy >> 2) + d;
    rel[0] = int_pos[0] * DAT_005922e9 - listener[0];
    rel[1] = int_pos[1] * DAT_005922e9 - listener[1];
    rel[2] = int_pos[2] * DAT_005922e9 - listener[2];
    dx = cc_fistp(vec3_dot(rel, listener + 3) * DAT_005922e5);
    dy = cc_fistp(vec3_dot(rel, listener + 9) * DAT_005922e5);
    if (d == 0) {
        out[0] = 0;
        out[1] = 0;
        return d;
    }
    q = dx / d;
    r = dx % d;
    v = (int)(((long long)r << 16) / d) + (q << 16);
    if (v > 0x10000)
        out[0] = 0x10000;
    else if (v < -0x10000)
        out[0] = -0x10000;
    else
        out[0] = v;
    q = dy / d;
    r = dy % d;
    v = (int)(((long long)r << 16) / d) + (q << 16);
    if (v > 0x10000)
        out[1] = 0x10000;
    else if (v < -0x10000)
        out[1] = -0x10000;
    else
        out[1] = v;
    return d;
}

/* picks the `count` nearest opponent cars (within 0x4b) for the sound of one player's view */
/* 0x429650 */
void racesnd_pick_nearest_opponents(int player, int count)
{
    struct { char *car; int dist; } best[4];      /* {car, dist} */
    int i, j, k, d, num;
    char *car0 = PL_CAR(player);
    int *e;
    char *c;

    for (i = 0; i < 4; i++) {
        best[i].car = NULL;
        best[i].dist = 100000;
    }
    for (i = 0; i < g_all_car_count; i++) {
        c = ((char **)&g_car_ptrs_all)[i];
        if ((CINT(c, 0x1f8) & 4) != 0) {
            if (!(g_conntype > 1 && c != car0))
                continue;
        }
        if ((CINT(c, 0x5a8) & 1) != 0)
            continue;
        if (*((unsigned char *)c + 4) == 0)
            continue;
        d = racesnd_calc_distance((&g_racesnd_listener), (float *)(c + 8));
        if (d >= 0x4b)
            continue;
        for (j = 0; j < count; j++) {
            if (d < best[j].dist) {
                for (k = count - 1; k > j; k--) {
                    best[k].car = best[k - 1].car;
                    best[k].dist = best[k - 1].dist;
                }
                best[j].car = c;
                best[j].dist = d;
                break;
            }
        }
    }
    (*(int *)((char *)&DAT_005ced9c + player * 0xc4)) = 0;
    num = 0;
    for (j = 0; j < count; j++) {
        e = ((int *)((char *)&DAT_005ced9c + player * 0xc4 + 4 + j * 0x14));
        *(char **)PSLOT_DATA(&e[0]) = best[j].car;
        if (best[j].car == NULL) {
            if (siren_is_active(j) != 0)
                siren_deactivate(j);
            continue;
        }
        e[1] = best[j].dist;
        e[2] = best[j].dist * best[j].dist;
        e[3] = j;
        (*(int *)((char *)&DAT_005ced9c + player * 0xc4)) = ++num;
    }
}

/* empty in the original (it only reads car+0x5b0 without using it) */
/* 0x4298f0 */
void racesnd_noop(Car *car)
{
    (void)car;
}

/* starts the distance sound of a car chasing the camera target; returns `ret` when it started,
   else the (negative) doppler pitch */
/* 0x429910 */
int racesnd_start_car_distance_sound(Car *car, int ret)
{
    int slot = car->target->car_id;
    int doppler, pan, dist, dsq, lim;

    doppler = racesnd_calc_doppler_pitch((float *)((char *)car + 8), (float *)((char *)car + 0x14), LIS_VEL);
    if (doppler < 0)
        return doppler;
    if (g_conntype == 1)
        pan = (slot != 0) ? 0xc000 : 0x3fff;
    else
        pan = racesnd_calc_pan_to_point((&g_racesnd_listener), (float *)((char *)car + 8));
    dist = racesnd_calc_distance((&g_racesnd_listener), (float *)((char *)car + 8));
    dsq = dist * dist;
    lim = (g_net == 0) ? 0x15f9 : 10000;
    if (lim < dsq)
        dsq = (g_net == 0) ? 0x15f9 : 10000;
    sound_start_distance_sound(car, pan, doppler, dsq, slot);
    return ret;
}

/* impact sound of the car the camera follows; returns `ret` when played, else the target pointer */
/* 0x429a00 */
uintptr_t racesnd_play_car_impact_sound(Car *hit, int ret, unsigned int arg)
{
    Car *target = hit->target;
    int dist, dsq, lim;

    if (g_local_slot != target->car_id)
        return (uintptr_t)target;   /* the original leaves the target pointer in EAX; no caller uses it */
    if (g_conntype == 1)
        camera_copy_view_cache(0, (unsigned int *)(&g_racesnd_listener));
    dist = racesnd_calc_distance((&g_racesnd_listener), (float *)((char *)hit->target + 8));
    dsq = dist * dist;
    lim = (g_net == 0) ? 0x15f9 : 10000;
    if (lim < dsq)
        dsq = (g_net == 0) ? 0x15f9 : 10000;
    sound_start_impact_sound(0, arg, dsq);
    return ret;
}

/* updates all the sounds of one player's view: listener, own car, world objects, listed objects, opponents */
/* 0x429ac0 */
void racesnd_update_player_listener(int player, int max_voices)
{
    int i, sum;

    PL_CAR(player) = (char *)(&DAT_00661d08p)[player];
    camera_copy_view_cache(player, (unsigned int *)(&g_racesnd_listener));
    racesnd_get_listener_velocity(player, (&g_racesnd_listener), &LIS_VEL);
    racesnd_update_player_car(player);
    if (WSND_CFG != NULL) {
        racesnd_find_nearest_world_sounds(player, 2);
        for (i = 0; i < (*(int *)((char *)&DAT_005cee04 + player * 0xc4)); i++)
            racesnd_update_world_object_sound(player, ((int *)((char *)&DAT_005ced9c + player * 0xc4 + 0x6c + i * 0x28)));
    }
    racesnd_pick_nearest_listed_objects(player, 1);
    for (i = 0; i < (*(int *)((char *)&DAT_005cedf0 + player * 0xc4)); i++)
        racesnd_update_listed_object_sound(player, ((int *)((char *)&DAT_005ced9c + player * 0xc4 + 0x58 + i * 0x10)));
    racesnd_pick_nearest_opponents(player, max_voices);
    sum = 0;
    DAT_005cef90 = 0;
    for (i = 0; i < (*(int *)((char *)&DAT_005ced9c + player * 0xc4)); i++) {
        sum = DAT_005cef90 + (*(int *)((char *)&DAT_005ced9c + player * 0xc4 + 0xc + i * 0x14));
        DAT_005cef90 = sum;
    }
    for (i = 0; i < (*(int *)((char *)&DAT_005ced9c + player * 0xc4)); i++)
        racesnd_update_opponent_car_sound(player, ((int *)((char *)&DAT_005ced9c + player * 0xc4 + 4 + i * 0x14)));
}

/* per frame: mark voices stale, update the player view(s), stop what stayed stale */
/* 0x429ce0 */
void racesnd_update_frame(void)
{
    racesnd_mark_voices_stale();
    if (g_conntype == 1) {
        racesnd_update_player_listener(0, 2);
        racesnd_update_player_listener(1, 2);
    } else {
        racesnd_update_player_listener(0, 4);
    }
    racesnd_stop_stale_voices();
}
