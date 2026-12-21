/* seg164: particle system (slot allocation, spawning, emitters, per-frame update, view-space quads). */
#include "nfs4.h"
#include <stdio.h>
#include <math.h>

/* ---- globals (unnamed in the project) ---- */

/* byte-offset accessors for particle slots (0x80 bytes), emitter defs (0x90), trail entries (0x3c) */
#define PI(p, o) (*(int *)((char *)(p) + (o)))
#define PF(p, o) (*(float *)((char *)(p) + (o)))
#define PB(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define PS(p, o) (*(short *)((char *)(p) + (o)))

#define PARTS_BASE   ((char *)&DAT_0087f76c)
#define PART(i)      ((int *)(PARTS_BASE + (i) * 0x80))
#define EMITTER(t)   ((char *)&DAT_005bf310 + (t) * 0x90)
#define TRAIL(pl, i) ((int *)((char *)&DAT_0089236c + (pl) * 12000 + (i) * 0x3c))

/* pointer slots (layout of the i686): the emitter def of a particle (+0x7c) and of a trail entry (+0),
   the two texture records of an emitter def (+0x68 particle, +0x88 trail). The particles (0x87f76c), the trail
   entries (0x89236c) and the emitter defs (0x5bf310) all lie in the data block, so on x86-64 these pointers live in
   the mirror of the block (spec R09b) */
#define PART_EM(p)   (*(char **)PSLOT_DATA((char *)(p) + 0x7c))
#define TRAIL_EM(e)  (*(char **)PSLOT_DATA(e))
#define EM_TEX(d)    (*(void **)PSLOT_DATA((char *)(d) + 0x68))
#define EM_TEXL(d)   (*(void **)PSLOT_DATA((char *)(d) + 0x88))
/* a render node (0xc0 bytes: RPoly header, 4 vertices at +0x40). Option B of spec R09b (D33), as seg059 reads it:
   the header pointers are the members of RPoly, the body (the vertices) is shifted by RP_SHIFT (0 on i686, 0x30 on
   x86-64); RP_BODY(o) is the place of the body byte of i686 offset o, RP_SIZE(n) the arena step of a node of i686
   size n (0xc0 -> 0x100 on x86-64), RP_NODE(n) the size asked of rframe_alloc_node (which rounds it to 32) */
#define NODE(n)      ((RPoly *)(n))
#define RP_SHIFT     (PSIZE(RPoly) - 0x20)
#define RP_BODY(o)   ((o) + RP_SHIFT)
#define RP_SIZE(n)   (((n) + RP_SHIFT + 0x1f) & ~0x1f)
#define RP_NODE(n)   ((n) + RP_SHIFT)
/* render arena cursor and base (data block), read as pointers */
#define ARENA_CUR    (*(char **)&g_arena_cursor)
#define ARENA_BASE   (*(char **)&g_node_base)
#define TRAIL_CNT(pl, t) (((int *)&DAT_0089812c))[(pl) * 16 + (t)]
#define VIEW_PTR_A(i)  (&g_cam_obj_a)[i]
#define VIEW_PTR_B(i)  (&g_cam_active)[i]
#define VIEW_MODE(i)   (&g_look_dir)[i]

/* kind of the viewer: *ptrA if set, else *ptrB, else 0 */
static int view_kind(int player)
{
    int *a = VIEW_PTR_A(player);

    if (a == 0) {
        int *b = VIEW_PTR_B(player);
        return b == 0 ? 0 : *b;
    }
    return *a;
}

/* clip outcode of a projected vertex (v[0]=x, v[1]=y, v[3]=w; compared as integers) */
static unsigned char vert_outcode(float *v)
{
    int w = ((int *)v)[3];
    int y, x;
    unsigned char c;

    if (w < 0 || w >= g_clip_zmax)
        return 0x10;
    y = ((int *)v)[1];
    c = 0;
    if (y < 0 || y < g_oc_ymin)
        c = 8;
    else if (y > g_oc_ymax)
        c = 4;
    x = ((int *)v)[0];
    if (x < 0 || x < g_oc_xmin)
        c |= 1;
    else if (x > g_oc_xmax)
        c |= 2;
    return c;
}

/* scans the 600 slots for a free one (life == 0), else returns the one with the smallest life */
/* 0x527350 */
int *particle_alloc_slot(void)
{
    int *oldest = 0;
    int i;
    int *p;

    for (i = 0; i < 600; i++) {
        p = PART(i);
        if (*p == 0)
            return p;
        if (oldest == 0 || *p <= *oldest)
            oldest = p;
    }
    if (oldest == 0)
        oldest = PART(0);
    return oldest;
}

/* spawns a rotated trail quad (skid mark / smoke on the road) for a viewer; returns 0 if it was
   suppressed, 1 otherwise */
