/* sdl_plat.c: the SDL3 platform layer of the SDL build (camada 2), interface in src/include/platform/sdl_plat.h.
   Compiled by Open Watcom with -ei -zp4 (enums as int, SDL's 4-byte structure packing: the layouts then match the
   MSVC-built SDL3.dll) and linked to SDL3.dll through its MSVC import library (ext/sdl3/.../lib/x86/SDL3.lib).

   Window and events: the game's window thread (seg271 win_thread_proc) calls sdlp_window_create, then
   sdlp_get_message in its loop, and dispatches each message to win_wndproc as it did with GetMessageA. This file
   makes those messages from SDL events: keys (WM_KEYDOWN/WM_SYSKEYDOWN with the PC scancode and the virtual key the
   game reads, plus the WM_CHAR that TranslateMessage would add), text (WM_CHAR), mouse (WM_MOUSEMOVE and the button
   messages), focus (WM_ACTIVATEAPP/WM_ACTIVATE), move/size/expose (WM_MOVE/WM_SIZE/WM_PAINT), close (WM_CLOSE) and
   the game's own posted messages (SDL user events). Alt+Enter switches between fullscreen and a window here.

   Settings: [SDL] in nfs4.ini (the game's folder), or NFS4SDL_<KEY> in the environment, which wins:
     Window=1                  start in a window (default: fullscreen, as the game)
     WindowWidth/WindowHeight  client size of the window (default: 3/4 of the desktop height, 4:3)
     OpenGL=0                  do not create the window for OpenGL (the sdl3 THRASH driver needs it; default 1)
     Log=0                     no nfs4_sdl.log
     TickLog=1                 every 10 s, the intervals between the game's 128 Hz ticks in the log
     ImportLog=1               import probe (src/platform/sdl_win32.c): callers and counts of every import at exit
     AutoDrive=1|2             the AI drives the player's car (spec A02, src/runtime/autodrive.c): 1 as an AI racer, 2 the AI
                               plans and drives through the player's input (default 0; not read by the headless build);
                               at the start of every race. Pause/Break turns it off and on in the race (with
                               AutoDrive=0 it turns mode 2 on)
     AutoDriveTune=k=v;k=v     the controller of mode 2 (src/runtime/autodrive.c, ad_tune)
     Rumble=0                  no force feedback: gamepads without the force feedback flag (default 1: the game's
                               effects as rumble, spec R05, docs/platform/rumble.md)
     RumbleGain=100            strength of the rumble, percent (on top of the game's own force feedback settings)
     RumbleLog=1               every effect, command and motor change in the log
     Precision24=0             the simulation without the 24-bit precision of the original's x87: another physics, only
                               to compare (spec A07, src/runtime/static_main.c; default 1)
     KeyLog=1                  every key event of SDL in the log (outside Windows: spec R10b T02) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <SDL3/SDL.h>
#include "sdl_plat.h"
#include "sdl_video.h"
#include "autodrive.h"
#ifdef NFS4_X87_SHIM   /* the x87 build of x86-64: the float result through the SSE shim (x87_shim.h, spec R09b) */
#define SDL_GetWindowPixelDensity nfs4_x87_SDL_GetWindowPixelDensity
#define SDL_WarpMouseInWindow nfs4_x87_SDL_WarpMouseInWindow
#endif

int sdly_thrash_wants_gl(void);        /* src/platform/sdl_sys.c (spec R04): the THRASH driver draws with OpenGL */

/* ---- log and settings ---- */

static FILE *g_log;
static int g_log_on;                    /* 1 on, -1 off, 0 not read yet ([SDL] Log) */
static SDL_Mutex *g_log_mx;

static int cfg_int(const char *key, int def);
static void ffb_focus(int on);              /* force feedback (spec R05 T04), with the controllers below */
static void ffb_update(int dev);

static void vlg(const char *fmt, va_list ap)
{
    if (g_log_on == 0)
        g_log_on = cfg_int("Log", 1) ? 1 : -1;
    if (g_log_on < 0)
        return;
    if (g_log_mx == NULL)
        g_log_mx = SDL_CreateMutex();   /* lines come from the window, main and sound timer threads */
    SDL_LockMutex(g_log_mx);
    if (g_log == NULL) {
        g_log = fopen("nfs4_sdl.log", "w");
        if (g_log == NULL) {
            g_log_on = -1;
            SDL_UnlockMutex(g_log_mx);
            return;
        }
    }
    fprintf(g_log, "%8u ", (unsigned)SDL_GetTicks());
    vfprintf(g_log, fmt, ap);
    fputc('\n', g_log);
    fflush(g_log);
    SDL_UnlockMutex(g_log_mx);
}

static void lg(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vlg(fmt, ap);
    va_end(ap);
}

void sdlp_log(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vlg(fmt, ap);
    va_end(ap);
}

#ifndef NFS4_HEADLESS
/* the log of the AI driver (src/runtime/autodrive.c, spec A02); the headless build has its own (src/headless/headless.c) */
void autodrive_log(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vlg(fmt, ap);
    va_end(ap);
}
#endif

/* value of key in [SDL] of nfs4.ini (NFS4SDL_<KEY> in the environment wins); NULL when absent */
static const char *cfg(const char *key, char *buf, int size)
{
    char env[64];
    const char *v;
    size_t i;

    snprintf(env, sizeof(env), "NFS4SDL_%s", key);
    for (i = 8; env[i] != '\0'; i++)
        env[i] = (char)toupper((unsigned char)env[i]);
    v = getenv(env);
    if (v != NULL) {
        snprintf(buf, size, "%s", v);
        return buf;
    }
    /* nfs4.ini of the current folder (the game's), through the platform's INI (src/platform/sdl_ini.c, spec R03 T06);
       a default no value can have tells a missing key */
    sdli_GetPrivateProfileStringA("SDL", key, "\x01", buf, (unsigned int)size, ".\\nfs4.ini");
    return buf[0] == '\x01' ? NULL : buf;
}

static int cfg_int(const char *key, int def)
{
    char buf[64];

    return cfg(key, buf, sizeof(buf)) != NULL ? atoi(buf) : def;
}

int sdlp_cfg_int(const char *key, int def)
{
    return cfg_int(key, def);
}

const char *sdlp_cfg_str(const char *key, char *buf, int size)
{
    return cfg(key, buf, size);
}

/* ---- keys: SDL scancode -> PC (set 1) scancode, extended flag, Windows virtual key ---- */

typedef struct {
    unsigned short sc;          /* SDL_Scancode */
    unsigned char scan;         /* PC scancode (set 1) */
    unsigned char ext;          /* extended key (bit 24 of the lparam) */
    unsigned char vk;           /* virtual key; for the keypad digits: the one with Num Lock on */
    unsigned char vk_nav;       /* keypad with Num Lock off: the navigation key (0 = same as vk) */
} KeyMap;

