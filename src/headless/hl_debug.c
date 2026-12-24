/* hl_debug.c: the debugging channel of the headless build (spec A14). With NFS4H_DEBUG=<file> the game takes its
   orders from a client on a TCP connection of this machine instead of a script; without it nothing here runs.
   The client is tools/debug/gamelink.py (tools/debug/mcp_server.py on top of it), which knows the names and the types
   of the data: the game only stops, goes on, and reads and writes memory (D6).

   The game listens on 127.0.0.1, a free port, and writes "<port> <token> <pid>" to <file>; the token comes in
   NFS4H_DEBUG_TOKEN and must be the client's first line. One client; when it goes away the game ends.

   Commands are lines of text; every one gets one line back, "ok ..." or "err <reason>":
     auth <token>             the first line
     state                    clock <virtual ticks> ticks <g_ticks> sim <simulation tick> over <race over> where <w>,
                              w: clock (between two ticks of the clock, 128 Hz) or sim (before that simulation tick)
     run sim <n> <max>        goes on for n simulation ticks (64 per second of race), at most max clock ticks
                              (0, from a stop of the clock: until the next one is about to run)
     run clock <n> <max>      goes on for n clock ticks
                              both answer as state, with why <tick|limit|condition|interrupted>; whatever the client sends
                              while the game runs interrupts it (and is then carried out)
     script <line>            a command of the scripts (headless.c): click, key, waitmenu, seed... Answers as state, or
                              err with what a script would have failed for; the game stays stopped
     menu                     the frontend, with tabs between: screen, selected entry, its kind, codelink and help;
                              dialog (0 none), its focused button, that button's text, its first line
     read <address> <n>       n bytes (at most 65536) at that address (hex, of the process), in hex
     write <address> <bytes>  the bytes, in hex (at most 16384)
     until                    forgets the conditions
     until <address> <type> <op> <value>
                              one more condition (at most 8): a run also stops, before a simulation tick or between
                              two clock ticks, when all of them hold, one tick at least after it began. type: i8 u8 i16
                              u16 i32 u32 i64 u64 f32 f64; op: eq ne lt le gt ge, or changed (since the run began);
                              value: the bytes in hex, as read gives them
     shot                     the last frame presented, as nfs4_shot.png in the folder of the run (only with the video
                              driver, headless_run.py --driver builtin)
     hash                     forgets the pieces of memory to hash
     hash <address> <size> <step> <count>
                              count pieces more, of size bytes, one every step bytes: from now on, a run by
                              simulation ticks takes a hash of them all before each tick (of the last 4096)
     hashes                   those of the last run: <tick>:<hash in hex> for each
     quit                     ends the process with code 0, the trace written

   In the window (NFS4H_MODE=debug, headless_run.py --debug --window) the game runs as usual, with the real clock, and a
   person plays it. It stops when a client comes; when the client goes away it goes on, and waits for another. Its
   stops are before a simulation tick or after a frame; clock is then g_ticks. Besides the above:
     go                       lets it go on until a condition holds; answers at once
     wait <ms>                waits for that stop, at most so long; answers as state, with why running if it did not come
     pause                    stops it
   While it runs, only state, wait, pause and quit; the others answer err.

   The deterministic clock is what makes a stop exact: this is the script's thread (headless.c), which runs one step per
   tick of the clock while the main thread waits; stopped is just not giving the turn back. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "headless.h"
#include "plat_cc.h"             /* MEM_PUBLISH, MEM_CONSUME */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock.h>
typedef int HldLen;
#define HLD_NOSIGNAL 0
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
typedef socklen_t HldLen;
#define INVALID_SOCKET (-1)
#define closesocket close
#define HLD_NOSIGNAL MSG_NOSIGNAL
#endif

#define HLD_LINE 0x9000                     /* a line of the client: a write of 16 KB in hex, and its command */
#define HLD_REPLY 0x22000                   /* an answer: a read of 64 KB in hex */
#define HLD_WAIT_CLIENT 60                  /* seconds for the client to come */

