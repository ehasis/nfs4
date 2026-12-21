/* seg064: audio options screen callbacks (audioopt_*), second half. */
#include "nfs4.h"
#include <string.h>


/* live audio settings (0x13 dwords at 0x7c3cd0) */
/* alt-mode copies of volumes */
/* screen state */


/* restore the saved audio settings (cancel); returns 3 */
/* 0x470230 */
int audioopt_audio_restore_settings(void)
{
    int alt = g_fe_alt_render_mode;

    memcpy(&DAT_007c3cd0, &DAT_00689e18, 0x13 * 4);
    if (alt != 0) {
        g_alt_vol_d00 = g_bak_alt_d00;
        g_alt_vol_d04 = g_bak_alt_d04;
        if ((*(char *)&g_alt_flag_f2) != 0) {
            g_sfx_volume = g_bak_alt_d00;
            g_set_vol_d04 = g_bak_alt_d04;
        }
    }
    return 3;
}

/* menu item +0x2c = item table b */
/* 0x4702b0 */
int audioopt_audio_set_item_table_b(MenuScreen *item)
{
    item->uibind_table = &DAT_005b2d2c;
    return 0;
}

/* push the setting to the slider (non-alt mode only) */
/* 0x4702d0 */
int audioopt_audio_cb_set_slider_cf0(void *item)
{
    CC_F32 float v;

    if (g_fe_alt_render_mode == 0) {
        v = g_music_vol * DAT_005942b4;
        slider_set_value(item, v, 0);
    }
    return 0;
}

/* 0x470310 */
int audioopt_audio_cb_set_slider_cfc(void *item)
{
    CC_F32 float v;

    v = g_audio_music_vol_b * DAT_005942bc;
    slider_set_value(item, v, 0);
    return 0;
}

/* 0x470350 */
int audioopt_audio_cb_set_slider_d00(void *item)
{
    CC_F32 float v;

    v = g_sfx_volume * DAT_005942c4;
    if (g_fe_alt_render_mode != 0)
        v = g_alt_vol_d00 * DAT_005942c4;
    slider_set_value(item, v, 0);
    return 0;
}

/* 0x4703a0 */
int audioopt_audio_cb_set_slider_a(void *item)
{
    CC_F32 float v;

    v = g_set_vol_d04 * DAT_005942cc;
    if (g_fe_alt_render_mode != 0)
        v = g_alt_vol_d04 * DAT_005942cc;
    slider_set_value(item, v, 0);
    return 0;
}

/* 0x4703f0 */
int audioopt_audio_cb_set_slider_b(void *item)
{
    CC_F32 float v;

    v = g_set_vol_d08 * DAT_005942d4;
    slider_set_value(item, v, 0);
    return 0;
}

/* read the slider back into the setting (non-alt mode only) */
/* 0x470430 */
void audioopt_audio_cb_get_slider_cf0(void *item)
{
    CC_F32 float v;

    if (g_fe_alt_render_mode == 0) {
        v = slider_get_value(item, 0);
        g_music_vol = (int)(v * DAT_005942dc);
    }
}

/* 0x470470 */
void audioopt_audio_cb_get_slider_cfc(void *item)
{
    CC_F32 float v;

    v = slider_get_value(item, 0);
    g_audio_music_vol_b = (int)(v * DAT_005942e4);
}

/* 0x4704a0 */
void audioopt_audio_cb_get_slider_d00(void *item)
{
    CC_F32 float v;

    v = slider_get_value(item, 0);
    if (g_fe_alt_render_mode == 0)
        g_sfx_volume = (int)(v * DAT_005942ec);
    else
        g_alt_vol_d00 = (int)(v * DAT_005942ec);
}

/* 0x470500 */
void audioopt_audio_cb_get_slider_d04(void *item)
{
    CC_F32 float v;

    v = slider_get_value(item, 0);
    if (g_fe_alt_render_mode == 0)
        g_set_vol_d04 = (int)(v * DAT_005942f4);
    else
        g_alt_vol_d04 = (int)(v * DAT_005942f4);
}

/* 0x470560 */
void audioopt_audio_cb_get_slider_d08(void *item)
{
    CC_F32 float v;

    v = slider_get_value(item, 0);
    g_set_vol_d08 = (int)(v * DAT_005942fc);
}

