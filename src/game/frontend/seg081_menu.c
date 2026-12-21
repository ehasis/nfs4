/* seg081: frontend menu system (menu_*): screen stack, entry selection, input, drawing and the menu panel widget. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* ---- Win32 import (game's import table) ---- */
typedef unsigned int (__stdcall *tick_fn)(void);                 /* GetTickCount */

/* ---- globals ---- */


/* a float with the given bit pattern */
static float f32(unsigned int bits)
{
    union { unsigned int u; float f; } x;
    x.u = bits;
    return x.f;
}

#define ENTRY(i)            (&g_menu_entries[i])

/* entry callbacks: eax = entry, edx = a leftover register of the caller (kept as 2nd argument:
   an int, or the entry / screen itself) */
typedef int (*entry_cb_t)(MenuEntry *e, int x);
typedef int (*entry_cb2_t)(MenuEntry *e, MenuEntry *x);
typedef int (*entry_tick_cb_t)(MenuEntry *e, int selected, float *delta);
typedef int (*entry_key_cb_t)(MenuEntry *e, MenuScreen *screen, int key);
typedef int (*screen_cb_t)(MenuScreen *s, MenuScreen *x);

/* draws the tooltip box near the mouse once the hint delay has passed */
/* 0x490100 */
void menu_draw_hint_box(void)
{
    int w, h;

    if (g_hint_text == NULL)
        return;
    if (g_ticks < g_hint_delay) {
        g_hint_x = cl_mouse_x;
        g_hint_y = cl_mouse_y + 0x14;
        return;
    }
    if ((g_render_flags & 1) == 0)
        (*(unsigned int *)&g_text_alpha) = 0x3f666666;
    else
        (*(unsigned int *)&g_text_alpha) = 0x3f800000;
    fe_text_wrap_measure((unsigned char *)g_hint_text, 0, 0x17c, &w, &h, 0);
    w += 0xe;
    h += 3;
    g_hint_w = w;
    g_hint_h = h;
    if (g_hint_x + w > 0x276)
        g_hint_x = 0x276 - w;
    if (g_hint_y + h > 0x1cc)
        g_hint_y = g_hint_y - h - 8;
    thrashed_fill_rect_hgradient(g_hint_x, g_hint_y, g_hint_x + g_hint_w, g_hint_y + g_hint_h,
                                 0xffacffff, 0xff9dc2fb);
    thrashed_draw_rect_outline(g_hint_x, g_hint_y, g_hint_w, g_hint_h, 0xff000000);
    if (g_fe_alt_render_mode == 0)
        fe_text_wrap_draw_lines((unsigned char *)g_hint_text, 0, 0xff000008u, g_hint_x + 7,
                                g_hint_y - 1, 0x17c, 0, 0, 0, 0);
    else
        fe_draw_text_aligned((unsigned char *)g_hint_text, g_hint_x, g_hint_y, 0, 0, 0x488cfd);
    (*(unsigned int *)&g_text_alpha) = 0x3f800000;
}

/* sets the hint text (NULL/empty = none) unless a text field or dialog is active */
/* 0x490290 */
void menu_set_hint_text(char *text)
{
    menu_clear_hint_text();
    if (menu_is_editing_text() != 0)
        return;
    if (ui_is_active() != 0)
        return;
    g_hint_text = text;
    if (text != NULL) {
        if (*text == '\0') {
            g_hint_text = NULL;
            return;
        }
        g_hint_delay = g_ticks + 100;
    }
}

/* 0x4902f0 */
void menu_clear_hint_text(void)
{
    g_hint_text = NULL;
}

/* 0x490300 */
void menu_disable_escape(void)
{
    g_escape_disabled = 1;
}

/* 0x490310 */
void menu_enable_escape(void)
{
    g_escape_disabled = 0;
}

/* 0x490320 */
int menu_is_escape_disabled(void)
{
    if (g_escape_disabled == 1)
        return 1;
    return 0;
}

/* in chat mode only the 'racenow' entries and chat buttons stay usable */
/* 0x490340 */
int menu_entry_allowed_in_chat_mode(MenuEntry *entry)
{
    if (g_d6518 != 0 && g_d4d3c != 0 && g_fe_alt_render_mode == 0 &&
        ui_str_list_contains(PFIELD(MenuEntryHeader, &entry->hdr, codelink), "racenow") == 0) {
        if (chatpnl_is_chat_button((int *)entry) == 0)
            return 0;
        return 1;
    }
    return 1;
}

/* 0x4903a0 */
int menu_current_selection_allowed(MenuScreen *screen, short key)
{
    if (g_d651c != 2 && g_d4d3c != 0 && g_fe_alt_render_mode == 0) {
        if (screen->selected == 100)
            return 0;
        if (key == 0x1b)
            return 0;
        if (menu_entry_allowed_in_chat_mode(ENTRY(screen->first_entry + screen->selected)) == 0)
            return 0;
    }
    return 1;
}

/* 0x490430 */
int menu_is_editing_text(void)
{
    int i;

    if (ui_is_active() != 0)
        return 1;
    i = menu_get_current_entry_index();
    if (i != -1 && (ENTRY(i)->hdr.flags & 0x20) != 0 &&
        (ENTRY(i)->hdr.kind == 0x16 || ENTRY(i)->hdr.kind == 0x1e || ENTRY(i)->hdr.kind == 0x17 ||
         ENTRY(i)->hdr.kind == 0x18))
        return 1;
    return 0;
}

/* 0x490500 */
int menu_entry_is_selectable(int rel_index, MenuScreen *screen)
{
    MenuEntry *e;

    if (rel_index >= 0 && rel_index != 100) {
        e = ENTRY(rel_index + screen->first_entry);
        if (menu_entry_allowed_in_chat_mode(e) != 0 && (e->hdr.flags & 0x99) == 0)
            return 1;
    }
    return 0;
}

/* moves the mouse pointer to the right part of the selected entry's rectangle */
/* 0x490570 */
void menu_set_mouse_to_selected_entry(MenuScreen *screen)
{
    MenuEntry *e;

    if (screen->selected != 100) {
        e = ENTRY(screen->first_entry + screen->selected);
        cl_mouse_x = e->hdr.rect_x + (e->hdr.rect_w * 3) / 4;
        cl_mouse_y = e->hdr.rect_y + e->hdr.rect_h / 2;
        mouse_set_position(0, cl_mouse_x, cl_mouse_y);
    }
}

/* cursor up/left: select the previous selectable entry (wraps) */
/* 0x490620 */
void menu_select_prev_entry(MenuScreen *screen)
{
    short old = screen->selected;
    MenuEntry *e;
    int i, idx;

    if (screen->selected != 100 && (ENTRY(screen->first_entry + screen->selected)->hdr.flags & 0x20) != 0)
        return;
    if ((screen->selected == 100 || menu_entry_is_selectable(screen->selected, screen) == 0) &&
        menu_entry_is_selectable(screen->prev_selected, screen) != 0) {
        screen->selected = screen->prev_selected;
        if (screen->selected == 100) {
            for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
                e = ENTRY(i);
                if (menu_entry_allowed_in_chat_mode(e) != 0 && (e->hdr.flags & 0x99) == 0)
                    screen->selected = (short)(i - screen->first_entry);
            }
        }
    } else if (screen->selected == 100) {
        for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            e = ENTRY(i);
            if (menu_entry_allowed_in_chat_mode(e) != 0 && (e->hdr.flags & 0x99) == 0)
                screen->selected = (short)(i - screen->first_entry);
        }
    } else {
        do {
            if (screen->selected == 0) {
                while (ENTRY(screen->first_entry + screen->selected + 1)->hdr.kind != 0)
                    screen->selected++;
            } else {
                screen->selected--;
            }
            e = ENTRY(screen->first_entry + screen->selected);
        } while (menu_entry_allowed_in_chat_mode(e) == 0 || (e->hdr.flags & 0x99) != 0);
    }
    if (menu_entry_is_selectable(old, screen) != 0)
        screen->prev_selected = old;
    menu_set_mouse_to_selected_entry(screen);
    e = ENTRY(screen->first_entry + screen->selected);
    if (e->hdr.kind == 0x28 && ui_find_entry_by_name(*(MenuScreen **)PSLOT(MenuEntry, e, 0x78), "B00") != NULL) {
        idx = ui_find_entry_index_by_name(*(MenuScreen **)PSLOT(MenuEntry, e, 0x78), "B00");
        (*(MenuScreen **)PSLOT(MenuEntry, e, 0x78))->selected = (short)idx;
        menu_set_mouse_to_selected_entry(*(MenuScreen **)PSLOT(MenuEntry, e, 0x78));
    }
    if (screen->selected != 100)
        menu_set_hint_text(PFIELD(MenuEntryHeader, &e->hdr, help));
}

