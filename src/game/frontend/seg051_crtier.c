/* seg051: career tier screen (crtier_*): event/prize lists, enter/abandon confirmations, speech queue. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* ---- widget access: widgets are raw structs, flags at +8 (bit0 disabled, bit 0x80 hidden) ---- */
#define WB(w, o)    (*(unsigned char *)((char *)(w) + (o)))
#define WI(w, o)    (*(int *)((char *)(w) + (o)))
#define WS(w, o)    (*(short *)((char *)(w) + (o)))
#define WP(w, o)    (*(void **)PSLOT(MenuEntry, w, o))
#define WF(w)       WB(w, 8)

/* ---- globals of the career screens ---- */

/* widget slots of the uibind table g_widget_tab (DAT_005b2190, 0x1c per entry, widget at +0; int words in
   datasyms.tsv) and the screen widget of the state machine (DAT_00682108): pointer slots read as MenuEntry * */
#define TW(v)       (*(MenuEntry **)PSLOT_DATA(NFS4_BLK(v)))   /* a word of the data block: its mirror (R09b) */
#define TW_AT(i)    (((MenuEntry **)&DAT_005b2190)[(i) * 7])
#define G_SCREEN    TW(DAT_00682108)

#define SEL_CIRCUIT()   WS(TW(g_tier_screen), 0x76)

/* label lists / strings written for the widgets */

/* hide the 4 circuit buttons "A%02d", unhide the one of the circuit reached */
/* 0x462500 */
void crtier_update_circuit_buttons(void)
{
    CdbTierDef td;
    CdbCircDef cd;
    char name[12];
    int sel, i, reached;
    MenuEntry *e;

    sel = SEL_CIRCUIT();
    cdb_find_tierdef(&g_tier_id, 0, &td);
    cdb_find_circdef(td.circdef_ids + sel, 0, &cd);
    reached = cdb_get_trophy_clamped_value(g_player_id, g_tier_id, sel);
    for (i = 0; i < 4; i++) {
        sprintf(name, "A%02d", i);
        e = ui_find_entry_by_name(menu_get_current_screen(), name);
        WF(e) |= 0x80;
    }
    if (reached != -1) {
        sprintf(name, "A%02d", reached);
        e = ui_find_entry_by_name(menu_get_current_screen(), name);
        WB(e, 0xb) &= 0xf7;
        if (reached == 3)
            WB(e, 0xb) |= 8;
        WF(e) &= 0x7f;
    }
}

/* widget text = name of the tier */
/* 0x462600 */
int crtier_set_tier_name_text(void *widget)
{
    WP(widget, 0x58) = text_get(g_tier_id + 0x9b1);
    return 0;
}

/* rebuild everything shown for the circuit selected on the tier screen */
/* 0x462630 */
int crtier_refresh_tier_screen(void *arg)
{
    CdbTierDef td;
    CdbCircDef cd;
    CdbTier tier;
    int sel, i, found, slot;
    char *t;

    (void)arg;
    sel = SEL_CIRCUIT();
    cdb_find_tierdef(&g_tier_id, 0, &td);
    cdb_find_circdef(td.circdef_ids + sel, 0, &cd);
    crtier_update_circuit_buttons();
    crtier_fill_event_list(arg);
    crtier_fill_prize_lists(0);
    sprintf((char *)&DAT_00681fe8, "%s:", text_get(0x40e));
    t = cdb_get_mam_class_text(&cd);
    sprintf((char *)&DAT_00681f68, "%s: %s", text_get(0x209), t);
    sprintf((char *)&DAT_00682068, "%s: %d", text_get(0x200), cd.num_racers);
    sprintf((char *)&DAT_006820b8, "%s: %d", text_get(0x20d), cd.unk_14);
    g_lap_count = cd.unk_14;
    g_opt_ce8 = (short)raceres_map_value_a(cd.unk_14);
    g_opt_d00 = cd.num_racers;
    WF(TW(DAT_005b2238)) |= 1;
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    if (found != 0 && tier.current_circuit != -1) {
        slot = cdb_find_free_tier_slot(&tier);
        if (slot > 0)
            WF(TW(DAT_005b2238)) &= 0xfe;
    }
    for (i = 1; i < 3; i++)
        WF(TW_AT(i + 0xe)) |= 0x80;
    i = cdb_get_record_kind(&cd);
    WF(TW_AT(i + 0xe)) &= 0x7f;
    evpanel_invalidate_cache();
    return 0;
}

