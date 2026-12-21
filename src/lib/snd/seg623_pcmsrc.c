/* seg623: PCM source reader, sound engine stream queue. */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))
#include <string.h>

#define Q_DONE(s) (*(unsigned short *)((char *)(s) + 0x12))   /* frames consumed since the last stream_consume */
#define Q_SHIFT(s) (*(unsigned char *)((char *)(s) + 0x10))   /* frame shift */

/* source: [0]=buffer, [1]=frames in buffer, [2]=pos, [3]=stream slot, short +0x10 = shift, ushort +0x12 = consumed */
/* 0x587900 */
int pcmsrc_read_queue(int *src, int frames, void *dst)
{
    char *d = (char *)dst;
    int out_count;

    if (Q_DONE(src) != 0) {
        sndeng_stream_consume(src[3], Q_DONE(src));
        Q_DONE(src) = 0;
    }
    while (frames > 0) {
        int n;

        if (src[2] >= src[1]) {
            PS_DATA(src) = (char *)sndeng_stream_pop(src[3], &out_count);
            if (PS_DATA(src) == 0) {
                if (Q_DONE(src) != 0)
                    memset(d, 0, frames << Q_SHIFT(src));
                return Q_DONE(src);
            }
            src[2] = 0;
            src[1] = out_count;
        }
        n = src[1] - src[2];
        if (frames < n)
            n = frames;
        memcpy(d, PS_DATA(src) + (src[2] << Q_SHIFT(src)), n << Q_SHIFT(src));
        frames -= n;
        src[2] += n;
        Q_DONE(src) = (unsigned short)(Q_DONE(src) + n);
        d += n << Q_SHIFT(src);
    }
    return Q_DONE(src);
}

/* 0x587a18 */
int pcmsrc_init_queue(unsigned int stream_id, int *src, int frame_shift, void **read_fn)
{
    int slot = pcmsrc_find_queue_slot(stream_id);

    PS_DATA(src) = 0;
    src[1] = -1;
    src[2] = 0;
    Q_DONE(src) = 0;
    src[3] = slot;
    *(short *)((char *)src + 0x10) = (short)(frame_shift >> 1);
    *read_fn = (void *)(uintptr_t)pcmsrc_read_queue;
    return 0x14;
}
