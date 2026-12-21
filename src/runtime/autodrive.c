/* autodrive.c: the game's AI drives the player's car (spec A02). Compiled like the game code (nfs4.h); the game
   calls it from two places:
   - seg141 replay_record_player_input, after ctrlpoll_fetch_remote_state (autodrive_input): mode 2 writes the four
     bytes of the player's input ring there (steering, throttle, brake, command), so the car runs on the player's
     physics and the replay records the race as a person's;
   - seg036 carsetup_set_update_callbacks (autodrive_car_setup): mode 1 makes the player's car an AI racer.
   Modes (autodrive_set_mode): 0 off (default), 1 the car is an AI racer, 2 the AI plans and a controller drives.
   The platform sets it: headless NFS4H_AUTODRIVE and the script command autodrive (src/headless/headless.c); SDL
   [SDL] AutoDrive (src/platform/sdl_plat.c). Never in a network game (g_conntype != 0, which also leaves split screen
   out) nor while a replay plays (the input then comes from the replay).
   The probe (headless NFS4H_AUTODRIVE_PROBE=1, spec A02 T01, docs/autodrive-probe.md) runs the plan on
   the player's car without acting and logs it; =2 also steers right, to see the sign of the steering. */
#include "nfs4.h"
#include "autodrive.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define CAR_SIZE 0xad4

static volatile int ad_mode;    /* the mode now; set by the platform's threads, read by the game's */
static volatile int ad_cfg;     /* the configured mode: ad_mode at the start of every race */
static volatile int ad_req;     /* Pause/Break (autodrive_toggle): done at the player's next tick */
static int ad_probe;
static Car *ad_car;
static int ad_last_tick = -1;
static int ad_ticks;
static unsigned char ad_before[CAR_SIZE], ad_after[CAR_SIZE];
static unsigned char ad_written[CAR_SIZE];  /* 1: the plan wrote the byte (kept), 2: wrote it outside the AI block */
static int ad_lcg_changes;
/* the plan's own AI block (ad_ai) and the game's, kept aside while the plan runs (ad_game): the game itself uses
   parts of a racer's AI block on the player's car (aicop_update_car, from input_apply_state_to_car, keeps the
   player's state at +0x688 = 1 and reads it as a cop's state; the plan's state 4 there is "the cop caught its
   target"), so the plan never leaves its values in the car */
static Car ad_ai, ad_game;
static int ad_guard_logged;
static int ad_last_node, ad_prog, ad_best_prog, ad_best_tick, ad_armed, ad_cmd_sent, ad_respawns;

static int ad_finished, ad_impacts;
static double ad_prev_spd;

/* the controller of mode 2: tunable without a rebuild (autodrive_tune: headless NFS4H_AUTODRIVE_TUNE, SDL
   [SDL] AutoDriveTune, "name=value;name=value"). Speeds in the unit of Car.speed (the track is in metres and a
   simulation tick is 1/64 s: about m/s) */
static struct { const char *name; double v; } ad_tune[] = {
    {"steer", 3.0},     /* degrees of heading error for full lock (20 at first: the car ran wide in every curve) */
    {"scale", 1.0},     /* of the plan's target speed */
    {"min", 8.0},       /* the target speed never goes below this */
    {"errslow", 15.0},  /* degrees of heading error above which the target speed drops */
    {"band", 1.0},      /* above the target by this much before braking */
    {"stuck", 320.0},   /* simulation ticks (64 a second) without progress before a reposition */
    {"lat", 0.0},       /* lateral acceleration in the curves (speed^2 * curvature); 0: no curve limit */
    {"decel", 8.0},     /* braking deceleration to reach the speed of a curve ahead */
    {"look", 150.0},    /* most track nodes looked at ahead for curves */
};
#define AD_STEER_FULL   ad_tune[0].v
#define AD_SPEED_SCALE  ad_tune[1].v
#define AD_SPEED_MIN    ad_tune[2].v
#define AD_ERR_SLOW     ad_tune[3].v
#define AD_BRAKE_BAND   ad_tune[4].v
#define AD_STUCK_TICKS  ((int)ad_tune[5].v)
#define AD_LAT          ad_tune[6].v
#define AD_DECEL        ad_tune[7].v
#define AD_LOOK         ((int)ad_tune[8].v)

