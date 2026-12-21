/* seg083: in-race pause menu and its sub screens (pause_*). Original module between the results and fonts screens. */
#include "nfs4.h"
#include <string.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* menu entry (MenuEntry) raw fields: flags byte at +8 (bit0 disabled, bit7 hidden), y at +0xe */
#define EFLAGS(e)    (*((unsigned char *)(e) + 8))
#define EY(e)        (*(short *)((unsigned char *)(e) + 0xe))
#define EDW(e, off)  (*(void **)PSLOT(MenuEntry, e, off))   /* pointer slots of the entry (ptr64) */
#define FIND(screen, name) ((unsigned char *)ui_find_entry_by_name((screen), (name)))
#define CBF(name, addr)     ((void *)(name))   /* CB with the function name (the function itself) */


/* hide the optional "HideMe*" entries (stops at the first one that is missing) */
/* 0x494f70 */
void pause_hide_ghideme_entries(MenuScreen *screen)
{
    unsigned char *e;

    e = FIND(screen, "HideMe");
    if (e != NULL) {
        EFLAGS(e) |= 0x80;
        e = FIND(screen, "HideMeToo");
        if (e != NULL) {
            EFLAGS(e) |= 0x80;
            e = FIND(screen, "HideMe3");
            if (e != NULL) {
                EFLAGS(e) |= 0x80;
                e = FIND(screen, "HideMe4");
                if (e != NULL) {
                    EFLAGS(e) |= 0x80;
                    e = FIND(screen, "HideMe5");
                    if (e != NULL) {
                        EFLAGS(e) |= 0x80;
                        e = FIND(screen, "HideMe6");
                        if (e != NULL)
                            EFLAGS(e) |= 0x80;
                    }
                }
            }
        }
    }
}

/* callback of the two-button confirm menu (yes = stored result code, no = back to the pause menu) */
/* 0x495040 */
unsigned int pause_confirm_menu_cb(unsigned int event, unsigned char *handled)
{
    int sel;
    unsigned int ret = 0;

    if (event == 0)
        return ret;
    if (event < 2) {
        sel = ui_get_selected_button();
        if (sel == 0) {
            if (handled != NULL)
                *handled = 1;
            ret = g_confirm_code;
        } else {
            if (sel == 1) {
                if (handled != NULL)
                    *handled = 1;
            } else if (handled != NULL) {
                *handled = 0;
            }
            ret = 2;
        }
    } else if (event == 3) {
        if (handled != NULL)
            *handled = 1;
        return 2;
    }
    return ret;
}

/* show the "are you sure" menu: title text, yes, no */
/* 0x4950d0 */
void pause_show_confirm_menu(int title_text_id, int result_code)
{
    g_confirm_code = result_code;
    DAT_00729ce0 = text_get(title_text_id);
    DAT_00729ce4 = text_get(0x2fb);
    DAT_00729ce8 = text_get(0x2fc);
    ui_show_menu(1, &DAT_00729ce0, 2, &DAT_00729ce4, 0, 1, 0, CBF(pause_confirm_menu_cb, 0x495040));
}

/* callback of the pause menu: row -> result code (table 0x729d38) or confirm text id (table 0x729d58) */
/* 0x495140 */
unsigned int pause_menu_cb(unsigned int event, unsigned char *handled)
{
    int sel;

    if (event == 0)
        return 0;
    if (event < 2) {
        sel = ui_get_selected_button();
        if (sel < 0) {
            if (handled != NULL)
                *handled = 0;
        } else {
            if ((&DAT_00729d58)[sel] == 0) {
                if (handled != NULL)
                    *handled = 1;
                return (&DAT_00729d38)[sel];
            }
            pause_show_confirm_menu((&DAT_00729d58)[sel], (&DAT_00729d38)[sel]);
            if (handled != NULL)
                *handled = 0;
        }
        return 2;
    }
    if (event == 3) {
        if (handled != NULL)
            *handled = 1;
        return 2;
    }
    return 0;
}