/* stop the preview sound / restore the music volume after a slider lost focus; redraw. Returns the slider_draw
   value: the original ends with that call, and the focus callbacks below hand it on (spec A10) */
/* 0x470590 */
int audioopt_audio_slider_focus_end(void *item, int active)
{
    if (g_focus_dd8 == 0 && g_focus_dd4 == 0 && g_focus_ddc == 0 &&
        g_focus_de0 == 0 && g_focus_de4 == 0) {
        if (g_fe_alt_render_mode == 0) {
            if (g_focus_dd0 == 0) {
                g_focus_dd0 = 1;
                audio_set_music_volume(10, g_music_vol);
            }
            snd_fade_volume(g_preview_voice, 5, -1);
            g_preview_voice = 0;
        }
    } else {
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        g_focus_dd0 = 0;
    }
    return slider_draw(item, active);
}

/* draw callbacks of the volume sliders (uibind +0x18, through uibind_dispatch_cb18 as the cb_draw that
   menu_draw_entries reads): they return the audioopt_audio_slider_focus_end value, as the EAX of the original's last
   call; cf0 returns 0 (`xor eax,eax`) in the alternate mode (spec A10) */
/* 0x470650 */
int audioopt_audio_cb_slider_focus_cf0(void *item, int active)
{
    if (active == 0) {
        g_focus_dd8 = 0;
    } else {
        if (g_focus_dd8 == 0) {
            if (g_fe_alt_render_mode == 0) {
                snd_fade_volume(g_preview_voice, 5, -1);
                g_preview_voice = 0;
            }
            g_focus_dd8 = 1;
        }
        if (g_fe_alt_render_mode == 0)
            audio_set_music_volume(10, g_music_vol);
    }
    if (g_fe_alt_render_mode == 0)
        return audioopt_audio_slider_focus_end(item, active);
    return 0;
}

/* 0x4706e0 */
int audioopt_audio_cb_slider_focus_cfc(void *item, int active)
{
    if (active == 0) {
        g_focus_dd4 = 0;
    } else {
        if (g_focus_dd4 == 0) {
            if (g_fe_alt_render_mode == 0) {
                snd_fade_volume(g_preview_voice, 5, -1);
                g_preview_voice = 0;
            }
            g_focus_dd4 = 1;
        }
        audio_set_music_volume(10, g_audio_music_vol_b);
    }
    return audioopt_audio_slider_focus_end(item, active);
}

/* sfx-volume slider focus (d00): plays/updates a preview sound (sfx slot 7) */
/* 0x470760 */
int audioopt_audio_cb_slider_focus_d00(void *item, int active)
{
    if (active == 0) {
        g_focus_ddc = 0;
    } else {
        if (g_focus_ddc == 0) {
            if (g_fe_alt_render_mode == 0)
                audio_set_music_volume(10, g_audio_music_vol_b);
            g_focus_ddc = 1;
            if (g_fe_alt_render_mode == 0 && g_preview_voice == 0)
                g_preview_voice = racesnd_play_sfx(g_racesnd_bank_table, 7, 0, g_sfx_volume, 0x40);
        }
        if (g_fe_alt_render_mode == 0 && g_preview_voice != 0)
            snd_set_volume(g_preview_voice, g_sfx_volume);
    }
    return audioopt_audio_slider_focus_end(item, active);
}

/* 0x470820 */
int audioopt_audio_cb_slider_focus_d04(void *item, int active)
{
    if (active == 0) {
        g_focus_de0 = 0;
    } else {
        if (g_focus_de0 == 0) {
            if (g_fe_alt_render_mode == 0)
                audio_set_music_volume(10, g_audio_music_vol_b);
            g_focus_de0 = 1;
            if (g_fe_alt_render_mode == 0 && g_preview_voice == 0)
                g_preview_voice = racesnd_play_sfx(g_racesnd_bank_table, 7, 0, g_set_vol_d04, 0x40);
        }
        if (g_fe_alt_render_mode == 0 && g_preview_voice != 0)
            snd_set_volume(g_preview_voice, g_set_vol_d04);
    }
    return audioopt_audio_slider_focus_end(item, active);
}

