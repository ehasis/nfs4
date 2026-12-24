/* headless.h: the headless mode of the static build (src/headless/headless.c, src/headless/headless_game.c) */
#ifndef HEADLESS_H
#define HEADLESS_H
#include <stddef.h>
#include <stdint.h>

enum hl_slot {
    HL_ShowWindow, HL_SetForegroundWindow, HL_SetActiveWindow, HL_SetWindowPos, HL_CreateWindowExA,
    HL_GetAsyncKeyState, HL_SetCursorPos, HL_SetWindowsHookExA, HL_UnhookWindowsHookEx, HL_SystemParametersInfoA,
    HL_SwapMouseButton, HL_MessageBoxA, HL_GetPrivateProfileIntA, HL_GetPrivateProfileStringA, HL_DirectInputCreateA,
    HL_DispatchMessageA, HL_GetTickCount, HL_timeSetEvent, HL_timeKillEvent, HL_CreateFileA, HL_GetLocalTime,
    /* the SDL build's own (src/platform/sdl_plat.c hooks; hl_slot_addr gives NULL in the normal build): the random
       seed's clock, the start and stop of the 128 Hz timer (spec R03 T05) */
    HL_SeedTicks, HL_TimerStart, HL_TimerStop,
    /* stress mode (spec A01): the game's LeaveCriticalSection (normal: its import slot; SDL: sdlt_hook_cs_leave) */
    HL_LeaveCriticalSection,
    /* the SDL build does not import the game's import table (spec R03b T07): the headless SDL build compiles the
       normal seg060, whose dinput_init calls GetModuleHandleA(NULL) through its slot, before the DirectInputCreateA
       that the headless runtime makes fail */
    HL_GetModuleHandleA,
    HL_NSLOTS
};

/* headless_game.c */
void **hl_slot_addr(int slot);
void hl_game_setup(int sound);
void hl_game_snd_lock(int on);
void hl_game_set_mmx(int on);
int hl_game_aio_queued(void);
typedef struct HlAioInfo { int ch, cur, type, status, pri; unsigned int id; int pend, done, level; } HlAioInfo;
int hl_game_aio_info(HlAioInfo *out, int max, int *async_pend);
int hl_game_rand_seed(void);
void hl_game_set_rand_seed(int seed);
/* headless.c: the null sound driver behind seg217's SND_DLL_* */
void *hls_driver_load(void);
void *hls_driver_proc(const char *name);
void hls_driver_unload(void);
void *hl_game_hwnd(void);
int hl_game_ticks(void);
int hl_game_playback(void);          /* g_playback_mode: 0/1 recording, 2/3 a replay plays back */
typedef struct HlMenuState { const char *screen, *link, *help; int sel, kind, last_key, rep_key, kbd_pending, ui, ui_ready, ui_sel; const char *ui_text, *ui_msg; } HlMenuState;
void hl_game_menu_state(HlMenuState *m);
/* spec A09 T02: the mouse on an entry of the current screen (codelink prefix, #index or >screen) or on a dialog's
   button; the entry's index (or 0), -1 none, -2 not selectable, -3 dialog up (menu) / no dialog (ui), -4 a dialog
   without buttons (ui) */
int hl_game_menu_focus(const char *target);
int hl_game_ui_focus(int n);
/* track_ini and weather (spec A09 T05, only for the log): the sky ini of the track (sky_load_config: its folder,
   direction and night) and g_weather_kind (0 none, 1 rain, 2 snow) */
typedef struct HlRaceState { int sim_tick, race_over, lap, node; float speed, x, z; const char *track_ini;
                             int weather; } HlRaceState;
void hl_game_race_state(HlRaceState *r);
/* every car of the race (g_car_ptrs_all, g_all_car_count entries): id -1 for an empty slot */
typedef struct HlCarState { int id, lap, node, place, state; float speed, x, y, z; } HlCarState;
int hl_game_cars(HlCarState *out, int max);
void hl_game_clock_tick(int ms);
/* spec R05 T03: the force feedback probe (NFS4H_FFB_PROBE), SDL headless only; under the define, so that the Win32
   headless build stays byte for byte (a new declaration reorders Open Watcom's static data) */
void hl_game_ffb_probe(void);
void hl_ffb_note(int dev, int forced);  /* its log line (headless.c) */
void hl_game_key(int vk, unsigned int lparam, int up, int ch);

/* hl_debug.c: the debugging channel (spec A14), run by the script's thread; returns only when
   the session in the window cannot listen */
extern volatile int hld_held;               /* the game is stopped, waiting for the client */
void hl_debug_run(const char *file);
/* headless.c, for hl_debug.c */
void hl_logf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
extern int hld_at_sim;
const char *hl_debug_script(char *line);
void hl_main_stop(int sim);                 /* main thread: stops until the script's thread gives the turn back */
void hl_aio_settle(void);                   /* main thread: waits for the file requests to end */
int hl_window_debug(void);                  /* the session is in the window (NFS4H_MODE=debug), with the real clock */
void hl_main_go(void);                      /* there: lets the stopped main thread go on */
int hl_main_wait(int ms);                   /* there: waits for its next stop; 0 when it did not come */
void hl_frame_shown(void);                  /* hl_debug.c: the main thread, after every frame presented */
void hl_game_timer_pause(int on);           /* headless_game.c */
int hl_on_main(int (*fn)(void));            /* script's thread: fn on the main thread, which stays stopped */
void hl_script_turn(void);                  /* script's thread: the turn to the main thread, until its next stop */
void hl_hold_time(int on);
int hl_clock_ticks(void);
unsigned int hl_process_id(void);
int hl_mem_read(uintptr_t at, void *to, size_t n);         /* 0: there is no such memory */
int hl_mem_write(uintptr_t at, const void *from, size_t n); /* 0: nor any that can be written */
void hl_debug_end(int code);

/* headless.c: called by main() (static_main.c) before the game starts */
void hl_init(void);
/* spec R09b T02 (D23): the first thing of main(), the free address space below 4 GB reserved */
void hl_reserve_low(void);

#endif
