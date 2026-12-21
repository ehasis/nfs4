/* Test of the platform's exception guard (spec R08a T06): src/platform/sdl_win32.c built by Open Watcom and by Clang
   i686, with this file (tools/test_sdl_exc.sh). The guard and the debugger probe of seg042 (sdlw_call_guarded,
   sdlw_error_mode_probe) are a frame of their own in the SEH chain with setjmp/longjmp: this checks that

   - an access violation inside the guard reaches the report (the filter) once, with the code and the address, and
     then the crash block, and the guard returns with the SEH chain as before;
   - an exception that the code inside handles itself (IsBadReadPtr) does not reach the report;
   - a breakpoint is reported as one (is_break);
   - a report that returns -1 continues the execution (a continuable RaiseException returns);
   - a guard inside a guard: the inner one takes the exception;
   - NFS4SDL_TESTCRASH=1 writes to address 0 inside the guard, before fn (the path of the game's guard_crash);
   - the probe says "no debugger" (run it without one);
   - the callee-saved registers and the locals of the caller are intact after the jump back.
   One line per check; the last line says how many failed.
   Outside Windows (spec R10a T03) the guard is src/platform/sdl_posix.c, by signals, with the same checks and output:
   the code that "handles its own exception" reads through the kernel (process_vm_readv: EFAULT, no signal), the
   breakpoint is an int3, on ARM64 a brk (SIGTRAP), and the continuable exception is sdlw_raise_exception. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#define _GNU_SOURCE
#include <unistd.h>
#include "plat_win32.h"
#include "plat_sigctx.h"
#define EXCEPTION_ACCESS_VIOLATION  0xC0000005u
#define EXCEPTION_BREAKPOINT        0x80000003u
#define EXCEPTION_EXECUTE_HANDLER   1

/* IsBadReadPtr: the kernel reads it, a bad address is EFAULT */
static int IsBadReadPtr(const void *p, size_t n)
{
    char buf[16];
    struct iovec local = {buf, n < sizeof(buf) ? n : sizeof(buf)}, remote = {(void *)p, local.iov_len};

    return process_vm_readv(getpid(), &local, 1, &remote, 1, 0) != (ssize_t)local.iov_len;
}
#ifdef __aarch64__
#define DebugBreak()                __asm__ volatile ("brk #0")
#else
#define DebugBreak()                __asm__ volatile ("int3")
#endif
#define RaiseException(c, f, n, a)  sdlw_raise_exception(c)
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdl_plat.h"
#include "cc.h"

/* what sdl_win32.c needs from the rest of the build */
char nfs4_data_org[64];

void sdlp_log(const char *fmt, ...)
{
    (void)fmt;
}

#define NOINLINE        __attribute__((noinline))

static int g_fail, g_checks;

