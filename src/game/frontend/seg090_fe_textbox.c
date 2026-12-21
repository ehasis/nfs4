/* seg090: front-end text box widget (framed, scrollable text with up/down arrow images). */
#include "nfs4.h"


/* 16-bit field of a raw widget at byte offset o */
#define F16(p, o) (*(short *)((char *)(p) + (o)))

/* draws the text box: gradient frame, highlight border, scroll arrows and the wrapped text */
/* 0x4a5aa0 */
int fe_textbox_draw(void *entry, int highlight)
{
    char *e = (char *)entry;
    unsigned int color, white, blue;
    short iw, ih;
    int out_w, cur_h, out_lines;
    int icon1, icon2;

    color = (e[0xb] & 0x20) ? 0xffffffff : 0xff34f9d5;
    if (e[8] & 1)
        color = 0xff004a96;
    thrashed_get_image_size(DAT_0074141c, &iw, &ih);
    if (g_render_flags & 1)
        render_setstate(6, 1);
    if (!(e[0xb] & 0x20)) {
        thrashed_fill_rect_gradient_wh(F16(e, 0xc), F16(e, 0xe), F16(e, 0x60), F16(e, 0x62),
                                       0x9915113c, 0x9915113c, 0x9915113c, 0x990f0532);
        if (highlight) {
            white = 0xffffffff;
            blue = 0xff064dc2;
            thrashed_draw_line(F16(e, 0xc), F16(e, 0xe), F16(e, 0xc), F16(e, 0xe) + F16(e, 0x62), white, white);
            thrashed_draw_line(F16(e, 0xc) + F16(e, 0x60) - 1, F16(e, 0xe),
                               F16(e, 0xc) + F16(e, 0x60) - 1, F16(e, 0xe) + F16(e, 0x62), blue, blue);
            thrashed_draw_line(F16(e, 0xc), F16(e, 0xe), F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe), white, blue);
            thrashed_draw_line(F16(e, 0xc), F16(e, 0xe) + F16(e, 0x62) - 1,
                               F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe) + F16(e, 0x62) - 1, white, blue);
        }
        thrashed_fill_rect_gradient_wh(F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe) + 9, 0x10, F16(e, 0x62) - 0x12,
                                       0xff064fc6, 0xff064fc6, 0xff064fc6, 0xff064fc6);
        thrashed_fill_rect_gradient_wh(F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe) + 9, 0x10,
                                       (F16(e, 0x62) - 0x12) / 2,
                                       0xb2064ec4, 0xb2064ec4, 0xb20b042c, 0xb20b042c);
        thrashed_fill_rect_gradient_wh(F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe) + F16(e, 0x62) / 2, 0x10,
                                       (F16(e, 0x62) - 0x12) / 2,
                                       0xb20b042c, 0xb20b042c, 0xb2064ec4, 0xb2064ec4);
    }
    if (g_render_flags & 1)
        render_setstate(6, 0);
    fe_text_select_font(0);
    g_text_alpha = 1.0f;
    if (*(unsigned char **)PSLOT(MenuEntry, e, 0x58) == 0) {   /* e: a menu entry (TextBx), text at +0x58 */
        F16(e, 0x5e) = 1;
    } else {
        fe_text_wrap_draw(*(unsigned char **)PSLOT(MenuEntry, e, 0x58), 0, color, F16(e, 0xc) + 2, F16(e, 0xe),
                          F16(e, 0x60) - 4, &out_w, &cur_h, &out_lines, 0, F16(e, 0x64), F16(e, 0x66));
        F16(e, 0x5e) = (short)out_lines;
    }
    if (highlight) {
        icon1 = DAT_00741418;
        if (F16(e, 0x66) != 0)
            icon1 = DAT_00741420;
        icon2 = DAT_0074141c;
        if (F16(e, 0x66) + F16(e, 0x64) < F16(e, 0x5e))
            icon2 = DAT_00741424;
    } else {
        icon1 = DAT_00741418;
        icon2 = DAT_0074141c;
    }
    thrashed_draw_image(icon1, F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe));
    thrashed_draw_image(icon2, F16(e, 0xc) + F16(e, 0x60), F16(e, 0xe) + F16(e, 0x62) - ih);
    return 0;
}

