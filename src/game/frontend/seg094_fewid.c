/* seg094: front-end widgets (fewid_*): slot transition animation, panels, labels, images, buttons,
   drop-downs, check boxes and lists of the .mnu screens. Widgets are MenuEntry records (raw
   offsets below; fields written/read as shorts at odd-looking offsets are the original layout). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

#define W16(w, off)  (*(short *)((char *)(w) + (off)))
#define WU16(w, off) (*(unsigned short *)((char *)(w) + (off)))
#define W32(w, off)  (*(int *)((char *)(w) + (off)))
#define WU32(w, off) (*(unsigned int *)((char *)(w) + (off)))
#define WPTR(w, off) (*(char **)PSLOT(MenuEntry, w, off))   /* pointer slot of a menu entry (R09b) */
/* callback slot of an entry (pointer slot of a menu entry, R09b) */
#define WFN(w, off)  (*(void **)PSLOT(MenuEntry, w, off))
/* clamp v into [0, n-1] (the original's inline pattern; an empty list gives -1) */
#define CLAMP0(v, n) (((v) < 0) ? 0 : (((n) - 1 < (v)) ? (n) - 1 : (v)))


/* 0x4a9fd0 */
void fewid_trans_set_enter(void)
{
    g_trans_state = 2;
}

/* 0x4a9fe0 */
void fewid_trans_set_leave(void)
{
    g_trans_state = 1;
}

/* 0x4a9ff0 */
void fewid_trans_set_idle(void)
{
    g_trans_state = 0;
}

/* 0x4aa000 */
void fewid_trans_set_hidden(void)
{
    g_trans_state = 3;
}

/* 0x4aa010 */
int fewid_trans_is_enter(void)
{
    return g_trans_state == 2;
}

/* 0x4aa030 */
int fewid_trans_is_leave(void)
{
    return g_trans_state == 1;
}

/* 0x4aa050 */
int fewid_trans_is_idle(void)
{
    return g_trans_state == 0;
}

/* 0x4aa070 */
int fewid_trans_is_hidden(void)
{
    return g_trans_state == 3;
}

/* icon/name string of an entry by kind: 6 -> +0x60, 8 -> +0xb0, 0xc on "maincr" -> "Cr_Circ" */
/* 0x4aa090 */
char *fewid_get_entry_icon_name(MenuEntry *entry)
{
    unsigned int kind = entry->hdr.kind;
    MenuScreen *scr;

    if (kind < 8) {
        if (kind == 6)
            return WPTR(entry, 0x60);
        return 0;
    }
    if (kind < 9)
        return WPTR(entry, 0xb0);
    if (kind == 0xc) {
        scr = menu_get_current_screen();
        if (nfs4_stricmp(scr->name, "maincr") == 0)
            return &DAT_0059814f;   /* "Cr_Circ" (original address) */
    }
    return 0;
}

/* start of the enter animation: 11 slots below the screen. Returns the last loop index (10). */
/* 0x4aa110 */
int fewid_trans_begin_enter(void)
{
    int i;

    fewid_trans_set_enter();
    for (i = 0; i < 11; i++)
        (&g_anchor_y)[i] = (short)(i * 0x28 + 0x1c2);
    return i - 1;
}

/* per-frame slot animation; returns 1 while something still moves */
/* 0x4aa150 */
int fewid_trans_update(void)
{
    int i, moved = 0, dt, now, oy, ox;

    if (fewid_trans_is_idle())
        return 0;
    now = g_ticks;
    dt = (now - g_trans_time) * 5;
    if (dt < 2)
        dt = 2;
    if (dt > 0x28)
        dt = 0x28;
    g_trans_time = now;
    if (fewid_trans_is_leave()) {
        for (i = 0; i < 11; i++) {
            if ((&g_anchor_y)[i] > 0x5a) {
                (&g_anchor_y)[i] = (short)((&g_anchor_y)[i] - dt);
                if ((&g_anchor_y)[i] < 0x5a)
                    (&g_anchor_y)[i] = 0x5a;
                (&g_anchor_x)[i] = (short)fewid_calc_slot_x((&g_anchor_y)[i]);
                moved = 1;
            }
        }
        if (moved == 0) {
            fewid_trans_set_hidden();
            return 0;
        }
    } else if (fewid_trans_is_enter()) {
        for (i = 0; i < 11; i++) {
            if ((&g_anchor_y)[i] > i * 0x1e + 0x82) {
                oy = (&g_anchor_y)[i];
                ox = (&g_anchor_x)[i];
                (&g_anchor_y)[i] = (short)((&g_anchor_y)[i] - dt);
                if ((&g_anchor_y)[i] < i * 0x1e + 0x82)
                    (&g_anchor_y)[i] = (short)(i * 0x1e + 0x82);
                (&g_anchor_x)[i] = (short)fewid_calc_slot_x((&g_anchor_y)[i]);
                if ((&g_anchor_y)[i] != oy || (&g_anchor_x)[i] != ox)
                    moved = 1;
            }
        }
        if (moved == 0)
            fewid_trans_set_idle();
    }
    return moved;
}

/* alpha (1..255) of a slot at height y while sliding; hidden -> 1, idle -> 255 */
/* 0x4aa380 */
int fewid_calc_slot_alpha(int y)
{
    int a, t, s;

    if (fewid_trans_is_hidden())
        return 1;
    if (fewid_trans_is_idle())
        return 0xff;
    if (y < 0x1af) {
        if (y > 0x81) {
            a = 0xff;
            goto tail;
        }
        if (y < 0x5b) {
            a = 1;
            goto tail;
        }
        t = 0x82 - y;
    } else {
        t = y;
        if (y > 0x1d6)
            t = 0x1d6;
        t = t - 0x1ae;
    }
    a = 0x100 - (t * 0xff) / 0x28;
tail:
    s = (&g_anchor_y)[10];
    if (s < 0x1cc) {
        if (s < 0x82)
            a = 0;
        else
            a = (a * (s - 0x82)) / 0x14a;
    } else {
        s = (&g_anchor_y)[0];
        if (s > 0x82) {
            if (s < 0x1d7)
                a = (a * (0x1d6 - s)) / 0x154;
            else
                a = 0;
        }
    }
    if (a == 0)
        a = 1;
    return a;
}

/* slot height y -> slot x offset (piecewise); garage-like screens give a constant 13 */
/* 0x4aa4c0 */
int fewid_calc_slot_x(int y)
{
    char *name = menu_get_current_screen_name();

    if (nfs4_stricmp(name, "Cr_garag") == 0)
        return 0xd;
    if (nfs4_stricmp(name, "repair1") == 0)
        return 0xd;
    if (nfs4_stricmp(name, "Cr_show") == 0)
        return 0xd;
    if (nfs4_stricmp(name, "Cr_upgrd") == 0)
        return 0xd;
    if (y < 0x86)
        return 6;
    if (y < 0x8e)
        return 5;
    if (y < 0x9c)
        return 4;
    if (y < 0xc3)
        return 3;
    if (y < 0xd7)
        return 4;
    if (y < 0xe5)
        return 5;
    if (y < 0x12a)
        return (y * 8 - 0x728) / 0x44 + 5;
    if (y < 0x167)
        return ((y - 0x12a) * 0xb) / 0x3d + 0xd;
    return ((y - 0x168) * 0x1e) / 0x77 + 0x18;
}

#define ENT_FLAGB(name, op) do { \
        MenuEntry *e_ = ui_find_entry_by_name(screen, name); \
        if (e_ != 0) *(unsigned char *)&e_->hdr.flags = (unsigned char)(*(unsigned char *)&e_->hdr.flags op); \
    } while (0)

/* enables/disables the driving-assist option entries according to the race mode */
/* 0x4aa640 */
int fewid_set_assist_entries_flags(MenuScreen *screen)
{
    if (g_trackmode == 3 && g_conntype == 0) {
        ENT_FLAGB("copassist1", & 0x7e);
        ENT_FLAGB("copassist2", & 0x7e);
        ENT_FLAGB("braking1", | 1);
        ENT_FLAGB("braking2", | 0x81);
        ENT_FLAGB("collision1", | 1);
        ENT_FLAGB("collision2", | 0x81);
        ENT_FLAGB("traction1", | 1);
        ENT_FLAGB("traction2", | 0x81);
    } else if (g_trackmode == 1 || g_trackmode == 2) {
        ENT_FLAGB("copassist1", | 1);
        ENT_FLAGB("copassist2", | 0x81);
        ENT_FLAGB("braking1", | 1);
        ENT_FLAGB("braking2", | 0x81);
        ENT_FLAGB("collision1", | 1);
        ENT_FLAGB("collision2", | 0x81);
        ENT_FLAGB("traction1", | 1);
        ENT_FLAGB("traction2", | 0x81);
    } else {
        ENT_FLAGB("copassist1", | 1);
        ENT_FLAGB("copassist2", | 0x81);
        ENT_FLAGB("braking1", & 0x7e);
        ENT_FLAGB("braking2", & 0x7e);
        ENT_FLAGB("collision1", & 0x7e);
        ENT_FLAGB("collision2", & 0x7e);
        ENT_FLAGB("traction1", & 0x7e);
        ENT_FLAGB("traction2", & 0x7e);
    }
    return 0;
}

/* panel backdrop by style (+0x74); optional callback at +0x70 when something was drawn */
/* 0x4aa970 */
int fewid_panel_draw(MenuEntry *w)
{
    int drawn = 0;
    int x, y;

    switch (W16(w, 0x74)) {
    case 0:
        thrashed_fill_rect_gradient_wh(w->hdr.x, w->hdr.y, W16(w, 0x68), W16(w, 0x6a),
                                       WU32(w, 0x58), WU32(w, 0x5c), WU32(w, 0x60), WU32(w, 0x64));
        drawn = 1;
        break;
    case 2:
        if (fewid_trans_is_idle() && menu_is_editing_text() == 0) {
            thrashed_draw_beveled_rect(w->hdr.x, w->hdr.y, W16(w, 0x68), W16(w, 0x6a),
                                       0xa0000060, 0xa0000050, 0xd0000020, 0xd0000010);
            drawn = 1;
        }
        break;
    case 4:
        if ((g_render_flags & 1) != 0)
            ((void (*)(void))p_THRASH_clearwindow)();
        drawn = 1;
        break;
    case 3:
        drawn = 1;
        break;
    case 5:
        if (fewid_trans_is_idle() == 0 || ui_is_active() != 0)
            break;
        /* fall through */
    case 1:
        thrashed_fill_rect_gradient_wh(w->hdr.x, w->hdr.y, W16(w, 0x68), W16(w, 0x6c),
                                       WU32(w, 0x58), WU32(w, 0x5c), WU32(w, 0x60), WU32(w, 0x64));
        thrashed_fill_rect_gradient_wh(w->hdr.x, w->hdr.y, W16(w, 0x6c), W16(w, 0x6a),
                                       WU32(w, 0x58), WU32(w, 0x5c), WU32(w, 0x60), WU32(w, 0x64));
        y = W16(w, 0x6c);
        thrashed_fill_rect_gradient_wh(w->hdr.x, (w->hdr.y + W16(w, 0x6a)) - y, W16(w, 0x68), y,
                                       WU32(w, 0x58), WU32(w, 0x5c), WU32(w, 0x60), WU32(w, 0x64));
        x = W16(w, 0x6c);
        thrashed_fill_rect_gradient_wh((W16(w, 0x68) + w->hdr.x) - x, w->hdr.y, x, W16(w, 0x6a),
                                       WU32(w, 0x58), WU32(w, 0x5c), WU32(w, 0x60), WU32(w, 0x64));
        drawn = 1;
    }
    if (drawn && WFN(w, 0x70) != 0)
        ((void (*)(MenuEntry *, MenuEntry *))WFN(w, 0x70))(w, w);   /* the original passes w twice (EAX = EDX = w) */
    return 0;
}

/* 0x4aabf0 */
int fewid_stub_ret0_4aabf0(void)
{
    return 0;
}

/* 0x4aac20 */
MenuEntry *fewid_stub_ret_arg_4aac20(MenuEntry *w)
{
    return w;
}

/* 0x4aac40 */
MenuEntry *fewid_stub_ret_arg_4aac40(MenuEntry *w)
{
    return w;
}

#define TEXT58 ((unsigned char *)WPTR(w, 0x58))
#define F70_NZ ((WU32(w, 0x70) & 0x7fffffff) != 0)

