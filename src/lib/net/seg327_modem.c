/* seg327: modem link over TAPI (line callback, init/shutdown, device enumeration, dial, connect thread, modem_link_* ops). */
#include "nfs4.h"
#include <string.h>
#include <malloc.h>
#include "plat_win32.h"

/* R03b D1: the SDL build has no modem. modem_enumerate_devices lists no device, so g_nmodems stays 0, the "modem"
   button of the connection screen stays disabled and no line is ever opened: the code below that talks to TAPI
   and to the window and comm handles is never reached. Its Win32 calls go to stand-ins that fail (no handle, no
   message), and its log lines to the game's sprintf, so the SDL build has no Win32 reference here. */
#include <stdio.h>
static int mdm_no_handle(void *h) { (void)h; return 0; }
static int mdm_no_handle2(void *h, void *p) { (void)h; (void)p; return 0; }
static int mdm_no_msg(void *m) { (void)m; return 0; }
static int mdm_no_get_msg(void *m, void *h, unsigned int a, unsigned int b)
{
    (void)m; (void)h; (void)a; (void)b;
    return 0;
}
static int mdm_no_post(unsigned int t, unsigned int m, unsigned int w, int l)
{
    (void)t; (void)m; (void)w; (void)l;
    return 0;
}
#define wsprintfA                       sprintf
#define GetWindowLongA(h, i)            mdm_no_handle2((void *)(h), (void *)(i))
#define CloseHandle(h)                  mdm_no_handle((void *)(h))
#define GetCommProperties(h, p)         mdm_no_handle2((void *)(h), (void *)(p))
#define GetMessageA(m, h, a, b)         mdm_no_get_msg((void *)(m), (void *)(h), (a), (b))
#define TranslateMessage(m)             mdm_no_msg((void *)(m))
#define DispatchMessageA(m)             mdm_no_msg((void *)(m))
#define PostThreadMessageA(t, m, w, l)  mdm_no_post((t), (m), (w), (l))

/* ---- globals (unnamed in nfs4_globals.h) ---- */
typedef void (*rx_cb_fn)(NetConn *);
/* pointer words of the data block (spec R09a, notes/nfs4/ptr64/pending/seg327.tsv): the link being connected, the
   COMMPROP marker and the connect thread's handle */
#define T_LINK          (*(NetConn **)&g_t_link)
#define T_PROPS         (*(char **)&g_t_props)
#define T_THREAD        (*(HANDLE *)PSLOT_DATA(NFS4_BLK(g_t_thread_handle)))
/* the table of 20 {device id, name} entries (g_t_devtab, built by modem_enumerate_devices; a C struct, spec R09b) */
typedef struct ModemDev {
    int id;
    char *name;
} ModemDev;
#define DEV_SZ          ((int)sizeof(ModemDev))
#define DEV_NAME        ((int)offsetof(ModemDev, name))
/* link (NetConn) fields by raw offset: +0x38 state, +0x3c serial port, +0x40 device, +0x6c number to dial */
#define LNK_I(l, off)   (*(int *)((char *)(l) + (off)))
#define LNK_S(l, off)   (*(short *)((char *)(l) + (off)))
#define LNK_P(l, off)   (*(char **)PSLOT(NetConn, l, off))   /* pointer fields (NetConn.phone at 0x6c), spec R09b */

/* ---- lazy TAPI stubs of seg642 (all __stdcall; C since spec R06 T06, seg642_tapi.c) ---- */
typedef int (__stdcall *tapi_initialize_fn)(unsigned int *, int, void *, void *, unsigned int *);
typedef int (__stdcall *tapi_shutdown_fn)(unsigned int);
typedef int (__stdcall *tapi_negotiate_fn)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int *, void *);
typedef int (__stdcall *tapi_open_fn)(unsigned int, unsigned int, unsigned int *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, void *);
typedef int (__stdcall *tapi_close_fn)(unsigned int);
typedef int (__stdcall *tapi_devcaps_fn)(unsigned int, unsigned int, unsigned int, unsigned int, void *);
typedef int (__stdcall *tapi_getid_fn)(unsigned int, unsigned int, unsigned int, unsigned int, void *, const char *);
typedef int (__stdcall *tapi_getdevconfig_fn)(unsigned int, void *, const char *);
typedef int (__stdcall *tapi_setdevconfig_fn)(unsigned int, void *, unsigned int, const char *);
typedef int (__stdcall *tapi_setstatus_fn)(unsigned int, unsigned int, unsigned int);
typedef int (__stdcall *tapi_translate_fn)(unsigned int, unsigned int, unsigned int, const char *, unsigned int, unsigned int, void *);
typedef int (__stdcall *tapi_makecall_fn)(unsigned int, unsigned int *, const char *, unsigned int, void *);
typedef int (__stdcall *tapi_drop_fn)(unsigned int, void *, unsigned int);
typedef int (__stdcall *tapi_answer_fn)(unsigned int, void *, unsigned int);
typedef int (__stdcall *tapi_dealloc_fn)(unsigned int);
typedef int (__stdcall *tapi_devstatus_fn)(unsigned int, void *);

