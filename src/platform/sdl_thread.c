/* sdl_thread.c: threads and events of the SDL build (spec R03 T03), in place of the Win32 calls of seg191
   (CreateThread, CreateEvent, WaitForMultipleObjectsEx, SleepEx...). Interface in src/include/platform/sdl_plat.h. Compiled
   with the SDL headers (-ei -zp4, as sdl_plat.c).

   Semantics (those of the Win32 calls they replace):
   - A handle is a pointer to an Obj: an event or a thread. All of them share one SDL mutex and one condition:
     every change (set, reset, pulse, end of a thread, terminate) broadcasts, and the waiters look again. A wait
     can then cover any number of objects of either kind, as WaitForMultipleObjects.
   - Events: auto-reset (one waiter takes the signal and resets it) or manual-reset (stays signalled until reset).
     sdlt_wait_any(count, h, timeout) returns the lowest index whose object is signalled (taking an auto-reset
     signal), -1 on timeout (0 = poll, 0xffffffff = forever), -2 on a bad call (count 0, a handle that is not one
     of ours: logged), as WaitForMultipleObjectsEx(bWaitAll = FALSE) returns WAIT_OBJECT_0 + i, WAIT_TIMEOUT and
     WAIT_FAILED. Pulse: a manual event releases every thread waiting on it then, an auto event one of them (if
     any); nothing stays signalled.
   - Threads: created suspended (the SDL thread starts, records its id and waits on a gate) and run the entry
     after sdlt_thread_resume, as CreateThread(CREATE_SUSPENDED) + ResumeThread. A thread is signalled once its
     entry returns (it can be waited on, as seg327 does). The game's handle is our object, kept for good (the game
     keeps using a thread handle after the trampoline has closed it); the SDL thread is detached.
   - Priority: SDL can only set the priority of the calling thread, so the level asked for (-3..3, the game's
     scale) is kept in the object and applied by the thread itself, when it starts and at its next wait or sleep.
     sdlt_thread_get_priority returns the level asked for.
   - Terminate (no TerminateThread in SDL): the thread is asked to stop and leaves at its next wait or sleep (a
     longjmp back to the start of the thread), which wakes it; sdlt_thread_terminate waits up to 1 s for that. A
     thread that does not reach a wait in that time is left running (logged), until the process ends.
   - Close: an object is never freed (the game may use a handle after closing it; the original then got an error
     or nothing); it is only marked closed. The game makes about ten events and eight threads in a run.
   - Sleep: SDL_DelayNS. Thread ids: SDL_GetCurrentThreadID (on Windows, the system's thread id). */
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <SDL3/SDL.h>
#include "sdl_plat.h"

#define MAGIC_EVENT     0x544e5645u     /* "EVNT" */
#define MAGIC_THREAD    0x44524854u     /* "THRD" */

typedef struct Obj {
    unsigned int magic;
    int manual;                 /* events: manual reset; threads: 1 (stay signalled once ended) */
    int signaled;
    unsigned int pulse;         /* manual pulse generation */
    int pulse_one;              /* auto pulse: waiters still to release */
    int nwait;                  /* threads waiting on it now */
    int closed;
    /* threads */
    SDL_Thread *t;
    SDL_Semaphore *gate, *started;
    int (__stdcall *entry)(void *);
    void *arg;
    unsigned int id;
    int prio, prio_applied;     /* levels -3..3; prio_applied = what the thread last set (99 = nothing yet) */
    volatile int terminate;
    int has_jb;
    jmp_buf jb;
} Obj;

static SDL_SpinLock g_init_lock;
static SDL_Mutex *g_mx;
static SDL_Condition *g_cv;
static SDL_TLSID g_self;                /* the calling thread's Obj, for ours and the main thread */
static int g_bad_logged;

