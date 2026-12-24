/* sdl_win32.c: the part of the SDL build's platform layer that calls Win32 directly, the closed list of spec R03
   (D6): what has no SDL3 equivalent and is kept behind #ifdef _WIN32. Interface in src/include/platform/sdl_plat.h.
   The flags of the platform (no SDL headers here).

   - Named mutex of the single instance (R03 T09; seg129, seg319): sdlw_mutex_create/exists/close.
   - Exceptions (R03 T12, D4): seg042's crash guard and debugger probe (a __try/__except in Clang, the top-level
     filter in GCC: seh_guarded), seg129's SetErrorMode, and static_main's fault log (vectored handler,
     nfs4_fault.log).
   Until spec R09c also the import probe and the traps in the game's import slots, of the i686 build only (the tag
   i686-final). */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <setjmp.h>
#include "sdl_plat.h"
#include "cc.h"

/* the instruction and stack pointers of a CONTEXT (spec R09b T02), as integers of the pointer size */
#define CTX_IP(c) ((uintptr_t)(c)->Rip)
#define CTX_SP(c) ((uintptr_t)(c)->Rsp)

/* ---- the single instance (R03 T09): a named mutex, which SDL does not have ----
   seg129 makes "NFS4_RUNNING_MUTEX" and tests whether it exists; seg319 makes one named after the exe, owned, and
   learns whether it already existed. The handle lives until the process ends (seg001 closes it on a fatal error). */
#ifdef NFS4_HEADLESS
/* headless runs at the same time (tools/headless_run.py --sandbox, spec A13): the name with NFS4H_INSTANCE after it */
static const char *instance_name(const char *name, char *buf, size_t size)
{
    const char *v = getenv("NFS4H_INSTANCE");

    if (v == NULL || *v == 0)
        return name;
    snprintf(buf, size, "%s_%s", name, v);
    return buf;
}
#define INSTANCE_NAME(name) instance_name(name, (char[128]){0}, 128)
#else
#define INSTANCE_NAME(name) (name)
#endif

void *sdlw_mutex_create(const char *name, int owned, int *existed)
{
    void *h = CreateMutexA(NULL, owned, INSTANCE_NAME(name));

    if (existed != NULL)
        *existed = h != NULL && GetLastError() == ERROR_ALREADY_EXISTS;
    return h;
}

int sdlw_mutex_exists(const char *name)
{
    HANDLE h = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, INSTANCE_NAME(name));

    if (h == NULL)
        return 0;
    CloseHandle(h);
    return 1;
}

/* the terminal the game was started from (spec A13): the exe is of the windowed subsystem, so its stdout and stderr go
   there only when they were redirected; otherwise they are opened on the console of the parent, if it has one */
void sdlw_console(void)
{
    static int done;
    int out, err;

    if (done)
        return;
    done = 1;
    out = GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_UNKNOWN;
    err = GetFileType(GetStdHandle(STD_ERROR_HANDLE)) == FILE_TYPE_UNKNOWN;
    if ((out || err) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        if (out)
            freopen("CONOUT$", "w", stdout);
        if (err)
            freopen("CONOUT$", "w", stderr);
    }
}

void sdlw_mutex_close(void *h)
{
    if (h != NULL)
        CloseHandle(h);
}

/* ---- exceptions (R03 T12, D4): the structured exception handling of seg042 and the fault log of static_main ----
   The game's own code builds the report (exc_build_message_filter) and handles the crash (fatal_error), through
   the callbacks. Until spec R08a T06 this was the try/except blocks of Watcom C, as seg042 had them. The contract of
   seh_guarded: the filter sees only the exceptions that no frame inside took; > 0 runs the block, < 0 continues the
   execution, 0 goes on searching. A vectored handler would not do: it sees every exception first, also those that
   the code inside takes or declines itself (IsBadReadPtr, drivers, the own handler of RaiseException).
   On x86-64 (spec R09b T02, D24) the SEH is by tables: in Clang the guard is a __try/__except (-fms-extensions,
   CMakeLists.txt). GCC has no __try/__except (spec R09c D44): there the guard is the process's top-level filter
   (SetUnhandledExceptionFilter), which the system calls only when no frame took the exception, with a stack of guards
   per thread; on "execute the handler" it jumps back to the guard by the compiler's own __builtin_longjmp (stack and
   registers only). The difference from the Clang guard: a frame outside the guard sees the exception first (the C
   runtime's thread start declines it), and a debugger takes it before the filter. Until spec R09c the i686 build
   put a frame of its own at the head of the SEH chain in FS:[0] (the tag i686-final). */
