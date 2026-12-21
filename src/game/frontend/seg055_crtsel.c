/* seg055: career tier selection screen (crtsel_*): tier locks, medal images, cheat list, speech. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

#define WB(w, o)    (*(unsigned char *)((char *)(w) + (o)))
#define WI(w, o)    (*(int *)((char *)(w) + (o)))
#define WS(w, o)    (*(short *)((char *)(w) + (o)))
#define WP(w, o)    (*(void **)PSLOT(MenuEntry, w, o))
#define WF(w)       WB(w, 8)                    /* widget flags byte: bit0 disabled, 0x80 hidden */
/* widget slots of the uibind table g_widget_tab (DAT_005b27b0, 0x1c per entry, widget at +0; int words in
   datasyms.tsv) and the widget driven by the speech state machine (g_sel_screen): pointer slots, read as MenuEntry * */
#define TW(v)       (*(MenuEntry **)PSLOT_DATA(NFS4_BLK(v)))   /* a word of the data block: its mirror (R09b) */
#define TW_AT(i)    (((MenuEntry **)&DAT_005b27b0)[(i) * 7])
#define SEL_SCR     TW(g_sel_screen)


/* unlock-state of tiers 1..11: hide the tier widget unless unlocked or a medal was won there */
/* 0x4652e0 */
int crtsel_update_tier_locks(int arg)
{
    CdbUnlocked rec;
    int i, best, unlocked;

    (void)arg;
    for (i = 1; i < 0xc; i++) {
        best = cdb_get_trophy_best(g_player_id, i);
        unlocked = cdb_find_unlocked(&g_player_id, &i, 0, &rec);
        WF(TW_AT(i + 1)) |= 0x80;
        if (best > -1 || unlocked != 0)
            WF(TW_AT(i + 1)) &= 0x7f;
    }
    return 0;
}

/* tier button pressed: its name is "BT<n>", tier = n + 1 */
/* 0x465380 */
int crtsel_on_tier_chosen(void *widget)
{
    int n;

    menu_set_return_target("mainCr");
    sscanf(*(char **)PSLOT(MenuEntry, widget, 0x18), "BT%d", &n);
    g_tier_id = n + 1;
    g_cur_event_sel = n;
    return 0x12;
}

/* callback of fe_run_for_each_cheat: name and description in two columns of 15 rows */
/* 0x4653e0 */
void crtsel_draw_cheat_row(unsigned char *name, int text_id, int index)
{
    unsigned char *s;

    if (text_id == 0)
        s = (unsigned char *)&DAT_00593ecb;
    else
        s = (unsigned char *)text_get(text_id);
    fe_draw_text_aligned(name, (index / 15) * 0x104 + 0x1a, (index % 15) * 0x14 + 0x4c, 0, 0, 0xff5abeff);
    fe_draw_text_aligned(s, (index / 15) * 0x104 + 0x62, (index % 15) * 0x14 + 0x4c, 0, 0, 0xff34f9d5);
}

/* 0x4654b0 */
void crtsel_close_overlay(int flag)
{
    if (flag != 0)
        ui_close();
}

/* draw callback of the cheat list overlay */
/* 0x4654d0 */
void crtsel_draw_cheat_list(void)
{
    float rect[4];

    memcpy(rect, &DAT_005b2938, sizeof(rect));
    ui_draw_frame(rect);
    fe_run_for_each_cheat((void *)crtsel_draw_cheat_row);
}

/* 0x465500 */
int crtsel_show_cheat_list(void)
{
    ui_show_callback_mode6(crtsel_draw_cheat_list, crtsel_close_overlay);
    return 2;
}

/* 0x465530 */
int crtsel_bind_widget_table(MenuScreen *screen)
{
    screen->uibind_table = NFS4_BLK(DAT_005b27b0);   /* the table lies in the data block, and the name reads the mirror: its block address (R09b T06) */
    return 0;
}

/* set up the screen: background, medal images of the finished tiers, tier names, state machine,
   the hidden cheat-code button and the "backdoor" file check */
