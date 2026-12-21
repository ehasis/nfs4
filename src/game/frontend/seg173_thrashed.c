/* seg173: THRASH driver wrapper (frontend\thrashed.c): clip outcodes, window clears, cursor
   textures, image atlas (32x32 tiles), textured/gradient quad drawing, cursor, frame begin/end.
   The driver is reached through the p_THRASH_* pointers (__stdcall). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>

/* ---- driver entry points (stdcall, arguments pushed right to left) ---- */
typedef void (__stdcall *th_v0_fn)(void);
typedef void (__stdcall *th_v1_fn)(int);
typedef void (__stdcall *th_v2_fn)(int, int);
typedef void (__stdcall *th_v3_fn)(int, void *, int);
typedef void (__stdcall *th_draw4_fn)(void *, void *, void *, void *);
typedef int (__stdcall *talloc_fn)(int, int, int, int, int);   /* render_talloc (0x4690d0) itself is stdcall */

#define TH_CLEARWINDOW ((th_v0_fn)p_THRASH_clearwindow)
#define TH_WINDOW      ((th_v1_fn)p_THRASH_window)
#define TH_FLUSHWINDOW ((th_v0_fn)p_THRASH_flushwindow)
#define TH_PAGEFLIP    ((th_v0_fn)p_THRASH_pageflip)
#define TH_SETSTATE    ((void (__stdcall *)(int, intptr_t))p_THRASH_setstate)
#define TH_TUPDATE     ((th_v3_fn)p_THRASH_tupdate)
int __stdcall render_talloc(int, int, int, int, int);
#define RENDER_TALLOC  ((talloc_fn)(uintptr_t)render_talloc)

/* ---- globals ---- */
/* clip window (raw float bit patterns compared as ints) */

/* image slot fields (slot = 0x14 bytes at g_slots) */
#define SLOT(s)     ((&g_thrashed_image_slots) + (s) * 0x14)
#define SL_W(s)     (*(short *)(SLOT(s) + 0))
#define SL_H(s)     (*(short *)(SLOT(s) + 2))
#define SL_TW(s)    (*(short *)(SLOT(s) + 4))     /* width in 32px tiles */
#define SL_TH(s)    (*(short *)(SLOT(s) + 6))
#define SL_XOFF(s)  (*(short *)(SLOT(s) + 8))
#define SL_YOFF(s)  (*(short *)(SLOT(s) + 10))
#define SL_TILE0(s) (*(short *)(SLOT(s) + 12))    /* first tile record, -1 = none */
#define SL_TILE1(s) (*(short *)(SLOT(s) + 14))
#define SL_NAME(s)  (SLOT(s) + 0x10)
#define TILE(i)     ((&g_thrashed_tile_table) + (i) * 12)
#define TL_TEX(i)   (*(int *)(TILE(i) + 0))

/* shared quad buffer: 4 vertices of 0x20 bytes */
typedef struct TVert {
    float x, y, z, w;
    unsigned int color;
    unsigned char code;       /* clip outcode: 1 left, 2 right, 8 top, 4 bottom, 0x10 behind */
    unsigned char pad[3];
    float u, v;
} TVert;
#define QV ((TVert *)&g_thrashed_quad_verts)
#define BITS(f) (*(unsigned int *)&(f))

/* clip outcode of one vertex (the original inlines this everywhere) */
static void vert_outcode(TVert *p)
{
    unsigned int w = BITS(p->w), y, x;
    int code;

    if ((w & 0x80000000) == 0 && (int)w < g_clip_zmax) {
        code = 0;
        y = BITS(p->y);
        if ((y & 0x80000000) == 0 && g_oc_ymin <= (int)y) {
            if (g_oc_ymax < (int)y)
                code = 4;
        } else
            code = 8;
        x = BITS(p->x);
        if ((x & 0x80000000) == 0 && g_oc_xmin <= (int)x) {
            if (g_oc_xmax < (int)x)
                code |= 2;
        } else
            code |= 1;
    } else
        code = 0x10;
    p->code = (unsigned char)code;
}

/* ---- clip outcodes ---- */

/* quads: per index quadruple sets the outcode byte (+0x14) of 0x20-byte vertices */
/* 0x534040 */
void thrashed_compute_vertex_outcodes(int count, void *verts, int *idx)
{
    int i;

    for (i = 0; i < count; i++) {
        vert_outcode((TVert *)((char *)verts + idx[0] * 0x20));
        vert_outcode((TVert *)((char *)verts + idx[1] * 0x20));
        vert_outcode((TVert *)((char *)verts + idx[2] * 0x20));
        vert_outcode((TVert *)((char *)verts + idx[3] * 0x20));
        idx += 4;
    }
}

/* same for index triples */
/* 0x5342a0 */
void thrashed_compute_triangle_outcodes(int count, void *verts, int *idx)
{
    int i;

    for (i = 0; i < count; i++) {
        vert_outcode((TVert *)((char *)verts + idx[0] * 0x20));
        vert_outcode((TVert *)((char *)verts + idx[1] * 0x20));
        vert_outcode((TVert *)((char *)verts + idx[2] * 0x20));
        idx += 3;
    }
}

/* ---- window clearing / cursor textures ---- */

/* reset the render texture cache and forget the 9x10 cursor texture handles */
/* 0x534470 */
int thrashed_clear_cursor_textures(void)
{
    int i, j;

    render_reset_textures();
    for (i = 0; i < 9; i++)
        for (j = 0; j < 10; j++)
            (&g_thrashed_cursor_textures)[i * 10 + j] = 0;
    g_cursor_tick = 0;
    return 8;                              /* EAX is left at 8 by the original loop (callers ignore it) */
}

/* clear the current window with render state 4 set to the clear color */
/* 0x5344e0 */
void thrashed_clear_window(void)
{
    render_setstate(4, g_render_mode);
    TH_CLEARWINDOW();
    render_setstate(4, 0);
}

/* clear all three pages once (guarded) */
/* 0x534510 */
void thrashed_clear_all_pages(int reset_cursors, int clear)
{
    if (g_thrashed_clear_guard == 0) {
        g_thrashed_clear_guard = 1;
        if (reset_cursors != 0)
            thrashed_clear_cursor_textures();
        TH_WINDOW(2);
        if (clear != 0)
            thrashed_clear_window();
        TH_WINDOW(1);
        if (clear != 0)
            thrashed_clear_window();
        TH_WINDOW(0);
    }
}

/* 0x534570 */
void thrashed_release_clear_guard(void)
{
    if (g_thrashed_clear_guard != 0)
        g_thrashed_clear_guard = 0;
}

