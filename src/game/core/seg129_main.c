/* seg129: main_*: startup/shutdown glue of nfs4.exe (CD autoplay registry tweak, subsystem init/shutdown,
   resource load/unload, one race/session, running mutex, option defaults, exit handler).
   game_main (the game's main) and main_run_app_loop drop the original's C++ exception frames, which have no
   reachable catch. main_init_error_mode calls the Modern Patch ini reader through plat_ini.h. */
#include "nfs4.h"
#include "quickrace.h"
#include "sdl_plat.h"
#include <string.h>
#include "plat_ini.h"
/* spec R06 (D2): the two SEH guards of seg042 could return from their except block with EBX/ESI/EDI as the exception
   dispatcher left them; in the DLL a shim kept the registers, in the static build the calls here save them. Since
   spec R08a T06 the guard's longjmp gives them back (src/platform/sdl_win32.c), so no pragma keeps them (until spec R08c,
   Open Watcom's #pragma aux did) */
#include <stdio.h>

/* naked pushad shim in seg134 (keeps every register): no generated prototype */
void platform_read_ini_affinity_and_nomovies(void);

/* x87 control word around the front end (as in seg134): the menus run with the control word saved at start-up
   (0x821564), the game with precision and rounding bits cleared (0x821560) */

typedef int (__stdcall *t_i1_fn)(int);
typedef int (__stdcall *t_i2_fn)(int, int);
typedef int (__stdcall *t_i0_fn)(void);

/* Win32 imports go through the game's import table (__stdcall) */
typedef int   (__stdcall *RegOpenKeyExA_fn)(unsigned int, const char *, unsigned int, unsigned int, void *);
typedef int   (__stdcall *RegQueryValueExA_fn)(void *, const char *, void *, void *, void *, void *);
typedef int   (__stdcall *RegSetValueExA_fn)(void *, const char *, unsigned int, unsigned int, const void *, unsigned int);
typedef int   (__stdcall *RegKey_fn)(void *);
typedef void *(__stdcall *CreateMutexA_fn)(void *, int, const char *);
typedef void *(__stdcall *OpenMutexA_fn)(unsigned int, int, const char *);
typedef int   (__stdcall *CloseHandle_fn)(void *);
typedef unsigned int (__stdcall *SetErrorMode_fn)(unsigned int);

/* CD autoplay registry tweak */
#define HKEY_LOCAL_MACHINE_    0x80000002u
#define KEY_ALL_ACCESS_        0xf003fu

/* misc globals */

/* game/session state */

/* progress bar weights (floats, summed progressively) */
#define PW(i)  (*(float *)((char *)&g_p0 + 4 * (i)))

/* typedef for stdcall THRASH entry points */
typedef int (__stdcall *t_window_fn)(int);

/* disables the AudioCD autoplay in the registry (saves the old state) */
/* 0x4f7160 */
void main_disable_audiocd_autoplay(void)
{
    char buf[8];
    unsigned int len = 5;
    void *key = NULL;

    g_cd_mixer_volume = (int)audio_get_cd_mixer_volume();
    (void)buf; (void)len; (void)key;
    g_autoplay_changed = 0;                     /* spec R03 T09 (D10): the CD autoplay is not touched */
    return;
}

/* restores the CD volume and the AudioCD autoplay registry value */
/* 0x4f7240 */
void main_restore_audiocd_autoplay(void)
{
    char val[8];
    unsigned int len;
    void *key = NULL;

    *(int *)val = *(int *)(&g_autoplay_saved);
    val[4] = (&g_autoplay_saved)[4];
    len = 5;
    audio_set_cd_mixer_volume(g_cd_mixer_volume);
    (void)key;                                  /* spec R03 T09 (D10): nothing to restore */
}

/* 0x4f72d0 */
void main_init_subsystems(void)
{
    platform_init();
    rframe_init();
    main_disable_audiocd_autoplay();
}

