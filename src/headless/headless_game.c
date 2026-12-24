/* headless_game.c: the game side of the headless mode (src/headless/headless.c), compiled like the game code (nfs4.h,
   data by name). Only in the headless build (HEADLESS=1 bash tools/build.sh). */
#include "nfs4.h"
#include "headless.h"
#include "sdl_plat.h"

/* the import slots the headless runtime replaces (order of enum hl_slot in headless.h) */
void **hl_slot_addr(int slot)
{
    switch (slot) {
    case HL_ShowWindow:           return (void **)&IAT_ShowWindow;
    case HL_SetForegroundWindow:  return (void **)&IAT_SetForegroundWindow;
    case HL_SetActiveWindow:      return (void **)&IAT_SetActiveWindow;
    case HL_SetWindowPos:         return (void **)&IAT_SetWindowPos;
    case HL_CreateWindowExA:      return (void **)&IAT_CreateWindowExA;
    case HL_GetAsyncKeyState:     return (void **)&IAT_GetAsyncKeyState;
    case HL_SetCursorPos:         return (void **)&IAT_SetCursorPos;
    case HL_SetWindowsHookExA:    return (void **)&IAT_SetWindowsHookExA;
    case HL_UnhookWindowsHookEx:  return (void **)&IAT_UnhookWindowsHookEx;
    case HL_SystemParametersInfoA: return (void **)&IAT_SystemParametersInfoA;
    case HL_SwapMouseButton:      return (void **)&IAT_SwapMouseButton;
    case HL_MessageBoxA:          return (void **)&sdly_hook_msgbox; /* spec R03 T09 */
    /* the SDL build's own INI (src/platform/sdl_ini.c), through its hooks (spec R03 T06) */
    case HL_GetPrivateProfileIntA: return (void **)&sdlp_hook_ini_int;
    case HL_GetPrivateProfileStringA: return (void **)&sdlp_hook_ini_str;
    case HL_DirectInputCreateA:   return (void **)&IAT_DirectInputCreateA;
    case HL_GetModuleHandleA:     return (void **)&IAT_GetModuleHandleA;    /* spec R03b T07 */
    case HL_DispatchMessageA:     return (void **)&IAT_DispatchMessageA;
    /* the SDL build's clock goes through the platform's hooks, shaped as the Win32 calls (spec R03 T05) */
    case HL_GetTickCount:         return (void **)&sdlp_hook_ticks;
    case HL_SeedTicks:            return (void **)&sdlp_hook_seed;
    case HL_GetLocalTime:         return (void **)&sdlp_hook_local_time;
    case HL_TimerStart:           return (void **)&sdlp_hook_timer_start;
    case HL_TimerStop:            return (void **)&sdlp_hook_timer_stop;
    case HL_timeSetEvent:         return NULL;
    case HL_timeKillEvent:        return NULL;
    case HL_LeaveCriticalSection: return (void **)&sdlt_hook_cs_leave;
    case HL_CreateFileA:          return (void **)&sdlf_hook_open;   /* fio's opens (spec R03 T07) */
    }
    return NULL;
}

/* sound off unless asked for: the state the game is in when snd_init fails (audio_init_system, seg015), so no sound
   driver is ever started. With sound, seg217 loads the null sound driver of headless.c (SND_DLL_*). */
void hl_game_setup(int sound)
{
    if (sound)
        return;
    ae_enabled = 0;
    g_audio_ok_b = 0;
}

/* NFS4H_MMX=0 (headless.c, at the sound driver's caps, before mixer_init picks its kernels): the CPU's MMX flag
   (seg218, CPUID edx bit 23) cleared, so the non-MMX code (mixer float kernels, seg365 mixer_select_kernels; bcopy
   and gfx_draw from then on) runs and the safety net covers it too */
void hl_game_set_mmx(int on)
{
    *(unsigned int *)&g_mmx_flag = (unsigned int)on;
}

