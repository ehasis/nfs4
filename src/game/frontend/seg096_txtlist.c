/* seg096: frontend text list widget (txtlist_*): draw, selection, scrollbar hit tests, key and mouse handling. */
#include "nfs4.h"
#include <stdio.h>

/* row height cache written by txtlist_draw (text height of font 0x12) */
/* last mouse position (screen coordinates) */

/* The widget struct (MenuEntryList) does not describe every field the code touches; use raw offsets. */
#define F16(w, off) (*(short *)((char *)(w) + (off)))
#define HDR_FLAGS_HI(w) (*((unsigned char *)(w) + 0xb))
#define L_X(w)       F16(w, 0x0c)
#define L_Y(w)       F16(w, 0x0e)
#define L_RECT_Y(w)  F16(w, 0x26)
#define L_RECT_X(w)  F16(w, 0x28)
#define L_RECT_W(w)  F16(w, 0x2a)
#define L_RECT_H(w)  F16(w, 0x2c)
#define L_W(w)       F16(w, 0x58)
#define L_NVIS(w)    F16(w, 0x5a)   /* number of visible rows */
#define L_TOP(w)     F16(w, 0x5c)   /* selected row */
#define L_WIN(w)     F16(w, 0x5e)   /* first visible row */
#define L_CB(w)      (*(int (**)(MenuEntryList *, int, int, int))PSLOT(MenuEntry, w, 0x60))
#define L_ITEMS(w)   (*(unsigned char ***)PSLOT(MenuEntry, w, 0x64))
/* the text of item k: the items are records of 3 words {text, ...} (TxtListItem, R09b) */
#define L_ITEM_TEXT(w, k) (*(unsigned char **)PSLOT(TxtListItem, (unsigned int *)L_ITEMS(w) + (k) * (PSIZE(TxtListItem) / 4), 0x0))
#define L_COUNT(w)   F16(w, 0x68)   /* number of items */

/* draws the gradient rows, the item texts and the scrollbar (arrows) */
/* 0x4b2750 */
int txtlist_draw(MenuEntryList *w)
{
    char buf[256];
    short i, ry;
    int en;
    unsigned int clr;
    unsigned char *p, fl;
    int bot, X;

    fe_text_get_extent(&DAT_00598727, 0x12, 0, &DAT_00741a58);
    thrashed_fill_rect_hgradient(L_X(w), L_Y(w), L_W(w) + L_X(w),
                                 L_Y(w) + (DAT_00741a58 + 5) * L_NVIS(w), 0xff0000aa, 0xff00aa00);
    ry = L_Y(w);
    thrashed_fill_rect_hgradient(L_X(w), ry, L_X(w) + L_W(w), ry + 1, 0xffaa0000, 0xffaa0000);
    for (i = 0; i < L_NVIS(w) && L_WIN(w) + i <= L_COUNT(w) - 1; i++) {
        p = L_ITEM_TEXT(w, i + L_WIN(w));
        fl = *p;
        *p &= 0x7f;
        if (fl & 0x80)
            sprintf(buf, &DAT_0059872a, p);
        else
            sprintf(buf, &DAT_0059872f, p);
        if (L_WIN(w) + i == L_TOP(w))
            clr = 0xffffffff;
        else if (fl & 0x80)
            clr = 0xffffffff;
        else
            clr = 0xff908080;
        fe_draw_text_aligned((unsigned char *)buf, L_X(w), ry, 0x12, 0, clr);
        *p = fl;
        ry = (short)(ry + (short)DAT_00741a58 + 5);
    }
    bot = L_NVIS(w) * (DAT_00741a58 + 5) + L_Y(w);
    thrashed_fill_rect_hgradient(L_X(w), bot, L_X(w) + L_W(w), bot + 1, 0xffaa0000, 0xffaa0000);
    if (L_NVIS(w) != 1) {
        en = 0;
        if (L_WIN(w) != 0 || L_COUNT(w) > L_WIN(w) + L_NVIS(w))
            en = 1;
        clr = 0xff505050;
        if (en)
            clr = 0xffaa00aa;
        X = L_X(w) + L_W(w);
        thrashed_fill_rect_hgradient(X - 0x1e, L_Y(w) + 1, X,
                                     L_Y(w) + L_NVIS(w) * (DAT_00741a58 + 5), clr, clr);
        clr = 0xff000000;
        if (en)
            clr = 0xffaa5000;
        thrashed_fill_rect_hgradient(L_X(w) + L_W(w) - 0x1e, L_Y(w) + 1, L_X(w) + L_W(w), L_Y(w) + 0x19, clr, clr);
        bot = L_NVIS(w) * (DAT_00741a58 + 5) + L_Y(w);
        thrashed_fill_rect_hgradient(L_X(w) + L_W(w) - 0x1e, bot, L_X(w) + L_W(w), bot - 0x19, clr, clr);
        clr = 0xff505050;
        if (en)
            clr = 0xffaaaaaa;
        X = L_W(w) + L_X(w);
        thrashed_fill_triangle_gradient(X - 0xf, L_Y(w) + 4, X - 4, L_Y(w) + 0x15, X - 6, L_Y(w) + 0x15, clr, clr, clr);
        thrashed_fill_triangle_gradient(X - 0xf, L_Y(w) + 4, X - 0x18, L_Y(w) + 0x15, X - 0x1a, L_Y(w) + 0x15, clr, clr, clr);
        bot = L_NVIS(w) * (DAT_00741a58 + 5) + L_Y(w);
        thrashed_fill_triangle_gradient(X - 0xf, bot - 4, X - 4, bot - 0x15, X - 6, bot - 0x15, clr, clr, clr);
        thrashed_fill_triangle_gradient(X - 0xf, bot - 4, X - 0x18, bot - 0x15, X - 0x1a, bot - 0x15, clr, clr, clr);
    }
    return 0;
}

