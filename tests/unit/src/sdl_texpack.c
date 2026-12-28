/* Test of the texture packs of the video driver (spec A15): src/platform/sdl_texpack.c, without OpenGL. Works in the folder
   given (tools/test_sdl_texpack.sh). */
#include <stdio.h>
#include <string.h>
#include "sdl_texpack.h"

static int g_checks, g_fails, g_warns;
static char g_dir[512], g_last[1400];

void sdlp_log(const char *fmt, ...) { (void)fmt; }
static void on_warn(const char *m) { g_warns++; SDL_strlcpy(g_last, m, sizeof(g_last)); }

#define CHECK(c) do { g_checks++; if (!(c)) { g_fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void put(const char *name, const void *data, size_t n)
{
    char path[1024], *e;

    snprintf(path, sizeof(path), "%s/%s", g_dir, name);
    e = strrchr(path, '/');
    *e = 0;
    SDL_CreateDirectory(path);
    *e = '/';
    if (!SDL_SaveFile(path, data, n)) {
        printf("cannot write %s\n", path);
        g_fails++;
    }
}

static int open_dir(const char *name)
{
    char path[1024];

    snprintf(path, sizeof(path), "%s/%s", g_dir, name);
    return tp_packs_open(path);
}

/* reads one pack with this pack.ini; the number of images, and in g_warns the warnings */
static int pack(const char *text)
{
    put("one/pack.ini", text, strlen(text));
    g_warns = 0;
    g_last[0] = 0;
    return open_dir("one");
}

#define H1 0x65b85f46e3cced25ULL
#define H2 0x6c3bca96fa8c7e73ULL
#define SEC "[a]\nhash=65b85f46e3cced25\n"

