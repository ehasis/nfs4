/* seg153: race simulation driver (sim_*): race init/reset, per-tick update, pause/exit handling, main loop. */
#include "nfs4.h"
#include "quickrace.h"
#include <stdio.h>
#include <string.h>
#include "plat_win32.h"
#define Sleep(ms) thread_sleep(ms)      /* R03 T03: the platform's sleep (seg191), not Win32 */

/* ---- simulation state (0x853b..) ---- */

/* ---- game settings / mode (0x7c3c04.., 0x7c4b..) ---- */

/* unnamed original functions, called through their address */
typedef void (*fn_void_int)(int);
typedef unsigned int (*fn_uint_int)(int);
void gfx_fill_clip_rect(int);
#define FUN_00551990(a)   ((fn_void_int)(uintptr_t)gfx_fill_clip_rect)(a)       /* fillspan rect setup wrapper */
#define timer_dispatch0() ((fn_uint_int)(uintptr_t)timer_dispatch)(0)      /* timer_dispatch(arg): arg goes to each callback */
typedef void (__stdcall *thrash_void_fn)(void);
typedef void (__stdcall *thrash_win_fn)(int);
typedef void (__stdcall *thrash_rect_fn)(int, int, int, int, void *);

/* save the screen as NfsHS_NN.tga on the desktop (first free number) */
/* 0x51b750 */
void sim_save_screenshot_tga(void)
{
    char dir[512];
    char name[260];
    char *src;
    int replay;
    unsigned int *surf;

    if (g_conntype >= 2)
        return;
    src = platform_get_desktop_dir();
    strcpy(dir, src);
    if (strlen(dir) == 0)
        return;
    do {
        g_sim_shot_n++;
        sprintf(name, "%s\\NfsHS_%02d.tga", dir, g_sim_shot_n);
    } while (file_exists(name) != 0);
    replay = g_net;
    if (replay == 2) {
        g_net = 0;
        rframe_draw_frame(0);
        ((thrash_void_fn)p_THRASH_flushwindow)();
        ((thrash_void_fn)p_THRASH_pageflip)();
        g_net = replay;
    }
    surf = surf_alloc(g_surf_w, g_surf_h, DAT_008539ac, 0x10);
    if (surf != NULL) {
        gfx_set_surface(surf);
        FUN_00551990(0);
        ((thrash_win_fn)p_THRASH_window)(1);
        ((thrash_rect_fn)p_THRASH_readrect)(0, 0, g_surf_w, g_surf_h, *(char **)PSLOT(SoftSurf, surf, 0x20) + 0x10);
        tga_save_file(name);
        surf_free(surf);
    }
}

/* start of a race: clear the sim state, snapshot the settings, create the callback lists and init the AI/sound/render modules */
/* 0x51b890 */
void sim_init_race(void)
{
    int r;

    g_sim_restart = 1;
    g_race_over = 0;
    g_nav_enable_a = 0;
    g_sim_audio_off = 0;
    g_sim_target_tick = 0;
    g_net_time = 0;
    g_sim_pause_until = 0;
    g_853b40 = 0;
    g_sim_net_quit = 0;
    g_ovlpanel = 0;
    g_net_sync_on = 0;
    memcpy((&g_sim_settings), (((int *)&g_backup_hdr)), 0x629 * 4);
    g_frame_tick = 0;
    g_sim_minimap_sv = 0;
    if (g_trackmode == 3 && g_net_byte == 0)
        g_frame_start = 0x140;
    else
        g_frame_start = 0x200;
    main_poll_load_abort();
    if (g_load_abort == 0) {
        g_sim_cblist_a = cblist_create("Sc32", 0x31e);
        g_cblist = cblist_create("Sc64", 0xb1);
        cblist_insert(g_sim_cblist_a, carupd_update_race_state, 0, 8);   /* carupd_update_race_state */
        main_poll_load_abort();
        rand_seed(g_rand_seed);
        main_poll_load_abort();
        carsetup_register_callbacks();
        main_poll_load_abort();
        copter_register_callbacks();
        main_poll_load_abort();
        prop_register_callbacks();
        main_poll_load_abort();
        dynprop_register_callbacks();
        main_poll_load_abort();
        ffb_start_update_callback();
        r = main_poll_load_abort();
        aidrv_init_node_pools_entry(r);   /* EAX of the poll is passed through */
        aiphys_level_init();
        aitrack_level_init();
        aispawn_noop_a();
        aitrack_init_clear_counter();
        aitraf_noop_c();
        copbeh_noop();
        airace_noop();
        aicop_noop();
        if (g_trackmode == 3)
            airadio_init_session();
        aisync_init_stub();
        list_stub_noop_b();
        spikes_clear_all_a();
        standing_reset_and_sort();
        racesnd_reset_session_music_on();
        menu_start_pause_menu();
        bworldsm_start_moving_objects();
        rframe_register_callbacks();
    }
}

