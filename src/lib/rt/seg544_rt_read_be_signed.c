/* seg544: runtime helper reading big-endian integers. */
#include "nfs4.h"

/* big-endian integer of nbytes (1..4) at p, sign-extended for 1..3 bytes */
/* 0x582910 */
int rt_read_be_signed(unsigned char *p, int nbytes)
{
    int v = 0;
    int k = nbytes;

    while (k-- != 0)
        v = (v << 8) + *p++;
    if (nbytes == 1 && v > 0x7f)
        v -= 0x100;
    if (nbytes == 2 && v > 0x7fff)
        v -= 0x10000;
    if (nbytes == 3 && v > 0x7fffff)
        v -= 0x1000000;
    return v;
}
