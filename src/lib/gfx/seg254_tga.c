/* seg254: TGA screenshot writer (tga_*): builds an uncompressed TGA of the current clip rect and saves it. Platform library. */
#include "nfs4.h"


typedef void *(__stdcall *mem_malloc_fn)(int size);          /* 0x545c20 */
typedef int (__stdcall *mem_free_thunk_fn)(void *p);           /* 0x545c40 */

/* Reads the pixels of the rect (x,y,w,h) with vidwnd_get_pixel and stores them packed at dst, 1/2/3/4
   bytes per pixel by the surface depth (other depths store nothing but still advance the pixel loop). */
/* 0x54cb40 */
void tga_copy_pixels(int x, int y, int w, int h, unsigned int *dst)
{
    unsigned char *out = (unsigned char *)dst;
    unsigned int depth = (g_surface_bpp + 7) & ~7u;
    int x_end = x + w, xx;
    unsigned int pix;

    while (h-- != 0) {
        for (xx = x; xx < x_end; xx++) {
            pix = vidwnd_get_pixel(xx, y);
            if (depth == 8) {
                *out++ = (unsigned char)pix;
            } else if (depth == 0x10) {
                *(unsigned short *)out = (unsigned short)pix;
                out += 2;
            } else if (depth == 0x18) {
                *(unsigned short *)out = (unsigned short)pix;
                out += 3;
                out[-1] = (unsigned char)(pix >> 16);
            } else if (depth == 0x20) {
                *(unsigned int *)out = pix;
                out += 4;
            }
        }
        y++;
    }
}

/* size of the TGA file: 18-byte header (+0x300 palette at 8bpp) + w*h*bytes per pixel */
/* 0x54cbf0 */
int tga_calc_size(void)
{
    unsigned int depth = (g_surface_bpp + 7) & ~7u;
    int size = ((g_clip_right - g_clip_left) * (g_clip_bottom - g_clip_top) * (int)depth) / 8 + 0x12;

    if (depth == 8)
        size += 0x300;
    return size;
}

/* Writes the TGA header (type 1 paletted / 2 truecolor, origin, size, bpp, descriptor 0x20), the BGR
   palette for 8bpp, then the pixels (16bpp: converted from 565 to 1555). */
/* 0x54cc50 */
void tga_build_image(char *buf)
{
    unsigned char pal[768];
    int w = g_clip_right - g_clip_left;
    int h = g_clip_bottom - g_clip_top;
    unsigned int depth = (g_surface_bpp + 7) & ~7u;
    unsigned int *dst;
    int i;

    buf[0] = 0;
    buf[1] = depth == 8;
    buf[3] = 0;
    buf[4] = 0;
    buf[2] = (depth == 8) ? 1 : 2;
    *(unsigned short *)(buf + 5) = (depth == 8) ? 0x100 : 0;
    buf[0x11] = 0x20;
    buf[7] = (depth == 8) ? 0x18 : 0;
    *(short *)(buf + 8) = (short)g_clip_left;
    buf[0x10] = (char)depth;
    *(short *)(buf + 10) = (short)(g_clip_y_org - (short)g_clip_bottom);
    *(short *)(buf + 0xc) = (short)w;
    *(short *)(buf + 0xe) = (short)h;
    dst = (unsigned int *)(buf + 0x12);
    if (depth == 8) {
        vid_get_palette_rgb(0, 0x100, pal);
        for (i = 0; i != 0x300; i += 3) {
            *(unsigned char *)dst = pal[i + 2];
            *((unsigned char *)dst + 1) = pal[i + 1];
            *((unsigned char *)dst + 2) = pal[i];
            dst = (unsigned int *)((char *)dst + 3);
        }
    }
    tga_copy_pixels(g_clip_left, g_clip_top, g_clip_right - g_clip_left, g_clip_bottom - g_clip_top, dst);
    if (g_surface_bpp != 0x10)
        return;
    pix_row_565_to_1555(dst, dst, w * h);
}

int __stdcall mem_free_thunk(void *);
void *__stdcall mem_malloc(int);
/* Builds the TGA of the clip rect in a malloc'ed buffer and saves it to path; returns the result of
   file_save_buffer (0 when the buffer can not be allocated). The surface state is saved and the
   surface reset around the file write. */
/* 0x54cdf0 */
int tga_save_file(char *path)
{
    unsigned int state[2 * PSIZE(SoftSurf) / 4];   /* vidwnd_save_state: two SoftSurf (R09b) */
    int size = tga_calc_size();
    char *buf = ((mem_malloc_fn)(uintptr_t)mem_malloc)(size);
    int ret;

    if (buf == NULL)
        return 0;
    tga_build_image(buf);
    vidwnd_save_state(state);
    gfx_reset_surface();
    ret = file_save_buffer(path, buf, size);
    vidwnd_restore_state(state);
    ((mem_free_thunk_fn)(uintptr_t)mem_free_thunk)(buf);
    return ret;
}
