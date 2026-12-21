/* seg145: RaceNet lobby screen (room list of the online lobby: connect, list callbacks, create/password input). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>

/* lobby globals */
#define G_TXT_A(n)    (*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_008526d0) + (n) * 4))     /* text pointer arrays for ui_show_input */
#define G_TXT_B(n)    (*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_008526dc) + (n) * 4))

/* unnamed strings of .data */

#define EFLAGS(e)     (*((unsigned char *)(e) + 8))
#define ECB(e, off)   (*(void **)PSLOT(MenuEntry, e, off))     /* pointer field of the entry (spec R09b) */

/* screen init: resets nps state, hooks the entry callbacks and allocates the list buffer */
/* 0x515450 */
int lobby_screen_init(MenuScreen *rec)
{
    MenuEntry *e;
    char *txt;

    if (npsq_get_state(5) != 0)
        npsq_post_command(0x17, NULL, 0);
    if (npsq_get_state(4) != 0)
        npsq_post_command(0xf, NULL, 0);
    npsq_post_command(0x12, NULL, 0);
    npsq_post_command(0xb, NULL, 0);
    e = ui_find_entry_by_name(rec, "escape");
    if (e != NULL)
        ECB(e, 0x84) = (void *)lobby_on_escape;
    e = ui_find_entry_by_name(rec, "create");
    if (e != NULL)
        ECB(e, 0x84) = (void *)lobby_on_create_pressed;
    e = ui_find_entry_by_name(rec, (&g_s_ent_list));
    if (e != NULL)
        ECB(e, 0x84) = (void *)lobby_on_list_select;
    txt = text_get(0x5c);
    sprintf((&g_shifttxt), "%s %s", (&g_lobbyname), txt);
    e = ui_find_entry_by_name(rec, "shiftme");
    if (e != NULL)
        ECB(e, 0x58) = (&g_shifttxt);
    e = ui_find_entry_by_name(rec, "lobbylist");
    if (e != NULL) {
        ECB(e, 0xac) = (void *)(&g_list);
        ECB(e, 0xa4) = (void *)lobby_draw_list_cell;
        ECB(e, 0xa8) = (void *)lobby_on_list_select;
    }
    DAT_00852754 = mem_alloc((&g_s_lobbytag), 0x6400, 0x10);
    list_mark_dirty((&g_list));
    chatpnl_toggle_visible();
    chatlist_set_tab(2);
    return 0;
}

/* per frame: leaves the screen if the connection states are gone, else refreshes the "list empty" flag */
/* 0x5155e0 */
int lobby_screen_update(MenuScreen *rec)
{
    MenuEntry *e;

    if (npsq_get_state(2) != 0 && npsq_get_state(3) != 0) {
        if (list_take_dirty((&g_list)) == 0)
            return 0;
        e = ui_find_entry_by_name(rec, (&g_s_ent_btn));
        if (list_count((&g_list)) == 0)
            EFLAGS(e) |= 1;
        else
            EFLAGS(e) &= 0xfe;
        return 0;
    }
    return lobby_on_escape(0);
}

/* frees the list buffer */
/* 0x515660 */
int lobby_screen_free(void)
{
    if (DAT_00852754 != NULL) {
        mem_free(DAT_00852754);
        DAT_00852754 = NULL;
    }
    return 0;
}

/* escape: disconnects the room server if connected, destroys the list, leaves the screen (3) */
/* 0x515690 */
int lobby_on_escape(int a)
{
    (void)a;
    if (npsq_get_state(3) != 0)
        npsq_post_command(0xc, NULL, 0);
    list_destroy((&g_list));
    return 3;
}

/* connects to the selected lobby: picks the game mode from its name, waits for the nps queue, creates the room list */
/* 0x5156d0 */
int lobby_connect_selected(void)
{
    char msg[80];
    unsigned int desc[PSIZE(ListDesc) / 4];   /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */

    if (strcmp((&g_lobbyname), "Knockout") == 0)
        g_trackmode = 2;
    else if (strcmp((&g_lobbyname), "Tournament") == 0)
        g_trackmode = 1;
    else
        g_trackmode = 0;
    sprintf(msg, "Connecting to %s lobby.", (&g_lobbyname));
    npsq_show_wait_dialog(1, msg);
    while (npsq_is_queue_idle() == 0) {
        if (npsq_pump_ui_frame() != 0)
            goto fail;
    }
    if (npsq_get_state(3) != 0) {
        npsq_post_command(0xc, NULL, 0);
        while (npsq_get_state(3) != 0) {
            if (npsq_pump_ui_frame() != 0) {
                npsq_end_wait(1);
                return 0;
            }
        }
    }
    memset(desc, 0, PSIZE(ListDesc));
    desc[6] = 1;
    desc[5] = 0;
    desc[4] = 0x340;
    *(void **)PSLOT(ListDesc, desc, 0x0) = (void *)lobby_row_compare;   /* descriptor callbacks +0/+4/+8 (pointer slots, slots.tsv) */
    *(void **)PSLOT(ListDesc, desc, 0x4) = (void *)lobby_row_id_equals;
    *(void **)PSLOT(ListDesc, desc, 0x8) = (void *)lobby_list_copy_selected_row;
    list_create((&g_list), desc);
    strcpy((&g_payload), (&g_lobbyname));
    g_err = 0;
    npsq_post_command(10, (unsigned int *)(&g_payload), npsq_set_result);
    do {
        if (npsq_get_state(3) != 0) {
            npsq_end_wait(1);
            return 1;
        }
        if (g_err != 0)
            goto fail;
    } while (npsq_pump_ui_frame() == 0);
    npsq_post_command(0xc, NULL, 0);
fail:
    npsq_end_wait(1);
    return 0;
}