/* clear + flush + flip both pages, then restore driver state 0x2e */
/* 0x534590 */
void thrashed_clear_and_flip_restore_state(void)
{
    int v;

    TH_WINDOW(2);
    thrashed_clear_window();
    TH_FLUSHWINDOW();
    TH_PAGEFLIP();
    thrashed_clear_window();
    TH_FLUSHWINDOW();
    TH_PAGEFLIP();
    v = g_state_2e;
    TH_SETSTATE(0x2e, v);
}

/* 0x5345e0 */
void thrashed_clear_and_flip_reset_cursors(void)
{
    TH_WINDOW(2);
    thrashed_clear_window();
    TH_FLUSHWINDOW();
    TH_PAGEFLIP();
    thrashed_clear_window();
    TH_FLUSHWINDOW();
    TH_PAGEFLIP();
    thrashed_clear_cursor_textures();
}

/* ---- image lookup ---- */

/* slot index of the image with this 4-char name, loading it from the archive when new */
/* 0x534620 */
int thrashed_find_or_load_image(char *name)
{
    int slot = 0, i = 0;
    unsigned int *image;

    for (;;) {
        if (g_thrashed_image_count <= (short)i) {
            sound_tick();
            image = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)name));
            if (image != 0) {
                slot = thrashed_load_image_into_atlas(image, 0);
                if ((short)slot != 0)
                    strncpy(SL_NAME((short)slot), name, 4);
            }
            return slot;
        }
        if (strncmp(SL_NAME((short)i), name, 4) == 0)
            return i;
        i++;
    }
}

/* like find_or_load_image, but also returns the archive image in *out_image; -1 if out_image is NULL */
/* 0x5346e0 */
int thrashed_find_or_load_image_ex(char *name, unsigned int **out_image)
{
    int slot = 0, i;

    if (out_image == 0)
        return -1;
    for (i = 0; (short)i < g_thrashed_image_count; i++) {
        if (strncmp(SL_NAME((short)i), name, 4) == 0) {
            *out_image = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)name));
            return i;
        }
    }
    sound_tick();
    *out_image = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)name));
    if (out_image != 0) {
        slot = thrashed_load_image_into_atlas(*out_image, 0);
        if ((short)slot != 0)
            strncpy(SL_NAME((short)slot), name, 4);
    }
    return slot;
}

/* like find_or_load_image without sound_tick; -1 for a NULL name or a missing image */
/* 0x5347d0 */
int thrashed_find_or_load_image_noflush(char *name)
{
    int slot, i;
    unsigned int *image;

    if (name == 0)
        return -1;
    for (i = 0; (short)i < g_thrashed_image_count; i++) {
        if (strncmp(SL_NAME((short)i), name, 4) == 0)
            return i;
    }
    image = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)name));
    if (image == 0)
        return -1;
    slot = thrashed_load_image_into_atlas(image, 0);
    if ((short)slot != 0)
        strncpy(SL_NAME((short)slot), name, 4);
    return slot;
}

/* ---- textures ---- */

/* convert the image to the texture format and upload it into existing texture tex */
/* 0x5348b0 */
void thrashed_update_texture_from_image(int tex, unsigned int *image, int size, int fmt)
{
    unsigned int out[2];
    void *p;

    /* (the original also computes a never-used flag from the image tag) */
    p = mem_alloc(&DAT_005a964c, size * size * 4 + 0x14, 0x10);
    texture_convert_image_to_texture_format(p, image, out, size, &fmt);
    TH_TUPDATE(tex, (char *)p + 0x10, 0);
    mem_free(p);
}

/* create a blank 32x32 texture (types 3, 4, 6), optionally filled with 0xff; no callers */
/* 0x534940 */
int thrashed_create_blank_texture(int tex, unsigned int *type, int keep)
{
    int bpp = 0;
    unsigned int tag = 0, fmtbuf[2], *dst;
    void *conv;

    if (*type < 4) {
        if (*type == 3) {
            tag = 0x7e;
            bpp = 0x10;
        } else
            fatal_error(&DAT_005a964d);
    } else if (*type < 5) {
        tag = 0x78;
        bpp = 0x10;
    } else if (*type == 6) {
        tag = 0x7d;
        bpp = 0x20;
    } else
        fatal_error(&DAT_005a964d);
    dst = mem_alloc(&DAT_005a9671, (bpp / 8) * 0x400 + 0x14, 0x10);
    conv = mem_alloc(&DAT_005a9672, 0x1014, 0x10);
    memclear(dst, (bpp / 8) * 0x400 + 0x14);
    if (keep == 0)
        memfill_byte(dst + 4, (bpp / 8) * 0x400, 0xff);
    *(unsigned char *)dst = 0;
    *(unsigned char *)dst |= (unsigned char)tag;
    *(short *)((char *)dst + 4) = 0x20;
    *(short *)((char *)dst + 6) = 0x20;
    texture_convert_image_to_texture_format(conv, dst, fmtbuf, 0x20, (int *)type);
    mem_free(dst);
    mem_free(conv);
    return RENDER_TALLOC(tex, tex, (int)*type, 0, 0);
}

/* convert the image and create a new texture of its size into *out_tex; returns the final format */
/* 0x534ad0 */
int thrashed_create_texture_from_image(int *out_tex, unsigned int *image, int size, int fmt)
{
    unsigned int out[2];
    void *p;
    int tex;

    p = mem_alloc(&DAT_005a9673, size * size * 4 + 0x14, 0x10);
    texture_convert_image_to_texture_format(p, image, out, size, &fmt);
    tex = RENDER_TALLOC(*(short *)((char *)p + 4), *(short *)((char *)p + 6), fmt, 0, 0);
    *out_tex = tex;
    if (*out_tex != 0)
        TH_TUPDATE(*out_tex, (char *)p + 0x10, 0);
    mem_free(p);
    return fmt;
}

/* copy a size x size tile of 16-bit pixels at (x0,y0), zero outside the image */
/* 0x534ba0 */
void thrashed_copy_image_tile_1555(void *image, unsigned short *dst, int size, int x0, int y0)
{
    unsigned short *pix = (unsigned short *)((char *)image + 0x10);
    int h = *(short *)((char *)image + 6);
    int w = *(short *)((char *)image + 4);
    int x, y;

    for (y = y0; y < y0 + size; y++) {
        for (x = x0; x < x0 + size; x++) {
            if (x < w && y < h)
                *dst = pix[y * w + x];
            else
                *dst = 0;
            dst++;
        }
    }
}

