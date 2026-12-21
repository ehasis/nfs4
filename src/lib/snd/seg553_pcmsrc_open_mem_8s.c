/* seg553: PCM source open wrapper (pcmsrc_open_mem_8s). */
#include "nfs4.h"

/* thin wrapper over the init function with fixed format constants; the unused parameters keep the
   stack layout of the common open_* call signature */
/* 0x582dc0 */
int pcmsrc_open_mem_8s(int unused, int *src, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    return pcmsrc_init_mem(src, base, arg, 2, read_fn, getpos_fn);
}
