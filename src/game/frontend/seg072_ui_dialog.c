/* seg072: frontend UI core (ui_*): character filters, message boxes, menus, input boxes, the
   screen stack (mode 1..7), tooltips and the save/load dialog helpers.
   Rect convention: float rect[4] = { top, left, bottom, right }.  Button rects (g_ui_button_rects at
   0x726ca0) are 4 shorts per button: { y, x, w, h }. */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include "plat_io.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* pointer slots kept in int words of the data block (int in datasyms.tsv; listed in slots.tsv) */
#define UI_MSG_STRS     (*(char ***)&g_ui_msg_strs)            /* message lines */
#define UI_CLOSE_CB     (*(void **)&g_ui_close_cb)             /* close callback */
#define UI_TIP_BTNS     (*(unsigned char ***)&g_ui_tip_btns)   /* tooltips of the main buttons */
#define UI_TIP_EXTRA    (*(unsigned char ***)&g_ui_tip_extra)  /* tooltips of the extra buttons */
#define UI_CB6_DRAW     (*(void **)&DAT_00726bfc)              /* mode 6 callbacks */
#define UI_CB6_KEY      (*(void **)&DAT_00726c00)
#define UI_CB7_DRAW     (*(void **)&DAT_00726c04)              /* mode 7 callbacks */
#define UI_CB7_RESULT   (*(void **)&DAT_00726c08)
#define UI_CB7_KEY      (*(void **)&DAT_00726c0c)
#define LIST_FRAME_CB   (*(void **)&DAT_00726c1c)              /* mode 5 per-frame callback */
#define LIST_ROWCB      (*(void **)&g_list_rowcb)              /* mode 5 row text callback */
#define SAVE_LIST       (*(void **)&g_ui_save_list)            /* the file list grid widget */
#define SAVE_FN_SAVE    (*(void **)&g_save_fn_save)            /* saver of the dialog type */
#define SAVE_FN_EXISTS  (*(void **)&g_save_fn_exists)          /* "exists" predicate of the dialog type */





/* strict point-in-rect test of an int point against a float rect */
/* 0x47fc10 */
int ui_point_in_rect(int x, int y, float y0, float x0, float y1, float x1)
{
    if ((float)x <= x0 || x1 <= (float)x || (float)y <= y0 || y1 <= (float)y)
        return 0;
    return 1;
}

/* 0x20 <= c < 0x100 */
/* 0x47fc70 */
int ui_is_printable_char(int c)
{
    if (c >= 0x20 && c <= 0xff)
        return 1;
    return 0;
}

/* 0x47fca0 */
unsigned int ui_is_printable_char_wrap1(int c)
{
    unsigned int r;

    r = ui_is_printable_char(c);
    return r;
}

/* non-empty string whose chars are all printable */
/* 0x47fcc0 */
unsigned char ui_str_all_printable(unsigned char *s)
{
    unsigned char *p;
    int r;

    if (s != 0 && (p = s, *s != 0)) {
        for (;;) {
            if (*p == 0)
                return 1;
            r = ui_is_printable_char(*p);
            if ((char)r == 0)
                break;
            p++;
        }
        return 0;
    }
    return 0;
}

/* printable and (space, A-Z or a-z) */
/* 0x47fd20 */
char ui_is_alpha_or_space(int c)
{
    int r;
    char ok;

    r = ui_is_printable_char(c);
    ok = (char)r;
    if (ok != 0) {
        if (c == 0x20 || (c > 0x40 && c < 0x5b) || (c > 0x60 && c < 0x7b))
            ok = 1;
        else
            ok = 0;
    }
    return ok;
}

/* 0x47fd70 */
unsigned char ui_str_all_alpha_or_space(unsigned char *s)
{
    unsigned char *p;
    char r;

    if (s != 0 && (p = s, *s != 0)) {
        for (;;) {
            if (*p == 0)
                return 1;
            r = ui_is_alpha_or_space(*p);
            if (r == 0)
                break;
            p++;
        }
        return 0;
    }
    return 0;
}

/* space # ( ) * , - . / and 0-9 ("phone number" style) */
/* 0x47fe40 */
int ui_is_digit_or_punct(int c)
{
    unsigned char ok = 0;

    switch (c - 0x20) {
    case 0: case 3: case 8: case 9: case 10: case 0xc: case 0xd: case 0xe:
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16:
    case 0x17: case 0x18: case 0x19:
        ok = 1;
    }
    return ok;
}

/* 0x47fe70 */
unsigned char ui_str_all_digit_or_punct(unsigned char *s)
{
    unsigned char *p;
    int r;

    if (s != 0 && (p = s, *s != 0)) {
        for (;;) {
            if (*p == 0)
                return 1;
            r = ui_is_digit_or_punct(*p);
            if ((char)r == 0)
                break;
            p++;
        }
        return 0;
    }
    return 0;
}

/* 0x47fed0 */
unsigned int ui_is_printable_char_wrap5(int c)
{
    unsigned int r;

    r = ui_is_printable_char(c);
    return r;
}

/* invalid: 0, 9, 0x2a '*', 0x2f '/', 0x3a ':', 0x3c '<', 0x3e '>', 0x3f '?', 0x5c backslash, 0x7c '|'
   (DOS filename chars); everything else is valid */
/* 0x47fef0 */
unsigned char ui_is_valid_filename_char(unsigned int c)
{
    int bad;

    if (c < 0x3a) {
        if (c < 9) {
            bad = c == 0;
        } else {
            if (c < 10)
                return 0;
            if (c < 0x2a)
                return 1;
            if (c < 0x2b)
                return 0;
            bad = c == 0x2f;
        }
    } else {
        if (c < 0x3b)
            return 0;
        if (c < 0x3f) {
            if (c < 0x3c)
                return 1;
            if (c < 0x3d)
                return 0;
            bad = c == 0x3e;
        } else {
            if (c < 0x40)
                return 0;
            if (c < 0x5c)
                return 1;
            if (c < 0x5d)
                return 0;
            bad = c == 0x7c;
        }
    }
    if (bad)
        return 0;
    return 1;
}

/* length <= 8 and every char passes ui_is_valid_filename_char */
/* 0x47ff50 */
unsigned char ui_is_valid_filename(char *s)
{
    int len, i;
    unsigned char r;

    if (s == 0)
        return 0;
    len = strlen(s);
    if (len < 0 || len > 8)
        return 0;
    for (i = 0; i < len; i++) {
        r = ui_is_valid_filename_char((unsigned char)s[i]);
        if (r == 0)
            return 0;
    }
    return 1;
}

/* filter 0 filename, 1/2 printable, 3 alpha+space, 4 digit/punct, 5 printable */
/* 0x47ffe0 */
char ui_char_allowed_for_filter(unsigned int c, int filter)
{
    unsigned char r = 0;
    unsigned int u;
    int i;

    switch (filter) {
    case 0:
        r = ui_is_valid_filename_char(c);
        break;
    case 1:
    case 2:
        u = ui_is_printable_char_wrap1(c);
        r = (unsigned char)u;
        break;
    case 3:
        r = ui_is_alpha_or_space(c);
        break;
    case 4:
        i = ui_is_digit_or_punct(c);
        r = (unsigned char)i;
        break;
    case 5:
        u = ui_is_printable_char_wrap5(c);
        r = (unsigned char)u;
    }
    return r;
}

/* string version of the filter; empty or NULL -> 0, filter 2 always 1 */
/* 0x480060 */
unsigned char ui_string_allowed_for_filter(unsigned char *s, int filter)
{
    unsigned char r = 0;

    if (s != 0 && *s != 0) {
        switch (filter) {
        case 0:
            r = ui_is_valid_filename((char *)s);
            break;
        case 1:
            r = ui_str_all_printable(s);
            break;
        case 2:
            r = 1;
            break;
        case 3:
            r = ui_str_all_alpha_or_space(s);
            break;
        case 4:
            r = ui_str_all_digit_or_punct(s);
        }
        return r;
    }
    return 0;
}

/* 0x4800e0 */
void ui_clear_disabled_buttons(void)
{
    memset((&g_ui_button_disabled), 0, 0x28);
}

/* 0x480100 */
void ui_set_button_enabled(int idx, int enabled)
{
    (&g_ui_button_disabled)[idx] = enabled == 0;
}

/* 0x480130 */
int ui_button_enabled(int idx)
{
    if ((&g_ui_button_disabled)[idx] == 0)
        return 1;
    return 0;
}

/* 0x480160 */
void ui_set_button_text(int idx, char *text)
{
    g_ui_button_texts[idx] = text;
}

/* 0x480190 */
unsigned char ui_is_active(void)
{
    return g_ui_active;
}

/* 0x4801a0 */
int ui_get_mode(void)
{
    return g_ui_mode;
}

/* 0x4801b0 */
void ui_set_alpha(unsigned char a)
{
    g_ui_alpha = a;
}

/* dialog background, borders and header art for the rect {top,left,bottom,right} */
/* 0x4801d0 */
void ui_draw_frame(float *rect)
{
    int x, y, w, h, t, off;
    int sx, sy;                      /* origin of the top/left bars (animated while fading in) */
    unsigned int c1, c2, c3, c4;
    int a;
    int q1, q2, q3, q4;

    x = (int)rect[1];
    y = (int)rect[0];
    w = (int)(rect[3] - rect[1]);
    h = (int)(rect[2] - rect[0]);
    a = (int)g_ui_alpha;
    if (a < 0xff) {
        t = ((a * 0xb0) / 0xff) * 0x1000000;
        c1 = t + 0xbc;
        c2 = t + 0xbc;
        c3 = t + 0x3e3058;
        c4 = t + 0x3e3058;
        off = (0xff - (int)g_ui_alpha) * 2;
        sx = x + off;
        sy = y + off;
    } else {
        c1 = 0xb00000bc;
        c2 = 0xb00000bc;
        c3 = 0xb03e3058;
        c4 = 0xb03e3058;
        sx = x;
        sy = y;
    }
    if ((g_render_flags & 1) || (g_render_flags & 8)) {
        sx = x;
        sy = y;
    }
    if (g_fe_alt_render_mode != 0) {
        thrashed_fill_rect_gradient_wh(x, y, w, h, c1, c2, c3, c4);
        thrashed_fill_rect_gradient_wh(x, y - 0xf, w, 0xf, 0xcc080030, 0xcc080030, 0xcc080030, 0xcc080030);
        thrashed_fill_rect_gradient_wh(x, y - 10, w, 5, 0xff074a9d, 0xff050a43, 0xff050a43, 0xff074a9d);
        thrashed_fill_rect_gradient_wh(x - 0xd, y, 0xd, h, 0xcc080030, 0xcc080030, 0xcc080030, 0xcc080030);
        thrashed_fill_rect_gradient_wh(x - 8, y, 4, h, 0xff074a9d, 0xff074a9d, 0xff050a43, 0xff050a43);
        q1 = x - 0x33;
        q2 = y - 0x1b;
        q3 = (int)((float)q1 + g_k_023);
        q4 = (int)((float)q2 + g_k_027);
        thrashed_draw_transformed_quad_tex(q1, q2, q3, q2, q3, q4, q1, q4,
                0x3f160000, 0x3f220000, 0x3f7f0000, 0x3f220000, 0x3f7f0000, 0x3f450000, 0x3f160000, 0x3f450000,
                g_tex_ui, g_ui_alpha * 0x1000000 + 0xffffff);
        return;
    }
    thrashed_fill_rect_gradient_wh(x, y, w, h, c1, c2, c3, c4);
    thrashed_fill_rect_gradient_wh(sx, y, w, 0xf, 0xcc080030, 0xcc080030, 0xcc080030, 0xcc080030);
    thrashed_fill_rect_gradient_wh(sx, y + 5, w, 5, 0xff074a9d, 0xff050a43, 0xff050a43, 0xff074a9d);
    thrashed_fill_rect_gradient_wh(x, sy, 0xd, h, 0xcc080030, 0xcc080030, 0xcc080030, 0xcc080030);
    thrashed_fill_rect_gradient_wh(x + 5, sy, 4, h, 0xff074a9d, 0xff074a9d, 0xff050a43, 0xff050a43);
    thrashed_draw_image_tinted(DAT_00726c60, x - 0x29, y - 0xe, g_ui_alpha * 0x1000000 + 0xffffff);
}

/* measures the strings and centers a box of the needed size on the 640x480 screen into rect */
/* 0x480550 */
void ui_layout_box(int count, char **strs, int flag_a, int flag_b, float *rect)
{
    int i, w, h, maxw, left, top;

    maxw = 0;
    fe_text_select_font(0);
    for (i = 0; i < count; i++) {
        w = fe_text_width(strs[i], 0);
        if (maxw < (short)w)
            maxw = (short)w;
    }
    if (g_fe_alt_render_mode == 0)
        maxw = maxw + 0x33;
    else
        maxw = maxw + 0x34;
    maxw = maxw + 0x1e;
    h = count * 0x1e + 0x1e;
    if (flag_a != 0)
        h = count * 0x1e + 0x4b;
    if (flag_b != 0)
        h = h + 0x2d;
    if (0x27f < maxw)
        maxw = 0x27f;
    if (0x1df < h)
        h = 0x1df;
    if (g_fe_alt_render_mode == 0 && maxw < 0xbe)
        maxw = 0xbe;
    left = 0x140 - maxw / 2;
    top = 0xf0 - h / 2;
    rect[0] = (float)top;
    rect[1] = (float)left;
    rect[3] = (float)(left + maxw);
    rect[2] = (float)(top + h);
    g_ui_alpha = 0;
    if (g_render_flags & 1)
        ui_set_opaque();
}

/* like ui_layout_box for a row of buttons: summed widths, centered about y=0x146 */
/* 0x480700 */
void ui_layout_list_box(int count, char **strs, float *rect)
{
    char *s;
    int i, w, total, left;

    fe_text_select_font(0);
    total = 0xf;
    for (i = 0; i < count; i++) {
        s = strs[i];
        if (s != 0) {
            w = fe_text_width(s, 0);
            total = total + (short)w + 0xf;
            if (g_fe_alt_render_mode == 0)
                total = total + 0x3c;
            else
                total = total + 0x30;
        }
    }
    if (0x27f < total)
        total = 0x27f;
    if (g_fe_alt_render_mode == 0 && total < 0xbe)
        total = 0xbe;
    left = 0x146 - total / 2;
    rect[0] = 210.0f;
    rect[1] = (float)left;
    rect[3] = (float)(left + total);
    rect[2] = 270.0f;
    g_ui_alpha = 0;
    if (g_render_flags & 1)
        g_ui_alpha = 0xff;
}

