/* nullthrash: THRASH render driver that draws nothing, for the headless mode (tests without GPU).
   Built into the headless exe since spec R10a (D17), as the video driver of src/platform/sdl_video.c: the game finds its
   functions by name through sdly_thrash_proc (nullthrash_proc). Until then it was a DLL, drivers/null/nullthra.dll
   with a thrash.ini (spec R08b D30); the game reads the same from the built-in branch of seg134 (Type=d3d,
   FogSupport=1). Selected with ThrashDriver=null in the headless ini.
   The contract (what the game reads back from each export) is in docs/testing.md (the headless mode).
   - about(): static caps struct: one 640x480x16 4:3 mode (index 1; the table is 1-based), formats 3/4/6/7,
     16 MB of texture memory.
   - lockwindow(): real, writable 640x480 565 buffers (the game draws 2D into them); one per window (1 front, 2 back).
   - talloc(): unique handles from 1 (never 0 or -1); the game never dereferences them.
   - readrect(): 0 = no sample (no sun flare), so nothing depends on buffer contents.
   - setstate(0x25): 0 (no periodic poll timer); every other state 1.
   Optional: NULLTHRASH_LOG=<file> writes the call counts at exit.
   Render hash (channel R of the headless trace, src/headless/headless.c): everything the game hands the driver goes into
   a running hash: the vertices of every draw call (0x20 bytes each; the mesh calls with the stride of setstate 0x1e),
   setstate/settexture/clip/window/clearwindow, the texels and palette of every tupdate (size from the talloc of the
   handle: all mip levels, contiguous) and the 2D buffer at every unlockwindow (what the game drew into it).
   nullthrash_take hands the hash and the counts since the last take and starts over. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>

#include "plat_cc.h"
#define EXPORT static   /* found by name through nullthrash_proc (below) */

#define NT_W   640
#define NT_H   480
#define NT_FMT 4            /* lockwindow format code: 4 = 16 bpp 565 */

/* the THRASH_about() struct; only the offsets the game reads are named. On x86-64 (spec R09b, D15) the layout of
   i686 stays, with a 4-byte marker where each pointer was, and the pointers go to an appendix after the i686 size,
   aligned to 8, in the order of their offsets: where the game finds them (PSLOT) */
#define NT_PTR(t, name) uint32_t _p32_##name
typedef struct NtMode {
    int w, h, bpp, r0c, flags, maxbuf, maxbufz, r1c, r20, r24;  /* 0x28 bytes */
} NtMode;

typedef struct NtAbout {
    char magic[4];          /* +0x00: "XFD3"/"2FD3" set g_thrash_is_fx; anything else is fine */
    int r04, r08, r0c;
    int tmin_a, tmax_a;     /* +0x10, +0x14: texture size limits (the game uses max/min of the two pairs) */
    int r18;
    int tmin_b, tmax_b;     /* +0x1c, +0x20 */
    int r24, r28;
    int nfmt;               /* +0x2c: last index of fmtcaps */
    NT_PTR(int *, fmtcaps); /* +0x30: per format code: bit0 supported, bit2 not for transparency */
    int npal;               /* +0x34: last index of palcaps */
    NT_PTR(int *, palcaps); /* +0x38 */
    int nmodes;             /* +0x3c */
    NT_PTR(NtMode *, modes); /* +0x40: modes[1..nmodes] */
    char name[0x2c];        /* +0x44 */
    int texmem;             /* +0x70 */
    int memflags;           /* +0x74: (& 0xf) == 1 -> fixed 8 MB; bit 0x8000 -> 256 car textures, 8888 */
    int *fmtcaps;           /* the appendix (+0x78) */
    int *palcaps;
    NtMode *modes;
} NtAbout;

/* 12 entries at least: the texture code indexes up to 0xb without checking nfmt */
static int nt_fmtcaps[16] = { 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 0 };
static int nt_palcaps[8] = { 0, 0, 0, 0, 1 };
static NtMode nt_modes[2] = {
    { 0 },
    { NT_W, NT_H, 16, 0, 1, 3, 3, 0, 0, 0 },
};
static NtAbout nt_about;

