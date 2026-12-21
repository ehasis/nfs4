/* seg147: RaceNet NPS command queue: worker thread, request queue, command handlers that call the
   NPS DLL function tables (p_NPS*), and the NPS callbacks (status, event, data). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* queue item: command id, 0x50-byte payload (command specific), completion callback */
typedef void (*npsq_cb_fn)(int code, void *data);
typedef struct NpsqReq {
    int cmd;
    unsigned char data[0x50];
    npsq_cb_fn cb;
} NpsqReq;
typedef void (*npsq_handler_fn)(void *req);

/* calls into the NPS DLLs are plain cdecl (caller pops); every argument is an int-sized value */
typedef int (__cdecl *nps_fn0)(void);
typedef int (__cdecl *nps_fn1)(int);
typedef int (__cdecl *nps_fn2)(int, int);
typedef int (__cdecl *nps_fn3)(int, int, int);
typedef int (__cdecl *nps_fn4)(int, int, int, int);
typedef int (__cdecl *nps_fn5)(int, int, int, int, int);
typedef int (__cdecl *nps_fn6)(int, int, int, int, int, int);
typedef int (__cdecl *nps_fn7)(int, int, int, int, int, int, int);
typedef int (__cdecl *nps_fn8)(int, int, int, int, int, int, int, int);
#define NPS(n, p) ((nps_fn##n)(p))
/* calls that take pointers (buffers, strings, callbacks): typed by shape (R09a) */
typedef int (__cdecl *nps_sendmsg_fn)(int, int, int, int *, int, void *, int);
typedef int (__cdecl *nps_login_fn)(void *, void *, char *, int *, int, int);
typedef int (__cdecl *nps_i_s_p_ii_fn)(int, char *, void *, int, int);
typedef int (__cdecl *nps_p_ii_fn)(void *, int, int);
typedef int (__cdecl *nps_p_fn)(void *);
typedef int (__cdecl *nps_pp_fn)(void *, void *);
typedef int (__cdecl *nps_cb3_fn)(void *, void *, void *);
typedef int (__cdecl *nps_cb5_fn)(void *, void *, void *, void *, void *);
typedef int (__cdecl *nps_cb8_fn)(void *, void *, void *, void *, void *, void *, void *, void *);
typedef int (__cdecl *nps_lobby_fn)(char *, int, char *, int, int, int);
typedef int (__cdecl *nps_connsrv_fn)(char *, int, void *, void *, int);
typedef int (__cdecl *nps_addchan_fn)(int, int, int, void *, int);
typedef int (__cdecl *nps_i_p_ii_fn)(int, void *, int, int);
typedef int (__cdecl *nps_i_p_fn)(int, void *);
typedef int (__cdecl *nps_latency_fn)(char *, int, void *);
#define NPSP(t, p) ((nps_##t##_fn)(p))

#define REQ(r) ((NpsqReq *)(r))
/* completion callback of a request: cb(EAX = result code, EDX = data), skipped when the request has none */
#define NPSQ_DONE(r, code, data) do { if (REQ(r)->cb != NULL) REQ(r)->cb((code), (data)); } while (0)
#define RW(r, off) (*(int *)((char *)(r) + (off)))
#define RS(r, off) ((char *)(r) + (off))

/* ---- globals (unnamed in nfs4_globals.h) ---- */
#define NPSQ_QUEUE       ((void **)&DAT_008535e0)
#define NPSQ_CFG         ((NpsServerConfig *)&DAT_00853698)

/* thread entry (started by npsq_start through thread_create): wait for work, drain the queue, forever */
/* 0x517220 */
void npsq_thread_main(void)
{
    (*(HANDLE *)&DAT_008535bc) = event_create();
    for (;;) {
        event_wait((*(HANDLE *)&DAT_008535bc));
        npsq_dispatch_pending();
    }
}

/* read the server config, create the command queue (item size 0x58) and start the worker thread */
/* 0x517240 */
int npsq_start(void)
{
    int desc[PSIZE(ListDesc) / 4];   /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */

    if (npsq_started != 0)
        return 1;
    nps_read_server_config("NFS 4", NPSQ_CFG);
    memset(desc, 0, PSIZE(ListDesc));
    desc[6] = 1;
    desc[4] = sizeof(NpsqReq);   /* 0x58 on i686; the cb pointer makes it bigger on x86-64 (spec R09b) */
    desc[5] = 0;
    if (list_create(NPSQ_QUEUE, desc) == 0)
        return 0;
    list_clear(NPSQ_QUEUE);
    if (thread_create(npsq_thread_main, 0, 0, -1, (&npsq_thread)) != 0) {
        npsq_started = 1;
        return 1;
    }
    list_destroy(NPSQ_QUEUE);
    return 0;
}

