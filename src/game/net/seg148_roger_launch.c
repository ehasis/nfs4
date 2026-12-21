/* seg148: RaceNet "Roger Wilco" voice-chat launcher (looks up roger.exe in App Paths and WinExec's it). */
#include "nfs4.h"
#include <string.h>

typedef int (__stdcall *RegOpenKeyExA_fn)(unsigned int, const char *, unsigned int, unsigned int, void *);
typedef int (__stdcall *RegQueryValueExA_fn)(void *, const char *, unsigned int *, unsigned int *, char *, unsigned int *);
typedef unsigned int (__stdcall *WinExec_fn)(const char *, unsigned int);
typedef char *(__stdcall *inet_ntoa_fn)(unsigned int);
/* R03b D1: no Roger Wilco in the SDL build. The App Paths key of roger.exe is never found (stand-in of
   RegOpenKeyExA that fails as for a missing key), so nothing is run; the address goes through the platform's
   sockets (plat_net.h) */
#include "plat_net.h"
static int __stdcall rw_no_key(unsigned int k, const char *n, unsigned int o, unsigned int a, void *r)
{
    (void)k; (void)n; (void)o; (void)a; (void)r;
    return 2;                                       /* ERROR_FILE_NOT_FOUND */
}
static int __stdcall rw_no_value(void *k, const char *n, unsigned int *r, unsigned int *t, char *d, unsigned int *l)
{
    (void)k; (void)n; (void)r; (void)t; (void)d; (void)l;
    return 2;
}
static unsigned int __stdcall rw_no_exec(const char *c, unsigned int s)
{
    (void)c; (void)s;
    return 2;                                       /* WinExec: < 32 is an error */
}
static void *rw_iat[] = {(void *)rw_no_key, (void *)rw_no_value, (void *)rw_no_exec};
#undef IAT_RegOpenKeyExA
#undef IAT_RegQueryValueExA
#undef DAT_0058f68c
#define IAT_RegOpenKeyExA    rw_iat[0]
#define IAT_RegQueryValueExA rw_iat[1]
#define DAT_0058f68c         rw_iat[2]
#define THUNK_inet_ntoa      ((inet_ntoa_fn)sdln_inet_ntoa)


/* Runs "<roger.exe> /leave" followed by "<sep><addr>" or " /create" (WinExec, SW_SHOWNOACTIVATE=4). */
/* 0x518ff0 */
void roger_launch_app(char *addr)
{
    char cmd[260];
    void *hkey;
    unsigned int cb;
    char *tail;

    if ((*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(0x80000002, (&g_str_apppath1), 0, 0xf003f, &hkey) != 0)
        return;
    cb = 0x104;
    if ((*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(hkey, 0, 0, 0, cmd, &cb) != 0)
        return;
    strcat(cmd, (&g_str_leave1));
    if (addr == 0) {
        tail = (&g_str_create);
    } else {
        strcat(cmd, (&g_str_sep));
        tail = addr;
    }
    strcat(cmd, tail);
    (*(WinExec_fn *)&DAT_0058f68c)(cmd, 4);
}

/* Launches roger for a dotted address; 0xffffffff means "no address". */
/* 0x519100 */
void roger_launch_for_ip(unsigned int in_addr)
{
    char *addr;

    if (in_addr == 0xffffffff)
        addr = 0;
    else
        addr = THUNK_inet_ntoa(in_addr);
    roger_launch_app(addr);
}

/* Runs "<roger.exe> /leave". */
/* 0x519140 */
void roger_launch_leave(void)
{
    char cmd[260];
    void *hkey;
    unsigned int cb;

    if ((*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(0x80000002, (&g_str_apppath2), 0, 0xf003f, &hkey) != 0)
        return;
    cb = 0x104;
    if ((*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(hkey, 0, 0, 0, cmd, &cb) != 0)
        return;
    strcat(cmd, (&g_str_leave2));
    (*(WinExec_fn *)&DAT_0058f68c)(cmd, 4);
}
