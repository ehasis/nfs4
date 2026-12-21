/* seg099: standings screen widget (race results table with sortable columns, lap popups) and its
   slide-in "popup" table variant driven by a callback at widget+0x74. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* widget fields are shorts at fixed offsets */
#define W16(w, off) (*(short *)((char *)(w) + (off)))
#define WPTR(w, off) ((short *)((char *)(w) + (off)))


/* callback of the popup table (widget+0x74): cmd in EAX, a in EDX, b in EBX, widget in ECX */
typedef int (*PopupCb)(int cmd, int a, void *b, char *widget);
#define POPUP_CB(w) (*(PopupCb *)PSLOT(MenuEntry, w, 0x74))   /* the widget: a menu entry (R09b) */

/* 8-byte rect {y, x, w, h} passed by value on the stack to standings_fill_hover_rect */
typedef struct HoverRect { short y, x, w, h; } HoverRect;
int standings_fill_hover_rect(HoverRect r, int ret);

/* two blue gradient strips and an arrow image (scroll button column); returns its 3rd arg */
/* 0x4bcc10 */
int standings_draw_scroll_arrow(int x, int y, int ret, int height, int image)
{
    int h;

    h = (height - 0x1e) / 2;
    if (0 < h) {
        thrashed_fill_rect_gradient_wh(x, y, 0x10, 0xf, 0xff0851c5, 0xff0851c5, 0xff0851c5, 0xff0851c5);
        thrashed_fill_rect_gradient_wh(x, y + 0xf, 0x10, h, 0xff0851c5, 0xff0851c5, 0xff0a1a5a, 0xff0a1a5a);
        thrashed_fill_rect_gradient_wh(x, y + 0xf + h, 0x10, h, 0xff0a1a5a, 0xff0a1a5a, 0xff0851c5, 0xff0851c5);
        thrashed_draw_image(image, x, y + height - 0x10);
    }
    return ret;
}

/* translucent highlight inset by one pixel; r is the rect {y,x,w,h}; returns ret */
/* 0x4bccf0 */
int standings_fill_hover_rect(HoverRect r, int ret)
{
    thrashed_fill_rect_gradient_wh(r.x + 1, r.y + 1, r.w - 1, r.h - 1, 0x800851c5, 0x800851c5, 0x800851c5, 0x800851c5);
    return ret;
}

/* highlight the header cell of the selected sort column (+0xa4 selects rect at +0x64+8*i) */
/* 0x4bcd50 */
int standings_highlight_row(char *widget, int ret)
{
    HoverRect *r = (HoverRect *)(widget + W16(widget, 0xa4) * 8 + 0x64);

    standings_fill_hover_rect(*r, W16(widget, 0x9e));
    return ret;
}

/* which part of the table is under the mouse: 1 = a live racer row, 2 = a wrecked/empty row (second
   hit area), 0 = none */
/* 0x4bcda0 */
int standings_hit_test_rows(char *widget)
{
    short r[4];
    int i;
    Car *racer;

    r[1] = W16(widget, 0x5a) + W16(widget, 0xa8) + W16(widget, 0x58);
    r[0] = W16(widget, 0xe) + W16(widget, 0x60);
    r[2] = W16(widget, 0x5c) + 1;
    r[3] = W16(widget, 0x60) + 1;
    for (i = 0; i < W16(widget, 0x62); i++) {
        if (mouse_point_in_packed_rect(r) != 0) {
            racer = fe_get_sorted_racer(0, i + W16(widget, 0xa2), 0, 0);
            if (racer != NULL && racer->race_state != 4)
                return 1;
            break;
        }
        r[0] = r[0] + W16(widget, 0x60);
    }
    if (g_trackmode != 3) {
        r[1] = W16(widget, 0x5c) + W16(widget, 0xa8) + W16(widget, 0x58) + W16(widget, 0x5a);
        r[0] = W16(widget, 0xe) + W16(widget, 0x60);
        r[2] = W16(widget, 0x5e) + 1;
        r[3] = W16(widget, 0x60) + 1;
        for (i = 0; i < W16(widget, 0x62); i++) {
            if (mouse_point_in_packed_rect(r) != 0) {
                racer = fe_get_sorted_racer(0, i + W16(widget, 0xa2), 0, 0);
                if (racer == NULL)
                    return 0;
                return 2;
            }
            r[0] = r[0] + W16(widget, 0x60);
        }
    }
    return 0;
}