/* cursor down/right: select the next selectable entry (wraps) */
/* 0x490950 */
void menu_select_next_entry(MenuScreen *screen)
{
    short old;
    MenuEntry *e;
    unsigned int fl;
    int i, idx;

    if (screen->selected != 100 && (ENTRY(screen->first_entry + screen->selected)->hdr.flags & 0x20) != 0)
        return;
    old = screen->selected;
    if ((screen->selected == 100 || menu_entry_is_selectable(screen->selected, screen) == 0) &&
        menu_entry_is_selectable(screen->prev_selected, screen) != 0) {
        screen->selected = screen->prev_selected;
        if (screen->selected == 100) {
            for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
                fl = ENTRY(i)->hdr.flags;
                if (menu_entry_allowed_in_chat_mode(ENTRY(i)) == 0)
                    fl |= 1;
                if ((fl & 0x99) == 0) {
                    screen->selected = (short)(i - screen->first_entry);
                    break;
                }
            }
        }
    } else if (screen->selected == 100) {
        for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            fl = ENTRY(i)->hdr.flags;
            if (menu_entry_allowed_in_chat_mode(ENTRY(i)) == 0)
                fl |= 1;
            if ((fl & 0x99) == 0) {
                screen->selected = (short)(i - screen->first_entry);
                break;
            }
        }
    } else {
        do {
            screen->selected++;
            if (ENTRY(screen->first_entry + screen->selected)->hdr.kind == 0)
                screen->selected = 0;
            e = ENTRY(screen->first_entry + screen->selected);
            fl = e->hdr.flags;
            if (menu_entry_allowed_in_chat_mode(e) == 0)
                fl |= 1;
        } while ((fl & 0x99) != 0);
    }
    if (menu_entry_is_selectable(old, screen) != 0)
        screen->prev_selected = old;
    menu_set_mouse_to_selected_entry(screen);
    e = ENTRY(screen->first_entry + screen->selected);
    if (e->hdr.kind == 0x28 && ui_find_entry_by_name(*(MenuScreen **)PSLOT(MenuEntry, e, 0x78), "B00") != NULL) {
        idx = ui_find_entry_index_by_name(*(MenuScreen **)PSLOT(MenuEntry, e, 0x78), "B00");
        (*(MenuScreen **)PSLOT(MenuEntry, e, 0x78))->selected = (short)idx;
        menu_set_mouse_to_selected_entry(*(MenuScreen **)PSLOT(MenuEntry, e, 0x78));
    }
    if (screen->selected != 100)
        menu_set_hint_text(PFIELD(MenuEntryHeader, &ENTRY(screen->first_entry + screen->selected)->hdr, help));
}

/* finds the enabled button whose name list contains 'escape' */
/* 0x490ca0 */
MenuEntry *menu_find_escape_entry(MenuScreen *screen, int *rel_index_out)
{
    int i;

    *rel_index_out = 0;
    if (screen != NULL) {
        for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            if (ENTRY(i)->hdr.kind == 6 && (ENTRY(i)->hdr.flags & 1) == 0 &&
                ui_str_list_contains(PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, codelink), "escape") != 0) {
                *rel_index_out = i - screen->first_entry;
                return ENTRY(i);
            }
        }
    }
    return NULL;
}

/* key handler: cheat keys, the selected entry's key callback, ESC = 'escape' button, cursor keys */
/* 0x490d60 */
int menu_handle_key(MenuScreen *screen, unsigned short key)
{
    MenuEntry *e;
    MenuEntry *esc;
    int result = 0;
    int rel = 0;

    if (g_demo == 0)
        fe_cheat_check_key((short)key);
    if (screen->selected != 100) {
        if ((short)key == 0xd)
            racesnd_play_frontend_sfx(0x25, 0x7f);
        e = ENTRY(screen->first_entry + screen->selected);
        if (PFIELD(MenuEntryHeader, &e->hdr, cb_key) != NULL)
            result = ((entry_key_cb_t)PFIELD(MenuEntryHeader, &e->hdr, cb_key))(e, screen, (short)key);
        if (result != 0)
            goto done;
    }
    if (key < 0x4b00) {
        if (key >= 0x1b) {
            if (key < 0x1c) {
                if (menu_is_escape_disabled() != 0)
                    return 0;
                racesnd_play_frontend_sfx(3, 0x7f);
                rel = 0;
                esc = menu_find_escape_entry(screen, &rel);
                if (esc != NULL) {
                    screen->selected = (short)rel;
                    screen->prev_selected = screen->selected;
                    result = ((entry_key_cb_t)PFIELD(MenuEntryHeader, &esc->hdr, cb_key))(esc, screen, 0xd);
                    if (result != 2)
                        return result;
                    return 0;
                }
                result = 1;
                goto done;
            }
            if (key == 0x4800)
                goto prev;
        }
    } else {
        if (key < 0x4b01) {
prev:
            racesnd_play_frontend_sfx(0x24, 0x7f);
            menu_select_prev_entry(screen);
            goto done;
        }
        if (key >= 0x4d00) {
            if (key > 0x4d00 && key != 0x5000)
                goto done;
            racesnd_play_frontend_sfx(0x24, 0x7f);
            menu_select_next_entry(screen);
            goto done;
        }
    }
done:
    if (result != 2)
        return result;
    return 0;
}

/* 1 when the screen's selection is this entry */
/* 0x490f50 */
int menu_entry_is_selected(MenuEntry *entry)
{
    MenuScreen *s = &g_menu_screens[entry->hdr.screen_index];

    if (s->selected != 100 && ENTRY(s->first_entry + s->selected) == entry)
        return 1;
    return 0;
}

/* 0x490fd0 */
void *menu_get_current_entry(void)
{
    MenuScreen *s = g_menu_current_screen;

    if (s->selected == 100)
        return NULL;
    return ENTRY(s->first_entry + s->selected);
}

/* 0x491030 */
int menu_get_current_entry_index(void)
{
    MenuScreen *s = g_menu_current_screen;

    if (s->selected == 100)
        return -1;
    return s->first_entry + s->selected;
}

/* selects an entry of the current screen */
/* 0x491060 */
int menu_select_entry(MenuEntry *entry)
{
    int i = g_menu_current_screen->first_entry;

    for (;;) {
        if (ENTRY(i)->hdr.kind == 0)
            return 0;
        if (ENTRY(i) == entry)
            break;
        i++;
    }
    if (menu_entry_is_selectable(g_menu_current_screen->selected, g_menu_current_screen) != 0)
        g_menu_current_screen->prev_selected = g_menu_current_screen->selected;
    g_menu_current_screen->selected = (short)(i - g_menu_current_screen->first_entry);
    return 1;
}

/* disables entries leading to screens that are unavailable (CD music mode without the flag) */
/* 0x491100 */
void menu_disable_entries_to_unavailable_screens(void)
{
    short i = g_menu_current_screen->first_entry;
    char *name;

    while (ENTRY(i)->hdr.kind != 0) {
        name = fewid_get_entry_icon_name(ENTRY(i));
        if (name != NULL && menu_find_screen_by_name(name) != NULL && ui_named_preset_flag2(name) != 0 &&
            platform_get_flag_8287e4() == 0 && g_cd_mode == 1)
            ENTRY(i)->hdr.flags |= 1;
        i++;
    }
}

/* calls the tick callback of every entry that is due; returns the last nonzero result */
/* 0x4911e0 */
int menu_run_entry_tick_callbacks(MenuScreen *screen)
{
    MenuEntry *e;
    short i;
    int result = 0;
    int r, sel;
    unsigned int now;
    CC_F32 float fnow, ftick;
    float delta;
    int t;
    unsigned long long u;

    now = (TICKS_IAT() << 6) / 1000;
    u = now;
    fnow = (float)u;
    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        e = ENTRY(i);
        if ((e->hdr.flags & 0x81) != 0) {
            *(unsigned char *)&e->hdr.flags &= 0xdf;
            switch (e->hdr.kind) {
            case 0x16: *(short *)((char *)e + 0x64) = 0; break;
            case 0x17: *(short *)((char *)e + 0x7a) = 0; break;
            case 0x1e: *(short *)((char *)e + 0x60) = 0; break;
            }
        }
        if (PFIELD(MenuEntryHeader, &e->hdr, cb_tick) == NULL)
            continue;
        sel = 0;
        if (screen->selected != -1 && screen->selected != 100)
            sel = (i == screen->first_entry + screen->selected);
        u = e->hdr.tick_time;
        ftick = (float)u;
        if (ftick >= fnow)
            continue;
        delta = (fnow - ftick) * g_tick_scale;
        r = ((entry_tick_cb_t)PFIELD(MenuEntryHeader, &e->hdr, cb_tick))(e, sel, &delta);
        t = cc_fistp(delta * g_tick_scale2);
        e->hdr.tick_time = (unsigned int)(long long)(fnow - t);
        if (r != 0)
            result = r;
    }
    return result;
}

/* draws the entries layer by layer (highest priority number first); returns the last nonzero draw result */
/* 0x491390 */
int menu_draw_entries(MenuScreen *screen)
{
    MenuEntry *e;
    short i, ex, ey;
    int layer = 0, result = 0, r, sel;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (ENTRY(i)->hdr.priority > layer)
            layer = ENTRY(i)->hdr.priority;
    }
    for (; layer >= 0; layer--) {
        if (layer <= 4) {
            (*(unsigned int *)&g_draw_f_b) = 0x3f7fff00;
            (*(unsigned int *)&g_draw_f_a) = 0;
        } else {
            (*(unsigned int *)&g_draw_f_b) = 0x37800080;
            (*(unsigned int *)&g_draw_f_a) = 0x3f7fff00;
        }
        for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            e = ENTRY(i);
            if (e->hdr.priority != layer)
                continue;
            sel = 0;
            if (screen->selected != -1 && screen->selected != 100)
                sel = (i == screen->first_entry + screen->selected);
            if (PFIELD(MenuEntryHeader, &e->hdr, cb_draw) == NULL || (e->hdr.flags & 0x80) != 0)
                continue;
            ex = e->hdr.x;
            ey = e->hdr.y;
            if (screen->offset_x != 0 || screen->offset_y != 0) {
                /* original bug: adds the entry's own x/y again instead of the screen offsets */
                e->hdr.x += ex;
                e->hdr.y += ey;
            }
            r = ((entry_cb_t)PFIELD(MenuEntryHeader, &e->hdr, cb_draw))(e, (short)sel);
            if (r != 0)
                result = r;
            e->hdr.x = ex;
            e->hdr.y = ey;
        }
    }
    (*(unsigned int *)&g_draw_f_b) = 0x37800080;
    (*(unsigned int *)&g_draw_f_a) = 0x3f7fff00;
    return result;
}

