/* seg078: HUD options screens (hudopt_*): single/split screen dialog, per-player apply/cancel, image layout. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* 0x114-byte video mode record returned through a hidden ESI pointer by gfxopt_copy_selected_mode_record
   (0x487880, see the keep row of symbols/sigfix/seg076.tsv) */
typedef struct { int d[0x45]; } ModeRec;
ModeRec gfxopt_copy_selected_mode_record(void);

/* HUD view state records: 0x18 dwords each (single screen / split screen player 1 / player 2) */
#define HUD_REC_BYTES   0x60

/* dialog state (what the controls show) */

#define FL(e)           (*(unsigned char *)((char *)(e) + 8))
/* DAT_00728cd0: the HUD options screen (pointer slot; int in datasyms.tsv) */
#define HUD_SCREEN      (*(MenuScreen **)&DAT_00728cd0)
/* DAT_005b7c94: 40 x { name, x, y }; the name word is a pointer slot */
#define TBL_NAME(t, i)  (*(char **)PSLOT_DATA(&(t)[(i) * 3]))   /* t: in the data block (ptr64) */

/* set bits of the flags byte of the named entry (hide 0x80, disable 1) */
static void ent_set(MenuScreen *s, char *name, int bits)
{
    MenuEntry *e = ui_find_entry_by_name(s, name);

    if (e != NULL)
        FL(e) |= bits;
}

/* keep only the given bits of the flags byte of the named entry */
static void ent_keep(MenuScreen *s, char *name, int mask)
{
    MenuEntry *e = ui_find_entry_by_name(s, name);

    if (e != NULL)
        FL(e) &= mask;
}

/* copy the 0x60-byte record */
#define REC_COPY(dst, src)  memcpy((dst), (src), HUD_REC_BYTES)

/* enter: back up the view records, compute the layout flags, fill the dialog state */
/* 0x48b720 */
int hudopt_screen_init(MenuScreen *screen)
{
    MenuEntry *w;
    int split;
    int *rec_a, *rec_b;
    ModeRec mode;

    split = (g_conntype == 1);
    HUD_SCREEN = screen;
    if (split) {
        rec_a = (&g_hud_p1);
        rec_b = (&g_hud_p2);
    } else {
        rec_a = (&g_hud_view_state);
        rec_b = NULL;
    }
    REC_COPY((&bak_rec_a), rec_a);
    if (rec_b != NULL)
        REC_COPY((&bak_rec_b), rec_b);
    mode = gfxopt_copy_selected_mode_record();
    g_lowres = (mode.d[1] < 0x200);
    g_p1_has_cop = cardb_flag_0x10(g_cur_caridx);
    g_p2_has_cop = cardb_flag_0x10(g_s_carsel2);
    if (split) {
        dlg_player = 1;
        hudopt_update_entries(1, screen);
        memcpy((&dlg_copy), &dlg_view, 0x28);
    }
    dlg_player = 0;
    hudopt_update_entries(0, screen);
    w = ui_find_entry_by_name(screen, "maineffects");
    if (split)
        sprintf(*(char **)PSLOT(MenuEntry, w, 0x58), "gnbg");
    else
        sprintf(*(char **)PSLOT(MenuEntry, w, 0x58), "gbg2");
    fewid_image_load(w);
    return 0;
}