/* 0x5273c0 */
int particle_emit_rotated(int *emitter, int player, float a, float b, float c, int count)
{
    int dash;
    int j, idx, m;
    int *slot;
    int *ent;
    int found;
    CC_F32 float cc, x, y;
    CC_F32 float k;
    CC_F32 float rad, ang, s, co;
    CC_F32 float thr;
    CC_F32 double dflt;
    unsigned int dbits[2];

    dash = (view_kind(player) == 1 && g_dash_loaded != 0 && g_local_slot == g_local_slot2
            && g_conntype != 1);
    if (g_glow_disable >= 1)
        return 0;
    if (emitter[0] > 0 && emitter[0] < 0x10 && TRAIL_CNT(player, emitter[0]) > emitter[0x23])
        return 0;
    if (g_glow_disable >= 1 || g_nav_enable_a != 0)
        return 0;
    if ((emitter[0x21] & 0x7fffffff) != 0 && rand_step_keep_arg() > *(float *)&emitter[0x21])
        return 1;
    for (j = 0; j < count; j++) {
        slot = 0;
        found = 0;
        for (idx = 0; idx < 200; idx++) {
            ent = TRAIL(player, idx);
            if (ent[1] == 0) {
                slot = ent;
                break;
            }
        }
        if (slot == 0)
            return 0;
        if ((*(int *)&c & 0x7fffffff) != 0) {
            cc = c;
        } else {
            dbits[0] = 0x00100010;
            dbits[1] = 0x3ef00010;
            dflt = *(double *)dbits;
            cc = (float)dflt;
        }
        x = a / cc;
        y = b / cc;
        k = *(float *)&emitter[0x1f];
        if ((*(int *)&k & 0x7fffffff) != 0) {
            x = (rand_step_keep_arg() * k * 2.0 - k) + x;
            y = (rand_step_keep_arg() * k * 2.0 - k) + y;
        }
        for (m = 0; m < 200; m++) {
            ent = TRAIL(player, m);
            if (ent[1] == 0)
                continue;
            thr = PF(ent, 0x34) * 0.5;
            if (!(fabs(x - PF(ent, 0x2c)) < thr))
                continue;
            if (!(fabs(y - PF(ent, 0x30)) < thr))
                continue;
            if (emitter[0] != 10 || *(int *)TRAIL_EM(ent) != 0xb) {
                found = 1;
                break;
            }
            ent[1] >>= 1;
        }
        if (found)
            continue;
        ent = slot;
        ent[1] = emitter[0x1c] - rand_step() % (unsigned int)(emitter[0x1c] >> 1);
        TRAIL_EM(ent) = (char *)emitter;
        rad = PF(emitter, 0x78);
        rad = rad - rad * 0.5 * rand_step_keep_arg();
        ang = rand_step_keep_arg();
        s = (float)(sin_rev(ang) * rad);
        co = (float)(cos_rev(ang) * rad);
        PF(ent, 0x2c) = x;
        PF(ent, 0x30) = y;
        PF(ent, 0x34) = rad;
        PF(ent, 8) = x - s;
        PF(ent, 0xc) = y + co;
        PF(ent, 0x10) = x + co;
        PF(ent, 0x14) = y + s;
        PF(ent, 0x18) = x + s;
        PF(ent, 0x1c) = y - co;
        PF(ent, 0x20) = x - co;
        PF(ent, 0x24) = y - s;
        ent[10] = emitter[0x20];
        ent[0xe] = dash;
        if (emitter[0] == 4)
            racesnd_play_sfx_0xf_panned(player);
    }
    return 1;
}

/* emitter def fields (0x90-byte records of the table at 0x5bf310) */
#define EI(o) PI(emitter, o)
#define EF(o) PF(emitter, o)
#define EB(o) PB(emitter, o)

/* creates one particle from an emitter def at `pos`; velocity = def speed * (v2 + v1 + v3 terms) with random
   jitter; returns the slot or 0 (suppressed by the frame/mode throttle) */
/* 0x5277d0 */
int *particle_spawn(void *emitter, int *pos, float scale, float *v1, float *v2, float *v3)
{
    int half = g_frame_tick >> 1;
    int skip = (half % (EI(0xc) * 2 + 2) == 0);
    int *p;
    CC_F32 float f1, f2, f3, t;

    if (g_glow_disable == 2 || (g_glow_disable == 1 && (skip & 1)))
        return 0;
    if (half % (EI(0xc) + 1) != 0)
        return 0;
    p = particle_alloc_slot();
    PART_EM(p) = emitter;
    PI(p, 0) = EI(8);
    PI(p, 4) = EI(8);
    PF(p, 8) = 1.0 / PI(p, 4);
    PB(p, 0x79) = (unsigned char)skip;
    PI(p, 0xc) = pos[0];
    PI(p, 0x10) = pos[1];
    PI(p, 0x14) = pos[2];
    f1 = (1.0 + (rand_step_keep_arg() + DAT_0059eef5) * EF(0x20)) * EF(0x14);
    f2 = (1.0 + (rand_step_keep_arg() + DAT_0059eef5) * EF(0x20)) * EF(0x18);
    f3 = (1.0 + (rand_step_keep_arg() + DAT_0059eef5) * EF(0x20)) * EF(0x1c);
    PF(p, 0x18) = f3 * scale * v2[0];
    PF(p, 0x1c) = f3 * scale * v2[1];
    PF(p, 0x20) = f3 * scale * v2[2];
    PF(p, 0x1c) = f1 * scale + PF(p, 0x1c);
    PF(p, 0x18) = f2 * scale * v1[0] + PF(p, 0x18);
    PF(p, 0x1c) = f2 * scale * v1[1] + PF(p, 0x1c);
    PF(p, 0x20) = f2 * scale * v1[2] + PF(p, 0x20);
    PF(p, 0x18) = EF(0x38) * v3[0] + PF(p, 0x18);
    PF(p, 0x1c) = EF(0x38) * v3[1] + PF(p, 0x1c);
    PF(p, 0x20) = EF(0x38) * v3[2] + PF(p, 0x20);
    t = EF(0x44) * EF(0x4c);
    t = rand_step_keep_arg() * t;
    PF(p, 0x24) = EF(0x44) + t;
    PF(p, 0x28) = PF(p, 0x24);
    PF(p, 0x2c) = EF(0x48) * scale;
    PF(p, 0x30) = rand_step_keep_arg();
    PF(p, 0x34) = EF(0x34) * scale;
    PF(p, 0x38) = cc_cos(PF(p, 0x30) * DAT_0059eefd);
    PF(p, 0x3c) = cc_sin(PF(p, 0x30) * DAT_0059eefd);
    PF(p, 0x40) = rand_step_keep_arg();
    PI(p, 0x44) = EI(0x24);
    PI(p, 0x48) = EI(0x28);
    PI(p, 0x4c) = EI(0x2c);
    PB(p, 0x7a) = 0;
    PI(p, 0x50) = EI(0x50);
    if ((EB(0x5b) | EB(0x5a) | EB(0x59) | EB(0x58)) != 0) {
        CC_F32 float fb;

        fb = EB(0x5b);
        PB(p, 0x53) -= (unsigned char)cc_fistp(rand_step_keep_arg() * fb);
        fb = EB(0x5a);
        PB(p, 0x52) -= (unsigned char)cc_fistp(rand_step_keep_arg() * fb);
        fb = EB(0x59);
        PB(p, 0x51) -= (unsigned char)cc_fistp(rand_step_keep_arg() * fb);
        fb = EB(0x58);
        PB(p, 0x50) -= (unsigned char)cc_fistp(rand_step_keep_arg() * fb);
    }
    PB(p, 0x78) = EB(0x60);
    PB(p, 0x74) = 0;
    PB(p, 0x75) = 0;
    PB(p, 0x76) = 0;
    PB(p, 0x77) = 0;
    if ((PI(p, 0x18) & 0x7fffffff) == 0 && (PI(p, 0x1c) & 0x7fffffff) == 0 && (PI(p, 0x20) & 0x7fffffff) == 0)
        PI(p, 0) = 0;
    return p;
}

