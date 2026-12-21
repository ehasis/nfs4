/* seg086: frontend car repair screen (fe_repair_*, fe_draw_cost_bar). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define FLAGS(e) (*(unsigned char *)((char *)(e) + 8))
#define CB(e) (*(void **)PSLOT(MenuEntry, e, 0x84))         /* button callback (pointer slot of a menu entry, R09b) */

/* the repair screen's entries, kept in int slots of the data block (pointer slots, ptr64/slots.tsv) */
#define E_ALL    (*(MenuEntry **)&DAT_0072b590)
#define E_BODY   (*(MenuEntry **)&DAT_0072b594)
#define E_ENGINE (*(MenuEntry **)&DAT_0072b598)
#define E_SUSP   (*(MenuEntry **)&DAT_0072b59c)
#define E_STEER  (*(MenuEntry **)&DAT_0072b5a0)
#define E_3DOBJ  (*(MenuEntry **)&DAT_0072b420)
/* the mesh of the REPAIR_3DOBJ entry (+0x5c) and its damage-state pointer (+0x114) */
#define OBJ_MRC(e)    (*(Mrc **)PSLOT(MenuEntry, e, 0x5c))
#define OBJ_DAMAGE(e) (*(void **)PSLOT(MenuEntry, e, 0x114))   /* 0x114: not yet a pointer slot of MenuEntry */

/* fabs(v) != 0 for a float variable (the original tests the bits with 0x7fffffff) */
#define NZ_F(v) ((*(unsigned int *)&(v) & 0x7fffffffu) != 0)

/* update the 5 stat bars (base level / level after damage) of the current car */
/* 0x49c440 */
void fe_repair_refresh_bars(void)
{
    CdbCar rec;
    CC_F32 float v;

    cdb_find_car(NULL, (int *)&g_cur_carid, 0, &rec);
    v = crupg_get_stat_level(g_cur_caridx, 1, rec.upgrade_level);
    barw_set_value2(*(void **)&DAT_005b83b4, v);
    v = crupg_get_stat_after_damage(g_cur_carid, 1);
    barw_set_value(*(void **)&DAT_005b83b4, v);
    v = crupg_get_stat_level(g_cur_caridx, 0, rec.upgrade_level);
    barw_set_value2(*(void **)&DAT_005b83d0, v);
    v = crupg_get_stat_after_damage(g_cur_carid, 0);
    barw_set_value(*(void **)&DAT_005b83d0, v);
    v = crupg_get_stat_level(g_cur_caridx, 2, rec.upgrade_level);
    barw_set_value2(*(void **)&DAT_005b83ec, v);
    v = crupg_get_stat_after_damage(g_cur_carid, 2);
    barw_set_value(*(void **)&DAT_005b83ec, v);
    v = crupg_get_stat_level(g_cur_caridx, 3, rec.upgrade_level);
    barw_set_value2(*(void **)&DAT_005b8408, v);
    v = crupg_get_stat_after_damage(g_cur_carid, 3);
    barw_set_value(*(void **)&DAT_005b8408, v);
    v = crupg_get_stat_level(g_cur_caridx, 4, rec.upgrade_level);
    barw_set_value2(*(void **)&DAT_005b8424, v);
    v = crupg_get_stat_after_damage(g_cur_carid, 4);
    barw_set_value(*(void **)&DAT_005b8424, v);
}

/* damage summary: out_a = dmg[8], out_b = dmg[9], averages of dmg[0..3] and dmg[4..7] times 0.25 */
/* 0x49c5f0 */
void fe_repair_summarize_damage(float *dmg, float *out_a, float *out_b, float *avg_lo, float *avg_hi)
{
    *out_a = dmg[8];
    *out_b = dmg[9];
    *avg_lo = (dmg[0] + dmg[1] + dmg[2] + dmg[3]) * DAT_00597854;
    *avg_hi = (dmg[4] + dmg[5] + dmg[6] + dmg[7]) * DAT_00597854;
}

/* repair costs: ceil(field_39c * factor * damage); factors 0.1 (body), 0.15 (engine), 0.05 (suspension, steering) */
/* 0x49c670 */
void fe_repair_calc_costs(int car, float *dmg, float *c1, float *c2, float *c3, float *c4)
{
    CC_F32 float base;
    float d_body, d_susp, d_steer, d_eng;
    int f;

    cardb_get_by_index(car);
    f = cardb_get_field_39c_0(car);
    base = (float)f;
    fe_repair_summarize_damage(dmg, &d_body, &d_eng, &d_susp, &d_steer);
    *c1 = ceil(base * DAT_0059785c * d_body);
    *c2 = ceil(base * DAT_00597864 * d_eng);
    *c3 = ceil(base * DAT_0059786c * d_susp);
    *c4 = ceil(base * DAT_0059786c * d_steer);
}

