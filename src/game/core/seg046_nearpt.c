/* seg046: nearest-point lookup over a fixed table of 0x17b (x,y,z,value) entries (nearpt_*). */
#include "nfs4.h"

#define NEARPT_COUNT 0x17b
/* table at 0x5b099c: 16-byte entries {int x, y, z, value} */

/* squared distance between two integer points */
/* 0x45e3a0 */
int nearpt_dist_sq(int x1, int y1, int z1, int x2, int y2, int z2)
{
    int dx = x1 - x2;
    int dy = y1 - y2;
    int dz = z1 - z2;

    return dx * dx + dy * dy + dz * dz;
}

/* value of the table entry closest to (x,y,z); stops early on an exact hit */
/* 0x45e400 */
int nearpt_find_nearest_value(int x, int y, int z)
{
    int best_idx = 0;
    int best, d, i;

    best = nearpt_dist_sq(x, y, z, (&g_nearpt)[0], (&g_nearpt)[1], (&g_nearpt)[2]);
    for (i = 1; i < NEARPT_COUNT; i++) {
        d = nearpt_dist_sq(x, y, z, (&g_nearpt)[i * 4], (&g_nearpt)[i * 4 + 1], (&g_nearpt)[i * 4 + 2]);
        if (d < best) {
            best = d;
            best_idx = i;
            if (d == 0)
                i = NEARPT_COUNT;
        }
    }
    return (&g_nearpt)[best_idx * 4 + 3];
}
