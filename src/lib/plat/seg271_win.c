/* seg271: platform library: window class/window procedure, message handler table, keyboard queue and hook,
   window activation, locks, and the DirectDraw wrapper (display modes, surfaces, palette, blits). */
#include "nfs4.h"
#include <stdlib.h>
#include <string.h>
#include "sdl_plat.h"                     /* camada 2: the SDL3 platform layer (src/platform/sdl_plat.c) */

/* ---- Win32 imports, called through the game's import table (slots in .idata) ---- */
typedef int (__stdcall *iat0_fn)(void);
typedef int (__stdcall *iat1_fn)(int);
typedef int (__stdcall *iat2_fn)(int, int);
typedef int (__stdcall *iat3_fn)(int, int, int);
typedef int (__stdcall *iat4_fn)(int, int, int, int);
typedef int (__stdcall *iat7_fn)(int, int, int, int, int, int, int);
typedef int (__stdcall *iat12_fn)(int, int, int, int, int, int, int, int, int, int, int, int);

typedef void (*act_cb_fn)(int);
typedef int (*hook_cb_fn)(int, int);
typedef void (*void_cb_fn)(void);

/* ---- globals of the window module ---- */
#define g_main_ctx        (&g_com_obj)                                 /* default DirectDraw/window context */
#define G_HWND            (*(void **)&g_hwnd)        /* the HWND, a pointer in an int of the data block (slots.tsv) */

/* the context is a record of the data block (g_com_obj, the only one passed in): its pointer words by PSLOT_DATA */
#define CTX_HWND(c)       (*(void **)PSLOT_DATA((char *)(c) + 0x458))   /* pointer slot (slots.tsv) */
#define CTX_FULLSCREEN(c) (*(unsigned char *)((char *)(c) + 0x461))
#define CTX_X(c)          (*(int *)((char *)(c) + 0x468))
#define CTX_Y(c)          (*(int *)((char *)(c) + 0x46c))

typedef int (*cmp_fn)(const void *, const void *);

#define SET_DDERR()       (g_req_error = (char *)&DAT_005aa118)   /* error text pointer: always the empty string */

/* fields of a DirectDraw/window context record, c = int * */
#define CI(off) (*(int *)((char *)c + (off)))
#define CB(off) (*(unsigned char *)((char *)c + (off)))
#define CW(off) (*(unsigned short *)((char *)c + (off)))
#define CP(off) (*(void **)PSLOT_DATA((char *)c + (off)))     /* pointer slot of the context (slots.tsv); c: in the data block */

/* the handler word of a {msg, handler} entry of g_msg_table (pointer slot, slots.tsv) */
#define MSG_HANDLER(e)    (*(void **)PSLOT_DATA((int *)(e) + 1))     /* e: in g_msg_table, the data block */
#define MUTEX_NAME        (*(char **)&g_mutex_name)       /* window title: a pointer in an int of the data block (slots.tsv) */
/* lpSurface of a DDSURFACEDESC kept in an unsigned int[27] (pointer slot at +0x24, slots.tsv) */
#define DESC_SURFACE(d)   (*(void **)&(d)[9])

/* COM calls through the vtable of obj: COMn passes n arguments after `this` (all 4-byte values on the i686) */
typedef int (__stdcall *c1_t)(void *);
typedef int (__stdcall *c2_t)(void *, void *);
typedef int (__stdcall *c3_t)(void *, void *, void *);
typedef int (__stdcall *c4_t)(void *, void *, void *, void *);
typedef int (__stdcall *c5_t)(void *, void *, void *, void *, void *);
typedef int (__stdcall *c6_t)(void *, void *, void *, void *, void *, void *);
#define VT(o, off)          ((*(void ***)(o))[(off) / 4])
#define CA(a)               ((void *)(uintptr_t)(a))     /* a COM argument: an integer or a pointer */
#define COM0(o, off)                ((c1_t)VT(o, off))((void *)(o))
#define COM1(o, off, a)             ((c2_t)VT(o, off))((void *)(o), CA(a))
#define COM2(o, off, a, b)          ((c3_t)VT(o, off))((void *)(o), CA(a), CA(b))
#define COM3(o, off, a, b, d)       ((c4_t)VT(o, off))((void *)(o), CA(a), CA(b), CA(d))
#define COM4(o, off, a, b, d, e)    ((c5_t)VT(o, off))((void *)(o), CA(a), CA(b), CA(d), CA(e))
#define COM5(o, off, a, b, d, e, f) ((c6_t)VT(o, off))((void *)(o), CA(a), CA(b), CA(d), CA(e), CA(f))

/* qsort/bsearch comparator for the {msg, handler} table */
/* 0x54dab0 */
int win_msg_entry_compare(int *a, int *b)
{
    return *a - *b;
}

/* handler of a message (0 = none); the table is searched under its lock */
/* 0x54dac0 */
void *__stdcall win_msg_handler_find(int msg)
{
    int key[2];
    int *found;
    void *handler = NULL;

    if (g_mouse_cs == NULL)
        g_mouse_cs = cs_create();
    CS_ENTER_IAT(g_mouse_cs);
    key[0] = msg;
    found = bsearch(key, (&g_msg_table), g_msg_count, 8, (cmp_fn)win_msg_entry_compare);
    if (found != NULL)
        handler = MSG_HANDLER(found);
    CS_LEAVE_IAT(g_mouse_cs);
    return handler;
}

/* x86-64 with the layout: the handler words live in the mirror of the block, which a qsort of the block does not
   move; sort {msg, handler} pairs in a local copy and write both words back (spec R09b) */
static void msg_table_sort(unsigned int n)
{
    struct { int msg; void *handler; } t[0x80];
    unsigned int i;

    for (i = 0; i < n; i++) {
        t[i].msg = (&g_msg_table)[i * 2];
        t[i].handler = MSG_HANDLER(&(&g_msg_table)[i * 2]);
    }
    nfs4_qsort(t, n, sizeof t[0], (cmp_fn)win_msg_entry_compare);
    for (i = 0; i < n; i++) {
        (&g_msg_table)[i * 2] = t[i].msg;
        MSG_HANDLER(&(&g_msg_table)[i * 2]) = t[i].handler;
    }
}
#define MSG_SORT(n)       msg_table_sort(n)

/* register (handler != 0), replace or remove (handler == 0) the handler of a message; returns 1 on success */
/* 0x54db30 */
int __stdcall win_msg_handler_set(int msg, void *handler)
{
    int key[2];
    int *found;
    int ok = 0;

    if (g_mouse_cs == NULL)
        g_mouse_cs = cs_create();
    CS_ENTER_IAT(g_mouse_cs);
    key[0] = msg;
    found = bsearch(key, (&g_msg_table), g_msg_count, 8, (cmp_fn)win_msg_entry_compare);
    if (found == NULL) {
        if (handler != NULL && g_msg_count < 0x80) {
            unsigned int n = g_msg_count;
            MSG_HANDLER(&(&g_msg_table)[n * 2]) = handler;
            (&g_msg_table)[n * 2] = msg;
            g_msg_count = n + 1;
            MSG_SORT(n + 1);
            ok = 1;
        }
    } else if (handler == NULL) {
        *found = 0x7fffffff;                       /* sorts to the end, then drop it */
        MSG_SORT(g_msg_count);
        g_msg_count--;
        ok = 1;
    } else {
        MSG_HANDLER(found) = handler;
        ok = 1;
    }
    CS_LEAVE_IAT(g_mouse_cs);
    return ok;
}

/* post (or notify) a message to the game window; returns 1 on success.
   Original quirk: with sync != 0 the BOOL result of SendNotifyMessageA is used as an error code, so it returns 1 on failure. */
/* 0x54dc20 */
int win_post_msg(unsigned int msg, int lparam, unsigned int wparam, int sync)
{
    void *hwnd = G_HWND;
    int err = 0;

    (void)err; (void)sync;
    if (hwnd != 0)                              /* sync or not: SDL_PushEvent (SendNotifyMessageA did not wait either) */
        return sdlp_post_message(msg, wparam, lparam);
    return 0;
}

/* 0x54dc70 */
void win_unlock(void)
{
    CS_LEAVE_IAT(g_mouse_cs);
}

/* 0x54dc90 */
void win_lock(void)
{
    CS_ENTER_IAT(g_mouse_cs);
}

/* 0x54dcb0 */
void win_set_activate_callback(void *cb)
{
    (*(act_cb_fn *)&g_activate_cb) = (act_cb_fn)cb;
}

/* exit handler scheduled as a timer callback when the window thread receives WM_QUIT */
/* 0x54dcc0 */
int win_quit_timer_cb(void)
{
    gfx_reset_surface();
    timer_unregister(win_quit_timer_cb);
    plat_exit();
    return 0;
}

/* move the mouse cursor to client position (x, y) of the context's window and hide the cursor */
/* 0x54dce0 */
void win_warp_cursor(int *ctx, int x, int y)
{
    /* R03 T10: the system cursor to (x, y) of the picture (the video mode), as seg060 does; SDL keeps it hidden over
       the window */
    (void)ctx;
    sdlp_mouse_set_pos(x, y, g_disp_w, g_disp_h);
}

/* append {released, scan, key} to the keyboard ring buffer (oldest entry dropped when full).
   Original quirk: the slot index is read before the lock is taken. */
