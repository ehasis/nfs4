/* seg225: sound stream API (sndplay_get_info). */
#include "nfs4.h"


/* out[0] = queued entries, out[1] = id of the first entry, out[2] = queued playtime in ms */
/* 0x54a560 */
int sndplay_get_info(int id, unsigned int *out)
{
    char *p;
    int queued;

    out[2] = 0;
    out[1] = 0;
    out[0] = 0;
    if (snd_ready_flag == 0)
        return -10;
    p = (char *)sndplay_get_player(id);
    if (p == NULL)
        return -8;
    snd_lock();
    out[0] = (int)(signed char)p[0x16];
    if (p[0x16] != 0) {
        out[1] = *(unsigned int *)(*(char **)PSLOT(SndPlayer, p, 0x0) + 4);   /* +0: the queue entries (R09b) */
        if (*(unsigned short *)(p + 0x1c) != 0) {
            queued = sndeng_stream_queued_bytes(*(int *)(p + 0xc));
            out[2] = (unsigned int)(queued * 1000) / *(unsigned short *)(p + 0x1c);
        }
    }
    snd_unlock();
    return 0;
}
