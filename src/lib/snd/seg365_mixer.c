/* seg365: software mixer core (mixer_*): channel table, kernel selection and the render loop.
   32 channels of 0xde4 bytes at 0x9f55ac. Channel layout (bytes):
   +0 active, +1/+2 current volume L/R (s8), +3 gain flag, +4/+5 target volume L/R (s8),
   +6/+7 volume step L/R, +8 averaged gain, +0xc..: converter state, +0xd64: resampler state,
   +0xd90: volume/mix state, +0xda8/+0xdac: kernel slots, +0xdb0/+0xdb4/+0xdb8: resampler
   functions, +0xdbc/+0xdc0: mixer functions, +0xdc4: gain state, +0xddc: gain setter function.
   Kernels are stored in globals (0x9f03d4..0x9f041c) by mixer_select_kernels; they use mixed
   conventions (cdecl or Watcom register calls), see the typedefs. */
#include "nfs4.h"

#define MX_NCHAN        32
#define MX_CHSIZE       0xde4


#define CH(i)               ((&g_mx_chans) + (i) * MX_CHSIZE)
/* the function slots of a channel (+0xda8..+0xdc0, +0xddc, +0xde0) are read and passed to the kernels by
   PSLOT_DATA: the channels are in the data block, so their pointers are in the mirror (R09b) */
/* the three mix buffers: pointers kept in int globals (pointer slots, R09a) */
#define MX_BUF_A            (*(char **)&g_mx_buf_a)
#define MX_BUF_B            (*(char **)&g_mx_buf_b)
#define MX_BUF_C            (*(char **)&g_mx_buf_c)

typedef int  (__cdecl *mx_c2_fn)(void *a, int b);
typedef int  (__cdecl *mx_c3_fn)(void *a, int b, int c);
typedef int  (__cdecl *mx_c4_fn)(void *a, int b, void *c, void *d);
typedef int  (__cdecl *mx_c3p_fn)(void *a, void *b, void *c);
typedef int  (__cdecl *mx_c4p_fn)(void *a, void *b, void *c, void *d);
typedef void (__cdecl *mx_clear_fn)(void *buf, int nbytes);
typedef void (__cdecl *mx_out_fn)(int nframes, void *buf, void *out);
typedef void (__cdecl *mx_idle_fn)(void);
typedef void (*mx_post_fn)(void);
typedef int  (*mx_tbl_fn)(int idx, void *ch_c, void *s0, int s1, int s2, int s3, void *slot_a, void *slot_b);
typedef int  (*mx_w4_fn)(void *ch, int n, void *src, int done);
typedef int  (*mx_w3_fn)(void *a, int b, void *c);
typedef void (*mx_cb_fn)(int idx);
typedef void (*mx_out_pre_fn)(int nframes, void *buf);

/* gains for a pan position: out[0], out[2] = sin/cos products of the two angles, out[1] = elevation */
/* 0x564f70 */
void sndeng_calc_pan_gains(unsigned int angle, unsigned int elev, float *out)
{
    int ec, es;     /* sin/cos of the elevation (quadrant table) */
    int as, ac;     /* sin/cos of the angle (interpolated) */

    fx_sincos_quadrant(0x400 - ((int)(elev & 0xffff) >> 6), &ec, &es);
    fx_sincos_interp(angle, &as, &ac);
    out[0] = (double)es * (double)as * DAT_005aaa44;
    out[1] = (double)ec * DAT_005aaa4c;
    out[2] = (double)es * (double)ac * DAT_005aaa44;
}

