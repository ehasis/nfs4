/* seg487: sound mixer, shift tables and the mix kernel function table (8 pointers at 0x9f03a4). */
#include "nfs4.h"


/* tbl[sh][j] = (signed 16-bit value j/16 of the range) >> sh, as float */
/* 0x57c3f0 */
void mix_init_shift_float_table(void)
{
    int sh, j, v;

    for (sh = 0; sh < 13; sh++) {
        for (j = 0; j < 16; j++) {
            v = ((int)(j * 0x10000000u) >> 16) >> sh;
            (&g_shift_float_tbl)[sh * 16 + j] = (float)v;
        }
    }
}

/* same values as integers, shifted left by 8 */
/* 0x57c43c */
void mix_init_shift_int_table(void)
{
    int sh, j, v;

    for (sh = 0; sh < 13; sh++) {
        for (j = 0; j < 16; j++) {
            v = ((int)(j * 0x10000000u) >> 16) >> sh;
            (&g_shift_int_tbl)[sh * 16 + j] = v << 8;
        }
    }
}

/* builds the shift table of the active path and fills the mix kernel table */
/* 0x57c480 */
int mix_init_mix_fn_table(void)
{
    static void *const set_nz[8] = { (void *)adpcm_s16m_open_mem, (void *)adpcm_s16m_open_loop, (void *)adpcm_s16m_open_cb, (void *)adpcm_s16m_open_queue, (void *)adpcm_s16s_open_mem, (void *)adpcm_s16s_open_loop, (void *)adpcm_s16s_open_cb, (void *)adpcm_s16s_open_queue };
    static void *const set_z[8]  = { (void *)adpcm_f32m_open_mem, (void *)adpcm_f32m_open_loop, (void *)adpcm_f32m_open_cb, (void *)adpcm_f32m_open_queue, (void *)adpcm_f32s_open_mem, (void *)adpcm_f32s_open_loop, (void *)adpcm_f32s_open_cb, (void *)adpcm_f32s_open_queue };
    void *const *set;
    int i;

    mix_init_shift_float_table();
    if (g_mmx_flag != 0) {
        mix_init_shift_int_table();
        set = set_nz;
    } else {
        set = set_z;
    }
    for (i = 0; i < 8; i++)
        ((void **)&g_mix_fn)[i] = set[i];
    return 0;
}
