/* seg040: network chat (frontend\chat.c): incoming/outgoing messages, pending and line lists,
   word wrap, scroll keys, input line editing and drawing. */
#include "nfs4.h"
#include <string.h>
#include <stdarg.h>

#define CHAT_PENDING      ((void **)&g_chat_pending_list)  /* list of incoming messages (pointer slot, slots.tsv) */
#define CHAT_LINES        ((void **)&g_chat_line_list)  /* list of displayed lines (cap 0x5a; pointer slot) */

/* one chat message / display line, 0x8c bytes (the unit of both lists) */
typedef struct ChatMsg {
    unsigned char flag;     /* 0xd on outgoing messages */
    unsigned char mask;     /* recipient bit mask (offline direct messages) */
    unsigned char pad[2];
    int type;               /* 0..4 (colors in chat_draw_line) */
    char sender[11];
    char text[0x79];
} ChatMsg;

typedef int (__cdecl *chat_send_room_fn)(char *text, unsigned int len);
typedef int (__cdecl *chat_send_users_fn)(int *targets, char *text, unsigned int len);
typedef int (__cdecl *chat_send_buddy_fn)(int target, char *text, unsigned int len);

/* host relays the packet to the other peers; messages for us (or broadcast) are queued */
/* 0x44f220 */
void chat_handle_incoming_packet(NetConn *sender, char *msg, unsigned int len)
{
    int i;

    if (g_is_host != 0 && g_d651c == 1) {
        for (i = g_d651c; i < g_packet_session_info.num_players; i++) {
            if (g_packet_peer_conns[i] != sender)
                packet_send(g_packet_peer_conns[i], msg, len);
        }
    }
    if (*(int *)(msg + 4) != 1 ||
        (unsigned int)(unsigned char)msg[1] == (1u << ((unsigned char)g_packet_session_info.local_slot & 0x1f))) {
        list_push(CHAT_PENDING, msg);
        g_dirty_8264da = 1;
    }
}

/* builds a message (type from kind: 1->0, 2->1, 3->2, else 3) and queues it. Called through a
   pointer: all args on the stack (arg 0, 1 and 3 unused), caller pops, registers preserved =
   Watcom variadic convention, so it is declared variadic: (int a, int b, char *sender, int d,
   char *text, unsigned int kind) */
/* 0x44f2d0 */
void chat_post_local_message(int a, ...)
{
    ChatMsg msg;
    va_list ap;
    char *sender, *text;
    unsigned int kind;

    va_start(ap, a);
    (void)va_arg(ap, int);
    sender = va_arg(ap, char *);
    (void)va_arg(ap, int);
    text = va_arg(ap, char *);
    kind = va_arg(ap, unsigned int);
    va_end(ap);
    memset(&msg, 0, sizeof(msg));   /* the original leaves flag/mask/padding uninitialised */
    if (kind < 2)
        msg.type = (kind == 1) ? 0 : 3;
    else if (kind < 3)
        msg.type = 1;
    else if (kind == 3)
        msg.type = 2;
    else
        msg.type = 3;
    strncpy(msg.sender, sender, 10);
    msg.sender[10] = 0;
    strncpy(msg.text, text, 0x77);
    msg.text[0x77] = 0;
    list_push(CHAT_PENDING, &msg);
    g_dirty_8264da = 1;
}

/* queues a type-4 message from "System" (the string at 0x5933dd). All args on the stack, caller
   pops (Watcom variadic convention): (int a, char *text) */
/* 0x44f370 */
void chat_post_system_notice(int a, ...)
{
    ChatMsg msg;
    va_list ap;
    char *text;

    va_start(ap, a);
    text = va_arg(ap, char *);
    va_end(ap);
    memset(&msg, 0, sizeof(msg));
    msg.type = 4;
    strcpy(msg.sender, &DAT_005933dd);
    strncpy(msg.text, text, 0x77);
    msg.text[0x77] = 0;
    list_push(CHAT_PENDING, &msg);
    g_dirty_8264da = 1;
}

