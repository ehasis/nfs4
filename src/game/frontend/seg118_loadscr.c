/* seg118: loading screen (loadscr_*): track slide tiles, status text, progress bar. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* globals of the loading screen / renderer / THRASH */

typedef void (*fn_void_uint)(unsigned int);
void gfx_fill_clip_rect(int);
#define FUN_00551990(a)    ((fn_void_uint)(uintptr_t)gfx_fill_clip_rect)(a)    /* fillspan rect setup wrapper */
typedef void (__stdcall *thrash_void_fn)(void);
typedef void (__stdcall *thrash_win_fn)(int);
#define THRASH_FLUSHWINDOW ((thrash_void_fn)p_THRASH_flushwindow)
#define THRASH_PAGEFLIP    ((thrash_void_fn)p_THRASH_pageflip)
#define THRASH_CLEARWINDOW ((thrash_void_fn)p_THRASH_clearwindow)
#define THRASH_SYNC        ((thrash_win_fn)p_THRASH_sync)
#define THRASH_WINDOW      ((thrash_win_fn)p_THRASH_window)

/* x87 control word handling, as inlined by the original compiler (fwait/finit/fldcw/fstcw) */

/* after the loading screen: remember the x87 control word and switch to the game's (24-bit) one */
static void loadscr_fpu_restore(void)
{
    cc_fpu_init_store_w(&g_cw_cur);
    g_cw_saved = g_cw_cur;
    g_cw_cur = g_cw_saved & 0xfffff0ffu;
    cc_fpu_load_w(&g_cw_cur);
}

/* if the redraw flag is set: clears it and draws the " ... %s" status line, then flips */
/* 0x4e74b0 */
void loadscr_draw_status_text(void)
{
    int x, y, w, h;
    CC_F32 float fw, fh;
    char buf[256];
    char *text;

    if (g_loadscr_redraw != 0) {
        screen_rect_get((&g_screen_rect), &x, &y, &w, &h);
        fw = w * 0.0015625f;
        fh = h * 0.0020833334f;
        g_loadscr_redraw = 0;
        render_set_states_default_a();
        font_set_scale(g_scale_b);
        g_font_color = 0xffb3b3b3u;
        g_font_no_draw = 0;
        if (g_conntype > 1 && g_net != 2) {
            text = text_get(0x346);
            sprintf(buf, " ... %s", text);
        } else {
            text = text_get(0x31f);
            sprintf(buf, " ... %s", text);
        }
        font_draw_text(buf, (int)(fw * 8.0f), (int)(fh * 430.0f + fh * 15.0f));
        font_flush_queued_text();
        THRASH_FLUSHWINDOW();
        THRASH_PAGEFLIP();
    }
}

/* draws the 20x15 grid of 32px slide tiles scaled to the screen, then the loading text */
/* 0x4e75d0 */
void loadscr_draw_slide(void)
{
    int x, y, w, h, i, j;
    int ix, iy, iw, ih;
    CC_F32 float fw, fh, x0, y0, w0, h0;
    char buf[256];
    char *text;

    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(0x2bf, 3);
    g_loadscr_redraw = 1;
    screen_rect_get((&g_screen_rect), &x, &y, &w, &h);
    fw = w * 0.0015625f;
    fh = h * 0.0020833334f;
    render_set_states_default_c();
    for (i = 0; i < 20; i++) {
        for (j = 0; j < 15; j++) {
            x0 = (float)floor((double)i * 32.0 * fw);
            y0 = (float)floor((double)j * 32.0 * fh);
            w0 = (float)ceil(fw * 32.0);
            h0 = (float)ceil(fh * 32.0);
            ih = (int)h0;
            iw = (int)w0;
            iy = (int)y0;
            ix = (int)x0;
            thrashed_draw_texture_rect((&g_slide_tiles)[(i * 15 + j) * 3 + 1], ix, iy, iw, ih, 0xffffffffu);
        }
    }
    font_set_scale(g_scale_b);
    g_font_color = 0xffb3b3b3u;
    g_font_no_draw = 0;
    if (g_net == 0 && g_conntype > 1) {
        text = text_get(0xed);
        sprintf(buf, "%s", text);
    } else {
        text = text_get(0x17b);
        sprintf(buf, "%s", text);
    }
    g_loadscr_textw = font_draw_text(buf, (int)(fw * 8.0f), (int)(fh * 430.0f));
    /* the first store (rounded to float) is read back and multiplied by 640/screen_w */
    g_loadscr_barx = fw * 8.0f + g_loadscr_textw + fw * 100.0f;
    g_loadscr_barx = 640.0f / (float)g_scr_w * g_loadscr_barx;
    font_flush_queued_text();
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(0x2bf, 0);
}

