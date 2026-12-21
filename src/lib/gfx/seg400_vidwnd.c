/* seg400: video window ("vidwnd") buffers: create/destroy, set buffer, DirectDraw page lock. Window record
   (0x38 bytes): +0 'WIND', +4/+8 size, +0xc/+0x10/+0x14/+0x18 clip rect, +0x1c bpp, +0x1d image format,
   +0x1e id, +0x20 base, +0x28 pitch, +0x2c row table, +0x30 column table, +0x34 DirectDraw surface. */
#include "nfs4.h"

#define WI(w, off)   (*(int *)((char *)(w) + (off)))
#define WB(w, off)   (*(unsigned char *)((char *)(w) + (off)))
/* pointer words of the record: +0x20 base, +0x34 DirectDraw surface (WP); +0x2c/+0x30 row/column tables (WT). The
   record is the head of a SoftSurf (symbols/types/ptr64.tsv), or one of the static records of the data block
   (g_vidwnd_main, g_vidwnd_static_a/b): PSLOT looks where it is (spec R09b) */
#define WP(w, off)   (*(void **)PSLOT(SoftSurf, w, off))
#define WT(w, off)   (*(int **)PSLOT(SoftSurf, w, off))
#define g_ddraw_ctx     ((int *)&g_com_obj)
#define s_VIDWIND       ((char *)&DAT_005aaa7c)

/* fill a window record: size, clip rect = size, bpp (0 = display bpp, else 8), row and column tables */
/* 0x56a940 */
void vidwnd_init(unsigned int *win, int width, int height, int pitch, int bpp, void *base, void *handle)
{
    int colstep;

    if (bpp == 0)
        bpp = g_default_bpp;
    if (bpp == 0)
        bpp = 8;
    colstep = (bpp + 1) & ~1;
    memclear(win, 0x38);
    win[0] = 0x57494e44;              /* 'WIND' */
    WB(win, 0x1e) = 0xff;
    WI(win, 0x28) = pitch;
    WI(win, 0x04) = width;
    WI(win, 0x08) = height;
    WI(win, 0x14) = width;
    WI(win, 0x18) = height;
    WB(win, 0x1c) = (unsigned char)bpp;
    WB(win, 0x1d) = (unsigned char)img_format_for_bpp(bpp);
    WP(win, 0x20) = base;
    WP(win, 0x34) = handle;
    WT(win, 0x2c) = rowtbl_alloc(0, pitch, 0, height);
    WT(win, 0x30) = rowtbl_alloc(0, colstep, 3, width);
}

/* allocate (or take a static) window record for a buffer up to 2400x1600 and initialise it; NULL when too big */
/* 0x56a9e0 */
short *vidwnd_create(int width, int height, int pitch, int bpp, unsigned int alloc_flags, void *base, void *handle)
{
    unsigned int *win;

    if (width < 0 || width > 0x960 || height < 0 || height > 0x640)
        return NULL;
    if (alloc_flags == 0xffffffff)
        win = (&g_vidwnd_static_a);
    else if (alloc_flags == 0xfffffffe)
        win = (&g_vidwnd_static_b);
    else {
        win = mem_alloc(s_VIDWIND, PSIZE(SoftSurf), alloc_flags);
        if (win == NULL)
            return NULL;
    }
    vidwnd_init(win, width, height, pitch, bpp, base, handle);
    return (short *)win;
}

/* point a window (NULL = current) at a new buffer; rebuild the row table when the pitch changed, then clamp
   the clip rect to the window size */
/* 0x56aa90 */
void vidwnd_set_buffer(unsigned int *win, int pitch, void *base)
{
    int *tbl;

    if (win == NULL)
        win = (&g_vidwnd_main);
    WP(win, 0x20) = base;
    if (pitch != WI(win, 0x28)) {
        tbl = WT(win, 0x2c);
        if (tbl != NULL)
            rowtbl_release(tbl);
        WI(win, 0x28) = pitch;
        WT(win, 0x2c) = rowtbl_alloc(0, pitch, 0, WI(win, 0x08));
    }
    if (WI(win, 0x04) < WI(win, 0x0c))
        WI(win, 0x0c) = WI(win, 0x04);
    if (WI(win, 0x08) < WI(win, 0x10))
        WI(win, 0x10) = WI(win, 0x08);
    if (WI(win, 0x14) > WI(win, 0x04)) {
        WI(win, 0x14) = WI(win, 0x04);
    } else if (WI(win, 0x14) < WI(win, 0x0c)) {
        WI(win, 0x14) = WI(win, 0x0c);
    }
    if (WI(win, 0x18) > WI(win, 0x08)) {
        WI(win, 0x18) = WI(win, 0x08);
        return;
    }
    if (WI(win, 0x18) < WI(win, 0x10))
        WI(win, 0x18) = WI(win, 0x10);
}

/* free the row/column tables and the record (the two static records are only cleaned) */
/* 0x56ab20 */
void vidwnd_destroy(unsigned int *win)
{
    if (WT(win, 0x2c) != 0) {
        rowtbl_release(WT(win, 0x2c));
        WT(win, 0x2c) = 0;
    }
    if (WT(win, 0x30) != 0) {
        rowtbl_release(WT(win, 0x30));
        WT(win, 0x30) = 0;
    }
    if (win == (&g_vidwnd_static_a) || win == (&g_vidwnd_static_b))
        return;
    mem_free(win);
}

/* PageLock the DirectDraw surface of the window (if any) */
/* 0x56ab70 */
void vidwnd_page_lock(void *win)
{
    int *surf = *(int **)PSLOT(SoftSurf, win, 0x34);

    if (surf == NULL)
        return;
    ddraw_surface_call_0x94(surf);
}

/* PageUnlock the DirectDraw surface of the window (if any) */
/* 0x56ab90 */
void vidwnd_page_unlock(void *win)
{
    int *surf = *(int **)PSLOT(SoftSurf, win, 0x34);

    if (surf == NULL)
        return;
    ddraw_surface_call_0x98(surf);
}

/* create a DirectDraw surface (width x height, extra flags `surf_flags`) and wrap it in a window record
   (alloc_flags as in vidwnd_create); the surface is released again when the record can't be made */
/* 0x56abb0 */
short *vidwnd_create_from_surface(int width, int height, int unused, unsigned int alloc_flags, unsigned int surf_flags)
{
    int *surf;
    short *win = NULL;
    int sw, sh, bpp, pitch;
    void *base;

    surf = ddraw_create_surface(g_ddraw_ctx, width, height, unused, 0, 0, surf_flags, 0);
    if (surf != NULL) {
        ddraw_get_surface_desc(surf, &sw, &sh, &bpp, &pitch, &base);
        win = vidwnd_create(sw, sh, pitch, bpp, alloc_flags, base, surf);
        if (win == NULL) {
            ddraw_release_surface(g_ddraw_ctx, surf);
            return NULL;
        }
    }
    return win;
}
