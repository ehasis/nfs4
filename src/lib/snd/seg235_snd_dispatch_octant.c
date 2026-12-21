/* seg235: sound, octant dispatch (angle estimate from two signed offsets, used by racesnd pan code). */
#include "nfs4.h"

/* edx:eax / ecx (unsigned 64 by 32 bit), as the original `div ecx` with eax = 0 */

/* Folds the signs of x and y, takes the ratio min/max of the absolute values in 0..256 (table at
   0x5c6248, 32.0 fixed point rounded to 8 bits) and maps it to a 0..0x400 "angle" per octant
   (original: jump table of tiny code blobs at 0x54af49 that all end in the function epilogue). */
/* 0x54af00 */
int snd_dispatch_by_octant(int x, int y)
{
    int flags = 0, a, b, t;
    unsigned int q;

    a = y;
    b = x;
    if (a < 0) {
        flags |= 8;
        a = -a;
    }
    if (b < 0) {
        flags |= 0x10;
        b = -b;
    }
    if (b == a) {
        t = 0x80;
    } else {
        if (b > a) {
            int s = a;
            a = b;
            b = s;
            flags |= 4;
        }
        /* a = larger, b = smaller; q = (b << 32) / a, then >> 24 rounded */
        q = cc_div64((unsigned int)b, 0, (unsigned int)a);
        q = (q >> 24) + ((q >> 23) & 1);
        t = (&DAT_005c6248)[q];
    }
    switch (flags) {
    case 0:    return t;
    case 4:    return 0x100 - t;
    case 8:    return 0x200 - t;
    case 0xc:  return t + 0x100;
    case 0x10: return -t;
    case 0x14: return t - 0x100;
    case 0x18: return t - 0x200;
    default:   return -t - 0x100;       /* 0x1c */
    }
}
