/* seg059: render layer on top of THRASH: render state cache (render_setstate), texture reset,
   16bpp shade tables, quad subdivision and the draw-list command handlers (quads, triangles,
   lines, setstate), pixel sampling, frame present helpers. */
#include "nfs4.h"

/* ---- globals ---------------------------------------------------------------------------- */


/* ---- THRASH entry points (stdcall through function pointers) ------------------------------ */
typedef int  (__stdcall *t_setstate_fn)(int, intptr_t);   /* the value is pointer-sized (THRASH_setstate) */
typedef void (__stdcall *t_drawtri_fn)(void *, void *, void *);
typedef void (__stdcall *t_drawquad_fn)(void *, void *, void *, void *);
typedef int  (__stdcall *t_readrect_fn)(int, int, int, int, void *);
typedef int  (__stdcall *t_void_fn)(void);
typedef void (__stdcall *t_int_fn)(int);

#define T_SETSTATE(a, b)  (((t_setstate_fn)p_THRASH_setstate)((a), (b)))
#define T_DRAWTRI(a, b, c)     (((t_drawtri_fn)p_THRASH_drawtri)((a), (b), (c)))
#define T_DRAWQUAD(a, b, c, d) (((t_drawquad_fn)p_THRASH_drawquad)((a), (b), (c), (d)))

/* render vertex (0x20 bytes): screen x/y, depth, 1/w, color, outcode flags, texture u/v */
typedef struct RVert {
    float x, y, z, w;
    unsigned int color;
    unsigned char flags;
    float u, v;
} RVert;

/* min float value used when w is (+-)0 */
#define W_EPS 1.5259022e-05f

/* clip outcode of a vertex against the clip rect (bits: 1 left, 2 right, 8 top, 4 bottom,
   0x10 behind/far); the original compares float bit patterns as signed ints */
static unsigned char vtx_outcode(const RVert *s)
{
    unsigned int xb = *(const unsigned int *)&s->x;
    unsigned int yb = *(const unsigned int *)&s->y;
    unsigned int wb = *(const unsigned int *)&s->w;
    unsigned char f;

    if ((wb & 0x80000000) == 0 && (int)wb < g_clip_zmax) {
        f = 0;
        if ((yb & 0x80000000) == 0 && (int)yb >= g_oc_ymin) {
            if ((int)yb > g_oc_ymax)
                f = 4;
        } else {
            f = 8;
        }
        if ((xb & 0x80000000) == 0 && (int)xb >= g_oc_xmin) {
            if ((int)xb > g_oc_xmax)
                f |= 2;
        } else {
            f |= 1;
        }
    } else {
        f = 0x10;
    }
    return f;
}

/* cached state setters: call THRASH only when the cached value differs */
static void cache_68(int v)
{
    if (g_render_cache_state_68 != v) {
        g_render_cache_state_68 = v;
        T_SETSTATE(0x68, v);
    }
}
static void cache_tex(int v)
{
    if (g_render_cache_texture != v) {
        g_render_cache_texture = v;
        T_SETSTATE(1, v);
    }
}
static void cache_0d(int v)
{
    if (g_render_cache_state_0d != v) {
        g_render_cache_state_0d = v;
        T_SETSTATE(0xd, v);
    }
}

/* ---- functions ---------------------------------------------------------------------------- */

/* thin __stdcall wrapper: forwards its 5 stack args to THRASH talloc (texture allocate) and returns the result */
/* 0x4690d0 */
int __stdcall render_talloc(int a, int b, int c, int d, int e)
{
    int r = (*(int (__stdcall *)(int, int, int, int, int))p_THRASH_talloc)(a, b, c, d, e);
    return r;
}

/* resets the THRASH texture heap: retries treset up to 9 times until it returns nonzero */
/* 0x469100 */
int render_reset_textures(void)
{
    int i = 0;
    int r;

    for (;;) {
        r = ((t_void_fn)p_THRASH_treset)();
        if (r != 0)
            break;
        if (i++ >= 8)
            break;
    }
    return r;
}

/* marks every cached render state as unknown (-1) */
/* 0x469130 */
void render_invalidate_state_cache(void)
{
    g_render_cache_state_68 = -1;
    g_render_cache_state_15 = -1;
    g_render_cache_state_0d = -1;
    g_render_cache_state_04 = -1;
    g_cache_0e = -1;
    g_cache_0f = -1;
    g_cache_6a = -1;
    g_render_cache_texture = -1;
}


/* sets a THRASH render state through the cache; returns the THRASH result (1 when cached) */
/* 0x469170 */
int render_setstate(unsigned int state, int value)
{
    int result = 1;

    switch (state) {
    case 1:
        if (value == g_render_cache_texture && value != 0)
            break;
        g_render_cache_texture = value;
        result = T_SETSTATE(1, value);
        break;
    case 4:
        if (value == g_render_cache_state_04)
            break;
        g_render_cache_state_04 = value;
        result = T_SETSTATE(4, value);
        break;
    case 0xd:
        if (g_render_cache_state_0d == value)
            break;
        g_render_cache_state_0d = value;
        result = T_SETSTATE(0xd, value);
        break;
    case 0xe:
        if (value == g_cache_0e)
            break;
        g_cache_0e = value;
        result = T_SETSTATE(0xe, value);
        break;
    case 0xf:
        if (value == g_cache_0f)
            break;
        g_cache_0f = value;
        result = T_SETSTATE(0xf, value);
        break;
    case 0x15:
        if (g_render_cache_state_15 == value)
            break;
        g_render_cache_state_15 = value;
        result = T_SETSTATE(0x15, value);
        break;
    case 0x68:
        if (g_render_cache_state_68 == value)
            break;
        g_render_cache_state_68 = value;
        result = T_SETSTATE(0x68, value);
        break;
    case 0x6a:
        if (value == g_cache_6a)
            break;
        if (g_render_cache_state_04 <= 0)        /* only forwarded while state 4 is on */
            break;
        g_cache_6a = value;
        result = T_SETSTATE(0x6a, value);
        break;
    default:
        result = T_SETSTATE(state, value);
        break;
    }
    return result;
}

/* invalidate the cache, then clear states 0xd, 0x15, 0x68, 2, 4 */
/* 0x469390 */
void render_set_states_default_a(void)
{
    render_invalidate_state_cache();
    render_setstate(0xd, 0);
    render_setstate(0x15, 0);
    render_setstate(0x68, 0);
    render_setstate(2, 0);
    render_setstate(4, 0);
}

/* same as default_a, different order */
/* 0x4693e0 */
void render_set_states_default_b(void)
{
    render_invalidate_state_cache();
    render_setstate(4, 0);
    render_setstate(0xd, 0);
    render_setstate(0x15, 0);
    render_setstate(0x68, 0);
    render_setstate(2, 0);
}

/* derives the two-pass / state-0x15 config and sets the initial render states */
/* 0x469430 */
void render_init_states(void)
{
    if (g_cfg_7c3d48 != 0)
        g_render_mode = g_gfx_zbuf;
    else
        g_render_mode = g_cfg_7c3d48;
    (*(unsigned char *)&g_render_ready) = (carsel_get_player_slot() != 0);
    zsort_init_depth_params();
    render_invalidate_state_cache();
    render_setstate(4, g_render_mode);
    render_setstate(0x6a, 1);
    render_setstate(0x15, (*(unsigned int *)&g_render_ready));
    render_setstate(0x68, 0);
    render_setstate(2, 0);
    render_setstate(0xd, 0);
}

