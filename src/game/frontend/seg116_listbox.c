/* seg116: front-end list box widget (framed rows drawn through list_iterate, column headers,
   title bar, scroll bar sync, key/mouse input).
   Widget layout used here (raw offsets, shorts unless noted):
     0xc x, 0xe y, 0x18 name ptr, 0x58 title text ptr, 0x5c header text ptr table (dword[]),
     0x84 column widths (bytes), 0x8e visible rows, 0x90 columns, 0x92 width, 0x94 height,
     0x96 top row, 0x98 selected row (relative to top), 0x9a previous selection, 0x9c sort column,
     0x9e sort order (byte), 0xa0 last click time (dword), 0xa4 per-cell draw callback,
     0xa8 double-click callback, 0xac list handle, 0xb4 linked scroll bar widget. */
#include "nfs4.h"
#include <string.h>


/* 16-bit / 32-bit / 8-bit field of a raw widget at byte offset o */
#define F16(p, o) (*(short *)((char *)(p) + (o)))
#define F32(p, o) (*(int *)((char *)(p) + (o)))
#define F8(p, o)  (*(unsigned char *)((char *)(p) + (o)))
/* pointer slot of a widget, a menu entry (R09a; R09b: the MenuEntry family) */
#define FP(p, o)  (*(void **)PSLOT(MenuEntry, p, o))
/* the list handle at +0xac (R09b) */
#define LIST(b)   (*(void ***)PSLOT(MenuEntry, b, 0xac))
/* the list box being drawn (int in the data block; read by the row callback) */
#define CURBOX    (*(char **)&DAT_0081b008)

/* 0x4e5980 */
void listbox_stub_noop_a(void)
{
}

/* 0x4e5990 */
void listbox_stub_noop_b(void)
{
}

/* zeroes the scroll state, fills in defaults (rows 10, cols 1, w 0x118, h rows*16+8, equal column
   widths) and links the "<name><suffix>" scroll bar widget back to this list box */
/* 0x4e59a0 */
void listbox_init(void *box)
{
    char *b = box;
    char buf[80];
    int i, cols;
    MenuScreen *scr;

    FP(b, 0xac) = 0;
    F16(b, 0x98) = 0;
    F16(b, 0x9a) = 0;
    F16(b, 0x9c) = 0;
    F16(b, 0x96) = 0;
    F32(b, 0xa0) = 0;
    F8(b, 0x9e) = 1;
    if (F16(b, 0x8e) == 0) F16(b, 0x8e) = 10;
    if (F16(b, 0x90) == 0) F16(b, 0x90) = 1;
    if (F16(b, 0x92) == 0) F16(b, 0x92) = 0x118;
    if (F16(b, 0x94) == 0) F16(b, 0x94) = (short)(F16(b, 0x8e) * 16 + 8);
    /* any zero column width -> all columns get width/cols */
    for (i = 0; i < F16(b, 0x90); i++) {
        if (F8(b, 0x84 + i) == 0) {
            for (i = 0; i < F16(b, 0x90); i++) {
                cols = F16(b, 0x90);
                F8(b, 0x84 + i) = (unsigned char)(F16(b, 0x92) / cols);
            }
            break;
        }
    }
    if (FP(b, 0x18) == 0) {
        FP(b, 0xb4) = 0;
    } else {
        strcpy(buf, *(char **)PSLOT(MenuEntry, b, 0x18));
        strcat(buf, &DAT_0059a02e);
        scr = menu_get_current_screen();
        FP(b, 0xb4) = ui_find_entry_by_name(scr, buf);
        if (FP(b, 0xb4) != 0)
            FP(FP(b, 0xb4), 0xac) = box;
    }
}

/* 0x4e5b90 */
void listbox_stub_noop_c(void)
{
}

/* per-cell draw callback stored at +0xa4 */
typedef int (*lb_cell_fn)(void *item, int row, int rel, int col, int x, int y, void *box);