typedef struct NtLock {
    NT_PTR(void *, pixels); /* +0x00 */
    int pitch, fmt, w, h;
    void *pixels;           /* the appendix (+0x18) */
} NtLock;
static unsigned short *nt_fb[3];
static NtLock nt_lock[3];
static int nt_window;
static int nt_tex_next = 1;

enum { C_ABOUT, C_INIT, C_SETMODE, C_TALLOC, C_TUPDATE, C_TRESET, C_SETSTATE, C_PAGEFLIP, C_LOCK, C_READRECT,
       C_QUAD, C_QUADMESH, C_TRI, C_TRIMESH, C_FAN, C_LINE, C_OTHER, C_N };
static const char *nt_cname[C_N] = { "about", "init", "setvideomode", "talloc", "tupdate", "treset", "setstate",
    "pageflip", "lockwindow", "readrect", "drawquad", "drawquadmesh", "drawtri", "drawtrimesh", "drawtrifan",
    "drawline", "other" };
static unsigned int nt_count[C_N];

/* ---- render hash ---- */
/* one hash per kind of input, so a difference tells what changed: vertices (and the draw calls), textures
   (talloc/tupdate/treset), the 2D buffers, the state calls (setstate/settexture/clip/window/clear/pageflip) */
enum { H_V, H_T, H_2, H_S, H_N };
typedef struct NtTake { unsigned int h[H_N], frames, prims, verts, texbytes, locks; } NtTake;
static NtTake nt_acc;
static int nt_stride = 0x20;                /* setstate 0x1e: vertex stride of the mesh calls */
#define NT_MAXTEX 16384
static struct { short w, h, fmt, mips; } nt_tex[NT_MAXTEX];

static void nt_hash(int k, const void *p, unsigned int n)
{
    const unsigned char *b = p;
    unsigned int h = nt_acc.h[k], w;

    for (; n >= 4; n -= 4, b += 4) {
        w = (unsigned int)b[0] | ((unsigned int)b[1] << 8) | ((unsigned int)b[2] << 16) | ((unsigned int)b[3] << 24);
        h = (h ^ w) * 16777619U;
    }
    for (; n > 0; n--, b++)
        h = (h ^ *b) * 16777619U;
    nt_acc.h[k] = h;
}

/* NULLTHRASH_CALLFRAME=<n> (with NULLTHRASH_FRAMELOG): every call of frame n (the one that pageflip number n ends)
   and its vertices go to <framelog>.calls, to find the first call where two runs part */
static FILE *nt_calllog;
static int nt_callframe = -1;
static unsigned int nt_count_flips(void);

static int nt_logging(void)
{
    return nt_calllog != NULL && (int)nt_count_flips() + 1 == nt_callframe;
}

static void nt_hash2(int k, unsigned int tag, unsigned int a, unsigned int b)
{
    unsigned int v[3];

    if (nt_logging())
        fprintf(nt_calllog, "call %d %x %x %x\n", k, tag, a, b);
    v[0] = tag;
    v[1] = a;
    v[2] = b;
    nt_hash(k, v, sizeof(v));
}

/* a vertex: x y z oow color, the low byte of +0x14 (the game's clip outcode, thrashed_compute_vertex_outcodes; the
   game never writes the other three bytes, which hold whatever was in memory), u v */
static void nt_hash_vert(const void *v)
{
    unsigned int w[8];

    if (v != NULL) {
        memcpy(w, v, sizeof(w));
        w[5] &= 0xff;
        nt_hash(H_V, w, sizeof(w));
        if (nt_logging())
            fprintf(nt_calllog, "  v %.9g %.9g %.9g %.9g %08x %02x %.9g %.9g\n", ((float *)w)[0], ((float *)w)[1],
                    ((float *)w)[2], ((float *)w)[3], w[4], w[5], ((float *)w)[6], ((float *)w)[7]);
    }
    nt_acc.verts++;
}

/* setstate values that are handles or pointers (window, callbacks, malloc/free, tables, span function:
   docs/platform/video-driver-contract.md, section 3): they change from run to run, so only the state number goes into the hash */
