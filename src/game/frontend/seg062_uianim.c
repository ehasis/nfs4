/* seg062: frontend UI animation state (uianim_*): frame counter, pause/rate, update and draw. */
#include "nfs4.h"
#include <stdio.h>



/* item layout (inferred): +8 flags dword (bit0, bit7 in byte +8; bits 4..7 in byte +0xb),
   +0xc x (short), +0xe y (short), +0x58 frame count, +0x5c base name, +0x64 subdir name,
   +0x74 current frame, +0x78 rate (float, frames per second) */

/* clear flags 0x80000080 and rewind to frame 0 */
/* 0x46f710 */
void uianim_reset(void *item)
{
    *(unsigned int *)(item + 8) &= 0x7fffff7f;
    *(int *)(item + 0x74) = 0;
}

/* pause: set bit 0x80 of byte +0xb */
/* 0x46f740 */
void uianim_pause(void *item)
{
    *(unsigned char *)(item + 0xb) |= 0x80;
}

/* resume: clear bit 0x80 of byte +0xb */
/* 0x46f760 */
void uianim_resume(void *item)
{
    *(unsigned char *)(item + 0xb) &= 0x7f;
}

/* store the playback rate */
/* 0x46f780 */
void uianim_set_rate(void *item, float rate)
{
    *(float *)(item + 0x78) = rate;
}

/* draw the current frame image ("<name><frame padded to 4-len(name)>") at the item position */
/* 0x46f7a0 */
int uianim_draw(void *item)
{
    char name[16];
    char path[260];
    int alpha, slot;
    void *saved;

    if (*(int *)(item + 0x58) != 0) {
        alpha = 0xff;
        if (*(unsigned char *)(item + 0xb) & 0x08)
            alpha = 0x40;
        saved = g_cached_qfs;
        sprintf(name, &DAT_005941a3, (char *)(item + 0x5c),
                4 - (int)strlen((char *)(item + 0x5c)), *(int *)(item + 0x74));
        if (*(char *)(item + 0x64) != '\0') {
            sprintf(path, &DAT_005941aa, main_get_dir_string(0xb), (char *)(item + 0x64));
            g_cached_qfs = menu_load_cached_file(path);
        }
        slot = (short)thrashed_find_or_load_image(name);
        if (slot > 0)
            thrashed_draw_image_tinted(slot, *(short *)(item + 0xc), *(short *)(item + 0xe),
                                (unsigned int)alpha << 24 | 0xffffff);
        g_cached_qfs = saved;
    }
    return 0;
}

/* 0x46f8c0 */
int uianim_nop_ret0_a(void)
{
    return 0;
}

/* 0x46f900 */
int uianim_nop_ret0_b(void)
{
    return 0;
}

/* rewind to frame 0 */
/* 0x46f910 */
void *uianim_rewind(void *item)
{
    *(int *)(item + 0x74) = 0;
    return item;
}

/* set bit 0 of byte +8 */
/* 0x46f940 */
void uianim_set_flag1(void *item)
{
    *(unsigned char *)(item + 8) |= 0x01;
}

/* advance by dt seconds at the item's rate; wrap/loop/stop according to flags */
/* 0x46f960 */
int uianim_update(void *item, int unused, float *dt)
{
    int old;

    (void)unused;
    if (!(*(unsigned char *)(item + 0xb) & 0x80) && *(int *)(item + 0x58) != 0) {
        old = *(int *)(item + 0x74);
        while (*dt > 1.0f / *(float *)(item + 0x78)) {
            (*(int *)(item + 0x74))++;
            *dt = *dt - 1.0f / *(float *)(item + 0x78);
        }
        *(int *)(item + 0x74) = *(int *)(item + 0x74) % *(int *)(item + 0x58);
        if (old > *(int *)(item + 0x74) ||
            (*(int *)(item + 0x58) - 1 == old && old != *(int *)(item + 0x74))) {
            if (*(unsigned char *)(item + 0xb) & 0x40) {
                if (*(unsigned char *)(item + 0xb) & 0x20)
                    *(int *)(item + 0x74) = *(int *)(item + 0x58) - 1;
                else
                    *(int *)(item + 0x74) = 0;
                if (*(unsigned char *)(item + 0xb) & 0x10)
                    *(unsigned char *)(item + 8) |= 0x80;
            }
        }
    }
    return 0;
}

/* 0x46fa60 */
int uianim_ret_arg_a(int a)
{
    return a;
}

/* 0x46fa80 */
int uianim_ret_arg_b(int a)
{
    return a;
}

/* 0x46faa0 */
int uianim_nop_ret0_c(void)
{
    return 0;
}
