/* seg290: platform library, bitmap font drawing: quad index table, clipping, glyph lookup/kerning, text layout,
   queued (cached) text layouts and batching. Vertex = 8 dwords (x, y, z, w, color, spec, u, v), quad = 4 vertices
   (128 bytes). Queued text record (7 dwords): font, vertex count, vertices, x, y, z, end x. */
#include "nfs4.h"
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FLD(f, off, type) (*(type *)((char *)(f) + (off)))
/* a pointer slot of the font object (SFont, symbols/types/ptr64.tsv), by PSLOT (spec R09b) */
#define FPTR(f, off, type) (*(type *)PSLOT(SFont, f, off))
#define DRV_ALLOC(n) (((void *(*)(int))g_drv[5])(n))
#define DRV_FREE(p)  (((void (*)(void *))g_drv[6])(p))
/* queued text record (SFontText): +0 font object, +8 vertices (pointer slots, by PSLOT: spec R09b) */
#define QT_FONT(r)   (*(void **)PSLOT(SFontText, r, 0x0))
#define QT_VERTS(r)  (*(float **)PSLOT(SFontText, r, 0x8))
/* texture (font +0x54) bound last: an int of the data block holding the driver's texture pointer (R09a) */
#define SFONT_BOUND_TEX (*(void **)&g_sfont_bound_texture)

typedef unsigned int (*sfont_reader_fn)(unsigned char **);   /* fontstr_read_byte / fontstr_read_char */

/* the game's bcopy(src, dst, n) (watcall, overlap-safe, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* allocate the identity index table (count 0 = 400 entries) unless it exists */
/* 0x552bd0 */
void sfont_init_index_table(int count)
{
    int i;

    if (g_sfont_index_table != NULL)
        return;
    g_sfont_index_count = count;
    if (count == 0)
        g_sfont_index_count = 400;
    g_sfont_index_table = (int *)DRV_ALLOC(g_sfont_index_count * 4);
    for (i = 0; i < g_sfont_index_count; i++)
        g_sfont_index_table[i] = i;
}

/* replace the index table by a bigger identity table (no NULL check, like the original) */
/* 0x552c30 */
int sfont_grow_index_table(int count)
{
    int i;

    DRV_FREE(g_sfont_index_table);
    g_sfont_index_table = (int *)DRV_ALLOC(count * 4);
    g_sfont_index_count = count;
    for (i = 0; i < g_sfont_index_count; i++)
        g_sfont_index_table[i] = i;
    return i;
}

/* 0x552c90 */
void sfont_free_index_table(void)
{
    if (g_sfont_index_table == NULL) {
        g_sfont_index_count = 0;
        return;
    }
    DRV_FREE(g_sfont_index_table);
    g_sfont_index_table = NULL;
    g_sfont_index_count = 0;
}

/* clip a glyph quad (4 vertices x 8 floats; x at [0], y at [1], u at [6], v at [7]) to the font clip rect
   (+0xd0 x0, +0xd4 x1, +0xd8 y0, +0xdc y1), interpolating u/v of the cut edges */