/* draws the list: clamps the scroll state against the item count, frame, title, headers, rows */
/* 0x4e5ba0 */
int listbox_draw(void *box, int highlighted)
{
    char *b = box;
    int count, vis, cb_order;

    if (ui_is_active() == 0 && fewid_trans_is_idle() != 0) {
        CURBOX = box;
        count = list_count(LIST(b));
        if (F16(b, 0x96) != 0) {
            vis = F16(b, 0x8e);
            if (F16(b, 0x96) >= count - vis)
                F16(b, 0x96) = (short)((count - vis > 0) ? count - vis : 0);
        }
        if (F16(b, 0x98) > count - F16(b, 0x96))
            F16(b, 0x98) = F16(b, 0x96);
        listbox_draw_title_bar(box, highlighted);
        listbox_draw_column_headers(box);
        listbox_draw_background_frame(box);
        if (FP(b, 0xac) != 0) {
            cb_order = F8(b, 0x9e) ? 2 : 3;
            list_iterate(LIST(b), cb_order, (void *)listbox_draw_row_cb, box);
        }
        CURBOX = 0;
        if (FP(b, 0xb4) != 0)
            listbox_update_scrollbar(box);
    }
    return 0;
}

/* sets the linked scroll bar's up/down enable flags (+0x5c bits 1/2) and thumb percent (+0x60) */
/* 0x4e5cf0 */
void listbox_update_scrollbar(void *box)
{
    char *b = box;
    char *sb = FP(b, 0xb4);
    int count = 0;   /* the original leaves this uninitialized when there is no list */

    if (FP(b, 0xac) != 0)
        count = list_count(LIST(b));
    sb[0x5c] = (char)((sb[0x5c] & ~2) | ((F16(b, 0x96) > 0) ? 2 : 0));
    sb[0x5c] = (char)((sb[0x5c] & ~4) | ((F16(b, 0x96) < count - F16(b, 0x8e)) ? 4 : 0));
    if (count != 0)
        F16(sb, 0x60) = (short)((F16(b, 0x96) * 100) / count);
    else
        F16(sb, 0x60) = 0;
}

/* key and mouse input: arrows, page keys, header click (sort), row click, double click */
/* 0x4e5de0 */
int listbox_input_handler(void *box, int unused, unsigned short key)
{
    char *b = box;
    int now = g_ticks;
    int row, x, y, count;
    short i;
    short r[4];

    (void)unused;
    switch (key) {
    case 0x0d:
        row = mouse_get_row_at_y(F16(b, 0xe) + 3, 0x10);
        if (row < 0) {
            if (FP(b, 0x5c) == 0)
                return 0;
            r[0] = (short)(F16(b, 0xe) - 0x10);
            r[1] = F16(b, 0xc);
            r[2] = F16(b, 0x92);
            r[3] = 0x10;
            if (mouse_point_in_packed_rect(r) == 0)
                return 0;
            for (i = 0; i < F16(b, 0x90); i++) {
                r[2] = F8(b, 0x84 + i);
                if (mouse_point_in_packed_rect(r)) {
                    if (i == F16(b, 0x9c)) {
                        F8(b, 0x9e) = F8(b, 0x9e) ? 0 : 1;
                    } else {
                        F16(b, 0x9c) = i;
                    }
                    F16(b, 0x96) = 0;
                    F16(b, 0x9a) = F16(b, 0x96);
                    F16(b, 0x98) = F16(b, 0x9a);
                    break;
                }
                r[1] = (short)(r[1] + F8(b, 0x84 + i));
            }
        } else {
            F16(b, 0x98) = (short)row;
            if (g_gl_dblclick != 0) {
                if (F16(b, 0x98) != F16(b, 0x9a))
                    F32(b, 0xa0) = 0;
                F16(b, 0x9a) = F16(b, 0x98);
                if (F32(b, 0xa0) == 0) {
                    F32(b, 0xa0) = now;
                } else if (F32(b, 0xa0) + 0x7d < now) {
                    F32(b, 0xa0) = now;
                } else {
                    F32(b, 0xa0) = 0;
                    if (FP(b, 0xa8) != 0)
                        return ((int (*)(void *))FP(b, 0xa8))(box);
                }
            }
        }
        break;
    case 0x4800:
        if (F16(b, 0x98) != 0) {
            F16(b, 0x98)--;
        } else {
            if (F16(b, 0x96) == 0)
                return 0;
            F16(b, 0x96)--;
        }
        goto sync;
    case 0x4900:
        F16(b, 0x96) = (short)(F16(b, 0x96) - F16(b, 0x8e));
        if (F16(b, 0x96) < 0) {
            F16(b, 0x96) = 0;
            F16(b, 0x98) = 0;
        }
        goto sync;
    case 0x5000:
        F16(b, 0x98)++;
        if (F16(b, 0x96) + F16(b, 0x98) >= list_count(LIST(b))) {
            F16(b, 0x98)--;
            return 0;
        }
        if (F16(b, 0x98) >= F16(b, 0x8e)) {
            F16(b, 0x98)--;
            F16(b, 0x96)++;
        }
        goto sync;
    case 0x5100:
        F16(b, 0x96) = (short)(F16(b, 0x96) + F16(b, 0x8e));
        count = F16(b, 0x96) + F16(b, 0x8e);
        if (count > list_count(LIST(b))) {
            count = list_count(LIST(b));
            F16(b, 0x96) = (short)(count - F16(b, 0x8e));
            F16(b, 0x96) = (short)((F16(b, 0x96) < 0) ? 0 : F16(b, 0x96));
            F16(b, 0x98) = 0;
        }
        goto sync;
    default:
        return 0;
    }
    racesnd_play_frontend_sfx(0x25, 0x7f);
    return 2;

sync:
    F16(b, 0x9a) = F16(b, 0x98);
    x = F16(b, 0xc) + (F16(b, 0x92) >> 1);
    y = F16(b, 0x98) * 16 + (F16(b, 0xe) + 3) + 8;
    mouse_set_position(box, x, y);
    racesnd_play_frontend_sfx(0x25, 0x7f);
    return 2;
}

