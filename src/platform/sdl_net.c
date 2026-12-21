/* sdl_net.c: the sockets of the SDL build (spec R03b T02), the functions of src/include/platform/plat_net.h. They keep the
   shape of winsock 1.1 (int sockets, winsock's fd_set, WSAE* errors, sockaddr_in and hostent as in winsock), and on
   Windows each one is the wsock32 call itself, the DLL of nfs4.exe (D4), so the game's TCP behaves as in the
   original, and a LAN game with nfs4.exe works the same. Outside Windows (spec R10a T04) the same functions go to
   the system's sockets, translating fd_set, error codes, option values and hostent; tools/test_sdl_net.sh
   (tests/unit/src/sdl_net.c, against the winsock trace frozen in tests/unit/ref/sdl_net.txt) is the contract. */
#include "plat_net.h"

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <winsock.h>

int __stdcall sdln_WSAStartup(unsigned short version, void *wsadata)
{
    return WSAStartup(version, (WSADATA *)wsadata);
}

int __stdcall sdln_WSACleanup(void)
{
    return WSACleanup();
}

int __stdcall sdln_WSAGetLastError(void)
{
    return WSAGetLastError();
}

int __stdcall sdln___WSAFDIsSet(int s, void *set)
{
    return __WSAFDIsSet((SOCKET)s, (fd_set *)set);
}

int __stdcall sdln_socket(int af, int type, int protocol)
{
    return (int)socket(af, type, protocol);
}

int __stdcall sdln_closesocket(int s)
{
    return closesocket((SOCKET)s);
}

int __stdcall sdln_bind(int s, const void *addr, int len)
{
    return bind((SOCKET)s, (const struct sockaddr *)addr, len);
}

int __stdcall sdln_listen(int s, int backlog)
{
    return listen((SOCKET)s, backlog);
}

int __stdcall sdln_accept(int s, void *addr, int *len)
{
    return (int)accept((SOCKET)s, (struct sockaddr *)addr, len);
}

int __stdcall sdln_connect(int s, const void *addr, int len)
{
    return connect((SOCKET)s, (const struct sockaddr *)addr, len);
}

int __stdcall sdln_shutdown(int s, int how)
{
    return shutdown((SOCKET)s, how);
}

int __stdcall sdln_send(int s, const void *buf, int len, int flags)
{
    return send((SOCKET)s, (const char *)buf, len, flags);
}

int __stdcall sdln_recv(int s, void *buf, int len, int flags)
{
    return recv((SOCKET)s, (char *)buf, len, flags);
}

int __stdcall sdln_sendto(int s, const void *buf, int len, int flags, const void *to, int tolen)
{
    return sendto((SOCKET)s, (const char *)buf, len, flags, (const struct sockaddr *)to, tolen);
}

int __stdcall sdln_recvfrom(int s, void *buf, int len, int flags, void *from, int *fromlen)
{
    return recvfrom((SOCKET)s, (char *)buf, len, flags, (struct sockaddr *)from, fromlen);
}

int __stdcall sdln_select(int nfds, void *rd, void *wr, void *ex, void *timeout)
{
    return select(nfds, (fd_set *)rd, (fd_set *)wr, (fd_set *)ex, (const struct timeval *)timeout);
}

int __stdcall sdln_ioctlsocket(int s, int cmd, unsigned int *arg)
{
    return ioctlsocket((SOCKET)s, cmd, (u_long *)arg);
}

int __stdcall sdln_setsockopt(int s, int level, int name, const void *val, int len)
{
    return setsockopt((SOCKET)s, level, name, (const char *)val, len);
}

int __stdcall sdln_getsockname(int s, void *addr, int *len)
{
    return getsockname((SOCKET)s, (struct sockaddr *)addr, len);
}

int __stdcall sdln_gethostname(char *name, int len)
{
    return gethostname(name, len);
}

void *__stdcall sdln_gethostbyname(const char *name)
{
    return gethostbyname(name);
}

unsigned int __stdcall sdln_inet_addr(const char *cp)
{
    return inet_addr(cp);
}

char *__stdcall sdln_inet_ntoa(unsigned int in)
{
    struct in_addr a;

    a.s_addr = in;
    return inet_ntoa(a);
}

