/* seg058: patchui_*: the patch/update UI (progress dialog and login dialog of the NPSPush patcher).
   A 0x1640-byte "dialog params" block lives at 0x684a28: mode, x, y, width, height, item count,
   focused item, caret, hot item and then up to 20 MenuEntry-sized (0x118) items from 0x684a54.
   The NPSPush library functions are cdecl function pointers in globals. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include "plat_io.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* ---- dialog block (0x684a28) ---- */
#define DLG_ITEM(i)      ((MenuEntry *)((char *)((char *)&DAT_00684a54 + (i) * 0x118)))


typedef int  (*status_cb_fn)(void *);
typedef void (*done_cb_fn)(void);
typedef void (__cdecl *nps_void_fn)(void);
typedef void (__cdecl *nps_int_fn)(int);
typedef void (__cdecl *nps_ptr_fn)(char *);
typedef void (__cdecl *nps_getpath_fn)(char *, int);
typedef int  (__cdecl *nps_getstatus_fn)(unsigned int *, int *);
#define NPS_EnQPatch        ((nps_ptr_fn)p_NPSPush_EnQPatch)
#define NPS_EnQSystemPatch  ((nps_int_fn)p_NPSPush_EnQSystemPatch)
#define NPS_DeQPatch        ((nps_int_fn)p_NPSPush_DeQPatch)
#define NPS_StartUpdates    ((nps_void_fn)p_NPSPush_StartUpdates)
#define NPS_GetUpdateStatus ((nps_getstatus_fn)p_NPSPush_GetUpdateStatus)
#define NPS_GetPath         ((nps_getpath_fn)p_NPSPush_GetPath_PBA)

/* raw field access into a MenuEntry-sized item; the items live in the data block (0x684a54), so their pointer
   words are in the mirror of the block: P32 through PSLOT_DATA (spec R09b) */
#define I16(p, o)  (*(short *)((char *)(p) + (o)))
#define I32(p, o)  (*(int *)((char *)(p) + (o)))
#define P32(p, o)  (*(char **)PSLOT_DATA((char *)(p) + (o)))

/* callback slots of the dialog block, kept in int words of the data block (R09a) */
#define STATUS_CB  (*(status_cb_fn *)&g_status_ptr)
#define DRAW_CB    (*(void **)&g_draw_cb)
#define KEY_CB     (*(void **)&g_key_cb)

#define COL_TEXT   0xff34f9d5u
#define COL_FRAME  0xff120844u
#define COL_EDGE   0xff004bbeu

/* builds " -PID=%u -PKG=\"%s\" -ONEXIT=\"%snfshs.exe /PatchRestart\"" into the restart buffer */
/* 0x466d50 */
void patchui_build_restart_cmdline(void)
{
    char dir[256];
    char *d2;
    int pid;

    strcpy(dir, main_get_dir_string(0));
    dir[strlen(dir) - 1] = '\0';          /* strip the trailing separator */
    NPS_GetPath((&g_patch_path), 0x100);
    d2 = main_get_dir_string(0);
    pid = nfs4_getpid();
    sprintf((&g_restart_cmd), " -PID=%u -PKG=\"%s\" -ONEXIT=\"%snfshs.exe /PatchRestart\"", pid, dir, d2);
}

/* 0x466df0 */
char *patchui_get_restart_cmdline(void)
{
    return (&g_restart_cmd);
}

/* 0x466e00 */
char *patchui_get_patch_path(void)
{
    return (&g_patch_path);
}

/* copies the params, loads the images, builds the dialog for its mode and shows it (callback mode 7) */
/* 0x466e10 */
void patchui_show_dialog(void *params)
{
    bcopy(params, ((char *)&g_dlg_mode), 0x1640);
    /* the params (DlgParams, a buffer of the caller, not in the block) keep their pointers in the block of the type:
       the words of the block that the copy overwrote are cleared in the mirror, then the four callbacks are moved
       there (the caller leaves the item pointers 0; spec R09b) */
    DATA_CLEARED(&g_dlg_mode, 0x1640);
    DRAW_CB = *(void **)PSLOT(DlgParams, params, 0x160c);
    KEY_CB = *(void **)PSLOT(DlgParams, params, 0x1610);
    STATUS_CB = *(status_cb_fn *)PSLOT(DlgParams, params, 0x1614);
    *(done_cb_fn *)&g_done_cb = *(done_cb_fn *)PSLOT(DlgParams, params, 0x1618);
    patchui_load_spinner_images();
    if (g_dlg_mode != 0) {
        if (g_dlg_mode < 2)
            patchui_setup_update_dialog();
        else if (g_dlg_mode == 2)
            patchui_setup_login_dialog();
    }
    g_t_spin = g_ticks;
    g_t_start = g_ticks;
    g_spin_frame = 0;
    ui_show_callback_mode7(DRAW_CB, KEY_CB, patchui_call_update_cb);
}

