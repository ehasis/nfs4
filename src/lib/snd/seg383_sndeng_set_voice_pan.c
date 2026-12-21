/* seg383: sound engine voice pan set. */
#include "nfs4.h"

#define VOICE(i) ((&g_voice_base) + (i) * 100)
#define SNDOUT(i) (&DAT_009e6dc0 + (i) * 16)      /* per-voice output state (see seg377) */

typedef int (__stdcall *direct_pos3d_fn)(int, int, int);   /* callee pops its arguments */

/* Stores the pan/angle of a voice (+0xa, clears the +6 flag) and updates its channel volumes
   from the voice volume byte (+0x2d): mode 0/2 stereo gains from the angle, mode 1 surround
   (also stores the gains in +8/+9), mode 3 hands (pan, arg) to the direct sound layer. */
/* 0x567e60 */
void sndeng_set_voice_pan(int voice, int pan, int arg)
{
    unsigned char *o = SNDOUT(voice);
    int gains[2];
    unsigned char mode;

    gains[0] = 0;                   /* an unknown mode leaves them uninitialised in the original */
    gains[1] = 0;
    *(short *)(o + 0xa) = (short)pan;
    mode = o[5];
    o[6] = 0;
    if (mode == 3) {
        ((direct_pos3d_fn)(*(void * *)&p_iSNDdirectpos3d))(voice, pan, arg);
        return;
    }
    if (mode == 1) {
        mix_calc_pan_gains_surround(pan, (signed char)VOICE(voice)[0x2d], &gains[0], &gains[1],
                                    (signed char)o[8], (signed char)o[9]);
        o[8] = (unsigned char)gains[0];
        o[9] = (unsigned char)gains[1];
    } else if (mode == 0 || mode == 2) {
        mix_calc_pan_gains_abs(pan, (signed char)VOICE(voice)[0x2d], &gains[0], &gains[1]);
    }
    mixer_set_channel_volumes(voice, gains[0], gains[1]);
}