/* "name=value;..." (no C library: the game's has state, spec AGENTS) */
void autodrive_tune(const char *spec)
{
    char name[16];
    double v, frac;
    int i, n, neg;

    while (spec != NULL && *spec != '\0') {
        for (n = 0; *spec != '\0' && *spec != '=' && *spec != ';' && n < 15; spec++)
            if (*spec != ' ')
                name[n++] = *spec;
        name[n] = '\0';
        v = 0.0;
        if (*spec == '=') {
            spec++;
            neg = *spec == '-';
            if (neg)
                spec++;
            for (; *spec >= '0' && *spec <= '9'; spec++)
                v = v * 10.0 + (*spec - '0');
            if (*spec == '.')
                for (spec++, frac = 0.1; *spec >= '0' && *spec <= '9'; spec++, frac *= 0.1)
                    v += (*spec - '0') * frac;
            if (neg)
                v = -v;
        }
        while (*spec != '\0' && *spec != ';')
            spec++;
        if (*spec == ';')
            spec++;
        for (i = 0; i < (int)(sizeof(ad_tune) / sizeof(ad_tune[0])); i++)
            if (strcmp(ad_tune[i].name, name) == 0) {
                ad_tune[i].v = v;
                autodrive_log("autodrive: tune %s = %.3f", name, v);
            }
    }
}

void autodrive_set_probe(int on)
{
    ad_probe = on;
}

void autodrive_set_mode(int mode)
{
    if (mode < 0 || mode > 2)
        mode = 0;
    if (mode != ad_mode)
        autodrive_log("autodrive: mode %d -> %d", ad_mode, mode);
    ad_cfg = mode;
    ad_mode = mode;
}

void autodrive_toggle(void)
{
    ad_req = 1;
}

int autodrive_get_mode(void)
{
    return ad_mode;
}

/* the player's car when the AI may drive it: single race (no network, no split screen), recording (not a replay
   playing back), player 0, not a police car (spec R10b T02: the plan is the racer's, airace_update_car, and reads the
   cop group of +0x5b4, which the player's police car of Hot Pursuit does not have) */
static Car *ad_player_car(int player)
{
    static Car *cop_logged;
    Car *car;

    if (g_conntype != 0 || (g_playback_mode != 0 && g_playback_mode != 1))
        return NULL;
    car = g_car_ptrs_setup_racers[player];
    if (car == NULL || car != g_car_ptrs_all[g_local_slot])
        return NULL;
    if ((car->flags & 0x20) != 0) {             /* a cop (carsetup_register_car) */
        if (cop_logged != car)
            autodrive_log("autodrive: the player's car is a police car: the player drives");
        cop_logged = car;
        return NULL;
    }
    cop_logged = NULL;
    return car;
}

/* the AI block of the car: what aitrack_reset_car_state clears, without the network sync state (0x778..0x804) */
static int ad_ai_byte(int off)
{
    return (off >= 0x5a8 && off < 0x778) || (off >= 0x804 && off < 0x840);
}

static void ad_copy_ai(Car *dst, const Car *src)
{
    memcpy((char *)dst + 0x5a8, (const char *)src + 0x5a8, 0x778 - 0x5a8);
    memcpy((char *)dst + 0x804, (const char *)src + 0x804, 0x840 - 0x804);
    {
        /* x86-64 with the layout (spec R09b): the pointers of the AI block live in the car's pointer block, out of
           the bytes copied above: copied one by one (0x804..0x840 has none) */
        static const unsigned short slots[] = {0x5b0, 0x5b4, 0x66c, 0x67c, 0x680, 0x6e8, 0x764, 0x774};
        unsigned int k;

        for (k = 0; k < sizeof(slots) / sizeof(slots[0]); k++)
            *(void **)PSLOT_RT(Car, dst, slots[k]) = *(void **)PSLOT_RT(Car, (Car *)src, slots[k]);
    }
}

static void ad_dump_written(const char *why)
{
    char line[600];
    int off, start, kind, n = 0, len = 0;

    autodrive_log("probe: %s: bytes written by the plan in %d ticks (lcg changed in %d):", why, ad_ticks,
                  ad_lcg_changes);
    for (off = 0; off < CAR_SIZE; ) {
        if (ad_written[off] == 0) {
            off++;
            continue;
        }
        kind = ad_written[off];
        start = off;
        while (off < CAR_SIZE && ad_written[off] == kind)
            off++;
        len += sprintf(line + len, " %s%x-%x", kind == 2 ? "OUT:" : "", start, off - 1);
        if (++n == 8) {
            autodrive_log("probe:  %s", line);
            n = len = 0;
        }
    }
    if (n != 0)
        autodrive_log("probe:  %s", line);
}