/* loads one image into a 0x1c-byte record (slot, size fields) */
static void load_image_rec(char *rec, char *name)
{
    unsigned int *img;
    int slot = thrashed_find_or_load_image_ex(name, &img);

    *(short *)rec = (short)slot;
    *(int *)(rec + 4) = img[3] & 0xfff;
    *(int *)(rec + 8) = (img[3] & 0xfffffff) >> 16;
    *(int *)(rec + 0x14) = (int)*(short *)((char *)img + 4);
    *(int *)(rec + 0x18) = (int)*(short *)((char *)img + 6);
}

/* 0x466e90 */
void patchui_load_spinner_images(void)
{
    char name[8];
    int i;

    for (i = 0; i < 16; i++) {
        sprintf(name, "xs%02d", i);
        load_image_rec((&g_spinner_recs) + i * 0x1c, name);
    }
    load_image_rec((&g_spinner_back), "xsbk");
}

/* loads the three button images (normal/hover/highlight) into the item */
/* 0x466fa0 */
void patchui_load_button_images(void *item)
{
    char *it = item;
    unsigned int *img;

    I16(it, 0x6c) = (short)thrashed_find_or_load_image_ex("bk02", &img);
    I16(it, 0x2a) = *(short *)((char *)img + 4);
    I16(it, 0x2c) = *(short *)((char *)img + 6);
    I16(it, 0x6e) = (short)thrashed_find_or_load_image_ex("bk01", &img);
    I16(it, 0x70) = (short)thrashed_find_or_load_image_ex("bk03", &img);
    I16(it, 0x7a) = 0xb;
    I16(it, 0x7c) = 0;
}

/* progress dialog (mode 0/1): label, progress bar, cancel button; queues the NPSPush patches */
/* 0x467020 */
void patchui_setup_update_dialog(void)
{
    char *it;
    char buf[0x208];

    STATUS_CB = patchui_update_status;
    g_dlg_nitems = 0;
    DRAW_CB = (void *)patchui_draw_dialog;
    KEY_CB = (void *)patchui_on_key_update;
    g_dlg_w = 400;
    g_dlg_h = 0x82;
    g_dlg_x = 0x78;
    g_dlg_y = 0xaf;
    g_dlg_focus = -1;
    g_dlg_hot = -1;

    /* item 0: label */
    it = (char *)DLG_ITEM(0);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    strcpy((&DAT_00683628), "...");
    I32(it, 0) = 4;
    I16(it, 0xc) = (short)(g_dlg_x + 0x1e);
    I16(it, 0xe) = (short)(g_dlg_y + 0x28 + (short)(g_dlg_nitems * 0x14));
    P32(it, 0x58) = (&DAT_00683628);
    I16(it, 0x5c) = 0;
    I32(it, 0x6c) = COL_TEXT;
    g_dlg_nitems++;

    /* item 1: progress bar */
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 0x25;
    I16(it, 0x2a) = (short)((g_dlg_w * 3) / 4);
    I16(it, 0x2c) = 7;
    I16(it, 0x28) = (short)((g_dlg_x + (g_dlg_w >> 1)) - (I16(it, 0x2a) >> 1));
    I16(it, 0x26) = (short)(g_dlg_y + 0x28 + (short)(g_dlg_nitems * 0x14));
    I32(it, 0x5c) = 0xff002299;
    I32(it, 0x60) = 0xffffffff;
    I32(it, 0x58) = 0;
    g_dlg_nitems++;

    /* item 2: cancel button */
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 6;
    P32(it, 0x5c) = text_get(0x2fd);
    patchui_load_button_images(it);
    I16(it, 0x28) = (short)((g_dlg_x + (g_dlg_w >> 1)) - (I16(it, 0x2a) >> 1));
    I16(it, 0x26) = (short)(g_dlg_y + g_dlg_h - I16(it, 0x2c) - 8);
    g_dlg_nitems++;

    NPS_DeQPatch(0);
    NPS_EnQSystemPatch(2);
    NPS_EnQSystemPatch(0);
    NPS_EnQSystemPatch(1);
    memset(buf, 0, 0x208);
    strcpy(buf, main_get_dir_string(0));
    strcpy(buf + 0x100, "games/EAS/NFSHS/NFS4");
    NPS_EnQPatch(buf);
    g_start_pending = 1;
}

