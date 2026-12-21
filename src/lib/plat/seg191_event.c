/* seg191: platform threads and events (thin wrappers around Win32 CreateThread / CreateEvent / Wait*). */
#include "nfs4.h"
#include <stdio.h>
#include "sdl_plat.h"           /* R03 T03: threads and events from src/platform/sdl_thread.c, no Win32 */

/* ---- Win32 imports, called through the game's import table ---- */
typedef int (__stdcall *iat_close_fn)(void *);                                       /* CloseHandle, SetEvent, ResetEvent, PulseEvent, ResumeThread */
typedef void (__stdcall *iat_vp_fn)(void *);                                         /* Enter/LeaveCriticalSection */
typedef unsigned int (__stdcall *iat_void_fn)(void);                                 /* GetCurrentThreadId */
typedef void *(__stdcall *iat_void_p_fn)(void);                                      /* GetCurrentProcess/GetCurrentThread */
typedef int (__stdcall *iat_dup_fn)(void *, void *, void *, void *, unsigned int, int, unsigned int);
typedef void *(__stdcall *iat_createthread_fn)(void *, unsigned int, void *, void *, unsigned int, unsigned int *);
typedef unsigned int (__stdcall *iat_sleep_fn)(unsigned int, int);
typedef int (__stdcall *iat_hu_fn)(void *, unsigned int);                            /* TerminateThread, SetThreadPriority */
typedef int (__stdcall *iat_h_fn)(void *);                                           /* GetThreadPriority */
typedef void (__stdcall *iat_exit_fn)(unsigned int);                                 /* ExitThread */
typedef void *(__stdcall *iat_createevent_fn)(void *, int, int, const char *);
typedef unsigned int (__stdcall *iat_wait_fn)(unsigned int, void **, int, unsigned int, int);


/* waits on count handles (any), returns the signalled handle or NULL (timeout / failure) */
/* 0x5464b0 */
HANDLE event_wait_any(DWORD count, HANDLE *handles, DWORD timeout_ms)
{
    int r = sdlt_wait_any(count, (void **)handles, timeout_ms);

    if (r < 0 || r >= (int)count)
        return NULL;
    return handles[r];
}

/* the creator's block (5 dwords on the stack of thread_create*, R09a: typed; private to this file) */
typedef struct ThreadInfo {
    void *handle;                   /* [0] cleared by the trampoline once it has copied the block */
    int *thread;                    /* [1] thread record */
    void *fn;                       /* [2] fn() or 0 */
    void *fn_arg;                   /* [3] fn(arg) */
    void *arg;                      /* [4] */
} ThreadInfo;

/* pointer slot of a thread record (ThreadRec, int[5] on i686: +0 handle, +4 stack size, +8 priority, +0xc 0,
   +0x10 thread id): the handle by PSLOT (R09b; on x86-64 it lives past the 5 words, the record takes
   PSIZE(ThreadRec) bytes; the records of the data block read it in the mirror) */
#define THR_HANDLE(t)   (*(void **)PSLOT(ThreadRec, t, 0x0))

/* CreateThread start routine (stdcall): copies the creator's 5-dword block, releases the creator
   (info[0] = 0), calls info[2]() or info[3](info[4]), then closes the thread handle copy. */
/* 0x5464f0 */
int __stdcall thread_entry_trampoline(ThreadInfo *info)
{
    ThreadInfo c;

    c.handle = info->handle; c.thread = info->thread; c.fn = info->fn; c.fn_arg = info->fn_arg; c.arg = info->arg;
    MEM_PUBLISH();                  /* the block is the creator's stack: copied before it is released */
    info->handle = 0;
    if (c.fn != 0)
        ((void (*)(void))c.fn)();
    else
        ((void (*)(void *))c.fn_arg)(c.arg);
    sdlt_close(c.handle);
    return 0;
}

/* records the main thread (real handle via DuplicateHandle + id) and creates the thread-list cs */
/* 0x546540 */
void thread_init_main_info(void)
{
    if (g_main_info_done != 0)
        return;
    g_thread_main_id = sdlt_thread_id();
    g_thread_main_handle = sdlt_thread_main();
    g_main_info_done = 1;
    g_thread_create_cs = cs_create();
}

