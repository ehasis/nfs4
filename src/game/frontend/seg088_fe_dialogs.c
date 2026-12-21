/* seg088: frontend dialogs, car showcase/slides/compare screens and glam screen (fe_*). Original module between menucom.c and the fe race tables. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

#define CBF(name, a)        ((void *)(name))   /* CB with the function name (the function itself) */
#define EFL(e)       (*((unsigned char *)(e) + 8)) /* menu entry flags byte: bit0 disabled, bit7 hidden */
#define EX(e)        (*(short *)((unsigned char *)(e) + 0xc))
#define EDW(e, off)  (*(int *)((unsigned char *)(e) + (off)))
/* a pointer slot of a menu entry (spec R09a/R09b): callbacks at +0x58/+0x84/+0x10c, texts at +0x58/+0x5c */
#define EPTR(e, off) (*(void **)PSLOT(MenuEntry, e, off))
/* a pointer slot of a menu screen: the uibind table at +0x2c (R09b) */
#define SPTR(s, off) (*(void **)PSLOT(MenuScreen, s, off))
#define FIND(screen, name) ((unsigned char *)ui_find_entry_by_name((screen), (name)))
void gfx_fill_clip_rect(int);
#define fill_surface(c) ((void (*)(unsigned int))(uintptr_t)gfx_fill_clip_rect)(c)   /* FUN_00551990 */


/* sets bit0 (disabled) of the entry when the frontend flag is on */
/* 0x4a06b0 */
int fe_set_entry_flag1_if_enabled(unsigned char *entry)
{
    if (g_islan != 0)
        EFL(entry) |= 1;
    return 0;
}

/* OK/Cancel text input dialog; msg_id 0 = only the generic prompt */
/* 0x4a06d0 */
void fe_show_dialog_ok_cancel(void *cb, int msg_id)
{
    int count;

    if (msg_id == 0) {
        DAT_0072b640 = text_get(0x1ea);
        count = 1;
    } else {
        DAT_0072b640 = text_get(msg_id);
        DAT_0072b644 = text_get(0x1ea);
        count = 2;
    }
    DAT_0072b64c = text_get(0x32e);
    DAT_0072b650 = text_get(0x2fd);
    ui_show_input(count, &DAT_0072b640, 2, &DAT_0072b64c, 0, (unsigned char *)(&g_namebuf), 10, 1, cb, -1);
}

/* confirm driver name: create or select the career driver, build event list, pick next screen */
/* 0x4a0780 */
int fe_career_driver_confirm_cb(int unused, unsigned char *done)
{
    CdbPlayer player;
    int count;

    (void)unused;
    cdb_invalidate_cache();
    if (cdb_find_unflagged_player_by_name((&g_namebuf)) == 0) {
        count = fe_count_unflagged_players();
        if (count >= 12) {
            DAT_0072b654 = text_get(0x177);
            ui_show_message(1, &DAT_0072b654, 0xc0, 1, 0);
            *done = 0;
            return 0;
        }
        memset(&player, 0, 0x28);
        player.cash = (float)cdb_get_const_25000();
        strncpy(player.name, (&g_namebuf), 0xf);
        cdb_create_player(&player);
    } else {
        cdb_find_player_by_name((&g_namebuf), &player);
    }
    strcpy((&g_gamename), player.name);
    g_player_id = player.player_id;
    fe_format_currency(&g_cash_text, player.cash);
    *done = 1;
    career_build_event_list(2);
    g_tier_id = g_cardb_event_ids;
    career_select_event_index_by_id(g_cardb_event_ids);
    cdb_build_car_list();
    evpanel_invalidate_cache();
    cdb_count_matching(1, &g_player_id, (int *)0, &count);
    if (count == 0) {
        g_cur_carid = count;
        g_cur_caridx = count;
        g_s_carsel2 = count;
        DAT_00682310 = 1;
        *(char **)PSLOT(MenuEntry, *(char **)&DAT_005b86a4, 0x60) = &DAT_00597aa9;   /* "cr_show"; the bound entry of the uibind table */
        crbuy_select_first_affordable_car();
    } else {
        *(char **)PSLOT(MenuEntry, *(char **)&DAT_005b86a4, 0x60) = &DAT_00597ab1;   /* "mainCr" */
        g_cur_carid = g_garage_carids;
        career_select_event_by_id(g_cur_carid);
        game_pick_career_start_screen();
        evpanel_invalidate_cache();
    }
    return 5;
}

/* delete-driver confirmation: button 0 deletes the driver named in the input buffer */
/* 0x4a0920 */
int fe_driver_delete_confirm_cb(int msg, unsigned char *done)
{
    CdbPlayer player;
    char *name;

    *done = 0;
    if (msg != 3) {
        if (msg != 1)
            return 0;
        if (ui_get_selected_button() == 0) {
            name = ui_get_input_buffer2();
            if (cdb_find_player_by_name(name, &player) != 0)
                cdb_delete_player_everywhere(player.player_id);
        }
    }
    fe_show_driver_list_dialog();
    return 2;
}

/* driver name entry: OK/rename/delete buttons of the driver list dialog */
/* 0x4a0990 */
int fe_driver_name_entry_cb(int msg, unsigned char *done)
{
    int sel, id;

    *done = 0;
    if (msg == 3) {
        *done = 1;
        return 2;
    }
    if (msg == 1) {
        sel = ui_get_selected_button();
        if (sel == 3) {
            *done = 1;
            return 2;
        }
        if (sel == 2) {
            ui_close();
            DAT_0072b664 = text_get(0x1ed);
            DAT_0072b668 = ui_get_input_buffer2();
            DAT_0072b66c = text_get(0x32e);
            DAT_0072b670 = text_get(0x2fd);
            ui_show_menu(2, &DAT_0072b664, 2, &DAT_0072b66c, 0, 0, 0, CBF(fe_driver_delete_confirm_cb, 0x4a0920));
        } else if (g_gl_dblclick == 0 || (sel > -1 && sel < 2)) {
            strcpy((&g_namebuf), ui_get_input_buffer());
            if (game_name_length_ok((&g_namebuf)) == 0) {
                ui_close();
                fe_show_dialog_ok_cancel(CBF(fe_driver_name_entry_cb, 0x4a0990), 0);
                return 2;
            }
            id = (cdb_find_unflagged_player_by_name((&g_namebuf)) == 0) ? 0x1e9 : 0x1e8;
            DAT_0072b65c = text_get(id);
            ui_close();
            ui_show_message(1, &DAT_0072b65c, 0xc0, 1, CBF(fe_career_driver_confirm_cb, 0x4a0780));
        }
    }
    return 0;
}

