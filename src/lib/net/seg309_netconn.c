/* seg309: netconn, the connection layer on top of ntrans: connection open/close, the poll list (timer callback),
   the registration table that maps a peer address to a connection, and send/receive through the provider. */
#include "nfs4.h"
#include <string.h>
#include "plat_win32.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* ---- globals (unnamed in nfs4_globals.h) ---- */
#define NC_LIST_POLL ((int *)&g_conn_list_open)       /* connections with a polled provider */
#define NC_LIST_ALL  ((int *)&g_conn_list_closing)

/* registration table entry (0x20 bytes at 0x9ec390): connection, its transport session and its peer address */
typedef struct NcReg {
    DFIELD(NetConn *, conn);        /* in the data block (NC_REG): the pointers by DPTR (ptr64) */
    DFIELD(void *, sess);           /* pointer slot (spec R09a): the transport session */
    unsigned char addr[20];
    int pad;
} NcReg;
#define NC_REG       ((NcReg *)NFS4_BLK(DAT_009ec390))

/* transport session object (see seg308): +8 provider vtable, +0xc provider entry, +0x10 handle, +0xb0 registrations.
   The session (seg126 NET_SESS), the vtables and the provider entries are in the data block: their pointer words
   are read at their place in the mirror (PSLOT_DATA, spec R09b) */
#define S_VT(s)      (*(void ***)PSLOT_DATA((char *)(s) + 8))
#define S_PE(s)      (*(void ***)PSLOT_DATA((char *)(s) + 0xc))
#define S_H(s)       (*(void **)PSLOT_DATA((char *)(s) + 0x10))
#define S_NREG(s)    (*(int *)((char *)(s) + 0xb0))
#define VTW(vt, off) (*(void **)PSLOT_DATA((char *)(vt) + (off)))   /* word off of a vtable / provider entry */
#define C_CB(c)      (*(void **)PSLOT(NetConn, c, 0xc))  /* conn+0xc: callback stored by netconn_add_registration */

#define TIMER_POLL_ALL  ((void *)(uintptr_t)netconn_poll_all)

typedef int (*fn_conn)(NetConn *);
typedef int (*fn_send)(void *, void *, int, void *, int);              /* provider slot 0x50 (h, addr, type, buf, size) */
typedef int (*fn_recv)(void *, void *, unsigned char *, void *, int);  /* provider slot 0x54 (h, addr, &flag, buf, size) */
typedef int (*fn_deliver)(void *, void *, unsigned int, void *, int, int *); /* session slot 0x40 */
typedef int (*fn_reg)(void *, void *, int, int);                       /* provider slot 0x58 (h, addr, 0x3d, flag) */
typedef int (*fn_h)(void *);

/* run `timer_add_callback`/`timer_remove_callback` under the timer critical section */
static void poll_timer(int add)
{
    CS_ENTER((LPCRITICAL_SECTION)g_thread_create_cs);
    if (add)
        timer_add_callback(TIMER_POLL_ALL);
    else
        timer_remove_callback(TIMER_POLL_ALL);
    CS_LEAVE((LPCRITICAL_SECTION)g_thread_create_cs);
}

/* netconn_default_callback: default for the connection callbacks, returns 0 */
/* 0x557310 */
int netconn_default_callback(void)
{
    return 0;
}

/* netconn_shutdown: exit handler, closes every connection and destroys the lists */
/* 0x557320 */
void netconn_shutdown(void)
{
    if (g_nc_init == 0)
        return;
    netconn_close_all();
    elist_destroy_lock(NC_LIST_POLL);
    elist_destroy_lock(NC_LIST_ALL);
}

/* netconn_poll_one: call the provider's poll slot (+0x10) if it has one; always 1 (keeps the list iteration going) */
/* 0x557350 */
int netconn_poll_one(NetConn *conn)
{
    char *vt = (char *)conn->provider;     /* provider vtable (data block), words by VTW */
    if (VTW(vt, 0x10) != 0)
        ((fn_conn)VTW(vt, 0x10))(conn);
    return 1;
}

/* netconn_poll_all: timer callback, polls every connection of the poll list */
/* 0x557370 */
int netconn_poll_all(void)
{
    return elist_foreach_nolock(NC_LIST_POLL, netconn_poll_one, 0);   /* the original passes ebx = 0 */
}

