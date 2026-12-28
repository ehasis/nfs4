/* sdl_texpack.c: the high-resolution texture packs of the built-in video driver (spec A15); interface and formats in
   src/include/platform/sdl_texpack.h, how to make a pack in docs/texture-packs.md. No OpenGL here: also built into the
   unit test (tests/unit/src/sdl_texpack.c). */
#include <stddef.h>
#include <stdarg.h>
#include <stdlib.h>             /* atexit */
#include <string.h>             /* strspn, strcspn: SDL has none */
#include "sdl_texpack.h"
#include "sdl_plat.h"           /* sdlp_log */

#define TP_PATH 1024

/* ---- identity ---- */

#define FNV_INIT  0xcbf29ce484222325ULL
#define FNV_PRIME 0x100000001b3ULL

Uint64 tp_hash(int w, int h, const void *bgra)
{
    const Uint8 *p = bgra;
    size_t i, n = (size_t)w * h * 4;
    Uint64 q = FNV_INIT;

    for (i = 0; i < 4; i++)
        q = (q ^ (((unsigned)w >> (i * 8)) & 0xff)) * FNV_PRIME;
    for (i = 0; i < 4; i++)
        q = (q ^ (((unsigned)h >> (i * 8)) & 0xff)) * FNV_PRIME;
    for (i = 0; i < n; i++)
        q = (q ^ p[i]) * FNV_PRIME;
    return q;
}

int tp_alpha_kind(const void *bgra, int w, int h)
{
    const Uint8 *a = bgra;
    size_t i, n = (size_t)w * h, clear = 0, solid = 0;

    for (i = 0; i < n; i++) {
        clear += a[i * 4 + 3] == 0;
        solid += a[i * 4 + 3] == 0xff;
    }
    if (solid == n)
        return TP_OPAQUE;
    return clear != 0 && solid != 0 && (n - clear - solid) * 50 <= n ? TP_CUTOUT : TP_BLEND;
}

/* ---- mip levels and edges ---- */

/* (in place, each pixel written is never ahead of the ones still to read) */
void tp_mip_half(void *dst, const void *src, int w, int h)
{
    int nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
    int x, y, i, c;
    const unsigned char *px = src;
    unsigned char *d = dst;

    for (y = 0; y < nh; y++) {
        for (x = 0; x < nw; x++) {
            int x0 = x * 2, y0 = y * 2;
            int x1 = x0 + 1 < w ? x0 + 1 : w - 1, y1 = y0 + 1 < h ? y0 + 1 : h - 1;
            unsigned char s[4][4];
            int a;

            SDL_memcpy(s[0], px + ((size_t)y0 * w + x0) * 4, 4);
            SDL_memcpy(s[1], px + ((size_t)y0 * w + x1) * 4, 4);
            SDL_memcpy(s[2], px + ((size_t)y1 * w + x0) * 4, 4);
            SDL_memcpy(s[3], px + ((size_t)y1 * w + x1) * 4, 4);
            a = s[0][3] + s[1][3] + s[2][3] + s[3][3];
            for (c = 0; c < 3; c++) {
                int sum = 0;
                for (i = 0; i < 4; i++)
                    sum += s[i][c] * (a != 0 ? s[i][3] : 1);
                d[c] = (unsigned char)(a != 0 ? (sum + a / 2) / a : (sum + 2) / 4);
            }
            d[3] = (unsigned char)((a + 2) / 4);
            d += 4;
        }
    }
}

void tp_bleed_edges(void *bgra, int w, int h)
{
    unsigned char *px = bgra;
    int x, y, i, j, c;

    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            unsigned char *d = px + ((size_t)y * w + x) * 4;
            int sum[3] = { 0, 0, 0 }, k = 0;

            if (d[3] != 0)
                continue;
            for (j = y > 0 ? y - 1 : 0; j <= y + 1 && j < h; j++)
                for (i = x > 0 ? x - 1 : 0; i <= x + 1 && i < w; i++) {
                    const unsigned char *q = px + ((size_t)j * w + i) * 4;
                    if (q[3] == 0)
                        continue;
                    for (c = 0; c < 3; c++)
                        sum[c] += q[c];
                    k++;
                }
            for (c = 0; c < 3 && k != 0; c++)
                d[c] = (unsigned char)(sum[c] / k);
        }
}

/* ---- dump ---- */

void tp_absolute(char *out, size_t size, const char *path)
{
    char *cwd = NULL;

    if (path[0] != '/' && path[0] != '\\' && !(path[0] != 0 && path[1] == ':'))
        cwd = SDL_GetCurrentDirectory();
    SDL_snprintf(out, size, "%s%s", cwd != NULL ? cwd : "", path);
    SDL_free(cwd);
}

typedef struct DumpRec {
    Uint64 hash;
    int w, h, flags, alpha, animated, scene, flat;
    int repeats;                /* bit 0: u, bit 1: v */
    int clamps, blends;         /* bit n: drawn with that state */
    double area;
} DumpRec;

static char d_dir[TP_PATH], d_tag[64];
static DumpRec *d_rec;
static int d_n, d_cap;