/* fills BTN[] (y, x, w, h per button) from the text widths; flag != 0: stacked column from the
   bottom of rect, flag == 0: a row spread over the rect.  The original leaves a garbage value in
   EAX (callers ignore it). */
/* 0x480890 */
void ui_layout_buttons(int count, char **strs, int flag, float *rect)
{
    int i, w, ytop, step, hh, cx;
    short minx;
    char *s;
    short *b = (&g_ui_button_rects);

    fe_text_select_font(0);
    cx = g_ui_col_cx;
    if (flag != 0) {
        ytop = (int)(rect[2] + K_02b);
        minx = 0x280;
        for (i = count - 1; i >= 0; i--) {
            s = strs[i];
            ytop = ytop - 0x1e;
            if (g_fe_alt_render_mode == 0) {
                w = (short)fe_text_width(s, 0) + 5;
            } else {
                w = fe_text_width(s, 0);
                w = (int)((float)(short)w + K_02f);
            }
            b[i * 4 + 1] = (short)((cx - w / 2) + 8);
            if (b[i * 4 + 1] < minx)
                minx = b[i * 4 + 1];
            b[i * 4 + 2] = (short)w;
            b[i * 4 + 3] = 0x11;
            if (g_fe_alt_render_mode != 0)
                b[i * 4 + 3] = 0x1e;
            b[i * 4] = (short)ytop;
        }
        for (i = count - 1; i >= 0; i--) {
            if (strs[i] != NULL)
                b[i * 4 + 1] = minx;
        }
    } else {
        ytop = (int)(rect[2] + K_02b + g_k_033);
        hh = (int)(rect[3] - rect[1]);
        step = hh / (count + 1);
        for (i = 0; i < count; i++) {
            s = strs[i];
            if (s == 0)
                continue;
            if (g_fe_alt_render_mode != 0) {
                w = fe_text_width(s, 0);
                w = (int)((float)(short)w + K_02f);
            } else {
                w = fe_text_width(s, 0);
            }
            b[i * 4 + 2] = (short)w;
            hh = b[i * 4 + 2];
            b[i * 4 + 1] = (short)(int)((float)step + rect[1] + (float)(step * i) - (float)(hh / 2) + g_k_037);
            b[i * 4 + 3] = 0x1e;
            b[i * 4] = (short)ytop;
        }
        if (count == 2 && g_fe_alt_render_mode != 0) {
            b[5] = b[5] + 10;
            b[1] = b[1] - 10;
        }
    }
}

/* 0x480b70 */
unsigned int ui_color_white_alpha(void)
{
    return g_ui_alpha << 0x18 | 0xffffff;
}

/* 0x480b90 */
unsigned int ui_color_gold_alpha(void)
{
    return g_ui_alpha << 0x18 | 0x34f9d5;
}

/* draws the message lines (0x1e apart) centered in rect, in gold */
/* 0x480bb0 */
void ui_draw_message_lines(int count, char **strs, float *rect)
{
    unsigned char *s;
    unsigned int color;
    int i, cx, cy, x;

    cx = (int)((rect[3] - rect[1]) * DAT_0059603b + rect[1]);
    cy = (int)rect[0];
    cy = cy + 0x13;
    fe_text_select_font(0);
    color = ui_color_gold_alpha();
    for (i = 0; i < count; i++) {
        s = (unsigned char *)strs[i];
        if (s != 0) {
            x = cx;
            if (g_fe_alt_render_mode == 0)
                x = cx + 10;
            fe_draw_text_aligned(s, x, cy + i * 0x1e, 0, 2, color);
        }
    }
}


/* texture coordinates (a9..a16 of the quads) of the left cap, the stretched middle and the right
   cap of the highlighted / normal button art */
static const unsigned int btn_uv_sel[3][8] = {
    { 0x3f4e0000, 0x3f5e0000, 0x3f5d0000, 0x3f5e0000, 0x3f5d0000, 0x3f6e0000, 0x3f4e0000, 0x3f6e0000 },
    { 0x3f5c0000, 0x3f5e0000, 0x3f5c0000, 0x3f5e0000, 0x3f5c0000, 0x3f6e0000, 0x3f5c0000, 0x3f6e0000 },
    { 0x3f5f0000, 0x3f5e0000, 0x3f800000, 0x3f5e0000, 0x3f800000, 0x3f6e0000, 0x3f5f0000, 0x3f6e0000 }
};
static const unsigned int btn_uv_norm[3][8] = {
    { 0x3f4e0000, 0x3f6f0000, 0x3f5d0000, 0x3f6f0000, 0x3f5d0000, 0x3f7f0000, 0x3f4e0000, 0x3f7f0000 },
    { 0x3f5c0000, 0x3f6f0000, 0x3f5c0000, 0x3f6f0000, 0x3f5c0000, 0x3f7f0000, 0x3f5c0000, 0x3f7f0000 },
    { 0x3f5f0000, 0x3f6f0000, 0x3f800000, 0x3f6f0000, 0x3f800000, 0x3f7f0000, 0x3f5f0000, 0x3f7f0000 }
};

/* alt-render button: three textured quads (left cap, middle, right cap) */
static void ui_button_quads(int x, int y, int w, const unsigned int uv[3][8], unsigned int color)
{
    int x1, x2, x3, y1;

    x1 = (int)((float)x + g_k_043);
    y1 = (int)((float)y + g_k_047);
    thrashed_draw_transformed_quad_tex(x, y, x1, y, x1, y1, x, y1,
            uv[0][0], uv[0][1], uv[0][2], uv[0][3], uv[0][4], uv[0][5], uv[0][6], uv[0][7],
            g_tex_ui, color);
    x1 = (int)((float)x + g_k_043);
    x2 = (int)((float)(x + w) + K_04b);
    y1 = (int)((float)y + g_k_047);
    thrashed_draw_transformed_quad_tex(x1, y, x2, y, x2, y1, x1, y1,
            uv[1][0], uv[1][1], uv[1][2], uv[1][3], uv[1][4], uv[1][5], uv[1][6], uv[1][7],
            g_tex_ui, g_ui_alpha * 0x1000000 + 0xffffff);
    x2 = (int)((float)(x + w) + K_04b);
    x3 = (int)((float)x2 + K_04f);
    y1 = (int)((float)y + g_k_047);
    thrashed_draw_transformed_quad_tex(x2, y, x3, y, x3, y1, x2, y1,
            uv[2][0], uv[2][1], uv[2][2], uv[2][3], uv[2][4], uv[2][5], uv[2][6], uv[2][7],
            g_tex_ui, g_ui_alpha * 0x1000000 + 0xffffff);
}

/* draws the buttons: disabled (dimmed), selected (highlight art) and normal (gold).  Returns its
   first argument (the rect, unused). */
/* 0x480c70 */
float *ui_draw_buttons(float *rect, int selected)
{
    unsigned char *s;
    unsigned int c28, color, uv;
    int i, x, y, w, ix;
    short *b = (&g_ui_button_rects);

    fe_text_select_font(0);
    for (i = 0; i < g_ui_button_count; i++) {
        s = (unsigned char *)g_ui_button_texts[i];
        if (s == 0)
            continue;
        x = b[i * 4 + 1];
        y = b[i * 4];
        w = b[i * 4 + 2];
        uv = g_ui_alpha * 0x1000000 + 0xffffff;
        if (ui_button_enabled(i) == 0) {
            if ((g_render_flags & 1) == 0)
                c28 = 0x34f9d5;
            else
                c28 = 0xff000040;
            thrashed_draw_image_tinted(DAT_00726c70, x - 0x11, y + 1, 0x40ffffff);
            thrashed_fill_rect_gradient_wh(x - 4, y + 1, w + 9, 1, 0x4034f9d5, c28, c28, 0x4034f9d5);
            thrashed_fill_rect_gradient_wh(x - 8, y + 0x10, w + 10, 1, 0x4034f9d5, c28, c28, 0x4034f9d5);
            fe_draw_text_aligned(s, x, y, 0, 0, 0x6634f9d5);
        } else {
            color = g_ui_alpha * 0x1000000 + 0xffffff;
            if (i == selected) {
                if (g_fe_alt_render_mode == 0) {
                    if ((g_render_flags & 1) == 0)
                        c28 = 0xffffff;
                    else
                        c28 = 0xff000040;
                    thrashed_draw_image_tinted(DAT_00726c74, x - 0x11, y + 1, g_ui_alpha * 0x1000000 + 0xffffff);
                    thrashed_fill_rect_gradient_wh(x - 5, y + 1, w + 10, 1, uv, c28, c28, uv);
                    thrashed_fill_rect_gradient_wh(x - 10, y + 0x10, w + 0xc, 1, uv, c28, c28, uv);
                    uv = ui_color_white_alpha();
                    ix = x;
                } else {
                    ui_button_quads(x, y, w, btn_uv_sel, color);
                    uv = ui_color_white_alpha();
                    ix = (int)((float)x + g_k_043);
                }
                fe_draw_text_aligned(s, ix, y, 0, 0, uv);
            } else {
                uv = g_ui_alpha * 0x1000000 + 0x34f9d5;
                if (g_fe_alt_render_mode == 0) {
                    if ((g_render_flags & 1) == 0)
                        c28 = 0x34f9d5;
                    else
                        c28 = 0xff000040;
                    thrashed_draw_image_tinted(DAT_00726c70, x - 0x11, y + 1, g_ui_alpha * 0x1000000 + 0xffffff);
                    thrashed_fill_rect_gradient_wh(x - 4, y + 1, w + 9, 1, uv, c28, c28, uv);
                    thrashed_fill_rect_gradient_wh(x - 9, y + 0x10, w + 0xb, 1, uv, c28, c28, uv);
                    uv = ui_color_gold_alpha();
                    fe_draw_text_aligned(s, x, y, 0, 0, uv);
                } else {
                    ui_button_quads(x, y, w, btn_uv_norm, color);
                    uv = ui_color_gold_alpha();
                    ix = (int)((float)x + g_k_043);
                    fe_draw_text_aligned(s, ix, y, 0, 0, uv);
                }
            }
        }
    }
    return rect;
}


/* header bar above the input field (only in the normal render mode, once fully faded in) */
/* 0x481450 */
void ui_draw_title_bar(float *rect)
{
    int y, w, x, ww;
    unsigned int c1;

    if (g_fe_alt_render_mode == 0) {
        y = (int)(rect[2] + g_k_053 + g_k_057);
        w = g_ui_extra_button_rects;
        ww = (int)(rect[3] - rect[1]);
        x = (int)rect[1] + (ww - w) / 2;
        c1 = (((int)g_ui_alpha * 0x3c) / 0xff) * 0x1000000 + 0x20;
        if ((int)g_ui_alpha >= 0xff)
            thrashed_draw_beveled_rect(x, y - 1, w, 0x14, c1, c1, c1, c1);
    }
}

/* the edit buffer centered below the message lines, with a blinking cursor.  Filter 2 (password)
   masks the text with '*' while drawing. */
/* 0x481530 */
void ui_draw_input_field(float *rect)
{
    char saved[128];
    int i, tw, tw2, ty, tx, ew, mid, left;
    unsigned int color;

    if (g_ui_input_filter == 2) {
        strcpy(saved, (&g_ui_input_buffer));
        for (i = 0; (unsigned int)i < strlen(saved); i++)
            (&g_ui_input_buffer)[i] = 0x2a;
    }
    tw = (short)fe_text_width((&g_ui_input_buffer), 0);
    ty = (int)(rect[2] + K_05f + g_k_063);
    mid = (int)(rect[1] + rect[3]);
    tx = (mid / 2 - tw / 2) - 3;
    fe_text_select_font(0);
    tw2 = (short)fe_text_width((&g_ui_input_buffer), 0);
    ew = g_ui_extra_button_rects;
    if (ew < tw2) {
        mid = (int)(rect[1] + rect[3]);
        left = mid / 2 - ew / 2;
        mid = (int)(rect[1] + rect[3]);
        tx = ((mid / 2 + ew / 2) - tw2) - 7;
        if (g_fe_alt_render_mode == 0)
            screen_set_clip_rect(left, 0, 0x280 - left, 0x1e0);
    }
    color = ui_color_white_alpha();
    fe_draw_text_aligned((unsigned char *)(&g_ui_input_buffer), tx, ty, 0, 0, color);
    g_ui_cursor_tick = (g_ui_cursor_tick + 1) % 0x19;
    if (g_ui_cursor_tick > 0xc) {
        if (g_fe_alt_render_mode != 0) {
            color = ui_color_white_alpha();
            fe_draw_text_aligned((unsigned char *)&DAT_0059605b, tx + tw, ty, 0, 0, color);
        } else {
            color = g_ui_alpha * 0x1000000 - 1;
            thrashed_fill_rect_gradient_wh(tx + tw, ty + 0xd, 7, 1, color, color, color, color);
        }
    }
    if (g_fe_alt_render_mode == 0)
        screen_set_clip_rect(0, 0, 0x280, 0x1e0);
    if (g_ui_input_filter == 2)
        strcpy((&g_ui_input_buffer), saved);
}

/* puts the mouse at the lower right of button idx (and publishes it to the platform layer) */
/* 0x4817a0 */
void ui_set_mouse_to_button(int idx)
{
    short *b = (&g_ui_button_rects);

    if (idx > -1 && idx < g_ui_button_count) {
        if (g_fe_alt_render_mode == 0) {
            cl_mouse_x = b[idx * 4 + 2] + b[idx * 4 + 1] - 2;
            cl_mouse_y = b[idx * 4 + 3] + b[idx * 4] - 2;
        } else {
            cl_mouse_x = b[idx * 4 + 2] + b[idx * 4 + 1] - 0x20;
            cl_mouse_y = b[idx * 4 + 3] + b[idx * 4] - 0xe;
        }
        mouse_set_position(0, cl_mouse_x, cl_mouse_y);
    }
}

/* index of the button under the mouse, or -1 */
/* 0x481880 */
int ui_hit_test_buttons(void)
{
    int i;
    short *b = (&g_ui_button_rects);

    if (g_fe_alt_render_mode == 0) {
        for (i = 0; i < g_ui_button_count; i++) {
            if (b[i * 4] - 1 < cl_mouse_y && cl_mouse_y < b[i * 4] + b[i * 4 + 3]
                    && b[i * 4 + 1] - 0xf < cl_mouse_x && cl_mouse_x < b[i * 4 + 2] + b[i * 4 + 1] + 10)
                return i;
        }
    } else {
        for (i = 0; i < g_ui_button_count; i++) {
            if (b[i * 4] < cl_mouse_y && cl_mouse_y < b[i * 4] + b[i * 4 + 3]
                    && b[i * 4 + 1] < cl_mouse_x && cl_mouse_x < b[i * 4 + 2] + b[i * 4 + 1] - 0xc)
                return i;
        }
    }
    return -1;
}

