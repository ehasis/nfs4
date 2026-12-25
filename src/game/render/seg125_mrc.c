/* seg125: .fce car model handling (mrc_*): part geometry, mirroring/scaling, damage state, texture
   building (1555/4444 uploads, tinting), draw list and the per-part transform/light/queue path.
   Original module game\mrc.c. Float notes: float variables are rounded to 32 bits when stored; the
   matrix-vector sums keep x87 extended precision between operations (left to right). */
#include "nfs4.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "sdl_video.h"          /* sdlv_tex_painted */

/* offset helper: data tables of a model start 0x2038 bytes after the header */
#define MB(mrc, off)   ((char *)(mrc) + 0x2038 + (off))

/* ---- globals (names local to this module) ---- */
#define m_light_dir         ((float *)&g_mrc_light_dir)
#define m_env_matrix        ((float *)&g_mrc_env_matrix)
/* render arena cursor and base (data block), read as pointers */
#define ARENA_CUR           (*(char **)&g_arena_cursor)
#define ARENA_BASE          (*(char **)&g_node_base)

/* the polys of a model (Mrc +0x4): the model is the .fce file image, so on x86-64 the pointer lives in its side vector
   (D36); the word of the type stays */
#define MRC_POLYS(m)   (*(MrcPoly **)PSLOT_BUF(m, &(m)->polys))
/* The runtime polys of a model (MRC_POLYS(mrc), MrcPoly of the types) are type 3 RPoly nodes: the draw list hands them
   to zsort and the renderer as they are (mrc_get_draw_list) or copied into the render arena
   (mrc_copy_draw_list_to_temp), and seg059 reads them as RPoly. So on x86-64 with the layout they take the layout
   of option B of spec R09b T06/D33 (seg026 PolyRec/QuadRec): the i686 header (0x20) in place with a 4-byte marker
   for each pointer, the header pointers in the block of RPoly right after it (P64_RPoly_<off>), the body (+0x20 on)
   moved by RP_SHIFT. The +0x18 word is the THRASH texture handle (an int, in place; D33: node types 2/3), and the
   slots of +0x14 (fourth vertex) and +0x18 of the block are unused. MrcRP is that view (the MrcPoly of the types,
   whose block lies past the body, is not used on x86-64); MP_SIZE is the step of the array of MRC_POLYS(mrc). On i686
   MrcRP is MrcPoly (0x84). R09b T07. */
#define RP_SHIFT            (PSIZE(RPoly) - 0x20)
typedef struct MrcRP {
    unsigned int _p32_next;      /* 0x00 */
    unsigned short vert_count;   /* 0x04: the RPoly type (3) */
    unsigned char tex_index;     /* 0x06 */
    unsigned char flags;         /* 0x07 */
    unsigned int _p32_v[4];      /* 0x08 (0x14: the fourth vertex of RPoly, not used by a triangle) */
    int texture;                 /* 0x18: THRASH handle (int) */
    unsigned char _pad_1c[0x4];  /* 0x1c */
    struct MrcRP *next;          /* the block of RPoly: the pointer of 0x00 */
    MrcVertex *v0, *v1, *v2;     /* the pointers of 0x08, 0x0c, 0x10 */
    void *_v3;                   /* the pointer of 0x14 (not used) */
    void *_mat;                  /* the pointer of 0x18 (not used: the texture is the int handle) */
    float uv[6];                 /* 0x20 + RP_SHIFT */
    unsigned char _pad_38[0x8];
    unsigned int colors[3];      /* 0x40 + RP_SHIFT */
    unsigned char _pad_4c[0x4];
    int env_texture;             /* 0x50 + RP_SHIFT */
    float env_uv[6];             /* 0x54 + RP_SHIFT */
    unsigned char _pad_6c[0x8];
    unsigned int env_colors[3];  /* 0x74 + RP_SHIFT */
    unsigned char _pad_80[0x4];
} MrcRP;
_Static_assert(__builtin_offsetof(MrcRP, next) == P64_RPoly_0x0 && __builtin_offsetof(MrcRP, v0) == P64_RPoly_0x8 &&
               __builtin_offsetof(MrcRP, v2) == P64_RPoly_0x10 && __builtin_offsetof(MrcRP, _mat) == P64_RPoly_0x18 &&
               __builtin_offsetof(MrcRP, texture) == 0x18 && __builtin_offsetof(MrcRP, uv) == 0x20 + RP_SHIFT &&
               __builtin_offsetof(MrcRP, env_texture) == 0x50 + RP_SHIFT &&
               __builtin_offsetof(MrcRP, env_colors) == 0x74 + RP_SHIFT, "MrcRP: the RPoly layout of x86-64");
#define MP_SIZE             ((int)sizeof(MrcRP))  /* 0x84 on i686 */
#define MP_HEAD             (*(MrcRP **)&g_mrc_draw_list_head)
#define MP_TAIL             (*(MrcRP **)&g_mrc_draw_list_tail)

/* the empty-string tags the original passes to mem_alloc */

typedef char *(__stdcall *thrash_about_fn)(void);
typedef int (__stdcall *thrash_talloc_fn)(int, int, int, int, int);
typedef void (__stdcall *thrash_tupdate_fn)(int, void *, int);
typedef int (__cdecl *assert_fn)(int, int, char *, char *, int);

/* bounding box size of one part (half extents * 0.5 constant); 0 if the part does not exist */
/* 0x4ecac0 */
int mrc_get_part_size(Mrc *mrc, int part, float *out_xyz)
{
    float *v;
    int n, i;
    CC_F32 float maxx, minx, maxy, miny, maxz, minz;

    if (mrc == NULL || out_xyz == NULL || part >= mrc->num_parts || part < 0)
        return 0;
    n = mrc->part_vert_count[part];
    if (n == 0)
        return 0;
    v = (float *)(MB(mrc, mrc->verts_off) + mrc->part_first_vert[part] * 12);
    maxx = minx = v[0];
    maxy = miny = v[1];
    maxz = minz = v[2];
    out_xyz[0] = 0.0f;
    out_xyz[1] = 0.0f;
    out_xyz[2] = 0.0f;
    for (i = 1; i < n; i++) {
        if (!(maxx >= v[i * 3])) maxx = v[i * 3];
        if (minx > v[i * 3]) minx = v[i * 3];
        if (!(maxy >= v[i * 3 + 1])) maxy = v[i * 3 + 1];
        if (miny > v[i * 3 + 1]) miny = v[i * 3 + 1];
        if (!(maxz >= v[i * 3 + 2])) maxz = v[i * 3 + 2];
        if (minz > v[i * 3 + 2]) minz = v[i * 3 + 2];
    }
    out_xyz[0] = fabs(maxx - minx) * DAT_0059a254;
    out_xyz[1] = fabs(maxy - miny) * DAT_0059a254;
    out_xyz[2] = fabs(maxz - minz) * DAT_0059a254;
    return 1;
}

/* mirror the whole model in X: scale every part by (-1,1,1), negate part and dummy X origins */
/* 0x4eccf0 */
void mrc_mirror_model_x(Mrc *mrc)
{
    int i;
    float *p;

    for (i = 0; i < mrc->num_parts; i++) {
        mrc_scale_part_verts(mrc, i, -1.0f, 1.0f, 1.0f);
        p = (float *)((char *)mrc + 0x120 + i * 12);
        *p = *p * DAT_0059a25c;
    }
    for (i = 0; i < mrc->num_dummies; i++) {
        p = (float *)((char *)mrc + 0x5c + i * 12);
        *p = *p * DAT_0059a25c;
    }
}

/* multiply x/y/z of the part's vertices in the three vertex tables (current, damaged, base) */
/* 0x4ecda0 */
void mrc_scale_part_verts(Mrc *mrc, int part, float sx, float sy, float sz)
{
    int n, i, k;
    float *v;
    int offs[3];

    if (part < mrc->num_parts && -1 < part) {
        n = mrc->part_vert_count[part];
        offs[0] = mrc->verts_off;
        offs[1] = mrc->damaged_verts_off;
        offs[2] = mrc->base_verts_off;
        for (k = 0; k < 3; k++) {
            v = (float *)(MB(mrc, offs[k]) + mrc->part_first_vert[part] * 12);
            for (i = 0; i < n; i++) {
                v[i * 3] = v[i * 3] * sx;
                v[i * 3 + 1] = v[i * 3 + 1] * sy;
                v[i * 3 + 2] = v[i * 3 + 2] * sz;
            }
        }
    }
}

/* 0x4ecfb0 */
void mrc_set_texture_mem_limit(int bytes)
{
    g_mrc_texture_mem_limit = bytes;
}

/* 0x4ecfd0 */
void mrc_set_texture_alloc_hook(void *fn)
{
    g_mrc_texture_alloc_hook = fn;
}

/* part name class: substring ":H" -> 0, ":M" -> 1, ":L" -> 2, ":T" -> 3, else 4 */
/* 0x4ecff0 */
int mrc_classify_part_name(Mrc *mrc, int part)
{
    char *name;

    if (-1 < part && part < mrc->num_parts) {
        name = (char *)mrc + 0xe28 + part * 0x40;
        if (strstr(name, ":H") != NULL) return 0;
        if (strstr(name, ":M") != NULL) return 1;
        if (strstr(name, ":L") != NULL) return 2;
        if (strstr(name, ":T") != NULL) return 3;
    }
    return 4;
}

/* 0x4ed0c0 */
void mrc_set_show_flagged_polys(int v)
{
    m_show_flagged = v;
}

