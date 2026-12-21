/* seg442: serial port driver: overlapped I/O, IO thread, command queue, DTR, PurgeComm. */
#include "nfs4.h"
#include <stdio.h>
#include <strings.h>

/* ---- Win32 imports, called through the game's import table (slots in .idata) ---- */
typedef void (__stdcall *iat_vp_fn)(void *);                                     /* Enter/LeaveCriticalSection */
typedef void (__stdcall *iat_setlasterr_fn)(unsigned int);                       /* SetLastError */
typedef unsigned int (__stdcall *iat_getlasterr_fn)(void);                       /* GetLastError */
typedef int (__stdcall *iat_hu_fn)(void *, unsigned int);                        /* EscapeCommFunction, PurgeComm */
typedef int (__stdcall *iat_hp_fn)(void *, void *);                              /* GetCommModemStatus/GetCommState/SetCommState/SetCommTimeouts */
typedef int (__stdcall *iat_close_fn)(void *);                                   /* CloseHandle */
typedef int (__stdcall *iat_rw_fn)(void *, void *, unsigned int, unsigned int *, void *);   /* ReadFile, WriteFile */
typedef int (__stdcall *iat_gor_fn)(void *, void *, unsigned int *, int);        /* GetOverlappedResult */
typedef void *(__stdcall *iat_createevent_fn)(void *, int, int, const char *);   /* CreateEventA */
typedef void *(__stdcall *iat_createfile_fn)(const char *, unsigned int, unsigned int, void *, unsigned int,
                                             unsigned int, void *);               /* CreateFileA */

/* R03b D1: the SDL build has no serial port. serial_open's CreateFileA fails as for a port that does not exist, and
   the modem, the other caller of serial_register_port, lists no device (seg327), so no port is ever registered and
   the io thread never runs. The Win32 calls of this file (through the game's import table in the normal build) go
   to stand-ins of the same shape that fail like a missing port: the code stays as it is, and the SDL build has no
   Win32 reference here. */
static void *__stdcall ser_no_CreateFileA(const char *n, unsigned int a, unsigned int s, void *sa, unsigned int d,
                                          unsigned int f, void *t)
{
    (void)n; (void)a; (void)s; (void)sa; (void)d; (void)f; (void)t;
    return (void *)-1;                              /* INVALID_HANDLE_VALUE */
}
static unsigned int ser_err;
static unsigned int __stdcall ser_no_GetLastError(void) { return ser_err; }
static void __stdcall ser_no_SetLastError(unsigned int e) { ser_err = e; }
static int __stdcall ser_no_hu(void *h, unsigned int v) { (void)h; (void)v; ser_err = 6; return 0; }
static int __stdcall ser_no_hp(void *h, void *p) { (void)h; (void)p; ser_err = 6; return 0; }
static int __stdcall ser_no_close(void *h) { (void)h; ser_err = 6; return 0; }
static int __stdcall ser_no_rw(void *h, void *b, unsigned int n, unsigned int *r, void *o)
{
    (void)h; (void)b; (void)n; (void)r; (void)o;
    ser_err = 6;                                    /* ERROR_INVALID_HANDLE */
    return 0;
}
static int __stdcall ser_no_gor(void *h, void *o, unsigned int *n, int w)
{
    (void)h; (void)o; (void)n; (void)w;
    ser_err = 6;
    return 0;
}
static void *__stdcall ser_no_CreateEventA(void *sa, int m, int i, const char *n)
{
    (void)sa; (void)m; (void)i; (void)n;
    return NULL;
}
static unsigned int __stdcall ser_no_wait(unsigned int c, void **h, int a, unsigned int t, int al)
{
    (void)c; (void)h; (void)a; (void)t; (void)al;
    return 0xffffffff;                              /* WAIT_FAILED */
}
static void *ser_iat[] = {
    (void *)ser_no_CreateFileA, (void *)ser_no_GetLastError, (void *)ser_no_SetLastError, (void *)ser_no_hu,
    (void *)ser_no_hp, (void *)ser_no_close, (void *)ser_no_rw, (void *)ser_no_gor, (void *)ser_no_CreateEventA,
    (void *)ser_no_wait
};
#undef IAT_CreateFileA
#undef IAT_GetLastError
#undef IAT_SetLastError
#undef IAT_EscapeCommFunction
#undef IAT_PurgeComm
#undef IAT_GetCommModemStatus
#undef IAT_GetCommState
#undef IAT_SetCommState
#undef IAT_SetCommTimeouts
#undef IAT_CloseHandle
#undef IAT_SetEvent
#undef IAT_ReadFile
#undef IAT_WriteFile
#undef IAT_GetOverlappedResult
#undef IAT_CreateEventA
#undef IAT_WaitForMultipleObjectsEx
#define IAT_CreateFileA         ser_iat[0]
#define IAT_GetLastError        ser_iat[1]
#define IAT_SetLastError        ser_iat[2]
#define IAT_EscapeCommFunction  ser_iat[3]
#define IAT_PurgeComm           ser_iat[3]
#define IAT_GetCommModemStatus  ser_iat[4]
#define IAT_GetCommState        ser_iat[4]
#define IAT_SetCommState        ser_iat[4]
#define IAT_SetCommTimeouts     ser_iat[4]
#define IAT_CloseHandle         ser_iat[5]
#define IAT_SetEvent            ser_iat[5]
#define IAT_ReadFile            ser_iat[6]
#define IAT_WriteFile           ser_iat[6]
#define IAT_GetOverlappedResult ser_iat[7]
#define IAT_CreateEventA        ser_iat[8]
#define IAT_WaitForMultipleObjectsEx ser_iat[9]

