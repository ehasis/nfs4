/* seg056: career car upgrade screen (crupg_*): upgrade levels, prices, stat bars, buy confirmation. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

#define WB(w, o)    (*(unsigned char *)((char *)(w) + (o)))
#define WI(w, o)    (*(int *)((char *)(w) + (o)))
#define WP(w, o)    (*(void **)PSLOT(MenuEntry, w, o))  /* pointer slot of a widget (0x5c model, 0x10c callback, 0x114) */
#define WF(w)       WB(w, 8)                    /* widget flags byte: bit0 disabled, 0x80 hidden */
/* widget slots of the uibind table DAT_005b2974 (0x1c per entry, widget at +0; int words in datasyms.tsv) */
#define TW(v)       (*(MenuEntry **)PSLOT_DATA(NFS4_BLK(v)))   /* a word of the data block: its mirror (R09b) */

#define g_level_labels  ((char *)&DAT_00682528) /* 3 labels, stride 0x80 */

/* price (as float) of the level offered for the owned car */
/* 0x465d60 */
float crupg_get_level_price(void)
{
    CdbCar car;
    int idx, price;

    cdb_find_car(&g_player_id, &g_cur_carid, 0, &car);
    idx = cardb_id_ptr_to_index(&car.car_id);
    price = cardb_get_field_39c(idx, (&g_level_prices)[g_level]);
    return (float)price;
}

/* text of the 3 upgrade levels ("%s %d (%s)"), which level is offered (g_level) */
/* 0x465dd0 */
void crupg_build_level_labels(void)
{
    CdbCar car;
    int i, text_id;

    cdb_find_car(&g_player_id, &g_cur_carid, 0, &car);
    memset((&g_level_flags), 0, 8);
    for (i = 0; i < 3; i++) {
        if (i + 1 == car.upgrade_level + 1) {
            text_id = 0x160;                    /* the level being offered (text 0xea + i is computed but unused) */
            (&g_level_flags)[i] = 1;
        } else if (i + 1 > car.upgrade_level) {
            text_id = 0x15f;
            (&g_level_flags)[i] = 1;
        } else {
            text_id = 0x15e;
            (&g_level_flags)[i] = 0;
        }
        sprintf(g_level_labels + i * 0x80, "%s %d (%s)", text_get(0x157), i + 1, text_get(text_id));
        (&g_level_text)[i] = (short)(i + 0xa49);
    }
    if ((&g_level_flags)[0] == 0) {
        if ((&g_level_flags)[1] != 0)
            g_level = 1;
        else
            g_level = 2;
    } else {
        g_level = 0;
    }
}

/* price label and the level description for the offered upgrade */
/* 0x465f20 */
void crupg_format_price_label(void)
{
    char money[64];
    char *name;

    fe_format_currency(money, crupg_get_level_price());
    sprintf((char *)&DAT_00682b28, "%s: %s", text_get(0x4d), money);
    if (g_level + 1 == 3) {
        name = cardb_get_string(g_cur_caridx, 0);
        if (nfs4_stricmp("ferrari", name) == 0) {
            sprintf((char *)&DAT_00682728, "%s", text_get(0x2d));
            return;
        }
    }
    sprintf((char *)&DAT_00682728, "%s", text_get(g_level + 0x15b));
}

/* the same 5 widgets are disabled unless the car has an upgrade variant and is below level 3 */
/* 0x465fc0 */
int crupg_refresh_screen(int arg)
{
    CdbCar car;
    int single;

    (void)arg;
    career_select_current_event();
    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    crupg_build_level_labels();
    crupg_update_stat_bars(0);
    single = cardb_has_single_variant_by_id(&car.car_id);
    if (single == 0 || car.upgrade_level == 3) {
        WF(TW(DAT_005b29e4)) |= 0x81;
        WF(TW(DAT_005b2a00)) |= 0x81;
        WF(TW(DAT_005b2a1c)) |= 0x81;
        WF(TW(DAT_005b2a38)) |= 0x81;
        WF(TW(DAT_005b2a54)) |= 0x81;
    } else {
        WF(TW(DAT_005b29e4)) &= 0x7e;
        WF(TW(DAT_005b2a00)) &= 0x7e;
        WF(TW(DAT_005b2a1c)) &= 0x7e;
        WF(TW(DAT_005b2a38)) &= 0x7e;
        WF(TW(DAT_005b2a54)) &= 0x7e;
    }
    evpanel_invalidate_cache();
    return 0;
}

