/* seg496: shape (image record) helpers of the platform library: pixel data size, unpack copy. */
#include "nfs4.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);


/* size in bytes of the pixel data of an image record (tag byte, width in the high word of dword 0.5) */
/* 0x57cc40 */
int shp_get_pixel_data_size(unsigned int *img)
{
    int bits, width;

    if ((*img & 0xff) == 0x7b)
        return (*(int *)((char *)img + 2)) >> 16;
    bits = (&g_bpp_tbl)[*img & 0x7f];
    if (bits == 15)
        bits = 16;
    width = (*(int *)((char *)img + 2)) >> 16;
    bits *= width;
    if ((*img & 0xf0) == 0x40)
        return ((bits + 15) & ~0xf) >> 3;
    return ((bits + 7) & ~7) >> 3;
}

/* if the compressed flag (0x80) is set: allocate, copy the 16-byte header, decompress the body,
   clear the flag and relocate the 24-bit offset field; otherwise return the same record */
/* 0x57cca0 */
unsigned int *shp_unpack_copy(unsigned int *img)
{
    unsigned int *dst = img;
    unsigned int w, w2, off;

    if ((*img & 0xff) & 0x80) {
        unsigned int size = unpack_get_size((unsigned char *)(img + 4));
        dst = mem_alloc("unshp", size + 0x10, 0);
        bcopy(img, dst, 0x10);
        unpack_decode((unsigned char *)(img + 4), (unsigned char *)(dst + 4));
        w = *dst;
        *(unsigned char *)dst = 0;
        w2 = *dst | (w & 0x7f);
        *dst = w2;
        off = (unsigned int)((int)*img >> 8);
        if (off != 0) {
            off = (off + (unsigned int)((uintptr_t)img - (uintptr_t)dst)) & 0xffffff;
            *dst = (w2 & 0xff) | (off << 8);
        }
    }
    return dst;
}