volatile int hld_held;                      /* stopped, waiting for the client: the time limits do not count */
static SOCKET hld_sock = INVALID_SOCKET;
static char hld_in[HLD_LINE], hld_line[HLD_LINE], hld_out[HLD_REPLY];
static int hld_nin;

int hld_at_sim;                             /* the stop is before a simulation tick (hl_main_stop) */
static volatile int hld_want_sim;           /* a run by simulation ticks: the main thread stops at hld_sim_target */
static volatile int hld_sim_left;

/* ---- the connection ---- */

static int hld_readable(int seconds)
{
    fd_set r;
    struct timeval tv;

    FD_ZERO(&r);
    FD_SET(hld_sock, &r);
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    return select((int)hld_sock + 1, &r, NULL, NULL, &tv) > 0;
}

/* the client's next line, without its end; 0 when the client went away */
static int hld_getline(void)
{
    char *nl;
    int n;

    for (;;) {
        nl = memchr(hld_in, '\n', (size_t)hld_nin);
        if (nl != NULL) {
            n = (int)(nl - hld_in);
            memcpy(hld_line, hld_in, (size_t)n);
            hld_line[n] = 0;
            if (n > 0 && hld_line[n - 1] == '\r')
                hld_line[n - 1] = 0;
            hld_nin -= n + 1;
            memmove(hld_in, nl + 1, (size_t)hld_nin);
            return 1;
        }
        if (hld_nin == (int)sizeof(hld_in))
            return 0;                       /* no line is that long */
        n = (int)recv(hld_sock, hld_in + hld_nin, (int)sizeof(hld_in) - hld_nin, 0);
        if (n <= 0)
            return 0;
        hld_nin += n;
    }
}

static int hld_send(const char *s)
{
    size_t left = strlen(s);
    int n;

    while (left > 0) {
        n = (int)send(hld_sock, s, (int)left, HLD_NOSIGNAL);
        if (n <= 0)
            return 0;
        s += n;
        left -= (size_t)n;
    }
    return 1;
}

static SOCKET hld_listener = INVALID_SOCKET;

/* the next client, that knows the token; 0 when nobody came in time, or somebody else did */
static int hld_accept(const char *token, int seconds)
{
    int one = 1;

    hld_nin = 0;
    hld_sock = hld_listener;
    if (!hld_readable(seconds)) {
        hld_sock = INVALID_SOCKET;
        return 0;
    }
    hld_sock = accept(hld_listener, NULL, NULL);
    if (hld_sock == INVALID_SOCKET)
        return 0;
    setsockopt(hld_sock, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof(one));
    if (!hld_readable(HLD_WAIT_CLIENT) || !hld_getline() || strncmp(hld_line, "auth ", 5) != 0
        || strcmp(hld_line + 5, token) != 0) {
        hl_logf("debug: a client without the token");
        closesocket(hld_sock);
        hld_sock = INVALID_SOCKET;
        return 0;
    }
    return hld_send("ok\n");
}

/* listens, and says where in the file; the token, or NULL when it cannot */
static const char *hld_listen(const char *file)
{
    const char *token = getenv("NFS4H_DEBUG_TOKEN");
    struct sockaddr_in a;
    HldLen len = sizeof(a);
    SOCKET s;
    FILE *f;

#ifdef _WIN32
    WSADATA wd;
    if (WSAStartup(0x101, &wd) != 0)
        return NULL;
#endif
    if (token == NULL || strlen(token) < 16) {
        hl_logf("debug: no token (NFS4H_DEBUG_TOKEN)");
        return NULL;
    }
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET || bind(s, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(s, 1) != 0
        || getsockname(s, (struct sockaddr *)&a, &len) != 0 || (f = fopen(file, "wb")) == NULL) {
        hl_logf("debug: cannot listen");
        return NULL;
    }
    fprintf(f, "%d %s %u\n", (int)ntohs(a.sin_port), token, hl_process_id());
    fclose(f);
    hl_logf("debug: listening on port %d", (int)ntohs(a.sin_port));
    hld_listener = s;
    return token;
}

