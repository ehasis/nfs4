/* quickrace.c: a race straight from the command line, without the menus (spec A13). Compiled like the game code
   (nfs4.h). The game calls it from:
   - seg130 main_parse_command_line (quickrace_parse), in place of the switches of the original (-PatchRestart, that
     nothing read, and -D3D<n>, the monitor, which [NFS4] ThrashDriver=name@n also sets);
   - seg129 main_run_app_loop (quickrace_start), which then starts in the race state and not in the front end.
   What is not given has a fixed default, not the player's last choice in the menus: the same command makes the same
   race for everybody. Controls, video and sound stay the player's.
   The race is "active" from quickrace_start until the front end opens (quickrace_front_end): until then neither the
   options (seg103 game_save_config_file) nor the records and unlocks (seg089 fe_process_race_results) are written,
   and there the player's choices come back. The replay and the ghost are written, as after any race. */
#include "nfs4.h"
#include "quickrace.h"
#include "autodrive.h"
#include "sdl_plat.h"            /* sdlp_log, sdlw_console */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* what built the game, for the summary (no version: the builds are reproducible) */
#if defined(__aarch64__)
#define QR_ARCH "arm64"
#else
#define QR_ARCH "x86-64"
#endif
#ifdef CC_X87
#define QR_FLOAT "x87"
#else
#define QR_FLOAT "sse"
#endif
#ifdef _WIN32
#define QR_SYSTEM "windows"
#else
#define QR_SYSTEM "linux"
#endif
#ifdef __clang__
#define QR_BUILD QR_SYSTEM " " QR_ARCH " " QR_FLOAT " clang"
#else
#define QR_BUILD QR_SYSTEM " " QR_ARCH " " QR_FLOAT " gcc"
#endif

#define QR_EXIT_USAGE 2         /* the exit code of a wrong argument */
#define QR_EXIT_OUTPUT 3        /* a file asked for (--shot, --summary) could not be written */
#define QR_EXIT_FATAL 4         /* the game stopped with its abort message (a crash, a fatal error) */
#define QR_SHOTS 32

static struct {
    int race;                   /* --race */
    int list;                   /* --list */
    int seed;
    int autopilot;
    int exit;                   /* --exit */
    int track, laps, reverse, mirror, night, weather;
    int color, color2;          /* paint of the car (of the second player's), from 0 */
    int pursuit;                /* --pursuit: g_pursuit + 1, 0: single race */
    int split;                  /* --split: two players */
    int manual;                 /* --manual: gears */
    int grid;                   /* an option of the opponents was given */
    int opponents, traffic, difficulty;
    int opponent_class;         /* g_opt_d04: 0 any, 1..4 */
    int ticks;                  /* --ticks, 0: none */
    const char *summary;        /* --summary */
    int nshots;
    struct { int tick; const char *path; int taken; } shots[QR_SHOTS];     /* taken: the tick of the frame, -1 not yet */
    int node;                   /* --node, -1: the start line */
    int camera;                 /* --camera: a camera mode (seg030), 0: the player's */
    const char *car, *car2, *opponent_car;     /* folder or id: known only once the car database is loaded */
} qr;
static int qr_code;             /* quickrace_exit_code */
static int qr_active;           /* quickrace_active */
static int qr_ended;            /* the summary of this race is taken */
static int qr_failed;           /* the race could not run as asked: the game ends (quickrace_exits) */
static int qr_autopilot_before;
/* the block of options (seg103) as the player has it */
#define QR_BLOCK 0x18a4
static unsigned char qr_block[QR_BLOCK];

typedef struct QrOption {
    const char *name;           /* after the two dashes */
    const char *arg;            /* the argument in the help, NULL: none */
    int *flag;                  /* without argument: set to 1 */
    int (*set)(const struct QrOption *o, const char *v);        /* with argument: 0 (and its message) when wrong */
    const char *help;
} QrOption;

void quickrace_error(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    sdlw_console();
    fprintf(stderr, "nfs4: %s\n", buf);
    fflush(stderr);
    sdlp_log("quickrace: %s", buf);
}

