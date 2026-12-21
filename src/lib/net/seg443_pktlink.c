/* seg443: pktlink, framed packet link over a byte/datagram transport (sync 0xfe, len, CRC16), data/control frames and rx pump. */
#include "nfs4.h"
#include <string.h>
#include <strings.h>

/* transport vtable (the unsigned int *transport argument of pktlink_open / pktrel_open) */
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

typedef int (*PktConnFn)(NetConn *c);
typedef void (*PktConnVFn)(NetConn *c);


/* store the big-endian CRC16 of the whole frame (crc field zeroed first) at +2 */
/* 0x576510 */
void pktlink_set_crc(PktLinkHeader *pkt, int len)
{
    unsigned int crc;

    pkt->crc_lo = 0;
    pkt->crc_hi = pkt->crc_lo;
    crc = crc16_calc((unsigned char *)pkt, len);
    pkt->crc_lo = (unsigned char)crc;
    pkt->crc_hi = (unsigned char)((int)crc >> 8);
}

/* 1 when the stored CRC16 matches the recomputed one (note: recomputing overwrites the CRC field) */
/* 0x576540 */
int pktlink_check_crc(PktLinkHeader *pkt, int len)
{
    unsigned short stored;

    stored = (unsigned short)(pkt->crc_hi | (pkt->crc_lo << 8));
    pktlink_set_crc(pkt, len);
    return stored == *(unsigned short *)&pkt->crc_hi;
}

/* sync byte, length, payload copy at +4 (the CRC is set by pktlink_send_frame) */
/* 0x576570 */
void pktlink_build_data_frame(unsigned char *buf, PktLinkState *link, unsigned char *data, int len)
{
    (void)link;
    buf[0] = 0xfe;
    buf[1] = (unsigned char)len;
    bcopy(data, buf + 4, len);
}

/* write a built frame to the transport if it has room; 1 when fully written */
/* 0x576590 */
int pktlink_send_frame(unsigned char *frame, PktLinkState *link)
{
    PktLinkState *st = link;
    NetConn *nc = st->conn;
    PktTransport *tr = (PktTransport *)st->transport;
    unsigned int total = frame[1] + 4;

    if (TR_CALL(tr, tx_free)(nc) < total)
        return 0;
    pktlink_set_crc((PktLinkHeader *)frame, total);
    tr = (PktTransport *)st->transport;
    return TR_CALL(tr, write)(nc, frame, total) == total;
}

/* send a 4-byte control frame (code in the length byte; 0xff = disconnect, 0 = keepalive) */
/* 0x5765f0 */
int pktlink_send_ctrl(PktLinkState *link, unsigned char code)
{
    PktLinkState *st = link;
    NetConn *nc = st->conn;
    PktTransport *tr = (PktTransport *)st->transport;
    unsigned char f[4];

    if (TR_CALL(tr, tx_free)(nc) < 4)
        return 0;
    f[0] = 0xfe;
    f[1] = code;
    pktlink_set_crc((PktLinkHeader *)f, 4);
    tr = (PktTransport *)st->transport;
    return TR_CALL(tr, write)(nc, f, 4) == 4;
}

/* take the connection out of the open list, close the transport and call the closed callback */
/* 0x576660 */
void pktlink_drop_connection(PktLinkState *conn)
{
    NetConn *nc = conn->conn;
    PktTransport *tr;

    if (!elist_remove((&g_conn_list_open), (int *)nc))
        return;
    nc->active = 0;
    tr = (PktTransport *)conn->transport;
    TR_CALL(tr, close)(nc);
    ((PktConnVFn)nc->on_closed_cb)(nc);
    elist_push_front((&g_conn_list_closing), (int *)nc);
}

/* find and handle one frame in buf[0..len); returns the number of bytes consumed (or skipped) */
/* 0x5766a0 */
unsigned int pktlink_parse_frame(PktLinkState *conn, int *got, char *buf, unsigned int len)
{
    PktLinkState *st = conn;
    NetConn *nc = st->conn;
    PktTransport *tr = (PktTransport *)st->transport;
    unsigned int pos = 0;
    PktLinkHeader *pkt;
    unsigned int plen, total;

    (void)got;   /* the pktlink layer never counts frames (pktrel does) */

    if (tr->datagram == 0) {
        char *p;
        for (p = buf; p < buf + len && *p != (char)0xfe; p++)
            pos++;
    }
    pkt = (PktLinkHeader *)(buf + pos);
    if (pkt->sync != 0xfe)
        return len;
    if (pos + 4 > len)
        return pos;
    plen = pkt->len;
    if (plen > st->bufsize)
        return pos + (plen == 0xfe ? 1 : 2);
    total = pos + 4 + plen;
    if (total > len)
        return pos;
    total -= pos;
    if (!pktlink_check_crc(pkt, total))
        return pos + 2;
    if (nc->active != 0) {
        nc->active = g_net_timeout;
        st->rx_seen = 1;
    }
    pos += total;
    if (pkt->len == 0xff) {
        pktlink_drop_connection(conn);
        return pos;
    }
    if (pkt->len == 0)
        return pos;
    layer_notify_recv(nc, (char *)pkt + 4, pkt->len);
    return pos;
}

