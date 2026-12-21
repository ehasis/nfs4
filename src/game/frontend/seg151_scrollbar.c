/* seg151: front-end scroll bar widget (track + up/down arrow images, key/mouse handling). */
#include "nfs4.h"


/* 16-bit field of a raw widget at byte offset o */
#define F16(p, o) (*(short *)((char *)(p) + (o)))

/* the key handler (+0x48, hdr.cb_key) of the linked list box (+0xac): called with (box, 0, key, box) */
typedef int (*sb_cb_fn)(void *self, int zero, int key, void *self2);

/* clears the callback table pointer */
/* 0x51a9a0 */
void scrollbar_clear_callback(void *w)
{
    *(void **)PSLOT(MenuEntry, w, 0xac) = 0;
}

/* 0x51a9c0 */
void scrollbar_cb_nop_a(void)
{
}

/* defaults the six image names, loads the images and derives the arrow/track rects */
/* 0x51a9d0 */
void scrollbar_init(void *w)
{
    char *p = (char *)w;
    unsigned int *img;
    int v;

    if (*(char **)PSLOT(MenuEntry, p, 0x64) == 0) *(char **)PSLOT(MenuEntry, p, 0x64) = &DAT_0059eb78;
    if (*(char **)PSLOT(MenuEntry, p, 0x68) == 0) *(char **)PSLOT(MenuEntry, p, 0x68) = &DAT_0059eb7d;
    if (*(char **)PSLOT(MenuEntry, p, 0x6c) == 0) *(char **)PSLOT(MenuEntry, p, 0x6c) = &DAT_0059eb82;
    if (*(char **)PSLOT(MenuEntry, p, 0x70) == 0) *(char **)PSLOT(MenuEntry, p, 0x70) = &DAT_0059eb87;
    if (*(char **)PSLOT(MenuEntry, p, 0x74) == 0) *(char **)PSLOT(MenuEntry, p, 0x74) = &DAT_0059eb8c;
    if (*(char **)PSLOT(MenuEntry, p, 0x78) == 0) *(char **)PSLOT(MenuEntry, p, 0x78) = &DAT_0059eb91;
    F16(p, 0x96) = F16(p, 0xc);
    F16(p, 0x94) = F16(p, 0xe);
    F16(p, 0x98) = F16(p, 0x58);
    F16(p, 0x9a) = F16(p, 0x5a);

    /* each handle is stored as a short, then clamped to >= 0 (the original re-reads the short) */
    v = thrashed_find_or_load_image_ex(*(char **)PSLOT(MenuEntry, p, 0x64), &img);
    F16(p, 0x84) = (short)v;
    F16(p, 0x84) = F16(p, 0x84) > 0 ? F16(p, 0x84) : 0;
    if (F16(p, 0x84) != 0) {
        F16(p, 0x98) = F16(img, 4);
        F16(p, 0x9a) = F16(img, 6);
    }
    v = thrashed_find_or_load_image_ex(*(char **)PSLOT(MenuEntry, p, 0x68), &img);
    F16(p, 0x88) = (short)v;
    F16(p, 0x88) = F16(p, 0x88) > 0 ? F16(p, 0x88) : 0;
    v = thrashed_find_or_load_image_ex(*(char **)PSLOT(MenuEntry, p, 0x6c), &img);
    F16(p, 0x86) = (short)v;
    F16(p, 0x86) = F16(p, 0x86) > 0 ? F16(p, 0x86) : 0;
    if (F16(p, 0x58) == 0)
        F16(p, 0x58) = F16(p, 0x98);
    if (F16(p, 0x5a) == 0)
        F16(p, 0x5a) = (short)(F16(p, 0x9a) + F16(p, 0xa2) + 0xb4);
    F16(p, 0x9e) = F16(p, 0xc);
    F16(p, 0x9c) = (short)(F16(p, 0xe) + F16(p, 0x5a) - F16(img, 6));
    F16(p, 0xa0) = F16(p, 0x58);
    F16(p, 0xa2) = F16(p, 0x5a);
    v = thrashed_find_or_load_image_ex(*(char **)PSLOT(MenuEntry, p, 0x70), &img);
    F16(p, 0x8a) = (short)v;
    F16(p, 0x8a) = F16(p, 0x8a) > 0 ? F16(p, 0x8a) : 0;
    if (F16(p, 0x8a) != 0) {
        F16(p, 0xa0) = F16(img, 4);
        F16(p, 0xa2) = F16(img, 6);
    }
    v = thrashed_find_or_load_image_ex(*(char **)PSLOT(MenuEntry, p, 0x74), &img);
    F16(p, 0x8e) = (short)v;
    F16(p, 0x8e) = F16(p, 0x8e) > 0 ? F16(p, 0x8e) : 0;
    v = thrashed_find_or_load_image_ex(*(char **)PSLOT(MenuEntry, p, 0x78), &img);
    F16(p, 0x8c) = (short)v;
    F16(p, 0x8c) = F16(p, 0x8c) > 0 ? F16(p, 0x8c) : 0;
}