/* R03 T03: the io thread waits on the overlapped I/O events of Win32 together with its wake event, which the events
   of seg191 (SDL, src/platform/sdl_thread.c) cannot do: this file keeps events of its own (in the SDL build, the
   stand-ins above) */
typedef unsigned int (__stdcall *iat_wait_fn)(unsigned int, void **, int, unsigned int, int);
static HANDLE ser_event_create(void)
{
    return (*(iat_createevent_fn *)&IAT_CreateEventA)(NULL, 0, 0, NULL);
}

static void ser_event_set(HANDLE ev)
{
    (*(iat_close_fn *)&IAT_SetEvent)(ev);
}

static HANDLE ser_wait_any(DWORD count, HANDLE *h, DWORD timeout_ms)
{
    int r = (int)(*(iat_wait_fn *)&IAT_WaitForMultipleObjectsEx)(count, h, 0, timeout_ms, 0);

    return r < 0 || r >= (int)count ? NULL : h[r];
}

static int ser_event_poll(HANDLE ev)
{
    HANDLE h = ev;

    return ser_wait_any(1, &h, 0) == h;         /* NULL quirk of event_poll kept */
}

static void ser_event_wait_multiple(DWORD count, HANDLE *h)
{
    ser_wait_any(count, h, 0xffffffff);
}

static void ser_event_close(HANDLE ev)
{
    (*(iat_close_fn *)&IAT_CloseHandle)(ev);
}
#define event_create            ser_event_create
#define event_set               ser_event_set
#define event_poll              ser_event_poll
#define event_wait_multiple     ser_event_wait_multiple
#define event_close             ser_event_close

/* OVERLAPPED of Win32 (20 bytes on i686, the event HANDLE at +0x10; spec R09b: a struct, so the HANDLE has its
   natural size on x86-64) */
typedef struct SerOverlapped {
    uintptr_t internal;
    uintptr_t internal_high;
    unsigned int offset;
    unsigned int offset_high;
    HANDLE event;
} SerOverlapped;

