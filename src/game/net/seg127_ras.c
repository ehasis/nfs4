/* seg127: RAS dial-up / winsock check (rasapi32.dll is loaded at run time through function pointers). */
#include "nfs4.h"
#include <string.h>

/* ---- Win32 imports (game's import table) and winsock thunks ---- */
typedef int (__stdcall *GetSystemMetrics_fn)(int);
typedef unsigned int (__stdcall *GetTickCount_fn)(void);
typedef void *(__stdcall *LoadLibraryA_fn)(const char *);
typedef void *(__stdcall *GetProcAddress_fn)(void *, const char *);
typedef int (__stdcall *FreeLibrary_fn)(void *);

typedef int (__stdcall *WSAStartup_fn)(unsigned short, void *);
typedef int (__stdcall *WSACleanup_fn)(void);
typedef unsigned int (__stdcall *socket_fn)(int, int, int);
typedef int (__stdcall *closesocket_fn)(unsigned int);
/* the SDL build: the sockets of the platform layer (plat_net.h, spec R03b T03) */
#include "plat_net.h"
#define THUNK_WSAStartup   ((WSAStartup_fn)sdln_WSAStartup)
#define THUNK_socket       ((socket_fn)sdln_socket)
#define THUNK_closesocket  ((closesocket_fn)sdln_closesocket)
#define THUNK_WSACleanup   ((WSACleanup_fn)sdln_WSACleanup)
#define NET_PRESENT()      sdln_network_present()

/* ---- RAS function pointers (WINAPI) ---- */
typedef unsigned int (__stdcall *RasEnumConnectionsA_fn)(void *, unsigned int *, unsigned int *);
typedef unsigned int (__stdcall *RasEnumEntriesA_fn)(char *, char *, void *, unsigned int *, unsigned int *);
typedef unsigned int (__stdcall *RasDialA_fn)(void *, char *, void *, unsigned int, void *, unsigned int *);
typedef unsigned int (__stdcall *RasGetConnectStatusA_fn)(unsigned int, void *);
typedef unsigned int (__stdcall *RasHangUpA_fn)(unsigned int);
typedef unsigned int (__stdcall *RasGetErrorStringA_fn)(unsigned int, char *, unsigned int);

/* ---- globals (0x824650..0x824673: cleared together by ras_unload, 0x24 bytes) ---- */

/* true if a network connection exists: TCP usable, or a RAS connection is active (then unloads RAS again) */
/* 0x4f2f80 */
int ras_has_network_connection(void)
{
    unsigned char conn[0x19c];
    unsigned int cb = 0x19c, count = 0;

    if (ras_check_winsock_socket() != 0)
        return 1;
    if (ras_load() == 0)
        return 0;
    *(unsigned int *)conn = 0x19c;
    (*(RasEnumConnectionsA_fn *)&g_pRasEnumConnA)(conn, &cb, &count);
    if (cb != 0 || count != 0) {
        ras_unload();
        return 1;
    }
    return 0;
}

/* true if TCP/IP is usable: SM_NETWORK bit 0 set, or WSAStartup + socket(AF_INET, SOCK_STREAM) succeed */
/* 0x4f3000 */
int ras_check_winsock_socket(void)
{
    char wsadata[0x198];            /* Win64's WSADATA (0x198 bytes; the original's 0x190: spec R10a T04) */
    unsigned int s;

    if (NET_PRESENT() == 0) {
        if (THUNK_WSAStartup(0x101, wsadata) == 0) {
            s = THUNK_socket(2, 1, 0);
            if (s != 0xffffffff) {
                THUNK_closesocket(s);
                THUNK_WSACleanup();
                return 1;
            }
            THUNK_WSACleanup();
        }
        return 0;
    }
    return 1;
}

/* returns the number of RAS phonebook entries; if names != NULL copies them (0x14 chars + NUL, stride 0x15) */
/* 0x4f3070 */
unsigned int ras_get_entry_names(char *names)
{
    unsigned int cb, r, i;

    cb = 0x19c0;
    if (ras_load() == 0)
        return 0;
    g_ras_entry_count = 0;
    g_ras_entries[0].size = 0x108;
    r = (*(RasEnumEntriesA_fn *)&p_RasEnumEntriesA)(0, 0, g_ras_entries, &cb, &g_ras_entry_count);
    if (!(r == 0 || r == 8 || r == 0x25b))
        return 0;
    if (names == NULL)
        return g_ras_entry_count;
    for (i = 0; i < g_ras_entry_count; i++) {
        strncpy(names + i * 0x15, g_ras_entries[i].name, 0x14);
        names[i * 0x15 + 0x14] = '\0';
    }
    return g_ras_entry_count;
}