/* 0x4819f0 */
int ui_get_selected_button(void)
{
    return g_ui_selected_button;
}

/* mode 1: a message box (count lines of text) with a row/column of buttons; p7 selects the
   column layout; p8 = close callback */
/* 0x481a00 */
void ui_show_menu(int x, char **y, int count, char **strs, void *cb_arg, int sel, int p7, void *p8)
{
    float ra[4], rb[4];
    CC_F32 float dA1, dA0, dB1, dB0;
    CC_F32 float midx, midy, hw, extra, bw;

    UI_TIP_BTNS = 0;
    UI_TIP_EXTRA = 0;
    ui_clear_disabled_buttons();
    menu_clear_hint_text();
    g_ui_tip_text = 0;
    g_ui_msg_count = x;
    UI_MSG_STRS = y;
    g_ui_mode = 1;
    g_ui_active = 1;
    g_ui_button_count = count;
    g_ui_button_texts = strs;
    g_ui_selected_button = sel;
    UI_TIP_BTNS = cb_arg;
    if (g_ui_selected_button < 0)
        g_ui_selected_button = 0;
    else if (g_ui_button_count - 1 < g_ui_selected_button)
        g_ui_selected_button = g_ui_button_count - 1;
    if (p7 == 0) {
        ui_layout_box(g_ui_msg_count, UI_MSG_STRS, 1, 0, ra);
        ui_layout_list_box(g_ui_button_count, g_ui_button_texts, rb);
    } else {
        ui_layout_box(g_ui_msg_count, UI_MSG_STRS, 0, 0, ra);
        ui_layout_box(g_ui_button_count, g_ui_button_texts, 0, 0, rb);
    }
    dA1 = ra[3] - ra[1];
    dA0 = ra[2] - ra[0];
    dB1 = rb[3] - rb[1];
    dB0 = rb[2] - rb[0];
    midx = (float)((double)dA1 * DAT_0059606b + ra[1]);
    midy = (float)(DAT_0059606b * dA0 + ra[0]);
    if (p7 != 0) {
        extra = dA0 + dB0 + DAT_00596073;
        hw = dA1;
        if (dA1 < dB1)
            hw = dB1;
        g_ui_col_cx = (int)midx;
    } else {
        bw = (float)((double)dB1 + DAT_0059607b);
        g_ui_col_cx = (int)(midx - (double)bw * DAT_0059606b);
        hw = dA1;
        if (dA1 < dB1)
            hw = dB1;
        extra = dA0;
    }
    (&g_ui_rect)[0] = (float)(midy - extra * DAT_00596083);
    (&g_ui_rect)[1] = (float)(midx - hw * DAT_00596083);
    (&g_ui_rect)[3] = (float)(hw * DAT_00596083 + midx);
    (&g_ui_rect)[2] = (float)(DAT_00596083 * extra + midy);
    ui_layout_buttons(g_ui_button_count, g_ui_button_texts, p7, (&g_ui_rect));
    ui_set_mouse_to_button(g_ui_selected_button);
    UI_CLOSE_CB = 0;
    if (p8 != 0)
        UI_CLOSE_CB = p8;
}

/* mode 1 keys: Enter 1, Esc 3, arrows move the selection over enabled buttons */
/* 0x481c50 */
int ui_menu_key_handler(unsigned short key)
{
    int r;

    if (key < 0x4800) {
        if (key > 0xc) {
            if (key < 0xe) {
                if (g_ui_selected_button == -1 || (r = ui_button_enabled(g_ui_selected_button), r != 0))
                    return 1;
            } else if (key == 0x1b) {
                return 3;
            }
        }
    } else {
        if (key > 0x4800) {
            if (key > 0x4cff) {
                if (key > 0x4d00 && key != 0x5000)
                    return 0;
                do {
                    g_ui_selected_button = g_ui_selected_button + 1;
                    if (g_ui_button_count - 1 < g_ui_selected_button)
                        g_ui_selected_button = 0;
                    r = ui_button_enabled(g_ui_selected_button);
                } while (r == 0);
                ui_set_mouse_to_button(g_ui_selected_button);
                return 0;
            }
            if (key != 0x4b00)
                return 0;
        }
        do {
            g_ui_selected_button = g_ui_selected_button - 1;
            if (g_ui_selected_button < 0)
                g_ui_selected_button = g_ui_button_count - 1;
            r = ui_button_enabled(g_ui_selected_button);
        } while (r == 0);
        ui_set_mouse_to_button(g_ui_selected_button);
    }
    return 0;
}

/* mode 1 per frame: hover selection (+ click sound), frame, text, buttons */
/* 0x481d80 */
int ui_menu_update(void)
{
    int hit;

    g_ui_sel_extra = -1;
    hit = ui_hit_test_buttons();
    if (hit < 0 || g_ui_button_count <= hit) {
        g_ui_selected_button = -1;
        hit = g_ui_selected_button;
    } else if (g_ui_selected_button != hit) {
        racesnd_play_frontend_sfx(0x24, 0x7f);
    }
    g_ui_selected_button = hit;
    ui_draw_frame((&g_ui_rect));
    ui_draw_message_lines(g_ui_msg_count, UI_MSG_STRS, (&g_ui_rect));
    ui_draw_buttons((&g_ui_rect), g_ui_selected_button);
    return 0;
}

/* 0x481e20 */
void ui_message_reset_timer(void)
{
    DAT_00726d04 = 1;
    DAT_00726d00 = 0;
}

/* mode 2: message box that closes after |timeout| ticks (or on a key unless timeout <= 0 sets
   the dismissable flag) */
/* 0x481e40 */
void ui_show_message(int x, char **y, int timeout, unsigned char flag, void *cb)
{
    UI_TIP_BTNS = 0;
    g_ui_tip_text = 0;
    ui_clear_disabled_buttons();
    menu_clear_hint_text();
    g_ui_mode = 2;
    g_ui_active = 1;
    DAT_00726d00 = g_ticks;
    if (timeout < 1)
        timeout = -timeout;
    DAT_00726d08 = flag;
    if (timeout < 1)
        DAT_00726d08 = 1;
    g_ui_msg_count = x;
    UI_MSG_STRS = y;
    DAT_00726d04 = timeout;
    ui_layout_box(x, y, 0, 0, (&g_ui_rect));
    UI_CLOSE_CB = 0;
    if (cb != 0)
        UI_CLOSE_CB = cb;
}

/* mode 2 keys (only when dismissable): Enter 1, Esc 3, Space 2 */
/* 0x481f00 */
int ui_message_key_handler(unsigned short key)
{
    int r = 0;

    if (DAT_00726d08 != 0) {
        if (key < 0x1b) {
            if (key == 0xd)
                r = 1;
        } else if (key < 0x1c) {
            r = 3;
        } else if (key == 0x20) {
            r = 2;
        }
    }
    return r;
}

/* mode 2 per frame: draws; returns 4 when the timeout has elapsed */
/* 0x481f60 */
int ui_message_update(void)
{
    int r = 0;
    int d, timeout;

    g_ui_sel_extra = -1;
    ui_draw_frame((&g_ui_rect));
    ui_draw_message_lines(g_ui_msg_count, UI_MSG_STRS, (&g_ui_rect));
    timeout = DAT_00726d04;
    if (0 < timeout) {
        if (g_ticks - DAT_00726d00 < 1)
            d = -(g_ticks - DAT_00726d00);
        else
            d = g_ticks - DAT_00726d00;
        if (timeout <= d)
            r = 4;
    }
    return r;
}

/* single-line message box with text id (fixed timeout 0x226 ticks) */
/* 0x481ff0 */
void ui_show_message_text_id(int text_id)
{
    DAT_00726bc4 = text_get(text_id);
    ui_show_message(1, (char **)&DAT_00726bc4, 0x226, 1, 0);
}

/* 0x482030 */
void ui_show_callback_mode6(void *draw_cb, void *key_cb)
{
    UI_CB6_DRAW = draw_cb;
    UI_CB6_KEY = key_cb;
    g_ui_alpha = 0;
    g_ui_mode = 6;
    g_ui_active = 1;
}

/* 0x482070 */
void ui_show_callback_mode7(void *draw_cb, void *key_cb, void *a3)
{
    UI_CB7_DRAW = draw_cb;
    UI_CB7_KEY = key_cb;
    UI_CB7_RESULT = a3;
    g_ui_alpha = 0;
    g_ui_mode = 7;
    g_ui_active = 1;
}

/* 0x4820c0 */
void ui_set_close_callback(void *cb)
{
    UI_CLOSE_CB = 0;
    if (cb != 0)
        UI_CLOSE_CB = cb;
}

/* 0x4820e0 */
char *ui_get_input_buffer(void)
{
    return (&g_ui_input_buffer);
}


/* mode 3: message box with a text input field.  initial = text to start with (kept in 0x726e18),
   maxlen <= 0xff, filter selects ui_char_allowed_for_filter / ui_string_allowed_for_filter */
/* 0x4820f0 */
void ui_show_input(int x, char **y, int count, char **strs, int sel, unsigned char *initial,
        unsigned int maxlen, int filter, void *cb, int p10)
{
    float ra[4], rb[4];
    CC_F32 float wA, hA, wB, hB, midx, midy, bw, hw, f1;
    CC_F32 float wtot;
    int w;

    UI_TIP_BTNS = 0;
    UI_TIP_EXTRA = 0;
    g_ui_tip_text = 0;
    ui_clear_disabled_buttons();
    menu_clear_hint_text();
    g_ui_msg_count = x;
    UI_MSG_STRS = y;
    g_ui_mode = 3;
    g_ui_hover_row = 1;
    g_ui_active = 1;
    g_ui_button_count = count;
    g_ui_button_texts = strs;
    g_ui_selected_button = sel;
    if (sel < 0)
        g_ui_selected_button = 0;
    if (g_ui_button_count - 1 < g_ui_selected_button)
        g_ui_selected_button = g_ui_button_count - 1;
    ui_layout_box(g_ui_msg_count, UI_MSG_STRS, 1, 1, ra);
    ui_layout_list_box(g_ui_button_count, g_ui_button_texts, rb);
    wA = ra[3] - ra[1];
    hA = ra[2] - ra[0];
    wB = rb[3] - rb[1];
    hB = rb[2] - rb[0];
    midx = (float)(ra[1] + (double)wA * DAT_0059608b);
    midy = (float)(DAT_0059608b * hA + ra[0]);
    bw = (float)((double)wB + DAT_00596093);
    g_ui_col_cx = (int)(midx - DAT_0059608b * bw);
    hw = wA;
    if (wA < wB)
        hw = wB;
    (&g_ui_rect)[0] = (float)(midy - hA * DAT_0059609b);
    (&g_ui_rect)[1] = (float)(midx - hw * DAT_0059609b);
    (&g_ui_rect)[3] = (float)(hw * DAT_0059609b + midx);
    (&g_ui_rect)[2] = (float)(DAT_0059609b * hA + midy);
    memset((&g_ui_input_buffer), 0, 0x100);
    g_ui_input_init = initial;
    g_ui_input_filter = filter;
    if (maxlen < 0x100 && maxlen != 0)
        g_ui_input_max = maxlen;
    else
        g_ui_input_max = 0xff;
    g_ui_input_len = 0;
    if (ui_string_allowed_for_filter(g_ui_input_init, g_ui_input_filter) != 0) {
        strncpy((&g_ui_input_buffer), (char *)g_ui_input_init, g_ui_input_max);
        g_ui_input_len = strlen((&g_ui_input_buffer));
    }
    fe_text_select_font(0);
    w = fe_text_width((char *)&DAT_00596087, 0);
    f1 = (float)(short)w * (float)(int)g_ui_input_max;
    w = fe_text_width((char *)&DAT_00596089, 0);
    wtot = (float)(short)w + f1 + DAT_0059609f;
    if (*(int *)&wtot > 0x43700000)
        wtot = 240.0f;
    g_ui_extra_button_rects = (int)wtot;
    wtot = wtot + DAT_005960a3;
    if (hw < wtot) {
        if (!(640.0f > wtot))
            wtot = 640.0f + DAT_005960a7;
        if (!(480.0f > wtot))
            wtot = 480.0f + DAT_005960a7;
        (&g_ui_rect)[1] = (float)(midx - wtot * DAT_0059608b);
        (&g_ui_rect)[3] = (float)(DAT_0059608b * wtot + midx);
    }
    UI_CLOSE_CB = 0;
    if (cb != 0)
        UI_CLOSE_CB = cb;
    ui_layout_buttons(g_ui_button_count, g_ui_button_texts, 0, (&g_ui_rect));
    ui_set_mouse_to_button(g_ui_selected_button);
    (void)hB;
    (void)p10;
}

/* mode 3 keys: edit the buffer (backspace, Delete clears), Enter 1, Esc 3, left/right buttons */
/* 0x482470 */
int ui_input_key_handler(unsigned short key)
{
    char c;

    if (key < 0x1b) {
        if (key > 7) {
            if (key < 9) {
                if (g_ui_input_len < 1) {
                    g_ui_input_fresh = 0;
                    return 0;
                }
                (&g_ui_input_buffer)[g_ui_input_len - 1] = 0;
                g_ui_input_len = g_ui_input_len - 1;
                g_ui_input_fresh = 0;
                return 0;
            }
            if (key == 0xd) {
                g_ui_input_fresh = 0;
                return 1;
            }
        }
    } else {
        if (key < 0x1c) {
            g_ui_input_fresh = 0;
            return 3;
        }
        if (key < 0x4d00) {
            if (key == 0x4b00) {
                g_ui_selected_button = g_ui_selected_button - 1;
                if (g_ui_selected_button < 0)
                    g_ui_selected_button = g_ui_button_count - 1;
                ui_set_mouse_to_button(g_ui_selected_button);
                g_ui_input_fresh = 0;
                return 0;
            }
        } else {
            if (key < 0x4d01) {
                g_ui_selected_button = g_ui_selected_button + 1;
                if (g_ui_button_count - 1 < g_ui_selected_button)
                    g_ui_selected_button = 0;
                ui_set_mouse_to_button(g_ui_selected_button);
                g_ui_input_fresh = 0;
                return 0;
            }
            if (key == 0x5300) {
                memset((&g_ui_input_buffer), 0, 0x100);
                g_ui_input_len = 0;
                g_ui_input_fresh = 0;
                return 0;
            }
        }
    }
    if (g_ui_input_len < g_ui_input_max && (c = ui_char_allowed_for_filter(key & 0xff, g_ui_input_filter), c != 0)) {
        if (g_ui_input_fresh != 0) {
            memset((&g_ui_input_buffer), 0, 0x100);
            g_ui_input_len = 0;
        }
        (&g_ui_input_buffer)[g_ui_input_len] = (char)key;
        g_ui_input_len = g_ui_input_len + 1;
        g_ui_input_fresh = 0;
        return 0;
    }
    g_ui_input_fresh = 0;
    return 0;
}

