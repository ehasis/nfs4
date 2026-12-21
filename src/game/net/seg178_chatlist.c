/* seg178: RaceNet chat/buddy list panel (chatlist_*): three sortable lists (players, buddies, all
   users) of the lobby/room chat panel of seg048. Original module between the room code and the C
   runtime start. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* rectangle (left, top, right, bottom, width, height), passed by value (24 bytes on the stack,
   callee pops) to mouse_point_in_ltrb (seg124) */
typedef struct ChatRect { int l, t, r, b, w, h; } ChatRect;
int mouse_point_in_ltrb(ChatRect r);

/* one tab: list handle + view state, 0x120 bytes, three of them at 0x8af090 (players, buddies, users) */
typedef struct ChatTab {                          /* laid over the data block: its pointers by DPTR (ptr64, R09b) */
    DFIELD(void *, list); /* 0x00 list handle (list_create); passed on as &DPTR(void *, tab->list) */
    int ncols;            /* 0x04 number of columns */
    int sort_col;         /* 0x08 */
    int sort_dir;         /* 0x0c */
    ChatRect col[8];      /* 0x10 column header rectangles */
    DFIELD(char *, hdr[8]); /* 0xd0 column header texts */
    int row_id[8];        /* 0xf0 user id of each visible row */
    int scroll;           /* 0x110 first visible row */
    int scroll2;          /* 0x114 id to keep in view (draw callbacks) */
    int sel_count;        /* 0x118 selected rows seen while drawing */
    int rows_drawn;       /* 0x11c rows drawn so far */
} ChatTab;
/* the original's layout: on x86-64 with the layout (the pointers are 4-byte markers there, DFIELD; spec R09a; R09b) */
typedef char chattab_size_check[(sizeof(ChatTab) == 0x120) ? 1 : -1];

#define cl_tabs         ((ChatTab *)&g_chatlist_players)
#define cl_rows         ((ChatRect *)&DAT_008af420) /* row rectangles (8) */
#define cl_net_buf      ((unsigned int *)&g_payload)
#define cl_local_info   ((char *)&DAT_00852e98)
#define cl_room_name    ((char *)&g_roomname)

#define CBF(name, addr)        ((void *)name)   /* CB with the function name (the function itself) */

#define TAB_PLAYERS (&cl_tabs[0])
#define TAB_BUDDIES (&cl_tabs[1])
#define TAB_USERS   (&cl_tabs[2])

/* creates the three lists and lays out the header/row rectangles of the panel; always 0 */
/* 0x53a280 */
int chatlist_init(int arg)
{
    (void)arg;
    unsigned int desc[PSIZE(ListDesc) / 4];   /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */
    int t, i;
    ChatTab *tab;

    g_chatlist_tab_ptr = &cl_tab_index;
    cl_unk_4e0 = 0;
    cl_tab_index = 0;
    cl_hover_on = 0;
    cl_hover_id = 0;
    cl_hover_timer = 0;
    memset(desc, 0, sizeof(desc));
    desc[4] = 0x78;     /* item size */
    desc[5] = 0;
    *(void **)PSLOT(ListDesc, desc, 0x4) = CBF(chatlist_match_user_id, 0x53be20);
    TAB_PLAYERS->ncols = 6;
    desc[6] = 1;
    *(void **)PSLOT(ListDesc, desc, 0x0) = CBF(chatlist_compare_players, 0x53bea0);
    *(void **)PSLOT(ListDesc, desc, 0x8) = CBF(chatlist_draw_player_row, 0x53bfa0);
    list_create(&DPTR(void *, TAB_PLAYERS->list), desc);
    TAB_BUDDIES->ncols = 2;
    desc[6] = 1;
    *(void **)PSLOT(ListDesc, desc, 0x0) = CBF(chatlist_compare_buddies, 0x53c630);
    *(void **)PSLOT(ListDesc, desc, 0x8) = CBF(chatlist_draw_buddy_row, 0x53c6a0);
    list_create(&DPTR(void *, TAB_BUDDIES->list), desc);
    TAB_USERS->ncols = 6;
    desc[6] = 1;
    *(void **)PSLOT(ListDesc, desc, 0x0) = CBF(chatlist_compare_users, 0x53cab0);
    *(void **)PSLOT(ListDesc, desc, 0x8) = CBF(chatlist_draw_user_row, 0x53cc00);
    list_create(&DPTR(void *, TAB_USERS->list), desc);

    (*(ChatRect *)&cl_area).l = 0x113;
    (*(ChatRect *)&cl_area).t = 0x77;
    (*(ChatRect *)&cl_area).w = 0x153;
    (*(ChatRect *)&cl_area).h = 0x78;
    (*(ChatRect *)&cl_hdr_rect).l = 0x113;
    (*(ChatRect *)&cl_hdr_rect).w = 0x153;
    (*(ChatRect *)&cl_area).r = 0x266;
    (*(ChatRect *)&cl_area).b = 0xef;
    (*(ChatRect *)&cl_hdr_rect).r = 0x266;
    (*(ChatRect *)&cl_hdr_rect).t = 0x66;
    (*(ChatRect *)&cl_hdr_rect).h = 0xe;
    (*(ChatRect *)&cl_hdr_rect).b = 0x74;
    for (i = 0; i < 8; i++) {
        cl_rows[i].l = 0x113;
        cl_rows[i].t = i * 0xe + 0x7b;
        cl_rows[i].r = 0x266;
        cl_rows[i].b = cl_rows[i].t + 0xe;
        cl_rows[i].w = cl_rows[i].r - cl_rows[i].l;
        cl_rows[i].h = cl_rows[i].b - cl_rows[i].t;
    }
    for (t = 0; t < 3; t++) {
        tab = &cl_tabs[t];
        for (i = 0; i < tab->ncols; i++) {
            tab->sort_dir = 1;
            tab->sort_col = 0;
            DPTR(char *, tab->hdr[i]) = text_get((&cl_coltab)[t * 16 + i * 2]);
            tab->col[i].t = (*(ChatRect *)&cl_hdr_rect).t;
            tab->col[i].b = (*(ChatRect *)&cl_hdr_rect).b;
            tab->col[i].l = (i != 0) ? tab->col[i - 1].r : (*(ChatRect *)&cl_hdr_rect).l;
            tab->col[i].r = tab->col[i].l + (&cl_coltab)[t * 16 + i * 2 + 1] - 1;
            tab->col[i].w = tab->col[i].r - tab->col[i].l;
            tab->col[i].h = tab->col[i].b - tab->col[i].t;
        }
    }
    return 0;
}

/* empty: returns 0 */
/* 0x53a6d0 */
int chatlist_return_zero(void)
{
    return 0;
}

