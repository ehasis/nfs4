/* sdl_plat.h: the SDL3 platform layer of the SDL build (camada 2; SDL=1 bash tools/build.sh), as seen by
   the game code. Implemented in src/platform/sdl_plat.c, which is the only file that includes the SDL headers (they
   need -ei -zp4 under Open Watcom; the game code is compiled without them), so this interface uses plain C types.

   The window side keeps the game's own structure (seg271): the window thread creates the window and pumps its
   messages, and the game's handlers (win_on_keydown, win_on_activate, ...) run as before. The difference is where
   the messages come from: sdlp_get_message turns SDL events into the Win32 messages those handlers expect. */
#ifndef SDL_PLAT_H
#define SDL_PLAT_H
#include "plat_cc.h"

/* ---- window (call from the window thread, except where noted) ---- */

/* create the game window: fullscreen = borderless over the desktop (as the original popup), else a resizable
   window with client area w x h (both 0: the [SDL] WindowWidth/WindowHeight of nfs4.ini, else 3/4 of the desktop
   height in 4:3). Returns the native handle (the HWND on Windows), 0 on failure. */
void *sdlp_window_create(int fullscreen, int w, int h, const char *title);
void sdlp_window_destroy(void);
/* client area origin on the screen and size, in window coordinates */
void sdlp_window_rect(int *x, int *y, int *w, int *h);
/* move/resize so that the client area is (x, y, w, h) */
void sdlp_window_set_rect(int x, int y, int w, int h);
void sdlp_window_raise(void);
void sdlp_window_minimize(void);            /* any thread */
void sdlp_window_show(int show);
int sdlp_window_minimized(void);           /* IsIconic; any thread */
/* size of the desktop of the window's display (GetSystemMetrics(SM_CXSCREEN/SM_CYSCREEN)) */
void sdlp_desktop_size(int *w, int *h);

/* next message for the window, as GetMessageA: waits for one, fills m[0] = message, m[1] = wparam, m[2] = lparam,
   m[3] = 1 when it is a WM_CHAR made from a key (what TranslateMessage would add); returns 0 once for a quit
   request (sdlp_post_quit, the WM_QUIT of PostQuitMessage), else 1. */
int sdlp_get_message(unsigned int *m);
/* queue a message for the window thread (PostMessageA); any thread. Returns 1 on success. */
int sdlp_post_message(unsigned int msg, unsigned int wparam, int lparam);
#ifdef NFS4_HEADLESS
/* the record and watch modes of the headless build (spec R07 T03): 1 when NFS4H_MODE is record, watch or debug (the game
   visible, as the normal build); m = message, wParam, lParam, translated */
int sdlp_hl_visible(void);
int sdlp_hl_devices(void);          /* and the mouse and controllers: only in debug (spec A14) */
int sdlp_hl_post(unsigned int msg, unsigned int wparam, unsigned int lparam, int translated);
void sdlp_hl_set_msg_hook(int (*hook)(const unsigned int *m));
#endif
void sdlp_post_quit(void);

/* ---- keyboard and mouse ---- */

/* GetAsyncKeyState: 0x8000 when the virtual key vk is down, else 0; any thread */
int sdlp_async_key_state(int vk);
void sdlp_show_cursor(int show);

/* ---- the game's mouse (seg060, which read it from DirectInput; docs/platform/mouse-keyboard.md) ----
   The position of the system cursor over the picture (the mode_w x mode_h video mode fitted 4:3 into the window,
   as the sdl3 driver draws it), in the mode's coordinates; the game keeps it within its bounds. The system cursor is
   hidden over the window: the game draws its own. Any thread. */
/* the game moved its cursor: (x, y) until the mouse moves; the system cursor goes there, with the window focused */
void sdlp_mouse_set_pos(int x, int y, int mode_w, int mode_h);
/* the cursor, the wheel (120 per notch since the last poll, + away from the user) and the button changes since the
   last poll, in order: trans[i] = button (0 left, 1 right, 2 middle, 3 X1) | 0x80 when pressed. Returns the number
   of changes (at most max; the buffer keeps 32, as the DirectInput buffer of the game). */