/* 0x465560 */
int crtsel_init_screen(MenuScreen *screen)
{
    char *medal[3];
    CdbTierDef td;
    CdbCircDef cd;
    CdbTrophy trophy;
    CdbUnlocked unl;
    char path[260], path2[256], code[32];
    char name[8];
    char *dir, *p;
    int best, final_best, found, unlocked, i, img, kind;
    void *saved;
    MenuEntry *w0;
    MenuEntry *e;
    char codesrc[12];

    medal[0] = DAT_005b2948;
    medal[1] = DAT_005b294c;
    medal[2] = DAT_005b2950;
    g_layout_flag = 1;
    if (g_cdb_pending_flag != 0) {
        cdb_find_tierdef(&g_tier_id, 0, &td);
        cdb_find_circdef(td.circdef_ids + g_pend_circuit, 0, &cd);
        kind = cdb_get_record_kind(&cd);
        sound_play_stream_file((*(int *)((char *)&DAT_005b2484 + kind * 4)));
    }
    final_best = -1;
    found = cdb_find_trophy(&g_player_id, &g_last_tier, 0, &trophy);
    if (found != 0) {
        best = cdb_get_trophy_best(g_player_id, g_last_tier);
        if (best > -1 && best < 3)
            final_best = best;
    }
    WF(TW(DAT_005b27cc)) |= 0x80;
    e = ui_find_entry_by_name(screen, "maineffects");
    if (final_best == -1)
        sprintf(*(char **)PSLOT(MenuEntry, e, 0x58), "back");
    else
        sprintf(*(char **)PSLOT(MenuEntry, e, 0x58), "tbg2");
    fewid_image_load(e);
    if (final_best == -1) {
        if (g_cdb_pending_flag != 0) {
            if (g_cdb_pending_188 >= 0 && g_cdb_pending_188 <= 2) {
                i = g_tier_id;
                sprintf((char *)TW(DAT_005b27cc) + 100, "%d%s.qfs", g_tier_id, medal[g_cdb_pending_188]);
                if (i == 10)
                    i = 0;
                sprintf((char *)TW(DAT_005b27cc) + 0x5c, "%d%c", i, (unsigned int)(unsigned char)*medal[g_cdb_pending_188]);
                WF(TW(DAT_005b27cc)) &= 0x7f;
            }
        }
    } else {
        sprintf((char *)TW(DAT_005b27cc) + 100, "11%s.qfs", medal[final_best]);
        sprintf((char *)TW(DAT_005b27cc) + 0x5c, "%s", medal[final_best]);
        WF(TW(DAT_005b27cc)) &= 0x7f;
    }
    for (i = 1; i < 0xc; i++) {
        best = cdb_get_trophy_best(g_player_id, i);
        unlocked = cdb_find_unlocked(&g_player_id, &i, 0, &unl);
        if (i < 0xb) {
            sprintf(name, "tier%d", i);
            e = ui_find_entry_by_name(screen, name);
            WP(e, 0x58) = text_get(i + 0x9b1);
            WF(e) |= 0x80;
            if (unlocked != 0)
                WF(e) &= 0x7f;
        } else {
            sprintf(name, "BT%02d", i - 1);
            e = ui_find_entry_by_name(screen, name);
            WP(e, 0x5c) = text_get(i + 0x9b1);
            WF(e) |= 0x80;
            if (unlocked != 0)
                WF(e) &= 0x7f;
        }
        if (best > 2)
            best = -1;
        WB(TW_AT(i + 1), 0x76) = 0xff;
        if (best > -1) {
            if (best < 3)
                WB(TW_AT(i + 1), 0x76) = (unsigned char)best;
            else
                WB(TW_AT(i + 1), 0x76) = 3;
        }
        if (i < 0xb) {
            sprintf(name, "st%02d", i);
            e = ui_find_entry_by_name(screen, name);
            WF(e) |= 0x80;
            if (best > -1 && best < 3) {
                WF(e) &= 0x7f;
                sprintf(name, "%02d%s", i, medal[best]);
                sprintf(*(char **)PSLOT(MenuEntry, e, 0x58), name);
                saved = g_cached_qfs;
                dir = main_get_dir_string(0xb);
                sprintf(path, "%s%s", dir, *(char **)PSLOT(MenuEntry, e, 0x5c));
                g_cached_qfs = menu_load_cached_file(path);
                img = thrashed_find_or_load_image(name);
                WS(e, 0x60) = (short)img;
                g_cached_qfs = saved;
            }
        }
    }
    w0 = TW_AT(0);
    PFIELD(MenuEntryHeader, &w0->hdr, cb_refresh) = (void (*)(void))crtsel_init_state_machine;
    PFIELD(MenuEntryHeader, &w0->hdr, cb_tick) = (void (*)(void))crtsel_speech_state_machine;
    PFIELD(MenuEntryHeader, &w0->hdr, cb_draw) = (void (*)(void))crtsel_stub_return0;
    PFIELD(MenuEntryHeader, &w0->hdr, cb_key) = (void (*)(void))crtsel_stub_return0_b;
    PFIELD(MenuEntryHeader, &w0->hdr, cb_layout) = (void (*)(void))crtsel_set_overlay_rect_small;
    crtsel_init_state_machine(w0);
    e = ui_find_entry_by_name(screen, "SGGE");
    if (e != NULL) {
        WF(e) |= 0x81;
        WP(e, 0x84) = (void *)crtsel_show_cheat_list;
    }
    /* the code word is stored obfuscated (+0x78 per char) */
    memcpy(codesrc, &DAT_005b2958, 12);
    p = codesrc;
    for (i = 0; ; i++) {
        code[i] = p[i];
        if (p[i] == '\0')
            break;
    }
    for (i = 0; code[i] != '\0'; i++)
        code[i] = code[i] - 0x78;
    sprintf(path2, "%s%s.txt", main_get_dir_string(1), code);
    if (file_exists(path2) != 0)
        g_final_unlock = 1;
    return 0;
}

