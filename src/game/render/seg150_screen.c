/* seg150: screen / view-rect module (screen_*): border quads, video mode table, view rects, clip rects. */
#include "nfs4.h"
#include <string.h>

/* screen bounds (0x8539f0: x, y, w, h) and current clip rect (0x853a00: x, y, w, h) */
/* view rect pairs: int[8] = rect (x,y,w,h) + clip rect (x,y,w,h); the last one is the screen */
#define VR_MAIN       ((int *)&DAT_00853a10)
#define VR_TOP        ((int *)&DAT_00853a30)
#define VR_BOTTOM     ((int *)&DAT_00853a50)
#define VR_MIRROR     ((int *)&DAT_00853a70)
#define VR_TOP2       ((int *)&DAT_00853ab0)
#define VR_BOTTOM2    ((int *)&DAT_00853ad0)
#define VR_SCREEN     ((int *)&DAT_008539d0)

/* THRASH video mode table as seen from p_THRASH_about() */
typedef struct VidMode {
    int w, h, bpp, r3, flags, minbuf, maxbuf, r7, r8, r9;
} VidMode;
/* the driver's about record (ThAbout, spec R09b D35): the int fields keep their i686 offsets on both targets, the
   pointer to the modes (+0x40) is read by PSLOT */
typedef struct VidInfo {
    char pad[0x3c];
    int nmodes;
} VidInfo;
#define VI_MODES(info) (*(VidMode **)PSLOT(ThAbout, info, 0x40))

typedef VidInfo *(__stdcall *about_fn)(void);
typedef void (__stdcall *clip_fn)(int, int, int, int);
typedef void (__stdcall *quadmesh_fn)(int, void *, void *);
typedef void (__stdcall *void_fn)(void);
typedef void (__stdcall *win_fn)(int);
typedef int (__stdcall *setmode_fn)(int, int, int);
typedef void (__stdcall *setstate_fn)(int, intptr_t);   /* the value is pointer-sized (THRASH_setstate) */
typedef void (*enum_cb)(int, int, int, int, int);

/* file name part of the source path, for fatal_error ("screen.c") */

/* fills the 12-vertex border quad table (x,y of each vertex) from the screen bounds and the view rect */
/* 0x519550 */
void screen_update_border_quads(void)
{
    int bx = g_bx, by = g_by, bw = g_bw, bh = g_bh;
    int vx, vy, vx2, vy2;
    float *q = (&DAT_005befa8);

    if (g_conntype == 1) {
        vx = g_a40;
        vy = by;
        vx2 = g_a48 + vx;
        vy2 = bh;
    } else {
        vx = g_a20;
        vy = g_a24;
        vx2 = g_a28 + vx;
        vy2 = g_a2c + vy;
    }
    q[0 * 8] = (float)bx;   q[0 * 8 + 1] = (float)by;
    q[1 * 8] = (float)vx;   q[1 * 8 + 1] = (float)by;
    q[2 * 8] = (float)vx2;  q[2 * 8 + 1] = (float)by;
    q[3 * 8] = (float)bw;   q[3 * 8 + 1] = (float)by;
    q[4 * 8] = (float)vx;   q[4 * 8 + 1] = (float)vy;
    q[5 * 8] = (float)vx2;  q[5 * 8 + 1] = (float)vy;
    q[6 * 8] = (float)vx;   q[6 * 8 + 1] = (float)vy2;
    q[7 * 8] = (float)vx2;  q[7 * 8 + 1] = (float)vy2;
    q[8 * 8] = (float)bx;   q[8 * 8 + 1] = (float)bh;
    q[9 * 8] = (float)vx;   q[9 * 8 + 1] = (float)bh;
    q[10 * 8] = (float)vx2; q[10 * 8 + 1] = (float)bh;
    q[11 * 8] = (float)bw;  q[11 * 8 + 1] = (float)bh;
}