static void ad_start(Car *car)
{
    unsigned int flags = car->flags;

    if (ad_car != NULL && ad_ticks != 0 && ad_probe)
        ad_dump_written("race end");
    ad_car = car;
    ad_ticks = 0;
    ad_lcg_changes = 0;
    ad_guard_logged = 0;
    ad_last_node = car->track_pos.node;
    ad_prog = ad_best_prog = 0;
    ad_best_tick = g_frame_tick;
    ad_armed = 0;
    ad_cmd_sent = 0;
    ad_respawns = 0;
    ad_finished = 0;
    ad_impacts = 0;
    ad_prev_spd = 0.0;
    memset(ad_written, 0, sizeof(ad_written));
    /* the AI parameters of the car (aidrv_init_car_params skips the human racers: flags & 4) */
    car->flags &= ~4u;
    aidrv_init_car_params(car);
    car->flags = flags;
    ad_copy_ai(&ad_ai, car);
    autodrive_log("autodrive: race start, mode %d%s, car %d racer %d flags %x node %d", ad_mode,
                  ad_probe ? " (probe)" : "", car->car_id, car->racer_index, car->flags, car->track_pos.node);
}

/* the AI plan of a racer on the player's car (docs/autodrive-probe.md): state machine, lane and target speed, lateral ramp and the
   steering target of the AI physics. The game's random generator is kept as it was (D8); the plan's own respawns
   (stuck timer, hit count, invalid lane) are kept from firing: the car is repositioned through the input ring
   instead (ad_drive); a byte of the car written outside the AI block is put back. */
static Vec3f ad_plan(Car *car)
{
    unsigned int lcg = g_lcg_state, prod = g_rand_prod;
    unsigned int flags = car->flags;
    Vec3f v;
    int off;

    /* the flags of an AI racer while the plan runs (carsetup, kind & 2): 1 racer, 2 AI, 8 AI racer, not 4 (human).
       Not only a choice: with flags & 4 the lane clamp of airace_scan_segments_ahead loops forever (the game's
       own bug; an AI racer never takes that path) */
    car->flags = (flags & ~4u) | 0xb;
    /* the plan's AI block in, with the fields the game keeps for every car (carupd_update_race_state) */
    ad_copy_ai(&ad_game, car);
    ad_copy_ai(car, &ad_ai);
    car->lane_center = ad_game.lane_center;
    car->lateral_pos = ad_game.lateral_pos;
    car->speed = ad_game.speed;
    car->abs_speed = ad_game.abs_speed;
    car->stuck_time = g_frame_tick;
    if (car->hit_count > 8)
        car->hit_count = 8;
    if (car->unk_838 > 1000)
        car->unk_838 = 1000;
    memcpy(ad_before, car, CAR_SIZE);
    airace_update_car((unsigned int *)car);
    aiphys_ramp_lateral_target(car, 0.2f);
    v = aitrack_get_steer_target_vector(car);
    memcpy(ad_after, car, CAR_SIZE);
    car->flags = flags;
    ((Car *)ad_after)->flags = ((Car *)ad_before)->flags;
    ad_copy_ai(&ad_ai, car);
    ad_copy_ai(car, &ad_game);
    if (g_lcg_state != lcg)
        ad_lcg_changes++;
    g_lcg_state = lcg;
    g_rand_prod = prod;
    for (off = 0; off < CAR_SIZE; off++) {
        if (ad_before[off] == ad_after[off])
            continue;
        if (ad_ai_byte(off)) {
            if (ad_written[off] == 0)
                ad_written[off] = 1;
        } else {
            ad_written[off] = 2;
            ((unsigned char *)car)[off] = ad_before[off];
            if (!ad_guard_logged) {
                ad_guard_logged = 1;
                autodrive_log("autodrive: the plan wrote byte %x of the car outside the AI block (put back)", off);
            }
        }
    }
    ad_ticks++;
    return v;
}

