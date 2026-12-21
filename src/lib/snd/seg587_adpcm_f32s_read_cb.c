/* seg587: EA ADPCM decoder, f32 stereo: callback-refilled reader. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [5] source, [6] destination, [7] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))

/* refill callback stored in 0x5c8f8c: gets &dec[7] (data pointer) and &dec[8] (data size) */
typedef void (*adpcm_refill_fn)(void **pdata, int *psize);

/* like adpcm_f32s_read_mem, but source data arrives in chunks from the refill callback; returns -1
   when there is no source (dec[7] == 0). dec[7] == 1 means "no data, only refill". The 4th register
   (ECX) is not a parameter. Pending frames: dec[10] count, dec[11..] 2 floats each. */
/* 0x584380 */
int adpcm_f32s_read_cb(int *dec, int count, void *dst)
{
    int pos, k, i;
    short *hdr;

    if (DP(dec, 7) == 0)
        return -1;
    DP(dec, 6) = dst;
    if (count > 0) {
        do {
            if (dec[10] == 0) {
                if (dec[9] + 0x1b < dec[8]) {
                    pos = (dec[9] * 30) / 28;
                    dec[0] = 28;
                    DP(dec, 5) = DP(dec, 7) + pos;
                    mixer_decode_xa_adpcm_stereo(dec);
                    count -= 28;
                    dec[9] += 28;
                } else {
                    if (DP(dec, 7) != (char *)1) {
                        pos = (dec[9] * 30) / 28;
                        dec[0] = 28;
                        DP(dec, 5) = DP(dec, 7) + pos;
                        mixer_decode_xa_adpcm_stereo(dec);
                        dec[9] += 28;
                        k = dec[9] - dec[8];
                        count -= 28 - k;
                        DP(dec, 6) -= k * 8;
                    }
                    (*(adpcm_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA((char *)dec + 7 * 4), dec + 8);
                    if (DP(dec, 7) == 0) {
                        for (count *= 2; count > 0; count--) {
                            *(int *)DP(dec, 6) = 0;
                            DP(dec, 6) += 4;
                        }
                    } else {
                        hdr = (short *)DP(dec, 7);
                        *(float *)&dec[1] = (float)hdr[0];
                        *(float *)&dec[2] = (float)hdr[1];
                        *(float *)&dec[3] = (float)hdr[2];
                        *(float *)&dec[4] = (float)hdr[3];
                        dec[9] = 0;
                        DP(dec, 7) += 8;
                    }
                }
            } else {
                i = adpcm_copy_pending_stereo(dec[10], dec + 11, count, &DP(dec, 6));
                count -= i;
                dec[10] -= i;
            }
        } while (count > 0);
    }
    DP(dec, 6) += count * 8;
    for (; count < 0; count++) {
        dec[dec[10] * 2 + 11] = *(int *)DP(dec, 6);
        dec[dec[10] * 2 + 12] = *(int *)(DP(dec, 6) + 4);
        DP(dec, 6) += 8;
        dec[10]++;
    }
    return 1;
}

/* open of the f32 stereo decoder fed by the refill callback: installs adpcm_f32s_read_cb; no get_pos.
   spec R06 T10: it was assembly (orig_entries) */
/* 0x58452c */
int adpcm_f32s_open_cb(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)base; (void)a1; (void)a2;
    DP(dec, 7) = (char *)1;
    dec[9] = 0;
    dec[10] = 0;
    dec[1] = 0;
    dec[2] = 0;
    dec[3] = 0;
    dec[4] = 0;
    dec[8] = arg;
    *read_fn = (void *)(uintptr_t)adpcm_f32s_read_cb;
    *getpos_fn = 0;
    return 0x104;
}
