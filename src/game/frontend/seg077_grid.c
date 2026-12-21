/* seg077: frontend grid/list widget (grid_*). Original module between menu/feflag code and the
   entry-screen helpers. A grid is a big widget struct (passed as an int); it owns three singly
   linked lists (rows +0xd4, columns +0xd8, size nodes +0xdc) and an order array (+0xe0).
   Field map (offsets in the grid struct): +0xa/+0xb flag bytes, +0xc x, +0xe y (shorts),
   +0x58 width, +0x5a height, +0x5e available height, +0x60 visible rows, +0x62 top row,
   +0x64 selected row, +0x66 selected column (shorts), +0x6c..+0x7c colours, +0x80 click callback,
   +0x84 row count, +0x88 column count, +0x8c sort column, +0xa0 font, +0xa4 header colour,
   +0xb0 style, +0xb4 select mode.
   Node layouts: row {next, cells, user_data}; cell {next, text, flags(bit0 owned, bit1 highlight)};
   column/size node 0x1c bytes {next, title, owned, align, width, sort_type, ascending}. */
#include "nfs4.h"
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define G8(g, o)   (*(unsigned char *)((char *)(g) + (o)))
#define G16(g, o)  (*(short *)((char *)(g) + (o)))
#define GI(g, o)   (*(int *)((char *)(g) + (o)))
#define GU(g, o)   (*(unsigned int *)((char *)(g) + (o)))

/* pointer slots of the grid (a MenuEntry, MenuEntryGrid in ui.tsv) and of its nodes (GridRow, GridCell, GridCol of
   symbols/types/ptr64.tsv, one family GridNode: NEXT walks every kind), by PSLOT (spec R09b) */
#define G_ROWS(g)     (*(char **)PSLOT(MenuEntry, g, 0xd4))   /* row list */
#define G_COLS(g)     (*(char **)PSLOT(MenuEntry, g, 0xd8))   /* column list */
#define G_SIZES(g)    (*(char **)PSLOT(MenuEntry, g, 0xdc))   /* size node list */
#define G_ORDER(g)    (*(int **)PSLOT(MenuEntry, g, 0xe0))    /* order array */
#define G_CLICK(g)    (*(GridCb *)PSLOT(MenuEntry, g, 0x80))  /* click callback */
#define NEXT(n)       (*(char **)PSLOT(GridRow, n, 0x0))      /* next node of every list */
#define ROW_CELLS(r)  (*(char **)PSLOT(GridRow, r, 0x4))      /* row: cell list */
#define CELL_TEXT(c)  (*(char **)PSLOT(GridCell, c, 0x4))     /* cell: text */
#define COL_TITLE(n)  (*(char **)PSLOT(GridCol, n, 0x4))      /* column node: title */
/* grid pointers kept in int slots of the data block (uibind tables) */
#define SORT_GRID     (*(void **)&g_sort_grid)
#define TEST_GRID     (*(void **)&g_test_grid)
#define TEST_ENTRY_A  (*(void **)&g_test_entry_a)
#define TEST_ENTRY_B  (*(void **)&g_test_entry_b)
/* image name of pair k of a style entry (pointer word of the style table) */
#define STYLE_NAME(e, k) (*(char **)PSLOT_DATA(&(e)[(k) * 2]))   /* e: in the data block */

typedef int (*GridCb)(void *grid, void *screen, int a, int b);

/* style table at 0x5b7a18, 0x5c bytes per style: 8 pairs {image name, image id}, then 4 ints */
static int *grid_style_entry(void *grid)
{
    return (int *)((char *)NFS4_BLK(DAT_005b7a18) + GI(grid, 0xb0) * 0x5c);
}

/* row count */
/* 0x487c50 */
int grid_get_row_count(void *grid)
{
    return GI(grid, 0x84);
}

/* 0x487c70 */
int grid_get_col_count(void *grid)
{
    return GI(grid, 0x88);
}

/* 0x487c90 */
int grid_get_sort_column(void *grid)
{
    return GI(grid, 0x8c);
}

/* frees the title if owned, then the node */
/* 0x487cb0 */
void grid_free_column_node(char *node)
{
    if (COL_TITLE(node) != 0 && GI(node, 8) != 0)
        mem_free(COL_TITLE(node));
    mem_free(node);
}

/* 0x487cf0 */
void grid_free_cell(char *cell)
{
    if (CELL_TEXT(cell) != 0 && (G8(cell, 8) & 1) != 0)
        mem_free(CELL_TEXT(cell));
    mem_free(cell);
}

/* 0x487d30 */
void grid_free_row(char *row)
{
    char *cell;
    char *next;

    cell = ROW_CELLS(row);
    while (cell != NULL) {
        next = NEXT(cell);
        grid_free_cell(cell);
        cell = next;
    }
    mem_free(row);
}

/* frees rows, columns, size nodes and the order array */
/* 0x487d70 */
void grid_free_all(void *grid)
{
    char *p;
    char *next;

    p = G_ROWS(grid);
    while (p != NULL) {
        next = NEXT(p);
        grid_free_row(p);
        p = next;
    }
    G_ROWS(grid) = 0;
    p = G_COLS(grid);
    while (p != NULL) {
        next = NEXT(p);
        grid_free_column_node(p);
        p = next;
    }
    G_COLS(grid) = 0;
    p = G_SIZES(grid);
    while (p != NULL) {
        next = NEXT(p);
        grid_free_column_node(p);
        p = next;
    }
    G_SIZES(grid) = 0;
    if (G_ORDER(grid) != 0)
        mem_free(G_ORDER(grid));
    G_ORDER(grid) = 0;
}

/* resolves the 8 scroll-bar images of the current style (-1 when the name is NULL) */
/* 0x487e40 */
void grid_load_style_images(void *grid)
{
    int *e = grid_style_entry(grid);
    int k;
    int id;

    for (k = 0; k < 8; k++) {
        if (STYLE_NAME(e, k) == NULL) {
            e[k * 2 + 1] = -1;
        } else {
            id = thrashed_find_or_load_image(STYLE_NAME(e, k));
            e[k * 2 + 1] = (short)id;
        }
    }
    grid_recalc_layout(grid);
}

/* 0x488190 */
void grid_set_style(void *grid, int style)
{
    GI(grid, 0xb0) = style;
}

/* draws the up/down scroll arrow; the pressed image is used when the mouse is over it */
/* 0x4881b0 */
void grid_draw_scroll_arrow(void *grid, int is_up, int mx, int my)
{
    int *e = grid_style_entry(grid);
    int img, img_hot;
    short w, h;
    int x, y, cx, cy, dx, dy;
    int hover;
    int cur;

    img = e[3];
    img_hot = e[7];
    if (is_up != 0) {
        img = e[1];
        img_hot = e[5];
    }
    if (img != -1 && img_hot != -1) {
        thrashed_get_image_size(img, &w, &h);
        if (is_up == 0) {
            y = grid_get_bottom(grid);
            y = (y - h) - e[17];
        } else {
            y = grid_get_body_top(grid);
            y = e[16] + y;
        }
        x = grid_get_scrollbar_x(grid);
        x = e[18] + x;
        cx = (int)w / 2 + x;
        if (mx == cx || mx - cx < 0)
            dx = -(mx - ((int)w / 2 + x));
        else
            dx = mx - ((int)w / 2 + x);
        cy = (int)h / 2 + y;
        if (my == cy || my - cy < 0)
            dy = -(my - ((int)h / 2 + y));
        else
            dy = my - ((int)h / 2 + y);
        hover = 0;
        if (dx < (int)w / 2 && dy < (int)h / 2)
            hover = 1;
        cur = img;
        if (hover)
            cur = img_hot;
        thrashed_draw_image(cur, x, y);
    }
}

/* 0x488370 */
int grid_get_select_mode(void *grid)
{
    return GI(grid, 0xb4);
}

