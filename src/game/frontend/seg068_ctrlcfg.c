/* seg068: controller configuration screen (ctrlcfg_*): binding table drawing, key/joystick capture,
   reset/confirm menus, device slot names, controller-settings network packet.
   A binding is a dword: byte0 = type (1 axis, 2 button, 3 hat, 4 key), bits 28..31 = device,
   type 1: bits 24..27 axis, bits 8..23 direction code; type 2: button<<8; type 3: hat dir<<8 | hat<<20;
   type 4: scancode<<8 | char<<24. The binding sets (0x13 dwords, two players 0x26) come from
   ctrlpreset_get_settings(mode). UI objects are passed as plain ints (MenuEntry pointers). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define DEV_TYPE(i)         (*(unsigned int *)((&g_dev_base) + (i) * 0x88))
#define DEV_NAME(i)         ((char *)((&g_dev_base) + (i) * 0x88 + 4))
#define DEV_AXES(i)         (*(unsigned int *)((&g_dev_base) + (i) * 0x88 + 0x40))

#define OSH(o, off)   (*(short *)((char *)(o) + (off)))
#define OB(o, off)    (*(unsigned char *)((char *)(o) + (off)))
/* g_menu_strs / DAT_0068c314 / DAT_0068c320: 3 text pointers each for ui_show_menu / ui_show_message
   (pointer slots; int in datasyms.tsv) */
#define MENU_STRS     ((char **)&g_menu_strs)

/* 1 when the binding does not need a joystick button capability that the device lacks */
/* 0x477590 */
int ctrlcfg_all_actions_bound(void)
{
    int i;

    if (g_conntype == 1) {
        for (i = 0; i < 0x26; i++) {
            unsigned int *tbl = ((unsigned int *)&g_settings_2p);
            if ((char)tbl[i] == 0 && i < g_ctrl_rows)
                return 0;
        }
    } else {
        for (i = 0; i < 0x13; i++) {
            unsigned int *tbl = ((unsigned int *)&g_settings_1p);
            if ((char)tbl[i] == 0)
                return 0;
        }
    }
    return 1;
}

/* poll every device for a pressed button / hat / moved axis; return the encoded binding (0 = none) */
/* 0x477620 */
int ctrlcfg_poll_input_event(void)
{
    unsigned int result = 0;
    unsigned int st[40];          /* 0xa0-byte joystick state: +0x30 buttons[32], +0x50 axes[8], +0x70 pressed, +0x74 hats[4] */
    int dev, i;

    for (dev = 0; ; dev++) {
        unsigned int *p;
        if (dev >= g_joy_ndev || (char)result != 0)
            return (int)result;
        p = dinput_poll_joystick(dev, st);
        if (p == NULL || DEV_TYPE(dev) == 0)
            continue;
        if (st[0x1c] != 0) {
            for (i = 0; i < 0x20; i++) {
                if (((char *)st)[0x30 + i] != 0) {
                    result = i * 0x100 + dev * 0x10000000 + 2;
                    break;
                }
            }
            do {
                timer_dispatch(0);
                if (dinput_poll_joystick(dev, st) == NULL)
                    break;
            } while (st[0x1c] != 0);
        }
        for (i = 0; i <= 3 && (char)result == 0; i++) {
            if (st[0x1d + i] != 0) {
                result = i * 0x100000 + dev * 0x10000000 + st[0x1d + i] * 0x100 + 3;
                break;
            }
        }
        for (i = 0; i <= 7 && (char)result == 0; i++) {
            if ((1 << (i & 0x1f)) & DEV_AXES(dev)) {
                int v = (int)st[0x14 + i] >> 8;
                int delta, base, dbase = dev * 0x10000000 + i * 0x1000000;
                if (v < 0)
                    v = 0;
                base = (&g_axis_base)[dev * 8 + i];
                delta = v - base;
                if (delta > 0x40) {
                    if (base < 0x40)
                        result = dbase + 0xff01;
                    else
                        result = dbase + 0x80ff01;
                    break;
                }
                if (delta < -0x40) {
                    if (base < 0xc1)
                        result = dbase + 0x7f0001;
                    else
                        result = dbase + 0xff0001;
                    break;
                }
            }
        }
    }
}

/* 0 when a joystick-axis binding (type 1) refers to a device without the needed capability bit 4 */
/* 0x477830 */
int ctrlcfg_binding_device_ok(unsigned int binding)
{
    if ((char)binding != 1)
        return 1;
    if (((&g_dev_base)[(binding >> 0x1c) * 0x88] & 4) != 0)
        return 1;
    return 0;
}

/* refresh the cached device-ok flags of the first three actions */
/* 0x477880 */
void ctrlcfg_update_binding_status(void)
{
    unsigned char *set = (unsigned char *)ctrlpreset_get_settings(g_conntype);

    if (g_conntype == 1) {
        (&g_stat_b)[0] = ctrlcfg_binding_device_ok(*(unsigned int *)(set + 0x50));
        (&g_stat_b)[1] = ctrlcfg_binding_device_ok(*(unsigned int *)(set + 0x54));
        (&g_stat_b)[2] = ctrlcfg_binding_device_ok(*(unsigned int *)(set + 0x58));
    }
    (&g_stat_a)[0] = ctrlcfg_binding_device_ok(*(unsigned int *)(set + 4));
    (&g_stat_a)[1] = ctrlcfg_binding_device_ok(*(unsigned int *)(set + 8));
    (&g_stat_a)[2] = ctrlcfg_binding_device_ok(*(unsigned int *)(set + 0xc));
}