/* puts the mouse pointer on the selected row (left of the scrollbar when there is one) */
/* 0x4b2bc0 */
void txtlist_move_mouse_to_selection(MenuEntryList *w)
{
    int d = L_TOP(w) - L_WIN(w);
    int x = L_RECT_X(w) + L_RECT_W(w) - 2;

    cl_mouse_y = L_RECT_Y(w) + d * (DAT_00741a58 + 5) + 2;
    if (L_NVIS(w) > 1)
        x -= 0x1e;
    cl_mouse_x = x;
    mouse_set_position(w, cl_mouse_x, cl_mouse_y);
}

/* selection down one row, scroll window; returns w when the entry is flagged (0x80 in byte +0xb) else arg */
/* 0x4b2c50 */
uintptr_t txtlist_select_next(MenuEntryList *w, int arg, int no_mouse)
{
    if (HDR_FLAGS_HI(w) & 0x80)
        return (uintptr_t)w;
    L_TOP(w)++;
    if (L_TOP(w) > L_COUNT(w) - 1)
        L_TOP(w) = L_COUNT(w) - 1;
    if (L_TOP(w) > L_WIN(w) + L_NVIS(w) - 1)
        L_WIN(w)++;
    if (no_mouse == 0)
        txtlist_move_mouse_to_selection(w);
    return arg;
}

/* selection up one row, scroll window */
/* 0x4b2ce0 */
uintptr_t txtlist_select_prev(MenuEntryList *w, int arg, int no_mouse)
{
    if (HDR_FLAGS_HI(w) & 0x80)
        return (uintptr_t)w;
    L_TOP(w)--;
    if (L_TOP(w) < 0)
        L_TOP(w) = 0;
    if (L_TOP(w) < L_WIN(w))
        L_WIN(w) = L_TOP(w);
    if (no_mouse == 0)
        txtlist_move_mouse_to_selection(w);
    return arg;
}

