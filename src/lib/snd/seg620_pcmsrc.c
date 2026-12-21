/* seg620: PCM source reader, in-memory buffer (get_pos + init). */
#include "nfs4.h"

/* word 0 of the source: the data pointer (R09a); the source is in the mixer channel (g_mx_chans + 0xc, data
   block), so it is read in the mirror by PSLOT_DATA (R09b) */
#define PS_DATA(s) (*(char **)PSLOT_DATA(s))

/* current position (in frames) of an in-memory source */
/* 0x587650 */
int pcmsrc_mem_get_pos(int *src)
{
    return src[1];
}

/* fills a 0x10-byte memory source; the read function is pcmsrc_read_mem */
/* 0x587700 */
int pcmsrc_init_mem(int *src, void *base, int arg, int frame_shift, void **read_fn, void **getpos_fn)
{
    src[1] = 0;
    PS_DATA(src) = base;
    src[2] = arg;
    src[3] = frame_shift >> 1;
    *read_fn = (void *)(uintptr_t)pcmsrc_read_mem;
    *getpos_fn = (void *)(uintptr_t)pcmsrc_mem_get_pos;
    return 0x10;
}

/* the reader of an in-memory PCM source: src[0] = data, src[1] = position, src[2] = end (frames), byte
   src[3] = log2 of the frame size. Copies the frames; whatever goes past the end comes out as zeros.
   Returns 1, or -1 when the position is already at the end. spec R06 T10: it was assembly (orig_entries) */
/* 0x587654 */
int pcmsrc_read_mem(int *src, int frames, void *dst)
{
    unsigned int pos = (unsigned int)src[1];
    int shift = *(unsigned char *)(src + 3) & 31, n;

    if (pos >= (unsigned int)src[2])
        return -1;
    src[1] = pos + frames;
    if ((unsigned int)src[1] < (unsigned int)src[2]) {
        memcpy(dst, PS_DATA(src) + (pos << shift), (unsigned int)frames << shift);
        return 1;
    }
    n = src[2] - pos;
    memcpy(dst, PS_DATA(src) + (pos << shift), (unsigned int)n << shift);
    memset((char *)dst + (n << shift), 0, (unsigned int)(frames - n) << shift);
    return 1;
}