/* build and show the pause menu; rows and result tables depend on the game mode */
/* 0x495210 */
unsigned int pause_show_menu(void)
{
    int a, b, c;
    int count;
    int tm;
    unsigned int can_continue;

    a = (g_conntype > 1 && g_is_host == 0);
    b = (g_conntype > 1 && g_is_host != 0);
    c = (g_net >= 2);
    tm = 0x331;
    count = 0;
    DAT_00729cec = text_get(0x3fe);
    if (g_trackmode != 0) {
        if ((unsigned int)g_trackmode < 2)
            tm = 0x10e;
        else if (g_trackmode == 2)
            tm = 0x10f;
    }
    if (c == 0) {
        if (a) {
            count = 3;
            DAT_00729cf0 = text_get(g_d651c == 2 ? 0x5d : 2);
            DAT_00729cf4 = text_get(0x412);
            DAT_00729cf8 = text_get(0x2fd);
            DAT_00729d38 = 0xb;
            DAT_00729d3c = 10;
            DAT_00729d40 = 2;
            DAT_00729d58 = 0x333;
            DAT_00729d60 = 0;
            DAT_00729d5c = 0x10d;
        } else if (b) {
            count = 4;
            DAT_00729cf0 = text_get(0x3ff);
            DAT_00729cf4 = text_get(g_d651c == 2 ? 0x5d : 0x400);
            DAT_00729cf8 = text_get(0x412);
            DAT_00729cfc = text_get(0x2fd);
            DAT_00729d38 = 0xc;
            DAT_00729d40 = 10;
            DAT_00729d44 = 2;
            DAT_00729d3c = 0xb;
            DAT_00729d58 = tm;
            DAT_00729d5c = tm;
            DAT_00729d60 = 0x10d;
            DAT_00729d64 = 0;
        } else if (g_trackmode == 4) {
            count = 3;
            DAT_00729cf0 = text_get(0x400);
            DAT_00729cf4 = text_get(0x412);
            DAT_00729cf8 = text_get(0x2fd);
            DAT_00729d38 = 0xb;
            DAT_00729d3c = 10;
            DAT_00729d40 = 2;
            DAT_00729d58 = 0x120;
            DAT_00729d5c = 0x10d;
            DAT_00729d60 = 0;
        } else if (g_be8 == 0 || g_conntype > 1) {
            count = 4;
            DAT_00729cf0 = text_get(0x3ff);
            DAT_00729cf4 = text_get(0x400);
            DAT_00729cf8 = text_get(0x412);
            DAT_00729cfc = text_get(0x2fd);
            DAT_00729d38 = 0xc;
            DAT_00729d3c = 0xb;
            DAT_00729d44 = 2;
            DAT_00729d40 = 10;
            DAT_00729d58 = tm;
            DAT_00729d5c = tm;
            DAT_00729d60 = 0x10d;
            DAT_00729d64 = 0;
        } else {
            count = 5;
            DAT_00729cf0 = text_get(0x438);
            DAT_00729cf4 = text_get(0x3ff);
            DAT_00729cf8 = text_get(0x400);
            DAT_00729cfc = text_get(0x412);
            DAT_00729d00 = text_get(0x2fd);
            DAT_00729d38 = 0xd;
            DAT_00729d40 = 0xb;
            DAT_00729d44 = 10;
            DAT_00729d48 = 2;
            DAT_00729d58 = 0x331;
            DAT_00729d3c = 0xc;
            DAT_00729d5c = tm;
            DAT_00729d60 = tm;
            DAT_00729d64 = 0x10d;
            DAT_00729d68 = 0;
        }
    } else if (g_853b40 == 0) {
        count = 3;
        if (g_853b38 == 0) {
            DAT_00729cf0 = text_get(0x3ff);
            DAT_00729d38 = 0xc;
        } else {
            DAT_00729cf0 = text_get(0x400);
            DAT_00729d38 = 0xb;
        }
        DAT_00729cf4 = text_get(0x412);
        DAT_00729cf8 = text_get(0x2fd);
        DAT_00729d40 = 2;
        DAT_00729d58 = 0x332;
        DAT_00729d5c = 0x10d;
        DAT_00729d60 = 0;
        DAT_00729d3c = 10;
    } else if (g_trackmode == 4) {
        count = 3;
        DAT_00729cf0 = text_get(0x400);
        DAT_00729cf4 = text_get(0x412);
        DAT_00729cf8 = text_get(0x2fd);
        DAT_00729d3c = 10;
        DAT_00729d40 = 2;
        DAT_00729d58 = 0;
        DAT_00729d5c = 0x10d;
        DAT_00729d60 = 0;
        DAT_00729d38 = 0xb;
    } else {
        can_continue = raceres_can_continue();
        count = 4;
        DAT_00729cf0 = text_get(0x3ff);
        DAT_00729cf4 = text_get(0x400);
        DAT_00729cf8 = text_get(0x412);
        DAT_00729cfc = text_get(0x2fd);
        DAT_00729d38 = 0xc;
        DAT_00729d3c = 0xb;
        DAT_00729d40 = 10;
        DAT_00729d44 = 2;
        DAT_00729d58 = 0;
        if (can_continue == 0)
            tm = 0x331;
        DAT_00729d60 = 0x10d;
        DAT_00729d64 = 0;
        DAT_00729d5c = tm;
    }
    if (count != 0)
        ui_show_menu(1, &DAT_00729cec, count, &DAT_00729cf0, 0, count - 1, 1, CBF(pause_menu_cb, 0x495140));
    return 2;
}