/* 0x54dd30 */
void kbd_queue_push(unsigned short key, unsigned char scan, unsigned char released)
{
    int slot = g_kbd_tail;
    void *cs = DAT_009e94c8;
    unsigned char *e;

    CS_ENTER_IAT(cs);
    e = (&g_kbd_queue) + slot * 4;
    e[1] = scan;
    e[0] = released;
    g_kbd_tail = (g_kbd_tail + 1) % g_kbd_size;
    *(unsigned short *)(e + 2) = key;
    if (g_kbd_head == g_kbd_tail)
        g_kbd_head = (g_kbd_head + 1) % g_kbd_size;
    CS_LEAVE_IAT(DAT_009e94c8);
}

/* pop entries until one has a key (zero keys are translated with the scancode table); returns scan << 16 | key */
/* 0x54ddc0 */
unsigned int kbd_queue_get(void)
{
    int head, key = 0, scan = 0;
    int ent;

    CS_ENTER_IAT(DAT_009e94c8);
    head = g_kbd_head;
    if (head != g_kbd_tail) {
        while (key == 0) {
            ent = *(int *)((&g_kbd_queue) + head * 4);
            g_kbd_head = head;
            key = ent >> 16;
            scan = (ent >> 8) & 0xff;
            if (key == 0)
                key = kbd_scancode_to_char(scan);
            head = (g_kbd_head + 1) % g_kbd_size;
            if (head == g_kbd_tail)
                break;
        }
    }
    {
        void *cs = DAT_009e94c8;
        g_kbd_head = head;
        CS_LEAVE_IAT(cs);
    }
    return (unsigned int)(scan << 16) | (unsigned int)key;
}

/* like kbd_queue_get, but the entry with a key stays queued (head only advances past keyless entries) */
/* 0x54de70 */
unsigned int kbd_queue_peek(void)
{
    int head, key = 0, scan = 0;
    int ent;

    CS_ENTER_IAT(DAT_009e94c8);
    head = g_kbd_head;
    if (head != g_kbd_tail) {
        while (key == 0) {
            ent = *(int *)((&g_kbd_queue) + head * 4);
            g_kbd_head = head;
            key = ent >> 16;
            scan = (ent >> 8) & 0xff;
            if (key == 0)
                key = kbd_scancode_to_char(scan);
            head = g_kbd_head;
            if (key == 0)
                head = (head + 1) % g_kbd_size;
            if (head == g_kbd_tail)
                break;
        }
    }
    {
        void *cs = DAT_009e94c8;
        g_kbd_head = head;
        CS_LEAVE_IAT(cs);
    }
    return (unsigned int)(scan << 16) | (unsigned int)key;
}

/* extended key code (scancode << 8) of a virtual key in WM_KEYDOWN/WM_SYSKEYDOWN, else 0 */
/* 0x54df20 */
unsigned int kbd_vk_to_extended_code(int msg, unsigned int vk)
{
    if (msg != 0x104 && msg != 0x100)
        return 0;
    switch (vk) {
    case 0x21: case 0x69: return 0x4900;                  /* PRIOR, numpad 9 */
    case 0x22: case 0x63: return 0x5100;                  /* NEXT, numpad 3 */
    case 0x23: case 0x61: return 0x4f00;                  /* END, numpad 1 */
    case 0x24: case 0x67: return 0x4700;                  /* HOME, numpad 7 */
    case 0x25: case 0x64: return 0x4b00;                  /* LEFT, numpad 4 */
    case 0x26: case 0x68: return 0x4800;                  /* UP, numpad 8 */
    case 0x27: case 0x66: return 0x4d00;                  /* RIGHT, numpad 6 */
    case 0x28: case 0x62: return 0x5000;                  /* DOWN, numpad 2 */
    case 0x2d: case 0x60: return 0x5200;                  /* INSERT, numpad 0 */
    case 0x2e: return 0x5300;                             /* DELETE */
    case 0x65: return 0x4c00;                             /* numpad 5 */
    case 0x70: return 0x3b00;                             /* F1 */
    case 0x71: return 0x3c00;
    case 0x72: return 0x3d00;
    case 0x73: return 0x3e00;
    case 0x74: return 0x3f00;
    case 0x75: return 0x4000;
    case 0x76: return 0x4100;
    case 0x77: return 0x4200;
    case 0x78: return 0x4300;
    case 0x79: return 0x4400;                             /* F10 */
    case 0x7a: return 0x8700;                             /* F11 */
    case 0x7b: return 0x8800;                             /* F12 */
    }
    return 0;
}

/* WH_KEYBOARD hook: swallows Alt-Tab / Alt-Esc / Ctrl-Esc / Alt-Ctrl-Space / Windows keys while the app is active,
   handing the key to the callback in g_hook_cb */
/* 0x54e0e0 */
int __stdcall win_keyboard_hook_proc(int code, unsigned int wparam, unsigned int lparam)
{
    /* R03 T10: the SDL build installs no system keyboard hook (win_install_keyboard_hook) */
    (void)code; (void)wparam; (void)lparam;
    return 0;
}

/* WM_ACTIVATEAPP: remember the state */
/* 0x54e200 */
int __stdcall win_on_activateapp(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    g_app_active = wparam;
    return 0;
}

/* WM_ACTIVATE: activate/deactivate (keyboard hook, cursor, key states, activate callback) */
/* 0x54e220 */
int __stdcall win_on_activate(void *ctx, void *hwnd, unsigned int msg, unsigned int wparam, int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND) {
        if ((unsigned short)wparam != 0 && (unsigned short)(wparam >> 16) == 0) {
            *result = 0;                        /* no DefWindowProcA, no keyboard hook: SDL owns the window */
            g_activated = 1;
            if ((*(act_cb_fn *)&g_activate_cb) != NULL)
                (*(act_cb_fn *)&g_activate_cb)(1);
        } else {
            if ((*(act_cb_fn *)&g_activate_cb) != NULL && g_activated != 0)
                (*(act_cb_fn *)&g_activate_cb)(0);
            if (g_activated != 0)
                g_activated = 0;
            sdlp_show_cursor(1);
            memclear((&g_key_state), 0x80);
            *result = 0;
        }
    }
    return 1;
}

/* WM_CLOSE */
/* 0x54e360 */
int __stdcall win_on_close(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND)
        sdlp_post_quit();
    return 1;
}

/* private quit request (0x466) */
/* 0x54e390 */
int __stdcall win_on_quit_request(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND)
        g_quit_flag = 1;
    return 1;
}

/* WM_SYSCOMMAND: 0 for close/minimize/maximize/restore, else the fullscreen flag of the context */
/* 0x54e3c0 */
int __stdcall win_on_syscommand(void *ctx, void *hwnd, int msg, int cmd, int lparam, int *result)
{
    if (cmd == 0xf060 || cmd == 0xf020 || cmd == 0xf030 || cmd == 0xf120)
        return 0;
    return CTX_FULLSCREEN(ctx);
}

/* WM_SETTINGCHANGE: in fullscreen, save and disable the screensaver / low power timers */
/* 0x54e400 */
int __stdcall win_on_settingchange(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    *result = 0;
    return 0;
}

/* WM_MOVE / WM_SIZE (windowed only): remember the client origin on screen, call the callback */
/* 0x54e490 */
int __stdcall win_on_move_size(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    int rc[4];

    if (ctx != 0 && hwnd == G_HWND && CTX_FULLSCREEN(ctx) == 0) {
        sdlp_window_rect(&rc[0], &rc[1], NULL, NULL);
        CTX_X(ctx) = rc[0];
        CTX_Y(ctx) = rc[1];
        if ((*(void_cb_fn *)&g_mode2_handler) != NULL)
            (*(void_cb_fn *)&g_mode2_handler)();
    }
    return 0;
}

/* WM_CHAR: queue the character once per repeat count */
/* 0x54e510 */
int __stdcall win_on_char(void *ctx, void *hwnd, int msg, unsigned int wparam, unsigned int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND) {
        int count = lparam & 0xffff;
        int rel, scan;

        if (count > g_kbd_size)
            count = g_kbd_size;
        rel = (lparam >> 24) & 1;
        scan = (lparam >> 16) & 0x7f;
        while (count-- > 0)
            kbd_queue_push((unsigned short)wparam, (unsigned char)scan, (unsigned char)rel);
    }
    return 1;
}

/* WM_KEYDOWN / WM_SYSKEYDOWN: set the key state, queue the key (raw scancode or extended code) per repeat count.
   Original quirk: returns 0 (EAX = the extended code) when the virtual key has no extended code. */
/* 0x54e580 */
int __stdcall win_on_keydown(void *ctx, void *hwnd, int msg, int wparam, unsigned int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND) {
        int count = lparam & 0xffff;
        int rel, key;

        if (count > g_kbd_size)
            count = g_kbd_size;
        g_kbd_scan = (lparam >> 16) & 0x7f;
        if (g_scan_remap != NULL)
            g_kbd_scan = g_scan_remap[g_kbd_scan];
        rel = (lparam >> 24) & 1;
        (&g_key_state)[g_kbd_scan] = 1;
        if (g_kbd_raw_mode != 0) {
            key = 0;
        } else {
            key = kbd_vk_to_extended_code(msg, wparam);
            if (key == 0)
                return 0;
        }
        while (count-- > 0)
            kbd_queue_push((unsigned short)key, (unsigned char)g_kbd_scan, (unsigned char)rel);
    }
    return 1;
}

