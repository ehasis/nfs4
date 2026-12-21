/* seg070: network menu screens (connection/provider selection, session list, address input, game options, version mismatch). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>

/* address of a global / of an original function as a value passed to the game */
#define CBF(name, a)        ((void *)(name))   /* CB with the function name (the function itself) */

/* menu entry raw fields: flags byte at +8 (bit0 disabled, bit7 hidden), callback at +0x84 */
#define EFLAGS(e)    (*((unsigned char *)(e) + 8))
#define ECALLBACK(e) (*(void **)PSLOT(MenuEntry, e, 0x84))   /* pointer slot (spec R09b) */
/* the item array of a select list (MenuEntrySelectlist +0x8c): records of 0xc bytes (SelItem), name pointer at +0 */
#define SL_ITEMS(l)      (*(char **)PSLOT(MenuEntry, l, 0x8c))
#define SL_ITEM_NAME(it) (*(char **)PSLOT(SelItem, it, 0x0))
#define FIND(screen, name) ((MenuEntry *)ui_find_entry_by_name((screen), (name)))
/* g_gamelist: the session list widget (pointer slot; int in datasyms.tsv) */
#define GAMELIST     (*(char **)&g_gamelist)
/* DAT_0068c534..0x68c53c: the 3 lines of the version message (pointer slots; unsigned long in datasyms.tsv) */
#define VER_LINES    ((char **)&DAT_0068c534)



/* module init: stores the address of the flag DAT_0082651c at DAT_005b3850 */
/* 0x47c1f0 */
void netmenu_set_flag_ptr(void)
{
    *(void **)&g_flagptr = (void *)&g_d651c;   /* pointer slot (unsigned long in datasyms.tsv) */
}

/* 1 if s is non-NULL and holds a character other than ' ' */
/* 0x47c200 */
int netmenu_text_not_blank(char *s)
{
    int found = 0;
    unsigned int i;

    if (s == NULL)
        return 0;
    if (strlen(s) == 0)
        return 0;
    for (i = 0; i < strlen(s); i++) {
        if (s[i] != ' ')
            found = 1;
    }
    return found;
}

/* redraw callback of net_enum_sessions: draws the current menu screen and the cursor */
/* 0x47c270 */
int netmenu_enum_draw_frame_cb(int a, int b)
{
    (void)a;
    (void)b;
    thrashed_begin_frame();
    menu_draw_entries(menu_get_current_screen());
    mouse_poll_click_key();
    thrashed_draw_cursor();
    thrashed_end_frame();
    return 0;
}

/* enumerate the sessions and rebuild the 12-byte item array (name pointer at +0) of the list widget */
/* 0x47c2c0 */
void netmenu_refresh_session_list(void *list)
{
    char *l = (char *)list;
    char *items;
    int i;

    mouse_set_cursor_type(1);
    g_sess = net_enum_sessions(0x180, &g_gamename, 1, CBF(netmenu_enum_draw_frame_cb, 0x47c270));
    mouse_set_cursor_type(0);
    g_sess_timer = g_ticks + 0x500;
    if (SL_ITEMS(l) != NULL) {
        mem_free(SL_ITEMS(l));
        SL_ITEMS(l) = NULL;
    }
    if (*g_sess != 0) {
        *(int *)(l + 0x64) = *g_sess;
        items = mem_alloc(&DAT_0059486c, (*(int *)(l + 0x64) + 1) * PSIZE(SelItem), 0);
        SL_ITEMS(l) = items;
        for (i = 0; i < *g_sess; i++) {
            SL_ITEM_NAME(SL_ITEMS(l) + i * PSIZE(SelItem)) = (char *)g_sess + 4 + i * 0x40;
            *(unsigned char *)(i * PSIZE(SelItem) + 4 + SL_ITEMS(l)) = 0;
        }
    } else {
        *(int *)(l + 0x64) = 1;
        items = mem_alloc(&DAT_0059486d, (*(int *)(l + 0x64) + 1) * PSIZE(SelItem), 0);
        SL_ITEMS(l) = items;
        SL_ITEM_NAME(SL_ITEMS(l)) = text_get(0x2f3);
        *(unsigned char *)(SL_ITEMS(l) + 4) = 0;
    }
    fewid_gamelist_layout((MenuEntrySelectlist *)l);
}