unsigned short __stdcall sdln_htons(unsigned short v)
{
    return htons(v);
}

unsigned short __stdcall sdln_ntohs(unsigned short v)
{
    return ntohs(v);
}

#else

/* ---- POSIX (spec R10a T04, D14): the system's sockets in the shapes and with the results of winsock ----
   - errors: the errno of the failed call becomes its WSAE* code, kept per thread (WSAGetLastError); a call on a
     socket that is not one (EBADF) is WSAENOTSOCK, as winsock says;
   - select: the winsock sets (count, then 64 SOCKETs of 8 bytes) and timeval (two 32-bit longs) go through ppoll;
     a connect that failed is in exceptfds and not in writefds, as winsock reports it (POSIX says writable); the
     sets come back with the ready sockets only, in their order; no socket at all is WSAEINVAL;
   - a nonblocking connect that fails at once (a refused port on the loopback) is WSAEWOULDBLOCK, and its error waits
     for the select, as on Windows; a send after our own shutdown is WSAESHUTDOWN; no SIGPIPE (MSG_NOSIGNAL);
   - an accepted socket has the nonblocking mode of the listener, as in winsock;
   - options: SOL_SOCKET (0xffff) and its names (SO_KEEPALIVE 8, SO_BROADCAST 0x20, SO_REUSEADDR 4, SO_LINGER 0x80
     with winsock's struct of two shorts, SO_SNDBUF 0x1001, SO_RCVBUF 0x1002), IPPROTO_TCP/TCP_NODELAY as they are;
     FIONBIO and FIONREAD of ioctlsocket;
   - WSAStartup counts the calls and fills Win64's WSADATA as wsock32 does for 1.1 (the frozen trace of
     tests/unit/ref/sdl_net.txt); after the last WSACleanup the calls fail with WSANOTINITIALISED;
   - gethostbyname gives winsock's hostent (Win64: two shorts for the type and length) from a buffer of the thread;
     the host's own name gives the IPv4 addresses of its interfaces, the loopback last, as Windows does (glibc's
     resolver gives 127.0.1.1 for it on Debian and Ubuntu). */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define WSAEINTR            10004
#define WSAEACCES           10013
#define WSAEFAULT           10014
#define WSAEINVAL           10022
#define WSAEMFILE           10024
#define WSAEWOULDBLOCK      10035
#define WSAEALREADY         10037
#define WSAENOTSOCK         10038
#define WSAEDESTADDRREQ     10039
#define WSAEMSGSIZE         10040
#define WSAEPROTOTYPE       10041
#define WSAENOPROTOOPT      10042
#define WSAEPROTONOSUPPORT  10043
#define WSAEOPNOTSUPP       10045
#define WSAEAFNOSUPPORT     10047
#define WSAEADDRINUSE       10048
#define WSAEADDRNOTAVAIL    10049
#define WSAENETDOWN         10050
#define WSAENETUNREACH      10051
#define WSAENETRESET        10052
#define WSAECONNABORTED     10053
#define WSAECONNRESET       10054
#define WSAENOBUFS          10055
#define WSAEISCONN          10056
#define WSAENOTCONN         10057
#define WSAESHUTDOWN        10058
#define WSAETIMEDOUT        10060
#define WSAECONNREFUSED     10061
#define WSAEHOSTUNREACH     10065
#define WSANOTINITIALISED   10093
#define WSAHOST_NOT_FOUND   11001
#define WSATRY_AGAIN        11002
#define WSANO_RECOVERY      11003

#define WS_FIONBIO          ((int)0x8004667e)
#define WS_FIONREAD         ((int)0x4004667f)
#define WS_SOL_SOCKET       0xffff
#define NFD                 4096            /* the descriptors with state of their own below */

