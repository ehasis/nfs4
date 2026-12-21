/* seg034: car selection frontend screens (carsel_*): colour change, opponent list, player/opponent init. */
#include "nfs4.h"
#include <stdio.h>

#define DAT_007c4b30 ((char *)&g_gamename)
#define DAT_007c4b84 ((char *)&g_name2)

/* byte at +8 of a menu entry (visible/disabled bits) */
#define EF(e) (*(unsigned char *)((char *)(e) + 8))
#define EW(e, off) (*(int *)((char *)(e) + (off)))
/* pointer slots of a menu entry (text 0x58, callbacks 0x84/0x10c/0x58; of a 3D object entry the model 0x5c and the
   damage state 0x114), by PSLOT (spec R09b) */
#define EP(e, off) (*(void **)PSLOT(MenuEntry, e, off))

/* menu callback of the CE_EDITP1 button */
/* 0x4420d0 */
int carsel_set_p1_edit_flag(void)
{
    DAT_00661a08 = 1;
    return 5;
}

/* menu callback of the CE_EDITP2 button */
/* 0x442100 */
int carsel_set_p2_edit_flag(void)
{
    DAT_00661a08 = 2;
    return 5;
}

/* next colour of the P1 car; refreshes the 3D object and colour selector */
/* 0x442130 */
int carsel_next_color_p1(void)
{
    int cur, cnt;
    MenuEntry *e;

    cur = cardb_get_user_value_b(g_cur_caridx, 0);
    cnt = cardb_get_color_count(g_cur_caridx);
    if (cur >= 0 && cnt > 0) {
        cur++;
        cur = cur % cnt;
        cardb_set_user_value_b(g_cur_caridx, 0, (short)cur);
        e = ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP1");
        if (e != NULL)
            *((unsigned char *)e + 0x106) = 1;
        e = ui_find_entry_by_name(menu_get_current_screen(), "CAR_COLOR_SELECT_P1");
        colorsel_reload_from_car(e);
    }
    return 2;
}

/* same for P2 (no NULL check on the 3D object in the original) */
/* 0x4421e0 */
int carsel_next_color_p2(void)
{
    int cur, cnt;
    MenuEntry *e;

    cur = cardb_get_user_value_b(g_s_carsel2, 1);
    cnt = cardb_get_color_count(g_s_carsel2);
    if (cur >= 0 && cnt > 0) {
        cur++;
        cur = cur % cnt;
        cardb_set_user_value_b(g_s_carsel2, 1, (short)cur);
        e = ui_find_entry_by_name(menu_get_current_screen(), "CAR_SELECT_OBJ3DP2");
        *((unsigned char *)e + 0x106) = 1;
        e = ui_find_entry_by_name(menu_get_current_screen(), "CAR_COLOR_SELECT_P2");
        colorsel_reload_from_car(e);
    }
    return 2;
}

/* load the saved damage of a car of player 1/2 into the 3D model (car+0x5c) */
/* 0x442290 */
void carsel_load_car_damage(void *car, int player2)
{
    CdbCar rec;
    char *player;
    void *data;
    int size;

    if (car != 0 && EP(car, 0x5c) != 0) {
        player = DAT_007c4b30;
        if (player2 != 0)
            player = DAT_007c4b84;
        EP(car, 0x114) = 0;
        if (cdb_load_car_damage_file(*(int *)(player + 0x50), g_cur_carid, &rec, &data, &size) != 0) {
            memcpy((&DAT_0066198c), rec.damage_state, 0x50);
            memcpy((&DAT_006619dc), rec.damage_part, 0x28);
            EP(car, 0x114) = &DAT_0066198c;
            if (data != NULL) {
                mrc_restore_base_geometry(*(Mrc **)PSLOT(MenuEntry, car, 0x5c));
                mrc_apply_damage_state(*(Mrc **)PSLOT(MenuEntry, car, 0x5c), (int *)data, 1.0f);
                mem_free(data);
            }
        }
    }
}

