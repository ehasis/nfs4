/* seg310: IPX transport provider of the network library (IPX sockets on top of the seg422 NetSock layer,
   address parse/format, session advertising over IPX broadcasts). */
#include "nfs4.h"
#include <string.h>
#include <stdlib.h>
#include "plat_win32.h"

/* ---- winsock calls go through the game's import thunks (jmp [IAT]) ---- */
typedef unsigned short (__stdcall *u16_u16_fn)(unsigned short);
typedef unsigned int (__stdcall *socket_fn)(int, int, int);
typedef int (__stdcall *setsockopt_fn)(unsigned int, int, int, const void *, int);
typedef int (__stdcall *sendto_fn)(unsigned int, const void *, int, int, const void *, int);
typedef int (__stdcall *recvfrom_fn)(unsigned int, void *, int, int, void *, int *);
typedef int (__stdcall *select_fn)(int, void *, void *, void *, void *);
typedef int (__stdcall *bind_fn)(unsigned int, const void *, int);
typedef int (__stdcall *getsockname_fn)(unsigned int, void *, int *);
typedef int (__stdcall *closesocket_fn)(unsigned int);
typedef int (__stdcall *WSAStartup_fn)(unsigned short, void *);
typedef int (__stdcall *WSACleanup_fn)(void);
/* the SDL build: the sockets of the platform layer (plat_net.h, spec R03b T04) */
#include "plat_net.h"
#define THUNK_recvfrom     ((recvfrom_fn)sdln_recvfrom)
#define THUNK_select       ((select_fn)sdln_select)
#define THUNK_getsockname  ((getsockname_fn)sdln_getsockname)
#define THUNK_bind         ((bind_fn)sdln_bind)
#define THUNK_sendto       ((sendto_fn)sdln_sendto)
#define THUNK_htons        ((u16_u16_fn)sdln_htons)
#define THUNK_setsockopt   ((setsockopt_fn)sdln_setsockopt)
#define THUNK_closesocket  ((closesocket_fn)sdln_closesocket)
#define THUNK_WSACleanup   ((WSACleanup_fn)sdln_WSACleanup)
#define THUNK_socket       ((socket_fn)sdln_socket)
#define THUNK_WSAStartup   ((WSAStartup_fn)sdln_WSAStartup)

#define BE16(v)       ((unsigned short)((((v) & 0xff) << 8) | (((v) >> 8) & 0xff)))
#define IPX_PORT      0x452                                 /* IPX discovery socket */
#define IPX_SERVER_ID 0x08be                                /* object/server type of the game */

/* advertising state (.bss) */

typedef int (*queue_send_fn)(NetSock *, NetPeerAddr *, char, void *, int);

/* socket object for IPX: AF_IPX dgram socket (broadcast sockopts) wrapped by sock_create bound to 'port';
   NULL (socket closed) if sock_create fails */
/* 0x557b10 */
NetSock *ipx_create_socket_object(int port, void *owner, void *cb)
{
    unsigned char sa[14];
    int one, zero;
    unsigned int s;
    NetSock *sock = NULL;

    s = THUNK_socket(6, 2, 1000);
    if (s != 0xffffffff) {
        one = 1;
        THUNK_setsockopt(s, 0xffff, 0x20, &one, 4);
        zero = 0;
        THUNK_setsockopt(s, 0xffff, 0x400f, &zero, 4);
        THUNK_setsockopt(s, 1000, 0x400f, &zero, 4);
        memset(sa, 0, 14);
        *(short *)sa = 6;
        *(unsigned short *)(sa + 12) = THUNK_htons((unsigned short)port);
        sock = (NetSock *)sock_create(owner, cb, s, 1, 14, sa);
        if (sock == NULL)
            THUNK_closesocket(s);
    }
    return sock;
}

/* returns sock->local_port (+0x38) */
/* 0x557c00 */
int ipx_get_field_38(NetSock *sock)
{
    return sock->local_port;
}

/* start advertising for this socket: ipx_start_advertise(sock, sock+8 (local address), name) */
/* 0x557c10 */
int ipx_start_advertise_for_conn(NetSock *sock, char *name)
{
    return ipx_start_advertise(sock, (int *)((char *)sock + 8), name);
}

/* set the advert name (sock+0x3c, 0x30 bytes, strncpy) and broadcast a discovery request */
/* 0x557c30 */
int ipx_set_advert_name_and_broadcast(NetSock *sock, char *name)
{
    strncpy((char *)sock + 0x3c, name, 0x30);
    return ipx_send_discovery_broadcast(sock->socket);
}

/* "n n n ... n" (10 numbers, base auto) -> 10 address bytes (net 4 + node 6) + big-endian socket at +10.
   Zeroes 0x14 bytes. 0 on a value outside 0..255 or fewer than 10 fields. */