static void check(int ok, const char *what)
{
    g_checks++;
    if (!ok)
        g_fail++;
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

/* the report: records what it got and returns g_answer */
static int g_reports, g_last_break, g_last_uef, g_answer = 1;
static unsigned int g_last_code, g_last_addr, g_last_access;
static int g_crashes;

static int report(void *p, int uef, int is_break)
{
    EXCEPTION_POINTERS *ep = (EXCEPTION_POINTERS *)p;

    g_reports++;
    g_last_code = ep->ExceptionRecord->ExceptionCode;
    g_last_addr = ep->ExceptionRecord->NumberParameters >= 2
                  ? (unsigned long)ep->ExceptionRecord->ExceptionInformation[1] : 0;
    g_last_access = (unsigned int)ep->ExceptionRecord->ExceptionInformation[0];
    g_last_uef = uef;
    g_last_break = is_break;
    return g_answer;
}

static void crash(void)
{
    g_crashes++;
}

static void reset(void)
{
    g_reports = g_crashes = 0;
    g_last_code = g_last_addr = 0;
    g_last_break = g_last_uef = -1;
    g_answer = 1;
}

static volatile int g_after;

static void fn_av(void)
{
    *(volatile int *)0x10 = 1;
    g_after = 1;                            /* not reached */
}

static void fn_read(void)
{
    g_after = *(volatile int *)0x10;
}

static void fn_badptr(void)
{
    g_after = IsBadReadPtr(NULL, 4) ? 2 : 3;
}

static void fn_break(void)
{
    DebugBreak();
    g_after = 1;
}

static void fn_raise(void)
{
    RaiseException(0xe0001234UL, 0, 0, NULL);
    g_after = 4;                            /* after the report said "continue" */
}

static void fn_inner(void)
{
    sdlw_call_guarded(fn_av, report, crash);
    g_after = 5;
}

static void fn_plain(void)
{
    g_after = 6;
}

/* the guard from a function that keeps values in callee-saved registers across it */
static NOINLINE int keep_regs(int a, int b)
{
    int i, s = 0;

    for (i = 0; i < a; i++) {
        s += i * b;
        sdlw_call_guarded(fn_av, report, crash);
        s ^= i;
    }
    return s;
}

/* a guard in another thread (spec R10a T03): its own stack of guards (and, outside Windows, its own alternate signal
   stack); the result goes to stderr and the exit code, apart from the lines compared with the frozen output */
static int g_thread_ok;

static void thread_body(void)
{
    int i;

    for (i = 0; i < 3; i++)
        sdlw_call_guarded(fn_av, report, crash);
    g_thread_ok = g_reports == 3 && g_crashes == 3;
}

#ifdef _WIN32
static DWORD WINAPI thread_main(LPVOID unused)
{
    (void)unused;
    thread_body();
    return 0;
}

static void run_thread(void)
{
    HANDLE h = CreateThread(NULL, 0, thread_main, NULL, 0, NULL);

    WaitForSingleObject(h, INFINITE);
    CloseHandle(h);
}
#else
#include <pthread.h>

static void *thread_main(void *unused)
{
    (void)unused;
    thread_body();
    return NULL;
}

static void run_thread(void)
{
    pthread_t t;

    pthread_create(&t, NULL, thread_main, NULL);
    pthread_join(t, NULL);
}
#endif

int main(void)
{
    void *head;
    int expect, i, access_ok;

    setvbuf(stdout, NULL, _IONBF, 0);
    head = cc_seh_head();

    reset();
    check(sdlw_error_mode_probe() == 0, "probe: no debugger (run without one)");
    check(cc_seh_head() == head, "probe: SEH chain as before");
    check(sdlw_error_mode_probe() == 0, "probe again");

    reset();
    g_after = 0;
    sdlw_call_guarded(fn_av, report, crash);
    check(g_reports == 1, "access violation: one report");
    check(g_last_code == EXCEPTION_ACCESS_VIOLATION && g_last_addr == 0x10, "access violation: code and address");
    check(g_last_break == 0, "access violation: not a breakpoint");
    check(g_last_uef == EXCEPTION_EXECUTE_HANDLER, "access violation: UnhandledExceptionFilter says execute");
    check(g_crashes == 1 && g_after == 0, "access violation: crash block, rest of fn not run");
    check(cc_seh_head() == head, "access violation: SEH chain as before");

    reset();
    g_after = 0;
    sdlw_call_guarded(fn_badptr, report, crash);
    check(g_after == 2, "IsBadReadPtr inside: TRUE");
    check(g_reports == 0 && g_crashes == 0, "IsBadReadPtr inside: handled inside, no report");

    reset();
    sdlw_call_guarded(fn_break, report, crash);
    check(g_reports == 1 && g_last_break == 1 && g_last_code == EXCEPTION_BREAKPOINT, "breakpoint: reported as one");
    check(g_crashes == 1, "breakpoint: crash block");
    check(cc_seh_head() == head, "breakpoint: SEH chain as before");

    reset();
    g_answer = -1;
    g_after = 0;
    sdlw_call_guarded(fn_raise, report, crash);
    check(g_reports == 1 && g_last_code == 0xe0001234UL, "continue: reported");
    check(g_after == 4 && g_crashes == 0, "continue: RaiseException returned, no crash block");
    check(cc_seh_head() == head, "continue: SEH chain as before");

    reset();
    g_after = 0;
    sdlw_call_guarded(fn_inner, report, crash);
    check(g_reports == 1 && g_crashes == 1 && g_after == 5, "nested: the inner guard takes it, the outer goes on");
    check(cc_seh_head() == head, "nested: SEH chain as before");

    reset();
    expect = 0;
    for (i = 0; i < 7; i++) {
        expect += i * 3;
        expect ^= i;
    }
    check(keep_regs(7, 3) == expect, "registers and locals of the caller after 7 jumps back");
    check(g_reports == 7 && g_crashes == 7, "7 reports, 7 crash blocks");

    reset();
    g_after = 0;
#ifdef _WIN32
    SetEnvironmentVariableA("NFS4SDL_TESTCRASH", "1");
    _putenv("NFS4SDL_TESTCRASH=1");
#else
    setenv("NFS4SDL_TESTCRASH", "1", 1);
#endif
    sdlw_call_guarded(fn_plain, report, crash);
    check(g_reports == 1 && g_last_code == EXCEPTION_ACCESS_VIOLATION && g_last_addr == 0,
          "NFS4SDL_TESTCRASH: write to address 0 reported");
    check(g_crashes == 1 && g_after == 0, "NFS4SDL_TESTCRASH: crash block, fn not run");
#ifdef _WIN32
    _putenv("NFS4SDL_TESTCRASH=");
#else
    unsetenv("NFS4SDL_TESTCRASH");
#endif
    reset();
    sdlw_call_guarded(fn_plain, report, crash);
    check(g_reports == 0 && g_crashes == 0 && g_after == 6, "no exception: fn runs, no report");
    check(cc_seh_head() == head, "end: SEH chain as before");

    printf("%d checks, %d failed\n", g_checks, g_fail);
    reset();
    run_thread();
    fprintf(stderr, "%s another thread: 3 faults, 3 reports and 3 crash blocks\n", g_thread_ok ? "ok  " : "FAIL");
#ifndef _WIN32
    /* the read by the kernel takes a good address too (spec R11a T04: qemu-user has no process_vm_readv) */
    if (IsBadReadPtr("a good address", 8)) {
        fprintf(stderr, "FAIL process_vm_readv: a good address reads as bad\n");
        g_fail++;
    }
#endif
    /* the kind of the access (spec R11a T04): a write is 1, a read 0; also apart from the frozen lines */
    reset();
    sdlw_call_guarded(fn_av, report, crash);
    access_ok = g_last_access == 1;
    sdlw_call_guarded(fn_read, report, crash);
    access_ok = access_ok && g_reports == 2 && g_last_access == 0;
    fprintf(stderr, "%s the access of a fault: a write, then a read\n", access_ok ? "ok  " : "FAIL");
    return g_fail != 0 || !g_thread_ok || !access_ok;
}