/* text label: color by +0x6c, optional fade-in, shadowed text in the normal renderer */
/* 0x4aac80 */
int fewid_label_draw(MenuEntry *w)
{
    unsigned int shadow, color, rgb;
    int x, y, align, show, dt, now;
    int *idxp;
    void *list;
    int alpha;
    CC_F32 float v;

    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    shadow = 0xff000000;
    if (W16(w, 0x60) == 3) {
        if (fewid_trans_is_idle() == 0)
            return 0;
        if (menu_is_editing_text() != 0)
            shadow = 0x66000000;
        w->hdr.x = (short)((&g_anchor_x)[W16(w, 0x62)] + 0x48);
        w->hdr.y = (short)((&g_anchor_y)[W16(w, 0x62)] + 0xd);
    }
    switch (W32(w, 0x6c)) {
    case 0: color = 0xff0b5bc8; break;
    case 1: color = 0xff34f9d5; break;
    case 2: color = 0xffd59428; break;
    case 3: color = 0xff5abeff; break;
    case 4: color = 0xffffffff; break;
    case 5: color = 0xff004a96; break;
    case 6: color = 0xff1a7c6b; break;
    case 7: color = 0xffffe440; break;
    default: color = WU32(w, 0x6c);
    }
    if (g_quit_type != 0 && (w->hdr.enable_for_demo & 1) == 0)
        *(unsigned char *)&w->hdr.flags |= 1;
    if ((w->hdr.flags & 1) != 0)
        color = 0xff908080;
    rgb = color & 0xffffff;
    color = shadow | rgb;
    x = w->hdr.x;
    y = w->hdr.y;
    if (PFIELD(MenuEntryHeader, &w->hdr, listname) != 0 && *PFIELD(MenuEntryHeader, &w->hdr, listname) != '\0') {
        list = ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
        if (list != 0)
            WPTR(w, 0x58) = text_get((int)*(short *)((char *)list + *idxp * 2));
    }
    if (WU16(w, 0x60) == 0)
        align = 0;
    else if (WU16(w, 0x60) < 2)
        align = 4;
    else if (WU16(w, 0x60) == 2)
        align = 5;
    else
        align = 0;
    if (W16(w, 0x5c) == 1) {
        if (g_fe_alt_render_mode == 0) {
            fe_text_select_font(1);
            if (W16(w, 0x5e) != 0)
                fe_text_set_param1(0.3f);
            if (!F70_NZ)
                v = 1.0f;
            else
                v = *(float *)((char *)w + 0x70);
            fe_text_set_params23(v);
            if ((g_render_flags & 8) != 0 || (g_render_flags & 1) != 0)
                W16(w, 0x66) = 1000;
            if (W16(w, 0x66) < 1000 && (W32(w, 0x70) == 0x3f800000 || !F70_NZ)) {
                now = g_ticks;
                dt = now - W32(w, 0x68);
                if (dt < 2)
                    dt = 2;
                if (dt > 10)
                    dt = 10;
                W32(w, 0x68) = now;
                if (fefx_transition_done() != 0)
                    W16(w, 0x66) = (short)(W16(w, 0x66) + (short)(dt / 2));
                show = W16(w, 0x66);
            } else {
                show = 1000;
            }
            if (rgb == 0xffffff) {
                if (show == 1000) {
                    fe_draw_text_aligned(TEXT58, x - 2, y + 2, 1, align, 8);
                    fe_draw_text_aligned(TEXT58, x - 1, y + 1, 1, align, 8);
                }
                if (fefx_transition_done() != 0)
                    fe_draw_text_fade_in(TEXT58, x, y, show, 0xffffff, 0x82ffc4);
            } else {
                fe_draw_text_aligned(TEXT58, x - 2, y + 2, 1, align, 0xff000008);
                fe_draw_text_aligned(TEXT58, x - 1, y + 1, 1, align, 0xff000008);
                fe_draw_text_aligned(TEXT58, x, y, 1, align, rgb | 0xff000000);
            }
            if (F70_NZ)
                fe_text_set_params23(1.0f);
        } else {
            fe_text_select_font(0);
            if (W16(w, 0x5e) != 0)
                fe_text_set_param1(0.3f);
            font_save_scale();
            fe_text_set_params23(1.0f);
            if (!F70_NZ) {
                fe_draw_text_aligned(TEXT58, x, y, 0, align, color);
            } else {
                fe_text_set_color(color | 0xff000000);
                fe_text_draw(TEXT58, x + 2, y + 2);
            }
            font_restore_scale();
        }
    } else {
        unsigned char *text = TEXT58;

        if (g_fe_alt_render_mode != 0 && ui_is_active() != 0)
            return 0;
        if (fewid_trans_is_idle() == 0 && ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "audiotestText") != 0) {
            alpha = fewid_calc_slot_alpha((&g_anchor_y)[4]);
            color = rgb + alpha * 0x1000000;
            if (alpha < 10)
                return 0;
        }
        fe_text_select_font(0);
        if (W16(w, 0x5e) != 0)
            fe_text_set_param1(0.3f);
        if (F70_NZ)
            fe_text_set_params23(*(float *)((char *)w + 0x70));
        fe_draw_text_aligned(text, x, y, 0, align, color);
        if (F70_NZ)
            fe_text_set_params23(1.0f);
    }
    if (W16(w, 0x5e) != 0)
        fe_text_set_param1(0.0f);
    W16(w, 0x64) = 0;
    return 0;
}

/* label hit rect: at (x,y), height 29, width of the text */
/* 0x4ab210 */
int fewid_label_layout(MenuEntry *w)
{
    w->hdr.rect_x = w->hdr.x;
    w->hdr.rect_y = w->hdr.y;
    w->hdr.rect_h = 0x1d;
    w->hdr.rect_w = (short)fe_text_width(WPTR(w, 0x58), 0);
    return 0;
}

/* 0x4ab260 */
MenuEntry *fewid_stub_ret_arg_4ab260(MenuEntry *w)
{
    return w;
}

/* image widget flags: no bevel; tinted unless DAT_00729398 == 9 */
/* 0x4ab280 */
void fewid_image_init_flags(MenuEntry *w)
{
    int mode = g_menu_result;

    W16(w, 0x66) = 0;
    if (mode != 9)
        W16(w, 0x64) = 1;
}

/* draws the widget image (slot at +0x60), optionally with a bevel behind and tinted */
/* 0x4ab2c0 */
int fewid_image_draw(MenuEntry *w)
{
    short sz[4];

    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "glow") != 0)
        return evdesc_draw();
    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "nfslogo") != 0) {
        fefx_transition_draw(w);
        return 0;
    }
    if (W16(w, 0x66) != 0) {
        thrashed_get_image_size(W16(w, 0x60), &sz[0], &sz[2]);
        if (sz[0] == 0)
            *(int *)&sz[0] = 0x20;
        if (sz[2] == 0)
            *(int *)&sz[2] = 0x20;
        thrashed_draw_beveled_rect(w->hdr.x, w->hdr.y, sz[0], sz[2],
                                   0xa0000060, 0xa0000050, 0xd0000020, 0xd0000010);
    }
    if (W16(w, 0x64) != 0) {
        thrashed_draw_image_tinted(W16(w, 0x60), w->hdr.x, w->hdr.y, W16(w, 0x64) * 0x1000000 + 0xffffff);
        return 0;
    }
    thrashed_draw_image(W16(w, 0x60), w->hdr.x, w->hdr.y);
    return 0;
}

/* image hit rect: fixed 50x50 at (x,y) */
/* 0x4ab420 */
int fewid_image_layout_50x50(MenuEntry *w)
{
    w->hdr.rect_x = w->hdr.x;
    w->hdr.rect_y = w->hdr.y;
    w->hdr.rect_h = 0x32;
    w->hdr.rect_w = 0x32;
    return 0;
}

/* 0x4ab470 */
MenuEntry *fewid_stub_ret_arg_4ab470(MenuEntry *w)
{
    return w;
}

/* loads the widget image: name at +0x58, optional file at +0x5c (fedata path), slot -> +0x60 */
/* 0x4ab490 */
void fewid_image_load(MenuEntry *w)
{
    char path[260];
    void *saved;
    char *file;

    W16(w, 0x60) = 0;
    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "nfslogo") != 0)
        fefx_transition_init();
    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "screen") == 0) {
        W16(w, 0x62) = 0;
        if (WPTR(w, 0x58) == 0)
            return;
        if (WPTR(w, 0x5c) == 0) {
            W16(w, 0x60) = (short)thrashed_find_or_load_image(WPTR(w, 0x58));
            return;
        }
        saved = g_cached_qfs;
        file = WPTR(w, 0x5c);
        if (*file == '\x01')
            sprintf(path, ".\\fedata\\%s", file + 1);
        else
            sprintf(path, "%s%s", main_get_dir_string(0xb), file);
    } else {
        saved = g_cached_qfs;
        file = WPTR(w, 0x5c);
        sprintf(path, "%s%s", main_get_dir_string(0xb), file);
    }
    g_cached_qfs = menu_load_cached_file(path);
    W16(w, 0x60) = (short)thrashed_find_or_load_image(WPTR(w, 0x58));
    g_cached_qfs = saved;
}

/* every 5 ticks advances the pulse phase by 8 (mod 512) */
/* 0x4ab5b0 */
void fewid_pulse_tick(void)
{
    if (g_pulse_next <= g_ticks) {
        g_pulse_phase = (g_pulse_phase + 8) % 0x200;
        g_pulse_next = (g_ticks + 5) - (g_ticks - g_pulse_next) % 5;
    }
}

/* 0x4ab610 */
void fewid_pulse_reset(void)
{
    g_pulse_phase = 0xff;
}

/* triangle wave of the phase scaled by amp/255 in the alpha byte, rgb white */
/* 0x4ab620 */
int fewid_pulse_color(int amp)
{
    int p;

    if (g_pulse_phase < 0x100)
        p = g_pulse_phase;
    else
        p = 0x1ff - g_pulse_phase;
    return ((p * amp) / 0xff) * 0x1000000 + 0xffffff;
}

/* b if the byte at a+0x76 is not 0xff, else a (the result mixes a pointer and an int; never read) */
/* 0x4ab680 */
intptr_t fewid_select_if_slot_set(MenuEntryButton *a, int unused, int b)
{
    (void)unused;
    if (*((unsigned char *)a + 0x76) != 0xff)
        return b;
    return (intptr_t)a;
}

/* button backdrop: dim hgradient when disabled, "ti/ki/hs" icon, "A%02d" anim overlay */
/* 0x4ab6c0 */
void fewid_button_draw_decor(MenuEntryButton *w, int alt)
{
    char name[12];
    char *icon;
    int alpha, slot, n;
    MenuEntry *item;

    if ((w->hdr.flags & 1) != 0 && (g_render_flags & 1) == 0)
        thrashed_fill_rect_hgradient_wh(w->hdr.x - 0x20, w->hdr.y - 0x22, 0x17c, 0x45, 0x60010101);
    if (w->listpos == 0xff) {
        if ((g_render_flags & 1) == 0)
            thrashed_fill_rect_hgradient_wh(w->hdr.x - 0x20, w->hdr.y - 0x22, 0x17c, 0x45, 0x60010101);
        return;
    }
    icon = &DAT_005982af;
    if (alt != 0)
        icon = &DAT_005982b4;
    if ((unsigned short)w->listx == 0) {
        icon[0] = 't';
        icon[1] = 'i';
    } else if ((unsigned short)w->listx < 2) {
        icon[0] = 'k';
        icon[1] = 'i';
    } else if ((unsigned short)w->listx == 2) {
        icon[0] = 'h';
        icon[1] = 's';
    } else {
        icon[0] = 't';
        icon[1] = 'i';
    }
    alpha = 0xff;
    if ((w->hdr.flags & 1) != 0)
        alpha = 0x66;
    slot = (short)thrashed_find_or_load_image(icon);
    thrashed_draw_image_tinted(slot, w->hdr.x - 0x15, w->hdr.y - 0x16, alpha * 0x1000000 + 0xffffff);
    if (w->listpos == 0xfe)
        return;
    n = w->listpos;
    if ((unsigned int)n > 2)
        n = 3;
    sprintf(name, "A%02d", n);
    item = ui_find_entry_by_name(menu_get_current_screen(), name);
    *((unsigned char *)&item->hdr.flags + 3) &= 0xf7;
    if (w->listpos > 2 || alpha != 0xff)
        *((unsigned char *)&item->hdr.flags + 3) |= 8;
    *(unsigned char *)&item->hdr.flags &= 0x7f;
    item->hdr.x = (short)(w->hdr.x + 0x36);
    item->hdr.y = (short)(w->hdr.y - 0x18);
    uianim_draw(item);
    *(unsigned char *)&item->hdr.flags |= 0x80;
    *((unsigned char *)&item->hdr.flags + 3) &= 0xf7;
}

/* button style table (0x5b8c28, 0x48 bytes per style) */
/* the button style table (0x5b8c28, 0x48 bytes per style; pointer words at +0, +0xc, +0x14, +0x20: the name and the
   image names) in the data block: its block address, and its pointer words through the mirror (R09b) */
#define STYLE_TBL       ((char *)NFS4_BLK(DAT_005b8c28))
#define ST_PTR(idx, off) (*(char **)PSLOT_DATA(STYLE_TBL + (idx) * 0x48 + (off)))
#define ST16(idx, off)  (*(short *)(STYLE_TBL + (idx) * 0x48 + (off)))
#define ST32(idx, off)  (*(int *)(STYLE_TBL + (idx) * 0x48 + (off)))

/* image pass of a button (styles other than the boxed ones): normal image, selected image and the
   pulsing overlay of the selected, idle entry. The original has this code twice (style 4 and the rest). */
static void button_images(MenuEntryButton *w, int selected, int alpha, int bx, int by)
{
    int sty = w->style_index;
    unsigned int col = (unsigned int)(alpha * 0x1000000 + 0xffffff);
    unsigned int pulse;

    if (selected == 0) {
        if (W16(w, 0x6c) != 0)
            thrashed_draw_image_tinted(W16(w, 0x6c), ST16(sty, 0x10) + bx, by + ST16(sty, 0x12), col);
    } else {
        if (W16(w, 0x6e) != 0)
            thrashed_draw_image_tinted(W16(w, 0x6e), ST16(sty, 0x18) + bx, by + ST16(sty, 0x1a), col);
    }
    if (W16(w, 0x70) != 0 && selected != 0 && fewid_trans_is_idle() != 0 && ui_is_active() == 0 &&
        (g_render_flags & 1) == 0) {
        pulse = (unsigned int)fewid_pulse_color(alpha);
        fewid_pulse_tick();
        thrashed_draw_image_tinted(W16(w, 0x70), bx + ST32(sty, 0x24), by + ST32(sty, 0x28), pulse);
    }
}

/* the main button / menu item draw. Reads the style row of table 0x5b8c28 (0x48 bytes per style):
   +4/+8 origin offset, +0x10..+0x1a image offsets (normal / selected), +0x1c base alpha, +0x24/+0x28
   pulse image offset, +0x2c/+0x30/+0x34 text offset and alignment.
   dim = the entry is greyed out because another widget has the text focus (or the UI is active). */