/* flag the runtime polys of a part whose vertices are damaged; returns change bits (1 = poly
   switched to damaged texture/uv, 4 = poly got the 0x20 flag) */
/* 0x4ed0e0 */
unsigned int mrc_update_damage_poly_flags(Mrc *mrc, int part)
{
    unsigned int ret = 0;
    unsigned int dmg_any = 0;
    unsigned int dmg_big = 0;
    int n;
    MrcFace *f;
    MrcRP *poly;
    unsigned int *vf;
    float *dmg;

    n = mrc->part_poly_count[part];
    f = (MrcFace *)(MB(mrc, mrc->faces_off) + mrc->part_first_poly[part] * 0x38);
    vf = (unsigned int *)(MB(mrc, mrc->vflags_off) + mrc->part_first_vert[part] * 4);
    dmg = (float *)(MB(mrc, mrc->damage_off) + mrc->part_first_vert[part] * 4);
    while (--n != -1) {
        if ((f->flags & 0x3e0) != 0) {
            if (((vf[f->vert0] | vf[f->vert1] | vf[f->vert2]) & 1) != 0) {
                dmg_any |= f->flags & 0x3c0;
                if (dmg[f->vert0] > DAT_0059a26c)
                    dmg_big |= f->flags & 0x3c0;
            }
        }
        f++;
    }
    n = mrc->part_poly_count[part];
    f = (MrcFace *)(MB(mrc, mrc->faces_off) + mrc->part_first_poly[part] * 0x38);
    poly = (MrcRP *)MRC_POLYS(mrc) + mrc->part_first_poly[part];
    while (--n != -1) {
        if ((f->flags & 0x3e0) != 0) {
            if (((vf[f->vert0] | vf[f->vert1] | vf[f->vert2]) & 1) != 0 || (dmg_any & f->flags) != 0) {
                if ((poly->flags & 0x10) == 0) {
                    ret |= 1;
                    poly->flags |= 0x10;
                    poly->uv[0] = 0.0f;
                    poly->uv[1] = 0.0f;
                    poly->uv[2] = 0.0f;
                    poly->uv[3] = 1.0f;
                    poly->uv[4] = 1.0f;
                    poly->uv[5] = 1.0f;
                }
                if ((dmg_big & f->flags) != 0 && ((f->flags >> 8) & 4) != 0 && (poly->flags & 0x20) == 0) {
                    poly->flags |= 0x20;
                    ret |= 4;
                }
            }
        }
        f++;
        poly++;
    }
    return ret;
}

/* deform the part around (x,y,z): vertices within radius blend toward the damaged shape by
   strength (clamped 0..1); returns 2 if any vertex changed, | poly flag bits */
/* 0x4ed390 */
unsigned int mrc_apply_damage_sphere(Mrc *mrc, int part, float x, float y, float z, float strength, float radius)
{
    unsigned int ret = 0;
    CC_F32 float r2, ff;
    int n, first;
    float *cur_v, *dam_v, *base_v, *cur_n, *dam_n, *base_n, *dmg, *scratch;
    unsigned char *vflags;
    float d[3];
    float *pp;

    r2 = radius * radius;
    if (!(strength >= 0.0f)) strength = 0.0f;
    else if (strength > 1.0f) strength = 1.0f;
    ff = 1.0f - strength;
    if (mrc == NULL)
        return 0;
    if (mrc->num_parts <= part || part < 0)
        return 0;
    n = mrc->part_vert_count[part];
    if (n == 0)
        return 0;
    first = mrc->part_first_vert[part];
    cur_v = (float *)(MB(mrc, mrc->verts_off) + first * 12);
    dam_v = (float *)(MB(mrc, mrc->damaged_verts_off) + first * 12);
    base_v = (float *)(MB(mrc, mrc->base_verts_off) + first * 12);
    cur_n = (float *)(MB(mrc, mrc->normals_off) + first * 12);
    dam_n = (float *)(MB(mrc, mrc->damaged_normals_off) + first * 12);
    base_n = (float *)(MB(mrc, mrc->base_normals_off) + first * 12);
    vflags = (unsigned char *)(MB(mrc, mrc->vflags_off) + first * 4);
    dmg = (float *)(MB(mrc, mrc->damage_off) + first * 4);
    scratch = (float *)MB(mrc, mrc->scratch_a_off);
    pp = (float *)((char *)mrc + 0x120 + part * 12);
    d[0] = pp[0] - x;
    d[1] = pp[1] - y;
    d[2] = pp[2] - z;
    vec3_array_add(n, base_v, d, scratch);
    while (--n != -1) {
        if (!(*dmg >= strength)) {
            if (!(scratch[1] * scratch[1] + scratch[0] * scratch[0] + scratch[2] * scratch[2] >= r2)) {
                *dmg = strength;
                *vflags |= 1;
                cur_v[0] = ff * base_v[0] + strength * dam_v[0];
                cur_v[1] = ff * base_v[1] + strength * dam_v[1];
                cur_v[2] = ff * base_v[2] + strength * dam_v[2];
                cur_n[0] = ff * base_n[0] + strength * dam_n[0];
                cur_n[1] = ff * base_n[1] + strength * dam_n[1];
                cur_n[2] = ff * base_n[2] + strength * dam_n[2];
                ret |= 2;
            }
        }
        dmg++;
        scratch += 3;
        dam_v += 3;
        cur_v += 3;
        base_v += 3;
        cur_n += 3;
        base_n += 3;
        dam_n += 3;
        vflags += 4;
    }
    ret |= mrc_update_damage_poly_flags(mrc, part);
    return ret;
}

/* copy of a damage state with every factor multiplied by scale; NULL if the state is not type 0
   (the allocation is still made first, as in the original) */
/* 0x4ed750 */
int *mrc_scale_damage_state(int *state, float scale)
{
    int n;
    int *copy;
    float *src, *dst;

    n = state[2];
    copy = mem_alloc((&DAT_0059a274), n * 4 + 0xc, 0);
    if (state[0] != 0)
        return NULL;
    src = (float *)(state + 3);
    dst = (float *)(copy + 3);
    copy[0] = state[0];
    copy[1] = state[1];
    copy[2] = state[2];
    while (--n != -1) {
        *dst = *src * scale;
        src++;
        dst++;
    }
    return copy;
}

/* snapshot of the per-vertex damage factors: {0, magic, count, factors...}; size in *size_out */
/* 0x4ed7f0 */
int *mrc_save_damage_state(Mrc *mrc, int *size_out)
{
    int *state;
    int *src, *dst;
    int n;

    src = (int *)MB(mrc, mrc->damage_off);
    n = mrc->num_verts;
    *size_out = n * 4 + 0xc;
    state = mem_alloc((&DAT_0059a275), *size_out, 0);
    state[0] = 0;
    state[1] = mrc->magic;
    state[2] = mrc->num_verts;
    dst = state + 3;
    while (--n != -1) {
        *dst = *src;
        src++;
        dst++;
    }
    return state;
}

/* restore a saved damage state scaled by `scale`; 0 if it does not fit this model */
/* 0x4ed8a0 */
int mrc_apply_damage_state(Mrc *mrc, int *state, float scale)
{
    int n, i;
    float *src;
    float *cur_v, *dam_v, *base_v, *cur_n, *dam_n, *base_n, *dmg;
    unsigned char *vflags;
    CC_F32 float f, ff;

    n = mrc->num_verts;
    if (state[0] != 0)
        return 0;
    if (state[1] != (int)mrc->magic)
        return 0;
    if (state[2] != mrc->num_verts)
        return 0;
    src = (float *)(state + 3);
    cur_v = (float *)MB(mrc, mrc->verts_off);
    dam_v = (float *)MB(mrc, mrc->damaged_verts_off);
    base_v = (float *)MB(mrc, mrc->base_verts_off);
    cur_n = (float *)MB(mrc, mrc->normals_off);
    dam_n = (float *)MB(mrc, mrc->damaged_normals_off);
    base_n = (float *)MB(mrc, mrc->base_normals_off);
    vflags = (unsigned char *)MB(mrc, mrc->vflags_off);
    dmg = (float *)MB(mrc, mrc->damage_off);
    while (--n != -1) {
        *dmg = *src * scale;
        if ((*(unsigned int *)dmg & 0x7fffffff) != 0) {
            f = *dmg;
            ff = 1.0f - f;
            *vflags |= 1;
            cur_v[0] = ff * base_v[0] + f * dam_v[0];
            cur_v[1] = ff * base_v[1] + f * dam_v[1];
            cur_v[2] = ff * base_v[2] + f * dam_v[2];
            cur_n[0] = ff * base_n[0] + f * dam_n[0];
            cur_n[1] = ff * base_n[1] + f * dam_n[1];
            cur_n[2] = ff * base_n[2] + f * dam_n[2];
        }
        dmg++;
        src++;
        vflags += 4;
        cur_v += 3;
        base_v += 3;
        dam_v += 3;
        cur_n += 3;
        base_n += 3;
        dam_n += 3;
    }
    for (i = 0; i < mrc->num_parts; i++)
        mrc_update_damage_poly_flags(mrc, i);
    return 1;
}

/* index of the part whose name equals `name`, or -1 */
/* 0x4edae0 */
int mrc_find_part_by_name(Mrc *mrc, char *name)
{
    int i;

    if (name != NULL) {
        for (i = 0; i < mrc->num_parts; i++) {
            if (strcmp((char *)mrc + 0xe28 + i * 0x40, name) == 0)
                return i;
        }
    }
    return -1;
}

