/* seg311: TCP transport provider of the network library (bound sockets, connect/accept, message framing,
   send queue, select loop of the listener thread, provider registration). */
#include "nfs4.h"
#include <string.h>
#include "plat_win32.h"

/* ---- layouts (raw offsets of the original objects) ---- */
#define FLD(T, p, off)   (*(T *)((char *)(p) + (off)))

/* per-connection TCP state (conn+0x14): 'TCPDATA' allocation, size = max message + 0xe */
typedef struct TcpData {
    int owned;                      /* 0x0 1 = allocated by tcp_connect (freed by tcp_connect/tcp_disconnect) */
    unsigned short max_len;         /* 0x4 largest accepted message (MTU - 2, or 0x400) */
    unsigned short pending;         /* 0x6 bytes of the send buffer not yet sent */
    char *pend_ptr;                 /* 0x8 next byte to send */
    unsigned short wire_len;        /* 0xc big-endian length prefix of the message in 'data' */
    char data[2];                   /* 0xe message body */
} TcpData;

/* listener object (size 0x4c, 'socket' allocation) */
typedef struct TcpListener {
    int port;                       /* 0x00 */
    int thread[PSIZE(ThreadRec) / 4]; /* 0x04 thread record filled by thread_create_ex (ThreadRec, R09b) */
    int listen_sock;                /* 0x18 */
    int accepted;                   /* 0x1c accepted socket not yet claimed by a connection (-1 none) */
    unsigned char addr[0x14];       /* 0x20 address of the accepted peer */
    int deadline;                   /* 0x34 tick after which an unclaimed accepted socket is closed */
    void *pending_conn;             /* 0x38 connection currently doing a nonblocking connect */
    void *sess;                     /* 0x3c session object */
    void (*recv_cb)(void *, void *);   /* 0x40 called for every received message */
    void (*idle_cb)(void *);        /* 0x44 called when a connection has nothing to send */
    unsigned short pad48;           /* 0x48 */
    unsigned char stop;             /* 0x4a ask the thread to leave */
    unsigned char running;          /* 0x4b thread is running */
} TcpListener;

/* winsock fd_set and the select context built on the thread stack (esp+0). The sockets are winsock's SOCKET
   (UINT_PTR): 4 bytes on i686, 8 on x86-64, where the platform layer hands the set to winsock as it is (spec R09b) */
typedef struct TcpFdSet {
    unsigned int count;
    uintptr_t fds[64];
} TcpFdSet;
typedef struct TcpSel {
    TcpListener *l;                 /* 0x000 */
    TcpFdSet rd;                    /* 0x004 */
    TcpFdSet wr;                    /* 0x108 */
    TcpFdSet ex;                    /* 0x20c */
    int nconn;                      /* 0x310 */
    void *conns[68];                /* 0x314 */
} TcpSel;

/* connection fields (NetConn; the pointers by PSLOT, spec R09b) */
#define C_SOCK(c)       FLD(int, c, 0x4c)
#define C_ACTIVE(c)     FLD(int, c, 0x28)
#define C_TD(c)         (*(TcpData **)PSLOT(NetConn, c, 0x14))
#define C_PROVREF(c)    (*(void **)PSLOT(NetConn, c, 0x50))
#define C_PROV(c)       (*(int **)PSLOT(NetConn, c, 0x8))
typedef int (*ConnCancelFn)(void *);
typedef void (*ConnClosedFn)(void *);
typedef int (*SessAcceptFn)(void *, void *);
#define C_CANCEL(c)     (*(ConnCancelFn *)PSLOT(NetConn, c, 0x18))
#define C_CLOSED(c)     (*(ConnClosedFn *)PSLOT(NetConn, c, 0x1c))
/* the transport session (seg126 NET_SESS) and the provider entry (DAT_005c5890) are in the data block: their
   pointer words at their place in the mirror (PSLOT_DATA) */
#define S_PTR(T, s, o)  (*(T *)PSLOT_DATA((char *)(s) + (o)))
#define C_ADDR(c)       ((char *)(c) + 0x38)

/* ---- game globals ---- */
#define g_local_ip_buf  ((char *)&DAT_00a11e40)
#define TAG_TCPDATA     ((char *)&DAT_005aa2b0)
#define TAG_SOCKET      ((char *)&DAT_005aa2b8)
#define TCP_PROVIDER    ((void *)&DAT_005c582c)          /* connection provider table */
#define TCP_SESS_PROV   NFS4_BLK(DAT_005c5890)           /* session provider table (name, GUID, vtable) */
#define TCP_SESS_VTBL   ((void *)&DAT_005c5844)

