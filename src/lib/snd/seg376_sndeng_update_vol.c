/* seg376: sound engine voice volume. */
#include "nfs4.h"

#define VOICE(i) ((&g_voice_base) + (i) * 100)
/* a pointer slot of the voice record (the voices live in the data block: the mirror, R09b) */
#define VPTR(v, o)  (*(char **)PSLOT_DATA((unsigned char *)(v) + (o)))

/* Recomputes the final volume byte (+0x2d) of a voice from its volume factors (+0x1e, +0x2c,
   +0x26), the master volume, an optional LFO table (+0x50, indexed by +0x3a) and an optional
   output curve table (+0x44, indexed by the volume). */
/* 0x566670 */
void sndeng_update_voice_volume(int voice)
{
    unsigned char *v = VOICE(voice);
    int vol;
    signed char *lfo;
    signed char *curve;

    vol = *(short *)(v + 0x1e);
    vol *= (signed char)v[0x2c];
    vol *= *(short *)(v + 0x26);
    vol = (*(signed char *)&g_snd_master_vol) * vol;
    v[0x2d] = (unsigned char)(vol / 0x1f417f);
    lfo = (signed char *)VPTR(v, 0x50);
    if (lfo != NULL) {
        vol = lfo[v[0x3a]];
        vol *= (signed char)v[0x2d];
        v[0x2d] = (unsigned char)(vol / 0x7f);
    }
    curve = (signed char *)VPTR(v, 0x44);
    if (curve != NULL)
        v[0x2d] = (unsigned char)curve[(signed char)v[0x2d]];
}