/* index of the first dummy whose name contains `name`, or -1 */
/* 0x4edb40 */
int mrc_find_dummy_by_name(Mrc *mrc, char *name)
{
    int i;

    if (name != NULL) {
        for (i = 0; i < mrc->num_dummies; i++) {
            if (strstr((char *)mrc + 0xa28 + i * 0x40, name) != NULL)
                return i;
        }
    }
    return -1;
}

/* texture format of the video driver: 3 (1555) or 7 (4444); fatal if neither is supported */
/* 0x4edba0 */
int mrc_pick_texture_format(void)
{
    char *info;
    unsigned char *caps;

    info = ((thrash_about_fn)p_THRASH_about)();
    caps = *(unsigned char **)PSLOT(ThAbout, info, 0x30);
    if ((caps[0xc] & 1) == 0) {
        if ((caps[0x1c] & 1) == 0)
            fatal_error((&DAT_0059a276));
        return 7;
    }
    return 3;
}

/* allocate a texture (w x h) through the installed hook or the THRASH driver; returns the handle */
/* 0x4edbf0 */
int mrc_alloc_texture(int w, int h)
{
    int fmt;

    fmt = mrc_pick_texture_format();
    if (g_mrc_texture_alloc_hook != NULL)
        return ((thrash_talloc_fn)g_mrc_texture_alloc_hook)(w, h, fmt, 0, 0);
    return ((thrash_talloc_fn)p_THRASH_talloc)(w, h, fmt, 0, 0);
}

/* upload 1555 pixels: format 3 as is, format 7 converted to 4444 in a temp buffer */
/* 0x4edc50 */
void mrc_upload_texture(int handle, short *pixels, int w, int h)
{
    int fmt, n, i, v;
    unsigned short *tmp, *dst;
    short *src;

    fmt = mrc_pick_texture_format();
    if (fmt == 3) {
        ((thrash_tupdate_fn)p_THRASH_tupdate)(handle, pixels, 0);
        return;
    }
    if (fmt == 7) {
        n = w * h;
        tmp = mem_alloc((&DAT_0059a292), n * 2, 0x10);
        dst = tmp;
        src = pixels;
        for (i = 0; i < n; i++) {
            v = *src;
            if (v < 0)
                *dst = ((v >> 3) & 0xff00) | ((v >> 2) & 0xf0f0) | ((v >> 1) & 0xf00f);
            else
                *dst = 0;
            src++;
            dst++;
        }
        ((thrash_tupdate_fn)p_THRASH_tupdate)(handle, tmp, 0);
        mem_free(tmp);
        return;
    }
    fatal_error((&DAT_0059a293));
}

/* read the 16 car colors (HSV, converted to RGBA bytes) and the 12 byte dims block of car.fce
   inside <name>.viv */
/* 0x4edd70 */
void mrc_load_viv_car_colors(char *name, unsigned char *out_colors, int count, int *out_val, char *out_12bytes)
{
    char path[300];
    unsigned char raw[64];
    unsigned int *header;
    FILE *fp;               /* written by viv_load_header (seg139) */
    unsigned int off, size;
    int val;
    int i;
    int hsv[4], rgb[4];

    *out_val = 0;
    sprintf(path, &DAT_0059a2ac, name);       /* "%s.viv" */
    header = viv_load_header(path, (void **)&fp);
    viv_find_entry_by_path(header, &DAT_0059a2b3, &off, &size);   /* "car.fce" */
    if (size == 0) {
        viv_close(header, (void **)&fp);
        ((assert_fn)(uintptr_t)hook_stub_return_arg3)(9, 1, &DAT_0059a2cc, &DAT_0059a2bb, 0x2a4);
        return;
    }
    fseek(fp, off, 0);
    fseek(fp, 0x820, 1);
    fread(&val, 4, 1, fp);
    fseek(fp, off, 0);
    fseek(fp, 0x824, 1);
    fread(raw, 0x40, 1, fp);
    fseek(fp, off, 0);
    fseek(fp, 0x4c, 1);
    fread(out_12bytes, 0xc, 1, fp);
    viv_close(header, (void **)&fp);
    for (i = 0; i < count && i < 0x10; i++) {
        hsv[0] = raw[i * 4];
        hsv[1] = raw[i * 4 + 1];
        hsv[2] = raw[i * 4 + 2];
        hsv[3] = raw[i * 4 + 3];
        mrc_hsv_to_rgb(hsv, rgb);
        out_colors[i * 4] = (unsigned char)rgb[0];
        out_colors[i * 4 + 1] = (unsigned char)rgb[1];
        out_colors[i * 4 + 2] = (unsigned char)rgb[2];
        out_colors[i * 4 + 3] = (unsigned char)rgb[3];
    }
    *out_val = val;
}

/* RGBA (0..255 ints) -> HSV (hue 0..255 as 16.16 fixed point internally), alpha copied */
/* 0x4edf60 */
void mrc_rgb_to_hsv(int *rgba, int *hsv)
{
    int mx, mn, delta, q, r, h;
    int g_b, b_r, r_g;

    mx = rgba[2] < rgba[1] ? rgba[1] : rgba[2];
    if (mx < rgba[0]) mx = rgba[0];
    mn = rgba[1] < rgba[2] ? rgba[1] : rgba[2];
    if (rgba[0] < mn) mn = rgba[0];
    delta = mx - mn;
    hsv[3] = rgba[3];
    hsv[0] = 0;
    hsv[1] = 0;
    hsv[2] = mx;
    if (mx != 0 && delta != 0) {
        hsv[1] = (delta * 0x100) / mx;
        if (rgba[0] == mx) {
            g_b = rgba[1] - rgba[2];
            q = g_b / delta;
            r = g_b % delta;
            h = (int)(((long long)r << 16) / delta) + q * 0x10000;
        } else if (rgba[1] == mx) {
            b_r = rgba[2] - rgba[0];
            q = b_r / delta;
            r = b_r % delta;
            h = (int)(((long long)r << 16) / delta) + q * 0x10000 + 0x20000;
        } else {
            r_g = rgba[0] - rgba[1];
            q = r_g / delta;
            r = r_g % delta;
            h = (int)(((long long)r << 16) / delta) + q * 0x10000 + 0x40000;
        }
        hsv[0] = h;
        hsv[0] = hsv[0] / 6;
        if (hsv[0] < 0)
            *(short *)((char *)hsv + 2) += 1;
    }
    /* *256 / 65536 with rounding (imul, shr 16, adc) */
    hsv[0] = (int)(((long long)hsv[0] * 0x100 + 0x8000) >> 16);
    if (hsv[0] > 0xff) hsv[0] = 0xff;
    else if (hsv[0] < 0) hsv[0] = 0;
    if (hsv[1] > 0xff) hsv[1] = 0xff;
    else if (hsv[1] < 0) hsv[1] = 0;
    if (hsv[2] > 0xff) hsv[2] = 0xff;
    else if (hsv[2] < 0) hsv[2] = 0;
}

/* HSV (0..255 ints) -> RGBA; an out-of-range sector leaves rgba[0..2] untouched (then clamped) */
/* 0x4ee210 */
void mrc_hsv_to_rgb(int *hsva, int *rgba)
{
    int sector, frac, p, q, t, x;

    rgba[3] = hsva[3];
    if (hsva[2] <= 0) {
        rgba[0] = 0;
        rgba[1] = 0;
        rgba[2] = 0;
    } else if (hsva[1] <= 0) {
        rgba[0] = hsva[2];
        rgba[1] = hsva[2];
        rgba[2] = hsva[2];
    } else {
        sector = (hsva[0] * 6) >> 8;
        x = (int)((double)hsva[0] * DAT_0059a2d4 - (double)(sector << 8));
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
        default: break;
        }
    }
    if (rgba[0] > 0xff) rgba[0] = 0xff;
    else if (rgba[0] < 0) rgba[0] = 0;
    if (rgba[1] > 0xff) rgba[1] = 0xff;
    else if (rgba[1] < 0) rgba[1] = 0;
    if (rgba[2] > 0xff) rgba[2] = 0xff;
    else if (rgba[2] < 0) rgba[2] = 0;
}

/* recolor one 1555 pixel with a tint (h, s, v scale, alpha); 0 for a transparent pixel */
/* 0x4ee550 */
unsigned int mrc_tint_pixel_1555(unsigned int pixel, unsigned char *tint)
{
    CC_F32 float br;
    int hsv[4], rgb[4];
    int v;

    if ((pixel & 0x8000) == 0)
        return 0;
    br = (float)((pixel << 3) & 0xff);
    if (tint[3] != 0xff)
        br = br / (DAT_0059a2dc - tint[3]);
    hsv[0] = tint[0];
    hsv[1] = tint[1];
    v = (int)(tint[2] * br);
    if (v > 0xff) v = 0xff;
    hsv[2] = v;
    hsv[3] = tint[3];
    mrc_hsv_to_rgb(hsv, rgb);
    return (unsigned int)(((rgb[0] >> 3) << 10) | 0x8000 | ((rgb[1] >> 3) << 5) | (rgb[2] >> 3));
}

/* RGBA8888 source -> 1555 destination (w x h), nearest-neighbor resample, optional flips; the
   pixel alpha picks one of up to four tint colors (thresholds 0x40/0x80/0xc4/0xff).
   Original quirk: with flip_x the sampling position starts at w, not w-1. */
