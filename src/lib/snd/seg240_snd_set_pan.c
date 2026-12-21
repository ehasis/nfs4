/* seg240: sound voice API, pan (snd_set_pan). */
#include "nfs4.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)

/* pan (low 16 bits) and extra (clamped to -0x4000..0x3fff) applied to the voice or its whole group */
/* 0x54b1d0 */
int snd_set_pan(unsigned int handle, unsigned int pan, int extra)
{
    int idx, i;
    unsigned char *w;
    unsigned int group;

    if (snd_ready_flag == 0)
        return -10;
    pan &= 0xffff;
    if (extra > 0x3fff)
        extra = 0x3fff;
    else if (extra < -0x4000)
        extra = -0x4000;
    snd_lock();
    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx < 0) {
        snd_unlock();
        return -8;
    }
    group = VOICE(idx)[0x37];
    if (group != 0) {
        for (i = 0; i < 32; i++) {
            w = VOICE(i);
            if (w[0x37] == group && w[0xc] == 1 && *(int *)w >= 0)
                sndeng_set_voice_pan(i, pan, extra);
        }
        snd_unlock();
        return 0;
    }
    sndeng_set_voice_pan(idx, pan, extra);
    snd_unlock();
    return 0;
}