int sdlp_mouse_poll(int mode_w, int mode_h, int *x, int *y, int *wheel, unsigned char *trans, int max);

/* ---- controllers (seg060, which read them from DirectInput; docs/platform/controllers.md) ----
   Each controller gives the DIJOYSTATE of DirectInput: gamepads in the layout DirectInput gives the Xbox controller
   (X/Y left stick, Z both triggers, Rx/Ry right stick; buttons A B X Y LB RB Back Start L3 R3; POV 0 the d-pad),
   other devices with their axes, buttons and hats in SDL's order. */
/* open the connected controllers (at most 16), once; returns how many */
int sdlp_joy_open_all(void);
void sdlp_joy_close_all(void);
const char *sdlp_joy_name(int dev);
/* the DirectInput joystick subtype: 4 gamepad, 6 wheel, 2 other */
int sdlp_joy_kind(int dev);
/* masks of the buttons (32), POVs (4) and axes (8: X Y Z Rx Ry Rz slider0 slider1) */
void sdlp_joy_caps(int dev, unsigned int *buttons, unsigned int *povs, unsigned int *axes);
/* DIPROP_DEADZONE (saturation 0) / DIPROP_SATURATION (1) of an axis (8 = all), 0..10000: set (set != 0) or get
   *value; returns 0 (DI_OK) or -1 */
int sdlp_joy_prop(int dev, int axis, int saturation, int *value, int set);
/* the DIJOYSTATE (0x50 bytes) of a controller; 0 when it is gone */
int sdlp_joy_state(int dev, unsigned int *st);

/* ---- force feedback as gamepad rumble (spec R05 T04, docs/platform/rumble.md) ----
   seg060's DirectInput force feedback calls, from the game thread. A gamepad with rumble gets the force feedback
   flag (8) unless [SDL] Rumble=0; the effects the game makes (in its effect table, a DIEFFECT per slot) are mixed
   into the two motors. eff is the game's effect slot (0..29), dieffect the DIEFFECT of that slot. */
/* 1 when the game may treat the controller as force feedback ([SDL] Rumble and a gamepad with rumble) */
int sdlp_ffb_capable(int dev);
/* SendForceFeedbackCommand: 1 reset, 2 stop all, 4 pause, 8 continue, 0x10 actuators on, 0x20 actuators off */
void sdlp_ffb_command(int dev, int cmd);
/* DIPROP_FFGAIN, 0..10000 */
void sdlp_ffb_gain(int dev, int gain);
/* CreateEffect of the DirectInput type index type (seg060 g_effect_guids: 0 constant, 3 square, 4 sine, ...) */
void sdlp_ffb_create(int dev, int eff, int type, const void *dieffect);
/* SetParameters: duration, gain and type specific parameters again from the DIEFFECT */
void sdlp_ffb_params(int eff, const void *dieffect);
void sdlp_ffb_start(int eff);
void sdlp_ffb_stop(int eff);

/* ---- log (nfs4_sdl.log, unless [SDL] Log=0); any thread ---- */
void sdlp_log(const char *fmt, ...);
/* an integer of [SDL] in nfs4.ini (NFS4SDL_<KEY> in the environment wins), def when absent */
int sdlp_cfg_int(const char *key, int def);
/* a string of [SDL] in nfs4.ini (NFS4SDL_<KEY> wins): buf, or NULL when absent */
const char *sdlp_cfg_str(const char *key, char *buf, int size);
/* the game window's SDL_Window (NULL before sdlp_window_create): the built-in video driver draws on it (spec R04) */
void *sdlp_sdl_window(void);

/* ---- clock (docs/platform/timer.md; spec R03 T05); any thread ---- */
unsigned int sdlp_ticks_ms(void);               /* GetTickCount: milliseconds */
unsigned int sdlp_seed_ms(void);                /* a clock that differs from one start to the next (random seed) */
void sdlp_local_time(void *systemtime);         /* GetLocalTime: fills a SYSTEMTIME */
/* seg216's 128 Hz tick: fire() every 1/rate_hz s on an absolute schedule, on SDL's timer thread, until it returns
   0 or sdlp_timer_stop; returns the timer id, 0 on failure */
