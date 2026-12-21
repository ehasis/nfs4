/* seg444: pktrel, reliable packet layer over a transport: 7-bit sequence numbers, acks, nacks, resend queue, rx pump. */
#include "nfs4.h"
#include <string.h>
#include <strings.h>
#include <malloc.h>

/* transport vtable (same object as seg443's) */
typedef int (*PktTr_open)(NetConn *c, void *service);
typedef void (*PktTr_close)(NetConn *c);
typedef int (*PktTr_alive)(NetConn *c);
typedef unsigned int (*PktTr_tx_free)(NetConn *c);
typedef int (*PktTr_poll)(NetConn *c);
typedef unsigned int (*PktTr_read)(NetConn *c, char *buf, unsigned int n);
typedef unsigned int (*PktTr_write)(NetConn *c, void *buf, unsigned int n);
/* a table of the data block (DAT_005c57a4, DAT_005c5ed8, g_serial_ops_table), passed by its block address: the
   functions are read by DPTR at their place in the mirror (spec R09b) */
typedef struct PktTransport {
    DFIELD(PktTr_open, open);                        /* +0x00 */
    DFIELD(PktTr_close, close);                      /* +0x04 */
    DFIELD(PktTr_alive, alive);                      /* +0x08 */
    DFIELD(PktTr_tx_free, tx_free);                  /* +0x0c */
    DFIELD(PktTr_poll, poll);                        /* +0x10 */
    DFIELD(PktTr_read, read);                        /* +0x14 */
    DFIELD(PktTr_write, write);                      /* +0x18 */
    unsigned char _pad1c[2];
    unsigned char min_buf;                           /* +0x1e */
    unsigned char datagram;                          /* +0x1f */
} PktTransport;
#define TR_CALL(tr, f)  DPTR(PktTr_##f, (tr)->f)

/* state block of a pktrel connection (NetConn.link_state), size 0xb0 + node pool; field names guessed from use.
   A C struct: its lists take PSIZE(EList) bytes (seg411, spec R09b) */
typedef struct PktRel {
    NetConn *conn;               /* 0x00 */
    PktTransport *tr;            /* 0x04 */
    void *lock;                  /* 0x08 cs_create */
    unsigned int maxlen;         /* 0x0c max payload of a frame */
    unsigned char owns;          /* 0x10 state block was allocated by pktrel_open */
    unsigned char link_id;       /* 0x11 */
    unsigned char flag12;        /* 0x12 "nack already considered" flag */
    unsigned char rx_seen;       /* 0x13 */
    unsigned char *scratch;      /* 0x14 scratch frame node used for control frames */
    unsigned char *rxbuf;        /* 0x18 */
    int rxcap;                   /* 0x1c */
    int rxfill;                  /* 0x20 */
    int resync;                  /* 0x24 bytes skipped before a frame in the last service pass */
    int timeout;                 /* 0x28 keepalive countdown */
    unsigned int next_seq;       /* 0x2c next sequence number for a reliable data frame */
    unsigned int acked;          /* 0x30 last sequence acknowledged by the peer */
    int resend_tick;             /* 0x34 */
    int list_free[7];            /* 0x38 free tx nodes */
    int list_sent[7];            /* 0x54 sent, not yet acked */
    unsigned int expect_seq;     /* 0x70 next sequence expected by the receiver */
    unsigned int rx_node_seq;    /* 0x74 */
    int list_rxfree[7];          /* 0x78 free/awaiting rx nodes (key = sequence) */
    int list_rxq[7];             /* 0x94 received frames queued for delivery */
} PktRel;                        /* size 0xb0 on i686 (sizeof: the node pool follows) */

/* node of the tx/rx lists: next, seq key, resend counter, then the frame header at +0xc and payload at +0x12. The
   list link at +0 is ELINK (on x86-64 in the side table of seg411, D34), so the node keeps the i686 layout on both
   targets: NODE_SH is 0 and NO(o) is the i686 offset o. Nodes are aligned to a pointer. */
#define NODE_SH     0
#define NODE_AM     ((int)sizeof(void *) - 1)
#define NO(o)       ((o) + NODE_SH)
#define NSEQ(n)     (*(int *)((char *)(n) + NO(4)))      /* sequence key */
#define NCNT(n)     (*(int *)((char *)(n) + NO(8)))      /* resend countdown */
#define NODE_HDR(n) ((PktRelHeader *)((unsigned char *)(n) + NO(0xc)))

