/* seg035: car tuning frontend screen (cartune_*): 7 CE_* sliders (engine, brakes, steering, gears, suspension,
   aero, tires), tuning data of the player cars, done/cancel/default buttons. */
#include "nfs4.h"
#include <string.h>


/* current tuning values (7 floats) at 0x661a14, the snapshot of the slider positions at 0x661a30 */
#define TUNE(n) (*(float *)((char *)&DAT_00661a14 + 4 * (n)))
#define SNAP(n) (*(float *)((char *)&DAT_00661a30 + 4 * (n)))
/* limits of the 7 values: maximum 0x5ba284.., minimum 0x5ba2a0.., defaults 0x5ba268.. */
#define TMAX(n) (*(float *)((char *)&DAT_005ba284 + 4 * (n)))
#define TMIN(n) (*(float *)((char *)&DAT_005ba2a0 + 4 * (n)))
#define TDEF(n) (*(float *)((char *)&g_default_data + 4 * (n)))

#define EF(e) (*(unsigned char *)((char *)(e) + 8))
#define P1CAR ((int *)&g_cur_caridx)
#define P2CAR ((int *)&g_s_carsel2)
#define TMP_TABLE ((unsigned char *)&DAT_008af960)
#define TABLE_P1 ((unsigned char *)&g_carspec_table_p1)
#define TABLE_P2 ((unsigned char *)&g_carspec_table_p2)
/* DAT_00661a10: the screen of the tuning menu (pointer slot; int in datasyms.tsv) */
#define TUNE_SCREEN (*(MenuScreen **)&DAT_00661a10)
/* a key callback in the cb_key slot of an entry (+0x48) */
#define SET_KEY_CB(e, fn) (PFIELD(MenuEntryHeader, &(e)->hdr, cb_key) = (void (*)(void))(uintptr_t)(fn))

/* copy the tuning of the car into the 7 current values (defaults if the car has none) */
/* 0x442e50 */
void cartune_load_from_car(int car)
{
    int *id = NULL;
    unsigned char *data = NULL;
    int player;

    if (cardb_get_by_index(car) != NULL)
        id = cardb_get_id_ptr(car);
    if (id != NULL) {
        if (DAT_00661a0c == P1CAR) {
            player = 0;
            data = carspec_get_data_by_id(player, id);
        } else if (DAT_00661a0c == P2CAR) {
            player = 1;
            data = carspec_get_data_by_id(player, id);
        }
    }
    if (data == NULL)
        data = (unsigned char *)&g_default_data;
    memcpy(&TUNE(0), data, 0x1c);
}

/* store the 7 current values into the car's tuning record */
/* 0x442ef0 */
void cartune_save_to_car(int car)
{
    int *id = NULL;
    unsigned char *data = NULL;
    int player;

    if (cardb_get_by_index(car) != NULL)
        id = cardb_get_id_ptr(car);
    if (id != NULL) {
        if (DAT_00661a0c == P1CAR) {
            player = 0;
            data = carspec_get_data_by_id(player, id);
        } else if (DAT_00661a0c == P2CAR) {
            player = 1;
            data = carspec_get_data_by_id(player, id);
        }
    }
    if (data != NULL)
        memcpy(data, &TUNE(0), 0x1c);
}

/* slider position (0..1) -> value in [lo, hi], clamped */
static float tune_slider_value(void *slider, float hi, float lo)
{
    CC_F32 float range, v, t, r;

    range = hi - lo;
    v = slider_get_value(slider, 0) * range + lo;
    t = v;
    if (lo > v)
        t = lo;
    if (t > hi) {
        r = hi;
    } else {
        r = v;
        if (lo > v)
            r = lo;
    }
    return r;
}

/* slider callback: engine tuning */
/* 0x442f80 */
void cartune_slider_engine_cb(void *slider)
{
    TUNE(0) = tune_slider_value(slider, TMAX(0), TMIN(0));
}

/* slider callback: brake balance */
/* 0x443010 */
void cartune_slider_brake_cb(void *slider)
{
    TUNE(1) = tune_slider_value(slider, TMAX(1), TMIN(1));
}

/* slider callback: steering speed */
/* 0x4430a0 */
void cartune_slider_steering_cb(void *slider)
{
    TUNE(2) = tune_slider_value(slider, TMAX(2), TMIN(2));
}

