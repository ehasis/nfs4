/* seg222: sound play parameter defaults. */
#include "nfs4.h"

/* fills the 0x14-byte play-parameter struct with defaults */
/* 0x549c20 */
int snd_init_play_params(unsigned int *p)
{
    unsigned char *b = (unsigned char *)p;

    *p = 0xffffffff;
    b[4] = 0xff;
    b[5] = 0x3c;
    *(unsigned short *)(b + 0xc) = 0x1000;
    b[6] = 0x7f;
    b[7] = 0x40;
    b[8] = 0x7f;
    b[9] = 0x40;
    b[0xa] = 0x7f;
    b[0xb] = 0;
    *(unsigned short *)(b + 0x10) = 0;
    *(unsigned short *)(b + 0x12) = 0;
    return 0;
}