/* like menu_draw_entries, but shifts every entry by the screen offsets; the two floats are unused
   (cast to int and incremented, result discarded), the last int enables the selected flag */
/* 0x4915b0 */
int menu_draw_entries_offset(MenuScreen *screen, float unused_a, float unused_b, int use_sel)
{
    MenuEntry *e;
    short i, ex, ey;
    int layer = 0, sel;
    int ia, ib;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (ENTRY(i)->hdr.priority > layer)
            layer = ENTRY(i)->hdr.priority;
    }
    for (; layer >= 0; layer--) {
        for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            e = ENTRY(i);
            if (e->hdr.priority != layer)
                continue;
            sel = 0;
            if (screen->selected != -1 && screen->selected != 100)
                sel = (i == screen->first_entry + screen->selected);
            if (use_sel == 0)
                sel = 0;
            if (PFIELD(MenuEntryHeader, &e->hdr, cb_draw) == NULL || (e->hdr.flags & 0x80) != 0)
                continue;
            ex = e->hdr.x;
            ey = e->hdr.y;
            e->hdr.x += screen->offset_x;
            e->hdr.y += screen->offset_y;
            ((entry_cb_t)PFIELD(MenuEntryHeader, &e->hdr, cb_draw))(e, (short)sel);
            e->hdr.x = ex;
            e->hdr.y = ey;
        }
    }
    ia = (int)unused_a;
    ia++;
    ib = (int)unused_b;
    ib++;
    return ib - 1;
}

/* 0x491790 */
void menu_suspend_mouse_hover(void)
{
    g_hover_suspended = 1;
}

/* 0x4917a0 */
void menu_resume_mouse_hover(void)
{
    g_hover_suspended = 0;
}

/* 0x4917b0 */
unsigned char menu_is_mouse_hover_suspended(void)
{
    return g_hover_suspended;
}

/* 0x4917c0 */
void *menu_get_entry_screen(void *entry)
{
    return &g_menu_screens[((MenuEntry *)entry)->hdr.screen_index];
}

/* finds the entry under the mouse (layer by layer); plays the move sound when the selection changes */
/* 0x4917f0 */
int menu_hit_test_mouse(MenuScreen *screen)
{
    MenuEntry *e;
    short i;
    int layer = 0, next, layer_of;
    unsigned int fl;

    for (;;) {
        if (layer > 0x270e)
            return -1;
        next = 9999;
        for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            e = ENTRY(i);
            fl = e->hdr.flags;
            if (menu_entry_allowed_in_chat_mode(e) == 0)
                fl |= 1;
            if ((fl & 0x89) != 0)
                continue;
            layer_of = e->hdr.priority;
            if (layer_of == layer) {
                if (e->hdr.rect_y < cl_mouse_y && cl_mouse_y < e->hdr.rect_y + e->hdr.rect_h &&
                    e->hdr.rect_x < cl_mouse_x && cl_mouse_x < e->hdr.rect_x + e->hdr.rect_w) {
                    if (screen->selected != i - screen->first_entry && (fl & 0x81) == 0) {
                        racesnd_play_frontend_sfx(0x24, 0x7f);
                        return i - screen->first_entry;
                    }
                    return i - screen->first_entry;
                }
            } else if (layer_of < next && layer < layer_of) {
                next = layer_of;
            }
        }
        layer = next;
    }
}

/* 0x491990 */
int menu_pick_hover_entry(MenuScreen *screen)
{
    if (ui_is_active() == 0 && g_hover_suspended == 0 &&
        (screen->selected == 100 || (ENTRY(screen->first_entry + screen->selected)->hdr.flags & 0x20) == 0))
        return menu_hit_test_mouse(screen);
    return screen->selected;
}

/* calls every entry's layout callback, then re-enables mouse hover */
/* 0x491a00 */
void menu_call_entry_enter_cbs(MenuScreen *screen)
{
    short i;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_layout) != NULL)
            ((entry_cb_t)PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_layout))(ENTRY(i), i);
    }
    menu_resume_mouse_hover();
}

/* mouse cursor type from the entries' state callbacks (1/2 = first that asks), 8 = not allowed */
/* 0x491aa0 */
void menu_update_mouse_cursor(MenuScreen *screen)
{
    unsigned int code = 0;
    MenuEntry *e;
    int i;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_state) != NULL) {
            code = ((entry_cb_t)PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_state))(ENTRY(i), i);
            if (code == 2 || code == 1)
                goto set;
            code = 0;
        }
    }
    if (screen->selected != 100) {
        e = ENTRY(screen->first_entry + screen->selected);
        if (PFIELD(MenuEntryHeader, &e->hdr, cb_state) != NULL)
            code = ((entry_cb2_t)PFIELD(MenuEntryHeader, &e->hdr, cb_state))(e, e);
    }
    if (menu_current_selection_allowed(screen, 0) == 0)
        code = 8;
    if (ui_is_active() != 0)
        code = ui_list_scroll_hit();
set:
    mouse_set_cursor_type(code);
}

/* init callbacks of every entry; entries marked postonly/mainonly are disabled in the wrong menu mode */
/* 0x491be0 */
void menu_init_entries(MenuScreen *screen, int arg)
{
    (void)arg;   /* spilled by the original, never read */
    MenuEntry *e;
    short i;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        e = ENTRY(i);
        e->hdr.tick_time = (TICKS_IAT() << 6) / 1000;
        if (PFIELD(MenuEntryHeader, &e->hdr, cb_init) != NULL) {
            ((entry_cb2_t)PFIELD(MenuEntryHeader, &e->hdr, cb_init))(e, e);
            if (e->hdr.postonly != 0 && g_demo == 0)
                *(unsigned char *)&e->hdr.flags |= 0x81;
            if (e->hdr.mainonly != 0 && g_demo != 0)
                *(unsigned char *)&e->hdr.flags |= 0x81;
        }
    }
}

/* like menu_init_entries with the refresh callbacks; in net mode without host rights 'hostonly' entries are disabled */
/* 0x491cb0 */
void menu_refresh_entries(MenuScreen *screen, int arg)
{
    (void)arg;   /* spilled by the original, never read */
    MenuEntry *e;
    short i;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        e = ENTRY(i);
        *(unsigned char *)&e->hdr.flags &= 0xfe;
        e->hdr.tick_time = (TICKS_IAT() << 6) / 1000;
        if (PFIELD(MenuEntryHeader, &e->hdr, cb_refresh) != NULL) {
            ((entry_cb2_t)PFIELD(MenuEntryHeader, &e->hdr, cb_refresh))(e, e);
            if (e->hdr.postonly != 0 && g_demo == 0)
                *(unsigned char *)&e->hdr.flags |= 0x81;
            if (e->hdr.mainonly != 0 && g_demo != 0)
                *(unsigned char *)&e->hdr.flags |= 0x81;
            if (g_conntype > 1 && g_is_host == 0 && ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "hostonly") != 0)
                e->hdr.flags |= 1;
        }
    }
}

/* 0x491dc0 */
void menu_call_entry_exit_cbs(MenuScreen *screen)
{
    short i;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_exit) != NULL)
            ((entry_cb_t)PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_exit))(ENTRY(i), i);
    }
}

/* 0x491e60 */
void menu_call_entry_cleanup_cbs(MenuScreen *screen)
{
    short i;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_cleanup) != NULL)
            ((entry_cb_t)PFIELD(MenuEntryHeader, &ENTRY(i)->hdr, cb_cleanup))(ENTRY(i), i);
    }
}

/* leaves a screen: slide-out transition (unless reason 9), screen leave callback, entry cleanups */
/* 0x491f00 */
void menu_leave_screen(MenuScreen *screen, int reason)
{
    if (g_fe_alt_render_mode == 0) {
        if (reason != 9) {
            racesnd_play_frontend_sfx(0x15, 0x7f);
            if (evpanel_get_toggle_flag() != 0 || chatpnl_get_spin_angle_hi() != 0) {
                if (evpanel_get_toggle_flag() != 0)
                    evpanel_toggle_slide();
                if (chatpnl_get_spin_angle_hi() != 0)
                    chatpnl_toggle_visible();
                menu_run_entry_tick_callbacks(screen);
                while (g_slide_anim != 0 || chatpnl_get_dirty_flag() != 0) {
                    sound_tick();
                    menu_run_entry_tick_callbacks(screen);
                    thrashed_begin_frame();
                    menu_draw_entries(screen);
                    thrashed_end_frame();
                }
            }
            fewid_trans_set_leave();
            if ((g_render_flags & 1) == 0) {
                while (fewid_trans_update() != 0) {
                    sound_tick();
                    menu_run_entry_tick_callbacks(screen);
                    thrashed_begin_frame();
                    menu_draw_entries(screen);
                    thrashed_end_frame();
                }
            }
            fewid_trans_set_idle();
            fewid_trans_set_enter();
        }
        g_layout_flag = 0;
        if (screen->cb_leave != NULL)
            ((screen_cb_t)screen->cb_leave)(screen, screen);
    } else if (screen->cb_leave != NULL) {
        ((screen_cb_t)screen->cb_leave)(screen, screen);
    }
    menu_call_entry_cleanup_cbs(screen);
}