/* netconn_open: fill in the default timeouts/callbacks, bind the provider (vtable at `provider`), register the
   timer poll when the provider has a poll slot and call the provider's open slot (+4); returns its result */
/* 0x557390 */
int netconn_open(NetConn *conn, void *provider, void *a, int b, int c)
{
    char *prov = (char *)provider;     /* provider vtable (data block), words by VTW */
    int r;
    if (g_nc_init == 0)
        netconn_init_lists();
    if (conn != 0) {
        if (conn->timeout_a == 0)
            conn->timeout_a = 2;
        if (conn->timeout_b == 0)
            conn->timeout_b = 4;
        if (conn->timeout_c == 0)
            conn->timeout_c = 6;
        if (conn->cancel_cb == 0)
            conn->cancel_cb = (void (*)(void))(uintptr_t)netconn_default_callback;
        if (conn->aux_cb == 0)
            conn->aux_cb = (void (*)(void))(uintptr_t)netconn_default_callback;
        if (conn->on_closed_cb == 0)
            conn->on_closed_cb = (void (*)(void))(uintptr_t)netconn_default_callback;
        if (conn->dispatch_cb == 0)
            conn->dispatch_cb = (void (*)(void))(uintptr_t)netconn_default_callback;
        conn->provider = provider;
    }
    if (conn != 0 && VTW(prov, 0x10) != 0) {
        if (g_nc_pollref == 0)
            poll_timer(1);
        g_nc_pollref++;
    }
    if (conn != 0)
        conn->layer_stack = 0;
    r = ((int (*)(NetConn *, void *, int, int))VTW(prov, 0x4))(conn, a, b, c);
    if (conn != 0 && VTW(prov, 0x10) != 0 && r == 0) {
        g_nc_pollref--;
        if (g_nc_pollref == 0)
            poll_timer(0);
    }
    return r;
}

/* netconn_init_lists: create the two connection lists (once) and register netconn_shutdown as exit handler */
/* 0x5574c0 */
void netconn_init_lists(void)
{
    if (g_nc_init != 0)
        return;
    elist_init(NC_LIST_POLL, 0, 0);
    elist_init(NC_LIST_ALL, 0, 0);
    plat_register_exit_handler((void *)(uintptr_t)netconn_shutdown);
    g_nc_init = 1;
}

/* netconn_close_all: close every connection of both lists (netconn_close removes them) */
/* 0x557510 */
void netconn_close_all(void)
{
    int *c;
    if (g_nc_init == 0)
        return;
    while ((c = elist_get_nth(NC_LIST_POLL, 0)) != 0)
        netconn_close((NetConn *)c);
    while ((c = elist_get_nth(NC_LIST_ALL, 0)) != 0)
        netconn_close((NetConn *)c);
}

/* netconn_forward_masked_word: layer_send of one buffer descriptor {len & 0xff000000, len & 0xffffff, msg} */
/* 0x557550 */
int netconn_forward_masked_word(NetConn *conn, char *msg, unsigned int len)
{
    unsigned int iov[PSIZE(NetIov) / 4];
    iov[0] = len & 0xff000000;
    iov[1] = len & 0x00ffffff;
    *(char **)PSLOT(NetIov, iov, 0x8) = msg;    /* the descriptor's pointer (NetIov, read by layer_send of seg421) */
    return layer_send(conn, 1, iov);
}

/* netconn_call_provider_slot_0c: provider slot 0xc of an active connection; 0 if inactive, -1 if no such slot */
/* 0x557580 */
int netconn_call_provider_slot_0c(NetConn *conn)
{
    char *vt;
    if (conn == 0 || conn->active == 0)
        return 0;
    vt = (char *)conn->provider;
    if (VTW(vt, 0xc) == 0)
        return -1;
    return ((fn_conn)VTW(vt, 0xc))(conn);
}

/* netconn_close: provider close slot (+0x14) for a connection with a link state; drops the poll registration,
   destroys the layer stack, then lets the timer run if the caller is the main thread */
/* 0x5575b0 */
int netconn_close(NetConn *conn)
{
    int r = 0;
    char *vt;
    if (conn != 0 && conn->link_state != 0 && (vt = (char *)conn->provider) != 0) {
        r = ((fn_conn)VTW(vt, 0x14))(conn);
        if (r != 0 && VTW(conn->provider, 0x10) != 0 && g_nc_pollref != 0) {
            g_nc_pollref--;
            if (g_nc_pollref == 0)
                poll_timer(0);
        }
        if (conn->layer_stack != 0)
            layer_stack_destroy(conn);
    }
    if (thread_is_current(0) != 0)
        timer_dispatch(0);
    return r;
}

