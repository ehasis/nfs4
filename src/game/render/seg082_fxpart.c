/* seg082: frontend particle effect pool (32 particles x 0x44 bytes at 0x72945c): find free slot,
   update (per frame step), draw as rotated textured quads, clear, spawn. */
#include "nfs4.h"

#define FXPART_COUNT     32

typedef struct FxPart {
    int life;            /* 0x00: remaining steps, 0 = free slot */
    float x, y, z;       /* 0x04 */
    float vx, vy, vz;    /* 0x10 */
    float angle;         /* 0x1c: turns */
    float angvel;        /* 0x20 */
    float size0;         /* 0x24 */
    float dsize;         /* 0x28 */
    float drag;          /* 0x2c: multiplier applied every 4th step */
    int texture;         /* 0x30 */
    unsigned int col0;   /* 0x34 */
    unsigned int col1;   /* 0x38 */
    int life_max;        /* 0x3c */
    int step;            /* 0x40: frame counter value the particle is simulated up to */
} FxPart;

/* screen vertex passed to clip_draw_quad (0x20 bytes) */
typedef struct FxVtx {
    float x, y, z, w;
    unsigned int color;
    unsigned int flags;  /* only the low byte (clip code) is written */
    float u, v;
} FxVtx;

/* clip code: 0x10 behind/too far, else bit0 left, bit1 right, bit3 top, bit2 bottom */
static void fxvtx_clip(FxVtx *v)
{
    int w = *(int *)&v->w, y = *(int *)&v->y, x = *(int *)&v->x;
    unsigned char code;

    if ((w & 0x80000000) == 0 && w < g_clip_zmax) {
        code = 0;
        if ((y & 0x80000000) == 0 && y >= g_oc_ymin) {
            if (y > g_oc_ymax)
                code = 4;
        } else {
            code = 8;
        }
        if ((x & 0x80000000) == 0 && x >= g_oc_xmin) {
            if (x > g_oc_xmax)
                code |= 2;
        } else {
            code |= 1;
        }
    } else {
        code = 0x10;
    }
    *(unsigned char *)&v->flags = code;
}

/* first free particle slot or NULL */
/* 0x494860 */
int *fxpart_find_free_slot(void)
{
    FxPart *p = (((FxPart *)&g_fxpart_particles));
    int i;

    for (i = 0; i < FXPART_COUNT; i++, p++) {
        if (p->life == 0)
            return (int *)p;
    }
    return 0;
}

/* advance every live particle up to the current frame counter (catch-up loop) */
/* 0x4948b0 */
void fxpart_update_all(void)
{
    int frame = g_ticks;
    FxPart *p = (((FxPart *)&g_fxpart_particles));
    int i;

    for (i = 0; i < FXPART_COUNT; i++, p++) {
        while (p->life != 0 && p->step < frame) {
            p->life--;
            p->step++;
            p->angle = p->angvel * g_fx_dt + p->angle;
            p->x = p->vx * g_fx_dt + p->x;
            p->y = p->vy * g_fx_dt + p->y;
            p->z = p->vz * g_fx_dt + p->z;
            if ((p->step >> 2) & 1) {
                p->vx = p->drag * p->vx;
                p->vy = p->drag * p->vy;
                p->vz = p->drag * p->vz;
                p->angvel = p->drag * p->angvel;
            }
        }
    }
}

/* draw each live particle as a quad rotated by its angle, size and colour interpolated over its life */
/* 0x4949b0 */
void fxpart_draw_all(void)
{
    FxPart *p = (((FxPart *)&g_fxpart_particles));
    int i;

    render_init_states();
    render_setstate(0x6a, 0);
    for (i = 0; i < FXPART_COUNT; i++, p++) {
        FxVtx c, v0, v1, v2, v3;
        CC_F32 float frac, size, invz, s, co;

        if (p->life == 0)
            continue;
        frac = (float)p->life / (float)p->life_max;
        size = (1.0 - frac) * p->dsize + p->size0;
        if ((*(unsigned int *)&p->z & 0x7fffffff) == 0)
            *(unsigned int *)&p->z = 0x37800080;
        invz = 1.0 / p->z;

        c.x = g_proj_ox + g_lens_x * invz * p->x;
        c.y = g_proj_oy + g_lens_y * invz * p->y;
        c.z = p->z;
        c.w = invz;
        c.flags = 0;
        fxvtx_clip(&c);
        s = sin_rev(p->angle) * size * g_lens_x * c.w;
        co = cos_rev(p->angle) * size * g_lens_y * c.w;
        c.u = 0;
        c.v = 0;
        c.color = vmath_lerp_argb(p->col0, p->col1, cc_fistp(frac * g_fx_ratio_scale));

        v0 = v1 = v2 = v3 = c;
        v0.x = c.x - s;  v0.y = c.y + co; v0.u = 0; v0.v = 0; fxvtx_clip(&v0);
        v1.x = c.x + co; v1.y = c.y + s;  v1.u = 1.0; v1.v = 0; fxvtx_clip(&v1);
        v2.x = c.x + s;  v2.y = c.y - co; v2.u = 1.0; v2.v = 1.0; fxvtx_clip(&v2);
        v3.x = c.x - co; v3.y = c.y - s;  v3.u = 0; v3.v = 1.0; fxvtx_clip(&v3);
        render_setstate(1, p->texture);
        clip_draw_quad((unsigned int *)&v0, (unsigned int *)&v1, (unsigned int *)&v2, (unsigned int *)&v3);
    }
    render_setstate(0x6a, 1);
    render_set_states_default_c();
}

/* returns its argument (the original also post-increments a dead local) */
/* 0x494e30 */
int fxpart_stub_return_arg_a(int arg)
{
    return arg;
}

/* wipes the pool (the register argument is ignored) */
/* 0x494e50 */
void fxpart_clear_all_a(void)
{
    memclear((((FxPart *)&g_fxpart_particles)), 0x880);
}

/* 0x494e80 */
int fxpart_stub_return_arg_b(int arg)
{
    return arg;
}

/* 0x494ea0 */
void fxpart_clear_all_b(void)
{
    memclear((((FxPart *)&g_fxpart_particles)), 0x880);
}

/* per-screen update: step the particles, draw them unless the entry's flag byte (+8) has bit 7 set; returns 0 */
/* 0x494ed0 */
int fxpart_screen_update_draw(void *entry)
{
    fxpart_update_all();
    if ((*((unsigned char *)entry + 8) & 0x80) == 0)
        fxpart_draw_all();
    return 0;
}

/* copy a particle into a free slot unless the frame counter has bit0/bit1 set */
/* 0x494f10 */
void fxpart_spawn(int *particle)
{
    FxPart *slot = (FxPart *)fxpart_find_free_slot();

    if (slot != 0 && *particle != 0 && (g_ticks & 3) == 0) {
        *slot = *(FxPart *)particle;
        slot->step = g_ticks;
        slot->life_max = slot->life;
    }
}