/* restart the race: reset counters, reseed the RNG and reset every module */
/* 0x51ba30 */
void sim_reset_race(void)
{
    if (g_sim_minimap_sv != 0) {
        minimap_restore_saved();
        g_sim_minimap_sv = 0;
    }
    g_nav_enable_a = 0;
    g_sim_audio_off = 0;
    g_sim_target_tick = 0;
    g_net_time = 0;
    g_sim_pause_until = 0;
    g_net_sync_on = 0;
    g_frame_tick = 0;
    (&g_local_slot2)[0] = g_local_slot;
    (&g_local_slot2)[1] = 1;
    g_race_over = 0;
    if (g_net == 0)
        g_be8 = 0;
    rand_seed(g_rand_seed);
    cardraw_mark_frame();
    carupd_reinit_all_cars();
    copter_reset_to_track_start();
    prop_reset_all();
    dynprop_init_all_bodies();
    aitrack_noop_d();
    aispawn_noop_b();
    aitrack_reset_lane_state();
    aitraf_noop_b();
    copbeh_level_init();
    aiheli_reset_state();
    airace_reset_state();
    aicop_reset_state();
    aidrv_init_node_pools(0);
    copdisp_level_init();
    airadio_reset_and_name_racers();
    aisync_noop_a();
    aiphys_init_params();
    bworldsm_reset_moving_objects_wrapper();
    list_stub_noop_a();
    spikes_clear_all_c();
    rframe_reset_modules();
    standing_reset_and_sort();
    racesnd_init_race_state();
    ffb_pause_retarget_and_stop();
    g_sim_input_frame = g_frame_timer;
    MEM_CONSUME();              /* the input word of g_ring after its counter (seg112; spec R11a) */
}

/* wrapper: save the config file */
/* 0x51bb40 */
void sim_call_4c1ea0(void)
{
    game_save_config_file();
}

/* free everything the race allocated */
/* 0x51bb50 */
void sim_free_game_resources(void)
{
    if (g_sim_minimap_sv != 0) {
        minimap_restore_saved();
        g_sim_minimap_sv = 0;
    }
    ghost_save_default_file();
    ffb_pause_actuators_off();
    inpsync_shutdown();
    carupd_unregister_cars_wrapper();
    cardraw_shutdown();
    prop_free_all();
    flare_free_shared_assets();
    copter_free_resources();
    aitrack_free_tables();
    list_stub_noop_c();
    spikes_clear_all_b();
    cblist_destroy(g_sim_cblist_a);
    g_sim_cblist_a = NULL;
    cblist_destroy(g_cblist);
    g_cblist = NULL;
    replay_reset_mode();
    sim_call_4c1ea0();
    render_set_states_default_c();
}