/* WM_KEYUP / WM_SYSKEYUP: clear the key state (both shift flags for either shift key) */
/* 0x54e660 */
int __stdcall win_on_keyup(void *ctx, void *hwnd, int msg, int wparam, unsigned int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND) {
        unsigned int scan = (lparam >> 16) & 0x7f;

        if (g_scan_remap != NULL)
            scan = g_scan_remap[scan];
        if (scan == 0x2a || scan == 0x36) {
            g_shift_l = 0;
            DAT_005c3b06 = 0;
        } else {
            (&g_key_state)[scan] = 0;
        }
    }
    return 0;
}

/* WM_xBUTTONDOWN / DBLCLK */
/* 0x54e6c0 */
int __stdcall win_on_mouse_down(void *ctx, void *hwnd, int msg, unsigned int wparam, unsigned int lparam, int *result)
{
    if (ctx != 0 && G_HWND == hwnd) {
        int mask = 0;

        if (wparam & 1) mask = 1;
        if (wparam & 2) mask |= 2;
        if (wparam & 0x10) mask |= 4;
        plat_mouse_set_position(lparam & 0xffff, (lparam >> 16) & 0xffff, mask, 1);
    }
    return 0;
}

/* WM_MOUSEMOVE / WM_xBUTTONUP */
/* 0x54e720 */
int __stdcall win_on_mouse_up_move(void *ctx, void *hwnd, int msg, unsigned int wparam, unsigned int lparam, int *result)
{
    if (ctx != 0 && G_HWND == hwnd) {
        int mask = 0;

        if (wparam & 1) mask = 1;
        if (wparam & 2) mask |= 2;
        if (wparam & 0x10) mask |= 4;
        plat_mouse_set_position(lparam & 0xffff, (lparam >> 16) & 0xffff, mask, 0);
    }
    return 0;
}

/* WM_PAINT: validate the window, call the repaint callback in windowed mode */
/* 0x54e780 */
int __stdcall win_on_paint(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    int ps[16];                                           /* PAINTSTRUCT */

    if (ctx != 0 && hwnd == G_HWND && G_HWND != 0) {
        if ((*(void_cb_fn *)&g_mode2_handler) != NULL && CTX_FULLSCREEN(ctx) == 0)
            (*(void_cb_fn *)&g_mode2_handler)();
        *result = 1;
    }
    return 1;
}

/* WM_ERASEBKGND: handled (1) in fullscreen */
/* 0x54e830 */
int __stdcall win_on_erasebkgnd(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    if (ctx != 0 && hwnd == G_HWND && G_HWND == CTX_HWND(ctx) && CTX_FULLSCREEN(ctx) != 0)
        return 1;
    return 0;
}

/* WM_POWERBROADCAST: BROADCAST_QUERY_DENY */
/* 0x54e880 */
int __stdcall win_on_powerbroadcast(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    return 0x424d5144;
}

typedef int (__stdcall *msg_handler_fn)(void *, void *, unsigned int, unsigned int, int, int *);

/* WNDPROC of the game's window class: dispatch through the handler table, else DefWindowProcA */
/* 0x54e890 */
int __stdcall win_wndproc(void *hwnd, unsigned int msg, unsigned int wparam, int lparam)
{
    int key[2];
    int result;
    int handled = 0;
    int *found;

    key[0] = (int)msg;
    key[1] = 0;
    result = 0;
    found = bsearch(key, (&g_msg_table), g_msg_count, 8, (cmp_fn)win_msg_entry_compare);
    if (found != NULL)
        handled = ((msg_handler_fn)MSG_HANDLER(found))(g_main_ctx, hwnd, msg, wparam, lparam, &result);
    if (handled != 0)
        return result;
    return 0;                                   /* the messages come from SDL: nothing for DefWindowProcA */
}

/* ---- window creation ---- */

/* create the game window for a context (fullscreen: popup over the whole screen; windowed: caption window sized so the
   client area is ctx w x h); returns the HWND or 0 */
/* 0x54e920 */
void *win_create_window(int *ctx)
{
    int rc[4];
    unsigned int style = DAT_005c434c;
    unsigned int exstyle;
    int cx, cy;
    void *hwnd;
    char *c = (char *)ctx;

    /* the SDL window: fullscreen = borderless over the desktop, as the popup above; windowed = client w x h */
    hwnd = sdlp_window_create(CTX_FULLSCREEN(c), *(int *)(c + 0x14), *(int *)(c + 0x18), MUTEX_NAME);
    if (hwnd != NULL) {
        sdlp_window_rect(&CTX_X(c), &CTX_Y(c), NULL, NULL);
        if (CTX_FULLSCREEN(c) != 0)
            sdlp_show_cursor(0);
        g_caps_lock = 0;
    }
    return hwnd;
}

/* the window thread: creates the window, hands it to win_init (event handshake) and pumps its messages until the
   window is destroyed; WM_QUIT schedules the exit handler win_quit_timer_cb as a timer callback */
/* 0x54ead0 */
void win_thread_proc(void)
{
    int msg[7];
    int rc[4];
    void *hwnd;

    hwnd = win_create_window(g_main_ctx);
    DAT_005c4320 = event_create();
    event_wait(DAT_005c4320);
    event_close(DAT_005c4320);
    G_HWND = hwnd;
    g_quit_flag = 0;
    MEM_PUBLISH();
    DAT_005c4320 = NULL;
    /* the same loop, with the messages that sdl_plat.c makes from SDL events */
    if (g_fullscreen == 0) {
        sdlp_window_rect(&rc[0], &rc[1], NULL, NULL);
        DAT_009edab8 = rc[0];
        DAT_009edabc = rc[1];
    } else {
        DAT_009edab8 = 0;
        DAT_009edabc = 0;
    }
    sdlp_window_raise();
    g_app_active = 1;
    while (hwnd == G_HWND) {
        if (sdlp_get_message((unsigned int *)&msg[1]) == 0) {
            if ((*(void_cb_fn *)&DAT_005c435c) == NULL)
                timer_register(win_quit_timer_cb, 1, 10);
            else
                (*(void_cb_fn *)&DAT_005c435c)();
        } else if (msg[4] == 0 || g_kbd_raw_mode == 0) {      /* a translated WM_CHAR only without raw mode */
            CS_ENTER_IAT(g_mouse_cs);
            win_wndproc(hwnd, msg[1], msg[2], msg[3]);
            CS_LEAVE_IAT(g_mouse_cs);
        }
        if (g_quit_flag != 0) {
            g_quit_flag = 0;
            if (*(void **)PSLOT_DATA(NFS4_BLK(g_com_obj)) != NULL && *(void **)&g_mode_table != NULL)
                ddraw_shutdown((int *)(g_main_ctx));
            sdlp_window_destroy();
            G_HWND = NULL;
        }
        if (g_fullscreen != 0 && vid_is_window_ready() != 0 && vid_has_ddraw_state() == 0)
            sdlp_show_cursor(0);
    }
}

int __stdcall win_on_destroy(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result);
/* create (or re-center) the game window: register the class and the message handlers on the first call, start the
   window thread and wait for its handshake; returns the HWND (0 on failure) */
