/* seg220: sound stream API (snd_set_stream_level). */
#include "nfs4.h"


/* stores the level byte in the player and sets the voice volume (the full register is passed on) */
/* 0x549a10 */
int snd_set_stream_level(int handle, int level)
{
    char *p;

    if (snd_ready_flag == 0)
        return -10;
    p = (char *)sndplay_get_player(handle);
    if (p == NULL)
        return -8;
    p[0x44] = (char)level;
    snd_set_volume(*(unsigned int *)(p + 8), level);
    return 0;
}
