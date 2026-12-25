/* headless.c: headless mode of the static build (HEADLESS=1 bash tools/build.sh -> build/headless-win32/).
   The game runs without a visible window, GPU, sound, DirectInput or the real keyboard, driven by a script, so
   tests can run unattended. What it does (main() calls hl_init() before the game starts):
   - render: the null THRASH driver (src/headless/nullthrash.c, installed in <game>\drivers\null\), chosen by
     overriding [NFS4] ThrashDriver in the ini reads; also NoMovies=1. NFS4H_INI="Key=Value;..."
     adds or changes [NFS4] keys. (WindowedMode is not the game's: dgVoodoo/SilentPatch read it; the window is the
     full-screen popup, never shown.)
   - sound: off (hl_game_setup: the state after a failed snd_init), except with the deterministic clock, where the
     null sound driver below (seg217 SND_DLL_*) mixes on the virtual clock (NFS4H_SOUND=0 keeps it off).
   - window: created and pumped as usual, but never shown, activated or brought to the foreground; the game cannot
     move the cursor, hook the keyboard, swap the mouse buttons or turn the screen saver off.
   - input: DirectInput fails to create (no mouse, no joystick); GetAsyncKeyState is always 0; keys come from the
     script, posted to the window as WM_KEYDOWN/WM_KEYUP (the game's own keyboard path, TranslateMessage included).
   - MessageBoxA: logged and answered (OK / Yes) without showing anything.
   - watchdog: NFS4H_TIMEOUT seconds (default 300) of real time, then the process ends with exit code 124.
   Log: nfs4_headless.log (NFS4H_LOG) in the current directory, with the script steps, the frontend state (screen
   and selected entry, on every change) and the modules loaded at exit; the null driver writes its call counts to
   nullthrash.log (NULLTHRASH_LOG).
   Script (NFS4H_SCRIPT, default headless.txt), one command per line, '#' starts a comment (at the start of the
   line, or followed by a blank: #3 is the argument of focus):
     wait <ms>            real time
     waitticks <n>        game time: n ticks of the 128 Hz clock (g_ticks)
     key <name> [count]   press and release (down, 60 ms, up, 40 ms), count times
     down <name> / up <name>
     char <name>          WM_CHAR alone (a posted key gets its WM_CHAR from the game's TranslateMessage)
     hold <name> <ms>     press, hold for ms, release
     holdsim <name> <n>   press, hold for n simulation ticks (64 per second of race), release
     waitmenu <screen> [ms]   wait until that frontend screen is current and its selection has stopped moving
                          for 300 ms (the entry animation moves it; default 60 s)
     select <codelink> [n] [key]  press down (or key) until the selected entry's codelink starts with it (at
                          most n presses, default 20)
     selectidx <i> [n] [key]  the same until the selected entry has index i (for entries without a codelink)
     focus <target>       the mouse on an entry of the current screen, where the arrows put it, and wait until the
                          menu's own hover has selected it (spec A09): target is the prefix of a name of the
                          entry's codelink (a list: "escape done" is also done), #index or >screen (the screen the
                          button leads to, its nextmenu); the first entry that matches. A target that does not
                          exist, is not selectable or does not end up selected (an entry on top, a dialog up) is a
                          failure. Lists, sliders and texts still take keys once focused.
     click <target>       focus, then Enter
     answer <n>           the same for button n (from 0) of the dialog that is up, then Enter: a failure when no
                          dialog is up, it has no buttons (a message box) or the button is disabled
     dismissui [key]      Enter while a frontend dialog is up, at most 5 times (with key: that key before each
                          Enter); nothing when none is up
     waitui [off]         wait until a frontend dialog is up and taking keys (faded in, 100 ms), or gone
     waitrace [ms]        wait until the race simulation runs (default 120 s)
     waitsim <n> [ms]     wait until n more simulation ticks have run
     waitover [ms]        wait until the race is over (g_race_over)
     waitreplay [ms]      wait until a replay plays back (g_playback_mode 2/3: the game replays a finished race)
     autodrive <0|1|2>    the AI drives the player's car (spec A02, src/runtime/autodrive.c): 0 off, 1 the car is an AI
                          racer, 2 the AI plans and a controller drives through the input ring; mode 1 takes effect
                          when a race loads (NFS4H_AUTODRIVE: the mode at start); autodrive toggle = the SDL
                          build's Pause/Break (off, or on again), done at the player's next tick
     textures <compare|reload>  the texture packs, with the built-in video driver (spec A15): Alt+T and Alt+R of the
                          SDL build
     seed <n>             set the race's random seed (g_rand_seed), as the record mode found it: a recorded race's AI
                          then runs as it did (the frontend sets the seed from the clock when it starts)
     atsim <n> [ms]       wait until the race's simulation tick reaches n (the record mode writes the keys of a race
                          this way: the replay follows the simulation, not the wall clock)
     log <text>
     close                WM_CLOSE to the window (the game's abrupt exit path)
     kill <code>          end the process with that exit code
     dump                 log EIP and stack of every thread
     end                  stop the script (the game goes on; the watchdog still runs)
   A wait that times out or a select that does not find its entry is a failure: FAIL in the log, thread dump, exit
   code 3. The monitor logs the frontend screen and selected entry on every change, the race (simulation tick,
   lap, track node, speed and position of g_cars[0]) once a second, and the track (its sky ini, TR*.INI: night and
   weather in the name) and the weather kind (0 none, 1 rain, 2 snow) when a race starts (spec A09).
   Key names: enter esc space tab backspace up down left right pgup pgdn home end insert delete shift ctrl alt
   f1..f12, a..z, 0..9, or a virtual key number 0xNN.
   Watch mode (NFS4H_MODE=watch, tools/headless_run.py --watch <script>): the game as usual (visible, its own
   driver and sound, real input) with the script on top; the player's first Esc cancels the script (held keys
   released; the Esc itself does not reach the game) and the player goes on alone. A failed wait only stops the
   script there.
   Record mode (NFS4H_MODE=record, tools/headless_run.py --record): none of the above; the game runs as usual and
   the keys are written as a script to nfs4_record.txt (NFS4H_RECORD), see hl_DispatchMessageA. */
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#include <tlhelp32.h>
#else
#include "hl_posix.h"                       /* the Win32 that this file uses, on POSIX (spec R10a T06) */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <time.h>
#include "headless.h"
#include "sdl_video.h"
#include "plat_cc.h"             /* MEM_PUBLISH, MEM_CONSUME */
/* src/platform/sdl_plat.c, the record and watch modes (spec R07 T03; sdl_plat.h needs the game's headers) */
int sdlp_hl_post(unsigned int msg, unsigned int wparam, unsigned int lparam, int translated);
void sdlp_hl_set_msg_hook(int (*hook)(const unsigned int *m));
/* src/platform/sdl_snd.c: the sound of the visible modes outside Windows (spec R10a T06), and of the debugging session in
   the window (spec A14) */
void *sdls_driver_load(void);
void *sdls_driver_proc(const char *name);
void sdls_driver_unload(void);
void sdls_hold(int on);
void sdlp_ffb_hold(int on);
#include "autodrive.h"
#include "nfs4_types.h"           /* the stream probe reads Strm/StrmTap/StrmReq by PSLOT (spec R09b) */
#include "ptr64.h"

/* the instruction and stack pointers of a CONTEXT (spec R09b T02), as integers of the pointer size */
#define CTX_IP(c) ((uintptr_t)(c)->Rip)
#define CTX_SP(c) ((uintptr_t)(c)->Rsp)
/* an address or a stack word in the dumps: 16 digits */
#define HL_PFMT "%016llx"
#define HL_PVAL(v) ((unsigned long long)(v))
#define HL_DUMPLINE 512

static void *hl_real[HL_NSLOTS];
static CRITICAL_SECTION hl_log_cs;
static HANDLE hl_log_file = INVALID_HANDLE_VALUE;
static DWORD hl_t0;
static int hl_timeout_s = 300;
static int hl_slow = 1;        /* NFS4H_SLOW (spec R11a D6): the limits in real time grow by this factor (QEMU) */
static int hl_trace_keys;       /* NFS4H_TRACEKEYS=1: the monitor also logs the frontend key state */
static int hl_mode_record;      /* NFS4H_MODE=record */
static int hl_mode_watch;       /* NFS4H_MODE=watch */
static int hl_mode_debug;       /* NFS4H_MODE=debug: the debugging channel on the game in its window (spec A14) */
int hl_det;                     /* NFS4H_DET=1: deterministic clock (below) */
static volatile LONG hl_vticks;
static volatile LONG hl_fallbacks;
static int hl_stress_pct;               /* stress mode (spec A01, below): 0 = off */
static volatile LONG hl_stress_n, hl_stress_hits;
static void hl_dump_streams(void);   /* probe of spec A01 (below) */
static DWORD hl_vms(void);
/* deterministic clock: the script runs one step per tick, while the main thread waits in the clock
   (hl_script_step / hl_script_yield) */
static HANDLE hl_step_ev, hl_idle_ev;
static char hl_debug_file[MAX_PATH];     /* NFS4H_DEBUG: the debugging channel (hl_debug.c, spec A14) instead of a script */
static char hl_debug_err[256];              /* why the last command of the channel failed (hl_fail) */
static volatile DWORD hl_last_advance;      /* real GetTickCount of the last advance */
static volatile int hl_script_sync;
static FILE *hl_trace_file;
static void hl_trace_tick(void);

/* the script's clock: virtual milliseconds with the deterministic clock, else real ones */
static DWORD hl_now(void)
{
    return hl_det ? hl_vms() : GetTickCount();
}

static int (*volatile hl_main_job)(void);   /* hl_on_main: what the stopped main thread is to do */
static volatile int hl_main_result;
int hl_window_debug(void)
{
    return hl_mode_debug;
}

/* the session in the window, stopped: the time that goes by does not exist for the game. Its timer gives no ticks, its
   clock (GetTickCount) stands still, the sound and the rumble are silent; nfs4_debug_hold.txt tells hang_watch.py that a
   process without CPU is not a hang */
#define HL_HOLD_FILE "nfs4_debug_hold.txt"
static volatile DWORD hl_hold_at, hl_hold_lost;     /* the game's ms while it is stopped (hl_holding); real ms of all the stops */
static volatile int hl_holding;
static DWORD __stdcall hl_window_ticks(void)
{
    typedef DWORD (__stdcall *ticks_fn)(void);

    return hl_holding ? hl_hold_at : ((ticks_fn)hl_real[HL_GetTickCount])() - hl_hold_lost;
}

static void hl_hold(int on)
{
    typedef DWORD (__stdcall *ticks_fn)(void);
    FILE *f;

    if (on) {
        if ((f = fopen(HL_HOLD_FILE, "w")) != NULL)
            fclose(f);
        hl_game_timer_pause(1);
        Sleep(10);                          /* the tick that is running ends */
        hl_hold_at = hl_window_ticks();
        MEM_PUBLISH();
        hl_holding = 1;
        sdls_hold(1);
        sdlp_ffb_hold(1);
    } else {
        sdlp_ffb_hold(0);
        sdls_hold(0);
        hl_hold_lost = ((ticks_fn)hl_real[HL_GetTickCount])() - hl_hold_at;     /* it goes on from where it stood */
        MEM_PUBLISH();
        hl_holding = 0;
        hl_game_timer_pause(0);
        remove(HL_HOLD_FILE);
    }
}

void hl_main_go(void)
{
    SetEvent(hl_idle_ev);
}

int hl_main_wait(int ms)
{
    return WaitForSingleObject(hl_step_ev, (DWORD)ms) == 0;
}

/* main thread, deterministic clock: the turn to the script thread, until it gives it back */
void hl_main_stop(int sim)
{
    hld_at_sim = sim;                           /* where: before a simulation tick, or between two of the clock */
    if (hl_mode_debug)
        hl_hold(1);
    for (;;) {
        SetEvent(hl_step_ev);
        WaitForSingleObject(hl_idle_ev, INFINITE);
        if (hl_main_job == NULL)
            break;
        hl_main_result = hl_main_job();
        hl_main_job = NULL;
    }
    if (hl_mode_debug)
        hl_hold(0);
}

int hl_on_main(int (*fn)(void))
{
    hl_main_job = fn;
    SetEvent(hl_idle_ev);
    WaitForSingleObject(hl_step_ev, INFINITE);
    return hl_main_result;
}

/* script thread, deterministic clock: hand the turn back to the clock and wait for the next tick */
static void hl_script_yield(void)
{
    SetEvent(hl_idle_ev);
    WaitForSingleObject(hl_step_ev, INFINITE);
}

/* script thread: the script ends; the clock no longer waits for it */
static void hl_script_release(void)
{
    if (hl_script_sync) {
        hl_script_sync = 0;
        SetEvent(hl_idle_ev);
    }
}
/* ---- what the debugging channel (hl_debug.c, spec A14) needs of this file ---- */
void hl_script_turn(void)
{
    hl_script_yield();
}

int hl_clock_ticks(void)
{
    return (int)hl_vticks;
}

unsigned int hl_process_id(void)
{
    return (unsigned int)GetCurrentProcessId();
}

int hl_mem_read(uintptr_t at, void *to, size_t n)
{
#ifdef _WIN32
    SIZE_T got = 0;

    return ReadProcessMemory(GetCurrentProcess(), (const void *)at, to, n, &got) && got == n;
#else
    if (IsBadReadPtr((const void *)at, n))
        return 0;
    memcpy(to, (const void *)at, n);
    return 1;
#endif
}

int hl_mem_write(uintptr_t at, const void *from, size_t n)
{
#ifdef _WIN32
    MEMORY_BASIC_INFORMATION mi;
    uintptr_t p = at, end = at + n;

    while (p < end) {                       /* WriteProcessMemory would open a page of code to write in it */
        if (VirtualQuery((const void *)p, &mi, sizeof(mi)) == 0 || mi.State != MEM_COMMIT
            || (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) == 0 || (mi.Protect & PAGE_GUARD) != 0)
            return 0;
        p = (uintptr_t)mi.BaseAddress + mi.RegionSize;
    }
    memcpy((void *)at, from, n);
    return 1;
#else
    struct iovec local = {(void *)(uintptr_t)from, n}, remote = {(void *)at, n};

    return process_vm_writev(getpid(), &local, 1, &remote, 1, 0) == (ssize_t)n;
#endif
}

/* the game is stopped, waiting for the client: neither the watchdog nor the fallback of the clock counts that time */
void hl_hold_time(int on)
{
    if (!on)
        hl_last_advance = GetTickCount();       /* before the flag: the fallback looks at the flag first */
    MEM_PUBLISH();
    hld_held = on;
}

static volatile LONG hl_cancel; /* watch mode: the player pressed Esc, the script stops */
static int hl_swallow_esc_char; /* watch mode: drop the WM_CHAR of that Esc too */
static void hl_rec_events(const HlMenuState *m, const HlRaceState *r);
static void hls_finish(void);

/* Watcom's _bprintf/_vbprintf (spec R08b T02, D25): formats into buf of size bytes and returns what was written,
   truncated (at most size - 1), not what would have been written (vsnprintf): the callers add it to a length */
static int hl_vbprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
    int r;

    if (size == 0)
        return 0;
    r = vsnprintf(buf, size, fmt, ap);
    buf[size - 1] = 0;
    if (r < 0)
        return (int)strlen(buf);
    return r < (int)size ? r : (int)size - 1;
}

static int hl_bprintf(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = hl_vbprintf(buf, size, fmt, ap);
    va_end(ap);
    return r;
}

/* one line in the log; Win32 file, no stdio stream (the game's stdio is OW's too: no shared locks with it). If the
   log is busy for 2 s (a thread stuck inside), the line is written without the lock. */
static void hl_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void hl_log(const char *fmt, ...)
{
    char line[1024];
    va_list ap;
    int n, locked = 0, i;
    DWORD w;

    if (hl_log_file == INVALID_HANDLE_VALUE)
        return;
    n = sprintf(line, "%8lu ms %7d t  ", (unsigned long)(GetTickCount() - hl_t0), hl_game_ticks());
    va_start(ap, fmt);
    n += hl_vbprintf(line + n, sizeof(line) - n - 2, fmt, ap);
    va_end(ap);
    line[n++] = '\r';
    line[n++] = '\n';
    for (i = 0; i < 200 && !(locked = TryEnterCriticalSection(&hl_log_cs)); i++)
        Sleep(10);
    WriteFile(hl_log_file, line, (DWORD)n, &w, NULL);
    if (locked)
        LeaveCriticalSection(&hl_log_cs);
}

/* the log, for hl_debug.c */
void hl_logf(const char *fmt, ...)
{
    char line[900];
    va_list ap;

    va_start(ap, fmt);
    hl_vbprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    hl_log("%s", line);
}

/* the log of the AI driver (src/runtime/autodrive.c, spec A02) */
void autodrive_log(const char *fmt, ...)
{
    char line[900];
    va_list ap;

    va_start(ap, fmt);
    hl_vbprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    hl_log("%s", line);
}