/* 0x54ecd0 */
void *win_init(int width, int height, int fullscreen)
{
    int rec[PSIZE(ThreadRec) / 4];   /* thread record (ThreadRec: the handle in its block on x86-64; the copy to
                                       DAT_009e94b0 below keeps the 20 bytes of the i686, write-only) */
    int wc[10];
    int hinst;

    if (g_mouse_cs == NULL)
        g_mouse_cs = cs_create();
    DAT_005c4340++;
    if (DAT_005c4340 == 1) {
        hinst = 0;                              /* R03 T10: only the Win32 window class used it */
        DAT_009ed648 = hinst;
        if (MUTEX_NAME == NULL) {
            char **p = g_argv;
            if (p != NULL)
                MUTEX_NAME = *p;
            else
                MUTEX_NAME = (char *)&DAT_005c436c;
        }
    }
    if (DAT_005c4344 == 0) {
        DAT_009e94c8 = cs_create();
        g_kbd_head = 0;
        g_kbd_tail = 0;
        g_kbd_size = 0x20;
        win_msg_handler_set(0x1c, (void *)(uintptr_t)win_on_activateapp);       /* WM_ACTIVATEAPP */
        win_msg_handler_set(0x06, (void *)(uintptr_t)win_on_activate);       /* WM_ACTIVATE */
        win_msg_handler_set(0x05, (void *)(uintptr_t)win_on_move_size);       /* WM_SIZE */
        win_msg_handler_set(0x03, (void *)(uintptr_t)win_on_move_size);       /* WM_MOVE */
        win_msg_handler_set(0x10, (void *)(uintptr_t)win_on_close);       /* WM_CLOSE */
        win_msg_handler_set(0x02, (void *)(uintptr_t)win_on_destroy);       /* WM_DESTROY: tail of win_on_activateapp, returns 0 */
        win_msg_handler_set(0x0f, (void *)(uintptr_t)win_on_paint);       /* WM_PAINT */
        win_msg_handler_set(0x14, (void *)(uintptr_t)win_on_erasebkgnd);       /* WM_ERASEBKGND */
        win_msg_handler_set(0x1a, (void *)(uintptr_t)win_on_settingchange);       /* WM_SETTINGCHANGE */
        win_msg_handler_set(0x112, (void *)(uintptr_t)win_on_syscommand);      /* WM_SYSCOMMAND */
        win_msg_handler_set(0x466, (void *)(uintptr_t)win_on_quit_request);      /* private: quit request */
        win_msg_handler_set(0x102, (void *)(uintptr_t)win_on_char);      /* WM_CHAR */
        win_msg_handler_set(0x100, (void *)(uintptr_t)win_on_keydown);      /* WM_KEYDOWN */
        win_msg_handler_set(0x104, (void *)(uintptr_t)win_on_keydown);      /* WM_SYSKEYDOWN */
        win_msg_handler_set(0x101, (void *)(uintptr_t)win_on_keyup);      /* WM_KEYUP */
        win_msg_handler_set(0x105, (void *)(uintptr_t)win_on_keyup);      /* WM_SYSKEYUP */
        win_msg_handler_set(0x201, (void *)(uintptr_t)win_on_mouse_down);      /* WM_LBUTTONDOWN */
        win_msg_handler_set(0x207, (void *)(uintptr_t)win_on_mouse_down);      /* WM_MBUTTONDOWN */
        win_msg_handler_set(0x204, (void *)(uintptr_t)win_on_mouse_down);      /* WM_RBUTTONDOWN */
        win_msg_handler_set(0x203, (void *)(uintptr_t)win_on_mouse_down);      /* WM_LBUTTONDBLCLK */
        win_msg_handler_set(0x209, (void *)(uintptr_t)win_on_mouse_down);      /* WM_MBUTTONDBLCLK */
        win_msg_handler_set(0x206, (void *)(uintptr_t)win_on_mouse_down);      /* WM_RBUTTONDBLCLK */
        win_msg_handler_set(0x202, (void *)(uintptr_t)win_on_mouse_up_move);      /* WM_LBUTTONUP */
        win_msg_handler_set(0x208, (void *)(uintptr_t)win_on_mouse_up_move);      /* WM_MBUTTONUP */
        win_msg_handler_set(0x205, (void *)(uintptr_t)win_on_mouse_up_move);      /* WM_RBUTTONUP */
        win_msg_handler_set(0x200, (void *)(uintptr_t)win_on_mouse_up_move);      /* WM_MOUSEMOVE */
        win_msg_handler_set(0x218, (void *)(uintptr_t)win_on_powerbroadcast);      /* WM_POWERBROADCAST */
        DAT_005c4344 = 1;
    } else if (G_HWND != 0 && fullscreen != (int)g_fullscreen) {
        win_center_window(width, height);
        return (void *)(uintptr_t)1;
    }
    DAT_009ed664 = width;
    g_fullscreen = (unsigned char)fullscreen;
    DAT_009ed668 = height;
    g_app_active = 1;
    if (thread_create(win_thread_proc, 0, 1, -1, rec) == 0)
        return NULL;
    while (DAT_005c4320 == NULL) {                        /* wait for the thread to publish its event */
        timer_dispatch(0);
        thread_sleep(0);
    }
    if (G_HWND != 0)
        win_shutdown();
    event_set(DAT_005c4320);
    if (DAT_005c4320 != NULL) {                           /* wait until the thread took it */
        do {
            thread_sleep(0);
            timer_dispatch(0);
        } while (DAT_005c4320 != NULL);
    }
    MEM_CONSUME();
    memcpy(&DAT_009e94b0, rec, 20);
    g_screensaver = 0;                          /* SDL keeps the screensaver off */
    g_lowpower = 0;
    if (g_fullscreen != 0)
        return G_HWND;
    sdlp_window_raise();
    return G_HWND;
}

/* restore the screensaver/power settings, ask the window thread to quit and wait for it, drop the class reference */
/* 0x54f100 */
void win_shutdown(void)
{
    if (G_HWND != 0) {
        win_post_msg(0x466, 0, 0, 0);
        if (G_HWND != 0) {
            do {
                thread_sleep(0);
                timer_dispatch(0);
            } while (G_HWND != 0);
        }
    }
    if (DAT_005c4340 != 0) {
        DAT_005c4340--;
    }
}

/* move/resize the window so that its client area is (x, y, w, h) on the screen; records client origin and size */
/* 0x54f1c0 */
void win_set_client_rect(int x, int y, int w, int h)
{
    int rc[4];

    sdlp_window_set_rect(x, y, w, h);
    sdlp_window_rect(&rc[0], &rc[1], &rc[2], &rc[3]);
    DAT_009ed664 = rc[2];
    DAT_009edab8 = rc[0];
    DAT_009ed668 = rc[3];
    DAT_009edabc = rc[1];
}

/* center a w x h client area on the screen */
/* 0x54f290 */
void win_center_window(int w, int h)
{
    int x, y;

    sdlp_desktop_size(&x, &y);
    x -= w;
    y -= h;

    win_set_client_rect(x / 2, y / 2, w, h);
}

/* 0x54f2d0 */
void win_set_fullscreen_rect(void)
{
    int sh, sw;

    sdlp_desktop_size(&sw, &sh);
    win_set_client_rect(0, 0, sw, sh);
}

/* 0x54f300 */
void win_remove_keyboard_hook(void)
{
    if (g_fullscreen != 0 && g_hook_handle != 0) {
        g_hook_handle = 0;
        g_hook_enabled = 0;
    }
}

/* install the WH_KEYBOARD hook (once); cb receives the swallowed keys */
/* 0x54f340 */
void win_install_keyboard_hook(int flag, void *cb)
{
    (*(hook_cb_fn *)&g_hook_cb) = (hook_cb_fn)cb;
    g_hook_filter = flag;
}

/* size of the keyboard ring buffer (1..32); empties it */
/* 0x54f380 */
void kbd_set_queue_size(int n)
{
    if (n > 0x20)
        n = 0x20;
    else if (n < 1)
        n = 1;
    g_kbd_size = n;
    g_kbd_head = 0;
    g_kbd_tail = 0;
}

/* ---- DirectDraw wrapper (the context is the record at 0x9ed650 or a caller's copy; c[0] = IDirectDraw2) ---- */

/* DirectDrawCreate(guid) through the game's import thunk; counts the instances */
/* 0x54f3c0 */
void *ddraw_create_instance(int *ctx, void *guid)
{
    void *obj = NULL;

    (void)ctx; (void)guid;
    sdlp_log("ddraw_create_instance: no DirectDraw in the SDL build (R03 T10)");
    return obj;
}

/* create the primary surface (with back buffers), relaxing the flags step by step when the driver refuses;
   returns the surface or 0 */
/* 0x54f3f0 */
int *ddraw_create_primary_with_fallback(int *ctx, unsigned int flags)
{
    int *c = ctx;
    int *surf;
    unsigned int f = flags & 0xffffb7ff;

    surf = ddraw_create_surface(c, CI(0x14), CI(0x18), CI(0x1c), CB(0x467) - 1, 0, flags, CP(0x24));
    if (surf != NULL)
        return surf;
    surf = ddraw_create_surface(c, CI(0x14), CI(0x18), CI(0x1c), CB(0x467) - 1, 0, f, CP(0x24));
    if (surf == NULL) {
        if (flags & 0x4000)
            f |= 0x0800;
        else
            f |= 0x4000;
        surf = ddraw_create_surface(c, CI(0x14), CI(0x18), CI(0x1c), CB(0x467) - 1, 0, f, CP(0x24));
    }
    if (surf != NULL || CB(0x467) <= 1)
        return surf;
    f &= 0xffffb7ff;
    CB(0x467) = 1;
    return ddraw_create_surface(c, CI(0x14), CI(0x18), CI(0x1c), 0, 0, f, CP(0x24));
}

/* Lock a surface; on DDERR_SURFACELOST (ctx != 0) restore the surfaces, relock, and as a last resort re-initialise
   the video (vid_reinit). Returns the low word of the HRESULT (0 = locked). desc receives the DDSURFACEDESC. */
/* 0x54f4e0 */
int ddraw_lock_with_restore(int *ctx, int *surf, int *desc)
{
    int *c = ctx;
    int hr;

    desc[0] = 0x6c;
    hr = COM4(surf, 0x64, 0, desc, 1, 0) & 0xffff;
    if (c == NULL || hr != 0x1c2)
        return hr;
    COM0(surf, 0x6c);                                       /* Restore */
    if (surf != CP(0x448) && COM0(CP(0x448), 0x60) != 0)
        COM0(CP(0x448), 0x6c);
    if (CP(0x44c) != NULL && surf != CP(0x44c) && COM0(CP(0x44c), 0x60) != 0)
        COM0(CP(0x44c), 0x6c);
    if (COM0(surf, 0x60) != 0)                              /* IsLost */
        return 0x1c2;
    desc[0] = 0x6c;
    hr = COM4(surf, 0x64, 0, desc, 1, 0) & 0xffff;
    if (hr != 0) {
        CS_LEAVE_IAT(g_thread_create_cs);
        vid_reinit();
        CS_ENTER_IAT(g_thread_create_cs);
        desc[0] = 0x6c;
        hr = COM4(surf, 0x64, 0, desc, 1, 0) & 0xffff;
    }
    if (hr != 0)
        return hr;
    if (CB(0x461) != 0 && vid_is_window_ready() == 0)
        sdlp_window_raise();
    if (CP(0x24) != NULL) {
        CW(0x432) = 0xffff;
        CW(0x430) = 0x0100;
        COM4(CP(0x24), 0x18, 0, 0, 0x100, (char *)c + 0x30);        /* palette SetEntries */
        COM1(CP(0x448), 0x7c, CP(0x24));                            /* SetPalette */
        hr = 0;
    }
    if ((*(void_cb_fn *)&g_mode2_handler) != NULL)
        (*(void_cb_fn *)&g_mode2_handler)();
    return hr;
}

