/* sdl_posix.c: the part of the platform layer that calls the system directly outside Windows (spec R10a T03, D13),
   the pair of src/platform/sdl_win32.c with the same interface (src/include/platform/sdl_plat.h, plat_sys.h). Linux (POSIX and
   glibc) only: everything is under #ifndef _WIN32.

   - The single instance (seg129, seg319): a lock file per name, held by flock, in XDG_RUNTIME_DIR (else /tmp, with
     the user's id in the name; never through a symbolic link). As
     the named mutex of Win32, creating it succeeds also when another holder exists (existed = 1), and the test of
     its existence sees a holder in this process too (flock locks are per open file).
   - Exceptions (seg042, static_main): the faults are signals (SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP), taken by one
     handler on an alternate stack. It writes the fault log (nfs4_fault.log, as the vectored handler of Windows),
     then gives the fault to the guards of the thread (sdlw_call_guarded), the innermost first, with the
     EXCEPTION_RECORD and CONTEXT of Win64 (src/include/platform/plat_win32.h) built from the signal: the contract of the
     guard of Windows (seh_guarded: > 0 runs the block, by siglongjmp; < 0 continues the execution; 0 goes on to the
     next guard). A fault that no guard takes gets the default action of its signal (the process ends with it).
     There is no frame-based handling outside the guards here, so every fault inside a guard reaches its filter
     (on Windows the code inside may take one itself, as IsBadReadPtr). sdlw_raise_exception is RaiseException:
     the same walk, from a call.
   - "UnhandledExceptionFilter" (the uef of the report) is EXCEPTION_EXECUTE_HANDLER, or EXCEPTION_CONTINUE_SEARCH
     under a debugger (TracerPid of /proc/self/status), as on Windows; the debugger probe of seg042 reads the same.
   - The Watcom extensions of the game's C library: disk_free (statvfs), stack_avail (pthread_getattr_np), setenv,
     file_resize (ftruncate), spawnvp (posix_spawnp). */
#ifndef _WIN32
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/statvfs.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>
#include "sdl_plat.h"
#include "plat_sys.h"
#include "plat_win32.h"
#include "plat_sigctx.h"

extern char **environ;

/* the codes of the Win32 exceptions the signals become, and the answers of a filter */
#define EXC_ACCESS_VIOLATION        0xC0000005u
#define EXC_IN_PAGE_ERROR           0xC0000006u
#define EXC_ILLEGAL_INSTRUCTION     0xC000001Du
#define EXC_FLT_DIVIDE_BY_ZERO      0xC000008Eu
#define EXC_FLT_INEXACT_RESULT      0xC000008Fu
#define EXC_FLT_INVALID_OPERATION   0xC0000090u
#define EXC_FLT_OVERFLOW            0xC0000091u
#define EXC_FLT_UNDERFLOW           0xC0000093u
#define EXC_INT_DIVIDE_BY_ZERO      0xC0000094u
#define EXC_INT_OVERFLOW            0xC0000095u
#define EXC_PRIV_INSTRUCTION        0xC0000096u
#define EXC_BREAKPOINT              0x80000003u
#define EXECUTE_HANDLER             1
#define CONTINUE_SEARCH             0

/* ---- the single instance ---- */

static int lock_path(const char *name, char *path, size_t size)
{
    const char *dir = getenv("XDG_RUNTIME_DIR");
    size_t n;
    char *p;

    if (dir == NULL || dir[0] == 0)
        n = (size_t)snprintf(path, size, "/tmp/nfs4hs-%u-", (unsigned int)getuid());   /* one per user */
    else
        n = (size_t)snprintf(path, size, "%s/nfs4hs-", dir);
    if (n >= size)
        return 0;
    for (p = path + n; *name != 0 && (size_t)(p - path) < size - 6; name++)
        *p++ = (*name == '/' || *name == '\\' || *name == ':') ? '_' : *name;
    strcpy(p, ".lock");
    return 1;
}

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
    char path[512];
    int fd, held;

    (void)owned;                                /* the holder is the process, as the game uses it */
    if (existed != NULL)
        *existed = 0;
    if (!lock_path(INSTANCE_NAME(name), path, sizeof(path)))
        return NULL;
    fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);  /* not a planted link (review 1) */
    if (fd < 0)
        return NULL;
    held = flock(fd, LOCK_EX | LOCK_NB) != 0;
    if (existed != NULL)
        *existed = held;
    return (void *)(intptr_t)(fd + 1);
}