/* online: enables the tabs the lobby services allow and picks the first usable one; then buttons */
/* 0x53a6e0 */
int chatlist_select_default_tab(void)
{
    (&cl_tab_enabled)[1] = 0;
    (&cl_tab_enabled)[2] = 0;
    (&cl_tab_enabled)[0] = 0;
    if (g_d651c == 2) {
        if (npsq_get_state(2) != 0)
            (&cl_tab_enabled)[1] = 1;
        if (npsq_get_state(3) != 0)
            (&cl_tab_enabled)[2] = 1;
        if (npsq_get_state(4) != 0)
            (&cl_tab_enabled)[0] = 1;
        if ((&cl_tab_enabled)[*g_chatlist_tab_ptr] == 0) {
            if ((&cl_tab_enabled)[2] == 0)
                *g_chatlist_tab_ptr = 1;
            else
                *g_chatlist_tab_ptr = 2;
        }
    } else {
        (&cl_tab_enabled)[0] = 1;
        *g_chatlist_tab_ptr = 0;
    }
    chatlist_update_buttons();
    return 0;
}

/* per frame: poll server, republish local info / room settings, mouse hit tests, buttons, tabs */
/* 0x53a7b0 */
int chatlist_update(MenuScreen *arg)
{
    (void)arg;
    ChatTab *tab;
    int row;

    tab = &cl_tabs[*g_chatlist_tab_ptr];
    chatlist_poll_server();
    if (g_d651c == 2) {
        if (npsq_get_state(2) != 0) {
            if (chatlist_local_info_differs(cl_local_info) != 0)
                chatlist_publish_local_info(cl_local_info);
        }
        if (npsq_get_state(4) != 0) {
            if ((*(unsigned short *)&g_is_host) == 0) {
                if (lobby_list_take_dirty() != 0)
                    lobby_list_find_by_name(cl_room_name);
                room_unpack_race_settings();
            } else {
                room_post_settings_if_changed();
            }
        }
    } else {
        menucom_publish_players_to_ui(1, &DPTR(void *, tab->list));   /* the list handle at +0 */
    }
    cl_sel = -1;
    if (mouse_point_in_ltrb((*(ChatRect *)&cl_area)) != 0) {
        row = chatlist_hit_test_row();
        if (row == -1) {
            cl_hover_timer = 0;
            cl_sel = -1;
        } else {
            cl_sel = row + cl_tabs[*g_chatlist_tab_ptr].scroll;
            chatlist_update_hover();
        }
    }
    chatlist_update_buttons();
    if (g_d651c == 2) {
        (&cl_tab_enabled)[0] = 0;
        (&cl_tab_enabled)[1] = 0;
        (&cl_tab_enabled)[2] = 0;
        if (npsq_get_state(2) != 0)
            (&cl_tab_enabled)[1] = 1;
        if (npsq_get_state(3) != 0)
            (&cl_tab_enabled)[2] = 1;
        if (npsq_get_state(4) != 0)
            (&cl_tab_enabled)[0] = 1;
        if ((&cl_tab_enabled)[*g_chatlist_tab_ptr] == 0) {
            if ((&cl_tab_enabled)[2] == 0)
                *g_chatlist_tab_ptr = 1;
            else
                *g_chatlist_tab_ptr = 2;
        }
    }
    return 0;
}

/* every 0x1e00 (online) / 0x780 ticks: online asks the server and queries every buddy, offline
   sends a time request */
/* 0x53a960 */
void chatlist_poll_server(void)
{
    int interval;

    if (cl_poll_time <= g_ticks) {
        if (g_d651c == 2)
            interval = 0x1e00;
        else
            interval = 0x780;
        if (g_ticks < cl_poll_time + interval)
            return;
    }
    cl_poll_time = g_ticks;
    if (g_d651c == 2) {
        npsq_post_command(0x20, NULL, 0);
        list_iterate(&DPTR(void *, TAB_BUDDIES->list), 0, CBF(chatlist_query_user_info_cb, 0x53c8a0), 0);
    } else {
        packet_send_time_request();
    }
}

/* sets the four panel buttons (idx 0..3) from tab, selection and lobby state */
/* 0x53a9f0 */
void chatlist_update_buttons(void)
{
    char *label;
    unsigned int hide, enable;

    enable = (unsigned int)(*g_chatlist_tab_ptr != 1);
    hide = (unsigned int)(*g_chatlist_tab_ptr != 1);
    label = text_get(0x22d);
    chatpnl_set_button_flags(0, hide, enable, label);
    hide = (unsigned int)(cl_tabs[*g_chatlist_tab_ptr].sel_count != 0);
    label = text_get(0x7b);
    chatpnl_set_button_flags(1, hide, 1, label);
    if (*g_chatlist_tab_ptr == 0 && (*(unsigned short *)&g_is_host) != 0 && g_conntype == 4) {
        enable = 1;
        if (TAB_PLAYERS->sel_count == 0)
            hide = 0;
        else
            hide = 1;
    } else {
        hide = 0;
        enable = 0;
    }
    label = text_get(0x58);
    chatpnl_set_button_flags(2, hide, enable, label);
    if (g_d651c == 2) {
        enable = 1;
        hide = (unsigned int)(cl_tabs[*g_chatlist_tab_ptr].sel_count != 0);
        if (*g_chatlist_tab_ptr == 1) {
            label = text_get(0x7d);
        } else {
            label = text_get(0x7c);
            if (list_count(&DPTR(void *, TAB_BUDDIES->list)) > 0x28)
                hide = 0;
        }
    } else {
        hide = 0;
        enable = 0;
        label = text_get(0x7c);
    }
    chatpnl_set_button_flags(3, hide, enable, label);
}

/* add/remove buddy button: buddies tab removes the selected buddies, other tabs add them */
/* 0x53ab90 */
int chatlist_toggle_buddy_selected(void)
{
    void **handle;
    void *cb;

    if (*g_chatlist_tab_ptr == 1) {
        cb = CBF(chatlist_remove_buddy_cb, 0x53c440);
        handle = &DPTR(void *, TAB_BUDDIES->list);
    } else {
        cb = CBF(chatlist_add_buddy_cb, 0x53c370);
        handle = &DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list);
    }
    list_iterate(handle, 0, cb, 0);
    return 0;
}

/* sends text to the selected users (kind 2 on the buddies tab, else 1) */
/* 0x53abf0 */
int chatlist_send_chat(char *text)
{
    unsigned int kind;

    memclear(&g_chatlist_selected_count, 0x404);
    list_iterate(&DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list), 0, CBF(chatlist_collect_ids_cb, 0x53c2f0), 0);
    if (g_d651c != 2)
        (&cl_sel_ids)[g_chatlist_selected_count] = -1;
    if (*g_chatlist_tab_ptr == 1)
        kind = 2;
    else
        kind = 1;
    chat_send_message(kind, text, (&cl_sel_ids));
    return 0;
}

/* boots the selected users: online through the lobby DLL (BootUserFromRoom, cdecl, 1 arg), offline
   by flushing the player's queue. The reason argument is spilled but never used. */
/* 0x53ac90 */
int chatlist_boot_selected(int reason)
{
    (void)reason;
    int i;

    memclear(&g_chatlist_selected_count, 0x404);
    list_iterate(&DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list), 0, CBF(chatlist_collect_ids_cb, 0x53c2f0), 0);
    if (g_d651c == 2) {
        for (i = 0; i < 0x100 && (&cl_sel_ids)[i] != 0; i++)
            ((void (__cdecl *)(int))p_BootUserFromRoom)((&cl_sel_ids)[i]);
    } else {
        for (i = 0; i < 8 && (&cl_sel_ids)[i] != 0; i++)
            net_flush_player_queue((&cl_sel_ids)[i]);
    }
    return 0;
}