int __stdcall tapi_line_answer_stub(int, int, int);
#define tapi_line_answer(...)            ((tapi_answer_fn)(uintptr_t)tapi_line_answer_stub)(__VA_ARGS__)
int __stdcall tapi_line_close_stub(int);
#define tapi_line_close(...)             ((tapi_close_fn)(uintptr_t)tapi_line_close_stub)(__VA_ARGS__)
int __stdcall tapi_line_deallocate_call_stub(int);
#define tapi_line_deallocate_call(...)   ((tapi_dealloc_fn)(uintptr_t)tapi_line_deallocate_call_stub)(__VA_ARGS__)
int __stdcall tapi_line_drop_stub(int, int, int);
#define tapi_line_drop(...)              ((tapi_drop_fn)(uintptr_t)tapi_line_drop_stub)(__VA_ARGS__)
int __stdcall tapi_line_get_dev_caps_stub(int, int, int, int, int);
#define tapi_line_get_dev_caps(...)      ((tapi_devcaps_fn)(uintptr_t)tapi_line_get_dev_caps_stub)(__VA_ARGS__)
int __stdcall tapi_line_get_dev_config_stub(int, int, int);
#define tapi_line_get_dev_config(...)    ((tapi_getdevconfig_fn)(uintptr_t)tapi_line_get_dev_config_stub)(__VA_ARGS__)
int __stdcall tapi_line_get_id_stub(int, int, int, int, int, int);
#define tapi_line_get_id(...)            ((tapi_getid_fn)(uintptr_t)tapi_line_get_id_stub)(__VA_ARGS__)
int __stdcall tapi_line_get_line_dev_status_stub(int, int);
#define tapi_line_get_line_dev_status(...) ((tapi_devstatus_fn)(uintptr_t)tapi_line_get_line_dev_status_stub)(__VA_ARGS__)
int __stdcall tapi_line_initialize_stub(int, int, int, int, int);
#define tapi_line_initialize(...)        ((tapi_initialize_fn)(uintptr_t)tapi_line_initialize_stub)(__VA_ARGS__)
int __stdcall tapi_line_make_call_stub(int, int, int, int, int);
#define tapi_line_make_call(...)         ((tapi_makecall_fn)(uintptr_t)tapi_line_make_call_stub)(__VA_ARGS__)
int __stdcall tapi_line_negotiate_api_version_stub(int, int, int, int, int, int);
#define tapi_line_negotiate_api_version(...) ((tapi_negotiate_fn)(uintptr_t)tapi_line_negotiate_api_version_stub)(__VA_ARGS__)
int __stdcall tapi_line_open_stub(int, int, int, int, int, int, int, int, int);
#define tapi_line_open(...)              ((tapi_open_fn)(uintptr_t)tapi_line_open_stub)(__VA_ARGS__)
int __stdcall tapi_line_set_dev_config_stub(int, int, int, int);
#define tapi_line_set_dev_config(...)    ((tapi_setdevconfig_fn)(uintptr_t)tapi_line_set_dev_config_stub)(__VA_ARGS__)
int __stdcall tapi_line_set_status_messages_stub(int, int, int);
#define tapi_line_set_status_messages(...) ((tapi_setstatus_fn)(uintptr_t)tapi_line_set_status_messages_stub)(__VA_ARGS__)
int __stdcall tapi_line_shutdown_stub(int);
#define tapi_line_shutdown(...)          ((tapi_shutdown_fn)(uintptr_t)tapi_line_shutdown_stub)(__VA_ARGS__)
int __stdcall tapi_line_translate_address_stub(int, int, int, int, int, int, int);
#define tapi_line_translate_address(...) ((tapi_translate_fn)(uintptr_t)tapi_line_translate_address_stub)(__VA_ARGS__)

