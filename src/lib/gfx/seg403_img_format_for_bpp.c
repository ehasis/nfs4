/* seg403: image format tag for a bits-per-pixel value. */
#include "nfs4.h"

/* bpp -> image format tag (1->0x79, 4->0x7a, 8->0x7b, 15->0x7e, 16->0x78, 24->0x7f, 32->0x7d, else 0) */
/* 0x56ad10 */
unsigned int img_format_for_bpp(unsigned int bpp)
{
    switch (bpp) {
    case 1:  return 0x79;
    case 4:  return 0x7a;
    case 8:  return 0x7b;
    case 15: return 0x7e;
    case 16: return 0x78;
    case 24: return 0x7f;
    case 32: return 0x7d;
    }
    return 0;
}
