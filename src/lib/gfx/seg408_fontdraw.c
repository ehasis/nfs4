/* seg408: font draw colour helpers (fontdraw_*): flags, ARGB blending, colour ramps. */
#include "nfs4.h"

/* font object field (SFont of seg286): +0x2c font file header (pointer slot, by PSLOT: spec R09b) */
#define FONT_HDR(f) (*(unsigned char **)PSLOT(SFont, f, 0x2c))

/* bit 1 of the flags at (*(font+0x2c))+0xc */
/* 0x56ca30 */
unsigned int fontdraw_font_flag2(void *font)
{
    return *(unsigned int *)(FONT_HDR(font) + 0xc) & 2;
}

/* bit 2 of the flags at (*(font+0x2c))+0xc */
/* 0x56ca40 */
unsigned int fontdraw_font_flag4(void *font)
{
    return *(unsigned int *)(FONT_HDR(font) + 0xc) & 4;
}

/* clamp a blended channel to 0..255 */
static int blend_clamp(int v)
{
    if (v > 255)
        return 255;
    if (v < 0)
        return 0;
    return v;
}

/* per channel (c1*w1 + c2*w2) / (w1 + w2), clamped (w1+w2 == 0 divides by zero like the original) */
/* 0x56ca50 */
unsigned int fontdraw_blend_argb(unsigned int c1, int w1, unsigned int c2, int w2)
{
    int a, r, g, b;
    int wsum = w1 + w2;

    a = blend_clamp((int)(((c1 >> 24) & 0xff) * w1 + ((c2 >> 24) & 0xff) * w2) / wsum);
    r = blend_clamp((int)(((c1 >> 16) & 0xff) * w1 + ((c2 >> 16) & 0xff) * w2) / wsum);
    g = blend_clamp((int)(((c1 >> 8) & 0xff) * w1 + ((c2 >> 8) & 0xff) * w2) / wsum);
    b = blend_clamp((int)((c1 & 0xff) * w1 + (c2 & 0xff) * w2) / wsum);
    return ((unsigned int)r << 16) | ((unsigned int)a << 24) | ((unsigned int)g << 8) | (unsigned int)b;
}

/* 16 entries: blend(fg, i, bg, 15-i); a transparent bg becomes fg without alpha */
/* 0x56cba0 */
void fontdraw_build_ramp16(unsigned int *out, unsigned int fg, unsigned int bg)
{
    int i;

    if ((bg & 0xff000000) == 0)
        bg = fg & 0x00ffffff;
    for (i = 0; i < 16; i++)
        out[i] = fontdraw_blend_argb(fg, i, bg, 15 - i);
}

/* outline ramp: c3 -> c2 (1:3,2:2,3:1 steps), c2 -> c1, c1 -> c3; transparent c2 becomes 0 */
/* 0x56cbf0 */
void fontdraw_build_ramp_outline(unsigned int *out, unsigned int c1, unsigned int c2, unsigned int c3)
{
    if ((c2 & 0xff000000) == 0)
        c2 = 0;
    out[0] = c2;
    out[1] = c3;
    out[2] = fontdraw_blend_argb(c3, 3, c2, 1);
    out[3] = fontdraw_blend_argb(c3, 2, c2, 2);
    out[4] = fontdraw_blend_argb(c3, 1, c2, 3);
    out[5] = fontdraw_blend_argb(c2, 4, c1, 1);
    out[6] = fontdraw_blend_argb(c2, 3, c1, 2);
    out[7] = fontdraw_blend_argb(c2, 2, c1, 3);
    out[8] = fontdraw_blend_argb(c2, 1, c1, 4);
    out[9] = c1;
    out[10] = fontdraw_blend_argb(c1, 4, c3, 1);
    out[11] = fontdraw_blend_argb(c1, 3, c3, 2);
    out[12] = fontdraw_blend_argb(c1, 2, c3, 3);
    out[13] = fontdraw_blend_argb(c1, 1, c3, 4);
    out[14] = 0;
    out[15] = 0;
}

/* two 8-entry ramps: c2 -> c3 (out[0..7]) and c3 -> c1 (out[8..15]); transparent c2 becomes c3 without alpha */
/* 0x56cd40 */
void fontdraw_build_ramp_two8(unsigned int *out, unsigned int c1, unsigned int c2, unsigned int c3)
{
    int i;

    if ((c2 & 0xff000000) == 0)
        c2 = c3 & 0x00ffffff;
    for (i = 0; i < 8; i++)
        out[i] = fontdraw_blend_argb(c2, 8 - i, c3, i);
    for (i = 0; i < 8; i++)
        out[8 + i] = fontdraw_blend_argb(c3, 7 - i, c1, i);
}

/* fills the ramp at font+0x7c from the colours at +0x6c/+0x70/+0x74/+0x78 according to the font flags */
/* 0x56cdd0 */
void fontdraw_build_color_ramp(void *font)
{
    unsigned int *ramp = (unsigned int *)((char *)font + 0x7c);

    if (fontdraw_font_flag2(font) != 0)
        fontdraw_build_ramp_outline(ramp, *(unsigned int *)((char *)font + 0x6c), *(unsigned int *)((char *)font + 0x70),
                                    *(unsigned int *)((char *)font + 0x74));
    else if (fontdraw_font_flag4(font) != 0)
        fontdraw_build_ramp_two8(ramp, *(unsigned int *)((char *)font + 0x6c), *(unsigned int *)((char *)font + 0x70),
                                 *(unsigned int *)((char *)font + 0x78));
    else
        fontdraw_build_ramp16(ramp, *(unsigned int *)((char *)font + 0x6c), *(unsigned int *)((char *)font + 0x70));
}