int sdlw_mutex_exists(const char *name)
{
    char path[512];
    int fd, r;

    if (!lock_path(INSTANCE_NAME(name), path, sizeof(path)))
        return 0;
    fd = open(path, O_RDWR | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0)
        return 0;
    r = flock(fd, LOCK_EX | LOCK_NB) != 0;      /* held by someone (this process included) */
    close(fd);                                  /* and the lock taken here, if any, with it */
    return r;
}

void sdlw_console(void) {}                      /* the terminal is there already (sdl_win32.c, spec A13) */

void sdlw_mutex_close(void *h)
{
    if (h != NULL)
        close((int)(intptr_t)h - 1);
}

/* ---- exceptions ---- */

typedef struct Guard {
    struct Guard *prev;
    int (*filter)(EXCEPTION_POINTERS *);
    int busy;                                   /* its filter runs */
    sigjmp_buf back;
} Guard;

static __thread Guard *t_guard;                 /* the innermost guard of this thread */
static __thread void *t_altstack;               /* the alternate signal stack of this thread */
static pthread_once_t g_sig_once = PTHREAD_ONCE_INIT;
static int g_fault_log;                         /* the fault log is on (sdlw_fault_log_install) */
static int g_fault_fd = -1;
static volatile int g_fault_count;
#define FAULT_MAX 64

static const int g_sigs[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP};

/* a debugger: the TracerPid of /proc/self/status (read once per call; not from the handler) */
static int traced(void)
{
    char buf[1024];
    ssize_t n;
    char *p;
    int fd = open("/proc/self/status", O_RDONLY | O_CLOEXEC);

    if (fd < 0)
        return 0;
    n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0)
        return 0;
    buf[n] = 0;
    p = strstr(buf, "TracerPid:");
    return p != NULL && atoi(p + 10) != 0;
}

static volatile int g_traced;                   /* read at the install of the handler and by the probe */

/* the code of the Win32 exception for a signal */
static unsigned int exc_code(const siginfo_t *si)
{
    switch (si->si_signo) {
    case SIGSEGV:
        return EXC_ACCESS_VIOLATION;
    case SIGBUS:
        return EXC_IN_PAGE_ERROR;
    case SIGILL:
        return si->si_code == ILL_PRVOPC || si->si_code == ILL_PRVREG ? EXC_PRIV_INSTRUCTION
                                                                      : EXC_ILLEGAL_INSTRUCTION;
    case SIGFPE:
        switch (si->si_code) {
        case FPE_INTDIV: return EXC_INT_DIVIDE_BY_ZERO;
        case FPE_INTOVF: return EXC_INT_OVERFLOW;
        case FPE_FLTDIV: return EXC_FLT_DIVIDE_BY_ZERO;
        case FPE_FLTOVF: return EXC_FLT_OVERFLOW;
        case FPE_FLTUND: return EXC_FLT_UNDERFLOW;
        case FPE_FLTRES: return EXC_FLT_INEXACT_RESULT;
        default:         return EXC_FLT_INVALID_OPERATION;
        }
    default:
        return EXC_BREAKPOINT;
    }
}

/* the CONTEXT of Win64 from the registers of the signal (the members seg042 reads) */
static void exc_context(CONTEXT *c, const ucontext_t *uc)
{
#ifdef __aarch64__
    memset(c, 0, sizeof(*c));
    c->ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    memcpy(c->X, uc->uc_mcontext.regs, sizeof(c->X));
    c->Sp = uc->uc_mcontext.sp;
    c->Pc = uc->uc_mcontext.pc;
    c->Cpsr = (DWORD)uc->uc_mcontext.pstate;
#else
    const greg_t *g = uc->uc_mcontext.gregs;

    memset(c, 0, sizeof(*c));
    c->ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER | CONTEXT_SEGMENTS;
    c->Rax = (uint64_t)g[REG_RAX]; c->Rcx = (uint64_t)g[REG_RCX]; c->Rdx = (uint64_t)g[REG_RDX];
    c->Rbx = (uint64_t)g[REG_RBX]; c->Rsp = (uint64_t)g[REG_RSP]; c->Rbp = (uint64_t)g[REG_RBP];
    c->Rsi = (uint64_t)g[REG_RSI]; c->Rdi = (uint64_t)g[REG_RDI];
    c->R8 = (uint64_t)g[REG_R8];   c->R9 = (uint64_t)g[REG_R9];   c->R10 = (uint64_t)g[REG_R10];
    c->R11 = (uint64_t)g[REG_R11]; c->R12 = (uint64_t)g[REG_R12]; c->R13 = (uint64_t)g[REG_R13];
    c->R14 = (uint64_t)g[REG_R14]; c->R15 = (uint64_t)g[REG_R15];
    c->Rip = (uint64_t)g[REG_RIP];
    c->EFlags = (DWORD)g[REG_EFL];
    c->SegCs = (WORD)(g[REG_CSGSFS] & 0xffff);
    c->SegGs = (WORD)((g[REG_CSGSFS] >> 16) & 0xffff);
    c->SegFs = (WORD)((g[REG_CSGSFS] >> 32) & 0xffff);
#endif
}