typedef int (*PktConnFn)(NetConn *c);
typedef void (*PktConnVFn)(NetConn *c);

/* elist_unlock clobbers EDX (dummy 2nd parameter) and elist_foreach takes ctx in EBX; prototypes from names.tsv */
#define elist_unlock2(l, t) elist_unlock((l), (int)(t))
#define elist_foreach3(l, f, c) elist_foreach((l), (void *)(f), (void *)(c))

/* context of pktrel_node_resend_cb (on the stack of pktrel_keepalive_tick): the link and the resend budget */
typedef struct PktRelResendCtx {
    PktRel *link;                /* 0x0 */
    int budget;                  /* 0x4 */
} PktRelResendCtx;


/* sequence number from the low 7 bits received; base supplies the higher bits (wraps forward) */
/* 0x576c00 */
unsigned int pktrel_unwrap_seq(unsigned int base, unsigned int low7)
{
    unsigned int s = (base & 0xffffff80u) | low7;

    if (s < base)
        s += 0x80;
    return s;
}

/* store the big-endian CRC16 of the whole frame (crc field zeroed first) at +4 */
/* 0x576c20 */
void pktrel_set_crc(PktRelHeader *pkt, int len)
{
    unsigned int crc;

    pkt->crc_lo = 0;
    pkt->crc_hi = pkt->crc_lo;
    crc = crc16_calc((unsigned char *)pkt, len);
    pkt->crc_lo = (unsigned char)crc;
    pkt->crc_hi = (unsigned char)((int)crc >> 8);
}

/* 1 when the stored CRC16 matches (recomputing overwrites the CRC field) */
/* 0x576c50 */
int pktrel_check_crc(PktRelHeader *pkt, int len)
{
    unsigned short stored;

    stored = (unsigned short)(pkt->crc_hi | (pkt->crc_lo << 8));
    pktrel_set_crc(pkt, len);
    return stored == *(unsigned short *)&pkt->crc_hi;
}

/* sequence to acknowledge: (oldest awaited rx key - 1) & 0x7f in the low byte; also reloads the keepalive countdown */
/* 0x576c80 */
unsigned int pktrel_get_ack_seq(void *link)
{
    PktRel *st = (PktRel *)link;
    unsigned int key = elist_head_key(st->list_rxfree);

    if (key == 0xffffffffu)
        key = st->rx_node_seq;
    key--;
    st->timeout = st->conn->timeout_a;
    return key & 0xffffff7fu;   /* the original masks only AL, upper bits stay */
}

/* fill a frame node: header at +0xc, payload copy at +0x12; reliable frames get the next sequence number */
/* 0x576cb0 */
void pktrel_build_data_frame(void *frame, void *link, unsigned char *data, int len, int reliable)
{
    unsigned char *f = (unsigned char *)frame;
    PktRel *st = (PktRel *)link;

    if (!reliable) {
        f[NO(0xe)] = 0xfc;
    } else {
        int tok = elist_lock(st->list_sent);
        unsigned int seq = st->next_seq;

        st->next_seq = seq + 1;
        *(unsigned int *)(f + NO(4)) = seq;
        elist_unlock2(st->list_sent, tok);
        *(int *)(f + NO(8)) = -1;
        f[NO(0xe)] = (unsigned char)(seq & 0x7f);
    }
    f[NO(0xc)] = 0xfe;
    f[NO(0xd)] = (unsigned char)len;
    bcopy(data, f + NO(0x12), len);
}

/* write the frame to the transport; on success arm the resend countdown (conn timeout_c) */
/* 0x576d20 */
int pktrel_send_data_frame(void *frame, void *link)
{
    unsigned char *f = (unsigned char *)frame;
    PktRel *st = (PktRel *)link;
    NetConn *nc = st->conn;
    unsigned int total;

    f[NO(0xf)] = (unsigned char)pktrel_get_ack_seq(link);
    total = f[NO(0xd)] + 6;
    pktrel_set_crc((PktRelHeader *)(f + NO(0xc)), total);
    if (TR_CALL(st->tr, write)(nc, f + NO(0xc), total) == total) {
        *(int *)(f + NO(8)) = nc->timeout_c;
        return 1;
    }
    *(int *)(f + NO(8)) = 0;
    return 0;
}