/* message box "Game Versions Differ: / Local = <info> / Host  = <info+0x32>" */
/* 0x47c450 */
void netmenu_show_version_mismatch(char *info)
{
    strcpy(&DAT_0068c480, "Game Versions Differ:");
    sprintf(&DAT_0068c4bc, "Local = %s", info);
    sprintf(&DAT_0068c4f8, "Host  = %s", info + 0x32);
    VER_LINES[1] = &DAT_0068c4bc;
    VER_LINES[2] = &DAT_0068c4f8;
    VER_LINES[0] = &DAT_0068c480;
    ui_show_message(3, VER_LINES, 0x280, 0, 0);
}

/* game options screen (mode 0 = create LAN game, 1 = create at address, 2 = modem) */
/* 0x47c4f0 */
void netmenu_show_game_options(unsigned int mode)
{
    memclear(NFS4_BLK(DAT_0068c540), 0x14); DATA_CLEARED(NFS4_BLK(DAT_0068c540), 0x14);
    memclear(NFS4_BLK(DAT_0068c554), 0x14); DATA_CLEARED(NFS4_BLK(DAT_0068c554), 0x14);
    memclear(NFS4_BLK(DAT_0068c568), 8); DATA_CLEARED(NFS4_BLK(DAT_0068c568), 8);
    memclear(NFS4_BLK(DAT_0068c570), 0xc); DATA_CLEARED(NFS4_BLK(DAT_0068c570), 0xc);
    (*(char * *)&DAT_0068c568) = text_get(0x21f);
    (*(char * *)&DAT_0068c540) = text_get(0x225);
    DAT_0068c544 = text_get(0x226);
    DAT_0068c548 = 0;
    DAT_0068c54c = text_get(0x227);
    DAT_0068c550 = text_get(0x228);
    (*(char * *)&DAT_0068c554) = text_get(0x229);
    DAT_0068c558 = text_get(0x22a);
    DAT_0068c55c = 0;
    DAT_0068c560 = text_get(0x22b);
    DAT_0068c564 = text_get(0x22c);
    (*(char * *)&DAT_0068c570) = text_get(0x32e);
    DAT_0068c574 = text_get(0x2fd);
    g_opt_mode = mode;
    if (mode == 0) {
        g_d651c = 1;
        g_net_flag_7c4d40 = 0;
    } else if (mode == 1) {
        g_d651c = 1;
        g_net_flag_7c4d40 = 1;
    } else if (mode == 2) {
        g_d651c = 0;
        g_net_flag_7c4d40 = 0;
    }
    g_opt_a = (g_d651c == 0);
    g_opt_b = (g_net_flag_7c4d40 == 0);
    ui_show_buttons(1, (char **)&DAT_0068c568, 5, (char **)&DAT_0068c540, (int **)&DAT_005b384c, (void *)&DAT_0068c554, 2, (char **)&DAT_0068c570,
                    0, 0, 0, CBF(netmenu_game_options_cb, 0x47ca10));
}

/* input box for the host address (callback netmenu_address_input_cb) */
/* 0x47c6b0 */
void netmenu_show_address_input(void)
{
    DAT_0068c57c = text_get(0x221);
    DAT_0068c580 = text_get(0x214);
    DAT_0068c584 = text_get(0x32e);
    DAT_0068c588 = text_get(0x2fd);
    ui_show_input(2, &DAT_0068c57c, 2, &DAT_0068c584, 0, (unsigned char *)(&g_addr), 0x1d, 1,
                  CBF(netmenu_address_input_cb, 0x47c870), -1);
}