/* 0x4ab8c0 */
int fewid_button_draw(MenuEntryButton *w, int selected)
{
    char buf[256], buf2[256];
    int dim = 0, alpha = 0xff, sty, bx, by, tw, len, kind, cur, x2, y2, off, idx = 0, w6 = 0, dummy = 0;
    int *idxp = 0;
    short *list = 0;
    char *text = 0, *label = 0;
    unsigned int color;

    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    if (w->style_index == 0x13) {
        if (fewid_trans_is_idle() == 0)
            return 0;
        if (ui_is_active() != 0)
            return 0;
    }
    if (w->style_index == 1 || w->style_index == 3 || w->style_index == 4 || w->style_index == 0x14 ||
        w->style_index == 0x11 || w->style_index == 0x13) {
        if (ui_is_active() != 0) {
            dim = 1;
        } else if (menu_is_editing_text() != 0) {
            cur = menu_get_current_entry_index();
            if (cur != -1) {
                kind = g_menu_entries[cur].hdr.kind;
                dim = 1;
                if ((kind == 0x16 && W16(&g_menu_entries[cur], 0x60) == w->ypos) ||
                    (kind == 0x17 && W16(&g_menu_entries[cur], 0x5e) == w->ypos) ||
                    (kind == 0x18 && W16(&g_menu_entries[cur], 0x5c) == w->ypos))
                    dim = 0;
            }
        }
    } else if (selected == 0) {
        if (w->style_index == 0xd || w->style_index == 0xe || w->style_index == 0xf)
            dim = 1;
    }
    if (g_quit_type != 0 && (w->hdr.enable_for_demo & 1) == 0)
        w->hdr.flags |= 1;
    color = 0xff34f9d5;
    if (selected != 0)
        color = 0xffffffff;
    color |= 0xff000000;
    if ((w->hdr.flags & 1) != 0 || dim != 0) {
        if (g_fe_alt_render_mode != 0)
            color = 0xff908080;
        else
            color = (color & 0xffffff) | 0x66000000;
    }
    sty = w->style_index;
    bx = ST32(sty, 4) + w->hdr.x;
    by = ST32(sty, 8) + w->hdr.y;
    fe_text_select_font(0);
    buf[0] = 0;
    if (w->text != 0) {
        strcpy(buf, w->text);
        if (w->style_index == 3 || (short)fe_text_width(buf, 0) < 0x82) {
            if (w->nextmenu != 0 && PFIELD(MenuEntryHeader, &w->hdr, listname) == 0) {
                if (g_lang == 1)
                    strcat(buf, " ");
                strcat(buf, "...");
            } else if (w->buttontype != 0 &&
                       (strcmp(w->buttontype, "LL1of1") == 0 || strcmp(w->buttontype, "LL3of3") == 0)) {
                if (strcmp(w->text, text_get(0x2fd)) != 0)
                    strcat(buf, "...");
            }
        }
    }
    if (w->style_index == 4 && g_fe_alt_render_mode != 0) {
        font_save_scale();
        fe_text_set_params23(0.6f);
        tw = (short)fe_text_width(buf, 0);
        font_restore_scale();
    } else {
        tw = (short)fe_text_width(buf, 0);
    }
    if (w->style_index == 2) {
        fe_text_set_params23(0.9f);
        tw = (short)fe_text_width(buf, 0);
        fe_text_set_params23(1.0f);
    }
    if (w->align != 0) {                           /* unsigned compares in the original */
        if ((unsigned short)w->align < 2)
            bx -= tw;
        else if ((unsigned short)w->align == 2)
            bx -= tw / 2;
    }
    sty = w->style_index;
    alpha = ST32(sty, 0x1c);
    if ((w->style_index == 1 || w->style_index == 3 || w->style_index == 0x14) &&
        fewid_calc_slot_alpha(w->hdr.y) < alpha) {
        alpha = fewid_calc_slot_alpha(w->hdr.y);
        color = (color & 0xffffff) + alpha * 0x1000000;
    }
    if (w->style_index == 4 && (color & 0xff000000) == 0xff000000) {
        alpha = fewid_calc_slot_alpha(DAT_005b9276);
        color = (color & 0xffffff) + alpha * 0x1000000;
    }
    if (((w->hdr.flags & 1) != 0 || dim != 0) && alpha > 0x66)
        alpha = 0x66;
    switch (w->style_index) {
    case 0:
    case 0x10:
        if (g_fe_alt_render_mode == 0) {
            thrashed_fill_rect_with_outline(bx - 1, by, tw + 2, 0x12);
            if (selected != 0)
                thrashed_draw_rect_outline(bx - 1, by - 1, tw + 4, 0x14, 0xffffe440);
        }
        break;
    case 4:
        if (g_fe_alt_render_mode == 0 || ui_is_active() != 0) {
            button_images(w, selected, alpha, bx, by);
        } else {
            /* three textured quads: left cap, stretched middle, right cap */
            int x0 = bx - 5, y0 = by - 1, wd = tw + 10, y1, xa, xb;

            xa = (int)((float)x0 + -15.0f);
            y1 = (int)((float)by + 16.0f);
            thrashed_draw_transformed_quad_tex(xa, y0, x0, y0, x0, y1, xa, y1,
                                               0x3f4e0000, selected ? 0x3f5e0000u : 0x3f6f0000u,
                                               0x3f5d0000, selected ? 0x3f5e0000u : 0x3f6f0000u,
                                               0x3f5d0000, selected ? 0x3f6e0000u : 0x3f7f0000u,
                                               0x3f4e0000, selected ? 0x3f6e0000u : 0x3f7f0000u,
                                               g_tex_ui, 0xffffffff);
            xb = x0 + wd;
            y1 = (int)((float)y0 + 16.0f);
            thrashed_draw_transformed_quad_tex(x0, y0, xb, y0, xb, y1, x0, y1,
                                               0x3f5c0000, selected ? 0x3f5e0000u : 0x3f6f0000u,
                                               0x3f5c0000, selected ? 0x3f5e0000u : 0x3f6f0000u,
                                               0x3f5c0000, selected ? 0x3f6e0000u : 0x3f7f0000u,
                                               0x3f5c0000, selected ? 0x3f6e0000u : 0x3f7f0000u,
                                               g_tex_ui, 0xffffffff);
            xa = x0 + wd;
            xb = (int)((float)xa + 33.0f);
            y1 = (int)((float)y0 + 16.0f);
            thrashed_draw_transformed_quad_tex(xa, y0, xb, y0, xb, y1, xa, y1,
                                               0x3f5f0000, selected ? 0x3f5e0000u : 0x3f6f0000u,
                                               0x3f800000, selected ? 0x3f5e0000u : 0x3f6f0000u,
                                               0x3f800000, selected ? 0x3f6e0000u : 0x3f7f0000u,
                                               0x3f5f0000, selected ? 0x3f6e0000u : 0x3f7f0000u,
                                               g_tex_ui, 0xffffffff);
        }
        break;
    default:
        if (g_fe_alt_render_mode == 0)
            button_images(w, selected, alpha, bx, by);
        break;
    }
    if (w->style_index == 0x11)
        fewid_button_draw_decor(w, selected);
    if (w->style_index == 0x12)
        fewid_select_if_slot_set(w, selected, alpha);
    if (w->style_index == 0x10 && (g_fe_alt_render_mode == 0 || ui_is_active() == 0) && PFIELD(MenuEntryHeader, &w->hdr, listname) != 0 &&
        PFIELD(MenuEntryHeader, &w->hdr, listname)[0] != 0 &&
        (list = (short *)ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp)) != 0 && idxp != 0) {
        /* list-valued button: draws the current list text at the position set by listpos */
        if (w->listoff > 0)
            off = w->listoff;
        else
            off = 0x32;
        y2 = by;
        if (w->listpos == 0) {
            x2 = bx - off;
        } else if (w->listpos < 2) {
            if (g_fe_alt_render_mode == 0)
                x2 = bx + off;
            else
                x2 = ST32(sty, 4) + w->hdr.x + off;
        } else if (w->listpos == 2) {
            x2 = w->listx;
            y2 = w->listy;
        } else {
            x2 = bx - off;
        }
        text = text_get(list[*idxp]);
        if (text != 0) {
            if (g_fe_alt_render_mode == 0) {
                strcpy(buf, text);                 /* original quirk: overwrites the label text, nothing is drawn */
            } else {
                screen_rect_get((int *)&g_screen_rect, &dummy, &dummy, &w6, &dummy);
                if (w6 < 0x280) {
                    len = (int)strlen(text);
                    if (len >= 0x19) {
                        memset(buf2, 0, 0x100);
                        strncpy(buf2, text, 0x19);
                        strcat(buf2, "...");
                    } else {
                        strcpy(buf2, text);
                    }
                } else {
                    strcpy(buf2, text);
                }
                fe_draw_text_aligned((unsigned char *)buf2, x2, y2, 0, 0, color);
            }
        }
    }
    sty = w->style_index;
    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "racenow") != 0 && g_d6518 != 0) {
        /* the "race now" / ready button of the multi-player lobby: text and enabled state from the lobby state */
        if (g_fe_alt_render_mode != 0)
            return 0;
        if (g_is_host != 0) {
            label = text_get(0x3dd);
            if (g_demo == 0 || raceres_can_continue() != 0) {
                if (g_d651c == 2) {
                    if (g_demo != 0) {
                        w->hdr.flags &= ~1u;
                        fe_draw_text_aligned((unsigned char *)text_get(0x230), bx + ST32(sty, 0x2c),
                                             by + ST32(sty, 0x30), 0, ST32(sty, 0x34), color);
                        return 0;
                    }
                    if (chatlist_count_players() < 2)
                        w->hdr.flags |= 1;
                    else
                        w->hdr.flags &= ~1u;
                    if ((DAT_00853261 & 0x20) != 0) {
                        label = text_get(0x1b8);
                        w->hdr.flags |= 1;
                    }
                } else if (menucom_all_peers_ready() != 0) {
                    w->hdr.flags &= ~1u;
                } else {
                    w->hdr.flags |= 1;
                }
            } else {
                w->hdr.flags |= 1;
            }
        } else {
            if (g_demo != 0 && raceres_can_continue() == 0)
                w->hdr.flags |= 1;
            else
                w->hdr.flags &= ~1u;
            label = text_get(0x230);
            if (g_demo == 0 && g_d651c == 2) {
                if ((DAT_00853261 & 0x20) != 0) {
                    w->hdr.flags |= 1;
                    label = text_get(0x1b8);
                } else if (g_d4d3c != 0) {
                    label = "UnReady";
                }
            }
        }
        fe_draw_text_aligned((unsigned char *)label, bx + ST32(sty, 0x2c), by + ST32(sty, 0x30), 0, ST32(sty, 0x34), color);
        return 0;
    }
    if (w->text == 0)
        return 0;
    if (g_fe_alt_render_mode != 0 && ui_is_active() != 0)
        return 0;
    if (w->style_index == 2) {
        fe_text_set_params23(0.9f);
        if (alpha > 10)
            fe_draw_text_aligned((unsigned char *)buf, bx + ST32(sty, 0x2c), by + ST32(sty, 0x30), 0, ST32(sty, 0x34), color);
        fe_text_set_params23(1.0f);
        return 0;
    }
    if (g_fe_alt_render_mode != 0 && w->style_index == 4) {
        font_save_scale();
        fe_text_set_params23(0.6f);
        fe_draw_text_aligned((unsigned char *)buf, bx, by, 0, 0, color);
        font_restore_scale();
        return 0;
    }
    if (w->style_index != 0x11) {
        if (alpha <= 10)
            return 0;
        fe_draw_text_aligned((unsigned char *)buf, bx + ST32(sty, 0x2c), by + ST32(sty, 0x30), 0, ST32(sty, 0x34), color);
        return 0;
    }
    if (w->listpos < 0xff)
        fe_draw_text_aligned((unsigned char *)buf, bx + ST32(sty, 0x2c), by + ST32(sty, 0x30), 0, ST32(sty, 0x34), color);
    if (w->listpos >= 0xff)
        return 0;
    sscanf(PFIELD(MenuEntryHeader, &w->hdr, codelink), "CIRCUIT%d", &idx);
    fe_draw_text_aligned((unsigned char *)&g_entry_labels + idx * 0x40, bx + ST32(sty, 0x2c),
                         by + ST32(sty, 0x30) + 0x15, 0, ST32(sty, 0x34), color);
    return 0;
}

/* focus code 7 while the "decor" button style holds the pulse focus, else 0 */
/* 0x4aca30 */
int fewid_get_focus_code(void)
{
    if (g_focus_flag == 0)
        return 0;
    return 7;
}

/* Enter on a button: with a list bound (listname) cycles the list index to the next non-empty
   item (and runs the +0x84 callback for style 0x10); without a list runs +0x84, or maps the
   codelink to "ready" (Bracenow), "exitprogram" (10), next menu (5) or default 3.
   The key arrives in EBX (word); the callbacks are called as cb(w, w) (EDX = w). */
/* 0x4aca70 */
int fewid_button_key(MenuEntryButton *w, MenuScreen *arg, short key)
{
    int ret = 0, old, start;
    int *idxp;
    short *list, *ptr;
    (void)arg;   /* saved by the original but never used */
    if (PFIELD(MenuEntryHeader, &w->hdr, listname) != 0) {
        list = (short *)ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
        ptr = (short *)ui_multgrid_get_ptr(PFIELD(MenuEntryHeader, &w->hdr, listname));
        old = *idxp;
        if (key == 0xd) {
            start = *idxp;
            ret = 2;
            do {
                (*idxp)++;
                if (list[*idxp] == 0)
                    *idxp = 0;
            } while (ptr != 0 && ptr[*idxp] == 0 && start != *idxp);
            if (w->style_index == 0x10) {
                fewid_button_layout(w);
                if (WFN(w, 0x84) != 0)
                    ret = ((int (*)(MenuEntryButton *, MenuEntryButton *))WFN(w, 0x84))(w, w);
            }
        }
        if (old != *idxp && WFN(w, 0x58) != 0)
            ((void (*)(MenuEntryButton *, MenuEntryButton *))WFN(w, 0x58))(w, w);
        return ret;
    }
    if (key != 0xd)
        return 0;
    if (WFN(w, 0x84) != 0)
        return ((int (*)(MenuEntryButton *, MenuEntryButton *))WFN(w, 0x84))(w, w);
    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "racenow") != 0) {
        if (g_conntype < 2)
            return 6;
        if (g_d651c == 2)
            room_post_ready_state(w);
        else if (g_is_host == 0)
            g_d4d3c = (g_d4d3c == 0);
        else if (menucom_all_peers_ready() != 0) {
            g_d4d3c = 1;
            return 0;
        }
        return 0;
    }
    if (ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "exitprogram") != 0)
        return 10;
    if (w->nextmenu != 0)
        return 5;
    return 3;
}

/* row height in the alt renderer: char heights scaled by 480 / screen height (two terms, as in the original) */
static int alt_rect_h(void)
{
    double a = (double)font_measure_char_width_c('A') * DAT_00598330 / (double)g_scr_h;
    double b = (double)font_measure_char_width_b('A') * DAT_00598330 / (double)g_scr_h;

    return (int)(b + a);
}