unsigned int __stdcall ras_dial_callback(unsigned int msg, unsigned int state, unsigned int error);
/* dials phonebook entry `entry` (0 if out of range) unless already connected; 1 = ok / already connected */
/* 0x4f3160 */
int ras_dial_entry(unsigned int entry, char *user, char *password)
{
    struct {                        /* RASDIALPARAMS, size 0x41c */
        unsigned int size;
        char entry_name[257];
        char phone[129];
        char callback[129];
        char user[257];
        char password[257];
        char domain[16];
    } p;

    if (g_ras_conn == 0) {
        if (entry > g_ras_entry_count)
            entry = 0;              /* (the original reuses g_ras_conn, which is 0 here) */
        p.size = 0x41c;
        strcpy(p.entry_name, g_ras_entries[entry].name);
        p.phone[0] = '\0';          /* the original copies empty strings from 0x59a3e6..e8 */
        p.callback[0] = '\0';
        p.domain[0] = '\0';
        strcpy(p.user, user);
        strcpy(p.password, password);
        if ((*(RasDialA_fn *)&p_RasDialA)(0, 0, &p, 0, (void *)(uintptr_t)ras_dial_callback, &g_ras_conn) != 0) {
            ras_hangup_and_wait();
            return 0;
        }
    }
    return 1;
}

/* hangs up the active connection and polls until RASCS_Disconnected(6) or 3 s passed (original quirk kept) */
/* 0x4f32c0 */
void ras_hangup_and_wait(void)
{
    unsigned char status[0xa0];
    unsigned int res, t0, now, elapsed;

    if (g_ras_conn != 0) {
        (*(RasHangUpA_fn *)&p_RasHangUpA)(g_ras_conn);
        *(unsigned int *)status = 0xa0;
        t0 = TICKS_IAT();
        do {
            res = (*(RasGetConnectStatusA_fn *)&p_RasGetConnectStatusA)(g_ras_conn, status);
            now = TICKS_IAT();
            elapsed = now;
            if (t0 <= now)
                elapsed = now - t0;
            else
                t0 = now;           /* tick wrapped: elapsed stays "now" */
        } while (res != 6 || elapsed > 3000);
        g_ras_conn = 0;
    }
}

/* true only if the module and all 6 RAS function pointers are set */
/* 0x4f3350 */
int ras_all_functions_loaded(void)
{
    if (DAT_00824650 != 0 && (*(RasDialA_fn *)&p_RasDialA) != 0 && (*(RasEnumConnectionsA_fn *)&g_pRasEnumConnA) != 0 && (*(RasEnumEntriesA_fn *)&p_RasEnumEntriesA) != 0 &&
        (*(RasGetConnectStatusA_fn *)&p_RasGetConnectStatusA) != 0 && (*(RasHangUpA_fn *)&p_RasHangUpA) != 0 && g_pRasProjInfoA != 0)
        return 1;
    return 0;
}

/* loads rasapi32.dll and resolves the 6 functions; 1 if all present (else unloads) */
/* 0x4f33a0 */
int ras_load(void)
{
    if (ras_all_functions_loaded() != 0)
        return 1;
    return 0;               /* no dial-up in the SDL build (R03b D1): as when rasapi32.dll does not load */
}

/* FreeLibrary and clear the 0x24 bytes of module handle / connection / function pointers */
/* 0x4f3490 */
void ras_unload(void)
{
    if (DAT_00824650 != 0) {
        memclear(&DAT_00824650, 0x24);
    }
}

/* RasDial notification callback (stdcall, 3 args): formats the error text when error != 0 (result unused)
   and returns its first argument unchanged; the state switch of the original has no effect. */
/* 0x4f34c0 */
unsigned int __stdcall ras_dial_callback(unsigned int msg, unsigned int state, unsigned int error)
{
    char text[520];

    (void)state;
    if (error != 0)
        (*(RasGetErrorStringA_fn *)&g_pRasErrorStringA)(error, text, 0x201);
    return msg;
}

/* 1 if a connection exists or any phonebook entry exists (names go to the buffer at 0x824500) */
/* 0x4f3600 */
int ras_have_connection_or_entries(void)
{
    if (ras_has_network_connection() != 0)
        return 1;
    if (ras_get_entry_names((char *)&DAT_00824500) != 0)
        return 1;
    return 0;
}
