/* seg463: sound, random pan helper and EA sound header sample start (state table 0x9e6dc0, 16 bytes per slot). */
#include "nfs4.h"

#define SLOT(i)         (&DAT_009e6dc0 + (i) * 16)  /* channel state record */

/* SND direct 3D play callback, stdcall with 8 dword args (callee pops) */
typedef int (__stdcall *snd_play3d_fn)(int, int, int, int, int, int, int, int);

/* random value in +-range (range clamped to 0..0x10000): ((rand & 0x7fff) - 0x4000) * range >> 14 */
/* 0x579530 */
int snd_rand_signed_scaled(int range)
{
    if (range > 0x10000)
        range = 0x10000;
    else if (range < 0)
        range = 0;
    return (int)(((rand_step() & 0x7fff) - 0x4000) * range) >> 14;
}

/* Parses the header tags (0x81 bits, 0x82 channels, 0x83, 0x84 rate (default 0x5622), 0x85 loop,
   0x86/0x87 loop start/end, 0x8a data, 0x91 pitch offset, 0x92 type (1 surround, 3 direct 3D),
   0x93 3D buffer) and starts the sample either through the direct 3D callback or mixer_start_channel. */
/* 0x579560 */
int snd_start_sample_from_header(unsigned char *hdr, int mode, int slot, int pan, int vol, int pitch,
                                 int p7, int p8, int p9, int p10)
{
    unsigned char *sp = SLOT(slot);
    unsigned char *cursor = hdr;
    unsigned int tag = 0;
    int value = 0;
    int *data = NULL;
    int *d8a = NULL, *d93 = NULL;
    int loopflag = 0, rate = 0x5622, v83 = 0, bits = 0x10, ch = 1, type = 0;
    int v86 = -1, v87 = -1, v91 = 0, has_loop = 0, fmt = 0;
    int left, right, cvt, pos;
    int angle;

    sp[6] = (unsigned char)p10;
    *(unsigned short *)(sp + 0xa) = (unsigned short)p8;

    for (;;) {
        if (snd_hdr_next_tag(&cursor, &tag, &value, (int *)&data) == 0)
            break;
        if (tag == 0x8a)
            d8a = data;
        else if (tag == 0x93)
            d93 = data;
        else if (tag == 0x85)
            loopflag = value;
        else if (tag == 0x81)
            bits = value;
        else if (tag == 0x82)
            ch = value;
        else if (tag == 0x84)
            rate = value;
        else if (tag == 0x83)
            v83 = value;
        else if (tag == 0x86)
            v86 = value;
        else if (tag == 0x87)
            v87 = value;
        else if (tag == 0x91)
            v91 = value;
        else if (tag == 0x92)
            type = value;
        else if (tag == 0xfe)
            break;
    }

    if (mode == 2) {
        loopflag = 0;
        v86 = -1;
        v87 = -1;
    } else {
        if (v86 < -1)
            v86 = -1;
        if (v87 < -1)
            v87 = -1;
        else if (v87 > 0)
            has_loop = 1;
    }

    *(unsigned short *)sp = (unsigned short)rate;
    sp[2] = (unsigned char)bits;
    sp[3] = (unsigned char)ch;
    sp[4] = (unsigned char)v83;
    *(int *)(sp + 0xc) = loopflag;

    if (type != 0 && type != 2) {
        angle = (pan - 0x40) << 8;
        if (type == 1) {
            if (p10 != 0)
                p8 = angle;
            mix_calc_pan_gains_surround(p8, vol, &left, &right, *(signed char *)(sp + 8),
                                        *(signed char *)(sp + 9));
            sp[8] = (unsigned char)left;
            sp[9] = (unsigned char)right;
            goto have_gains;
        }
        if (type != 3)
            goto have_gains;
        if (p10 != 0) {
            p8 = angle;
            p9 = 0;
        }
        cvt = (int)(unsigned int)cc_ftoi64(pitch * g_float_a * *(unsigned short *)sp);   /* through 64 bits = fistp qword, wraps */
        if ((*(snd_play3d_fn *)&p_iSNDdirectplay3d)(*d93, slot, has_loop, cvt, vol, p7, p8, p9) >= 0) {
            sp[5] = (unsigned char)type;
            return 0;
        }
        type = 0;
    }
    if (p10 == 0)
        mix_calc_pan_gains_abs(p8, vol, &left, &right);
    else
        mix_calc_pan_gains(pan, vol, &left, &right);

have_gains:
    if (bits == 0x10 && ch == 1)
        fmt = 4;
    else if (bits == 0x10 && ch == 2)
        fmt = 8;
    else if (bits == 8 && ch == 1)
        fmt = 1;
    else if (bits == 8 && ch == 2)
        fmt = 2;
    /* else: the original passes uninitialised stack here */

    cvt = (int)(unsigned int)cc_ftoi64(pitch * g_float_a * rate / (unsigned short)(*(unsigned int *)&g_mix_rate) * g_double_b);
    pos = v91 + ((int)(*(unsigned int *)&g_mix_rate) >> 16);
    if (pos > 100)
        pos = 100;
    else if (pos < 0)
        pos = 0;
    sp[5] = (unsigned char)type;
    return mixer_start_channel(slot, fmt, v83, mode, *(void **)PSLOT_BUF(hdr, d8a), loopflag, v86, v87, left, right, cvt, pos, p7);
}
