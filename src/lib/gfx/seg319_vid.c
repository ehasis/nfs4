/* seg319: video library state accessors (flags, counters, window-ready test, screen size) and the
   single-instance check of the game (named mutex + FindWindow). */
#include "nfs4.h"
#include "sdl_plat.h"

typedef int (__stdcall *iat0_fn)(void);
typedef int (__stdcall *iat1_fn)(int);
typedef int (__stdcall *iat2_fn)(int, int);
typedef int (__stdcall *iat3_fn)(int, int, int);

#define g_main_ctx        (uintptr_t)&g_com_obj                       /* default DirectDraw/window context */

/* counter bumped by the video code */
/* 0x55af80 */
void vid_inc_counter(void)
{
    g_vid_counter++;
}

/* 1 if a DirectDraw state word is set */
/* 0x55af90 */
int vid_has_ddraw_state(void)
{
    if (g_ddraw_locked != 0 || g_lock_flag != 0)
        return 1;
    return 0;
}

/* 0x55afb0 */
int vid_get_flag_ab3(void)
{
    return g_flag_ab3;
}

/* 0x55aff0 */
int vid_get_flag_ab6(void)
{
    return g_flag_ab6;
}

/* refresh the display surface: without backend hook relock the main context, else save/reset/restore the window state */
/* 0x55b000 */
int vid_update_hooked_or_ddraw(void)
{
    unsigned int state[2 * PSIZE(SoftSurf) / 4];   /* vidwnd_save_state: two SoftSurf (R09b) */

    if (DAT_005c44a4 != 0) {
        if ((*(void **)&g_hook_update) == 0)
            return ddraw_relock_surface(&g_com_obj);
        vidwnd_save_state(state);
        gfx_reset_surface();
        vidwnd_restore_state(state);
    }
    return 1;
}

/* 1 when the app is active and the window exists */
/* 0x55b040 */
int vid_is_window_ready(void)
{
    if (g_app_active != 0 && g_hwnd != 0)
        return 1;
    return 0;
}

/* rect[0]=screen width, rect[1]=screen height, rect[2]=0 */
/* 0x55b070 */
void vid_get_screen_size(int *rect)
{
    sdlp_desktop_size(&rect[0], &rect[1]);      /* R03 T10 */
    rect[2] = 0;
}

/* create the named mutex (name defaults to the remembered one, else argv[0]); if it already existed bring the other
   window to the front and (when configured) exit. Returns 1 if another instance runs and we continue, else 0 */
/* 0x55b0a0 */
int plat_check_single_instance(char *name)
{

    if ((*(char * *)&g_mutex_name) == NULL) {
        if (name == NULL)
            (*(char * *)&g_mutex_name) = g_argv[0];
        else
            (*(char * *)&g_mutex_name) = name;
    }
    if (name == NULL)
        name = (*(char * *)&g_mutex_name);
    {   /* spec R03 T09: the platform's named mutex; the window of the other instance is not looked for (D8: an SDL
           window has no class named after the exe, FindWindowA would not find it) */
        int existed;

        *(void **)&g_mutex = sdlw_mutex_create(name, 1, &existed);   /* g_mutex (int in the data block): the mutex handle */
        if (!existed)
            return 0;
    }
    if (g_exit_if_running != 0) {
        plat_exit();
        return 0;
    }
    return 1;
}