int tp_dump_open(const char *dir, const char *tag)
{
    char path[TP_PATH + 16];
    size_t i;

    SDL_strlcpy(d_tag, tag, sizeof(d_tag));
    for (i = 0; d_tag[i] != 0; i++)             /* a file name */
        if (!SDL_isalnum((unsigned char)d_tag[i]) && d_tag[i] != '-')
            d_tag[i] = '_';
    SDL_snprintf(path, sizeof(path), "%s/original", dir);
    if (!SDL_CreateDirectory(path))
        return 0;
    SDL_snprintf(path, sizeof(path), "%s/tiles", dir);
    if (!SDL_CreateDirectory(path))
        return 0;
    tp_absolute(d_dir, sizeof(d_dir), dir);
    atexit(tp_dump_write);
    return 1;
}

int tp_dump_on(void) { return d_dir[0] != 0; }

int tp_dump_texture(Uint64 hash, int w, int h, const void *bgra, int flags)
{
    char path[TP_PATH + 64];
    SDL_Surface *s;
    DumpRec *r;
    int i;

    for (i = 0; i < d_n; i++)
        if (d_rec[i].hash == hash) {
            d_rec[i].flags |= flags & TPD_PAINT;
            return i;
        }
    if (d_n == d_cap) {
        int cap = d_cap ? d_cap * 2 : 1024;
        DumpRec *n = SDL_realloc(d_rec, cap * sizeof(DumpRec));
        if (n == NULL)
            return -1;
        d_rec = n;
        d_cap = cap;
    }
    r = &d_rec[d_n];
    SDL_zerop(r);
    r->hash = hash;
    r->w = w;
    r->h = h;
    r->flags = flags;
    r->alpha = tp_alpha_kind(bgra, w, h);
    SDL_snprintf(path, sizeof(path), "%s/%s/%016" SDL_PRIx64 ".png", d_dir, (flags & TPD_TILE) ? "tiles" : "original",
                 hash);
    if (!SDL_GetPathInfo(path, NULL)) {
        s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_BGRA32, (void *)(size_t)bgra, w * 4);
        if (s == NULL || !SDL_SavePNG(s, path))
            sdlp_log("textures: %s: %s", path, SDL_GetError());
        SDL_DestroySurface(s);
    }
    return d_n++;
}

void tp_dump_animated(int rec)
{
    if (rec >= 0 && rec < d_n)
        d_rec[rec].animated = 1;
}

void tp_dump_drawn(int rec, float area, int clamp, int blend, int scene, int repeats)
{
    if (rec < 0 || rec >= d_n)
        return;
    d_rec[rec].area += area;
    d_rec[rec].clamps |= 1 << clamp;
    d_rec[rec].blends |= 1 << blend;
    if (clamp != 0)
        d_rec[rec].repeats |= repeats;
    if (scene)
        d_rec[rec].scene = 1;
    else
        d_rec[rec].flat = 1;
}

void tp_dump_write(void)
{
    static const char *const alpha[3] = { "opaque", "cutout", "blend" };
    char path[TP_PATH + 96];
    SDL_IOStream *f;
    int i;

    if (!tp_dump_on())
        return;
    SDL_snprintf(path, sizeof(path), "%s/session-%s.json", d_dir, d_tag);
    f = SDL_IOFromFile(path, "wb");
    if (f == NULL) {
        sdlp_log("textures: %s: %s", path, SDL_GetError());
        return;
    }
    SDL_IOprintf(f, "{\"tag\": \"%s\", \"textures\": [", d_tag);
    for (i = 0; i < d_n; i++) {
        const DumpRec *r = &d_rec[i];
        SDL_IOprintf(f, "%s\n{\"hash\": \"%016" SDL_PRIx64 "\", \"w\": %d, \"h\": %d, \"alpha\": \"%s\", \"paint\": %s, "
                     "\"tile\": %s, \"animated\": %s, \"scene\": %s, \"flat\": %s, \"repeat_u\": %s, "
                     "\"repeat_v\": %s, \"mirror\": %s, \"blends\": %d, \"area\": %.0f}",
                     i ? "," : "", r->hash, r->w, r->h, alpha[r->alpha], (r->flags & TPD_PAINT) ? "true" : "false",
                     (r->flags & TPD_TILE) ? "true" : "false", r->animated ? "true" : "false",
                     r->scene ? "true" : "false", r->flat ? "true" : "false", (r->repeats & 1) ? "true" : "false",
                     (r->repeats & 2) ? "true" : "false", (r->clamps & 4) ? "true" : "false", r->blends, r->area);
    }
    SDL_IOprintf(f, "\n]}\n");
    SDL_CloseIO(f);
}

/* ---- packs ---- */

#define INI_MAX (32 << 20)

typedef struct MapSlot { Uint64 hash; int entry; } MapSlot;     /* entry: index + 1, 0 = free */

static TpEntry *p_ent;
static int p_n, p_cap;
static MapSlot *p_map;          /* open addressing, size a power of two */
static size_t p_mapsize, p_mapn;

static void warn_log(const char *msg) { sdlp_log("textures: %s", msg); }
void (*tp_warn)(const char *msg) = warn_log;

static void warnf(const char *fmt, ...)
{
    char buf[TP_PATH + 256];
    va_list ap;

    va_start(ap, fmt);
    SDL_vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    tp_warn(buf);
}

static MapSlot *map_slot(MapSlot *m, size_t size, Uint64 hash)
{
    size_t i = (size_t)(hash ^ (hash >> 32)) & (size - 1);

    while (m[i].entry != 0 && m[i].hash != hash)
        i = (i + 1) & (size - 1);
    return &m[i];
}