/* RGB565 -> ARGB1555 in place (black stays 0 when keep_black); tag byte becomes 0x7e */
/* 0x534c50 */
void thrashed_convert_565_to_1555_inplace(unsigned char *image, int keep_black)
{
    unsigned short *pix = (unsigned short *)(image + 0x10);
    int n = *(short *)(image + 4) * *(short *)(image + 6);
    int i, r, g, b, v;

    if (keep_black == 0) {
        for (i = 0; i < n; i++, pix++) {
            v = *pix;
            r = (v >> 11) & 0x1f;
            g = ((v >> 5) & 0x3f) >> 1;
            b = v & 0x1f;
            v = b | (g << 5) | (r << 10);
            *pix = (unsigned short)(v | 0x8000);
        }
    } else {
        for (i = 0; i < n; i++, pix++) {
            v = *pix;
            r = (v >> 11) & 0x1f;
            g = ((v >> 5) & 0x3f) >> 1;
            b = v & 0x1f;
            v = b | (g << 5) | (r << 10);
            if ((unsigned short)v == 0)
                *pix = 0;
            else
                *pix = (unsigned short)(v | 0x8000);
        }
    }
    *image = 0;
    *image |= 0x7e;
}

/* 21x15 occupancy grid of free 32x32 cells. init!=0: mark w x h cells free;
   else take the biggest free square (8/4/2/1 cells) at (w,h) and return its size * 32 */
/* 0x534d90 */
int thrashed_atlas_alloc_block(int w, int h, int init)
{
    int x, y, n, ok;

    if (init == 0) {
        if ((&g_thrashed_atlas_grid)[w * 15 + h] != 0) {
            for (n = 8; n != 0; n = n / 2) {
                if (w + n < 0x15 && h + n < 0x10) {
                    ok = 1;
                    for (x = w; x < w + n; x++)
                        for (y = h; y < h + n; y++)
                            if ((&g_thrashed_atlas_grid)[x * 15 + y] == 0)
                                ok = 0;
                    if (ok) {
                        for (x = w; x < w + n; x++)
                            for (y = h; y < h + n; y++)
                                (&g_thrashed_atlas_grid)[x * 15 + y] = 0;
                        return n << 5;
                    }
                }
            }
        }
    } else {
        for (x = 0; x < 20; x++)
            for (y = 0; y < 15; y++) {
                if (x < w && y < h)
                    (&g_thrashed_atlas_grid)[x * 15 + y] = 1;
                else
                    (&g_thrashed_atlas_grid)[x * 15 + y] = 0;
            }
    }
    return 0;
}

/* prepare an image for upload (565 -> 1555, CLUT lookup) and convert it into dst; -1 for unknown tags */
/* 0x534f80 */
int thrashed_convert_image_for_upload(void *dst, unsigned int *image, int *fmt)
{
    unsigned int *saved = (*(unsigned int * *)&g_clut_ptr);
    unsigned int *chunk;

    if (*fmt == 0) {
        switch (*image & 0xff) {
        case 0x78:
            thrashed_convert_565_to_1555_inplace((unsigned char *)image, 1);
            *fmt = 3;
            break;
        case 0x7b:
            chunk = img_find_bitmap_chunk(image);
            if (chunk == 0)
                fatal_error(&DAT_005a9674);
            (*(unsigned int * *)&g_clut_ptr) = chunk + 4;
            *fmt = 3;
            break;
        case 0x7d:
            *fmt = 7;
            break;
        case 0x7e:
            *fmt = 3;
            break;
        default:
            return -1;
        }
    }
    texture_convert_image_to_texture_format(dst, image, 0, 0, fmt);
    *(short *)((char *)dst + 6) = *(short *)((char *)image + 6);
    *(short *)((char *)dst + 4) = *(short *)((char *)image + 4);
    (*(unsigned int * *)&g_clut_ptr) = saved;
    return 0;
}

/* upload an image as 32x32 tiles into the texture atlas; returns the slot, -1 on failure.
   slot==0: new slot appended; slot>0: refill the tiles of an existing slot; slot<0: new, format 3 */
/* 0x535060 */
int thrashed_load_image_into_atlas(unsigned int *image, int slot)
{
    int fmt = 0;
    void *conv;
    unsigned short *tile;
    int count0, idx, tw, th, tilei, x, y, size, tex;
    char *pcVar;

    conv = mem_alloc(&DAT_005a967d, 0x12c014, 0x10);
    tile = mem_alloc(&DAT_005a967e, 0x40000, 0x10);
    if (conv == 0 || tile == 0)
        return -1;
    if (slot < 0) {
        slot = 0;
        fmt = 3;
    } else
        fmt = 0;
    if (thrashed_convert_image_for_upload(conv, image, &fmt) == -1)
        return -1;
    count0 = g_thrashed_image_count;
    idx = slot;
    if (slot == 0) {
        int tws, ths;

        idx = g_thrashed_image_count;
        g_thrashed_image_count = g_thrashed_image_count + 1;
        SL_W(idx) = *(short *)((char *)image + 4);
        SL_H(idx) = *(short *)((char *)image + 6);
        tws = (*(short *)((char *)image + 4) + 0x1f) / 32;
        ths = (*(short *)((char *)image + 6) + 0x1f) / 32;
        SL_TW(idx) = (short)tws;
        SL_TH(idx) = (short)ths;
        SL_TILE0(idx) = (short)g_atlas_next_tile;
        SL_XOFF(idx) = (short)((tws * 32 - *(short *)((char *)image + 4)) / 2);
        SL_YOFF(idx) = (short)((ths * 32 - *(short *)((char *)image + 6)) / 2);
    }
    tw = SL_TW(idx);
    th = SL_TH(idx);
    tilei = SL_TILE0(idx);
    thrashed_atlas_alloc_block(tw, th, 1);
    for (x = 0; x < tw; x++) {
        for (y = 0; y < th; y++) {
            size = thrashed_atlas_alloc_block(x, y, 0);
            if (size != 0) {
                thrashed_copy_image_tile_1555(conv, tile, size, x << 5, y << 5);
                if (slot == 0) {
                    tex = RENDER_TALLOC(size, size, fmt, slot, slot);
                    TL_TEX(tilei) = tex;
                    *(short *)(TILE(tilei) + 4) = (short)size;
                    *(short *)(TILE(tilei) + 6) = (short)x;
                    *(short *)(TILE(tilei) + 8) = (short)y;
                }
                if (TL_TEX(tilei) == 0) {
                    if (slot == 0)
                        g_thrashed_image_count = count0;
                    if (tile != 0)
                        mem_free(tile);
                    if (conv == 0)
                        return -1;
                    mem_free(conv);
                    return -1;
                }
                TH_TUPDATE(TL_TEX(tilei), tile, 0);
                if (tilei > 0x369) {
                    pcVar = strrchr(&DAT_005a967f, 0x5c);
                    if (pcVar == 0)
                        pcVar = &DAT_005a96b3;
                    else
                        pcVar = strrchr(&DAT_005a9699, 0x5c) + 1;
                    fatal_error(&DAT_005a96cd, 9, pcVar, 0x2d9);
                }
                tilei++;
            }
        }
    }
    SL_TILE1(idx) = (short)tilei;
    if (slot == 0)
        g_atlas_next_tile = tilei;
    mem_free(tile);
    mem_free(conv);
    return idx;
}