/* ---- [NFS4] ini overrides ---- */
#define HL_MAXINI 32
static struct { char key[48]; char val[128]; } hl_ini[HL_MAXINI];
static int hl_nini;

static void hl_ini_set(const char *key, const char *val)
{
    int i;

    for (i = 0; i < hl_nini; i++)
        if (stricmp(hl_ini[i].key, key) == 0)
            break;
    if (i == HL_MAXINI)
        return;
    if (i == hl_nini)
        hl_nini++;
    strncpy(hl_ini[i].key, key, sizeof(hl_ini[i].key) - 1);
    strncpy(hl_ini[i].val, val, sizeof(hl_ini[i].val) - 1);
}

static const char *hl_ini_get(const char *section, const char *key)
{
    int i;

    if (section == NULL || key == NULL || stricmp(section, "NFS4") != 0)
        return NULL;
    for (i = 0; i < hl_nini; i++)
        if (stricmp(hl_ini[i].key, key) == 0)
            return hl_ini[i].val;
    return NULL;
}

static void hl_ini_setup(void)
{
    char buf[1024], *p, *q, *eq;

    hl_ini_set("ThrashDriver", "null");
    hl_ini_set("NoMovies", "1");
    if (GetEnvironmentVariableA("NFS4H_INI", buf, sizeof(buf)) == 0)
        return;
    for (p = buf; *p != 0; p = q) {
        q = strchr(p, ';');
        if (q != NULL)
            *q++ = 0;
        else
            q = p + strlen(p);
        eq = strchr(p, '=');
        if (eq != NULL) {
            *eq = 0;
            hl_ini_set(p, eq + 1);
        }
    }
}

/* ---- import replacements ---- */
typedef UINT (__stdcall *ini_int_fn)(LPCSTR, LPCSTR, INT, LPCSTR);
typedef DWORD (__stdcall *ini_str_fn)(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR);
typedef HWND (__stdcall *createwin_fn)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
typedef BOOL (__stdcall *setwinpos_fn)(HWND, HWND, int, int, int, int, UINT);
typedef BOOL (__stdcall *showwin_fn)(HWND, int);
typedef BOOL (__stdcall *spi_fn)(UINT, UINT, PVOID, UINT);

static UINT __stdcall hl_GetPrivateProfileIntA(LPCSTR sec, LPCSTR key, INT def, LPCSTR file)
{
    const char *v = hl_ini_get(sec, key);

    if (v != NULL)
        return (UINT)atoi(v);
    return ((ini_int_fn)hl_real[HL_GetPrivateProfileIntA])(sec, key, def, file);
}

static DWORD __stdcall hl_GetPrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR def, LPSTR buf, DWORD size, LPCSTR file)
{
    const char *v = hl_ini_get(sec, key);

    if (v != NULL && buf != NULL && size != 0) {
        strncpy(buf, v, size - 1);
        buf[size - 1] = 0;
        return (DWORD)strlen(buf);
    }
    return ((ini_str_fn)hl_real[HL_GetPrivateProfileStringA])(sec, key, def, buf, size, file);
}

static HWND __stdcall hl_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD style, int x, int y, int w, int h,
                                         HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    HWND hwnd = ((createwin_fn)hl_real[HL_CreateWindowExA])(ex & ~WS_EX_TOPMOST, cls, name, style & ~WS_VISIBLE,
                                                            x, y, w, h, parent, menu, inst, param);
    hl_log("window %p created (style %08lx, %dx%d)", (void *)hwnd, (unsigned long)style, w, h);
    return hwnd;
}

static BOOL __stdcall hl_ShowWindow(HWND hwnd, int cmd)
{
    if (cmd == SW_HIDE)
        return ((showwin_fn)hl_real[HL_ShowWindow])(hwnd, cmd);
    return FALSE;
}

static BOOL __stdcall hl_SetWindowPos(HWND hwnd, HWND after, int x, int y, int w, int h, UINT flags)
{
    return ((setwinpos_fn)hl_real[HL_SetWindowPos])(hwnd, after, x, y, w, h,
                                                     (flags & ~SWP_SHOWWINDOW) | SWP_NOACTIVATE | SWP_NOZORDER);
}

static BOOL __stdcall hl_SetForegroundWindow(HWND hwnd) { (void)hwnd; return TRUE; }
static HWND __stdcall hl_SetActiveWindow(HWND hwnd) { (void)hwnd; return NULL; }
static SHORT __stdcall hl_GetAsyncKeyState(int vk) { (void)vk; return 0; }
static BOOL __stdcall hl_SetCursorPos(int x, int y) { (void)x; (void)y; return TRUE; }
static HHOOK __stdcall hl_SetWindowsHookExA(int id, HOOKPROC fn, HINSTANCE mod, DWORD tid)
{
    (void)id; (void)fn; (void)mod; (void)tid;
    return (HHOOK)1;
}
static BOOL __stdcall hl_UnhookWindowsHookEx(HHOOK h) { (void)h; return TRUE; }
static BOOL __stdcall hl_SwapMouseButton(BOOL swap) { (void)swap; return FALSE; }
/* the SDL build's slots of the game's import table hold traps (spec R03b T07): seg060's GetModuleHandleA, by name */
static HMODULE __stdcall hl_GetModuleHandleA(const char *name) { return GetModuleHandleA(name); }

/* the SET actions the game uses (screen saver, low power, power off) do nothing; the GETs go through */
static BOOL __stdcall hl_SystemParametersInfoA(UINT action, UINT ui, PVOID pv, UINT winini)
{
    if (action == SPI_SETSCREENSAVEACTIVE || action == SPI_SETLOWPOWERACTIVE || action == SPI_SETPOWEROFFACTIVE)
        return TRUE;
    return ((spi_fn)hl_real[HL_SystemParametersInfoA])(action, ui, pv, winini);
}

static int __stdcall hl_MessageBoxA(HWND hwnd, LPCSTR text, LPCSTR caption, UINT type)
{
    (void)hwnd;
    hl_log("MessageBox [%s] %s", caption ? caption : "", text ? text : "");
    if (caption != NULL && strstr(caption, "Abort") != NULL)
        hl_dump_streams();                      /* a crash or a fatal error: the probe of spec A01 */
    switch (type & 0xf) {
    case MB_YESNO:
    case MB_YESNOCANCEL:
        return IDYES;
    }
    return IDOK;
}

/* NFS4H_TRACEFILES=1: every file the game opens goes to the log */
typedef HANDLE (__stdcall *createfile_fn)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static HANDLE __stdcall hl_CreateFileA(LPCSTR name, DWORD acc, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                       DWORD flags, HANDLE tmpl)
{
    HANDLE h = ((createfile_fn)hl_real[HL_CreateFileA])(name, acc, share, sa, disp, flags, tmpl);

    hl_log("open %s%s", name != NULL ? name : "(null)", h == INVALID_HANDLE_VALUE ? " (failed)" : "");
    return h;
}

/* NFS4H_FFB_PROBE=1 (spec R05 T03, SDL headless build only; seg060 runs its DirectInput code there): a fake
   DirectInput with one force feedback gamepad, which logs every force feedback call of the game (effects created,
   parameters, start, stop, gain, commands). The pad has no input (Poll fails), no mouse device; with the probe off,
   DirectInputCreateA fails as always. hl_game_ffb_probe (headless_game.c) points the game's FF at the player's car
   when no control binding did. */
int hl_ffb_probe;
static const char *hl_ffb_types[13] = { "constant", "ramp", "custom", "square", "sine", "triangle", "sawup",
                                        "sawdown", "spring", "spring", "damper", "inertia", "friction" };
typedef struct { void **vt; int id; int type; } HlFakeCom;
/* DIEFFECT (DirectInput 5): the game passes an effect slot of g_effect_table (seg060 EFF(n)), in the data block
   with the i686 layout (0x34 bytes); its pointers are in the mirror on x86-64 (DFIELD/DPTR, spec R09b T11) */
typedef struct {
    DWORD dwSize, dwFlags, dwDuration, dwSamplePeriod, dwGain, dwTriggerButton, dwTriggerRepeatInterval, cAxes;
    DFIELD(DWORD *, rgdwAxes);
    DFIELD(LONG *, rglDirection);
    DFIELD(void *, lpEnvelope);
    DWORD cbTypeSpecificParams;
    DFIELD(void *, lpvTypeSpecificParams);
} DIEFFECT_PROBE;
static HlFakeCom hl_fdi, hl_fdev, hl_feff[30];
static int hl_neff;

/* the effect GUID (GUID_ConstantForce 13541c20 ... GUID_CustomForce 13541c2b) as the index of the game's type
   table g_effect_guids (seg060), whose 8 and 9 are both the spring */
static int hl_ffb_type_of(const GUID *g)
{
    static const int idx[12] = { 0, 1, 3, 4, 5, 6, 7, 9, 10, 11, 12, 2 };   /* by Data1 - 0x13541c20 */
    unsigned int d = g->Data1 - 0x13541c20;

    return d < 12 ? idx[d] : -1;
}

static void hl_ffb_log_effect(const char *what, HlFakeCom *e, const DIEFFECT_PROBE *p, DWORD flags);

void hl_ffb_note(int dev, int forced)
{
    if (forced)
        hl_log("ffb probe: no control bound to the pad: g_ffb_car = the player's car (dev %d)", dev);
    else
        hl_log("ffb probe: g_ffb_dev %d", dev);
}

static HRESULT __stdcall hl_fc_qi(HlFakeCom *t, const GUID *riid, void **out)
{
    (void)riid;
    *out = t;
    return 0;
}
static ULONG __stdcall hl_fc_ref(HlFakeCom *t) { (void)t; return 1; }
static HRESULT __stdcall hl_fc_fail1(HlFakeCom *t) { (void)t; return E_FAIL; }
static HRESULT __stdcall hl_fc_ok1(HlFakeCom *t) { (void)t; return 0; }
static HRESULT __stdcall hl_fc_fail2(HlFakeCom *t, void *a) { (void)t; (void)a; return E_FAIL; }
static HRESULT __stdcall hl_fc_ok2(HlFakeCom *t, void *a) { (void)t; (void)a; return 0; }
static HRESULT __stdcall hl_fc_fail3(HlFakeCom *t, void *a, void *b) { (void)t; (void)a; (void)b; return E_FAIL; }
static HRESULT __stdcall hl_fc_ok3(HlFakeCom *t, void *a, void *b) { (void)t; (void)a; (void)b; return 0; }
static HRESULT __stdcall hl_fc_ok4(HlFakeCom *t, void *a, void *b, void *c) { (void)t; (void)a; (void)b; (void)c; return 0; }
static HRESULT __stdcall hl_fc_fail5(HlFakeCom *t, void *a, void *b, void *c, void *d)
{ (void)t; (void)a; (void)b; (void)c; (void)d; return E_FAIL; }

/* IDirectInputA */
static HRESULT __stdcall hl_fdi_createdevice(HlFakeCom *t, const GUID *g, void **out, void *outer)
{
    (void)t; (void)outer;
    if (g->Data1 == 0x6f1d2b60) {           /* GUID_SysMouse: no mouse */
        *out = NULL;
        return E_FAIL;
    }
    *out = &hl_fdev;
    hl_log("ffb probe: CreateDevice %08lx", (unsigned long)g->Data1);
    return 0;
}
static HRESULT __stdcall hl_fdi_enumdevices(HlFakeCom *t, DWORD type, void *cb, void *ref, DWORD flags)
{
    static unsigned char inst[0x244];
    (void)t; (void)flags;
    memset(inst, 0, sizeof(inst));
    *(DWORD *)inst = sizeof(inst);
    *(DWORD *)(inst + 4) = 0x12345678;                      /* guidInstance */
    *(DWORD *)(inst + 0x24) = 4 | (4 << 8);                 /* joystick, gamepad */
    strcpy((char *)inst + 0x28, "FFB Probe Pad");
    strcpy((char *)inst + 0x12c, "FFB Probe Pad");
    hl_log("ffb probe: EnumDevices type %lu", (unsigned long)type);
    ((BOOL (__stdcall *)(void *, void *))cb)(inst, ref);
    return 0;
}
static void *hl_fdi_vt[8] = { hl_fc_qi, hl_fc_ref, hl_fc_ref, hl_fdi_createdevice, hl_fdi_enumdevices, hl_fc_ok2,
                              hl_fc_ok3, hl_fc_ok4 };

/* IDirectInputDevice2A */
static HRESULT __stdcall hl_fdev_getcaps(HlFakeCom *t, DWORD *caps)
{
    (void)t;
    caps[1] = 1 | 0x100;                    /* DIDC_ATTACHED | DIDC_FORCEFEEDBACK */
    caps[2] = 4 | (4 << 8);
    caps[3] = 2;                            /* axes */
    caps[4] = 4;                            /* buttons */
    caps[5] = 0;
    return 0;
}
static HRESULT __stdcall hl_fdev_getprop(HlFakeCom *t, DWORD prop, DWORD *ph)
{
    (void)t;
    ph[4] = prop == 6 ? 10000 : 0;          /* DIPROP_SATURATION full, the rest 0 */
    return 0;
}
static HRESULT __stdcall hl_fdev_setprop(HlFakeCom *t, DWORD prop, DWORD *ph)
{
    (void)t;
    if (prop == 7 || prop == 9)             /* DIPROP_FFGAIN, DIPROP_AUTOCENTER */
        hl_log("ffb probe: SetProperty %s %lu", prop == 7 ? "gain" : "autocenter", (unsigned long)ph[4]);
    return 0;
}
static HRESULT __stdcall hl_fdev_createeffect(HlFakeCom *t, const GUID *g, const DIEFFECT_PROBE *p, void **out,
                                              void *outer)
{
    HlFakeCom *e;
    (void)t; (void)outer;
    if (hl_neff >= 30)
        return E_FAIL;
    e = &hl_feff[hl_neff];
    e->id = hl_neff++;
    e->type = hl_ffb_type_of(g);
    *out = e;
    hl_ffb_log_effect("CreateEffect", e, p, 0xffffffff);
    return 0;
}
static HRESULT __stdcall hl_fdev_sendffcmd(HlFakeCom *t, DWORD cmd)
{
    (void)t;
    hl_log("ffb probe: SendForceFeedbackCommand %lx", (unsigned long)cmd);
    return 0;
}
static void *hl_fdev_vt[27] = {
    hl_fc_qi, hl_fc_ref, hl_fc_ref, hl_fdev_getcaps, hl_fc_ok4,         /* QI, AddRef, Release, GetCaps, EnumObjects */
    hl_fdev_getprop, hl_fdev_setprop, hl_fc_ok1, hl_fc_ok1,             /* Get/SetProperty, Acquire, Unacquire */
    hl_fc_fail3, hl_fc_fail5, hl_fc_ok2, hl_fc_ok2, hl_fc_ok3,          /* GetDeviceState/Data, SetDataFormat,
                                                                           SetEventNotification, SetCooperativeLevel */
    hl_fc_ok4, hl_fc_fail2, hl_fc_ok3, hl_fc_ok4,                       /* GetObjectInfo, GetDeviceInfo,
                                                                           RunControlPanel, Initialize */
    hl_fdev_createeffect, hl_fc_ok4, hl_fc_fail3, hl_fc_fail2,          /* CreateEffect, EnumEffects, GetEffectInfo,
                                                                           GetForceFeedbackState */
    hl_fdev_sendffcmd, hl_fc_ok4, hl_fc_ok2, hl_fc_fail1, hl_fc_fail5   /* SendFFCommand, EnumCreatedEffectObjects,
                                                                           Escape, Poll (no input), SendDeviceData */
};

/* IDirectInputEffect */
static HRESULT __stdcall hl_feff_setparams(HlFakeCom *e, const DIEFFECT_PROBE *p, DWORD flags)
{
    hl_ffb_log_effect("SetParameters", e, p, flags);
    return 0;
}
static HRESULT __stdcall hl_feff_start(HlFakeCom *e, DWORD iter, DWORD flags)
{
    hl_log("ffb probe: effect %d (%s) Start %lu %lx", e->id, e->type >= 0 ? hl_ffb_types[e->type] : "?",
           (unsigned long)iter, (unsigned long)flags);
    return 0;
}
static HRESULT __stdcall hl_feff_stop(HlFakeCom *e)
{
    hl_log("ffb probe: effect %d (%s) Stop", e->id, e->type >= 0 ? hl_ffb_types[e->type] : "?");
    return 0;
}
static void *hl_feff_vt[13] = { hl_fc_qi, hl_fc_ref, hl_fc_ref, hl_fc_ok4, hl_fc_ok2, hl_fc_ok3, hl_feff_setparams,
                                hl_feff_start, hl_feff_stop, hl_fc_ok2, hl_fc_ok1, hl_fc_ok1, hl_fc_ok2 };