typedef struct WsFdSet {                    /* winsock's fd_set (Win64): u_int fd_count; SOCKET fd_array[64] */
    unsigned int count;
    uintptr_t fds[64];
} WsFdSet;
typedef struct WsTimeval {                  /* winsock's timeval: two longs of 32 bits */
    int sec, usec;
} WsTimeval;
typedef struct WsData {                     /* Win64's WSADATA */
    unsigned short version, high_version, max_sockets, max_udp_dg;
    char *vendor_info;
    char description[257];
    char system_status[129];
} WsData;
typedef struct WsHostent {                  /* Win64's hostent */
    char *h_name;
    char **h_aliases;
    short h_addrtype;
    short h_length;
    char **h_addr_list;
} WsHostent;
typedef struct WsLinger {                   /* winsock's linger: two u_short */
    unsigned short onoff, linger;
} WsLinger;

static __thread int t_err;
static int g_started;                       /* WSAStartup calls not yet balanced by WSACleanup */
static unsigned char g_shut_send[NFD];      /* this side shut its sending down (send: WSAESHUTDOWN) */
static int g_conn_err[NFD];                 /* the error of a connect that failed at once, for the select */
static unsigned char g_connecting[NFD];     /* a nonblocking connect not yet seen through by a select (review 1):
                                               a failure of it is in exceptfds only, never readable, as winsock */
static char g_vendor[1];

static int wsa_of(int e)
{
    switch (e) {
    case EINTR:         return WSAEINTR;
    case EACCES:        return WSAEACCES;
    case EFAULT:        return WSAEFAULT;
    case EINVAL:        return WSAEINVAL;
    case EMFILE:
    case ENFILE:        return WSAEMFILE;
    case EAGAIN:
    case EINPROGRESS:   return WSAEWOULDBLOCK;
    case EALREADY:      return WSAEALREADY;
    case EBADF:
    case ENOTSOCK:      return WSAENOTSOCK;
    case EDESTADDRREQ:  return WSAEDESTADDRREQ;
    case EMSGSIZE:      return WSAEMSGSIZE;
    case EPROTOTYPE:    return WSAEPROTOTYPE;
    case ENOPROTOOPT:   return WSAENOPROTOOPT;
    case EPROTONOSUPPORT: return WSAEPROTONOSUPPORT;
    case EOPNOTSUPP:    return WSAEOPNOTSUPP;
    case EAFNOSUPPORT:  return WSAEAFNOSUPPORT;
    case EADDRINUSE:    return WSAEADDRINUSE;
    case EADDRNOTAVAIL: return WSAEADDRNOTAVAIL;
    case ENETDOWN:      return WSAENETDOWN;
    case ENETUNREACH:   return WSAENETUNREACH;
    case ENETRESET:     return WSAENETRESET;
    case ECONNABORTED:  return WSAECONNABORTED;
    case EPIPE:
    case ECONNRESET:    return WSAECONNRESET;
    case ENOBUFS:
    case ENOMEM:        return WSAENOBUFS;
    case EISCONN:       return WSAEISCONN;
    case ENOTCONN:      return WSAENOTCONN;
    case ESHUTDOWN:     return WSAESHUTDOWN;
    case ETIMEDOUT:     return WSAETIMEDOUT;
    case ECONNREFUSED:  return WSAECONNREFUSED;
    case EHOSTUNREACH:  return WSAEHOSTUNREACH;
    default:            return WSAEINVAL;
    }
}

/* a failed call: its error, and SOCKET_ERROR */
static int fail(int wsa)
{
    t_err = wsa;
    return -1;
}

static int failed(int r)
{
    return r < 0 ? fail(wsa_of(errno)) : r;
}

static int slot(int s)
{
    return s >= 0 && s < NFD;
}

int __stdcall sdln_WSAStartup(unsigned short version, void *wsadata)
{
    WsData *d = (WsData *)wsadata;

    if ((version & 0xff) < 1)
        return WSAEINVAL + 70;              /* WSAVERNOTSUPPORTED (10092) */
    __sync_add_and_fetch(&g_started, 1);
    memset(d, 0, sizeof(*d));
    d->version = (version & 0xff) > 2 || ((version & 0xff) == 2 && (version >> 8) > 2) ? 0x0202 : version;
    d->high_version = 0x0202;
    d->max_sockets = 32767;
    d->max_udp_dg = 65467;
    d->vendor_info = g_vendor;
    strcpy(d->description, "WinSock 2.0");
    strcpy(d->system_status, "Running");
    return 0;
}