/* clears flag bit 2 of entries whose type (table 0x5b64b4) has default data */
/* 0x492020 */
void menu_clear_bit2_for_typed_entries(MenuScreen *screen)
{
    MenuEntry *e;
    int i, j;

    for (i = screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        e = ENTRY(i);
        for (j = 0; (&g_type_table)[j * 3] != 0; j++) {
            if ((&g_type_table)[j * 3] == e->hdr.kind) {
                if ((&g_type_table)[j * 3 + 2] != 0)
                    *(unsigned char *)&e->hdr.flags &= 0xfb;
                break;
            }
        }
    }
}

/* enters a screen: loads the menu art on the first screen, resets the selection, runs refresh/enter callbacks */
/* 0x4920f0 */
int menu_enter_screen(MenuScreen *screen)
{
    char path[0x100];
    char *name;
    MenuEntry *e;
    int result = 0;

    if (g_fe_alt_render_mode == 0) {
        name = "mmnu";
        mouse_set_cursor_type(0);
        fewid_trans_begin_enter();
        if (name != NULL) {
            thrashed_init();
            mouse_load_cursor_images();
            if (g_cached_qfs == NULL) {
                sprintf(path, "%s%s.qfs", main_get_dir_string(0xb), name);
                g_cached_qfs = file_load_with_default_ext(path, 0);
                if (g_cached_qfs == NULL) {
                    sprintf(path, "%s%sfsh", main_get_dir_string(0xb), name);
                    g_cached_qfs = file_load_with_default_ext(path, 0);
                }
            }
            ui_load_textures();
        }
    }
    screen->selected = 100;
    screen->prev_selected = screen->selected;
    g_cached_file = NULL;
    result = 0;
    menu_clear_bit2_for_typed_entries(screen);
    e = ui_find_entry_by_name(screen, "racenow");
    if (e != NULL)
        *(unsigned char *)&e->hdr.flags &= 0x7f;
    menu_refresh_entries(screen, 1);
    if (screen->cb_enter != NULL)
        result = ((screen_cb_t)screen->cb_enter)(screen, screen);
    uibind_call_init_callbacks(screen);
    audio_select_music_by_state(screen->music_state);
    e = ui_find_entry_by_name(screen, "credits");
    if (e != NULL && g_conntype > 1)
        e->hdr.flags |= 1;
    e = ui_find_entry_by_name(screen, "CommPan");
    if (e != NULL && g_conntype < 2)
        *(unsigned char *)&e->hdr.flags |= 0x81;
    e = ui_find_entry_by_name(screen, "racenow");
    if (e != NULL && g_trackmode == 4)
        *(unsigned char *)&e->hdr.flags |= 0x81;
    menu_call_entry_enter_cbs(screen);
    timer_get_delta();
    return result;
}

/* loads a file once and keeps it (freed when another path is requested) */
/* 0x4922c0 */
void *menu_load_cached_file(char *path)
{
    if (g_cached_file != NULL) {
        if (strcmp(path, (&g_cached_name)) == 0)
            return g_cached_file;
        mem_free(g_cached_file);
    }
    g_cached_file = file_load_with_default_ext(path, 0x10);
    strcpy((&g_cached_name), path);
    return g_cached_file;
}

/* the contents of the entry's kind-3 (title) value of the first stacked screen */
/* 0x492330 */
char *menu_get_kind3_value_stack0(void)
{
    int i;

    if (g_menu_screen_stack[0] == NULL)
        return 0;
    for (i = g_menu_screen_stack[0]->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (ENTRY(i)->hdr.kind == 3)
            return *(char **)PSLOT(MenuEntry, ENTRY(i), 0x58);   /* title text (pointer slot) */
    }
    return 0;
}

/* same for the current screen (only checks that a screen stack exists) */
/* 0x4923b0 */
char *menu_get_kind3_value_current(void)
{
    int i;

    if (g_menu_screen_stack[0] == NULL)
        return 0;
    for (i = g_menu_current_screen->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
        if (ENTRY(i)->hdr.kind == 3)
            return *(char **)PSLOT(MenuEntry, ENTRY(i), 0x58);   /* title text (pointer slot) */
    }
    return 0;
}

/* 0x492430 */
char *menu_get_current_screen_name(void)
{
    if (g_menu_current_screen != NULL)
        return g_menu_current_screen->name;
    return NULL;
}

/* 0x492450 */
char *menu_get_current_entry_name_list(void)
{
    MenuScreen *s = g_menu_current_screen;

    if (s == NULL)
        return NULL;
    return PFIELD(MenuEntryHeader, &ENTRY(s->first_entry + s->selected)->hdr, codelink);
}

/* 0x492490 */
MenuScreen *menu_find_screen_by_name(char *name)
{
    int i;

    for (i = 0; i < g_menu_screen_count; i++) {
        if (nfs4_stricmp(name, g_menu_screens[i].name) == 0)
            return &g_menu_screens[i];
    }
    return NULL;
}

/* 0x492500 */
void menu_set_return_target_from_screen(MenuScreen *screen)
{
    g_return_target = screen->name;
}

/* 0x492520 */
void menu_set_return_target(char *name)
{
    g_return_target = name;
}

/* 0x492540 */
void *menu_get_stack_top(void)
{
    return g_menu_screen_stack[0];
}

/* 0x492550 */
MenuScreen *menu_get_current_screen(void)
{
    return g_menu_current_screen;
}

/* pops the top of the screen stack; the popped screen becomes the current one (screen 0 when empty) */
/* 0x492560 */
void menu_pop_screen(void)
{
    MenuScreen *top = g_menu_screen_stack[0];
    int i;

    for (i = 0; i < 19; i++)
        g_menu_screen_stack[i] = g_menu_screen_stack[i + 1];
    if (top == NULL)
        top = &g_menu_screens[0];
    g_menu_current_screen = top;
}

/* pushes a screen on the stack (not the 'ipx' / 'rnethost' screens) */
/* 0x4925b0 */
void menu_push_screen(MenuScreen *screen)
{
    int i;

    if (strcmp(screen->name, "ipx") != 0 && strcmp(screen->name, "rnethost") != 0) {
        for (i = 18; i >= 0; i--)
            g_menu_screen_stack[i + 1] = g_menu_screen_stack[i];
        g_menu_screen_stack[0] = screen;
    }
}

/* 0x492620 */
void menu_push_current_screen(void)
{
    menu_push_screen(g_menu_current_screen);
}

/* fills the screen stack from a NULL-terminated list of names, then pops the top into the current screen */
/* 0x492630 */
void menu_set_screen_stack_from_names(char **names)
{
    int i;
    MenuScreen *s;

    for (i = 0; names[i] != NULL; i++) {
        s = menu_find_screen_by_name(names[i]);
        if (s != NULL)
            g_menu_screen_stack[i] = s;
    }
    menu_pop_screen();
}

/* pushes the current screen, then the named screens (count of them) */
/* 0x492690 */
void menu_push_screens_by_name(int count, ...)
{
    va_list ap;
    char *name;

    menu_push_current_screen();
    va_start(ap, count);
    do {
        name = va_arg(ap, char *);
        count--;
        menu_push_screen(menu_find_screen_by_name(name));
    } while (count != 0);
    va_end(ap);
}

/* callback of the 'really quit?' message box (event 1 = button, 3 = cancel) */
/* 0x4926e0 */
int menu_exit_confirm_cb(int event, unsigned char *done)
{
    int sel;

    if (event == 3) {
        *done = 1;
    } else if (event == 1) {
        sel = ui_get_selected_button();
        if (sel == 0) {
            *done = 1;
            g_quit_confirmed = 1;
            return 10;
        }
        if (event == sel) {
            *done = 1;
            g_quit_confirmed = 0;
            return 2;
        }
        *done = 0;
    } else {
        *done = 0;
    }
    return 2;
}

/* 0x492760 */
void menu_redraw_frame(void)
{
    thrashed_begin_frame();
    menu_draw_entries(g_menu_current_screen);
    if (ui_is_active() != 0)
        ui_update();
    thrashed_end_frame();
}

