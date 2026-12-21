/* seg282: surface release (surf_free). Library module of the platform layer. */
#include "nfs4.h"

/* pointer slot of the surface (SoftSurf: +0x2c, +0x30 row tables, +0x34 ddraw surface), by PSLOT (spec R09b) */
#define SURF_PTR(s, off) (*(int **)PSLOT(SoftSurf, s, off))

/* Releases the ddraw surface (field 0xd) and the two row tables (fields 0xb, 0xc), marks the header
   "kNIW" and frees it. */
/* 0x551e40 */
void surf_free(unsigned int *surf)
{
    if (SURF_PTR(surf, 0x34) != NULL)
        ddraw_release_surface((int *)&g_com_obj, SURF_PTR(surf, 0x34));
    if (SURF_PTR(surf, 0x2c) != NULL)
        rowtbl_release(SURF_PTR(surf, 0x2c));
    if (SURF_PTR(surf, 0x30) != NULL)
        rowtbl_release(SURF_PTR(surf, 0x30));
    surf[0] = 0x57494e6b;
    mem_free(surf);
}
