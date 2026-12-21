/* seg231: platform stub inside the C runtime area. */
#include "nfs4.h"

/* returns 0 (the original is padded with nops after xor eax,eax) */
/* 0x54ab60 */
int plat_return_zero(void)
{
    return 0;
}
