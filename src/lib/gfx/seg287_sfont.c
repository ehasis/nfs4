/* seg287: platform library, bitmap font clip rectangle (font +0xd0 = x0, +0xd4 = x1, +0xd8 = y0, +0xdc = y1). */
#include "nfs4.h"

#define FLD(f, off, type) (*(type *)((char *)(f) + (off)))

/* set the clip rect (x, y, w, h) and enable clipping (param 6) */
/* 0x552aa0 */
void sfont_set_clip_rect(void *font, float x, float y, float w, float h)
{
    CC_F32 float x1 = x + w;
    CC_F32 float y1 = y + h;

    FLD(font, 0xd0, unsigned int) = *(unsigned int *)&x;
    FLD(font, 0xd4, float) = x1;
    FLD(font, 0xd8, unsigned int) = *(unsigned int *)&y;
    FLD(font, 0xdc, float) = y1;
    sfont_set_param(font, 6, 1);
}

/* 0x552af0 */
void sfont_get_clip_rect(void *font, float *x, float *y, float *w, float *h)
{
    *(unsigned int *)x = FLD(font, 0xd0, unsigned int);
    *w = FLD(font, 0xd4, float) - *x;
    *(unsigned int *)y = FLD(font, 0xd8, unsigned int);
    *h = FLD(font, 0xdc, float) - *y;
}