/* width and height of an image slot (0,0 for slot < 0) */
/* 0x535480 */
void thrashed_get_image_size(int slot, short *w, short *h)
{
    if (slot < 0) {
        *w = 0;
        *h = 0;
        return;
    }
    *w = SL_W(slot);
    *h = SL_H(slot);
}

/* set the default z / w of the four quad vertices */
static void quad_set_zw(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        *(unsigned int *)&QV[i].z = *(unsigned int *)&g_draw_f_a;
        QV[i].w = g_draw_f_b;
    }
}

static void quad_codes4(void)
{
    vert_outcode(&QV[0]);
    vert_outcode(&QV[1]);
    vert_outcode(&QV[2]);
    vert_outcode(&QV[3]);
}

/* draw every 32px tile of an image slot rotated by angle (degrees) around (x,y), scaled */
/* 0x5354f0 */
void thrashed_draw_image_rotated(int slot, int x, int y, int arg, int angle, float scale)
{
    CC_F32 float fscale, turns, bx, by, f1, f2, f3, f4, t;
    int tile, i, j;

    fscale = scale * DAT_005a96ec;
    turns = (float)angle * DAT_005a96f4;
    if (slot > -1 && g_fe_alt_render_mode == 0 && (tile = SL_TILE0(slot)) != -1) {
        bx = (float)SL_XOFF(slot) + ((float)arg - (float)SL_TW(slot) * fscale * 0.5f);
        by = (float)SL_YOFF(slot) + (float)(-SL_TH(slot)) * fscale * 0.5f;
        if (SL_W(slot) & 1)
            bx = bx + 0.5f;
        if (SL_H(slot) & 1)
            by = by + 0.5f;
        quad_set_zw();
        QV[0].color = QV[1].color = QV[2].color = QV[3].color = 0xffffffff;
        for (i = 0; i < SL_TW(slot); i++) {
            f1 = (float)i * fscale + bx;
            f2 = f1 + fscale;
            for (j = 0; j < SL_TH(slot); j++) {
                f3 = (float)j * fscale + by;
                f4 = f3 + fscale;
                t = cos_rev(turns) * f1 + x;
                QV[0].x = t - sin_rev(turns) * f3;
                t = cos_rev(turns) * f2 + x;
                QV[1].x = t - sin_rev(turns) * f3;
                t = cos_rev(turns) * f2 + x;
                QV[2].x = t - sin_rev(turns) * f4;
                t = cos_rev(turns) * f1 + x;
                QV[3].x = t - sin_rev(turns) * f4;
                t = sin_rev(turns) * f1 + y;
                QV[0].y = cos_rev(turns) * f3 + t;
                t = sin_rev(turns) * f2 + y;
                QV[1].y = cos_rev(turns) * f3 + t;
                t = sin_rev(turns) * f2 + y;
                QV[2].y = cos_rev(turns) * f4 + t;
                t = sin_rev(turns) * f1 + y;
                QV[3].y = cos_rev(turns) * f4 + t;
                render_setstate(1, TL_TEX(tile));
                quad_codes4();
                if (((*(unsigned int *)&g_render_flags) & 1) == 0)
                    clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                                   (unsigned int *)&QV[3]);
                tile++;
            }
        }
    }
}

/* untextured, tinted version of the rotated image quad (shadow); no callers */
/* 0x535b40 */
void thrashed_draw_image_shadow_rotated(int slot, int x, int y, int arg, int angle)
{
    CC_F32 float turns, a, b, c4, c5, c, s;

    turns = (float)angle * DAT_005a9704;
    if (slot > -1 && g_fe_alt_render_mode == 0 && SL_TILE0(slot) != -1) {
        a = (float)((arg - (SL_TW(slot) * 0x20) / 2) + SL_XOFF(slot));
        b = (float)(-SL_TH(slot)) * DAT_005a970c * DAT_005a9710 + (float)SL_YOFF(slot);
        quad_set_zw();
        QV[0].color = QV[1].color = QV[2].color = QV[3].color = 0x202030f0;
        c4 = ((float)(SL_TW(slot) << 5) + a) - (float)(SL_XOFF(slot) * 2);
        c5 = ((float)(SL_TH(slot) << 5) + b) - (float)(SL_YOFF(slot) * 2);
        c = cos_rev(turns);
        s = sin_rev(turns);
        QV[0].x = (a * c + x) - b * s;
        QV[1].x = (c4 * c + x) - b * s;
        QV[2].x = (c4 * c + x) - c5 * s;
        QV[3].x = (a * c + x) - c5 * s;
        QV[0].y = (a * s + y) + b * c;
        QV[1].y = (c4 * s + y) + b * c;
        QV[2].y = (c4 * s + y) + c5 * c;
        QV[3].y = (a * s + y) + c5 * c;
        QV[0].color = QV[1].color = QV[2].color = QV[3].color = 0xa0000000;
        render_setstate(1, 0);
        quad_codes4();
        clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                       (unsigned int *)&QV[3]);
    }
}

/* submit the shared quad: through the driver (state 0x2bf) in mode 1, else clipped */
/* 0x5360a0 */
void thrashed_submit_quad(void)
{
    if (((*(unsigned int *)&g_render_flags) & 1) != 0) {
        render_setstate(0x2bf, 2);
        ((th_draw4_fn)p_THRASH_drawquad)(&QV[0], &QV[1], &QV[2], &QV[3]);
        render_setstate(0x2bf, 0);
        return;
    }
    clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                   (unsigned int *)&QV[3]);
}

