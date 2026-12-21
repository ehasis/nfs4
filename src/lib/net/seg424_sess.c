/* seg424: network session layer of the game's network library (host/join/enumerate sessions, members, packets). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include "plat_win32.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* ---- globals (unnamed in nfs4_globals.h) ---- */
#define SESS_LIST        ((int *)&g_ntrans_session_list)      /* list of open sessions */

/* raw field access into the session object / hosted session body */
#define U32(p, o)  (*(unsigned int *)((char *)(p) + (o)))
#define I32(p, o)  (*(int *)((char *)(p) + (o)))
#define U16(p, o)  (*(unsigned short *)((char *)(p) + (o)))
#define S16(p, o)  (*(short *)((char *)(p) + (o)))
#define PTR(p, o)  (*(void **)PSLOT_DATA((char *)(p) + (o)))   /* transport session: pointer word */
#define PC(p, o)   (*(char **)PSLOT_DATA((char *)(p) + (o)))
/* The transport session (seg126 NET_SESS, 0xb4 bytes at 0x823d48) and its provider entry (seg311 DAT_005c5890) are in
   the data block: their pointer words at their place in the mirror (PSLOT_DATA). The hosted session body is a
   mem_alloc block (NetSessBody); the request context a local (SessReq). Spec R09b. */
#define TRANS(b)   (*(char **)PSLOT(NetSessBody, b, 0x4))   /* session body: back pointer to the transport session */
#define OPS(s)     PC(s, 0xc)     /* transport session: provider entry (its functions) */
#define SHANDLE(s) PTR(s, 0x10)   /* transport session: handle opened by the vtable (+0x1c) */
#define BODY(s)    PC(s, 0x1c)    /* transport session: hosted session body (mem_alloc) */
#define SCTX(s)    (*(unsigned int **)PSLOT_DATA((char *)(s) + 0x20))   /* transport session: pending request context */
#define BODY_CB(b) (*(op_cb4 *)PSLOT(NetSessBody, b, 0x4c))   /* hosted body: member accept callback */
/* the body of a hosted session: 0x88 bytes, then (members - 1) slots of 100 bytes. On x86-64 it has the room of the
   most members (33: a 32-bit member mask), its two pointers past it (PSIZE) */
#define BODY_ALLOC(n) PSIZE(NetSessBody)
/* request context (unsigned int ctx[20], local): [0] sequence, [1] reply flag, [2] mask, [3..6] pointers, reply
   data from 0x1c. On x86-64 a SessReq: the 20 words, then the pointers of [3..6] with their natural size */
typedef struct SessReq {
    unsigned int w[20];
    void *arg;
    char *sess;
    int (*enum_cb)(void *sess, void *info, int n, void *addr);
    int (*list_cb)(void *sess, void *info, int idx, int arg);
} SessReq;
#define SESS_REQ(n)  SessReq n##_r; unsigned int *n = n##_r.w
#define REQ_BYTES(n) sizeof(n##_r)
#define RQ_ARG(c)  (((SessReq *)(c))->arg)
#define RQ_SESS(c) (((SessReq *)(c))->sess)
#define RQ_ENUM(c) (((SessReq *)(c))->enum_cb)
#define RQ_LIST(c) (((SessReq *)(c))->list_cb)


/* transport vtable entries; offset -> prototype */
typedef int (*op_send)(void *obj, void *addr, char type, void *buf, int len);   /* +0x50 */
typedef int (*op_void)(void);
#define VT(s, off)  PTR(OPS(s), off)

/* sess_format_guid: "EAGAME:%08x.%04x%04x.%02x%02x%02x%02x.%02x%02x%02x%02x" of a 16-byte id */
/* 0x5706f0 */
void sess_format_guid(unsigned int *guid, char *out)
{
    unsigned char *g = (unsigned char *)guid;
    sprintf(out, "EAGAME:%08x.%04x%04x.%02x%02x%02x%02x.%02x%02x%02x%02x",
            guid[0], (unsigned int)*(unsigned short *)(g + 4), (unsigned int)*(unsigned short *)(g + 6),
            (unsigned int)g[8], (unsigned int)g[9], (unsigned int)g[10], (unsigned int)g[11],
            (unsigned int)g[12], (unsigned int)g[13], (unsigned int)g[14], (unsigned int)g[15]);
}

/* sess_set_deadline: deadline = tick counter + ticks */
/* 0x570750 */
void sess_set_deadline(int ticks)
{
    g_sess_deadline = ticks + g_ms_count;
}

/* sess_deadline_expired: 1 when tick - deadline >= 0 (signed) */
/* 0x570760 */
int sess_deadline_expired(void)
{
    if (g_ms_count - g_sess_deadline >= 0)
        return 1;
    return 0;
}

/* sess_popcount: number of set bits (clears the lowest set bit each round) */
/* 0x570790 */
int sess_popcount(unsigned int mask)
{
    int n = 0;
    while (mask != 0) {
        mask &= mask - 1;
        n++;
    }
    return n;
}