/* show/hide/disable the entries for the player's view record and load the dialog state from it */
/* 0x48b890 */
void hudopt_update_entries(int player, MenuScreen *screen)
{
    MenuScreen *scr = screen;
    MenuEntry *e;
    int split, sel;
    int *p;
    short *list;
    void *list_count;   /* receives the grid's extra word (a pointer) */

    split = (g_conntype == 1);
    hud_set_layout(split, g_lowres);
    if (split)
        p = (&g_hud_view_state) + (player + 1) * 0x18;
    else
        p = (&g_hud_view_state);
    if (split) {
        e = ui_find_entry_by_name(scr, "hudPlayerSelect");
        if (e != NULL) {
            FL(e) &= 0x7f;
            *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)hudopt_switch_player;
        }
        list = ui_multgrid_get_list("hudPlayerList", &list_count);
        if (g_trackmode == 3) {
            list[0] = (g_p1_has_cop == 0) ? 0x3c8 : 0x3c9;
            list[1] = (g_p2_has_cop == 0) ? 0x3cb : 0x3cc;
        } else {
            list[0] = 0x3c8;
            list[1] = 0x3cb;
        }
    } else {
        ent_set(scr, "hudPlayerSelect", 0x80);
    }
    if (split == 0 && g_lowres == 0) {
        ent_keep(scr, "presetButton", 0x7f);
        ent_keep(scr, "presetCascade", 0x7f);
    } else {
        ent_set(scr, "presetButton", 0x80);
        ent_set(scr, "presetCascade", 0x80);
    }
    sel = (player == 0) ? g_p1_has_cop : g_p2_has_cop;
    if (sel == 0) {
        ent_keep(scr, "opponentListButton", 0x7e);
        ent_keep(scr, "opponentListCascade", 0x7e);
        ent_set(scr, "copRadarListButton", 0x80);
        ent_set(scr, "copRadarListCascade", 0x80);
        ent_keep(scr, "splitTimeButton", 0xfe);
        ent_keep(scr, "splitTimeCascade", 0xfe);
    } else {
        ent_set(scr, "opponentListButton", 0x80);
        ent_set(scr, "opponentListCascade", 0x80);
        ent_keep(scr, "copRadarListButton", 0x7e);
        ent_keep(scr, "copRadarListCascade", 0x7e);
        ent_set(scr, "splitTimeButton", 1);
        ent_set(scr, "splitTimeCascade", 1);
    }
    if (split != 0 && g_lowres != 0) {
        ent_set(scr, "opponentListButton", 1);
        ent_set(scr, "opponentListCascade", 1);
        ent_set(scr, "copRadarListButton", 1);
        ent_set(scr, "copRadarListCascade", 1);
    }
    dlg_flag0 = p[0];
    e = ui_find_entry_by_name(scr, "presetButton");
    if (e != NULL)
        *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)hudopt_sync_gauge_lists;
    e = ui_find_entry_by_name(scr, "presetCascade");
    if (e != NULL)
        *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)hudopt_sync_gauge_lists;
    dlg_view = p[1];
    hudopt_sync_gauge_lists(NULL);
    if (p[0x16] == 4) {
        dlg_speedo = (p[4] == 0) ? 0 : 5;
    } else if (p[2] == 0) {
        dlg_speedo = 0;
    } else {
        dlg_speedo = p[0x16] + 1;
    }
    if (p[0x14] == 2) {
        dlg_tach = (p[5] == 0) ? 0 : 3;
    } else if (p[3] == 0) {
        dlg_tach = 0;
    } else {
        dlg_tach = p[0x14] + 1;
    }
    if (g_cc0 == 0 || g_cc0 == 2) {
        ent_keep(scr, "damageButton", 0xfe);
        ent_keep(scr, "damageCascade", 0xfe);
    } else {
        ent_set(scr, "damageButton", 1);
        ent_set(scr, "damageCascade", 1);
    }
    dlg_damage = (p[7] == 0) ? 0 : p[0x17] + 1;
    dlg_map = (p[8] != 0);
    if (sel == 0) {
        dlg_cop = 0;
        dlg_opp = (p[9] == 0) ? 0 : 1;
    } else {
        dlg_opp = 0;
        dlg_cop = (p[10] == 0) ? 0 : 1;
    }
    dlg_time = (p[0xc] == 0) ? 0 : p[0x15] + 1;
    if (split == 0) {
        dlg_rear = (p[6] != 0);
        ent_keep(scr, "rearViewButton", 0xfe);
        ent_keep(scr, "rearViewCascade", 0xfe);
    } else {
        p[6] = 0;
        dlg_rear = 0;
        ent_set(scr, "rearViewButton", 1);
        ent_set(scr, "rearViewCascade", 1);
    }
}

/* button handler: CANCEL_HUD_OPTIONS restores the saved records, else applies the dialog */
/* 0x48bf10 */
int hudopt_cancel_handler(MenuScreen *screen)
{
    MenuEntry *w;
    MenuEntry *ent;
    int split, idx;
    int *rec_a, *rec_b;

    split = (g_conntype == 1);
    w = ui_find_entry_by_name(screen, "maineffects");
    sprintf(*(char **)PSLOT(MenuEntry, w, 0x58), "MinH");
    /* the original sums two shorts read at screen+0x1a and screen+0x18 */
    idx = screen->selected + screen->first_entry;
    ent = (MenuEntry *)(((char *)&g_menu_entries) + idx * PSIZE(MenuEntry));
    if (*(int *)ent == 6 && ui_str_list_contains(*(char **)PSLOT(MenuEntry, ent, 0x18), "CANCEL_HUD_OPTIONS") != 0) {
        if (split) {
            rec_a = (&g_hud_p1);
            rec_b = (&g_hud_p2);
        } else {
            rec_a = (&g_hud_view_state);
            rec_b = NULL;
        }
        REC_COPY(rec_a, (&bak_rec_a));
        if (rec_b != NULL)
            REC_COPY(rec_b, (&bak_rec_b));
    } else {
        hudopt_apply_player(dlg_player);
    }
    return 0;
}