/* 0x4708e0 */
int audioopt_audio_cb_slider_focus_d08(void *item, int active)
{
    if (active == 0) {
        g_focus_de4 = 0;
    } else {
        if (g_focus_de4 == 0) {
            if (g_fe_alt_render_mode == 0)
                audio_set_music_volume(10, g_audio_music_vol_b);
            g_focus_de4 = 1;
            if (g_fe_alt_render_mode == 0 && g_preview_voice == 0)
                g_preview_voice = racesnd_play_sfx(g_racesnd_bank_table, 7, 0, g_set_vol_d08, 0x40);
        }
        if (g_fe_alt_render_mode == 0 && g_preview_voice != 0)
            snd_set_volume(g_preview_voice, g_set_vol_d08);
    }
    return audioopt_audio_slider_focus_end(item, active);
}

/* label text + start the stereo test sound for the current output mode */
/* 0x4709a0 */
void audioopt_audiotest_init_label(MenuScreen *screen)
{
    MenuEntry *label;
    char *txt;

    label = ui_find_entry_by_name(screen, "audiotestText");
    switch ((*(unsigned int *)&g_audio_out_mode)) {
    case 0:
        if (label != NULL) {
            txt = text_get(0x26d);
            *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
        }
        g_audiotest_voice = racesnd_play_sfx(g_racesnd_bank_table, 8, 0xc000, 0x7f, 0x40);
        g_audiotest_step = 0;
        return;
    case 1:
        if (label != NULL) {
            txt = text_get(0x114);
            *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
        }
        /* mode 1 does not reset the step counter */
        g_audiotest_voice = racesnd_play_sfx(g_racesnd_bank_table, 8, 0, 0x7f, 0x40);
        return;
    case 2:
        if (label != NULL) {
            txt = text_get(0x116);
            *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
        }
        g_audiotest_voice = racesnd_play_sfx(g_racesnd_bank_table, 8, 0xe000, 0x7f, 0x40);
        g_audiotest_step = 0;
        return;
    default:
        return;
    }
}

/* once the current test sound ends, step to the next one (or finish) */
/* 0x470ac0 */
void audioopt_audiotest_advance(MenuScreen *screen)
{
    int tbl_a[4], tbl_b[5], tbl_c[5];
    MenuEntry *label;
    char *txt;

    memcpy(tbl_a, &DAT_005b2df0, sizeof(tbl_a));
    memcpy(tbl_b, &DAT_005b2e00, sizeof(tbl_b));
    memcpy(tbl_c, &DAT_005b2e14, sizeof(tbl_c));
    if (g_audiotest_active == 0)
        return;
    label = ui_find_entry_by_name(screen, "audiotestText");
    if (snd_handle_expired(g_audiotest_voice) == 0)
        return;
    switch ((*(unsigned int *)&g_audio_out_mode)) {
    case 0:
        g_audiotest_step++;
        if (g_audiotest_step < 2) {
            if (label != NULL) {
                txt = text_get(tbl_a[g_audiotest_step + 2]);
                *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
            }
            g_audiotest_voice = racesnd_play_sfx(g_racesnd_bank_table, 8,
                                                 (unsigned short)tbl_a[g_audiotest_step], 0x7f, 0x40);
            return;
        }
        if (label != NULL) {
            txt = text_get(0x319);
            *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
        }
        g_audiotest_active = 0;
        return;
    case 1:
        if (label != NULL) {
            txt = text_get(0x319);
            *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
        }
        g_audiotest_active = 0;
        g_audiotest_voice = 0;
        return;
    case 2:
        g_audiotest_step++;
        if (g_audiotest_step < 5) {
            if (label != NULL) {
                txt = text_get(tbl_c[g_audiotest_step]);
                *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
            }
            g_audiotest_voice = racesnd_play_sfx(g_racesnd_bank_table, 8,
                                                 (unsigned short)tbl_b[g_audiotest_step], 0x7f, 0x40);
            return;
        }
        if (label != NULL) {
            txt = text_get(0x319);
            *(char **)PSLOT(MenuEntry, label, 0x58) = txt;
        }
        g_audiotest_active = 0;
        return;
    default:
        return;
    }
}

/* stop the audio test voice */
/* 0x470c80 */
void audioopt_audiotest_stop(void)
{
    snd_stop_voice(g_audiotest_voice);
    g_audiotest_active = 0;
}