int __stdcall sdln_WSACleanup(void)
{
    int n = g_started;

    while (n > 0 && !__sync_bool_compare_and_swap(&g_started, n, n - 1))
        n = g_started;
    return n > 0 ? 0 : fail(WSANOTINITIALISED);
}

int __stdcall sdln_WSAGetLastError(void)
{
    return t_err;
}

int __stdcall sdln___WSAFDIsSet(int s, void *set)
{
    const WsFdSet *f = (const WsFdSet *)set;
    unsigned int i;

    for (i = 0; i < f->count && i < 64; i++)
        if ((int)f->fds[i] == s)
            return 1;
    return 0;
}

/* spec R10b T07 (H4): the ports of the LAN in nfs4_sdl.log ("net:"): every bind, listen, accept and connect of
   IPv4. sdlp_log is weak: the unit test (tests/unit/src/sdl_net.c) has no log, and the calls go nowhere there */
void sdlp_log(const char *fmt, ...) __attribute__((weak));

static const char *ep(const struct sockaddr *sa, char *buf, size_t n)
{
    const struct sockaddr_in *in = (const struct sockaddr_in *)sa;
    char a[INET_ADDRSTRLEN];

    if (sa == NULL || in->sin_family != AF_INET || inet_ntop(AF_INET, &in->sin_addr, a, sizeof(a)) == NULL)
        snprintf(buf, n, "?");
    else
        snprintf(buf, n, "%s:%u", a, (unsigned int)ntohs(in->sin_port));
    return buf;
}

static void net_log(const char *what, int s, const struct sockaddr *peer, int r)
{
    struct sockaddr_in me;
    socklen_t l = sizeof(me);
    char b1[32], b2[32];
    int type = 0;
    socklen_t tl = sizeof(type);

    int e = errno;                              /* the caller reads it after (sdln_connect) */

    if (sdlp_log == NULL)
        return;
    if (getsockname(s, (struct sockaddr *)&me, &l) != 0 || me.sin_family != AF_INET) {
        errno = e;
        return;
    }
    getsockopt(s, SOL_SOCKET, SO_TYPE, &type, &tl);
    if (peer != NULL)
        sdlp_log("net: %s %s %d: local %s, peer %s%s", what, type == SOCK_DGRAM ? "udp" : "tcp", s,
                 ep((struct sockaddr *)&me, b1, sizeof(b1)), ep(peer, b2, sizeof(b2)), r < 0 ? " (pending/failed)" : "");
    else
        sdlp_log("net: %s %s %d: local %s%s", what, type == SOCK_DGRAM ? "udp" : "tcp", s,
                 ep((struct sockaddr *)&me, b1, sizeof(b1)), r < 0 ? " (failed)" : "");
    errno = e;
}

int __stdcall sdln_socket(int af, int type, int protocol)
{
    int s;

    if (g_started <= 0)
        return fail(WSANOTINITIALISED);
    s = socket(af, type | SOCK_CLOEXEC, protocol);
    if (s < 0)
        return failed(s);
    if (slot(s)) {
        g_shut_send[s] = 0;
        g_conn_err[s] = 0;
        g_connecting[s] = 0;
    }
    return s;
}

int __stdcall sdln_closesocket(int s)
{
    if (close(s) != 0)
        return failed(-1);
    if (slot(s)) {
        g_shut_send[s] = 0;
        g_conn_err[s] = 0;
        g_connecting[s] = 0;
    }
    return 0;
}

int __stdcall sdln_bind(int s, const void *addr, int len)
{
    int r = failed(bind(s, (const struct sockaddr *)addr, (socklen_t)len));

    net_log("bind", s, NULL, r);
    return r;
}

int __stdcall sdln_listen(int s, int backlog)
{
    int r = failed(listen(s, backlog));

    net_log("listen", s, NULL, r);
    return r;
}

int __stdcall sdln_accept(int s, void *addr, int *len)
{
    socklen_t l = len != NULL ? (socklen_t)*len : 0;
    int fl = fcntl(s, F_GETFL);
    int a = accept4(s, (struct sockaddr *)addr, len != NULL ? &l : NULL,
                    SOCK_CLOEXEC | (fl >= 0 && (fl & O_NONBLOCK) ? SOCK_NONBLOCK : 0));

    if (a < 0)
        return failed(a);
    if (len != NULL)
        *len = (int)l;
    net_log("accept", a, addr != NULL && len != NULL ? (const struct sockaddr *)addr : NULL, 0);
    if (slot(a)) {
        g_shut_send[a] = 0;
        g_conn_err[a] = 0;
        g_connecting[a] = 0;
    }
    return a;
}