/* 0x4f72f0 */
void main_shutdown_subsystems(void)
{
    main_restore_audiocd_autoplay();
    if (g_audio_cd_open != 0)
        audio_close_cd();
    rframe_shutdown();
    platform_shutdown();
}

/* 0x4f7320 */
void main_free_game_resources(void)
{
    replay_reset_buffers();
    sim_reset_race();
    world_reset_state(0);
    camera_init_all();
}

/* polls the ESC key during loading; returns 1 (and sets the abort flag) when aborted */
/* 0x4f7340 */
int main_poll_load_abort(void)
{
    if (g_net == 2 || g_conntype <= 1 || g_net_abort == 0) {
        if (!input_get_key_state(1))
            return 0;
        if (g_net != 2 && g_conntype > 1)
            g_net_abort = 1;
    }
    g_load_abort = 1;
    loadscr_draw_status_text();
    return 1;
}

/* sequential loader with progress bar; returns 1 when aborted */
/* 0x4f73b0 */
int main_load_game_resources(void)
{
    int x, y, w, h;

    render_setstate(0xd, 1);
    DAT_005bef98 = gfxopt_get_current_mode_id();
    screen_set_video_mode(DAT_005bef98);
    screen_setup_view_rects();
    screen_get_clip_rect(&x, &y, &w, &h);
    dinput_set_mouse_bounds(0, 0, w, h);
    loadscr_show_slide();
    hud_load_font();
    ghost_reset_buffers();
    loadscr_draw_progress_bar(PW(0));
    kbd_flush_queue();
    gamedata_init_input_after_load();
    main_poll_load_abort();
    if (g_load_abort != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1));
    main_poll_load_abort();
    if (g_load_abort != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2));
    texture_init_sfx_textures();
    main_poll_load_abort();
    if (g_load_abort != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3));
    if (loadstg2_run_final_load_stage() != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4));
    weather_load_textures();
    main_poll_load_abort();
    if (g_load_abort != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4) + PW(5));
    if (carsetup_load_all() != 0 || quickrace_failed())     /* spec A13: --node */
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4) + PW(5) + PW(6));
    copter_init_all();
    prop_init_all();
    main_poll_load_abort();
    if (g_load_abort != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4) + PW(5) + PW(6) + PW(7));
    camera_init_all();

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4) + PW(5) + PW(6) + PW(7) + PW(8));
    rframe_load_modules();
    main_poll_load_abort();
    if (g_load_abort != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4) + PW(5) + PW(6) + PW(7) + PW(8) + PW(9));
    if (loadstg_run_race_load_stage() != 0)
        return 1;

    loadscr_draw_progress_bar(PW(0) + PW(1) + PW(2) + PW(3) + PW(4) + PW(5) + PW(6) + PW(7) + PW(8) + PW(9) +
                              PW(10) + PW(11) + PW(12));
    return 0;
}

/* tears down the loaded race (render/THRASH windows, sim, sky, track); full != 0 also shows the loading image */
/* 0x4f7720 */
void main_unload_game_resources(int full)
{
    racesnd_shutdown_race_audio();
    screen_set_video_mode(DAT_005bef9c);
    screen_apply_view((int *)&DAT_008539d0, 0x3c, 0);
    screen_set_clip_from_rect(&DAT_008539d0);   /* takes the address of the view rect */
    (*(unsigned int *)&g_k_depth_scale) = 0x3f800000;
    (*(unsigned int *)&g_k_depth_bias) = 0;
    dinput_set_mouse_bounds(0, 0, 0x280, 0x1e0);
    render_setstate(3, 0);
    ((t_window_fn)p_THRASH_window)(2);
    thrashed_clear_window();
    ((t_window_fn)p_THRASH_window)(1);
    thrashed_clear_window();
    ((t_window_fn)p_THRASH_window)(0);
    if (full != 0)
        loadscr_show_named_image();
    rframe_unload_modules_b();
    tick_stop_timer();
    gamedata_unload_noop();
    sim_free_game_resources();
    sky_unload();
    world_unload_track();
}

