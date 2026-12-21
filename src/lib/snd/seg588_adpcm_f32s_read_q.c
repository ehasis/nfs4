/* seg588: EA ADPCM decoder, f32 stereo: stream-queue reader. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [5] source, [6] destination, [7] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))

/* like adpcm_f32s_read_cb, but chunks come from the sound engine stream queue (dec[11] = stream);
   dec[12] counts the bytes consumed (released to the queue on the next call); returns dec[12].
   Pending frames: dec[10] count, dec[13..] 2 floats each. The 4th register (ECX) is not a parameter. */
/* 0x584580 */
int adpcm_f32s_read_queue(int *dec, int count, void *dst)
{
    int k, r;
    short *hdr;

    DP(dec, 6) = dst;
    if (dec[12] != 0) {
        sndeng_stream_consume(dec[11], dec[12]);
        dec[12] = 0;
    }
    while (count > 0) {
        if (dec[10] != 0) {
            r = adpcm_copy_pending_stereo(dec[10], dec + 13, count, &DP(dec, 6));
            dec[10] -= r;
            count -= r;
            dec[12] += r;
            continue;
        }
        if (dec[9] + 0x1b < dec[8]) {
            dec[0] = 28;
            DP(dec, 5) = DP(dec, 7) + (dec[9] * 30) / 28;
            mixer_decode_xa_adpcm_stereo(dec);
            dec[9] += 28;
            dec[12] += 28;
            count -= 28;
            continue;
        }
        if (DP(dec, 7) != 0) {
            dec[0] = 28;
            DP(dec, 5) = DP(dec, 7) + (dec[9] * 30) / 28;
            mixer_decode_xa_adpcm_stereo(dec);
            dec[9] += 28;
            k = dec[9] - dec[8];
            DP(dec, 6) -= k * 8;
            count -= 28 - k;
            dec[12] += 28 - k;
        }
        DP(dec, 7) = (char *)sndeng_stream_pop(dec[11], dec + 8);
        if (DP(dec, 7) != 0) {
            hdr = (short *)DP(dec, 7);
            *(float *)&dec[1] = (float)hdr[0];
            *(float *)&dec[2] = (float)hdr[1];
            *(float *)&dec[3] = (float)hdr[2];
            *(float *)&dec[4] = (float)hdr[3];
            dec[9] = 0;
            DP(dec, 7) += 8;
            continue;
        }
        if (count > 0) {
            if (dec[12] != 0)
                memset(DP(dec, 6), 0, count * 8);
            DP(dec, 6) += count * 8;
            count = 0;
        }
    }
    DP(dec, 6) += count * 8;
    if (count >= 0)
        return dec[12];
    count = -count;
    memcpy(dec + 13 + dec[10] * 2, DP(dec, 6), count * 8);
    dec[10] += count;
    dec[12] -= count;
    return dec[12];
}

/* open of the f32 stereo decoder fed by a stream queue (id: the stream of the queue slot): installs
   adpcm_f32s_read_queue; no get_pos. spec R06 T10: it was assembly (orig_entries) */
/* 0x58478c */
int adpcm_f32s_open_queue(int id, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    int slot = pcmsrc_find_queue_slot(id);

    (void)base; (void)a1; (void)a2;
    DP(dec, 7) = 0;
    dec[9] = 0;
    dec[10] = 0;
    dec[1] = 0;
    dec[2] = 0;
    dec[3] = 0;
    dec[4] = 0;
    dec[12] = 0;
    dec[11] = slot;
    dec[8] = arg;
    *read_fn = (void *)(uintptr_t)adpcm_f32s_read_queue;
    *getpos_fn = 0;
    return 0x10c;
}