/* the whole text as a number of min..max */
static int qr_number(const QrOption *o, const char *v, int min, int max, int *out)
{
    char *end;
    long long n = strtoll(v, &end, 10);

    if (*v == 0 || *end != 0 || n < min || n > max) {
        quickrace_error("--%s %s: a number from %d to %d is needed", o->name, v, min, max);
        return 0;
    }
    *out = (int)n;
    return 1;
}

static int qr_set_seed(const QrOption *o, const char *v)
{
    return qr_number(o, v, 0, 0x7fffffff, &qr.seed);
}

#define QR_TRACKS 19
#define QR_CAR_IDS 50           /* the built-in cars: g_cardb_id_to_index */

/* one of the names (any case) or its number from 0 */
static int qr_name(const QrOption *o, const char *v, const char *const *names, int count, int *out)
{
    char list[400];
    char *end;
    long long n = strtoll(v, &end, 10);
    int i, len = 0;

    for (i = 0; i < count; i++)
        if (nfs4_stricmp(names[i], v) == 0 || (*v != 0 && *end == 0 && n == i)) {
            *out = i;
            return 1;
        }
    list[0] = 0;
    for (i = 0; i < count && len < (int)sizeof(list) - 40; i++)
        len += snprintf(list + len, sizeof(list) - len, "%s%d %s", i ? ", " : "", i, names[i]);
    quickrace_error("--%s %s: one of %s", o->name, v, list);
    return 0;
}

static int qr_set_track(const QrOption *o, const char *v)
{
    const char *names[QR_TRACKS];
    int i;

    for (i = 0; i < QR_TRACKS; i++)
        names[i] = gamedata_get_track_dir_name(i);
    return qr_name(o, v, names, QR_TRACKS, &qr.track);
}

static int qr_set_car(const QrOption *o, const char *v)
{
    if (strcmp(o->name, "car") == 0) {
        qr.car = v;
    } else if (strcmp(o->name, "car2") == 0) {
        qr.car2 = v;
    } else {
        qr.opponent_car = v;
        qr.grid = 1;
    }
    return 1;
}

static int qr_set_class(const QrOption *o, const char *v)
{
    static const char *const names[] = {"any", "AAA", "AA", "A", "B"};

    qr.grid = 1;
    return qr_name(o, v, names, 5, &qr.opponent_class);
}

static int qr_set_difficulty(const QrOption *o, const char *v)
{
    static const char *const names[] = {"beginner", "intermediate", "expert"};

    qr.grid = 1;
    return qr_name(o, v, names, 3, &qr.difficulty);
}

static int qr_set_pursuit(const QrOption *o, const char *v)
{
    static const char *const names[] = {"classic", "getaway", "timetrap"};

    if (qr_name(o, v, names, 3, &qr.pursuit) == 0)
        return 0;
    qr.pursuit++;
    return 1;
}

static int qr_set_camera(const QrOption *o, const char *v)
{
    /* the numbers are the camera modes of the game (seg030) */
    static const char *const names[] = {"player", "incar", "bumper", "chase", "near", "high", "low"};

    return qr_name(o, v, names, 7, &qr.camera);
}

static int qr_set_color(const QrOption *o, const char *v)     { return qr_number(o, v, 0, 15, &qr.color); }
static int qr_set_laps(const QrOption *o, const char *v)      { return qr_number(o, v, 1, 8, &qr.laps); }
static int qr_set_color2(const QrOption *o, const char *v)    { return qr_number(o, v, 0, 15, &qr.color2); }

static int qr_set_opponents(const QrOption *o, const char *v)
{
    qr.grid = 1;
    return qr_number(o, v, 0, 7, &qr.opponents);
}

static int qr_set_node(const QrOption *o, const char *v)      { return qr_number(o, v, 0, 9999, &qr.node); }

static int qr_set_ticks(const QrOption *o, const char *v)     { return qr_number(o, v, 1, 0x7fffffff, &qr.ticks); }

static int qr_set_summary(const QrOption *o, const char *v)
{
    (void)o;
    qr.summary = v;
    return 1;
}