/* x = y = 0; w/h of video mode 'mode' from the THRASH table, 640x480 if mode is past the table */
/* 0x519740 */
void screen_get_mode_size(int mode, int *x, int *y, int *w, int *h)
{
    VidInfo *info = ((about_fn)p_THRASH_about)();

    *x = 0;
    *y = 0;
    if (mode > info->nmodes) {
        *w = 0x280;
        *h = 0x1e0;
    } else {
        *w = VI_MODES(info)[mode].w;
        *h = VI_MODES(info)[mode].h;
    }
}

/* widescreen: shrinks the main view rect height by g_letterbox/128 of 8/16 of its width and re-centres it */
/* 0x5197d0 */
void screen_update_letterbox(void)
{
    int x, y, w, h, t, off;

    if (g_frame_tick <= 0x80 && g_fov_wide != 0 && g_conntype != 1) {
        screen_rect_get(VR_MAIN, &x, &y, &w, &h);
        t = (w * 8) / 16;
        t = (t * g_frame_tick) / 128;
        off = (h - t) / 2;
        screen_rect_set_clip(VR_MAIN, x, off, w, t);
        screen_update_border_quads();
    }
}

/* computes the main / split / mirror view rects (and their clip rects) from the video mode size */
/* 0x519890 */
void screen_setup_view_rects(void)
{
    int x, y, w, h, lh, off;
    float *hr;
    int hx0, hy0, hx1, hy1;

    screen_get_mode_size(DAT_005bef98, &x, &y, &w, &h);
    if (g_fov_wide == 0 || g_conntype == 1) {
        screen_rect_set(VR_MAIN, x, y, w, h);
        screen_rect_set_clip(VR_MAIN, x, y, w, h);
    } else {
        lh = (w * 8) / 16;
        off = (h - lh) / 2;
        screen_rect_set_clip(VR_MAIN, x, off, w, lh);
        screen_rect_set(VR_MAIN, x, -off / 2, w, h);
    }
    g_stepcnt = g_buffers + 2;
    screen_rect_set(VR_TOP, x, y - h / 4, w, h);
    screen_rect_set_clip(VR_TOP, x, y, w, h / 2);
    screen_rect_set(VR_BOTTOM, x, h / 4 + y, w, h);
    screen_rect_set_clip(VR_BOTTOM, x, y + h / 2, w, h / 2);
    screen_rect_set(VR_TOP2, x, y - h / 4, w, h);
    screen_rect_set_clip(VR_TOP2, x, y, w, h / 2);
    screen_rect_set(VR_BOTTOM2, x, y + h / 4, w, h);
    screen_rect_set_clip(VR_BOTTOM2, x, h / 2 + y, w, h / 2);

    hr = (float *)hud_get_rect_ptr(4, g_hud_mode);
    hx0 = (int)hr[1];
    hy0 = (int)hr[0];
    hx1 = (int)hr[3];
    hy1 = (int)hr[2];
    screen_rect_set(VR_MIRROR, hx0, hy0 - (h * 5) / 0x3c, (hx1 - hx0) + 1, h / 4);
    screen_rect_set_clip(VR_MIRROR, hx0, hy0, (hx1 - hx0) + 1, (hy1 - hy0) + 1);
    screen_rect_set(VR_SCREEN, 0, 0, 0x280, 0x1e0);
    screen_rect_set_clip(VR_SCREEN, 0, 0, 0x280, 0x1e0);
    screen_update_border_quads();
}

/* draws the border quad mesh through THRASH (when the view does not cover the screen) */
/* 0x519bc0 */
void screen_draw_border_quads(void)
{
    g_stepcnt = g_stepcnt - 1;
    if (g_a28 < g_bw || (g_fov_wide != 0 && g_conntype != 1)) {
        render_setstate(1, 0);
        render_setstate(4, 0);
        if (g_conntype == 1)
            ((quadmesh_fn)p_THRASH_drawquadmesh)(2, (&DAT_005befa8), &DAT_005bf128);
        else
            ((quadmesh_fn)p_THRASH_drawquadmesh)(4, (&DAT_005befa8), &DAT_005bf128);
        render_setstate(4, g_render_mode);
    }
}

