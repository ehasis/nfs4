/* seg227: sound stream API (sndplay_get_voice_pan). */
#include "nfs4.h"


/* voice level of the player voice when it has one, else the level byte stored at +0x44 */
/* 0x54a650 */
int sndplay_get_voice_pan(int id)
{
    char *p;
    int v;

    if (snd_ready_flag == 0)
        return -10;
    p = (char *)sndplay_get_player(id);
    if (p == NULL)
        return -8;
    v = sndeng_get_voice_volume(*(unsigned int *)(p + 8));
    if (v >= 0)
        return v;
    return *(int *)(p + 0x41) >> 24;
}