/* hit rect of a button from its style table row; label text measured with fe_text_width */
/* 0x4acc60 */
int fewid_button_layout(MenuEntryButton *w)
{
    char buf[256];
    int sty = w->style_index;
    char *suffix;
    int n, tw, off, lw;
    int *idxp;
    void *list;
    char *t;
    unsigned short style;

    if ((w->hdr.flags & 0x20000000) == 0)
        w->hdr.rect_x = (short)(ST16(sty, 4) + ST16(sty, 0x38) + w->hdr.x);
    else
        w->hdr.rect_x = (short)(((w->hdr.x - ST16(sty, 4)) - ST16(sty, 0x38)) - 0x2c);
    sty = w->style_index;
    w->hdr.rect_y = (short)(ST16(sty, 8) + ST16(sty, 0x3c) + w->hdr.y);
    w->hdr.rect_w = ST16(w->style_index, 0x40);
    w->hdr.rect_h = ST16(w->style_index, 0x44);
    buf[0] = '\0';
    if (w->text != 0) {
        strcpy(buf, w->text);
        if (w->nextmenu == 0 || PFIELD(MenuEntryHeader, &w->hdr, listname) != 0) {
            if (w->buttontype == 0 || (strcmp(w->buttontype, "LL1of1") != 0 && strcmp(w->buttontype, "LL3of3") != 0))
                goto measured;
            suffix = "...";
        } else {
            suffix = "...";
        }
        strcat(buf, suffix);
    }
measured:
    style = (unsigned short)w->style_index;
    if (style < 3) {
        if (style == 0) {
            w->hdr.rect_w = (short)fe_text_width(buf, 0);
            if (g_fe_alt_render_mode != 0) {
                w->hdr.rect_h = (short)alt_rect_h();
            }
        } else if (style == 1 && g_fe_alt_render_mode != 0) {
            w->hdr.rect_h = (short)alt_rect_h();
        }
    } else if (style > 3) {
        if (style < 0x10) {
            if (style == 4 && g_fe_alt_render_mode != 0) {
                font_save_scale();
                fe_text_set_params23(0.6f);
                w->hdr.rect_y = (short)(w->hdr.rect_y - 1);
                n = (short)fe_text_width(buf, 0) + 10;
                w->hdr.rect_w = (short)(n + 48);   /* original adds the float constant 48.0 before truncating */
                w->hdr.rect_h = 0x17;
                font_restore_scale();
            }
        } else if (style < 0x11) {
            if (g_fe_alt_render_mode != 0) {
                w->hdr.rect_h = (short)alt_rect_h();
            }
        } else if (style == 0x14) {
            goto alt_h;
        }
    } else {
alt_h:
        if (g_fe_alt_render_mode != 0) {
            w->hdr.rect_h = (short)alt_rect_h();
        }
    }
    if (w->style_index == 0x10) {
        lw = w->hdr.rect_w;
        tw = 0;
        list = 0;
        if (PFIELD(MenuEntryHeader, &w->hdr, listname) != 0 && *PFIELD(MenuEntryHeader, &w->hdr, listname) != '\0') {
            list = ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
            if (idxp != 0) {
                if (list != 0) {
                    t = text_get((int)*(short *)((char *)list + *idxp * 2));
                    tw = (short)fe_text_width(t, 0);
                }
                if (w->listoff < 1)
                    off = 0x32;
                else
                    off = w->listoff;
                if (w->align == 1) {
                    w->hdr.rect_x = (short)(w->hdr.rect_x - w->hdr.rect_w);
                    w->hdr.rect_w = (short)(w->hdr.rect_w + (short)off + (short)tw);
                    return 0;
                }
                if (w->listpos != 0) {
                    if (w->listpos < 2) {
                        w->hdr.rect_w = (short)((short)off + (short)tw);
                        return 0;
                    }
                    if (w->listpos == 2)
                        return 0;
                }
                w->hdr.rect_x = (short)(w->hdr.x - (short)off);
                w->hdr.rect_w = (short)((short)off + (short)lw);
                return 0;
            }
        }
    } else {
        unsigned short al = (unsigned short)w->align;

        if (al != 0) {
            if (al < 2) {
                if (w->style_index == 4 && g_fe_alt_render_mode != 0) {
                    n = ((w->hdr.rect_x - w->hdr.rect_w) + 5) + 15;   /* + float constant 15.0 */
                    w->hdr.rect_x = (short)n;
                    return 0;
                }
                w->hdr.rect_x = (short)(w->hdr.rect_x - w->hdr.rect_w);
                return 0;
            }
            if (al == 2) {
                w->hdr.rect_x = (short)(w->hdr.rect_x - (short)(w->hdr.rect_w / 2));
                return 0;
            }
        }
        if (w->style_index == 4) {
            if (g_fe_alt_render_mode == 0)
                return 0;
            n = (w->hdr.rect_x - 5) - 15;   /* + float constant -15.0 */
            w->hdr.rect_x = (short)n;
            return 0;
        }
    }
    return 0;
}

/* per-frame: focus flag, follow the slot position for styles 1/3/0x14, then relayout */
/* 0x4ad2b0 */
int fewid_button_update(MenuEntryButton *w, int arg)
{
    if (arg != 0) {
        g_focus_flag = 0;
        if (ui_is_active() == 0 && w->style_index == 0x11)
            g_focus_flag = 1;
    }
    if ((w->style_index == 1 || w->style_index == 3 || w->style_index == 0x14) &&
        ((&g_anchor_x)[w->ypos] != w->base_x || (&g_anchor_y)[w->ypos] != w->base_y)) {
        w->hdr.x = (&g_anchor_x)[w->ypos];
        w->hdr.y = (&g_anchor_y)[w->ypos];
        w->base_x = w->hdr.x;
        w->base_y = w->hdr.y;
    }
    fewid_button_layout(w);
    return 0;
}

/* 0x4ad3c0 */
MenuEntry *fewid_stub_ret_arg_4ad3c0(MenuEntry *w)
{
    return w;
}

/* finds the style index of the button type name, loads the style images */
/* 0x4ad3e0 */
void fewid_button_init(MenuEntryButton *w)
{
    short i = 0;
    int found = 0;
    char *name;

    if (w->buttontype != 0) {
        while (ST_PTR(i, 0) != 0) {
            if (strcmp(ST_PTR(i, 0), w->buttontype) == 0) {
                w->style_index = i;
                found = 1;
                break;
            }
            i = i + 1;
        }
    }
    if (found == 0)
        w->style_index = 0;
    if (g_fe_alt_render_mode == 0) {
        name = ST_PTR(w->style_index, 0xc);
        if (name == 0)
            w->img_6c = 0;
        else
            w->img_6c = (short)thrashed_find_or_load_image(name);
        name = ST_PTR(w->style_index, 0x14);
        if (name == 0)
            w->img_6e = 0;
        else
            w->img_6e = (short)thrashed_find_or_load_image(name);
        name = ST_PTR(w->style_index, 0x20);
        if (name == 0 || (g_render_flags & 1) != 0)
            w->img_70 = 0;
        else
            w->img_70 = (short)thrashed_find_or_load_image(name);
        if (w->style_index == 1 || w->style_index == 3 || w->style_index == 0x14) {
            w->hdr.x = (&g_anchor_x)[w->ypos];
            w->hdr.y = (&g_anchor_y)[w->ypos];
            w->base_x = w->hdr.x;
            w->base_y = w->hdr.y;
        }
        if (w->style_index == 0x12) {
            /* the original formats the arrow image name INTO the style table string */
            if ((w->hdr.flags & 0x20000000) == 0) {
                sprintf(name, "trli");
                if (name == 0 || (g_render_flags & 1) != 0) {
                    w->img_70 = 0;
                    return;
                }
            } else {
                sprintf(name, "trri");
                if (name == 0 || (g_render_flags & 1) != 0) {
                    w->img_70 = 0;
                    return;
                }
            }
            w->img_70 = (short)thrashed_find_or_load_image(name);
        }
    }
}

/* fallback hit rect of a closed drop-down: arrow at (x-10, y), 30x27 */
/* 0x4ad630 */
void fewid_arrow_layout(void *w)
{
    W16(w, 0x28) = (short)(W16(w, 0xc) - 10);
    W16(w, 0x26) = W16(w, 0xe);
    W16(w, 0x2c) = 0x1b;
    W16(w, 0x2a) = 0x1e;
}

/* draws the car class tag "(AAA)/(AA)/(A)/(B)" (or the localized text when numeric) */
/* 0x4ad680 */
void fewid_draw_car_class_label(int idx, char *list, int x, int y, int numeric)
{
    char tag[16];
    int cls;

    if (list == 0)
        return;
    if (strcmp(list, "opcars") == 0)
        idx = idx - 5;
    else if (strcmp(list, "owned") == 0)
        idx = *(int *)(((char *)&g_cdb_list_cars) + idx * 4);
    if (idx < 0)
        return;
    cls = cardb_get_class(idx);
    if (cls < 0 || cls > 3)
        return;
    if (numeric == 0) {
        switch (cls) {
        case 0: strcpy(tag, "(AAA)"); break;
        case 1: strcpy(tag, "(AA)"); break;
        case 2: strcpy(tag, "(A)"); break;
        case 3: strcpy(tag, "(B)"); break;
        }
        fe_text_set_param1(0.3f);
        fe_draw_text_aligned((unsigned char *)tag, x, y, 0, 1, 0xff0b5bc8);
        fe_text_set_param1(0.0f);
    } else {
        fe_text_set_param1(0.3f);
        fe_draw_text_aligned((unsigned char *)text_get(cls + 0x2f4), x, y, 0, 1, 0xff0b5bc8);
        fe_text_set_param1(0.0f);
    }
}

/* option text of list item *idx: the string, special cases, car class suffix, track "(n unit)" */
/* 0x4ad830 */
void fewid_format_car_option_text(void *w, char *out, char *list, int *idx)
{
    int car = -1;
    char *s, *unit;
    int count;

    s = text_get((int)*(short *)(*idx * 2 + list));
    sprintf(out, "%s", s);
    if (g_lang == 5 || g_lang == 4) {
        if (*(short *)(*idx * 2 + list) == 0x271)
            strcpy(out, text_get(0x272));
        if (*(short *)(*idx * 2 + list) == 0x32a)
            strcpy(out, text_get(0x32b));
    }
    if (g_conntype < 2) {
        if (nfs4_stricmp(*(char **)PSLOT(MenuEntry, w, 0x1c), "opcars") == 0 && 4 < *idx)
            car = *idx - 5;
        if (nfs4_stricmp(*(char **)PSLOT(MenuEntry, w, 0x1c), "car2") == 0)
            car = *idx;
        if (nfs4_stricmp(*(char **)PSLOT(MenuEntry, w, 0x1c), "cars") == 0)
            car = *idx;
        if (nfs4_stricmp(*(char **)PSLOT(MenuEntry, w, 0x1c), "circShowRoom") == 0)
            car = *idx;
        if (nfs4_stricmp(*(char **)PSLOT(MenuEntry, w, 0x1c), "owned") == 0)
            car = g_cur_caridx;
        if (car != -1 && cardb_flag_0x10(car) == 0) {
            switch (cardb_get_class(car)) {
            case 0: strcat(out, " (AAA)"); break;
            case 1: strcat(out, " (AA)"); break;
            case 2: strcat(out, " (A)"); break;
            case 3: strcat(out, " (B)"); break;
            }
        }
    }
    if (nfs4_stricmp(*(char **)PSLOT(MenuEntry, w, 0x1c), "tracks") == 0) {
        unit = text_get(0x20d);
        count = g_lap_count;
        s = text_get((int)*(short *)(*idx * 2 + list));
        sprintf(out, "%s (%d %s)", s, count, unit);
    }
}

/* slide-in panel: follows the slot y; x eases 12 px/frame toward the slot x + 0x8c */
/* 0x4adad0 */
int fewid_slide_panel_update(MenuEntryCascade *w)
{
    short a, b;

    w->hdr.y = (&g_anchor_y)[w->ypos];
    if (W16(w, 0x62) != w->hdr.y) {
        W16(w, 0x62) = w->hdr.y;
        w->hdr.x = (short)((&g_anchor_x)[w->ypos] + 0x8c);
    }
    if (w->unk_64 == 0) {
        a = (short)((&g_anchor_x)[w->ypos] + 0x8c);
        if (a < w->hdr.x) {
            w->hdr.x = (short)(w->hdr.x - 0xc);
            if (w->hdr.x < a)
                w->hdr.x = a;
        }
    } else {
        a = (short)(0xd6 - w->hdr.rect_w);
        b = (&g_anchor_x)[w->ypos];
        if (a < b)
            a = b;
        if (w->hdr.rect_x < a) {
            w->hdr.rect_x = (short)(w->hdr.rect_x + 0xc);
            if (a < w->hdr.rect_x)
                w->hdr.rect_x = a;
            w->hdr.x = (short)(w->hdr.rect_x + w->hdr.rect_w);
        }
    }
    return 0;
}


/* draws the drop-down: closed = label + arrow image; selected and open = list of rows with highlight,
   scroll arrows (also scrolls the window when the mouse is above/below it, at most every 16 ticks).
   In the tracks/rectrk lists of the 1-player track mode (special) each row also has two status icons. */