/* key handler of the progress dialog: Enter/Esc cancel when no update is running */
/* 0x467340 */
int patchui_on_key_update(unsigned int key)
{
    if (g_start_pending == 0 && key > 0xc && (key < 0xe || key == 0x1b)) {
        ui_close();
        NPS_DeQPatch(0);
        return 0;
    }
    return 0;
}

/* per-frame status callback of the progress dialog; bar_item points at the params block, the
   progress percentage is written at bar_item + 0x19c (the bar item's +0x58) */
/* 0x4673b0 */
int patchui_update_status(void *bar_item)
{
    unsigned int total;
    int done;
    int status;
    int timeout = 0x280;

    if (g_start_pending != 0) {
        NPS_StartUpdates();
        g_start_pending = 0;
    }
    status = NPS_GetUpdateStatus(&total, &done);
    switch (status) {
    case 0:
        strcpy((&DAT_00683628), "Initializing...");
        I32(bar_item, 0x19c) = 0;
        break;
    case 1:
        strcpy((&DAT_00683628), "Verifying File Integrity...");
        I32(bar_item, 0x19c) = 0;
        break;
    case 2:
        strcpy((&DAT_00683628), "Checking for updates...");
        I32(bar_item, 0x19c) = 0;
        break;
    case 3:
        sprintf((&DAT_00683628), "Downloading Updates %d/%d...", done, total);
        I32(bar_item, 0x19c) = (int)((unsigned int)(done * 100) / total);
        break;
    case 4:
        strcpy((&DAT_00683628), "Installing Updates...");
        I32(bar_item, 0x19c) = 100;
        break;
    case 5:
        I32(bar_item, 0x19c) = 100;
        NPS_DeQPatch(0);
        (*(done_cb_fn *)&g_done_cb)();
        break;
    case 7:
        g_exit_url_choice = 4;           /* g_ras_entries[0x11] + 0x1c */
        patchui_build_restart_cmdline();
        NPS_DeQPatch(0);
        return 10;
    case 8:
        strcpy((&g_err_buf), text_get(0x2f9));
        g_err_msgptr = (&g_err_buf);
        ui_show_message(1, &g_err_msgptr, timeout, 0, 0);
        break;
    case 9:
        strcpy((&g_err_buf), "Transmission Error, Please retry");
        g_err_msgptr = (&g_err_buf);
        ui_show_message(1, &g_err_msgptr, timeout, 0, 0);
        break;
    case 10:
        strcpy((&g_err_buf), "Disk Full: Please make room and try again");
        g_err_msgptr = (&g_err_buf);
        ui_show_message(1, &g_err_msgptr, timeout, 0, 0);
        break;
    default:
        strcpy((&g_err_buf), "Unknown Error");
        g_err_msgptr = (&g_err_buf);
        ui_show_message(1, &g_err_msgptr, timeout, 0, 0);
        break;
    }
    if (g_lang != 0)
        DAT_00683a28 = 0;
    return 0;
}

/* registered as ui_show_callback_mode7 handler: calls the status callback with the params block */
/* 0x4676a0 */
int patchui_call_update_cb(void)
{
    if (STATUS_CB == 0)
        return 0;
    return STATUS_CB((char *)&g_dlg_mode);
}

/* per-frame draw callback: animates the dialog opening (128 ticks), then draws frame/spinner/items */
/* 0x4676c0 */
void patchui_draw_dialog(void)
{
    float dt = (float)(g_ticks - g_t_start);
    CC_F32 float t;

    if (*(int *)&dt < 0x43000000) {
        t = dt * DAT_0059415c;
        g_open_dx = (int)((float)g_dlg_w * t) - g_dlg_w;
        g_open_dy = (int)((float)g_dlg_h * t) - g_dlg_h;
    } else {
        g_open_dy = 0;
        g_open_dx = 0;
    }
    patchui_draw_frame();
    patchui_draw_spinner();
    if (g_open_dx == 0)
        patchui_draw_items();
}