/* screen callback slot filler */
/* 0x462810 */
int crtier_stub_return0(void)
{
    return 0;
}

/* enable "continue" (bit0) on the widget when the current tier has a circuit in progress */
/* 0x462830 */
int crtier_update_continue_flag(void *widget)
{
    CdbTier tier;
    int found;

    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    WF(widget) &= 0xfe;
    if (found == 0 || tier.current_circuit == -1)
        return 0;
    WF(widget) |= 1;
    return 1;
}

/* 0x462890 */
int crtier_sync_selection_and_refresh(void *arg)
{
    CdbTier tier;

    if (crtier_update_continue_flag(arg) != 0) {
        cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
        WS(TW(g_tier_screen), 0x76) = (short)tier.current_circuit;
        DAT_0068ab04 = tier.current_circuit;
    }
    crtier_refresh_tier_screen(arg);
    return 0;
}

/* if a circuit is in progress, enable the widget and select the event saved in the tier record */
/* 0x462900 */
int crtier_select_current_event(void *widget)
{
    CdbTier tier;
    int found;

    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    WF(widget) &= 0xfe;
    if (found != 0 && tier.current_circuit != -1) {
        WF(widget) |= 1;
        career_select_event_by_id(*(int *)((char *)&tier + 0x1ae4));
    }
    return 0;
}

/* fill the prize list (rows 1..8 from the circdef) and the entry-fee list */
/* 0x462970 */
int crtier_fill_prize_lists(int arg)
{
    CdbTierDef td;
    CdbCircDef cd;
    CdbTier tier;
    CC_F32 float total = 0.0f;
    MenuEntry *list_prize, *list_fee;
    int sel, i, row, car_code, kind;
    float *prizes = (float *)((char *)&cd + 0x20);
    char *s;

    (void)arg;
    list_prize = TW(DAT_005b22c4);
    list_fee = TW(DAT_005b228c);
    sel = SEL_CIRCUIT();
    cdb_find_tierdef(&g_tier_id, 0, &td);
    cdb_find_circdef(td.circdef_ids + sel, 0, &cd);
    cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    grid_clear_rows(list_prize);
    grid_clear_rows(list_fee);
    if (cdb_get_record_kind(&cd) != 2) {
        grid_add_row(list_fee, &row, 0);
        grid_set_cell_text_id(list_fee, 0, 0, 0x1fe);
        grid_add_row(list_fee, &row, 0);
        grid_set_cell_text_id(list_fee, 1, 0, 0xee);
        grid_set_cell_currency(list_fee, 0, 1, *(float *)((char *)&cd + 8));
    }
    s = cdb_get_kind_text(&cd);
    WP(TW(DAT_005b236c), 0x58) = s;
    car_code = cdb_map_scaled_value_to_code(&cd);
    WP(TW(DAT_005b22a8), 0x58) = (&DAT_00593c4e);
    WF(TW(DAT_005b22fc)) |= 0x80;
    WF(TW(DAT_005b22e0)) |= 0x80;
    if (cdb_get_record_kind(&cd) == 2) {
        WF(TW(DAT_005b22e0)) &= 0x7f;
        WF(TW(DAT_005b22fc)) &= 0x7f;
    } else {
        for (i = 0; i < 8 && prizes[i] != 0.0f; i++) {
            grid_add_row(list_prize, &row, 0);
            if (i == 0 && car_code != 0) {
                kind = cardb_id_ptr_to_index(&car_code);
                s = cardb_get_display_name(kind);
                WP(TW(DAT_005b22a8), 0x58) = s;
            } else {
                grid_set_cell_text_id_offset_alt(list_prize, row, 0, i);
                grid_set_cell_currency(list_prize, row, 1, prizes[i]);
                total = total + prizes[i];
            }
        }
    }
    if (cdb_get_record_kind(&cd) != 2)
        grid_set_cell_currency(list_fee, 1, 1, total);
    return 0;
}