/* the DIEFFECT and its type specific data: magnitude (constant), magnitude/offset/phase/period (periodic) */
static void hl_ffb_log_effect(const char *what, HlFakeCom *e, const DIEFFECT_PROBE *p, DWORD flags)
{
    const LONG *tp = (const LONG *)DPTR(void *, p->lpvTypeSpecificParams);
    const LONG *dir = (const LONG *)DPTR(LONG *, p->rglDirection);
    char td[96] = "";

    if (tp != NULL) {
        if (e->type == 0)
            sprintf(td, "mag %ld", (long)tp[0]);
        else if (e->type >= 3 && e->type <= 7)
            sprintf(td, "mag %lu off %ld phase %lu period %lu", (unsigned long)tp[0], (long)tp[1],
                    (unsigned long)tp[2], (unsigned long)tp[3]);
        else if (e->type == 8 || e->type == 9)
            sprintf(td, "cond off %ld pos %ld neg %ld", (long)tp[0], (long)tp[1], (long)tp[2]);
    }
    hl_log("ffb probe: effect %d (%s) %s flags %lx dur %ld gain %lu dir %ld %s", e->id,
           e->type >= 0 ? hl_ffb_types[e->type] : "?", what, (unsigned long)flags, (long)p->dwDuration,
           (unsigned long)p->dwGain, dir != NULL ? (long)dir[0] : -1L, td);
}

static HRESULT __stdcall hl_DirectInputCreateA(HINSTANCE inst, DWORD ver, void **out, void *outer)
{
    (void)inst; (void)ver; (void)outer;
    if (hl_ffb_probe && out != NULL) {
        int i;

        hl_fdi.vt = hl_fdi_vt;
        hl_fdev.vt = hl_fdev_vt;
        for (i = 0; i < 30; i++)
            hl_feff[i].vt = hl_feff_vt;
        *out = &hl_fdi;
        hl_log("ffb probe: DirectInputCreateA %lx", (unsigned long)ver);
        return 0;
    }
    if (out != NULL)
        *out = NULL;
    return E_FAIL;
}

static void hl_replace(int slot, void *fn)
{
    void **p = hl_slot_addr(slot);
    DWORD old;

    if (p == NULL)                                  /* not in this build (headless.h) */
        return;
    VirtualProtect(p, sizeof(*p), PAGE_READWRITE, &old);
    hl_real[slot] = *p;
    *p = fn;
    VirtualProtect(p, sizeof(*p), old, &old);
}

/* ---- keys ---- */
static const struct { const char *name; int vk, scan, ext; } hl_keys[] = {
    { "enter", VK_RETURN, 0x1c, 0 }, { "esc", VK_ESCAPE, 0x01, 0 }, { "space", VK_SPACE, 0x39, 0 },
    { "tab", VK_TAB, 0x0f, 0 }, { "backspace", VK_BACK, 0x0e, 0 },
    { "up", VK_UP, 0x48, 1 }, { "down", VK_DOWN, 0x50, 1 }, { "left", VK_LEFT, 0x4b, 1 }, { "right", VK_RIGHT, 0x4d, 1 },
    { "pgup", VK_PRIOR, 0x49, 1 }, { "pgdn", VK_NEXT, 0x51, 1 }, { "home", VK_HOME, 0x47, 1 }, { "end", VK_END, 0x4f, 1 },
    { "insert", VK_INSERT, 0x52, 1 }, { "delete", VK_DELETE, 0x53, 1 },
    { "shift", VK_SHIFT, 0x2a, 0 }, { "ctrl", VK_CONTROL, 0x1d, 0 }, { "alt", VK_MENU, 0x38, 0 },
};

static int hl_key_lookup(const char *name, int *vk, int *scan, int *ext)
{
    size_t i;

    for (i = 0; i < sizeof(hl_keys) / sizeof(hl_keys[0]); i++) {
        if (stricmp(hl_keys[i].name, name) == 0) {
            *vk = hl_keys[i].vk;
            *scan = hl_keys[i].scan;
            *ext = hl_keys[i].ext;
            return 1;
        }
    }
    if ((name[0] == 'f' || name[0] == 'F') && isdigit((unsigned char)name[1])) {
        int n = atoi(name + 1);
        if (n >= 1 && n <= 12) {
            *vk = VK_F1 + n - 1;
            *scan = n <= 10 ? 0x3b + n - 1 : 0x57 + n - 11;
            *ext = 0;
            return 1;
        }
    }
    if (name[1] == 0 && isalnum((unsigned char)name[0])) {
        *vk = toupper((unsigned char)name[0]);
        *scan = (int)MapVirtualKeyA((UINT)*vk, 0);
        *ext = 0;
        return 1;
    }
    if (name[0] == '0' && (name[1] == 'x' || name[1] == 'X')) {    /* virtual key by number (record mode) */
        *vk = (int)strtol(name, NULL, 16);
        *scan = (int)MapVirtualKeyA((UINT)*vk, 0);
        *ext = 0;
        return *vk != 0;
    }
    return 0;
}

/* the character a key types, 0 for none */
static int hl_key_char(int vk)
{
    if (vk == VK_RETURN || vk == VK_ESCAPE || vk == VK_SPACE || vk == VK_TAB || vk == VK_BACK)
        return vk;
    if (vk >= 'A' && vk <= 'Z')
        return vk + 32;
    if (vk >= '0' && vk <= '9')
        return vk;
    return 0;
}

/* bit 25 of lParam (reserved in key messages; the game reads only the count, scan code and bits 24, 30 and 31)
   marks the keys the script posts, so the watch mode tells them from the player's; TranslateMessage copies it to
   the WM_CHAR it makes */
#define HL_MARK ((LPARAM)1 << 25)

/* keys the script holds down, released when a watch-mode script is cancelled */
static struct { char down; short scan, ext; } hl_held[256];

/* WM_KEYDOWN or WM_KEYUP */
static void hl_post_key(int vk, int scan, int ext, int up)
{
    LPARAM lp = 1 | ((LPARAM)scan << 16) | ((LPARAM)ext << 24) | HL_MARK;

    if (up)
        lp |= (LPARAM)3 << 30;
    if (hl_det)
        hl_game_key(vk, (unsigned int)lp, up, hl_key_char(vk));    /* in step with the clock, char included */
    else {
        /* straight into the game's queue with the mark (spec R07 T03; through PostMessageA and SDL it was lost),
           and the WM_CHAR that TranslateMessage made, as a translated one */
        sdlp_hl_post(up ? WM_KEYUP : WM_KEYDOWN, (unsigned int)vk, (unsigned int)lp, 0);
        if (!up && hl_key_char(vk) != 0)
            sdlp_hl_post(WM_CHAR, (unsigned int)hl_key_char(vk), (unsigned int)(lp & ~((LPARAM)3 << 30)), 1);
    }
    hl_held[vk & 0xff].down = (char)!up;
    hl_held[vk & 0xff].scan = (short)scan;
    hl_held[vk & 0xff].ext = (short)ext;
}

static void hl_post_char(int vk, int scan)
{
    if (hl_key_char(vk) == 0)
        return;
    sdlp_hl_post(WM_CHAR, (unsigned int)hl_key_char(vk), (unsigned int)(1 | ((LPARAM)scan << 16) | HL_MARK), 0);
}

/* Sleep by the clock (one Sleep(10) lasts ~15.6 ms at the default timer resolution, so counting them made every
   wait ~1.5 times longer); ends early when the script is cancelled */
static void hl_sleep(int ms)
{
    DWORD end = hl_now() + (DWORD)ms;
    int left;

    while (!hl_cancel && (left = (int)(end - hl_now())) > 0) {
        if (hl_script_sync)
            hl_script_yield();
        else
            Sleep(left < 10 ? (DWORD)left : 10);
    }
}

/* ---- script ---- */
static HANDLE hl_main_th;                   /* the game's main thread (hl_init), for its priority in the log */
static void hl_dump_threads(void);
static char hl_script_path[MAX_PATH];

static void hl_wait_ticks(int n)
{
    int start = hl_game_ticks();

    while (hl_game_ticks() - start < n && !hl_cancel) {
        if (hl_script_sync)
            hl_script_yield();
        else
            Sleep(5);
    }
}

/* ends the process at once (kill, a failed check, the watchdog), with the trace written out first: the trace of a
   failed run is the one worth reading. The WAV only from the script thread (kill, a failed check), where the main
   thread waits in the clock and is not writing audio; the watchdog (main thread possibly anywhere) leaves it. */
#ifdef NFS4_COVERAGE
int __llvm_profile_write_file(void);    /* Clang's profile runtime (the build of tools/coverage.py, spec A09) */
#endif
static void hl_end(UINT code, int finish_wav)
{
    if (hl_trace_file != NULL)
        fflush(hl_trace_file);
    if (hl_det && finish_wav)
        hls_finish();
#ifdef NFS4_COVERAGE
    __llvm_profile_write_file();        /* the process ends without its atexit: the coverage of a kill or a failure */
#endif
    TerminateProcess(GetCurrentProcess(), code);
}

/* the end of a session of the debugging channel: from the script thread, the main thread stopped */
void hl_debug_end(int code)
{
    if (hl_mode_debug)
        remove(HL_HOLD_FILE);
    hl_end((UINT)code, 1);
}

/* a failed check ends the test: log, thread dump, exit code 3 */
static void hl_fail(int lineno, const char *what, const char *arg)
{
    if (hl_cancel)
        return;
    if (hl_debug_file[0] != 0) {        /* the debugging channel: only this command, whose waits all give up */
        hl_bprintf(hl_debug_err, sizeof(hl_debug_err), "%s%s%s", what, arg ? " " : "", arg ? arg : "");
        hl_log("FAIL (debug): %s", hl_debug_err);
        hl_cancel = 1;
        return;
    }
    if (hl_mode_watch) {                /* watch mode: only the script stops, the player goes on */
        hl_log("FAIL line %d: %s %s; script stopped", lineno, what, arg ? arg : "");
        hl_cancel = 1;
        return;
    }
    hl_log("FAIL line %d: %s %s", lineno, what, arg ? arg : "");
    hl_dump_threads();
    hl_dump_streams();
    hl_end(3, 1);
}

/* the screen is current and its selection has not moved for 300 ms: the entry animation of a menu moves the
   selection by itself for about half a second */
static int hl_menu_settled(const char *screen)
{
    static int last_sel = -2;
    static DWORD since;
    HlMenuState m;

    hl_game_menu_state(&m);
    if (m.screen == NULL || stricmp(m.screen, screen) != 0) {
        last_sel = -2;
        return 0;
    }
    if (m.sel != last_sel) {
        last_sel = m.sel;
        since = hl_now();
        return 0;
    }
    return hl_now() - since >= 300;
}

/* waitui: a dialog up and taking keys (faded in) for 100 ms; waitui off: no dialog */
static int hl_ui_settled(const char *want_off)
{
    static DWORD since;
    static int was;
    HlMenuState m;
    int ready;

    hl_game_menu_state(&m);
    if (want_off != NULL)
        return m.ui == 0;
    ready = m.ui != 0 && m.ui_ready;
    if (!ready) {
        was = 0;
        return 0;
    }
    if (!was) {
        was = 1;
        since = hl_now();
    }
    return hl_now() - since >= 100;
}

static int hl_ui_active(void)
{
    HlMenuState m;

    hl_game_menu_state(&m);
    return m.ui != 0;
}

/* select: the selection moved since hl_sel_mark() */
static int hl_sel_base;
static void hl_sel_mark(void)
{
    HlMenuState m;

    hl_game_menu_state(&m);
    hl_sel_base = m.sel;
}

static int hl_sel_moved(const char *arg)
{
    HlMenuState m;

    (void)arg;
    hl_game_menu_state(&m);
    return m.sel != hl_sel_base;
}

/* selectidx: the selection moved to a real entry (it reads 100 while the highlight moves) */
static int hl_sel_landed(const char *arg)
{
    HlMenuState m;

    (void)arg;
    hl_game_menu_state(&m);
    return m.sel != hl_sel_base && m.sel >= 0 && m.sel != 100;
}

/* the selected entry of the current frontend screen has this index (selectidx) */
static int hl_sel_is(int idx)
{
    HlMenuState m;

    hl_game_menu_state(&m);
    return m.sel == idx;
}

static int hl_link_is(const char *prefix)
{
    HlMenuState m;

    hl_game_menu_state(&m);
    return m.link != NULL && m.kind >= 0 && strnicmp(m.link, prefix, strlen(prefix)) == 0;
}

/* focus/click/answer (spec A09 T02): the menu's selection (or the dialog's focused button) has been the target for
   100 ms. The hover of the game moves the selection at its next frame; the 100 ms make sure that no other entry
   (one on top, a panel) takes it back. */
static int hl_focus_want, hl_focus_ui, hl_focus_was;
static int hl_focus_settled(const char *arg)
{
    static DWORD since;
    HlMenuState m;
    int on;

    (void)arg;
    hl_game_menu_state(&m);
    /* a dialog: one of the modes whose focused button follows the mouse (1, 3, 4, 5; hl_game_ui_focus) */
    on = hl_focus_ui ? (m.ui == 1 || (m.ui >= 3 && m.ui <= 5)) && m.ui_ready && m.ui_sel == hl_focus_want
                     : m.ui == 0 && m.sel == hl_focus_want;
    if (!on) {
        hl_focus_was = 0;
        return 0;
    }
    if (!hl_focus_was) {
        hl_focus_was = 1;
        since = hl_now();
    }
    return hl_now() - since >= 100;
}

/* waits up to ms for cond(arg); 1 when it became true */
static int hl_wait_for(int (*cond)(const char *), const char *arg, int ms)
{
    DWORD t = hl_now();

    while (!cond(arg) && !hl_cancel) {
        if ((int)(hl_now() - t) > ms)
            return 0;
        if (hl_script_sync)
            hl_script_yield();
        else
            Sleep(10);
    }
    return 1;
}

static int hl_race_running(const char *arg)
{
    static int last = -1;
    HlRaceState r;
    int moved;

    (void)arg;
    hl_game_race_state(&r);
    moved = r.sim_tick > 0 && last >= 0 && r.sim_tick != last && r.race_over == 0;
    last = r.sim_tick;
    return moved;
}

static int hl_sim_target;
/* waitreplay: a replay plays back (after a finished race the game replays it, spec A02) */
static int hl_replay_playing(const char *arg)
{
    HlRaceState r;

    (void)arg;
    hl_game_race_state(&r);
    return hl_game_playback() >= 2 && r.sim_tick > 0;
}

static int hl_sim_reached(const char *arg)
{
    HlRaceState r;

    (void)arg;
    hl_game_race_state(&r);
    return r.sim_tick >= hl_sim_target;
}

static int hl_race_over(const char *arg)
{
    HlRaceState r;

    (void)arg;
    hl_game_race_state(&r);
    return r.race_over != 0;
}

/* a key press: down, 60 ms, up. The window thread's TranslateMessage makes the WM_CHAR of a posted WM_KEYDOWN, as for
   a real key (the frontend reads Enter and Esc from WM_CHAR); the race reads the key state, set for the 60 ms (two
   polls of the 32 Hz control thread). */
static void hl_tap(int vk, int scan, int ext)
{
    hl_post_key(vk, scan, ext, 0);
    hl_sleep(60);
    hl_post_key(vk, scan, ext, 1);
    hl_sleep(40);
}

/* focus, click and answer: the mouse on the target, the selection settled there (else a failure); with enter, then
   Enter. ui: target is a dialog's button number, else an entry of the current screen. */
static void hl_focus(int lineno, const char *cmd, const char *target, int ui, int enter)
{
    static const char *why[] = { "", "not found", "not selectable", "dialog up", "no dialog", "no buttons" };
    char what[64];
    int r, i, vk, scan, ext;
    HlMenuState m;

    if (target == NULL) {
        hl_fail(lineno, cmd, "no target");
        return;
    }
    if (ui) {
        r = hl_game_ui_focus(atoi(target));
        hl_focus_want = atoi(target);
    } else {
        r = hl_game_menu_focus(target);
        hl_focus_want = r;
    }
    hl_focus_ui = ui;
    hl_focus_was = 0;
    /* a dialog without buttons (a message box, -4) can turn into the one with them (psaudio's music type: [Please
       Wait], then the choice): it is waited for as the selection is */
    if (r < 0 && !(ui && r == -4)) {
        hl_bprintf(what, sizeof(what), "%s: %s", cmd, why[ui && r == -3 ? 4 : ui && r == -4 ? 5 : -r]);
        hl_fail(lineno, what, target);
        return;
    }
    /* the game can move the mouse itself (the entry animation of a screen ends on an entry of its own): the mouse
       goes back on the target every 200 ms until the selection has settled there */
    for (i = 0; !hl_wait_for(hl_focus_settled, NULL, 200) && !hl_cancel; i++) {
        if (i == 15)
            break;
        r = ui ? hl_game_ui_focus(hl_focus_want) : hl_game_menu_focus(target);
        if ((r < 0 && !(ui && r == -4)) || (!ui && r != hl_focus_want))
            break;
    }
    if (!hl_focus_settled(NULL)) {
        hl_game_menu_state(&m);
        if (ui && r < 0)
            hl_bprintf(what, sizeof(what), "%s: %s", cmd, why[r == -3 ? 4 : r == -4 ? 5 : -r]);
        else
            hl_bprintf(what, sizeof(what), "%s: selection is %d, not %d", cmd, ui ? m.ui_sel : m.sel,
                       hl_focus_want);
        hl_fail(lineno, what, target);
        return;
    }
    hl_game_menu_state(&m);
    hl_log("line %d: %s %s (%s %d: %s)", lineno, cmd, target, ui ? "button" : "entry", hl_focus_want,
           ui ? (m.ui_text ? m.ui_text : "-") : (m.link ? m.link : "-"));
    if (enter) {
        hl_key_lookup("enter", &vk, &scan, &ext);
        hl_tap(vk, scan, ext);
    }
}

