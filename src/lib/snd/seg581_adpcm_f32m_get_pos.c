/* seg581: EA ADPCM decoder, f32 mono get_pos. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [3] source, [4] destination, [5] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))

/* float copy through the x87 stack (fld/fstp: quiets signalling NaNs), as the original does */

/* current sample position of the f32 mono decoder state */
/* 0x5831d0 */
int adpcm_f32m_get_pos(int *dec)
{
    return dec[7];
}

/* the f32 mono reader of the "mem" open (no loop): dec[4] = destination, dec[5] = data, dec[6] = end (samples),
   dec[7] = position, dec[8] = number of pending samples at dec[9..]. Delivers the pending samples, then decodes
   up to the end; past it the rest of count is zeros (the pending count is then left as it was). Samples
   decoded past count go to the pending buffer. Returns 1, or -1 when the position is at the end.
   spec R06 T10: it was assembly (orig_entries) */
/* 0x5831d4 */
int adpcm_f32m_read_plain(int *dec, int count, void *dst)
{
    int i, k, n, room, rest, pos;

    if (dec[7] >= dec[6])
        return -1;
    DP(dec, 4) = dst;
    if (count <= dec[8]) {
        for (i = 0; i < count; i++) {
            *(int *)DP(dec, 4) = dec[9 + i];
            DP(dec, 4) += 4;
        }
        for (k = 0; i < dec[8]; i++, k++)
            cc_fcopy((float *)&dec[9 + k], (float *)&dec[9 + i]);
        dec[8] = k;
        return 1;
    }
    for (k = 0; k < dec[8]; k++) {
        cc_fcopy((float *)DP(dec, 4), (float *)&dec[9 + k]);
        DP(dec, 4) += 4;
    }
    room = dec[6] - dec[7];
    rest = count - dec[8];
    if (room < 0)
        room = 0;
    n = rest < room ? rest : room;
    pos = (dec[7] * 15) / 28;
    dec[0] = n;
    DP(dec, 3) = DP(dec, 5) + pos;
    mixer_decode_xa_adpcm_mono(dec);
    dec[7] = dec[7] + n - dec[0];
    if (room == n) {
        for (k = rest - n - (dec[7] - dec[6]); k > 0; k--) {
            *(int *)DP(dec, 4) = 0;
            DP(dec, 4) += 4;
        }
        return 1;
    }
    k = 0;
    if (dec[0] < 0) {
        for (i = dec[0]; i < 0; i++, k++)
            dec[9 + k] = *(int *)(DP(dec, 4) + i * 4);
    }
    dec[8] = k;
    return 1;
}

/* open of the f32 mono decoder over memory, no loop: installs adpcm_f32m_read_plain and adpcm_f32m_get_pos;
   returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x583368 */
int adpcm_f32m_open_mem(int unused, int *dec, void *base, int end, int a1, int a2, void **read_fn,
                        void **getpos_fn)
{
    (void)unused; (void)a1; (void)a2;
    dec[7] = 0;
    dec[8] = 0;
    dec[1] = 0;
    dec[2] = 0;
    DP(dec, 5) = base;
    dec[6] = end;
    *read_fn = (void *)(uintptr_t)adpcm_f32m_read_plain;
    *getpos_fn = (void *)(uintptr_t)adpcm_f32m_get_pos;
    return 0x90;
}