/* leave the screen: clear the background name, pending race state, banks and speech queue */
/* 0x465a80 */
int crtsel_cleanup_screen(MenuScreen *screen)
{
    MenuEntry *e;

    e = ui_find_entry_by_name(screen, "maineffects");
    sprintf(*(char **)PSLOT(MenuEntry, e, 0x58), "01si");
    cdb_clear_pending_state();
    sound_free_banks();
    crtier_clear_speech_queue();
    return 0;
}

/* show the final-tier button once every tier below the last has a medal (or latched before) */
/* 0x465ad0 */
int crtsel_update_final_button(MenuScreen *screen)
{
    MenuEntry *e;
    int all, i, best;

    e = ui_find_entry_by_name(screen, "SGGE");
    if (e != NULL) {
        WF(e) |= 0x81;
        all = 1;
        for (i = 1; i < g_last_tier; i++) {
            best = cdb_get_trophy_best(g_player_id, i);
            if (best > 2 || best < 0) {
                all = 0;
                break;
            }
        }
        if (g_final_unlock != 0 || all) {
            g_final_unlock = 1;
            WF(e) &= 0x7e;
        }
    }
    return 0;
}

/* speech state machine (EAX/EDX/EBX are only spilled by the original) */
/* 0x465b90 */
int crtsel_speech_state_machine(int a, int b, int c)
{
    MenuEntry *scr;
    int medal;

    (void)a; (void)b; (void)c;
    evpanel_tick_counter();
    crtier_speech_queue_pump();
    scr = SEL_SCR;
    switch (WI(scr, 0x58)) {
    case 1:
        if (g_cdb_pending_flag == 0) {
            WI(scr, 0x58) = 0;
        } else {
            medal = g_cdb_pending_188;
            WI(scr, 0x58) = 2;
            if (medal != -1 && medal < 3) {
                crtier_speech_queue_push(0x1b, 0);
                crtier_speech_queue_push(0x22 - g_cdb_pending_188, 0);
                if (g_tier_id != g_last_tier)
                    crtier_speech_queue_push(0x1d, 0);
            }
        }
        cdb_clear_pending_state();
        break;
    case 2:
        if (crtier_speech_queue_done() != 0)
            WI(SEL_SCR, 0x58) = 3;
        break;
    case 3:
        WI(scr, 0x58) = 0;
        break;
    }
    return 0;
}

/* 0x465c80 */
int crtsel_stub_return0(void)
{
    return 0;
}

/* 0x465cb0 */
int crtsel_stub_return0_b(void)
{
    return 0;
}

/* overlay rectangle: a 1x1 dot */
/* 0x465cf0 */
int crtsel_set_overlay_rect_small(void *widget)
{
    WS(widget, 0x26) = 0x32;
    WS(widget, 0x28) = 0;
    WS(widget, 0x2a) = 1;
    WS(widget, 0x2c) = 1;
    return 0;
}

/* 0x465d30 */
void crtsel_init_state_machine(void *screen)
{
    SEL_SCR = screen;
    WI(screen, 0x58) = 1;
    memset((char *)screen + 0x5c, 0, 0x28);
}