/* 0x4adc30 */
int fewid_dropdown_draw(MenuEntryCascade *w, int selected)
{
    int special, alpha, rowoff, count, row, y, x0, x, h2, r, v, saved, item, slot;
    char *list, *ptr, *pair1 = 0, *pair2 = 0;
    unsigned int *values;
    int *idxp;
    unsigned int color, tint, rowcol;
    unsigned char *label;
    char buf[256];

    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    special = (g_conntype == 0 && g_trackmode == 3 &&
               (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "tracks") == 0 || nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "rectrk") == 0));
    alpha = 0xff;
    if (fewid_trans_is_idle() == 0)
        alpha = fewid_calc_slot_alpha(w->hdr.y);
    if (special) {
        rowoff = 0x23;
        pair1 = (char *)ui_list_get_pair_array(1);
        pair2 = (char *)ui_list_get_pair_array(2);
    } else {
        rowoff = 0xf;
    }
    ptr = (char *)ui_multgrid_get_ptr(PFIELD(MenuEntryHeader, &w->hdr, listname));
    values = (unsigned int *)(ui_multgrid_get_value(PFIELD(MenuEntryHeader, &w->hdr, listname)));
    list = (char *)ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
    if (list == 0)
        return 0;
    if (w->unk_64 != 0)
        w->hdr.flags |= 0x20;
    else
        w->hdr.flags &= ~0x20u;
    count = ui_multgrid_count_entries(PFIELD(MenuEntryHeader, &w->hdr, listname));
    v = w->maxvisitem;
    if (count < v)
        v = count;
    W16(w, 0x7a) = (short)v;
    if (g_quit_type != 0 && (w->hdr.enable_for_demo & 1) == 0)
        w->hdr.flags |= 1;
    x0 = (&g_anchor_x)[W16(w, 0x60)] + 0x8c;
    color = (unsigned int)(alpha * 0x1000000 + 0x851c5);
    thrashed_fill_rect_gradient_wh(x0, w->hdr.y, w->hdr.x - x0, 0x10, color, color, color, color);
    color = (unsigned int)(alpha * 0x1000000 + 0x43b97);
    thrashed_fill_rect_gradient_wh(x0, w->hdr.y + 0xf, w->hdr.x - x0, 1, color, color, color, color);
    color = 0xff0b5bc8;
    if ((w->hdr.flags & 1) != 0 || menu_is_editing_text() != 0)
        color = (color & 0xffffff) | 0x66000000;
    if ((fewid_trans_is_idle() != 0 || ui_str_list_contains(PFIELD(MenuEntryHeader, &w->hdr, codelink), "donthide") != 0) &&
        ((w->hdr.flags & 1) == 0 || (w->hdr.flags & 0x80000000) == 0)) {
        fewid_format_car_option_text(w, buf, list, idxp);
        x = (&g_anchor_x)[W16(w, 0x60)] + 0x48;
        fe_draw_text_aligned((unsigned char *)buf, x, w->hdr.y + 0xd, 0, 0, color);
    }
    if (selected != 0) {
        if (w->unk_64 == 0) {
            thrashed_draw_image(W16(w, 0x6a), w->hdr.x, w->hdr.y);
            return 0;
        }
        row = mouse_get_row_at_y(w->hdr.rect_y - 0x12, 0x10);
        if (row < 0 || W16(w, 0x7a) + 1 < row) {
            /* the mouse is above / below the open list: scroll the window, rate limited */
            int now = g_ticks;
            if (g_dd_lastscroll + 0x10 < now) {
                saved = W16(w, 0x7c);
                g_dd_lastscroll = now;
                if (row < 0) {
                    v = W16(w, 0x7c) - 1;
                    v = CLAMP0(v, count);
                    W16(w, 0x7c) = (short)v;
                    W16(w, 0x7e) = (short)(W16(w, 0x7c) + W16(w, 0x7a) - 1);
                } else if (W16(w, 0x7a) + 1 < row) {
                    v = W16(w, 0x7e) + 1;
                    v = CLAMP0(v, count);
                    W16(w, 0x7e) = (short)v;
                    W16(w, 0x7c) = (short)(W16(w, 0x7e) - (W16(w, 0x7a) - 1));
                }
                if (W16(w, 0x7c) != saved)
                    racesnd_play_frontend_sfx(0x24, 0x7f);
            }
        } else if (mouse_point_in_packed_rect(&w->hdr.rect_y) != 0) {
            row = mouse_get_row_at_y(w->hdr.rect_y + 8, 0x10);
            if (W16(w, 0x7c) + row != w->cur_index) {
                w->cur_index = (short)(row + W16(w, 0x7c));
                v = w->cur_index;
                w->cur_index = (short)CLAMP0(v, count);
            }
        }
        if (w->cur_index < W16(w, 0x7c))
            w->cur_index = W16(w, 0x7c);
        if (w->last_visible < w->cur_index)
            w->cur_index = w->last_visible;
        thrashed_fill_rect_gradient_wh(w->hdr.rect_x, w->hdr.rect_y, w->hdr.rect_w, w->hdr.rect_h,
                                       0xc0120b37, 0xc015113c, 0xc00f0532, 0xc0120b37);
        y = w->hdr.rect_y + 9;
        for (r = W16(w, 0x7c); ((short *)list)[r] != 0 && r <= w->last_visible; r++) {
            label = (unsigned char *)text_get(((short *)list)[r]);
            item = 1;
            rowcol = 0xff1a7c6b;
            if (ptr != 0)
                item = ((short *)ptr)[r];
            if (values != 0)
                rowcol = values[r] | 0xff000000;
            if (w->cur_index == r && item != 0) {
                thrashed_fill_rect_gradient_wh(w->hdr.rect_x, y, w->hdr.rect_w, 0x10,
                                               0x800851c5, 0x800851c5, 0x800851c5, 0x800851c5);
                color = 0xffffffff;
            } else {
                color = rowcol;
                if (item == 0)
                    color = 0xff908080;
            }
            fe_draw_text_aligned(label, w->hdr.rect_x + rowoff, y, 0, 0, color);
            if (special) {
                if ((g_render_flags & 1) == 0) {
                    tint = (((short *)pair1)[r] == 2) ? 0xffffffff : 0xa0a0a0a0;
                    if (((short *)pair1)[r] != 0)
                        thrashed_draw_image_tinted(W16(w, 0x80), w->hdr.rect_x + rowoff - 0x21, y + 2, tint);
                    tint = (((short *)pair2)[r] == 2) ? 0xffffffff : 0xa0a0a0a0;
                    if (((short *)pair2)[r] != 0)
                        thrashed_draw_image_tinted(W16(w, 0x82), w->hdr.rect_x + rowoff - 0x11, y + 2, tint);
                } else {
                    if (((short *)pair1)[r] != 0) {
                        slot = (((short *)pair1)[r] == 2) ? W16(w, 0x80) : g_img_7419ea;
                        thrashed_draw_image_tinted(slot, w->hdr.rect_x + rowoff - 0x21, y + 2, 0xffffffff);
                    }
                    if (((short *)pair2)[r] != 0) {
                        slot = (((short *)pair2)[r] == 2) ? W16(w, 0x82) : (*(short *)&g_img_7419e8);
                        thrashed_draw_image_tinted(slot, w->hdr.rect_x + rowoff - 0x11, y + 2, 0xffffffff);
                    }
                }
            }
            if (item != 0 && (w->hdr.flags & 0x8000000) != 0)
                fewid_draw_car_class_label(r, PFIELD(MenuEntryHeader, &w->hdr, listname), w->hdr.rect_x + w->hdr.rect_w, y, 0);
            y += 0x10;
        }
        h2 = (w->hdr.rect_h - 0x1e) / 2;
        if (h2 > 0) {
            thrashed_fill_rect_gradient_wh(w->hdr.x, w->hdr.rect_y, 0x10, 0xf,
                                           0xff0851c5, 0xff0851c5, 0xff0851c5, 0xff0851c5);
            thrashed_fill_rect_gradient_wh(w->hdr.x, w->hdr.rect_y + 0xf, 0x10, h2,
                                           0xff0851c5, 0xff0851c5, 0xff0a1a5a, 0xff0a1a5a);
            thrashed_fill_rect_gradient_wh(w->hdr.x, h2 + w->hdr.rect_y + 0xf, 0x10, h2,
                                           0xff0a1a5a, 0xff0a1a5a, 0xff0851c5, 0xff0851c5);
        }
        row = mouse_get_row_at_y(w->hdr.rect_y + 8, 0x10);
        if (W16(w, 0x7c) != 0)
            thrashed_draw_image(row < 0 ? W16(w, 0x72) : W16(w, 0x6e), w->hdr.x, w->hdr.rect_y + 10);
        if (w->last_visible < count - 1)
            slot = (W16(w, 0x7a) > row) ? W16(w, 0x70) : W16(w, 0x74);
        else
            slot = W16(w, 0x6c);
        thrashed_draw_image(slot, w->hdr.x, w->hdr.rect_h + w->hdr.rect_y - 0x10);
        x = w->hdr.x;
        y = w->hdr.y;
        thrashed_draw_image(W16(w, 0x6a), x, y);
        thrashed_draw_image(W16(w, 0x84), x - 6, y - 6);
        return 0;
    }
    /* closed (and not the selected entry): arrow image, faded by the slot alpha */
    w->unk_64 = 0;
    w->hdr.flags &= ~0x20u;
    fewid_arrow_layout(w);
    if ((alpha == 0xff && (w->hdr.flags & 1) != 0 && (w->hdr.flags & 0x40000000) == 0) || menu_is_editing_text() != 0)
        alpha = 0;
    thrashed_draw_image_tinted(W16(w, 0x68), w->hdr.x, w->hdr.y, (unsigned int)(alpha * 0x1000000 + 0xffffff));
    return 0;
}


/* open drop-down: 3 = scroll up / 4 = scroll down when the mouse row is outside the window */
/* 0x4ae6b0 */
int fewid_dropdown_edge_scroll(MenuEntryCascade *w)
{
    int row, count, vis;

    if (w->unk_64 != 0) {
        row = mouse_get_row_at_y(w->hdr.rect_y - 0x12, 0x10);
        count = ui_multgrid_count_entries(PFIELD(MenuEntryHeader, &w->hdr, listname));
        vis = w->maxvisitem;
        if (count < vis)
            vis = count;
        W16(w, 0x7a) = (short)vis;
        if (row < 0 && w->unk_7c != 0)
            return 3;
        if (W16(w, 0x7a) + 1 < row && w->last_visible < count - 1)
            return 4;
    }
    return 0;
}

/* 0x4ae760 */
MenuEntry *fewid_stub_ret_arg_4ae760(MenuEntry *w)
{
    return w;
}

/* drop-down init: position from the slot, default 2000 items, loads the arrow/wheel images */
/* 0x4ae780 */
void fewid_dropdown_init(MenuEntryCascade *w)
{
    w->hdr.x = (short)((&g_anchor_x)[w->ypos] + 0x8c);
    w->hdr.y = (&g_anchor_y)[w->ypos];
    if (w->maxvisitem == 0)
        w->maxvisitem = 2000;
    w->unk_64 = 0;
    w->cur_index = 0;
    w->unk_7c = 0;
    w->last_visible = (short)(w->maxvisitem - 1);
    w->img_68 = (short)thrashed_find_or_load_image("but4");
    w->img_6a = (short)thrashed_find_or_load_image("but5");
    w->img_6e = (short)thrashed_find_or_load_image("uda1");
    w->img_70 = (short)thrashed_find_or_load_image("dda1");
    w->img_6c = (short)thrashed_find_or_load_image("dda3");
    w->img_72 = (short)thrashed_find_or_load_image("uda2");
    w->img_74 = (short)thrashed_find_or_load_image("dda2");
    w->img_80 = (short)thrashed_find_or_load_image("weel");
    w->img_82 = (short)thrashed_find_or_load_image("badg");
    w->img_84 = (short)thrashed_find_or_load_image("32bi");
    if ((g_render_flags & 1) != 0) {
        *(short *)&g_img_7419e8 = (short)thrashed_find_or_load_image("badd");
        *((short *)&g_img_7419e8 + 1) = (short)thrashed_find_or_load_image("whld");
    }
}

/* clamp helper of the key handlers: 0 .. n-1 (the original clamps to count-1 even when that is negative) */

/* drop-down keys: closed: Enter/Right opens; open: Up/Down/PgUp/PgDn move the selection and scroll
   window (+0x7c top, +0x7e last), Enter/Left accept when the mouse is inside, ESC or anything else closes */
/* 0x4ae8f0 */
int fewid_dropdown_key(MenuEntryCascade *w, MenuScreen *arg, unsigned short key)
{
    int ret = 0, count, old, vis, v;
    int *idxp;
    void *list, *ptr;
    unsigned short k = key;
    int accept = 0, close = 0;
    (void)arg;   /* saved by the original but never used */
    list = ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
    ptr = ui_multgrid_get_ptr(PFIELD(MenuEntryHeader, &w->hdr, listname));
    if (list == 0)
        return 0;
    old = *idxp;
    count = ui_multgrid_count_entries(PFIELD(MenuEntryHeader, &w->hdr, listname));
    vis = w->maxvisitem;
    if (count < vis)
        vis = count;
    W16(w, 0x7a) = (short)vis;
    if (w->unk_64 == 0) {
        if (k == 0xd || k == 0x4d00) {
            ret = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            w->unk_64 = 1;
            w->cur_index = (short)*idxp;
            if (w->cur_index < W16(w, 0x7a)) {
                w->unk_7c = 0;
                w->last_visible = (short)(w->unk_7c + W16(w, 0x7a) - 1);
            } else {
                w->last_visible = w->cur_index;
                w->unk_7c = (short)(w->last_visible - (W16(w, 0x7a) - 1));
            }
            fewid_dropdown_layout(w);
        }
        goto tail;
    }
    if (k < 0x4900) {
        if (k < 0x1b) {
            accept = (k == 0xd);
            if (!accept)
                goto tail;
        } else if (k > 0x1b) {
            if (k == 0x4800) {                 /* up */
                w->cur_index = (short)(w->cur_index - 1);
                v = w->cur_index;
                w->cur_index = (short)CLAMP0(v, count);
                if (w->cur_index < w->unk_7c) {
                    w->last_visible = (short)(w->last_visible - 1);
                    w->unk_7c = (short)(w->unk_7c - 1);
                }
                mouse_set_position(w, w->hdr.rect_x + w->hdr.rect_w / 2,
                                   w->hdr.rect_y + (w->cur_index - w->unk_7c) * 0x10 + 0xf);
            }
            goto tail;
        } else {
            close = 1;                         /* ESC */
        }
    } else {
        if (k < 0x4901) {                      /* page up */
            w->cur_index = (short)(w->cur_index - W16(w, 0x7a));
            v = w->cur_index;
            w->cur_index = (short)CLAMP0(v, count);
            if (w->cur_index < w->unk_7c) {
                w->unk_7c = (short)(w->unk_7c - W16(w, 0x7a));
                v = w->unk_7c;
                w->unk_7c = (short)CLAMP0(v, count);
                w->last_visible = (short)(w->unk_7c + W16(w, 0x7a) - 1);
            }
            mouse_set_position(w, w->hdr.rect_x + w->hdr.rect_w / 2,
                               w->hdr.rect_y + (w->cur_index - w->unk_7c) * 0x10 + 0xf);
            goto tail;
        }
        if (k > 0x4fff) {
            if (k < 0x5001) {                  /* down */
                w->cur_index = (short)(w->cur_index + 1);
                v = w->cur_index;
                w->cur_index = (short)CLAMP0(v, count);
                if (w->last_visible < w->cur_index) {
                    w->last_visible = (short)(w->last_visible + 1);
                    w->unk_7c = (short)(w->unk_7c + 1);
                }
                mouse_set_position(w, w->hdr.rect_x + w->hdr.rect_w / 2,
                                   w->hdr.rect_y + (w->cur_index - w->unk_7c) * 0x10 + 0xf);
            } else if (k == 0x5100) {          /* page down */
                w->cur_index = (short)(w->cur_index + W16(w, 0x7a));
                v = w->cur_index;
                w->cur_index = (short)CLAMP0(v, count);
                if (w->last_visible < w->cur_index) {
                    w->last_visible = (short)(w->last_visible + W16(w, 0x7a));
                    v = w->last_visible;
                    w->last_visible = (short)CLAMP0(v, count);
                    w->unk_7c = (short)(w->last_visible - (W16(w, 0x7a) - 1));
                    v = w->unk_7c;
                    w->unk_7c = (short)CLAMP0(v, count);
                }
                mouse_set_position(w, w->hdr.rect_x + w->hdr.rect_w / 2,
                                   w->hdr.rect_y + (w->cur_index - w->unk_7c) * 0x10 + 0xf);
            }
            goto tail;
        }
        accept = (k == 0x4b00);                /* left */
        if (!accept)
            goto tail;
    }
    if (accept) {
        if (mouse_point_in_packed_rect(&w->hdr.rect_y) != 0 &&
            (ptr == 0 || *(short *)((char *)ptr + w->cur_index * 2) != 0)) {
            ret = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            w->unk_64 = 0;
            *idxp = w->cur_index;
            fewid_dropdown_layout(w);
            goto tail;
        }
    }
    (void)close;
    ret = 2;
    racesnd_play_frontend_sfx(0x25, 0x7f);
    w->unk_64 = 0;
    fewid_dropdown_layout(w);
tail:
    if (old != *idxp && WFN(w, 0x58) != 0)
        ((void (*)(MenuEntryCascade *, MenuEntryCascade *))WFN(w, 0x58))(w, w);   /* the original passes w twice (EDX = w) */
    return ret;
}

