/* seg257: platform library, 16.16 fixed-point sine/cosine with linear interpolation. */
#include "nfs4.h"

/* quarter-wave table: 257 entries, angle unit = 1/1024 of a turn */

/* table sine of a 10-bit angle (bits 0-7 index, bit 8 mirrors, bit 9 negates) */
static int sin_tbl_lookup(int a)
{
    int ix = a & 0xff;
    int v;

    if ((a & 0x100) != 0)
        ix = 0x100 - ix;
    v = (&g_sin_tbl)[ix];
    return (a & 0x200) != 0 ? -v : v;
}

/* sin of a 16-bit angle (1024 steps of 64 sub-steps): table value + linear correction */
/* 0x54ce80 */
int fx_sin(unsigned int angle)
{
    int frac = (int)(angle & 0x3f) * 0x6487e;
    int idx = (int)angle >> 6;
    int s = sin_tbl_lookup(idx);
    int c = sin_tbl_lookup(idx + 0x100);

    return s + (((c >> 2) * (frac >> 9)) >> 21);
}

/* cos of a 16-bit angle: same table, quarter turn shifted */
/* 0x54cef0 */
int fx_cos(unsigned int angle)
{
    int frac = (int)(angle & 0x3f) * 0x6487e;
    int idx = (int)angle >> 6;
    int c = sin_tbl_lookup(idx + 0x100);
    int s = sin_tbl_lookup(idx);

    return c + (((-s >> 2) * (frac >> 9)) >> 21);
}
