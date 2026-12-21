/* seg052: career garage screen (cr_garag.c): sell car prompt, car info refresh, screen init. */
#include "nfs4.h"
#include <stdio.h>


/* the original's assert-style __FILE__ basename, then fatal_error("AMF=%d %s(%d) ", 0x28, file, line) */
#define GARAG_FATAL(line) do { \
        char *nm_; \
        if (strrchr(&DAT_00593ccc, 0x5c) != NULL) nm_ = strrchr(&DAT_00593ce6, 0x5c) + 1; \
        else nm_ = &DAT_00593d00; \
        fatal_error(&DAT_00593d1a, 0x28, nm_, line); } while (0)

/* confirm callback of the "sell car" dialog: button 0 sells the selected car for half its value */
/* 0x463e50 */
int cr_garag_on_sell_confirm(int event, unsigned char *handled)
{
    CdbCar car;
    int sel;
    CC_F32 float half;

    if (event == 3) {
        *handled = 1;
    } else {
        if (event != 1) {
            *handled = 0;
            return 2;
        }
        sel = ui_get_selected_button();
        if (sel < 0 || 1 < sel) {
            *handled = 0;
            return 2;
        }
        *handled = 1;
        if (sel != 1) {
            cdb_find_car(NULL, &g_cur_carid, 0, &car);
            cardb_id_ptr_to_index(&car.car_id);
            half = cdb_get_car_half_value(car.serial);
            career_adjust_career_value(g_player_id, half);
            cdb_delete_records(1, &car.player_id, &car.serial);
            cdb_build_car_list();
            g_cur_garage_sel = 0;
        }
    }
    return 2;
}

/* "sell car" button: refuses with < 2 cars or when the car is used in a started event, else asks to confirm */
/* 0x463f30 */
int cr_garag_show_sell_prompt(int arg)
{
    CdbTier tier;
    CdbCar car;
    int count, used, i, cls, same, nbtn;
    char *cls_text, *fmt;

    (void)arg;   /* spilled by the original, never used */
    used = 0;
    cdb_count_matching(1, &g_player_id, NULL, &count);
    if (count < 2) {
        (&g_msg_strs)[0] = text_get(0x172);
        ui_show_message(1, &g_msg_strs, 0x400, 1, 0);
    } else {
        used = 0;
        i = 0;
        while (cdb_find_tier(&g_player_id, NULL, i, &tier) != 0) {
            /* tier+0x1ae4: car id of the event in progress */
            if (tier.current_circuit != -1 && *(int *)((char *)&tier + 0x1ae4) == g_cur_carid)
                used = 1;
            i++;
        }
        if (used != 0) {
            (&g_msg_strs)[0] = text_get(0x170);
            ui_show_message(1, &g_msg_strs, 0x400, 1, 0);
            return 0;
        }
        cls = cardb_get_class(g_cur_caridx);
        same = 0;
        i = 0;
        while (cdb_find_car(&g_player_id, NULL, i, &car) != 0) {
            if (cardb_get_class(cardb_id_ptr_to_index(&car.car_id)) == cls)
                same++;
            i++;
        }
        (&g_sell_text)[0] = 0;
        nbtn = 1;
        if (same == 1) {
            nbtn = 2;
            cls_text = text_get(cls + 0x2f4);
            fmt = text_get(0xe);
            sprintf((&g_sell_text), fmt, cls_text);
            if (strlen((&g_sell_text)) + 1 > 0x80)
                GARAG_FATAL(0xda);
        }
        (&g_msg_strs)[0] = text_get(0x171);
        (&g_msg_strs)[1] = (&g_sell_text);
        (&g_msg_strs)[2] = text_get(0x2fb);
        (&g_msg_strs)[3] = text_get(0x2fc);
        ui_show_menu(nbtn, (char **)&g_msg_strs, 2, (char **)&DAT_00682198, 0, 0, 0,
                     cr_garag_on_sell_confirm);
    }
    return 0;
}