static void test_hash(void)
{
    static const Uint8 px[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    Uint8 k[64 * 4];
    int i;

    CHECK(tp_hash(2, 1, px) == 0xf86dd2cd636ccf86ULL);         /* by the definition, in Python */
    CHECK(tp_hash(1, 2, px) != tp_hash(2, 1, px));
    memset(k, 0xff, sizeof(k));
    CHECK(tp_alpha_kind(k, 8, 8) == TP_OPAQUE);
    k[3] = 0;
    CHECK(tp_alpha_kind(k, 8, 8) == TP_CUTOUT);
    k[7] = 128;
    CHECK(tp_alpha_kind(k, 8, 8) == TP_CUTOUT);
    for (i = 0; i < 64; i++)
        k[i * 4 + 3] = 128;
    CHECK(tp_alpha_kind(k, 8, 8) == TP_BLEND);
}

static void test_ini(void)
{
    const TpEntry *e;
    char big[4000];
    int i;
    static const char *const bad_path[] = { "../x.png", "a/../../x.png", "/x.png", "\\x.png", "c:/x.png", "a\\..\\x.png", "..",
                                             "a/.. /x.png", "a/.../x.png", "file.png:stream", "" };
    static const char *const bad_line[] = { "hash=123\n", "hash=65b85f46e3cced2g\n", "hash=65b85f46e3cced2511\n", "alpha=x\n",
                                             "filter=x\n", "lodbias=x\n", "lodbias=1 2\n", "lodbias=nan\n", "color=1 1\n",
                                             "color=1 1 -1\n", "color=1 1 1 1\n", "what=1\n", "nothing\n", "[\n", "[]\n" };

    CHECK(pack("; a comment\r\n[pack]\r\nauthor = somebody\r\n\r\n[uk road]\r\nHash = 65b85f46e3cced25, 6C3BCA96FA8C7E73\r\n"
               "file = uk\\road.dds   ; another\r\nalpha=cutout\r\nfilter=blocks\r\nlodbias=-0.5\r\ncolor=1.0 0.95, 0.9") == 1);
    CHECK(g_warns == 0);
    e = tp_find(H1);
    CHECK(e != NULL && e == tp_find(H2));
    CHECK(e != NULL && strstr(e->path, "/one/uk/road.dds") != NULL && e->path[strlen(e->path) - 1] == 's');
    CHECK(e != NULL && e->alpha == TP_ALPHA_CUTOUT && e->filter == TP_FILTER_BLOCKS && e->lodbias == -0.5f);
    CHECK(e != NULL && e->color[0] == 1.0f && e->color[1] == 0.95f && e->color[2] == 0.9f);
    CHECK(tp_find(H1 + 1) == NULL && tp_find(0) == NULL);

    CHECK(pack("\xef\xbb\xbf" SEC "file=a;b.png\n") == 1 && g_warns == 0);     /* a mark of UTF-8; ';' inside a name */
    e = tp_find(H1);
    CHECK(e != NULL && strstr(e->path, "a;b.png") != NULL && e->alpha == 0 && e->filter == 0 && e->color[2] == 1.0f);
    CHECK(pack("") == 0 && g_warns == 0 && tp_find(H1) == NULL);
    CHECK(pack(SEC) == 0 && g_warns == 1);                                      /* no file */
    CHECK(pack("[a]\nfile=x.png\n") == 0 && g_warns == 1);                      /* no hash */
    CHECK(pack("hash=65b85f46e3cced25\nfile=x.png\n") == 0);                   /* before any section */
    CHECK(pack(SEC "file=x.png\n[b]\nhash=65b85f46e3cced25\nfile=y.png\n") == 1);  /* the first one stays */
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "x.png") != NULL);
    for (i = 0; i < (int)SDL_arraysize(bad_path); i++) {
        snprintf(big, sizeof(big), SEC "file=%s\n", bad_path[i]);
        CHECK(pack(big) == 0 && g_warns == 2);
    }
    for (i = 0; i < (int)SDL_arraysize(bad_line); i++) {        /* the rest of the pack stays */
        snprintf(big, sizeof(big), SEC "file=x.png\n%s[b]\nhash=6c3bca96fa8c7e73\nfile=y.png\n", bad_line[i]);
        CHECK(pack(big) == 2 && g_warns == 1 && tp_find(H1) != NULL && tp_find(H2) != NULL);
    }
    memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = 0;
    CHECK(pack(big) == 0 && g_warns == 1);
    memcpy(big, SEC "file=", strlen(SEC "file="));
    CHECK(pack(big) == 0 && g_warns == 2);
    big[0] = '[';
    big[1] = 'x';
    CHECK(pack(big) == 0);
    put("one/pack.ini", SEC "file=x.png\n\0junk[b]\n", 45);                     /* a zero ends it */
    CHECK(open_dir("one") == 1);
}

