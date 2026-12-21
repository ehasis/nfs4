/* seg053: career car shop screen (crbuy_*): buy a car, cycle its colour, price/affordability colours. */
#include "nfs4.h"
#include <stdio.h>

#define WB(w, o)    (*(unsigned char *)((char *)(w) + (o)))
#define WI(w, o)    (*(int *)((char *)(w) + (o)))
#define WP(w, o)    (*(void **)PSLOT(MenuEntry, w, o))  /* pointer slot of a widget (callbacks 0x84, 0x10c) */
#define WF(w)       WB(w, 8)                    /* widget flags byte: bit0 disabled, 0x80 hidden */
/* widget slots of the uibind table DAT_005b25a8 (0x1c per entry, widget at +0; int words in datasyms.tsv) */
#define TW(v)       (*(MenuEntry **)PSLOT_DATA(NFS4_BLK(v)))   /* a word of the data block: its mirror (R09b) */


/* buy the car for its price: pay, create the car record with the chosen colour, rebuild the list */
/* 0x464480 */
int crbuy_purchase_car(int player_id, int car_index)
{
    CdbCar car;
    CdbPlayer player;
    int price, paid, color, *id;

    cardb_get_by_index(car_index);
    price = cardb_get_field_39c_0(car_index);
    paid = career_adjust_career_value(player_id, -(float)price);
    if (paid != -1) {
        cdb_find_player_by_id(player_id, &player);
        id = cardb_get_id_ptr(car_index);
        cdb_create_car_record(&player, *id, &car);
        color = cardb_get_user_value_b(car_index, 0);
        cardb_get_color_rgba(car_index, color, 0, &car.color_rgba[0], &car.color_rgba[1], &car.color_rgba[2], &car.color_rgba[3]);
        cdb_put_car(&car);
        cdb_build_car_list();
        career_select_event_by_id(car.serial);
        evpanel_invalidate_cache();
    }
    return paid != -1;
}

/* next colour of the car (wraps), refresh the 3D car and the colour selector */
/* 0x464550 */
int crbuy_cycle_car_color(void)
{
    int cur, count;
    MenuEntry *e;

    cur = cardb_get_user_value_b(g_car_mode12, 0);
    count = cardb_get_color_count(g_car_mode12);
    if (cur >= 0 && count > 0) {
        cardb_set_user_value_b(g_car_mode12, 0, (short)((cur + 1) % count));
        e = ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP1");
        WB(e, 0x106) = 1;
        e = ui_find_entry_by_name(menu_get_current_screen(), "CAR_COLOR_SELECT_P1");
        colorsel_reload_from_car(e);
    }
    return 2;
}

/* buy confirmation callback: button 0 = yes */
/* 0x464600 */
int crbuy_on_buy_confirm(int event, unsigned char *handled)
{
    int button;

    *handled = 0;
    if (event == 3) {
        *handled = 1;
        return 2;
    }
    if (event == 1) {
        button = ui_get_selected_button();
        if (button >= 0 && button < 2) {
            *handled = 1;
            if (button == 1)
                return 2;
            crbuy_purchase_car(g_player_id, g_car_mode12);
        }
    }
    return 0;
}

/* "buy this car?" menu, or a message when the player can't afford it */
/* 0x464670 */
int crbuy_show_buy_prompt(int arg)
{
    int price;
    CC_F32 float price_f;
    char money[20];

    (void)arg;
    price = cardb_get_field_39c_0(g_car_mode12);
    price_f = (float)price;
    if (price_f <= career_get_career_value(g_player_id)) {
        DAT_006822a0 = text_get(0x16d);
        DAT_006822a4 = cardb_get_string(g_car_mode12, 2);
        DAT_006822a8 = (char *)&DAT_006822b8;
        price = cardb_get_field_39c_0(g_car_mode12);
        fe_format_currency(money, (float)price);
        sprintf((char *)&DAT_006822b8, "%s: %s", text_get(0x16e), money);
        DAT_006822ac = text_get(0x32e);
        DAT_006822b0 = text_get(0x2fd);
        ui_show_menu(3, &DAT_006822a0, 2, &DAT_006822ac, 0, 0, 0, crbuy_on_buy_confirm);
    } else {
        DAT_006822a0 = text_get(0x1ae);
        ui_show_message(1, &DAT_006822a0, 0x180, 1, 0);
    }
    return 0;
}

/* list colour of every car: green if affordable, else dark (returns its argument) */
/* 0x4647a0 */
void *crbuy_update_list_colors(void *arg)
{
    CC_F32 float cash;
    int i;

    cash = (float)career_get_career_value(g_player_id);
    for (i = 0; i < cardb_get_count(); i++) {
        (&g_row_color)[i] = 0xff1a7c6b;
        if ((double)cardb_get_field_39c_0(i) <= cash)
            (&g_row_color)[i] = 0xff34f9d5;
    }
    return arg;
}