/* enable/disable (flag bit 0) the repair buttons depending on damage and money */
/* 0x49c730 */
void fe_repair_update_buttons(void)
{
    int n = 0;
    CC_F32 float sum;

    if (E_BODY != 0) {
        if (((DAT_0072b4d4 & 0x7fffffffu) != 0) && career_get_career_value(g_player_id) >= DAT_0072b570) {
            FLAGS(E_BODY) &= 0xfe;
            n++;
        } else {
            FLAGS(E_BODY) |= 1;
        }
    }
    if (E_ENGINE != 0) {
        if (((DAT_0072b4d8 & 0x7fffffffu) != 0) && career_get_career_value(g_player_id) >= DAT_0072b574) {
            FLAGS(E_ENGINE) &= 0xfe;
            n++;
        } else {
            FLAGS(E_ENGINE) |= 1;
        }
    }
    if (E_STEER != 0) {
        if ((((DAT_0072b4c4 & 0x7fffffffu) != 0) || ((DAT_0072b4c8 & 0x7fffffffu) != 0) || ((DAT_0072b4cc & 0x7fffffffu) != 0) || ((DAT_0072b4d0 & 0x7fffffffu) != 0))
            && career_get_career_value(g_player_id) >= DAT_0072b57c) {
            FLAGS(E_STEER) &= 0xfe;
            n++;
        } else {
            FLAGS(E_STEER) |= 1;
        }
    }
    if (E_SUSP != 0) {
        if ((((DAT_0072b4b4 & 0x7fffffffu) != 0) || ((DAT_0072b4b8 & 0x7fffffffu) != 0) || ((DAT_0072b4bc & 0x7fffffffu) != 0) || ((DAT_0072b4c0 & 0x7fffffffu) != 0))
            && career_get_career_value(g_player_id) >= DAT_0072b578) {
            FLAGS(E_SUSP) &= 0xfe;
            n++;
        } else {
            FLAGS(E_SUSP) |= 1;
        }
    }
    if (E_ALL != 0) {
        if (n != 0) {
            sum = DAT_0072b570 + DAT_0072b574 + DAT_0072b578 + DAT_0072b57c;
            if (career_get_career_value(g_player_id) >= sum) {
                FLAGS(E_ALL) &= 0xfe;
                return;
            }
        }
        FLAGS(E_ALL) |= 1;
    }
}

/* REPAIR_BODY button: clears body damage, charges the cost */
/* 0x49c900 */
int fe_repair_body_callback(MenuEntry *widget)
{
    (void)widget;
    int *data;

    if (((DAT_0072b4d4 & 0x7fffffffu) != 0)) {
        if (career_get_career_value(g_player_id) >= DAT_0072b570) {
            if (DAT_0072b44c != 0 && DAT_0072b448 != NULL) {
                DAT_0072b580 = 1;
                g_fe_repair_car_rec.damage_part[8] = 0.0f;
                memclear(g_fe_repair_car_rec.damage_state, 0x10);
                memclear(g_fe_repair_car_rec.damage_state + 4, 0x40);
                data = mrc_scale_damage_state(DAT_0072b448, 0.0f);
                if (data != NULL) {
                    cdb_save_car_damage_file(&g_fe_repair_car_rec, data, DAT_0072b44c);
                    mem_free(data);
                }
            } else {
                memclear(g_fe_repair_car_rec.damage_state, 0x10);
                memclear(g_fe_repair_car_rec.damage_state + 4, 0x40);
                cdb_put_car(&g_fe_repair_car_rec);
            }
            g_fe_repair_car_rec.repair_cost_total = DAT_0072b570 + g_fe_repair_car_rec.repair_cost_total;
            cdb_put_car(&g_fe_repair_car_rec);
            career_adjust_career_value(g_player_id, -DAT_0072b570);
            evpanel_invalidate_cache();
            fe_repair_refresh_bars();
        }
    }
    fe_repair_calc_costs(g_cur_caridx, g_fe_repair_car_rec.damage_part, &DAT_0072b570, &DAT_0072b574,
                         &DAT_0072b578, &DAT_0072b57c);
    fe_repair_update_buttons();
    return 2;
}