static void test_packs(void)
{
    static const char a[] = SEC "file=a.png\n", b[] = SEC "file=b.png\n[b]\nhash=6c3bca96fa8c7e73\nfile=b2.png\n",
                      opt[] = "[a]\nhash=65b85f46e3cced25 6c3bca96fa8c7e73 0000000000000003\nlodbias=-1\n";
    const TpEntry *e;
    char *many;
    size_t n = 0;
    int i, ok = 1;

    put("d/10_a/pack.ini", a, strlen(a));
    put("d/90_b/pack.ini", b, strlen(b));
    put("d/.99_hidden/pack.ini", a, strlen(a));
    put("d/readme.txt", a, strlen(a));
    g_warns = 0;
    CHECK(open_dir("d") == 2);                                  /* the last one wins */
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/90_b/b.png") != NULL);
    CHECK((e = tp_find(H2)) != NULL && strstr(e->path, "/90_b/b2.png") != NULL);
    put("d/95_C/pack.ini", a, strlen(a));
    put("d/95_b/pack.ini", b, strlen(b));
    CHECK(open_dir("d") == 2);                                  /* capital letters do not count */
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/95_C/a.png") != NULL);
    CHECK((e = tp_find(H2)) != NULL && strstr(e->path, "/95_b/b2.png") != NULL);
    CHECK(g_warns == 0);
    CHECK(open_dir("gone;d") == 0 && g_warns == 1 && tp_find(H1) == NULL);

    /* images by their names, without pack.ini and with it */
    put("n/10_a/65b85f46e3cced25.png", "x", 1);
    put("n/10_a/6c3bca96fa8c7e73.png", "x", 1);
    put("n/10_a/6c3bca96fa8c7e73.dds", "x", 1);
    put("n/10_a/65b85f46e3cced2.png", "x", 1);                  /* these are not names of a texture */
    put("n/10_a/65b85f46e3cced251.png", "x", 1);
    put("n/10_a/0000000000000001.jpg", "x", 1);
    put("n/10_a/0000000000000002.png.bak", "x", 1);
    put("n/20_empty/readme.txt", "x", 1);
    g_warns = 0;
    CHECK(open_dir("n") == 2 && g_warns == 0);
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/10_a/65b85f46e3cced25.png") != NULL && e->color[1] == 1.0f);
    CHECK((e = tp_find(H2)) != NULL && strstr(e->path, "/10_a/6c3bca96fa8c7e73.dds") != NULL);
    CHECK(open_dir("n/10_a") == 2 && g_warns == 0);             /* the folder is itself a pack */
    put("n/10_a/pack.ini", opt, strlen(opt));
    CHECK(open_dir("n") == 2 && g_warns == 1);                  /* its third hash has no image */
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/65b85f46e3cced25.png") != NULL && e->lodbias == -1.0f);
    CHECK((e = tp_find(H2)) != NULL && strstr(e->path, "/6c3bca96fa8c7e73.dds") != NULL && e->lodbias == -1.0f);
    put("n/90_b/pack.ini", a, strlen(a));
    CHECK(open_dir("n") == 2);
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/90_b/a.png") != NULL && e->lodbias == 0.0f);

    /* folders in a pack, and names for people */
    put("t/50_t/Cars/FF50/body.65b85f46e3cced25.png", "x", 1);
    put("t/50_t/Cars/FF50/dash.6c3bca96fa8c7e73.png", "x", 1);
    put("t/50_t/Cars/FF50/dash.6c3bca96fa8c7e73.dds", "x", 1);
    put("t/50_t/Tracks/Uk/0000000000000003.png", "x", 1);
    put("t/50_t/a.b c.0000000000000004.dds", "x", 1);
    put("t/50_t/Cars/FF50/x0000000000000005.png", "x", 1);      /* these are not names of a texture */
    put("t/50_t/Cars/FF50/x.a0000000000000005.png", "x", 1);
    put("t/50_t/Cars/FF50/x.000000000000005.png", "x", 1);
    put("t/50_t/Cars/FF50/x.00000000000000AB.png", "x", 1);
    put("t/50_t/Cars/FF50/0000000000000005.x.png", "x", 1);
    put("t/50_t/Cars/.LDIA/body.0000000000000006.png", "x", 1);  /* hidden */
    put("t/50_t/Cars/f.0000000000000007.png/readme.txt", "x", 1);        /* a folder */
    g_warns = 0;
    CHECK(open_dir("t") == 4 && g_warns == 0);
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/50_t/Cars/FF50/body.65b85f46e3cced25.png") != NULL);
    CHECK((e = tp_find(H2)) != NULL && strstr(e->path, "/50_t/Cars/FF50/dash.6c3bca96fa8c7e73.dds") != NULL);
    CHECK((e = tp_find(3)) != NULL && strstr(e->path, "/50_t/Tracks/Uk/0000000000000003.png") != NULL && tp_find(4) != NULL);
    CHECK(tp_find(5) == NULL && tp_find(6) == NULL && tp_find(7) == NULL && tp_find(0xab) == NULL);
    CHECK(open_dir("t/50_t") == 4 && g_warns == 0);             /* itself a pack: an image right in it */
    CHECK(open_dir("t/50_t/Cars") == 2 && g_warns == 0);        /* and this one is of packs */
    put("t/50_t/pack.ini", opt, strlen(opt));                   /* a section without file finds them in the folders */
    CHECK(open_dir("t") == 4 && g_warns == 0);
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/FF50/body.") != NULL && e->lodbias == -1.0f);
    CHECK((e = tp_find(3)) != NULL && strstr(e->path, "/Uk/") != NULL && e->lodbias == -1.0f && tp_find(4)->lodbias == 0.0f);
    put("t/50_t/Cars/fzr/BODY.65b85f46e3cced25.png", "x", 1);   /* the last path, capital letters do not count */
    put("t/50_t/Cars/ELNI/z.65b85f46e3cced25.dds", "x", 1);
    CHECK(open_dir("t") == 4 && g_warns == 2);
    CHECK((e = tp_find(H1)) != NULL && strstr(e->path, "/Cars/fzr/BODY.") != NULL);
    g_warns = 0;
    put("t/50_t/Tracks/pack.ini", a, strlen(a));                /* only the one of the pack is read */
    CHECK(open_dir("t") == 4 && g_warns == 3 && strstr(tp_find(H1)->path, "/fzr/") != NULL);
    put("t/90_u/Cars/FF50/65b85f46e3cced25.png", "x", 1);       /* a pack over the other */
    CHECK(open_dir("t") == 4 && strstr(tp_find(H1)->path, "/90_u/Cars/FF50/65b85f46e3cced25.png") != NULL);
    put("hid/10_a/65b85f46e3cced25.png", "x", 1);               /* a hidden image does not make the folder of the packs a pack */
    put("hid/.6c3bca96fa8c7e73.png", "x", 1);
    put("hid/10_a/pack.ini", a, strlen(a));
    g_warns = 0;
    CHECK(open_dir("hid") == 1 && g_warns == 0 && strstr(tp_find(H1)->path, "/10_a/a.png") != NULL && tp_find(H2) == NULL);
    put("ord/p/a.0000000000000001.png", "x", 1);                /* the DDS wins only over its own name */
    put("ord/p/a.0000000000000001.dds", "x", 1);
    put("ord/p/a.0000000000000001.e.0000000000000001.png", "x", 1);
    CHECK(open_dir("ord") == 1 && strstr(tp_find(1)->path, "/a.0000000000000001.e.") != NULL);
    put("deep/p/1/2/3/4/5/6/7/8/0000000000000008.png", "x", 1);
    put("deep/p/1/2/3/4/5/6/7/8/9/0000000000000009.png", "x", 1);
    g_warns = 0;
    CHECK(open_dir("deep") == 1 && g_warns == 1 && tp_find(8) != NULL && tp_find(9) == NULL);

    many = SDL_malloc(5000 * 64);
    for (i = 0; i < 5000; i++)
        n += (size_t)snprintf(many + n, 64, "[t%d]\nhash=%08x00000000\nfile=%d.png\n", i, (unsigned)i, i);
    put("many/pack.ini", many, n);
    CHECK(open_dir("many") == 5000);
    for (i = 0; i < 5000; i++) {
        char name[32];
        snprintf(name, sizeof(name), "/many/%d.png", i);
        e = tp_find((Uint64)i << 32);
        ok &= e != NULL && strstr(e->path, name) != NULL;
    }
    CHECK(ok);
    SDL_free(many);
}