/* "<text 0x21d>: <modem name>" in the 30-byte buffer 0x68c590 */
/* 0x47c720 */
char *netmenu_format_device_label(void)
{
    char *buf = &DAT_0068c590;
    char *name;

    strcpy(buf, text_get(0x21d));
    strcat(buf, &DAT_0059489a);
    name = (&g_modemnames) + g_modem * 0x1e;
    if (name != NULL)
        strncat(buf, name, 0x1d - strlen(buf));
    buf[0x1d] = 0;
    return buf;
}

/* "<text 0x21e>: <port+1>" in buffer 0x68c5b0 */
/* 0x47c7e0 */
char *netmenu_format_port_label(void)
{
    int n;
    char *t;

    n = g_port + 1;
    t = text_get(0x21e);
    sprintf(&DAT_0068c5b0, "%s: %d", t, n);
    return &DAT_0068c5b0;
}

/* input callback of the game name box */
/* 0x47c810 */
int netmenu_game_name_input_cb(int event, unsigned char *done)
{
    unsigned int btn;

    *done = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            if (netmenu_text_not_blank(ui_get_input_buffer()) != 0)
                netmenu_show_game_options(0);
        } else if (btn == 1) {
            *done = 1;
        }
    }
    if (event == 3)
        *done = 1;
    return 0;
}

/* input callback of the address box: connect to the typed address; returns 5 on success */
/* 0x47c870 */
int netmenu_address_input_cb(int event, unsigned char *done)
{
    int ret = 0;
    char *text;
    unsigned int btn;
    int i;
    int addr[5];

    text = ui_get_input_buffer();
    *done = 0;
    btn = ui_get_selected_button();
    if (event == 1) {
        if (btn == 0) {
            if (netmenu_text_not_blank(text) != 0) {
                strcpy((&g_addr), text);
                if (net_copy_session_addr(text, addr) != 0) {
                    *done = 1;
                    ui_show_message_text_id(0x216);
                    for (i = 0; i < 15; i++)
                        menu_redraw_frame();
                    if (net_start_client_session(addr) != 0) {
                        ret = 5;
                        ui_message_reset_timer();
                        menu_redraw_frame();
                    }
                }
            }
        } else if (btn == 1) {
            *done = 1;
        }
        fe_key_flush_set(0);
    }
    if (event == 3) {
        *done = 1;
        fe_key_flush_set(0);
    }
    return ret;
}

/* menu callback of the network (LAN) menu */
/* 0x47c980 */
int netmenu_network_menu_cb(int event, unsigned char *done)
{
    unsigned int btn;

    *done = 0;
    if (net_open_provider_2(&g_gamename) != 0) {
        if (event == 1) {
            btn = ui_get_selected_button();
            if (btn == 0)
                netmenu_show_game_options(1);
            else if (btn == 1)
                netmenu_show_address_input();
            else if (btn == 2)
                *done = 1;
            return 0;
        }
        if (event != 3)
            return 0;
    }
    *done = 1;
    return 0;
}

/* callback of the game options buttons: start the game per mode (DAT_0068c804), toggle options */
/* 0x47ca10 */
int netmenu_game_options_cb(int event, unsigned char *done)
{
    int ret = 0;
    unsigned int btn;
    char *text;

    *done = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            if (g_opt_mode == 0) {
                text = ui_get_input_buffer();
                if (netmenu_text_not_blank(text) != 0 && net_create_session(text, 1) != 0) {
                    *done = 1;
                    return 5;
                }
            } else if (g_opt_mode == 1) {
                if (net_create_session("gamename", 2) != 0) {
                    *done = 1;
                    return 5;
                }
            } else if (g_opt_mode == 2) {
                g_is_host = 1;
                g_conntype = g_opt_mode;
                if (netstart_begin_session(g_modem) != 0) {
                    ui_message_reset_timer();
                    menu_redraw_frame();
                    *done = 1;
                    return 5;
                }
                g_conntype = 0;
            }
        } else if (btn == 1) {
            *done = 1;
        } else {
            switch (ui_get_selected_extra_button()) {
            case 0:
                g_d651c = 0;
                break;
            case 1:
                g_opt_a = 0;
                break;
            case 3:
                g_opt_b = 0;
                break;
            case 4:
                g_net_flag_7c4d40 = 0;
                break;
            }
            *done = 0;
        }
        fe_key_flush_set(0);
    }
    if (event == 3) {
        *done = 1;
        fe_key_flush_set(0);
    }
    return ret;
}

