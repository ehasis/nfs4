/* seg561: PCM source open wrapper (pcmsrc_open_mem_f32_16m). */
#include "nfs4.h"

/* thin wrapper over the init function with fixed format constants; the unused parameters keep the
   stack layout of the common open_* call signature */
/* 0x582ee0 */
int pcmsrc_open_mem_f32_16m(int unused, int *src, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    return pcmsrc_init_mem_f32(src, base, arg, 0, 1, read_fn, getpos_fn);
}