/* ---- Win32 imports through the game's IAT and the winsock thunks of the exe (WSOCK32 by ordinal) ---- */
typedef unsigned int (__stdcall *GetTickCount_fn)(void);
typedef int (__stdcall *GetSystemMetrics_fn)(int);

/* the game's bcopy(src, dst, n) (watcall; the generated header has no usable prototype) */
void bcopy(const void *src, void *dst, unsigned int n);

/* the SDL build: the sockets of the platform layer, with winsock's shape (plat_net.h, spec R03b T03) */
#include "plat_net.h"
#define ws_gethostbyname sdln_gethostbyname
#define ws_inet_addr     sdln_inet_addr
#define ws_ntohs         sdln_ntohs
#define ws_listen        sdln_listen
#define ws_shutdown      sdln_shutdown
#define ws_connect       sdln_connect
#define ws_accept        sdln_accept
#define ws_FDIsSet       sdln___WSAFDIsSet
#define ws_send          sdln_send
#define ws_WSAGetLastError sdln_WSAGetLastError
#define ws_recv          sdln_recv
#define ws_ioctlsocket   sdln_ioctlsocket
#define ws_select        sdln_select
#define ws_getsockname   sdln_getsockname
#define ws_bind          sdln_bind
#define ws_htons         sdln_htons
#define ws_setsockopt    sdln_setsockopt
#define ws_inet_ntoa     sdln_inet_ntoa
#define ws_WSACleanup    sdln_WSACleanup
#define ws_closesocket   sdln_closesocket
#define ws_socket        sdln_socket
#define ws_WSAStartup    sdln_WSAStartup
#define NET_PRESENT()    sdln_network_present()

/* winsock's hostent (h_name, h_aliases, h_addrtype, h_length, h_addr_list): h_length at +0xa and h_addr_list at
   +0xc on i686; on x86-64 the pointers have their natural size, as winsock gives it (spec R09b) */
typedef struct TcpHostent {
    char *h_name;
    char **h_aliases;
    short h_addrtype;
    short h_length;
    char **h_addr_list;
} TcpHostent;

/* The original's WSAStartup goes into the WSADATA of the block (0x9ed410, 0x190 bytes): its iMaxUdpDg (+0x188) is
   g_tcp_mtu. Win64's WSADATA has another layout (iMaxSockets, iMaxUdpDg and lpVendorInfo before the strings, 0x198
   bytes, spec R09b): the call fills a local one and its iMaxUdpDg goes to g_tcp_mtu, where the i686 one has it */
/* winsock's WSADATA on Win64 (spec R09b): iMaxSockets, iMaxUdpDg and lpVendorInfo come before the strings (0x198
   bytes; the i686 one has them after, at +0x186) */
typedef struct WsaData64 {
    unsigned short version;
    unsigned short high_version;
    unsigned short max_sockets;
    unsigned short max_udp_dg;
    char *vendor_info;
    char description[257];
    char system_status[129];
} WsaData64;
static int tcp_wsa_startup(unsigned short version)
{
    WsaData64 wd;
    int r;

    r = sdln_WSAStartup(version, &wd);
    if (r == 0)
        g_tcp_mtu = wd.max_udp_dg;
    return r;
}
#define TCP_WSA_STARTUP(v) tcp_wsa_startup(v)

#define WSAEWOULDBLOCK_ 0x2733

/* library callees with extra register parameters (elist_foreach: ctx in EBX; layer_notify_recv: (conn, msg, len);
   netconn_open: 4 register + 1 stack argument); the prototypes come from names.tsv, these only cast the types */
#define elist_foreach3(l, fn, ctx)  elist_foreach((l), (void *)(fn), (void *)(ctx))
#define layer_notify_recv3(c, m, n) layer_notify_recv((c), (char *)(m), (int)(n))
#define netconn_open5(c, p, a, b, e) netconn_open((NetConn *)(c), (void *)(p), (void *)(a), (int)(b), (int)(e))

/* tcp_create_bound_socket: socket(AF_INET, SOCK_STREAM, 0) bound to INADDR_ANY:port; -1 on failure */
/* 0x5584d0 */
int tcp_create_bound_socket(unsigned int port)
{
    int s;
    unsigned char sa[16];

    s = ws_socket(2, 1, 0);
    if (s == -1)
        return -1;
    memclear(sa, 0x10);
    *(unsigned short *)sa = 2;
    *(unsigned short *)(sa + 2) = ws_htons((unsigned short)port);
    if (ws_bind(s, sa, 0x10) != 0) {
        ws_closesocket(s);
        return -1;
    }
    return s;
}