/* stat of the car at an upgrade level (rounded to float) */
/* 0x466090 */
float crupg_get_stat_level(int car, int stat, int level)
{
    CC_F32 float v;

    v = cardb_get_stat_scaled(car, level, stat);
    return v;
}

/* stat of the owned car at its level, reduced by the damage fractions of the car */
/* 0x4660e0 */
float crupg_get_stat_after_damage(int car_id, int stat)
{
    CdbCar car;
    int key, idx;
    float a, b, c, d;
    CC_F32 float v;

    key = car_id;
    cdb_find_car(NULL, &key, 0, &car);
    fe_repair_summarize_damage(car.damage_part, &a, &b, &c, &d);
    idx = cardb_id_ptr_to_index(&car.car_id);
    v = crupg_get_stat_level(idx, stat, car.upgrade_level);
    switch (stat) {
    case 0:
        v = v - v * b;
        break;
    case 1:
        v = v - (b + a) * 0.5f * v;
        break;
    case 2:
    case 3:
        v = v - (c + d) * 0.5f * v;
        break;
    case 4:
        v = v - (c + d + b + a) * 0.25f * v;
        break;
    }
    return v;
}

/* the 5 stat bars: base value of the offered level (bar value 2) and the damaged current value */
/* 0x4661c0 */
int crupg_update_stat_bars(int arg)
{
    CdbCar car;
    int level;
    MenuEntry *w;
    CC_F32 float v;

    (void)arg;
    crupg_format_price_label();
    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    level = g_level + 1;
    if (cardb_has_single_variant_by_id(&car.car_id) == 0)
        level--;
    v = crupg_get_stat_level(g_cur_caridx, 1, level);
    barw_set_value2(TW(DAT_005b2a70), v);
    v = crupg_get_stat_after_damage(g_cur_carid, 1);
    barw_set_value(TW(DAT_005b2a70), v);
    v = crupg_get_stat_level(g_cur_caridx, 0, level);
    barw_set_value2(TW(DAT_005b2a8c), v);
    v = crupg_get_stat_after_damage(g_cur_carid, 0);
    barw_set_value(TW(DAT_005b2a8c), v);
    v = crupg_get_stat_level(g_cur_caridx, 2, level);
    barw_set_value2(TW(DAT_005b2aa8), v);
    v = crupg_get_stat_after_damage(g_cur_carid, 2);
    barw_set_value(TW(DAT_005b2aa8), v);
    v = crupg_get_stat_level(g_cur_caridx, 3, level);
    barw_set_value2(TW(DAT_005b2ac4), v);
    v = crupg_get_stat_after_damage(g_cur_carid, 3);
    barw_set_value(TW(DAT_005b2ac4), v);
    v = crupg_get_stat_level(g_cur_caridx, 4, level);
    barw_set_value2(TW(DAT_005b2ae0), v);
    v = crupg_get_stat_after_damage(g_cur_carid, 4);
    barw_set_value(TW(DAT_005b2ae0), v);
    w = TW(DAT_005b29e4);
    WF(w) |= 1;
    if (car.upgrade_level + 1 == g_level + 1)
        WF(w) &= 0xfe;
    return 0;
}

/* car view handler: event 9 reloads the car damage */
/* 0x4663d0 */
int crupg_carview_handler(void *widget, int event)
{
    if (event == 9 && WP(widget, 0x5c) != 0) {
        WP(widget, 0x114) = 0;
        carsel_load_car_damage(widget, 0);
    }
    return 1;
}

/* upgrade confirmation callback: "yes" pays the price of every level up to the offered one */
/* 0x466410 */
int crupg_on_buy_confirm(int event, unsigned char *handled)
{
    CdbCar car;
    CC_F32 float total;
    int button, i, price;

    if (event == 3) {
        *handled = 1;
    } else {
        if (event != 1) {
            *handled = 0;
            return 2;
        }
        button = ui_get_selected_button();
        if (button > 1) {
            *handled = 0;
            return 2;
        }
        *handled = 1;
        if (button != 1) {
            cdb_find_car(NULL, &g_cur_carid, 0, &car);
            total = 0.0f;
            for (i = 1; i <= g_level + 1; i++) {
                if (car.upgrade_level < i) {
                    price = cardb_get_field_39c_by_id(&car.car_id, i);
                    total = (double)price + total;
                }
            }
            if (career_adjust_career_value(g_player_id, -total) != -1) {
                car.upgrade_level = g_level + 1;
                cdb_put_car(&car);
                crupg_refresh_screen(0);
                crupg_build_level_labels();
                crupg_update_stat_bars(0);
                evpanel_invalidate_cache();
            }
        }
    }
    return 2;
}