/* 0x4ee620 */
void mrc_convert_rgba_to_1555(unsigned short *dst, unsigned char *src, int src_w, int src_h, int w, int h,
                              int flip_x, int flip_y, unsigned char *tint0, unsigned char *tint1,
                              unsigned char *tint2, unsigned char *tint3)
{
    CC_F32 float sx;
    CC_F32 float sy, xf;
    int stepx, stepy, x0, x1, y0, y1, x, y;
    unsigned char *row, *px;
    unsigned int a, r, g, b, alpha;
    unsigned short *out;

    sx = (float)src_w / (float)w;
    sy = (float)src_h / (float)h;
    if (flip_x) {
        stepx = -1;
        x0 = w - 1;
        x1 = -1;
        *(unsigned int *)&sx ^= 0x80000000u;
    } else {
        stepx = 1;
        x0 = flip_x;
        x1 = w;
    }
    if (flip_y) {
        stepy = -1;
        y0 = h - 1;
        y1 = -1;
    } else {
        stepy = 1;
        y0 = flip_y;
        y1 = h;
    }
    out = dst;
    for (y = y0; y != y1; y += stepy) {
        row = src + (int)(y * sy) * src_w * 4;
        if (flip_x)
            xf = (float)w;
        else
            xf = 0.0f;
        for (x = x0; x != x1; x += stepx) {
            px = row + (int)xf * 4;
            a = px[3] != 0 ? 0x8000 : 0;
            r = px[2] >> 3;
            g = px[1] >> 3;
            b = px[0] >> 3;
            alpha = px[3];
            if (tint3 != NULL && alpha < 0x40)
                *out = (unsigned short)mrc_tint_pixel_1555((g << 5 | a | r << 10 | b) & 0xffff, tint3);
            else if (tint2 != NULL && alpha < 0x80)
                *out = (unsigned short)mrc_tint_pixel_1555((r << 10 | a | g << 5 | b) & 0xffff, tint2);
            else if (tint1 != NULL && alpha < 0xc4)
                *out = (unsigned short)mrc_tint_pixel_1555((r << 10 | a | g << 5 | b) & 0xffff, tint1);
            else if (tint0 != NULL && alpha < 0xff)
                *out = (unsigned short)mrc_tint_pixel_1555((r << 10 | a | g << 5 | b) & 0xffff, tint0);
            else
                *out = (unsigned short)(r << 10 | a | g << 5 | b);
            out++;
            xf = xf + sx;
        }
    }
}

/* recolor one RGBA palette entry (stored B,G,R,A) with a tint; alpha 0 entries are skipped */
/* 0x4ee950 */
void mrc_tint_palette_entry(unsigned char *rgba, unsigned char *tint)
{
    CC_F32 float br;
    int hsv[4], rgb[4];
    int v;

    if (rgba[3] != 0) {
        br = (float)rgba[2];
        if (tint[3] != 0xff)
            br = br / (DAT_0059a2e4 - tint[3]);
        hsv[0] = tint[0];
        hsv[1] = tint[1];
        v = (int)(tint[2] * br);
        if (v > 0xff) v = 0xff;
        hsv[2] = v;
        hsv[3] = tint[3];
        mrc_hsv_to_rgb(hsv, rgb);
        rgba[2] = (unsigned char)rgb[0];
        rgba[1] = (unsigned char)rgb[1];
        rgba[0] = (unsigned char)rgb[2];
    }
}

/* tint the 256 entries of a palette with the model color table entry nearest to `color` (four
   ints h,s,v,a); the alpha picks which tint (same thresholds as the 1555 conversion).
   The original returns the loop counter (255) and, with color == NULL, reads uninitialized
   stack for the tint pointers; here they are NULL (no tinting). */
/* 0x4eea10 */
void mrc_tint_palette256(unsigned char *mrc, unsigned char *pal, unsigned char *color)
{
    unsigned char t_color[4];
    unsigned char *tc = NULL, *tb = NULL, *ta = NULL, *tt = NULL;
    int idx, i;
    unsigned int al;

    if (color != NULL) {
        t_color[0] = color[0];
        t_color[1] = color[4];
        t_color[2] = color[8];
        t_color[3] = color[12];
        idx = mrc_find_nearest_color((Mrc *)mrc, (int *)color);
        tt = t_color;
        ta = mrc + idx * 4 + 0x864;
        tb = mrc + idx * 4 + 0x8a4;
        tc = mrc + idx * 4 + 0x8e4;
    }
    for (i = 0; i < 0x100; i++) {
        al = pal[i * 4 + 3];
        if (tc != NULL && al < 0x40)
            mrc_tint_palette_entry(pal + i * 4, tc);
        else if (tb != NULL && al < 0x80)
            mrc_tint_palette_entry(pal + i * 4, tb);
        else if (ta != NULL && al < 0xc4)
            mrc_tint_palette_entry(pal + i * 4, ta);
        else if (tt != NULL && al != 0xff)
            mrc_tint_palette_entry(pal + i * 4, tt);
    }
}

/* largest power of two <= size (at most 0x100); `max` if it is smaller than size */
/* 0x4eeba0 */
int mrc_clamp_pow2_size(int size, int max)
{
    if (max < size) return max;
    if (0xff < size) return 0x100;
    if (0x7f < size) return 0x80;
    if (0x3f < size) return 0x40;
    if (0x1f < size) return 0x20;
    if (0xf < size) return 0x10;
    if (7 < size) return 8;
    if (3 < size) return 4;
    if (1 < size) return 2;
    return 1;
}

/* img = {w, h, 1555 pixels...}: square size from mrc_clamp_pow2_size(src_w), then convert */
/* 0x4eec50 */
void mrc_make_1555_image(int *img, unsigned char *src, int src_w, int src_h, int flip_x, int flip_y,
                         int max_size, unsigned char *t0, unsigned char *t1, unsigned char *t2,
                         unsigned char *t3)
{
    int s;

    s = mrc_clamp_pow2_size(src_w, max_size);
    img[1] = s;
    img[0] = img[1];
    mrc_convert_rgba_to_1555((unsigned short *)(img + 2), src, src_w, src_h, img[0], img[1], flip_x, flip_y,
                             t0, t1, t2, t3);
    if (t0 != NULL)             /* not in the original: the texture packs paint their own image (spec A15) */
        sdlv_tex_painted(src, src_w, src_h, flip_x, flip_y, t0, t1, t2, t3, (unsigned short *)(img + 2), s, s);
}

/* runtime poly (part's poly `poly`) from its file face; no callers in the game */
/* 0x4eecd0 */
void mrc_build_part_poly(Mrc *mrc, int part, int poly)
{
    int proj, vbase;
    MrcFace *f;
    MrcRP *p;
    int idx;

    proj = mrc->proj_verts_off;
    vbase = mrc->part_first_vert[part] * 0x20;
    f = (MrcFace *)(MB(mrc, mrc->faces_off) + (mrc->part_first_poly[part] + poly) * 0x38);
    idx = mrc->part_first_poly[part] + poly;
    p = (MrcRP *)MRC_POLYS(mrc) + idx;
    p->v0 = (MrcVertex *)(MB(mrc, proj) + f->vert0 * 0x20 + vbase);
    p->v1 = (MrcVertex *)(MB(mrc, proj) + f->vert1 * 0x20 + vbase);
    p->v2 = (MrcVertex *)(MB(mrc, proj) + f->vert2 * 0x20 + vbase);
    p->uv[0] = f->u0;
    p->uv[1] = f->v0;
    p->uv[2] = f->u1;
    p->uv[3] = f->v1;
    p->uv[4] = f->u2;
    p->uv[5] = f->v2;
    p->tex_index = (unsigned char)f->tex_and_flags;
    p->flags = (unsigned char)(f->tex_and_flags >> 8);
    if ((f->flags & 4) != 0) p->flags |= 1;
    if ((f->flags & 8) != 0) p->flags |= 2;
    if ((f->flags & 1) != 0) p->flags |= 4;
    if ((f->flags & 2) != 0) p->flags |= 8;
}

/* clear the projected vertices' outcodes and fill every runtime poly from the face table */
/* 0x4eee40 */
void mrc_build_polys(Mrc *mrc)
{
    int part, i, proj, vbase;
    MrcFace *f;
    MrcRP *p;

    for (part = 0; part < mrc->num_parts; part++) {
        proj = mrc->proj_verts_off;
        vbase = mrc->part_first_vert[part] * 0x20;
        f = (MrcFace *)(MB(mrc, mrc->faces_off) + mrc->part_first_poly[part] * 0x38);
        p = (MrcRP *)MRC_POLYS(mrc) + mrc->part_first_poly[part];
        for (i = 0; i < mrc->part_vert_count[part]; i++)
            *(unsigned int *)(MB(mrc, proj) + i * 0x20 + vbase + 0x14) = 0;
        for (i = 0; i < mrc->part_poly_count[part]; i++) {
            p->v0 = (MrcVertex *)(MB(mrc, proj) + f->vert0 * 0x20 + vbase);
            p->v1 = (MrcVertex *)(MB(mrc, proj) + f->vert1 * 0x20 + vbase);
            p->v2 = (MrcVertex *)(MB(mrc, proj) + f->vert2 * 0x20 + vbase);
            p->vert_count = 3;
            p->uv[0] = f->u0;
            p->uv[1] = f->v0;
            p->uv[2] = f->u1;
            p->uv[3] = f->v1;
            p->uv[4] = f->u2;
            p->uv[5] = f->v2;
            p->tex_index = (unsigned char)f->tex_and_flags;
            p->flags = (unsigned char)(f->tex_and_flags >> 8);
            if ((f->flags & 4) != 0) p->flags |= 1;
            if ((f->flags & 8) != 0) p->flags |= 2;
            if ((f->flags & 1) != 0) p->flags |= 4;
            if ((f->flags & 2) != 0) p->flags |= 8;
            p++;
            f++;
        }
    }
}