/* tcp_set_socket_options: nonblocking, SO_KEEPALIVE, TCP_NODELAY */
/* 0x558550 */
void tcp_set_socket_options(int sock)
{
    unsigned int one;

    one = 1;
    ws_ioctlsocket(sock, 0x8004667e, &one);
    one = 1;
    ws_setsockopt(sock, 0xffff, 8, &one, 4);
    one = 1;
    ws_setsockopt(sock, 6, 1, &one, 4);
}

/* tcp_collect_conn_sockets: elist_foreach callback; adds the socket of a TCP connection (not the one being
   connected) to the select sets of the listener thread context. Always returns 1. */
/* 0x5585b0 */
int tcp_collect_conn_sockets(NetConn *node, void *vctx)
{
    TcpSel *ctx = (TcpSel *)vctx;
    TcpData *td;
    int idx;

    if (*C_PROV(node) == 1 && C_SOCK(node) != -1 && (void *)node != ctx->l->pending_conn) {
        idx = ctx->nconn;
        td = C_TD(node);
        ctx->nconn = idx + 1;
        ctx->conns[idx] = node;
        if (ctx->rd.count < 0x40)
            ctx->rd.fds[ctx->rd.count++] = C_SOCK(node);
        if (ctx->ex.count < 0x40)
            ctx->ex.fds[ctx->ex.count++] = C_SOCK(node);
        if (td->pending != 0 && ctx->wr.count < 0x40)
            ctx->wr.fds[ctx->wr.count++] = C_SOCK(node);
    }
    return 1;
}

/* tcp_recv_message: peek the 2-byte big-endian length, then the whole message; hand it to the layers.
   Returns 1 if the connection must be dropped. */
/* 0x558680 */
int tcp_recv_message(void *lv, NetConn *conn)
{
    TcpListener *l = (TcpListener *)lv;
    TcpData *td;
    unsigned char buf[0x404];
    int ret, n, want;
    unsigned int len;

    td = C_TD(conn);
    CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    ret = 0;
    n = ws_recv(C_SOCK(conn), buf, 2, 2);
    if (n == 0) {
        ret = 1;
        goto done;
    }
    if (n == -1 && ws_WSAGetLastError() != WSAEWOULDBLOCK_) {
        ret = 1;
        goto done;
    }
    if (n >= 2) {
        len = ((unsigned int)buf[0] << 8) | buf[1];
        if ((int)len > (int)td->max_len) {
            ret = 1;
            goto done;
        }
        want = (int)len + 2;
        n = ws_recv(C_SOCK(conn), buf, want, 2);
        if (n == want) {
            if (l->recv_cb != 0)
                l->recv_cb(C_PROVREF(conn), C_ADDR(conn));
            if (layer_notify_recv3(conn, buf + 2, len) != 0)
                n = ws_recv(C_SOCK(conn), buf, (int)len + 2, 0);
        }
        if (n == 0 || (n == -1 && ws_WSAGetLastError() != WSAEWOULDBLOCK_))
            ret = 1;
    }
done:
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    return ret;
}

/* tcp_flush_send_queue: send what is left of the pending message; with nothing pending call the idle
   callback. Returns 1 if the connection must be dropped. */
/* 0x5587b0 */
int tcp_flush_send_queue(void *lv, NetConn *conn)
{
    TcpListener *l = (TcpListener *)lv;
    TcpData *td;
    int ret, n, err;

    td = C_TD(conn);
    ret = 0;
    if (td->pending != 0) {
        CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        n = ws_send(C_SOCK(conn), td->pend_ptr, td->pending, 0);
        if (n == -1) {
            err = ws_WSAGetLastError();
            if (err != 0x2747 && err != WSAEWOULDBLOCK_) {
                ret = 1;
                td->pending = 0;
            }
        } else if (n > 0) {
            td->pending = (unsigned short)(td->pending - n);
            td->pend_ptr += n;
        }
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        return ret;
    }
    if (l->idle_cb == 0)
        return 0;
    l->idle_cb(l->sess);
    return 0;
}

/* tcp_handle_except_fd: a socket in the exception set always drops its connection */
/* 0x558860 */
int tcp_handle_except_fd(void)
{
    return 1;
}

/* tcp_drop_connection: close the socket, move the connection from the active to the free list and tell its owner */
/* 0x558870 */
void tcp_drop_connection(NetConn *conn)
{
    ws_closesocket(C_SOCK(conn));
    C_SOCK(conn) = -1;
    if (elist_remove((&g_conn_list_open), (int *)conn) == 0)
        return;
    C_ACTIVE(conn) = 0;
    C_CLOSED(conn)(conn);
    elist_push_front((&g_conn_list_closing), (int *)conn);
}

