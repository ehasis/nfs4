/* seg219: sound stream API (snd_fade_stream). */
#include "nfs4.h"


/* stores the target level in the player and fades its voice over time/10 ticks */
/* 0x5499c0 */
int snd_fade_stream(int handle, int time, int target)
{
    char *p;

    if (snd_ready_flag == 0)
        return -10;
    p = (char *)sndplay_get_player(handle);
    if (p == NULL)
        return -8;
    p[0x44] = (char)target;
    snd_fade_volume(*(unsigned int *)(p + 8), time / 10, target);
    return 0;
}