/* a particle that dies with child count (+0x7a) spawns that many children of its own emitter,
   with the life halved */
/* 0x527bc0 */
void particle_spawn_children(int *p)
{
    float dir[3], up[3];
    int i;
    int *child;

    memcpy(up, &DAT_008981ac, sizeof(up));
    if ((PI(p, 0x18) & 0x7fffffff) != 0 || (PI(p, 0x1c) & 0x7fffffff) != 0 || (PI(p, 0x20) & 0x7fffffff) != 0) {
        vec3_normalize((float *)((char *)p + 0x18), dir);
        for (i = 0; i < PB(p, 0x7a); i++) {
            child = particle_spawn(PART_EM(p), (int *)((char *)p + 0xc),
                                   rand_step_keep_arg() * DAT_0059ef05 + DAT_0059ef0d,
                                   dir, up, (float *)((char *)p + 0x18));
            if (child != 0) {
                PB(child, 0x7a) = 0;
                *child = *child >> 1;
            }
        }
    }
}

/* fan of sparks from a car towards (x, y, z); amount (<20) scales the emitter count */
/* 0x527c90 */
void particle_emit_directed_spray(Car *car, float x, float y, float z, float amount)
{
    int count = DAT_005bf4c4;
    CC_F32 float base[3];
    float pos[3], dir[3], v1[3], v2[3], jit[3];
    CC_F32 float prod;
    int i, k;
    int *p;

    memcpy(v2, &DAT_008981b8, sizeof(v2));
    if (*(int *)&amount < 0x41a00000) {
        prod = count * amount;
        k = cc_fistp(DAT_0059ef15);
        count = cc_fistp(prod / k);
    }
    *(int *)&base[0] = PI(car, 0x14);
    *(int *)&base[1] = PI(car, 0x18);
    *(int *)&base[2] = PI(car, 0x1c);
    *(int *)&pos[0] = *(int *)&x;
    *(int *)&pos[1] = *(int *)&y;
    *(int *)&pos[2] = *(int *)&z;
    memcpy(dir, (char *)car + 0x14, sizeof(dir));
    vmath_vec3_normalize(dir);
    memcpy(v1, dir, sizeof(v1));
    dir[0] = pos[0] - PF(car, 8);
    dir[1] = pos[1] - PF(car, 0xc);
    dir[2] = pos[2] - PF(car, 0x10);
    if ((*(int *)&dir[0] & 0x7fffffff) != 0 || (*(int *)&dir[1] & 0x7fffffff) != 0 || (*(int *)&dir[2] & 0x7fffffff) != 0)
        vmath_vec3_normalize(dir);
    memcpy(v2, dir, sizeof(v2));
    for (i = 0; i < count; i++) {
        jit[0] = rand_step_keep_arg() * DAT_0059ef1d + base[0] + DAT_0059ef25;
        jit[1] = rand_step_keep_arg() * DAT_0059ef1d + base[1] + DAT_0059ef25;
        jit[2] = rand_step_keep_arg() * DAT_0059ef1d + base[2] + DAT_0059ef25;
        p = particle_spawn(EMITTER(3), (int *)pos, rand_step_keep_arg() * DAT_0059ef2d + DAT_0059ef35,
                           v1, v2, jit);
        if (p != 0) {
            int life = *p;

            *p = *p - rand_step() % (unsigned int)(life >> 1);
            PB(p, 0x7a) = (unsigned char)(rand_step() % 3);
        }
    }
}

/* one particle of emitter kind at (x, y, z), spin direction randomly flipped */
/* 0x527e80 */
void particle_emit_random_spin(int kind, float x, float y, float z)
{
    int sign = (rand_step() & 1) ? 1 : -1;
    int pos[3];
    float zero_a[3], zero_b[3], zero_c[3];
    int *p;

    if (kind != 0 && (kind != 10 || (g_render_flags & 1) == 0)) {
        pos[0] = *(int *)&x;
        pos[1] = *(int *)&y;
        pos[2] = *(int *)&z;
        zero_a[0] = zero_a[1] = zero_a[2] = 0.0f;
        zero_b[0] = zero_b[1] = zero_b[2] = 0.0f;
        zero_c[0] = zero_c[1] = zero_c[2] = 0.0f;
        p = particle_spawn(EMITTER(kind), pos, 1.0f, zero_b, zero_a, zero_c);
        if (p != 0)
            PF(p, 0x34) = sign * PF(p, 0x34);
    }
}