/* deterministic clock (headless.c): the aio workers (seg325) have serviceable work queued: a channel whose pending
   list (under its lock) holds a request of a priority it serves. The request in flight is counted apart
   (HL_AIO_BEGIN/END). Layout as seg325's AioChannel/AioRequest, seg293's AsyncReader and seg411's list (count, -,
   head; R09b: the list's pointers and the node links by ELIST_SLOT / ELINK (D34); the thread record PSIZE(ThreadRec)). */
typedef struct HlAioCh { int active, thread[PSIZE(ThreadRec) / 4]; void *cur; int pending[7],
                         done[7]; void *work_event, *cs, *ready_event; unsigned int gen; int level; } HlAioCh;
typedef struct HlAioReq { void *next; unsigned int id; unsigned int type; unsigned char flags, pad0d[3];
                          signed char status; unsigned char priority; } HlAioReq;      /* the head of an AioRequest */
typedef struct HlAsyncReader { void *event; int quit; unsigned int file; int offset, size; void *self, *cur;
                               int free_list[7], done_list[7],
                               cb_list[7], pending_list[7]; } HlAsyncReader;
#define HL_ASYNC_PENDING() (((HlAsyncReader *)*(char **)&g_async_reader)->pending_list[0])   /* its count */
int hl_game_aio_queued(void)
{
    HlAioCh *chs = *(HlAioCh **)&g_aio_channels;
    int i, lockv, busy = 0;
    unsigned char *node;

    /* the async file reader of seg293 (g_async_reader: pending_list at +0x70, its count first) */
    if (*(char **)&g_async_reader != NULL && HL_ASYNC_PENDING() > 0)
        return 1;
    if (chs == NULL)
        return 0;
    for (i = 0; i < 0x20 && !busy; i++) {
        if (chs[i].active == 0)
            continue;
        /* always under the lock, and the popped request (cur) counts too: the worker pops the request and only
           then counts it in flight (HL_AIO_BEGIN), both under this lock; a count read without it fell in between,
           and the clock moved on with a read still running (spec A01 T03) */
        lockv = elist_lock(chs[i].pending);
        if (chs[i].cur != NULL)
            busy = 1;
        for (node = (unsigned char *)ELIST_SLOT(chs[i].pending, 2); node != NULL && !busy; node = (unsigned char *)ELINK(node))
            if ((int)((HlAioReq *)node)->priority <= chs[i].level) {
                busy = 1;
                break;
            }
        elist_unlock(chs[i].pending, lockv);
    }
    return busy;
}

/* probe of spec A01: the active aio channels, read without a lock (it is read when something already went wrong,
   and a lock held by a stuck thread must not stop the dump); numbers only, headless.c formats them (no libc of the
   game here). Returns the channel count; *async_pend = the async reader's queue (-1 without it). */
int hl_game_aio_info(HlAioInfo *out, int max, int *async_pend)
{
    HlAioCh *chs = *(HlAioCh **)&g_aio_channels;
    unsigned char *cur;
    int i, n = 0;

    *async_pend = *(char **)&g_async_reader != NULL ? HL_ASYNC_PENDING() : -1;
    if (chs == NULL)
        return 0;
    for (i = 0; i < 0x20 && n < max; i++) {
        if (chs[i].active == 0)
            continue;
        cur = (unsigned char *)chs[i].cur;
        out[n].ch = i;
        out[n].cur = cur != NULL;
        out[n].type = cur != NULL ? (int)((HlAioReq *)cur)->type : 0;
        out[n].status = cur != NULL ? ((HlAioReq *)cur)->status : 0;
        out[n].pri = cur != NULL ? ((HlAioReq *)cur)->priority : 0;
        out[n].id = cur != NULL ? ((HlAioReq *)cur)->id : 0;
        out[n].pend = chs[i].pending[0];
        out[n].done = chs[i].done[0];
        out[n].level = chs[i].level;
        n++;
    }
    return n;
}