/* mode 3 per frame */
/* 0x482630 */
int ui_input_update(void)
{
    int hit;

    g_ui_sel_extra = -1;
    hit = ui_hit_test_buttons();
    if (hit < 0 || g_ui_button_count <= hit) {
        g_ui_selected_button = -1;
        hit = g_ui_selected_button;
    } else if (g_ui_selected_button != hit) {
        racesnd_play_frontend_sfx(0x24, 0x7f);
    }
    g_ui_selected_button = hit;
    ui_draw_frame((&g_ui_rect));
    ui_draw_message_lines(g_ui_msg_count, UI_MSG_STRS, (&g_ui_rect));
    ui_draw_title_bar((&g_ui_rect));
    ui_draw_input_field((&g_ui_rect));
    ui_draw_buttons((&g_ui_rect), g_ui_selected_button);
    return 0;
}

/* 0x4826e0 */
int ui_get_selected_extra_button(void)
{
    return g_ui_sel_extra;
}

/* like ui_set_mouse_to_button for the extra button rects (same 4-short layout) */
/* 0x4826f0 */
void ui_set_mouse_to_extra_button(int idx)
{
    short *e = (&DAT_00726e20);

    if (idx > -1 && idx < g_ui_extra_button_count) {
        cl_mouse_x = e[idx * 4 + 2] + e[idx * 4 + 1] - 2;
        cl_mouse_y = e[idx * 4 + 3] + e[idx * 4] - 2;
        mouse_set_position(0, cl_mouse_x, cl_mouse_y);
    }
}

/* 0x482770 */
int ui_hit_test_extra_buttons(void)
{
    int i;
    short *e = (&DAT_00726e20);

    if (g_fe_alt_render_mode == 0) {
        for (i = 0; i < g_ui_extra_button_count; i++) {
            if (e[i * 4] - 1 < cl_mouse_y && cl_mouse_y < e[i * 4] + e[i * 4 + 3]
                    && e[i * 4 + 1] - 0xf < cl_mouse_x && cl_mouse_x < e[i * 4 + 2] + e[i * 4 + 1] + 10)
                return i;
        }
    } else {
        for (i = 0; i < g_ui_extra_button_count; i++) {
            if (e[i * 4] < cl_mouse_y && cl_mouse_y < e[i * 4] + e[i * 4 + 3]
                    && e[i * 4 + 1] < cl_mouse_x && cl_mouse_x < e[i * 4 + 2] + e[i * 4 + 1])
                return i;
        }
    }
    return -1;
}

/* lays the extra buttons out below each other (only when there are fewer than 6) */
/* 0x4828e0 */
float *ui_layout_extra_buttons(int count, char **strs, float *ret)
{
    char *s;
    int i, cx, y;
    short w;
    short *e = (&DAT_00726e20);

    fe_text_select_font(0);
    cx = DAT_00726ea0;
    y = DAT_00726ea4;
    for (i = 0; i < count; i++) {
        if (count < 6) {
            s = strs[i];
            w = 0;
            if (s != 0)
                w = (short)fe_text_width(s, 0);
            e[i * 4 + 1] = (short)cx;
            e[i * 4] = (short)y;
            e[i * 4 + 2] = w;
            if (g_fe_alt_render_mode == 0)
                e[i * 4 + 3] = 0x12;
            else
                e[i * 4 + 3] = 0x1e;
            y = y + e[i * 4 + 3];
        }
    }
    return ret;
}

/* the extra buttons: label plus checkbox (state pointer) */
/* 0x4829e0 */
void ui_draw_extra_buttons(void)
{
    int *state;
    unsigned char *s;
    int i, x, y, slot, x2, y2;
    unsigned int color, tint;
    short sz[4];
    short *e = (&DAT_00726e20);

    sz[0] = 10;
    sz[1] = 0;
    sz[2] = 10;
    sz[3] = 0;
    fe_text_select_font(0);
    for (i = 0; i < g_ui_extra_button_count; i++) {
        s = (unsigned char *)g_ui_extra_texts[i];
        if (s != 0) {
            if (g_fe_alt_render_mode == 0) {
                if (g_ui_sel_extra == i)
                    color = ui_color_white_alpha();
                else
                    color = ui_color_gold_alpha();
            } else if (g_ui_sel_extra == i) {
                color = 0xffffffff;
            } else {
                color = 0xff34f9d5;
            }
            x = e[i * 4 + 1];
            y = e[i * 4];
            state = g_ui_extra_state[i];
            if (g_fe_alt_render_mode == 0) {
                tint = g_ui_alpha * 0x1000000 + 0xffffff;
                if (state == 0) {
                    thrashed_draw_image_tinted(DAT_005b760c, x, y, tint);
                } else {
                    if (*state == 0) {
                        y2 = y + 2;
                        x2 = x + 3;
                        slot = DAT_005b760c;
                    } else {
                        y2 = y - 1;
                        slot = DAT_005b7608;
                        x2 = x;
                    }
                    thrashed_draw_image_tinted(slot, x2, y2, tint);
                }
                thrashed_get_image_size(DAT_005b7608, &sz[0], &sz[2]);
            } else {
                if (state == 0 || *state == 0)
                    tint = 0x800000;
                else
                    tint = 0x8000;
                thrashed_fill_rect_hgradient_wh(x, y, sz[0], sz[2], tint);
            }
            fe_draw_text_aligned(s, x + sz[0], y, 0, 0, color);
        }
    }
}

/* mode 4 keys: like mode 1 plus up/down over the extra buttons; Enter sets the state of the
   selected extra button */
/* 0x482b70 */
int ui_buttons_key_handler(unsigned short key)
{
    int *p;

    if (key < 0x4800) {
        if (key > 0xc) {
            if (key < 0xe) {
                if (g_ui_sel_extra > -1 && g_ui_sel_extra < g_ui_extra_button_count
                        && (p = g_ui_extra_state[g_ui_sel_extra], p != 0))
                    *p = 1;
                return 1;
            }
            if (key == 0x1b)
                return 3;
        }
    } else if (key < 0x4801) {
        g_ui_sel_extra = g_ui_sel_extra - 1;
        if (g_ui_sel_extra < 0)
            g_ui_sel_extra = g_ui_extra_button_count - 1;
        ui_set_mouse_to_extra_button(g_ui_sel_extra);
    } else if (key < 0x4d00) {
        if (key != 0x4b00)
            return 0;
        g_ui_selected_button = g_ui_selected_button - 1;
        if (g_ui_selected_button < 0)
            g_ui_selected_button = g_ui_button_count - 1;
        ui_set_mouse_to_button(g_ui_selected_button);
    } else {
        if (key < 0x4d01) {
            g_ui_selected_button = g_ui_selected_button + 1;
            if (g_ui_button_count - 1 < g_ui_selected_button)
                g_ui_selected_button = 0;
            ui_set_mouse_to_button(g_ui_selected_button);
            return 0;
        }
        if (key == 0x5000) {
            g_ui_sel_extra = g_ui_sel_extra + 1;
            if (g_ui_extra_button_count - 1 < g_ui_sel_extra)
                g_ui_sel_extra = 0;
            ui_set_mouse_to_extra_button(g_ui_sel_extra);
            return 0;
        }
    }
    return 0;
}

/* mode 4 per frame: hover over either button group */
/* 0x482cf0 */
int ui_buttons_update(void)
{
    int hit, hit2;

    hit = ui_hit_test_buttons();
    hit2 = ui_hit_test_extra_buttons();
    if (hit < 0 || g_ui_button_count <= hit) {
        if (hit2 < 0 || g_ui_extra_button_count <= hit2) {
            g_ui_selected_button = -1;
            g_ui_sel_extra = -1;
        } else {
            if (g_ui_sel_extra != hit2)
                racesnd_play_frontend_sfx(0x24, 0x7f);
            g_ui_selected_button = -1;
            g_ui_sel_extra = hit2;
        }
    } else {
        if (g_ui_selected_button != hit)
            racesnd_play_frontend_sfx(0x24, 0x7f);
        g_ui_sel_extra = -1;
        g_ui_selected_button = hit;
    }
    ui_draw_frame((&g_ui_rect));
    ui_draw_message_lines(g_ui_msg_count, UI_MSG_STRS, (&g_ui_rect));
    ui_draw_extra_buttons();
    ui_draw_buttons((&g_ui_rect), g_ui_selected_button);
    return 0;
}

/* mode 4: message box with a button row/column and a second group of "extra" buttons (checkbox
   style, state pointers in st) */
/* 0x482df0 */
void ui_show_buttons(int x, char **y, int cnt2, char **strs2, int **st, void *tips2, int cnt, char **strs,
        void *tips, int sel, int flag, void *p12)
{
    float ra[4], rb[4], rc[4];
    CC_F32 float wA, hA, wB, hB, wC, hC, midx, midy, bw, hw, h14;

    ui_clear_disabled_buttons();
    menu_clear_hint_text();
    g_ui_tip_text = 0;
    g_ui_msg_count = x;
    UI_MSG_STRS = y;
    g_ui_mode = 4;
    g_ui_sel_extra = -1;
    g_ui_active = 1;
    g_ui_extra_button_count = cnt2;
    g_ui_extra_texts = strs2;
    g_ui_extra_state = st;
    UI_TIP_EXTRA = tips2;
    UI_TIP_BTNS = tips;
    g_ui_button_count = cnt;
    g_ui_button_texts = strs;
    g_ui_selected_button = sel;
    if (sel < 0)
        g_ui_selected_button = 0;
    else if (g_ui_button_count - 1 < g_ui_selected_button)
        g_ui_selected_button = g_ui_button_count - 1;
    if (flag == 0) {
        ui_layout_box(g_ui_msg_count, UI_MSG_STRS, 1, 0, ra);
        ui_layout_list_box(g_ui_button_count, g_ui_button_texts, rb);
    } else {
        ui_layout_box(g_ui_msg_count, UI_MSG_STRS, 0, 0, ra);
        ui_layout_box(g_ui_button_count, g_ui_button_texts, 0, 0, rb);
    }
    ui_layout_box(g_ui_extra_button_count, g_ui_extra_texts, 0, 0, rc);
    wC = rc[3] - rc[1];
    hC = (float)(g_ui_extra_button_count * 0x12 + 0x14);
    wA = ra[3] - ra[1];
    hA = ra[2] - ra[0];
    wB = rb[3] - rb[1];
    hB = rb[2] - rb[0];
    midx = (float)(ra[1] + (double)wA * DAT_005960ab);
    midy = (float)(DAT_005960ab * hA + ra[0]);
    if (flag != 0) {
        h14 = hA + hB + hC + DAT_005960b3;
        hw = wA;
        if (wA < wB)
            hw = wB;
        if (hw < wC)
            hw = wC;
        g_ui_col_cx = (int)midx;
    } else {
        bw = (float)((double)wB + DAT_005960bb);
        g_ui_col_cx = (int)(midx - (double)bw * DAT_005960ab);
        hw = wA;
        if (wA < wB)
            hw = wB;
        if (hw < wC)
            hw = wC;
        h14 = hA + hC;
    }
    DAT_00726ea0 = (int)(midx - wC * DAT_005960c3 + DAT_005960c7);
    DAT_00726ea4 = (int)((float)(g_ui_msg_count * 0x1e) + (midy - h14 * DAT_005960c3 + DAT_005960cb));
    (&g_ui_rect)[0] = (float)(midy - h14 * DAT_005960c3);
    (&g_ui_rect)[1] = (float)(midx - hw * DAT_005960c3);
    (&g_ui_rect)[3] = (float)(hw * DAT_005960c3 + midx);
    (&g_ui_rect)[2] = (float)(DAT_005960c3 * h14 + midy);
    ui_layout_extra_buttons(g_ui_extra_button_count, g_ui_extra_texts, (&g_ui_rect));
    ui_layout_buttons(g_ui_button_count, g_ui_button_texts, flag, (&g_ui_rect));
    ui_set_mouse_to_button(g_ui_selected_button);
    UI_CLOSE_CB = 0;
    if (p12 != 0)
        UI_CLOSE_CB = p12;
}

#define LIST_ROW_CB(cb) ((int (*)(int, char *))(cb))   /* row text callback: (index, buffer) -> nonzero if filled */

/* clamps the selected row into [0, count-1] and scrolls the visible window to contain it */
/* 0x483130 */
void ui_clamp_list_selection(void)
{
    int v;

    if (g_list_sel < 0) {
        v = 0;
    } else {
        v = g_list_count - 1;
        if (g_list_sel <= g_list_count - 1)
            v = g_list_sel;
    }
    if (v < g_list_first) {
        g_list_last = v + g_list_visible - 1;
        g_list_first = v;
    } else if (g_list_last < v) {
        g_list_first = v - (g_list_visible - 1);
        g_list_last = v;
    }
    g_list_sel = v;
}

/* every 5 ticks the pulse phase advances by 8 (mod 0x200) */
/* 0x4831a0 */
void ui_pulse_tick(void)
{
    if (DAT_00726bc8 <= g_ticks) {
        g_list_phase = (g_list_phase + 8) % 0x200;
        DAT_00726bc8 = (g_ticks + 5) - (g_ticks - DAT_00726bc8) % 5;
    }
}

/* 0x483200 */
void ui_reset_list_alpha(void)
{
    g_list_phase = 0xff;
}

/* white with a triangle-wave alpha (phase 0..0x1ff -> 0..0xff) scaled by amp/255 */
/* 0x483210 */
int ui_pulse_color(int amp)
{
    int t;

    if (g_list_phase < 0x100)
        t = g_list_phase;
    else
        t = 0x1ff - g_list_phase;
    return ((t * amp) / 0xff) * 0x1000000 + 0xffffff;
}


/* mode 5 list / dropdown drawing.  The x87 sums of the original stay unrounded until the final
   truncation, so they are done in double here (the operands are floats, the sums are exact). */