/* default_a plus state 0x2c2 = 1 */
/* 0x4694d0 */
void render_set_states_default_c(void)
{
    render_invalidate_state_cache();
    render_setstate(0xd, 0);
    render_setstate(0x15, 0);
    render_setstate(0x68, 0);
    render_setstate(2, 0);
    render_setstate(4, 0);
    render_setstate(0x2c2, 1);
}

/* returns its argument */
/* 0x469530 */
unsigned int render_identity_a(unsigned int v)
{
    return v;
}

/* returns its argument (twin of render_identity_a) */
/* 0x469550 */
unsigned int render_identity_b(unsigned int v)
{
    return v;
}

/* fills the shade tables (i*j+0x1e)/0x1f clamped to 0x1f (32x32) and 0x3f (32x64) and sets the
   pixel format masks: 555 when the pixel format global is 0xf, else 565 */
/* 0x469570 */
void render_init_shade_tables(void)
{
    int i, j, k, val;

    k = 0;
    for (i = 0; i < 0x20; i++) {
        for (j = 0; j < 0x20; j++) {
            val = (i * j + 0x1e) / 0x1f;
            if (val > 0x1f)
                val = 0x1f;
            (&g_shade_tab_a)[k] = (short)val;
            k++;
        }
    }
    k = 0;
    for (i = 0; i < 0x20; i++) {
        for (j = 0; j < 0x40; j++) {
            val = (i * j + 0x1e) / 0x1f;
            if (val > 0x3f)
                val = 0x3f;
            (&g_shade_tab_b)[k] = (short)val;
            k++;
        }
    }
    if (g_default_bpp == 0xf) {
        g_mask_g = 0x3e0;
        g_mask_r = 0x7c00;
        g_shift_g = 5;
        DAT_005b2bc4 = 10;
    } else {
        g_mask_g = 0x7e0;
        g_mask_r = 0xf800;
        g_shift_g = 5;
        DAT_005b2bc4 = 0xb;
    }
    g_shade_dummy = 0;
    g_mask_b = 0x1f;
}

/* pointer words of the THRASH span (R09a): [0] texel table, [3]/[4] dst cur/last */
#define SPAN_P(s, i)  (((char **)(s))[i])

/* THRASH span callback: adds the modulate tables to each 16bpp pixel of span[3]..span[4].
   span: [0]=texel table, [2]=mask, [3]=dst cur, [4]=dst last, [5]/[6]=u/v, [7]/[8]=du/dv */
/* 0x4696d0 */
void render_shade_span_16bpp(int *span)
{
    unsigned int mb = g_mask_b;
    unsigned int mr = g_mask_r;

    while (SPAN_P(span, 3) <= SPAN_P(span, 4)) {
        unsigned int idx = (unsigned int)(span[5] + (span[6] & span[2])) >> 0xf;
        unsigned int pix = *(unsigned short *)SPAN_P(span, 3);
        unsigned int texel = *(unsigned int *)(SPAN_P(span, 0) + idx * 4);
        int b, g, r;
        unsigned int mg, sg, sr;

        span[5] = span[5] + span[7];
        span[6] = span[6] + span[8];

        b = *(unsigned short *)((char *)g_shade_ptr_b + (texel & mb) * 2) + (pix & mb);
        if ((int)mb < b)
            b = mb;

        mg = g_mask_g;
        sg = g_shift_g;
        g = (int)(texel & mg) >> (sg & 0x1f);
        g = (*(unsigned short *)((char *)g_shade_ptr_g + g * 2) << (sg & 0x1f)) + (pix & mg);
        if ((int)mg < g)
            g = mg;

        sr = DAT_005b2bc4;
        r = (int)(texel & mr) >> (sr & 0x1f);
        r = (*(unsigned short *)((char *)g_shade_ptr_r + r * 2) << (sr & 0x1f)) + (pix & mr);
        if ((int)mr < r)
            r = mr;

        *(unsigned short *)SPAN_P(span, 3) = (unsigned short)(b | g | r);
        SPAN_P(span, 3) = SPAN_P(span, 3) + 2;
    }
    g_mask_r = mr;
    g_mask_b = mb;
}

/* with state 0x68 == 1: picks the shade table rows from the color's rgb*alpha and installs
   render_shade_span_16bpp as THRASH state 0x2bd */
/* 0x469840 */
void render_set_modulate_color(unsigned int argb)
{
    int a, t;

    if (g_render_cache_state_68 == 1) {
        a = ((int)argb >> 0x18) & 0xff;
        t = (int)((argb & 0xff) * a) >> 0xb;
        g_shade_ptr_b = (&g_shade_tab_a) + t * 0x20;
        t = (int)((((int)argb >> 0x10) & 0xff) * a) >> 0xb;
        g_shade_ptr_r = (&g_shade_tab_a) + t * 0x20;
        t = (int)((((int)argb >> 8) & 0xff) * a) >> 0xb;
        if (g_default_bpp == 0xf)
            g_shade_ptr_g = (&g_shade_tab_a) + t * 0x20;
        else
            g_shade_ptr_g = (&g_shade_tab_b) + t * 0x40;
        T_SETSTATE(0x2bd, (intptr_t)render_shade_span_16bpp);
    }
}

/* classifies a quad by the smallest depth of its 4 vertices: 0 beyond far, 1 mid, 2 near */
/* 0x469940 */
int render_quad_depth_test(float *v0, float *v1, float *v2, float *v3)
{
    CC_F32 float zmin = v0[2];
    CC_F32 float z1 = v1[2];
    CC_F32 float z2 = v2[2];
    CC_F32 float z3 = v3[2];

    if (z1 < zmin)
        zmin = z1;
    if (z2 < zmin)
        zmin = z2;
    if (z3 < zmin)
        zmin = z3;
    if (zmin > g_k_depth_far)
        return 0;
    if (zmin > g_k_depth_near)
        return 1;
    return 2;
}

/* midpoint of an edge: P = (a+b)/2 in view space, S = interpolated screen vertex */
#define MID(P, S, a, b, sa, sb) do { \
        float half_ = (float)g_k_half; \
        (P)[0] = ((a)[0] + (b)[0]) * half_; \
        (P)[1] = ((a)[1] + (b)[1]) * half_; \
        (P)[2] = ((a)[2] + (b)[2]) * half_; \
        (S).u = ((sa)->u + (sb)->u) * half_; \
        (S).v = ((sa)->v + (sb)->v) * half_; \
        (S).color = (((sa)->color >> 1) & 0x7f7f7f7f) + (((sb)->color >> 1) & 0x7f7f7f7f); \
        if ((*(unsigned int *)&(P)[2] & 0x7fffffff) == 0) \
            (P)[2] = W_EPS; \
        (S).w = 1.0 / (P)[2]; \
        (S).x = g_proj_ox + g_lens_x * (S).w * (P)[0]; \
        (S).y = g_proj_oy + g_lens_y * (S).w * (P)[1]; \
        (S).z = (P)[2]; \
        (S).flags = vtx_outcode(&(S)); \
    } while (0)

/* recursively splits a quad (v = view-space xyz, s = screen vertices) until the depth test says
   the pieces are near enough to draw; draws with THRASH or clips when needed */