/* template header defaults: dims 2.0 x 1.5 x 5.0, magic 0x101014 */
/* 0x4ef040 */
void mrc_init_header_template(void)
{
    g_mrc_header_template.dims[0] = 2.0f;
    g_mrc_header_template.dims[1] = 1.5f;
    g_mrc_header_template.dims[2] = 5.0f;
    g_mrc_header_template.magic = 0x101014;
}

/* keep an undamaged copy of vertices and normals, clear the damage factors */
/* 0x4ef080 */
void mrc_save_base_geometry(Mrc *mrc)
{
    if (mrc->num_verts != 0) {
        memcpy(MB(mrc, mrc->base_verts_off), MB(mrc, mrc->verts_off), mrc->num_verts * 12);
        memcpy(MB(mrc, mrc->base_normals_off), MB(mrc, mrc->normals_off), mrc->num_verts * 12);
        memclear(MB(mrc, mrc->damage_off), mrc->num_verts << 2);
    }
}

/* undo all damage: copy the base geometry back, clear factors and vertex bit 0, rebuild polys */
/* 0x4ef160 */
void mrc_restore_base_geometry(Mrc *mrc)
{
    int i;
    unsigned char *vf;

    if (mrc->num_verts != 0) {
        memcpy(MB(mrc, mrc->verts_off), MB(mrc, mrc->base_verts_off), mrc->num_verts * 12);
        memcpy(MB(mrc, mrc->normals_off), MB(mrc, mrc->base_normals_off), mrc->num_verts * 12);
        memclear(MB(mrc, mrc->damage_off), mrc->num_verts << 2);
        vf = (unsigned char *)MB(mrc, mrc->vflags_off);
        for (i = 0; i < mrc->num_verts; i++) {
            *vf = *vf & 0xfe;
            vf += 4;
        }
    }
    mrc_build_polys(mrc);
}

/* finish a freshly loaded .fce: install the template header if needed, save the base geometry,
   allocate and build the runtime polys */
/* 0x4ef280 */
Mrc *mrc_init_object(Mrc *mrc)
{
    if (mrc->magic != 0x101014) {
        mrc_init_header_template();
        memcpy(mrc, &g_mrc_header_template, 0x80e * 4);
    }
    mrc_save_base_geometry(mrc);
    MRC_POLYS(mrc) = mem_alloc((&DAT_0059a2ec), mrc->num_polys * MP_SIZE + mrc->num_verts * 4, 0);
    mrc_build_polys(mrc);
    return mrc;
}

/* index of the model color table entry (HSV bytes at +0x824) nearest to hsv in RGB space */
/* 0x4ef310 */
int mrc_find_nearest_color(Mrc *mrc, int *hsv)
{
    CC_F32 float best = 1000.0f;
    int best_i = 0;
    int i;
    int rgb[4], hsv2[4];
    float target[3], cand[3], diff[3];
    CC_F32 float dist;
    unsigned char *col;

    mrc_hsv_to_rgb(hsv, rgb);
    target[0] = (float)rgb[0];
    target[1] = (float)rgb[1];
    target[2] = (float)rgb[2];
    for (i = 0; i < mrc->num_colors; i++) {
        col = (unsigned char *)mrc + 0x824 + i * 4;
        hsv2[0] = col[0];
        hsv2[1] = col[1];
        hsv2[2] = col[2];
        hsv2[3] = col[3];
        mrc_hsv_to_rgb(hsv2, rgb);
        cand[0] = (float)rgb[0];
        cand[1] = (float)rgb[1];
        cand[2] = (float)rgb[2];
        vec3_array_sub(1, target, cand, diff);
        dist = vec3_length(diff);
        if (!(dist >= best)) {
            best_i = i;
            best = dist;
        }
    }
    return best_i;
}

/* halve max_size until the sum of the clamped squares (2 bytes per texel) fits the memory limit */
/* 0x4ef440 */
int mrc_pick_texture_size(int *images, int count, int max_size)
{
    int total = 0;
    int *p = images;
    int i, s;

    for (i = 0; i < count; i++) {
        s = mrc_clamp_pow2_size(*p, max_size);
        total = total + s * s * 2;
        p = p + p[1] * *p + 2;
    }
    while (g_mrc_texture_mem_limit < total) {
        max_size = max_size >> 1;
        total = 0;
        p = images;
        for (i = 0; i < count; i++) {
            s = mrc_clamp_pow2_size(*p, max_size);
            total = total + s * s * 2;
            p = p + p[1] * *p + 2;
        }
    }
    return max_size;
}

/* textures from an .art container (records at art+off, 16-bit w/h at +4/+6, pixels at +0x13);
   the pixel bytes are rotated around the conversion */
/* 0x4ef520 */
void mrc_build_textures_swapped(Mrc *mrc, char *art, int max_size, int *tint)
{
    unsigned char *t0 = NULL, *t1 = NULL, *t2 = NULL, *t3 = NULL;
    int *img;
    unsigned char col[4];
    unsigned int ca, cb, cc;
    int idx, n, i, handle;
    char *cur;
    char *rec;
    unsigned char *pixels;

    img = mem_alloc((&DAT_0059a2ed), max_size * max_size * 2 + 8, 0x10);
    if (tint != NULL) {
        col[0] = ((unsigned char *)tint)[0];
        col[1] = ((unsigned char *)tint)[4];
        col[2] = ((unsigned char *)tint)[8];
        col[3] = ((unsigned char *)tint)[12];
        idx = mrc_find_nearest_color(mrc, tint);
        ca = mrc->tint_table_a[idx];
        cb = mrc->tint_table_b[idx];
        cc = mrc->tint_table_c[idx];
        t0 = col;
        t1 = (unsigned char *)&ca;
        t2 = (unsigned char *)&cb;
        t3 = (unsigned char *)&cc;
    }
    n = mrc->num_textures;
    cur = art + 0x10;
    for (i = 0; i < n; i++) {
        rec = art + *(int *)(cur + 4);
        pixels = (unsigned char *)(rec + 0x13);
        if (*(short *)(rec + 4) == 0 || *(short *)(rec + 6) == 0) {
            mrc->texture_handles[i] = 0;
        } else {
            mrc_rotate_pixel_bytes(pixels, *(short *)(rec + 4) * *(short *)(rec + 6), 1);
            mrc_make_1555_image(img, pixels, *(short *)(rec + 4), *(short *)(rec + 6), 0, 0, max_size,
                                t0, t1, t2, t3);
            mrc_rotate_pixel_bytes(pixels, *(short *)(rec + 4) * *(short *)(rec + 6), 0);
            handle = mrc_alloc_texture(img[0], img[1]);
            mrc->texture_handles[i] = handle;
            mrc_upload_texture(handle, (short *)(img + 2), img[0], img[1]);
        }
        cur += 8;
    }
    if (img != NULL)
        mem_free(img);
}

/* build and upload every texture of the model from consecutive {w, h, RGBA...} images */
/* 0x4ef730 */
void mrc_build_car_textures(Mrc *mrc, int *images, int max_size, unsigned char *color)
{
    unsigned char *t0 = NULL, *t1 = NULL, *t2 = NULL, *t3 = NULL;
    int size, *img, idx, n, i, handle;
    unsigned char col[4];
    unsigned int ca, cb, cc;
    int *p;

    size = mrc_pick_texture_size(images, mrc->num_textures, max_size);
    img = mem_alloc((&DAT_0059a2ee), size * size * 2 + 8, 0x10);
    if (color != NULL) {
        col[0] = color[0];
        col[1] = color[4];
        col[2] = color[8];
        col[3] = color[12];
        idx = mrc_find_nearest_color(mrc, (int *)color);
        ca = mrc->tint_table_a[idx];
        cb = mrc->tint_table_b[idx];
        cc = mrc->tint_table_c[idx];
        t0 = col;
        t1 = (unsigned char *)&ca;
        t2 = (unsigned char *)&cb;
        t3 = (unsigned char *)&cc;
    }
    n = mrc->num_textures;
    if (0 < n) {
        p = images;
        for (i = 0; i < n; i++) {
            if (p[0] == 0 || p[1] == 0) {
                mrc->texture_handles[i] = 0;
            } else {
                mrc_make_1555_image(img, (unsigned char *)(p + 2), p[0], p[1], 0, 0, size, t0, t1, t2, t3);
                handle = mrc_alloc_texture(img[0], img[1]);
                mrc->texture_handles[i] = handle;
                mrc_upload_texture(handle, (short *)(img + 2), img[0], img[1]);
            }
            p = p + p[0] * p[1] + 2;
        }
    }
    if (img != NULL)
        mem_free(img);
}

/* texture of a single-texture model from a TGA image (flip bits from the TGA descriptor byte);
   tex_handle != 0 reuses that texture; the 1555 pixels optionally copied to copy_out.
   Returns 0, or -1 when memory/texture allocation failed (the temp buffer then leaks). */
