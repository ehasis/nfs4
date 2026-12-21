/* seg374: sound engine encoded-size helper. */
#include "nfs4.h"

/* frames * channels scaled by the codec factor selected by fmt[1] & 0xfffc (0xc: 0x88/256,
   0x10: 0x33/256, 8: 1, 0: 0x200/256). For any other kind the original multiplies by whatever EDX
   held on entry (EDX is pushed and restored, so it is not a parameter); we use 0 there. */
/* 0x5665d0 */
int sndeng_calc_encoded_size(unsigned short *fmt)
{
    int dflt = 0;       /* unknown kinds: the original uses the caller's stale EDX (not reproducible) */
    int units;
    unsigned int kind;

    units = fmt[0] * (fmt[1] & 3);
    kind = fmt[1] & 0xfffc;
    if (kind == 0xc) {
        dflt = 0x88;
    } else if (kind == 0x10) {
        dflt = 0x33;
    } else if (kind == 8) {
        dflt = 0x100;
    } else if (kind == 0) {
        dflt = 0x200;
    }
    return (units * dflt) >> 8;
}