/* the race's random seed (g_rand_seed: the tick count when the frontend starts, seg103; the race reseeds its
   generator with it, seg153): the record mode writes it, the replay sets it back (script command seed), so the
   AI of a recorded race runs as it did */
int hl_game_rand_seed(void)
{
    return *(int *)&g_rand_seed;
}

void hl_game_set_rand_seed(int seed)
{
    *(int *)&g_rand_seed = seed;
}

/* enters (on != 0) or leaves the sound engine's critical section (seg217 snd_serve_locked holds it around the
   driver's serve), when there is one: from here, with the game's own calls (src/include/platform/plat_sys.h), because in
   the SDL build it is an SDL mutex (spec R03 T04) */
void hl_game_snd_lock(int on)
{
    void *cs = *(void **)&g_snd_cs;

    if (cs == NULL)
        return;
    if (on)
        CS_ENTER_IAT(cs);
    else
        CS_LEAVE_IAT(cs);
}

void *hl_game_hwnd(void)
{
    return *(void **)&g_hwnd;            /* a pointer in an int of the data block (slots.tsv) */
}

/* g_playback_mode (seg141): 0/1 the race records, 2/3 a replay plays back (spec A02: the replay after a race) */
int hl_game_playback(void)
{
    return g_playback_mode;
}

int hl_game_ticks(void)
{
    return g_ticks;
}

/* the frontend state for the monitor (headless.c): current screen, selected entry and that entry's kind, codelink
   and help text. Read from another thread without locking, only for the log; the text is formatted on the Open
   Watcom side (the game's own C library is not for other threads). */
void hl_game_menu_state(HlMenuState *m)
{
    MenuScreen *s = g_menu_current_screen;
    MenuEntryHeader *h;

    m->last_key = g_last_key;
    m->rep_key = DAT_0072b5cc;
    m->kbd_pending = g_kbd_head != g_kbd_tail;
    m->ui = g_ui_active ? g_ui_mode : 0;
    /* ui_handle_key takes keys only once the dialog has faded in */
    m->ui_ready = g_ui_active && (g_fe_alt_render_mode != 0 || (int)g_ui_alpha >= 0xff);
    /* the dialog: its first message line, the focused button and its text */
    m->ui_sel = -1;
    m->ui_text = m->ui_msg = NULL;
    if (g_ui_active) {
        m->ui_sel = g_ui_selected_button;
        if (g_ui_button_texts != NULL && m->ui_sel >= 0 && m->ui_sel < g_ui_button_count)
            m->ui_text = g_ui_button_texts[m->ui_sel];
        if (*(const char ***)&g_ui_msg_strs != 0 && g_ui_msg_count > 0)
            m->ui_msg = **(const char ***)&g_ui_msg_strs;
    }
    m->screen = NULL;
    m->sel = -1;
    m->kind = -1;
    m->link = m->help = NULL;
    if (s == NULL || s->name == NULL)
        return;
    m->screen = s->name;
    m->sel = s->selected;
    if (m->sel < 0 || m->sel >= 100 || s->first_entry + m->sel >= 2000)
        return;
    h = &g_menu_entries[s->first_entry + m->sel].hdr;
    m->kind = h->kind;
    m->link = PFIELD(MenuEntryHeader, h, codelink);
    m->help = PFIELD(MenuEntryHeader, h, help);
}

/* spec A09 T02, the script's focus and click (headless.c): the entry of the current frontend screen that target
   names, the prefix of a name of its codelink (a list of names: "escape done" is done too), #index or >screen (the
   screen a button leads to: the nextmenu of a button, the name menu_run's case 5 reads,
   fewid_get_entry_icon_name); the mouse goes where the arrows put it
   (menu_set_mouse_to_selected_entry), so that the menu's own hover (menu_pick_hover_entry) selects it. Called by
   the script thread while the main thread waits in the clock. Returns the entry's index, or -1 when there is no
   such entry (or no screen), -2 when it is not selectable, -3 when a dialog is up (the hover is off then). */