/* the frontend main loop: runs screens until a result code ends the menu; returns that code */
/* 0x4927b0 */
int menu_run(char *first_screen, char **names)
{
    int running = 1;
    int code = 0;
    int first = 1;
    int rel_dummy = 0;
    char *name = NULL;
    MenuEntry *e = NULL;
    int hover, old_sel, key = 0, keyflag = 1;
    unsigned int k;
    int i;
    int saved;

    g_demo = (strcmp(first_screen, "postgame") == 0);
    g_cached_qfs = NULL;
    text_load(g_lang);
    fe_key_state_init();
    if (DAT_005b8190 != 0 && g_d651c == 2)
        DAT_005b8190 = 0;
    mnuload_load_menu_file(first_screen, 1, 1);
    g_menu_result = 5;
    for (i = 0; i < 20; i++)
        g_menu_screen_stack[i] = NULL;
    if (names != NULL)
        menu_set_screen_stack_from_names(names);
    else
        g_menu_current_screen = &g_menu_screens[0];

    while (running != 0) {
        code = menu_enter_screen(g_menu_current_screen);
        if (first != 0) {
            g_audio_cd_nodrive = 1;
            first = 0;
            menu_select_next_entry(g_menu_current_screen);
            audio_start_music(0x62, g_music_vol, g_demo == 0);
            g_audio_cd_nodrive = 0;
        }
        if (code != 0)
            code = 3;
        g_cursor_enabled = 1;
        racesnd_play_frontend_sfx(0x14, 0x7f);
        while (code == 0) {
            sound_tick();
            menu_sync_car_select_filters();
            code = menu_run_entry_tick_callbacks(g_menu_current_screen);
            if (code == 0 && g_menu_current_screen->cb_event != NULL) {
                code = ((screen_cb_t)g_menu_current_screen->cb_event)(g_menu_current_screen,
                                                                      g_menu_current_screen);
                if (code == 5) {
                    e = ui_find_entry_by_name(g_menu_current_screen, "select");
                    if (e != NULL)
                        name = *(char **)PSLOT(MenuEntry, e, 0x60);
                }
            }
            menu_disable_entries_to_unavailable_screens();
            if (code == 0) {
                thrashed_begin_frame();
                code = menu_draw_entries(g_menu_current_screen);
                if (ui_is_active() != 0)
                    code = ui_update();
                menu_update_mouse_cursor(g_menu_current_screen);
                thrashed_draw_cursor();
                if (g_quit_type == 0)
                    menu_draw_hint_box();
                thrashed_end_frame();
            }
            if (code == 0) {
                hover = menu_pick_hover_entry(g_menu_current_screen);
                if (g_menu_current_screen->selected != (short)hover &&
                    menu_entry_is_selectable(g_menu_current_screen->selected, g_menu_current_screen) != 0) {
                    fewid_pulse_reset();
                    g_menu_current_screen->prev_selected = g_menu_current_screen->selected;
                    menu_clear_hint_text();
                }
                old_sel = g_menu_current_screen->selected;
                if ((short)hover == -1)
                    g_menu_current_screen->selected = 100;
                else
                    g_menu_current_screen->selected = (short)hover;
                if (g_menu_current_screen->selected != old_sel && g_menu_current_screen->selected != 100)
                    menu_set_hint_text(PFIELD(MenuEntryHeader, &ENTRY(g_menu_current_screen->first_entry +
                                             g_menu_current_screen->selected)->hdr, help));
                k = fe_key_poll(1);
                key = (int)k;
                if ((short)key != 0) {
                    keyflag = 1;
                    if (ui_is_active() != 0)
                        code = ui_handle_key((short)key);
                    else
                        code = menu_handle_key(g_menu_current_screen, (short)key);
                }
            }
            saved = g_exit_url_choice;
            if (code == 10 && g_quit_confirmed == 0 && g_exit_url_choice == 0) {
                DAT_00729270 = text_get(0x328);
                DAT_0072927c = text_get(0x2fb);
                DAT_00729280 = text_get(0x2fc);
                ui_show_menu(1, &DAT_00729270, 2, &DAT_0072927c, 0, 1, 0,
                             menu_exit_confirm_cb);
                code = saved;
            }
            if (code == 4 && g_menu_current_screen == &g_menu_screens[0])
                code = 0;
        }
        if (g_cached_file != NULL) {
            mem_free(g_cached_file);
            g_cached_file = NULL;
        }
        g_cursor_enabled = 0;
        g_menu_result = code;
        fe_set_scene_name(g_menu_current_screen->name);
        switch (code) {
        case 4:
            menu_leave_screen(g_menu_current_screen, code);
            while (g_menu_current_screen != &g_menu_screens[0])
                menu_pop_screen();
            break;
        case 5:
            running = 1;
            e = menu_get_current_entry();
            if (e == NULL) {
                code = 0;
            } else if (menu_find_escape_entry(g_menu_current_screen, &rel_dummy) == e) {
                code = 3;
            } else {
                if (e->hdr.kind == 6)
                    name = *(char **)PSLOT(MenuEntry, e, 0x60);
                else
                    name = fewid_get_entry_icon_name(e);
                if (name != NULL && menu_find_screen_by_name(name) != NULL) {
                    menu_push_current_screen();
                    menu_leave_screen(g_menu_current_screen, code);
                    g_menu_current_screen = menu_find_screen_by_name(name);
                }
            }
            break;
        case 6:
        case 7:
            racesnd_play_frontend_sfx(9, 0x7f);
            thrashed_begin_frame();
            menu_draw_entries(g_menu_current_screen);
            g_cursor_enabled = 1;
            mouse_set_cursor_type(1);
            thrashed_draw_cursor();
            thrashed_end_frame();
            g_cursor_enabled = 0;
            menu_leave_screen(g_menu_current_screen, code);
            running = 0;
            break;
        case 9:
            menu_leave_screen(g_menu_current_screen, code);
            if (DAT_0072928c != NULL) {
                if (menu_find_screen_by_name(DAT_0072928c) != NULL)
                    g_menu_current_screen = menu_find_screen_by_name(DAT_0072928c);
                DAT_0072928c = NULL;
            }
            running = 1;
            break;
        case 10:
            menu_leave_screen(g_menu_current_screen, code);
            audio_stop_music_wait_b();
            if (g_audio_cd_open != 0)
                audio_close_cd();
            running = 0;
            break;
        case 11:
            menu_leave_screen(g_menu_current_screen, code);
            running = 0;
            break;
        }
        if (code == 3 || code == 1) {
            if (g_menu_current_screen == &g_menu_screens[0] &&
                strcmp(g_menu_screens[0].name, "setup") != 0) {
                running = 0;
                code = 11;
            } else {
                menu_leave_screen(g_menu_current_screen, code);
                menu_pop_screen();
            }
        } else if (code == 0x12) {
            menu_leave_screen(g_menu_current_screen, 0x12);
            menu_pop_screen();
            if (g_return_target != NULL) {
                while (nfs4_stricmp(g_menu_current_screen->name, g_return_target) != 0)
                    menu_pop_screen();
            }
            g_return_target = NULL;
        }
    }
    for (i = running; i < g_menu_screen_count; i++) {
        mnuload_call_screen_unload_cb(&g_menu_screens[i]);
        menu_call_entry_exit_cbs(&g_menu_screens[i]);
    }
    if (g_cached_qfs != NULL) {
        mem_free(g_cached_qfs);
        g_cached_qfs = NULL;
    }
    fe_nop();
    ui_close();
    audio_stop_music_wait_a();
    (void)keyflag;
    return code;
}

/* resets the stack and enters the pause-menu screens ('mspause' / 'pause' / 'ad') */
/* 0x492e50 */
void menu_start_pause_menu(void)
{
    char *car;
    int i;

    g_pump_result = 0;
    g_cached_qfs = NULL;
    text_load(g_lang);
    for (i = 0; i < 20; i++)
        g_menu_screen_stack[i] = NULL;
    g_menu_result = 5;
    car = (*(char * *)&g_car_ptrs_all);
    if (g_quit_type != 0 && (*(unsigned char *)(car + 0x1f8) & 1) != 0 && *(int *)(car + 0x2ac) == 3) {
        mnuload_load_menu_file("mspause", 1, 1);
    } else {
        car = (*(char * *)&g_car_ptrs_all);
        if (g_quit_type != 0 && (*(unsigned char *)(car + 0x1f8) & 1) != 0 && *(int *)(car + 0x2ac) == 4) {
            mnuload_load_menu_file("mspause", 1, 1);
        } else {
            mnuload_load_menu_file("pause", 1, 1);
            if (g_quit_type != 0)
                mnuload_load_menu_file("ad", 0, 1);
        }
    }
    g_menu_current_screen = &g_menu_screens[0];
    menu_enter_screen(g_menu_current_screen);
    g_cursor_enabled = 1;
}

/* 0x492f30 */
void menu_reenter_root_screen(void)
{
    int i;

    g_pump_result = 0;
    for (i = 0; i < 20; i++)
        g_menu_screen_stack[i] = NULL;
    g_menu_result = 5;
    g_menu_current_screen = &g_menu_screens[0];
    menu_enter_screen(g_menu_current_screen);
    g_cursor_enabled = 1;
}