/* ---- images ---- */

static size_t slurp(const char *name, Uint8 *buf, size_t cap)
{
    char path[1024];
    size_t n = 0;
    void *d;

    snprintf(path, sizeof(path), "%s/%s", g_dir, name);
    d = SDL_LoadFile(path, &n);
    n = d != NULL && n <= cap ? n : 0;
    SDL_memcpy(buf, d, n);
    SDL_free(d);
    return n;
}

static const char *in_dir(const char *name)
{
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s", g_dir, name);
    return path;
}

/* the image of the file loads or not, and never crashes */
static int loads(const char *name, const TpWant *want)
{
    char err[256] = "";
    TpImage img;
    int ok = tp_image_load(&img, in_dir(name), want, err, sizeof(err)), i;

    CHECK(ok == (err[0] == 0));
    for (i = 0; ok && i < img.nlevels; i++) {           /* the last byte of each level is there to read */
        volatile Uint8 last = ((const Uint8 *)img.level[i].px)[img.level[i].size - 1];
        (void)last;
    }
    tp_image_free(&img);
    return ok;
}

static void test_png(void)
{
    static const TpWant plain = { 0, 64 }, cut = { 1, 64 };
    static Uint8 px[33 * 5 * 4], file[65536], bad[65536];
    char err[256];
    const Uint8 *l;
    TpImage img;
    SDL_Surface *s;
    size_t n;
    int i;

    for (i = 0; i < 33 * 5; i++) {
        px[i * 4] = (Uint8)i;
        px[i * 4 + 1] = 100;
        px[i * 4 + 2] = 200;
        px[i * 4 + 3] = i % 33 < 16 ? 255 : 0;
    }
    s = SDL_CreateSurfaceFrom(33, 5, SDL_PIXELFORMAT_BGRA32, px, 33 * 4);
    CHECK(s != NULL && SDL_SavePNG(s, in_dir("a.png")));
    SDL_DestroySurface(s);
    CHECK(tp_image_load(&img, in_dir("a.png"), &plain, err, sizeof(err)));
    CHECK(img.nlevels == 6 && img.level[0].w == 33 && img.level[0].h == 5 && img.level[1].w == 16 && img.level[1].h == 2);
    CHECK(img.level[5].w == 1 && img.level[5].h == 1);
    CHECK(img.nlevels > 0 && memcmp(img.level[0].px, px, sizeof(px)) == 0);
    l = img.level[1].px;                                /* the average leaves the transparent ones out of the color */
    CHECK(l != NULL && l[7 * 4 + 1] == 100 && l[7 * 4 + 2] == 200 && l[7 * 4 + 3] == 255 && l[8 * 4 + 3] == 0);
    tp_image_free(&img);
    CHECK(tp_image_load(&img, in_dir("a.png"), &cut, err, sizeof(err)));
    l = img.level[0].px;
    CHECK(l != NULL && l[16 * 4 + 3] == 0 && l[16 * 4] == 15 + 16 && l[20 * 4] == 20);    /* one texel past the edge */
    tp_image_free(&img);

    CHECK(!loads("none.png", &plain) && !loads("", &plain));
    n = slurp("a.png", file, sizeof(file));
    CHECK(n > 40);
    for (i = 0; i < (int)n; i += i < 60 ? 1 : 7) {      /* cut short */
        put("cut.png", file, (size_t)i);
        loads("cut.png", &plain);
    }
    for (i = 8; i < (int)n; i += 3) {                   /* a byte changed */
        memcpy(bad, file, n);
        bad[i] ^= 0x55;
        put("bad.png", bad, n);
        loads("bad.png", &plain);
    }
    memcpy(bad, file, n);
    bad[16] = 0x7f;                                     /* two thousand million texels wide */
    put("huge.png", bad, n);
    CHECK(!loads("huge.png", &plain));
    CHECK(loads("a.png", &plain));
    CHECK(!loads("a.png", &(TpWant){ 0, 32 }));
}