/* index of the row whose node is `node`, -1 if none */
/* 0x488390 */
int grid_find_row_index_of_node(void *grid, char *node)
{
    int i = 0;

    while (1) {
        if (grid_get_row_count(grid) <= i)
            return -1;
        if (grid_get_row_node(grid, i) == node)
            break;
        i++;
    }
    return i;
}

/* inverse of grid_get_row_at_display_index */
/* 0x4883e0 */
int grid_find_display_index_of_row(void *grid, int row)
{
    int *order;
    int i;

    if (row <= grid_get_row_count(grid) - 1) {
        order = G_ORDER(grid);
        i = 0;
        while (grid_get_row_count(grid) > i) {
            if (order[i] == row)
                return i;
            i++;
        }
    }
    return -1;
}

/* 0x488450 */
int grid_get_row_at_display_index(void *grid, int disp)
{
    if (grid_get_row_count(grid) - 1 < disp)
        return -1;
    return G_ORDER(grid)[disp];
}

/* walks the row list by index */
/* 0x488490 */
char *grid_get_row_node(void *grid, int row)
{
    char *p;
    int i = 0;

    p = G_ROWS(grid);
    if (p == NULL)
        return NULL;
    for (; i != row && p != NULL; p = NEXT(p))
        i++;
    return p;
}

/* 0x4884e0 */
char *grid_get_column_node(void *grid, int col)
{
    char *p;
    int i;

    if (G_COLS(grid) == 0)
        return NULL;
    i = 0;
    p = G_COLS(grid);
    if (p == NULL)
        return NULL;
    for (; i != col && p != NULL; p = NEXT(p))
        i++;
    return p;
}

/* order array = identity over row_count entries (freed when no rows) */
/* 0x488550 */
void grid_rebuild_order_array(void *grid)
{
    void *old;
    int *arr;
    int i;

    if (GI(grid, 0x84) == 0) {
        if (G_ORDER(grid) != 0)
            mem_free(G_ORDER(grid));
        G_ORDER(grid) = 0;
    } else {
        old = G_ORDER(grid);
        arr = (int *)mem_alloc((&DAT_00596641), GI(grid, 0x84) << 2, 0x10);
        if (arr == NULL)
            return;
        if (old != NULL)
            mem_free(old);
        for (i = 0; i < GI(grid, 0x84); i++)
            arr[i] = i;
        G_ORDER(grid) = arr;
    }
}

/* reallocates the order array for the new row count: old entries kept, last = identity */
/* 0x488620 */
void grid_grow_order_array(void *grid)
{
    int *old;
    int *arr;
    int i;
    unsigned int n;

    old = G_ORDER(grid);
    arr = (int *)mem_alloc((&DAT_00596642), GI(grid, 0x84) << 2, 0x10);
    if (arr != NULL) {
        if (old == NULL) {
            for (i = 0; i < GI(grid, 0x84) - 1; i++)
                arr[i] = i;
        } else {
            for (n = (unsigned int)(GI(grid, 0x84) - 1) & 0x3fffffff, i = 0; n != 0; n--, i++)
                arr[i] = old[i];
            mem_free(old);
        }
        arr[GI(grid, 0x84) - 1] = GI(grid, 0x84) - 1;
        G_ORDER(grid) = arr;
    }
}

/* 0x488700 */
int grid_append_row_node(void *grid, char *row)
{
    char *p;

    GI(grid, 0x84) = GI(grid, 0x84) + 1;
    p = G_ROWS(grid);
    if (p == NULL) {
        G_ROWS(grid) = row;
    } else {
        for (; NEXT(p) != 0; p = NEXT(p))
            ;
        NEXT(p) = row;
    }
    grid_grow_order_array(grid);
    return 1;
}

/* appends a zeroed 0x1c size node to list +0xdc */
/* 0x488760 */
int grid_append_size_node(void *grid)
{
    void *node;
    char *p;

    node = mem_alloc((&DAT_00596643), PSIZE(GridCol), 0x10);
    if (node == NULL)
        return 0;
    memset(node, 0, PSIZE(GridCol));
    p = G_SIZES(grid);
    if (p == NULL) {
        G_SIZES(grid) = node;
    } else {
        for (; NEXT(p) != 0; p = NEXT(p))
            ;
        NEXT(p) = node;
    }
    return 1;
}

/* makes sure the header and row-height size nodes exist (default size 0xf); always returns 0 */
/* 0x4887e0 */
int grid_ensure_size_nodes(void *grid)
{
    char *p;

    p = G_SIZES(grid);
    if (p == NULL) {
        if (grid_append_size_node(grid) == 0)
            return 0;
        p = G_SIZES(grid);
        GI(p, 0x10) = 0xf;
    }
    if (NEXT(p) == 0 && grid_append_size_node(grid) != 0)
        GI(NEXT(p), 0x10) = 0xf;
    return 0;
}

/* 0x488850 */
int grid_append_column_node(void *grid)
{
    void *node;
    char *p;

    node = mem_alloc((&DAT_00596644), PSIZE(GridCol), 0x10);
    if (node == NULL)
        return 0;
    memset(node, 0, PSIZE(GridCol));
    grid_ensure_size_nodes(grid);
    p = G_COLS(grid);
    if (p == NULL) {
        G_COLS(grid) = node;
    } else {
        for (; NEXT(p) != 0; p = NEXT(p))
            ;
        NEXT(p) = node;
    }
    return 1;
}

/* appends a zeroed 0xc cell to the row */
/* 0x4888e0 */
int grid_append_cell(char *row)
{
    void *cell;
    char *p;

    cell = mem_alloc((&DAT_00596645), PSIZE(GridCell), 0x10);
    if (cell == NULL)
        return 0;
    memset(cell, 0, PSIZE(GridCell));
    p = ROW_CELLS(row);
    if (p == NULL) {
        ROW_CELLS(row) = cell;
    } else {
        for (; NEXT(p) != 0; p = NEXT(p))
            ;
        NEXT(p) = cell;
    }
    return 1;
}

/* allocates a row with one empty cell per column */
/* 0x488960 */
int grid_new_row(void *grid, char **out_row)
{
    int i;

    *out_row = mem_alloc((&DAT_00596646), PSIZE(GridRow), 0x10);
    if (*out_row != 0) {
        memset(*out_row, 0, PSIZE(GridRow));
        for (i = 0; i < grid_get_col_count(grid); i++) {
            if (grid_append_cell(*out_row) == 0)
                goto fail;
        }
        return 1;
    }
fail:
    if (*out_row != 0)
        grid_free_row(*out_row);
    return 0;
}

/* unlinks row `row` from the list, frees it and rebuilds the order array */
/* 0x4889f0 */
int grid_remove_row_node(void *grid, int row)
{
    char *prev;
    char *cur;
    int i;

    i = 0;
    prev = NULL;
    for (cur = G_ROWS(grid); i != row && cur != NULL; cur = NEXT(cur)) {
        prev = cur;
        i++;
    }
    if (i != row)
        return 0;
    if (prev == NULL)
        G_ROWS(grid) = NEXT(cur);
    else
        NEXT(prev) = NEXT(cur);
    grid_free_row(cur);
    GI(grid, 0x84) = GI(grid, 0x84) - 1;
    grid_rebuild_order_array(grid);
    return 1;
}

/* walks the cell list of a row to column `col` */
/* 0x488a90 */
char *grid_get_cell(char *row, int col)
{
    char *p;
    int i;

    p = ROW_CELLS(row);
    if (p != NULL) {
        i = 0;
        for (; i != col && NEXT(p) != 0; p = NEXT(p))
            i++;
        if (i == col)
            return p;
    }
    return NULL;
}

/* 0x488af0 */
int grid_has_scrollbar(void *grid)
{
    if ((G8(grid, 0xb) & 4) == 0)
        return 1;
    if (G16(grid, 0x60) < grid_get_row_count(grid))
        return 1;
    return 0;
}

