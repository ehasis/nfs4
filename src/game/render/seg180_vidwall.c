/* seg180: vidwall_*: the video wall of the frontend (a grid of 0x60x0x5a cells made of 3x3 textures
   of 32x30 pixels; movies and still images are uploaded into the texture table at 0x8b11e8). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* ---- globals ---- */

/* tile state array: 0x24 bytes per tile at 0x8b0fa8 + i * 0x24 + j * 0x90 */
#define TILE(i, j)         (&DAT_008b0fa8 + (j) * 0x90 + (i) * 0x24)
#define T_FADING(t)        (*(int *)((t) + 0x00))
#define T_SHOWN(t)         (*(int *)((t) + 0x04))
#define T_LOCK(t)          (*(int *)((t) + 0x08))
#define T_STATE_A(t)       (*(short *)((t) + 0x0c))
#define T_STATE_B(t)       (*(short *)((t) + 0x0e))
#define T_STEP(t)          (*(int *)((t) + 0x14))
#define T_ROWOFF(t)        (*(int *)((t) + 0x18))

/* the four name buffers of a vidwall entry (MenuEntryVidwall +0x60/0x64/0x68/0x6c) or of the temporary
   VidwallTmp of vw_alloc_tmp (family MenuEntry), by PSLOT (spec R09b) */
#define P(p, o)            (*(char **)PSLOT(MenuEntryVidwall, p, o))
/* the pixel pointer of a surface from surf_alloc (SoftSurf +0x20; pointer slot, R09a/R09b) */
#define SURF_PIX(s)        (*(unsigned char **)PSLOT(SoftSurf, s, 0x20))


typedef int (__stdcall *vw_talloc_fn)(int, int, int, int, int);
typedef int (__stdcall *vw_tupdate_fn)(int, void *, int);
typedef void (__stdcall *vw_drawquad_fn)(void *, void *, void *, void *);
typedef void (*vw_fn_void_uint)(unsigned int);
typedef int (__cdecl *vw_hook4_fn)(int, int, char *, char *);
int __stdcall render_talloc(int, int, int, int, int);
#define RENDER_TALLOC      ((vw_talloc_fn)(uintptr_t)render_talloc)
void gfx_fill_clip_rect(int);
#define FUN_00551990(a)    ((vw_fn_void_uint)(uintptr_t)gfx_fill_clip_rect)(a)

/* allocates the temporary 0x70-byte "screen" with its four name buffers */
static char *vw_alloc_tmp(char *t0, char *t1, char *t2, char *t3, char *t4)
{
    char *p = mem_alloc(t0, PSIZE(VidwallTmp), 0x10);

    P(p, 0x60) = mem_alloc(t1, 5, 0x10);
    P(p, 0x68) = mem_alloc(t2, 5, 0x10);
    P(p, 0x64) = mem_alloc(t3, 0x104, 0x10);
    P(p, 0x6c) = mem_alloc(t4, 0x104, 0x10);
    return p;
}

static void vw_free_tmp(char *p)
{
    if (P(p, 0x60) != 0)
        mem_free(P(p, 0x60));
    P(p, 0x60) = 0;
    if (P(p, 0x68) != 0)
        mem_free(P(p, 0x68));
    P(p, 0x68) = 0;
    if (P(p, 0x64) != 0)
        mem_free(P(p, 0x64));
    P(p, 0x64) = 0;
    if (P(p, 0x6c) != 0)
        mem_free(P(p, 0x6c));
    P(p, 0x6c) = 0;
    if (p != 0)
        mem_free(p);
}

/* empty; receives the layout (screen+0x5c) from setup_layout */
/* 0x53de20 */
void vidwall_noop_a(int a)
{
    (void)a;
}

/* empty; receives the mode (screen+0x58) from setup_layout */
/* 0x53de40 */
void vidwall_noop_b(int b)
{
    (void)b;
}

/* resets every tile to "fading in" (fade = 0/1), picks the random intro layout and movie file */
/* 0x53de60 */
void vidwall_reset_tiles(int fade)
{
    char buf[12];
    char *t;
    int i, j;
    unsigned int r;

    r = rand_step();
    g_wall_rand_sel = r % 6;
    for (i = 0; i < g_wall_rows; i++) {
        for (j = 0; j < 4; j++) {
            t = TILE(i, j);
            T_STATE_B(t) = (short)fade;
            T_SHOWN(t) = 1;
            T_STATE_A(t) = 0;
            T_FADING(t) = 0;
            T_STEP(t) = 0;
            T_ROWOFF(t) = (int)(short)fade * T_ROWOFF(t);
            if ((short)fade == 0)
                T_LOCK(t) = 0;
        }
    }
    g_wall_fill_flag = 1;
    g_wall_row_base = (int)g_wall_layout * ((int)(short)fade * 2) * (g_wall_row_base == 0);
    g_wall_movie_on = 0;
    r = rand_step();
    sprintf(buf, "%s.mad", (&g_movie_names)[r & 7]);
    hook_stub_return_arg3(0xe, 1, &DAT_005a9948);
    if (g_wall_mode != 4) {
        madstrm_register_movie(0, buf, 2, 2, 2);
        madstrm_register_movie(1, buf, 1, 1, 0);
        madstrm_register_movie(2, buf, 1, 1, 0);
    }
}

/* translucent white fill over a cell (no callers) */
/* 0x53e0b0 */
void vidwall_shade_cell(int col, int row, int yoff, int height)
{
    int y = yoff + row * 0x5a + 0x3c;

    thrashed_fill_rect_gradient_xy(col * 0x60 + 0xf9, y, col * 0x60 + 0x159, yoff + (row * 0x5a + 0x3c + height),
                                   0x13ffffff, 0x13ffffff, 0x13ffffff, 0x13ffffff);
}

/* layout (1 or 2 rows of cells) and mode from the screen entry, then resets the tiles */
/* 0x53e150 */
void vidwall_setup_layout(void *screen)
{
    char *s = (char *)screen;

    if (*(int *)(s + 0x58) != 0)
        g_wall_mode = *(int *)(s + 0x58);
    else
        g_wall_mode = 1;
    if (*(short *)(s + 0x5c) != 0)
        g_wall_layout = *(short *)(s + 0x5c);
    else
        g_wall_layout = 1;
    if ((g_render_flags & 1) == 0 && g_wall_layout != 2 && g_wall_mode != 4)
        g_wall_fade_on = 1;
    else
        g_wall_fade_on = 0;
    g_wall_rows = (int)g_wall_layout * 2;
    g_wall_height = (int)g_wall_layout * 2 * 0x5a;
    vidwall_reset_tiles(0);
    vidwall_noop_a(*(short *)(s + 0x5c));
    vidwall_noop_b(*(int *)(s + 0x58));
}

/* fade colour for a y position: squares and clamps (t - 60) / height * 0.9, then blends
   0xffececff and 0xff00002c; the blend result stays in EAX */
