/* seg233: sound voice API, volume (snd_set_volume*). Voice records are 100 bytes each, 32 of them at 0x9ef3b8. */
#include "nfs4.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)
#define VI(v, off)      (*(int *)((v) + (off)))

/* sets the volume (16.16 fixed point, value << 16) of the voice or of every live voice of its group.
   Caller holds the sound lock. Returns -8 for a bad handle. */
/* 0x54ad30 */
unsigned int snd_set_volume_unlocked(unsigned int handle, int volume)
{
    int idx, i;
    unsigned char *v, *w;
    unsigned int vol16, group;

    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx < 0)
        return 0xfffffff8;
    v = VOICE(idx);
    vol16 = (unsigned int)volume << 16;
    if (vol16 == *(unsigned int *)(v + 0x1c))
        return 0;                               /* unchanged (original returns vol16 ^ current == 0) */
    group = v[0x37];
    if (group != 0) {
        for (i = 0; i < 32; i++) {
            w = VOICE(i);
            if (w[0x37] == group && w[0xc] == 1 && VI(w, 0) >= 0) {
                VI(w, 0x1c) = volume << 16;
                VI(w, 0x14) = 0;
                sndeng_update_voice_volume(i);
                sndeng_update_voice_pan(i, *(signed char *)(w + 0x2d));
            }
        }
        return 0;
    }
    VI(v, 0x1c) = vol16;
    VI(v, 0x14) = 0;
    sndeng_update_voice_volume(idx);
    sndeng_update_voice_pan(idx, *(signed char *)(v + 0x2d));
    return 0;
}

/* locked wrapper; -10 when the sound system is not initialised */
/* 0x54adf0 */
unsigned int snd_set_volume(unsigned int handle, int volume)
{
    unsigned int r;

    if (snd_ready_flag == 0)
        return 0xfffffff6;
    snd_lock();
    r = snd_set_volume_unlocked(handle, volume);
    snd_unlock();
    return r;
}