/* empty */
/* 0x53ad60 */
void chatlist_exit_noop(void)
{
}

/* Enter / mouse: header click sorts, row hit selects and (Enter) toggles the row flag */
/* 0x53ad70 */
void chatlist_handle_key(int key)
{
    int row;

    if (g_fe_alt_render_mode == 0) {
        if ((short)key == 0xd) {
            if (mouse_point_in_ltrb((*(ChatRect *)&cl_hdr_rect)) != 0)
                chatlist_click_header();
        }
        if (mouse_point_in_ltrb((*(ChatRect *)&cl_area)) != 0) {
            if (mouse_point_in_ltrb((*(ChatRect *)&cl_area)) == 0) {
                cl_sel = -1;
            } else {
                cl_sel = chatlist_hit_test_row();
                if (cl_sel == -1) {
                    cl_hover_timer = 0;
                    cl_sel = -1;
                } else {
                    row = cl_sel;
                    if ((short)key == 0xd && g_gl_dblclick != 0)
                        chatlist_toggle_row_flag(row);
                    cl_sel = cl_sel + cl_tabs[*g_chatlist_tab_ptr].scroll;
                    chatlist_update_hover();
                }
            }
        }
    }
}

/* Home/Up/PgUp/End/Down/PgDn scroll the list (not on the first tab); the offset is clamped to
   count-8, which goes negative for short lists (original behaviour) */
/* 0x53ae60 */
void chatlist_handle_scroll_key(unsigned int key)
{
    ChatTab *tab = &cl_tabs[*g_chatlist_tab_ptr];
    int last;

    if (*g_chatlist_tab_ptr != 0) {
        last = list_count(&DPTR(void *, tab->list)) - 8;
        if (key < 0x4900) {
            if (key >= 0x4700) {
                if (key < 0x4701) {
                    tab->scroll = 0;
                    tab->scroll2 = 0;
                } else if (key == 0x4800) {
                    tab->scroll2 = 0;
                    tab->scroll = tab->scroll - 1;
                    tab->scroll2 = 0;
                }
            }
        } else if (key < 0x4901) {
            tab->scroll = tab->scroll - 8;
            tab->scroll2 = 0;
        } else if (key < 0x5000) {
            if (key == 0x4f00) {
                tab->scroll = last;
                tab->scroll2 = 0;
            }
        } else if (key < 0x5001) {
            tab->scroll = tab->scroll + 1;
            tab->scroll2 = 0;
        } else if (key == 0x5100) {
            tab->scroll = tab->scroll + 8;
            tab->scroll2 = 0;
        }
        if (tab->scroll < 0)
            tab->scroll = 0;
        else if (last < tab->scroll)
            tab->scroll = last;
    }
}

/* draws headers and scroll arrows unless the alternate render mode is on */
/* 0x53afd0 */
void chatlist_draw(int xoff)
{
    if (g_fe_alt_render_mode == 0) {
        chatlist_draw_headers(xoff);
        chatlist_draw_scroll_arrows();
    }
}

/* selects tab 0..2 */
/* 0x53b000 */
void chatlist_set_tab(int tab)
{
    if (tab > -1 && tab < 3)
        *g_chatlist_tab_ptr = tab;
}

/* number of entries in the players list */
/* 0x53b030 */
int chatlist_count_players(void)
{
    int n;

    n = list_count(&DPTR(void *, TAB_PLAYERS->list));
    return n;
}

/* scroll arrow hover state from the scroll offset (first tab has no scrolling) */
/* 0x53b040 */
void chatlist_draw_scroll_arrows(void)
{
    ChatTab *tab = &cl_tabs[*g_chatlist_tab_ptr];
    int last;
    unsigned int hover_up, hover_down;

    if (*g_chatlist_tab_ptr == 0) {
        hover_down = 0;
        hover_up = 0;
    } else {
        last = list_count(&DPTR(void *, tab->list)) - 8;
        hover_down = (unsigned int)(tab->scroll < last);
        hover_up = (unsigned int)(0 < tab->scroll);
    }
    chatpnl_draw_scroll_arrows(0, hover_up, hover_down);
}

/* draws the column headers (mouse/sort highlighted), clamps the scroll offset and draws the rows
   through list_iterate (order 3, or 2 when sorted descending) */
/* 0x53b0c0 */
void chatlist_draw_headers(int xoff)
{
    int tabi = *g_chatlist_tab_ptr;
    ChatTab *tab = &cl_tabs[tabi];
    int i, order;
    unsigned int color;

    if (cl_hover_timer == 0)
        cl_hover_on = cl_hover_timer;
    g_chatlist_xoff = xoff;
    for (i = 0; i < tab->ncols; i++) {
        color = 0xff00a99e;
        if (mouse_point_in_ltrb(tab->col[i]) == 0) {
            if (tab->sort_col == i)
                color = 0xff00fada;
        } else {
            color = 0xffffffff;
        }
        fe_draw_text_aligned((unsigned char *)DPTR(char *, tab->hdr[i]), tab->col[i].l + (tab->col[i].w >> 1) + xoff,
                             tab->col[i].t, 0, 2, color);
        if (i != 0)
            chatpnl_draw_icon_at(xoff + tab->col[i].l, 0x79);
    }
    tab->sel_count = 0;
    if (tab->scroll < 0) {
        tab->scroll = 0;
    } else if (list_count(&DPTR(void *, tab->list)) < tab->scroll) {
        tab->scroll = list_count(&DPTR(void *, tab->list));
    }
    tab->rows_drawn = 0;
    if (tab->sort_dir == 0)
        order = 3;
    else
        order = 2;
    list_iterate(&DPTR(void *, tab->list), order, NULL, 0);
}

/* translucent gradient over row rectangle `row` */
/* 0x53b290 */
void chatlist_draw_row_highlight(int row)
{
    ChatRect r = cl_rows[row];
    unsigned int c_left, c_right;

    if ((g_render_flags & 1) == 0) {
        c_right = 0x20ffffff;
        c_left = 0x20ffffff;
    } else {
        c_right = 0xf7f7df;
        c_left = 0x3fffffff;
    }
    thrashed_fill_rect_hgradient(r.l + g_chatlist_xoff + 1, r.t + 1, g_chatlist_xoff + r.r - 1, r.b, c_left, c_right);
}

