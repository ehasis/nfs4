/* hl_posix.h: the part of Win32 that the headless runtime (src/headless/headless.c) uses, on POSIX (spec R10a T06, D19).
   Only headless.c includes it, outside Windows, in place of <windows.h>: the types and constants of its fakes of the
   Win32 calls (the record and watch modes, the slots of headless.h), and the system calls it makes itself, with the
   same results:
   - GetTickCount: CLOCK_MONOTONIC in milliseconds; Sleep: nanosleep (Sleep(0) and SwitchToThread: sched_yield);
   - the environment (getenv/setenv), the Interlocked* (the __sync builtins), the thread id (gettid);
   - _beginthread: a detached pthread; CreateEventA/SetEvent/WaitForSingleObject: an event of a mutex and a condition
     (auto or manual reset); CRITICAL_SECTION: a recursive pthread mutex;
   - CreateFileA (write, create always)/WriteFile/CloseHandle of the logs: a file descriptor;
   - IsBadReadPtr: the kernel reads it (process_vm_readv: EFAULT, no signal);
   - the thread priority and the DLLs: nothing (no DLL outside Windows; the priority stays the scheduler's);
   - the registers of another thread (the dumps of the watchdog and of the clock's fallback): hl_thread_regs, by a
     signal to that thread whose handler copies its rip, rsp and the top of its stack. */
#ifndef HL_POSIX_H
#define HL_POSIX_H
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>
#include "plat_win32.h"
#include "plat_sigctx.h"

