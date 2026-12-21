/* seg236: sound voice API, handle validity test (snd_handle_expired). */
#include "nfs4.h"


/* 0 if the handle still maps to a live voice, 1 if not (used as an "is playing" test); -10 if uninitialised */
/* 0x54afb0 */
int snd_handle_expired(unsigned int handle)
{
    int idx, r;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    idx = (int)sndeng_voice_index_from_handle(handle);
    r = (idx >= 0) ? 0 : 1;
    snd_unlock();
    return r;
}