/* save-game name entry, player 1 */
/* 0x4a0b10 */
int fe_save_name_entry_cb_a(int msg, unsigned char *done)
{
    int sel;

    *done = 0;
    if (msg == 3) {
        *done = 1;
        return 2;
    }
    if (msg == 1) {
        sel = ui_get_selected_button();
        if (sel == 1) {
            *done = 1;
            return 2;
        }
        if (sel == 0 || g_gl_dblclick == 0) {
            strcpy((&g_namebuf), ui_get_input_buffer());
            if (game_name_length_ok((&g_namebuf)) == 0) {
                ui_close();
                fe_show_dialog_ok_cancel(CBF(fe_save_name_entry_cb_a, 0x4a0b10), g_conntype == 1 ? 0x300 : 0);
            } else {
                strcpy((&g_gamename), (&g_namebuf));
                ui_close();
                if (DAT_0072b800 != 0)
                    return fe_show_save_dialog(done);
            }
            return 2;
        }
    }
    return 0;
}

/* save-game name entry, player 2 */
/* 0x4a0c30 */
int fe_save_name_entry_cb_b(int msg, unsigned char *done)
{
    int sel;

    *done = 0;
    if (msg == 3) {
        *done = 1;
        return 2;
    }
    if (msg == 1) {
        sel = ui_get_selected_button();
        if (sel == 1) {
            *done = 1;
            return 2;
        }
        if (sel == 0 || g_gl_dblclick == 0) {
            strcpy((&g_namebuf), ui_get_input_buffer());
            if (game_name_length_ok((&g_namebuf)) == 0) {
                ui_close();
                fe_show_dialog_ok_cancel(CBF(fe_save_name_entry_cb_b, 0x4a0c30), 0x301);
            } else {
                strcpy((&g_name2), (&g_namebuf));
                ui_close();
                if (DAT_0072b800 != 0)
                    return fe_show_save_dialog(done);
            }
            return 2;
        }
    }
    return 0;
}

/* name input dialog with a preset message (which 0 = player 1, else player 2) */
/* 0x4a0d40 */
void fe_show_message_dialog(int which, char *msg)
{
    int count;
    void *cb;

    if (g_conntype == 1) {
        DAT_0072b674 = text_get(which == 0 ? 0x300 : 0x301);
        DAT_0072b678 = text_get(0x32d);
        count = 2;
    } else {
        DAT_0072b674 = text_get(0x32d);
        count = 1;
    }
    DAT_0072b680 = text_get(0x32e);
    DAT_0072b684 = text_get(0x2fd);
    strcpy((&g_namebuf), msg);
    DAT_0072b800 = 0;
    cb = (which == 0) ? CBF(fe_save_name_entry_cb_a, 0x4a0b10) : CBF(fe_save_name_entry_cb_b, 0x4a0c30);
    ui_show_input(count, &DAT_0072b674, 2, &DAT_0072b680, 0, (unsigned char *)(&g_namebuf), 10, 1, cb, -1);
}

/* ask for the missing save names; returns 5 when both names exist, else 2 */
/* 0x4a0e30 */
int fe_show_save_dialog(unsigned char *flag)
{
    int count;

    DAT_0072b800 = 1;
    if (*(&g_gamename) != '\0') {
        if (g_conntype != 1 || *(&g_name2) != '\0') {
            if (flag != (unsigned char *)0)
                *flag = 1;
            return 5;
        }
        DAT_0072b68c = text_get(0x301);
        DAT_0072b690 = text_get(0x32d);
        DAT_0072b698 = text_get(0x32e);
        DAT_0072b69c = text_get(0x2fd);
        strcpy((&g_namebuf), text_get(0x330));
        g_ui_input_fresh = 1;
        ui_show_input(2, &DAT_0072b68c, 2, &DAT_0072b698, 0, (unsigned char *)(&g_namebuf), 10, 1, CBF(fe_save_name_entry_cb_b, 0x4a0c30), -1);
        if (flag != (unsigned char *)0)
            *flag = 0;
        return 2;
    }
    if (g_conntype == 1) {
        DAT_0072b68c = text_get(0x300);
        DAT_0072b690 = text_get(0x32d);
        count = 2;
    } else {
        DAT_0072b68c = text_get(0x32d);
        count = 1;
    }
    DAT_0072b698 = text_get(0x32e);
    DAT_0072b69c = text_get(0x2fd);
    strcpy((&g_namebuf), text_get(0x32f));
    g_ui_input_fresh = 1;
    ui_show_input(count, &DAT_0072b68c, 2, &DAT_0072b698, 0, (unsigned char *)(&g_namebuf), 10, 1, CBF(fe_save_name_entry_cb_a, 0x4a0b10), -1);
    if (flag != (unsigned char *)0)
        *flag = 0;
    return 2;
}

/* save menu: table of 16-byte rows at 0x5b861c {value, action, text, text2} */
/* 0x4a1020 */
int fe_save_menu_cb(int msg, unsigned char *done)
{
    int sel;

    sel = ui_get_selected_button();
    if (msg == 3) {
        *done = 1;
        return 2;
    }
    *done = 0;
    if (sel < 0)
        return 2;
    if (msg != 1)
        return 0;
    *done = 1;
    if (*(int *)((char *)&DAT_005b8620 + sel * 0x10) == 5) {
        g_trackmode = *(int *)((char *)&DAT_005b861c + sel * 0x10);
        ui_close();
        return fe_show_save_dialog(done);
    }
    return *(int *)((char *)&DAT_005b8620 + sel * 0x10);
}

