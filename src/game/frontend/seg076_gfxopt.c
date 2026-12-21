/* seg076: graphics options screen (gfxopt_*): video mode table, settings backup, widget visibility rules. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* 0x114-byte video mode record, returned through a hidden pointer in ESI by gfxopt_copy_selected_mode_record
   (0x487880; sigfix row with convention keep, so nfs4_funcs.h has no conflicting prototype) */
typedef struct { int d[0x45]; } ModeRec;
ModeRec gfxopt_copy_selected_mode_record(void);

#define g_mode_rec(i)       ((int *)(&DAT_00727528 + (i) * 0x114))   /* id,w,h,bpp,flag,name[...] */

#define WFLAGS(w)           (*(unsigned char *)((char *)(w) + 8))
/* DAT_005b79c0 / DAT_005b79dc: entry pointers bound in a uibind table (pointer slots; int in datasyms.tsv) */
#define BOUND_ENTRY(v)      (*(void **)PSLOT_DATA(NFS4_BLK(v)))   /* widget word of a uibind entry (int in the data block; ptr64) */

/* enable the widget only if the selected mode record has +0x10 == 0 (clears bit0, sets it again if 0) */
/* 0x487500 */
int gfxopt_enable_if_mode_flag_clear(void *widget)
{
    ModeRec rec;

    rec = gfxopt_copy_selected_mode_record();
    WFLAGS(widget) &= 0xfe;
    if (rec.d[4] == 0)
        WFLAGS(widget) |= 1;
    return 0;
}

/* 0x487550 */
int gfxopt_hide_if_mode_flag_clear(void *widget)
{
    ModeRec rec;

    rec = gfxopt_copy_selected_mode_record();
    WFLAGS(widget) &= 0x7e;
    if (rec.d[4] == 0)
        WFLAGS(widget) |= 0x81;
    return 0;
}

/* 0x4875a0 */
int gfxopt_show_if_setting_is_1(void *widget)
{
    WFLAGS(widget) |= 0x80;
    if (g_lang == 1)
        WFLAGS(widget) &= 0x7f;
    return 0;
}

/* 0x4875d0 */
int gfxopt_disable_if_hw_flag(void *widget)
{
    if ((g_render_flags & 1) != 0)
        WFLAGS(widget) |= 1;
    return 0;
}

/* 0x4875f0 */
int gfxopt_hide_if_hw_flag(void *widget)
{
    if ((g_render_flags & 1) != 0)
        WFLAGS(widget) |= 0x80;
    return 0;
}

/* 0x487610 */
int gfxopt_disable_and_hide_if_hw_flag(void *widget)
{
    gfxopt_disable_if_hw_flag(widget);
    gfxopt_hide_if_hw_flag(widget);
    return 0;
}

/* 0x487630 */
int gfxopt_disable_if_not_hw_flag(void *widget)
{
    if ((g_render_flags & 1) == 0)
        WFLAGS(widget) |= 1;
    return 0;
}

/* 0x487650 */
int gfxopt_hide_if_not_hw_flag(void *widget)
{
    if ((g_render_flags & 1) == 0)
        WFLAGS(widget) |= 0x80;
    return 0;
}

/* 0x487670 */
int gfxopt_disable_and_hide_if_not_hw_flag(void *widget)
{
    gfxopt_disable_if_not_hw_flag(widget);
    gfxopt_hide_if_not_hw_flag(widget);
    return 0;
}

/* cancel: restore the settings from the backup; returns 3 */
/* 0x487690 */
int gfxopt_restore_settings(void)
{
    memcpy(&DAT_007c3d1c, &DAT_00728ab8, 0x13 * 4);
    g_gamma_applied = g_state_2e;
    return 3;
}

/* 0x4876d0 */
int gfxopt_restore_settings_refresh_gamma(void)
{
    MenuScreen *screen;

    memcpy(&DAT_007c3d1c, &DAT_00728ab8, 0x13 * 4);
    screen = menu_get_current_screen();
    gfxopt_refresh_gamma_slider(screen);
    g_gamma_applied = g_state_2e;
    return 3;
}

/* video mode enumeration callback: append a record (max 20), name "W x H x BPP" (+ " (z)" when flag) */
/* 0x487720 */
void gfxopt_add_mode_cb(int id, int w, int h, int bpp, int flag)
{
    int n = DAT_00727524;
    int *rec = g_mode_rec(n);
    char *name;

    if (DAT_00727524 < 0x14) {
        rec[0] = id;
        rec[1] = w;
        rec[2] = h;
        rec[3] = bpp;
        rec[4] = flag;
        name = (char *)&rec[5];
        sprintf(name, "%d x %d x %d", w, h, bpp);
        if (rec[4] != 0)
            strcat(name, " (z)");
        n = DAT_00727524;
        DAT_00727524 = n + 1;
        (&g_mode_ids)[n] = (short)(n + 0x95a);
    }
}

/* 0x487810 */
void gfxopt_enum_modes(void)
{
    DAT_00727524 = 0;
    memclear((&g_mode_ids), 0x2a);
    screen_enum_video_modes((void *)gfxopt_add_mode_cb);
}