void mixer_lpc_nop(void);
/* install the kernel function pointers for the integer (MMX) or the float mixer */
/* 0x565014 */
void mixer_select_kernels(void)
{
    unsigned int flag = (*(unsigned int *)&g_mmx_flag);

    g_mx_stereo_copy = (unsigned char)flag;
    if (flag != 0) {
        g_mx_kern_d4 = (void *)(uintptr_t)mixu8m_install;
        g_mx_kern_d8 = (void *)(uintptr_t)mixu8s_install;
        g_mx_kern_dc = (void *)(uintptr_t)mixs16m_install;
        g_mx_kern_e0 = (void *)(uintptr_t)mixs16s_install;
        g_mx_kern_f4 = (void *)(uintptr_t)rsmp8m_init;
        g_mx_kern_f8 = (void *)(uintptr_t)rsmp8s_init;
        g_mx_kern_fc = (void *)(uintptr_t)mix_rs_s16m_init;
        g_mx_kern_e4 = (void *)(uintptr_t)rsmp8m_init;
        g_mx_kern_e8 = (void *)(uintptr_t)rsmp8s_init;
        g_mx_kern_ec = (void *)(uintptr_t)mix_rs_s16m_init;
        g_mx_kern_400 = (void *)(uintptr_t)mix_rs_s16s_init;
        g_mx_kern_f0 = (void *)(uintptr_t)mix_rs_s16s_init;
        g_mx_conv_404 = (void *)(uintptr_t)mix_downmix_s16s_to_u8m;
        g_mx_conv_408 = (void *)(uintptr_t)mix_convert_s16_to_u8_mmx;
        g_mx_conv_410 = (void *)(uintptr_t)mix_double_gain_s16_mmx;
        g_mx_clear_fn = (void *)(uintptr_t)mix_zero_dwords;
        g_lpc_hook = (void *)(uintptr_t)mix_emms_nop;
        g_mx_conv_40c = (void *)(uintptr_t)mix_downmix_s16s_to_s16m;
        g_mx_stereo = 0;
    } else {
        g_mx_kern_d4 = (void *)(uintptr_t)mixer_mono_attach_gain_setter;
        g_mx_kern_d8 = (void *)(uintptr_t)mix_f32_vol_init;
        g_mx_kern_dc = (void *)(uintptr_t)mixer_mono_attach_gain_setter;
        g_mx_kern_e0 = (void *)(uintptr_t)mix_f32_vol_init;
        g_mx_kern_e4 = (void *)(uintptr_t)mix_rs_nn32_init;
        g_mx_kern_e8 = (void *)(uintptr_t)mix_rs_nn64_init;
        g_mx_kern_ec = (void *)(uintptr_t)mix_rs_nn32_init;
        g_mx_kern_f0 = (void *)(uintptr_t)mix_rs_nn64_init;
        g_mx_kern_f8 = (void *)(uintptr_t)mix_rs_f32s_init;
        g_mx_kern_400 = (void *)(uintptr_t)mix_rs_f32s_init;
        g_mx_conv_408 = (void *)(uintptr_t)mix_convert_f32_to_u8;
        g_lpc_hook = (void *)(uintptr_t)mixer_lpc_nop;
        g_mx_kern_f4 = (void *)(uintptr_t)mix_rs_f32m_init;
        g_mx_kern_fc = (void *)(uintptr_t)mix_rs_f32m_init;
        g_mx_conv_404 = (void *)(uintptr_t)mix_convert_f32s_to_u8m;
        g_mx_conv_40c = (void *)(uintptr_t)mixer_float_stereo_to_s16_mono;
        g_mx_clear_fn = (void *)(uintptr_t)mix_zero_dwords_unrolled;
        g_mx_conv_410 = (void *)(uintptr_t)mix_convert_f32_to_s16;
        g_mx_stereo = 1;
    }
}

/* initialise the mixer: kernel tables, buffers (8-byte aligned), output format, channels off */
/* 0x5651a8 */
int mixer_init(unsigned int flags, void *callback)
{
    int i;

    mix_init_convert_fn_table_a();
    mix_init_convert_fn_table_b();
    mix_init_mix_fn_table();
    mix_init_fn_table_c();
    MX_BUF_A = (char *)&DAT_009f0420;
    MX_BUF_B = (char *)&DAT_009f0c28;
    MX_BUF_C = (char *)&DAT_009f4d90;
    while ((uintptr_t)MX_BUF_A % 8 != 0)
        MX_BUF_A++;
    while ((uintptr_t)MX_BUF_B % 8 != 0)
        MX_BUF_B++;
    while ((uintptr_t)MX_BUF_C % 8 != 0)
        MX_BUF_C++;
    mixer_select_kernels();
    g_mx_callback = callback;
    mixer_select_output_format(flags);
    for (i = 0; i < MX_NCHAN; i++)
        CH(i)[0] = 0;
    ((mx_clear_fn)g_mx_clear_fn)(MX_BUF_A, 0x200);
    if (g_mx_post_init_fn != 0)
        ((mx_post_fn)g_mx_post_init_fn)();
    return 0;
}

/* pick the output converter and the block size from the format flags (8, 2, 4, 1) */
/* 0x565298 */
int mixer_select_output_format(unsigned int flags)
{
    if (flags & 8) {
        g_mx_out_fn = g_mx_conv_410;
        g_mx_frame_bytes = 0x400;
    } else if (flags & 2) {
        g_mx_out_fn = g_mx_conv_408;
        g_mx_frame_bytes = 0x200;
    } else if (flags & 4) {
        g_mx_out_fn = g_mx_conv_40c;
        g_mx_frame_bytes = 0x200;
    } else if (flags & 1) {
        g_mx_out_fn = g_mx_conv_404;
        g_mx_frame_bytes = 0x100;
    }
    return 0;
}