static const KeyMap g_keys[] = {
    {SDL_SCANCODE_A, 0x1e, 0, 'A', 0}, {SDL_SCANCODE_B, 0x30, 0, 'B', 0}, {SDL_SCANCODE_C, 0x2e, 0, 'C', 0},
    {SDL_SCANCODE_D, 0x20, 0, 'D', 0}, {SDL_SCANCODE_E, 0x12, 0, 'E', 0}, {SDL_SCANCODE_F, 0x21, 0, 'F', 0},
    {SDL_SCANCODE_G, 0x22, 0, 'G', 0}, {SDL_SCANCODE_H, 0x23, 0, 'H', 0}, {SDL_SCANCODE_I, 0x17, 0, 'I', 0},
    {SDL_SCANCODE_J, 0x24, 0, 'J', 0}, {SDL_SCANCODE_K, 0x25, 0, 'K', 0}, {SDL_SCANCODE_L, 0x26, 0, 'L', 0},
    {SDL_SCANCODE_M, 0x32, 0, 'M', 0}, {SDL_SCANCODE_N, 0x31, 0, 'N', 0}, {SDL_SCANCODE_O, 0x18, 0, 'O', 0},
    {SDL_SCANCODE_P, 0x19, 0, 'P', 0}, {SDL_SCANCODE_Q, 0x10, 0, 'Q', 0}, {SDL_SCANCODE_R, 0x13, 0, 'R', 0},
    {SDL_SCANCODE_S, 0x1f, 0, 'S', 0}, {SDL_SCANCODE_T, 0x14, 0, 'T', 0}, {SDL_SCANCODE_U, 0x16, 0, 'U', 0},
    {SDL_SCANCODE_V, 0x2f, 0, 'V', 0}, {SDL_SCANCODE_W, 0x11, 0, 'W', 0}, {SDL_SCANCODE_X, 0x2d, 0, 'X', 0},
    {SDL_SCANCODE_Y, 0x15, 0, 'Y', 0}, {SDL_SCANCODE_Z, 0x2c, 0, 'Z', 0},
    {SDL_SCANCODE_1, 0x02, 0, '1', 0}, {SDL_SCANCODE_2, 0x03, 0, '2', 0}, {SDL_SCANCODE_3, 0x04, 0, '3', 0},
    {SDL_SCANCODE_4, 0x05, 0, '4', 0}, {SDL_SCANCODE_5, 0x06, 0, '5', 0}, {SDL_SCANCODE_6, 0x07, 0, '6', 0},
    {SDL_SCANCODE_7, 0x08, 0, '7', 0}, {SDL_SCANCODE_8, 0x09, 0, '8', 0}, {SDL_SCANCODE_9, 0x0a, 0, '9', 0},
    {SDL_SCANCODE_0, 0x0b, 0, '0', 0},
    {SDL_SCANCODE_RETURN, 0x1c, 0, 0x0d, 0}, {SDL_SCANCODE_ESCAPE, 0x01, 0, 0x1b, 0},
    {SDL_SCANCODE_BACKSPACE, 0x0e, 0, 0x08, 0}, {SDL_SCANCODE_TAB, 0x0f, 0, 0x09, 0},
    {SDL_SCANCODE_SPACE, 0x39, 0, 0x20, 0}, {SDL_SCANCODE_MINUS, 0x0c, 0, 0xbd, 0},
    {SDL_SCANCODE_EQUALS, 0x0d, 0, 0xbb, 0}, {SDL_SCANCODE_LEFTBRACKET, 0x1a, 0, 0xdb, 0},
    {SDL_SCANCODE_RIGHTBRACKET, 0x1b, 0, 0xdd, 0}, {SDL_SCANCODE_BACKSLASH, 0x2b, 0, 0xdc, 0},
    {SDL_SCANCODE_NONUSHASH, 0x2b, 0, 0xdc, 0}, {SDL_SCANCODE_SEMICOLON, 0x27, 0, 0xba, 0},
    {SDL_SCANCODE_APOSTROPHE, 0x28, 0, 0xde, 0}, {SDL_SCANCODE_GRAVE, 0x29, 0, 0xc0, 0},
    {SDL_SCANCODE_COMMA, 0x33, 0, 0xbc, 0}, {SDL_SCANCODE_PERIOD, 0x34, 0, 0xbe, 0},
    {SDL_SCANCODE_SLASH, 0x35, 0, 0xbf, 0}, {SDL_SCANCODE_CAPSLOCK, 0x3a, 0, 0x14, 0},
    {SDL_SCANCODE_F1, 0x3b, 0, 0x70, 0}, {SDL_SCANCODE_F2, 0x3c, 0, 0x71, 0}, {SDL_SCANCODE_F3, 0x3d, 0, 0x72, 0},
    {SDL_SCANCODE_F4, 0x3e, 0, 0x73, 0}, {SDL_SCANCODE_F5, 0x3f, 0, 0x74, 0}, {SDL_SCANCODE_F6, 0x40, 0, 0x75, 0},
    {SDL_SCANCODE_F7, 0x41, 0, 0x76, 0}, {SDL_SCANCODE_F8, 0x42, 0, 0x77, 0}, {SDL_SCANCODE_F9, 0x43, 0, 0x78, 0},
    {SDL_SCANCODE_F10, 0x44, 0, 0x79, 0}, {SDL_SCANCODE_F11, 0x57, 0, 0x7a, 0},
    {SDL_SCANCODE_F12, 0x58, 0, 0x7b, 0},
    {SDL_SCANCODE_PRINTSCREEN, 0x37, 1, 0x2c, 0}, {SDL_SCANCODE_SCROLLLOCK, 0x46, 0, 0x91, 0},
    {SDL_SCANCODE_PAUSE, 0x45, 0, 0x13, 0}, {SDL_SCANCODE_INSERT, 0x52, 1, 0x2d, 0},
    {SDL_SCANCODE_HOME, 0x47, 1, 0x24, 0}, {SDL_SCANCODE_PAGEUP, 0x49, 1, 0x21, 0},
    {SDL_SCANCODE_DELETE, 0x53, 1, 0x2e, 0}, {SDL_SCANCODE_END, 0x4f, 1, 0x23, 0},
    {SDL_SCANCODE_PAGEDOWN, 0x51, 1, 0x22, 0}, {SDL_SCANCODE_RIGHT, 0x4d, 1, 0x27, 0},
    {SDL_SCANCODE_LEFT, 0x4b, 1, 0x25, 0}, {SDL_SCANCODE_DOWN, 0x50, 1, 0x28, 0},
    {SDL_SCANCODE_UP, 0x48, 1, 0x26, 0}, {SDL_SCANCODE_NUMLOCKCLEAR, 0x45, 1, 0x90, 0},
    {SDL_SCANCODE_KP_DIVIDE, 0x35, 1, 0x6f, 0}, {SDL_SCANCODE_KP_MULTIPLY, 0x37, 0, 0x6a, 0},
    {SDL_SCANCODE_KP_MINUS, 0x4a, 0, 0x6d, 0}, {SDL_SCANCODE_KP_PLUS, 0x4e, 0, 0x6b, 0},
    {SDL_SCANCODE_KP_ENTER, 0x1c, 1, 0x0d, 0},
    {SDL_SCANCODE_KP_1, 0x4f, 0, 0x61, 0x23}, {SDL_SCANCODE_KP_2, 0x50, 0, 0x62, 0x28},
    {SDL_SCANCODE_KP_3, 0x51, 0, 0x63, 0x22}, {SDL_SCANCODE_KP_4, 0x4b, 0, 0x64, 0x25},
    {SDL_SCANCODE_KP_5, 0x4c, 0, 0x65, 0x0c}, {SDL_SCANCODE_KP_6, 0x4d, 0, 0x66, 0x27},
    {SDL_SCANCODE_KP_7, 0x47, 0, 0x67, 0x24}, {SDL_SCANCODE_KP_8, 0x48, 0, 0x68, 0x26},
    {SDL_SCANCODE_KP_9, 0x49, 0, 0x69, 0x21}, {SDL_SCANCODE_KP_0, 0x52, 0, 0x60, 0x2d},
    {SDL_SCANCODE_KP_PERIOD, 0x53, 0, 0x6e, 0x2e},
    {SDL_SCANCODE_NONUSBACKSLASH, 0x56, 0, 0xe2, 0}, {SDL_SCANCODE_APPLICATION, 0x5d, 1, 0x5d, 0},
    {SDL_SCANCODE_INTERNATIONAL1, 0x73, 0, 0xc1, 0},     /* ABNT2 "/?" */
    {SDL_SCANCODE_KP_COMMA, 0x7e, 0, 0xc2, 0},           /* ABNT2 keypad "." */
    {SDL_SCANCODE_LCTRL, 0x1d, 0, 0x11, 0}, {SDL_SCANCODE_LSHIFT, 0x2a, 0, 0x10, 0},
    {SDL_SCANCODE_LALT, 0x38, 0, 0x12, 0}, {SDL_SCANCODE_LGUI, 0x5b, 1, 0x5b, 0},
    {SDL_SCANCODE_RCTRL, 0x1d, 1, 0x11, 0}, {SDL_SCANCODE_RSHIFT, 0x36, 0, 0x10, 0},
    {SDL_SCANCODE_RALT, 0x38, 1, 0x12, 0}, {SDL_SCANCODE_RGUI, 0x5c, 1, 0x5c, 0},
};

static const KeyMap *key_find(SDL_Scancode sc)
{
    int i;

    for (i = 0; i < (int)(sizeof(g_keys) / sizeof(g_keys[0])); i++)
        if (g_keys[i].sc == sc)
            return &g_keys[i];
    return NULL;
}

#ifdef NFS4_HEADLESS
/* the visible modes of the headless build (NFS4H_MODE=record or watch, spec R07 T03; debug, spec A14): the window shown
   with the settings of the normal build and the real keyboard; the controllers stay off but in debug. Read from the environment, so it
   holds before src/headless/headless.c starts. */
int sdlp_hl_visible(void)
{
    static int v = -1;

    if (v < 0) {
        const char *mode = SDL_getenv("NFS4H_MODE");

        v = mode != NULL && (SDL_strcasecmp(mode, "record") == 0 || SDL_strcasecmp(mode, "watch") == 0
                             || SDL_strcasecmp(mode, "debug") == 0);
    }
    return v;
}

/* the mouse and the controllers too, as in the normal build: only the debugging session in the window. The scripts
   that record writes and watch plays are for the hidden mode, which has neither */