/* one non-blocking input step; returns 0..7 (PSE_* result) or 1 for 'PSE_CONTINUE' entries */
/* 0x492ff0 */
int menu_step_input(void)
{
    int flag = 1;
    int code = 0;
    unsigned int key = 0;
    char *name = NULL;
    MenuEntry *e = NULL;
    int rel = 0;
    int hover, i;
    MenuScreen *cur;

    if (g_pump_result != 0) {
        code = g_pump_result;
        g_pump_result = 0;
    } else {
        hover = menu_pick_hover_entry(g_menu_current_screen);
        if (g_menu_current_screen->selected != hover &&
            menu_entry_is_selectable(g_menu_current_screen->selected, g_menu_current_screen) != 0)
            g_menu_current_screen->prev_selected = g_menu_current_screen->selected;
        if (hover == -1)
            g_menu_current_screen->selected = 100;
        else
            g_menu_current_screen->selected = (short)hover;
        key = fe_key_poll(1);
        if ((short)key != 0) {
            if (ui_is_active() != 0) {
                code = ui_handle_key((short)key);
            } else {
                code = menu_handle_key(g_menu_current_screen, (short)key);
                if (g_conntype > 1)
                    chatpnl_handle_key((short)key);
            }
        }
    }
    if (code != 0) {
        g_menu_result = code;
        switch (code) {
        case 5:
            name = NULL;
            cur = g_menu_current_screen;
            e = ENTRY(cur->first_entry + cur->selected);
            if (menu_find_escape_entry(cur, &rel) == e) {
                code = 3;
            } else {
                if (e->hdr.kind == 6)
                    name = *(char **)PSLOT(MenuEntry, e, 0x60);
                if (name != NULL) {
                    for (i = 0; i < g_menu_screen_count && strcmp(name, g_menu_screens[i].name) != 0; i++)
                        ;
                    if (i < g_menu_screen_count) {
                        menu_push_current_screen();
                        menu_leave_screen(g_menu_current_screen, code);
                        g_menu_current_screen = &g_menu_screens[i];
                        menu_enter_screen(g_menu_current_screen);
                    } else {
                        code = 3;
                    }
                } else {
                    code = 3;
                }
                flag = 1;
            }
            break;
        case 6:
            menu_leave_screen(g_menu_current_screen, code);
            flag = 0;
            break;
        case 9:
            menu_leave_screen(g_menu_current_screen, code);
            menu_enter_screen(g_menu_current_screen);
            flag = 1;
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 17:
            menu_leave_screen(g_menu_current_screen, code);
            flag = 0;
            break;
        }
        if (code == 3 || code == 1) {
            if (g_menu_current_screen == &g_menu_screens[0]) {
                flag = 0;
            } else {
                menu_leave_screen(g_menu_current_screen, code);
                menu_pop_screen();
                menu_enter_screen(g_menu_current_screen);
            }
        }
    }
    if (flag != 0) {
        code = 0;
        if (g_menu_current_screen->cb_event != NULL)
            ((screen_cb_t)g_menu_current_screen->cb_event)(g_menu_current_screen, g_menu_current_screen);
        return code;
    }
    switch (code) {
    case 10: return 5;
    case 11: return 4;
    case 12: return 3;
    case 13: return 6;
    case 14: return 2;
    case 15: return 1;
    case 17: return 7;
    default:
        e = ENTRY(g_menu_current_screen->first_entry + g_menu_current_screen->selected);
        if (PFIELD(MenuEntryHeader, &e->hdr, codelink) != NULL) {
            if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "PSE_CONTINUE") != 0)
                return 1;
            return 0;
        }
        return 0;
    }
}

/* per-frame draw of the menu in the pause/step mode; stores the result for the next menu_step_input */
/* 0x4933c0 */
int menu_pump_frame(void)
{
    int result = 0;

    ovlpanel_draw_bevel_frame();
    result = menu_draw_entries(g_menu_current_screen);
    chatpnl_draw(0, 0, 0);
    if (ui_is_active() != 0)
        result = ui_update();
    font_flush_queued_text();
    render_draw_window_quad();
    menu_update_mouse_cursor(g_menu_current_screen);
    g_pump_result = result;
    return result;
}

/* 0x493420 */
void menu_close_dialog(void)
{
    ui_close();
}

/* ---- menu_sync_car_select_filters: per-frame sync of the car-select list filters with the race setup ---- */

