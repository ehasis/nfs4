/* seg567: PCM source open wrapper (pcmsrc_open_cb_16m). */
#include "nfs4.h"

/* thin wrapper over the init function with fixed format constants; the unused parameters keep the
   stack layout of the common open_* call signature */
/* 0x582fc0 */
int pcmsrc_open_cb_16m(int unused, int *src, int ebx_unused, int ecx_unused, int a1, int a2, void **read_fn, void **getpos_fn)
{
    *getpos_fn = NULL;
    return pcmsrc_init_cb(src, 2, read_fn);
}
