/* seg063: audio options menu (audioopt_*): sound-slot dedupe, cycling/fixing slot values via menu callbacks, FUNTXT layouts. */
#include "nfs4.h"

#define g_pos_x(i) (*(short *)((char *)&g_slot_x + 2 * (i)))
#define g_pos_y(i) (*(short *)((char *)&g_slot_alpha_y + 2 * (i)))
/* widget slot (+0) of the first entry of a uibind table (g_item_table_a/b/c; int in datasyms.tsv), read as MenuEntry *;
   a pointer word of the block named by an int: its place in the mirror (spec R09b) */
#define TW(v)      (*(MenuEntry **)PSLOT_DATA(NFS4_BLK(v)))

/* make the three slot values (0..9) pairwise different by incrementing (wrapping at 10) */
/* 0x46fac0 */
void audioopt_audio_dedupe_slots(void)
{
    while (g_cardb_audio_slot_a == g_audio_slot_b || g_cardb_audio_slot_a == g_audio_slot_c) {
        if (++g_cardb_audio_slot_a > 9) g_cardb_audio_slot_a = 0;
    }
    while (g_audio_slot_b == g_cardb_audio_slot_a || g_audio_slot_b == g_audio_slot_c) {
        if (++g_audio_slot_b > 9) g_audio_slot_b = 0;
    }
    while (g_audio_slot_c == g_cardb_audio_slot_a || g_audio_slot_c == g_audio_slot_b) {
        if (++g_audio_slot_c > 9) g_audio_slot_c = 0;
    }
}

/* callback: cycle slot A's widget until unique; returns arg */
/* 0x46fb70 */
int audioopt_audio_cb_fix_slot_a(int arg)
{
    audioopt_audio_cycle_slot_a(TW(g_item_table_a));
    return arg;
}

/* press key 13 on the widget while slot A collides with B or C */
/* 0x46fba0 */
void audioopt_audio_cycle_slot_a(void *widget)
{
    while (g_cardb_audio_slot_a == g_audio_slot_b || g_cardb_audio_slot_a == g_audio_slot_c)
        fewid_button_key((MenuEntryButton *)widget, menu_get_entry_screen(widget), 13);
}

/* 0x46fbf0 */
int audioopt_audio_cb_fix_slot_b(int arg)
{
    audioopt_audio_cycle_slot_b(TW(g_item_table_b));
    return arg;
}

/* 0x46fc20 */
void audioopt_audio_cycle_slot_b(void *widget)
{
    while (g_audio_slot_b == g_cardb_audio_slot_a || g_audio_slot_b == g_audio_slot_c)
        fewid_button_key((MenuEntryButton *)widget, menu_get_entry_screen(widget), 13);
}

/* 0x46fc70 */
int audioopt_audio_cb_fix_slot_c(int arg)
{
    audioopt_audio_cycle_slot_c(TW(g_item_table_c));
    return arg;
}

/* 0x46fca0 */
void audioopt_audio_cycle_slot_c(void *widget)
{
    while (g_audio_slot_c == g_cardb_audio_slot_a || g_audio_slot_c == g_audio_slot_b)
        fewid_button_key((MenuEntryButton *)widget, menu_get_entry_screen(widget), 13);
}

/* copy the saved slots back */
/* 0x46fcf0 */
int audioopt_audio_restore_slots(void)
{
    g_cardb_audio_slot_a = g_saved_a;
    g_audio_slot_c = g_saved_c;
    g_audio_slot_b = g_saved_b;
    return 3;
}

/* item->+0x2c = slot A item table */
/* 0x46fd30 */
int audioopt_audio_set_item_table_a(MenuScreen *item)
{
    item->uibind_table = &g_item_table_a;
    return 0;
}

/* 0x46fd50 */
int audioopt_audio_store_slots(void)
{
    g_saved_a = g_cardb_audio_slot_a;
    g_saved_c = g_audio_slot_c;
    g_saved_b = g_audio_slot_b;
    return 0;
}

/* 0x46fd90 */
int audioopt_audio_cb_dedupe_slots(void)
{
    audioopt_audio_dedupe_slots();
    return 0;
}

/* 0x46fdb0 */
int audioopt_nop_ret0_a(void)
{
    return 0;
}

/* place the 9 FUNTXT entries of a screen from the position tables (first one gets x+0x9c, the rest x+0x96) */
static void audioopt_layout(MenuScreen *screen, const char *const *names)
{
    int k;
    g_layout_flag = 1;
    for (k = 0; k < 9; k++) {
        MenuEntry *e = ui_find_entry_by_name(screen, (char *)names[k]);
        if (e) {
            int i = k == 0 ? 9 : k;
            e->hdr.x = (short)(g_pos_x(i) + (k == 0 ? 0x9c : 0x96));
            e->hdr.y = g_pos_y(i);
        }
    }
}

/* 0x46fdd0 */
int audioopt_screen_layout_funtxt_a(MenuScreen *screen)
{
    static const char *const names[9] = { (const char *)&DAT_005941af, (const char *)&DAT_005941b8, (const char *)&DAT_005941c1, (const char *)&DAT_005941ca, (const char *)&DAT_005941d3,
                                           (const char *)&DAT_005941dd, (const char *)&DAT_005941e6, (const char *)&DAT_005941ef, (const char *)&DAT_005941f8 };
    audioopt_layout(screen, names);
    return 0;
}

/* 0x46ffe0 */
int audioopt_nop_ret0_c(void)
{
    return 0;
}

/* 0x470000 */
int audioopt_nop_ret0_d(void)
{
    return 0;
}

/* 0x470020 */
int audioopt_screen_layout_funtxt_b(MenuScreen *screen)
{
    static const char *const names[9] = { (const char *)&DAT_00594202, (const char *)&DAT_0059420b, (const char *)&DAT_00594214, (const char *)&DAT_0059421d, (const char *)&DAT_00594226,
                                           (const char *)&DAT_00594230, (const char *)&DAT_00594239, (const char *)&DAT_00594242, (const char *)&DAT_0059424b };
    audioopt_layout(screen, names);
    return 0;
}