/* 0: the hash is there already (its first entry stays) or no memory */
static int map_add(Uint64 hash, int entry)
{
    MapSlot *s;
    size_t i;

    if ((p_mapn + 1) * 2 > p_mapsize) {
        size_t size = p_mapsize ? p_mapsize * 2 : 1024;
        MapSlot *m = SDL_calloc(size, sizeof(MapSlot));
        if (m == NULL)
            return 0;
        for (i = 0; i < p_mapsize; i++)
            if (p_map[i].entry != 0)
                *map_slot(m, size, p_map[i].hash) = p_map[i];
        SDL_free(p_map);
        p_map = m;
        p_mapsize = size;
    }
    s = map_slot(p_map, p_mapsize, hash);
    if (s->entry != 0)
        return 0;
    s->hash = hash;
    s->entry = entry + 1;
    p_mapn++;
    return 1;
}

const TpEntry *tp_find(Uint64 hash)
{
    const MapSlot *s;

    if (p_mapn == 0)
        return NULL;
    s = map_slot(p_map, p_mapsize, hash);
    return s->entry != 0 ? &p_ent[s->entry - 1] : NULL;
}

/* a path of a pack, with '/': 0 when it is empty or may leave the folder */
static int path_ok(char *p)
{
    char *s = p, *e;

    if (*p == 0 || SDL_strlen(p) > 512)
        return 0;
    for (e = p; *e != 0; e++) {
        if (*e == '\\')
            *e = '/';
        if (*e == ':' || (unsigned char)*e < 0x20)
            return 0;
    }
    if (*p == '/')
        return 0;
    for (;;) {                  /* no component "..", nor one Windows takes for it (".. ", "...") */
        size_t n = strcspn(s, "/");
        if (n >= 2 && s[0] == '.' && s[1] == '.' && strspn(s, ". ") >= n)
            return 0;
        if (s[n] == 0)
            return 1;
        s += n + 1;
    }
}

static char *trim(char *s)
{
    char *e;

    while (*s == ' ' || *s == '\t')
        s++;
    e = s + SDL_strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'))
        *--e = 0;
    return s;
}

/* a number as people write it: sign, digits, a point; 0 when there is none. Not strtod: a library function that returns a
   float does not go with the x87 build (spec R09b) */
static int number(const char **ps, float *v)
{
    const char *s = *ps;
    int neg = *s == '-', digits = 0;
    float f = 0, unit = 1.0f;

    if (*s == '-' || *s == '+')
        s++;
    for (; *s >= '0' && *s <= '9' && digits < 9; s++, digits++)
        f = f * 10.0f + (float)(*s - '0');
    if (*s == '.')
        for (s++; *s >= '0' && *s <= '9'; s++)
            if (digits < 9) {
                f = f * 10.0f + (float)(*s - '0');
                unit *= 10.0f;
                digits++;
            }
    if (digits == 0)
        return 0;
    *v = neg ? -f / unit : f / unit;
    *ps = s;
    return 1;
}

/* n floats separated by blanks or commas, and nothing else; each between lo and hi */
static int floats(const char *s, float *v, int n, float lo, float hi)
{
    int i;

    for (i = 0; i < n; i++) {
        s += strspn(s, " \t,");
        if (!number(&s, &v[i]) || v[i] < lo || v[i] > hi)
            return 0;
    }
    return s[strspn(s, " \t")] == 0;
}

static int choice(const char *v, const char *a, const char *b, const char *c)
{
    return SDL_strcasecmp(v, a) == 0 ? 0 : SDL_strcasecmp(v, b) == 0 ? 1 : SDL_strcasecmp(v, c) == 0 ? 2 : -1;
}

typedef struct Section { char name[128]; TpEntry e; Uint64 *hash; int nhash, hcap, line; } Section;

static void section_reset(Section *s)
{
    Uint64 *h = s->hash;
    int cap = s->hcap;

    SDL_free(s->e.path);
    SDL_zerop(s);
    s->hash = h;
    s->hcap = cap;
    s->e.color[0] = s->e.color[1] = s->e.color[2] = 1.0f;
}

/* the first of the hashes to come stays: 0 when e takes the place of none. With 1, e->path is the entry's */
static int entry_add(const TpEntry *e, const Uint64 *hash, int nhash)
{
    int i, used = 0;

    if (p_n == p_cap) {
        int cap = p_cap ? p_cap * 2 : 256;
        TpEntry *n = SDL_realloc(p_ent, cap * sizeof(TpEntry));
        if (n == NULL)
            return 0;
        p_ent = n;
        p_cap = cap;
    }
    for (i = 0; i < nhash; i++)
        used += map_add(hash[i], p_n);
    if (used == 0)
        return 0;
    p_ent[p_n++] = *e;
    return 1;
}

/* the images of the pack being read that are named by a hash, in any folder of it, by hash and then by path */
typedef struct Image { Uint64 hash; char *path; size_t stem; int dds; } Image;     /* path: from the pack, stem: without .png */

#define TREE_DEPTH 8            /* folders inside folders: a link may go around */

static Image *t_img;
static int t_n, t_cap;

/* <hash>.png, <hash>.dds, or a name for people and a point before it (body.<hash>.png), the 16 digits in lower case */
static int image_name(const char *name, Uint64 *hash)
{
    size_t n = SDL_strlen(name);
    const char *h;

    if (n < 20 || (SDL_strcmp(name + n - 4, ".png") != 0 && SDL_strcmp(name + n - 4, ".dds") != 0))
        return 0;
    h = name + n - 20;
    if (strspn(h, "0123456789abcdef") != 16 || (h != name && h[-1] != '.'))
        return 0;
    *hash = SDL_strtoull(h, NULL, 16);
    return 1;
}