/* menu callback of the serial menu: connect / cycle the COM port / back */
/* 0x47cb90 */
int netmenu_serial_menu_cb(int event, unsigned char *done)
{
    int ret = 0;
    unsigned int btn;

    *done = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            g_conntype = 3;
            if (netstart_begin_session(0) != 0) {
                ui_message_reset_timer();
                menu_redraw_frame();
                *done = 1;
                ret = 5;
            }
        } else if (btn == 1) {
            g_port = (g_port + 1) % 4;
            netmenu_format_port_label();
        } else if (btn == 2) {
            *done = 1;
        }
        fe_key_flush_set(0);
    }
    if (event == 3) {
        *done = 1;
        fe_key_flush_set(0);
    }
    return ret;
}

/* input callback of the modem phone number box */
/* 0x47cc50 */
int netmenu_modem_name_input_cb(int event, unsigned char *done)
{
    int ret = 0;
    unsigned int btn;

    *done = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            if (netmenu_text_not_blank(ui_get_input_buffer()) != 0) {
                strcpy((&g_phone), ui_get_input_buffer());
                if (strlen((&g_phone)) == 0) {
                    *done = 0;
                    return 0;
                }
                *done = 1;
                g_is_host = 0;
                g_conntype = 2;
                if (netstart_begin_session(g_modem) != 0) {
                    ui_message_reset_timer();
                    menu_redraw_frame();
                    ret = 5;
                } else {
                    ret = 0;
                }
            }
        } else if (btn == 1) {
            *done = 1;
        }
        fe_key_flush_set(0);
    }
    if (event == 3) {
        *done = 1;
        fe_key_flush_set(0);
    }
    return ret;
}

/* menu callback of the modem menu: cycle device (when several), enter number, game options, back */
/* 0x47cd70 */
int netmenu_modem_menu_cb(int event, unsigned char *done)
{
    unsigned int btn;
    int nmodems;
    int enter_number = 0;

    *done = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        nmodems = g_nmodems;
        if (nmodems > 1) {
            switch (btn) {
            case 0:
                *done = 0;
                g_modem = (g_modem + 1) % nmodems;
                DAT_0068c624 = netmenu_format_device_label();
                break;
            case 1:
                enter_number = 1;
                break;
            case 2:
                netmenu_show_game_options(2);
                *done = 0;
                break;
            case 3:
                *done = 1;
                break;
            }
        } else {
            if (btn == 0) {
                enter_number = 1;
            } else if (btn == 1) {
                netmenu_show_game_options(2);
                *done = 0;
            } else if (btn == 2) {
                *done = 1;
            }
        }
        if (enter_number) {
            *done = 0;
            DAT_0068c5c4 = text_get(0x21c);
            DAT_0068c5c8 = text_get(0x219);
            DAT_0068c5cc = text_get(0x32e);
            DAT_0068c5d0 = text_get(0x2fd);
            ui_show_input(2, &DAT_0068c5c4, 2, &DAT_0068c5cc, 0, (unsigned char *)(&g_phone), 0x1d, 4,
                          CBF(netmenu_modem_name_input_cb, 0x47cc50), -1);
        }
    }
    if (event == 3) {
        *done = 1;
        fe_key_flush_set(0);
    }
    return 0;
}