/* slider callback: gear ratios */
/* 0x443130 */
void cartune_slider_gears_cb(void *slider)
{
    TUNE(3) = tune_slider_value(slider, TMAX(3), TMIN(3));
}

/* slider callback: suspension */
/* 0x4431c0 */
void cartune_slider_suspension_cb(void *slider)
{
    TUNE(4) = tune_slider_value(slider, TMAX(4), TMIN(4));
}

/* slider callback: aerodynamics */
/* 0x443250 */
void cartune_slider_aero_cb(void *slider)
{
    TUNE(5) = tune_slider_value(slider, TMAX(5), TMIN(5));
}

/* slider callback: tires */
/* 0x4432e0 */
void cartune_slider_tires_cb(void *slider)
{
    TUNE(6) = tune_slider_value(slider, TMAX(6), TMIN(6));
}

/* set one slider to (value - min) / (max - min) */
static void tune_set_slider(MenuEntry *e, int n)
{
    CC_F32 float lo, hi, pos;

    lo = TMIN(n);
    hi = TMAX(n);
    pos = (TUNE(n) - lo) / (hi - lo);
    slider_set_value(e, pos, 0);
}

/* move the 7 sliders to the current tuning values */
/* 0x443370 */
void cartune_set_sliders_from_values(MenuScreen *screen)
{
    MenuEntry *e;

    if (screen != NULL) {
        e = ui_find_entry_by_name(screen, "CE_ENGINETUNE");
        if (e != NULL)
            tune_set_slider(e, 0);
        e = ui_find_entry_by_name(screen, "CE_BRAKEBAL");
        if (e != NULL)
            tune_set_slider(e, 1);
        e = ui_find_entry_by_name(screen, "CE_STEERINGSPD");
        if (e != NULL)
            tune_set_slider(e, 2);
        e = ui_find_entry_by_name(screen, "CE_BGRRATS");
        if (e != NULL)
            tune_set_slider(e, 3);
        e = ui_find_entry_by_name(screen, "CE_SUSPENSION");
        if (e != NULL)
            tune_set_slider(e, 4);
        e = ui_find_entry_by_name(screen, "CE_AERODYN");
        if (e != NULL)
            tune_set_slider(e, 5);
        e = ui_find_entry_by_name(screen, "CE_TIRES");
        if (e != NULL)
            tune_set_slider(e, 6);
    }
}

/* remember the slider positions (0 when a slider does not exist) */
/* 0x4435c0 */
void cartune_snapshot_sliders(MenuScreen *screen)
{
    MenuEntry *e;

    if (screen != NULL) {
        SNAP(0) = 0.0f;
        SNAP(1) = 0.0f;
        SNAP(2) = 0.0f;
        SNAP(3) = 0.0f;
        SNAP(4) = 0.0f;
        SNAP(5) = 0.0f;
        SNAP(6) = 0.0f;
        e = ui_find_entry_by_name(screen, "CE_ENGINETUNE");
        if (e != NULL)
            SNAP(0) = slider_get_value(e, 0);
        e = ui_find_entry_by_name(screen, "CE_BRAKEBAL");
        if (e != NULL)
            SNAP(1) = slider_get_value(e, 0);
        e = ui_find_entry_by_name(screen, "CE_STEERINGSPD");
        if (e != NULL)
            SNAP(2) = slider_get_value(e, 0);
        e = ui_find_entry_by_name(screen, "CE_BGRRATS");
        if (e != NULL)
            SNAP(3) = slider_get_value(e, 0);
        e = ui_find_entry_by_name(screen, "CE_SUSPENSION");
        if (e != NULL)
            SNAP(4) = slider_get_value(e, 0);
        e = ui_find_entry_by_name(screen, "CE_AERODYN");
        if (e != NULL)
            SNAP(5) = slider_get_value(e, 0);
        e = ui_find_entry_by_name(screen, "CE_TIRES");
        if (e != NULL)
            SNAP(6) = slider_get_value(e, 0);
    }
}

/* did any slider move since the snapshot? 1 when screen is NULL; a missing slider keeps the previous
   result (initially 1), so a missing first slider makes the answer 1. Result in AL only. */