/* 0x53e220 */
unsigned int vidwall_fade_color(float t)
{
    float v = ((t + DAT_005a994d) / (float)g_wall_height) * DAT_005a9951;
    double sq = (double)v * (double)v;
    CC_F32 float c;

    if (sq < 0.0)
        c = 0.0f;
    else if (sq > 1.0)
        c = 1.0f;
    else
        c = (float)sq;
    return vmath_lerp_argb(0xffececff, 0xff00002c, cc_fistp(c * DAT_005a9959));
}

/* copies a w x h block of 16-bit pixels at (x0,y0) of the image (width/height at +4/+6, pixels at
   +0x10) into dst, zero outside the image, and pads dst with zero rows up to 0x20 rows.
   The original leaves 0x1f (or h when h >= 0x20) in EAX. */
/* 0x53e290 */
int vidwall_copy_tile_pixels(void *img, unsigned short *dst, int w, int h, int x0, int y0)
{
    char *im = (char *)img;
    unsigned short *pix = (unsigned short *)(im + 0x10);
    int width = *(short *)(im + 4);
    int height = *(short *)(im + 6);
    int x, y;

    for (y = y0; y < y0 + h; y++) {
        for (x = x0; x < x0 + w; x++) {
            if (x < width && y < height)
                *dst = pix[y * width + x];
            else
                *dst = 0;
            dst++;
        }
    }
    for (y = h; y < 0x20; y++) {
        for (x = x0; x < x0 + w; x++) {
            *dst = 0;
            dst++;
        }
    }
    return h < 0x20 ? 0x1f : h;
}

/* renders the movie frame (yuv_blit_frame into a w*0x60 x h*0x5a+2 surface), converts it to 1555 and
   uploads it into the existing textures of the cell block (col, row) of w x h cells */
/* 0x53e370 */
void vidwall_render_to_tiles(int a, int b, int c, int d, void *e, int f, int g, int h)
{
    unsigned short *dst = mem_alloc((char *)&DAT_005a995d, 0x40000, 0x10);
    unsigned int *surf = surf_alloc(c * 0x60, d * 0x5a + 2, 0x10, 0x10);
    unsigned char *img;
    int i, j;

    gfx_set_surface(surf);
    yuv_blit_frame(0, 0, e, f, g, h);
    gfx_reset_surface();
    img = SURF_PIX(surf);
    thrashed_convert_565_to_1555_inplace(SURF_PIX(surf), 0);
    for (i = 0; i < d * 3; i++) {
        for (j = 0; j < c * 3; j++) {
            vidwall_copy_tile_pixels(img, dst, 0x20, 0x1e, j << 5, i * 0x1e);
            ((vw_tupdate_fn)p_THRASH_tupdate)((&g_wall_tile_tbl)[(b * 3 + i) * 12 + a * 3 + j], dst, 0);
        }
    }
    if (dst != 0)
        mem_free(dst);
    dst = 0;
    surf_free(surf);
}

/* centres the image in a w*0x60 x h*0x5a surface (or uses it directly when it has exactly that size),
   converts it and splits it into 3x3 textures of 32x30 per cell (created with render_talloc when
   reuse == 0, otherwise the existing ones of the table are updated) */
/* 0x53e520 */
void vidwall_upload_image_tiles(unsigned int *img, int col, int row, int w, int h, int reuse)
{
    int fmt = 0;
    void *conv = mem_alloc((char *)&DAT_005a995e, 0x12c014, 0x10);
    unsigned short *pix = mem_alloc((char *)&DAT_005a995f, 0x40000, 0x10);
    int pw = w * 0x60;
    int ph = h * 0x5a;
    int width = *(short *)((char *)img + 4);
    int height = *(short *)((char *)img + 6);
    unsigned int *surf;
    int i, j, k;

    if (width == pw && height == ph) {
        thrashed_convert_image_for_upload(conv, img, &fmt);
    } else {
        surf = surf_alloc(pw, ph, 0x10, 0x10);
        gfx_set_surface(surf);
        FUN_00551990(0xff000000);
        gfx_draw_sprite(img, (pw - width) / 2, (ph - height) / 2);
        gfx_reset_surface();
        thrashed_convert_image_for_upload(conv, (unsigned int *)SURF_PIX(surf), &fmt);
        surf_free(surf);
    }
    col = col * 3;
    row = row * 3;
    for (i = 0; i < h * 3; i++) {
        for (j = 0; j < w * 3; j++) {
            k = (row + i) * 12 + col + j;
            if (reuse == 0)
                (&g_wall_tile_tbl)[k] = RENDER_TALLOC(0x20, 0x20, fmt, 0, 0);
            vidwall_copy_tile_pixels(conv, pix, 0x20, 0x1e, j << 5, i * 0x1e);
            ((vw_tupdate_fn)p_THRASH_tupdate)((&g_wall_tile_tbl)[k], pix, 0);
        }
    }
    if (pix != 0)
        mem_free(pix);
    pix = 0;
    if (conv != 0)
        mem_free(conv);
    conv = 0;
}

/* clip outcode of vertex n of the tile quad at 0x5c3760 (0x20 bytes each): the floats are compared
   as integers; stored in the byte at +0x14 (the original inlines this four times) */
static void vw_outcode(int n)
{
    unsigned int *v = ((unsigned int *)((char *)&DAT_005c3760 + n * 0x20));
    int code;

    if ((v[3] & 0x80000000) == 0 && (int)v[3] < g_clip_zmax) {
        code = 0;
        if ((v[1] & 0x80000000) == 0 && (int)v[1] >= g_oc_ymin) {
            if ((int)v[1] > g_oc_ymax)
                code = 4;
        } else {
            code = 8;
        }
        if ((v[0] & 0x80000000) == 0 && (int)v[0] >= g_oc_xmin) {
            if ((int)v[0] > g_oc_xmax)
                code |= 2;
        } else {
            code |= 1;
        }
    } else {
        code = 0x10;
    }
    *(unsigned char *)&v[5] = (unsigned char)code;
}

#define V_X(n)     (*(float *)((char *)&DAT_005c3760 + (n) * 0x20))
#define V_Y(n)     (*(float *)((char *)&DAT_005c3764 + (n) * 0x20))
#define V_Z(n)     (*(unsigned int *)((char *)&DAT_005c3768 + (n) * 0x20))
#define V_W(n)     (*(float *)((char *)&DAT_005c376c + (n) * 0x20))
#define V_COL(n)   (*(unsigned int *)((char *)&DAT_005c3770 + (n) * 0x20))

/* computes the four outcodes, then submits the quad of the four vertices at 0x5c3760: clip_draw_quad,
   or the THRASH driver's own drawquad (with render state 0x2bf = 2) when bit 0 of 0x8287c0 is set */
static void vw_submit_quad(void)
{
    vw_outcode(0);
    vw_outcode(1);
    vw_outcode(2);
    vw_outcode(3);
    if ((g_render_flags & 1) == 0) {
        clip_draw_quad((unsigned int *)&V_X(0), (unsigned int *)&V_X(1), (unsigned int *)&V_X(2), (unsigned int *)&V_X(3));
    } else {
        render_setstate(0x2bf, 2);
        ((vw_drawquad_fn)(*(void * *)&p_THRASH_drawquad))(&V_X(0), &V_X(1), &V_X(2), &V_X(3));
        render_setstate(0x2bf, 0);
    }
}

