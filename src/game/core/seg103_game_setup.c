/* seg103: game setup (game_*): config file, locale/options, racer slots and starting grids. */
#include "nfs4.h"
#include "quickrace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "plat_io.h"
#include <math.h>
#include "plat_win32.h"
#include "sdl_plat.h"

/* unnamed globals (plain accessors by address) */
#define FLAG(i) (((unsigned short *)&g_t_c1a)[i])   /* per-slot word flags (overlap the order table at 0x7c4bfa) */

/* globals with a known meaning */

/* 8-byte FILETIME result (hidden pointer in ESI, like the other small struct results) */
typedef struct { unsigned int lo, hi; } FileTime8;

/* 0x114-byte video mode record returned through a hidden pointer in ESI by gfxopt_copy_selected_mode_record
   (0x487880; its prototype in nfs4_funcs.h says void, so it is called through its address) */
typedef struct { int d[0x45]; } ModeRec;
void gfxopt_copy_selected_mode_record(void);
#define call_copy_mode_record   ((ModeRec (*)(void))(uintptr_t)gfxopt_copy_selected_mode_record)

/* 1 if s is a non-empty name of at most 10 characters */
/* 0x4c1920 */
int game_name_length_ok(char *s)
{
    if (s == NULL)
        return 0;
    if (strlen(s) < 1)
        return 0;
    if (strlen(s) > 10)
        return 0;
    return 1;
}

/* empty */
/* 0x4c1970 */
void game_noop_a(void)
{
}

/* locale setting (g_locale) from the language index through a 6-entry table */
/* 0x4c19c0 */
void game_init_locale_from_language(void)
{
    int table[6];

    memcpy(table, &DAT_005b9bc8, sizeof(table));
    g_lang = table[g_language];
}

/* option lookup values from the word table 0x5b4580 indexed by the four option selectors */
/* 0x4c19f0 */
void game_init_option_lookup_values(void)
{
    short *tbl = &DAT_005b4580;

    g_mode_enabled = tbl[g_cam_slot0];
    DAT_007c3cb4 = tbl[g_cam_slot1];
    DAT_007c3cb8 = tbl[g_cam_slot2];
    DAT_007c3cbc = tbl[g_cam_slot3];
}

/* player 0/1 car colours (RGBA) from the chosen car/paint, then reload the selected car data */
/* 0x4c1a50 */
void game_apply_player_colors(void)
{
    int paint;

    if (g_net == 0) {
        paint = cardb_get_user_value_b(g_cur_caridx, 0);
        cardb_get_color_rgba(g_cur_caridx, paint, 0, (((char *)&cl_my_col0)), (((char *)&cl_my_col1)), (((char *)&cl_my_col2)), (((char *)&cl_my_col3)));
        paint = cardb_get_user_value_b(g_s_carsel2, 1);
        cardb_get_color_rgba(g_s_carsel2, paint, 1, (&DAT_007c4ba4), (&DAT_007c4ba5), (&DAT_007c4ba6), (&DAT_007c4ba7));
        carspec_load_selected_data();
    }
}

/* clear the 0x18a4-byte config block and fill in the default options */
/* 0x4c1ae0 */
void game_reset_config_to_defaults(void)
{
    int i;

    memset((&g_backup_hdr), 0, 0x18a4);
    (*(int *)&g_backup_hdr) = 0x18a4;
    DAT_007c3c08 = DAT_005bd118;
    DAT_007c3c0c = DAT_005bd11c;
    g_rand_seed = platform_get_tick_count();
    (*(int *)&g_s_mask_4810) = 0;
    (*(int *)&DAT_007c480c) = 0;
    g_net = 0;
    g_conntype = 0;
    g_trackmode = 0;
    g_cam_slot0 = 2;
    g_cam_slot2 = 5;
    g_cam_slot3 = 1;
    g_cam_slot1 = 3;
    g_best_lap = raceres_get_string_by_id(g_track);
    game_init_option_lookup_values();
    g_reverse_dir = 0;
    g_opt_d10 = 1;
    g_mirror = 0;
    g_opt_mir = 0;
    g_opt_dir = 0;
    g_cb4 = 0;
    g_cbc = 0;
    g_cb8 = 0;
    g_cc0 = 0;
    g_cc4 = 0;
    g_track = 0;
    g_opt_c9c = 0;
    g_cr_paused = 0;
    g_cr_enabled = 0;
    g_cr_scroll = 0;
    g_ui_credits_index = 0;
    g_lap_count = 2;
    g_opt_ce8 = (short)raceres_map_value_a(2);
    g_cur_caridx = cardb_id_to_index(0xe);
    g_s_val_b4c = 0;
    cl_my_flag48 = 1;
    g_confirm_a = 1;
    g_s_carsel2 = cardb_id_to_index(0xe);
    g_s_val_ba0 = 0;
    DAT_007c4b9c = 1;
    g_confirm_b = 1;
    g_opt_d04 = 2;
    g_opt_d00 = 7;
    g_opt_d0c = 0;
    game_init_locale_from_language();
    if (g_lang == 0) {
        DAT_007c3e20 = g_lang;
        rs_cam_cfg = g_lang;
    } else {
        DAT_007c3e20 = 2;
        rs_cam_cfg = 2;
    }
    g_music_vol = 100;
    g_audio_music_vol_b = 100;
    g_sfx_volume = 100;
    g_set_vol_d08 = 100;
    g_set_vol_d04 = 100;
    g_audio_opt_b = 1;
    DAT_007c3cd8 = 1;
    g_cd_mode = 0;
    g_audio_game_track = 0;
    g_audio_cd_track_game = 0;
    g_audio_menu_state = 0;
    g_audio_cd_track_menu = 0;
    g_audio_opt_a = 0;
    if (audio_query_flag_0x20000() != 0)
        g_audio_out_mode = 2;
    else
        g_audio_out_mode = 0;
    g_cardb_audio_slot_a = 1;
    g_audio_slot_b = 2;
    g_audio_slot_c = 3;
    g_opt_d38 = 4;
    g_joy_ndev = 0;
    DAT_007c4720 = 0;
    DAT_007c3d20 = 0;
    g_buffers = 0;
    g_cfg_7c3d3c = 1;
    DAT_007c3d2c = 0;
    DAT_007c3d34 = 1;
    g_flag_7c3d38 = 1;
    DAT_007c3d40 = 0;
    g_glow_disable = 0;
    g_cfg_7c3d48 = 1;
    DAT_007c3d4c = 1;
    g_fov_mode = 0;
    g_port = 0;
    g_modem = 0;
    g_d4d3c = 0;
    g_net_flag_7c4d40 = 0;
    g_sel_w = 0x280;
    g_sel_h = 0x10;
    g_state_2e = 0x3f800000;
    g_gamma_applied = 0x3f800000;
    cl_my_col1 = 0;
    (*(unsigned char *)&g_gamename) = 0;
    cl_my_col2 = 0;
    (*(unsigned char *)&DAT_007c4ba5) = 0;
    (*(unsigned char *)&g_name2) = 0;
    cl_my_col3 = 0x7f;
    (*(unsigned char *)&DAT_007c4ba4) = 0xf;
    (*(unsigned char *)&DAT_007c4ba7) = 0x7f;
    (*(unsigned char *)&DAT_007c4ba6) = 0;
    cl_my_col0 = 0;
    for (i = 0; i < 7; i++)
        (&g_sel_data_p1)[i] = (&g_default_data)[i];
    for (i = 0; i < 7; i++)
        (&g_sel_data_p2)[i] = (&g_default_data)[i];
    strcpy((&g_phone), (&DAT_00598c6c));
    game_noop_a();
    ctrlpreset_apply_defaults_for_devices(0);
    ctrlpreset_apply_defaults_for_devices(1);
    if ((*(int *)&g_dev_base) != 0)
        g_confirm_a = 0;
    g_ffb_set_kick = 100;
    g_ffb_set_surf = 100;
    g_ffb_set_rpm = 0x32;
    (*(int *)&g_ffb_set_cond_a) = 0;
    (*(int *)&g_ffb_set_cond_b) = 100;
    hud_reset_state();
}

/* the SDL build keeps its options in a file of its own, so the original nfs4.exe (another THRASH type at 0x7c3d1c)
   and this one stop resetting each other's video options (spec A04): [SDL] ConfigFile, a bare file name inside
   SaveData, config_sdl.dat by default */
#define SDL_CONFIG_DEFAULT "config_sdl.dat"

static const char *sdl_config_name(void)
{
    static char name[68];
    char buf[260];
    const char *v;

    if (name[0] != 0)
        return name;
    v = sdlp_cfg_str("ConfigFile", buf, sizeof(buf));
    if (v != NULL && v[0] != 0 && strlen(v) <= 64 && strpbrk(v, "\\/:") == NULL && strstr(v, "..") == NULL) {
        strcpy(name, v);
    } else {
        if (v != NULL)
            sdlp_log("config: [SDL] ConfigFile=%s is not a file name of SaveData: using %s", v, SDL_CONFIG_DEFAULT);
        strcpy(name, SDL_CONFIG_DEFAULT);
    }
    return name;
}

/* write config.dat (unless net game / frontend / no disk space) */
/* 0x4c1ea0 */
void game_save_config_file(void)
{
    char path[260];
    char *buf;

    if (quickrace_active())                     /* spec A13: the options of a race of the command line */
        return;
    if (g_quit_type == 0 && g_net == 0) {
        if (fe_check_disk_free_space(0x18a4) != 0 && g_load_abort == 0) {
            buf = mem_alloc((&DAT_00598c6d), 0x18a4, 0);
            if (buf != NULL) {
                memcpy(buf, (&g_backup_hdr), 0x18a4);
                *(int *)(buf + 0xfe0) = 0;
                sprintf(path, "%s%s", main_get_dir_string(1), sdl_config_name());
                file_save_buffer(path, buf, 0x18a4);
                mem_free(buf);
            }
        }
    }
}

