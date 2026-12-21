/* seg176: final load stage (loadstg2_*): QFS0 + track + render module unload, with progress bar updates. */
#include "nfs4.h"


/* returns 1 if the load was aborted */
/* 0x539cf0 */
int loadstg2_run_final_load_stage(void)
{
    loadscr_draw_progress_bar(g_p0 + g_p1 + g_p2 + g_p3 + g_p4 * g_k0);
    world_load_qfs0();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    loadscr_draw_progress_bar(g_p0 + g_p1 + g_p2 + g_p3 + g_p4 * g_k1);
    world_load_track();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    loadscr_draw_progress_bar(g_p0 + g_p1 + g_p2 + g_p3 + g_p4 * g_k2);
    rframe_unload_modules_a();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    loadscr_draw_progress_bar(g_p0 + g_p1 + g_p2 + g_p3 + g_p4 * g_k3);
    return 0;
}