/* strtok with a state of its own: the script has its thread, and glibc keeps that of strtok for the whole process,
   the game's calls on the main thread included (spec A06 T03) */
static char *hl_strtok(char *s, const char *delim, char **state)
{
#ifdef _WIN32
    return strtok_s(s, delim, state);
#else
    return strtok_r(s, delim, state);
#endif
}

/* one line of a script, or of the debugging channel; 0 when the script ends there */
static int hl_script_line(char *line, int lineno)
{
    char *cmd, *a, *b, *p, *tok = NULL;
    int vk, scan, ext, n, i;

    /* '#' starts a comment at the start of the line or before a blank; #index (focus) is an argument */
    for (p = line; *p == ' ' || *p == '\t'; p++)
        ;
    if (*p == '#')
        *p = 0;
    for (; *p != 0; p++)
        if (*p == '#' && (p[1] == 0 || isspace((unsigned char)p[1]))) {
            *p = 0;
            break;
        }
    cmd = hl_strtok(line, " \t\r\n", &tok);
    if (cmd == NULL)
        return 1;
    a = hl_strtok(NULL, " \t\r\n", &tok);
    b = hl_strtok(NULL, "\r\n", &tok);
    if (b != NULL) {                    /* the rest of the line, without the blanks around it */
        while (*b == ' ' || *b == '\t')
            b++;
        for (p = b + strlen(b); p > b && (p[-1] == ' ' || p[-1] == '\t'); )
            *--p = 0;
        if (*b == 0)
            b = NULL;
    }
    if (stricmp(cmd, "wait") == 0 && a != NULL) {
        hl_sleep(atoi(a));
    } else if (stricmp(cmd, "waitticks") == 0 && a != NULL) {
        hl_wait_ticks(atoi(a));
    } else if ((stricmp(cmd, "key") == 0 || stricmp(cmd, "down") == 0 || stricmp(cmd, "up") == 0)
               && a != NULL && hl_key_lookup(a, &vk, &scan, &ext)) {
        /* logged before the key goes out: the game reacts within a frame, before a tap is over */
        hl_log("line %d: %s %s", lineno, cmd, a);
        if (stricmp(cmd, "down") == 0) {
            hl_post_key(vk, scan, ext, 0);
        } else if (stricmp(cmd, "up") == 0) {
            hl_post_key(vk, scan, ext, 1);
        } else {
            n = b != NULL ? atoi(b) : 1;
            for (i = 0; i < n; i++)
                hl_tap(vk, scan, ext);
        }
    } else if (stricmp(cmd, "char") == 0 && a != NULL && hl_key_lookup(a, &vk, &scan, &ext)) {
        /* WM_CHAR alone (what TranslateMessage would make of the key) */
        hl_post_char(vk, scan);
        hl_log("line %d: char %s", lineno, a);
    } else if (stricmp(cmd, "hold") == 0 && a != NULL && hl_key_lookup(a, &vk, &scan, &ext)) {
        hl_log("line %d: hold %s %s", lineno, a, b ? b : "");
        hl_post_key(vk, scan, ext, 0);
        hl_sleep(b ? atoi(b) : 1000);
        hl_post_key(vk, scan, ext, 1);
    } else if (stricmp(cmd, "holdsim") == 0 && a != NULL && b != NULL && hl_key_lookup(a, &vk, &scan, &ext)) {
        /* hold for n simulation ticks (64 per second of race), whatever the speed of the machine */
        HlRaceState r;
        hl_post_key(vk, scan, ext, 0);
        hl_game_race_state(&r);
        hl_sim_target = r.sim_tick + atoi(b);
        if (!hl_wait_for(hl_sim_reached, NULL, 600000))
            hl_fail(lineno, "holdsim", a);
        hl_post_key(vk, scan, ext, 1);
        hl_log("line %d: holdsim %s %s", lineno, a, b);
    } else if (stricmp(cmd, "waitui") == 0) {
        int off = a != NULL && stricmp(a, "off") == 0;
        if (!hl_wait_for(hl_ui_settled, off ? "off" : NULL, 30000))
            hl_fail(lineno, "waitui", a);
        hl_log("line %d: ui %s", lineno, off ? "off" : "ready");
    } else if (stricmp(cmd, "waitmenu") == 0 && a != NULL) {
        if (!hl_wait_for(hl_menu_settled, a, b ? atoi(b) : 60000))
            hl_fail(lineno, "waitmenu", a);
        hl_log("line %d: menu %s", lineno, a);
    } else if (stricmp(cmd, "select") == 0 && a != NULL) {
        /* down (or the key given) until the selected entry's codelink starts with a (at most n presses, 20) */
        char kname[16] = "down";
        n = 20;
        if (b != NULL)
            sscanf(b, "%d %15s", &n, kname);
        if (!hl_key_lookup(kname, &vk, &scan, &ext))
            hl_fail(lineno, "select: bad key", kname);
        for (i = 0; !hl_link_is(a) && !hl_cancel; i++) {
            if (i == n)
                hl_fail(lineno, "select", a);
            hl_sel_mark();
            hl_tap(vk, scan, ext);
            hl_wait_for(hl_sel_moved, NULL, 500);
        }
        hl_log("line %d: selected %s", lineno, a);
    } else if (stricmp(cmd, "selectidx") == 0 && a != NULL) {
        /* as select, for entries without a codelink: until the selected entry's index is a */
        char kname[16] = "down";
        int want = atoi(a);
        n = 20;
        if (b != NULL)
            sscanf(b, "%d %15s", &n, kname);
        if (!hl_key_lookup(kname, &vk, &scan, &ext))
            hl_fail(lineno, "selectidx: bad key", kname);
        for (i = 0; !hl_sel_is(want) && !hl_cancel; i++) {
            if (i == n)
                hl_fail(lineno, "selectidx", a);
            hl_sel_mark();
            hl_tap(vk, scan, ext);
            hl_wait_for(hl_sel_landed, NULL, 1000);
        }
        hl_sleep(300);                  /* the highlight settles: an Enter right after a move can be lost */
        hl_log("line %d: selected index %s", lineno, a);
    } else if (stricmp(cmd, "focus") == 0 || stricmp(cmd, "click") == 0) {
        hl_focus(lineno, cmd, a, 0, stricmp(cmd, "click") == 0);
    } else if (stricmp(cmd, "answer") == 0) {
        hl_focus(lineno, cmd, a, 1, 1);
    } else if (stricmp(cmd, "dismissui") == 0) {
        /* Enter while a frontend dialog is up, at most 5 times; with a key, that key before each Enter (left: the
           Yes of a dialog that opens on Cancel). Nothing when no dialog is up: a script step that holds whether a
           dialog opens or not (the knockout's forfeit, spec R09c D45) */
        int kvk = 0, kscan = 0, kext = 0;
        if (a != NULL && !hl_key_lookup(a, &kvk, &kscan, &kext))
            hl_fail(lineno, "dismissui: bad key", a);
        hl_key_lookup("enter", &vk, &scan, &ext);
        for (i = 0; i < 5 && hl_ui_active() && !hl_cancel; i++) {
            if (a != NULL) {
                hl_tap(kvk, kscan, kext);
                hl_sleep(300);
            }
            hl_tap(vk, scan, ext);
            hl_sleep(500);
        }
        hl_log("line %d: dismissui (%d)", lineno, i);
    } else if (stricmp(cmd, "waitrace") == 0) {
        if (!hl_wait_for(hl_race_running, NULL, a ? atoi(a) : 120000))
            hl_fail(lineno, "waitrace", a);
        hl_log("line %d: race running", lineno);
    } else if (stricmp(cmd, "waitsim") == 0 && a != NULL) {
        HlRaceState r;
        hl_game_race_state(&r);
        hl_sim_target = r.sim_tick + atoi(a);
        if (!hl_wait_for(hl_sim_reached, NULL, b ? atoi(b) : 120000))
            hl_fail(lineno, "waitsim", a);
        hl_log("line %d: sim tick %d", lineno, hl_sim_target);
    } else if (stricmp(cmd, "textures") == 0 && a != NULL && (stricmp(a, "compare") == 0 || stricmp(a, "reload") == 0)) {
        if (stricmp(a, "compare") == 0)
            sdlv_tex_compare();
        else
            sdlv_tex_reload();
    } else if (stricmp(cmd, "autodrive") == 0 && a != NULL) {
        if (stricmp(a, "toggle") == 0)
            autodrive_toggle();     /* as Pause/Break in the SDL build */
        else
            autodrive_set_mode(atoi(a));
        hl_log("line %d: autodrive %s", lineno, a);
    } else if (stricmp(cmd, "seed") == 0 && a != NULL) {
        hl_game_set_rand_seed((int)strtol(a, NULL, 0));
        hl_log("line %d: seed %s", lineno, a);
    } else if (stricmp(cmd, "atsim") == 0 && a != NULL) {
        hl_sim_target = atoi(a);
        if (!hl_wait_for(hl_sim_reached, NULL, b ? atoi(b) : 600000))
            hl_fail(lineno, "atsim", a);
        hl_log("line %d: atsim %d", lineno, hl_sim_target);
    } else if (stricmp(cmd, "waitreplay") == 0) {
        if (!hl_wait_for(hl_replay_playing, NULL, a ? atoi(a) : 120000))
            hl_fail(lineno, "waitreplay", a);
        hl_log("line %d: replay playing", lineno);
    } else if (stricmp(cmd, "waitover") == 0) {
        if (!hl_wait_for(hl_race_over, NULL, a ? atoi(a) : 120000))
            hl_fail(lineno, "waitover", a);
        hl_log("line %d: race over", lineno);
    } else if (stricmp(cmd, "log") == 0) {
        hl_log("line %d: %s%s%s", lineno, a ? a : "", b ? " " : "", b ? b : "");
    } else if (stricmp(cmd, "close") == 0) {
        hl_log("line %d: close", lineno);
        PostMessageA((HWND)hl_game_hwnd(), WM_CLOSE, 0, 0);
    } else if (stricmp(cmd, "kill") == 0) {
        hl_log("line %d: kill %s", lineno, a ? a : "0");
        hl_end(a ? (UINT)atoi(a) : 0, 1);
    } else if (stricmp(cmd, "dump") == 0) {
        hl_log("line %d: dump", lineno);
        hl_dump_threads();
        hl_dump_streams();
    } else if (stricmp(cmd, "end") == 0) {
        return 0;
    } else {
        hl_log("line %d: bad command '%s'", lineno, cmd);
        if (hl_debug_file[0] != 0)
            hl_fail(lineno, "bad command", cmd);
    }
    return 1;
}

/* the debugging channel's command script (hl_debug.c, spec A14): one line, with the turn of the script's thread; NULL,
   or why it failed: there a failure leaves the game stopped instead of ending it (hl_fail) */
const char *hl_debug_script(char *line)
{
    hl_debug_err[0] = 0;
    hl_script_line(line, 0);
    hl_cancel = 0;
    return hl_debug_err[0] != 0 ? hl_debug_err : NULL;
}

static void hl_script_thread(void *arg)
{
    FILE *f;
    char line[512];
    int lineno = 0, i;

    (void)arg;
    if (hl_script_sync)
        WaitForSingleObject(hl_step_ev, INFINITE);  /* the first tick */
    while (hl_game_hwnd() == 0) {
        if (hl_script_sync)
            hl_script_yield();
        else
            Sleep(10);
    }
    hl_log("window ready; script %s", hl_script_path);
    {
        /* spec A01: the [NFS4] SingleProcAffinity of the ini (seg134) is in place by now */
        DWORD_PTR pmask, smask;

        if (GetProcessAffinityMask(GetCurrentProcess(), &pmask, &smask))
            hl_log("affinity %08lx (system %08lx); main thread priority %d", (unsigned long)pmask,
                   (unsigned long)smask, hl_main_th != NULL ? GetThreadPriority(hl_main_th) : -99);
    }
    if (hl_debug_file[0] != 0) {
        hl_debug_run(hl_debug_file);                /* returns only in the window, when it cannot listen */
        return;
    }
    f = fopen(hl_script_path, "r");
    if (f == NULL) {
        hl_log("no script");
        hl_script_release();
        return;
    }
    while (!hl_cancel && fgets(line, sizeof(line), f) != NULL) {
        lineno++;
        if (!hl_script_line(line, lineno))
            break;
    }
    fclose(f);
    hl_script_release();
    if (hl_cancel) {
        for (i = 0; i < 256; i++)
            if (hl_held[i].down)
                hl_post_key(i, hl_held[i].scan, hl_held[i].ext, 1);
        hl_log("script stopped at line %d; the player goes on", lineno);
        return;
    }
    hl_log("script done");
}

#ifdef _WIN32
/* thread dump: EIP, ESP and the top of the stack of every other thread of the process (by name: OW's import
   libraries lack the toolhelp and OpenThread entries); tools/headless_run.py turns the addresses into symbols */
typedef HANDLE (__stdcall *snap_fn)(DWORD, DWORD);
typedef BOOL (__stdcall *t32_fn)(HANDLE, THREADENTRY32 *);
typedef HANDLE (__stdcall *openthread_fn)(DWORD, BOOL, DWORD);

static void hl_dump_threads(void)
{
    HMODULE k = GetModuleHandleA("kernel32.dll");
    snap_fn snap = (snap_fn)GetProcAddress(k, "CreateToolhelp32Snapshot");
    t32_fn first = (t32_fn)GetProcAddress(k, "Thread32First");
    t32_fn next = (t32_fn)GetProcAddress(k, "Thread32Next");
    openthread_fn openthread = (openthread_fn)GetProcAddress(k, "OpenThread");
    DWORD pid = GetCurrentProcessId(), self = GetCurrentThreadId();
    THREADENTRY32 te;
    HANDLE s, th;
    CONTEXT ctx;
    char line[HL_DUMPLINE];
    uintptr_t *sp;
    int more, i, n;

    if (snap == NULL || first == NULL || next == NULL || openthread == NULL)
        return;
    s = snap(TH32CS_SNAPTHREAD, 0);
    if (s == INVALID_HANDLE_VALUE)
        return;
    te.dwSize = sizeof(te);
    for (more = first(s, &te); more; te.dwSize = sizeof(te), more = next(s, &te)) {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == self)
            continue;
        th = openthread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE,
                        te.th32ThreadID);
        if (th == NULL)
            continue;
        SuspendThread(th);
        ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        if (GetThreadContext(th, &ctx)) {
            n = sprintf(line, "thread %lu prio %d eip " HL_PFMT " esp " HL_PFMT " stk", (unsigned long)te.th32ThreadID,
                        GetThreadPriority(th), HL_PVAL(CTX_IP(&ctx)), HL_PVAL(CTX_SP(&ctx)));
            sp = (uintptr_t *)CTX_SP(&ctx);
            for (i = 0; i < 24 && !IsBadReadPtr(sp + i, sizeof(*sp)); i++)
                n += sprintf(line + n, " " HL_PFMT, HL_PVAL(sp[i]));
            hl_log("%s", line);
        }
        ResumeThread(th);
        CloseHandle(th);
    }
    CloseHandle(s);
}
#else
/* thread dump (spec R10a T06): every other thread of the process (/proc/self/task) by a signal to it that copies its
   registers (hl_thread_regs, hl_posix.h) */
#include <dirent.h>

static void hl_dump_threads(void)
{
    DIR *d = opendir("/proc/self/task");
    struct dirent *e;
    DWORD self = GetCurrentThreadId();
    char line[HL_DUMPLINE];
    uint64_t ip, sp, stk[24];
    int i, n, k;

    if (d == NULL)
        return;
    while ((e = readdir(d)) != NULL) {
        DWORD tid = (DWORD)strtoul(e->d_name, NULL, 10);

        if (tid == 0 || tid == self)
            continue;
        k = hl_thread_regs(tid, &ip, &sp, stk, 24);
        if (k < 0)
            continue;
        n = sprintf(line, "thread %u prio 0 eip " HL_PFMT " esp " HL_PFMT " stk", tid, HL_PVAL(ip), HL_PVAL(sp));
        for (i = 0; i < k; i++)
            n += sprintf(line + n, " " HL_PFMT, HL_PVAL(stk[i]));
        hl_log("%s", line);
    }
    closedir(d);
}
#endif

/* time-critical and against the real clock in short steps (spec A01, D6): a main thread spinning on a single core
   (SingleProcAffinity=1) once held a plain Sleep(120 s) back by 104 s */
