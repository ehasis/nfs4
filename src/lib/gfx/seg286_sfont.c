/* seg286: platform library, bitmap font object (sfont_*): create/destroy, parameters, tab stops, kerning table.
   Font object (0xe0 bytes, allocated through the driver table at 0x5b9a48, slot 5 = alloc, slot 6 = free):
   +4/+8/+0x10/+0x14 metrics, +0x20 glyph count, +0x2c font file header, +0x30 glyph table (0xb-byte records),
   +0x34 image record, +0x40 char reader, +0x44/+0x48 kerning table, +0x4c/+0x50 tab stops, +0x54 texture,
   +0x5c..+0x68 vertex colors, +0x6c..+0x78 ramp colors, +0xbc dirty flag, +0xc0/+0xc4/+0xc8 scale (x1/65536),
   +0xcc flags (1,2 = clip,4 = kerning), +0xd0..+0xdc clip rect (x0,x1,y0,y1). */
#include "nfs4.h"
#include <stdlib.h>
#include <string.h>

#define FLD(f, off, type) (*(type *)((char *)(f) + (off)))
/* a pointer slot of the font object (SFont, symbols/types/ptr64.tsv), by PSLOT (spec R09b) */
#define FPTR(f, off, type) (*(type *)PSLOT(SFont, f, off))
#define DRV_ALLOC(n) (((void *(*)(int))g_drv[5])(n))
#define DRV_FREE(p)  (((void (*)(void *))g_drv[6])(p))
/* queued text record (seg290, SFontText): +0 font object, +8 vertices (pointer slots, by PSLOT: spec R09b) */
#define QT_VERTS(r)  (*(float **)PSLOT(SFontText, r, 0x8))

typedef unsigned int (*sfont_reader_fn)(unsigned char **);   /* fontstr_read_byte / fontstr_read_char */

/* bits per pixel class of an image record: 1 for tags 1, 0x44, 0x56, 0x60, 0x79, else 4 */
/* 0x552230 */
int sfont_get_bits_per_pixel(unsigned int *rec)
{
    unsigned int tag = *rec & 0xff;

    if (tag == 1 || tag == 0x44 || tag == 0x56 || tag == 0x60 || tag == 0x79)
        return 1;
    return 4;
}

/* build a font object from a font file image (header + glyph table + image record) */
/* 0x5522a0 */
void *sfont_create(void *fontdata)
{
    unsigned char *hdr = (unsigned char *)fontdata;
    unsigned char *rec = hdr + *(int *)(hdr + 0x1c);
    void *font = DRV_ALLOC(PSIZE(SFont));
    unsigned char *g;

    if (font == NULL)
        return font;
    memset(font, 0, PSIZE(SFont));
    FLD(font, 0x28, int) = 100;
    FLD(font, 0x04, int) = (signed char)hdr[0x10];
    FLD(font, 0x08, int) = (signed char)hdr[0x11];
    FLD(font, 0x10, int) = (signed char)hdr[0x12];
    FLD(font, 0x14, int) = (signed char)hdr[0x13];
    FLD(font, 0x18, int) = (signed char)hdr[0x13] + (signed char)hdr[0x12];
    FLD(font, 0x1c, int) = (signed char)hdr[0x13] + (signed char)hdr[0x12];
    FPTR(font, 0x48, void *) = 0;
    FLD(font, 0x20, int) = *(unsigned short *)(hdr + 0xa);
    FPTR(font, 0x2c, unsigned char *) = hdr;
    FPTR(font, 0x34, unsigned char *) = rec;
    FPTR(font, 0x30, unsigned char *) = hdr + *(int *)(hdr + 0x14);
    FLD(font, 0x0c, int) = sfont_get_bits_per_pixel((unsigned int *)rec);
    FLD(font, 0x24, int) = (sfont_get_bits_per_pixel((unsigned int *)rec) * (*(short *)(rec + 4)) + 7) >> 3;
    /* wide-char reader when the header says so or a glyph code can exceed 0xff */
    if ((*(unsigned short *)(hdr + 0xe) & 3) == 2 || FLD(font, 0x20, int) > 0xff ||
        *(unsigned short *)(hdr + 0x20) > 0xff)
        FPTR(font, 0x40, sfont_reader_fn) = fontstr_read_char;      /* fontstr_read_char */
    else
        FPTR(font, 0x40, sfont_reader_fn) = fontstr_read_byte;      /* fontstr_read_byte */
    sfont_set_tab_stops(font, 0, NULL);
    sfont_set_param(font, 0, 0);
    sfont_set_param(font, 5, 0);
    sfont_set_param(font, 6, 0);
    sfont_set_param(font, 7, 0);
    sfont_set_param(font, 0xc, 0xffffffff);
    sfont_set_param(font, 8, 0xffffffff);
    sfont_set_param(font, 9, 0xffffff);
    sfont_set_param(font, 10, 0xff000000);
    sfont_set_param(font, 0xb, 0xff000000);
    sfont_upload_texture(font);
    /* the first of 'A'..'E' that exists gives the cap height metrics */
    g = (unsigned char *)sfont_find_glyph(font, 0x41);
    if (g == NULL)
        g = (unsigned char *)sfont_find_glyph(font, 0x42);
    if (g == NULL)
        g = (unsigned char *)sfont_find_glyph(font, 0x43);
    if (g == NULL)
        g = (unsigned char *)sfont_find_glyph(font, 0x44);
    if (g == NULL)
        g = (unsigned char *)sfont_find_glyph(font, 0x45);
    if (g != NULL) {
        FLD(font, 0x14, int) = FLD(font, 0x10, int) - ((signed char)g[10] + g[3]);
        FLD(font, 0x10, int) = g[3] + (signed char)g[10];
    }
    return font;
}