/* 0x557c60 */
int ipx_parse_address(void *self, char *str, int port, unsigned char *out)
{
    unsigned char *p = out;
    char *end;
    int count = 0;
    int v;

    (void)self;
    memset(out, 0, 0x14);
    while (*str != '\0') {
        v = strtol(str, &end, 0);
        if (str != end) {
            if (v < 0 || v > 255)
                return 0;
            *p = (unsigned char)v;
        }
        p++;
        count++;
        str = end + 1;
        if (count >= 10)
            break;
    }
    if (count < 10)
        return 0;
    *(unsigned short *)(out + 10) = BE16((unsigned int)port & 0xffff);
    return 1;
}

/* 10 address bytes -> "0x.. 0x.. ... " (hex words with trailing space), *port = big-endian socket at +10 */
/* 0x557ce0 */
int ipx_format_address(void *self, unsigned char *addr, char *out, unsigned int *port)
{
    int i;

    (void)self;
    for (i = 0; i < 10; i++) {
        *out++ = '0';
        *out++ = 'x';
        nfs4_itoa(addr[i], out, 16);
        while (*out != '\0')
            out++;
        *out++ = ' ';
        *out = '\0';
    }
    *port = (unsigned int)((addr[10] << 8) | addr[11]);
    return 1;
}

/* equal if the 8 bytes at +4 (node + socket part) match */
/* 0x557d50 */
int ipx_address_equal(void *self, unsigned char *a, unsigned char *b)
{
    (void)self;
    return memcmp(a + 4, b + 4, 8) == 0 ? 1 : 0;
}

/* register the IPX provider in the provider tables when WSAStartup and a test socket work */
/* 0x557d80 */
void ipx_register_provider(char *name)
{

    if ((*(CRITICAL_SECTION * *)&g_thread_create_cs) == NULL)
        (*(CRITICAL_SECTION * *)&g_thread_create_cs) = (CRITICAL_SECTION *)cs_create();
    /* the SDL build has no IPX (spec R03b D1): the provider is never registered, as on a system without IPX, and
       the "ipx" button of the connection screen stays disabled */
    (void)name;
}

/* broadcast the 4-byte discovery request {0,1,0x08,0xbe} to IPX node ff:ff:ff:ff:ff:ff port 0x452;
   1 if sendto succeeded */
/* 0x557e40 */
int ipx_send_discovery_broadcast(int sock)
{
    unsigned char sa[14];
    unsigned char pkt[4];
    int r;

    *(short *)sa = 6;
    *(unsigned short *)(sa + 12) = THUNK_htons(IPX_PORT);
    memset(sa + 2, 0xff, 4);
    memset(sa + 6, 0xff, 6);
    *(unsigned short *)pkt = BE16(1);
    *(unsigned short *)(pkt + 2) = BE16(IPX_SERVER_ID);
    CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    r = THUNK_sendto((unsigned int)sock, pkt, 4, 0, sa, 14);
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    return r != -1 ? 1 : 0;
}

/* process a received IPX discovery reply (called from sock_recv_packet when the socket has an advert name):
   sender socket must be 0x452 and the packet type 2; every 0x40-byte record of type 0x08be whose name equals
   sock+0x3c answers through the reply callback (sock_queue_send(sock, addr, 'w', name, strlen+1)).
   Returns 1 if the packet was a discovery reply (consumed), else 0. */
/* 0x557f00 */
int ipx_handle_discovery_reply(NetSock *sock, unsigned char *sa, unsigned char *buf, int len)
{
    unsigned char *rec;
    unsigned int count;

    if (THUNK_htons(IPX_PORT) != *(unsigned short *)(sa + 0xc))
        return 0;
    if (BE16(*(unsigned short *)buf) != 2)
        return 0;
    rec = buf + 2;
    count = (unsigned int)(len - 2) >> 6;
    while (count != 0) {
        count--;
        if (BE16(*(unsigned short *)rec) == IPX_SERVER_ID) {
            if (strncmp((char *)rec + 2, (char *)sock + 0x3c, 0x30) == 0)
                (*(queue_send_fn *)&g_ptr_queue_send)(sock, (NetPeerAddr *)(rec + 0x32), 0x77, rec + 2,
                               (int)strlen((char *)rec + 2) + 1);
        }
        rec += 0x40;
    }
    return 1;
}

/* send the advert packet (0x42 bytes) from the advert socket to sa, under the global CS */
/* 0x557ff0 */
void ipx_send_advert_packet(void *sa)
{
    CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
    THUNK_sendto(g_adv_socket, (&g_adv_pkt), 0x42, 0, sa, 14);
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
}

/* 4-byte request {be16 1, be16 0x08be or 0xffff}; the 2nd argument (edx) is only clobbered by the original */
/* 0x558030 */
int ipx_is_discovery_query(unsigned char *buf, int len)
{
    unsigned int type = (buf[0] << 8) | buf[1];
    unsigned int id = (buf[2] << 8) | buf[3];

    (void)len;
    if (type == 1 && (id == IPX_SERVER_ID || id == 0xffff))
        return 1;
    return 0;
}