/* restart button callback: confirm "restart race" (text 0x40d, result code 0xe) */
/* 0x495810 */
unsigned int pause_show_confirm_menu_40d(void)
{
    pause_show_confirm_menu(0x40d, 0xe);
    return 2;
}

/* SAVE_REPLAY button callback */
/* 0x495840 */
unsigned int pause_open_save_replay_dialog(void)
{
    if (g_net == 0)
        replay_save_to_file();
    ui_show_save_dialog(2);
    return 2;
}

/* SAVE_GAME button callback: save dialog type depends on the track mode */
/* 0x495880 */
unsigned int pause_open_save_game_dialog(void)
{
    if (g_trackmode != 0) {
        if ((unsigned int)g_trackmode < 2)
            ui_show_save_dialog(1);
        else if (g_trackmode == 2)
            ui_show_save_dialog(0);
    }
    return 2;
}

/* callback of the quit menu: first button quits (0xd), anything else resumes (0xf) */
/* 0x4958d0 */
unsigned int pause_quit_menu_cb(unsigned int event, unsigned char *handled)
{
    int sel;
    unsigned int ret = 0;

    if (event == 0)
        return ret;
    if (event < 2) {
        sel = ui_get_selected_button();
        if (sel == 0) {
            if (handled != NULL)
                *handled = 1;
            standing_mark_first_racer_done();
            ret = 0xd;
        } else {
            if (sel == 1) {
                if (handled != NULL)
                    *handled = 1;
            } else if (handled != NULL) {
                *handled = 1;
            }
            ret = 0xf;
        }
    } else if (event == 3) {
        if (handled != NULL)
            *handled = 1;
        return 0xf;
    }
    return ret;
}

/* show the quit menu: title, yes, no (the arguments of the caller are not used) */
/* 0x495970 */
void pause_show_quit_menu(void)
{
    DAT_00729d10 = text_get(g_flag_661a84 == 0 ? 0x42 : 0x41);
    DAT_00729d14 = text_get(0x3d4);
    DAT_00729d18 = text_get(0x325);
    ui_show_menu(1, &DAT_00729d10, 2, &DAT_00729d14, 0, 1, 0, CBF(pause_quit_menu_cb, 0x4958d0));
}

/* append " - " and the text 0x3dc to the title buffer after copying text `id` */
static void build_title(char *buf, int id, char *sep)
{
    strcpy(buf, text_get(id));
    strcat(buf, sep);
    strcat(buf, text_get(0x3dc));
}