/* sess_send_session_info: pack the session info into a big-endian packet and send it (type 0x64) */
/* 0x5707c0 */
void sess_send_session_info(char *sess, void *a, int force)
{
    char *trans = TRANS(sess);
    unsigned char pkt[0xac];
    unsigned char type = 0x64;
    int i;
    if (force != 0 || I32(sess, 8) == 0) {
        memset(pkt, 0, sizeof(pkt));       /* the original leaves the gaps uninitialised */
        *(unsigned int *)(pkt + 0) = cc_bswap32(force);
        memcpy(pkt + 4, (char *)trans + 0x24, 20);
        pkt[0x48] = *((unsigned char *)sess + 0x74);
        pkt[0x49] = *((unsigned char *)sess + 0x75);
        pkt[0x4a] = *((unsigned char *)sess + 0x76);
        pkt[0x4b] = *((unsigned char *)sess + 0x77);
        *(unsigned short *)(pkt + 0x4c) = cc_bswap16(U16(sess, 0x78));
        *(unsigned short *)(pkt + 0x4e) = cc_bswap16(U16(sess, 0x7a));
        *(unsigned int *)(pkt + 0x50) = cc_bswap32(U32(sess, 0x7c));
        *(unsigned int *)(pkt + 0x54) = cc_bswap32(U32(sess, 0x80));
        *(unsigned int *)(pkt + 0x58) = cc_bswap32(U32(sess, 0x84));
        *(unsigned int *)(pkt + 0x6c) = cc_bswap32(U32(sess, 0x50));
        strncpy((char *)pkt + 0x28, (char *)sess + 0x54, 0x20);
        for (i = 0; i < 8; i++)
            pkt[0x20 + i] = *((unsigned char *)trans + 0x9c + i);
        *(unsigned int *)(pkt + 0x18) = cc_bswap32(U32(trans, 0x94));
        *(unsigned short *)(pkt + 0x1c) = cc_bswap16(U16(trans, 0x98));
        *(unsigned short *)(pkt + 0x1e) = cc_bswap16(U16(trans, 0x9a));
        ((op_send)VT(trans, 0x50))(SHANDLE(trans), a, type, pkt, 0xac);
    }
}

/* sess_request_wait: stamp a sequence id into the request and the packet, resend every tick-ish until
   the reply flag req[1] is set or the deadline passes */
/* 0x5708f0 */
void sess_request_wait(char *sess, unsigned int *req, char type, unsigned int *buf, int len, int timeout)
{
    unsigned int ms = 1;
    unsigned int seq;
    RQ_SESS(req) = sess;
    seq = g_sess_seq;
    req[0] = seq;
    req[1] = 0;
    g_sess_seq = seq + 1;
    *buf = cc_bswap32(seq);
    SCTX(sess) = req;
    sess_set_deadline(timeout);
    if (req[1] == 0) {
        while (sess_deadline_expired() == 0) {
            if (((op_send)VT(sess, 0x50))(SHANDLE(sess), sess + 0x24, type, buf, len) != 0)
                ms = g_nt_timeout;
            if (thread_is_current(0) == 0) {
                thread_sleep(ms);
            } else {
                unsigned int r = timer_run_ticks(ms);
                if ((int)r < 0)
                    break;
            }
            if (req[1] != 0)
                break;
        }
    }
    SCTX(sess) = 0;
}

/* sess_find_member: slot address (body+0x88+i*100) of the member whose address matches, refreshing its timeout; 0 if none */
/* 0x5709c0 */
char *sess_find_member(char *sess, void *addr)
{
    unsigned int i;
    char *slot = sess + 0x88;
    for (i = 0; i < U32(sess, 0x84) - 1; i++, slot += 100) {
        if (((1 << (i & 0x1f)) & U32(sess, 0x50)) != 0) {
            if (ntrans_prov_vcall_40(TRANS(sess), addr, slot) != 0) {
                I32(sess, i * 100 + 0xe4) = g_sess_member_tmo;
                return slot;
            }
        }
    }
    return 0;
}

/* sess_add_member: take the first free slot of the member mask (+0x50), copy 23 dwords of info; returns the index (0 if full) */
/* 0x570a40 */
unsigned int sess_add_member(char *sess, int *info)
{
    unsigned int i, bit;
    int *slot;
    for (i = 0; i < U32(sess, 0x84) - 1; i++) {
        bit = 1 << (i & 0x1f);
        if ((bit & U32(sess, 0x50)) == 0) {
            U32(sess, 0x50) |= bit;
            slot = (int *)(sess + i * 100 + 0x88);
            memcpy(slot, info, 0x17 * 4);
            I32(sess, i * 100 + 0xe4) = g_sess_member_tmo;
            I32(sess, i * 100 + 0xe8) = i;
            return i;
        }
    }
    return 0;
}