/* stop: only when idle (not dispatching, queue empty); the started flag and event handle stay set (original) */
/* 0x517300 */
int npsq_stop(void)
{
    if (npsq_started == 0)
        return 1;
    if (npsq_busy != 0 || list_count(NPSQ_QUEUE) != 0)
        return 0;
    list_destroy(NPSQ_QUEUE);
    thread_terminate((&npsq_thread));
    if ((*(HANDLE *)&DAT_008535bc) != NULL)
        event_close((*(HANDLE *)&DAT_008535bc));
    return 1;
}

/* queue a command (cmd != 0) with a copy of the 0x50-byte payload and a completion callback; wake the worker */
/* 0x517360 */
int npsq_post_command(int cmd, unsigned int *payload, void *callback)
{
    NpsqReq item;

    if (npsq_started == 0)
        return 0;
    if ((*(HANDLE *)&DAT_008535bc) == NULL)
        return 0;
    if (cmd != 0) {
        item.cmd = cmd;
        item.cb = (npsq_cb_fn)callback;
        /* the original leaves the payload uninitialised (stack garbage) when payload is NULL */
        memset(item.data, 0, sizeof(item.data));
        if (payload != NULL)
            memcpy(item.data, payload, 0x50);
        if (list_push(NPSQ_QUEUE, &item) == 0)
            return 0;
    }
    event_set((*(HANDLE *)&DAT_008535bc));
    return 1;
}

/* drain the queue; each item runs its handler npsq_handlers[cmd] (cmd < 0x23, signed compare as original) */
/* 0x517400 */
void npsq_dispatch_pending(void)
{
    NpsqReq item;
    int r;

    npsq_busy = 1;
    while ((r = list_pop(NPSQ_QUEUE, NULL, &item)) != 0) {
        if (item.cmd < 0x23)
            (((npsq_handler_fn *)&npsq_handlers))[item.cmd](&item);
    }
    npsq_busy = r;
}

/* 1 when the queue is empty */
/* 0x517450 */
int npsq_is_queue_idle(void)
{
    if (list_count(NPSQ_QUEUE) != 0)
        return 0;
    return 1;
}

/* state flag idx: 0 logged in, 1 persona, 2 lobby, 3 room server, 4 in room, 5 game server */
/* 0x517470 */
int npsq_get_state(int idx)
{
    return (&DAT_00853680)[idx];
}

/* set by the status callback npsq_on_server_address, cleared when the game server connection is dropped */
/* 0x517490 */
int npsq_has_server_connection(void)
{
    return npsq_has_conn;
}

/* p_NPSSendMessage (0x87 broadcast / 0x86 to conn's 4-byte id), blocking: up to 5 tries; max 250 bytes */
/* 0x5174a0 */
int npsq_send_message(NetConn *conn, void *data, int len)
{
    int tries = 0;
    int rc;
    int id;

    if (npsq_has_server_connection() == 0)
        return 0;
    if (len > 0xfa) {
        (*(unsigned short *)&g_net_abort) = 1;
        return 0;
    }
    if (conn == NULL) {
        do {
            rc = NPSP(sendmsg, p_NPSSendMessage)(npsq_server_hnd, 0, 0x87, &npsq_persona_id, 1, data, len);
            if (rc >= 0)
                break;
        } while (tries++ < 4);
    } else {
        memcpy(&id, conn->addr.raw, 4);
        do {
            rc = NPSP(sendmsg, p_NPSSendMessage)(npsq_server_hnd, 0, 0x86, &id, 1, data, len);
            if (rc >= 0)
                break;
        } while (tries++ < 4);
    }
    if (rc < 0)
        (*(unsigned short *)&g_net_abort) = 1;
    return rc;
}

/* same as npsq_send_message but a single non-blocking attempt (flag 1); error test on the low 16 bits of the result */
/* 0x5175a0 */
int npsq_send_message_async(NetConn *conn, void *data, int len)
{
    int rc;
    int id;

    if (npsq_has_server_connection() == 0)
        return 0;
    if (len > 0xfa) {
        (*(unsigned short *)&g_net_abort) = 1;
        return 0;
    }
    if (conn == NULL) {
        rc = NPSP(sendmsg, p_NPSSendMessage)(npsq_server_hnd, 1, 0x87, &npsq_persona_id, 1, data, len);
    } else {
        memcpy(&id, conn->addr.raw, 4);
        rc = NPSP(sendmsg, p_NPSSendMessage)(npsq_server_hnd, 1, 0x86, &id, 1, data, len);
    }
    if ((short)rc < 0)
        (*(unsigned short *)&g_net_abort) = 1;
    return rc;
}