/* 0x488b40 */
int grid_get_scrollbar_width(void *grid)
{
    int *e = grid_style_entry(grid);
    short w, h;
    int r;

    if (e[1] == -1) {
        r = 0xf;
    } else {
        thrashed_get_image_size(e[1], &w, &h);
        r = (int)w + e[19];
    }
    return r;
}

/* 0x488bb0 */
int grid_get_scrollbar_x(void *grid)
{
    int x;

    x = G16(grid, 0xc) + G16(grid, 0x58);
    if (grid_has_scrollbar(grid) != 0)
        x = x - (grid_get_scrollbar_width(grid) + 1);
    return x;
}

/* 0x488c00 */
int grid_get_body_top(void *grid)
{
    int y;

    y = G16(grid, 0xe);
    if ((G8(grid, 0xb) & 2) == 0)
        y = y + GI(G_SIZES(grid), 0x10) - 1;
    return y;
}

/* 0x488c40 */
int grid_get_bottom(void *grid)
{
    return G16(grid, 0x5a) + G16(grid, 0xe);
}

/* 0x488c70 */
int grid_get_body_height(void *grid)
{
    int h;

    h = G16(grid, 0x5a);
    if ((G8(grid, 0xb) & 2) == 0)
        h = h - GI(G_SIZES(grid), 0x10);
    return h;
}

/* recomputes width (sum of column widths+1), visible row count and height, then the screen rect */
/* 0x488cb0 */
void grid_recalc_layout(void *grid)
{
    short visible;
    char *sizes;
    char *col;
    int width, height, avail;

    width = 1;
    for (col = G_COLS(grid); col != NULL; col = NEXT(col))
        width = width + GI(col, 0x10) + 1;
    G16(grid, 0x58) = (short)width;
    avail = G16(grid, 0x5e);
    height = 1;
    sizes = G_SIZES(grid);
    if ((G8(grid, 0xb) & 2) == 0) {
        height = GI(sizes, 0x10) + 2;
        avail = avail - (GI(sizes, 0x10) + 1);
    }
    visible = 0;
    do {
        visible = visible + 1;
        height = height + GI(NEXT(sizes), 0x10) + 1;
        avail = avail - (GI(NEXT(sizes), 0x10) + 1);
    } while (0 < avail);
    G16(grid, 0x5a) = (short)height;
    G16(grid, 0x60) = visible;
    if (grid_has_scrollbar(grid) != 0)
        G16(grid, 0x58) = G16(grid, 0x58) + (short)grid_get_scrollbar_width(grid) + 1;
    grid_update_screen_rect(grid);
}

/* 0x488db0 */
int grid_set_value_a(void *grid, int v)
{
    GI(grid, 0xa8) = v;
    return 1;
}

/* 0x488de0 */
int grid_set_value_b(void *grid, int v)
{
    GI(grid, 0xac) = v;
    return 1;
}

/* 0x488e10 */
int grid_get_value_a(void *grid, int *out)
{
    *out = GI(grid, 0xa8);
    return 1;
}

/* 0x488e40 */
int grid_get_value_b(void *grid, int *out)
{
    *out = GI(grid, 0xac);
    return 1;
}

/* 0x488e70 */
int grid_set_row_user_data(void *grid, int disp, int data)
{
    int row;
    char *node;

    row = grid_get_row_at_display_index(grid, disp);
    if (row < 0)
        return 0;
    node = grid_get_row_node(grid, row);
    if (node == NULL)
        return 0;
    GI(node, 8) = data;
    return 1;
}

/* 0x488ed0 */
int grid_get_row_user_data(void *grid, int disp, int *out)
{
    int row;
    char *node;

    row = grid_get_row_at_display_index(grid, disp);
    if (row < 0)
        return 0;
    node = grid_get_row_node(grid, row);
    if (node == NULL)
        return 0;
    *out = GI(node, 8);
    return 1;
}

/* finds the display index of the row whose user data == data (-1 when none) */
/* 0x488f30 */
int grid_find_row_by_user_data(void *grid, int *out_disp, int data)
{
    int row;
    char *node;
    int i;

    *out_disp = -1;
    i = 0;
    while (1) {
        if (grid_get_row_count(grid) <= i)
            return 0;
        row = grid_get_row_at_display_index(grid, i);
        if (row < 0)
            return 0;
        node = grid_get_row_node(grid, row);
        if (node == NULL)
            return 0;
        if (data == GI(node, 8))
            break;
        i++;
    }
    *out_disp = i;
    return 1;
}

/* 0x488fb0 */
int grid_clear_rows(void *grid)
{
    while (grid_get_row_count(grid) != 0)
        grid_remove_row_at_display_index(grid, 0);
    G16(grid, 0x64) = 0;
    return 1;
}

/* copies the text of a cell to buf (empty string when the cell is missing) */
/* 0x488ff0 */
int grid_get_cell_text(void *grid, int disp, int col, char *buf)
{
    int row;
    char *node;
    char *cell;
    int i;

    *buf = '\0';
    row = grid_get_row_at_display_index(grid, disp);
    node = grid_get_row_node(grid, row);
    if (node == NULL)
        return 0;
    cell = ROW_CELLS(node);
    if (cell == NULL)
        return 0;
    i = 0;
    for (; i != col && NEXT(cell) != 0; cell = NEXT(cell))
        i++;
    if (i != col)
        return 0;
    strcpy(buf, CELL_TEXT(cell));
    return 1;
}

/* sets/clears the highlight bit (flags bit1) of a cell */
/* 0x4890b0 */
int grid_set_cell_highlight(void *grid, int disp, int col, unsigned int on)
{
    int row;
    char *node;
    char *cell;

    row = grid_get_row_at_display_index(grid, disp);
    node = grid_get_row_node(grid, row);
    if (node == NULL)
        return 0;
    cell = grid_get_cell(node, col);
    if (cell == NULL)
        return 0;
    G8(cell, 8) = G8(cell, 8) & 0xfd;
    GI(cell, 8) = GI(cell, 8) | (on & 1) * 2;
    return 1;
}

/* replaces the text pointer of a cell (frees the old one when owned) */
/* 0x489130 */
int grid_set_cell_text_ptr(void *grid, int disp, int col, char *text, unsigned int owned)
{
    int row;
    char *node;
    char *cell;

    row = grid_get_row_at_display_index(grid, disp);
    node = grid_get_row_node(grid, row);
    if (node == NULL)
        return 0;
    cell = grid_get_cell(node, col);
    if (cell == NULL)
        return 0;
    if ((G8(cell, 8) & 1) != 0)
        mem_free(CELL_TEXT(cell));
    CELL_TEXT(cell) = text;
    G8(cell, 8) = G8(cell, 8) & 0xfe;
    GI(cell, 8) = GI(cell, 8) | (owned & 1);
    return 1;
}

/* 0x4891c0 */
void grid_set_cell_text_id(void *grid, int disp, int col, int text_id)
{
    char *text;
    unsigned int owned;

    owned = 0;
    text = text_get(text_id);
    grid_set_cell_text_ptr(grid, disp, col, text, owned);
}

/* stores an owned heap copy of s */
/* 0x489200 */
int grid_set_cell_text_copy(void *grid, int disp, int col, char *s)
{
    char *text;

    text = (char *)mem_alloc((&DAT_00596647), strlen(s) + 1, 0x10);
    if (text == NULL)
        return 0;
    strcpy(text, s);
    return grid_set_cell_text_ptr(grid, disp, col, text, 1);
}

/* vsprintf into a 1 KB buffer, then grid_set_cell_text_copy */
/* 0x489280 */
void grid_set_cell_text_printf(void *grid, int disp, int col, char *fmt, ...)
{
    char buf[1024];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);  /* the game CRT took a pointer to the arg pointer */
    va_end(ap);
    grid_set_cell_text_copy(grid, disp, col, buf);
}