static void le(Uint8 *p, Uint32 v)
{
    p[0] = (Uint8)v;
    p[1] = (Uint8)(v >> 8);
    p[2] = (Uint8)(v >> 16);
    p[3] = (Uint8)(v >> 24);
}

/* the header of a DDS; its size */
static size_t dds(Uint8 *d, const char *four, Uint32 dxgi, int w, int h, int levels)
{
    memset(d, 0, 148);
    memcpy(d, "DDS ", 4);
    le(d + 4, 124);
    le(d + 12, (Uint32)h);
    le(d + 16, (Uint32)w);
    le(d + 28, (Uint32)levels);
    le(d + 76, 32);
    le(d + 80, 4);
    memcpy(d + 84, four, 4);
    if (dxgi == 0)
        return 128;
    le(d + 128, dxgi);
    le(d + 132, 3);
    le(d + 140, 1);
    return 148;
}

static void test_dds(void)
{
    static const TpWant all = { 0, 64, 15 }, none = { 0, 64, 1 };
    static const struct { const char *four; Uint32 dxgi; int fmt, block; } f[] = {
        { "DXT1", 0, TP_BC1, 8 }, { "DXT5", 0, TP_BC3, 16 }, { "DX10", 71, TP_BC1, 8 }, { "DX10", 77, TP_BC3, 16 },
        { "DX10", 98, TP_BC7, 16 }, { "DX10", 99, TP_BC7, 16 } };
    static Uint8 d[8192];
    char err[256];
    TpImage img;
    size_t n, head;
    int i, k;

    for (i = 0; i < (int)SDL_arraysize(f); i++) {
        memset(d, 0xaa, sizeof(d));
        head = dds(d, f[i].four, f[i].dxgi, 16, 6, 5);
        n = head + (size_t)(8 + 2 + 1 + 1 + 1) * f[i].block;        /* 16x6, 8x3, 4x1, 2x1, 1x1 */
        put("x.dds", d, n);
        CHECK(tp_image_load(&img, in_dir("x.dds"), &all, err, sizeof(err)));
        CHECK(img.fmt == f[i].fmt && img.nlevels == 5 && img.bytes == n - head && img.level[1].h == 3);
        CHECK(img.nlevels == 5 && img.level[4].w == 1 && img.level[4].size == (size_t)f[i].block);
        tp_image_free(&img);
        CHECK(!loads("x.dds", &none));
        for (k = 0; k < (int)n; k++) {
            put("cut.dds", d, (size_t)k);
            CHECK(!loads("cut.dds", &all));
        }
        for (k = 4; k < (int)head; k++) {
            d[k] ^= 0x81;
            put("bad.dds", d, n);
            loads("bad.dds", &all);
            d[k] ^= 0x81;
        }
    }
    head = dds(d, "DXT1", 0, 16, 16, 0);                /* no count: one level */
    put("x.dds", d, head + 128);
    CHECK(tp_image_load(&img, in_dir("x.dds"), &all, err, sizeof(err)) && img.nlevels == 1);
    tp_image_free(&img);
    dds(d, "DXT1", 0, 1 << 20, 16, 1);
    put("x.dds", d, 4096);
    CHECK(!loads("x.dds", &all));
    dds(d, "DXT1", 0, 0, 16, 1);
    put("x.dds", d, 4096);
    CHECK(!loads("x.dds", &all));
    dds(d, "DXT3", 0, 16, 16, 1);
    put("x.dds", d, 4096);
    CHECK(!loads("x.dds", &all));
}

