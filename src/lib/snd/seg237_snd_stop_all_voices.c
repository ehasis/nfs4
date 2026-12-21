/* seg237: sound voice API, stop every voice (snd_stop_all_voices). */
#include "nfs4.h"

#define VOICES  ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes, first dword = handle */

/* calls snd_stop_voice with the handle of each of the 32 voice records */
/* 0x54aff0 */
void snd_stop_all_voices(void)
{
    int off;

    for (off = 0; off != 0xc80; off += 100)
        snd_stop_voice(*(unsigned int *)(VOICES + off));
}