/* id of the selected persona (set by npsq_cmd_select_persona) */
/* 0x517670 */
int npsq_get_game_user_id(void)
{
    return npsq_persona_id;
}

/* show an NPS error code as a message box (text ids 0x21..0x28 or fixed strings); 0 and -0x33 show nothing */
/* 0x517680 */
void npsq_show_error(int code)
{
    int width = 0x280;
    char *fmt;

    switch (code) {
    case 0:
    case -0x33:
        return;
    case -2:    fmt = text_get(0x21); break;
    case -3:    fmt = text_get(0x24); break;
    case -4:    fmt = text_get(0x27); break;
    case -11:   fmt = text_get(0x22); break;
    case -12:   fmt = text_get(0x23); break;
    case -0x17: fmt = text_get(0x25); break;
    case -0x21: fmt = text_get(0x26); break;
    case -0x22:
        sprintf((&npsq_err_buf), "Please reboot your computer for the last patch to complete (%d).", code);
        goto show;
    case -99:
        sprintf((&npsq_err_buf), "Error loading NPS DLL's (%d).", code);
        goto show;
    case -0x6a:
        width = 0x400;
        sprintf((&npsq_err_buf), "Your account is registered.  Please go to www.EAracing.com to activate this game for your account.");
        goto show;
    default:    fmt = text_get(0x28); break;
    }
    sprintf((&npsq_err_buf), fmt, code);
show:
    npsq_err_ptr = (&npsq_err_buf);
    ui_show_message(1, &npsq_err_ptr, width, 0, 0);
}

/* one UI frame; returns 1 when the UI handler reports 1 (or Esc with no UI active) */
/* 0x517890 */
int npsq_pump_ui_frame(void)
{
    int result = 0;
    unsigned int key;

    timer_dispatch(0);
    key = fe_key_poll(1);
    if (ui_is_active() == 0) {
        if (key == 0x1b)
            result = 1;
    } else if (key != 0) {
        result = ui_handle_key((short)key);
    }
    thrashed_begin_frame();
    menu_draw_entries(menu_get_current_screen());
    if (ui_is_active() != 0)
        ui_update();
    mouse_poll_click_key();
    thrashed_draw_cursor();
    thrashed_end_frame();
    return result == 1;
}

/* show (or just set the busy cursor for) the wait dialog and pump 15 UI frames; returns 14 (loop counter) */
/* 0x517920 */
int npsq_show_wait_dialog(int show, char *text)
{
    int i;

    if (show != 0) {
        npsq_show_wait_menu(text);
        mouse_set_cursor_type(2);
    } else {
        mouse_set_cursor_type(1);
    }
    i = 0;
    npsq_pump_ui_frame();
    while (i + 1 < 15) {
        npsq_pump_ui_frame();
        i++;
    }
    return i;
}

/* restore the normal cursor, optionally close the UI, drain pending keys */
/* 0x517980 */
void npsq_end_wait(int close_ui)
{
    mouse_set_cursor_type(0);
    if (close_ui != 0)
        ui_close();
    while (fe_key_poll(1) != 0)
        timer_dispatch(0);
}

/* load NPS DLLs 1, 3, 0, 2 (stop at the first failure); the result of the last one only sets npsq_dll_ok */
/* 0x5179c0 */
int npsq_acquire_all_dlls(void)
{
    timer_dispatch(0);
    if (nps_acquire_dll(1) == 0)
        return 0;
    timer_dispatch(0);
    if (nps_acquire_dll(3) == 0)
        return 0;
    timer_dispatch(0);
    if (nps_acquire_dll(0) == 0)
        return 0;
    timer_dispatch(0);
    npsq_dll_ok = (nps_acquire_dll(2) != 0);
    timer_dispatch(0);
    return 1;
}

/* load NPS DLL 4 only; 1 on success */
/* 0x517a40 */
int npsq_acquire_first_dll(void)
{
    timer_dispatch(0);
    return nps_acquire_dll(4) != 0;
}

/* completion callback: remember the result code */
/* 0x517a70 */
void npsq_set_result(int code, void *data)
{
    (void)data;
    g_err = code;
}

/* 0x517a90 */
void npsq_clear_in_room(void)
{
    (&DAT_00853680)[4] = 0;
}