/* ---- stopping and going on ---- */

/* the conditions of a run (until), checked here and not by the client, which would cost it a round trip per tick */
#define HLD_MAX_UNTIL 8
typedef union HldValue { signed char i8; unsigned char u8; short i16; unsigned short u16; int i32; unsigned int u32;
                         long long i64; unsigned long long u64; float f32; double f64; unsigned char b[8]; } HldValue;
enum { T_I8, T_U8, T_I16, T_U16, T_I32, T_U32, T_I64, T_U64, T_F32, T_F64, T_N };
static const char *const hld_types[T_N] = { "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64", "f32", "f64" };
static const int hld_sizes[T_N] = { 1, 1, 2, 2, 4, 4, 8, 8, 4, 8 };
enum { O_EQ, O_NE, O_LT, O_LE, O_GT, O_GE, O_CHANGED, O_N };
static const char *const hld_ops[O_N] = { "eq", "ne", "lt", "le", "gt", "ge", "changed" };
static struct { uintptr_t at; int type, op; HldValue v; } hld_until[HLD_MAX_UNTIL];
static int hld_nuntil;
static volatile int hld_sim_n;              /* the ticks of the run */

static int hld_compare(int op, const HldValue *a, const HldValue *b, int type)
{
#define CMP(f) switch (op) { case O_EQ: return a->f == b->f; case O_NE: return a->f != b->f; \
                             case O_LT: return a->f < b->f; case O_LE: return a->f <= b->f; \
                             case O_GT: return a->f > b->f; case O_GE: return a->f >= b->f; } break
    if (op == O_CHANGED)
        return memcmp(a->b, b->b, (size_t)hld_sizes[type]) != 0;
    switch (type) {
    case T_I8: CMP(i8);
    case T_U8: CMP(u8);
    case T_I16: CMP(i16);
    case T_U16: CMP(u16);
    case T_I32: CMP(i32);
    case T_U32: CMP(u32);
    case T_I64: CMP(i64);
    case T_U64: CMP(u64);
    case T_F32: CMP(f32);
    case T_F64: CMP(f64);
    }
#undef CMP
    return 0;
}

/* a run begins: what "changed" compares with */
static void hld_changed_since(void)
{
    int i;

    for (i = 0; i < hld_nuntil; i++)
        if (hld_until[i].op == O_CHANGED)
            hl_mem_read(hld_until[i].at, &hld_until[i].v, (size_t)hld_sizes[hld_until[i].type]);
}

/* all the conditions hold; memory that went away (an object of a race that ended) does not */
static int hld_holds(void)
{
    HldValue v;
    int i;

    for (i = 0; i < hld_nuntil; i++)
        if (!hl_mem_read(hld_until[i].at, &v, (size_t)hld_sizes[hld_until[i].type])
            || !hld_compare(hld_until[i].op, &v, &hld_until[i].v, hld_until[i].type))
            return 0;
    return hld_nuntil > 0;
}

/* the hashes of the state at every tick, to compare two runs (hash) */
#define HLD_MAX_HASH 64
#define HLD_MAX_HASHES 4096
static struct { uintptr_t at; int size, step, count; } hld_hash[HLD_MAX_HASH];
static int hld_nhash, hld_nhashes;
static struct { int tick; unsigned long long h; } hld_hashes[HLD_MAX_HASHES];

static unsigned long long hld_hash_state(void)
{
    unsigned long long h = 0xcbf29ce484222325ull, w;
    const unsigned char *p;
    int i, k, n;

    for (i = 0; i < hld_nhash; i++)
        for (k = 0; k < hld_hash[i].count; k++) {
            p = (const unsigned char *)hld_hash[i].at + (size_t)k * (size_t)hld_hash[i].step;
            for (n = hld_hash[i].size; n >= 8; n -= 8, p += 8) {
                memcpy(&w, p, 8);
                h = (h ^ w) * 0x9e3779b97f4a7c15ull;
                h ^= h >> 32;
            }
            for (; n > 0; n--)
                h = (h ^ *p++) * 0x100000001b3ull;
        }
    return h;
}

