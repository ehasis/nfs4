/* seg182: DirectDraw YUY2 video overlay (init, per-frame blit/overlay update, release). */
#include "nfs4.h"
#include <string.h>

/* named locally (the globals TSV entries have no type, so no generated macro) */

typedef int (__stdcall *ClientToScreen_fn)(int, void *);

/* COM call helpers: vtable slot at byte offset `off` of object `obj` */
#define VTSLOT(obj, off) (*(void **)(*(char **)(obj) + (off)))
typedef int (__stdcall *com_getcaps_fn)(void *, void *, void *);
typedef int (__stdcall *com_create_fn)(void *, void *, void **, void *);
typedef int (__stdcall *com_this_fn)(void *);
typedef int (__stdcall *com_this1_fn)(void *, void *);
typedef int (__stdcall *com_lock_fn)(void *, void *, void *, int, int);
typedef int (__stdcall *com_blt_fn)(void *, void *, void *, void *, int, int);
typedef int (__stdcall *com_slot74_fn)(void *, int, void *);
typedef int (__stdcall *com_overlay_fn)(void *, void *, void *, void *, int, void *);

#define HR_SURFACELOST  ((int)0x887601c2)
#define HR_STILLDRAWING ((int)0x8876024b)
#define HR_LOCKED       ((int)0x8876021c)

/* Blits one decoded YUY2 frame onto the overlay surface and presents it (blt or overlay update); any
   unexpected DirectDraw error switches to software mode (2). */
/* 0x544af0 */
void ddovl_blit_frame(unsigned int *frame)
{
    /* R03 T10: no DirectDraw in the SDL build (ddraw_get_object is NULL): the software mode */
    (void)frame;
    g_ddovl_mode = 2;
}

/* Stores the destination rect and picks the mode from the DirectDraw caps (overlay > blt > software). */
/* 0x544ed0 */
void ddovl_init(int x, int y, int width, int height, int doubled, int skip_caps_check)
{

    ddovl_release_surface();
    g_ddo_vidcnt = 0;
    g_ddo_createcnt = 0;
    g_ddo_x = x;
    g_ddo_y = y;
    g_ddo_width = width;
    g_ddo_height = height;
    g_ddo_doubled = doubled;
    g_ddovl_mode = 2;
    (void)skip_caps_check;                      /* R03 T10: no DirectDraw caps: the software mode */
}

/* Per frame: overlay/blt path unless in software mode, which draws through yuv_blit_frame. */
/* 0x544fc0 */
void ddovl_present_frame(unsigned int *frame)
{
    if (g_ddovl_mode != 2)
        ddovl_blit_frame(frame);
    if (g_ddovl_mode == 2) {
        gfx_set_surface_a();
        yuv_blit_frame(g_ddo_x, g_ddo_y, frame, g_ddo_width, g_ddo_height, g_ddo_doubled);
        gfx_reset_surface();
    }
}

/* Releases the overlay surface if it belongs to the current DirectDraw object. */
/* 0x545020 */
void ddovl_release_surface(void)
{
    if (ddraw_get_create_count() == g_ddo_createcnt && g_ddovl_surface != 0) {
        ((com_this_fn)VTSLOT(g_ddovl_surface, 0x8))(g_ddovl_surface);   /* IUnknown::Release */
        g_ddovl_surface = 0;
    }
}

/* 0x545050 */
int ddovl_get_mode(void)
{
    return g_ddovl_mode;
}

/* Not recompiled: prof_find_free_slot (0x545060) is the body half of a function that starts at 0x54505a
   (push ebx..ebp prologue not covered by any name), prof_enter/prof_leave_log/prof_log_root use rdtsc and the
   game fwprintf with log files, and prof_find_unused_log_name/prof_store_time_fields are Ghidra fragments
   without prologue (they read the caller ebp frame). */