/* car view widget: on event 9 (select) reloads the car damage model and runs the video wall select handler */
/* 0x464180 */
int cr_garag_carview_handler(void *widget, int event)
{
    if (event == 9 && *(void **)PSLOT(MenuEntry, widget, 0x5c) != 0) {
        *(void **)PSLOT(MenuEntry, widget, 0x114) = 0;
        carsel_load_car_damage(widget, 0);
        vidwall_on_select_mode1(widget, event);
    }
    return 1;
}

/* installs the widget table of the screen */
/* 0x4641d0 */
int cr_garag_bind_widget_table(MenuScreen *screen)
{
    screen->uibind_table = &DAT_005b2490;
    return 0;
}

/* refreshes the info of the selected car: upgrade level, convertible widgets, repair state, sell value */
/* 0x464200 */
void cr_garag_refresh_car_info(MenuScreen *screen)
{
    CdbCar car;
    float c1 = 0.0f, c2 = 0.0f, c3 = 0.0f, c4 = 0.0f;
    unsigned char *e;
    char money[64];
    char *text;

    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    (&g_upgrade_text)[0] = 0;
    if (0 < car.upgrade_level) {
        text = text_get(0x157);
        sprintf((&g_upgrade_text), "%s: %d", text, car.upgrade_level);
    }
    if (cardb_flag_0x100(g_cur_caridx) != 0 && cardb_flag_0x200(g_cur_caridx) == 0) {
        e = (unsigned char *)ui_find_entry_by_name(screen, "CONVERTIBLE_OPT");
        e[8] &= 0xfe;
        e = (unsigned char *)ui_find_entry_by_name(screen, "CONVERTIBLE_OPT_LIST");
        e[8] &= 0x7e;
    } else {
        e = (unsigned char *)ui_find_entry_by_name(screen, "CONVERTIBLE_OPT");
        e[8] |= 1;
        e = (unsigned char *)ui_find_entry_by_name(screen, "CONVERTIBLE_OPT_LIST");
        e[8] |= 1;
        g_s_val_b4c = 0;
    }
    fe_repair_calc_costs(g_cur_caridx, car.damage_part, &c1, &c2, &c3, &c4);
    /* the original then sets a local "needs repair" flag from the four costs and never reads it */
    DAT_005b251c[8] &= 0xfe;
    if (cardb_flag_0x800(g_cur_caridx) == 0)
        DAT_005b251c[8] |= 1;
    fe_format_currency(money, cdb_get_car_half_value(car.serial));
    text = text_get(0x4e);
    sprintf((&g_value_text), "%s: %s", text, money);
}

/* screen init: shows/hides the two button groups, hooks the car view handler, loads the car */
/* 0x4643a0 */
int cr_garag_init_screen(MenuScreen *screen)
{
    unsigned char *a, *b;
    MenuEntry *car;

    a = DAT_005b24c8;
    a[8] &= 0x7f;
    b = DAT_005b24e4;
    b[8] |= 0x80;
    if (g_render_flags & 1) {
        a[8] |= 0x80;
        b[8] &= 0x7f;
    }
    car = ui_find_entry_by_name(screen, "CAR_SELECT_OBJ3DP1");
    *(void **)PSLOT(MenuEntry, car, 0x10c) = (void *)cr_garag_carview_handler;
    carsel_load_car_damage(car, 0);
    carshow_init(car, 0);
    cr_garag_refresh_car_info(screen);
    return 0;
}

/* remembers the selected garage car id (menu callback) */
/* 0x464410 */
int cr_garag_select_current_car(void)
{
    int v = (&g_cdb_list_cars)[g_cur_garage_sel];

    g_scenecar2 = v;
    g_car_mode12 = v;
    return 0;
}

/* refreshes the career title (cash) and the car info */
/* 0x464450 */
int cr_garag_set_title_and_refresh(MenuScreen *a)
{
    career_format_career_title();
    cr_garag_refresh_car_info(a);
    return 0;
}
