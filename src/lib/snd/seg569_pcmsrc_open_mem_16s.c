/* seg569: PCM source open wrapper (pcmsrc_open_mem_16s). */
#include "nfs4.h"

/* thin wrapper over the init function with fixed format constants; the unused parameters keep the
   stack layout of the common open_* call signature */
/* 0x583000 */
int pcmsrc_open_mem_16s(int unused, int *src, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    return pcmsrc_init_mem(src, base, arg, 4, read_fn, getpos_fn);
}
