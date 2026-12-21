/* seg422: UDP/IPX datagram socket layer (NetSock): sockaddr <-> peer address conversion, receive/send threads,
   packet queues, socket create/destroy. */
#include "nfs4.h"
#include <string.h>
#include "plat_win32.h"

/* the game's bcopy(src, dst, n) (watcall, overlap-safe, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* ---- winsock calls go through the game's import thunks (jmp [IAT]) ---- */
typedef unsigned short (__stdcall *u16_u16_fn)(unsigned short);
typedef int (__stdcall *sendto_fn)(unsigned int, const void *, int, int, const void *, int);
typedef int (__stdcall *recvfrom_fn)(unsigned int, void *, int, int, void *, int *);
typedef int (__stdcall *bind_fn)(unsigned int, const void *, int);
typedef int (__stdcall *getsockname_fn)(unsigned int, void *, int *);
typedef int (__stdcall *ioctlsocket_fn)(unsigned int, int, unsigned int *);
typedef int (__stdcall *closesocket_fn)(unsigned int);
typedef int (__stdcall *WSAStartup_fn)(unsigned short, void *);
typedef int (__stdcall *WSACleanup_fn)(void);
/* the SDL build: the sockets of the platform layer (plat_net.h, spec R03b T04) */
#include "plat_net.h"
#define THUNK_ntohs        ((u16_u16_fn)sdln_ntohs)
#define THUNK_htons        ((u16_u16_fn)sdln_htons)
#define THUNK_ioctlsocket  ((ioctlsocket_fn)sdln_ioctlsocket)
#define THUNK_recvfrom     ((recvfrom_fn)sdln_recvfrom)
#define THUNK_getsockname  ((getsockname_fn)sdln_getsockname)
#define THUNK_bind         ((bind_fn)sdln_bind)
#define THUNK_sendto       ((sendto_fn)sdln_sendto)
#define THUNK_closesocket  ((closesocket_fn)sdln_closesocket)
#define THUNK_WSACleanup   ((WSACleanup_fn)sdln_WSACleanup)
#define THUNK_WSAStartup   ((WSAStartup_fn)sdln_WSAStartup)

#define SOCK_ADV(s) (*((char *)(s) + 0x3c))              /* nonzero: IPX advert name set (+0x3c, 0x30 bytes) */
#define SOCK_OWNER(s) (*(void **)PSLOT(NetSock, s, 0x4))   /* NetSock.owner: the owner session */
/* match key {addr, sock, owner, chan} of the elist predicates (an int key[4] on the i686; spec R09b: a struct, so
   the pointers have their natural size; SockKey key[1] keeps the i686 code of the array) */
typedef struct SockKey {
    NetPeerAddr *addr;
    NetSock *sock;
    void *owner;
    int chan;
} SockKey;
#define KEY_ADDR(k)   (((SockKey *)(k))->addr)
#define KEY_SOCK(k)   (((SockKey *)(k))->sock)
#define KEY_OWNER(k)  (((SockKey *)(k))->owner)
#define KEY_CHAN(k)   (((SockKey *)(k))->chan)

/* sockaddr -> 20-byte peer address; returns the host-order port. type 0 = IP (sockaddr_in copied as is),
   type 1 = IPX (net 4 + node 6 + socket 2). Other types: 0. */
/* 0x56fa60 */
unsigned short sock_sockaddr_to_peer(NetSock *sock, unsigned char *sockaddr, unsigned char *peer)
{
    NetSock *s = sock;
    if (s->addr_type == 0) {
        bcopy(sockaddr, peer, s->addrlen);
        return THUNK_ntohs(*(unsigned short *)(sockaddr + 2));
    }
    if (s->addr_type != 1)
        return 0;
    bcopy(sockaddr + 2, peer, 4);
    bcopy(sockaddr + 6, peer + 4, 6);
    bcopy(sockaddr + 0xc, peer + 10, 2);
    return THUNK_ntohs(*(unsigned short *)(sockaddr + 0xc));
}

/* inverse of sock_sockaddr_to_peer: family 2 (AF_INET) or 6 (AF_IPX) */
/* 0x56fad0 */
void sock_peer_to_sockaddr(NetSock *sock, unsigned char *peer, short *sa)
{
    NetSock *s = sock;
    if (s->addr_type == 0) {
        bcopy(peer, sa, s->addrlen);
        *sa = 2;
        return;
    }
    if (s->addr_type != 1)
        return;
    bcopy(peer, sa + 1, 4);
    bcopy(peer + 4, sa + 3, 6);
    bcopy(peer + 10, sa + 6, 2);
    *sa = 6;
}

