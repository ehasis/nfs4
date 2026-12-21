/* seg384: mixer reverb (comb filter delay lines). */
#include "nfs4.h"

/* one of the 4 delay lines k: write and read pointers one float ahead (wrapping from the end of the line to its
   start), y = in + state; the line gets y, the state gets (what was read) * gain, and the result is (what is read
   now, after the write) - y * gain */
static double rv_line(int k, double in)
{
    float *volatile *wp = (float *volatile *)&g_dl_ptr_a;
    float *volatile *rp = (float *volatile *)&g_dl_ptr_b;
    float *const *beg = (float *const *)&g_dl_ptr_c;
    float *const *end = (float *const *)&g_dl_ptr_e;
    volatile float *state = (volatile float *)&g_dl_zero;
    volatile float *gain = (volatile float *)&DAT_005c7ba0;
    volatile float *p = wp[k] + 1;
    volatile float *q = rp[k] + 1;
    CC_F32 double y, qg;

    if (p >= end[k])
        p = beg[k];
    if (q >= end[k])
        q = beg[k];
    y = in + state[k];
    qg = (double)*q * gain[k];
    wp[k] = (float *)p;
    rp[k] = (float *)q;
    *p = (float)y;
    state[k] = (float)qg;
    return *q - y * gain[k];
}

/* reverb of n samples of buf in place (one at least, as the original): two delay lines, a one-pole filter (state
   0x5c7b74, coefficients 0x5c7b84/0x5c7b94), two more lines, another filter (0x5c7b7c, 0x5c7b8c/0x5c7b9c). Bit for
   bit as the x87 original (precision control 53 bits): values between the steps stay doubles, the line samples,
   states and the output are floats. spec R06 T08: it was assembly (seg384.asm) */
/* 0x567f40 */
void __cdecl mixer_reverb_process(int n, float *buf)
{
    volatile float *f = (volatile float *)&DAT_005c7b74;   /* f[0], f[2]: filter states; f[4..10]: coefficients */
    CC_F32 double y;

    do {
        y = rv_line(0, *buf);
        y = rv_line(1, y);
        y = (double)f[0] * f[4] + y * f[8];
        f[0] = (float)y;
        y = rv_line(2, y);
        y = rv_line(3, y);
        y = (double)f[2] * f[6] + y * f[10];
        f[2] = (float)y;
        *buf++ = (float)y;
    } while (--n > 0);
}