/* ping meter 32x10: up to 5 bars (green < 250 ms, yellow < 500, else red) */
/* 0x53b330 */
void chatlist_draw_ping_bars(int x, int y, int ping, unsigned int color)
{
    unsigned int bar;
    int y1;

    thrashed_fill_rect_hgradient(x, y, x + 0x1f, y + 9, color, color);
    if (ping != 0) {
        if (ping < 0xfa)
            bar = 0xff009200;
        else if (ping < 500)
            bar = 0xff929200;
        else
            bar = 0xff920000;
        y1 = y + 1;
        thrashed_fill_rect_hgradient(x + 1, y1, x + 6, y + 8, bar, bar);
        if (ping < 0x1f5) {
            thrashed_fill_rect_hgradient(x + 7, y1, x + 0xc, y + 8, bar, bar);
            if (ping < 0x178) {
                thrashed_fill_rect_hgradient(x + 0xd, y1, x + 0x12, y + 8, bar, bar);
                if (ping < 0xfb) {
                    thrashed_fill_rect_hgradient(x + 0x13, y1, x + 0x18, y + 8, bar, bar);
                    if (ping < 0x7e)
                        thrashed_fill_rect_hgradient(x + 0x19, y1, x + 0x1e, y + 8, bar, bar);
                }
            }
        }
    }
}

/* header under the mouse: same column flips the sort direction, else sorts by it */
/* 0x53b480 */
void chatlist_click_header(void)
{
    ChatTab *tab = &cl_tabs[*g_chatlist_tab_ptr];
    int i;

    for (i = 0; i < tab->ncols; i++) {
        if (mouse_point_in_ltrb(tab->col[i]) != 0)
            break;
    }
    if (i >= tab->ncols)
        return;
    if (tab->sort_col == i)
        tab->sort_dir = (unsigned int)(tab->sort_dir == 0);
    tab->sort_col = i;
    tab->scroll2 = 0;
    tab->scroll = 0;
}

/* toggles the selection flag of the user in visible row `row` (not our own id) in the lists */
/* 0x53b540 */
void chatlist_toggle_row_flag(int row)
{
    int id;
    int slot;

    id = cl_tabs[*g_chatlist_tab_ptr].row_id[row];
    if (g_d651c == 2) {
        if (id == g_pid)
            return;
    } else {
        slot = packet_find_slot_by_id(g_packet_session_info.local_slot);
        if ((short)slot == id)
            return;
    }
    if (g_d651c != 2) {
        list_update(&DPTR(void *, TAB_PLAYERS->list), &id, NULL, CBF(chatlist_toggle_flag_cb, 0x53be50));
        menucom_toggle_slot_flag(id);
        return;
    }
    list_update(&DPTR(void *, TAB_PLAYERS->list), &id, NULL, CBF(chatlist_toggle_flag_cb, 0x53be50));
    list_update(&DPTR(void *, TAB_BUDDIES->list), &id, NULL, CBF(chatlist_toggle_flag_cb, 0x53be50));
    list_update(&DPTR(void *, TAB_USERS->list), &id, NULL, CBF(chatlist_toggle_flag_cb, 0x53be50));
}

/* hover popup with the info of the hovered user (online time, points, rank...) */
/* 0x53b610 */
void chatlist_draw_user_info(void)
{
    char buf[512];
    int x, y, w, h;
    unsigned char *rec;
    unsigned char *ext = NULL;
    int days_created = 0, days_online = 0, hours = 0, mins = 0;
    int online = 1;
    unsigned int tab;
    time_t now;
    CC_F32 double d1, d2;
    unsigned char *p;

    rec = cl_hover_entry;
    x = cl_hover_x;
    y = cl_hover_y;
    if (cl_hover_on == 0)
        return;
    if (g_ticks < cl_hover_timer)
        return;
    if (cl_sel < 0)
        return;
    if (*g_chatlist_tab_ptr == 1) {
        if (*(short *)(rec + 0x2a) != 1)
            online = 0;
    } else {
        ext = rec + 0x28;
    }
    if (g_d651c == 2 && online != 0) {
        nfs4_time(&now);
        if (*g_chatlist_tab_ptr == 1) {
            d1 = (double)(unsigned int)now - (double)*(unsigned int *)(rec + 0x38);
            p = rec;
        } else {
            d1 = (double)(unsigned int)now - (double)*(unsigned int *)(ext + 0x38);
            p = ext;
        }
        d2 = (double)(unsigned int)now - (double)*(unsigned int *)(p + 0x3c);
        if ((double)DAT_005a98e0 <= d1) {
            days_created = (int)(d1 * DAT_005a98e4);
        } else {
            d1 = 0.01;
            days_created = 0;
        }
        if ((double)DAT_005a98e0 <= d2) {
            days_online = (int)(d2 * DAT_005a98e4);
            hours = (int)(d2 * DAT_005a98e8);
            mins = (int)((d2 - (double)hours * DAT_005a98ec) * DAT_005a98f0);
        } else {
            d2 = 0.01;
            days_online = 0;
        }
        if (days_created > 0xde8)
            days_created = 99;
        if (days_online > 0xde8)
            days_online = 99;
    } else {
        online = 0;
    }
    h = 0;
    w = 0;
    tab = *g_chatlist_tab_ptr;
    if (tab == 1) {
        if (online == 0) {
            h = 0x1e;
            w = 200;
            sprintf(buf, ((char *)&DAT_005a98bd), rec + 8);
        } else {
            h = 0x46;
            w = 200;
            sprintf(buf, ((char *)&DAT_005a985d), rec + 8, days_created);
            sprintf(buf + strlen(buf), ((char *)&DAT_005a9875));
            if (days_online < 1) {
                if (hours < 1)
                    sprintf(buf + strlen(buf), ((char *)&DAT_005a989e), mins);
                else
                    sprintf(buf + strlen(buf), ((char *)&DAT_005a988f), hours, mins / 6);
            } else {
                sprintf(buf + strlen(buf), ((char *)&DAT_005a9881), days_online, (hours * 10) / 0x18);
            }
            sprintf(buf + strlen(buf), ((char *)&DAT_005a98ac), (unsigned int)*(unsigned short *)(rec + 0x40));
        }
    } else if (tab == 0 || tab == 2) {
        h = 0x1e;
        w = 0x5a;
        sprintf(buf, ((char *)&DAT_005a97a0), (unsigned int)*(unsigned short *)(ext + 0x26));
        if (online != 0) {
            h = 0xa0;
            w = 0xdc;
            sprintf(buf + strlen(buf), ((char *)&DAT_005a97ab));
            if (days_online < 1) {
                if (hours < 1)
                    sprintf(buf + strlen(buf), ((char *)&DAT_005a97d4), mins);
                else
                    sprintf(buf + strlen(buf), ((char *)&DAT_005a97c5), hours, mins / 6);
            } else {
                sprintf(buf + strlen(buf), ((char *)&DAT_005a97b7), days_online, (hours * 10) / 0x18);
            }
            sprintf(buf + strlen(buf), ((char *)&DAT_005a97e2), days_created);
            sprintf(buf + strlen(buf), ((char *)&DAT_005a97f7), *(int *)(ext + 0x28));
            sprintf(buf + strlen(buf), ((char *)&DAT_005a9801), *(int *)(ext + 0x34));
            sprintf(buf + strlen(buf), ((char *)&DAT_005a9819), *(int *)(ext + 0x30));
            sprintf(buf + strlen(buf), ((char *)&DAT_005a982e), *(int *)(ext + 0x2c));
            sprintf(buf + strlen(buf), ((char *)&DAT_005a9845), (unsigned int)*(unsigned char *)(ext + 0x25));
        }
    } else {
        sprintf(buf, ((char *)&DAT_005a98d2), cl_sel);
    }
    if (x + w > 0x276)
        x = 0x276 - w;
    if (y + h > 0x1cc)
        y = 0x1cc - h;
    if (h > 0) {
        if (w < 1)
            return;
        thrashed_draw_beveled_rect(x, y, w, h, 0xa0000040, 0xa0000040, 0xd0222222, 0xd0222222);
        fe_draw_text_aligned((unsigned char *)buf, x + 10, y + 1, 0, 0, 0xff00fada);
    }
}