#define FILL(x, y, w, h, c1, c2, c3, c4) thrashed_fill_rect_gradient_wh((x), (y), (w), (h), (c1), (c2), (c3), (c4))
#define FILL1(x, y, w, h, c) FILL(x, y, w, h, c, c, c, c)

/* dialog background plus the beveled/rounded border strips */
/* 0x467770 */
void patchui_draw_frame(void)
{
    int x = g_dlg_x, y = g_dlg_y;
    int w, h;

    w = g_dlg_w + g_open_dx;
    if (w < 1) w = 1;
    h = g_dlg_h + g_open_dy;
    if (h < 1) h = 1;
    FILL1(x, y, w, h, 0xd8000008u);
    w = w - 5;
    if (w < 1) w = 1;
    FILL1(x, y - 0xf, w, 1, COL_FRAME);
    FILL1(x, y - 0xe, w + 1, 1, COL_FRAME);
    FILL1(x, y - 0xd, w + 2, 1, COL_FRAME);
    FILL1(x, y - 0xc, w + 3, 1, COL_FRAME);
    FILL1(x, y - 0xb, w + 4, 1, COL_FRAME);
    FILL(x, y - 10, w + 5, 5, COL_EDGE, COL_FRAME, COL_FRAME, COL_EDGE);
    FILL1(x, y - 5, w + 5, 5, COL_FRAME);

    x = g_dlg_x;
    y = g_dlg_y;
    h = g_dlg_h - (5 - g_open_dy);
    if (h < 1) h = 1;
    FILL1(x - 0xf, y, 1, h, COL_FRAME);
    FILL1(x - 0xe, y, 1, h + 1, COL_FRAME);
    FILL1(x - 0xd, y, 1, h + 2, COL_FRAME);
    FILL1(x - 0xc, y, 1, h + 3, COL_FRAME);
    FILL1(x - 0xb, y, 1, h + 4, COL_FRAME);
    FILL(x - 10, y, 5, h + 5, COL_EDGE, COL_EDGE, COL_FRAME, COL_FRAME);
    FILL1(x - 5, y, 5, h + 5, COL_FRAME);
}

/* draws the spinner backdrop and the current frame; advances the frame every 16 ticks */
/* 0x467b40 */
void patchui_draw_spinner(void)
{
    int now = g_ticks;
    char *rec = (&g_spinner_back);
    int fr;

    thrashed_draw_image(*(short *)rec,
                        (g_dlg_x - (*(int *)(rec + 0x14) >> 1)) - 7,
                        (g_dlg_y - (*(int *)(rec + 0x18) >> 1)) - 7);
    rec = (&g_spinner_recs) + g_spin_frame * 0x1c;
    thrashed_draw_image(*(short *)rec,
                        (g_dlg_x - (*(int *)(rec + 0x14) >> 1)) - 8,
                        (g_dlg_y - (*(int *)(rec + 0x18) >> 1)) - 8);
    if (g_open_dx == 0 && g_t_spin + 0x10 < now) {
        fr = g_spin_frame + 1;
        g_spin_frame = fr;
        g_spin_frame = fr % 16;
        g_t_spin = now;
        if (g_spin_frame == 0)
            g_t_spin = now + 0x100;
    }
}

/* hit-tests the mouse, then draws each item by kind: 4 label, 6 button, 7 checkbox, 0xe text field,
   0x25 progress bar */
/* 0x467c40 */
void patchui_draw_items(void)
{
    int sel = 0;
    int i;
    MenuEntry *w;
    unsigned int kind;

    g_dlg_hot = patchui_hit_test_items();
    for (i = 0; i < g_dlg_nitems; i++) {
        w = DLG_ITEM(i);
        sel = 0;
        if (g_dlg_focus == i)
            sel = 1;
        kind = *(unsigned int *)w;
        if (kind < 7) {
            if (kind >= 4) {
                if (kind == 4) {
                    if (*P32(w, 0x58) != '\0')
                        fewid_label_draw(w);
                } else if (kind == 6) {
                    patchui_draw_button(w, g_dlg_hot == i);
                    if (sel)
                        g_dlg_focus = g_dlg_hot;
                }
            }
        } else if (kind == 7) {
            patchui_draw_checkbox(w, sel);
        } else if (kind > 0xd) {
            if (kind == 0xe)
                patchui_draw_textfield(w, sel, I32(w, 8) & 0x80);
            else if (kind == 0x25)
                patchui_draw_progress_bar(w);
        }
    }
}