typedef int (*op_cb3)(void *sess, void *data, int a);                    /* sess+0x18 (type 0x3c) */
typedef int (*op_cb1)(void *sess);                                       /* sess+0x14 (type 0x71) */
typedef int (*op_cb4)(void *sess, void *info, int idx, int arg);         /* ctx[6], body+0x4c */
typedef int (*op_enum)(void *sess, void *info, int n, void *addr);       /* ctx[5]: arg = sender address */

/* sess_handle_packet: protocol handler for one received packet. ctx is the pending request context (ctx[0] = sequence id
   being waited for, ctx[1] = reply flag, ctx[4] = session, ctx[5]/ctx[6] = callbacks, ctx+0x1c.. = reply data), addr the
   sender, data the packet (big endian). The original returns whatever EAX holds (callee result or garbage): declared void. */
/* 0x570ac0 */
void sess_handle_packet(unsigned int *ctx, unsigned int *addr, unsigned char type, unsigned int *data, int a)
{
    char *sess = RQ_SESS(ctx);
    char *body, *found;
    int idx;
    unsigned int v, w, pk[0x1e];
    unsigned char *d = (unsigned char *)data;
    switch (type) {
    case 0x2a:                                  /* keepalive from a host / member */
        body = BODY(sess);
        if (body != 0) {
            sess_find_member(body, addr);
            return;
        }
        if (I32(sess, 0xac) == 0 || I32(sess, 0xa8) == 0)
            return;
        if (ntrans_prov_vcall_40(sess, addr, sess + 0x24) == 0)
            return;
        I32(sess, 0xac) = g_sess_member_tmo;
        ((op_send)VT(sess, 0x50))(SHANDLE(sess), sess + 0x24, 0x2a, 0, 0);
        return;
    case 0x3c:                                  /* user data: hand to the session callback */
        if (PTR(sess, 0x18) == 0)
            return;
        ((op_cb3)PTR(sess, 0x18))(sess, data, a);
        return;
    case 0x3d:                                  /* keepalive reply */
        body = BODY(sess);
        if (body != 0) {
            sess_find_member(body, addr);
            return;
        }
        if (ntrans_prov_vcall_40(sess, addr, sess + 0x24) == 0)
            return;
        if (I32(sess, 0xa8) == 0)
            return;
        I32(sess, 0xa8) = g_sess_keepalive;
        return;
    case 0x3f:                                  /* reply: request refused/ack (no data) */
    case 0x70:                                  /* reply to a member list request: one member per packet */
        if (ntrans_prov_vcall_40(sess, addr, sess + 0x24) == 0)
            return;
        if (I32(sess, 0xa8) != 0)
            I32(sess, 0xa8) = g_sess_keepalive;
        v = cc_bswap32(data[0]);
        if (RQ_LIST(ctx) == 0)
            return;
        if (v != ctx[0])
            return;
        if (type == 0x70) {
            w = cc_bswap32(data[6]);
            if (RQ_LIST(ctx)(RQ_SESS(ctx), &data[7], w + 1, w == 0xffffffff) == 0)
                RQ_LIST(ctx) = 0;
        }
        ctx[0] = 0;
        ctx[1] = 1;
        return;
    case 0x4b:                                  /* leave */
    case 0x62:
        body = BODY(sess);
        if (body == 0) {
            I32(sess, 0xac) = 0;
            I32(sess, 0xa8) = 0;
            return;
        }
        found = sess_find_member(body, addr);
        if (found == 0)
            return;
        idx = (int)(found - (body + 0x88)) / 100;
        U32(body, 0x50) &= ~(1 << (idx & 0x1f));
        I32(found, 0x5c) = 0;
        return;
    case 0x61:                                  /* join accepted */
        if (ntrans_prov_vcall_40(sess, addr, sess + 0x24) == 0)
            return;
        v = cc_bswap32(data[0]);
        if (v != ctx[0])
            return;
        ctx[1] = cc_bswap32(data[6]);
        ctx[0] = 0;
        if (ctx[1] != 1)
            return;
        memcpy((char *)sess + 0x24, &data[1], 20);
        I32(sess, 0xac) = g_sess_member_tmo;
        I32(sess, 0xa8) = g_sess_keepalive;
        return;
    case 0x64:                                  /* session info broadcast / reply */
        v = cc_bswap32(data[0]);
        if (!(v == 0 && ctx[0] == 0 && RQ_ENUM(ctx) != 0)) {
            if (RQ_ENUM(ctx) != 0)
                return;
            if (ctx[0] == 0)
                return;
            if (v != ctx[0])
                return;
            if (ntrans_prov_vcall_40(sess, addr, sess + 0x24) == 0)
                return;
        }
        if (I32(sess, 0xa8) != 0 && RQ_ENUM(ctx) == 0)
            I32(sess, 0xa8) = g_sess_keepalive;
        ((unsigned char *)ctx)[0x3c] = d[0x48];
        ((unsigned char *)ctx)[0x3d] = d[0x49];
        ((unsigned char *)ctx)[0x3e] = d[0x4a];
        ((unsigned char *)ctx)[0x3f] = d[0x4b];
        U16(ctx, 0x40) = cc_bswap16(*(unsigned short *)(d + 0x4c));
        U16(ctx, 0x42) = cc_bswap16(*(unsigned short *)(d + 0x4e));
        U32(ctx, 0x44) = cc_bswap32(*(unsigned int *)(d + 0x50));
        U32(ctx, 0x48) = cc_bswap32(*(unsigned int *)(d + 0x54));
        U32(ctx, 0x4c) = cc_bswap32(*(unsigned int *)(d + 0x58));
        strncpy((char *)ctx + 0x1c, (char *)d + 0x28, 0x20);
        ctx[1] = 1;
        ctx[2] = cc_bswap32(*(unsigned int *)(d + 0x6c));
        if (RQ_ENUM(ctx) == 0)
            return;
        if (RQ_ENUM(ctx)(sess, (char *)ctx + 0x1c, sess_popcount(*(unsigned int *)(d + 0x6c)) + 1, addr) == 0)
            RQ_ENUM(ctx) = 0;
        return;
    case 0x67: {                                /* member info request */
        int len = 0x78;
        unsigned char rtype = 0x70;
        if (BODY(sess) == 0)
            return;
        memset(pk, 0, sizeof(pk));
        memcpy(&pk[1], &data[1], 20);
        pk[0] = data[0];
        pk[6] = data[6];
        w = cc_bswap32(data[6]);
        if (w == 0xffffffff) {
            memcpy(&pk[7], (char *)sess + 0x38, 0x17 * 4);
        } else {
            body = BODY(sess);
            if (((1 << (w & 0x1f)) & U32(body, 0x50)) != 0) {
                memcpy(&pk[7], (char *)body + 0x88 + w * 100, 0x17 * 4);
            } else {
                rtype = 0x3f;
                len -= 0x5c;
            }
        }
        ((op_send)VT(sess, 0x50))(SHANDLE(sess), addr, rtype, pk, len);
        return;
    }
    case 0x6a: {                                /* join request: add the sender as a member */
        body = BODY(sess);
        if (body == 0)
            return;
        if (I32(body, 8) != 0)
            return;
        found = sess_find_member(body, addr);
        memset(pk, 0, sizeof(pk));              /* dwords 1..5 stay uninitialised in the original unless echoed below */
        pk[0] = data[0];
        if (found != 0) {
            pk[6] = cc_bswap32(1);
            idx = (int)(found - (BODY(sess) + 0x88)) / 100;
            pk[7] = cc_bswap32(idx);
        } else if ((unsigned int)sess_popcount(U32(body, 0x50)) >= U32(body, 0x84) - 1) {
            pk[6] = cc_bswap32(0xfffffffe);
        } else if (*((char *)body + 0x3c) != 0 && strncmp((char *)body + 0x3c, (char *)d + 0x18, 0x10) != 0) {
            pk[6] = cc_bswap32(0xffffffff);
        } else {
            idx = sess_add_member(body, (int *)(d + 0x28));
            memcpy(d + 0x28, addr, 20);         /* sic: the sender address goes into the packet buffer, not the slot */
            if (BODY_CB(BODY(sess)) != 0 &&
                BODY_CB(BODY(sess))(sess, d + 0x28, idx + 1, 0) == 0) {
                U32(BODY(sess), 0x50) &= ~(1 << (idx & 0x1f));
                pk[6] = cc_bswap32(0xfffffffd);
            } else {
                pk[6] = cc_bswap32(1);
                pk[7] = cc_bswap32(idx);
                bcopy(&data[1], &pk[1], 0x14);
            }
        }
        ((op_send)VT(sess, 0x50))(SHANDLE(sess), addr, 0x61, pk, 0x20);
        return;
    }
    case 0x71:                                  /* ping: ask the session callback, answer 0x21 when it says no */
        if (PTR(sess, 0x14) == 0)
            return;
        if (((op_cb1)PTR(sess, 0x14))(sess) != 0)
            return;
        ((op_send)VT(sess, 0x50))(SHANDLE(sess), addr, 0x21, 0, 0);
        return;
    case 0x72:                                  /* session info request */
        if (sess == 0)
            return;
        body = BODY(sess);
        if (body == 0)
            return;
        sess_send_session_info(body, addr, (int)cc_bswap32(data[0]));
        return;
    case 0x77:                                  /* session info request for our guid string */
        if (sess == 0)
            return;
        body = BODY(sess);
        if (body == 0)
            return;
        if (strncmp((char *)body + 0xc, (char *)data, 0x20) != 0)
            return;
        sess_send_session_info(body, addr, 0);
        return;
    default:
        return;
    }
}

