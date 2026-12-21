/* seg582: EA ADPCM decoder, f32 mono: pending-sample copy helper and the memory reader. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [3] source, [4] destination, [5] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))
/* the slot that holds the address of the read_fn slot of the caller (R09a) */
#define DFN(d, i) (*(void ***)PSLOT_DATA((char *)(d) + (i) * 4))

#define FL(x) (*(float *)&(x))

/* float copy through the x87 stack (fld/fstp: quiets signalling NaNs), as the original does; plain C
   float copies may turn into integer moves depending on register pressure */

/* copies min(have,want) dwords (as floats: fld/fstp, which quiets signalling NaNs) from the pending buffer to *dst (advancing it), then compacts the
   rest of the pending buffer to its start; returns the number copied */
/* 0x5833b0 */
int adpcm_copy_pending(int have, int *pending, int want, char **dst)
{
    float *out = (float *)*dst;
    float *src;
    int n, i;

    n = want;
    if (have < want)
        n = have;
    i = 0;
    src = (float *)pending;
    if (n > 0) {
        do {
            cc_fcopy(out, src);
            out++;
            src++;
            i++;
        } while (i < n);
    }
    if (i < have) {
        src = (float *)pending + i;
        do {
            cc_fcopy((float *)pending, src);
            pending++;
            src++;
            i++;
        } while (i < have);
    }
    *dst = (char *)out;
    return n;
}

/* decodes 28-sample / 15-byte blocks from a memory buffer into the float destination dst;
   dec[10] = number of pending (decoded but not yet delivered) samples at dec[11..] */
/* 0x58340c */
int adpcm_f32m_read_mem(int *dec, int count, void *dst)
{
    int pos, n, tail, i;
    char *keep;
    int buf[28];

    DP(dec, 4) = dst;
    if (count > 0) {
        do {
            if (dec[10] == 0) {
                if (dec[7] + 0x1b < dec[9]) {
                    pos = (dec[7] * 15) / 28;
                    dec[0] = 28;
                    DP(dec, 3) = DP(dec, 5) + pos;
                    mixer_decode_xa_adpcm_mono(dec);
                    count -= 28;
                    dec[7] += 28;
                } else {
                    keep = DP(dec, 4);
                    pos = (dec[7] * 15) / 28;
                    dec[0] = 28;
                    DP(dec, 4) = (char *)(dec + 11);
                    DP(dec, 3) = DP(dec, 5) + pos;
                    mixer_decode_xa_adpcm_mono(dec);
                    dec[7] += 28;
                    n = 28 - (dec[7] - dec[9]);
                    dec[10] = n;
                    dec[7] = (dec[8] / 28) * 28;
                    dec[1] = dec[0x42];
                    dec[2] = dec[0x43];
                    dec[10] = n + 1;
                    if (dec[8] % 28 != 0) {
                        dec[0] = 28;
                        DP(dec, 3) = DP(dec, 5) + (dec[7] * 15) / 28;
                        DP(dec, 4) = (char *)buf;
                        mixer_decode_xa_adpcm_mono(dec);
                        tail = (dec[7] + 28) - dec[8];
                        dec[7] += 28;
                        for (i = 0; i < tail; i++) {
                            cc_fcopy((float *)&dec[dec[10] + 11], (float *)&buf[28 - tail + i]);
                            dec[10]++;
                        }
                    }
                    DP(dec, 4) = keep;
                }
            } else {
                n = adpcm_copy_pending(dec[10], dec + 11, count, &DP(dec, 4));
                count -= n;
                dec[10] -= n;
            }
        } while (count > 0);
    }
    DP(dec, 4) += count * 4;
    for (; count < 0; count++) {
        dec[dec[10] + 11] = *(int *)DP(dec, 4);
        DP(dec, 4) += 4;
        dec[10]++;
    }
    return 1;
}

/* the f32 mono reader of the "loop" open before the switch: as adpcm_f32m_read_plain with dec[8] = end of
   the first pass, dec[10] = pending count at dec[11..]. Once less than a block is left before the end it
   keeps the predictor (dec[0x42..0x43]), installs adpcm_f32m_read_mem in the slot dec[0x44] and lets it
   deliver the rest. Returns 1. spec R06 T10: it was assembly (orig_entries) */
/* 0x5835d4 */
int adpcm_f32m_read_loop_start(int *dec, int count, void *dst)
{
    int i, k, n, rest;

    DP(dec, 4) = dst;
    if (count <= dec[10]) {
        for (i = 0; i < count; i++) {
            *(int *)DP(dec, 4) = dec[11 + i];
            DP(dec, 4) += 4;
        }
        for (k = 0; i < dec[10]; i++, k++)
            cc_fcopy((float *)&dec[11 + k], (float *)&dec[11 + i]);
        dec[10] = k;
        return 1;
    }
    for (k = 0; k < dec[10]; k++) {
        cc_fcopy((float *)DP(dec, 4), (float *)&dec[11 + k]);
        DP(dec, 4) += 4;
    }
    rest = count - dec[10];
    n = dec[8] - dec[7] - 0x1b;
    if (rest < n)
        n = rest;
    if (n < 0)
        n = 0;
    dec[0] = n;
    DP(dec, 3) = DP(dec, 5) + (dec[7] * 15) / 28;
    mixer_decode_xa_adpcm_mono(dec);
    dec[7] = dec[7] + n - dec[0];
    k = 0;
    for (i = dec[0]; i < 0; i++, k++)
        cc_fcopy((float *)&dec[11 + k], (float *)(DP(dec, 4) + i * 4));
    dec[10] = k;
    DP(dec, 4) -= k * 4;
    if (dec[8] - dec[7] < 0x1c) {
        cc_fcopy((float *)&dec[0x42], (float *)&dec[1]);
        dec[0x43] = dec[2];
        *DFN(dec, 0x44) = (void *)(uintptr_t)adpcm_f32m_read_mem;
        if (rest - n > 0)
            adpcm_f32m_read_mem(dec, rest - n, DP(dec, 4));
    }
    return 1;
}

/* open of the f32 mono decoder over memory with a loop (dec[8] = a1, dec[9] = a2, as adpcm_f32m_read_mem
   reads them): installs
   adpcm_f32m_read_loop_start, keeps the slot for the switch to adpcm_f32m_read_mem; no get_pos. Returns the
   state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x5837a0 */
int adpcm_f32m_open_loop(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn,
                         void **getpos_fn)
{
    (void)unused;
    dec[7] = 0;
    dec[10] = 0;
    dec[1] = 0;
    dec[2] = 0;
    DP(dec, 5) = base;
    dec[6] = arg;
    dec[8] = a1;
    dec[9] = a2;
    DFN(dec, 0x44) = read_fn;
    *read_fn = (void *)(uintptr_t)adpcm_f32m_read_loop_start;
    *getpos_fn = 0;
    return 0x114;
}