/* fills width*pct/100 of the bar (pct at +0x58, colour +0x5c), then a 1px outline in colour +0x60 */
/* 0x467d80 */
void patchui_draw_progress_bar(void *item)
{
    char *it = item;
    int x = I16(it, 0x28);
    int y = I16(it, 0x26);
    int w = I16(it, 0x2a);
    int h = I16(it, 0x2c);
    int fillw = (w * I32(it, 0x58)) / 100;
    unsigned int c = *(unsigned int *)(it + 0x5c);

    FILL1(x, y, fillw, h, c);
    c = *(unsigned int *)(it + 0x60);
    FILL1(x - 1, y - 1, w + 2, 1, c);
    FILL1(x - 1, y + h, w + 2, 1, c);
    FILL1(x - 1, y, 1, h, c);
    FILL1(x + w, y, 1, h, c);
}

/* normal/hover button image, pulsing highlight image and the aligned label */
/* 0x467ee0 */
void patchui_draw_button(void *item, int hot)
{
    char *it = item;
    int x = I16(it, 0x28);
    int y = I16(it, 0x26);
    unsigned int tint = 0xffffffffu;
    unsigned int pc;

    if (hot == 0) {
        if (I16(it, 0x6c) != 0)
            thrashed_draw_image_tinted(I16(it, 0x6c), x, y, tint);
    } else if (I16(it, 0x6e) != 0) {
        thrashed_draw_image_tinted(I16(it, 0x6e), x, y, tint);
    }
    if (I16(it, 0x70) != 0 && hot != 0) {
        if (fewid_trans_is_idle() != 0 && (g_render_flags & 1) == 0) {
            pc = fewid_pulse_color(0xff);
            fewid_pulse_tick();
            thrashed_draw_image_tinted(I16(it, 0x70), x - 4, y - 5, pc);
        }
    }
    x += I16(it, 0x7a);
    y += I16(it, 0x7c);
    if (hot != 0)
        fe_draw_text_aligned((unsigned char *)P32(it, 0x5c), x, y, 0, 3, 0xffffffffu);
    else
        fe_draw_text_aligned((unsigned char *)P32(it, 0x5c), x, y, 0, 3, COL_TEXT);
}

/* text field: optional label, beveled box, scrolled text, blinking caret; password fields are drawn
   as '*' by overwriting the string temporarily */
/* 0x468010 */
int patchui_draw_textfield(void *item, int hot, int is_password)
{
    char *it = item;
    char saved[128];
    unsigned int color = COL_TEXT;
    unsigned int start = 0;
    unsigned int idx;
    int x, y, lw = 0, tw, boxw, half, t2, w2;

    if (hot != 0)
        color = 0xffffe440u;
    if (is_password != 0) {
        strcpy(saved, P32(it, 0x60));
        for (idx = 0; strlen(saved) > idx; idx++)
            P32(it, 0x60)[idx] = '*';
    }
    color |= 0xff000000u;
    y = I16(it, 0xe);
    x = I16(it, 0xc);
    fe_text_select_font(0);
    if (P32(it, 0x58) != 0) {
        lw = (short)fe_text_width(P32(it, 0x58), 0);
        fe_draw_text_aligned((unsigned char *)P32(it, 0x58), x, y, 0, 0, color);
        x += (short)(lw + 10);
    }
    if (g_fe_alt_render_mode == 0)
        thrashed_draw_beveled_rect(x - 1, y - 1, I16(it, 0x68) + 1, 0x14, 0x20, 0x20, 0x20, 0x20);
    tw = (short)fe_text_width(P32(it, 0x60), 0);
    boxw = I16(it, 0x68);
    half = boxw / 2;
    if (tw + 0x1b > boxw) {
        t2 = (short)fe_text_width("W", 0);
        start = (unsigned int)(((tw + 0x1b) - half) / t2);
        if (strlen(P32(it, 0x60)) - 1 < start)
            start = strlen(P32(it, 0x60)) - 1;
    } else {
        x += (half + 1) - tw / 2;
    }
    if (P32(it, 0x60) != 0) {
        if (hot != 0) {
            w2 = (short)fe_text_width(P32(it, 0x64) + start, 0);
            fe_draw_text_aligned((unsigned char *)(P32(it, 0x64) + start), x, y, 0, 0, color);
            I16(it, 0x5e) = (short)((I16(it, 0x5e) + 1) % 0x1e);
            if (I16(it, 0x5e) < 0xf) {
                if (g_fe_alt_render_mode != 0)
                    fe_draw_text_aligned((unsigned char *)"_", x + w2, y, 0, 0, color);
                else
                    FILL1(x + w2, y + 0xd, 7, 1, 0xffffffffu);
            }
        } else {
            fe_draw_text_aligned((unsigned char *)(P32(it, 0x60) + start), x, y, 0, 0, color);
        }
    }
    if (g_fe_alt_render_mode == 0)
        screen_set_clip_rect(0, 0, 0x280, 0x1e0);
    if (is_password != 0)
        strcpy(P32(it, 0x60), saved);
    return 0;
}