/* write the dialog state back into the player's view record and update the minimap */
/* 0x48c020 */
void hudopt_apply_player(int player)
{
    int *p;
    int split, has_cop;

    split = (g_conntype == 1);
    if (split)
        p = (&g_hud_view_state) + (player + 1) * 0x18;
    else
        p = (&g_hud_view_state);
    has_cop = (player == 0) ? g_p1_has_cop : g_p2_has_cop;
    p[1] = dlg_view;
    p[0] = dlg_flag0;
    if (dlg_speedo == 5) {
        p[4] = 1;
        p[2] = 0;
        p[0x16] = 4;
    } else {
        p[4] = 0;
        if (dlg_speedo == 0) {
            p[2] = 0;
        } else {
            p[2] = 1;
            p[0x16] = dlg_speedo - 1;
        }
    }
    if (dlg_tach == 3) {
        p[5] = 1;
        p[3] = 0;
        p[0x14] = 2;
    } else {
        p[5] = 0;
        if (dlg_tach == 0) {
            p[3] = 0;
        } else {
            p[3] = 1;
            p[0x14] = dlg_tach - 1;
        }
    }
    if (dlg_damage == 0) {
        p[7] = 0;
    } else {
        p[7] = 1;
        p[0x17] = dlg_damage - 1;
    }
    /* the original takes the mode from the record in both cases of dlg_map */
    minimap_set_mode(0, *(float *)&p[0x12], p[0x13], (dlg_map != 0));
    if (has_cop == 0) {
        p[9] = (dlg_opp == 0) ? 0 : 1;
    } else {
        p[10] = (dlg_cop == 0) ? 0 : 1;
    }
    if (dlg_time == 0) {
        p[0xc] = 0;
    } else {
        p[0xc] = 1;
        p[0x15] = dlg_time - 1;
    }
    p[6] = (dlg_rear == 0) ? 0 : 1;
}

/* move the 0x28 named image entries to their table positions, run the layout, then show/hide each */
/* 0x48c220 */
int hudopt_layout_images(MenuScreen *screen)
{
    MenuEntry *e;
    int split, i;
    int *tbl = &DAT_005b7c94;          /* 40 x { name, x, y } */

    split = (g_conntype == 1);
    for (i = 0; i < 0x28; i++) {
        e = ui_find_entry_by_name(screen, TBL_NAME(tbl, i));
        if (e != NULL) {
            e->hdr.x = (short)(*(short *)&tbl[i * 3 + 1] + 0x114);
            e->hdr.y = (short)(*(short *)&tbl[i * 3 + 2] + 0x8a);
        }
    }
    if (split)
        hudopt_layout_split_screen(screen);
    else
        hudopt_layout_full_screen(screen);
    for (i = 0; i < 0x28; i++) {
        e = ui_find_entry_by_name(screen, TBL_NAME(tbl, i));
        if (e != NULL) {
            if ((*(int *)((char *)&DAT_00728c24 + i * 4)) == 1)
                FL(e) &= 0x7f;
            else
                FL(e) |= 0x80;
        }
    }
    return 0;
}

/* full screen layout: image visibility flags (0x728c24..) from the dialog state */
/* 0x48c330 */
void hudopt_layout_full_screen(MenuScreen *screen)
{
    MenuScreen *scr = screen;
    MenuEntry *e;
    char *name;

    ent_keep(scr, "fullScrImage", 0x7f);
    ent_set(scr, "splitScrImage", 0x80);
    ent_set(scr, "player1selected", 0x80);
    ent_set(scr, "player2selected", 0x80);
    ent_set(scr, "player1dim", 0x80);
    ent_set(scr, "player2dim", 0x80);
    if (dlg_speedo == 2 || dlg_speedo == 4)
        DAT_00728c24 = 1;
    else
        DAT_00728c24 = 0;
    DAT_00728c28 = (dlg_speedo == 1);
    DAT_00728c2c = (dlg_speedo == 3);
    DAT_00728c30 = (dlg_speedo == 5);
    DAT_00728c44 = (dlg_tach == 1);
    DAT_00728c40 = (dlg_tach == 2);
    DAT_00728c48 = (dlg_tach == 3);
    DAT_00728c5c = (dlg_damage == 1);
    DAT_00728c54 = (dlg_damage == 2);
    DAT_00728c58 = (dlg_damage == 3);
    if (g_p1_has_cop == 0) {
        DAT_00728c6c = (dlg_time != 0);
        DAT_00728c74 = 0;
    } else {
        DAT_00728c74 = (dlg_time != 0);
        DAT_00728c6c = 0;
    }
    e = ui_find_entry_by_name(scr, "timeImage");
    if (e != NULL && dlg_view == 1)
        e->hdr.x = 0x141;
    DAT_00728c84 = (dlg_map == 0);
    e = ui_find_entry_by_name(scr, "lapsImage");
    if (e != NULL && dlg_view == 1) {
        e->hdr.x = 0x114;
        e->hdr.y = 0x8a;
    }
    if (g_p1_has_cop == 0) {
        DAT_00728ca0 = g_p1_has_cop;
        DAT_00728c7c = (dlg_opp == 0);
        DAT_00728c9c = (dlg_opp == 1);
    } else {
        DAT_00728c9c = 0;
        DAT_00728c7c = 0;
        DAT_00728ca0 = (dlg_cop == 1);
    }
    DAT_00728c90 = (dlg_map == 1);
    e = ui_find_entry_by_name(scr, "mpfsImage");
    if (e != NULL && dlg_view == 1) {
        e->hdr.x = 0x114;
        e->hdr.y = 0x8a;
    }
    DAT_00728c8c = dlg_rear;
    if (g_trackmode == 3 && g_p1_has_cop == 0)
        DAT_00728cac = 1;
    else
        DAT_00728cac = 0;
    if (dlg_rear == 0) {
        e = ui_find_entry_by_name(scr, "radrImage");
        if (e != NULL)
            e->hdr.y = 0x8c;
    }
    if (g_trackmode == 3) {
        if (g_p1_has_cop == 0) {
            DAT_00728cb8 = g_p1_has_cop;
            name = "tikrImage";
        } else {
            DAT_00728cb8 = 1;
            name = "tikcImage";
        }
        DAT_00728cb4 = (g_p1_has_cop == 0);
        e = ui_find_entry_by_name(scr, name);
        if (e != NULL && dlg_damage == 0)
            e->hdr.y = 0x8a;
    } else {
        DAT_00728cb4 = 0;
        DAT_00728cb8 = 0;
    }
    if (dlg_flag0 == 0) {
        DAT_00728c30 = dlg_flag0;
        DAT_00728c28 = dlg_flag0;
        DAT_00728c2c = dlg_flag0;
        DAT_00728c44 = dlg_flag0;
        DAT_00728c40 = dlg_flag0;
        DAT_00728c48 = dlg_flag0;
        DAT_00728c5c = dlg_flag0;
        DAT_00728c54 = dlg_flag0;
        DAT_00728c58 = dlg_flag0;
        DAT_00728c6c = dlg_flag0;
        DAT_00728c74 = dlg_flag0;
        DAT_00728c7c = dlg_flag0;
        DAT_00728c84 = dlg_flag0;
        DAT_00728c90 = dlg_flag0;
        DAT_00728c9c = dlg_flag0;
        DAT_00728ca0 = dlg_flag0;
        DAT_00728cac = dlg_flag0;
        DAT_00728cb4 = dlg_flag0;
        DAT_00728cb8 = dlg_flag0;
        DAT_00728c24 = dlg_flag0;
    }
    DAT_00728c38 = 0;
    DAT_00728c3c = 0;
    DAT_00728c4c = 0;
    DAT_00728c50 = 0;
    DAT_00728c68 = 0;
    DAT_00728c60 = 0;
    DAT_00728c64 = 0;
    DAT_00728c70 = 0;
    DAT_00728c78 = 0;
    DAT_00728c80 = 0;
    DAT_00728c88 = 0;
    DAT_00728c94 = 0;
    DAT_00728c98 = 0;
    DAT_00728ca4 = 0;
    DAT_00728ca8 = 0;
    DAT_00728cb0 = 0;
    DAT_00728cbc = 0;
    DAT_00728cc0 = 0;
    DAT_00728c34 = 0;
}

