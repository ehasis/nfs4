/* seg430: display module (screen_*): shutdown, fatal-error minimize hook and the display mode setup. */
#include "nfs4.h"
#include "sdl_plat.h"

typedef int (__stdcall *iat2_fn)(int, int);

typedef int (__stdcall *setvideomode_fn)(int, int, int);
#define THRASH_SETVIDEOMODE ((setvideomode_fn)p_THRASH_setvideomode)


/* release the display: unlock surfaces, shut THRASH and the window down, clear the state */
/* 0x573d50 */
void screen_shutdown_display(void)
{
    if (g_vid_state == 0)
        return;
    screen_release_surface(NULL);
    thrash_shutdown_ex(1);
    g_vid_state = 0;
    g_abort_cb2 = NULL;
}

/* hook called on a fatal error: from the main thread shut the display down, otherwise minimize the window.
   Returns the graphics lock (still entered, the process is dying) or 0. */
/* 0x573d80 */
void *screen_fatal_minimize(void)
{
    void *cs = NULL;
    intptr_t hwnd;              /* g_hwnd, a pointer word of the mirror (R09b T09: was int) */

    if (thread_is_current(0)) {
        screen_shutdown_display();
        return cs;
    }
    if (g_thread_create_cs == NULL)
        return cs;
    CS_ENTER_IAT(g_thread_create_cs);
    hwnd = g_hwnd;
    cs = g_thread_create_cs;
    if (hwnd == 0)
        return cs;
    sdlp_window_minimize();
    return cs;
}

/* open the display (once) and select the video mode; 0 and -1 stand for the default sizes */
/* 0x573de0 */
int screen_set_display_mode(int w, int h, unsigned int bpp)
{
    int mode;

    if (w == 0)
        w = 0x280;
    else if (w == -1)
        w = 0x400;
    if (h == 0)
        h = 0x1e0;
    else if (h == -1)
        h = 0x300;
    if (bpp == 0 || bpp == 0xffffffff || bpp == 0xf)
        bpp = 0x10;
    thrash_set_display_size(w, h, bpp);
    if (g_vid_state == 0) {
        if (thrash_init(((*(unsigned char *)&g_config) & 1) == 0) == 0)
            return 0;
        plat_register_exit_handler((void *)(uintptr_t)screen_shutdown_display);
        g_abort_cb2 = (void *)(uintptr_t)screen_fatal_minimize;
    }
    mode = thrash_find_display_mode(w, h, bpp, 2, 1);
    if (mode == 0) {
        if (h == 0x1f6)
            mode = 0x11;
        else if (h == 0x336)
            mode = 0x12;
        else
            mode = 1;
    } else if (h == 0x1f6)
        mode = 0x11;
    else if (h == 0x336)
        mode = 0x12;
    THRASH_SETVIDEOMODE(mode, 2, 1);
    if (DAT_005c44d4 != NULL)
        rowtbl_release(DAT_005c44d4);
    if (DAT_005c44d8 != NULL)
        rowtbl_release(DAT_005c44d8);
    DAT_005c44d4 = NULL;
    DAT_005c44d8 = NULL;
    if (g_tbl_a != NULL)
        rowtbl_release(g_tbl_a);
    if (g_tbl_b != NULL)
        rowtbl_release(g_tbl_b);
    g_tbl_a = NULL;
    g_tbl_b = NULL;
    if (g_page_surf != NULL) {
        surf_free(g_page_surf);
        g_page_surf = NULL;
    }
    g_vid_state = 1;
    screen_init_surface_from_window(1, NULL, (&g_vidwnd_static_a));
    if (1 < g_num_pages)
        screen_init_surface_from_window(2, NULL, (&g_vidwnd_static_b));
    g_disp_w = DAT_005c44ac;
    g_disp_h = DAT_005c44b0;
    (*(unsigned int *)&g_default_bpp) = DAT_005c44c4;
    REG_FLUSH_IAT(0x80000000);   /* RegFlushKey(HKEY_CLASSES_ROOT): R03 T01 */
    return 1;
}