/* scroll handler: arrow keys, home/end, page up/down and mouse clicks on the two arrow rects */
/* 0x4a5ea0 */
int fe_textbox_input(void *entry, void *parent, short key)
{
    char *e = (char *)entry;
    char *p = (char *)parent;
    short iw, ih;
    short r0[4], r1[4];

    thrashed_get_image_size(DAT_00741424, &iw, &ih);
    r0[0] = (short)(F16(p, 0x24) + F16(e, 0xe) - 2);
    r0[1] = (short)(F16(p, 0x22) + F16(e, 0xc) + F16(e, 0x60) - 2);
    r0[2] = (short)(iw + 4);
    r0[3] = (short)(ih + 4);
    r1[0] = (short)(F16(p, 0x24) + F16(e, 0xe) + F16(e, 0x62) - ih - 2);
    r1[1] = (short)(F16(p, 0x22) + F16(e, 0xc) + F16(e, 0x60) - 2);
    r1[2] = (short)(iw + 4);
    r1[3] = (short)(ih + 4);
    if (key == 0xd) {
        if (mouse_point_in_packed_rect(r0)) {
            F16(e, 0x66)--;
            if (F16(e, 0x66) < 0)
                F16(e, 0x66) = 0;
            return 2;
        }
        if (mouse_point_in_packed_rect(r1)) {
            F16(e, 0x66)++;
            if (F16(e, 0x5e) - F16(e, 0x64) < F16(e, 0x66))
                F16(e, 0x66)--;
            return 2;
        }
        return 0;
    }
    if (key == 0x4800) {
        F16(e, 0x66)--;
        if (F16(e, 0x66) < 0)
            F16(e, 0x66) = 0;
        return 2;
    }
    if (key == 0x5000) {
        F16(e, 0x66)++;
        if (F16(e, 0x5e) - F16(e, 0x64) < F16(e, 0x66))
            F16(e, 0x66)--;
        return 2;
    }
    if (key == 0x4700) {
        F16(e, 0x66) = 0;
        return 2;
    }
    if (key == 0x4f00) {
        F16(e, 0x66) = F16(e, 0x5e) - F16(e, 0x64);
        return 2;
    }
    if (key == 0x4900) {
        F16(e, 0x66) -= F16(e, 0x64);
        if (F16(e, 0x66) < 0)
            F16(e, 0x66) = 0;
        return 2;
    }
    if (key == 0x5100) {
        F16(e, 0x66) += F16(e, 0x64);
        if (F16(e, 0x5e) - F16(e, 0x64) < F16(e, 0x66))
            F16(e, 0x66) = F16(e, 0x5e) - F16(e, 0x64);
        return 2;
    }
    return 0;
}

/* copies the widget rect to +0x26..+0x2c (x/y/w/h) and widens w by the arrow image width */
/* 0x4a6160 */
int fe_textbox_init_scrollbar_rect(void *entry)
{
    char *e = (char *)entry;
    short iw, ih;

    F16(e, 0x28) = F16(e, 0xc);
    F16(e, 0x26) = F16(e, 0xe);
    F16(e, 0x2c) = F16(e, 0x62);
    F16(e, 0x2a) = F16(e, 0x60);
    thrashed_get_image_size(DAT_00741424, &iw, &ih);
    F16(e, 0x2a) += iw;
    return 0;
}

/* returns its argument */
/* 0x4a61e0 */
int fe_return_arg_d(int v)
{
    return v;
}

/* looks up the four text box icon slots by name */
/* 0x4a6200 */
void fe_lookup_icon_ids(void)
{
    DAT_00741418 = (short)thrashed_find_or_load_image(&DAT_00597d93);
    DAT_0074141c = (short)thrashed_find_or_load_image(&DAT_00597d98);
    DAT_00741420 = (short)thrashed_find_or_load_image(&DAT_00597d9d);
    DAT_00741424 = (short)thrashed_find_or_load_image(&DAT_00597da2);
}

/* returns its argument */
/* 0x4a6260 */
int fe_return_arg_c(int v)
{
    return v;
}

/* frees obj+0x58 when the short at obj+0x5c is set, then clears the flag */
/* 0x4a6280 */
void fe_free_buffer_if_set(void *obj)
{
    char *o = (char *)obj;

    if (F16(o, 0x5c) != 0) {
        mem_free(*(void **)PSLOT(MenuEntry, o, 0x58));   /* o: a menu entry (TextBx) */
        F16(o, 0x5c) = 0;
    }
}