/* 0x443720 */
char cartune_sliders_changed(MenuScreen *screen)
{
    char changed = 1;
    MenuEntry *e;

    if (screen != NULL) {
        e = ui_find_entry_by_name(screen, "CE_ENGINETUNE");
        if (e != NULL) {
            if (slider_get_value(e, 0) != SNAP(0))
                changed = 1;
            else
                changed = 0;
        }
        if (changed == 0) {
            e = ui_find_entry_by_name(screen, "CE_BRAKEBAL");
            if (e != NULL) {
                if (slider_get_value(e, 0) != SNAP(1))
                    changed = 1;
                else
                    changed = 0;
            }
        }
        if (changed == 0) {
            e = ui_find_entry_by_name(screen, "CE_STEERINGSPD");
            if (e != NULL) {
                if (slider_get_value(e, 0) != SNAP(2))
                    changed = 1;
                else
                    changed = 0;
            }
        }
        if (changed == 0) {
            e = ui_find_entry_by_name(screen, "CE_BGRRATS");
            if (e != NULL) {
                if (slider_get_value(e, 0) != SNAP(3))
                    changed = 1;
                else
                    changed = 0;
            }
        }
        if (changed == 0) {
            e = ui_find_entry_by_name(screen, "CE_SUSPENSION");
            if (e != NULL) {
                if (slider_get_value(e, 0) != SNAP(4))
                    changed = 1;
                else
                    changed = 0;
            }
        }
        if (changed == 0) {
            e = ui_find_entry_by_name(screen, "CE_AERODYN");
            if (e != NULL) {
                if (slider_get_value(e, 0) != SNAP(5))
                    changed = 1;
                else
                    changed = 0;
            }
        }
        if (changed == 0) {
            e = ui_find_entry_by_name(screen, "CE_TIRES");
            if (e != NULL) {
                if (slider_get_value(e, 0) != SNAP(6))
                    changed = 1;
                else
                    changed = 0;
            }
        }
    }
    return changed;
}

/* install the 7 slider callbacks, then show the current values and snapshot them */
/* 0x4438e0 */
int cartune_init_sliders(MenuScreen *screen)
{
    MenuEntry *e;

    e = ui_find_entry_by_name(screen, "CE_ENGINETUNE");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_engine_cb);
    e = ui_find_entry_by_name(screen, "CE_BRAKEBAL");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_brake_cb);
    e = ui_find_entry_by_name(screen, "CE_STEERINGSPD");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_steering_cb);
    e = ui_find_entry_by_name(screen, "CE_BGRRATS");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_gears_cb);
    e = ui_find_entry_by_name(screen, "CE_SUSPENSION");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_suspension_cb);
    e = ui_find_entry_by_name(screen, "CE_AERODYN");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_aero_cb);
    e = ui_find_entry_by_name(screen, "CE_TIRES");
    if (e != NULL)
        slider_set_callback(e, (void *)cartune_slider_tires_cb);
    cartune_set_sliders_from_values(screen);
    cartune_snapshot_sliders(screen);
    return 0;
}

/* write the tuning of the current player to its carspecs file; 0 or 0xe on failure */
/* 0x443a00 */
int cartune_store_tuning_file(void)
{
    int ok;
    unsigned char *src;

    if (DAT_00661a0c == P1CAR)
        ok = carspec_save_player(0);
    else if (DAT_00661a0c == P2CAR)
        ok = carspec_save_player(1);
    else
        ok = 0;
    if (ok != 0) {
        if (DAT_00661a0c == P1CAR) {
            src = TABLE_P1;
        } else {
            if (DAT_00661a0c != P2CAR)
                return 0;
            src = TABLE_P2;
        }
        carspec_copy_table(TMP_TABLE, src);
        return 0;
    }
    return 0xe;
}

/* answer callback of the "reset to defaults" question: button 0 = yes */
/* 0x443a90 */
int cartune_reset_defaults_cb(int event, char *handled)
{
    if (event != 1)
        return 0;
    if (ui_get_selected_button() == 0) {
        TUNE(0) = TDEF(0);
        TUNE(1) = TDEF(1);
        TUNE(2) = TDEF(2);
        TUNE(3) = TDEF(3);
        TUNE(4) = TDEF(4);
        TUNE(5) = TDEF(5);
        TUNE(6) = TDEF(6);
        cartune_set_sliders_from_values(TUNE_SCREEN);
    }
    if (handled != NULL)
        *handled = 1;
    return 2;
}