/* 0x4892c0 */
void grid_set_cell_currency(void *grid, int disp, int col, float value)
{
    char buf[1024];

    fe_format_currency(buf, value);
    grid_set_cell_text_copy(grid, disp, col, buf);
}

/* n < 0: static "-" text; else text id n + 0x23b */
/* 0x489310 */
void grid_set_cell_text_id_offset(void *grid, int disp, int col, int n)
{
    if (n < 0) {
        grid_set_cell_text_ptr(grid, disp, col, (&DAT_00596648), 0);
        return;
    }
    grid_set_cell_text_id(grid, disp, col, n + 0x23b);
}

/* like grid_set_cell_text_id_offset, but n == 0 with locale setting 2 uses text id 0x23a */
/* 0x489360 */
void grid_set_cell_text_id_offset_alt(void *grid, int disp, int col, int n)
{
    int id;

    if (n < 0) {
        grid_set_cell_text_ptr(grid, disp, col, (&DAT_0059664a), 0);
        return;
    }
    if (n == 0 && gamedata_get_locale_setting() == 2)
        id = 0x23a;
    else
        id = n + 0x23b;
    grid_set_cell_text_id(grid, disp, col, id);
}

/* 0x4893d0 */
int grid_remove_row_at_display_index(void *grid, int disp)
{
    int row;

    if (grid_get_row_count(grid) - 1 < disp)
        return 0;
    row = grid_get_row_at_display_index(grid, disp);
    return grid_remove_row_node(grid, row);
}

/* appends a new row with the given user data; *out_index = new row index */
/* 0x489410 */
int grid_add_row(void *grid, int *out_index, int user_data)
{
    char *row;
    int r;

    r = 0;
    if (grid_new_row(grid, &row) != 0) {
        GI(row, 8) = user_data;
        grid_append_row_node(grid, row);
        if (out_index != NULL) {
            r = grid_get_row_count(grid);
            *out_index = r - 1;
        }
        r = 1;
    }
    return r;
}

/* adds an empty cell to every row and a column node (width 0x1e, align 1) */
/* 0x489460 */
int grid_add_column(void *grid)
{
    char *row;
    int i;

    i = 0;
    while (1) {
        row = grid_get_row_node(grid, i);
        if (row == NULL)
            break;
        grid_append_cell(row);
        i++;
    }
    grid_append_column_node(grid);
    GI(grid, 0x88) = GI(grid, 0x88) + 1;
    grid_set_column_width(grid, grid_get_col_count(grid) - 1, 0x1e);
    grid_set_column_align(grid, grid_get_col_count(grid) - 1, 1);
    grid_recalc_layout(grid);
    return 1;
}

/* 0x4894f0 */
int grid_relayout_if_multicol(void *grid)
{
    if (grid_get_col_count(grid) < 2)
        return 0;
    grid_recalc_layout(grid);
    return 1;
}

/* 0x489520 */
int grid_get_selected_row(void *grid)
{
    if (grid_get_row_count(grid) == 0)
        return -1;
    return G16(grid, 0x64);
}

/* 0x489550 */
int grid_get_selected_col(void *grid)
{
    if (grid_get_col_count(grid) == 0)
        return -1;
    return G16(grid, 0x66);
}

/* 0x489580 */
int grid_set_selection(void *grid, int row, int col)
{
    if (grid_get_row_count(grid) - 1 < row)
        return 0;
    if (grid_get_col_count(grid) - 1 < col)
        return 0;
    G16(grid, 0x64) = (short)row;
    G16(grid, 0x66) = (short)col;
    grid_scroll_to_selection(grid);
    return 1;
}

/* flag +0xb bit 0x10 set = not sortable; returns the OLD dword&0x10000000 */
/* 0x4895e0 */
unsigned int grid_set_sortable(void *grid, int enable)
{
    unsigned int old;

    old = GU(grid, 8) & 0x10000000;
    G8(grid, 0xb) = G8(grid, 0xb) & 0xef;
    if (enable == 0)
        G8(grid, 0xb) = G8(grid, 0xb) | 0x10;
    return old;
}

/* 0x489620 */
int grid_set_select_mode(void *grid, int mode)
{
    int old;

    old = GI(grid, 0xb4);
    GI(grid, 0xb4) = mode;
    return old;
}

/* flag +0xb bit 4 set = scroll bar hidden; relayout; returns the OLD dword&0x4000000 */
/* 0x489650 */
unsigned int grid_set_scrollbar_visible(void *grid, int show)
{
    unsigned int old;

    old = GU(grid, 8) & 0x4000000;
    G8(grid, 0xb) = G8(grid, 0xb) & 0xfb;
    if (show == 0)
        G8(grid, 0xb) = G8(grid, 0xb) | 4;
    grid_recalc_layout(grid);
    return old;
}

/* flag +0xb bit 2 set = header hidden; relayout; returns the OLD dword&0x2000000 */
/* 0x489690 */
unsigned int grid_set_header_visible(void *grid, int show)
{
    unsigned int old;

    old = GU(grid, 8) & 0x2000000;
    G8(grid, 0xb) = G8(grid, 0xb) & 0xfd;
    if (show == 0)
        G8(grid, 0xb) = G8(grid, 0xb) | 2;
    grid_recalc_layout(grid);
    return old;
}

/* 0x4896d0 */
int grid_set_column_title_ptr(void *grid, int col, char *title, int owned)
{
    char *node;

    node = grid_get_column_node(grid, col);
    if (node == NULL)
        return 0;
    if (COL_TITLE(node) != 0 && GI(node, 8) != 0)
        mem_free(COL_TITLE(node));
    COL_TITLE(node) = title;
    GI(node, 8) = owned;
    return 1;
}

/* 0x489740 */
int grid_set_column_title_id(void *grid, int col, int text_id)
{
    char *node;

    node = grid_get_column_node(grid, col);
    if (node == NULL)
        return 0;
    if (COL_TITLE(node) != 0 && GI(node, 8) != 0)
        mem_free(COL_TITLE(node));
    COL_TITLE(node) = text_get(text_id);
    GI(node, 8) = 0;
    return 1;
}

/* 0x4897b0 */
int grid_set_column_width(void *grid, int col, int width)
{
    char *node;

    node = grid_get_column_node(grid, col);
    if (node == NULL)
        return 0;
    GI(node, 0x10) = width;
    grid_recalc_layout(grid);
    return 1;
}

/* sets the height of the row size node (second node of list +0xdc) */
/* 0x489800 */
int grid_set_row_height(void *grid, int h)
{
    char *node;

    grid_ensure_size_nodes(grid);
    node = G_SIZES(grid);
    if (node != NULL)
        node = NEXT(node);
    if (node != NULL)
        GI(node, 0x10) = h;
    grid_recalc_layout(grid);
    return 1;
}

/* 0x489850 */
int grid_set_column_sort_type(void *grid, int col, int type)
{
    char *node;

    node = grid_get_column_node(grid, col);
    if (node == NULL)
        return 0;
    GI(node, 0x14) = type;
    return 1;
}

/* 0x489890 */
int grid_get_column_align(void *grid, int col, int *out)
{
    char *node;

    node = grid_get_column_node(grid, col);
    if (node == NULL)
        return 0;
    *out = GI(node, 0xc);
    return 1;
}

/* 0x4898d0 */
int grid_set_column_align(void *grid, int col, int flags)
{
    char *node;

    node = grid_get_column_node(grid, col);
    if (node == NULL)
        return 0;
    GI(node, 0xc) = flags;
    return 1;
}

/* 0x489910 */
void grid_set_sort_column(void *grid, int col, int ascending)
{
    char *node;

    GI(grid, 0x8c) = col;
    if (-1 < col) {
        node = grid_get_column_node(grid, col);
        GI(node, 0x18) = ascending;
    }
    grid_sort_rows(grid);
}

