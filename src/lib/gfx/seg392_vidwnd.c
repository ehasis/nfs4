/* seg392: video window (surface descriptor) state save/restore. */
#include "nfs4.h"
#include <string.h>


/* copy both descriptors (0x38 bytes each; SoftSurf, with their pointers on x86-64) to buf and buf+0x38 */
/* 0x568ff0 */
void vidwnd_save_state(unsigned int *buf)
{
    PCOPY(SoftSurf, buf, (&g_vidwnd_main));
    PCOPY(SoftSurf, (char *)buf + PSIZE(SoftSurf), (&g_vidwnd_static_a));
}

/* gfx_set_surface(buf) with the flag 0x5c39b0 cleared meanwhile, then buf+0x38 copied to the static descriptor */
/* 0x569020 */
void vidwnd_restore_state(unsigned int *buf)
{
    unsigned int saved = g_quiet_flag;

    g_quiet_flag = 0;
    gfx_set_surface(buf);
    g_quiet_flag = saved;
    PCOPY(SoftSurf, (&g_vidwnd_static_a), (char *)buf + PSIZE(SoftSurf));
}
