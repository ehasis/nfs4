/* Differential test of src/platform/sdl_net.c (spec R03b T02): one script of socket operations, the ones the game's TCP
   provider (seg311), local address (seg425) and TCP/IP check (seg127) use and a few more (UDP, errors), run twice
   on loopback: through wsock32 directly and through the sdln_* functions of plat_net.h. Each step writes a line
   with its results, made independent of the run (a socket is "valid"/"invalid", an ephemeral port is "port>0", a
   peer port is compared with the one getsockname gave in the same run); the two traces must be equal. This is the
   contract that another implementation of plat_net.h (R08) must meet. Run by tools/test_sdl_net.sh.
   Since spec R10a T04 the winsock trace is also frozen in tests/unit/ref/sdl_net.txt (written on Windows with
   --write <file>): on Windows both traces are checked against it too, and on Linux, where there is no winsock, the
   trace of the sdln_* functions (src/platform/sdl_net.c over the system's sockets) must be it. The lines that depend on
   the machine (the host name, its addresses) say only what holds everywhere. Until spec R10a the select sets of the
   test had the i686 layout (4-byte sockets), so on x86-64 every select failed, alike on both sides. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock.h>
#else
#include <strings.h>
#define stricmp strcasecmp
#endif
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat_net.h"

typedef struct Api {
    const char *name;
    int (__stdcall *WSAStartup_)(unsigned short, void *);
    int (__stdcall *WSACleanup_)(void);
    int (__stdcall *WSAGetLastError_)(void);
    int (__stdcall *FDIsSet)(int, void *);
    int (__stdcall *socket_)(int, int, int);
    int (__stdcall *closesocket_)(int);
    int (__stdcall *bind_)(int, const void *, int);
    int (__stdcall *listen_)(int, int);
    int (__stdcall *accept_)(int, void *, int *);
    int (__stdcall *connect_)(int, const void *, int);
    int (__stdcall *shutdown_)(int, int);
    int (__stdcall *send_)(int, const void *, int, int);
    int (__stdcall *recv_)(int, void *, int, int);
    int (__stdcall *sendto_)(int, const void *, int, int, const void *, int);
    int (__stdcall *recvfrom_)(int, void *, int, int, void *, int *);
    int (__stdcall *select_)(int, void *, void *, void *, void *);
    int (__stdcall *ioctlsocket_)(int, int, unsigned int *);
    int (__stdcall *setsockopt_)(int, int, int, const void *, int);
    int (__stdcall *getsockname_)(int, void *, int *);
    int (__stdcall *gethostname_)(char *, int);
    void *(__stdcall *gethostbyname_)(const char *);
    unsigned int (__stdcall *inet_addr_)(const char *);
    char *(__stdcall *inet_ntoa_)(unsigned int);
    unsigned short (__stdcall *htons_)(unsigned short);
    unsigned short (__stdcall *ntohs_)(unsigned short);
} Api;

#ifdef _WIN32
/* ---- the winsock side: wsock32 called directly, with the same shapes ---- */
static int __stdcall w_WSAStartup(unsigned short v, void *d) { return WSAStartup(v, (WSADATA *)d); }
static int __stdcall w_WSACleanup(void) { return WSACleanup(); }
static int __stdcall w_WSAGetLastError(void) { return WSAGetLastError(); }
static int __stdcall w_FDIsSet(int s, void *set) { return __WSAFDIsSet((SOCKET)s, (fd_set *)set); }
static int __stdcall w_socket(int a, int t, int p) { return (int)socket(a, t, p); }
static int __stdcall w_closesocket(int s) { return closesocket((SOCKET)s); }
static int __stdcall w_bind(int s, const void *a, int l) { return bind((SOCKET)s, (const struct sockaddr *)a, l); }
static int __stdcall w_listen(int s, int b) { return listen((SOCKET)s, b); }
static int __stdcall w_accept(int s, void *a, int *l) { return (int)accept((SOCKET)s, (struct sockaddr *)a, l); }
static int __stdcall w_connect(int s, const void *a, int l) { return connect((SOCKET)s, (const struct sockaddr *)a, l); }
static int __stdcall w_shutdown(int s, int h) { return shutdown((SOCKET)s, h); }
static int __stdcall w_send(int s, const void *b, int l, int f) { return send((SOCKET)s, (const char *)b, l, f); }
static int __stdcall w_recv(int s, void *b, int l, int f) { return recv((SOCKET)s, (char *)b, l, f); }
static int __stdcall w_sendto(int s, const void *b, int l, int f, const void *t, int tl)
{
    return sendto((SOCKET)s, (const char *)b, l, f, (const struct sockaddr *)t, tl);
}
static int __stdcall w_recvfrom(int s, void *b, int l, int f, void *fr, int *fl)
{
    return recvfrom((SOCKET)s, (char *)b, l, f, (struct sockaddr *)fr, fl);
}
static int __stdcall w_select(int n, void *r, void *w, void *e, void *t)
{
    return select(n, (fd_set *)r, (fd_set *)w, (fd_set *)e, (const struct timeval *)t);
}
static int __stdcall w_ioctlsocket(int s, int c, unsigned int *a) { return ioctlsocket((SOCKET)s, c, (u_long *)a); }
static int __stdcall w_setsockopt(int s, int lv, int n, const void *v, int l)
{
    return setsockopt((SOCKET)s, lv, n, (const char *)v, l);
}
static int __stdcall w_getsockname(int s, void *a, int *l) { return getsockname((SOCKET)s, (struct sockaddr *)a, l); }
static int __stdcall w_gethostname(char *n, int l) { return gethostname(n, l); }
static void *__stdcall w_gethostbyname(const char *n) { return gethostbyname(n); }
static unsigned int __stdcall w_inet_addr(const char *c) { return inet_addr(c); }
static char *__stdcall w_inet_ntoa(unsigned int in) { struct in_addr a; a.s_addr = in; return inet_ntoa(a); }
static unsigned short __stdcall w_htons(unsigned short v) { return htons(v); }
static unsigned short __stdcall w_ntohs(unsigned short v) { return ntohs(v); }

