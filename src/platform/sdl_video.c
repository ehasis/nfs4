/* sdl_video.c: the THRASH render driver of the SDL build, on SDL3 + OpenGL 3.3 core, built into the exe (spec R04).
   Until spec R07 this source was src/sdl3thrash/sdl3thrash.c, also built as a DLL (sdl3thra.dll, for nfs4.exe);
   that build went with the compatibility with the original (tag compat-original). The game finds the exports as it
   found them in the DLL (sdl_video.h).
   Contract: docs/platform/video-driver-contract.md (original drivers) and docs/platform/video-game-contract.md (what the game uses).

   Design:
   - The game's own window (HWND from setstate 0x19, created and pumped by the game's window thread) is wrapped by
     SDL as a foreign window with an OpenGL context; all THRASH calls come from the game's main thread.
   - Windows 1 (front) and 2 (back) are two FBOs (RGBA8) sharing one depth buffer, at the mode's resolution. Their
     contents persist across pageflip (the loading screens rely on it): pageflip swaps the two and presents the new
     front, scaled to the window's client area (4:3, letterboxed) with the gamma of setstate 0x2e.
   - The FBOs store row 0 = top of the screen, so lockwindow/readrect read them without flipping.
   - Vertices are D3DTLVERTEX (x, y in pixels with D3D integer pixel centers, z in 0..1, rhw, ARGB, unused,
     u, v); the shader rebuilds clip space with w = 1/rhw (perspective-correct u, v and fog). They are copied into
     a batch that is drawn on every state change, flush, lock or flip.
   - Textures are converted to 32-bit BGRA on tupdate.

   Settings: SDL3THRASH_<KEY> in the environment, else [SDL] of nfs4.ini with the key without '_' (spec R04, D4;
   the names kept from the DLL):
     SDL3THRASH_LOG=<file>        log (init, texture formats, errors); without it, the platform's log
     SDL3THRASH_VSYNC=0|1         swap interval (default 1)
     SDL3THRASH_DUMP=<dir>        write the presented frame as PNG every SDL3THRASH_DUMP_EVERY flips (default 30)
     SDL3THRASH_TEXTURE_PACKS=a;b   texture packs, folders of SDL3THRASH_TEXTURE_PACK_DIR (default TexturePacks); the
                                  first one with a texture wins
     SDL3THRASH_TEXTURE_CACHE_MB=1024  the memory of the card for their images
     SDL3THRASH_TEXTURE_WAIT=1    draw nothing before its image is read: the same frames every time, to compare
     SDL3THRASH_TEXTURE_DUMP=<dir>  write the game's textures as PNG, to make a texture pack (docs/texture-packs.md);
                                  SDL3THRASH_TEXTURE_DUMP_TAG names the session (default: the date and time)

   No C library of the compiler: the names of the C library below are SDL's, the window and the settings come from
   the platform (src/platform/sdl_plat.c). */
#include <stddef.h>
#include <stdarg.h>
#include <SDL3/SDL.h>

/* no C library of the compiler in the exe (spec R04, D8): SDL's */
#define malloc   SDL_malloc
#define calloc   SDL_calloc
#define realloc  SDL_realloc
#define free     SDL_free
#define memcpy   SDL_memcpy
#define memset   SDL_memset
#define snprintf SDL_snprintf
#define vsnprintf SDL_vsnprintf
#define sscanf   SDL_sscanf
#define atoi     SDL_atoi
#ifdef NFS4_X87_SHIM     /* the x87 build of x86-64: the builtin, inline as the x87 fabs (x87_shim.h, spec R09b) */
#define fabsf    __builtin_fabsf
#else
#define fabsf    SDL_fabsf
#endif
#define EXPORT static
#include "sdl_plat.h"             /* sdlp_log, sdlp_cfg_str, sdlp_sdl_window */
#include "sdl_video.h"
#include "sdl_texpack.h"
#include "glcore.h"

#define DIR_MAX 260

#define X(r, n, a) static r (APIENTRY *n) a;
GLCORE_FUNCS(X)
#undef X

/* ---- THRASH structures ---- */

typedef struct TVert {
    float x, y, z, rhw;
    unsigned int color;     /* 0xAARRGGBB */
    unsigned int spec;      /* the game keeps clip outcodes here: ignored */
    float u, v;
} TVert;

typedef struct TMode {
    int w, h, bpp, fmt, flags, maxbuf, maxbufz, r1c, r20, r24;  /* 0x28 bytes */
} TMode;

/* the THRASH_about() and lockwindow records. On x86-64 (spec R09b, D35) the game reads them as ThAbout / ThLock
   (symbols/types/ptr64.tsv): the i686 body stays, with a 4-byte marker where each pointer the game reads was, and
   those pointers follow in a block after the i686 size the game knows (0x78 / 0x14), aligned to 8, in the order of
   their offsets, as in the null driver (src/headless/nullthrash.c); the driver's own fields come after */
#define TH_PTR(t, name) uint32_t _p32_##name
typedef struct TAbout {
    char magic[4];          /* +0x00 */
    int size;               /* +0x04: 0xd0 */
    int version;            /* +0x08: setstate 0x1f */
    int flags;              /* +0x0c */
    int tw_min, tw_max, tw_mul;     /* +0x10 */
    int th_min, th_max, th_mul;     /* +0x1c */
    int clipalign;          /* +0x28 */
    int nfmt;               /* +0x2c: last index of fmtcaps */
    TH_PTR(int *, fmtcaps); /* +0x30: bit0 good, bit2 no usable alpha */
    int npal;               /* +0x34 */
    TH_PTR(int *, palcaps); /* +0x38 */
    int nmodes;             /* +0x3c */
    TH_PTR(TMode *, modes); /* +0x40: modes[1..nmodes] */
    int numstages;          /* +0x44 */
    int r48;                /* +0x48 */
    char name[0x20];        /* +0x4c */
    int subtype;            /* +0x6c */
    int texmem;             /* +0x70: game uses half of it as its texture budget */
    int memtype;            /* +0x74: bit 0x8000 = 256-pixel car textures and 8888 allowed */
    int *fmtcaps;           /* the block (+0x78) */
    int *palcaps;
    TMode *modes;
    const char *author;     /* +0x78 (i686) */
    int dxversion;          /* +0x7c */
    char hw[0x50];          /* +0x80 */
} TAbout;

typedef struct TLock {
    TH_PTR(void *, pixels); /* +0x00 */
    int pitch, fmt, w, h;
    void *pixels;           /* the block (+0x18) */
} TLock;

typedef void (__stdcall *lock_toggle_fn)(int enter);

/* layout checks */
typedef char chk_vert[(sizeof(TVert) == 0x20) ? 1 : -1];
typedef char chk_mode[(sizeof(TMode) == 0x28) ? 1 : -1];
typedef char chk_about_nmodes[(offsetof(TAbout, nmodes) == 0x3c) ? 1 : -1];
typedef char chk_about_name[(offsetof(TAbout, name) == 0x4c) ? 1 : -1];
typedef char chk_about_mem[(offsetof(TAbout, texmem) == 0x70) ? 1 : -1];
typedef char chk_about_blk[(offsetof(TAbout, fmtcaps) == 0x78 && offsetof(TAbout, palcaps) == 0x80 &&
                            offsetof(TAbout, modes) == 0x88) ? 1 : -1];
typedef char chk_lock_blk[(offsetof(TLock, pixels) == 0x18) ? 1 : -1];

/* ---- driver data ---- */

/* texture formats: 3 = 1555, 4 = 565, 6 = 8888, 7 = 4444 (the safe set; at least 12 entries) */
static int g_fmtcaps[16] = { 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 0 };
static int g_palcaps[8] = { 0, 0, 0, 0, 0 };
static TMode g_modes[] = {
    { 0 },
    { 640, 480, 16, 4, 1, 3, 3 },
    { 800, 600, 16, 4, 1, 3, 3 },
    { 1024, 768, 16, 4, 1, 3, 3 },
    { 1152, 864, 16, 4, 1, 3, 3 },
    { 1280, 960, 16, 4, 1, 3, 3 },
    { 1400, 1050, 16, 4, 1, 3, 3 },
    { 1600, 1200, 16, 4, 1, 3, 3 },
};
#define NMODES ((int)(sizeof(g_modes) / sizeof(g_modes[0])) - 1)
static TAbout g_about;

static void *g_hwnd;             /* the game's window (setstate 0x19): HWND in the DLL */
static void *g_callbacks[8];
static SDL_Window *g_win;
static int g_hosted;            /* the exe owns SDL (SDL build, camada 2): its window, its event loop */
static SDL_GLContext g_ctx;
static SDL_ThreadID g_gl_thread;
static int g_ready;             /* init succeeded */
static int g_W, g_H;            /* current mode */
static int g_mode;

/* state (setstate) */
static struct {
    int tex;        /* 1 */
    int cull;       /* 2: 0 none, 1 drop area < 0, 2 drop area >= 0 */
    unsigned bg;    /* 3 */
    int depth;      /* 4: 0 off, 1 z, 2 w (treated as z) */
    int shade;      /* 6 */
    int filter;     /* 7 */
    int transp;     /* 10: 0 blend off, 2 blend on */
    int clamp;      /* 0xd: 0 clamp, 1 wrap, 2 mirror */
    float fogdens;  /* 0xe */
    unsigned fogcol;/* 0xf */
    float linewidth;/* 0x10 */
    int fogon;      /* 0x15: 0/1 */
    int fogcurve;   /* 0x15: 2 linear, 4 exp, 8 exp2 */
    int stride;     /* 0x1e */
    int alpharef;   /* 0x24 */
    int zfunc;      /* 0x28: Glide numbering, 3 = LEQUAL */
    float gamma;    /* 0x2e */
    int blend;      /* 0x68: 0 normal, 1 additive, 2 darken, 3 multiply */
    int zwrite;     /* 0x6a */
} st;

static int g_cur_win = 2;               /* logical window: 1 front, 2 back */
static int g_phys[3] = { 0, 0, 1 };     /* logical window -> FBO index (0/1) */
static GLuint g_fbo[2], g_col[2], g_depthrb;   /* g_fbo: where the game draws (multisampled with MSAA) */
static GLuint g_rfbo[2], g_mscol[2];           /* MSAA only: resolve FBOs (on g_col) and multisampled color */
static GLuint g_sfbo, g_stex;                  /* the mode's size: reads and writes of the game's pixels */
static int g_RW, g_RH;                         /* render size: the mode's size scaled up */
static int g_scale_cfg;                        /* SCALE: 0 = fit the window (default), N = N times the mode */
static int g_render_cfg_w, g_render_cfg_h;     /* RENDER=WxH: fixed render size (wins over SCALE) */
static int g_msaa = 0;                         /* MSAA samples; 0 or 1 = off (FXAA is the default) */
static int g_clip[4];                   /* x0, y0, x1, y1 */
static unsigned short *g_lockorig[3];   /* lockwindow: the pixels as read, to find the ones the game changed */
static unsigned *g_wbuf;                /* BGRA staging for the writes */
static size_t g_wcap;
static unsigned short *g_lockbuf[3];
static TLock g_lock[3];
static int g_locked;                    /* logical window locked, 0 = none */