/* on the primary surface, offset a rect by the window's client origin */
/* 0x54f680 */
void ddraw_offset_rect_to_client(void *surf, int *rect)
{
    if (surf == *(void **)&DAT_009eda98) {
        rect[0] += DAT_009edab8;
        rect[1] += DAT_009edabc;
        rect[2] += DAT_009edab8;
        rect[3] += DAT_009edabc;
    }
}

/* number of set bits */
/* 0x54f6d0 */
int ddraw_count_mask_bits(unsigned int mask)
{
    int n = 0;

    while (mask != 0) {
        mask &= mask - 1;
        n++;
    }
    return n;
}

/* fill (or update) mode record `index` (0x14 bytes: w, h, refresh, caps flags, backbuffers word, bpp bytes) from a
   DDSURFACEDESC; make_current also selects it in the context */
/* 0x54f6f0 */
void ddraw_store_mode_entry(int *ctx, int index, void *desc, int make_current)
{
    int *c = ctx;
    unsigned char *d = (unsigned char *)desc;
    unsigned int bpp;
    unsigned char *e;

    if ((d[5] & 0x10) && *(int *)(d + 0x54) != 0x10)
        bpp = d[0x54];
    else
        bpp = ddraw_count_mask_bits(*(unsigned int *)(d + 0x58)) + ddraw_count_mask_bits(*(unsigned int *)(d + 0x5c)) +
              ddraw_count_mask_bits(*(unsigned int *)(d + 0x60));
    if (index >= 0) {
        e = (unsigned char *)CP(0x10) + index * 20;
        *(int *)e = *(int *)(d + 0xc);
        *(int *)(e + 4) = *(int *)(d + 8);
        e[0x12] = d[0x54];
        e[0x13] = (unsigned char)bpp;
        *(unsigned short *)(e + 0x10) = 1;
        *(unsigned int *)(e + 0xc) = (*(unsigned int *)&DAT_005c4374);
        if (d[6] & 4)
            *(int *)(e + 8) = *(int *)(d + 0x18);
        if (d[4] & 0x20)
            *(unsigned short *)(e + 0x10) += d[0x14];
        if (d[4] & 0x80)
            e[0xc] |= 1;
        if (d[4] & 0x40)
            e[0xc] |= 2;
        if ((d[4] & 1) && (d[0x6a] & 0x20))
            e[0xc] |= 4;
    }
    if (make_current != 0) {
        if (index >= 0) {
            e = (unsigned char *)CP(0x10) + index * 20;
            if (CB(0x464) != 0)
                e[0xc] |= 0x10;
            else
                e[0xc] &= 0xef;
        }
        if (CB(0x461) != 0) {
            CI(0x14) = *(int *)(d + 0xc);
            CI(0x18) = *(int *)(d + 8);
        }
        CI(0x1c) = *(int *)(d + 0x54);
        CB(0x460) = (unsigned char)bpp;
    }
}

/* client size of the game window */
/* 0x54f880 */
void win_get_client_size(int *w, int *h)
{
    sdlp_window_rect(NULL, NULL, w, h);
}

/* 0x54f8c0 */
void *win_get_hwnd(void)
{
    return G_HWND;
}

/* 0x54f8d0 */
int ddraw_get_create_count(void)
{
    return g_com_count;
}

/* 0x54f8e0 */
void *ddraw_get_object(void)
{
    return (*(void * *)PSLOT_DATA(NFS4_BLK(g_com_obj)));
}

/* ShowWindow(SW_HIDE) when hide != 0, else SW_SHOW (5) */
/* 0x54f8f0 */
void win_show(int hide)
{
    sdlp_window_show(hide == 0);
}

/* DirectDrawEnumerateA with the thunk callback ddraw_enum_drivers_callback, which forwards (guid, description, name) to cb */
/* 0x54f930 */
int ddraw_enumerate_drivers(void *cb)
{
    (void)cb;
    sdlp_log("ddraw_enumerate_drivers: no DirectDraw in the SDL build (R03 T10)");
    return 0;
}

/* create the DirectDraw object (GUID of the ini, default, or emulation-only), query IDirectDraw2 into ctx[0], and
   derive the capability flag word at 0x5c4374; returns 1 on success */
/* 0x54f940 */
int ddraw_init(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    int *dd = NULL;
    int *guid = &DAT_009e94e0;
    int hr;
    unsigned char drv[0x16c], hel[0x16c];
    unsigned char b0, b1, b3;

    if (g_thread_create_cs == NULL)
        g_thread_create_cs = cs_create();
    if (!((*(unsigned char *)&g_config) & 0x80)) {
        if ((guid[0] | guid[1] | guid[2] | guid[3]) != 0)
            dd = ddraw_create_instance(c, guid);
        if (dd == NULL)
            dd = ddraw_create_instance(c, NULL);
    }
    if (dd == NULL) {
        dd = ddraw_create_instance(c, (void *)(uintptr_t)2);
        if (dd == NULL) {
            CP(0) = NULL;
            SET_DDERR();
            return 0;
        }
    }
    hr = COM2(dd, 0, &DAT_005c9690, &CP(0)) & 0xffff;   /* QueryInterface(IDirectDraw2) into ctx[0] */
    COM0(dd, 8);                                            /* Release */
    if (hr != 0) {
        SET_DDERR();
        return 0;
    }
    *(int *)hel = 0x16c;
    *(int *)drv = 0x16c;
    COM2(CP(0), 0x2c, drv, hel);                            /* GetCaps */
    b0 = drv[4]; b1 = drv[5]; b3 = drv[7];
    (*(unsigned int *)&DAT_005c4374) = 0;
    if (b3 & 0x08)
        (*(unsigned int *)&DAT_005c4374) = 8;
    if (drv[6] & 0x08)
        DAT_005c4375 |= 0x08;
    if (b0 & 0x01)
        DAT_005c4374 |= 0x20;
    if ((b0 & 3) != 3) {
        if (b0 & 0x40)
            DAT_005c4374 |= 0x40;
        if (b3 & 0x04)
            DAT_005c4374 |= 0x80;
        if (b1 & 0x02)
            DAT_005c4375 |= 0x01;
        if (b3 & 0x80)
            DAT_005c4375 |= 0x04;
    }
    if ((b3 & 0x01) && (drv[0xd] & 0x02))
        DAT_005c4375 |= 0x02;
    if (drv[0x84] & 0x10)
        DAT_005c4374 |= 0x10;
    g_req_error = NULL;
    return CP(0) != NULL;
}

int __stdcall ddraw_enum_modes_callback(void *desc, void *ctx);
/* IDirectDraw2::GetCaps: video memory total/free, a "can blit/colour-key" style flag, and (mode_mask != NULL) the
   bits-per-pixel classes of the display modes; returns 1 when modes were enumerated */
/* 0x54fb40 */
int ddraw_get_caps(int *ctx, int *vmem_total, int *vmem_free, int *flag, int *mode_mask)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    unsigned char drv[0x16c], hel[0x16c];

    if (CP(0) == NULL)
        return 0;
    *(int *)hel = 0x16c;
    *(int *)drv = 0x16c;
    if ((COM2(CP(0), 0x2c, drv, hel) & 0xffff) != 0)
        return 0;
    if (vmem_total != NULL)
        *vmem_total = *(int *)(drv + 0x3c);
    if (vmem_free != NULL)
        *vmem_free = *(int *)(drv + 0x40);
    if (flag != NULL)
        *flag = (drv[7] & 0x08) ? 1 : 0;
    if (mode_mask != NULL) {
        DAT_009e94f0 = 0;
        (*(int *)&DAT_009e94f4) = 0;
        COM4(CP(0), 0x20, 1, 0, 0, (uintptr_t)ddraw_enum_modes_callback);      /* EnumDisplayModes */
        *mode_mask = (*(int *)&DAT_009e94f4);
    }
    return DAT_009e94f0 > 0;
}

/* SetCooperativeLevel + EnumDisplayModes (builds the mode table "DDRAWMODES", 0x14 bytes per mode); in windowed mode
   creates the clipper; returns 1 on success, else sets the error text pointer 0x5c5a24 */