/* grows/shrinks the view rects by one step (w/40, or 32 with the render flag), keeping split clip y/h */
/* 0x519c50 */
void screen_step_view_size(int dir)
{
    int step, old_w, s1, s2;
    int *r;

    if ((*(unsigned int *)&g_render_flags) & 1)
        step = 0x20;
    else
        step = g_bw / 0x28;
    if (dir < 0)
        step = -step;
    old_w = g_a28;
    if (g_fov_wide == 0 || g_conntype == 1)
        screen_scale_rect_pair(VR_MAIN, step);
    else
        screen_scale_rect_pair_wide(VR_MAIN, step);
    if (g_conntype == 1) {
        r = VR_TOP;
        s1 = r[5];
        s2 = r[7];
        screen_scale_rect_pair(r, step);
        r[5] = s1;
        r[7] = s2;
        r = VR_BOTTOM;
        s1 = r[5];
        s2 = r[7];
        screen_scale_rect_pair(r, step);
        r[5] = s1;
        r[7] = s2;
    }
    screen_update_border_quads();
    if (old_w > g_a28)
        g_stepcnt = g_buffers + 2;
}

/* widescreen variant: width delta, height delta 3/4 of it for the rect, 8/16 for the clip rect */
/* 0x519d50 */
void screen_scale_rect_pair_wide(int *r, int delta)
{
    int dh = (delta * 3) / 4;
    int dc = (delta * 8) / 16;
    int nw, nh;

    if (delta != 0) {
        nw = r[2] + delta;
        nh = r[3] + dh;
        if (g_bw / 2 <= nw && nw <= g_bw && nh >= 0) {
            r[0] -= delta / 2;
            r[4] -= delta / 2;
            r[1] -= dh / 2;
            r[5] -= dc / 2;
            r[2] += delta;
            r[6] += delta;
            r[3] += dh;
            r[7] += dc;
        }
    }
}

/* grows/shrinks a rect + clip rect by delta width and 3/4 of it in height, within the screen width */
/* 0x519e60 */
void screen_scale_rect_pair(int *r, int delta)
{
    int dh = (delta * 3) / 4;
    int nw, nh;

    if (delta != 0) {
        nw = r[2] + delta;
        nh = r[3] + dh;
        if (g_bw / 2 <= nw && nw <= g_bw && nh >= 0) {
            r[0] -= delta / 2;
            r[4] -= delta / 2;
            r[1] -= dh / 2;
            r[5] -= dh / 2;
            r[2] += delta;
            r[6] += delta;
            r[3] += dh;
            r[7] += dh;
        }
    }
}

/* r[0..3] = x, y, w, h */
/* 0x519f60 */
void screen_rect_set(int *r, int x, int y, int w, int h)
{
    r[0] = x;
    r[1] = y;
    r[2] = w;
    r[3] = h;
}

/* reads r[0..3] */
/* 0x519fa0 */
void screen_rect_get(int *r, int *x, int *y, int *w, int *h)
{
    *x = r[0];
    *y = r[1];
    *w = r[2];
    *h = r[3];
}

/* second rect of the pair: r+0x10..0x1c = x, y, w, h */
/* 0x519ff0 */
void screen_rect_set_clip(void *r, int x, int y, int w, int h)
{
    *(int *)((char *)r + 0x10) = x;
    *(int *)((char *)r + 0x14) = y;
    *(int *)((char *)r + 0x18) = w;
    *(int *)((char *)r + 0x1c) = h;
}

/* 0x51a030 */
void screen_rect_get_clip(void *r, int *x, int *y, int *w, int *h)
{
    *x = *(int *)((char *)r + 0x10);
    *y = *(int *)((char *)r + 0x14);
    *w = *(int *)((char *)r + 0x18);
    *h = *(int *)((char *)r + 0x1c);
}

/* current clip rect globals */
/* 0x51a080 */
void screen_get_clip_rect(int *x, int *y, int *w, int *h)
{
    *x = g_cx;
    *y = g_cy;
    *w = g_cw;
    *h = g_ch;
}