static int nt_state_is_pointer(int state)
{
    switch (state) {
    case 0x12: case 0x13: case 0x19: case 0x1a: case 0x1c: case 0x20: case 0x21: case 0x27: case 0x69: case 0x2bd:
        return 1;
    }
    return 0;
}

/* n primitives of k vertices each through an index array (the mesh calls) */
static void nt_hash_mesh(unsigned int tag, int n, const char *vbase, const int *idx, int k)
{
    int i;

    nt_hash2(H_V, tag, (unsigned int)n, (unsigned int)nt_stride);
    if (n <= 0 || vbase == NULL || idx == NULL)
        return;
    for (i = 0; i < n * k; i++)
        nt_hash_vert(vbase + idx[i] * nt_stride);
    nt_acc.prims += (unsigned int)n;
}

/* contiguous vertices (the @8 calls): nv vertices, 0x20 apart */
static void nt_hash_strip(unsigned int tag, int n, const char *v, int nv)
{
    int i;

    nt_hash2(H_V, tag, (unsigned int)n, 0);
    if (n <= 0 || v == NULL)
        return;
    for (i = 0; i < nv; i++)
        nt_hash_vert(v + i * 0x20);
    nt_acc.prims += (unsigned int)n;
}

/* bytes per texel of a texture format code (docs/platform/video-driver-contract.md, 4.3); 0 when unknown */
static int nt_bpp(int fmt)
{
    switch (fmt) {
    case 2: case 8: return 1;
    case 3: case 4: case 7: case 9: case 0xb: return 2;
    case 6: return 4;
    }
    return 0;
}

void nullthrash_take(void *out)
{
    if (out != NULL)
        *(NtTake *)out = nt_acc;
    memset(&nt_acc, 0, sizeof(nt_acc));
}

static void nt_setup(void)
{
    int i;

    memcpy(nt_about.magic, "NULL", 4);
    nt_about.tmin_a = nt_about.tmin_b = 2;
    nt_about.tmax_a = nt_about.tmax_b = 256;
    nt_about.nfmt = 0xb;
    nt_about.fmtcaps = nt_fmtcaps;
    nt_about.npal = 4;
    nt_about.palcaps = nt_palcaps;
    nt_about.nmodes = 1;
    nt_about.modes = nt_modes;
    strcpy(nt_about.name, "Null THRASH driver");
    nt_about.texmem = 16 * 1024 * 1024;
    nt_about.memflags = 0;
    for (i = 1; i <= 2; i++) {
        nt_fb[i] = calloc(NT_W * NT_H, 2);
        nt_lock[i].pixels = nt_fb[i];
        nt_lock[i].pitch = NT_W * 2;
        nt_lock[i].fmt = NT_FMT;
        nt_lock[i].w = NT_W;
        nt_lock[i].h = NT_H;
    }
}

static void nt_report(void)
{
    char *path = getenv("NULLTHRASH_LOG");
    FILE *f;
    int i;

    if (path == NULL || (f = fopen(path, "w")) == NULL)
        return;
    for (i = 0; i < C_N; i++)
        fprintf(f, "%s\t%u\n", nt_cname[i], nt_count[i]);
    fprintf(f, "textures\t%d\n", nt_tex_next - 1);
    fclose(f);
}


EXPORT void *__stdcall THRASH_about(void) { nt_count[C_ABOUT]++; return &nt_about; }
EXPORT int __stdcall THRASH_is(void) { return 1; }
EXPORT int __stdcall THRASH_init(void) { nt_count[C_INIT]++; return 1; }
EXPORT int __stdcall THRASH_restore(void) { return 1; }
EXPORT int __stdcall THRASH_selectdisplay(int n) { (void)n; return 1; }
EXPORT int __stdcall THRASH_setvideomode(int mode, int bufs, int zbuf)
{
    (void)bufs; (void)zbuf;
    nt_count[C_SETMODE]++;
    return mode >= 1 && mode <= nt_about.nmodes;
}