/* copies x/y/w/h (y-0x10, h+0x10 for the title bar) into the hit rect at +0x26..+0x2c */
/* 0x4e6320 */
int listbox_update_bounds(void *box)
{
    char *b = box;

    F16(b, 0x28) = F16(b, 0xc);
    F16(b, 0x26) = (short)(F16(b, 0xe) - 0x10);
    F16(b, 0x2c) = (short)(F16(b, 0x94) + 0x10);
    F16(b, 0x2a) = F16(b, 0x92);
    return 0;
}

/* gradient title bar above the list (taller when there are column headers), centered title text */
/* 0x4e6380 */
void listbox_draw_title_bar(void *box, int highlighted)
{
    char *b = box;
    int x = F16(b, 0xc);
    int y = F16(b, 0xe) - 0x10;
    int w = F16(b, 0x92);
    int h = 0x10;
    unsigned int c1 = 0xff3e3058, c2 = c1, c3 = 0xff0000bc, c4 = c3, oc = 0xff004bbe, tc;

    if (FP(b, 0x5c) != 0)
        y -= 0x15;
    tc = highlighted ? 0xffffffff : 0xff34f9d5;
    if (g_render_flags & 1)
        thrashed_fill_rect_hgradient(x, y, x + w, y + h, c1, c3);
    else
        thrashed_fill_rect_gradient(x, y, x + w, y + h, c1, c2, c3, c4);
    if (FP(b, 0x58) != 0)
        fe_draw_text_aligned(*(unsigned char **)PSLOT(MenuEntry, b, 0x58), x + (w >> 1), y, 0, 2, tc);
    thrashed_draw_rect_outline(x, y, w, h, oc);
    if (FP(b, 0x5c) != 0) {
        h += 0x15;
        thrashed_draw_rect_outline(x, y, w, h, oc);
    }
}

