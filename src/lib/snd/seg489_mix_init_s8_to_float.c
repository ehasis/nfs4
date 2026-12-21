/* seg489: sound mixer, signed 8-bit to float lookup table. */
#include "nfs4.h"


/* table[(uchar)i] = i * scale, for i = -128..127 */
/* 0x57c5c0 */
void mix_init_s8_to_float_table(void)
{
    int i;

    for (i = -128; i <= 127; i++)
        (&g_s8_to_float)[(unsigned char)i] = (float)(i * DAT_005ab45c);
}