/* draw one binding cell; returns the first argument (EAX is left untouched) */
/* 0x477950 */
int ctrlcfg_draw_binding(int a, unsigned int binding, int x, int y, int selected, int capturing, int action, int column)
{
    unsigned char text[80];
    intptr_t names[8];              /* the 8 direction names of the mirror (R09b T09: was unsigned int) */
    unsigned int color;
    unsigned int icon;
    unsigned int dir;
    int i, n;
    char type;
    int ox = x, oy = y;          /* the original keeps modifying x/y in place: x += col0, y -= 1 */

    for (i = 0; i < 8; i++)
        names[i] = (&DAT_005b37c8)[i];
    if (selected == 0)
        color = (g_fe_alt_render_mode == 0) ? 0xff000008 : 0xff34f9d5;
    else
        color = 0xffffffff;
    if (g_fe_alt_render_mode == 0 && capturing != 0) {
        thrashed_draw_image(((int)DAT_0068c334), ox + 0x6d, oy);
        fe_draw_text_aligned((unsigned char *)text_get(0x250), ox + 0x70, oy - 1, 0, 0, 0xff000008);
        g_blink = g_blink + 1;
        if (g_blink > 0x1e)
            g_blink = 0;
        if ((g_render_flags & 1) == 0 && g_blink > 0xf)
            thrashed_draw_image(((int)DAT_0068c332), ox + 0x68, oy - 5);
    }
    x = ox + g_col_x0;
    y = oy - 1;
    type = (char)binding;
    if (action == 3 && type != 0) {
        if (g_fe_alt_render_mode == 0) {
            if (column != 0 && g_confirm_b != 0)
                fe_draw_text_aligned(&DAT_00594710, x - 3, y - 4, 0, 4, color);
            if (column == 0) {
                if (g_confirm_a == 0) {
                    switch (type) {
                    case 1: goto case_axis;
                    case 2: goto case_button;
                    case 3: goto case_hat;
                    case 4: goto case_key;
                    default: goto case_none;
                    }
                }
                fe_draw_text_aligned(&DAT_00594712, x - 3, y - 4, 0, 4, color);
            }
        } else {
            if (column != 0 && g_confirm_b != 0)
                fe_draw_text_aligned(&DAT_0059470c, x, y, 0, 4, color);
            if (column == 0 && g_confirm_a != 0)
                fe_draw_text_aligned(&DAT_0059470e, x, y, 0, 4, color);
        }
    }
    switch (type) {
    case 1:
        break;
    case 2:
    case_button:
        n = (int)(binding >> 0x1c) + 1;
        sprintf((char *)text, &DAT_00594720, text_get(0x25f), n);
        fe_draw_text_aligned(text, x, y, 0, 0, color);
        x += g_col_x1;
        n = (int)((binding & 0xfffffff) >> 8) + 0x41;
        sprintf((char *)text, &DAT_00594726, text_get(0x260), n);
        fe_draw_text_aligned(text, x, y, 0, 0, color);
        return a;
    case 3:
    case_hat:
        n = (int)(binding >> 0x1c) + 1;
        sprintf((char *)text, &DAT_0059472c, text_get(0x25f), n);
        fe_draw_text_aligned(text, x, y, 0, 0, color);
        x += g_col_x1;
        dir = (((binding & 0xfffff) >> 8) - 1) * 0x2d;
        if (dir == 0)
            dir = 0x168;
        n = (int)((binding & 0xfffffff) >> 0x14) + 0x31;
        if (g_fe_alt_render_mode != 0) {
            sprintf((char *)text, &DAT_00594736, text_get(0x261), n, dir, &DAT_00594732);
            fe_draw_text_aligned(text, x, y, 0, 0, color);
            return a;
        }
        sprintf((char *)text, &DAT_00594743, text_get(0x261), n);
        fe_draw_text_aligned(text, x, y, 0, 0, color);
        thrashed_draw_image(((int)DAT_0068c336), x + 0x35, oy - 3);
        if (dir < 0xb4) {
            if (dir != 0) {
                if (dir != 0x5a)
                    return a;
                thrashed_draw_image(((int)DAT_0068c3dc), x + 0x38, oy + 1);
                return a;
            }
        } else {
            if (dir < 0xb5) {
                thrashed_draw_image(((int)DAT_0068c3e8), x + 0x38, oy + 1);
                return a;
            }
            if (dir < 0x10e)
                return a;
            if (dir < 0x10f) {
                thrashed_draw_image(((int)DAT_0068c3de), x + 0x38, oy + 1);
                return a;
            }
            if (dir != 0x168)
                return a;
        }
        thrashed_draw_image(((int)DAT_0068c3ea), x + 0x38, oy + 1);
        return a;
    case 4:
    case_key:
        fe_draw_text_aligned((unsigned char *)text_get(0x25e), x, y, 0, 0, color);
        x += g_col_x1;
        ctrlcfg_format_binding_key_name(binding, (char *)text);
        fe_draw_text_aligned(text, x, y, 0, 0, color);
        return a;
    default:
    case_none:
        fe_draw_text_aligned((unsigned char *)text_get(0x25d), x, oy - 2, 0, 0, color);
        return a;
    }
    /* case 1: joystick axis */
case_axis:
    n = (int)(binding >> 0x1c) + 1;
    sprintf((char *)text, &DAT_00594714, text_get(0x25f), n);
    fe_draw_text_aligned(text, x, y, 0, 0, color);
    x += g_col_x1;
    dir = (binding & 0xfffffff) >> 0x18;
    if ((binding & 0xff0000) == 0x800000 && (binding & 0xff00) == 0xff00) {
        icon = dir;
        if (dir < 6) {
            if (dir == 0)
                goto have_icon;
        } else {
            if (dir < 7) {
                icon = 1;
                goto have_icon;
            }
            if (dir == 7)
                goto have_icon;
        }
        icon = 6;
        goto have_icon;
    }
    if ((binding & 0xff0000) == 0x7f0000 && (char)(binding >> 8) == 0) {
        if (dir < 6) {
            if (dir == 0) {
                icon = 1;
                goto have_icon;
            }
        } else {
            if (dir < 7) {
                icon = 0;
                goto have_icon;
            }
            if (dir == 7) {
                icon = 6;
                goto have_icon;
            }
        }
        icon = 7;
        goto have_icon;
    }
    if ((binding & 0xff0000) != 0) {
        if ((binding & 0xff0000) != 0xff0000) {
            if ((binding & 0xff0000) == 0x800000) {
                icon = 0;
                goto have_icon;
            }
            icon = 1;
            goto have_icon;
        }
        if (dir < 6) {
            if (dir == 0) {
                icon = 3;
                goto have_icon;
            }
        } else if (dir < 7) {
            icon = 3;
            goto have_icon;
        }
        icon = 5;
        goto have_icon;
    }
    if (dir < 6) {
        if (dir == 0) {
            icon = 2;
            goto have_icon;
        }
    } else if (dir < 7) {
        icon = 2;
        goto have_icon;
    }
    icon = 4;
have_icon:
    if (dir > 2 && dir < 6) {
        switch (icon) {
        case 0: icon = 9; break;
        case 1: icon = 8; break;
        case 2: icon = 10; break;
        case 3: icon = 0xb; break;
        }
    }
    if (g_fe_alt_render_mode == 0) {
        sprintf((char *)text, &DAT_0059471a, text_get(0x262), names[(int)dir % 8]);
        fe_draw_text_aligned(text, x, y, 0, 0, color);
        thrashed_draw_image(((int)DAT_0068c336), x + 0x35, oy - 3);
        thrashed_draw_image(((int)(*(short *)((char *)&DAT_0068c3dc + icon * 2))), x + 0x38, oy + 1);
    } else {
        int tex = g_tex_ui;
        switch (icon) {
        case 0:
            thrashed_draw_transformed_quad_tex(x, y, x + 0xc, y, x + 0xc, oy + 8, x, oy + 8, 0x3f160000, 0x3b800000, 0x3f220000, 0x3b800000, 0x3f220000, 0x3d200000, 0x3f160000, 0x3d200000, tex, 0xffffffff);
            break;
        case 1:
            thrashed_draw_transformed_quad_tex(x, y, x + 0xc, y, x + 0xc, oy + 8, x, oy + 8, 0x3f160000, 0x3d200000, 0x3f220000, 0x3d200000, 0x3f220000, 0x3d980000, 0x3f160000, 0x3d980000, tex, 0xffffffff);
            break;
        case 2:
            thrashed_draw_transformed_quad_tex(x, y, x + 0x12, y, x + 0x12, oy + 8, x, oy + 8, 0x3f160000, 0x3e540000, 0x3f280000, 0x3e540000, 0x3f280000, 0x3e780000, 0x3f160000, 0x3e780000, tex, 0xffffffff);
            break;
        case 3:
            thrashed_draw_transformed_quad_tex(x, y, x + 0x12, y, x + 0x12, oy + 8, x, oy + 8, 0x3f160000, 0x3e780000, 0x3f280000, 0x3e780000, 0x3f280000, 0x3e8e0000, 0x3f160000, 0x3e8e0000, tex, 0xffffffff);
            break;
        case 4:
            thrashed_draw_transformed_quad_tex(x, y, x + 9, y, x + 9, oy + 0x11, x, oy + 0x11, 0x3f160000, 0x3e080000, 0x3f1f0000, 0x3e080000, 0x3f1f0000, 0x3e500000, 0x3f160000, 0x3e500000, tex, 0xffffffff);
            break;
        case 5:
            thrashed_draw_transformed_quad_tex(x, y, x + 9, y, x + 9, oy + 0x11, x, oy + 0x11, 0x3f200000, 0x3e080000, 0x3f290000, 0x3e080000, 0x3f290000, 0x3e500000, 0x3f200000, 0x3e500000, tex, 0xffffffff);
            break;
        case 6:
            thrashed_draw_transformed_quad_tex(x, y, x + 9, y, x + 9, oy + 0xb, x, oy + 0xb, 0x3f160000, 0x3da80000, 0x3f1f0000, 0x3da80000, 0x3f1f0000, 0x3e040000, 0x3f160000, 0x3e040000, tex, 0xffffffff);
            break;
        case 7:
            thrashed_draw_transformed_quad_tex(x, y, x + 9, y, x + 9, oy + 0xb, x, oy + 0xb, 0x3f200000, 0x3da80000, 0x3f290000, 0x3da80000, 0x3f290000, 0x3e040000, 0x3f200000, 0x3e040000, tex, 0xffffffff);
            break;
        case 8:
            thrashed_draw_transformed_quad_tex(x, y, x + 0x13, y, x + 0x13, oy + 0x15, x, oy + 0x15, 0x3f010000, 0x3dc00000, 0x3f140000, 0x3dc00000, 0x3f140000, 0x3e380000, 0x3f010000, 0x3e380000, tex, 0xffffffff);
            break;
        case 9:
            thrashed_draw_transformed_quad_tex(x, y, x + 0x13, y, x + 0x13, oy + 0x15, x, oy + 0x15, 0x3f010000, 0x3e8c0000, 0x3f140000, 0x3e8c0000, 0x3f140000, 0x3eb80000, 0x3f010000, 0x3eb80000, tex, 0xffffffff);
            break;
        case 10:
            thrashed_draw_transformed_quad_tex(x, y, x + 0x13, y, x + 0x13, oy + 0x15, x, oy + 0x15, 0x3f010000, 0x3e3c0000, 0x3f140000, 0x3e3c0000, 0x3f140000, 0x3e8a0000, 0x3f010000, 0x3e8a0000, tex, 0xffffffff);
            break;
        case 0xb:
            thrashed_draw_transformed_quad_tex(x, y, x + 0x13, y, x + 0x13, oy + 0x15, x, oy + 0x15, 0x3f010000, 0x3b800000, 0x3f140000, 0x3b800000, 0x3f140000, 0x3db80000, 0x3f010000, 0x3db80000, tex, 0xffffffff);
            break;
        }
    }
    return a;
}