/* last-write FILETIME of a file (the 0x741d80 default if it cannot be opened) */
/* 0x4c1f70 */
FileTime8 game_get_file_write_time(char *path)
{
    FileTime8 t;

    t.lo = DAT_00741d80;
    t.hi = DAT_00741d84;
    sdlf_file_write_time(path, &t.lo);          /* spec R03 T08: the platform's (t untouched without the file) */
    return t;
}

/* 1 if file a was written before file b */
/* 0x4c1fe0 */
int game_is_file_older_than(char *path_a, char *path_b)
{
    FileTime8 a, b;

    a = game_get_file_write_time(path_a);
    b = game_get_file_write_time(path_b);
    return a.hi < b.hi || (a.hi == b.hi && a.lo < b.lo);     /* CompareFileTime(a, b) == -1 */
}

/* load config.dat (defaults when missing or of the wrong size), seed rand, detect joysticks */
/* 0x4c2030 */
void game_load_config_file(void)
{
    char path[260];
    char module[260];
    int size = 0;
    int handle = 0;
    int unused = 0;
    char *buf;

    MODULE_PATH(NULL, module, 0x103);
    /* the SDL build's own file; the first time, without it, the original's config.dat (spec A04, D3) */
    sprintf(path, "%s%s", main_get_dir_string(1), sdl_config_name());
    if (file_exists(path) == 0)
        sprintf(path, "%sconfig.dat", main_get_dir_string(1));
    sdlp_log("config: reading %s, saving to %s", path, sdl_config_name());
    timer_dispatch(0);
    if (g_quit_type == 0) {
        if (file_exists(path) != 0)
            file_open_read(path, &handle, &unused, &size);
    }
    timer_dispatch(0);
    if (handle == 0) {
        g_config_defaulted = 1;
        game_reset_config_to_defaults();
    } else if (size == 0x18a4) {
        g_config_defaulted = 0;
        buf = mem_alloc((&DAT_00598c88), size, 0x10);
        file_read(handle, buf, size);
        file_close(handle);
        memcpy((&g_backup_hdr), buf, 0x18a4);
        mem_free(buf);
        g_alt_vol_d00 = g_sfx_volume;
        if (DAT_008287e8 != 0)
            g_cd_mode = 0;
    } else {
        g_config_defaulted = 1;
        file_close(handle);
        nfs4_unlink(path);
        game_reset_config_to_defaults();
    }
    if ((*(int *)&g_backup_hdr) != 0x18a4) {
        g_config_defaulted = 1;
        game_reset_config_to_defaults();
    }
    if ((*(unsigned int *)&g_render_flags) != (*(unsigned int *)&DAT_007c3d1c))
        g_config_defaulted = 1;
    if (g_quit_type != 0)
        g_trackmode = 3;
    rand_set_seed(platform_get_tick_count());
    game_init_locale_from_language();
    g_net_flag_7c4d40 = 0;
    g_islan = platform_return_zero();
    if (DAT_005b9a50 != 0) {
        game_refresh_joystick_config();
        DAT_005b9a50 = 0;
    }
}

/* re-enumerate the joysticks, keep/restore per-device settings in the config (16 slots of 0x88) */
/* 0x4c2200 */
void game_refresh_joystick_config(void)
{
    int dev, axis;
    int changed, old_count, count;
    char *caps;
    int *slot;

    old_count = g_joy_ndev;
    count = dinput_enum_joysticks();
    g_joy_ndev = count;
    DAT_007c4720 = 0;
    if (count == old_count)
        changed = count ^ old_count;
    else
        changed = 1;
    g_joy_ndev = 0;
    timer_dispatch(0);
    for (dev = 0; dev < 16; dev++) {
        caps = dinput_query_joystick_caps(dev);
        timer_dispatch(0);
        if (caps == NULL) {
            memclear(((int *)&g_dev_base) + dev * 0x22, 0x88);
            continue;
        }
        g_joy_ndev++;
        slot = ((int *)&g_dev_base) + dev * 0x22;
        if (slot[0] == *(int *)caps && slot[0xe] == *(int *)(caps + 0x38) &&
            slot[0xf] == *(int *)(caps + 0x3c) && slot[0x10] == *(int *)(caps + 0x40) &&
            strncmp((char *)slot + 4, caps + 4, strlen(caps + 4)) == 0) {
            for (axis = 0; axis < 8; axis++) {
                if ((slot[0x10] & (1 << axis)) != 0) {
                    if (slot[axis * 2 + 0x12] != *(int *)(caps + axis * 8 + 0x48))
                        dinput_write_axis_prop(dev, axis, 0, slot[axis * 2 + 0x12]);
                    if (slot[axis * 2 + 0x13] != *(int *)(caps + axis * 8 + 0x4c))
                        dinput_write_axis_prop(dev, axis, 1, slot[axis * 2 + 0x13]);
                }
            }
        } else {
            changed = 1;
            memcpy(slot, caps, 0x88);
        }
        if ((*caps & 8) != 0) {
            DAT_007c4720++;
            dinput_ff_set_gain(dev, slot[0x11]);
        }
    }
    ffb_create_effects();
    if (changed != 0) {
        ctrlpreset_apply_defaults_for_devices(0);
        ctrlpreset_apply_defaults_for_devices(1);
        if ((*(int *)&g_dev_base) != 0)
            g_confirm_a = 0;
    }
    ctrlcfg_update_binding_status();
}

/* per-resolution video option values (index from the detected video class, halved for the 320x240 renderer) */
/* 0x4c2440 */
void game_init_video_options(void)
{
    unsigned int level;
    int mode;
    ModeRec rec;

    cpu_detect_features();
    level = (*(unsigned int *)&g_audio_quality);
    if ((int)level > 4)
        level = 4;
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        level = level >> 1;
    g_cfg_7c3d3c = (&DAT_005b9be0)[level];
    DAT_007c3d40 = (&DAT_005b9bf4)[level];
    DAT_007c3d2c = (&DAT_005b9c14)[level];
    g_glow_disable = (&DAT_005b9c28)[level];
    DAT_007c3d34 = (&DAT_005b9c3c)[level];
    g_flag_7c3d38 = (&DAT_005b9c46)[level];
    DAT_007c3d4c = (&DAT_005b9c50)[level];
    DAT_007c3d58 = 1;
    g_state_2e = 0x3f800000;
    g_gamma_applied = 0x3f800000;
    g_cfg_7c3d64 = 1;
    g_buffers = 0;
    g_fov_wide = 1;
    DAT_007c3d30 = 1;
    (*(unsigned int *)&DAT_007c3d1c) = (*(unsigned int *)&g_render_flags);
    if (((*(unsigned int *)&g_render_flags) & 1) != 0) {
        g_cfg_7c3d64 = 0;
        DAT_007c3d4c = 0;
        g_cfg_7c3d48 = 0;
        DAT_007c3d34 = 0;
        mode = screen_find_video_mode(0x140, 0x10);
    } else {
        mode = screen_find_video_mode(0x280, 0x10);
    }
    gfxopt_select_mode_by_id(mode);
    rec = call_copy_mode_record();
    if (rec.d[4] != 0) {
        g_cfg_7c3d48 = 1;
    } else {
        DAT_007c3d4c = rec.d[4];
        g_cfg_7c3d48 = rec.d[4];
    }
    g_state_2e = 0x3f800000;
    g_gamma_applied = 0x3f800000;
    hud_reset_state();
}

/* title screen: loads <dir>title_<letter>.qfs (letter by language, 6 for platform variant 1 when 0), draws it as a full frame */
/* 0x4c2670 */
void game_draw_title_screen(void)
{
    char table[8];
    char path[260];
    unsigned int letter;
    void *data;
    unsigned int *entry;

    memcpy(table, &DAT_005b9c60, 8);
    thrashed_init();
    letter = (unsigned char)table[g_language];
    if (platform_is_variant_1() != 0 && letter == 0)
        letter = 6;
    sprintf(path, "%stitle_%c.qfs", main_get_dir_string(0xb), letter);
    data = file_load_with_default_ext(path, 0x10);
    if (data != NULL) {
        entry = (unsigned int *)(fsh_find_entry_by_tag(data, &DAT_00598c98));
        DAT_00741d7c = (short)thrashed_load_image_into_atlas(entry, 0);
        thrashed_begin_frame();
        thrashed_draw_image(DAT_00741d7c, 0, 0);
        thrashed_end_frame();
        mem_free(data);
    }
}

/* shows the title screen (unless config flag 0x7c3c18) and waits for a key or 0x180 timer ticks */
/* 0x4c2740 */
void game_run_title_screen(void)
{
    int elapsed = 0;

    (*(float *)&g_gamma_applied) = (*(float *)&g_state_2e);
    if (g_islan == 0)
        game_draw_title_screen();
    elapsed = 0;
    timer_get_delta();
    fe_key_flush_set(0);
    while (fe_key_poll(1) == 0 && elapsed < 0x180) {
        HL_IDLE();
        sound_tick();
        elapsed += timer_get_delta();
        if (elapsed > 0x180)
            break;
    }
}

/* empty */
/* 0x4c27b0 */
void game_noop_b(void)
{
}

/* switches the video/audio/input state to the front end (saves 0x5c3930/0x5c3934, loads cursors) */
/* 0x4c27c0 */
void game_enter_frontend_mode(void)
{
    render_set_states_default_c();
    render_setstate(3, 0);
    thrashed_clear_all_pages(1, 0);
    DAT_00741d74 = g_default_bpp;
    g_default_bpp = 0x10;
    kbd_clear_raw_mode();
    DAT_00741d78 = (*(int *)&g_config);
    (*(unsigned char *)&g_config) |= 4;
    racesnd_load_frontend_sfx_bank();
    thrashed_init();
    mouse_load_cursor_images();
}