/* qsort comparator on order-array entries (row indices) of the grid in g_sort_grid; compares the
   cell text of the sort column by the column sort type; unsorted (-1): by row node address */
/* 0x489980 */
int grid_sort_compare(int *a, int *b)
{
    char *rowa;
    char *rowb;
    char *col;
    char *cella;
    char *cellb;
    char *tmp;
    char *sa;
    char *sb;
    int va, vb;

    if (GI(SORT_GRID, 0x8c) == -1) {
        rowa = grid_get_row_node(SORT_GRID, *a);
        rowb = grid_get_row_node(SORT_GRID, *b);
        if ((uintptr_t)rowa < (uintptr_t)rowb)
            return -1;
        if ((uintptr_t)rowb < (uintptr_t)rowa)
            return 1;
    } else {
        col = grid_get_column_node(SORT_GRID, GI(SORT_GRID, 0x8c));
        cella = grid_get_cell(grid_get_row_node(SORT_GRID, *a), GI(SORT_GRID, 0x8c));
        cellb = grid_get_cell(grid_get_row_node(SORT_GRID, *b), GI(SORT_GRID, 0x8c));
        if (GI(col, 0x18) == 0) {
            tmp = cellb;
            cellb = cella;
            cella = tmp;
        }
        sa = CELL_TEXT(cella);
        if (sa == NULL)
            sa = (&DAT_0059664c);
        sb = CELL_TEXT(cellb);
        if (sb == NULL)
            sb = (&DAT_0059664d);
        switch (GI(col, 0x14)) {
        case 0:
            return strcmp(sa, sb);
        case 1:
            if (sscanf(sa, "%d", &va) != 1)
                va = 0;
            if (sscanf(sb, "%d", &vb) != 1)
                vb = 0;
            return va - vb;
        case 2:
            /* "%f" scanned into int slots: the original subtracts the float bit patterns */
            if (sscanf(sa, "%f", (float *)&va) != 1)
                va = 0;
            if (sscanf(sb, "%f", (float *)&vb) != 1)
                vb = 0;
            return va - vb;
        case 3:
            return fe_compare_time_strings(sa, sb);
        case 4:
            return fe_compare_date_strings(sa, sb);
        case 5:
            return fe_compare_float_strings(sa, sb);
        }
    }
    return 0;
}

/* resets the order array to identity, sorts it with grid_sort_compare, restores the selection */
/* 0x489b80 */
int grid_sort_rows(void *grid)
{
    int *order;
    char *sel_node;
    int row, idx, i;

    row = grid_get_selected_row(grid);
    row = grid_get_row_at_display_index(grid, row);
    sel_node = grid_get_row_node(grid, row);
    order = G_ORDER(grid);
    for (i = 0; grid_get_row_count(grid) > i; i++)
        order[i] = i;
    if (GI(grid, 0x8c) != -2) {
        SORT_GRID = grid;
        nfs4_qsort(order, grid_get_row_count(grid), 4, (int (*)(const void *, const void *))grid_sort_compare);
        row = grid_find_row_index_of_node(grid, sel_node);
        idx = grid_find_display_index_of_row(grid, row);
        grid_set_selection(grid, idx, grid_get_selected_col(grid));
    }
    return 1;
}

/* y -> visible row index (-1 outside the body) */
/* 0x489c70 */
int grid_hit_test_row(void *grid, int y)
{
    int top;
    char *sizes;

    top = G16(grid, 0xe);
    if (y < top)
        return -1;
    if (top + G16(grid, 0x5a) < y)
        return -1;
    sizes = G_SIZES(grid);
    top = G16(grid, 0xe);
    if ((G8(grid, 0xb) & 2) == 0)
        top = top + GI(sizes, 0x10);
    if (y - top < 0)
        return -1;
    return (y - top) / GI(NEXT(sizes), 0x10);
}

/* x -> column index (-1 when on a border or outside) */
/* 0x489d20 */
int grid_hit_test_column(void *grid, int x)
{
    int left;
    char *col;
    int idx, cx;

    left = G16(grid, 0xc);
    if (left <= x && x <= left + G16(grid, 0x58)) {
        col = G_COLS(grid);
        idx = 0;
        cx = G16(grid, 0xc);
        for (; col != NULL; col = NEXT(col)) {
            if (cx < x && x < cx + GI(col, 0x10))
                return idx;
            cx = cx + GI(col, 0x10) + 1;
            idx++;
        }
    }
    return -1;
}

/* draws the column titles and the sort marker; the result is junk (the previous column index, or
   `col` when empty) exactly like the original's leftover EAX */
/* 0x489dc0 */
uintptr_t grid_draw_header(void *grid, char *col, int x, int y, unsigned int color, int unused, int font)
{
    (void)unused;
    unsigned char buf[256];
    char *cur;
    int cx;
    int idx;
    uintptr_t ret;
    int my;
    int tx;
    int tw;

    cur = col;
    cx = x;
    idx = 0;
    ret = (uintptr_t)col;
    for (;;) {
        if (cur == NULL)
            return ret;
        tx = cx;
        my = y + 1;
        if ((G8(grid, 0xb) & 0x10) == 0 && GI(grid, 0x8c) == idx) {
            if (GI(cur, 0x18) != 0)
                my = y + 6;
            thrashed_fill_rect_hgradient(cx, my, cx + 5, my + 5, 0xffff0000, 0xffff0000);
        }
        if (COL_TITLE(cur) != 0) {
            strcpy((char *)buf, COL_TITLE(cur));
            tw = (short)fe_text_width((char *)buf, font);
            if ((cx + GI(cur, 0x10) / 2) - tw / 2 <= cx + 5)
                tx = cx + 6;
            fe_draw_text_aligned(buf, tx + GI(cur, 0x10) / 2, y, font, 2, color | 0xff000000);
        }
        cx = cx + GI(cur, 0x10) + 1;
        cur = NEXT(cur);
        ret = (uintptr_t)idx;
        idx++;
    }
}

/* draws one row of cells; result is junk (head cell, then the previous column index) like the
   original's leftover EAX. The last 3 stack arguments are popped but never read. */
/* 0x489f40 */
uintptr_t grid_draw_row(char *row, char *col, int x, int y, int selected_row, int selected_col,
                   unsigned int color, unsigned int sel_color, int unused1, int unused2, int unused3)
{
    (void)unused1;
    (void)unused2;
    (void)unused3;
    unsigned char buf[256];
    char *cell;
    int cx;
    int idx;
    uintptr_t ret;
    unsigned int c;
    int dx;
    int align;

    cell = ROW_CELLS(row);
    cx = x;
    ret = (uintptr_t)cell;
    idx = 0;
    for (;;) {
        if (cell == NULL)
            return ret;
        if (CELL_TEXT(cell) != 0) {
            strcpy((char *)buf, CELL_TEXT(cell));
            c = color;
            if (selected_row != 0 || selected_col == idx)
                c = sel_color;
            if ((G8(cell, 8) & 2) == 0 || ((*(unsigned int *)&g_ticks) & 8) != 0)
                c = c | 0xff000000;
            else
                c = 0xffffffff;
            fe_text_truncate_ellipsis((char *)buf, GI(col, 0x10) - 2, 0x12);
            if ((G8(col, 0xc) & 1) == 0) {
                if ((G8(col, 0xc) & 4) == 0) {
                    align = 1;
                    dx = cx + GI(col, 0x10);
                } else {
                    align = 2;
                    dx = cx + GI(col, 0x10) / 2;
                }
            } else {
                align = 0;
                dx = cx;
            }
            fe_draw_text_aligned(buf, dx, y, 0x12, align, c);
        }
        cx = cx + GI(col, 0x10) + 1;
        cell = NEXT(cell);
        col = NEXT(col);
        ret = (uintptr_t)idx;
        idx++;
    }
}

