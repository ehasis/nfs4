/* seg626: float PCM source, sound engine stream queue. */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))
#include <string.h>

#define BYTE_AT(p, off) (*(unsigned char *)((char *)(p) + (off)))

/* queue source: [0]=buffer [1]=frames in buffer [2]=pos [3]=stream slot [4]=frames consumed; bytes +0x14 src frame
   shift, +0x15 dst frame shift, +0x16 selects s16 (nonzero) or u8 input, +0x17 sample-count shift */
/* 0x587d70 */
int pcmsrc_read_queue_f32(int *src, int frames, float *dst)
{
    int out_count;

    if (src[4] != 0) {
        sndeng_stream_consume(src[3], src[4]);
        src[4] = 0;
    }
    while (frames > 0) {
        int n;
        char *from;

        if (src[2] >= src[1]) {
            PS_DATA(src) = (char *)sndeng_stream_pop(src[3], &out_count);
            if (PS_DATA(src) == 0) {
                if (src[4] != 0)
                    memset(dst, 0, frames << BYTE_AT(src, 0x15));
                return src[4];
            }
            src[2] = 0;
            src[1] = out_count;
        }
        n = src[1] - src[2];
        if (frames < n)
            n = frames;
        from = PS_DATA(src) + (src[2] << BYTE_AT(src, 0x14));
        if (BYTE_AT(src, 0x16) == 0)
            mixer_convert_u8_to_float(n << BYTE_AT(src, 0x17), (unsigned char *)from, dst);
        else
            mixer_convert_s16_to_float(n << BYTE_AT(src, 0x17), (short *)from, dst);
        frames -= n;
        src[2] += n;
        dst = (float *)((char *)dst + (n << BYTE_AT(src, 0x15)));
        src[4] += n;
    }
    return src[4];
}

/* b, c: low bytes are stored as format flags (see report); the byte fields are written exactly like the original */
/* 0x587e70 */
int pcmsrc_init_queue_f32(unsigned int stream_id, int *src, int b, int c, void **read_fn)
{
    int slot = pcmsrc_find_queue_slot(stream_id);

    PS_DATA(src) = 0;
    src[1] = -1;
    src[2] = 0;
    src[3] = slot;
    src[4] = 0;
    BYTE_AT(src, 0x14) = (unsigned char)(b + c);
    BYTE_AT(src, 0x16) = (unsigned char)b;
    BYTE_AT(src, 0x15) = (unsigned char)(c + 2);
    BYTE_AT(src, 0x17) = (unsigned char)c;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_queue_f32;
    return 0x18;
}
