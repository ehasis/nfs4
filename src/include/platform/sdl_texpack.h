/* sdl_texpack.h: the high-resolution texture packs of the built-in video driver (spec A15), without OpenGL: the identity
   of a texture, the dump of the game's own, the packs and their images. Used by src/platform/sdl_video.c and by the unit
   test; how to make a pack is in docs/texture-packs.md. */
#ifndef SDL_TEXPACK_H
#define SDL_TEXPACK_H
#include <SDL3/SDL.h>

/* ---- identity ---- */

/* the identity of a texture: FNV-1a (64 bits) of its width and height (32 bits each, little-endian) and of its pixels
   from the top left, as bytes blue, green, red, alpha. A PNG of the dump gives the same number */
Uint64 tp_hash(int w, int h, const void *bgra);

enum { TP_OPAQUE, TP_CUTOUT, TP_BLEND };        /* cut-out: alpha 0 or 255 in nearly every texel, some of each */
int tp_alpha_kind(const void *bgra, int w, int h);

/* the next mip level (dst may be src): 2x2 average with the color weighted by alpha, so the color key of transparent
   texels does not bleed into the edges */
void tp_mip_half(void *dst, const void *src, int w, int h);
/* the transparent texels take the average color of their visible neighbors, so the bilinear filter does not bring the
   color key (black) into the edge, which the coverage draws without blending */
void tp_bleed_edges(void *bgra, int w, int h);

/* ---- dump ([SDL] TextureDump): <dir>/original/<hash>.png, <dir>/tiles/<hash>.png (the 32x32 pieces of the images of
   menus and loading screens) and <dir>/session-<tag>.json, how the game used each one ---- */
int tp_dump_open(const char *dir, const char *tag);     /* 0 when the folders could not be made */
int tp_dump_on(void);
#define TPD_TILE    1
#define TPD_PAINT   2           /* the image of a car before its paint: the alpha tells the painted places */
/* the record of a texture, writing its PNG the first time; -1 when there is none */
int tp_dump_texture(Uint64 hash, int w, int h, const void *bgra, int flags);
void tp_dump_animated(int rec);                         /* its place in the game changes its content (a movie) */
/* drawn over `area` game pixels, with the states of the driver: clamp 0 clamp, 1 wrap, 2 mirror; blend 0 normal,
   1 additive, 2 darken, 3 multiply; scene: with the depth buffer (not a menu or the HUD); repeats: its u (1) and v (2)
   went past an edge, so the opposite edges meet on the screen */
void tp_dump_drawn(int rec, float area, int clamp, int blend, int scene, int repeats);
void tp_dump_write(void);

/* ---- packs: the folders of [SDL] TexturePacks, in alphabetical order; the last one with a texture wins, as in the .d folders
   of Linux (10_tracks_hd, 90_cars_hd). In a pack, <hash>.png or <hash>.dds takes the place of that texture. A name for people
   may come before (dash.<hash>.png), and the image may be in any folder of the pack (Cars/FF50/dash.<hash>.png; spec A17):
   the folders mean nothing to the game, and one with a point in front is hidden. With a texture twice, the last path in
   alphabetical order is used. pack.ini, in the folder of the pack, which may not have one, is for what a name cannot tell, a
   section per image:
     [name]
     hash = 65b85f46e3cced25, ...   the textures it takes the place of
     file = folder/image.png        PNG or DDS, relative to the folder of the pack, with '/'; without it, the one named by the hash
     alpha = auto | cutout | blend  (auto: as the game's own)
     filter = auto | smooth | blocks
     lodbias = 0                    negative: sharper far away
     color = 1 1 1                  a factor for red, green and blue
   ';' starts a comment. A pack comes from anybody: a path that leaves its folder is refused, and what is wrong is told
   in the log and left out. ---- */
enum { TP_ALPHA_AUTO, TP_ALPHA_CUTOUT, TP_ALPHA_BLEND };
enum { TP_FILTER_AUTO, TP_FILTER_SMOOTH, TP_FILTER_BLOCKS };
typedef struct TpEntry {
    char *path;                 /* with the root and the pack */
    int alpha, filter;
    float lodbias, color[3];
} TpEntry;
/* reads the packs of a folder, or the only one when the folder is itself a pack (an image or pack.ini right in it), again from the start; the number of
   images. The entries before it are gone */
int tp_packs_open(const char *root);
const TpEntry *tp_find(Uint64 hash);            /* NULL: no pack has it */
extern void (*tp_warn)(const char *msg);        /* where the warnings go (default: the log) */

/* ---- images ---- */
#define TP_MAX_SIZE 4096                        /* the greatest width and height of an image */
#define TP_LEVELS   13
enum { TP_BGRA, TP_BC1, TP_BC3, TP_BC7 };      /* PNG gives the first; DDS the others, with the levels of the file */
typedef struct TpImage {
    int fmt, nlevels;
    struct { int w, h; size_t size; const void *px; } level[TP_LEVELS];
    void *mem;
    size_t bytes;                               /* of all the levels */
} TpImage;
/* the paint of a car (src/game/render/seg125_mrc.c, mrc_convert_rgba_to_1555): four colors of hue, saturation, value and
   gloss. The alpha of its image tells the color of each texel: 0 transparent, below 0x40 the fourth, 0x80 the third, 0xc4 the
   second, 0xff the first, and 0xff is not painted. The blue of the texel is the brightness of the paint. */
typedef struct TpPaint { Uint8 tint[4][4]; } TpPaint;
void tp_paint(void *bgra, size_t n, const TpPaint *paint);     /* n texels, whose alpha becomes 0 or 255 */

/* how a texture wants its image: a cut-out has its edges bled (PNG only); painted: with paint
   (PNG only); formats: bit n, the card takes format n */
typedef struct TpWant { int cutout, maxsize, formats, painted; TpPaint paint; } TpWant;
/* 0 with the reason in err; the levels are ready for the card */
int tp_image_load(TpImage *img, const char *path, const TpWant *want, char *err, size_t errsize);
void tp_image_free(TpImage *img);

/* the images read by threads of their own. The user of a job comes back with its image, in any order */
void tp_load_submit(void *user, const char *path, const TpWant *want);
/* 1: an image (free it), -1: it failed (already told in the log), 0: nothing ready. wait: until something is, or no job
   is left */
int tp_load_poll(void **user, TpImage *img, int wait);
void tp_load_cancel(void);                      /* drops every job and waits for the ones being read */

/* the absolute path of a folder: the game may change its own */
void tp_absolute(char *out, size_t size, const char *path);

#endif