/* dust/smoke whose size depends on the car speed (clamped 0..1) */
/* 0x527f60 */
void particle_emit_speed_scaled(Car *car, float x, float y, float z, float amount)
{
    float vel[3];
    int pos[3];
    CC_F32 float s, c, sc;
    int *p;

    memcpy(vel, (char *)car + 0x14, sizeof(vel));
    pos[0] = *(int *)&x;
    pos[1] = *(int *)&y;
    pos[2] = *(int *)&z;
    s = vec3_length(vel) * DAT_0059ef3d;
    if (s >= 0.0f) {
        c = s;
        if (s > 1.0f)
            c = 1.0f;
    } else {
        c = 0.0f;
    }
    s = 1.0 - c;
    sc = s * amount;
    p = particle_spawn(&DAT_005bfb80, pos, sc, &g_zero_vec, &g_zero_vec, vel);
    if (p != 0) {
        *p = cc_fistp(*p * sc);
        PF(p, 0x48) = (1.0 - sc) * DAT_0059ef45;
        PF(p, 0x44) = sc * DAT_0059ef4d;
        PF(p, 0x34) = (DAT_0059ef55 - sc) * PF(p, 0x34);
        if (rand_step() & 1)
            PF(p, 0x34) = PF(p, 0x34) * DAT_0059ef5d;
        if (rand_step() & 1)
            PF(p, 0x44) = PF(p, 0x44) * DAT_0059ef5d;
        PF(p, 0x18) = PF(p, 0x18) + DAT_0059ef61;
        PF(p, 0x20) = DAT_0059ef61 + PF(p, 0x20);
    }
}

/* two bursts at (x, y, z) (emitters 0x5bf820 / 0x5bf700), sometimes a spray and a third puff */
/* 0x528090 */
void particle_emit_double_burst(Car *car, float x, float y, float z)
{
    float vel[3];
    float pos[3];
    float zero_a[3], zero_b[3], zero_c[3];
    CC_F32 float sz;
    int *p;
    int ph;

    memcpy(vel, (char *)car + 0x14, sizeof(vel));
    *(int *)&pos[0] = *(int *)&x;
    *(int *)&pos[1] = *(int *)&y;
    *(int *)&pos[2] = *(int *)&z;
    zero_a[0] = zero_a[1] = zero_a[2] = 0.0f;
    zero_b[0] = zero_b[1] = zero_b[2] = 0.0f;
    zero_c[0] = zero_c[1] = zero_c[2] = 0.0f;
    particle_spawn(&DAT_005bf820, (int *)pos, 1.0f, zero_b, zero_a, zero_c);
    particle_spawn(&DAT_005bf700, (int *)pos, 1.0f, zero_b, zero_a, zero_c);
    if (g_frame_tick % 0x30 < 8) {
        if (rand_step() & 1) {
            CC_F32 float q[3];

            *(int *)&q[0] = *(int *)&x;
            *(int *)&q[1] = *(int *)&y;
            *(int *)&q[2] = *(int *)&z;
            particle_emit_directed_spray(car, q[0], q[1], q[2], 20.0f);
        }
    }
    if ((rand_step() & 7) != 0) {
        ph = g_frame_tick % 0x30;
        sz = ph * DAT_0059ef65;
        zero_c[0] = vel[0] * DAT_0059ef6d;
        zero_c[1] = vel[1] * DAT_0059ef6d;
        zero_c[2] = DAT_0059ef6d * vel[2];
        p = particle_spawn(&DAT_005bf790, (int *)pos, sz, zero_b, zero_a, zero_c);
        if (p != 0)
            PI(p, 0x40) = 0;
    }
}

/* count particles of emitter `type` at (x, y, z) along the car velocity; type 14 re-rotates v2 each time */
/* 0x528200 */
void particle_emit_for_type(Car *car, float x, float y, float z, int type, float scale, float wx, float wy, float wz)
{
    int count = PI(EMITTER(type), 4);
    CC_F32 float sign = 1.0f;
    float half[3], dir[3], v1[3], v2[3];
    int pos[3];
    int i;
    int *p;

    if (type != 0 && (type != 10 || (g_render_flags & 1) == 0)) {
        count = cc_fistp(count * scale);
        half[0] = PF(car, 0x14) * DAT_0059ef71;
        half[1] = PF(car, 0x18) * DAT_0059ef71;
        half[2] = DAT_0059ef71 * PF(car, 0x1c);
        memcpy(dir, (char *)car + 0x14, sizeof(dir));
        vmath_vec3_normalize(dir);
        memcpy(v1, dir, sizeof(v1));
        *(int *)&v2[0] = *(int *)&wx;
        *(int *)&v2[1] = *(int *)&wy;
        *(int *)&v2[2] = *(int *)&wz;
        pos[0] = *(int *)&x;
        pos[1] = *(int *)&y;
        pos[2] = *(int *)&z;
        {
            CC_F32 double sg;
            unsigned int bits[2];

            if ((rand_step() & 1) != 0) {
                bits[0] = 0;
                bits[1] = 0x3ff00000;
            } else {
                bits[0] = 0;
                bits[1] = 0xbff00000;
            }
            sg = *(double *)bits;
            sign = (float)sg;
        }
        for (i = 0; i < count; i++) {
            p = particle_spawn(EMITTER(type), pos, scale, v1, v2, half);
            if (p != 0)
                PF(p, 0x34) = PF(p, 0x34) * sign;
            if (type == 0xe) {
                CC_F32 float ax, az;

                *(int *)&v2[0] = *(int *)&wx;
                *(int *)&v2[1] = *(int *)&wy;
                *(int *)&v2[2] = *(int *)&wz;
                az = rand_step_keep_arg() * DAT_0059ef75 + DAT_0059ef7d;
                ax = rand_step_keep_arg() * DAT_0059ef75 + DAT_0059ef7d;
                vmath_rotate_vec3_by_axes(v2, ax, 0.0f, az);
            }
        }
    }
}