/* the last one of a hash is the one used: the last path in alphabetical order, and of a name with both, the DDS, which is
   ready for the card */
static int SDLCALL image_cmp(const void *a, const void *b)
{
    const Image *x = a, *y = b;
    size_t n = SDL_min(x->stem, y->stem);
    int c;

    if (x->hash != y->hash)
        return x->hash < y->hash ? -1 : 1;
    if ((c = SDL_strncasecmp(x->path, y->path, n)) != 0 || (c = SDL_strncmp(x->path, y->path, n)) != 0)
        return c;
    return x->stem != y->stem ? (x->stem < y->stem ? -1 : 1) : x->dds - y->dds;
}

/* the image of the pack for a hash: its path, to free; NULL: none */
static char *own_image(const char *dir, Uint64 hash)
{
    char *path;
    int lo = 0, hi = t_n;

    while (lo < hi) {           /* the first one after the hash */
        int mid = lo + (hi - lo) / 2;
        if (t_img[mid].hash <= hash)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo == 0 || t_img[lo - 1].hash != hash || SDL_asprintf(&path, "%s/%s", dir, t_img[lo - 1].path) < 0)
        return NULL;
    return path;
}

static void section_end(Section *s, const char *dir, const char *pack)
{
    TpEntry e;
    int i;

    if (s->name[0] == 0 || SDL_strcasecmp(s->name, "pack") == 0) {      /* [pack]: name, author... for people */
        section_reset(s);
        return;
    }
    if (s->nhash == 0) {
        warnf("%s, [%s]: no hash: left out", pack, s->name);
    } else if (s->e.path != NULL) {
        if (entry_add(&s->e, s->hash, s->nhash))
            s->e.path = NULL;
    } else {                    /* without file, each hash has the image of its name */
        for (i = 0; i < s->nhash; i++) {
            e = s->e;
            e.path = own_image(dir, s->hash[i]);
            if (e.path == NULL)
                warnf("%s, [%s]: no file, nor an image %08x%08x: left out", pack, s->name, (unsigned)(s->hash[i] >> 32),
                      (unsigned)s->hash[i]);
            else if (!entry_add(&e, &s->hash[i], 1))
                SDL_free(e.path);
        }
    }
    section_reset(s);
}

static void section_key(Section *s, const char *dir, const char *pack, int line, const char *key, char *v)
{
    int bad = 0, k;

    if (SDL_strcasecmp(s->name, "pack") == 0 || s->name[0] == 0)
        return;
    if (SDL_strcasecmp(key, "hash") == 0) {
        while (*(v += strspn(v, " \t,")) != 0) {
            size_t n = strspn(v, "0123456789abcdefABCDEF");
            if (n != 16 || (v[n] != 0 && SDL_strchr(" \t,", v[n]) == NULL)) {
                bad = 1;
                break;
            }
            if (s->nhash == s->hcap) {
                int cap = s->hcap ? s->hcap * 2 : 16;
                Uint64 *h = SDL_realloc(s->hash, cap * sizeof(Uint64));
                if (h == NULL)
                    return;
                s->hash = h;
                s->hcap = cap;
            }
            s->hash[s->nhash++] = SDL_strtoull(v, NULL, 16);
            v += n;
        }
    } else if (SDL_strcasecmp(key, "file") == 0) {
        if (!path_ok(v)) {
            bad = 1;
        } else {
            SDL_free(s->e.path);
            s->e.path = NULL;
            if (SDL_asprintf(&s->e.path, "%s/%s", dir, v) < 0)
                s->e.path = NULL;
        }
    } else if (SDL_strcasecmp(key, "alpha") == 0) {
        if ((k = choice(v, "auto", "cutout", "blend")) < 0) bad = 1; else s->e.alpha = k;
    } else if (SDL_strcasecmp(key, "filter") == 0) {
        if ((k = choice(v, "auto", "smooth", "blocks")) < 0) bad = 1; else s->e.filter = k;
    } else if (SDL_strcasecmp(key, "lodbias") == 0) {
        float f;
        if (!floats(v, &f, 1, -8.0f, 8.0f)) bad = 1; else s->e.lodbias = f;
    } else if (SDL_strcasecmp(key, "color") == 0) {
        float c[3];
        if (!floats(v, c, 3, 0.0f, 8.0f)) bad = 1; else SDL_memcpy(s->e.color, c, sizeof(c));
    } else {
        warnf("%s, line %d: unknown key %.40s", pack, line, key);
    }
    if (bad)
        warnf("%s, line %d: %s: bad value %.80s", pack, line, key, v);
}

