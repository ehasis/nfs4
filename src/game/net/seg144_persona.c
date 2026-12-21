/* seg144: RaceNet persona screen (persona list/create/delete/select) and lobby list screen callbacks. */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

/* address of a global / of an original function as a value passed to the game */
/* npsq_post_command (seg147) takes the callback as void * */
#define CBF(name, a)        ((void *)(uintptr_t)(name))   /* CB with the function name (the function itself) */

/* persona list (handle at 0x8526b0), lobby list (handle at 0x8526b8) */
#define PLIST        ((void **)&DAT_008526b0)
#define LLIST        ((void **)&DAT_008526b8)
/* DAT_00852640 / DAT_008526a0: first text pointer of the input / menu dialogs (pointer slots; unsigned long in
   datasyms.tsv, slots.tsv) */
#define P_INPUT_TXT0  (*(char **)&DAT_00852640)
#define P_DELETE_TXT0 (*(char **)&DAT_008526a0)

#define EFLAGS(e)    (*((unsigned char *)(e) + 8))             /* bit0 = disabled */
#define ECALLBACK(e) (*(void **)PSLOT(MenuEntry, e, 0x84))      /* click callback (pointer slot) */
#define FIND(screen, name) ((MenuEntry *)ui_find_entry_by_name((screen), (name)))
#define FIELD(e, off, type) (*(type *)((char *)(e) + (off)))
#define FPTR(e, off, type)  (*(type *)PSLOT(MenuEntry, e, off))   /* a pointer field of the entry (spec R09b) */

/* persona screen init: hooks the buttons and the list widget, resets state */
/* 0x513f70 */
int persona_screen_init(MenuScreen *screen)
{
    MenuEntry *e;

    g_conntype = 0;
    g_d651c = 2;
    packet_init();
    e = FIND(screen, "escape");
    if (e != NULL)
        ECALLBACK(e) = (void *)persona_on_escape;
    e = FIND(screen, "create");
    if (e != NULL)
        ECALLBACK(e) = (void *)persona_on_create_pressed;
    e = FIND(screen, "select");
    if (e != NULL)
        ECALLBACK(e) = (void *)persona_on_select_pressed;
    e = FIND(screen, "delete");
    if (e != NULL)
        ECALLBACK(e) = (void *)persona_on_delete_pressed;
    e = FIND(screen, "personalist");
    if (e != NULL) {
        FPTR(e, 0xac, void **) = PLIST;
        FPTR(e, 0xa4, void *) = (void *)persona_draw_list_cell;
        FPTR(e, 0xa8, void *) = (void *)persona_on_select_pressed;
    }
    list_mark_dirty(PLIST);
    return 0;
}

/* enables/disables select/delete/create depending on the number of personas (create off at 9) */
/* 0x514070 */
int persona_screen_update(MenuScreen *screen)
{
    int n;
    MenuEntry *e;

    if (list_take_dirty(PLIST) == 0)
        return 0;
    n = list_count(PLIST);
    if (n == 0) {
        e = FIND(screen, "select");
        if (e != NULL)
            EFLAGS(e) |= 1;
        e = FIND(screen, "delete");
        if (e != NULL)
            EFLAGS(e) |= 1;
    } else {
        e = FIND(screen, "select");
        if (e != NULL)
            EFLAGS(e) &= 0xfe;
        e = FIND(screen, "delete");
        if (e != NULL)
            EFLAGS(e) &= 0xfe;
    }
    e = FIND(screen, "create");
    if (e != NULL) {
        if (n < 9)
            EFLAGS(e) &= 0xfe;
        else
            EFLAGS(e) |= 1;
    }
    return 0;
}

/* frees the persona buffer */
/* 0x514150 */
int persona_screen_free(int unused)
{
    (void)unused;
    if (g_pbuf != NULL) {
        mem_free(g_pbuf);
        g_pbuf = NULL;
    }
    return 0;
}