/* sess_tick_member_timeouts: per-tick upkeep of a session: ages the join/host timers and the hosted member slots */
/* 0x571430 */
int sess_tick_member_timeouts(char *sess)
{
    char *body;
    int c, flag;
    unsigned int i;
    if (*(int *)PC(sess, 8) != 0)
        return 1;
    if (I32(sess, 0xb0) == 0 && SHANDLE(sess) != 0 && I32(sess, 0xac) != 0 && BODY(sess) == 0)
        I32(sess, 0xac)--;
    body = BODY(sess);
    if (body != 0 && I32(body, 8) == 0 && I32(body, 0x50) != 0) {
        c = I32(sess, 0xa8);
        if (c >= 2) {
            I32(sess, 0xa8) = c - 1;
            flag = 0;
        } else {
            I32(sess, 0xa8) = g_sess_keepalive;
            flag = 1;
        }
        for (i = 0; i < U32(body, 0x84) - 1; i++) {
            unsigned int bit = 1 << (i & 0x1f);
            if ((bit & U32(body, 0x50)) != 0) {
                int t = I32(body, i * 100 + 0xe4);
                I32(body, i * 100 + 0xe4) = t - 1;
                if (t == 0)
                    U32(body, 0x50) &= ~bit;
                else if (flag != 0)
                    ((op_send)VT(sess, 0x50))(SHANDLE(sess), body + 0x88 + i * 100, 0x2a, 0, 0);
            }
        }
    }
    return 1;
}