/* read from the transport into the rx buffer and parse every complete frame; 1 when got set (never here) */
/* 0x576770 */
int pktlink_pump_rx(PktLinkState *conn)
{
    PktLinkState *st = conn;
    int got = 0;
    NetConn *nc = st->conn;
    PktTransport *tr = (PktTransport *)st->transport;
    unsigned int rem, off, r;

    if (tr->datagram != 0)
        st->unk_1c = 0;
    if ((unsigned int)st->max_payload > (unsigned int)st->unk_1c)
        st->unk_1c += TR_CALL(tr, read)(nc, (char *)st->frame_buf + st->unk_1c, st->max_payload - st->unk_1c);
    if (st->unk_1c != 0) {
        rem = st->unk_1c;
        off = 0;
        for (;;) {
            r = pktlink_parse_frame(conn, &got, (char *)st->frame_buf + off, rem);
            if (tr->datagram != 0 || r == 0)
                break;
            rem -= r;
            off += r;
            if (nc->active == 0)
                break;
        }
        if (tr->datagram == 0 && off != 0) {
            bcopy((char *)st->frame_buf + off, st->frame_buf, rem);
            st->unk_1c = rem;
        }
    }
    return got != 0;
}

/* transport service callback: pump while the transport reports data */
/* 0x576840 */
void pktlink_service(NetConn *conn)
{
    NetConn *nc = conn;
    PktLinkState *st = (PktLinkState *)nc->link_state;
    PktTransport *tr = (PktTransport *)st->transport;

    if (nc->active == 0)
        return;
    do {
        if (!TR_CALL(tr, poll)(nc))
            return;
    } while (pktlink_pump_rx(st));
}

/* open the link; with conn == NULL only returns the buffer size needed */
/* 0x576870 */
int pktlink_open(NetConn *conn, void *transport, unsigned int bufsize)
{
    NetConn *nc = conn;
    PktTransport *tr = (PktTransport *)transport;
    PktLinkState *st;
    int bs = (int)bufsize;
    int maxp, total, owns = 0, aborted = 0;
    PktConnVFn saved_cb;

    if (bs < 6)
        bs = 6;
    if (bs < tr->min_buf)
        bs = tr->min_buf;
    maxp = 0xfe;
    if (tr->datagram == 0)
        maxp = 0x1fc;
    total = maxp + PSIZE(PktLinkState);   /* the state block, then the frame buffer */
    if (nc == NULL)
        return total;
    st = (PktLinkState *)nc->link_state;
    if (st == NULL) {
        st = (PktLinkState *)mem_alloc("PKTBUF", total, g_heap_default_flags);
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
    st->bufsize = bs;
    st->timeout = nc->timeout_a;
    st->rx_seen = 0;
    st->owns_buffer = (unsigned char)owns;
    st->link_id = (short)DAT_005c79f4;
    DAT_005c79f4++;
    st->transport = tr;
    st->lock = cs_create();
    st->unk_1c = 0;
    st->frame_buf = (char *)st + PSIZE(PktLinkState);
    st->max_payload = maxp;
    if (TR_CALL(tr, open)(nc, (void *)(uintptr_t)pktlink_service)) {
        nc->active = 1000000000;
        elist_push_front((&g_conn_list_open), (int *)nc);
        do {
            if (thread_is_current(0)) {
                if ((int)timer_run_ticks(1) < 0)
                    aborted = 1;
                else
                    aborted = ((PktConnFn)nc->cancel_cb)(nc) != 0;
            } else {
                thread_sleep(1);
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

/* send a data frame (len in the low 24 bits); 0 when the connection is not active */
/* 0x576a50 */
int pktlink_send(NetConn *conn, unsigned char *data, unsigned int len)
{
    NetConn *nc = conn;
    unsigned char frame[256];
    PktLinkState *st;

    len &= 0xffffff;
    if (nc == NULL || nc->active == 0)
        return 0;
    st = (PktLinkState *)nc->link_state;
    pktlink_build_data_frame(frame, st, data, len);
    pktlink_send_frame(frame, st);
    return 1;
}

/* 1 when the transport has room for a maximum-size frame */
/* 0x576aa0 */
int pktlink_can_send(NetConn *conn)
{
    NetConn *nc = conn;
    PktLinkState *st = (PktLinkState *)nc->link_state;
    PktTransport *tr = (PktTransport *)st->transport;

    return TR_CALL(tr, tx_free)(nc) >= st->bufsize + 4;
}

/* timer tick: drop the connection when the timeout elapsed or the transport died, else keepalive */
/* 0x576ad0 */
int pktlink_keepalive_tick(NetConn *conn)
{
    NetConn *nc = conn;
    PktLinkState *st = (PktLinkState *)nc->link_state;
    PktTransport *tr;
    int t;

    nc->active--;
    if (nc->active == 0)
        nc->active = ((PktConnFn)nc->aux_cb)(nc);
    if (nc->active == 0 || !TR_CALL(tr = (PktTransport *)st->transport, alive)(nc)) {
        pktlink_drop_connection(st);
        return 1;
    }
    t = st->timeout;
    st->timeout = t - 1;
    if (t <= 0)
        pktlink_send_ctrl(st, 0);
    return 1;
}

/* close the link: send disconnect frames, close the transport, release the state block */
/* 0x576b30 */
int pktlink_close(NetConn *conn)
{
    NetConn *nc = conn;
    PktLinkState *st;
    PktTransport *tr;
    int n;

    if (nc == NULL || nc->link_state == NULL)
        return 0;
    st = (PktLinkState *)nc->link_state;
    tr = (PktTransport *)st->transport;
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
                if (pktlink_send_ctrl(st, 0xff))
                    n = 0;
                else
                    timer_wait_ticks(1);
            }
            timer_wait_ticks(3);
            TR_CALL(tr, close)(nc);
        }
        elist_push_front((&g_conn_list_closing), (int *)nc);
    }
    if (!elist_remove((&g_conn_list_closing), (int *)nc))
        return 0;
    cs_destroy(st->lock);
    if (st->owns_buffer != 0) {
        mem_free(st);
        nc->link_state = NULL;
    }
    return 1;
}