/* release the texture and free the font object (the old second argument was a phantom register) */
/* 0x5524e0 */
void sfont_destroy(void *font)
{
    sfont_release_texture(font);
    DRV_FREE(font);
}

/* set a font attribute by id (0 reset scale, 1..3 scales, 4 line height, 5..7 flags, 8..0xb ramp colors,
   0xc..0x10 vertex colors) */
/* 0x552550 */
void sfont_set_param(void *font, unsigned int id, unsigned int value)
{
    if (id > 0x10)
        return;
    switch (id) {
    case 0:
        sfont_set_param(font, 1, 0);
        sfont_set_param(font, 2, 0x10000);
        FLD(font, 0xc8, float) = (float)0x10000u * k_scale;      /* falls into case 3 with value 0x10000 */
        return;
    case 1:
        FLD(font, 0xc0, float) = (float)value * k_scale;
        return;
    case 2:
        FLD(font, 0xc4, float) = (float)value * k_scale;
        return;
    case 3:
        FLD(font, 0xc8, float) = (float)value * k_scale;
        return;
    case 4:
        FLD(font, 0x18, int) = cc_fistp((float)value * k_scale / FLD(font, 0xc8, float));
        return;
    case 5:
        if (value == 1)
            FLD(font, 0xcc, unsigned char) |= 1;
        else
            FLD(font, 0xcc, unsigned char) &= 0xfe;
        return;
    case 6:
        if (value == 1)
            FLD(font, 0xcc, unsigned char) |= 2;
        else
            FLD(font, 0xcc, unsigned char) &= 0xfd;
        return;
    case 7:
        if (value == 1)
            FLD(font, 0xcc, unsigned char) |= 4;
        else
            FLD(font, 0xcc, unsigned char) &= 0xfb;
        return;
    case 8:
        if (value == FLD(font, 0x6c, unsigned int))
            return;
        FLD(font, 0xbc, unsigned char) = 1;
        FLD(font, 0x6c, unsigned int) = value;
        return;
    case 9:
        if (value == FLD(font, 0x70, unsigned int))
            return;
        FLD(font, 0xbc, unsigned char) = 1;
        FLD(font, 0x70, unsigned int) = value;
        return;
    case 10:
        if (value == FLD(font, 0x74, unsigned int))
            return;
        FLD(font, 0xbc, unsigned char) = 1;
        FLD(font, 0x74, unsigned int) = value;
        return;
    case 0xb:
        if (value == FLD(font, 0x78, unsigned int))
            return;
        FLD(font, 0xbc, unsigned char) = 1;
        FLD(font, 0x78, unsigned int) = value;
        return;
    case 0xc:
        FLD(font, 0x60, unsigned int) = value;
        FLD(font, 0x64, unsigned int) = value;
        FLD(font, 0x68, unsigned int) = value;
        FLD(font, 0x5c, unsigned int) = value;
        return;
    case 0xd:
        FLD(font, 0x5c, unsigned int) = value;
        return;
    case 0xe:
        FLD(font, 0x60, unsigned int) = value;
        return;
    case 0xf:
        FLD(font, 0x64, unsigned int) = value;
        return;
    default:
        FLD(font, 0x68, unsigned int) = value;
        return;
    }
}

/* mirror of sfont_set_param (no callers). For id 0 and id > 0x10 the original returns the caller's ECX, which
   is not a parameter (it is pushed/popped as scratch): undefined, 0 here. 0x552820 (names.tsv sfont_get_color)
   is only the tail of this function's switch (id 0xc/0xd case), not a function of its own. */
