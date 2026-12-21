/* seg493: sound mixer, delay lines (reverb) setup. */
#include "nfs4.h"


/* smallest prime >= (int)(n * f) */
/* 0x57c9f0 */
int mix_next_prime(int n, float f)
{
    int p, d;

    p = (int)(n * f);
    for (;;) {
        for (d = 2; d <= p; d++) {
            if (p % d == 0)
                break;
        }
        if (d == p)
            return p;
        p++;
    }
}

/* Clears the delay buffer and lays out four delay lines one after another; the length of line i
   is the next prime >= rate * 0.1 * k^i (k = 0x5ab474), in dwords. Also fills 1 - gain[i]. */
/* 0x57ca4c */
int mix_init_delay_lines(int rate)
{
    char *base, *end;
    CC_F32 float f;
    int i, n;

    f = 0.1f;
    for (i = 0; i < 0x2bc0; i++)
        (&g_dl_buffer)[i] = 0;
    base = (char *)&g_dl_buffer;
    /* g_dl_ptr_a..e: tables of 4 pointers into g_dl_buffer (pointer slots, R09a) */
    for (i = 0; i < 4; i++) {
        ((char **)&g_dl_ptr_d)[i] = base;
        n = mix_next_prime(rate, f);
        (&g_dl_gain_inv)[i] = 1.0f - (&g_dl_gain)[i];
        ((char **)&g_dl_ptr_b)[i] = base;
        ((char **)&g_dl_ptr_c)[i] = base;
        end = base + n * 4 - 4;
        base = base + n * 4;
        ((char **)&g_dl_ptr_e)[i] = end;
        ((char **)&g_dl_ptr_a)[i] = end;
        (&g_dl_zero)[i] = 0;
        f = f * DAT_005ab474;
    }
    return 0;
}
