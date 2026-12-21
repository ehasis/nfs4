/* seg431: THRASH window surfaces used by the screen module: lock/unlock, page flip, video window setup. */
#include "nfs4.h"

typedef void (__stdcall *window_fn)(int);
typedef unsigned int *(__stdcall *lockwindow_fn)(void);
typedef void (__stdcall *unlockwindow_fn)(unsigned int *);
typedef void (__stdcall *void_fn)(void);
#define THRASH_WINDOW       ((window_fn)p_THRASH_window)
#define THRASH_LOCKWINDOW   ((lockwindow_fn)p_THRASH_lockwindow)
#define THRASH_UNLOCKWINDOW ((unlockwindow_fn)p_THRASH_unlockwindow)
#define THRASH_PAGEFLIP     ((void_fn)p_THRASH_pageflip)

#define g_ddraw_ctx     ((int *)&g_com_obj)

#define SB(s, off) (*(unsigned char *)((char *)(s) + (off)))
#define SI(s, off) (*(unsigned int *)((char *)(s) + (off)))
/* pointer of a video window record (+0x20 base, +0x2c/+0x30 row/column tables, +0x34 DirectDraw surface): the head
   of a SoftSurf or a static record of the data block, by PSLOT (spec R09b) */
#define SP(s, off) (*(void **)PSLOT(SoftSurf, s, off))
/* the buffer of the driver's lock record (ThLock, spec R09b D35: pixels at +0 by PSLOT, the int fields pitch/fmt/w/h
   at their i686 offsets +4..+0x10 on both targets) */
#define LK_PIXELS(lk) (*(void **)PSLOT(ThLock, lk, 0x0))

/* lock window `win` of the THRASH driver and take its buffer pointer/pitch into surf (+0x20, +0x28) */
/* 0x574000 */
int screen_lock_window(unsigned int *surf, int win)
{
    unsigned int *lk;

    THRASH_WINDOW(win);
    lk = THRASH_LOCKWINDOW();
    g_locked_desc = lk;
    if (lk == NULL)
        return 0;
    SP(surf, 0x20) = LK_PIXELS(lk);
    g_locked_surf = surf;
    SI(surf, 0x28) = lk[1];
    return 1;
}

/* undo screen_lock_window / thrash_lock_window_surface and deselect the window */
/* 0x574040 */
void screen_unlock_window(void)
{
    if (g_locked_surf == NULL) {
        if (g_locked_desc != NULL)
            thrash_unlock_window_surface();
    } else {
        unsigned int *desc = g_locked_desc;
        THRASH_UNLOCKWINDOW(desc);
        g_locked_desc = NULL;
        g_locked_surf = NULL;
    }
    THRASH_WINDOW(0);
}

/* unlock whatever is locked (DirectDraw too) and lock `surf` instead (surface id byte at +0x1e:
   0 or 0xff = DirectDraw surface, else a THRASH window). The name says release, the code locks. */
/* 0x574090 */
int screen_release_surface(unsigned int *surf)
{
    unsigned char id;
    int *dd;

    if (g_locked_desc != NULL)
        screen_unlock_window();
    if (g_ddraw_locked != 0)
        ddraw_unlock_surface(g_ddraw_ctx);
    if (surf != NULL) {
        id = SB(surf, 0x1e);
        if (id == 0 || id == 0xff) {
            dd = (int *)SP(surf, 0x34);
            if (dd != NULL)
                return ddraw_lock_surface(g_ddraw_ctx, dd, (int *)surf);
        } else {
            return screen_lock_window(surf, id);
        }
    }
    return 1;
}

/* unlock the window and flip the pages */
/* 0x574100 */
void screen_unlock_and_flip(void)
{
    screen_unlock_window();
    THRASH_PAGEFLIP();
}

/* fill the video window record `surf` for window `win` (0xff = DirectDraw surface `a`, 1/2 = THRASH window) */
/* 0x574140 */
void screen_init_surface_from_window(int win, int *a, unsigned int *surf)
{
    int width, height, bpp, pitch;
    void *base;
    unsigned int *lk;
    unsigned int step;

    if (win == 0xff) {
        ddraw_get_surface_desc(a, &width, &height, &bpp, &pitch, &base);
        vidwnd_init(surf, width, height, pitch, bpp, base, a);
        return;
    }
    if (win == 0)
        return;
    THRASH_WINDOW(win);
    lk = THRASH_LOCKWINDOW();
    if (lk != NULL) {
        SP(surf, 0x20) = LK_PIXELS(lk);
        surf[10] = lk[1];
        surf[1] = lk[3];
        surf[2] = lk[4];
        switch (lk[2]) {                     /* pixel format code -> bits per pixel */
        case 2:
            SB(surf, 0x1c) = 8;
            break;
        case 3:
        case 11:
            SB(surf, 0x1c) = 0xf;
            break;
        case 4:
            SB(surf, 0x1c) = 0x10;
            break;
        case 5:
            SB(surf, 0x1c) = 0x18;
            break;
        case 6:
            SB(surf, 0x1c) = 0x20;
            break;
        default:
            SB(surf, 0x1c) = 0x10;
        }
        THRASH_UNLOCKWINDOW(lk);
    }
    THRASH_WINDOW(0);
    step = SB(surf, 0x1c);
    if (step == 0xf)
        step = 0x10;
    surf[0] = 0x57494e44;                    /* 'WIND' */
    surf[3] = 0;
    surf[4] = 0;
    surf[5] = surf[1];
    surf[6] = surf[2];
    SB(surf, 0x1e) = (unsigned char)win;
    SB(surf, 0x1d) = (unsigned char)img_format_for_bpp(SB(surf, 0x1c));
    SP(surf, 0x34) = a;
    SP(surf, 0x2c) = rowtbl_alloc(0, surf[10], 0, surf[2]);
    SP(surf, 0x30) = rowtbl_alloc(0, step, 3, surf[1]);
}