/* per-channel c0 + (c1 - c0) * t with t clamped to 0..1 (truncated) */
/* 0x48a0d0 */
unsigned int grid_lerp_color(float t, unsigned int c0, unsigned int c1)
{
    unsigned int result;
    CC_F32 float fd;
    int d, i, v;
    int b0, b1;

    /* the original's fcom/sahf/jae sends NaN to the "t < 0" branch (result 0) */
    if ((*(unsigned int *)&t & 0x7fffffff) > 0x7f800000)
        t = 0.0f;
    else if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    for (i = 0; i < 4; i++) {
        b1 = (c1 >> (i * 8)) & 0xff;
        b0 = (c0 >> (i * 8)) & 0xff;
        d = b1 - b0;
        fd = (float)d;
        v = (int)(b0 + fd * t);
        ((unsigned char *)&result)[i] = (unsigned char)v;
    }
    return result;
}

/* draws the whole grid: background, header, visible rows, separators, border, scroll bar */
/* 0x48a170 */
int grid_draw(void *grid, int focused)
{
    int rows;
    short y;
    int sbw;
    unsigned int c_row;
    unsigned int c_right;
    int hdr;
    char *sizes;
    char *rowsize;
    char *cols;
    short i;
    int disp;
    int row;
    int rh;
    int sel_row;
    int sel_col;
    unsigned int mode;
    char *node;
    int cx;
    int top, bottom, sbx, sbwidth;
    int idx;
    unsigned int lerp;
    int gy;
    int gx;
    unsigned int sbcolor;
    int arrow_x, arrow_y;
    int hot;
    int ret;

    rows = grid_get_row_count(grid);
    fe_text_get_extent((&DAT_0059665a), 0x12, NULL, &DAT_00728b08);
    y = G16(grid, 0xe);
    sbw = 0;
    if (grid_has_scrollbar(grid) != 0)
        sbw = grid_get_scrollbar_width(grid) + 1;
    c_row = GU(grid, 0x6c);
    c_right = GU(grid, 0x74);
    if (focused != 0 && (G8(grid, 0xb) & 0x20) == 0)
        c_row = GU(grid, 0x7c);
    if (((*(unsigned int *)&g_render_flags) & 1) == 0) {
        gy = G16(grid, 0xe);
        gx = G16(grid, 0xc);
        thrashed_fill_rect_hgradient(gx, gy, (G16(grid, 0x58) + gx) - sbw, gy + G16(grid, 0x5a),
                                     GU(grid, 0x70), GU(grid, 0x70));
    }
    sizes = G_SIZES(grid);
    hdr = GI(sizes, 0x10);
    if ((G8(grid, 0xb) & 2) == 0) {
        grid_draw_header(grid, G_COLS(grid), G16(grid, 0xc) + 1, y, GU(grid, 0xa4),
                         GI(grid, 0x74), GI(grid, 0xa0));
        y = (short)(y + hdr);
        gx = G16(grid, 0xc);
        thrashed_fill_rect_hgradient(gx, y, (G16(grid, 0x58) + gx) - sbw, y + 1, GU(grid, 0x74),
                                     GU(grid, 0x74));
    } else {
        hdr = 0;
    }
    rowsize = NEXT(sizes);
    cols = G_COLS(grid);
    for (i = 0; i < G16(grid, 0x60) && (disp = G16(grid, 0x62)) + i <= rows - 1; i = i + 1) {
        disp = disp + i;
        row = grid_get_row_at_display_index(grid, disp);
        node = grid_get_row_node(grid, row);
        rh = GI(rowsize, 0x10);
        if (G16(grid, 0x5a) < (rh + y) - G16(grid, 0xe))
            break;
        sel_row = 0;
        sel_col = -1;
        mode = grid_get_select_mode(grid);
        if (mode != 0) {
            if (mode < 2) {
                if (G16(grid, 0x62) + (int)i == G16(grid, 0x64))
                    sel_row = 1;
            } else if (mode == 2 && G16(grid, 0x62) + (int)i == G16(grid, 0x64)) {
                sel_col = G16(grid, 0x66);
            }
        }
        grid_draw_row(node, cols, G16(grid, 0xc) + 1, y, sel_row, sel_col, GU(grid, 0x6c),
                      GU(grid, 0x78), GI(grid, 0x7c), GI(grid, 0x74), GI(grid, 0x7c));
        y = (short)(y + rh);
        if ((int)i != G16(grid, 0x60) - 1 && (G8(grid, 0xb) & 1) == 0) {
            gx = G16(grid, 0xc);
            thrashed_fill_rect_hgradient(gx, y, (G16(grid, 0x58) + gx) - sbw, y + 1, c_row, c_right);
        }
    }
    if ((G8(grid, 0xb) & 1) == 0) {
        node = G_COLS(grid);
        cx = G16(grid, 0xc);
        top = grid_get_body_top(grid);
        bottom = grid_get_bottom(grid);
        idx = 0;
        for (; node != NULL; node = NEXT(node)) {
            lerp = grid_lerp_color((float)((cx - G16(grid, 0xc)) / G16(grid, 0x58)), c_row, c_right);
            if (idx != 0)
                thrashed_fill_rect_hgradient(cx, top + 1, cx + 1, bottom, lerp, c_right);
            cx = cx + GI(node, 0x10) + 1;
            idx++;
        }
    }
    if ((G8(grid, 0xb) & 0x40) == 0) {
        gy = G16(grid, 0xe);
        gx = G16(grid, 0xc);
        thrashed_fill_rect_hgradient(gx, gy + hdr, (G16(grid, 0x58) + gx) - sbw, hdr + gy + 1, c_row, c_right);
        gy = G16(grid, 0xe) + G16(grid, 0x5a);
        gx = G16(grid, 0xc);
        thrashed_fill_rect_hgradient(gx, gy - 1, (G16(grid, 0x58) + gx) - sbw, gy, c_row, c_right);
        gy = G16(grid, 0xe);
        gx = G16(grid, 0xc);
        thrashed_fill_rect_hgradient(gx, gy + hdr, gx + 1, gy + G16(grid, 0x5a), c_row, c_row);
        gy = G16(grid, 0xe);
        gx = G16(grid, 0xc) + G16(grid, 0x58);
        thrashed_fill_rect_hgradient((gx - 1) - sbw, gy + hdr + 1, gx - sbw, gy + G16(grid, 0x5a), c_right, c_right);
    }
    top = grid_get_body_top(grid);
    bottom = grid_get_bottom(grid);
    sbx = grid_get_scrollbar_x(grid);
    sbwidth = grid_get_scrollbar_width(grid);
    hot = 0;
    if (G16(grid, 0x62) != 0 || G16(grid, 0x60) < rows)
        hot = 1;
    sbcolor = 0xff505050;
    if (hot)
        sbcolor = 0xff0849bd;
    ret = grid_has_scrollbar(grid);
    if (ret != 0) {
        thrashed_fill_rect_hgradient(sbx, top + 6, sbx + sbwidth, bottom - 0xc, sbcolor, sbcolor);
        arrow_x = cl_mouse_x;
        arrow_y = cl_mouse_y;
        if (!hot) {
            arrow_x = -1;
            arrow_y = -1;
        }
        grid_draw_scroll_arrow(grid, 1, arrow_x, arrow_y);
        grid_draw_scroll_arrow(grid, 0, arrow_x, arrow_y);
    }
    return 0;
}