/* send a 6-byte control frame (code in the seq byte: 0xff disconnect, <0x80 nack, 0xfb keepalive) */
/* 0x576da0 */
int pktrel_send_control(void *frame, void *link, unsigned int code)
{
    unsigned char *f = (unsigned char *)frame;
    PktRel *st = (PktRel *)link;
    NetConn *nc = st->conn;
    int ok;

    f[NO(0xf)] = (unsigned char)pktrel_get_ack_seq(link);
    f[NO(0xc)] = 0xfe;
    f[NO(0xe)] = (unsigned char)code;
    f[NO(0xd)] = 0;
    pktrel_set_crc((PktRelHeader *)(f + NO(0xc)), 6);
    ok = TR_CALL(st->tr, write)(nc, f + NO(0xc), 6) == 6;
    if (ok && code <= 0x7f) {
        *(int *)(f + NO(8)) = nc->timeout_b;
        return ok;
    }
    *(int *)(f + NO(8)) = 0;
    return ok;
}

/* when the node's resend countdown ran out, send a nack control frame carrying its sequence */
/* 0x576e30 */
int pktrel_nack_if_due(int *pkt, void *link)
{
    int *node = pkt;
    PktRel *st = (PktRel *)link;

    if (node == NULL)
        return 1;
    {
        int c = NCNT(node);

        NCNT(node) = c - 1;
        if (c > 0)
            return 1;
    }
    return pktrel_send_control(st->scratch, link, NSEQ(node) & 0x7f);
}

/* peer acknowledged up to ackseq: advance acked and move acked nodes from the sent list to the free list */
/* 0x576e60 */
void pktrel_handle_ack(void *link, unsigned int ackseq)
{
    PktRel *st = (PktRel *)link;
    unsigned int a = pktrel_unwrap_seq(st->acked, ackseq & 0xff);
    unsigned int key;
    int *node;

    if (a < st->next_seq && a > st->acked) {
        st->resend_tick = 0;
        st->acked = a;
    }
    key = elist_head_key(st->list_sent);
    while (key <= st->acked) {
        node = elist_remove_by_key(st->list_sent, key);
        if (node)
            elist_push_front(st->list_free, node);
        key = elist_head_key(st->list_sent);
    }
}

/* peer requests a resend of seq: reset the resend countdown of that node when it is higher than half the timeout */
/* 0x576ed0 */
void pktrel_handle_nack(void *link, unsigned int seq)
{
    PktRel *st = (PktRel *)link;
    unsigned int key = elist_head_key(st->list_sent);
    int *node;

    key = pktrel_unwrap_seq(key, seq & 0xff);
    node = elist_find_by_key(st->list_sent, key);
    if (node != NULL) {
        int lim = (st->conn->timeout_c >> 1) + 1;

        if (lim > NCNT(node))
            NCNT(node) = 0;
    }
}

/* take the connection out of the open list, close the transport and call the closed callback */
/* 0x576f20 */
void pktrel_drop_connection(void *conn)
{
    NetConn *nc = ((PktRel *)conn)->conn;
    PktTransport *tr;

    if (!elist_remove((&g_conn_list_open), (int *)nc))
        return;
    nc->active = 0;
    tr = ((PktRel *)conn)->tr;
    TR_CALL(tr, close)(nc);
    ((PktConnVFn)nc->on_closed_cb)(nc);
    elist_push_front((&g_conn_list_closing), (int *)nc);
}

/* find and handle one frame in buf[0..len); returns the bytes consumed/skipped; *got counts frames queued */
/* 0x576f60 */
unsigned int pktrel_parse_frame(void *link, int *got, char *buf, unsigned int len)
{
    PktRel *st = (PktRel *)link;
    NetConn *nc = st->conn;
    unsigned int pos = 0;
    unsigned int done = 0;
    PktRelHeader *pkt;
    unsigned int plen, total;

    if (st->tr->datagram == 0) {
        char *p;
        for (p = buf; p < buf + len && *p != (char)0xfe; p++)
            pos++;
    }
    pkt = (PktRelHeader *)(buf + pos);
    if (pkt->sync != 0xfe)
        return len;
    if (pos + 6 <= len) {
        plen = pkt->len;
        if (st->maxlen < plen) {
            pos += (plen == 0xfe) ? 1 : 2;
        } else {
            total = pos + 6 + plen;
            if (total <= len) {
                total -= pos;
                if (!pktrel_check_crc(pkt, total)) {
                    pos += 3;
                } else {
                    if (nc->active != 0)
                        nc->active = g_net_timeout;
                    if (pkt->ack < 0x80)
                        pktrel_handle_ack(link, pkt->ack);
                    st->rx_seen = 1;
                    if (pkt->len == 0) {
                        unsigned char s = pkt->seq;

                        if (s < 0x80)
                            pktrel_handle_nack(link, s);
                        else if (s == 0xff)
                            pktrel_drop_connection(link);
                    } else {
                        unsigned char s = pkt->seq;

                        if (s < 0x80) {
                            unsigned int key = pktrel_unwrap_seq(st->expect_seq, s);
                            int *node = elist_remove_by_key(st->list_rxfree, key);

                            st->flag12 = 0;
                            if (node != NULL) {
                                bcopy(pkt, (char *)node + NO(0xc), total);
                                elist_insert_sorted(st->list_rxq, node);
                                (*got)++;
                            }
                        } else if (s == 0xfc) {
                            layer_notify_recv(nc, buf + pos + 6, pkt->len);
                        }
                    }
                    pos += total;
                    done = total;
                }
            }
        }
    }
    if (pos > done)
        st->resync++;
    return pos;
}

