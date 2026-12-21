/* seg599: LPC codec: position getter and float word copy. */
#include "nfs4.h"

/* one word copied through the FPU (fld/fstp dword), as the original does: signalling NaNs get
   quieted; the optimizer would turn a C float copy into an integer mov */

/* stream id / position field of the decoder object (+0xd4c) */
/* 0x586450 */
int lpc_get_pos_b(int *dec)
{
    return dec[0x353];
}

/* copy count float words through the FPU; returns max(count, 0) */
/* 0x586458 */
int lpc_copy_words(int *src, int *dst, int count)
{
    float *s = (float *)src;
    float *d = (float *)dst;
    int i = 0;

    while (i < count) {
        cc_fcopy(d, s);
        d++;
        s++;
        i++;
    }
    return i;
}

/* the reader of the in-memory LPC source, f32 words (lpc_copy_words): dec[0x351] = end (samples), dec[0x352] = samples left in
   the frame buffer (0x1b0 words at dec + 0x684), dec[0x353] = position. Delivers count samples, decoding
   frames as needed; whatever goes past the end comes out as zeros. Returns 1, or -1 when the position is
   already at the end. spec R06 T10: it was assembly (orig_entries) */
/* 0x586478 */
int lpc_read_mem_f32(int *dec, int count, int *dst)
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
    lpc_copy_words(buf + (0x1b0 - dec[0x352]), dst, take);
    dst += take;
    dec[0x352] -= take;
    count -= take;
    while (count > 0) {
        lpc_decode_frame(dec, 0);
        dec[0x352] = 0x1b0;
        take = count < 0x1b0 ? count : 0x1b0;
        lpc_copy_words(buf + (0x1b0 - dec[0x352]), dst, take);
        dst += take;
        dec[0x352] -= take;
        count -= take;
    }
    for (; over > 0; over--)
        *dst++ = 0;
    return 1;
}

/* open of the LPC f32 decoder over memory (base: the first frame, arg: the end in samples): parses the
   header, installs lpc_read_mem_f32 and lpc_get_pos_b. Returns the object size. spec R06 T10: it was assembly (orig_entries) */
/* 0x5865a8 */
int lpc_init_mem_f32(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)a1; (void)a2;
    lpc_init_frame_header(base, dec);
    dec[0x352] = 0;
    dec[0x353] = 0;
    dec[0x351] = arg;
    *read_fn = (void *)(uintptr_t)lpc_read_mem_f32;
    *getpos_fn = (void *)(uintptr_t)lpc_get_pos_b;
    return 0xd50;
}
