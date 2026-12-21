/* seg486: sound mixer, converter function table B (8 pointers at 0x9f0384). */
#include "nfs4.h"


/* fills the table with one of two sets of kernels (original addresses), depending on 0x5c3958 */
/* 0x57c320 */
int mix_init_convert_fn_table_b(void)
{
    static void *const set_nz[8] = { (void *)pcmsrc_open_mem_16m, (void *)pcmsrc_open_loop_16m, (void *)pcmsrc_open_cb_16m, (void *)pcmsrc_open_queue_16m, (void *)pcmsrc_open_mem_16s, (void *)pcmsrc_open_loop_16s, (void *)pcmsrc_open_cb_16s, (void *)pcmsrc_open_queue_16s };
    static void *const set_z[8]  = { (void *)pcmsrc_open_mem_f32_8s, (void *)pcmsrc_open_loop_f32_8s, (void *)pcmsrc_open_cb_f32_8s, (void *)pcmsrc_open_queue_f32_8s, (void *)pcmsrc_open_mem_f32_16s, (void *)pcmsrc_open_loop_f32_16s, (void *)pcmsrc_open_cb_f32_16s, (void *)pcmsrc_open_queue_f32_16s };
    void *const *set;
    int i;

    set = g_mmx_flag != 0 ? set_nz : set_z;
    for (i = 0; i < 8; i++)
        ((void **)&g_convert_fn_b)[i] = set[i];
    return 0;
}