/* ---- port record (0x450 bytes on i686, "serialbuf") ---- */
typedef struct SerialPort {
    int command;                    /* 0x000 pending command for the io thread: 1 io, 2 flush rx, 3 flush tx, 4 close */
    void *hcomm;                    /* 0x004 */
    int rx_pending;                 /* 0x008 overlapped ReadFile in flight */
    int rx_head;                    /* 0x00c */
    int rx_count;                   /* 0x010 */
    unsigned int rx_nread;          /* 0x014 */
    SerOverlapped rx_ovl;           /* 0x018 OVERLAPPED (hEvent at 0x28) */
    unsigned char rx_buf[0x200];    /* 0x02c */
    int tx_pending;                 /* 0x22c */
    int tx_head;                    /* 0x230 */
    int tx_count;                   /* 0x234 */
    unsigned int tx_nwritten;       /* 0x238 */
    SerOverlapped tx_ovl;           /* 0x23c OVERLAPPED (hEvent at 0x24c) */
    unsigned char tx_buf[0x200];    /* 0x250 */
} SerialPort;
/* the OVERLAPPED hEvent of each direction */
#define RX_EVENT(p)  ((p)->rx_ovl.event)
#define TX_EVENT(p)  ((p)->tx_ovl.event)

#define SER_IO_PENDING 0x3e5

/* the lock is created on first use */
#define ENSURE_CS()  do { if (g_serial_cs == NULL) g_serial_cs = cs_create(); } while (0)
#define SER_CS_ENTER()   CS_ENTER_IAT(g_serial_cs)
#define SER_CS_LEAVE()   CS_LEAVE_IAT(g_serial_cs)

/* close every open port (exit handler) */
/* 0x5754a0 */
void serial_close_all(void)
{
    int i = 0;

    if (g_port_count != 0) {
        do {
            int p = i++;
            serial_close(p);
        } while (i < 16 && g_port_count != 0);
    }
}

/* store a command for the io thread and wake it (the lock must exist) */
/* 0x5754d0 */
void serial_post_command(int port, int cmd)
{
    SerialPort *p;

    SER_CS_ENTER();
    p = (((SerialPort * *)&g_ports))[port];
    if (p == NULL) {
        SER_CS_LEAVE();
        return;
    }
    p->command = cmd;
    event_set(g_wake_event);
    SER_CS_LEAVE();
}

/* start overlapped reads while the rx ring has room, overlapped writes while the tx ring has data */
/* 0x575520 */
void serial_pump_io(void *port)
{
    SerialPort *p = port;
    int tail, len, head;
    unsigned int err;

    SER_CS_ENTER();
    if (p->rx_pending == 0) {
        while (p->rx_count < 0x200) {
            tail = (p->rx_head + p->rx_count) & 0x1ff;
            if (tail >= p->rx_head)
                len = 0x200 - tail;
            else
                len = p->rx_head - tail;
            p->rx_ovl.internal = 0;
            p->rx_ovl.internal_high = 0;
            p->rx_ovl.offset = 0;
            p->rx_ovl.offset_high = 0;
            if ((*(iat_rw_fn *)&IAT_ReadFile)(p->hcomm, p->rx_buf + tail, len, &p->rx_nread, &p->rx_ovl) != 0) {
                p->rx_count += p->rx_nread;
                if (p->rx_pending != 0)
                    break;
            } else {
                err = (*(iat_getlasterr_fn *)&IAT_GetLastError)();
                if (err == 0 || err == SER_IO_PENDING)
                    p->rx_pending = 1;
                break;
            }
        }
    }
    while (p->tx_pending == 0 && p->tx_count > 0) {
        head = p->tx_head;
        if (p->tx_count + head > 0x200)
            len = 0x200 - head;
        else
            len = p->tx_count;
        p->tx_ovl.internal = 0;
        p->tx_ovl.internal_high = 0;
        p->tx_ovl.offset = 0;
        p->tx_ovl.offset_high = 0;
        if ((*(iat_rw_fn *)&IAT_WriteFile)(p->hcomm, p->tx_buf + head, len, &p->tx_nwritten, &p->tx_ovl) != 0) {
            p->tx_count -= p->tx_nwritten;
            p->tx_head = (p->tx_head + p->tx_nwritten) & 0x1ff;
        } else {
            err = (*(iat_getlasterr_fn *)&IAT_GetLastError)();
            if (err == 0 || err == SER_IO_PENDING)
                p->tx_pending = 1;
            break;
        }
    }
    SER_CS_LEAVE();
}