/* draw all tiles of an image slot at (x,y) with a vertex color; alpha 0 draws nothing */
/* 0x536110 */
void thrashed_draw_image_tinted(int slot, int x, int y, unsigned int color)
{
    int stateoff = 0;
    int tile, i, d;

    if ((color & 0xff000000) != 0 && slot > -1 && g_fe_alt_render_mode == 0 && (tile = SL_TILE0(slot)) != -1) {
        quad_set_zw();
        QV[0].color = QV[1].color = QV[2].color = QV[3].color = color;
        if (((*(unsigned int *)&g_render_flags) & 8) != 0) {
            d = SL_TILE0(slot) - SL_TILE1(slot);
            if (SL_TILE0(slot) == SL_TILE1(slot) || d < 0)
                d = -d;
            if (d > 10) {
                TH_SETSTATE(7, 0);
                stateoff = 1;
            }
        }
        for (i = SL_TILE0(slot); i < SL_TILE1(slot); i++) {
            int size = *(short *)(TILE(tile) + 4);
            int tx = *(short *)(TILE(tile) + 6);
            int ty = *(short *)(TILE(tile) + 8);

            QV[0].x = (float)((double)(tx << 5) + (double)x);
            QV[1].x = (float)((double)size + QV[0].x);
            QV[0].y = (float)(ty * 0x20 + y);
            QV[2].y = (float)((double)size + QV[0].y);
            QV[1].y = QV[0].y;
            QV[2].x = QV[1].x;
            QV[3].x = QV[0].x;
            QV[3].y = QV[2].y;
            render_setstate(1, TL_TEX(tile));
            quad_codes4();
            thrashed_submit_quad();
            tile++;
        }
        if (stateoff)
            TH_SETSTATE(7, 1);
    }
}

/* horizontally mirrored image draw (flipped UVs), white; not in mode 1 */
/* 0x5365a0 */
void thrashed_draw_image_mirrored(int slot, int x, int y)
{
    int tile, i;

    if (((*(unsigned int *)&g_render_flags) & 1) == 0 && g_fe_alt_render_mode == 0 && slot > -1 && (tile = SL_TILE0(slot)) != -1) {
        quad_set_zw();
        QV[0].color = QV[1].color = QV[2].color = QV[3].color = 0xffffffff;
        for (i = SL_TILE0(slot); i < SL_TILE1(slot); i++) {
            int size = *(short *)(TILE(tile) + 4);
            int tx = *(short *)(TILE(tile) + 6);
            int ty = *(short *)(TILE(tile) + 8);

            QV[0].x = (float)((double)(SL_W(slot) + x) - (double)(tx * 0x20 + 0x20));
            QV[1].x = (float)((double)size + QV[0].x);
            QV[0].y = (float)(ty * 0x20 + y);
            QV[0].v = 0;
            QV[1].u = 0;
            QV[1].v = 0;
            QV[2].u = 0;
            QV[0].u = 1.0f;
            QV[3].u = 1.0f;
            QV[3].v = 1.0f;
            QV[2].y = (float)((double)QV[0].y + (double)size);
            QV[2].v = 1.0f;
            QV[1].y = QV[0].y;
            QV[2].x = QV[1].x;
            QV[3].x = QV[0].x;
            QV[3].y = QV[2].y;
            render_setstate(1, TL_TEX(tile));
            quad_codes4();
            clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                           (unsigned int *)&QV[3]);
            tile++;
        }
        QV[2].v = 1.0f;
        QV[0].v = 0;
        QV[0].u = 0;
        QV[3].v = 1.0f;
        QV[2].u = 1.0f;
        QV[1].v = 0;
        QV[1].u = 1.0f;
        QV[3].u = 0;
    }
}

/* 0x536a10 */
void thrashed_draw_image(int slot, int x, int y)
{
    if (slot > -1)
        thrashed_draw_image_tinted(slot, x, y, 0xffffffff);
}

/* textured rectangle x..x+w, y..y+h */
/* 0x536a40 */
void thrashed_draw_texture_rect(int tex, int x, int y, int w, int h, unsigned int color)
{
    quad_set_zw();
    QV[0].color = QV[1].color = QV[2].color = QV[3].color = color;
    QV[0].x = (float)x;
    QV[3].x = QV[0].x;
    QV[1].x = (float)((double)w + (double)x);
    QV[2].x = QV[1].x;
    QV[0].y = (float)y;
    QV[1].y = QV[0].y;
    QV[2].y = (float)((double)h + (double)y);
    QV[3].y = QV[2].y;
    render_setstate(1, tex);
    quad_codes4();
    clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                   (unsigned int *)&QV[3]);
}

/* like draw_texture_rect with the UVs flipped per flag and an x-mirrored layout */
/* 0x536d50 */
void thrashed_draw_texture_rect_flip(int tex, int x, int y, int w, int h, int flip_u, int flip_v, int mirror,
                                     unsigned int color)
{
    QV[0].w = g_draw_f_b;
    QV[1].z = g_draw_f_a;
    QV[1].w = g_draw_f_b;
    QV[2].z = g_draw_f_a;
    QV[2].w = g_draw_f_b;
    QV[3].z = g_draw_f_a;
    QV[3].w = g_draw_f_b;
    QV[0].z = g_draw_f_a;
    if (flip_u != 0) {
        QV[0].u = 1.0f;
        QV[2].u = 0;
        QV[1].u = 0;
        QV[3].u = 1.0f;
    }
    if (flip_v != 0) {
        QV[0].v = 1.0f;
        QV[3].v = 0;
        QV[2].v = 0;
        QV[1].v = 1.0f;
    }
    QV[0].color = QV[1].color = QV[2].color = QV[3].color = color;
    if (mirror == 0) {
        QV[0].x = (float)x;
        QV[1].x = (float)((double)w + (double)x);
        QV[1].y = (float)y;
        QV[2].y = (float)((double)h + (double)y);
        QV[2].x = QV[1].x;
        QV[3].y = QV[2].y;
    } else {
        QV[2].x = (float)x;
        QV[0].x = (float)((double)w + (double)x);
        QV[3].y = (float)y;
        QV[1].y = (float)((double)h + (double)y);
        QV[1].x = QV[0].x;
        QV[2].y = QV[1].y;
    }
    QV[3].x = (float)x;
    QV[0].y = (float)y;
    render_setstate(1, tex);
    quad_codes4();
    clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                   (unsigned int *)&QV[3]);
    QV[3].v = 1.0f;
    QV[2].v = 1.0f;
    QV[2].u = 1.0f;
    QV[1].u = 1.0f;
    QV[3].u = 0;
    QV[1].v = 0;
    QV[0].v = 0;
    QV[0].u = 0;
}