EXPORT int __stdcall THRASH_talloc(int w, int h, int fmt, int palfmt, int x)
{
    (void)palfmt;
    nt_count[C_TALLOC]++;
    nt_hash2(H_T, 0x7a110c, (unsigned int)w | ((unsigned int)h << 16), (unsigned int)fmt | ((unsigned int)x << 8));
    if (nt_tex_next < NT_MAXTEX) {
        nt_tex[nt_tex_next].w = (short)w;
        nt_tex[nt_tex_next].h = (short)h;
        nt_tex[nt_tex_next].fmt = (short)fmt;
        nt_tex[nt_tex_next].mips = (short)(x & 0xffff);
    }
    return nt_tex_next++;
}
EXPORT int __stdcall THRASH_tupdate(int tex, void *pixels, void *pal)
{
    int l, w, h;
    unsigned int n = 0;

    nt_count[C_TUPDATE]++;
    nt_hash2(H_T, 0x7d, (unsigned int)tex, (pixels != NULL) | ((pal != NULL) << 1));
    if (pixels != NULL && tex > 0 && tex < NT_MAXTEX && nt_bpp(nt_tex[tex].fmt) != 0) {
        w = nt_tex[tex].w;
        h = nt_tex[tex].h;
        for (l = 0; l <= nt_tex[tex].mips && l < 12; l++) {
            n += (unsigned int)(w > 0 ? w : 1) * (unsigned int)(h > 0 ? h : 1) * (unsigned int)nt_bpp(nt_tex[tex].fmt);
            w >>= 1;
            h >>= 1;
        }
        nt_hash(H_T, pixels, n);
        nt_acc.texbytes += n;
    }
    if (pal != NULL) {
        nt_hash(H_T, pal, 256 * 4);
        nt_acc.texbytes += 256 * 4;
    }
    return tex;
}
EXPORT int __stdcall THRASH_treset(void) { nt_count[C_TRESET]++; nt_hash2(H_T, 0x7e, 0, 0); nt_tex_next = 1; return 1; }
EXPORT int __stdcall THRASH_settexture(int tex) { nt_hash2(H_S, 0x5e7, (unsigned int)tex, 0); return 1; }
EXPORT int __stdcall THRASH_setstate(int state, intptr_t value)
{
    nt_count[C_SETSTATE]++;
    nt_hash2(H_S, 0x57a7e, (unsigned int)state, nt_state_is_pointer(state) ? 0 : (unsigned int)value);
    if (state == 0x1e && value > 0)
        nt_stride = value;
    return state == 0x25 ? 0 : 1;
}
EXPORT int __stdcall THRASH_clip(int x0, int y0, int x1, int y1)
{
    nt_hash2(H_S, 0xc1, (unsigned int)x0 | ((unsigned int)y0 << 16), (unsigned int)x1 | ((unsigned int)y1 << 16));
    return 1;
}

EXPORT int __stdcall THRASH_window(int n) { nt_hash2(H_S, 0x3d, (unsigned int)n, 0); nt_window = (n == 1 || n == 2) ? n : 0; return 1; }
EXPORT int __stdcall THRASH_clearwindow(void) { nt_hash2(H_S, 0xc7, (unsigned int)nt_window, 0); return 1; }
EXPORT int __stdcall THRASH_flushwindow(void) { return 1; }
EXPORT int __stdcall THRASH_idle(void) { return 1; }
/* NULLTHRASH_FRAMELOG=<file>: one line per frame with the running call counts and the frame's hashes, to find the
   first frame and the kind of call where two runs part */
static FILE *nt_framelog;
static int nt_framelog_tried;

static unsigned int nt_count_flips(void)
{
    return nt_count[C_PAGEFLIP];
}

