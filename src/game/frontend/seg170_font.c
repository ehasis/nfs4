/* seg170: bitmap font front end (load/free, queued text, draw text, measuring, scale). */
#include "nfs4.h"

/* the font object of sfont_create, kept in an int of the data block (slots.tsv) */
#define FONT_OBJ (*(void **)&g_font_object)
#include <stdio.h>


/* queued text entry (12 bytes): colour, glyph size, sfont layout handle */
typedef struct FontQueued {
    unsigned int color;
    int size;
    DFIELD(void *, handle);     /* sfont layout record (pointer slot, R09a) */
} FontQueued;
#define g_font_queue ((FontQueued *)NFS4_BLK(g_font_queued_text))  /* in the data block: DPTR (ptr64) */

/* 0x52f400 */
void font_nop_a(void)
{
}

/* 0x52f410 */
void font_nop_b(void)
{
}

/* queue a text for later drawing (flush); ignored when the 0x1ff entry queue is full */
/* 0x52f420 */
void font_queue_text(float x, float y, char *text)
{
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (g_font_queued_count < 0x1ff) {
        g_font_queue[g_font_queued_count].size = cc_fistp(g_font_scale * DAT_0059f8ba);
        g_font_queue[g_font_queued_count].color = g_font_color | 0xff000000;
        DPTR(void *, g_font_queue[g_font_queued_count].handle) = sfont_queue_text(FONT_OBJ, x, y, 0, text);
        g_font_queued_count++;
        return;     /* original bug: the normal path leaves g_heap_default_flags at 0x10 */
    }
    g_heap_default_flags = saved;
}

/* destroy the font object and free the loaded .ffn data */
/* 0x52f4f0 */
void font_free(void)
{
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (FONT_OBJ != 0) {
        sfont_destroy(FONT_OBJ);   /* the original leaves EDX = 0x10, but sfont_destroy saves EDX and does not read it */
        FONT_OBJ = 0;
    }
    if (g_font_data != NULL) {
        mem_free(g_font_data);
        g_font_data = NULL;
    }
    g_heap_default_flags = saved;
}

/* load the 640 or 320 wide .ffn font depending on the screen width */
/* 0x52f560 */
void font_load(void)
{
    char name[0x100];
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    font_free();
    if (g_scr_w >= 400) {
        sprintf(name, "%s640.ffn", main_get_dir_string(3), &DAT_005b8460);
        g_font_is_320 = 0;
    } else {
        sprintf(name, "%s320.ffn", main_get_dir_string(3), &DAT_005b8460);
        g_font_is_320 = 1;
    }
    g_font_data = file_load_alloc(name, 0x10);
    if (g_font_data != NULL)
        FONT_OBJ = sfont_create(g_font_data);
    DAT_005b2bb0 -= 0x20000;
    sfont_set_param(FONT_OBJ, 6, 1);
    sfont_set_clip_rect(FONT_OBJ, 0, 0, (float)g_scr_w, (float)g_scr_h);
    g_heap_default_flags = saved;
}

/* draw text immediately at (x, y); returns its width */
/* 0x52f670 */
float font_draw_text(char *text, int x, int y)
{
    float mx = 0, my = 0, mw = 0, mh = 0;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (text == NULL) {
        g_heap_default_flags = saved;
        return 0;
    }
    if (*text == 0) {
        g_heap_default_flags = saved;
        return 0;
    }
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8d2));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8d2));
    sfont_measure_text(FONT_OBJ, text, &mx, &my, &mw, &mh);
    if (g_font_no_draw == 0) {
        sfont_set_param(FONT_OBJ, 0xc, g_font_color | 0xff000000);
        font_queue_text((float)x, (float)y, text);
    }
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return mw;
}

/* draw text right-aligned to x (x minus its measured width) */
/* 0x52f7b0 */
void font_draw_text_measured(char *text, int x, int y)
{
    CC_F32 float w = 0;

    if (g_font_no_draw == 0) {
        w = font_measure_text_width_b(text);
        font_draw_text(text, (int)((float)x - w), y);
    }
}

/* 0x52f800 */
void font_nop(void)
{
}

