/* seg320: THRASH font textures (thfont_*, thrash_*): texture format picking, 4bpp font image
   conversion, texture create/update/bind. The THRASH entry points are function pointers (stdcall). */
#include "nfs4.h"
#include <stdlib.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);


typedef void *(__stdcall *thrash_about_fn)(void);
typedef void *(__stdcall *thrash_talloc_fn)(int, int, int, int, int);
typedef void (__stdcall *thrash_tupdate_fn)(void *, void *, void *);
typedef void (__stdcall *thrash_settexture_fn)(void *);
typedef void (__stdcall *thrash_drawquadmesh_fn)(int, void *, int *);

#define THRASH_ABOUT()           ((thrash_about_fn)p_THRASH_about)()
#define THRASH_TALLOC            ((thrash_talloc_fn)p_THRASH_talloc)
#define THRASH_TUPDATE           ((thrash_tupdate_fn)p_THRASH_tupdate)
#define THRASH_SETTEXTURE        ((thrash_settexture_fn)p_THRASH_settexture)
#define THRASH_DRAWQUADMESH      ((thrash_drawquadmesh_fn)p_THRASH_drawquadmesh)

/* pointer slots (R09a): THRASH_about's caps block (ThAbout, spec R09b D35: the int fields at their i686 offsets on
   both targets), +0x30/+0x38 format tables, by PSLOT; texture record (ThFontTex) [4] THRASH handle, by PSLOT */
#define CAPS_TAB(c, off)  (*(unsigned int **)PSLOT(ThAbout, c, off))
#define TEX_HANDLE(t)     (*(void **)PSLOT(ThFontTex, t, 0x10))

/* power of two >= max(w, h), at least 32 and at most 256 */
/* 0x55b130 */
int thfont_pick_tex_size(int w, int h)
{
    int m = w > h ? w : h;
    int s, size;

    if (m >= 256)
        return 256;
    for (s = 5;; s++) {
        size = 1 << s;
        if (size >= m)
            return size;
    }
}

/* bit 2 of the caps entry */
/* 0x55b170 */
unsigned int thrash_caps_flag4(unsigned int caps)
{
    return caps & 4;
}

/* first candidate texture format that the driver supports without caps flag 4; 0 if none */
/* 0x55b180 */
int thrash_pick_texture_format(void)
{
    int *caps = (int *)THRASH_ABOUT();
    int i;

    for (i = 0; i < 1; i++) {
        int fmt = (&g_th_textab)[i];
        if (fmt <= caps[0x34 / 4]) {
            unsigned int entry = CAPS_TAB(caps, 0x38)[fmt];
            if (entry != 0 && thrash_caps_flag4(entry) == 0)
                return (&g_th_textab)[i];
        }
    }
    return 0;
}

/* first VRAM font format of the table that the driver supports; the VRAMFONTTYPE environment
   variable (a number) overrides it */
/* 0x55b1e0 */
int thrash_pick_vram_font_format(void)
{
    int *caps = (int *)THRASH_ABOUT();
    int result = 0;
    int i;
    char *env;

    for (i = 0; i < 5; i++) {
        int fmt = (&g_th_vramtab)[i * 2];
        if (fmt <= caps[0x2c / 4]) {
            unsigned int entry = CAPS_TAB(caps, 0x30)[fmt];
            if (entry != 0 && thrash_caps_flag4(entry) == 0 &&
                ((&g_th_vramtab)[i * 2 + 1] == 0 || thrash_pick_texture_format() != 0)) {
                result = (&g_th_vramtab)[i * 2];
                break;
            }
        }
    }
    env = getenv(&DAT_005aa79c);
    if (env == NULL)
        return result;
    return atoi(env);
}

