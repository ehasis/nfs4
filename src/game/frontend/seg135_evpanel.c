/* seg135: evpanel_* event panel of the career front end: cash counter animation, page switching
   (4 widget tables at 0x5beb50), list fillers for the repair/car/event/trophy grids and the slide-out panel. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>


#define I32(p, off)      (*(int *)((char *)(p) + (off)))
#define I16(p, off)      (*(short *)((char *)(p) + (off)))
/* the page tables (int array in the data block, 0-terminated) hold uibind table pointers; an entry's +0 holds
   the bound widget (R09a) */
#define PAGES            ((char **)&g_pages)
/* a pointer word of a uibind table (rows of 0x1c in the data block; PAGES[i] holds the block address of the table):
   through the mirror (R09b) */
#define PW(t, off)       (*(char **)PSLOT_DATA((char *)(t) + (off)))
/* a pointer slot of a menu entry (R09b) */
#define EP(e, off)       (*(char **)PSLOT(MenuEntry, e, off))

/* "---" in the cash text when the player record is missing, else formatted cash minus the pending counter */
/* 0x505400 */
void evpanel_update_cash_text(void)
{
    CdbPlayer player;
    int found = cdb_find_player_by_id(g_player_id, &player);
    if (found == 0) {
        sprintf((&g_cash_text), "---");
        return;
    }
    fe_format_currency((&g_cash_text), player.cash - (double)g_cash_pending);
}

/* table callback stub */
/* 0x505460 */
int evpanel_cb_return_0(void)
{
    return 0;
}

/* set bit 0x80 (hidden) in the flags byte of the named menu entry */
/* 0x505480 */
void evpanel_set_entry_flag80(MenuScreen *screen, char *name)
{
    MenuEntry *e = ui_find_entry_by_name(screen, name);
    if (e != NULL)
        *((unsigned char *)e + 8) |= 0x80;
}

/* clear bit 0x80 */
/* 0x5054b0 */
void evpanel_clear_entry_flag80(MenuScreen *screen, char *name)
{
    MenuEntry *e = ui_find_entry_by_name(screen, name);
    if (e != NULL)
        *((unsigned char *)e + 8) &= 0x7f;
}

/* walk a table of 0x1c-byte rows (name pointer at +4, 0 ends): hide (show == 0) or show every entry */
/* 0x5054e0 */
void evpanel_show_hide_group(MenuScreen *screen, char *table, int show)
{
    for (; PW(table, 4) != 0; table = table + 0x1c) {
        if (show == 0)
            evpanel_set_entry_flag80(screen, PW(table, 4));
        else
            evpanel_clear_entry_flag80(screen, PW(table, 4));
    }
}

/* make `page` current: screen+0x2c = its table, hide the other 3 groups, show this one */
/* 0x505530 */
void evpanel_select_page(MenuScreen *screen, int page)
{
    int i;
    g_cur_page = page;
    screen->uibind_table = PAGES[page];
    for (i = 0; i < 4; i++) {
        if (i != g_cur_page)
            evpanel_show_hide_group(screen, PAGES[i], 0);
    }
    evpanel_show_hide_group(screen, PAGES[g_cur_page], 1);
}

/* bind the tables of pages 1.. and reset the screen to page 0's table */
/* 0x5055b0 */
int evpanel_init_screen(MenuScreen *screen)
{
    int i;
    screen->uibind_table = PAGES[0];
    for (i = 1; PAGES[i] != 0; i++)
        uibind_bind_table(screen, PAGES[i]);
    screen->uibind_table = PAGES[0];
    return 0;
}

/* invalidate the cached list state, run the init callbacks of every other page, re-select the page */
/* 0x505610 */
int evpanel_reinit_screen(MenuScreen *screen)
{
    void *saved = screen->uibind_table;
    int i;
    g_cache_tier = -1;
    g_cache_event = -1;
    g_cache_car = -1;
    g_ev_panel_x = (short)(fewid_calc_slot_x(0x82) - 0xb5);
    for (i = 0; PAGES[i] != 0; i++) {
        if (saved != PAGES[i]) {
            screen->uibind_table = PAGES[i];
            uibind_call_init_callbacks(screen);
        }
    }
    screen->uibind_table = saved;
    evpanel_select_page(screen, g_cur_page);
    return 0;
}

/* header text "<name>, <cash>"; refill the event/trophy lists when tier or event changed and the
   car lists when the car changed. `arg` is spilled and never used. */