/* 0x493490 */
void menu_sync_car_select_filters(void)
{
    int nplayers = 0;
    int i, v, a, b;
    unsigned int m, lo;
    CdbCar rec;
    const char *name;

    fewid_trans_update();
    if (g_demo != 0)
        return;
    if (g_s_prev_d00 == -1) {
        g_s_prev_d00 = g_opt_d00;
        g_s_prev_d04 = g_opt_d04;
    }
    if (g_s_prev_bf4 == -1)
        g_s_prev_bf4 = g_trackmode;
    switch ((unsigned int)g_conntype) {
    case 0: nplayers = 1; break;
    case 1:
    case 2:
    case 3: nplayers = 2; break;
    case 4: nplayers = g_session_slot_word; break;
    default: break;                 /* the original reads an uninitialised local here (mode is always 0..4) */
    }
    for (i = 0; i <= 7; i++)
        (&g_s_slot_tbl)[i] = 1;
    for (i = 9 - nplayers; i <= 7; i++)
        (&g_s_slot_tbl)[i] = 0;
    v = g_opt_d00;
    if (v < 0)
        v = 0;
    else if (8 - nplayers < v)
        v = 8 - nplayers;
    g_opt_d00 = v;
    DAT_007c3cd8 = (g_audio_game_track == 0);
    if (g_audio_out_mode == 1)
        g_audio_flag_c04 = 0;
    else if (g_audio_out_mode == 0)
        g_audio_flag_c04 = 1;
    if (g_opt_d00 != g_s_prev_d00) {
        g_s_prev_d00 = g_opt_d00;
        if ((unsigned int)g_opt_d00 == 0) {
            if (g_opt_d04 != 0) {
                g_s_prev_d04 = 0;
                g_opt_d04 = 0;
            }
        } else if (g_opt_d00 == 1) {
            if (g_opt_d04 == 0) {
                g_s_prev_d04 = 5;
                g_opt_d04 = 5;
            }
        } else if (g_opt_d04 == 0) {
            g_s_prev_d04 = 1;
            g_opt_d04 = 1;
        }
    } else if (g_opt_d04 != g_s_prev_d04) {
        g_s_prev_d04 = g_opt_d04;
        switch ((unsigned int)g_opt_d04) {
        case 0:
            if (g_conntype == 4 && g_d651c == 2) {
                g_s_prev_d00 = 7;
                g_opt_d00 = 7;
            } else {
                g_s_prev_d00 = 0;
                g_opt_d00 = 0;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            if (g_opt_d00 == 0) {
                g_s_prev_d00 = 7;
                g_opt_d00 = 7;
            }
            break;
        default:
            if (g_opt_d00 == 0) {
                g_s_prev_d00 = 1;
                g_opt_d00 = 1;
            }
            break;
        }
    }
    if (g_trackmode != g_s_prev_bf4)
        g_s_prev_bf4 = g_trackmode;
    cardb_apply_list_filter(7, 0);
    cardb_apply_list_filter(0x10001, 1);
    cardb_apply_list_filter(0xb, 1);
    if (g_conntype >= 2) {
        if (g_trackmode == 1 || g_trackmode == 2) {
            if (g_opt_d38 == 4)
                g_opt_d38 = 0;
            DAT_005b47c2 = 0;
        } else {
            DAT_005b47c2 = 1;
        }
        cardb_apply_list_filter(0x100001, 1);
        switch ((unsigned int)g_opt_d38) {
        case 0: cardb_apply_list_filter(0x1ce3, 1); break;
        case 1: cardb_apply_list_filter(0x1ad3, 1); break;
        case 2: cardb_apply_list_filter(0x16b3, 1); break;
        case 3: cardb_apply_list_filter(0xe73, 1); break;
        default: break;
        }
    }
    switch ((unsigned int)g_trackmode) {
    case 0:
        cardb_apply_list_filter(0x10002, 1);
        break;
    case 1:
    case 2:
        cardb_apply_list_filter(0x10002, 1);
        g_opt_d0c = 0;
        g_opt_d00 = 7;
        cardb_apply_list_filter(0x2101, 1);
        switch ((unsigned int)(g_opt_d04 - 1)) {
        case 0: cardb_apply_list_filter(0xe2, 1); break;
        case 1: cardb_apply_list_filter(0xd2, 1); break;
        case 2: cardb_apply_list_filter(0xb2, 1); break;
        case 3: cardb_apply_list_filter(0x72, 1); break;
        default: break;
        }
        break;
    case 3:
        cardb_apply_list_filter(0x8003, 1);
        if (g_conntype <= 1)
            g_opt_d04 = cardb_get_class(g_cur_caridx) + 1;
        break;
    case 4:
        cardb_apply_list_filter(0x10003, 1);
        cardb_apply_list_filter(0x2000002, 1);
        career_select_current_event();
        break;
    default:
        break;
    }
    name = menu_get_current_screen_name();
    if (strcmp(name, "showcase") == 0) {
        cardb_apply_list_filter(6, 1);
        cardb_apply_list_filter(0x200002, 1);
    } else if (strcmp(menu_get_current_screen_name(), "interior") == 0) {
        cardb_apply_list_filter(6, 1);
        cardb_apply_list_filter(0x1000002, 1);
    } else if (strcmp(menu_get_current_screen_name(), "history") == 0) {
        cardb_apply_list_filter(6, 1);
        cardb_apply_list_filter(0xa00002, 1);
    } else if (strcmp(menu_get_current_screen_name(), "compare") == 0 ||
               strcmp(menu_get_current_screen_name(), "compare") == 0 ||
               strcmp(menu_get_current_screen_name(), "Cr_show") == 0) {
        cardb_apply_list_filter(6, 1);
        cardb_apply_list_filter(0x1000a, 1);
    }
    switch ((unsigned int)g_trackmode) {
    case 1:
        v = raceres_map_value_a((g_conntype > 1) ? 2 : 4);
        g_opt_ce8 = (short)v;
        g_track = *(int *)((char *)&g_ko_tab_a + g_opt_c9c * 0xa8);
        break;
    case 2:
        v = raceres_map_value_a(2);
        g_opt_ce8 = (short)v;
        g_track = *(int *)((char *)&g_ko_tab_b + g_opt_c9c * 0xc4);
        break;
    default:
        break;
    }
    g_lap_count = (short)raceres_map_value_b(*(short *)((char *)&g_opt_ce8));
    for (i = 0; i < 0x13; i++) {
        if (((1 << (i & 0xff)) &g_s_mask_4810) != 0)
            ui_list_enable_slot(i);
        else if (i >= 7 && i <= 0x12)
            ui_list_disable_slot(i);
    }
    if (g_trackmode == 3) {
        ui_list_disable_slot(7);
        ui_list_disable_slot(8);
        ui_list_disable_slot(9);
        if (g_conntype == 0) {
            for (i = g_conntype; i < 0x13; i++) {
                m = 1u << (i & 0xff);
                lo = m & 0x7f;
                if (((&g_s_mask_4824)[g_pursuit] & m) != 0)
                    a = 2;
                else
                    a = (lo != 0) ? 1 : 0;
                if ((m & (&g_s_mask_4818)[g_pursuit]) != 0)
                    b = 2;
                else
                    b = (lo != 0) ? 1 : 0;
                ui_list_set_pair(i, (unsigned short)a, (unsigned short)b);
            }
        }
    }
    if (g_trackmode == 4) {
        if (g_s_prev_cdc != g_cur_carid) {
            if (cdb_find_car(0, &g_cur_carid, 0, &rec) != 0)
                g_s_val_b4c = *(int *)((char *)&rec + 0x8c);
        } else if (g_s_val_b4c != g_s_prev_b4c) {
            if (cdb_find_car(0, &g_cur_carid, 0, &rec) != 0) {
                *(int *)((char *)&rec + 0x8c) = g_s_val_b4c;
                cdb_put_car(&rec);
            }
        }
        g_s_prev_cdc = g_cur_carid;
    } else {
        if (g_cur_caridx != g_s_prev_b40)
            g_s_val_b4c = cardb_get_user_value_a(g_cur_caridx, 0);
        else if (g_s_val_b4c != g_s_prev_b4c)
            cardb_set_user_value_a(g_cur_caridx, 0, (short)g_s_val_b4c);
        if (g_s_carsel2 != g_s_prev_b94)
            g_s_val_ba0 = cardb_get_user_value_a(g_s_carsel2, 1);
        else if (g_s_val_ba0 != g_s_prev_ba0)
            cardb_set_user_value_a(g_s_carsel2, 1, (short)g_s_val_ba0);
    }
    g_s_prev_d00 = g_opt_d00;
    g_s_prev_d04 = g_opt_d04;
    g_s_prev_bf4 = g_trackmode;
    g_s_prev_b94 = g_s_carsel2;
    g_s_prev_b40 = g_cur_caridx;
    g_s_prev_b4c = g_s_val_b4c;
    g_s_prev_ba0 = g_s_val_ba0;
}

/* ---- the menu panel widget (entry kind 0x28): an embedded sub-screen with optional slide on/off ---- */
#define PANEL_SUB(e)       (*(MenuScreen **)PSLOT(MenuEntry, e, 0x78))
#define PANEL_VIS(e)       (*(short **)PSLOT(MenuEntry, e, 0x7c))
#define PANEL_TRANS(e)     (*(int **)PSLOT(MenuEntry, e, 0x84))
#define PANEL_KIND(e)      (*(short *)((char *)(e) + 0x58))
#define PANEL_SLIDES(e)    (*(short *)((char *)(e) + 0x68))
#define PANEL_W(e)         (*(short *)((char *)(e) + 0x64))
#define PANEL_H(e)         (*(short *)((char *)(e) + 0x66))
#define PANEL_SLIDE_X(e)   (*(short *)((char *)(e) + 0x6a))
#define PANEL_SLIDE_Y(e)   (*(short *)((char *)(e) + 0x6c))
#define PANEL_BTN_TOP(e)   (*(short *)((char *)(e) + 0x6e))
#define PANEL_BTN_LEFT(e)  (*(short *)((char *)(e) + 0x70))
#define PANEL_BTN_W(e)     (*(short *)((char *)(e) + 0x72))
#define PANEL_BTN_H(e)     (*(short *)((char *)(e) + 0x74))

/* 0x493ce0 */
void menu_panel_refresh(MenuEntryMenuPanel *entry)
{
    MenuScreen *sub = PANEL_SUB(entry);

    sub->selected = 100;
    PANEL_SUB(entry)->prev_selected = sub->selected;
    if ((entry->hdr.flags & 1) == 0) {
        menu_clear_bit2_for_typed_entries(PANEL_SUB(entry));
        menu_refresh_entries(PANEL_SUB(entry), 0);
        if (PANEL_SUB(entry)->cb_enter != NULL)
            ((screen_cb_t)PANEL_SUB(entry)->cb_enter)(PANEL_SUB(entry), PANEL_SUB(entry));
        if (PANEL_KIND(entry) == 1) {
            entry->hdr.x = g_ev_panel_x;
            entry->hdr.y = g_ev_panel_y;
        }
        uibind_call_init_callbacks(PANEL_SUB(entry));
        menu_call_entry_enter_cbs(PANEL_SUB(entry));
    }
}

/* 0x493d90 */
MenuEntryMenuPanel *menu_panel_cleanup(MenuEntryMenuPanel *entry)
{
    if ((entry->hdr.flags & 1) == 0) {
        if (PANEL_SUB(entry)->cb_leave != NULL)
            ((screen_cb_t)PANEL_SUB(entry)->cb_leave)(PANEL_SUB(entry), PANEL_SUB(entry));
        menu_call_entry_cleanup_cbs(PANEL_SUB(entry));
    }
    return entry;
}

/* finds (or loads) the sub-screen named in the entry and sets up the slide state */
/* 0x493de0 */
MenuEntryMenuPanel *menu_panel_init(MenuEntryMenuPanel *entry)
{
    if (PANEL_SUB(entry) == NULL) {
        PANEL_SUB(entry) = menu_find_screen_by_name((char *)entry + 0x5a);
        if (PANEL_SUB(entry) == NULL) {
            mnuload_load_menu_file((char *)entry + 0x5a, 0, 0);
            PANEL_SUB(entry) = menu_find_screen_by_name((char *)entry + 0x5a);
            PANEL_SUB(entry)->parent_panel = (MenuEntry *)entry;
            entry->hdr.x = PANEL_SLIDE_X(entry);
            entry->hdr.y = PANEL_SLIDE_Y(entry);
            PANEL_SUB(entry)->offset_x = 0;
            PANEL_SUB(entry)->offset_y = 0;
            mnuload_call_screen_load_cb(PANEL_SUB(entry));
            menu_init_entries(PANEL_SUB(entry), 0);
        }
        if (PANEL_SLIDES(entry) != 0) {
            PANEL_SUB(entry)->offset_x = PANEL_SLIDE_X(entry);
            PANEL_SUB(entry)->offset_y = PANEL_SLIDE_Y(entry);
            PANEL_VIS(entry) = (short *)((char *)entry + 0x80);
            PANEL_TRANS(entry) = (int *)((char *)entry + 0x88);
            if (PANEL_KIND(entry) != 0) {
                if ((unsigned short)PANEL_KIND(entry) < 2) {
                    entry->hdr.x = g_ev_panel_x;
                    entry->hdr.y = g_ev_panel_y;
                    PANEL_VIS(entry) = &g_slide_flag;
                    PANEL_TRANS(entry) = &g_slide_anim;
                } else if (PANEL_KIND(entry) == 2) {
                    chatpnl_init_geom_a(entry);
                }
            }
        }
        *PANEL_VIS(entry) = 0;
    }
    return entry;
}

/* 0x493f60 */
void menu_panel_exit(MenuEntryMenuPanel *entry)
{
    if (PANEL_KIND(entry) != 1 || (entry->hdr.flags & 1) == 0) {
        mnuload_call_screen_unload_cb(PANEL_SUB(entry));
        menu_call_entry_exit_cbs(PANEL_SUB(entry));
    }
}

/* draws the panel frame (kind 1 = slide panel, 2 = chat panel), its entries and the hint box */
/* 0x493fb0 */
int menu_panel_draw(MenuEntryMenuPanel *entry, int arg)
{
    int alpha = 0xff;

    if (arg == 0 && PANEL_SUB(entry) != NULL) {
        PANEL_SUB(entry)->selected = 100;
        PANEL_SUB(entry)->prev_selected = 100;
    }
    if ((entry->hdr.flags & 0x80) == 0) {
        if ((entry->hdr.flags & 1) != 0 || menu_is_editing_text() != 0)
            alpha = 0x66;
        if (PANEL_KIND(entry) != 0) {
            if ((unsigned short)PANEL_KIND(entry) < 2)
                evpanel_draw_slide_panel(entry, arg, alpha);
            else if (PANEL_KIND(entry) == 2)
                chatpnl_draw(entry, arg, alpha);
        }
        if (PANEL_SLIDES(entry) == 0 || *PANEL_VIS(entry) != 0 || *PANEL_TRANS(entry) != 0)
            menu_draw_entries_offset(PANEL_SUB(entry), f32(0x3f7fff00), f32(0x37800080), arg);
        menu_draw_hint_box();
    }
    return 0;
}

/* key handler of the panel: toggles the slide state, forwards keys to the sub-screen's selected entry */
/* 0x4940b0 */
int menu_panel_key(MenuEntryMenuPanel *entry_, MenuScreen *a, unsigned short key)
{
    (void)a;   /* spilled by the original, never read */
    MenuEntry *e = (MenuEntry *)entry_;
    MenuScreen *sub;
    MenuEntry *ent;
    short r[4];
    int result = 0;

    if ((e->hdr.flags & 1) != 0)
        return result;
    if (PANEL_KIND(e) == 2 && mouse_point_in_xywh(e->hdr.x, e->hdr.y, PANEL_W(e), PANEL_H(e)) != 0)
        chatpnl_handle_key((short)key);
    sub = PANEL_SUB(e);
    if (sub->selected != 100 && (ENTRY(sub->first_entry + sub->selected)->hdr.flags & 0x20) != 0) {
        ent = ENTRY(sub->first_entry + sub->selected);
        if (PFIELD(MenuEntryHeader, &ent->hdr, cb_key) != NULL)
            result = ((entry_key_cb_t)PFIELD(MenuEntryHeader, &ent->hdr, cb_key))(ent, PANEL_SUB(e), (short)key);
        return result;
    }
    if (key == 0xd && PANEL_SLIDES(e) != 0 &&
        mouse_point_in_packed_rect((short *)((char *)e + 0x6e)) != 0) {
        *PANEL_VIS(e) = (*PANEL_VIS(e) == 0);
        *PANEL_TRANS(e) = 1;
        return result;
    }
    if (key == 0x1b && PANEL_SLIDES(e) != 0 && *PANEL_VIS(e) != 0) {
        *PANEL_VIS(e) = (*PANEL_VIS(e) == 0);
        *PANEL_TRANS(e) = 1;
        return 2;
    }
    if (PANEL_KIND(e) != 2) {
        r[1] = e->hdr.x;
        r[0] = e->hdr.y;
        r[2] = PANEL_W(e);
        r[3] = PANEL_H(e);
        if (*PANEL_VIS(e) != 0 && mouse_point_in_packed_rect((short *)((char *)e + 0x6e)) == 0 &&
            mouse_point_in_packed_rect(r) == 0) {
            *PANEL_VIS(e) = (*PANEL_VIS(e) == 0);
            *PANEL_TRANS(e) = 1;
            return result;
        }
    }
    if (PANEL_SLIDES(e) != 0 && *PANEL_VIS(e) == 0)
        return result;
    sub = PANEL_SUB(e);
    if (sub->selected != 100) {
        ent = ENTRY(sub->first_entry + sub->selected);
        if (PFIELD(MenuEntryHeader, &ent->hdr, cb_key) != NULL)
            result = ((entry_key_cb_t)PFIELD(MenuEntryHeader, &ent->hdr, cb_key))(ent, PANEL_SUB(e), (short)key);
        if (result != 0)
            return result;
        if ((ent->hdr.flags & 0x20) != 0)
            return 2;
    }
    if (PANEL_SLIDES(e) != 0 && *PANEL_VIS(e) == 0)
        return result;
    result = 2;
    if (key == 0x4800 || key == 0x4b00) {
        racesnd_play_frontend_sfx(0x24, 0x7f);
        menu_select_prev_entry(PANEL_SUB(e));
    } else if (key == 0x4d00 || key == 0x5000) {
        racesnd_play_frontend_sfx(0x24, 0x7f);
        menu_select_next_entry(PANEL_SUB(e));
    }
    return result;
}

/* computes the panel's hit rectangle and shifts the sub-screen entries' rectangles by the panel position */
/* 0x4943e0 */
int menu_panel_layout(MenuEntryMenuPanel *entry)
{
    short i;

    if ((entry->hdr.flags & 1) == 0) {
        if (PANEL_KIND(entry) == 1) {
            PANEL_BTN_LEFT(entry) = (short)(entry->hdr.x + PANEL_W(entry) - PANEL_BTN_W(entry));
            PANEL_BTN_TOP(entry) = (short)(entry->hdr.y - PANEL_BTN_H(entry));
        } else {
            PANEL_BTN_LEFT(entry) = (short)(entry->hdr.x - PANEL_SLIDE_X(entry) + 0xcf);
        }
        if (PANEL_SLIDES(entry) != 0 && *PANEL_VIS(entry) == 0) {
            entry->hdr.rect_x = PANEL_BTN_LEFT(entry);
            entry->hdr.rect_y = PANEL_BTN_TOP(entry);
            entry->hdr.rect_w = PANEL_BTN_W(entry);
            entry->hdr.rect_h = PANEL_BTN_H(entry);
        } else if (PANEL_KIND(entry) != 0) {
            if ((unsigned short)PANEL_KIND(entry) < 2) {
                entry->hdr.rect_x = 0;
                entry->hdr.rect_y = 0;
                entry->hdr.rect_w = 0x280;
                entry->hdr.rect_h = 0x1e0;
            } else if (PANEL_KIND(entry) == 2) {
                entry->hdr.rect_x = entry->hdr.x;
                entry->hdr.rect_y = entry->hdr.y;
                entry->hdr.rect_w = PANEL_W(entry);
                entry->hdr.rect_h = PANEL_H(entry);
            }
        }
        menu_call_entry_enter_cbs(PANEL_SUB(entry));
        for (i = PANEL_SUB(entry)->first_entry; ENTRY(i)->hdr.kind != 0; i++) {
            ENTRY(i)->hdr.rect_x += entry->hdr.x;
            ENTRY(i)->hdr.rect_y += entry->hdr.y;
        }
    }
    return 0;
}

/* takes the (unused) entry in EAX, returns 0 */
/* 0x4945b0 */
int menu_stub_return_0(MenuEntry *entry)
{
    (void)entry;
    return 0;
}

/* per-frame update of the panel: enable flags, slide animation, sub-screen event callback, hover selection */
/* 0x4945e0 */
int menu_panel_update(MenuEntryMenuPanel *entry, int a, float *b)
{
    MenuScreen *sub;
    int result = 0;
    int hover, old_sel;

    (void)b;
    if (PANEL_KIND(entry) == 1) {
        *(unsigned char *)&entry->hdr.flags &= 0x7e;
        if ((g_menu_current_screen->flags & 4) != 0 || g_trackmode != 4)
            *(unsigned char *)&entry->hdr.flags |= 0x81;
    }
    if (PANEL_KIND(entry) == 2) {
        *(unsigned char *)&entry->hdr.flags &= 0x7e;
        if (g_d6518 == 0)
            *(unsigned char *)&entry->hdr.flags |= 0x81;
    }
    if (PANEL_SLIDES(entry) != 0) {
        if (fewid_trans_is_leave() != 0 && *PANEL_TRANS(entry) == 0 && *PANEL_VIS(entry) != 0) {
            *PANEL_VIS(entry) = 0;
            *PANEL_TRANS(entry) = 1;
        }
        if (PANEL_KIND(entry) != 0) {
            if ((unsigned short)PANEL_KIND(entry) < 2)
                evpanel_slide_update(entry);
            else if (PANEL_KIND(entry) == 2)
                chatpnl_calc_anim_phase(entry);
        }
        PANEL_SUB(entry)->offset_x = entry->hdr.x;
        PANEL_SUB(entry)->offset_y = entry->hdr.y;
    }
    if (fewid_trans_is_idle() != 0 && (entry->hdr.flags & 1) == 0 && PANEL_SUB(entry)->cb_event != NULL)
        result = ((screen_cb_t)PANEL_SUB(entry)->cb_event)(g_menu_current_screen, PANEL_SUB(entry));
    *(unsigned char *)&entry->hdr.flags &= 0xdf;
    sub = PANEL_SUB(entry);
    if (sub->selected != 100)
        entry->hdr.flags |= ENTRY(sub->first_entry + sub->selected)->hdr.flags & 0x20;
    g_panel_arg = a;
    menu_panel_layout(entry);
    if (PANEL_SLIDES(entry) == 0 || *PANEL_VIS(entry) != 0) {
        sub = PANEL_SUB(entry);
        hover = (short)menu_pick_hover_entry(sub);
        old_sel = sub->selected;
        if (sub->selected != hover && menu_entry_is_selectable(sub->selected, sub) != 0) {
            fewid_pulse_reset();
            PANEL_SUB(entry)->prev_selected = PANEL_SUB(entry)->selected;
            menu_clear_hint_text();
        }
        if (hover == -1)
            PANEL_SUB(entry)->selected = 100;
        else
            PANEL_SUB(entry)->selected = (short)hover;
        sub = PANEL_SUB(entry);
        if (sub->selected != old_sel && sub->selected != 100)
            menu_set_hint_text(PFIELD(MenuEntryHeader, &ENTRY(sub->first_entry + sub->selected)->hdr, help));
    }
    return result;
}