/* popup under the hovered racer row listing the best speed of every lap (best one highlighted) */
/* 0x4bcf40 */
void standings_draw_lap_value_popup(char *widget)
{
    short r[4];
    char buf[256];
    int i, j, laps, height, y, best;
    CC_F32 float bestv;
    Car *racer;
    unsigned int color;

    if (g_trackmode == 3)
        return;
    r[1] = W16(widget, 0x5c) + W16(widget, 0x5a) + W16(widget, 0xa8) + W16(widget, 0x58);
    r[0] = W16(widget, 0xe) + W16(widget, 0x60);
    r[2] = W16(widget, 0x5e) + 1;
    r[3] = W16(widget, 0x60) + 1;
    for (i = 0; i < W16(widget, 0x62); i++) {
        if (mouse_point_in_packed_rect(r) != 0) {
            racer = fe_get_sorted_racer(0, i + W16(widget, 0xa2), 0, 0);
            if (racer == NULL)
                return;
            if (racer->race_state == 4)
                return;
            laps = g_lap_count;
            height = g_lap_count * 0xf + 0x20;
            bestv = 0.0f;
            best = 0;       /* the original leaves this uninitialised when no speed is > 0 */
            for (j = 0; j < g_lap_count; j++) {
                if (bestv < racer->lap_best_speed[j]) {
                    best = j;
                    bestv = racer->lap_best_speed[j];
                }
            }
            thrashed_draw_beveled_rect(r[1] + 2, r[0] + 2, r[2] - 3, height, 0xa0000040, 0xa0000040, 0xd0222222, 0xd0222222);
            fe_draw_text_aligned((unsigned char *)text_get(0x20d), r[1] + r[2] / 2, r[0] + 8, 0, 5, 0xff34f9d5);
            y = r[0] + 0x18;
            for (j = 0; j < laps; j++) {
                raceres_format_scaled_value(racer->lap_best_speed[j], buf);
                color = (best == j) ? 0xffffffff : 0xff1a7c6b;
                fe_draw_text_aligned((unsigned char *)buf, r[2] + r[1] - 8, y, 0, 4, color);
                sprintf(buf, "%d)", j + 1);
                color = (best == j) ? 0xffffffff : 0xff1a7c6b;
                fe_draw_text_aligned((unsigned char *)buf, r[1] + 8, y, 0, 3, color);
                y += 0xf;
            }
            return;
        }
        r[0] = r[0] + W16(widget, 0x60);
    }
}

/* popup under the hovered racer row listing the time of every lap (best one highlighted) */
/* 0x4bd1c0 */
void standings_draw_lap_time_popup(char *widget)
{
    short r[4];
    char buf[256];
    int i, j, laps, height, y, best, bestv;
    Car *racer;
    unsigned int color;

    r[1] = W16(widget, 0x5a) + W16(widget, 0xa8) + W16(widget, 0x58);
    r[0] = W16(widget, 0xe) + W16(widget, 0x60);
    r[2] = W16(widget, 0x5c) + 1;
    r[3] = W16(widget, 0x60) + 1;
    for (i = 0; ; i++) {
        if (i >= W16(widget, 0x62))
            return;
        if (mouse_point_in_packed_rect(r) != 0)
            break;
        r[0] = r[0] + W16(widget, 0x60);
    }
    racer = fe_get_sorted_racer(0, i + W16(widget, 0xa2), 0, 0);
    if (racer == NULL)
        return;
    if (racer->race_state == 4)
        return;
    laps = g_lap_count;
    height = g_lap_count * 0xf + 0x20;
    best = 0;
    bestv = racer->lap_times[0];
    for (j = 0; j < g_lap_count; j++) {
        if (racer->lap_times[j] < bestv) {
            best = j;
            bestv = racer->lap_times[j];
        }
    }
    thrashed_draw_beveled_rect(r[1] + 2, r[0] + 2, r[2] - 3, height, 0xa0000040, 0xa0000040, 0xd0222222, 0xd0222222);
    fe_draw_text_aligned((unsigned char *)text_get(0x20d), r[1] + r[2] / 2, r[0] + 8, 0, 5, 0xff34f9d5);
    y = r[0] + 0x18;
    for (j = 0; j < laps; j++) {
        raceres_format_time(racer->lap_times[j], buf);
        color = (best == j) ? 0xffffffff : 0xff1a7c6b;
        fe_draw_text_aligned((unsigned char *)buf, r[2] + r[1] - 8, y, 0, 4, color);
        sprintf(buf, "%d)", j + 1);
        color = (best == j) ? 0xffffffff : 0xff1a7c6b;
        fe_draw_text_aligned((unsigned char *)buf, r[1] + 8, y, 0, 3, color);
        y += 0xf;
    }
}

/* draw the standings table: frame, grid, sortable column headers, one row per racer, lap popups
   under the mouse and the scroll arrows; the panel slides in/out (+0xa6 state, +0xa8 x) */