/* creates the persona list (item size 0x54c) and requests the persona list from the server (npsq cmd 3) */
/* 0x514180 */
int persona_load_list(void)
{
    unsigned int desc[PSIZE(ListDesc) / 4];   /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */

    memset(desc, 0, sizeof(desc));
    desc[6] = 1;
    desc[4] = 0x54c;
    *(void **)PSLOT(ListDesc, desc, 0x0) = (void *)persona_row_compare;   /* descriptor callbacks +0/+4/+8 (pointer slots, slots.tsv) */
    *(void **)PSLOT(ListDesc, desc, 0x4) = (void *)persona_row_id_equals;
    *(void **)PSLOT(ListDesc, desc, 0x8) = (void *)persona_list_copy_selected;
    list_create(PLIST, desc);
    list_clear(PLIST);
    g_err = 0;
    npsq_post_command(3, NULL, CBF(persona_list_msg_cb, 0x514930));
    for (;;) {
        int st = g_err;

        if (st != 0) {
            if (st == -0x11)
                return 1;
            break;
        }
        if (npsq_pump_ui_frame() != 0)
            break;
    }
    npsq_post_command(2, NULL, 0);
    return 0;
}

/* escape: leaves the server, destroys the list */
/* 0x514230 */
int persona_on_escape(int unused)
{
    (void)unused;
    if (npsq_get_state(1) != 0)
        npsq_post_command(7, NULL, 0);
    list_destroy(PLIST);
    packet_shutdown();
    return 3;
}

/* "create" button: asks for a new persona name (default: the last game name) */
/* 0x514280 */
int persona_on_create_pressed(int unused)
{
    (void)unused;
    if (ui_is_active() == 0) {
        if (strlen((&g_pname)) == 0)
            strcpy((&g_pname), (&g_gamename));
        P_INPUT_TXT0 = &DAT_005beee0;
        DAT_00852644 = text_get(0x32e);
        DAT_00852648 = text_get(0x2fd);
        ui_show_input(1, &P_INPUT_TXT0, 2, &DAT_00852644, 0, (unsigned char *)(&g_pname), 10, 3, (void *)persona_create_input_cb, -1);
    }
    return 0;
}

/* "delete" button: copies the selected persona and asks for confirmation */
/* 0x514340 */
int persona_on_delete_pressed(int unused)
{
    char *e;

    (void)unused;
    if (ui_is_active() == 0) {
        e = (char *)ui_find_entry_by_name(menu_get_current_screen(), "personalist");   /* no NULL check */
        if (FPTR(e, 0xac, void **) != NULL) {
            g_psel = e;
            memclear((&g_prec), 0x50c);
            list_iterate(FPTR(e, 0xac, void **), FIELD(e, 0x9e, char) == 0 ? 3 : 2, NULL, 0);
            g_psel = NULL;
            if ((&g_pname)[0] != 0) {
                sprintf(&DAT_00852650, "%s \"%s\"?", text_get(0x70), (&g_pname));
                P_DELETE_TXT0 = &DAT_00852650;
                DAT_008526a4 = text_get(0x2fb);
                DAT_008526a8 = text_get(0x2fc);
                ui_show_menu(1, &P_DELETE_TXT0, 2, &DAT_008526a4, 0, 0, 0, (void *)persona_delete_menu_cb);
            }
        }
    }
    return 0;
}

