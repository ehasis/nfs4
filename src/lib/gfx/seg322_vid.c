/* seg322: video library core: the handlers of the two video window messages (0x464 init / 0x465 set mode, run on the window
   thread), the request/wait handshake with that thread, display mode selection, config flag decoding, init/shutdown,
   the mode list queries and vid_set_mode. */
#include "nfs4.h"
#include "sdl_plat.h"

typedef int (__stdcall *iat1_fn)(int);
typedef int (__stdcall *iat2_fn)(int, int);

/* window message table (seg271), stdcall: no prototype/thunk is generated for it, call it by address */
typedef int (__stdcall *win_msg_set_fn)(int, void *);
int __stdcall win_msg_handler_set(int, void *);
#define win_msg_handler_set(m, h) ((win_msg_set_fn)(uintptr_t)win_msg_handler_set)((m), (h))

typedef void (*set_mode_hook_fn)(int, int, int);
typedef void (*void_hook_fn)(void);

#define MAIN_CTX          ((int *)&g_com_obj)                      /* default DirectDraw/window context */
#define CTX_HWND(c)       (*(void **)PSLOT_DATA((char *)(c) + 0x458))   /* the context is in the data block */
#define CTX_FULLSCREEN(c) (*(unsigned char *)((char *)(c) + 0x461))
#define ERRSTR            ((char *)&DAT_005aa7c0)    /* error text pointer stored for the requester (an empty string) */


/* handler of window message 0x464: (re)create the DirectDraw object for the context and list the display modes */
/* 0x55b8a0 */
int __stdcall vid_on_msg_init(int *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    *result = 0;
    if (ctx == 0)
        ctx = MAIN_CTX;
    if (vid_is_window_ready()) {
        if (*(int **)PSLOT_DATA(ctx) != 0)      /* ctx word 0: the DirectDraw object */
            ddraw_shutdown(ctx);
        if (ddraw_init(ctx) != 0) {
            if (ddraw_enum_display_modes(ctx) != 0)
                g_req_error = NULL;
        }
        g_req_status = 0;
        return 1;
    }
    if (CTX_HWND(ctx) != 0) {
        sdlp_window_show(1);                    /* R03 T10: SW_RESTORE + SetForegroundWindow */
        sdlp_window_raise();
    }
    g_req_status = -1;
    return 1;
}

/* handler of window message 0x465: lparam = mode index (-2 = only release the surfaces, -1 = windowed/desktop) */
/* 0x55b940 */
int __stdcall vid_on_msg_setmode(int *ctx, void *hwnd, int msg, int wparam, int lparam, int *result)
{
    int r;

    *result = 0;
    if (ctx == 0)
        ctx = MAIN_CTX;
    if (vid_is_window_ready() == 0) {
        g_req_status = -1;
        return 1;
    }
    ddraw_release_surfaces(ctx);
    if (lparam == -2) {
        g_req_error = NULL;
        g_req_status = 0;
        return 1;
    }
    r = ddraw_set_display_mode(ctx, lparam);
    if (r == -1) {
        g_req_error = ERRSTR;
        g_req_status = -1;
        return 1;
    }
    if (r == 0) {
        g_req_error = ERRSTR;
        g_req_status = 0;
        return 1;
    }
    if (ddraw_create_surfaces(ctx) != 0) {
        g_req_error = NULL;
        g_req_status = 0;
        return 1;
    }
    if (g_req_error != NULL) {
        g_req_status = 0;
        return 1;
    }
    g_req_error = ERRSTR;
    g_req_status = -1;
    return 1;
}

/* post message `msg` (lparam = param) to the window thread and wait (servicing timers) until the handler cleared the
   status; on status -1 (window lost focus) wait, refocus and post again. Returns the error text (0 = success). */
/* 0x55ba70 */
char *vid_send_request_wait(int msg, int param)
{
    g_req_status = 1;
    g_req_error = ERRSTR;
    gfx_reset_surface();
    if (win_post_msg(msg, param, 0, 0) != 0) {
        while (g_req_status != 0) {
            thread_sleep(1);
            if (thread_is_current(0) != 0)
                timer_dispatch(0);
            if (g_req_status < 0) {
                thread_sleep(100);
                if (vid_is_window_ready() != 0) {
                    g_req_status = 1;
                    sdlp_window_raise();
                    win_post_msg(msg, param, 0, 0);
                }
            }
        }
    }
    return g_req_error;
}