/* set up channel idx: select the kernels from the flags (1 u8 mono, 2 u8 stereo, 4 s16 mono,
   8 s16 stereo), create the converter/resampler/mixer state, store volumes. Returns 0.
   NOTE: with none of the four flags the original uses uninitialised registers; not reproduced. */
/* 0x565318 */
int mixer_start_channel(int idx, int flags, int kind, int chans, void *s0, int s1, int s2, int s3,
                        int vol_l, int vol_r, int nframes, int fmt, int gain_flag)
{
    unsigned char *ch = CH(idx);
    int sel = 0;
    void *conv = 0;
    void *rs = 0;
    mx_tbl_fn tblfn;

    if (flags & 4) {
        sel = 8;
        conv = g_mx_kern_dc;
        rs = (fmt > 0x19) ? g_mx_kern_fc : g_mx_kern_ec;
    } else if (flags & 8) {
        sel = 0xc;
        conv = g_mx_kern_e0;
        rs = (fmt > 0x19) ? g_mx_kern_400 : g_mx_kern_f0;
    } else if (flags & 1) {
        sel = 0;
        conv = g_mx_kern_d4;
        rs = (fmt > 0x19) ? g_mx_kern_f4 : g_mx_kern_e4;
    } else if (flags & 2) {
        sel = 4;
        conv = g_mx_kern_d8;
        rs = (fmt > 0x19) ? g_mx_kern_f8 : g_mx_kern_e8;
    }
    if (kind != 0) {
        if (kind == 7) {
            if (flags & 4)
                sel = 0x10;
            else if (flags & 8)
                sel = 0x14;
        } else if (kind == 9) {
            if (flags & 4)
                sel = 0x18;
        }
    }
    if (chans == 1) {
        if (s3 > 0)
            sel += chans;
    } else if (chans == 2) {
        sel += chans;
    } else if (chans == 0) {
        sel += 3;
    }
    tblfn = (mx_tbl_fn)(&g_convert_fn_a)[sel];
    if (tblfn != 0)
        tblfn(idx, ch + 0xc, s0, s1, s2, s3, PSLOT_DATA(ch + 0xda8), PSLOT_DATA(ch + 0xdac));
    if (conv != 0) {
        ((mx_c3p_fn)conv)(ch + 0xd90, PSLOT_DATA(ch + 0xdc0), PSLOT_DATA(ch + 0xdbc));
        ((mx_c3p_fn)conv)(ch + 0xdc4, PSLOT_DATA(ch + 0xde0), PSLOT_DATA(ch + 0xddc));
    }
    if (rs != 0)
        ((mx_c4p_fn)rs)(ch + 0xd64, PSLOT_DATA(ch + 0xdb0), PSLOT_DATA(ch + 0xdb4), PSLOT_DATA(ch + 0xdb8));
    if ((unsigned int)nframes > 0x80000)
        nframes = 0x80000;
    (*(mx_c2_fn *)PSLOT_DATA(ch + 0xdb0))(ch + 0xd64, nframes);
    ch[1] = (unsigned char)vol_l;
    ch[2] = (unsigned char)vol_r;
    ch[4] = (unsigned char)vol_l;
    ch[5] = (unsigned char)vol_r;
    ch[3] = (unsigned char)gain_flag;
    mixer_update_channel_gain(ch);
    (*(mx_c3_fn *)PSLOT_DATA(ch + 0xdbc))(ch + 0xd90, vol_l, vol_r);
    ch[0] = 1;
    return 0;
}

/* run n output frames of volume ramping (1 step per frame) on the channel; returns the number of
   frames processed before the volumes reached their targets */
/* 0x565598 */
int mixer_ramp_channel(void *chp, int n)
{
    unsigned char *ch = chp;
    int done = 0;
    int r;
    char *tmp;

    for (;;) {
        if (ch[1] == ch[4] && ch[2] == ch[5])
            return done;
        if (n == 0)
            return done;
        n--;
        if (ch[1] != ch[4])
            ch[1] += ch[6];
        if (ch[2] != ch[5])
            ch[2] += ch[7];
        (*(mx_c3_fn *)PSLOT_DATA(ch + 0xdbc))(ch + 0xd90, (signed char)ch[1], (signed char)ch[2]);
        r = (*(mx_c2_fn *)PSLOT_DATA(ch + 0xdb4))(ch + 0xd64, 1);
        r = (*(mx_w3_fn *)PSLOT_DATA(ch + 0xda8))(ch + 0xc, r, MX_BUF_B + 0x10);
        if (r <= 0)
            return done;
        tmp = MX_BUF_C;
        (*(mx_c4_fn *)PSLOT_DATA(ch + 0xdb8))(ch + 0xd64, 1, MX_BUF_B + 0x10, &tmp);
        (*(mx_c4_fn *)PSLOT_DATA(ch + 0xdc0))(ch + 0xd90, 1, tmp, MX_BUF_A + ((done << g_mx_stereo) << 2));
        if (g_mx_chan_hook_fn != 0)
            ((mx_w4_fn)g_mx_chan_hook_fn)(ch, 1, tmp, done);
        done++;
    }
}