/* tcp_listener_thread: thread body; select() over the listen socket, the connection being established and all
   TCP connections; accepts, receives, sends and drops until l->stop is set */
/* 0x5588c0 */
void tcp_listener_thread(void *lv)
{
    TcpListener *l = (TcpListener *)lv;
    TcpSel ctx;
    struct { int sec; int usec; } tv;
    unsigned char addr[16];
    int addrlen;
    SessAcceptFn sess_cb;
    NetConn *pend, *conn;
    int i, esi;

    l->running = 1;
    if (l->stop != 0)
        goto out;
    for (;;) {
        /* an accepted socket nobody claimed: ask the session, close it when refused or too old */
        sess_cb = l->sess ? S_PTR(SessAcceptFn, l->sess, 0x14) : 0;
        if (l->accepted != -1) {
            if (sess_cb != 0 && sess_cb(l->sess, l->addr) == 0) {
                ws_closesocket(l->accepted);
                l->accepted = -1;
            } else if (g_ticks > l->deadline) {
                ws_closesocket(l->accepted);
                l->accepted = -1;
            }
        }
        ctx.l = l;
        ctx.rd.count = 0;
        ctx.wr.count = 0;
        ctx.ex.count = 0;
        ctx.nconn = 0;
        if (l->accepted == -1) {
            ctx.rd.count = 1;
            ctx.rd.fds[0] = l->listen_sock;
        } else {
            thread_sleep(1);
        }
        if (l->pending_conn != 0) {
            if (ctx.wr.count < 0x40)
                ctx.wr.fds[ctx.wr.count++] = C_SOCK(l->pending_conn);
            if (ctx.ex.count < 0x40)
                ctx.ex.fds[ctx.ex.count++] = C_SOCK(l->pending_conn);
        }
        elist_foreach3((&g_conn_list_open), (void *)(uintptr_t)tcp_collect_conn_sockets, &ctx);
        CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        tv.sec = 0;
        tv.usec = 0x61a8;
        if (ws_select(0, &ctx.rd, &ctx.wr, &ctx.ex, &tv) != -1) {
            if (ws_FDIsSet(l->listen_sock, &ctx.rd)) {
                addrlen = 0x10;
                l->accepted = ws_accept(l->listen_sock, addr, &addrlen);
                if (l->accepted == -1) {
                    l->stop = 1;
                } else {
                    *(unsigned short *)addr = 0;
                    bcopy(addr, l->addr, addrlen);
                    tcp_set_socket_options(l->accepted);
                    l->deadline = g_ticks + (g_timer_rate_hz << 2);
                }
            }
            pend = (NetConn *)l->pending_conn;
            if (pend != 0) {
                if (ws_FDIsSet(C_SOCK(pend), &ctx.ex)) {
                    C_ACTIVE(pend) = 0;
                    l->pending_conn = 0;
                } else if (ws_FDIsSet(C_SOCK(pend), &ctx.wr)) {
                    C_ACTIVE(pend) = 1;
                    l->pending_conn = 0;
                }
            }
            for (i = 0; i < ctx.nconn; i++) {
                esi = 0;
                conn = (NetConn *)ctx.conns[i];
                if (C_SOCK(conn) != -1 && (void *)conn != (void *)pend) {
                    if (ws_FDIsSet(C_SOCK(conn), &ctx.rd))
                        esi = tcp_recv_message(l, conn);
                    if (ws_FDIsSet(C_SOCK(ctx.conns[i]), &ctx.wr))
                        esi |= tcp_flush_send_queue(l, conn);
                    if (ws_FDIsSet(C_SOCK(ctx.conns[i]), &ctx.ex))
                        esi |= tcp_handle_except_fd();
                }
                if (esi != 0 && ctx.conns[i] != 0)
                    tcp_drop_connection((NetConn *)ctx.conns[i]);
            }
        }
        if (l->stop != 0)
            break;
    }
out:
    l->running = 0;
}

/* tcp_connect: provider connect; allocates the 'TCPDATA' state, then either waits for an accepted socket from the
   listener (no destination address) or connects nonblocking (listener thread flags success in conn+0x28).
   Returns conn+0x28 (1 = connected); with conn == NULL returns maxlen + 0xe. */