/* an image of a texture pack (spec A15), kept from one screen to the next */
typedef struct THd {
    struct THd *next;
    const TpEntry *e;
    TpWant want;
    int state;
    GLuint id;
    size_t bytes;
    unsigned int used;          /* the flip that drew or asked for it last */
} THd;
enum { HD_OUT, HD_LOADING, HD_READY, HD_FAILED };       /* out: never read, or thrown out of the cache */
static THd *g_hd;
static int g_hdpacks;           /* TexturePacks names packs */
static size_t g_hdbytes, g_hdlimit = (size_t)1024 << 20;
static int g_hdwait, g_hdfull;
static int g_hdleft, g_hdread;  /* asked for and not here yet; read since the log last told */
static Uint64 g_hdsince, g_hdworst;     /* when the first of them was asked for; the longest flip spent on them (ns) */
static int g_hdoff;             /* Alt+T: the game's own textures */
static SDL_AtomicInt g_hdcompare, g_hdreload;   /* asked for by another thread, for the next flip */
static GLint g_maxtex = 4096;
static int g_texfmts = 1 << TP_BGRA;    /* what the card takes (TpWant) */
#define HD_FLIP_BYTES (16u << 20)       /* sent to the card in a flip, and at least one image */
#define HD_KEEP_FLIPS 600               /* drawn that recently, an image stays whatever the limit */
#ifndef GL_TEXTURE_LOD_BIAS
#define GL_TEXTURE_LOD_BIAS 0x8501
#endif
#ifndef GL_MAX_TEXTURE_SIZE
#define GL_MAX_TEXTURE_SIZE 0x0D33
#endif

/* the painted textures of the cars: what each content came from */
typedef struct TPainted { Uint64 hash, src; TpPaint paint; int rec; } TPainted;

typedef struct TTex {
    GLuint id;
    int w, h, fmt;
    GLuint cut_id;  /* cutout with alpha-to-coverage: the copy with the edges bled, for the scene only */
    int cutout;     /* the alpha is a cut-out: 0 or 255 in nearly every texel, with some of each */
    Uint64 hash;    /* its content (sdl_texpack.h), only with a dump or packs */
    THd *hd;        /* its image of a pack, or NULL */
    int rec;        /* its record in the dump, -1 when there is none */
    int uploads;    /* contents it has had */
} TTex;
static TTex *g_tex;
static int g_ntex, g_captex;
static unsigned int *g_conv;
static size_t g_convcap;

#define BATCH_MAX (3 * 8192)
static TVert g_batch[BATCH_MAX];
static int g_bn;

static GLuint g_prog, g_prog_present, g_vao, g_vbo, g_sampler;
static GLint u_scale, u_half, u_textured, u_shade, u_aref, u_fog, u_fogdens, u_fogcol, u_tex;
static GLint up_tex, up_gamma, up_fxaa, up_rcp;
#define GL_MAX_ANISO_TEX   0x84FE       /* GL_EXT_texture_filter_anisotropic */
#define GL_MAX_ANISO_LIMIT 0x84FF
#ifndef GL_LINEAR_MIPMAP_LINEAR
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#endif
static int g_aniso = 16;                /* [SDL] Anisotropy: 0 = no mipmaps (as the original), 1 = mipmaps only */
static int g_aniso_ok;                  /* the extension is there */
#ifndef GL_SAMPLE_ALPHA_TO_COVERAGE
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#endif
static int g_a2c = 1;                   /* [SDL] AlphaToCoverage: cut-out textures (trees, fences) by MSAA coverage */
static GLint u_a2c, u_mul;
static int g_fxaa = 1;                  /* FXAA: post-process anti-aliasing when presenting */
static GLuint g_prog_blit;
static GLint ub_rect, ub_uv, ub_tex;
static int g_smooth = 1;                /* [SDL] SmoothImages: big tiled images (loading screens) scaled with a filter */
static GLuint g_prog_img;
static GLint ui_rect, ui_uv, ui_tex, ui_box;
static int g_img;                       /* tiles waiting in g_sfbo, and their box in game pixels */
static int g_imgbox[4];

static SDL_IOStream *g_log;             /* SDL3THRASH_LOG; without it the lines go to the platform's log */
static char g_dump_dir[DIR_MAX];
static int g_dump_every = 30;
static unsigned int g_flips;
static unsigned int g_front_presents;   /* unlockwindow of the front buffer (movies): presents without a flip */
static int g_vsync = 1;
static int g_fmt_seen[16];
static int g_warned_thread;

/* ---- utilities ---- */

static void lg(const char *fmt, ...)
{
    va_list ap;
    char buf[512];

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (g_log != NULL) {
        SDL_WriteIO(g_log, buf, SDL_strlen(buf));
        SDL_WriteIO(g_log, "\n", 1);
        SDL_FlushIO(g_log);
    } else {
        sdlp_log("video: %s", buf);     /* nfs4_sdl.log, with [SDL] Log (spec R04, D5) */
    }
}

static void fail(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    lg("ERROR: %s", buf);
}

/* a setting: SDL3THRASH_<KEY> in the environment, else [SDL] of
   nfs4.ini with the key without '_' (DUMP_EVERY -> DumpEvery; spec R04, D4) */
static const char *cfg(const char *key, char *buf, int n)
{
    char env[64], k[32];
    const char *v;
    int i, j;

    snprintf(env, sizeof(env), "SDL3THRASH_%s", key);
    v = SDL_getenv(env);
    if (v != NULL && v[0] != 0) {
        SDL_strlcpy(buf, v, (size_t)n);
        return buf;
    }
    if (SDL_strcmp(key, "LOG") == 0)    /* [SDL] Log is the platform's (spec R04, D5) */
        return NULL;
    for (i = j = 0; key[i] != 0 && j < (int)sizeof(k) - 1; i++)
        if (key[i] != '_')
            k[j++] = key[i];
    k[j] = 0;
    v = sdlp_cfg_str(k, buf, n);
    return v != NULL && v[0] != 0 ? buf : NULL;
}

/* strlcpy (from the DLL, which ran it before it loaded SDL3.dll) */
static void scopy(char *d, const char *s, size_t n)
{
    size_t i;

    for (i = 0; i + 1 < n && s[i] != 0; i++)
        d[i] = s[i];
    if (n > 0)
        d[i] = 0;
}

/* the client area of the game's window, in pixels */
static void client_size(int *w, int *h)
{
    *w = *h = 0;
    SDL_GetWindowSizeInPixels(g_win, w, h);
}

static int on_gl_thread(void)
{
    if (!g_ready)
        return 0;
    if (SDL_GetCurrentThreadID() != g_gl_thread) {
        if (!g_warned_thread)
            fail("THRASH call from thread %lu (GL thread %lu): ignored", (unsigned long)SDL_GetCurrentThreadID(),
                 (unsigned long)g_gl_thread);
        g_warned_thread = 1;
        return 0;
    }
    return 1;
}

static void lock_toggle(int enter)
{
    if (g_callbacks[5] != NULL)
        ((lock_toggle_fn)g_callbacks[5])(enter);
}

/* ---- GL setup ---- */

static const char *k_vs =
    "#version 330 core\n"
    "layout(location = 0) in vec4 a_pos;\n"     /* x, y, z, rhw */
    "layout(location = 1) in vec4 a_col;\n"     /* bytes B, G, R, A */
    "layout(location = 2) in vec2 a_uv;\n"
    "uniform vec2 u_scale;\n"
    "uniform vec2 u_half;\n"
    "out vec4 v_col;\n"
    "out vec2 v_uv;\n"
    "out float v_w;\n"
    "void main() {\n"
    "    float w = 1.0 / max(a_pos.w, 1e-8);\n"
    /* D3D pixel centers are integers: half a *render* pixel (u_half, in game units), so an edge at the integer n
       starts at render pixel n * scale, as in the 1x picture scaled up; half a game pixel left the first render
       row and column uncovered above scale 1 (the cleared colour showed through as a line at the top and left) */
    "    vec2 ndc = (a_pos.xy + u_half) * u_scale - 1.0;\n"
    "    float z = clamp(a_pos.z, 0.0, 1.0) * 2.0 - 1.0;\n"
    "    gl_Position = vec4(ndc * w, z * w, w);\n"
    "    v_col = a_col.bgra;\n"
    "    v_uv = a_uv;\n"
    "    v_w = w;\n"
    "}\n";

static const char *k_fs =
    "#version 330 core\n"
    "in vec4 v_col;\n"
    "in vec2 v_uv;\n"
    "in float v_w;\n"
    "uniform sampler2D u_tex;\n"
    "uniform int u_textured;\n"
    "uniform vec3 u_mul;\n"
    "uniform int u_shade;\n"
    "uniform float u_aref;\n"
    "uniform int u_a2c;\n"
    "uniform int u_fog;\n"
    "uniform float u_fogdens;\n"
    "uniform vec3 u_fogcol;\n"
    "out vec4 o_col;\n"
    "void main() {\n"
    "    vec4 c = (u_shade != 0) ? v_col : vec4(1.0);\n"
    "    if (u_textured != 0) c *= texture(u_tex, v_uv) * vec4(u_mul, 1.0);\n"
    /* the alpha becomes coverage: magnified, an edge one pixel wide; minified (mipmaps), the average as it is, so
       that distant leaves do not vanish */
    "    vec2 tc = v_uv * vec2(textureSize(u_tex, 0));\n"
    "    vec2 dx = dFdx(tc), dy = dFdy(tc);\n"
    "    float lod = 0.5 * log2(max(max(dot(dx, dx), dot(dy, dy)), 1e-8));\n"
    "    float sharp = clamp((c.a - 0.5) / max(fwidth(c.a), 1e-4) + 0.5, 0.0, 1.0);\n"
    "    if (u_a2c != 0) c.a = mix(sharp, c.a, clamp(lod, 0.0, 1.0));\n"
    "    if (u_aref >= 0.0 && floor(c.a * 255.0 + 0.5) <= u_aref) discard;\n"
    "    if (u_fog != 0) {\n"
    "        float d = u_fogdens * v_w;\n"
    "        float f = (u_fog == 2) ? clamp(v_w / 65536.0, 0.0, 1.0)\n"
    "                : (u_fog == 8) ? 1.0 - exp(-d * d) : 1.0 - exp(-d);\n"
    "        c.rgb = mix(c.rgb, u_fogcol, f);\n"
    "    }\n"
    "    o_col = c;\n"
    "}\n";

static const char *k_vs_present =
    "#version 330 core\n"
    "out vec2 v_uv;\n"
    "void main() {\n"
    "    vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);\n"
    "    v_uv = vec2((p.x + 1.0) * 0.5, 1.0 - (p.y + 1.0) * 0.5);\n"  /* FBO row 0 = top of the screen */
    "    gl_Position = vec4(p, 0.0, 1.0);\n"
    "}\n";