/* init of the P1 car screen: title, colour button, 3D object, edit button */
/* 0x442370 */
int carsel_init_p1(MenuScreen *screen)
{
    MenuEntry *e;

    audio_noop_b();
    e = ui_find_entry_by_name(screen, "playerCarTitle");
    EP(e, 0x58) = text_get(0x334);
    if (g_conntype == 1)
        EP(e, 0x58) = text_get(0x3d2);
    e = ui_find_entry_by_name(screen, "CAR_COLOR_CHANGE_BUTTON");
    EP(e, 0x84) = (void *)carsel_next_color_p1;
    e = ui_find_entry_by_name(screen, "hidethis");
    EF(e) |= 0x80;
    e = ui_find_entry_by_name(screen, "CAR_SELECT_OBJ3DP1");
    carshow_init(e, 1);
    EP(e, 0x10c) = (void *)vidwall_on_select_mode1;
    e = ui_find_entry_by_name(screen, "CE_EDITP1");
    if (g_conntype < 2 && g_trackmode != 1 && g_trackmode != 2) {
        EP(e, 0x84) = (void *)carsel_set_p1_edit_flag;
    } else {
        EF(e) |= 1;
    }
    return 0;
}

/* refresh colour selector / convertible / compare / showcase widgets for the P1 car */
/* 0x442480 */
int carsel_update_color_p1(MenuScreen *screen)
{
    MenuEntry *e;

    cardump_run_car_capture();
    g_scenecar2 = g_cur_caridx;
    cardb_get_by_index(g_cur_caridx);
    e = ui_find_entry_by_name(screen, "CAR_COLOR_SELECT_P1");
    EF(e) &= 0x7e;
    if (cardb_flag_0x10(g_cur_caridx) != 0 || cardb_get_color_count(g_cur_caridx) == 1
        || cardb_flag_0x8000(g_cur_caridx) != 0)
        EF(e) |= 0x81;
    e = ui_find_entry_by_name(screen, "CAR_COLOR_CHANGE_BUTTON");
    EF(e) &= 0xfe;
    if (cardb_flag_0x10(g_cur_caridx) != 0 || cardb_get_color_count(g_cur_caridx) == 1
        || cardb_flag_0x8000(g_cur_caridx) != 0)
        EF(e) |= 1;
    if (cardb_flag_0x100(g_cur_caridx) != 0 && cardb_flag_0x200(g_cur_caridx) == 0) {
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT");
        EF(e) &= 0xfe;
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT_LIST");
        EF(e) &= 0x7e;
    } else {
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT");
        EF(e) |= 1;
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT_LIST");
        EF(e) |= 1;
        g_s_val_b4c = 0;
    }
    if (cardb_flag_0x200(g_cur_caridx) != 0)
        g_s_val_b4c = 1;
    e = ui_find_entry_by_name(screen, "carcompare");
    EF(e) &= 0xfe;
    if (cardb_flag_0x10(g_cur_caridx) != 0 || g_conntype > 1)
        EF(e) |= 1;
    e = ui_find_entry_by_name(screen, "showcase");
    EF(e) |= 1;
    if (g_conntype < 2) {
        if (cardb_flag_0x800(g_cur_caridx) != 0)
            EF(e) &= 0xfe;
    }
    return 0;
}

/* copy the P1 car into the showcase variables (opponent index - 5 when a class is chosen) */
/* 0x442650 */
void carsel_sync_car_p1(void)
{
    g_cmpcar1 = g_cur_caridx;
    g_cmpcar2 = g_cur_caridx;
    if (g_opt_d04 > 4)
        g_cmpcar2 = g_opt_d04 - 5;
}

/* init of the P2 car screen */
/* 0x442690 */
int carsel_init_p2(MenuScreen *screen)
{
    MenuEntry *e;

    audio_noop_b();
    e = ui_find_entry_by_name(screen, "CE_EDITP2");
    if (g_conntype < 2 && g_trackmode != 1 && g_trackmode != 2) {
        EP(e, 0x84) = (void *)carsel_set_p2_edit_flag;
    } else {
        EF(e) |= 1;
    }
    e = ui_find_entry_by_name(screen, "CAR_COLOR_CHANGE_BUTTON");
    EP(e, 0x84) = (void *)carsel_next_color_p2;
    e = ui_find_entry_by_name(screen, "showcase");
    EF(e) |= 1;
    if (cardb_flag_0x800(g_s_carsel2) != 0)
        EF(e) &= 0xfe;
    e = ui_find_entry_by_name(screen, "CAR_SELECT_OBJ3DP2");
    carshow_init(e, 1);
    EP(e, 0x10c) = (void *)vidwall_on_select_mode2;
    return 0;
}