/* sess_poll_all: timer callback registered by sess_open; ticks every open session */
/* 0x571590 */
void sess_poll_all(void)
{
    /* the original also passes EBX = 1 (elist_foreach_nolock's third register argument) */
    elist_foreach_nolock(SESS_LIST, sess_tick_member_timeouts, (void *)1);
}

typedef void *(*op_open)(int a, void *sess, void *cb);                 /* +0x1c */
typedef int (*op_fill)(void *handle, void *p, int n);                  /* +0x44 */
typedef int (*op_h)(void *handle);                                     /* +0x20 */
typedef int (*op_str)(void *handle, char *s);                          /* +0x30 */

/* sess_open: first open initialises the transport and registers sess_poll_all; opens a handle, stores guid and names */
/* 0x5715b0 */
int sess_open(char *sess, void *guid, int a, int b, char *name, char *game)
{
    void *h;
    (void)a;                        /* EBX: never read by the original */
    g_sess_refs++;
    if (g_sess_refs == 1) {
        if (((op_void)VT(sess, 0x14))() == 0)
            return 0;
        CS_ENTER((LPCRITICAL_SECTION)g_thread_create_cs);
        timer_add_callback(sess_poll_all);
        CS_LEAVE((LPCRITICAL_SECTION)g_thread_create_cs);
    }
    h = ((op_open)VT(sess, 0x1c))(b, sess, (void *)netconn_dispatch_registration);
    SHANDLE(sess) = h;
    if (h == 0)
        return 0;
    ((op_fill)VT(sess, 0x44))(h, (char *)sess + 0x38, 0x10);
    I32(sess, 0xa4) = 1;
    bcopy(guid, (char *)sess + 0x94, 0x10);
    strncpy((char *)sess + 0x4c, name, 0x33);
    strncpy((char *)sess + 0x80, game, 0x13);
    return 0xfa;
}

/* sess_close: leave the host, wait for pending work, close the handle; the last close shuts the transport down */
/* 0x571670 */
int sess_close(char *sess)
{
    int ret = 1;
    void *h = SHANDLE(sess);
    if (h == 0)
        return 1;
    if (BODY(sess) != 0 || I32(sess, 0xa8) != 0)
        ret = ntrans_sess_vcall_2c_checked(sess);
    {
        int busy = I32(sess, 0xb0);
        I32(sess, 0xa4) = 0;
        while (busy != 0) {
            if (thread_is_current(0) == 0)
                thread_sleep(0);
            else
                timer_dispatch(0);
            busy = I32(sess, 0xb0);
        }
    }
    ((op_h)VT(sess, 0x20))(h);
    SHANDLE(sess) = 0;
    g_sess_refs--;
    if (g_sess_refs == 0) {
        CS_ENTER((LPCRITICAL_SECTION)g_thread_create_cs);
        timer_remove_callback(sess_poll_all);
        CS_LEAVE((LPCRITICAL_SECTION)g_thread_create_cs);
        return ((op_void)VT(sess, 0x18))();
    }
    return ret;
}

/* sess_enumerate: poll the transport for sessions of our guid until the deadline; returns the transport's poll result */
/* 0x571730 */
int sess_enumerate(char *sess, void *a, int timeout, void *cb)
{
    SESS_REQ(ctx);
    char name[48];
    int h;
    memset(ctx, 0, REQ_BYTES(ctx));            /* template at 0x570560 is all zero */
    sess_format_guid((unsigned int *)(sess + 0x94), name);
    ctx[0] = 0;
    SCTX(sess) = ctx;
    RQ_ARG(ctx) = cb;
    RQ_SESS(ctx) = sess;
    RQ_ENUM(ctx) = (op_enum)a;
    sess_set_deadline(timeout);
    h = ((op_str)VT(sess, 0x30))(SHANDLE(sess), name);
    for (;;) {
        if (thread_is_current(0) == 0) {
            thread_sleep(1);
        } else {
            unsigned int r = timer_run_ticks(1);
            if ((int)r < 0)
                break;
        }
        if (sess_deadline_expired() != 0 || RQ_ENUM(ctx) == 0)
            break;
        if (h == 0)
            h = ((op_str)VT(sess, 0x30))(SHANDLE(sess), name);
    }
    if (h == 0) {
        SCTX(sess) = 0;
        return 0;
    }
    ((op_h)VT(sess, 0x34))(SHANDLE(sess));      /* EDX (h) survives: the callee takes only EAX */
    SCTX(sess) = 0;
    return h;
}