/* netconn_find_registration: index in the registration table of the entry of session `sess` whose connection
   address the provider says equals `addr` (provider slot 0x40); -1 if none */
/* 0x557650 */
int netconn_find_registration(void *sess, void *addr)
{
    int i;
    for (i = 0; i < g_nc_nreg; i++) {
        if (sess == DPTR(void *, NC_REG[i].sess)) {
            if (ntrans_prov_vcall_40(sess, addr, &DPTR(NetConn *, NC_REG[i].conn)->addr) != 0)
                return i;
        }
    }
    return -1;
}

/* netconn_dispatch_registration: tell the registered connection of `addr` (if any) via its conn+0xc callback; when
   the address is not registered and the session can deliver (vt+0x40), drain the provider's receive queue into it */
/* 0x5576b0 */
void netconn_dispatch_registration(void *sess, void *addr)
{
    unsigned char buf[0xac];
    unsigned char peer[20];
    unsigned char flag;
    int out;
    int idx = -1, n;
    if (g_nc_regcs != 0) {
        CS_ENTER((LPCRITICAL_SECTION)g_nc_regcs);
        idx = netconn_find_registration(sess, addr);
        if (idx >= 0) {
            NetConn *c = DPTR(NetConn *, NC_REG[idx].conn);
            void *cb = C_CB(c);
            if (cb != 0)
                ((fn_conn)cb)(c);
        }
        CS_LEAVE((LPCRITICAL_SECTION)g_nc_regcs);
    }
    if (VTW(S_VT(sess), 0x40) != 0 && idx < 0) {
        do {
            flag = 0x3d;
            memcpy(peer, addr, 20);
            n = ((fn_recv)VTW(S_PE(sess), 0x54))(S_H(sess), peer, &flag, buf, 0xac);
            if (n != 0 || flag != 0)
                ((fn_deliver)VTW(S_VT(sess), 0x40))(sess, peer, flag, buf, n, &out);
        } while (n != 0);
    }
}

/* netconn_add_registration: set the connection callback (conn+0xc) and, if the session has a handle, register the
   peer address with the provider (slot 0x58) and append the connection to the registration table; returns recv_state */
/* 0x5577b0 */
int netconn_add_registration(NetConn *conn, void *cb)
{
    void *sess = conn->provider_ref;
    NcReg *e;
    C_CB(conn) = cb;
    if (S_H(sess) == 0) {
        conn->recv_state = 0;
        return conn->recv_state;
    }
    ((fn_reg)VTW(S_PE(sess), 0x58))(S_H(sess), &conn->addr, 0x3d, 0);
    if (g_nc_regcs == 0)
        g_nc_regcs = cs_create();
    CS_ENTER((LPCRITICAL_SECTION)g_nc_regcs);
    e = &NC_REG[g_nc_nreg];
    DPTR(NetConn *, e->conn) = conn;
    DPTR(void *, e->sess) = sess;
    memcpy(e->addr, &conn->addr, 20);
    g_nc_nreg = g_nc_nreg + 1;
    S_NREG(sess) = S_NREG(sess) + 1;
    conn->recv_state = -1;
    CS_LEAVE((LPCRITICAL_SECTION)g_nc_regcs);
    return conn->recv_state;
}

/* netconn_remove_registration: undo netconn_add_registration (remove the table entry, shift the rest down,
   unregister the address with the provider); always returns 1 */
