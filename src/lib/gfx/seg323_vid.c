/* seg323: video palette: the game keeps a 256-entry palette (4 bytes per entry, bytes 0..2 = R,G,B in memory order of the
   pixel conversion) at 0xa1133c; these routines edit it and push the dirty range to the DirectDraw context. */
#include "nfs4.h"
#include <string.h>

/* the game's bcopy(src, dst, n) (watcall, overlap-safe; no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

#define g_main_ctx      (uintptr_t)&g_com_obj                          /* default DirectDraw/window context */

#define CI(off) (*(int *)((char *)c + (off)))
#define CS(off) (*(short *)((char *)c + (off)))
#define CB(off) (*(unsigned char *)((char *)c + (off)))

/* copy palette entries first..first+count-1 into the context's palette (+0x30, 00RRGGBB from bytes 0..2), widen the dirty
   range (+0x430 low, +0x432 high), flush it to DirectDraw and for a windowed context write the entries back reordered */
/* 0x55c610 */
void vid_commit_palette_range(void *ctx, int first, int count)
{
    char *c = (char *)ctx;
    unsigned int saved[2 * PSIZE(SoftSurf) / 4];   /* vidwnd_save_state: two SoftSurf (R09b) */
    unsigned int *dst;
    unsigned char *src;
    int last, own, i;

    g_commit_count++;
    if (c == NULL)
        c = (char *)(g_main_ctx);
    if (g_vid_state == 7 && CI(0x1c) <= 8) {
        last = first + count - 1;
        own = CI(0x43c) != 0;
        dst = (unsigned int *)(c + 0x30) + first;
        src = (((unsigned char *)&g_palette)) + first * 4;
        for (i = 0; i < count; i++)
            dst[i] = ((unsigned int)src[i * 4] << 16) | (((unsigned int)src[i * 4 + 1] << 8) | src[i * 4 + 2]);
        if (CS(0x430) > first)
            CS(0x430) = (short)first;
        if (CS(0x432) < last)
            CS(0x432) = (short)last;
        if (own) {
            vidwnd_save_state(saved);
            gfx_reset_surface();
        }
        ddraw_flush_palette((int *)c);
        if (CB(0x461) == 0) {
            for (i = 0; i < count; i++) {
                src[i * 4 + 2] = (unsigned char)dst[i];
                src[i * 4 + 1] = (unsigned char)(dst[i] >> 8);
                src[i * 4] = (unsigned char)(dst[i] >> 16);
            }
        }
        if (own)
            vidwnd_restore_state(saved);
    }
}

/* convert `count` 24-bit pixels at src (address as int) into the palette from `first`, then commit */
/* 0x55c790 */
void vid_set_palette_conv(int first, int count, void *src)
{
    pix_row_24_to_8888_swap((unsigned char *)src, (unsigned int *)((((unsigned char *)&g_palette)) + first * 4), count);
    vid_commit_palette_range((void *)(g_main_ctx), first, count);
}

/* copy count RGBA entries into the palette from `first`, then commit */
/* 0x55c7c0 */
void vid_set_palette_rgba(int first, int count, void *src)
{
    bcopy(src, (((unsigned char *)&g_palette)) + first * 4, count * 4);
    vid_commit_palette_range((void *)(g_main_ctx), first, count);
}

/* read entries as 3-byte triples, bytes swapped (dst = palette bytes 2,1,0). The original leaves a meaningless pointer in EAX
   (callers ignore it), so it is declared void. */
/* 0x55c800 */
void vid_get_palette_rgb(int first, int count, unsigned char *dst)
{
    unsigned char *p = (((unsigned char *)&g_palette)) + first * 4;
    int i;

    for (i = 0; i < count; i++) {
        *dst++ = p[2];
        *dst++ = p[1];
        *dst++ = p[0];
        p += 4;
    }
}

/* read count 32-bit entries; returns the loop counter (max(count, 0)) as the original leaves it in EAX */
/* 0x55c850 */
int vid_get_palette_rgba(int first, int count, unsigned int *dst)
{
    unsigned int *p = (unsigned int *)((((unsigned char *)&g_palette)) + first * 4);
    int i;

    for (i = 0; i < count; i++)
        *dst++ = *p++;
    return i;
}

/* 6-bit VGA palette triples (v*4 | v>>4 widened to 8 bits), alpha 0xff; byte order as vid_get_palette_rgb; then commit */
/* 0x55c8a0 */
void vid_set_palette_rgb6(int first, int count, unsigned char *src)
{
    unsigned char *p = (((unsigned char *)&g_palette)) + first * 4;
    int n = count;
    unsigned int v;

    while (n-- != 0) {
        v = src[0];
        p[2] = (unsigned char)(v * 4 | v >> 4);
        v = src[1];
        p[1] = (unsigned char)(v * 4 | v >> 4);
        v = src[2];
        src += 3;
        p[3] = 0xff;
        p[0] = (unsigned char)(v * 4 | v >> 4);
        p += 4;
    }
    vid_commit_palette_range((void *)(g_main_ctx), first, count);
}
