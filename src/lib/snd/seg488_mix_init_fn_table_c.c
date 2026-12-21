/* seg488: sound mixer, third function table (3 pointers at 0x9f03c4/cc/d0). */
#include "nfs4.h"


/* 0x57c560 */
int mix_init_fn_table_c(void)
{
    if (g_mmx_flag != 0) {
        (&g_fn_c)[0] = (uintptr_t)lpc_init_mem_s16;
        (&g_fn_c)[2] = (uintptr_t)lpc_init_cb_s16;
        (&g_fn_c)[3] = (uintptr_t)lpc_init_queue_s16;
    } else {
        (&g_fn_c)[0] = (uintptr_t)lpc_init_mem_f32;
        (&g_fn_c)[2] = (uintptr_t)lpc_init_cb_f32;
        (&g_fn_c)[3] = (uintptr_t)lpc_init_queue_f32;
    }
    return 0;
}