/* read from the transport and parse every complete frame; 1 when at least one data frame was queued */
/* 0x577110 */
int pktrel_pump_rx(void *link)
{
    PktRel *st = (PktRel *)link;
    int got = 0;
    PktTransport *tr = st->tr;
    NetConn *nc = st->conn;

    if (tr->datagram == 0) {
        int off, r;

        st->rxfill += TR_CALL(tr, read)(nc, (char *)st->rxbuf + st->rxfill, st->rxcap - st->rxfill);
        if ((unsigned int)st->rxfill != 0) {
            off = 0;
            for (;;) {
                r = (int)pktrel_parse_frame(link, &got, (char *)st->rxbuf + off, st->rxfill - off);
                off += r;
                if (r <= 0 || nc->active == 0)
                    break;
            }
            st->rxfill -= off;
            bcopy((char *)st->rxbuf + off, st->rxbuf, st->rxfill);
        }
    } else {
        st->rxfill = TR_CALL(tr, read)(nc, (char *)st->rxbuf, st->rxcap);
        if ((unsigned int)st->rxfill != 0)
            pktrel_parse_frame(link, &got, (char *)st->rxbuf, st->rxfill);
    }
    return got != 0;
}

/* list key function: the sequence stored in node+4 */
/* 0x5771c0 */
int pktrel_node_get_seq(void *node)
{
    return NSEQ(node);
}

/* elist_foreach callback over the sent list: count down resend timers and resend due frames; ctx = {link, budget} */
/* 0x5771d0 */
int pktrel_node_resend_cb(int *node, void *vctx)
{
    int *n = node;
    PktRelResendCtx *ctx = (PktRelResendCtx *)vctx;

    if (NCNT(n) > 0)
        NCNT(n)--;
    if (NCNT(n) > 0)
        return 1;
    if (ctx->budget <= 0)
        return 1;
    ctx->budget--;
    if (!pktrel_send_data_frame(node, ctx->link))
        ctx->budget = 0;
    return 1;
}

/* transport service callback: pump rx, move in-order frames to the layer above, resend on nack/timeout */
/* 0x577220 */
void pktrel_service(NetConn *conn)
{
    NetConn *nc = conn;
    PktRel *st;
    PktTransport *tr;
    int pumped;
    int *node;
    int wanted;

    if (nc->active == 0)
        return;
    st = (PktRel *)nc->link_state;
    tr = st->tr;
    st->resync = 0;
    do {
        pumped = 0;
        if (TR_CALL(tr, poll)(nc))
            pumped = pktrel_pump_rx(st);
        node = elist_remove_by_key(st->list_rxq, st->expect_seq);
        while (node != NULL) {
            if (layer_notify_recv(conn, (char *)node + NO(0x12), ((unsigned char *)node)[NO(0xd)]) == 0) {
                elist_insert_sorted(st->list_rxq, node);
                goto done_pump;
            }
            {
                int tok = elist_lock(st->list_sent);
                unsigned int s = st->rx_node_seq;

                st->rx_node_seq = s + 1;
                NSEQ(node) = s;
                st->expect_seq++;
                elist_unlock2(st->list_sent, tok);
            }
            NCNT(node) = 0;
            elist_insert_sorted(st->list_rxfree, node);
            node = elist_remove_by_key(st->list_rxq, st->expect_seq);
        }
    } while (pumped);
done_pump:
    if (st->flag12 == 0) {
        unsigned int k = elist_head_key(st->list_rxq);

        wanted = !(k == 0xffffffffu || k == st->expect_seq);
        st->flag12 = 1;
    } else {
        wanted = 0;
    }
    if (st->resync != 0 || wanted) {
        node = elist_get_nth(st->list_rxfree, 0);
        if (node != NULL)
            pktrel_nack_if_due(node, st);
    }
}