#ifndef __clang__
/* GCC (spec R09c D44): the guards of this thread, the innermost first */
typedef void *seh_jmp_buf[5];
#define SEH_SETJMP(b)   __builtin_setjmp(b)
#define SEH_LONGJMP(b)  __builtin_longjmp(b, 1)

typedef struct SehGuard {
    struct SehGuard *prev;
    int (*filter)(EXCEPTION_POINTERS *);
    int busy;                                   /* its filter runs: UnhandledExceptionFilter inside it */
    seh_jmp_buf back;
} SehGuard;

/* the innermost guard of each thread in a Win32 TLS slot: TlsGetValue does not allocate (mingw's __thread is emulated,
   allocated at the first touch, which could happen inside the filter of a crash; spec R09c review 1) */
static DWORD g_seh_tls = TLS_OUT_OF_INDEXES;
static LPTOP_LEVEL_EXCEPTION_FILTER g_seh_prev_top;
static volatile LONG g_seh_installed;           /* 0 none, 1 being put in place, 2 in place */

/* the top-level filter: the system calls it (through UnhandledExceptionFilter, from the outermost frame of the
   thread) only for an exception that no frame took. Inside a guard, its filter decides; otherwise, or from the
   UnhandledExceptionFilter that a filter calls, the filter that was there before (the C runtime's) */
static LONG WINAPI seh_top_filter(EXCEPTION_POINTERS *ep)
{
    SehGuard *top = (SehGuard *)TlsGetValue(g_seh_tls), *g;

    for (g = top; g != NULL; g = g->prev)
        if (g->busy)
            top = NULL;                         /* from a filter's own UnhandledExceptionFilter */
    for (g = top; g != NULL; g = g->prev) {
        int r;

        g->busy = 1;
        r = g->filter(ep);
        g->busy = 0;
        if (r < 0)
            return EXCEPTION_CONTINUE_EXECUTION;
        if (r > 0) {
            TlsSetValue(g_seh_tls, g->prev);
            SEH_LONGJMP(g->back);
        }
    }
    return g_seh_prev_top != NULL ? g_seh_prev_top(ep) : EXCEPTION_CONTINUE_SEARCH;
}
#else
static int seh_filter_x64(int (*filter)(EXCEPTION_POINTERS *), EXCEPTION_POINTERS *ep)
{
    int r = filter(ep);

    return r < 0 ? EXCEPTION_CONTINUE_EXECUTION : r > 0 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}
#endif

/* body(arg) under the frame of filter; 1 when an exception went to the block (the filter said > 0) */
static int seh_guarded(int (*filter)(EXCEPTION_POINTERS *), void (*body)(void *), void *arg)
{
#ifndef __clang__
    /* GCC (spec R09c D44): the top-level filter above, put in place once (a second thread waits for the first) */
    SehGuard g;

    if (InterlockedCompareExchange(&g_seh_installed, 1, 0) == 0) {
        g_seh_tls = TlsAlloc();
        g_seh_prev_top = SetUnhandledExceptionFilter(seh_top_filter);
        InterlockedExchange(&g_seh_installed, 2);
    }
    while (g_seh_installed != 2)
        Sleep(0);
    g.filter = filter;
    g.busy = 0;
    g.prev = (SehGuard *)TlsGetValue(g_seh_tls);
    TlsSetValue(g_seh_tls, &g);
    if (SEH_SETJMP(g.back) == 0) {
        body(arg);
        TlsSetValue(g_seh_tls, g.prev);
        return 0;
    }
    TlsSetValue(g_seh_tls, g.prev);
    return 1;
#else
    /* Clang (spec R09b T02, D24): the SEH of the system by tables, through __try/__except */
    __try {
        body(arg);
    } __except (seh_filter_x64(filter, GetExceptionInformation())) {
        return 1;
    }
    return 0;
#endif
}

