/* seg156: race load stage (loadstg_*): runs the load steps of a race, polling for abort after each. */
#include "nfs4.h"


/* returns 1 if the load was aborted */
/* 0x520f20 */
int loadstg_run_race_load_stage(void)
{
    if (g_net == 0 && g_conntype > 1 && g_net_abort != 0) {
        g_load_abort = 1;
        return 1;
    }
    audio_free_stream_buffer();
    main_poll_load_abort();
    audio_create_stream_wrapper(100);
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    racesnd_load_race_banks();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    sim_init_race();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    rframe_reset_texture_state();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    invcmap_free_global();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    tick_start_timer();
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    if (g_conntype > 1)
        netsetup_draw_waiting_text();
    inpsync_init_session(0, 0, 0);     /* the original passes no arguments (names.tsv lists phantom a, b, c) */
    main_poll_load_abort();
    if (g_load_abort != 0) return 1;
    return 0;
}