/* present: optional FXAA (the "fast" FXAA 3.11 by Timothy Lottes, on render-size texels), then the gamma */
static const char *k_fs_present =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "uniform sampler2D u_tex;\n"
    "uniform float u_gamma;\n"
    "uniform int u_fxaa;\n"
    "uniform vec2 u_rcp;\n"                     /* 1 / render size */
    "out vec4 o_col;\n"
    "const vec3 k_luma = vec3(0.299, 0.587, 0.114);\n"
    "vec3 fxaa(vec2 uv) {\n"
    "    vec3 nw = texture(u_tex, uv + vec2(-1.0, -1.0) * u_rcp).rgb;\n"
    "    vec3 ne = texture(u_tex, uv + vec2( 1.0, -1.0) * u_rcp).rgb;\n"
    "    vec3 sw = texture(u_tex, uv + vec2(-1.0,  1.0) * u_rcp).rgb;\n"
    "    vec3 se = texture(u_tex, uv + vec2( 1.0,  1.0) * u_rcp).rgb;\n"
    "    vec3 m  = texture(u_tex, uv).rgb;\n"
    "    float lnw = dot(nw, k_luma), lne = dot(ne, k_luma), lsw = dot(sw, k_luma), lse = dot(se, k_luma);\n"
    "    float lm = dot(m, k_luma);\n"
    "    float lmin = min(lm, min(min(lnw, lne), min(lsw, lse)));\n"
    "    float lmax = max(lm, max(max(lnw, lne), max(lsw, lse)));\n"
    "    vec2 dir = vec2(-((lnw + lne) - (lsw + lse)), (lnw + lsw) - (lne + lse));\n"
    "    float red = max((lnw + lne + lsw + lse) * (0.25 / 8.0), 1.0 / 128.0);\n"
    "    float rcpmin = 1.0 / (min(abs(dir.x), abs(dir.y)) + red);\n"
    "    dir = clamp(dir * rcpmin, vec2(-8.0), vec2(8.0)) * u_rcp;\n"
    "    vec3 a = 0.5 * (texture(u_tex, uv + dir * (1.0 / 3.0 - 0.5)).rgb +\n"
    "                    texture(u_tex, uv + dir * (2.0 / 3.0 - 0.5)).rgb);\n"
    "    vec3 b = a * 0.5 + 0.25 * (texture(u_tex, uv - dir * 0.5).rgb + texture(u_tex, uv + dir * 0.5).rgb);\n"
    "    float lb = dot(b, k_luma);\n"
    "    return (lb < lmin || lb > lmax) ? a : b;\n"
    "}\n"
    "void main() {\n"
    "    vec3 c = (u_fxaa != 0) ? fxaa(v_uv) : texture(u_tex, v_uv).rgb;\n"
    "    o_col = vec4(pow(c, vec3(1.0 / u_gamma)), 1.0);\n"
    "}\n";

/* the game's pixels (mode size) drawn scaled into a render-size FBO; alpha 0 = pixel the game did not change */
static const char *k_vs_blit =
    "#version 330 core\n"
    "uniform vec4 u_rect;\n"                    /* NDC x0, y0, x1, y1 */
    "uniform vec4 u_uv;\n"                      /* u0, v0, u1, v1 */
    "out vec2 v_uv;\n"
    "void main() {\n"
    "    vec2 t = vec2(gl_VertexID & 1, gl_VertexID >> 1);\n"
    "    v_uv = mix(u_uv.xy, u_uv.zw, t);\n"
    "    gl_Position = vec4(mix(u_rect.xy, u_rect.zw, t), 0.0, 1.0);\n"
    "}\n";

static const char *k_fs_blit =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "uniform sampler2D u_tex;\n"
    "out vec4 o_col;\n"
    "void main() {\n"
    "    vec4 c = texture(u_tex, v_uv);\n"
    "    if (c.a < 0.5) discard;\n"
    "    o_col = vec4(c.rgb, 1.0);\n"
    "}\n";

/* a tiled image put together at the mode's size, scaled up: bilinear with premultiplied alpha, inside its box */
static const char *k_fs_img =
    "#version 330 core\n"
    "in vec2 v_uv;\n"                          /* game pixels */
    "uniform sampler2D u_tex;\n"
    "uniform vec4 u_box;\n"                    /* first and last pixel */
    "out vec4 o_col;\n"
    "vec4 px(vec2 p) {\n"
    "    vec4 c = texelFetch(u_tex, ivec2(clamp(p, u_box.xy, u_box.zw)), 0);\n"
    "    return vec4(c.rgb * c.a, c.a);\n"
    "}\n"
    "void main() {\n"
    "    vec2 p = v_uv - 0.5, i = floor(p), f = p - i;\n"
    "    o_col = mix(mix(px(i), px(i + vec2(1.0, 0.0)), f.x),\n"
    "                mix(px(i + vec2(0.0, 1.0)), px(i + vec2(1.0, 1.0)), f.x), f.y);\n"
    "}\n";

static GLuint compile(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    GLint ok = 0;
    char log[1024];

    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fail("shader: %s", log);
        return 0;
    }
    return s;
}

static GLuint link(const char *vs, const char *fs)
{
    GLuint p = glCreateProgram(), v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    GLint ok = 0;
    char log[1024];

    if (!v || !f)
        return 0;
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(p, sizeof(log), NULL, log);
        fail("link: %s", log);
        return 0;
    }
    return p;
}

static int gl_load(void)
{
#define X(r, n, a) \
    if ((*(void **)&n = (void *)SDL_GL_GetProcAddress(#n)) == NULL) { fail("missing GL function " #n); return 0; }
    GLCORE_FUNCS(X)
#undef X
    return 1;
}

static int gl_setup(void)
{
    if (!gl_load())
        return 0;
    lg("GL: %s | %s | %s", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER),
       (const char *)glGetString(GL_VENDOR));
    g_prog = link(k_vs, k_fs);
    g_prog_present = link(k_vs_present, k_fs_present);
    g_prog_blit = link(k_vs_blit, k_fs_blit);
    g_prog_img = link(k_vs_blit, k_fs_img);
    if (!g_prog || !g_prog_present || !g_prog_blit || !g_prog_img)
        return 0;
    ui_rect = glGetUniformLocation(g_prog_img, "u_rect");
    ui_uv = glGetUniformLocation(g_prog_img, "u_uv");
    ui_tex = glGetUniformLocation(g_prog_img, "u_tex");
    ui_box = glGetUniformLocation(g_prog_img, "u_box");
    ub_rect = glGetUniformLocation(g_prog_blit, "u_rect");
    ub_uv = glGetUniformLocation(g_prog_blit, "u_uv");
    ub_tex = glGetUniformLocation(g_prog_blit, "u_tex");
    u_scale = glGetUniformLocation(g_prog, "u_scale");
    u_half = glGetUniformLocation(g_prog, "u_half");
    u_textured = glGetUniformLocation(g_prog, "u_textured");
    u_shade = glGetUniformLocation(g_prog, "u_shade");
    u_mul = glGetUniformLocation(g_prog, "u_mul");
    u_aref = glGetUniformLocation(g_prog, "u_aref");
    u_a2c = glGetUniformLocation(g_prog, "u_a2c");
    u_fog = glGetUniformLocation(g_prog, "u_fog");
    u_fogdens = glGetUniformLocation(g_prog, "u_fogdens");
    u_fogcol = glGetUniformLocation(g_prog, "u_fogcol");
    u_tex = glGetUniformLocation(g_prog, "u_tex");
    up_tex = glGetUniformLocation(g_prog_present, "u_tex");
    up_gamma = glGetUniformLocation(g_prog_present, "u_gamma");
    up_fxaa = glGetUniformLocation(g_prog_present, "u_fxaa");
    up_rcp = glGetUniformLocation(g_prog_present, "u_rcp");

    glGenVertexArrays(1, &g_vao);
    glBindVertexArray(g_vao);
    glGenBuffers(1, &g_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(TVert), (void *)offsetof(TVert, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(TVert), (void *)offsetof(TVert, color));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TVert), (void *)offsetof(TVert, u));
    glGenSamplers(1, &g_sampler);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glDisable(GL_CULL_FACE);
    return 1;
}

/* ---- framebuffers ---- */

static void bind_target(void)
{
    int w = g_cur_win == 2 ? 2 : 1;

    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo[g_phys[w]]);
    glViewport(0, 0, g_RW, g_RH);
}

static unsigned x5(unsigned v);
static unsigned x6(unsigned v);

/* game coordinates (mode size) -> render size */
static int rx(int x) { return (int)(((long long)x * g_RW + g_W / 2) / g_W); }
static int ry(int y) { return (int)(((long long)y * g_RH + g_H / 2) / g_H); }

/* the single-sample FBO holding g_col[i] */
static GLuint tex_fbo(int i) { return g_msaa > 1 ? g_rfbo[i] : g_fbo[i]; }

/* MSAA: bring g_col[i] up to date with what was drawn */
static void resolve(int i)
{
    if (g_msaa <= 1)
        return;
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_fbo[i]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g_rfbo[i]);
    glBlitFramebuffer(0, 0, g_RW, g_RH, 0, 0, g_RW, g_RH, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

/* read a rect of FBO i at the mode's size (one sample per game pixel) and leave g_sfbo bound for reading */
static void read_game(int i, int x, int y, int w, int h)
{
    resolve(i);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, tex_fbo(i));
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g_sfbo);
    glBlitFramebuffer(rx(x), ry(y), rx(x + w), ry(y + h), x, y, x + w, y + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_sfbo);
}

