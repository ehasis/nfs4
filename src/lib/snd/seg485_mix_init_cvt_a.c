/* seg485: sound mixer, converter function table A (8 pointers at 0x9f0364). */
#include "nfs4.h"


/* fills the table with one of two sets of kernels (original addresses), depending on 0x5c3958 */
/* 0x57c240 */
int mix_init_convert_fn_table_a(void)
{
    static void *const set_nz[8] = { (void *)pcmsrc_open_mem_8m, (void *)pcmsrc_open_loop_8m, (void *)pcmsrc_open_cb_8m, (void *)pcmsrc_open_queue_8m, (void *)pcmsrc_open_mem_8s, (void *)pcmsrc_open_loop_8s, (void *)pcmsrc_open_cb_8s, (void *)pcmsrc_open_queue_8s };
    static void *const set_z[8]  = { (void *)pcmsrc_open_mem_f32_8m, (void *)pcmsrc_open_loop_f32_8m, (void *)pcmsrc_open_cb_f32_8m, (void *)pcmsrc_open_queue_f32_8m, (void *)pcmsrc_open_mem_f32_16m, (void *)pcmsrc_open_loop_f32_16m, (void *)pcmsrc_open_cb_f32_16m, (void *)pcmsrc_open_queue_f32_16m };
    void *const *set;
    int i;

    mix_init_s8_to_float_table();
    set = g_mmx_flag != 0 ? set_nz : set_z;
    for (i = 0; i < 8; i++)
        ((void **)&g_convert_fn_a)[i] = set[i];
    return 0;
}