/* REPAIR_ENGINE button (money check is strictly greater, as in the original) */
/* 0x49ca60 */
int fe_repair_engine_callback(MenuEntry *widget)
{
    (void)widget;
    if (((DAT_0072b4d8 & 0x7fffffffu) != 0)) {
        if (career_get_career_value(g_player_id) > DAT_0072b574) {
            g_fe_repair_car_rec.damage_part[9] = 0.0f;
            g_fe_repair_car_rec.repair_cost_total = DAT_0072b574 + g_fe_repair_car_rec.repair_cost_total;
            DAT_0072b584 = 1;
            cdb_put_car(&g_fe_repair_car_rec);
            career_adjust_career_value(g_player_id, -DAT_0072b574);
            evpanel_invalidate_cache();
            fe_repair_refresh_bars();
        }
    }
    fe_repair_calc_costs(g_cur_caridx, g_fe_repair_car_rec.damage_part, &DAT_0072b570, &DAT_0072b574,
                         &DAT_0072b578, &DAT_0072b57c);
    fe_repair_update_buttons();
    return 2;
}

/* REPAIR_SUSPENSION button: clears damage_part[0..3] */
/* 0x49cb30 */
int fe_repair_suspension_callback(MenuEntry *widget)
{
    (void)widget;
    if (career_get_career_value(g_player_id) >= DAT_0072b578
        && (((DAT_0072b4b4 & 0x7fffffffu) != 0) || ((DAT_0072b4b8 & 0x7fffffffu) != 0) || ((DAT_0072b4bc & 0x7fffffffu) != 0) || ((DAT_0072b4c0 & 0x7fffffffu) != 0))) {
        memclear(g_fe_repair_car_rec.damage_part, 0x10);
        g_fe_repair_car_rec.repair_cost_total = DAT_0072b578 + g_fe_repair_car_rec.repair_cost_total;
        cdb_put_car(&g_fe_repair_car_rec);
        DAT_0072b588 = 1;
        career_adjust_career_value(g_player_id, -DAT_0072b578);
        evpanel_invalidate_cache();
        fe_repair_refresh_bars();
    }
    fe_repair_calc_costs(g_cur_caridx, g_fe_repair_car_rec.damage_part, &DAT_0072b570, &DAT_0072b574,
                         &DAT_0072b578, &DAT_0072b57c);
    fe_repair_update_buttons();
    return 2;
}

/* REPAIR_STEERING button: clears damage_part[4..7] (money check strictly greater) */
/* 0x49cc30 */
int fe_repair_steering_callback(MenuEntry *widget)
{
    (void)widget;
    if (career_get_career_value(g_player_id) > DAT_0072b57c
        && (((DAT_0072b4c4 & 0x7fffffffu) != 0) || ((DAT_0072b4c8 & 0x7fffffffu) != 0) || ((DAT_0072b4cc & 0x7fffffffu) != 0) || ((DAT_0072b4d0 & 0x7fffffffu) != 0))) {
        memclear(&g_fe_repair_car_rec.damage_part[4], 0x10);
        g_fe_repair_car_rec.repair_cost_total = DAT_0072b57c + g_fe_repair_car_rec.repair_cost_total;
        cdb_put_car(&g_fe_repair_car_rec);
        DAT_0072b58c = 1;
        career_adjust_career_value(g_player_id, -DAT_0072b57c);
        evpanel_invalidate_cache();
        fe_repair_refresh_bars();
    }
    fe_repair_calc_costs(g_cur_caridx, g_fe_repair_car_rec.damage_part, &DAT_0072b570, &DAT_0072b574,
                         &DAT_0072b578, &DAT_0072b57c);
    fe_repair_update_buttons();
    return 2;
}

/* REPAIR_ALL button: runs the four handlers */
/* 0x49cd30 */
int fe_repair_all_callback(MenuEntry *widget)
{
    fe_repair_body_callback(widget);
    fe_repair_engine_callback(widget);
    fe_repair_suspension_callback(widget);
    fe_repair_steering_callback(widget);
    return 2;
}

