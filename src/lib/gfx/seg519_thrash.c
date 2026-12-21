/* seg519: THRASH display size and window surface descriptor (the vidwind record at 0x5c4470). */
#include "nfs4.h"

typedef unsigned int *(__stdcall *lockwindow_fn)(void);
typedef void (__stdcall *unlockwindow_fn)(unsigned int *);
#define THRASH_LOCKWINDOW   ((lockwindow_fn)p_THRASH_lockwindow)
#define THRASH_UNLOCKWINDOW ((unlockwindow_fn)p_THRASH_unlockwindow)


/* the window record filled by thrash_lock_window_surface (fields of a vidwind, base 0x5c4470) */
#define VW(off, type)  (*(type *)((char *)NFS4_BLK(g_vidwnd_main) + (off)))
#define VWP(off, type) (*(type *)PSLOT_DATA((char *)NFS4_BLK(g_vidwnd_main) + (off)))  /* a pointer word (ptr64) */

/* remember the display size (0 = 640x480x16); when no display is open yet, also set up the row table pool */
/* 0x580780 */
void thrash_set_display_size(int w, int h, int bpp)
{
    if (w == 0)
        w = 0x280;
    if (h == 0)
        h = 0x1e0;
    if (bpp == 0)
        bpp = 0x10;
    g_default_bpp = bpp;
    g_disp_w = w;
    g_view_w = w - g_clip_x;
    g_disp_h = h;
    g_view_h = h - g_clip_y;
    if (g_vid_state != 0)
        return;
    rowtbl_init();
}

/* lock the driver window and describe it as a video window record (0x5c4470) with row/column tables */
/* 0x5807e0 */
void thrash_lock_window_surface(void)
{
    unsigned int *lk;
    unsigned int pitch;

    lk = THRASH_LOCKWINDOW();
    (*(void * *)&g_locked_desc) = lk;
    (*(void * *)&g_locked_surf) = NULL;
    VW(0x28, unsigned int) = lk[1];
    VW(0x04, int) = g_disp_w;
    VW(0x08, int) = g_disp_h;
    VW(0x14, int) = g_disp_w;
    VW(0x18, int) = g_disp_h;
    VW(0x00, unsigned int) = 0x57494e44;             /* 'WIND' */
    VW(0x1c, unsigned char) = (unsigned char)g_default_bpp;
    VW(0x0c, int) = 0;
    VW(0x10, int) = 0;
    VW(0x1e, unsigned char) = 1;
    VWP(0x20, void *) = *(void **)PSLOT(ThLock, lk, 0x0);   /* the buffer (ThLock, D35) */
    VW(0x1d, unsigned char) = (unsigned char)img_format_for_bpp(g_default_bpp);
    VWP(0x34, void *) = NULL;                        /* DirectDraw surface (pointer) */
    pitch = VW(0x28, unsigned int);
    VWP(0x2c, int *) = rowtbl_alloc(0, pitch, 0, g_disp_h);
    VWP(0x30, int *) = rowtbl_alloc(0, g_default_bpp, 3, g_disp_w);
}

/* unlock the driver window and free the tables that thrash_lock_window_surface built */
/* 0x5808b0 */
void thrash_unlock_window_surface(void)
{
    unsigned int *desc = (*(void * *)&g_locked_desc);

    if (desc == NULL)
        return;
    THRASH_UNLOCKWINDOW(desc);
    (*(void * *)&g_locked_desc) = NULL;
    rowtbl_release(VWP(0x2c, int *));
    rowtbl_release(VWP(0x30, int *));
}