/* draws the 3x3 textures of cell (col, row) as quads at (x, y) scaled by 1/sx, 1/sy with vertex colour
   'color'; when the fade (reflection) is on, draws a second, mirrored quad with the fade colours */
/* 0x53e770 */
void vidwall_draw_tile_grid(int col, int row, int x, int y, int sx, int sy, unsigned int color)
{
    CC_F32 float one = 1.0f;
    int tw = 0x20;
    int i, j, q;
    unsigned int c;
    int tex;

    V_Z(3) = (*(unsigned int *)&g_draw_f_a);
    V_W(3) = g_draw_f_b;
    V_Z(2) = V_Z(3);
    V_W(2) = V_W(3);
    V_Z(1) = V_Z(2);
    V_W(1) = V_W(2);
    V_Z(0) = V_Z(1);
    V_W(0) = V_W(1);
    for (i = 0; i < sy * 3; i++) {
        for (j = 0; j < sx * 3; j++) {
            V_COL(3) = color;
            V_COL(2) = color;
            V_COL(1) = color;
            V_COL(0) = color;
            q = (j << 5) / sx;
            V_X(3) = (float)q + (float)x;
            V_X(0) = V_X(3);
            q = tw / sx;
            V_X(2) = (float)q + V_X(0);
            V_X(1) = V_X(2);
            q = (i * 0x1e) / sy;
            V_Y(1) = (float)q * one + (float)y;
            V_Y(0) = V_Y(1);
            q = tw / sy;
            V_Y(3) = (float)q * one + V_Y(1);
            V_Y(2) = V_Y(3);
            tex = (&g_wall_tile_tbl)[(row * 3 + i) * 12 + col * 3 + j];
            render_setstate(1, tex);
            vw_submit_quad();
            if (g_wall_fade_on != 0) {
                c = vidwall_fade_color(V_Y(0));
                V_COL(1) = c;
                V_COL(0) = c;
                c = vidwall_fade_color(V_Y(2));
                V_COL(3) = c;
                V_COL(2) = c;
                /* mirror the quad about the reflection line (K - y) */
                V_Y(1) = (float)(DAT_005a9961 - (double)V_Y(0));
                V_Y(3) = (float)(DAT_005a9961 - (double)V_Y(2));
                V_Y(0) = V_Y(1);
                V_Y(2) = V_Y(3);
                render_setstate(1, tex);
                vw_submit_quad();
            }
        }
    }
}

#define DRAWTEX(tex, x, y, w, h, fu, fv, m)     thrashed_draw_texture_rect_flip((tex), (x), (y), (w), (h), (fu), (fv), (m), 0xf0ffffffu)

/* draws the border of the wall with the corner/edge textures (flipped copies); when the fade
   (reflection) is on, also the lower border */
/* 0x53ee80 */
void vidwall_draw_frame(void)
{
    int y, h, ylow, hfade;

    if (g_wall_layout == 2) {
        DRAWTEX(g_tex_edge, 0xf9, 0x3c, 0x180, 0x20, 0, 0, 1);
        DRAWTEX(g_tex_edge, 0xf9, g_wall_height + 0x1c, 0x180, 0x20, 1, 0, 1);
        DRAWTEX(g_tex_edge, 0xf9, 0x3c, 0x20, g_wall_height, 0, 0, 0);
        y = 0x3c;
        h = g_wall_height;
    } else {
        DRAWTEX(g_tex_corner, 0xf9, 0x3c, 0x20, 0x20, 0, 0, 0);
        DRAWTEX(g_tex_corner, 0x259, 0x3c, 0x20, 0x20, 1, 0, 0);
        DRAWTEX(g_tex_corner, 0xf9, g_wall_height + 0x1c, 0x20, 0x20, 0, 1, 0);
        DRAWTEX(g_tex_corner, 0x259, g_wall_height + 0x1c, 0x20, 0x20, 1, 1, 0);
        DRAWTEX(g_tex_edge, 0x119, 0x3c, 0x140, 0x20, 0, 0, 1);
        DRAWTEX(g_tex_edge, 0x119, g_wall_height + 0x1c, 0x140, 0x20, 1, 0, 1);
        DRAWTEX(g_tex_edge, 0xf9, 0x5c, 0x20, g_wall_height - 0x40, 0, 0, 0);
        y = 0x5c;
        h = g_wall_height - 0x40;
    }
    DRAWTEX(g_tex_edge, 0x259, y, 0x20, h, 1, 0, 0);
    if (g_wall_fade_on != 0) {
        hfade = g_wall_height + 0x3c;
        DRAWTEX(g_tex_corner, 0xf9, 0x1cc, 0x20, 0x20, 1, 0, 0);
        DRAWTEX(g_tex_corner, 0x259, 0x1cc, 0x20, 0x20, 1, 1, 0);
        ylow = (int)(DAT_005a9969 - (double)g_wall_height + DAT_005a9971);
        DRAWTEX(g_tex_corner, 0xf9, ylow, 0x20, 0x20, 0, 0, 0);
        ylow = (int)(DAT_005a9969 - (double)g_wall_height + DAT_005a9971);
        DRAWTEX(g_tex_corner, 0x259, ylow, 0x20, 0x20, 1, 0, 0);
        DRAWTEX(g_tex_edge, 0x119, 0x1cc, 0x140, 0x20, 1, 0, 1);
        ylow = (int)(DAT_005a9969 - (double)g_wall_height + DAT_005a9971);
        DRAWTEX(g_tex_edge, 0x119, ylow, 0x140, 0x20, 0, 0, 1);
        ylow = (int)(DAT_005a9969 - (double)g_wall_height + DAT_005a9979);
        DRAWTEX(g_tex_edge, 0xf9, ylow, 0x20, hfade, 0, 0, 0);   /* h = EAX = height + 0x3c (original quirk) */
        ylow = (int)(DAT_005a9969 - (double)g_wall_height + DAT_005a9979);
        DRAWTEX(g_tex_edge, 0x259, ylow, 0x20, hfade, 1, 0, 0);
    }
}

/* translucent vertical/horizontal grid lines over the wall (and its reflection when fading) */
/* 0x53f260 */
void vidwall_draw_grid_lines(void)
{
    int x, y, y2;

    if ((g_render_flags & 1) == 0) {
        for (x = 0xf9; x < 0x279; x += 5)
            thrashed_fill_rect_gradient_xy(x, 0x3c, x + 2, g_wall_height + 0x3c, 0x18000000, 0x18000000, 0x18000000, 0x18000000);
    }
    if (g_wall_movie_on == 0 || g_wall_layout == 2) {
        for (x = 0x159; x < 0x279; x += 0x60)
            thrashed_fill_rect_gradient_xy(x, 0x3c, x + 2, g_wall_height + 0x3c, 0x50000020, 0x50000020, 0x50000020, 0x50000020);
        for (y = 0x96; y <= g_wall_height + 0x3c; y += 0x5a)
            thrashed_fill_rect_gradient_xy(0xf9, y - 1, 0x279, y + 1, 0x50000020, 0x50000020, 0x50000020, 0x50000020);
    }
    if (g_wall_fade_on != 0) {
        for (x = 0xf9; x < 0x279; x += 5) {
            y2 = (int)(DAT_005a9981 - (double)g_wall_height + DAT_005a9989);
            thrashed_fill_rect_gradient_xy(x, 0x208, x + 2, y2, 0x18000000, 0x18000000, 0x18000000, 0x18000000);
        }
        for (x = 0x159; x < 0x279; x += 0x60) {
            y2 = (int)(DAT_005a9981 - (double)g_wall_height + DAT_005a9989);
            thrashed_fill_rect_gradient_xy(x, 0x208, x + 2, y2, 0x50000020, 0x50000020, 0x50000020, 0x50000020);
        }
        for (y = (int)(DAT_005a9981 - (double)g_wall_height + DAT_005a9989); (double)y <= DAT_005a9981; y += 0x5a)
            thrashed_fill_rect_gradient_xy(0xf9, y, 0x279, y + 2, 0x50000020, 0x50000020, 0x50000020, 0x50000020);
    }
}

