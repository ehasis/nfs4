/* seg238: sound voice API, stop a voice (snd_stop_voice). */
#include "nfs4.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)

/* stops the voice (or every live voice of its group) via snd_stop_buffer under the sound lock.
   -8 on a bad handle, -10 if the sound system is not initialised. */
/* 0x54b010 */
int snd_stop_voice(unsigned int handle)
{
    int idx, i;
    unsigned char *w;
    unsigned int group;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx < 0) {
        snd_unlock();
        return -8;
    }
    group = VOICE(idx)[0x37];
    if (group == 0) {
        snd_stop_buffer(idx);
    } else {
        for (i = 0; i < 32; i++) {
            w = VOICE(i);
            if (w[0x37] == group && w[0xc] == 1 && *(int *)w >= 0)
                snd_stop_buffer(i);
        }
    }
    snd_unlock();
    return 0;
}
