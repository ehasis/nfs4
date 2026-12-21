/* seg591: EA ADPCM decoder, s16 mono: callback-refilled reader. */
#include "nfs4.h"

/* pointer slots of the decoder state (R09a; R09b: the state is in the mixer channel, g_mx_chans + 0xc of the
   data block, so they are read in the mirror by PSLOT_DATA): DP by dword index, PA by byte offset; [2] = +0x08 source,
   [3] = +0x0c destination, [4] = +0x10 data */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))
#define PA(d, o) (*(char **)PSLOT_DATA((char *)(d) + (o)))
/* the slot that holds the address of the read_fn slot of the caller (R09a) */
#define DFN(d, o) (*(void ***)PSLOT_DATA((char *)(d) + (o)))

/* fields of the decoder state by byte offset */
#define I32AT(d, o) (*(int *)((char *)(d) + (o)))
#define S16AT(d, o) (*(short *)((char *)(d) + (o)))

/* refill callback stored in 0x5c8f8c: gets &dec[4] (data pointer) and &dec[5] (data size) */
typedef void (*adpcm_refill_fn)(void **pdata, int *psize);

#define PENDN(d) (*(short *)((char *)(d) + 0x1c))
#define PENDBUF(d) ((short *)((char *)(d) + 0x1e))
#define S16(d, off) (*(short *)((char *)(d) + (off)))

/* like adpcm_s16m_read_mem, but the source data comes in chunks from the refill callback; returns -1
   when there is no source (dec[4] == 0). dec[4] == 1 means "no data, only refill". The 4th register
   (ECX) is not a parameter. dec[3] = destination, dec[6] = position. */
/* 0x584e10 */
int adpcm_s16m_read_cb(int *dec, int count, void *dst)
{
    int n, pos, k, r;
    short *hdr;

    if (DP(dec, 4) == 0)
        return -1;
    DP(dec, 3) = dst;
    if (count > 0) {
        do {
            if (PENDN(dec) != 0) {
                r = adpcm_copy_pending_s16(PENDN(dec), PENDBUF(dec), count, &DP(dec, 3));
                PENDN(dec) = (short)(PENDN(dec) - r);
                count -= r;
            } else if (dec[6] + 0x1b < dec[5]) {
                n = ((dec[5] - dec[6]) / 28) * 28;
                if (count < n)
                    n = ((count + 0x1b) / 28) * 28;
                pos = (dec[6] * 15) / 28;
                dec[0] = n;
                DP(dec, 2) = DP(dec, 4) + pos;
                adpcm_decode_block_s16_mono(dec);
                dec[6] += n;
                count -= n;
            } else {
                if (DP(dec, 4) != (char *)1 && dec[5] > dec[6]) {
                    pos = (dec[6] * 15) / 28;
                    dec[0] = 28;
                    DP(dec, 2) = DP(dec, 4) + pos;
                    adpcm_decode_block_s16_mono(dec);
                    dec[6] += 28;
                    k = dec[6] - dec[5];
                    DP(dec, 3) -= k * 2;
                    count -= 28 - k;
                }
                (*(adpcm_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA((char *)dec + 4 * 4), dec + 5);
                if (DP(dec, 4) == 0) {
                    memset(DP(dec, 3), 0, count * 2);
                    DP(dec, 3) += count * 2;
                    count = 0;
                } else {
                    hdr = (short *)DP(dec, 4);
                    S16(dec, 6) = hdr[0];
                    S16(dec, 4) = hdr[1];
                    dec[6] = 0;
                    DP(dec, 4) += 8;
                }
            }
        } while (count > 0);
    }
    DP(dec, 3) += count * 2;
    for (; count < 0; count++) {
        PENDBUF(dec)[PENDN(dec)] = *(short *)DP(dec, 3);
        DP(dec, 3) += 2;
        PENDN(dec) = (short)(PENDN(dec) + 1);
    }
    return 1;
}

/* open of the s16 mono decoder fed by the refill callback: installs adpcm_s16m_read_cb; no get_pos. spec R06 T10: it was assembly (orig_entries) */
/* 0x584ff8 */
int adpcm_s16m_open_cb(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)base; (void)a1; (void)a2;
    PA(dec, 0x10) = (char *)1;
    I32AT(dec, 0x18) = 0;
    S16AT(dec, 0x1c) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    I32AT(dec, 0x14) = arg;
    *read_fn = (void *)(uintptr_t)adpcm_s16m_read_cb;
    *getpos_fn = 0;
    return 0x54;
}