static int hl_name_starts(const char *s, const char *prefix, int whole)
{
    int a, b;

    if (s == NULL)
        return 0;
    for (; *prefix != 0; s++, prefix++) {
        a = (unsigned char)*s;
        b = (unsigned char)*prefix;
        if (a >= 'A' && a <= 'Z')
            a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z')
            b += 'a' - 'A';
        if (a != b)
            return 0;
    }
    return !whole || *s == 0;
}

/* a name of the list (blank-separated, as ui_str_list_contains reads it) starts with prefix */
static int hl_list_has(const char *list, const char *prefix)
{
    if (list == NULL)
        return 0;
    while (*list != 0) {
        while (*list == ' ')
            list++;
        if (*list != 0 && hl_name_starts(list, prefix, 0))
            return 1;
        while (*list != 0 && *list != ' ')
            list++;
    }
    return 0;
}

int hl_game_menu_focus(const char *target)
{
    MenuScreen *s = g_menu_current_screen;
    MenuEntry *e;
    int i, idx = -1;

    if (s == NULL || s->name == NULL)
        return -1;
    if (g_ui_active)
        return -3;
    for (i = 0; s->first_entry + i < 2000 && g_menu_entries[s->first_entry + i].hdr.kind != 0; i++) {
        e = &g_menu_entries[s->first_entry + i];
        if (target[0] == '#') {
            if (i == atoi(target + 1))
                idx = i;
        } else if (target[0] == '>') {
            if (hl_name_starts(fewid_get_entry_icon_name(e), target + 1, 1))
                idx = i;
        } else if (hl_list_has(PFIELD(MenuEntryHeader, &e->hdr, codelink), target)) {
            idx = i;
        }
        if (idx >= 0)
            break;
    }
    if (idx < 0)
        return -1;
    if (menu_entry_is_selectable(idx, s) == 0)
        return -2;
    e = &g_menu_entries[s->first_entry + idx];
    mouse_set_position(0, e->hdr.rect_x + (e->hdr.rect_w * 3) / 4, e->hdr.rect_y + e->hdr.rect_h / 2);
    return idx;
}

/* spec A09 T02, the script's answer: the mouse on button n of the dialog that is up, where ui_set_mouse_to_button
   puts it, so that the dialog's own hover (ui_hit_test_buttons) selects it. 0, or -1 when there is no button n, -2
   when it is disabled, -3 when no dialog is up, -4 when the dialog has no buttons: only the modes 1, 3, 4 and 5 (menu,
   input, buttons, list: ui_update) take their focused button from the mouse; the others (2, the message box) do not
   set g_ui_button_count, which would be the previous dialog's (spec A09 review 1). */
int hl_game_ui_focus(int n)
{
    if (!g_ui_active)
        return -3;
    if (g_ui_mode != 1 && g_ui_mode != 3 && g_ui_mode != 4 && g_ui_mode != 5)
        return -4;
    if (n < 0 || n >= g_ui_button_count)
        return -1;
    if (ui_button_enabled(n) == 0)
        return -2;
    ui_set_mouse_to_button(n);
    return 0;
}

/* the race state for the monitor: simulation ticks run, race over, and the player's car (g_cars[0]) */
void hl_game_race_state(HlRaceState *r)
{
    Car *c = &g_cars[0];

    r->sim_tick = g_net_time;
    r->race_over = g_race_over;
    r->lap = c->lap;
    r->node = c->track_pos.node;
    r->speed = c->speed_xz;
    r->x = c->pos[0];
    r->z = c->pos[2];
    r->track_ini = (const char *)&DAT_00825830;      /* seg106's SKY_INI_FILE */
    r->weather = g_weather_kind;
}

/* the cars of the race for the trace (channel C): g_car_ptrs_all, which carsetup_register_car fills with every car
   (racers, AI, cops, traffic), g_all_car_count of them */
