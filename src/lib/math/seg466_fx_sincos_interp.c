/* seg466: platform library, fixed-point sine+cosine pair with linear interpolation. */
#include "nfs4.h"

/* sin and cc_cos (16.16) of a 16-bit angle: quadrant table value of angle>>6, then a linear correction by
   the low 6 bits (pi/2 per 64 steps) */
/* 0x579da0 */
void fx_sincos_interp(unsigned int angle14, int *sin_out, int *cos_out)
{
    int s, c;
    int frac = ((int)(angle14 & 0x3f) * 0x6487e) >> 9;

    fx_sincos_quadrant((unsigned int)((int)angle14 >> 6), &s, &c);
    *sin_out = s + (((c >> 2) * frac) >> 21);
    *cos_out = c - (((s >> 2) * frac) >> 21);
}