static void hl_watchdog_thread(void *arg)
{
    DWORD t0 = GetTickCount(), t = t0, now;

    (void)arg;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    while (t - t0 < (DWORD)hl_timeout_s * 1000) {
        Sleep(100);
        now = GetTickCount();
        if (hld_held)
            t0 += now - t;                          /* stopped by the debugging channel (spec A14) */
        t = now;
    }
    hl_log("watchdog: %d s, exit 124", hl_timeout_s);
    hl_dump_threads();
    hl_dump_streams();
    hl_end(124, 0);
}

/* monitor: logs the frontend state (screen, selected entry) whenever it changes */
static void hl_monitor_thread(void *arg)
{
    char cur[256], last[256] = "";
    HlMenuState m;
    HlRaceState r;
    int last_over = 0, last_tick = 0, moving = 0, last_weather = -1;
    char last_ini[128] = "";
    DWORD last_race = 0;

    (void)arg;
    for (;;) {
        hl_game_menu_state(&m);
        if (m.screen == NULL)
            strcpy(cur, "menu none");
        else if (m.kind < 0)
            sprintf(cur, "menu %.40s sel %d", m.screen, m.sel);
        else
            sprintf(cur, "menu %.40s sel %d kind %d link %.40s help %.60s", m.screen, m.sel, m.kind,
                    m.link != NULL ? m.link : "-", m.help != NULL ? m.help : "-");
        if (m.ui != 0)
            sprintf(cur + strlen(cur), " | ui %d%s [%.50s] focus %d [%.30s]", m.ui, m.ui_ready ? "" : " (fading)",
                    m.ui_msg != NULL ? m.ui_msg : "", m.ui_sel, m.ui_text != NULL ? m.ui_text : "");
        if (hl_trace_keys)
            sprintf(cur + strlen(cur), " | key %x rep %x q %d", m.last_key, m.rep_key, m.kbd_pending);
        if (strcmp(cur, last) != 0) {
            hl_log("%s", cur);
            strcpy(last, cur);
        }
        /* the race, once a second while the simulation runs, and when it ends */
        hl_game_race_state(&r);
        if (hl_mode_record)
            hl_rec_events(&m, &r);
        /* the moment the player's car starts or stops moving (the end of the start countdown, a crash) */
        if ((r.speed > 0.1f) != moving && r.sim_tick > 0 && r.race_over == 0) {
            moving = r.speed > 0.1f;
            hl_log("race sim %d: car %s (speed %.2f, node %d)", r.sim_tick, moving ? "moving" : "stopped",
                   (double)r.speed, r.node);
        }
        /* the track (its sky ini) and the weather of the race, when they change (spec A09 T05) */
        if (r.sim_tick > 0 && (strncmp(r.track_ini, last_ini, sizeof(last_ini) - 1) != 0
                               || r.weather != last_weather)) {
            snprintf(last_ini, sizeof(last_ini), "%s", r.track_ini);
            last_weather = r.weather;
            hl_log("race track %s weather %d", last_ini, r.weather);
        }
        if (r.race_over != last_over || (r.sim_tick != last_tick && GetTickCount() - last_race >= 1000)) {
            hl_log("race sim %d over %d lap %d node %d speed %.2f pos %.1f %.1f", r.sim_tick, r.race_over, r.lap,
                   r.node, (double)r.speed, (double)r.x, (double)r.z);
            last_over = r.race_over;
            last_tick = r.sim_tick;
            last_race = GetTickCount();
        }
        Sleep(20);
    }
}

/* ---- record mode (NFS4H_MODE=record): the game runs as usual (visible, its driver, sound, real input) and the
   keys that reach its window are written as a script for the headless mode: down/up with the real intervals, and
   waitmenu/waitrace where the frontend screen changes or the race starts, so the replay keeps in step even when
   loading takes a different time. Selection changes go in as comments. ---- */
static HANDLE hl_rec_file = INVALID_HANDLE_VALUE;
static DWORD hl_rec_last;
static volatile int hl_rec_racing;      /* the race simulation runs: keys go with atsim <tick> */

static void hl_rec_line(const char *text, int with_wait)
{
    char line[512];
    DWORD now = GetTickCount(), w;
    int n = 0;

    if (hl_rec_file == INVALID_HANDLE_VALUE)
        return;
    EnterCriticalSection(&hl_log_cs);
    if (with_wait && hl_rec_racing) {
        HlRaceState r;
        hl_game_race_state(&r);
        n = sprintf(line, "atsim %d\r\n", r.sim_tick);
    } else if (with_wait && now - hl_rec_last > 0)
        n = sprintf(line, "wait %lu\r\n", (unsigned long)(now - hl_rec_last));
    n += sprintf(line + n, "%.400s\r\n", text);
    WriteFile(hl_rec_file, line, (DWORD)n, &w, NULL);
    hl_rec_last = now;
    LeaveCriticalSection(&hl_log_cs);
}

/* the script name of a virtual key (hl_key_lookup reads it back) */
static void hl_key_name(int vk, char *out)
{
    size_t i;

    for (i = 0; i < sizeof(hl_keys) / sizeof(hl_keys[0]); i++) {
        if (hl_keys[i].vk == vk) {
            strcpy(out, hl_keys[i].name);
            return;
        }
    }
    if (vk >= VK_F1 && vk <= VK_F12)
        sprintf(out, "f%d", vk - VK_F1 + 1);
    else if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        sprintf(out, "%c", vk >= 'A' ? vk + 32 : vk);
    else
        sprintf(out, "0x%02x", vk);
}

/* a message on its way to the game's window, in the record and watch modes; 0: it does not reach the game */
static int hl_on_message(unsigned int msg, unsigned int wparam, unsigned int lparam)
{
    char name[16], text[64];

    /* watch mode: the player's first Esc (a key message without HL_MARK) cancels the script; it does not reach
       the game (no pause, no menu back), nor does its WM_CHAR */
    if (hl_mode_watch && (lparam & HL_MARK) == 0) {
        if (!hl_cancel && msg == WM_KEYDOWN && wparam == VK_ESCAPE) {
            hl_cancel = 1;
            hl_swallow_esc_char = 1;
            hl_log("Esc from the player: script cancelled");
            return 0;
        }
        if (hl_swallow_esc_char && msg == WM_CHAR && wparam == 0x1b) {
            hl_swallow_esc_char = 0;
            return 0;
        }
    }
    if (hl_mode_record) {
        switch (msg) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if ((lparam & (1UL << 30)) == 0) {          /* not an auto-repeat */
                hl_key_name((int)wparam, name);
                sprintf(text, "down %s", name);
                hl_rec_line(text, 1);
                hl_log("rec %s", text);
            }
            break;
        case WM_KEYUP:
        case WM_SYSKEYUP:
            hl_key_name((int)wparam, name);
            sprintf(text, "up %s", name);
            hl_rec_line(text, 1);
            hl_log("rec %s", text);
            break;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
            hl_rec_line("# mouse click: not replayable (no mouse in the headless mode)", 0);
            break;
        }
    }
    return 1;
}

/* the SDL build: the messages of the game's loop (sdlp_get_message), from SDL or from sdlp_hl_post (spec R07 T03);
   the mouse does not come as messages there, so a click is not noted */
static int hl_sdl_message(const unsigned int *m)
{
    return hl_on_message(m[0], m[1], m[2]);
}

/* record mode, from the monitor: a new frontend screen, the race starting, the race over */
static void hl_rec_events(const HlMenuState *m, const HlRaceState *r)
{
    static char screen[64] = "";
    static int sel = -2, last_tick = -1, over, seed_known, seed;
#define racing hl_rec_racing
    static DWORD tick_time;
    char text[256];

    if (!seed_known || hl_game_rand_seed() != seed) {   /* the frontend took a new seed from the clock */
        seed_known = 1;
        seed = hl_game_rand_seed();
        sprintf(text, "seed %d", seed);
        hl_rec_line(text, 0);
    }

    if (m->screen != NULL && strcmp(screen, m->screen) != 0) {
        strncpy(screen, m->screen, sizeof(screen) - 1);
        sprintf(text, "waitmenu %.60s", screen);
        hl_rec_line(text, 0);
        /* the seed after the screen: in the replay the frontend has taken its own by then, so this one stays */
        seed = hl_game_rand_seed();
        sprintf(text, "seed %d", seed);
        hl_rec_line(text, 0);
        sel = -2;
    }
    if (m->screen != NULL && m->sel != sel) {
        sel = m->sel;
        if (m->kind >= 0) {
            sprintf(text, "# sel %d %.60s", m->sel, m->link != NULL ? m->link : "-");
            hl_rec_line(text, 0);
        }
    }
    if (r->sim_tick != last_tick) {
        if (r->sim_tick > 0 && last_tick >= 0 && !racing && r->race_over == 0) {
            racing = 1;
            hl_rec_line("waitrace", 0);
        }
        last_tick = r->sim_tick;
        tick_time = GetTickCount();
    } else if (racing && GetTickCount() - tick_time > 500) {
        racing = 0;                                     /* paused, or the race is over */
    }
    if (r->race_over != over) {
        over = r->race_over;
        if (over)
            hl_rec_line("# race over", 0);
    }
}
#undef racing

static void hl_atexit(void)
{
    /* the video driver DLLs and opengl32.dll too: with the built-in driver (spec R04) none of the DLLs is loaded,
       only opengl32.dll (through SDL) */
    static const char *mods[] = { "nullthra.dll", "sdl3thra.dll", "voodoo2a.dll", "glide3x.dll", "opengl32.dll",
                                  "eacsnd.dll", "dinput.dll", "SilentPatchNFS90s.asi", "ddraw.dll", "d3dim700.dll",
                                  "dsound.dll" };
    char buf[256] = "modules:";
    size_t i;

    for (i = 0; i < sizeof(mods) / sizeof(mods[0]); i++) {
        if (GetModuleHandleA(mods[i]) != NULL) {
            strcat(buf, " ");
            strcat(buf, mods[i]);
        }
    }
    hl_log("%s", buf);
    if (hl_det) {
        hl_log("clock: %ld virtual ticks, %ld by the fallback", (long)hl_vticks, (long)hl_fallbacks);
        if (hl_stress_pct != 0)
            hl_log("stress: %ld points, %ld perturbed", (long)hl_stress_n, (long)hl_stress_hits);
        if (hl_trace_file != NULL)
            fflush(hl_trace_file);
        hls_finish();
    }
    hl_log("exit");
}

/* ---- deterministic clock (NFS4H_DET=1, headless mode only) ----
   The game's time only moves where its main thread waits for it, by a fixed amount, so a run does not depend on
   the speed of the machine or on thread scheduling:
   - the winmm timer never runs (timeSetEvent hands back an id and schedules nothing); hl_clock_advance() does the
     work of timer_thread_main, tick by tick, on the thread that waits (hl_game_clock_tick), and the 32 Hz control
     poll runs right there too (tick_timer_callback, HL_DET);
   - GetTickCount is the virtual clock (128 ticks a second, from 1000000 ms); the wall clock too (time() behind the
     game's thunk, GetLocalTime): 2000-01-01 00:00 UTC plus the virtual time;
   - the clock moves in HL_IDLE() (loops that wait on the clock), HL_FRAME(n) (the race loop, which does not wait),
     HL_ADVANCE_MS(ms) (real sleeps of the game) and 64 GetTickCount calls in a row with the same value, all on the
     main thread. Not in SleepEx: the game also sleeps to wait for its other threads (thread_create), and time that
     moved there would depend on the scheduling; and a sleep that waits for time calls GetTickCount in its loop
     (timer_start) or gets a hook;
   - fallback: when the clock has not moved for 2 s of real time (times NFS4H_SLOW), a helper thread moves it one tick and logs where
     the main thread is (a wait without a hook: add one there). A deterministic run has no fallback ticks. */
static DWORD hl_main_tid;
static volatile LONG hl_vticks;
static volatile LONG hl_fallbacks;
static CRITICAL_SECTION hl_clock_cs;

static DWORD hl_vbase = 1000000;    /* NFS4H_VBASE: GetTickCount at virtual tick 0 */

static DWORD hl_vms(void)
{
    return hl_vbase + (DWORD)(((unsigned long long)hl_vticks * 1000) / 128);
}

/* ---- null sound driver: the 19 iSND* functions of eacsnd.dll for the headless build (seg217 SND_DLL_* under
   NFS4_HEADLESS), on the model of src/platform/sdl_snd.c (contract: docs/platform/sound-contract.md). The game mixes
   everything itself; a driver only pulls the mixed audio (callback 1, mixer_render) and gives the sound engine its
   tick (callback 5) 100 times per second of audio, each 1/100 s chunk rendered after its tick. Here no device: with
   the deterministic clock, hls_pump() renders, on the main thread and under the game's g_snd_cs, the audio due by
   the virtual time (rate/128 frames a tick, in multiples of 16 as eacsnd), and the trace keeps its hash (channel
   A). serve (the game's timer callback thread, which never wakes with the virtual clock) does nothing. Without the
   deterministic clock the sound stays off (hl_game_setup). NFS4H_WAV=<file> also writes the audio as a WAV. ---- */
typedef void (__stdcall *hls_render_fn)(void *out, int frames);
typedef void (__stdcall *hls_voice_fn)(int voice);
typedef void (__cdecl *hls_tick_fn)(void);

static hls_render_fn hls_render;
static hls_voice_fn hls_voice;
static hls_tick_fn hls_tick;
static volatile int hls_on;             /* between start and stop */
static int hls_rate, hls_shift, hls_stereo, hls_s16;
static int hls_tick_left, hls_tick_n, hls_tick_acc;
static int hls_base;                   /* virtual tick of the start */
static unsigned long long hls_done;     /* frames rendered since the start */
static unsigned char hls_buf[4096 * 4];
/* channel A, over the current window: frames, hash of the bytes, sum of |sample| */
#define HLS_FNV 2166136261U
static unsigned int hls_wframes, hls_whash = HLS_FNV;
static unsigned long long hls_wabs;
static unsigned int hls_starts, hls_stops;
static FILE *hls_wav;
static unsigned int hls_wav_bytes;

#define HLS_CAPS_FORMATS 0x000f         /* u8 mono, u8 stereo, s16 mono, s16 stereo */
#define HLS_CAPS_RATES   0x3e00         /* 11025, 16000, 22050, 32000, 44100 */

static int __stdcall hls_dllversion(void) { return 0x120005; }

static int __stdcall hls_setfunctions(void *cb1, void *cb2, void *cb3, void *cb4, void *cb5, void *cb6, void *cb7,
                                      void *cb8)
{
    (void)cb3; (void)cb4; (void)cb6; (void)cb7; (void)cb8;
    hls_render = (hls_render_fn)cb1;
    hls_voice = (hls_voice_fn)cb2;
    hls_tick = (hls_tick_fn)cb5;
    return 0;
}

/* NFS4H_MMX=0: the game's MMX flag cleared here, before mixer_init picks the mixer kernels (headless_game.c) */
static int __stdcall hls_caps(void *hwnd)
{
    char b[8];

    (void)hwnd;
    if (GetEnvironmentVariableA("NFS4H_MMX", b, sizeof(b)) != 0 && atoi(b) == 0)
        hl_game_set_mmx(0);
    return HLS_CAPS_FORMATS | HLS_CAPS_RATES;
}

static void hls_wav_header(void)
{
    unsigned int v[11];
    int ch = hls_stereo ? 2 : 1, bits = hls_s16 ? 16 : 8;

    if (hls_wav == NULL)
        return;
    memcpy(&v[0], "RIFF", 4);
    v[1] = 36 + hls_wav_bytes;
    memcpy(&v[2], "WAVE", 4);
    memcpy(&v[3], "fmt ", 4);
    v[4] = 16;
    v[5] = 1 | ((unsigned int)ch << 16);
    v[6] = (unsigned int)hls_rate;
    v[7] = (unsigned int)hls_rate * ch * bits / 8;
    v[8] = (unsigned int)(ch * bits / 8) | ((unsigned int)bits << 16);
    memcpy(&v[9], "data", 4);
    v[10] = hls_wav_bytes;
    fseek(hls_wav, 0, SEEK_SET);
    fwrite(v, 4, 11, hls_wav);
    fseek(hls_wav, 0, SEEK_END);
}

static int __stdcall hls_stop(void);

static int __stdcall hls_start(int caps, void *hwnd)
{
    char path[MAX_PATH];

    (void)hwnd;
    hls_stop();
    if (caps & 0x800)
        hls_rate = 22050;
    else if (caps & 0x400)
        hls_rate = 16000;
    else if (caps & 0x1000)
        hls_rate = 32000;
    else if (caps & 0x2000)
        hls_rate = 44100;
    else if (caps & 0x200)
        hls_rate = 11025;
    else
        return -1;
    if (caps & 0x8) {
        hls_s16 = 1; hls_stereo = 1; hls_shift = 2;
    } else if (caps & 0x2) {
        hls_s16 = 0; hls_stereo = 1; hls_shift = 1;
    } else if (caps & 0x4) {
        hls_s16 = 1; hls_stereo = 0; hls_shift = 1;
    } else if (caps & 0x1) {
        hls_s16 = 0; hls_stereo = 0; hls_shift = 0;
    } else {
        return -1;
    }
    hls_tick_left = hls_tick_n = hls_tick_acc = 0;
    hls_base = hl_vticks;
    hls_done = 0;
    if (hls_wav == NULL && GetEnvironmentVariableA("NFS4H_WAV", path, sizeof(path)) != 0
        && (hls_wav = fopen(path, "wb")) != NULL)
        hls_wav_header();
    hls_starts++;
    hl_log("snd: start 0x%x: %d Hz, %s, %d bits", caps, hls_rate, hls_stereo ? "stereo" : "mono", hls_s16 ? 16 : 8);
    hls_on = 1;
    return 0;
}