/* puts the mouse on the selected row at the right edge of the grid */
/* 0x48a740 */
void grid_move_mouse_to_selection(void *grid)
{
    char *rowsize;
    int y;
    int n;
    int sb;

    y = G16(grid, 0xe);
    if ((G8(grid, 0xb) & 2) == 0)
        y = y + GI(G_SIZES(grid), 0x10);
    rowsize = NEXT(G_SIZES(grid));
    for (n = G16(grid, 0x64) - G16(grid, 0x62); n != 0; n = n - 1)
        y = y + GI(rowsize, 0x10);
    cl_mouse_y = y + GI(rowsize, 0x10) / 2;
    cl_mouse_x = G16(grid, 0x58) + G16(grid, 0xc) - 5;
    if (1 < G16(grid, 0x60)) {
        sb = 0;
        if (grid_has_scrollbar(grid) != 0)
            sb = grid_get_scrollbar_width(grid);
        cl_mouse_x = cl_mouse_x - sb;
    }
    mouse_set_position(grid, cl_mouse_x, cl_mouse_y);
}

/* 0x48a830 */
void grid_scroll_to_selection(void *grid)
{
    if (G16(grid, 0x64) < G16(grid, 0x62))
        G16(grid, 0x62) = G16(grid, 0x64);
    if (G16(grid, 0x62) + G16(grid, 0x60) - 1 < G16(grid, 0x64))
        G16(grid, 0x62) = G16(grid, 0x64) - (G16(grid, 0x60) - 1);
}

/* 0x48a8a0 */
void grid_clamp_selection_to_view(void *grid)
{
    if (G16(grid, 0x64) < G16(grid, 0x62))
        G16(grid, 0x64) = G16(grid, 0x62);
    if (G16(grid, 0x62) + G16(grid, 0x60) - 1 < G16(grid, 0x64))
        G16(grid, 0x64) = G16(grid, 0x62) + G16(grid, 0x60) - 1;
}

/* mode 0: scroll the view down one row, else move the selection down; returns `ret` untouched */
/* 0x48a910 */
void *grid_scroll_down(void *grid, void *ret, int from_mouse)
{
    if (grid_get_select_mode(grid) == 0) {
        G16(grid, 0x62) = G16(grid, 0x62) + 1;
        if (grid_get_row_count(grid) - G16(grid, 0x60) < G16(grid, 0x62))
            G16(grid, 0x62) = (short)grid_get_row_count(grid) - G16(grid, 0x60);
        if (G16(grid, 0x62) < 0)
            G16(grid, 0x62) = 0;
        grid_clamp_selection_to_view(grid);
    } else {
        G16(grid, 0x64) = G16(grid, 0x64) + 1;
        if (grid_get_row_count(grid) - 1 < G16(grid, 0x64))
            G16(grid, 0x64) = (short)grid_get_row_count(grid) - 1;
        if (G16(grid, 0x62) + G16(grid, 0x60) - 1 < G16(grid, 0x64)) {
            G16(grid, 0x62) = G16(grid, 0x62) + 1;
            if (grid_get_row_count(grid) - G16(grid, 0x60) < G16(grid, 0x62))
                G16(grid, 0x62) = (short)grid_get_row_count(grid) - G16(grid, 0x60);
            if (G16(grid, 0x62) < 0)
                G16(grid, 0x62) = 0;
        }
    }
    if (from_mouse == 0)
        grid_move_mouse_to_selection(grid);
    return ret;
}

/* 0x48aa60 */
void *grid_scroll_up(void *grid, void *ret, int from_mouse)
{
    if (grid_get_select_mode(grid) == 0) {
        G16(grid, 0x62) = G16(grid, 0x62) - 1;
        if (G16(grid, 0x62) < 0)
            G16(grid, 0x62) = 0;
        grid_clamp_selection_to_view(grid);
    } else {
        G16(grid, 0x64) = G16(grid, 0x64) - 1;
        if (G16(grid, 0x64) < 0)
            G16(grid, 0x64) = 0;
        if (G16(grid, 0x64) < G16(grid, 0x62))
            G16(grid, 0x62) = G16(grid, 0x64);
    }
    if (from_mouse == 0)
        grid_move_mouse_to_selection(grid);
    return ret;
}

/* 0 outside the scroll bar, 1 up arrow, 2 track, 3 down arrow (coordinates relative to the entry screen) */
/* 0x48ab00 */
int grid_hit_test_scrollbar(void *grid, int x, int y)
{
    void *screen;

    screen = menu_get_entry_screen(grid);
    if (G16(grid, 0x60) == 1)
        return 0;
    if (x < grid_get_scrollbar_x(grid) + (GI(screen, 0x20) >> 16))
        return 0;
    if (y < grid_get_body_top(grid) + (GI(screen, 0x22) >> 16) + 0xf)
        return 1;
    if (y < grid_get_bottom(grid) + (GI(screen, 0x22) >> 16) - 0xf)
        return 2;
    return 3;
}

/* click on a column title: toggles/sets the sort column, then calls the click callback (+0x80)
   with (grid, screen, 1, column) */
/* 0x48aba0 */
int grid_handle_header_click(void *grid, int x, int y)
{
    int col;
    char *node;

    if ((G8(grid, 0xb) & 2) != 0)
        return 0;
    if (grid_get_body_top(grid) <= y)
        return 0;
    col = grid_hit_test_column(grid, x);
    if (col == -1)
        return 0;
    if ((G8(grid, 0xb) & 0x10) == 0) {
        node = grid_get_column_node(grid, col);
        if (col == GI(grid, 0x8c))
            GI(node, 0x18) = (GI(node, 0x18) == 0);
        grid_set_sort_column(grid, col, GI(node, 0x18));
    }
    if (G_CLICK(grid) != 0)
        return G_CLICK(grid)(grid, menu_get_entry_screen(grid), 1, col);
    return 1;
}

/* 1 if there is a scroll bar and the point hits it (the original passes y twice from the key
   handler, see grid_key_handler) */
/* 0x48ac90 */
int grid_scrollbar_hit(void *grid, int x, int y)
{
    int r;

    r = 0;
    if (grid_has_scrollbar(grid) != 0) {
        if (grid_hit_test_scrollbar(grid, x, y) != 0)
            r = 1;
    }
    return r;
}

/* keys: 0xd = click (header, body, scroll bar), 0x4800 = up, 0x5000 = down; returns 2 when handled.
   Original bug reproduced: grid_scrollbar_hit gets (y, y) instead of (x, y). */
/* 0x48acd0 */
int grid_key_handler(void *grid, void *screen, unsigned short key)
{
    int r;
    int x, y;
    unsigned int sb;

    r = 0;
    x = cl_mouse_x - (GI(screen, 0x20) >> 16);
    y = cl_mouse_y - (GI(screen, 0x22) >> 16);
    if (grid_get_row_count(grid) != 0 && 0xc < key) {
        if (key < 0xe) {
            r = 2;
            if (grid_handle_header_click(grid, x, y) != 0)
                return 2;
            if (grid_scrollbar_hit(grid, y, y) == 0 && (G8(grid, 0xa) & 0x80) == 0)
                grid_handle_body_click(grid, screen, cl_mouse_x, cl_mouse_y, 0);
            if (G16(grid, 0x60) >= grid_get_row_count(grid))
                return 2;
            sb = grid_hit_test_scrollbar(grid, cl_mouse_x, cl_mouse_y);
            if (sb != 0) {
                if (sb < 2) {
                    grid_scroll_up(grid, screen, 1);
                    return 2;
                }
                if (sb == 3) {
                    grid_scroll_down(grid, screen, 1);
                    return 2;
                }
                return 2;
            }
        } else if (0x47ff < key) {
            if (key < 0x4801) {
                grid_scroll_up(grid, screen, 0);
                return 2;
            }
            if (key == 0x5000) {
                grid_scroll_down(grid, screen, 0);
                return 2;
            }
        }
    }
    return r;
}

/* copies the grid rect (x, y, w, h shorts) into +0x28/+0x26/+0x2a/+0x2c of the same struct */
/* 0x48ae90 */
void *grid_copy_rect_to_screen(void *grid, void *ret)
{
    G16(grid, 0x28) = G16(grid, 0xc);
    G16(grid, 0x26) = G16(grid, 0xe);
    G16(grid, 0x2a) = G16(grid, 0x58);
    G16(grid, 0x2c) = G16(grid, 0x5a);
    return ret;
}