/* 0: the pack has no pack.ini */
static int ini_read(const char *dir, const char *pack)
{
    char path[TP_PATH + 16];
    char *text, *p, *next, *c;
    Section s;
    SDL_PathInfo info;
    size_t size;
    int line = 0;

    SDL_snprintf(path, sizeof(path), "%s/pack.ini", dir);
    if (!SDL_GetPathInfo(path, &info))
        return 0;
    if (info.type != SDL_PATHTYPE_FILE || info.size > INI_MAX || (text = SDL_LoadFile(path, &size)) == NULL) {
        warnf("pack %s: cannot read %s", pack, path);
        return 1;
    }
    SDL_zero(s);
    section_reset(&s);
    p = text;
    if (size >= 3 && SDL_memcmp(p, "\xef\xbb\xbf", 3) == 0)
        p += 3;
    for (; p != NULL; p = next) {               /* SDL_LoadFile ends it with a zero */
        line++;
        next = SDL_strchr(p, '\n');
        if (next != NULL)
            *next++ = 0;
        for (c = p; *c != 0; c++)               /* a comment: at the start or after a blank */
            if (*c == ';' && (c == p || c[-1] == ' ' || c[-1] == '\t')) {
                *c = 0;
                break;
            }
        p = trim(p);
        if (*p == 0)
            continue;
        if (*p == '[') {
            section_end(&s, dir, pack);
            c = SDL_strchr(p, ']');
            if (c == NULL || c == p + 1) {
                warnf("%s, line %d: bad section", pack, line);
                continue;
            }
            *c = 0;
            SDL_strlcpy(s.name, p + 1, sizeof(s.name));
            continue;
        }
        c = SDL_strchr(p, '=');
        if (c == NULL) {
            warnf("%s, line %d: neither [name] nor key=value", pack, line);
            continue;
        }
        *c = 0;
        section_key(&s, dir, pack, line, trim(p), trim(c + 1));
    }
    section_end(&s, dir, pack);
    SDL_free(s.hash);
    SDL_free(text);
    return 1;
}

typedef struct Names { char **name; int n, cap; } Names;

/* the folders of the folder of the packs; one with a point in front is hidden */
static SDL_EnumerationResult SDLCALL dir_seen(void *user, const char *dir, const char *name)
{
    Names *l = user;
    SDL_PathInfo info;
    char path[TP_PATH];

    if (name[0] == '.' || SDL_snprintf(path, sizeof(path), "%s%s", dir, name) >= (int)sizeof(path)
        || !SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_DIRECTORY)
        return SDL_ENUM_CONTINUE;
    if (l->n == l->cap) {
        int cap = l->cap ? l->cap * 2 : 16;
        char **n = SDL_realloc(l->name, cap * sizeof(char *));
        if (n == NULL)
            return SDL_ENUM_FAILURE;
        l->name = n;
        l->cap = cap;
    }
    if ((l->name[l->n] = SDL_strdup(name)) != NULL)
        l->n++;
    return SDL_ENUM_CONTINUE;
}

typedef struct Walk { const char *pack, *rel; int depth; } Walk;      /* rel: the folder, from the pack, with a '/' at the end */

/* the images of a folder of a pack and of the folders in it; one with a point in front is hidden */
static SDL_EnumerationResult SDLCALL tree_seen(void *user, const char *dir, const char *name)
{
    const Walk *w = user;
    SDL_PathInfo info;
    Uint64 hash;
    char path[TP_PATH], *rel;

    if (name[0] == '.' || SDL_snprintf(path, sizeof(path), "%s%s", dir, name) >= (int)sizeof(path)
        || !SDL_GetPathInfo(path, &info))
        return SDL_ENUM_CONTINUE;
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        if (w->depth == TREE_DEPTH) {
            warnf("%s: %s%s: too many folders one inside the other: left out", w->pack, w->rel, name);
        } else if (SDL_asprintf(&rel, "%s%s/", w->rel, name) >= 0) {
            Walk in = { w->pack, rel, w->depth + 1 };
            if (!SDL_EnumerateDirectory(path, tree_seen, &in))
                warnf("%s: cannot read all of %s", w->pack, rel);
            SDL_free(rel);
        }
        return SDL_ENUM_CONTINUE;
    }
    if (info.type != SDL_PATHTYPE_FILE)
        return SDL_ENUM_CONTINUE;
    if (w->depth > 0 && SDL_strcasecmp(name, "pack.ini") == 0)
        warnf("%s: %s%s: only the one in the folder of the pack is read", w->pack, w->rel, name);
    if (!image_name(name, &hash))
        return SDL_ENUM_CONTINUE;
    if (t_n == t_cap) {
        int cap = t_cap ? t_cap * 2 : 256;
        Image *n = SDL_realloc(t_img, cap * sizeof(Image));
        if (n == NULL)
            return SDL_ENUM_FAILURE;
        t_img = n;
        t_cap = cap;
    }
    if (SDL_asprintf(&rel, "%s%s", w->rel, name) >= 0) {
        t_img[t_n].hash = hash;
        t_img[t_n].path = rel;
        t_img[t_n].stem = SDL_strlen(rel) - 4;
        t_img[t_n++].dds = SDL_strcmp(rel + SDL_strlen(rel) - 4, ".dds") == 0;
    }
    return SDL_ENUM_CONTINUE;
}

/* is it a pack: an image or pack.ini in the folder itself, not in the ones inside */
static SDL_EnumerationResult SDLCALL pack_seen(void *user, const char *dir, const char *name)
{
    SDL_PathInfo info;
    Uint64 hash;
    char path[TP_PATH];

    if (name[0] == '.' || (SDL_strcmp(name, "pack.ini") != 0 && !image_name(name, &hash))
        || SDL_snprintf(path, sizeof(path), "%s%s", dir, name) >= (int)sizeof(path)
        || !SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE)
        return SDL_ENUM_CONTINUE;
    *(int *)user = 1;
    return SDL_ENUM_SUCCESS;
}