/* sess_connect_request: ask the host at addr to connect (packet type 'j', 0x88 bytes); returns the reply flag */
/* 0x571810 */
int sess_connect_request(char *sess, int *addr, char *name)
{
    SESS_REQ(req);
    unsigned char pkt[0xac];
    memset(req, 0, REQ_BYTES(req));             /* template at 0x5705b0 is all zero */
    if (I32(sess, 0xac) != 0) {
        if (ntrans_prov_vcall_40(sess, sess + 0x24, addr) != 0)
            return 1;
        ntrans_sess_vcall_2c_checked(sess);
        I32(sess, 0xac) = 0;
    }
    memset(pkt, 0, sizeof(pkt));             /* bytes 0x84..0x87 are uninitialised in the original */
    memcpy(pkt + 0x28, (char *)sess + 0x38, 0x17 * 4);
    memcpy(pkt + 4, addr, 20);
    memcpy((char *)sess + 0x24, addr, 20);
    if (name != 0)
        strncpy((char *)pkt + 0x18, name, 0x10);
    else
        *(BODY(sess) + 0x3c) = 0;
    sess_request_wait(sess, req, 'j', (unsigned int *)pkt, 0x88, g_timer_rate_hz * 2);
    return req[1];
}

/* sess_query_host: ask a host for its session info (packet type 'r'), copy the 13-dword reply to out; 1 if it answered */
/* 0x571910 */
int sess_query_host(char *sess, int *addr, int *out)
{
    SESS_REQ(req);
    unsigned char pkt[0xac];
    memset(req, 0, REQ_BYTES(req));             /* template at 0x570600 is all zero */
    if (addr == 0) {
        if (I32(sess, 0xac) == 0)
            return 0;
    } else {
        if (I32(sess, 0xac) != 0)
            return 0;
        memcpy((char *)sess + 0x24, addr, 20);
    }
    memset(pkt, 0, sizeof(pkt));
    sess_request_wait(sess, req, 'r', (unsigned int *)pkt, 0xac, g_timer_rate_hz * 2);
    memcpy(out, (char *)req + 0x1c, 13 * 4);
    if (req[1] == 0)
        return 0;
    return 1;
}

typedef int (*op_str2)(void *handle, char *s);                              /* +0x28, +0x2c: guid string / body+0xc */
typedef int (*op_send3)(void *obj, void *addr, char type, void *buf);       /* +0x58 without length */
typedef void (*fn_handle)(unsigned int *ctx, unsigned int *addr, unsigned char type, unsigned int *data, int a);
typedef int (*fn_netconn_open)(void *conn, void *provider, int a, int b, int c);

/* sess_create_host: allocate the hosted-session body, store info and name, announce the guid string; 1 on success */
/* 0x5719b0 */
int sess_create_host(char *sess, int *info, char *name, void *arg)
{
    int ok = 0;
    char *body;
    if (info[0xc] == 0)
        info[0xc] = 0x20;
    if (I32(sess, 0xac) != 0) {
        ntrans_sess_vcall_2c_checked(sess);
        I32(sess, 0xac) = 0;
    }
    body = (char *)mem_alloc((char *)&DAT_005aab20, BODY_ALLOC((info[0xc] - 2) * 100 + 0xec), g_heap_default_flags);
    BODY(sess) = body;
    if (body != 0) {
        TRANS(body) = sess;
        memcpy(BODY(sess) + 0x54, info, 13 * 4);
        I32(BODY(sess), 8) = 0;
        I32(BODY(sess), 0x50) = 0;
        BODY_CB(BODY(sess)) = (op_cb4)arg;
        I32(sess, 0xac) = g_sess_member_tmo;
        I32(sess, 0xa8) = g_sess_keepalive;
        memcpy((char *)sess + 0x24, (char *)sess + 0x38, 20);
        if (name == 0)
            *(BODY(sess) + 0x3c) = 0;
        else
            strncpy(BODY(sess) + 0x3c, name, 0x10);
        sess_format_guid((unsigned int *)(sess + 0x94), BODY(sess) + 0xc);
        if (((op_str2)VT(sess, 0x28))(SHANDLE(sess), BODY(sess) + 0xc) == 0) {
            mem_free((void *)BODY(sess));
            BODY(sess) = 0;
            return 0;
        }
        ok = 1;
    }
    return ok;
}

