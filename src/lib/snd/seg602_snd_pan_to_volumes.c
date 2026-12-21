/* seg602: sound, pan to left/right volumes (snd_pan_to_volumes). */
#include "nfs4.h"


/* pan is a 16-bit angle: p = pan >> 6, bit 8 of p mirrors the table index (256 - i), bit 9 negates the
   table value; left = (0x10000 - v) * volume >> 16, right = (0x10000 + v) * volume >> 16, both clamped to 0x7f */
/* 0x586a40 */
void snd_pan_to_volumes(int pan, int volume, unsigned int *left, unsigned int *right)
{
    int p = pan >> 6;
    int mirror = -((p >> 8) & 1);       /* 0 or -1 */
    int negate = -((p >> 9) & 1);       /* 0 or -1 */
    int idx, v;
    unsigned int l, r;

    idx = (((p & 0xff) ^ mirror) & 0xff) - mirror;
    v = ((&g_sin_tbl)[idx] ^ negate) - negate;
    l = (unsigned int)((0x10000 - v) * volume) >> 16;
    *left = l;
    if ((int)l > 0x7f)
        *left = 0x7f;
    r = (unsigned int)(volume * (v + 0x10000)) >> 16;
    *right = r;
    if ((int)r > 0x7f)
        *right = 0x7f;
}