/* build the 5-entry save menu from the table at 0x5b861c */
/* 0x4a10c0 */
void fe_show_save_menu(void)
{
    int i;

    DAT_0072b6a4 = text_get(0x341);
    for (i = 0; i < 5; i++) {
        ((char **)&DAT_0072b6a8)[i] = text_get(*(int *)((char *)&DAT_005b8624 + i * 0x10));
        ((char **)&DAT_0072b6bc)[i] = 0;
        if (*(int *)((char *)&DAT_005b8628 + i * 0x10) != 0)
            ((char **)&DAT_0072b6bc)[i] = text_get(*(int *)((char *)&DAT_005b8628 + i * 0x10));
    }
    ui_show_menu(1, &DAT_0072b6a4, 5, &DAT_0072b6a8, &DAT_0072b6bc, g_trackmode, 1, CBF(fe_save_menu_cb, 0x4a1020));
}

/* message box callback: any accept/cancel closes it */
/* 0x4a1180 */
int fe_message_ack_cb(unsigned int msg, unsigned char *done)
{
    if (msg != 0 && (msg < 2 || msg == 3)) {
        ui_get_selected_button();
        if (done != (unsigned char *)0)
            *done = 1;
        return 2;
    }
    return 0;
}

/* network choice menu callback: stores the chosen connection kind (1 Setup, 3 rnetlog, 2 other) */
/* 0x4a11d0 */
int fe_network_choice_cb(int msg, unsigned char *done)
{
    int sel;
    MenuScreen *screen;

    *done = 0;
    if (msg == 3) {
        *done = 1;
        return 2;
    }
    if (msg == 1) {
        sel = ui_get_selected_button();
        *done = 1;
        if (sel == 1)
            return 2;
        screen = menu_get_current_screen();
        if (nfs4_stricmp(screen->name, "Setup") == 0) {
            g_exit_url_choice = 1;
        } else {
            if (nfs4_stricmp(screen->name, "rnetlog") == 0) {
                g_exit_url_choice = 3;
                return 10;
            }
            g_exit_url_choice = 2;
        }
        return 10;
    }
    return 2;
}

/* network dialog: choice menu, or a plain message when there is no connection */
/* 0x4a12b0 */
int fe_show_network_dialog(void)
{
    int count;
    void *cb;

    if (ras_has_network_connection() == 0 && ras_get_entry_names((char *)0) == 0) {
        DAT_0072b6d0 = text_get(0x3e4);
        DAT_0072b6dc = text_get(0x32e);
        cb = CBF(fe_message_ack_cb, 0x4a1180);
        count = 1;
    } else {
        DAT_0072b6d0 = text_get(0x3e2);
        DAT_0072b6d4 = text_get(0x3e3);
        DAT_0072b6dc = text_get(0x2fb);
        DAT_0072b6e0 = text_get(0x2fc);
        cb = CBF(fe_network_choice_cb, 0x4a11d0);
        count = 2;
    }
    ui_show_menu(count, &DAT_0072b6d0, count, &DAT_0072b6dc, 0, 0, 0, cb);
    return 0;
}

/* start the save flow (single player), or eject the CD prompt */
/* 0x4a1380 */
int fe_start_save_flow(void)
{
    g_conntype = 0;
    if (g_cd_mode == 1) {
        audio_eject_cd_and_prompt();
        return 0;
    }
    return fe_show_save_dialog((unsigned char *)0);
}

/* 0x4a13c0 */
int fe_open_slot_menu_mode0(void)
{
    g_conntype = 0;
    g_net_flag_7c4d40 = 0;
    g_is_host = 1;
    g_d6518 = 0;
    fe_show_save_menu();
    return 2;
}

/* 0x4a1410 */
int fe_open_slot_menu_mode1(void)
{
    g_conntype = 1;
    g_net_flag_7c4d40 = 0;
    g_is_host = 1;
    g_d6518 = 0;
    fe_show_save_menu();
    return 2;
}

/* 0x4a1460 */
int fe_set_object_data_table(unsigned char *obj)
{
    SPTR(obj, 0x2c) = (void *)&DAT_005b866c;   /* obj: the screen (MenuScreen.uibind_table) */
    return 0;
}

/* 0x4a1480 */
int fe_screen_init_reset_idle(void)
{
    g_trackmode = 0;
    g_conntype = 0;
    if (g_quit_type != 0)
        g_trackmode = 3;
    mad_reset_idle_timer();
    return 0;
}

/* 0x4a14d0 */
int fe_screen_update_idle_demo(void)
{
    if (mad_idle_demo_update() != 0)
        return 9;
    return 0;
}

/* enable buttons 0/2 when the typed name is an existing driver, button 1 otherwise */
/* 0x4a1510 */
void fe_update_name_buttons_enabled(void)
{
    int found;

    found = cdb_find_unflagged_player_by_name(ui_get_input_buffer2());
    ui_set_button_enabled(0, found);
    ui_set_button_enabled(1, found == 0);
    ui_set_button_enabled(2, found);
}

/* copy the name of the n-th driver that is not flagged hidden/deleted; 0 when there is none */
/* 0x4a1560 */
int fe_get_nth_unflagged_player_name(int n, char *out)
{
    CdbPlayer rec;
    int cursor, k;

    if (cdb_iter_begin_player(&cursor, &rec) == 0)
        return 0;
    k = 0;
    for (;;) {
        while (cdb_record_flag1(&rec) != 0) {
            if (cdb_iter_next_player(&cursor, &rec) == 0)
                return 0;
        }
        if (k == n)
            break;
        k++;
        if (cdb_iter_next_player(&cursor, &rec) == 0)
            return 0;
    }
    strcpy(out, rec.name);
    return 1;
}

/* 0x4a1620 */
int fe_count_unflagged_players(void)
{
    char name[128];
    int count, more;

    count = -1;
    more = 1;
    while (more != 0) {
        count++;
        more = fe_get_nth_unflagged_player_name(count, name);
    }
    return count;
}