/* names of the shp1/shp2 images of a car that is not a downloaded one: %s%s.qfs in dir 0xe */
static void vw_car_names_local(char *s, int car, const char *shp2)
{
    char buf[16];
    char *alt, *dir;

    alt = cardb_get_alt_name(car);
    sprintf(buf, "%s.qfs", alt);
    dir = main_get_dir_string(0xe);
    sprintf(P(s, 0x64), "%s%s", dir, buf);
    alt = cardb_get_alt_name(car);
    sprintf(buf, "%s.qfs", alt);
    dir = main_get_dir_string(0xe);
    sprintf(P(s, 0x6c), "%s%s", dir, buf);
    sprintf(P(s, 0x68), shp2);
}

/* the same for a downloaded car: %sCars\<folder>\<name>.qfs in dir 1, for both images */
static void vw_car_names_downloaded(char *s, int car, char *msg, const char *shp2)
{
    char *alt, *folder, *dir;

    hook_stub_return_arg3(0xe, 1, msg);
    alt = cardb_get_alt_name(car);
    folder = cardb_get_folder_name(car);
    dir = main_get_dir_string(1);
    sprintf(P(s, 0x64), "%sCars\\%s\\%s.qfs", dir, folder, alt);
    sprintf(P(s, 0x6c), P(s, 0x64));
    sprintf(P(s, 0x68), shp2);
}

/* fills the four name buffers of the screen for mode 1..7 (the car of the mode, or the track picture
   for 6, black for 7) and returns 1; for other modes: idx < 0 returns 0, else the car 'idx'.
   The original reads ECX in the downloaded-car branch of mode 1: it holds 'mode' (= 1), the same
   directory index 1 as in the other branches. */
/* 0x53f490 */
int vidwall_build_image_names(void *screen, int mode, int idx)
{
    char *s = (char *)screen;
    char buf[16];
    char *alt, *dir;
    int car, n;

    sprintf(P(s, 0x60), "shp1");
    if (mode == 1) {
        if (cardb_flag_0x04(g_cur_caridx) == 0) {
            vw_car_names_local(s, g_cur_caridx, "shp2");
            return 1;
        }
        vw_car_names_downloaded(s, g_cur_caridx, (char *)&DAT_005a99b3, "shp2");
        return 1;
    }
    if (mode == 2) {
        if (cardb_flag_0x04(g_s_carsel2) == 0) {
            vw_car_names_local(s, g_s_carsel2, "shp2");
            return 1;
        }
        vw_car_names_downloaded(s, g_s_carsel2, (char *)&DAT_005a99fe, "shp2");
        return 1;
    }
    if (mode == 4) {
        if (cardb_flag_0x04(g_car_mode12) == 0) {
            vw_car_names_local(s, g_car_mode12, "shp2");
            return 1;
        }
        vw_car_names_downloaded(s, g_car_mode12, (char *)&DAT_005a9a4c, "shp2");
        return 1;
    }
    if (mode == 5) {
        if (cardb_flag_0x04(g_scenecar2) == 0) {
            n = DAT_005c375c;
            alt = cardb_get_alt_name(g_scenecar2);
            sprintf(buf, "%s%d.qfs", alt, n);
            dir = main_get_dir_string(0xe);
            sprintf(P(s, 0x64), "%s%s", dir, buf);
            n = DAT_005c375c;
            alt = cardb_get_alt_name(g_scenecar2);
            sprintf(buf, "%s%d.qfs", alt, n);
            dir = main_get_dir_string(0xe);
            sprintf(P(s, 0x6c), "%s%s", dir, buf);
            sprintf(P(s, 0x68), "shp1");
            if (DAT_005c375c == 2)
                DAT_005c375c = 1;
            else
                DAT_005c375c = 2;
            return 1;
        }
        vw_car_names_downloaded(s, g_scenecar2, (char *)&DAT_005a9aa4, "shp1");
        return 1;
    }
    if (mode == 6) {
        sprintf(buf, "T%02d.qfs", (&g_slide_names)[g_track]);
        dir = main_get_dir_string(0xe);
        sprintf(P(s, 0x64), "%s%s", dir, buf);
        sprintf(P(s, 0x6c), P(s, 0x64));
        P(s, 0x68) = 0;
        return 1;
    }
    if (mode == 7) {
        dir = main_get_dir_string(0xe);
        sprintf(P(s, 0x64), "%sblack.qfs", dir);
        P(s, 0x68) = 0;
        return 1;
    }
    car = idx;
    if (car < 0)
        return 0;
    if (car < 0)
        hook_stub_identity_a(&DAT_005a9af6);     /* "ANNE FIX ME!!!" (dead: car >= 0 here) */
    if (cardb_flag_0x04(car) == 0) {
        vw_car_names_local(s, car, "shp1");
        return 1;
    }
    vw_car_names_downloaded(s, car, (char *)&DAT_005a9b29, "shp1");
    return 1;
}

/* marks the 2x2 block of tiles of one camera quadrant (1..4) as fading in with that camera's row */
/* 0x53fbd0 */
int vidwall_set_quadrant_cameras(int quadrant)
{
    int ret = quadrant - 1;
    int i, j, j0, j1, i0, i1, rowoff;
    char *t;

    switch (quadrant - 1) {
    case 0: j0 = 0; j1 = 2; i0 = 0; i1 = 2; rowoff = g_cam_loaded1; break;
    case 1: j0 = 2; j1 = 4; i0 = 0; i1 = 2; rowoff = g_cam_loaded2; break;
    case 2: j0 = 0; j1 = 2; i0 = 2; i1 = 4; rowoff = g_cam_loaded3; break;
    case 3: j0 = 2; j1 = 4; i0 = 2; i1 = 4; rowoff = g_cam_loaded4; break;
    default: return ret;
    }
    for (j = j0; j < j1; j++) {
        for (i = i0; i < i1; i++) {
            t = TILE(i, j);
            T_FADING(t) = 1;
            T_STEP(t) = 0;
            T_STATE_B(t) = 0;
            T_ROWOFF(t) = rowoff;
        }
        ret = j;
    }
    return ret;
}