/* the guards of this thread, the innermost first: 1 when one of them ran its block (no return), -1 continue */
static int guards_walk(EXCEPTION_POINTERS *ep)
{
    Guard *top = t_guard, *g;

    for (g = top; g != NULL; g = g->prev)
        if (g->busy)
            top = NULL;                         /* a fault inside a filter: not for the guards */
    for (g = top; g != NULL; g = g->prev) {
        int r;

        g->busy = 1;
        r = g->filter(ep);
        g->busy = 0;
        if (r < 0)
            return -1;
        if (r > 0) {
            t_guard = g->prev;
            siglongjmp(g->back, 1);
        }
    }
    return 0;
}

/* an address or a stack word: 16 digits */
static char *hexp(char *p, uint64_t v)
{
    int i;

    for (i = 60; i >= 0; i -= 4)
        *p++ = "0123456789abcdef"[(v >> i) & 15];
    return p;
}

static char *hex8(char *p, unsigned int v)
{
    int i;

    for (i = 28; i >= 0; i -= 4)
        *p++ = "0123456789abcdef"[(v >> i) & 15];
    return p;
}

/* the line of the fault log, as the vectored handler of Windows writes it (code, eip, address, 8 stack words) */
static void fault_log(const EXCEPTION_RECORD *rec, const CONTEXT *ctx)
{
    char line[256], *p = line;
    uint64_t stk[8];
    struct iovec local, remote;
    ssize_t got;
    int i, n;

    if (rec->ExceptionCode != EXC_ACCESS_VIOLATION && rec->ExceptionCode != EXC_ILLEGAL_INSTRUCTION
        && rec->ExceptionCode != EXC_BREAKPOINT && rec->ExceptionCode != EXC_PRIV_INSTRUCTION)
        return;
    if (__sync_add_and_fetch(&g_fault_count, 1) > FAULT_MAX)
        return;
    if (g_fault_fd < 0)
        g_fault_fd = open("nfs4_fault.log", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (g_fault_fd < 0)
        return;
    p = hex8(p, rec->ExceptionCode);
    memcpy(p, " eip=", 5); p += 5;
    p = hexp(p, CONTEXT_PC(ctx));
    if (rec->ExceptionCode == EXC_ACCESS_VIOLATION && rec->NumberParameters >= 2) {
        *p++ = ' ';
        *p++ = rec->ExceptionInformation[0] == 8 ? 'x' : rec->ExceptionInformation[0] ? 'w' : 'r';
        *p++ = '=';
        p = hexp(p, rec->ExceptionInformation[1]);
    }
    memcpy(p, " stk:", 5); p += 5;
    /* the stack words through the kernel: a bad stack pointer gives EFAULT, not a second fault */
    local.iov_base = stk;
    local.iov_len = sizeof(stk);
    remote.iov_base = (void *)(uintptr_t)CONTEXT_SP(ctx);
    remote.iov_len = sizeof(stk);
    got = process_vm_readv(getpid(), &local, 1, &remote, 1, 0);
    n = got > 0 ? (int)(got / 8) : 0;
    for (i = 0; i < n; i++) {
        *p++ = ' ';
        p = hexp(p, stk[i]);
    }
    *p++ = '\r'; *p++ = '\n';
    if (write(g_fault_fd, line, (size_t)(p - line)) < 0)
        return;
}

static void on_fault(int sig, siginfo_t *si, void *uctx)
{
    EXCEPTION_RECORD rec;
    CONTEXT ctx;
    EXCEPTION_POINTERS ep;
    int saved_errno = errno;

    memset(&rec, 0, sizeof(rec));
    rec.ExceptionCode = exc_code(si);
    rec.ExceptionAddress = (void *)(uintptr_t)SIGCTX_PC((ucontext_t *)uctx);
    if (sig == SIGSEGV || sig == SIGBUS) {
        unsigned int access = sigctx_access((ucontext_t *)uctx);

        rec.NumberParameters = 2;
        rec.ExceptionInformation[0] = access;
        rec.ExceptionInformation[1] = (uintptr_t)si->si_addr;
    }
    exc_context(&ctx, (ucontext_t *)uctx);
    ep.ExceptionRecord = &rec;
    ep.ContextRecord = &ctx;
    if (g_fault_log)
        fault_log(&rec, &ctx);
    if (guards_walk(&ep) < 0) {
        errno = saved_errno;
        return;                                 /* continue the execution (a fault comes back) */
    }
    /* no guard took it: the default action of the signal, raised again on return (a fault comes back by itself; a
       breakpoint or a signal sent by raise or kill does not) */
    signal(sig, SIG_DFL);
    if (sig == SIGTRAP || si->si_code <= 0)
        raise(sig);
    errno = saved_errno;
}

static void sig_install(void)
{
    struct sigaction sa;
    size_t i;

    g_traced = traced();
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (i = 0; i < sizeof(g_sigs) / sizeof(g_sigs[0]); i++)
        sigaction(g_sigs[i], &sa, NULL);
}

/* the handler (once per process) and an alternate stack (once per thread): a stack overflow still reaches it */
static void sig_ready(void)
{
    pthread_once(&g_sig_once, sig_install);
    if (t_altstack == NULL) {
        stack_t ss;
        size_t size = 64 * 1024;

        t_altstack = malloc(size);
        if (t_altstack != NULL) {
            ss.ss_sp = t_altstack;
            ss.ss_size = size;
            ss.ss_flags = 0;
            sigaltstack(&ss, NULL);
        }
    }
}

/* body(arg) under the guard of filter; 1 when an exception went to the block (the filter said > 0) */
static int guarded(int (*filter)(EXCEPTION_POINTERS *), void (*body)(void *), void *arg)
{
    Guard g;

    sig_ready();
    g.filter = filter;
    g.busy = 0;
    g.prev = t_guard;
    if (sigsetjmp(g.back, 1) == 0) {
        t_guard = &g;
        body(arg);
        t_guard = g.prev;
        return 0;
    }
    t_guard = g.prev;                           /* set by guards_walk already */
    return 1;
}

/* RaiseException(code, 0, 0, NULL): the record of the call, the walk of the guards; it returns when a filter says
   "continue" or none takes it (where Windows would end the process with the default action) */
void sdlw_raise_exception(unsigned int code)
{
    EXCEPTION_RECORD rec;
    CONTEXT ctx;
    EXCEPTION_POINTERS ep;

    memset(&rec, 0, sizeof(rec));
    memset(&ctx, 0, sizeof(ctx));
    rec.ExceptionCode = code;
    rec.ExceptionAddress = __builtin_return_address(0);
    ctx.ContextFlags = CONTEXT_CONTROL;
    CONTEXT_PC(&ctx) = (uint64_t)(uintptr_t)rec.ExceptionAddress;
    CONTEXT_SP(&ctx) = (uint64_t)(uintptr_t)__builtin_frame_address(0);
    ep.ExceptionRecord = &rec;
    ep.ContextRecord = &ctx;
    sig_ready();
    if (guards_walk(&ep) == 0)
        abort();                                /* an exception that nobody takes ends the process */
}

/* runs fn under the crash guard of seg042's exc_call_guarded: on an exception, report(exception pointers, result of
   "UnhandledExceptionFilter", "is a breakpoint") is the filter, and crash() the handler. With NFS4SDL_TESTCRASH=1 in
   the environment, a write to address 0 inside the guard tests the path. */
static int (*g_guard_report)(void *, int, int);
static void (*g_guard_fn)(void);

static int guard_filter(EXCEPTION_POINTERS *ep)
{
    int is_break = ep->ExceptionRecord->ExceptionCode == EXC_BREAKPOINT;

    return g_guard_report(ep, g_traced ? CONTINUE_SEARCH : EXECUTE_HANDLER, is_break);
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
    if (guarded(guard_filter, guard_body, (void *)getenv("NFS4SDL_TESTCRASH")))
        crash();
}

/* seg042's debugger probe: 1 when a debugger is attached (on Windows a deliberate read of 0x190 asks
   UnhandledExceptionFilter; here the TracerPid says it) */
int sdlw_error_mode_probe(void)
{
    sig_ready();
    g_traced = traced();
    return g_traced;
}

/* SetErrorMode(SEM_NOGPFAULTERRORBOX) of seg129: there is no error box here */
void sdlw_no_error_box(void)
{
}

/* the fault log of static_main (nfs4_fault.log): the first 64 faults, before the guards see them */
void sdlw_fault_log_install(void)
{
    g_fault_log = 1;
    sig_ready();
    /* spec R10b T01 (D8): any process of the user may attach (the gdb of tools/debug/hang_watch.py and
       thread_dump_gdb.py), with the kernel.yama.ptrace_scope 1 of Ubuntu and Arch; the headless does the same */
    prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0, 0, 0);
}