/* open drop-down hit rect: widest item + arrow room; closed: fewid_arrow_layout */
/* 0x4aee90 */
int fewid_dropdown_layout(MenuEntryCascade *w)
{
    int info[3];
    void *list;
    int arrow_w, j, tw;
    char *t;

    list = ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), info);
    if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "tracks") != 0 && nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "rectrk") != 0)
        arrow_w = 0xf;
    else
        arrow_w = 0x23;
    if (w->unk_64 != 0 && list != 0) {
        w->hdr.rect_w = 0x28;
        for (j = 0; *(short *)((char *)list + j * 2) != 0; j++) {
            t = text_get((int)*(short *)((char *)list + j * 2));
            tw = fe_text_width(t, 0);
            if (w->hdr.rect_w < (short)tw)
                w->hdr.rect_w = (short)tw;
        }
        if ((w->hdr.flags & 0x8000000) != 0) {
            tw = fe_text_width("(AAA)", 0);
            w->hdr.rect_w = (short)(w->hdr.rect_w + (short)tw + 10);
        }
        w->hdr.rect_w = (short)(w->hdr.rect_w + (short)arrow_w + 5);
        w->hdr.rect_h = (short)(W16(w, 0x7a) * 0x10 + 0xe);
        w->hdr.rect_x = (short)(w->hdr.x - w->hdr.rect_w);
        w->hdr.rect_y = (short)(w->hdr.y + 0x10);
        return 0;
    }
    fewid_arrow_layout(w);
    return 0;
}

/* check box: label, outlined 19x18 box (left or right of the label), inner square when set */
/* 0x4af000 */
int fewid_checkbox_draw(MenuEntryCheckbox *w, int selected)
{
    unsigned int c1, c2;
    int off = 0, bx, x, y;

    if (selected == 0) {
        c1 = 0xffffe440;
        c2 = 0xffffff50;
    } else {
        c1 = 0xffffffff;
        c2 = 0xffffffff;
    }
    x = w->hdr.x;
    y = w->hdr.y;
    if (w->box_position == 0) {
        fe_draw_text_aligned((unsigned char *)w->text, x + 0x16, y, 0, 0, c1);
        bx = x + 2;
    } else {
        fe_draw_text_aligned((unsigned char *)w->text, x, y, 0, 0, c1);
        off = (short)fe_text_width(w->text, 0) + 10;
        bx = x + off;
    }
    thrashed_fill_rect_with_outline(bx, y, 0x13, 0x12);
    if (w->value != 0)
        thrashed_fill_rect_gradient_xy(x + 7 + off, y + 7, off + x + 0xe, y + 0xe, c2, c2, c2, c2);
    return 0;
}

/* Enter toggles the check box (sfx 0x25), returns 2 */
/* 0x4af130 */
int fewid_checkbox_key(MenuEntryCheckbox *w, MenuScreen *arg, short key)
{
    (void)arg;
    if (key != 0xd)
        return 0;
    racesnd_play_frontend_sfx(0x25, 0x7f);
    w->value = (unsigned short)(w->value == 0);
    return 2;
}

/* 0x4af190 */
MenuEntry *fewid_stub_ret_arg_4af190(MenuEntry *w)
{
    return w;
}

/* 0x4af1b0 */
int fewid_checkbox_layout(MenuEntryCheckbox *w)
{
    short off = 0;

    if (w->box_position != 0)
        off = (short)((short)fe_text_width(w->text, 0) + 10);
    w->hdr.rect_x = (short)(w->hdr.x + off);
    w->hdr.rect_y = w->hdr.y;
    w->hdr.rect_h = 0x1d;
    w->hdr.rect_w = (short)((short)fe_text_width(w->text, 0) + 0x13);
    return 0;
}

/* 200x200 beveled box with a centered caption (the first fe_text_width result is unused) */
/* 0x4af240 */
int fewid_caption_box_draw(MenuEntry *w, int selected)
{
    unsigned int color;
    short y, x;

    if (selected == 0)
        color = 0xff34f9d5;
    else
        color = 0xffffffff;
    y = w->hdr.y;
    x = w->hdr.x;
    fe_text_select_font(0);
    fe_text_width(WPTR(w, 0x58), 0);
    thrashed_draw_beveled_rect(x, y, 200, 200, 0xa0000060, 0xa0000050, 0xd0000020, 0xd0000010);
    fe_draw_text_aligned((unsigned char *)WPTR(w, 0x58), x + 100, y + 2, 0, 5, color);
    return 0;
}

/* 0x4af2f0 */
MenuEntry *fewid_stub_ret_arg_4af2f0(MenuEntry *w)
{
    return w;
}

/* game list init: reset state, 10 rows by default, arrow images, registers the widget */
/* 0x4af310 */
void fewid_gamelist_init(MenuEntrySelectlist *w)
{
    w->unk_60 = 0;
    w->unk_68 = 0;
    if (w->maxvis == 0)
        w->maxvis = 10;
    w->top_row = 0;
    w->last_row = (short)(w->maxvis - 1);
    w->unk_64 = 0;
    w->img_74 = (short)thrashed_find_or_load_image("bup1");
    w->img_76 = (short)thrashed_find_or_load_image("bdn1");
    w->img_78 = (short)thrashed_find_or_load_image("yup1");
    w->img_7a = (short)thrashed_find_or_load_image("ydn1");
    w->items = 0;
    (*(void * *)&g_gamelist) = w;
}

/* 0x4af3d0 */
MenuEntry *fewid_stub_ret_arg_4af3d0(MenuEntry *w)
{
    return w;
}

/* 0x4af3f0 */
void fewid_gamelist_free(MenuEntrySelectlist *w)
{
    if (w->items != 0) {
        mem_free(w->items);
        w->items = 0;
    }
    w->unk_60 = 0;
    w->unk_64 = 0;
    (*(void * *)&g_gamelist) = 0;
}

/* framed game list: title, visible rows (selected one highlighted), scroll arrows */
/* 0x4af450 */
int fewid_gamelist_draw(MenuEntrySelectlist *w, int selected)
{
    unsigned int color;
    int h, yy, i;
    float frame[4];

    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    if (ui_is_active() != 0)
        return 0;
    if (fewid_trans_is_idle() == 0)
        return 0;
    if (selected == 0)
        color = 0xff34f9d5;
    else
        color = 0xffffffff;
    fewid_gamelist_layout(w);
    h = w->maxvis * 0x10;
    if (h <= w->hdr.rect_h)
        h = w->hdr.rect_h;
    /* frame rect {top, left, bottom, right} as floats (Ghidra hid it) */
    frame[0] = (float)w->hdr.rect_y;
    frame[1] = (float)(w->hdr.rect_x - 10);
    frame[3] = (float)(w->hdr.rect_x + 10 + w->hdr.rect_w);
    frame[2] = (float)(w->hdr.rect_y + h);
    ui_set_alpha(0xff);
    ui_draw_frame(frame);
    if (w->text != 0)
        fe_draw_text_aligned((unsigned char *)w->text, w->hdr.x + 0x1a + w->hdr.rect_w / 2, w->hdr.y + 0x13,
                             0, 2, color | 0xff000000);
    if (w->unk_64 == 0) {
        if (w->emptytext != 0) {
            yy = w->hdr.rect_y + 0x39;
            for (i = 0; i < w->maxvis; i++) {
                fe_draw_text_aligned((unsigned char *)w->emptytext, w->hdr.rect_x + 10, yy, 0, 0, 0xff004a96);
                yy += 0x10;
            }
        }
    } else {
        yy = w->hdr.rect_y + 0x39;
        for (i = W16(w, 0x70); i < w->unk_64 && i <= w->last_row; i++) {
            if (i == w->unk_68)
                color = 0xffffffff;
            else
                color = 0xff34f9d5;
            fe_draw_text_aligned(*(unsigned char **)PSLOT(SelItem, (char *)w->items + i * PSIZE(SelItem), 0x0), w->hdr.rect_x + 10, yy, 0, 0, color);
            yy += 0x10;
        }
        if (w->emptytext != 0) {
            for (; yy < w->hdr.rect_y + h; yy += 0x10)
                fe_draw_text_aligned((unsigned char *)w->emptytext, w->hdr.rect_x + 10, yy, 0, 0, 0xff004a96);
        }
    }
    if (w->top_row != 0) {
        short img = mouse_point_in_packed_rect(&W16(w, 0x7c)) ? w->img_78 : w->img_74;

        thrashed_draw_image(img, W16(w, 0x7e), W16(w, 0x7c));
    }
    if (w->last_row < w->unk_64 - 1) {
        short img = mouse_point_in_packed_rect(&W16(w, 0x84)) ? w->img_7a : w->img_76;

        thrashed_draw_image(img, W16(w, 0x86), W16(w, 0x84));
    }
    return 0;
}

/* 0x4af780 */
int fewid_stub_ret0_4af780(void)
{
    return 0;
}


/* keeps the mouse pointer on the selected row (x = middle of the rect, y = row centre) */
#define GL_MOUSE_TO_SEL(w) \
    mouse_set_position((w), (w)->hdr.rect_x + (w)->hdr.rect_w / 2, \
                       ((w)->unk_68 - (w)->top_row) * 0x10 + (w)->hdr.rect_y + 0x39 + 8)

/* click/key on the game list: arrows scroll, Enter on a row selects it (second click within 125 ticks
   on the network screens runs the "select"/"join" button's callback), up/down/page keys move the
   selection and the mouse pointer; callback +0x90 gets (w, selection) afterwards. */
/* 0x4af7a0 */
int fewid_gamelist_click(MenuEntrySelectlist *w, MenuScreen *arg, unsigned short key)
{
    MenuScreen *scr = arg;
    int ret = 2, picked = 0, count = w->unk_64, row, v, now, last;
    MenuEntry *e;

    if (w->items == 0 || w->unk_64 == 0)
        return 0;
    fewid_gamelist_layout(w);
    if (key == 0xd) {
        if (mouse_point_in_packed_rect(&W16(w, 0x7c)) != 0) {
            g_gl_lastclick = 0;
            w->top_row--;
            fewid_gamelist_layout(w);
            return 2;
        }
        if (mouse_point_in_packed_rect(&W16(w, 0x84)) != 0) {
            g_gl_lastclick = 0;
            w->top_row++;
            fewid_gamelist_layout(w);
            return 2;
        }
    }
    if (key < 0x4800) {
        if (key < 0xd)
            return 0;
        if (key > 0xd)
            return 0;
        row = mouse_get_row_at_y(w->hdr.rect_y + 0x39, 0x10);
        if (row >= 0 && row < W16(w, 0x6e) && row < w->unk_64 && w->top_row + row != w->unk_68) {
            w->unk_68 = row + w->top_row;
            v = w->unk_68;
            w->unk_68 = CLAMP0(v, count);
            w->unk_60 = w->unk_68;
        }
        if (g_gl_dblclick != 0) {
            now = g_ticks;
            if (g_gl_lastitem != w->unk_68)
                g_gl_lastclick = 0;
            last = g_gl_lastclick;
            g_gl_lastitem = w->unk_68;
            if (last == 0) {
                g_gl_lastclick = now;
            } else if (last + 0x7d < now) {
                g_gl_lastclick = now;
            } else {
                g_gl_lastclick = 0;
                picked = 1;
                if (strcmp(PFIELD(MenuEntryHeader, &w->hdr, codelink), "gamelist") == 0) {
                    e = 0;
                    if (strcmp(scr->name, "rnetname") == 0 && (e = ui_find_entry_by_name(scr, "select")) != 0)
                        goto found;
                    if (strcmp(scr->name, "rnetmain") == 0 && (e = ui_find_entry_by_name(scr, "join")) != 0)
                        goto found;
                    if (strcmp(scr->name, "rnetloby") == 0 && (e = ui_find_entry_by_name(scr, "join")) != 0)
                        goto found;
                    if (strcmp(scr->name, "ipx") == 0 && (e = ui_find_entry_by_name(scr, "joingame")) != 0)
                        goto found;
                    goto tail;
found:
                    ret = ((int (*)(MenuEntry *, MenuEntry *))WFN(e, 0x84))(e, e);
                    v = scr->first_entry;
                    while (g_menu_entries[v].hdr.kind != 0) {
                        if (&g_menu_entries[v] == e) {
                            scr->selected = (short)(v - scr->first_entry);
                            return ret;
                        }
                        v++;
                    }
                }
            }
        }
    } else if (key == 0x4800) {                /* up */
        w->unk_68--;
        v = w->unk_68;
        w->unk_68 = CLAMP0(v, count);
        if (w->top_row > w->unk_68) {
            w->last_row--;
            w->top_row--;
        }
        GL_MOUSE_TO_SEL(w);
    } else if (key < 0x5000) {
        if (key != 0x4900)
            return 0;                          /* page up */
        w->unk_68 -= W16(w, 0x6e);
        v = w->unk_68;
        w->unk_68 = CLAMP0(v, count);
        if (w->top_row > w->unk_68) {
            w->top_row = (short)(w->top_row - W16(w, 0x6e));
            v = w->top_row;
            w->top_row = (short)CLAMP0(v, count);
            w->last_row = (short)(w->top_row + W16(w, 0x6e) - 1);
        }
        GL_MOUSE_TO_SEL(w);
    } else if (key == 0x5000) {                /* down */
        w->unk_68++;
        v = w->unk_68;
        w->unk_68 = CLAMP0(v, count);
        if (w->last_row < w->unk_68) {
            w->last_row++;
            w->top_row++;
        }
        GL_MOUSE_TO_SEL(w);
    } else {
        if (key != 0x5100)
            return 0;                          /* page down */
        w->unk_68 += W16(w, 0x6e);
        v = w->unk_68;
        w->unk_68 = CLAMP0(v, count);
        if (w->last_row < w->unk_68) {
            w->last_row = (short)(w->last_row + W16(w, 0x6e));
            v = w->last_row;
            w->last_row = (short)CLAMP0(v, count);
            w->top_row = (short)(w->last_row - (W16(w, 0x6e) - 1));
            v = w->top_row;
            w->top_row = (short)CLAMP0(v, count);
        }
        GL_MOUSE_TO_SEL(w);
    }
tail:
    if (!picked && WFN(w, 0x90) != 0)
        ((void (*)(MenuEntrySelectlist *, int, MenuEntrySelectlist *))WFN(w, 0x90))(w, w->unk_68, w);
    return ret;
}