/* returns and clears the dirty flag of the lobby list */
/* 0x515880 */
int lobby_list_take_dirty(void)
{
    return list_take_dirty((&g_list));
}

/* 1 if a room with this name is in the list */
/* 0x515890 */
int lobby_list_find_by_name(char *name)
{
    return list_find((&g_list), name, name, (void *)lobby_name_equals) != 0;
}

/* list entry activated: copies the selected row to G_ROW, then joins the room or asks for the password */
/* 0x5158d0 */
int lobby_on_list_select(void)
{
    MenuScreen *rec;
    MenuEntry *e;
    int order;

    rec = menu_get_current_screen();
    e = ui_find_entry_by_name(rec, "lobbylist");
    if (e == NULL)
        return 0;
    if (ECB(e, 0xac) == NULL)
        return 0;
    g_selentry = (unsigned char *)e;
    memclear((&g_roomname), 0x340);
    if (*((unsigned char *)e + 0x9e) == 0)
        order = 3;
    else
        order = 2;
    list_iterate(*(void ***)PSLOT(MenuEntry, e, 0xac), order, NULL, g_selentry);
    g_selentry = NULL;
    if ((&g_roomname)[0] == 0)
        return 0;
    if (g_row_state != 1)
        return 0;
    if (g_row_pwflag == 1) {
        lobby_show_password_input((&g_s_pw_init), 0);
        return 0;
    }
    (&g_roompass)[0] = 0;
    return room_join_selected(NULL);
}

/* "create" pressed: asks for the room name (max 12 characters) */
/* 0x5159c0 */
int lobby_on_create_pressed(void)
{
    int maxlen = 0x1f;

    strcpy((&g_roomname), (&g_gamename));
    G_TXT_A(0) = text_get(0x1b);
    G_TXT_A(1) = text_get(0x32e);
    G_TXT_A(2) = text_get(0x2fd);
    ui_show_input(1, (char **)&DAT_008526d0, 2, (char **)&DAT_008526d4, 0, (unsigned char *)(&g_roomname),
                  maxlen < 12 ? maxlen : 12, 3, lobby_create_name_input_cb, -1);
    return 0;
}

/* password prompt (max 7 characters); mode 0 uses x=1, otherwise x=2 */
/* 0x515a70 */
void lobby_show_password_input(unsigned char *initial, int mode)
{
    int maxlen = 7;
    int x = (mode != 0) ? 2 : 1;

    G_TXT_B(0) = text_get(0x1c);
    G_TXT_B(1) = text_get(0x82);
    G_TXT_B(2) = text_get(0x32e);
    G_TXT_B(3) = text_get(0x2fd);
    ui_show_input(x, (char **)&DAT_008526dc, 2, (char **)&DAT_008526e4, 0, initial,
                  maxlen > 8 ? 8 : maxlen, 2, lobby_password_input_cb, -1);
}

/* input callback of the "create" prompt: looks the typed name up, selects the room and joins or asks for the password */
/* 0x515b20 */
int lobby_create_name_input_cb(int event, unsigned char *close_flag)
{
    unsigned int btn;
    char *key;
    int found;
    MenuScreen *rec;
    MenuEntry *e;
    int i;

    *close_flag = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn != 0 && btn == 1) {
            *close_flag = 1;
        } else {
            key = ui_get_input_buffer();
            if (strlen(key) == 0)
                return 0;
            memclear((&g_roomname), 0x340);
            strcpy((&g_roomname), key);
            found = list_find((&g_list), key, (&g_roomname), (void *)lobby_name_equals);
            if (found != 0) {
                rec = menu_get_current_screen();
                e = ui_find_entry_by_name(rec, (&g_s_ent_room));
                i = rec->first_entry;
                while (g_menu_entries[i].hdr.kind != 0) {
                    if (&g_menu_entries[i] == e) {
                        rec->selected = (short)(i - rec->first_entry);
                        break;
                    }
                    i++;
                }
            }
            if (found != 0 && g_row_pwflag != 1) {
                (&g_roompass)[0] = 0;
                return room_join_selected(close_flag);
            }
            lobby_show_password_input((&g_s_pw_init2), g_row_pwflag != 1);
            return 0;
        }
    } else if (event == 3) {
        *close_flag = 1;
    }
    return 0;
}