/* init of the pause screen: save buttons, title, quit/restart buttons, HUD entries */
/* 0x4959e0 */
unsigned int pause_screen_init(MenuScreen *screen)
{
    unsigned char *e;
    int x = 0, w = 0;
    char *title = &DAT_00729d78;

    fe_text_set_params23(0.6);
    e = FIND(screen, "SAVE_GAME");
    if (g_conntype != 1)
        EY(e) = 0x122;
    if (g_conntype <= 1 && g_net == 0 && g_trackmode == 1) {
        EFLAGS(e) &= 0x7e;
        EDW(e, 0x5c) = text_get(0x439);
        EDW(e, 0x84) = CBF(pause_open_save_game_dialog, 0x495880);
    } else if (g_conntype <= 1 && g_net == 0 && g_trackmode == 2) {
        EFLAGS(e) &= 0x7e;
        EDW(e, 0x5c) = text_get(0x43a);
        EDW(e, 0x84) = CBF(pause_open_save_game_dialog, 0x495880);
    } else {
        EFLAGS(e) |= 0x81;
    }
    e = FIND(screen, "SAVE_REPLAY");
    if (g_conntype != 1)
        EY(e) = 0x104;
    if (replay_can_save() == 0) {
        EFLAGS(e) |= 1;
    } else {
        EFLAGS(e) &= 0xfe;
        EDW(e, 0x84) = CBF(pause_open_save_replay_dialog, 0x495840);
    }
    e = FIND(screen, "pstitle");
    switch (g_trackmode) {
    case 0:
        build_title(title, 0x30c, (char *)&DAT_0059746b);
        break;
    case 1:
        build_title(title, 0x30d, (char *)&DAT_0059746f);
        break;
    case 2:
        build_title(title, 0x30e, (char *)&DAT_00597473);
        break;
    case 3:
        build_title(title, 0x30f, (char *)&DAT_00597477);
        break;
    case 4:
        build_title(title, 0x1e1, (char *)&DAT_0059747b);
        break;
    default:
        strcpy(title, text_get(0x336));
        break;
    }
    EDW(e, 0x58) = title;
    if (g_quit_type != 0) {
        e = FIND(screen, "PSE_QUITBUTTON");
        EDW(e, 0x60) = &DAT_0059748e;
    } else {
        e = FIND(screen, "PSE_QUITBUTTON");
        EDW(e, 0x84) = CBF(pause_show_menu, 0x495210);
    }
    e = FIND(screen, "PSE_RESTARTBUTTON");
    if ((g_conntype <= 1 || (g_is_host != 0 && g_d651c != 2)) && (g_net == 0 || g_853b40 != 0) && g_trackmode != 4) {
        EDW(e, 0x84) = CBF(pause_show_confirm_menu_40d, 0x495810);
        EFLAGS(e) &= 0x7e;
    } else {
        EFLAGS(e) |= 0x81;
    }
    e = FIND(screen, "PSE_LAUNCHCAREDIT");
    if (e != NULL)
        EFLAGS(e) |= 0x80;
    e = FIND(screen, "PSE_AITUNER");
    if (e != NULL)
        EFLAGS(e) |= 0x80;
    if (g_conntype == 1) {
        e = FIND(screen, "Hud");
        if (e != NULL)
            EFLAGS(e) |= 0x80;
        e = FIND(screen, "Hud_p1");
        if (e != NULL)
            EFLAGS(e) &= 0x7f;
        e = FIND(screen, "Hud_p2");
        if (e != NULL)
            EFLAGS(e) &= 0x7f;
    } else {
        e = FIND(screen, "Hud");
        if (e != NULL)
            EFLAGS(e) &= 0x7f;
        e = FIND(screen, "Hud_p1");
        if (e != NULL)
            EFLAGS(e) |= 0x80;
        e = FIND(screen, "Hud_p2");
        if (e != NULL)
            EFLAGS(e) |= 0x80;
    }
    e = FIND(screen, "PS_CONTROLS");
    screen_rect_get(&g_screen_rect, &x, &x, &w, &x);
    if (g_conntype == 1 && w < 0x280)
        EFLAGS(e) |= 1;
    else
        EFLAGS(e) &= 0xfe;
    pause_hide_ghideme_entries(screen);
    return 0;
}

/* second variant of the save-replay setup (SAVE_REPLAY entry at 0x597500) */
/* 0x495ff0 */
unsigned int pause_screen_init_save_replay(MenuScreen *screen)
{
    unsigned char *e;

    e = FIND(screen, "SAVE_REPLAY");
    if (g_conntype != 1)
        EY(e) = 0x104;
    if (replay_can_save() == 0) {
        EFLAGS(e) |= 1;
    } else {
        EFLAGS(e) &= 0xfe;
        EDW(e, 0x84) = CBF(pause_open_save_replay_dialog, 0x495840);
    }
    return 0;
}

/* 0x496060 */
unsigned int pause_stub_return_0_496060(void)
{
    return 0;
}

/* disable the "AudioB" entry when DAT_007c3c18 is set */
/* 0x496080 */
unsigned int pause_screen_init_flagged_entry(MenuScreen *screen)
{
    unsigned char *e;

    fe_text_set_params23(0.6);
    e = FIND(screen, "AudioB");
    if (g_islan != 0)
        EFLAGS(e) |= 1;
    return 0;
}

/* 0x4960c0 */
unsigned int pause_stub_return_0_4960c0(void)
{
    return 0;
}

/* cancel button key callback of the controls screen: key 0xd (enter) means the changes are dropped */
/* 0x4960e0 */
int pause_controls_cancel_cb(void *a, MenuScreen *b, short key)
{
    if (key == 0xd)
        g_ctrl_ok = 0;
    return fewid_button_key((MenuEntryButton *)a, b, key);
}