/* sess_set_session_info: replace the 13-dword session info of the hosted session; 0 if none */
/* 0x571b00 */
int sess_set_session_info(char *sess, int *info)
{
    if (BODY(sess) == 0)
        return 0;
    memcpy(BODY(sess) + 0x54, info, 13 * 4);
    return 1;
}

/* sess_stop_host: stop announcing the hosted session (marks it closed), optionally free it; 1 if there was one */
/* 0x571b30 */
int sess_stop_host(char *sess, int free_it)
{
    char *body = BODY(sess);
    if (body == 0)
        return 0;
    if (I32(body, 8) == 0) {
        ((op_str2)VT(sess, 0x2c))(SHANDLE(sess), (char *)body + 0xc);
        *(BODY(sess) + 0xc) = 0;
        I32(BODY(sess), 8) = 1;
    }
    if (free_it != 0) {
        mem_free((void *)BODY(sess));
        BODY(sess) = 0;
    }
    return 1;
}

/* sess_resume_host: re-announce a stopped hosted session and reset its member timeouts; 1 on success */
/* 0x571b90 */
int sess_resume_host(char *sess)
{
    char *body = BODY(sess);
    unsigned int i;
    if (body == 0 || I32(body, 8) == 0)
        return 0;
    I32(body, 8) = 0;
    sess_format_guid((unsigned int *)(sess + 0x94), BODY(sess) + 0xc);
    if (((op_str2)VT(sess, 0x28))(SHANDLE(sess), BODY(sess) + 0xc) == 0) {
        I32(BODY(sess), 8) = 0;
        return 0;
    }
    I32(sess, 0xa8) = 1;
    for (i = 0; i < U32(BODY(sess), 0x84) - 1; i++)
        I32(BODY(sess), 0xe4 + i * 100) = g_sess_member_tmo;
    return 1;
}

/* sess_destroy_host: send the leave packet (type 'b') to the host / to every member, free the body; always 1 */
/* 0x571c50 */
int sess_destroy_host(char *sess)
{
    unsigned int pkt[6];                               /* seq, then the 20-byte peer address */
    unsigned int i;
    char *body;
    if (I32(sess, 0xac) == 0)
        return 1;
    pkt[0] = g_sess_seq;
    memcpy(&pkt[1], (char *)sess + 0x24, 20);
    g_sess_seq++;
    body = BODY(sess);
    if (body == 0) {
        ((op_send)VT(sess, 0x50))(SHANDLE(sess), sess + 0x24, 0x62, pkt, 0x18);
    } else {
        if (I32(body, 8) == 0) {
            ((op_str2)VT(sess, 0x2c))(SHANDLE(sess), (char *)body + 0xc);
            *(BODY(sess) + 0xc) = 0;
            for (i = 0; ; i++) {
                char *b = BODY(sess);
                unsigned int mask = U32(b, 0x50);
                if (mask == 0 || U32(b, 0x84) - 1 <= i)
                    break;
                if (((1 << (i & 0x1f)) & mask) != 0) {
                    U32(b, 0x50) = mask & ~(1 << (i & 0x1f));
                    ((op_send)VT(sess, 0x50))(SHANDLE(sess), BODY(sess) + 0x88 + i * 100, 0x62, pkt, 0x18);
                }
            }
        }
        mem_free((void *)BODY(sess));
        BODY(sess) = 0;
    }
    I32(sess, 0xac) = 0;
    I32(sess, 0xa8) = 0;
    return 1;
}

typedef int (*join_cb)(void *sess, void *info, int idx, int first);

/* sess_join_host: join the session at addr. If we host it ourselves, report every member through the
   callback; otherwise query the host ('r') then request the member list ('g') and report them.
   Returns the number of reported members / 1 on success, 0 on failure. */
/* 0x571d80 */
unsigned int sess_join_host(char *sess, int *addr, void *arg)
{
    unsigned int result = 0;
    join_cb cb = (join_cb)arg;
    SESS_REQ(req);
    unsigned int buf[0x2b];
    unsigned int mask;
    int j;
    if (addr == 0 && I32(sess, 0xac) != 0) {
        addr = (int *)(sess + 0x24);
    } else {
        if (addr == 0 || I32(sess, 0xac) != 0)
            return 0;
        memcpy((char *)sess + 0x24, addr, 20);
    }
    if (BODY(sess) == 0 || ntrans_prov_vcall_40(sess, sess + 0x24, addr) == 0) {
        memset(req, 0, REQ_BYTES(req));          /* template at 0x570650 is all zero */
        memset(buf, 0, sizeof(buf));
        sess_request_wait(sess, req, 'r', buf, 0xac, g_timer_rate_hz * 2);
        if (req[1] == 0)
            return 0;
        mask = req[2];
        RQ_LIST(req) = (op_cb4)arg;
        req[1] = 1;
        buf[6] = cc_bswap32(0xffffffff);
        memcpy(&buf[1], (char *)sess + 0x24, 20);
        sess_request_wait(sess, req, 'g', buf, 0x1c, g_timer_rate_hz * 2);
        result = req[1] != 0 ? 1 : 0;
        j = 0;
        if (mask != 0) {
            while (j < 0x1f && RQ_LIST(req) != 0 && result != 0) {
                if (((1 << (j & 0x1f)) & mask) != 0) {
                    buf[6] = cc_bswap32(j);
                    sess_request_wait(sess, req, 'g', buf, 0x1c, g_timer_rate_hz * 2);
                    result = req[1] != 0 ? 1 : 0;
                    j &= ~(1 << (j & 0x1f));            /* sic: the original clears bit j of the index itself */
                }
                j++;
                if (mask == 0)
                    break;
            }
        }
    } else {
        unsigned int i;
        if (cb(sess, (char *)sess + 0x38, 0, 1) != 0) {
            result = 1;
            for (i = 0; i < U32(BODY(sess), 0x84) - 1; i++) {
                if ((U32(BODY(sess), 0x50) & (1 << (i & 0x1f))) != 0) {
                    if (cb(sess, BODY(sess) + 0x88 + i * 100, i + 1, 0) == 0)
                        return result;
                    result++;
                }
            }
        }
    }
    return result;
}