/* enumerate, clamp the selected index and return its mode id */
/* 0x487840 */
int gfxopt_get_current_mode_id(void)
{
    gfxopt_enum_modes();
    if (DAT_007c3d20 >= DAT_00727524)
        DAT_007c3d20 = 0;
    return g_mode_rec(DAT_007c3d20)[0];
}

/* returns (through ESI) a copy of the selected mode record, clamping the selected index */
/* 0x487880 */
ModeRec gfxopt_copy_selected_mode_record(void)
{
    ModeRec rec;

    if (DAT_00727524 <= DAT_007c3d20)
        DAT_007c3d20 = 0;
    rec = *(ModeRec *)g_mode_rec(DAT_007c3d20);
    return rec;
}

/* select the mode with the given id (default: entry 0), set the selected width/height */
/* 0x4878f0 */
void gfxopt_select_mode_by_id(int id)
{
    int i;

    gfxopt_enum_modes();
    for (i = 0; i < DAT_00727524; i++) {
        if (g_mode_rec(i)[0] == id) {
            DAT_007c3d20 = i;
            g_sel_w = g_mode_rec(i)[1];
            g_sel_h = g_mode_rec(i)[3];
            return;
        }
    }
    g_sel_w = g_mode_rec(0)[1];
    DAT_007c3d20 = 0;
    g_sel_h = g_mode_rec(0)[3];
}

/* mode description text for the string id 0x95a + index */
/* 0x487990 */
char *gfxopt_get_mode_string(int string_id)
{
    return &DAT_0072753c + (string_id - 0x95a) * 0x114;
}

/* 0x4879c0 */
int gfxopt_return_zero_a(void)
{
    return 0;
}

/* 0x4879e0 */
int gfxopt_set_default_focus_a(MenuScreen *screen)
{
    screen->uibind_table = (void *)&DAT_005b781c;
    return 0;
}

/* screen enter: enumerate modes, clamp the index, back up the settings */
/* 0x487a00 */
int gfxopt_snapshot_settings(void)
{
    gfxopt_enum_modes();
    if (DAT_007c3d20 >= DAT_00727524)
        DAT_007c3d20 = 0;
    memcpy(&DAT_00728ab8, &DAT_007c3d1c, 0x13 * 4);
    return 0;
}

/* 0x487a50 */
int gfxopt_refresh_selected_size(void)
{
    gfxopt_enum_modes();
    g_sel_w = g_mode_rec(DAT_007c3d20)[1];
    g_sel_h = g_mode_rec(DAT_007c3d20)[3];
    return 0;
}

/* two buttons: first enabled only if DAT_008287cc && DAT_007c3d48; second shown/enabled likewise */
/* 0x487aa0 */
int gfxopt_update_option_buttons(void)
{
    void *w;

    w = BOUND_ENTRY(DAT_005b79c0);
    WFLAGS(w) |= 1;
    if (g_gfx_zbuf != 0 && g_cfg_7c3d48 != 0)
        WFLAGS(w) &= 0xfe;
    w = BOUND_ENTRY(DAT_005b79dc);
    WFLAGS(w) |= 0x81;
    if (g_gfx_zbuf != 0 && g_cfg_7c3d48 != 0)
        WFLAGS(w) &= 0x7e;
    return 0;
}

/* 0x487b00 */
int gfxopt_set_default_focus_b(MenuScreen *screen)
{
    screen->uibind_table = (void *)&DAT_005b788c;
    return 0;
}

/* gamma slider moved: gamma = slider value + const, stored when it changed */
/* 0x487b20 */
void gfxopt_gamma_slider_changed(void *slider)
{
    CC_F32 float g;

    g = slider_get_value(slider, 0) + DAT_005964fa;
    if (g != (*(float *)&g_state_2e)) {
        (*(float *)&g_state_2e) = g;
        (*(float *)&g_gamma_applied) = g;
    }
}

/* set the gamma slider from the setting (disabled when hw flag bit0) */
/* 0x487b60 */
void gfxopt_refresh_gamma_slider(MenuScreen *screen)
{
    MenuEntry *slider;

    slider = ui_find_entry_by_name(screen, "GAMMA_INTENSITY");
    if ((g_render_flags & 1) != 0) {
        *((unsigned char *)slider + 8) |= 1;
        return;
    }
    *(float *)((char *)slider + 0x70) = (*(float *)&g_state_2e) + DAT_00596512;
    slider_set_value(slider, *(float *)((char *)slider + 0x70), 0);
}

/* 0x487bc0 */
int gfxopt_screen_init(MenuScreen *screen)
{
    MenuEntry *e;

    if (g_gfx_fog == 0) {
        e = ui_find_entry_by_name(screen, "GRAPH_FOG");
        *((unsigned char *)e + 8) |= 1;
        e = ui_find_entry_by_name(screen, "GRAPH_FOG_CASCADE");
        *((unsigned char *)e + 8) |= 0x81;
    }
    gfxopt_refresh_gamma_slider(screen);
    memcpy(&DAT_00728ab8, &DAT_007c3d1c, 0x13 * 4);
    return 0;
}

/* 0x487c30 */
int gfxopt_return_zero_b(void)
{
    return 0;
}