/* modem_tapi_line_callback: TAPI LINECALLBACK (__stdcall, 6 stack args). Logs the message into T_LOG and
   drives the modem state (T_STATE / T_FLAG) from LINE_CALLSTATE / LINE_REPLY. */
/* 0x55e450 */
void __stdcall modem_tapi_line_callback(unsigned int hdevice, unsigned int msg, unsigned int cbinst, unsigned int p1, unsigned int p2, unsigned int p3)
{
    unsigned char status[76];   /* LINEDEVSTATUS, never initialised by the original (dwTotalSize is garbage) */

    (void)cbinst;

    switch (msg) {
    case 1:   /* LINE_CALLINFO */
        wsprintfA((&g_t_log), "LINE_CALLINFO param1: %d param2: %d  param3: %d\n", p1, p2, p3);
        g_last_msg = (&g_t_log);
        return;
    case 2:   /* LINE_CALLSTATE */
        wsprintfA((&g_t_log), "LINE_CALLSTATE  param1: %d param2: %d  param3: %d\n", p1, p2, p3);
        g_last_msg = (&g_t_log);
        if (p1 < 0x10) {
            if (p1 < 2) {
                if (p1 == 1) {            /* IDLE */
                    tapi_line_deallocate_call(g_t_hcall);
                    g_t_flag = p1;
                    return;
                }
            } else if (p1 <= 2) {         /* OFFERING: answer */
                tapi_line_answer(hdevice, 0, 0);
                g_t_hcall = hdevice;
                return;
            }
        } else if (p1 > 0x10) {
            if (p1 < 0x80) {
                if (p1 == 0x40) {         /* BUSY */
                    g_t_state = 0xc;
                    g_t_flag = 1;
                    return;
                }
            } else if (p1 > 0x80 && p1 >= 0x100) {
                if (p1 <= 0x100) {        /* CONNECTED */
                    modem_fetch_comm_handle();
                    g_t_state = 9;
                    g_t_flag = 1;
                    return;
                }
                if (p1 == 0x4000) {       /* DISCONNECTED: p2 = reason */
                    if (p2 >= 8) {
                        if (p2 <= 8) {
                            g_t_state = 0xe;
                            g_t_flag = 1;
                            return;
                        }
                        if (p2 >= 0x20) {
                            if (p2 <= 0x20) {
                                g_t_flag = 1;
                                g_t_state = 0xc;
                                return;
                            }
                            if (p2 == 0x40) {
                                g_t_state = 0xd;
                                g_t_flag = 1;
                                return;
                            }
                        }
                    }
                    g_t_state = 0xb;
                    g_t_flag = 1;
                    return;
                }
            }
        }
        return;
    case 8:   /* LINE_LINEDEVSTATE */
        wsprintfA((&g_t_log), "LINE_DEVSTATE param1: %d  param2: %d  param3: %d\n", p1, p2, p3);
        g_last_msg = (&g_t_log);
        tapi_line_get_line_dev_status(g_t_hline, status);
        return;
    case 0xc: /* LINE_REPLY */
        wsprintfA((&g_t_log), "LINE_REPLY  param1: %d param2: %d  param3: %d\n", p1, p2, p3);
        g_last_msg = (&g_t_log);
        if (p2 != 0) {
            g_t_state = 0xf;
            g_t_flag = 1;
        }
        return;
    default:
        wsprintfA((&g_t_log), "Unhandled message: %d param1: %d  param2: %d  param3: %d\n", msg, p1, p2, p3);
        g_last_msg = (&g_t_log);
        return;
    }
}

/* modem_tapi_shutdown: sleeps 1 s, then drops the call, closes the line / comm handle / serial port,
   frees the device caps and device table and shuts TAPI down. */