/* split screen layout: flags for both players' images */
/* 0x48c800 */
void hudopt_layout_split_screen(MenuScreen *screen)
{
    MenuScreen *scr = screen;
    MenuEntry *e;
    int *a, *b;
    char *name;

    ent_keep(scr, "splitScrImage", 0x7f);
    ent_set(scr, "fullScrImage", 0x80);
    if (dlg_player == 0) {
        a = &dlg_view;
        b = (&dlg_copy);
        ent_keep(scr, "player1selected", 0x7f);
        ent_set(scr, "player2selected", 0x80);
        ent_set(scr, "player1dim", 0x80);
        ent_keep(scr, "player2dim", 0x7f);
    } else {
        a = (&dlg_copy);
        b = &dlg_view;
        ent_set(scr, "player1selected", 0x80);
        ent_keep(scr, "player2selected", 0x7f);
        ent_set(scr, "player2dim", 0x80);
        ent_keep(scr, "player1dim", 0x7f);
    }
    /* a/b: 10-dword dialog state of player 1 / player 2 (view,flag0,speedo,tach,rear,map,opp,cop,time,damage) */
    if (a[2] == 2 || a[2] == 4)
        DAT_00728c24 = 1;
    else
        DAT_00728c24 = 0;
    DAT_00728c28 = (a[2] == 1);
    DAT_00728c2c = (a[2] == 3);
    DAT_00728c30 = 0;
    DAT_00728c44 = (a[3] == 1);
    DAT_00728c40 = (a[3] == 2);
    DAT_00728c48 = 0;
    DAT_00728c5c = (a[9] == 1);
    DAT_00728c54 = (a[9] == 2);
    DAT_00728c58 = (a[9] == 3);
    if (g_p1_has_cop == 0) {
        DAT_00728c6c = (a[8] != 0);
        DAT_00728c74 = 0;
    } else {
        DAT_00728c74 = (a[8] != 0);
        DAT_00728c6c = 0;
    }
    DAT_00728c90 = 0;
    DAT_00728c8c = 0;
    if (g_trackmode == 3 && g_p1_has_cop == 0) {
        DAT_00728cac = 1;
        e = ui_find_entry_by_name(scr, "radrImage");
        if (e != NULL)
            e->hdr.y = 0x8c;
    } else {
        DAT_00728cac = 0;
    }
    DAT_00728c84 = (a[5] == 0);
    e = ui_find_entry_by_name(scr, "lapsImage");
    if (e != NULL)
        e->hdr.y = (short)(e->hdr.y - 0x78);
    if (g_p1_has_cop == 0) {
        DAT_00728ca0 = g_p1_has_cop;
        DAT_00728c7c = (a[6] == 0);
        DAT_00728c9c = (a[6] == 1);
        e = ui_find_entry_by_name(scr, "opplImage");
        if (e != NULL)
            e->hdr.y = (short)(e->hdr.y - 0x78);
        e = ui_find_entry_by_name(scr, "posiImage");
        if (e != NULL)
            e->hdr.y = (short)(e->hdr.y - 0x78);
    } else {
        DAT_00728c9c = 0;
        DAT_00728c7c = 0;
        DAT_00728ca0 = (a[7] == 1);
        e = ui_find_entry_by_name(scr, "oppcImage");
        if (e != NULL)
            e->hdr.y = (short)(e->hdr.y - 0x78);
    }
    DAT_00728c94 = (a[5] == 1);
    if (g_trackmode == 3) {
        if (g_p1_has_cop == 0) {
            DAT_00728cb8 = g_p1_has_cop;
            name = "tikrImage";
        } else {
            DAT_00728cb8 = 1;
            name = "tikcImage";
        }
        DAT_00728cb4 = (g_p1_has_cop == 0);
        e = ui_find_entry_by_name(scr, name);
        if (e != NULL && a[9] == 0)
            e->hdr.y = 0x8a;
    } else {
        DAT_00728cb4 = 0;
        DAT_00728cb8 = 0;
    }
    if (a[1] == 0) {
        DAT_00728c24 = 0;
        DAT_00728c28 = 0;
        DAT_00728c2c = 0;
        DAT_00728c30 = 0;
        DAT_00728c40 = 0;
        DAT_00728c44 = 0;
        DAT_00728c48 = 0;
        DAT_00728c54 = 0;
        DAT_00728c58 = 0;
        DAT_00728c5c = 0;
        DAT_00728c6c = 0;
        DAT_00728c74 = 0;
        DAT_00728c7c = 0;
        DAT_00728c84 = 0;
        DAT_00728c90 = 0;
        DAT_00728c94 = 0;
        DAT_00728c9c = 0;
        DAT_00728ca0 = 0;
        DAT_00728cac = 0;
        DAT_00728cb4 = 0;
        DAT_00728cb8 = 0;
    }
    if (b[2] == 2 || b[2] == 4)
        DAT_00728c34 = 1;
    else
        DAT_00728c34 = 0;
    DAT_00728c38 = (b[2] == 1);
    DAT_00728c3c = (b[2] == 3);
    DAT_00728c4c = (b[3] == 1);
    DAT_00728c50 = (b[3] == 2);
    DAT_00728c68 = (b[9] == 1);
    DAT_00728c60 = (b[9] == 2);
    DAT_00728c64 = (b[9] == 3);
    if (g_p2_has_cop == 0) {
        DAT_00728c70 = (b[8] != 0);
        DAT_00728c78 = 0;
    } else {
        DAT_00728c78 = (b[8] != 0);
        DAT_00728c70 = 0;
    }
    DAT_00728c88 = (b[5] == 0);
    if (g_p2_has_cop == 0) {
        DAT_00728ca8 = g_p2_has_cop;
        DAT_00728c80 = (b[6] == 0);
        DAT_00728ca4 = (b[6] == 1);
    } else {
        DAT_00728ca4 = 0;
        DAT_00728c80 = 0;
        DAT_00728ca8 = (b[7] == 1);
    }
    DAT_00728c98 = (b[5] == 1);
    if (g_trackmode == 3 && g_p2_has_cop == 0)
        DAT_00728cb0 = 1;
    else
        DAT_00728cb0 = 0;
    if (g_trackmode == 3) {
        if (g_p2_has_cop == 0) {
            DAT_00728cc0 = g_p2_has_cop;
            name = "tikrImage2";
        } else {
            DAT_00728cc0 = 1;
            name = "tikcImage2";
        }
        DAT_00728cbc = (g_p2_has_cop == 0);
        e = ui_find_entry_by_name(scr, name);
        if (e != NULL && b[9] == 0)
            e->hdr.y = 0x102;
    } else {
        DAT_00728cbc = 0;
        DAT_00728cc0 = 0;
    }
    if (b[1] == 0) {
        DAT_00728c34 = 0;
        DAT_00728c38 = 0;
        DAT_00728c3c = 0;
        DAT_00728c4c = 0;
        DAT_00728c50 = 0;
        DAT_00728c60 = 0;
        DAT_00728c64 = 0;
        DAT_00728c68 = 0;
        DAT_00728c70 = 0;
        DAT_00728c78 = 0;
        DAT_00728c80 = 0;
        DAT_00728c88 = 0;
        DAT_00728c98 = 0;
        DAT_00728ca4 = 0;
        DAT_00728ca8 = 0;
        DAT_00728cb0 = 0;
        DAT_00728cbc = 0;
        DAT_00728cc0 = 0;
    }
}

