/* seg169: dropdown list widget (drawing, keyboard handling, init, menu button layout) and unused helpers. */
#include "nfs4.h"

/* The widget is a raw record; S(off) is the short at that offset.
   Fields used: +0x1c multgrid name, +0x24/+0x26 y, +0x28 x, +0x2c row height, +0x58 change callback,
   +0x60 flag, +0x64 cell width, +0x7a selected index, +0x7c max visible, +0x7e visible count,
   +0x80 first visible, +0x82 last visible. */
#define S(off) (*(short *)(w + (off)))
/* the widget is a MenuEntry (family MenuEntry): its pointer slots by PSLOT (spec R09b) */
#define LISTNAME(w) (*(char **)PSLOT(MenuEntry, w, 0x1c))   /* header: multgrid list name */


/* clamp an index to 0..count-1 (the upper bound wins when count is 0) */
static int clamp_index(int v, int count)
{
    if (v < 0)
        return 0;
    if (v > count - 1)
        return count - 1;
    return v;
}

/* column of the mouse inside a row of cells of width b starting at a, or -1 */
/* 0x52e5a0 */
int font_unused_mouse_cell_index(int a, int b)
{
    if (cl_mouse_x < a)
        return -1;
    return (cl_mouse_x - a - 1) / b;
}

/* draw the dropdown as a horizontal row of cells, update scroll window from the mouse */
/* 0x52e5e0 */
int font_draw_dropdown_list(void *widget, int active)
{
    char *w = (char *)widget;
    short *flags;
    unsigned int *colors;
    short *list;
    int *list_out;
    int tmp, count, mc, v, i, x0, old, enabled;
    unsigned int color, tc, c2;

    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    flags = (short *)ui_multgrid_get_ptr(LISTNAME(w));
    colors = (unsigned int *)ui_multgrid_get_value(LISTNAME(w));
    list = (short *)ui_multgrid_get_list(LISTNAME(w), &list_out);
    if (list == NULL)
        return 0;
    if (list_out == NULL) {
        tmp = S(0x7a);
        list_out = &tmp;
    }
    S(0x7a) = *(short *)list_out;
    g_dropdown_prev = S(0x7a);
    if (S(0x60) != 0)
        *(unsigned char *)(w + 8) |= 0x20;
    else
        *(unsigned char *)(w + 8) &= 0xdf;
    count = ui_multgrid_count_entries(LISTNAME(w));
    v = S(0x7c);
    if (v > count)
        v = count;
    S(0x7e) = (short)v;
    mc = font_unused_mouse_cell_index(S(0x28), S(0x64));
    if (mc < 0 || S(0x7e) <= mc) {
        int tick = g_ticks;
        if (g_dropdown_tick + 0x10 < tick) {
            old = S(0x80);
            g_dropdown_tick = tick;
            if (mc < 0) {
                S(0x80) = (short)clamp_index(S(0x80) - 1, count);
                S(0x82) = (short)(S(0x80) + S(0x7e) - 1);
            } else if (S(0x7e) <= mc) {
                S(0x82) = (short)clamp_index(S(0x82) + 1, count);
                S(0x80) = (short)(S(0x82) - (S(0x7e) - 1));
            }
            if (S(0x80) != old)
                racesnd_play_frontend_sfx(0x24, 0x7f);
        }
    } else {
        if (mouse_point_in_packed_rect((short *)(w + 0x26)) != 0
            && mc + S(0x80) != S(0x7a)
            && (flags == NULL || flags[S(0x80) + mc] != 0)) {
            S(0x7a) = (short)(mc + S(0x80));
            S(0x7a) = (short)clamp_index(S(0x7a), count);
        }
    }
    if (S(0x80) > S(0x7a))
        S(0x7a) = S(0x80);
    if (S(0x82) < S(0x7a))
        S(0x7a) = S(0x82);
    x0 = S(0x28);
    for (i = S(0x80); list[i] != 0 && S(0x82) >= i; i++) {
        char *text = text_get((int)list[i]);

        enabled = 1;
        color = 0xff34f9d5;
        if (flags != NULL)
            enabled = (int)flags[i];
        if (colors != NULL)
            color = colors[i];
        color |= 0xff000000;
        screen_set_clip_rect(x0, 0, x0 + S(0x64), 0x1e0);
        if (active != 0 && S(0x7a) == i)
            color = 0xffffffff;
        v = active != 0 ? g_dropdown_prev : S(0x7a);
        if (v == i && enabled != 0) {
            tc = color;
            thrashed_draw_beveled_rect(x0, S(0x26), S(0x64), S(0x2c) - 3,
                                       0xd8000008, 0xd8000008, 0xd8000008, 0xd8000008);
            fe_draw_text_truncated(text, x0 + S(0x64) / 2, S(0x26), 0, 5, tc, S(0x64));
        } else {
            c2 = enabled != 0 ? color : 0xff908080;
            if (S(0x7a) != i)
                c2 = (c2 & 0xffffff) | 0x66000000;
            if (enabled != 0) {
                thrashed_draw_line(x0, S(0x26) - 1, x0, S(0x26) + (S(0x2c) - 3), 0xff727eb3, 0xff000000);
                thrashed_draw_line(S(0x64) + x0, S(0x26) - 1, x0 + S(0x64), (S(0x2c) - 3) + S(0x26),
                                   0xff727eb3, 0xff000000);
                thrashed_draw_line(x0, S(0x26) - 1, x0 + S(0x64), S(0x26) - 1, 0xff727eb3, 0xff727eb3);
                thrashed_draw_line(x0, (S(0x2c) - 3) + S(0x26), x0 + S(0x64), (S(0x2c) - 3) + S(0x26),
                                   0xff000000, 0xff000000);
                fe_draw_text_truncated(text, x0 + S(0x64) / 2, S(0x26), 0, 2, c2, S(0x64));
            }
        }
        if (active != 0 && S(0x7a) == i && enabled != 0)
            thrashed_draw_rect_outline(x0 + 1, S(0x26) + 1, S(0x64) - 2, S(0x2c) - 5, color);
        screen_set_clip_rect(0, 0, 0x280, 0x1e0);
        x0 += S(0x64);
    }
    return 0;
}