/* load the car record (player 0 = 0x7c4b30, else 0x7c4b84) with its damage file and compute costs */
/* 0x49cd70 */
void fe_repair_init_state(int player)
{
    char *pl;
    int *idp;
    int unused;

    if (player != 0)
        pl = &g_name2;
    else
        pl = &g_gamename;
    memclear(NFS4_BLK(DAT_0072b448), 0x148); DATA_CLEARED(NFS4_BLK(DAT_0072b448), 0x148);   /* block bytes with pointers */
    idp = (int *)cardb_get_id_ptr(*(int *)(pl + 0x10));
    unused = *idp;
    cdb_load_car_damage_file(*(int *)(pl + 0x50), g_cur_carid, &g_fe_repair_car_rec,
                             (void **)&DAT_0072b448, &DAT_0072b44c);
    memcpy(&DAT_0072b4f8, g_fe_repair_car_rec.damage_state, 0x14 * 4);
    memcpy(((char *)&DAT_0072b548), g_fe_repair_car_rec.damage_part, 10 * 4);
    fe_repair_calc_costs(g_cur_caridx, g_fe_repair_car_rec.damage_part, &DAT_0072b570, &DAT_0072b574,
                         &DAT_0072b578, &DAT_0072b57c);
}

/* restore the base geometry of the REPAIR_3DOBJ mesh and apply the damage state scaled by `scale` */
/* 0x49ce30 */
void fe_repair_set_3d_object(float scale)
{
    Mrc *mrc;

    if (E_3DOBJ != 0 && OBJ_MRC(E_3DOBJ) != NULL && DAT_0072b448 != NULL) {
        mrc = OBJ_MRC(E_3DOBJ);
        mrc_restore_base_geometry(mrc);
        mrc_apply_damage_state(OBJ_MRC(E_3DOBJ), DAT_0072b448, scale);
    }
}

/* one cost bar (slot 3..6): frame image, filled part (frac), price text with its box */
/* 0x49ce80 */
void fe_draw_cost_bar(int slot, float frac, float cost, float budget)
{
    char text[0x100];
    unsigned int col_text, col_gold, col_lite, col_dark, col_a, col_b, col_btn;
    int x, y, alpha, grey, slot_alpha, img, bar_w, tw;
    short w, h;

    col_text = 0xffffffff;
    x = (&g_anchor_x)[slot] + 8;
    y = (&g_anchor_y)[slot] + 0x12;
    alpha = 0xff;
    grey = 0;
    if (menu_is_editing_text() != 0 || fewid_trans_is_idle() == 0)
        grey = 1;
    if (!NZ_F(cost))
        grey = 1;
    if (cost > budget)
        grey = 1;
    if (grey != 0)
        alpha = 0x66;
    slot_alpha = fewid_calc_slot_alpha(y);
    if (slot_alpha != 0xff && slot_alpha < alpha)
        alpha = slot_alpha;
    col_text = (col_text & 0xffffff) | (alpha << 24);
    col_a = 0xffff0000;
    col_b = 0xffff8000;
    col_gold = 0xff064fc6;
    col_dark = 0xff043b97;
    col_lite = 0x59ffffff;
    if (grey != 0) {
        col_a = (col_a & 0xffffff) | (alpha << 24);
        col_b = (col_b & 0xffffff) | (alpha << 24);
        col_gold = (col_gold & 0xffffff) | (alpha << 24);
        col_dark = (col_dark & 0xffffff) | (alpha << 24);
        col_lite = (alpha << 24) | 0xffffff;
    }
    img = (short)thrashed_find_or_load_image(&DAT_00597874);
    thrashed_get_image_size(img, &w, &h);
    if (cc_fistp((double)w * frac) < 0)
        bar_w = 0;
    else if (cc_fistp((double)w * frac) > w)
        bar_w = w;
    else
        bar_w = cc_fistp((double)w * frac);
    thrashed_draw_image_tinted(img, x, y, (alpha << 24) + 0xffffff);
    if (NZ_F(frac)) {
        thrashed_fill_rect_gradient_xy(x + 3, y, x + 3 + bar_w, y + 4, col_b, col_a, col_a, col_b);
        thrashed_fill_rect_gradient_xy(x + 3, y + 1, x + 3 + bar_w, y + 2, col_lite, col_lite, col_lite, col_lite);
        img = (short)thrashed_find_or_load_image(&DAT_00597879);
        thrashed_draw_image_tinted(img, x, y, (alpha << 24) + 0xffffff);
        img = (short)thrashed_find_or_load_image(&DAT_0059787e);
        thrashed_draw_image_tinted(img, x + 3 + bar_w, y, (alpha << 24) + 0xffffff);
    }
    fe_format_currency(text, cost);
    tw = (short)fe_text_width(text, 0);
    if (grey == 0)
        thrashed_fill_rect_gradient_xy(x + 0x84, (&g_anchor_y)[slot], x + 0x8c + tw, (&g_anchor_y)[slot] + 0x10,
                                       col_dark, col_dark, col_dark, col_dark);
    thrashed_fill_rect_gradient_xy(x + 0x84, (&g_anchor_y)[slot], x + 0x8c + tw, (&g_anchor_y)[slot] + 0xf,
                                   col_gold, col_gold, col_gold, col_gold);
    col_btn = 0xffffffff;
    if (grey != 0)
        col_btn = (col_btn & 0xffffff) | (alpha << 24);
    img = (short)thrashed_find_or_load_image(&DAT_00597883);
    thrashed_draw_image_tinted(img, x + 0x8c + tw, (&g_anchor_y)[slot], col_btn);
    fe_draw_text_aligned((unsigned char *)text, x + 0x8c + tw / 2, (&g_anchor_y)[slot], 0, 2, col_text);
}