/* player-select button (split screen): apply the current player, swap the dialog state, redraw */
/* 0x48cfa0 */
void *hudopt_switch_player(void *arg)
{
    int next;

    if (dlg_player == 1) {
        hudopt_apply_player(0);
        memcpy((&dlg_copy), &dlg_view, 0x28);
        next = 1;
    } else {
        hudopt_apply_player(1);
        memcpy((&dlg_copy), &dlg_view, 0x28);
        next = 0;
    }
    hudopt_update_entries(next, HUD_SCREEN);
    return arg;
}

/* fill the speedo (7) and tach (5) lists; returns arg, except in the view 1 case (returns 4) */
/* 0x48d040 */
void *hudopt_sync_gauge_lists(void *arg)
{
    short *speedo, *tach;
    int i;

    speedo = (short *)ui_multgrid_get_ptr("speedoList");
    tach = (short *)ui_multgrid_get_ptr("tachList");
    if (dlg_view == 1) {
        for (i = 0; i < 7; i++)
            speedo[i] = (&DAT_005b7c7c)[i];
        if (dlg_speedo != 0)
            dlg_speedo = 5;
        for (i = 0; i < 5; i++)
            tach[i] = (&DAT_005b7c8a)[i];
        if (dlg_tach != 0)
            dlg_tach = 3;
        /* EAX is left holding the last loop index (4) of the compiler's for-increment, not arg */
        return (void *)4;
    }
    for (i = 0; i < 7; i++)
        speedo[i] = (&DAT_005b7c64)[i];
    if (g_lang == 0)
        dlg_speedo = 2;
    else
        dlg_speedo = 4;
    for (i = 0; i < 5; i++)
        tach[i] = (&DAT_005b7c72)[i];
    while (tach[dlg_tach] == 0)
        dlg_tach--;
    return arg;
}