/* 0x52ec10 */
int font_unused_return_zero(int a)
{
    (void)a;
    return 0;
}

/* 0x52ec20 */
int font_unused_identity(int a)
{
    return a;
}

/* default limits, scroll window, load the 12 widget images */
/* 0x52ec40 */
void font_init_dropdown_list(void *widget)
{
    char *w = (char *)widget;
    int *list_out;
    void *list;

    if (S(0x7c) == 0)
        S(0x7c) = 2000;
    S(0x60) = 0;
    list = ui_multgrid_get_list(LISTNAME(w), &list_out);
    if (list != NULL && list_out != NULL) {
        S(0x7a) = *(short *)list_out;
        g_dropdown_prev = S(0x7a);
    }
    S(0x80) = S(0x7a);
    S(0x82) = (short)(S(0x7c) - 1);
    S(0x6a) = 0;
    S(0x66) = (short)thrashed_find_or_load_image("B_pu");
    S(0x68) = (short)thrashed_find_or_load_image("bpuh");
    S(0x6c) = (short)thrashed_find_or_load_image("but5");
    S(0x6a) = (short)thrashed_find_or_load_image("cgl2");
    S(0x6e) = (short)thrashed_find_or_load_image("32bi");
    S(0x78) = (short)thrashed_find_or_load_image("dda3");
    S(0x70) = (short)thrashed_find_or_load_image("uda1");
    S(0x72) = (short)thrashed_find_or_load_image("dda1");
    S(0x74) = (short)thrashed_find_or_load_image("uda2");
    S(0x76) = (short)thrashed_find_or_load_image("dda2");
    S(0x84) = (short)thrashed_find_or_load_image("weel");
    S(0x86) = (short)thrashed_find_or_load_image("badg");
}

typedef void (*DropdownCb)(void *, void *);

/* keyboard: Enter/Esc close (2), PgUp/PgDn/Left/Right move the selection; moves the mouse to the
   selected cell. Returns 2 when the key was handled, 0 otherwise. */