/* sets the screen bounds and the clip rect to the same rectangle */
/* 0x51a0d0 */
void screen_set_bounds(int x, int y, int w, int h)
{
    g_bx = x;
    g_by = y;
    g_bw = w;
    g_bh = h;
    screen_set_clip_rect(x, y, w, h);
}

/* clamps the rect to the screen bounds, stores it as the clip rect and tells THRASH and the clipper */
/* 0x51a120 */
void screen_set_clip_rect(int x, int y, int w, int h)
{
    static const unsigned int k_zfar_bits = 0x3b0355ad;
    float zfar = *(const float *)&k_zfar_bits;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    g_cx = g_bw - 1;
    if (x < g_bw - 1)
        g_cx = x;
    g_cy = g_bh - 1;
    if (y < g_bh - 1)
        g_cy = y;
    g_cw = g_bw - g_cx;
    if (w < g_bw - g_cx)
        g_cw = w;
    g_ch = g_bh - g_cy;
    if (h < g_bh - g_cy)
        g_ch = h;
    ((clip_fn)p_THRASH_clip)(g_cx, g_cy, g_cx + g_cw, g_ch + g_cy);
    clip_set_window((float)g_cx, (float)g_cy, (float)(g_cx + g_cw), (float)(g_cy + g_ch), 1.0f, zfar);
}

/* camera setup from view[0..3], then the clip rect view[4..7] with its top moved down so that the
   bottom stays at the bottom of 'rect' (rect+0x14 + rect+0x1c) */
/* 0x51a230 */
void screen_apply_view_letterbox(int *view, void *rect, int a, int b)
{
    int off = (((int *)rect)[5] + ((int *)rect)[7]) - view[5];

    if (off < 0)
        off = 0;
    camview_setup_projection(view[0], view[1], view[2], view[3], a, b);
    screen_set_clip_rect(view[4], view[5] + off, view[6], view[7] - off);
}

/* 0x51a2c0 */
void screen_apply_view_and_clip(int *view, int a, int b)
{
    camview_setup_projection(view[0], view[1], view[2], view[3], a, b);
    screen_set_clip_rect(view[4], view[5], view[6], view[7]);
}

/* 0x51a320 */
void screen_apply_view(int *view, int a, int b)
{
    camview_setup_projection(view[0], view[1], view[2], view[3], a, b);
}

/* 0x51a360 */
void screen_set_clip_from_rect(void *r)
{
    screen_set_clip_rect(*(int *)((char *)r + 0x10), *(int *)((char *)r + 0x14), *(int *)((char *)r + 0x18),
                         *(int *)((char *)r + 0x1c));
}

/* calls cb(index, w, h, bpp, high_buffering) for every usable 4:3 video mode */
/* 0x51a390 */
void screen_enum_video_modes(void *cb)
{
    int no32 = (*(unsigned int *)&g_render_flags) & 1;
    VidInfo *info = ((about_fn)p_THRASH_about)();
    int i, w, h, bpp, minbuf;
    unsigned int flags;

    for (i = 1; i <= info->nmodes; i++) {
        minbuf = VI_MODES(info)[i].minbuf;
        w = VI_MODES(info)[i].w;
        h = VI_MODES(info)[i].h;
        bpp = VI_MODES(info)[i].bpp;
        flags = VI_MODES(info)[i].flags;
        if (g_buffers + 2 <= minbuf && w * 3 == h << 2
            && (bpp == 0xf || bpp == 0x10 || (bpp == 0x20 && no32 == 0))
            && (flags & 1) != 0 && (flags & 2) == 0
            && w * h * 2 <= g_vmem / (g_buffers + 2))
            ((enum_cb)cb)(i, w, h, bpp, g_buffers + 2 <= VI_MODES(info)[i].maxbuf);
    }
}