/* one simulation tick: countdown sounds, callback lists, standings, frame counter */
/* 0x51bbe0 */
void sim_run_tick(void)
{
    HL_SIM_TICK();
    quickrace_tick();                           /* spec A13 */
    if (g_net == 0 && g_frame_start <= g_frame_tick)
        g_be8 = g_frame_tick;
    if (g_trackmode == 3 && g_net_byte == 0) {
        if (g_net_sync_on == 0 && g_frame_start <= g_frame_tick)
            g_net_sync_on = 1;
    } else if (g_net_sync_on == 0) {
        /* countdown beeps: sample 3,2,1,0 as the frame approaches g_sim_countdown, "go" at the end */
        if (g_frame_tick < g_frame_start) {
            if (g_frame_tick < g_frame_start - 0x40) {
                if (g_frame_tick < g_frame_start - 0x80) {
                    if (g_frame_start - 0xc0 <= g_frame_tick && g_glow_mode != 3) {
                        racesnd_play_sfx_alt_volume(g_sfx_bank, 0, 0, 0x7f, 0x40);
                        g_glow_mode = 3;
                    }
                } else if (g_glow_mode != 2) {
                    racesnd_play_sfx_alt_volume(g_sfx_bank, 1, 0, 0x7f, 0x40);
                    g_glow_mode = 2;
                }
            } else if (g_glow_mode != 1) {
                racesnd_play_sfx_alt_volume(g_sfx_bank, 2, 0, 0x7f, 0x40);
                g_glow_mode = 1;
            }
        } else {
            g_net_sync_on = 1;
            if (g_glow_mode != 0) {
                racesnd_play_sfx_alt_volume(g_sfx_bank, 3, 0, 0x7f, 0x40);
                g_glow_mode = 0;
            }
        }
    }
    collide_reset_car_list();
    if ((g_frame_tick & 1) == 0) {
        timer_dispatch0();
        audio_poll_music_next_game_track();
        cblist_call_all(g_sim_cblist_a);
        if (g_nav_enable_a == 0)
            standing_check_race_over();
    }
    cblist_call_all(g_cblist);
    g_frame_tick++;
    standing_sort_racers();
    if ((g_frame_tick & 1) == 0)
        racesnd_update_frame();
}

/* F1/F2/F3/F4 debug keys: pause/step/slow-motion toggles */
/* 0x51bda0 */
void sim_poll_debug_keys(void)
{
    int v;

    if (g_menu_active != 0 && (ctrlpoll_action_down_or_pressed(1, 1) != 0 || ctrlpoll_key_pressed(0x3b, 1) != 0)) {
        fe_key_flush_set(0x1b);
        g_menu_active = (g_menu_active == 0) ? 1 : 0;
    } else if (g_menu_active == 0 && ctrlpoll_key_pressed(0x3b, 1) != 0) {
        g_menu_active = (g_menu_active == 0) ? 1 : 0;
    }
    if (ctrlpoll_key_pressed(0x3d, 1) != 0) {
        g_dbg_flag = (g_dbg_flag == 0) ? 1 : 0;
        if (g_dbg_flag != 0)
            g_sim_slow = g_dbg_val;
        else
            g_dbg_val = g_sim_slow;
    }
    if (ctrlpoll_key_pressed(0x3c, 0) != 0) {
        v = -1;
        g_sim_slow = -1;
    } else {
        if (ctrlpoll_key_pressed(0x3e, 0) != 0) {
            g_sim_slow = 1;
            g_dbg_val = 1;
            return;
        }
        v = 0;
        if (g_dbg_flag == 0)
            return;
    }
    g_dbg_val = v;
}

