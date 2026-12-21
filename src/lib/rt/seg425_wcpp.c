/* seg425: RAS / WinInet / winsock helpers (rasapi32.dll loaded at run time, local IP lookup). */
#include "nfs4.h"
#include <string.h>

/* ---- Win32 imports (game's import table) and winsock thunks ---- */
typedef void *(__stdcall *LoadLibraryA_fn)(const char *);
typedef void *(__stdcall *GetProcAddress_fn)(void *, const char *);
typedef int (__stdcall *RegOpenKeyExA_fn)(unsigned int, const char *, unsigned int, unsigned int, unsigned int *);
typedef int (__stdcall *RegQueryValueExA_fn)(unsigned int, const char *, unsigned int *, unsigned int *, void *, unsigned int *);
typedef int (__stdcall *RegSetValueExA_fn)(unsigned int, const char *, unsigned int, unsigned int, const void *, unsigned int);

typedef int (__stdcall *gethostname_fn)(char *, int);
typedef unsigned int *(__stdcall *gethostbyname_fn)(const char *);  /* struct hostent *, accessed by offsets */
typedef char *(__stdcall *inet_ntoa_fn)(unsigned int);
/* the SDL build: the sockets of the platform layer (plat_net.h, spec R03b T03) */
#include "plat_net.h"
#define THUNK_gethostname    ((gethostname_fn)sdln_gethostname)
#define THUNK_gethostbyname  ((gethostbyname_fn)sdln_gethostbyname)
#define THUNK_inet_ntoa      ((inet_ntoa_fn)sdln_inet_ntoa)

/* the winsock struct hostent (native: its pointers have the natural size on both targets; R09b) */
typedef struct HostEnt {
    char *h_name;
    char **h_aliases;
    short h_addrtype;               /* +8 on i686 */
    short h_length;                 /* +0xa */
    unsigned int **h_addr_list;     /* +0xc */
} HostEnt;

/* RAS function pointers (WINAPI) loaded by ras_load_api */
typedef unsigned int (__stdcall *RasEnumConnectionsA_fn)(void *, unsigned int *, unsigned int *);
typedef unsigned int (__stdcall *RasGetProjectionInfoA_fn)(unsigned int, unsigned int, void *, unsigned int *);


/* RASPPPIP-like result of RasGetProjectionInfoA (0x28 bytes) */
typedef struct RasIpInfo {
    unsigned int size;
    int error;
    char ip[32];
} RasIpInfo;

/* load rasapi32.dll once and resolve RasEnumConnectionsA / RasGetProjectionInfoA; 1 on success */
/* 0x572250 */
int ras_load_api(void)
{
    if (DAT_005c7698 != NULL)
        return 1;
    DAT_005c7698 = NULL;    /* no dial-up in the SDL build (R03b D1): as when rasapi32.dll does not load */
    if (DAT_005c7698 == NULL) {
        (*(RasGetProjectionInfoA_fn *)&p_RasGetProjectionInfoA) = NULL;
        (*(RasEnumConnectionsA_fn *)&p_RasEnumConnectionsA) = NULL;
        return 0;
    }
    return 0;
}

/* HKCU Internet Settings "EnableAutodial": reads the old value, writes value if it differs and is not -1; returns the old one (-1 if unreadable). The key is never closed (leak of the original). */
/* 0x5722f0 */
int inet_set_autodial(int value)
{
    int newval = value;
    int old = -1;
    (void)newval;           /* the SDL build leaves the system's autodial alone (R03b D1): as an unreadable key */
    return old;
}

/* local IP as text into out: first an active RAS connection's PPP IP, then (overriding it) gethostbyname(gethostname()); autodial is switched off meanwhile; 1 if found */
/* 0x5723a0 */
int net_get_local_ip(char *out)
{
    int found = 0;
    int oldauto;
    unsigned int count, cb, i;
    unsigned char *conn;
    unsigned char *c;
    RasIpInfo info;
    unsigned int len;
    char host[256];
    unsigned int *he;

    *out = '\0';
    if (ras_load_api() != 0) {
        count = 0;
        cb = 0x19c;
        conn = (unsigned char *)mem_alloc((&g_tag_ras), 0x19c, g_heap_default_flags);
        *(unsigned int *)conn = 0x19c;
        if ((*(RasEnumConnectionsA_fn *)&p_RasEnumConnectionsA) != NULL && (*(RasEnumConnectionsA_fn *)&p_RasEnumConnectionsA)(conn, &cb, &count) != 0) {
            mem_free(conn);
            conn = (unsigned char *)mem_alloc((&g_tag_ras), cb, g_heap_default_flags);
            *(unsigned int *)conn = 0x19c;
            if ((*(RasEnumConnectionsA_fn *)&p_RasEnumConnectionsA)(conn, &cb, &count) != 0)
                count = 0;
        }
        c = conn;
        for (i = 0; i < count; i++, c += 0x19c) {
            info.size = 0x28;
            len = 0x28;
            if ((*(RasGetProjectionInfoA_fn *)&p_RasGetProjectionInfoA) != NULL && (*(RasGetProjectionInfoA_fn *)&p_RasGetProjectionInfoA)(*(unsigned int *)(c + 4), 0x8021, &info, &len) == 0 && info.error == 0) {
                strcpy(out, info.ip);
                found = 1;
                break;
            }
        }
        mem_free(conn);
    }
    oldauto = inet_set_autodial(0);
    if (THUNK_gethostname(host, 0x100) == 0 && (he = THUNK_gethostbyname(host)) != NULL &&
        ((HostEnt *)he)->h_addrtype == 2 && ((HostEnt *)he)->h_length == 4) {
        unsigned int **addrs = ((HostEnt *)he)->h_addr_list;
        strcpy(out, THUNK_inet_ntoa(**addrs));
        found = 1;
    }
    if (oldauto != -1)
        inet_set_autodial(oldauto);
    return found;
}
