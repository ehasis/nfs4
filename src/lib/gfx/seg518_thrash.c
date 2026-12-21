/* seg518: THRASH start-up/shut-down glue of the platform library (init, shutdown callbacks), COM interface slot,
   lock toggle and output message helpers. */
#include "nfs4.h"
#include "sdl_plat.h"
#include <wchar.h>

typedef int (__stdcall *iat1_fn)(int);

typedef int (__stdcall *setstate_fn)(int, intptr_t);   /* the value is pointer-sized (THRASH_setstate) */
typedef int (__stdcall *init_fn)(void);
typedef void (__stdcall *restore_fn)(void);
#define THRASH_SETSTATE ((setstate_fn)p_THRASH_setstate)
#define THRASH_INIT     ((init_fn)p_THRASH_init)
#define THRASH_RESTORE  ((restore_fn)p_THRASH_restore)

/* COM calls: vtable slot 0 = QueryInterface(this, iid, out), slot 2 = Release(this) */
typedef int (__stdcall *com_query_fn)(int *, void *, void *);
typedef int (__stdcall *com_release_fn)(int *);
#define COM_VTABLE(o) (*(void ***)(o))

typedef void (*mode2_fn)(void);

/* timer callback registered by thrash_init: asks the driver for state 0x25, always returns 0 */
/* 0x5804a0 */
int thrash_cb_query_state_0x25(void)
{
    THRASH_SETSTATE(0x25, 0);
    return 0;
}

/* run the timer callbacks (timer_dispatch(0)) */
/* 0x5804b0 */
int plat_call_timer_dispatch(void)
{
    return timer_dispatch(0);
}

/* NULL: release the held COM object and forget it; else QueryInterface obj for IID 0x5c9690 into the
   slot 0x9ed650. Both paths count one event in 0x9edac0 (the query only when it succeeded). */
/* 0x5804c0 */
void __stdcall plat_com_set_interface(int *obj)
{
    if (obj != NULL) {
        if (((com_query_fn)COM_VTABLE(obj)[0])(obj, (void *)&DAT_005c9690, PSLOT_DATA(NFS4_BLK(g_com_obj))) == 0)
            g_com_count++;
        return;
    }
    ((com_release_fn)COM_VTABLE((*(int * *)PSLOT_DATA(NFS4_BLK(g_com_obj))))[2])((*(int * *)PSLOT_DATA(NFS4_BLK(g_com_obj))));
    {
        int count = g_com_count;
        (*(int * *)PSLOT_DATA(NFS4_BLK(g_com_obj))) = NULL;
        g_com_count = count + 1;
    }
}

/* enter (nonzero) or leave the graphics critical section and remember the state */
/* 0x580510 */
void __stdcall plat_lock_toggle(int enter)
{
    if (enter) {
        CS_ENTER_IAT(g_thread_create_cs);
        g_lock_flag = enter;
        return;
    }
    CS_LEAVE_IAT(g_thread_create_cs);
    g_lock_flag = enter;
}

/* report a message: 0 = fatal error, 2 = printf to the console, 3 = debugger output, 1 and others ignored */
/* 0x580560 */
void __stdcall plat_output_message(int mode, char *msg)
{
    switch ((unsigned int)mode) {
    case 0:
        fatal_error(msg);
        break;
    case 2:
        printf(msg);                            /* 0x565970, the game's printf (FID named it wprintf) */
        break;
    case 3:
        sdly_debug_output(msg);                 /* spec R03 T09: to nfs4_sdl.log */
        break;
    default:
        break;
    }
}

/* call the handler (if any) for mode 2 */
/* 0x5805a0 */
void __stdcall plat_call_mode2_handler(unsigned int mode, int unused)
{
    if (mode == 2 && (*(mode2_fn *)&g_mode2_handler) != NULL)
        (*(mode2_fn *)&g_mode2_handler)();
}

/* exit hook set by thrash_init: full shutdown, then forget the hook. fatal_error takes the value of g_abort_cb2 as a
   critical section to leave when not null: the original leaves EAX from thrash_shutdown_ex (always 0), so none is
   left (spec A10) */
/* 0x5805d0 */
void *thrash_shutdown_cb(void)
{
    int r = thrash_shutdown_ex(1);

    g_abort_cb2 = NULL;
    return (void *)(intptr_t)r;
}

/* shutdown including the window (falls into thrash_shutdown_ex with teardown = 1 in the original) */
/* 0x5805f0 */
int thrash_shutdown(void)
{
    return thrash_shutdown_ex(1);
}

/* stop the driver: unregister the state callback, restore the video mode, optionally tear the window down.
   Always returns 0. (The original code of thrash_init sits in the middle of this function.) */
/* 0x580600 */
int thrash_shutdown_ex(int teardown_window)
{
    if (g_thrash_running != 0) {
        if (THRASH_SETSTATE(0x25, 0) != 0)
            timer_unregister(thrash_cb_query_state_0x25);
        THRASH_RESTORE();
        if (teardown_window != 0)
            win_shutdown();
        g_thrash_running = 0;
    }
    return 0;
}

/* create the window (unless there is one) and start the driver; returns the running flag (1 = ok) */
/* 0x580620 */
int thrash_init(int arg)
{
    int ok = 1;

    if (g_disp_w == 0)
        g_disp_w = 0x280;
    if (g_disp_h == 0)
        g_disp_h = 0x1e0;
    if (g_thrash_running == 0) {
        if (g_thread_create_cs == NULL)
            g_thread_create_cs = cs_create();
        if (g_hwnd == 0) {
            ok = (arg == 0) ? 1 : 0;
            ok = win_init(g_disp_w, g_disp_h, ok) != NULL;   /* the HWND, or 1 on a re-centre: only tested */
        }
        if (ok != 0) {
            THRASH_SETSTATE(0x12, arg);
            THRASH_SETSTATE(0x19, (intptr_t)win_get_hwnd());
            THRASH_SETSTATE(0x13, (intptr_t)&DAT_005c8e58);
            if (THRASH_INIT() == 0) {
                win_shutdown();
                return g_thrash_running;
            }
            if (THRASH_SETSTATE(0x25, 0) != 0)
                timer_register(thrash_cb_query_state_0x25, 1, 1);
            if (g_exit_registered == 0) {
                plat_register_exit_handler((void *)(uintptr_t)thrash_shutdown);
                g_exit_registered = 1;
            }
            g_abort_cb2 = (void *)(uintptr_t)thrash_shutdown_cb;
            g_thrash_running = 1;
            return g_thrash_running;
        }
    }
    return g_thrash_running;
}