/* checkbox: label, 11x10 box and the check mark when the value (+0x5c) is set */
/* 0x468360 */
int patchui_draw_checkbox(void *item, int hot)
{
    char *it = item;
    unsigned int c1, c2 = 0xffffffffu;
    int off = 0;
    short x = I16(it, 0xc);
    short y = I16(it, 0xe);
    char mark[8];

    if (hot != 0)
        c1 = 0xffffffffu;
    else
        c1 = COL_TEXT;
    if (*(char *)(it + 0x5e) != 0) {
        fe_draw_text_aligned((unsigned char *)P32(it, 0x58), x, y, 0, 0, c1);
        off = (short)fe_text_width(P32(it, 0x58), 0) + 10;
        thrashed_fill_rect_with_outline(x + off, y + 5, 0xb, 10);
    } else {
        fe_draw_text_aligned((unsigned char *)P32(it, 0x58), x + 0x16, y, 0, 0, c1);
        thrashed_fill_rect_with_outline(x + 2, y + 5, 0xb, 10);
    }
    if (I16(it, 0x5c) != 0) {
        strcpy(mark, "x");
        fe_draw_text_aligned((unsigned char *)mark, off + x + 4, y + 1, 0, 0, c2);
    }
    return 0;
}

/* sets the text of the item being built (index = count) and sizes its box (+0x68) from 'W'/'_' widths */
/* 0x4684a0 */
void patchui_init_field_text(unsigned char *text, int maxlen, int filter)
{
    char *it = (char *)DLG_ITEM(g_dlg_nitems);
    int m;
    CC_F32 float f;
    short w1, w2;

    if (ui_string_allowed_for_filter(text, filter) != 0)
        strncpy(P32(it, 0x60), (char *)text, maxlen);
    m = maxlen > 0 ? maxlen : 0xff;
    fe_text_select_font(0);
    w1 = (short)fe_text_width("W", 0);
    f = (float)w1 * (float)m;
    w2 = (short)fe_text_width("_", 0);
    I16(it, 0x68) = (short)(int)((float)w2 + f + DAT_0059416c);
    if (I16(it, 0x68) > 0xf0)
        I16(it, 0x68) = 0xf0;
}

/* moves the mouse to the centre of the item's hit rectangle */
/* 0x468580 */
void patchui_warp_mouse_to_item(int idx)
{
    char *r;

    if (idx >= 0 && idx < g_dlg_nitems) {
        r = (char *)DLG_ITEM(idx) + 0x26;
        cl_mouse_x = I16(r, 2) + I16(r, 4) / 2;
        cl_mouse_y = I16(r, 0) + I16(r, 6) / 2;
        mouse_set_position(0, cl_mouse_x, cl_mouse_y);
    }
}

/* index of the item under the mouse, or -1 */
/* 0x468620 */
int patchui_hit_test_items(void)
{
    int i;

    for (i = 0; i < g_dlg_nitems; i++) {
        if (mouse_point_in_packed_rect((short *)((char *)DLG_ITEM(i) + 0x26)) != 0)
            return i;
    }
    return -1;
}