/* 0x4699e0 */
void render_subdivide_quad(int level, float *v0, float *v1, float *v2, float *v3,
                           void *s0i, void *s1i, void *s2i, void *s3i)
{
    RVert *s0 = s0i, *s1 = s1i, *s2 = s2i, *s3 = s3i;
    float pa[3], pb[3], pc[3], pd[3], pe[3];
    RVert a, b, c, d, e;
    int depth;

    depth = render_quad_depth_test((float *)s0, (float *)s1, (float *)s2, (float *)s3);
    if (level < depth) {
        MID(pa, a, v0, v1, s0, s1);
        MID(pb, b, v0, v3, s0, s3);
        MID(pc, c, v1, v2, s1, s2);
        MID(pd, d, v3, v2, s3, s2);
        MID(pe, e, v0, v2, s0, s2);
        level = level + 1;
        if ((s0->flags & a.flags & e.flags & b.flags) == 0)
            render_subdivide_quad(level, v0, pa, pe, pb, s0, &a, &e, &b);
        if ((a.flags & s1->flags & c.flags & e.flags) == 0)
            render_subdivide_quad(level, pa, v1, pc, pe, &a, s1, &c, &e);
        if ((b.flags & e.flags & d.flags & s3->flags) == 0)
            render_subdivide_quad(level, pb, pe, pd, v3, &b, &e, &d, s3);
        if ((e.flags & c.flags & s2->flags & d.flags) == 0)
            render_subdivide_quad(level, pe, pc, v2, pd, &e, &c, s2, &d);
    } else {
        if ((s3->flags & 0x10) == 0 && (s0->flags & 0x10) == 0 && (s1->flags & 0x10) == 0 &&
            (s2->flags & 0x10) == 0) {
            if ((s3->flags & 1) == 0 && (s0->flags & 1) == 0 && (s1->flags & 1) == 0 &&
                (s2->flags & 1) == 0) {
                T_DRAWQUAD(s0, s1, s2, s3);
                return;
            }
            T_SETSTATE(0x2c2, 1);
            T_DRAWQUAD(s0, s1, s2, s3);
            T_SETSTATE(0x2c2, 0);
            return;
        }
        clip_draw_quad_split(s0, s1, s2, s3);
    }
}

/* draws a quad: trivially rejects by outcodes, draws directly when it is far away, otherwise
   reconstructs view-space positions and subdivides */
/* 0x46a370 */
void render_draw_quad(float *v0, float *v1, float *v2, float *v3)
{
    RVert *q0 = (RVert *)v0, *q1 = (RVert *)v1, *q2 = (RVert *)v2, *q3 = (RVert *)v3;
    float p[4][3];
    float w[4];
    float *src[4];
    int i;

    if ((q0->flags & q1->flags & q2->flags & q3->flags) != 0)
        return;
    if (render_quad_depth_test(v0, v1, v2, v3) == 0) {
        if ((q3->flags & 0x10) != 0 || (q0->flags & 0x10) != 0 || (q1->flags & 0x10) != 0 ||
            (q2->flags & 0x10) != 0) {
            clip_draw_quad_split(v0, v1, v2, v3);
            return;
        }
        if ((q3->flags & 1) == 0 && (q0->flags & 1) == 0 && (q1->flags & 1) == 0 &&
            (q2->flags & 1) == 0) {
            T_DRAWQUAD(v0, v1, v2, v3);
            return;
        }
        T_SETSTATE(0x2c2, 1);
        T_DRAWQUAD(v0, v1, v2, v3);
        T_SETSTATE(0x2c2, 0);
        return;
    }
    src[0] = v0; src[1] = v1; src[2] = v2; src[3] = v3;
    for (i = 0; i < 4; i++) {
        w[i] = src[i][3];
        if ((*(unsigned int *)&w[i] & 0x7fffffff) == 0)
            w[i] = W_EPS;
        p[i][0] = (src[i][0] - g_proj_ox) / (w[i] * g_lens_x);
        p[i][1] = (src[i][1] - g_proj_oy) / (w[i] * g_lens_y);
        p[i][2] = 1.0 / w[i];
    }
    render_subdivide_quad(0, p[0], p[1], p[2], p[3], v0, v1, v2, v3);
}

/* ---- draw-list command handlers ----------------------------------------------------------- */
/* a command: [0]=next, short [4]=type, ushort [6]=flags, [2..5]=vertex pointers, [6]=texture,
   [8..0xf]=uv pairs (float), [0x10..0x13]=vertex colors */
#define CMD_TYPE(c)   (*(short *)((char *)(c) + 4))
#define CMD_FLAGS(c)  (*(unsigned short *)((char *)(c) + 6))
/* a command is an RPoly: a header of 0x20 (types), then a body of variable size (uv, colors, the second pass of
   the type 3 nodes, the vertices of most nodes). On x86-64 with the layout the block of the header pointers lies
   right after the header (PSIZE(RPoly) = 0x50) and the body moves past it: RP_BODY gives the place of the body word
   of i686 offset o (on i686 o itself); spec R09b T06 */
#define RP_BODY(o)    ((o) + (PSIZE(RPoly) - 0x20))
#define CMD_F(c, i)   (*(float *)((char *)(c) + RP_BODY((i) * 4)))   /* body float word i (i >= 8) */
#define CMD_I(c, i)   (*(int *)((char *)(c) + RP_BODY((i) * 4)))     /* body int word i (i >= 8) */
#define TEX_HANDLE(t) (*(int *)((char *)(t) + 4))
/* pointer words of a command (R09a; R09b: PSLOT of RPoly): [0] next command, [2..5] vertices, [6] texture record
   (types 0/1 only; in the type 2/3 nodes [6] and [0x14] are THRASH texture handles, int, read raw; in the type 5
   nodes [2]/[3] are the state and its value, int) */
#define CMD_NEXT(c)   (*(int **)PSLOT(RPoly, c, 0x0))
#define CMD_VP(c, i)  (*(char **)PSLOTN(RPoly, c, 0x8, (i) - 2))
#define CMD_RV(c, i)  (*(RVert **)PSLOTN(RPoly, c, 0x8, (i) - 2))
#define CMD_TEXP(c)   (*(char **)PSLOT(RPoly, c, 0x18))
#define TEX_FLAGS(t)  (*(unsigned char *)((char *)(t) + 8))

/* state setup shared by the "b"/"c" variants (states 0x68, 0x15, 0x6a, 0xd from the flag bits) */
static void cmd_setup_states(unsigned int flags)
{
    cache_68((flags & 1) ? 1 : 0);
    if ((flags & 8) == 0) {
        if ((*(unsigned int *)&g_render_ready) != (unsigned int)g_render_cache_state_15) {
            g_render_cache_state_15 = (*(unsigned int *)&g_render_ready);
            T_SETSTATE(0x15, (*(unsigned int *)&g_render_ready));
        }
    } else if (g_render_cache_state_15 != 0) {
        g_render_cache_state_15 = 0;
        T_SETSTATE(0x15, 0);
    }
    if ((flags & 0x80) == 0) {
        if (g_cache_6a != 1 && g_render_cache_state_04 > 0) {
            g_cache_6a = 1;
            T_SETSTATE(0x6a, 1);
        }
    } else if (g_cache_6a != 0 && g_render_cache_state_04 > 0) {
        g_cache_6a = 0;
        T_SETSTATE(0x6a, 0);
    }
    cache_0d((flags & 0x40) ? 1 : 0);
}