static void init(void)
{
    if (g_mx != NULL)
        return;
    SDL_LockSpinlock(&g_init_lock);
    if (g_mx == NULL) {
        SDL_Mutex *m;

        g_cv = SDL_CreateCondition();
        m = SDL_CreateMutex();
        MEM_PUBLISH();
        g_mx = m;
    }
    SDL_UnlockSpinlock(&g_init_lock);
}

static Obj *new_obj(unsigned int magic, int manual)
{
    Obj *o = calloc(1, sizeof(*o));

    if (o != NULL) {
        o->magic = magic;
        o->manual = manual;
        o->prio_applied = 99;
        MEM_PUBLISH();                          /* the game hands it to other threads by a plain pointer */
    }
    return o;
}

static int valid(Obj *o)
{
    return (uintptr_t)o >= 0x10000 && (o->magic == MAGIC_EVENT || o->magic == MAGIC_THREAD);
}

static Obj *self(void)
{
    return (Obj *)SDL_GetTLS(&g_self);
}

static SDL_ThreadPriority sdl_prio(int level)
{
    if (level <= -1)
        return SDL_THREAD_PRIORITY_LOW;
    if (level == 0 || level > 3)
        return SDL_THREAD_PRIORITY_NORMAL;
    return level == 3 ? SDL_THREAD_PRIORITY_TIME_CRITICAL : SDL_THREAD_PRIORITY_HIGH;
}

/* the calling thread: its pending priority, and leave if it was asked to (g_mx not held) */
static void checkpoint(Obj *me)
{
    if (me == NULL)
        return;
    if (me->terminate && me->has_jb)
        longjmp(me->jb, 1);
    if (me->prio != me->prio_applied) {
        me->prio_applied = me->prio;
        SDL_SetCurrentThreadPriority(sdl_prio(me->prio));
    }
}

/* ---- threads ---- */

static int SDLCALL thread_main(void *data)
{
    Obj *me = data;

    SDL_SetTLS(&g_self, me, NULL);
    me->id = (unsigned int)SDL_GetCurrentThreadID();
    SDL_SignalSemaphore(me->started);
    SDL_WaitSemaphore(me->gate);                /* suspended until sdlt_thread_resume */
    me->has_jb = 1;
    if (setjmp(me->jb) == 0) {
        checkpoint(me);
        me->entry(me->arg);
    }
    me->has_jb = 0;
    SDL_LockMutex(g_mx);
    me->signaled = 1;                           /* ended: waiters on the thread go on */
    SDL_BroadcastCondition(g_cv);
    SDL_UnlockMutex(g_mx);
    return 0;
}

void *sdlt_thread_create(int (__stdcall *entry)(void *), void *arg, unsigned int stack, unsigned int *id)
{
    Obj *o;
    SDL_PropertiesID props;

    init();
    o = new_obj(MAGIC_THREAD, 1);
    if (o == NULL)
        return NULL;
    o->entry = entry;
    o->arg = arg;
    o->gate = SDL_CreateSemaphore(0);
    o->started = SDL_CreateSemaphore(0);
    if (o->gate == NULL || o->started == NULL) {    /* without the gate the thread would run before the resume */
        sdlp_log("sdlt_thread_create: %s", SDL_GetError());
        goto fail;
    }
    props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)thread_main);
    SDL_SetStringProperty(props, SDL_PROP_THREAD_CREATE_NAME_STRING, "nfs4");
    SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_USERDATA_POINTER, o);
    SDL_SetNumberProperty(props, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, stack);
    /* no begin/end functions: SDL starts it with CreateThread, as the game did (the OW runtime sets up its
       thread data on first use) */
    o->t = SDL_CreateThreadWithPropertiesRuntime(props, NULL, NULL);
    SDL_DestroyProperties(props);
    if (o->t == NULL) {
        sdlp_log("sdlt_thread_create: %s", SDL_GetError());
        goto fail;
    }
    SDL_WaitSemaphore(o->started);              /* its id */
    SDL_DetachThread(o->t);
    if (id != NULL)
        *id = o->id;
    return o;