/* untextured quad with four vertex colors; alt mode scales the coordinates to the screen */
/* 0x537150 */
void thrashed_fill_rect_gradient(int x1, int y1, int x2, int y2, unsigned int c1, unsigned int c2, unsigned int c3,
                                 unsigned int c4)
{
    int i;

    if (g_fe_alt_render_mode == 0) {
        quad_set_zw();
    } else {
        for (i = 0; i < 4; i++) {
            BITS(QV[i].z) = 0x37800080;
            BITS(QV[i].w) = 0x3f7fff00;
        }
        x1 = fe_scale_x_to_screen(x1);
        x2 = fe_scale_x_to_screen(x2);
        y1 = fe_scale_y_to_screen(y1);
        y2 = fe_scale_y_to_screen(y2);
    }
    QV[0].color = c1;
    QV[1].color = c2;
    QV[2].color = c3;
    QV[3].color = c4;
    QV[0].x = (float)x1;
    QV[1].x = (float)x2;
    QV[0].y = (float)y1;
    QV[2].y = (float)y2;
    QV[1].y = QV[0].y;
    QV[2].x = QV[1].x;
    QV[3].x = QV[0].x;
    QV[3].y = QV[2].y;
    render_setstate(1, 0);
    quad_codes4();
    if (((*(unsigned int *)&g_render_flags) & 1) == 0) {
        clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                       (unsigned int *)&QV[3]);
    } else {
        render_setstate(0x2bf, 2);
        ((th_draw4_fn)p_THRASH_drawquad)(&QV[0], &QV[1], &QV[2], &QV[3]);
        render_setstate(0x2bf, 0);
    }
}

/* 0x5374f0 */
void thrashed_fill_rect_hgradient(int x1, int y1, int x2, int y2, unsigned int c_left, unsigned int c_right)
{
    thrashed_fill_rect_gradient(x1, y1, x2, y2, c_left, c_right, c_right, c_left);
}

/* untextured triangle with three vertex colors */
/* 0x537530 */
void thrashed_fill_triangle_gradient(int x1, int y1, int x2, int y2, int x3, int y3, unsigned int c1,
                                     unsigned int c2, unsigned int c3)
{
    int i;

    if (g_fe_alt_render_mode == 0) {
        for (i = 0; i < 3; i++) {
            BITS(QV[i].z) = BITS(g_draw_f_a);
            QV[i].w = g_draw_f_b;
        }
    } else {
        for (i = 0; i < 4; i++) {
            BITS(QV[i].z) = 0x37800080;
            BITS(QV[i].w) = 0x3f7fff00;
        }
        x1 = fe_scale_x_to_screen(x1);
        x2 = fe_scale_x_to_screen(x2);
        x3 = fe_scale_x_to_screen(x3);
        y1 = fe_scale_y_to_screen(y1);
        y2 = fe_scale_y_to_screen(y2);
        y3 = fe_scale_y_to_screen(y3);
    }
    QV[0].color = c1;
    QV[1].color = c2;
    QV[2].color = c3;
    QV[0].x = (float)x1;
    QV[0].y = (float)y1;
    QV[1].x = (float)x2;
    QV[1].y = (float)y2;
    QV[2].x = (float)x3;
    QV[2].y = (float)y3;
    render_setstate(1, 0);
    vert_outcode(&QV[0]);
    vert_outcode(&QV[1]);
    vert_outcode(&QV[2]);
    clip_draw_tri(&QV[0], &QV[1], &QV[2]);
}

/* 0x537820 */
void thrashed_fill_rect_gradient_wh(int x, int y, int w, int h, unsigned int c1, unsigned int c2, unsigned int c3,
                                    unsigned int c4)
{
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(6, 1);
    thrashed_fill_rect_gradient(x, y, x + w, y + h, c1, c2, c3, c4);
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(6, 0);
}

/* 0x537890 */
void thrashed_fill_triangle_gradient_wrap(int x1, int y1, int x2, int y2, int x3, int y3, unsigned int c1,
                                          unsigned int c2, unsigned int c3)
{
    thrashed_fill_triangle_gradient(x1, y1, x2, y2, x3, y3, c1, c2, c3);
}

/* 0x5378d0 */
void thrashed_fill_rect_gradient_xy(int x1, int y1, int x2, int y2, unsigned int c1, unsigned int c2,
                                    unsigned int c3, unsigned int c4)
{
    thrashed_fill_rect_gradient(x1, y1, x2, y2, c1, c2, c3, c4);
}

/* 0x537910 */
void thrashed_fill_rect_hgradient_wh(int x, int y, int w, int h, unsigned int color)
{
    thrashed_fill_rect_hgradient(x, y, x + w, y + h, color, color);
}

/* one-pixel outline around (x,y,w,h), drawn outside the rectangle */
/* 0x537950 */
void thrashed_draw_rect_outline(int x, int y, int w, int h, unsigned int color)
{
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(6, 1);
    thrashed_fill_rect_hgradient(x + -1, y + -1, x, y + h + 1, color, color);
    thrashed_fill_rect_hgradient(x + w, y + -1, x + w + 1, y + h + 1, color, color);
    thrashed_fill_rect_hgradient(x + -1, y + -1, x + w + 1, y, color, color);
    thrashed_fill_rect_hgradient(x + -1, y + h, x + w + 1, y + h + 1, color, color);
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(6, 0);
}

/* dark filled rectangle with a light/dark one-pixel frame (fixed colors) */
/* 0x537a20 */
void thrashed_fill_rect_with_outline(int x, int y, int w, int h)
{
    thrashed_fill_rect_hgradient(x, y, x + w, y + h, 0xff282828, 0xff282828);
    thrashed_fill_rect_hgradient(x + -1, y + -1, x, y + h + 1, 0xff727eb3, 0xff727eb3);
    thrashed_fill_rect_hgradient(x + w, y + -1, x + w + 1, y + h + 1, 0xff000000, 0xff000000);
    thrashed_fill_rect_hgradient(x + -1, y + -1, x + w + 1, y, 0xff727eb3, 0xff727eb3);
    thrashed_fill_rect_hgradient(x + -1, y + h, x + w + 1, y + h + 1, 0xff000000, 0xff000000);
}

/* 0x537af0 */
void thrashed_draw_rect_outline_wrap(int x, int y, int w, int h, unsigned int color)
{
    thrashed_draw_rect_outline(x, y, w, h, color);
}

/* gradient rectangle with a light top/left and dark bottom/right bevel; skipped in alt mode */
/* 0x537b20 */
void thrashed_draw_beveled_rect(int x, int y, int w, int h, unsigned int c1, unsigned int c2, unsigned int c3,
                                unsigned int c4)
{
    if (g_fe_alt_render_mode == 0) {
        thrashed_fill_rect_gradient(x, y, x + w, y + h, c1, c2, c3, c4);
        thrashed_draw_line(x, y + -1, x, y + h, 0xff727eb3, 0xff000000);
        thrashed_draw_line(x + w, y + -1, x + w, y + h, 0xff727eb3, 0xff000000);
        thrashed_draw_line(x, y + -1, x + w, y + -1, 0xff727eb3, 0xff727eb3);
        thrashed_draw_line(x, y + h, x + w, y + h, 0xff000000, 0xff000000);
    }
}