/* z = zbias + zscale * (1 - w), each step rounded to float like the original */
#define CALC_Z(v) do { \
        (v)->z = 1.0 - (v)->w; \
        (v)->z = g_k_depth_scale * (v)->z; \
        (v)->z = g_k_depth_bias + (v)->z; \
    } while (0)

/* default uv (0,0) (1,0) (1,1) [(0,1)] as raw float bits */
#define SET_UV_BITS(p_, ub, vb) do { \
        *(unsigned int *)&(p_)->u = (ub); \
        *(unsigned int *)&(p_)->v = (vb); \
    } while (0)

/* texture + uv setup for a triangle command (uv copied as floats from the command) */
static void tri_uv_float(int *c, RVert *v0, RVert *v1, RVert *v2, unsigned int flags)
{
    if (CMD_TEXP(c) == 0) {
        cache_tex(0);
    } else {
        if ((flags & 4) == 0) {
            if ((flags & 2) == 0) {
                SET_UV_BITS(v0, 0, 0);
                SET_UV_BITS(v1, 0x3f800000, 0);
                SET_UV_BITS(v2, 0x3f800000, 0x3f800000);
            }
        } else {
            v0->u = CMD_F(c, 8);
            v0->v = CMD_F(c, 9);
            v1->u = CMD_F(c, 10);
            v1->v = CMD_F(c, 11);
            v2->u = CMD_F(c, 12);
            v2->v = CMD_F(c, 13);
        }
        cache_tex(TEX_HANDLE(CMD_TEXP(c)));
    }
}

/* quad handler, variant a (config bit 0): per-command states, modulate color, subdivision */
/* 0x46a640 */
int *render_cmd_draw_quad_a(int *cmd)
{
    int *c = cmd;
    RVert *v0, *v1, *v2, *v3;
    unsigned int flags;

    do {
        v0 = CMD_RV(c, 2);
        v1 = CMD_RV(c, 3);
        v2 = CMD_RV(c, 4);
        v3 = CMD_RV(c, 5);
        flags = CMD_FLAGS(c);
        cache_68((flags & 1) ? 1 : 0);
        if (CMD_TEXP(c) == 0) {
            cache_tex(0);
        } else {
            if ((flags & 4) == 0) {
                if ((flags & 2) == 0) {
                    SET_UV_BITS(v0, 0, 0);
                    SET_UV_BITS(v1, 0x3f800000, 0);
                    SET_UV_BITS(v2, 0x3f800000, 0x3f800000);
                    SET_UV_BITS(v3, 0, 0x3f800000);
                }
            } else {
                v0->u = CMD_F(c, 8);
                v0->v = CMD_F(c, 9);
                v1->u = CMD_F(c, 10);
                v1->v = CMD_F(c, 11);
                v2->u = CMD_F(c, 12);
                v2->v = CMD_F(c, 13);
                v3->u = CMD_F(c, 14);
                v3->v = CMD_F(c, 15);
            }
            cache_0d((flags & 0x40) ? 1 : 0);
            cache_tex(TEX_HANDLE(CMD_TEXP(c)));
        }
        if (CMD_TEXP(c) != 0 && (TEX_FLAGS(CMD_TEXP(c)) & 8) != 0)
            render_set_modulate_color(v0->color);
        if ((flags & 0x10) == 0) {
            if (CMD_TEXP(c) == 0 || (TEX_FLAGS(CMD_TEXP(c)) & 0x10) == 0) {
                clip_draw_quad_or_split(v0, v1, v2, v3);
            } else if ((v3->flags & 0x10) == 0 && (v0->flags & 0x10) == 0 &&
                       (v1->flags & 0x10) == 0 && (v2->flags & 0x10) == 0) {
                if ((v3->flags & 1) == 0 && (v0->flags & 1) == 0 && (v1->flags & 1) == 0 &&
                    (v2->flags & 1) == 0) {
                    T_DRAWQUAD(v0, v1, v2, v3);
                } else {
                    T_SETSTATE(0x2c2, 1);
                    T_DRAWQUAD(v0, v1, v2, v3);
                    T_SETSTATE(0x2c2, 0);
                }
            } else {
                clip_draw_quad_split(v0, v1, v2, v3);
            }
        } else {
            render_draw_quad((float *)v0, (float *)v1, (float *)v2, (float *)v3);
        }
        c = CMD_NEXT(c);
    } while (c != 0 && CMD_TYPE(c) == 0);
    cache_68(0);
    return c;
}

/* triangle handler, variant a (config bit 0) */
/* 0x46a9a0 */
int *render_cmd_draw_tri_a(int *cmd)
{
    int *c = cmd;
    RVert *v0, *v1, *v2;
    unsigned int flags;

    do {
        v0 = CMD_RV(c, 2);
        v1 = CMD_RV(c, 3);
        v2 = CMD_RV(c, 4);
        flags = CMD_FLAGS(c);
        cache_68((flags & 1) ? 1 : 0);
        if (CMD_TEXP(c) == 0) {
            cache_tex(0);
        } else {
            if ((flags & 4) == 0) {
                if ((flags & 2) == 0) {
                    SET_UV_BITS(v0, 0, 0);
                    SET_UV_BITS(v1, 0x3f800000, 0);
                    SET_UV_BITS(v2, 0x3f800000, 0x3f800000);
                }
            } else {
                v0->u = CMD_F(c, 8);
                v0->v = CMD_F(c, 9);
                v1->u = CMD_F(c, 10);
                v1->v = CMD_F(c, 11);
                v2->u = CMD_F(c, 12);
                v2->v = CMD_F(c, 13);
            }
            cache_0d((flags & 0x40) ? 1 : 0);
            cache_tex(TEX_HANDLE(CMD_TEXP(c)));
        }
        if (CMD_TEXP(c) != 0 && (TEX_FLAGS(CMD_TEXP(c)) & 8) != 0)
            render_set_modulate_color(v0->color);
        clip_draw_tri(v0, v1, v2);
        c = CMD_NEXT(c);
    } while (c != 0 && CMD_TYPE(c) == 1);
    cache_68(0);
    return c;
}

/* line handler (variants a, b, c are identical): texture off, state 0x68 from flag bit 0 */
static int *cmd_draw_line(int *cmd)
{
    float *v0 = (float *)CMD_VP(cmd, 2);
    unsigned int *v1 = (unsigned int *)CMD_VP(cmd, 3);

    cache_tex(0);
    cache_68((CMD_FLAGS(cmd) & 1) ? 1 : 0);
    clip_draw_line(v0, v1);
    return CMD_NEXT(cmd);
}

/* 0x46abc0 */
int *render_cmd_draw_line_a(int *cmd)
{
    return cmd_draw_line(cmd);
}

/* triangle list of identical-state triangles (variants b and c are the same code) */
static int *cmd_draw_tri_bc(int *cmd)
{
    int *c = cmd;
    RVert *v0, *v1, *v2;
    unsigned int flags = CMD_FLAGS(cmd);

    cmd_setup_states(flags);
    do {
        v0 = CMD_RV(c, 2);
        v1 = CMD_RV(c, 3);
        v2 = CMD_RV(c, 4);
        tri_uv_float(c, v0, v1, v2, flags);
        if ((flags & 0x20) == 0) {
            if ((v0->flags | v1->flags | v2->flags) == 0) {
                CALC_Z(v0);
                CALC_Z(v1);
                CALC_Z(v2);
                T_DRAWTRI(v0, v1, v2);
            } else {
                clip_draw_tri(v0, v1, v2);
            }
        } else {
            clip_draw_tri_checked((unsigned int *)v0, (unsigned int *)v1, (unsigned int *)v2);
        }
        c = CMD_NEXT(c);
    } while (c != 0 && CMD_TYPE(c) == 1 && CMD_FLAGS(c) == flags);
    return c;
}