static const Api WS = {"winsock", w_WSAStartup, w_WSACleanup, w_WSAGetLastError, w_FDIsSet, w_socket,
    w_closesocket, w_bind, w_listen, w_accept, w_connect, w_shutdown, w_send, w_recv, w_sendto, w_recvfrom,
    w_select, w_ioctlsocket, w_setsockopt, w_getsockname, w_gethostname, w_gethostbyname, w_inet_addr,
    w_inet_ntoa, w_htons, w_ntohs};
#endif
static const Api SD = {"sdl_net", sdln_WSAStartup, sdln_WSACleanup, sdln_WSAGetLastError, sdln___WSAFDIsSet,
    sdln_socket, sdln_closesocket, sdln_bind, sdln_listen, sdln_accept, sdln_connect, sdln_shutdown, sdln_send,
    sdln_recv, sdln_sendto, sdln_recvfrom, sdln_select, sdln_ioctlsocket, sdln_setsockopt, sdln_getsockname,
    sdln_gethostname, sdln_gethostbyname, sdln_inet_addr, sdln_inet_ntoa, sdln_htons, sdln_ntohs};

/* ---- the trace ---- */
#define MAXL 400
static char *trace[2][MAXL];
static int ntrace[2], cur;

static void T(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    if (ntrace[cur] < MAXL)
        trace[cur][ntrace[cur]++] = strdup(buf);
}

/* winsock fd_set as the game builds it (TcpFdSet of seg311): the sockets are SOCKET, 8 bytes on x86-64 */
typedef struct FdSet {
    unsigned int count;
    uintptr_t fds[64];
} FdSet;

/* winsock's hostent (Win64) and WSADATA (Win64: the counts and lpVendorInfo before the strings) */
typedef struct WsHostent {
    char *h_name;
    char **h_aliases;
    short h_addrtype;
    short h_length;
    char **h_addr_list;
} WsHostent;
typedef struct WsData {
    unsigned short version, high_version, max_sockets, max_udp_dg;
    char *vendor_info;
    char description[257];
    char system_status[129];
} WsData;