/* first tile of an image slot stretched to (x0,y0)-(x1,y1) with two vertex colors */
/* 0x537c00 */
void thrashed_draw_image_stretched_gradient(int slot, int x0, int y0, int x1, int y1, unsigned int c0,
                                            unsigned int c1)
{
    if (slot > -1 && g_fe_alt_render_mode == 0 && SL_TILE0(slot) != -1) {
        quad_set_zw();
        QV[3].color = c0;
        QV[0].color = c0;
        QV[2].color = c1;
        QV[1].color = c1;
        QV[0].x = (float)x0;
        QV[1].x = (float)x1;
        QV[0].y = (float)y0;
        QV[2].y = (float)y1;
        QV[1].y = QV[0].y;
        QV[2].x = QV[1].x;
        QV[3].x = QV[0].x;
        QV[3].y = QV[2].y;
        render_setstate(1, TL_TEX(SL_TILE0(slot)));
        quad_codes4();
        clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                       (unsigned int *)&QV[3]);
    }
}

/* two-color line; skipped in alt mode */
/* 0x537f30 */
void thrashed_draw_line(int x1, int y1, int x2, int y2, unsigned int c1, unsigned int c2)
{
    if (g_fe_alt_render_mode == 0) {
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 1);
        quad_set_zw();
        QV[3].color = c1;
        QV[0].color = c1;
        QV[2].color = c2;
        QV[1].color = c2;
        QV[0].x = (float)x1;
        QV[1].x = (float)x2;
        QV[0].y = (float)y1;
        QV[1].y = (float)y2;
        QV[2].x = QV[1].x;
        QV[2].y = QV[0].y;
        QV[3].x = QV[0].x;
        QV[3].y = QV[1].y;
        render_setstate(1, 0);
        vert_outcode(&QV[0]);
        vert_outcode(&QV[1]);
        clip_draw_line(&QV[0].x, (unsigned int *)&QV[1]);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 0);
    }
}

/* 0x538150 */
void thrashed_begin_frame(void)
{
    TH_WINDOW(2);
    if (((*(unsigned int *)&g_render_flags) & 1) == 0)
        thrashed_clear_window();
}

/* flush + flip, wait until two ticks passed since the last frame, apply a pending state 0x2e */
/* 0x538170 */
void thrashed_end_frame(void)
{
    int now, v;

    TH_FLUSHWINDOW();
    TH_PAGEFLIP();
    now = g_ticks;
    while (g_last_frame_tick + 2 > now) {
        HL_IDLE();
        now = g_ticks;
        sound_tick();
    }
    g_last_frame_tick = now;
    if ((g_gamma_applied & 0x7fffffff) != 0) {
        v = g_gamma_applied;
        TH_SETSTATE(0x2e, v);
        g_gamma_applied = 0;
    }
}

/* scale the RGB bytes of a color by scale/256 (0x100 = unchanged, 0x40 fast path), keep alpha */
/* 0x5381f0 */
unsigned int thrashed_scale_color_brightness(unsigned int argb, int scale)
{
    int a, r, g, b;

    if (scale == 0x100)
        return argb;
    if (scale == 0x40) {
        a = argb & 0xff000000;
        r = (int)(argb & 0xfc0000) >> 2;
        g = (int)(argb & 0xfc00) >> 2;
        b = (int)(argb & 0xfc) >> 2;
        return a + r + g + b;
    }
    a = argb & 0xff000000;
    r = (((int)argb >> 16) & 0xff) * scale / 256;
    g = (((int)argb >> 8) & 0xff) * scale / 256;
    b = (int)(argb & 0xff) * scale / 256;
    return r * 0x10000 + a + g * 0x100 + b;
}

/* load the 9x10 cursor images c<type><frame> from the archive: hotspots + textures */
/* 0x5382e0 */
void thrashed_load_cursor_images(void *archive)
{
    unsigned int *surf;
    char name[64];
    int i, j;
    unsigned int *img;

    surf = surf_alloc(0x20, 0x20, 0x20, 0);
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 10; j++) {
            sprintf(name, "c%02d%d", i, j);
            img = (unsigned int *)(fsh_find_entry_by_tag_b(archive, (int *)name));
            if (img != 0) {
                (*(int *)((char *)&g_thrashed_cursor_hotspots + i * 0x50 + j * 8)) = *(short *)((char *)img + 8);
                (*(int *)((char *)&DAT_008adc08 + i * 0x50 + j * 8)) = *(short *)((char *)img + 10);
                thrashed_create_texture_from_image(&(&g_thrashed_cursor_textures)[i * 10 + j], img, 0x20, 0);
            }
        }
    }
    surf_free(surf);
}

/* hotspot of the current cursor type (fixed values in alt mode) */
/* 0x538420 */
void thrashed_get_cursor_hotspot(int *x, int *y)
{
    int type = g_thrashed_cursor_type;

    if (g_fe_alt_render_mode != 0) {
        switch (type) {
        case 0:
            *x = 7;
            *y = 1;
            break;
        case 8:
        case 9:
        case 10:
        case 0xb:
            *x = 0x10;
            *y = 0x10;
            break;
        default:
            break;
        }
    } else {
        if (type < 0 || type >= 9) {
            *x = 0;
            *y = 0;
            g_thrashed_cursor_type = type;
            return;
        }
        *x = (*(int *)((char *)&g_thrashed_cursor_hotspots + type * 0x50));
        *y = (*(int *)((char *)&DAT_008adc08 + type * 0x50));
    }
    g_thrashed_cursor_type = type;
}

