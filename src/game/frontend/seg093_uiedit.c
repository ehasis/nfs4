/* seg093: editable UI fields of the frontend menus (uiedit_*): int, string, byte, float and
   16.16 "scaled" int fields (MenuEntry variants EdInt/EdString/EdChar/EdFloat/EdFixed), plus the
   shared numeric key filter. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* field accessors on the menu entry w */
#define F8(o)   (*(unsigned char *)((char *)(w) + (o)))
#define F16(o)  (*(short *)((char *)(w) + (o)))
#define FU16(o) (*(unsigned short *)((char *)(w) + (o)))
#define F32(o)  (*(int *)((char *)(w) + (o)))
#define FF(o)   (*(float *)((char *)(w) + (o)))
#define FP(o)   (*(char **)PSLOT(MenuEntry, w, o))
#define FADDR(o) ((char *)(w) + (o))
/* pointer slots of the edit entries (notes/nfs4/ptr64/pending/seg093.tsv): value pointer, change callback; FP and
   FPTR by PSLOT of the MenuEntry family (spec R09b; o: the literal of the i686 offset) */
#define FPTR(o) (*(void **)PSLOT(MenuEntry, w, o))


typedef void (*UiEditCb1)(MenuEntry *);
typedef void (*UiEditCb2)(MenuEntry *, MenuEntry *);

/* shows the message box whose text is in g_msgbuf */
static void uiedit_show_msgbuf(void)
{
    ui_show_menu(2, (char **)&DAT_005b8c08, 1, (char **)&DAT_005b8c10, 0, 1, 0, 0);
}

/* edits a fixed-size numeric text buffer: backspace, delete, cursor keys, '-', '.', digits;
   returns 2 when the key was consumed, 0 otherwise */
/* 0x4a8160 */
int uiedit_numeric_key_filter(char *buf, int size, int *pos, unsigned short key, int no_dot)
{
    int result = 0, has_dot = 0, i;
    char tmp[512];
    char *p;

    if (*pos < 0)
        *pos = 0;
    if (size <= *pos)
        *pos = size - 2;
    for (i = 0; i < size - 1; i++)
        if (buf[i] == '\0')
            buf[i] = ' ';
    buf[size - 1] = '\0';
    for (i = 0; i < size; i++)
        if (buf[i] == '.')
            has_dot = 1;

    if ((key == 0x2e && no_dot != 0) || (key == 0x2e && has_dot)) {
        /* second dot / dot not allowed: ignored */
    } else if (key == 0x2d) {
        if (*pos == 0) {
            buf[*pos] = '-';
            (*pos)++;
        }
        result = 2;
    } else if (key == 0x2e || (key >= 0x30 && key <= 0x39)) {
        buf[*pos] = (char)key;
        (*pos)++;
        if (size - 2 < *pos)
            *pos = size - 2;
        result = 2;
    } else if (key == 0x4b00) {
        if (*pos > 0)
            (*pos)--;
        result = 2;
    } else if (key == 0x4d00) {
        if (size - 2 > *pos)
            (*pos)++;
        result = 2;
    } else if (key == 8 || key == 0x5300) {
        if (key == 8 && *pos < 1) {
            /* backspace at the start: nothing */
        } else {
            if (key == 8)
                (*pos)--;
            for (i = *pos; i < size - 1; i++)
                buf[i] = buf[i + 1];
            buf[size - 2] = ' ';
            result = 2;
        }
    }

    /* trim leading and trailing blanks */
    tmp[0] = '\0';
    for (i = 0; i < size && buf[i] == ' '; i++)
        ;
    strcpy(tmp, buf + i);
    p = strrchr(tmp, 0);
    if (p != NULL) {
        while (p--, tmp <= p && *p == ' ')
            *p = '\0';
    }
    strncpy(buf, tmp, size - 1);
    return result;
}

