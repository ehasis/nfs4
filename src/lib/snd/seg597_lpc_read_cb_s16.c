/* seg597: LPC codec: callback-refilled reader producing s16 samples. */
#include "nfs4.h"

/* pointer words of the decoder object (R09a; R09b: the object is in the mixer channel, g_mx_chans + 0xc of the
   data block, so they are read in the mirror by PSLOT_DATA): [0] the byte pointer of the bit reader, [0x351] (+0xd44)
   the source packet in the callback and queue modes (the end in samples in the memory mode) */
#define BS_PTR(d)  (*(unsigned char **)PSLOT_DATA(d))
#define LPC_SRC(d) (*(unsigned char **)PSLOT_DATA((char *)(d) + 0x351 * 4))

typedef int (*lpc_refill_fn)(void **pptr, int *plen);

/* read `count` s16 samples into dst; returns 1, or -1 when the decoder has no source; on
   underrun the rest of dst is zeroed */
/* 0x586060 */
int lpc_read_cb_s16(int *dec, int count, short *dst)
{
    float *out = (float *)dec + 0x1a1;

    if (LPC_SRC(dec) == 0)
        return -1;
    while (count > 0) {
        int n;

        if (dec[0x353] >= dec[0x352]) {
            int r = (*(lpc_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA((char *)dec + 0x351 * 4), &dec[0x352]);

            if (r == 0 && LPC_SRC(dec) != 0) {
                unsigned char *s = LPC_SRC(dec);

                if (s[0] != 0) {
                    lpc_init_frame_header(s + 1, dec);
                } else {
                    dec[1] = s[1];
                    dec[2] = 8;
                    BS_PTR(dec) = LPC_SRC(dec) + 2;
                }
                dec[0x353] = 0;
            } else {
                memset(dst, 0, count * 2);
                dec[0x353] = 0;
                dec[0x352] = 0;
                return 1;
            }
        }
        if (dec[0x354] <= 0) {
            lpc_decode_frame(dec, 1);
            dec[0x354] = 0x1b0;
        }
        n = dec[0x352] - dec[0x353];
        if (n > count)
            n = count;
        if (n > dec[0x354])
            n = dec[0x354];
        lpc_clip_s32_to_s16((unsigned int *)(out + (0x1b0 - dec[0x354])), dst, n);
        dec[0x353] += n;
        dst += n;
        dec[0x354] -= n;
        count -= n;
    }
    return 1;
}

/* open of the LPC s16 decoder fed by the refill callback: installs lpc_read_cb_s16; no get_pos. Returns the
   object size. spec R06 T10: it was assembly (orig_entries) */
/* 0x5861f0 */
int lpc_init_cb_s16(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)base; (void)arg; (void)a1; (void)a2;
    LPC_SRC(dec) = (unsigned char *)1;
    dec[0x352] = 0;
    dec[0x353] = 0;
    dec[0x354] = 0;
    *getpos_fn = 0;
    *read_fn = (void *)(uintptr_t)lpc_read_cb_s16;
    return 0xd54;
}