/* 0x52edb0 */
int font_dropdown_handle_key(void *widget, int unused, int key)
{
    char *w = (char *)widget;
    int *list_out;
    short *list, *flags;
    int tmp, old, count, v, result = 0, mx, my;

    (void)unused;

    list = (short *)ui_multgrid_get_list(LISTNAME(w), &list_out);
    flags = (short *)ui_multgrid_get_ptr(LISTNAME(w));
    if (list == NULL)
        return 0;
    if (list_out == NULL) {
        tmp = S(0x7a);
        list_out = &tmp;
    }
    old = *list_out;
    count = ui_multgrid_count_entries(LISTNAME(w));
    v = S(0x7c);
    if (v > count)
        v = count;
    S(0x7e) = (short)v;

    switch ((unsigned short)key) {
    case 0x000d:    /* Enter */
        if (mouse_point_in_packed_rect((short *)(w + 0x26)) != 0) {
            if (flags != NULL && flags[S(0x7a)] == 0)
                break;
            result = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            *list_out = S(0x7a);
            old = g_dropdown_prev;
            font_layout_menu_buttons(widget);
        } else {
            result = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            font_layout_menu_buttons(widget);
        }
        break;
    case 0x001b:    /* Esc */
        result = 2;
        racesnd_play_frontend_sfx(0x25, 0x7f);
        font_layout_menu_buttons(widget);
        break;
    case 0x4900:    /* PgUp */
        result = 2;
        S(0x7a) -= S(0x7e);
        S(0x7a) = (short)clamp_index(S(0x7a), count);
        if (S(0x7a) < S(0x80)) {
            S(0x80) -= S(0x7e);
            S(0x80) = (short)clamp_index(S(0x80), count);
            S(0x82) = (short)(S(0x80) + S(0x7e) - 1);
        }
        mx = S(0x28) + (S(0x7a) - S(0x80)) * S(0x64) + S(0x2a) / 2;
        my = S(0x26) + 8;
        mouse_set_position(widget, mx, my);
        break;
    case 0x5100:    /* PgDn */
        result = 2;
        S(0x7a) += S(0x7e);
        S(0x7a) = (short)clamp_index(S(0x7a), count);
        if (S(0x7a) > S(0x82)) {
            S(0x82) += S(0x7e);
            S(0x82) = (short)clamp_index(S(0x82), count);
            S(0x80) = (short)(S(0x82) - (S(0x7e) - 1));
            S(0x80) = (short)clamp_index(S(0x80), count);
        }
        mx = S(0x28) + (S(0x7a) - S(0x80)) * S(0x64) + S(0x2a) / 2;
        my = S(0x26) + 8;
        mouse_set_position(widget, mx, my);
        break;
    case 0x4b00:    /* Left */
        result = 2;
        S(0x7a)--;
        S(0x7a) = (short)clamp_index(S(0x7a), count);
        if (S(0x7a) < S(0x80)) {
            S(0x82)--;
            S(0x80)--;
        }
        mx = S(0x28) + (S(0x7a) - S(0x80)) * S(0x64) + S(0x2a) / 2;
        my = S(0x26) + 8;
        mouse_set_position(widget, mx, my);
        break;
    case 0x4d00:    /* Right */
        result = 2;
        S(0x7a)++;
        S(0x7a) = (short)clamp_index(S(0x7a), count);
        if (S(0x7a) > S(0x82)) {
            S(0x82)++;
            S(0x80)++;
        }
        mx = S(0x28) + (S(0x7a) - S(0x80)) * S(0x64) + S(0x2a) / 2;
        my = S(0x26) + 8;
        mouse_set_position(widget, mx, my);
        break;
    default:
        break;
    }
    if (old != *list_out && *(DropdownCb *)PSLOT(MenuEntry, w, 0x58) != 0)
        (*(DropdownCb *)PSLOT(MenuEntry, w, 0x58))(widget, widget);
    return result;
}

/* size a row of menu buttons from the widest text (+20, at least 40); then average width */
/* 0x52f310 */
int font_layout_menu_buttons(void *menu)
{
    char *w = (char *)menu;
    short *list;
    void *dummy;
    int i, width;

    S(0x28) = (short)(S(0x0c) + 11);
    S(0x26) = S(0x0e);
    S(0x2a) = S(0x62);
    S(0x2c) = 0x14;
    list = (short *)ui_multgrid_get_list(LISTNAME(w), &dummy);
    S(0x64) = 0x28;
    for (i = 0; list[i] != 0; i++) {
        char *text = text_get((int)list[i]);

        width = fe_text_width(text, 0) + 0x14;
        if (S(0x64) < (short)width)
            S(0x64) = (short)width;
    }
    if (i > 0)
        S(0x64) = (short)(S(0x62) / i);
    return 0;
}