/* draw callback of REPAIR_BARS: four cost bars and the total text */
/* 0x49d260 */
unsigned int fe_repair_draw_cost_bars(void)
{
    char total[0x40];
    CC_F32 float budget;
    float d_body, d_eng, d_susp, d_steer;
    char *label;

    fe_text_set_param1(0.3f);
    budget = career_get_career_value(g_player_id);
    fe_repair_summarize_damage(g_fe_repair_car_rec.damage_part, &d_body, &d_eng, &d_susp, &d_steer);
    fe_format_currency(total, DAT_0072b570 + DAT_0072b574 + DAT_0072b578 + DAT_0072b57c);
    label = text_get(0x4b);
    sprintf((&DAT_0072b428), "%s: %s", label, total);
    fe_draw_cost_bar(3, d_body, DAT_0072b570, budget);
    fe_draw_cost_bar(4, d_eng, DAT_0072b574, budget);
    fe_draw_cost_bar(5, d_susp, DAT_0072b578, budget);
    fe_draw_cost_bar(6, d_steer, DAT_0072b57c, budget);
    fe_text_set_param1(0.0f);
    return 0;
}

/* find the repair screen's objects by name and install the callbacks */
/* 0x49d3a0 */
void fe_repair_bind_screen(MenuScreen *screen)
{
    MenuEntry *e;

    E_3DOBJ = 0;
    E_ALL = ui_find_entry_by_name(screen, &DAT_0059788f);
    if (E_ALL != 0)
        CB(E_ALL) = (void *)fe_repair_all_callback;
    E_BODY = ui_find_entry_by_name(screen, &DAT_0059789a);
    CB(E_BODY) = (void *)fe_repair_body_callback;
    E_ENGINE = ui_find_entry_by_name(screen, &DAT_005978a6);
    CB(E_ENGINE) = (void *)fe_repair_engine_callback;
    E_SUSP = ui_find_entry_by_name(screen, &DAT_005978b4);
    CB(E_SUSP) = (void *)fe_repair_suspension_callback;
    E_STEER = ui_find_entry_by_name(screen, &DAT_005978c6);
    CB(E_STEER) = (void *)fe_repair_steering_callback;
    e = ui_find_entry_by_name(screen, &DAT_005978d6);
    E_3DOBJ = e;
    carshow_init(e, 0);
    if (OBJ_MRC(e) != 0) {
        fe_repair_set_3d_object(1.0f);
        OBJ_DAMAGE(e) = &DAT_0072b4f8;
    }
    e = ui_find_entry_by_name(screen, &DAT_005978e3);
    PFIELD(MenuEntryHeader, &e->hdr, cb_draw) = (void (*)(void))fe_repair_draw_cost_bars;
    FLAGS(e) |= 1;
    fe_repair_update_buttons();
}

/* screen entry callback: store the constant object-data pointer at entry+0x2c */
/* 0x49d4b0 */
unsigned int fe_repair_set_object_data(MenuScreen *screen)
{
    screen->uibind_table = &DAT_005b8328;   /* relocated pointer */
    return 0;
}

