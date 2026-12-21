/* seg028: sector visibility helper (sectvis_*). */
#include "nfs4.h"


/* 1 when sectors a and b are within 2 of each other, or (ring-wise) 2 or more apart from wrapping
   (distance > count-2); otherwise whether the world says they are adjacent */
/* 0x4390d0 */
int sectvis_is_near_or_linked(int a, int b)
{
    int d = a - b;

    if (d <= 0)
        d = -d;
    if (d >= 3 && g_max_sector - 2 >= d && bworldsm_sectors_adjacent(a, b) == 0)
        return 0;
    return 1;
}