/* write 565 pixels (w*h, rows of pitch px) at x, y of FBO i, scaled up; with orig, only the pixels that differ */
static void write_game(int i, int x, int y, int w, int h, const unsigned short *px, const unsigned short *orig,
                       int pitch)
{
    size_t n = (size_t)w * h;
    int r, c;

    if (n > g_wcap) {
        free(g_wbuf);
        g_wbuf = malloc(n * 4);
        g_wcap = g_wbuf ? n : 0;
        if (g_wbuf == NULL)
            return;
    }
    for (r = 0; r < h; r++)
        for (c = 0; c < w; c++) {
            unsigned v = px[(size_t)r * pitch + c];
            unsigned a = (orig == NULL || orig[(size_t)r * pitch + c] != v) ? 0xff000000u : 0;
            g_wbuf[(size_t)r * w + c] = a | (x5(v >> 11) << 16) | (x6((v >> 5) & 0x3f) << 8) | x5(v & 0x1f);
        }
    glBindTexture(GL_TEXTURE_2D, g_stex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_BGRA, GL_UNSIGNED_BYTE, g_wbuf);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo[i]);
    glViewport(0, 0, g_RW, g_RH);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(g_prog_blit);
    glUniform4f(ub_rect, 2.0f * x / g_W - 1.0f, 2.0f * y / g_H - 1.0f, 2.0f * (x + w) / g_W - 1.0f,
                2.0f * (y + h) / g_H - 1.0f);
    glUniform4f(ub_uv, (float)x / g_W, (float)y / g_H, (float)(x + w) / g_W, (float)(y + h) / g_H);
    glUniform1i(ub_tex, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glBindVertexArray(g_vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    bind_target();
}

/* render size for a w x h mode: SCALE times, or the largest w:h that fits the window (never below the mode) */
static void render_size(int w, int h)
{
    GLint max = 4096;
    int cw, ch;

    if (g_render_cfg_w > 0 && g_render_cfg_h > 0) {
        g_RW = g_render_cfg_w;
        g_RH = g_render_cfg_h;
    } else if (g_scale_cfg > 0) {
        g_RW = w * g_scale_cfg;
        g_RH = h * g_scale_cfg;
    } else {
        client_size(&cw, &ch);
        if ((long long)cw * h > (long long)ch * w) {
            g_RH = ch;
            g_RW = (int)((long long)ch * w / h);
        } else {
            g_RW = cw;
            g_RH = (int)((long long)cw * h / w);
        }
        if (g_RW < w || g_RH < h) {
            g_RW = w;
            g_RH = h;
        }
    }
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &max);
    if (g_RW > max || g_RH > max) {
        int s = g_RW > g_RH ? g_RW : g_RH;
        g_RW = (int)((long long)g_RW * max / s);
        g_RH = (int)((long long)g_RH * max / s);
    }
}

static void color_tex(GLuint t, int w, int h, GLint filt)
{
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
}

static int fb_check(const char *what, int i)
{
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fail("framebuffer %s %d incomplete (%dx%d, msaa %d)", what, i, g_RW, g_RH, g_msaa);
        return 0;
    }
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    glClearDepth(1.0);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return 1;
}

static int fb_create(int w, int h)
{
    int i;

    if (g_fbo[0] == 0) {
        glGenFramebuffers(2, g_fbo);
        glGenFramebuffers(2, g_rfbo);
        glGenFramebuffers(1, &g_sfbo);
        glGenTextures(2, g_col);
        glGenTextures(1, &g_stex);
        glGenRenderbuffers(2, g_mscol);
        glGenRenderbuffers(1, &g_depthrb);
    }
    render_size(w, h);
    g_W = w;
    g_H = h;
    glBindRenderbuffer(GL_RENDERBUFFER, g_depthrb);
    if (g_msaa > 1)
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, g_msaa, GL_DEPTH_COMPONENT24, g_RW, g_RH);
    else
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, g_RW, g_RH);
    for (i = 0; i < 2; i++) {
        color_tex(g_col[i], g_RW, g_RH, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, g_fbo[i]);
        if (g_msaa > 1) {
            glBindRenderbuffer(GL_RENDERBUFFER, g_mscol[i]);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER, g_msaa, GL_RGBA8, g_RW, g_RH);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, g_mscol[i]);
        } else {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_col[i], 0);
        }
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g_depthrb);
        if (!fb_check("draw", i))
            return 0;
        if (g_msaa > 1) {
            glBindFramebuffer(GL_FRAMEBUFFER, g_rfbo[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_col[i], 0);
            if (!fb_check("resolve", i))
                return 0;
        }
    }
    color_tex(g_stex, w, h, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, g_sfbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_stex, 0);
    if (!fb_check("game-size", 0))
        return 0;
    for (i = 1; i <= 2; i++) {
        free(g_lockbuf[i]);
        free(g_lockorig[i]);
        g_lockbuf[i] = calloc((size_t)w * h, 2);
        g_lockorig[i] = calloc((size_t)w * h, 2);
        g_lock[i].pixels = g_lockbuf[i];
        g_lock[i].pitch = w * 2;
        g_lock[i].fmt = 4;
        g_lock[i].w = w;
        g_lock[i].h = h;
    }
    g_W = w;
    g_H = h;
    bind_target();
    lg("framebuffers: mode %dx%d, render %dx%d, msaa %d, fxaa %d", w, h, g_RW, g_RH, g_msaa, g_fxaa);
    return 1;
}

/* ---- batch ---- */

static GLenum k_zfunc(int f) { return (f >= 0 && f <= 7) ? (GLenum)(0x0200 + f) : GL_LEQUAL; }

static TTex *tex_get(int h)
{
    return (h >= 1 && h <= g_ntex && g_tex[h - 1].id != 0) ? &g_tex[h - 1] : NULL;
}

/* the batch is a cut-out of the scene: opaque vertices, normal blend, depth written (not the HUD, smoke or glass) */
static int batch_cutout(const TTex *t, const THd *hd)
{
    int i;

    if (g_a2c == 0 || g_msaa <= 1 || t == NULL || !st.depth || !st.zwrite || st.blend != 0
        || !(hd != NULL ? hd->want.cutout : t->cut_id != 0 && t->cutout))
        return 0;
    if (st.shade != 0)
        for (i = 0; i < g_bn; i++)
            if ((g_batch[i].color >> 24) < 0xff)
                return 0;
    return 1;
}

/* ---- the images of the texture packs ---- */

static void hd_request(THd *d)
{
    d->state = HD_LOADING;
    d->used = g_flips;
    if (g_hdleft++ == 0) {
        g_hdsince = SDL_GetTicksNS();
        g_hdworst = 0;
        g_hdread = 0;
    }
    tp_load_submit(d, d->e->path, &d->want);
}

/* the image of a pack for a content, asked for right away: the textures come during the loading screens */
static THd *hd_get(Uint64 hash, int cutout, const TpPaint *paint)
{
    const TpEntry *e = g_hdpacks ? tp_find(hash) : NULL;
    THd *d;

    if (e == NULL)
        return NULL;
    if (e->alpha != TP_ALPHA_AUTO)
        cutout = e->alpha == TP_ALPHA_CUTOUT;
    else if (g_a2c == 0 || g_msaa <= 1)
        cutout = 0;             /* no coverage: as the game's own, whose edges are bled only for it */
    for (d = g_hd; d != NULL; d = d->next)
        if (d->e == e && d->want.cutout == cutout && d->want.painted == (paint != NULL)
            && (paint == NULL || SDL_memcmp(&d->want.paint, paint, sizeof(*paint)) == 0))
            break;
    if (d == NULL) {
        d = calloc(1, sizeof(THd));
        if (d == NULL)
            return NULL;
        d->e = e;
        d->want.cutout = cutout;
        d->want.maxsize = g_maxtex;
        d->want.formats = g_texfmts;
        if (paint != NULL) {
            d->want.painted = 1;
            d->want.paint = *paint;
        }
        d->next = g_hd;
        g_hd = d;
    }
    if (d->state == HD_OUT)
        hd_request(d);
    d->used = g_flips;
    return d;
}

/* over the limit: throw out the ones not drawn for the longest time */
static void hd_trim(void)
{
    while (g_hdbytes > g_hdlimit) {
        THd *d, *old = NULL;

        for (d = g_hd; d != NULL; d = d->next)
            if (d->state == HD_READY && g_flips - d->used > HD_KEEP_FLIPS
                && (old == NULL || g_flips - d->used > g_flips - old->used))
                old = d;
        if (old == NULL) {
            if (!g_hdfull)
                lg("textures: %d MB in use, above TextureCacheMB", (int)(g_hdbytes >> 20));
            g_hdfull = 1;
            return;
        }
        glDeleteTextures(1, &old->id);
        old->id = 0;
        old->state = HD_OUT;
        g_hdbytes -= old->bytes;
    }
}

static void hd_upload(THd *d, const TpImage *img)
{
    int i;

    glGenTextures(1, &d->id);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, d->id);
    for (i = 0; i < img->nlevels; i++) {
        if (img->fmt == TP_BGRA)
            glTexImage2D(GL_TEXTURE_2D, i, GL_RGBA8, img->level[i].w, img->level[i].h, 0, GL_BGRA, GL_UNSIGNED_BYTE,
                         img->level[i].px);
        else                            /* GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, _DXT5_EXT, GL_COMPRESSED_RGBA_BPTC_UNORM */
            glCompressedTexImage2D(GL_TEXTURE_2D, i, img->fmt == TP_BC1 ? 0x83F1 : img->fmt == TP_BC3 ? 0x83F3 : 0x8E8C,
                                   img->level[i].w, img->level[i].h, 0, (GLsizei)img->level[i].size, img->level[i].px);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, img->nlevels - 1);
    d->bytes = img->bytes;
    d->state = HD_READY;
    g_hdbytes += d->bytes;
}

/* the images the threads have read go to the card: a few in each flip, or all of them, waiting */
static void hd_pump(int wait)
{
    TpImage img;
    void *user;
    size_t sent = 0;
    Uint64 t0;
    int r;

    if (g_hdleft == 0)
        return;
    t0 = SDL_GetTicksNS();

    while ((wait || sent < HD_FLIP_BYTES) && (r = tp_load_poll(&user, &img, wait)) != 0) {
        THd *d = user;
        g_hdleft--;
        g_hdread++;
        if (r < 0) {
            d->state = HD_FAILED;
            continue;
        }
        sent += img.bytes;
        hd_upload(d, &img);
        tp_image_free(&img);
    }
    if (sent != 0)
        hd_trim();
    g_hdworst = SDL_max(g_hdworst, SDL_GetTicksNS() - t0);
    if (g_hdleft == 0 && g_hdread >= 16)        /* a screen of them, not the few in between */
        lg("textures: %d images in %d ms, at most %d ms in a flip; %d MB on the card", g_hdread,
           (int)((SDL_GetTicksNS() - g_hdsince) / 1000000), (int)(g_hdworst / 1000000), (int)(g_hdbytes >> 20));
}

/* the image to draw instead of a texture, when there is one and it is ready. Not with the filter off: the pieces of a big
   image (image_begin) */
static THd *hd_use(TTex *t)
{
    THd *d = t != NULL ? t->hd : NULL;

    if (d == NULL || g_hdoff || st.filter == 0)
        return NULL;
    if (d->state == HD_OUT)
        hd_request(d);
    if (g_hdwait && d->state == HD_LOADING)
        hd_pump(1);
    d->used = g_flips;
    return d->state == HD_READY ? d : NULL;
}

static void hd_open(void)
{
    char root[DIR_MAX * 2], buf[DIR_MAX], list[1024];

    if (cfg("TEXTURE_PACKS", list, sizeof(list)) == NULL)
        list[0] = 0;
    g_hdpacks = list[0] != 0;
    tp_absolute(root, sizeof(root), cfg("TEXTURE_PACK_DIR", buf, sizeof(buf)) != NULL ? buf : "TexturePacks");
    if (g_hdpacks)
        lg("texture packs: %d images", tp_packs_open(root, list));
}

static const TPainted *painted_find(Uint64 hash);