/* 0x4ef920 */
int mrc_init_object_tga(Mrc *mrc, unsigned char *tga, int size, int tex_handle, unsigned char *color,
                        int upload, void *copy_out)
{
    unsigned char *t0 = NULL, *t1 = NULL, *t2 = NULL, *t3 = NULL;
    int *img;
    unsigned char col[4];
    unsigned int ca, cb, cc;
    int idx, ntex, w, h, flip_x, flip_y;
    unsigned char *pixels;

    img = mem_alloc((&DAT_0059a2ef), size * size * 2 + 8, 0x10);
    if (img == NULL)
        return -1;
    if (color != NULL) {
        col[0] = color[0];
        col[1] = color[4];
        col[2] = color[8];
        col[3] = color[12];
        idx = mrc_find_nearest_color(mrc, (int *)color);
        ca = mrc->tint_table_a[idx];
        cb = mrc->tint_table_b[idx];
        cc = mrc->tint_table_c[idx];
        t0 = col;
        t1 = (unsigned char *)&ca;
        t2 = (unsigned char *)&cb;
        t3 = (unsigned char *)&cc;
    }
    ntex = mrc->num_textures;
    if (ntex == 1) {
        w = tga[0xd] * 0x100 + tga[0xc];
        h = tga[0xf] * 0x100 + tga[0xe];
        flip_y = (tga[0x11] & 0x20) == 0 ? ntex : 0;
        flip_x = (tga[0x11] & 0x10) != 0 ? 1 : 0;
        pixels = tga + 0x12 + tga[0];
        if (w == 0 || h == 0) {
            mrc->texture_handles[0] = 0;
        } else {
            mrc_make_1555_image(img, pixels, w, h, flip_x, flip_y, size, t0, t1, t2, t3);
            if (tex_handle == 0)
                tex_handle = mrc_alloc_texture(img[0], img[1]);
            if (tex_handle == 0)
                return -1;
            mrc->texture_handles[0] = tex_handle;
            if (upload != 0)
                mrc_upload_texture(tex_handle, (short *)(img + 2), img[0], img[1]);
        }
    } else {
        fatal_error(&DAT_0059a2f0, ntex);
    }
    if (copy_out != NULL)
        bcopy(img + 2, copy_out, img[0] * 2 * img[1]);
    if (img != NULL)
        mem_free(img);
    return 0;
}

/* load <name>.fce, then its textures from <name>00.tga (single texture) or <name>.art, tinted
   with color table entry color_index % num_colors; NULL on failure */
/* 0x4efb80 */
Mrc *mrc_load_object_files(char *name, int max_size, int color_index)
{
    char path[0x104];
    Mrc *mrc;
    short *tga;
    int *images;
    int hsv[4];
    unsigned char *col;
    int ntex, r;

    sprintf(path, &DAT_0059a31a, name);        /* "%s.fce" */
    mrc = mrc_init_object((Mrc *)file_load_alloc(path, 0));
    if (mrc == NULL)
        return NULL;
    sprintf(path, &DAT_0059a321, name);        /* "%s00.tga" */
    ntex = mrc->num_textures;
    if (ntex != 1 || file_exists(path) == 0) {
        sprintf(path, &DAT_0059a32a, name);    /* "%s.art" */
        images = (int *)file_load_alloc(path, 0x10);
        if (images == NULL) {
            mrc_free_object(mrc);
            return NULL;
        }
        if (mrc->num_colors > 0) {
            col = (unsigned char *)mrc + 0x824 + (color_index % mrc->num_colors) * 4;
            hsv[0] = col[0];
            hsv[1] = col[1];
            hsv[2] = col[2];
            hsv[3] = col[3];
            mrc_build_car_textures(mrc, images, max_size, (unsigned char *)hsv);
        } else {
            mrc_build_car_textures(mrc, images, max_size, NULL);
        }
        if (images != NULL)
            mem_free(images);
        return mrc;
    }
    tga = file_load_alloc(path, 0x10);
    if (tga == NULL) {
        mrc_free_object(mrc);
        return NULL;
    }
    if (mrc->num_colors > 0) {
        col = (unsigned char *)mrc + 0x824 + (color_index % mrc->num_colors) * 4;
        hsv[0] = col[0];
        hsv[1] = col[1];
        hsv[2] = col[2];
        hsv[3] = col[3];
        r = mrc_init_object_tga(mrc, (unsigned char *)tga, max_size, 0, (unsigned char *)hsv, 1, NULL);
    } else {
        r = mrc_init_object_tga(mrc, (unsigned char *)tga, max_size, 0, NULL, ntex, NULL);
    }
    if (r != 0) {
        mrc_free_object(mrc);
        return NULL;
    }
    if (tga == NULL)
        return mrc;
    mem_free(tga);
    return mrc;
}

/* 0x4efe50 */
void mrc_free_object(Mrc *mrc)
{
    if (mrc != NULL) {
        if (MRC_POLYS(mrc) != NULL)
            mem_free(MRC_POLYS(mrc));
        mem_free(mrc);
    }
}

/* 0x4efe80 */
void mrc_reset_draw_list(void)
{
    MP_TAIL = NULL;
    MP_HEAD = NULL;
}

/* hand the queued list to the sorter or the renderer, then reload *list with the empty list */
/* 0x4efea0 */
void mrc_flush_draw_list(int *view, RList *list, float depth)
{
    if (g_render_mode == 0)
        zsort_merge_list_at_depth(*list, depth);
    else
        render_submit_draw_list(view, *list);
    *list = g_empty_list;
}

/* the queued polys as an RList {head, tail}; the tail is terminated first */
/* 0x4eff00 */
RList mrc_get_draw_list(void)
{
    RList r;

    r.head = (RPoly *)MP_HEAD;
    r.tail = (RPoly *)MP_TAIL;
    if (r.tail != NULL)
        MP_TAIL->next = NULL;
    return r;
}

/* copy the queued polys (and their three vertex records) into the render temp pool; returns the
   copied list. Fatal "out of memory" if the pool is exhausted. */
/* 0x4eff50 */
RList mrc_copy_draw_list_to_temp(void)
{
    RList r;
    MrcRP *head = NULL, *tail = NULL;
    MrcRP *src, *dst;
    char *vcopy;

    if (MP_TAIL != NULL)
        MP_TAIL->next = NULL;
    for (src = MP_HEAD; src != NULL; src = src->next) {
        /* the poly and its three vertices (0x84 + 0x60; x86-64 MP_SIZE + 0x60) */
        dst = (MrcRP *)ARENA_CUR;
        ARENA_CUR = (char *)(((uintptr_t)ARENA_CUR + (0x123 + (MP_SIZE - 0x84))) & ~(uintptr_t)0x1f);
        if (g_node_limit < (int)(ARENA_CUR - ARENA_BASE))
            fatal_error(&DAT_0059a331);
        memcpy(dst, src, MP_SIZE);
        if (head == NULL)
            head = dst;
        else
            tail->next = dst;
        tail = dst;
        vcopy = (char *)dst + MP_SIZE;
        dst->v0 = (MrcVertex *)vcopy;
        dst->v1 = (MrcVertex *)(vcopy + 0x20);
        dst->v2 = (MrcVertex *)(vcopy + 0x40);
        memcpy(vcopy, src->v0, 0x20);
        memcpy(vcopy + 0x20, src->v1, 0x20);
        memcpy(vcopy + 0x40, src->v2, 0x20);
    }
    r.head = (RPoly *)head;
    r.tail = (RPoly *)tail;
    return r;
}

/* default lighting: grey ambient 0x7f, full ranges, light dir (0,-1,0), identity env matrix */
/* 0x4f0080 */
void mrc_init_light_defaults(void)
{
    m_amb_g = 0x7f;
    m_amb_b = 0x7f;
    m_amb_r = 0x7f;
    m_amb_base_r = 0;
    m_amb_base_g = 0;
    m_amb_base_b = 0;
    m_dark_color = 0xff000000;
    m_env_color = 0x7f7f7f7f;
    m_alpha_a = 0xff000000;
    m_alpha_b = 0x3f000000;
    m_amb_max_r = 0xff;
    m_amb_max_g = 0xff;
    m_amb_max_b = 0xff;
    m_amb_rng_r = 0xff;
    m_amb_rng_g = 0xff;
    m_amb_rng_b = 0xff;
    m_env_color_alt = 0xffffffff;
    DAT_005bd01c = 0;
    DAT_005bd020 = 0;
    DAT_005bd024 = 0;
    DAT_005bd02c = 0;
    DAT_005bd030 = 0;
    DAT_005bd034 = 0;
    g_mrc_lighting_mode = 0;
    g_mrc_light_dir = 0;
    DAT_005bcfd0 = 0xbf800000;
    DAT_005bcfd4 = 0;
    m_flat_color = 0xff7f7f7f;
    DAT_005bd014 = 1;
    g_mrc_backface_flip = 0;
    g_mrc_env_matrix = 0x3f800000;
    DAT_005bd028 = 0x3f800000;
    DAT_005bd038 = 0x3f800000;
}

/* 0x4f0190 */
void mrc_set_backface_flip(int v)
{
    g_mrc_backface_flip = v != 0;
}

/* 0x4f01c0 */
void mrc_set_override_texture(int tex)
{
    m_override_tex = tex;
}

/* alpha bytes (<<24) of the two poly alpha masks, merged into the flat/dark colors */
/* 0x4f01e0 */
void mrc_set_poly_alphas(unsigned char a, unsigned char b)
{
    m_alpha_a = (unsigned int)a << 24;
    m_alpha_b = (unsigned int)b << 24;
    m_flat_color = m_alpha_a | (m_flat_color & 0xffffff);
    m_dark_color = m_alpha_a | (m_dark_color & 0xffffff);
}

/* 0x4f0240 */
void mrc_set_lighting_mode(int mode)
{
    g_mrc_lighting_mode = mode;
}