/* undoes game_enter_frontend_mode, applies the player colours and saves the config */
/* 0x4c2820 */
void game_leave_frontend_mode(void)
{
    fe_font_free_all();
    audio_stop_music_wait_a();
    audio_free_sfx_bank0();
    mouse_free_cursor_data();
    g_default_bpp = DAT_00741d74;
    (*(int *)&g_config) = DAT_00741d78;
    game_apply_player_colors();
    game_save_config_file();
    thrashed_clear_cursor_textures();
    thrashed_release_clear_guard();
}

/* career: which screen script the frontend starts in (table 0x5b9c68 main, 0x5b9c7c circuit, 0x5b9c90 other) */
/* 0x4c2870 */
char **game_pick_career_start_screen(void)
{
    CdbTier tier;
    CdbTrophy trophy;
    int n;

    if (g_cdb_pending_flag == 0) {
        if (g_tier_id > 0 && cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier) != 0)
            return (char **)&DAT_005b9c7c;
        n = 0;
        while (cdb_find_tier(&g_player_id, NULL, n, &tier) != 0) {
            if (tier.current_circuit != -1) {
                career_select_event_index_by_id(tier.tierdef_id);
                return (char **)&DAT_005b9c7c;
            }
            n++;
        }
        n = 0;
        while (cdb_find_trophy(&g_player_id, NULL, n, &trophy) != 0) {
            if (cdb_get_trophy_best(g_player_id, trophy.tierdef_id) == -1) {
                career_select_event_index_by_id(trophy.tierdef_id);
                return (char **)&DAT_005b9c7c;
            }
            n++;
        }
        return (char **)&DAT_005b9c68;
    }
    if (g_cdb_pending_188 == -1)
        return (char **)&DAT_005b9c7c;
    return (char **)&DAT_005b9c90;
}

/* runs the front end menu flow (screen list chosen by origin, game type and net state); returns menu_run's result.
   In the "title screen" case (0x5b9a54 set) with 0x825d44 clear the screen list is NULL: the original passes on
   EBX == 0 left over from an earlier `xor ebx,ebx`. */
/* 0x4c29a0 */
int game_run_frontend(int from_race)
{
    char *tab_loadsave[3];
    char *tab_career[3];
    char *tab_split[3];
    char *tab_mult[4];
    char *tab_connect[3];
    char *tab_netlobby[7];
    char *tab_netlog[4];
    char **names = NULL;
    int result = 0;
    unsigned int game_type;
    int from_cmdline = quickrace_front_end();   /* spec A13 */

    memcpy(tab_loadsave, &DAT_005b9ca4, sizeof(tab_loadsave));
    memcpy(tab_career, &DAT_005b9cb0, sizeof(tab_career));
    memcpy(tab_split, &DAT_005b9cbc, sizeof(tab_split));
    memcpy(tab_mult, &DAT_005b9cc8, sizeof(tab_mult));
    memcpy(tab_connect, &DAT_005b9cd8, sizeof(tab_connect));
    memcpy(tab_netlobby, &DAT_005b9ce4, sizeof(tab_netlobby));
    memcpy(tab_netlog, &DAT_005b9d00, sizeof(tab_netlog));
    cardb_reload_cars();
    (*(int *)&g_flags_d30) = 0;
    DAT_007c4d34 = 0;
    (*(void **)&g_mouse_cb) = (void *)mouse_add_button_flags;
    game_noop_b();
    if (g_islan == 0 && g_load_abort == 0 && g_demo_blocked == 0 && DAT_005b9a54 != 0) {
        mad_play_file(&DAT_005b9a58);
        mad_play_file(&DAT_005b9a68);
        mad_reset_idle_timer();
        g_demo_next = 1;
    }
    game_enter_frontend_mode();
    if (DAT_005b9a54 != 0 && g_load_abort == 0) {
        game_run_title_screen();
        if (g_config_defaulted != 0) {
            g_config_defaulted = 0;
            game_init_video_options();
        }
    }
    kbd_flush_queue();
    g_net = 0;
    g_be8 = 0;
    fe_clear_race_tables();
    ghost_clear_loaded_flag();
    if (from_cmdline) {
        names = NULL;                           /* the first screen, as when the game starts */
    } else if (from_race != 0) {
        names = tab_loadsave;
    } else if (DAT_005b9a54 == 0) {
        game_type = (*(unsigned int *)&g_conntype);
        if (game_type == 0) {
            names = tab_career;
            if (g_trackmode == 4)
                names = game_pick_career_start_screen();
        } else if (game_type == 1) {
            names = tab_split;
        } else {
            if (g_d651c == 2) {
                names = tab_netlobby;
                if (npsq_get_state(5) != 0)
                    npsq_post_command(0x17, NULL, 0);
                if (npsq_get_state(4) != 0)
                    npsq_post_command(0xf, NULL, 0);
            } else if (g_net_abort != 0) {
                names = tab_connect;
            } else {
                names = tab_mult;
            }
            g_d4d3c = 0;
            net_pause_session();
        }
    } else if (g_mad_disabled != 0) {
        names = tab_netlog;
    } else {
        names = NULL;
    }
    DAT_005b9a54 = 0;
    g_rand_seed = platform_get_tick_count();
    gfxopt_select_mode_by_id(screen_find_video_mode(g_sel_w, g_sel_h));
    result = menu_run(DAT_00825da0 != 0 ? &DAT_00598c9d : &DAT_00598ca6, names);
    game_leave_frontend_mode();
    return result;
}

/* post-race menu: picks the stream by race mode, runs the "postgame" screen, frees the sound banks */
/* 0x4c2c00 */
int game_run_postgame_menu(void)
{
    int result;

    game_enter_frontend_mode();
    g_net = 0;
    g_cursor_enabled = 1;
    switch (g_trackmode) {
    case 1:
        sound_play_stream_file(g_opt_c9c == 0 ? 2 : 3);
        break;
    case 2:
        sound_play_stream_file(1);
        break;
    default:
        sound_play_stream_file(4);
        break;
    }
    sound_play_stream_file(0);
    result = menu_run(&DAT_00598cac, NULL);
    sound_free_banks();
    results_clear_speech_flags();
    g_cursor_enabled = 0;
    game_leave_frontend_mode();
    return result;
}

/* clear the four 256-byte use-counter tables */
/* 0x4c2ca0 */
void game_clear_used_tables(void)
{
    memclear((&g_used_tables), 0x400);
}

/* pick the least-used entry of table `table` (0..modulo-1), starting at the seed byte, and count it */
/* 0x4c2cc0 */
int game_pick_unused_index(int table, int seed, int modulo)
{
    int start, idx, min_use;

    start = game_get_seed_byte(seed) % modulo;
    min_use = 0;
    idx = start;
    while (min_use < (int)(&g_used_tables)[table * 0x100 + idx]) {
        idx = (idx + 1) % modulo;
        if (idx == start)
            min_use++;
    }
    (&g_used_tables)[table * 0x100 + idx]++;
    return idx;
}

/* count one use of entry idx of table `table` */
/* 0x4c2d50 */
void game_mark_index_used(int table, int idx)
{
    (&g_used_tables)[table * 0x100 + idx]++;
}

/* give the AI car in `slot` the colour of its paint list that is nearest (weighted HSV distance) to rgb */
/* 0x4c2d70 */
void game_pick_nearest_car_color(void *slot, unsigned int rgb)
{
    CC_F32 float best, hue0, sat0, val0, hue, sat, val, dh, ds, dv, len;
    float vec[3];
    int rgba[4];
    int hsv[4];
    unsigned char r, g, b, a;
    int count, i, best_i;
    char *s = slot;

    best = 5000.0f;
    best_i = 0;
    memcpy(rgba, &DAT_00742188, 16);
    memcpy(hsv, &DAT_00742198, 16);
    count = cardb_get_color_count(*(int *)(s + 0x14)) - 1;
    if (count < 1) {
        *(unsigned int *)(s + 0x28) = 0xff00ff00;
        return;
    }
    if (cardb_flag_0x8000(*(int *)(s + 0x14)) != 0) {
        cardb_get_color_rgba(*(int *)(s + 0x14), 0, 0, (unsigned char *)s + 0x28, (unsigned char *)s + 0x29,
                             (unsigned char *)s + 0x2a, (unsigned char *)s + 0x2b);
        return;
    }
    rgba[0] = ((int)rgb >> 16) & 0xff;
    rgba[1] = ((int)rgb >> 8) & 0xff;
    rgba[2] = rgb & 0xff;
    rgba[3] = 0x7f;
    mrc_rgb_to_hsv(rgba, hsv);
    hue0 = (float)(hsv[0] & 0xff);
    sat0 = (float)(hsv[1] & 0xff);
    val0 = (float)(hsv[2] & 0xff);
    for (i = 0; i < count; i++) {
        cardb_get_color_rgba(*(int *)(s + 0x14), i, 0, &r, &g, &b, &a);
        rgba[0] = r;
        rgba[1] = g;
        rgba[2] = b;
        rgba[3] = 0x7f;
        mrc_rgb_to_hsv(rgba, hsv);
        hue = (float)(hsv[0] & 0xff);
        sat = (float)(hsv[1] & 0xff);
        val = (float)(hsv[2] & 0xff);
        dh = fabs(hue0 - hue);
        ds = fabs(sat0 - sat);
        dv = fabs(val0 - val);
        if (dh > 127.0f)
            dh = DAT_00598cb8 - dh;
        dh = dh * DAT_00598cbc;
        ds = DAT_00598cc0 * ds;
        dv = DAT_00598cc0 * dv;
        vec[0] = dh * sat0 * DAT_00598cc4;
        vec[1] = ds * val0;
        vec[2] = dv * DAT_00598cb8;
        len = vec3_length(vec);
        if (len < best) {
            best_i = i;
            best = len;
        }
    }
    cardb_get_color_rgba(*(int *)(s + 0x14), best_i, 0, (unsigned char *)s + 0x28, (unsigned char *)s + 0x29,
                         (unsigned char *)s + 0x2a, (unsigned char *)s + 0x2b);
}