int sdlp_timer_start(int rate_hz, int (*fire)(void));
void sdlp_timer_stop(int id);
/* the hooks behind the calls above (stdcall, shaped as the Win32 calls they replace): the headless runtime puts its
   virtual clock there (src/headless/headless_game.c hl_slot_addr) */
extern unsigned int (__stdcall *sdlp_hook_ticks)(void);
extern unsigned int (__stdcall *sdlp_hook_seed)(void);
extern void (__stdcall *sdlp_hook_local_time)(unsigned short *st);
extern int (__stdcall *sdlp_hook_timer_start)(int rate_hz, int (*fire)(void));
extern void (__stdcall *sdlp_hook_timer_stop)(int id);
/* called by the tick thread on every tick: with [SDL] TickLog=1, logs the intervals between ticks every 10 s */
void sdlp_tick_probe(void);

/* ---- sound (src/platform/sdl_snd.c; docs/platform/sound-plan.md) ----
   The driver of eacsnd.dll on SDL3 audio: seg217's snd_load_driver takes the 19 iSND* functions from here instead of
   LoadLibrary("eacsnd.dll") + GetProcAddress, and the rest of the game is unchanged. */
void *sdls_driver_load(void);                    /* LoadLibraryA: nonzero */
void *sdls_driver_proc(const char *name);        /* GetProcAddress by the export name ("_iSNDdirectserve@0") */
void sdls_driver_unload(void);                   /* FreeLibrary: stops and closes the audio */

/* ---- threads and events (src/platform/sdl_thread.c; spec R03 T03; semantics at the top of that file) ----
   Handles are opaque pointers (events and threads alike); any thread. */
/* a thread running entry(arg), created suspended; *id = its thread id. NULL on failure. */
void *sdlt_thread_create(int (__stdcall *entry)(void *), void *arg, unsigned int stack, unsigned int *id);
void sdlt_thread_resume(void *th);
/* the calling thread becomes the main thread (its own handle, in place of DuplicateHandle); returns it */
void *sdlt_thread_main(void);
void *sdlt_thread_self(void);                   /* the calling thread's handle (NULL: not one of the game's) */
unsigned int sdlt_thread_id(void);              /* GetCurrentThreadId */
/* th (void *)-1 = the calling thread (GetCurrentThread), whether or not it is one of the game's */
/* the game's level -3..3, kept and applied by the thread itself (now, if th is the caller) */
void sdlt_thread_set_priority(void *th, int level);
int sdlt_thread_get_priority(void *th);
/* asks th to stop: it leaves at its next wait or sleep (the caller: at once); waits up to 1 s for that */
void sdlt_thread_terminate(void *th);
void sdlt_thread_exit(void);
void sdlt_sleep(unsigned int ms);
void *sdlt_event_create(int manual);
void sdlt_event_set(void *ev);
void sdlt_event_reset(void *ev);
void sdlt_event_pulse(void *ev);
void sdlt_close(void *h);                       /* CloseHandle of an event or a thread */
/* WaitForMultipleObjectsEx(count, h, FALSE, timeout_ms): index of the signalled one, -1 timeout, -2 failure */
int sdlt_wait_any(unsigned int count, void **h, unsigned int timeout_ms);
/* the calling thread's last error (SetLastError/GetLastError of the SDL build; Win32 codes; 0 until set) */
void sdlt_set_last_error(unsigned int err);
unsigned int sdlt_get_last_error(void);
/* critical sections: src/include/platform/plat_sys.h (sdlt_cs_*); these two, stdcall, go into the import table slots of
   Enter/LeaveCriticalSection for the assembly still calling through them (static_main, until R06) */
void __stdcall sdlt_cs_enter_std(void *cs);
void __stdcall sdlt_cs_leave_std(void *cs);
#ifdef NFS4_HEADLESS
/* every sdlt_cs_leave goes through it (the stress mode of spec A01, headless.c) */
extern void (__stdcall *sdlt_hook_cs_leave)(void *cs);
#endif