/* draw the action list and both binding columns; while capturing, poll the devices for an event */
/* 0x478780 */
int ctrlcfg_draw_screen(void *obj, int active)
{
    unsigned char text[52];
    int y, row, sel, i;
    int textid = 0;
    int x;
    unsigned int tcolor;
    void *set;

    y = OSH(obj, 0xe);
    if (active == 0) {
        g_hover_init = 0;
    } else {
        if (g_hover_init == 0) {
            if (g_last_key == 0x4800 || g_last_key == 0x4b00) {
                int px, py;
                if (g_conntype == 1) {
                    py = OSH(obj, 0xe);
                    px = OSH(obj, 0xc) + g_col_x0 + g_col_x1 + g_col_x2;
                } else {
                    py = OSH(obj, 0xe);
                    px = OSH(obj, 0x2a) + OSH(obj, 0xc);
                }
                mouse_set_position(0, px - 10, g_row_h / 2 + g_row_h * (g_ctrl_rows - 1) + py);
            }
            if (g_last_key == 0x5000 || g_last_key == 0x4d00) {
                int px, py;
                if (g_conntype == 1) {
                    py = OSH(obj, 0xe);
                    px = OSH(obj, 0xc) + g_col_x0 + g_col_x1;
                } else {
                    py = OSH(obj, 0xe);
                    px = OSH(obj, 0x2a) + OSH(obj, 0xc);
                }
                mouse_set_position(0, px - 10, g_row_h / 2 + py);
            }
        }
        g_hover_init = 1;
    }
    if (OSH(obj, 0x58) == -1) {
        if (active == 0) {
            sel = -1;
        } else {
            sel = mouse_get_row_at_y(OSH(obj, 0x26), g_row_h);
            if (g_conntype == 1 && OSH(obj, 0xc) + 0x111 < cl_mouse_x)
                sel = sel + 0x13;
        }
    } else {
        if ((char)g_cap_key == 0) {
            g_cap_key = ctrlcfg_poll_input_event();
            if ((char)g_cap_key != 0)
                kbd_queue_push(0xd, 0x1c, 0);
        }
        if (g_fe_alt_render_mode != 0)
            fe_draw_text_aligned((unsigned char *)text_get(0x250), 0x140, 0x41, 0, 2, 0xffffffff);
        sel = OSH(obj, 0x58);
    }
    if (ui_is_active() != 0)
        sel = -1;
    set = ctrlpreset_get_settings(g_conntype);
    sprintf((char *)text, &DAT_00594749, text_get(0x2ff));
    if (g_fe_alt_render_mode == 0) {
        row = OSH(obj, 0xe) - 0x14;
        x = OSH(obj, 0xc) + g_col_x0 + 0xc;
    } else {
        row = OSH(obj, 0xe) - 0x23;
        x = OSH(obj, 0xc) + g_col_x0;
    }
    fe_draw_text_aligned(text, x, row, 0, 0, 0xff34f9d5);
    if (g_conntype == 1) {
        sprintf((char *)text, &DAT_0059474e, text_get(0x2ff));
        if (g_fe_alt_render_mode == 0) {
            row = OSH(obj, 0xe) - 0x14;
            x = OSH(obj, 0xc) + g_col_x2 + g_col_x0 + 0xc;
        } else {
            row = OSH(obj, 0xe) - 0x23;
            x = g_col_x0 + OSH(obj, 0xc) + g_col_x2;
        }
        fe_draw_text_aligned(text, x, row, 0, 0, 0xff34f9d5);
    }
    for (i = 0; i < g_ctrl_rows; i++) {
        switch (i) {
        case 0: textid = 0x252; break;
        case 1: textid = 0x251; break;
        case 2: textid = 0x253; break;
        case 3: textid = 0x111; break;
        case 4: textid = 0x255; break;
        case 5: textid = 0x256; break;
        case 6: textid = 599; break;
        case 7: textid = 600; break;
        case 8: textid = 0x25a; break;
        case 9: textid = 0x259; break;
        case 10: textid = 0x25c; break;
        case 0xb: textid = 0x3de; break;
        case 0xc: textid = 0x25b; break;
        case 0xd: textid = 0x4f; break;
        case 0xe: textid = 0x50; break;
        case 0xf: textid = 0x736; break;
        case 0x10: textid = 0x734; break;
        case 0x11: textid = 0x735; break;
        case 0x12: textid = 0x51; break;
        }
        x = OSH(obj, 0xc);
        if (g_fe_alt_render_mode == 0) {
            if (g_conntype == 1) {
                thrashed_draw_image(((int)DAT_0068c32c), x + g_col_x2, y);
                if (i < 0x12)
                    thrashed_draw_image(((int)DAT_0068c33a), x + g_col_x2 + 0x5c, y + 0x10);
            }
            thrashed_draw_image(((int)DAT_0068c32c), x, y);
            if (i < 0x12)
                thrashed_draw_image(((int)DAT_0068c33a), x + 0x5c, y + 0x10);
            if (sel == i)
                thrashed_draw_image(((int)DAT_0068c32e), x, y);
            x = x + 0xe;
        }
        ctrlcfg_draw_binding(textid, ((unsigned int *)set)[i], x, y, sel == i, OSH(obj, 0x58) == i, i, 0);
        if (g_conntype == 1)
            ctrlcfg_draw_binding(textid, ((unsigned int *)((char *)set + 0x4c))[i], x + g_col_x2, y,
                                 i + 0x13 == sel, OSH(obj, 0x58) == i + 0x13, i, 1);
        if (sel == i)
            tcolor = 0xffffffff;
        else
            tcolor = 0xff34f9d5;
        fe_draw_text_aligned((unsigned char *)text_get(textid), x, y, 0, 0, tcolor);
        y = y + g_row_h;
    }
    return 0;
}