/* 0x4bd440 */
int standings_draw(char *widget, int active)
{
    char buf[256];
    int editing, flag, count, rows, totw, toth, hit, points, sortable;
    int i, idx, cx, ty, x, y, hov, A, B, C, D, rowh;
    unsigned int c1, c2, col, namecol, col2, hcol;
    Car *racer;
    int wrecked;
    char *txt;
    short hrect_x, hrect_w, align;

    hit = 0;
    points = 0;
    if (W16(widget, 0xa6) == 2) {
        W16(widget, 0xa8) = W16(widget, 0xa8) + 0x14;
        if (W16(widget, 0xa8) > 0x2a7) {
            W16(widget, 0xa6) = 3;
            W16(widget, 0xa8) = 0x2a8;
        }
    }
    if (W16(widget, 0xa6) == 1) {
        W16(widget, 0xa8) = W16(widget, 0xa8) - 0x14;
        if (W16(widget, 0xa8) <= W16(widget, 0xc)) {
            W16(widget, 0xa6) = 0;
            W16(widget, 0xa8) = W16(widget, 0xc);
        }
    }
    if (W16(widget, 0xa6) == 3)
        return 0;

    standings_layout(widget);
    editing = menu_is_editing_text();
    switch (W16(widget, 0xa4)) {
    case 0:
    case 2:
        fe_sort_racers(0, 1, 0);
        break;
    case 1:
        fe_sort_racers(0, 8, 0);
        break;
    case 3:
        if (g_trackmode == 3)
            fe_sort_racers(0, 6, 1);
        else if (g_d651c == 2 && g_trackmode == 0)
            fe_sort_racers(0, 1, 0);
        else
            fe_sort_racers(0, 2, 1);
        break;
    }
    flag = raceres_peek_flag_0x10();
    count = g_fe_racer_count;
    if (count < 2 || flag != 0)
        sortable = 0;
    else
        sortable = 1;
    rows = W16(widget, 0x62);
    if (count <= rows)
        rows = count;
    A = W16(widget, 0x58);
    B = W16(widget, 0x5a);
    C = W16(widget, 0x5c);
    D = W16(widget, 0x5e);
    rowh = W16(widget, 0x60);
    totw = A + B + C + D;
    toth = rowh * (rows + 1);
    if (active != 0 && flag == 0)
        hit = standings_hit_test_rows(widget);

    c1 = 0xff00aaaa;
    c2 = 0xff0000aa;
    x = W16(widget, 0xa8);
    y = W16(widget, 0xe);
    thrashed_fill_rect_gradient_wh(x, y, totw + 4, toth + 4, 0x7f000000, 0x7f000000, 0x7f000000, 0x7f000000);
    thrashed_fill_rect_gradient_wh(x - 2, y - 2, totw + 4, 2, c1, c2, c2, c1);
    thrashed_fill_rect_gradient_wh(x - 2, y + toth + 2, totw + 4, 2, c2, c2, c2, c2);
    thrashed_fill_rect_gradient_wh(x - 2, y - 2, 2, toth + 4, c1, c1, c2, c2);
    thrashed_fill_rect_gradient_wh(x + totw, y - 2, 2, toth + 4, c2, c2, c2, c2);
    thrashed_fill_rect_gradient_wh(x, y + rowh - 1, totw, 2, c1, c2, c2, c1);
    if (W16(widget, 0x62) < count)
        standings_draw_scroll_arrow(W16(widget, 0x86), W16(widget, 0x84) - 2, 0x16, toth + 6, W16(widget, 0x9c));
    ty = y + rowh;
    for (i = 0; i < rows; i++) {
        thrashed_fill_rect_gradient_wh(x, ty, totw, 1, c1, c2, c2, c1);
        ty += rowh;
    }
    i = 1;
    cx = x + A;
    for (; i < 4; i++) {
        thrashed_fill_rect_gradient_wh(cx, y, 1, toth + 2, c1, c1, c2, c2);
        cx += W16(widget, 0x58 + i * 2);
    }
    if (W16(widget, 0xa6) == 0 && sortable != 0)
        standings_highlight_row(widget, toth);

    /* column headers */
    for (i = 0; i < 4; i++) {
        hrect_x = W16(widget, 0x66 + i * 8);
        hrect_w = W16(widget, 0x68 + i * 8);
        align = (&g_hdr_tbl)[4 + i];
        cx = hrect_x;
        if (align == 5)
            cx += hrect_w / 2;
        else
            cx += 10;
        ty = W16(widget, 0x6a + i * 8) / 2 + W16(widget, 0x64 + i * 8) - 5;
        txt = text_get((&g_hdr_tbl)[i]);
        if (i == 3) {
            if (g_trackmode == 3)
                txt = text_get(0x3bb);
            else if (g_d651c == 2 && g_trackmode == 0)
                txt = text_get(0x323);
        }
        if (active == 0 || flag != 0 || mouse_point_in_packed_rect(WPTR(widget, 0x64 + i * 8)) == 0)
            hov = 0;
        else
            hov = 1;
        if (hov) {
            thrashed_draw_rect_outline(W16(widget, 0x66 + i * 8) + 1, W16(widget, 0x64 + i * 8),
                                       W16(widget, 0x68 + i * 8) - 1, W16(widget, 0x6a + i * 8) - 1, 0xffffffff);
        }
        if (editing == 0) {
            if (hov)
                hcol = 0xffffffff;
            else
                hcol = 0xff34f9d5;
        } else
            hcol = 0xff004a96;
        fe_draw_text_aligned((unsigned char *)txt, cx, ty, 0, align, hcol);
    }

    /* racer rows */
    ty = rowh / 2 + W16(widget, 0xe) + rowh - 5;
    cx = W16(widget, 0xa8);
    i = 0;
    idx = W16(widget, 0xa2);
    while (i < rows && idx < count && (racer = fe_get_sorted_racer(0, idx, 0, 0)) != NULL) {
        if (racer->race_state == 2 || racer->race_state == 4)
            wrecked = 1;
        else
            wrecked = 0;
        if (flag == 0) {
            if (editing == 0) {
                if (wrecked)
                    col = 0xff800000;
                else
                    col = 0xff1a7c6b;
            } else
                col = 0xff004a96;
            if (g_local_slot == racer->car_id || (namecol = col, g_conntype == 1 && racer->car_id == 1))
                namecol = 0xffffffff;
            cx = W16(widget, 0xa8);
            if (racer->race_state == 4)
                strcpy(buf, text_get(0x37a));
            else
                fe_get_position_text(racer, buf);
            fe_draw_text_aligned((unsigned char *)buf, cx + A / 2, ty, 0, 5, col);
            cx += A;
            fe_get_racer_name(racer, buf);
            fe_draw_text_aligned((unsigned char *)buf, cx + 10, ty - 10, 0, 3, namecol);
            fe_get_racer_car_name(racer, buf);
            fe_draw_text_truncated(buf, cx + 10, ty + 5, 0, 3, col, B);
            if (racer->race_state == 4) {
                cx += B;
                raceres_format_time(racer->lap_start_time, buf);
                col2 = col;
                if (hit == 1)
                    col2 = 0xff004a96;
                fe_draw_text_aligned((unsigned char *)buf, cx + C / 2, ty, 0, 5, col2);
                cx += C;
                if (g_trackmode == 3) {
                    sprintf(buf, "%d", racer->unk_2b0);
                } else if (g_d651c == 2 && g_trackmode == 0) {
                    fe_get_position_points(racer, &points);
                    sprintf(buf, "%d", points);
                } else {
                    fe_format_racer_float_unit(racer, buf);
                }
                /* font argument: ECX still holds DAT_007c4bf4, which is 0 on every path but the first */
                fe_draw_text_aligned((unsigned char *)buf, cx + D / 2, ty, 0, 5, col);
            } else {
                cx += B;
                raceres_format_time(racer->lap_start_time, buf);
                col2 = col;
                if (hit == 1)
                    col2 = 0xff004a96;
                fe_draw_text_aligned((unsigned char *)buf, cx + C / 2, ty, 0, 5, col2);
                cx += C;
                if (g_trackmode == 3) {
                    if ((*(char *)&DAT_007c4cb1) == 0)
                        sprintf(buf, "%d", racer->unk_2b0);
                    else
                        sprintf(buf, "%d/%d", racer->unk_2b0, DAT_007c4cac);
                } else if (g_d651c == 2 && g_trackmode == 0) {
                    fe_get_position_points(racer, &points);
                    sprintf(buf, "%d", points);
                } else {
                    fe_format_racer_float_unit(racer, buf);
                    if (hit == 2)
                        col = 0xff004a96;
                }
                fe_draw_text_aligned((unsigned char *)buf, cx + D / 2, ty, 0, 5, col);
            }
        } else {
            if (editing == 0)
                col = 0xff1a7c6b;
            else
                col = 0xff004a96;
            if (g_local_slot == racer->car_id || (namecol = col, g_conntype == 1 && racer->car_id == 1))
                namecol = 0xffffffff;
            cx = W16(widget, 0xa8);
            fe_draw_text_aligned((unsigned char *)text_get(0x321), cx + A / 2, ty, 0, 5, col);
            cx += A;
            fe_get_racer_name(racer, buf);
            fe_draw_text_aligned((unsigned char *)buf, cx + 10, ty - 10, 0, 3, namecol);
            fe_get_racer_car_name(racer, buf);
            fe_draw_text_truncated(buf, cx + 10, ty + 5, 0, 3, col, B);
            cx += B;
            txt = text_get(799);
            if (editing == 0)
                col2 = 0xff800000;
            else
                col2 = 0xff004a96;
            fe_draw_text_aligned((unsigned char *)txt, cx + C / 2, ty, 0, 5, col2);
            cx += C;
            if (g_trackmode == 3) {
                sprintf(buf, "%d", racer->unk_2b0);
            } else if (g_d651c == 2 && g_trackmode == 0) {
                fe_get_position_points(racer, &points);
                strcpy(buf, "---");
            } else {
                fe_format_racer_float_unit(racer, buf);
            }
            fe_draw_text_aligned((unsigned char *)buf, cx + D / 2, ty, 0, 5, col);
        }
        ty += rowh;
        idx++;
        i++;
    }
    if (active != 0 && flag == 0) {
        standings_draw_lap_time_popup(widget);
        standings_draw_lap_value_popup(widget);
    }
    if (W16(widget, 0x62) < count) {
        if (W16(widget, 0xa2) != 0) {
            int ax = W16(widget, 0x86), ay = W16(widget, 0x84);
            int img;

            if (mouse_point_in_packed_rect(WPTR(widget, 0x84)) == 0)
                img = W16(widget, 0x94);
            else
                img = W16(widget, 0x98);
            thrashed_draw_image(img, ax, ay + 1);
        }
        if (W16(widget, 0xa2) + W16(widget, 0x62) < count) {
            int ax = W16(widget, 0x8e), ay = W16(widget, 0x8c);
            int img;

            if (mouse_point_in_packed_rect(WPTR(widget, 0x8c)) == 0)
                img = W16(widget, 0x96);
            else
                img = W16(widget, 0x9a);
            thrashed_draw_image(img, ax, ay);
        }
    }
    return 0;
}

