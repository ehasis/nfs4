/* seg589: EA ADPCM decoder, s16 mono get_pos. (The 87-byte fragment at 0x584850 is not a function:
   it is the tail of another routine, left out.) */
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

/* current sample position of the s16 mono decoder state */
/* 0x5847f0 */
int adpcm_s16m_get_pos(int *dec)
{
    return dec[6];
}

/* the s16 mono reader of the "mem" open (no loop): +0x0c destination, +0x10 data, +0x14 end (samples), +0x18
   position, short +0x1c = number of pending samples (shorts at +0x1e). Delivers the pending samples, then
   decodes up to the end; past it the rest of count is zeros (the pending count is then left as it was).
   Samples decoded past count go to the pending buffer. Returns 1, or -1 when the position is at the end.
   (The original's tail pieces adpcm_s16m_read_mem_tail and 0x5848a7 are part of it.) spec R06 T10: it was assembly (orig_entries) */
/* 0x5847f4 */
int adpcm_s16m_read_plain(int *dec, int count, void *dst)
{
    short *pend = &S16AT(dec, 0x1e);
    int i, k, n, room, rest;

    if (I32AT(dec, 0x18) >= I32AT(dec, 0x14))
        return -1;
    PA(dec, 0x0c) = dst;
    if (count <= S16AT(dec, 0x1c)) {
        for (i = 0; i < count; i++) {
            *(short *)PA(dec, 0x0c) = pend[i];
            PA(dec, 0x0c) += 2;
        }
        for (k = 0; i < S16AT(dec, 0x1c); i++, k++)
            pend[k] = pend[i];
        S16AT(dec, 0x1c) = (short)k;
        return 1;
    }
    for (k = 0; k < S16AT(dec, 0x1c); k++) {
        *(short *)PA(dec, 0x0c) = pend[k];
        PA(dec, 0x0c) += 2;
    }
    rest = count - S16AT(dec, 0x1c);
    room = I32AT(dec, 0x14) - I32AT(dec, 0x18);
    if (room < 0)
        room = 0;
    n = rest < room ? rest : room;
    dec[0] = n;
    PA(dec, 0x08) = PA(dec, 0x10) + (I32AT(dec, 0x18) * 15) / 28;
    adpcm_decode_block_s16_mono(dec);
    I32AT(dec, 0x18) = I32AT(dec, 0x18) + n - dec[0];
    if (room == n) {
        for (k = rest - n - (I32AT(dec, 0x18) - I32AT(dec, 0x14)); k > 0; k--) {
            *(short *)PA(dec, 0x0c) = 0;
            PA(dec, 0x0c) += 2;
        }
        return 1;
    }
    k = 0;
    for (i = dec[0]; i < 0; i++, k++)
        pend[k] = ((short *)PA(dec, 0x0c))[i];
    S16AT(dec, 0x1c) = (short)k;
    return 1;
}

/* open of the s16 mono decoder over memory, no loop: installs adpcm_s16m_read_plain and adpcm_s16m_get_pos;
   returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x584984 */
int adpcm_s16m_open_mem(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused; (void)a1; (void)a2;
    I32AT(dec, 0x18) = 0;
    S16AT(dec, 0x1c) = 0;
    S16AT(dec, 0x06) = 0;
    S16AT(dec, 0x04) = 0;
    PA(dec, 0x10) = base;
    I32AT(dec, 0x14) = arg;
    *read_fn = (void *)(uintptr_t)adpcm_s16m_read_plain;
    *getpos_fn = (void *)(uintptr_t)adpcm_s16m_get_pos;
    return 0x54;
}
