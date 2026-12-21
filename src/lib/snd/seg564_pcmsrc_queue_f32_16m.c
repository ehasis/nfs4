/* seg564: PCM source open wrapper (pcmsrc_open_queue_f32_16m). */
#include "nfs4.h"

/* thin wrapper over the init function with fixed format constants; the unused parameters keep the
   stack layout of the common open_* call signature */
/* 0x582f50 */
int pcmsrc_open_queue_f32_16m(unsigned int stream_id, int *src, int ebx_unused, int ecx_unused, int a1, int a2, void **read_fn, void **getpos_fn)
{
    *getpos_fn = NULL;
    return pcmsrc_init_queue_f32(stream_id, src, 0, 1, read_fn);
}
