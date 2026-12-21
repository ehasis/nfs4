/* seg246: random float in [0,1) from the game's rand_step. */
#include "nfs4.h"

/* (rand_step() & 0xffff) * const at 0x5aa0f4 (1/65536); EAX/EDX are preserved by the callee, no params */
/* 0x54b9b0 */
float rand_step_keep_arg(void)
{
    return (float)(rand_step() & 0xffff) * DAT_005aa0f4;
}