/* 0x4f0260 */
void mrc_set_light_dir(float *v3)
{
    unsigned int *d = (unsigned int *)m_light_dir;
    unsigned int *s = (unsigned int *)v3;

    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

/* 0x4f0280 */
void mrc_set_env_matrix(int *m9)
{
    int i;
    int *d = (int *)m_env_matrix;

    for (i = 0; i < 9; i++)
        d[i] = m9[i];
}

/* env matrix from a direction: yaw about Y then pitch about X (in turns); returns the matrix */
/* 0x4f02b0 */
float *mrc_make_env_matrix_from_angles(float *dir)
{
    CC_F32 float yaw, pitch, hyp;
    float rot_y[9], rot_x[9];

    yaw = math_atan2(dir[0], dir[2]) + DAT_0059a350;
    hyp = math_fpass(dir[2] * dir[2] + dir[0] * dir[0]);
    pitch = math_atan2(hyp, dir[1]) + DAT_0059a354;
    mat3_make_rot_y(rot_y, yaw);
    mat3_make_rot_x(rot_x, pitch);
    mat3_mul(rot_y, rot_x, m_env_matrix);
    return m_env_matrix;
}

/* colors used for polys that get an environment map (normal / alternate) */
/* 0x4f0350 */
void mrc_set_poly_default_colors(unsigned int env, unsigned int env_alt)
{
    m_env_color = env;
    m_env_color_alt = env_alt;
}

/* ambient color 0xRRGGBB: base (r/3, g/3, b/2), max (2*c capped at 255), range, packed colors */
/* 0x4f0370 */
void mrc_set_ambient_color(unsigned int rgb)
{
    unsigned int r, g, b;

    r = (rgb >> 16) & 0xff;
    g = (rgb >> 8) & 0xff;
    b = rgb & 0xff;
    m_amb_base_r = r / 3;
    m_amb_base_g = g / 3;
    m_amb_base_b = b >> 1;
    m_amb_max_r = r * 2;
    if (m_amb_max_r > 0xff) m_amb_max_r = 0xff;
    m_amb_max_g = g * 2;
    if (m_amb_max_g > 0xff) m_amb_max_g = 0xff;
    m_amb_max_b = b * 2;
    if (m_amb_max_b > 0xff) m_amb_max_b = 0xff;
    m_amb_rng_r = m_amb_max_r - m_amb_base_r;
    m_amb_rng_g = m_amb_max_g - m_amb_base_g;
    m_amb_rng_b = m_amb_max_b - m_amb_base_b;
    m_flat_color = (m_flat_color & 0xff000000) | (r << 16) | (g << 8) | b;
    m_dark_color = (m_dark_color & 0xff000000) | (m_amb_base_r << 16) | (m_amb_base_g << 8) | m_amb_base_b;
    m_amb_r = r;
    m_amb_g = g;
    m_amb_b = b;
}

/* row vector times 3x3 matrix; the three products of each output are summed in extended
   precision and stored once */
#define ROTV(d, m) do { \
        float x_ = (d)[0], y_ = (d)[1], z_ = (d)[2]; \
        (d)[0] = x_ * (m)[0] + y_ * (m)[3] + z_ * (m)[6]; \
        (d)[1] = x_ * (m)[1] + y_ * (m)[4] + z_ * (m)[7]; \
        (d)[2] = x_ * (m)[2] + y_ * (m)[5] + z_ * (m)[8]; \
    } while (0)

/* copy n vertices to tmp, rotate those without flag bit 2 (flags byte & 4) by rot, then project
   them through (m, t) into vout */
/* 0x4f04a0 */
void mrc_transform_verts(int n, float *src, MrcVertex *vout, float *rot, float *m, float *t,
                         unsigned char *flags, float *tmp)
{
    float *d = tmp;
    unsigned char *fl = flags;
    float *s = src;
    int cnt = n;

    while (--cnt != -1) {
        d[0] = s[0];
        d[1] = s[1];
        d[2] = s[2];
        if ((*fl & 4) == 0)
            ROTV(d, rot);
        d += 3;
        fl += 4;
        s += 3;
    }
    clip_transform_project_verts(n, tmp, m, t, &vout->sx);
}

/* rotate normals by rot1 (unless flagged) and rot2, then light: per-vertex color from the dot
   with the light direction. Returns the last vertex written (or the dot buffer if n == 0). */
/* 0x4f0580 */
float *mrc_transform_verts_lit(Mrc *mrc, int n, float *src, float *tmp, MrcVertex *vout, float *rot1,
                               float *rot2, unsigned char *flags)
{
    float *dots;
    unsigned char *fl = flags;
    float *d = tmp;
    float *s = src;
    int cnt = n;
    MrcVertex *v;
    float *dp;
    MrcVertex *last;
    int iv;
    unsigned int c0, c1, c2;

    dots = (float *)((char *)MRC_POLYS(mrc) + mrc->num_polys * MP_SIZE);
    while (--cnt != -1) {
        d[0] = s[0];
        d[1] = s[1];
        d[2] = s[2];
        if ((*fl & 4) == 0)
            ROTV(d, rot1);
        ROTV(d, rot2);
        d += 3;
        fl += 4;
        s += 3;
    }
    vec3_array_dot(n, tmp, m_light_dir, dots);
    v = vout;
    dp = dots;
    last = (MrcVertex *)dots;
    cnt = n;
    while (--cnt != -1) {
        last = v;
        if (0.0f >= *dp) {
            v->color = m_dark_color;
        } else {
            iv = cc_fistp((double)*dp * (double)DAT_0059a35c);
            c0 = m_amb_base_r + ((m_amb_rng_r * iv) >> 16);
            if (c0 > m_amb_max_r) c0 = m_amb_max_r;
            c1 = m_amb_base_g + ((m_amb_rng_g * iv) >> 16);
            if (c1 > m_amb_max_g) c1 = m_amb_max_g;
            c2 = m_amb_base_b + ((m_amb_rng_b * iv) >> 16);
            if (c2 > m_amb_max_b) c2 = m_amb_max_b;
            v->color = c2 | (c0 << 16) | m_alpha_a | (c1 << 8);
        }
        dp++;
        v++;
    }
    return (float *)last;
}

/* smallest depth (+8) over n vertex records, starting from 65535.0 */
/* 0x4f07e0 */
double mrc_min_vertex_depth(int n, MrcVertex *verts)
{
    CC_F32 float m = 65535.0f;

    do {
        if (!(verts->depth > m))
            m = verts->depth;
        verts++;
        n--;
    } while (n != 0);
    return m;
}

/* write `color` to n vertex records; returns the last record */
/* 0x4f0830 */
MrcVertex *mrc_set_vertex_colors(int n, MrcVertex *verts, int color)
{
    MrcVertex *last;

    do {
        verts->color = color;
        last = verts;
        verts++;
        n--;
    } while (n != 0);
    return last;
}

/* rotate normals by mtx, light them (dot with light dir) into vout->color. Returns the last
   vertex written (or the dot buffer if n == 0). */
/* 0x4f0860 */
float *mrc_light_vertices(Mrc *mrc, int n, float *normals, float *tmp, MrcVertex *vout, float *mtx)
{
    float *dots;
    MrcVertex *v;
    float *dp;
    MrcVertex *last;
    int iv;
    unsigned int c0, c1, c2;

    dots = (float *)((char *)MRC_POLYS(mrc) + mrc->num_polys * MP_SIZE);
    mat3_xform_vec3_array(n, normals, mtx, tmp);
    vec3_array_dot(n, tmp, m_light_dir, dots);
    v = vout;
    dp = dots;
    last = (MrcVertex *)dots;
    while (--n != -1) {
        last = v;
        if (0.0f >= *dp) {
            v->color = m_dark_color;
        } else {
            iv = cc_fistp((double)*dp * (double)DAT_0059a360);
            c0 = m_amb_base_r + ((m_amb_rng_r * iv) >> 16);
            if (c0 > m_amb_max_r) c0 = m_amb_max_r;
            c1 = m_amb_base_g + ((m_amb_rng_g * iv) >> 16);
            if (c1 > m_amb_max_g) c1 = m_amb_max_g;
            c2 = m_amb_base_b + ((m_amb_rng_b * iv) >> 16);
            if (c2 > m_amb_max_b) c2 = m_amb_max_b;
            v->color = c2 | (c1 << 8) | (c0 << 16) | m_alpha_a;
        }
        dp++;
        v++;
    }
    return (float *)last;
}

/* sphere-map uv of each rotated normal: uv = n.xy / cc_sqrt((|z|+1)*2) * 0.7071 + 0.5. Returns the
   last rotated normal (or tmp if n == 0). */
/* 0x4f09d0 */
float *mrc_compute_env_uv(int n, float *normals, float *tmp, MrcVertex *vout, float *mtx)
{
    CC_F32 float k;
    MrcVertex *v;
    float *t;
    float *last;

    mat3_xform_vec3_array(n, normals, mtx, tmp);
    v = vout;
    t = tmp;
    last = tmp;
    while (--n != -1) {
        k = (1.0 / cc_sqrt((fabs(t[2]) + 1.0) * DAT_0059a364)) * DAT_0059a36c;
        v->env_u = t[0] * k + DAT_0059a374;
        v->env_v = t[1] * k + DAT_0059a374;
        last = t;
        v++;
        t += 3;
    }
    return last;
}

/* back-face / clip test of one runtime poly: 1 = cull (not visible) */
#define POLY_CULL(p, out) do { \
        if (((p)->flags & 1) == 0) { \
            MrcVertex *a_ = (p)->v0, *b_ = (p)->v1, *c_ = (p)->v2; \
            if ((((unsigned char)a_->clip_flags | (unsigned char)b_->clip_flags | (unsigned char)c_->clip_flags) & 0x10) == 0 \
                && ((a_->sx - b_->sx) * (c_->sy - b_->sy) < (c_->sx - b_->sx) * (a_->sy - b_->sy)) != g_mrc_backface_flip) \
                (out) = 1; \
            else \
                (out) = 0; \
        } else { \
            (out) = 0; \
        } \
    } while (0)