int sdlp_hl_devices(void)
{
    static int v = -1;

    if (v < 0) {
        const char *mode = SDL_getenv("NFS4H_MODE");

        v = mode != NULL && SDL_strcasecmp(mode, "debug") == 0;
    }
    return v;
}
#endif

int sdlp_async_key_state(int vk)
{
    const bool *ks;
    int i;

#ifdef NFS4_HEADLESS
    if (!sdlp_hl_visible())
        return 0;                       /* headless: no real keyboard (the keys come from the script) */
#endif
    ks = SDL_GetKeyboardState(NULL);
    if (ks == NULL)
        return 0;
    for (i = 0; i < (int)(sizeof(g_keys) / sizeof(g_keys[0])); i++)
        if ((g_keys[i].vk == vk || g_keys[i].vk_nav == vk) && ks[g_keys[i].sc])
            return 0x8000;
    return 0;
}

/* ---- the window and its message queue ---- */

static SDL_Window *g_win;
static int g_fullscreen;
static int g_quit;                      /* sdlp_post_quit: the next sdlp_get_message returns 0 */
static Uint32 g_ev_post;                /* SDL user event of sdlp_post_message */
static unsigned int g_q[64][4];         /* messages made from one SDL event (window thread only) */
#ifdef NFS4_HEADLESS
static int (*g_hl_msg_hook)(const unsigned int *m);    /* record and watch modes: 0 drops the message */
#endif
static int g_qh, g_qn;
static int g_last_scan, g_last_ext;     /* of the last key down: the scancode of the WM_CHAR that follows */

static void q_put(unsigned int msg, unsigned int wparam, unsigned int lparam, unsigned int translated)
{
    unsigned int *e;

    if (g_qn == 64)
        return;
    e = g_q[(g_qh + g_qn) % 64];
    e[0] = msg;
    e[1] = wparam;
    e[2] = lparam;
    e[3] = translated;
    g_qn++;
}

static void window_default_size(int *w, int *h)
{
    int dw = 640, dh = 480;

    *w = cfg_int("WindowWidth", 0);
    *h = cfg_int("WindowHeight", 0);
    if (*w > 0 && *h > 0)
        return;
    sdlp_desktop_size(&dw, &dh);
    *h = dh * 3 / 4;
    *w = *h * 4 / 3;
    if (*w > dw * 9 / 10) {
        *w = dw * 9 / 10;
        *h = *w * 3 / 4;
    }
}

static int sdl_up;

static int sdl_start(void)
{
    if (sdl_up)
        return 1;
    g_log_on = cfg_int("Log", 1) ? 1 : -1;
    SDL_SetHint(SDL_HINT_WINDOWS_CLOSE_ON_ALT_F4, "1");
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "0");    /* as the original, which turned it off in fullscreen */
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        lg("SDL_Init(VIDEO): %s", SDL_GetError());
        return 0;
    }
    g_ev_post = SDL_RegisterEvents(1);
#ifndef NFS4_HEADLESS
    autodrive_set_mode(cfg_int("AutoDrive", 0));    /* spec A02 */
    {
        char tune[256];

        if (cfg("AutoDriveTune", tune, sizeof(tune)) != NULL)
            autodrive_tune(tune);
    }
#endif
    lg("SDL %d.%d.%d up, video driver %s", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
       SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()),
       SDL_GetCurrentVideoDriver());
    sdl_up = 1;
    return 1;
}

