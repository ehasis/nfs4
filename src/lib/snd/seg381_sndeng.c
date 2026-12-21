/* seg381: sound engine pitch: cents to playback ratio, voice pitch update. */
#include "nfs4.h"

#define VOICE(i) ((&g_voice_base) + (i) * 100)
/* a pointer slot of the voice record (the voices live in the data block: the mirror, R09b) */
#define VPTR(v, o)  (*(char **)PSLOT_DATA((unsigned char *)(v) + (o)))

/* Converts a pitch offset in cents (1200 per octave) to a 16.12-like fixed point ratio: the
   octave part shifts 0x1000, the remainder (scaled by 0x369d/65536 = 256/1200) indexes a table. */
/* 0x567c80 */
int sndeng_cents_to_ratio(int cents)
{
    int ratio = 0x1000;
    int idx;

    while (cents >= 0x4b0) {
        cents -= 0x4b0;
        ratio += ratio;
    }
    while (cents <= -0x4b0) {
        ratio >>= 1;
        cents += 0x4b0;
    }
    idx = (cents * 0x369d) >> 16;
    if (idx < -255) {
        idx = -255;
        return (ratio * ((&g_ratio_frac_down)[idx] + 0x100)) >> 9;
    }
    if (idx < 0)
        return (ratio * ((&g_ratio_frac_down)[idx] + 0x100)) >> 9;
    return (ratio * ((&g_ratio_frac_up)[idx] + 0x100)) >> 8;
}

/* Rebuilds the playback ratio (+0x62) of a voice: base pitch (+0x5c) plus the optional pitch
   LFO (+0x4c, depth +0x5a) and the optional second modulator (+0x54, depth +0x58, indexed by
   +0x3b) converted with sndeng_cents_to_ratio, cached in +0x5e; then scaled by +0x60. */
/* 0x567cfc */
void sndeng_update_voice_pitch(int voice)
{
    unsigned char *v = VOICE(voice);

    if (*(short *)(v + 0x5e) == 0) {
        int cents = *(short *)(v + 0x5c);
        int m;
        signed char *tbl;

        if (*(short *)(v + 0x5a) != 0) {
            tbl = (signed char *)VPTR(v, 0x4c);
            if (tbl != NULL)
                m = tbl[(signed char)v[0x2f]];
            else
                m = (signed char)v[0x2f];
            m -= 0x40;
            m *= *(short *)(v + 0x5a);
            cents += m >> 6;
        }
        tbl = (signed char *)VPTR(v, 0x54);
        if (tbl != NULL) {
            m = tbl[v[0x3b]];
            m -= 0x40;
            m *= *(short *)(v + 0x58);
            cents += m >> 6;
        }
        *(short *)(v + 0x5e) = (short)sndeng_cents_to_ratio(cents);
    }
    *(short *)(v + 0x62) = (short)((*(unsigned short *)(v + 0x5e) * *(unsigned short *)(v + 0x60)) >> 12);
}