/* 0: the folder has nothing of a pack */
static int pack_read(const char *dir, const char *pack)
{
    Walk w = { pack, "", 0 };
    TpEntry e;
    int n0 = p_n, ini, i;

    if (!SDL_EnumerateDirectory(dir, tree_seen, &w))
        warnf("pack %s: cannot read all of %s", pack, dir);
    if (t_n > 1)
        SDL_qsort(t_img, t_n, sizeof(Image), image_cmp);
    for (i = 1; i < t_n; i++)
        if (t_img[i].hash == t_img[i - 1].hash
            && (t_img[i].stem != t_img[i - 1].stem || SDL_strncmp(t_img[i].path, t_img[i - 1].path, t_img[i].stem) != 0))
            warnf("%s: %s is used, not %s: the same texture", pack, t_img[i].path, t_img[i - 1].path);
    ini = ini_read(dir, pack);
    for (i = 0; i < t_n; i++) {                 /* the ones that pack.ini does not tell about */
        if (tp_find(t_img[i].hash) != NULL)
            continue;
        SDL_zero(e);
        e.color[0] = e.color[1] = e.color[2] = 1.0f;
        e.path = own_image(dir, t_img[i].hash);
        if (e.path != NULL && !entry_add(&e, &t_img[i].hash, 1))
            SDL_free(e.path);
    }
    for (i = 0; i < t_n; i++)
        SDL_free(t_img[i].path);
    SDL_free(t_img);
    t_img = NULL;
    t_n = t_cap = 0;
    if (!ini && p_n == n0)
        return 0;
    sdlp_log("textures: pack %s: %d images", pack, p_n - n0);
    return 1;
}

static int SDLCALL name_cmp(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int c = SDL_strcasecmp(x, y);

    return c != 0 ? c : SDL_strcmp(x, y);
}

int tp_packs_open(const char *root)
{
    char dir[TP_PATH];
    Names l;
    SDL_PathInfo info;
    int i, one = 0;

    for (i = 0; i < p_n; i++)
        SDL_free(p_ent[i].path);
    SDL_free(p_map);
    p_map = NULL;
    p_mapsize = p_mapn = 0;
    p_n = 0;
    if (!SDL_GetPathInfo(root, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
        warnf("no folder %s (TexturePacks is the folder of the packs)", root);
        return 0;
    }
    SDL_EnumerateDirectory(root, pack_seen, &one);
    if (one) {
        pack_read(root, root);
        return p_n;
    }
    SDL_zero(l);
    if (!SDL_EnumerateDirectory(root, dir_seen, &l))
        warnf("cannot read all of %s", root);
    if (l.n > 1)
        SDL_qsort(l.name, l.n, sizeof(char *), name_cmp);
    for (i = l.n - 1; i >= 0; i--) {            /* from the last: the first entry of a hash stays */
        if (SDL_snprintf(dir, sizeof(dir), "%s/%s", root, l.name[i]) < (int)sizeof(dir) && !pack_read(dir, l.name[i]))
            sdlp_log("textures: pack %s: 0 images, or all of them in the packs after it", l.name[i]);
        SDL_free(l.name[i]);
    }
    SDL_free(l.name);
    return p_n;
}

/* ---- the paint of the cars ---- */

/* mrc_hsv_to_rgb and mrc_tint_pixel_1555 of the game (seg125), with 8 bits a channel; to B, G, R */
static void tint_color(const Uint8 *tint, int bright, Uint8 *bgr)
{
    int h = tint[0], s = tint[1], v, sector, x, frac, p, q, t, r = 0, g = 0, b = 0;
    float br = (float)bright;

    if (tint[3] != 0xff)
        br = br / (255.0f - tint[3]);
    v = (int)(tint[2] * br);
    if (v > 0xff)
        v = 0xff;
    if (v > 0 && s == 0) {
        r = g = b = v;
    } else if (v > 0) {
        sector = (h * 6) >> 8;
        x = h * 6 - (sector << 8);              /* 0 to 255 */
        frac = (x << 16) / 0x100;
        p = ((0x100 - s) * v) >> 8;
        q = ((0x100 - (int)(((Sint64)s * frac + 0x8000) >> 16)) * v) >> 8;
        t = ((0x100 - (int)(((Sint64)s * (0x10000 - frac) + 0x8000) >> 16)) * v) >> 8;
        switch (sector) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
        }
    }
    bgr[0] = (Uint8)SDL_clamp(b, 0, 255);
    bgr[1] = (Uint8)SDL_clamp(g, 0, 255);
    bgr[2] = (Uint8)SDL_clamp(r, 0, 255);
}

void tp_paint(void *bgra, size_t n, const TpPaint *paint)
{
    Uint8 lut[4][256][3], *d = bgra;
    size_t i;
    int k;

    for (k = 0; k < 4; k++)
        for (i = 0; i < 256; i++)
            tint_color(paint->tint[k], (int)i, lut[k][i]);
    for (i = 0; i < n; i++, d += 4) {
        if (d[3] == 0) {
            d[0] = d[1] = d[2] = 0;
        } else if (d[3] != 0xff) {
            k = d[3] < 0x40 ? 3 : d[3] < 0x80 ? 2 : d[3] < 0xc4 ? 1 : 0;
            SDL_memcpy(d, lut[k][d[0]], 3);
            d[3] = 0xff;
        }
    }
}

/* ---- images ---- */

#define FILE_MAX_BYTES (256u << 20)

