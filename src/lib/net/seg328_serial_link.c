/* seg328: serial link provider interface (serial_link_*): thin wrappers over the serial port driver (seg442). */
#include "nfs4.h"

typedef void (*serial_rx_cb_fn)(NetConn *);

/* link fields: +0x2c,+0x2e,+0x30,+0x32 shorts, +0x38 state, +0x3c port, +0x44 baud, +0x48 parity, +0x4c stop bits, +0x50 data bits */
#define LINK_INT(link, off)   (*(int *)((char *)(link) + (off)))
#define LINK_SHORT(link, off) (*(unsigned short *)((char *)(link) + (off)))

/* open the port from the link settings, switch the modem to command mode; returns link state (1 = connected) */
/* 0x55f430 */
int serial_link_connect(NetConn *link, void *rx_callback)
{
    (*(serial_rx_cb_fn *)&g_serial_rx_cb) = (serial_rx_cb_fn)rx_callback;
    LINK_INT(link, 0x38) = 0;
    g_serial_flag = 0;
    serial_open(LINK_INT(link, 0x3c));
    if (serial_port_valid(LINK_INT(link, 0x3c)) == 0)
        return LINK_INT(link, 0x38);
    serial_set_line(LINK_INT(link, 0x3c), LINK_INT(link, 0x44), LINK_INT(link, 0x48), LINK_INT(link, 0x4c),
                    (char)LINK_INT(link, 0x50));
    serial_flush_rx(LINK_INT(link, 0x3c));
    serial_flush_tx(LINK_INT(link, 0x3c));
    if (modem_enter_command_mode(LINK_INT(link, 0x3c)) == 0) {
        LINK_INT(link, 0x38) = 1;
        return LINK_INT(link, 0x38);
    }
    serial_close(LINK_INT(link, 0x3c));
    return 0;
}

/* close the port, mark the link closed */
/* 0x55f4c0 */
int serial_link_close(NetConn *link)
{
    serial_close(LINK_INT(link, 0x3c));
    LINK_INT(link, 0x38) = 0;
    return 1;
}

/* call the rx callback when bytes are waiting; returns link state */
/* 0x55f4e0 */
int serial_link_poll(NetConn *link)
{
    if ((*(serial_rx_cb_fn *)&g_serial_rx_cb) != NULL) {
        if (serial_link_rx_count(link) != 0)
            (*(serial_rx_cb_fn *)&g_serial_rx_cb)(link);
    }
    return LINK_INT(link, 0x38);
}

/* free space in the tx ring */
/* 0x55f510 */
int serial_link_tx_free(NetConn *link)
{
    return serial_get_tx_free(LINK_INT(link, 0x3c));
}

/* bytes waiting in the rx ring */
/* 0x55f520 */
int serial_link_rx_count(NetConn *link)
{
    return serial_get_rx_count(LINK_INT(link, 0x3c));
}

/* read up to n bytes; the (never negative in practice) result is returned as its absolute value */
/* 0x55f530 */
int serial_link_read(NetConn *link, unsigned char *buf, int n)
{
    int r = serial_read(LINK_INT(link, 0x3c), n, buf);

    if (r < 0)
        return -r;
    return r;
}

/* write n bytes only if they all fit */
/* 0x55f560 */
int serial_link_write(NetConn *link, unsigned char *buf, int n)
{
    return serial_write_atomic(LINK_INT(link, 0x3c), n, buf);
}

/* like modem_link_open: default timeouts from the timer rate, link kind 3, register through netconn_open */
/* 0x55f580 */
int serial_link_open(NetConn *link, int arg, int variant)
{
    int rate = g_timer_rate_hz;
    char *prov = ((variant & 0xff) != 0) ? (&g_serial_prov_b) : (&g_serial_prov_a);

    if (link != 0) {
        if (LINK_SHORT(link, 0x2e) == 0)
            LINK_SHORT(link, 0x2e) = (unsigned short)(rate / 16);
        if (LINK_SHORT(link, 0x30) == 0)
            LINK_SHORT(link, 0x30) = (unsigned short)(rate / 10);
        if (LINK_SHORT(link, 0x32) == 0)
            LINK_SHORT(link, 0x32) = (unsigned short)(rate / 10);
        LINK_SHORT(link, 0x2c) = 3;
    }
    g_timer_rate_hz = rate;
    return netconn_open(link, prov, NFS4_BLK(g_serial_ops_table), arg, variant);   /* a table of the block (R09b) */
}