/* creates the pending list and the line list (cap 0x5a x 0x8c bytes, draw callback chat_draw_line) */
/* 0x44f3e0 */
void chat_init_lists(void)
{
    int desc[PSIZE(ListDesc) / 4];      /* list descriptor (ListDesc, ptr64.tsv): its block on x86-64 (spec R09b) */
    char *name;
    int ok;

    memset(desc, 0, PSIZE(ListDesc));
    desc[6] = 1;
    desc[4] = 0x8c;
    desc[5] = 0x5a;
    ok = list_create(CHAT_PENDING, desc);
    if (ok == 0) {
        if (strrchr(&DAT_005933e4, '\\') == NULL)
            name = &DAT_00593410;
        else
            name = strrchr(&DAT_005933fa, '\\') + 1;
        fatal_error(&DAT_00593426, 0x12, name, 0xcc);
    }
    desc[6] = 0;
    *(void **)PSLOT(ListDesc, desc, 0x8) = (void *)chat_draw_line;   /* descriptor +0x08: iterate callback */
    ok = list_create(CHAT_LINES, desc);
    if (ok == 0) {
        if (strrchr(&DAT_00593435, '\\') == NULL)
            name = &DAT_00593461;
        else
            name = strrchr(&DAT_0059344b, '\\') + 1;
        fatal_error(&DAT_00593477, 0x13, name, 0xd1);
    }
    g_chat_follow_bottom = 1;
    g_chat_scroll_pos = 0;
}

/* 0x44f4e0 */
void chat_destroy_lists(void)
{
    list_destroy(CHAT_PENDING);
    list_destroy(CHAT_LINES);
}

/* 0x44f500 */
void chat_clear_lists(void)
{
    list_clear(CHAT_PENDING);
    list_clear(CHAT_LINES);
    g_chat_scroll_pos = 0;
    g_chat_follow_bottom = 1;
}

/* sends a chat message (kind 0 room, 1 users, 2 buddy) over NPS (net mode 2) or directly by
   packet_send, then shows it locally. Online kind 0 returns without echoing. */
/* 0x44f530 */
void chat_send_message(unsigned int kind, char *text, int *targets)
{
    ChatMsg msg;
    int i;

    memset(&msg, 0, sizeof(msg));   /* the original leaves mask/padding uninitialised (mask only in offline mode) */
    msg.flag = 0x0d;
    if (strlen(text) > 0x77)
        text[0x78] = 0;
    if (g_d651c == 2) {
        if (kind == 0) {
            ((chat_send_room_fn)p_SendChatToRoom)(text, strlen(text) + 1);
            return;
        }
        if (kind == 1) {
            if (targets[0] == 0)
                return;
            ((chat_send_users_fn)p_SendChatToUsersInRoom)(targets, text, strlen(text) + 1);
        } else if (kind == 2) {
            if (targets[0] == 0)
                return;
            ((chat_send_buddy_fn)p_SendChatToBuddy)(targets[0], text, strlen(text) + 1);
        }
        msg.type = kind;
        strcpy(msg.text, text);
        strcpy(msg.sender, (&g_gamename));
    } else {
        if (kind == 2)
            return;
        msg.mask = 0;
        if (kind == 1) {
            if (targets == NULL)
                return;
            for (i = 0; i < 0xb && targets[i] != -1; i++)
                msg.mask |= (unsigned char)(1 << (targets[i] & 0x1f));
        }
        msg.type = kind;
        strcpy(msg.text, text);
        strcpy(msg.sender, (&g_gamename));
        packet_send(NULL, (char *)&msg, 0x8c);
    }
    chat_add_message((int *)&msg);
    g_chat_follow_bottom = 1;
}

/* shows a type-3 line with sender "----------" locally */
/* 0x44f750 */
void chat_add_system_message(char *text)
{
    ChatMsg msg;

    memset(&msg, 0, sizeof(msg));
    msg.flag = 0x0d;
    if (text != NULL) {
        msg.type = 3;
        strncpy(msg.text, text, 0x78);
        msg.text[0x78] = 0;
        strcpy(msg.sender, &DAT_00593486);
        chat_add_message((int *)&msg);
        g_chat_follow_bottom = 1;
    }
}