/* exit/deactivate handler: on the main thread shut the video down, else minimise the window (the critical section is
   entered and never left: original behaviour). Returns the critical section pointer the original leaves in EAX. */
/* 0x55bb30 */
void *vid_deactivate_window(void)
{
    void *cs = NULL;
    void *hwnd;

    if (thread_is_current(0) != 0) {
        vid_shutdown();
        return NULL;
    }
    if (g_thread_create_cs != NULL) {
        CS_ENTER_IAT(g_thread_create_cs);
        hwnd = *(void **)&g_hwnd;
        cs = g_thread_create_cs;
        if (hwnd != 0)
            sdlp_window_minimize();             /* R03 T10: SW_MINIMIZE */
    }
    return cs;
}

/* choose the display mode of ctx that best matches the requested size/depth (smallest wider mode with the same bpp,
   not yet marked bad), ask the window thread to set it; relaxes size (-200) and depth (8 bit) when nothing fits.
   Returns 1 on success. */
/* 0x55bb90 */
int vid_select_display_mode(void *ctx)
{
    unsigned char *c = (unsigned char *)ctx;
    unsigned int width, height, bpp;
    unsigned int best_diff;
    unsigned char *ent;
    int result = 0;
    int best, i;

    if (CTX_FULLSCREEN(c) == 0) {
        result = (vid_send_request_wait(0x465, -1) == NULL) ? 1 : 0;
        return result;
    }
    height = *(unsigned int *)(c + 0x18);
    bpp = *(unsigned int *)(c + 0x1c);
    width = *(unsigned int *)(c + 0x14);
    while (result == 0) {
        best_diff = 100000;
        best = *(int *)(c + 8);
        ent = *(unsigned char **)PSLOT_DATA(c + 0x10);       /* c: MAIN_CTX, in the data block */
        for (i = 0; i < *(int *)(c + 8); i++, ent += 0x14) {
            if (ent[0x12] == bpp && (ent[0xf] & 0x80) == 0 && width <= *(unsigned int *)ent &&
                height <= *(unsigned int *)(ent + 4) && *(unsigned int *)ent - width < best_diff) {
                best = i;
                best_diff = *(unsigned int *)ent - width;
            }
        }
        if (best < *(int *)(c + 8)) {
            result = (vid_send_request_wait(0x465, best) == NULL) ? 1 : 0;
            if (result == 0)
                (*(unsigned char **)PSLOT_DATA(c + 0x10))[best * 0x14 + 0xf] |= 0x80;     /* mark this mode as failing */
        } else if (width > 0x140) {
            height -= 200;
            width -= 200;
        } else if (bpp != 8) {
            height = *(unsigned int *)(c + 0x18);
            bpp = 8;
            width = *(unsigned int *)(c + 0x14);
        } else {
            result = (vid_send_request_wait(0x465, -1) == NULL) ? 1 : 0;
            return result;
        }
    }
    return result;
}

/* decode the config bit flags (DAT_005c3934) into the state bytes; first call also registers vid_shutdown as exit handler.
   Returns 1 when the fullscreen flag changed. */
/* 0x55bcf0 */
int vid_apply_config_flags(void)
{
    unsigned char cfg = (unsigned char)g_config;
    unsigned char old = g_fullscreen;

    g_fullscreen = (cfg & 1) ? 1 : 0;
    if (cfg & 0x10) {
        DAT_009eda85 = 0;
        DAT_009eda84 = 0;
        DAT_009edab2 = 1;
        DAT_009eda87 = 2;
        DAT_009edab7 = 2;
        DAT_009eda86 = 0;
    } else {
        DAT_009eda86 = (cfg & 8) ? 1 : 0;
        DAT_009eda85 = (cfg & 2) ? 1 : 0;
        DAT_009eda84 = (cfg & 4) ? 1 : 0;
        DAT_009edab2 = 0;
        DAT_009eda87 = (unsigned char)g_num_pages;
        if ((g_config & 0x40) != 0 || DAT_009eda86 != 0)
            DAT_009edab7 = 1;
        else
            DAT_009edab7 = DAT_009eda87;   /* the asm stores the byte just loaded in AL */
    }
    DAT_009ed670 = (*(int *)&g_heap_default_flags);
    if (g_vid_state != 7) {
        rowtbl_init();
        plat_register_exit_handler((void *)(uintptr_t)vid_shutdown);
        g_vid_state = 7;
        g_abort_cb2 = (void *)(uintptr_t)vid_deactivate_window;
    }
    gfx_reset_surface();
    return old != g_fullscreen;
}