static int qr_set_shot(const QrOption *o, const char *v)
{
    char *end;
    long long n = strtoll(v, &end, 10);

    if (end == v || *end != ':' || end[1] == 0 || n < 0 || n > 0x7fffffff) {
        quickrace_error("--%s %s: TICK:FILE is needed, as 600:frame.png", o->name, v);
        return 0;
    }
    if (qr.nshots == QR_SHOTS) {
        quickrace_error("--%s: at most %d", o->name, QR_SHOTS);
        return 0;
    }
    qr.shots[qr.nshots].tick = (int)n;
    qr.shots[qr.nshots].path = end + 1;
    qr.shots[qr.nshots++].taken = -1;
    return 1;
}

static const QrOption qr_options[] = {
    {"list", NULL, &qr.list, NULL, "the tracks and the cars (number and name), and nothing else"},
    {"race", NULL, &qr.race, NULL, "start in a race; every option below needs it"},
    {"track", "NAME", NULL, qr_set_track, "name or number of --list (default Hills)"},
    {"car", "NAME", NULL, qr_set_car, "folder or number of --list (default 14)"},
    {"color", "N", NULL, qr_set_color, "the paint of the car, from 0 (default 0)"},
    {"manual", NULL, &qr.manual, NULL, "manual gears (default automatic)"},
    {"laps", "N", NULL, qr_set_laps, "1 to 8 (default 2)"},
    {"reverse", NULL, &qr.reverse, NULL, "the track backwards"},
    {"mirror", NULL, &qr.mirror, NULL, "the track mirrored"},
    {"night", NULL, &qr.night, NULL, "at night"},
    {"weather", NULL, &qr.weather, NULL, "rain or snow, as the track has it"},
    {"opponents", "N", NULL, qr_set_opponents, "0 to 7 (default 7)"},
    {"opponent-class", "NAME", NULL, qr_set_class, "any, AAA, AA, A or B (default AA)"},
    {"opponent-car", "NAME", NULL, qr_set_car, "all of them with this car, instead of a class"},
    {"traffic", NULL, &qr.traffic, NULL, "traffic, in the places left of 8 (not on GT1 to GT3)"},
    {"difficulty", "NAME", NULL, qr_set_difficulty, "beginner, intermediate or expert (default intermediate)"},
    {"seed", "N", NULL, qr_set_seed, "the random seed of the race (default 1)"},
    {"pursuit", "MODE", NULL, qr_set_pursuit, "Hot Pursuit: classic, getaway or timetrap; with a police --car, the police"},
    {"split", NULL, &qr.split, NULL, "split screen: two players, and at most 6 opponents"},
    {"car2", "NAME", NULL, qr_set_car, "the car of the second player (default 14)"},
    {"color2", "N", NULL, qr_set_color2, "its paint (default 0)"},
    {"node", "N", NULL, qr_set_node, "start with the player's car at this node of the track, the grid around it"},
    {"camera", "NAME", NULL, qr_set_camera, "incar, bumper, chase, near, high or low, without the opening shot"},
    {"ticks", "N", NULL, qr_set_ticks, "the race ends after N ticks (64 a second; the start lights take 512)"},
    {"shot", "TICK:FILE", NULL, qr_set_shot, "a PNG of the first frame drawn from that tick on; repeatable"},
    {"summary", "FILE", NULL, qr_set_summary, "the race and its cars, as they end, in a JSON file"},
    {"exit", NULL, &qr.exit, NULL, "the game ends when the race does, without the replay, the results and the menus"},
    {"auto", NULL, &qr.autopilot, NULL, "the AI drives the player's car (Pause/Break gives it back)"},
};
#define QR_NOPTIONS ((int)(sizeof(qr_options) / sizeof(qr_options[0])))

static void qr_help(FILE *f)
{
    char left[64];
    int i;

    fprintf(f, "Usage: nfs4_sdl [--list | --race [options]]\n\n");
    for (i = 0; i < QR_NOPTIONS; i++) {
        snprintf(left, sizeof(left), "--%s%s%s", qr_options[i].name, qr_options[i].arg != NULL ? " " : "",
                 qr_options[i].arg != NULL ? qr_options[i].arg : "");
        fprintf(f, "  %-26s %s\n", left, qr_options[i].help);
    }
    fprintf(f, "  %-26s %s\n", "--help", "this list");
    fflush(f);
}