/* driver list dialog (career driver selection) */
/* 0x4a1670 */
void fe_show_driver_list_dialog(void)
{
    CdbPlayer rec;
    int count, more, cursor;

    g_trackmode = 4;
    DAT_0072b6e4 = text_get(0xa8);
    DAT_0072b6f0 = text_get(0x1ef);
    DAT_0072b6f4 = text_get(0x1ec);
    DAT_0072b6f8 = text_get(0x1ee);
    DAT_0072b6fc = text_get(0x2fd);
    strcpy((&g_gamename), text_get(0x32f));
    count = 0;
    more = cdb_iter_begin_player(&cursor, &rec);
    while (more != 0) {
        if (cdb_record_flag1(&rec) == 0)
            count++;
        more = cdb_iter_next_player(&cursor, &rec);
    }
    more = cdb_iter_begin_player(&cursor, &rec);
    while (more != 0) {
        if (cdb_record_flag1(&rec) == 0) {
            strcpy((&g_gamename), rec.name);
            break;
        }
        more = cdb_iter_next_player(&cursor, &rec);
    }
    ui_show_list_dialog(1, &DAT_0072b6e4, 4, &DAT_0072b6f0, 0, (unsigned char *)(&g_gamename), 7, 1, CBF(fe_driver_name_entry_cb, 0x4a0990), count, 0,
                        0, 6, CBF(fe_get_nth_unflagged_player_name, 0x4a1560), CBF(fe_update_name_buttons_enabled, 0x4a1510));
}

/* 0x4a17d0 */
int fe_screen_show_driver_list(void)
{
    fe_show_driver_list_dialog();
    return 0;
}

/* folder name (or alternate name when flag 4) of the car; the result is used as the %s of the path builders */
/* 0x4a17f0 */
char *fe_car_prepare_resource(int car)
{
    if (cardb_flag_0x04(car) != 0)
        return cardb_get_alt_name(car);
    return cardb_get_folder_name(car);
}

/* 0x4a1820 */
int fe_build_car_sh_path(int car, char *out)
{
    int r;

    *out = '\0';
    r = cardb_build_art_dir_path(car, out);
    if (r != 0)
        return r;
    sprintf(out + strlen(out), "\\SH%s.qfs", fe_car_prepare_resource(car));
    return 0;
}

/* 0x4a1880 */
int fe_build_car_h_path(int car, char *out)
{
    int r;

    *out = '\0';
    r = cardb_build_art_dir_path(car, out);
    if (r != 0)
        return r;
    sprintf(out + strlen(out), "\\H%s.qfs", fe_car_prepare_resource(car));
    return 0;
}

/* 0x4a18e0 */
int fe_build_car_sl_path(int car, char *out, int slide)
{
    int r;

    *out = '\0';
    r = cardb_build_art_dir_path(car, out);
    if (r != 0)
        return r;
    sprintf(out + strlen(out), "\\SL%s%02d.qfs", fe_car_prepare_resource(car), slide);
    return 0;
}

/* 0x4a1950 */
int fe_build_car_in_path(int car, char *out)
{
    int r;

    *out = '\0';
    r = cardb_build_art_dir_path(car, out);
    if (r != 0)
        return r;
    sprintf(out + strlen(out), "\\IN_%s.fsh", fe_car_prepare_resource(car));
    return 0;
}

/* 0x4a19b0 */
void *fe_return_arg_a(void *v)
{
    return v;
}

/* remember the scene name unless it is one of the compare screens */
/* 0x4a19d0 */
void fe_set_scene_name(char *name)
{
    if (strcmp(name, "compare") != 0 && strcmp(name, "compare2") != 0)
        g_fe_scene_name = name;
}

/* pick the car shown by the current scene (g_fe_scene_name) and store it in 0x72b810 */
/* 0x4a1a10 */
int fe_select_scene_car(void)
{
    char *scene = g_fe_scene_name;
    int car = g_cur_caridx;

    if (strcmp(scene, "car1") != 0) {
        if (strcmp(scene, "car2") == 0) {
            DAT_0072b810 = g_s_carsel2;
            return g_s_carsel2;
        }
        if (strcmp(scene, "opponent") == 0) {
            car = g_cur_caridx;
            if (4 < g_opt_d04)
                car = g_opt_d04 - 5;
        } else {
            if (strcmp(scene, "showcase") == 0) {
                DAT_0072b810 = -1;
                return -1;
            }
            if (strcmp(scene, "interior") == 0) {
                DAT_0072b810 = -1;
                return -1;
            }
            if (strcmp(scene, "slides") == 0) {
                DAT_0072b810 = -1;
                return -1;
            }
            if (nfs4_stricmp(scene, "Cr_show") == 0) {
                DAT_0072b810 = g_car_mode12;
                return g_car_mode12;
            }
            if (strcmp(scene, "Cr_garag") == 0) {
                DAT_0072b810 = g_car_mode12;
                return g_car_mode12;
            }
            car = DAT_0072b810;
            if (nfs4_stricmp(scene, "present") == 0) {
                DAT_0072b810 = g_scenecar2;
                return g_scenecar2;
            }
        }
    }
    DAT_0072b810 = car;
    return car;
}

