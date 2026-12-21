/* seg143: RaceNet logon screen (screen init, escape/logon/account-info handlers, login dialog, npsq logon sequence). */
#include "nfs4.h"
#include <string.h>
#include "plat_win32.h"
#define Sleep(ms) thread_sleep(ms)      /* R03 T03: the platform's sleep (seg191), not Win32 */

/* menu entry raw fields: flags byte at +8 (bit0 = disabled), draw callback at +0x44, activate callback at +0x84 */
#define EFLAGS(e)     (*((unsigned char *)(e) + 8))
#define EDRAW(e)      (*(void **)PSLOT(MenuEntry, e, 0x44))   /* cb_draw (pointer slot) */
#define ECALLBACK(e)  (*(void **)PSLOT(MenuEntry, e, 0x84))   /* click callback (pointer slot) */
#define FIND(screen, name) ((MenuEntry *)ui_find_entry_by_name((screen), (name)))


/* dialog descriptor passed to patchui_show_dialog: 0x1640 bytes, type at +0, callback at +0x1618 (DlgParams,
   ptr64.tsv: on x86-64 the callback lives in the block of the type, and seg058 moves it to the mirror; spec R09b) */
#define DLG_WORDS  (PSIZE(DlgParams) / 4)
#define DLG_CB(d)  (*(void **)PSLOT(DlgParams, d, 0x1618))

/* 0x5139c0 */
int logon_screen_init(MenuScreen *screen)
{
    MenuEntry *e;

    if (npsq_get_state(0) != 0)
        npsq_post_command(2, NULL, 0);
    g_conntype = 0;
    e = FIND(screen, "escape");
    if (e != NULL)
        ECALLBACK(e) = (void *)logon_on_escape;
    e = FIND(screen, "logon");
    if (e != NULL) {
        ECALLBACK(e) = (void *)logon_on_logon_pressed;
        if (net_select_provider(3) != 0 && npsq_acquire_first_dll() != 0)
            menu_select_entry(e);
        else
            EFLAGS(e) |= 0x01;
    }
    e = FIND(screen, "create");
    if (e != NULL)
        ECALLBACK(e) = (void *)fe_show_network_dialog;
    e = FIND(screen, "accountinfo");
    if (e != NULL)
        EDRAW(e) = (void *)logon_draw_account_info;
    if (g_mad_disabled != 0 && g_autologon_b != 0) {
        g_autologon_b = 0;
        if (net_select_provider(3) != 0 && npsq_acquire_first_dll() != 0)
            logon_on_logon_pressed(0);
    }
    return 0;
}

/* 0x513ae0 */
int logon_stub_return_0_a(int unused)
{
    (void)unused;
    return 0;
}

/* 0x513af0 */
int logon_stub_return_0_b(int unused)
{
    (void)unused;
    return 0;
}

/* escape: drop the npsq connection if there is one, close the screen */
/* 0x513b00 */
int logon_on_escape(int unused)
{
    (void)unused;
    if (npsq_get_state(0) != 0)
        npsq_post_command(2, NULL, 0);
    return 3;
}

/* draw callback of the "accountinfo" entry: two wrapped text blocks (ids 0x14, 0x15), the second under the first */
/* 0x513b30 */
int logon_draw_account_info(MenuEntry *entry, int unused)
{
    int x, y, w, h;
    char *text;

    (void)unused;
    if (ui_is_active() == 0 && fewid_trans_is_idle() != 0) {
        x = *(short *)((char *)entry + 0xc);
        y = *(short *)((char *)entry + 0xe);
        w = 0xcd;
        text = text_get(0x14);
        /* 8th argument (really a pointer to the height) is declared int in the prototype */
        fe_text_wrap_draw_lines((unsigned char *)text, 0, 0xff00a99eu, x, y, w, &w, &h, 0, 0);
        y = y + (h + 10);
        text = text_get(0x15);
        fe_text_wrap_draw_lines((unsigned char *)text, 0, 0xff00a99eu, x, y, w, &w, &h, 0, 0);
    }
    return 0;
}

/* callback of the first dialog: opens the real login dialog (type 2, close callback logon_dialog_result_cb) */
/* 0x513bf0 */
void logon_show_login_dialog(void)
{
    int dlg[DLG_WORDS];

    if (npsq_acquire_all_dlls() == 0) {
        npsq_show_error(-99);
    } else {
        memclear(dlg, PSIZE(DlgParams));
        dlg[0] = 2;
        DLG_CB(dlg) = NULL;
        ui_set_close_callback(logon_dialog_result_cb);
        patchui_show_dialog(dlg);
    }
}

/* "logon" button: shows a dialog (type 1) whose callback is logon_show_login_dialog */
/* 0x513c50 */
int logon_on_logon_pressed(int arg)
{
    int dlg[DLG_WORDS];

    (void)arg;
    memclear(dlg, PSIZE(DlgParams));
    dlg[0] = 1;
    DLG_CB(dlg) = (void *)logon_show_login_dialog;   /* pointer slot */
    patchui_show_dialog(dlg);
    return 0;
}

/* run the npsq login: connect, (re)login with the typed name/password, wait for the result.
   Returns 5 and sets *done on success, 0 otherwise. */
/* 0x513c90 */
int logon_connect(char *password, unsigned char *done)
{
    strcpy((&g_password), password);
    npsq_start();
    npsq_show_wait_dialog(1, text_get(0x1d));
    while (npsq_post_command(0, NULL, 0) == 0) {
        Sleep(0);
        if (npsq_pump_ui_frame() != 0) {
            npsq_end_wait(1);
            return 0;
        }
    }
    if (npsq_get_state(0) != 0) {
        npsq_post_command(2, NULL, 0);
        while (npsq_get_state(0) != 0) {
            Sleep(0);
            if (npsq_pump_ui_frame() != 0)
                return 0;   /* original leaves the wait dialog open here */
        }
    }
    strcpy((&g_payload), (&DAT_007c3c1c));
    strcpy((&g_req_password), (&g_password));
    g_err = 0;
    if (npsq_post_command(1, (unsigned int *)(&g_payload), npsq_set_result) == 0) {
        npsq_end_wait(1);
        npsq_show_error(-1);
        return 0;
    }
    for (;;) {
        if (npsq_get_state(0) != 0) {
            if (persona_load_list() != 0) {
                npsq_end_wait(1);
                *done = 1;
                return 5;
            }
            npsq_end_wait(1);
            npsq_show_error(g_err);
            return 0;
        }
        if (g_err != 0) {
            npsq_end_wait(1);
            npsq_show_error(g_err);
            return 0;
        }
        if (npsq_pump_ui_frame() != 0) {
            npsq_end_wait(1);
            npsq_post_command(2, NULL, 0);
            return 0;
        }
    }
}

/* result callback of the login dialog: event 1 = OK (both fields non-empty -> connect), 3 = close */
/* 0x513e80 */
int logon_dialog_result_cb(int event, unsigned char *done)
{
    int result = 0;
    int r;

    *done = 0;
    if (event == 1) {
        if (strlen(patchui_get_field_text(0)) != 0 && strlen(patchui_get_field_text(1)) != 0) {
            strncpy((&DAT_007c3c1c), patchui_get_field_text(0), 0x20);
            strncpy((&g_password), patchui_get_field_text(1), 8);
            result = logon_connect((&g_password), done);
            r = patchui_get_checkbox_value(0);
            if (r == 0)
                memclear((&g_password), 8);
            game_save_config_file();
        }
    } else if (event == 3) {
        *done = 1;
    }
    return result;
}
