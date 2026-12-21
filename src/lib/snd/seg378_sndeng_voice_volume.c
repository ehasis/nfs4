/* seg378: sound engine voice volume query. */
#include "nfs4.h"

#define VOICE(i) ((&g_voice_base) + (i) * 100)

/* final volume byte (+0x2d, signed) of the voice behind a handle; -10 engine off, -8 bad handle */
/* 0x566800 */
int sndeng_get_voice_volume(unsigned int handle)
{
    int idx;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx < 0) {
        snd_unlock();
        return -8;
    }
    snd_unlock();
    return (signed char)VOICE(idx)[0x2d];
}