/* 0x48aef0 */
int grid_update_screen_rect(void *grid)
{
    void *screen;

    screen = menu_get_entry_screen(grid);
    grid_copy_rect_to_screen(grid, screen);
    return 0;
}

/* 0x48af20 */
void *grid_load_style_images_cb(void *grid)
{
    grid_load_style_images(grid);
    return grid;
}

/* default selection/size/font/colour values, first column, header shown, select mode 1 (0 if flag 0x80) */
/* 0x48af50 */
void grid_init_defaults(void *grid)
{
    G16(grid, 0x64) = 0;
    G16(grid, 0x62) = 0;
    if (G16(grid, 0x60) == 0)
        G16(grid, 0x60) = 3;
    if (G16(grid, 0x58) == 0)
        G16(grid, 0x58) = 0x118;
    if (GI(grid, 0xa0) == 0)
        GI(grid, 0xa0) = 0x12;
    if (GI(grid, 0xa4) == 0)
        GI(grid, 0xa4) = -1;
    if (GI(grid, 0xac) == 0)
        GI(grid, 0xac) = 1;
    if (grid_get_col_count(grid) == 0)
        grid_add_column(grid);
    if ((G8(grid, 0xb) & 2) == 0)
        grid_set_header_visible(grid, 1);
    grid_set_select_mode(grid, 1);
    if ((G8(grid, 0xb) & 0x80) != 0)
        grid_set_select_mode(grid, 0);
    grid_ensure_size_nodes(grid);
    grid_set_style(grid, 0);
}

/* 0x48b050 */
int grid_cb_return_zero(void)
{
    return 0;
}

/* 0x48b090 */
void *grid_clear_rows_cb(void *grid)
{
    grid_clear_rows(grid);
    return grid;
}

/* 0x48b0c0 */
void grid_free_cb(void *grid)
{
    grid_free_all(grid);
}

/* click in the body: selects the cell under (x, y) and calls the click callback (+0x80) with
   (grid, screen, 0, (col << 16) + row). The 5th stack argument is ignored. */
/* 0x48b0e0 */
int grid_handle_body_click(void *grid, void *screen, int x, int y, int unused)
{
    (void)unused;
    int col, row;
    int r;

    r = 0;
    col = grid_hit_test_column(grid, x);
    if (col < 0) {
        r = 0;
    } else {
        row = grid_hit_test_row(grid, y);
        if (col < 0 || row < 0)
            return 0;
        row = row + G16(grid, 0x62);
        if (grid_get_row_count(grid) - 1 < row)
            return 0;
        G16(grid, 0x64) = (short)row;
        G16(grid, 0x66) = (short)col;
        if (G_CLICK(grid) != 0)
            r = G_CLICK(grid)(grid, screen, 0, (col << 16) + row);
    }
    return r;
}

/* debug test-menu callbacks on the global test grid */
/* 0x48b1c0 */
int grid_test_toggle_border(void)
{
    G8(TEST_GRID, 0xb) = G8(TEST_GRID, 0xb) ^ 0x40;
    return 0;
}

/* 0x48b1f0 */
int grid_test_toggle_row_lines(void)
{
    G8(TEST_GRID, 0xb) = G8(TEST_GRID, 0xb) ^ 1;
    return 0;
}

/* 0x48b220 */
int grid_test_toggle_scrollbar(void)
{
    g_test_scrollbar = (g_test_scrollbar == 0);
    grid_set_scrollbar_visible(TEST_GRID, g_test_scrollbar);
    return 0;
}

/* 0x48b270 */
int grid_test_toggle_sortable(void)
{
    g_test_sortable = (g_test_sortable == 0);
    grid_set_sortable(TEST_GRID, g_test_sortable);
    return 0;
}

/* 0x48b2c0 */
int grid_test_cycle_select_mode(void)
{
    GI(TEST_GRID, 0xb4) = (GI(TEST_GRID, 0xb4) + 1) % 3;
    return 0;
}

/* 0x48b320 */
int grid_test_toggle_header(void)
{
    g_test_header = (g_test_header == 0);
    grid_set_header_visible(TEST_GRID, g_test_header);
    return 0;
}

/* adds a column titled "Head %d", width 0x28, and fills it with "Cell(%d,%d)" texts */
/* 0x48b360 */
int grid_test_add_column(void *unused)
{
    (void)unused;
    char buf[40];
    char *text;
    int i;

    grid_add_column(TEST_GRID);
    sprintf(buf, "Head %d", grid_get_col_count(TEST_GRID) - 1);
    text = (char *)mem_alloc((&DAT_00596665), strlen(buf) + 1, 0x10);
    strcpy(text, buf);
    grid_set_column_title_ptr(TEST_GRID, grid_get_col_count(TEST_GRID) - 1, text, 1);
    grid_set_column_width(TEST_GRID, grid_get_col_count(TEST_GRID) - 1, 0x28);
    for (i = 0; grid_get_row_count(TEST_GRID) > i; i++) {
        sprintf(buf, "Cell(%d,%d)", i, grid_get_col_count(TEST_GRID) - 1);
        text = (char *)mem_alloc((&DAT_00596672), strlen(buf) + 1, 0x10);
        strcpy(text, buf);
        grid_set_cell_text_ptr(TEST_GRID, i, grid_get_col_count(TEST_GRID) - 1, text, 1);
    }
    return 0;
}

/* 0x48b4d0 */
int grid_test_relayout(void)
{
    grid_get_col_count(TEST_GRID);
    grid_relayout_if_multicol(TEST_GRID);
    return 0;
}

/* 0x48b510 */
int grid_test_relayout_if_cols(void)
{
    if (1 < grid_get_col_count(TEST_GRID))
        grid_relayout_if_multicol(TEST_GRID);
    return 0;
}

/* hides the header and adds 10 rows of "Cell(%d,%d)" texts */
/* 0x48b550 */
int grid_test_fill_rows(void *grid)
{
    char buf[40];
    char *text;
    int out;
    int r, c;

    grid_set_header_visible(grid, 1);
    for (r = 0; r <= 9; r++) {
        grid_add_row(grid, &out, r);
        for (c = 0; grid_get_col_count(grid) > c; c++) {
            sprintf(buf, "Cell(%d,%d)", r, c);
            text = (char *)mem_alloc((&DAT_0059667f), strlen(buf) + 1, 0x10);
            strcpy(text, buf);
            grid_set_cell_text_ptr(grid, r, c, text, 1);
        }
    }
    return 0;
}

/* 0x48b630 */
int grid_cb_return_zero_b(void)
{
    return 0;
}

/* 0x48b650 */
int grid_test_bind_instance(MenuScreen *screen)
{
    screen->uibind_table = NFS4_BLK(g_test_grid);   /* the table lies in the data block, and the name reads the mirror: its block address (R09b T06) */
    return 0;
}

/* 0x48b680 */
int grid_cb_return_zero_c(void)
{
    return 0;
}

/* 0x48b6a0 */
int grid_test_set_flag_on_entries(void)
{
    grid_get_col_count(TEST_GRID);
    G8(TEST_ENTRY_A, 8) = G8(TEST_ENTRY_A, 8) & 0xfe;
    G8(TEST_ENTRY_A, 8) = G8(TEST_ENTRY_A, 8) | 1;
    G8(TEST_ENTRY_B, 8) = G8(TEST_ENTRY_B, 8) & 0xfe;
    G8(TEST_ENTRY_B, 8) = G8(TEST_ENTRY_B, 8) | 1;
    return 0;
}

/* 0x48b700 */
int grid_cb_return_zero_d(void)
{
    return 0;
}