/* 0x552cd0 */
void sfont_clip_quad(void *font, float *q)
{
    if (q[0] < FLD(font, 0xd0, float)) {
        q[6] = q[0xe] - (q[0xe] - q[6]) * ((q[8] - FLD(font, 0xd0, float)) / (q[8] - q[0]));
        q[0] = FLD(font, 0xd0, float);
    } else if (FLD(font, 0xd4, float) < q[0]) {
        q[0] = FLD(font, 0xd4, float);
    }
    if (FLD(font, 0xd8, float) <= q[1]) {
        if (FLD(font, 0xdc, float) < q[1])
            q[1] = FLD(font, 0xdc, float);
    } else {
        q[7] = q[0x1f] - (q[0x1f] - q[7]) * ((q[0x19] - FLD(font, 0xd8, float)) / (q[0x19] - q[1]));
        q[1] = FLD(font, 0xd8, float);
    }
    if (q[8] <= FLD(font, 0xd4, float)) {
        if (q[8] < FLD(font, 0xd0, float))
            q[8] = FLD(font, 0xd0, float);
    } else {
        q[0xe] = (q[0xe] - q[6]) * ((FLD(font, 0xd4, float) - q[0]) / (q[8] - q[0])) + q[6];
        q[8] = FLD(font, 0xd4, float);
    }
    if (FLD(font, 0xd8, float) <= q[9]) {
        if (FLD(font, 0xdc, float) < q[9])
            q[9] = FLD(font, 0xdc, float);
    } else {
        q[0xf] = q[0x17] - (q[0x17] - q[0xf]) * ((q[0x11] - FLD(font, 0xd8, float)) / (q[0x11] - q[9]));
        q[9] = FLD(font, 0xd8, float);
    }
    if (q[0x10] <= FLD(font, 0xd4, float)) {
        if (q[0x10] < FLD(font, 0xd0, float))
            q[0x10] = FLD(font, 0xd0, float);
    } else {
        q[0x16] = (q[0x16] - q[0x1e]) * ((FLD(font, 0xd4, float) - q[0x18]) / (q[0x10] - q[0x18])) + q[0x1e];
        q[0x10] = FLD(font, 0xd4, float);
    }
    if (q[0x11] <= FLD(font, 0xdc, float)) {
        if (q[0x11] < FLD(font, 0xd8, float))
            q[0x11] = FLD(font, 0xd8, float);
    } else {
        q[0x17] = (q[0x17] - q[0xf]) * ((FLD(font, 0xdc, float) - q[9]) / (q[0x11] - q[9])) + q[0xf];
        q[0x11] = FLD(font, 0xdc, float);
    }
    if (FLD(font, 0xd0, float) <= q[0x18]) {
        if (q[0x18] > FLD(font, 0xd4, float))
            q[0x18] = FLD(font, 0xd4, float);
    } else {
        q[0x1e] = q[0x16] - (q[0x16] - q[0x1e]) * ((q[0x10] - FLD(font, 0xd0, float)) / (q[0x10] - q[0x18]));
        q[0x18] = FLD(font, 0xd0, float);
    }
    if (FLD(font, 0xdc, float) < q[0x19]) {
        q[0x1f] = (q[0x1f] - q[7]) * ((FLD(font, 0xdc, float) - q[1]) / (q[0x19] - q[1])) + q[7];
        q[0x19] = FLD(font, 0xdc, float);
        return;
    }
    if (FLD(font, 0xd8, float) > q[0x19])
        q[0x19] = FLD(font, 0xd8, float);
}

/* re-upload the texture if dirty/missing, bind it unless batching with the same texture, draw count/4 quads.
   The old signature (font only) lacked the three other register arguments. */
/* 0x552f90 */
void sfont_flush_draw(void *font, int count, void *verts, int *indices)
{
    if (FLD(font, 0xbc, unsigned char) != 0 || FPTR(font, 0x54, void *) == 0)
        sfont_upload_texture(font);
    if (g_sfont_batch_flag == 0 || SFONT_BOUND_TEX != FPTR(font, 0x54, void *)) {
        ((void (*)(void *))g_drv[3])(FPTR(font, 0x54, void *));
        SFONT_BOUND_TEX = FPTR(font, 0x54, void *);
    }
    ((void (*)(int, void *, int *))g_drv[4])(count >> 2, verts, indices);
}

/* fill one glyph quad (4 vertices) at (x + xoff, y + yoff) size w x h with uv u,v..u+tw,v+th; clips it when
   the clip flag (2) is set. Returns 4 (vertices to draw) or 0 when fully outside. The old a, b arguments
   were phantom register parameters. */