/* 0x552750 */
int sfont_get_param(void *font, int id)
{
    if ((unsigned int)id > 0x10)
        return 0;
    switch (id) {
    case 1:
        return cc_fistp(FLD(font, 0xc0, float) * k_65536);
    case 2:
        return cc_fistp(FLD(font, 0xc4, float) * k_65536);
    case 3:
        return cc_fistp(FLD(font, 0xc8, float) * k_65536);
    case 4:
        return cc_fistp((float)FLD(font, 0x18, int) * FLD(font, 0xc8, float) * k_65536);
    case 5:
        return (FLD(font, 0xcc, unsigned char) & 1) ? 1 : 0;
    case 6:
        return (FLD(font, 0xcc, unsigned char) & 2) ? 1 : 0;
    case 7:
        return (FLD(font, 0xcc, unsigned char) & 4) ? 1 : 0;
    case 8:
        return FLD(font, 0x6c, int);
    case 9:
        return FLD(font, 0x70, int);
    case 10:
        return FLD(font, 0x74, int);
    case 0xb:
        return FLD(font, 0x78, int);
    case 0xc:
    case 0xd:
        return FLD(font, 0x5c, int);
    case 0xe:
        return FLD(font, 0x60, int);
    case 0xf:
        return FLD(font, 0x64, int);
    case 0x10:
        return FLD(font, 0x68, int);
    }
    return 0;                                   /* id 0 */
}

/* measure the bounding box of text (it always includes the origin): outputs x, y, width, height */
/* 0x552840 */
void sfont_measure_text(void *font, char *text, float *x, float *y, float *w, float *h)
{
    CC_F32 float min_x = 0.0f, min_y = 0.0f, max_x = 0.0f, max_y = 0.0f;

    if (*text != 0) {
        unsigned int *rec = (unsigned int *)sfont_queue_text(font, 0.0f, 0.0f, 0.0f, text);
        int n = rec[1];
        int i;
        float *v = QT_VERTS(rec);

        for (i = 0; i < n; i++) {
            min_x = (min_x < v[0]) ? min_x : v[0];
            min_y = (min_y < v[1]) ? min_y : v[1];
            max_x = (max_x > v[0]) ? max_x : v[0];
            max_y = (max_y > v[1]) ? max_y : v[1];
            v += 8;
        }
        max_x = (max_x > *(float *)&rec[6]) ? max_x : *(float *)&rec[6];
        sfont_free_queued_text(rec);
    }
    *x = min_x;
    *y = min_y;
    *w = max_x - min_x;
    *h = max_y - min_y;
}

/* 0x552980 */
void sfont_set_tab_stops(void *font, int count, int *stops)
{
    FPTR(font, 0x50, int *) = stops;
    FLD(font, 0x4c, int) = count;
}

/* 0x552990 */
void sfont_get_tab_stops(void *font, int *count, int **stops)
{
    *count = FLD(font, 0x4c, int);
    *stops = FPTR(font, 0x50, int *);
}

/* kerning pair order: by the u16 at +2 (second char), then the u16 at +0 (first char) */
/* 0x5529a0 */
int sfont_compare_kern_pair(unsigned short *a, unsigned short *b)
{
    if (a[1] == b[1])
        return (int)a[0] - (int)b[0];
    return (int)a[1] - (int)b[1];
}

/* 1 if base[0..n) is ordered by cmp (an n of 0 loops over 2^32 entries, like the original) */
/* 0x5529e0 */
int sfont_is_sorted(void *base, int n, int size, void *cmp)
{
    unsigned int i;
    char *p = (char *)base;

    for (i = 0; i < (unsigned int)n - 1; i++) {
        if (((int (*)(void *, void *))cmp)(p, p + size) > 0)
            return 0;
        p += size;
    }
    return 1;
}

/* 0x552a30 */
void sfont_set_kern_table(void *font, void *table, unsigned int count)
{
    if (!sfont_is_sorted(table, count, 8, (void *)(uintptr_t)sfont_compare_kern_pair))
        nfs4_qsort(table, count, 8, (int (*)(const void *, const void *))(uintptr_t)sfont_compare_kern_pair);
    FPTR(font, 0x48, void *) = table;
    FLD(font, 0x44, unsigned int) = count;
    sfont_set_param(font, 7, 1);
}

/* 0x552a90 */
void sfont_get_kern_table(void *font, void **table, int *count)
{
    *table = FPTR(font, 0x48, void *);
    *count = FLD(font, 0x44, int);
}