/* yes/no callback of the disconnect confirmation: yes -> 3, no -> 2 */
/* 0x47ceb0 */
int netmenu_disconnect_menu_cb(unsigned int event, unsigned char *done)
{
    int ret = 0;
    int btn;

    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            if (done != NULL)
                *done = 1;
            ret = 3;
        } else {
            if (btn == 1) {
                if (done != NULL)
                    *done = 1;
            } else if (done != NULL) {
                *done = 0;
            }
            ret = 2;
        }
    } else if (event == 3) {
        if (done != NULL)
            *done = 1;
        return 2;
    }
    return ret;
}

/* join the selected session of the list (skips the "no sessions" placeholder); returns 5 on success */
/* 0x47cf40 */
int netmenu_join_selected_session(void)
{
    int ret = 0;
    int i;
    char *list;
    int addr[5];

    if (*g_sess != 0) {
        list = GAMELIST;
        if (strcmp(text_get(0x2f3), SL_ITEM_NAME(SL_ITEMS(list) + *(int *)(list + 0x68) * PSIZE(SelItem))) == 0)
            return 0;
        list = GAMELIST;
        memcpy(addr, (char *)g_sess + *(int *)(list + 0x68) * 0x40 + 0x30, 20);
        ui_show_message_text_id(0x216);
        for (i = 0; i < 15; i++)
            menu_redraw_frame();
        if (net_start_client_session(addr) != 0) {
            ret = 5;
            ui_message_reset_timer();
            menu_redraw_frame();
        }
    }
    return ret;
}

/* button "network": LAN menu, or straight to the address input when DAT_007c3c18 is set */
/* 0x47d010 */
int netmenu_on_network_selected(void)
{
    if (g_islan != 0) {
        if (net_open_provider_2(&g_gamename) != 0)
            netmenu_show_address_input();
    } else {
        DAT_0068c5d8 = text_get(0x21a);
        DAT_0068c5dc = text_get(0x21f);
        DAT_0068c5e0 = text_get(0x221);
        DAT_0068c5e4 = text_get(0x2fd);
        ui_show_menu(1, &DAT_0068c5d8, 3, &DAT_0068c5dc, 0, 0, 1, CBF(netmenu_network_menu_cb, 0x47c980));
    }
    return 0;
}

/* button "serial": menu with the COM port label */
/* 0x47d0c0 */
int netmenu_on_serial_selected(void)
{
    DAT_0068c5e8 = text_get(0x21b);
    DAT_0068c5ec = text_get(0x222);
    DAT_0068c5f0 = netmenu_format_port_label();
    DAT_0068c5f4 = text_get(0x2fd);
    ui_show_menu(1, &DAT_0068c5e8, 3, &DAT_0068c5ec, 0, 0, 1, CBF(netmenu_serial_menu_cb, 0x47cb90));
    return 0;
}

/* button "modem": menu (with a device line when more than one modem) */
/* 0x47d140 */
int netmenu_on_modem_selected(void)
{
    if (g_modem >= g_nmodems)
        g_modem = 0;
    DAT_0068c5f8 = text_get(0x21c);
    if (g_nmodems > 1) {
        DAT_0068c624 = netmenu_format_device_label();
        DAT_0068c628 = text_get(0x223);
        DAT_0068c62c = text_get(0x224);
        DAT_0068c630 = text_get(0x2fd);
        ui_show_menu(1, &DAT_0068c5f8, 4, &DAT_0068c624, 0, 0, 1, CBF(netmenu_modem_menu_cb, 0x47cd70));
    } else {
        DAT_0068c624 = text_get(0x223);
        DAT_0068c628 = text_get(0x224);
        DAT_0068c62c = text_get(0x2fd);
        ui_show_menu(1, &DAT_0068c5f8, 3, &DAT_0068c624, 0, 0, 1, CBF(netmenu_modem_menu_cb, 0x47cd70));
    }
    return 0;
}