/* visible window of the list, hit rect 200 wide, scroll arrow rects at +0x7c / +0x84 */
/* 0x4afed0 */
int fewid_gamelist_layout(MenuEntrySelectlist *w)
{
    int v;

    v = w->maxvis;
    if (w->unk_64 < v)
        v = w->unk_64;
    W16(w, 0x6e) = (short)v;
    w->last_row = (short)(w->top_row + W16(w, 0x6e) - 1);
    w->hdr.rect_x = w->hdr.x;
    w->hdr.rect_y = w->hdr.y;
    w->hdr.rect_w = 200;
    w->hdr.rect_h = (short)(w->maxvis * 0x10 + 0x39);
    v = w->top_row;
    if (w->unk_68 < v)
        w->unk_68 = v;
    v = w->last_row;
    if (v < w->unk_68)
        w->unk_68 = v;
    W16(w, 0x7e) = (short)(w->hdr.rect_x + w->hdr.rect_w - 0x10);
    W16(w, 0x7c) = (short)(w->hdr.rect_y + 2);
    if (w->top_row == 0) {
        W16(w, 0x82) = 0;
        W16(w, 0x80) = 0;
    } else {
        W16(w, 0x82) = 0x10;
        W16(w, 0x80) = 0x10;
    }
    W16(w, 0x86) = (short)(w->hdr.rect_x + w->hdr.rect_w - 0x10);
    W16(w, 0x84) = (short)(w->hdr.rect_y + w->hdr.rect_h - 0x12);
    if (w->last_row < w->unk_64 - 1) {
        W16(w, 0x8a) = 0x10;
        W16(w, 0x88) = 0x10;
    } else {
        W16(w, 0x8a) = 0;
        W16(w, 0x88) = 0;
    }
    return 0;
}


/* draws the pop-up list: open = rows with highlight + scroll arrows (the window also scrolls while the
   mouse is outside it, at most every 16 ticks); closed = the chosen text. Then the button image, the
   side text (car class / track name, or a clipped copy of the text when it is wider than 200) and the
   title text. special = the 1-player track lists (two status icons per row). */
/* 0x4b0080 */
int fewid_popuplist_draw(MenuEntryDroplist *w, int selected)
{
    int ret_flag = 0, off_y = 0, off_x = 0x6d, text_x = 0xc;
    int special, rowoff, count, row, y, x, r, v, saved, item, slot, h2, carid, tw;
    int xoff, yoff, x2, y2;
    char *list, *ptr, *pair1 = 0, *pair2 = 0;
    unsigned int *values;
    int *idxp;
    int tmp;
    unsigned int color, tint, rowcol, pulse;
    unsigned char *label;

    if (g_edit_align != 0 && g_cfg_661980 != 0)
        return 0;
    special = (g_conntype == 0 && g_trackmode == 3 &&
               (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "tracks") == 0 || nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "rectrk") == 0));
    if (special) {
        rowoff = 0x23;
        pair1 = (char *)ui_list_get_pair_array(1);
        pair2 = (char *)ui_list_get_pair_array(2);
    } else {
        rowoff = 0xf;
    }
    ptr = (char *)ui_multgrid_get_ptr(PFIELD(MenuEntryHeader, &w->hdr, listname));
    values = (unsigned int *)(ui_multgrid_get_value(PFIELD(MenuEntryHeader, &w->hdr, listname)));
    list = (char *)ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
    if (list == 0)
        return 0;
    if (idxp == 0) {
        tmp = W16(w, 0x76);
        idxp = &tmp;
    }
    if (list != 0 && idxp != 0)
        W16(w, 0x76) = (short)*idxp;
    if (W16(w, 0x60) != 0)
        w->hdr.flags |= 0x20;
    else
        w->hdr.flags &= ~0x20u;
    xoff = ((w->hdr.flags & 0x10000000) != 0) ? 0x8c : 0xe2;
    yoff = 0;
    ret_flag = 1;
    off_x = 100;
    count = ui_multgrid_count_entries(PFIELD(MenuEntryHeader, &w->hdr, listname));
    v = W16(w, 0x78);
    if (count < v)
        v = count;
    W16(w, 0x7a) = (short)v;
    if (W16(w, 0x60) == 0) {
        WPTR(w, 0x5c) = text_get(((short *)list)[*idxp]);
        W16(w, 0x76) = (short)*idxp;
    } else {
        row = mouse_get_row_at_y(w->hdr.rect_y, 0x10);
        if (row < 0 || W16(w, 0x7a) <= row) {
            /* mouse above / below the open list: scroll the window, rate limited */
            int now = g_ticks;
            if (g_pd_lastscroll + 0x10 < now) {
                saved = W16(w, 0x7c);
                g_pd_lastscroll = now;
                if (row < 0) {
                    v = W16(w, 0x7c) - 1;
                    v = CLAMP0(v, count);
                    W16(w, 0x7c) = (short)v;
                    W16(w, 0x7e) = (short)(W16(w, 0x7c) + W16(w, 0x7a) - 1);
                } else if (W16(w, 0x7a) <= row) {
                    v = W16(w, 0x7e) + 1;
                    v = CLAMP0(v, count);
                    W16(w, 0x7e) = (short)v;
                    W16(w, 0x7c) = (short)(W16(w, 0x7e) - (W16(w, 0x7a) - 1));
                }
                if (W16(w, 0x7c) != saved)
                    racesnd_play_frontend_sfx(0x24, 0x7f);
            }
        } else if (mouse_point_in_packed_rect(&w->hdr.rect_y) != 0) {
            if (row + W16(w, 0x7c) != W16(w, 0x76)) {
                W16(w, 0x76) = (short)(row + W16(w, 0x7c));
                v = W16(w, 0x76);
                W16(w, 0x76) = (short)CLAMP0(v, count);
            }
        }
        if (W16(w, 0x76) < W16(w, 0x7c))
            W16(w, 0x76) = W16(w, 0x7c);
        if (W16(w, 0x7e) < W16(w, 0x76))
            W16(w, 0x76) = W16(w, 0x7e);
        thrashed_fill_rect_gradient_wh(w->hdr.rect_x, w->hdr.rect_y, w->hdr.rect_w, w->hdr.rect_h,
                                       0xc0120b37, 0xc015113c, 0xc00f0532, 0xc0120b37);
        y = w->hdr.rect_y;
        for (r = W16(w, 0x7c); ((short *)list)[r] != 0 && r <= W16(w, 0x7e); r++) {
            label = (unsigned char *)text_get(((short *)list)[r]);
            item = 1;
            rowcol = 0xff34f9d5;
            if (ptr != 0)
                item = ((short *)ptr)[r];
            if (values != 0)
                rowcol = values[r];
            rowcol |= 0xff000000;
            if (W16(w, 0x76) == r && item != 0) {
                thrashed_fill_rect_gradient_wh(w->hdr.rect_x, y, w->hdr.rect_w, 0x10,
                                               0x800851c5, 0x800851c5, 0x800851c5, 0x800851c5);
                color = 0xffffffff;
            } else {
                color = rowcol;
                if (item == 0)
                    color = 0xff908080;
            }
            fe_draw_text_aligned(label, w->hdr.rect_x + rowoff, y, 0, 0, color);
            if (special) {
                if ((g_render_flags & 1) == 0) {
                    tint = (((short *)pair1)[r] == 2) ? 0xffffffff : 0xa0a0a0a0;
                    if (((short *)pair1)[r] != 0)
                        thrashed_draw_image_tinted(W16(w, 0x80), w->hdr.rect_x + rowoff - 0x21, y + 2, tint);
                    tint = (((short *)pair2)[r] == 2) ? 0xffffffff : 0xa0a0a0a0;
                    if (((short *)pair2)[r] != 0)
                        thrashed_draw_image_tinted(W16(w, 0x82), w->hdr.rect_x + rowoff - 0x11, y + 2, tint);
                } else {
                    if (((short *)pair1)[r] != 0) {
                        slot = (((short *)pair1)[r] == 2) ? W16(w, 0x80) : g_img_7419ea;
                        thrashed_draw_image_tinted(slot, w->hdr.rect_x + rowoff - 0x21, y + 2, 0xffffffff);
                    }
                    if (((short *)pair2)[r] != 0) {
                        slot = (((short *)pair2)[r] == 2) ? W16(w, 0x82) : (*(short *)&g_img_7419e8);
                        thrashed_draw_image_tinted(slot, w->hdr.rect_x + rowoff - 0x11, y + 2, 0xffffffff);
                    }
                }
            }
            if (item != 0 && (w->hdr.flags & 0x8000000) != 0)
                fewid_draw_car_class_label(r, PFIELD(MenuEntryHeader, &w->hdr, listname), w->hdr.rect_x + w->hdr.rect_w, y, 1);
            y += 0x10;
        }
        h2 = (w->hdr.rect_h - 0x1e) / 2;
        if (h2 > 0) {
            thrashed_fill_rect_gradient_wh(w->hdr.rect_w + w->hdr.rect_x, w->hdr.rect_y, 0x10, 0xf,
                                           0xff0851c5, 0xff0851c5, 0xff0851c5, 0xff0851c5);
            thrashed_fill_rect_gradient_wh(w->hdr.rect_w + w->hdr.rect_x, w->hdr.rect_y + 0xf, 0x10, h2,
                                           0xff0851c5, 0xff0851c5, 0xff0a1a5a, 0xff0a1a5a);
            thrashed_fill_rect_gradient_wh(w->hdr.rect_w + w->hdr.rect_x, w->hdr.rect_y + 0xf + h2, 0x10, h2,
                                           0xff0a1a5a, 0xff0a1a5a, 0xff0851c5, 0xff0851c5);
        }
        row = mouse_get_row_at_y(w->hdr.rect_y, 0x10);
        if (W16(w, 0x7c) != 0)
            thrashed_draw_image(row < 0 ? W16(w, 0x70) : W16(w, 0x6c), w->hdr.rect_w + w->hdr.rect_x,
                                w->hdr.rect_y + 2);
        if (W16(w, 0x7e) < count - 1)
            slot = (row < W16(w, 0x7a)) ? W16(w, 0x6e) : W16(w, 0x72);
        else
            slot = W16(w, 0x74);
        thrashed_draw_image(slot, w->hdr.rect_w + w->hdr.rect_x, w->hdr.rect_h + w->hdr.rect_y - 0x10);
    }
    x = w->hdr.x;
    y = w->hdr.y;
    if (selected == 0) {
        thrashed_draw_image(W16(w, 0x62), x, y);
    } else {
        pulse = (unsigned int)fewid_pulse_color(0xff);
        fewid_pulse_tick();
        thrashed_draw_image(W16(w, 0x64), x, y);
        if (W16(w, 0x66) != 0 && ui_is_active() == 0 && (g_render_flags & 1) == 0) {
            if (ret_flag == 0) {                   /* never taken: ret_flag is always 1 here */
                hook_stub_return_arg3(0xe, 1, "not anchored?\n");
                x2 = x + 100;
                y2 = y;
            } else {
                x2 = x - 2;
                y2 = y - 5;
            }
            thrashed_draw_image_tinted(W16(w, 0x66), x2, y2, pulse);
        }
        thrashed_draw_image(W16(w, 0x68), x + xoff, y + yoff);
    }
    fe_text_select_font(0);
    if (list != 0 && ret_flag != 0) {
        carid = -1;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "owned") == 0)
            carid = g_cur_caridx;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "circShowRoom") == 0)
            carid = *idxp;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "cars") == 0)
            carid = *idxp;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "car2") == 0)
            carid = *idxp;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "carCompare1") == 0)
            carid = *idxp;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "carCompare2") == 0)
            carid = *idxp;
        if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "opcars") == 0 && *idxp >= 5)
            carid = *idxp - 5;
        if (carid != -1) {
            fe_text_select_font(0);
            fe_text_set_param1(0.3f);
            fe_draw_text_aligned((unsigned char *)text_get(cardb_get_class(carid) + 0x2f4),
                                 x + off_x + 0x78, off_y + y - 1, 0, 1, 0xff0b5bc8);
            fe_text_set_param1(0.0f);
        } else if (nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "tracks") == 0 || nfs4_stricmp(PFIELD(MenuEntryHeader, &w->hdr, listname), "rectrk") == 0) {
            fe_text_select_font(0);
            fe_text_set_param1(0.3f);
            fe_draw_text_aligned((unsigned char *)text_get((((short *)&g_car_class_text_ids))[*idxp]),
                                 x + off_x + 0x78, off_y + y - 1, 0, 1, 0xff0b5bc8);
            fe_text_set_param1(0.0f);
            if (special) {
                r = *idxp;
                tint = (((short *)pair1)[r] == 2) ? 0xffffffff : 0xa0a0a0a0;
                if (((short *)pair1)[r] != 0)
                    thrashed_draw_image_tinted(W16(w, 0x80), x + 0x78, y + off_y + 1, tint);
                tint = (((short *)pair2)[r] == 2) ? 0xffffffff : 0xa0a0a0a0;
                if (((short *)pair2)[r] != 0)
                    thrashed_draw_image_tinted(W16(w, 0x82), x + 0x88, y + off_y + 1, tint);
            }
        } else {
            off_x += 0x19;
            tw = (short)fe_text_width(WPTR(w, 0x5c), 0);
            if (tw > 200) {
                screen_set_clip_rect(0, 0, x + off_x + 100, 0x1e0);
                fe_draw_text_aligned((unsigned char *)WPTR(w, 0x5c), x + off_x - 100, off_y + y - 1, 0, 0, 0xff0b5bc8);
                screen_set_clip_rect(0, 0, 0x280, 0x1e0);
                return 0;
            }
        }
    }
    color = 0xff34f9d5;
    if (selected != 0)
        color = 0xffffffff;
    color |= 0xff000000;
    if ((w->hdr.flags & 1) != 0)
        color = (color & 0xffffff) | 0x66000000;
    fe_draw_text_aligned((unsigned char *)WPTR(w, 0x5c), x + text_x, off_y + y - 1, 0, 3, color);
    if (W16(w, 0x60) != 0)
        thrashed_draw_image(W16(w, 0x6a), w->hdr.rect_x + w->hdr.rect_w - 6, w->hdr.y - 6);
    return 0;
}

