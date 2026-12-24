/* sdl_video.h: the THRASH video driver built into the SDL build (spec R04): src/platform/sdl_video.c (until spec R07
   src/sdl3thrash/sdl3thrash.c, also a DLL). The game finds its exports as it found them in the DLL, by their
   decorated names, through the platform (sdly_thrash_load/proc/free, src/platform/sdl_sys.c). Plain C types: the game
   code includes it without the SDL headers. */
#ifndef SDL_VIDEO_H
#define SDL_VIDEO_H

/* the address of the export with the decorated name (as "_THRASH_about@0"), NULL if there is none; the first call
   sets the driver up as the DLL's DllMain did */
void *sdlv_thrash_proc(const char *name);

/* the frame the game has just drawn, before its flip, as a PNG (spec A13, --shot); 0 when it could not be written.
   Only on the main thread, with the driver running */
int sdlv_save_frame(const char *path);
#ifdef NFS4_HEADLESS
int sdlv_save_front(const char *path);         /* the last one presented (spec A14) */
#endif

#endif