static int __stdcall hls_stop(void)
{
    if (hls_on) {
        hls_on = 0;
        hls_stops++;
        hl_log("snd: stop after %lu frames", (unsigned long)hls_done);
    }
    return 0;
}

/* frames into the hash of the window (and the WAV) */
static void hls_account(const unsigned char *p, int frames)
{
    int n = frames << hls_shift, i;
    unsigned int h = hls_whash;
    int s;

    for (i = 0; i < n; i++)
        h = (h ^ p[i]) * 16777619U;
    hls_whash = h;
    if (hls_s16) {
        for (i = 0; i + 1 < n; i += 2) {
            s = (short)(p[i] | (p[i + 1] << 8));
            hls_wabs += (unsigned long long)(s < 0 ? -s : s);
        }
    } else {
        for (i = 0; i < n; i++)
            hls_wabs += (unsigned long long)(p[i] < 128 ? 128 - p[i] : p[i] - 128);
    }
    hls_wframes += (unsigned int)frames;
    if (hls_wav != NULL) {
        fwrite(p, 1, (size_t)n, hls_wav);
        hls_wav_bytes += (unsigned int)n;
    }
}

/* renders `frames`: the tick before each 1/100 s of audio, never across a tick boundary (eacsnd 0x402940) */
static void hls_fill(int frames)
{
    int k, chunk;

    while (frames > 0) {
        chunk = frames < (int)(sizeof(hls_buf) >> hls_shift) ? frames : (int)(sizeof(hls_buf) >> hls_shift);
        frames -= chunk;
        while (chunk > 0) {
            if (hls_tick_left <= 0) {
                hls_tick_n++;
                hls_tick();
                hls_tick_left = (int)(((unsigned)hls_tick_n * (unsigned)hls_rate / 100 - (unsigned)hls_tick_acc)
                                      & 0xffffff0);
                hls_tick_acc += hls_tick_left;
                if (hls_tick_n > 30000) {
                    hls_tick_n = 0;
                    hls_tick_acc = 0;
                }
            }
            k = hls_tick_left < chunk ? hls_tick_left : chunk;
            hls_tick_left -= k;
            hls_render(hls_buf, k);
            hls_account(hls_buf, k);
            hls_done += (unsigned long long)k;
            chunk -= k;
        }
    }
}

/* main thread, every virtual tick: the audio due by now */
static void hls_pump(void)
{
    long long due;

    if (!hls_on || hls_render == NULL || hls_tick == NULL)
        return;
    hl_game_snd_lock(1);
    if (hls_on) {
        due = ((long long)(hl_vticks - hls_base) * hls_rate / 128 - (long long)hls_done) & ~15LL;
        if (due > 0)
            hls_fill((int)due);
    }
    hl_game_snd_lock(0);
}

static void __stdcall hls_serve(void) {}
static int __stdcall hls_mixlatency(void) { return 0; }
static int __stdcall hls_fxinit(int env, int a, int b) { (void)env; (void)a; (void)b; return -1; }
static int __stdcall hls_fxlevel(int voice, int level) { (void)voice; (void)level; return -1; }
static int __stdcall hls_create3dbuf(int a, int b, int c, int d, int e, int f, int g)
{
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g;
    return 0;                           /* no direct buffer: the game plays the sound through its mixer */
}
static int __stdcall hls_removebuf(int buf) { (void)buf; return -1; }
static int __stdcall hls_play3d(int buf, int voice, int loop, int rate, int vol, int fx, int ang, int elev)
{
    (void)buf; (void)voice; (void)loop; (void)rate; (void)vol; (void)fx; (void)ang; (void)elev;
    return -1;
}
static int __stdcall hls_pos3d(int voice, int ang, int elev) { (void)voice; (void)ang; (void)elev; return 0; }
static int __stdcall hls_vol(int voice, int vol) { (void)voice; (void)vol; return 0; }
static int __stdcall hls_rate_fn(int voice, int rate) { (void)voice; (void)rate; return 0; }
static int __stdcall hls_stopbuf(int voice) { hls_voice(voice); return 0; }
static int __stdcall hls_recordstart(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; return -1; }
static int __stdcall hls_recordpacket(int a) { (void)a; return 0; }
static int __stdcall hls_recordstop(void) { return 0; }

static const struct { const char *name; void *fn; } hls_exports[] = {
    {"_iSNDdllversion@0", (void *)hls_dllversion},
    {"_iSNDdirectsetfunctions@32", (void *)hls_setfunctions},
    {"_iSNDdirectcaps@4", (void *)hls_caps},
    {"_iSNDdirectstart@8", (void *)hls_start},
    {"_iSNDdirectstop@0", (void *)hls_stop},
    {"_iSNDdirectmixlatency@0", (void *)hls_mixlatency},
    {"_iSNDdirectfxinit@12", (void *)hls_fxinit},
    {"_iSNDdirectrecordstart@16", (void *)hls_recordstart},
    {"_iSNDdirectrecordpacket@4", (void *)hls_recordpacket},
    {"_iSNDdirectrecordstop@0", (void *)hls_recordstop},
    {"_iSNDdirectserve@0", (void *)hls_serve},
    {"_iSNDdirectcreate3dbuf@28", (void *)hls_create3dbuf},
    {"_iSNDdirectremovebuf@4", (void *)hls_removebuf},
    {"_iSNDdirectplay3d@32", (void *)hls_play3d},
    {"_iSNDdirectpos3d@12", (void *)hls_pos3d},
    {"_iSNDdirectvol@8", (void *)hls_vol},
    {"_iSNDdirectfxlevel@8", (void *)hls_fxlevel},
    {"_iSNDdirectrate@8", (void *)hls_rate_fn},
    {"_iSNDdirectstopbuf@4", (void *)hls_stopbuf},
};

/* seg217 SND_DLL_LOAD/PROC/FREE in the headless build: the null driver only with the deterministic clock (it is
   what makes it play); in the visible modes (record, watch) the game's own eacsnd.dll, as in the normal build */
static HMODULE hls_real_dll;
static int hls_sdl;                         /* the SDL sound driver in the visible modes (spec R10a T06) */

void *hls_driver_load(void)
{
    if (hl_mode_debug) {
        hls_sdl = 1;                                /* as the normal build */
        return sdls_driver_load();
    }
    if (!hl_det) {
#ifndef _WIN32
        /* no eacsnd.dll outside Windows: the SDL sound driver of the normal build (src/platform/sdl_snd.c) */
        hls_sdl = 1;
        return sdls_driver_load();
#endif
        hls_real_dll = LoadLibraryA("eacsnd.dll");
        hl_log("snd: eacsnd.dll%s", hls_real_dll != NULL ? "" : " failed to load");
        return (void *)hls_real_dll;
    }
    hl_log("snd: null sound driver in place of eacsnd.dll");
    return (void *)1;
}

void *hls_driver_proc(const char *name)
{
    size_t i;

    if (hls_sdl)
        return sdls_driver_proc(name);
    if (hls_real_dll != NULL)
        return (void *)GetProcAddress(hls_real_dll, name);
    for (i = 0; i < sizeof(hls_exports) / sizeof(hls_exports[0]); i++)
        if (strcmp(hls_exports[i].name, name) == 0)
            return hls_exports[i].fn;
    hl_log("snd: no export %s", name);
    return NULL;
}

void hls_driver_unload(void)
{
    if (hls_sdl) {
        sdls_driver_unload();
        return;
    }
    if (hls_real_dll != NULL) {
        FreeLibrary(hls_real_dll);
        hls_real_dll = NULL;
        return;
    }
    hls_stop();
}

/* at exit: the sound summary in the log, the WAV closed */
static void hls_finish(void)
{
    hl_log("snd: %lu start(s), %lu stop(s), %lu frames at %d Hz", (unsigned long)hls_starts, (unsigned long)hls_stops,
           (unsigned long)hls_done,
           hls_rate);
    if (hls_wav != NULL) {
        hls_wav_header();
        fclose(hls_wav);
        hls_wav = NULL;
    }
}

/* trace (NFS4H_TRACE, default nfs4_trace.txt): written by the main thread in the clock; two runs of the same script
   must give the same file. One line per event, "<channel> <virtual tick> <g_ticks> ...", by channel:
     M  every tick on which the frontend (screen, selection, dialog) or the race of the player's car (simulation
        tick, race over, lap, node, speed, x/z) changed: the trace of before the channels, line for line
     C  every car of the race (id, lap, node, place, state, speed, x/y/z), every 16 simulation ticks
     R  what the game handed the THRASH driver (the null driver's render hash, NULLTHRASH_take: frames, primitives,
        vertices, texture bytes, 2D buffer unlocks and the hash of it all), once per window of NFS4H_WINDOW virtual
        ticks (default 32, a quarter second; 1 to find the frame of a difference), when something was drawn
     A  the audio the game mixed (null sound driver above: frames, sum of |sample| and hash of the bytes), once per
        window, when there was sound
   NFS4H_CHANNELS chooses the channels (letters; default all). tools/headless_check.py compares each channel on its
   own and tells the first difference of each. */
static FILE *hl_trace_file;
static char hl_channels[16] = "MCRA";
static int hl_window = 32;

static int hl_ch(char c)
{
    return strchr(hl_channels, c) != NULL;
}

/* channel R: the null THRASH driver's hash since the last take (src/headless/nullthrash.c) */
typedef struct HlTake { unsigned int hv, ht, h2, hs, frames, prims, verts, texbytes, locks; } HlTake;
void nullthrash_take(void *out);                /* built in since spec R10a (D17) */

static void hl_trace_render(void)
{
    HlTake t;

    nullthrash_take(&t);
    if (t.frames != 0 || t.prims != 0 || t.texbytes != 0 || t.locks != 0)
        fprintf(hl_trace_file, "R %ld %d f %u p %u v %u t %u l %u | vert %08x tex %08x 2d %08x state %08x\n",
                (long)hl_vticks, hl_game_ticks(), t.frames, t.prims, t.verts, t.texbytes, t.locks, t.hv, t.ht, t.h2, t.hs);
}

static void hl_trace_tick(void)
{
    static char last[512];
    static int last_sim = -1;
    char cur[512], cars[2048];
    HlMenuState m;
    HlRaceState r;
    HlCarState c[16];
    int i, n, len;

    if (hl_trace_file == NULL)
        return;
    hl_game_race_state(&r);
    if (hl_ch('M')) {
        hl_game_menu_state(&m);
        hl_bprintf(cur, sizeof(cur), "%.40s sel %d ui %d/%d | sim %d over %d lap %d node %d speed %.6f pos %.6f %.6f",
                m.screen != NULL ? m.screen : "-", m.sel, m.ui, m.ui_sel, r.sim_tick, r.race_over, r.lap, r.node,
                (double)r.speed, (double)r.x, (double)r.z);
        if (strcmp(cur, last) != 0) {
            fprintf(hl_trace_file, "M %ld %d %s\n", (long)hl_vticks, hl_game_ticks(), cur);
            strcpy(last, cur);
        }
    }
    /* the cars when the simulation crosses a multiple of 16 ticks (it can move more than one tick per clock tick) */
    if (hl_ch('C') && r.sim_tick > 0 && r.sim_tick / 16 != last_sim / 16) {
        n = hl_game_cars(c, 16);
        len = sprintf(cars, "sim %d n %d", r.sim_tick, n);
        for (i = 0; i < n && len < (int)sizeof(cars) - 2; i++) {      /* bounded: a garbage float prints long */
            if (c[i].id < 0)
                len += hl_bprintf(cars + len, sizeof(cars) - len, " | -");
            else
                len += hl_bprintf(cars + len, sizeof(cars) - len, " | %d %d %d %d %d %.6f %.6f %.6f %.6f", c[i].id,
                                c[i].lap, c[i].node, c[i].place, c[i].state, (double)c[i].speed, (double)c[i].x,
                                (double)c[i].y, (double)c[i].z);
        }
        fprintf(hl_trace_file, "C %ld %d %s\n", (long)hl_vticks, hl_game_ticks(), cars);
    }
    last_sim = r.sim_tick;
    if (hl_ch('R') && hl_vticks % hl_window == 0)
        hl_trace_render();
    if (hl_vticks % hl_window == 0) {
        if (hl_ch('A') && hls_wframes != 0)
            fprintf(hl_trace_file, "A %ld %d n %u abs %llu h %08x\n", (long)hl_vticks, hl_game_ticks(), hls_wframes,
                    hls_wabs, hls_whash);
        hls_wframes = 0;
        hls_wabs = 0;
        hls_whash = HLS_FNV;
    }
}

/* file requests in flight (HL_AIO_BEGIN/END: seg325 aio_worker_thread, from the pop to the end of the callback;
   seg293 async_thread_proc, from before the pop to the end of the request) */
static volatile LONG hl_aio_inflight;
static void hl_stress_point(int may_sleep);
static volatile LONG hl_aio_gen;            /* requests begun so far (hl_aio_idle) */
void hl_aio_begin(void)
{
    InterlockedIncrement(&hl_aio_inflight);
    InterlockedIncrement(&hl_aio_gen);
}

/* no aio request queued or in flight. Two reads that are not one atomic look (the queues, then the in-flight count)
   can fall around a worker that ends a request whose callback queued the next one and pops that one (spec A01 T03:
   the clock moved on with a read running); a request that begins in between changes the generation, so the look is
   taken again */
static int hl_aio_idle(void)
{
    LONG gen = hl_aio_gen;

    if (hl_aio_inflight > 0 || hl_game_aio_queued() || hl_aio_inflight > 0)
        return 0;
    return gen == hl_aio_gen;
}
void hl_aio_end(void)
{
    hl_stress_point(1);                         /* before the request counts as done: hl_aio_settle waits for it */
    InterlockedDecrement(&hl_aio_inflight);
}

/* ---- stress mode (spec A01): NFS4H_STRESS=<seed>[,<percent>] ----
   Perturbs the order of the threads, to bring races out: at every point (the end of an aio request, callback
   included; every LeaveCriticalSection of the game, through its slot), <percent> (default 10) of the points
   either yield (SwitchToThread, Sleep(0)), spin a little, or (aio worker only) sleep 1 ms. The decisions come
   from a hash of the seed and a point counter: the same seed gives the same sequence of decisions, though which
   thread meets which one is up to the scheduler. The time of the game is the virtual clock, so a correct game
   makes the same trace with or without it. */
static unsigned int hl_stress_seed;

typedef void (__stdcall *cs_leave_fn)(void *);

static void hl_stress_point(int may_sleep)
{
    unsigned int x;
    volatile int spin;

    if (hl_stress_pct == 0)
        return;
    x = hl_stress_seed ^ ((unsigned int)InterlockedIncrement(&hl_stress_n) * 0x9e3779b9U);
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    if ((int)(x % 100) >= hl_stress_pct)
        return;
    InterlockedIncrement(&hl_stress_hits);
    switch ((x >> 8) & 3) {
    case 0:
        SwitchToThread();
        break;
    case 1:
        Sleep(0);
        break;
    case 2:
        for (spin = (int)((x >> 12) % 20000); spin > 0; spin--)
            ;
        break;
    default:
        if (may_sleep)
            Sleep(1);
        else
            SwitchToThread();
        break;
    }
}

/* HL_STRESS_POINT() of the game code (re.h) */
void hl_stress_here(void)
{
    hl_stress_point(0);
}

static void __stdcall hl_LeaveCriticalSection(void *cs)
{
    ((cs_leave_fn)hl_real[HL_LeaveCriticalSection])(cs);
    hl_stress_point(0);
}

static void hl_stress_setup(void)
{
    char buf[64], *comma;

    if (GetEnvironmentVariableA("NFS4H_STRESS", buf, sizeof(buf)) == 0)
        return;
    if (!hl_det) {
        /* the claim "a correct game makes the same trace" holds only with the virtual clock */
        hl_log("stress: NFS4H_STRESS ignored without the deterministic clock (NFS4H_DET=1)");
        return;
    }
    hl_stress_seed = strtoul(buf, NULL, 0);
    comma = strchr(buf, ',');
    hl_stress_pct = comma != NULL ? atoi(comma + 1) : 10;
    if (hl_stress_pct <= 0)
        return;
    if (hl_stress_pct > 100)
        hl_stress_pct = 100;
    hl_replace(HL_LeaveCriticalSection, hl_LeaveCriticalSection);
    hl_log("stress: seed %lu, %d%% of the points perturbed", (unsigned long)hl_stress_seed, hl_stress_pct);
}