/* append the visible polys of a part to the draw list (head/tail), fill texture, colors and env uv.
   The cull flag of the next poly is computed one step ahead, as in the original. */
/* 0x4f0a70 */
void mrc_queue_visible_polys(Mrc *mrc, int part, int env_tex)
{
    int count, i;
    MrcRP *cur, *next, *p;
    int cull_cur, cull_next = 0;
    unsigned int ec;

    count = mrc->part_poly_count[part];
    if (count != 0) {
        cur = (MrcRP *)MRC_POLYS(mrc) + mrc->part_first_poly[part];
        next = cur;
        POLY_CULL(cur, cull_cur);
        for (i = 0; i < count; i++) {
            p = cur;
            if (i < count - 1) {
                next = next + 1;
                POLY_CULL(next, cull_next);
            }
            if (cull_cur == 0
                && ((p->flags & 0x20) == 0 || m_show_flagged == 1)
                && (((unsigned char)p->v0->clip_flags & (unsigned char)p->v1->clip_flags
                     & (unsigned char)p->v2->clip_flags) == 0)) {
                if (MP_HEAD == NULL)
                    MP_HEAD = p;
                else
                    MP_TAIL->next = p;
                MP_TAIL = p;
                p->flags |= 0x80;
                p->texture = mrc->texture_handles[p->tex_index & 0x3f];
                if ((p->flags & 0x10) != 0)
                    p->texture = m_override_tex;
                if ((p->flags & 2) == 0) {
                    p->colors[0] = p->v0->color;
                    p->colors[1] = p->v1->color;
                    p->colors[2] = p->v2->color;
                } else {
                    p->colors[0] = m_alpha_b | (p->v0->color & 0xffffff);
                    p->colors[1] = m_alpha_b | (p->v1->color & 0xffffff);
                    p->colors[2] = m_alpha_b | (p->v2->color & 0xffffff);
                }
                if (env_tex == 0) {
                    p->flags &= 0xbf;
                } else if ((p->flags & 4) == 0) {
                    p->flags |= 0x40;
                    p->env_uv[0] = p->v0->env_u;
                    p->env_uv[1] = p->v0->env_v;
                    p->env_uv[2] = p->v1->env_u;
                    p->env_uv[3] = p->v1->env_v;
                    p->env_uv[4] = p->v2->env_u;
                    p->env_uv[5] = p->v2->env_v;
                    p->env_texture = env_tex;
                    ec = (p->flags & 8) != 0 ? m_env_color_alt : m_env_color;
                    p->env_colors[0] = ec;
                    p->env_colors[1] = ec;
                    p->env_colors[2] = ec;
                }
            }
            cur = next;
            cull_cur = cull_next;
        }
    }
}

/* out = p x m + t (row vector times 3x3, then translation), stored as floats */
static void xform_pt(float *out, float *p, float *m, float *t)
{
    CC_F32 float x = p[0], y = p[1], z = p[2];

    out[0] = x * m[0] + y * m[3] + z * m[6] + t[0];
    out[1] = x * m[1] + y * m[4] + z * m[7] + t[1];
    out[2] = x * m[2] + y * m[5] + z * m[8] + t[2];
}

/* transform, project, light and queue one part: frames (rot0, pos0), (m1, t1), (m2, t2) are
   chained (NULL = identity / zero); returns the smallest vertex depth (0 if nothing to do) */
/* 0x4f0e00 */
double mrc_transform_part(Mrc *mrc, int part, void *rot0, float *pos0, float *m1, float *t1, float *m2,
                          float *t2, int env_tex)
{
    int count, first;
    float *verts, *normals, *tmp;
    MrcVertex *pv;
    float p1[3], p2[3];
    float mat_a[9], mat_b[9], mat_env[9];
    CC_F32 float depth;

    if (mrc == NULL) {
        depth = 0.0f;
    } else {
        if (mrc->num_parts <= part || part < 0)
            return 0.0f;
        count = mrc->part_vert_count[part];
        if (count == 0)
            return 0.0f;
        if (rot0 == NULL) rot0 = (&g_identity3);
        if (m1 == NULL) m1 = (&g_identity3);
        if (m2 == NULL) m2 = (&g_identity3);
        if (pos0 == NULL) pos0 = (&g_zero_vec);
        if (t1 == NULL) t1 = (&g_zero_vec);
        if (t2 == NULL) t2 = (&g_zero_vec);
        first = mrc->part_first_vert[part];
        verts = (float *)(MB(mrc, mrc->verts_off) + first * 12);
        normals = (float *)(MB(mrc, mrc->normals_off) + first * 12);
        pv = (MrcVertex *)(MB(mrc, mrc->proj_verts_off) + first * 0x20);
        tmp = (float *)(MB(mrc, mrc->scratch_b_off) + first * 12);
        xform_pt(p1, pos0, m1, t1);
        xform_pt(p2, p1, m2, t2);
        mat3_mul((float *)rot0, m1, mat_a);
        mat3_mul(mat_a, m2, mat_b);
        clip_transform_project_verts(count, verts, mat_b, p2, &pv->sx);
        if (g_mrc_lighting_mode == 1)
            mrc_light_vertices(mrc, count, normals, tmp, pv, mat_a);
        else
            mrc_set_vertex_colors(count, pv, m_flat_color);
        if (env_tex != 0) {
            mat3_mul(mat_a, m_env_matrix, mat_env);
            mrc_compute_env_uv(count, normals, tmp, pv, mat_env);
        }
        mrc_queue_visible_polys(mrc, part, env_tex);
        depth = mrc_min_vertex_depth(count, pv);
    }
    return depth;
}

/* like mrc_transform_part but rotates per vertex flags (mrc_transform_verts[_lit]); no result */
/* 0x4f1120 */
void mrc_transform_part_flagged(Mrc *mrc, int part, float *r0, float *p0, float *m1, float *t1, float *m2,
                                float *t2, int env_tex)
{
    int n, first;
    MrcVertex *pv;
    unsigned char *flags;
    float p1[3], p2[3];
    float mat_c[9];

    if (mrc != NULL && part < mrc->num_parts && -1 < part) {
        n = mrc->part_vert_count[part];
        if (n != 0) {
            first = mrc->part_first_vert[part];
            pv = (MrcVertex *)(MB(mrc, mrc->proj_verts_off) + first * 0x20);
            flags = (unsigned char *)(MB(mrc, mrc->vflags_off) + first * 4);
            if (r0 == NULL) r0 = (&g_identity3);
            if (m1 == NULL) m1 = (&g_identity3);
            if (m2 == NULL) m2 = (&g_identity3);
            if (p0 == NULL) p0 = (&g_zero_vec);
            if (t1 == NULL) t1 = (&g_zero_vec);
            if (t2 == NULL) t2 = (&g_zero_vec);
            xform_pt(p1, p0, m1, t1);
            xform_pt(p2, p1, m2, t2);
            mat3_mul(m1, m2, mat_c);
            mrc_transform_verts(n, (float *)(MB(mrc, mrc->verts_off) + first * 12), pv, r0, mat_c, p2,
                                flags, (float *)(MB(mrc, mrc->scratch_a_off) + first * 12));
            if (g_mrc_lighting_mode == 1)
                mrc_transform_verts_lit(mrc, n, (float *)(MB(mrc, mrc->normals_off) + first * 12),
                                        (float *)(MB(mrc, mrc->scratch_b_off) + first * 12), pv, r0, m1,
                                        flags);
            else
                mrc_set_vertex_colors(n, pv, m_flat_color);
            mrc_queue_visible_polys(mrc, part, env_tex);
        }
    }
}

/* transform every part (origin from the part table); returns the smallest depth, from 65535.0 */
/* 0x4f13e0 */
double mrc_transform_all_parts(Mrc *mrc, float *m1, float *t1, float *m2, float *t2, int env_tex)
{
    CC_F32 float best = 65535.0f;
    CC_F32 float d;
    int i;

    for (i = 0; i < mrc->num_parts; i++) {
        d = mrc_transform_part(mrc, i, NULL, (float *)((char *)mrc + 0x120 + i * 12), m1, t1, m2, t2, env_tex);
        if (!(d >= best))
            best = d;
    }
    return best;
}

/* rotate the pixel bytes of every image of an .art container (count at +8, records at +0x14) */
/* 0x4f1480 */
void mrc_swap_all_image_bytes(char *art, int dir)
{
    char *cur, *rec;
    int i;

    cur = art + 0x10;
    for (i = 0; i < *(int *)(art + 8); i++) {
        rec = art + *(int *)(cur + 4);
        mrc_rotate_pixel_bytes((unsigned char *)(rec + 0x13), *(short *)(rec + 6) * *(short *)(rec + 4), dir);
        cur += 8;
    }
}

/* rotate the 4 bytes of each of count pixels: left by one (dir != 0) or right by one (dir == 0) */
/* 0x4f1500 */
void mrc_rotate_pixel_bytes(unsigned char *p, int count, int dir)
{
    unsigned char t;
    int i;

    for (i = 0; i < count; i++) {
        if (dir == 0) {
            t = p[0];
            p[0] = p[3];
            p[3] = p[2];
            p[2] = p[1];
            p[1] = t;
        } else {
            t = p[0];
            p[0] = p[1];
            p[1] = p[2];
            p[2] = p[3];
            p[3] = t;
        }
        p += 4;
    }
}