/* 0x5056c0 */
int evpanel_update_texts(int arg)
{
    int slot;
    (void)arg;
    sprintf((&g_header_text), "%s, %s", &g_gamename, (&g_cash_text));
    slot = career_get_current_event_entry();
    if (g_cache_tier != g_tier_id || g_cache_event != slot) {
        g_cache_tier = g_tier_id;
        g_cache_event = slot;
        career_format_event_text((&g_event_title), g_cache_tier, slot);
        evpanel_fill_event_list(PW(PAGES[1], 0x54));
        evpanel_fill_trophy_list(PW(PAGES[0], 0x1c));
    }
    if (g_cur_carid != g_cache_car) {
        g_cache_car = g_cur_carid;
        evpanel_fill_car_stat_rows(PW(PAGES[2], 0x1c));
        evpanel_fill_car_info_list(PW(PAGES[2], 0));
        evpanel_fill_repair_list(PW(PAGES[3], 0));
        evpanel_fill_event_list(PW(PAGES[1], 0x54));
    }
    return 0;
}

/* mark the cached tier/event/car values stale */
/* 0x5057a0 */
void evpanel_invalidate_cache(void)
{
    g_cache_event = -1;
    g_cache_car = -1;
    g_cache_tier = -1;
}

/* clear two flag words and switch the "playpan" screen to page 2 */
/* 0x5057c0 */
void evpanel_show_playpan_page2(void)
{
    MenuScreen *screen;
    g_page_flags = 0;
    DAT_005be93a = 0;
    screen = menu_find_screen_by_name("playpan");
    evpanel_select_page(screen, 2);
    I16(PW(PAGES[0], 0x38), 0x76) = 2;
}

/* memset(flags, 1, 8) */
/* 0x505800 */
void evpanel_set_flags_8_bytes(void)
{
    memset((((char *)&g_page_flags)), 1, 8);
}

/* one row per owned car with its repair cost, then the total row. The total is kept as an unsigned
   32-bit value (the original widens it to 64 bits with a zero high dword). */
/* 0x505820 */
void evpanel_fill_repair_list(void *list)
{
    CdbCar car;
    int row;
    int idx;
    float c1, c2, c3, c4;
    unsigned int total = 0;
    int n = 0;

    grid_clear_rows(list);
    while (cdb_find_car(&g_player_id, NULL, n, &car) != 0) {
        grid_add_row(list, &row, 0);
        idx = cardb_id_ptr_to_index(&car.car_id);
        grid_set_cell_text_ptr(list, row, 0, cardb_get_display_name(idx), 0);
        fe_repair_calc_costs(idx, car.damage_part, &c1, &c2, &c3, &c4);
        grid_set_cell_currency(list, row, 1, c1 + c2 + c3 + c4);
        total = (unsigned int)(long long)((double)total + (c1 + c2 + c3 + c4));
        n++;
    }
    sprintf((&g_repair_total), "%s:  ", text_get(0x162));
    fe_format_currency((&g_repair_total) + strlen((&g_repair_total)), (float)(double)total);
}

/* one row with 4 "label: value" cells of the selected car's stats */
/* 0x505970 */
void evpanel_fill_car_stat_rows(void *list)
{
    CdbCar car;
    char buf[128];
    int row;
    int i;
    int val;
    char *label;

    grid_clear_rows(list);
    if (cdb_find_car(NULL, &g_cur_carid, 0, &car) != 0) {
        grid_add_row(list, &row, 0);
        for (i = 0; i < 4; i++) {
            if (i == 3) {
                val = car.stat_values[3];
                label = text_get(0x408);
            } else if (i == 0 && gamedata_get_locale_setting() == 2) {
                val = car.stat_values[i];
                label = text_get(0x23a);
            } else {
                val = car.stat_values[i];
                label = text_get(i + 0x23b);
            }
            sprintf(buf, "%s: %d", label, val);
            grid_set_cell_text_copy(list, row, i, buf);
        }
    }
}

/* car name as column title, price rows for the car and its 3 upgrade levels ("-" when not available)
   and a final value row */
/* 0x505a60 */
void evpanel_fill_car_info_list(void *list)
{
    CdbCar car;
    char buf[128];
    int row;
    int i;
    int v;

    grid_clear_rows(list);
    if (cdb_find_car(NULL, &g_cur_carid, 0, &car) != 0) {
        grid_set_column_title_ptr(list, 0, cardb_get_display_name(cardb_id_ptr_to_index(&car.car_id)), 0);
        grid_add_row(list, &row, 0);
        grid_set_cell_text_id(list, row, 0, 0x16e);
        v = cardb_get_field_39c_0_by_id(&car.car_id);
        grid_set_cell_currency(list, row, 1, (float)v);
        for (i = 1; i < 4; i++) {
            grid_add_row(list, &row, 0);
            sprintf(buf, "%s %d", text_get(0x1be), i);
            grid_set_cell_text_copy(list, row, 0, buf);
            if (car.upgrade_level < i) {
                grid_set_cell_text_copy(list, row, 1, "-");
            } else {
                v = cardb_get_field_39c_by_id(&car.car_id, i);
                grid_set_cell_currency(list, row, 1, (float)v);
            }
        }
        grid_add_row(list, &row, 0);
        grid_add_row(list, &row, 0);
        grid_set_cell_text_id(list, row, 0, 0x16c);
        grid_set_cell_currency(list, row, 1, cdb_get_record_float_a4(&car));
    }
}