/* ---- INI files (src/platform/sdl_ini.c; spec R03 T06): the Win32 calls, same results on the same files ---- */
unsigned int __stdcall sdli_GetPrivateProfileStringA(const char *section, const char *key, const char *def,
                                                      char *buf, unsigned int size, const char *file);
unsigned int __stdcall sdli_GetPrivateProfileIntA(const char *section, const char *key, int def, const char *file);
unsigned int __stdcall sdli_GetPrivateProfileSectionA(const char *section, char *buf, unsigned int size,
                                                       const char *file);
int __stdcall sdli_WritePrivateProfileStringA(const char *section, const char *key, const char *val,
                                              const char *file);
/* the game's calls through its import table go through these (the headless runtime replaces them) */
extern unsigned int (__stdcall *sdlp_hook_ini_int)(const char *, const char *, int, const char *);
extern unsigned int (__stdcall *sdlp_hook_ini_str)(const char *, const char *, const char *, char *, unsigned int,
                                                    const char *);

/* ---- files (src/platform/sdl_file.c; spec R03 T07; semantics at the top of that file): the Win32 calls of seg380's fio,
   same shapes; handles are opaque pointers, (void *)-1 the failed open; errors in sdlt_get_last_error ---- */
void *__stdcall sdlf_CreateFileA(const char *name, unsigned int access, unsigned int share, void *sa,
                                 unsigned int disp, unsigned int flags, void *tmpl);
int __stdcall sdlf_ReadFile(void *h, void *buf, unsigned int n, unsigned int *got, void *ov);
int __stdcall sdlf_WriteFile(void *h, const void *buf, unsigned int n, unsigned int *put, void *ov);
unsigned int __stdcall sdlf_SetFilePointer(void *h, int dist, int *dist_high, unsigned int method);
unsigned int __stdcall sdlf_GetFileSize(void *h, unsigned int *high);
int __stdcall sdlf_SetEndOfFile(void *h);
void *__stdcall sdlf_CreateFileMappingA(void *h, void *sa, unsigned int prot, unsigned int size_high,
                                        unsigned int size_low, const char *name);
void *__stdcall sdlf_MapViewOfFile(void *hmap, unsigned int acc, unsigned int off_high, unsigned int off_low,
                                   unsigned int n);
int __stdcall sdlf_UnmapViewOfFile(const void *base);
int __stdcall sdlf_CloseHandle(void *h);            /* a file or a mapping */
/* the game's opens go through this (the headless runtime's file trace replaces it) */
extern void *(__stdcall *sdlf_hook_open)(const char *, unsigned int, unsigned int, void *, unsigned int,
                                         unsigned int, void *);
/* a path of the game (ANSI) as UTF-8, for SDL; SDL_free it */
char *sdlf_utf8(const char *path);
#ifndef _WIN32
char *sdlf_path(const char *path);              /* the path of the system (spec R10a T05): plat_sys.h */
void sdlf_path_free(char *p);
#endif
/* folders, searches and paths (T08): the Win32 calls of seg380, seg232, seg066, seg103, seg134, seg179 */
unsigned int __stdcall sdlf_GetFileAttributesA(const char *path);
int __stdcall sdlf_CreateDirectoryA(const char *path, void *sa);
int __stdcall sdlf_DeleteFileA(const char *path);
int __stdcall sdlf_SetCurrentDirectoryA(const char *path);              /* cut: fails, logged */
unsigned int __stdcall sdlf_GetCurrentDirectoryA(unsigned int size, char *buf);
int __stdcall sdlf_GetDiskFreeSpaceA(const char *root, unsigned int *spc, unsigned int *bps, unsigned int *freec,
                                     unsigned int *totc);                /* fixed values */
unsigned int __stdcall sdlf_GetFullPathNameA(const char *path, unsigned int size, char *buf, char **filepart);
char *__stdcall sdlf_CharUpperA(char *s);
unsigned int __stdcall sdlf_GetModuleFileNameA(void *module, char *buf, unsigned int size);
void *__stdcall sdlf_FindFirstFileA(const char *pattern, void *wfd);   /* wfd: a WIN32_FIND_DATAA */
int __stdcall sdlf_FindNextFileA(void *h, void *wfd);
int __stdcall sdlf_FindClose(void *h);
/* the last-write FILETIME (ft[0] low, ft[1] high) of a file; 0 (ft untouched) when there is no such file */
int sdlf_file_write_time(const char *path, unsigned int *ft);
/* the exe's name for sdlf_GetModuleFileNameA (static_main, from argv[0]) */
void sdlf_set_exe_path(const char *argv0);