/* edits the input buffer (backspace/Del, printable up to 0x6a chars, Enter sends); returns 0 when the key
   is not ours, else 2 */
/* 0x44f7d0 */
int chat_edit_input_key(unsigned int key, char *buf)
{
    int len;

    if (chatpnl_hit_test_window() == 0 && (g_fe_last_ascii == 0xd || g_fe_last_ascii == 0x1b))
        return 0;
    if (key == 8 || key == 0x5300) {
        len = strlen(buf);
        if (len != 0)
            buf[len - 1] = 0;
        return 2;
    }
    if (key == 0xd) {
        if (g_gl_dblclick != 0)
            return 0;
        chatpnl_send_input_chat();
        return 2;
    }
    if (key == 0x1b)
        return 2;
    chat_handle_scroll_key(key);
    if (ui_char_allowed_for_filter(key, 5) != 0) {
        len = strlen(buf);
        if (len < 0x6a) {
            buf[len] = (char)key;
            buf[len + 1] = 0;
        }
    }
    return 2;
}

/* Home/Up/PgUp/End/Down/PgDn move the scroll position; clamps follow-bottom */
/* 0x44f8c0 */
void chat_handle_scroll_key(unsigned int key)
{
    int alt = g_fe_alt_render_mode;

    if (alt != 0)
        return;
    switch (key) {
    case 0x4700:
        g_chat_follow_bottom = alt;
        g_chat_scroll_pos = alt;
        break;
    case 0x4800:
        g_chat_scroll_pos = g_chat_scroll_pos - 1;
        g_chat_follow_bottom = alt;
        break;
    case 0x4900:
        g_chat_follow_bottom = alt;
        g_chat_scroll_pos = g_chat_scroll_pos - 9;
        break;
    case 0x4f00:
        g_chat_follow_bottom = 1;
        return;
    case 0x5000:
        g_chat_scroll_pos = g_chat_scroll_pos + 1;
        g_chat_follow_bottom = alt;
        break;
    case 0x5100:
        g_chat_scroll_pos = g_chat_scroll_pos + 9;
        g_chat_follow_bottom = alt;
        break;
    default:
        if (g_chat_follow_bottom != 0)
            return;
        break;
    }
    if (list_count(CHAT_LINES) <= g_chat_scroll_pos + 9)
        g_chat_follow_bottom = 1;
}

/* drains the pending list into the line list, clamps the scroll position, draws the scroll
   arrows and the visible lines at panel position (x, y) */
/* 0x44f9b0 */
void chat_update(int x, int y)
{
    int msg[35];
    int last;

    while (list_pop(CHAT_PENDING, NULL, msg) != 0)
        chat_add_message(msg);
    DAT_00676160 = x;
    DAT_00676164 = y;
    last = list_count(CHAT_LINES) - 9;
    if (last < 0) {
        g_chat_scroll_pos = 0;
    } else if (g_chat_follow_bottom == 0) {
        if (g_chat_scroll_pos < 0)
            g_chat_scroll_pos = g_chat_follow_bottom;
        else if (g_chat_scroll_pos > last)
            g_chat_scroll_pos = last;
    } else {
        g_chat_scroll_pos = last;
    }
    if (g_fe_alt_render_mode == 0)
        chatpnl_draw_scroll_arrows(1, g_chat_scroll_pos > 0, g_chat_scroll_pos < last);
    list_iterate(CHAT_LINES, 0, NULL, 0);
}

/* draws the input text (scrolled left until it fits) and the blinking cursor */
/* 0x44faa0 */
void chat_draw_input_line(char *text, int x, int y)
{
    int start = 0;
    int maxw;

    y -= 2;
    if (text == NULL)
        return;
    maxw = chatpnl_get_window_width() - 0xc;
    if (*text != 0) {
        while ((short)fe_text_width(text + start, 0) > maxw)
            start++;
    }
    fe_draw_text_aligned((unsigned char *)(text + start), x, y, 0x12, 0, 0xffffffff);
    if (chatpnl_hit_test_window() != 0) {
        if (*text != 0)
            x += (short)fe_text_width(text + start, 0);
        g_chat_cursor_blink = (g_chat_cursor_blink + 1) % 0x1e;
        if (g_chat_cursor_blink < 0xf)
            fe_draw_text_aligned((unsigned char *)&DAT_00593491, x, y, 0, 0, 0xffffffff);
    }
}

