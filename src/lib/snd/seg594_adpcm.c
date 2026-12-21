/* seg594: EA ADPCM decoder, s16 stereo: pending-sample copy helper and the memory reader. (The
   200-byte fragment at 0x585990 is not a function: it is the tail of another routine, left out.) */
#include "nfs4.h"

/* pointer slots of the decoder state (R09a; R09b: the state is in the mixer channel, g_mx_chans + 0xc of the
   data block, so they are read in the mirror by PSLOT_DATA): DP by dword index, PA by byte offset; [3] = +0x0c source,
   [4] = +0x10 destination, [5] = +0x14 data */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))
#define PA(d, o) (*(char **)PSLOT_DATA((char *)(d) + (o)))
/* the slot that holds the address of the read_fn slot of the caller (R09a) */
#define DFN(d, o) (*(void ***)PSLOT_DATA((char *)(d) + (o)))

/* fields of the decoder state by byte offset */
#define I32AT(d, o) (*(int *)((char *)(d) + (o)))
#define S16AT(d, o) (*(short *)((char *)(d) + (o)))

/* number of pending frames: a SHORT at dec+0x28; pending frames are 2 shorts at dec+0x2c */
#define PENDN(d) (*(short *)((char *)(d) + 0x28))
#define PENDBUF(d) ((short *)((char *)(d) + 0x2c))
#define S16(d, off) (*(short *)((char *)(d) + (off)))

/* copies min(have,want) stereo frames (2 shorts) from the pending buffer to *dst (advancing it),
   compacts the remainder to the start of the pending buffer; returns the number copied */
/* 0x585500 */
int adpcm_copy_pending_s16_stereo(int have, short *pending, int want, char **dst)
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
            *out++ = *src++;
            i++;
        } while (i < n);
    }
    if (i < have) {
        short *from = pending + i * 2;
        short *to = pending;
        do {
            *to++ = *from++;
            *to++ = *from++;
            i++;
        } while (i < have);
    }
    *dst = (char *)out;
    return n;
}

/* decodes 28-frame / 30-byte stereo blocks from a memory buffer into the s16 destination dec[4];
   dec[5] = data, dec[7] = position, dec[8] = loop point, dec[9] = end */
/* 0x58557c */
int adpcm_s16s_read_mem(int *dec, int count, void *dst)
{
    int pos, tail, i, n;
    char *keep;
    short buf[56];

    DP(dec, 4) = dst;
    if (count > 0) {
        do {
            if (PENDN(dec) == 0) {
                if (dec[7] + 0x1b < dec[9]) {
                    pos = (dec[7] * 30) / 28;
                    dec[0] = 28;
                    DP(dec, 3) = DP(dec, 5) + pos;
                    adpcm_decode_block_s16_stereo(dec);
                    count -= 28;
                    dec[7] += 28;
                } else {
                    keep = DP(dec, 4);
                    pos = (dec[7] * 30) / 28;
                    dec[0] = 28;
                    DP(dec, 4) = (char *)PENDBUF(dec);
                    DP(dec, 3) = DP(dec, 5) + pos;
                    adpcm_decode_block_s16_stereo(dec);
                    dec[7] += 28;
                    PENDN(dec) = (short)(28 - ((short)dec[7] - (short)dec[9]));
                    S16(dec, 6) = S16(dec, 0x108);
                    S16(dec, 4) = S16(dec, 0x10a);
                    S16(dec, 0xa) = S16(dec, 0x10c);
                    S16(dec, 8) = S16(dec, 0x10e);
                    PENDN(dec) = (short)(PENDN(dec) + 1);
                    dec[7] = (dec[8] / 28) * 28;
                    if (dec[8] % 28 != 0) {
                        dec[0] = 28;
                        DP(dec, 3) = DP(dec, 5) + (dec[7] * 30) / 28;
                        DP(dec, 4) = (char *)buf;
                        adpcm_decode_block_s16_stereo(dec);
                        tail = (dec[7] + 28) - dec[8];
                        dec[7] += 28;
                        for (i = 0; i < tail; i++) {
                            PENDBUF(dec)[PENDN(dec) * 2] = buf[56 - 2 * tail + 2 * i];
                            PENDBUF(dec)[PENDN(dec) * 2 + 1] = buf[56 - 2 * tail + 2 * i + 1];
                            PENDN(dec) = (short)(PENDN(dec) + 1);
                        }
                    }
                    DP(dec, 4) = keep;
                }
            } else {
                n = adpcm_copy_pending_s16_stereo(PENDN(dec), PENDBUF(dec), count, &DP(dec, 4));
                PENDN(dec) = (short)(PENDN(dec) - n);
                count -= n;
            }
        } while (count > 0);
    }
    DP(dec, 4) += count * 4;
    for (; count < 0; count++) {
        PENDBUF(dec)[PENDN(dec) * 2] = *(short *)DP(dec, 4);
        PENDBUF(dec)[PENDN(dec) * 2 + 1] = *(short *)(DP(dec, 4) + 2);
        DP(dec, 4) += 4;
        PENDN(dec) = (short)(PENDN(dec) + 1);
    }
    return 1;
}