int __stdcall sdln_connect(int s, const void *addr, int len)
{
    int fl;

    if (connect(s, (const struct sockaddr *)addr, (socklen_t)len) == 0) {
        net_log("connect", s, (const struct sockaddr *)addr, 0);
        return 0;
    }
    net_log("connect", s, (const struct sockaddr *)addr, -1);
    fl = fcntl(s, F_GETFL);
    /* nonblocking: a refusal that came at once waits for the select, where winsock reports it */
    if (fl >= 0 && (fl & O_NONBLOCK) && slot(s)
        && (errno == ECONNREFUSED || errno == ENETUNREACH || errno == EHOSTUNREACH || errno == ETIMEDOUT)) {
        g_conn_err[s] = errno;
        g_connecting[s] = 1;
        return fail(WSAEWOULDBLOCK);
    }
    if (errno == EINPROGRESS && slot(s))
        g_connecting[s] = 1;
    return failed(-1);
}

int __stdcall sdln_shutdown(int s, int how)
{
    int r = shutdown(s, how);

    if (r == 0 && slot(s) && how != 0)
        g_shut_send[s] = 1;
    return failed(r);
}

int __stdcall sdln_send(int s, const void *buf, int len, int flags)
{
    ssize_t r = send(s, buf, (size_t)len, flags | MSG_NOSIGNAL);

    if (r < 0 && errno == EPIPE && slot(s) && g_shut_send[s])
        return fail(WSAESHUTDOWN);
    return failed((int)r);
}

int __stdcall sdln_recv(int s, void *buf, int len, int flags)
{
    return failed((int)recv(s, buf, (size_t)len, flags));
}

int __stdcall sdln_sendto(int s, const void *buf, int len, int flags, const void *to, int tolen)
{
    ssize_t r = sendto(s, buf, (size_t)len, flags | MSG_NOSIGNAL, (const struct sockaddr *)to, (socklen_t)tolen);

    if (r < 0 && errno == EPIPE && slot(s) && g_shut_send[s])
        return fail(WSAESHUTDOWN);
    return failed((int)r);
}

int __stdcall sdln_recvfrom(int s, void *buf, int len, int flags, void *from, int *fromlen)
{
    socklen_t l = fromlen != NULL ? (socklen_t)*fromlen : 0;
    ssize_t r = recvfrom(s, buf, (size_t)len, flags, (struct sockaddr *)from, fromlen != NULL ? &l : NULL);

    if (r >= 0 && fromlen != NULL)
        *fromlen = (int)l;
    return failed((int)r);
}

/* the place of descriptor s in the pollfd list (added once) */
static int poll_add(struct pollfd *p, int *n, int s, short ev)
{
    int i;

    for (i = 0; i < *n; i++)
        if (p[i].fd == s) {
            p[i].events |= ev;
            return i;
        }
    p[*n].fd = s;
    p[*n].events = ev;
    p[*n].revents = 0;
    return (*n)++;
}