/* runs one race/session: backs up the session globals, loads, loops sim_main_loop while the restart flag is set,
   unloads; returns the next app state (0xa quit, 0xb frontend, 0xc post-game menu) */
/* 0x4f77e0 */
int main_run_game_session(int mode, int flag)
{
    int backup_a[0x629];
    int backup_b[0x3c7];
    int full;

    memcpy(backup_a, (void *)&g_backup_hdr, sizeof backup_a);
    g_load_abort = 0;
    rand_set_seed((*(int *)&g_rand_seed));
    if (g_net != 2 && g_loaded_flag != 1)
        game_build_grid();
    g_fe_alt_render_mode = 1;
    g_load_abort = (short)main_load_game_resources();   /* cwde in the original */
    if (g_load_abort != 0) {
        g_fe_alt_render_mode = 0;
        main_unload_game_resources(1);
        memcpy((void *)&g_backup_hdr, backup_a, sizeof backup_a);
        if (g_conntype > 1 && g_d6518 != 0) {
            g_net_abort2 = 1;
            return 0xb;
        }
        if (flag != 0) {
            game_load_config_file();
            replay_nop();
        }
        if (mode != 0)
            return 0xc;
        return 0xb;
    }
    if (mode == 1) {
        mode = 0;
        g_853b38 = 0;
    } else {
        g_853b38 = 2;
    }
    while (g_sim_restart != 0) {
        g_sim_restart = 0;
        main_free_game_resources();
        timer_dispatch(0);
        racesnd_start_race_music();
        inpsync_reset_queues();
        sim_main_loop();
    }
    g_fe_alt_render_mode = 0;
    if (g_853b40 != 0)
        g_net = 0;
    if (g_853b38 != 1 && flag == 0 && g_conntype > 1 &&
        (g_net_abort != 0 || g_d6518 == 0)) {
        g_853b38 = 2;
        full = 1;
    } else {
        full = g_853b38 != 1;
    }
    main_unload_game_resources(full);
    if (flag == 0 && (g_853b38 == 0 || g_trackmode == 4) && g_853b40 == 0)
        fe_process_race_results();
    if (flag != 0) {
        memcpy(backup_b, (void *)&g_lang, sizeof backup_b);
        game_load_config_file();
        memcpy((void *)&g_lang, backup_b, sizeof backup_b);
        replay_nop();
    }
    if (g_trackmode == 4)
        results_delete_pending_tier();
    switch ((unsigned int)g_853b38) {
    case 0:
        if (g_trackmode != 4)
            return 0xc;
        return 0xb;
    case 1:
        return 0xa;
    default:
        return 0xb;
    }
}

/* creates the "NFS4_RUNNING_MUTEX" mutex */
/* 0x4f7a20 */
void main_create_running_mutex(void)
{
    g_main_thread_h = sdlw_mutex_create(&DAT_0059a5a8, 0, NULL);  /* spec R03 T09: the platform's (Win32 part) */
}

/* returns 1 when the mutex already exists (another instance runs) */
/* 0x4f7a38 */
int main_is_already_running(void)
{
    return sdlw_mutex_exists(&DAT_0059a5a8);
}

/* [NFS4] NoErrorReporting: exc_set_error_mode_guarded() and SetErrorMode(SEM_NOGPFAULTERRORBOX); then sets 0x5c39a0
   (Modern Patch asm, read through plat_ini.h) */
/* 0x4f7a60 */
void main_init_error_mode(void)
{
    if (re_ini_get_int(&g_ini_nfs4, &DAT_0059a744, 0) != 0) {
        exc_set_error_mode_guarded();
        sdlw_no_error_box();                    /* spec R03 T12 (D4) */
    }
    g_dbg_output = 1;
}

/* 0x4f7b80 */
void main_nop_a(void)
{
}