/* button "creategame": game name input box */
/* 0x47d240 */
int netmenu_show_game_name_input(void)
{
    DAT_0068c600 = text_get(0x218);
    DAT_0068c60c = text_get(0x32e);
    DAT_0068c610 = text_get(0x2fd);
    ui_show_input(1, &DAT_0068c600, 2, &DAT_0068c60c, 0, (unsigned char *)(&g_gamename), 10, 1,
                  CBF(netmenu_game_name_input_cb, 0x47c810), 1);
    return 0;
}

/* button "refreshlist" */
/* 0x47d2c0 */
int netmenu_refresh_button_cb(void)
{
    netmenu_refresh_session_list(GAMELIST);
    return 0;
}

/* "escape" handler of the setup screen: yes/no confirmation */
/* 0x47d2f0 */
int netmenu_show_disconnect_confirm(void)
{
    DAT_0068c614 = text_get(0x333);
    DAT_0068c618 = text_get(0x2fb);
    DAT_0068c61c = text_get(0x2fc);
    ui_show_menu(1, &DAT_0068c614, 2, &DAT_0068c618, 0, 0, 0, CBF(netmenu_disconnect_menu_cb, 0x47ceb0));
    return 0;
}

/* enable/disable the location/opponent/assists buttons of the setup screen by track mode */
/* 0x47d370 */
int netmenu_update_setup_buttons(MenuScreen *screen)
{
    MenuEntry *e;
    MenuEntry *assists;
    MenuEntry *assists_button;

    g_trackmode = (&g_modetbl)[DAT_0068c810];
    g_opt_c9c = (&g_valtbl)[DAT_0068c810];

    e = FIND(screen, "MAIN_LOCATION_BUTTON");
    EFLAGS(e) &= 0xfe;
    if (g_is_host == 0 || g_trackmode == 1 || g_trackmode == 2)
        EFLAGS(e) |= 0x01;

    e = FIND(screen, "MAIN_LOCATION_CASCADE");
    EFLAGS(e) &= 0x7e;
    if (g_trackmode == 1 || g_trackmode == 2)
        EFLAGS(e) |= 0x81;
    if (g_is_host == 0)
        EFLAGS(e) |= 0x01;

    e = FIND(screen, "MAIN_OPPONENT_BUTTON");
    EFLAGS(e) &= 0xfe;
    if (g_is_host == 0 || g_trackmode == 1 || g_trackmode == 2)
        EFLAGS(e) |= 0x01;

    e = FIND(screen, "MAIN_OPPONENT_CASCADE");
    EFLAGS(e) &= 0x7e;
    if (g_trackmode == 1 || g_trackmode == 2)
        EFLAGS(e) |= 0x81;
    if (g_is_host == 0)
        EFLAGS(e) |= 0x01;

    assists_button = FIND(screen, "ASSISTS_BUTTON");
    assists = FIND(screen, "ASSISTS");
    setupscr_update_assists_buttons(assists, assists_button);
    return 0;
}

/* track index = table[mode] (+ value for modes 1 and 2) */
/* 0x47d4c0 */
void netmenu_update_track_index(void)
{
    int t = (&g_tracktbl)[g_trackmode];

    if (g_trackmode == 1 || g_trackmode == 2)
        t += g_opt_c9c;
    DAT_0068c810 = t;
}

