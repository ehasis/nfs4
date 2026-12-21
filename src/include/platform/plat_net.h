/* plat_net.h: the sockets of the SDL build (spec R03b T02). The game's network code (the TCP provider seg311, the
   local address of seg425, the TCP/IP check of seg127) called winsock 1.1 through its import thunks; the same
   calls go to these functions of the platform layer (src/platform/sdl_net.c), with the shape
   of winsock 1.1, so the game code and its wire protocol do not change:
     - a socket is an int (INVALID_SOCKET -1, SOCKET_ERROR -1);
     - fd_set is winsock's (u_int fd_count; SOCKET fd_array[64]), and sdln___WSAFDIsSet reads it;
     - the error of the last call is a WSAE* code (sdln_WSAGetLastError), WSAEWOULDBLOCK 10035 included;
     - sockaddr_in (16 bytes, family 2), hostent (h_name, h_aliases, h_addrtype, h_length, h_addr_list) and the
       options (SOL_SOCKET 0xffff, SO_KEEPALIVE 8, SO_BROADCAST 0x20, IPPROTO_TCP 6 + TCP_NODELAY 1, FIONBIO
       0x8004667e) have winsock's values.
   On Windows the implementation is wsock32, the DLL of nfs4.exe (D4: same semantics); another system (R08)
   translates these shapes and values to its own sockets.
   Included by the network segments that use it, only in the SDL build. */
#ifndef PLAT_NET_H
#define PLAT_NET_H
#include "plat_cc.h"

int __stdcall sdln_WSAStartup(unsigned short version, void *wsadata);
int __stdcall sdln_WSACleanup(void);
int __stdcall sdln_WSAGetLastError(void);
int __stdcall sdln___WSAFDIsSet(int s, void *set);
int __stdcall sdln_socket(int af, int type, int protocol);
int __stdcall sdln_closesocket(int s);
int __stdcall sdln_bind(int s, const void *addr, int len);
int __stdcall sdln_listen(int s, int backlog);
int __stdcall sdln_accept(int s, void *addr, int *len);
int __stdcall sdln_connect(int s, const void *addr, int len);
int __stdcall sdln_shutdown(int s, int how);
int __stdcall sdln_send(int s, const void *buf, int len, int flags);
int __stdcall sdln_recv(int s, void *buf, int len, int flags);
int __stdcall sdln_sendto(int s, const void *buf, int len, int flags, const void *to, int tolen);
int __stdcall sdln_recvfrom(int s, void *buf, int len, int flags, void *from, int *fromlen);
int __stdcall sdln_select(int nfds, void *rd, void *wr, void *ex, void *timeout);
int __stdcall sdln_ioctlsocket(int s, int cmd, unsigned int *arg);
int __stdcall sdln_setsockopt(int s, int level, int name, const void *val, int len);
int __stdcall sdln_getsockname(int s, void *addr, int *len);
int __stdcall sdln_gethostname(char *name, int len);
void *__stdcall sdln_gethostbyname(const char *name);
unsigned int __stdcall sdln_inet_addr(const char *cp);
char *__stdcall sdln_inet_ntoa(unsigned int in);
unsigned short __stdcall sdln_htons(unsigned short v);
unsigned short __stdcall sdln_ntohs(unsigned short v);

/* GetSystemMetrics(SM_NETWORK) & 1 of the original (seg127, seg311): there is a network (D8: always 1; without
   one, the sockets fail later, as in the original) */
int sdln_network_present(void);

#endif