/* draw the stat text block of the current car (page G_STATPAGE 0..2), rows 15 pixels apart */
/* 0x4a1bb0 */
void fe_draw_car_stats(int x, int y, int val_x)
{
    unsigned int title_color, color;
    int i;

    title_color = menu_is_editing_text() ? 0xff004a96u : 0xff34f9d5u;
    color = menu_is_editing_text() ? 0xff004a96u : 0xffffffffu;
    if (g_statpage == 0) {
        fe_draw_text_aligned((unsigned char *)text_get(0x390), x, y, 0, 0, title_color);
        y += 15;
        for (i = 0; i < 7; i++) {
            fe_draw_text_aligned((unsigned char *)text_get(i + 0x391), x + 5, y, 0, 0, color);
            fe_draw_text_aligned((unsigned char *)cardb_get_string(g_scenecar, i + 3), x + val_x, y, 0, 1, color);
            y += 15;
        }
    } else if (g_statpage < 2) {
        fe_draw_text_aligned((unsigned char *)text_get(0x398), x, y, 0, 0, title_color);
        y += 15;
        for (i = 0; i < 3; i++) {
            fe_draw_text_aligned((unsigned char *)text_get(i + 0x399), x + 5, y, 0, 0, color);
            fe_draw_text_aligned((unsigned char *)cardb_get_string(g_scenecar, i + 0x12), x + val_x, y, 0, 1, color);
            y += 15;
        }
        y += 15;
        fe_draw_text_aligned((unsigned char *)text_get(0x39c), x, y, 0, 0, title_color);
        y += 15;
        for (i = 0; i < 2; i++) {
            fe_draw_text_aligned((unsigned char *)text_get(i + 0x39d), x + 5, y, 0, 0, color);
            fe_draw_text_aligned((unsigned char *)cardb_get_string(g_scenecar, i + 0x15), x + val_x, y, 0, 1, color);
            y += 15;
        }
    } else if (g_statpage == 2) {
        fe_draw_text_aligned((unsigned char *)text_get(0x39f), x, y, 0, 0, title_color);
        y += 15;
        for (i = 0; i < 7; i++) {
            fe_draw_text_aligned((unsigned char *)text_get(i + 0x3a0), x + 5, y, 0, 0, color);
            fe_draw_text_aligned((unsigned char *)cardb_get_string(g_scenecar, i + 10), x + val_x, y, 0, 1, color);
            y += 15;
        }
        /* original quirk: for BMW cars an extra row (index 7) is drawn after the 7 rows */
        if (strstr(cardb_get_string(g_scenecar, 0), "BMW") != (char *)0) {
            fe_draw_text_aligned((unsigned char *)text_get(i + 0x3a0), x + 5, y, 0, 0, color);
            fe_draw_text_aligned((unsigned char *)cardb_get_string(g_scenecar, i + 10), x + val_x, y, 0, 1, color);
        }
    }
}

/* 0x4a1ee0 */
int fe_car_stats_draw_cb(unsigned char *entry)
{
    fe_draw_car_stats(*(short *)(entry + 0xc), *(short *)(entry + 0xe), *(short *)(entry + 0x68));
    return 0;
}

/* 0x4a1f30 */
int fe_set_entry_draw_data(unsigned char *entry)
{
    SPTR(entry, 0x2c) = NFS4_BLK(DAT_005b876c);   /* entry: the screen (MenuScreen.uibind_table); the name reads the mirror: its block address (R09b T11) */
    return 0;
}

/* showcase screen init: scene car, hook the 3D car widget and the stats choice buttons */
/* 0x4a1f50 */
int fe_showcase_screen_init(MenuScreen *screen)
{
    unsigned char *e;

    sound_finish_speech();
    DAT_005b8754 = 1;
    audio_noop_a();
    if (fe_select_scene_car() != -1)
        g_scenecar2 = fe_select_scene_car();
    g_scenecar = g_scenecar2;
    DAT_005b874c = 1;
    DAT_0072b83c = g_statpage;
    e = FIND(screen, "SHOWCASE_3DCAR");
    EPTR(e, 0x10c) = CBF(vidwall_on_select_mode5, 0x541110);
    e = FIND(screen, "statschoice");
    EPTR(e, 0x58) = CBF(vidwall_show_mode5, 0x540fc0);
    e = FIND(screen, "statschoiceb");
    EPTR(e, 0x58) = CBF(vidwall_show_mode5, 0x540fc0);
    *(void **)PSLOT(MenuEntry, *(char **)&DAT_005b876c, 0x44) = CBF(fe_car_stats_draw_cb, 0x4a1ee0);   /* the bound entry: cb_draw */
    return 0;
}

/* showcase screen update: refresh on car/page change, enable interior/slides buttons by car flags */
/* 0x4a2010 */
int fe_showcase_screen_update(MenuScreen *screen)
{
    unsigned char *e;

    if (g_statpage != (*(unsigned int *)&DAT_0072b83c)) {
        DAT_0072b83c = g_statpage;
        DAT_0072b838 = 1;
    }
    if (g_scenecar2 != g_scenecar) {
        g_scenecar = g_scenecar2;
        DAT_0072b838 = 0;
        fe_return_arg_a(screen);
    } else if (DAT_0072b838 != 0) {
        DAT_0072b838 = 0;
        fe_return_arg_a(screen);
    }
    e = FIND(screen, "interior");
    EFL(e) |= 1;
    if (cardb_flag_0x1000(g_scenecar) != 0 && g_d6518 == 0)
        EFL(e) &= 0xfe;
    e = FIND(screen, "slides");
    EFL(e) |= 1;
    if (cardb_flag_0x2000(g_scenecar) != 0)
        EFL(e) &= 0xfe;
    return 0;
}

/* 0x4a20e0 */
int fe_showcase_screen_exit(MenuScreen *screen)
{
    ui_find_entry_by_name(screen, "SHOWCASE_3DCAR");
    return 0;
}

/* 0x4a2110 */
int fe_slides_advance(void)
{
    DAT_005b874c++;
    return 9;
}

/* previous slide; wraps to the last existing slide file (20 down) */
/* 0x4a2140 */
int fe_slides_step_back(int unused)
{
    char path[260];

    (void)unused;
    if (DAT_005b874c < 2) {
        DAT_005b874c = 0x14;
        do {
            DAT_005b874c--;
            fe_build_car_sl_path(g_scenecar, path, DAT_005b874c);
        } while (file_exists(path) == 0);
    } else {
        DAT_005b874c--;
    }
    return 9;
}

