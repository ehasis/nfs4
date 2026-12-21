/* seg622: PCM source reader, buffer refilled through a callback. */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))
#include <string.h>

/* refill callback (global at 0x5c8f8c): eax = source, edx = &src[1] (the callback sets src[0] and src[1]); 0 = ok */
typedef int (*pcm_refill_fn)(void **psrc, int *count);

/* source: [0]=data (0 = closed), [1]=frames in buffer, [2]=pos, byte at +0xc = frame shift */
/* 0x5877e0 */
int pcmsrc_read_cb(int *src, int frames, void *dst)
{
    char *d = (char *)dst;

    if (PS_DATA(src) == 0)
        return -1;
    while (frames > 0) {
        int n;
        int shift;

        if (src[2] >= src[1]) {
            if ((*(pcm_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA(src), src + 1) != 0 || PS_DATA(src) == 0) {
                memset(d, 0, frames << *(unsigned char *)(src + 3));
                src[2] = 0;
                src[1] = 0;
                return 1;
            }
            src[2] = 0;
        }
        n = src[1] - src[2];
        if (frames < n)
            n = frames;
        shift = *(unsigned char *)(src + 3);
        memcpy(d, PS_DATA(src) + (src[2] << shift), n << shift);
        src[2] += n;
        frames -= n;
        d += n << shift;
    }
    return 1;
}

/* 0x5878d4 */
int pcmsrc_init_cb(int *src, int frame_shift, void **read_fn)
{
    PS_DATA(src) = (char *)1;
    src[1] = 0;
    src[2] = 0;
    src[3] = frame_shift >> 1;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_cb;
    return 0x10;
}