/* AI car id: least-used car of the class list for the difficulty tier, or a fixed car for tiers >= 5 */
/* 0x4c2ff0 */
int game_pick_ai_car_id(int seed)
{
    int idx, car;
    int tier = g_opt_d04;

    if (tier < 5) {
        idx = game_pick_unused_index(1, seed, (&g_class_count)[tier]);
        car = cardb_get_list_car_id(idx % (&g_class_count)[tier], tier);
        game_mark_index_used(1, idx % (&g_class_count)[tier]);
    } else {
        car = tier - 5;
    }
    return car;
}

/* paint index 0..6 (table 2) */
/* 0x4c3080 */
int game_pick_ai_paint(int seed)
{
    return game_pick_unused_index(2, seed, 7);
}

/* special AI paint/profile index 7..14 (table 3) */
/* 0x4c30b0 */
int game_pick_ai_variant_b(int seed)
{
    return game_pick_unused_index(3, seed, 8) + 7;
}

/* traffic is not allowed on tracks 7, 8 and 9 */
/* 0x4c30e0 */
int game_track_allows_traffic(unsigned int track)
{
    if (track == 7 || track == 8 || track == 9)
        return 0;
    return 1;
}

/* traffic car for the current track: picks a character of a per-track string (table 0), 0x32 if none */
/* 0x4c3160 */
int game_pick_traffic_car_index(int seed)
{
    unsigned char *base;
    int idx;

    switch (g_track) {
    case 0: base = (unsigned char *)&DAT_005b9d60; break;
    case 1: base = (unsigned char *)&DAT_005b9d48; break;
    case 2: base = (unsigned char *)&DAT_005b9d70; break;
    case 3: base = (unsigned char *)&DAT_005b9d68; break;
    case 4: base = (unsigned char *)&DAT_005b9d50; break;
    case 5: base = (unsigned char *)&DAT_005b9d58; break;
    case 6: base = (unsigned char *)&DAT_005b9d78; break;
    case 10: base = (unsigned char *)&DAT_005b9d10; break;
    case 0xb:
    case 0xf: base = (unsigned char *)&DAT_005b9d20; break;
    case 0xc:
    case 0x10: base = (unsigned char *)&DAT_005b9d30; break;
    case 0xd: base = (unsigned char *)&DAT_005b9d38; break;
    case 0xe: base = (unsigned char *)&DAT_005b9d18; break;
    case 0x11: base = (unsigned char *)&DAT_005b9d40; break;
    case 0x12: base = (unsigned char *)&DAT_005b9d28; break;
    default: return 0x32;
    }
    idx = game_pick_unused_index(0, seed, (*base));
    return (*(base + 1 + idx));
}

/* racer slot field access (RacerSetup, 0x70 bytes) */
#define SI(off)     (*(int *)(slot + (off)))
#define SU(off)     (*(unsigned int *)(slot + (off)))

/* copy the 3-dword car colour block (defaults or the car's own table) into slot+0x58 */
static void slot_set_dims(char *slot, int *src)
{
    SI(0x58) = src[0];
    SI(0x5c) = src[1];
    SI(0x60) = src[2];
}

static void slot_set_default_tuning(char *slot)
{
    int i;

    for (i = 0; i < 7; i++)
        ((int *)(slot + 0x3c))[i] = (&g_default_data)[i];
}

/* default (local human placeholder) racer in `slot` */
/* 0x4c33c0 */
void game_init_default_racer_slot(void *slot_addr)
{
    char *slot = slot_addr;
    int *colors;

    SI(0x14) = rs_car_skip;
    SI(0x20) = 1;
    colors = (int *)cardb_get_color_table_ptr(SI(0x14));
    slot_set_dims(slot, colors);
    SI(0x64) = 0;
    SI(0x24) = 0;
    slot_set_default_tuning(slot);
    SI(0x18) = 0;
}

/* career human player (player 0/1 of the player table) into `slot` */
/* 0x4c3440 */
void game_init_career_player_slot(void *slot_addr, int idx, int player)
{
    char *slot = slot_addr;
    char *p = NULL;
    CdbCar car;
    int *colors;

    if (player == 0)
        p = (&g_gamename);
    if (player == 1)
        p = (&g_name2);
    SI(0x14) = *(int *)(p + 0x10);
    SI(0x64) = 0;
    SI(0x20) = *(int *)(p + 0x18);
    SI(0x24) = *(int *)(p + 0x1c);
    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    slot[0x28] = car.color_rgba[0];
    slot[0x29] = car.color_rgba[1];
    slot[0x2a] = car.color_rgba[2];
    slot[0x2b] = car.color_rgba[3];
    SI(0x18) = car.upgrade_level;
    SU(0x1c) = 1;
    SI(0x2c) = *(int *)(p + 0x24);
    SI(0x30) = *(int *)(p + 0x28);
    SI(0x34) = *(int *)(p + 0x2c);
    SI(0x38) = *(int *)(p + 0x30);
    strncpy(slot, p, 0xb);
    SI(0x68) = idx;
    slot_set_default_tuning(slot);
    colors = (int *)cardb_get_color_table_ptr(SI(0x14));
    slot_set_dims(slot, colors);
}

/* human racer (player 0/1) into `slot`; in net mode a random paint of car 0x10 */
/* 0x4c3570 */
void game_init_human_racer_slot(void *slot_addr, int idx, int player)
{
    char *slot = slot_addr;
    char *p = NULL;
    int *colors;
    int car_id, paint, i;
    unsigned char r, g, b, a;

    if (player == 0)
        p = (&g_gamename);
    if (player == 1)
        p = (&g_name2);
    SI(0x14) = *(int *)(p + 0x10);
    SI(0x18) = 0;
    SI(0x64) = 0;
    SI(0x20) = *(int *)(p + 0x18);
    SI(0x24) = *(int *)(p + 0x1c);
    if (g_quit_type == 0) {
        slot[0x28] = p[0x20];
        slot[0x29] = p[0x21];
        slot[0x2a] = p[0x22];
        slot[0x2b] = p[0x23];
    } else {
        car_id = 0x10;
        SI(0x14) = cardb_id_ptr_to_index(&car_id);
        do {
            do {
                paint = nfs4_rand() & 7;
            } while (paint == 0);
        } while (paint == 2 || paint == 3);
        DAT_007421a8 = paint;
        cardb_get_color_rgba(SI(0x14), paint, 0, &r, &g, &b, &a);
        slot[0x28] = r;
        slot[0x29] = g;
        slot[0x2a] = b;
        slot[0x2b] = a;
    }
    SI(0x1c) = 1;
    SI(0x2c) = *(int *)(p + 0x24);
    SI(0x30) = *(int *)(p + 0x28);
    SI(0x34) = *(int *)(p + 0x2c);
    SI(0x38) = *(int *)(p + 0x30);
    strncpy(slot, p, 0xb);
    SI(0x68) = idx;
    slot_set_default_tuning(slot);
    if (g_conntype < 2 && g_trackmode != 4 && g_trackmode != 1 && g_trackmode != 2) {
        for (i = 0; i < 7; i++)
            ((int *)(slot + 0x3c))[i] = ((int *)(p + 0x34))[i];
    }
    colors = (int *)cardb_get_color_table_ptr(SI(0x14));
    slot_set_dims(slot, colors);
}

/* special (cop/boss) AI racer; `which` picks the first or second car of the track's pair */
/* 0x4c37a0 */
void game_init_special_ai_slot(void *slot_addr, int seed, int which)
{
    char *slot = slot_addr;

    switch (g_track) {
    case 0:
    case 1:
        SI(0x14) = cardb_id_to_index(which == 0 ? 0x16 : 0xc);
        break;
    case 2:
        if (which == 0)
            SI(0x14) = 0x1f7;
        else
            SI(0x14) = cardb_id_to_index(0x14);
        break;
    case 3:
        if (which == 0)
            SI(0x14) = 0x1f5;
        else
            SI(0x14) = cardb_id_to_index(0x14);
        break;
    case 4:
        SI(0x14) = cardb_id_to_index(which == 0 ? 0x16 : 0x20);
        break;
    case 5:
        SI(0x14) = cardb_id_to_index(which == 0 ? 0x16 : 0x24);
        break;
    case 6:
        if (which == 0)
            SI(0x14) = 0x1f5;
        else
            SI(0x14) = cardb_id_to_index(0x20);
        break;
    case 10:
    case 0xe:
        if (which != 0) {
            SI(0x14) = cardb_id_to_index(0x20);
        } else {
            SI(0x14) = 500;
        }
        break;
    case 0xb:
    case 0xf:
        if (which == 0)
            SI(0x14) = 0x1f6;
        else
            SI(0x14) = cardb_id_to_index(0x24);
        break;
    case 0xc:
    case 0x10:
        if (which == 0)
            SI(0x14) = 0x1f7;
        else
            SI(0x14) = cardb_id_to_index(0x14);
        break;
    case 0xd:
    case 0x11:
        if (which == 0)
            SI(0x14) = 0x1f5;
        else
            SI(0x14) = cardb_id_to_index(0xc);
        break;
    case 0x12:
        if (which == 0)
            SI(0x14) = 0x1f7;
        else
            SI(0x14) = cardb_id_to_index(0x24);
        break;
    default:
        SI(0x14) = 500;
        break;
    }
    SI(0x20) = 1;
    SI(0x1c) = 8;
    SI(0x18) = 0;
    SI(0x6c) = game_pick_ai_variant_b(seed);
    strncpy(slot, aidrv_get_profile_name(slot_addr), 0xb);
    slot_set_default_tuning(slot);
    SI(0x20) = cl_my_flag48;
    SI(0x2c) = g_stat_a;
    SI(0x30) = DAT_007c4b58;
    SI(0x34) = DAT_007c4b5c;
    SI(0x38) = g_confirm_a;
    slot_set_dims(slot, (((int *)&g_zero_vec)));
    SI(0x24) = 0;
}