/* login: user name req+4, password req+0x24; the DLL fills a 1000-byte reply whose first dword is the login id */
/* 0x517aa0 */
void npsq_cmd_login(void *req)
{
    int reply[250];
    int rc;

    memset(reply, 0, 1000);
    rc = NPSP(login, p_NPSUserLogin)(RS(req, 4), RS(req, 0x24), "NFS High Stakes", reply, 0, 0);
    NPSQ_DONE(req, rc, NULL);
    if (rc == 0) {
        npsq_login_id = reply[0];
        (&DAT_00853680)[0] = 1;
    }
}

/* 0x517b30 */
void npsq_cmd_logout(void *req)
{
    int rc;

    rc = NPS(3, p_NPSLogOutUser)(npsq_login_id, 0, 0);
    if (rc == 0)
        memset((&DAT_00853680), 0, 0x18);
    npsq_login_id = 0;
    (&DAT_00853680)[0] = 0;
    NPSQ_DONE(req, rc, NULL);
}

/* enumerate the personas of the login: callback once per persona (data = 0x50c-byte record), then once with the end code */
/* 0x517ba0 */
void npsq_cmd_enum_personas(void *req)
{
    char rec[0x50c];
    int rc;

    memset(rec, 0, 0x50c);
    rc = NPSP(i_s_p_ii, p_NPSGetFirstGamePersona)(npsq_login_id, "NFS High Stakes", rec, 0, 0);
    while (rc == 0) {
        NPSQ_DONE(req, rc, rec);
        memset(rec, 0, 0x50c);
        rc = NPSP(p_ii, p_NPSGetNextGamePersona)(rec, 0, 0);
    }
    NPSQ_DONE(req, rc, NULL);
}

/* create a persona named req+8 */
/* 0x517c50 */
void npsq_cmd_create_persona(void *req)
{
    char rec[0x50c];
    int rc;

    memset(rec, 0, 0x50c);
    strcpy(rec + 4, RS(req, 8));
    rc = NPSP(i_s_p_ii, p_NPSCreateGamePersona)(npsq_login_id, "NFS High Stakes", rec, 0, 0);
    NPSQ_DONE(req, rc, rec);
}

/* select persona id req+4 (name req+8); remembers id and name */
/* 0x517ce0 */
void npsq_cmd_select_persona(void *req)
{
    int rc;

    rc = NPS(3, p_NPSSelectGamePersona)(RW(req, 4), 0, 0);
    if (rc == 0) {
        npsq_persona_id = RW(req, 4);
        strcpy((&npsq_persona_nm), RS(req, 8));
        (&DAT_00853680)[1] = 1;
    }
    NPSQ_DONE(req, rc, NULL);
}

/* 0x517d70 */
void npsq_cmd_delete_persona(void *req)
{
    int rc;

    rc = NPS(3, p_NPSDeleteGamePersona)(RW(req, 4), 0, 0);
    NPSQ_DONE(req, rc, NULL);
}

/* 0x517db0 */
void npsq_cmd_logout_persona(void *req)
{
    int rc = 0;

    if (npsq_persona_id != 0)
        rc = NPS(3, p_NPSLogOutGameUser)(npsq_persona_id, 0, 0);
    (&DAT_00853680)[1] = 0;
    NPSQ_DONE(req, rc, NULL);
}

void __cdecl npsq_on_server_address(int a0, int a1, int a2, int a3, int a4);
/* register the lobby callbacks (list, chat, find, status; ORIGINAL addresses) and connect to the lobby server */
/* 0x517e10 */
void npsq_cmd_connect_lobby(void *req)
{
    int rc;

    NPSP(cb5, p_RegisterListCallbacks)((void *)chatlist_on_user_event, 0, (void *)lobby_list_apply_update, (void *)lobby_list_apply_msg, 0);
    NPSP(cb3, p_RegisterChatCallbacks)((void *)chat_post_local_message, (void *)chat_post_system_notice, 0);
    NPS(4, p_RegisterFindCallbacks)(0, 0, 0, 0);
    /* 8-dword status callback table; the 6th dword is uninitialised stack garbage in the original (0 here) */
    NPSP(cb8, p_RegisterStatusCallbacks)((void *)chatlist_on_room_flags, (void *)npsq_on_status_event, 0, 0,
                                         (void *)npsq_on_server_address, 0, 0, 0);
    rc = NPSP(lobby, p_ConnectToLobbyServer)((&npsq_persona_nm), npsq_persona_id, (&npsq_cfg_f798), npsq_cfg_f99c, 0, 0);
    NPSQ_DONE(req, rc, NULL);
    if (rc == 0)
        (&DAT_00853680)[2] = 1;
}

