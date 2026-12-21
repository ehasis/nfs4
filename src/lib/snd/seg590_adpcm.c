/* seg590: EA ADPCM decoder, s16 mono: pending-sample copy helper and the memory reader. */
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

/* number of pending samples: a SHORT at dec+0x24; the pending samples are shorts at dec+0x26 */
#define PENDN(d) (*(short *)((char *)(d) + 0x24))
#define PENDBUF(d) ((short *)((char *)(d) + 0x26))
#define S16(d, off) (*(short *)((char *)(d) + (off)))

/* copies min(have,want) 16-bit samples from the pending buffer to *dst (advancing it), compacts the
   remainder to the start of the pending buffer; returns the number copied */
/* 0x5849c0 */
int adpcm_copy_pending_s16(int have, short *pending, int want, char **dst)
{
    short *out = (short *)*dst;
    short *src;
    int n, i;

    n = want;
    if (have < want)
        n = have;
    i = 0;
    src = pending;
    if (n > 0) {
        do {
            *out++ = *src++;
            i++;
        } while (i < n);
    }
    if (i < have) {
        short *from = pending + i;
        short *to = pending;
        do {
            *to++ = *from++;
            i++;
        } while (i < have);
    }
    *dst = (char *)out;
    return n;
}

/* decodes 28-sample / 15-byte mono blocks from a memory buffer into the s16 destination dec[3];
   dec[4] = data, dec[6] = position, dec[7] = loop point, dec[8] = end */
/* 0x584a28 */
int adpcm_s16m_read_mem(int *dec, int count, void *dst)
{
    int pos, tail, i, n;
    char *keep;
    short buf[28];

    DP(dec, 3) = dst;
    if (count > 0) {
        do {
            if (PENDN(dec) == 0) {
                if (dec[6] + 0x1b < dec[8]) {
                    pos = (dec[6] * 15) / 28;
                    dec[0] = 28;
                    DP(dec, 2) = DP(dec, 4) + pos;
                    adpcm_decode_block_s16_mono(dec);
                    count -= 28;
                    dec[6] += 28;
                } else {
                    keep = DP(dec, 3);
                    pos = (dec[6] * 15) / 28;
                    dec[0] = 28;
                    DP(dec, 3) = (char *)PENDBUF(dec);
                    DP(dec, 2) = DP(dec, 4) + pos;
                    adpcm_decode_block_s16_mono(dec);
                    dec[6] += 28;
                    PENDN(dec) = (short)(28 - ((short)dec[6] - (short)dec[8]));
                    S16(dec, 6) = S16(dec, 0x94);
                    S16(dec, 4) = S16(dec, 0x96);
                    PENDN(dec) = (short)(PENDN(dec) + 1);
                    dec[6] = (dec[7] / 28) * 28;
                    if (dec[7] % 28 != 0) {
                        dec[0] = 28;
                        DP(dec, 2) = DP(dec, 4) + (dec[6] * 15) / 28;
                        DP(dec, 3) = (char *)buf;
                        adpcm_decode_block_s16_mono(dec);
                        tail = (dec[6] + 28) - dec[7];
                        dec[6] += 28;
                        for (i = 0; i < tail; i++) {
                            PENDBUF(dec)[PENDN(dec)] = buf[28 - tail + i];
                            PENDN(dec) = (short)(PENDN(dec) + 1);
                        }
                    }
                    DP(dec, 3) = keep;
                }
            } else {
                n = adpcm_copy_pending_s16(PENDN(dec), PENDBUF(dec), count, &DP(dec, 3));
                PENDN(dec) = (short)(PENDN(dec) - n);
                count -= n;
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

/* the s16 mono reader of the "loop" open before the switch: as adpcm_s16m_read_plain with +0x1c = end of the
   first pass, short +0x24 = pending count (shorts at +0x26). Once less than a block is left before that end it
   keeps the predictor (+0x94 = +6, +0x96 = +4), installs adpcm_s16m_read_mem in the slot +0x98 and lets it
   deliver the rest. Returns 1. spec R06 T10: it was assembly (orig_entries) */
/* 0x584c0c */
int adpcm_s16m_read_loop_start(int *dec, int count, void *dst)
{
    short *pend = &S16AT(dec, 0x26);
    int i, k, n, rest;

    PA(dec, 0x0c) = dst;
    if (count <= S16AT(dec, 0x24)) {
        for (i = 0; i < count; i++) {
            *(short *)PA(dec, 0x0c) = pend[i];
            PA(dec, 0x0c) += 2;
        }
        for (k = 0; i < S16AT(dec, 0x24); i++, k++)
            pend[k] = pend[i];
        S16AT(dec, 0x24) = (short)k;
        return 1;
    }
    for (k = 0; k < S16AT(dec, 0x24); k++) {
        *(short *)PA(dec, 0x0c) = pend[k];
        PA(dec, 0x0c) += 2;
    }
    rest = count - S16AT(dec, 0x24);
    n = I32AT(dec, 0x1c) - I32AT(dec, 0x18) - 0x1b;
    if (n > rest)
        n = rest;
    if (n < 0)
        n = 0;
    dec[0] = n;
    PA(dec, 0x08) = PA(dec, 0x10) + (I32AT(dec, 0x18) * 15) / 28;
    adpcm_decode_block_s16_mono(dec);
    I32AT(dec, 0x18) = I32AT(dec, 0x18) + n - dec[0];
    k = 0;
    for (i = dec[0]; i < 0; i++, k++)
        pend[k] = ((short *)PA(dec, 0x0c))[i];
    rest -= n;
    S16AT(dec, 0x24) = (short)k;
    PA(dec, 0x0c) -= k * 2;
    if (I32AT(dec, 0x1c) - I32AT(dec, 0x18) < 0x1c) {
        S16AT(dec, 0x94) = S16AT(dec, 0x06);
        S16AT(dec, 0x96) = S16AT(dec, 0x04);
        *DFN(dec, 0x98) = (void *)(uintptr_t)adpcm_s16m_read_mem;
        if (rest > 0)
            adpcm_s16m_read_mem(dec, rest, PA(dec, 0x0c));
    }
    return 1;
}

/* open of the s16 mono decoder over memory with a loop (+0x1c = a1, +0x20 = a2): installs
   adpcm_s16m_read_loop_start and keeps its slot at +0x98; no get_pos. Returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x584dbc */
int adpcm_s16m_open_loop(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused;
    I32AT(dec, 0x18) = 0;
    S16AT(dec, 0x24) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    PA(dec, 0x10) = base;
    I32AT(dec, 0x14) = arg;
    I32AT(dec, 0x1c) = a1;
    I32AT(dec, 0x20) = a2;
    DFN(dec, 0x98) = read_fn;
    *read_fn = (void *)(uintptr_t)adpcm_s16m_read_loop_start;
    *getpos_fn = 0;
    return 0x9c;
}