/* complete finished overlapped reads/writes and update the ring counters */
/* 0x5756d0 */
void serial_poll_overlapped(void *port)
{
    SerialPort *p = port;
    unsigned int n;

    SER_CS_ENTER();
    if (p->rx_pending != 0) {
        if (event_poll(RX_EVENT(p)) != 0) {
            if ((*(iat_gor_fn *)&IAT_GetOverlappedResult)(p->hcomm, &p->rx_ovl, &n, 0) != 0) {
                if (n != 0)
                    p->rx_count += n;
                p->rx_pending = 0;
            } else {
                p->rx_pending = ((*(iat_getlasterr_fn *)&IAT_GetLastError)() == SER_IO_PENDING) ? 1 : 0;
            }
        }
    }
    if (p->tx_pending != 0) {
        if (event_poll(TX_EVENT(p)) != 0) {
            if ((*(iat_gor_fn *)&IAT_GetOverlappedResult)(p->hcomm, &p->tx_ovl, &n, 0) != 0) {
                if (n != 0) {
                    p->tx_count -= n;
                    p->tx_head = (p->tx_head + n) & 0x1ff;
                }
                p->tx_pending = 0;
            } else {
                p->tx_pending = ((*(iat_getlasterr_fn *)&IAT_GetLastError)() == SER_IO_PENDING) ? 1 : 0;
            }
        }
    }
    SER_CS_LEAVE();
}

/* wait on the wake event plus the overlapped events of every pending read/write */
/* 0x575810 */
void serial_wait_events(void)
{
    HANDLE h[33];
    int n = 1;
    int i;
    SerialPort *p;

    h[0] = (HANDLE)g_wake_event;
    for (i = 0; i < 16; i++) {
        p = (((SerialPort * *)&g_ports))[i];
        if (p == NULL)
            continue;
        if (p->rx_pending != 0)
            h[n++] = RX_EVENT(p);
        if (p->tx_pending != 0)
            h[n++] = TX_EVENT(p);
    }
    event_wait_multiple(n, h);
}

/* io thread body: loops while ports exist: wait, complete I/O, run posted commands, pump I/O */
/* 0x575870 */
void serial_io_thread(void)
{
    int i;
    SerialPort *p;

    g_wake_event = event_create();
    if (g_port_count != 0) {
        do {
            serial_wait_events();
            for (i = 0; i < 16; i++) {
                p = (((SerialPort * *)&g_ports))[i];
                if (p == NULL)
                    continue;
                serial_poll_overlapped(p);
                if (p->command != 0) {
                    SER_CS_ENTER();
                    switch (p->command) {
                    case 2:    /* flush rx */
                        (*(iat_hu_fn *)&IAT_PurgeComm)(p->hcomm, 0xa);
                        serial_poll_overlapped(p);
                        p->rx_head = 0;
                        p->rx_count = 0;
                        break;
                    case 3:    /* flush tx */
                        (*(iat_hu_fn *)&IAT_PurgeComm)(p->hcomm, 0x5);
                        serial_poll_overlapped(p);
                        p->tx_head = 0;
                        p->tx_count = 0;
                        break;
                    case 4:    /* close */
                        (*(iat_hu_fn *)&IAT_PurgeComm)(p->hcomm, 0xf);
                        serial_poll_overlapped(p);
                        (*(iat_close_fn *)&IAT_CloseHandle)(p->hcomm);
                        event_close(RX_EVENT(p));
                        event_close(TX_EVENT(p));
                        g_port_count--;
                        (((SerialPort * *)&g_ports))[i] = NULL;
                        break;
                    default:
                        break;
                    }
                    p->command = 0;
                    SER_CS_LEAVE();
                }
                if ((((SerialPort * *)&g_ports))[i] != NULL)
                    serial_pump_io(p);
            }
        } while (g_port_count != 0);
    }
    event_close((HANDLE)g_wake_event);
    g_wake_event = NULL;
}

/* 0 <= port < 16 and the slot is in use */
/* 0x5759b0 */
int serial_port_valid(int port)
{
    if (port < 0 || port >= 16)
        return 0;
    if ((((SerialPort * *)&g_ports))[port] == NULL)
        return 0;
    return 1;
}