/* 0x517f70 */
void npsq_cmd_disconnect_lobby(void *req)
{
    int rc = 0;

    if ((&DAT_00853680)[2] != 0) {
        rc = NPS(0, p_DisconnectFromLobbyServer)();
        (&DAT_00853680)[2] = 0;
    }
    if (npsq_persona_id != 0)
        rc = NPS(3, p_NPSLogOutGameUser)(npsq_persona_id, 0, 0);
    (&DAT_00853680)[1] = 0;
    NPSQ_DONE(req, rc, NULL);
}

/* connect to the room server named req+4 (-5 counts as success), then to the room lobby */
/* 0x517fe0 */
void npsq_cmd_connect_room_server(void *req)
{
    int rc;

    rc = NPSP(pp, p_ConnectToRoomServer)(RS(req, 4), "");
    if (rc == -5)
        rc = 0;
    if (rc == 0)
        rc = NPS(0, p_ConnectToRoomLobby)();
    NPSQ_DONE(req, rc, NULL);
    (&DAT_00853680)[3] = (rc == 0);
}

/* 0x518060 */
void npsq_cmd_update_room_list(void *req)
{
    int rc;

    if ((&DAT_00853680)[2] != 0) {
        rc = NPS(0, p_UpdateRoomList)();
        NPSQ_DONE(req, rc, NULL);
    }
}

/* 0x5180a0 */
void npsq_cmd_disconnect_room_server(void *req)
{
    int rc;

    if ((&DAT_00853680)[3] != 0) {
        rc = NPS(0, p_DisconnectFromRoomServer)();
        if (rc == 0)
            rc = NPS(0, p_UpdateLobbyList)();
        (&DAT_00853680)[3] = 0;
        NPSQ_DONE(req, rc, NULL);
    }
}

/* create a room: name req+4, password req+0x24, 0x28 bytes of settings at req+0x2c; builds a 0x340-byte descriptor */
/* 0x518100 */
void npsq_cmd_create_room(void *req)
{
    char room[0x340];
    int rc;

    memset(room, 0, 0x340);
    *(short *)(room + 0x13a) = 8;
    strcpy(room, RS(req, 4));
    strcpy(room + 0x28, RS(req, 0x24));
    strncpy((&npsq_room_name), room, 0x20);
    if (strlen(room + 0x28) != 0)
        *(short *)(room + 0x30) = 1;     /* has password */
    else
        *(short *)(room + 0x30) = 2;
    memset(room + 0x38, 0, 0x100);
    memcpy(room + 0x38, RS(req, 0x2c), 0x28);
    rc = NPSP(p, p_ChangeToCreatedRoom)(room);
    NPSQ_DONE(req, rc, NULL);
    (&DAT_00853680)[4] = (rc == 0);
}

/* join room named req+4 (password req+0x24) */
/* 0x518240 */
void npsq_cmd_join_room(void *req)
{
    int rc;

    strncpy((&npsq_room_name), RS(req, 4), 0x20);
    npsq_flag_7c = 0;
    rc = NPSP(pp, p_ChangeToRoom)(RS(req, 4), RS(req, 0x24));
    NPSQ_DONE(req, rc, NULL);
    (&DAT_00853680)[4] = (rc == 0);
}

/* 0x5182c0 */
void npsq_cmd_leave_room(void *req)
{
    int rc;

    if ((&DAT_00853680)[4] != 0) {
        rc = NPS(0, p_LeaveRoom)();
        if (rc == 0)
            rc = NPS(0, p_UpdateRoomList)();
        if (rc == 0)
            rc = NPS(0, p_UpdateRoomUserList)();
        (&DAT_00853680)[4] = 0;
        NPSQ_DONE(req, rc, NULL);
    }
}

/* change the settings (0x28 bytes at req+0x2c, padded to 0x100) of the current room */
/* 0x518330 */
void npsq_cmd_change_room_info(void *req)
{
    char info[0x100];
    int rc;

    memset(info, 0, 0x100);
    memcpy(info, RS(req, 0x2c), 0x28);
    rc = NPSP(pp, p_ChangeRoomInformation)((&npsq_room_name), info);
    NPSQ_DONE(req, rc, NULL);
}

/* 0x5183b0 */
void npsq_cmd_update_room_user_list_a(void *req)
{
    int rc;

    if ((&DAT_00853680)[3] != 0) {
        rc = NPS(0, p_UpdateRoomUserList)();
        NPSQ_DONE(req, rc, NULL);
    }
}

/* 0x5183f0 */
void npsq_cmd_update_room_user_list_b(void *req)
{
    int rc;

    if ((&DAT_00853680)[4] != 0) {
        rc = NPS(0, p_UpdateRoomUserList)();
        NPSQ_DONE(req, rc, NULL);
    }
}