/* per-frame update of the setup screen */
/* 0x47d500 */
int netmenu_setup_screen_update(MenuScreen *screen)
{
    MenuEntry *e;
    MenuEntry *assists;
    MenuEntry *assists_button;
    int cur;

    if (g_is_host == 0)
        netmenu_update_track_index();
    cur = DAT_0068c810;
    if (cur != g_track_prev) {
        g_track_prev = cur;
        netmenu_update_setup_buttons(screen);
    }
    if (g_trackmode == 1 || g_trackmode == 2) {
        e = FIND(screen, "MAIN_OPPONENT_BUTTON");
        PFIELD(MenuEntryHeader, &e->hdr, listname) = &DAT_0059492f;
    } else {
        e = FIND(screen, "MAIN_OPPONENT_BUTTON");
        PFIELD(MenuEntryHeader, &e->hdr, listname) = NULL;
    }
    assists_button = FIND(screen, "ASSISTS_BUTTON");
    assists = FIND(screen, "ASSISTS");
    setupscr_update_assists_buttons(assists, assists_button);
    return 0;
}

/* unused stub (returns 0) */
/* 0x47d5b0 */
int netmenu_stub_ret0_a(void)
{
    return 0;
}

/* setup screen init: reset the name buttons, bind the entry callbacks */
/* 0x47d5d0 */
int netmenu_setup_screen_init(MenuScreen *screen)
{
    MenuEntry *e;

    memset(&g_namebtns, 1, 0x10);
    if (g_net_flag_7c4d40 != 0) {
        g_w3862 = 0;
        if (g_trackmode == 3) {
            DAT_0068c810 = 0;
            g_trackmode = 0;
        }
    }
    netmenu_update_track_index();
    g_track_prev = DAT_0068c810;
    netmenu_update_setup_buttons(screen);
    e = FIND(screen, "SET_PLAYERNAME1");
    if (g_d651c == 2)
        EFLAGS(e) |= 0x01;
    ECALLBACK(e) = (void *)setupscr_show_message_a;
    e = FIND(screen, "SHOW_PLAYERNAME1");
    *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)&g_gamename;
    e = FIND(screen, "escape");
    ECALLBACK(e) = (void *)netmenu_show_disconnect_confirm;
    chatpnl_toggle_visible();
    return 0;
}

/* unused stub (returns 0) */
/* 0x47d6b0 */
int netmenu_stub_ret0_b(void)
{
    return 0;
}

/* unused stub (returns 0) */
/* 0x47d6d0 */
int netmenu_stub_ret0_c(void)
{
    return 0;
}

/* unused stub (returns 0) */
/* 0x47d6e0 */
int netmenu_stub_ret0_d(void)
{
    return 0;
}

/* connection screen init: reset the network state, disable buttons of unavailable providers, bind handlers.
   ORIGINAL BUG (reproduced): the first ui_find_entry_by_name results (escape, racenet, ipx, tcp, modem
   and the later racenet/modem/serial of the LAN case) are used without a NULL check; a menu lacking
   one of these buttons crashes the game (e.g. at 0x47d799 for "racenet"). */
/* 0x47d700 */
int netmenu_connection_screen_init(MenuScreen *screen)
{
    MenuEntry *e;
    int r;

    if (g_net_abort2 != 0) {
        ui_show_message_text_id(0x346);
        g_net_abort2 = 0;
    }
    packet_shutdown();
    chat_clear_lists();
    g_d6518 = 0;
    g_d651c = 0;
    g_d4d3c = 0;
    g_trackmode = 0;
    g_conntype = 0;
    e = FIND(screen, "escape");
    ECALLBACK(e) = (void *)netmenu_escape_cb;
    e = FIND(screen, "racenet");
    r = net_select_provider(3);
    if (r == 0 || npsq_acquire_first_dll() == 0)
        EFLAGS(e) |= 0x01;               /* NULL deref here when "racenet" is missing (original bug) */
    if (net_select_provider(1) == 0) {
        e = FIND(screen, "ipx");
        EFLAGS(e) |= 0x01;
    }
    if (net_select_provider(2) == 0) {
        e = FIND(screen, "tcp");
        EFLAGS(e) |= 0x01;
    }
    if (g_nmodems == 0)
        netstart_fill_name_list(&g_nmodems);
    if (g_nmodems == 0) {
        e = FIND(screen, "modem");
        EFLAGS(e) |= 0x01;
    }
    /* no serial port in the SDL build (R03b D1, D7): the game never disables this button on its own */
    e = FIND(screen, "serial");
    if (e != NULL)
        EFLAGS(e) |= 0x01;
    if (g_islan != 0) {
        e = FIND(screen, "racenet");
        EFLAGS(e) |= 0x01;
        e = FIND(screen, "modem");
        EFLAGS(e) |= 0x01;
        e = FIND(screen, "serial");
        EFLAGS(e) |= 0x01;
    }
    e = FIND(screen, "tcp");
    if (e != NULL)
        ECALLBACK(e) = (void *)netmenu_on_network_selected;
    e = FIND(screen, "modem");
    if (e != NULL)
        ECALLBACK(e) = (void *)netmenu_on_modem_selected;
    e = FIND(screen, "serial");
    if (e != NULL)
        ECALLBACK(e) = (void *)netmenu_on_serial_selected;
    return 0;
}