/* login dialog (mode 2): user field, password field, "Save Password" checkbox, two buttons */
/* 0x468680 */
void patchui_setup_login_dialog(void)
{
    char *it;

    STATUS_CB = 0;
    memset((&DAT_00683628), 0, 0x1400);
    g_dlg_nitems = 0;
    DRAW_CB = (void *)patchui_draw_dialog;
    KEY_CB = (void *)patchui_on_key_login;
    g_dlg_focus = -1;
    g_dlg_w = 0x118;
    g_dlg_h = 0x96;
    g_dlg_x = 0xb4;
    g_dlg_y = 0xa5;

    /* 0: label (user) */
    it = (char *)DLG_ITEM(0);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 4;
    I16(it, 0xc) = (short)(g_dlg_x + 0x14);
    I16(it, 0xe) = (short)(g_dlg_y + 0x14 + (short)(g_dlg_nitems * 0x14));
    P32(it, 0x58) = text_get(0x1e);
    I16(it, 0x5c) = 0;
    I32(it, 0x6c) = COL_TEXT;

    /* 1: user text field */
    g_dlg_nitems++;
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 0xe;
    P32(it, 0x60) = (&DAT_00683628);
    P32(it, 0x64) = (&DAT_00683628);
    patchui_init_field_text(((unsigned char *)&DAT_007c3c1c), 0x1f, 1);
    I16(it, 0x2a) = I16(it, 0x68);
    I16(it, 0x2c) = 0x14;
    I16(it, 0xc) = (short)((g_dlg_x + (g_dlg_w >> 1)) - (I16(it, 0x2a) >> 1));
    I16(it, 0xe) = (short)(g_dlg_y + 0x14 + (short)(g_dlg_nitems * 0x14));
    I16(it, 0x28) = I16(it, 0xc);
    I16(it, 0x26) = I16(it, 0xe);

    /* 2: label (password) */
    g_dlg_nitems++;
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 4;
    I16(it, 0xc) = (short)(g_dlg_x + 0x14);
    I16(it, 0xe) = (short)(g_dlg_y + 0x14 + (short)(g_dlg_nitems * 0x14));
    P32(it, 0x58) = text_get(0x1c);
    I16(it, 0x5c) = 0;
    I32(it, 0x6c) = COL_TEXT;

    /* 3: password text field (flag 0x80 = show '*') */
    g_dlg_nitems++;
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 0xe;
    I32(it, 8) = 0x80;
    P32(it, 0x60) = &DAT_00683728;
    P32(it, 0x64) = &DAT_00683728;
    patchui_init_field_text(((unsigned char *)&g_password), 7, 2);
    I16(it, 0x2a) = I16(it, 0x68);
    I16(it, 0x2c) = 0x14;
    I16(it, 0xc) = (short)((g_dlg_x + (g_dlg_w >> 1)) - (I16(it, 0x2a) >> 1));
    I16(it, 0xe) = (short)(g_dlg_y + 0x14 + (short)(g_dlg_nitems * 0x14));
    I16(it, 0x28) = I16(it, 0xc);
    I16(it, 0x26) = I16(it, 0xe);

    /* 4: "Save Password" checkbox */
    g_dlg_nitems++;
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    strcpy(&DAT_00683828, " Save Password");
    I32(it, 0) = 7;
    I16(it, 0xc) = (short)(g_dlg_x + 0x14);
    I16(it, 0xe) = (short)(g_dlg_y + 0x14 + (short)(g_dlg_nitems * 0x14));
    I16(it, 0x2a) = 0x10;
    I16(it, 0x2c) = 0x10;
    I16(it, 0x28) = (short)(g_dlg_x + 0x14);
    I16(it, 0x26) = (short)(g_dlg_y + 0x14 + (short)(g_dlg_nitems * 0x14));
    P32(it, 0x58) = &DAT_00683828;
    I16(it, 0x5c) = (DAT_00683728 != 0) ? 1 : 0;

    /* 5: button (text 0x32e, result 1) */
    g_dlg_nitems++;
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 6;
    P32(it, 0x5c) = text_get(0x32e);
    I16(it, 0x72) = 1;
    patchui_load_button_images(it);
    I16(it, 0x28) = (short)(g_dlg_x + 10);
    I16(it, 0x26) = (short)(g_dlg_y + g_dlg_h - I16(it, 0x2c) - 8);

    /* 6: button (text 0x2fd, result 3) */
    g_dlg_nitems++;
    it = (char *)DLG_ITEM(g_dlg_nitems);
    memclear(it, 0x118); DATA_CLEARED(it, 0x118);   /* item of the block: its pointer words too */
    I32(it, 0) = 6;
    P32(it, 0x5c) = text_get(0x2fd);
    I16(it, 0x72) = 0;
    patchui_load_button_images(it);
    I16(it, 0x28) = (short)((g_dlg_x + g_dlg_w) - (I16(it, 0x2a) + 10));
    I16(it, 0x26) = (short)(g_dlg_y + g_dlg_h - I16(it, 0x2c) - 8);
    g_dlg_nitems++;
}