/* input callback of the password prompt: stores the password and joins (or creates) the room */
/* 0x515cc0 */
int lobby_password_input_cb(int event, unsigned char *close_flag)
{
    unsigned int btn;

    *close_flag = 0;
    if (event == 1) {
        btn = ui_get_selected_button();
        if (btn != 0 && btn == 1) {
            *close_flag = 1;
        } else {
            strcpy((&g_roompass), ui_get_input_buffer());
            if (g_row_pwflag == 1)
                return room_join_selected(close_flag);
            *close_flag = 1;
            return room_create_hosted();
        }
    } else if (event == 3) {
        *close_flag = 1;
    }
    return 0;
}

/* list iterate callback: copies the row at the selected position to G_ROW; 0 = stop */
/* 0x515d70 */
int lobby_list_copy_selected_row(unsigned int *row, int index)
{
    unsigned char *sel = g_selentry;

    if (*(short *)(sel + 0x98) == index - *(short *)(sel + 0x96)) {
        memcpy((&g_roomname), row, 0x340);
        return 0;
    }
    return 1;
}

/* list match callback: names equal */
/* 0x515de0 */
int lobby_name_equals(char *a, char *b)
{
    return strcmp(a, b) == 0;
}

/* list match callback: row id (+0x24) equals *key */
/* 0x515e10 */
int lobby_row_id_equals(int *key, char *row)
{
    return *key == *(int *)(row + 0x24);
}

/* list sort comparer: column 1 on short +0x32, 2 on byte +0x33c, 3 on short +0x30, else by name (1 if a<=b, -1 if a>b) */
/* 0x515e40 */
int lobby_row_compare(char *a, char *b, char *list)
{
    int r;

    if (list != NULL) {
        if (*(short *)(list + 0x9c) == 1) {
            if (*(short *)(a + 0x32) == *(short *)(b + 0x32))
                return 0;
            if (*(short *)(a + 0x32) <= *(short *)(b + 0x32))
                return 1;
            return -1;
        }
        if (*(short *)(list + 0x9c) == 2) {
            if ((unsigned char)a[0x33c] == (unsigned char)b[0x33c])
                return 0;
            if ((unsigned char)a[0x33c] <= (unsigned char)b[0x33c])
                return 1;
            return -1;
        }
        if (*(short *)(list + 0x9c) == 3) {
            if (*(short *)(a + 0x30) == *(short *)(b + 0x30))
                return 0;
            if (*(short *)(a + 0x30) <= *(short *)(b + 0x30))
                return 1;
            return -1;
        }
    }
    r = strcmp(a, b);
    if (r == 0)
        return 0;
    if (r <= 0)
        return 1;
    return -1;
}

/* npsq room-list message handler (cdecl, first argument unused): op 0 add, 1 remove, 2 update */
/* 0x515f80 */
void lobby_list_apply_update(int unused, int *msg, unsigned int op)
{
    (void)unused;
    if (*msg != 0)
        list_clear((&g_list));
    switch (op) {
    case 0:
        list_push((&g_list), (char *)msg + 4);
        return;
    case 1:
        list_remove((&g_list), (char *)msg + 0x28);
        return;
    case 2:
        list_update((&g_list), (char *)msg + 0x28, (char *)msg + 4, NULL);
        break;
    }
}

/* list cell drawing callback: colour by selection/row state, column 1 = number, 2/3 = text ids 0x2fb/0x2fc */
/* 0x515ff0 */
int lobby_draw_list_cell(char *row, int a, int sel_index, int col, int x, int y, char *rec)
{
    unsigned int max_w;
    unsigned int color;
    char buf[32];
    char *s;
    int id;

    (void)a;
    max_w = *(unsigned char *)(rec + col + 0x84);
    if (*(short *)(rec + 0x98) == sel_index)
        color = 0xffffffff;
    else if (*(short *)(row + 0x30) == 1)
        color = 0xff800000;
    else if (row[0x33c] == 4)
        color = 0xff908080;
    else
        color = 0xff34f9d5;
    s = row;
    if (col != 0) {
        if (col == 1) {
            sprintf(buf, (&g_s_numfmt), (int)*(short *)(row + 0x32));
            fe_draw_text_truncated(buf, ((int)max_w >> 1) + x, y, 0, 5, color, max_w);
            return 1;
        }
        if (col == 2) {
            id = (row[0x33c] == 4) ? 0x2fb : 0x2fc;
            s = text_get(id);
        } else {
            if (col != 3)
                return 1;
            id = (*(short *)(row + 0x30) == 1) ? 0x2fb : 0x2fc;
            s = text_get(id);
        }
    }
    fe_draw_text_truncated(s, ((int)max_w >> 1) + x, y, 0, 5, color, max_w);
    return 1;
}