/* AI racer: class-list car, paint, profile name/colour; type 2 */
/* 0x4c3a20 */
void game_init_ai_racer_slot(void *slot_addr, int idx)
{
    char *slot = slot_addr;

    SI(0x14) = game_pick_ai_car_id(idx);
    SI(0x20) = 1;
    SI(0x64) = 0;
    SI(0x1c) = 2;
    SI(0x18) = 0;
    SI(0x6c) = game_pick_ai_paint(idx);
    SI(0x68) = idx;
    strncpy(slot, aidrv_get_profile_name(slot_addr), 0xb);
    SU(0x24) = game_get_seed_byte(idx) & 1;
    if (cardb_flag_0x100(SI(0x14)) == 0 || g_opt_dir != 0)
        SI(0x24) = 0;
    game_pick_nearest_car_color(slot_addr, aidrv_get_profile_field_14(slot_addr));
    slot_set_default_tuning(slot);
    slot_set_dims(slot, (((int *)&g_zero_vec)));
    SI(0x38) = 0;
}

/* AI opponent `idx` of a career race in `slot`: creates a throw-away player + car record (cdb), rolls a skill
   value inside the circuit's MAM range, picks car and AI profile from it, names it and paints it.
   If all three lists end up empty the original keeps reading past its 3-entry order table (not reproduced). */
/* 0x4c3b10 */
void game_init_career_opponent_slot(void *slot_addr, int idx, CdbCircDef *circ)
{
    char *slot = slot_addr;
    unsigned int order[3];
    CdbPlayer player;
    CdbCar car;
    int list0[50], list1[50], list2[50];
    int n0, n1, n2;
    int *cur;
    int cnt, k, v, r1, r2, j, i;
    CC_F32 float lo, mid, hi;

    memcpy(order, &DAT_005b9d80, 12);
    SU(0x20) = 1;
    SI(0x64) = 0;
    SU(0x1c) = 2;
    SI(0x68) = idx;
    SU(0x24) = game_get_seed_byte(idx) & 1;
    memcpy(slot + 0x3c, (&g_default_data), 28);
    memcpy(slot + 0x58, (((int *)&g_zero_vec)), 12);
    SI(0x38) = 0;
    memset(&player, 0, 0x28);
    cdb_create_player(&player);
    SI(0xc) = player.player_id;
    cdb_delete_records(1, &player.player_id, NULL);
    cdb_delete_records(3, &player.player_id, NULL);
    cdb_set_player_flag1(&player);
    cdb_put_player(&player);
    lo = cdb_get_mam_scaled_s2_c0(circ) * DAT_00598ccc;
    mid = cdb_get_mam_scaled_s2_c1(circ) * DAT_00598ccc;
    hi = cdb_get_mam_scaled_s2_c2(circ) * DAT_00598ccc;
    do {
        r1 = nfs4_rand();
        r2 = nfs4_rand();
        v = r1 % 0x33 + r2 % 0x33;
        v = (int)(v + (mid + DAT_00598cd0));
    } while ((float)v < lo || (float)v > hi);
    career_pick_opponent((float)(v * DAT_00598cd4), (int *)(slot + 0x14), (int *)(slot + 0x18));
    cdb_create_car_record(&player, *cardb_get_id_ptr(SI(0x14)), &car);
    car.upgrade_level = SI(0x18);
    cdb_put_car(&car);
    lo = cdb_get_mam_scaled_s1_c0(circ) * DAT_00598ccc;
    mid = cdb_get_mam_scaled_s1_c1(circ) * DAT_00598ccc;
    hi = cdb_get_mam_scaled_s1_c2(circ) * DAT_00598ccc;
    n0 = aidrv_list_group_members(list0, 0, &g_gamename);
    n1 = aidrv_list_group_members(list1, 1, &g_gamename);
    n2 = aidrv_list_group_members(list2, 2, &g_gamename);
    for (j = 1; j < idx; j++) {
        for (i = 0; i < n0; i++) {
            if (list0[i] == g_racer_setups[j].ai_profile) {
                list0[i] = list0[n0 - 1];
                n0--;
            }
        }
        for (i = 0; i < n1; i++) {
            if (list1[i] == g_racer_setups[j].ai_profile) {
                list1[i] = list1[n1 - 1];
                n1--;
            }
        }
        for (i = 0; i < n2; i++) {
            if (list2[i] == g_racer_setups[j].ai_profile) {
                list2[i] = list2[n2 - 1];
                n2--;
            }
        }
    }
    do {
        r1 = nfs4_rand();
        r2 = nfs4_rand();
        v = r1 % 0x33 + r2 % 0x33;
        v = (int)(v + (mid + DAT_00598cd0));
    } while ((float)v < lo || (float)v > hi);
    if (v > 0x43 && n2 != 0) {
        cur = list2;
        cnt = n2;
    } else if (v > 0x22 && n1 != 0) {
        cur = list1;
        cnt = n1;
    } else {
        cur = list0;
        cnt = n0;
    }
    k = -1;
    while (cnt == 0) {
        k++;
        switch (order[k]) {
        case 0:
            cur = list2;
            cnt = n2;
            break;
        case 1:
            cur = list1;
            cnt = n1;
            break;
        case 2:
            cur = list0;
            cnt = n0;
            break;
        }
    }
    SI(0x6c) = cur[nfs4_rand() % cnt];
    SI(0x38) = 0;
    strncpy(slot, aidrv_get_profile_name(slot_addr), 0xb);
    strncpy(player.name, slot, 0xf);
    game_pick_nearest_car_color(slot_addr, aidrv_get_profile_field_14(slot_addr));
    memcpy(car.color_rgba, slot + 0x28, 4);
    cdb_put_car(&car);
    SU(0x24) = game_get_seed_byte(idx) & 1;
    if (cardb_flag_0x100(SI(0x14)) == 0 || g_opt_dir != 0)
        SU(0x24) = 0;
    cdb_put_player(&player);
}

/* traffic car in `slot` (type 4, no name) */
/* 0x4c4060 */
void game_init_traffic_slot(unsigned char *slot_ptr, int idx)
{
    char *slot = (char *)slot_ptr;

    SI(0x14) = game_pick_traffic_car_index(idx);
    SI(0x1c) = 4;
    SI(0x20) = 1;
    slot[0] = 0;
    SI(0x64) = 0;
    slot_set_default_tuning(slot);
    SI(0x18) = 0;
    slot_set_dims(slot, (((int *)&g_zero_vec)));
    SI(0x38) = 0;
}

/* start positions: g_start_order[i] = grid place of racer i (by group 0..15 of `order`, or identity) */
/* 0x4c40e0 */
int game_assign_start_order(int count, short *order)
{
    int i, group, pos;

    if (order == NULL) {
        for (i = 0; i < count; i++)
            (&g_start_order)[i] = i;
        return i;
    }
    pos = 0;
    group = 0;
    for (;;) {
        for (i = 0; i < count; i++) {
            if (order[g_racer_setups[i].slot_index] == group) {
                (&g_start_order)[i] = pos;
                pos++;
            }
        }
        if (group + 1 > 15)
            break;
        group++;
    }
    return group;
}

/* network human racer n: type 1, default tuning, car flag 8 in +0x64 */
static void grid_setup_net_human(int n)
{
    int i;

    g_racer_setups[n].kind = 1;
    for (i = 0; i < 7; i++)
        ((int *)g_racer_setups[n].tuning)[i] = (&g_default_data)[i];
    g_racer_setups[n].unk_64 = cardb_flag_0x08(g_racer_setups[n].car_index);
}