/* EscapeCommFunction(SETDTR) */
/* 0x5759e0 */
void serial_set_dtr(int port)
{
    (*(iat_setlasterr_fn *)&IAT_SetLastError)(0);
    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) == 0) {
        SER_CS_LEAVE();
        return;
    }
    (*(iat_hu_fn *)&IAT_EscapeCommFunction)((((SerialPort * *)&g_ports))[port]->hcomm, 5);
    SER_CS_LEAVE();
}

/* EscapeCommFunction(CLRDTR) */
/* 0x575a50 */
void serial_clear_dtr(int port)
{
    (*(iat_setlasterr_fn *)&IAT_SetLastError)(0);
    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) == 0) {
        SER_CS_LEAVE();
        return;
    }
    (*(iat_hu_fn *)&IAT_EscapeCommFunction)((((SerialPort * *)&g_ports))[port]->hcomm, 6);
    SER_CS_LEAVE();
}

/* 1 when the carrier detect line (MS_RLSD_ON) is set */
/* 0x575ac0 */
int serial_get_carrier(int port)
{
    int result = 0;
    unsigned int status;

    (*(iat_setlasterr_fn *)&IAT_SetLastError)(0);
    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0) {
        status = 0;
        (*(iat_hp_fn *)&IAT_GetCommModemStatus)((((SerialPort * *)&g_ports))[port]->hcomm, &status);
        result = ((status & 0x80) != 0) ? 1 : 0;
    }
    SER_CS_LEAVE();
    return result;
}

/* ask the io thread to purge rx (RXABORT|RXCLEAR) */
/* 0x575b40 */
void serial_flush_rx(int port)
{
    if (serial_port_valid(port) != 0)
        serial_post_command(port, 2);
}

/* ask the io thread to purge tx (TXABORT|TXCLEAR) */
/* 0x575b60 */
void serial_flush_tx(int port)
{
    if (serial_port_valid(port) != 0)
        serial_post_command(port, 3);
}

/* post the close command, wait until the io thread cleared the slot, free the record; drop the lock with the last port */
/* 0x575b80 */
void serial_close(int port)
{
    SerialPort *p;
    int count;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) == 0) {
        SER_CS_LEAVE();
        count = g_port_count;
        if (count == 0) {
            cs_destroy(g_serial_cs);
            g_serial_cs = NULL;
        }
        return;
    }
    p = (((SerialPort * *)&g_ports))[port];
    serial_post_command(port, 4);
    SER_CS_LEAVE();
    while ((((SerialPort * *)&g_ports))[port] != NULL)
        thread_sleep(1);
    mem_free(p);
    count = g_port_count;
    if (count == 0) {
        cs_destroy(g_serial_cs);
        g_serial_cs = NULL;
    }
}

/* take a free slot (port -1) or the given one, start the io thread with the first port, allocate the record */
/* 0x575c60 */
int serial_register_port(int port, void *hcomm)
{
    unsigned int timeouts[5];
    SerialPort *p;

    (*(iat_setlasterr_fn *)&IAT_SetLastError)(0);
    if (port == -1) {
        port = 15;
        if ((((SerialPort * *)&g_ports))[15] != NULL) {
            do {
                port--;
            } while (port >= 0 && (((SerialPort * *)&g_ports))[port] != NULL);
        }
        if (port < 0)
            return -1;
    }
    g_port_count++;
    if (g_port_count == 1) {
        plat_register_exit_handler((void *)(uintptr_t)serial_close_all);
        if (g_serial_cs == NULL)
            g_serial_cs = cs_create();
        if (thread_create(serial_io_thread, 0, 2, -1, (&g_io_thread)) == 0) {
            cs_destroy(g_serial_cs);
            g_serial_cs = NULL;
            g_port_count--;
            return -1;
        }
    }
    p = mem_alloc((&g_tag_serialbuf), sizeof(SerialPort), g_heap_default_flags);
    p->rx_pending = 0;
    p->hcomm = hcomm;
    RX_EVENT(p) = (*(iat_createevent_fn *)&IAT_CreateEventA)(NULL, 1, 0, NULL);
    p->rx_head = 0;
    p->rx_count = 0;
    p->tx_pending = 0;
    TX_EVENT(p) = (*(iat_createevent_fn *)&IAT_CreateEventA)(NULL, 1, 0, NULL);
    p->tx_head = 0;
    p->tx_count = 0;
    memclear(timeouts, 0x14);
    timeouts[2] = 0x19;
    (*(iat_hp_fn *)&IAT_SetCommTimeouts)(hcomm, timeouts);
    (((SerialPort * *)&g_ports))[port] = p;
    serial_post_command(port, 1);
    return port;
}