/* mouse over a row: restarts the popup timer (0x80 ticks) when the hovered user changes */
/* 0x53bc60 */
void chatlist_update_hover(void)
{
    ChatTab *tab = &cl_tabs[*g_chatlist_tab_ptr];
    int row_id = tab->row_id[cl_sel];
    int c = 0;

    if (*g_chatlist_tab_ptr == 0)
        c = 1;
    else
        c = 0;
    if (cl_mouse_x < tab->col[c].l || tab->col[c].r < cl_mouse_x) {
        cl_hover_timer = 0;
    } else {
        if (row_id != cl_hover_id || cl_hover_timer == 0)
            cl_hover_timer = g_ticks + 0x80;
        cl_hover_x = cl_mouse_x;
        cl_hover_y = cl_mouse_y + 0x14;
        cl_hover_on = 1;
        cl_hover_id = row_id;
    }
}

/* row index under the mouse, or -1 */
/* 0x53bd70 */
int chatlist_hit_test_row(void)
{
    int n, i;

    n = list_count(&DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list));
    for (i = 0; i < n; i++) {
        if (mouse_point_in_ltrb(cl_rows[i]) != 0)
            return i;
    }
    return -1;
}

/* does nothing (the original spills its three register arguments and returns) */
/* 0x53bdf0 */
void chatlist_stub_noop(int a, int b, unsigned int c)
{
    (void)a; (void)b; (void)c;
}

/* list match callback: *key == entry's id (+4) */
/* 0x53be20 */
int chatlist_match_user_id(int *key, char *entry)
{
    if (*key == *(int *)(entry + 4))
        return 1;
    return 0;
}

/* list_update callback: flips the selection flag */
/* 0x53be50 */
void chatlist_toggle_flag_cb(int unused, unsigned int *flag)
{
    (void)unused;
    *flag = (unsigned int)(*flag == 0);
}

/* sort callback of the players list (column = sort_col of tab 0) */
/* 0x53bea0 */
int chatlist_compare_players(char *a, char *b)
{
    int r;

    switch (TAB_PLAYERS->sort_col) {
    case 0:
        r = chatlist_compare_ints((unsigned int)((*(unsigned char *)(a + 0x4b) & 3) >> 1),
                                  (unsigned int)((*(unsigned char *)(b + 0x4b) & 3) >> 1));
        return r;
    case 1:
        r = chatlist_compare_strings((char *)(a + 8), (char *)(b + 8));
        return r;
    case 2:
        r = chatlist_compare_ints((unsigned int)*(unsigned short *)(a + 0x4e),
                                  (unsigned int)*(unsigned short *)(b + 0x4e));
        return r;
    case 3:
        r = chatlist_compare_strings((char *)(a + 0x28), (char *)(b + 0x28));
        return r;
    case 4:
        r = chatlist_compare_bytes4((unsigned char *)(a + 0x47), (unsigned char *)(b + 0x47));
        return r;
    case 5:
        r = chatlist_compare_ints((unsigned int)((*(unsigned char *)(a + 0x4b) & 7) >> 2),
                                  (unsigned int)((*(unsigned char *)(b + 0x4b) & 7) >> 2));
        return r;
    default:
        return 0;
    }
}

/* draw callback of the players list: one row (name, marker, ping, colour swatch, car, location) */
/* 0x53bfa0 */
int chatlist_draw_player_row(int *entry, int row)
{
    unsigned char *e = (unsigned char *)entry;
    ChatTab *t0 = TAB_PLAYERS;
    int y, y1, x, w, h, n;
    unsigned int text, namecol, c, oc;
    char *s;

    if (row < 8) {
        y = cl_rows[row].t;
        if (*entry == 0 || (g_render_flags & 1) == 0) {
            if (cl_sel == row || *entry != 0)
                text = 0xffffffff;
            else
                text = 0xff28b4d7;
        } else {
            chatlist_draw_row_highlight(row);
            text = 0xff908080;
        }
        if ((e[0x4b] & 0x10) == 0)
            namecol = 0xff73c8ff;
        else
            namecol = 0xff00ee00;
        fe_draw_text_truncated((char *)(entry + 2), g_chatlist_xoff + t0->col[1].l + 4, y - 1, 0, 3, namecol,
                               t0->col[1].w - 4);
        chatpnl_draw_marker((unsigned int)((e[0x4b] & 3) >> 1), (t0->col[0].w >> 1) + g_chatlist_xoff + t0->col[0].l - 2,
                            y + 2);
        if (text == 0xff28b4d7)
            c = 0xff00000c;
        else
            c = 0xffc8c8c8;
        chatlist_draw_ping_bars(g_chatlist_xoff + t0->col[2].l + 4, y + 3, (unsigned int)*(unsigned short *)(e + 0x4e), c);
        if ((e[0x4b] & 8) == 0) {
            c = (unsigned int)e[0x47] << 16 | 0xff000000 | (unsigned int)e[0x48] << 8 | (unsigned int)e[0x49];
            w = (t0->col[4].r - t0->col[4].l) - 10;
            h = (t0->col[4].b - t0->col[4].t) - 8;
            x = g_chatlist_xoff + t0->col[4].l + 5;
            y1 = y + 4;
            thrashed_fill_rect_hgradient(x, y1, x + w, y1 + h, c, c);
            if (text == 0xff28b4d7)
                oc = 0xff00000c;
            else
                oc = 0xffc8c8c8;
            thrashed_draw_rect_outline(x, y1, w, h, oc);
        } else {
            chatpnl_draw_image_centered_x((t0->col[4].w >> 1) + g_chatlist_xoff + t0->col[4].l, y);
        }
        x = g_chatlist_xoff + t0->col[5].l;
        w = t0->col[5].w - 4;
        s = text_get(((e[0x4b] & 4) == 0) + 0x315);
        fe_draw_text_truncated(s, x + 4, y - 1, 0, 3, text, w);
        fe_draw_text_truncated((char *)(entry + 10), g_chatlist_xoff + t0->col[3].l + 4, y - 1, 0, 3, text,
                               t0->col[3].w - 4);
        if (*entry != 0) {
            if ((g_render_flags & 1) == 0)
                chatlist_draw_row_highlight(row);
            t0->sel_count = t0->sel_count + 1;
        }
        t0->row_id[row] = entry[1];
        if (cl_sel == row)
            cl_hover_entry = e;
        n = list_count(&DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list));
        if (n - 1 == row || t0->rows_drawn > 7)
            chatlist_draw_user_info();
    }
    return 1;
}