/* 0x553000 */
int sfont_build_glyph_quad(float *out, void *font, float x, float y, float w, float h, float xoff, float yoff,
                           float z, int u, int v, int tw, int th)
{
    int ret = 0;
    CC_F32 float fy, yy;

    out[0x1b] = 0.99999f;
    *(unsigned int *)&out[0x1a] = *(unsigned int *)&z;
    out[0x13] = out[0x1b];
    out[0xb] = out[0x13];
    out[0x12] = out[0x1a];
    out[3] = out[0xb];
    out[10] = out[0x12];
    out[2] = out[10];
    /* the vertex colors are bits, copied as integers: through the x87 (a float copy, as the GNU build does it) an
       ARGB color that is a signaling NaN (alpha 0xff, red below 0xc0) comes out quiet, with bit 22 set */
    *(unsigned int *)&out[4] = FLD(font, 0x5c, unsigned int);
    *(unsigned int *)&out[0xc] = FLD(font, 0x60, unsigned int);
    *(unsigned int *)&out[0x14] = FLD(font, 0x64, unsigned int);
    *(unsigned int *)&out[0x1c] = FLD(font, 0x68, unsigned int);
    out[0x1d] = 0.0f;
    out[0x15] = 0.0f;
    out[0xd] = 0.0f;
    out[5] = 0.0f;
    yy = y + yoff;
    fy = yy + h;
    out[9] = yy;
    out[0x19] = fy;
    out[0x11] = fy;
    out[1] = out[9];
    out[0] = x + xoff + FLD(font, 0xc0, float) * ((float)FLD(font, 0x10, int) * FLD(font, 0xc8, float) - yoff);
    out[8] = x + xoff + w + FLD(font, 0xc0, float) * ((float)FLD(font, 0x10, int) * FLD(font, 0xc8, float) - yoff);
    out[0x18] = x + xoff + -FLD(font, 0xc0, float) * (h - ((float)FLD(font, 0x10, int) * FLD(font, 0xc8, float) - yoff));
    out[0x10] = x + xoff + w + -FLD(font, 0xc0, float) * (h - ((float)FLD(font, 0x10, int) * FLD(font, 0xc8, float) - yoff));
    out[0x1e] = (float)u;
    out[6] = (float)u;
    out[0xf] = (float)v;
    out[7] = out[0xf];
    out[0x16] = (float)(u + tw);
    out[0xe] = out[0x16];
    out[0x1f] = (float)(v + th);
    out[0x17] = (float)(v + th);
    if ((FLD(font, 0xcc, unsigned char) & 2) == 0 ||
        (out[0x10] <= FLD(font, 0xd4, float) && out[8] <= FLD(font, 0xd4, float) &&
         FLD(font, 0xd8, float) <= out[9] && FLD(font, 0xd0, float) <= out[0] &&
         FLD(font, 0xd0, float) <= out[0x18] && out[0x19] <= FLD(font, 0xdc, float))) {
        ret = 4;
    } else if (FLD(font, 0xd0, float) < out[0x10] && FLD(font, 0xd0, float) < out[8] &&
               out[9] < FLD(font, 0xdc, float) && out[0] < FLD(font, 0xd4, float) &&
               out[0x18] < FLD(font, 0xd4, float) && FLD(font, 0xd8, float) < out[0x19]) {
        sfont_clip_quad(font, out);
        return 4;
    }
    return ret;
}

/* binary search of a glyph record (stride bytes, u16 key at +0) by code; 0 if absent */
/* 0x553240 */
unsigned char *sfont_bsearch_glyph(unsigned int code, unsigned char *base, int count, int stride)
{
    unsigned char *node;
    int diff;

    while (count != 0) {
        node = base + (count >> 1) * stride;
        diff = (int)(code - *(unsigned short *)node);
        if (diff == 0)
            return node;
        if (diff > 0) {
            count--;
            base = node + stride;
        }
        count >>= 1;
    }
    return NULL;
}