/* open \\.\COM<port+1> overlapped and register it (no-op if the slot is already in use) */
/* 0x575dd0 */
void serial_open(int port)
{
    char name[16];
    void *h;

    (*(iat_setlasterr_fn *)&IAT_SetLastError)(0);
    if ((((SerialPort * *)&g_ports))[port] == NULL) {
        sprintf(name, "\\\\.\\COM%d", port + 1);
        h = (*(iat_createfile_fn *)&IAT_CreateFileA)(name, 0xc0000000, 0, NULL, 3, 0x40000080, NULL);
        if (h != (void *)-1)
            serial_register_port(port, h);
    }
}

/* write n bytes only when the tx ring has room for all of them, else 0 */
/* 0x575e40 */
int serial_write_atomic(int port, int n, unsigned char *buf)
{
    int result;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) == 0 || serial_get_tx_free(port) < n) {
        result = 0;
        SER_CS_LEAVE();
        return result;
    }
    result = serial_write(port, n, buf);
    SER_CS_LEAVE();
    return result;
}

/* spin until the tx ring has room for n bytes or the timer passes timeout, then write */
/* 0x575eb0 */
int serial_write_wait(int port, int n, unsigned char *buf, int timeout)
{
    int deadline;

    if (serial_port_valid(port) == 0)
        return 0;
    deadline = timeout + g_ms_count;
    while (serial_get_tx_free(port) < n && deadline > g_ms_count)
        ;
    if (serial_get_tx_free(port) < n)
        return 0;
    return serial_write(port, n, buf);
}

/* copy as many of n bytes as fit into the tx ring (wrapping), wake the io thread; returns bytes queued */
/* 0x575f00 */
int serial_write(int port, int n, unsigned char *buf)
{
    SerialPort *p;
    int first = 0;
    int second = 0;
    int tail;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0) {
        p = (((SerialPort * *)&g_ports))[port];
        if (p->tx_count + n > 0x200)
            n = 0x200 - p->tx_count;
        p = (((SerialPort * *)&g_ports))[port];
        tail = (p->tx_head + p->tx_count) & 0x1ff;
        first = n;
        if (tail + n > 0x200) {
            first = 0x200 - tail;
            n -= first;
            second = n;
        }
        if (first != 0)
            bcopy(buf, (((SerialPort * *)&g_ports))[port]->tx_buf + tail, first);
        if (second != 0)
            bcopy(buf + first, (((SerialPort * *)&g_ports))[port]->tx_buf, second);
        (((SerialPort * *)&g_ports))[port]->tx_count += second + first;
        serial_post_command(port, 1);
    }
    SER_CS_LEAVE();
    return second + first;
}

/* GetCommState/SetCommState: binary mode, no flow control, baud (code table if <= 16), parity, stop bits, data bits */
/* 0x576020 */
void serial_set_line(int port, int baud, unsigned int parity, unsigned int stopbits, char databits_code)
{
    unsigned char dcb[0x1c];
    void *h;

    (*(iat_setlasterr_fn *)&IAT_SetLastError)(0);
    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0) {
        h = (((SerialPort * *)&g_ports))[port]->hcomm;
        if ((*(iat_hp_fn *)&IAT_GetCommState)(h, dcb) != 0) {
            dcb[8] |= 1;
            *(unsigned short *)&dcb[8] &= 0xb0fd;
            if (baud <= 16)
                baud = (&g_baud_tbl)[baud];
            *(int *)&dcb[4] = baud;
            dcb[0x12] = (unsigned char)(databits_code + 5);
            if (stopbits == 1)
                dcb[0x14] = 2;
            else
                dcb[0x14] = 0;
            if (parity == 1)
                dcb[0x13] = 1;
            else if (parity == 3)
                dcb[0x13] = 2;
            else
                dcb[0x13] = 0;
            (*(iat_hp_fn *)&IAT_SetCommState)((((SerialPort * *)&g_ports))[port]->hcomm, dcb);
        }
    }
    SER_CS_LEAVE();
}