/* decodes the slide image into a 640x480 surface and cuts it into 20x15 textures of 32x32 */
/* 0x4e7860 */
void loadscr_build_slide_tiles(unsigned int *image)
{
    unsigned int *tile, *full;
    int i, j;

    g_loadscr_redraw = 1;
    memclear((&g_slide_tiles), 0xe10);
    render_set_states_default_c();
    tile = surf_alloc(0x20, 0x20, 0x10, 0x10);
    gfx_set_surface(tile);
    FUN_00551990(img_color_to_pixel(0xff000000u));
    full = surf_alloc(0x280, 0x1e0, 0x10, 0x10);
    gfx_set_surface(full);
    FUN_00551990(g_surface_bpp == 8 ? 0xffu : 0u);
    gfx_draw_sprite(image, 0, 0);
    for (i = 0; i < 20; i++) {
        for (j = 0; j < 15; j++) {
            img_set_dims(*(char **)PSLOT(SoftSurf, tile, 0x20), i << 5, j << 5);   /* SoftSurf +0x20: the image */
            texture_load_named_texture(NULL, *(char **)PSLOT(SoftSurf, tile, 0x20), 0x20, &(&g_slide_tiles)[(i * 15 + j) * 3], 0);
        }
    }
    surf_free(tile);
    gfx_reset_surface();
    surf_free(full);
}

/* loads <dir>Slides\T<track>_00.qfs, builds the tiles and shows the slide in 3 frames */
/* 0x4e79b0 */
void loadscr_show_slide(void)
{
    char path[260];
    void *data;
    unsigned int *entry;

    if ((*(unsigned int *)&g_load_abort) == 0) {
        cc_fpu_init_load_w(&g_cw_saved);
        sprintf(path, "%sSlides\\T%d_%02d.qfs", main_get_dir_string(0xb), (&g_slide_names)[g_track], (*(unsigned int *)&g_load_abort));
        data = file_load_with_default_ext(path, 0x10);
        entry = (unsigned int *)(fsh_find_entry_by_tag(data, (int *)"back"));
        render_reset_textures();
        hud_load_font();
        loadscr_build_slide_tiles(entry);
        if (data != NULL)
            mem_free(data);
        render_present_frame(0, 0);
        THRASH_CLEARWINDOW();
        loadscr_draw_slide();
        render_inc_frame_counter();
        render_present_frame(1, 1);
        THRASH_CLEARWINDOW();
        loadscr_draw_slide();
        render_inc_frame_counter();
        render_present_frame(1, 1);
        THRASH_CLEARWINDOW();
        loadscr_draw_slide();
        render_inc_frame_counter();
        render_reset_textures();
        loadscr_fpu_restore();
    }
}

/* scales the 4 quad vertices (x,y) from 640x480 to the screen size */
/* 0x4e7ad0 */
void loadscr_scale_quad_to_screen(float *p0, float *p1, float *p2, float *p3)
{
    int x, y, w, h;
    CC_F32 float sx, sy;

    screen_rect_get((&g_screen_rect), &x, &y, &w, &h);
    sx = w * 0.0015625f;
    sy = h * 0.0020833334f;
    p0[0] = p0[0] * sx;
    p0[1] = p0[1] * sy;
    p1[0] = p1[0] * sx;
    p1[1] = p1[1] * sy;
    p2[0] = p2[0] * sx;
    p2[1] = p2[1] * sy;
    p3[0] = p3[0] * sx;
    p3[1] = p3[1] * sy;
}