/* 0x518430 */
void npsq_cmd_room_ready_player(void *req)
{
    int rc;

    if ((&DAT_00853680)[4] != 0) {
        rc = NPS(1, p_RoomReadyPlayer)(RW(req, 0x44));
        NPSQ_DONE(req, rc, NULL);
    }
}

/* publish the 0x40-byte user info at req+4 (in a room or room server) */
/* 0x518480 */
void npsq_cmd_change_user_info(void *req)
{
    char info[0x40];
    int rc;

    if ((&DAT_00853680)[4] != 0 || (&DAT_00853680)[3] != 0) {
        memset(info, 0, 0x40);
        memcpy(info, RS(req, 4), 0x40);
        rc = NPSP(p, p_ChangeUserInformation)(info);
        rc = NPSP(p, p_SetLobbyUserInformation)(info);
        NPSQ_DONE(req, rc, NULL);
    }
}

/* 0x518510 */
void npsq_cmd_start_game_server(void *req)
{
    int rc;

    if ((&DAT_00853680)[5] == 0) {
        rc = NPS(1, p_StartGameServer)(0);
        NPSQ_DONE(req, rc, NULL);
    }
}

/* connect to the game server (address from npsq_on_server_address): login record, callback table, then a comm channel */
/* 0x518550 */
void npsq_cmd_connect_game_server(void *req)
{
    char login[0x264];          /* 0x00 persona name, 0x20 persona id, 0x24 host flag */
    int cbtab[0x214 / 4];       /* 0x04 data cb, 0x08 buffer ptr, 0x0c event cb */
    char chan[0x348];           /* 0x00 = 1, 0x04 channel name, 0x24 = 0x37 */
    int rc = 0;
    int tries;

    if ((&DAT_00853680)[5] != 0)
        return;
    if (nps_acquire_dll(0) == 0)
        return;
    memset(login, 0, 0x264);
    memset(cbtab, 0, 0x214);
    memset(chan, 0, 0x348);
    *(int *)(login + 0x20) = npsq_persona_id;
    login[0x24] = ((*(unsigned short *)&g_is_host) != 0);
    strcpy(login, (&npsq_persona_nm));
    cbtab[0] = 0;
    *(void **)&cbtab[2] = (void *)&g_clear_40;               /* buffer pointer (slots.tsv) */
    cbtab[4] = 0;
    *(void **)&cbtab[1] = (void *)npsq_on_game_data;         /* data callback (slots.tsv) */
    *(void **)&cbtab[3] = (void *)npsq_on_game_event;        /* event callback (slots.tsv) */
    tries = 0;
    while (tries < 2) {
        npsq_server_hnd = NPSP(connsrv, p_NPSConnectToServer)((&npsq_server_name), npsq_server_port, login, cbtab, 10);
        if (npsq_server_hnd != -2)
            break;
        tries++;
    }
    if (npsq_server_hnd < 0) {
        rc = npsq_server_hnd;
    } else {
        strcpy(chan + 4, "TCPwDrop");
        *(int *)chan = 1;
        *(int *)(chan + 0x24) = 0x37;
        *(int *)(chan + 0x28) = 0;
        chan[0x30] = 0;
        *(int *)(chan + 0x3c) = 0;
        rc = NPSP(addchan, p_NPSAddCommChannel)(npsq_server_hnd, 0x37, 1, chan, 0x4000);
        if (rc == 1) {
            rc = 0;
        } else {
            NPS(1, p_NPSLogOffServer)(npsq_server_hnd);
            npsq_server_hnd = -0x14;
        }
    }
    NPSQ_DONE(req, rc, NULL);
    if (rc == 0)
        (&DAT_00853680)[5] = 1;
}

/* 0x518750 */
void npsq_cmd_disconnect_game_server(void *req)
{
    int rc = 0;

    if (npsq_server_hnd > 0) {
        rc = NPS(1, p_NPSLogOffServer)(npsq_server_hnd);
        npsq_server_hnd = -0x14;
    }
    (&DAT_00853680)[5] = 0;
    npsq_has_conn = 0;
    NPSQ_DONE(req, rc, NULL);
}

/* thin wrappers around the netscore functions */
/* 0x5187c0 */
void npsq_cmd_forward_50fe20(void *req)
{
    netscore_fetch_highscore_data((int *)RS(req, 4));
}

/* 0x5187e0 */
void npsq_cmd_forward_50ff10(void *req)
{
    netscore_fetch_ranking(RW(req, 4));
}