/* ---- the Win32 part of the platform (src/platform/sdl_win32.c, #ifdef _WIN32; the closed list of spec R03, D6) ---- */
/* named mutex of the single instance (R03 T09; seg129, seg319): CreateMutexA (*existed = it was there already),
   "OpenMutexA succeeds", CloseHandle */
void *sdlw_mutex_create(const char *name, int owned, int *existed);
int sdlw_mutex_exists(const char *name);
void sdlw_mutex_close(void *h);
void sdlw_console(void);
int sdly_can_save_frame(void);             /* sdl_sys.c (spec A13) */
int sdly_save_frame(const char *path);
#ifdef NFS4_HEADLESS
int sdly_save_front(const char *path);     /* the last frame presented (spec A14) */
#endif
/* exceptions (R03 T12, D4): fn under seg042's crash guard (report = the filter, given the EXCEPTION_POINTERS, the
   result of UnhandledExceptionFilter and "is a breakpoint"; crash = the handler); NFS4SDL_TESTCRASH=1 makes a fault
   inside it */
void sdlw_call_guarded(void (*fn)(void), int (*report)(void *, int, int), void (*crash)(void));
int sdlw_error_mode_probe(void);                /* SetErrorMode + debugger probe: 1 when a debugger is attached */
void sdlw_no_error_box(void);                   /* SetErrorMode(SEM_NOGPFAULTERRORBOX) */
void sdlw_fault_log_install(void);              /* the fault log of static_main (nfs4_fault.log) */
#ifndef _WIN32
/* RaiseException(code, 0, 0, NULL) through the guards (spec R10a T03; src/platform/sdl_posix.c) */
void sdlw_raise_exception(unsigned int code);
/* the heartbeat of the hang watch (spec R10b T01, D8): a counter in /dev/shm/nfs4_sdl.<pid>.beat, from the
   window's creation (sdlw_beat_open) to its destruction or the exit (sdlw_beat_close); sdlw_beat at every pass of the event
   loop (tools/debug/hang_watch.py reads it) */
void sdlw_beat_open(void);
void sdlw_beat(void);
void sdlw_beat_close(void);                     /* removes the file (window destroyed, exit, ExitProcess) */
#endif

/* ---- memory, system and messages (src/platform/sdl_sys.c; spec R03 T09; semantics at the top of that file) ---- */
void *__stdcall sdly_VirtualAlloc(void *addr, unsigned int size, unsigned int type, unsigned int prot);
int __stdcall sdly_VirtualFree(void *p, unsigned int size, unsigned int type);  /* 0: not a block */
void __stdcall sdly_GetSystemInfo(void *si);
void __stdcall sdly_GlobalMemoryStatus(void *ms);
int __stdcall sdly_MessageBoxA(void *hwnd, const char *text, const char *caption, unsigned int type);
/* the game's message boxes go through this (the headless runtime replaces it) */
extern int (__stdcall *sdly_hook_msgbox)(void *, const char *, const char *, unsigned int);
int __stdcall sdly_SetEnvironmentVariableA(const char *name, const char *value);
int __stdcall sdly_GetKeyboardType(int which);
int sdly_open_url(const char *url);             /* ShellExecuteA(..., "open", url, ...) */
int sdly_desktop_bpp(void);                     /* bits per pixel of the desktop */
void sdly_debug_output(const char *s);          /* OutputDebugStringA: to nfs4_sdl.log */
void sdly_debug_break(void);
void sdly_exit_process(int code);               /* ExitProcess */
/* the Desktop folder of the user (seg134's registry Shell Folders value), without the final separator, in the
   game's ANSI; "" when there is none (src/platform/sdl_file.c) */
void sdlf_desktop_dir(char *buf, unsigned int size);

#endif