/* rows for every race of the current event of the current tier, plus the title and status text */
/* 0x505c00 */
void evpanel_fill_event_list(void *list)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTierDef tdef;
    int row;
    int slot;
    int i;
    int v;

    grid_clear_rows(list);
    EP(PW(PAGES[1], 0x1c), 0x58) = (&g_event_text);
    if (cdb_find_tierdef(&g_tier_id, 0, &tdef) != 0) {
        cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
        slot = career_get_current_event_entry();
        EP(PW(PAGES[1], 0), 0x58) = text_get(slot + 0x1cb);
        cdb_find_circdef(&tdef.circdef_ids[slot], 0, &circ);
        sprintf((&g_event_text), "%s: ", text_get(0x38f));
        sprintf((&g_event_text) + strlen((&g_event_text)), "%s", career_get_event_status_text());
        for (i = 0; i < circ.event_count; i++) {
            grid_add_row(list, &row, 0);
            grid_set_cell_text_id_offset(list, row, 0, i);
            v = cdb_get_tier_cell(g_tier_id, slot, i, 0);
            if (v < 0)
                grid_set_cell_text_ptr(list, row, 1, "-", 0);
            else
                grid_set_cell_text_id_offset_alt(list, row, 1, v);
        }
    }
}

/* one row per circuit of the current tier: name, trophy/status text, prize and reward; copies the
   tier name to the title buffer */
/* 0x505d70 */
void evpanel_fill_trophy_list(void *list)
{
    CdbTier tier;
    CdbCircDef circ;
    CdbTierDef tdef;
    int row;
    int i;
    int found;
    int trophy;
    int count;
    int reward;

    grid_clear_rows(list);
    cdb_find_tierdef(&g_tier_id, 0, &tdef);
    found = cdb_find_tier(&g_player_id, &g_tier_id, 0, &tier);
    for (i = 0; i < tdef.circuit_count; i++) {
        cdb_find_circdef(&tdef.circdef_ids[i], 0, &circ);
        cdb_get_trophy_pair(g_player_id, g_tier_id, i, &trophy, &count);
        grid_add_row(list, &row, 0);
        grid_set_cell_text_id_offset_alt(list, row, 0, i);
        if (found != 0 && tier.current_circuit != -1 && tier.current_circuit == i) {
            grid_set_cell_text_id(list, row, 1, 0x1b8);
        } else if (count == -1) {
            grid_set_cell_text_id(list, row, 1, 0x18e);
        } else {
            grid_set_cell_text_id_offset_alt(list, row, 1, count);
        }
        grid_set_cell_currency(list, row, 2, *(float *)((char *)&circ + 8));
        reward = career_calc_event_reward(&circ);
        grid_set_cell_currency(list, row, 3, (float)reward);
    }
    strcpy((&g_trophy_title), tdef.name);
}

/* page button callback: the page number is the high word of item+0x74 */
/* 0x505f10 */
void evpanel_page_button_cb(void *item)
{
    int v = I32(item, 0x74);
    void *screen = menu_get_entry_screen(item);
    evpanel_select_page(screen, v >> 16);
}

/* start counting `cash` down: step = cash / 0x180 (at least 1) */
/* 0x505f40 */
void evpanel_start_cash_counter(int cash)
{
    g_cash_target = cash;
    g_cash_pending = cash;
    g_cash_step = cash / 0x180;
    if (g_cash_step < 1)
        g_cash_step = 1;
    g_cash_running = 0;
    evpanel_update_cash_text();
}

/* 0x505fa0 */
int evpanel_get_cash_target(void)
{
    return g_cash_target;
}

/* start the counting sound (looped sfx 0x10) when there is something to count */
/* 0x505fb0 */
void evpanel_begin_counter_anim(void)
{
    if (g_cash_target != 0) {
        g_cash_running = 1;
        g_sfx_handle = racesnd_play_sfx(g_racesnd_bank_table, 0x10, 0, g_sfx_volume, 0x40);
    }
}

