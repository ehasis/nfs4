/* seg595: EA ADPCM decoder, s16 stereo: callback-refilled and stream-queue readers. */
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

/* refill callback stored in 0x5c8f8c: gets &dec[5] (data pointer) and &dec[6] (data size) */
typedef void (*adpcm_refill_fn)(void **pdata, int *psize);

#define S16(d, off) (*(short *)((char *)(d) + (off)))

/* like adpcm_s16s_read_mem, but the source data comes in chunks from the refill callback; returns -1
   when there is no source (dec[5] == 0). dec[5] == 1 means "no data, only refill". The 4th register
   (ECX) is not a parameter. dec[4] = destination, dec[7] = position; dec[8] = number of pending
   frames, stored as 2 shorts each at dec+0x24 (an int count here, unlike the _mem reader). */
/* 0x585a20 */
int adpcm_s16s_read_cb(int *dec, int count, void *dst)
{
    int pos, k, r;
    short *hdr;
    short *pend = (short *)((char *)dec + 0x24);

    if (DP(dec, 5) == 0)
        return -1;
    DP(dec, 4) = dst;
    if (count > 0) {
        do {
            if (dec[8] != 0) {
                r = adpcm_copy_pending_s16_stereo(dec[8], pend, count, &DP(dec, 4));
                dec[8] -= r;
                count -= r;
            } else if (dec[7] + 0x1b < dec[6]) {
                pos = (dec[7] * 30) / 28;
                dec[0] = 28;
                DP(dec, 3) = DP(dec, 5) + pos;
                adpcm_decode_block_s16_stereo(dec);
                count -= 28;
                dec[7] += 28;
            } else {
                if (DP(dec, 5) != (char *)1) {
                    pos = (dec[7] * 30) / 28;
                    dec[0] = 28;
                    DP(dec, 3) = DP(dec, 5) + pos;
                    adpcm_decode_block_s16_stereo(dec);
                    dec[7] += 28;
                    k = dec[7] - dec[6];
                    count -= 28 - k;
                    DP(dec, 4) -= k * 4;
                }
                (*(adpcm_refill_fn *)&g_adpcm_refill)((void **)PSLOT_DATA((char *)dec + 5 * 4), dec + 6);
                if (DP(dec, 5) == 0) {
                    for (count *= 2; count > 0; count--) {
                        *(short *)DP(dec, 4) = 0;
                        DP(dec, 4) += 2;
                    }
                } else {
                    hdr = (short *)DP(dec, 5);
                    S16(dec, 6) = hdr[0];
                    S16(dec, 4) = hdr[1];
                    S16(dec, 0xa) = hdr[2];
                    S16(dec, 8) = hdr[3];
                    dec[7] = 0;
                    DP(dec, 5) += 8;
                }
            }
        } while (count > 0);
    }
    DP(dec, 4) += count * 4;
    for (; count < 0; count++) {
        pend[dec[8] * 2] = *(short *)DP(dec, 4);
        pend[dec[8] * 2 + 1] = *(short *)(DP(dec, 4) + 2);
        DP(dec, 4) += 4;
        dec[8]++;
    }
    return 1;
}

/* like adpcm_s16s_read_cb, but chunks come from the sound engine stream queue (dec[9] = stream);
   dec[10] counts the bytes consumed (released to the queue on the next call); returns dec[10].
   Pending frames: dec[8] count, 2 shorts each at dec+0x2c. The 4th register (ECX) is not a parameter. */
/* 0x585c20 */
int adpcm_s16s_read_queue(int *dec, int count, void *dst)
{
    int k, r;
    short *hdr;
    short *pend = (short *)((char *)dec + 0x2c);

    DP(dec, 4) = dst;
    if (dec[10] != 0) {
        sndeng_stream_consume(dec[9], dec[10]);
        dec[10] = 0;
    }
    while (count > 0) {
        if (dec[8] != 0) {
            r = adpcm_copy_pending_s16_stereo(dec[8], pend, count, &DP(dec, 4));
            dec[8] -= r;
            count -= r;
            dec[10] += r;
            continue;
        }
        if (dec[7] + 0x1b < dec[6]) {
            dec[0] = 28;
            DP(dec, 3) = DP(dec, 5) + (dec[7] * 30) / 28;
            adpcm_decode_block_s16_stereo(dec);
            dec[7] += 28;
            dec[10] += 28;
            count -= 28;
            continue;
        }
        if (DP(dec, 5) != 0) {
            dec[0] = 28;
            DP(dec, 3) = DP(dec, 5) + (dec[7] * 30) / 28;
            adpcm_decode_block_s16_stereo(dec);
            dec[7] += 28;
            k = dec[7] - dec[6];
            DP(dec, 4) -= k * 4;
            count -= 28 - k;
            dec[10] += 28 - k;
        }
        DP(dec, 5) = (char *)sndeng_stream_pop(dec[9], dec + 6);
        if (DP(dec, 5) != 0) {
            hdr = (short *)DP(dec, 5);
            S16(dec, 6) = hdr[0];
            S16(dec, 4) = hdr[1];
            S16(dec, 0xa) = hdr[2];
            S16(dec, 8) = hdr[3];
            dec[7] = 0;
            DP(dec, 5) += 8;
            continue;
        }
        if (count > 0) {
            if (dec[10] != 0)
                memset(DP(dec, 4), 0, count * 4);
            DP(dec, 4) += count * 4;
            count = 0;
        }
    }
    DP(dec, 4) += count * 4;
    if (count >= 0)
        return dec[10];
    count = -count;
    memcpy(pend + dec[8] * 2, DP(dec, 4), count * 4);
    dec[8] += count;
    dec[10] -= count;
    return dec[10];
}

/* open of the s16 stereo decoder fed by the refill callback: installs adpcm_s16s_read_cb; no get_pos.
   spec R06 T10: it was assembly (orig_entries) */
/* 0x585bd4 */
int adpcm_s16s_open_cb(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)base; (void)a1; (void)a2;
    PA(dec, 0x14) = (char *)1;
    I32AT(dec, 0x1c) = 0;
    I32AT(dec, 0x20) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    S16AT(dec, 0x0a) = 0;
    S16AT(dec, 0x08) = 0;
    I32AT(dec, 0x18) = arg;
    *read_fn = (void *)(uintptr_t)adpcm_s16s_read_cb;
    *getpos_fn = 0;
    return 0x90;
}

/* open of the s16 stereo decoder fed by a stream queue (id: the stream of the queue slot): installs
   adpcm_s16s_read_queue; no get_pos. spec R06 T10: it was assembly (orig_entries) */
/* 0x585e34 */
int adpcm_s16s_open_queue(int id, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    int slot = pcmsrc_find_queue_slot(id);

    (void)base; (void)a1; (void)a2;
    PA(dec, 0x14) = 0;
    I32AT(dec, 0x1c) = 0;
    I32AT(dec, 0x20) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    S16AT(dec, 0x0a) = 0;
    S16AT(dec, 0x08) = 0;
    I32AT(dec, 0x28) = 0;
    I32AT(dec, 0x24) = slot;
    I32AT(dec, 0x18) = arg;
    *read_fn = (void *)(uintptr_t)adpcm_s16s_read_queue;
    *getpos_fn = 0;
    return 0x98;
}