/* 0x54fc20 */
int ddraw_enum_display_modes(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    int flags;

    if (CP(0) == NULL) {
        SET_DDERR();
        return 0;
    }
    if (CP(0x458) == NULL) {
        SET_DDERR();
        return 0;
    }
    if (CB(0x461) != 0)
        flags = DAT_005c4378 ? 0x51 : 0x11;
    else
        flags = 8;
    if ((COM2(CP(0), 0x50, CP(0x458), flags) & 0xffff) != 0) {      /* SetCooperativeLevel */
        SET_DDERR();
        return 0;
    }
    DAT_009e94f0 = 0;
    if ((COM4(CP(0), 0x20, 1, 0, c, (uintptr_t)ddraw_enum_modes_callback) & 0xffff) != 0) {    /* EnumDisplayModes, counting pass */
        SET_DDERR();
        return 0;
    }
    if (CP(0x10) != NULL) {
        mem_free(CP(0x10));
        CP(0x10) = NULL;
    }
    CI(8) = DAT_009e94f0;
    if (CI(8) < 0x10)
        CI(8) = 0x10;
    CP(0x10) = mem_alloc((char *)&DAT_005aa1a0, CI(8) * 20, g_heap_default_flags);
    if (CP(0x10) == NULL) {
        SET_DDERR();
        return 0;
    }
    DAT_009e94f8 = 0;
    DAT_009e94f0 = 0;
    COM4(CP(0), 0x20, 1, 0, c, (uintptr_t)ddraw_enum_modes_callback);                   /* second pass fills the table */
    CI(0x28) = 0x300;
    CI(0x2c) = 0x100;
    CI(8) = DAT_009e94f0;
    if (CB(0x461) == 0 && CP(4) == NULL) {
        COM3(CP(0), 0x10, 0, &CP(4), 0);                             /* CreateClipper */
        COM2(CP(4), 0x20, 0, CP(0x458));                             /* SetHWnd */
        g_req_error = NULL;
        return 1;
    }
    CP(4) = NULL;
    g_req_error = NULL;
    return 1;
}

/* FlipToGDISurface, destroy the video windows, release back and front buffers; returns 1 */
/* 0x54fe30 */
int ddraw_release_surfaces(int *ctx)
{
    int *c = ctx;
    int *back;

    if (CP(0x448) != NULL && CP(0) != NULL)
        COM0(CP(0), 0x28);
    if (CP(0x454) != NULL)
        vidwnd_destroy((unsigned int *)CP(0x454));
    if (CP(0x450) != NULL)
        vidwnd_destroy((unsigned int *)CP(0x450));
    CP(0x450) = NULL;
    back = CP(0x44c);
    CP(0x454) = NULL;
    if (back != NULL)
        ddraw_release_surface(c, back);
    if (CP(0x448) != NULL)
        ddraw_release_surface(c, (int *)CP(0x448));
    CP(0x448) = NULL;
    CP(0x44c) = NULL;
    return 1;
}

/* (re)create palette, primary and back surfaces and the video windows for the context; returns 1 on success
   (error text pointer in 0x5c5a24 otherwise). Everything runs under the graphics lock. */
/* 0x54fed0 */
int ddraw_create_surfaces(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    unsigned char drv[0x16c], hel[0x16c];
    unsigned int desc[27];
    unsigned int flags = 0;
    int *surf;
    int a;

    CS_ENTER_IAT(g_thread_create_cs);
    ddraw_release_surfaces(c);
    *(int *)hel = 0x16c;
    *(int *)drv = 0x16c;
    COM2(CP(0), 0x2c, drv, hel);                            /* GetCaps */
    if (CB(0x437) < 1) {
        CB(0x437) = 1;
    } else if (CB(0x437) > 2) {
        SET_DDERR();
        CS_LEAVE_IAT(g_thread_create_cs);
        return 0;
    }
    CB(0x464) = (drv[0x84] & 0x10) ? 1 : 0;
    CB(0x466) = (drv[7] & 0x08) ? 1 : 0;
    if (CB(0x462) != 0) {
        CB(0x436) = 0;
        CB(0x435) = 1;
        CB(0x437) = 2;
        flags |= 0x2a00;
        CB(0x467) = 1;
    } else if (CB(0x436) != 0) {
        CB(0x434) = 1;
        CB(0x435) = 1;
    }
    if (c == (int *)(g_main_ctx))
        flags |= 0x200;
    if (CB(0x467) > 1) {
        a = (CB(0x435) != 0 || CB(0x434) != 0) ? 1 : 0;
        if (CB(0x464) == 0 && CB(0x466) != 0)
            flags |= 0x800;
        else if (CB(0x462) != 0 || a == 0)
            flags |= 0x4000;
        else
            flags |= 0x800;
    }
    if (CP(0x24) == NULL)
        COM4(CP(0), 0x14, 0x44, (char *)c + 0x30, &CP(0x24), 0);             /* CreatePalette */
    else
        COM4(CP(0x24), 0x18, 0, 0, 0x100, (char *)c + 0x30);                 /* SetEntries */
    CW(0x430) = 0;
    CW(0x432) = 0xff;
    CB(0x463) = 0;
    surf = ddraw_create_primary_with_fallback(c, flags);
    if (surf == NULL) {
        CB(0x463) = 1;
    } else {
        desc[0] = 0x6c;
        COM1(surf, 0x58, desc);
        CB(0x463) = (((unsigned char *)desc)[0x6a] & 0x20) ? 1 : 0;
    }
    if (surf == NULL || CB(0x463) != 0) {
        CB(0x437) = 2;
        CB(0x467) = CB(0x437);
        if (surf != NULL)
            ddraw_release_surface(c, surf);
        surf = ddraw_create_primary_with_fallback(c, flags);
    }
    if (surf == NULL) {
        SET_DDERR();
        CS_LEAVE_IAT(g_thread_create_cs);
        return 0;
    }
    if (CP(4) != NULL && CB(0x461) == 0)
        COM1(surf, 0x70, CP(4));                            /* SetClipper */
    desc[0] = 0x6c;
    COM1(surf, 0x58, desc);
    ddraw_store_mode_entry(c, CI(0xc), desc, 1);
    CP(0x448) = surf;
    if (CB(0x467) > 1) {
        CP(0x44c) = ddraw_get_back_buffer(surf);
    } else if (CB(0x436) == 0 && CB(0x437) > 1) {
        if (CB(0x435) == 0 && CB(0x434) == 0)
            CP(0x44c) = ddraw_create_surface(c, CI(0x14), CI(0x18), CI(0x1c), 0, 0, 0x4040, 0);
        if (CP(0x44c) == NULL)
            CP(0x44c) = ddraw_create_surface(c, CI(0x14), CI(0x18), CI(0x1c), 0, 0, 0x840, 0);
    }
    if (CP(0x448) != NULL) {
        desc[0] = 0x6c;
        desc[4] = CI(0x14);
        COM1(CP(0x448), 0x58, desc);
        CP(0x450) = vidwnd_create(CI(0x14), CI(0x18), desc[4], CB(0x460), -1, DESC_SURFACE(desc), CP(0x448));
    }
    if (CP(0x44c) != NULL) {
        desc[0] = 0x6c;
        desc[4] = CI(0x14);
        COM1(CP(0x44c), 0x58, desc);
        CP(0x454) = vidwnd_create(CI(0x14), CI(0x18), desc[4], CB(0x460), -2, DESC_SURFACE(desc), CP(0x44c));
    } else if (CB(0x437) > 1) {
        unsigned int *s = surf_alloc(CI(0x14), CI(0x18), CB(0x460), CI(0x20));
        CP(0x454) = s;
        memcpy(((int *)&g_vidwnd_static_b), s, 0x38);
    }
    CS_LEAVE_IAT(g_thread_create_cs);
    if ((*(void_cb_fn *)&g_mode2_handler) != NULL)
        (*(void_cb_fn *)&g_mode2_handler)();
    return 1;
}

/* set display mode `mode_index` (fullscreen: IDirectDraw::SetDisplayMode with the mode record; windowed: reposition the
   window around the client area); returns 1 ok, 0 mode table missing, -1 mode set failed with hr 0xe1 */
/* 0x550390 */
int ddraw_set_display_mode(int *ctx, int mode_index)
{
    (void)ctx; (void)mode_index;
    sdlp_log("ddraw_set_display_mode: no DirectDraw in the SDL build (R03 T10)");
    return 0;
}

/* release the surfaces, the DirectDraw object and the mode table of the context */
/* 0x550790 */
void ddraw_shutdown(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);

    if (CP(0) != NULL) {
        CS_ENTER_IAT(g_thread_create_cs);
        ddraw_release_surfaces(c);
        COM0(CP(0), 8);                                     /* Release */
        if (CP(0x10) != NULL)
            mem_free(CP(0x10));
        CP(0x10) = NULL;
        CP(4) = NULL;
        CP(0x24) = NULL;
        CP(0) = NULL;
        CS_LEAVE_IAT(g_thread_create_cs);
    }
}

/* 0x550800 */
void win_set_foreground(int *ctx)
{
    (void)ctx;
    sdlp_window_raise();
}

/* current scanline (IDirectDraw::GetScanLine), -1 on failure */
/* 0x550820 */
int ddraw_get_scanline(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    int line = 0;

    if ((COM1(CP(0), 0x40, &line) & 0xffff) != 0)
        return -1;
    return line;
}