/* 0x55e6c0 */
void modem_tapi_shutdown(void)
{
    int i;
    void *p;

    thread_sleep(1000);
    if (g_t_hcall != 0)
        tapi_line_deallocate_call(g_t_hcall);
    if (g_t_hline != 0) {
        if (tapi_line_close(g_t_hline) != 0)
            g_last_msg = (&DAT_005aa8f0);          /* "lineClose failed\n" */
    }
    if (T_LINK == 0 || LNK_I(T_LINK, 0x3c) == -1) {
        if (g_t_commh != 0) {
            if (CloseHandle(g_t_commh) == 0)
                g_last_msg = (&DAT_005aa904);      /* "Closing Modem Handle Failed\n" */
        }
    } else {
        serial_close(LNK_I(T_LINK, 0x3c));
        T_LINK = 0;
    }
    if (g_t_devcaps != 0) {
        mem_free(g_t_devcaps);
        g_t_devcaps = 0;
    }
    if (g_t_devtab != 0) {
        for (i = 0; i < g_t_ndevs; i++) {
            p = *(void **)(g_t_devtab + i * DEV_SZ + DEV_NAME);
            if (p != 0)
                mem_free(p);
        }
        mem_free(g_t_devtab);
        g_t_devtab = 0;
    }
    if (tapi_line_shutdown(g_t_hlineapp) != 0)
        g_last_msg = (&DAT_005aa924);              /* "lineShutdown failed\n" */
}

/* modem_open_line: initialise TAPI, open the selected line, read the comm properties, re-initialise
   with the requested answer mode and reopen. Returns 0 on success, else an error code. */
/* 0x55e7f0 */
int modem_open_line(int answer_mode)
{
    int hinst, r;

    g_t_state = 0;
    if (g_sel_dev == -1) {
        g_t_state = 0;
        return 10;
    }
    hinst = GetWindowLongA(win_get_hwnd(), -6);   /* GWL_HINSTANCE */
    r = modem_tapi_init(hinst, 1);
    if (r != 0) {
        modem_tapi_shutdown();
        return r;
    }
    if (modem_open_selected_line() != 0) {
        modem_query_comm_props();
        modem_tapi_shutdown();
        thread_sleep(500);
        r = modem_tapi_init(hinst, answer_mode);
        if (r != 10) {
            if (modem_open_selected_line() == 0)
                return 10;
            return 0;
        }
    }
    modem_tapi_shutdown();
    return 10;
}

/* modem_tapi_init: clear the TAPI state and lineInitialize; 0 ok, 7 no devices, 10 failure. */
/* 0x55e890 */
int modem_tapi_init(int hinst, int incoming)
{
    g_t_devcaps = 0;
    g_t_commh = 0;
    g_t_hcall = 0;
    g_t_hline = 0;
    g_t_devtab = 0;
    g_t_incoming = incoming;
    if (tapi_line_initialize(&g_t_hlineapp, hinst, (void *)(uintptr_t)modem_tapi_line_callback, 0, &g_t_numdevs) != 0)
        return 10;
    if (g_t_numdevs == 0)
        return 7;
    return 0;
}

/* modem_select_device: pick data modem #index of the enumerated table as the line to use. */
/* 0x55e8f0 */
int modem_select_device(int index)
{
    if (g_t_devtab == 0) {
        modem_enumerate_devices();
        if (g_t_ndevs <= index)
            return 0;
    } else if (g_t_ndevs <= index) {
        return 0;
    }
    g_sel_dev = *(int *)(g_t_devtab + index * DEV_SZ);
    return 1;
}

/* modem_enumerate_devices: list the TAPI devices that support data modem media; fills the
   {device id, name} table (max 20 entries, not bounds checked by the original); returns the count. */
/* 0x55e930 */
int modem_enumerate_devices(void)
{
    g_t_ndevs = 0;
    return 0;                                       /* no modem in the SDL build (R03b D1) */
}

/* modem_open_selected_line: negotiate, read the caps and lineOpen the selected device; 1 on success. */
/* 0x55eb10 */
int modem_open_selected_line(void)
{
    unsigned char ext_id[16];

    if (g_sel_dev == -1)
        return 0;
    if (tapi_line_negotiate_api_version(g_t_hlineapp, g_sel_dev, 0x10004, 0x10004, &g_t_apiver, ext_id) != 0)
        return 0;
    if (modem_get_line_devcaps(g_sel_dev) != 0)
        return 0;
    if (tapi_line_open(g_t_hlineapp, g_sel_dev, &g_t_hline, g_t_apiver, 0, 0, g_t_incoming != 0 ? 4 : 1, 0x10, 0) != 0)
        return 0;
    if (T_PROPS != 0) {
        modem_adjust_dev_config();
        tapi_line_set_status_messages(g_t_hline, ((unsigned int *)g_t_devcaps)[0x20], 0);
    }
    return 1;
}

