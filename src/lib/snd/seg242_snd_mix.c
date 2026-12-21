/* seg242: sound mixer output stages (s16 <-> float conversion), the software reverb hooks of the mixer and a
   mixer flag. spec R06 T08: the three hooks (0x54b488, 0x54b4ac, 0x54b4f4) were assembly; the old names
   snd_mix_call_stage (0x54b4c0) and snd_mix_float_stage (0x54b520) were fragments of them. */
#include "nfs4.h"

typedef int (*mix_pre_hook_t)(void);
typedef void (__cdecl *fx_clear_fn)(void *buf, int ndwords);
typedef void (__cdecl *fx_send_fn)(void *ctx, int n, void *src, void *dst);
typedef void (__cdecl *fx_attach_fn)(void *ctx, void *mix_slot, void *gains_slot);
typedef void (__cdecl *fx_gains_fn)(void *ctx, int left, int right);
typedef void (__cdecl *fx_mix_fn)(void *ctx, int n, void *src, void *dst);

/* the reverb send buffer (the channels' sends, s16 stereo) and the reverb's float buffer; g_fx_idle counts the
   mixer blocks without a send (the reverb runs while it is below 500) */
#define FX_SEND     ((void *)&DAT_009e7790)
#define FX_FLOAT    ((float *)&DAT_009e7390)
#define g_fx_idle   (*(int *)&DAT_009e7f90)

/* n stereo s16 frames (packed dwords in src) -> n floats: left + right of each frame (mono sum).
   Returns the last sum (or the pre-hook result if n <= 0). */
/* 0x54b360 */
int snd_s16_stereo_to_float(int n, int *src, float *dst)
{
    int sum;
    float *end;

    sum = (*(mix_pre_hook_t *)&g_lpc_hook)();
    end = dst + n;
    for (; dst < end; dst++) {
        sum = (short)*src + (*src >> 16);
        src++;
        *dst = (float)sum;
    }
    return sum;
}

/* n floats (one per frame, same value for both channels) are added to the s16 pairs in dst and
   saturated, using the float-magic-constant trick: low 20 bits of the float mantissa hold the integer */
/* 0x54b3a4 */
void snd_float_to_s16_stereo_clamp(int n, float *src, short *dst)
{
    float *end;
    CC_F32 float a, b;
    CC_F32 float ta, tb;
    unsigned int ua, ub;

    (*(mix_pre_hook_t *)&g_lpc_hook)();
    end = src + n;
    while (src < end) {
        a = (float)dst[0] + *src;
        b = (float)dst[1] + *src;
        src++;
        ta = a + g_float_magic;
        tb = b + g_float_magic;
        ua = *(unsigned int *)&ta & 0xfffff;
        ub = *(unsigned int *)&tb & 0xfffff;
        if (ua > 0x7fff && ua < 0xf8000)
            dst[0] = (ua < 0x80000) ? (short)0x7fff : (short)-0x8000;
        else
            dst[0] = (short)ua;
        if (ub > 0x7fff && ub < 0xf8000)
            dst[1] = (ub < 0x80000) ? (short)0x7fff : (short)-0x8000;
        else
            dst[1] = (short)ub;
        dst += 2;
    }
}

/* g_mx_post_init_fn of the mixer: clears the send buffer, the reverb idle (g_fx_idle = 500).
   spec R06 T08: it was assembly (orig_entries) */
/* 0x54b488 */
void snd_fx_post_init(void)
{
    g_fx_idle = 500;
    (*(fx_clear_fn *)&g_mx_clear_fn)(FX_SEND, 0x200);
}

/* g_mx_chan_hook_fn of the mixer, after a channel mixed n frames at frame `done` of the block: a channel with a
   reverb send (+8), unless g_mix_flag, sends them through its send kernel (+0xde0, state +0xdc4) into the send
   buffer, which wakes the reverb (g_fx_idle = 0). spec R06 T08: it was assembly (orig_entries) */
/* 0x54b4ac */
void snd_fx_chan_hook(unsigned char *ch, int n, void *src, int done)
{
    if (ch[8] != 0 && g_mix_flag == 0) {
        (*(fx_send_fn *)PSLOT_DATA(ch + 0xde0))(ch + 0xdc4, n, src,     /* function slot of the channel: the mirror (R09b T11) */
                                      (char *)FX_SEND + ((unsigned int)done << ((signed char)g_mx_stereo & 31)) * 4);
        g_fx_idle = 0;
    }
}

/* g_mx_pre_out_fn of the mixer, before the block goes out: while the reverb is awake (fewer than 500 blocks
   without a send), the send buffer goes to float (stereo: left + right sums; mono: mixer_sum_stereo_to_mono),
   is cleared, runs through the reverb and is added to the block (stereo: snd_float_to_s16_stereo_clamp; mono:
   the mono mix kernel of seg386 at full gain). spec R06 T08: it was assembly (orig_entries) */
/* 0x54b4f4 */
void snd_fx_pre_out(int nframes, void *buf)
{
    void *ctx[18];                      /* the kernel state of seg386 (0x40 bytes) and its two slots */

    if (++g_fx_idle >= 500)
        return;
    if (g_mx_stereo_copy != 0) {
        snd_s16_stereo_to_float(nframes, (int *)FX_SEND, FX_FLOAT);
        (*(fx_clear_fn *)&g_mx_clear_fn)(FX_SEND, nframes * 2);
        mixer_reverb_process(nframes, FX_FLOAT);
        snd_float_to_s16_stereo_clamp(nframes, FX_FLOAT, buf);
        return;
    }
    mixer_sum_stereo_to_mono(nframes, (float *)FX_SEND, FX_FLOAT);
    (*(fx_clear_fn *)&g_mx_clear_fn)(FX_SEND, nframes * 2);
    mixer_reverb_process(nframes, FX_FLOAT);
    ((fx_attach_fn)(uintptr_t)mixer_mono_attach_gain_setter)(ctx, &ctx[17], &ctx[16]);
    ((fx_gains_fn)ctx[16])(ctx, 0x7f, 0x7f);
    ((fx_mix_fn)ctx[17])(ctx, nframes, FX_FLOAT, buf);
}

/* 0x54b5d8 */
void snd_set_flag_9e7f94_on(void)
{
    g_mix_flag = 1;
}

/* 0x54b5e4 */
void snd_set_flag_9e7f94_off(void)
{
    g_mix_flag = 0;
}