/* index of the 4:3 mode whose width is closest to 'width' (first one on ties); fatal error if none */
/* 0x51a530 */
int screen_find_video_mode(int width, int bpp)
{
    int best = 0, bestd = 0, i, w, d;
    int use32 = (bpp == 0x20 && ((*(unsigned int *)&g_render_flags) & 1) == 0);
    VidInfo *info = ((about_fn)p_THRASH_about)();
    VidMode *m;

    for (i = 1; i <= info->nmodes; i++) {
        m = &VI_MODES(info)[i];
        w = m->w;
        if (g_buffers + 2 <= m->minbuf && w * 3 == m->h << 2
            && (((m->bpp == 0xf || m->bpp == 0x10) && !use32) || (m->bpp == 0x20 && use32))
            && (m->flags & 1) != 0 && (m->flags & 2) == 0) {
            d = w - width;
            if (!(d > 0))
                d = -d;
            if (best == 0 || d < bestd) {
                best = i;
                bestd = d;
            }
        }
    }
    if (best == 0) {
        fatal_error(&DAT_0059eb02, 5, (strrchr(&DAT_0059eac6, 0x5c) ? strrchr(&DAT_0059eada, 0x5c) + 1 : &DAT_0059eaee), 0x233);
        best = 1;
    }
    return best;
}

/* switches the THRASH video mode (retrying 10 times), refreshes the mode copy, bounds and screen */
/* 0x51a710 */
void screen_set_video_mode(int mode)
{
    VidInfo *info = ((about_fn)p_THRASH_about)();
    int sel = mode;
    int bufs, hi, tries, nmodes;

    if (sel < 1)
        sel = 1;
    if (sel == g_mode_cur) {
        (*(VidMode *)&g_surf_w) = VI_MODES(info)[sel];
        screen_set_bounds(0, 0, g_surf_w, g_surf_h);
        memcpy(&g_screen_rect, &g_bx, 0x20);
        return;
    }
    nmodes = info->nmodes;
    if (sel >= 1 && sel <= nmodes) {
        bufs = g_buffers + 2;
        if (VI_MODES(info)[sel].minbuf <= bufs)
            bufs = VI_MODES(info)[sel].minbuf;
        hi = VI_MODES(info)[sel].maxbuf >= bufs;
        ((void_fn)p_THRASH_flushwindow)();
        ((void_fn)p_THRASH_pageflip)();
        ((win_fn)p_THRASH_window)(2);
        render_setstate(3, -0x1000000);
        ((void_fn)p_THRASH_clearwindow)();
        ((void_fn)p_THRASH_pageflip)();
        ((void_fn)p_THRASH_clearwindow)();
        ((void_fn)p_THRASH_pageflip)();
        if (((setmode_fn)p_THRASH_setvideomode)(sel, bufs, hi) == 0) {
            tries = 1;
            while (((setmode_fn)p_THRASH_setvideomode)(sel, bufs, hi) == 0) {
                tries++;
                if (tries > 10)
                    fatal_error(&DAT_0059eb4d, 0x23, (strrchr(&DAT_0059eb11, 0x5c) ? strrchr(&DAT_0059eb25, 0x5c) + 1 : &DAT_0059eb39), 0x274);
            }
        }
        (*(VidMode *)&g_surf_w) = VI_MODES(info)[sel];
        g_mode_cur = sel;
        g_gfx_zbuf = hi != 0;
        render_setstate(4, hi != 0);
        screen_set_bounds(0, 0, g_surf_w, g_surf_h);
        memcpy(&g_screen_rect, &g_bx, 0x20);
        ((setstate_fn)p_THRASH_setstate)(0x15, 4);
        ((win_fn)p_THRASH_window)(2);
        render_setstate(3, -0x1000000);
        ((void_fn)p_THRASH_clearwindow)();
        ((void_fn)p_THRASH_pageflip)();
        ((void_fn)p_THRASH_clearwindow)();
        ((void_fn)p_THRASH_pageflip)();
    }
    ((setstate_fn)p_THRASH_setstate)(0x2e, g_state_2e);
}
