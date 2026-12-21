/* seg625: float PCM sources, looping and callback-refilled buffers (convert to float while reading). */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))
#include <string.h>

#define BYTE_AT(p, off) (*(unsigned char *)((char *)(p) + (off)))

/* refill callback (global at 0x5c8f8c): eax = source, edx = &src[1]; 0 = ok */
typedef int (*pcm_refill_fn)(void **psrc, int *count);

/* loop source: [0]=data [1]=pos [2]=loop start [3]=last frame; bytes +0x10 src frame shift, +0x14 dst frame shift,
   +0x1c sample-count shift; dword +0x18 selects s16 (nonzero) or u8 input */
/* 0x587b80 */
int pcmsrc_read_loop_f32(int *src, int frames, float *dst)
{
    while (frames > 0) {
        int n = src[3] - src[1] + 1;
        char *from;

        if (frames < n)
            n = frames;
        from = PS_DATA(src) + (src[1] << BYTE_AT(src, 0x10));
        if (src[6] == 0)
            mixer_convert_u8_to_float(n << BYTE_AT(src, 0x1c), (unsigned char *)from, dst);
        else
            mixer_convert_s16_to_float(n << BYTE_AT(src, 0x1c), (short *)from, dst);
        src[1] += n;
        dst = (float *)((char *)dst + (n << BYTE_AT(src, 0x14)));
        frames -= n;
        if ((unsigned int)src[1] > (unsigned int)src[3])
            src[1] = src[2];
    }
    return 1;
}

/* 0x587c10 */
int pcmsrc_init_loop_f32(int *src, void *base, int loop_start, int end, int chan_shift, int is16, void **read_fn)
{
    src[1] = 0;
    PS_DATA(src) = base;
    src[2] = loop_start;
    src[3] = end;
    src[4] = chan_shift + is16;
    src[5] = is16 + 2;
    src[7] = is16;
    src[6] = chan_shift;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_loop_f32;
    return 0x20;
}

/* callback source: [0]=data (0 = closed) [1]=frames in buffer [2]=pos; bytes +0xc src frame shift, +0x10 dst
   frame shift, +0x18 sample-count shift; dword +0x14 selects s16 (nonzero) or u8 input */
/* 0x587c50 */
int pcmsrc_read_cb_f32(int *src, int frames, float *dst)
{
    if (PS_DATA(src) == 0)
        return -1;
    while (frames > 0) {
        int n;
        char *from;

        if (src[2] >= src[1]) {
            if ((*(pcm_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA(src), src + 1) != 0 || PS_DATA(src) == 0) {
                memset(dst, 0, frames << BYTE_AT(src, 0x10));
                src[2] = 0;
                src[1] = 0;
                return 1;
            }
            src[2] = 0;
        }
        n = src[1] - src[2];
        if (frames < n)
            n = frames;
        from = PS_DATA(src) + (src[2] << BYTE_AT(src, 0x0c));
        if (src[5] == 0)
            mixer_convert_u8_to_float(n << BYTE_AT(src, 0x18), (unsigned char *)from, dst);
        else
            mixer_convert_s16_to_float(n << BYTE_AT(src, 0x18), (short *)from, dst);
        src[2] += n;
        dst = (float *)((char *)dst + (n << BYTE_AT(src, 0x10)));
        frames -= n;
    }
    return 1;
}

/* 0x587d38 */
int pcmsrc_init_cb_f32(int *src, int chan_shift, int is16, void **read_fn)
{
    PS_DATA(src) = (char *)1;
    src[1] = 0;
    src[2] = 0;
    src[3] = chan_shift + is16;
    src[5] = chan_shift;
    src[4] = is16 + 2;
    src[6] = is16;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_cb_f32;
    return 0x1c;
}