int hl_game_cars(HlCarState *out, int max)
{
    int i, n = g_all_car_count;
    Car *c;

    if (n < 0)
        n = 0;
    if (n > 16)
        n = 16;
    if (n > max)
        n = max;
    for (i = 0; i < n; i++) {
        c = g_car_ptrs_all[i];
        if (c == NULL) {
            out[i].id = -1;
            continue;
        }
        out[i].id = c->car_id;
        out[i].lap = c->lap;
        out[i].node = c->track_pos.node;
        out[i].place = c->place;
        out[i].state = c->race_state;
        out[i].speed = c->speed_xz;
        out[i].x = c->pos[0];
        out[i].y = c->pos[1];
        out[i].z = c->pos[2];
    }
    return n;
}

/* deterministic clock (headless.c): a key of the script straight into the game's keyboard handlers (seg271), as
   win_wndproc would call them, on the thread that runs the script step while the main thread waits in the clock;
   the WM_CHAR of a key down as the window thread's TranslateMessage would make it (not in raw mode, not for keys
   with an extended code) */
int __stdcall win_on_char(void *ctx, void *hwnd, int msg, unsigned int wparam, unsigned int lparam, int *result);
int __stdcall win_on_keydown(void *ctx, void *hwnd, int msg, int wparam, unsigned int lparam, int *result);
int __stdcall win_on_keyup(void *ctx, void *hwnd, int msg, int wparam, unsigned int lparam, int *result);

void hl_game_key(int vk, unsigned int lparam, int up, int ch)
{
    int r = 0;
    void *ctx = (void *)&g_com_obj;               /* g_main_ctx of seg271: the window context */

    if (up) {
        win_on_keyup(ctx, *(void **)&g_hwnd, 0x101, vk, lparam, &r);
        return;
    }
    win_on_keydown(ctx, *(void **)&g_hwnd, 0x100, vk, lparam, &r);
    if (ch != 0 && g_kbd_raw_mode == 0 && kbd_vk_to_extended_code(0x100, (unsigned int)vk) == 0)
        win_on_char(ctx, *(void **)&g_hwnd, 0x102, (unsigned int)ch, lparam, &r);
}

/* deterministic clock (headless.c): one tick of timer_thread_main (seg216), done by the thread that waits for it,
   while the timer runs (timer_start) and is not paused; ms = virtual milliseconds since the previous tick */
typedef void (*hl_vfn)(void);
void hl_game_clock_tick(int ms)
{
    static int acc;
    int i;

    if (g_running == 0 || g_timer_pause_count != 0)
        return;
    g_ticks++;
    g_ms_count++;
    acc += ms * 0x4a9;
    if (acc > 0xffff) {
        g_pit_accum += acc >> 16;
        acc &= 0xffff;
    }
    for (i = 0; i < 8; i++)
        if (((hl_vfn *)&g_tickreg)[i] != 0)
            ((hl_vfn *)&g_tickreg)[i]();
}

/* the debugging session in the window (spec A14), stopped: the timer thread of seg216 gets no ticks */
void hl_game_timer_pause(int on)
{
    if (on)
        g_timer_pause_count++;
    else
        timer_dec_pause();
}

/* the force feedback probe (spec R05 T03, NFS4H_FFB_PROBE, headless.c): with no control bound to the fake pad,
   ffb_find_player_car_for_device leaves g_ffb_car at 0 and no effect plays; point it at the player's car once the
   race has its cars (the clock thread, between two ticks of the game) */
void hl_game_ffb_probe(void)
{
    static int said = -2;

    if (g_ffb_dev != -1 && *(Car **)&g_ffb_car == 0 && g_all_car_count > 0 && g_car_ptrs_all[0] != NULL) {
        *(Car **)&g_ffb_car = g_car_ptrs_all[0];
        hl_ffb_note(g_ffb_dev, 1);
    } else if (said != g_ffb_dev) {
        hl_ffb_note(g_ffb_dev, 0);
    }
    said = g_ffb_dev;
}