/* open popup list: 3 = scroll up / 4 = scroll down when the mouse row is outside the window */
/* 0x4b0d60 */
int fewid_popuplist_edge_scroll(MenuEntryDroplist *w)
{
    int row, count, vis;

    if (w->unk_60 != 0) {
        row = mouse_get_row_at_y(w->hdr.rect_y, 0x10);
        count = ui_multgrid_count_entries(PFIELD(MenuEntryHeader, &w->hdr, listname));
        vis = w->maxvisitem;
        if (count < vis)
            vis = count;
        W16(w, 0x7a) = (short)vis;
        if (row < 0 && w->cur_index != 0)
            return 3;
        if (W16(w, 0x7a) <= row && w->last_visible < count - 1)
            return 4;
    }
    return 0;
}

/* 0x4b0e10 */
int fewid_flag80_set(MenuEntry *w)
{
    return (w->hdr.flags & 0x80000000) != 0;
}

/* if flag 0x80000000: snaps the widget to (0x184, 0x2d), or (0x184, 0x1a0) with flag 0x20000000 */
/* 0x4b0e40 */
MenuEntry *fewid_snap_pos_if_flag80(MenuEntry *w)
{
    if (fewid_flag80_set(w) != 0) {
        if ((w->hdr.flags & 0x20000000) == 0) {
            w->hdr.x = 0x184;
            w->hdr.y = 0x2d;
        } else {
            w->hdr.x = 0x184;
            w->hdr.y = 0x1a0;
        }
    }
    return w;
}

/* popup list init: default 2000 items, list count, image set chosen by flags 0x10/0x20 */
/* 0x4b0ea0 */
void fewid_popuplist_init(MenuEntryDroplist *w)
{
    short *cnt;
    void *list;
    char *name;

    if (w->maxvisitem == 0)
        w->maxvisitem = 2000;
    w->unk_60 = 0;
    list = ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&cnt);
    if (list != 0 && cnt != 0)
        w->list_count = *cnt;
    w->cur_index = w->list_count;
    w->last_visible = (short)(w->maxvisitem - 1);
    w->img_66 = 0;
    if ((w->hdr.flags & 0x20000000) == 0) {
        if ((w->hdr.flags & 0x10000000) == 0) {
            w->img_62 = (short)thrashed_find_or_load_image("mb01");
            w->img_64 = (short)thrashed_find_or_load_image("mb02");
            w->img_68 = (short)thrashed_find_or_load_image("but5");
            name = "cgl2";
        } else {
            w->img_62 = (short)thrashed_find_or_load_image("B_pu");
            w->img_64 = (short)thrashed_find_or_load_image("bpuh");
            w->img_68 = (short)thrashed_find_or_load_image("but5");
            name = "cgl2";
        }
    } else {
        w->img_62 = (short)thrashed_find_or_load_image("ib01");
        w->img_64 = (short)thrashed_find_or_load_image("ib02");
        w->img_68 = (short)thrashed_find_or_load_image("ibt5");
        name = "igl2";
    }
    w->img_66 = (short)thrashed_find_or_load_image(name);
    w->img_6a = (short)thrashed_find_or_load_image("32bi");
    w->img_74 = (short)thrashed_find_or_load_image("dda3");
    w->img_6c = (short)thrashed_find_or_load_image("uda1");
    w->img_6e = (short)thrashed_find_or_load_image("dda1");
    w->img_70 = (short)thrashed_find_or_load_image("uda2");
    w->img_72 = (short)thrashed_find_or_load_image("dda2");
    w->img_80 = (short)thrashed_find_or_load_image("weel");
    w->img_82 = (short)thrashed_find_or_load_image("badg");
    if ((g_render_flags & 1) != 0) {
        *(short *)&g_img_7419e8 = (short)thrashed_find_or_load_image("badd");
        *((short *)&g_img_7419e8 + 1) = (short)thrashed_find_or_load_image("whld");
    }
}


/* keeps the mouse pointer on the selected row of the open popup */
#define PL_MOUSE_TO_SEL(w) \
    mouse_set_position((w), (w)->hdr.rect_x + (w)->hdr.rect_w / 2, \
                       (w)->hdr.rect_y + (W16(w, 0x76) - W16(w, 0x7c)) * 0x10 + 8)

/* keys of the pop-up list. Closed: Left/Right step the selection (skipping empty entries when the
   second list exists), Enter opens it (selection saved in 0x7419e0). Open: Up/Down/PgUp/PgDn move
   the selection and the window (+0x7c first visible, +0x7e last visible), Enter/Esc close it.
   The +0x58 callback runs as cb(w, w) when the selection differs from the one at entry. */
/* 0x4b10b0 */
int fewid_popuplist_key(MenuEntryDroplist *w, MenuScreen *arg, unsigned short key)
{
    int ret = 0, old, count, vis, n, v;
    int *idxp;
    int tmp;
    short *list, *ptr;
    (void)arg;   /* saved by the original but never used */
    list = (short *)ui_multgrid_get_list(PFIELD(MenuEntryHeader, &w->hdr, listname), (int *)&idxp);
    ptr = (short *)ui_multgrid_get_ptr(PFIELD(MenuEntryHeader, &w->hdr, listname));
    if (list == 0)
        return 0;
    if (idxp == 0) {
        tmp = W16(w, 0x76);
        idxp = &tmp;
    }
    old = *idxp;
    count = ui_multgrid_count_entries(PFIELD(MenuEntryHeader, &w->hdr, listname));
    vis = W16(w, 0x78);
    if (count < vis)
        vis = count;
    W16(w, 0x7a) = (short)vis;
    if (W16(w, 0x60) == 0) {
        if (key == 0x4b00) {                       /* left: previous non-empty entry */
            ret = 2;
            W16(w, 0x76) = (short)*idxp;
            W16(w, 0x76)--;
            if (W16(w, 0x76) < 0)
                W16(w, 0x76) = (short)(count - 1);
            if (ptr != 0) {
                n = count;
                while (ptr[W16(w, 0x76)] == 0 && --n != -1) {
                    W16(w, 0x76)--;
                    if (W16(w, 0x76) < 0)
                        W16(w, 0x76) = (short)(count - 1);
                }
            }
            *idxp = W16(w, 0x76);
        } else if (key == 0x4d00) {                /* right: next non-empty entry */
            ret = 2;
            W16(w, 0x76) = (short)*idxp;
            W16(w, 0x76)++;
            if (W16(w, 0x76) >= count)
                W16(w, 0x76) = 0;
            if (ptr != 0) {
                n = count;
                for (;;) {
                    if (ptr[W16(w, 0x76)] != 0)
                        break;
                    if (--n == -1) {
                        *idxp = W16(w, 0x76);
                        goto tail;
                    }
                    W16(w, 0x76)++;
                    if (W16(w, 0x76) >= count)
                        W16(w, 0x76) = 0;          /* the original stores the (zero) entry value here */
                }
            }
            *idxp = W16(w, 0x76);
        } else if (key == 0xd) {                   /* open */
            ret = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            W16(w, 0x60) = 1;
            W16(w, 0x76) = (short)*idxp;
            g_pl_opensel = W16(w, 0x76);
            if (W16(w, 0x76) < W16(w, 0x7a)) {
                W16(w, 0x7c) = 0;
                W16(w, 0x7e) = (short)(W16(w, 0x7c) + W16(w, 0x7a) - 1);
            } else {
                W16(w, 0x7e) = W16(w, 0x76);
                W16(w, 0x7c) = (short)(W16(w, 0x7e) - (W16(w, 0x7a) - 1));
            }
            fewid_popuplist_layout(w);
            PL_MOUSE_TO_SEL(w);
        }
    } else if (key == 0xd) {
        if (mouse_point_in_packed_rect(&w->hdr.rect_y) != 0) {
            if (ptr == 0 || ptr[W16(w, 0x76)] != 0) {
                ret = 2;
                racesnd_play_frontend_sfx(0x25, 0x7f);
                W16(w, 0x60) = 0;
                *idxp = W16(w, 0x76);
                old = g_pl_opensel;
                fewid_popuplist_layout(w);
            }
        } else {
            ret = 2;
            racesnd_play_frontend_sfx(0x25, 0x7f);
            W16(w, 0x60) = 0;
            fewid_popuplist_layout(w);
        }
    } else if (key == 0x1b) {                      /* close */
        ret = 2;
        racesnd_play_frontend_sfx(0x25, 0x7f);
        W16(w, 0x60) = 0;
        fewid_popuplist_layout(w);
    } else if (key == 0x4800) {                    /* up */
        ret = 2;
        W16(w, 0x76)--;
        v = W16(w, 0x76);
        W16(w, 0x76) = (short)CLAMP0(v, count);
        if (W16(w, 0x76) < W16(w, 0x7c)) {
            W16(w, 0x7e)--;
            W16(w, 0x7c)--;
        }
        PL_MOUSE_TO_SEL(w);
    } else if (key == 0x4900) {                    /* page up */
        ret = 2;
        W16(w, 0x76) = (short)(W16(w, 0x76) - W16(w, 0x7a));
        v = W16(w, 0x76);
        W16(w, 0x76) = (short)CLAMP0(v, count);
        if (W16(w, 0x76) < W16(w, 0x7c)) {
            W16(w, 0x7c) = (short)(W16(w, 0x7c) - W16(w, 0x7a));
            v = W16(w, 0x7c);
            W16(w, 0x7c) = (short)CLAMP0(v, count);
            W16(w, 0x7e) = (short)(W16(w, 0x7c) + W16(w, 0x7a) - 1);
        }
        PL_MOUSE_TO_SEL(w);
    } else if (key == 0x5000) {                    /* down */
        ret = 2;
        W16(w, 0x76)++;
        v = W16(w, 0x76);
        W16(w, 0x76) = (short)CLAMP0(v, count);
        if (W16(w, 0x76) > W16(w, 0x7e)) {
            W16(w, 0x7e)++;
            W16(w, 0x7c)++;
        }
        PL_MOUSE_TO_SEL(w);
    } else if (key == 0x5100) {                    /* page down */
        ret = 2;
        W16(w, 0x76) = (short)(W16(w, 0x76) + W16(w, 0x7a));
        v = W16(w, 0x76);
        W16(w, 0x76) = (short)CLAMP0(v, count);
        if (W16(w, 0x76) > W16(w, 0x7e)) {
            W16(w, 0x7e) = (short)(W16(w, 0x7e) + W16(w, 0x7a));
            v = W16(w, 0x7e);
            W16(w, 0x7e) = (short)CLAMP0(v, count);
            W16(w, 0x7c) = (short)(W16(w, 0x7e) - (W16(w, 0x7a) - 1));
            v = W16(w, 0x7c);
            W16(w, 0x7c) = (short)CLAMP0(v, count);
        }
        PL_MOUSE_TO_SEL(w);
    }
tail:
    if (old != *idxp && WFN(w, 0x58) != 0)
        ((void (*)(MenuEntryDroplist *, MenuEntryDroplist *))WFN(w, 0x58))(w, w);
    return ret;
}

/* popup list hit rect: closed 0xf4 (0x97 with flag 0x10) x 16; open: rows*16+5, above with flag 0x20 */
/* 0x4b1850 */
int fewid_popuplist_layout(MenuEntryDroplist *w)
{
    if (w->unk_60 == 0) {
        if ((w->hdr.flags & 0x10000000) == 0) {
            w->hdr.rect_x = w->hdr.x;
            w->hdr.rect_y = w->hdr.y;
            w->hdr.rect_w = 0xf4;
        } else {
            w->hdr.rect_x = (short)(w->hdr.x + 6);
            w->hdr.rect_w = 0x97;
            w->hdr.rect_y = w->hdr.y;
        }
        w->hdr.rect_h = 0x10;
    } else {
        if ((w->hdr.flags & 0x10000000) == 0) {
            w->hdr.rect_x = (short)(w->hdr.x + 6);
            w->hdr.rect_w = 0xdb;
        } else {
            w->hdr.rect_x = (short)(w->hdr.x + 6);
            w->hdr.rect_w = 0x87;
        }
        w->hdr.rect_h = (short)(W16(w, 0x7a) * 0x10 + 5);
        if ((w->hdr.flags & 0x20000000) == 0) {
            w->hdr.rect_y = (short)(w->hdr.y + 0x10);
            return 0;
        }
        w->hdr.rect_y = (short)(w->hdr.y - 5 + W16(w, 0x7a) * -0x10);
    }
    return 0;
}