/* iterate callback: collects the ids of selected entries (flag at +0) into cl_sel_ids */
/* 0x53c2f0 */
int chatlist_collect_ids_cb(int *entry, int index)
{
    if (index > 0x103)
        return 0;
    if (*entry != 0) {
        (&cl_sel_ids)[g_chatlist_selected_count] = entry[1];
        g_chatlist_selected_count = g_chatlist_selected_count + 1;
    }
    return 1;
}

/* clears the buddy list and asks the server for it (command 0x1c, answered by chatlist_on_buddy_enum) */
/* 0x53c340 */
void chatlist_reload_buddies(void)
{
    list_clear(&DPTR(void *, TAB_BUDDIES->list));
    npsq_post_command(0x1c, NULL, chatlist_on_buddy_enum);
}

/* iterate callback: adds the selected user to the server buddy list (command 0x1d) and to the local
   buddy list (record 0x78 bytes, flag +0, id +4, name +8, online flag +0x2a) */
/* 0x53c370 */
int chatlist_add_buddy_cb(int *entry)
{
    unsigned char rec[0x78];

    if (*entry != 0) {
        if (list_find(&DPTR(void *, TAB_BUDDIES->list), entry + 1, NULL, NULL) == 0) {
            cl_net_buf[0] = entry[1];
            npsq_post_command(0x1d, cl_net_buf, 0);
            memclear(rec, 0x78);
            *(int *)(rec + 4) = entry[1];
            *(int *)rec = 1;
            *(short *)(rec + 0x2a) = 1;
            strcpy((char *)(rec + 8), (char *)(entry + 2));
            list_push(&DPTR(void *, TAB_BUDDIES->list), rec);
        }
    }
    return 1;
}

/* iterate callback: removes the selected buddy on the server (command 0x1e) */
/* 0x53c440 */
int chatlist_remove_buddy_cb(int *entry)
{
    if (*entry != 0) {
        cl_net_buf[0] = entry[1];
        npsq_post_command(0x1e, cl_net_buf, chatlist_on_buddy_removed);
    }
    return 1;
}

/* server callback of command 0x1c: pushes the received 0x34-byte buddy info as a list record */
/* 0x53c490 */
void chatlist_on_buddy_enum(int status, void *rec)
{
    unsigned char buf[0x78];

    if (status == 0 && rec != NULL) {
        memclear(buf, 0x78);
        bcopy(rec, buf + 4, 0x34);
        *(int *)buf = 0;
        *(short *)(buf + 0x2a) = 0;
        list_push(&DPTR(void *, TAB_BUDDIES->list), buf);
    }
}

/* list_update callback: dst+0x40 = sum of the three point fields of src, copies the two times */
/* 0x53c500 */
void chatlist_copy_user_info_cb(char *src, char *dst)
{
    *(short *)(dst + 0x40) = *(short *)(src + 0x90) + *(short *)(src + 0x98) + *(short *)(src + 0x94);
    *(int *)(dst + 0x38) = *(int *)(src + 0x9c);
    *(int *)(dst + 0x3c) = *(int *)(src + 0xa0);
}

/* list_update callback: online flag (+0x2a) = *src */
/* 0x53c560 */
void chatlist_set_status_cb(unsigned short *src, char *dst)
{
    *(unsigned short *)(dst + 0x2a) = *src;
}

/* server callback of command 0x1f: marks the buddy online and copies its info, or offline (-0xb) */
/* 0x53c590 */
void chatlist_on_user_info(int status, unsigned int *rec)
{
    void *copy_cb;
    unsigned int *data;
    unsigned int flag;

    if (status == 0) {
        flag = 1;
        list_update(&DPTR(void *, TAB_BUDDIES->list), rec, &flag, CBF(chatlist_set_status_cb, 0x53c560));
        copy_cb = CBF(chatlist_copy_user_info_cb, 0x53c500);
        data = rec;
    } else {
        if (status != -0xb)
            return;
        flag = 0;
        copy_cb = CBF(chatlist_set_status_cb, 0x53c560);
        data = &flag;
    }
    list_update(&DPTR(void *, TAB_BUDDIES->list), rec, data, copy_cb);
}

/* server callback of command 0x1e: removes the buddy locally */
/* 0x53c600 */
void chatlist_on_buddy_removed(int status, void *key)
{
    if (status == 0)
        list_remove(&DPTR(void *, TAB_BUDDIES->list), key);
}

/* sort callback of the buddy list (sort_col of tab 1: 0 name, 1 field +0x28 >> 16) */
/* 0x53c630 */
int chatlist_compare_buddies(char *a, char *b)
{
    int r;

    if (TAB_BUDDIES->sort_col == 0) {
        r = chatlist_compare_strings((char *)(a + 8), (char *)(b + 8));
        return r;
    }
    if (TAB_BUDDIES->sort_col != 1)
        return 0;
    r = chatlist_compare_ints(*(int *)(a + 0x28) >> 0x10, *(int *)(b + 0x28) >> 0x10);
    return r;
}

/* draw callback of the buddy list: only the rows of the visible window are drawn */
/* 0x53c6a0 */
int chatlist_draw_buddy_row(int *entry, int row)
{
    ChatTab *t1 = TAB_BUDDIES;
    int y, start, n;
    unsigned int text;

    if (*entry != 0)
        t1->sel_count = t1->sel_count + 1;
    start = t1->scroll;
    if (t1->rows_drawn == 0) {
        if (t1->scroll2 == 0) {
            if (t1->scroll != row)
                return 1;
        } else {
            start = row;
            if (t1->scroll2 != entry[1])
                return 1;
        }
    } else if (7 < t1->rows_drawn) {
        return 1;
    }
    t1->scroll = start;
    y = cl_rows[t1->rows_drawn].t;
    if (*entry == 0 || (g_render_flags & 1) == 0) {
        if (cl_sel == row || *entry != 0)
            text = 0xffffffff;
        else
            text = 0xff28b4d7;
    } else {
        chatlist_draw_row_highlight(t1->rows_drawn);
        text = 0xff908080;
    }
    if (text == 0xff28b4d7)
        text = 0xff73c8ff;
    fe_draw_text_truncated((char *)(entry + 2), g_chatlist_xoff + t1->col[0].l + 4, y - 1, 0, 3, text,
                           t1->col[0].w - 4);
    y = y + 2;
    chatpnl_draw_marker(entry[10] >> 0x10, (t1->col[1].w >> 1) + g_chatlist_xoff + t1->col[1].l, y);
    if (*entry != 0 && (g_render_flags & 1) == 0)
        chatlist_draw_row_highlight(t1->rows_drawn);
    t1->row_id[t1->rows_drawn] = entry[1];
    t1->rows_drawn = t1->rows_drawn + 1;
    if (cl_sel == row)
        cl_hover_entry = (unsigned char *)entry;
    n = list_count(&DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list));
    if (n - 1 == row || 7 < t1->rows_drawn)
        chatlist_draw_user_info();
    return 1;
}

/* iterate callback: asks the server for the info of a buddy (command 0x1f) while connected */
/* 0x53c8a0 */
int chatlist_query_user_info_cb(char *entry)
{
    cl_net_buf[0] = *(unsigned int *)(entry + 4);
    if (npsq_get_state(2) != 0)
        npsq_post_command(0x1f, cl_net_buf, chatlist_on_user_info);
    return 1;
}