/* heading error in degrees: the steering target in the car's frame (right = heading_basis[0..2], forward =
   heading_basis[6..8]); positive = to the right, where a positive steering byte turns (docs/autodrive-probe.md) */
static double ad_heading_error(Car *car, Vec3f v)
{
    double ex, ez;

    ex = v.x * car->heading_basis[0] + v.y * car->heading_basis[1] + v.z * car->heading_basis[2];
    ez = v.x * car->heading_basis[6] + v.y * car->heading_basis[7] + v.z * car->heading_basis[8];
    return math_atan2((float)ex, (float)ez) * 57.29578;
}

static void ad_log_plan(Car *car, Vec3f v, double err)
{
    Car *a = &ad_ai;

    autodrive_log("autodrive: tick %d lap %d node %d/%d st %d fl %02x/%02x lane %d pos %.2f lat %.2f>%.2f tspd %.2f spd %.2f "
                  "tgt %.1f %.1f %.1f err %.1f gear %d rs %d in %d/%d/%d/%02x", g_frame_tick, car->lap, car->track_pos.node,
                  car->node, a->cop_ai_state, a->ai_flags & 0xff, (a->ai_flags >> 8) & 0xff, car->lane_center,
                  car->lateral_pos, a->lateral_cur, a->target_lateral, a->target_speed, car->speed, v.x, v.y, v.z, err,
                  car->gear, car->race_state, (signed char)g_remote_in, g_in_byte0, g_in_byte1, g_in_cmd);
}

static void ad_probe_tick(Car *car)
{
    Vec3f v = ad_plan(car);

    if ((ad_ticks % 640) == 0)
        ad_dump_written("so far");
    if ((g_frame_tick & 31) == 0)
        ad_log_plan(car, v, ad_heading_error(car, v));
}

static int ad_clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

/* the speed the curves ahead allow: for each track node ahead (in the race's direction) its curvature from the
   change of the road's heading over +-2 nodes, the speed cc_sqrt(lat / curvature) there, and the speed from which the
   car can brake to it over the distance to it */
static double ad_curve_speed(Car *car)
{
    int n = g_track_node_count, dir = g_reverse_dir ? -1 : 1, j, a, b;
    int node = car->track_pos.node;
    double limit = 1e9, dist = 0.0, dx, dz, ha, hb, dh, seg, k, v;
    TrackNode *p, *q;

    if (AD_LAT <= 0.0 || n <= 0)
        return limit;
    for (j = 1; j <= AD_LOOK; j++) {
        p = &g_track_nodes[(node + dir * (j - 1) + 4 * n) % n];
        q = &g_track_nodes[(node + dir * j + 4 * n) % n];
        dx = q->pos[0] - p->pos[0];
        dz = q->pos[2] - p->pos[2];
        dist += cc_sqrt(dx * dx + dz * dz);
        a = (node + dir * (j - 2) + 4 * n) % n;
        b = (node + dir * (j + 2) + 4 * n) % n;
        ha = math_atan2(g_track_nodes[a].forward[0], g_track_nodes[a].forward[2]);
        hb = math_atan2(g_track_nodes[b].forward[0], g_track_nodes[b].forward[2]);
        dh = fabs(hb - ha);
        if (dh > 3.14159265)
            dh = 6.28318531 - dh;
        dx = g_track_nodes[b].pos[0] - g_track_nodes[a].pos[0];
        dz = g_track_nodes[b].pos[2] - g_track_nodes[a].pos[2];
        seg = cc_sqrt(dx * dx + dz * dz);
        if (seg < 0.5 || dh < 1e-4)
            continue;
        k = dh / seg;                           /* curvature, 1/m */
        v = cc_sqrt(AD_LAT / k);
        v = cc_sqrt(v * v + 2.0 * AD_DECEL * dist);
        if (v < limit)
            limit = v;
    }
    return limit;
}

/* a summary of the race, at the player's finish (race_state 3): for tuning and for the user's runs */
static void ad_track_race(Car *car, double spd)
{
    if (ad_prev_spd - spd > 0.6)            /* a drop no brake gives in one tick (~38 m/s^2): a scrape or a hit */
        ad_impacts++;
    ad_prev_spd = spd;
    if (!ad_finished && car->race_state == 3) {
        ad_finished = 1;
        autodrive_log("autodrive: finish at tick %d (%.1f s), %d reposition(s), %d speed drop(s)", g_frame_tick,
                      (g_frame_tick - g_frame_start) / 64.0, ad_respawns, ad_impacts);
    }
}