/* broadcast address: IP 255.255.255.255:port, IPX net 0 node ff*6 socket port */
/* 0x56fb30 */
void sock_make_broadcast_addr(NetSock *sock, unsigned short port, short *sa)
{
    NetSock *s = sock;
    if (s->addr_type == 0) {
        sa[0] = 2;
        sa[1] = THUNK_htons(port);
        sa[2] = -1;
        sa[3] = -1;
        memset(sa + 4, 0, 8);
        return;
    }
    if (s->addr_type != 1)
        return;
    sa[0] = 6;
    sa[6] = THUNK_htons(port);
    memset(sa + 1, 0, 4);
    memset(sa + 3, 0xff, 6);
}

/* recvfrom into pkt->buf (0x11a bytes); 1 = packet accepted (channel byte set, source address length right) */
/* 0x56fbb0 */
int sock_recv_packet(NetSock *sock, SockPacket *pkt)
{
    unsigned char from[16];
    int fromlen = 0x10;

    pkt->len = THUNK_recvfrom(sock->socket, pkt->buf, 0x11a, 0, from, &fromlen);
    if (pkt->len > 0) {
        if (sock->addr_type == 1 && SOCK_ADV(sock) != 0 &&
            ipx_handle_discovery_reply(sock, from, pkt->buf, pkt->len) != 0)
            return 0;
        if (*PFIELD(SockPacket, pkt, chan_ptr) != 0 && fromlen == sock->addrlen) {
            sock_sockaddr_to_peer(sock, from, (unsigned char *)&pkt->addr);
            return 1;
        }
        *PFIELD(SockPacket, pkt, chan_ptr) = 0;
        pkt->len = 0;
    }
    return 0;
}

/* elist_remove_first_match predicate; key = {addr, sock, owner, chan}. Original quirk: a channel mismatch
   counts as "match" (1); a channel match needs the provider's address compare to succeed. */
/* 0x56fc50 */
int sock_pkt_match_addr(SockPacket *node, int *key)
{
    if (*PFIELD(SockPacket, node, chan_ptr) == *(unsigned char *)&KEY_CHAN(key)) {
        if (ntrans_prov_vcall_40(KEY_OWNER(key), KEY_ADDR(key), &node->addr) == 0)
            return 0;
    }
    return 1;
}

/* predicate: channel byte match; with an address in key[0] the provider's address compare must succeed too */
/* 0x56fc80 */
int sock_pkt_match_channel(SockPacket *node, int *key)
{
    if (KEY_ADDR(key) == 0)
        return *PFIELD(SockPacket, node, chan_ptr) == *(unsigned char *)&KEY_CHAN(key);
    if (*PFIELD(SockPacket, node, chan_ptr) == *(unsigned char *)&KEY_CHAN(key) &&
        ntrans_prov_vcall_40(KEY_OWNER(key), KEY_ADDR(key), &node->addr) != 0)
        return 1;
    return 0;
}

/* receive thread: takes a buffer from the free pool (or steals the oldest received packet), recvfrom into it,
   queues it and calls the receive callback(owner, &pkt->addr). Runs while sock->running. */
/* 0x56fcd0 */
void sock_recv_thread(NetSock *sock)
{
    SockPacket *pkt;

    sock->recv_thread_alive = 1;
    while (sock->running != 0) {
        pkt = (SockPacket *)elist_pop_front(sock->free_recv_list);
        if (pkt == NULL)
            pkt = (SockPacket *)elist_pop_back(sock->recv_queue);
        if (sock_recv_packet(sock, pkt) == 0) {
            elist_push_front(sock->free_recv_list, (int *)pkt);
            continue;
        }
        elist_push_front(sock->recv_queue, (int *)pkt);
        if (sock->recv_cb != NULL)
            ((void (*)(void *, void *))sock->recv_cb)(SOCK_OWNER(sock), &pkt->addr);
    }
    MEM_PUBLISH();
    sock->recv_thread_alive = 0;
}

/* send thread: creates the wake-up event, drains the send queue with sendto (under the global CS), recycling the
   buffers, and sleeps on the event when idle (idle callback(owner) first). */