/* the image of a texture, by its content: first that of a painted car, then its own */
static void hd_find(TTex *t)
{
    const TPainted *p = painted_find(t->hash);

    t->hd = p != NULL ? hd_get(p->src, t->cutout, &p->paint) : NULL;
    if (t->hd == NULL)
        t->hd = hd_get(t->hash, t->cutout, NULL);
}

void sdlv_tex_compare(void) { SDL_AddAtomicInt(&g_hdcompare, 1); }
void sdlv_tex_reload(void) { SDL_SetAtomicInt(&g_hdreload, 1); }

/* what the keys asked for, between two frames */
static void hd_keys(void)
{
    THd *d;
    int i;

    if (SDL_SetAtomicInt(&g_hdcompare, 0) & 1) {
        g_hdoff = !g_hdoff;
        lg("textures: %s", g_hdoff ? "the game's own" : "those of the packs");
    }
    if (!SDL_SetAtomicInt(&g_hdreload, 0))
        return;
    tp_load_cancel();
    g_hdleft = 0;
    while ((d = g_hd) != NULL) {
        g_hd = d->next;
        if (d->id != 0)
            glDeleteTextures(1, &d->id);
        free(d);
    }
    g_hdbytes = 0;
    g_hdfull = 0;
    hd_open();
    glSamplerParameterf(g_sampler, GL_TEXTURE_LOD_BIAS, 0.0f);  /* without packs, nothing sets it again */
    for (i = 0; i < g_ntex; i++) {
        g_tex[i].hd = NULL;
        if (g_hdpacks && g_tex[i].uploads != 0)
            hd_find(&g_tex[i]);
    }
}

static void apply_state(void)
{
    TTex *t = tex_get(st.tex);
    THd *hd = hd_use(t);
    GLint wrap = st.clamp == 1 ? GL_REPEAT : st.clamp == 2 ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE;
    GLint filt = st.filter ? GL_LINEAR : GL_NEAREST;
    int mip = st.filter && g_aniso > 0;
    int blocks = hd != NULL && hd->e->filter == TP_FILTER_BLOCKS;
    int a2c = batch_cutout(t, hd);

    bind_target();
    glUseProgram(g_prog);
    glUniform2f(u_scale, 2.0f / g_W, 2.0f / g_H);
    glUniform2f(u_half, 0.5f * g_W / g_RW, 0.5f * g_H / g_RH);
    glUniform1i(u_textured, t != NULL);
    glUniform1i(u_shade, st.shade != 0);
    if (hd != NULL)
        glUniform3f(u_mul, hd->e->color[0], hd->e->color[1], hd->e->color[2]);
    else
        glUniform3f(u_mul, 1.0f, 1.0f, 1.0f);
    glUniform1f(u_aref, st.alpharef ? (float)st.alpharef : -1.0f);
    glUniform1i(u_fog, st.fogon ? st.fogcurve : 0);
    glUniform1f(u_fogdens, st.fogdens);
    glUniform3f(u_fogcol, ((st.fogcol >> 16) & 0xff) / 255.0f, ((st.fogcol >> 8) & 0xff) / 255.0f,
                (st.fogcol & 0xff) / 255.0f);
    glUniform1i(u_tex, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hd ? hd->id : a2c ? t->cut_id : t ? t->id : 0);
    glBindSampler(0, g_sampler);
    glSamplerParameteri(g_sampler, GL_TEXTURE_WRAP_S, wrap);
    glSamplerParameteri(g_sampler, GL_TEXTURE_WRAP_T, wrap);
    glSamplerParameteri(g_sampler, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : filt);
    if (g_aniso_ok)
        glSamplerParameteri(g_sampler, GL_MAX_ANISO_TEX, mip ? g_aniso : 1);
    glSamplerParameteri(g_sampler, GL_TEXTURE_MAG_FILTER, blocks ? GL_NEAREST : filt);
    if (g_hdpacks)
        glSamplerParameterf(g_sampler, GL_TEXTURE_LOD_BIAS, hd != NULL ? hd->e->lodbias : 0.0f);
    glUniform1i(u_a2c, a2c);
    if (a2c)
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    else
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    if (st.transp != 0 && !a2c) {
        static const GLenum src[4] = { GL_SRC_ALPHA, GL_SRC_ALPHA, GL_ZERO, GL_DST_COLOR };
        static const GLenum dst[4] = { GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO };
        glEnable(GL_BLEND);
        glBlendFunc(src[st.blend & 3], dst[st.blend & 3]);
    } else {
        glDisable(GL_BLEND);
    }
    if (st.depth) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(k_zfunc(st.zfunc));
        glDepthMask(st.zwrite ? GL_TRUE : GL_FALSE);
    } else {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
    }
}

/* The game turns the filter off (state 7) only to draw an image of more than 10 tiles, each its own texture: scaled up,
   the image comes out in blocks, and a filter per tile would leave seams. The tiles go to g_sfbo at the mode's size,
   and image_end() scales the whole image when the filter comes back. */
static void image_begin(void)
{
    int i;

    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, g_sfbo);
    glViewport(0, 0, g_W, g_H);
    glUniform2f(u_half, 0.0f, 0.0f);    /* one texel per pixel: sample at the texel centers, not at their edges */
    if (!g_img) {
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        g_img = 1;
        g_imgbox[0] = g_W;
        g_imgbox[1] = g_H;
        g_imgbox[2] = g_imgbox[3] = 0;
    }
    for (i = 0; i < g_bn; i++) {
        int x = (int)g_batch[i].x, y = (int)g_batch[i].y;

        x = x < 0 ? 0 : x > g_W ? g_W : x;
        y = y < 0 ? 0 : y > g_H ? g_H : y;
        if (x < g_imgbox[0]) g_imgbox[0] = x;
        if (y < g_imgbox[1]) g_imgbox[1] = y;
        if (x > g_imgbox[2]) g_imgbox[2] = x;
        if (y > g_imgbox[3]) g_imgbox[3] = y;
    }
}

static void image_end(void)
{
    float x0 = (float)g_imgbox[0], y0 = (float)g_imgbox[1], x1 = (float)g_imgbox[2], y1 = (float)g_imgbox[3];

    if (!g_img)
        return;
    g_img = 0;
    if (x1 <= x0 || y1 <= y0)
        return;
    bind_target();
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(g_prog_img);
    glUniform4f(ui_rect, 2.0f * x0 / g_W - 1.0f, 2.0f * y0 / g_H - 1.0f, 2.0f * x1 / g_W - 1.0f, 2.0f * y1 / g_H - 1.0f);
    glUniform4f(ui_uv, x0, y0, x1, y1);
    glUniform4f(ui_box, x0, y0, x1 - 1.0f, y1 - 1.0f);
    glUniform1i(ui_tex, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_stex);
    glBindSampler(0, 0);
    glBindVertexArray(g_vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

/* the dump: how the batch uses its texture */
static void dump_batch(void)
{
    const TTex *t = tex_get(st.tex);
    float area = 0;
    int i, rep = 0;

    if (t == NULL || t->rec < 0)
        return;
    for (i = 0; i + 2 < g_bn; i += 3) {
        const TVert *v = &g_batch[i];
        float a = (v[1].x - v[0].x) * (v[2].y - v[0].y) - (v[2].x - v[0].x) * (v[1].y - v[0].y);
        area += fabsf(a) * 0.5f;
    }
    for (i = 0; i < g_bn; i++) {
        if (g_batch[i].u < -0.02f || g_batch[i].u > 1.02f)
            rep |= 1;
        if (g_batch[i].v < -0.02f || g_batch[i].v > 1.02f)
            rep |= 2;
    }
    tp_dump_drawn(t->rec, area, st.clamp, st.blend, st.depth != 0, rep);
}

static void flush(void)
{
    if (g_bn == 0)
        return;
    if (tp_dump_on())
        dump_batch();
    apply_state();
    if (g_smooth && st.filter == 0 && !st.depth && st.blend == 0 && (g_RW != g_W || g_RH != g_H))
        image_begin();
    glBindVertexArray(g_vao);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)g_bn * sizeof(TVert), g_batch, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, g_bn);
    g_bn = 0;
}

static int culled(const TVert *a, const TVert *b, const TVert *c)
{
    float cross;

    if (st.cull == 0)
        return 0;
    cross = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
    return st.cull == 1 ? cross < 0.0f : cross >= 0.0f;
}

static void put_tri(const TVert *a, const TVert *b, const TVert *c)
{
    if (g_bn + 3 > BATCH_MAX)
        flush();
    g_batch[g_bn++] = *a;
    g_batch[g_bn++] = *b;
    g_batch[g_bn++] = *c;
}

static void tri(const TVert *a, const TVert *b, const TVert *c)
{
    if (!culled(a, b, c))
        put_tri(a, b, c);
}

static void quad(const TVert *a, const TVert *b, const TVert *c, const TVert *d)
{
    if (culled(a, b, c))
        return;
    put_tri(a, b, c);
    put_tri(c, d, a);
}

/* a line is a quad of LINEWIDTH, offset across its major axis (as the Glide driver does) */
static void line(const TVert *a, const TVert *b)
{
    TVert q[4];
    float hw = st.linewidth * 0.5f, ox = 0, oy = 0;

    if (fabsf(b->x - a->x) >= fabsf(b->y - a->y))
        oy = hw;
    else
        ox = hw;
    q[0] = *a; q[0].x -= ox; q[0].y -= oy;
    q[1] = *b; q[1].x -= ox; q[1].y -= oy;
    q[2] = *b; q[2].x += ox; q[2].y += oy;
    q[3] = *a; q[3].x += ox; q[3].y += oy;
    put_tri(&q[0], &q[1], &q[2]);
    put_tri(&q[2], &q[3], &q[0]);
}

static void point(const TVert *a)
{
    TVert q[4];
    int i;

    for (i = 0; i < 4; i++)
        q[i] = *a;
    q[0].x -= 0.5f; q[0].y -= 0.5f;
    q[1].x += 0.5f; q[1].y -= 0.5f;
    q[2].x += 0.5f; q[2].y += 0.5f;
    q[3].x -= 0.5f; q[3].y += 0.5f;
    put_tri(&q[0], &q[1], &q[2]);
    put_tri(&q[2], &q[3], &q[0]);
}

#define VI(base, idx, k) ((const TVert *)((const char *)(base) + (idx)[k] * st.stride))

/* ---- present and frame dumps ---- */

/* a buffer as PNG, at the resolution of the drawing; 0 when it could not be written */
static int save_buffer(int phys, const char *path)
{
    unsigned char *px;
    SDL_Surface *s;
    int i, ok = 0;

    px = malloc((size_t)g_RW * g_RH * 4);
    if (px == NULL)
        return 0;
    resolve(phys);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, tex_fbo(phys));
    glReadPixels(0, 0, g_RW, g_RH, GL_BGRA, GL_UNSIGNED_BYTE, px);
    for (i = 0; i < g_RW * g_RH; i++)
        px[i * 4 + 3] = 0xff;
    s = SDL_CreateSurfaceFrom(g_RW, g_RH, SDL_PIXELFORMAT_ARGB8888, px, g_RW * 4);
    if (s != NULL) {
        ok = SDL_SavePNG(s, path);
        if (!ok)
            fail("SavePNG %s: %s", path, SDL_GetError());
        SDL_DestroySurface(s);
    }
    free(px);
    return ok;
}