/* 0x464820 */
int crbuy_bind_widget_table(MenuScreen *screen)
{
    screen->uibind_table = &DAT_005b25a8;
    return 0;
}

/* first car for sale that the player can afford becomes the selected one */
/* 0x464850 */
void crbuy_select_first_affordable_car(void)
{
    int i;
    CC_F32 float price_f;

    for (i = 0; i < cardb_get_count(); i++) {
        if ((&g_cardb_enable_list2)[i] == 0)
            continue;
        price_f = (float)cardb_get_field_39c_0(i);
        if (career_get_career_value(g_player_id) < price_f)
            continue;
        g_car_mode12 = i;
        return;
    }
}

/* 0x4648b0 */
int crbuy_init_screen(MenuScreen *screen)
{
    MenuEntry *a, *b, *w;
    int count;
    MenuEntry *e;

    a = TW(DAT_005b25e0);
    WF(a) &= 0x7f;
    b = TW(DAT_005b25fc);
    WF(b) |= 0x80;
    if ((g_render_flags & 1) != 0) {
        WF(a) |= 0x80;
        WF(b) &= 0x7f;
    }
    e = ui_find_entry_by_name(screen, "CAR_BUY_BUTTON");
    WP(e, 0x84) = (void *)crbuy_show_buy_prompt;
    e = ui_find_entry_by_name(screen, "CAR_SELECT_OBJ3DP1");
    carshow_init(e, 1);
    WP(e, 0x10c) = (void *)vidwall_on_select_mode4;          /* vidwall_on_select_mode4 */
    e = ui_find_entry_by_name(screen, "CAR_COLOR_CHANGE_BUTTON");
    WP(e, 0x84) = (void *)crbuy_cycle_car_color;
    cdb_count_matching(1, &g_player_id, NULL, &count);
    w = TW(DAT_005b266c);
    WF(w) |= 0x80;
    if (DAT_00682310 != 0)
        WF(w) &= 0x7f;
    if (count == 0) {
        DAT_00682308 = text_get(0xfb);
        ui_show_message(1, &DAT_00682308, 0x400, 1, 0);
        crbuy_select_first_affordable_car();
    }
    if (count == 0)
        evpanel_show_playpan_page2();
    crbuy_update_list_colors(screen);
    career_format_career_title();
    return 0;
}

/* 0x4649d0 */
int crbuy_sync_selected_car(void)
{
    evpanel_set_flags_8_bytes();
    g_scenecar2 = g_car_mode12;
    g_cmpcar1 = g_car_mode12;
    g_cmpcar2 = g_car_mode12;
    return 0;
}

/* enable/disable the colour widgets and the buy button for the selected car, price text */
/* 0x464a10 */
int crbuy_refresh_car_info(MenuScreen *screen)
{
    int price;
    CC_F32 float price_f;
    char money[52];
    MenuEntry *e;

    price = cardb_get_field_39c_0(g_car_mode12);
    price_f = (float)price;
    fe_format_currency(money, price_f);
    e = ui_find_entry_by_name(screen, "CAR_COLOR_CHANGE_BUTTON");
    WF(e) &= 0xfe;
    if (cardb_get_color_count(g_car_mode12) == 1 || cardb_flag_0x8000(g_car_mode12) != 0)
        WF(e) |= 1;
    e = ui_find_entry_by_name(screen, "CAR_COLOR_SELECT_P1");
    WF(e) &= 0xfe;
    if (cardb_get_color_count(g_car_mode12) == 1 || cardb_flag_0x8000(g_car_mode12) != 0)
        WF(e) |= 1;
    sprintf((char *)&DAT_00682318, text_get(0xf8), money);
    crbuy_update_list_colors(screen);
    e = ui_find_entry_by_name(screen, "CAR_BUY_BUTTON");
    WF(e) &= 0xfe;
    if (career_get_career_value(g_player_id) < price_f)
        WF(e) |= 1;
    WF(TW(DAT_005b2650)) |= 1;
    if (cardb_flag_0x800(g_car_mode12) != 0)
        WF(TW(DAT_005b2650)) &= 0xfe;
    return 0;
}

/* a message and 0 when the player owns no car, else clear the flag and return 5 */
/* 0x464b30 */
int crbuy_check_has_cars(void)
{
    int count;

    DAT_0068230c = text_get(0xf7);
    cdb_count_matching(1, &g_player_id, NULL, &count);
    if (count < 1) {
        ui_show_message(1, &DAT_0068230c, 0x400, 1, 0);
        return 0;
    }
    DAT_00682310 = 0;
    return 5;
}