/* scancode character -> printable char (upper case; above 0xdf just subtract 0x20) */
/* 0x478db0 */
int ctrlcfg_scancode_to_char(int c)
{
    if (c > 0xdf)
        return c - 0x20;
    return char_to_upper(c);
}

/* build a keyboard binding from the last scancode (or take the polled one); clear duplicates */
/* 0x478de0 */
unsigned int ctrlcfg_capture_key_binding(int ch)
{
    int sc = g_fe_last_scancode;
    unsigned int binding = 0;

    if (sc != 0x4a && sc != 0x4e && (sc < 2 || sc > 0xb) && (sc < 0x3b || sc > 0x44) && sc != -1
        && ch >= 0x20 && ((&g_ctype_tbl)[(unsigned char)((char)ch + 1)] & 0x20) == 0)
        binding = sc * 0x100 + ctrlcfg_scancode_to_char(ch) * 0x1000000 + 4;
    if ((char)g_cap_key != 0) {
        binding = g_cap_key;
        g_cap_key = 0;
    }
    if ((char)binding != 0) {
        racesnd_play_frontend_sfx(0x25, 0x7f);
        ctrlcfg_clear_duplicate_bindings(binding);
    }
    return binding;
}

/* confirm menu callback: button 0 = yes, 1 = no; event 3 = cancel */
/* 0x478ec0 */
int ctrlcfg_confirm_menu_cb(unsigned int event, unsigned char *done)
{
    int button;

    if (event != 0) {
        if (event < 2) {
            button = ui_get_selected_button();
            if (button == 0) {
                if (done != NULL)
                    *done = 1;
                if (g_confirm_col == 0)
                    g_confirm_a = 1;
                else
                    g_confirm_b = 1;
            } else {
                if (button == 1) {
                    if (done != NULL)
                        *done = 1;
                    if (g_confirm_col == 0) {
                        g_confirm_a = g_confirm_col;
                        return 2;
                    }
                    g_confirm_b = 0;
                    return 2;
                }
                if (done != NULL)
                    *done = 0;
            }
            return 2;
        }
        if (event == 3) {
            if (done != NULL)
                *done = 1;
            return 2;
        }
    }
    return 0;
}