/* player 1 dialog init (split-screen preset screen) */
/* 0x48d1a0 */
int hudopt_p1_screen_init(MenuScreen *screen)
{
    MenuScreen *scr = screen;
    MenuEntry *e;
    int split, not_cop;
    Car *car;
    int *p;

    split = (g_conntype == 1);
    car = camera_get_secondary_car(0);
    not_cop = ((*((unsigned char *)car + 0x1f8) & 0x20) == 0);
    if (split)
        p = (&g_hud_p1);
    else
        p = (&g_hud_view_state);
    REC_COPY((&bak_rec_a), p);
    hudopt_setup_entries(1, screen);
    if (split) {
        ent_set(scr, "presetButton", 0x80);
        e = ui_find_entry_by_name(scr, "menuTitle");
        if (e != NULL)
            *(char **)PSLOT(MenuEntry, e, 0x58) = text_get(0x4bd);
        ent_set(scr, "mirrorButton", 0x80);
    }
    if (not_cop) {
        if (g_661a64 == 1) {
            ent_set(scr, "opponentListButton", 1);
            p[9] = 0;
        }
    } else {
        ent_set(scr, "opponentListButton", 0x80);
        ent_keep(scr, "copRadarListButton", 0x7f);
        ent_set(scr, "splittimeButton", 1);
    }
    if (mm_b0b8 != 0) {
        ent_set(scr, "presetButton", 0x80);
        if (split) {
            ent_set(scr, "opponentListButton", 1);
            p[9] = 0;
            ent_set(scr, "copRadarListButton", 1);
            p[10] = 0;
        }
    }
    dlg_flag0 = p[0];
    e = ui_find_entry_by_name(scr, "presetButton");
    if (e != NULL)
        *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)hudopt_sync_gauge_lists_split;
    dlg_view = p[1];
    hudopt_sync_gauge_lists_split(0);
    if (p[0x16] == 4) {
        dlg_speedo = (p[4] == 0) ? 0 : 5;
    } else if (p[2] == 0) {
        dlg_speedo = 0;
    } else {
        dlg_speedo = p[0x16] + 1;
    }
    if (p[0x14] == 2) {
        dlg_tach = (p[5] == 0) ? 0 : 3;
    } else if (p[3] == 0) {
        dlg_tach = 0;
    } else {
        dlg_tach = p[0x14] + 1;
    }
    e = ui_find_entry_by_name(scr, "damageListButton");
    if (e != NULL && g_damage_mode != 0 && g_damage_mode != 2)
        FL(e) |= 1;
    dlg_damage = (p[7] == 0) ? 0 : p[0x17] + 1;
    dlg_map = (p[8] == 0) ? 0 : p[0x13] + 1;
    e = ui_find_entry_by_name(scr, "MAP_SCALE");
    if (e != NULL) {
        *(float *)((char *)e + 0x70) = (*(float *)&p[0x12] + DAT_00596b98) * DAT_00596b9c;
        slider_set_callback(e, (void *)hudopt_p1_set_map_scale);
        slider_set_value(e, *(float *)((char *)e + 0x70), 0);
    }
    if (not_cop)
        dlg_opp = (p[9] == 0) ? 0 : 1;
    else
        dlg_cop = (p[10] == 0) ? 0 : 1;
    if (not_cop)
        dlg_time = (p[0xc] == 0) ? 0 : p[0x15] + 1;
    if (!split)
        dlg_rear = (p[6] == 0) ? 0 : 1;
    fe_text_set_params23(0.6f);
    return 0;
}