/* runs fn under the crash guard of seg042's exc_call_guarded: on an exception, report(exception pointers, result of
   UnhandledExceptionFilter, "is a breakpoint") is the filter, and crash() the handler. With NFS4SDL_TESTCRASH=1 in
   the environment, a write to address 0 inside the guard tests the path. */
static int (*g_guard_report)(void *, int, int);
static void (*g_guard_fn)(void);

static int guard_filter(EXCEPTION_POINTERS *ep)
{
    int is_break = ep->ExceptionRecord->ExceptionCode == EXCEPTION_BREAKPOINT;
    int uef = UnhandledExceptionFilter(ep);

    return g_guard_report(ep, uef, is_break);
}

static void guard_body(void *test)
{
    if (test != NULL && ((const char *)test)[0] == '1') {
        sdlp_log("NFS4SDL_TESTCRASH: a write to address 0 inside the crash guard");
        *(volatile int *)0 = 0;
    }
    g_guard_fn();
}

void sdlw_call_guarded(void (*fn)(void), int (*report)(void *, int, int), void (*crash)(void))
{
    g_guard_report = report;
    g_guard_fn = fn;
    if (seh_guarded(guard_filter, guard_body, (void *)getenv("NFS4SDL_TESTCRASH")))
        crash();
}

/* seg042's exc_set_error_mode_guarded: SetErrorMode(SEM_NOGPFAULTERRORBOX), then a deliberate read of address 0x190,
   whose filter asks UnhandledExceptionFilter whether a debugger is attached; returns 1 when it is (g_dbg_break) */
static int g_debugger;

static int probe_filter(EXCEPTION_POINTERS *ep)
{
    g_debugger = UnhandledExceptionFilter(ep) == EXCEPTION_CONTINUE_SEARCH;
    return EXCEPTION_EXECUTE_HANDLER;
}

static void probe_body(void *unused)
{
    volatile char probe;

    (void)unused;
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
    probe = *(volatile char *)0x190;
    probe++;
}

int sdlw_error_mode_probe(void)
{
#ifndef __clang__
    /* GCC (spec R09c review 1): with a debugger attached UnhandledExceptionFilter does not call the top-level filter of
       the guard, and the deliberate read would go back to the debugger unhandled: ask for it before */
    if (IsDebuggerPresent()) {
        SetErrorMode(SEM_NOGPFAULTERRORBOX);
        return 1;
    }
#endif
    g_debugger = 0;
    seh_guarded(probe_filter, probe_body, NULL);
    return g_debugger;
}

/* SetErrorMode(SEM_NOGPFAULTERRORBOX) of seg129 */
void sdlw_no_error_box(void)
{
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
}

/* the fault log of static_main (a vectored handler: access violations, illegal and privileged instructions and
   breakpoints, the first 64, to nfs4_fault.log, then the search goes on), for the SDL build */
#define FAULT_MAX 64
static HANDLE g_fault_file = INVALID_HANDLE_VALUE;
static LONG g_fault_count;

static char *hex8(char *p, unsigned long v)
{
    int i;

    for (i = 28; i >= 0; i -= 4)
        *p++ = "0123456789abcdef"[(v >> i) & 15];
    return p;
}

/* an address or a stack word: 16 digits (spec R09b T02) */
static char *hexp(char *p, uintptr_t v)
{
    int i;

    for (i = 60; i >= 0; i -= 4)
        *p++ = "0123456789abcdef"[(v >> i) & 15];
    return p;
}