/* open the yes/no menu asking for the confirmation of the binding in column `flag` */
/* 0x478fb0 */
void ctrlcfg_show_confirm_menu(int flag)
{
    g_confirm_col = flag;
    MENU_STRS[0] = text_get(0x110);
    MENU_STRS[1] = text_get(0x2fb);
    MENU_STRS[2] = text_get(0x2fc);
    ui_show_menu(1, &MENU_STRS[0], 2, &MENU_STRS[1], 0, 1, 0, (void *)ctrlcfg_confirm_menu_cb);
}

/* warn (message box) when the new binding's device capability differs from the stored flag */
/* 0x479030 */
void ctrlcfg_warn_binding_conflict(int action, unsigned int binding)
{
    int idx;
    int *flags;
    char **msg = (char **)&DAT_0068c314;

    if (g_fe_alt_render_mode == 0)
        return;
    switch (action) {
    case 0:
    case 1:
    case 0x13:
    case 0x14:
        idx = 0;
        break;
    case 2:
    case 0x15:
        idx = 1;
        break;
    case 3:
    case 0x16:
        idx = 2;
        break;
    default:
        return;
    }
    flags = (action < 0x13) ? (&g_stat_a) : (&g_stat_b);
    if (ctrlcfg_binding_device_ok(binding) == flags[idx])
        return;
    msg[0] = text_get(0x413);
    msg[1] = text_get(0x414);
    msg[2] = text_get(0x415);
    ui_show_message(3, msg, 1000, 1, 0);
}