/* fill the event list of the selected circuit and remember the data of the event to run next */
/* 0x462ba0 */
int crtier_fill_event_list(void *arg)
{
    CdbTierDef td;
    CdbCircDef cd;
    CdbTier tier;
    MenuEntry *list;
    int sel, i, row, next, found;
    char *t;

    (void)arg;
    list = TW(DAT_005b2270);
    sel = SEL_CIRCUIT();
    grid_clear_rows(list);
    cdb_find_tierdef(&g_tier_id, 0, &td);
    cdb_find_circdef(td.circdef_ids + sel, 0, &cd);
    career_format_player_desc_suffix((char *)&DAT_00681ee8, &cd);
    next = 0;
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    if (found != 0) {
        next = cdb_find_free_tier_slot(&tier);
        if (next == -1)
            next = 0;
    }
    for (i = 0; i < cd.event_count; i++) {
        grid_add_row(list, &row, 0);
        grid_set_cell_text_printf(list, row, 0, "%d.", i + 1);
        t = gamedata_get_track_text(cd.events[i].track_id);
        grid_set_cell_text_printf(list, row, 1, "%s", t);
        if (next == i) {
            g_track = cd.events[i].track_id;
            g_mirror = cd.events[i].unk_0c;
            g_opt_dir = cd.events[i].unk_04;
            g_opt_mir = cd.events[i].unk_08;
            g_reverse_dir = cd.events[i].unk_10;
            t = gamedata_get_track_text(cd.events[i].track_id);
            WP(TW(DAT_005b221c), 0x58) = t;
        }
    }
    grid_set_selection(list, next, 0);
    return 0;
}

/* abandon confirmation callback: "yes" wipes the circuit progress of the tier record */
/* 0x462da0 */
int crtier_on_abandon_confirm(int event, unsigned char *handled)
{
    CdbTier tier;
    CdbTrophy trophy;
    int button;

    *handled = 0;
    if (event != 3) {
        if (event != 1)
            return 0;
        button = ui_get_selected_button();
        if (button == 0) {
            cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
            cdb_purge_tier_entities(&tier);
            memset(tier.cells + tier.current_circuit * 0x80, -1, 0x200);
            tier.current_circuit = -1;
            cdb_put_tier(&tier);
            if (cdb_find_trophy(&g_player_id, &g_tier_id, 0, &trophy) != 0 && cdb_tier_slots_all_set(&trophy) != 0)
                cdb_delete_tier(g_player_id, g_tier_id);
            *handled = 1;
            return 3;
        }
        if (button != 1)
            return 2;
    }
    *handled = 1;
    return 2;
}

/* 0x462eb0 */
int crtier_show_abandon_confirm(void)
{
    DAT_00681de0 = text_get(0x17d);
    DAT_00681de4 = text_get(0x17c);
    DAT_00681de8 = text_get(0x2fb);
    DAT_00681dec = text_get(0x2fc);
    ui_show_menu(2, &DAT_00681de0, 2, &DAT_00681de8, 0, 0, 0, crtier_on_abandon_confirm);
    return 0;
}