/* draw the current cursor frame (32x32 quad) at the mouse position minus the hotspot */
/* 0x5384d0 */
void thrashed_draw_cursor(void)
{
    int mx = cl_mouse_x, my = cl_mouse_y;
    int frame = g_thrashed_cursor_frame;
    int now = g_ticks;
    int type;

    if (g_fe_alt_render_mode == 0 && (type = g_thrashed_cursor_type) != -2 && g_cursor_enabled != 0) {
        if ((&g_thrashed_cursor_textures)[type * 10 + frame] == 0)
            frame = 0;
        if ((&g_thrashed_cursor_textures)[g_thrashed_cursor_type * 10 + frame] != 0) {
            mx -= (*(int *)((char *)&g_thrashed_cursor_hotspots + g_thrashed_cursor_type * 0x50 + frame * 8));
            my -= (*(int *)((char *)&DAT_008adc08 + g_thrashed_cursor_type * 0x50 + frame * 8));
            BITS(QV[3].z) = 0;
            BITS(QV[2].z) = 0;
            BITS(QV[1].z) = 0;
            BITS(QV[0].z) = 0;
            BITS(QV[3].w) = 0x3f7fff00;
            BITS(QV[2].w) = 0x3f7fff00;
            BITS(QV[1].w) = 0x3f7fff00;
            BITS(QV[0].w) = 0x3f7fff00;
            QV[3].color = QV[2].color = QV[1].color = QV[0].color = 0xffffffff;
            QV[0].x = (float)mx;
            QV[1].x = (float)mx + DAT_005a971c;
            QV[3].x = (float)mx;
            QV[0].y = (float)my;
            QV[1].y = (float)my;
            QV[2].y = (float)my + DAT_005a971c;
            QV[2].x = QV[1].x;
            QV[3].y = QV[2].y;
            render_setstate(1, (&g_thrashed_cursor_textures)[g_thrashed_cursor_type * 10 + frame]);
            quad_codes4();
            clip_draw_quad((unsigned int *)&QV[0], (unsigned int *)&QV[1], (unsigned int *)&QV[2],
                           (unsigned int *)&QV[3]);
            BITS(QV[2].z) = 0x3f7fff00;
            BITS(QV[1].z) = 0x3f7fff00;
            BITS(QV[0].z) = 0x3f7fff00;
            BITS(QV[3].w) = 0x37800080;
            BITS(QV[2].w) = 0x37800080;
            BITS(QV[1].w) = 0x37800080;
            BITS(QV[0].w) = 0x37800080;
            BITS(QV[3].z) = 0x3f7fff00;
            if (g_cursor_tick + 3 < now) {
                g_thrashed_cursor_frame = (g_thrashed_cursor_frame + 1) % 10;
                g_cursor_tick = now;
            }
        }
    }
}

/* reset the image slot table and the cursor textures; refresh the fonts */
/* 0x5388d0 */
void thrashed_init(void)
{
    int i;

    render_set_states_default_c();
    thrashed_clear_cursor_textures();
    fe_font_reload_if_lost();
    for (i = 0; i < 0x96; i++)
        SL_TILE0(i) = -1;
    g_thrashed_image_count = 1;
    g_atlas_next_tile = 0;
    for (i = 0; i < 0x96; i++)
        *SL_NAME(i) = 0;
    render_setstate(2, 0);
}

/* draw a quad of 4 projected points (scaled by DAT_00853a98/9c) with per-vertex UVs and one color
   (alt mode only) */
/* 0x538970 */
void thrashed_draw_transformed_quad_tex(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
                                        unsigned int a9, unsigned int a10, unsigned int a11, unsigned int a12,
                                        unsigned int a13, unsigned int a14, unsigned int a15, unsigned int a16,
                                        int tex, unsigned int color)
{
    TVert lv[4];

    memcpy(lv, (void *)&DAT_005c2f3c, sizeof(lv));
    if (g_fe_alt_render_mode != 0) {
        lv[0].x = (float)((double)a1 * (double)g_scr_w * DAT_005a9724);
        lv[0].y = (float)((double)a2 * (double)g_scr_h * DAT_005a972c);
        lv[1].x = (float)((double)a3 * (double)g_scr_w * DAT_005a9724);
        lv[1].y = (float)((double)a4 * (double)g_scr_h * DAT_005a972c);
        lv[2].x = (float)((double)a5 * (double)g_scr_w * DAT_005a9724);
        lv[2].y = (float)((double)a6 * (double)g_scr_h * DAT_005a972c);
        lv[3].x = (float)((double)a7 * (double)g_scr_w * DAT_005a9724);
        lv[3].y = (float)((double)a8 * (double)g_scr_h * DAT_005a972c);
        lv[0].color = color;
        BITS(lv[0].u) = a9;
        BITS(lv[0].v) = a10;
        lv[1].color = color;
        BITS(lv[1].u) = a11;
        BITS(lv[1].v) = a12;
        lv[2].color = color;
        BITS(lv[2].u) = a13;
        BITS(lv[2].v) = a14;
        lv[3].color = color;
        BITS(lv[3].u) = a15;
        BITS(lv[3].v) = a16;
        render_setstate(1, tex);
        vert_outcode(&lv[0]);
        vert_outcode(&lv[1]);
        vert_outcode(&lv[2]);
        vert_outcode(&lv[3]);
        clip_draw_quad((unsigned int *)&lv[0], (unsigned int *)&lv[1], (unsigned int *)&lv[2],
                       (unsigned int *)&lv[3]);
    }
}

/* untextured version with four vertex colors; render state 6 around it in mode 1 */
/* 0x538cd0 */
void thrashed_draw_transformed_quad_flat(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
                                         unsigned int a9, unsigned int a10, unsigned int a11, unsigned int a12)
{
    TVert lv[4];
    unsigned int z, w;
    int i;

    memcpy(lv, (void *)&DAT_005c2fbc, sizeof(lv));
    if (g_fe_alt_render_mode == 0) {
        z = BITS(g_draw_f_a);
        w = BITS(g_draw_f_b);
    } else {
        z = 0x37800080;
        w = 0x3f7fff00;
    }
    for (i = 0; i < 4; i++) {
        BITS(lv[i].z) = z;
        BITS(lv[i].w) = w;
    }
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(6, 1);
    lv[0].x = (float)((double)a1 * (double)g_scr_w * DAT_005a9734);
    lv[0].y = (float)((double)a2 * (double)g_scr_h * DAT_005a973c);
    lv[1].x = (float)((double)a3 * (double)g_scr_w * DAT_005a9734);
    lv[1].y = (float)((double)a4 * (double)g_scr_h * DAT_005a973c);
    lv[2].x = (float)((double)a5 * (double)g_scr_w * DAT_005a9734);
    lv[2].y = (float)((double)a6 * (double)g_scr_h * DAT_005a973c);
    lv[3].x = (float)((double)a7 * (double)g_scr_w * DAT_005a9734);
    lv[3].y = (float)((double)a8 * (double)g_scr_h * DAT_005a973c);
    lv[0].color = a9;
    lv[1].color = a10;
    lv[2].color = a11;
    lv[3].color = a12;
    render_setstate(1, 0);
    vert_outcode(&lv[0]);
    vert_outcode(&lv[1]);
    vert_outcode(&lv[2]);
    vert_outcode(&lv[3]);
    clip_draw_quad((unsigned int *)&lv[0], (unsigned int *)&lv[1], (unsigned int *)&lv[2],
                   (unsigned int *)&lv[3]);
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(6, 0);
}