/* DONE button (and the racenow/exitprogram/optionsnow buttons): on ENTER keep the tuning */
/* 0x443b40 */
int cartune_done_button_cb(MenuEntry *a, MenuScreen *screen, short key)
{
    unsigned char differs;

    if (key == 0xd) {
        if (cartune_sliders_changed(screen) != 0)
            cartune_save_to_car(*DAT_00661a0c);
        if (DAT_00661a0c == P1CAR)
            differs = carspec_tables_differ(TABLE_P1, TMP_TABLE);
        else if (DAT_00661a0c == P2CAR)
            differs = carspec_tables_differ(TABLE_P2, TMP_TABLE);
        else
            differs = 0;
        if (differs != 0)
            cartune_store_tuning_file();
        return fewid_button_key((MenuEntryButton *)a, screen, 0xd);
    }
    return fewid_button_key((MenuEntryButton *)a, screen, key);
}

/* CANCEL button: on ENTER save the slider changes and restore the table backup if it differs */
/* 0x443c10 */
int cartune_cancel_button_cb(MenuEntry *a, MenuScreen *screen, short key)
{
    unsigned char differs;

    if (key == 0xd) {
        if (cartune_sliders_changed(screen) != 0)
            cartune_save_to_car(*DAT_00661a0c);
        if (DAT_00661a0c == P1CAR) {
            differs = carspec_tables_differ(TABLE_P1, TMP_TABLE);
            if (differs != 0)
                carspec_copy_table(TABLE_P1, TMP_TABLE);
        } else if (DAT_00661a0c == P2CAR) {
            differs = carspec_tables_differ(TABLE_P2, TMP_TABLE);
            if (differs != 0)
                carspec_copy_table(TABLE_P2, TMP_TABLE);
        }
    }
    return fewid_button_key((MenuEntryButton *)a, screen, key);
}

/* car list of the tuning screen: when the car changed, save the old tuning and load the new one */
/* 0x443cd0 */
int cartune_car_select_cb(MenuEntry *a, MenuScreen *screen, unsigned short key)
{
    int car, ret;

    car = *DAT_00661a0c;
    ret = fewid_popuplist_key((MenuEntryDroplist *)a, screen, key);
    if (car != *DAT_00661a0c) {
        if (cartune_sliders_changed(screen) != 0)
            cartune_save_to_car(car);
        cartune_load_from_car(*DAT_00661a0c);
        cartune_init_sliders(screen);
    }
    return ret;
}

/* DEFAULT button: on ENTER ask "reset to defaults?" (yes/no menu) */
/* 0x443d40 */
int cartune_default_button_cb(MenuEntry *a, MenuScreen *screen, short key)
{
    int ret = 0;

    if (key == 0xd && a != NULL && screen != NULL) {
        DAT_00661a4c = text_get(0x40c);
        DAT_00661a50 = text_get(0x2fb);
        DAT_00661a54 = text_get(0x2fc);
        ui_show_menu(1, &DAT_00661a4c, 2, &DAT_00661a50, 0, 1, 0, cartune_reset_defaults_cb);
        ret = 2;
    }
    return ret;
}

/* hook the key callbacks of the DONE and CANCEL buttons */
/* 0x443dd0 */
void cartune_hook_done_cancel(MenuScreen *screen)
{
    MenuEntry *done, *cancel;

    done = ui_find_entry_by_name(screen, "CEB_DONE");
    cancel = ui_find_entry_by_name(screen, "CEB_CANCEL");
    SET_KEY_CB(done, cartune_done_button_cb);
    SET_KEY_CB(cancel, cartune_cancel_button_cb);
}

