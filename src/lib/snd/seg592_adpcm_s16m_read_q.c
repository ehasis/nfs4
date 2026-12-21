/* seg592: EA ADPCM decoder, s16 mono: stream-queue reader. */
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

#define PENDN(d) (*(short *)((char *)(d) + 0x24))
#define PENDBUF(d) ((short *)((char *)(d) + 0x26))
#define S16(d, off) (*(short *)((char *)(d) + (off)))

/* like adpcm_s16m_read_cb, but chunks come from the sound engine stream queue (dec[7] = stream);
   dec[8] counts the bytes consumed (released to the queue on the next call); returns dec[8].
   The 4th register (ECX) is not a parameter. */
/* 0x585040 */
int adpcm_s16m_read_queue(int *dec, int count, void *dst)
{
    int n, k, r;
    short *hdr;

    DP(dec, 3) = dst;
    if (dec[8] != 0) {
        sndeng_stream_consume(dec[7], dec[8]);
        dec[8] = 0;
    }
    while (count > 0) {
        if (PENDN(dec) != 0) {
            r = adpcm_copy_pending_s16(PENDN(dec), PENDBUF(dec), count, &DP(dec, 3));
            PENDN(dec) = (short)(PENDN(dec) - r);
            count -= r;
            dec[8] += r;
            continue;
        }
        if (dec[6] + 0x1b < dec[5]) {
            n = ((dec[5] - dec[6]) / 28) * 28;
            if (n > count)
                n = ((count + 0x1b) / 28) * 28;
            dec[0] = n;
            DP(dec, 2) = DP(dec, 4) + (dec[6] * 15) / 28;
            adpcm_decode_block_s16_mono(dec);
            dec[6] += n;
            dec[8] += n;
            count -= n;
            continue;
        }
        if (dec[5] > dec[6]) {
            dec[0] = 28;
            DP(dec, 2) = DP(dec, 4) + (dec[6] * 15) / 28;
            adpcm_decode_block_s16_mono(dec);
            dec[6] += 28;
            k = dec[6] - dec[5];
            DP(dec, 3) -= k * 2;
            count -= 28 - k;
            dec[8] += 28 - k;
        }
        DP(dec, 4) = (char *)sndeng_stream_pop(dec[7], dec + 5);
        if (DP(dec, 4) != 0) {
            hdr = (short *)DP(dec, 4);
            S16(dec, 6) = hdr[0];
            S16(dec, 4) = hdr[1];
            dec[6] = 0;
            DP(dec, 4) += 8;
            continue;
        }
        if (count > 0) {
            if (dec[8] != 0)
                memset(DP(dec, 3), 0, count * 2);
            DP(dec, 3) += count * 2;
            count = 0;
        }
    }
    DP(dec, 3) += count * 2;
    if (count >= 0)
        return dec[8];
    count = -count;
    memcpy(&PENDBUF(dec)[PENDN(dec)], DP(dec, 3), count * 2);
    PENDN(dec) = (short)(PENDN(dec) + count);
    dec[8] -= count;
    return dec[8];
}

/* open of the s16 mono decoder fed by a stream queue (id: the stream of the queue slot): installs
   adpcm_s16m_read_queue; no get_pos. spec R06 T10: it was assembly (orig_entries) */
/* 0x585274 */
int adpcm_s16m_open_queue(int id, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    int slot = pcmsrc_find_queue_slot(id);

    (void)base; (void)a1; (void)a2;
    PA(dec, 0x10) = 0;
    I32AT(dec, 0x18) = 0;
    S16AT(dec, 0x24) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    I32AT(dec, 0x20) = 0;
    I32AT(dec, 0x1c) = slot;
    I32AT(dec, 0x14) = arg;
    *read_fn = (void *)(uintptr_t)adpcm_s16m_read_queue;
    *getpos_fn = 0;
    return 0x5c;
}
