/* seg445: palette conversions (VGA 6-bit <-> 8-bit, RGB <-> BGRA). */
#include "nfs4.h"

/* 6-bit RGB triples -> 8-bit RGB: (v*255+32)/63 */
/* 0x577970 */
void pal_6bit_to_8bit_rgb(int count, unsigned char *src, unsigned char *dst)
{
    int i;

    for (i = 0; i < count; i++, src += 3, dst += 3) {
        dst[0] = (src[0] * 255 + 32) / 63;
        dst[1] = (src[1] * 255 + 32) / 63;
        dst[2] = (src[2] * 255 + 32) / 63;
    }
}

/* 6-bit RGB triples -> 8-bit BGRA quads; the alpha is 255 except 0 for entry 255 */
/* 0x5779e0 */
void pal_6bit_to_8bit_bgra(int count, unsigned char *src, unsigned char *dst)
{
    int i;

    for (i = 0; i < count; i++, src += 3, dst += 4) {
        dst[3] = (i == 255) ? 0 : 255;
        dst[2] = (src[0] * 255 + 32) / 63;
        dst[1] = (src[1] * 255 + 32) / 63;
        dst[0] = (src[2] * 255 + 32) / 63;
    }
}

/* 8-bit RGB triples -> 6-bit: (v*63+128)/255 */
/* 0x577a70 */
void pal_8bit_to_6bit_rgb(int count, unsigned char *src, unsigned char *dst)
{
    int i;

    for (i = 0; i < count; i++, src += 3, dst += 3) {
        dst[0] = (src[0] * 63 + 128) / 255;
        dst[1] = (src[1] * 63 + 128) / 255;
        dst[2] = (src[2] * 63 + 128) / 255;
    }
}

/* RGB triples -> BGRA quads (alpha 255, except 0 for entry 255) */
/* 0x577ae0 */
void pal_rgb_to_bgra(int count, unsigned char *src, unsigned char *dst)
{
    int i;

    for (i = 0; i < count; i++, src += 3, dst += 4) {
        dst[3] = (i == 255) ? 0 : 255;
        dst[2] = src[0];
        dst[1] = src[1];
        dst[0] = src[2];
    }
}

/* BGRA quads -> 6-bit RGB triples: (v*63+128)/255 */
/* 0x577b30 */
void pal_bgra_to_6bit_rgb(int count, unsigned char *src, unsigned char *dst)
{
    int i;

    for (i = 0; i < count; i++, src += 4, dst += 3) {
        dst[0] = (src[2] * 63 + 128) / 255;
        dst[1] = (src[1] * 63 + 128) / 255;
        dst[2] = (src[0] * 63 + 128) / 255;
    }
}

/* BGRA quads -> RGB triples */
/* 0x577ba0 */
void pal_bgra_to_rgb(int count, unsigned char *src, unsigned char *dst)
{
    int i;

    for (i = 0; i < count; i++, src += 4, dst += 3) {
        dst[0] = src[2];
        dst[1] = src[1];
        dst[2] = src[0];
    }
}

/* spec R06 T05: was assembly: a single ret, in a table of the driver */
/* 0x577be0 */
void pal_nop(void)
{
}