/* "select" button / list activation: logs in with the selected persona, then enters the lobby list */
/* 0x514450 */
int persona_on_select_pressed(int unused)
{
    char *e;

    (void)unused;
    e = (char *)FIND(menu_get_current_screen(), "personalist");
    if (e == NULL)
        return 0;
    if (FPTR(e, 0xac, void **) == NULL)
        return 0;
    g_psel = e;
    memclear((&g_prec), 0x50c);
    list_iterate(FPTR(e, 0xac, void **), FIELD(e, 0x9e, char) == 0 ? 3 : 2, NULL, g_psel);
    g_psel = NULL;
    if ((&g_pname)[0] == 0)
        return 0;
    if (ui_is_active() != 0)
        return 0;
    npsq_show_wait_dialog(1, DAT_00852e34 != 0 ? "Connecting to main lobby."
                                                      : "Connecting to main lobby.\n(Note: Scores not loaded)");
    if (npsq_get_state(1) != 0)
        npsq_post_command(7, NULL, 0);
    for (;;) {
        if (npsq_get_state(1) == 0)
            break;
        if (npsq_pump_ui_frame() != 0) {
            npsq_end_wait(1);
            return 0;
        }
    }
    strcpy((&g_gamename), (&g_pname));
    (*(int *)&g_payload) = g_pid;
    strcpy((((char *)&g_payname)), (&g_pname));
    g_err = 0;
    npsq_post_command(5, (unsigned int *)((int *)&g_payload), CBF(npsq_set_result, 0x517a70));
    for (;;) {
        if (npsq_get_state(1) != 0) {
            if (lobby_load_list() == 0) {
                npsq_end_wait(1);
                npsq_show_error(g_err);
                return 0;
            }
            cl_my_stat1 = (int)nfs4_time(NULL);
            npsq_end_wait(1);
            return 5;
        }
        if (g_err != 0) {
            npsq_end_wait(1);
            npsq_show_error(g_err);
            return 0;
        }
        if (npsq_pump_ui_frame() != 0) {
            npsq_post_command(7, NULL, 0);
            npsq_end_wait(1);
            return 0;
        }
    }
}

/* creates the persona named G_PNAME (npsq cmd 4); *done = 1 when the input dialog can close */
/* 0x514660 */
int persona_create(unsigned char *done)
{
    npsq_show_wait_dialog(1, "Creating persona");
    if (npsq_get_state(1) != 0) {
        npsq_post_command(7, NULL, 0);
        for (;;) {
            if (npsq_get_state(1) == 0)
                break;
            if (npsq_pump_ui_frame() != 0) {
                npsq_end_wait(1);
                return 0;
            }
        }
    }
    strcpy((((char *)&g_payname)), (&g_pname));
    g_err = 0;
    npsq_post_command(4, (unsigned int *)((int *)&g_payload), CBF(persona_create_msg_cb, 0x5149f0));
    for (;;) {
        int st = g_err;

        if (st == -0x11) {
            if (done != NULL)
                *done = 1;
            npsq_end_wait(1);
            return 0;
        }
        if (st != 0) {
            npsq_end_wait(1);
            npsq_show_error(g_err);
            return 0;
        }
        if (npsq_pump_ui_frame() != 0) {
            npsq_post_command(7, NULL, 0);
            npsq_end_wait(1);
            return 0;
        }
    }
}

/* callback of the name input dialog */
/* 0x514760 */
int persona_create_input_cb(int event, unsigned char *done)
{
    *done = 0;
    if (event == 1) {
        if (ui_get_selected_button() == 1) {
            *done = 1;
        } else {
            char *name = ui_get_input_buffer();

            if (strlen(name) == 0)
                return 0;
            if (persona_validate_name(name) != 0) {
                strcpy((&g_pname), name);
                return persona_create(done);
            }
        }
    } else if (event == 3) {
        *done = 1;
    }
    return 0;
}

/* 1 if the name neither starts nor ends with a space; otherwise shows an error message and returns 0.
   (original bug: reads name[-1] for an empty name) */
/* 0x514810 */
int persona_validate_name(char *name)
{
    if (name[0] != ' ' && name[strlen(name) - 1] != ' ')
        return 1;
    ui_show_message(1, (char **)&DAT_005bef04, 0x180, 0, 0);
    return 0;
}

/* callback of the delete confirmation menu */
/* 0x514870 */
int persona_delete_menu_cb(unsigned int event, unsigned char *done)
{
    int ret = 0;

    if (event == 0)
        return ret;
    if (event == 1) {
        int btn = ui_get_selected_button();

        if (btn == 0) {
            list_remove(PLIST, &g_pid);
            (*(int *)&g_payload) = g_pid;
            npsq_post_command(6, (unsigned int *)((int *)&g_payload), 0);
            return ret;
        }
        if (btn == 1) {
            if (done != NULL)
                *done = 1;
        } else if (done != NULL) {
            *done = 0;
        }
        return 2;
    }
    if (event == 3) {
        if (done != NULL)
            *done = 1;
        return 2;
    }
    return ret;
}