/* default option values (only when the defaults flag is set) */
/* 0x4f7b90 */
void main_reset_option_defaults(void)
{
    if (g_quit_type != 0) {
        memset(((char *)&DAT_005b4742), 0, 0x12);
        DAT_005b31d4 = 0;
        DAT_005b44fe = 0;
        DAT_005b4502 = 0;
        DAT_005b44e6 = 0;
        DAT_005b4546 = 0;
        DAT_005b4748 = 1;
        DAT_005b4728 = 0;
        g_s_slot_tbl = 1;
        DAT_005b45a2 = 1;
        DAT_005b45a4 = 0;
        DAT_005b4568 = 0;
        DAT_005b456a = 0;
        DAT_005b456c = 1;
        DAT_005b44e4 = 1;
        DAT_005b4500 = 0;
        DAT_005b4504 = 1;
        DAT_005b4544 = 1;
    }
}

/* default option values, loads the text table and installs the mouse hook (only when the defaults flag is set) */
/* 0x4f7c50 */
void main_reset_options_and_load_text(void)
{
    if (g_quit_type != 0) {
        DAT_00689fc4 = 0;
        DAT_005b2ea8 = 0;
        DAT_0068a02e = 0;
        g_enable_list0 = 1;
        DAT_005b3092 = 0;
        DAT_005b3094 = 0;
        DAT_005b3096 = 0;
        DAT_005b3098 = 1;
        g_cardb_enable_list1 = 1;
        text_load(g_lang);
        (*(void **)&g_mouse_cb) = (void *)mouse_add_button_flags;   /* mouse_add_button_flags */
        game_init_video_options();
    }
}

/* 0x4f7cd0 */
void main_nop_b(void)
{
}

/* picks the text ids (0x2d9..0x2e0) of the device/variant-specific menu strings */
/* 0x4f7ce0 */
void main_select_device_text_ids(void)
{
    if (platform_is_variant_0() != 0) return;
    if (platform_is_variant_1() != 0) return;
    if (platform_is_variant_2() != 0) return;
    if (platform_is_variant_7() != 0) return;
    if (platform_is_variant_4() != 0)
        DAT_00825db4 = 1;
    if (platform_is_variant_5() != 0)
        DAT_00825db0 = 1;
    if (platform_is_variant_6() != 0) {
        DAT_00825dac = 1;
    } else if (DAT_00825dac == 0) {
        if (DAT_00825db0 == 0)
            return;
        DAT_005b4632 = 0x2de;
        DAT_005b4638 = 0x2df;
        DAT_005b463c = 0x2e0;
        DAT_005b462e = 0x2dd;
        return;
    }
    DAT_005b4632 = 0x2da;
    DAT_005b4638 = 0x2db;
    DAT_005b463c = 0x2dc;
    DAT_005b462e = 0x2d9;
}

/* the game's main (named game_main here: the DLL and the test exe have their own main). The original also
   registers a C++ exception frame (handler 0x559824, table 0x5ab700) without any try block: nothing in C. */
/* 0x4f7de0 */
int game_main(int argc, char **argv)
{
    if (main_parse_command_line(argc, argv) == 0)               /* first since spec A13: no window, no message box */
        return quickrace_exit_code();
    if (main_is_already_running() != 0) {
        if (quickrace_wanted()) {                               /* spec A13: nobody may be there to close a box */
            quickrace_error("the game is already running");
            return 2;
        }
        main_show_error_and_exit(&DAT_0059a5bc);
    } else {
        main_create_running_mutex();
        plat_register_exit_handler((void *)(uintptr_t)main_atexit_open_url);     /* main_atexit_open_url (EDX = 0x1f unused) */
        platform_init_ini_path(0);                                  /* keeps EAX; its argument is not read */
        platform_read_ini_affinity_and_nomovies();
        main_init_error_mode();
        exc_call_guarded((void *)(uintptr_t)main_run_app_loop);             /* main_run_app_loop under the crash handler */
        fflush((FILE *)NFS4_STDOUT);
    }
    return quickrace_exit_code();
}

