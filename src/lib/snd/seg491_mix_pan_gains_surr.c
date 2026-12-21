/* seg491: sound mixer, surround pan gains. */
#include "nfs4.h"

/* Left/right gains for a pan angle (snd_pan_to_volumes), then the signs of the gains are chosen
   from the signs/magnitudes of the two extra values 'a' and 'b' and from the angle quadrant
   (surround: one of the channels is phase inverted). */
/* 0x57c7f0 */
void mix_calc_pan_gains_surround(int angle, int vol, int *left, int *right, int a, int b)
{
    int quad, side, flip, aa, bb;

    snd_pan_to_volumes(angle, vol, (unsigned int *)left, (unsigned int *)right);

    /* quad: 1/2 when a and b have the same sign, 3/4 when the signs differ */
    if (a >= 0 && b >= 0) {
        quad = b <= a ? 1 : 2;
    } else if (a < 0 && b < 0) {
        quad = b <= a ? 2 : 1;
    } else {
        aa = a <= 0 ? -a : a;
        bb = b <= 0 ? -b : b;
        quad = aa <= bb ? 3 : 4;
    }

    flip = 0;
    if (angle >= 0x4000 && angle < 0xc000) {
        side = *left >= *right ? 4 : 3;
        if (quad <= 2) {
            flip = 2;
            if (side == 3 && quad == 2)
                flip = 1;
        }
    } else {
        side = *left >= *right ? 1 : 2;
        if (quad >= 3) {
            flip = 2;
            if (side == 2 && quad == 3)
                flip = 1;
        }
    }

    if (a < 0)
        *left = -*left;
    if (b < 0)
        *right = -*right;
    if (flip == 1)
        *left = -*left;
    else if (flip == 2)
        *right = -*right;
}