/* player 1 apply: dialog -> record, minimap, restore on PSHUD_CANCEL */
/* 0x48d5c0 */
int hudopt_p1_apply(MenuScreen *screen)
{
    int split, car_flags, idx, mode;
    int *p;
    MenuEntry *ent;

    split = (g_conntype == 1);
    car_flags = *(unsigned char *)(camera_get_secondary_car(0) + 0x1f8);
    if (!split)
        p = (&g_hud_view_state);
    else
        p = (&g_hud_p1);
    p[0] = dlg_flag0;
    p[1] = dlg_view;
    if (dlg_speedo == 5) {
        p[4] = 1;
        p[2] = 0;
        p[0x16] = 4;
    } else {
        p[4] = 0;
        if (dlg_speedo == 0) {
            p[2] = 0;
        } else {
            p[2] = 1;
            p[0x16] = dlg_speedo - 1;
        }
    }
    if (dlg_tach == 3) {
        p[5] = 1;
        p[3] = 0;
        p[0x14] = 2;
    } else {
        p[5] = 0;
        if (dlg_tach == 0) {
            p[3] = 0;
        } else {
            p[3] = 1;
            p[0x14] = dlg_tach - 1;
        }
    }
    if (dlg_damage == 0) {
        p[7] = 0;
    } else {
        p[7] = 1;
        p[0x17] = dlg_damage - 1;
    }
    if (dlg_map != 0)
        mode = dlg_map - 1;
    else
        mode = p[0x13];
    minimap_set_mode(0, *(float *)&p[0x12], mode, (dlg_map != 0));
    if ((car_flags & 0x20) == 0) {
        p[9] = (dlg_opp == 0) ? 0 : 1;
    } else {
        p[10] = (dlg_cop == 0) ? 0 : 1;
    }
    if (dlg_time == 0) {
        p[0xc] = 0;
    } else {
        p[0xc] = 1;
        p[0x15] = dlg_time - 1;
    }
    if (!split)
        p[6] = (dlg_rear == 0) ? 0 : 1;
    /* the original sums two shorts read at screen+0x1a and screen+0x18 */
    idx = screen->selected + screen->first_entry;
    ent = (MenuEntry *)(((char *)&g_menu_entries) + idx * PSIZE(MenuEntry));
    if (*(int *)ent == 6 && ui_str_list_contains(*(char **)PSLOT(MenuEntry, ent, 0x18), "PSHUD_CANCEL") != 0) {
        if (!split) {
            REC_COPY((&g_hud_view_state), (&bak_rec_a));
            minimap_set_mode(0, DAT_007c3db0, DAT_007c3db4, DAT_007c3d88);
        } else {
            REC_COPY((&g_hud_p1), (&bak_rec_a));
            minimap_set_mode(0, DAT_007c3e10, DAT_007c3e14, DAT_007c3de8);
            minimap_set_mode(1, DAT_007c3e70, DAT_007c3e74, DAT_007c3e48);
        }
    }
    return 0;
}

/* MAP_SCALE slider callback: view record +0x48 = 1 + slider * 3.0 */
/* 0x48d8b0 */
void hudopt_p1_set_map_scale(void *slider)
{
    int split;
    int *p;

    split = (g_conntype == 1);
    if (split)
        p = (&g_hud_p1);
    else
        p = (&g_hud_view_state);
    *(float *)&p[0x12] = 1 + (double)slider_get_value(slider, 0) * DAT_00596bb0;
}

/* variant of hudopt_sync_gauge_lists keyed on dlg_view 0/1; returns arg */
/* 0x48d910 */
void *hudopt_sync_gauge_lists_split(void *arg)
{
    short *speedo, *tach;
    int i;

    speedo = (short *)ui_multgrid_get_ptr("speedoList");
    tach = (short *)ui_multgrid_get_ptr("tachList");
    if (dlg_view == 0) {
        for (i = dlg_view; i < 7; i++)
            speedo[i] = (&DAT_005b7c64)[i];
        if (g_lang == 0)
            dlg_speedo = 2;
        else
            dlg_speedo = 4;
        for (i = 0; i < 5; i++)
            tach[i] = (&DAT_005b7c72)[i];
        while (tach[dlg_tach] == 0)
            dlg_tach--;
    }
    if (dlg_view == 1) {
        for (i = 0; i < 7; i++)
            speedo[i] = (&DAT_005b7c7c)[i];
        if (dlg_speedo != 0)
            dlg_speedo = 5;
        for (i = 0; i < 5; i++)
            tach[i] = (&DAT_005b7c8a)[i];
        if (dlg_tach != 0)
            dlg_tach = 3;
    }
    return arg;
}