/* npsq reply for the persona list: adds one record (name < 11 chars) and asks for its stats (cmd 0x18) */
/* 0x514930 */
void persona_list_msg_cb(int status, unsigned int *msg)
{
    unsigned char rec[0x54c];

    memset(rec, 0, sizeof(rec));
    if (status == 0) {
        if (msg == NULL) {
            status = -0x11;
        } else if (strlen((char *)msg + 4) < 11) {
            memcpy(rec, msg, 0x50c);
            *(int *)(rec + 0x50c) = 0;
            list_push(PLIST, rec);
            (*(int *)&g_payload) = msg[0xe];
            npsq_post_command(0x18, (unsigned int *)((int *)&g_payload), 0);
        }
    }
    g_err = status;
}

/* npsq reply after persona creation: adds the new record (flag 1) and asks for its stats (cmd 0x1b) */
/* 0x5149f0 */
void persona_create_msg_cb(int status, unsigned int *msg)
{
    unsigned char rec[0x54c];

    memset(rec, 0, sizeof(rec));
    if (status == 0) {
        if (msg != NULL && strlen((char *)msg + 4) < 11) {
            *(int *)(rec + 0x50c) = 1;
            memcpy(rec, msg, 0x50c);
            list_push(PLIST, rec);
            status = -0x11;
            (*(int *)&g_payload) = msg[0xe];
            npsq_post_command(0x1b, (unsigned int *)((int *)&g_payload), 0);
        } else {
            status = -1;
        }
    }
    g_err = status;
}

/* stores the stats block (0x40 bytes) of persona `id` in its list record */
/* 0x514ac0 */
void persona_update_entry_stats(int status, int id, unsigned int *stats)
{
    unsigned char rec[0x54c];

    if (list_find(PLIST, &id, rec, NULL) != 0) {
        if (status == 0) {
            memcpy(rec + 0x50c, stats, 0x40);
            *(int *)(rec + 0x50c) = 1;
        } else {
            *(int *)(rec + 0x50c) = 0;
        }
        list_update(PLIST, &id, rec, NULL);
    }
}

/* list sort callback: strcmp of the names, or the "time" order which in the original compares a record with
   itself (difftime(t, t)), so it always returns 0 */
/* 0x514b40 */
int persona_row_compare(char *a, char *b, char *list)
{
    int r;

    if (list != NULL && *(short *)(list + 0x9c) == 1) {
        union { double d; unsigned int w[2]; } u;
        time_t t = (time_t)*(int *)(a + 0x2c);    /* 32 bits in the row (spec R09b T02) */

        u.d = difftime(t, t);
        if ((u.w[1] & 0x7fffffff) == 0 && u.w[0] == 0)
            return 0;
        if (0.0 < u.d)
            return -1;
        return 1;
    }
    r = strcmp(a + 4, b + 4);
    if (r == 0)
        return 0;
    if (r > 0)
        return -1;
    return 1;
}

/* list key compare: persona id */
/* 0x514bf0 */
int persona_row_id_equals(int *key, char *row)
{
    if (*key == *(int *)(row + 0x38))
        return 1;
    return 0;
}

/* list_iterate callback: copies the row at the selected position to G_PREC */
/* 0x514c20 */
int persona_list_copy_selected(unsigned int *row, int index)
{
    char *w = g_psel;

    if (*(short *)(w + 0x98) == index - *(short *)(w + 0x96)) {
        memcpy((&g_prec), row, 0x54c);
        return 0;
    }
    return 1;
}