fail:
    if (o->gate != NULL)
        SDL_DestroySemaphore(o->gate);
    if (o->started != NULL)
        SDL_DestroySemaphore(o->started);
    free(o);                                    /* never handed out (new_obj: calloc) */
    return NULL;
}

void sdlt_thread_resume(void *th)
{
    Obj *o = th;

    if (valid(o) && o->magic == MAGIC_THREAD && o->gate != NULL) {
        SDL_SignalSemaphore(o->gate);
    }
}

void *sdlt_thread_main(void)
{
    Obj *o;

    init();
    o = self();
    if (o != NULL)
        return o;
    o = new_obj(MAGIC_THREAD, 1);
    if (o == NULL)
        return NULL;
    o->id = (unsigned int)SDL_GetCurrentThreadID();
    SDL_SetTLS(&g_self, o, NULL);
    return o;
}

void *sdlt_thread_self(void)
{
    return self();
}

unsigned int sdlt_thread_id(void)
{
    return (unsigned int)SDL_GetCurrentThreadID();
}

#define CURRENT ((void *)-1)                     /* the calling thread (GetCurrentThread) */

void sdlt_thread_set_priority(void *th, int level)
{
    Obj *o = th == CURRENT ? self() : th;

    if (th == CURRENT && o == NULL) {           /* a thread that is not ours: it is the caller, set it now */
        SDL_SetCurrentThreadPriority(sdl_prio(level));
        return;
    }
    if (!valid(o) || o->magic != MAGIC_THREAD)
        return;
    o->prio = level;
    if (o == self())
        checkpoint(o);
}

int sdlt_thread_get_priority(void *th)
{
    Obj *o = th == CURRENT ? self() : th;

    return valid(o) && o->magic == MAGIC_THREAD ? o->prio : 0;
}

void sdlt_thread_exit(void)
{
    Obj *me = self();

    if (me != NULL && me->has_jb)
        longjmp(me->jb, 1);
    sdlp_log("sdlt_thread_exit: not one of the game's threads, ignored");
}

void sdlt_thread_terminate(void *th)
{
    Obj *o = th == CURRENT ? self() : th;
    Uint64 end;

    if (!valid(o) || o->magic != MAGIC_THREAD)
        return;
    if (o == self()) {
        sdlt_thread_exit();
        return;
    }
    if (o->t == NULL) {                         /* the main thread: never terminated by the game */
        sdlp_log("sdlt_thread_terminate: the main thread, ignored");
        return;
    }
    SDL_LockMutex(g_mx);
    o->terminate = 1;
    if (!o->signaled && o->gate != NULL && !o->has_jb)
        SDL_SignalSemaphore(o->gate);           /* never resumed: let it start, and leave at once */
    SDL_BroadcastCondition(g_cv);
    end = SDL_GetTicksNS() + 1000000000ULL;
    while (!o->signaled) {
        Uint64 now = SDL_GetTicksNS();

        if (now >= end)
            break;
        SDL_WaitConditionTimeout(g_cv, g_mx, (Sint32)((end - now) / 1000000 + 1));
    }
    if (!o->signaled)
        sdlp_log("sdlt_thread_terminate: thread %u did not reach a wait in 1 s; left running", o->id);
    else
        sdlp_log("sdlt_thread_terminate: thread %u ended in %.1f ms", o->id,
                 (SDL_GetTicksNS() + 1000000000ULL - end) / 1e6);
    o->closed = 1;
    SDL_UnlockMutex(g_mx);
}

void sdlt_sleep(unsigned int ms)
{
    Obj *me = self();

    checkpoint(me);
    SDL_DelayNS((Uint64)ms * 1000000);
    checkpoint(me);
}

/* ---- last error (T07): per thread, any thread (SDL's own, too) ---- */

static SDL_TLSID g_last_error;

void sdlt_set_last_error(unsigned int err)
{
    SDL_SetTLS(&g_last_error, (void *)(uintptr_t)err, NULL);
}