/* wheel (0..3) emitter of type: amount scaled by the car speed ratio, spin sign by the side */
/* 0x5283a0 */
void particle_emit_scaled_by_speed(Car *car, int wheel, int type)
{
    CC_F32 float sc = 1.0f;
    int count = PI(EMITTER(type), 4);
    CC_F32 float sign = 1.0f;
    float vel[3], v3[3], v2[3], pos[3];
    int *p;

    if (type != 0 && ((g_render_flags & 1) == 0 || type != 10)) {
        if ((PI(EMITTER(type), 0x10) & 0x7fffffff) != 0) {
            sc = PF(car, 0x19c) / PF(EMITTER(type), 0x10);
            if (type != 0xc && PI(car, 0x4e4) != 0 && wheel > 1)
                sc = sc + DAT_0059ef85;
            if (sc > 1.0f)
                sc = 1.0f;
        }
        v3[0] = PF(car, 0x14) * DAT_0059ef85;
        v3[1] = PF(car, 0x18) * DAT_0059ef85;
        v3[2] = DAT_0059ef85 * PF(car, 0x1c);
        memcpy(vel, (char *)car + 0x14, sizeof(vel));
        vmath_vec3_normalize(vel);
        if (wheel == 0 || wheel == 3) {
            v2[0] = -PF(car, 0x34);
            v2[1] = -PF(car, 0x38);
            v2[2] = -PF(car, 0x3c);
            sign = -1.0f;
        } else {
            memcpy(v2, (char *)car + 0x34, sizeof(v2));
            sign = 1.0f;
        }
        memcpy(pos, (char *)car + wheel * 0x50 + 0x2f0, sizeof(pos));
        if (wheel <= 1) {
            sc = sc * DAT_0059ef85;
            pos[0] = pos[0] - PF(car, 0x14) * DAT_0059ef89;
            pos[1] = pos[1] - PF(car, 0x18) * DAT_0059ef89;
            pos[2] = pos[2] - DAT_0059ef89 * PF(car, 0x1c);
        }
        while (--count != -1) {
            p = particle_spawn(EMITTER(type), (int *)pos, sc, vel, v2, v3);
            if (p != 0)
                PF(p, 0x34) = PF(p, 0x34) * sign;
        }
    }
}

/* per viewer: counts the live trail entries per emitter type, sets each entry's alpha from its
   remaining life and ages it. Returns the last loop index (the original leaves it in EAX). */
/* 0x5285b0 */
int particle_age_trail_entries(int player)
{
    int i;
    int *e;

    for (i = 0; i < 200; i++) {
        e = TRAIL(player, i);
        if (e[1] != 0) {
            int total = PI(TRAIL_EM(e), 0x70);
            int alpha = PB(TRAIL_EM(e), 0x83);
            int type = *(int *)TRAIL_EM(e);

            if (type > 0 && type < 0x10)
                TRAIL_CNT(player, type)++;
            PB(e, 0x2b) = (unsigned char)((alpha * e[1]) / total);
            e[1]--;
            if (PB(e, 0x2b) == 0)
                e[1] = 0;
        }
    }
    return 199;
}

/* per-frame update of the 600 particles (the physics half only runs every other frame);
   returns 599 like the original (loop counter left in EAX) */
/* 0x5286b0 */
int particle_update_all(void)
{
    int odd = g_frame_tick & 1;
    int i;
    int *p;

    if (odd) {
        memclear(&DAT_0089812c, 0x80);
        particle_age_trail_entries(0);
        if (g_conntype == 1)
            particle_age_trail_entries(1);
    }
    for (i = 0; i < 600; i++) {
        p = PART(i);
        if (*p != 0) {
            float *vel = (float *)((char *)p + 0x18);
            float *pos = (float *)((char *)p + 0xc);

            if (odd) {
                char *e = PART_EM(p);
                float damp = PF(e, 0x3c);
                unsigned char *col = (unsigned char *)p + 0x50;
                int elapsed = PI(p, 4) - PI(p, 0);
                float f = elapsed * PF(p, 8);

                if ((PI(p, 0x34) & 0x7fffffff) != 0) {
                    if (PI(e, 0x40) != 0) {
                        float a = fabs(PF(p, 0x34));

                        if (PF(p, 0x30) > 0.25) {
                            PF(p, 0x34) = -a;
                        } else if (PF(p, 0x30) >= -0.25) {
                            PF(p, 0x34) = PF(p, 0x34);
                        } else {
                            PF(p, 0x34) = a;
                        }
                    }
                    PF(p, 0x30) = PF(p, 0x34) + PF(p, 0x30);
                    PF(p, 0x38) = cc_cos(PF(p, 0x30) * DAT_0059ef9d);
                    PF(p, 0x3c) = cc_sin(PF(p, 0x30) * DAT_0059ef9d);
                    PF(p, 0x34) = PF(p, 0x34) * damp;
                }
                PF(p, 0x24) = PF(p, 0x2c) * f + PF(p, 0x28);
                if ((g_frame_tick & 2) != 0) {
                    if ((PI(p, 0x44) & 0x7fffffff) != 0) {
                        CC_F32 float cs, sn;

                        cs = cc_cos(PF(p, 0x40) * DAT_0059ef9d);
                        sn = cc_sin(PF(p, 0x40) * DAT_0059ef9d);
                        PF(p, 0x18) = sn * PF(p, 0x48) + PF(p, 0x18);
                        PF(p, 0x20) = cs * PF(p, 0x48) + PF(p, 0x20);
                        PF(p, 0x4c) = PF(p, 0x4c) * damp;
                        PF(p, 0x44) = PF(p, 0x44) * damp;
                        PF(p, 0x48) = PF(p, 0x4c) + PF(p, 0x48);
                        PF(p, 0x40) = PF(p, 0x44) + PF(p, 0x40);
                    }
                    if (PI(e, 0x54) != 0) {
                        col[3] = PB(e, 0x53) - (unsigned char)cc_fistp(PB(e, 0x57) * f);
                        col[2] = PB(e, 0x52) - (unsigned char)cc_fistp(PB(e, 0x56) * f);
                        col[1] = PB(e, 0x51) - (unsigned char)cc_fistp(PB(e, 0x55) * f);
                        col[0] = PB(e, 0x50) - (unsigned char)cc_fistp(PB(e, 0x54) * f);
                    }
                }
                vel[1] = PF(e, 0x30) + vel[1];
                vel[0] = vel[0] * damp;
                vel[1] = vel[1] * damp;
                vel[2] = vel[2] * damp;
                *p = *p - 1;
                if (col[3] == 0)
                    *p = 0;
                if (PB(p, 0x7a) != 0 && *p == 0)
                    particle_spawn_children(p);
            }
            pos[0] = vel[0] * DAT_0059efa5 + pos[0];
            pos[1] = vel[1] * DAT_0059efa5 + pos[1];
            pos[2] = DAT_0059efa5 * vel[2] + pos[2];
        }
    }
    return 599;
}