EXPORT int __stdcall THRASH_pageflip(void)
{
    int i;

    nt_count[C_PAGEFLIP]++;
    nt_hash2(H_S, 0xf1, 0, 0);
    nt_acc.frames++;
    if (!nt_framelog_tried) {
        char *path = getenv("NULLTHRASH_FRAMELOG"), *cf = getenv("NULLTHRASH_CALLFRAME"), buf[260];
        nt_framelog_tried = 1;
        if (path != NULL) {
            nt_framelog = fopen(path, "w");
            if (cf != NULL && strlen(path) < 260 - 8) {
                nt_callframe = atoi(cf);
                sprintf(buf, "%s.calls", path);
                nt_calllog = fopen(buf, "w");
            }
        }
    }
    if (nt_framelog != NULL) {
        fprintf(nt_framelog, "%u", nt_count[C_PAGEFLIP]);
        for (i = 0; i < C_N; i++)
            fprintf(nt_framelog, " %s %u", nt_cname[i], nt_count[i]);
        fprintf(nt_framelog, " | %08x %08x %08x %08x\n", nt_acc.h[H_V], nt_acc.h[H_T], nt_acc.h[H_2],
                nt_acc.h[H_S]);
    }
    return 1;
}
EXPORT int __stdcall THRASH_sync(int n) { (void)n; return 0; }
EXPORT void *__stdcall THRASH_lockwindow(void)
{
    nt_count[C_LOCK]++;
    return nt_window ? &nt_lock[nt_window] : &nt_lock[2];
}
/* what the game drew into the 2D buffer it had locked */
EXPORT int __stdcall THRASH_unlockwindow(void *lk)
{
    NtLock *l = lk;

    if (l != NULL && l->pixels != NULL) {
        nt_hash2(H_2, 0x10c, (unsigned int)(l - nt_lock), 0);
        nt_hash(H_2, l->pixels, (unsigned int)l->pitch * (unsigned int)l->h);
        nt_acc.locks++;
    }
    return 1;
}
EXPORT int __stdcall THRASH_readrect(int x, int y, int w, int h, void *buf)
{
    (void)x; (void)y; (void)w; (void)h; (void)buf;
    nt_count[C_READRECT]++;
    return 0;
}
EXPORT int __stdcall THRASH_writerect(int x, int y, int w, int h, void *buf) { (void)x; (void)y; (void)w; (void)h; (void)buf; return 0; }

EXPORT void __stdcall THRASH_drawpoint(void *a) { nt_count[C_OTHER]++; nt_hash2(H_V, 0xd1, 1, 0); nt_hash_vert(a); nt_acc.prims++; }
EXPORT void __stdcall THRASH_drawline(void *a, void *b) { nt_count[C_LINE]++; nt_hash2(H_V, 0xd2, 2, 0); nt_hash_vert(a); nt_hash_vert(b); nt_acc.prims++; }
EXPORT void __stdcall THRASH_drawtri(void *a, void *b, void *c)
{
    nt_count[C_TRI]++;
    nt_hash2(H_V, 0xd3, 3, 0);
    nt_hash_vert(a);
    nt_hash_vert(b);
    nt_hash_vert(c);
    nt_acc.prims++;
}
EXPORT void __stdcall THRASH_drawquad(void *a, void *b, void *c, void *d)
{
    nt_count[C_QUAD]++;
    nt_hash2(H_V, 0xd4, 4, 0);
    nt_hash_vert(a);
    nt_hash_vert(b);
    nt_hash_vert(c);
    nt_hash_vert(d);
    nt_acc.prims++;
}
/* the game calls drawtrifan with 3 arguments but the export pops 8 bytes; the caller restores ESP with lea */
EXPORT void __stdcall THRASH_drawtrifan(int n, void *v) { nt_count[C_FAN]++; nt_hash_strip(0xf3, n, v, n + 2); }
EXPORT void __stdcall THRASH_drawtristrip(int n, void *v) { nt_count[C_OTHER]++; nt_hash_strip(0x53, n, v, n + 2); }
EXPORT void __stdcall THRASH_drawlinestrip(int n, void *v) { nt_count[C_OTHER]++; nt_hash_strip(0x52, n, v, n + 1); }
EXPORT void __stdcall THRASH_drawpointstrip(int n, void *v) { nt_count[C_OTHER]++; nt_hash_strip(0x51, n, v, n); }
EXPORT void __stdcall THRASH_drawquadmesh(int n, void *v, void *i) { nt_count[C_QUADMESH]++; nt_hash_mesh(0x4d4, n, v, i, 4); }
EXPORT void __stdcall THRASH_drawtrimesh(int n, void *v, void *i) { nt_count[C_TRIMESH]++; nt_hash_mesh(0x4d3, n, v, i, 3); }
EXPORT void __stdcall THRASH_drawlinemesh(int n, void *v, void *i) { nt_count[C_OTHER]++; nt_hash_mesh(0x4d2, n, v, i, 2); }
EXPORT void __stdcall THRASH_drawpointmesh(int n, void *v, void *i) { nt_count[C_OTHER]++; nt_hash_mesh(0x4d1, n, v, i, 1); }