void tp_image_free(TpImage *img)
{
    SDL_free(img->mem);
    SDL_zerop(img);
}

static int size_ok(Uint32 w, Uint32 h, int maxsize, char *err, size_t n)
{
    if (w >= 1 && h >= 1 && w <= (Uint32)maxsize && h <= (Uint32)maxsize)
        return 1;
    SDL_snprintf(err, n, "%ux%u: the greatest size is %d", (unsigned)w, (unsigned)h, maxsize);
    return 0;
}

/* the levels of an image from its pixels */
static int image_levels(TpImage *img, const Uint8 *px, int pitch, int w, int h, int cutout)
{
    size_t total = 0;
    Uint8 *d;
    int lw = w, lh = h, n = 0, y;

    for (;;) {
        total += (size_t)lw * lh * 4;
        n++;
        if (lw == 1 && lh == 1)
            break;
        lw = lw > 1 ? lw / 2 : 1;
        lh = lh > 1 ? lh / 2 : 1;
    }
    d = SDL_malloc(total);
    if (d == NULL)
        return 0;
    img->mem = d;
    img->fmt = TP_BGRA;
    img->nlevels = n;
    img->bytes = total;
    for (y = 0; y < h; y++)
        SDL_memcpy(d + (size_t)y * w * 4, px + (size_t)y * pitch, (size_t)w * 4);
    if (cutout)
        tp_bleed_edges(d, w, h);
    for (y = 0; y < n; y++) {
        img->level[y].w = w;
        img->level[y].h = h;
        img->level[y].size = (size_t)w * h * 4;
        img->level[y].px = d;
        if (y + 1 < n)
            tp_mip_half(d + img->level[y].size, d, w, h);
        d += img->level[y].size;
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return 1;
}

static int png_load(TpImage *img, const Uint8 *data, size_t size, const TpWant *want, char *err, size_t n)
{
    SDL_Surface *s, *c;
    int ok = 0;

    /* the size before anything is decoded: IHDR is always the first chunk */
    if (size < 33 || SDL_memcmp(data + 12, "IHDR", 4) != 0) {
        SDL_snprintf(err, n, "a broken PNG");
        return 0;
    }
    if (!size_ok((Uint32)data[16] << 24 | data[17] << 16 | data[18] << 8 | data[19],
                 (Uint32)data[20] << 24 | data[21] << 16 | data[22] << 8 | data[23], want->maxsize, err, n))
        return 0;
    s = SDL_LoadPNG_IO(SDL_IOFromConstMem(data, size), true);
    c = s != NULL ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_BGRA32) : NULL;
    if (c == NULL)
        SDL_snprintf(err, n, "%s", SDL_GetError());
    else {
        if (want->painted)                      /* BGRA32: 4 bytes a texel, the rows with nothing between them */
            tp_paint(c->pixels, (size_t)c->pitch / 4 * c->h, &want->paint);
        ok = image_levels(img, c->pixels, c->pitch, c->w, c->h, want->cutout);
        if (!ok)
            SDL_snprintf(err, n, "no memory");
    }
    SDL_DestroySurface(c);
    SDL_DestroySurface(s);
    return ok;
}

static Uint32 le32(const Uint8 *p)
{
    return p[0] | (Uint32)p[1] << 8 | (Uint32)p[2] << 16 | (Uint32)p[3] << 24;
}

/* DDS with BC1, BC3 or BC7: its levels as they are. The image keeps the file, which is the 1 of the return */
static int dds_load(TpImage *img, Uint8 *data, size_t size, const TpWant *want, char *err, size_t n)
{
    static const char *const names[] = { "", "BC1", "BC3", "BC7" };
    size_t pos = 128;
    Uint32 w, h, levels, four;
    int fmt = 0, i;

    if (size < 128 || le32(data + 4) != 124 || le32(data + 76) != 32) {
        SDL_snprintf(err, n, "a broken DDS");
        return 0;
    }
    h = le32(data + 12);
    w = le32(data + 16);
    levels = le32(data + 28);
    four = (le32(data + 80) & 4) ? le32(data + 84) : 0;
    if (four == SDL_FOURCC('D', 'X', 'T', '1')) {
        fmt = TP_BC1;
    } else if (four == SDL_FOURCC('D', 'X', 'T', '5')) {
        fmt = TP_BC3;
    } else if (four == SDL_FOURCC('D', 'X', '1', '0') && size >= 148) {
        switch (le32(data + 128)) {             /* DXGI_FORMAT, the _UNORM and the _SRGB */
        case 71: case 72: fmt = TP_BC1; break;
        case 77: case 78: fmt = TP_BC3; break;
        case 98: case 99: fmt = TP_BC7; break;
        }
        if (le32(data + 132) != 3 || le32(data + 140) != 1)     /* one 2D texture */
            fmt = 0;
        pos = 148;
    }
    if (fmt == 0 || (le32(data + 112) & 0x200200) != 0) {       /* nor a cube or a volume */
        SDL_snprintf(err, n, "a DDS that is not a 2D texture in BC1, BC3 or BC7");
        return 0;
    }
    if (want->painted) {
        SDL_snprintf(err, n, "the paint of a car needs a PNG");
        return 0;
    }
    if (!(want->formats & (1 << fmt))) {
        SDL_snprintf(err, n, "the card does not take %s", names[fmt]);
        return 0;
    }
    if (!size_ok(w, h, want->maxsize, err, n))
        return 0;
    if (levels == 0)
        levels = 1;
    for (i = 0; i < TP_LEVELS && (Uint32)i < levels; i++) {
        size_t s = (size_t)((w + 3) / 4) * ((h + 3) / 4) * (fmt == TP_BC1 ? 8 : 16);
        if (s > size - pos) {
            SDL_snprintf(err, n, "a DDS cut short, in level %d", i);
            return 0;
        }
        img->level[i].w = (int)w;
        img->level[i].h = (int)h;
        img->level[i].size = s;
        img->level[i].px = data + pos;
        img->bytes += s;
        pos += s;
        if (w == 1 && h == 1) {
            i++;
            break;
        }
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    img->nlevels = i;
    img->fmt = fmt;
    img->mem = data;
    return 1;
}

int tp_image_load(TpImage *img, const char *path, const TpWant *want, char *err, size_t errsize)
{
    SDL_PathInfo info;
    Uint8 *data;
    size_t size;
    int ok = 0;

    SDL_zerop(img);
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) {
        SDL_snprintf(err, errsize, "no such file");
        return 0;
    }
    if (info.size > FILE_MAX_BYTES) {
        SDL_snprintf(err, errsize, "the file is too big");
        return 0;
    }
    data = SDL_LoadFile(path, &size);
    if (data == NULL) {
        SDL_snprintf(err, errsize, "%s", SDL_GetError());
        return 0;
    }
    if (size >= 8 && SDL_memcmp(data, "\x89PNG\r\n\x1a\n", 8) == 0)
        ok = png_load(img, data, size, want, err, errsize);
    else if (size >= 4 && SDL_memcmp(data, "DDS ", 4) == 0)
        ok = dds_load(img, data, size, want, err, errsize);
    else
        SDL_snprintf(err, errsize, "neither PNG nor DDS");
    if (img->mem != data)
        SDL_free(data);
    if (!ok)
        SDL_zerop(img);
    return ok;
}