/* the s16 stereo reader of the "loop" open before the switch: +0x20 = end of the first pass, short +0x28 =
   pending frames (2 shorts each at +0x2c). Once less than a block is left before that end it keeps the
   predictor (+0x108..+0x10e = +6, +4, +0xa, +8), installs adpcm_s16s_read_mem in the slot +0x110 and lets it
   deliver the rest. Returns 1. (The original's pieces 0x5858fc and 0x585990 are part of it.) spec R06 T10: it was assembly (orig_entries) */
/* 0x5857a4 */
int adpcm_s16s_read_loop_start(int *dec, int count, void *dst)
{
    short *pend = &S16AT(dec, 0x2c), *d;
    int i, k, n, rest;

    PA(dec, 0x10) = dst;
    if (count <= S16AT(dec, 0x28)) {
        for (i = 0; i < count; i++) {
            d = (short *)PA(dec, 0x10);
            d[0] = pend[2 * i];
            d[1] = pend[2 * i + 1];
            PA(dec, 0x10) += 4;
        }
        for (k = 0; i < S16AT(dec, 0x28); i++, k++) {
            pend[2 * k] = pend[2 * i];
            pend[2 * k + 1] = pend[2 * i + 1];
        }
        S16AT(dec, 0x28) = (short)k;
        return 1;
    }
    for (k = 0; k < S16AT(dec, 0x28); k++) {
        d = (short *)PA(dec, 0x10);
        d[0] = pend[2 * k];
        d[1] = pend[2 * k + 1];
        PA(dec, 0x10) += 4;
    }
    rest = count - S16AT(dec, 0x28);
    n = I32AT(dec, 0x20) - I32AT(dec, 0x1c) - 0x1b;
    if (n > rest)
        n = rest;
    if (n < 0)
        n = 0;
    dec[0] = n;
    PA(dec, 0x0c) = PA(dec, 0x14) + (I32AT(dec, 0x1c) * 30) / 28;
    adpcm_decode_block_s16_stereo(dec);
    I32AT(dec, 0x1c) = I32AT(dec, 0x1c) + n - dec[0];
    k = 0;
    for (i = dec[0]; i < 0; i++, k++) {
        d = (short *)PA(dec, 0x10);
        pend[2 * k] = d[2 * i];
        pend[2 * k + 1] = d[2 * i + 1];
    }
    rest -= n;
    S16AT(dec, 0x28) = (short)k;
    PA(dec, 0x10) -= k * 4;
    if (I32AT(dec, 0x20) - I32AT(dec, 0x1c) < 0x1c) {
        S16AT(dec, 0x108) = S16AT(dec, 0x06);
        S16AT(dec, 0x10a) = S16AT(dec, 0x04);
        S16AT(dec, 0x10c) = S16AT(dec, 0x0a);
        S16AT(dec, 0x10e) = S16AT(dec, 0x08);
        *DFN(dec, 0x110) = (void *)(uintptr_t)adpcm_s16s_read_mem;
        if (rest > 0)
            adpcm_s16s_read_mem(dec, rest, PA(dec, 0x10));
    }
    return 1;
}

/* open of the s16 stereo decoder over memory with a loop (+0x20 = a1, +0x24 = a2): installs
   adpcm_s16s_read_loop_start and keeps its slot at +0x110; no get_pos. Returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x5859c4 */
int adpcm_s16s_open_loop(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused;
    I32AT(dec, 0x1c) = 0;
    S16AT(dec, 0x28) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    S16AT(dec, 0x0a) = 0;
    S16AT(dec, 0x08) = 0;
    PA(dec, 0x14) = base;
    I32AT(dec, 0x18) = arg;
    I32AT(dec, 0x20) = a1;
    I32AT(dec, 0x24) = a2;
    DFN(dec, 0x110) = read_fn;
    *read_fn = (void *)(uintptr_t)adpcm_s16s_read_loop_start;
    *getpos_fn = 0;
    return 0x114;
}