static void fd_one(FdSet *f, int s)
{
    f->count = 1;
    f->fds[0] = (uintptr_t)(unsigned int)s;
}

typedef struct Sin {        /* sockaddr_in */
    short family;
    unsigned short port;
    unsigned int addr;
    char zero[8];
} Sin;

static const char *valid(int s)
{
    return s != -1 ? "valid" : "invalid";
}

/* result of a call and, when it failed, the error */
static void R(const Api *a, const char *what, int r)
{
    if (r == -1)
        T("%s -> -1 err %d", what, a->WSAGetLastError_());
    else
        T("%s -> %d", what, r);
}

static void script(const Api *a)
{
    unsigned char wsa[sizeof(WsData)];      /* Win64's WSADATA: 0x198 bytes (0x190 until spec R10a T04) */
    char name[256], buf[256];
    Sin sin, peer, local;
    FdSet rd, wr, ex;
    struct { int sec, usec; } tv;
    unsigned int one = 1, zero = 0;
    int r, len, ls, cs, as, us, us2, port, i;
    WsHostent *h;
    WsData *wd = (WsData *)wsa;
    char *p;

    /* start-up, as seg311 tcp_register_provider and seg127 (seg311 and seg422 read iMaxUdpDg: g_tcp_mtu) */
    memset(wsa, 0xcc, sizeof(wsa));
    r = a->WSAStartup_(0x101, wsa);
    T("WSAStartup(0x101) -> %d version %04x high %04x", r, wd->version, wd->high_version);
    T("WSADATA max sockets %u max udp %u vendor %s description '%s' status '%s'", wd->max_sockets, wd->max_udp_dg,
      wd->vendor_info == NULL ? "NULL" : "set", wd->description, wd->system_status);

    /* conversions */
    T("htons(0x1234) %04x ntohs(0x3412) %04x", a->htons_(0x1234), a->ntohs_(0x3412));
    T("inet_addr(127.0.0.1) %08x inet_addr(bad) %08x inet_addr(10.1.2.3) %08x", a->inet_addr_("127.0.0.1"),
      a->inet_addr_("not.an.ip"), a->inet_addr_("10.1.2.3"));
    T("inet_ntoa(0x0100007f) %s", a->inet_ntoa_(0x0100007fUL));     /* one per line: a static buffer */
    T("inet_ntoa(0x0302010a) %s", a->inet_ntoa_(0x0302010aUL));

    /* host name and address, as seg425 net_get_local_ip: what holds on any machine (a name, the host's own name
       back, its first address an address of the network and not the loopback) */
    r = a->gethostname_(name, sizeof(name));
    T("gethostname -> %d %s", r, r == 0 && name[0] != 0 ? "a name" : "-");
    h = (WsHostent *)a->gethostbyname_(name);
    if (h != NULL) {
        unsigned int first = h->h_addr_list[0] != NULL ? *(unsigned int *)h->h_addr_list[0] : 0;

        T("gethostbyname(host) type %d len %d name %s first %s", h->h_addrtype, h->h_length,
          stricmp(h->h_name, name) == 0 ? "the host's" : h->h_name,
          first == 0 ? "-" : (first & 0xff) == 127 ? "loopback" : "not loopback");
        for (i = 0; h->h_addr_list[i] != NULL && i < 16; i++)
            ;
        T("gethostbyname(host) %s", i > 0 ? "addresses" : "no address");
    } else {
        T("gethostbyname(host) NULL err %d", a->WSAGetLastError_());
    }
    h = (WsHostent *)a->gethostbyname_("localhost");
    T("gethostbyname(localhost) %s", h != NULL ? "ok" : "NULL");
    h = (WsHostent *)a->gethostbyname_("nfs4-no-such-host.invalid");
    T("gethostbyname(invalid) %s err %d", h != NULL ? "ok" : "NULL", h == NULL ? a->WSAGetLastError_() : 0);

    /* TCP listener, as seg311 tcp_listener_create / tcp_create_bound_socket */
    ls = a->socket_(2, 1, 0);
    T("socket(tcp) %s", valid(ls));
    R(a, "ioctlsocket(ls, FIONBIO, 1)", a->ioctlsocket_(ls, (int)0x8004667e, &one));
    R(a, "setsockopt(ls, SO_KEEPALIVE)", a->setsockopt_(ls, 0xffff, 8, &one, 4));
    R(a, "setsockopt(ls, TCP_NODELAY)", a->setsockopt_(ls, 6, 1, &one, 4));
    memset(&sin, 0, sizeof(sin));
    sin.family = 2;
    sin.addr = a->inet_addr_("127.0.0.1");
    R(a, "bind(ls, 127.0.0.1:0)", a->bind_(ls, &sin, sizeof(sin)));
    len = sizeof(local);
    r = a->getsockname_(ls, &local, &len);
    port = a->ntohs_(local.port);
    T("getsockname(ls) -> %d len %d family %d port>0 %d addr %s", r, len, local.family, port > 0,
      a->inet_ntoa_(local.addr));
    R(a, "listen(ls, 5)", a->listen_(ls, 5));
    len = sizeof(peer);
    R(a, "accept(ls) nothing pending", a->accept_(ls, &peer, &len));

    /* nonblocking connect, as seg311 tcp_connect, then select for writable */
    cs = a->socket_(2, 1, 0);
    T("socket(client) %s", valid(cs));
    R(a, "ioctlsocket(cs, FIONBIO, 1)", a->ioctlsocket_(cs, (int)0x8004667e, &one));
    sin.port = local.port;
    R(a, "connect(cs) nonblocking", a->connect_(cs, &sin, sizeof(sin)));
    fd_one(&wr, cs);
    fd_one(&ex, cs);
    tv.sec = 2;
    tv.usec = 0;
    r = a->select_(0, NULL, &wr, &ex, &tv);
    T("select(writable cs) -> %d wr %d isset %d ex %d", r, wr.count, a->FDIsSet(cs, &wr), ex.count);
    fd_one(&rd, ls);
    r = a->select_(0, &rd, NULL, NULL, &tv);
    T("select(readable ls) -> %d isset %d", r, a->FDIsSet(ls, &rd));
    len = sizeof(peer);
    as = a->accept_(ls, &peer, &len);
    T("accept(ls) %s len %d family %d addr %s", valid(as), len, peer.family, a->inet_ntoa_(peer.addr));
    len = sizeof(local);
    a->getsockname_(cs, &local, &len);
    T("accepted peer port == client local port: %d", peer.port == local.port);

    /* messages, as seg311 tcp_send_message / tcp_recv_message (2-byte big-endian length prefix) */
    R(a, "ioctlsocket(as, FIONBIO, 1)", a->ioctlsocket_(as, (int)0x8004667e, &one));
    R(a, "recv(as) nothing yet", a->recv_(as, buf, sizeof(buf), 0));
    memcpy(buf, "\0\5hello", 7);
    R(a, "send(cs, 7)", a->send_(cs, buf, 7, 0));
    fd_one(&rd, as);
    r = a->select_(0, &rd, NULL, NULL, &tv);
    T("select(readable as) -> %d isset %d", r, a->FDIsSet(as, &rd));
    memset(buf, 0, sizeof(buf));
    r = a->recv_(as, buf, 2, 0);
    T("recv(as, 2) -> %d len %d", r, ((unsigned char)buf[0] << 8) | (unsigned char)buf[1]);
    r = a->recv_(as, buf, sizeof(buf), 0);
    T("recv(as) -> %d '%.*s'", r, r > 0 ? r : 0, buf);
    fd_one(&rd, as);
    tv.sec = 0;
    tv.usec = 50000;
    r = a->select_(0, &rd, NULL, NULL, &tv);
    T("select(readable as, 50 ms) nothing -> %d count %d", r, rd.count);
    /* back the other way, a larger block */
    for (i = 0; i < 200; i++)
        buf[i] = (char)i;
    R(a, "send(as, 200)", a->send_(as, buf, 200, 0));
    fd_one(&rd, cs);
    tv.sec = 2;
    tv.usec = 0;
    a->select_(0, &rd, NULL, NULL, &tv);
    memset(buf, 0, sizeof(buf));
    r = a->recv_(cs, buf, sizeof(buf), 0);
    for (i = 0; i < r && buf[i] == (char)i; i++)
        ;
    T("recv(cs) -> %d, %d bytes in order", r, i);

    /* orderly close, as seg311 tcp_disconnect: shutdown(2) then the peer reads 0 */
    R(a, "shutdown(cs, 2)", a->shutdown_(cs, 2));
    fd_one(&rd, as);
    a->select_(0, &rd, NULL, NULL, &tv);
    R(a, "recv(as) after peer shutdown", a->recv_(as, buf, sizeof(buf), 0));
    R(a, "send(cs) after shutdown", a->send_(cs, buf, 1, 0));
    R(a, "closesocket(cs)", a->closesocket_(cs));
    R(a, "closesocket(as)", a->closesocket_(as));
    R(a, "closesocket(cs) again", a->closesocket_(cs));
    R(a, "recv(closed)", a->recv_(cs, buf, 1, 0));

    /* a port that is in use */
    us = a->socket_(2, 1, 0);
    len = sizeof(local);
    a->getsockname_(ls, &local, &len);
    sin.port = local.port;
    R(a, "bind(port of the listener)", a->bind_(us, &sin, sizeof(sin)));
    a->closesocket_(us);
    R(a, "closesocket(ls)", a->closesocket_(ls));

    /* connect to a port nobody listens on (the listener's, now closed): the failure comes in exceptfds */
    cs = a->socket_(2, 1, 0);
    a->ioctlsocket_(cs, (int)0x8004667e, &one);
    R(a, "connect(closed port)", a->connect_(cs, &sin, sizeof(sin)));
    fd_one(&rd, cs);                        /* a failed connect is not readable (spec R10a review 1) */
    fd_one(&wr, cs);
    fd_one(&ex, cs);
    tv.sec = 5;
    tv.usec = 0;
    r = a->select_(0, &rd, &wr, &ex, &tv);
    T("select(closed port) -> %d rd %d wr %d ex %d isset(ex) %d", r, rd.count, wr.count, ex.count,
      a->FDIsSet(cs, &ex));
    a->closesocket_(cs);

    /* blocking mode back (seg422 calls FIONBIO with 0) */
    cs = a->socket_(2, 1, 0);
    R(a, "ioctlsocket(FIONBIO, 0)", a->ioctlsocket_(cs, (int)0x8004667e, &zero));
    a->closesocket_(cs);

    /* UDP on loopback, broadcast option (seg422/seg310 use datagrams) */
    us = a->socket_(2, 2, 0);
    us2 = a->socket_(2, 2, 0);
    T("socket(udp) %s %s", valid(us), valid(us2));
    R(a, "setsockopt(udp, SO_BROADCAST)", a->setsockopt_(us, 0xffff, 0x20, &one, 4));
    sin.port = 0;
    R(a, "bind(udp)", a->bind_(us, &sin, sizeof(sin)));
    R(a, "bind(udp2)", a->bind_(us2, &sin, sizeof(sin)));
    len = sizeof(local);
    a->getsockname_(us, &local, &len);
    len = sizeof(peer);
    a->getsockname_(us2, &peer, &len);
    R(a, "sendto(udp -> udp2, 5)", a->sendto_(us, "abcde", 5, 0, &peer, sizeof(peer)));
    fd_one(&rd, us2);
    tv.sec = 2;
    r = a->select_(0, &rd, NULL, NULL, &tv);
    T("select(readable udp2) -> %d", r);
    len = sizeof(sin);
    memset(buf, 0, sizeof(buf));
    r = a->recvfrom_(us2, buf, sizeof(buf), 0, &sin, &len);
    T("recvfrom(udp2) -> %d '%s' len %d from udp's port %d", r, buf, len, sin.port == local.port);
    R(a, "ioctlsocket(udp2, FIONBIO, 1)", a->ioctlsocket_(us2, (int)0x8004667e, &one));
    len = sizeof(sin);
    R(a, "recvfrom(udp2) nothing", a->recvfrom_(us2, buf, sizeof(buf), 0, &sin, &len));
    a->closesocket_(us);
    a->closesocket_(us2);

    /* bad arguments */
    R(a, "socket(bad family)", a->socket_(12345, 1, 0));
    R(a, "setsockopt(invalid socket)", a->setsockopt_(-1, 0xffff, 8, &one, 4));
    p = a->inet_ntoa_(0xffffffffUL);
    T("inet_ntoa(255.255.255.255) %s", p);

    R(a, "WSACleanup", a->WSACleanup_());
    R(a, "WSACleanup again", a->WSACleanup_());
}