/* 0x483270 */
void ui_list_draw(void)
{
    char buf[256];
    int x, y, w, h, now, sel0, row, i, k, yrow, ih, rx, rw, slot;
    unsigned int color;
    CC_F32 float t;
    float mxf;

    x = (int)g_e80;
    y = (int)g_e7c;
    w = (int)(g_e88 - g_e80);
    h = (int)(g_e84 - g_e7c);
    now = g_ticks;
    if (g_list_dragging == 0) {
        int inside = ui_point_in_rect(cl_mouse_x, cl_mouse_y, g_e8c, g_e90, DAT_00726e94, g_e98);
        color = g_ui_alpha * 0x1000000 + 0xffffff;
        if (inside != 0) {
            thrashed_draw_image_tinted(DAT_00726c68, (int)g_e90, (int)g_e8c, color);
            color = g_ui_alpha * 0x1000000 + 0xffffff;
            t = (float)((double)g_e90 + g_k_0cf);
            slot = g_list_visible != 0 ? DAT_00726c80 : DAT_00726c7c;
            thrashed_draw_image_tinted(slot, (int)t, (int)g_e8c, color);
        } else {
            thrashed_draw_image_tinted(DAT_00726c64, (int)g_e90, (int)g_e8c, color);
            thrashed_draw_image_tinted(DAT_00726c7c, (int)((double)g_e90 + g_k_0cf), (int)g_e8c, g_ui_alpha * 0x1000000 + 0xffffff);
        }
        return;
    }
    if (g_list_visible == 0)
        return;
    sel0 = g_list_sel;
    if (x < cl_mouse_x && cl_mouse_x < x + w) {
        row = mouse_get_row_at_y(y, 0xf);
        if (row < 0) {
            if (DAT_00726bcc + 0x20 < now) {
                DAT_00726bcc = now;
                g_list_sel = g_list_sel - 1;
            }
        } else if (row < g_list_visible) {
            g_list_sel = row + g_list_first;
        } else if (DAT_00726bcc + 0x20 < now) {
            DAT_00726bcc = now;
            g_list_sel = g_list_sel + 1;
        }
    }
    ui_clamp_list_selection();
    if (g_list_sel != sel0)
        racesnd_play_frontend_sfx(0x24, 0x7f);
    rx = (int)((double)g_e90 + g_k_0d3);
    rw = (int)((double)g_e98 - ((double)g_e90 + g_k_0d3));
    thrashed_fill_rect_gradient_wh(rx, y - 1, rw, h, 0xc0120b37, 0xc015113c, 0xc00f0532, 0xc0120b37);
    i = g_list_first;
    for (k = 0; i <= g_list_last && i < g_list_count; i++, k++) {
        yrow = y + 15 * k;
        buf[0] = 0;
        if (i == g_list_sel) {
            rx = (int)((double)g_e90 + g_k_0d3);
            rw = (int)((double)g_e98 - ((double)g_e90 + g_k_0d3));
            thrashed_fill_rect_gradient_wh(rx, yrow, rw, 0xf, 0x800851c5, 0x800851c5, 0x800851c5, 0x800851c5);
        }
        if (LIST_ROWCB != 0) {
            if (LIST_ROW_CB(LIST_ROWCB)(i, buf) == 0)
                continue;
        } else {
            strcpy(buf, g_list_rows[i]);
        }
        if (g_list_sel == i)
            color = 0xffffffff;
        else
            color = g_ui_alpha << 0x18 | 0x1a7c6b;
        fe_draw_text_aligned((unsigned char *)buf, (int)((double)g_e90 + g_k_0d3), yrow, 0, 3, color);
    }
    if (g_list_visible < g_list_count) {
        thrashed_fill_rect_gradient_wh((int)((double)g_e88 + g_k_0db), (int)((double)g_e7c + g_k_0d7), 0x10, 0x14,
                0xff0851c5, 0xff0851c5, 0xff0851c5, 0xff0851c5);
        ih = (h - 0x1e) / 2;
        thrashed_fill_rect_gradient_wh((int)((double)g_e88 + g_k_0db), (int)((double)g_e7c + g_k_0df), 0x10, ih,
                0xff0851c5, 0xff0851c5, 0xff0a1a5a, 0xff0a1a5a);
        thrashed_fill_rect_gradient_wh((int)((double)g_e88 + g_k_0db), (int)((double)g_e7c + g_k_0df + (double)ih), 0x10, ih,
                0xff0a1a5a, 0xff0a1a5a, 0xff0851c5, 0xff0851c5);
        thrashed_draw_image(DAT_00726c90, (int)((double)g_e88 + g_k_0db), (int)((double)g_e84 + g_k_0e3 + g_k_0e7));
        if (g_list_first != 0) {
            mxf = (float)cl_mouse_x;
            if (mxf < g_e88 && mxf > g_e80 && (float)cl_mouse_y < g_e7c)
                slot = DAT_00726c94;
            else
                slot = DAT_00726c88;
            thrashed_draw_image(slot, (int)((double)g_e88 + g_k_0db), (int)((double)g_e7c + g_k_0eb));
        }
        if (g_list_count - 1 > g_list_last) {
            mxf = (float)cl_mouse_x;
            if (mxf < g_e88 && mxf > g_e80 && (float)cl_mouse_y > g_e84)
                slot = DAT_00726c98;
            else
                slot = DAT_00726c8c;
            thrashed_draw_image(slot, (int)((double)g_e88 + g_k_0db), (int)((double)g_e84 + g_k_0e3));
        }
    }
    thrashed_draw_image_tinted(DAT_00726c64, (int)g_e90, (int)g_e8c, g_ui_alpha * 0x1000000 + 0xffffff);
    thrashed_draw_image(DAT_00726c7c, (int)((double)g_e90 + g_k_0cf), (int)g_e8c);
    thrashed_draw_image(DAT_00726c84, (int)((double)g_e90 + g_k_0cf + g_k_0ef), (int)((double)g_e8c + g_k_0ef));
}

/* mode 5: message box with an input field and a dropdown list (j rows k, visible rows m, selected l),
   row text callback n(index, buffer), per-frame callback o, close callback i */
/* 0x483a20 */
void ui_show_list_dialog(int a, char **b, int c, char **d, int e, unsigned char *f, unsigned int g, int h,
        void *i, int j, char **k, int l, int m, void *n, void *o)
{
    float ra[4], rb[4];
    CC_F32 float wA, hA, wB, hB, midx, midy, hh, ww, f1;
    CC_F32 float wtot;
    CC_F32 double D5 = DAT_005960fb;
    CC_F32 double t, bx, cx, dd, e88v;
    int w, k15, x, y3;

    UI_TIP_BTNS = 0;
    UI_TIP_EXTRA = 0;
    g_ui_tip_text = 0;
    ui_clear_disabled_buttons();
    menu_clear_hint_text();
    g_ui_msg_count = a;
    UI_MSG_STRS = b;
    g_ui_mode = 5;
    g_ui_active = 1;
    g_ui_button_count = c;
    g_ui_button_texts = d;
    g_ui_selected_button = e;
    g_list_count = j;
    g_list_rows = k;
    if (l < 0)
        l = 0;
    else if (j - 1 < l)
        l = j - 1;
    if (m < 0)
        m = 0;
    else if (m > 10)
        m = 10;
    if (m >= j)
        m = j;
    g_list_visible = m;
    g_list_dragging = 0;
    LIST_ROWCB = n;
    if (l < m || j < m) {
        g_list_first = 0;
        g_list_last = g_list_visible - 1;
    } else {
        w = j - m;
        if (l < w)
            w = l;
        g_list_first = w;
        g_list_last = w + g_list_visible;
    }
    if (g_ui_selected_button < 0)
        g_ui_selected_button = 0;
    if (g_ui_button_count - 1 < g_ui_selected_button)
        g_ui_selected_button = g_ui_button_count - 1;
    g_list_sel = l;
    ui_layout_box(g_ui_msg_count, UI_MSG_STRS, 1, 1, ra);
    ui_layout_list_box(g_ui_button_count, g_ui_button_texts, rb);
    wA = ra[3] - ra[1];
    hA = ra[2] - ra[0];
    wB = rb[3] - rb[1];
    hB = rb[2] - rb[0];
    midx = (float)(ra[1] + (double)wA * D5);
    midy = (float)(D5 * hA + ra[0]);
    g_ui_col_cx = (int)(rb[1] + DAT_0059610b);
    hh = hA;
    ww = wA;
    if (wA < wB)
        ww = wB;
    (&g_ui_rect)[0] = (float)(midy - hh * DAT_0059610f);
    (&g_ui_rect)[1] = (float)(midx - ww * DAT_0059610f);
    (&g_ui_rect)[3] = (float)(ww * DAT_0059610f + midx);
    (&g_ui_rect)[2] = (float)(DAT_0059610f * hh + midy);
    memset((&g_ui_input_buffer), 0, 0x100);
    g_ui_input_init = f;
    g_ui_input_filter = h;
    if (g < 0x100 && g != 0)
        g_ui_input_max = g;
    else
        g_ui_input_max = 0xff;
    g_ui_input_len = 0;
    if (ui_string_allowed_for_filter(g_ui_input_init, g_ui_input_filter) != 0) {
        strncpy((&g_ui_input_buffer), (char *)g_ui_input_init, g_ui_input_max);
        g_ui_input_len = strlen((&g_ui_input_buffer));
    }
    fe_text_select_font(0);
    w = fe_text_width((char *)&DAT_005960f3, 0);
    f1 = (float)(short)w * (float)(int)g_ui_input_max;
    w = fe_text_width((char *)&DAT_005960f5, 0);
    wtot = (float)(short)w + f1 + DAT_00596113;
    if (*(int *)&wtot > 0x43700000)
        wtot = 240.0f;
    g_ui_extra_button_rects = (int)wtot;
    wtot = wtot + DAT_00596117;
    if (ww < wtot) {
        if (!(640.0f > wtot))
            wtot = 640.0f + DAT_0059611b;
        if (!(480.0f > wtot))
            wtot = 480.0f + DAT_0059611b;
        (&g_ui_rect)[1] = (float)(midx - wtot * D5);
        (&g_ui_rect)[3] = (float)(D5 * wtot + midx);
    }
    /* list geometry (x87 sums are kept unrounded between the stores) */
    t = (double)(&g_ui_rect)[2] + DAT_0059611f;
    t = t + DAT_00596123;
    g_e7c = (float)t;
    DAT_00726e94 = (float)t;
    g_e8c = (float)(t + DAT_0059612b);
    bx = ((double)(&g_ui_rect)[3] - (double)(&g_ui_rect)[1]) * DAT_0059610f;
    cx = bx + (&g_ui_rect)[1];
    dd = cx - (double)(g_ui_extra_button_rects / 2);
    g_e80 = (float)dd;
    k15 = 15 * g_list_visible;
    e88v = (double)g_ui_extra_button_rects + (double)g_e80 + DAT_00596127;
    g_e88 = (float)e88v;
    g_e98 = g_e88;
    UI_CLOSE_CB = 0;
    g_e84 = (float)((double)k15 + (double)g_e7c);
    g_e90 = (float)((double)g_e88 + DAT_0059612f + DAT_00596133);
    if (i != 0)
        UI_CLOSE_CB = i;
    LIST_FRAME_CB = 0;
    if (o != 0)
        LIST_FRAME_CB = o;
    ui_layout_buttons(g_ui_button_count, g_ui_button_texts, 1, (&g_ui_rect));
    for (x = 0; x < 3; x++)
        (&g_ui_button_rects)[x * 4] = (&g_ui_button_rects)[x * 4] + 0x2a;
    y3 = (int)((&g_ui_rect)[3] + DAT_00596137);
    {
        short oy = (&g_ui_button_rects)[12];
        (&g_ui_button_rects)[13] = (short)y3;
        (&g_ui_button_rects)[12] = oy + 0x14;
    }
    ui_set_mouse_to_button(g_ui_selected_button);
    (void)hB;
}


/* puts the mouse on the selected row of the open dropdown list */
static void ui_list_mouse_to_row(void)
{
    int rows = 15 * (g_list_sel - g_list_first);
    int mx = (int)(g_e88 + DAT_0059613f);
    int my = (int)((float)rows + g_e7c + DAT_0059613b);

    mouse_set_position(0, mx, my);
}

/* copies the (new) selected row's text into the edit buffer (through the row callback when
   there is one); returns 0 when the callback refuses */
static int ui_list_pick_row(void)
{
    if (LIST_ROWCB == 0) {
        strcpy((&g_ui_input_buffer), g_list_rows[g_list_sel]);
    } else {
        if (LIST_ROW_CB(LIST_ROWCB)(g_list_sel, (&g_ui_input_buffer)) == 0)
            return 0;
    }
    g_ui_input_len = strlen((&g_ui_input_buffer));
    return 1;
}

/* mode 5 keys: edit buffer, dropdown list navigation (arrows move the row, Enter picks), Esc closes
   the dropdown first, left/right move over the buttons */
/* 0x483f80 */
int ui_list_key_handler(unsigned short key)
{
    int r = 0, hit;
    char c;
    unsigned int len;

    if (key < 0x4800) {
        if (key < 0xd) {
            if (key == 8) {
                g_list_dragging = 0;
                if (g_ui_input_len < 1) {
                    g_list_dragging = 0;
                    return 0;
                }
                len = g_ui_input_len;
                g_ui_input_len = g_ui_input_len - 1;
                (&g_ui_input_buffer)[len - 1] = 0;
                return 0;
            }
        } else {
            if (key < 0xe) {
                if (g_list_visible == 0 || g_list_dragging == 0) {
                    if (g_list_visible != 0
                            && (hit = ui_point_in_rect(cl_mouse_x, cl_mouse_y, g_e8c, g_e90, DAT_00726e94, g_e98),
                                hit != 0)) {
                        g_list_dragging = 1;
                        return 0;
                    }
                    if (g_ui_selected_button != -1 && ui_button_enabled(g_ui_selected_button) == 0)
                        return 0;
                    r = 1;
                    return r;
                }
                g_list_dragging = 0;
                hit = ui_point_in_rect(cl_mouse_x, cl_mouse_y, g_e7c, g_e80, g_e84, g_e88);
                if (hit == 0)
                    return 0;
                ui_list_pick_row();
                return 0;
            }
            if (key == 0x1b) {
                if (g_list_dragging != 0) {
                    g_list_dragging = 0;
                    return 0;
                }
                return 3;
            }
        }
    } else {
        if (key < 0x4801) {
            if (g_list_visible == 0)
                return 0;
            g_list_sel = g_list_sel - 1;
            ui_clamp_list_selection();
            if (g_list_count == 0)
                return 0;
            if (!ui_list_pick_row())
                return 0;
            if (g_list_dragging == 0)
                return 0;
            ui_list_mouse_to_row();
            return 0;
        }
        if (key < 0x4d00) {
            if (key == 0x4b00) {
                if (g_list_dragging != 0)
                    return 0;
                do {
                    g_ui_selected_button = g_ui_selected_button - 1;
                    if (g_ui_selected_button < 0)
                        g_ui_selected_button = g_ui_button_count - 1;
                    hit = ui_button_enabled(g_ui_selected_button);
                } while (hit == 0);
                ui_set_mouse_to_button(g_ui_selected_button);
                return 0;
            }
        } else {
            if (key < 0x4d01) {
                if (g_list_dragging != 0)
                    return 0;
                do {
                    g_ui_selected_button = g_ui_selected_button + 1;
                    if (g_ui_button_count - 1 < g_ui_selected_button)
                        g_ui_selected_button = 0;
                    hit = ui_button_enabled(g_ui_selected_button);
                } while (hit == 0);
                ui_set_mouse_to_button(g_ui_selected_button);
                return 0;
            }
            if (key > 0x4fff) {
                if (key < 0x5001) {
                    if (g_list_visible == 0)
                        return 0;
                    g_list_sel = g_list_sel + 1;
                    ui_clamp_list_selection();
                    if (g_list_count == 0)
                        return 0;
                    if (!ui_list_pick_row())
                        return 0;
                    if (g_list_dragging == 0)
                        return 0;
                    ui_list_mouse_to_row();
                    return 0;
                }
                if (key == 0x5300) {
                    g_list_dragging = 0;
                    memset((&g_ui_input_buffer), 0, 0x100);
                    g_ui_input_len = 0;
                    return 0;
                }
            }
        }
    }
    if (g_ui_input_len < g_ui_input_max && (c = ui_char_allowed_for_filter(key & 0xff, g_ui_input_filter), c != 0)) {
        (&g_ui_input_buffer)[g_ui_input_len] = (char)key;
        g_list_dragging = 0;
        len = g_ui_input_len;
        g_ui_input_len = g_ui_input_len + 1;
        (&g_ui_input_buffer)[len + 1] = 0;
        return 0;
    }
    return 0;
}