/* slides screen: scrolling cutout art, next/prev buttons and the current slide image */
/* 0x4a21c0 */
int fe_slides_screen_init(MenuScreen *screen)
{
    char path[260];
    unsigned int tag[2];
    void *fsh;
    unsigned int *image, *surf;
    unsigned char *e;
    void *saved;
    int r;

    saved = g_cached_qfs;
    strcpy(path, main_get_dir_string(0xc));
    strcat(path, "Art\\");
    strncat(path, cardb_get_string(g_scenecar, 0), 4);
    strcat(path, ".qfs");
    g_cached_qfs = menu_load_cached_file(path);
    e = FIND(screen, "cutout");
    if (e != (unsigned char *)0)
        *(short *)(e + 0x60) = (short)thrashed_find_or_load_image(
            (g_render_flags & 1) == 0 ? &DAT_00597c00 : &DAT_00597bfb);
    e = FIND(screen, "cutout2");
    if (e != (unsigned char *)0)
        *(short *)(e + 0x60) = (short)thrashed_find_or_load_image(
            (g_render_flags & 1) == 0 ? &DAT_00597c12 : &DAT_00597c0d);
    e = FIND(screen, &DAT_00597c17);
    if (e != (unsigned char *)0)
        *(short *)(e + 0x60) = (short)thrashed_find_or_load_image(&DAT_00597c1c);
    e = FIND(screen, "base2");
    if (e != (unsigned char *)0)
        *(short *)(e + 0x60) = (short)thrashed_find_or_load_image(&DAT_00597c27);
    e = FIND(screen, &DAT_00597c2c);
    if (e != (unsigned char *)0)
        *(short *)(e + 0x60) = (short)thrashed_find_or_load_image(
            (g_render_flags & 1) == 0 ? &DAT_00597c36 : &DAT_00597c31);
    g_cached_qfs = saved;
    e = FIND(screen, "nextslide");
    if (e != (unsigned char *)0) {
        EPTR(e, 0x84) = CBF(fe_slides_advance, 0x4a2110);
        EFL(e) &= 0xfe;
    }
    e = FIND(screen, "prevslide");
    if (e != (unsigned char *)0) {
        EPTR(e, 0x84) = CBF(fe_slides_step_back, 0x4a2140);
        EFL(e) &= 0xfe;
    }
    r = fe_build_car_sl_path(g_scenecar, path, DAT_005b874c);
    if (r == 0) {
        if (file_exists(path) == 0) {
            DAT_005b874c = 1;
            r = fe_build_car_sl_path(g_scenecar, path, 1);
        }
        fsh = file_load_with_default_ext(path, 0x10);
        fsh_get_entry_tag(fsh, 0, &tag[0]);
        *((unsigned char *)tag + 4) = 0;
        image = (unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)tag));
        surf = surf_alloc(0x280, 0x1e0, 0x10, 0x10);
        gfx_set_surface(surf);
        fill_surface(g_surface_bpp == '\b' ? 0xffu : 0u);
        gfx_draw_sprite_at_origin(image);
        mem_free(fsh);
        e = FIND(screen, "slides");
        if (e != (unsigned char *)0)
            *(short *)(e + 0x60) = (short)thrashed_load_image_into_atlas(*(unsigned int **)PSLOT(SoftSurf, surf, 0x20), 0);   /* surface +0x20: pixels (slot) */
        gfx_reset_surface();
        surf_free(surf);
    }
    DAT_0072b844 = g_ticks;
    if (DAT_005b8754 != 0) {
        DAT_005b8754 = 0;
        sound_start_description_speech(g_scenecar2, 0x32, g_lang);
    }
    return 0;
}

/* scroll the cutout/base art of the slides screen (cutouts right, bases left every other tick) */
/* 0x4a2530 */
int fe_scroll_cutouts_update(MenuScreen *screen)
{
    unsigned char *e;

    e = FIND(screen, "cutout");
    if (e != (unsigned char *)0) {
        EX(e) += 1;
        if (EX(e) > 0x27f)
            EX(e) -= 0x500;
    }
    e = FIND(screen, "cutout2");
    if (e != (unsigned char *)0) {
        EX(e) += 1;
        if (EX(e) > 0x27f)
            EX(e) -= 0x500;
    }
    DAT_0072b814 = (DAT_0072b814 + 1) % 2;
    if (DAT_0072b814 == 0) {
        e = FIND(screen, &DAT_00597c65);
        if (e != (unsigned char *)0) {
            EX(e) -= 1;
            if (EX(e) < -0x27f)
                *((char *)e + 0xd) += 5;
        }
        e = FIND(screen, "base2");
        if (e != (unsigned char *)0) {
            EX(e) -= 1;
            if (EX(e) < -0x27f)
                *((char *)e + 0xd) += 5;
        }
    }
    return 0;
}

/* 0x4a2650 */
int fe_screen_noop_a(void)
{
    return 0;
}

/* 0x4a2670 */
int fe_compare2_screen_init(void)
{
    if (g_menu_result != 9) {
        if (fe_select_scene_car() != 0)
            g_cmpcar1 = fe_select_scene_car();
        g_cmpcar2 = g_cmpcar1;
        if (4 < g_opt_d04)
            g_cmpcar2 = g_opt_d04 - 5;
    }
    DAT_0072b850 = g_cmpcar1;
    DAT_0072b854 = g_cmpcar2;
    return 0;
}

/* compare screen init: pick the two cars, fill the car pick bars, load the compare art */
/* 0x4a26e0 */
int fe_compare_screen_init(MenuScreen *screen)
{
    char path[260];
    void *fsh;
    int slot;
    int *tag;

    if (g_menu_result != 9) {
        if (fe_select_scene_car() != 0)
            g_cmpcar1 = fe_select_scene_car();
        g_cmpcar2 = g_cmpcar1;
        if (4 < g_opt_d04)
            g_cmpcar2 = g_opt_d04 - 5;
    }
    DAT_0072b878 = 0;
    DAT_0072b820 = 0;
    fe_fill_car_pick_slots(screen);
    sprintf(path, "%scompare.qfs", main_get_dir_string(0xb));
    fsh = menu_load_cached_file(path);
    tag = (g_render_flags & 1) == 0 ? (int *)&DAT_00597c83 : (int *)&DAT_00597c7e;
    slot = thrashed_load_image_into_atlas((unsigned int *)(fsh_find_entry_by_tag(fsh, tag)), 0);
    DAT_0072b85c = (int)(short)slot;
    slot = thrashed_find_or_load_image(&DAT_00597c88);
    DAT_0072b868 = (int)(short)slot;
    slot = thrashed_find_or_load_image(&DAT_00597c8d);
    DAT_0072b86c = (int)(short)slot;
    slot = thrashed_find_or_load_image(&DAT_00597c92);
    DAT_0072b870 = (int)(short)slot;
    slot = thrashed_find_or_load_image(&DAT_00597c97);
    DAT_0072b874 = (int)(short)slot;
    return 0;
}