int quickrace_parse(int argc, char **argv)
{
    const QrOption *o;
    const char *a, *eq, *v;
    size_t n;
    int i, k, others = 0;

    memset(&qr, 0, sizeof(qr));
    qr.seed = 1;
    qr.laps = 2;
    qr.opponents = 7;
    qr.opponent_class = 2;
    qr.difficulty = 1;
    qr.node = -1;
    qr_code = QR_EXIT_USAGE;
    for (i = 1; i < argc; i++) {
        a = argv[i];
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
            sdlw_console();
            qr_help(stdout);
            qr_code = 0;
            return 0;
        }
        o = NULL;
        eq = strchr(a, '=');
        n = eq != NULL ? (size_t)(eq - a) : strlen(a);
        if (n > 2 && a[0] == '-' && a[1] == '-')
            for (k = 0; k < QR_NOPTIONS; k++)
                if (strlen(qr_options[k].name) == n - 2 && strncmp(qr_options[k].name, a + 2, n - 2) == 0)
                    o = &qr_options[k];
        if (o == NULL || (o->arg == NULL && eq != NULL)) {
            quickrace_error("%s: unknown argument", a);
            qr_help(stderr);
            return 0;
        }
        if (o->arg == NULL) {
            *o->flag = 1;
        } else {
            v = eq != NULL ? eq + 1 : i + 1 < argc ? argv[++i] : NULL;
            if (v == NULL) {
                quickrace_error("--%s: %s is missing", o->name, o->arg);
                return 0;
            }
            if (o->set(o, v) == 0)
                return 0;
        }
        if (o->flag != &qr.race && o->flag != &qr.list)
            others = 1;
    }
    if (others && qr.race == 0) {
        quickrace_error("the options of a race need --race");
        return 0;
    }
    if (qr.pursuit != 0 && (qr.grid || qr.traffic)) {
        quickrace_error("--pursuit chooses the opponents, the traffic and the difficulty by itself");
        return 0;
    }
    if (qr.pursuit != 0 && game_track_allows_traffic(qr.track) == 0) {
        quickrace_error("--pursuit: not on %s, as in the menus", gamedata_get_track_dir_name(qr.track));
        return 0;
    }
    if (!qr.split && (qr.car2 != NULL || qr.color2 != 0)) {
        quickrace_error("--car2 and --color2 need --split");
        return 0;
    }
    if (qr.split && qr.autopilot) {
        quickrace_error("--auto does not drive in --split");
        return 0;
    }
    if (qr.split && qr.opponents > 6)
        qr.opponents = 6;
    qr_code = 0;
    return 1;
}

int quickrace_exit_code(void)
{
    return qr_code;
}

int quickrace_fatal_code(void)
{
    return qr.race ? QR_EXIT_FATAL : 0;
}

int quickrace_wanted(void)
{
    return qr.race || qr.list;
}

static void qr_print_list(void)
{
    CarRecord *car;
    int i;

    sdlw_console();
    printf("Tracks (--track):\n");
    for (i = 0; i < QR_TRACKS; i++)
        printf("  %2d  %s\n", i, gamedata_get_track_dir_name(i));
    printf("Cars (--car, --opponent-car):\n");
    for (i = 0; i < cardb_get_count(); i++) {
        car = cardb_get_by_index(i);
        printf("  %2d  %-8s class %-3s  %s%s\n", car->id, car->folder_name,
               car->class_id == 0 ? "AAA" : car->class_id == 1 ? "AA" : car->class_id == 2 ? "A" : "B",
               cardb_get_display_name(i), cardb_flag_0x10(i) != 0 ? " (police)" : "");
    }
    fflush(stdout);
}