/* draws label and integer value (or the edit buffer with a cursor) */
/* 0x4a8480 */
int uiedit_int_draw(MenuEntry *w, int highlight)
{
    char buf[256];
    unsigned int color;
    short x, y;
    int lw = 0;

    color = 0xff34f9d5;
    if (highlight != 0)
        color = 0xffffe440;
    color |= 0xff000000;
    y = F16(0xe);
    x = F16(0xc);
    fe_text_select_font(0);
    if (FPTR(0x58) != 0) {
        lw = (short)fe_text_width(FP(0x58), 0);
        fe_draw_text_aligned((unsigned char *)FP(0x58), x, y, 0, 0, color);
    }
    if (FPTR(0x74) != 0) {
        if (FU16(0x5c) > 0 && FU16(0x5c) == 1) {
            fe_draw_text_with_cursor((unsigned char *)FADDR(0x7c), x + lw, y, 0, 0, -1,
                                     F32(0x78), 3, 0xff800000, 1);
        } else {
            if (F8(0x68) == 1 && FPTR(0x6c) != 0)
                sprintf(buf, "%d %s", **(int **)PSLOT(MenuEntry, w, 0x74), FP(0x6c));
            else if (F8(0x68) == 2 && FPTR(0x70) != 0)
                sprintf(buf, "%d %s", **(int **)PSLOT(MenuEntry, w, 0x74), FP(0x70));
            else
                sprintf(buf, "%d", **(int **)PSLOT(MenuEntry, w, 0x74));
            fe_draw_text_aligned((unsigned char *)buf, x + lw, y, 0, 0, color);
        }
    }
    return 0;
}

/* message box for an out-of-range integer */
/* 0x4a8640 */
void uiedit_int_show_range_msg(int min, int max)
{
    sprintf((&g_msgbuf), "Min Value %d, Max Value %d", min, max);
    uiedit_show_msgbuf();
}

/* key handler: Enter starts editing, Enter again commits (range checked), Esc cancels */
/* 0x4a8690 */
int uiedit_int_key(MenuEntry *w, MenuScreen *unused, unsigned short key)
{
    (void)unused;
    int result = 0, val = 0, sc = 0, changed;

    if (FU16(0x5c) == 0) {
        if (key == 0xd && FPTR(0x74) != 0) {
            F16(0x5c) = 1;
            F32(0x78) = 0;
            memset(FADDR(0x7c), 0, 12);
            sprintf(FADDR(0x7c), "%d", **(int **)PSLOT(MenuEntry, w, 0x74));
            F8(8) |= 0x20;
            result = 2;
        }
    } else if (FU16(0x5c) == 1) {
        if (key == 0xd) {
            F16(0x5c) = 0;
            F32(0x78) = 0;
            sc = sscanf(FADDR(0x7c), "%d", &val);
            if (sc == 1 && F8(0x5e) != 0 && (val < F32(0x60) || val > F32(0x64))) {
                uiedit_int_show_range_msg(F32(0x60), F32(0x64));
                sc = 0;
            }
            if (sc == 1) {
                changed = 0;
                if (**(int **)PSLOT(MenuEntry, w, 0x74) != val)
                    changed = 1;
                **(int **)PSLOT(MenuEntry, w, 0x74) = val;
                if (FPTR(0x88) != 0 && changed != 0)
                    (*(UiEditCb2 *)PSLOT(MenuEntry, w, 0x88))(w, w);
            }
            F8(8) &= 0xdf;
            result = 2;
        } else if (key == 0x1b) {
            F16(0x5c) = 0;
            F32(0x78) = 0;
            F8(8) &= 0xdf;
            result = 2;
        } else {
            uiedit_numeric_key_filter(FADDR(0x7c), 12, (int *)((char *)(w) + 0x78), key, 1);
            result = 2;
        }
    }
    return result;
}

/* hit rectangle: label width + value width */
/* 0x4a88a0 */
int uiedit_int_layout(MenuEntry *w)
{
    char tmp[12];
    char *s;
    int lw = 0, vw;

    F16(0x28) = F16(0xc);
    F16(0x26) = F16(0xe);
    F16(0x2c) = 0x14;
    if (FPTR(0x58) != 0)
        lw = (short)fe_text_width(FP(0x58), 0);
    vw = 0;
    if (FPTR(0x74) != 0) {
        if (F16(0x5c) == 0) {
            sprintf(tmp, "%d", **(int **)PSLOT(MenuEntry, w, 0x74));
            s = tmp;
        } else {
            s = FADDR(0x7c);
        }
        vw = (short)fe_text_width(s, 0);
    }
    F16(0x2a) = (short)(lw + vw);
    return 0;
}

