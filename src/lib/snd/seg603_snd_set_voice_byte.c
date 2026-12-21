/* seg603: sound, set a mixer channel byte (snd_set_voice_byte). */
#include "nfs4.h"

/* channel records are 0xde4 bytes at 0x9f55ac; stores the byte value at +3 and refreshes the channel gain.
   EBX is not a parameter: the original never reads it and preserves it. */
/* 0x586ab0 */
void snd_set_voice_byte(int voice, int value)
{
    unsigned char *ch = &g_mx_chans + voice * 0xde4;

    ch[3] = (unsigned char)value;
    mixer_update_channel_gain(ch);
}