/* draws one cell of the wall with alpha = alpha * step / 0x18 (fade over 0x18 frames) */
/* 0x53ff40 */
void vidwall_draw_cell_fade(int step, int col, int row, int yoff)
{
    int a = (g_wall_alpha * step) / 0x18;

    vidwall_draw_tile_grid(col, row, col * 0x60 + 0xf9, yoff * 0x5a + 0x3c, 1, 1, a * 0x1000000 + 0xffffff);
}

/* loads %shud.qfs (dir 0xb) and uploads its first image (4x4 cells) into the texture table */
/* 0x53ffc0 */
void vidwall_load_hud_images(int reuse)
{
    char name[256];
    void *saved = g_cached_qfs;
    int *tag;
    unsigned int *img;
    char *dir = main_get_dir_string(0xb);

    sprintf(name, "%shud.qfs", dir);
    g_cached_qfs = file_load_with_default_ext(name, 0x10);
    if (g_conntype == 1)
        tag = (int *)&DAT_005a9b6a;
    else
        tag = (int *)&DAT_005a9b6f;
    img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tag));
    vidwall_upload_image_tiles(img, 0, g_wall_row_base, 4, 4, reuse);
    if (reuse == 0)
        vidwall_upload_image_tiles(img, 0, 4, 4, 4, 0);
    if (g_cached_qfs != 0)
        mem_free(g_cached_qfs);
    g_cached_qfs = saved;
}

/* loads %scam.qfs and uploads the cam%d images of the four camera slots (which = 0 all, 1..4) */
/* 0x5400a0 */
void vidwall_load_camera_images(int reuse, int which)
{
    int tagbuf[2];
    char name[256];
    void *saved = g_cached_qfs;
    unsigned int *img;
    char *dir = main_get_dir_string(0xe);

    sprintf(name, "%scam.qfs", dir);
    g_cached_qfs = file_load_with_default_ext(name, 0x10);
    switch (which) {
    case 0:
        g_cam_loaded1 = reuse * (g_cam_loaded1 == 0 ? 4 : 0);
        g_cam_loaded2 = reuse * (g_cam_loaded2 == 0 ? 4 : 0);
        g_cam_loaded3 = reuse * (g_cam_loaded3 == 0 ? 4 : 0);
        g_cam_loaded4 = reuse * (g_cam_loaded4 == 0 ? 4 : 0);
        hook_stub_return_arg3(0xe, 1, &DAT_005a9bca);
        sprintf((char *)tagbuf, "cam%d", g_cam_slot0);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 0, g_cam_loaded1, 2, 2, reuse);
        if (reuse == 0) {
            hook_stub_return_arg3(0xe, 1, &DAT_005a9bdd);
            vidwall_upload_image_tiles(img, 0, g_cam_loaded1 + 4, 2, 2, reuse);
        }
        sprintf((char *)tagbuf, "cam%d", g_cam_slot1);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 2, g_cam_loaded2, 2, 2, reuse);
        if (reuse == 0) {
            hook_stub_return_arg3(0xe, 1, &DAT_005a9bf1);
            vidwall_upload_image_tiles(img, 2, g_cam_loaded2 + 4, 2, 2, reuse);
        }
        sprintf((char *)tagbuf, "cam%d", g_cam_slot2);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 0, g_cam_loaded3 + 2, 2, 2, reuse);
        if (reuse == 0) {
            hook_stub_return_arg3(0xe, 1, &DAT_005a9c05);
            vidwall_upload_image_tiles(img, 0, g_cam_loaded3 + 6, 2, 2, reuse);
        }
        sprintf((char *)tagbuf, "cam%d", g_cam_slot3);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 2, g_cam_loaded4 + 2, 2, 2, reuse);
        if (reuse == 0) {
            hook_stub_return_arg3(0xe, 1, &DAT_005a9c19);
            vidwall_upload_image_tiles(img, 2, g_cam_loaded4 + 6, 2, 2, reuse);
        }
        break;
    case 1:
        g_cam_loaded1 = reuse * (g_cam_loaded1 == 0 ? 4 : 0);
        hook_stub_return_arg3(0xe, 1, &DAT_005a9b7e);
        sprintf((char *)tagbuf, "cam%d", g_cam_slot0);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 0, g_cam_loaded1, 2, 2, reuse);
        break;
    case 2:
        g_cam_loaded2 = reuse * (g_cam_loaded2 == 0 ? 4 : 0);
        hook_stub_return_arg3(0xe, 1, &DAT_005a9b91);
        sprintf((char *)tagbuf, "cam%d", g_cam_slot1);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 2, g_cam_loaded2, 2, 2, reuse);
        break;
    case 3:
        g_cam_loaded3 = reuse * (g_cam_loaded3 == 0 ? 4 : 0);
        hook_stub_return_arg3(0xe, 1, &DAT_005a9ba4);
        sprintf((char *)tagbuf, "cam%d", g_cam_slot2);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 0, g_cam_loaded3 + 2, 2, 2, reuse);
        break;
    case 4:
        g_cam_loaded4 = reuse * (g_cam_loaded4 == 0 ? 4 : 0);
        hook_stub_return_arg3(0xe, 1, &DAT_005a9bb7);
        sprintf((char *)tagbuf, "cam%d", g_cam_slot3);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tagbuf));
        vidwall_upload_image_tiles(img, 2, g_cam_loaded4 + 2, 2, 2, reuse);
        break;
    }
    if (g_cached_qfs != 0)
        mem_free(g_cached_qfs);
    g_cached_qfs = saved;
}

/* loads the backdrop panel of the wall and uploads it as the images of the wall: for a 2-row wall
   (not "still only") the ccor1/hsv91 qfs of the current panel index; otherwise the qfs named by
   screen+0x64/0x6c (falling back to %slogo.qfs when it does not exist), with the tags screen+0x60 and
   screen+0x68. The previously loaded fsh (0x729290) is restored at the end.
   Original bug reproduced: when screen+0x64 (or screen+0x6c) is NULL nothing is loaded, the CURRENT fsh
   is freed and the saved-fsh local, which was never initialised, is written back into 0x729290.
   Callers always pass non-NULL name buffers, so this is not reachable in practice; here the local
   starts as 0. */
