/* seg501: shape library: DXT1 (565) decoder. */
#include "nfs4.h"

/* decode one 4x4 DXT1 block (8 bytes: c0, c1 little-endian 565, 16 2-bit indices) into dst, pitch in bytes */
/* 0x57e560 */
void shp_decode_dxt_block(unsigned short *dst, int pitch, unsigned int *block)
{
    unsigned char *b = (unsigned char *)block;
    unsigned int pal[4];
    unsigned int c0 = *(unsigned short *)b;
    unsigned int c1 = *(unsigned short *)(b + 2);
    unsigned int g0 = c0 & 0x7e0, b1 = c1 & 0x1f, r1 = c1 & 0xf800, b0 = c0 & 0x1f;
    unsigned int g1 = c1 & 0x7e0, r0 = c0 & 0xf800;
    int row, k;

    pal[0] = c0;
    pal[1] = c1;
    if (c0 > c1) {
        /* 2/3 c0 + 1/3 c1 and 1/3 c0 + 2/3 c1 with 16.16 fixed point */
        pal[2] = (((43690 * r0 + 0x5556 * r1) >> 16) & 0xf800)
               | (((43690 * g0 + 0x5556 * g1) >> 16) & 0x7e0)
               | (((43690 * b0 + 0x5556 * b1) >> 16) & 0x1f);
        pal[3] = (((0x5556 * r0 + 43690 * r1) >> 16) & 0xf800)
               | (((0x5556 * g0 + 43690 * g1) >> 16) & 0x7e0)
               | (((0x5556 * b0 + 43690 * b1) >> 16) & 0x1f);
    } else {
        pal[2] = ((((r1 << 15) + (r0 << 15)) >> 16) & 0xf800)
               | ((((g0 << 15) + (g1 << 15)) >> 16) & 0x7e0)
               | ((((b0 << 15) + (b1 << 15)) >> 16) & 0x1f);
        pal[3] = 0;
    }
    for (row = 0; row < 4; row++) {
        unsigned int idx = b[4 + row];
        unsigned short *p = (unsigned short *)((char *)dst + row * pitch);
        for (k = 0; k < 4; k++)
            p[k] = (unsigned short)pal[(idx >> (2 * k)) & 3];
    }
}

/* big-endian 24-bit value at hdr+2 (unpacked size) */
/* 0x57e890 */
unsigned int shp_read_be24_size(void *hdr)
{
    unsigned char *p = (unsigned char *)hdr + 2;
    return ((unsigned int)p[0] << 16) | ((unsigned int)p[1] << 8) | p[2];
}

/* DXT image: header has BE24 byte size at +2 and BE16 width at +6; blocks start at +8.
   flag == 0: only return the size. */
/* 0x57e8b0 */
unsigned int shp_decode_dxt(void *src, unsigned short *dst, int flag)
{
    unsigned char *h = (unsigned char *)src;
    int size = (int)(((unsigned int)h[2] << 16) | ((unsigned int)h[3] << 8) | h[4]);
    int width = (h[6] << 8) | h[7];
    unsigned int *blk = (unsigned int *)(h + 8);
    int y, x;

    if (flag == 0)
        return size;
    for (y = 0; y < size; y += width * 8) {
        for (x = 0; x < width; x += 4) {
            shp_decode_dxt_block(dst, width * 2, blk);
            dst += 4;
            blk += 2;
        }
        dst = (unsigned short *)((char *)dst + width * 6);
    }
    return size;
}