/* keyboard / mouse-row handler of the binding list; returns 2 when the key was used */
/* 0x479170 */
int ctrlcfg_screen_input_handler(void *obj, int arg, int key)
{
    unsigned int *set;
    unsigned int binding;
    int result = 0;
    int row, old, a, b;
    short k = (short)key;

    (void)arg;
    set = (unsigned int *)ctrlpreset_get_settings(g_conntype);
    if (OSH(obj, 0x58) == -1) {
        OB(obj, 8) &= 0xdf;
        row = mouse_get_row_at_y(OSH(obj, 0x26), g_row_h);
        if (g_conntype == 1) {
            if (OSH(obj, 0xc) + 0x111 < cl_mouse_x)
                row = row + 0x13;
            if (k == 0x4b00 && row > 0x12) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                result = 2;
                row = row - 0x13;
            }
            if (k == 0x4d00 && row < 0x13) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                result = 2;
                row = row + 0x13;
            }
            if (k == 0x5000) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                row = row + 1;
                if (row < g_ctrl_rows + 0x13) {
                    if (row < 0x13 && g_ctrl_rows <= row)
                        row = 0x13;
                    result = 2;
                }
            }
            if (k == 0x4800) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                if (row != 0) {
                    row = row - 1;
                    if (row < 0x13 && g_ctrl_rows <= row)
                        row = g_ctrl_rows - 1;
                    result = 2;
                }
            }
            if (result == 2) {
                if (row < 0x13) {
                    b = OSH(obj, 0xe) + row * g_row_h;
                    a = g_col_x1 + OSH(obj, 0xc) + g_col_x0 - 10;
                } else {
                    b = OSH(obj, 0xe) + (row - 0x13) * g_row_h;
                    a = g_col_x2 + OSH(obj, 0xc) + g_col_x0 + g_col_x1 - 10;
                }
                mouse_set_position(0, a, b + g_row_h / 2);
            }
        } else {
            if (k == 0x5000) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                row = row + 1;
                if (row < 0x13) {
                    result = 2;
                    mouse_set_position(0, OSH(obj, 0xc) + OSH(obj, 0x2a) - 10, row * g_row_h + OSH(obj, 0xe) + g_row_h / 2);
                }
            }
            if (k == 0x4800) {
                racesnd_play_frontend_sfx(0x24, 0x7f);
                if (row != 0) {
                    row = row - 1;
                    result = 2;
                    mouse_set_position(0, OSH(obj, 0xc) + OSH(obj, 0x2a) - 10, OSH(obj, 0xe) + row * g_row_h + g_row_h / 2);
                }
            }
        }
        if (k == 0xd) {
            unsigned int *slot = set + row;
            result = 2;
            if (row < 0x13 || (g_conntype == 1 && row < 0x26)) {
                ctrlcfg_capture_axis_baselines();
                g_cap_saved = *slot;
                g_cap_key = 0;
                *slot = 0;
                OSH(obj, 0x58) = (short)row;
                OB(obj, 8) |= 0x20;
            }
        }
    } else {
        result = 2;
        old = OSH(obj, 0x58);
        OB(obj, 8) |= 0x20;
        if (k == 0x1b) {
            OB(obj, 8) &= 0xdf;
            binding = g_cap_saved;
        } else {
            binding = ctrlcfg_capture_key_binding((int)k);
            g_last_key = 0;
            if (binding == 0) {
                g_last_key = 0;
                return 2;
            }
            ctrlcfg_warn_binding_conflict(OSH(obj, 0x58), binding);
            if (g_fe_alt_render_mode == 0) {
                int r = OSH(obj, 0x58);
                if (r > 0x12)
                    r = r - 0x13;
                if (r == 3)
                    ctrlcfg_show_confirm_menu(OSH(obj, 0x58) > 0x12);
            }
            OB(obj, 8) &= 0xdf;
        }
        set[old] = binding;
        OSH(obj, 0x58) = -1;
    }
    return result;
}

/* copy the hit rect of the entry (x/y) and size it for 19 rows */
/* 0x479580 */
int ctrlcfg_init_layout(void *obj)
{
    OSH(obj, 0x28) = OSH(obj, 0xc);
    OSH(obj, 0x26) = OSH(obj, 0xe);
    OSH(obj, 0x2c) = (short)g_row_h * 0x13;
    if (g_conntype == 1)
        OSH(obj, 0x2a) = 0x1a7;
    else
        OSH(obj, 0x2a) = 0x111;
    return 0;
}

/* identity (no callers) */
/* 0x4795e0 */
int ctrlcfg_stub_identity(int x)
{
    return x;
}

/* layout constants per render mode, load control.qfs and the button/arrow images */
/* 0x479600 */
void ctrlcfg_screen_init(void *obj)
{
    char path[260];
    void *saved;
    int i;

    if (g_conntype == 1)
        g_ctrl_rows = 0xf;
    else
        g_ctrl_rows = 0x13;
    if (g_fe_alt_render_mode == 0) {
        g_col_x2 = 0x99;
        if (g_conntype == 1)
            OSH(obj, 0xc) = 200;
        else
            OSH(obj, 0xc) = 0x10b;
        g_col_x0 = 0x71;
        g_col_x1 = 0x46;
        g_row_h = 0x14;
        saved = g_cached_qfs;
        sprintf(path, &DAT_0059475f, main_get_dir_string(0xb), &DAT_00594753);
        g_cached_qfs = menu_load_cached_file(path);
        DAT_0068c32c = (short)thrashed_find_or_load_image(&DAT_00594764);
        DAT_0068c32e = (short)thrashed_find_or_load_image(&DAT_00594769);
        DAT_0068c330 = (short)thrashed_find_or_load_image(&DAT_0059476e);
        DAT_0068c332 = (short)thrashed_find_or_load_image(&DAT_00594773);
        DAT_0068c334 = (short)thrashed_find_or_load_image(&DAT_00594778);
        DAT_0068c336 = (short)thrashed_find_or_load_image(&DAT_0059477d);
        DAT_0068c338 = (short)thrashed_find_or_load_image(&DAT_00594782);
        DAT_0068c33a = (short)thrashed_find_or_load_image(&DAT_00594787);
        DAT_0068c33c = 0;
        do {
            sprintf(path, &DAT_0059478c, DAT_0068c33c);
            if (path[2] == ' ')
                path[2] = '0';
            i = thrashed_find_or_load_image(path);
            (*(short *)((char *)&DAT_0068c3dc + DAT_0068c33c * 2)) = (short)i;
            DAT_0068c33c = DAT_0068c33c + 1;
        } while (DAT_0068c33c < 0xc);
        g_cached_qfs = saved;
    } else {
        g_col_x2 = 200;
        if (g_conntype == 1) {
            g_col_x0 = 0x6e;
            OSH(obj, 0xc) = 0x3c;
        } else {
            g_col_x0 = 0xa5;
            OSH(obj, 0xc) = 0x96;
        }
        g_row_h = 0x11;
        g_col_x1 = 0x7d;
    }
    OSH(obj, 0x58) = -1;
    ctrlcfg_wait_buttons_released();
}

