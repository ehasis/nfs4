/* seg583: EA ADPCM decoder, f32 mono: callback-refilled reader. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [3] source, [4] destination, [5] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))

/* refill callback stored in 0x5c8f8c: gets &dec[5] (data pointer) and &dec[6] (data size) */
typedef void (*adpcm_refill_fn)(void **pdata, int *psize);

/* like adpcm_f32m_read_mem, but the source data comes in chunks from the refill callback;
   returns -1 when there is no source (dec[5] == 0). The 4th register (ECX) is not a parameter. */
/* 0x583800 */
int adpcm_f32m_read_cb(int *dec, int count, void *dst)
{
    int n, pos, k, i;
    short *hdr;

    if (DP(dec, 5) == 0)
        return -1;
    DP(dec, 4) = dst;
    if (count > 0) {
        do {
            if (dec[8] == 0) {
                if (dec[7] + 0x1b < dec[6]) {
                    n = ((dec[6] - dec[7]) / 28) * 28;
                    if (count < n)
                        n = ((count + 0x1b) / 28) * 28;
                    pos = (dec[7] * 15) / 28;
                    dec[0] = n;
                    DP(dec, 3) = DP(dec, 5) + pos;
                    mixer_decode_xa_adpcm_mono(dec);
                    count -= n;
                    dec[7] += n;
                } else {
                    if (DP(dec, 5) != (char *)1 && dec[7] < dec[6]) {
                        pos = (dec[7] * 15) / 28;
                        dec[0] = 28;
                        DP(dec, 3) = DP(dec, 5) + pos;
                        mixer_decode_xa_adpcm_mono(dec);
                        dec[7] += 28;
                        k = dec[7] - dec[6];
                        count -= 28 - k;
                        DP(dec, 4) -= k * 4;
                    }
                    (*(adpcm_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA((char *)dec + 5 * 4), dec + 6);
                    if (DP(dec, 5) == 0) {
                        for (; count > 0; count--) {
                            *(int *)DP(dec, 4) = 0;
                            DP(dec, 4) += 4;
                        }
                    } else {
                        hdr = (short *)DP(dec, 5);
                        *(float *)&dec[1] = (float)hdr[0];
                        dec[7] = 0;
                        *(float *)&dec[2] = (float)hdr[1];
                        DP(dec, 5) += 8;
                    }
                }
            } else {
                i = adpcm_copy_pending(dec[8], dec + 9, count, &DP(dec, 4));
                count -= i;
                dec[8] -= i;
            }
        } while (count > 0);
    }
    DP(dec, 4) += count * 4;
    for (; count < 0; count++) {
        dec[dec[8] + 9] = *(int *)DP(dec, 4);
        DP(dec, 4) += 4;
        dec[8]++;
    }
    return 1;
}

/* open of the f32 mono decoder fed by the refill callback: installs adpcm_f32m_read_cb; no get_pos.
   spec R06 T10: it was assembly (orig_entries) */
/* 0x5839bc */
int adpcm_f32m_open_cb(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)base; (void)a1; (void)a2;
    DP(dec, 5) = (char *)1;
    dec[7] = 0;
    dec[8] = 0;
    dec[1] = 0;
    dec[2] = 0;
    dec[6] = arg;
    *read_fn = (void *)(uintptr_t)adpcm_f32m_read_cb;
    *getpos_fn = 0;
    return 0x90;
}