/* screen enter: back up the settings the first time */
/* 0x470ca0 */
int audioopt_audio_screen_enter(int first)
{
    int vol;

    if (first != 0) {
        if (g_fe_alt_render_mode != 0) {
            snd_set_master_volume(0x7f);
            fe_text_set_params23(0.6f);
        }
        if (audio_query_flag_0x20000() == 0)
            DAT_005b46ae = 0;
        if (DAT_008287e8 == 1 || g_conntype > 1)
            DAT_005b4652 = 0;
        if (DAT_008287e8 == 0 && g_conntype <= 1 && DAT_005b4652 == 0)
            DAT_005b4652 = 0x2a1;
        g_bak_out_mode = (*(unsigned int *)&g_audio_out_mode);
        g_focus_dd4 = 0;
        g_focus_dd8 = 0;
        g_focus_ddc = 0;
        g_bak_music_a = g_audio_game_track;
        g_focus_de0 = 0;
        g_bak_music_c = g_audio_menu_state;
        g_focus_de4 = 0;
        g_preview_voice = 0;
        g_audio_cd_pref = g_cd_mode;
        g_bak_audiotest = g_audiotest_active;
        if (g_fe_alt_render_mode == 0)
            vol = g_music_vol;
        else
            vol = g_audio_music_vol_b;
        audio_set_music_volume(1, vol);
        memcpy(&DAT_00689e18, &DAT_007c3cd0, 0x13 * 4);
        if (g_fe_alt_render_mode != 0) {
            g_bak_alt_d04 = g_alt_vol_d04;
            g_bak_alt_d00 = g_alt_vol_d00;
        }
    }
    return 0;
}

/* screen exit: restore music volume, stop preview, restart the track if it was changed */
/* 0x470de0 */
int audioopt_audio_screen_exit(void)
{
    if (g_fe_alt_render_mode == 0) {
        audio_set_music_volume(10, g_music_vol);
    } else {
        snd_set_master_volume(0);
        if ((*(char *)&g_alt_flag_f2) != 0) {
            g_sfx_volume = g_alt_vol_d00;
            g_set_vol_d04 = g_alt_vol_d04;
        }
        if (g_audio_music_src == 0 && g_audio_music_vol_b != 0) {
            audio_start_music(0x62, g_audio_music_vol_b, 0);
        } else if (g_audio_music_src == 3 || (*(char *)&g_alt_flag_f1) == 0) {
            audio_set_music_volume(10, 0);
        } else {
            audio_set_music_volume(10, g_audio_music_vol_b);
        }
    }
    snd_fade_volume(g_preview_voice, 5, -1);
    g_preview_voice = 0;
    if (g_fe_alt_render_mode == 0 && g_music_restart_de8 != 0) {
        g_music_restart_de8 = 0;
        audio_stop_music_wait_b();
        audio_start_music(0x62, g_music_vol, 1);
    }
    if (g_audiotest_active != 0)
        audioopt_audiotest_stop();
    return 0;
}