/* mode 5 per frame: optional per-frame callback (0x726c1c), hover, frame, list, texts, input, buttons.
   Callback registers: the original passes nothing meaningful (callee ignores them). */
/* 0x4844e0 */
int ui_list_update(void)
{
    int hit;

    g_ui_sel_extra = -1;
    if (LIST_FRAME_CB != 0)
        ((void (*)(void))LIST_FRAME_CB)();
    if (g_list_dragging == 0 && (hit = ui_hit_test_buttons(), hit > -1) && hit < g_ui_button_count) {
        if (g_ui_selected_button != hit)
            racesnd_play_frontend_sfx(0x24, 0x7f);
        g_ui_selected_button = hit;
    } else {
        g_ui_selected_button = -1;
    }
    ui_draw_frame((&g_ui_rect));
    ui_list_draw();
    (&g_ui_rect)[1] = (&g_ui_rect)[1] + DAT_00596143;
    (&g_ui_rect)[2] = (&g_ui_rect)[2] + DAT_00596147;
    ui_draw_message_lines(g_ui_msg_count, UI_MSG_STRS, (&g_ui_rect));
    ui_draw_input_field((&g_ui_rect));
    (&g_ui_rect)[2] = (&g_ui_rect)[2] + DAT_0059614b;
    (&g_ui_rect)[1] = (&g_ui_rect)[1] + DAT_0059614f;
    if (g_list_dragging == 0)
        ui_draw_buttons((&g_ui_rect), g_ui_selected_button);
    return 0;
}

/* 0x484600 */
char *ui_get_input_buffer2(void)
{
    return (&g_ui_input_buffer);
}


/* hint box for the button under a resting mouse (fades in 10/tick, out 15/tick) */
/* 0x484610 */
void ui_draw_tooltip(void)
{
    int w, h, hit;

    if (UI_TIP_BTNS != 0 || UI_TIP_EXTRA != 0) {
        hit = ui_hit_test_buttons();
        if (hit == -1) {
            hit = ui_hit_test_extra_buttons();
            if (hit == -1)
                g_tip_kind = -1;
            else
                g_tip_kind = 1;
        } else {
            g_tip_kind = 0;
        }
        if (hit == -1 || hit != g_tip_hover || g_tip_kind == -1)
            g_tip_hover = -1;
        (*(int *)&g_text_alpha) = 0x3f666666;
        if (g_tip_hover == -1) {
            if (g_tip_lastx == cl_mouse_x && g_tip_lasty == cl_mouse_y) {
                if (g_tip_delay < g_ticks && hit != -1) {
                    g_tip_hover = hit;
                    g_tip_alpha = 0;
                    if (g_tip_kind == 0) {
                        g_ui_tip_text = 0;
                        if (UI_TIP_BTNS != 0)
                            g_ui_tip_text = ((unsigned char **)UI_TIP_BTNS)[hit];
                    } else if (g_tip_kind == 1) {
                        g_ui_tip_text = 0;
                        if (UI_TIP_EXTRA != 0)
                            g_ui_tip_text = ((unsigned char **)UI_TIP_EXTRA)[hit];
                    }
                    fe_text_wrap_measure(g_ui_tip_text, 0, 0x14a, &w, &h, 0);
                    g_tip_w = w + 0xe;
                    g_tip_h = h + 3;
                    g_tip_x = cl_mouse_x;
                    if (0x276 < cl_mouse_x + g_tip_w)
                        g_tip_x = 0x276 - g_tip_w;
                    g_tip_y = cl_mouse_y + 0x16;
                    if (0x1cc < g_tip_y + g_tip_h)
                        g_tip_y = (cl_mouse_y - g_tip_h) - 8;
                }
            } else {
                g_tip_lastx = cl_mouse_x;
                g_tip_lasty = cl_mouse_y;
                g_tip_delay = g_ticks + 100;
            }
        }
        if (g_ui_tip_text != 0) {
            if (g_tip_hover == -1) {
                if (0 < g_tip_alpha)
                    g_tip_alpha = g_tip_alpha - 0xf;
                if (g_tip_alpha < 1)
                    g_ui_tip_text = 0;
            } else {
                if (g_tip_alpha < 0xff)
                    g_tip_alpha = g_tip_alpha + 10;
                if (0xff < g_tip_alpha)
                    g_tip_alpha = 0xff;
            }
        }
        if (g_ui_tip_text != 0) {
            thrashed_fill_rect_hgradient(g_tip_x, g_tip_y, g_tip_x + g_tip_w, g_tip_y + g_tip_h,
                    g_tip_alpha * 0x1000000 + 0xacffff, (unsigned int)(0x9dc2fb + g_tip_alpha * 0x1000000));
            thrashed_draw_rect_outline(g_tip_x, g_tip_y, g_tip_w, g_tip_h, g_tip_alpha << 0x18);
            if (g_fe_alt_render_mode == 0)
                fe_text_wrap_draw_lines(g_ui_tip_text, 0, g_tip_alpha << 0x18 | 8, g_tip_x + 7, g_tip_y - 1, 0x14a, 0, 0, 0, 0);
            else
                fe_draw_text_aligned(g_ui_tip_text, g_tip_x, g_tip_y, 0, 0, 0xff488cfd);
        }
        (*(int *)&g_text_alpha) = 0x3f800000;
    }
}

#define CLOSE_CB(cb) ((int (*)(int, unsigned char *))(cb))

/* loads the dialog textures into the slots used by the drawing code */
/* 0x484930 */
void ui_load_textures(void)
{
    DAT_00726c60 = (short)thrashed_find_or_load_image((char *)&DAT_00596153);
    DAT_00726c64 = (short)thrashed_find_or_load_image((char *)&DAT_00596158);
    DAT_00726c68 = (short)thrashed_find_or_load_image((char *)&DAT_0059615d);
    DAT_00726c6c = (short)thrashed_find_or_load_image((char *)&DAT_00596162);
    DAT_00726c70 = (short)thrashed_find_or_load_image((char *)&DAT_00596167);
    DAT_00726c74 = (short)thrashed_find_or_load_image((char *)&DAT_0059616c);
    DAT_005b7608 = (short)thrashed_find_or_load_image((char *)&DAT_00596171);
    DAT_005b760c = (short)thrashed_find_or_load_image((char *)&DAT_00596176);
    DAT_00726c7c = (short)thrashed_find_or_load_image((char *)&DAT_0059617b);
    DAT_00726c84 = (short)thrashed_find_or_load_image((char *)&DAT_00596180);
    DAT_00726c80 = (short)thrashed_find_or_load_image((char *)&DAT_00596185);
    DAT_00726c88 = (short)thrashed_find_or_load_image((char *)&DAT_0059618a);
    DAT_00726c8c = (short)thrashed_find_or_load_image((char *)&DAT_0059618f);
    DAT_00726c90 = (short)thrashed_find_or_load_image((char *)&DAT_00596194);
    DAT_00726c94 = (short)thrashed_find_or_load_image((char *)&DAT_00596199);
    DAT_00726c98 = (short)thrashed_find_or_load_image((char *)&DAT_0059619e);
    if ((g_render_flags & 1) == 0)
        DAT_00726c78 = (short)thrashed_find_or_load_image((char *)&DAT_005961a3);
    ui_reset_list_alpha();
}

/* key dispatcher over the mode; a nonzero result closes the dialog through the close callback
   (called with the result and the address of a "really close" flag).  Mode 6/7 callbacks get the
   key sign-extended (movsx) in EAX. */
/* 0x484a70 */
int ui_handle_key(unsigned short key)
{
    int result = 0, ev = 0;
    unsigned char close = 1;

    if (g_fe_alt_render_mode != 0 || (int)g_ui_alpha >= 0xff) {
        switch (g_ui_mode) {
        case 1:
            ev = ui_menu_key_handler(key);
            break;
        case 2:
            ev = ui_message_key_handler(key);
            break;
        case 3:
            ev = ui_input_key_handler(key);
            break;
        case 4:
            ev = ui_buttons_key_handler(key);
            break;
        case 5:
            ev = ui_list_key_handler(key);
            break;
        case 6:
            ((void (*)(int))UI_CB6_KEY)((short)key);
            return 2;
        case 7:
            ev = ((int (*)(int))UI_CB7_KEY)((short)key);
        }
        if (ev != 0) {
            racesnd_play_frontend_sfx(0x25, 0x7f);
            if (UI_CLOSE_CB != 0)
                result = CLOSE_CB(UI_CLOSE_CB)(ev, &close);
            if (close != 0)
                ui_close();
        }
        if (result == 2)
            result = 0;
    }
    return result;
}

/* 0x484b70 */
void ui_set_opaque(void)
{
    g_ui_alpha = 0xff;
}

/* 0x484b80 */
void ui_close(void)
{
    g_ui_tip_text = 0;
    UI_CLOSE_CB = 0;
    g_ui_active = 0;
    g_ui_mode = 0;
    ui_set_opaque();
}

/* mode 5 with the scrollbar dragged: 3 = mouse above the list (scroll up), 4 = below (scroll down) */
/* 0x484bd0 */
int ui_list_scroll_hit(void)
{
    int r = 0;

    switch (g_ui_mode) {
    case 1: case 2: case 3: case 4: case 6: case 7:
        r = 0;
        break;
    case 5:
        if (g_list_dragging != 0 && g_e80 < (float)cl_mouse_x) {
            if (g_e88 <= (float)cl_mouse_x)
                return 0;
            if ((float)cl_mouse_y < g_e7c && g_list_first != 0)
                r = 3;
            if (g_e84 < (float)cl_mouse_y) {
                if (g_list_count - 1 <= g_list_last)
                    return r;
                r = 4;
            }
        }
        break;
    default:
        return 0;
    }
    return r;
}

/* per-frame dispatcher: fades the alpha in, runs the mode's update, closes on a result */
/* 0x484cb0 */
int ui_update(void)
{
    int r = 0, result = 0;
    unsigned char close = 1;

    (*(int *)&g_draw_f_a) = 0;
    (*(int *)&g_draw_f_b) = 0x3f7fff00;
    if ((int)g_ui_alpha < 0xff) {
        g_ui_alpha = g_ui_alpha + 0x14;
        if ((int)g_ui_alpha > 0xff)
            g_ui_alpha = 0xff;
    }
    switch (g_ui_mode) {
    case 1:
        r = ui_menu_update();
        break;
    case 2:
        r = ui_message_update();
        break;
    case 3:
        r = ui_input_update();
        break;
    case 4:
        r = ui_buttons_update();
        break;
    case 5:
        r = ui_list_update();
        break;
    case 6:
        ((void (*)(void))UI_CB6_DRAW)();
        return 0;
    case 7:
        ((void (*)(void))UI_CB7_DRAW)();
        return ((int (*)(void))UI_CB7_RESULT)();
    }
    if (r != 0) {
        if (UI_CLOSE_CB != 0)
            result = CLOSE_CB(UI_CLOSE_CB)(r, &close);
        if (close != 0)
            ui_close();
    }
    if (result == 2)
        result = 0;
    (*(int *)&g_draw_f_a) = 0;
    (*(int *)&g_draw_f_b) = 0x3f7fff00;
    ui_draw_tooltip();
    (*(int *)&g_draw_f_a) = 0x3f7fff00;
    (*(int *)&g_draw_f_b) = 0x37800080;
    return result;
}

#define STATE_EXTRA_N  8
static unsigned int *const state_extra_addr[STATE_EXTRA_N] =
    { (unsigned int *)&g_stat_a, (unsigned int *)&DAT_007c4b58, (unsigned int *)&DAT_007c4b5c, (unsigned int *)&g_confirm_a, (unsigned int *)&g_stat_b, (unsigned int *)&DAT_007c4bac, (unsigned int *)&DAT_007c4bb0, (unsigned int *)&g_confirm_b };

/* snapshot of the game state block that the save/load code restores afterwards */
typedef struct UiStateSnap {
    unsigned int block[0x3c7];
    unsigned int extra[STATE_EXTRA_N];
} UiStateSnap;

static void state_snap_save(UiStateSnap *s)
{
    int i;

    memcpy(s->block, (((unsigned int *)&g_lang)), sizeof(s->block));
    for (i = 0; i < STATE_EXTRA_N; i++)
        s->extra[i] = *state_extra_addr[i];
}

static void state_snap_restore(const UiStateSnap *s)
{
    int i;

    memcpy((((unsigned int *)&g_lang)), s->block, sizeof(s->block));
    for (i = 0; i < STATE_EXTRA_N; i++)
        *state_extra_addr[i] = s->extra[i];
}