/* widget table slot: returns its argument */
/* 0x4be200 */
int standings_return_arg(int a)
{
    return a;
}

/* load the arrow images, reset the sort and scroll, and scroll so the local player's row is shown */
/* 0x4be220 */
void standings_init(char *widget)
{
    int count, i;
    Car *racer;

    count = g_fe_racer_count;
    W16(widget, 0x94) = (short)thrashed_find_or_load_image("uda1");
    W16(widget, 0x96) = (short)thrashed_find_or_load_image("dda1");
    W16(widget, 0x9c) = (short)thrashed_find_or_load_image("dda3");
    W16(widget, 0x98) = (short)thrashed_find_or_load_image("uda2");
    W16(widget, 0x9a) = (short)thrashed_find_or_load_image("dda2");
    W16(widget, 0x9e) = (short)thrashed_find_or_load_image("bdn1");
    W16(widget, 0xa0) = (short)thrashed_find_or_load_image("bup1");
    if (W16(widget, 0xa8) == 0) {
        W16(widget, 0xa8) = W16(widget, 0xc);
        W16(widget, 0xa6) = 0;
    }
    W16(widget, 0xa4) = 0;
    W16(widget, 0xa2) = 0;
    fe_sort_racers(0, 1, 0);
    for (i = 0; i < count; i++) {
        racer = fe_get_sorted_racer(0, i, 0, 0);
        if (racer == NULL)
            break;
        if ((g_local_slot == racer->car_id || (g_conntype == 1 && racer->car_id == 1)) &&
            W16(widget, 0x62) <= i) {
            W16(widget, 0xa2) = (short)(i - W16(widget, 0x62)) + 1;
            return;
        }
    }
}