/* 0x558c40 */
int tcp_connect(NetConn *conn, int unused_edx, int maxlen)
{
    TcpData *td;
    TcpListener *l;
    unsigned int deadline;
    int esi, s, err;
    int size;

    (void)unused_edx;
    size = maxlen + (int)offsetof(TcpData, data);
    if (conn == 0)
        return size;
    td = C_TD(conn);
    if (td == 0)
        td = (TcpData *)mem_alloc(TAG_TCPDATA, size, g_heap_default_flags);
    td->owned = (C_TD(conn) == 0);
    td->pending = 0;
    td->pend_ptr = 0;
    td->max_len = g_tcp_mtu ? (unsigned short)(g_tcp_mtu - 2) : 0x400;
    l = (TcpListener *)S_PTR(void *, C_PROVREF(conn), 0x10);
    C_ACTIVE(conn) = 0;
    C_TD(conn) = td;
    esi = (FLD(unsigned short, conn, 0x38) == 0);   /* no destination address: wait for an incoming connection */
    if (esi) {
        while (l->accepted == -1) {
            if (thread_is_current(0) == 0) {
                thread_sleep(0);
            } else if (timer_dispatch(0) < 0) {
                break;
            }
            if (C_CANCEL(conn)(conn) != 0)
                break;
            thread_sleep(1000 / g_timer_rate_hz);
        }
    }
    if (l->accepted == -1)
        goto connect_phase;
    if (!esi) {
        if (ntrans_prov_vcall_40(C_PROVREF(conn), C_ADDR(conn), l->addr) == 0)
            goto connect_phase;
    }
    /* take over the accepted socket */
    CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    C_SOCK(conn) = l->accepted;
    memcpy(C_ADDR(conn), l->addr, 0x14);
    C_ACTIVE(conn) = 1;
    l->accepted = -1;
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    goto finish;

connect_phase:
    if (esi)
        goto finish;
    l->pending_conn = conn;
    if (conn == 0)
        goto finish;
loop_top:
    if (esi)
        goto finish;
    if (thread_is_current(0)) {
        if (timer_dispatch(0) < 0)
            goto aborted;
    } else {
        thread_sleep(0);
    }
    if (C_CANCEL(conn)(conn) != 0)
        goto aborted;
    s = tcp_create_bound_socket(0);
    deadline = TICKS_IAT() + 1000;
    if (s == -1) {
        esi = 1;
        if (l->pending_conn != 0)
            goto loop_top;
        goto finish;
    }
    tcp_set_socket_options(s);
    ws_connect(s, C_ADDR(conn), 0x10);
    err = ws_WSAGetLastError();
    if (err == WSAEWOULDBLOCK_) {
        C_SOCK(conn) = s;
        if (l->pending_conn != 0) {
wait_top:
            if (deadline <= TICKS_IAT())
                goto attempt_done;
            if (thread_is_current(0)) {
                if (timer_dispatch(0) < 0)
                    goto wait_abort;
            } else {
                thread_sleep(0);
            }
            if (C_CANCEL(conn)(conn) == 0) {
                thread_sleep(1000 / g_timer_rate_hz);
                goto wait_check;
            }
wait_abort:
            esi = 1;
            l->pending_conn = 0;
            C_ACTIVE(conn) = 0;
wait_check:
            if (l->pending_conn != 0)
                goto wait_top;
        }
        goto attempt_done;
    }
    if (err != 0) {
        /* fatal winsock errors end the attempt */
        if (err == 0x271e || err == 0x2726 || (err >= 0x273f && err <= 0x2743) || err == 0x2748 ||
            err == 0x274d || err == 0x2750 || err == 0x2751) {
            esi = 1;
            l->pending_conn = 0;
            C_ACTIVE(conn) = 0;
        }
    }
attempt_done:
    if (C_ACTIVE(conn) != 0)
        goto check_pending;
    ws_closesocket(s);
    if (l->pending_conn != 0)
        goto loop_top;
    goto finish;
aborted:
    esi = 1;
    l->pending_conn = 0;
    C_ACTIVE(conn) = 0;
check_pending:
    if (l->pending_conn != 0)
        goto loop_top;

finish:
    if (C_ACTIVE(conn) == 0 && td->owned != 0) {
        C_TD(conn) = 0;
        mem_free(td);
        return C_ACTIVE(conn);
    }
    if (C_ACTIVE(conn) == 0)
        return 0;
    elist_push_front((&g_conn_list_open), (int *)conn);
    return C_ACTIVE(conn);
}

/* tcp_send_message: frame (2-byte big-endian length) and send one message; the queue must be empty.
   Returns 0 if busy or the socket would block (message dropped), else 1. */