/* rebuild the screen state for player 0 and swap the visibility of two entries by DAT_008287c0 bit 0 */
/* 0x49d4d0 */
unsigned int fe_repair_screen_reinit(MenuScreen *screen)
{
    MenuEntry *a, *b;

    fe_repair_init_state(0);
    fe_repair_bind_screen(screen);
    fe_repair_refresh_bars();
    a = *(MenuEntry **)&DAT_005b8360;    /* entries bound by the uibind table (pointer slots) */
    FLAGS(a) &= 0x7f;
    b = *(MenuEntry **)&DAT_005b837c;
    FLAGS(b) |= 0x80;
    if (g_render_flags & 1) {
        FLAGS(a) |= 0x80;
        FLAGS(b) &= 0x7f;
    }
    return 0;
}

/* screen init for player 1 */
/* 0x49d520 */
int fe_repair_screen_init(MenuScreen *screen)
{
    fe_repair_init_state(1);
    fe_repair_bind_screen(screen);
    return 0;
}

/* reset animation counters and free the damaged geometry copy */
/* 0x49d550 */
int fe_repair_free_3d_state(MenuScreen *screen)
{
    (void)screen;
    DAT_0072b584 = 0;
    DAT_0072b580 = 0;
    if (DAT_0072b448 != NULL) {
        mem_free(DAT_0072b448);
        DAT_0072b448 = NULL;
    }
    return 0;
}

/* per-frame: fade the damage values of repaired parts (counter 1..99), finish the 3d mesh restore */
/* 0x49d5a0 */
int fe_repair_update_animations(MenuScreen *screen)
{
    (void)screen;
    CC_F32 float f;

    career_format_career_title();
    if (DAT_0072b58c != 0) {
        DAT_0072b58c = DAT_0072b58c + 1;
        f = 1.0 - (double)DAT_0072b58c * DAT_005978f0;
        DAT_0072b558 = math_fpass(f) * DAT_0072b558;
        DAT_0072b55c = math_fpass(f) * DAT_0072b55c;
        DAT_0072b560 = math_fpass(f) * DAT_0072b560;
        DAT_0072b564 = math_fpass(f) * DAT_0072b564;
        if (DAT_0072b58c >= 100) {
            DAT_0072b558 = 0.0f;
            DAT_0072b55c = 0.0f;
            DAT_0072b560 = 0.0f;
            DAT_0072b564 = 0.0f;
            DAT_0072b58c = 0;
        }
    }
    if (DAT_0072b588 != 0) {
        DAT_0072b588 = DAT_0072b588 + 1;
        f = 1.0 - (double)DAT_0072b588 * DAT_005978f0;
        DAT_0072b548 = math_fpass(f) * DAT_0072b548;
        DAT_0072b54c = math_fpass(f) * DAT_0072b54c;
        DAT_0072b550 = math_fpass(f) * DAT_0072b550;
        DAT_0072b554 = math_fpass(f) * DAT_0072b554;
        if (DAT_0072b588 >= 100) {
            DAT_0072b548 = 0.0f;
            DAT_0072b54c = 0.0f;
            DAT_0072b550 = 0.0f;
            DAT_0072b554 = 0.0f;
            DAT_0072b588 = 0;
        }
    }
    if (DAT_0072b584 != 0) {
        DAT_0072b584 = DAT_0072b584 + 1;
        f = 1.0 - (double)DAT_0072b584 * DAT_005978f0;
        DAT_0072b56c = math_fpass(f) * DAT_0072b56c;
        if (DAT_0072b584 >= 100) {
            DAT_0072b56c = 0.0f;
            DAT_0072b584 = 0;
        }
    }
    if (DAT_0072b580 != 0) {
        DAT_0072b580 = DAT_0072b580 + 1;
        f = 1.0 - (double)DAT_0072b580 * DAT_005978f0;
        fe_repair_set_3d_object(f);
        DAT_0072b568 = math_fpass(f) * DAT_0072b568;
        if (DAT_0072b580 >= 100) {
            DAT_0072b580 = 0;
            memclear(&DAT_0072b4f8, 0x10);
            memclear(&DAT_0072b508, 0x40);
            DAT_0072b568 = 0.0f;
            if (DAT_0072b448 != NULL) {
                mem_free(DAT_0072b448);
                DAT_0072b448 = NULL;
                DAT_0072b44c = 0;
                mrc_restore_base_geometry(OBJ_MRC(E_3DOBJ));
            }
        }
    }
    return 0;
}
