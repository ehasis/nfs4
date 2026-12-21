/* seg558: PCM source open wrapper (pcmsrc_open_loop_f32_8m). */
#include "nfs4.h"

/* thin wrapper over the init function with fixed format constants; the unused parameters keep the
   stack layout of the common open_* call signature */
/* 0x582e70 */
int pcmsrc_open_loop_f32_8m(int unused, int *src, void *base, int ecx_unused, int loop_start, int end, void **read_fn, void **getpos_fn)
{
    *getpos_fn = NULL;
    return pcmsrc_init_loop_f32(src, base, loop_start, end, 0, 0, read_fn);
}