int __stdcall sdln_select(int nfds, void *rd, void *wr, void *ex, void *timeout)
{
    WsFdSet *set[3] = {(WsFdSet *)rd, (WsFdSet *)wr, (WsFdSet *)ex};
    static const short ev[3] = {POLLIN, POLLOUT, POLLPRI};
    struct pollfd p[192];
    int idx[3][64];
    int n = 0, k, i, r, total = 0;
    struct timespec ts, *tp = NULL;

    (void)nfds;                             /* ignored, as by winsock */
    for (k = 0; k < 3; k++)
        if (set[k] != NULL)
            for (i = 0; i < (int)set[k]->count && i < 64; i++)
                idx[k][i] = poll_add(p, &n, (int)set[k]->fds[i], ev[k]);
    if (n == 0)
        return fail(WSAEINVAL);
    if (timeout != NULL) {
        const WsTimeval *tv = (const WsTimeval *)timeout;

        ts.tv_sec = tv->sec + tv->usec / 1000000;
        ts.tv_nsec = (long)(tv->usec % 1000000) * 1000;
        tp = &ts;
    }
    /* a refusal kept by sdln_connect is ready at once */
    for (i = 0; i < n; i++)
        if (slot(p[i].fd) && g_conn_err[p[i].fd] != 0)
            tp = &ts, ts.tv_sec = 0, ts.tv_nsec = 0;
    r = ppoll(p, (nfds_t)n, tp, NULL);
    if (r < 0)
        return failed(r);
    for (i = 0; i < n; i++)                 /* a connect that has gone through: an ordinary socket now */
        if (slot(p[i].fd) && g_connecting[p[i].fd] && g_conn_err[p[i].fd] == 0) {
            struct sockaddr_storage peer;
            socklen_t pl = sizeof(peer);

            if (getpeername(p[i].fd, (struct sockaddr *)&peer, &pl) == 0)
                g_connecting[p[i].fd] = 0;
        }
    for (k = 0; k < 3; k++) {
        unsigned int out = 0;

        if (set[k] == NULL)
            continue;
        for (i = 0; i < (int)set[k]->count && i < 64; i++) {
            struct pollfd *q = &p[idx[k][i]];
            int pend = slot(q->fd) ? g_conn_err[q->fd] : 0;
            int bad = (q->revents & (POLLERR | POLLNVAL)) != 0 || pend != 0;
            int conn = slot(q->fd) && g_connecting[q->fd];
            int ready;

            if (k == 0)                     /* readable: data, the end of the stream, an error to read; not a
                                               connect still on its way or failed (review 1) */
                ready = (q->revents & (POLLIN | POLLHUP | POLLERR)) != 0 && pend == 0 && !conn;
            else if (k == 1)                /* writable: connected and room, not a failed connect */
                ready = (q->revents & POLLOUT) != 0 && !bad;
            else                            /* exception: out-of-band data or a failed connect */
                ready = (q->revents & POLLPRI) != 0 || bad;
            if (ready)
                set[k]->fds[out++] = set[k]->fds[i];
        }
        set[k]->count = out;
        total += (int)out;
    }
    return total;
}

int __stdcall sdln_ioctlsocket(int s, int cmd, unsigned int *arg)
{
    if (cmd == WS_FIONBIO) {
        int fl = fcntl(s, F_GETFL);

        if (fl < 0)
            return failed(-1);
        return failed(fcntl(s, F_SETFL, *arg != 0 ? fl | O_NONBLOCK : fl & ~O_NONBLOCK));
    }
    if (cmd == WS_FIONREAD) {
        int v = 0;

        if (ioctl(s, FIONREAD, &v) != 0)
            return failed(-1);
        *arg = (unsigned int)v;
        return 0;
    }
    return fail(WSAEINVAL);
}

int __stdcall sdln_setsockopt(int s, int level, int name, const void *val, int len)
{
    if (level == WS_SOL_SOCKET) {
        int n;

        switch (name) {
        case 8:      n = SO_KEEPALIVE; break;
        case 0x20:   n = SO_BROADCAST; break;
        case 4:      n = SO_REUSEADDR; break;
        case 0x1001: n = SO_SNDBUF; break;
        case 0x1002: n = SO_RCVBUF; break;
        case 0x80: {                        /* SO_LINGER: winsock's two shorts */
            const WsLinger *w = (const WsLinger *)val;
            struct linger l;

            if (len < (int)sizeof(*w))
                return fail(WSAEFAULT);
            l.l_onoff = w->onoff;
            l.l_linger = w->linger;
            return failed(setsockopt(s, SOL_SOCKET, SO_LINGER, &l, sizeof(l)));
        }
        default:
            return fcntl(s, F_GETFD) < 0 ? fail(WSAENOTSOCK) : fail(WSAENOPROTOOPT);
        }
        return failed(setsockopt(s, SOL_SOCKET, n, val, (socklen_t)len));
    }
    return failed(setsockopt(s, level, name, val, (socklen_t)len));   /* IPPROTO_TCP / TCP_NODELAY: the same */
}