/* Enter on the cancel button marks the screen as cancelled, then default button handling */
/* 0x479820 */
int ctrlcfg_cancel_key_handler(void *obj, MenuScreen *arg, short key)
{
    if (key == 0xd)
        g_cancelled = 1;
    return fewid_button_key((MenuEntryButton *)obj, arg, key);
}

/* reset menu callback: button 0 resets the bindings to the defaults */
/* 0x479860 */
int ctrlcfg_reset_menu_cb(unsigned int event, unsigned char *done)
{
    int button;

    *done = 0;
    if (event == 0)
        return 2;
    if (event < 2) {
        button = ui_get_selected_button();
        if (button == 0)
            ctrlpreset_apply_defaults_for_devices(g_conntype == 1);
        else if (button != 1)
            return 2;
    } else if (event != 3) {
        return 2;
    }
    *done = 1;
    return 2;
}

/* open the "reset to defaults?" menu (callback of the reset entry; the entry argument is unused) */
/* 0x4798d0 */
int ctrlcfg_show_reset_menu(void *unused)
{
    char **strs = (char **)&DAT_0068c320;

    (void)unused;
    strs[0] = text_get(0x3d3);
    strs[1] = text_get(0x2fb);
    strs[2] = text_get(0x2fc);
    ui_show_menu(1, &strs[0], 2, &strs[1], 0, 0, 0, (void *)ctrlcfg_reset_menu_cb);
    return 2;
}

/* disable the OK entry until every action has a binding */
/* 0x479950 */
int ctrlcfg_update_ok_button(MenuScreen *screen)
{
    MenuEntry *e = ui_find_entry_by_name(screen, &DAT_00594792);

    if (e != NULL) {
        if (ctrlcfg_all_actions_bound() == 0)
            *(unsigned char *)&e->hdr.flags |= 1;
        else
            *(unsigned char *)&e->hdr.flags &= 0xfe;
    }
    return 0;
}

/* on entering the screen: hook entries, back up the bindings, disable unsupported entries */
/* 0x4799a0 */
int ctrlcfg_screen_enter(MenuScreen *screen)
{
    MenuEntry *e;
    void *src;

    if (screen != 0) {
        g_cancelled = 0;
        e = ui_find_entry_by_name(screen, &DAT_00594797);
        if (e != NULL)
            PFIELD(MenuEntryHeader, &e->hdr, cb_key) = (void (*)(void))ctrlcfg_cancel_key_handler;
        src = ctrlpreset_get_settings(g_conntype);
        bcopy(src, &DAT_0068c344, 0x98);
        e = ui_find_entry_by_name(screen, &DAT_0059479e);
        if ((DEV_TYPE(0) & 8) == 0 && e != NULL)
            *(unsigned char *)&e->hdr.flags |= 1;
        e = ui_find_entry_by_name(screen, &DAT_005947ae);
        if (DEV_TYPE(0) == 0 && e != NULL)
            *(unsigned char *)&e->hdr.flags |= 1;
        e = ui_find_entry_by_name(screen, &DAT_005947bd);
        if (e != NULL) {
            if (g_conntype == 1)
                *(unsigned char *)&e->hdr.flags |= 1;
            else
                *(unsigned char *)&e->hdr.flags &= 0xfe;
        }
        e = ui_find_entry_by_name(screen, &DAT_005947cd);
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x84) = (void *)ctrlcfg_show_reset_menu;
    }
    return 0;
}

/* leaving the screen: restore the backup when cancelled or incomplete, else refresh the status flags */
/* 0x479aa0 */
int ctrlcfg_screen_exit(void)
{
    void *dst = ctrlpreset_get_settings(g_conntype);
    unsigned int n;

    if (g_cancelled == 0 && ctrlcfg_all_actions_bound() != 0) {
        if (g_fe_alt_render_mode != 0)
            return 0;
        ctrlcfg_update_binding_status();
        return 0;
    }
    n = 0x98;
    if (g_conntype != 1)
        n = 0x4c;
    bcopy(&DAT_0068c344, dst, n);
    return 0;
}

/* poll devices (with the original bug: the device index is the "any pressed" flag) until all buttons are up */
/* 0x479b20 */
void ctrlcfg_wait_buttons_released(void)
{
    unsigned int st[40];
    int any, i;

    do {
        any = 0;
        for (i = 0; i < g_joy_ndev; i++) {
            if (dinput_poll_joystick(any, st) != NULL && st[0x1c] != 0)
                any = 1;
        }
        timer_dispatch(0);
    } while (any != 0);
}