/* in-race hotkeys (HUD, minimap, sound, camera) and the steering/throttle inputs */
/* 0x51bec0 */
void sim_poll_hud_input(void)
{
    if (ctrlpoll_action_down_or_pressed(9, 1) != 0)
        world_next_detail_level();
    if (ctrlpoll_action_down_or_pressed(0xc, 1) != 0)
        hud_toggle_view_enabled(0);
    if (ctrlpoll_action_down_or_pressed(0xd, 1) != 0)
        hud_toggle_view_enabled(1);
    if (ctrlpoll_action_down_or_pressed(0xe, 1) != 0)
        minimap_cycle_mode_all();
    if (ctrlpoll_action_down_or_pressed(0xf, 0) != 0)
        minimap_adjust_zoom_all(0);
    if (ctrlpoll_action_down_or_pressed(0x10, 0) != 0)
        minimap_adjust_zoom_all(1);
    if (ctrlpoll_action_down_or_pressed(0xb, 1) != 0)
        hud_toggle_mirror();
    if (ctrlpoll_action_down_or_pressed(0x15, 1) != 0)
        racesnd_toggle_music();
    if (ctrlpoll_action_down_or_pressed(0x12, 1) != 0)
        racesnd_toggle_sfx_mute();
    if (ctrlpoll_action_down_or_pressed(0x14, 1) != 0)
        airadio_toggle_on_input();
    if (ctrlpoll_action_down_or_pressed(0x17, 1) != 0 && (g_playback_mode == 0 || g_playback_mode == 1))
        camera_cycle_next(0);
    if (g_conntype == 1 && ctrlpoll_action_down_or_pressed(0x19, 1) != 0 &&
        (g_playback_mode == 0 || g_playback_mode == g_conntype))
        camera_cycle_next(1);
    g_in_a0 = ctrlpoll_action_down_or_pressed(0x16, 0);
    g_in_a8 = ctrlpoll_action_down_or_pressed(g_mirror != 0 ? 0x1c : 0x1a, 0);
    g_in_b0 = ctrlpoll_action_down_or_pressed(g_mirror != 0 ? 0x1a : 0x1c, 0);
    if (g_conntype == 1) {
        g_in_a = ctrlpoll_action_down_or_pressed(0x18, 0);
        g_in_c = ctrlpoll_action_down_or_pressed(g_mirror != 0 ? 0x1d : 0x1b, 0);
        g_in_e = ctrlpoll_action_down_or_pressed(g_mirror != 0 ? 0x1b : 0x1d, 0);
    }
}

/* mouse click selects the car the camera follows */
/* 0x51c0e0 */
void sim_poll_mouse_select_car(void)
{
    int idx = 0;
    int car;

    dinput_poll_mouse(((unsigned int *)&g_sim_mouse_btn), &g_sim_mouse_xx, &g_sim_mouse_yy, NULL);
    if (g_sim_mouse_xx != g_sim_mouse_x || g_sim_mouse_y != g_sim_mouse_yy) {
        g_sim_mouse_x = g_sim_mouse_xx;
        g_mouse_evt = 0;
        g_sim_mouse_y = g_sim_mouse_yy;
    }
    if (g_conntype == 1) {
        if (g_sim_split_y > g_sim_mouse_yy) {
            car = 0;
        } else {
            idx = g_conntype;
            car = idx;
        }
    } else {
        car = g_local_slot;
    }
    if ((&g_local_slot2)[idx] != car && (g_mouse_evt & 0x200) != 0 &&
        ((g_car_ptrs_all[car]->flags & 1) == 0 || g_car_ptrs_all[car]->race_state != 3) &&
        ((g_car_ptrs_all[car]->flags & 1) == 0 || g_car_ptrs_all[car]->race_state != 4)) {
        g_mouse_evt = 0;
        (&g_local_slot2)[idx] = car;
        camera_set_target_car(idx, (&g_local_slot2)[idx]);
    }
}