/* bytes waiting in the tx ring */
/* 0x576110 */
int serial_get_tx_count(int port)
{
    int result = 0;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0)
        result = (((SerialPort * *)&g_ports))[port]->tx_count;
    SER_CS_LEAVE();
    return result;
}

/* bytes waiting in the rx ring */
/* 0x576180 */
int serial_get_rx_count(int port)
{
    int result = 0;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0)
        result = (((SerialPort * *)&g_ports))[port]->rx_count;
    SER_CS_LEAVE();
    return result;
}

/* free bytes in the tx ring */
/* 0x5761e0 */
int serial_get_tx_free(int port)
{
    int result = 0;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0)
        result = 0x200 - (((SerialPort * *)&g_ports))[port]->tx_count;
    SER_CS_LEAVE();
    return result;
}

/* copy up to n bytes from the rx ring without consuming them; returns the count */
/* 0x576250 */
int serial_peek(int port, int n, unsigned char *buf)
{
    SerialPort *p;
    int first = 0;
    int second = 0;
    int avail;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0) {
        p = (((SerialPort * *)&g_ports))[port];
        avail = p->rx_count;
        if (n > avail)
            n = avail;
        p = (((SerialPort * *)&g_ports))[port];
        first = n;
        if (p->rx_head + n > 0x200) {
            second = n - (0x200 - p->rx_head);
            first = n - second;
        }
        if (first != 0)
            bcopy((((SerialPort * *)&g_ports))[port]->rx_buf + (((SerialPort * *)&g_ports))[port]->rx_head, buf, first);
        if (second != 0)
            bcopy((((SerialPort * *)&g_ports))[port]->rx_buf, buf + first, second);
    }
    SER_CS_LEAVE();
    return second + first;
}

/* peek then consume: count -= n, head += n, wake the io thread */
/* 0x576330 */
int serial_read(int port, int n, unsigned char *buf)
{
    int got;

    ENSURE_CS();
    SER_CS_ENTER();
    got = serial_peek(port, n, buf);
    if (got == 0) {
        SER_CS_LEAVE();
        return got;
    }
    (((SerialPort * *)&g_ports))[port]->rx_count -= got;
    (((SerialPort * *)&g_ports))[port]->rx_head = (got + (((SerialPort * *)&g_ports))[port]->rx_head) & 0x1ff;
    serial_post_command(port, 1);
    SER_CS_LEAVE();
    return got;
}

/* sleep until n bytes are waiting, then read them (the lock stays held while waiting) */
/* 0x5763c0 */
int serial_read_blocking(int port, int n, unsigned char *buf)
{
    int result = 0;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) != 0) {
        while (n > (((SerialPort * *)&g_ports))[port]->rx_count)
            thread_sleep(0);
        result = serial_read(port, n, buf);
    }
    SER_CS_LEAVE();
    return result;
}

/* read n bytes only when they are all waiting, else 0 */
/* 0x576440 */
int serial_read_exact(int port, int n, unsigned char *buf)
{
    int result;

    ENSURE_CS();
    SER_CS_ENTER();
    if (serial_port_valid(port) == 0 || n > (((SerialPort * *)&g_ports))[port]->rx_count) {
        result = 0;
        SER_CS_LEAVE();
        return result;
    }
    result = serial_read(port, n, buf);
    SER_CS_LEAVE();
    return result;
}

/* wait (sleeping) until n bytes are waiting or the timer passes timeout, then read what is there */
/* 0x5764b0 */
int serial_read_timeout(int port, int n, unsigned char *buf, int timeout)
{
    int deadline;

    if (serial_port_valid(port) == 0)
        return 0;
    deadline = g_ms_count + timeout;
    while (n > (((SerialPort * *)&g_ports))[port]->rx_count && deadline > g_ms_count)
        thread_sleep(0);
    return serial_read(port, n, buf);
}