/* player 2 dialog init */
/* 0x48da70 */
int hudopt_p2_screen_init(MenuScreen *screen)
{
    MenuScreen *scr = screen;
    MenuEntry *e;
    int not_cop;
    int *p = (&g_hud_p2);

    not_cop = ((*(unsigned char *)(camera_get_secondary_car(1) + 0x1f8) & 0x20) == 0);
    dlg_flag0 = p[0];
    REC_COPY((&bak_rec_a), p);
    hudopt_setup_entries(2, screen);
    if (not_cop) {
        if (g_661a64 == 1) {
            ent_set(scr, "opponentListButton", 1);
            p[9] = 0;
        }
    } else {
        ent_set(scr, "opponentListButton", 0x80);
        ent_keep(scr, "copRadarListButton", 0x7f);
        ent_set(scr, "splittimeButton", 1);
    }
    if (mm_b0b8 != 0) {
        ent_set(scr, "opponentListButton", 1);
        p[9] = 0;
        ent_set(scr, "copRadarListButton", 1);
        p[10] = 0;
    }
    dlg_speedo = (p[2] == 0) ? 0 : p[0x16] + 1;
    dlg_tach = (p[3] == 0) ? 0 : p[0x14] + 1;
    e = ui_find_entry_by_name(scr, "damageListButton");
    if (e != NULL && g_damage_mode != 0 && g_damage_mode != 2)
        FL(e) |= 1;
    dlg_damage = (p[7] == 0) ? 0 : p[0x17] + 1;
    dlg_map = (p[8] == 0) ? 0 : p[0x13] + 1;
    e = ui_find_entry_by_name(scr, "MAP_SCALE");
    if (e != NULL) {
        *(float *)((char *)e + 0x70) = (*(float *)&p[0x12] + DAT_00596c54) * DAT_00596c58;
        slider_set_callback(e, (void *)hudopt_p2_set_map_scale);
        slider_set_value(e, *(float *)((char *)e + 0x70), 0);
    }
    if (not_cop)
        dlg_opp = (p[9] == 0) ? 0 : 1;
    else
        dlg_cop = (p[10] == 0) ? 0 : 1;
    if (not_cop)
        dlg_time = (p[0xc] == 0) ? 0 : p[0x15] + 1;
    fe_text_set_params23(0.6f);
    return 0;
}

/* player 2 apply: dialog -> record, minimap, restore on PSHUD_CANCEL */
/* 0x48dd50 */
int hudopt_p2_apply(MenuScreen *screen)
{
    int car_flags, idx, mode;
    int *p = (&g_hud_p2);
    MenuEntry *ent;

    car_flags = *(unsigned char *)(camera_get_secondary_car(1) + 0x1f8);
    p[0] = dlg_flag0;
    p[1] = dlg_view;
    p[4] = 0;
    if (dlg_speedo != 0)
        p[0x16] = dlg_speedo - 1;
    p[2] = (dlg_speedo != 0);
    p[5] = 0;
    if (dlg_tach != 0)
        p[0x14] = dlg_tach - 1;
    p[3] = (dlg_tach != 0);
    if (dlg_damage != 0)
        p[0x17] = dlg_damage - 1;
    p[7] = (dlg_damage != 0);
    mode = p[0x13];
    if (dlg_map != 0)
        mode = dlg_map - 1;
    minimap_set_mode(0, *(float *)&p[0x12], mode, (dlg_map != 0));
    if ((car_flags & 0x20) == 0) {
        p[9] = (dlg_opp == 0) ? 0 : 1;
    } else {
        p[10] = (dlg_cop == 0) ? 0 : 1;
    }
    if (dlg_time != 0)
        p[0x15] = dlg_time - 1;
    p[0xc] = (dlg_time != 0);
    /* the original sums two shorts read at screen+0x1a and screen+0x18 */
    idx = screen->selected + screen->first_entry;
    ent = (MenuEntry *)(((char *)&g_menu_entries) + idx * PSIZE(MenuEntry));
    if (*(int *)ent == 6 && ui_str_list_contains(*(char **)PSLOT(MenuEntry, ent, 0x18), "PSHUD_CANCEL") != 0)
        REC_COPY(p, (&bak_rec_a));
    return 0;
}

/* MAP_SCALE slider callback (player 2) */
/* 0x48df30 */
void hudopt_p2_set_map_scale(void *slider)
{
    *(float *)&(&g_hud_p2)[0x12] = 1 + (double)slider_get_value(slider, 0) * DAT_00596c6c;
}

/* show/hide the button entries of the player-1/2 preset screens */
/* 0x48df60 */
void hudopt_setup_entries(int mode, MenuScreen *screen)
{
    MenuScreen *scr = screen;
    MenuEntry *e;

    ent_keep(scr, "presetButton", 0x7f);
    if (mode != 2) {
        e = ui_find_entry_by_name(scr, "menuTitle");
        if (e != NULL)
            *(char **)PSLOT(MenuEntry, e, 0x58) = text_get(0x4d5);
    }
    ent_keep(scr, "mirrorButton", 0x7f);
    ent_keep(scr, "opponentListButton", 0x7e);
    e = ui_find_entry_by_name(scr, "copRadarListButton");
    if (e != NULL) {
        FL(e) |= 0x80;
        FL(e) &= 0xfe;
    }
    ent_keep(scr, "splittimeButton", 0xfe);
    ent_keep(scr, "damageListButton", 0xfe);
}