static void hld_hash_add(const char *arg)
{
    unsigned long long at;
    static char probe[0x10000];
    int size, step, count, i, n;

    if (arg[0] == 0) {
        hld_nhash = 0;
        strcpy(hld_out, "ok\n");
        return;
    }
    strcpy(hld_out, "err hash: an address, a size, a step and a count of memory that is there\n");
    if (sscanf(arg, "%llx %d %d %d", &at, &size, &step, &count) != 4 || size <= 0 || step < 0 || count <= 0
        || hld_nhash == HLD_MAX_HASH)
        return;
    n = step * (count - 1) + size;
    for (i = 0; i < n; i += (int)sizeof(probe))
        if (!hl_mem_read((uintptr_t)at + (size_t)i, probe, (size_t)(n - i < (int)sizeof(probe) ? n - i : (int)sizeof(probe))))
            return;
    hld_hash[hld_nhash].at = (uintptr_t)at;
    hld_hash[hld_nhash].size = size;
    hld_hash[hld_nhash].step = step;
    hld_hash[hld_nhash++].count = count;
    strcpy(hld_out, "ok\n");
}

static void hld_hash_list(void)
{
    char *p = hld_out;
    int i;

    p += sprintf(p, "ok");
    for (i = hld_nhashes > HLD_MAX_HASHES ? hld_nhashes - HLD_MAX_HASHES : 0; i < hld_nhashes; i++)
        p += sprintf(p, " %d:%llx", hld_hashes[i % HLD_MAX_HASHES].tick, hld_hashes[i % HLD_MAX_HASHES].h);
    strcpy(p, "\n");
}

/* ---- the session in the window ---- */
static volatile int hld_attached;           /* there is a client: else the game just goes on */
static volatile int hld_running;            /* the main thread is not stopped */
static volatile int hld_pause;              /* stop at the next point */
static volatile int hld_free;               /* go: until the conditions hold */
static volatile int hld_want_clock;         /* a run by clock ticks */
static volatile int hld_clock0, hld_clock_max;      /* g_ticks when it began, and the limit of a run (0: none) */
static const char *volatile hld_why;

/* the main thread, before a simulation tick (sim) or after a frame: stops here when it is time to */
static void hld_window_point(int sim)
{
    const char *why = NULL;
    int clocks;

    if (!hld_attached)
        return;
    MEM_CONSUME();
    clocks = hl_game_ticks() - hld_clock0;
    if (hld_pause) {
        why = "interrupted";
    } else if (sim && hld_want_sim) {
        hld_sim_left--;
        why = hld_sim_left < hld_sim_n && hld_holds() ? "condition" : hld_sim_left <= 0 ? "tick" : NULL;
    } else if (!sim && hld_want_clock) {
        why = clocks > 0 && hld_holds() ? "condition" : clocks >= hld_sim_n ? "tick" : NULL;
    } else if (hld_free && hld_holds()) {
        why = "condition";
    }
    if (why == NULL && !sim && hld_clock_max > 0 && (clocks >= hld_clock_max || clocks < 0))
        why = "limit";
    if (why == NULL)
        return;
    hld_pause = hld_free = hld_want_sim = hld_want_clock = hld_clock_max = 0;
    hld_why = why;
    hl_main_stop(sim);
}

/* the main thread, after every frame presented (sdl_video.c) */
void hl_frame_shown(void)
{
    if (hl_window_debug())
        hld_window_point(0);
}