/* ---- the heartbeat of the hang watch (spec R10b T01, D8) ----
   The pair of IsHungAppWindow: the window thread adds one to a counter in a shared memory file at every pass of its
   event loop (sdl_plat.c waits for events at most 500 ms here, so a healthy loop passes at least twice a second);
   tools/debug/hang_watch.py reads it and fires when it stops. The file is /dev/shm/nfs4_sdl.<pid>.beat, made with the
   window and removed with it (spec R10b T02: a destroyed window has no event loop; the error box after a fault comes
   then) and at exit (the hang watch removes it after a kill). Without /dev/shm there is no heartbeat, and nothing else changes. */

static volatile uint64_t *g_beat;
static char g_beat_path[64];
static int g_beat_atexit;

void sdlw_beat_close(void)
{
    if (g_beat_path[0] != 0)
        unlink(g_beat_path);
    g_beat_path[0] = 0;
    g_beat = NULL;                              /* the page stays mapped: an exit from another thread may race the
                                                   window thread's sdlw_beat */
}

void sdlw_beat_open(void)
{
    int fd;
    void *p;

    if (g_beat != NULL)
        return;
    snprintf(g_beat_path, sizeof(g_beat_path), "/dev/shm/nfs4_sdl.%d.beat", (int)getpid());
    fd = open(g_beat_path, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0) {
        g_beat_path[0] = 0;
        return;
    }
    if (ftruncate(fd, sizeof(uint64_t)) != 0
        || (p = mmap(NULL, sizeof(uint64_t), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)) == MAP_FAILED) {
        close(fd);
        unlink(g_beat_path);
        g_beat_path[0] = 0;
        return;
    }
    close(fd);
    g_beat = p;
    if (!g_beat_atexit) {
        g_beat_atexit = 1;
        atexit(sdlw_beat_close);
    }
}