/* mode 2: the plan, then a controller that writes the four bytes of the input ring (docs/autodrive-probe.md): steering
   proportional to the heading error, throttle and brake from the difference between the plan's target speed and
   the car's speed, the command byte 2 (reposition, the game's own) when the car makes no progress */
static void ad_drive(Car *car)
{
    Vec3f v = ad_plan(car);
    double err = ad_heading_error(car, v);
    double tspd, spd, d;
    int steer, thr = 0, brk = 0, cmd = 0, off;

    /* steering: full lock at AD_STEER_FULL degrees of error */
    steer = (int)(err * (127.0 / AD_STEER_FULL));
    steer = ad_clamp(steer, -127, 127);
    /* speed: the target of the plan (signed by direction), less where the heading is far off */
    tspd = fabs(ad_ai.target_speed) * AD_SPEED_SCALE;
    d = ad_curve_speed(car);
    if (d < tspd)
        tspd = d;
    if (fabs(err) > AD_ERR_SLOW)
        tspd = tspd * AD_ERR_SLOW / fabs(err);
    if (tspd < AD_SPEED_MIN)
        tspd = AD_SPEED_MIN;
    spd = car->speed;
    d = tspd - spd;
    if (g_net_sync_on == 0) {
        /* the start countdown: no throttle until the go (sim_run_tick sets g_net_sync_on) */
    } else if (d > 0.0) {
        thr = d > 2.0 ? 255 : 128 + (int)(d * 63.5);
    } else if (d < -AD_BRAKE_BAND) {
        brk = ad_clamp((int)((-d - AD_BRAKE_BAND) * 40.0), 0, 255);
    }
    ad_track_race(car, spd);
    /* progress: track nodes gone forward (in the race's direction) since the start; armed when the car first
       moves (not in the start countdown), off once the car finished (race_state 0 in the race, 3 at the finish);
       no new best for AD_STUCK_TICKS -> reposition */
    off = car->track_pos.node - ad_last_node;
    ad_last_node = car->track_pos.node;
    if (off > g_track_node_count / 2)
        off -= g_track_node_count;
    else if (off < -g_track_node_count / 2)
        off += g_track_node_count;
    ad_prog += g_reverse_dir ? -off : off;
    if (!ad_armed && fabs(spd) > 2.0)
        ad_armed = 1;
    if (!ad_armed || ad_prog > ad_best_prog || car->race_state != 0) {     /* race_state 3: finished */
        if (ad_prog > ad_best_prog)
            ad_best_prog = ad_prog;
        ad_best_tick = g_frame_tick;
    } else if (g_frame_tick - ad_best_tick > AD_STUCK_TICKS) {
        cmd = 2;
        ad_best_tick = g_frame_tick;
        ad_respawns++;
        autodrive_log("autodrive: no progress at node %d (progress %d): reposition (%d)", car->track_pos.node,
                      ad_best_prog, ad_respawns);
    }
    if (ad_cmd_sent) {          /* a command counts once per press: 0 between two (ctrlpoll_fetch_remote_state) */
        cmd = 0;
        ad_cmd_sent = 0;
    } else if (cmd != 0) {
        ad_cmd_sent = 1;
    }
    g_remote_in = (unsigned char)(signed char)steer;
    g_in_byte0 = (unsigned char)thr;
    g_in_byte1 = (unsigned char)brk;
    g_in_cmd = (unsigned char)cmd;
    if ((g_frame_tick & 63) == 0)
        ad_log_plan(car, v, err);
}

static void ad_make_ai(Car *car);