/* ---- types and constants ---- */
typedef long long HRESULT;
typedef const char *LPCSTR;
typedef char *LPSTR;
typedef int INT;
typedef short SHORT;
typedef unsigned int ULONG;
typedef void *PVOID;
typedef void *HINSTANCE;
typedef void *HHOOK;
typedef void *HMENU;
typedef void *LPSECURITY_ATTRIBUTES;
typedef intptr_t (*HOOKPROC)(int, uintptr_t, intptr_t);
typedef size_t SIZE_T;
typedef uintptr_t DWORD_PTR;
typedef struct { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID;
typedef struct { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;
typedef struct { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;

#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define INFINITE 0xffffffffu
#define E_FAIL ((HRESULT)(int)0x80004005)
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80
#define THREAD_PRIORITY_NORMAL 0
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define WM_CLOSE 0x0010
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_LBUTTONDOWN 0x0201
#define WM_RBUTTONDOWN 0x0204
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0d
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_ESCAPE 0x1b
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2d
#define VK_DELETE 0x2e
#define VK_F1 0x70
#define VK_F12 0x7b
#define SW_HIDE 0
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define SWP_SHOWWINDOW 0x0040
#define WS_VISIBLE 0x10000000u
#define WS_EX_TOPMOST 0x00000008u
#define SPI_SETSCREENSAVEACTIVE 0x0011
#define SPI_SETLOWPOWERACTIVE 0x0055
#define SPI_SETPOWEROFFACTIVE 0x0056
#define MB_YESNOCANCEL 0x3
#define MB_YESNO 0x4
#define IDOK 1
#define IDYES 6

#define stricmp strcasecmp
#define strnicmp strncasecmp

/* ---- time ---- */
static inline DWORD GetTickCount(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (DWORD)((unsigned long long)ts.tv_sec * 1000u + (unsigned long long)ts.tv_nsec / 1000000u);
}

static inline void Sleep(DWORD ms)
{
    struct timespec ts;

    if (ms == 0) {
        sched_yield();
        return;
    }
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
        ;
}

static inline BOOL SwitchToThread(void)
{
    sched_yield();
    return TRUE;
}

/* FILETIME (100 ns since 1601) to the date and time, in UTC */
static inline BOOL FileTimeToSystemTime(const FILETIME *ft, SYSTEMTIME *st)
{
    unsigned long long v = ((unsigned long long)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
    time_t t = (time_t)(v / 10000000ULL - 11644473600ULL);
    struct tm tm;

    if (gmtime_r(&t, &tm) == NULL)
        return FALSE;
    st->wYear = (WORD)(tm.tm_year + 1900);
    st->wMonth = (WORD)(tm.tm_mon + 1);
    st->wDayOfWeek = (WORD)tm.tm_wday;
    st->wDay = (WORD)tm.tm_mday;
    st->wHour = (WORD)tm.tm_hour;
    st->wMinute = (WORD)tm.tm_min;
    st->wSecond = (WORD)tm.tm_sec;
    st->wMilliseconds = (WORD)(v / 10000ULL % 1000ULL);
    return TRUE;
}

/* ---- the environment ---- */
static inline DWORD GetEnvironmentVariableA(const char *name, char *buf, DWORD size)
{
    const char *v = getenv(name);
    size_t n;

    if (v == NULL)
        return 0;
    n = strlen(v);
    if (n + 1 > size)
        return (DWORD)(n + 1);
    memcpy(buf, v, n + 1);
    return (DWORD)n;
}

static inline BOOL SetEnvironmentVariableA(const char *name, const char *value)
{
    return (value != NULL ? setenv(name, value, 1) : unsetenv(name)) == 0;
}

/* ---- atomics, threads ---- */
static inline LONG InterlockedIncrement(volatile LONG *p) { return __sync_add_and_fetch(p, 1); }
static inline LONG InterlockedDecrement(volatile LONG *p) { return __sync_sub_and_fetch(p, 1); }

static inline DWORD GetCurrentThreadId(void) { return (DWORD)syscall(SYS_gettid); }
static inline DWORD GetCurrentProcessId(void) { return (DWORD)getpid(); }
static inline HANDLE GetCurrentThread(void) { return (HANDLE)(intptr_t)-2; }
static inline HANDLE GetCurrentProcess(void) { return (HANDLE)(intptr_t)-1; }
static inline BOOL SetThreadPriority(HANDLE th, int prio) { (void)th; (void)prio; return TRUE; }
static inline int GetThreadPriority(HANDLE th) { (void)th; return 0; }

static inline BOOL GetProcessAffinityMask(HANDLE p, DWORD_PTR *pmask, DWORD_PTR *smask)
{
    cpu_set_t s;
    DWORD_PTR m = 0;
    int i;

    (void)p;
    if (sched_getaffinity(0, sizeof(s), &s) != 0)
        return FALSE;
    for (i = 0; i < (int)(8 * sizeof(m)); i++)
        if (CPU_ISSET(i, &s))
            m |= (DWORD_PTR)1 << i;
    *pmask = m;
    *smask = m;
    return TRUE;
}

typedef struct { void (*fn)(void *); void *arg; } HlThreadStart;

static void *hl_thread_entry(void *p)
{
    HlThreadStart s = *(HlThreadStart *)p;

    free(p);
    s.fn(s.arg);
    return NULL;
}

static inline uintptr_t _beginthread(void (*fn)(void *), unsigned stack, void *arg)
{
    pthread_t t;
    pthread_attr_t a;
    HlThreadStart *s = malloc(sizeof(*s));

    (void)stack;
    if (s == NULL)
        return (uintptr_t)-1;
    s->fn = fn;
    s->arg = arg;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &a, hl_thread_entry, s) != 0) {
        pthread_attr_destroy(&a);
        free(s);
        return (uintptr_t)-1;
    }
    pthread_attr_destroy(&a);
    return (uintptr_t)t;
}

/* ---- events ---- */
typedef struct HlEvent {
    unsigned int magic;
    pthread_mutex_t m;
    pthread_cond_t c;
    int manual, set;
} HlEvent;
#define HL_EVENT_MAGIC 0x54564548u              /* "HEVT" */

static inline HANDLE CreateEventA(void *sa, BOOL manual, BOOL initial, const char *name)
{
    HlEvent *e = calloc(1, sizeof(*e));

    (void)sa; (void)name;
    if (e == NULL)
        return NULL;
    e->magic = HL_EVENT_MAGIC;
    pthread_mutex_init(&e->m, NULL);
    pthread_cond_init(&e->c, NULL);
    e->manual = manual;
    e->set = initial;
    return e;
}

static inline BOOL SetEvent(HANDLE h)
{
    HlEvent *e = (HlEvent *)h;

    pthread_mutex_lock(&e->m);
    e->set = 1;
    pthread_cond_broadcast(&e->c);
    pthread_mutex_unlock(&e->m);
    return TRUE;
}

static inline DWORD WaitForSingleObject(HANDLE h, DWORD ms)
{
    HlEvent *e = (HlEvent *)h;
    struct timespec until;
    DWORD r = 0;                                /* WAIT_OBJECT_0 */

    if (ms != INFINITE) {
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += ms / 1000;
        until.tv_nsec += (long)(ms % 1000) * 1000000L;
        if (until.tv_nsec >= 1000000000L) {
            until.tv_sec++;
            until.tv_nsec -= 1000000000L;
        }
    }
    pthread_mutex_lock(&e->m);
    while (!e->set) {
        if (ms == INFINITE) {
            pthread_cond_wait(&e->c, &e->m);
        } else if (pthread_cond_timedwait(&e->c, &e->m, &until) == ETIMEDOUT) {
            r = 0x102;                          /* WAIT_TIMEOUT */
            break;
        }
    }
    if (r == 0 && !e->manual)
        e->set = 0;
    pthread_mutex_unlock(&e->m);
    return r;
}

/* ---- critical sections: the two of headless.c, recursive mutexes of their own type (a pthread_mutex_t has 48 bytes
   on ARM64, spec R11a T02, and the block of plat_win32.h 40). Those of the game are sdl_thread.c's, not these ---- */
typedef pthread_mutex_t HlCriticalSection;
#define CRITICAL_SECTION HlCriticalSection

static inline void InitializeCriticalSection(CRITICAL_SECTION *cs)
{
    pthread_mutexattr_t a;

    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(cs, &a);
    pthread_mutexattr_destroy(&a);
}

static inline void EnterCriticalSection(CRITICAL_SECTION *cs) { pthread_mutex_lock(cs); }
static inline void LeaveCriticalSection(CRITICAL_SECTION *cs) { pthread_mutex_unlock(cs); }
static inline BOOL TryEnterCriticalSection(CRITICAL_SECTION *cs)
{
    return pthread_mutex_trylock(cs) == 0;
}

/* ---- files of the logs ---- */
static inline HANDLE CreateFileA(const char *name, DWORD access, DWORD share, void *sa, DWORD disp, DWORD flags,
                                 HANDLE tmpl)
{
    int fd;

    (void)access; (void)share; (void)sa; (void)disp; (void)flags; (void)tmpl;
    fd = open(name, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    return fd < 0 ? INVALID_HANDLE_VALUE : (HANDLE)(intptr_t)(fd + 1);
}

static inline BOOL WriteFile(HANDLE h, const void *buf, DWORD n, DWORD *put, void *ov)
{
    ssize_t r = write((int)(intptr_t)h - 1, buf, n);

    (void)ov;
    if (put != NULL)
        *put = r > 0 ? (DWORD)r : 0;
    return r == (ssize_t)n;
}

static inline BOOL CloseHandle(HANDLE h)
{
    return close((int)(intptr_t)h - 1) == 0;
}

/* ---- memory ---- */
static inline BOOL IsBadReadPtr(const void *p, size_t n)
{
    char buf[64];
    size_t done = 0;

    while (done < n) {
        size_t k = n - done < sizeof(buf) ? n - done : sizeof(buf);
        struct iovec local = {buf, k}, remote = {(char *)p + done, k};

        if (process_vm_readv(getpid(), &local, 1, &remote, 1, 0) != (ssize_t)k)
            return TRUE;
        done += k;
    }
    return FALSE;
}

/* the slots of the data block are writable: nothing to change */
#define PAGE_READWRITE 4
static inline BOOL VirtualProtect(void *p, size_t n, DWORD prot, DWORD *old)
{
    (void)p; (void)n; (void)prot;
    if (old != NULL)
        *old = PAGE_READWRITE;
    return TRUE;
}

static inline void *GetProcessHeap(void) { return sbrk(0); }

static inline BOOL TerminateProcess(HANDLE p, UINT code)
{
    (void)p;
    _exit((int)code);
}

/* ---- the DLLs and the windows of Win32: none here ---- */
static inline HMODULE GetModuleHandleA(const char *name) { (void)name; return NULL; }
static inline HMODULE LoadLibraryA(const char *name) { (void)name; return NULL; }
static inline FARPROC GetProcAddress(HMODULE m, const char *name) { (void)m; (void)name; return NULL; }
static inline BOOL FreeLibrary(HMODULE m) { (void)m; return TRUE; }

/* the scan code of a virtual key (MAPVK_VK_TO_VSC) for the keys of the scripts that have none of their own */
static inline UINT MapVirtualKeyA(UINT vk, UINT type)
{
    static const unsigned char row1[] = "QWERTYUIOP", row2[] = "ASDFGHJKL", row3[] = "ZXCVBNM";
    unsigned int i;

    (void)type;
    if (vk >= '1' && vk <= '9')
        return 0x02 + (vk - '1');
    if (vk == '0')
        return 0x0b;
    for (i = 0; row1[i] != 0; i++)
        if (vk == row1[i])
            return 0x10 + i;
    for (i = 0; row2[i] != 0; i++)
        if (vk == row2[i])
            return 0x1e + i;
    for (i = 0; row3[i] != 0; i++)
        if (vk == row3[i])
            return 0x2c + i;
    if (vk >= VK_F1 && vk <= VK_F1 + 9)
        return 0x3b + (vk - VK_F1);
    if (vk == VK_F1 + 10)
        return 0x57;
    if (vk == VK_F12)
        return 0x58;
    return 0;
}

/* PostMessageA to the game's window: the platform's queue of the window thread */
int sdlp_post_message(unsigned int msg, unsigned int wparam, int lparam);
static inline BOOL PostMessageA(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)w;
    return sdlp_post_message(msg, (unsigned int)wp, (int)lp);
}

/* ---- the registers of another thread (spec R10a T06): a signal to it, whose handler copies them ---- */
#define HL_REGS_SIG (SIGRTMIN + 3)
static struct {
    volatile int done;
    uint64_t ip, sp;
    uint64_t stk[24];
    int nstk;
} hl_regs;
static pthread_mutex_t hl_regs_lock = PTHREAD_MUTEX_INITIALIZER;

static void hl_regs_handler(int sig, siginfo_t *si, void *uctx)
{
    struct iovec local, remote;
    ssize_t got;

    (void)sig; (void)si;
    hl_regs.ip = SIGCTX_PC((ucontext_t *)uctx);
    hl_regs.sp = SIGCTX_SP((ucontext_t *)uctx);
    local.iov_base = hl_regs.stk;
    local.iov_len = sizeof(hl_regs.stk);
    remote.iov_base = (void *)(uintptr_t)hl_regs.sp;
    remote.iov_len = sizeof(hl_regs.stk);
    got = process_vm_readv(getpid(), &local, 1, &remote, 1, 0);
    hl_regs.nstk = got > 0 ? (int)(got / 8) : 0;
    __sync_synchronize();
    hl_regs.done = 1;
}

/* rip, rsp and up to max words of the top of the stack of thread tid; the number of words, -1 when it did not
   answer within a second */
static int hl_thread_regs(DWORD tid, uint64_t *ip, uint64_t *sp, uint64_t *stk, int max)
{
    static int installed;
    int i, n = -1;

    pthread_mutex_lock(&hl_regs_lock);
    if (!installed) {
        struct sigaction sa;

        memset(&sa, 0, sizeof(sa));
        sa.sa_sigaction = hl_regs_handler;
        sa.sa_flags = SA_SIGINFO | SA_RESTART;
        sigemptyset(&sa.sa_mask);
        sigaction(HL_REGS_SIG, &sa, NULL);
        installed = 1;
    }
    hl_regs.done = 0;
    if (syscall(SYS_tgkill, getpid(), (pid_t)tid, HL_REGS_SIG) == 0) {
        for (i = 0; i < 1000 && !hl_regs.done; i++)
            Sleep(1);
        if (hl_regs.done) {
            *ip = hl_regs.ip;
            *sp = hl_regs.sp;
            for (n = 0; n < hl_regs.nstk && n < max; n++)
                stk[n] = hl_regs.stk[n];
        }
    }
    pthread_mutex_unlock(&hl_regs_lock);
    return n;
}

#endif