/* kerning adjustment (signed byte at +4 of the 8-byte entry) for the pair first,second; 0 if none */
/* 0x5532a0 */
int sfont_lookup_kerning(void *font, unsigned short second, unsigned short first)
{
    unsigned short key[2];
    unsigned char *e;

    key[0] = first;
    key[1] = second;
    e = (unsigned char *)bsearch(key, FPTR(font, 0x48, void *), FLD(font, 0x44, int), 8,
                                 (int (*)(const void *, const void *))(uintptr_t)sfont_compare_kern_pair);
    if (e == NULL)
        return 0;
    return (signed char)e[4];
}

/* glyph record for a char code: direct index (code - 0x20) * 0xb when its key matches (no range check),
   else binary search */
/* 0x5532e0 */
unsigned char *sfont_find_glyph(void *font, unsigned int code)
{
    unsigned char *g = FPTR(font, 0x30, unsigned char *) + (int)(code - 0x20) * 0xb;

    if (*(unsigned short *)g == code)
        return g;
    return sfont_bsearch_glyph(code, FPTR(font, 0x30, unsigned char *), FLD(font, 0x20, int), 0xb);
}

/* lay out text at (x, y, z) into glyph quads at out; returns the vertex count; *end_x (if not NULL) gets the
   final pen x. The old a, b arguments were phantom register parameters. */
/* 0x553340 */
int sfont_layout_text(void *font, float *out, float x, float y, float z, char *text, float *end_x)
{
    unsigned char *cur = (unsigned char *)text;
    sfont_reader_fn reader = FPTR(font, 0x40, sfont_reader_fn);
    int ix = cc_fistp(x);
    int space_adv = 0;
    int prev = 0;
    int count = 0;
    int c, n, i, kern;
    unsigned char *g;

    x = x + (float)FLD(font, 4, int) * FLD(font, 0xc4, float);
    y = y + (float)FLD(font, 8, int) * FLD(font, 0xc4, float);
    g = (unsigned char *)sfont_find_glyph(font, 0x20);
    if (g != NULL)
        space_adv = (signed char)g[8];
    for (;;) {
        int pc = prev;

        c = reader(&cur);
        prev = c;
        if (c <= 0x20) {
            if (c == 0) {
                if (end_x != NULL)
                    *end_x = x;
                return count;
            }
            if (c == 10) {
                x = (float)ix;
                y = y + (float)(FLD(font, 0x10, int) + FLD(font, 0x14, int)) * FLD(font, 0xc8, float);
                continue;
            }
            if (FPTR(font, 0x50, int *) != NULL && c == 9) {
                int *tabs = FPTR(font, 0x50, int *);

                n = FLD(font, 0x4c, int);
                for (i = 0; i < n; ) {
                    float ts = (float)tabs[i];

                    if (!(x >= ts)) {
                        x = ts;
                        break;
                    }
                    i++;
                    n = FLD(font, 0x4c, int);
                }
                continue;
            }
            x = x + (float)space_adv * FLD(font, 0xc4, float);
            continue;
        }
        g = (unsigned char *)sfont_find_glyph(font, c);
        if (g == NULL)
            continue;
        if ((FLD(font, 0xcc, unsigned char) & 4) && FPTR(font, 0x48, void *) != 0) {
            kern = sfont_lookup_kerning(font, (unsigned short)c, (unsigned short)pc);
            x = x + (float)kern * FLD(font, 0xc4, float);
        }
        n = sfont_build_glyph_quad(out, font, x, y,
                                   (float)g[2] * FLD(font, 0xc4, float),
                                   (float)g[3] * FLD(font, 0xc8, float),
                                   (float)(signed char)g[9] * FLD(font, 0xc4, float),
                                   (float)(signed char)g[10] * FLD(font, 0xc8, float),
                                   z, *(unsigned short *)(g + 4), *(unsigned short *)(g + 6), g[2], g[3]);
        count += n;
        x = x + (float)(signed char)g[8] * FLD(font, 0xc4, float);
        out = (float *)((char *)out + n * 32);
    }
}

