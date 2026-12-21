/* seg226: sound master volume. */
#include "nfs4.h"


/* stores the master volume byte and re-applies volume and pan of every active voice */
/* 0x54a5f0 */
int snd_set_master_volume(int volume)
{
    char *v;
    int i;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    v = (((char *)&g_voice_base));
    g_snd_master_vol = (unsigned char)volume;
    for (i = 0; i < 0x20; i++) {
        if (v[0xc] == 1 && *(int *)v >= 0) {
            sndeng_update_voice_volume(i);
            sndeng_update_voice_pan(i, *(int *)(v + 0x2a) >> 24);
        }
        v += 100;
    }
    snd_unlock();
    return 0;
}