/* the front buffer as PNG: <dump dir>/<prefix>_<n>.png */
static void dump_frame(const char *prefix, unsigned int n)
{
    char path[DIR_MAX + 32];

    snprintf(path, sizeof(path), "%s/%s_%06lu.png", g_dump_dir, prefix, (unsigned long)n);
    save_buffer(g_phys[1], path);
}

/* the frame just drawn, still in the back buffer (sdl_video.h, spec A13) */
int sdlv_save_frame(const char *path)
{
    int ok;

    if (!on_gl_thread())
        return 0;
    flush();
    ok = save_buffer(g_phys[2], path);
    bind_target();
    return ok;
}

#ifdef NFS4_HEADLESS
void hl_frame_shown(void);              /* src/headless/hl_debug.c: a stop of the session in the window (spec A14) */

/* the last frame presented: the game may be stopped in the middle of the next one, whose triangles stay as they are
   (the debugging channel, spec A14) */
int sdlv_save_front(const char *path)
{
    int ok;

    if (!on_gl_thread() || (g_flips == 0 && g_front_presents == 0))
        return 0;
    ok = save_buffer(g_phys[1], path);
    bind_target();
    return ok;
}
#endif

static void present(void)
{
    int cw, ch, vw, vh;

    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    client_size(&cw, &ch);
    if (cw <= 0 || ch <= 0) {
        cw = g_W;
        ch = g_H;
    }
    /* fit g_W:g_H (4:3) into the client area */
    if ((long long)cw * g_H > (long long)ch * g_W) {
        vh = ch;
        vw = (int)((long long)ch * g_W / g_H);
    } else {
        vw = cw;
        vh = (int)((long long)cw * g_H / g_W);
    }
    resolve(g_phys[1]);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glViewport(0, 0, cw, ch);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport((cw - vw) / 2, (ch - vh) / 2, vw, vh);
    glUseProgram(g_prog_present);
    glUniform1i(up_tex, 0);
    glUniform1f(up_gamma, st.gamma > 0.05f ? st.gamma : 1.0f);
    glUniform1i(up_fxaa, g_fxaa);
    glUniform2f(up_rcp, 1.0f / g_RW, 1.0f / g_RH);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glBindTexture(GL_TEXTURE_2D, g_col[g_phys[1]]);
    glBindVertexArray(g_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    SDL_GL_SwapWindow(g_win);
    if (!g_hosted)                  /* nobody reads them; in the SDL build the exe does */
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    bind_target();
}

/* ---- textures ---- */

static unsigned x5(unsigned v) { return (v << 3) | (v >> 2); }
static unsigned x6(unsigned v) { return (v << 2) | (v >> 4); }

/* to 0xAARRGGBB (uploaded as BGRA bytes) */
static int convert(int fmt, const void *src, const unsigned *pal, int n, unsigned *dst)
{
    const unsigned short *s16 = src;
    const unsigned char *s8 = src;
    int i;

    switch (fmt) {
    case 3:     /* 1555 */
    case 0xb:   /* x555 */
        for (i = 0; i < n; i++) {
            unsigned p = s16[i];
            unsigned a = (fmt == 0xb || (p & 0x8000)) ? 0xff : 0;
            dst[i] = (a << 24) | (x5((p >> 10) & 31) << 16) | (x5((p >> 5) & 31) << 8) | x5(p & 31);
        }
        return 1;
    case 4:     /* 565 */
        for (i = 0; i < n; i++) {
            unsigned p = s16[i];
            dst[i] = 0xff000000u | (x5(p >> 11) << 16) | (x6((p >> 5) & 63) << 8) | x5(p & 31);
        }
        return 1;
    case 6:     /* 8888 */
        memcpy(dst, src, (size_t)n * 4);
        return 1;
    case 7:     /* 4444 */
        for (i = 0; i < n; i++) {
            unsigned p = s16[i];
            dst[i] = (((p >> 12) & 15) * 17u << 24) | (((p >> 8) & 15) * 17u << 16) | (((p >> 4) & 15) * 17u << 8)
                     | ((p & 15) * 17u);
        }
        return 1;
    case 8:     /* alpha 4, intensity 4 */
        for (i = 0; i < n; i++) {
            unsigned a = (s8[i] >> 4) * 17u, l = (s8[i] & 15) * 17u;
            dst[i] = (a << 24) | (l << 16) | (l << 8) | l;
        }
        return 1;
    case 2:     /* 8-bit index, ARGB palette */
        if (pal == NULL)
            return 0;
        for (i = 0; i < n; i++)
            dst[i] = pal[s8[i]];
        return 1;
    case 9:     /* alpha 8, index 8 */
        if (pal == NULL)
            return 0;
        for (i = 0; i < n; i++)
            dst[i] = ((unsigned)(s16[i] >> 8) << 24) | (pal[s16[i] & 0xff] & 0xffffff);
        return 1;
    }
    return 0;
}

/* ---- exports ---- */

static void setup_about(void)
{
    memcpy(g_about.magic, "SDL3", 4);
    g_about.size = sizeof(TAbout);
    g_about.version = 0x68;
    g_about.flags = 0x01;
    g_about.tw_min = g_about.th_min = 2;
    g_about.tw_max = g_about.th_max = 256;
    g_about.tw_mul = g_about.th_mul = 1;
    g_about.nfmt = 0xb;
    g_about.fmtcaps = g_fmtcaps;
    g_about.npal = 4;
    g_about.palcaps = g_palcaps;
    g_about.nmodes = NMODES;
    g_about.modes = g_modes;
    memcpy(g_about.name, "SDL3 OpenGL", sizeof("SDL3 OpenGL"));
    g_about.texmem = 256 * 1024 * 1024;
    g_about.memtype = 0x8000;
    g_about.author = "nfs4decomp";
    g_about.dxversion = 6;
}

static void set_defaults(int zbuf)
{
    st.tex = 0;
    st.cull = 1;
    st.bg = 0;
    st.depth = zbuf ? 2 : 0;
    st.shade = 1;
    st.filter = 1;
    st.transp = 2;
    st.clamp = 0;
    st.fogdens = 0;
    st.fogcol = 0xffffffff;
    st.linewidth = 1.0f;
    st.fogon = 0;
    st.fogcurve = 4;
    st.stride = 0x20;
    st.alpharef = 0x10;
    st.zfunc = 3;
    st.gamma = 1.0f;
    st.blend = 0;
    st.zwrite = zbuf ? 1 : 0;
}


EXPORT void *__stdcall THRASH_about(void) { return &g_about; }
EXPORT int __stdcall THRASH_is(void) { return 1; }
EXPORT int __stdcall THRASH_selectdisplay(int n) { (void)n; return 1; }
EXPORT int __stdcall THRASH_restore(void) { return 1; }

EXPORT int __stdcall THRASH_init(void)
{
    char buf[DIR_MAX];

    if (g_ready)
        return 1;
    if (cfg("LOG", buf, sizeof(buf)) != NULL)
        g_log = SDL_IOFromFile(buf, "w");
    if (cfg("VSYNC", buf, sizeof(buf)) != NULL)
        g_vsync = atoi(buf);
    if (cfg("DUMP", buf, sizeof(buf)) != NULL) {
        scopy(g_dump_dir, buf, sizeof(g_dump_dir));
        SDL_CreateDirectory(g_dump_dir);
    }
    if (cfg("DUMP_EVERY", buf, sizeof(buf)) != NULL && atoi(buf) > 0)
        g_dump_every = atoi(buf);
    if (cfg("SCALE", buf, sizeof(buf)) != NULL && atoi(buf) >= 0)
        g_scale_cfg = atoi(buf);
    if (cfg("MSAA", buf, sizeof(buf)) != NULL && atoi(buf) >= 0)
        g_msaa = atoi(buf);
    if (cfg("FXAA", buf, sizeof(buf)) != NULL)
        g_fxaa = atoi(buf) != 0;
    if (cfg("ANISOTROPY", buf, sizeof(buf)) != NULL && atoi(buf) >= 0)
        g_aniso = atoi(buf);
    if (cfg("ALPHA_TO_COVERAGE", buf, sizeof(buf)) != NULL)
        g_a2c = atoi(buf) != 0;
    if (cfg("SMOOTH_IMAGES", buf, sizeof(buf)) != NULL)
        g_smooth = atoi(buf) != 0;
    if (cfg("RENDER", buf, sizeof(buf)) != NULL && sscanf(buf, "%dx%d", &g_render_cfg_w, &g_render_cfg_h) != 2)
        g_render_cfg_w = g_render_cfg_h = 0;
    if (cfg("TEXTURE_CACHE_MB", buf, sizeof(buf)) != NULL && atoi(buf) > 0)
        g_hdlimit = (size_t)atoi(buf) << 20;
    if (cfg("TEXTURE_WAIT", buf, sizeof(buf)) != NULL)
        g_hdwait = atoi(buf) != 0;
    hd_open();
    if (cfg("TEXTURE_DUMP", buf, sizeof(buf)) != NULL) {
        char tag[64] = "";
        SDL_Time now;
        SDL_DateTime d;

        if (cfg("TEXTURE_DUMP_TAG", tag, sizeof(tag)) == NULL && SDL_GetCurrentTime(&now)
            && SDL_TimeToDateTime(now, &d, true))
            snprintf(tag, sizeof(tag), "%04d%02d%02d-%02d%02d%02d", d.year, d.month, d.day, d.hour, d.minute, d.second);
        if (!tp_dump_open(buf, tag))
            fail("texture dump: %s: %s", buf, SDL_GetError());
    }
    /* built into the SDL build (spec R04): SDL is up and the window is the platform's, created with
       SDL_WINDOW_OPENGL (src/platform/sdl_plat.c); its events are the exe's. No COM or affinity: no DirectSound,
       DirectInput or SingleProcAffinity in that build (spec R04, D8) */
    g_hosted = 1;
    g_win = (SDL_Window *)sdlp_sdl_window();
    lg("builtin: window %u, hwnd %p", g_win != NULL ? (unsigned)SDL_GetWindowID(g_win) : 0u, g_hwnd);
    if (g_win == NULL) {
        fail("builtin: no window");
        return 0;
    }
#ifdef NFS4_X87_SHIM
    /* the x87 build of x86-64 (spec R09b, D18): the GL functions, taken by pointer, receive floats in SSE registers
       that this code passes in integer ones; that build is for the null driver (the built-in driver: the build with SSE) */
    fail("builtin: not in the x87 build of x86-64 (use the null driver, or the build with SSE)");
    return 0;
#endif
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    g_ctx = SDL_GL_CreateContext(g_win);
    if (g_ctx == NULL) {
        fail("SDL_GL_CreateContext: %s", SDL_GetError());
        return 0;
    }
    SDL_GL_MakeCurrent(g_win, g_ctx);
    SDL_GL_SetSwapInterval(g_vsync);
    g_gl_thread = SDL_GetCurrentThreadID();
    if (!gl_setup())
        return 0;
    if (g_msaa > 1) {
        GLint ms = 0;
        glGetIntegerv(GL_MAX_SAMPLES, &ms);
        if (g_msaa > ms)
            g_msaa = ms;
    }
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &g_maxtex);
    if (g_maxtex > TP_MAX_SIZE)
        g_maxtex = TP_MAX_SIZE;
    if (SDL_GL_ExtensionSupported("GL_EXT_texture_compression_s3tc"))
        g_texfmts |= 1 << TP_BC1 | 1 << TP_BC3;
    if (SDL_GL_ExtensionSupported("GL_ARB_texture_compression_bptc"))
        g_texfmts |= 1 << TP_BC7;
    if (g_aniso > 0 && SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic")) {
        GLint lim = 1;
        glGetIntegerv(GL_MAX_ANISO_LIMIT, &lim);
        if (g_aniso > lim)
            g_aniso = lim;
        g_aniso_ok = 1;
    }
    lg("mipmaps %d, anisotropy %d", g_aniso > 0, g_aniso_ok ? g_aniso : 1);
    g_ready = 1;
    if (!fb_create(640, 480))
        return 0;
    lg("init ok (SDL %d.%d.%d, vsync %d)", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION, g_vsync);
    return 1;
}