/* counter finished: pending = 0, stop the loop sound, play sfx 0x11 */
/* 0x505ff0 */
void evpanel_end_counter_anim(void)
{
    g_cash_pending = 0;
    evpanel_update_cash_text();
    if (g_sfx_handle != 0)
        snd_stop_voice(g_sfx_handle);
    g_sfx_handle = 0;
    racesnd_play_sfx(g_racesnd_bank_table, 0x11, 0, g_sfx_volume, 0x40);
    g_cash_running = 0;
}

/* per-frame counter step */
/* 0x506050 */
void evpanel_tick_counter(void)
{
    if (g_cash_running != 0) {
        if (g_cash_pending == 0) {
            evpanel_end_counter_anim();
            return;
        }
        g_cash_pending = g_cash_pending - g_cash_step;
        if (g_cash_pending < 1)
            evpanel_end_counter_anim();
        evpanel_update_cash_text();
    }
}

/* 0x5060a0 */
int evpanel_counter_idle(void)
{
    if (g_cash_running == 0)
        return 1;
    return 0;
}

/* the slide flag word (short at 0x8288c4), sign-extended */
/* 0x5060c0 */
int evpanel_get_toggle_flag(void)
{
    return I32(&DAT_008288c2, 0) >> 16;
}

/* 0x5060d0 */
void evpanel_toggle_slide(void)
{
    g_slide_flag = (short)(g_slide_flag == 0);
    g_slide_anim = 1;
}

/* move the panel y (item+0xc) by 0x14 per tick toward its target: slid in (flag word 0) uses the
   screen constant 0x5be930, otherwise item+0x6a */
/* 0x506100 */
void evpanel_slide_update(void *item)
{
    short target = g_ev_panel_x;
    int *state = *(int **)PSLOT(MenuEntry, item, 0x84);

    if (*state != 0) {
        if (**(short **)PSLOT(MenuEntry, item, 0x7c) == 0) {
            if (*state == 1) {
                if (I16(item, 0xc) > target)
                    I16(item, 0xc) = (short)(I16(item, 0xc) - 0x14);
                if (I16(item, 0xc) < target)
                    I16(item, 0xc) = target;
                if (I16(item, 0xc) == target) {
                    g_slide_anim = 0;
                    g_ev_panel_x = target;
                    return;
                }
            }
        } else if (*state == 1) {
            if (I16(item, 0xc) < I16(item, 0x6a))
                I16(item, 0xc) = (short)(I16(item, 0xc) + 0x14);
            if (I16(item, 0xc) > I16(item, 0x6a))
                I16(item, 0xc) = I16(item, 0x6a);
            if (I16(item, 0xc) == I16(item, 0x6a))
                g_slide_anim = 0;
        }
    }
    g_ev_panel_x = target;
}

/* menu_panel_draw callback of the slide-out panel; returns its second argument */
/* 0x5061f0 */
int evpanel_draw_slide_panel(void *item, int a, int b)
{
    char *img;
    int x;
    int y;

    g_ev_panel_x = (short)(fewid_calc_slot_x(0x82) - 0xb5);
    if (fewid_trans_is_idle() != 0) {
        int w = (I32(item, 0x62) >> 16) + (I32(item, 0xa) >> 16) - ((I32(&DAT_005be92e, 0) >> 16) + 0x152);
        thrashed_fill_rect_hgradient_wh(fewid_calc_slot_x(0x82) + 0x8c, 0x82, w, 0x10, 0xff0851c5);
    }
    if (I16(item, 0x68) == 0 || **(short **)PSLOT(MenuEntry, item, 0x7c) != 0 || g_slide_anim != 0) {
        thrashed_fill_rect_hgradient_wh(I32(item, 0xa) >> 16, I32(item, 0xc) >> 16,
                                        I32(item, 0x62) >> 16, I32(item, 0x64) >> 16, 0xe00f0532);
    }
    if (mouse_point_in_packed_rect((short *)((char *)item + 0x6e)) != 0 && menu_is_editing_text() == 0
        && ((*(unsigned int *)&g_render_flags) & 1) == 0)
        img = &DAT_0059e08e;
    else
        img = &DAT_0059e093;
    x = I32(item, 0x6e) >> 16;
    y = I32(item, 0x6c);
    if (fewid_trans_is_idle() == 0) {
        b = fewid_calc_slot_alpha(g_slot_alpha_y >> 16);
        x = ((*(int *)&g_slot_x) >> 16) + 0x8c;
        y = g_slot_alpha_y;
    }
    thrashed_draw_image_tinted((short)thrashed_find_or_load_image(img), x, y >> 16, b * 0x1000000 + 0xffffff);
    return a;
}