/* 0x518800 */
void npsq_cmd_forward_50ff60(void *req)
{
    netscore_report_race_result(RW(req, 4), (short)(RW(req, 6) >> 16));
}

/* 0x518830 */
void npsq_cmd_forward_510400(void *req)
{
    netscore_reset_highscore_data(RW(req, 4));
}

/* enumerate the buddy list: callback per buddy (data = 0x34-byte record), then once with the end code */
/* 0x518850 */
void npsq_cmd_enum_buddies(void *req)
{
    char rec[0x34];
    int rc;

    if (npsq_persona_id != 0 && (&DAT_00853680)[2] != 0) {
        memset(rec, 0, 0x34);
        rc = NPSP(i_p_ii, p_NPSGetFirstBuddy)(npsq_persona_id, rec, 0, 0);
        while (rc == 0) {
            NPSQ_DONE(req, rc, rec);
            memset(rec, 0, 0x34);
            rc = NPSP(p_ii, p_NPSGetNextBuddy)(rec, 0, 0);
        }
        NPSQ_DONE(req, rc, NULL);
    }
}

/* add persona id req+4 to the buddy list */
/* 0x518900 */
void npsq_cmd_add_buddy(void *req)
{
    struct { int owner; int target; short kind; short zero[5]; } buddy;   /* 0x14 bytes */
    int rc;

    if (npsq_persona_id != 0 && (&DAT_00853680)[2] != 0) {
        memset(&buddy, 0, 0x14);
        buddy.owner = npsq_persona_id;
        buddy.target = RW(req, 4);
        buddy.kind = 1;
        buddy.zero[0] = 0;
        buddy.zero[1] = 0;
        buddy.zero[2] = 0;
        buddy.zero[3] = 0;
        buddy.zero[4] = 0;
        rc = NPSP(p_ii, p_NPSAddToBuddyList)(&buddy, 0, 0);
        NPSQ_DONE(req, rc, &buddy);
    }
}

/* remove persona id req+4 from the buddy list; the callback's data is &req->id */
/* 0x518990 */
void npsq_cmd_remove_buddy(void *req)
{
    int rc;

    if (npsq_persona_id != 0 && (&DAT_00853680)[2] != 0) {
        rc = NPS(4, p_NPSRemoveFromBuddyList)(npsq_persona_id, RW(req, 4), 0, 0);
        NPSQ_DONE(req, rc, RS(req, 4));
    }
}

/* lobby user info for id req+4 (0xc0-byte record, first dword = the id) */
/* 0x5189f0 */
void npsq_cmd_get_lobby_user_info(void *req)
{
    int info[0x30];
    int rc;

    memset(info, 0, 0xc0);
    if ((&DAT_00853680)[2] != 0) {
        rc = NPSP(i_p, p_GetLobbyUserInformation)(RW(req, 4), info);
        info[0] = RW(req, 4);
        NPSQ_DONE(req, rc, info);
    }
}

/* measure latency to www.earacing.com (5 tries) when the analyze DLL loaded; npsq_latency = result or 0 on failure */
/* 0x518a60 */
void npsq_cmd_measure_latency(void *req)
{
    char scratch[12];
    int res;
    int code = 0;

    if (npsq_dll_ok != 0) {
        if (npsq_analyzed == 0) {
            NPS(0, p_AnalyzeProtocolInit)();
            npsq_analyzed = 1;
        }
        memset(scratch, 0, 12);
        res = NPSP(latency, p_AnalyzeLatency)("www.earacing.com", 5, scratch);
        if (res < 0) {
            cl_my_ping = 0;
            code = -1;
        } else {
            cl_my_ping = (short)res;
            if (res == 0)
                cl_my_ping = 1;
        }
        NPSQ_DONE(req, code, &res);
    }
}

/* 0x518b10 */
void npsq_cmd_abort_push(void *req)
{
    (void)req;
    NPS(0, p_NPSPush_Abort)();
}

/* empty handlers (take the request in EAX, ignore it) */
/* 0x518b30 */
void npsq_cmd_nop_a(void *req)
{
    (void)req;
}

/* 0x518b40 */
void npsq_cmd_nop_b(void *req)
{
    (void)req;
}

/* connection record whose 4-byte peer id equals id; NULL when none or when the first match is inactive */
/* 0x518b50 */
NetConn *npsq_find_conn_by_id(int id)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (memcmp(g_packet_conns[i].addr.raw, &id, 4) == 0) {
            if (g_packet_conns[i].active == 0)
                return NULL;
            return &g_packet_conns[i];
        }
    }
    return NULL;
}