int __stdcall sdln_getsockname(int s, void *addr, int *len)
{
    socklen_t l = (socklen_t)*len;
    int r = getsockname(s, (struct sockaddr *)addr, &l);

    if (r == 0)
        *len = (int)l;
    return failed(r);
}

int __stdcall sdln_gethostname(char *name, int len)
{
    if (g_started <= 0)
        return fail(WSANOTINITIALISED);
    return gethostname(name, (size_t)len) == 0 ? 0 : fail(WSAEFAULT);
}

/* the hostent of the thread: winsock's, as its own buffer per thread */
#define HMAX 16
static __thread WsHostent t_he;
static __thread char t_he_name[256];
static __thread char *t_he_aliases[1];
static __thread unsigned int t_he_addr[HMAX];
static __thread char *t_he_list[HMAX + 1];

static int add_addr(int n, unsigned int a)
{
    int i;

    for (i = 0; i < n; i++)
        if (t_he_addr[i] == a)
            return n;
    if (n < HMAX)
        t_he_addr[n++] = a;
    return n;
}

void *__stdcall sdln_gethostbyname(const char *name)
{
    char host[256];
    int n = 0, i;

    if (g_started <= 0) {
        fail(WSANOTINITIALISED);
        return NULL;
    }
    if (gethostname(host, sizeof(host)) == 0 && (name[0] == 0 || strcasecmp(name, host) == 0)) {
        /* the host itself: the IPv4 addresses of its interfaces that are up, the loopback last */
        struct ifaddrs *ifs, *f;
        unsigned int lo = 0;

        if (getifaddrs(&ifs) == 0) {
            for (f = ifs; f != NULL; f = f->ifa_next)
                if (f->ifa_addr != NULL && f->ifa_addr->sa_family == AF_INET && (f->ifa_flags & IFF_UP)) {
                    unsigned int a = ((struct sockaddr_in *)f->ifa_addr)->sin_addr.s_addr;

                    if (f->ifa_flags & IFF_LOOPBACK)
                        lo = a;
                    else
                        n = add_addr(n, a);
                }
            freeifaddrs(ifs);
        }
        if (n == 0 && lo != 0)
            n = add_addr(n, lo);
        snprintf(t_he_name, sizeof(t_he_name), "%s", host);
    }
    if (n == 0) {
        struct addrinfo hints, *res, *ai;
        int e;

        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_flags = AI_CANONNAME;
        e = getaddrinfo(name, NULL, &hints, &res);
        if (e != 0) {
            fail(e == EAI_NONAME || e == EAI_NODATA ? WSAHOST_NOT_FOUND : e == EAI_AGAIN ? WSATRY_AGAIN
                                                                                       : WSANO_RECOVERY);
            return NULL;
        }
        for (ai = res; ai != NULL; ai = ai->ai_next)
            n = add_addr(n, ((struct sockaddr_in *)ai->ai_addr)->sin_addr.s_addr);
        snprintf(t_he_name, sizeof(t_he_name), "%s", res->ai_canonname != NULL ? res->ai_canonname : name);
        freeaddrinfo(res);
    }
    for (i = 0; i < n; i++)
        t_he_list[i] = (char *)&t_he_addr[i];
    t_he_list[n] = NULL;
    t_he_aliases[0] = NULL;
    t_he.h_name = t_he_name;
    t_he.h_aliases = t_he_aliases;
    t_he.h_addrtype = AF_INET;
    t_he.h_length = 4;
    t_he.h_addr_list = t_he_list;
    return &t_he;
}

unsigned int __stdcall sdln_inet_addr(const char *cp)
{
    return (unsigned int)inet_addr(cp);
}

char *__stdcall sdln_inet_ntoa(unsigned int in)
{
    static __thread char buf[16];
    const unsigned char *b = (const unsigned char *)&in;

    snprintf(buf, sizeof(buf), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return buf;
}

unsigned short __stdcall sdln_htons(unsigned short v)
{
    return htons(v);
}

unsigned short __stdcall sdln_ntohs(unsigned short v)
{
    return ntohs(v);
}

#endif

int sdln_network_present(void)
{
    return 1;
}
