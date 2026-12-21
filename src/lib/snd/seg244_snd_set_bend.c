/* seg244: sound voice API, pitch bend (snd_set_bend). */
#include "nfs4.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)

/* ushort +0x60 = bend value (changed only if different), ushort +0x62 = base rate */
/* 0x54b680 */
int snd_set_bend(unsigned int handle, unsigned int value)
{
    int idx, i;
    unsigned char *v, *w;
    unsigned int group;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    idx = (int)sndeng_voice_index_from_handle(handle);
    if (idx < 0) {
        snd_unlock();
        return -8;
    }
    v = VOICE(idx);
    group = v[0x37];
    if (group == 0) {
        if (*(unsigned short *)(v + 0x60) != value) {
            *(unsigned short *)(v + 0x60) = (unsigned short)value;
            sndeng_update_voice_pitch(idx);
            sndeng_set_voice_rate(idx, *(unsigned short *)(v + 0x62));
        }
    } else {
        for (i = 0; i < 32; i++) {
            w = VOICE(i);
            if (w[0x37] == group && w[0xc] == 1 && *(int *)w >= 0) {
                if (*(unsigned short *)(w + 0x60) == value)
                    break;              /* original bug: an unchanged voice ends the whole loop */
                *(unsigned short *)(w + 0x60) = (unsigned short)value;
                sndeng_update_voice_pitch(i);
                sndeng_set_voice_rate(i, *(unsigned short *)(w + 0x62));
            }
        }
    }
    snd_unlock();
    return 0;
}