EXPORT int __stdcall THRASH_setvideomode(int mode, int nbuf, int zbuf)
{
    (void)nbuf;
    if (mode < 1 || mode > NMODES || !on_gl_thread())
        return 0;
    flush();
    if (!fb_create(g_modes[mode].w, g_modes[mode].h))
        return 0;
    g_mode = mode;
    set_defaults(zbuf);
    g_clip[0] = g_clip[1] = 0;
    g_clip[2] = g_W;
    g_clip[3] = g_H;
    lg("setvideomode %d: %dx%d, %d buffers, z %d", mode, g_W, g_H, nbuf, zbuf);
    return 1;
}

/* a texture with the storage of its mip levels */
static GLuint tex_new(int w, int h)
{
    GLuint id;
    int lv = 0;

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
    while (g_aniso > 0 && (w > 1 || h > 1)) {
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        glTexImage2D(GL_TEXTURE_2D, ++lv, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, lv);
    return id;
}

EXPORT int __stdcall THRASH_talloc(int w, int h, int fmt, int palfmt, int nmips)
{
    TTex *t;

    if (!on_gl_thread() || w <= 0 || h <= 0 || w > 4096 || h > 4096)
        return 0;
    if (fmt >= 0 && fmt < 16 && !g_fmt_seen[fmt]) {
        g_fmt_seen[fmt] = 1;
        lg("talloc: first texture of format %d (%dx%d, palfmt %d, mips %d)", fmt, w, h, palfmt, nmips);
    }
    if (g_ntex == g_captex) {
        int cap = g_captex ? g_captex * 2 : 1024;
        TTex *nt = realloc(g_tex, cap * sizeof(TTex));
        if (nt == NULL)
            return 0;
        g_tex = nt;
        g_captex = cap;
    }
    flush();
    t = &g_tex[g_ntex++];
    t->w = w;
    t->h = h;
    t->fmt = fmt;
    t->cutout = 0;
    t->cut_id = 0;
    t->hash = 0;
    t->hd = NULL;
    t->rec = -1;
    t->uploads = 0;
    t->id = tex_new(w, h);
    return g_ntex;
}

/* g_conv to every level of a texture; destroys g_conv */
static void tex_upload(GLuint id, int w, int h)
{
    int lv = 0;

    glBindTexture(GL_TEXTURE_2D, id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, g_conv);
    while (g_aniso > 0 && (w > 1 || h > 1)) {
        tp_mip_half(g_conv, g_conv, w, h);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        glTexSubImage2D(GL_TEXTURE_2D, ++lv, 0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, g_conv);
    }
}

static TPainted *g_painted;
static int g_npainted, g_cappainted;

static const TPainted *painted_find(Uint64 hash)
{
    int i;

    for (i = g_npainted - 1; i >= 0; i--)
        if (g_painted[i].hash == hash)
            return &g_painted[i];
    return NULL;
}

void sdlv_tex_painted(const unsigned char *src, int src_w, int src_h, int flip_x, int flip_y, const unsigned char *tint0,
                      const unsigned char *tint1, const unsigned char *tint2, const unsigned char *tint3,
                      const unsigned short *img, int w, int h)
{
    TPainted *p;
    unsigned *px;
    Uint64 hash;
    int x, y;

    if (!g_ready || (!g_hdpacks && !tp_dump_on()) || src_w <= 0 || src_h <= 0)
        return;
    px = malloc(((size_t)src_w * src_h + (size_t)w * h) * 4);
    if (px == NULL)
        return;
    convert(3, img, NULL, w * h, px);
    hash = tp_hash(w, h, px);
    if (painted_find(hash) == NULL) {
        if (g_npainted == g_cappainted) {
            int cap = g_cappainted ? g_cappainted * 2 : 64;
            TPainted *n = realloc(g_painted, cap * sizeof(TPainted));
            if (n == NULL) {
                free(px);
                return;
            }
            g_painted = n;
            g_cappainted = cap;
        }
        /* as the texture stands: the first row at the top */
        for (y = 0; y < src_h; y++) {
            const unsigned char *row = src + (size_t)(flip_y ? src_h - 1 - y : y) * src_w * 4;
            for (x = 0; x < src_w; x++)
                memcpy(&px[(size_t)y * src_w + x], row + (size_t)(flip_x ? src_w - 1 - x : x) * 4, 4);
        }
        p = &g_painted[g_npainted++];
        p->hash = hash;
        p->src = tp_hash(src_w, src_h, px);
        memcpy(p->paint.tint[0], tint0, 4);
        memcpy(p->paint.tint[1], tint1, 4);
        memcpy(p->paint.tint[2], tint2, 4);
        memcpy(p->paint.tint[3], tint3, 4);
        p->rec = tp_dump_on() ? tp_dump_texture(p->src, src_w, src_h, px, TPD_PAINT) : -1;
    }
    free(px);
}

/* a new content (g_conv) of a texture: its identity and its place in the dump. A texture that changes again and again is
   a movie or the like: its frames are not worth a file each */
static void tex_identify(TTex *t)
{
    Uint64 hash = tp_hash(t->w, t->h, g_conv);
    const TPainted *p;

    if (t->uploads != 0 && hash == t->hash)
        return;
    t->hash = hash;
    t->uploads++;
    p = painted_find(hash);
    hd_find(t);
    if (!tp_dump_on())
        return;
    if (p != NULL) {
        t->rec = p->rec;
        return;
    }
    if (t->uploads > 2) {
        tp_dump_animated(t->rec);
        return;
    }
    t->rec = tp_dump_texture(hash, t->w, t->h, g_conv, t->fmt == 4 && t->w == 32 && t->h == 32 ? TPD_TILE : 0);
}

EXPORT int __stdcall THRASH_tupdate(int h, void *pixels, unsigned *pal)
{
    TTex *t = tex_get(h);
    size_t n;

    if (!on_gl_thread() || t == NULL || pixels == NULL)
        return 0;
    n = (size_t)t->w * t->h;
    if (n > g_convcap) {
        free(g_conv);
        g_conv = malloc(n * 4);
        g_convcap = g_conv ? n : 0;
        if (g_conv == NULL)
            return 0;
    }
    if (!convert(t->fmt, pixels, pal, (int)n, g_conv)) {
        fail("tupdate: format %d not supported", t->fmt);
        return 0;
    }
    flush();
    t->cutout = tp_alpha_kind(g_conv, t->w, t->h) == TP_CUTOUT;
    if (tp_dump_on() || g_hdpacks)
        tex_identify(t);
    tex_upload(t->id, t->w, t->h);
    if (t->cutout && g_a2c != 0 && g_msaa > 1) {
        if (t->cut_id == 0)
            t->cut_id = tex_new(t->w, t->h);
        convert(t->fmt, pixels, pal, (int)n, g_conv);   /* again: the mipmaps were made in place */
        tp_bleed_edges(g_conv, t->w, t->h);
        tex_upload(t->cut_id, t->w, t->h);
    }
    return h;
}

EXPORT int __stdcall THRASH_treset(void)
{
    int i;

    if (!on_gl_thread())
        return 1;
    flush();
    tp_dump_write();
    for (i = 0; i < g_ntex; i++)
        if (g_tex[i].id)
            glDeleteTextures(1, &g_tex[i].id);
    for (i = 0; i < g_ntex; i++)
        if (g_tex[i].cut_id)
            glDeleteTextures(1, &g_tex[i].cut_id);
    g_ntex = 0;
    st.tex = 0;
    return 1;
}

EXPORT int __stdcall THRASH_setstate(unsigned state, intptr_t v)   /* v: pointer-sized (0x13, 0x19 carry pointers) */
{
    float f;

#define CHANGE(field, val) do { if (st.field != (val)) { flush(); st.field = (val); } } while (0)
    switch (state) {
    case 1:
        if (!g_ready) { st.tex = v; return 1; }
        CHANGE(tex, v);
        return 1;
    case 2:
        if (v < 0 || v > 2)
            return 0;
        st.cull = v;    /* applied per primitive, before batching */
        return 1;
    case 3:
        st.bg = (unsigned)v;
        return 1;
    case 4:
        if (v < 0 || v > 2)
            return 0;
        CHANGE(depth, v);
        CHANGE(zwrite, v != 0);
        return 1;
    case 5: case 8: case 9: case 0xb: case 0xc: case 0x18: case 0x66: case 0x2c: case 0x12:
        return 1;
    case 6:
        CHANGE(shade, v);
        return 1;
    case 7:
        if (v < 0 || v > 2)
            return 0;
        CHANGE(filter, v);
        if (v != 0)
            image_end();
        return 1;
    case 10:
        if (v != 0 && v != 2)
            return 0;
        CHANGE(transp, v);
        return 1;
    case 0xd:
        if (v < 0 || v > 2)
            return 0;
        CHANGE(clamp, v);
        return 1;
    case 0xe:
        if (v == 0)
            f = 0;
        else if (v > 0 && v <= 0xfff)
            f = 1.0f / v;
        else
            memcpy(&f, &v, 4);
        CHANGE(fogdens, f);
        return 1;
    case 0xf:
        CHANGE(fogcol, (unsigned)v);
        return 1;
    case 0x10:
        st.linewidth = (float)v;
        return 1;
    case 0x13:
        if (v == 0)
            memset(g_callbacks, 0, sizeof(g_callbacks));
        else
            memcpy(g_callbacks, (void *)(size_t)v, sizeof(g_callbacks));
        return 1;
    case 0x15:
        if (v == 0 || v == 1)
            CHANGE(fogon, v);
        else if (v == 2 || v == 4 || v == 8)
            CHANGE(fogcurve, v);
        else
            return 0;
        return 1;
    case 0x19:
        g_hwnd = (void *)(size_t)v;
        return 1;
    case 0x1e:
        if (v < (int)sizeof(TVert))
            return 0;
        st.stride = v;
        return 1;
    case 0x1f:
        g_about.version = (v >= 0x68 && v <= 0x6a) ? v : 0x6a;
        return 1;
    case 0x24:
        if (v < 0 || v > 255)
            return 0;
        CHANGE(alpharef, v);
        return 1;
    case 0x28:
        if (v < 0 || v > 7)
            return 0;
        CHANGE(zfunc, v);
        return 1;
    case 0x2e: case 0x65:
        memcpy(&f, &v, 4);
        if (!(f >= 0.0f && f <= 4.0f))
            return 0;
        st.gamma = f;   /* applied when presenting */
        return 1;
    case 0x38: case 0x68:
        if (v < 0 || v > 3)
            return 0;
        CHANGE(blend, v);
        return 1;
    case 0x39: case 0x6a:
        CHANGE(zwrite, v != 0);
        return 1;
    }
#undef CHANGE
    return 0;   /* as the hardware drivers: 0x25 (no poll timer), software-only states, unknown */
}

EXPORT int __stdcall THRASH_settexture(int h) { return THRASH_setstate(1, h); }

EXPORT int __stdcall THRASH_clip(int x0, int y0, int x1, int y1)
{
    g_clip[0] = x0 < 0 ? 0 : x0;
    g_clip[1] = y0 < 0 ? 0 : y0;
    g_clip[2] = x1 > g_W ? g_W : x1;
    g_clip[3] = y1 > g_H ? g_H : y1;
    return 1;
}

EXPORT int __stdcall THRASH_window(int n)
{
    if (n < 0 || n > 2)
        return 0;
    if (g_ready && n != g_cur_win)
        flush();
    g_cur_win = n;
    return 1;
}

EXPORT int __stdcall THRASH_clearwindow(void)
{
    if (!on_gl_thread())
        return 1;
    flush();
    bind_target();
    if (g_clip[2] > g_clip[0] && g_clip[3] > g_clip[1]) {
        glEnable(GL_SCISSOR_TEST);
        glScissor(rx(g_clip[0]), ry(g_clip[1]), rx(g_clip[2]) - rx(g_clip[0]), ry(g_clip[3]) - ry(g_clip[1]));
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(((st.bg >> 16) & 0xff) / 255.0f, ((st.bg >> 8) & 0xff) / 255.0f, (st.bg & 0xff) / 255.0f, 1.0f);
        glClearDepth(1.0);
        glDepthMask(GL_TRUE);
        glClear(GL_COLOR_BUFFER_BIT | (st.depth ? GL_DEPTH_BUFFER_BIT : 0));
        glDisable(GL_SCISSOR_TEST);
    }
    return 1;
}

EXPORT int __stdcall THRASH_flushwindow(void)
{
    if (on_gl_thread())
        flush();
    return 1;
}

EXPORT int __stdcall THRASH_idle(void) { return 1; }

EXPORT int __stdcall THRASH_pageflip(void)
{
    int t;

    if (!on_gl_thread())
        return 1;
    flush();
    t = g_phys[1];
    g_phys[1] = g_phys[2];
    g_phys[2] = t;
    g_flips++;
    if (g_dump_dir[0] && g_flips % g_dump_every == 0)
        dump_frame("frame", g_flips);
    present();
    hd_keys();
    if (g_hdpacks)
        hd_pump(0);
#ifdef NFS4_HEADLESS
    hl_frame_shown();
#endif
    return 1;
}

EXPORT int __stdcall THRASH_sync(int n)
{
    (void)n;
    if (on_gl_thread()) {
        flush();
        glFinish();
    }
    return 1;
}

EXPORT void *__stdcall THRASH_lockwindow(void)
{
    int w = g_cur_win == 2 ? 2 : 1;

    if (!on_gl_thread() || g_locked)
        return NULL;
    flush();
    lock_toggle(1);
    read_game(g_phys[w], 0, 0, g_W, g_H);
    glReadPixels(0, 0, g_W, g_H, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, g_lockbuf[w]);
    memcpy(g_lockorig[w], g_lockbuf[w], (size_t)g_W * g_H * 2);
    bind_target();
    g_locked = w;
    return &g_lock[w];
}

EXPORT int __stdcall THRASH_unlockwindow(void *lk)
{
    int w = g_locked;

    if (lk == NULL || w == 0)
        return 1;
    /* only the pixels the game changed go back (scaled up); the rest keeps the render resolution */
    write_game(g_phys[w], 0, 0, g_W, g_H, g_lockbuf[w], g_lockorig[w], g_W);
    g_locked = 0;
    if (w == 1) {
        present();      /* the movies write the front buffer and never flip */
        g_front_presents++;
        if (g_dump_dir[0] && g_front_presents % g_dump_every == 0)
            dump_frame("front", g_front_presents);
    }
    lock_toggle(0);
#ifdef NFS4_HEADLESS
    if (w == 1)
        hl_frame_shown();
#endif
    return 1;
}

static int rect_ok(int x, int y, int w, int h)
{
    return x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= g_W && y + h <= g_H;
}

EXPORT int __stdcall THRASH_readrect(int x, int y, int w, int h, void *buf)
{
    int win = g_cur_win == 2 ? 2 : 1;

    if (!on_gl_thread() || buf == NULL || !rect_ok(x, y, w, h))
        return 0;
    flush();
    lock_toggle(1);
    read_game(g_phys[win], x, y, w, h);
    glReadPixels(x, y, w, h, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, buf);
    bind_target();
    lock_toggle(0);
    {
        /* the log tells what the game read (the lens flare samples the sun 2x2 every 8 frames; the screenshot
           reads the whole front): the first calls, then a count every 256 */
        static unsigned int calls, lit;
        const unsigned short *px = buf;
        int i, any = 0;

        for (i = 0; i < w * h && !any; i++)
            any = px[i] != 0;
        calls++;
        lit += any;
        if (calls <= 3 || calls % 256 == 0)
            lg("readrect %lu (flip %lu): window %d (%d,%d %dx%d), first pixel %04x; %lu of %lu with a pixel not 0",
               (unsigned long)calls, (unsigned long)g_flips, win, x, y, w, h, px[0], (unsigned long)lit,
               (unsigned long)calls);
    }
    return 1;
}

EXPORT int __stdcall THRASH_writerect(int x, int y, int w, int h, void *buf)
{
    int win = g_cur_win == 2 ? 2 : 1;

    if (!on_gl_thread() || buf == NULL || !rect_ok(x, y, w, h))
        return 0;
    flush();
    lock_toggle(1);
    write_game(g_phys[win], x, y, w, h, buf, NULL, w);
    lock_toggle(0);
    return 1;
}

/* ---- primitives ---- */

EXPORT void __stdcall THRASH_drawtri(TVert *a, TVert *b, TVert *c)
{
    if (on_gl_thread())
        tri(a, b, c);
}

EXPORT void __stdcall THRASH_drawquad(TVert *a, TVert *b, TVert *c, TVert *d)
{
    if (on_gl_thread())
        quad(a, b, c, d);
}

EXPORT void __stdcall THRASH_drawline(TVert *a, TVert *b)
{
    if (on_gl_thread())
        line(a, b);
}

EXPORT void __stdcall THRASH_drawpoint(TVert *a)
{
    if (on_gl_thread())
        point(a);
}

/* @8 variants: n primitives over contiguous 0x20-byte vertices. The game pushes 3 arguments to drawtrifan; the
   caller restores ESP itself. */
EXPORT void __stdcall THRASH_drawtrifan(int n, TVert *v)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++)
        tri(&v[0], &v[i + 1], &v[i + 2]);
}