/* fade the channel out, mark it unused and notify the callback with its index */
/* 0x5656d4 */
int mixer_stop_channel(int idx)
{
    unsigned char *ch = CH(idx);

    mixer_set_channel_volumes(idx, 0, 0);
    mixer_ramp_channel(ch, 0x100);
    ((mx_idle_fn)g_lpc_hook)();
    ch[0] = 0;
    ((mx_cb_fn)g_mx_callback)(idx);
    return 0;
}

/* recompute the averaged gain (+8) and call the channel's gain setter with it.
   The original reads the target volumes (+4/+5) through dword loads at +1/+2 (sar 24). */
/* 0x565724 */
void mixer_update_channel_gain(unsigned char *ch)
{
    signed char g;

    if (ch[3] == 0) {
        ch[8] = 0;
        return;
    }
    ch[8] = (unsigned char)(((signed char)ch[4] + (signed char)ch[5]) >> 1);
    ch[8] = (unsigned char)(((signed char)ch[3] * (signed char)ch[8]) >> 7);
    g = (signed char)ch[8];
    (*(mx_c3_fn *)PSLOT_DATA(ch + 0xddc))(ch + 0xdc4, g, g);
}

/* store the target volumes and the per-frame step directions, then update the gain */
/* 0x565774 */
int mixer_set_channel_volumes(int idx, int left, int right)
{
    unsigned char *ch = CH(idx);

    ch[4] = (unsigned char)left;
    ch[5] = (unsigned char)right;
    if ((signed char)ch[1] < left)
        ch[6] = 1;
    else
        ch[6] = 0xff;
    if ((signed char)ch[2] < right)
        ch[7] = 1;
    else
        ch[7] = 0xff;
    mixer_update_channel_gain(ch);
    return 0;
}

/* mix every active channel for nframes frames into the buffer, then convert to the output */
/* 0x5657c8 */
void mixer_render_block(void *out, int nframes)
{
    int i, done, n, r;
    char *tmp;
    unsigned char *ch;

    for (i = 0; i < MX_NCHAN; i++) {
        ch = CH(i);
        if (ch[0] == 0)
            continue;
        done = mixer_ramp_channel(ch, nframes);
        n = nframes - done;
        if (n == 0)
            break;
        r = (*(mx_c2_fn *)PSLOT_DATA(ch + 0xdb4))(ch + 0xd64, n);
        r = (*(mx_w3_fn *)PSLOT_DATA(ch + 0xda8))(ch + 0xc, r, MX_BUF_B + 0x10);
        if (r < 0)
            mixer_stop_channel(i);
        if (r <= 0)
            continue;
        tmp = MX_BUF_C;
        (*(mx_c4_fn *)PSLOT_DATA(ch + 0xdb8))(ch + 0xd64, n, MX_BUF_B + 0x10, &tmp);
        (*(mx_c4_fn *)PSLOT_DATA(ch + 0xdc0))(ch + 0xd90, n, tmp, MX_BUF_A + ((done << g_mx_stereo) << 2));
        if (g_mx_chan_hook_fn != 0)
            ((mx_w4_fn)g_mx_chan_hook_fn)(ch, n, tmp, done);
    }
    if (g_mx_pre_out_fn != 0)
        ((mx_out_pre_fn)g_mx_pre_out_fn)(nframes, MX_BUF_A);
    ((mx_out_fn)g_mx_out_fn)(nframes, MX_BUF_A, out);
    ((mx_clear_fn)g_mx_clear_fn)(MX_BUF_A, nframes * 2);
}

/* render nframes frames in blocks of at most 256 */
/* 0x565934 */
void mixer_render(void *out, int nframes)
{
    while (nframes > 0) {
        mixer_render_block(out, nframes > 0x100 ? 0x100 : nframes);
        nframes -= 0x100;
        out = (char *)out + g_mx_frame_bytes;
    }
}

/* spec R06 T05: g_lpc_hook when there is no filter (0x565010, was assembly): a single ret */
/* 0x565010 */
void mixer_lpc_nop(void)
{
}
