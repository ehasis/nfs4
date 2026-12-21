/* seg234: sound voice API, volume fade (snd_fade_volume). */
#include "nfs4.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)
#define VI(v, off)      (*(int *)((v) + (off)))

/* sets target volume (target << 16, voice +0x18) and per-tick step (+0x14) of the voice or its group;
   snd_update_voices consumes them. */
/* 0x54ae20 */
int snd_fade_volume(unsigned int handle, int ticks, int target)
{
    int idx, i;
    unsigned char *v, *w;
    unsigned int group;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx >= 0) {
        if (ticks < 1)
            ticks = 1;
        v = VOICE(idx);
        group = v[0x37];
        if (group != 0) {
            for (i = 0; i < 32; i++) {
                w = VOICE(i);
                if (w[0x37] == group && w[0xc] == 1 && VI(w, 0) >= 0) {
                    VI(w, 0x18) = target << 16;
                    VI(w, 0x14) = ((target << 16) - VI(w, 0x1c)) / ticks;
                }
            }
            snd_unlock();
            return 0;
        }
        VI(v, 0x18) = target << 16;
        VI(v, 0x14) = ((target << 16) - VI(v, 0x1c)) / ticks;
        snd_unlock();
        return 0;
    }
    snd_unlock();
    return -8;
}