/* layout checks (offsets the game reads) */
typedef char nt_chk_fmt[(offsetof(NtAbout, _p32_fmtcaps) == 0x30) ? 1 : -1];
typedef char nt_chk_modes[(offsetof(NtAbout, _p32_modes) == 0x40) ? 1 : -1];
typedef char nt_chk_mem[(offsetof(NtAbout, texmem) == 0x70) ? 1 : -1];
typedef char nt_chk_app[(offsetof(NtAbout, fmtcaps) == 0x78 && offsetof(NtLock, pixels) == 0x18) ? 1 : -1];
typedef char nt_chk_mode[(sizeof(NtMode) == 0x28) ? 1 : -1];

/* the functions by the names the game asks for (the MSVC stdcall names of the DLL, as sdlv_thrash_proc); the first
   call sets the driver up, and its call counts go to NULLTHRASH_LOG at exit (what the DLL did on load and unload) */
static const struct { const char *name; void *fn; } nt_exports[] = {
#define E(n, b) { "_THRASH_" #n "@" #b, (void *)THRASH_##n }
    E(about, 0), E(clearwindow, 0), E(clip, 16), E(drawline, 8), E(drawlinemesh, 12), E(drawlinestrip, 8),
    E(drawpoint, 4), E(drawpointmesh, 12), E(drawpointstrip, 8), E(drawquad, 16), E(drawquadmesh, 12),
    E(drawtri, 12), E(drawtrifan, 8), E(drawtrimesh, 12), E(drawtristrip, 8), E(flushwindow, 0), E(idle, 0),
    E(init, 0), E(is, 0), E(lockwindow, 0), E(pageflip, 0), E(readrect, 20), E(restore, 0), E(selectdisplay, 4),
    E(setstate, 8), E(settexture, 4), E(setvideomode, 12), E(sync, 4), E(talloc, 20), E(treset, 0), E(tupdate, 12),
    E(unlockwindow, 4), E(window, 4), E(writerect, 20),
#undef E
};

static int nt_started;

void *nullthrash_proc(const char *name)
{
    static int at_exit;
    size_t i;

    if (!nt_started) {
        nt_started = 1;
        nt_setup();
        if (!at_exit) {
            at_exit = 1;
            atexit(nt_report);
        }
    }
    for (i = 0; i < sizeof(nt_exports) / sizeof(nt_exports[0]); i++)
        if (strcmp(nt_exports[i].name, name) == 0)
            return nt_exports[i].fn;
    return NULL;
}

/* the game lets the driver go (sdly_thrash_free): what unloading the DLL did, its counts written and its state back
   to the start, so that a driver loaded again begins as a fresh DLL */
void nullthrash_unload(void)
{
    int i;

    if (!nt_started)
        return;
    nt_report();
    for (i = 1; i <= 2; i++) {
        free(nt_fb[i]);
        nt_fb[i] = NULL;
    }
    memset(nt_lock, 0, sizeof(nt_lock));
    memset(nt_count, 0, sizeof(nt_count));
    memset(&nt_acc, 0, sizeof(nt_acc));
    memset(nt_tex, 0, sizeof(nt_tex));
    memset(&nt_about, 0, sizeof(nt_about));
    nt_window = 0;
    nt_tex_next = 1;
    nt_stride = 0x20;
    nt_started = 0;
}