/* empties the users and players lists */
/* 0x53c8f0 */
void chatlist_clear_user_lists(void)
{
    list_clear(&DPTR(void *, TAB_USERS->list));
    list_clear(&DPTR(void *, TAB_PLAYERS->list));
}

/* adds a user record to the users list, and to the players list if bit 0 of +0x4b is set */
/* 0x53c910 */
void chatlist_add_user(unsigned int *rec)
{
    if (rec != NULL) {
        *rec = 0;
        list_push(&DPTR(void *, TAB_USERS->list), rec);
        if ((*(unsigned char *)((char *)rec + 0x4b) & 1) != 0)
            list_push(&DPTR(void *, TAB_PLAYERS->list), rec);
    }
}

/* updates a user in the users list; adds/removes/updates it in the players list by bit 0 of +0x4b */
/* 0x53c960 */
void chatlist_update_user(char *rec)
{
    unsigned char copy[0x78];
    char *info;

    if (rec != NULL) {
        info = rec + 0x24;
        list_update(&DPTR(void *, TAB_USERS->list), (void *)rec, (void *)rec, CBF(chatlist_copy_user_record, 0x53ca50));
        if ((*(unsigned char *)(info + 0x23) & 1) == 0) {
            list_remove(&DPTR(void *, TAB_PLAYERS->list), (void *)rec);
        } else {
            if (list_find(&DPTR(void *, TAB_PLAYERS->list), rec, NULL, NULL) == 0) {
                if (list_find(&DPTR(void *, TAB_USERS->list), rec, copy, NULL) != 0)
                    list_push(&DPTR(void *, TAB_PLAYERS->list), copy);
            } else {
                list_update(&DPTR(void *, TAB_PLAYERS->list), (void *)rec, (void *)rec, CBF(chatlist_copy_user_record, 0x53ca50));
            }
        }
    }
}

/* removes a user from the users and players lists */
/* 0x53ca20 */
void chatlist_remove_user(void *rec)
{
    list_remove(&DPTR(void *, TAB_USERS->list), rec);
    list_remove(&DPTR(void *, TAB_PLAYERS->list), rec);
}

/* list_update callback: copies 0x68 bytes of src into dst+4 */
/* 0x53ca50 */
void chatlist_copy_user_record(unsigned int *src, unsigned int *dst)
{
    memcpy((char *)dst + 4, src, 0x68);
}

/* sort callback of the users list (sort_col of tab 2) */
/* 0x53cab0 */
int chatlist_compare_users(char *a, char *b)
{
    int r;

    switch (TAB_USERS->sort_col) {
    case 0:
        r = chatlist_compare_strings((char *)(a + 8), (char *)(b + 8));
        return r;
    case 1:
        r = chatlist_compare_ints((unsigned int)*(unsigned short *)(a + 0x4e),
                                  (unsigned int)*(unsigned short *)(b + 0x4e));
        return r;
    case 2:
        r = chatlist_compare_ints((unsigned int)*(unsigned char *)(a + 0x4c),
                                  (unsigned int)*(unsigned char *)(b + 0x4c));
        return r;
    case 3:
        r = chatlist_compare_ints(*(int *)(a + 0x50), *(int *)(b + 0x50));
        return r;
    case 4:
        break;
    case 5:
        r = chatlist_compare_ints(*(int *)(a + 0x58) + *(int *)(a + 0x5c) + *(int *)(a + 0x54),
                                  *(int *)(b + 0x58) + *(int *)(b + 0x5c) + *(int *)(b + 0x54));
        return r;
    default:
        return 0;
    }
    if ((*(unsigned int *)&g_trackmode) != 0) {
        if ((*(unsigned int *)&g_trackmode) < 2) {
            r = chatlist_compare_ints(*(int *)(a + 0x54), *(int *)(b + 0x54));
            return r;
        }
        if ((*(unsigned int *)&g_trackmode) == 2) {
            r = chatlist_compare_ints(*(int *)(a + 0x58), *(int *)(b + 0x58));
            return r;
        }
    }
    r = chatlist_compare_ints(*(int *)(a + 0x5c), *(int *)(b + 0x5c));
    return r;
}

/* draw callback of the users list (name, ping, level, score columns) */
/* 0x53cc00 */
int chatlist_draw_user_row(int *entry, int row)
{
    ChatTab *t2 = TAB_USERS;
    unsigned char *e = (unsigned char *)entry;
    unsigned char buf[40];
    int y, start, x, n;
    unsigned int text, c;

    if (*entry != 0)
        t2->sel_count = t2->sel_count + 1;
    start = t2->scroll;
    if (t2->rows_drawn == 0) {
        if (t2->scroll2 == 0) {
            if (t2->scroll != row)
                return 1;
        } else {
            start = row;
            if (t2->scroll2 != entry[1])
                return 1;
        }
    } else if (7 < t2->rows_drawn) {
        return 1;
    }
    t2->scroll = start;
    y = cl_rows[t2->rows_drawn].t;
    if (*entry == 0 || (g_render_flags & 1) == 0) {
        if (cl_sel == t2->rows_drawn || *entry != 0)
            text = 0xffffffff;
        else
            text = 0xff28b4d7;
    } else {
        chatlist_draw_row_highlight(t2->rows_drawn);
        text = 0xff908080;
    }
    c = text;
    if (text == 0xff28b4d7)
        c = 0xff73c8ff;
    fe_draw_text_truncated((char *)(entry + 2), g_chatlist_xoff + t2->col[0].l + 4, y - 1, 0, 3, c,
                           t2->col[0].w - 4);
    if (text == 0xff28b4d7)
        c = 0xff00000c;
    else
        c = 0xffc8c8c8;
    chatlist_draw_ping_bars(g_chatlist_xoff + t2->col[1].l + 4, y + 3, (unsigned int)*(unsigned short *)(e + 0x4e), c);
    x = g_chatlist_xoff + t2->col[2].l;
    sprintf((char *)buf, ((char *)&DAT_005a98f8), (unsigned int)e[0x4c]);
    fe_draw_text_aligned(buf, x + 4, y - 1, 0, 3, text);
    x = g_chatlist_xoff + t2->col[3].l;
    sprintf((char *)buf, ((char *)&DAT_005a98fb), entry[0x14]);
    fe_draw_text_aligned(buf, x + 4, y - 1, 0, 3, text);
    x = g_chatlist_xoff + t2->col[5].l;
    sprintf((char *)buf, ((char *)&DAT_005a98fe), entry[0x17] + entry[0x15] + entry[0x16]);
    fe_draw_text_aligned(buf, x + 4, y - 1, 0, 3, text);
    x = g_chatlist_xoff + t2->col[4].l;
    if ((*(unsigned int *)&g_trackmode) != 0 && (*(unsigned int *)&g_trackmode) < 2) {
        sprintf((char *)buf, ((char *)&DAT_005a9904), entry[0x15]);
    } else if ((*(unsigned int *)&g_trackmode) != 0 && (*(unsigned int *)&g_trackmode) == 2) {
        sprintf((char *)buf, ((char *)&DAT_005a9901), entry[0x16]);
    } else {
        sprintf((char *)buf, ((char *)&DAT_005a9907), entry[0x17]);
    }
    fe_draw_text_aligned(buf, x + 4, y - 1, 0, 3, text);
    t2->row_id[t2->rows_drawn] = entry[1];
    if (*entry != 0 && (g_render_flags & 1) == 0)
        chatlist_draw_row_highlight(t2->rows_drawn);
    t2->rows_drawn = t2->rows_drawn + 1;
    if (cl_sel == row)
        cl_hover_entry = e;
    n = list_count(&DPTR(void *, cl_tabs[*g_chatlist_tab_ptr].list));
    if (n - 1 == row || 7 < t2->rows_drawn)
        chatlist_draw_user_info();
    return 1;
}