/* 0x558ff0 */
int tcp_send_message(void *conn, void *data, unsigned int len)
{
    TcpData *td;
    unsigned int n;
    int r, err;

    td = C_TD(conn);
    n = len & 0xffffff;
    if (td->pending != 0)
        return 0;
    CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    td->wire_len = (unsigned short)(((n & 0xff) << 8) | ((n >> 8) & 0xff));
    bcopy(data, td->data, n);
    td->pend_ptr = (char *)&td->wire_len;
    n += 2;
    td->pending = (unsigned short)n;
    r = ws_send(C_SOCK(conn), td->pend_ptr, (unsigned short)n, 0);
    if (r == -1) {
        err = ws_WSAGetLastError();
        if (err == 0x2747 || err == WSAEWOULDBLOCK_) {
            td->pending = 0;
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            return 0;
        }
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        return 1;
    }
    if (r > 0) {
        td->pend_ptr += r;
        td->pending = (unsigned short)(td->pending - r);
    }
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    return 1;
}

/* tcp_send_queue_empty: 1 if nothing is waiting to be sent */
/* 0x5590c0 */
int tcp_send_queue_empty(void *conn)
{
    return C_TD(conn)->pending == 0;
}

/* tcp_disconnect: shut the socket down, move the connection to the free list, release the TCPDATA */
/* 0x5590f0 */
int tcp_disconnect(NetConn *conn)
{
    TcpData *td;

    if (elist_remove((&g_conn_list_open), (int *)conn) != 0) {
        ws_shutdown(C_SOCK(conn), 2);
        thread_sleep(1);
        ws_closesocket(C_SOCK(conn));
        C_SOCK(conn) = -1;
        C_ACTIVE(conn) = 0;
        elist_push_front((&g_conn_list_closing), (int *)conn);
    }
    if (elist_remove((&g_conn_list_closing), (int *)conn) == 0)
        return 0;
    td = C_TD(conn);
    if (td->owned != 0) {
        mem_free(td);
        C_TD(conn) = 0;
    }
    return 1;
}

/* tcp_guid_equal: compare two 16-byte GUIDs */
/* 0x559170 */
int tcp_guid_equal(void *a, void *b)
{
    int i;

    if (*(unsigned int *)a != *(unsigned int *)b)
        return 0;
    if (FLD(unsigned short, a, 4) != FLD(unsigned short, b, 4))
        return 0;
    if (FLD(unsigned short, a, 6) != FLD(unsigned short, b, 6))
        return 0;
    for (i = 0; i < 8; i++)
        if (FLD(unsigned char, a, 8 + i) != FLD(unsigned char, b, 8 + i))
            return 0;
    return 1;
}

/* tcp_open_session: open a TCP session on a provider with this GUID (init the provider, create the listener,
   remember the local address, peer address and names). Returns 0 on failure. Stack args: names. */
/* 0x5591d0 */
int tcp_open_session(void *sess, void *addr, void *guid, int port, char *name, char *name2)
{
    void **prov;
    void *l;

    prov = S_PTR(void **, sess, 0xc);
    if (tcp_guid_equal(guid, (char *)prov + 4) == 0)
        return 0;
    netconn_init_lists();
    g_tcp_result = ((int (*)(void))S_PTR(void *, prov, 0x14))();
    if (g_tcp_result == 0)
        return 0;
    prov = S_PTR(void **, sess, 0xc);
    l = ((void *(*)(int, void *, int))S_PTR(void *, prov, 0x1c))(port, sess, 0);
    S_PTR(void *, sess, 0x10) = l;
    if (l == 0)
        return 0;
    prov = S_PTR(void **, sess, 0xc);
    ((int (*)(void *, void *))S_PTR(void *, prov, 0x44))(l, (char *)sess + 0x38);
    FLD(int, sess, 0xa4) = 1;
    S_PTR(void *, sess, 0x1c) = 0;   /* the hosted session body (seg424 BODY) */
    bcopy(addr, (char *)sess + 0x94, 0x10);
    strncpy((char *)sess + 0x4c, name, 0x33);
    strncpy((char *)sess + 0x80, name2, 0x13);
    return g_tcp_result;
}

/* tcp_close_session: destroy the listener and shut the provider down. Returns 1 if there was no listener,
   else what the provider shutdown returns. */
/* 0x559280 */
int tcp_close_session(void *sess)
{
    void *l;
    void **prov;

    l = S_PTR(void *, sess, 0x10);
    if (l == 0)
        return 1;
    if (FLD(int, sess, 0xa8) != 0)
        ntrans_sess_vcall_2c_checked(sess);
    prov = S_PTR(void **, sess, 0xc);
    ((int (*)(void *))S_PTR(void *, prov, 0x20))(l);
    FLD(int, sess, 0xa4) = 0;
    S_PTR(void *, sess, 0x10) = 0;
    prov = S_PTR(void **, sess, 0xc);
    return ((int (*)(void))S_PTR(void *, prov, 0x18))();
}

