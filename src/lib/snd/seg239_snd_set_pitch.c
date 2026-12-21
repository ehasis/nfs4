/* seg239: sound voice API, pitch (snd_set_pitch*). */
#include "nfs4.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)

/* byte +0x2f = pitch (compared signed), short +0x5a nonzero = pitch enabled, short +0x5e = pitch bend
   offset (cleared), ushort +0x62 = base rate passed to sndeng_set_voice_rate */
static void set_voice_pitch(int i, unsigned char *w, int pitch)
{
    if (*(signed char *)(w + 0x2f) != pitch && *(short *)(w + 0x5a) != 0) {
        w[0x2f] = (unsigned char)pitch;
        *(short *)(w + 0x5e) = 0;
        sndeng_update_voice_pitch(i);
        sndeng_set_voice_rate(i, *(unsigned short *)(w + 0x62));
    }
}

/* stores the pitch in the voice (or all live voices of its group) and recomputes its rate; caller holds the lock */
/* 0x54b0b0 */
int snd_set_pitch_unlocked(unsigned int handle, int pitch)
{
    int idx, i;
    unsigned char *v, *w;
    unsigned int group;

    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx < 0)
        return -8;
    v = VOICE(idx);
    group = v[0x37];
    if (group == 0) {
        set_voice_pitch(idx, v, pitch);
        return 0;
    }
    for (i = 0; i < 32; i++) {
        w = VOICE(i);
        if (w[0x37] == group && w[0xc] == 1 && *(int *)w >= 0)
            set_voice_pitch(i, w, pitch);
    }
    return 0;
}

/* locked wrapper */
/* 0x54b19c */
int snd_set_pitch(unsigned int handle, int pitch)
{
    int r;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    r = snd_set_pitch_unlocked(handle, pitch);
    snd_unlock();
    return r;
}