EXPORT void __stdcall THRASH_drawtristrip(int n, TVert *v)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++) {
        if (i & 1)
            tri(&v[i], &v[i + 2], &v[i + 1]);
        else
            tri(&v[i], &v[i + 1], &v[i + 2]);
    }
}

EXPORT void __stdcall THRASH_drawlinestrip(int n, TVert *v)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++)
        line(&v[i], &v[i + 1]);
}

EXPORT void __stdcall THRASH_drawpointstrip(int n, TVert *v)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++)
        point(&v[i]);
}

/* mesh variants: n primitives, int32 indices into vbase with the stride of setstate 0x1e */
EXPORT void __stdcall THRASH_drawquadmesh(int n, void *vb, int *idx)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++, idx += 4)
        quad(VI(vb, idx, 0), VI(vb, idx, 1), VI(vb, idx, 2), VI(vb, idx, 3));
}

EXPORT void __stdcall THRASH_drawtrimesh(int n, void *vb, int *idx)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++, idx += 3)
        tri(VI(vb, idx, 0), VI(vb, idx, 1), VI(vb, idx, 2));
}

EXPORT void __stdcall THRASH_drawlinemesh(int n, void *vb, int *idx)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++, idx += 2)
        line(VI(vb, idx, 0), VI(vb, idx, 1));
}

EXPORT void __stdcall THRASH_drawpointmesh(int n, void *vb, int *idx)
{
    int i;

    if (!on_gl_thread())
        return;
    for (i = 0; i < n; i++, idx++)
        point(VI(vb, idx, 0));
}

/* ---- the exports of the built-in driver, by the DLL's decorated names (spec R04, D9) ---- */

static const struct { const char *name; void *fn; } k_exports[] = {
#define E(n, b) { "_THRASH_" #n "@" #b, (void *)THRASH_##n }
    E(about, 0), E(clearwindow, 0), E(clip, 16), E(drawline, 8), E(drawlinemesh, 12), E(drawlinestrip, 8),
    E(drawpoint, 4), E(drawpointstrip, 8), E(drawpointmesh, 12), E(drawquad, 16), E(drawquadmesh, 12),
    E(drawtri, 12), E(drawtrifan, 8), E(drawtrimesh, 12), E(drawtristrip, 8), E(flushwindow, 0), E(idle, 0),
    E(init, 0), E(is, 0), E(lockwindow, 0), E(pageflip, 0), E(readrect, 20), E(restore, 0), E(selectdisplay, 4),
    E(setstate, 8), E(settexture, 4), E(setvideomode, 12), E(sync, 4), E(talloc, 20), E(treset, 0),
    E(tupdate, 12), E(unlockwindow, 4), E(window, 4), E(writerect, 20)
#undef E
};

void *sdlv_thrash_proc(const char *name)
{
    static int started;
    size_t i;

    if (!started) {             /* what the DLL's DllMain does on attach */
        started = 1;
        setup_about();
        set_defaults(0);
    }
    for (i = 0; i < sizeof(k_exports) / sizeof(k_exports[0]); i++)
        if (SDL_strcmp(k_exports[i].name, name) == 0)
            return k_exports[i].fn;
    return NULL;
}