/* tcp_netconn_open: mark the connection as TCP (conn+0x2c = 1) and open it on the TCP connection provider */
/* 0x5592d0 */
int tcp_netconn_open(void *unused_eax, NetConn *conn, int a, int b)
{
    (void)unused_eax;
    if (conn != 0)
        FLD(unsigned short, conn, 0x2c) = 1;
    return netconn_open5(conn, TCP_PROVIDER, 0, a, b);
}

/* tcp_return_zero: provider slot that does nothing (callee pops two stack arguments) */
/* 0x5592f0 */
int tcp_return_zero(int a, int b, int c, int d, int e, int f)
{
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
    return 0;
}

/* tcp_startup: WSAStartup on first use, probe the local address, returns the usable message size (<= 0x400) */
/* 0x559300 */
int tcp_startup(void)
{
    int s, n;

    if (g_wsa_refs == 0) {
        if (TCP_WSA_STARTUP(0x101) != 0)
            return 0;
    }
    s = ws_socket(2, 1, 0);
    if (s != -1) {
        net_get_local_ip(g_local_ip_buf);
        ws_closesocket(s);
    }
    g_wsa_refs++;
    if (g_tcp_mtu != 0) {
        n = g_tcp_mtu - 2;
        if (n <= 0x400)
            return n;
    }
    return 0x400;
}

/* tcp_shutdown: WSACleanup when the last user leaves; 1 = ok */
/* 0x559380 */
int tcp_shutdown(void)
{
    int n;

    if (g_wsa_refs == 0)
        return 0;
    n = g_wsa_refs - 1;
    g_wsa_refs = n;
    if (n != 0)
        return 1;
    if (ws_WSACleanup() == 0)
        return 1;
    return 0;
}

/* tcp_listener_create: allocate the listener, bind (port 0 = any, then read the port back), listen(5) and start
   tcp_listener_thread; waits until the thread runs. Returns the listener or NULL. */
/* 0x5593b0 */
void *tcp_listener_create(int port, void *sess, void *cb)
{
    TcpListener *l;
    unsigned char sa[16];
    int salen;
    int ok;

    l = (TcpListener *)mem_alloc(TAG_SOCKET, sizeof(TcpListener), g_heap_default_flags);
    memclear(l, sizeof(TcpListener));
    l->accepted = -1;
    l->listen_sock = tcp_create_bound_socket(port);
    l->sess = sess;
    l->recv_cb = (void (*)(void *, void *))cb;
    ok = 0;
    if (port == 0) {
        salen = 0x10;
        if (ws_getsockname(l->listen_sock, sa, &salen) == 0)
            l->port = ws_ntohs(*(unsigned short *)(sa + 2)) & 0xffff;
    } else {
        l->port = port;
    }
    if (l->listen_sock != -1 && ws_listen(l->listen_sock, 5) == 0) {
        CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        port = thread_create_ex(tcp_listener_thread, l, 0, 2, -1, l->thread) != NULL;   /* the thread handle, only tested */
        CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        if (port != 0) {
            ok = 1;
            for (;;) {
                if (l->running != 0 || l->stop != 0) {
                    ok = l->running;
                    break;
                }
                if (thread_is_current(0) == 0)
                    thread_sleep(0);
                else
                    timer_dispatch(0);
                thread_sleep(1);
            }
        }
    }
    if (ok != 0)
        return l;
    tcp_listener_destroy(l);
    return 0;
}

/* tcp_listener_destroy: stop the thread, close the listen socket, free the listener. Returns 1. */
/* 0x559500 */
int tcp_listener_destroy(void *lv)
{
    TcpListener *l = (TcpListener *)lv;

    if (l->running != 0) {
        l->stop = 1;
        while (l->running != 0) {
            if (thread_is_current(0) == 0)
                thread_sleep(0);
            else
                timer_dispatch(0);
            thread_sleep(1);
        }
    }
    if (l->listen_sock != -1)
        ws_closesocket(l->listen_sock);
    mem_free(l);
    return 1;
}

/* tcp_get_listener_port */
/* 0x559570 */
int tcp_get_listener_port(void *l)
{
    return ((TcpListener *)l)->port;
}

/* tcp_resolve_host: dotted address or host name -> AF_INET address record (20 bytes); the port is `port`, or
   the ushort at *def_port when 0. Returns 1 if resolved. */