/* advert socket: AF_IPX dgram, broadcast options (all three with value 1), bound to IPX socket 0x452;
   sa receives the bound address (getsockname must give 14 bytes). Returns the socket or -1 */
/* 0x5580a0 */
unsigned int ipx_create_advert_socket(void *sa)
{
    int one, len;
    unsigned int s;

    s = THUNK_socket(6, 2, 1000);
    if (s == 0xffffffff)
        return 0xffffffff;
    one = 1;
    THUNK_setsockopt(s, 0xffff, 0x20, &one, 4);
    THUNK_setsockopt(s, 0xffff, 0x400f, &one, 4);
    THUNK_setsockopt(s, 1000, 0x400f, &one, 4);
    memset(sa, 0, 14);
    *(short *)sa = 6;
    *(unsigned short *)((char *)sa + 12) = THUNK_htons(IPX_PORT);
    if (THUNK_bind(s, sa, 14) == 0) {
        len = 14;
        if (THUNK_getsockname(s, sa, &len) == 0 && len == 14)
            return s;
    }
    THUNK_closesocket(s);
    return 0xffffffff;
}

/* advert thread: answers discovery queries (select + recvfrom on the advert socket, reply with the advert
   packet) and re-broadcasts the advert every 60 s; on exit it broadcasts a "going away" packet (tail 0x1000)
   if it ever broadcast. The select timeout uses the ABSOLUTE tick (+4) split into sec/usec (original quirk). */
/* 0x558190 */
void ipx_advert_thread(void)
{
    struct { unsigned int count; unsigned int fd[64]; } fds;
    struct { int sec; int usec; } tv;
    unsigned char buf[0x200];
    unsigned char from[16];
    unsigned char bcast[16];
    unsigned int next;
    int fromlen, r, n;
    int sent = 0;

    next = timer_get_tick_ms() + 4;
    *(short *)bcast = 6;
    *(unsigned short *)(bcast + 12) = THUNK_htons(IPX_PORT);
    memset(bcast + 2, 0, 4);
    memset(bcast + 6, 0xff, 6);
    g_adv_running = 1;
    do {
        fds.fd[0] = g_adv_socket;
        tv.sec = (int)next / 1000;
        tv.usec = ((int)next % 1000) * 1000;
        fds.count = 1;
        r = THUNK_select(0, &fds, NULL, NULL, &tv);
        if (r == -1) {
            g_adv_running = 0;
            break;
        }
        if (r != 0) {
            fromlen = 0x10;
            CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            n = THUNK_recvfrom(g_adv_socket, buf, 0x200, 0, from, &fromlen);
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            if (n == 4 && ipx_is_discovery_query(buf, n) != 0)
                ipx_send_advert_packet(from);
        }
        if (g_adv_running != 0 && next < timer_get_tick_ms()) {
            sent = 1;
            ipx_send_advert_packet(bcast);
            next = timer_get_tick_ms() + 60000;
        }
    } while (g_adv_running != 0);
    if (sent) {
        g_adv_pkt_tail = BE16(0x10);
        ipx_send_advert_packet(bcast);
    }
    g_adv_done = 1;
}

/* start advertising: advert socket, packet {be16 2, be16 0x08be, name[0x30], 12-byte address, be16 1} and the
   advert thread; waits until it runs (or died). Returns the running flag */
/* 0x558360 */
int ipx_start_advertise(void *value, int *addr, char *name)
{
    void *th;

    if (g_adv_running == 0) {
        g_adv_socket = ipx_create_advert_socket((&g_adv_sockaddr));
        if (g_adv_socket != 0xffffffff) {
            *(void **)&g_adv_value = value;     /* a pointer word (spec R09a) */
            *(unsigned short *)(&g_adv_pkt) = BE16(2);
            *(unsigned short *)((&g_adv_pkt) + 2) = BE16(IPX_SERVER_ID);
            g_adv_pkt_tail = BE16(1);
            strncpy((&g_adv_pkt_name), name, 0x30);
            memcpy((&g_adv_pkt_addr), addr, 12);
            g_adv_done = 0;
            CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            th = thread_create(ipx_advert_thread, 0, 1, -1, (&g_adv_thread));
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            while (th != 0 && g_adv_running == 0 && g_adv_done == 0)
                thread_sleep(1);
            if (g_adv_done != 0) {
                THUNK_closesocket(g_adv_socket);
                return g_adv_running;
            }
        }
    }
    return g_adv_running;
}

/* stop advertising: clear the flag, close the socket, wait for the thread to finish; returns 1 */
/* 0x558470 */
int ipx_stop_advertise(void)
{
    if (g_adv_running != 0) {
        g_adv_running = 0;
        THUNK_closesocket(g_adv_socket);
        while (g_adv_done == 0)
            thread_sleep(1);
    }
    return 1;
}

/* spec R06 T05: was assembly, in a table of the driver: clears byte 0x3c, returns 1 */
/* 0x557c50 */
int ipx_cb_557c50(char *p)
{
    p[0x3c] = 0;
    return 1;
}