/* controls screen: back up the bindings (0x98 bytes), disable force feedback / deadzone rows as needed */
/* 0x496120 */
unsigned int pause_controls_screen_init(MenuScreen *screen)
{
    unsigned char *e;

    fe_text_set_params23(0.6);
    g_ctrl_ok = 1;
    bcopy(ctrlpreset_get_settings(g_conntype), &DAT_0068c344, 0x98);
    e = FIND(screen, "CTRL1_FORCEFEED");
    if ((g_dev_base & 8) == 0)
        EFLAGS(e) |= 1;
    e = FIND(screen, "CTRL1_DEADZONE");
    if ((*(int *)&g_dev_base) == 0)
        EFLAGS(e) |= 1;
    e = FIND(screen, "cancel");
    EDW(e, 0x48) = CBF(pause_controls_cancel_cb, 0x4960e0);
    return 0;
}

/* controls screen exit: restore the backup unless the bindings were accepted and complete */
/* 0x4961c0 */
unsigned int pause_controls_screen_exit(void)
{
    void *dst;
    int n;

    dst = ctrlpreset_get_settings(g_conntype);
    if (g_ctrl_ok != 0 && ctrlcfg_all_actions_bound() != 0) {
        ffb_find_player_car_for_device();
    } else {
        n = 0x98;
        if (g_conntype != 1)
            n >>= 1;
        bcopy(&DAT_0068c344, dst, n);
    }
    ctrlpoll_load_bindings_from_config();
    return 0;
}

/* WIDESCREEN_BUTTON callback */
/* 0x496230 */
unsigned int pause_apply_graphics_change(void)
{
    screen_setup_view_rects();
    return 2;
}

/* graphics screen: back up the settings (0xf1c bytes) and enable/disable entries from the hardware flags */
/* 0x496260 */
unsigned int pause_graphics_screen_init(MenuScreen *screen)
{
    unsigned char *e;

    memcpy(&DAT_00729e78, ((char *)&g_lang), 0xf1c);
    fe_text_set_params23(0.6);
    gfxopt_refresh_gamma_slider(screen);
    e = FIND(screen, "GAMMA_INTENSITY");
    EDW(e, 0x88) = CBF(gfxopt_gamma_slider_changed, 0x487b20);
    e = FIND(screen, (g_render_flags & 1) ? "GRAPH_LENSFLARE" : "GRAPH_PERSP");
    EFLAGS(e) |= 1;
    if (g_gfx_fog == 0) {
        e = FIND(screen, "GRAPH_FOG");
        EFLAGS(e) |= 1;
    }
    e = FIND(screen, "WIDESCREEN_BUTTON");
    if (g_conntype == 1)
        EFLAGS(e) |= 1;
    else
        EDW(e, 0x84) = CBF(pause_apply_graphics_change, 0x496230);
    e = FIND(screen, "CARSHADE");
    if (g_render_flags & 1)
        EFLAGS(e) |= 1;
    e = FIND(screen, "Z_BUFFER");
    if (g_gfx_zbuf != 0)
        EFLAGS(e) &= 0xfe;
    else
        EFLAGS(e) |= 1;
    e = FIND(screen, "PROJ_TEX");
    if (g_gfx_zbuf != 0)
        EFLAGS(e) &= 0xfe;
    else
        EFLAGS(e) |= 1;
    return 0;
}

/* enable the PROJ_TEX entry only with a z-buffer and DAT_007c3d48 set */
/* 0x4963b0 */
unsigned int pause_update_proj_tex_entry(MenuScreen *screen)
{
    unsigned char *e;

    e = FIND(screen, "PROJ_TEX");
    if (g_gfx_zbuf != 0 && g_cfg_7c3d48 != 0)
        EFLAGS(e) &= 0xfe;
    else
        EFLAGS(e) |= 1;
    return 0;
}

/* cancel on the graphics screen: restore the backed up settings, redo the view rects if the mode changed */
/* 0x496400 */
unsigned int pause_graphics_cancel_cb(MenuScreen *entry)
{
    int idx, changed;
    unsigned char *ent;

    changed = 0;
    idx = *(short *)((char *)entry + 0x1a) + *(short *)((char *)entry + 0x18);
    ent = (unsigned char *)&g_menu_entries + idx * PSIZE(MenuEntry);
    if (*(int *)ent == 6 && ui_str_list_contains(*(char **)PSLOT(MenuEntry, ent, 0x18), "PSGRAPH_CANCEL") != 0) {
        if (DAT_00729fc4 != g_fov_wide)
            changed = 1;
        memcpy(((char *)&g_lang), &DAT_00729e78, 0xf1c);
        if (changed)
            screen_setup_view_rects();
    }
    return 0;
}

/* 0x4964b0 */
unsigned int pause_stub_return_0_4964b0(void)
{
    return 0;
}

/* 0x4964d0 */
unsigned int pause_stub_return_0_4964d0(void)
{
    return 0;
}