/* the channel's thread: waits for the stop, at most ms (-1: until the client says something, which stops it) */
static int hld_window_wait(int ms)
{
    int t;

    for (t = 0; hld_running && (ms < 0 || t < ms); t += 50) {
        if (hl_main_wait(50))
            hld_running = 0;
        else if (ms < 0 && (hld_nin > 0 || hld_readable(0))) {
            hld_pause = 1;
            ms = t + 30000;
        }
    }
    return !hld_running;
}

static void hld_window_go(void)
{
    hld_clock0 = hl_game_ticks();
    MEM_PUBLISH();
    hld_running = 1;
    hl_main_go();
}

static int hld_window_pause(void)
{
    if (hld_running) {
        hld_pause = 1;
        hld_window_wait(30000);
    }
    return !hld_running;
}

/* the main thread, before every simulation tick (HL_SIM_TICK, seg153): stops here when the run asked for it */
void hl_sim_tick(void)
{
    if (hl_window_debug()) {
        hld_window_point(1);
        return;
    }
    if (!hld_want_sim)
        return;
    if (hld_nhash > 0) {
        HlRaceState r;

        hl_aio_settle();                    /* a file being read changes the state of its stream when it ends */
        hl_game_race_state(&r);
        hld_hashes[hld_nhashes % HLD_MAX_HASHES].tick = r.sim_tick;
        hld_hashes[hld_nhashes++ % HLD_MAX_HASHES].h = hld_hash_state();
    }
    hld_sim_left--;
    if (hld_sim_left > 0 && !(hld_sim_left < hld_sim_n && hld_holds()))
        return;
    hld_want_sim = 0;
    hl_aio_settle();
    hl_main_stop(1);
}

/* ---- the memory ---- */