/* 0x56fd60 */
void sock_send_thread(NetSock *sock)
{
    short sa[8];
    SockPacket *node;

    sock->send_event = event_create();
    MEM_PUBLISH();                      /* sock_create returns on the flag, and its caller uses the event */
    sock->send_thread_alive = 1;
    if (sock->running != 0) {
        do {
            if (sock->running != 0) {
                if (sock->send_idle_cb != NULL && elist_count(sock->send_queue) == 0)
                    ((void (*)(void *))sock->send_idle_cb)(SOCK_OWNER(sock));
                if (elist_count(sock->send_queue) == 0)
                    event_wait(sock->send_event);
            }
            node = (SockPacket *)elist_pop_back(sock->send_queue);
            while (node != NULL) {
                if (node->broadcast == 0)
                    sock_peer_to_sockaddr(sock, (unsigned char *)&node->addr, sa);
                else   /* port = the short at +0x38 (sign-extended dword read at +0x36 >> 16) */
                    sock_make_broadcast_addr(sock, *(unsigned short *)((char *)sock + 0x38), sa);
                CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
                THUNK_sendto(sock->socket, node->buf, node->len, 0, sa, 0x10);
                CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
                elist_push_front(sock->free_send_list, (int *)node);
                node = (SockPacket *)elist_pop_back(sock->send_queue);
            }
        } while (sock->running != 0);
    }
    event_close(sock->send_event);      /* before the flag: sock_destroy frees sock once it is 0 (the original closes
                                           the event after it, from the freed block; spec R11a T07, D8) */
    MEM_PUBLISH();
    sock->send_thread_alive = 0;
}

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

/* WSAStartup(1.1); returns iMaxUdpDg (0x2000 if 0) or 0 on failure */
/* 0x56fe70 */
unsigned int sock_wsa_startup(void)
{
    WsaData64 wsadata;              /* the original's: 0x190 bytes, iMaxUdpDg at +0x188 */
    unsigned short max_dg;

    if (THUNK_WSAStartup(0x101, &wsadata) != 0)
        return 0;
    max_dg = wsadata.max_udp_dg;
    return max_dg != 0 ? max_dg : 0x2000;
}

/* WSACleanup; 1 on success */
/* 0x56fec0 */
int sock_wsa_cleanup(void)
{
    return THUNK_WSACleanup() == 0 ? 1 : 0;
}

/* create a NetSock around socket s: bind to *name, read back the bound address, fill the 2 x 8 packet pools and
   (owner != 0) start the receive and send threads. Returns NULL (object freed) on bind/getsockname failure.
   Original details kept: ioctlsocket(FIONBIO) is called with 0 (blocking); on failure only 2 of the 4 lists get
   their lock destroyed (+0x70, +0xa8); the 'name' sockaddr is copied as 16 bytes. */
/* 0x56fee0 */
short *sock_create(void *owner, void *cb, unsigned int s, int addr_type, int addrlen, void *name)
{
    NetSock *sock;
    unsigned char sa[16];
    unsigned int mode = 0;
    /* ThreadRec records filled by thread_create_ex: PSIZE(ThreadRec) bytes (0x14 on i686, as the original's stack
       has them). The i686 build keeps the 16 bytes it had (thread_create_ex writes 4 past them: a bug of the
       recompilation, kept so the i686 code stays the same; spec R09b T11); x86-64 gets the whole record */
    /* the thread records that thread_create_ex fills (ThreadRec, 0x14 bytes in the original's layout); until spec
       R09c the i686 build gave each 0x10 bytes (int[4]), and the last word went past it (spec R09c D47) */
    int tid_recv[PSIZE(ThreadRec) / 4];
    int tid_send[PSIZE(ThreadRec) / 4];
    int i;

    sock = (NetSock *)mem_alloc("socket", PSIZE(NetSock), g_heap_default_flags);
    memset(sock, 0, PSIZE(NetSock));
    elist_init(sock->free_recv_list, 0, 0);
    elist_init(sock->free_send_list, 0, 0);
    elist_init(sock->recv_queue, 0, 0);
    elist_init(sock->send_queue, 0, 0);
    THUNK_ioctlsocket(s, (int)0x8004667e, &mode);
    SOCK_OWNER(sock) = owner;
    sock->recv_cb = (void (*)(void))cb;
    sock->socket = s;
    sock->addr_type = addr_type;
    sock->addrlen = addrlen;
    if (THUNK_bind(s, name, addrlen) == 0) {
        memcpy(sa, name, 16);
        if (THUNK_getsockname(s, sa, &sock->addrlen) == 0 && addrlen == sock->addrlen) {
            sock->local_port = (short)sock_sockaddr_to_peer(sock, sa, (unsigned char *)&sock->local_addr);
            for (i = 0; i < 8; i++) {
                PFIELD(SockPacket, &sock->packets[i], chan_ptr) = sock->packets[i].buf;
                PFIELD(SockPacket, &sock->packets[i], data_ptr) = sock->packets[i].buf + 1;
                elist_push_front(sock->free_recv_list, (int *)&sock->packets[i]);
            }
            for (i = 8; i < 16; i++) {
                PFIELD(SockPacket, &sock->packets[i], chan_ptr) = sock->packets[i].buf;
                PFIELD(SockPacket, &sock->packets[i], data_ptr) = sock->packets[i].buf + 1;
                elist_push_front(sock->free_send_list, (int *)&sock->packets[i]);
            }
            if (owner == 0)
                return (short *)sock;
            CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            sock->running = 1;
            thread_create_ex(sock_recv_thread, sock, 0, 2, -1, tid_recv);
            thread_create_ex(sock_send_thread, sock, 0, 2, -1, tid_send);
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
            while (sock->recv_thread_alive == 0 || sock->send_thread_alive == 0)
                thread_sleep(1);
            MEM_CONSUME();
            return (short *)sock;
        }
    }
    elist_destroy_lock(sock->free_recv_list);
    elist_destroy_lock(sock->recv_queue);
    mem_free(sock);
    return NULL;
}