void sdlw_beat(void)
{
    if (g_beat != NULL)
        __atomic_add_fetch(g_beat, 1, __ATOMIC_RELAXED);
}

/* ---- the Watcom extensions of the game's C library (plat_sys.h, src/runtime/nfs4_libc.c) ---- */

/* as _dos_getdiskfree: the free space of the current folder's file system in clusters of 8 sectors of 512 bytes
   (as NTFS gives them), counts cut to 32 bits; the drive letter has no meaning here */
unsigned int sdlw_disk_free(unsigned int drive, unsigned int v[4])
{
    struct statvfs st;
    unsigned long long unit, total, nfree;

    (void)drive;
    if (statvfs(".", &st) != 0)
        return errno != 0 ? (unsigned int)errno : 1;
    unit = (unsigned long long)(st.f_frsize != 0 ? st.f_frsize : st.f_bsize);
    total = (unsigned long long)st.f_blocks * unit / 4096;
    nfree = (unsigned long long)st.f_bavail * unit / 4096;
    v[0] = total > 0xffffffffull ? 0xffffffffu : (unsigned int)total;
    v[1] = nfree > 0xffffffffull ? 0xffffffffu : (unsigned int)nfree;
    v[2] = 8;
    v[3] = 512;
    return 0;
}

/* from the calling point down to the lowest address of the thread's stack */
unsigned int sdlw_stack_avail(void)
{
    pthread_attr_t a;
    void *base;
    size_t size;
    volatile char here = 0;
    unsigned int r = 0;

    if (pthread_getattr_np(pthread_self(), &a) != 0)
        return 0;
    if (pthread_attr_getstack(&a, &base, &size) == 0 && (const char *)&here > (const char *)base)
        r = (unsigned int)((const char *)&here - (const char *)base);
    pthread_attr_destroy(&a);
    return r;
}

int sdlw_setenv(const char *name, const char *value, int overwrite)
{
    return setenv(name, value != NULL ? value : "", overwrite) == 0 ? 0 : -1;
}

int sdlw_file_resize(int fd, int size)
{
    return ftruncate(fd, size) == 0 ? 0 : -1;
}

/* spawnvp: mode 0 (P_WAIT) waits and gives the exit code, another mode the process id */
int sdlw_spawnvp(int mode, const char *path, const char *const *argv)
{
    pid_t pid;
    int st;

    if (posix_spawnp(&pid, path, NULL, NULL, (char *const *)argv, environ) != 0)
        return -1;
    if (mode != 0)
        return (int)pid;
    if (waitpid(pid, &st, 0) < 0)
        return -1;
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

#endif