/* 0x557870 */
int netconn_remove_registration(NetConn *conn)
{
    void *sess = conn->provider_ref;
    int idx, off, limit, n;
    if (S_H(sess) == 0 || S_NREG(sess) == 0) {
        conn->recv_state = 0;
        return 1;
    }
    CS_ENTER((LPCRITICAL_SECTION)g_nc_regcs);
    limit = g_nc_nreg << 5;
    idx = 0;
    off = 0;
    if (conn != DPTR(NetConn *, NC_REG[0].conn)) {
        /* the original scans entries 1..count (one past the end if the connection is not in the table) */
        while (off < limit) {
            NetConn *c = DPTR(NetConn *, NC_REG[off / 0x20 + 1].conn);
            off += 0x20;
            idx++;
            if (conn == c)
                break;
        }
    }
    n = g_nc_nreg - 1;
    S_NREG(sess) = S_NREG(sess) - 1;
    g_nc_nreg = n;
    bcopy(&NC_REG[idx + 1], &NC_REG[idx], (unsigned int)((n - idx) << 5));
    DATA_MOVED(&NC_REG[idx], &NC_REG[idx + 1], (unsigned int)((n - idx) << 5));
    CS_LEAVE((LPCRITICAL_SECTION)g_nc_regcs);
    ((fn_reg)VTW(S_PE(sess), 0x58))(S_H(sess), &conn->addr, 0x3d, 1);
    conn->recv_state = 0;
    return 1;
}

/* netconn_provider_query_48: provider slot 0x48 of the connection's session; the 16-bit scale factor if nonzero */
/* 0x557970 */
int netconn_provider_query_48(NetConn *conn)
{
    void *sess = conn->provider_ref;
    int r = ((fn_h)VTW(S_PE(sess), 0x48))(S_H(sess));
    if (r != 0)
        r = g_nc_scale;
    return r;
}

/* netconn_provider_query_4c_scaled: provider slot 0x4c times the 16-bit scale factor */
/* 0x557990 */
int netconn_provider_query_4c_scaled(NetConn *conn)
{
    void *sess = conn->provider_ref;
    int r = ((fn_h)VTW(S_PE(sess), 0x4c))(S_H(sess));
    return r * g_nc_scale;
}

/* netconn_receive_dispatch: receive from the connection's peer (provider slot 0x54) into buf and hand each packet
   to the session (slot 0x40) until it accepts one; returns the last received length (0 = nothing) */
/* 0x5579b0 */
int netconn_receive_dispatch(NetConn *conn, void *buf, int size)
{
    void *sess = conn->provider_ref;
    unsigned char peer[20];
    unsigned char flag;
    int out, n, r;
    do {
        flag = 0x3d;
        memcpy(peer, &conn->addr, 20);
        n = ((fn_recv)VTW(S_PE(sess), 0x54))(S_H(sess), peer, &flag, buf, size);
        if (n == 0)
            return 0;
        r = ((fn_deliver)VTW(S_VT(sess), 0x40))(sess, peer, flag, buf, n, &out);
        if (out == 0)
            conn->active = 0;
        else if (r != 0 && conn->recv_state != 0)
            conn->recv_state = 1;
    } while (r == 0);
    return n;
}

/* netconn_send_with_backoff: (despite the name this SENDS: provider slot 0x50) buf to the peer; while recv_state is
   negative it counts down to -5 and then pings the provider (type 0x71) and resets to -1; returns size or 0 */
/* 0x557a60 */
int netconn_send_with_backoff(NetConn *conn, void *buf, int size)
{
    void *sess = conn->provider_ref;
    int r;
    if (conn->recv_state < 0) {
        if (conn->recv_state >= -4) {
            conn->recv_state--;
        } else {
            r = ((fn_send)VTW(S_PE(sess), 0x50))(S_H(sess), &conn->addr, 0x71, 0, 0);
            if (r != 0)
                conn->recv_state = -1;
        }
    }
    r = ((fn_send)VTW(S_PE(sess), 0x50))(S_H(sess), &conn->addr, 0x3d, buf, size);
    if (r != 0)
        r = size;
    return r;
}

/* netconn_attach_provider: bind a connection to a session and call session slot 0x38 (sess, conn, a, b) */
/* 0x557ae0 */
int netconn_attach_provider(NetConn *conn, int a, int b, void *sess)
{
    if (conn != 0) {
        conn->recv_state = 0;
        conn->provider_ref = sess;
    }
    return ((int (*)(void *, NetConn *, int, int))VTW(S_VT(sess), 0x38))(sess, conn, a, b);
}

/* spec R06 T05: was assembly, in a table of the driver: p->field_4c and p->field_50->field_a4
   set */
/* 0x557950 */
int netconn_cb_557950(char *p)
{
    if (*(int *)(p + 0x4c) == 0 || *(int *)(*(char **)PSLOT(NetConn, p, 0x50) + 0xa4) == 0)
        return 0;
    return 1;
}
