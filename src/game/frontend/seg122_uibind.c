/* seg122: UI binding tables (0x1c-byte entries: widget, name, value, cb0c, cb10, cb14, cb18) bound to menu widgets. */
#include "nfs4.h"

typedef int (*uib_cb1)(void *);
typedef void (*uib_cbv1)(void *);
typedef int (*uib_cb2)(void *, int);
typedef int (*uib_cb4)(void *, int, int, int);

/* the tables lie in the data block (MenuScreen.uibind_table holds the block address of the table, R09b T06): an
   entry keeps the i686 stride 0x1c, and its seven words are all pointers, read through the mirror (R09b) */
#define ENT(t, i) ((char *)(t) + (i) * 0x1c)
/* pointer slots of an entry (R09a): +0 widget, +4 name, +8 value, +0xc..+0x18 callbacks */
#define EWIDGET(t, i)    (*(void **)PSLOT_DATA(ENT(t, i)))
#define ENAME(t, i)      (*(char **)PSLOT_DATA(ENT(t, i) + 4))
#define EVALUE(t, i)     (*(void **)PSLOT_DATA(ENT(t, i) + 8))
#define ECB(t, i, off)   (*(void **)PSLOT_DATA(ENT(t, i) + (off)))
/* pointer slot of a widget, a menu entry (handlers and value at +0x44, +0x58, +0x60, +0x80, +0x84, +0x88; R09b) */
#define WP(w, off)       (*(void **)PSLOT(MenuEntry, w, off))

/* index of the entry whose widget (+0) matches; table ends at entry with name (+4) == 0; -1 if none */
/* 0x4ebb00 */
int uibind_find_entry_index(void *widget, void *table)
{
    int i = 0;
    for (;;) {
        if (ENAME(table, i) == 0)
            return -1;
        if (EWIDGET(table, i) == widget)
            return i;
        i++;
    }
}

/* calls entry+0x14 callback(widget) for every entry that has a widget (entries without one are skipped) */
/* 0x4ebb60 */
void uibind_call_init_callbacks(MenuScreen *screen)
{
    void *table;
    int i;

    if (screen->uibind_table == 0)
        return;
    table = screen->uibind_table;
    i = 0;
    while (ENAME(table, i) != 0) {
        if (EWIDGET(table, i) != 0 && ECB(table, i, 0x14) != 0)
            ((uib_cb1)ECB(table, i, 0x14))(EWIDGET(table, i));
        i++;
    }
}

/* resolves each entry's name to a widget and installs the dispatcher handlers by widget type */
/* 0x4ebc00 */
void uibind_bind_table(MenuScreen *screen, void *table)
{
    int i = 0;
    while (ENAME(table, i) != 0) {
        char *w;
        EWIDGET(table, i) = ui_find_entry_by_name(screen, ENAME(table, i));
        w = EWIDGET(table, i);
        if (w == 0) {
            i++;
            continue;
        }
        switch (*(unsigned int *)w) {
        case 4:
            if (EVALUE(table, i) != 0)
                WP(w, 0x58) = EVALUE(table, i);
            break;
        case 6:
            WP(w, 0x84) = (void *)uibind_dispatch_click_default;
            WP(w, 0x58) = (void *)uibind_dispatch_cb10;
            break;
        case 9:
            WP(w, 0x60) = (void *)uibind_dispatch_cb0c_a;
            break;
        case 10:
            WP(w, 0x80) = (void *)uibind_dispatch_cb0c_a;
            break;
        case 0x14:
            WP(w, 0x88) = (void *)uibind_dispatch_cb0c_b;
            break;
        case 0x16:
        case 0x1e:
            WP(w, 0x58) = (void *)uibind_dispatch_cb10;
            break;
        case 0x20:
            WP(w, 0x58) = EVALUE(table, i);
            break;
        default:
            break;
        }
        if (ECB(table, i, 0x18) != 0)
            WP(EWIDGET(table, i), 0x44) = (void *)uibind_dispatch_cb18;
        i++;
    }
}

/* binds the screen's own table (screen+0x2c) if it has one */
/* 0x4ebdd0 */
void uibind_bind_screen_table(MenuScreen *screen)
{
    void *table;
    if (screen->uibind_table != 0) {
        table = screen->uibind_table;
        uibind_bind_table(screen, table);
    }
}

/* calls entry+0x18 handler(widget, arg) from the owner screen's table; 0 if none */
/* 0x4ebe00 */
int uibind_dispatch_cb18(void *widget, int arg)
{
    MenuScreen *owner = menu_get_entry_screen(widget);
    void *table = owner->uibind_table;
    int idx = uibind_find_entry_index(widget, table);
    if (idx == -1)
        return 0;
    if (ECB(table, idx, 0x18) == 0)
        return 0;
    return ((uib_cb2)ECB(table, idx, 0x18))(widget, arg);
}

/* calls entry+0xc handler(widget, a, b, c); 0 if none */
/* 0x4ebe80 */
int uibind_dispatch_cb0c_a(void *widget, int a, int b, int c)
{
    MenuScreen *owner = menu_get_entry_screen(widget);
    void *table = owner->uibind_table;
    int idx = uibind_find_entry_index(widget, table);
    if (idx == -1)
        return 0;
    if (ECB(table, idx, 0xc) == 0)
        return 0;
    return ((uib_cb4)ECB(table, idx, 0xc))(widget, a, b, c);
}

/* click handler: entry cb at +0xc, else 5 if widget+0x60, 10 for "exitprogram", 3 for "escape", else 0 */
/* 0x4ebf10 */
int uibind_dispatch_click_default(void *widget)
{
    MenuScreen *owner = menu_get_entry_screen(widget);
    void *table = owner->uibind_table;
    int idx = uibind_find_entry_index(widget, table);
    if (idx == -1)
        return 0;
    if (ECB(table, idx, 0xc) == 0) {
        if (WP(widget, 0x60) != 0)
            return 5;
        if (ui_str_list_contains(*(char **)PSLOT(MenuEntry, widget, 0x18), "exitprogram") != 0)
            return 10;
        if (ui_str_list_contains(*(char **)PSLOT(MenuEntry, widget, 0x18), "escape") != 0)
            return 3;
        return 0;
    }
    return ((uib_cb1)ECB(table, idx, 0xc))(widget);
}

/* calls entry+0x10 handler(widget) if present */
/* 0x4ebfd0 */
void uibind_dispatch_cb10(void *widget)
{
    MenuScreen *owner = menu_get_entry_screen(widget);
    void *table = owner->uibind_table;
    int idx = uibind_find_entry_index(widget, table);
    if (idx != -1 && ECB(table, idx, 0x10) != 0)
        ((uib_cbv1)ECB(table, idx, 0x10))(widget);
}

/* calls entry+0xc handler(widget) if present (void variant) */
/* 0x4ec040 */
void uibind_dispatch_cb0c_b(void *widget)
{
    MenuScreen *owner = menu_get_entry_screen(widget);
    void *table = owner->uibind_table;
    int idx = uibind_find_entry_index(widget, table);
    if (idx != -1 && ECB(table, idx, 0xc) != 0)
        ((uib_cbv1)ECB(table, idx, 0xc))(widget);
}