/* act on a pause-menu result / exit request (1 resume, 2 restart, 3..5 quit variants, 6, 7 restart race) */
/* 0x51c230 */
void sim_handle_exit_action(int action)
{
    int saved[0x3c7];

    switch (action) {
    case 1:
        thrashed_release_clear_guard();
        if (g_sim_audio_off == 0)
            racesnd_resume_race_audio();
        g_no_send = 0;
        g_nav_enable_a = 0;
        ffb_stop_all_effects_b();
        ctrlpoll_set_action_held(1);
        ctrlpoll_key_pressed(0x1c, 1);
        fe_key_flush_set(0x1b);
        return;
    case 2:
        thrashed_release_clear_guard();
        racesnd_stop_all_and_reset();
        g_race_over = 1;
        g_sim_restart = 1;
        g_net = 0;
        memcpy(saved, (&g_lang), 0x3c7 * 4);
        g_nav_enable_a = 0;
        memcpy((((int *)&g_backup_hdr)), (&g_sim_settings), 0x629 * 4);   /* restore the settings snapshot taken by sim_init_race */
        g_sim_quit = 0;
        g_sim_net_quit = 0;
        g_playback_mode = 0;
        memcpy((&g_lang), saved, 0x3c7 * 4);        /* ...but keep the middle block as it was */
        ffb_stop_all_effects_c();
        ctrlpoll_key_pressed(0x1c, 1);
        return;
    case 3:
        thrashed_release_clear_guard();
        racesnd_stop_all_audio();
        g_nav_enable_a = 0;
        g_race_over = 1;
        g_sim_quit = 0;
        g_sim_restart = 0;
        ffb_stop_all_effects_c();
        standing_finish_race(1);
        g_853b38 = 0;
        return;
    case 4:
        thrashed_release_clear_guard();
        racesnd_stop_all_audio();
        g_nav_enable_a = 0;
        g_race_over = 1;
        g_sim_quit = 0;
        g_sim_restart = 0;
        ffb_stop_all_effects_c();
        standing_finish_race(1);
        g_853b38 = 2;
        return;
    case 5:
        thrashed_release_clear_guard();
        racesnd_stop_all_audio();
        if (g_audio_music_src == 3)
            audio_stop_cd();
        if (g_audio_cd_open != 0)
            audio_close_cd();
        g_nav_enable_a = 0;
        g_race_over = 1;
        g_sim_quit = 0;
        g_sim_restart = 0;
        ffb_stop_all_effects_c();
        standing_finish_race(1);
        g_853b38 = 1;
        return;
    case 6:
        thrashed_release_clear_guard();
        racesnd_stop_all_and_reset();
        g_nav_enable_a = 0;
        g_race_over = 1;
        g_sim_restart = 1;
        g_sim_quit = 1;
        standing_finish_race(1);
        ffb_stop_all_effects_c();
        ctrlpoll_key_pressed(0x1c, 1);
        return;
    case 7:
        thrashed_release_clear_guard();
        racesnd_stop_all_and_reset();
        g_nav_enable_a = 0;
        g_race_over = 1;
        g_sim_quit = 0;
        g_sim_restart = 1;
        ffb_stop_all_effects_c();
        ctrlpoll_key_pressed(0x1c, 1);
        return;
    default:
        return;
    }
}

/* while paused: poll the pause menu once its start tick has passed */
/* 0x51c4b0 */
void sim_check_pause_menu(void)
{
    int r;

    if (g_tick_b4 >= g_sim_pause_until && g_menu_active == 0) {
        r = menu_step_input();
        r = netsetup_poll_peers(r);
        sim_handle_exit_action(r);
    }
}

/* enter the pause state: stop audio/effects, remember when the menu may be polled */
/* 0x51c4f0 */
void sim_enter_pause(void)
{
    thrashed_clear_all_pages(0, 0);
    if (g_conntype >= 2)
        g_sim_pause_until = g_tick_b4 + 0x20;
    else
        g_sim_pause_until = g_tick_b4 + 0x10;
    racesnd_pause_race_audio();
    g_no_send = 1;
    g_nav_enable_a = 1;
    ffb_stop_all_effects_a();
    ctrlpoll_key_pressed(1, 1);
    fe_key_flush_set(0x1b);
}

/* race over (or quit): leave the frontend results/ghost behind and start the replay playback */
/* 0x51c550 */
void sim_start_replay_after_race(void)
{
    if (g_net_done != 0 || g_sim_quit != 0) {
        if (g_conntype > 1) {
            g_853b40 = 0;
            g_sim_quit = 0;
            return;
        }
        if (g_net != 0)
            return;
        if (quickrace_exits()) {                /* spec A13: no replay; main_run_game_session takes the results */
            g_sim_quit = 0;
            return;
        }
        fe_process_race_results();
        ghost_save_default_file();
        g_ovlpanel = 1;
        racesnd_stop_all_and_reset();
        g_nav_enable_a = 0;
        g_race_over = 1;
        g_sim_restart = 1;
        ffb_stop_all_effects_c();
        g_853b40 = 1;
        replay_load_file(NULL);
        replay_begin_playback();
        g_sim_quit = 0;
    }
}

