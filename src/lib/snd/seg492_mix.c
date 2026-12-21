/* seg492: sound mixer, absolute pan gains and per-channel callback. */
#include "nfs4.h"

typedef void (__cdecl *mix_channel_fn)(void *state, unsigned int arg);

/* pan gains with both sides made non-negative */
/* 0x57c980 */
void mix_calc_pan_gains_abs(int angle, int vol, int *left, int *right)
{
    snd_pan_to_volumes(angle, vol, (unsigned int *)left, (unsigned int *)right);
    if (*left < 0)
        *left = -*left;
    if (*right < 0)
        *right = -*right;
}

/* channel records are 0xde4 bytes from 0x9f55ac; calls the record's callback (+0xdb0) with the
   record's state (+0xd64) and arg clamped to 0x80000 */
/* 0x57c9b0 */
void mix_channel_call_fn(int chan, unsigned int arg)
{
    char *ch = ((char *)&g_mx_chans) + chan * 0xde4;

    if (arg > 0x80000)
        arg = 0x80000;
    (*(mix_channel_fn *)PSLOT_DATA(ch + 0xdb0))(ch + 0xd64, arg);   /* a function slot of the channel: in the mirror (R09b T11) */
}