/* loads the particle textures (SP/SN/SL%02d) of the 16 emitter types into the records at
   0x87f5ec / 0x87f6ac; returns 15 (last loop index, left in EAX by the original) */
/* 0x528a20 */
int particle_load_textures(void *archive)
{
    char name[256];
    int i;
    char *def;

    memclear(&DAT_0087f5ec, 0xc0);
    memclear(&DAT_0087f6ac, 0xc0);
    for (i = 0; i < 16; i++) {
        def = EMITTER(i);
        EM_TEX(def) = 0;
        EM_TEXL(def) = 0;
        main_poll_load_abort();
        if (PI(def, 4) != 0) {
            if (i == 0xc && g_track == 4) {
                if (g_opt_mir != 0)
                    sprintf(name, "CHBN");
                else
                    sprintf(name, "CHBD");
            } else {
                if (g_opt_mir != 0)
                    sprintf(name, "SN%02d", i);
                else
                    sprintf(name, "SP%02d", i);
            }
            texture_load_named_texture(archive, name, 0x20, (char *)&DAT_0087f5ec + i * 12, 0);
            EM_TEX(def) = (char *)&DAT_0087f5ec + i * 12;
        }
        if (PI(def, 0x6c) != 0) {
            sprintf(name, "SL%02d", i);
            texture_load_named_texture(archive, name, 0x20, (char *)&DAT_0087f6ac + i * 12, 0);
            EM_TEXL(def) = (char *)&DAT_0087f6ac + i * 12;
        }
    }
    return 15;
}

/* clears particles, trail entries and counters; sets the default colours of two emitter defs */
/* 0x528c20 */
void particle_reset_all_a(void)
{
    memclear(PART(0), 0x12c00); DATA_CLEARED(PART(0), 0x12c00);
    memclear(TRAIL(0, 0), 24000); DATA_CLEARED(TRAIL(0, 0), 24000);
    if ((g_render_flags & 8) != 0) {
        DAT_005bf752 = 0x7f;
        DAT_005bf751 = 0x7f;
        DAT_005bf750 = 0x7f;
        DAT_005bf757 = 0x7f;
        DAT_005bf756 = 0;
        DAT_005bf755 = 0x3f;
        DAT_005bf754 = 0x7f;
        DAT_005bf753 = 0x7f;
    }
    if (g_track == 4) {
        DAT_005bfa2a = 0;
        DAT_005bfa29 = 0;
        DAT_005bfa28 = 0;
        DAT_005bfa2b = 0;
    } else {
        DAT_005bfa2a = 0;
        DAT_005bfa29 = 0x7f;
        DAT_005bfa2b = 0;
        DAT_005bfa28 = 0xff;
    }
    memclear(&DAT_0089812c, 0x80);
}

/* clears particles, trail entries and counters */
/* 0x528ce0 */
void particle_reset_all_b(void)
{
    memclear(PART(0), 0x12c00); DATA_CLEARED(PART(0), 0x12c00);
    memclear(TRAIL(0, 0), 24000); DATA_CLEARED(TRAIL(0, 0), 24000);
    memclear(&DAT_0089812c, 0x80);
}

/* clears the 600 particles */
/* 0x528d20 */
void particle_clear_particles(void)
{
    memclear(PART(0), 0x12c00); DATA_CLEARED(PART(0), 0x12c00);
}