/* draws a cell of the persona list: name, "age" and "last used" (seconds since the stored times) */
/* 0x514c90 */
int persona_draw_list_cell(char *row, int a, int sel, int col, int x, int y, char *rec)
{
    int max_w = *(unsigned char *)(rec + col + 0x84);
    unsigned int color;
    char buf[32];
    time_t now;
    CC_F32 double d, v;

    if (a >= 9)
        return 0;
    if (*(short *)(rec + 0x98) == sel)
        color = 0xffffffff;
    else if (*(int *)(row + 0x50c) == 0)
        color = 0xff800000;
    else
        color = 0xff34f9d5;
    if (col == 0) {
        fe_draw_text_truncated(row + 4, (max_w >> 1) + x, y, 0, 5, color, max_w);
    } else if (col == 1) {
        nfs4_time(&now);
        d = difftime(now, (time_t)*(int *)(row + 0x2c));
        if (d < (double)DAT_0059e69b)
            d = 1.0;
        v = d * DAT_0059e69f;
        if (v < 1.0)
            v = 0.0;
        sprintf(buf, "%.0f", v);
        fe_draw_text_truncated(buf, (max_w >> 1) + x, y, 0, 5, color, max_w);
    } else if (col == 2) {
        nfs4_time(&now);
        d = difftime(now, (time_t)*(int *)(row + 0x30));
        if (d < (double)DAT_0059e69b)
            d = 0.01;
        sprintf(buf, "%.0f", d * DAT_0059e69f);
        fe_draw_text_truncated(buf, (max_w >> 1) + x, y, 0, 5, color, max_w);
    }
    return 1;
}

/* lobby screen setup: hooks the widgets, allocates a 0x1194 byte buffer, selects the chat tab 1 */
/* 0x514e50 */
int lobby_screen_setup(MenuScreen *screen)
{
    MenuEntry *e;

    e = FIND(screen, "escape");
    if (e != NULL)
        ECALLBACK(e) = (void *)lobby_list_on_escape;
    e = FIND(screen, "join");
    if (e != NULL)
        ECALLBACK(e) = (void *)lobby_on_select_pressed;
    e = FIND(screen, "shiftme");
    if (e != NULL)
        FPTR(e, 0x58, char *) = text_get(0x1f);
    e = FIND(screen, "lobbylist");
    if (e != NULL) {
        FPTR(e, 0xac, void **) = LLIST;
        FPTR(e, 0xa4, void *) = (void *)lobby_draw_list_cell_b;
        FPTR(e, 0xa8, void *) = (void *)lobby_on_select_pressed;
    }
    g_lbuf = mem_alloc(&DAT_0059e6cd, 0x1194, 0x10);
    list_mark_dirty(LLIST);
    g_conntype = 4;
    g_d6518 = 3;
    chatlist_set_tab(1);
    return 0;
}

/* enables the "join" button only while the lobby list is not empty; leaves when the server is gone */
/* 0x514f50 */
int lobby_list_update_buttons(MenuScreen *screen)
{
    MenuEntry *e;

    if (npsq_get_state(2) == 0)
        return lobby_list_on_escape(0);
    if (list_take_dirty(LLIST) == 0)
        return 0;
    e = FIND(screen, "join");                /* no NULL check */
    if (list_count(LLIST) == 0)
        EFLAGS(e) |= 1;
    else
        EFLAGS(e) &= 0xfe;
    return 0;
}

/* frees the lobby screen buffer */
/* 0x514fc0 */
int lobby_screen_free_buffer(int unused)
{
    (void)unused;
    if (g_lbuf != NULL) {
        mem_free(g_lbuf);
        g_lbuf = NULL;
    }
    return 0;
}

/* creates the lobby list (item size 0x340) and requests the rooms (npsq cmd 8) */
/* 0x514ff0 */
int lobby_load_list(void)
{
    unsigned int desc[PSIZE(ListDesc) / 4];   /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */

    memset(desc, 0, sizeof(desc));
    desc[5] = 0;
    desc[6] = 1;
    desc[4] = 0x340;
    *(void **)PSLOT(ListDesc, desc, 0x0) = (void *)lobby_row_compare_name_or_count;   /* descriptor callbacks (pointer slots, slots.tsv) */
    *(void **)PSLOT(ListDesc, desc, 0x4) = (void *)lobby_row_id_equals;
    *(void **)PSLOT(ListDesc, desc, 0x8) = (void *)lobby_list_copy_selected_b;
    list_create(LLIST, desc);
    if (npsq_get_state(2) != 0) {
        npsq_post_command(9, NULL, 0);
        for (;;) {
            if (npsq_get_state(2) == 0)
                break;
            if (npsq_pump_ui_frame() != 0)
                return 0;
        }
    }
    g_err = 0;
    npsq_post_command(8, NULL, CBF(npsq_set_result, 0x517a70));
    for (;;) {
        if (npsq_get_state(2) != 0) {
            chatlist_reload_buddies();
            g_conntype = 4;
            g_d6518 = 3;
            return 1;
        }
        if (g_err != 0)
            break;
        if (npsq_pump_ui_frame() != 0)
            break;
    }
    npsq_post_command(9, NULL, 0);
    return 0;
}