/* enter-tier confirmation callback: "yes" creates the tier/trophy records, pays the fee */
/* 0x462f30 */
int crtier_on_enter_tier_confirm(int event, unsigned char *handled)
{
    CdbTier tier;
    CdbTrophy trophy;
    CdbTierDef td;
    CdbPlayer player;
    CdbCircDef cd;
    int button, found, sel, tier_id, i, j, unlocked;

    *handled = 0;
    if (event == 3) {
        *handled = 1;
        return 2;
    }
    if (event != 1)
        return 0;
    button = ui_get_selected_button();
    if (button < 0 || button > 1)
        return 0;
    *handled = 1;
    if (button == 1)
        return 2;
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    sel = SEL_CIRCUIT();
    tier_id = g_tier_id;
    cdb_find_tierdef(&tier_id, 0, &td);
    cdb_find_circdef(td.circdef_ids + sel, 0, &cd);
    cdb_find_player_by_id(g_player_id, &player);
    if (found == 0)
        memset(&tier, 0xff, 0x22b0);
    tier.player_id = g_player_id;
    tier.tierdef_id = tier_id;
    tier.current_circuit = sel;
    memcpy((char *)&tier + 0xa0c, ((int *)&g_backup_hdr), 0x629 * 4);
    *(int *)((char *)&tier + 0x1ae4) = (&g_garage_carids)[g_cur_garage_sel];
    found = cdb_find_trophy(&g_player_id, &g_tier_id, 0, &trophy);
    if (found == 0)
        cdb_init_trophy_record_fwd(&trophy.player_id, g_player_id, g_tier_id);
    trophy.unk_38 = -1;
    if (tier.cells[tier.current_circuit * 0x80] != -1)
        cdb_rank_tier_score(&tier, tier.current_circuit, 0, &trophy.unk_38);
    trophy.unk_30 = (cdb_get_trophy_best(g_player_id, g_tier_id) != -1);
    trophy.unk_34 = sel;
    cdb_put_trophy(&trophy);
    for (i = 0; i < 8; i++)
        for (j = 0; j < 16; j++)
            tier.cells[tier.current_circuit * 0x80 + i * 0x10 + j] = -1;
    cdb_put_tier(&tier);
    career_adjust_career_value(player.player_id, -*(float *)((char *)&cd + 8));
    crtier_sync_selection_and_refresh(TW(g_tier_screen));
    crtier_select_current_event(TW(DAT_005b2254));
    unlocked = 0;
    for (i = 0; i < cd.event_count; i++) {
        if (cd.events[i].track_id > 9 &&
            ((1 << (cd.events[i].track_id & 0x1f)) &g_s_mask_4810) == 0) {
            g_s_mask_4810 |= 1 << (cd.events[i].track_id & 0x1f);
            unlocked = 1;
        }
    }
    if (unlocked) {
        *handled = 0;
        DAT_00681df0 = text_get(0xfa);
        ui_show_message(1, &DAT_00681df0, 0x180, 1, 0);
    }
    return 6;
}

/* ask for confirmation before entering the selected circuit (or explain why it can't be done) */
/* 0x463290 */
int crtier_show_enter_tier_prompt(int arg)
{
    CdbTier tier;
    CdbTierDef td;
    CdbCircDef cd;
    CdbPlayer player;
    char money[20];
    int found, sel, tier_id, count;
    char *t;

    (void)arg;
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    if (found != 0 && tier.current_circuit != -1)
        return 6;
    sel = SEL_CIRCUIT();
    tier_id = g_tier_id;
    cdb_find_tierdef(&tier_id, 0, &td);
    cdb_find_circdef(td.circdef_ids + sel, 0, &cd);
    cdb_find_player_by_id(g_player_id, &player);
    if (*(float *)((char *)&cd + 8) <= player.cash) {
        if (career_car_meets_requirement(g_cur_caridx, (int *)&cd) == 0) {
            DAT_00681df8 = text_get(0x1ab);
            ui_show_message(1, &DAT_00681df8, 0x180, 1, 0);
            return 0;
        }
        cdb_count_matching(1, &g_player_id, NULL, &count);
        if (count < 2 && cdb_get_record_kind(&cd) == 2) {
            DAT_00681df8 = text_get(0x1a6);
            ui_show_message(1, &DAT_00681df8, 0x180, 1, 0);
            return 0;
        }
        DAT_00681df8 = text_get(0x1af);
        DAT_00681dfc = text_get(sel + 0x1cb);
        DAT_00681e00 = cardb_get_string(g_cur_caridx, 2);
        fe_format_currency(money, *(float *)((char *)&cd + 8));
        t = text_get(0x1fe);
        sprintf((char *)&DAT_00681e10, "%s: %s", t, money);
        DAT_00681e04 = (char *)&DAT_00681e10;   /* the original stores EDX, still = &buffer after sprintf */
        DAT_00681e08 = text_get(0x32e);
        DAT_00681e0c = text_get(0x2fd);
        ui_show_menu(4, &DAT_00681df8, 2, &DAT_00681e08, 0, 0, 0, crtier_on_enter_tier_confirm);
    } else {
        DAT_00681df8 = text_get(0x1b0);
        ui_show_message(1, &DAT_00681df8, 0x180, 1, 0);
    }
    return 0;
}