/* 0x5405e0 */
void vidwall_load_panel_image(void *screen, int reuse)
{
    char name[256];
    char *s = (char *)screen;
    void *saved = 0;
    unsigned int *img;
    char *dir;
    char *panel;

    if (g_wall_still_only == 0 && g_wall_layout == 2) {
        saved = g_cached_qfs;
        if (g_wall_variant4 == 0)
            panel = &DAT_005c3568 + g_wall_panel_idx * 6;     /* "ccor1" table */
        else
            panel = &DAT_005c34a0 + g_wall_panel_idx * 6;     /* "hsv91" table */
        dir = main_get_dir_string(0xe);
        sprintf(name, "%s%s.qfs", dir, panel);
        g_cached_qfs = file_load_with_default_ext(name, 0x10);
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)&DAT_005a9c39));
        vidwall_upload_image_tiles(img, 0, g_wall_row_base, 4, (int)g_wall_layout * 2, reuse);
        if (reuse == 0)
            vidwall_upload_image_tiles(img, 0, (int)g_wall_layout * 2, 4, (int)g_wall_layout * 2, 0);
        if (g_cached_qfs != 0)
            mem_free(g_cached_qfs);
        g_cached_qfs = saved;
        return;
    }
    if (P(s, 0x68) != 0) {
        if (P(s, 0x6c) != 0) {
            saved = g_cached_qfs;
            if (file_exists(P(s, 0x6c)) == 0) {
                /* the original passes a 4th (unused) argument: screen+0x64 */
                ((vw_hook4_fn)hook_stub_return_arg3)(0xe, 1, (char *)&DAT_005a9c3e, P(s, 0x64));
                dir = main_get_dir_string(0xe);
                sprintf(P(s, 0x6c), "%slogo.qfs", dir);
            }
            g_cached_qfs = file_load_with_default_ext(P(s, 0x6c), 0x10);
        }
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)P(s, 0x68)));
        if (img == 0)
            img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)P(s, 0x60)));
        vidwall_upload_image_tiles(img, 0, g_wall_row_base, 4, (int)g_wall_layout * 2, reuse);
        if (reuse == 0)
            vidwall_upload_image_tiles(img, 0, (int)g_wall_layout * 2, 4, (int)g_wall_layout * 2, 0);
    } else {
        if (P(s, 0x64) != 0) {
            saved = g_cached_qfs;
            if (file_exists(P(s, 0x64)) == 0) {
                dir = main_get_dir_string(0xe);
                sprintf(P(s, 0x64), "%slogo.qfs", dir);
            }
            hook_stub_return_arg3(0xe, 1, &DAT_005a9c6e);
            g_cached_qfs = file_load_with_default_ext(P(s, 0x64), 0x10);
        }
        img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)P(s, 0x60)));
        vidwall_upload_image_tiles(img, 0, g_wall_row_base, 4, (int)g_wall_layout * 2, reuse);
        if (reuse == 0)
            vidwall_upload_image_tiles(img, 0, (int)g_wall_layout * 2, 4, (int)g_wall_layout * 2, 0);
    }
    if (g_cached_qfs != 0)
        mem_free(g_cached_qfs);
    g_cached_qfs = saved;
}

/* default backdrop panel (shp1 images of a temporary screen); returns its argument */
/* 0x5408e0 */
void *vidwall_init_default_panel(void *arg)
{
    char *p;
    int v = g_opt_d04;

    if (v < 5) {
        g_wall_alpha = 0x7d;
        DAT_008b0f88 = 0x7d;
    } else {
        DAT_008b0f88 = 0xff;
        g_wall_alpha = 0xff;
    }
    if (v == 0 || g_opt_d00 == 0) {
        p = vw_alloc_tmp((char *)&DAT_005a9c77, (char *)&DAT_005a9c78, (char *)&DAT_005a9c79, (char *)&DAT_005a9c7a, (char *)&DAT_005a9c7b);
        sprintf(P(p, 0x60), "shp1");
        sprintf(P(p, 0x68), "");
        sprintf(P(p, 0x64), "");
        sprintf(P(p, 0x6c), "");
        g_wall_alpha = 0xff;
        DAT_008b0f88 = 0xff;
        vidwall_load_panel_image(p, DAT_008b0f98);
        vw_free_tmp(p);
    }
    return arg;
}

/* temporary screen, reset tiles, image names for mode 6 and load the panel image */
/* 0x540ac0 */
int vidwall_show_mode6(void)
{
    char *p = vw_alloc_tmp((char *)&DAT_005a9c84, (char *)&DAT_005a9c85, (char *)&DAT_005a9c86, (char *)&DAT_005a9c87, (char *)&DAT_005a9c88);

    vidwall_reset_tiles(1);
    vidwall_build_image_names(p, 6, 0);
    vidwall_load_panel_image(p, 1);
    vw_free_tmp(p);
    return 1;
}

/* like show_mode6, then registers the four T%d_0x.mad movies of the selected track */
/* 0x540c10 */
void vidwall_show_track_movies(void)
{
    char buf[16];
    char *p = vw_alloc_tmp((char *)&DAT_005a9c89, (char *)&DAT_005a9c8a, (char *)&DAT_005a9c8b, (char *)&DAT_005a9c8c, (char *)&DAT_005a9c8d);

    g_wall_movie_sel = 4;
    vidwall_reset_tiles(1);
    vidwall_build_image_names(p, 6, 0);
    vidwall_load_panel_image(p, 1);
    sprintf(buf, "T%d_00.mad", (&g_slide_names)[g_track]);
    madstrm_register_movie(0, buf, 2, 2, 2);
    sprintf(buf, "T%d_01.mad", (&g_slide_names)[g_track]);
    madstrm_register_movie(1, buf, 2, 2, 2);
    sprintf(buf, "T%d_02.mad", (&g_slide_names)[g_track]);
    madstrm_register_movie(2, buf, 2, 2, 2);
    sprintf(buf, "T%d_03.mad", (&g_slide_names)[g_track]);
    madstrm_register_movie(3, buf, 2, 2, 2);
    vw_free_tmp(p);
}

/* starts movie slot 'movie' on the wall (mode 7 panel = black) */
/* 0x540e30 */
int vidwall_start_movie(int movie)
{
    char *p;

    hook_stub_return_arg3(0xe, 1, &DAT_005a9cba);
    p = vw_alloc_tmp((char *)&DAT_005a9cce, (char *)&DAT_005a9ccf, (char *)&DAT_005a9cd0, (char *)&DAT_005a9cd1, (char *)&DAT_005a9cd2);
    if (movie != 0)
        madstrm_close_all_movies();
    vidwall_reset_tiles(1);
    vidwall_build_image_names(p, 7, 0);
    vidwall_load_panel_image(p, 1);
    madstrm_open_movie(movie, 1, g_wall_row_base);
    g_wall_movie_on = 1;
    g_wall_movie_sel = movie;
    vw_free_tmp(p);
    return 0;
}

/* show the image names of mode 5 (no callers); returns its argument */
/* 0x540fc0 */
int vidwall_show_mode5(int arg)
{
    char *p = vw_alloc_tmp((char *)&DAT_005a9cd3, (char *)&DAT_005a9cd4, (char *)&DAT_005a9cd5, (char *)&DAT_005a9cd6, (char *)&DAT_005a9cd7);

    vidwall_reset_tiles(1);
    vidwall_build_image_names(p, 5, 0);
    vidwall_load_panel_image(p, 1);
    vw_free_tmp(p);
    return arg;
}

/* "select" handlers: on event 9 with screen+0x5c set, rebuild the wall for mode 5/4/1/2/3 */
/* 0x541110 */
int vidwall_on_select_mode5(void *screen, int event)
{
    char *p;

    if (event == 9 && *(void **)PSLOT(MenuEntry, screen, 0x5c) != 0   /* a pointer slot of the widget (R09b T11) */) {
        p = vw_alloc_tmp((char *)&DAT_005a9cd8, (char *)&DAT_005a9cd9, (char *)&DAT_005a9cda, (char *)&DAT_005a9cdb, (char *)&DAT_005a9cdc);
        vidwall_reset_tiles(1);
        vidwall_build_image_names(p, 5, 0);
        vidwall_load_panel_image(p, 1);
        vw_free_tmp(p);
    }
    return 1;
}