/* widget table slot: empty */
/* 0x4be3a0 */
void standings_stub_nop(int a)
{
    (void)a;
}

/* lay out the four column header rects (+0x64..), the widget bounds (+0x26..) and the two scroll
   arrow rects (+0x84, +0x8c); returns 0 */
/* 0x4be3b0 */
int standings_layout(char *widget)
{
    short n, h, w;

    n = (short)g_fe_racer_count;
    if (W16(widget, 0x62) < (short)g_fe_racer_count)
        n = W16(widget, 0x62);
    w = W16(widget, 0x5e) + W16(widget, 0x58) + W16(widget, 0x5a) + W16(widget, 0x5c);
    h = W16(widget, 0x60) * (n + 1);
    W16(widget, 0x66) = W16(widget, 0xa8);
    W16(widget, 0x64) = W16(widget, 0xe);
    W16(widget, 0x68) = W16(widget, 0x58);
    W16(widget, 0x6a) = W16(widget, 0x60);
    W16(widget, 0x6e) = W16(widget, 0xa8) + W16(widget, 0x58);
    W16(widget, 0x6c) = W16(widget, 0xe);
    W16(widget, 0x70) = W16(widget, 0x5a);
    W16(widget, 0x72) = W16(widget, 0x60);
    W16(widget, 0x76) = W16(widget, 0xa8) + W16(widget, 0x58) + W16(widget, 0x5a);
    W16(widget, 0x74) = W16(widget, 0xe);
    W16(widget, 0x78) = W16(widget, 0x5c);
    W16(widget, 0x7a) = W16(widget, 0x60);
    W16(widget, 0x7e) = W16(widget, 0x5a) + W16(widget, 0xa8) + W16(widget, 0x58) + W16(widget, 0x5c);
    W16(widget, 0x7c) = W16(widget, 0xe);
    W16(widget, 0x80) = W16(widget, 0x5e);
    W16(widget, 0x82) = W16(widget, 0x60);
    W16(widget, 0x28) = W16(widget, 0xa8);
    W16(widget, 0x26) = W16(widget, 0xe);
    W16(widget, 0x2c) = h;
    W16(widget, 0x2a) = w + 0x12;
    W16(widget, 0x86) = W16(widget, 0xa8) + w + 2;
    W16(widget, 0x84) = W16(widget, 0xe);
    W16(widget, 0x88) = 0x10;
    W16(widget, 0x8a) = 0x10;
    W16(widget, 0x8e) = W16(widget, 0xa8) + w + 2;
    W16(widget, 0x8c) = W16(widget, 0xe) + h - 0xb;
    W16(widget, 0x90) = 0x10;
    W16(widget, 0x92) = 0x10;
    return 0;
}

/* keyboard handling: left/right move between the four sort headers (warping the mouse), Enter picks
   the sort column, PgUp/PgDn scroll; returns 2 when handled */
/* 0x4be620 */
int standings_handle_key(char *widget, int unused, short key)
{
    (void)unused;
    int sel = -1, ret = 0, flag, count, sortable, i;

    flag = raceres_peek_flag_0x10();
    count = g_fe_racer_count;
    if (count < 2 || flag != 0)
        sortable = 0;
    else
        sortable = 1;
    for (i = 0; i < 4; i++) {
        if (mouse_point_in_packed_rect(WPTR(widget, 0x64 + i * 8)) != 0) {
            sel = i;
            break;
        }
    }
    if (key == 0xd && sortable) {
        switch (sel) {
        case 0:
            W16(widget, 0xa4) = 0;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            ret = 2;
            break;
        case 1:
            W16(widget, 0xa4) = 1;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            ret = 2;
            break;
        case 2:
            W16(widget, 0xa4) = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            ret = 2;
            break;
        case 3:
            W16(widget, 0xa4) = 3;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            ret = 2;
        }
    }
    if (sortable) {
        if (key == 0x4d00) {
            sel = sel + 1;
            if (sel < 0)
                sel = 0;
            else if (sel > 3)
                sel = 3;
            cl_mouse_x = W16(widget, 0x66 + sel * 8) + (W16(widget, 0x68 + sel * 8) * 3) / 4;
            cl_mouse_y = W16(widget, 0x64 + sel * 8) + W16(widget, 0x6a + sel * 8) / 2;
            mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
            ret = 2;
        }
        if (key == 0x4b00) {
            sel = sel - 1;
            if (sel < 0)
                sel = 0;
            else if (sel > 3)
                sel = 3;
            cl_mouse_x = W16(widget, 0x66 + sel * 8) + (W16(widget, 0x68 + sel * 8) * 3) / 4;
            cl_mouse_y = W16(widget, 0x64 + sel * 8) + W16(widget, 0x6a + sel * 8) / 2;
            mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
            ret = 2;
        }
    }
    if (W16(widget, 0x62) < count) {
        if (key == 0x4900 && W16(widget, 0xa2) != 0) {
            racesnd_play_frontend_sfx(0x25, 0x7f);
            W16(widget, 0xa2) = W16(widget, 0xa2) - 1;
            cl_mouse_x = W16(widget, 0x86) + (W16(widget, 0x88) * 3) / 4;
            cl_mouse_y = W16(widget, 0x84) + W16(widget, 0x8a) / 2;
            mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
            ret = 2;
        }
        if (key == 0x5100 && W16(widget, 0x62) + W16(widget, 0xa2) < count) {
            racesnd_play_frontend_sfx(0x25, 0x7f);
            W16(widget, 0xa2) = W16(widget, 0xa2) + 1;
            cl_mouse_x = W16(widget, 0x8e) + (W16(widget, 0x90) * 3) / 4;
            cl_mouse_y = W16(widget, 0x8c) + W16(widget, 0x92) / 2;
            mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
            ret = 2;
        }
        if (key == 0xd) {
            if (mouse_point_in_packed_rect(WPTR(widget, 0x84)) != 0 && W16(widget, 0xa2) != 0) {
                racesnd_play_frontend_sfx(0x25, 0x7f);
                W16(widget, 0xa2) = W16(widget, 0xa2) - 1;
                ret = 2;
            }
            if (mouse_point_in_packed_rect(WPTR(widget, 0x8c)) != 0 &&
                W16(widget, 0x62) + W16(widget, 0xa2) < count) {
                racesnd_play_frontend_sfx(0x25, 0x7f);
                W16(widget, 0xa2) = W16(widget, 0xa2) + 1;
                ret = 2;
            }
        }
    }
    return ret;
}