unsigned int sdlt_get_last_error(void)
{
    return (unsigned int)(uintptr_t)SDL_GetTLS(&g_last_error);
}

/* ---- events ---- */

void *sdlt_event_create(int manual)
{
    init();
    return new_obj(MAGIC_EVENT, manual != 0);
}

static Obj *event_of(void *h, const char *what)
{
    Obj *o = h;

    if (valid(o) && o->magic == MAGIC_EVENT)
        return o;
    if (g_bad_logged++ < 8)
        sdlp_log("%s: %p is not an event", what, h);
    return NULL;
}

void sdlt_event_set(void *h)
{
    Obj *o = event_of(h, "sdlt_event_set");

    if (o == NULL)
        return;
    SDL_LockMutex(g_mx);
    o->signaled = 1;
    SDL_BroadcastCondition(g_cv);
    SDL_UnlockMutex(g_mx);
}

void sdlt_event_reset(void *h)
{
    Obj *o = event_of(h, "sdlt_event_reset");

    if (o == NULL)
        return;
    SDL_LockMutex(g_mx);
    o->signaled = 0;
    SDL_UnlockMutex(g_mx);
}

void sdlt_event_pulse(void *h)
{
    Obj *o = event_of(h, "sdlt_event_pulse");

    if (o == NULL)
        return;
    SDL_LockMutex(g_mx);
    o->signaled = 0;
    if (o->manual)
        o->pulse++;
    else if (o->nwait > 0)
        o->pulse_one = 1;
    SDL_BroadcastCondition(g_cv);
    SDL_UnlockMutex(g_mx);
}

void sdlt_close(void *h)
{
    Obj *o = h;

    if (!valid(o)) {
        if (g_bad_logged++ < 8)
            sdlp_log("sdlt_close: %p is not ours", h);
        return;
    }
    o->closed = 1;
}

/* ---- critical sections (spec R03 T04; src/include/platform/plat_sys.h) ----
   The game's CRITICAL_SECTION blocks (seg300's pool, 24 bytes) hold an SDL mutex (recursive, as a critical section)
   in their first 4 bytes and a mark in the next 4. A section entered before it was initialized is logged and
   initialized then, rather than left to fail later. */

#define CS_MARK 0x584d4453u                     /* "SDMX" */

/* the start of a game's CRITICAL_SECTION block: the mutex, then the mark (the same 8 bytes as before in the i686;
   16 of the block's 24 in x86-64, spec R09a) */
typedef struct CsBox {
    SDL_Mutex *m;
    unsigned int mark;
} CsBox;

static SDL_Mutex *cs_mutex(void *cs, const char *what)
{
    CsBox *p = cs;
    static int logged;
    static SDL_SpinLock lazy;

    if (p == NULL) {
        if (logged++ < 8)
            sdlp_log("%s: NULL critical section", what);
        return NULL;
    }
    if (p->mark != CS_MARK) {
        if (logged++ < 8)
            sdlp_log("%s: critical section %p used before it was initialized", what, cs);
        SDL_LockSpinlock(&lazy);
        if (p->mark != CS_MARK) {
            p->m = SDL_CreateMutex();
            MEM_PUBLISH();
            p->mark = CS_MARK;
        }
        SDL_UnlockSpinlock(&lazy);
    }
    MEM_CONSUME();                              /* the mutex after its mark */
    return p->m;
}

void sdlt_cs_init(void *cs)
{
    CsBox *p = cs;

    if (p == NULL)
        return;
    p->m = SDL_CreateMutex();
    p->mark = CS_MARK;
    MEM_PUBLISH();                              /* as new_obj */
}

void sdlt_cs_enter(void *cs)
{
    SDL_Mutex *m = cs_mutex(cs, "EnterCriticalSection");

    if (m != NULL)
        SDL_LockMutex(m);
}