/* the index of a car in the database, by its folder or its id; -1 and a message when there is none */
static int qr_find_car(const char *option, const char *v)
{
    char *end;
    long long n = strtoll(v, &end, 10);
    int i;

    for (i = 0; i < cardb_get_count(); i++)
        if (nfs4_stricmp(cardb_get_folder_name(i), v) == 0)
            return i;
    if (*v != 0 && *end == 0 && n >= 0 && n < QR_CAR_IDS && cardb_id_to_index((int)n) >= 0)
        return cardb_id_to_index((int)n);
    quickrace_error("--%s %s: no such car; --list shows them", option, v);
    return -1;
}

/* the race's globals, as game_reset_config_to_defaults (seg103) leaves them, then the arguments */
static void qr_apply(int car, int car2, int opponent_car)
{
    g_trackmode = qr.pursuit != 0 ? 3 : 0;      /* Hot Pursuit, or a single race */
    g_conntype = qr.split;                      /* one player, or two in split screen */
    g_track = qr.track;
    g_lap_count = qr.laps;
    g_opt_ce8 = (short)raceres_map_value_a(qr.laps);
    g_reverse_dir = qr.reverse;
    g_mirror = qr.mirror;
    g_opt_mir = qr.night;
    g_opt_dir = qr.weather;
    g_opt_d10 = qr.difficulty;
    g_opt_d04 = qr.opponents == 0 ? 0 : opponent_car >= 0 ? 5 + opponent_car : qr.opponent_class;
    g_opt_d00 = qr.opponents;
    g_opt_d0c = qr.traffic;
    g_opt_c9c = 0;
    g_pursuit = qr.pursuit != 0 ? qr.pursuit - 1 : 0;
    g_cb4 = 0;                                  /* driving aids and damage */
    g_cb8 = 0;
    g_cbc = 0;
    g_cc0 = 0;
    g_cc4 = 0;
    g_cur_caridx = car;
    g_s_carsel2 = car2;
    if (qr.pursuit != 0)
        g_opt_d04 = cardb_get_class(car) + 1;   /* as menu_sync_car_select_filters (seg081) */
    g_s_val_b4c = 0;                            /* the top of a convertible, and automatic gears (1) */
    g_s_val_ba0 = 0;
    cl_my_flag48 = !qr.manual;
    DAT_007c4b9c = !qr.manual;
}

int quickrace_active(void)
{
    return qr_active;
}

int quickrace_exits(void)
{
    return qr_active && (qr.exit || qr_failed);
}

int quickrace_failed(void)
{
    return qr_active && qr_failed;
}

/* ---- the start at a node of the track (--node) ---- */

/* how far along the lap a node is, in the direction of the race: 0 is the first one after the line */
static int qr_along(int node)
{
    return g_reverse_dir != 0 ? g_track_node_count - 1 - node : node;
}

int quickrace_grid_segment(int slot, int seg)
{
    int ahead;

    if (!qr_active || qr.node < 0)
        return seg;
    if (qr.node >= g_track_node_count) {
        if (!qr_failed)
            quickrace_error("--node %d: this track has the nodes 0 to %d", qr.node, g_track_node_count - 1);
        qr_failed = 1;
        qr_code = QR_EXIT_USAGE;
        return seg;
    }
    /* the grid of carsetup_build_grid_slots, with the player's slot at the node; two cars start side by side */
    ahead = g_ai_car_limit + g_ai_car_count == 2 ? 0 : (slot - g_start_order) * 3;
    if (g_reverse_dir != 0)
        ahead = -ahead;
    return (qr.node + ahead + g_track_node_count) % g_track_node_count;
}

int quickrace_player_segment(int seg)
{
    if (!qr_active || qr.node < 0)
        return seg;
    return quickrace_grid_segment(g_start_order, seg);
}

int quickrace_start_lap(int node)
{
    /* 1: the first lap begins when the car crosses the line, as on the grid of the game, which is within 24 nodes
       before it. Started further back, the car is in its first lap already, so the places count from the start */
    if (!qr_active || qr.node < 0 || qr_failed)
        return 1;
    return qr_along(qr.node) >= g_track_node_count - 24 && qr_along(node) >= g_track_node_count - 24;
}

/* ---- what the race leaves (--summary, --shot) ---- */