/* wait dialog: message text (or default text 0x216) and one button (text 0x2fd), callback npsq_wait_menu_cb */
/* 0x518bd0 */
void npsq_show_wait_menu(char *text)
{
    if (text == NULL) {
        (&npsq_menu_str)[0] = text_get(0x216);
    } else {
        strncpy((&npsq_wait_buf), text, 0x4f);
        (&npsq_menu_str)[0] = (&npsq_wait_buf);
        (&npsq_wait_buf)[0x4f] = 0;
    }
    (&npsq_menu_str)[1] = text_get(0x2fd);
    ui_show_menu(1, &(&npsq_menu_str)[0], 1, &(&npsq_menu_str)[1], 0, 0, 0, npsq_wait_menu_cb);
    mouse_set_position(0, cl_mouse_x, cl_mouse_y >> 1);
}

/* wait dialog callback: event 1 = button (2 and clear *close_flag when pressed), event 3 = 1, others 0 */
/* 0x518c70 */
int npsq_wait_menu_cb(unsigned int event, unsigned char *close_flag)
{
    if (event == 1) {
        if (ui_get_selected_button() == 0)
            return 1;
        if (close_flag != NULL)
            *close_flag = 0;
        return 2;
    }
    if (event == 3)
        return 1;
    return 0;
}

/* status callback of the lobby registration: arg3 = server port/id, then the server name string
   inline in the by-value argument block (a4 is its first dword); marks the server connection as known */
/* 0x518cd0 */
void __cdecl npsq_on_server_address(int a0, int a1, int a2, int a3, int a4)
{
    (void)a0; (void)a1; (void)a2;
    strcpy((&npsq_server_name), (char *)&a4);
    npsq_server_port = a3;
    npsq_has_conn = 1;
}

/* NPS event callback (cdecl): connection closed / lost events clear the connection state and set the error flag;
   0x202 = peer closed, 0x203 = peer joined (client: store host record, host: queue the joining name) */
/* 0x518d10 */
void __cdecl npsq_on_game_event(int a0, int code_word, unsigned char *data)
{
    NetConn *conn;

    (void)a0;
    if ((*(unsigned short *)&g_net_abort) != 0)
        return;
    switch ((unsigned short)code_word) {
    case 0x201:
    case 0x209:
    case 0x20f:
    case 0x21d:
    case 0x2a0:
        memset(&npsq_server_hnd, 0, 0x50);
        (*(unsigned short *)&g_net_abort) = 1;
        break;
    case 0x202:
        if ((*(unsigned short *)&g_is_host) == 0) {
            if (memcmp(data, g_packet_conns[0].addr.raw, 4) != 0)
                return;
            (*(unsigned short *)&g_net_abort) = 1;
        }
        conn = npsq_find_conn_by_id(*(int *)data);
        if (conn != NULL)
            ((void (*)(NetConn *, NetConn *))conn->on_closed_cb)(conn, conn);
        break;
    case 0x203:
        if ((*(unsigned short *)&g_is_host) == 0) {
            if (data[0x64] != 1)
                return;
            g_packet_conns[0].active = 1;
            memcpy(g_packet_conns[0].addr.raw, data, 4);
        } else {
            if (npsq_persona_id == *(int *)data)
                return;
            net_enqueue_name_if_room((char *)(data + 4), *(unsigned int *)data);
        }
        break;
    default:
        break;
    }
}

/* NPS data callback (cdecl): payload of at most 250 bytes goes to the connection's handler, or to
   packet_dispatch_message with a NULL connection when the sender is unknown */
/* 0x518f40 */
void __cdecl npsq_on_game_data(int a0, int a1, int conn_id, int a3, unsigned char *data, int len)
{
    NetConn *conn;
    unsigned int n;

    (void)a0; (void)a1; (void)a3;
    conn = npsq_find_conn_by_id(conn_id);
    n = (unsigned short)len;
    if (n > 0xfa)
        return;
    if (conn != NULL)
        ((void (*)(NetConn *, unsigned char *, unsigned int))conn->dispatch_cb)(conn, data, n);
    else
        packet_dispatch_message(NULL, data, n);
}

/* status callback (cdecl): code 0 leaves the room, 1 leaves room and room server, 2 leaves the lobby */
/* 0x518fa0 */
void __cdecl npsq_on_status_event(int a0, int a1, unsigned int code)
{
    (void)a0; (void)a1;
    if (code == 0) {
        (&DAT_00853680)[4] = 0;
        return;
    }
    if (code == 1) {
        (&DAT_00853680)[4] = 0;
        (&DAT_00853680)[3] = 0;
        return;
    }
    if (code == 2)
        (&DAT_00853680)[2] = 0;
}