/* ---- stream probe (spec A01) ----
   The streams of seg168 (stream_create registers each one: HL_STREAM_CREATED), dumped with the aio when something
   went wrong: a clock fallback, the watchdog, a failed check, the script's dump. Read without the stream's lock
   (the thread that holds it may be the stuck one); a stream counts while its magic is 'STRM'. Layout in the
   comment at the top of seg168_stream.c. */
#define HL_NSTREAMS 32
static char *volatile hl_streams[HL_NSTREAMS];
static volatile LONG hl_nstreams;

/* fields of a stream (layout at the top of seg168_stream.c; spec R09a: pointers read as pointers) */
#define HS_I(s, o) (*(int *)((char *)(s) + (o)))
/* pointer slots (R09b): HS_P of the stream (Strm), HT_P of a tap (StrmTap), HR_P of a request (StrmReq), as seg168 */
#define HS_P(s, o) (*(char **)PSLOT(Strm, s, o))
#define HT_P(t, o) (*(char **)PSLOT(StrmTap, t, o))
#define HR_P(r, o) (*(char **)PSLOT(StrmReq, r, o))

void hl_stream_created(void *stream)
{
    LONG i = InterlockedIncrement(&hl_nstreams) - 1;

    hl_streams[i % HL_NSTREAMS] = (char *)stream;
}

/* the last events of the streams (HL_STREAM_EV in seg168), any thread: a ring in memory, written without a lock
   (an index taken with an interlocked increment), dumped with the rest */
#define HL_NEV 8192
typedef struct HlStreamEv { DWORD tid; LONG n; int code; void *s; intptr_t a, b, c; } HlStreamEv;
static HlStreamEv hl_ev[HL_NEV];
static volatile LONG hl_nev;

void hl_stream_ev(int code, void *stream, intptr_t a, intptr_t b, intptr_t c)
{
    LONG n = InterlockedIncrement(&hl_nev) - 1;
    HlStreamEv *e = &hl_ev[n % HL_NEV];

    e->code = 0;                                /* incomplete while it is written */
    e->tid = GetCurrentThreadId();
    e->s = stream;
    e->a = a;
    e->b = b;
    e->c = c;
    e->n = n;
    e->code = code;
}

static int hl_rd(const void *p)
{
    return IsBadReadPtr(p, 4) ? (int)0xdeadbeef : *(const int *)p;
}

/* the 2 header words of the chunk at p (id or -1/-2 marker, size | tap << 24) when p is inside the ring */
static int hl_chunk_desc(char *out, char *s, char *p)
{
    if (p < HS_P(s, 0x20) || p > HS_P(s, 0x24) - 8)
        return sprintf(out, "%p[-]", (void *)p);
    return sprintf(out, "%p[%08x %08x]", (void *)p, hl_rd(p), hl_rd(p + 4));
}

/* deterministic clock, main thread, after hl_aio_settle: no thread is in the stream code now, so every stream must be
   in a state its own code can leave. Two that it cannot:
   - state 2 (ring full) while stream_start_read would find room for a read: a wakeup was lost (only a later
     stream_release that sees the 2 restarts it);
   - state 1 (reading) with no aio request of the stream left (+0x168 done or collected): nothing will move it.
   The room is computed as stream_start_read does it (skip released chunks from +0x40, then the wrap rule).
   Logged with a full dump, the first few times (spec A01 T03). */
static int hl_stream_room(char *s)
{
    char *p = HS_P(s, 0x40), *start = HS_P(s, 0x20), *end = HS_P(s, 0x24), *recv = HS_P(s, 0x48);
    int used, room;
    int guard = 0;

    while (p != HS_P(s, 0x44) && guard++ < 100000) {
        if (IsBadReadPtr(p, 8))
            return -1;
        if (HS_I(p, 0) == -1)
            p = start;
        else if (HS_I(p, 0) == -2)
            p = p + HS_I(p, 4);
        else
            break;
    }
    if (p <= recv) {
        room = (int)(end - recv) - 8;
        if (room < 0x2000) {
            used = (int)(recv - HS_P(s, 0x44));
            if ((int)(p - start) < used + 1)
                return 0;
            room = (int)(p - (start + used)) - 1;
        }
    } else {
        room = (int)(p - recv) - 1;
    }
    return room;
}

static int hl_adv_depth;                    /* hl_clock_advance nesting (a tick inside a tick: recursive cs) */
static int hl_aio_gave_up;                  /* hl_aio_settle stopped waiting (a request that never ends) */

/* the ring of a quiescent stream must parse: from +0x40 (oldest unreleased) to +0x44 (end of the parsed chunks), chunk
   by chunk (-1: back to the ring start; else word 1 & 0xffffff is the size), each chunk inside the ring with a sane
   size, ending exactly at +0x44; and each tap's pending bytes are the sizes of the chunks tagged with its number
   (word 1 >> 24) from its first chunk on. Returns NULL or what is wrong (spec A01 T03). */
static const char *hl_stream_verify(char *s, char *why)
{
    char *p = HS_P(s, 0x40), *start = HS_P(s, 0x20), *end = HS_P(s, 0x24), *tap;
    int *w;
    int sz, n = 0, j, sum, seen_first;

    while (p != HS_P(s, 0x44)) {
        if (p < start || p > end - 8) {
            sprintf(why, "chunk %p outside the ring after %d chunks", (void *)p, n);
            return why;
        }
        w = (int *)p;
        if (w[0] == -1) {
            p = start;
        } else {
            sz = w[1] & 0xffffff;
            if (sz < 8 || p + sz > end) {
                sprintf(why, "chunk %p [%08x %08x] with a bad size after %d chunks", (void *)p, w[0], w[1], n);
                return why;
            }
            p = p + sz;
        }
        if (++n > 100000) {
            sprintf(why, "no end after %d chunks", n);
            return why;
        }
    }
    for (j = 0; j < HS_I(s, 0x1c) && j < 16; j++) {
        tap = HS_P(s, 0x18) + j * PSIZE(StrmTap);
        if (HS_I(tap, 8) == 0)
            continue;
        /* from the tap's first chunk to +0x44 */
        p = HT_P(tap, 0xc);
        sum = 0;
        seen_first = 0;
        for (n = 0; p != HS_P(s, 0x44) && n < 100000; n++) {
            if (p < start || p > end - 8) {
                sprintf(why, "tap %d: chunk %p outside the ring", HS_I(tap, 4), (void *)p);
                return why;
            }
            w = (int *)p;
            if (w[0] == -1) {
                p = start;
                continue;
            }
            if (((unsigned int)w[1] >> 24) == (unsigned int)HS_I(tap, 4)) {
                sum += w[1] & 0xffffff;
                seen_first = 1;
            } else if (!seen_first) {
                sprintf(why, "tap %d: first chunk %p [%08x %08x] not of the tap", HS_I(tap, 4), (void *)p, w[0], w[1]);
                return why;
            }
            p = p + (w[1] & 0xffffff);
        }
        if (sum != HS_I(tap, 8)) {
            sprintf(why, "tap %d: pending %d, chunks of the tap %d", HS_I(tap, 4), HS_I(tap, 8), sum);
            return why;
        }
    }
    return NULL;
}

static void hl_stream_check(void)
{
    static int reported;
    int i, j, k, dup, room;
    char *s;
    char why[160];

    if (reported >= 3)
        return;
    k = hl_nstreams < HL_NSTREAMS ? (int)hl_nstreams : HL_NSTREAMS;
    for (i = 0; i < k; i++) {
        s = hl_streams[i];
        for (dup = 0, j = 0; j < i; j++)
            dup |= hl_streams[j] == s;
        if (s == NULL || dup || IsBadReadPtr(s, PSIZE(Strm)) || HS_I(s, 0) != 0x4d525453)
            continue;
        if (hl_stream_verify(s, why) != NULL) {
            hl_log("probe: stream %p corrupt: %s (ev %ld, depth %d)", (void *)s, why, (long)hl_nev, hl_adv_depth);
        } else if (HS_I(s, 0x28) == 2 && (room = hl_stream_room(s)) >= 0x2000) {
            hl_log("probe: stream %p stalled: state 2 (ring full) with room %d for a read (ev %ld, depth %d)",
                   (void *)s, room, (long)hl_nev, hl_adv_depth);
        } else if (HS_I(s, 0x28) == 1 && hl_aio_idle()) {
            HlAioInfo aio[32];
            int naio, ap, q, m, n;
            char line[512];
            LONG ev = hl_nev, inflight = hl_aio_inflight;

            q = hl_game_aio_queued();
            naio = hl_game_aio_info(aio, 32, &ap);
            n = sprintf(line, "probe: stream %p stalled: state 1 (reading) with no aio request (ev %ld, depth %d; "
                        "now: queued %d inflight %ld async %d", (void *)s, (long)ev, hl_adv_depth, q, (long)inflight, ap);
            for (m = 0; m < naio && n < (int)sizeof(line) - 128; m++)
                n += sprintf(line + n, "; ch%d cur %d type %d id %08x pend %d done %d", aio[m].ch, aio[m].cur,
                             aio[m].type, aio[m].id, aio[m].pend, aio[m].done);
            hl_log("%s)", line);
        } else {
            continue;
        }
        hl_dump_streams();
        if (++reported >= 3)
            return;
    }
}

static void hl_dump_streams(void)
{
    char line[512];
    HlAioInfo aio[32];
    int i, j, k, n, naio, async_pend, dup, *req;
    char *s, *tap;
    DWORD_PTR pmask, smask;

    if (GetProcessAffinityMask(GetCurrentProcess(), &pmask, &smask))
        hl_log("probe: affinity %08lx (system %08lx); %ld aio requests in flight", (unsigned long)pmask,
               (unsigned long)smask, (long)hl_aio_inflight);
    /* the last events of the streams, oldest first; the main thread marked M */
    {
        LONG last = hl_nev, first = last > 400 ? last - 400 : 0, m;
        HlStreamEv *e;

        hl_log("probe: last %ld of %ld stream events (thread code stream a b c)", (long)(last - first), (long)last);
        for (m = first; m < last; m++) {
            e = &hl_ev[m % HL_NEV];
            if (e->n != m || e->code == 0)
                continue;
            hl_log("ev %ld %lu%s %c %p %p %p %p", (long)m, (unsigned long)e->tid, e->tid == hl_main_tid ? "M" : "",
                   e->code, e->s, (void *)e->a, (void *)e->b, (void *)e->c);
        }
    }
    naio = hl_game_aio_info(aio, 32, &async_pend);
    n = sprintf(line, "probe: aio async pend %d;", async_pend);
    for (i = 0; i < naio && n < (int)sizeof(line) - 128; i++) {
        if (aio[i].cur)
            n += sprintf(line + n, " ch%d cur type %d st %d pri %d id %08x", aio[i].ch, aio[i].type, aio[i].status,
                         aio[i].pri, aio[i].id);
        else
            n += sprintf(line + n, " ch%d idle", aio[i].ch);
        n += sprintf(line + n, " pend %d done %d lvl %d;", aio[i].pend, aio[i].done, aio[i].level);
    }
    hl_log("%s", line);
    k = hl_nstreams < HL_NSTREAMS ? (int)hl_nstreams : HL_NSTREAMS;
    for (i = 0; i < k; i++) {
        s = hl_streams[i];
        for (dup = 0, j = 0; j < i; j++)
            dup |= hl_streams[j] == s;
        if (s == NULL || dup || IsBadReadPtr(s, PSIZE(Strm)) || HS_I(s, 0) != 0x4d525453)
            continue;
        /* +0x28 state, +0x20/+0x24 ring, +0x40 oldest unreleased, +0x44 parsed, +0x48 received, +0x3c buffered,
           +0x34/+0x38 greedy level/on, +0x168 aio id, +0x5c file */
        n = sprintf(line, "probe: stream %p state %d ring %p-%p buffered %d greedy %d/%d aio %08x old ",
                    (void *)s, HS_I(s, 0x28), (void *)HS_P(s, 0x20), (void *)HS_P(s, 0x24), HS_I(s, 0x3c),
                    HS_I(s, 0x34), HS_I(s, 0x38), HS_I(s, 0x168));
        n += hl_chunk_desc(line + n, s, HS_P(s, 0x40));
        n += sprintf(line + n, " parsed ");
        n += hl_chunk_desc(line + n, s, HS_P(s, 0x44));
        n += sprintf(line + n, " recv %p file '%.48s'", (void *)HS_P(s, 0x48), s + 0x5c);
        hl_log("%s", line);
        /* request queue head / current / tail and the current request (+4 state, +0x10 type, +0x124 ring pos) */
        req = (int *)HS_P(s, 0x50);
        n = sprintf(line, "probe:   reqs head %p cur %p tail %p", (void *)HS_P(s, 0x4c), (void *)HS_P(s, 0x50),
                    (void *)HS_P(s, 0x54));
        if (req != NULL && !IsBadReadPtr(req, PSIZE(StrmReq)))
            n += sprintf(line + n, " | cur id %d state %d type %d start %p", req[0], req[1], req[4],
                         (void *)HR_P(req, 0x124));
        hl_log("%s", line);
        /* taps (+8 pending bytes, +0xc first chunk) */
        n = sprintf(line, "probe:   taps");
        for (j = 0; j < HS_I(s, 0x1c) && j < 8 && n < (int)sizeof(line) - 64; j++) {
            tap = HS_P(s, 0x18) + j * PSIZE(StrmTap);
            if (IsBadReadPtr(tap, PSIZE(StrmTap)))
                break;
            n += sprintf(line + n, " %d: pend %d first ", HS_I(tap, 4), HS_I(tap, 8));
            n += hl_chunk_desc(line + n, s, HT_P(tap, 0xc));
            n += sprintf(line + n, ";");
        }
        hl_log("%s", line);
    }
}

/* deterministic clock, main thread, before the clock moves: every aio request made so far (file reads of the
   streams: movies, music, car models) is done, callbacks included, so what the game finds loaded at the next
   tick does not depend on the speed of the disk or of the worker threads. A real-time wait, capped. */
void hl_aio_settle(void)
{
    DWORD t0 = GetTickCount();

    if (hl_aio_gave_up)
        return;
    /* the queues first: a worker counts a request in flight before it leaves the queue */
    while (!hl_aio_idle()) {
        if (GetTickCount() - t0 > 5000u * (DWORD)hl_slow) {
            /* a request that never ends (a stopped worker, a callback waiting for the main thread): the run is no
               longer deterministic; say so once (tools/headless_check.py fails on it) and stop waiting */
            hl_aio_gave_up = 1;
            hl_log("aio: still busy after %d s (%ld in flight): FAIL determinism, no more waiting", 5 * hl_slow,
                   (long)hl_aio_inflight);
            return;
        }
        Sleep(0);
    }
}

static void hl_clock_advance(int n)
{
    DWORD before;

    EnterCriticalSection(&hl_clock_cs);
    hl_adv_depth++;
    while (n-- > 0) {
        if (GetCurrentThreadId() == hl_main_tid) {
            hl_aio_settle();
            /* probe of spec A01: a stream that cannot move on; only where no thread can be in the stream code: a
               top-level tick (a nested one may come from a timer callback in the middle of it) with the aio settled */
            if (hl_adv_depth == 1 && !hl_aio_gave_up)
                hl_stream_check();
        }
        before = hl_vms();
        hl_vticks++;
        hl_game_clock_tick((int)(hl_vms() - before));
        if (GetCurrentThreadId() == hl_main_tid) {
            hls_pump();                             /* the audio of this tick */
            if (hl_ffb_probe)
                hl_game_ffb_probe();
            if (hl_script_sync) {                   /* the script's step for this tick */
                hl_main_stop(0);
            }
            hl_trace_tick();
        }
    }
    hl_last_advance = GetTickCount();
    hl_adv_depth--;
    LeaveCriticalSection(&hl_clock_cs);
}

void hl_idle(void)
{
    if (hl_det)
        hl_clock_advance(1);
}

void hl_frame(int ticks)
{
    if (hl_det)
        hl_clock_advance(ticks);
}

void hl_advance_ms(int ms)
{
    if (hl_det && ms > 0)
        hl_clock_advance((ms * 128 + 999) / 1000);
}

static DWORD __stdcall hl_GetTickCount(void)
{
    static DWORD last;
    static int same;
    DWORD v = hl_vms();

    if (GetCurrentThreadId() == hl_main_tid) {
        if (v == last && ++same >= 64) {            /* the main thread spins on the clock */
            hl_clock_advance(1);
            v = hl_vms();
            same = 0;
        } else if (v != last) {
            same = 0;
        }
        last = v;
    }
    return v;
}

/* the wall clock, virtual too: 2000-01-01 00:00:00 UTC plus the virtual time since tick 0. The game seeds the C
   library's rand with time(NULL) (seg103, srand), and rand picks e.g. the sign of the camera shake after an impact
   (carupd_set_speed_shake); the sky reads GetLocalTime (seg106) */
#define HL_EPOCH 946684800UL                /* 2000-01-01 00:00:00 UTC in time_t */

static unsigned int hl_wall_s(void)
{
    return HL_EPOCH + (hl_vms() - hl_vbase) / 1000;
}