static void qr_json_string(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s != 0; s++) {
        if (*s == '"' || *s == '\\')
            fprintf(f, "\\%c", *s);
        else if ((unsigned char)*s < 0x20 || (unsigned char)*s > 0x7e)
            fprintf(f, "\\u%04x", (unsigned char)*s);         /* the text of the game is Latin-1 */
        else
            fputc(*s, f);
    }
    fputc('"', f);
}

static void qr_json_float(FILE *f, float v)
{
    if (v - v == 0.0f)                          /* finite; isfinite() is a call that the x87 build cannot make */
        fprintf(f, "%.6f", (double)v);
    else
        fprintf(f, "null");
}

static void qr_json_car(FILE *f, Car *c)
{
    int i;

    fprintf(f, "    {\"id\": %d, \"car\": ", c->car_id);
    qr_json_string(f, c->folder_name);
    fprintf(f, ", \"kind\": \"%s%s\", \"place\": %d, \"state\": %d, \"lap\": %d, \"node\": %d, \"speed\": ",
            c->flags & 4 ? "player" : c->flags & 0x10 ? "traffic" : c->flags & 0x20 ? "police" : "opponent",
            (c->flags & 0x24) == 0x24 ? " police" : "", c->place, c->race_state, c->lap, c->track_pos.node);
    qr_json_float(f, c->speed_xz);
    fprintf(f, ", \"pos\": [");
    for (i = 0; i < 3; i++) {
        qr_json_float(f, c->pos[i]);
        fprintf(f, i < 2 ? ", " : "], \"top_speed\": ");
    }
    qr_json_float(f, c->top_speed);
    fprintf(f, ", \"respawns\": %d, \"lap_ticks\": [", c->respawn_count);
    for (i = 0; i < g_lap_count && i < 8; i++)
        fprintf(f, "%s%d", i ? ", " : "", c->lap_times[i]);
    fprintf(f, "]}");
}

/* once a race: at the tick of --ticks, or when it is over ("finished", "quit" from the pause menu). States of a car:
   0 racing, 1 out of the race, 2 eliminated, 3 finished, 4 wrecked, 7 caught */
static void qr_summary(const char *reason)
{
    FILE *f;
    int i;

    if (qr_ended)
        return;
    qr_ended = 1;
    sdlp_log("quickrace: over at tick %d (%s)", g_frame_tick, reason);
    if (qr.summary == NULL)
        return;
    f = nfs4_fopen(qr.summary, "wb");
    if (f == NULL) {
        quickrace_error("--summary %s: cannot write the file", qr.summary);
        qr_code = QR_EXIT_OUTPUT;
        return;
    }
    fprintf(f, "{\n  \"end\": \"%s\",\n  \"tick\": %d,\n  \"track\": {\"number\": %d, \"name\": ", reason, g_frame_tick,
            g_track);
    qr_json_string(f, gamedata_get_track_dir_name(g_track));
    fprintf(f, ", \"nodes\": %d, \"reverse\": %d, \"mirror\": %d, \"night\": %d, \"weather\": %d},\n",
            g_track_node_count, g_reverse_dir, g_mirror, g_opt_mir, g_opt_dir);
    fprintf(f, "  \"race\": {\"mode\": %d, \"players\": %d, \"laps\": %d, \"seed\": %d, \"opponents\": %d, "
            "\"difficulty\": %d, \"traffic\": %d, \"autopilot\": %d},\n", g_trackmode, g_conntype + 1, g_lap_count,
            qr.seed, g_ai_car_count, g_opt_d10, g_num_traffic, autodrive_get_mode());
    fprintf(f, "  \"build\": ");
    qr_json_string(f, QR_BUILD);
    fprintf(f, ",\n  \"shots\": [");
    for (i = 0; i < qr.nshots; i++) {
        fprintf(f, "%s{\"tick\": %d, \"taken\": %d, \"file\": ", i ? ", " : "", qr.shots[i].tick, qr.shots[i].taken);
        qr_json_string(f, qr.shots[i].path);
        fprintf(f, "}");
    }
    fprintf(f, "],\n  \"cars\": [\n");
    for (i = 0; i < g_all_car_count; i++) {
        qr_json_car(f, g_car_ptrs_all[i]);
        fprintf(f, i < g_all_car_count - 1 ? ",\n" : "\n");
    }
    fprintf(f, "  ]\n}\n");
    if (fclose(f) != 0)
        qr_code = QR_EXIT_OUTPUT;
}