void autodrive_input(int player)
{
    Car *car;

    if (!ad_probe && ad_mode != 2 && !ad_req)
        return;
    car = ad_player_car(player);
    if (car == NULL)
        return;
    if (ad_mode == 1)           /* the AI's car: its input callback (ad_ai_input) takes the key's request. Not
                                   reached today (mode 1 clears the replay callback, the only way here), kept so */
        return;
    if (ad_req) {               /* Pause/Break: off, or on with the configured mode (else 2) */
        ad_req = 0;
        if (ad_mode == 2) {
            ad_mode = 0;
            autodrive_log("autodrive: off at tick %d, the player drives", g_frame_tick);
            return;             /* this tick's bytes are the player's already */
        }
        if (ad_cfg == 1) {
            ad_mode = 1;
            ad_make_ai(car);    /* from the next tick */
            return;
        }
        ad_mode = 2;
        ad_car = NULL;          /* a fresh start of the plan */
        autodrive_log("autodrive: mode 2 on at tick %d", g_frame_tick);
    }
    if (!ad_probe && ad_mode != 2)
        return;
    if (car != ad_car || g_frame_tick < ad_last_tick)
        ad_start(car);
    if (g_frame_tick == ad_last_tick)
        return;
    ad_last_tick = g_frame_tick;
    if (ad_probe) {
        ad_probe_tick(car);
        if (ad_probe == 2 && g_frame_tick > 600)
            g_remote_in = 100;      /* probe of the steering sign */
        return;
    }
    ad_drive(car);
}

/* mode 1 (docs/autodrive-probe.md): the player's car becomes an AI racer, as carsetup makes one (kind & 2) and as
   aicop_swap_player_cop hands a car between the player and the AI: flags 1|2|8 without 4 (cardyn_step_physics
   then runs the AI physics, aiphys_step_car), the AI's input callback (carupd_call_input_callback reads it every
   tick), no replay callback, the AI lists and the AI parameters. The player's input, and with it the replay of
   the player's car, stops (input_apply_state_to_car no longer runs). */
static void ad_list_add(Car **list, int *count, Car *car)
{
    int i;

    for (i = 0; i < *count; i++)
        if (list[i] == car)
            return;
    list[(*count)++] = car;
}

static void ad_list_remove(Car **list, int *count, Car *car)
{
    int i, j;

    for (i = j = 0; i < *count; i++)
        if (list[i] != car)
            list[j++] = list[i];
    for (i = j; i < *count; i++)
        list[i] = NULL;
    *count = j;
}

static void ad_make_player(Car *car);

/* the input callback of the player's car in mode 1: the AI's (airace_update_car), or the player's again after
   Pause/Break */
static void ad_ai_input(Car *car)
{
    if (ad_req) {
        ad_req = 0;
        ad_make_player(car);
        ad_mode = 0;
        input_apply_state_to_car(car);
        return;
    }
    airace_update_car((unsigned int *)car);
}

static void ad_make_ai(Car *car)
{
    car->flags = (car->flags & ~4u) | 0xb;
    car->callbacks[1] = NULL;
    car->callbacks[2] = (void *)ad_ai_input;    /* carupd_call_input_callback: the car in EAX, as watcall */
    ad_list_add(g_car_ptrs_ai, &g_cops_a, car);
    ad_list_add(g_car_ptrs_ai_racers, &g_ai_racer_count, car);
    aidrv_init_car_params(car);
    autodrive_log("autodrive: car %d is an AI racer (flags %x; %d AI cars, %d AI racers)", car->car_id, car->flags,
                  g_cops_a, g_ai_racer_count);
}

/* the way back (spec A02 T05: the key hands the car back in the middle of a race) */
static void ad_make_player(Car *car)
{
    car->flags = (car->flags & ~0xau) | 5;
    car->callbacks[1] = (void *)(uintptr_t)replay_process_car;
    car->callbacks[2] = (void *)(uintptr_t)input_apply_state_to_car;
    ad_list_remove(g_car_ptrs_ai, &g_cops_a, car);
    ad_list_remove(g_car_ptrs_ai_racers, &g_ai_racer_count, car);
    autodrive_log("autodrive: car %d is the player's again (flags %x)", car->car_id, car->flags);
}

/* seg036 carsetup_set_update_callbacks, at its end: every car of the race is registered, loaded and has its AI
   state reset (aitrack_init_car) by then. Every race starts in the configured mode. */
void autodrive_car_setup(void *carp)
{
    Car *car = (Car *)carp;

    if (car != g_car_ptrs_all[g_local_slot] || car->racer_index != 0)
        return;
    ad_mode = ad_cfg;
    ad_req = 0;
    ad_car = NULL;
    if (ad_mode != 1 || g_conntype != 0 || (g_playback_mode != 0 && g_playback_mode != 1))
        return;
    ad_make_ai(car);
}