/* compare screen update: leave to "compare" when no class chosen, else refill the pick bars on change */
/* 0x4a27f0 */
int fe_compare_screen_update(MenuScreen *screen)
{
    int result = 0;

    if (g_cmpclass == 0) {
        DAT_0072928c = &DAT_00597c9c;   /* "compare" */
        result = 9;
    } else {
        if (g_cmpclass == DAT_0072b81c) {
            if (DAT_0072b820 == DAT_0072b824)
                return 0;
            DAT_0072b824 = DAT_0072b820;
        } else {
            DAT_0072b81c = g_cmpclass;
        }
        fe_fill_car_pick_slots(screen);
    }
    return result;
}

/* 0x4a2860 */
int fe_compare2_screen_update(void)
{
    int result = 0;

    if (g_cmpclass != 0) {
        DAT_0072928c = &DAT_00597ca4;   /* "compare2" */
        result = 9;
    }
    if (g_cmpcar1 != DAT_0072b850)
        DAT_0072b850 = g_cmpcar1;
    if (g_cmpcar2 != DAT_0072b854)
        DAT_0072b854 = g_cmpcar2;
    return result;
}

/* 0x4a28d0 */
int fe_screen_noop_b(void)
{
    return 0;
}

/* can the car be picked in the compare list (not locked/bonus/pursuit, matches the class filter 0x72b818) */
/* 0x4a2910 */
int fe_car_is_pickable(int car)
{
    int result = 0;

    if (cardb_is_locked_by_index(car) != 0) {
        hook_stub_return_arg3(0xe, 1, &DAT_00597cad);   /* "%d is bonus" (original also passes car) */
        return 0;
    }
    if (cardb_flag_0x10(car) != 0) {
        hook_stub_return_arg3(0xe, 1, &DAT_00597cba);   /* "%d is Pursuit" (original also passes car) */
        return 0;
    }
    switch ((unsigned int)g_cmpclass) {
    case 0:
    case 1:
        return 1;
    case 2:
        result = (cardb_get_class(car) == 0) ? 1 : 0;
        break;
    case 3:
        result = (cardb_get_class(car) == 1) ? 1 : 0;
        break;
    case 4:
        result = (cardb_get_class(car) == 2) ? 1 : 0;
        break;
    case 5:
        result = (cardb_get_class(car) == 3) ? 1 : 0;
        break;
    }
    return result;
}

/* fill the 21 "PBnn" compare bars with the pickable cars (name + stat value), hide the unused bars */
/* 0x4a2a20 */
void fe_fill_car_pick_slots(MenuScreen *screen)
{
    char name[8];
    unsigned char *e;
    int car, max, slot;
    CC_F32 float stat;

    e = (unsigned char *)0;
    car = 0;
    max = 0x15;
    slot = 0;
    while (slot < max) {
        sprintf(name, "PB%02d", slot);
        e = FIND(screen, name);
        while (car < max && fe_car_is_pickable(car) == 0)
            car++;
        if (car >= max) {
            hook_stub_return_arg3(0xe, 1, &DAT_00597cd0);   /* "done with cars\n" */
            break;
        }
        barw_set_text_ptr(e, cardb_get_string(car, 2));
        stat = (float)cardb_get_level0_stat_scaled(car, (&g_statidx)[DAT_0072b820]);
        if (stat < DAT_00597ced)
            stat = 0.1f;
        barw_set_value(e, stat);
        car++;
        EFL(e) &= 0x7e;
        slot++;
    }
    for (car = slot; car < max; car++) {
        sprintf(name, "PB%02d", car);
        e = FIND(screen, name);
        EFL(e) |= 0x80;
    }
}

/* stat comparison bars of the compare screen: two cars x 5 stats, bar length = stat*20+0.5 clamped to [3,20] */
/* 0x4a2b70 */
int fe_draw_compare_stat_bars(void)
{
    int alpha, i, ya, yb, xa, xb, img1, img2;
    int a[5], b[5];
    unsigned int c1, c2, tint, text_color;
    CC_F32 float stat;
    CC_F32 double v, r;

    alpha = 0xff;
    if (menu_is_editing_text() != 0)
        alpha = (int)((double)alpha * DAT_00597cf5);
    for (i = 0; i < 5; i++) {
        stat = (float)cardb_get_level0_stat_scaled(g_cmpcar1, (&g_statidx)[i]);
        v = stat * DAT_00597d05 + DAT_00597d0d;
        if (!(v >= DAT_00597d01))
            r = DAT_00597d01;
        else if (v > DAT_00597cfd)
            r = DAT_00597cfd;
        else
            r = v;
        a[i] = (int)r;
        stat = (float)cardb_get_level0_stat_scaled(g_cmpcar2, (&g_statidx)[i]);
        v = stat * DAT_00597d05 + DAT_00597d0d;
        if (!(v >= DAT_00597d01))
            r = DAT_00597d01;
        else if (v > DAT_00597cfd)
            r = DAT_00597cfd;
        else
            r = v;
        b[i] = (int)r;
    }
    tint = ((unsigned int)alpha << 24) + 0xffffffu;
    text_color = ((unsigned int)alpha << 24) - 0xf4a438u;
    for (i = 0; i < 5; i++) {
        ya = i * 0x18 + 0x54;
        fe_draw_text_aligned((unsigned char *)text_get(*(int *)((char *)&DAT_005b87a4 + i * 4)), 0x1ca, ya, 0, 0, text_color);
        fe_draw_text_aligned((unsigned char *)text_get(*(int *)((char *)&DAT_005b87a4 + i * 4)), 0x1ca, ya + 0xaf, 0, 0,
                             text_color);
        /* bar of car 1 */
        c1 = 0x6d01;
        c2 = 0x2fe01;
        img1 = DAT_0072b85c;
        img2 = DAT_0072b864;
        if (a[i] < b[i]) {
            c1 = 0x6d0000;
            c2 = 0xfd0004;
            img1 = DAT_0072b858;
            img2 = DAT_0072b860;
        }
        c1 += (unsigned int)alpha << 24;
        c2 += (unsigned int)alpha << 24;
        xa = a[i] * 0x91 / 0x14 + 0x1ca;
        if (xa - 0x1cf < 6)
            xa = 0x1d5;
        ya = i * 0x18 + 0x63;
        thrashed_draw_image_tinted(img1, 0x1ca, ya, tint);
        thrashed_fill_rect_gradient_xy(0x1cf, ya, xa, ya + 9, c1, c2, c2, c1);
        thrashed_draw_image_tinted(img2, xa, ya, tint);
        if ((g_render_flags & 1) == 0 && alpha > 200) {
            thrashed_fill_rect_gradient_xy(0x1cf, ya + 1, xa, ya + 2, 0x19ffffff, 0x19ffffff, 0x19ffffff, 0x19ffffff);
            thrashed_fill_rect_gradient_xy(0x1cf, ya + 2, xa, ya + 3, 0x32ffffff, 0x32ffffff, 0x32ffffff, 0x32ffffff);
            thrashed_fill_rect_gradient_xy(0x1cf, ya + 3, xa, ya + 4, 0x19ffffff, 0x19ffffff, 0x19ffffff, 0x19ffffff);
        }
        /* bar of car 2 */
        yb = ya + 0xaf;
        xb = b[i] * 0x91 / 0x14 + 0x1ca;
        if (xb - 0x1cf < 6)
            xb = 0x1d5;
        if (b[i] < a[i]) {
            img1 = DAT_0072b858;
            img2 = DAT_0072b860;
            c1 = 0x6d0000;
            c2 = 0xfd0004;
        } else {
            img1 = DAT_0072b85c;
            img2 = DAT_0072b864;
            c1 = 0x6d01;
            c2 = 0x2fe01;
        }
        c1 += (unsigned int)alpha << 24;
        c2 += (unsigned int)alpha << 24;
        thrashed_draw_image_tinted(img1, 0x1ca, yb, tint);
        thrashed_draw_image_tinted(img2, xb, yb, tint);
        thrashed_fill_rect_gradient_xy(0x1cf, yb, xb, yb + 9, c1, c2, c2, c1);
        if ((g_render_flags & 1) == 0 && alpha > 200) {
            thrashed_fill_rect_gradient_xy(0x1cf, yb + 1, xb, yb + 2, 0x19ffffff, 0x19ffffff, 0x19ffffff, 0x19ffffff);
            thrashed_fill_rect_gradient_xy(0x1cf, yb + 2, xb, yb + 3, 0x32ffffff, 0x32ffffff, 0x32ffffff, 0x32ffffff);
            thrashed_fill_rect_gradient_xy(0x1cf, yb + 3, xb, yb + 4, 0x19ffffff, 0x19ffffff, 0x19ffffff, 0x19ffffff);
        }
    }
    return 0;
}