/* 0x46ac50 */
int *render_cmd_draw_tri_c(int *cmd)
{
    return cmd_draw_tri_bc(cmd);
}

/* quad list of identical-state quads (variants b and c are the same code) */
static int *cmd_draw_quad_bc(int *cmd)
{
    int *c = cmd;
    RVert *v0, *v1, *v2, *v3;
    unsigned int flags = CMD_FLAGS(cmd);

    cmd_setup_states(flags);
    do {
        v0 = CMD_RV(c, 2);
        v1 = CMD_RV(c, 3);
        v2 = CMD_RV(c, 4);
        v3 = CMD_RV(c, 5);
        if (CMD_TEXP(c) == 0) {
            cache_tex(0);
        } else {
            if ((flags & 4) == 0) {
                if ((flags & 2) == 0) {
                    SET_UV_BITS(v0, 0, 0);
                    SET_UV_BITS(v1, 0x3f800000, 0);
                    SET_UV_BITS(v2, 0x3f800000, 0x3f800000);
                    SET_UV_BITS(v3, 0, 0x3f800000);
                }
            } else {
                v0->u = CMD_F(c, 8);
                v0->v = CMD_F(c, 9);
                v1->u = CMD_F(c, 10);
                v1->v = CMD_F(c, 11);
                v2->u = CMD_F(c, 12);
                v2->v = CMD_F(c, 13);
                v3->u = CMD_F(c, 14);
                v3->v = CMD_F(c, 15);
            }
            cache_tex(TEX_HANDLE(CMD_TEXP(c)));
        }
        if ((flags & 0x20) == 0) {
            if ((v3->flags | v0->flags | v1->flags | v2->flags) == 0) {
                CALC_Z(v0);
                CALC_Z(v1);
                CALC_Z(v2);
                CALC_Z(v3);
                T_DRAWQUAD(v0, v1, v2, v3);
            } else {
                clip_draw_quad((unsigned int *)v0, (unsigned int *)v1, (unsigned int *)v2,
                               (unsigned int *)v3);
            }
        } else {
            clip_draw_quad_checked((unsigned int *)v0, (unsigned int *)v1, (unsigned int *)v2,
                                   (unsigned int *)v3);
        }
        c = CMD_NEXT(c);
    } while (c != 0 && CMD_TYPE(c) == 0 && CMD_FLAGS(c) == flags);
    return c;
}

/* 0x46afa0 */
int *render_cmd_draw_quad_c(int *cmd)
{
    return cmd_draw_quad_bc(cmd);
}

/* 0x46b370 */
int *render_cmd_draw_line_c(int *cmd)
{
    return cmd_draw_line(cmd);
}

/* 0x46b400 */
int *render_cmd_draw_tri_b(int *cmd)
{
    return cmd_draw_tri_bc(cmd);
}

/* 0x46b750 */
int *render_cmd_draw_quad_b(int *cmd)
{
    return cmd_draw_quad_bc(cmd);
}

/* quad handler for slot 2: copies the 4 vertex colors and uv from the command and draws */
/* 0x46bb20 */
int *render_cmd_draw_quad_direct(int *cmd)
{
    cache_68(0);
    *(int *)(CMD_VP(cmd, 2) + 0x10) = CMD_I(cmd, 0x10);
    *(int *)(CMD_VP(cmd, 3) + 0x10) = CMD_I(cmd, 0x11);
    *(int *)(CMD_VP(cmd, 4) + 0x10) = CMD_I(cmd, 0x12);
    *(int *)(CMD_VP(cmd, 5) + 0x10) = CMD_I(cmd, 0x13);
    if (cmd[6] == 0) {
        cache_tex(cmd[6]);
    } else {
        *(int *)(CMD_VP(cmd, 2) + 0x18) = CMD_I(cmd, 8);
        *(int *)(CMD_VP(cmd, 2) + 0x1c) = CMD_I(cmd, 9);
        *(int *)(CMD_VP(cmd, 3) + 0x18) = CMD_I(cmd, 10);
        *(int *)(CMD_VP(cmd, 3) + 0x1c) = CMD_I(cmd, 0xb);
        *(int *)(CMD_VP(cmd, 4) + 0x18) = CMD_I(cmd, 0xc);
        *(int *)(CMD_VP(cmd, 4) + 0x1c) = CMD_I(cmd, 0xd);
        *(int *)(CMD_VP(cmd, 5) + 0x18) = CMD_I(cmd, 0xe);
        *(int *)(CMD_VP(cmd, 5) + 0x1c) = CMD_I(cmd, 0xf);
        cache_tex(cmd[6]);
    }
    clip_draw_quad((unsigned int *)CMD_VP(cmd, 2), (unsigned int *)CMD_VP(cmd, 3), (unsigned int *)CMD_VP(cmd, 4),
                   (unsigned int *)CMD_VP(cmd, 5));
    return CMD_NEXT(cmd);
}

/* list of triangles (type 3): one pass drawing both passes per node.
   node: [0]=next, short [4]=type, byte [7]=pass flags (0x80 first, 0x40 second), [2..4]=vertices,
   [6]/[8..0xd]/[0x10..0x12] = first texture/uv/colors, [0x14]/[0x15..0x1a]/[0x1d..0x1f] = second */
#define NODE_PASS(n)  (*(unsigned char *)((char *)(n) + 7))
#define NODE_NEXT_TYPE(n) ((n) == 0 ? 6 : CMD_TYPE(n))

/* z of the three vertices from 1/w, then THRASH draw or clip */
static void draw_tri_z(RVert *v0, RVert *v1, RVert *v2)
{
    if (v2->flags == 0 && v0->flags == 0 && v1->flags == 0) {
        CALC_Z(v0);
        CALC_Z(v1);
        CALC_Z(v2);
        T_DRAWTRI(v0, v1, v2);
    } else {
        clip_draw_tri(v0, v1, v2);
    }
}