/* key handler of the login dialog; returns 1 (OK button) or 3 (cancel button) on Enter over a button */
/* 0x468bd0 */
int patchui_on_key_login(unsigned int key)
{
    char *it = NULL;
    int ret = 0;
    int cnt = 0;
    int max;
    unsigned int kind;

    if (g_dlg_focus >= 0)
        it = (char *)DLG_ITEM(g_dlg_focus);

    if (key == 0x1b) {
        g_dlg_focus = -1;
    } else if (key < 0x1b ? (key == 8 || key == 9 || key == 0xd) :
               (key == 0x4b00 || key == 0x4d00 || key == 0x5300)) {
        if (key == 8) {                                   /* backspace */
            if (it != NULL && I32(it, 0) == 0xe && g_dlg_caret > 0) {
                g_dlg_caret--;
                P32(it, 0x60)[g_dlg_caret] = '\0';
            }
        } else if (key == 0xd) {                          /* enter */
            if (g_dlg_hot >= 0) {
                it = (char *)DLG_ITEM(g_dlg_hot);
                kind = *(unsigned int *)it;
                if (kind < 7) {
                    if (kind == 6) {
                        ret = (I16(it, 0x72) == 0) ? 3 : 1;
                        g_dlg_focus = g_dlg_hot;
                    }
                    g_ui_input_fresh = 0;
                    return ret;
                }
                if (kind < 8) {                           /* checkbox: toggle */
                    I16(it, 0x5c) = (I16(it, 0x5c) == 0) ? 1 : 0;
                    g_ui_input_fresh = 0;
                    return 0;
                }
                if (kind != 0xe) {
                    g_ui_input_fresh = 0;
                    return 0;
                }
                if (g_dlg_hot != g_dlg_focus)
                    g_dlg_caret = strlen(P32(it, 0x60));
            }
            g_dlg_focus = g_dlg_hot;
        } else if (key == 0x5300) {                       /* delete: clear the field */
            if (it != NULL && I32(it, 0) == 0xe) {
                memset(P32(it, 0x60), 0, 0x100);
                g_dlg_caret = 0;
            }
        } else {                                          /* tab / right / left: move focus */
            if (key == 0x4b00) {
                do {
                    g_dlg_focus--;
                    cnt++;
                    if (g_dlg_focus < 0)
                        g_dlg_focus = g_dlg_nitems - 1;
                    it = (char *)DLG_ITEM(g_dlg_focus);
                } while (I32(it, 0) == 4 && cnt < g_dlg_nitems);
            } else {
                do {
                    g_dlg_focus++;
                    cnt++;
                    if (g_dlg_nitems - 1 < g_dlg_focus)
                        g_dlg_focus = 0;
                    it = (char *)DLG_ITEM(g_dlg_focus);
                } while (I32(it, 0) == 4 && cnt < g_dlg_nitems);
            }
            if (I32(it, 0) == 0xe)
                g_dlg_caret = strlen(P32(it, 0x60));
            if (I32(it, 0) == 6 || I32(it, 0) == 7)
                patchui_warp_mouse_to_item(g_dlg_focus);
        }
    } else if (it != NULL && I32(it, 0) == 0xe) {         /* printable character */
        max = (g_dlg_focus == 1) ? 0x1f : 7;
        if (g_dlg_caret < max && ui_char_allowed_for_filter(key & 0xff, 1) != 0) {
            if (g_ui_input_fresh != 0) {
                memset(P32(it, 0x60), 0, 0x100);
                g_dlg_caret = 0;
            }
            P32(it, 0x60)[g_dlg_caret] = (char)key;
            g_dlg_caret++;
        }
    }
    g_ui_input_fresh = 0;
    return ret;
}

/* address of the idx-th 256-byte text buffer */
/* 0x469030 */
char *patchui_get_field_text(int idx)
{
    return (&DAT_00683628) + idx * 0x100;
}

/* value (+0x5c) of the n-th checkbox item */
/* 0x469050 */
int patchui_get_checkbox_value(int n)
{
    int seen = 0;
    int i;

    for (i = 0; i < g_dlg_nitems; i++) {
        if (*(int *)DLG_ITEM(i) == 7) {
            if (n == seen)
                return I16(DLG_ITEM(i), 0x5c);
            seen++;
        }
    }
    return 0;
}
