/* seg270: platform library, reciprocal table for the fixed-point renderer. */
#include "nfs4.h"


/* the runtime's restoring (hi:lo) / div -> 32-bit quotient (rt_udiv64_by_32, stack-args helper) */
static unsigned int udiv64(unsigned int lo, unsigned int hi, unsigned int div)
{
    unsigned int q = 0, rem = hi;
    int i;

    for (i = 0; i < 32; i++) {
        unsigned int top = lo >> 31;

        lo += lo;
        q += q;
        rem += rem;
        rem += top;
        if (rem >= div) {
            q++;
            rem -= div;
        }
    }
    return q;
}

/* once: tbl[0] = 0, tbl[i] = (2^32 / (4*i)) + 1 for i = 1..0x3ff */
/* 0x54da50 */
void fx_init_reciprocal_table(void)
{
    unsigned int d;

    if (g_recip_done != 0)
        return;
    (&g_recip_tbl)[0] = 0;
    for (d = 4; d != 0x1000; d += 4)
        (&g_recip_tbl)[d >> 2] = udiv64(0, 1, d) + 1;
    g_recip_done++;
}
