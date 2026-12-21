/* seg375: sound engine, stream greedy level. */
#include "nfs4.h"


/* set the greedy level of the tap of player `stream`: -10 if the engine is down, -8 if no such
   player, else 0 */
/* 0x566640 */
int sndeng_stream_set_greedy(int stream, int level)
{
    void *player;

    if (snd_ready_flag == 0)
        return -10;
    player = sndplay_get_player(stream);
    if (player == 0)
        return -8;
    stream_setgreedylevel(*(void **)PSLOT(SndPlayer, player, 0x4), level);   /* the tap (R09b) */
    return 0;
}
