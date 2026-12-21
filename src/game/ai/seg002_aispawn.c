/* seg002: AI spawn gate (aispawn_*). */
#include "nfs4.h"

/* empty callbacks (registered in the init callback list / level reset) */
/* 0x4012e0 */
void aispawn_noop_a(void)
{
}

/* 0x4012f0 */
void aispawn_noop_b(void)
{
}

/* per-car spawn gate: state word car[0x16e] (0/1/2) and flag word car[0x16a] bit 0 (offsets +0x5b8 / +0x5a8).
   Returns 1 when the car should run this frame. */
/* 0x401300 */
int aispawn_gate_update(unsigned int *car)
{
    unsigned int state = car[0x16e];

    if (state == 2) {
        if ((car[0x16a] & 1) == 0) {
            car[0x16e] = 1;
            return 1;
        }
        return 0;
    }
    if (state > 2)
        car[0x16e] = 1;
    else if (state == 0)
        car[0x16e] = 1;
    if ((car[0x16a] & 1) != 0) {
        car[0x16e] = 2;
        return 0;
    }
    return cblist_skip_this_frame(8, car[0]) == 0;
}
