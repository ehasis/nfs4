/* seg584: EA ADPCM decoder, f32 mono: stream-queue reader. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [3] source, [4] destination, [5] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))

/* like adpcm_f32m_read_cb, but chunks come from the sound engine stream queue (dec[9] = stream);
   dec[10] counts the bytes consumed (released to the queue on the next call); returns dec[10].
   The 4th register (ECX) is not a parameter. */
/* 0x583a00 */
int adpcm_f32m_read_queue(int *dec, int count, void *dst)
{
    int n, k, r;
    short *hdr;

    DP(dec, 4) = dst;
    if (dec[10] != 0) {
        sndeng_stream_consume(dec[9], dec[10]);
        dec[10] = 0;
    }
    while (count > 0) {
        if (dec[8] != 0) {
            r = adpcm_copy_pending(dec[8], dec + 11, count, &DP(dec, 4));
            dec[8] -= r;
            count -= r;
            dec[10] += r;
            continue;
        }
        if (dec[7] + 0x1b < dec[6]) {
            n = ((dec[6] - dec[7]) / 28) * 28;
            if (n > count)
                n = ((count + 0x1b) / 28) * 28;
            dec[0] = n;
            DP(dec, 3) = DP(dec, 5) + (dec[7] * 15) / 28;
            mixer_decode_xa_adpcm_mono(dec);
            dec[7] += n;
            dec[10] += n;
            count -= n;
            continue;
        }
        if (dec[6] > dec[7]) {
            dec[0] = 28;
            DP(dec, 3) = DP(dec, 5) + (dec[7] * 15) / 28;
            mixer_decode_xa_adpcm_mono(dec);
            dec[7] += 28;
            k = dec[7] - dec[6];
            DP(dec, 4) -= k * 4;
            count -= 28 - k;
            dec[10] += 28 - k;
        }
        DP(dec, 5) = (char *)sndeng_stream_pop(dec[9], dec + 6);
        if (DP(dec, 5) != 0) {
            hdr = (short *)DP(dec, 5);
            *(float *)&dec[1] = (float)hdr[0];
            dec[7] = 0;
            *(float *)&dec[2] = (float)hdr[1];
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
    memcpy(dec + 11 + dec[8], DP(dec, 4), count * 4);
    dec[8] += count;
    dec[10] -= count;
    return dec[10];
}

/* open of the f32 mono decoder fed by a stream queue (id: the stream of the queue slot): installs
   adpcm_f32m_read_queue; no get_pos. spec R06 T10: it was assembly (orig_entries) */
/* 0x583c24 */
int adpcm_f32m_open_queue(int id, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    int slot = pcmsrc_find_queue_slot(id);

    (void)base; (void)a1; (void)a2;
    DP(dec, 5) = 0;
    dec[7] = 0;
    dec[8] = 0;
    dec[1] = 0;
    dec[2] = 0;
    dec[10] = 0;
    dec[9] = slot;
    dec[6] = arg;
    *read_fn = (void *)(uintptr_t)adpcm_f32m_read_queue;
    *getpos_fn = 0;
    return 0x98;
}