/* 0x51ace0 */
void scrollbar_cb_nop_b(void)
{
}

/* draws the track (image or gradient+outline) and both arrows, with hover variants */
/* 0x51acf0 */
int scrollbar_draw(void *w)
{
    char *p = (char *)w;
    int x, y, ww, hh, ax, ay;
    unsigned int c;

    if (ui_is_active() == 0 && fewid_trans_is_idle() != 0) {
        x = F16(p, 0xc) + 1;
        y = F16(p, 0xe) + F16(p, 0x9a);
        ww = F16(p, 0x58) - 2;
        hh = F16(p, 0x5a) - F16(p, 0x9a) - F16(p, 0xa2);
        if (F16(p, 0x92) == 0) {
            c = 0xff000006;
            thrashed_fill_rect_gradient_wh(x, y, ww, hh, c, c, c, c);
            thrashed_draw_rect_outline(x, y, ww, hh, 0xff004bbe);
        } else {
            thrashed_draw_image(F16(p, 0x92), x, y);
        }
        ax = F16(p, 0x96);
        ay = F16(p, 0x94);
        if (p[0x5c] & 2) {
            if (mouse_point_in_packed_rect((short *)(p + 0x94))) {
                if (F16(p, 0x88) != 0) thrashed_draw_image(F16(p, 0x88), ax, ay);
            } else {
                if (F16(p, 0x84) != 0) thrashed_draw_image(F16(p, 0x84), ax, ay);
            }
        } else {
            if (F16(p, 0x86) != 0) thrashed_draw_image(F16(p, 0x86), ax, ay);
        }
        ax = F16(p, 0x9e);
        ay = F16(p, 0x9c);
        if (p[0x5c] & 4) {
            if (mouse_point_in_packed_rect((short *)(p + 0x9c))) {
                if (F16(p, 0x8e) != 0) thrashed_draw_image(F16(p, 0x8e), ax, ay);
            } else {
                if (F16(p, 0x8a) != 0) thrashed_draw_image(F16(p, 0x8a), ax, ay);
            }
        } else {
            if (F16(p, 0x8c) != 0) thrashed_draw_image(F16(p, 0x8c), ax, ay);
        }
    }
    return 0;
}

/* calls callback method +0x48 of the table at w+0xac if the table, method and flag bit are set */
static void sb_call(char *p, int flagbit, int key)
{
    void *cb = *(void **)PSLOT(MenuEntry, p, 0xac);

    if ((p[0x5c] & flagbit) && cb != 0 && *(void **)PSLOT(MenuEntry, cb, 0x48) != 0)
        (*(sb_cb_fn *)PSLOT(MenuEntry, cb, 0x48))(cb, 0, key, cb);
}

/* up/down/page keys and mouse clicks on the arrows notify the callback table; always returns 2 */
/* 0x51af50 */
int scrollbar_key_handler(void *w, int a, unsigned short key)
{
    char *p = (char *)w;
    int x = cl_mouse_x, y = cl_mouse_y;

    (void)a;

    switch (key) {
    case 0x0d:
        if (g_gl_dblclick != 0) {
            if (mouse_point_in_packed_rect((short *)(p + 0x94)))
                sb_call(p, 2, 0x4800);
            else if (mouse_point_in_packed_rect((short *)(p + 0x9c)))
                sb_call(p, 4, 0x5000);
        }
        break;
    case 0x4800: sb_call(p, 2, 0x4800); break;
    case 0x4900: sb_call(p, 2, 0x4900); break;
    case 0x5000: sb_call(p, 4, 0x5000); break;
    case 0x5100: sb_call(p, 4, 0x5100); break;
    default:
        return 0;
    }
    mouse_set_position(w, x, y);
    racesnd_play_frontend_sfx(0x25, 0x7f);
    return 2;
}

/* copies x/y/w/h of the widget into the hit rect at +0x26..+0x2c */
/* 0x51b1c0 */
int scrollbar_sync_rects(void *w)
{
    char *p = (char *)w;

    F16(p, 0x28) = F16(p, 0xc);
    F16(p, 0x26) = F16(p, 0xe);
    F16(p, 0x2c) = F16(p, 0x5a);
    F16(p, 0x2a) = F16(p, 0x58);
    return 0;
}