/* fills the four info lines of the save/replay preview from a replay file (default %sreplay.rp4) */
/* 0x484e10 */
void ui_format_replay_info(char *path)
{
    char *dir, *p;
    int *cfg;
    int track, mode_text, car;

    if (*path == 0) {
        dir = main_get_dir_string(1);
        sprintf(path, "%sreplay.rp4", dir);
    }
    if (file_exists(path) != 0 && (cfg = (int *)file_load_alloc_nohook(path, 0x10), cfg != 0)) {
        track = cfg[0x438];
        mode_text = -1;
        switch (cfg[0x3fc]) {
        case 0: mode_text = 0x30c; break;
        case 1: mode_text = 0x30d; break;
        case 2: mode_text = 0x30e; break;
        case 3: mode_text = 0x30f; break;
        case 4: mode_text = 0x1e1;
        }
        if (track < 0x13 && -1 < track && 0 < mode_text
                && gamedata_config_indices_from_ids(cfg) != 0 && gamedata_config_validate_racer_ids(cfg) != 0) {
            car = cfg[cfg[0x448] * 0x1c + 0x45d];
            p = text_get(track + 0x12d);
            sprintf((&g_info_line0), "%s", p);
            p = text_get(0x20d);
            sprintf((&g_info_line1), "%d %s", cfg[0x43a], p);
            p = text_get(mode_text);
            sprintf((&g_info_line2), "%s", p);
            p = cardb_get_display_name(car);
            sprintf((&g_info_line3), "%s", p);
        }
        mem_free(cfg);
    }
}

/* the same for a ghost/state file ("%s, %s" lines, mode text 0x30e) */
/* 0x484fb0 */
void ui_format_save_info_a(char *path)
{
    int *cfg;
    int track, car, a;
    char *p1, *p2;

    if (file_exists(path) != 0) {
        cfg = (int *)file_load_alloc_nohook(path, 0x10);
        if (cfg != 0) {
            track = *(int *)((char *)&g_ko_tab_b + *(short *)((char *)cfg + 0xff4) * 0x1c + cfg[0x426] * 0xc4);
            if (track < 0x13 && -1 < track) {
                if (gamedata_config_indices_from_ids(cfg) != 0 && gamedata_config_validate_racer_ids(cfg) != 0) {
                    a = *(int *)((char *)&DAT_005b7630 + cfg[0x426] * 4);
                    car = cfg[cfg[0x448] * 0x1c + 0x45d];
                    p1 = text_get(0x30e);
                    p2 = text_get(a);
                    sprintf((&g_info_line0), "%s, %s", p2, p1);
                    p1 = text_get(track + 0x12d);
                    sprintf((&g_info_line1), "%s", p1);
                    p1 = cardb_get_display_name(car);
                    sprintf((&g_info_line2), "%s", p1);
                }
            }
            mem_free(cfg);
        }
    }
}

/* like ui_format_save_info_a with mode text 0x30d and a fourth "%s %d" line */
/* 0x485100 */
void ui_format_save_info_b(char *path)
{
    int *cfg;
    int track, car, a, v;
    char *p1, *p2;

    if (file_exists(path) != 0) {
        cfg = (int *)file_load_alloc_nohook(path, 0x10);
        if (cfg != 0) {
            track = *(int *)((char *)&g_ko_tab_a + *(short *)((char *)cfg + 0x1036) * 0x1c + cfg[0x426] * 0xa8);
            if (track < 0x13 && -1 < track) {
                if (gamedata_config_indices_from_ids(cfg) != 0 && gamedata_config_validate_racer_ids(cfg) != 0) {
                    a = *(int *)((char *)&DAT_005b7630 + cfg[0x426] * 4);
                    car = cfg[cfg[0x448] * 0x1c + 0x45d];
                    p1 = text_get(0x30d);
                    p2 = text_get(a);
                    sprintf((&g_info_line0), "%s, %s", p2, p1);
                    p1 = text_get(track + 0x12d);
                    sprintf((&g_info_line1), "%s", p1);
                    p1 = cardb_get_display_name(car);
                    sprintf((&g_info_line2), "%s", p1);
                    v = *(short *)((char *)cfg + 0x1078);
                    p1 = text_get(0x324);
                    sprintf((&g_info_line3), "%s %d", p1, v);
                }
            }
            mem_free(cfg);
        }
    }
}

/* the same for the file kind whose buffer goes through ghost_return_arg (identity) */
/* 0x485270 */
void ui_format_save_info_c(char *path)
{
    void *p;
    int *cfg;
    int track, car;
    char *s;

    if (file_exists(path) != 0) {
        p = file_load_alloc_nohook(path, 0x10);
        cfg = (int *)(ghost_return_arg(p));
        if (p != 0) {
            track = cfg[0x438];
            if (track < 0x13 && -1 < track) {
                if (gamedata_config_indices_from_ids(cfg) != 0 && gamedata_config_validate_racer_ids(cfg) != 0) {
                    car = cfg[cfg[0x448] * 0x1c + 0x45d];
                    s = text_get(track + 0x12d);
                    sprintf((&g_info_line0), "%s", s);
                    s = text_get(0x20d);
                    sprintf((&g_info_line1), "%d %s", cfg[0x43a], s);
                    s = cardb_get_display_name(car);
                    sprintf((&g_info_line2), "%s", s);
                }
            }
            mem_free(p);
        }
    }
}

/* 0x485390 */
unsigned int ui_kot_file_exists(char *name)
{
    char buf[256];
    char *dir;
    int r;

    dir = main_get_dir_string(1);
    sprintf(buf, "%sSaves\\%s.kot", dir, name);
    r = file_exists(buf);
    return r != 0;
}

/* writes the 0x18a4-byte config block (0x7c3c04) to Saves\<name>.kot; returns 1 on success */
/* 0x4853e0 */
int ui_save_kot_file(char *name)
{
    char buf[256];
    int ok = 0;
    char *dir;
    int *blk;

    dir = main_get_dir_string(1);
    sprintf(buf, "%sSaves\\%s.kot", dir, name);
    blk = (int *)mem_alloc((char *)&DAT_0059620e, 0x18a4, 0x10);
    if (blk != 0) {
        bcopy(&g_backup_hdr, blk, 0x18a4);
        if (gamedata_config_ids_from_indices(blk) != 0) {
            file_save_buffer(buf, blk, 0x18a4);
            ok = 1;
        }
        mem_free(blk);
    }
    return ok;
}

/* loads a .kot file into the config block (0x7c3c04), keeping the state block around it */
/* 0x485480 */
int ui_load_kot_file_checked(char *path)
{
    UiStateSnap snap;
    int *buf;
    int r;

    state_snap_save(&snap);
    r = file_exists(path);
    if (r != 0) {
        buf = (int *)file_load_alloc_nohook(path, 0x10);
        if (buf == 0)
            return 0;
        r = gamedata_config_indices_from_ids(buf);
        if (r == 0)
            return 0;
        bcopy(buf, &g_backup_hdr, 0x18a4);
        state_snap_restore(&snap);
        mem_free(buf);
        return 1;
    }
    return 0;
}

/* saves the state through game_save_config_file + ghost_load_file(path); on success restores the
   state block and refreshes the track id (0x7c3c14, 0x7c4b28) */
/* 0x485550 */
int ui_save_state_file(char *path)
{
    UiStateSnap snap;
    int r, id;

    state_snap_save(&snap);
    game_save_config_file();
    r = ghost_load_file(path);
    if (r != 0) {
        state_snap_restore(&snap);
        id = raceres_get_string_by_id(g_track);
        DAT_007c3c14 = (short)id;
        g_best_lap = DAT_007c3c14;
        return 1;
    }
    return 0;
}

/* 0x4855f0 */
int ui_save_ext_a_exists(char *name)
{
    char buf[256];
    char *dir;
    int r;

    dir = main_get_dir_string(1);
    sprintf(buf, "%sSaves\\%s.%s", dir, name, (char *)&DAT_0059620f);
    r = file_exists(buf);
    return r != 0;
}

/* copies %sghost.gst to Saves\<name>.gst */
/* 0x485640 */
int ui_save_ghost_copy(char *name)
{
    char src[256], dst[256];
    char *dir;
    short *data;
    unsigned int size;
    int r;

    dir = main_get_dir_string(1);
    sprintf(src, "%sghost.gst", dir);
    dir = main_get_dir_string(1);
    sprintf(dst, "%sSaves\\%s.%s", dir, name, (char *)&DAT_0059622d);
    r = file_exists(src);
    if (r != 0) {
        data = file_load_alloc(src, 0x10);
        if (data == 0)
            return 0;
        size = heap_get_block_size(data);
        file_save_buffer(dst, data, size);
        mem_free(data);
        return 1;
    }
    return 0;
}

/* loads a save file into the config block (0x7c3c04) after validating it */
/* 0x4856f0 */
int ui_load_save_file(char *path)
{
    UiStateSnap snap;
    int *buf;
    int r, res = 0;

    state_snap_save(&snap);
    r = file_exists(path);
    if (r != 0) {
        buf = (int *)file_load_alloc_nohook(path, 0x10);
        if (buf != 0) {
            r = gamedata_config_indices_from_ids(buf);
            if (r != 0) {
                bcopy(buf, &g_backup_hdr, 0x18a4);
                state_snap_restore(&snap);
                res = 1;
            }
            mem_free(buf);
        }
    }
    return res;
}

/* 0x4857c0 */
int ui_save_trn_file(char *name)
{
    char buf[256];
    int ok = 0;
    char *dir;
    int *blk;

    dir = main_get_dir_string(1);
    sprintf(buf, "%sSaves\\%s.trn", dir, name);
    blk = (int *)mem_alloc((char *)&DAT_0059624e, 0x18a4, 0x10);
    if (blk != 0) {
        bcopy(&g_backup_hdr, blk, 0x18a4);
        if (gamedata_config_ids_from_indices(blk) != 0) {
            file_save_buffer(buf, blk, 0x18a4);
            ok = 1;
        }
        mem_free(blk);
    }
    return ok;
}

/* 0x485860 */
int ui_save_ext_b_exists(char *name)
{
    char buf[256];
    char *dir;
    int r;

    dir = main_get_dir_string(1);
    sprintf(buf, "%sSaves\\%s.%s", dir, name, (char *)&DAT_0059624f);
    r = file_exists(buf);
    return r != 0;
}

/* copies %sreplay.rp4 to Saves\<name>.rp4, then the .vcr as well */
/* 0x4858b0 */
int ui_save_replay_copy(char *name)
{
    char src[256], dst[256];
    char *dir;
    short *data;
    unsigned int size;
    int r;

    dir = main_get_dir_string(1);
    sprintf(src, "%sreplay.rp4", dir);
    dir = main_get_dir_string(1);
    sprintf(dst, "%sSaves\\%s.%s", dir, name, (char *)&DAT_0059626e);
    r = file_exists(src);
    if (r != 0) {
        data = file_load_alloc(src, 0x10);
        if (data == 0)
            return 0;
        size = heap_get_block_size(data);
        file_save_buffer(dst, data, size);
        mem_free(data);
        ui_copy_replay_vcr_to_save(name);
        return 1;
    }
    return 0;
}

/* copies %sreplay.vcr to Saves\<name>.vcr */
/* 0x485970 */
int ui_copy_replay_vcr_to_save(char *name)
{
    char src[256], dst[256];
    char *dir;
    short *data;
    unsigned int size;
    int r;

    dir = main_get_dir_string(1);
    sprintf(src, "%sreplay.vcr", dir);
    dir = main_get_dir_string(1);
    sprintf(dst, "%sSaves\\%s.%s", dir, name, (char *)&DAT_0059628d);
    r = file_exists(src);
    if (r != 0) {
        data = file_load_alloc(src, 0x10);
        if (data == 0)
            return 0;
        size = heap_get_block_size(data);
        file_save_buffer(dst, data, size);
        mem_free(data);
        return 1;
    }
    return 0;
}

/* 0x485a20 */
unsigned int ui_save_file_exists(char *name)
{
    char buf[256];
    char *dir;
    int r;

    dir = main_get_dir_string(1);
    sprintf(buf, "%sSaves\\%s.%s", dir, name, (char *)&DAT_0059629f);
    r = file_exists(buf);
    return r != 0;
}

/* 0x485a70 */
void ui_select_save_type3(void)
{
    ui_scan_save_dir((char *)&DAT_005962b1);
    g_ui_save_type = 3;
    ui_update_save_preview();
}

/* 0x485aa0 */
void ui_select_save_type2(void)
{
    ui_scan_save_dir((char *)&DAT_005962b5);
    g_ui_save_type = 2;
    ui_update_save_preview();
}

/* 0x485ad0 */
void ui_select_save_type0(void)
{
    ui_scan_save_dir((char *)&DAT_005962b9);
    g_ui_save_type = 0;
    ui_update_save_preview();
}

/* 0x485af0 */
void ui_select_save_type1(void)
{
    ui_scan_save_dir((char *)&DAT_005962bd);
    g_ui_save_type = 1;
    ui_update_save_preview();
}

/* two-line message box (texts 0x24c and 0x3ea), 0x400 ticks */
/* 0x485b20 */
void ui_show_message_two_lines(void)
{
    DAT_00726eb0 = text_get(0x24c);
    DAT_00726eb4 = text_get(0x3ea);
    ui_show_message(2, (char **)&DAT_00726eb0, 0x400, 1, 0);
}


#define NAMEFN(p)      ((int (*)(char *))(p))

/* "Load now" button of the save/load screen: loads the selected entry according to the
   selected file type; returns 2 (stay), 6 / 7 (leave to the game / start replay playback) */
/* 0x485b80 */
int ui_loadnow_handler(void *widget)
{
    char name[256], path[256];
    int res = 2, row, r;
    char *t;

    (void)widget;
    row = grid_get_selected_row(SAVE_LIST);
    if (row < 0)
        return 2;
    r = grid_get_cell_text(SAVE_LIST, row, 0, name);
    if (r != 1)
        return 2;
    t = main_get_dir_string(1);
    sprintf(path, "%sSaves\\%s.", t, name);
    switch (g_ui_save_type) {
    case 0:
        t = text_get(0x376);
        if (strcmp(name, t) == 0) {
            path[0] = 0;
            r = replay_load_file(0);
        } else {
            strcat(path, (char *)&DAT_005962cd);
            r = replay_load_file(path);
        }
        if (r == 0) {
            ui_show_message_two_lines();
        } else {
            replay_begin_playback();
            g_ovlpanel = 0;
            res = 7;
        }
        break;
    case 1:
        if (path[0] != 0)
            strcat(path, (char *)&DAT_005962d9);
        r = ui_save_state_file(path);
        if (r == 0)
            ui_show_message_two_lines();
        else
            res = 6;
        break;
    case 2:
        if (path[0] != 0)
            strcat(path, (char *)&DAT_005962d5);
        r = ui_load_kot_file_checked(path);
        if (r == 0)
            ui_show_message_two_lines();
        else
            res = 6;
        break;
    case 3:
        if (path[0] != 0)
            strcat(path, (char *)&DAT_005962d1);
        r = ui_load_save_file(path);
        if (r == 0)
            ui_show_message_two_lines();
        else
            res = 6;
    }
    return res;
}