/* ---- the threads that read them ---- */

#define L_THREADS   4
#define L_DONE_MAX  (256u << 20)        /* read and not taken yet: the threads wait above it */

typedef struct Job {
    struct Job *next;
    void *user;
    TpWant want;
    TpImage img;
    int ok;
    char path[1];
} Job;

static SDL_Mutex *l_mx;
static SDL_Condition *l_work, *l_done;  /* something for the threads; something from them */
static Job *l_todo, *l_todo_end, *l_ready;
static int l_busy;
static size_t l_ready_bytes;

static int SDLCALL load_thread(void *arg)
{
    char err[256];

    (void)arg;
    SDL_LockMutex(l_mx);
    for (;;) {
        Job *j;

        while (l_todo == NULL || l_ready_bytes > L_DONE_MAX)
            SDL_WaitCondition(l_work, l_mx);
        j = l_todo;
        l_todo = j->next;
        l_busy++;
        SDL_UnlockMutex(l_mx);
        j->ok = tp_image_load(&j->img, j->path, &j->want, err, sizeof(err));
        if (!j->ok)
            warnf("%s: %s", j->path, err);
        SDL_LockMutex(l_mx);
        l_busy--;
        l_ready_bytes += j->img.bytes;
        j->next = l_ready;
        l_ready = j;
        SDL_BroadcastCondition(l_done);
    }
    return 0;
}

void tp_load_submit(void *user, const char *path, const TpWant *want)
{
    size_t n = SDL_strlen(path);
    Job *j = SDL_calloc(1, sizeof(Job) + n);
    int i, threads;

    if (j == NULL)
        return;
    j->user = user;
    j->want = *want;
    SDL_memcpy(j->path, path, n + 1);
    if (l_mx == NULL) {
        l_mx = SDL_CreateMutex();
        l_work = SDL_CreateCondition();
        l_done = SDL_CreateCondition();
        threads = SDL_clamp(SDL_GetNumLogicalCPUCores() / 2, 1, L_THREADS);
        for (i = 0; i < threads; i++)
            SDL_DetachThread(SDL_CreateThread(load_thread, "textures", NULL));
    }
    SDL_LockMutex(l_mx);
    if (l_todo == NULL)
        l_todo = j;
    else
        l_todo_end->next = j;
    l_todo_end = j;
    SDL_SignalCondition(l_work);
    SDL_UnlockMutex(l_mx);
}

int tp_load_poll(void **user, TpImage *img, int wait)
{
    Job *j;
    int r;

    if (l_mx == NULL)
        return 0;
    SDL_LockMutex(l_mx);
    while (wait && l_ready == NULL && (l_todo != NULL || l_busy != 0))
        SDL_WaitCondition(l_done, l_mx);
    j = l_ready;
    if (j != NULL) {
        l_ready = j->next;
        l_ready_bytes -= j->img.bytes;
        SDL_BroadcastCondition(l_work);
    }
    SDL_UnlockMutex(l_mx);
    if (j == NULL)
        return 0;
    *user = j->user;
    *img = j->img;
    r = j->ok ? 1 : -1;
    SDL_free(j);
    return r;
}

void tp_load_cancel(void)
{
    TpImage img;
    void *user;
    Job *j;

    if (l_mx == NULL)
        return;
    SDL_LockMutex(l_mx);
    while ((j = l_todo) != NULL) {
        l_todo = j->next;
        SDL_free(j);
    }
    SDL_UnlockMutex(l_mx);
    while (tp_load_poll(&user, &img, 1) != 0)
        tp_image_free(&img);
}