/* walks the type-3 nodes drawing each node's first pass (flag 0x80), then its second (0x40) */
/* 0x46bc80 */
int *render_run_tri_list_interleaved(int *poly)
{
    int *n = poly;

    do {
        if ((NODE_PASS(n) & 0x80) != 0) {
            cache_68(0);
            *(int *)(CMD_VP(n, 2) + 0x10) = CMD_I(n, 0x10);
            *(int *)(CMD_VP(n, 3) + 0x10) = CMD_I(n, 0x11);
            *(int *)(CMD_VP(n, 4) + 0x10) = CMD_I(n, 0x12);
            if (n[6] == 0) {
                cache_tex(n[6]);
            } else {
                *(int *)(CMD_VP(n, 2) + 0x18) = CMD_I(n, 8);
                *(int *)(CMD_VP(n, 2) + 0x1c) = CMD_I(n, 9);
                *(int *)(CMD_VP(n, 3) + 0x18) = CMD_I(n, 10);
                *(int *)(CMD_VP(n, 3) + 0x1c) = CMD_I(n, 0xb);
                *(int *)(CMD_VP(n, 4) + 0x18) = CMD_I(n, 0xc);
                *(int *)(CMD_VP(n, 4) + 0x1c) = CMD_I(n, 0xd);
                cache_tex(n[6]);
            }
            draw_tri_z(CMD_RV(n, 2), CMD_RV(n, 3), CMD_RV(n, 4));
        }
        if ((NODE_PASS(n) & 0x40) != 0) {
            cache_68(1);
            *(int *)(CMD_VP(n, 2) + 0x10) = CMD_I(n, 0x1d);
            *(int *)(CMD_VP(n, 3) + 0x10) = CMD_I(n, 0x1e);
            *(int *)(CMD_VP(n, 4) + 0x10) = CMD_I(n, 0x1f);
            if (CMD_I(n, 0x14) == 0) {
                cache_tex(CMD_I(n, 0x14));
            } else {
                *(int *)(CMD_VP(n, 2) + 0x18) = CMD_I(n, 0x15);
                *(int *)(CMD_VP(n, 2) + 0x1c) = CMD_I(n, 0x16);
                *(int *)(CMD_VP(n, 3) + 0x18) = CMD_I(n, 0x17);
                *(int *)(CMD_VP(n, 3) + 0x1c) = CMD_I(n, 0x18);
                *(int *)(CMD_VP(n, 4) + 0x18) = CMD_I(n, 0x19);
                *(int *)(CMD_VP(n, 4) + 0x1c) = CMD_I(n, 0x1a);
                cache_tex(CMD_I(n, 0x14));
            }
            if (*(char *)(CMD_VP(n, 4) + 0x14) == 0 && *(char *)(CMD_VP(n, 2) + 0x14) == 0 &&
                *(char *)(CMD_VP(n, 3) + 0x14) == 0) {
                T_DRAWTRI(CMD_VP(n, 2), CMD_VP(n, 3), CMD_VP(n, 4));
            } else {
                clip_draw_tri(CMD_VP(n, 2), CMD_VP(n, 3), CMD_VP(n, 4));
            }
        }
        n = CMD_NEXT(n);
    } while (NODE_NEXT_TYPE(n) == 3);
    return n;
}

/* handler slot 3, variant a: draws each triangle with outcode test, optional second pass */
/* 0x46bfd0 */
int *render_cmd_draw_tri_list_a(int *cmd)
{
    int *n = cmd;
    unsigned char or_code;

    do {
        if ((*(unsigned char *)(CMD_VP(n, 4) + 0x14) & *(unsigned char *)(CMD_VP(n, 2) + 0x14) &
             *(unsigned char *)(CMD_VP(n, 3) + 0x14)) == 0) {
            or_code = (*(unsigned char *)(CMD_VP(n, 2) + 0x14) & 0x10) | (*(unsigned char *)(CMD_VP(n, 3) + 0x14) & 0x10) |
                      (*(unsigned char *)(CMD_VP(n, 4) + 0x14) & 0x10);
            if (or_code == 0) {
                cache_68(0);
                if (n[6] == 0) {
                    cache_tex(n[6]);
                } else {
                    *(int *)(CMD_VP(n, 2) + 0x18) = CMD_I(n, 8);
                    *(int *)(CMD_VP(n, 2) + 0x1c) = CMD_I(n, 9);
                    *(int *)(CMD_VP(n, 3) + 0x18) = CMD_I(n, 10);
                    *(int *)(CMD_VP(n, 3) + 0x1c) = CMD_I(n, 0xb);
                    *(int *)(CMD_VP(n, 4) + 0x18) = CMD_I(n, 0xc);
                    *(int *)(CMD_VP(n, 4) + 0x1c) = CMD_I(n, 0xd);
                    cache_tex(n[6]);
                }
                if ((*(unsigned int *)(CMD_VP(n, 4) + 0x14) & 1) == 0 &&
                    (*(unsigned int *)(CMD_VP(n, 2) + 0x14) & 1) == 0 &&
                    (*(unsigned int *)(CMD_VP(n, 3) + 0x14) & 1) == 0) {
                    T_DRAWTRI(CMD_VP(n, 2), CMD_VP(n, 3), CMD_VP(n, 4));
                } else {
                    T_SETSTATE(0x2c2, 1);
                    T_DRAWTRI(CMD_VP(n, 2), CMD_VP(n, 3), CMD_VP(n, 4));
                    T_SETSTATE(0x2c2, 0);
                }
                if ((NODE_PASS(n) & 0x40) != 0) {
                    cache_68(1);
                    if (CMD_I(n, 0x14) == 0) {
                        cache_tex(CMD_I(n, 0x14));
                    } else {
                        *(int *)(CMD_VP(n, 2) + 0x18) = CMD_I(n, 0x15);
                        *(int *)(CMD_VP(n, 2) + 0x1c) = CMD_I(n, 0x16);
                        *(int *)(CMD_VP(n, 3) + 0x18) = CMD_I(n, 0x17);
                        *(int *)(CMD_VP(n, 3) + 0x1c) = CMD_I(n, 0x18);
                        *(int *)(CMD_VP(n, 4) + 0x18) = CMD_I(n, 0x19);
                        *(int *)(CMD_VP(n, 4) + 0x1c) = CMD_I(n, 0x1a);
                        cache_tex(CMD_I(n, 0x14));
                    }
                    if ((*(unsigned int *)(CMD_VP(n, 4) + 0x14) & 1) == 0 &&
                        (*(unsigned int *)(CMD_VP(n, 2) + 0x14) & 1) == 0 &&
                        (*(unsigned int *)(CMD_VP(n, 3) + 0x14) & 1) == 0) {
                        T_DRAWTRI(CMD_VP(n, 2), CMD_VP(n, 3), CMD_VP(n, 4));
                    } else {
                        T_SETSTATE(0x2c2, 1);
                        T_DRAWTRI(CMD_VP(n, 2), CMD_VP(n, 3), CMD_VP(n, 4));
                        T_SETSTATE(0x2c2, 0);
                    }
                }
            } else {
                clip_poly_with_state(n, or_code);
            }
        }
        n = CMD_NEXT(n);
    } while (NODE_NEXT_TYPE(n) == 3);
    cache_68(0);
    return n;
}

/* two passes over the same list: first the flag-0x80 draws (state 0x68 = 0), then flag 0x40
   (state 0x68 = 1, clearing the flag); returns the node after the list */