/* escape from the lobby list */
/* 0x5150f0 */
int lobby_list_on_escape(int unused)
{
    (void)unused;
    list_destroy(LLIST);
    if (npsq_get_state(2) != 0)
        npsq_post_command(9, NULL, 0);
    g_conntype = 0;
    g_d651c = 0;
    return 3;
}

/* "join" button / list activation: copies the selected room and connects */
/* 0x515140 */
int lobby_on_select_pressed(int unused)
{
    char *e;

    (void)unused;
    e = (char *)FIND(menu_get_current_screen(), "lobbylist");
    if (e != NULL && FPTR(e, 0xac, void **) != NULL) {
        g_lsel = e;
        memclear((&g_lobbyname), 0x340);
        list_iterate(FPTR(e, 0xac, void **), FIELD(e, 0x9e, char) == 0 ? 3 : 2, NULL, g_lsel);
        g_lsel = NULL;
        if ((&g_lobbyname)[0] != 0) {
            if (lobby_connect_selected() != 0)
                return 5;
            npsq_show_error(g_err);
        }
    }
    return 0;
}

/* list_iterate callback: copies the row at the selected position to G_LREC */
/* 0x515200 */
int lobby_list_copy_selected_b(unsigned int *row, int index)
{
    char *w = g_lsel;

    if (*(short *)(w + 0x98) == index - *(short *)(w + 0x96)) {
        memcpy((&g_lobbyname), row, 0x340);
        return 0;
    }
    return 1;
}

/* list sort callback: strcmp of the names or, in sort mode 1, the short at +0x32 (descending) */
/* 0x515270 */
int lobby_row_compare_name_or_count(char *a, char *b, char *list)
{
    int r;

    if (list != NULL && *(short *)(list + 0x9c) == 1) {
        if (*(short *)(a + 0x32) == *(short *)(b + 0x32))
            return 0;
        if (*(short *)(a + 0x32) > *(short *)(b + 0x32))
            return -1;
        return 1;
    }
    r = strcmp(a, b);
    if (r == 0)
        return 0;
    if (r > 0)
        return -1;
    return 1;
}

/* room message (cdecl, msg and op are the 3rd and 4th stack words): op 0 add, 1 remove, 2 update */
/* 0x515310 */
void lobby_list_apply_msg(int unused, int *msg, unsigned int op)
{
    (void)unused;
    if (*msg != 0) {
        mouse_set_cursor_type(0);
        list_clear(LLIST);
    }
    if (op == 0) {
        list_push(LLIST, msg + 1);
    } else if (op == 1) {
        list_remove(LLIST, msg + 10);
    } else if (op == 2) {
        list_update(LLIST, msg + 10, msg + 1, NULL);
    }
}

/* draws a cell of the lobby list: name, or the short at +0x32 */
/* 0x515390 */
int lobby_draw_list_cell_b(char *row, int a, int sel, int col, int x, int y, char *rec)
{
    int max_w = *(unsigned char *)(rec + col + 0x84);
    unsigned int color;
    char buf[32];

    (void)a;
    if (*(short *)(rec + 0x98) == sel)
        color = 0xffffffff;
    else
        color = 0xff34f9d5;
    if (col == 0) {
        fe_draw_text_truncated(row, (max_w >> 1) + x, y, 0, 5, color, max_w);
    } else if (col == 1) {
        sprintf(buf, "%d", (int)*(short *)(row + 0x32));
        fe_draw_text_truncated(buf, (max_w >> 1) + x, y, 0, 5, color, max_w);
    }
    return 1;
}
