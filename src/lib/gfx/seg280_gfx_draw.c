/* seg280: 24bpp copy forwarders and plain sprite blits (gfx_copy_rgb_*, gfx_draw_sprite*). Platform library. */
#include "nfs4.h"

#define g_blitter_tbl(i)  (*(unsigned int * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005c4420) + (i) * 4))


/* 24bpp pixel copy: n pixels = n*3 bytes through the swapped-argument bcopy entry 0x5649f0 */
/* 0x5519e0 */
void gfx_copy_rgb_a(void *dst, void *src, int n)
{
    bcopy_copy_dword_swapped(dst, src, n * 3);
}

/* same, through rt_copy_aligned_forward (called with the registers as received) */
/* 0x551a30 */
void gfx_copy_rgb_b(void *dst, void *src, int n)
{
    rt_copy_aligned_forward(dst, src, n * 3);
}

/* same, through the x87 variant */
/* 0x551a80 */
void gfx_copy_rgb_c(void *dst, void *src, int n)
{
    bcopy_copy_fpu_swapped(dst, src, n * 3);
}

/* same, through the MMX variant */
/* 0x551ad0 */
void gfx_copy_rgb_d(void *dst, void *src, int n)
{
    bcopy_copy_mmx_swapped(dst, src, n * 3);
}

/* Blits an image at (x,y) with the blitter set picked on first use (1, or 3 = MMX when the MMX
   flag is set); emms after an MMX blit. */
/* 0x551b00 */
void gfx_draw_sprite(unsigned int *img, int x, int y)
{
    if (g_blitter_idx < 0) {
        if (g_mmx_flag == 0)
            g_blitter_idx = 1;
        else
            g_blitter_idx = 3;
    }
    img_blit_rows(img, x, y, g_blitter_tbl(g_blitter_idx));
    if (g_blitter_idx != 3)
        return;
    cc_emms();
}

/* draw at the position stored in the image: sign-extended 12-bit fields of img[3] */
/* 0x551b50 */
void gfx_draw_sprite_at_origin(unsigned int *img)
{
    gfx_draw_sprite(img, (int)(img[3] << 20) >> 20, (int)(img[3] << 4) >> 20);
}

/* draw with the hotspot (shorts at img+8 and img+0xa) subtracted */
/* 0x551b70 */
void gfx_draw_sprite_hot(unsigned int *img, int x, int y)
{
    gfx_draw_sprite(img, x - *(short *)((char *)img + 8), y - *(short *)((char *)img + 0xa));
}

/* duplicate of gfx_draw_sprite_at_origin */
/* 0x551b90 */
void gfx_draw_sprite_at_origin_b(unsigned int *img)
{
    gfx_draw_sprite(img, (int)(img[3] << 20) >> 20, (int)(img[3] << 4) >> 20);
}

/* duplicate of gfx_draw_sprite_hot */
/* 0x551bb0 */
void gfx_draw_sprite_hot_b(unsigned int *img, int x, int y)
{
    gfx_draw_sprite(img, x - *(short *)((char *)img + 8), y - *(short *)((char *)img + 0xa));
}

/* spec R06 T07: these were assembly. The clear of the clip rectangle with a colour (FUN_00551990) */
/* 0x551990 */
void gfx_fill_clip_rect(unsigned int color)
{
    fillspan_rect_setup(g_clip_left, g_clip_top, g_clip_right - g_clip_left, g_clip_bottom - g_clip_top, color);
}

/* the row copiers of the blitter table (0x5c4440..): n pixels of 4, 16 or 32 bits (n >> 1, n * 2, n << 2 bytes)
   through one of the bcopy variants, (a, b, n) in EAX, EDX, EBX as the table's caller passes them: the bcopy_*
   variants through their swapped entry (xchg eax, edx), rt_copy_aligned_forward directly, as the original */
/* 0x5519c0 */
void gfx_copy_row4_dword(void *a, void *b, int n)
{
    bcopy_copy_dword_swapped(a, b, n >> 1);
}

/* 0x5519d0 */
void gfx_copy_row16_dword(void *a, void *b, int n)
{
    bcopy_copy_dword_swapped(a, b, n * 2);
}

/* 0x551a00 */
void gfx_copy_row32_dword(void *a, void *b, int n)
{
    bcopy_copy_dword_swapped(a, b, n << 2);
}

/* 0x551a10 */
void gfx_copy_row4_aligned(void *a, void *b, int n)
{
    rt_copy_aligned_forward(a, b, n >> 1);
}

/* 0x551a20 */
void gfx_copy_row16_aligned(void *a, void *b, int n)
{
    rt_copy_aligned_forward(a, b, n * 2);
}

/* 0x551a50 */
void gfx_copy_row32_aligned(void *a, void *b, int n)
{
    rt_copy_aligned_forward(a, b, n << 2);
}

/* 0x551a60 */
void gfx_copy_row4_fpu(void *a, void *b, int n)
{
    bcopy_copy_fpu_swapped(a, b, n >> 1);
}

/* 0x551a70 */
void gfx_copy_row16_fpu(void *a, void *b, int n)
{
    bcopy_copy_fpu_swapped(a, b, n * 2);
}

/* 0x551aa0 */
void gfx_copy_row32_fpu(void *a, void *b, int n)
{
    bcopy_copy_fpu_swapped(a, b, n << 2);
}

/* 0x551ab0 */
void gfx_copy_row4_mmx(void *a, void *b, int n)
{
    bcopy_copy_mmx_swapped(a, b, n >> 1);
}

/* 0x551ac0 */
void gfx_copy_row16_mmx(void *a, void *b, int n)
{
    bcopy_copy_mmx_swapped(a, b, n * 2);
}

/* 0x551af0 */
void gfx_copy_row32_mmx(void *a, void *b, int n)
{
    bcopy_copy_mmx_swapped(a, b, n << 2);
}