static void test_threads(void)
{
    static const TpWant want = { 0, 64 };
    static int seen[300];
    TpImage img;
    void *user;
    int i, r, ok = 1, bad = 0, n = 0;

    CHECK(tp_load_poll(&user, &img, 1) == 0);
    for (i = 0; i < 300; i++)
        tp_load_submit(&seen[i], in_dir(i % 10 == 9 ? "none.png" : "a.png"), &want);
    while ((r = tp_load_poll(&user, &img, 1)) != 0) {
        i = (int)((int *)user - seen);
        seen[i]++;
        n++;
        bad += r < 0;
        ok &= (r < 0) == (i % 10 == 9) && (r < 0 || img.nlevels == 6);
        tp_image_free(&img);
    }
    CHECK(ok && n == 300 && bad == 30);
    for (i = 0; i < 300; i++)
        ok &= seen[i] == 1;
    CHECK(ok);
    for (i = 0; i < 300; i++)
        tp_load_submit(&seen[i], in_dir("a.png"), &want);
    tp_load_cancel();
    CHECK(tp_load_poll(&user, &img, 1) == 0);
    tp_load_submit(&seen[0], in_dir("a.png"), &want);
    CHECK(tp_load_poll(&user, &img, 1) == 1 && user == &seen[0]);
    tp_image_free(&img);
}