/* starts fn() on a new thread (suspended, then resumed once the trampoline has copied its block).
   thread record: +0 handle, +4 stack size, +8 priority, +0xc 0, +0x10 thread id. Returns the handle or 0. */
/* 0x5465a0 */
void *thread_create(void *fn, int stack_size, int priority, int a4, int *thread)
{
    ThreadInfo info;                /* info.arg left uninitialised, as in the original */
    unsigned int id;
    void *handle;
    void *result = 0;

    (void)a4;
    CS_ENTER_IAT(g_thread_create_cs);
    if (g_main_info_done == 0)
        thread_init_main_info();
    info.thread = thread;
    info.fn = fn;
    info.fn_arg = 0;
    handle = sdlt_thread_create((int (__stdcall *)(void *))(uintptr_t)thread_entry_trampoline, &info,
                                (unsigned int)stack_size, &id);
    info.handle = handle;
    if (handle != 0) {
        thread[3] = 0;
        THR_HANDLE(thread) = handle;
        thread[1] = stack_size;
        thread[2] = priority;
        thread[4] = (int)id;
        thread_set_priority(thread, priority);
        sdlt_thread_resume(handle);
        if (*(void *volatile *)&info.handle != 0) {  /* wait until the trampoline has cleared the slot */
            do {
                sdlt_sleep(1);
            } while (*(void *volatile *)&info.handle != 0);
        }
        result = THR_HANDLE(thread);
    }
    CS_LEAVE_IAT(g_thread_create_cs);
    return result;
}

/* same as thread_create, but the entry is fn(arg) (info[3], info[4]) */
/* 0x546680 */
void *thread_create_ex(void *fn, void *arg, int stack_size, int priority, int unused, int *thread)
{
    ThreadInfo info;
    unsigned int id;
    void *handle;
    void *result = 0;

    (void)unused;
    CS_ENTER_IAT(g_thread_create_cs);
    if (g_main_info_done == 0)
        thread_init_main_info();
    info.thread = thread;
    info.fn = 0;
    info.fn_arg = fn;
    info.arg = arg;
    handle = sdlt_thread_create((int (__stdcall *)(void *))(uintptr_t)thread_entry_trampoline, &info,
                                (unsigned int)stack_size, &id);
    info.handle = handle;
    if (handle != 0) {
        thread[3] = 0;
        THR_HANDLE(thread) = handle;
        thread[1] = stack_size;
        thread[2] = priority;
        thread[4] = (int)id;
        thread_set_priority(thread, priority);
        sdlt_thread_resume(handle);
        if (*(void *volatile *)&info.handle != 0) {
            do {
                sdlt_sleep(1);
            } while (*(void *volatile *)&info.handle != 0);
        }
        result = THR_HANDLE(thread);
    }
    CS_LEAVE_IAT(g_thread_create_cs);
    return result;
}

/* TerminateThread + CloseHandle (thread == -1: the current thread) */
/* 0x546760 */
void thread_terminate(int *thread)
{
    /* no TerminateThread in SDL: the thread leaves at its next wait or sleep (spec R03, D14) */
    sdlt_thread_terminate((thread == (int *)-1) ? (void *)-1 : THR_HANDLE(thread));
}

/* 0x546790 */
void thread_sleep(unsigned int ms)
{
    sdlt_sleep(ms);
}

/* sleeps ticks*1000/rate ms (rate = g_tick_rate or 100) */
/* 0x5467a0 */
void thread_sleep_ticks(int ticks)
{
    int rate = g_timer_rate_hz;

    if (rate == 0)
        rate = 100;
    sdlt_sleep((unsigned int)(ticks * 1000 / rate));
}

/* 1 if thread (0 = main thread, -1 = current) is the calling thread */
/* 0x5467e0 */
int thread_is_current(int *thread)
{
    unsigned int id = sdlt_thread_id();

    if (g_main_info_done == 0)
        thread_init_main_info();
    if (thread == 0)
        return id == g_thread_main_id;
    if (thread == (int *)-1)
        return 1;
    return id == (unsigned int)thread[4];
}

