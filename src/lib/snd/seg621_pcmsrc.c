/* seg621: PCM source reader, looping memory buffer. */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))
#include <string.h>

/* source: [0]=data, [1]=pos, [2]=loop start, [3]=last frame, byte at +0x10 = frame shift */
/* 0x587730 */
int pcmsrc_read_loop(int *src, int frames, void *dst)
{
    char *d = (char *)dst;

    while (frames > 0) {
        int n = src[3] - src[1] + 1;
        int shift = *(unsigned char *)(src + 4);

        if (frames < n)
            n = frames;
        memcpy(d, PS_DATA(src) + (src[1] << shift), n << shift);
        frames -= n;
        d += n << shift;
        src[1] += n;
        if ((unsigned int)src[1] > (unsigned int)src[3])
            src[1] = src[2];
    }
    return 1;
}

/* 0x5877a8 */
int pcmsrc_init_loop(int *src, void *base, int loop_start, int end, int frame_shift, void **read_fn)
{
    src[1] = 0;
    PS_DATA(src) = base;
    src[2] = loop_start;
    src[3] = end;
    src[4] = frame_shift >> 1;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_loop;
    return 0x14;
}