/* the paint of the game, as src/game/render/seg125_mrc.c has it (mrc_hsv_to_rgb, mrc_tint_pixel_1555) */
static void game_hsv_to_rgb(int *hsva, int *rgba)
{
    int sector, frac, p, q, t, x;

    rgba[0] = rgba[1] = rgba[2] = 0;
    if (hsva[2] <= 0) {
    } else if (hsva[1] <= 0) {
        rgba[0] = rgba[1] = rgba[2] = hsva[2];
    } else {
        sector = (hsva[0] * 6) >> 8;
        x = (int)((double)hsva[0] * 6.0 - (double)(sector << 8));
        frac = (int)(((long long)(x % 0x100) << 16) / 0x100) + (x / 0x100) * 0x10000;
        p = ((0x100 - hsva[1]) * hsva[2]) >> 8;
        q = (int)((0x100 - (int)(((long long)hsva[1] * frac + 0x8000) >> 16)) * hsva[2]) >> 8;
        t = (int)((0x100 - (int)(((long long)hsva[1] * (0x10000 - frac) + 0x8000) >> 16)) * hsva[2]) >> 8;
        switch (sector) {
        case 0: rgba[0] = hsva[2]; rgba[1] = t; rgba[2] = p; break;
        case 1: rgba[0] = q; rgba[1] = hsva[2]; rgba[2] = p; break;
        case 2: rgba[0] = p; rgba[1] = hsva[2]; rgba[2] = t; break;
        case 3: rgba[0] = p; rgba[1] = q; rgba[2] = hsva[2]; break;
        case 4: rgba[0] = t; rgba[1] = p; rgba[2] = hsva[2]; break;
        case 5: rgba[0] = hsva[2]; rgba[1] = p; rgba[2] = q; break;
        }
    }
}

static unsigned game_tint(unsigned pixel, const Uint8 *tint)
{
    int hsv[4], rgb[4], v;
    float br = (float)((pixel << 3) & 0xff);

    if (tint[3] != 0xff)
        br = (float)(br / (255.0 - tint[3]));
    hsv[0] = tint[0];
    hsv[1] = tint[1];
    v = (int)(tint[2] * br);
    hsv[2] = v > 0xff ? 0xff : v;
    game_hsv_to_rgb(hsv, rgb);
    return (unsigned)(((rgb[0] >> 3) << 10) | 0x8000 | ((rgb[1] >> 3) << 5) | (rgb[2] >> 3));
}

static void test_paint(void)
{
    static const Uint8 alpha[] = { 0, 1, 0x3f, 0x40, 0x7f, 0x80, 0xc3, 0xc4, 0xfe, 0xff };
    static const int band[] = { -1, 3, 3, 2, 2, 1, 1, 0, 0, -1 };
    static const Uint8 gloss[] = { 0, 1, 100, 254, 255 };
    Uint8 px[32 * 4];
    TpPaint p;
    int h, s, v, g, a, b, k, bad = 0, n = 0;

    for (h = 0; h < 256; h += 5)
        for (s = 0; s < 256; s += 51)
            for (v = 0; v < 256; v += 85)
                for (g = 0; g < (int)SDL_arraysize(gloss); g++) {
                    for (k = 0; k < 4; k++) {
                        p.tint[k][0] = (Uint8)(h + k * 60);
                        p.tint[k][1] = (Uint8)s;
                        p.tint[k][2] = (Uint8)v;
                        p.tint[k][3] = gloss[g];
                    }
                    for (a = 0; a < (int)SDL_arraysize(alpha); a++) {
                        for (b = 0; b < 32; b++) {      /* the brightness that 5 bits hold */
                            px[b * 4] = (Uint8)(b * 8);
                            px[b * 4 + 1] = 77;
                            px[b * 4 + 2] = 99;
                            px[b * 4 + 3] = alpha[a];
                        }
                        tp_paint(px, 32, &p);
                        for (b = 0; b < 32; b++) {
                            const Uint8 *q = &px[b * 4];
                            unsigned c = (q[3] ? 0x8000u : 0) | (unsigned)(q[2] >> 3) << 10 | (unsigned)(q[1] >> 3) << 5
                                         | (unsigned)(q[0] >> 3);
                            unsigned want = alpha[a] == 0 ? 0
                                            : band[a] >= 0 ? game_tint((unsigned)b, p.tint[band[a]])
                                                           : (0x8000u | 12u << 10 | 9u << 5 | (unsigned)b);
                            bad += c != want;
                            n++;
                        }
                    }
                }
    CHECK(bad == 0 && n > 100000);
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    SDL_strlcpy(g_dir, argv[1], sizeof(g_dir));
    tp_warn = on_warn;
    test_hash();
    test_ini();
    test_packs();
    test_paint();
    test_png();
    test_dds();
    test_threads();
    printf("sdl_texpack: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails != 0;
}
