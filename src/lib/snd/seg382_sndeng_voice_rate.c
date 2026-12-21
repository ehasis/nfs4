/* seg382: sound engine voice playback rate. */
#include "nfs4.h"

#define SNDOUT(i) (&DAT_009e6dc0 + (i) * 16)      /* per-voice output state (see seg377) */

typedef int (__stdcall *direct_rate_fn)(int, int);   /* callee pops its arguments */

/* Sets the playback rate of a voice: rate (16.16 fixed point ratio) scaled by the sample rate
   of the voice (+0, u16); modes 0-2 pass it, divided by the mixer rate, to the mixer, mode 3
   to the direct sound layer. Returns 0 (modes 0-2), the direct layer's result (mode 3) or -7
   for an unknown mode. */
/* 0x567da0 */
int sndeng_set_voice_rate(int voice, int rate)
{
    unsigned char *o = SNDOUT(voice);

    switch (o[5]) {
    case 0:
    case 1:
    case 2:
        mix_channel_call_fn(voice,
                            (unsigned int)cc_ftoi64((double)rate * 0.000244140625 * *(unsigned short *)o / g_mix_rate * 65536.0));
        return 0;
    case 3:
        return ((direct_rate_fn)(*(void * *)&p_iSNDdirectrate))(voice, (int)((double)rate * 0.000244140625 * *(unsigned short *)o));
    default:
        return -7;
    }
}