/* copy the current video state back into the config words */
/* 0x55be30 */
void vid_save_state_to_config(void)
{
    int flags;

    g_default_bpp = g_bpp_byte;
    flags = (DAT_009edaa0 != 0) ? 1 : 0;
    flags += (DAT_009edaa4 != 0) ? 1 : 0;
    g_disp_w = DAT_009ed664;
    g_disp_h = DAT_009ed668;
    DAT_005c393c = DAT_009ed65c;
    g_view_w = g_disp_w - g_clip_x;
    g_view_h = g_disp_h - g_clip_y;
    DAT_005c5a18 = DAT_009edab7;
    DAT_005c5a1c = g_flag_ab6;
    g_num_pages = flags;
    gfx_reset_surface();
}

/* register the 0x464/0x465 handlers; when the main context is empty (or force) create the window and ask the window
   thread to initialise DirectDraw; set the default palette. Returns 1 on success. */
/* 0x55bed0 */
int vid_init_display(int force)
{
    char *err = NULL;
    int noctx = ((*(int **)PSLOT_DATA(MAIN_CTX)) == 0);
    int reinit = (noctx || force != 0);

    win_msg_handler_set(0x464, (void *)(uintptr_t)vid_on_msg_init);
    win_msg_handler_set(0x465, (void *)(uintptr_t)vid_on_msg_setmode);
    if (noctx && g_fullscreen != 0) {
        if (DAT_009ed664 == 0)
            DAT_009ed664 = 640;
        if (DAT_009ed668 == 0)
            DAT_009ed668 = 480;
    }
    if (reinit) {
        if (win_init(DAT_009ed664, DAT_009ed668, g_fullscreen) == 0) {
            err = (char *)&DAT_005aa7d4;
        } else {
            err = vid_send_request_wait(0x464, 0);
            sdlp_window_raise();
        }
    }
    if (noctx)
        vid_set_palette_conv(0, 0x100, (void *)&DAT_005c5a28);
    if (err != NULL)
        return 0;
    return 1;
}

/* shut the window thread down and initialise again with the saved mode index */
/* 0x55bfe0 */
int vid_reinit(void)
{
    int mode = DAT_009ed65c;

    win_shutdown();
    return vid_ensure_init(mode);
}

/* 0x55c000 */
int vid_return_one(void)
{
    return 1;
}

/* exit handler: backend hook if present, else tear down the window/surfaces/row tables */
/* 0x55c010 */
void vid_shutdown(void)
{
    unsigned int *surf;

    gfx_reset_surface();
    if ((*(void_hook_fn *)&g_hook_shutdown) != NULL) {
        (*(void_hook_fn *)&g_hook_shutdown)();
        return;
    }
    if (g_hwnd != 0)
        win_shutdown();
    if (g_vid_state == 7) {
        surf = g_dummy_surf;
        if (surf != NULL) {
            surf_free(surf);
            g_dummy_surf = NULL;
        }
        rowtbl_free();
        g_vid_state = 0;
        g_abort_cb2 = NULL;
    }
}

/* number of display modes (initialises the video library first when needed) */
/* 0x55c080 */
int vid_get_mode_count(void)
{
    if ((*(int **)PSLOT_DATA(MAIN_CTX)) == 0)
        vid_ensure_init(-1);
    return DAT_009ed658;
}