/* list callback: draws line number `line` if it is inside the visible window; returns 0 once
   past it, 1 otherwise */
/* 0x44fb80 */
int chat_draw_line(void *msg, int line)
{
    ChatMsg *m = msg;
    unsigned int col_sender, col_text;

    if (line < g_chat_scroll_pos)
        return 1;
    if (g_chat_scroll_pos + 9 <= line)
        return 0;
    switch (m->type) {
    case 1:
    case 2:
        col_sender = 0xff73c8ff;
        col_text = 0xff00fada;
        break;
    case 3:
        col_sender = 0xff908080;
        col_text = 0xff908080;
        break;
    case 4:
        col_sender = 0xffc00000;
        col_text = 0xffc00000;
        break;
    default:
        col_sender = 0xff73c8ff;
        col_text = 0xff3c9bf0;
        break;
    }
    if (m->sender[0] != 0)
        fe_draw_text_truncated(m->sender, DAT_00676160 + 2, DAT_00676164, 0, 3, col_sender, 0x5a);
    fe_draw_text_aligned((unsigned char *)m->text, DAT_00676160 + 0x5c, DAT_00676164, 0x12, 0, col_text);
    DAT_00676164 = DAT_00676164 + 0xd;
    return 1;
}

/* adds a message to the line list, word-wrapping its text (split at a space within 7 chars of the
   cut, continuation lines have an empty sender). Original quirk kept: the first cut tries len-1,
   so a wrapped message always ends with a line holding the last character. */
/* 0x44fc80 */
void chat_add_message(int *msg)
{
    ChatMsg out;
    struct { char b[0x78]; int *msgp; } w;   /* the original spills msg right after the buffer */
    char *buf = w.b;
    int len, start, end, i;
    char saved;

    if (chat_text_fits_width((char *)msg + 0x13) != 0) {
        if (g_chat_follow_bottom == 0 && list_count(CHAT_LINES) == 0x5a)
            g_chat_scroll_pos = g_chat_scroll_pos - 1;
        list_push(CHAT_LINES, msg);
        return;
    }
    memset(&out, 0, sizeof(out));   /* the original leaves flag/mask/padding uninitialised */
    out.type = msg[1];
    strcpy(out.sender, (char *)(msg + 2));
    w.msgp = msg;
    /* a 0x78-char text leaves buf unterminated: strlen then runs into the spilled msg pointer bytes (reproduced) */
    strncpy(buf, (char *)msg + 0x13, 0x78);
    len = strlen(buf);
    start = 0;
    end = len - 1;
    for (;;) {
        saved = buf[end];
        buf[end] = 0;
        if (chat_text_fits_width(buf + start) == 0) {
            buf[end] = saved;
            end--;
            continue;
        }
        if (end != len) {
            for (i = end; end - 7 < i; i--) {
                if (buf[i] == ' ') {
                    buf[end] = saved;
                    i++;
                    end = i;
                    saved = buf[end];
                    buf[end] = 0;
                    break;
                }
            }
        }
        if (g_chat_follow_bottom == 0 && list_count(CHAT_LINES) == 0x5a)
            g_chat_scroll_pos = g_chat_scroll_pos - 1;
        strcpy(out.text, buf + start);
        list_push(CHAT_LINES, &out);
        out.sender[0] = 0;
        if (end == len)
            return;
        buf[end] = saved;
        start = end;
        end = len;
    }
}

/* 1 if the text is empty or its width fits the chat window minus 0x5e */
/* 0x44fe60 */
int chat_text_fits_width(char *text)
{
    int maxw;
    int width;

    if (text == NULL || *text == 0)
        return 1;
    fe_text_select_font(0);
    maxw = chatpnl_get_window_width() - 0x5e;
    width = (short)fe_text_width(text, 0);
    return width <= maxw ? 1 : 0;
}
