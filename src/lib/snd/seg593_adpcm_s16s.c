/* seg593: EA ADPCM decoder, s16 stereo get_pos. (The 242-byte fragment at 0x585440 is not a
   function: it is the tail of another routine, left out.) */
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

/* current sample position of the s16 stereo decoder state */
/* 0x5852d0 */
int adpcm_s16s_get_pos(int *dec)
{
    return dec[7];
}

/* the s16 stereo reader of the "mem" open (no loop): +0x0c data pointer, +0x10 destination, +0x14 data,
   +0x18 end (frames), +0x1c position, short +0x20 = number of pending shorts (2 per frame, at +0x24). As
   adpcm_s16m_read_plain, but the shorts kept for the next call are the last 28 - rest % 28 frames decoded.
   Returns 1, or -1 when the position is at the end. (The original's pieces 0x5853b9, adpcm_s16s_read_mem_tail
   and 0x585448 are part of it.) spec R06 T10: it was assembly (orig_entries) */
/* 0x5852d4 */
int adpcm_s16s_read_plain(int *dec, int count, void *dst)
{
    short *pend = &S16AT(dec, 0x24);
    int i, k, n, room, rest;

    if (I32AT(dec, 0x1c) >= I32AT(dec, 0x18))
        return -1;
    PA(dec, 0x10) = dst;
    if (count <= S16AT(dec, 0x20) >> 1) {
        for (i = 0; i < count * 2; i++) {
            *(short *)PA(dec, 0x10) = pend[i];
            PA(dec, 0x10) += 2;
        }
        for (k = 0; i < S16AT(dec, 0x20); i++, k++)
            pend[k] = pend[i];
        S16AT(dec, 0x20) = (short)k;
        return 1;
    }
    for (k = 0; k < S16AT(dec, 0x20); k++) {
        *(short *)PA(dec, 0x10) = pend[k];
        PA(dec, 0x10) += 2;
    }
    rest = count - (S16AT(dec, 0x20) >> 1);
    room = I32AT(dec, 0x18) - I32AT(dec, 0x1c);
    if (room < 0)
        room = 0;
    n = rest < room ? rest : room;
    dec[0] = n;
    PA(dec, 0x0c) = PA(dec, 0x14) + (I32AT(dec, 0x1c) * 30) / 28;
    adpcm_decode_block_s16_stereo(dec);
    I32AT(dec, 0x1c) = I32AT(dec, 0x1c) + n - dec[0];
    if (room == n) {
        for (k = (rest - n - (I32AT(dec, 0x1c) - I32AT(dec, 0x18))) * 2; k > 0; k--) {
            *(short *)PA(dec, 0x10) = 0;
            PA(dec, 0x10) += 2;
        }
        return 1;
    }
    n = -(28 - rest % 28);
    if (n == -28)
        n = 0;
    k = 0;
    for (i = n * 2; i < 0; i++, k++)
        pend[k] = ((short *)PA(dec, 0x10))[i];
    S16AT(dec, 0x20) = (short)k;
    return 1;
}

/* open of the s16 stereo decoder over memory, no loop: installs adpcm_s16s_read_plain and
   adpcm_s16s_get_pos; returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x5854ac */
int adpcm_s16s_open_mem(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)a1; (void)a2;
    I32AT(dec, 0x1c) = 0;
    S16AT(dec, 0x20) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    S16AT(dec, 0x0a) = 0;
    S16AT(dec, 0x08) = 0;
    PA(dec, 0x14) = base;
    I32AT(dec, 0x18) = arg;
    *read_fn = (void *)(uintptr_t)adpcm_s16s_read_plain;
    *getpos_fn = (void *)(uintptr_t)adpcm_s16s_get_pos;
    return 0x90;
}