static int hld_hex(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* the hex digits of s as bytes; how many, -1 when they are not whole bytes or more than max */
static int hld_bytes(const char *s, unsigned char *to, int max)
{
    int n, h, l;

    for (n = 0; *s != 0; s += 2, n++) {
        h = hld_hex(s[0]);
        l = h < 0 ? -1 : hld_hex(s[1]);
        if (l < 0 || n == max)
            return -1;
        to[n] = (unsigned char)(h << 4 | l);
    }
    return n;
}

static void hld_read(const char *arg)
{
    static const char hex[] = "0123456789abcdef";
    static unsigned char mem[0x10000];
    unsigned long long at;
    char *p = hld_out;
    int n, i;

    if (sscanf(arg, "%llx %d", &at, &n) != 2 || n <= 0 || n > (int)sizeof(mem)) {
        strcpy(hld_out, "err read: an address and a size up to 65536\n");
    } else if (!hl_mem_read((uintptr_t)at, mem, (size_t)n)) {
        snprintf(hld_out, sizeof(hld_out), "err no memory at %llx, %d bytes\n", at, n);
    } else {
        p += sprintf(p, "ok ");
        for (i = 0; i < n; i++) {
            *p++ = hex[mem[i] >> 4];
            *p++ = hex[mem[i] & 15];
        }
        strcpy(p, "\n");
    }
}

static void hld_write(const char *arg)
{
    static unsigned char mem[0x4000];
    unsigned long long at;
    int used = 0, n;

    if (sscanf(arg, "%llx %n", &at, &used) != 1 || used == 0 || (n = hld_bytes(arg + used, mem, sizeof(mem))) <= 0)
        strcpy(hld_out, "err write: an address and up to 16384 bytes in hex\n");
    else if (!hl_mem_write((uintptr_t)at, mem, (size_t)n))
        snprintf(hld_out, sizeof(hld_out), "err no memory to write at %llx, %d bytes\n", at, n);
    else
        strcpy(hld_out, "ok\n");
}

/* the main thread, which has the OpenGL context */
int sdly_save_front(const char *path);      /* src/platform/sdl_sys.c */
static int hld_shot(void)
{
    return sdly_save_front("nfs4_shot.png");
}

static void hld_state(const char *why)
{
    HlRaceState r;

    hl_game_race_state(&r);
    snprintf(hld_out, sizeof(hld_out), "ok %s%s%sclock %d ticks %d sim %d over %d where %s\n", why != NULL ? "why " : "",
             why != NULL ? why : "", why != NULL ? " " : "", hl_window_debug() ? hl_game_ticks() : hl_clock_ticks(), hl_game_ticks(), r.sim_tick, r.race_over,
             hld_running ? "running" : hld_at_sim ? "sim" : "clock");
}

static void hld_run(int sim, int n, int max)
{
    int clocks = 0;

    hld_changed_since();

    /* a stop before a simulation tick: that tick is the first of the n, so the next stop is n further on */
    hld_sim_left = n + (hld_at_sim ? 0 : 1);
    hld_nhashes = 0;
    hld_sim_n = n;
    hld_want_sim = sim;
    if (hl_window_debug()) {
        hld_want_clock = !sim;
        hld_clock_max = max;
        hld_window_go();
        hld_state(hld_window_wait(-1) ? hld_why : "running");
        return;
    }
    for (;;) {
        hl_script_turn();                   /* until the next tick of the clock, or the simulation tick */
        if (sim && hld_at_sim) {
            hld_state(hld_holds() ? "condition" : "tick");
            return;
        }
        clocks++;
        if (!sim && hld_holds()) {
            hld_state("condition");
            break;
        }
        if (!sim && clocks >= n) {
            hld_state("tick");
            break;
        }
        if (clocks >= max) {
            hld_state("limit");
            break;
        }
        if (clocks % 64 == 0 && (hld_nin > 0 || hld_readable(0))) {
            hld_state("interrupted");
            break;
        }
    }
    hld_want_sim = 0;
}

#define OR(s) ((s) != NULL ? (s) : "")

static void hld_until_add(const char *arg)
{
    unsigned long long at;
    char type[8], op[8], value[20];
    HldValue v;
    int t, o;

    if (arg[0] == 0) {
        hld_nuntil = 0;
        strcpy(hld_out, "ok\n");
        return;
    }
    value[0] = 0;
    strcpy(hld_out, "err until: an address, a type, an operator and a value\n");
    if (sscanf(arg, "%llx %7s %7s %19s", &at, type, op, value) < 3)
        return;
    for (t = 0; t < T_N && strcmp(type, hld_types[t]) != 0; t++)
        ;
    for (o = 0; o < O_N && strcmp(op, hld_ops[o]) != 0; o++)
        ;
    if (t == T_N || o == O_N || (o != O_CHANGED && hld_bytes(value, v.b, 8) != hld_sizes[t]))
        return;
    if (hld_nuntil == HLD_MAX_UNTIL) {
        strcpy(hld_out, "err until: too many conditions\n");
        return;
    }
    hld_until[hld_nuntil].at = (uintptr_t)at;
    hld_until[hld_nuntil].type = t;
    hld_until[hld_nuntil].op = o;
    hld_until[hld_nuntil++].v = v;
    strcpy(hld_out, "ok\n");
}

/* the commands of the client, until it goes away (0) or ends the game (1) */
static int hld_serve(void)
{
    char kind[8];
    const char *err;
    HlMenuState m;
    char *p;
    int n, max;

    for (;;) {
        hl_hold_time(1);
        if (!hld_getline())
            return 0;
        hl_hold_time(0);
        if (strcmp(hld_line, "state") == 0) {
            hld_state(hld_running ? "running" : NULL);
        } else if (strcmp(hld_line, "quit") == 0) {
            hld_send("ok\n");
            return 1;
        } else if (hl_window_debug() && strcmp(hld_line, "pause") == 0) {
            if (hld_window_pause())
                hld_state(hld_why);
            else
                strcpy(hld_out, "err pause: the game did not come to a stop yet (it is loading?); wait for it\n");
        } else if (hl_window_debug() && sscanf(hld_line, "wait %d", &n) == 1 && n >= 0) {
            hld_state(hld_window_wait(n) ? hld_why : "running");
        } else if (hld_running) {
            strcpy(hld_out, "err the game is running: pause it first\n");
        } else if (hl_window_debug() && strcmp(hld_line, "go") == 0) {
            hld_changed_since();
            hld_free = 1;
            hld_window_go();
            strcpy(hld_out, "ok\n");
        } else if (sscanf(hld_line, "run %7s %d %d", kind, &n, &max) == 3 && max > 0
                   && ((strcmp(kind, "sim") == 0 && n >= hld_at_sim) || (strcmp(kind, "clock") == 0 && n > 0))) {
            hld_run(kind[0] == 's', n, max);
        } else if (strncmp(hld_line, "script ", 7) == 0) {
            if (hl_window_debug())
                hld_window_go();                    /* the command waits for the game, which goes on meanwhile */
            err = hl_debug_script(hld_line + 7);
            if (hl_window_debug())
                hld_window_pause();
            if (err != NULL)
                snprintf(hld_out, sizeof(hld_out), "err %s\n", err);
            else
                hld_state(NULL);
        } else if (strcmp(hld_line, "shot") == 0) {
            strcpy(hld_out, hl_on_main(hld_shot) ? "ok\n"
                                                 : "err shot: no video driver in this run, or no frame drawn yet\n");
        } else if (strcmp(hld_line, "hashes") == 0) {
            hld_hash_list();
        } else if (strncmp(hld_line, "hash", 4) == 0) {
            hld_hash_add(hld_line + 4 + (hld_line[4] == ' '));
        } else if (strncmp(hld_line, "until", 5) == 0) {
            hld_until_add(hld_line + 5 + (hld_line[5] == ' '));
        } else if (strncmp(hld_line, "read ", 5) == 0) {
            hld_read(hld_line + 5);
        } else if (strncmp(hld_line, "write ", 6) == 0) {
            hld_write(hld_line + 6);
        } else if (strcmp(hld_line, "menu") == 0) {
            hl_game_menu_state(&m);
            snprintf(hld_out, sizeof(hld_out), "ok %.60s\t%d\t%d\t%.200s\t%.200s\t%d\t%d\t%.200s\t%.200s", OR(m.screen),
                     m.sel, m.kind, OR(m.link), OR(m.help), m.ui, m.ui_sel, OR(m.ui_text), OR(m.ui_msg));
            for (p = hld_out; *p != 0; p++)
                if (*p == '\n' || *p == '\r')
                    *p = ' ';
            strcpy(p, "\n");
        } else {
            snprintf(hld_out, sizeof(hld_out), "err bad command: %.80s\n", hld_line);
        }
        if (!hld_send(hld_out))
            return 0;
    }
}

/* the script's thread, instead of a script; returns only when the session in the window cannot listen */
void hl_debug_run(const char *file)
{
    const char *token;
    int quit;

    hld_held = 1;
    hld_running = hl_window_debug();
    token = hld_listen(file);
    while (token != NULL && hld_accept(token, HLD_WAIT_CLIENT) + hl_window_debug() != 0) {
        if (hld_sock == INVALID_SOCKET)
            continue;                               /* the game in the window goes on without a client */
        hl_logf("debug: client connected");
        hld_nuntil = hld_nhash = 0;
        if (hl_window_debug()) {
            hld_pause = 1;
            MEM_PUBLISH();
            hld_attached = 1;
            hld_window_wait(30000);
        }
        quit = hld_serve();
        hl_logf("debug: %s", quit ? "quit" : "the client went away");
        if (quit || !hl_window_debug())
            hl_debug_end(0);
        closesocket(hld_sock);
        hld_sock = INVALID_SOCKET;
        hld_attached = 0;
        hld_pause = hld_free = hld_want_sim = hld_want_clock = 0;
        if (!hld_running || hl_main_wait(200)) {    /* stopped, or just about to */
            hld_running = 1;
            hl_main_go();
        }
    }
    hl_logf("debug: no client");
    if (hl_window_debug())
        return;
    hl_debug_end(5);
}