/* starting grid for race mode 0 (single race) */
/* 0x4c41b0 */
void game_build_grid_mode0(void)
{
    int n, i;

    memclear(&g_mode_d14, 0x10);
    g_cdb_racer_count = 0;
    g_net_slots = 0;
    g_ai_car_limit = 0;
    DAT_007c4d50 = 0;
    g_ai_car_count = 0;
    DAT_007c4d58 = 0;
    g_num_traffic = 0;
    g_num_copters = 0;
    memclear(&DAT_007c4bd8, 8);
    g_tune_nitro = g_cb4;
    g_rbody_sim_flag = g_cb8;
    DAT_007c4cd0 = g_cbc;
    g_hp_mode = 0;
    g_damage_mode = g_cc0;
    if (g_opt_d10 == 0) {
        g_mode_d14 = g_opt_d10;
        g_level_min = g_opt_d10;
        g_level_max = 1;
        g_mode_d18 = 2;
    } else if (g_opt_d10 == 1) {   /* unsigned compare in the original */
        g_level_min = 0;
        g_level_max = 2;
        g_mode_d14 = 0;
        g_mode_d18 = 3;
    } else if (g_opt_d10 == 2) {
        g_mode_d14 = 0;
        g_level_max = 2;
        g_mode_d18 = 4;
        g_level_min = 1;
    }
    n = 0;
    switch (g_conntype) {
    case 0:
        g_local_slot = 0;
        g_local_slot2 = 0;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        n = 1;
        g_ai_car_limit++;
        break;
    case 1:
        g_local_slot = 0;
        g_local_slot2 = 0;
        DAT_007c4d2c = 1;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        g_ai_car_limit++;
        game_init_human_racer_slot(g_racer_setups + 1, 1, 1);
        n = 2;
        g_ai_car_limit++;
        break;
    case 2:
    case 3:
    case 4:
        n = 0;
        g_local_slot = (int)g_packet_session_info.local_slot;
        g_local_slot2 = g_local_slot;
        for (i = 0; i < g_packet_session_info.num_players; i++) {
            grid_setup_net_human(n);
            g_ai_car_limit++;
            n++;
        }
    default:
        break;
    }
    if (g_opt_d00 < 0) {
        g_ai_car_count = 0;
        g_opt_d00 = 0;
    } else {
        g_ai_car_count = 8 - g_ai_car_limit;
        if (g_ai_car_count < g_opt_d00)
            g_opt_d00 = g_ai_car_count;
        else
            g_ai_car_count = g_opt_d00;
    }
    for (i = 0; i < g_ai_car_count; i++) {
        game_init_ai_racer_slot(g_racer_setups + n, n);
        n++;
    }
    if (g_opt_d0c != 0 && game_track_allows_traffic(g_track) != 0) {
        g_num_traffic = 8 - (g_ai_car_count + g_ai_car_limit);
        if (g_num_traffic < 0)
            g_num_traffic = 0;
        for (i = 0; i < g_num_traffic; i++) {
            game_init_traffic_slot((unsigned char *)(g_racer_setups + n), n);
            n++;
        }
    }
    g_net_slots = g_ai_car_limit;
    g_cdb_racer_count = g_ai_car_limit + g_ai_car_count + g_num_traffic;
    game_assign_start_order(g_ai_car_limit + g_ai_car_count, NULL);
    if (1 < g_conntype) {
        DAT_007c4d34 = 0;
        (*(int *)&g_flags_d30) = 0;
    }
}

/* starting grid for race mode 2 (event tables 0x5b9f84, stride 0xc4/0x1c) */
/* 0x4c45c0 */
void game_build_grid_mode2(void)
{
    int i, evt, grp, n, slot_id;
    int local_20, nslots;
    unsigned int local_1c;

    local_1c = 0;
    if (g_ko_ev_b == 0) {
        for (i = 0; i < 0x11; i++)
            (&g_t_bfa)[i] = (short)i;
        memset((((char *)&g_t_c1a)), 1, 0x20);
        memclear(&DAT_007c4bd8, 8);
    }
    memclear(&g_tune_nitro, 0x14);
    grp = g_opt_c9c * 0xc4;
    evt = g_ko_ev_b * 0x1c;
    g_track = (*(int *)((char *)&g_ko_tab_b + evt + grp));
    g_opt_d10 = (*(int *)((char *)&DAT_005b9f98 + evt + grp));
    g_reverse_dir = (*(int *)((char *)&DAT_005b9f88 + evt + grp));
    g_mirror = (*(int *)((char *)&DAT_005b9f8c + evt + grp));
    g_opt_mir = (*(int *)((char *)&DAT_005b9f90 + evt + grp));
    g_opt_dir = (*(int *)((char *)&DAT_005b9f94 + evt + grp));
    memclear(&g_mode_d14, 0x10);
    if (g_opt_c9c == 0) {
        g_level_min = g_opt_c9c;
        g_level_max = 1;
        g_mode_d14 = 1;
    } else if (g_opt_c9c == 1) {
        g_level_max = 2;
        g_mode_d14 = 1;
        g_level_min = 0;
    } else if (g_opt_c9c == 2) {
        g_level_max = g_opt_c9c;
        g_mode_d14 = 1;
        g_level_min = 1;
    }
    g_lap_count = 2;
    g_mode_d18 = (*(int *)((char *)&DAT_005b9f9c + g_ko_ev_b * 0x1c + g_opt_c9c * 0xc4));
    g_cdb_racer_count = 0;
    g_net_slots = 0;
    g_ai_car_limit = 0;
    DAT_007c4d50 = 0;
    g_ai_car_count = 0;
    DAT_007c4d58 = 0;
    g_num_traffic = 0;
    g_num_copters = 0;
    n = 0;
    local_20 = 0;
    switch (g_conntype) {
    case 0:
        g_local_slot = 0;
        g_local_slot2 = 0;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        g_racer_setups[0].slot_index = 0;
        local_1c = (FLAG(0) == 0);
        if (FLAG(0) == 0)
            game_init_default_racer_slot(g_racer_setups + 0);
        n = 1;
        local_20 = 1;
        g_ai_car_limit++;
        break;
    case 1:
        g_local_slot = 0;
        g_local_slot2 = 0;
        DAT_007c4d2c = 1;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        g_racer_setups[0].slot_index = 0;
        local_1c = (FLAG(0) == 0);
        if (FLAG(0) == 0)
            game_init_default_racer_slot(g_racer_setups + 0);
        g_ai_car_limit++;
        game_init_human_racer_slot(g_racer_setups + 1, 1, 1);
        g_racer_setups[1].slot_index = 1;
        if (FLAG(1) == 0) {
            game_init_default_racer_slot(g_racer_setups + 1);
            local_1c++;
        }
        n = 2;
        local_20 = 2;
        g_ai_car_limit++;
        break;
    case 2:
    case 3:
    case 4:
        g_local_slot = (int)g_packet_session_info.local_slot;
        g_local_slot2 = g_local_slot;
        for (i = 0; i < g_packet_session_info.num_players; i++) {
            slot_id = (short)packet_find_slot_by_id((short)i);
            if (slot_id != -1) {
                grid_setup_net_human(n);
                g_racer_setups[n].slot_index = slot_id;
                if (FLAG(slot_id) == 0) {
                    game_init_default_racer_slot(g_racer_setups + n);
                    local_1c++;
                }
                n++;
                g_ai_car_limit++;
            }
        }
        local_20 = 8;
    }
    nslots = 8 - g_ai_car_limit;
    for (i = 0; i < nslots; i++) {
        if (FLAG(local_20) == 0) {
            game_init_ai_racer_slot(g_racer_setups + n, local_20);
            local_1c++;
        } else {
            game_init_ai_racer_slot(g_racer_setups + n, local_20);
            n++;
            g_ai_car_count++;
        }
        local_20++;
    }
    for (; (int)local_1c < g_ko_ev_b; local_1c++)
        g_ai_car_count--;
    g_net_slots = g_ai_car_limit;
    g_cdb_racer_count = g_ai_car_limit + g_ai_car_count;
    game_assign_start_order(g_cdb_racer_count, &g_t_bfa);
    (*(int *)&g_flags_d30) = 0;
    DAT_007c4d34 = 0;
}

/* starting grid for race mode 1 (event tables 0x5b9d8c, stride 0xa8/0x1c) */
/* 0x4c4b30 */
void game_build_grid_mode1(void)
{
    int i, evt, grp, n, slot_id, local_20;

    if (g_ko_ev_a == 0) {
        for (i = 0; i < 0x11; i++)
            (&g_t_c3c)[i] = (short)i;
        memclear(&DAT_007c4bd8, 8);
    }
    grp = g_opt_c9c * 0xa8;
    evt = g_ko_ev_a * 0x1c;
    g_track = (*(int *)((char *)&g_ko_tab_a + evt + grp));
    g_opt_d10 = (*(int *)((char *)&DAT_005b9da0 + evt + grp));
    g_reverse_dir = (*(int *)((char *)&DAT_005b9d90 + evt + grp));
    g_mirror = (*(int *)((char *)&DAT_005b9d94 + evt + grp));
    g_opt_mir = (*(int *)((char *)&DAT_005b9d98 + evt + grp));
    g_opt_dir = (*(int *)((char *)&DAT_005b9d9c + evt + grp));
    memclear(&g_tune_nitro, 0x14);
    memclear(&g_mode_d14, 0x10);
    if (g_opt_c9c == 0) {
        g_level_min = g_opt_c9c;
        g_level_max = 1;
        g_mode_d14 = 1;
    } else if (g_opt_c9c == 1) {
        g_level_max = 2;
        g_mode_d14 = 1;
        g_level_min = 0;
    } else if (g_opt_c9c == 2) {
        g_level_max = g_opt_c9c;
        g_mode_d14 = 1;
        g_level_min = 1;
    }
    g_mode_d18 = (*(int *)((char *)&DAT_005b9da4 + g_ko_ev_a * 0x1c + g_opt_c9c * 0xa8));
    g_cdb_racer_count = 0;
    g_net_slots = 0;
    g_ai_car_limit = 0;
    DAT_007c4d50 = 0;
    g_ai_car_count = 0;
    DAT_007c4d58 = 0;
    g_num_traffic = 0;
    g_num_copters = 0;
    if (g_conntype < 2)
        g_lap_count = 4;
    else
        g_lap_count = 2;
    n = 0;
    local_20 = 0;
    switch (g_conntype) {
    case 0:
        g_local_slot = 0;
        g_local_slot2 = 0;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        n = 1;
        local_20 = 1;
        g_ai_car_limit++;
        break;
    case 1:
        g_local_slot = 0;
        g_local_slot2 = 0;
        DAT_007c4d2c = 1;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        g_ai_car_limit++;
        game_init_human_racer_slot(g_racer_setups + 1, 1, 1);
        n = 2;
        local_20 = 2;
        g_ai_car_limit++;
        break;
    case 2:
    case 3:
    case 4:
        g_local_slot = (int)g_packet_session_info.local_slot;
        g_local_slot2 = g_local_slot;
        for (i = 0; i < g_packet_session_info.num_players; i++) {
            slot_id = packet_find_slot_by_id((short)i);
            if ((short)slot_id != -1) {
                grid_setup_net_human(n);
                g_racer_setups[n].slot_index = (short)slot_id;
                n++;
                g_ai_car_limit++;
            }
        }
        local_20 = 8;
    }
    slot_id = 8 - g_ai_car_limit;
    for (i = 0; i < slot_id; i++) {
        game_init_ai_racer_slot(g_racer_setups + n, local_20);
        n++;
        local_20++;
        g_ai_car_count++;
    }
    g_net_slots = g_ai_car_limit;
    g_cdb_racer_count = g_ai_car_limit + g_ai_car_count;
    game_assign_start_order(g_cdb_racer_count, &g_t_c3c);
    (*(int *)&g_flags_d30) = 0;
    DAT_007c4d34 = 0;
}

