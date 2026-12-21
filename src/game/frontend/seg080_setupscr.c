/* seg080: race setup screen (setupscr_*): per-screen update callbacks that enable/disable/hide entries by game mode. */
#include "nfs4.h"
#include <stdio.h>

#define EFLAGS(e)    (*((unsigned char *)(e) + 8))          /* entry flags byte: bit0 disabled, bit7 hidden */
#define EDW(e, off)  (*(char **)PSLOT(MenuEntry, e, off))   /* pointer slot of an entry (ptr64) */
#define FIND(screen, name) ((unsigned char *)ui_find_entry_by_name((screen), (name)))

#define PURSUIT_TEXT (*(short *)((unsigned char *)&DAT_005b8000 + g_pursuit * 2))

/* clear disabled and hidden */
/* 0x48f850 */
int setupscr_enable_and_show_entry(void *entry)
{
    EFLAGS(entry) &= 0x7e;
    return 0;
}

/* clear disabled; set it again in modes 1 and 2 */
/* 0x48f870 */
int setupscr_disable_if_mode_1_or_2(void *entry)
{
    EFLAGS(entry) &= 0xfe;
    if (g_trackmode == 1 || g_trackmode == 2)
        EFLAGS(entry) |= 1;
    return 0;
}

/* clear disabled+hidden; set both in modes 1 and 2 */
/* 0x48f8a0 */
int setupscr_disable_and_hide_if_mode_1_or_2(void *entry)
{
    EFLAGS(entry) &= 0x7e;
    if (g_trackmode == 1 || g_trackmode == 2)
        EFLAGS(entry) |= 0x81;
    return 0;
}

/* 0x48f8d0 */
int setupscr_show_message_a(void)
{
    fe_show_message_dialog(0, &g_gamename);
    return 2;
}

/* 0x48f900 */
int setupscr_show_message_b(void)
{
    fe_show_message_dialog(1, &g_name2);
    return 2;
}

/* before the first screen update: opponent list name and assists/pursuit help texts */
/* 0x48f930 */
int setupscr_pre_update_a(MenuScreen *screen)
{
    int mode;
    unsigned char *e, *assists_button, *assists;

    mode = g_trackmode;
    *(char **)PSLOT(MenuEntry, g_ent_a, 0x1c) = NULL;
    if (mode == 1 || mode == 2)
        *(char **)PSLOT(MenuEntry, g_ent_a, 0x1c) = &DAT_00597027;   /* "opcars" */
    assists_button = FIND(screen, "ASSISTS_BUTTON");
    assists = FIND(screen, "ASSISTS");
    setupscr_update_assists_buttons(assists, assists_button);
    e = FIND(screen, "PURSUIT_MODE_SELECTORb");
    if (e != NULL && g_trackmode == 3)
        EDW(e, 0x14) = text_get(PURSUIT_TEXT);
    e = FIND(screen, "PURSUIT_MODE_SELECTORc");
    if (e != NULL && g_trackmode == 3)
        EDW(e, 0x14) = text_get(PURSUIT_TEXT);
    return 0;
}

/* 0x48fa00 */
int setupscr_set_screen_data_a(MenuScreen *screen)
{
    screen->uibind_table = (void *)&DAT_005b8008;
    return 0;
}

/* texts 0x3be/0x3bf on the "assists" entry and enable/disable both entries by mode */
/* 0x48fa30 */
void setupscr_update_assists_buttons(void *assists_button, void *assists)
{
    int disable = 0, flag = 0, id;

    if (g_conntype > 1 && g_is_host == 0)
        disable = 1;
    switch (g_trackmode) {
    case 0:
        flag = (g_cb4 != 0 || g_cb8 != 0 || g_cbc != 0 || g_cc0 != 0) ? 1 : 0;
        break;
    case 1:
    case 2:
        flag = 0;
        disable = 1;
        break;
    case 3:
        flag = (g_cc4 != 0 || g_cc0 != 0) ? 1 : 0;
        break;
    default:
        break;
    }
    id = flag ? 0x3be : 0x3bf;
    EDW(assists_button, 0x58) = text_get(id);
    if (disable) {
        EFLAGS(assists_button) |= 1;
        EFLAGS(assists) |= 1;
    } else {
        EFLAGS(assists_button) &= 0xfe;
        EFLAGS(assists) &= 0xfe;
    }
}