/* pause request (ESC, CD removed, net quit menu): returns 1 when the game paused */
/* 0x51c5f0 */
int sim_check_pause_request(int pressed)
{
    int tick = g_frame_tick;

    if (g_sim_restart != 0 || tick < 0x20)
        return 0;
    if (!(g_frame_start - 0xc0 <= tick || g_net != 0))
        return 0;
    if (pressed != 0)
        pressed = ctrlpoll_action_down_or_pressed(1, 1);
    if (g_audio_cd_flag68 != 0) {
        audio_show_insert_cd_menu();
        g_audio_cd_flag68 = 0;
        pressed = 1;
    }
    if (g_trackmode == 3 && g_lap_mode == 1 && g_net == 0 && g_sim_net_quit == 0 &&
        g_race_end_time == g_frame_tick) {
        pause_show_quit_menu();
        g_sim_net_quit = 1;
        racesnd_play_sfx_6_or_7(1);
        pressed = 1;
    }
    if (netsetup_pause_sync(pressed) == 0)
        return 0;
    sim_enter_pause();
    return 1;
}

/* the race loop: fixed-rate ticks driven by the clock, input polling, drawing, and the end-of-race handling */
/* 0x51c6d0 */
void sim_main_loop(void)
{
    int shot = 0;       /* screenshot requested (ALT + key 0x19) */
    int now, mode, spd;
    char *file;

    g_sim_clk_prev = g_tick_b0 + 10000;
    g_sim_tick_prev = 0;
    g_sim_clk_now = g_tick_b0;
    g_sim_quit = (g_conntype < 2) ? 1 : 0;
    timer_dispatch0();
    if (g_tick_b0 <= 0) {
        HL_ADVANCE_MS(0x20);
        Sleep(0x20);
    }
    if (g_tick_b0 <= 0) {
        file = strrchr("\\nfs4\\game\\sim.c", '\\');
        if (file == NULL)
            file = "\\nfs4\\game\\sim.c";
        else
            file = strrchr("\\nfs4\\game\\sim.c", '\\') + 1;
        fatal_error("AMF=%d %s(%d) Timer problem-exiting!\n Try launching game again. clock_realTime.time64Hz == %d\n",
                    2, file, 0x48e, g_tick_b0);
    }
    g_sim_input_frame = g_frame_timer;
    MEM_CONSUME();              /* the input word of g_ring after its counter (seg112; spec R11a) */
    gfx_reset_surface();
    for (;;) {
        if (g_race_over != 0)
            break;
        HL_FRAME(2);
        timer_dispatch0();
        g_sim_target_tick = g_idle_count * 2;
        now = g_tick_b0;
        g_sim_clk_now = now;
        g_sim_clk_delta = now - g_sim_clk_prev;
        g_sim_tick_delta = g_sim_target_tick - g_sim_tick_prev;
        if (g_sim_clk_delta > g_sim_tick_delta)
            g_sim_target_tick++;
        g_sim_clk_prev = g_sim_clk_now;
        g_sim_tick_prev = g_sim_target_tick;
        g_sim_skip_draw = 0;
        if (g_frame_timer - g_sim_input_frame > 0x10)
            g_sim_input_frame = g_frame_timer;
        /* poll input once per elapsed input frame */
        while (g_frame_timer >= g_sim_input_frame && g_race_over == 0) {
            MEM_CONSUME();      /* the input word of g_ring after its counter (seg112; spec R11a) */
            if (g_conntype < 2)
                rframe_nop();
            if (g_playback_mode == 2 && g_nav_enable_a == 0) {
                replay_update_playback_controls();
                ovlpanel_handle_input();
                if (g_playback_evt == 4) {
                    g_playback_evt = g_nav_enable_a;
                    if (g_race_over != 0 && g_sim_audio_off != 0) {
                        g_sim_audio_off = g_nav_enable_a;
                        racesnd_stop_all_audio();
                    } else if (g_ui_toggle != g_sim_audio_off) {
                        g_sim_audio_off = g_ui_toggle;
                        if (g_ui_toggle != 0) {
                            camera_update_all();
                            racesnd_pause_race_audio();
                        } else {
                            racesnd_resume_race_audio();
                        }
                    }
                }
            }
            if (g_race_over == 0) {
                if (g_nav_enable_a == 0)
                    sim_check_pause_request(1);
                else
                    sim_check_pause_menu();
            }
            if (ctrlpoll_action_down_or_pressed(7, 0) != 0)
                screen_step_view_size(1);
            if (ctrlpoll_action_down_or_pressed(8, 0) != 0)
                screen_step_view_size(-1);
            if (g_nav_enable_a == 0) {
                sim_poll_hud_input();
                sim_poll_mouse_select_car();
            } else if (g_conntype <= 1) {
                sim_poll_debug_keys();
            }
            if (g_conntype < 2 || g_net == 2) {
                if (input_get_key_state(0x38) != 0 && input_get_key_state(0x19) != 0)
                    shot = 1;
            }
            g_sim_input_frame++;
        }
        if (g_nav_enable_a == 0 && g_sim_audio_off == 0 && g_race_over == 0) {
            /* run the ticks that are due */
            if (g_sim_target_tick < g_net_time)
                g_sim_skip_draw = 1;
            for (;;) {
                if (g_sim_target_tick < g_net_time)
                    break;
                if (sim_check_pause_request(0) != 0)
                    break;
                if ((g_net_time & 1) == 0)
                    inpsync_commit_frame(g_net_time >> 1);
                g_sim_flag78 = 0;
                mode = g_playback_mode;
                if (mode == 2) {
                    spd = g_playback_speed;
                    if ((spd == 0 && g_net_time % 4 == 0) || (g_playback_speed == 1 && g_net_time % 2 == 0) ||
                        g_playback_speed == 2) {
                        sim_run_tick();
                    } else if (g_playback_speed == 3) {
                        sim_run_tick();
                        sim_run_tick();
                    } else {
                        g_sim_flag78 = 1;
                    }
                } else if (mode == 3) {
                    racesnd_stop_most_voice_slots();
                    g_playback_mode = 2;
                    sim_handle_exit_action(7);
                    g_sim_skip_draw = 1;
                    g_idle_count = 0;
                    break;
                } else {
                    sim_run_tick();
                    if (g_quit_type != 0 && g_nav_enable_a == 0 && g_race_over != 0 && g_853b38 == 0) {
                        thrashed_clear_all_pages(0, 0);
                        g_sim_pause_until = g_tick_b4 + 0x10;
                        racesnd_pause_race_audio();
                        g_no_send = 1;
                        g_nav_enable_a = 1;
                        g_race_over = 0;
                        ffb_stop_all_effects_a();
                        fe_key_flush_set(0x1b);
                    }
                    netsync_send_car_state(g_net_time);
                }
                g_net_time++;
            }
        } else if (g_nav_enable_a != 0 && g_sim_audio_off == 0 && g_race_over == 0) {
            camera_update_all();
            audio_poll_music_next_game_track();
        }
        /* draw the frame (or the screenshot) unless ticks were skipped */
        if (g_sim_skip_draw == 0) {
            if (shot != 0) {
                sim_save_screenshot_tga();
                shot = 0;
            } else {
                rframe_draw_frame(g_nav_enable_a);
            }
        }
        quickrace_frame(g_sim_skip_draw == 0);  /* spec A13 */
        if (g_conntype == 4 && g_net <= 1 && g_local_slot == 0)
            net_resend_pending_players();
        if (g_conntype > 1 && g_net == 0 && (*(unsigned short *)&g_net_abort) != 0) {
            if (g_net <= 1) {
                g_flag_5bf270 = 1;
                g_no_send = 1;
            }
            standing_finish_race(1);
            g_race_over = 1;
        }
    }
    /* race over */
    if (g_net == 0) {
        if (g_trackmode == 4)
            cdb_save_all_race_car_damage();
        replay_autosave_if_idle();
    }
    sim_start_replay_after_race();
    if (g_net == 0) {
        g_flag_5bf270 = 1;
        g_no_send = 1;
    }
}