/* strcmp with the sign reversed: -1 if a > b, 1 if a < b */
/* 0x53cf80 */
int chatlist_compare_strings(char *a, char *b)
{
    int r;

    r = strcmp(a, b);
    if (r == 0)
        return 0;
    if (0 < r)
        return -1;
    return 1;
}

/* 0 if equal, -1 if a > b, else 1 */
/* 0x53cfc0 */
int chatlist_compare_ints(int a, int b)
{
    if (a == b)
        return a ^ b;
    if (b < a)
        return -1;
    return 1;
}

/* lexicographic compare of 4 bytes: -1 if a > b, 1 if a < b */
/* 0x53d000 */
int chatlist_compare_bytes4(unsigned char *a, unsigned char *b)
{
    int i = 0;

    while (1) {
        if (3 < i)
            return 0;
        if (b[i] < a[i])
            break;
        if (a[i] < b[i])
            return 1;
        i = i + 1;
    }
    return -1;
}

/* 1 if the 0x40-byte local info record `rec` differs from the current local player state */
/* 0x53d060 */
int chatlist_local_info_differs(char *rec)
{
    unsigned int st;
    char *car_name;
    int diff;
    unsigned char *r = (unsigned char *)rec;

    st = netscore_poll_and_compare_stats(rec);
    if (st == 0) {
        car_name = cardb_get_string(g_cur_caridx, 2);
        if (strstr(car_name, rec) == NULL)
            return 1;
        game_apply_player_colors();
        cardb_get_by_index(g_cur_caridx);
        diff = (int)*(unsigned short *)(r + 0x26) - (int)(*(unsigned short *)&cl_my_ping);
        if (diff < 1)
            diff = -diff;
        if ((r[0x23] & 1) != (unsigned char)g_2edc ||
            ((r[0x23] >> 1) & 1) != (unsigned char)(*(int *)&g_ready) ||
            ((r[0x23] >> 2) & 1) != (*(unsigned char *)&cl_my_flag48) || diff > 100 ||
            (*(unsigned short *)(r + 0x26) == 0 && (*(unsigned short *)&cl_my_ping) != 0) ||
            cl_my_col0 != r[0x1f] || cl_my_col1 != r[0x20] || cl_my_col2 != r[0x21] ||
            cl_my_col3 != r[0x22])
            return 1;
        return 0;
    }
    return 1;
}

/* fills the 0x40-byte local info record `rec` from the local player state and posts it
   (command 0x14) */
/* 0x53d190 */
void chatlist_publish_local_info(char *rec)
{
    unsigned char *r = (unsigned char *)rec;
    char *src;
    CarRecord *car;
    unsigned char bits;

    src = cardb_get_string(g_cur_caridx, 2);
    strncpy(rec, src, 0x1e);
    r[0x1e] = 0;
    game_apply_player_colors();
    car = cardb_get_by_index(g_cur_caridx);
    bits = (unsigned char)((*(unsigned short *)&g_is_host) & 1) << 4;
    bits |= (unsigned char)g_2edc & 1;
    bits |= ((unsigned char)(*(int *)&g_ready) & 1) << 1;
    bits |= ((*(unsigned char *)&cl_my_flag48) & 1) << 2;
    bits |= ((*(unsigned char *)((char *)car + 0x378) & 0x10) != 0) << 3;
    r[0x23] = (r[0x23] & ~0x1f) | bits;
    *(unsigned short *)(r + 0x26) = (*(unsigned short *)&cl_my_ping);
    r[0x1f] = cl_my_col0;
    r[0x20] = cl_my_col1;
    r[0x21] = cl_my_col2;
    r[0x22] = cl_my_col3;
    *(int *)(r + 0x38) = cl_my_stat0;
    *(int *)(r + 0x3c) = cl_my_stat1;
    netscore_store_stats_to_record(rec);
    bcopy(r, cl_net_buf, 0x40);
    npsq_post_command(0x14, cl_net_buf, 0);
}

/* room user list callback (cdecl; first argument unused): op 0 add, 1 remove, 2 update */
/* 0x53d300 */
void __cdecl chatlist_on_user_event(int ctx, int *rec, unsigned int op)
{
    (void)ctx;
    unsigned char buf[0x78];
    char *info;

    if (rec[0x19] != 0)
        chatlist_clear_user_lists();
    if (op == 0) {
        memclear(buf, 0x78);
        bcopy(rec, buf + 4, 0x68);
        if (*rec == g_pid)
            chatlist_publish_local_info((char *)(buf + 0x28));
        chatlist_add_user((unsigned int *)buf);
    } else if (op < 2) {
        if (g_pid == *rec)
            npsq_post_command(0xf, NULL, 0);
        chatlist_remove_user(rec);
    } else if (op == 2) {
        if (g_pid == *rec) {
            info = (char *)(rec + 9);
            if (chatlist_local_info_differs(info) != 0)
                chatlist_publish_local_info(info);
        }
        chatlist_update_user((char *)rec);
    }
}

/* room flags callback (cdecl; first argument unused): for our own id updates host/ready state from
   flags 0x100/0x200 and republishes the local info */
/* 0x53d3e0 */
void __cdecl chatlist_on_room_flags(int ctx, unsigned int user_id, unsigned int flags)
{
    (void)ctx;
    unsigned char out[0x78];
    unsigned int host;

    if (g_pid == (int)user_id) {
        if ((flags & 0x100) == 0)
            host = g_pid ^ user_id;
        else
            host = 1;
        (*(int *)&g_ready) = (unsigned int)((flags & 0x200) != 0);
        if (npsq_get_state(5) == 0 || (*(unsigned short *)&g_is_host) != 0 || host == 0) {
            if (host == 0) {
                (*(unsigned short *)&g_is_host) = 0;
                g_2edc = (*(int *)&g_ready);
                g_d4d3c = (*(int *)&g_ready);
            } else {
                (*(unsigned short *)&g_is_host) = 1;
                g_d4d3c = 0;
                g_2edc = 1;
            }
        } else {
            (*(unsigned short *)&g_net_abort) = 1;
        }
        if (list_find(&DPTR(void *, TAB_USERS->list), &user_id, out, NULL) != 0)
            chatlist_publish_local_info((char *)(out + 0x28));
    }
}