/* 0x4a3080 */
int fe_return_arg_b(int v)
{
    return v;
}

/* load the four compare bar images (drc2/dgc2/brc2/bgc2 tags) into atlas slots 0x72b858..0x72b864 */
/* 0x4a30a0 */
void fe_load_compare_images(MenuScreen *screen)
{
    char path[260];
    void *fsh;
    int slot;

    (void)screen;
    sprintf(path, "%scompare.qfs", main_get_dir_string(0xb));
    fsh = menu_load_cached_file(path);
    slot = thrashed_load_image_into_atlas((unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)&DAT_00597d23)), 0);
    DAT_0072b858 = (int)(short)slot;
    slot = thrashed_load_image_into_atlas((unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)&DAT_00597d28)), 0);
    DAT_0072b85c = (int)(short)slot;
    slot = thrashed_load_image_into_atlas((unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)&DAT_00597d2d)), 0);
    DAT_0072b860 = (int)(short)slot;
    slot = thrashed_load_image_into_atlas((unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)&DAT_00597d32)), 0);
    DAT_0072b864 = (int)(short)slot;
}

/* 0x4a3150 */
void fe_zoom_slider_cb(void *slider)
{
    carview_set_scale_offset((float)slider_get_value(slider, 0));
}

/* 0x4a3180 */
int fe_zoom_slider_init(MenuScreen *screen)
{
    unsigned char *slider;

    slider = FIND(screen, "ZoomSlider");
    slider_set_callback(slider, CBF(fe_zoom_slider_cb, 0x4a3150));
    slider_set_value(slider, 0.0f, 0);
    return 0;
}

/* 0x4a31c0 */
int fe_screen_noop_c(void)
{
    return 0;
}

/* 0x4a31e0 */
int fe_screen_noop_d(void)
{
    return 0;
}

/* glam screen subtitle: text ids from the short table at 0x5b4810; shows the current and next name */
/* 0x4a3200 */
void fe_glam_update_subtitle(unsigned char *entry)
{
    unsigned char *e;
    char *text;

    e = FIND(menu_get_current_screen(), "GlamSub");
    text = text_get(*(short *)((char *)&DAT_005b4810 + g_scenecar2 * 2));
    sprintf(&DAT_0072b900, "%s", text);
    EPTR(e, 0x58) = &DAT_0072b900;
    if (g_lang == 1) {
        strcpy(&DAT_0072b880, text_get(*(short *)((char *)&DAT_005b4810 + ((g_scenecar2 + 1) % 4) * 2)));
    } else {
        sprintf(&DAT_0072b880, "%s...", text_get(*(short *)((char *)&DAT_005b4810 + ((g_scenecar2 + 1) % 4) * 2)));
    }
    EPTR(entry, 0x5c) = &DAT_0072b880;
}

/* 0x4a32f0 */
int fe_glam_next_cb(unsigned char *entry)
{
    g_scenecar2 = (g_scenecar2 + 1) % 4;
    fe_glam_update_subtitle(entry);
    return 0;
}

/* 0x4a3330 */
int fe_glam_screen_exit(void)
{
    g_scenecar = DAT_0072b980;
    g_scenecar2 = DAT_0072b980;
    return 0;
}

/* 0x4a3360 */
int fe_glam_screen_init(MenuScreen *screen)
{
    unsigned char *e;

    DAT_0072b980 = g_scenecar2;
    g_scenecar2 = 0;
    g_scenecar = 0;
    e = FIND(screen, "ZoomSlider");
    slider_set_callback(e, CBF(fe_zoom_slider_cb, 0x4a3150));
    slider_set_value(e, 0.0f, 0);
    e = FIND(screen, "GlamNext");
    EPTR(e, 0x84) = CBF(fe_glam_next_cb, 0x4a32f0);
    fe_glam_update_subtitle(e);
    return 0;
}