/* sess_remove_member: tell the transport the member left and clear its bit in the hosted member mask; always 0.
   (the original passes the member INDEX, not a slot argument) */
/* 0x572050 */
int sess_remove_member(char *sess, void *addr)
{
    char *found;
    int idx;
    if (BODY(sess) != 0) {
        found = sess_find_member(BODY(sess), addr);
        if (found != 0) {
            idx = (int)(found - (BODY(sess) + 0x88)) / 100;
            ((op_send)VT(sess, 0x50))(SHANDLE(sess), found, 0x4b, 0, 0);
            U32(BODY(sess), 0x50) &= ~(1 << (idx & 0x1f));
            return 0;
        }
    }
    return 0;
}

/* sess_init_timeouts: fill the default timeouts of a connection config (ticks/30, /15, /15) and open it on
   the provider table selected by `which`. Session slot 0x38: netconn_attach_provider returns the value and seg126
   tests it, so it returns the netconn_open one, the EAX of the original's last call (spec A10) */
/* 0x5720d0 */
int sess_init_timeouts(int a, NetConn *cfg, int b, char which)
{
    void *provider;
    int hz = g_timer_rate_hz;
    (void)a;                        /* EAX: never read by the original */
    if (which == 0)
        provider = (void *)&g_serial_prov_a;
    else
        provider = (void *)&g_serial_prov_b;
    if (cfg != 0) {
        if (S16(cfg, 0x2e) == 0)
            S16(cfg, 0x2e) = (short)(hz / 0x1e);
        if (S16(cfg, 0x30) == 0)
            S16(cfg, 0x30) = (short)(hz / 0xf);
        if (S16(cfg, 0x32) == 0)
            S16(cfg, 0x32) = (short)(hz / 0xf);
        S16(cfg, 0x2c) = 0;
    }
    /* the original forwards ebx = &DAT_005c57a4, ecx = b and pushes the raw ecx (which) */
    return netconn_open(cfg, provider, NFS4_BLK(DAT_005c57a4), b, (unsigned char)which);   /* transport table by its block address */
}

/* sess_dispatch_packet: run sess_handle_packet inside a local context; *out_flag = (type != 0x21); 1 if type == 0x3d */
/* 0x572180 */
int sess_dispatch_packet(char *sess, unsigned int *addr, unsigned char type, unsigned int *data, int a, unsigned int *out_flag)
{
    SESS_REQ(ctx);
    memset(ctx, 0, REQ_BYTES(ctx));            /* template at 0x5706a0 is all zero */
    RQ_SESS(ctx) = sess;
    if (SCTX(sess) == 0)
        SCTX(sess) = ctx;
    /* through the original address (the game hook redirects it): lets the test stub the handler */
    ((fn_handle)(uintptr_t)sess_handle_packet)(SCTX(sess), addr, type, data, a);
    if (ctx == SCTX(sess))
        SCTX(sess) = 0;
    if (I32(sess, 0xb0) == 0)
        ((op_send3)VT(sess, 0x58))(SHANDLE(sess), 0, 0x3d, 0);
    *out_flag = (type != 0x21);
    if (type == 0x3d)
        return 1;
    return 0;
}

/* sess_send_raw: send a type 0x3c packet (buffer a, length b) through the transport. The original pushes EBX as the
   stack length argument of the vtable call (callee pops it), so b is a real EBX parameter and EBX ends up clobbered
   (0x3c) in the original too (tools/audit_regparams.py listed it in NOT_RESTORED until spec R07). */
/* 0x572230 */
void sess_send_raw(char *sess, void *a, int b)
{
    ((op_send)VT(sess, 0x50))(SHANDLE(sess), 0, 0x3c, a, b);
}

/* spec R06 T05: were assembly, in the table of the session: return 1 and 0 */
/* 0x570770 */
int sess_cb_ret1(void)
{
    return 1;
}

/* 0x570780 */
int sess_cb_ret0(void)
{
    return 0;
}