/* widget table slot: returns 0 */
/* 0x4beb00 */
int standings_return_zero_a(int a)
{
    (void)a;
    return 0;
}

/* default popup callback: ignores its arguments, returns 0 */
/* 0x4beb20 */
int standings_popup_return_zero(int cmd, int a, int b)
{
    (void)cmd; (void)a; (void)b;
    return 0;
}

/* popup table draw: the panel slides in/out (+0xec state, +0xee x); all content comes from the
   callback at +0x74 (cmd 7 selected column, 9 interactive flag, 8 row count, 5 header cell, 6 cell,
   0 end of frame) */
/* 0x4beb60 */
int standings_popup_draw(char *widget, int active)
{
    short r[4];
    int editing, cbflag, count, vis, totw, toth, rowy, cx, i, j, idx, hover;
    unsigned int c1, c2, flags;
    int img;

    if (W16(widget, 0xec) == 2) {
        W16(widget, 0xee) = W16(widget, 0xee) + 0x14;
        if (W16(widget, 0xee) >= 0x2a8) {
            W16(widget, 0xec) = 3;
            W16(widget, 0xee) = 0x2a8;
        }
    }
    if (W16(widget, 0xec) == 1) {
        W16(widget, 0xee) = W16(widget, 0xee) - 0x14;
        if (W16(widget, 0xee) <= W16(widget, 0xc)) {
            W16(widget, 0xec) = 0;
            W16(widget, 0xee) = W16(widget, 0xc);
        }
    }
    if (W16(widget, 0xec) == 3)
        return 0;

    standings_popup_layout(widget);
    editing = menu_is_editing_text();
    POPUP_CB(widget)(7, W16(widget, 0xea), 0, widget);
    cbflag = POPUP_CB(widget)(9, 0, 0, widget);
    count = POPUP_CB(widget)(8, 0, 0, widget);
    vis = W16(widget, 0x70);
    if (vis >= count)
        vis = count;
    totw = W16(widget, 0x78);
    toth = W16(widget, 0x6e) * (vis + 1);
    c1 = 0xff00aaaa;
    c2 = 0xff0000aa;
    thrashed_fill_rect_gradient_wh(W16(widget, 0xee), W16(widget, 0xe), totw + 4, toth + 4, 0x7f000000, 0x7f000000, 0x7f000000, 0x7f000000);
    thrashed_draw_rect_outline(W16(widget, 0xee), W16(widget, 0xe), totw + 2, toth + 2, 0xff000000);
    thrashed_fill_rect_gradient_wh(W16(widget, 0xee) - 2, W16(widget, 0xe) - 2, totw + 4, 2, c1, c2, c2, c1);
    thrashed_fill_rect_gradient_wh(W16(widget, 0xee) - 2, W16(widget, 0xe) + toth + 2, totw + 4, 2, c2, c2, c2, c2);
    thrashed_fill_rect_gradient_wh(W16(widget, 0xee) - 2, W16(widget, 0xe) - 2, 2, toth + 4, c1, c1, c2, c2);
    thrashed_fill_rect_gradient_wh(W16(widget, 0xee) + totw, W16(widget, 0xe) - 2, 2, toth + 4, c2, c2, c2, c2);
    if (W16(widget, 0x70) < count)
        standings_draw_scroll_arrow(W16(widget, 0xcc), W16(widget, 0xca) - 2, 0x16, toth + 6, W16(widget, 0xe2));
    thrashed_fill_rect_gradient_wh(W16(widget, 0xee), W16(widget, 0xe) + W16(widget, 0x6e) - 1, totw, 2, c1, c2, c2, c1);
    rowy = W16(widget, 0xe) + W16(widget, 0x6e);
    for (i = 0; i < vis; i++) {
        thrashed_fill_rect_gradient_wh(W16(widget, 0xee), rowy, totw, 1, c1, c2, c2, c1);
        rowy += W16(widget, 0x6e);
    }
    cx = W16(widget, 0xee) + W16(widget, 0x5a);
    for (i = 1; i < W16(widget, 0x58); i++) {
        thrashed_fill_rect_gradient_wh(cx, W16(widget, 0xe), 1, toth, c1, c1, c2, c2);
        cx += W16(widget, 0x5a + i * 2);
    }
    if (cbflag != 0 && W16(widget, 0xec) == 0)
        standings_fill_hover_rect(*(HoverRect *)WPTR(widget, 0x7a + W16(widget, 0xea) * 8), W16(widget, 0xe4));
    for (i = 0; i < W16(widget, 0x58); i++) {
        if (cbflag == 0 || active == 0 || mouse_point_in_packed_rect(WPTR(widget, 0x7a + i * 8)) == 0)
            hover = 0;
        else
            hover = 1;
        flags = 0;
        if (W16(widget, 0xea) == i)
            flags |= 1;
        if (editing != 0)
            flags |= 2;
        if (hover)
            flags |= 4;
        if (hover)
            thrashed_draw_rect_outline(W16(widget, 0x7c + i * 8) + 1, W16(widget, 0x7a + i * 8),
                                       W16(widget, 0x7e + i * 8) - 1, W16(widget, 0x80 + i * 8) - 1, 0xffffffff);
        POPUP_CB(widget)(5, (int)((flags << 16) | i), WPTR(widget, 0x7a + i * 8), widget);
    }
    rowy = W16(widget, 0xe) + W16(widget, 0x6e);
    i = 0;
    idx = W16(widget, 0xe8);
    for (; i < vis && idx < count; idx++, i++) {
        cx = W16(widget, 0xee);
        for (j = 0; j < W16(widget, 0x58); j++) {
            r[0] = (short)rowy;
            r[1] = (short)cx;
            r[2] = W16(widget, 0x7e + j * 8);
            r[3] = W16(widget, 0x6e);
            flags = 0;
            if (W16(widget, 0xea) == j)
                flags |= 1;
            if (editing != 0)
                flags |= 2;
            if (active != 0 && mouse_point_in_packed_rect(r) != 0) {
                if (cbflag != 0)
                    flags |= 4;
            }
            POPUP_CB(widget)(6, (int)((flags << 16) | (idx << 8) | j), r, widget);
            cx += W16(widget, 0x7e + j * 8);
        }
        rowy += W16(widget, 0x6e);
    }
    if (W16(widget, 0x70) < count) {
        if (W16(widget, 0xe8) != 0) {
            if (mouse_point_in_packed_rect(WPTR(widget, 0xca)) != 0)
                img = W16(widget, 0xde);
            else
                img = W16(widget, 0xda);
            thrashed_draw_image(img, W16(widget, 0xcc), W16(widget, 0xca));
        }
        if (W16(widget, 0xe8) + W16(widget, 0x70) < count) {
            if (mouse_point_in_packed_rect(WPTR(widget, 0xd2)) != 0)
                img = W16(widget, 0xe0);
            else
                img = W16(widget, 0xdc);
            thrashed_draw_image(img, W16(widget, 0xd4), W16(widget, 0xd2));
        }
    }
    POPUP_CB(widget)(0, 0, WPTR(widget, 0x26), widget);
    return 0;
}