void quickrace_frame(int drawn)
{
    int i;

    if (!qr_active || g_playback_mode >= 2)
        return;
    for (i = 0; drawn && i < qr.nshots; i++) {
        if (qr.shots[i].taken >= 0 || g_frame_tick < qr.shots[i].tick)
            continue;
        qr.shots[i].taken = g_frame_tick;
        if (sdly_save_frame(qr.shots[i].path) == 0) {
            quickrace_error("--shot %s: cannot write the file", qr.shots[i].path);
            qr_code = QR_EXIT_OUTPUT;
        }
    }
    if (g_race_over != 0) {
        if (g_sim_restart == 0)                 /* not the restart of the pause menu, a race to come */
            qr_summary(g_sim_quit != 0 ? "finished" : "quit");
    } else if (qr_ended) {
        sim_handle_exit_action(3);              /* --ticks: as Race Results of the pause menu */
    }
}

/* seg153 sim_run_tick */
void quickrace_tick(void)
{
    int v;
    int *cam;

    if (!qr_active || g_playback_mode >= 2)     /* not while the replay plays */
        return;
    if (g_frame_tick == 0)
        qr_ended = 0;                           /* also after the restart of the pause menu */
    if (qr.ticks != 0 && g_frame_tick == qr.ticks)
        qr_summary("ticks");
    if (g_frame_tick != 0)
        return;
    for (v = 0; qr.camera != 0 && v <= (g_conntype == 1); v++) {
        cam = (int *)(&g_cam_active)[v];        /* the opening shot (mode 0x10) stops as in camera_update_all */
        if (cam != NULL && cam[0x150 / 4] != -1 && (cam[0] == 0x10 || cam[0] == 0x11)) {
            anim_stop(cam[0x150 / 4]);
            cam[0x150 / 4] = -1;
        }
        camera_set_mode(v, qr.camera);
        (&g_cycle_modes)[v] = qr.camera;
    }
}

int quickrace_front_end(void)
{
    /* what a race may change of the player's, from g_final_unlock to the end of the block: the tracks and cars unlocked,
       the records of Hot Pursuit, the best lap shown, the names, cars, paints and race options. What comes before
       (volumes, cameras, HUD, controls) may have been changed on purpose in the pause menu, and stays */
    unsigned char *block = (unsigned char *)&g_backup_hdr;
    size_t from = (size_t)((unsigned char *)&g_final_unlock - block);

    if (!qr_active)
        return 0;
    qr_active = 0;
    memcpy(block + from, qr_block + from, QR_BLOCK - from);
    memcpy(&g_cycle_modes, qr_block + ((unsigned char *)&g_cycle_modes - block), 2 * 4);     /* --camera */
    memcpy(&DAT_007c3c14, qr_block + ((unsigned char *)&DAT_007c3c14 - block), 4);      /* the best lap of the track */
    if (qr.autopilot)
        autodrive_set_mode(qr_autopilot_before);
    return 1;
}

/* 0 when there is no car (its message is out) or it does not have the paint */
static int qr_paint_ok(const char *option, int car, int paint)
{
    if (car < 0)
        return 0;
    if (paint < cardb_get_color_count(car))
        return 1;
    quickrace_error("--%s %d: this car has the paints 0 to %d", option, paint, cardb_get_color_count(car) - 1);
    return 0;
}