/* deletes the selected file of the list and rescans */
/* 0x485df0 */
void ui_delete_selected_save(void)
{
    char name[256];
    int row, r;
    char *t;
    char *ext;

    row = grid_get_selected_row(SAVE_LIST);
    if (-1 < row) {
        r = grid_get_row_count(SAVE_LIST);
        if (r != 0) {
            r = grid_get_cell_text(SAVE_LIST, row, 0, name);
            if (r == 1) {
                t = main_get_dir_string(1);
                sprintf((&g_save_path), "%sSaves\\%s.", t, name);
                ext = ((char **)&DAT_005b7620)[g_ui_save_type];
                strcat((&g_save_path), ext);
                nfs4_unlink((&g_save_path));
                ui_scan_save_dir(((char **)&DAT_005b7620)[g_ui_save_type]);
                ui_update_save_preview();
            }
        }
    }
}

/* confirm dialog of the delete button: button 0 deletes, 1/Esc cancel; the dialog always closes */
/* 0x485ec0 */
int ui_delete_confirm_handler(int event, unsigned char *close)
{
    int sel;

    sel = ui_get_selected_button();
    *close = 0;
    if (event == 3) {
        *close = 1;
    } else if (event == 1) {
        if (sel == 0)
            ui_delete_selected_save();
        else if (sel != 1)
            return 0;
        *close = 1;
        return 0;
    }
    return 0;
}

/* 0x485f20 */
int ui_delete_button_handler(void *widget)
{
    int row, r;

    (void)widget;
    row = grid_get_selected_row(SAVE_LIST);
    if (-1 < row) {
        r = grid_get_cell_text(SAVE_LIST, row, 0, (&g_save_path));
        if (r == 1) {
            DAT_00726eb8 = text_get(0x377);
            DAT_00726ebc = (&g_save_path);
            DAT_00726ec0 = text_get(0x2fb);
            DAT_00726ec4 = text_get(0x2fc);
            ui_show_menu(2, (char **)&DAT_00726eb8, 2, (char **)&DAT_00726ec0, 0, 1, 0, (void *)ui_delete_confirm_handler);
        }
    }
    return 2;
}

/* draws the 10 description lines (0x78 bytes each at 0x726ef0) of a file in its description box;
   box+0xc / box+0xe = x / y.  Returns 9 (the last loop index). */
/* 0x485fd0 */
int ui_draw_description_lines(void *box)
{
    int x, y, i, r = 0;

    x = *(short *)((char *)box + 0xc);
    y = *(short *)((char *)box + 0xe);
    for (i = 0; i < 10; i++) {
        if ((&g_info_line0)[i * 0x78] != 0)
            fe_draw_text_aligned((unsigned char *)&(&g_info_line0)[i * 0x78], x + 0x46, y, 0, 3, 0xff34f9d5);
        y = y + 0x14;
        r = i;
    }
    return r;
}

/* callback with unused register arguments (EAX..ECX are read and ignored) */
/* 0x486060 */
int ui_save_list_select_cb(void *a, int b, int c, int d)
{
    ui_update_save_preview();
    (void)a; (void)b; (void)c; (void)d;
    return 0;
}

/* clears and refills the 4 preview lines for the selected file of the list */
/* 0x4860c0 */
void ui_update_save_preview(void)
{
    char name[256], path[256];
    int row, r;
    char *t;

    memclear((&g_info_line0), 0x4b0);
    row = grid_get_selected_row(SAVE_LIST);
    if (-1 < row && (r = grid_get_row_count(SAVE_LIST), r != 0)
            && (r = grid_get_cell_text(SAVE_LIST, row, 0, name), r == 1)) {
        t = main_get_dir_string(1);
        sprintf(path, "%sSaves\\%s.", t, name);
        switch (g_ui_save_type) {
        case 0:
            t = text_get(0x376);
            if (strcmp(name, t) == 0)
                path[0] = 0;
            else if (path[0] != 0)
                strcat(path, (char *)&DAT_005962f5);
            ui_format_replay_info(path);
            return;
        case 1:
            if (path[0] != 0)
                strcat(path, (char *)&DAT_00596301);
            ui_format_save_info_c(path);
            break;
        case 2:
            if (path[0] != 0)
                strcat(path, (char *)&DAT_005962fd);
            ui_format_save_info_a(path);
            return;
        case 3:
            if (path[0] != 0)
                strcat(path, (char *)&DAT_005962f9);
            ui_format_save_info_b(path);
            return;
        }
    }
}

#define ENTRY_FLAGS(e) (*((e) + 8))

/* per-frame of the save/load screen: keeps the file type, description box and button states in sync */
/* 0x4862c0 */
int ui_save_screen_update(MenuScreen *screen)
{
    char name[256];
    unsigned char *e;
    int r;
    char *t;

    if (g_save_type_shown != g_ui_save_type) {
        switch (g_save_type_shown) {
        case 0: ui_select_save_type0(); break;
        case 1: ui_select_save_type1(); break;
        case 2: ui_select_save_type2(); break;
        case 3: ui_select_save_type3();
        }
    }
    e = (unsigned char *)ui_find_entry_by_name(screen, (char *)&DAT_00596305);
    if (e != 0) {
        if ((&g_info_line0)[0] == 0)
            ENTRY_FLAGS(e) = ENTRY_FLAGS(e) | 0x80;
        else
            ENTRY_FLAGS(e) = ENTRY_FLAGS(e) & 0x7f;
    }
    if (g_save_btn_delete != 0) {
        ENTRY_FLAGS(g_save_btn_delete) = ENTRY_FLAGS(g_save_btn_delete) & 0xfe;
        if (grid_get_row_count(SAVE_LIST) != 0) {
            if (g_ui_save_type != 0)
                goto load_button;
            r = grid_get_selected_row(SAVE_LIST);
            r = grid_get_cell_text(SAVE_LIST, r, 0, name);
            if (r == 1) {
                t = text_get(0x376);
                if (strcmp(name, t) == 0)
                    ENTRY_FLAGS(g_save_btn_delete) = ENTRY_FLAGS(g_save_btn_delete) | 1;
                goto load_button;
            }
        }
        ENTRY_FLAGS(g_save_btn_delete) = ENTRY_FLAGS(g_save_btn_delete) | 1;
    }
load_button:
    if (g_save_btn_load != 0) {
        if (grid_get_row_count(SAVE_LIST) == 0)
            ENTRY_FLAGS(g_save_btn_load) = ENTRY_FLAGS(g_save_btn_load) | 1;
        else
            ENTRY_FLAGS(g_save_btn_load) = ENTRY_FLAGS(g_save_btn_load) & 0xfe;
    }
    return 0;
}

/* init of the save/load screen: finds the widgets and hooks their callbacks (original addresses) */
/* 0x4863f0 */
int ui_save_screen_init(MenuScreen *screen)
{
    unsigned char *e;

    memclear((&g_info_line0), 0x4b0);
    e = (unsigned char *)ui_find_entry_by_name(screen, (char *)&DAT_00596315);
    if (e != 0) {
        SAVE_LIST = e;
        *(void **)PSLOT(MenuEntry, e, 0x80) = (void *)ui_save_list_select_cb;
    }
    e = (unsigned char *)ui_find_entry_by_name(screen, (char *)&DAT_0059631f);
    if (e != 0)
        *(void **)PSLOT(MenuEntry, e, 0x70) = (void *)ui_draw_description_lines;
    g_save_btn_delete = (unsigned char *)ui_find_entry_by_name(screen, (char *)&DAT_0059632f);
    if (g_save_btn_delete != 0)
        *(void **)PSLOT(MenuEntry, g_save_btn_delete, 0x84) = (void *)ui_delete_button_handler;
    g_save_btn_load = (unsigned char *)ui_find_entry_by_name(screen, (char *)&DAT_0059633b);
    if (g_save_btn_load != 0)
        *(void **)PSLOT(MenuEntry, g_save_btn_load, 0x84) = (void *)ui_loadnow_handler;
    ui_scan_save_dir((char *)&DAT_00596343);
    g_ui_save_type = 0;
    g_save_type_shown = 0;
    ui_select_save_type0();
    ui_update_save_preview();
    return 0;
}

/* 0x4864e0 */
int ui_return_zero(void *a)
{
    (void)a;
    return 0;
}

/* fills the file list with the replay entry (type rp4) and the files Saves\*.<ext> (max 200) */
/* 0x486500 */
void ui_scan_save_dir(char *ext)
{
    char path[256], txt[256];
    int idx, count = 0, sel, r;
    char *dir, *f;

    sel = grid_get_selected_row(SAVE_LIST);
    grid_clear_rows(SAVE_LIST);
    dir = main_get_dir_string(1);
    sprintf(path, "%sreplay.%s", dir, (char *)&DAT_00596347);
    if (strcmp(ext, (char *)&DAT_00596357) == 0) {
        r = file_exists(path);
        if (r != 0) {
            strcpy(txt, text_get(0x376));
            grid_add_row(SAVE_LIST, &idx, 1);
            grid_set_cell_text_copy(SAVE_LIST, idx, 0, txt);
        }
    }
    dir = main_get_dir_string(1);
    sprintf(path, "%sSaves\\*.%s", dir, ext);
    f = file_find_first(path);
    if (f != 0) {
        ui_strip_path_and_ext(f);
        grid_add_row(SAVE_LIST, &idx, 0);
        grid_set_cell_text_copy(SAVE_LIST, idx, 0, f);
        while (count = count + 1, count < 200) {
            f = file_find_next();
            if (f == 0)
                break;
            ui_strip_path_and_ext(f);
            grid_add_row(SAVE_LIST, &idx, 0);
            grid_set_cell_text_copy(SAVE_LIST, idx, 0, f);
        }
    }
    r = grid_get_row_count(SAVE_LIST);
    if (r != 0) {
        r = grid_get_row_count(SAVE_LIST);
        if (r < sel)
            grid_set_selection(SAVE_LIST, sel - 1, 0);
    }
}

/* confirm callback of the overwrite question: Esc (3) or button 1 reopens the save-as dialog, button 0 runs the
   saver on the typed name and shows the result message. The call to ui_show_message passes ECX = event (== 1 on
   this path, left over from the compare) as its `flag` parameter. */
/* 0x4866b0 */
int ui_overwrite_confirm_handler(int event, unsigned char *close)
{
    int sel, r;

    sel = ui_get_selected_button();
    *close = 0;
    if (event == 3 || (event == 1 && sel == 1)) {
        ui_show_save_dialog(g_save_dlg_type);
        *close = 0;
        return 0;
    }
    if (event != 1 || sel != 0)
        return 0;
    r = NAMEFN(SAVE_FN_SAVE)((&g_save_name));
    DAT_00726ec8 = (&g_save_name);
    DAT_00726ecc = text_get(r == 0 ? 0x24e : 0x24d);
    ui_show_message(2, (char **)&DAT_00726ec8, 0x100, (unsigned char)event, 0);
    *close = 0;
    return 0;
}

/* name input of the save dialog: Enter on button 0 saves (asking before overwriting an existing
   file), button 1 / Esc cancel */
/* 0x486780 */
int ui_save_name_input_handler(int event, unsigned char *close)
{
    int sel, r, id;
    char *name;

    sel = ui_get_selected_button();
    *close = 0;
    name = ui_get_input_buffer();
    if (event == 3 || (event == 1 && sel == 1)) {
        *close = 1;
    } else if (event == 1) {
        if (sel != 0)
            return 0;
        if (name != 0 && *name != 0) {
            r = NAMEFN(SAVE_FN_EXISTS)(name);
            if (r == 0) {
                strcpy((&g_save_name), name);
                r = NAMEFN(SAVE_FN_SAVE)(name);
                id = r == 0 ? 0x24e : 0x24d;
                DAT_00726ed0 = text_get(id);
                DAT_00726ed4 = (&g_save_name);
                ui_show_message(2, (char **)&DAT_00726ed0, 0x100, 1, 0);
            } else {
                DAT_00726ed8 = text_get(0x247);
                DAT_00726edc = text_get(0x2fb);
                DAT_00726ee0 = text_get(0x2fc);
                strcpy((&g_save_name), name);
                ui_show_menu(1, (char **)&DAT_00726ed8, 2, (char **)&DAT_00726edc, 0, 0, 0, (void *)ui_overwrite_confirm_handler);
            }
            *close = 0;
        }
    }
    return 0;
}

/* opens the "save as" name input for file type 0..3 (kot, trn, rp4, gst) */
/* 0x486910 */
void ui_show_save_dialog(int type)
{
    g_save_dlg_type = type;
    switch (type) {
    case 0:
        DAT_00726eec = text_get(0x248);
        SAVE_FN_SAVE = (void *)ui_save_kot_file;
        SAVE_FN_EXISTS = (void *)ui_kot_file_exists;
        break;
    case 1:
        DAT_00726eec = text_get(0x249);
        SAVE_FN_SAVE = (void *)ui_save_trn_file;
        SAVE_FN_EXISTS = (void *)ui_save_ext_b_exists;
        break;
    case 2:
        DAT_00726eec = text_get(0x24b);
        SAVE_FN_SAVE = (void *)ui_save_replay_copy;
        SAVE_FN_EXISTS = (void *)ui_save_file_exists;
        break;
    case 3:
        DAT_00726eec = text_get(0x24a);
        SAVE_FN_SAVE = (void *)ui_save_ghost_copy;
        SAVE_FN_EXISTS = (void *)ui_save_ext_a_exists;
    }
    DAT_00726ee4 = text_get(0x32e);
    DAT_00726ee8 = text_get(0x2fd);
    strcpy((&g_save_name), &g_gamename);
    ui_show_input(1, (char **)&DAT_00726eec, 2, (char **)&DAT_00726ee4, 0, (unsigned char *)(&g_save_name), 10, 0,
            (void *)ui_save_name_input_handler, -1);
}

/* strips the directory and the extension of path in place (a name without '.' is written over
   address 0, a bug of the original) */
/* 0x486a50 */
void ui_strip_path_and_ext(char *path)
{
    char tmp[256];
    char *base, *p;

    base = strrchr(path, '\\');
    if (base == 0)
        base = path;
    else
        base = base + 1;
    strcpy(tmp, base);
    p = strchr(tmp, '.');
    *p = 0;
    strcpy(path, tmp);
}