/* 0x559580 */
int tcp_resolve_host(unsigned short *def_port, char *name, int port, NetPeerAddr *out)
{
    unsigned char *o = (unsigned char *)out;
    unsigned int ip;
    int ok = 1;
    unsigned int len;
    TcpHostent *he;
    int n;
    unsigned short p;

    if (name == 0)
        return 0;
    len = strlen(name);
    if (len == 0)
        return 0;
    if (name[strlen(name) - 1] == '.')
        return 0;
    ip = ws_inet_addr(name);
    memclear(o, 0x14);
    *(unsigned short *)o = 2;
    if (ip == 0xffffffff) {
        he = ws_gethostbyname(name);
        if (he == 0) {
            ok = 0;
        } else {
            n = he->h_length;
            if ((unsigned int)n >= 4)
                n = 4;
            bcopy(he->h_addr_list[0], o + 4, n);
        }
    } else {
        *(unsigned int *)(o + 4) = ip;
    }
    if (ok) {
        if (port != 0)
            p = (unsigned short)port;
        else
            p = *def_port;
        *(unsigned short *)(o + 2) = ws_htons(p);
    }
    return ok;
}

/* tcp_format_address: dotted-quad text of the address and its port (host order). Returns 1. */
/* 0x559660 */
int tcp_format_address(void *unused_eax, NetPeerAddr *addr, char *str, unsigned int *port_out)
{
    char *s = ws_inet_ntoa(FLD(unsigned int, addr, 4));

    (void)unused_eax;
    strcpy(str, s);
    if (port_out != 0)
        *port_out = ws_ntohs(FLD(unsigned short, addr, 2)) & 0xffff;
    return 1;
}

/* tcp_address_equal: compare the 16 first bytes of two address records */
/* 0x5596d0 */
int tcp_address_equal(void *unused_eax, void *a, void *b)
{
    (void)unused_eax;
    return memcmp(a, b, 0x10) == 0;
}

/* tcp_get_local_address: local address of the listen socket into out; 1 = ok */
/* 0x559700 */
int tcp_get_local_address(void *l, void *out)
{
    int len = 0x14;

    if (ws_getsockname(((TcpListener *)l)->listen_sock, out, &len) == -1)
        return 0;
    return 1;
}

/* tcp_set_send_idle_callback */
/* 0x559740 */
int tcp_set_send_idle_callback(void *l, void *cb)
{
    ((TcpListener *)l)->idle_cb = (void (*)(void *))cb;
    return 1;
}

/* tcp_register_provider: if TCP/IP works (SM_NETWORK bit 0, WSAStartup, socket, local address) put the TCP
   provider in the provider list (once) and optionally set its name. Returns the provider GUID address or 0. */
/* 0x559750 */
void *tcp_register_provider(char *name)
{
    int s, i;

    if ((*(CRITICAL_SECTION * *)&g_thread_create_cs) == 0)
        (*(CRITICAL_SECTION * *)&g_thread_create_cs) = (CRITICAL_SECTION *)cs_create();
    if (g_tcp_registered == 0 && NET_PRESENT() != 0 &&
        TCP_WSA_STARTUP(0x101) == 0) {
        s = ws_socket(2, 1, 0);
        if (s != -1) {
            if (net_get_local_ip(g_local_ip_buf) != 0) {
                i = g_ntrans_provider_count;
                ((void **)&g_nt_ent)[i] = NFS4_BLK(DAT_005c5890);         /* pointer words (spec R09a); the entry by its block address (R09b) */
                ((void **)&g_ntrans_providers)[i] = (void *)&DAT_005c5844;
                g_tcp_registered = 1;
                g_ntrans_provider_count = i + 1;
                if (name != 0)
                    DAT_005c5890 = name;
            }
            ws_closesocket(s);
        }
        ws_WSACleanup();
    }
    if (g_tcp_registered == 0)
        return 0;
    return (void *)&DAT_005c5894;
}

/* plat_register_exit_handler: append fn to the exit handler table (max 0x20); 0 = ok, -1 = full */
/* 0x559830 */
int plat_register_exit_handler(void *fn)
{
    int n = g_exit_count;

    if (n >= 0x20)
        return -1;
    n++;
    (&g_exit_fns)[n] = fn;
    g_exit_count = n;
    return 0;
}

/* spec R06 T05: were assembly, in the table of the driver: return 1 and 0 */
/* 0x5590d0 */
int tcp_drv_ret1(void)
{
    return 1;
}

/* 0x5590e0 */
int tcp_drv_ret0(void)
{
    return 0;
}