/* zero the bindings of the active set that collide with the new one */
/* 0x479b80 */
void ctrlcfg_clear_duplicate_bindings(unsigned int binding)
{
    unsigned int *set;
    unsigned int *p;
    int count, i;

    if (binding == 0)
        return;
    count = (g_conntype == 1) ? 0x26 : 0x13;
    set = (unsigned int *)ctrlpreset_get_settings(g_conntype);
    if ((char)binding == 4) {
        for (i = 0; i < count; i++) {
            p = set + i;
            if (((*p << 8) >> 16) == ((binding << 8) >> 16))
                *p = 0;
        }
    } else {
        for (i = 0; i < count; i++) {
            unsigned int v;
            p = set + i;
            v = *p;
            if (v == binding) {
                *p = 0;
            } else if ((char)binding == 1 && (char)v == 1 && (binding >> 28) == (v >> 28)
                       && ((binding << 4) >> 28) == ((v << 4) >> 28)) {
                unsigned int a = (v << 16) >> 24;
                unsigned int b = (v << 8) >> 24;
                if (a == ((binding << 8) >> 24) || b == ((binding << 16) >> 24)
                    || b == ((binding << 8) >> 24) || a == ((binding << 16) >> 24))
                    *p = 0;
            }
        }
    }
}

/* text of a keyboard binding: names for the special keys, else the printable character */
/* 0x479cf0 */
void ctrlcfg_format_binding_key_name(unsigned int binding, char *out)
{
    unsigned int sc = (binding & 0xffffff) >> 8;
    int id = 0;

    if (sc == 0x39)
        id = 0x263;
    else if (sc == 0x1c)
        id = 0x264;
    else if (sc == 0x52)
        id = 0x265;
    else if (sc == 0x53)
        id = 0x266;
    else if (sc == 0x47)
        id = 0x267;
    else if (sc == 0x4f)
        id = 0x268;
    else if (sc == 0x49)
        id = 0x269;
    else if (sc == 0x51)
        id = 0x26a;
    else if (sc == 0x48)
        id = 0x26b;
    else if (sc == 0x50)
        id = 0x26c;
    else if (sc == 0x4b)
        id = 0x26d;
    else if (sc == 0x4d)
        id = 0x26e;
    else if (sc == 0xe)
        id = 0x26f;
    else if (sc == 0xf)
        id = 0x270;
    else if (sc == 0x4c)
        id = 0x24f;
    if (id == 0) {
        sprintf(out, &DAT_005947d3, ctrlcfg_scancode_to_char(binding >> 0x18));
    } else {
        strcpy(out, text_get(id));
    }
}

/* remember each axis position (>>8) of every device as the neutral baseline for axis capture */
/* 0x479e60 */
void ctrlcfg_capture_axis_baselines(void)
{
    unsigned int st[40];
    int dev, i;

    for (dev = 0; dev < g_joy_ndev; dev++) {
        if (DEV_TYPE(dev) != 0) {
            if (dinput_poll_joystick(dev, st) != NULL) {
                for (i = 0; i < 8; i++) {
                    if ((DEV_AXES(dev) & (1 << (i & 0x1f))) != 0)
                        (&g_axis_base)[dev * 8 + i] = (int)st[0x14 + i] >> 8;
                }
            }
        }
    }
}

/* fill the 16 device slot labels (text 0x9a1+i); returns the last index (15), as the original leaves it in EAX */
/* 0x479f10 */
int ctrlcfg_init_device_slots(void)
{
    int i;
    short *tab = &DAT_0068c450;
    short *flag = &DAT_005b37ec;
    unsigned int *color = &DAT_005b380c;

    for (i = 0; i < 0x10; i++) {
        if (i < g_joy_ndev) {
            tab[i] = (short)(i + 0x9a1);
            flag[i] = 1;
            color[i] = 0xff1a7c6b;
        } else {
            flag[i] = 0;
        }
    }
    return i - 1;
}

/* name of device slot `dev` (text 0x25f when unnamed, 0x231 when no such device); sets its slot flag/color */
/* 0x479f80 */
char *ctrlcfg_get_device_name(int dev)
{
    char *name;

    if (dev < g_joy_ndev) {
        if (DEV_NAME(dev)[0] == 0)
            name = text_get(0x25f);
        else
            name = DEV_NAME(dev);
        (&DAT_005b37ec)[dev] = 1;
        (&DAT_005b380c)[dev] = 0xff1a7c6b;
    } else {
        (&DAT_005b37ec)[dev] = 0;
        name = text_get(0x231);
    }
    return name;
}

/* send type 0x0c packet: slot + the three device-ok flags (padding bytes are stack garbage in the original) */
/* 0x47a020 */
void ctrlcfg_send_settings_packet(void)
{
    unsigned char pkt[0x14];

    memset(pkt, 0, sizeof pkt);
    pkt[0] = 0x0c;
    pkt[1] = (*(unsigned char *)&g_local_slot);
    *(int *)(pkt + 4) = (&g_stat_a)[0];
    *(int *)(pkt + 8) = (&g_stat_a)[1];
    *(int *)(pkt + 12) = (&g_stat_a)[2];
    packet_send(NULL, (char *)pkt, 0x14);
}

/* store a received settings packet into the sender's racer setup (0x70 bytes per slot) */
/* 0x47a070 */
void ctrlcfg_recv_settings_packet(int unused, PktCtrlSettings *pkt, int unused2)
{
    unsigned char *base = &DAT_007c4d90 + pkt->slot * 0x70;

    (void)unused;
    (void)unused2;
    *(unsigned int *)(base) = pkt->setting_a;
    *(unsigned int *)(base + 4) = pkt->setting_b;
    *(unsigned int *)(base + 8) = pkt->setting_c;
}