/* open the link; with conn == NULL only returns the buffer size needed */
/* 0x577360 */
int pktrel_open(NetConn *conn, void *transport, unsigned int maxlen, unsigned char window_log2)
{
    NetConn *nc = conn;
    PktTransport *tr = (PktTransport *)transport;
    PktRel *st;
    int ml = (int)maxlen;
    int n, w, cap, nsz, total, cnt;
    int owns = 0, aborted = 0;
    PktConnVFn saved_cb;
    unsigned char *node;

    if (ml < 6)
        ml = 6;
    if (tr->min_buf > ml)
        ml = tr->min_buf;
    n = 1 << (window_log2 & 31);
    w = n / 2 - 1;
    cap = 0x100;
    if (tr->datagram == 0)
        cap = 0x200;
    nsz = (ml + NO(0x15)) & ~NODE_AM;
    total = (w + 1 + w) * nsz + sizeof(PktRel) + cap;
    if (nc == NULL)
        return total;
    st = (PktRel *)nc->link_state;
    if (st == NULL) {
        st = (PktRel *)mem_alloc("PKTBUF", total, g_heap_default_flags);
        owns = 1;
    }
    if (st == NULL)
        return 0;
    ELINK(nc) = 0;             /* the list link (ELINK, D34) */
    nc->active = 0;
    nc->link_state = st;
    saved_cb = (PktConnVFn)nc->on_closed_cb;
    nc->on_closed_cb = (void (*)(void))(uintptr_t)netconn_default_callback;
    st->conn = nc;
    st->maxlen = ml;
    st->timeout = nc->timeout_a;
    st->owns = (unsigned char)owns;
    st->tr = tr;
    st->link_id = (unsigned char)DAT_005c7a10;
    DAT_005c7a10++;
    st->rx_seen = 0;
    st->lock = cs_create();
    st->next_seq = 1;
    st->acked = 0;
    elist_init(st->list_free, 0, 0);
    elist_init(st->list_sent, pktrel_node_get_seq, st);
    st->expect_seq = 1;
    st->rx_node_seq = 1;
    elist_init(st->list_rxfree, pktrel_node_get_seq, st);
    elist_init(st->list_rxq, pktrel_node_get_seq, st);
    node = (unsigned char *)st + sizeof(PktRel);
    cnt = w;
    while (--cnt != -1) {
        int *nd = (int *)node;

        ELINK(nd) = 0;         /* the node's list link (ELINK, D34) */
        NSEQ(nd) = 0;
        node += nsz;
        NCNT(nd) = 0;
        elist_push_front(st->list_free, nd);
    }
    cnt = w;
    while (--cnt != -1) {
        int *nd = (int *)node;
        unsigned int s;

        ELINK(nd) = 0;         /* the node's list link (ELINK, D34) */
        node += nsz;
        s = st->rx_node_seq;
        st->rx_node_seq = s + 1;
        NSEQ(nd) = s;
        NCNT(nd) = 0;
        elist_insert_sorted(st->list_rxfree, nd);
    }
    st->rxfill = 0;
    st->scratch = node;
    st->rxbuf = node + nsz;
    st->rxcap = cap;
    if (TR_CALL(tr, open)(nc, (void *)(uintptr_t)pktrel_service)) {
        nc->active = 1000000000;
        elist_push_front((&g_conn_list_open), (int *)nc);
        do {
            if (thread_is_current(0)) {
                if ((int)timer_run_ticks(1) < 0)
                    aborted = 1;
                else
                    aborted = ((PktConnFn)nc->cancel_cb)(nc) != 0;
            } else {
                thread_sleep_ticks(1);
                aborted = ((PktConnFn)nc->cancel_cb)(nc) != 0;
            }
            if (nc->active != 0)
                nc->active = 1000000000;
        } while (nc->active != 0 && st->rx_seen == 0 && !aborted);
        if (nc->active == 0 || aborted) {
            nc->active = 0;
            TR_CALL(tr, close)(nc);
        }
    }
    if (nc->active != 0 && !aborted) {
        nc->active = g_net_timeout;
        nc->on_closed_cb = (void (*)(void))saved_cb;
        return st != NULL;
    }
    elist_remove((&g_conn_list_open), (int *)nc);
    elist_remove((&g_conn_list_closing), (int *)nc);
    if (owns) {
        mem_free(st);
        nc->link_state = NULL;
    }
    return 0;
}