/* "escape" handler of the connection screen: back (returns 3) */
/* 0x47d8e0 */
int netmenu_escape_cb(void)
{
    g_net_flag_7c4d40 = 0;
    g_trackmode = 0;
    return 3;
}

/* sets the connection type (2 modem, 3 serial, 4 ipx/tcp/racenet) from the codelink of the selected entry */
/* 0x47d910 */
int netmenu_detect_connection_type(MenuScreen *list)
{
    int idx;
    MenuEntry *e;

    idx = *(short *)((char *)list + 0x1a) + *(short *)((char *)list + 0x18);
    e = &g_menu_entries[idx];
    if (e->hdr.kind == 6 && PFIELD(MenuEntryHeader, &e->hdr, codelink) != NULL) {
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "modem") != 0)
            g_conntype = 2;
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "serial") != 0)
            g_conntype = 3;
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "ipx") != 0)
            g_conntype = 4;
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "tcp") != 0)
            g_conntype = 4;
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &e->hdr, codelink), "racenet") != 0)
            g_conntype = 4;
    }
    return 0;
}

/* unused stub (returns 0) */
/* 0x47da00 */
int netmenu_stub_ret0_e(void)
{
    return 0;
}

/* per-frame update of the join screen: periodic session refresh, enable "joingame" only with sessions */
/* 0x47da20 */
int netmenu_join_screen_update(MenuScreen *screen)
{
    MenuEntry *e;
    int now = g_ticks;
    short *sess;

    if (g_sess_timer < now) {
        if (ui_is_active() == 0) {
            g_sess_timer = now + 0x500;
            netmenu_refresh_session_list(GAMELIST);
        }
    }
    e = FIND(screen, "joingame");
    sess = g_sess;
    EFLAGS(e) |= 0x01;
    if (sess != NULL) {
        EFLAGS(e) &= 0xfe;
        if (*sess == 0)
            EFLAGS(e) |= 0x01;
    }
    return 0;
}

/* join screen init: bind creategame / joingame / refreshlist */
/* 0x47daa0 */
int netmenu_join_screen_init(MenuScreen *screen)
{
    MenuEntry *e;

    e = FIND(screen, "creategame");
    ECALLBACK(e) = (void *)netmenu_show_game_name_input;
    e = FIND(screen, "joingame");
    ECALLBACK(e) = (void *)netmenu_join_selected_session;
    EFLAGS(e) |= 0x01;
    if (g_sess != NULL && *g_sess != 0)
        EFLAGS(e) &= 0xfe;
    e = FIND(screen, "refreshlist");
    ECALLBACK(e) = (void *)netmenu_refresh_button_cb;
    g_sess_timer = 0;
    if (g_islan != 0) {
        e = FIND(screen, "creategame");
        EFLAGS(e) |= 0x01;
    }
    return 0;
}

/* unused stub (returns 0) */
/* 0x47db60 */
int netmenu_stub_ret0_f(void)
{
    return 0;
}