/* modem_query_comm_props: lineGetID "comm/datamodem" -> comm handle; GetCommProperties into the
   COMMPROP at 0x9edb40 (wPacketLength 0x1000, dwProvSpec1 = COMMPROP_INITIALIZED); 1 on success. */
/* 0x55ebe0 */
int modem_query_comm_props(void)
{
    unsigned int buf[2000];      /* VARSTRING, 8000 bytes */
    HANDLE h;
    BOOL ok;

    memset(buf, 0, 8000);
    buf[0] = 8000;
    if (tapi_line_get_id(g_t_hline, 0, 0, 1, buf, "comm/datamodem") != 0)
        return 0;
    h = *(HANDLE *)((char *)buf + buf[5]);
    (*(unsigned short *)&DAT_009edb40) = 0x1000;
    DAT_009edb74 = 0xe73cf52e;
    ok = GetCommProperties(h, (LPCOMMPROP)&DAT_009edb40);
    CloseHandle(*(HANDLE *)((char *)buf + buf[5]));
    if (ok == 0)
        return 0;
    T_PROPS = (char *)&DAT_009edb40 + 0x3c;
    return 1;
}

/* modem_adjust_dev_config: fetch the "comm/datamodem" device config, clear the low 3 bits of a byte
   in it and set it back. Returns 1 when lineSetDevConfig FAILED (reproduced), 0 otherwise. */
/* 0x55ec90 */
int modem_adjust_dev_config(void)
{
    unsigned int buf[2000];      /* VARSTRING, 8000 bytes */
    int r;

    memset(buf, 0, 8000);
    buf[0] = 8000;
    if (tapi_line_get_dev_config(g_sel_dev, buf, "comm/datamodem") != 0 || buf[1] > buf[0])
        return 0;
    ((unsigned char *)buf)[buf[5] + 0x5c] &= 0xf8;
    r = tapi_line_set_dev_config(g_sel_dev, (char *)buf + buf[5], buf[4], "comm/datamodem");
    return r != 0;
}

/* modem_get_line_devcaps: lineGetDevCaps into a "tapiLineDevCaps" buffer (regrown to dwNeededSize);
   returns the TAPI error (0 = ok). */
/* 0x55ed20 */
int modem_get_line_devcaps(int dev_id)
{
    unsigned int size;
    int r;

    if (g_t_devcaps != 0) {
        mem_free(g_t_devcaps);
        g_t_devcaps = 0;
    }
    g_t_devcaps = mem_alloc("tapiLineDevCaps", 0xf0, g_heap_default_flags);
    *g_t_devcaps = 0xf0;
    for (;;) {
        r = tapi_line_get_dev_caps(g_t_hlineapp, dev_id, g_t_apiver, 0, g_t_devcaps);
        if (r != 0) {
            mem_free(g_t_devcaps);
            g_t_devcaps = 0;
            return r;
        }
        size = g_t_devcaps[1];
        if (size <= *g_t_devcaps)
            break;
        mem_free(g_t_devcaps);
        g_t_devcaps = mem_alloc("tapiLineDevCaps", size, g_heap_default_flags);
        *g_t_devcaps = size;
    }
    return 0;
}

/* modem_dial: lineTranslateAddress (twice, second time with the needed size) then lineMakeCall with
   LINECALLPARAMS (data modem, 3000 ms). 1 on success, 0 on failure (state 0xf on TAPI error). */
/* 0x55edd0 */
int modem_dial(char *number)
{
    unsigned int *first, *out;
    unsigned int needed;
    unsigned int *cp;
    int r;

    if (number == 0 || g_t_hline == 0)
        return 0;
    first = (unsigned int *)alloca(0x28);
    out = first;
    *first = 0x28;
    r = tapi_line_translate_address(g_t_hlineapp, g_sel_dev, 0x10004, number, 0, 2, first);
    if (r == 0) {
        needed = first[1];
        out = (unsigned int *)alloca((needed + 3) & ~3u);
        *out = needed;
        r = tapi_line_translate_address(g_t_hlineapp, g_sel_dev, 0x10004, number, 0, 2, out);
    }
    if (r == 0) {
        unsigned int off = out[4];
        cp = mem_alloc("tapiLineCallParams", 0x70, g_heap_default_flags);
        memset(cp, 0, 0x70);
        cp[0] = 0x70;
        cp[1] = 1;
        cp[4] = 0x10;
        cp[5] = 1;
        cp[0xb] = 3000;
        r = tapi_line_make_call(g_t_hline, &g_t_hcall, (char *)out + off, out[8], cp);
        mem_free(cp);
    }
    if (r < 0) {
        g_t_state = 0xf;
        return 0;
    }
    return 1;
}