int quickrace_start(void)
{
    int car, car2, opponent_car = -1;
    int i;
    FILE *f;

    /* game_run_frontend (seg103), without the title screen, the movies and menu_run */
    cardb_reload_cars();
    if (qr.list) {
        qr_print_list();
        return 10;
    }
    if (qr.nshots != 0 && sdly_can_save_frame() == 0) {
        quickrace_error("--shot needs the built-in video driver (headless_run.py: --driver builtin)");
        qr_code = QR_EXIT_USAGE;
        return 10;
    }
    if (qr.summary != NULL) {                   /* empty until the race ends, so an old one is not taken for it */
        f = nfs4_fopen(qr.summary, "wb");
        if (f == NULL) {
            quickrace_error("--summary %s: cannot write the file", qr.summary);
            qr_code = QR_EXIT_OUTPUT;
            return 10;
        }
        fclose(f);
    }
    car = qr.car != NULL ? qr_find_car("car", qr.car) : cardb_id_to_index(0xe);
    car2 = qr.car2 != NULL ? qr_find_car("car2", qr.car2) : cardb_id_to_index(0xe);
    if (qr.opponent_car != NULL)
        opponent_car = qr_find_car("opponent-car", qr.opponent_car);
    if (qr_paint_ok("color", car, qr.color) == 0 || qr_paint_ok("color2", car2, qr.color2) == 0
        || (qr.opponent_car != NULL && opponent_car < 0)) {
        qr_code = QR_EXIT_USAGE;
        return 10;
    }
    (*(int *)&g_flags_d30) = 0;
    DAT_007c4d34 = 0;
    (*(void **)&g_mouse_cb) = (void *)mouse_add_button_flags;
    game_enter_frontend_mode();
    if (g_config_defaulted != 0) {
        g_config_defaulted = 0;
        game_init_video_options();
    }
    kbd_flush_queue();
    g_net = 0;
    g_be8 = 0;
    fe_clear_race_tables();
    ghost_clear_loaded_flag();
    DAT_005b9a54 = 0;                           /* the front end after the race is not the first screen of the game */
    gfxopt_select_mode_by_id(screen_find_video_mode(g_sel_w, g_sel_h));
    /* menu_run and its menu_sync_car_select_filters (seg081) */
    g_demo = 0;
    text_load(g_lang);
    DAT_007c3cd8 = (g_audio_game_track == 0);
    if (g_audio_out_mode == 1)
        g_audio_flag_c04 = 0;
    else if (g_audio_out_mode == 0)
        g_audio_flag_c04 = 1;
    memcpy(qr_block, &g_backup_hdr, QR_BLOCK);
    qr_active = 1;
    qr_apply(car, car2, opponent_car);
    g_rand_seed = qr.seed;
    game_leave_frontend_mode();
    /* game_apply_player_colors took the paint and the tuning of the player's last choice: here those asked for, and the
       tuning a car comes with */
    for (i = 0; i < 7; i++)
        (&g_sel_data_p1)[i] = (&g_sel_data_p2)[i] = (&g_default_data)[i];
    cardb_get_color_rgba(car, qr.color, 0, (unsigned char *)&cl_my_col0, (unsigned char *)&cl_my_col1,
                         (unsigned char *)&cl_my_col2, (unsigned char *)&cl_my_col3);
    cardb_get_color_rgba(car2, qr.color2, 1, (unsigned char *)&DAT_007c4ba4, (unsigned char *)&DAT_007c4ba5,
                         (unsigned char *)&DAT_007c4ba6, (unsigned char *)&DAT_007c4ba7);
    qr_autopilot_before = autodrive_get_mode();
    if (qr.autopilot)
        autodrive_set_mode(2);
    if (qr.pursuit != 0 || qr.split)
        sdlp_log("quickrace: Hot Pursuit %d, split screen %d, second car %s paint %d", qr.pursuit, qr.split,
                 cardb_get_folder_name(car2), qr.color2);
    sdlp_log("quickrace: track %d %s%s%s%s%s, car %s paint %d, %d laps, seed %d, %d opponents (%s), traffic %d, "
             "difficulty %d", g_track, gamedata_get_track_dir_name(g_track), qr.reverse ? " reverse" : "",
             qr.mirror ? " mirror" : "", qr.night ? " night" : "", qr.weather ? " weather" : "",
             cardb_get_folder_name(car), qr.color, g_lap_count, qr.seed, qr.opponents,
             opponent_car >= 0 ? cardb_get_folder_name(opponent_car) : "by class", qr.traffic, qr.difficulty);
    return 6;
}