/* MessageBoxA(NULL, msg, "Need For Speed 4", MB_OK|MB_ICONSTOP|MB_TOPMOST...) then plat_exit */
/* 0x4f8000 */
void main_show_error_and_exit(char *msg)
{
    MSGBOX_IAT(NULL, msg, &DAT_005bd070, 0x51010);
    plat_exit();
}

/* the application: start-up (options, language, car database, subsystems), then the state loop until state 10:
   11 front end, 12 post-race menu, 7 race session after a menu choice, 6 race session (restart), anything else
   back to the front end; then the shutdown. The original wraps the body in a C++ try { } catch (...) (Watcom
   _setjmp-based); the game never throws a C++ exception (only the runtime's unexpected() does), so the catch is
   dead code and is not reproduced. */
/* 0x4f8040 */
void main_run_app_loop(void)
{
    int next = 11, race = 0, from_race = 0;

    main_reset_option_defaults();
    main_nop_a();
    lang_read_setting();
    g_loc_info = 0;
    DAT_008287e8 = 0;
    DAT_008287e4 = 1;
    DAT_008287e0 = 2;
    if (cdb_init() == 0) {
        platform_fatal_msgbox(0, 3);            /* EAX is the 0 returned by cdb_init */
        return;
    }
    main_init_subsystems();
    main_reset_options_and_load_text();
    main_nop_b();
    main_select_device_text_ids();
    if (quickrace_wanted()) {                   /* spec A13: --race starts in the race, not in the front end */
        cc_fpu_restore(((short *)&g_cw_saved));
        next = quickrace_start();
        cc_fpu_game_cw(((short *)&g_cw_cur));
    }
    while (next != 10) {
        fe_key_flush_set(13);
        switch (next) {
        case 11:
            cc_fpu_restore(((short *)&g_cw_saved));
            next = game_run_frontend(from_race);
            from_race = 0;
            race = 0;
            cc_fpu_game_cw(((short *)&g_cw_cur));
            break;
        case 12:
            cc_fpu_restore(((short *)&g_cw_saved));
            next = game_run_postgame_menu();
            from_race = 0;
            race = 1;
            cc_fpu_game_cw(((short *)&g_cw_cur));
            break;
        case 7:
            next = main_run_game_session(race, 1);
            from_race = 1;
            race = 2;
            break;
        case 6:
            next = main_run_game_session(race, 0);
            from_race = 0;
            race = 2;
            if (quickrace_exits())              /* spec A13 */
                next = 10;
            break;
        default:
            next = 11;
            break;
        }
    }
    cdb_close_all_files();
    cardb_purge_user_car_dirs();
    textsys_free_table();
    ((t_i1_fn)p_THRASH_window)(2);
    ((int (__stdcall *)(int, intptr_t))p_THRASH_setstate)(3, 0);
    ((t_i0_fn)p_THRASH_clearwindow)();
    ((t_i0_fn)p_THRASH_pageflip)();
    async_shutdown();
    audio_noop_e();
    cardb_free_all_cars();
    main_shutdown_subsystems();
}

/* exit handler registered by main: closes the mutex and opens the web page chosen in g_exit_url_choice
   (or spawns the patch restart command for 4) */
/* 0x4f82a0 */
void main_atexit_open_url(void)
{
    char *cmd, *p1, *p2;

    sdlw_mutex_close(g_main_thread_h);
    g_main_thread_h = NULL;
    switch (g_exit_url_choice) {
    case 1:
        url_shell_open(&DAT_0059a669);
        return;
    case 2:
        url_shell_open(&DAT_0059a685);
        return;
    case 3:
        url_shell_open(&DAT_0059a6a2);
        return;
    case 4:
        cmd = patchui_get_restart_cmdline();
        p1 = patchui_get_patch_path();
        p2 = patchui_get_patch_path();
        rt_spawn_va(1, p2, p1, cmd, 0);
        return;
    }
}