/* GetThreadPriority mapped to the -3..3 scale */
/* 0x546830 */
int thread_get_priority(int *thread)
{
    void *h;

    if (g_main_info_done == 0)
        thread_init_main_info();
    if (thread == NULL)
        h = g_thread_main_handle;
    else if (thread == (int *)-1)
        h = (void *)-1;
    else
        h = THR_HANDLE(thread);
    return sdlt_thread_get_priority(h);         /* the level that was set (thread_set_priority keeps -3..3) */
}

/* level -3..3 -> SetThreadPriority(-15,-2,-1,0,1,2,15); out of range -> 0 */
/* 0x5468e0 */
void thread_set_priority(int *thread, int level)
{
    void *h;
    int p;

    if (g_main_info_done == 0)
        thread_init_main_info();
    if (thread == NULL)
        h = g_thread_main_handle;
    else if (thread == (int *)-1)
        h = (void *)-1;
    else
        h = THR_HANDLE(thread);
    switch (level) {
    case -3: p = -15; break;
    case -2: p = -2; break;
    case -1: p = -1; break;
    case 1: p = 1; break;
    case 2: p = 2; break;
    case 3: p = 15; break;
    default: p = 0; break;
    }
    sdlt_thread_set_priority(h, p == 0 ? 0 : level);
}

/* 0x5469a0 */
void thread_exit(void)
{
    sdlt_thread_exit();
}

/* 0x5469b0 */
HANDLE event_create(void)
{
    return sdlt_event_create(0);
}

/* falls through into event_set with the handle in EDX (first argument ignored) */
/* 0x5469d0 */
void event_set_arg2(void *unused, HANDLE ev)
{
    (void)unused;
    event_set(ev);
}

/* 0x5469e0 */
void event_set(HANDLE ev)
{
    sdlt_event_set(ev);
}

/* 1 if ev is signalled right now. Original quirk: a NULL ev "matches" the NULL timeout result. */
/* 0x5469f0 */
int event_poll(HANDLE ev)
{
    HANDLE h = ev;

    return event_wait_any(1, &h, 0) == h;
}

/* 0x546a20 */
void event_wait(HANDLE ev)
{
    HANDLE h = ev;

    event_wait_any(1, &h, 0xffffffff);
}

/* wait ticks*1000/rate ms (rate = g_tick_rate or 100); 1 if signalled (NULL ev quirk as event_poll) */
/* 0x546a40 */
int event_wait_ticks(HANDLE ev, int ticks)
{
    HANDLE h = ev;
    int rate = g_timer_rate_hz;

    if (rate == 0)
        rate = 100;
    return event_wait_any(1, &h, (DWORD)(ticks * 1000 / rate)) == h;
}

/* 0x546aa0 */
void event_wait_multiple(DWORD count, HANDLE *handles)
{
    event_wait_any(count, handles, 0xffffffff);
}

/* 0x546ab0 */
void event_close(HANDLE ev)
{
    sdlt_close(ev);
}

/* 0x546ac0 */
HANDLE event_create_b(void)
{
    return sdlt_event_create(1);
}

/* 0x546ae0 */
void event_set_b(HANDLE ev)
{
    sdlt_event_set(ev);
}

/* 0x546af0 */
void event_reset(HANDLE ev)
{
    sdlt_event_reset(ev);
}

/* 0x546b00 */
void event_pulse(HANDLE ev)
{
    sdlt_event_pulse(ev);
}

/* 0x546b10 */
void event_wait_b(HANDLE ev)
{
    HANDLE h = ev;

    event_wait_any(1, &h, 0xffffffff);
}

/* 0x546b30 */
void event_set_and_close(HANDLE ev)
{
    sdlt_event_set(ev);
    sdlt_close(ev);
}

/* 0x546b90 */
void plat_set_last_error(DWORD err)
{
    LASTERR_SET_IAT(err);
}

/* 0x546ba0 */
DWORD plat_get_last_error(void)
{
    return LASTERR_GET_IAT();
}