/* per-column header cells (only when the header text table pointer at +0x5c is set) */
/* 0x4e64c0 */
void listbox_draw_column_headers(void *box)
{
    char *b = box;
    int x, y, w, h = 0x10, i, j;
    unsigned int bc = 0xff041658, bg, fg;
    short r[4];

    y = F16(b, 0xe) - 0x10;
    if (FP(b, 0x5c) != 0) {
        for (i = 0; i < F16(b, 0x90); i++) {
            if (F16(b, 0x9c) == i) {
                bg = 0xff02132a;
                fg = 0xffffffff;
            } else {
                bg = 0xff000f26;
                fg = 0xff34f9d5;
            }
            w = F8(CURBOX, i + 0x84);   /* the original reads the current-box global here */
            x = F16(b, 0xc);
            for (j = 0; j < i; j++)
                x += F8(b, j + 0x84);
            if (i == 0) {
                x += 3;
                w -= 3;
            } else if (F16(b, 0x90) - 1 == i) {
                w -= 3;
            }
            thrashed_fill_rect_gradient_wh(x + 1, y, w - 2, h, bg, bg, bg, bg);
            thrashed_fill_rect_gradient_wh(x + 1, y, w - 2, 2, bc, bc, bc, bc);
            thrashed_fill_rect_gradient_wh(x + 1, y, 2, h, bc, bc, bc, bc);
            thrashed_fill_rect_gradient_wh(x + w - 3, y, 2, h, bc, bc, bc, bc);
            if (*(void **)PSLOT_RT(MenuEntry, b, 0x5c + i * 4) != 0) {   /* PSLOT_RT: the i686 grouping of the offset */
                fe_draw_text_truncated(*(char **)PSLOTN(MenuEntry, b, 0x5c, i), x + (w >> 1), y, 0, 5, fg, w);
                r[1] = (short)(x + 2);
                r[0] = (short)(y + 1);
                r[2] = (short)(w - 4);
                r[3] = (short)(h - 2);
                if (mouse_point_in_packed_rect(r))
                    thrashed_draw_rect_outline(r[1], r[0], r[2], r[3], 0xffffffff);
            }
        }
    }
}

/* dark panel with nested outlines, 2-pixel row stripes and column separator bars */
/* 0x4e6720 */
void listbox_draw_background_frame(void *box)
{
    char *b = box;
    int x = F16(b, 0xc), y = F16(b, 0xe), w = F16(b, 0x92), h = F16(b, 0x94);
    int i, j, k;
    unsigned int c, bc = 0xff041658, dk = 0xff000006;

    thrashed_fill_rect_gradient_wh(x, y, w, h, dk, dk, dk, dk);
    y++;
    h -= 2;
    thrashed_draw_rect_outline(x, y, w, h, 0xff004bbe);
    w -= 2;
    h -= 2;
    y++;
    x++;
    thrashed_draw_rect_outline(x, y, w, h, dk);
    w -= 2;
    h -= 2;
    y++;
    x++;
    thrashed_draw_rect_outline(x, y, w, h, dk);
    x += 2;
    y += 2;
    w -= 4;
    h -= 4;
    for (i = 0, j = 1; i < h; i++, j++) {
        c = (j % 4 < 2) ? 0xff02132a : 0xff000f26;
        thrashed_draw_line(x, y, x + w, y, c, c);
        y++;
    }
    y = F16(b, 0xe) + 5;
    h = F16(b, 0x94) - 10;
    x = F16(b, 0xc) + 4;
    thrashed_fill_rect_gradient_wh(x, y, 2, h, bc, bc, bc, bc);
    for (i = 0; i < F16(b, 0x90); i++)
        x += F8(b, i + 0x84);
    x -= 10;
    thrashed_fill_rect_gradient_wh(x, y, 2, h, bc, bc, bc, bc);
    for (i = 1; i < F16(b, 0x90); i++) {
        x = F16(b, 0xc) - 3;
        for (k = 0; k < i; k++)
            x += F8(b, k + 0x84);
        thrashed_fill_rect_gradient_wh(x, y, 2, h, bc, bc, bc, bc);
        x += 2;
        thrashed_fill_rect_gradient_wh(x, y, 2, h, dk, dk, dk, dk);
        x += 2;
        thrashed_fill_rect_gradient_wh(x, y, 2, h, bc, bc, bc, bc);
    }
}

/* list_iterate callback: draws one row if it is inside the visible window, cell by cell */
/* 0x4e6a70 */
int listbox_draw_row_cb(void *item, int row)
{
    char *b;
    lb_cell_fn fn;
    int rel, x, y, i;

    b = CURBOX;
    if (F16(b, 0x96) > row)
        return 1;
    rel = row - F16(b, 0x96);
    if (rel >= F16(b, 0x8e))
        return 0;
    fn = (lb_cell_fn)FP(b, 0xa4);
    x = F16(b, 0xc);
    y = F16(b, 0xe) + 3 + rel * 16;
    for (i = 0; i < F16(CURBOX, 0x90); i++) {
        if (fn(item, row, rel, i, x, y, CURBOX) == 0)
            return 0;
        x += F8(CURBOX, 0x84 + i);
    }
    return 1;
}
