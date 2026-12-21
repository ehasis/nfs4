/* seg075: frontend transition effect (fefx_*, "frontend\FeFx.c"): tiled wipe between screens. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

void gfx_fill_clip_rect(int);
#define fill_surface(c) ((void (*)(unsigned int))(uintptr_t)gfx_fill_clip_rect)(c)   /* FUN_00551990 */

/* reset progress and timer, create the 64x64 texture from FSH entry "gl14" */
/* 0x487110 */
void fefx_transition_init(void)
{
    unsigned int *image;

    DAT_007274e0 = 0;
    DAT_007274e8 = g_ticks;
    image = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, (int *)&DAT_00596478));
    thrashed_create_texture_from_image(&DAT_007274ec, image, 0x40, 7);
}

/* 1 when the transition has finished */
/* 0x487160 */
int fefx_transition_done(void)
{
    if (DAT_007274e0 >= 800)
        return 1;
    return 0;
}

/* advance the transition and draw one frame into the widget's atlas image */
/* 0x487180 */
void fefx_transition_draw(void *widget)
{
    char buf[0x120];
    int now, step, tiles, i, idx;
    unsigned int *surf;
    unsigned int *img;
    char *name;

    now = g_ticks;
    if (DAT_007274e0 == 0)
        tile_x = -1;
    if (DAT_007274e0 < 800) {
        step = (now - DAT_007274dc) * 6;
        if (step < 2)
            step = 2;
        if (step > 15)
            step = 15;
        DAT_007274dc = now;
        DAT_007274e0 += step;
        if (DAT_007274e0 > 800)
            DAT_007274e0 = 800;
    }
    if (DAT_007274e8 + 15 < now || *(short *)((char *)widget + 0x60) == 0) {
        while (DAT_007274e8 + 15 < now)
            DAT_007274e8 += 15;
        DAT_007274e4++;
        if (DAT_007274e4 > 3)
            DAT_007274e4 = 0;
        surf = surf_alloc(0xa0, 0xa0, 0x10, 0x10);
        if (surf == NULL) {
            if (strrchr(&DAT_0059647d, 0x5c) != NULL)
                name = strrchr(&DAT_00596493, 0x5c) + 1;
            else
                name = &DAT_005964a9;
            fatal_error(&DAT_005964bf, 0x1e, name, 0x5e);
        }
        sprintf(buf, "glb%d", DAT_007274e4);
        img = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, (int *)buf));
        gfx_set_surface(surf);
        fill_surface(0xff000000);
        gfx_draw_sprite(img, -5, 0);
        if (DAT_007274e0 < 400)
            tiles = (DAT_007274e0 * 15) / 400;
        else
            tiles = 14;
        for (i = 0; i < tiles; i++) {
            if (i < 7)
                idx = 7 - i;
            else
                idx = i + 1;
            sprintf(buf, "rg%02d", idx);
            img = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, (int *)buf));
            gfx_draw_sprite_keyed(img, (&sprite_x)[idx], (&sprite_y)[idx]);
        }
        gfx_reset_surface();
        *(short *)((char *)widget + 0x60) = (short)thrashed_load_image_into_atlas(*(unsigned int **)PSLOT(SoftSurf, surf, 0x20), *(short *)((char *)widget + 0x60));
        surf_free(surf);
    }
    thrashed_draw_image(*(short *)((char *)widget + 0x60), 0, 0);
    if (DAT_007274e0 > 400 && DAT_007274e0 < 800) {
        DAT_005b7734 = ((DAT_007274e0 - 400) * 14) / 400;
        if (DAT_005b7734 < 7)
            DAT_005b7734 = 7 - DAT_005b7734;
        else
            DAT_005b7734 = DAT_005b7734 + 1;
        if (DAT_005b7734 != 8 && DAT_005b7734 != 9) {
            if (DAT_005b7734 != tile_x) {
                sprintf(buf, "gl%02d", DAT_005b7734);
                img = (unsigned int *)(fsh_find_entry_by_tag(g_cached_qfs, (int *)buf));
                thrashed_update_texture_from_image(DAT_007274ec, img, 0x40, 7);
            }
            render_setstate(1, DAT_007274ec);
            thrashed_draw_texture_rect(DAT_007274ec, (&tile_x)[DAT_005b7734], (&tile_y)[DAT_005b7734], 0x40, 0x40, 0xffffffff);
        }
        tile_x = DAT_005b7734;
    }
}