/* n 4-bit pixels (low nibble first) -> bytes: alpha nibble in the high half, green nibble in the low half */
/* 0x55b270 */
void thfont_expand_4bpp_to_8bit(unsigned char *src, unsigned char *dst, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        unsigned int nib = (i & 1) ? (src[i >> 1] >> 4) & 0xf : src[i >> 1] & 0xf;
        unsigned char *p = (unsigned char *)&(&g_palette)[nib];
        dst[i] = (unsigned char)((((p[3] >> 4) << 4) & 0xf0) | ((p[1] >> 4) & 0xf));
    }
}

/* n 4-bit pixels -> ARGB4444 words through the palette */
/* 0x55b300 */
void thfont_expand_4bpp_to_4444(unsigned char *src, unsigned short *dst, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        unsigned int nib = (i & 1) ? (src[i >> 1] >> 4) & 0xf : src[i >> 1] & 0xf;
        unsigned char *p = (unsigned char *)&(&g_palette)[nib];
        dst[i] = (unsigned short)(((p[3] >> 4) << 12) | ((p[2] >> 4) << 8) | ((p[1] >> 4) << 4) | (p[0] >> 4));
    }
}

/* converts a 4bpp image (shape header: w at +4, h at +6) into a THRASH font image of format 7
   (4444) or 8 (8 bit) with a CSHP trailer; returns the new buffer, 0 for other formats.
   The header bits at +0xc/+0xe that are not copied keep whatever the allocation held (the
   original ORs/ANDs in place). */
/* 0x55b3a0 */
unsigned char *thfont_convert_image(unsigned char *img, int fmt)
{
    void (*expand)(unsigned char *, unsigned char *, int);
    int w, h, srcrow, rowbytes, i;
    unsigned char *buf, *src, *dst;

    if (fmt == 8)
        expand = (void (*)(unsigned char *, unsigned char *, int))thfont_expand_4bpp_to_8bit;
    else if (fmt == 7)
        expand = (void (*)(unsigned char *, unsigned char *, int))thfont_expand_4bpp_to_4444;
    else
        return 0;
    w = *(short *)(img + 4);
    h = *(short *)(img + 6);
    srcrow = w / 2;
    rowbytes = ((&g_th_fmtbits)[fmt] * w) / 8;
    buf = (unsigned char *)thrash_font_alloc(h * rowbytes + 0x14);
    *(unsigned int *)(buf + h * rowbytes + 0x10) = 0x50485343;   /* "CSHP" */
    *(unsigned int *)buf = 0xff;
    *(short *)(buf + 4) = (short)w;
    *(short *)(buf + 6) = (short)h;
    *(short *)(buf + 8) = *(short *)(img + 8);
    *(short *)(buf + 0xa) = *(short *)(img + 0xa);
    *(unsigned short *)(buf + 0xc) = *(unsigned short *)(buf + 0xc) & 0xf000;
    *(unsigned int *)(buf + 0xc) |= *(unsigned int *)(img + 0xc) & 0xfff;
    *(unsigned short *)(buf + 0xe) = *(unsigned short *)(buf + 0xe) & 0xf000;
    *(unsigned int *)(buf + 0xc) = *(unsigned int *)(buf + 0xc) | (*(unsigned int *)(img + 0xc) & 0x0fff0000);
    src = img + 0x10;
    dst = buf + 0x10;
    for (i = 0; i < h; i++) {
        expand(src, dst, w);
        dst += rowbytes;
        src += srcrow;
    }
    return buf;
}

/* uploads a 4bpp font bitmap (nibbles swapped) with its 16 colour palette into the THRASH
   texture of tex; frees the temporary images; returns 1 */