/* start-order tables of the grid builders (short[17]) */

/* clears the racer counters (human/AI/traffic totals) and the 0x7c4d24/28 flags */
static void career_reset_counts(void)
{
    g_net_slots = 0;
    g_ai_car_limit = 0;
    DAT_007c4d50 = 0;
    DAT_007c4d58 = 0;
    g_num_traffic = 0;
    g_num_copters = 0;
    g_cdb_racer_count = 0;
    g_ai_car_count = 0;
    g_local_slot = 0;
    g_local_slot2 = 0;
}

/* career race grid (race mode 4): rebuilds the grid from the saved tier record (free tier slot found) or builds a
   new one from the circuit definition (human player in slot 0 + AI opponents), then degrades the saved car damage of
   the opponents and sets the event/track settings. Notes on the original:
   - for circuit kind 1 the loop "while (short at 0x7c4bf8 > skipped) n_ai--" never ends once its condition holds (kept);
   - in the restore path the "profile index" read by the final loop is uninitialised stack in the original (0 here);
   - the rating line goes to the game stdout through fwprintf with a narrow format (original bug). */
/* 0x4c4f40 */
void game_build_grid_career(void)
{
    CdbTier tier;
    CdbTierDef tierdef;
    CdbCircDef circ;
    CdbCar car;
    CdbTrophy trophy;
    int cfg_saved[0x3c7];
    int blk_a[4], blk_b[4];
    int keep_trans, keep_flag, keep_9c;
    int free_slot, kind, rating, i, v, r1, r2, level;
    int slot_n = 0, prof_n = 0, skipped = 0, circuit_id;
    int dmg_lo, dmg_mid, dmg_hi, dmg_size;
    void *dmg_data;
    CC_F32 float circ_f;
    CdbCircEvent *ev;

    memclear(&g_mode_d14, 0x10);
    g_level_min = 0;
    g_level_max = 2;
    g_mode_d14 = 1;
    g_mode_d18 = 1;
    memclear(&g_tune_nitro, 0x14);
    cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    cdb_find_tierdef(&g_tier_id, 0, &tierdef);
    circuit_id = tierdef.circdef_ids[tier.current_circuit];
    cdb_find_circdef(&circuit_id, 0, &circ);
    free_slot = cdb_find_free_tier_slot(&tier);
    kind = cdb_get_record_kind(&circ);
    if (free_slot != 0) {
        /* restore the grid saved in the tier record */
        keep_flag = g_s_val_b4c;
        keep_trans = cl_my_flag48;
        keep_9c = g_opt_c9c;
        memcpy(cfg_saved, &g_lang, 0x3c7 * 4);
        memcpy(blk_a, &g_stat_a, 16);
        memcpy(blk_b, &g_stat_b, 16);
        memcpy(((int *)&g_backup_hdr), (char *)&tier + 0xa0c, 0x629 * 4);
        memcpy(&g_lang, cfg_saved, 0x3c7 * 4);
        memcpy(&g_stat_a, blk_a, 16);
        memcpy(&g_stat_b, blk_b, 16);
        memcpy(&g_racer_setups[0].net_flag_2c, blk_a, 16);
        g_racer_setups[0].flag_24 = keep_flag;
        g_racer_setups[0].trans_mode = keep_trans;
        g_s_val_b4c = keep_flag;
        cl_my_flag48 = keep_trans;
        g_opt_c9c = keep_9c;
        g_local_slot = 0;
        g_local_slot2 = 0;
        if ((unsigned int)kind == 0) {
            game_assign_start_order(g_cdb_racer_count, (&g_t_c3c));
        } else if ((unsigned int)kind == 1) {
            for (i = 1; i < g_cdb_racer_count && FLAG(i) != 0; i++)
                ;
            if (g_cdb_racer_count - 1 > i) {
                memmove(&g_racer_setups[i], &g_racer_setups[i + 1], (g_cdb_racer_count - i - 1) * 0x70);
                memmove(&(&g_t_bfa)[i], &(&g_t_bfa)[i + 1], (g_cdb_racer_count - i) * 2 - 2);
            }
            g_ai_car_count--;
            g_cdb_racer_count--;
            for (i = 1; i < g_cdb_racer_count; i++) {
                FLAG(i) = 1;
                g_racer_setups[i].slot_index = i;
            }
            game_assign_start_order(g_cdb_racer_count, (&g_t_bfa));
        }
    } else {
        g_lap_count = circ.unk_14;
        cdb_find_car(NULL, &g_cur_carid, 0, &car);
        rating = (int)(cardb_get_stat4_scaled(g_cur_caridx, car.upgrade_level) * DAT_00598cf4);
        fprintf((FILE *)NFS4_STDOUT, (char *)&DAT_00598cdc, rating);
        rating = (int)(cardb_get_stat4_scaled(g_cur_caridx, car.upgrade_level) * DAT_00598cf4);
        career_build_opponent_list((int *)&circ, rating);
        if ((unsigned int)kind == 0 || (unsigned int)kind == 2) {
            for (i = 0; i <= 16; i++) {
                if ((unsigned int)kind == 0)
                    (&g_t_c3c)[i] = (short)i;
                else
                    (&g_t_bfa)[i] = (short)i;
            }
            if ((unsigned int)kind == 0)
                memclear(&DAT_007c4bd8, 8);
            career_reset_counts();
            game_init_career_player_slot(&g_racer_setups[slot_n], prof_n, 0);
            slot_n++;
            prof_n++;
            g_ai_car_limit++;
            for (i = 0; i < circ.num_racers; i++) {
                game_init_career_opponent_slot(&g_racer_setups[slot_n], prof_n, &circ);
                slot_n++;
                prof_n++;
                g_ai_car_count++;
            }
            g_net_slots = g_ai_car_limit;
            g_cdb_racer_count = g_ai_car_limit + g_ai_car_count;
            game_assign_start_order(g_cdb_racer_count, (&g_t_c3c));
        } else if ((unsigned int)kind == 1) {
            for (i = 0; i <= 16; i++)
                (&g_t_bfa)[i] = (short)i;
            memset(&FLAG(0), 1, 0x20);
            career_reset_counts();
            game_init_career_player_slot(&g_racer_setups[slot_n], prof_n, 0);
            slot_n++;
            prof_n++;
            g_ai_car_limit++;
            for (i = 0; i < circ.num_racers; i++) {
                if (FLAG(prof_n) != 0) {
                    game_init_career_opponent_slot(&g_racer_setups[slot_n], prof_n, &circ);
                    slot_n++;
                    prof_n++;
                    g_ai_car_count++;
                } else {
                    game_init_career_opponent_slot(&g_racer_setups[slot_n], prof_n, &circ);
                    prof_n++;
                    skipped++;
                }
            }
            while (g_ko_ev_b > skipped)
                g_ai_car_count--;
            g_net_slots = g_ai_car_limit;
            g_cdb_racer_count = g_ai_car_limit + g_ai_car_count;
            game_assign_start_order(g_cdb_racer_count, (&g_t_bfa));
        }
    }
    /* common tail */
    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    g_racer_setups[0].variant = car.upgrade_level;
    g_level_max = 2;
    g_mode_d14 = 1;
    g_level_min = 0;
    circ_f = *(float *)((char *)&circ + 0x6c);
    if (1.0 > circ_f)
        g_opt_d10 = 0;
    else if (circ_f >= DAT_00598cfc)
        g_opt_d10 = 2;
    else
        g_opt_d10 = 1;
    if (kind == 2 && cdb_find_trophy(&g_player_id, &g_tier_id, 0, &trophy) != 0) {
        level = g_opt_d10;
        if (trophy.win_count > 0)
            level++;
        if (trophy.win_count > 1)
            level++;
        if (level > 2)
            level = 2;
        g_opt_d10 = level;
    }
    g_mode_d18 = (int)((circ_f - (double)(int)circ_f) * DAT_00598d04 + DAT_00598d0c);
    for (i = 1; i < g_cdb_racer_count; i++) {
        dmg_lo = (int)(cdb_get_mam_scaled_s0_c0(&circ) * DAT_00598d14);
        dmg_mid = (int)(cdb_get_mam_scaled_s0_c1(&circ) * DAT_00598d14);
        dmg_hi = (int)(cdb_get_mam_scaled_s0_c2(&circ) * DAT_00598d14);
        do {
            r1 = nfs4_rand();
            r2 = nfs4_rand();
            v = r1 % 0x33 + r2 % 0x33 + (dmg_mid - 0x32);
        } while (v < dmg_lo || v > dmg_hi);
        cdb_find_car(&g_racer_setups[i].cdb_key, NULL, 0, &car);
        cdb_load_car_damage_file(g_racer_setups[i].cdb_key, car.serial, &car, &dmg_data, &dmg_size);
        if (dmg_data != NULL) {
            car.damage_part[9] = 0.0f;
            if (v > 0x19) {
                memclear(car.damage_state, 0x10);
                memclear(car.damage_state + 4, 0x40);
            }
            if (v > 0x32)
                memclear(car.damage_part + 4, 0x10);
            if (v > 0x4b)
                memclear(car.damage_part, 0x10);
            cdb_save_car_damage_file(&car, dmg_data, (unsigned int)dmg_size);
        }
    }
    memclear(&g_tune_nitro, 0x14);
    ev = &circ.events[free_slot];
    g_track = ev->track_id;
    g_opt_dir = ev->unk_04;
    g_opt_mir = ev->unk_08;
    g_mirror = ev->unk_0c;
    g_reverse_dir = ev->unk_10;
    for (i = 1; i < g_cdb_racer_count; i++) {
        g_racer_setups[i].flag_24 = game_get_seed_byte(prof_n) & 1;
        if (cardb_flag_0x100(g_racer_setups[i].car_index) == 0 || g_opt_dir != 0)
            g_racer_setups[i].flag_24 = 0;
    }
    DAT_007c4d34 = 0;
    (*(int *)&g_flags_d30) = 0;
    if (DAT_00825d9c != 0)
        g_lap_count = 1;
}