/* replaces the game's time() (nfs4_time of src/runtime/nfs4_libc.c, through its hook) */
static time_t hl_time(time_t *t)
{
    time_t v = (time_t)hl_wall_s();

    if (t != NULL)
        *t = v;
    return v;
}

static void __stdcall hl_GetLocalTime(SYSTEMTIME *st)
{
    /* 2000-01-01 00:00:00 in FILETIME (100 ns since 1601) plus the virtual milliseconds */
    unsigned long long ft = 125911584000000000ULL + (unsigned long long)(hl_vms() - hl_vbase) * 10000ULL;
    FILETIME f;

    f.dwLowDateTime = (DWORD)ft;
    f.dwHighDateTime = (DWORD)(ft >> 32);
    FileTimeToSystemTime(&f, st);
}

/* the game's time() (src/runtime/nfs4_libc.c) */
extern time_t (*nfs4_time_hook)(time_t *);

static UINT __stdcall hl_timeSetEvent(UINT delay, UINT res, void *fn, DWORD user, UINT flags)
{
    (void)delay; (void)res; (void)fn; (void)user; (void)flags;
    return 0x4e46;                                  /* an id; nothing is scheduled */
}

static UINT __stdcall hl_timeKillEvent(UINT id)
{
    (void)id;
    return 0;
}

/* the same for the SDL build's timer (sdlp_timer_start/stop, src/platform/sdl_plat.c) */
static int __stdcall hl_timer_start(int rate_hz, int (*fire)(void))
{
    (void)rate_hz; (void)fire;
    return 0x4e46;
}

static void __stdcall hl_timer_stop(int id)
{
    (void)id;
}

#ifdef _WIN32
typedef HANDLE (__stdcall *openthread_fn2)(DWORD, BOOL, DWORD);
#endif

static void hl_clock_fallback_thread(void *arg)
{
#ifdef _WIN32
    openthread_fn2 openthread = (openthread_fn2)GetProcAddress(GetModuleHandleA("kernel32.dll"), "OpenThread");
    CONTEXT ctx;
    HANDLE th;
    uintptr_t *sp;
#else
    uint64_t ip, sp, stk[16];
    int k;
#endif
    char line[HL_DUMPLINE];
    int i, n;

    (void)arg;
    for (;;) {
        /* time-critical while it watches and logs (spec A01, D6: it must run even when the main thread spins on a
           single core); back to normal for the tick, which runs the game's timer callbacks */
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
        Sleep(100);
        if (hld_held)                               /* stopped by the debugging channel (spec A14) */
            continue;
        MEM_CONSUME();
        if (GetTickCount() - hl_last_advance < 2000u * (DWORD)hl_slow)
            continue;
        if (hl_fallbacks < 3)
            hl_dump_streams();
#ifdef _WIN32
        if (InterlockedIncrement(&hl_fallbacks) <= 20 && openthread != NULL
            && (th = openthread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, hl_main_tid)) != NULL) {
            SuspendThread(th);
            ctx.ContextFlags = CONTEXT_CONTROL;
            if (GetThreadContext(th, &ctx)) {
                n = sprintf(line, "clock fallback: main thread eip " HL_PFMT " stk", HL_PVAL(CTX_IP(&ctx)));
                sp = (uintptr_t *)CTX_SP(&ctx);
                for (i = 0; i < 16 && !IsBadReadPtr(sp + i, sizeof(*sp)); i++)
                    n += sprintf(line + n, " " HL_PFMT, HL_PVAL(sp[i]));
                hl_log("%s", line);
            }
            ResumeThread(th);
            CloseHandle(th);
        }
#else
        if (InterlockedIncrement(&hl_fallbacks) <= 20 && (k = hl_thread_regs(hl_main_tid, &ip, &sp, stk, 16)) >= 0) {
            n = sprintf(line, "clock fallback: main thread eip " HL_PFMT " stk", HL_PVAL(ip));
            for (i = 0; i < k; i++)
                n += sprintf(line + n, " " HL_PFMT, HL_PVAL(stk[i]));
            hl_log("%s", line);
        }
#endif
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
        hl_clock_advance(1);
    }
}

static void hl_det_setup(void)
{
    InitializeCriticalSection(&hl_clock_cs);
    {
        char b[32];
        if (GetEnvironmentVariableA("NFS4H_VBASE", b, sizeof(b)) != 0)
            hl_vbase = (DWORD)strtoul(b, NULL, 0);
    }
    hl_main_tid = GetCurrentThreadId();
    hl_last_advance = GetTickCount();
    hl_replace(HL_GetTickCount, hl_GetTickCount);
    hl_replace(HL_SeedTicks, hl_GetTickCount);      /* the SDL build's seed clock: virtual too */
    hl_replace(HL_timeSetEvent, hl_timeSetEvent);
    hl_replace(HL_timeKillEvent, hl_timeKillEvent);
    hl_replace(HL_TimerStart, hl_timer_start);
    hl_replace(HL_TimerStop, hl_timer_stop);
    hl_replace(HL_GetLocalTime, hl_GetLocalTime);
    nfs4_time_hook = hl_time;
    hl_step_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    hl_idle_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    hl_script_sync = 1;                             /* the script thread (started next) is in step from tick 1 */
    {
        char path[MAX_PATH];
        if (GetEnvironmentVariableA("NFS4H_TRACE", path, sizeof(path)) == 0)
            strcpy(path, "nfs4_trace.txt");
        hl_trace_file = fopen(path, "w");
        if (GetEnvironmentVariableA("NFS4H_CHANNELS", path, sizeof(path)) != 0)
            strncpy(hl_channels, path, sizeof(hl_channels) - 1);
        if (GetEnvironmentVariableA("NFS4H_WINDOW", path, sizeof(path)) != 0 && atoi(path) > 0)
            hl_window = atoi(path);
    }
    hl_det = 1;
    _beginthread(hl_clock_fallback_thread, 0, NULL);
}

/* the record and watch modes (the game visible, as the normal build): seg060 of the headless build is DirectInput
   code that calls GetModuleHandleA and DirectInputCreateA through the game's import slots, which hold traps in the
   SDL build (spec R03b T07); the same replacements as the hidden mode, DirectInput failing (keyboard by messages and
   the real key state; review 1 of spec R07) */
static void hl_visible_slots(void)
{
    hl_replace(HL_GetModuleHandleA, hl_GetModuleHandleA);
    hl_replace(HL_DirectInputCreateA, hl_DirectInputCreateA);
    hl_replace(HL_SwapMouseButton, hl_SwapMouseButton);
}

/* spec R09b T02 (D23): on x86-64 every pointer is real, of 8 bytes; one cut to 32 bits somewhere (a slot the lists
   missed) would still work while the address fits in 32 bits. So main() reserves, first thing, every free region
   below 4 GB (MEM_RESERVE, no access): what is allocated after that (the heap growing, SDL, the game's arenas,
   threads and their stacks) gets addresses above, and a cut pointer faults at once. What was there before main
   (the process heap's first segment, the main stack, the loader's DLLs) stays where it is: hl_init logs how much
   was reserved and where the process heap is */
#define HL_4G 0x100000000ull
static unsigned long long hl_low_reserved;
static int hl_low_regions;

#ifdef _WIN32
void hl_reserve_low(void)
{
    unsigned long long a = 0x10000;
    MEMORY_BASIC_INFORMATION mi;

    while (a < HL_4G && VirtualQuery((void *)(uintptr_t)a, &mi, sizeof(mi)) != 0) {
        unsigned long long base = (uintptr_t)mi.BaseAddress, end = base + mi.RegionSize;
        unsigned long long b = (base + 0xffff) & ~0xffffull;   /* the allocation granularity */

        if (end > HL_4G)
            end = HL_4G;
        if (mi.State == MEM_FREE && b < end
            && VirtualAlloc((void *)(uintptr_t)b, (SIZE_T)(end - b), MEM_RESERVE, PAGE_NOACCESS) != NULL) {
            hl_low_reserved += end - b;
            hl_low_regions++;
        }
        a = base + mi.RegionSize;
    }
}
#else
/* Linux (spec R10a T06): the gaps below 4 GB of /proc/self/maps, from the lowest address a process may map
   (vm.mmap_min_addr, 64 KB by default), mapped without access and without memory behind them */
#include <sys/mman.h>

void hl_reserve_low(void)
{
    FILE *f = fopen("/proc/self/maps", "r");
    unsigned long long a = 0x10000, lo, hi;
    char line[512];

    if (f == NULL)
        return;
    for (;;) {
        unsigned long long end = HL_4G;
        int more = fgets(line, sizeof(line), f) != NULL && sscanf(line, "%llx-%llx", &lo, &hi) == 2;

        if (more)
            end = lo < HL_4G ? lo : HL_4G;
        if (end > a && mmap((void *)(uintptr_t)a, (size_t)(end - a), PROT_NONE,
                            MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) != MAP_FAILED) {
            hl_low_reserved += end - a;
            hl_low_regions++;
        }
        if (!more || lo >= HL_4G)
            break;
        if (hi > a)
            a = hi;
    }
    fclose(f);
}
#endif

void hl_init(void)
{
    char buf[MAX_PATH];

    hl_t0 = GetTickCount();
    InitializeCriticalSection(&hl_log_cs);
    if (GetEnvironmentVariableA("NFS4H_LOG", buf, sizeof(buf)) == 0)
        strcpy(buf, "nfs4_headless.log");
    hl_log_file = CreateFileA(buf, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    hl_log("x86-64: %llu MB below 4 GB reserved in %d regions (spec R09b D23); process heap at %p, main stack near %p",
           hl_low_reserved >> 20, hl_low_regions, (void *)GetProcessHeap(), (void *)&buf);
#ifndef _WIN32
    {
        /* Linux (spec R10a T07): the exe is a PIE at a base of its own every run; the runner adds it to the
           addresses of the map (the eip of the dumps); and a debugger that is not our parent may attach (the
           thread dump by gdb of tools/debug/thread_dump_gdb.py, with ptrace_scope 1) */
        extern char __ehdr_start;
        hl_log("image base %p", (void *)&__ehdr_start);
        prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0, 0, 0);
    }
#endif
    if (GetEnvironmentVariableA("NFS4H_SCRIPT", hl_script_path, sizeof(hl_script_path)) == 0)
        strcpy(hl_script_path, "headless.txt");
    if (GetEnvironmentVariableA("NFS4H_TIMEOUT", buf, sizeof(buf)) != 0 && atoi(buf) > 0)
        hl_timeout_s = atoi(buf);
    if (GetEnvironmentVariableA("NFS4H_SLOW", buf, sizeof(buf)) != 0 && atoi(buf) > 1) {
        hl_slow = atoi(buf) < 100 ? atoi(buf) : 100;
        hl_timeout_s *= hl_slow;
    }
    if (GetEnvironmentVariableA("NFS4H_TRACEKEYS", buf, sizeof(buf)) != 0)
        hl_trace_keys = atoi(buf);
    if (GetEnvironmentVariableA("NFS4H_MODE", buf, sizeof(buf)) != 0 && stricmp(buf, "watch") == 0) {
        /* the game as usual (visible, its driver, sound, real input) with the script on top, until the player
           presses Esc */
        hl_mode_watch = 1;
        hl_visible_slots();
        sdlp_hl_set_msg_hook(hl_sdl_message);
        atexit(hl_atexit);
        hl_log("watch mode: script %s (Esc cancels it)", hl_script_path);
        _beginthread(hl_script_thread, 0, NULL);
        _beginthread(hl_monitor_thread, 0, NULL);
        return;
    }
    if (GetEnvironmentVariableA("NFS4H_MODE", buf, sizeof(buf)) != 0 && stricmp(buf, "record") == 0) {
        hl_mode_record = 1;
        if (GetEnvironmentVariableA("NFS4H_RECORD", buf, sizeof(buf)) == 0)
            strcpy(buf, "nfs4_record.txt");
        hl_rec_file = CreateFileA(buf, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                                  NULL);
        hl_rec_last = GetTickCount();
        hl_rec_line("# recorded by the record mode of the headless build", 0);
        hl_visible_slots();
        sdlp_hl_set_msg_hook(hl_sdl_message);
        atexit(hl_atexit);
        hl_log("record mode: %s", buf);
        _beginthread(hl_monitor_thread, 0, NULL);
        return;
    }
    if (GetEnvironmentVariableA("NFS4H_MODE", buf, sizeof(buf)) != 0 && stricmp(buf, "debug") == 0) {
        /* the game as usual, with its mouse and controllers too, and the debugging channel (spec A14) */
        hl_mode_debug = 1;
        if (GetEnvironmentVariableA("NFS4H_DEBUG", hl_debug_file, sizeof(hl_debug_file)) == 0)
            strcpy(hl_debug_file, "nfs4_debug.txt");
        remove(HL_HOLD_FILE);
        hl_step_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
        hl_idle_ev = CreateEventA(NULL, FALSE, FALSE, NULL);
        hl_replace(HL_GetTickCount, hl_window_ticks);
        atexit(hl_atexit);
        hl_log("debug mode: the game in its window");
        _beginthread(hl_script_thread, 0, NULL);
        _beginthread(hl_monitor_thread, 0, NULL);
        return;
    }
    if (GetEnvironmentVariableA("NULLTHRASH_LOG", buf, sizeof(buf)) == 0)
        SetEnvironmentVariableA("NULLTHRASH_LOG", "nullthrash.log");
    hl_ini_setup();
    hl_replace(HL_ShowWindow, hl_ShowWindow);
    hl_replace(HL_SetForegroundWindow, hl_SetForegroundWindow);
    hl_replace(HL_SetActiveWindow, hl_SetActiveWindow);
    hl_replace(HL_SetWindowPos, hl_SetWindowPos);
    hl_replace(HL_CreateWindowExA, hl_CreateWindowExA);
    hl_replace(HL_GetAsyncKeyState, hl_GetAsyncKeyState);
    hl_replace(HL_SetCursorPos, hl_SetCursorPos);
    hl_replace(HL_SetWindowsHookExA, hl_SetWindowsHookExA);
    hl_replace(HL_UnhookWindowsHookEx, hl_UnhookWindowsHookEx);
    hl_replace(HL_SystemParametersInfoA, hl_SystemParametersInfoA);
    hl_replace(HL_SwapMouseButton, hl_SwapMouseButton);
    hl_replace(HL_MessageBoxA, hl_MessageBoxA);
    hl_replace(HL_GetPrivateProfileIntA, hl_GetPrivateProfileIntA);
    hl_replace(HL_GetPrivateProfileStringA, hl_GetPrivateProfileStringA);
    hl_replace(HL_DirectInputCreateA, hl_DirectInputCreateA);
    hl_ffb_probe = GetEnvironmentVariableA("NFS4H_FFB_PROBE", buf, sizeof(buf)) != 0 && atoi(buf) != 0;
    hl_replace(HL_GetModuleHandleA, hl_GetModuleHandleA);
    /* sound: only with the deterministic clock (it drives the null sound driver); NFS4H_SOUND=0 keeps it off */
    {
        int det = GetEnvironmentVariableA("NFS4H_DET", buf, sizeof(buf)) != 0 && atoi(buf) != 0;
        int snd = !(GetEnvironmentVariableA("NFS4H_SOUND", buf, sizeof(buf)) != 0 && atoi(buf) == 0);
        hl_game_setup(det && snd);
    }
    if (GetEnvironmentVariableA("NFS4H_TRACEFILES", buf, sizeof(buf)) != 0 && atoi(buf) != 0)
        hl_replace(HL_CreateFileA, hl_CreateFileA);
    if (GetEnvironmentVariableA("NFS4H_DET", buf, sizeof(buf)) != 0 && atoi(buf) != 0)
        hl_det_setup();
    if (GetEnvironmentVariableA("NFS4H_DEBUG", hl_debug_file, sizeof(hl_debug_file)) != 0 && !hl_det) {
        hl_log("NFS4H_DEBUG needs the deterministic clock (NFS4H_DET=1): no debugging channel");
        hl_debug_file[0] = 0;
    }
    /* the AI driver (spec A02): the mode at start and the probe of T01 */
    if (GetEnvironmentVariableA("NFS4H_AUTODRIVE", buf, sizeof(buf)) != 0)
        autodrive_set_mode(atoi(buf));
    if (GetEnvironmentVariableA("NFS4H_AUTODRIVE_TUNE", buf, sizeof(buf)) != 0)
        autodrive_tune(buf);
    if (GetEnvironmentVariableA("NFS4H_AUTODRIVE_PROBE", buf, sizeof(buf)) != 0 && atoi(buf) != 0)
        autodrive_set_probe(atoi(buf));
#ifdef _WIN32
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &hl_main_th, 0, FALSE,
                    DUPLICATE_SAME_ACCESS);
#else
    hl_main_th = GetCurrentThread();
#endif
    atexit(hl_atexit);
    hl_log("headless start; timeout %d s%s", hl_timeout_s, hl_det ? "; deterministic clock" : "");
    hl_stress_setup();
    _beginthread(hl_watchdog_thread, 0, NULL);
    _beginthread(hl_script_thread, 0, NULL);
    _beginthread(hl_monitor_thread, 0, NULL);
}