/* per-frame: bind the tune lists, react to settings changes (output mode, CD, music selection) */
/* 0x470ef0 */
int audioopt_audio_screen_update(MenuScreen *screen)
{
    MenuEntry *e;
    int ntracks;            /* uninitialised in the original unless cea70 == 3 (stack garbage) */
    int i;
    char *msg;

    if (g_fe_alt_render_mode != 0) {
        audio_poll_music_next_game_track();
        timer_dispatch(0);
    }
    if (g_cd_mode == 0) {
        e = ui_find_entry_by_name(screen, "racetune1");
        if (e != NULL)
            PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_00594382;
        if (g_fe_alt_render_mode == 0) {
            e = ui_find_entry_by_name(screen, "racetune2");
            if (e != NULL)
                PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_00594396;
            e = ui_find_entry_by_name(screen, "menutune1");
            if (e != NULL)
                PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_005943aa;
            e = ui_find_entry_by_name(screen, "menutune2");
            if (e != NULL)
                PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_005943be;
        }
    } else {
        if (g_audio_music_src == 3)
            ntracks = g_audio_cd_ntracks;
        if (ntracks + 1 < g_audio_cd_track_menu)
            g_audio_cd_track_menu = 0;
        if (ntracks + 1 < g_audio_cd_track_game)
            g_audio_cd_track_game = 0;
        if (ntracks > 0x18)
            ntracks = 0x18;
        for (i = 0; i < ntracks; i++)
            (&DAT_005b465a)[i] = (short)(i + 0x2a2);
        (&DAT_005b465a)[i] = 0;
        e = ui_find_entry_by_name(screen, "racetune1");
        if (e != NULL)
            PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_0059432a;
        if (g_fe_alt_render_mode == 0) {
            e = ui_find_entry_by_name(screen, "racetune2");
            if (e != NULL)
                PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_00594340;
            e = ui_find_entry_by_name(screen, "menutune1");
            if (e != NULL)
                PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_00594356;
            e = ui_find_entry_by_name(screen, "menutune2");
            if (e != NULL)
                PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_0059436c;
        }
    }
    if ((*(unsigned int *)&g_audio_out_mode) != g_bak_out_mode && g_fe_alt_render_mode == 0) {
        g_bak_out_mode = (*(unsigned int *)&g_audio_out_mode);
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        ui_show_message_text_id(0x409);
        ui_set_opaque();
        thrashed_begin_frame();
        menu_draw_entries(menu_get_current_screen());
        if (ui_is_active() != 0)
            ui_update();
        thrashed_end_frame();
        audio_stop_music_wait_b();
        audio_free_stream_buffer();
        audio_free_sfx_bank0();
        audio_shutdown();
        audio_set_output_mode((*(unsigned int *)&g_audio_out_mode));
        racesnd_load_frontend_sfx_bank();
        audio_create_stream();
        audio_start_music(0x62, g_music_vol, 1);
        ui_close();
    }
    if (g_cd_mode != g_audio_cd_pref) {
        msg = text_get(0xab);
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        g_audio_cd_pref = g_cd_mode;
        ui_show_message(1, &msg, 1000, 1, 0);
        if (g_fe_alt_render_mode == 0) {
            for (i = 0; i < 0xf; i++)
                menu_redraw_frame();
        } else {
            for (i = 0; i < 0xf; i++)
                rframe_draw_frame(1);
        }
        if (g_cd_mode == 1) {
            audio_stop_music_wait_b();
            audio_open_cd();
            audio_open_cd_door_menu(0);
        } else {
            audio_stop_music_wait_b();
            audio_open_cd_door_menu(1);
        }
        ui_message_reset_timer();
    }
    if (g_audio_game_track != g_bak_music_a) {
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        audio_stop_music_wait_b();
        audio_start_music(0x62, g_audio_music_vol_b, 0);
        g_bak_music_a = g_audio_game_track;
        g_music_restart_de8 = 1;
    }
    if (g_audio_cd_track_game != g_bak_music_b) {
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        audio_stop_music_wait_b();
        audio_start_music(0x62, g_audio_music_vol_b, 0);
        g_music_restart_de8 = 1;
        g_bak_music_b = g_audio_cd_track_game;
    }
    if (g_audio_menu_state != g_bak_music_c && g_fe_alt_render_mode == 0) {
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        g_bak_music_c = g_audio_menu_state;
        audio_stop_music_wait_b();
        audio_start_music(0x62, g_music_vol, 1);
        g_music_restart_de8 = 0;
    }
    if (g_audio_cd_track_menu != g_bak_music_d && g_fe_alt_render_mode == 0) {
        if (g_audiotest_active != 0)
            audioopt_audiotest_stop();
        g_bak_music_d = g_audio_cd_track_menu;
        audio_stop_music_wait_b();
        audio_start_music(0x62, g_music_vol, 1);
        g_music_restart_de8 = 0;
    }
    if (g_audiotest_active != g_bak_audiotest) {
        if (g_audiotest_active != 0) {
            audioopt_audiotest_init_label(screen);
        } else {
            audioopt_audiotest_stop();
            e = ui_find_entry_by_name(screen, "audiotestText");
            if (e != NULL) {
                msg = text_get(0x319);
                *(char **)PSLOT(MenuEntry, e, 0x58) = msg;
            }
        }
        g_bak_audiotest = g_audiotest_active;
    }
    if (g_audiotest_active != 0)
        audioopt_audiotest_advance(screen);
    return 0;
}