/* set up the buttons of the tuning screen for the mode (0..3); 1/2 show the race/exit/options buttons */
/* 0x443e20 */
void cartune_setup_buttons(MenuScreen *screen, unsigned int mode)
{
    MenuEntry *race, *exitp, *options, *slct;

    if (screen == NULL)
        return;
    cartune_hook_done_cancel(screen);
    race = ui_find_entry_by_name(screen, "racenow");
    exitp = ui_find_entry_by_name(screen, "exitprogram");
    options = ui_find_entry_by_name(screen, "optionsnow");
    slct = ui_find_entry_by_name(screen, "CE_SLCT_CAR");
    if (race != NULL && exitp != NULL && options != NULL) {
        SET_KEY_CB(race, cartune_done_button_cb);
        SET_KEY_CB(exitp, cartune_done_button_cb);
        SET_KEY_CB(options, cartune_done_button_cb);
        if (mode == 1 || mode == 2) {
            EF(race) &= 0x7f;
            EF(exitp) &= 0x7f;
            EF(options) &= 0x7f;
        } else {
            EF(race) |= 0x80;
            EF(exitp) |= 0x80;
            EF(options) |= 0x80;
        }
        if (g_fe_alt_render_mode != 0) {
            EF(race) |= 0x80;
            EF(exitp) |= 0x80;
            EF(options) |= 0x80;
        }
    }
    if (slct != NULL) {
        if (mode == 1) {
            PFIELD(MenuEntryHeader, &slct->hdr, listname) = &DAT_005b04f0;
            SET_KEY_CB(slct, cartune_car_select_cb);
            EF(slct) &= 0x7f;
        } else if (mode == 2) {
            PFIELD(MenuEntryHeader, &slct->hdr, listname) = &DAT_005b04f8;
            SET_KEY_CB(slct, cartune_car_select_cb);
            EF(slct) &= 0x7f;
        } else if (mode == 3) {
            PFIELD(MenuEntryHeader, &slct->hdr, listname) = &DAT_005b04f0;
            SET_KEY_CB(slct, cartune_car_select_cb);
            EF(slct) |= 0x80;
        }
        if (g_fe_alt_render_mode != 0)
            EF(slct) |= 0x80;
    }
}

/* choose player 1/2 from the requested mode, back up its carspec table, load the tuning, set up the buttons */
/* 0x443fe0 */
int cartune_enter_screen(MenuScreen *screen)
{
    int ret = 0;

    TUNE_SCREEN = screen;
    switch (DAT_00661a08) {
    default:
        if (DAT_00661a04 < 2) {
            if (DAT_00661a04 != 1) {
                ret = 1;
                break;
            }
        } else {
            if (DAT_00661a04 < 3) {
                ret = 0;
                DAT_00661a0c = P2CAR;
                carspec_copy_table(TMP_TABLE, TABLE_P2);
                DAT_00661a08 = DAT_00661a04;
                break;
            }
            if (DAT_00661a04 != 3) {
                ret = 1;
                break;
            }
        }
        ret = 0;
        DAT_00661a0c = P1CAR;
        carspec_copy_table(TMP_TABLE, TABLE_P1);
        DAT_00661a08 = DAT_00661a04;
        break;
    case 1:
        ret = 0;
        DAT_00661a0c = P1CAR;
        carspec_copy_table(TMP_TABLE, TABLE_P1);
        DAT_00661a04 = 1;
        break;
    case 2:
        ret = 0;
        DAT_00661a0c = P2CAR;
        carspec_copy_table(TMP_TABLE, TABLE_P2);
        DAT_00661a04 = 2;
        break;
    case 3:
        ret = 0;
        DAT_00661a0c = P1CAR;
        carspec_copy_table(TMP_TABLE, TABLE_P1);
        DAT_00661a04 = 3;
        break;
    case 4:
        ret = 0;
    }
    if (ret == 0) {
        cartune_load_from_car(*DAT_00661a0c);
        if (g_fe_alt_render_mode != 0)
            fe_text_set_params23(0.6f);
        switch (DAT_00661a08) {
        case 1:
        case 2:
        case 3:
            cartune_setup_buttons(screen, DAT_00661a08);
            return 0;
        case 4:
            break;
        default:
            ret = 1;
        }
    }
    return ret;
}

/* init of the tuning screen: enter, DEFAULT button callback, sliders */
/* 0x444190 */
int cartune_init_screen(MenuScreen *screen)
{
    MenuEntry *e;
    int ret;

    ret = cartune_enter_screen(screen);
    if (ret == 0) {
        e = ui_find_entry_by_name(screen, "CEB_DEFAULT");
        if (e != NULL)
            SET_KEY_CB(e, cartune_default_button_cb);
        ret = cartune_init_sliders(screen);
    }
    return ret;
}

/* leave the tuning mode */
/* 0x4441f0 */
int cartune_reset_mode(void)
{
    DAT_00661a08 = 0;
    return 0;
}
