/* seg596: LPC codec: stream position getter, s32->s16 clipping and the in-memory s16 source init. */
#include "nfs4.h"

/* current read position (samples) of the decoder object */
/* 0x585e90 */
int lpc_get_pos(int *dec)
{
    return dec[0x353];
}

/* clip the 17-bit sample low words of src[0..count) into s16: values 0x8000..0xffff -> 0x7fff,
   0x10000..0x17fff -> 0x8000, anything else keeps its low 16 bits */
/* 0x585e98 */
void lpc_clip_s32_to_s16(unsigned int *src, short *dst, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        unsigned int v = src[i] & 0x1ffff;

        if (v > 0x7fff && v < 0x18000)
            v = (v < 0x10000) ? 0x7fff : 0x8000;
        dst[i] = (short)v;
    }
}

/* init a decoder object (dec) on an in-memory stream (end: its length in samples); hdr is the first frame (header parsed
   with lpc_init_frame_header); hands back the read/get_pos callbacks; returns the object size */
/* 0x586010 */
int lpc_init_mem_s16(int unused, int *dec, unsigned char *hdr, int end, int s1, int s2,
                     void **out_read, void **out_getpos)
{
    (void)unused; (void)s1; (void)s2;
    lpc_init_frame_header(hdr, dec);
    dec[0x352] = 0;
    dec[0x353] = 0;
    dec[0x351] = end;
    *out_read = (void *)(uintptr_t)lpc_read_mem_s16;
    *out_getpos = (void *)(uintptr_t)lpc_get_pos;
    return 0xd50;
}

/* the reader of the in-memory LPC source, s16 (clipped by lpc_clip_s32_to_s16): dec[0x351] = end (samples), dec[0x352] = samples left in
   the frame buffer (0x1b0 words at dec + 0x684), dec[0x353] = position. Delivers count samples, decoding
   frames as needed; whatever goes past the end comes out as zeros. Returns 1, or -1 when the position is
   already at the end. spec R06 T10: it was assembly (orig_entries) */
/* 0x585ee8 */
int lpc_read_mem_s16(int *dec, int count, short *dst)
{
    int *buf = dec + 0x684 / 4;
    int over, take;

    if ((unsigned int)dec[0x353] >= (unsigned int)dec[0x351])
        return -1;
    dec[0x353] += count;
    over = dec[0x353] - dec[0x351];
    if (over > 0)
        count -= over;
    else
        over = 0;
    take = count < dec[0x352] ? count : dec[0x352];
    lpc_clip_s32_to_s16((unsigned int *)buf + (0x1b0 - dec[0x352]), dst, take);
    dst += take;
    dec[0x352] -= take;
    count -= take;
    while (count > 0) {
        lpc_decode_frame(dec, 1);
        dec[0x352] = 0x1b0;
        take = count < 0x1b0 ? count : 0x1b0;
        lpc_clip_s32_to_s16((unsigned int *)buf + (0x1b0 - dec[0x352]), dst, take);
        dst += take;
        dec[0x352] -= take;
        count -= take;
    }
    for (; over > 0; over--)
        *dst++ = 0;
    return 1;
}