/* lay out text into a stack buffer and draw it immediately */
/* 0x553600 */
void sfont_draw_text(void *font, float x, float y, float z, char *text)
{
    int len = strlen(text);
    int need = len * 4;
    int cnt = g_sfont_index_count;
    float *buf;
    int n;

    if (need > cnt) {
        if (need > cnt * 2)
            sfont_grow_index_table(need);
        else
            sfont_grow_index_table(cnt * 2);
    }
    buf = (float *)alloca(len << 7);
    n = sfont_layout_text(font, buf, x, y, z, text, NULL);
    sfont_flush_draw(font, n, buf, g_sfont_index_table);
}

/* printf-style sfont_draw_text (512-byte buffer, no overflow check) */
/* 0x553690 */
void sfont_draw_textf(void *font, float x, float y, float z, char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);   /* the game CRT took a pointer to the arg pointer */
    sfont_draw_text(font, x, y, z, buf);
}

/* lay out text into a heap record that can be drawn/moved/freed later; 0 on allocation failure */
/* 0x553700 */
void *sfont_queue_text(void *font, float x, float y, float z, char *text)
{
    int len = strlen(text);
    int need = len * 4;
    int cnt = g_sfont_index_count;
    unsigned int *rec;

    if (need > cnt) {
        if (need > cnt * 2)
            sfont_grow_index_table(need);
        else
            sfont_grow_index_table(cnt * 2);
    }
    rec = (unsigned int *)DRV_ALLOC(PSIZE(SFontText));
    if (rec == NULL)
        return NULL;
    QT_VERTS(rec) = (float *)DRV_ALLOC(len << 7);
    if (QT_VERTS(rec) == 0) {
        DRV_FREE(rec);
        return NULL;
    }
    QT_FONT(rec) = font;
    rec[1] = sfont_layout_text(font, QT_VERTS(rec), x, y, z, text, (float *)&rec[6]);
    rec[3] = *(unsigned int *)&x;
    rec[4] = *(unsigned int *)&y;
    rec[5] = *(unsigned int *)&z;
    return rec;
}

/* translate a queued text so that its origin becomes (x, y, z) */
/* 0x5537d0 */
void sfont_move_queued_text(void *layout, float x, float y, float z)
{
    unsigned int *rec = (unsigned int *)layout;
    CC_F32 float dx, dy, dz;
    int i;

    if (rec == NULL)
        return;
    dx = x - *(float *)&rec[3];
    dy = y - *(float *)&rec[4];
    dz = z - *(float *)&rec[5];
    for (i = 0; i < (int)rec[1]; i++) {
        float *v = (float *)((char *)QT_VERTS(rec) + i * 32);

        v[0] += dx;
        v[1] += dy;
        v[2] += dz;
    }
    rec[3] = *(unsigned int *)&x;
    rec[4] = *(unsigned int *)&y;
    rec[5] = *(unsigned int *)&z;
}

/* draw a queued text (the vertices are copied to the stack first: the driver may modify them) */
/* 0x553880 */
void sfont_draw_queued_text(int *layout)
{
    void *buf;

    if (layout == NULL)
        return;
    buf = alloca(layout[1] << 5);
    bcopy(QT_VERTS(layout), buf, layout[1] << 5);
    sfont_flush_draw(QT_FONT(layout), layout[1], buf, g_sfont_index_table);
}

/* 0x553900 */
void sfont_free_queued_text(void *layout)
{
    if (layout == NULL)
        return;
    DRV_FREE(QT_VERTS(layout));
    DRV_FREE(layout);
}

/* 0x553930 */
void sfont_begin_batch(void)
{
    g_sfont_batch_flag = 1;
    SFONT_BOUND_TEX = 0;
}

/* 0x553950 */
void sfont_end_batch(void)
{
    g_sfont_batch_flag = 0;
}