/* starting grid for race mode 3 (cop chase / special event: humans, AI, special AI, traffic counts) */
/* 0x4c5a30 */
void game_build_grid_mode3(void)
{
    int n, k;
    int local_24;
    int traffic_ok;
    unsigned short track_val;

    memclear(&g_mode_d14, 0x10);
    g_num_copters = 1;
    g_cdb_racer_count = 0;
    g_net_slots = 0;
    g_ai_car_limit = 0;
    DAT_007c4d50 = 0;
    g_ai_car_count = 0;
    DAT_007c4d58 = 0;
    g_num_traffic = 0;
    track_val = (&g_car_class_text_ids)[g_track];
    if (track_val < 0x211) {
        g_opt_d10 = 1;
    } else if (track_val < 0x212 || track_val != 0x212) {
        g_opt_d10 = 1;
    } else {
        g_opt_d10 = 2;
    }
    g_level_min = 0;
    g_level_max = 2;
    g_mode_d14 = 0;
    g_mode_d18 = 3;
    g_tune_nitro = 0;
    g_damage_mode = g_cc0;
    g_rbody_sim_flag = 0;
    g_hp_mode = g_cc4;
    DAT_007c4cd0 = 0;
    memclear(&DAT_007c4bd8, 8);
    n = 0;
    switch (g_conntype) {
    case 0:
        g_local_slot = 0;
        g_local_slot2 = 0;
        g_lap_mode = g_pursuit;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        if (cardb_flag_0x10(g_cur_caridx) == 0) {
            DAT_007c4d58 = 5;
            g_ai_car_limit++;
            g_ai_car_count = 1;
        } else {
            g_racer_setups[0].kind |= 8;
            DAT_007c4d58 = 4;
            g_ai_car_count = 2;
            DAT_007c4d50++;
        }
        g_num_traffic = 2;
        if (g_pursuit == 1) {
            g_ai_car_count--;
            g_num_traffic = 3;
        }
        n = 1;
        local_24 = 0;
        break;
    case 1:
        g_local_slot = 0;
        g_local_slot2 = 0;
        DAT_007c4d2c = 1;
        game_init_human_racer_slot(g_racer_setups + 0, 0, 0);
        if (cardb_flag_0x10(g_cur_caridx) == 0) {
            g_ai_car_limit++;
        } else {
            g_racer_setups[0].kind |= 8;
            DAT_007c4d50++;
        }
        game_init_human_racer_slot(g_racer_setups + 1, 1, 1);
        if (cardb_flag_0x10(g_s_carsel2) == 0) {
            g_ai_car_limit++;
        } else {
            g_racer_setups[1].kind |= 8;
            DAT_007c4d50++;
        }
        n = 2;
        if (g_ai_car_limit == 2) {
            DAT_007c4d58 = 5;
            g_ai_car_count = 0;
            g_num_traffic = 1;
            g_lap_mode = 6;
            local_24 = 0;
            n = 2;
        } else if (DAT_007c4d50 == 2) {
            g_ai_car_count = DAT_007c4d50;
            g_num_traffic = DAT_007c4d50;
            DAT_007c4d58 = 0;
            g_lap_mode = 4;
            local_24 = 0;
        } else {
            DAT_007c4d58 = 0;
            g_ai_car_count = 0;
            g_num_traffic = 4;
            g_lap_mode = 5;
            local_24 = 0;
        }
        break;
    case 2:
    case 3:
    case 4:
        g_local_slot = (int)g_packet_session_info.local_slot;
        g_local_slot2 = g_local_slot;
        for (local_24 = 0; local_24 < g_packet_session_info.num_players; local_24++) {
            grid_setup_net_human(n);
            if (cardb_flag_0x10(g_racer_setups[n].car_index) == 0) {
                g_ai_car_limit++;
            } else {
                g_racer_setups[n].kind |= 8;
                DAT_007c4d50++;
            }
            n++;
        }
        if (DAT_007c4d50 != 0) {
            if (g_ai_car_limit == 0) {
                g_lap_mode = 7;
                if (DAT_007c4d50 < 5)
                    g_num_traffic = 1;
                else
                    g_num_traffic = g_ai_car_limit;
                g_ai_car_count = (8 - g_num_traffic) - DAT_007c4d50;
                if (5 < g_ai_car_count)
                    g_ai_car_count = 5;
                if (g_ai_car_count < 2)
                    g_ai_car_count = 1;
                local_24 = 0;
            } else {
                g_num_traffic = (8 - g_ai_car_limit) - DAT_007c4d50;
                g_lap_mode = 8;
                if (4 < g_num_traffic)
                    g_num_traffic = 4;
                if (g_num_traffic < 1)
                    g_num_traffic = 0;
                local_24 = 0;
            }
            break;
        }
        g_lap_mode = 9;
        if (g_ai_car_limit < 4)
            g_num_traffic = 1;
        else
            g_num_traffic = DAT_007c4d50;
        DAT_007c4d58 = (8 - g_num_traffic) - g_ai_car_limit;
        if (5 < DAT_007c4d58)
            DAT_007c4d58 = 5;
        if (DAT_007c4d58 < 2)
            DAT_007c4d58 = 1;
    default:
        local_24 = 0;
    }
    for (; local_24 < g_ai_car_count; local_24++) {
        game_init_ai_racer_slot(g_racer_setups + n, n);
        n++;
    }
    if (g_ai_car_limit == 1 && (g_opt_d04 == 3 || g_opt_d04 == 4))
        traffic_ok = 0;
    else
        traffic_ok = 1;
    for (local_24 = 0; local_24 < DAT_007c4d58; local_24++) {
        if (g_quit_type == 0) {
            if (traffic_ok != 0 && local_24 % 3 == 2)
                k = 1;
            else
                k = 0;
        } else {
            k = 1;
        }
        game_init_special_ai_slot(g_racer_setups + n, n, k);
        n++;
    }
    if (game_track_allows_traffic(g_track) == 0) {
        g_num_traffic = 0;
    } else {
        for (local_24 = 0; local_24 < g_num_traffic; local_24++) {
            game_init_traffic_slot((unsigned char *)(g_racer_setups + n), n);
            n++;
        }
    }
    g_net_slots = g_ai_car_limit + DAT_007c4d50;
    g_cdb_racer_count = g_net_slots + DAT_007c4d58 + g_ai_car_count + g_num_traffic;
    game_assign_start_order(g_ai_car_limit + g_ai_car_count, NULL);
    if ((unsigned int)g_lap_mode == 0) {
        DAT_007c4cb1 = 1;
        DAT_007c4cb3 = 0;
        g_net_byte = 1;
        DAT_007c4cac = g_lap_count + 1;
        DAT_007c4cb0 = 1;
        DAT_007c4ca8 = (g_ai_car_count + g_ai_car_limit) * DAT_007c4cac;
    } else {
        if ((unsigned int)g_lap_mode < 2) {
            DAT_007c4cac = 1;
            DAT_007c4cb1 = 1;
            DAT_007c4cb3 = 1;
            g_net_byte = 0;
        } else if (g_lap_mode == 2) {
            DAT_007c4cb1 = 0;
            DAT_007c4cb3 = 1;
            g_net_byte = 1;
            DAT_007c4cac = 999;
        } else {
            DAT_007c4cac = g_lap_count + 1;
            DAT_007c4cb1 = 1;
            DAT_007c4cb3 = 0;
            g_net_byte = 1;
        }
        DAT_007c4cb0 = 0;
        DAT_007c4ca8 = 999;
    }
    if (1 < g_conntype) {
        DAT_007c4d34 = 0;
        (*(int *)&g_flags_d30) = 0;
    }
}

/* byte i of the 256-entry seed table, offset by the race seed */
/* 0x4c61f0 */
int game_get_seed_byte(int i)
{
    int k = (*(int *)&g_rand_seed) + i;

    k = k % 0x100;
    return (*(unsigned char *)((char *)&DAT_005b9ac8 + k));
}

/* build the starting grid for the current race mode and convert it to the config ids */
/* 0x4c6250 */
void game_build_grid(void)
{
    packet_wait_all_acks(0x3c, 0xd, NULL);
    cardb_build_class_lists();
    game_clear_used_tables();
    rand_set_seed(g_rand_seed);
    nfs4_srand(nfs4_time(NULL));
    g_be8 = 0;
    switch (g_trackmode) {
    case 0:
        game_build_grid_mode0();
        break;
    case 1:
        game_build_grid_mode1();
        break;
    case 2:
        game_build_grid_mode2();
        break;
    case 3:
        game_build_grid_mode3();
        break;
    case 4:
        game_build_grid_career();
    }
    DAT_007c3c14 = raceres_get_string_by_id(g_track);
    g_best_lap = DAT_007c3c14;
    gamedata_config_racers_to_ids((int *)(&g_backup_hdr));
}