/* widget table slot: returns its argument */
/* 0x4bf2e0 */
int standings_popup_return_arg(int a)
{
    return a;
}

/* load the popup's arrow images, clear selection/scroll/column count, install the default callback */
/* 0x4bf300 */
void standings_popup_load_images(char *widget)
{
    W16(widget, 0xda) = (short)thrashed_find_or_load_image("uda1");
    W16(widget, 0xdc) = (short)thrashed_find_or_load_image("dda1");
    W16(widget, 0xe2) = (short)thrashed_find_or_load_image("dda3");
    W16(widget, 0xde) = (short)thrashed_find_or_load_image("uda2");
    W16(widget, 0xe0) = (short)thrashed_find_or_load_image("dda2");
    W16(widget, 0xe4) = (short)thrashed_find_or_load_image("bdn1");
    W16(widget, 0xe6) = (short)thrashed_find_or_load_image("bup1");
    W16(widget, 0xea) = 0;
    W16(widget, 0xe8) = 0;
    W16(widget, 0x58) = 0;
    POPUP_CB(widget) = (PopupCb)standings_popup_return_zero;
    if (W16(widget, 0xee) == 0) {
        W16(widget, 0xee) = W16(widget, 0xc);
        W16(widget, 0xec) = 0;
    }
}

/* widget table slot: returns its argument */
/* 0x4bf400 */
int standings_popup_return_arg2(int a)
{
    return a;
}

/* ask the callback for sizes (cmd 4 row height, 3 column count clamped 1..10, 1 column widths,
   2 visible rows, 8 row count) and fill the column rects (+0x7a..), bounds and arrow rects */