/* 0x46c310 */
int *render_run_tri_list_two_pass(int *poly)
{
    int *n = poly;

    cache_68(0);
    do {
        if ((NODE_PASS(n) & 0x80) != 0) {
            *(int *)(CMD_VP(n, 2) + 0x10) = CMD_I(n, 0x10);
            *(int *)(CMD_VP(n, 3) + 0x10) = CMD_I(n, 0x11);
            *(int *)(CMD_VP(n, 4) + 0x10) = CMD_I(n, 0x12);
            if (n[6] == 0) {
                cache_tex(n[6]);
            } else {
                *(int *)(CMD_VP(n, 2) + 0x18) = CMD_I(n, 8);
                *(int *)(CMD_VP(n, 2) + 0x1c) = CMD_I(n, 9);
                *(int *)(CMD_VP(n, 3) + 0x18) = CMD_I(n, 10);
                *(int *)(CMD_VP(n, 3) + 0x1c) = CMD_I(n, 0xb);
                *(int *)(CMD_VP(n, 4) + 0x18) = CMD_I(n, 0xc);
                *(int *)(CMD_VP(n, 4) + 0x1c) = CMD_I(n, 0xd);
                cache_tex(n[6]);
            }
            draw_tri_z(CMD_RV(n, 2), CMD_RV(n, 3), CMD_RV(n, 4));
        }
        n = CMD_NEXT(n);
    } while (NODE_NEXT_TYPE(n) == 3);
    n = poly;
    cache_68(1);
    do {
        if ((NODE_PASS(n) & 0x40) != 0) {
            NODE_PASS(n) = NODE_PASS(n) & 0xbf;
            *(int *)(CMD_VP(n, 2) + 0x10) = CMD_I(n, 0x1d);
            *(int *)(CMD_VP(n, 3) + 0x10) = CMD_I(n, 0x1e);
            *(int *)(CMD_VP(n, 4) + 0x10) = CMD_I(n, 0x1f);
            if (CMD_I(n, 0x14) != 0) {
                *(int *)(CMD_VP(n, 2) + 0x18) = CMD_I(n, 0x15);
                *(int *)(CMD_VP(n, 2) + 0x1c) = CMD_I(n, 0x16);
                *(int *)(CMD_VP(n, 3) + 0x18) = CMD_I(n, 0x17);
                *(int *)(CMD_VP(n, 3) + 0x1c) = CMD_I(n, 0x18);
                *(int *)(CMD_VP(n, 4) + 0x18) = CMD_I(n, 0x19);
                *(float *)(CMD_VP(n, 4) + 0x1c) = CMD_F(n, 0x1a);   /* the original copies this one as float */
                cache_tex(CMD_I(n, 0x14));
            }
            draw_tri_z(CMD_RV(n, 2), CMD_RV(n, 3), CMD_RV(n, 4));
        }
        n = CMD_NEXT(n);
    } while (NODE_NEXT_TYPE(n) == 3);
    return n;
}

/* handler slot 3 default: state 0x6a on, then the two-pass or interleaved list runner */
/* 0x46c720 */
int *render_cmd_draw_tri_list_b(int *cmd)
{
    render_setstate(0x6a, 1);
    if (g_render_mode != 0)
        return render_run_tri_list_two_pass(cmd);
    return render_run_tri_list_interleaved(cmd);
}

/* 0x46c760 */
int *render_cmd_draw_line_b(int *cmd)
{
    return cmd_draw_line(cmd);
}

/* handler slot 5: render_setstate(cmd[2], cmd[3]); returns the next command */
/* 0x46c7f0 */
int *render_cmd_setstate(int *cmd)
{
    render_setstate(cmd[2], cmd[3]);
    return CMD_NEXT(cmd);
}

/* fills the draw-list handler table (slots by command type) from config bits 0 and 3 */
/* 0x46c820 */
void render_select_draw_handlers(void)
{
    (&g_render_draw_handler_table)[2] = (void *)render_cmd_draw_quad_direct;
    if ((g_render_flags & 8) == 0) {
        if ((g_render_flags & 1) != 0) {
            (&g_render_draw_handler_table)[1] = (void *)render_cmd_draw_tri_a;
            (&g_render_draw_handler_table)[4] = (void *)render_cmd_draw_line_a;
            (&g_render_draw_handler_table)[5] = (void *)render_cmd_setstate;
            (&g_render_draw_handler_table)[3] = (void *)render_cmd_draw_tri_list_a;
            (&g_render_draw_handler_table)[0] = (void *)render_cmd_draw_quad_a;
            return;
        }
        (&g_render_draw_handler_table)[1] = (void *)render_cmd_draw_tri_b;
        (&g_render_draw_handler_table)[4] = (void *)render_cmd_draw_line_b;
        (&g_render_draw_handler_table)[5] = (void *)render_cmd_setstate;
        (&g_render_draw_handler_table)[3] = (void *)render_cmd_draw_tri_list_b;
        (&g_render_draw_handler_table)[0] = (void *)render_cmd_draw_quad_b;
    } else {
        (&g_render_draw_handler_table)[1] = (void *)render_cmd_draw_tri_c;
        (&g_render_draw_handler_table)[4] = (void *)render_cmd_draw_line_c;
        (&g_render_draw_handler_table)[5] = (void *)render_cmd_setstate;
        (&g_render_draw_handler_table)[3] = (void *)render_cmd_draw_tri_list_b;
        (&g_render_draw_handler_table)[0] = (void *)render_cmd_draw_quad_c;
    }
}

/* runs a draw list: each node's handler (indexed by its short type at +4) returns the next node */
/* 0x46c900 */
void render_run_draw_list(int *list)
{
    typedef int *(*handler_fn)(int *);

    while (list != 0)
        list = ((handler_fn)(&g_render_draw_handler_table)[CMD_TYPE(list)])(list);
}

/* screen_set_clip_from_rect on the screen rect */
/* 0x46c930 */
void render_call_window_helper(void)
{
    screen_set_clip_from_rect(&g_screen_rect);
}

/* flip flag = (*p == 1) ^ config */
/* 0x46c940 */
void render_set_flip_flag(int *p)
{
    g_backface = (*p == 1) ^ g_mirror;
}

/* sets the flip flag and runs the draw list; the original reads the FIRST dword (head) of the
   RList from the stack and runs that */
/* 0x46c970 */
void render_submit_draw_list(int *view, RList list)
{
    g_backface = (*view == 1) ^ g_mirror;
    render_run_draw_list((int *)list.head);
}

/* pixel sampling is enabled only while config allows it and debug flags (&7)==7 */
/* 0x46c9b0 */
void render_update_pixel_sample_enable(void)
{
    int en = g_sample_en;
    int pend = g_sample_pend;

    if ((g_render_flags & 1) == 0 && g_cfg_7c3d64 != 0 && pend != 0) {
        if (en != 0)
            return;
        if (((*(unsigned int *)&g_frame_tick) & 7) == 7)
            en = 1;
        g_sample_pend = pend;
        g_sample_en = en;
    } else {
        g_render_sampled_pixel_rgb = 0;
        g_sample_pend = 0;
        g_sample_en = 0;
    }
}