/* screen+0x2c = widget table of this screen */
/* 0x463500 */
int crtier_bind_widget_table(MenuScreen *screen)
{
    screen->uibind_table = NFS4_BLK(DAT_005b2190);   /* the table lies in the data block, and the name reads the mirror: its block address (R09b T06) */
    return 0;
}

/* car view handler: event 9 reloads the car damage */
/* 0x463530 */
int crtier_carview_handler(void *widget, int event)
{
    if (event == 9 && WP(widget, 0x5c) != 0) {
        WP(widget, 0x114) = 0;
        carsel_load_car_damage(widget, 0);
    }
    return 1;
}

/* 0x463570 */
int crtier_init_screen(MenuScreen *screen)
{
    CdbTierDef td;
    CdbCircDef cd;
    MenuEntry *scr;
    MenuEntry *e;

    if (g_cdb_pending_flag != 0) {
        cdb_find_tierdef(&g_tier_id, 0, &td);
        cdb_find_circdef(td.circdef_ids + g_pend_circuit, 0, &cd);
        sound_play_stream_file((*(int *)((char *)&DAT_005b2484 + cdb_get_record_kind(&cd) * 4)));
    }
    scr = TW(DAT_005b2414);
    PFIELD(MenuEntryHeader, &scr->hdr, cb_tick) = (void (*)(void))crtier_screen_update_state_machine;
    PFIELD(MenuEntryHeader, &scr->hdr, cb_draw) = (void (*)(void))crtier_stub_return0_b;
    PFIELD(MenuEntryHeader, &scr->hdr, cb_key) = (void (*)(void))crtier_handle_input_state5;
    PFIELD(MenuEntryHeader, &scr->hdr, cb_layout) = (void (*)(void))crtier_set_overlay_rect;
    crtier_init_state_machine(scr);
    WF(TW(DAT_005b2270)) |= 1;
    WF(TW(DAT_005b228c)) |= 1;
    WF(TW(DAT_005b22c4)) |= 1;
    e = ui_find_entry_by_name(screen, "O00");
    WP(e, 0x10c) = (void *)crtier_carview_handler;
    carsel_load_car_damage(e, 0);
    return 0;
}

/* 0x463650 */
int crtier_stop_sound_free_banks(void)
{
    sound_stop_speech_sound();
    sound_free_banks();
    return 0;
}

/* toggle button: bit0 flipped (after the continue test), text 0x1c9/0x1ca */
/* 0x463680 */
int crtier_update_toggle_button_text(void)
{
    MenuEntry *w;
    int id;

    w = TW(DAT_005b2430);
    WF(w) &= 0xfe;
    crtier_update_continue_flag(w);
    WF(TW(DAT_005b2430)) ^= 1;
    id = (WF(TW(DAT_005b2430)) & 1) == 0 ? 0x1c9 : 0x1ca;
    WP(TW(DAT_005b244c), 0x5c) = text_get(id);
    return 0;
}

/* message callback: leave the screen (state 0) */
/* 0x4636e0 */
int crtier_msg_cb_exit_screen(int event, unsigned char *handled)
{
    if (event == 0)
        return 0;
    *handled = 1;
    WI(G_SCREEN, 0x58) = 0;
    return 3;
}

/* 0x463720 */
int crtier_msg_cb_set_state4(int event, unsigned char *handled)
{
    if (event != 0) {
        *handled = 1;
        WI(G_SCREEN, 0x58) = 4;
    }
    return 0;
}