static LONG __stdcall fault_log(EXCEPTION_POINTERS *ep)
{
    char line[sizeof(uintptr_t) == 8 ? 256 : 160], *p = line;
    DWORD code = ep->ExceptionRecord->ExceptionCode, n;
    uintptr_t *sp = (uintptr_t *)CTX_SP(ep->ContextRecord);
    int i;

    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION
        && code != EXCEPTION_BREAKPOINT && code != EXCEPTION_PRIV_INSTRUCTION)
        return EXCEPTION_CONTINUE_SEARCH;
    if (InterlockedIncrement(&g_fault_count) > FAULT_MAX)
        return EXCEPTION_CONTINUE_SEARCH;
    if (g_fault_file == INVALID_HANDLE_VALUE)
        g_fault_file = CreateFileA("nfs4_fault.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_fault_file == INVALID_HANDLE_VALUE)
        return EXCEPTION_CONTINUE_SEARCH;
    p = hex8(p, code); *p++ = ' '; *p++ = 'e'; *p++ = 'i'; *p++ = 'p'; *p++ = '=';
    p = hexp(p, CTX_IP(ep->ContextRecord));
    if (code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2) {
        *p++ = ' '; *p++ = ep->ExceptionRecord->ExceptionInformation[0] == 8 ? 'x'
                           : ep->ExceptionRecord->ExceptionInformation[0] ? 'w' : 'r';
        *p++ = '=';
        p = hexp(p, ep->ExceptionRecord->ExceptionInformation[1]);
    }
    *p++ = ' '; *p++ = 's'; *p++ = 't'; *p++ = 'k'; *p++ = ':';
    for (i = 0; i < 8 && !IsBadReadPtr(sp + i, sizeof(*sp)); i++) {
        *p++ = ' ';
        p = hexp(p, sp[i]);
    }
    *p++ = '\r'; *p++ = '\n';
    WriteFile(g_fault_file, line, (DWORD)(p - line), &n, NULL);
    FlushFileBuffers(g_fault_file);
    return EXCEPTION_CONTINUE_SEARCH;
}

void sdlw_fault_log_install(void)
{
    /* not in Open Watcom's kernel32 import library: by name, as nfs4re.dll did until spec R07 */
    typedef PVOID (__stdcall *ADDVEH)(ULONG, LONG (__stdcall *)(EXCEPTION_POINTERS *));
    ADDVEH addveh = (ADDVEH)GetProcAddress(GetModuleHandleA("kernel32.dll"), "AddVectoredExceptionHandler");

    if (addveh)
        addveh(1, fault_log);
}

/* ---- the Watcom extensions of the game's C library (spec R08a T03, plat_sys.h, src/runtime/nfs4_libc.c) ---- */
#include <io.h>
#include <process.h>

/* as Open Watcom's _dos_getdiskfree on NT: GetDiskFreeSpaceA of "X:\" (the current drive for 0) */
unsigned int sdlw_disk_free(unsigned int drive, unsigned int v[4])
{
    char root[4];
    DWORD spc, bps, nfree, total;

    root[0] = (char)('A' + drive - 1);
    root[1] = ':';
    root[2] = '\\';
    root[3] = 0;
    if (!GetDiskFreeSpaceA(drive != 0 ? root : NULL, &spc, &bps, &nfree, &total))
        return GetLastError() != 0 ? (unsigned int)GetLastError() : 1;
    v[0] = total;
    v[1] = nfree;
    v[2] = spc;
    v[3] = bps;
    return 0;
}

/* from the calling point down to the bottom of the thread's stack reservation */
unsigned int sdlw_stack_avail(void)
{
    MEMORY_BASIC_INFORMATION mbi;
    volatile char here = 0;

    if (VirtualQuery((const void *)&here, &mbi, sizeof(mbi)) == 0)
        return 0;
    return (unsigned int)((const char *)&here - (const char *)mbi.AllocationBase);
}

int sdlw_setenv(const char *name, const char *value, int overwrite)
{
    if (!overwrite && getenv(name) != NULL)
        return 0;
    return _putenv_s(name, value != NULL ? value : "") == 0 ? 0 : -1;
}

int sdlw_file_resize(int fd, int size)
{
    return _chsize(fd, size);
}

int sdlw_spawnvp(int mode, const char *path, const char *const *argv)
{
    return (int)_spawnvp(mode, path, argv);
}

#endif
