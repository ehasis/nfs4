/* seg494: sound mixer, channel effect level. */
#include "nfs4.h"

typedef int (__stdcall *fxlevel_fn)(int chan, int level);

/* channel table entries are 16 bytes from 0x9e6dc0; type 3 channels go to the sound driver
   (p_iSNDdirectfxlevel), the others write the level into the mixer voice */
/* 0x57cb00 */
int mix_set_channel_fx_level(int chan, int unused, int level)
{
    unsigned char *entry = &DAT_009e6dc0 + chan * 16;

    (void)unused;
    if (entry[5] == 3) {
        ((fxlevel_fn)p_iSNDdirectfxlevel)(chan, level);
        return 0;
    }
    snd_set_voice_byte(chan, level);
    return 0;
}