/* send data; bit 31 of lenflags = unreliable (stack frame, no resend), low 24 bits = length */
/* 0x5776b0 */
int pktrel_send(NetConn *conn, unsigned char *data, unsigned int lenflags)
{
    NetConn *nc = conn;
    PktRel *st;
    int reliable = (lenflags & 0x80000000u) == 0;
    unsigned int len = lenflags & 0xffffff;
    int *frame;
    int ret = 0;

    if (nc == NULL || nc->active == 0)
        return 0;
    st = (PktRel *)nc->link_state;
    if (reliable) {
        frame = elist_pop_front(st->list_free);
    } else {
        unsigned int sz = (((len + 0x15) & ~3u) + 3) & ~3u;

        frame = (sz < (unsigned int)nfs4_stackavail()) ? (int *)alloca(sz) : NULL;
    }
    if (frame != NULL) {
        pktrel_build_data_frame(frame, st, data, len, reliable);
        if (pktrel_send_data_frame(frame, st) || reliable)
            ret = 1;
        if (reliable)
            elist_insert_sorted(st->list_sent, frame);
    }
    return ret;
}

/* 1 when a free tx node exists and the transport has room for a maximum-size frame */
/* 0x577770 */
int pktrel_can_send(NetConn *conn)
{
    NetConn *nc = conn;
    PktRel *st = (PktRel *)nc->link_state;

    if (elist_count(st->list_free) == 0)
        return 0;
    return TR_CALL(st->tr, tx_free)(nc) >= st->maxlen + 6;
}

/* timer tick: drop on timeout/dead transport, else bump the resend tick and keepalive when idle */
/* 0x5777b0 */
int pktrel_keepalive_tick(NetConn *conn)
{
    NetConn *nc = conn;
    PktRel *st = (PktRel *)nc->link_state;
    PktRelResendCtx ctx;
    int t;

    nc->active--;
    if (nc->active == 0)
        nc->active = ((PktConnFn)nc->aux_cb)(nc);
    if (nc->active == 0 || !TR_CALL(st->tr, alive)(nc)) {
        pktrel_drop_connection(st);
        return 1;
    }
    ctx.link = st;
    ctx.budget = ++st->resend_tick;
    elist_foreach3(st->list_sent, (void *)(uintptr_t)pktrel_node_resend_cb, &ctx);
    t = st->timeout;
    st->timeout = t - 1;
    if (t <= 0)
        pktrel_send_control(st->scratch, st, 0xfb);
    return 1;
}

/* close the link: send disconnect frames, close the transport, release the state block */
/* 0x577840 */
int pktrel_close(NetConn *conn)
{
    NetConn *nc = conn;
    PktRel *st;
    PktTransport *tr;
    int n;

    if (nc == NULL || nc->link_state == NULL)
        return 0;
    st = (PktRel *)nc->link_state;
    tr = st->tr;
    if (elist_remove((&g_conn_list_open), (int *)nc)) {
        if (nc->active != 0) {
            nc->active = 0;
            n = 4;
            for (;;) {
                n--;
                if (n == -1)
                    break;
                if (!TR_CALL(tr, alive)(nc))
                    break;
                if (pktrel_send_control(st->scratch, st, 0xff)) {
                    n = 0;
                } else if (thread_is_current(0)) {
                    timer_wait_ticks(1);
                } else {
                    thread_sleep_ticks(1);
                }
            }
            if (thread_is_current(0))
                timer_wait_ticks(3);
            else
                thread_sleep_ticks(3);
            TR_CALL(tr, close)(nc);
        }
        elist_push_front((&g_conn_list_closing), (int *)nc);
    }
    if (!elist_remove((&g_conn_list_closing), (int *)nc))
        return 0;
    elist_destroy_lock(st->list_free);
    elist_destroy_lock(st->list_sent);
    elist_destroy_lock(st->list_rxfree);
    elist_destroy_lock(st->list_rxq);
    cs_destroy(st->lock);
    if (st->owns != 0) {
        mem_free(st);
        nc->link_state = NULL;
    }
    return 1;
}