/* 0x4bf420 */
int standings_popup_layout(char *widget)
{
    short sx, h, ncols;
    int i, acc, vis, count;

    W16(widget, 0x6e) = (short)POPUP_CB(widget)(4, 0, 0, widget);
    W16(widget, 0x58) = (short)POPUP_CB(widget)(3, 0, 0, widget);
    ncols = W16(widget, 0x58);
    if (ncols < 1)
        ncols = 1;
    else if (ncols > 10)
        ncols = 10;
    W16(widget, 0x58) = ncols;
    for (i = 0; i < W16(widget, 0x58); i++)
        W16(widget, 0x5a + i * 2) = (short)POPUP_CB(widget)(1, i, 0, widget);
    W16(widget, 0x70) = (short)POPUP_CB(widget)(2, 0, 0, widget);
    count = POPUP_CB(widget)(8, 0, 0, widget);
    vis = W16(widget, 0x70);
    if (count <= vis)
        vis = count;
    h = (short)((vis + 1) * W16(widget, 0x6e));
    acc = 0;
    for (i = 0; i < W16(widget, 0x58); i++) {
        W16(widget, 0x7c + i * 8) = W16(widget, 0xee) + (short)acc;
        W16(widget, 0x7a + i * 8) = W16(widget, 0xe);
        W16(widget, 0x7e + i * 8) = W16(widget, 0x5a + i * 2);
        W16(widget, 0x80 + i * 8) = W16(widget, 0x6e);
        acc += W16(widget, 0x5a + i * 2);
    }
    W16(widget, 0x78) = (short)acc;
    W16(widget, 0x28) = W16(widget, 0xee);
    W16(widget, 0x26) = W16(widget, 0xe);
    W16(widget, 0x2c) = h;
    sx = W16(widget, 0x78);
    W16(widget, 0x2a) = sx + 0x12;
    W16(widget, 0xcc) = W16(widget, 0xee) + sx + 2;
    W16(widget, 0xca) = W16(widget, 0xe);
    W16(widget, 0xce) = 0x10;
    W16(widget, 0xd0) = 0x10;
    W16(widget, 0xd4) = W16(widget, 0xee) + sx + 2;
    W16(widget, 0xd2) = h + W16(widget, 0xe) - 0xb;
    W16(widget, 0xd6) = 0x10;
    W16(widget, 0xd8) = 0x10;
    return 0;
}

/* popup keyboard handling: Enter selects the hovered column, left/right move the hover between
   columns (warping the mouse), PgUp/PgDn scroll; returns 2 when handled */
/* 0x4bf6a0 */
int standings_popup_handle_key(char *widget, int unused, short key)
{
    (void)unused;
    int ret = 0, cbflag, count, v;
    short s, i;

    standings_popup_layout(widget);
    /* EDX is not preserved by the original standings_popup_layout; after it EDX holds the 0 loaded for its last
       callback call, so the original passes 0 here (not this function's 2nd argument) */
    cbflag = POPUP_CB(widget)(9, 0, 0, widget);
    count = POPUP_CB(widget)(8, 0, 0, widget);
    i = 0;
    for (;;) {
        s = -1;
        if (!(i < W16(widget, 0x58)))
            break;
        s = i;
        if (mouse_point_in_packed_rect(WPTR(widget, 0x7a + i * 8)) != 0)
            break;
        i++;
    }
    if (key == 0xd && cbflag != 0 && s >= 0 && s < W16(widget, 0x58)) {
        W16(widget, 0xea) = s;
        racesnd_play_frontend_sfx(0x25, 0x7f);
        ret = 2;
    }
    if (cbflag != 0 && (key == 0x4d00 || key == 0x4b00) && W16(widget, 0x58) != 0) {
        if (key == 0x4d00)
            s = s + 1;
        else
            s = s - 1;
        if (s < 0)
            v = 0;
        else {
            v = W16(widget, 0x58) - 1;
            if (s <= v)
                v = s;
        }
        s = (short)v;
        cl_mouse_x = W16(widget, 0x7c + s * 8) + (W16(widget, 0x7e + s * 8) * 3) / 4;
        cl_mouse_y = W16(widget, 0x7a + s * 8) + W16(widget, 0x80 + s * 8) / 2;
        mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
        ret = 2;
    }
    if (W16(widget, 0x70) < count) {
        if (key == 0x4900 && W16(widget, 0xe8) != 0) {
            racesnd_play_frontend_sfx(0x25, 0x7f);
            W16(widget, 0xe8) = W16(widget, 0xe8) - 1;
            cl_mouse_x = W16(widget, 0xcc) + (W16(widget, 0xce) * 3) / 4;
            cl_mouse_y = W16(widget, 0xca) + W16(widget, 0xd0) / 2;
            mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
            ret = 2;
        }
        if (key == 0x5100 && W16(widget, 0xe8) + W16(widget, 0x70) < count) {
            racesnd_play_frontend_sfx(0x25, 0x7f);
            W16(widget, 0xe8) = W16(widget, 0xe8) + 1;
            cl_mouse_x = W16(widget, 0xd4) + (W16(widget, 0xd6) * 3) / 4;
            cl_mouse_y = W16(widget, 0xd2) + W16(widget, 0xd8) / 2;
            mouse_set_position(widget, cl_mouse_x, cl_mouse_y);
            ret = 2;
        }
        if (key == 0xd) {
            if (mouse_point_in_packed_rect(WPTR(widget, 0xca)) != 0 && W16(widget, 0xe8) != 0) {
                racesnd_play_frontend_sfx(0x25, 0x7f);
                W16(widget, 0xe8) = W16(widget, 0xe8) - 1;
                ret = 2;
            }
            if (mouse_point_in_packed_rect(WPTR(widget, 0xd2)) != 0 &&
                W16(widget, 0x70) + W16(widget, 0xe8) < count) {
                racesnd_play_frontend_sfx(0x25, 0x7f);
                W16(widget, 0xe8) = W16(widget, 0xe8) + 1;
                ret = 2;
            }
        }
    }
    return ret;
}

/* widget table slot: returns 0 */
/* 0x4bfaa0 */
int standings_popup_return_zero2(int a)
{
    (void)a;
    return 0;
}