void *sdlp_window_create(int fullscreen, int w, int h, const char *title)
{
    SDL_WindowFlags fl = 0;
    void *native = NULL;

    if (!sdl_start())
        return NULL;
#ifdef NFS4_HEADLESS
    if (!sdlp_hl_visible()) {
        /* headless (src/headless/headless.c): a hidden 640x480 window, never shown, no OpenGL (the null THRASH driver) */
        fullscreen = 0;
        w = 640;
        h = 480;
        fl |= SDL_WINDOW_HIDDEN;
        if (sdly_thrash_wants_gl())
            fl |= SDL_WINDOW_OPENGL;            /* a driver that draws: the built-in one (spec R04, D6) */
    } else
#endif
    {
        if (cfg_int("Window", 0))
            fullscreen = 0;
        if (cfg_int("OpenGL", 1))
            fl |= SDL_WINDOW_OPENGL;
    }
    if (fullscreen) {
        fl |= SDL_WINDOW_FULLSCREEN;            /* no display mode set: borderless over the desktop */
        sdlp_desktop_size(&w, &h);
    } else {
        fl |= SDL_WINDOW_RESIZABLE;
#ifdef NFS4_HEADLESS
        if (sdlp_hl_visible())
#endif
        if (w <= 0 || h <= 0 || cfg_int("WindowWidth", 0) > 0)
            window_default_size(&w, &h);
    }
    g_win = SDL_CreateWindow(title != NULL ? title : "nfs4", w, h, fl);
    if (g_win == NULL) {
        lg("SDL_CreateWindow(%dx%d, flags %#llx): %s", w, h, (unsigned long long)fl, SDL_GetError());
        return NULL;
    }
    g_fullscreen = fullscreen;
    g_quit = 0;
    g_qh = g_qn = 0;
    SDL_StartTextInput(g_win);
#ifdef SDL_PLATFORM_WINDOWS
    native = SDL_GetPointerProperty(SDL_GetWindowProperties(g_win), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#else
    native = (void *)(size_t)SDL_GetWindowID(g_win);
#endif
    lg("window %dx%d %s, native %p", w, h, fullscreen ? "fullscreen" : "windowed", native);
#ifndef _WIN32
    sdlw_beat_open();                           /* spec R10b T01: the heartbeat of the hang watch, with the window */
#endif
    return native;
}

void *sdlp_sdl_window(void)
{
    return g_win;
}

void sdlp_window_destroy(void)
{
    if (g_win != NULL) {
        SDL_StopTextInput(g_win);
        SDL_DestroyWindow(g_win);
        g_win = NULL;
        lg("window destroyed");
#ifndef _WIN32
        sdlw_beat_close();                      /* spec R10b T02: no window thread, no heartbeat (as IsHungAppWindow) */
#endif
    }
}

void sdlp_window_rect(int *x, int *y, int *w, int *h)
{
    int a = 0, b = 0, c = 0, d = 0;

    if (g_win != NULL) {
        SDL_GetWindowPosition(g_win, &a, &b);
        SDL_GetWindowSize(g_win, &c, &d);
    }
    if (x) *x = a;
    if (y) *y = b;
    if (w) *w = c;
    if (h) *h = d;
}

void sdlp_window_set_rect(int x, int y, int w, int h)
{
    if (g_win == NULL || g_fullscreen)
        return;
    SDL_SetWindowSize(g_win, w, h);
    SDL_SetWindowPosition(g_win, x, y);
}

void sdlp_window_raise(void)
{
#ifdef NFS4_HEADLESS
    if (!sdlp_hl_visible())
        return;                         /* headless: the window stays hidden */
#endif
    if (g_win != NULL)
        SDL_RaiseWindow(g_win);
}

void sdlp_window_minimize(void)
{
#ifdef NFS4_HEADLESS
    if (!sdlp_hl_visible())
        return;
#endif
    if (g_win != NULL)
        SDL_MinimizeWindow(g_win);
}

int sdlp_window_minimized(void)
{
    return g_win != NULL && (SDL_GetWindowFlags(g_win) & SDL_WINDOW_MINIMIZED) != 0;
}

void sdlp_window_show(int show)
{
#ifdef NFS4_HEADLESS
    if (!sdlp_hl_visible())
        return;                         /* headless: the window stays hidden */
#endif
    if (g_win == NULL)
        return;
    if (show)
        SDL_ShowWindow(g_win);
    else
        SDL_HideWindow(g_win);
}

void sdlp_desktop_size(int *w, int *h)
{
    SDL_DisplayID d = g_win != NULL ? SDL_GetDisplayForWindow(g_win) : SDL_GetPrimaryDisplay();
    const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(d);

    if (m != NULL) {
        *w = m->w;
        *h = m->h;
    } else {
        *w = 640;
        *h = 480;
    }
}

static void toggle_fullscreen(void)
{
    int w, h;

    g_fullscreen = !g_fullscreen;
    if (g_fullscreen) {
        SDL_SetWindowFullscreen(g_win, true);
    } else {
        SDL_SetWindowFullscreen(g_win, false);
        SDL_SetWindowResizable(g_win, true);
        window_default_size(&w, &h);
        SDL_SetWindowSize(g_win, w, h);
        SDL_SetWindowPosition(g_win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    lg("Alt+Enter: %s", g_fullscreen ? "fullscreen" : "windowed");
}

/* the lparam of WM_KEYDOWN/WM_KEYUP */
static unsigned int key_lparam(int scan, int ext, int alt, int prev, int up)
{
    return 1u | (unsigned)(scan & 0xff) << 16 | (unsigned)ext << 24 | (unsigned)alt << 29 | (unsigned)prev << 30 |
           (unsigned)up << 31;
}

static void on_key(const SDL_KeyboardEvent *k)
{
    const KeyMap *m = key_find(k->scancode);
    int alt = (k->mod & SDL_KMOD_ALT) != 0;
    int vk, ch = 0;
#ifndef _WIN32
    static int keylog = -1;

    if (keylog < 0)
        keylog = cfg_int("KeyLog", 0);
    if (keylog)                                 /* spec R10b T02: what the window system delivers */
        lg("key %s: scancode %d (%s), key %#x, raw %u, mod %#x%s", k->down ? "down" : "up", (int)k->scancode,
           SDL_GetScancodeName(k->scancode), (unsigned)k->key, (unsigned)k->raw, (unsigned)k->mod,
           k->repeat ? ", repeat" : "");
#endif

    if (m == NULL)
        return;
    if (k->down && alt && (k->scancode == SDL_SCANCODE_RETURN || k->scancode == SDL_SCANCODE_KP_ENTER)) {
        if (!k->repeat)
            toggle_fullscreen();
        return;
    }
    /* Alt+T: the game's own textures or those of the packs; Alt+R: the packs read again (spec A15). As above, the release
       goes to the game: the key may have been down before Alt */
    if (k->down && alt && (k->scancode == SDL_SCANCODE_T || k->scancode == SDL_SCANCODE_R)) {
        if (!k->repeat) {
            if (k->scancode == SDL_SCANCODE_T)
                sdlv_tex_compare();
            else
                sdlv_tex_reload();
        }
        return;
    }
    /* Pause/Break: the AI driver on or off in the race (spec A02 D5; every F key has a fixed use in the game, and the
       game neither binds nor tests Pause); it never reaches the game */
    if (k->scancode == SDL_SCANCODE_PAUSE
#ifndef _WIN32
        /* spec R10b T02: the WSLg (its RDP) gives Pause/Break as Left Ctrl + Num Lock, the old make code E1 1D 45 of
           the key; Windows makes VK_PAUSE of it itself (the Ctrl before it still reaches the game) */
        || (k->scancode == SDL_SCANCODE_NUMLOCKCLEAR && (k->mod & SDL_KMOD_CTRL) != 0)
#endif
        ) {
        if (k->down && !k->repeat)
            autodrive_toggle();
        return;
    }
    vk = m->vk;
    if (m->vk_nav != 0 && (k->mod & SDL_KMOD_NUM) == 0)
        vk = m->vk_nav;
    if (k->down) {
        /* WM_SYSKEYDOWN with Alt (or for F10), as Windows */
        q_put(alt || vk == 0x79 ? 0x104 : 0x100, vk, key_lparam(m->scan, m->ext, alt, k->repeat, 0), 0);
        g_last_scan = m->scan;
        g_last_ext = m->ext;
        /* the characters of the control keys, which SDL's text input does not give */
        if (!alt && (k->mod & SDL_KMOD_CTRL) == 0) {
            if (vk == 0x0d) ch = 0x0d;
            else if (vk == 0x1b) ch = 0x1b;
            else if (vk == 0x08) ch = 0x08;
            else if (vk == 0x09) ch = 0x09;
        }
        if (ch != 0)
            q_put(0x102, ch, key_lparam(m->scan, m->ext, 0, k->repeat, 0), 1);
    } else {
        q_put(alt || vk == 0x79 ? 0x105 : 0x101, vk, key_lparam(m->scan, m->ext, alt, 1, 1), 0);
    }
}

/* text from SDL (UTF-8): WM_CHAR per character of the game's code page (Latin-1 part only) */
static void on_text(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    unsigned int c;

    while (*p != 0) {
        if (*p < 0x80) {
            c = *p++;
        } else if ((*p & 0xe0) == 0xc0 && (p[1] & 0xc0) == 0x80) {
            c = (unsigned)(p[0] & 0x1f) << 6 | (p[1] & 0x3f);
            p += 2;
        } else {
            p++;                                /* longer sequences: outside Latin-1, skipped */
            while ((*p & 0xc0) == 0x80)
                p++;
            continue;
        }
        if (c >= 0x20 && c < 0x100 && c != 0x7f)
            q_put(0x102, c, key_lparam(g_last_scan, g_last_ext, 0, 0, 0), 1);
    }
}

/* ---- the game's mouse (seg060; docs/platform/mouse-keyboard.md) ----
   Fed by the events on the window thread, read by the game on its threads: under a spinlock. The position is kept
   in window pixels and turned into the game's coordinates when the game reads it, with the size of its mode. */

static SDL_SpinLock g_mspin;
static float g_mpx, g_mpy;                      /* the system cursor, window pixels */
static int g_mset, g_msx, g_msy;                /* sdlp_mouse_set_pos: this position until the mouse moves */
static int g_mwheel;
static unsigned char g_mtrans[32];
static int g_mtn;

/* the picture in the window, in pixels: the mode's w x h fitted into the window (as the sdl3 driver draws it) */
static void mouse_view(int w, int h, int *v)
{
    int cw = 0, ch = 0;

    SDL_GetWindowSizeInPixels(g_win, &cw, &ch);
    if (cw <= 0 || ch <= 0) {
        cw = w;
        ch = h;
    }
    if ((long long)cw * h > (long long)ch * w) {
        v[3] = ch;
        v[2] = (int)((long long)ch * w / h);
    } else {
        v[2] = cw;
        v[3] = (int)((long long)cw * h / w);
    }
    v[0] = (cw - v[2]) / 2;
    v[1] = (ch - v[3]) / 2;
}

static void mouse_motion(const SDL_MouseMotionEvent *m)
{
    float d = g_win != NULL ? SDL_GetWindowPixelDensity(g_win) : 1;

    if (d <= 0)
        d = 1;
    SDL_LockSpinlock(&g_mspin);
    g_mpx = m->x * d;
    g_mpy = m->y * d;
    g_mset = 0;
    SDL_UnlockSpinlock(&g_mspin);
}

static void mouse_button(const SDL_MouseButtonEvent *b)
{
    int n = b->button == SDL_BUTTON_LEFT ? 0 : b->button == SDL_BUTTON_RIGHT ? 1 :
            b->button == SDL_BUTTON_MIDDLE ? 2 : b->button == SDL_BUTTON_X1 ? 3 : -1;

    if (n < 0)
        return;
    SDL_LockSpinlock(&g_mspin);
    if (g_mtn == 32) {                          /* full: the oldest change goes, as in a DirectInput overflow */
        memmove(g_mtrans, g_mtrans + 1, 31);
        g_mtn--;
    }
    g_mtrans[g_mtn++] = (unsigned char)(n | (b->down ? 0x80 : 0));
    SDL_UnlockSpinlock(&g_mspin);
}

static void mouse_wheel(const SDL_MouseWheelEvent *w)
{
    int y = (int)(w->y * 120);

    if (w->direction == SDL_MOUSEWHEEL_FLIPPED)
        y = -y;
    SDL_LockSpinlock(&g_mspin);
    g_mwheel += y;
    SDL_UnlockSpinlock(&g_mspin);
}

void sdlp_mouse_set_pos(int x, int y, int mode_w, int mode_h)
{
    int v[4];
    float d;

    SDL_LockSpinlock(&g_mspin);
    g_mset = 1;
    g_msx = x;
    g_msy = y;
    SDL_UnlockSpinlock(&g_mspin);
    /* the system cursor follows, but only into a focused window (never steal the mouse) */
    if (g_win == NULL || mode_w <= 0 || mode_h <= 0 || (SDL_GetWindowFlags(g_win) & SDL_WINDOW_INPUT_FOCUS) == 0)
        return;
    mouse_view(mode_w, mode_h, v);
    d = SDL_GetWindowPixelDensity(g_win);
    if (d <= 0)
        d = 1;
    SDL_WarpMouseInWindow(g_win, (v[0] + (x + 0.5f) * v[2] / mode_w) / d, (v[1] + (y + 0.5f) * v[3] / mode_h) / d);
}

int sdlp_mouse_poll(int mode_w, int mode_h, int *x, int *y, int *wheel, unsigned char *trans, int max)
{
    int v[4], n, gx = 0, gy = 0;

    if (g_win != NULL && mode_w > 0 && mode_h > 0)
        mouse_view(mode_w, mode_h, v);
    SDL_LockSpinlock(&g_mspin);
    if (g_mset) {
        gx = g_msx;
        gy = g_msy;
    } else if (g_win != NULL && mode_w > 0 && mode_h > 0 && v[2] > 0 && v[3] > 0) {
        gx = (int)((g_mpx - v[0]) * mode_w / v[2]);
        gy = (int)((g_mpy - v[1]) * mode_h / v[3]);
    }
    if (x != NULL)
        *x = gx;
    if (y != NULL)
        *y = gy;
    if (wheel != NULL)
        *wheel = g_mwheel;
    g_mwheel = 0;
    n = g_mtn < max ? g_mtn : max;
    if (trans != NULL)
        memcpy(trans, g_mtrans, n);
    memmove(g_mtrans, g_mtrans + n, g_mtn - n);
    g_mtn -= n;
    SDL_UnlockSpinlock(&g_mspin);
    return n;
}

static void on_event(const SDL_Event *e)
{
    if (e->type == g_ev_post) {
#ifdef NFS4_HEADLESS
        /* windowID: the "translated" flag of sdlp_hl_post (0 from sdlp_post_message) */
        q_put((unsigned)e->user.code, (unsigned)(size_t)e->user.data1, (unsigned)(size_t)e->user.data2,
              (unsigned)e->user.windowID);
#else
        q_put((unsigned)e->user.code, (unsigned)(size_t)e->user.data1, (unsigned)(size_t)e->user.data2, 0);
#endif
        return;
    }
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        on_key(&e->key);
        break;
    case SDL_EVENT_TEXT_INPUT:
        on_text(e->text.text);
        break;
    /* the mouse goes to the game's DirectInput reading (seg060), not as messages: under the exclusive DirectInput
       mouse of the original the window got no mouse messages (and WM_MOUSEMOVE would make the game warp the
       cursor into its 640x480 limits, plat_mouse_set_position) */
    case SDL_EVENT_MOUSE_MOTION:
        mouse_motion(&e->motion);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        mouse_button(&e->button);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        mouse_wheel(&e->wheel);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        SDL_HideCursor();                       /* the game draws its own cursor (hidden only over the window) */
        ffb_focus(1);
        q_put(0x1c, 1, 0, 0);                   /* WM_ACTIVATEAPP */
        q_put(0x06, 1, 0, 0);                   /* WM_ACTIVATE, WA_ACTIVE */
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        ffb_focus(0);                           /* no rumble behind other windows */
        q_put(0x06, 0, 0, 0);
        q_put(0x1c, 0, 0, 0);
        break;
    case SDL_EVENT_WINDOW_MOVED:
        q_put(0x03, 0, 0, 0);                   /* WM_MOVE */
        break;
    case SDL_EVENT_WINDOW_RESIZED:
        q_put(0x05, 0, (unsigned)(e->window.data2 & 0xffff) << 16 | (unsigned)(e->window.data1 & 0xffff), 0);
        break;
    case SDL_EVENT_WINDOW_EXPOSED:
        q_put(0x0f, 0, 0, 0);                   /* WM_PAINT */
        break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        q_put(0x10, 0, 0, 0);                   /* WM_CLOSE */
        break;
    default:
        break;
    }
}

#ifndef _WIN32
/* spec R10b T01: NFS4SDL_TESTHANG=<s> makes the window thread spin without handling events <s> seconds after its
   first message (the test of the heartbeat of tools/debug/hang_watch.py); outside Windows only */
static void test_hang(void)
{
    static Uint64 at;
    static int on = -1;

    if (on < 0) {
        const char *v = SDL_getenv("NFS4SDL_TESTHANG");

        on = v != NULL && atoi(v) > 0;
        if (on)
            at = SDL_GetTicks() + (Uint64)atoi(v) * 1000;
    }
    if (on && SDL_GetTicks() >= at) {
        volatile unsigned int spin = 0;

        lg("NFS4SDL_TESTHANG: the window thread stops handling events");
        for (;;)
            spin++;
    }
}
#endif

int sdlp_get_message(unsigned int *m)
{
    SDL_Event e;

    for (;;) {
#ifndef _WIN32
        sdlw_beat();
        test_hang();
#endif
        if (g_quit) {
            g_quit = 0;
            m[0] = 0x12;                        /* WM_QUIT */
            m[1] = m[2] = m[3] = 0;
            return 0;
        }
        if (g_qn > 0) {
            memcpy(m, g_q[g_qh], sizeof(g_q[0]));
            g_qh = (g_qh + 1) % 64;
            g_qn--;
#ifdef NFS4_HEADLESS
            if (g_hl_msg_hook != NULL && !g_hl_msg_hook(m))
                continue;                       /* taken by the record or watch mode */
#endif
            return 1;
        }
#ifdef _WIN32
        if (SDL_WaitEvent(&e))
            on_event(&e);
#else
        if (SDL_WaitEventTimeout(&e, 500))      /* spec R10b T01: the heartbeat goes on with no events */
            on_event(&e);
#endif
    }
}

int sdlp_post_message(unsigned int msg, unsigned int wparam, int lparam)
{
    SDL_Event e;

    if (!sdl_up || g_ev_post == 0)
        return 0;
    SDL_zero(e);
    e.type = g_ev_post;
    e.user.code = (Sint32)msg;
    e.user.data1 = (void *)(size_t)wparam;
    e.user.data2 = (void *)(size_t)(unsigned)lparam;
    return SDL_PushEvent(&e) ? 1 : 0;
}

#ifdef NFS4_HEADLESS
/* a message for the game's loop with its "translated" flag (m[3]: a WM_CHAR made from a key, which the game drops
   in its raw keyboard mode); the keys of the scripts outside the deterministic clock (spec R07 T03) */
int sdlp_hl_post(unsigned int msg, unsigned int wparam, unsigned int lparam, int translated)
{
    SDL_Event e;

    if (!sdl_up || g_ev_post == 0)
        return 0;
    SDL_zero(e);
    e.type = g_ev_post;
    e.user.windowID = (SDL_WindowID)translated;
    e.user.code = (Sint32)msg;
    e.user.data1 = (void *)(size_t)wparam;
    e.user.data2 = (void *)(size_t)lparam;
    return SDL_PushEvent(&e) ? 1 : 0;
}

void sdlp_hl_set_msg_hook(int (*hook)(const unsigned int *m))
{
    g_hl_msg_hook = hook;
}
#endif

void sdlp_post_quit(void)
{
    g_quit = 1;
}

/* ---- mouse cursor ---- */

void sdlp_show_cursor(int show)
{
    if (!sdl_up)
        return;
    if (show)
        SDL_ShowCursor();
    else
        SDL_HideCursor();
}

/* ---- controllers (seg060's DirectInput joysticks; docs/platform/controllers.md) ----
   Opened once, when the game enumerates; each gives the DIJOYSTATE of DirectInput. Gamepads in the layout that
   DirectInput gives the Xbox controller; other devices with their axes, buttons and hats in SDL's order. */

typedef struct {
    SDL_Gamepad *pad;                       /* a gamepad, or */
    SDL_Joystick *joy;                      /* another device */
    int dz[8], sat[8];                      /* DIPROP_DEADZONE / DIPROP_SATURATION, 0..10000 */
} Joy;

static Joy g_joy[16];
static int g_njoy;

int sdlp_joy_open_all(void)
{
    SDL_JoystickID *ids;
    int i, n = 0;

#ifdef NFS4_HEADLESS
    if (!sdlp_hl_devices()) {
        lg("headless: no controllers");
        return 0;                       /* a controller plugged in must not reach the tests */
    }
#endif
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        lg("SDL_Init(GAMEPAD): %s", SDL_GetError());
        return 0;
    }
    ids = SDL_GetJoysticks(&n);
    for (i = 0; ids != NULL && i < n && g_njoy < 16; i++) {
        Joy *j = &g_joy[g_njoy];
        int a;

        if (SDL_IsGamepad(ids[i]))
            j->pad = SDL_OpenGamepad(ids[i]);
        else
            j->joy = SDL_OpenJoystick(ids[i]);
        if (j->pad == NULL && j->joy == NULL)
            continue;
        for (a = 0; a < 8; a++) {
            j->dz[a] = 0;
            j->sat[a] = 10000;
        }
        g_njoy++;
        lg("controller %d: '%s', %s", g_njoy - 1, sdlp_joy_name(g_njoy - 1), j->pad != NULL ? "gamepad" : "joystick");
    }
    SDL_free(ids);
    return g_njoy;
}

void sdlp_joy_close_all(void)
{
    int i;

    for (i = 0; i < g_njoy; i++) {
        if (g_joy[i].pad != NULL) {
            SDL_RumbleGamepad(g_joy[i].pad, 0, 0, 0);
            SDL_CloseGamepad(g_joy[i].pad);
        }
        if (g_joy[i].joy != NULL)
            SDL_CloseJoystick(g_joy[i].joy);
        g_joy[i].pad = NULL;
        g_joy[i].joy = NULL;
    }
    g_njoy = 0;
}

static SDL_Joystick *joy_of(int dev)
{
    if (dev < 0 || dev >= g_njoy)
        return NULL;
    return g_joy[dev].pad != NULL ? SDL_GetGamepadJoystick(g_joy[dev].pad) : g_joy[dev].joy;
}

const char *sdlp_joy_name(int dev)
{
    const char *s = NULL;

    if (dev >= 0 && dev < g_njoy)
        s = g_joy[dev].pad != NULL ? SDL_GetGamepadName(g_joy[dev].pad) : SDL_GetJoystickName(g_joy[dev].joy);
    return s != NULL ? s : "";
}

int sdlp_joy_kind(int dev)
{
    SDL_Joystick *j = joy_of(dev);

    if (j == NULL)
        return 0;
    if (g_joy[dev].pad != NULL)
        return 4;                           /* DIDEVTYPEJOYSTICK_GAMEPAD */
    if (SDL_GetJoystickType(j) == SDL_JOYSTICK_TYPE_WHEEL)
        return 6;                           /* DIDEVTYPEJOYSTICK_WHEEL */
    return 2;                               /* DIDEVTYPEJOYSTICK_TRADITIONAL */
}

static int mini(int a, int b)
{
    return a < b ? a : b;
}

void sdlp_joy_caps(int dev, unsigned int *buttons, unsigned int *povs, unsigned int *axes)
{
    SDL_Joystick *j = joy_of(dev);

    *buttons = *povs = *axes = 0;
    if (j == NULL)
        return;
    if (g_joy[dev].pad != NULL) {
        *buttons = 0x3ff;                   /* A B X Y LB RB Back Start L3 R3 */
        *povs = 1;                          /* the d-pad */
        *axes = 0x1f;                       /* X Y Z Rx Ry */
        return;
    }
    *buttons = (unsigned int)(((Uint64)1 << mini(SDL_GetNumJoystickButtons(j), 32)) - 1);
    *povs = (1u << mini(SDL_GetNumJoystickHats(j), 4)) - 1;
    *axes = (1u << mini(SDL_GetNumJoystickAxes(j), 8)) - 1;
}

int sdlp_joy_prop(int dev, int axis, int saturation, int *value, int set)
{
    int a, *p;

    if (dev < 0 || dev >= g_njoy || axis < 0 || axis > 8)
        return -1;
    for (a = 0; a < 8; a++) {
        if (axis != 8 && a != axis)         /* axis 8: the whole device (DIPH_DEVICE) */
            continue;
        p = saturation ? &g_joy[dev].sat[a] : &g_joy[dev].dz[a];
        if (set)
            *p = *value;
        else {
            *value = *p;
            break;
        }
    }
    return 0;
}

/* SDL axis value (-32768..32767) -> DirectInput 0..65535, with the deadzone and the saturation around the center */
static unsigned int axis_di(int v, int dz, int sat)
{
    float x = (v + 0.5f) / 32767.5f, a = x < 0 ? -x : x;

    if (a <= dz / 10000.0f)
        a = 0;
    else if (sat <= dz || a >= sat / 10000.0f)
        a = 1;
    else
        a = (a - dz / 10000.0f) / ((sat - dz) / 10000.0f);
    x = x < 0 ? -a : a;
    return (unsigned int)(int)(32767.5f + x * 32767.5f);
}

static unsigned int hat_di(Uint8 h)
{
    static const unsigned int ang[16] = {
        /* 0 centered */ 0xffffffffu, /* 1 up */ 0, /* 2 right */ 9000, /* 3 right-up */ 4500,
        /* 4 down */ 18000, /* 5 */ 0xffffffffu, /* 6 right-down */ 13500, /* 7 */ 0xffffffffu,
        /* 8 left */ 27000, /* 9 left-up */ 31500, /* 10 */ 0xffffffffu, /* 11 */ 0xffffffffu,
        /* 12 left-down */ 22500, /* 13 */ 0xffffffffu, /* 14 */ 0xffffffffu, /* 15 */ 0xffffffffu};

    return ang[h & 15];
}

int sdlp_joy_state(int dev, unsigned int *st)
{
    SDL_Joystick *j = joy_of(dev);
    unsigned char *btn = (unsigned char *)(st + 12);
    Joy *d;
    int i, n, raw[8];

    if (j == NULL || !SDL_JoystickConnected(j))
        return 0;
    d = &g_joy[dev];
    SDL_UpdateJoysticks();
    memset(st, 0, 0x50);
    for (i = 0; i < 4; i++)
        st[8 + i] = 0xffffffffu;            /* POVs released */
    if (d->pad != NULL) {
        static const SDL_GamepadButton b[10] = {
            SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
            SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_BACK,
            SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK};
        int lt, rt, z;
        Uint8 h = 0;

        raw[0] = SDL_GetGamepadAxis(d->pad, SDL_GAMEPAD_AXIS_LEFTX);
        raw[1] = SDL_GetGamepadAxis(d->pad, SDL_GAMEPAD_AXIS_LEFTY);
        lt = SDL_GetGamepadAxis(d->pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        rt = SDL_GetGamepadAxis(d->pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        z = lt - rt;                        /* one axis, as DirectInput: the left trigger up, the right down */
        raw[2] = z < -32768 ? -32768 : z > 32767 ? 32767 : z;
        raw[3] = SDL_GetGamepadAxis(d->pad, SDL_GAMEPAD_AXIS_RIGHTX);
        raw[4] = SDL_GetGamepadAxis(d->pad, SDL_GAMEPAD_AXIS_RIGHTY);
        for (i = 0; i < 5; i++)
            st[i] = axis_di(raw[i], d->dz[i], d->sat[i]);
        for (i = 0; i < 10; i++)
            btn[i] = SDL_GetGamepadButton(d->pad, b[i]) ? 0x80 : 0;
        if (SDL_GetGamepadButton(d->pad, SDL_GAMEPAD_BUTTON_DPAD_UP)) h |= SDL_HAT_UP;
        if (SDL_GetGamepadButton(d->pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) h |= SDL_HAT_RIGHT;
        if (SDL_GetGamepadButton(d->pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) h |= SDL_HAT_DOWN;
        if (SDL_GetGamepadButton(d->pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) h |= SDL_HAT_LEFT;
        st[8] = hat_di(h);
        ffb_update(dev);                    /* effects that ran their duration, the renewal of a long rumble */
        return 1;
    }
    n = mini(SDL_GetNumJoystickAxes(j), 8);
    for (i = 0; i < n; i++)
        st[i] = axis_di(SDL_GetJoystickAxis(j, i), d->dz[i], d->sat[i]);
    n = mini(SDL_GetNumJoystickButtons(j), 32);
    for (i = 0; i < n; i++)
        btn[i] = SDL_GetJoystickButton(j, i) ? 0x80 : 0;
    n = mini(SDL_GetNumJoystickHats(j), 4);
    for (i = 0; i < n; i++)
        st[8 + i] = hat_di(SDL_GetJoystickHat(j, i));
    return 1;
}

/* ---- force feedback as gamepad rumble (spec R05 T04; docs/platform/rumble.md) ----
   The game's DirectInput effects (seg060, seg102) are kept here by slot and mixed into the two motors of the
   gamepad: the kick (constant force) on both, the road (square wave) between them by its period, the engine (sine)
   on the high one; the spring of the wheels is ignored. SDL_RumbleGamepad runs for 250 ms and is renewed while
   something plays, so the pad stops by itself if the game stops updating. All from the game thread, but the focus
   (window thread) and the exit: plain ints, a stale value lasts one update. */

typedef struct {
    int dev;                                /* -1: no effect in the slot */
    int type;                               /* seg060 type index: 0 constant, 3 square, 4 sine, 8/9 spring... */
    int on;
    Uint64 t0;                              /* SDL_GetTicks of the start */
    unsigned int dur_ms;                    /* 0xffffffff: infinite */
    int gain;                               /* 0..10000 */
    int mag;                                /* 0..10000 */
    int period;                             /* microseconds (periodic effects) */
} Ffb;

static Ffb g_ffb[30];
static int g_ffb_init;
static int g_ffb_cfg = -1, g_ffb_cfg_gain = 100, g_ffb_log;
static int g_ffb_dgain[16];                 /* DIPROP_FFGAIN of each device, 0..10000 */
static int g_ffb_paused[16], g_ffb_off[16]; /* DISFFC_PAUSE / DISFFC_SETACTUATORSOFF */
static Uint16 g_ffb_lo[16], g_ffb_hi[16];   /* what the motors got last */
static Uint64 g_ffb_sent[16];               /* SDL_GetTicks of the last SDL_RumbleGamepad */
static volatile int g_ffb_focus = 1;

static void ffb_setup(void)
{
    int i;

    if (g_ffb_init)
        return;
    g_ffb_init = 1;
    g_ffb_cfg = cfg_int("Rumble", 1);
    g_ffb_cfg_gain = cfg_int("RumbleGain", 100);
    if (g_ffb_cfg_gain < 0)
        g_ffb_cfg_gain = 0;
    g_ffb_log = cfg_int("RumbleLog", 0);
    for (i = 0; i < 30; i++)
        g_ffb[i].dev = -1;
    for (i = 0; i < 16; i++)
        g_ffb_dgain[i] = 10000;
}

int sdlp_ffb_capable(int dev)
{
    int ok;

    ffb_setup();
    if (dev < 0 || dev >= g_njoy || g_joy[dev].pad == NULL)
        return 0;
    ok = SDL_GetBooleanProperty(SDL_GetGamepadProperties(g_joy[dev].pad), SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false);
    lg("controller %d: rumble %s%s", dev, ok ? "yes" : "no", ok && g_ffb_cfg == 0 ? " (off: [SDL] Rumble=0)" : "");
    return ok && g_ffb_cfg != 0;
}

static void ffb_send(int dev, Uint16 lo, Uint16 hi)
{
    Uint64 now = SDL_GetTicks();

    if (lo == g_ffb_lo[dev] && hi == g_ffb_hi[dev] && ((lo == 0 && hi == 0) || now - g_ffb_sent[dev] < 100))
        return;
    SDL_RumbleGamepad(g_joy[dev].pad, lo, hi, 250);
    if (g_ffb_log && (lo != g_ffb_lo[dev] || hi != g_ffb_hi[dev]))
        lg("rumble %d: %u %u", dev, (unsigned)lo, (unsigned)hi);
    g_ffb_lo[dev] = lo;
    g_ffb_hi[dev] = hi;
    g_ffb_sent[dev] = now;
}

/* the mix of the playing effects of dev (docs/platform/rumble.md, "Mix") */
static void ffb_update(int dev)
{
    Uint64 now = SDL_GetTicks();
    float lo = 0, hi = 0, k, m, g;
    int i;
    Ffb *e;

    if (dev < 0 || dev >= g_njoy || g_joy[dev].pad == NULL)
        return;
    ffb_setup();
    if (!g_ffb_paused[dev] && !g_ffb_off[dev] && g_ffb_focus) {
        for (i = 0; i < 30; i++) {
            e = &g_ffb[i];
            if (e->dev != dev || !e->on)
                continue;
            if (e->dur_ms != 0xffffffffu && now - e->t0 >= e->dur_ms) {
                e->on = 0;                  /* ran its duration */
                continue;
            }
            k = e->gain / 10000.0f * g_ffb_dgain[dev] / 10000.0f * g_ffb_cfg_gain / 100.0f;
            m = e->mag * k;
            if (e->type == 0) {             /* constant: the kicks */
                lo += m;
                hi += m / 2;
            } else if (e->type >= 3 && e->type <= 7 && e->type != 4) {      /* square (and other waves): road */
                g = (e->period - 50000) / 100000.0f;
                g = g < 0 ? 0 : g > 1 ? 1 : g;
                lo += m * g;
                hi += m * (1 - g);
            } else if (e->type == 4) {      /* sine: engine */
                hi += m / 2;
            }
        }
    }
    lo = lo * 65535.0f / 10000.0f;
    hi = hi * 65535.0f / 10000.0f;
    ffb_send(dev, (Uint16)(lo > 65535 ? 65535 : lo), (Uint16)(hi > 65535 ? 65535 : hi));
}

void sdlp_ffb_command(int dev, int cmd)
{
    int i;

    if (dev < 0 || dev >= 16)
        return;
    if (g_ffb_log)
        lg("rumble %d: command %x", dev, cmd);
    if (cmd == 1 || cmd == 2) {             /* reset, stop all */
        for (i = 0; i < 30; i++)
            if (g_ffb[i].dev == dev)
                g_ffb[i].on = 0;
        if (cmd == 1)
            g_ffb_paused[dev] = g_ffb_off[dev] = 0;
    } else if (cmd == 4 || cmd == 8) {
        g_ffb_paused[dev] = cmd == 4;
    } else if (cmd == 0x10 || cmd == 0x20) {
        g_ffb_off[dev] = cmd == 0x20;
    }
    ffb_update(dev);
}

void sdlp_ffb_gain(int dev, int gain)
{
    if (dev < 0 || dev >= 16)
        return;
    g_ffb_dgain[dev] = gain < 0 ? 0 : gain > 10000 ? 10000 : gain;
    if (g_ffb_log)
        lg("rumble %d: gain %d", dev, g_ffb_dgain[dev]);
    ffb_update(dev);
}

/* DIEFFECT: +8 dwDuration (us, 0xffffffff infinite), +0x10 dwGain, +0x30 lpvTypeSpecificParams (constant: lMagnitude;
   periodic: dwMagnitude, lOffset, dwPhase, dwPeriod) */
void *nfs4_data_pslot(void *p);             /* src/data/nfs4_data_ptr.c: the DIEFFECT lies in the data block (seg060
                                               g_effect_table), so its pointer is in the mirror (R09b, D31) */
#define FFB_PSLOT(p) nfs4_data_pslot((void *)(p))

static void ffb_read(Ffb *e, const void *dieffect)
{
    const unsigned char *p = (const unsigned char *)dieffect;
    unsigned int dur = *(const unsigned int *)(p + 8);
    const int *tp = *(const int *const *)FFB_PSLOT(p + 0x30);

    e->dur_ms = dur == 0xffffffffu ? 0xffffffffu : dur / 1000;
    e->gain = *(const int *)(p + 0x10);
    if (tp != NULL && (e->type == 0 || (e->type >= 3 && e->type <= 7))) {
        e->mag = tp[0] < 0 ? -tp[0] : tp[0];
        if (e->mag > 10000)
            e->mag = 10000;
        e->period = e->type != 0 ? tp[3] : 0;
    } else {
        e->mag = 0;                         /* conditions (spring, damper...): not on a gamepad */
    }
}

void sdlp_ffb_create(int dev, int eff, int type, const void *dieffect)
{
    Ffb *e;

    if (eff < 0 || eff >= 30)
        return;
    e = &g_ffb[eff];
    e->dev = dev;
    e->type = type;
    e->on = 0;
    ffb_read(e, dieffect);
    if (g_ffb_log)
        lg("rumble %d: effect %d type %d dur %u gain %d mag %d period %d", dev, eff, type, e->dur_ms, e->gain, e->mag,
           e->period);
}

void sdlp_ffb_params(int eff, const void *dieffect)
{
    Ffb *e;

    if (eff < 0 || eff >= 30 || g_ffb[eff].dev < 0)
        return;
    e = &g_ffb[eff];
    ffb_read(e, dieffect);
    if (g_ffb_log)
        lg("rumble %d: effect %d params dur %u gain %d mag %d period %d", e->dev, eff, e->dur_ms, e->gain, e->mag,
           e->period);
    ffb_update(e->dev);
}

void sdlp_ffb_start(int eff)
{
    if (eff < 0 || eff >= 30 || g_ffb[eff].dev < 0)
        return;
    g_ffb[eff].on = 1;
    g_ffb[eff].t0 = SDL_GetTicks();
    if (g_ffb_log)
        lg("rumble %d: effect %d start", g_ffb[eff].dev, eff);
    ffb_update(g_ffb[eff].dev);
}

void sdlp_ffb_stop(int eff)
{
    if (eff < 0 || eff >= 30 || g_ffb[eff].dev < 0)
        return;
    g_ffb[eff].on = 0;
    if (g_ffb_log)
        lg("rumble %d: effect %d stop", g_ffb[eff].dev, eff);
    ffb_update(g_ffb[eff].dev);
}

/* the window lost or got the focus (window thread): silent while the game is not in front */
static void ffb_focus(int on)
{
    int i;

    g_ffb_focus = on;
    if (!on)
        for (i = 0; i < g_njoy; i++)
            if (g_joy[i].pad != NULL && (g_ffb_lo[i] != 0 || g_ffb_hi[i] != 0)) {
                SDL_RumbleGamepad(g_joy[i].pad, 0, 0, 0);
                g_ffb_lo[i] = g_ffb_hi[i] = 0;
            }
}

#ifdef NFS4_HEADLESS
/* the debugging session in the window (spec A14) stops and goes on: no rumble while it is stopped */
void sdlp_ffb_hold(int on)
{
    ffb_focus(!on && g_win != NULL && (SDL_GetWindowFlags(g_win) & SDL_WINDOW_INPUT_FOCUS) != 0);
}
#endif

/* ---- clock (docs/platform/timer.md; spec R03 T05) ----
   The game's 128 Hz tick (seg216) comes from an SDL timer on an absolute schedule, GetTickCount from SDL_GetTicks
   (sdlp_ticks_ms), the wall clock of the sky from SDL's (sdlp_local_time). The original re-armed a one-shot
   timeSetEvent with a delay measured by GetTickCount, which moves in 15-16 ms steps: the ticks kept 128 a second on
   average but came 1 to 15 ms apart. Since T05 there is no other clock (the [SDL] Clock=0 of the winmm timer is
   gone).
   Hooks: each of these goes through a pointer that the headless runtime replaces with its virtual clock
   (src/headless/headless_game.c hl_slot_addr, spec R03 D13). They are stdcall, shaped as the Win32 calls they replace,
   so the headless replacements work for both builds. */

static unsigned int __stdcall ticks_ms(void)
{
    return (unsigned int)SDL_GetTicks();
}

/* the random seed (seg103 through seg134): a clock that differs from one start to the next. SDL_GetTicks starts at
   0 with the game and would repeat; the performance counter counts from the system's start, as GetTickCount */
static unsigned int __stdcall seed_ms(void)
{
    Uint64 f = SDL_GetPerformanceFrequency() / 1000;

    return (unsigned int)(SDL_GetPerformanceCounter() / (f != 0 ? f : 1));
}

/* GetLocalTime: st is a SYSTEMTIME (year, month, day of week, day, hour, minute, second, milliseconds) */
static void __stdcall local_time(unsigned short *st)
{
    SDL_Time t;
    SDL_DateTime dt;

    memset(st, 0, 16);
    if (!SDL_GetCurrentTime(&t) || !SDL_TimeToDateTime(t, &dt, true))
        return;
    st[0] = (unsigned short)dt.year;
    st[1] = (unsigned short)dt.month;
    st[2] = (unsigned short)dt.day_of_week;
    st[3] = (unsigned short)dt.day;
    st[4] = (unsigned short)dt.hour;
    st[5] = (unsigned short)dt.minute;
    st[6] = (unsigned short)dt.second;
    st[7] = (unsigned short)(dt.nanosecond / 1000000);
}

static int __stdcall timer_start_sdl(int rate_hz, int (*fire)(void));
static void __stdcall timer_stop_sdl(int id);

unsigned int (__stdcall *sdlp_hook_ticks)(void) = ticks_ms;
unsigned int (__stdcall *sdlp_hook_seed)(void) = seed_ms;
void (__stdcall *sdlp_hook_local_time)(unsigned short *st) = local_time;
int (__stdcall *sdlp_hook_timer_start)(int rate_hz, int (*fire)(void)) = timer_start_sdl;
void (__stdcall *sdlp_hook_timer_stop)(int id) = timer_stop_sdl;

unsigned int sdlp_ticks_ms(void)
{
    return sdlp_hook_ticks();
}

unsigned int sdlp_seed_ms(void)
{
    return sdlp_hook_seed();
}

void sdlp_local_time(void *systemtime)
{
    sdlp_hook_local_time((unsigned short *)systemtime);
}

int sdlp_timer_start(int rate_hz, int (*fire)(void))
{
    return sdlp_hook_timer_start(rate_hz, fire);
}

void sdlp_timer_stop(int id)
{
    sdlp_hook_timer_stop(id);
}

/* tick probe ([SDL] TickLog=1) */
static int g_probe = -1;
static Uint64 g_pb_last, g_pb_t0, g_pb_jit, g_pb_min, g_pb_max;
static unsigned int g_pb_n, g_pb_hist[21];
static volatile Uint64 g_tm_late_sum, g_tm_late_max;   /* SDL timer: how late the callback ran (ns) */
static volatile unsigned int g_tm_fires, g_tm_resync;

static void probe_report(Uint64 now)
{
    char line[256];
    int i, o;
    double secs = (double)(now - g_pb_t0) / 1e9;
    unsigned int fires = g_tm_fires;

    o = snprintf(line, sizeof(line), "ticks: %u in %.2f s (%.2f/s), interval ms [", g_pb_n, secs, g_pb_n / secs);
    for (i = 0; i < 20 && o < (int)sizeof(line) - 24; i++)
        o += snprintf(line + o, sizeof(line) - o, "%d:%u ", i, g_pb_hist[i]);
    snprintf(line + o, sizeof(line) - o, "20+:%u]", g_pb_hist[20]);
    lg("%s min %.3f max %.3f mean dev %.3f", line, g_pb_min / 1e6, g_pb_max / 1e6,
       g_pb_n > 1 ? g_pb_jit / 1e6 / (g_pb_n - 1) : 0.0);
    if (fires != 0)
        lg("  sdl timer: %u fires, late mean %.3f max %.3f ms, %u resyncs", fires,
           g_tm_late_sum / 1e6 / fires, g_tm_late_max / 1e6, g_tm_resync);
    memset(g_pb_hist, 0, sizeof(g_pb_hist));
    g_pb_n = 0;
    g_pb_jit = 0;
    g_pb_min = ~(Uint64)0;
    g_pb_max = 0;
    g_pb_t0 = now;
    g_tm_late_sum = g_tm_late_max = 0;
    g_tm_fires = 0;
}

void sdlp_tick_probe(void)
{
    Uint64 now, d;

    if (g_probe < 0)
        g_probe = cfg_int("TickLog", 0) ? 1 : 0;
    if (!g_probe)
        return;
    now = SDL_GetTicksNS();
    if (g_pb_t0 == 0) {
        g_pb_t0 = g_pb_last = now;
        g_pb_min = ~(Uint64)0;
        return;
    }
    d = now - g_pb_last;
    g_pb_last = now;
    g_pb_hist[d >= 20000000 ? 20 : (int)(d / 1000000)]++;
    if (d < g_pb_min)
        g_pb_min = d;
    if (d > g_pb_max)
        g_pb_max = d;
    g_pb_jit += d > 7812500 ? d - 7812500 : 7812500 - d;
    g_pb_n++;
    if (now - g_pb_t0 >= 10000000000ULL)
        probe_report(now);
}

/* the timer: fire() every 1/rate s, due times on an absolute schedule (no drift); fire() returns 0 to stop.
   More than 1 s behind: start over from now (the original's resync). */
static int (*g_tm_fire)(void);
static Uint64 g_tm_due, g_tm_period;

static Uint64 SDLCALL tm_callback(void *user, SDL_TimerID id, Uint64 interval)
{
    static int prio_set;
    Uint64 now = SDL_GetTicksNS(), late;

    (void)user; (void)id; (void)interval;
    if (!prio_set) {
        /* SDL's timer thread at the priority of winmm's: with the game on one core ([NFS4] SingleProcAffinity=1)
           a normal one waits behind the game's threads, hundreds of ms late (spec R03 T05) */
        prio_set = 1;
        SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_TIME_CRITICAL);
    }
    late = now > g_tm_due ? now - g_tm_due : 0;
    g_tm_fires++;
    g_tm_late_sum += late;
    if (late > g_tm_late_max)
        g_tm_late_max = late;
    if (!g_tm_fire())
        return 0;
    g_tm_due += g_tm_period;
    if (now > g_tm_due + 1000000000ULL) {
        g_tm_due = now + g_tm_period;
        g_tm_resync++;
    }
    return g_tm_due > now ? g_tm_due - now : 1000000;     /* behind: catch up at 1 ms, as the original */
}

static int __stdcall timer_start_sdl(int rate_hz, int (*fire)(void))
{
    SDL_TimerID id;

    g_tm_fire = fire;
    g_tm_period = 1000000000ULL / (unsigned int)rate_hz;
    g_tm_due = SDL_GetTicksNS() + g_tm_period;
    id = SDL_AddTimerNS(g_tm_period, tm_callback, NULL);
    if (id == 0)
        lg("SDL_AddTimerNS: %s", SDL_GetError());
    else
        lg("timer: %d Hz, period %llu ns, id %u", rate_hz, (unsigned long long)g_tm_period, (unsigned)id);
    return (int)id;
}

static void __stdcall timer_stop_sdl(int id)
{
    SDL_RemoveTimer((SDL_TimerID)id);
    lg("timer: stopped (id %d)", id);
}