/* 0 = outside scrollbar strip (or single row), 1 = up arrow, 2 = middle, 3 = down arrow */
/* 0x4b2d60 */
int txtlist_hit_scrollbar(MenuEntryList *w, int x, int y)
{
    if (L_NVIS(w) == 1)
        return 0;
    if (L_RECT_X(w) + L_RECT_W(w) - 0x1e > x)
        return 0;
    if (L_RECT_Y(w) + 0x19 > y)
        return 1;
    if (L_RECT_Y(w) + L_RECT_H(w) - 0x19 > y)
        return 2;
    return 3;
}

/* 0x4b2de0 */
int txtlist_in_scrollbar(MenuEntryList *w, int x, int y)
{
    if (txtlist_hit_scrollbar(w, x, y) != 0)
        return 1;
    return 0;
}

/* Enter (0xd) clicks a row or an arrow, Up (0x4800) / Down (0x5000) move; returns 2 when consumed */
/* 0x4b2e10 */
int txtlist_key(MenuEntryList *w, int arg, unsigned short key)
{
    int ret = 0;
    int hit;

    if (key < 0xd)
        return 0;
    if (key == 0xd) {
        ret = 2;
        if (L_NVIS(w) == 1) {
            txtlist_click_row(w, arg, L_W(w) + L_X(w) - 2, L_Y(w), 0);
            return ret;
        }
        if (txtlist_in_scrollbar(w, cl_mouse_x, cl_mouse_y) == 0) {
            txtlist_click_row(w, arg, cl_mouse_x, cl_mouse_y, 0);
            return ret;
        }
        if (L_NVIS(w) >= L_COUNT(w))
            return ret;
        hit = txtlist_hit_scrollbar(w, cl_mouse_x, cl_mouse_y);
        if (hit == 1)
            txtlist_select_prev(w, arg, 1);
        else if (hit == 3)
            txtlist_select_next(w, arg, 1);
        return ret;
    }
    if (key < 0x4800)
        return 0;
    if (key == 0x4800) {
        txtlist_select_prev(w, arg, 0);
        return 2;
    }
    if (key == 0x5000) {
        txtlist_select_next(w, arg, 0);
        return 2;
    }
    return 0;
}

/* hit rect = widget position, width, rows * row height */
/* 0x4b2fa0 */
int txtlist_layout(MenuEntryList *w)
{
    L_RECT_X(w) = L_X(w);
    L_RECT_Y(w) = L_Y(w);
    L_RECT_W(w) = L_W(w);
    L_RECT_H(w) = L_NVIS(w) * ((short)DAT_00741a58 + 5);
    return 0;
}

/* 0x4b3000 */
int txtlist_stub_ret_arg_4b3000(int w)
{
    return w;
}

/* 0x4b3020 */
int txtlist_stub_ret_arg_4b3020(int w)
{
    return w;
}

/* defaults: 3 rows, width 0x118 */
/* 0x4b3040 */
void txtlist_init(MenuEntryList *w)
{
    L_TOP(w) = 0;
    L_WIN(w) = 0;
    if (L_NVIS(w) == 0)
        L_NVIS(w) = 3;
    if (L_W(w) == 0)
        L_W(w) = 0x118;
}

/* 0x4b3090 */
void txtlist_free(MenuEntryList *w)
{
    if (L_ITEMS(w) != 0)
        mem_free(L_ITEMS(w));
    L_ITEMS(w) = 0;
}

/* click at (x,y): row = (y - rect_y)/rowh + first; selects it and calls the callback w+0x60 (w,arg,row,0) */
/* 0x4b30d0 */
int txtlist_click_row(MenuEntryList *w, int arg, int x, int y, int unused)
{
    int ret = 0;
    int row;

    (void)x;       /* unused (x and the 5th stack argument) */
    (void)unused;
    row = (short)((y - L_RECT_Y(w)) / (DAT_00741a58 + 5) + L_WIN(w));
    if (L_COUNT(w) > row) {
        L_TOP(w) = (short)row;
        if (L_CB(w) != 0)
            ret = L_CB(w)(w, arg, L_TOP(w), 0);
    }
    return ret;
}