/* the frozen winsock trace: one line each */
static int load_ref(const char *path, char **lines, int max)
{
    char buf[512];
    FILE *f = fopen(path, "r");
    int n = 0;

    if (f == NULL)
        return -1;
    while (n < max && fgets(buf, sizeof(buf), f) != NULL) {
        buf[strcspn(buf, "\r\n")] = 0;
        lines[n++] = strdup(buf);
    }
    fclose(f);
    return n;
}

static int compare(const char *wname, char **w, int nw, const char *sname, char **s, int ns)
{
    int i, bad = 0, n = nw > ns ? nw : ns;

    for (i = 0; i < n; i++) {
        const char *a = i < nw ? w[i] : "(none)";
        const char *b = i < ns ? s[i] : "(none)";

        if (strcmp(a, b) != 0) {
            bad++;
            printf("MISMATCH %d\n  %s: %s\n  %s: %s\n", i, wname, a, sname, b);
        } else if (getenv("SDLNET_VERBOSE") != NULL) {
            printf("  %s\n", a);
        }
    }
    return bad;
}

/* sdl_net_test [ref]: Windows, winsock against sdl_net, and both against ref when given; --write ref writes the
   winsock trace (Windows). Linux: sdl_net against ref. */
int main(int argc, char **argv)
{
    static char *ref[MAXL];
    int bad = 0, n, nref = -1;

    if (argc == 3 && strcmp(argv[1], "--write") == 0) {
#ifdef _WIN32
        FILE *f = fopen(argv[2], "wb");
        int i;

        cur = 0;
        script(&WS);
        for (i = 0; f != NULL && i < ntrace[0]; i++)
            fprintf(f, "%s\n", trace[0][i]);
        if (f != NULL)
            fclose(f);
        printf("sdl_net: %d lines of the winsock trace -> %s\n", ntrace[0], argv[2]);
        return f == NULL;
#else
        printf("sdl_net: --write needs winsock (Windows)\n");
        return 1;
#endif
    }
    if (argc == 2 && (nref = load_ref(argv[1], ref, MAXL)) < 0) {
        printf("sdl_net: cannot read %s\n", argv[1]);
        return 1;
    }
    cur = 1;
    script(&SD);
    n = ntrace[1];
#ifdef _WIN32
    cur = 0;
    script(&WS);
    bad += compare("winsock", trace[0], ntrace[0], "sdl_net", trace[1], ntrace[1]);
    if (nref >= 0)
        bad += compare("frozen", ref, nref, "winsock", trace[0], ntrace[0]);
#else
    if (nref < 0) {
        printf("sdl_net: give the frozen winsock trace (tests/unit/ref/sdl_net.txt)\n");
        return 1;
    }
#endif
    if (nref >= 0)
        bad += compare("frozen", ref, nref, "sdl_net", trace[1], ntrace[1]);
    printf("sdl_net: %d checks, %d mismatches\n", n, bad);
    return bad != 0;
}