/* clears the edit state */
/* 0x4a8960 */
void uiedit_int_init(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* clears the edit state */
/* 0x4a8980 */
void uiedit_int_exit(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* binds the value pointer and the change callback */
/* 0x4a89a0 */
int uiedit_int_bind(MenuEntry *w, int *value, void *on_change)
{
    FPTR(0x74) = value;
    FPTR(0x88) = on_change;
    return 1;
}

/* draws label and string (or the edit buffer with a blinking '_' cursor) */
/* 0x4a89e0 */
int uiedit_str_draw(MenuEntry *w, int highlight)
{
    unsigned int color;
    short x, y;
    int lw = 0;

    color = 0xff34f9d5;
    if (highlight != 0)
        color = 0xffffe440;
    color |= 0xff000000;
    y = F16(0xe);
    x = F16(0xc);
    fe_text_select_font(0);
    if (FPTR(0x58) != 0) {
        lw = (short)fe_text_width(FP(0x58), 0);
        fe_draw_text_aligned((unsigned char *)FP(0x58), x, y, 0, 0, color);
    }
    x = (short)(x + lw + 10);
    if (FPTR(0x60) != 0) {
        if (F16(0x5c) != 0) {
            fe_draw_text_aligned((unsigned char *)FP(0x64), x, y, 0, 0, color);
            F16(0x5e) = (short)((F16(0x5e) + 1) % 30);
            if (F16(0x5e) < 15) {
                fe_draw_text_aligned((unsigned char *)"_",
                                     (short)fe_text_width(FP(0x64), 0) + x, y, 0, 0, color);
            }
        } else {
            fe_draw_text_aligned((unsigned char *)FP(0x60), x, y, 0, 0, color);
        }
    }
    return 0;
}

/* key handler of the string field: Enter edits/commits, Esc cancels, backspace/delete trim */
/* 0x4a8b40 */
int uiedit_str_key(MenuEntry *w, MenuScreen *unused, unsigned short key)
{
    (void)unused;
    int len;

    if (F16(0x5c) == 0) {
        if (key != 0xd)
            return 0;
        if (FPTR(0x64) == 0)
            return 0;
        F16(0x5c) = 1;
        if (FPTR(0x60) != 0)
            strncpy(FP(0x64), FP(0x60), F16(0x68) - 1);
        else
            *FP(0x64) = 0;
        FP(0x64)[F16(0x68) - 1] = 0;
        F8(8) |= 0x20;
        return 2;
    }
    if (F16(0x5c) != 1)
        return 0;
    if (key == 0xd) {
        F16(0x5c) = 0;
        if (FPTR(0x60) != 0)
            strncpy(FP(0x60), FP(0x64), F16(0x68));
        if (FPTR(0x6c) != 0)
            (*(UiEditCb2 *)PSLOT(MenuEntry, w, 0x6c))(w, w);
        F8(8) &= 0xdf;
        return 2;
    }
    if (key == 0x1b) {
        F16(0x5c) = 0;
        F8(8) &= 0xdf;
        return 2;
    }
    if (key == 8 || key == 0x5300) {
        len = strlen(FP(0x64));
        if (len != 0)
            FP(0x64)[len - 1] = 0;
        return 2;
    }
    len = strlen(FP(0x64));
    if (F16(0x68) > len) {
        FP(0x64)[len] = (char)key;
        FP(0x64)[len + 1] = 0;
    }
    return 2;
}

/* hit rectangle: label width + text width */
/* 0x4a8d50 */
int uiedit_str_layout(MenuEntry *w)
{
    int lw = 0, tw;

    F16(0x28) = F16(0xc);
    F16(0x26) = F16(0xe);
    F16(0x2c) = 0x1d;
    if (FPTR(0x58) != 0)
        lw = (short)fe_text_width(FP(0x58), 0);
    tw = 0;
    if (FPTR(0x60) != 0)
        tw = (short)fe_text_width(FP(0x60), 0);
    F16(0x2a) = (short)(lw + tw);
    return 0;
}

/* resets the state, default max length 11, allocates the edit buffer (maxlen + 1) */
/* 0x4a8de0 */
void uiedit_str_init(MenuEntry *w)
{
    F16(0x5c) = 0;
    if (F16(0x68) == 0)
        F16(0x68) = 0xb;
    FPTR(0x64) = mem_alloc("", F16(0x68) + 1, 0);
}

/* resets the state and frees the edit buffer */
/* 0x4a8e40 */
void uiedit_str_exit(MenuEntry *w)
{
    F16(0x5c) = 0;
    if (FPTR(0x64) != 0) {
        mem_free(FP(0x64));
        FPTR(0x64) = 0;
    }
}

/* binds text pointer, change callback and max length */
/* 0x4a8e80 */
int uiedit_str_bind(MenuEntry *w, char *text, void *on_change, short maxlen)
{
    FPTR(0x60) = text;
    FPTR(0x6c) = on_change;
    F16(0x68) = maxlen;
    return 1;
}

/* draws label and unsigned byte value (or the edit buffer with a cursor) */
/* 0x4a8ec0 */
int uiedit_byte_draw(MenuEntry *w, int highlight)
{
    char buf[256];
    unsigned int color;
    short x, y;
    int lw = 0;

    color = 0xff34f9d5;
    if (highlight != 0)
        color = 0xffffe440;
    color |= 0xff000000;
    y = F16(0xe);
    x = F16(0xc);
    fe_text_select_font(0);
    if (FPTR(0x58) != 0) {
        lw = (short)fe_text_width(FP(0x58), 0);
        fe_draw_text_aligned((unsigned char *)FP(0x58), x, y, 0, 0, color);
    }
    if (FPTR(0x6c) != 0) {
        if (FU16(0x5c) > 0 && FU16(0x5c) == 1) {
            sprintf(buf, "%s", FADDR(0x74));
            fe_draw_text_with_cursor((unsigned char *)buf, x + lw, y, 0, 0, -1, F32(0x70), 3,
                                     0xff800000, 1);
        } else {
            if (F8(0x61) == 1 && FPTR(0x64) != 0)
                sprintf(buf, "%d %s", (unsigned int)**(unsigned char **)PSLOT(MenuEntry, w, 0x6c), FP(0x64));
            else if (F8(0x61) == 2 && FPTR(0x68) != 0)
                sprintf(buf, "%d %s", (unsigned int)**(unsigned char **)PSLOT(MenuEntry, w, 0x6c), FP(0x68));
            else
                sprintf(buf, "%d", (unsigned int)**(unsigned char **)PSLOT(MenuEntry, w, 0x6c));
            fe_draw_text_aligned((unsigned char *)buf, x + lw, y, 0, 0, color);
        }
    }
    return 0;
}

/* message box for an out-of-range byte */
/* 0x4a90b0 */
void uiedit_byte_show_range_msg(unsigned char min, unsigned char max)
{
    sprintf((&g_msgbuf), "Min Value %d, Max Value %d", (unsigned int)min, (unsigned int)max);
    uiedit_show_msgbuf();
}

/* key handler of the byte field. Original quirks: the range check also runs when the parse
   failed (value 0), and Esc calls the change callback */
/* 0x4a9110 */
int uiedit_byte_key(MenuEntry *w, MenuScreen *unused, unsigned short key)
{
    (void)unused;
    int result = 0, sc = 0, tmp = 0;
    unsigned char val;

    if (FU16(0x5c) == 0) {
        if (key == 0xd && FPTR(0x6c) != 0) {
            F16(0x5c) = 1;
            F32(0x70) = 0;
            memset(FADDR(0x74), 0, 5);
            F8(8) |= 0x20;
            result = 2;
        }
    } else if (FU16(0x5c) == 1) {
        if (key == 0xd) {
            F16(0x5c) = 0;
            F32(0x70) = 0;
            sc = sscanf(FADDR(0x74), "%d", &tmp);
            val = (unsigned char)tmp;
            if (F8(0x5e) == 1 && (val < F8(0x5f) || val > F8(0x60))) {
                uiedit_byte_show_range_msg(F8(0x5f), F8(0x60));
                sc = 0;
            }
            if (sc == 1) {
                **(unsigned char **)PSLOT(MenuEntry, w, 0x6c) = val;
                if (FPTR(0x7c) != 0)
                    (*(UiEditCb2 *)PSLOT(MenuEntry, w, 0x7c))(w, w);
            }
            F8(8) &= 0xdf;
            result = 2;
        } else if (key == 0x1b) {
            F16(0x5c) = 0;
            F32(0x70) = 0;
            F8(8) &= 0xdf;
            if (FPTR(0x7c) != 0)
                (*(UiEditCb2 *)PSLOT(MenuEntry, w, 0x7c))(w, w);
            result = 2;
        } else {
            uiedit_numeric_key_filter(FADDR(0x74), 5, (int *)((char *)(w) + 0x70), key, 1);
            result = 2;
        }
    }
    return result;
}

/* hit rectangle of the byte field (label offset only when the range flag is set) */
/* 0x4a92f0 */
int uiedit_byte_layout(MenuEntry *w)
{
    char tmp[8];
    char *s;
    int off = 0, lw, vw;

    if (F8(0x5e) != 0)
        off = (short)fe_text_width(FP(0x58), 0) + 10;
    F16(0x28) = (short)(F16(0xc) + off);
    F16(0x26) = F16(0xe);
    F16(0x2c) = 0x14;
    lw = (short)fe_text_width(FP(0x58), 0);
    vw = 0;
    if (FPTR(0x6c) != 0) {
        if (F16(0x5c) == 0) {
            sprintf(tmp, "%d", (unsigned int)**(unsigned char **)PSLOT(MenuEntry, w, 0x6c));
            s = tmp;
        } else {
            s = FADDR(0x74);
        }
        vw = (short)fe_text_width(s, 0);
    }
    F16(0x2a) = (short)(lw + vw);
    return 0;
}

/* clears the edit state */
/* 0x4a93d0 */
void uiedit_byte_init(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* clears the edit state */
/* 0x4a93f0 */
void uiedit_byte_exit(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* binds the byte pointer and the change callback */
/* 0x4a9410 */
int uiedit_byte_bind(MenuEntry *w, unsigned char *value, void *on_change)
{
    FPTR(0x6c) = value;
    FPTR(0x7c) = on_change;
    return 1;
}

/* 0x4a9440 uiedit_return_zero is NOT recompiled: it is the orphaned epilogue of the previous
   function ("xor eax,eax; mov esp,ebp; pop ebp; ret" without a prologue), not a callable function. */

/* draws label and float value "%.*f" (precision 1..6, default 6) or the edit buffer */
/* 0x4a9450 */
int uiedit_float_draw(MenuEntry *w, int highlight)
{
    char buf[256];
    unsigned int color;
    short x, y;
    int lw = 0, prec = 0;

    color = 0xff34f9d5;
    if (highlight != 0)
        color = 0xffffe440;
    color |= 0xff000000;
    y = F16(0xe);
    x = F16(0xc);
    fe_text_select_font(0);
    if (FPTR(0x58) != 0) {
        lw = (short)fe_text_width(FP(0x58), 0);
        fe_draw_text_aligned((unsigned char *)FP(0x58), x, y, 0, 0, color);
    }
    if (FPTR(0x74) != 0) {
        if (FU16(0x5c) > 0 && FU16(0x5c) == 1) {
            sprintf(buf, "%s", FADDR(0x80));
            fe_draw_text_with_cursor((unsigned char *)buf, x + lw, y, 0, 0, -1, F32(0x78), 3,
                                     -1, 1);
        } else {
            if (F32(0x7c) > 0 && F32(0x7c) <= 6)
                prec = F32(0x7c);
            else
                prec = 6;
            if (F8(0x68) == 1 && FPTR(0x6c) != 0)
                sprintf(buf, "%.*f %s", prec, (double)**(float **)PSLOT(MenuEntry, w, 0x74), FP(0x6c));
            else if (F8(0x68) == 2 && FPTR(0x70) != 0)
                sprintf(buf, "%.*f %s", prec, (double)**(float **)PSLOT(MenuEntry, w, 0x74), FP(0x70));
            else
                sprintf(buf, "%.*f", prec, (double)**(float **)PSLOT(MenuEntry, w, 0x74));
            fe_draw_text_aligned((unsigned char *)buf, x + lw, y, 0, 0, color);
        }
    }
    return 0;
}

/* message box for an out-of-range float */
/* 0x4a9670 */
void uiedit_float_show_range_msg(float min, float max)
{
    sprintf((&g_msgbuf), "Min Value %f, Max Value %f", (double)min, (double)max);
    uiedit_show_msgbuf();
}

/* key handler of the float field (dot allowed). Original quirk: the range check also runs
   when the parse failed (value 0.0) */
/* 0x4a96d0 */
int uiedit_float_key(MenuEntry *w, MenuScreen *unused, unsigned short key)
{
    (void)unused;
    int sc = 0;
    float val = 0.0f;

    if (FU16(0x5c) == 0) {
        if (key != 0xd)
            return 0;
        if (FPTR(0x74) != 0) {
            F16(0x5c) = 1;
            F32(0x78) = 0;
            memset(FADDR(0x80), 0, 15);
            F8(8) |= 0x20;
            return 2;
        }
        return 0;
    }
    if (FU16(0x5c) != 1)
        return 0;
    if (key == 0xd) {
        F16(0x5c) = 0;
        F32(0x78) = 0;
        sc = sscanf(FADDR(0x80), "%f", &val);
        if (F8(0x5e) == 1 && (val < FF(0x60) || val > FF(0x64))) {
            uiedit_float_show_range_msg(FF(0x60), FF(0x64));
            sc = 0;
        }
        if (sc == 1) {
            **(float **)PSLOT(MenuEntry, w, 0x74) = val;
            if (FPTR(0x90) != 0)
                (*(UiEditCb1 *)PSLOT(MenuEntry, w, 0x90))(w);
        }
        F8(8) &= 0xdf;
        return 2;
    }
    if (key == 0x1b) {
        F16(0x5c) = 0;
        F32(0x78) = 0;
        F8(8) &= 0xdf;
        return 2;
    }
    uiedit_numeric_key_filter(FADDR(0x80), 15, (int *)((char *)(w) + 0x78), key, 0);
    return 2;
}

/* hit rectangle of the float field. Original bug: the value is truncated to int and passed
   to "%.6f" (the format reads a double) */
/* 0x4a9890 */
int uiedit_float_layout(MenuEntry *w)
{
    char tmp[16];
    char *s;
    int lw = 0, vw;

    F16(0x28) = F16(0xc);
    F16(0x26) = F16(0xe);
    F16(0x2c) = 0x14;
    if (FPTR(0x58) != 0)
        lw = (short)fe_text_width(FP(0x58), 0);
    vw = 0;
    if (FPTR(0x74) != 0) {
        if (F16(0x5c) == 0) {
            int iv = (int)**(float **)PSLOT(MenuEntry, w, 0x74);
            sprintf(tmp, "%.6f", iv);
            s = tmp;
        } else {
            s = FADDR(0x80);
        }
        vw = (short)fe_text_width(s, 0);
    }
    F16(0x2a) = (short)(lw + vw);
    return 0;
}

/* clears the edit state */
/* 0x4a9960 */
void uiedit_float_init(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* clears the edit state */
/* 0x4a9980 */
void uiedit_float_exit(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* binds the float pointer and the change callback */
/* 0x4a99a0 */
int uiedit_float_bind(MenuEntry *w, float *value, void *on_change)
{
    FPTR(0x74) = value;
    FPTR(0x90) = on_change;
    return 1;
}

/* like float_draw, for a 16.16 fixed-point int (value * 1/65536) */
/* 0x4a99e0 */
int uiedit_scaled_draw(MenuEntry *w, int highlight)
{
    char buf[256];
    unsigned int color;
    short x, y;
    int lw = 0, prec = 0;

    color = 0xff34f9d5;
    if (highlight != 0)
        color = 0xffffe440;
    color |= 0xff000000;
    y = F16(0xe);
    x = F16(0xc);
    fe_text_select_font(0);
    if (FPTR(0x58) != 0) {
        lw = (short)fe_text_width(FP(0x58), 0);
        fe_draw_text_aligned((unsigned char *)FP(0x58), x, y, 0, 0, color);
    }
    if (FPTR(0x74) != 0) {
        if (FU16(0x5c) > 0 && FU16(0x5c) == 1) {
            sprintf(buf, "%s", FADDR(0x80));
            fe_draw_text_with_cursor((unsigned char *)buf, x + lw, y, 0, 0, -1, F32(0x78), 3,
                                     0xff800000, 1);
        } else {
            if (F32(0x7c) > 0 && F32(0x7c) <= 6)
                prec = F32(0x7c);
            else
                prec = 6;
            if (F8(0x68) == 1 && FPTR(0x6c) != 0)
                sprintf(buf, "%.*f %s", prec, (double)**(int **)PSLOT(MenuEntry, w, 0x74) * g_fixed_scale,
                        FP(0x6c));
            else if (F8(0x68) == 2 && FPTR(0x70) != 0)
                sprintf(buf, "%.*f %s", prec, (double)**(int **)PSLOT(MenuEntry, w, 0x74) * g_fixed_scale,
                        FP(0x70));
            else
                sprintf(buf, "%.*f", prec, (double)**(int **)PSLOT(MenuEntry, w, 0x74) * g_fixed_scale);
            fe_draw_text_aligned((unsigned char *)buf, x + lw, y, 0, 0, color);
        }
    }
    return 0;
}

/* message box for an out-of-range 16.16 value (shown as min/max * 1/65536) */
/* 0x4a9c20 */
void uiedit_scaled_show_range_msg(int min, int max)
{
    sprintf((&g_msgbuf), "Min Value %f, Max Value %f", (double)min * g_fixed_scale2,
            (double)max * g_fixed_scale2);
    uiedit_show_msgbuf();
}

/* key handler of the 16.16 field; the text is a float, stored as round(value * 65536) */
/* 0x4a9c90 */
int uiedit_scaled_key(MenuEntry *w, MenuScreen *unused, unsigned short key)
{
    (void)unused;
    int sc = 0;
    float val = 0.0f;

    if (FU16(0x5c) == 0) {
        if (key != 0xd)
            return 0;
        if (FPTR(0x74) == 0)
            return 0;
        F16(0x5c) = 1;
        F32(0x78) = 0;
        memset(FADDR(0x80), 0, 15);
        F8(8) |= 0x20;
        return 2;
    }
    if (FU16(0x5c) != 1)
        return 0;
    if (key == 0xd) {
        F16(0x5c) = 0;
        F32(0x78) = 0;
        sc = sscanf(FADDR(0x80), "%f", &val);
        if (F8(0x5e) == 1 && (cc_fistp(val * g_fixed_unscale) < F32(0x60) ||
                              cc_fistp(val * g_fixed_unscale) > F32(0x64))) {
            uiedit_scaled_show_range_msg(F32(0x60), F32(0x64));
            sc = 0;
        }
        if (sc == 1) {
            **(int **)PSLOT(MenuEntry, w, 0x74) = cc_fistp(val * g_fixed_unscale);
            if (FPTR(0x90) != 0)
                (*(UiEditCb2 *)PSLOT(MenuEntry, w, 0x90))(w, w);
        }
        F8(8) &= 0xdf;
        return 2;
    }
    if (key == 0x1b) {
        F16(0x5c) = 0;
        F32(0x78) = 0;
        F8(8) &= 0xdf;
        return 2;
    }
    uiedit_numeric_key_filter(FADDR(0x80), 15, (int *)((char *)(w) + 0x78), key, 0);
    return 2;
}

/* hit rectangle of the 16.16 field (original bug: the raw int is passed to "%.6f", which reads a double) */
/* 0x4a9e90 */
int uiedit_scaled_layout(MenuEntry *w)
{
    char tmp[16];
    char *s;
    int lw = 0, vw;

    F16(0x28) = F16(0xc);
    F16(0x26) = F16(0xe);
    F16(0x2c) = 0x14;
    if (FPTR(0x58) != 0)
        lw = (short)fe_text_width(FP(0x58), 0);
    vw = 0;
    if (FPTR(0x74) != 0) {
        if (F16(0x5c) == 0) {
            sprintf(tmp, "%.6f", **(int **)PSLOT(MenuEntry, w, 0x74));
            s = tmp;
        } else {
            s = FADDR(0x80);
        }
        vw = (short)fe_text_width(s, 0);
    }
    F16(0x2a) = (short)(lw + vw);
    return 0;
}

/* clears the edit state */
/* 0x4a9f50 */
void uiedit_scaled_init(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* clears the edit state */
/* 0x4a9f70 */
void uiedit_scaled_exit(MenuEntry *w)
{
    F16(0x5c) = 0;
}

/* binds the int pointer and the change callback */
/* 0x4a9f90 */
int uiedit_scaled_bind(MenuEntry *w, int *value, void *on_change)
{
    FPTR(0x74) = value;
    FPTR(0x90) = on_change;
    return 1;
}