/* unlock the locked surface, then flip the primary surface (wait != 0: DDFLIP_WAIT); returns 1 on success */
/* 0x550860 */
int ddraw_flip(int *ctx, int wait)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    int *surf;

    ddraw_unlock_surface(c);
    surf = CP(0x448);
    if ((COM2(surf, 0x2c, 0, wait != 0 ? 1 : 0) & 0xffff) != 0)
        return 0;
    return 1;
}

/* Original bug: the HRESULT is masked to 16 bits before comparing with DDERR_WASSTILLDRAWING (0x8876021c), so this is
   always 1 */
/* 0x5508b0 */
int ddraw_flip_done(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);

    if ((COM1(CP(0x448), 0x48, 2) & 0xffff) == 0x8876021c)
        return 0;
    return 1;
}

/* vertical blank status (IDirectDraw::GetVerticalBlankStatus) */
/* 0x5508f0 */
int ddraw_get_vblank_status(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    int status = 0;

    COM1(CP(0), 0x44, &status);
    return status;
}

/* WaitForVerticalBlank: end == 2 waits for the end of the blank (BLOCKEND 4), else for its start (BLOCKBEGIN 1) */
/* 0x550920 */
int ddraw_wait_vblank(int *ctx, int end)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);

    if (end == 2)
        return COM2(CP(0), 0x58, 4, 0);
    return COM2(CP(0), 0x58, 1, 0);
}

/* push the dirty palette range [lo, hi] (words at 0x430/0x432) to the DirectDraw palette (8 bit modes only) */
/* 0x550960 */
void ddraw_flush_palette(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);

    if (CP(0x24) != NULL && CI(0x1c) <= 8) {
        int lo = (short)CW(0x430);
        int hi = (short)CW(0x432);
        int count = hi - lo + 1;

        if (lo < 0x100 && count > 0) {
            char *entries = (char *)c + 0x30 + lo * 4;

            COM4(CP(0x24), 0x18, 0, lo, count, entries);                /* SetEntries */
            if (CB(0x461) == 0)
                COM4(CP(0x24), 0x10, 0, 0, 0x100, entries);             /* GetEntries (original reads 256 entries at the offset buffer) */
        }
        CW(0x432) = 0xffff;
        CW(0x430) = 0x0100;
    }
}

/* the palette as 256 ARGB values (alpha ff); zeros when there is no palette */
/* 0x5509f0 */
void ddraw_get_palette_argb(int *ctx, unsigned int *out)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    unsigned char pal[0x400];
    int i;

    if (CP(0x24) == NULL) {
        memclear(out, 0x400);
        return;
    }
    memset(pal, 0, sizeof pal);
    COM4(CP(0x24), 0x10, 0, 0, 0x100, pal);                 /* GetEntries */
    for (i = 0; i < 0x100; i++)
        out[i] = 0xff000000u | ((unsigned int)pal[i * 4] << 16) | ((unsigned int)pal[i * 4 + 1] << 8) | pal[i * 4 + 2];
}

/* lock `surf` for drawing: takes the graphics lock (kept until ddraw_unlock_surface), records the lock, and points the
   video window `image` at the locked memory; returns 1 (0 when the lock failed) */
/* 0x550a80 */
int ddraw_lock_surface(int *ctx, int *surf, int *image)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    unsigned int desc[27];
    int rc;

    if (surf != NULL && surf == CP(0x43c))
        return 1;
    if (CP(0x43c) != NULL)
        ddraw_unlock_surface(c);
    if (surf == NULL) {
        DAT_005c398c = 0;
        return 1;
    }
    CS_ENTER_IAT(g_thread_create_cs);
    if (CB(0x461) != 0 && (vid_is_window_ready() == 0 || sdlp_window_minimized() != 0))
        rc = 0xeacbad;
    else
        rc = ddraw_lock_with_restore(c, surf, (int *)desc);
    DAT_005c4388 = TICKS_IAT();
    if (rc != 0) {
        DAT_005c437c = -1;
        if (DAT_005c4384 != 0)
            DAT_005c4384 = 0;
        CP(0x440) = NULL;
        CP(0x43c) = NULL;
        CB(0x444) = 0;
        CS_LEAVE_IAT(g_thread_create_cs);
        DAT_005c398c = 1;
        return 0;
    }
    if (DAT_005c4384 == 0)
        DAT_005c4384 = 1;
    CP(0x43c) = surf;
    CP(0x440) = DESC_SURFACE(desc);
    CB(0x444) = CB(0x466) != 0 ? (unsigned char)(desc[26] & 0x4000) : 0;
    if (image != NULL) {
        unsigned int pitch = desc[4];
        char *base = (char *)DESC_SURFACE(desc);

        if (CB(0x461) == 0 && surf == CP(0x448))
            base = (char *)DESC_SURFACE(desc) + (CI(0x46c) * pitch + (desc[0x54 / 4] >> 3) * CI(0x468));
        vidwnd_set_buffer((unsigned int *)image, pitch, base);
    }
    DAT_005c398c = 0;
    return 1;
}

/* unlock the locked surface, record the lock duration (0x5c437c last, 0x5c4380 longest) and release the graphics lock */
/* 0x550c30 */
void ddraw_unlock_surface(int *ctx)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);
    int dur;

    if (CP(0x43c) == NULL) {
        DAT_005c398c = 0;
        return;
    }
    COM1(CP(0x43c), 0x80, CP(0x440));                       /* Unlock */
    CP(0x43c) = NULL;
    CP(0x440) = NULL;
    CB(0x444) = 0;
    dur = TICKS_IAT() - DAT_005c4388;
    DAT_005c437c = dur;
    if (dur > DAT_005c4380)
        DAT_005c4380 = dur;
    CS_LEAVE_IAT(g_thread_create_cs);
    DAT_005c398c = 0;
}

/* unlock and lock again the locked surface (under the lock cycle), checking that the memory did not move;
   returns 1 on success, 0 when the relock failed (then the lock state is cleared and the error callback runs) */
/* 0x550cd0 */
int ddraw_relock_surface(int *ctx)
{
    int *c = ctx;
    unsigned int desc[27];
    int *surf;
    int dur;

    surf = CP(0x43c);
    if (surf == NULL)
        return 1;
    COM1(surf, 0x80, CP(0x440));                            /* Unlock */
    dur = TICKS_IAT() - DAT_005c4388;
    DAT_005c437c = dur;
    if (dur > DAT_005c4380)
        DAT_005c4380 = dur;
    CS_LEAVE_IAT(g_thread_create_cs);
    CS_ENTER_IAT(g_thread_create_cs);
    DAT_005c4388 = TICKS_IAT();
    if (ddraw_lock_with_restore(c, surf, (int *)desc) == 0) {
        if (DESC_SURFACE(desc) == CP(0x440)) {
            CP(0x43c) = surf;
            CB(0x444) = CB(0x466) != 0 ? (unsigned char)(desc[26] & 0x4000) : 0;
            return 1;
        }
        COM1(surf, 0x80, DESC_SURFACE(desc));
    }
    CB(0x444) = 0;
    CP(0x440) = NULL;
    CP(0x43c) = NULL;
    CS_LEAVE_IAT(g_thread_create_cs);
    DAT_005c437c = 0;
    gfx_set_surface(g_dummy_surf);
    return 0;
}

/* Original quirk: ddraw_lock_with_restore returns 0 on success, so this returns 0 when the lock worked (and leaves the
   surface locked) and unlocks + returns 1 when the lock FAILED */
/* 0x550df0 */
int ddraw_surface_is_lockable(int *surf)
{
    unsigned int desc[27];

    if (ddraw_lock_with_restore(NULL, surf, (int *)desc) == 0)
        return 0;
    COM1(surf, 0x80, DESC_SURFACE(desc));
    return 1;
}

/* create a DirectDraw surface (primary when backbuffers > 0 or flags 0x200/0x400, else offscreen in the memory selected
   by mem_kind), probe it with a lock, set its palette and a source colour key (0 for >8 bpp, 255 for 8 bpp);
   returns the surface or 0. unused is ECX (the caller's ctx[0x1c], never read). */
/* 0x550e30 */
int *ddraw_create_surface(int *ctx, int width, int height, int unused, int backbuffers, int mem_kind, unsigned int flags, void *palette)
{
    int *c = ctx;
    unsigned int desc[27];
    unsigned int ckey[2];
    int *surf = NULL;
    void *dd = CP(0);
    int hr, lockrc;

    memclear(desc, 0x6c);
    desc[0] = 0x6c;
    desc[1] = 1;
    if (backbuffers > 0) {
        desc[5] = backbuffers;
        flags |= 0x18;
        desc[1] = 0x21;
    }
    if ((flags & 0x200) == 0 && (flags & 0x400) == 0) {
        desc[1] |= 6;
        desc[2] = height;
        desc[3] = width;
        if (mem_kind == 0) {
            desc[1] |= 0x1000;
            desc[18] = 0x20;
            COM1(CP(0x448), 0x54, &desc[18]);               /* GetPixelFormat of the primary */
        }
    }
    desc[26] = flags;
    hr = COM3(dd, 0x18, desc, &surf, 0) & 0xffff;           /* CreateSurface */
    if (hr != 0)
        return NULL;
    if (surf == NULL)
        return NULL;
    CS_ENTER_IAT(g_thread_create_cs);
    lockrc = ddraw_lock_with_restore(NULL, surf, (int *)desc);
    if (lockrc == 0)
        COM1(surf, 0x80, DESC_SURFACE(desc));                          /* Unlock */
    CS_LEAVE_IAT(g_thread_create_cs);
    if (lockrc != 0 && CB(0x463) == 0) {
        COM0(surf, 8);                                      /* Release */
        return NULL;
    }
    desc[0] = 0x6c;
    COM1(surf, 0x58, desc);                                 /* GetSurfaceDesc */
    desc[18] = 0x20;
    COM1(surf, 0x54, &desc[18]);                            /* GetPixelFormat (into the pixel format of desc) */
    if (desc[21] > 8) {
        ckey[1] = 0;
        ckey[0] = 0;
    } else {
        ckey[1] = 0xff;
        ckey[0] = 0xff;
        if (palette != NULL)
            COM1(surf, 0x7c, palette);                      /* SetPalette */
    }
    COM2(surf, 0x74, 8, ckey);                              /* SetColorKey(DDCKEY_SRCBLT) */
    return surf;
}