/* reads a 2x2 block at the sample position and stores the average rgb in g_sample_rgb */
/* 0x46ca20 */
void render_sample_screen_pixel(void)
{
    unsigned int r = 0, g = 0, b = 0;
    int rx, rw, rh;
    int ry;
    unsigned int buf32[16];
    short buf16[16];
    int i;

    if (g_sample_en == 0)
        return;
    g_sample_pend = 0;
    g_sample_en = 0;
    g_render_sampled_pixel_rgb = 0;
    screen_rect_get((&g_screen_rect), &rx, &rx, &rw, &rh);
    ry = rh;
    if (0.0f > g_sample_x || 0.0f > g_sample_y || (float)(rw - 2) < g_sample_x ||
        (float)(ry - 2) < g_sample_y)
        return;
    if (DAT_008539ac == 0x10) {
        for (i = 0; i < 8; i++)
            ((unsigned int *)buf16)[i] = (&g_sample_buf16a)[i];
        if (((t_readrect_fn)p_THRASH_readrect)(cc_fistp(g_sample_x), cc_fistp(g_sample_y), 2, 2, buf16) == 0)
            return;
        r = ((buf16[1] >> 11 & 0x1f) + (buf16[0] >> 11 & 0x1f) + (buf16[2] >> 11 & 0x1f) +
             (buf16[3] >> 11 & 0x1f)) * 2;
        g = ((buf16[1] >> 7 & 0x1f) + (buf16[0] >> 7 & 0x1f) + (buf16[2] >> 7 & 0x1f) +
             (buf16[3] >> 7 & 0x1f)) * 2;
        b = ((buf16[1] & 0x1f) + (buf16[0] & 0x1f) + (buf16[2] & 0x1f) + (buf16[3] & 0x1f)) * 2;
    } else if (DAT_008539ac == 0xf) {
        for (i = 0; i < 8; i++)
            ((unsigned int *)buf16)[i] = (&g_sample_buf16b)[i];
        if (((t_readrect_fn)p_THRASH_readrect)(cc_fistp(g_sample_x), cc_fistp(g_sample_y), 2, 2, buf16) == 0)
            return;
        r = ((buf16[1] >> 10 & 0x1f) + (buf16[0] >> 10 & 0x1f) + (buf16[2] >> 10 & 0x1f) +
             (buf16[3] >> 10 & 0x1f)) * 2;
        g = ((buf16[1] >> 5 & 0x1f) + (buf16[0] >> 5 & 0x1f) + (buf16[2] >> 5 & 0x1f) +
             (buf16[3] >> 5 & 0x1f)) * 2;
        b = ((buf16[1] & 0x1f) + (buf16[0] & 0x1f) + (buf16[2] & 0x1f) + (buf16[3] & 0x1f)) * 2;
    } else {
        if (DAT_008539ac != 0x20) {
            g_render_sampled_pixel_rgb = 0;
            return;
        }
        for (i = 0; i < 16; i++)
            buf32[i] = (&g_sample_buf32)[i];
        if (((t_readrect_fn)p_THRASH_readrect)(cc_fistp(g_sample_x), cc_fistp(g_sample_y), 2, 2, buf32) == 0)
            return;
        r = (int)(((int)buf32[1] >> 16 & 0xff) + ((int)buf32[0] >> 16 & 0xff) +
                  ((int)buf32[2] >> 16 & 0xff) + ((int)buf32[3] >> 16 & 0xff)) >> 2;
        g = (int)(((int)buf32[1] >> 8 & 0xff) + ((int)buf32[0] >> 8 & 0xff) +
                  ((int)buf32[2] >> 8 & 0xff) + ((int)buf32[3] >> 8 & 0xff)) >> 2;
        b = (int)((buf32[0] & 0xff) + (buf32[1] & 0xff) + (buf32[2] & 0xff) + (buf32[3] & 0xff)) >> 2;
    }
    g_render_sampled_pixel_rgb = (g & 0xff) << 8 | (r & 0xff) << 16 | (b & 0xff);
}

/* THRASH window(2), optional flush, sample pixel, optional pageflip, window(2), clear */
/* 0x46ce10 */
void render_present_frame(int flip, int flush)
{
    ((t_int_fn)p_THRASH_window)(2);
    if (flush != 0)
        ((t_void_fn)p_THRASH_flushwindow)();
    render_sample_screen_pixel();
    if (flip != 0)
        ((t_void_fn)p_THRASH_pageflip)();
    ((t_int_fn)p_THRASH_window)(2);
    if ((g_render_flags & 1) == 0)
        ((t_void_fn)p_THRASH_clearwindow)();
}

/* 0x46ce60 */
void render_inc_frame_counter(void)
{
    (*(int *)&g_snd_frame)++;
}

/* 0x46ce70 */
void render_reset_pixel_sample_call(void)
{
    world_set_detail_level(g_cfg_7c3d3c);
    g_sample_pend = 0;
    g_render_sampled_pixel_rgb = 0;
    g_sample_en = 0;
}

/* state 3 (background color) = 0xff000000 | rgb from the config bytes */
/* 0x46cea0 */
void render_set_background_color(void)
{
    render_setstate(3, (unsigned int)g_bg_r << 0x10 | 0xff000000 | (unsigned int)g_bg_g << 8 |
                       (unsigned int)g_bg_b);
}

/* 0x46cef0 */
void render_noop_a(void)
{
}

/* 0x46cf00 */
void render_reset_pixel_sample_a(void)
{
    g_sample_en = 0;
    g_render_sampled_pixel_rgb = 0;
    g_sample_pend = 0;
}

/* 0x46cf20 */
void render_reset_pixel_sample_b(void)
{
    g_sample_en = 0;
    g_render_sampled_pixel_rgb = 0;
    g_sample_pend = 0;
}

/* 0x46cf40 */
void render_init_driver(void)
{
    fx_init_reciprocal_table();
    render_select_draw_handlers();
}

/* 0x46cf50 */
void render_noop_b(void)
{
}

/* 0x46cf60 */
void render_sync_window(void)
{
    ((t_int_fn)p_THRASH_sync)(0);
    ((t_int_fn)p_THRASH_window)(2);
}

/* flushwindow + pageflip, then forwards a pending state 0x2e (value with low 31 bits set) */
/* 0x46cf80 */
void render_flush_and_flip(void)
{
    ((t_void_fn)p_THRASH_flushwindow)();
    ((t_void_fn)p_THRASH_pageflip)();
    if (((*(unsigned int *)&g_gamma_applied) & 0x7fffffff) != 0) {
        T_SETSTATE(0x2e, (int)(*(unsigned int *)&g_gamma_applied));
        (*(unsigned int *)&g_gamma_applied) = 0;
    }
}

/* draws the mouse cursor quad (size K_CURSOR_SIZE) at the mouse position minus the hotspot */
/* 0x46cfd0 */
void render_draw_window_quad(void)
{
    RVert q[4];
    unsigned int buttons;
    int mx, my, wheel, hx, hy;
    CC_F32 float fx, fy;
    int i;

#ifdef NFS4_HEADLESS
    /* D34 (R08b): the headless runtime has no mouse device and dinput_poll_mouse returns without writing the
       outputs; the original reads these locals uninitialized. A mouse at rest: the cursor off the screen */
    mx = my = -0x4000;
#endif
    dinput_poll_mouse(&buttons, &mx, &my, &wheel);
    thrashed_get_cursor_hotspot(&hx, &hy);
    fx = (float)(mx - hx);
    fy = (float)(my - hy);
    for (i = 3; i >= 0; i--) {
        q[i].x = fx;
        q[i].y = fy;
        q[i].z = 0;
        *(unsigned int *)&q[i].w = 0x3f7fff00;
        q[i].color = 0xffffffff;
    }
    q[1].x = q[1].x + g_k_cursor_size;
    q[2].x = q[2].x + g_k_cursor_size;
    q[2].y = q[2].y + g_k_cursor_size;
    q[3].y = g_k_cursor_size + q[3].y;
    SET_UV_BITS(&q[0], 0, 0);
    SET_UV_BITS(&q[1], 0x3f800000, 0);
    SET_UV_BITS(&q[2], 0x3f800000, 0x3f800000);
    SET_UV_BITS(&q[3], 0, 0x3f800000);
    q[0].flags = vtx_outcode(&q[0]);
    q[1].flags = vtx_outcode(&q[1]);
    q[2].flags = vtx_outcode(&q[2]);
    q[3].flags = vtx_outcode(&q[3]);
    render_setstate(1, (&DAT_008aa404)[g_thrashed_cursor_type * 3]);
    clip_draw_quad((unsigned int *)&q[0], (unsigned int *)&q[1], (unsigned int *)&q[2],
                   (unsigned int *)&q[3]);
}
