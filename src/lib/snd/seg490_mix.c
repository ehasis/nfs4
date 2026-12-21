/* seg490: sound mixer, no-op stub, start of a voice in the mixer and pan -> left/right gain. */
#include "nfs4.h"

/* does nothing, returns 0 (3 bytes: too small for a hook jump, the patcher skips it) */
/* 0x57c5f0 */
int mix_nop_ret0(void)
{
    return 0;
}

#define SNDOUT(i) (&DAT_009e6dc0 + (i) * 16)      /* per-voice output state (see seg377) */

/* starts a voice in the software mixer: fills its output state from the format (fmt: u16 sample rate, u16 type:
   bits 0-1 channels, the rest 0 = 16-bit, 8 = 8-bit, 0xc / 0x10 = the 16-bit codecs 7 / 9), turns pan and vol
   into the two gains and the rate (pitch, 0x1000 = 1.0) into the 16.16 step against the mixer rate, and calls
   mixer_start_channel with the fx level (fx + the high word of g_mix_rate, 0..100) and gain. Returns its result,
   -15 (unknown type) or -7 (unknown sample size / channels). The first argument is not used.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57c5f4 */
int mix_voice_start(int unused, int voice, int pan, int vol, int rate, int gain, int fx, unsigned char *fmt)
{
    unsigned char *o = SNDOUT(voice);
    unsigned int type, step;
    int left, right, bpf, level;

    (void)unused;
    o[6] = 1;
    *(unsigned short *)(o + 0xa) = 0;
    *(unsigned int *)(o + 0xc) = 0;
    *(unsigned short *)o = *(unsigned short *)fmt;
    o[3] = fmt[2] & 3;
    type = *(unsigned short *)(fmt + 2) & 0xfffc;
    if (type == 0xc) {
        o[2] = 0x10;
        o[4] = 7;
    } else if (type == 0x10) {
        o[2] = 0x10;
        o[4] = 9;
    } else if (type == 8) {
        o[2] = 8;
        o[4] = 0;
    } else if (type == 0) {
        o[2] = 0x10;
        o[4] = 0;
    } else {
        return -15;
    }
    mix_calc_pan_gains(pan, vol, &left, &right);
    if (o[2] == 0x10 && o[3] == 1)
        bpf = 4;
    else if (o[2] == 0x10 && o[3] == 2)
        bpf = 8;
    else if (o[2] == 8 && o[3] == 1)
        bpf = 1;
    else if (o[2] == 8 && o[3] == 2)
        bpf = 2;
    else
        return -7;
    /* the x87 of the original: rate * (float)(1 / 4096) * sample rate / mixer rate * 65536.0, chopped to 64 bits */
    step = (unsigned int)cc_ftoi64((double)rate * 0.000244140625 * *(unsigned short *)o / g_mix_rate * 65536.0);
    level = fx + (((short *)&g_mix_rate)[1]);
    if (level > 100)
        level = 100;
    else if (level < 0)
        level = 0;
    o[5] = 0;
    return mixer_start_channel(voice, bpf, (signed char)o[4], 0, 0, 0, -1, -1, left, right, (int)step, level, gain);
}

/* linear pan: pan 0x40 is the centre, below it only the right side is attenuated, above it only
   the left side (127 - pan); gains are scaled by vol / 64 */
/* 0x57c7c0 */
void mix_calc_pan_gains(int pan, int vol, int *left, int *right)
{
    *left = vol;
    *right = vol;
    if (pan == 0x40)
        return;
    if (pan < 0x40)
        *right = (pan * vol) >> 6;
    else
        *left = ((0x7f - pan) * vol) >> 6;
}