/* modem_fetch_comm_handle: lineGetID "comm/datamodem" of the call into a "tapiVarString" buffer
   (regrown); stores the comm HANDLE; 0 ok, -1 failure. */
/* 0x55ef20 */
int modem_fetch_comm_handle(void)
{
    unsigned int *p, size;

    p = mem_alloc("tapiVarString", 0x18, g_heap_default_flags);
    *p = 0x18;
    for (;;) {
        if (tapi_line_get_id(0, 0, g_t_hcall, 4, p, "comm/datamodem") != 0) {
            mem_free(p);
            return -1;
        }
        size = p[1];
        if (size <= *p)
            break;
        mem_free(p);
        p = mem_alloc("tapiVarString", size, g_heap_default_flags);
        *p = size;
    }
    g_t_commh = *(void **)((char *)p + p[5]);
    mem_free(p);
    return 0;
}

/* modem_hangup: lineDrop the current call. */
/* 0x55efb0 */
void modem_hangup(void)
{
    if (g_t_hcall == 0)
        return;
    tapi_line_drop(g_t_hcall, 0, 0);
    g_last_msg = (&DAT_005aa998);                  /* "Hangup - lineDrop processed\n" */
}

/* modem_connect_thread: thread body. Opens the line and dials (or waits for a call), then pumps
   window messages until the link is cancelled, hangs up and shuts TAPI down. */