/* 0x463750 */
int crtier_msg_cb_set_state5(int event, unsigned char *handled)
{
    if (event != 0) {
        *handled = 1;
        WI(G_SCREEN, 0x58) = 5;
        evpanel_begin_counter_anim();
    }
    return 0;
}

/* per-frame state machine of the tier screen (EAX/EDX/EBX are only spilled by the original) */
/* 0x4637a0 */
int crtier_screen_update_state_machine(int arg, int b, int c)
{
    CdbTierDef td;
    CdbCircDef cd;
    char money[128];
    MenuEntry *scr;
    int rank, prize, kind;

    (void)arg; (void)b; (void)c;     /* only spilled by the original; evpanel_tick_counter takes no register */
    evpanel_tick_counter();
    crtier_speech_queue_pump();
    scr = G_SCREEN;
    rank = g_cdb_pending_178;
    switch (WI(scr, 0x58)) {
    case 0:
        WF(scr) |= 8;
        break;
    case 1:
        if (g_cdb_pending_flag == 0) {
            WI(scr, 0x58) = 0;
            crtier_set_overlay_rect(scr);
        } else {
            *(&g_msg_text) = NULL;
            WF(scr) &= 0xf7;
            crtier_set_overlay_rect(scr);
            cdb_find_tierdef(&g_tier_id, 0, &td);
            cdb_find_circdef(td.circdef_ids + g_pend_circuit, 0, &cd);
            prize = (int)((float *)((char *)&cd + 0x20))[g_cdb_pending_178];
            if (prize < 0x14)
                prize = 0;
            evpanel_start_cash_counter(prize);
            WI(G_SCREEN, 0x58) = 2;
            kind = cdb_get_record_kind(&cd);
            if (kind == 0) {
                if (g_cdb_pending_178 < 3) {
                    *(&g_msg_text) = text_get(0xf4);
                    crtier_speech_queue_push(0x1a, 0);
                    crtier_speech_queue_push(0x12 - g_cdb_pending_178, 0);
                    if (g_cdb_pending_18c != -1) {
                        crtier_speech_queue_push(0x1f, 0);
                        career_select_event_by_id(g_cdb_pending_18c);
                    }
                } else {
                    crtier_speech_queue_push(0x40, g_cdb_pending_178 + 1);
                }
            } else if (kind == 1) {
                int qa, qb;
                if (g_cdb_pending_178 == 0) {
                    *(&g_msg_text) = text_get(0xf4);
                    crtier_speech_queue_push(0x41, 0);
                    qb = 0;
                    qa = g_cdb_pending_178 + 0x12;
                } else {
                    qb = 8;
                    qa = 0x40;
                }
                crtier_speech_queue_push(qa, qb);
            } else if (kind == 2) {
                int qa;
                if (g_cdb_pending_178 == 0) {
                    *(&g_msg_text) = text_get(0xf4);
                    qa = 0x41;
                } else {
                    qa = 0x48;
                }
                crtier_speech_queue_push(qa, 0);
            }
            if (*(&g_msg_text) != NULL)
                ui_show_message(1, &g_msg_text, 0x280, 1, crtier_msg_cb_set_state4);
        }
        break;
    case 2:
        if (crtier_speech_queue_done() != 0)
            WI(G_SCREEN, 0x58) = 4;
        break;
    case 4:
        ui_close();
        if (evpanel_get_cash_target() == 0) {
            WI(G_SCREEN, 0x58) = 6;
        } else {
            int cash = evpanel_get_cash_target();
            fe_format_currency(money, (float)cash);
            sprintf((&g_cash_buf), text_get(0x1a4), money);
            *(&g_msg_text) = (&g_cash_buf);
            ui_show_message(1, &g_msg_text, 0x280, 1, crtier_msg_cb_set_state5);
            WI(G_SCREEN, 0x58) = 3;
        }
        break;
    case 5:
        WI(TW(DAT_005b21ac), 0x6c) = 4;
        grid_set_cell_highlight(TW(DAT_005b22c4), rank, 0, 1);
        grid_set_cell_highlight(TW(DAT_005b22c4), g_cdb_pending_178, 1, 1);
        if (evpanel_counter_idle() != 0)
            WI(G_SCREEN, 0x58) = 6;
        break;
    case 6:
        if (evpanel_get_cash_target() != 0) {
            grid_set_cell_highlight(TW(DAT_005b22c4), g_cdb_pending_178, 0, 0);
            grid_set_cell_highlight(TW(DAT_005b22c4), g_cdb_pending_178, 1, 0);
        }
        WI(TW(DAT_005b21ac), 0x6c) = 0xff0b5bc8;
        WI(G_SCREEN, 0x58) = 7;
        ui_close();
        *(&g_msg_text) = text_get(0x11a);
        ui_show_message(1, &g_msg_text, 0x40000, 1, crtier_msg_cb_exit_screen);
        break;
    }
    return 0;
}

