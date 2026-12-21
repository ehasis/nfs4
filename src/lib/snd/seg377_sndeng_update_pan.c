/* seg377: sound engine voice pan update. */
#include "nfs4.h"

#define VOICE(i) ((&g_voice_base) + (i) * 100)
/* per-voice output state: 16 bytes at 0x9e6dc0: +5 mode (0,2 = stereo pan, 1 = surround,
   3 = direct 3D buffer), +6 flag, +8/+9 surround gains, +0xa angle/pan */
#define SNDOUT(i) (&DAT_009e6dc0 + (i) * 16)

typedef int (__stdcall *direct_vol_fn)(int, int);   /* callee pops its arguments */

/* Recomputes the left/right gains of a voice from its pan and the volume `vol`, depending on
   the output mode, and sets the mixer channel volumes. Mode 3 hands the volume to the direct
   sound layer instead. */
/* 0x566710 */
void sndeng_update_voice_pan(int voice, int vol)
{
    unsigned char *o = SNDOUT(voice);
    int gains[2];                   /* left, right */
    int angle;

    gains[0] = 0;                   /* an unknown mode leaves them uninitialised in the original */
    gains[1] = 0;
    switch (o[5]) {
    case 0:
    case 2:
        if (o[6] == 0)
            mix_calc_pan_gains_abs(*(unsigned short *)(o + 0xa), vol, &gains[0], &gains[1]);
        else
            mix_calc_pan_gains((signed char)VOICE(voice)[0xf], vol, &gains[0], &gains[1]);
        break;
    case 1:
        if (o[6] == 0)
            angle = *(unsigned short *)(o + 0xa);
        else
            angle = (((signed char)VOICE(voice)[0xf]) - 0x40) << 8;
        mix_calc_pan_gains_surround(angle, vol, &gains[0], &gains[1], (signed char)o[8], (signed char)o[9]);
        o[8] = (unsigned char)gains[0];
        o[9] = (unsigned char)gains[1];
        break;
    case 3:
        ((direct_vol_fn)(*(void * *)&p_iSNDdirectvol))(voice, vol);
        return;
    default:
        break;
    }
    mixer_set_channel_volumes(voice, gains[0], gains[1]);
}
