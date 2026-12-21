/* seg388: sound engine per-voice mix parameter (fx send level). */
#include "nfs4.h"

#define VOICE(i) ((&g_voice_base) + (i) * 100)
#define g_mix_scale(idx) (*(int *)((char *)&DAT_009f033c + (idx) * 16))

/* Stores `val` as parameter `idx` (+0x35+idx) of the voice behind `handle` (or of every playing
   voice of its group, +0x37) and pushes the scaled level through mix_set_channel_fx_level.
   Returns the last mixer result, -10 engine off, -8 bad handle. */
/* 0x568580 */
int sndeng_set_voice_mix_param(unsigned int handle, int idx, int val)
{
    int chan, i, result = 0;
    unsigned char *v;
    unsigned char group;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    chan = (int)sndeng_voice_index_from_handle(handle);
    if (chan < 0) {
        snd_unlock();
        return -8;
    }
    group = VOICE(chan)[0x37];
    if (group != 0) {
        for (i = 0; i < 32; i++) {
            v = VOICE(i);
            if (v[0x37] == group && v[0xc] == 1 && *(int *)v >= 0) {
                v[idx + 0x35] = (unsigned char)val;
                result = mix_set_channel_fx_level(i, idx,
                             ((signed char)v[idx + 0x34] * val * g_mix_scale(idx)) / 0x3f01);
            }
        }
        snd_unlock();
        return result;
    }
    v = VOICE(chan);
    v[idx + 0x35] = (unsigned char)val;
    result = mix_set_channel_fx_level(chan, idx, ((signed char)v[idx + 0x34] * val * g_mix_scale(idx)) / 0x3f01);
    snd_unlock();
    return result;
}