/* draw and free every queued text, then reset the queue */
/* 0x52f810 */
void font_flush_queued_text(void)
{
    int i;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (g_render_flags & 1)
        render_setstate(0x2bf, 4);
    for (i = 0; i < g_font_queued_count; i++) {
        sfont_set_param(FONT_OBJ, 0xc, g_font_queue[i].color | 0xff000000);
        sfont_set_param(FONT_OBJ, 2, g_font_queue[i].size);
        sfont_set_param(FONT_OBJ, 3, g_font_queue[i].size);
        sfont_draw_queued_text((int *)DPTR(void *, g_font_queue[i].handle));
        sfont_free_queued_text(DPTR(void *, g_font_queue[i].handle));
        DPTR(void *, g_font_queue[i].handle) = 0;
    }
    render_invalidate_state_cache();
    g_font_queued_count = 0;
    if (g_render_flags & 1)
        render_setstate(0x2bf, 0);
    g_heap_default_flags = saved;
}

/* set the font scale (a width-relative constant when the 320 font is loaded); returns the previous request */
/* 0x52f950 */
float font_set_scale(float scale)
{
    CC_F32 float old = g_font_scale_requested;

    g_font_scale_requested = scale;
    if (g_font_is_320 != 0)
        g_font_scale = (float)g_scr_w * DAT_0059f8d6;
    else
        g_font_scale = scale;
    return old;
}

/* 0x52f9a0 */
void font_save_scale(void)
{
    g_font_scale_saved = g_font_scale_requested;
}

/* 0x52f9b0 */
void font_restore_scale(void)
{
    font_set_scale(g_font_scale_saved);
}

/* width (a), width (b), height (c) of a text with the three size constants */
/* 0x52f9d0 */
float font_measure_text_width_a(char *text)
{
    float mx, my, mw, mh;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8da));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8da));
    sfont_measure_text(FONT_OBJ, text, &mx, &my, &mw, &mh);
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return mw;
}

/* 0x52fa80 */
float font_measure_text_width_b(char *text)
{
    float mx, my, mw, mh;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8de));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8de));
    sfont_measure_text(FONT_OBJ, text, &mx, &my, &mw, &mh);
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return mw;
}

/* returns the height output (the 4th measure result), unlike a and b */
/* 0x52fb30 */
float font_measure_text_width_c(char *text)
{
    float mx, my, mw, mh;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8e2));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8e2));
    sfont_measure_text(FONT_OBJ, text, &mx, &my, &mw, &mh);
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return mh;
}

/* single character measure; the 2-byte string is {ch, high byte of a global short} (a quirk).
   a returns the 2nd measure result (y), b the 1st (x), c the 4th (h), all truncated to int */
/* 0x52fbe0 */
int font_measure_char_width_a(char ch)
{
    float mx = 0, my = 0, mw = 0, mh = 0;
    unsigned short buf = DAT_0089a344;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    *(char *)&buf = ch;
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8e6));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8e6));
    sfont_measure_text(FONT_OBJ, (char *)&buf, &mx, &my, &mw, &mh);
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return (int)my;
}

/* 0x52fcb0 */
int font_measure_char_width_b(char ch)
{
    float mx = 0, my = 0, mw = 0, mh = 0;
    unsigned short buf = DAT_0089a346;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    *(char *)&buf = ch;
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8ea));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8ea));
    sfont_measure_text(FONT_OBJ, (char *)&buf, &mx, &my, &mw, &mh);
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return (int)mx;
}

/* 0x52fd80 */
int font_measure_char_width_c(char ch)
{
    float mx = 0, my = 0, mw = 0, mh = 0;
    unsigned short buf = DAT_0089a348;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    *(char *)&buf = ch;
    sfont_set_param(FONT_OBJ, 2, cc_fistp(g_font_scale * DAT_0059f8ee));
    sfont_set_param(FONT_OBJ, 3, cc_fistp(g_font_scale * DAT_0059f8ee));
    sfont_measure_text(FONT_OBJ, (char *)&buf, &mx, &my, &mw, &mh);
    render_invalidate_state_cache();
    g_heap_default_flags = saved;
    return (int)mh;
}