/* release a surface; the locked one is unlocked first */
/* 0x551040 */
void ddraw_release_surface(int *ctx, int *surf)
{
    int *c = ctx ? ctx : (int *)(g_main_ctx);

    if (surf == CP(0x43c))
        ddraw_unlock_surface(c);
    COM0(surf, 8);
}

/* 0x551070 */
int ddraw_surface_is_lost(int *surf)
{
    return COM0(surf, 0x60);
}

/* IDirectDrawSurface::GetAttachedSurface with the given DDSCAPS dword */
static int *attached_surface(int *surf, unsigned int caps)
{
    int *res = NULL;
    unsigned int cp[1];

    cp[0] = caps;
    COM2(surf, 0x30, cp, &res);
    return res;
}

/* 0x551080 */
int *ddraw_get_back_buffer(int *surf)
{
    return attached_surface(surf, 4);
}

/* 0x5510b0 */
int *ddraw_get_attached_caps2(int *surf)
{
    return attached_surface(surf, 2);
}

/* 0x5510e0 */
int *ddraw_get_attached_caps20000(int *surf)
{
    return attached_surface(surf, 0x20000);
}

/* Original bug: the masked HRESULT is compared with the full DDERR_WASSTILLDRAWING, so this calls GetBltStatus once */
/* 0x551110 */
void ddraw_wait_blt_done(int *surf)
{
    while ((COM1(surf, 0x34, 2) & 0xffff) == 0x8876021c)
        ;
}

/* GetSurfaceDesc into width/height/bpp (bpp = popcount of the masks for 16 bpp) /pitch/pointer; all zero on failure */
/* 0x551130 */
void ddraw_get_surface_desc(int *surf, int *width, int *height, int *bpp, int *pitch, void **ptr)
{
    unsigned int desc[27];

    memset(desc, 0, sizeof desc);
    desc[0] = 0x6c;
    if ((COM1(surf, 0x58, desc) & 0xffff) != 0) {
        if (width != NULL) *width = 0;
        if (height != NULL) *height = 0;
        if (bpp != NULL) *bpp = 0;
        if (pitch != NULL) *pitch = 0;
        if (ptr != NULL) *ptr = NULL;
        return;
    }
    if (width != NULL) *width = desc[3];
    if (height != NULL) *height = desc[2];
    if (pitch != NULL) *pitch = desc[4];
    if (ptr != NULL) *ptr = DESC_SURFACE(desc);
    if (bpp != NULL) {
        if (desc[0x54 / 4] == 0x10)
            *bpp = ddraw_count_mask_bits(desc[0x58 / 4]) + ddraw_count_mask_bits(desc[0x5c / 4]) +
                   ddraw_count_mask_bits(desc[0x60 / 4]);
        else
            *bpp = (unsigned char)desc[0x54 / 4];
    }
}

/* QueryInterface(IID 0x5c96e0), call vtable slot 0x94 of the interface with 0, Release it */
/* 0x551220 */
void ddraw_surface_call_0x94(int *surf)
{
    int *iface = NULL;

    COM2(surf, 0, &DAT_005c96e0, &iface);
    if (iface != NULL) {
        COM1(iface, 0x94, 0);
        COM0(iface, 8);
    }
}

/* same with vtable slot 0x98 */
/* 0x551260 */
void ddraw_surface_call_0x98(int *surf)
{
    int *iface = NULL;

    COM2(surf, 0, &DAT_005c96e0, &iface);
    if (iface != NULL) {
        COM1(iface, 0x98, 0);
        COM0(iface, 8);
    }
}

/* colour-fill the rect (x, y, w, h) of a surface (DDBLT_COLORFILL | DDBLT_WAIT); returns 1 on success */
/* 0x5512a0 */
int ddraw_fill_surface(int *surf, int x, int y, int w, int h, unsigned int color)
{
    unsigned int fx[25];
    int rc[4];

    memset(fx, 0, sizeof fx);
    fx[0] = 0x64;
    rc[0] = x;
    rc[1] = y;
    rc[2] = x + w;
    rc[3] = y + h;
    fx[0x50 / 4] = color;
    ddraw_offset_rect_to_client(surf, rc);
    if ((COM5(surf, 0x14, rc, 0, 0, 0x01000400, fx) & 0xffff) != 0)
        return 0;
    return 1;
}

/* Blt from src rect (sx, sy, sw, sh) of `src` to dst rect (dx, dy, dw, dh) of `dst` (the original takes the
   source as its first argument); flags: 1 mirror, 2 mirror, 3 both (rotate 180), 4 / 8 fx bits, 0x10 colour key.
   Returns 1 on success. */
/* 0x551320 */
int ddraw_blt(int *src, int sx, int sy, int sw, int sh, int *dst, int dx, int dy, int dw, int dh, unsigned int flags)
{
    int srect[4], drect[4];
    unsigned int fx[25];
    unsigned int fxflags = 0, bltflags = 0x01000000;
    unsigned int *fxp = NULL;

    srect[0] = sx;
    srect[1] = sy;
    srect[2] = sx + sw;
    srect[3] = sy + sh;
    drect[0] = dx;
    drect[1] = dy;
    drect[2] = dx + dw;
    drect[3] = dy + dh;
    if ((flags & 3) == 3)
        fxflags = 0x20;
    else if (flags & 2)
        fxflags = 0x10;
    else if (flags & 1)
        fxflags = 0x40;
    if (flags & 4)
        fxflags |= 2;
    if (flags & 8)
        fxflags |= 4;
    if (flags & 0x10)
        bltflags |= 0x8000;
    if (fxflags != 0) {
        memclear(fx, 0x64);
        bltflags |= 0x800;
        fx[0] = 0x64;
        fx[1] = fxflags;
        fxp = fx;
    }
    ddraw_offset_rect_to_client(src, srect);
    ddraw_offset_rect_to_client(dst, drect);
    if ((COM5(dst, 0x14, drect, src, srect, bltflags, fxp) & 0xffff) != 0)
        return 0;
    return 1;
}

/* DirectDrawEnumerate callback (stdcall): calls cb(guid or the default GUID, description, name) with cb = context */
typedef int (*enum_cb_fn)(void *, char *, char *);
/* 0x551490 */
int __stdcall ddraw_enum_drivers_callback(void *guid, char *desc, char *name, enum_cb_fn cb)
{
    int dflt[4] = {0, 0, 0, 0};     /* the default GUID: the 16 zero bytes at 0x54f3b0 (spec R06 T05) */

    cb(guid != NULL ? guid : dflt, desc, name);
    return 1;
}

/* EnumDisplayModes callback (stdcall): ORs the bpp class of each mode into 0x9e94f4 (8,15,16,24,32 -> 1,2,4,8,0x10)
   and, when the context has a mode table with room, stores the mode; returns 0 to stop when the table is full */
/* 0x5514d0 */
int __stdcall ddraw_enum_modes_callback(void *desc, void *ctx)
{
    unsigned char *d = (unsigned char *)desc;
    int *c = (int *)ctx;
    unsigned int bpp;

    if (*(int *)(d + 0x54) == 0x10)
        bpp = ddraw_count_mask_bits(*(unsigned int *)(d + 0x58)) + ddraw_count_mask_bits(*(unsigned int *)(d + 0x5c)) +
              ddraw_count_mask_bits(*(unsigned int *)(d + 0x60));
    else
        bpp = d[0x54];
    switch (bpp) {
    case 8:  DAT_009e94f4 |= 0x01; break;
    case 15: DAT_009e94f4 |= 0x02; break;
    case 16: DAT_009e94f4 |= 0x04; break;
    case 24: DAT_009e94f4 |= 0x08; break;
    case 32: DAT_009e94f4 |= 0x10; break;
    }
    if (c == NULL)
        return 1;
    if (CP(0x10) != NULL) {
        if (DAT_009e94f0 >= CI(8))
            return 0;
        ddraw_store_mode_entry(c, DAT_009e94f0, desc, 0);
    }
    DAT_009e94f0++;
    return 1;
}

/* spec R06 T05: the WM_DESTROY handler (0x54e210, the tail of win_on_activateapp; was
   assembly): returns 0 */
/* 0x54e210 */
int __stdcall win_on_destroy(void *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    return 0;
}