/* 0x463b80 */
int crtier_stub_return0_b(void)
{
    return 0;
}

/* state 5 + any key: finish the counter animation, go to state 6 (c = key, a word) */
/* 0x463bb0 */
int crtier_handle_input_state5(int a, int b, int c)
{
    (void)a; (void)b;
    if ((short)c != 0 && WI(G_SCREEN, 0x58) == 5) {
        evpanel_end_counter_anim();
        WI(G_SCREEN, 0x58) = 6;
    }
    return 0;
}

/* overlay rectangle: full 640x480 in state 1, else a 1x1 dot */
/* 0x463c10 */
int crtier_set_overlay_rect(void *widget)
{
    if (WI(G_SCREEN, 0x58) == 1) {
        WS(widget, 0x26) = 0;
        WS(widget, 0x28) = 0;
        WS(widget, 0x2a) = 0x280;
        WS(widget, 0x2c) = 0x1e0;
    } else {
        WS(widget, 0x26) = 0x32;
        WS(widget, 0x28) = 0;
        WS(widget, 0x2a) = 1;
        WS(widget, 0x2c) = 1;
    }
    return 0;
}

/* 0x463c80 */
void crtier_init_state_machine(void *screen)
{
    G_SCREEN = screen;
    WF(screen) |= 8;
    WI(screen, 0x58) = 1;
    memset((char *)screen + 0x5c, 0, 0x28);
}

/* 0x463cc0 */
void crtier_clear_speech_queue(void)
{
    sound_stop_speech_sound();
    memset((&g_speech_q), 0, 0x78);
}

/* 0 only while the queue still holds an entry and the speech sound is busy */
/* 0x463ce0 */
int crtier_speech_queue_done(void)
{
    if ((&g_speech_q)[0] != 0 && sound_speech_sound_state() == 0)
        return 0;
    return 1;
}

/* when the speech sound is idle, pop the head of the queue and play it */
/* 0x463d00 */
void crtier_speech_queue_pump(void)
{
    int head[3];
    unsigned int i;

    if (sound_speech_sound_state() != 0 && (&g_speech_q)[0] != 0) {
        memcpy(head, (&g_speech_q), 12);
        for (i = 0; i < 9; i++)
            memcpy(&(&g_speech_q)[i * 3], &(&g_speech_q)[(i + 1) * 3], 12);
        memset(&(&g_speech_q)[i * 3], 0, 12);
        sound_play_bank_sound_b(head[1], head[2]);
    }
}

/* append {1, a, b} to the first free slot, -1 when all 10 are used */
/* 0x463db0 */
int crtier_speech_queue_push(int a, int b)
{
    unsigned int i;

    for (i = 0; i < 10 && (&g_speech_q)[i * 3] != 0; i++)
        ;
    if (i < 10) {
        (&g_speech_q)[i * 3] = 1;
        (&g_speech_q)[i * 3 + 1] = a;
        (&g_speech_q)[i * 3 + 2] = b;
        return 0;
    }
    return -1;
}