/* 0x55efe0 */
void modem_connect_thread(void)
{
    MSG msg;
    int ok;

    if (modem_select_device(LNK_I(T_LINK, 0x40)) == 0) {
        g_t_state = 0x80000002;
        T_LINK = 0;
        return;
    }
    g_t_state = modem_open_line(LNK_P(T_LINK, 0x6c) == 0);
    if (g_t_state == 0) {
        char *number;
        g_t_state = 2;
        number = LNK_P(T_LINK, 0x6c);
        if (number == 0 || modem_dial(number) != 0)
            ok = 1;
        else
            ok = 0;
        LNK_I(T_LINK, 0x38) = ok;
        g_t_flag = 0;
        event_set((*(HANDLE *)&g_conn_event));
        while (LNK_I(T_LINK, 0x38) != 0) {
            if (GetMessageA(&msg, 0, 0, 0) == 0) {
                thread_sleep(1);
            } else {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }
        modem_hangup();
    }
    modem_tapi_shutdown();
}

/* modem_request_thread_quit: if the connect thread is still running, clear the link state and post
   it a message to break its message loop, then wait for it. */
/* 0x55f0e0 */
void modem_request_thread_quit(void)
{
    if (event_poll(T_THREAD) == 0 && T_LINK != 0) {
        LNK_I(T_LINK, 0x38) = 0;
        PostThreadMessageA(g_t_thread_id, 0x4c8, 0, 0);
        event_wait(T_THREAD);
    }
}

/* modem_connect: start the connect thread and wait (pumping timers) until the call is up, failed or
   cancelled; registers the comm handle as a serial port. Returns link+0x38 (nonzero = connected). */
/* 0x55f130 */
int modem_connect(NetConn *link, void *rx_callback)
{
    HANDLE evs[2];
    int ok;

    T_LINK = link;
    (*(rx_cb_fn *)&g_rx_callback) = (rx_cb_fn)rx_callback;
    g_t_state = 0;
    LNK_I(link, 0x3c) = -1;
    LNK_I(link, 0x38) = 0;
    g_t_flag = 1;
    (*(HANDLE *)&g_conn_event) = event_create();
    if ((*(HANDLE *)&g_conn_event) == 0)
        return LNK_I(link, 0x38);
    CS_ENTER((*(LPCRITICAL_SECTION *)&g_thread_create_cs));
    ok = thread_create(modem_connect_thread, 0, 1, -1, &g_t_thread_handle) != NULL;   /* the handle, only tested */
    CS_LEAVE((*(LPCRITICAL_SECTION *)&g_thread_create_cs));
    if (ok == 0) {
        g_t_state = 1;
    } else {
        evs[0] = (*(HANDLE *)&g_conn_event);
        evs[1] = T_THREAD;
        event_wait_multiple(2, evs);
        while (g_t_flag == 0 && ((int (*)(NetConn *))link->cancel_cb)(link) == 0) {
            if (thread_is_current(0) == 0) {
                thread_sleep(0);
            } else if (timer_dispatch(0) < 0) {
                break;
            }
            if (LNK_I(link, 0x38) == 0)
                break;
            thread_sleep(1000 / g_timer_rate_hz);
        }
        if (g_t_flag == 0 || g_t_state != 9)
            modem_request_thread_quit();
    }
    if (LNK_I(link, 0x38) != 0 && g_t_state == 9 && g_t_commh != 0)
        LNK_I(link, 0x3c) = serial_register_port(-1, g_t_commh);
    event_close((*(HANDLE *)&g_conn_event));
    (*(HANDLE *)&g_conn_event) = 0;
    return LNK_I(link, 0x38);
}

/* modem_link_cancel: link ops slot, cancel the connect thread. */
/* 0x55f2a0 */
int modem_link_cancel(void)
{
    modem_request_thread_quit();
    return 1;
}

/* modem_link_rx_count: bytes waiting on the link's serial port. */
/* 0x55f2b0 */
int modem_link_rx_count(NetConn *link)
{
    return serial_get_rx_count(LNK_I(link, 0x3c));
}

/* modem_link_poll: link ops slot. While connected and bytes are waiting, call the rx callback with
   the link; if the modem is not connected, cancel the connect thread. Returns link+0x38. */
/* 0x55f2c0 */
int modem_link_poll(NetConn *link)
{
    if (g_t_state == 9) {
        if ((*(rx_cb_fn *)&g_rx_callback) != 0 && modem_link_rx_count(link) != 0)
            (*(rx_cb_fn *)&g_rx_callback)(link);
    } else {
        modem_request_thread_quit();
    }
    return LNK_I(link, 0x38);
}

/* modem_link_tx_free: free space in the link's tx ring. */
/* 0x55f300 */
int modem_link_tx_free(NetConn *link)
{
    return serial_get_tx_free(LNK_I(link, 0x3c));
}

/* modem_link_read: read n bytes from the serial port; returns the absolute value of the result. */
/* 0x55f310 */
int modem_link_read(NetConn *link, unsigned char *buf, int n)
{
    int r = serial_read(LNK_I(link, 0x3c), n, buf);
    if (r >= 0)
        return r;
    return -r;
}

/* modem_link_write: write n bytes if they fit the tx ring (returns serial_write_atomic's result). */
/* 0x55f340 */
int modem_link_write(NetConn *link, unsigned char *buf, int n)
{
    return serial_write_atomic(LNK_I(link, 0x3c), n, buf);
}

/* modem_link_open: default timeouts (+0x2e/+0x30/+0x32 from the timer rate), +0x2c = 6, then
   netconn_open with the modem provider descriptor and ops table. */
/* 0x55f360 */
int modem_link_open(NetConn *link, int arg, char variant)
{
    int rate = g_timer_rate_hz;
    void *provider = variant == 0 ? (void *)&g_serial_prov_a : (void *)&g_serial_prov_b;

    if (link != 0) {
        if (LNK_S(link, 0x2e) == 0)
            LNK_S(link, 0x2e) = (short)(rate / 16);
        if (LNK_S(link, 0x30) == 0)
            LNK_S(link, 0x30) = (short)(rate / 4);
        if (LNK_S(link, 0x32) == 0)
            LNK_S(link, 0x32) = (short)(rate / 4);
        LNK_S(link, 0x2c) = 6;
    }
    g_timer_rate_hz = rate;    /* the original stores its register copy back (a no-op) */
    return netconn_open(link, provider, NFS4_BLK(DAT_005c5ed8), arg, (int)variant);   /* the transport table by its block address (seg443 PktTransport) */
}

/* modem_get_device_name: name of data modem #index (enumerates on first use), or NULL. */
/* 0x55f400 */
char *modem_get_device_name(unsigned int index)
{
    if (g_t_devtab == 0)
        modem_enumerate_devices();
    if ((int)index >= 0 && index < (unsigned int)g_t_ndevs)
        return *(char **)(g_t_devtab + DEV_NAME + index * DEV_SZ);
    return 0;
}
