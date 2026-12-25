/* sdl_video.h: the THRASH video driver built into the SDL build (spec R04): src/platform/sdl_video.c (until spec R07
   src/sdl3thrash/sdl3thrash.c, also a DLL). The game finds its exports as it found them in the DLL, by their
   decorated names, through the platform (sdly_thrash_load/proc/free, src/platform/sdl_sys.c). Plain C types: the game
   code includes it without the SDL headers. */
#ifndef SDL_VIDEO_H
#define SDL_VIDEO_H

/* the address of the export with the decorated name (as "_THRASH_about@0"), NULL if there is none; the first call
   sets the driver up as the DLL's DllMain did */
void *sdlv_thrash_proc(const char *name);

/* the texture packs (spec A15): the game has painted a car. src: the image of the car (B, G, R, A) with the alpha that tells
   the places of the paint; tint: the four colors (hue, saturation, value, gloss); img: the texture that came out, 1555. The
   driver knows img by its content when the game sends it, now or later. Nothing without packs or a dump */
void sdlv_tex_painted(const unsigned char *src, int src_w, int src_h, int flip_x, int flip_y, const unsigned char *tint0,
                      const unsigned char *tint1, const unsigned char *tint2, const unsigned char *tint3,
                      const unsigned short *img, int w, int h);

/* the texture packs while the game runs, from any thread; done at the next flip. compare: the game's own textures, or back to
   the images; reload: read the packs again from the start (Alt+T and Alt+R, src/platform/sdl_plat.c) */
void sdlv_tex_compare(void);
void sdlv_tex_reload(void);

/* the frame the game has just drawn, before its flip, as a PNG (spec A13, --shot); 0 when it could not be written.
   Only on the main thread, with the driver running */
int sdlv_save_frame(const char *path);
#ifdef NFS4_HEADLESS
int sdlv_save_front(const char *path);         /* the last one presented (spec A14) */
#endif

#endif