#ifdef NFS4_HEADLESS
/* headless SDL build: the leave goes through a hook, which the stress mode of spec A01 (NFS4H_STRESS, headless.c)
   points at a wrapper that perturbs the threads right after the section is left; the same as the normal build's
   LeaveCriticalSection slot */
static void __stdcall cs_leave_real(void *cs)
{
    SDL_Mutex *m = cs_mutex(cs, "LeaveCriticalSection");

    if (m != NULL)
        SDL_UnlockMutex(m);
}

void (__stdcall *sdlt_hook_cs_leave)(void *cs) = cs_leave_real;

void sdlt_cs_leave(void *cs)
{
    sdlt_hook_cs_leave(cs);
}
#else
void sdlt_cs_leave(void *cs)
{
    SDL_Mutex *m = cs_mutex(cs, "LeaveCriticalSection");

    if (m != NULL)
        SDL_UnlockMutex(m);
}
#endif

void sdlt_cs_delete(void *cs)
{
    CsBox *p = cs;

    if (p == NULL || p->mark != CS_MARK)
        return;
    SDL_DestroyMutex(p->m);
    p->m = NULL;
    p->mark = 0;
}

/* the same, stdcall, for the import table slots of EnterCriticalSection and LeaveCriticalSection: the assembly of
   seg217 left in orig_entries.asm calls them through the slots (until R06); static_main points the slots here */
void __stdcall sdlt_cs_enter_std(void *cs)
{
    sdlt_cs_enter(cs);
}

void __stdcall sdlt_cs_leave_std(void *cs)
{
    sdlt_cs_leave(cs);
}

#define MAXWAIT 64                              /* MAXIMUM_WAIT_OBJECTS */

int sdlt_wait_any(unsigned int count, void **h, unsigned int timeout_ms)
{
    Obj *me = self();
    Obj *o[MAXWAIT];
    unsigned int gen[MAXWAIT];
    unsigned int i;
    int r = -1;
    Uint64 end = 0;

    checkpoint(me);
    if (count == 0 || count > MAXWAIT)
        return -2;
    for (i = 0; i < count; i++) {
        o[i] = h[i];
        if (!valid(o[i])) {
            if (g_bad_logged++ < 8)
                sdlp_log("sdlt_wait_any: handle %u of %u (%p) is not ours", i, count, h[i]);
            return -2;
        }
    }
    init();
    if (timeout_ms != 0xffffffffu)
        end = SDL_GetTicksNS() + (Uint64)timeout_ms * 1000000;
    SDL_LockMutex(g_mx);
    for (i = 0; i < count; i++) {
        o[i]->nwait++;
        gen[i] = o[i]->pulse;
    }
    for (;;) {
        for (i = 0; i < count; i++) {
            Obj *x = o[i];

            if (x->signaled) {
                if (!x->manual)
                    x->signaled = 0;
                break;
            }
            if (x->manual ? x->pulse != gen[i] : x->pulse_one > 0) {
                if (!x->manual)
                    x->pulse_one = 0;
                break;
            }
        }
        if (i < count) {
            r = (int)i;
            break;
        }
        if (me != NULL && me->terminate && me->has_jb)
            break;
        if (timeout_ms == 0)
            break;
        if (timeout_ms == 0xffffffffu)
            SDL_WaitCondition(g_cv, g_mx);
        else {
            Uint64 now = SDL_GetTicksNS();

            if (now >= end)
                break;
            SDL_WaitConditionTimeout(g_cv, g_mx, (Sint32)((end - now + 999999) / 1000000));
        }
    }
    for (i = 0; i < count; i++) {
        o[i]->nwait--;
        if (o[i]->nwait == 0)
            o[i]->pulse_one = 0;                /* a pulse nobody took is lost, as on Windows (R03 review 1) */
    }
    SDL_UnlockMutex(g_mx);
    if (r < 0)
        checkpoint(me);                         /* terminated while waiting: leaves here */
    return r;
}
