/* seg317: video backend hook table: install / clear the five function pointers that redirect vid_shutdown,
   vid_set_mode and the surface update to the alternative (THRASH) backend. */
#include "nfs4.h"


/* point the hooks at the backend routines (original addresses) */
/* 0x55a9f0 */
int vid_install_backend_hooks(void)
{
    g_hook_shutdown = (uintptr_t)screen_shutdown_display;
    g_hook_update = (uintptr_t)screen_release_surface;
    g_hook_5c6868 = (uintptr_t)screen_unlock_and_flip;
    g_hook_5c686c = (uintptr_t)screen_init_surface_from_window;
    g_hook_set_mode = (uintptr_t)screen_set_display_mode;
    return 1;
}

/* remove all hooks */
/* 0x55aa40 */
void vid_clear_backend_hooks(void)
{
    g_hook_shutdown = 0;
    g_hook_update = 0;
    g_hook_5c6868 = 0;
    g_hook_5c686c = 0;
    g_hook_set_mode = 0;
}