/* first screen update: opponent texts, entry visibility, sub title "<text 0x461> - <race type>" */
/* 0x48fb30 */
int setupscr_update_screen_a(MenuScreen *screen)
{
    unsigned char *e, *assists_button, *assists;
    short *list;
    int *sel;

    if (g_trackmode == 1 || g_trackmode == 2) {
        *(char **)PSLOT(MenuEntry, g_ent_a, 0x5c) = text_get(0x40e);
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        if (e != NULL)
            EDW(e, 0x5c) = text_get(0x40f);
    } else {
        *(char **)PSLOT(MenuEntry, g_ent_a, 0x5c) = text_get(0x410);
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        if (e != NULL)
            EDW(e, 0x5c) = text_get(0x411);
    }
    assists_button = FIND(screen, "ASSISTS_BUTTON");
    assists = FIND(screen, "ASSISTS");
    setupscr_update_assists_buttons(assists, assists_button);
    e = FIND(screen, "PURSUIT_MODE_SELECTORb");
    if (e != NULL) {
        if (g_trackmode == 3) {
            EDW(e, 0x14) = text_get(PURSUIT_TEXT);
            EFLAGS(e) &= 0x7f;
        } else {
            EFLAGS(e) |= 0x80;
        }
    }
    e = FIND(screen, "PURSUIT_MODE_SELECTORc");
    if (e != NULL) {
        if (g_trackmode == 3) {
            EFLAGS(e) &= 0x7f;
            EDW(e, 0x14) = text_get(PURSUIT_TEXT);
        } else {
            EFLAGS(e) |= 0x80;
        }
    }
    e = FIND(screen, "gamelevel1");
    if (e != NULL) {
        if (g_trackmode == 1 || g_trackmode == 2)
            EFLAGS(e) &= 0x7f;
        else
            EFLAGS(e) |= 0x80;
        if (g_trackmode == 1)
            EDW(e, 0x14) = text_get(0xd1);
        else if (g_trackmode == 2)
            EDW(e, 0x14) = text_get(0xd0);
        else
            EDW(e, 0x14) = NULL;
    }
    e = FIND(screen, "gamelevel2");
    if (e != NULL) {
        if (g_trackmode == 1 || g_trackmode == 2)
            EFLAGS(e) &= 0x7f;
        else
            EFLAGS(e) |= 0x80;
    }
    e = FIND(screen, "SUB_TITLE");
    if (e != NULL) {
        char *a, *b;
        list = (short *)ui_multgrid_get_list("racetype", &sel);
        a = text_get((int)list[*sel]);
        b = text_get(0x461);
        sprintf((&g_subtitle), "%s - %s", b, a);
        EDW(e, 0x58) = (&g_subtitle);
    }
    if (g_trackmode == 3) {
        e = FIND(screen, "MAIN_OPPONENT_BUTTON");
        EFLAGS(e) |= 1;
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        EFLAGS(e) |= 0x81;
    } else {
        e = FIND(screen, "MAIN_OPPONENT_BUTTON");
        EFLAGS(e) &= 0xfe;
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        EFLAGS(e) &= 0x7e;
    }
    return 0;
}

/* 0x48fdf0 */
int setupscr_stub_return_0_a(void)
{
    return 0;
}

/* 0x48fe10 */
int setupscr_pre_update_b(MenuScreen *screen)
{
    int mode;
    unsigned char *assists_button, *assists;

    mode = g_trackmode;
    *(char **)PSLOT(MenuEntry, g_ent_b, 0x1c) = NULL;
    if (mode == 1 || mode == 2)
        *(char **)PSLOT(MenuEntry, g_ent_b, 0x1c) = &DAT_0059716b;   /* "opcars" */
    assists_button = FIND(screen, "ASSISTS_BUTTON");
    assists = FIND(screen, "ASSISTS");
    setupscr_update_assists_buttons(assists, assists_button);
    return 0;
}

/* 0x48fe80 */
int setupscr_set_screen_data_b(MenuScreen *screen)
{
    screen->uibind_table = (void *)&DAT_005b80b0;
    return 0;
}

/* second screen update (also forces the split screen flag to 1) */
/* 0x48fea0 */
int setupscr_update_screen_b(MenuScreen *screen)
{
    unsigned char *e, *assists_button, *assists;
    short *list;
    int *sel;

    g_conntype = 1;
    if (g_trackmode == 1 || g_trackmode == 2) {
        *(char **)PSLOT(MenuEntry, g_ent_b, 0x5c) = text_get(0x40e);
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        if (e != NULL)
            EDW(e, 0x5c) = text_get(0x40f);
    } else {
        *(char **)PSLOT(MenuEntry, g_ent_b, 0x5c) = text_get(0x410);
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        if (e != NULL)
            EDW(e, 0x5c) = text_get(0x411);
    }
    e = FIND(screen, "gamelevel1");
    if (e != NULL) {
        if (g_trackmode == 1 || g_trackmode == 2)
            EFLAGS(e) &= 0x7f;
        else
            EFLAGS(e) |= 0x80;
        if (g_trackmode == 1)
            EDW(e, 0x14) = text_get(0xd1);
        else if (g_trackmode == 2)
            EDW(e, 0x14) = text_get(0xd0);
        else
            EDW(e, 0x14) = NULL;
    }
    e = FIND(screen, "gamelevel2");
    if (e != NULL) {
        if (g_trackmode == 1 || g_trackmode == 2)
            EFLAGS(e) &= 0x7f;
        else
            EFLAGS(e) |= 0x80;
    }
    assists_button = FIND(screen, "ASSISTS_BUTTON");
    assists = FIND(screen, "ASSISTS");
    setupscr_update_assists_buttons(assists, assists_button);
    e = FIND(screen, "SUB_TITLE");
    if (e != NULL) {
        char *a, *b;
        list = (short *)ui_multgrid_get_list("racetype", &sel);
        a = text_get((int)list[*sel]);
        b = text_get(0x477);
        sprintf((&g_subtitle), "%s - %s", b, a);
        EDW(e, 0x58) = (&g_subtitle);
    }
    if (g_trackmode == 3) {
        e = FIND(screen, "MAIN_OPPONENT_BUTTON");
        EFLAGS(e) |= 1;
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        EFLAGS(e) |= 0x81;
    } else {
        e = FIND(screen, "MAIN_OPPONENT_BUTTON");
        EFLAGS(e) &= 0xfe;
        e = FIND(screen, "MAIN_OPPONENT_CASCADE");
        EFLAGS(e) &= 0x7e;
    }
    return 0;
}

/* 0x4900e0 */
int setupscr_stub_return_0_b(void)
{
    return 0;
}
