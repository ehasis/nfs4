/* seg624: float PCM source, in-memory buffer (get_pos + init). */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))

#define BYTE_AT(p, off) (*(unsigned char *)((char *)(p) + (off)))

/* 0x587a50 */
int pcmsrc_f32_mem_get_pos(int *src)
{
    return src[1];
}

/* fills a 0x1c-byte source. Offsets +0x14/+0x18 are the two format flags (arg names follow names.tsv, the
   open_* wrappers pass (is16, stereo) in this order for the cb/queue variants; see report) */
/* 0x587b34 */
int pcmsrc_init_mem_f32(int *src, void *base, int arg, int chan_shift, int is16, void **read_fn, void **getpos_fn)
{
    src[1] = 0;
    PS_DATA(src) = base;
    src[2] = arg;
    src[3] = chan_shift + is16;
    src[5] = chan_shift;
    src[4] = is16 + 2;
    src[6] = is16;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_mem_f32;
    *getpos_fn = (void *)(uintptr_t)pcmsrc_f32_mem_get_pos;
    return 0x1c;
}

/* the reader of an in-memory float PCM source: src[0] = data, src[1] = position, src[2] = end (frames),
   byte +0x0c = log2 of the source frame size, byte +0x10 = log2 of the float frame size, src[5] = 0 for u8
   data (else s16), byte +0x18 = log2 of the samples per frame. Converts the frames to floats; whatever goes
   past the end comes out as zeros. Returns 1, or -1 when the position is already at the end. spec R06 T10: it was assembly (orig_entries) */
/* 0x587a54 */
int pcmsrc_read_mem_f32(int *src, int frames, float *dst)
{
    unsigned int pos = (unsigned int)src[1];
    char *from;
    int n;

    if (pos >= (unsigned int)src[2])
        return -1;
    src[1] = pos + frames;
    from = PS_DATA(src) + (pos << (BYTE_AT(src, 0x0c) & 31));
    n = (unsigned int)src[1] < (unsigned int)src[2] ? frames : src[2] - pos;
    if (src[5] != 0)
        mixer_convert_s16_to_float(n << (BYTE_AT(src, 0x18) & 31), (short *)from, dst);
    else
        mixer_convert_u8_to_float(n << (BYTE_AT(src, 0x18) & 31), (unsigned char *)from, dst);
    if (n != frames)
        memset((char *)dst + (n << (BYTE_AT(src, 0x10) & 31)), 0, (unsigned int)(frames - n) << (BYTE_AT(src, 0x10) & 31));
    return 1;
}