/* clip outcode of a screen vertex v (8 dwords): bit0/1 = x below/above, bit2/3 = y, 0x10 = w out of range */
static void loadscr_vertex_outcode(unsigned int *v)
{
    unsigned int code;

    if ((v[3] & 0x80000000u) == 0 && (int)v[3] < g_clip_zmax) {
        code = 0;
        if ((v[1] & 0x80000000u) == 0 && (int)v[1] >= g_oc_ymin) {
            if ((int)v[1] > g_oc_ymax)
                code |= 4;
        } else {
            code |= 8;
        }
        if ((v[0] & 0x80000000u) == 0 && (int)v[0] >= g_oc_xmin) {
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

/* draws the progress bar quad (from barx to 615 in 640x480 space) for progress 0..100, in 2 frames */
/* 0x4e7b80 */
void loadscr_draw_progress_bar(float progress)
{
    unsigned int *v = &DAT_005bcf30;   /* 4 vertices, 8 dwords each */
    float *vf = (float *)v;
    CC_F32 float barx, edge;
    int n1, n2;

    timer_dispatch(0);
    if (g_loadscr_redraw != 0) {
        THRASH_SYNC(0);
        THRASH_WINDOW(2);
        cc_fpu_init_load_w(&g_cw_saved);
        if (progress >= 93.0)       /* 93.0 and up: forced to 101 (original quirk) */
            progress = 101.0f;
        progress = progress * 0.01;
        barx = g_loadscr_barx;
        edge = 615.0f;
        vf[0] = barx;
        v[1] = 0x43da8000u;
        v[9] = 0x43da8000u;
        v[17] = 0x43dd8000u;
        v[25] = 0x43dd8000u;
        vf[8] = (edge - barx) * progress + barx;
        vf[16] = (edge - barx) * progress + barx;
        vf[24] = barx;
        n1 = (int)((double)progress * 105.0);
        n2 = (int)((double)progress * 58.0);
        v[12] = ((unsigned int)0xffffffffu - ((unsigned int)n1 << 16)) - (unsigned int)n2;
        v[20] = v[12];
        loadscr_scale_quad_to_screen(&vf[0], &vf[8], &vf[16], &vf[24]);
        loadscr_vertex_outcode(&v[0]);
        loadscr_vertex_outcode(&v[8]);
        loadscr_vertex_outcode(&v[16]);
        loadscr_vertex_outcode(&v[24]);
        render_setstate(1, 0);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 1);
        clip_draw_quad(&v[0], &v[8], &v[16], &v[24]);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 0);
        THRASH_FLUSHWINDOW();
        THRASH_PAGEFLIP();
        THRASH_SYNC(0);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 1);
        clip_draw_quad(&v[0], &v[8], &v[16], &v[24]);
        if (((*(unsigned int *)&g_render_flags) & 1) != 0)
            render_setstate(6, 0);
        THRASH_FLUSHWINDOW();
        THRASH_PAGEFLIP();
        loadscr_fpu_restore();
    }
}

/* slide image "<dir>Slides\<locale>.qfs", entry "back": drawn through THRASH in 3 frames */
/* 0x4e7fa0 */
void loadscr_show_named_image(void)
{
    char path[256];
    void *data;
    int *entry;
    int slot;

    cc_fpu_init_load_w(&g_cw_saved);
    thrashed_init();
    strcpy(path, main_get_dir_string(0xb));
    strcat(path, "Slides\\");
    sprintf(path + strlen(path), "%s.qfs", gamedata_get_locale_string());
    data = file_load_with_default_ext(path, 0x10);
    if (data != NULL) {
        entry = (int *)(fsh_find_entry_by_tag(data, (int *)"back"));
        slot = (short)thrashed_load_image_into_atlas((unsigned int *)entry, 0);
        thrashed_begin_frame();
        thrashed_draw_image(slot, 0, 0);
        thrashed_end_frame();
        thrashed_begin_frame();
        thrashed_draw_image(slot, 0, 0);
        thrashed_end_frame();
        thrashed_begin_frame();
        thrashed_draw_image(slot, 0, 0);
        mem_free(data);
        thrashed_init();
    }
}