/* 0x541270 */
int vidwall_on_select_mode4(void *screen, int event)
{
    char *p;

    if (event == 9 && *(void **)PSLOT(MenuEntry, screen, 0x5c) != 0   /* a pointer slot of the widget (R09b T11) */) {
        p = vw_alloc_tmp((char *)&DAT_005a9cdd, (char *)&DAT_005a9cde, (char *)&DAT_005a9cdf, (char *)&DAT_005a9ce0, (char *)&DAT_005a9ce1);
        vidwall_reset_tiles(1);
        vidwall_build_image_names(p, 4, 0);
        vidwall_load_panel_image(p, 1);
        vw_free_tmp(p);
    }
    return 1;
}

/* 0x5413d0 */
int vidwall_on_select_mode1(void *screen, int event)
{
    char *p;

    if (event == 9 && *(void **)PSLOT(MenuEntry, screen, 0x5c) != 0   /* a pointer slot of the widget (R09b T11) */) {
        p = vw_alloc_tmp((char *)&DAT_005a9ce2, (char *)&DAT_005a9ce3, (char *)&DAT_005a9ce4, (char *)&DAT_005a9ce5, (char *)&DAT_005a9ce6);
        vidwall_reset_tiles(1);
        vidwall_build_image_names(p, 1, 0);
        vidwall_load_panel_image(p, 1);
        vw_free_tmp(p);
    }
    return 1;
}

/* 0x541530 */
int vidwall_on_select_mode2(void *screen, int event)
{
    char *p;

    if (event == 9 && *(void **)PSLOT(MenuEntry, screen, 0x5c) != 0   /* a pointer slot of the widget (R09b T11) */) {
        p = vw_alloc_tmp((char *)&DAT_005a9ce7, (char *)&DAT_005a9ce8, (char *)&DAT_005a9ce9, (char *)&DAT_005a9cea, (char *)&DAT_005a9ceb);
        vidwall_reset_tiles(1);
        vidwall_build_image_names(p, 2, 0);
        vidwall_load_panel_image(p, 1);
        vw_free_tmp(p);
    }
    return 1;
}

/* 0x541690 */
int vidwall_on_select_mode3(void *screen, int event)
{
    char *p;

    if (event == 9 && *(void **)PSLOT(MenuEntry, screen, 0x5c) != 0   /* a pointer slot of the widget (R09b T11) */) {
        p = vw_alloc_tmp((char *)&DAT_005a9cec, (char *)&DAT_005a9ced, (char *)&DAT_005a9cee, (char *)&DAT_005a9cef, (char *)&DAT_005a9cf0);
        vidwall_reset_tiles(1);
        vidwall_build_image_names(p, 3, *(int *)((char *)screen + 0xe4) - 5);
        vidwall_load_panel_image(p, 1);
        vw_free_tmp(p);
    }
    return 1;
}

/* camera selection: reload that camera's images, then mark its quadrant; return the argument */
/* 0x541800 */
int vidwall_select_camera1(int arg)
{
    vidwall_load_camera_images(1, 1);
    vidwall_set_quadrant_cameras(1);
    return arg;
}

/* 0x541840 */
int vidwall_select_camera2(int arg)
{
    vidwall_load_camera_images(1, 2);
    vidwall_set_quadrant_cameras(2);
    return arg;
}

/* 0x541880 */
int vidwall_select_camera3(int arg)
{
    vidwall_load_camera_images(1, 3);
    vidwall_set_quadrant_cameras(3);
    return arg;
}

/* 0x5418c0 */
int vidwall_select_camera4(int arg)
{
    vidwall_load_camera_images(1, 4);
    vidwall_set_quadrant_cameras(4);
    return arg;
}

/* 0x541900 */
int vidwall_return_arg_a(int arg)
{
    return arg;
}

/* sets up the wall for a frontend screen: allocates the four name buffers (screen+0x60/68/64/6c), reads
   layout/mode, loads the panel/hud/camera images, registers the track movies of mode 4, creates the
   two border textures (tags "splb"/"scrb"... from the current fsh) and frees the name buffers again.
   The original passes the address of an uninitialised local to madstrm_clear_movie_slots (which
   ignores its argument); the unused 'clr' here is the same thing. */
/* 0x541920 */
void vidwall_init_screen(void *screen)
{
    char *s = (char *)screen;
    char buf[16];
    int clr;
    int idx;
    unsigned int *img;

    g_wall_variant4 = platform_is_variant_4();
    g_wall_panel_idx = g_wall_panel_idx + 1;
    if (g_wall_variant4 != 0) {
        if (g_wall_panel_idx >= 0x21)
            g_wall_panel_idx = 0;
    } else if (g_wall_panel_idx >= 0x1d) {
        g_wall_panel_idx = 0;
    }
    P(s, 0x60) = mem_alloc((char *)&DAT_005a9cf1, 5, 0x10);
    P(s, 0x68) = mem_alloc((char *)&DAT_005a9cf2, 5, 0x10);
    P(s, 0x64) = mem_alloc((char *)&DAT_005a9cf3, 0x104, 0x10);
    P(s, 0x6c) = mem_alloc((char *)&DAT_005a9cf4, 0x104, 0x10);
    *(unsigned char *)(s + 8) |= 0x10;
    vidwall_setup_layout(screen);
    g_wall_movie_on = 0;
    DAT_008b0f94 = cardb_get_count() - DAT_005b31d4;
    if (g_wall_mode == 5 || g_wall_mode == 8) {
        DAT_008b0f88 = 0x7d;
        g_wall_alpha = 0x7d;
    } else {
        DAT_008b0f88 = 0xff;
        g_wall_alpha = 0xff;
    }
    if (*(short *)(s + 0x5e) == 0) {
        *(short *)(s + 0x5e) = 1;
        g_wall_still_only = 0;
    } else if (*(short *)(s + 0x5e) == 5) {
        g_wall_still_only = 1;
    } else {
        g_wall_still_only = 0;
    }
    DAT_008b0f98 = 0;
    if (*(short *)(s + 0x5e) == 3)
        vidwall_init_default_panel(screen);
    DAT_008b0f98 = 1;
    if (g_wall_mode == 3 || g_wall_mode == 7) {
        if (g_wall_mode == 3)
            vidwall_load_camera_images(0, 0);
        else
            vidwall_load_hud_images(0);
    } else if (g_wall_still_only == 0 && g_wall_layout == 2) {
        vidwall_load_panel_image(screen, 0);
    } else {
        if (g_opt_d04 != 0)
            idx = g_bd0 - 5;
        else
            idx = -1;
        if (vidwall_build_image_names(screen, *(short *)(s + 0x5e), idx) != 0)
            vidwall_load_panel_image(screen, 0);
    }
    if ((g_wall_layout == 2 || g_wall_mode == 4) && g_wall_still_only == 0) {
        madstrm_clear_movie_slots(&clr);
        if (g_wall_mode == 4) {
            if (g_track > 0x11)
                g_track = g_wall_still_only;
            sprintf(buf, "T%d_00.mad", (&g_slide_names)[g_track]);
            madstrm_register_movie(0, buf, 2, 2, 2);
            sprintf(buf, "T%d_01.mad", (&g_slide_names)[g_track]);
            madstrm_register_movie(1, buf, 2, 2, 2);
            sprintf(buf, "T%d_02.mad", (&g_slide_names)[g_track]);
            madstrm_register_movie(2, buf, 2, 2, 2);
            sprintf(buf, "T%d_03.mad", (&g_slide_names)[g_track]);
            madstrm_register_movie(3, buf, 2, 2, 2);
        }
    }
    g_wall_movie_sel = 4;
    img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)&DAT_005a9d21));
    if (img != 0)
        thrashed_create_texture_from_image(&g_tex_corner, img, 0x20, 7);
    img = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, (int *)&DAT_005a9d26));
    if (img != 0)
        thrashed_create_texture_from_image(&g_tex_edge, img, 0x20, 7);
    if (P(s, 0x60) != 0)
        mem_free(P(s, 0x60));
    P(s, 0x60) = 0;
    if (P(s, 0x68) != 0)
        mem_free(P(s, 0x68));
    P(s, 0x68) = 0;
    if (P(s, 0x64) != 0)
        mem_free(P(s, 0x64));
    P(s, 0x64) = 0;
    if (P(s, 0x6c) != 0)
        mem_free(P(s, 0x6c));
    P(s, 0x6c) = 0;
}

