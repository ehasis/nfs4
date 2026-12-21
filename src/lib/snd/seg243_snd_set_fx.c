/* seg243: sound effect slots (snd_set_fx_slot, snd_apply_fx_slot). */
#include "nfs4.h"

#define VOICES   ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define FXSLOT(s) (&DAT_009f0338 + (s) * 4)      /* 16-byte slots: [0]=enable [1]=value [2]=b [3]=c */

/* stores enable/b/c in the slot, informs the engine, then applies value a (0 if disabled) */
/* 0x54b5f0 */
void snd_set_fx_slot(int slot, int a, int b, int c, int d)
{
    int *s = FXSLOT(slot);

    s[0] = b;
    s[2] = c;
    s[3] = d;
    sndeng_set_fx_init_hook(slot, b);
    if (b == 0)
        a = 0;
    snd_apply_fx_slot(slot, a);
}

/* stores value in the slot and passes slot parameter byte (+0x35+slot of each voice) to the engine for all 32 voices */
/* 0x54b630 */
int snd_apply_fx_slot(int slot, int value)
{
    int r, i;

    FXSLOT(slot)[1] = value;
    r = sndeng_stub_return_0b();
    if (r >= 0) {
        for (i = 0; i < 32; i++)
            sndeng_set_voice_mix_param(*(unsigned int *)(VOICES + i * 100), slot,
                                       *(signed char *)(VOICES + i * 100 + 0x35 + slot));
        r = 0;
    }
    return r;
}