/* builds the projected quads (4 vertices, node of 0xc0 bytes) of the live trail entries of one viewer */
/* 0x528d40 */
void particle_build_view_data(int *view)
{
    int player = view[1];
    Car *car = camera_get_target_car(player);
    int use_dash;
    int kind;
    int i, k;
    float m[9];
    CC_F32 float v[3];
    float corner[4][3];
    int *e;
    int *node;
    int color;

    use_dash = (view_kind(player) == 1);
    if (g_dash_loaded == 0 || car != g_car_ptrs_all[g_local_slot] || g_conntype == 1)
        use_dash = 0;
    kind = view_kind(player);
    if (kind == 8)
        return;
    if (kind == 0xe)
        return;
    if (kind == 0x12)
        return;
    if (use_dash != 0) {
        int mode = VIEW_MODE(player);

        if (mode == 1 || mode == 2 || mode == 3)
            return;
        v[0] = 0.25f;
        v[1] = 0.25f;
        v[2] = 0.0f;
        mat3_mul((float *)((char *)car + 0x34), (float *)(view + 0x11), m);
    }
    for (i = 0; i < 200; i++) {
        e = TRAIL(player, i);
        if (e[1] == 0)
            continue;
        memcpy(corner[0], &e[2], sizeof(corner[0]));
        memcpy(corner[1], &e[4], sizeof(corner[1]));
        memcpy(corner[2], &e[6], sizeof(corner[2]));
        memcpy(corner[3], &e[8], sizeof(corner[3]));
        if (use_dash != 0) {
            if (e[0xe] == 0)
                continue;
            for (k = 0; k < 4; k++)
                corner[k][2] = 1.0f;
            for (k = 0; k < 4; k++) {
                CC_F32 float a, b, c;

                corner[k][1] = corner[k][1] * DAT_0059efcd;
                corner[k][0] = corner[k][0] * DAT_0059efcd;
                corner[k][0] = v[0] + corner[k][0];
                corner[k][1] = v[1] + corner[k][1];
                corner[k][2] = v[2] + corner[k][2];
                a = corner[k][0];
                b = corner[k][1];
                c = corner[k][2];
                corner[k][0] = a * m[0] + b * m[3] + c * m[6];
                corner[k][1] = a * m[1] + b * m[4] + c * m[7];
                corner[k][2] = a * m[2] + b * m[5] + c * m[8];
            }
        } else {
            if (e[0xe] != 0)
                continue;
        }
        if (rframe_alloc_node(&node, RP_NODE(0xc0)) == 0)
            return;
        color = e[10];
        PS(node, 4) = 0;
        PS(node, 6) = PS(TRAIL_EM(e), 0x74);
        NODE(node)->verts[0] = (char *)node + RP_BODY(0x40);
        NODE(node)->verts[1] = (char *)node + RP_BODY(0x60);
        NODE(node)->verts[2] = (char *)node + RP_BODY(0x80);
        NODE(node)->verts[3] = (char *)node + RP_BODY(0xa0);
        NODE(node)->mat = EM_TEXL(TRAIL_EM(e));
        for (k = 0; k < 4; k++) {
            float *vx = (float *)((char *)node + RP_BODY(0x40) + k * 0x20);

            vx[0] = corner[k][0] * g_lens_x + g_proj_ox;
            vx[1] = corner[k][1] * g_lens_y + g_proj_oy;
            ((int *)vx)[2] = 0;
            ((int *)vx)[3] = 0x3f7fff00;
            ((unsigned char *)vx)[0x14] = vert_outcode(vx);
            ((int *)vx)[4] = color;
        }
    }
}

/* projects the live particles of a view (view = viewer record, m = 3x3 view matrix, offset at view+0x38),
   emits a 4-vertex quad node (0xc0 bytes) per visible particle in the frame arena and returns the node list */