/* 0x541d10 */
int vidwall_return_arg_b(int arg)
{
    return arg;
}

/* 0x541d30 */
int vidwall_close_movies(int arg)
{
    madstrm_close_all_movies();
    return arg;
}

/* per-frame update of the wall: while the 2-row wall has no movie it counts frames (0x82: starts the
   intro movies of the random layout; 300: next backdrop panel); the tiles of the intro are shown one by
   one (random pick, falling back to the first shown tile after 6 misses), every cell with a state is
   drawn, the cells that fade in advance their step, then the movie playback, the credits (mode 8),
   the grid lines and the frame. Returns 0. */
/* 0x541d50 */
int vidwall_update(int arg1, int arg2)
{
    int i = 0, j = 0, ci = 0, cj = 0;
    int flag;
    char *t;

    (void)arg1;
    (void)arg2;
    if (menu_is_editing_text() != 0)
        g_wall_alpha = 0x7d;
    else
        g_wall_alpha = DAT_008b0f88;
    if (g_wall_still_only == 0 && g_wall_layout == 2 && g_wall_fill_flag == 0 && g_wall_mode != 3 && g_wall_mode != 7) {
        g_wall_timer = g_wall_timer + 1;
        if (g_wall_movie_on == 0 && g_wall_timer / 0x82 == 1) {
            vidwall_reset_tiles(1);
            hook_stub_return_arg3(0xe, 1, &DAT_005a9d2b);
            for (i = 0; i < 4; i++) {
                for (j = 0; j < 4; j++) {
                    T_SHOWN(TILE(i, j)) = 0;
                    T_ROWOFF(TILE(i, j)) = g_wall_row_base;
                }
            }
            /* j is reused as the counter of the six cells of the selected intro layout */
            for (j = 0; j < 6; j++) {
                t = TILE((&g_wall_movie_tbl)[g_wall_rand_sel * 12 + j * 2 + 1], (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + j * 2]);
                T_SHOWN(t) = 1;
                T_ROWOFF(t) = (int)g_wall_layout * 2 * (g_wall_row_base == 0);
            }
            g_wall_fill_flag = 1;
            g_wall_movie_on = 1;
            vidwall_load_panel_image(0, 1);
            madstrm_open_movie(0, (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + 0], g_wall_row_base + (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + 1]);
            madstrm_open_movie(1, (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + 8], (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + 9] + g_wall_row_base);
            madstrm_open_movie(2, (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + 10], (&g_wall_movie_tbl)[g_wall_rand_sel * 12 + 11] + g_wall_row_base);
        }
        if (g_wall_timer / 300 == 1) {
            vidwall_reset_tiles(1);
            g_wall_panel_idx = g_wall_panel_idx + 1;
            g_wall_timer = 0;
            if (g_wall_variant4 != 0) {
                if (g_wall_panel_idx >= 0x21)
                    g_wall_panel_idx = 0;
            } else if (g_wall_panel_idx >= 0x1d) {
                g_wall_panel_idx = 0;
            }
            vidwall_load_panel_image(0, 1);
        }
    }
    if (g_wall_fill_flag == 1) {
        flag = 1;
        for (i = 0; i < g_wall_rows; i++) {
            for (j = 0; j < 4; j++) {
                if (T_SHOWN(TILE(i, j)) != 0) {
                    flag = 0;
                    break;
                }
            }
            if (flag == 0)
                break;
        }
        cj = j;
        ci = i;
        if (flag != 0) {
            g_wall_fill_flag = 0;
        } else {
            j = rand_step() & 3;
            i = rand_step() % (unsigned int)g_wall_rows;
            t = TILE(i, j);
            if (T_SHOWN(t) != 0) {
                T_STATE_B(t) = 0;
                T_FADING(t) = 1;
                T_SHOWN(t) = 0;
                T_ROWOFF(t) = g_wall_row_base;
            } else {
                g_wall_timer = g_wall_timer + 1;
                if (g_wall_timer > 5) {
                    g_wall_timer = 0;
                    if (cj < 4 && ci < 4) {
                        t = TILE(ci, cj);
                        T_STATE_B(t) = 0;
                        T_FADING(t) = 1;
                        T_SHOWN(t) = 0;
                        T_ROWOFF(t) = g_wall_row_base;
                    }
                }
            }
        }
    }
    for (i = 0; i < g_wall_rows; i++) {
        for (j = 0; j < 4; j++) {
            t = TILE(i, j);
            if (T_STATE_B(t) != 0)
                vidwall_draw_tile_grid(j, i + T_ROWOFF(t), j * 0x60 + 0xf9, i * 0x5a + 0x3c, 1, 1,
                                       ((unsigned int)g_wall_alpha << 24) + 0xffffff);
            if (T_FADING(t) != 0) {
                vidwall_draw_cell_fade(T_STEP(t), j, i + T_ROWOFF(t), i);
                T_STEP(t) = T_STEP(t) + 1;
                if (T_STEP(t) > 0x18) {
                    T_STATE_B(t) = 1;
                    T_FADING(t) = 0;
                }
            }
        }
    }
    if (g_wall_movie_on != 0)
        madstrm_update_playback();
    if (g_wall_mode == 8)
        ui_credits_draw(0xf9, 0x3c, 0x60, 0x5a);
    vidwall_draw_grid_lines();
    if (g_wall_mode == 8)
        ui_credits_draw_scroll_text(0xf9, 0x3c, 0x180, 0x168);
    if ((g_render_flags & 1) == 0)
        vidwall_draw_frame();
    return 0;
}