/* 0x55b4f0 */
int thfont_update_texture(int *tex, unsigned char *pixels, void *palette)
{
    int bpp = (&g_th_fmtbits)[tex[2]];
    unsigned char *img, *conv, *buf2, *src;
    int w, h, n, i, size2, code, dim;

    img = (unsigned char *)shape_alloc(tex[0], tex[1], 4, g_heap_default_flags);
    w = *(short *)(img + 4);
    h = *(short *)(img + 6);
    n = (h * w) / 2;
    for (i = 0; i < n; i++) {
        unsigned char b = pixels[i];
        img[0x10 + i] = (unsigned char)(((b & 0xf) << 4) | ((b >> 4) & 0xf));
    }
    bcopy(palette, (&g_palette), 0x40);
    code = (&g_th_fmtcode)[tex[2]];
    if (code != -1)
        conv = (unsigned char *)img_convert_format((unsigned int *)img, (unsigned int)code, 0, 1);
    else
        conv = thfont_convert_image(img, tex[2]);
    dim = tex[3];
    size2 = (dim * dim * bpp) / 8;
    buf2 = (unsigned char *)thrash_font_alloc(size2);
    memclear(buf2, (unsigned int)((tex[3] * tex[3] * bpp) / 8));
    src = conv + 0x10;
    for (i = 0;; i++) {
        int ch = *(short *)(conv + 6);
        int wv, copy;

        if (ch >= tex[3])
            ch = tex[3];
        if (i >= ch)
            break;
        wv = *(short *)(conv + 4);
        if (wv >= tex[3])
            wv = tex[3];
        copy = (bpp * wv) / 8;
        bcopy(src, buf2 + (tex[3] * i * bpp) / 8, (unsigned int)copy);
        src += (*(short *)(conv + 4) * bpp) / 8;
    }
    if (tex[2] == 1 || tex[2] == 2)
        THRASH_TUPDATE(TEX_HANDLE(tex), buf2, (&g_palette));
    else
        THRASH_TUPDATE(TEX_HANDLE(tex), buf2, 0);
    mem_free(img);
    mem_free(conv);
    mem_free(buf2);
    return 1;
}

/* allocates the 0x14 byte texture record {w, h, vram font format, size, THRASH handle} */
/* 0x55b700 */
int *thfont_create_texture(int w, int h)
{
    int *rec = (int *)thrash_font_alloc(PSIZE(ThFontTex));

    rec[0] = w;
    rec[1] = h;
    rec[3] = thfont_pick_tex_size(w, h);
    rec[2] = thrash_pick_vram_font_format();
    TEX_HANDLE(rec) = THRASH_TALLOC(rec[3], rec[3], rec[2], thrash_pick_texture_format(), 0);
    return rec;
}

/* makes tex the current texture and selects its THRASH handle */
/* 0x55b760 */
void thrash_bind_texture(void *tex)
{
    g_th_curtex = (int *)tex;
    THRASH_SETTEXTURE(TEX_HANDLE(tex));
}

/* scales the u/v floats (+0x18,+0x1c of each 0x20 byte vertex) of nquads*4 vertices by 1 / texture
   size, in place, then draws the quad mesh */
/* 0x55b780 */
int thrash_draw_quadmesh_scaled(int nquads, void *verts, int *a3)
{
    float inv = 1.0f / (float)g_th_curtex[3];
    float *v = (float *)verts;
    int i;

    for (i = 0; i < nquads * 4; i += 4) {
        v[0x18 / 4] = v[0x18 / 4] * inv;
        v[0x1c / 4] = v[0x1c / 4] * inv;
        v[0x38 / 4] = v[0x38 / 4] * inv;
        v[0x3c / 4] = v[0x3c / 4] * inv;
        v[0x58 / 4] = v[0x58 / 4] * inv;
        v[0x5c / 4] = v[0x5c / 4] * inv;
        v[0x78 / 4] = v[0x78 / 4] * inv;
        v[0x7c / 4] = v[0x7c / 4] * inv;
        v += 0x80 / 4;
    }
    THRASH_DRAWQUADMESH(nquads, verts, a3);
    return 1;
}

/* heap allocation tagged "THRASHFONT" */
/* 0x55b820 */
void *thrash_font_alloc(int size)
{
    return mem_alloc(&DAT_005aa7ac, size, g_heap_default_flags);
}

/* spec R06 T05: was assembly (jmp mem_free), in a table of the driver */
/* 0x55b750 */
int thfont_mem_free(void *p)
{
    return mem_free(p);
}