/* ask to buy the upgrade (blocked while the car is damaged or when the player can't pay) */
/* 0x466530 */
int crupg_show_buy_prompt(int arg)
{
    CdbCar car;
    char money[80];
    float a, b, c, d;
    CC_F32 float total;
    int i, price;

    (void)arg;
    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    fe_repair_summarize_damage(car.damage_part, &a, &b, &c, &d);
    if (a + b + c + d <= 0.0f) {
        total = 0.0f;
        for (i = 1; i <= g_level + 1; i++) {
            if (car.upgrade_level < i) {
                price = cardb_get_field_39c_by_id(&car.car_id, i);
                total = (double)price + total;
            }
        }
        if (career_get_career_value(g_player_id) < total) {
            DAT_006824c0 = text_get(0x1ad);
            DAT_006824c4 = NULL;
            ui_show_message(1, &DAT_006824c0, 0x100, 0, 0);
            return 2;
        }
        fe_format_currency(money, total);
        sprintf((char *)&DAT_006824d0, text_get(0xf8), money);
        DAT_006824c0 = text_get(g_level + 0xea);
        DAT_006824c4 = (char *)&DAT_006824d0;
        DAT_006824c8 = text_get(0x2fb);
        DAT_006824cc = text_get(0x2fd);
        ui_show_menu(2, &DAT_006824c0, 2, &DAT_006824c8, 0, 0, 0, crupg_on_buy_confirm);
    } else {
        DAT_006824c0 = text_get(0xe9);
        DAT_006824c4 = NULL;
        ui_show_message(1, &DAT_006824c0, 0x100, 0, 0);
    }
    return 2;
}

/* 0x466700 */
int crupg_bind_widget_table(MenuScreen *screen)
{
    screen->uibind_table = &DAT_005b2974;
    return 0;
}

/* 0x466730 */
int crupg_init_screen(MenuScreen *screen)
{
    MenuEntry *a, *b;
    MenuEntry *car;

    a = TW(DAT_005b29ac);
    WF(a) &= 0x7f;
    b = TW(DAT_005b29c8);
    WF(b) |= 0x80;
    if ((g_render_flags & 1) != 0) {
        WF(a) |= 0x80;
        WF(b) &= 0x7f;
    }
    car = ui_find_entry_by_name(screen, "CAR_SELECT_OBJ3DP1");
    WP(car, 0x10c) = (void *)crupg_carview_handler;
    carsel_load_car_damage(car, 0);
    carshow_init(car, 0);
    crupg_refresh_screen(0);
    crupg_format_price_label();
    return 0;
}

/* 0x4667b0 */
int crupg_select_current_car(void)
{
    g_car_mode12 = g_cur_caridx;
    return 0;
}

/* 0x4667e0 */
int crupg_set_title(int arg)
{
    CdbCar car;

    (void)arg;
    cdb_find_car(NULL, &g_cur_carid, 0, &car);
    career_format_career_title();
    WF(TW(DAT_005b2afc)) &= 0xfe;
    WF(TW(DAT_005b2b18)) &= 0xfe;
    WF(TW(DAT_005b2b34)) &= 0xfe;
    return 0;
}

/* clear the flag bits of 3 level widgets, mark those above the owned level (byte +0xb bit 3) */
/* 0x466850 */
void crupg_set_level_widget_flags(void *rec, void *w1, void *w2, void *w3)
{
    *(unsigned int *)((char *)w1 + 8) &= 0xf7ffff7f;
    *(unsigned int *)((char *)w2 + 8) &= 0xf7ffff7f;
    *(unsigned int *)((char *)w3 + 8) &= 0xf7ffff7f;
    if (WI(rec, 0xc) < 1)
        WB(w1, 0xb) |= 8;
    if (WI(rec, 0xc) < 2)
        WB(w2, 0xb) |= 8;
    if (WI(rec, 0xc) < 3)
        WB(w3, 0xb) |= 8;
}