/* stop the threads (running = 0, wake the send thread, close the socket, wait until both exited) and free */
/* 0x570120 */
int sock_destroy(NetSock *sock)
{
    sock->running = 0;
    event_set(sock->send_event);
    THUNK_closesocket(sock->socket);
    while (sock->recv_thread_alive != 0 || sock->send_thread_alive != 0)
        thread_sleep(1);
    MEM_CONSUME();
    elist_destroy_lock(sock->free_recv_list);
    elist_destroy_lock(sock->free_send_list);
    elist_destroy_lock(sock->recv_queue);
    elist_destroy_lock(sock->send_queue);
    mem_free(sock);
    return 1;
}

/* copy the bound local address (20 bytes) */
/* 0x570190 */
int sock_get_local_addr(NetSock *sock, NetPeerAddr *out)
{
    *out = sock->local_addr;
    return 1;
}

/* queue a datagram: channel byte + len bytes of data; addr NULL = broadcast. Returns len, 0 if no free buffer */
/* 0x5701e0 */
int sock_queue_send(NetSock *sock, NetPeerAddr *addr, char chan, void *data, int len)
{
    SockPacket *node;

    node = (SockPacket *)elist_pop_front(sock->free_send_list);
    if (node == NULL)
        return 0;
    node->len = len + 1;
    *PFIELD(SockPacket, node, chan_ptr) = chan;
    bcopy(data, PFIELD(SockPacket, node, data_ptr), len);
    node->broadcast = (addr == NULL);
    if (addr != NULL)
        node->addr = *addr;
    elist_push_front(sock->send_queue, (int *)node);
    event_set(sock->send_event);
    return len;
}

/* take the first received packet that matches (channel byte from *chan_out, address in *addr_out through
   sock_pkt_match_addr), copy source address, channel and up to max payload bytes; returns the byte count */
/* 0x570260 */
unsigned int sock_dequeue_recv(NetSock *sock, NetPeerAddr *addr_out, char *chan_out, void *buf, unsigned int max)
{
    SockKey key[1];
    SockPacket *node;
    int n;

    KEY_ADDR(key) = addr_out;
    KEY_SOCK(key) = sock;
    KEY_OWNER(key) = SOCK_OWNER(sock);
    KEY_CHAN(key) = (unsigned char)*chan_out;
    node = (SockPacket *)elist_remove_first_match(sock->recv_queue, sock_pkt_match_addr, key);
    if (node == NULL) {
        *chan_out = 0;
        return 0;
    }
    n = node->len - 1;
    if (n > (int)max)
        n = (int)max;
    *addr_out = node->addr;
    *chan_out = *PFIELD(SockPacket, node, chan_ptr);
    if (n != 0)
        bcopy(PFIELD(SockPacket, node, data_ptr), buf, n);
    elist_push_front(sock->free_recv_list, (int *)node);
    return n;
}

/* drop every queued received packet that matches (channel, optional address); returns 1 */
/* 0x570310 */
int sock_flush_recv(NetSock *sock, NetPeerAddr *addr, char chan, int unused)
{
    SockKey key[1];
    SockPacket *node;

    (void)unused;   /* ecx: clobbered by the original, so declared */
    KEY_ADDR(key) = addr;
    KEY_SOCK(key) = sock;
    KEY_OWNER(key) = SOCK_OWNER(sock);
    KEY_CHAN(key) = (unsigned char)chan;
    while ((node = (SockPacket *)elist_remove_first_match(sock->recv_queue, sock_pkt_match_channel, key)) != NULL)
        elist_push_front(sock->free_recv_list, (int *)node);
    return 1;
}

/* idle callback of the send thread */
/* 0x570370 */
int sock_set_idle_callback(NetSock *sock, void *fn)
{
    sock->send_idle_cb = (void (*)(void))fn;
    return 1;
}

/* spec R06 T05: were assembly, in the table of the driver: the queues at 0xc4 and 0xa8 */
/* 0x5701b0 */
int sock_cb_queue_empty(char *p)
{
    if (elist_count((int *)(p + 0xc4)) != 0)
        return 0;
    return 1;
}

/* 0x5701d0 */
int sock_cb_queue_count(char *p)
{
    return elist_count((int *)(p + 0xa8));
}