/* slot of the local player (0 when not in a network session) */
/* 0x442760 */
int carsel_get_player_slot(void)
{
    int slot = 0;

    if (g_gfx_fog != 0)
        slot = DAT_007c3d30;
    return slot;
}

/* P2 counterpart of carsel_update_color_p1 */
/* 0x442780 */
int carsel_update_color_p2(MenuScreen *screen)
{
    MenuEntry *e;

    cardump_run_car_capture();
    g_scenecar2 = g_s_carsel2;
    e = ui_find_entry_by_name(screen, "showcase");
    EF(e) |= 1;
    if (cardb_flag_0x800(g_s_carsel2) != 0)
        EF(e) &= 0xfe;
    e = ui_find_entry_by_name(screen, "CAR_COLOR_SELECT_P2");
    if (cardb_flag_0x10(g_s_carsel2) != 0 || cardb_get_color_count(g_s_carsel2) == 1)
        EF(e) |= 0x81;
    else
        EF(e) &= 0x7e;
    e = ui_find_entry_by_name(screen, "CAR_COLOR_CHANGE_BUTTON");
    if (cardb_flag_0x10(g_s_carsel2) != 0 || cardb_get_color_count(g_s_carsel2) == 1)
        EF(e) |= 1;
    else
        EF(e) &= 0xfe;
    if (cardb_flag_0x100(g_s_carsel2) != 0 && cardb_flag_0x200(g_s_carsel2) == 0) {
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT");
        EF(e) &= 0xfe;
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT_LIST");
        EF(e) &= 0x7e;
    } else {
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT");
        EF(e) |= 1;
        e = ui_find_entry_by_name(screen, "CONVERTIBLE_OPT_LIST");
        g_s_val_ba0 = 0;
        EF(e) |= 1;
    }
    if (cardb_flag_0x200(g_s_carsel2) != 0)
        g_s_val_ba0 = 1;
    e = ui_find_entry_by_name(screen, "carcompare");
    if (cardb_flag_0x10(g_s_carsel2) != 0)
        EF(e) |= 1;
    else
        EF(e) &= 0xfe;
    return 0;
}

/* copy the P2 car into the showcase variables */
/* 0x442920 */
void carsel_sync_car_p2(void)
{
    g_cmpcar1 = g_s_carsel2;
    g_cmpcar2 = g_s_carsel2;
    if (g_opt_d04 > 4)
        g_cmpcar2 = g_opt_d04 - 5;
}

/* show/hide the showcase and compare widgets depending on the chosen opponent */
/* 0x442960 */
void carsel_update_showcase_compare(MenuScreen *screen)
{
    MenuEntry *e;

    e = ui_find_entry_by_name(screen, "showcase");
    EF(e) |= 1;
    if (g_opt_d04 > 4) {
        if (cardb_flag_0x800(g_opt_d04 - 5) != 0)
            EF(e) &= 0xfe;
    }
    e = ui_find_entry_by_name(screen, "compare");
    EF(e) |= 1;
    if (g_opt_d04 > 4)
        EF(e) &= 0xfe;
}

/* show/hide the traffic button and its cascade list */
/* 0x4429f0 */
void carsel_update_traffic_widgets(MenuEntry *traffic_btn, MenuEntry *cascade)
{
    int show = 0;
    int n = 1;

    EF(traffic_btn) &= 0xfe;
    EF(cascade) &= 0x7e;
    if (g_trackmode != 3) {
        switch (g_conntype) {
        case 0:
            n = 1;
            break;
        case 1:
        case 2:
        case 3:
            n = 2;
            break;
        case 4:
            n = g_packet_session_info.num_players;
            break;
        }
        if (g_opt_d00 + n == 8 || g_trackmode == 2 || g_trackmode == 1 || g_trackmode == 4)
            show = 1;
        if (show || g_conntype == 3) {
            EF(traffic_btn) |= 1;
            EF(cascade) |= 0x81;
        }
    }
}