/* fill out[0..4] = width, height, bpp, image format, flag bits for mode idx (-1 = the current windowed mode); 1 on success */
/* 0x55c0a0 */
int vid_get_mode_info(int idx, unsigned int *out)
{
    unsigned char *e;

    if ((*(int **)PSLOT_DATA(MAIN_CTX)) == 0)
        vid_ensure_init(-1);
    memclear(out, 0x14);
    if (idx >= 0 && idx < DAT_009ed658) {
        e = (*(unsigned char * *)&g_mode_table) + idx * 0x14;
        out[0] = *(unsigned int *)e;
        out[1] = *(unsigned int *)(e + 4);
        out[2] = e[0x13];
        out[3] = img_format_for_bpp(e[0x12]);
        out[4] |= ((e[0xc] & 0x08) != 0) << 1;
        out[4] |= ((e[0xc] & 0x04) != 0) << 2;
        out[4] |= ((e[0xc] & 0x10) != 0) << 3;
        out[4] |= ((e[0xc] & 0x02) != 0) << 4;
        out[4] |= ((e[0xd] & 0x08) != 0) << 11;
        if (out[4] & 4)
            return 1;
        out[4] |= ((e[0xd] & 0x04) != 0) << 5;
        out[4] |= ((e[0xc] & 0x40) != 0) << 6;
        out[4] |= ((e[0xc] & 0x80) != 0) << 7;
        out[4] |= ((e[0xd] & 0x01) != 0) << 8;
        out[4] |= ((e[0xd] & 0x02) != 0) << 9;
        out[4] |= ((e[0xc] & 0x20) != 0) << 10;
        return 1;
    }
    if (idx == -1 && g_fullscreen == 0) {
        out[0] = DAT_009ed664;
        out[1] = DAT_009ed668;
        out[2] = g_bpp_byte;
        out[3] = DAT_005c44c5;
        out[4] = (out[4] & ~2u) | ((g_flag_ab6 & 1) << 1);
        out[4] = (out[4] & ~4u) | ((g_flag_ab3 & 1) << 2);
        out[4] = (out[4] & ~8u) | (((DAT_009edab7 > 1 && DAT_009edab4 != 0)) << 3);
        return 1;
    }
    return 0;
}

/* apply the config, init the display and ask for display mode mode_idx (-1 when out of range); 1 when the library is up */
/* 0x55c450 */
int vid_ensure_init(int mode_idx)
{
    int ok;

    if (vid_init_display(vid_apply_config_flags()) == 0) {
        g_vid_state = 0;
        return 0;
    }
    if (mode_idx < 0 || mode_idx >= DAT_009ed658)
        mode_idx = -1;
    ok = (vid_send_request_wait(0x465, mode_idx) == NULL) ? 1 : 0;
    vid_save_state_to_config();
    if (g_vid_state == 7 && ok != 0)
        return 1;
    return 0;
}

/* set the video mode (0 = default 640x480, -1 = 1024x768, bpp 0/-1/15 = 16); a backend hook takes over; on failure
   retries once with the 0x80 config flag */
/* 0x55c4b0 */
void vid_set_mode(int w, int h, int bpp)
{
    unsigned int cfg = g_config;
    int forced, ok;

    if ((*(set_mode_hook_fn *)&g_hook_set_mode) != NULL) {
        (*(set_mode_hook_fn *)&g_hook_set_mode)(w, h, bpp);
        return;
    }
    if (w == 0)
        w = 640;
    else if (w == -1)
        w = 1024;
    if (h == 0)
        h = 480;
    else if (h == -1)
        h = 768;
    if (bpp == 0 || bpp == -1 || bpp == 15)
        bpp = 16;
    for (;;) {
        g_config = cfg;
        forced = vid_apply_config_flags();
        DAT_009ed664 = w;
        DAT_009ed668 = h;
        g_cur_bpp = bpp;
        g_bpp_byte = (unsigned char)bpp;
        if (vid_init_display(forced) == 0) {
            g_vid_state = 0;
            return;
        }
        ok = vid_select_display_mode((void *)(MAIN_CTX));
        if (ok != 0) {
            vid_save_state_to_config();
            return;
        }
        cfg = g_config;
        if ((cfg & 0x80) == 0) {
            cfg |= 0x80;
            continue;
        }
        g_vid_state = 0;
        return;
    }
}

/* ask DirectDraw for its caps (initialising the library first when needed): returns the video memory total reported
   through the first out value, 0 on failure */
/* 0x55c5b0 */
int vid_call_ddraw_after_init(int *mode_mask, int *flag)
{
    int total = 0;

    if ((*(int **)PSLOT_DATA(MAIN_CTX)) == 0)
        vid_ensure_init(-1);
    if (g_vid_state == 0)
        return 0;
    if (ddraw_get_caps((int *)(MAIN_CTX), &total, NULL, flag, mode_mask) == 0)
        return 0;
    return total;
}
