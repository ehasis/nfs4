/* seg585: EA ADPCM decoder, f32 stereo get_pos. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [5] source, [6] destination, [7] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))

/* float copy through the x87 stack (fld/fstp: quiets signalling NaNs), as the original does */

/* current sample position of the f32 stereo decoder state */
/* 0x583c80 */
int adpcm_f32s_get_pos(int *dec)
{
    return dec[9];
}

/* the f32 stereo reader of the "mem" open (no loop): dec[6] = destination, dec[7] = data, dec[8] = end
   (frames), dec[9] = position, dec[10] = number of pending floats (2 per frame) at dec[11..]. As
   adpcm_f32m_read_plain, but the floats kept for the next call are the last 28 - rest % 28 frames decoded.
   Returns 1, or -1 when the position is at the end. spec R06 T10: it was assembly (orig_entries) */
/* 0x583c84 */
int adpcm_f32s_read_plain(int *dec, int count, void *dst)
{
    int i, k, n, room, rest;

    if (dec[9] >= dec[8])
        return -1;
    DP(dec, 6) = dst;
    if (count <= dec[10] >> 1) {
        for (i = 0; i < count * 2; i++) {
            *(int *)DP(dec, 6) = dec[11 + i];
            DP(dec, 6) += 4;
        }
        for (k = 0; i < dec[10]; i++, k++)
            cc_fcopy((float *)&dec[11 + k], (float *)&dec[11 + i]);
        dec[10] = k;
        return 1;
    }
    for (k = 0; k < dec[10]; k++) {
        cc_fcopy((float *)DP(dec, 6), (float *)&dec[11 + k]);
        DP(dec, 6) += 4;
    }
    rest = count - (dec[10] >> 1);
    room = dec[8] - dec[9];
    if (room < 0)
        room = 0;
    n = rest < room ? rest : room;
    dec[0] = n;
    DP(dec, 5) = DP(dec, 7) + (dec[9] * 30) / 28;
    mixer_decode_xa_adpcm_stereo(dec);
    dec[9] = dec[9] + n - dec[0];
    if (room == n) {
        for (k = (rest - n - (dec[9] - dec[8])) * 2; k > 0; k--) {
            *(int *)DP(dec, 6) = 0;
            DP(dec, 6) += 4;
        }
        return 1;
    }
    n = -(28 - rest % 28);
    if (n == -28)
        n = 0;
    k = 0;
    for (i = n * 2; i < 0; i++, k++)
        dec[11 + k] = *(int *)(DP(dec, 6) + i * 4);
    dec[10] = k;
    return 1;
}

/* open of the f32 stereo decoder over memory, no loop: installs adpcm_f32s_read_plain and adpcm_f32s_get_pos;
   returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x583e38 */
int adpcm_f32s_open_mem(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)a1; (void)a2;
    dec[9] = 0;
    dec[10] = 0;
    dec[1] = 0;
    dec[2] = 0;
    dec[3] = 0;
    dec[4] = 0;
    DP(dec, 7) = base;
    dec[8] = arg;
    *read_fn = (void *)(uintptr_t)adpcm_f32s_read_plain;
    *getpos_fn = (void *)(uintptr_t)adpcm_f32s_get_pos;
    return 0x104;
}