/* 0x529580 */
RList particle_render_view(int *view, float *m)
{
    int count = 0;
    int player = view[1];
    float off[3];
    int is_mode1;
    int *cur;
    int i;
    RList out;

    memcpy(off, (char *)view + 0x38, sizeof(off));
    is_mode1 = (VIEW_MODE(player) == 1);
    cur = (int *)ARENA_CUR;
    if ((int)(ARENA_CUR + 600 * RP_SIZE(0xc0) - ARENA_BASE) <= g_node_limit) {     /* 0x1c200 on i686 */
        for (i = 0; i < 600; i++) {
            int *p = PART(i);
            float pos[3], q[3], vtx[6];
            CC_F32 float sx, sy, T5e, T62;
            CC_F32 float X, Y;
            CC_F32 float invz;
            unsigned char *pc;
            char *em;
            int rot, color;
            unsigned char *flags = (unsigned char *)&vtx[5];
            float *va, *vb, *vc, *vd;

            memcpy(pos, (char *)p + 0xc, sizeof(pos));
            sx = PF(p, 0x24) * g_lens_x;
            sy = PF(p, 0x24) * g_lens_y;
            pc = (unsigned char *)p + 0x74 + player * 2 + (view[0] == 1);
            if (g_glow_disable == 1 && (PB(p, 0x79) & 1) != 0) {
                *pc = 0;
                continue;
            }
            if (*p == 0) {
                *pc = 0;
                continue;
            }
            q[0] = pos[0] * m[0] + pos[1] * m[3] + pos[2] * m[6];
            q[1] = pos[0] * m[1] + pos[1] * m[4] + pos[2] * m[7];
            q[2] = pos[0] * m[2] + pos[1] * m[5] + pos[2] * m[8];
            q[0] = q[0] + off[0];
            q[1] = q[1] + off[1];
            q[2] = q[2] + off[2];
            em = PART_EM(p);
            if (*(int *)&q[2] < 0x3f800000 || !(PF(em, 0x64) * (&DAT_005bf300)[g_cfg_7c3d3c] >= q[2])) {
                *pc = 0;
                continue;
            }
            if ((*(int *)&q[2] & 0x7fffffff) == 0)
                *(int *)&q[2] = 0x37800080;
            invz = 1.0f / q[2];
            vtx[0] = g_lens_x * invz * q[0] + g_proj_ox;
            vtx[1] = g_lens_y * invz * q[1] + g_proj_oy;
            *(int *)&vtx[2] = *(int *)&q[2];
            vtx[3] = invz;
            *flags = vert_outcode(vtx);
            rot = PI(em, 0x6c);
            if (rot != 0 && is_mode1 == 0 && *flags == 0 && view[0] == 0 && *(int *)&q[2] < 0x40400000) {
                float c3[3];

                memcpy(c3, q, sizeof(c3));
                if (particle_emit_rotated((int *)em, view[1], c3[0], c3[1], c3[2], rot) != 0) {
                    *pc = 0;
                    *p = 0;
                    continue;
                }
            }
            va = (float *)((char *)cur + RP_BODY(0x40));
            vb = (float *)((char *)cur + RP_BODY(0x60));
            vc = (float *)((char *)cur + RP_BODY(0x80));
            vd = (float *)((char *)cur + RP_BODY(0xa0));
            color = PI(p, 0x50);
            if (!(1.0 > q[2])) {
                CC_F32 float inv = 1.0f / q[2];

                sx = cc_fistp(sx * inv);
                sy = cc_fistp(sy * inv);
            }
            PS(cur, 4) = 0;
            NODE(cur)->next = (RPoly *)((char *)cur + RP_SIZE(0xc0));
            PS(cur, 6) = PS(em, 0x5c);
            NODE(cur)->mat = EM_TEX(em);
            NODE(cur)->verts[0] = va;
            NODE(cur)->verts[1] = vb;
            NODE(cur)->verts[2] = vc;
            NODE(cur)->verts[3] = vd;
            cur[7] = *(int *)&vtx[2];
            ((int *)va)[2] = *(int *)&vtx[2];
            ((int *)vb)[2] = *(int *)&vtx[2];
            ((int *)vc)[2] = *(int *)&vtx[2];
            ((int *)vd)[2] = *(int *)&vtx[2];
            ((int *)va)[3] = *(int *)&vtx[3];
            ((int *)vb)[3] = *(int *)&vtx[3];
            ((int *)vc)[3] = *(int *)&vtx[3];
            ((int *)vd)[3] = *(int *)&vtx[3];
            ((int *)va)[4] = color;
            ((int *)vb)[4] = color;
            ((int *)vc)[4] = color;
            ((int *)vd)[4] = color;
            X = vtx[0];
            Y = vtx[1];
            if (PB(p, 0x78) == 0) {
                T5e = PF(p, 0x38) * sx;
                T62 = PF(p, 0x3c) * sy;
                va[0] = X - T62;
                va[1] = Y + T5e;
                vb[0] = X + T5e;
                vb[1] = Y + T62;
                vc[0] = X + T62;
                vc[1] = Y - T5e;
                vd[0] = X - T5e;
                vd[1] = Y - T62;
            } else {
                float *t = (float *)((char *)p + 0x54 + player * 16 + (view[0] == 1 ? 8 : 0));

                if (sx >= DAT_0059eff1) {
                    if (sx > 1.0f)
                        sx = 1.0f;
                } else {
                    sx = DAT_0059eff1;
                }
                if (sy >= DAT_0059eff1) {
                    if (sy > 1.0f)
                        sy = 1.0f;
                } else {
                    sy = DAT_0059eff1;
                }
                if (*pc != 0) {
                    va[0] = t[0];
                    vb[0] = va[0];
                    va[1] = t[1];
                    vb[1] = va[1];
                    vc[0] = X + sx;
                    vc[1] = Y + sy;
                    vd[0] = X - sx;
                    vd[1] = Y - sy;
                    t[0] = (X + t[0]) * DAT_0059eff1;
                    t[1] = (Y + t[1]) * DAT_0059eff1;
                    *pc = 1;
                } else {
                    *(int *)&va[0] = *(int *)&X;
                    *(int *)&va[1] = *(int *)&Y;
                    vb[0] = X + sx;
                    vb[1] = Y - sy;
                    vc[0] = X + sx;
                    vc[1] = Y + sy;
                    *(int *)&vd[0] = *(int *)&X;
                    vd[1] = Y + sy;
                    *(int *)&t[0] = *(int *)&X;
                    *(int *)&t[1] = *(int *)&Y;
                    *pc = 1;
                }
            }
            ((unsigned char *)va)[0x14] = vert_outcode(va);
            ((unsigned char *)vb)[0x14] = vert_outcode(vb);
            ((unsigned char *)vc)[0x14] = vert_outcode(vc);
            ((unsigned char *)vd)[0x14] = vert_outcode(vd);
            cur = (int *)((char *)cur + RP_SIZE(0xc0));
            count++;
        }
        if (count != 0) {
            int *head;

            cur = (int *)((char *)cur - RP_SIZE(0xc0));
            head = (int *)ARENA_CUR;
            ARENA_CUR = (char *)head + count * RP_SIZE(0xc0);
            ARENA_CUR = (char *)(((uintptr_t)ARENA_CUR + 0x1f) & ~(uintptr_t)0x1f);
            if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit)
                fatal_error("Render_GetTm() raM out of raN\n");
            out.head = (RPoly *)head;
            out.tail = (RPoly *)cur;
            NODE(cur)->next = NULL;
            return out;
        }
    }
    out = g_empty_list;
    return out;
}

/* when the viewer's camera mode changed (or the viewer asks for it), forgets the cached per-view
   draw flags of the 600 particles */
/* 0x529e60 */
void particle_reset_view_cache(unsigned int view)
{
    unsigned int mode = camera_get_mode(view);
    int i;

    if (VIEW_MODE(view) == 1)
        mode = mode & 0xff000000;
    if (mode != (&DAT_0087f5e4)[view] || (&g_cam_dirty)[view] != 0) {
        for (i = 0; i < 600; i++) {
            (&DAT_0087f7e0)[view * 2 + i * 0x80] = 0;
            (&DAT_0087f7e1)[view * 2 + i * 0x80] = 0;
        }
    }
    (&DAT_0087f5e4)[view] = mode;
}

/* draws the particles of a view: reset the cache, build the quad list, depth-sort it in */
/* 0x529f00 */
void particle_draw_view(int *view)
{
    RList list;

    if (g_glow_disable != 2) {
        particle_reset_view_cache(view[1]);
        list = particle_render_view(view, (float *)(view + 0x11));
        zsort_insert_sorted_near(list.head, DAT_0086fa98);
    }
}

/* returns the quad list of a view: the empty list in modes >= 1, else the frame list (building the particle
   quads first for the main view) */
/* 0x529f50 */
RList particle_get_view_pos(int *view)
{
    RList r;

    if (g_glow_disable >= 1) {
        r = g_empty_list;
    } else {
        rframe_clear_list();
        if (view[0] == 0)
            particle_build_view_data(view);
        r = rframe_get_list();
    }
    return r;
}