/* fill the 12 CARn widgets with the selectable cars of the chosen class */
/* 0x442ab0 */
void carsel_fill_opponent_list(MenuScreen *screen, int selected)
{
    char name[8];
    MenuEntry *e;
    int car = 0;
    int limit, i;

    if (g_opt_d04 < 5 && g_opt_d04 != 0) {
        limit = cardb_get_count() - DAT_005b31d4;
        for (i = 0; i < 12; i++) {
            sprintf(name, "CAR%d", i);
            e = ui_find_entry_by_name(screen, name);
            for (; car < limit; car++) {
                if (cardb_is_car_selectable(car) != 0) {
                    int cls = g_opt_d04 - 1;
                    if (cardb_get_class(car) == cls)
                        break;
                }
            }
            if (limit <= car)
                break;
            if (car == selected)
                EW(e, 0x6c) = 0xff34f9d5;
            else
                EW(e, 0x6c) = 0xff1a7c6b;
            EP(e, 0x58) = cardb_get_string(car, 2);
            car++;
            EF(e) &= 0x7e;
        }
        for (car = i; car < 12; car++) {
            sprintf(name, "CAR%d", car);
            e = ui_find_entry_by_name(screen, name);
            EF(e) |= 0x80;
        }
    } else {
        for (car = 0; car < 12; car++) {
            sprintf(name, "CAR%d", car);
            e = ui_find_entry_by_name(screen, name);
            EF(e) |= 0x80;
        }
    }
}

/* init of the opponent screen of player 1 */
/* 0x442c40 */
int carsel_init_opponent_p1(MenuScreen *screen)
{
    MenuEntry *e, *cascade;

    e = ui_find_entry_by_name(screen, "TRAFFIC_BUTTON");
    cascade = ui_find_entry_by_name(screen, "TRAFFIC_CASCADE");
    carsel_update_traffic_widgets(e, cascade);
    e = ui_find_entry_by_name(screen, "OPPNUM");
    EF(e) &= 0xfe;
    if (g_trackmode == 3)
        EF(e) |= 1;
    e = ui_find_entry_by_name(screen, "OPPNUM_CASCADE");
    EF(e) &= 0x7e;
    if (g_trackmode == 3)
        EF(e) |= 0x81;
    carsel_update_showcase_compare(screen);
    e = ui_find_entry_by_name(screen, "OPPONENT_3DOBJ");
    carsel_fill_opponent_list(screen, EW(e, 0xec) - 5);
    return 0;
}

/* init of the opponent screen of player 2 */
/* 0x442d10 */
int carsel_init_opponent_p2(MenuScreen *screen)
{
    MenuEntry *e, *cascade;

    audio_noop_b();
    DAT_005b04e4 = g_opt_d04;
    if (g_opt_d04 > 4 || g_opt_d04 == 0)
        DAT_005b04e4 = 0;
    carsel_update_showcase_compare(screen);
    e = ui_find_entry_by_name(screen, "TRAFFIC_BUTTON");
    cascade = ui_find_entry_by_name(screen, "TRAFFIC_CASCADE");
    carsel_update_traffic_widgets(e, cascade);
    e = ui_find_entry_by_name(screen, "OPPONENT_3DOBJ");
    carshow_init(e, 2);
    carsel_fill_opponent_list(screen, EW(e, 0xe4) - 5);
    EP(e, 0x10c) = (void *)vidwall_on_select_mode3;
    e = ui_find_entry_by_name(screen, "OPPONENT_OPPCARS");
    EP(e, 0x58) = (void *)vidwall_init_default_panel;
    e = ui_find_entry_by_name(screen, "OPPNUM");
    EP(e, 0x58) = (void *)vidwall_init_default_panel;
    e = ui_find_entry_by_name(screen, "OPPNUM_CASCADE");
    EP(e, 0x58) = (void *)vidwall_init_default_panel;
    return 0;
}

/* showcase variables = opponent car index (selection - 5) */
/* 0x442e10 */
void carsel_set_opponent_car(void)
{
    g_scenecar2 = g_opt_d04 - 5;
    g_cmpcar2 = g_scenecar2;
    g_cmpcar1 = g_scenecar2;
}
