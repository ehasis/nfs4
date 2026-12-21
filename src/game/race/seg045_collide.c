/* seg045: box-vs-box / box-vs-plane collision (collide_*). Rigid body = raw struct at +0..+0x1e0:
   +8 pos, +0x14 vel, +0x20 mass, +0x34 axes (3x3), +0x58 angvel, +0x64 inertia, +0x90 half extents. */
#include "nfs4.h"
#include <math.h>

#define BF(p, off) (*(float *)((char *)(p) + (off)))   /* float field of a body */
#define BI(p, off) (*(int *)((char *)(p) + (off)))
#define BB(p, off) (*(unsigned char *)((char *)(p) + (off)))
#define BP(p, off) (*(char **)PSLOT(Car, p, off))             /* pointer field of a body (car, copter, prop): PSLOT */

/* shared probe state, filled by collide_resolve_obb_pair / the probe functions */


/* out[j] = v0*m[j] + v1*m[3+j] + v2*m[6+j] (row vector times 3x3, the original's inline macro) */
static void xform3(float *v, float *m, float *out)
{
    CC_F32 float t0 = v[0] * m[0] + v[1] * m[3] + v[2] * m[6];
    CC_F32 float t1 = v[0] * m[1] + v[1] * m[4] + v[2] * m[7];
    CC_F32 float t2 = v[0] * m[2] + v[1] * m[5] + v[2] * m[8];
    out[0] = t0; out[1] = t1; out[2] = t2;
}

/* b's face probe (sx,sy,sz in -1..1 scaled by b's half extents) inside a's box; sets normal/point */
/* 0x459ee0 */
int collide_probe_b_face_in_a(void *a, void *b, int sx, int sy, int sz)
{
    (&g_pt)[0] = (sy * DAT_006813f8 + sx * g_bext) + sz * DAT_006813fc + (&g_rel_a)[0];
    (&g_pt)[1] = (sx * DAT_00681400 + sy * DAT_00681404) + sz * DAT_00681408 + (&g_rel_a)[1];
    (&g_pt)[2] = (sx * DAT_0068140c + sy * DAT_00681410) + sz * DAT_00681414 + (&g_rel_a)[2];
    if ((&g_pt)[2] > BF(a, 0x98) || -BF(a, 0x98) > (&g_pt)[2] ||
        (&g_pt)[0] > BF(a, 0x90) || -BF(a, 0x90) > (&g_pt)[0] ||
        (&g_pt)[1] > BF(a, 0x94) || -BF(a, 0x94) > (&g_pt)[1])
        return 0;
    (&g_normal)[0] = sx * BF(b, 0x34) + sy * BF(b, 0x40) + sz * BF(b, 0x4c);
    (&g_normal)[1] = sx * BF(b, 0x38) + sy * BF(b, 0x44) + sz * BF(b, 0x50);
    (&g_normal)[2] = sx * BF(b, 0x3c) + sy * BF(b, 0x48) + sz * BF(b, 0x54);
    (&g_contact)[0] = BF(b, 0x34) * BF(b, 0x90) * sx + BF(b, 8) + BF(b, 0x40) * BF(b, 0x94) * sy + BF(b, 0x4c) * BF(b, 0x98) * sz;
    (&g_contact)[1] = BF(b, 0x38) * BF(b, 0x90) * sx + BF(b, 0xc) + BF(b, 0x44) * BF(b, 0x94) * sy + BF(b, 0x50) * BF(b, 0x98) * sz;
    (&g_contact)[2] = BF(b, 0x3c) * BF(b, 0x90) * sx + BF(b, 0x10) + BF(b, 0x48) * BF(b, 0x94) * sy + BF(b, 0x54) * BF(b, 0x98) * sz;
    return 1;
}

/* a's face probe inside b's box (mirror of collide_probe_b_face_in_a; normal points the other way) */
/* 0x45a210 */
int collide_probe_a_face_in_b(void *a, void *b, int sx, int sy, int sz)
{
    (&g_pt)[0] = (sy * DAT_00681424 + sx * g_aext) + sz * DAT_00681430 - (&g_rel_b)[0];
    (&g_pt)[1] = (sx * DAT_0068141c + sy * DAT_00681428) + sz * DAT_00681434 - (&g_rel_b)[1];
    (&g_pt)[2] = (sx * DAT_00681420 + sy * DAT_0068142c) + sz * DAT_00681438 - (&g_rel_b)[2];
    if ((&g_pt)[2] > BF(b, 0x98) || -BF(b, 0x98) > (&g_pt)[2] ||
        (&g_pt)[0] > BF(b, 0x90) || -BF(b, 0x90) > (&g_pt)[0] ||
        (&g_pt)[1] > BF(b, 0x94) || -BF(b, 0x94) > (&g_pt)[1])
        return 0;
    (&g_normal)[0] = -((sx * BF(a, 0x34) + sy * BF(a, 0x40)) + sz * BF(a, 0x4c));
    (&g_normal)[1] = -((sx * BF(a, 0x38) + sy * BF(a, 0x44)) + sz * BF(a, 0x50));
    (&g_normal)[2] = -((sx * BF(a, 0x3c) + sy * BF(a, 0x48)) + sz * BF(a, 0x54));
    (&g_contact)[0] = BF(a, 0x34) * BF(a, 0x90) * sx + BF(a, 8) + BF(a, 0x40) * BF(a, 0x94) * sy + BF(a, 0x4c) * BF(a, 0x98) * sz;
    (&g_contact)[1] = BF(a, 0x38) * BF(a, 0x90) * sx + BF(a, 0xc) + BF(a, 0x44) * BF(a, 0x94) * sy + BF(a, 0x50) * BF(a, 0x98) * sz;
    (&g_contact)[2] = BF(a, 0x3c) * BF(a, 0x90) * sx + BF(a, 0x10) + BF(a, 0x48) * BF(a, 0x94) * sy + BF(a, 0x54) * BF(a, 0x98) * sz;
    return 1;
}

/* same test as the face probe for edge/corner points; only the contact point is produced */
/* 0x45a550 */
int collide_probe_b_corner_in_a(void *a, void *b, int sx, int sy, int sz)
{
    (&g_pt)[0] = (sy * DAT_006813f8 + sx * g_bext) + sz * DAT_006813fc + (&g_rel_a)[0];
    (&g_pt)[1] = (sx * DAT_00681400 + sy * DAT_00681404) + sz * DAT_00681408 + (&g_rel_a)[1];
    (&g_pt)[2] = (sx * DAT_0068140c + sy * DAT_00681410) + sz * DAT_00681414 + (&g_rel_a)[2];
    if ((&g_pt)[2] > BF(a, 0x98) || -BF(a, 0x98) > (&g_pt)[2] ||
        (&g_pt)[0] > BF(a, 0x90) || -BF(a, 0x90) > (&g_pt)[0] ||
        (&g_pt)[1] > BF(a, 0x94) || -BF(a, 0x94) > (&g_pt)[1])
        return 0;
    (&g_contact)[0] = BF(b, 0x34) * BF(b, 0x90) * sx + BF(b, 8) + BF(b, 0x40) * BF(b, 0x94) * sy + BF(b, 0x4c) * BF(b, 0x98) * sz;
    (&g_contact)[1] = BF(b, 0x38) * BF(b, 0x90) * sx + BF(b, 0xc) + BF(b, 0x44) * BF(b, 0x94) * sy + BF(b, 0x50) * BF(b, 0x98) * sz;
    (&g_contact)[2] = BF(b, 0x3c) * BF(b, 0x90) * sx + BF(b, 0x10) + BF(b, 0x48) * BF(b, 0x94) * sy + BF(b, 0x54) * BF(b, 0x98) * sz;
    return 1;
}

/* mirror of collide_probe_b_corner_in_a: a's edge/corner point inside b's box */
/* 0x45a7e0 */
int collide_probe_a_corner_in_b(void *a, void *b, int sx, int sy, int sz)
{
    (&g_pt)[0] = (sy * DAT_00681424 + sx * g_aext) + sz * DAT_00681430 - (&g_rel_b)[0];
    (&g_pt)[1] = (sx * DAT_0068141c + sy * DAT_00681428) + sz * DAT_00681434 - (&g_rel_b)[1];
    (&g_pt)[2] = (sx * DAT_00681420 + sy * DAT_0068142c) + sz * DAT_00681438 - (&g_rel_b)[2];
    if ((&g_pt)[2] > BF(b, 0x98) || -BF(b, 0x98) > (&g_pt)[2] ||
        (&g_pt)[0] > BF(b, 0x90) || -BF(b, 0x90) > (&g_pt)[0] ||
        (&g_pt)[1] > BF(b, 0x94) || -BF(b, 0x94) > (&g_pt)[1])
        return 0;
    (&g_contact)[0] = BF(a, 0x34) * BF(a, 0x90) * sx + BF(a, 8) + BF(a, 0x40) * BF(a, 0x94) * sy + BF(a, 0x4c) * BF(a, 0x98) * sz;
    (&g_contact)[1] = BF(a, 0x38) * BF(a, 0x90) * sx + BF(a, 0xc) + BF(a, 0x44) * BF(a, 0x94) * sy + BF(a, 0x50) * BF(a, 0x98) * sz;
    (&g_contact)[2] = BF(a, 0x3c) * BF(a, 0x90) * sx + BF(a, 0x10) + BF(a, 0x48) * BF(a, 0x94) * sy + BF(a, 0x54) * BF(a, 0x98) * sz;
    return 1;
}

/* clamp the angular velocity (+0x58/5c/60) to +-C_5b0978; NaN goes to -limit like the original compares */
/* 0x45aa70 */
void collide_clamp_angular_velocity(void *body)
{
    int i;
    CC_F32 float lim = C_5b0978;
    for (i = 0; i < 3; i++) {
        float *w = &BF(body, 0x58 + i * 4);
        CC_F32 float v = *w;
        if (v >= -lim) {
            if (v > lim)
                v = lim;
        } else {
            v = -lim;
        }
        *w = v;
    }
}

/* impulse on one body at lever arm r: v = (vx,vy,vz) is the relative velocity, n = (rx..)
   is the contact normal arm vector; returns |v| * mass_scale * const (stored in body+0x1ac by callers) */
/* 0x45ab20 */
float collide_apply_impulse_to_body(void *body, float vx, float vy, float vz, float rx, float ry, float rz, float k1, float k2)
{
    float v[3], r[3], n[3], tr[9], w[3], cr[3];
    CC_F32 float inv[3];
    CC_F32 float len, lim;
    CC_F32 float nlen;
    CC_F32 float d, res;

    v[0] = vx; v[1] = vy; v[2] = vz;
    r[0] = rx; r[1] = ry; r[2] = rz;
    len = vec3_length(v);
    lim = BF(body, 0x20) * C_5b0984;
    if (len > lim) {
        v[0] = v[0] * k2; v[1] = v[1] * k2; v[2] = v[2] * k2;
    }
    v[0] = v[0] * k1; v[1] = v[1] * k1; v[2] = v[2] * k1;
    n[0] = r[0]; n[1] = r[1]; n[2] = r[2];
    nlen = vmath_vec3_normalize(n);
    d = -vec3_dot(v, n);
    if (0.0f < d) {
        float ix = -d * n[0] * BF(body, 0x24);
        float iy = -d * n[1] * BF(body, 0x24);
        float iz = -d * n[2] * BF(body, 0x24);
        BF(body, 0x14) = BF(body, 0x14) + ix;
        BF(body, 0x18) = BF(body, 0x18) + iy;
        BF(body, 0x1c) = BF(body, 0x1c) + iz;
    }
    if ((*(unsigned int *)&nlen & 0x7fffffff) != 0) {
        CC_F32 float k;
        mat3_transpose(&BF(body, 0x34), tr);
        xform3(r, tr, r);
        xform3(v, tr, v);
        vec3_cross(r, v, cr);
        inv[0] = (r[1] * r[1] + r[2] * r[2]) * BF(body, 0x20) + BF(body, 0x64);
        inv[1] = (r[2] * r[2] + r[0] * r[0]) * BF(body, 0x20) + BF(body, 0x68);
        inv[2] = (r[1] * r[1] + r[0] * r[0]) * BF(body, 0x20) + BF(body, 0x6c);
        w[0] = cr[0] / inv[0];
        w[1] = cr[1] / inv[1];
        w[2] = cr[2] / inv[2];
        xform3(w, &BF(body, 0x34), w);
        k = DAT_005938d5;
        BF(body, 0x58) = w[0] * k + BF(body, 0x58);
        BF(body, 0x5c) = w[1] * k + BF(body, 0x5c);
        BF(body, 0x60) = k * w[2] + BF(body, 0x60);
    }
    collide_clamp_angular_velocity(body);
    res = vec3_length(v) * BF(body, 0x24) * C_5b0988;
    return res;
}

/* damp the body velocities in its own frame, around the contact direction n (= *out):
   tangential parts of vel/angvel are scaled by C_5b097c, normal part kept */
/* 0x45ae10 */
void collide_calc_body_local_vel(void *body, float *out)
{
    float tr[9], lv[3], av[3], nl[3], p[3];
    CC_F32 float d;

    mat3_transpose(&BF(body, 0x34), tr);
    xform3(&BF(body, 0x14), tr, lv);
    xform3(&BF(body, 0x58), tr, av);
    xform3(out, tr, nl);

    d = vec3_dot(lv, nl);
    p[0] = nl[0] * d; p[1] = nl[1] * d; p[2] = nl[2] * d;
    lv[0] = lv[0] - p[0]; lv[1] = lv[1] - p[1]; lv[2] = lv[2] - p[2];
    if (vec3_dot(&BF(body, 0x40), out) > DAT_005938dd) {
        if (fabs(lv[0]) > C_5b0980) lv[0] = lv[0] * C_5b097c;
        if (fabs(lv[1]) > C_5b0980) lv[1] = lv[1] * C_5b097c;
        if (fabs(lv[2]) > C_5b0980) lv[2] = lv[2] * DAT_005938e5;
    } else {
        if (fabs(lv[0]) > C_5b0980) lv[0] = lv[0] * C_5b097c;
        if (fabs(lv[1]) > C_5b0980) lv[1] = lv[1] * C_5b097c;
        if (fabs(lv[2]) > C_5b0980) lv[2] = lv[2] * C_5b097c;
    }
    lv[0] = lv[0] + p[0]; lv[1] = lv[1] + p[1]; lv[2] = lv[2] + p[2];

    d = vec3_dot(av, nl);
    p[0] = nl[0] * d; p[1] = nl[1] * d; p[2] = nl[2] * d;
    av[0] = av[0] - p[0]; av[1] = av[1] - p[1]; av[2] = av[2] - p[2];
    p[0] = p[0] * C_5b097c; p[1] = p[1] * C_5b097c; p[2] = p[2] * C_5b097c;
    av[0] = av[0] + p[0]; av[1] = av[1] + p[1]; av[2] = av[2] + p[2];

    xform3(lv, &BF(body, 0x34), &BF(body, 0x14));
    xform3(av, &BF(body, 0x34), &BF(body, 0x58));
}

/* 0.5*m*|v|^2 + rotational term (angular velocity and +0x64 inertia length) */
/* 0x45b1a0 */
float collide_calc_kinetic_energy(void *body)
{
    CC_F32 float w, v, e;
    CC_F32 double lin, rot;

    w = vec3_length(&BF(body, 0x58));
    v = vec3_length(&BF(body, 0x14));
    lin = DAT_005938ed * v * v * BF(body, 0x20);
    rot = DAT_005938ed * w * w;
    e = vec3_length(&BF(body, 0x64)) * rot + lin;
    return e;
}

/* push the body out of a plane if the contact point is behind it, then apply an impulse along the
   normal; on a real hit (impulse != 0) rescale velocities so energy does not grow, record the
   impact in the body (+0x1a8..+0x1d8) and damp the local velocity. returns 1 on impact */
/* 0x45b200 */
int collide_resolve_plane_contact(void *body, float *point, float *normal, float *plane_pt, float restitution)
{
    float d[3], arm[3], w[3], vv[3], imp[3];
    CC_F32 float dd, d2, ke0, ke1, r, k;

    d[0] = point[0] - plane_pt[0];
    d[1] = point[1] - plane_pt[1];
    d[2] = point[2] - plane_pt[2];
    dd = vec3_dot(d, normal);
    if (0.0f > dd) {
        k = -dd;
        d[0] = normal[0] * k; d[1] = normal[1] * k; d[2] = normal[2] * k;
        BF(body, 8) = BF(body, 8) + d[0];
        BF(body, 0xc) = BF(body, 0xc) + d[1];
        BF(body, 0x10) = BF(body, 0x10) + d[2];
    }
    arm[0] = point[0] - BF(body, 8);
    arm[1] = point[1] - BF(body, 0xc);
    arm[2] = point[2] - BF(body, 0x10);
    k = DAT_005938f5;
    w[0] = BF(body, 0x58) * k; w[1] = BF(body, 0x5c) * k; w[2] = BF(body, 0x60) * k;
    vec3_cross(w, arm, vv);
    vv[0] = vv[0] + BF(body, 0x14);
    vv[1] = vv[1] + BF(body, 0x18);
    vv[2] = vv[2] + BF(body, 0x1c);
    imp[0] = vv[0] * BF(body, 0x20);
    imp[1] = vv[1] * BF(body, 0x20);
    imp[2] = vv[2] * BF(body, 0x20);
    d2 = vec3_dot(imp, normal);
    if (!(0.0f > d2))
        return 0;
    k = -d2;
    imp[0] = normal[0] * k; imp[1] = normal[1] * k; imp[2] = normal[2] * k;
    ke0 = collide_calc_kinetic_energy(body);
    BF(body, 0x1ac) = collide_apply_impulse_to_body(body, imp[0], imp[1], imp[2], arm[0], arm[1], arm[2], 1.0f,
                                                    restitution * BF(body, 0x28));
    if ((BI(body, 0x1ac) & 0x7fffffff) != 0) {
        ke1 = collide_calc_kinetic_energy(body);
        if (ke1 > ke0) {
            r = ke0 / ke1;
            r = math_fpass(r);
            BF(body, 0x14) = BF(body, 0x14) * r;
            BF(body, 0x18) = BF(body, 0x18) * r;
            BF(body, 0x1c) = BF(body, 0x1c) * r;
            BF(body, 0x58) = BF(body, 0x58) * r;
            BF(body, 0x5c) = BF(body, 0x5c) * r;
            BF(body, 0x60) = BF(body, 0x60) * r;
        }
        BP(body, 0x1a8) = 0;   /* the pointer slot impact_other (R09b T11) */
        BI(body, 0x1c8) = BI(body, 0x1d8) | 0x30000;
        BF(body, 0x1bc) = point[0]; BF(body, 0x1c0) = point[1]; BF(body, 0x1c4) = point[2];
        BF(body, 0x1b0) = imp[0]; BF(body, 0x1b4) = imp[1]; BF(body, 0x1b8) = imp[2];
        collide_calc_body_local_vel(body, normal);
    }
    return 1;
}

/* collision response between two bodies at contact point *contact: exchange impulses (skipping
   bodies flagged static at +5), then scale both velocities so the total kinetic energy does not grow */
/* 0x45b4c0 */
void collide_apply_impulse_pair(void *body_a, void *body_b, float *contact)
{
    float ra[3], rb[3], wa[3], wb[3], va[3], vb[3], da[3], db[3], rel[3];
    CC_F32 float k, inv, ke_a0, ke_sum0, ke_a1, ke_sum1, q, t, u;
    CC_F32 float la = 0.0f, lb = 0.0f;
    unsigned int sa, sb;

    sa = (BB(body_a, 5) == 0 || BB(body_b, 5) == 0) ? BB(body_a, 5) : 0;
    sb = (BB(body_a, 5) == 0 || BB(body_b, 5) == 0) ? BB(body_b, 5) : 0;
    if (*(short *)((char *)body_a + 0x1a4) == 0)
        BF(body_a, 0x18) = BF(body_a, 0x18) + DAT_005938f9;
    if (*(short *)((char *)body_b + 0x1a4) == 0)
        BF(body_b, 0x18) = BF(body_b, 0x18) + DAT_005938f9;
    ra[0] = contact[0] - BF(body_a, 8); ra[1] = contact[1] - BF(body_a, 0xc); ra[2] = contact[2] - BF(body_a, 0x10);
    rb[0] = contact[0] - BF(body_b, 8); rb[1] = contact[1] - BF(body_b, 0xc); rb[2] = contact[2] - BF(body_b, 0x10);

    k = DAT_005938fd;
    wa[0] = BF(body_a, 0x58) * k; wa[1] = BF(body_a, 0x5c) * k; wa[2] = BF(body_a, 0x60) * k;
    vec3_cross(wa, ra, va);
    va[0] = va[0] + BF(body_a, 0x14); va[1] = va[1] + BF(body_a, 0x18); va[2] = va[2] + BF(body_a, 0x1c);
    k = DAT_005938fd;
    wb[0] = BF(body_b, 0x58) * k; wb[1] = BF(body_b, 0x5c) * k; wb[2] = BF(body_b, 0x60) * k;
    vec3_cross(wb, rb, vb);
    vb[0] = vb[0] + BF(body_b, 0x14); vb[1] = vb[1] + BF(body_b, 0x18); vb[2] = vb[2] + BF(body_b, 0x1c);

    inv = 1.0f / (BF(body_a, 0x20) + BF(body_b, 0x20));
    da[0] = (va[0] - vb[0]) * BF(body_a, 0x20);
    da[1] = (va[1] - vb[1]) * BF(body_a, 0x20);
    da[2] = (va[2] - vb[2]) * BF(body_a, 0x20);
    db[0] = (vb[0] - va[0]) * BF(body_b, 0x20);
    db[1] = (vb[1] - va[1]) * BF(body_b, 0x20);
    db[2] = (vb[2] - va[2]) * BF(body_b, 0x20);
    rel[0] = BF(body_b, 8) - BF(body_a, 8);
    rel[1] = BF(body_b, 0xc) - BF(body_a, 0xc);
    rel[2] = BF(body_b, 0x10) - BF(body_a, 0x10);
    ke_a0 = collide_calc_kinetic_energy(body_a);
    ke_sum0 = collide_calc_kinetic_energy(body_b) + ke_a0;

    if (vec3_dot(rel, db) < 0.0 && sa == 0) {
        la = inv * BF(body_a, 0x20);
        if (sb != 0)
            la = 1.0f;
        BF(body_a, 0x1ac) = collide_apply_impulse_to_body(body_a, db[0], db[1], db[2], ra[0], ra[1], ra[2], la,
                                                          BF(body_b, 0x28) * BF(body_a, 0x28));
        if ((BI(body_a, 0x1ac) & 0x7fffffff) != 0) {
            BP(body_a, 0x1a8) = body_b;
            BI(body_a, 0x1c8) = 0x50005;
            BF(body_a, 0x1bc) = contact[0]; BF(body_a, 0x1c0) = contact[1]; BF(body_a, 0x1c4) = contact[2];
            BF(body_a, 0x1b0) = db[0] * inv * BF(body_a, 0x20);
            BF(body_a, 0x1b4) = db[1] * inv * BF(body_a, 0x20);
            BF(body_a, 0x1b8) = db[2] * inv * BF(body_a, 0x20);
        }
    }
    if (vec3_dot(rel, da) > 0.0 && sb == 0) {
        lb = inv * BF(body_b, 0x20);
        if (sa != 0)
            lb = 1.0f;
        BF(body_b, 0x1ac) = collide_apply_impulse_to_body(body_b, da[0], da[1], da[2], rb[0], rb[1], rb[2], lb,
                                                          BF(body_b, 0x28) * BF(body_a, 0x28));
        if ((BI(body_b, 0x1ac) & 0x7fffffff) != 0) {
            BP(body_b, 0x1a8) = body_a;
            BI(body_b, 0x1c8) = 0x50005;
            BF(body_b, 0x1bc) = contact[0]; BF(body_b, 0x1c0) = contact[1]; BF(body_b, 0x1c4) = contact[2];
            BF(body_b, 0x1b0) = da[0] * inv * BF(body_b, 0x20);
            BF(body_b, 0x1b4) = da[1] * inv * BF(body_b, 0x20);
            BF(body_b, 0x1b8) = da[2] * inv * BF(body_b, 0x20);
        }
    }
    ke_a1 = collide_calc_kinetic_energy(body_a);
    ke_sum1 = collide_calc_kinetic_energy(body_b) + ke_a1;
    if (ke_sum1 > ke_sum0) {
        q = ke_sum0 / ke_sum1;
        t = 1.0f - q;
        u = 1.0f - t * la;
        u = math_fpass(u);
        BF(body_a, 0x14) = BF(body_a, 0x14) * u; BF(body_a, 0x18) = BF(body_a, 0x18) * u; BF(body_a, 0x1c) = BF(body_a, 0x1c) * u;
        BF(body_a, 0x58) = BF(body_a, 0x58) * u; BF(body_a, 0x5c) = BF(body_a, 0x5c) * u; BF(body_a, 0x60) = BF(body_a, 0x60) * u;
        u = 1.0f - t * lb;
        u = math_fpass(u);
        BF(body_b, 0x14) = BF(body_b, 0x14) * u; BF(body_b, 0x18) = BF(body_b, 0x18) * u; BF(body_b, 0x1c) = BF(body_b, 0x1c) * u;
        BF(body_b, 0x58) = BF(body_b, 0x58) * u; BF(body_b, 0x5c) = BF(body_b, 0x5c) * u; BF(body_b, 0x60) = BF(body_b, 0x60) * u;
    }
}

/* push a body (box, or a flat 8-point footprint when level and not flagged) against a plane:
   find the corner deepest below the plane (< max_depth) and resolve that contact; returns 1 on impact */
/* 0x45ba50 */
int collide_body_vs_plane(void *body, float *normal, float *plane_pt, float max_depth, float restitution)
{
    float c[42], xf[42], d[3], deep[3];
    CC_F32 float best, dd;
    int n, i, ret = 0;

    if (*(short *)((char *)body + 0x1a4) == 0 && fabs(BF(body, 0x80)) > DAT_00593901) {
        float h90 = BF(body, 0x90), h98 = BF(body, 0x98);
        c[0] = -h90; c[1] = 0; c[2] = h98;
        c[3] = h90;  c[4] = 0; c[5] = h98;
        c[6] = h90;  c[7] = 0; c[8] = -h98;
        c[9] = -h90; c[10] = 0; c[11] = -h98;
        c[12] = 0;   c[13] = 0; c[14] = h98;
        c[15] = 0;   c[16] = 0; c[17] = -h98;
        c[18] = -h90; c[19] = 0; c[20] = 0;
        c[21] = h90; c[22] = 0; c[23] = 0;
        n = 8;
    } else {
        collide_get_box_corners(body, c);
        n = 14;
    }
    mat3_xform_vec3_array_add(n, c, &BF(body, 0x34), &BF(body, 8), xf);
    best = max_depth;
    for (i = 0; i < n; i++) {
        d[0] = xf[i * 3] - plane_pt[0];
        d[1] = xf[i * 3 + 1] - plane_pt[1];
        d[2] = xf[i * 3 + 2] - plane_pt[2];
        dd = vec3_dot(d, normal);
        if (dd < best) {
            best = dd;
            deep[0] = xf[i * 3]; deep[1] = xf[i * 3 + 1]; deep[2] = xf[i * 3 + 2];
        }
    }
    if (best < max_depth)
        ret = collide_resolve_plane_contact(body, deep, normal, plane_pt, restitution);
    collide_clamp_angular_velocity(body);
    return ret;
}

static const signed char k_faces[6][3] = {
    { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 0, -1 }
};
static const signed char k_corners[20][3] = {
    { -1, 0, 1 }, { 1, 0, 1 }, { 1, 0, -1 }, { -1, 0, -1 }, { 0, 1, 1 }, { 0, 1, -1 }, { 1, 1, 0 },
    { -1, 1, 0 }, { 1, 1, 1 }, { 1, 1, -1 }, { -1, 1, 1 }, { -1, 1, -1 }, { 0, -1, 1 }, { 0, -1, -1 },
    { 1, -1, 0 }, { -1, -1, 0 }, { 1, -1, 1 }, { 1, -1, -1 }, { -1, -1, 1 }, { -1, -1, -1 }
};

/* run the four probe functions over all +-1/0 patterns; 0 none, 1/2 face of b in a / a in b,
   3/4 edge or corner of b in a / a in b (the first hit decides) */
/* 0x45bc80 */
int collide_probe_obb_pair(void *a, void *b)
{
    int i;

    for (i = 0; i < 6; i++)
        if (collide_probe_b_face_in_a(a, b, k_faces[i][0], k_faces[i][1], k_faces[i][2]))
            return 1;
    for (i = 0; i < 20; i++)
        if (collide_probe_b_corner_in_a(a, b, k_corners[i][0], k_corners[i][1], k_corners[i][2]))
            return 3;
    for (i = 0; i < 6; i++)
        if (collide_probe_a_face_in_b(a, b, k_faces[i][0], k_faces[i][1], k_faces[i][2]))
            return 2;
    for (i = 0; i < 20; i++)
        if (collide_probe_a_corner_in_b(a, b, k_corners[i][0], k_corners[i][1], k_corners[i][2]))
            return 4;
    return 0;
}

/* sign test the original uses when flipping a box axis toward the contact: g > 0 (swapped) or g < 0 */
static int flip_axis(int swap, float g)
{
    if (swap)
        return 0.0f < g;
    return g < 0.0f;
}

/* choose the contact normal (g_normal) among the three axes of box P (a, or b when swap) from the
   relative velocity of the other box, or, when they are almost at rest, from the smallest
   penetration along the probe point (g_pt) */
/* 0x45c320 */
void collide_pick_contact_normal(void *a, void *b, int swap)
{
    void *p, *q;
    CC_F32 float dx, dy, dz, m;

    p = swap ? b : a;
    q = swap ? a : b;
    dx = fabs(BF(q, 0x14) - BF(p, 0x14));
    dy = fabs(BF(q, 0x18) - BF(p, 0x18));
    dz = fabs(BF(q, 0x1c) - BF(p, 0x1c));
    m = dx;
    if (dy > m) m = dy;
    if (dz > m) m = dz;
    if (m > DAT_00593905) {
        unsigned int rv[3], ax0[3], ax1[3], ax2[3];
        float d0;
        CC_F32 float d1, d2;

        memcpy(rv, &BF(q, 0x14), 12);
        memcpy(ax0, &BF(p, 0x34), 12);
        memcpy(ax1, &BF(p, 0x40), 12);
        memcpy(ax2, &BF(p, 0x4c), 12);
        if (flip_axis(swap, (&g_pt)[0])) { ax0[0] ^= 0x80000000u; ax0[1] ^= 0x80000000u; ax0[2] ^= 0x80000000u; }
        if (flip_axis(swap, (&g_pt)[1])) { ax1[0] ^= 0x80000000u; ax1[1] ^= 0x80000000u; ax1[2] ^= 0x80000000u; }
        if (flip_axis(swap, (&g_pt)[2])) { ax2[0] ^= 0x80000000u; ax2[1] ^= 0x80000000u; ax2[2] ^= 0x80000000u; }
        d0 = fabs(vec3_dot((float *)ax0, (float *)rv));
        d1 = fabs(vec3_dot((float *)ax1, (float *)rv));
        d2 = fabs(vec3_dot((float *)ax2, (float *)rv));
        if (d0 > d1 && d0 > d2)
            memcpy((&g_normal), ax0, 12);
        else if (d1 > d2)
            memcpy((&g_normal), ax1, 12);
        else
            memcpy((&g_normal), ax2, 12);
    } else {
        float e0;
        CC_F32 float e1, e2;
        int axis;

        if ((&g_pt)[0] < 0.0f) e0 = BF(p, 0x90) + (&g_pt)[0]; else e0 = BF(p, 0x90) - (&g_pt)[0];
        if ((&g_pt)[1] < 0.0f) e1 = BF(p, 0x94) + (&g_pt)[1]; else e1 = BF(p, 0x94) - (&g_pt)[1];
        if ((&g_pt)[2] < 0.0f) e2 = BF(p, 0x98) + (&g_pt)[2]; else e2 = BF(p, 0x98) - (&g_pt)[2];
        if (e0 < e1 && e0 < e2)
            axis = 0;
        else if (e1 < e2)
            axis = 1;
        else
            axis = 2;
        memcpy((&g_normal), &BF(p, 0x34 + axis * 0x0c), 12);
        if (flip_axis(swap, (&g_pt)[axis])) {
            ((unsigned int *)(&g_normal))[0] ^= 0x80000000u;
            ((unsigned int *)(&g_normal))[1] ^= 0x80000000u;
            ((unsigned int *)(&g_normal))[2] ^= 0x80000000u;
        }
    }
}

/* move the two boxes apart along n (normalized), split by mass; a static body (+5) does not move */
/* 0x45c790 */
int collide_separate_bodies(void *a, void *b, float nx, float ny, float nz)
{
    unsigned int sa, sb;
    float n[3];
    CC_F32 float da[3], db[3];
    CC_F32 float tot, f1, f2;

    sa = (BB(a, 5) == 0 || BB(b, 5) == 0) ? BB(a, 5) : 0;
    sb = (BB(a, 5) == 0 || BB(b, 5) == 0) ? BB(b, 5) : 0;
    n[0] = nx; n[1] = ny; n[2] = nz;
    vmath_vec3_normalize(n);
    tot = BF(a, 0x20) + BF(b, 0x20);
    f1 = BF(b, 0x20) / tot * DAT_0059390d;
    da[0] = n[0] * -f1; da[1] = n[1] * -f1; da[2] = n[2] * -f1;
    f2 = BF(a, 0x20) / tot * DAT_0059390d;
    db[0] = n[0] * f2; db[1] = n[1] * f2; db[2] = n[2] * f2;
    if (sa != 0) {
        BF(b, 8) = BF(b, 8) - da[0]; BF(b, 0xc) = BF(b, 0xc) - da[1]; BF(b, 0x10) = BF(b, 0x10) - da[2];
        BF(b, 8) = BF(b, 8) + db[0]; BF(b, 0xc) = BF(b, 0xc) + db[1]; BF(b, 0x10) = BF(b, 0x10) + db[2];
    } else if (sb != 0) {
        BF(a, 8) = BF(a, 8) + da[0]; BF(a, 0xc) = BF(a, 0xc) + da[1]; BF(a, 0x10) = BF(a, 0x10) + da[2];
        BF(a, 8) = BF(a, 8) - db[0]; BF(a, 0xc) = BF(a, 0xc) - db[1]; BF(a, 0x10) = BF(a, 0x10) - db[2];
    } else {
        BF(a, 8) = BF(a, 8) + da[0]; BF(a, 0xc) = BF(a, 0xc) + da[1]; BF(a, 0x10) = BF(a, 0x10) + da[2];
        BF(b, 8) = BF(b, 8) + db[0]; BF(b, 0xc) = BF(b, 0xc) + db[1]; BF(b, 0x10) = BF(b, 0x10) + db[2];
    }
    return 1;
}

/* box-box test: fills the axis dot tables (g_dots, g_bext, g_aext), then up to 4 times probes the
   pair, picks the contact normal and pushes the boxes apart along the centre-to-centre vector.
   returns the result of the last separation (0 when no contact) */
/* 0x45c960 */
int collide_resolve_obb_pair(void *a, void *b)
{
    float rel[3];
    int ret = 0, i, j, r;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            (&g_dots)[i * 3 + j] = vec3_dot(&BF(a, 0x34 + i * 0x0c), &BF(b, 0x34 + j * 0x0c));
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            (&g_bext)[i * 3 + j] = (&g_dots)[i * 3 + j] * BF(b, 0x90 + j * 4);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            (&g_aext)[i * 3 + j] = (&g_dots)[i * 3 + j] * BF(a, 0x90 + i * 4);
    for (i = 0; i < 4; i++) {
        rel[0] = BF(b, 8) - BF(a, 8);
        rel[1] = BF(b, 0xc) - BF(a, 0xc);
        rel[2] = BF(b, 0x10) - BF(a, 0x10);
        (&g_rel_a)[0] = vec3_dot(&BF(a, 0x34), rel);
        (&g_rel_a)[1] = vec3_dot(&BF(a, 0x40), rel);
        (&g_rel_a)[2] = vec3_dot(&BF(a, 0x4c), rel);
        (&g_rel_b)[0] = vec3_dot(&BF(b, 0x34), rel);
        (&g_rel_b)[1] = vec3_dot(&BF(b, 0x40), rel);
        (&g_rel_b)[2] = vec3_dot(&BF(b, 0x4c), rel);
        r = collide_probe_obb_pair(a, b);
        if (r == 0)
            break;
        if (r == 3)
            collide_pick_contact_normal(a, b, 0);
        else if (r == 4)
            collide_pick_contact_normal(a, b, 1);
        ret = collide_separate_bodies(a, b, rel[0], rel[1], rel[2]);
    }
    return ret;
}

/* 2D (x,z) outward normal of one edge of a track poly; edge_bit 1/2/4/8 selects a vertex pair */
/* 0x45ccf0 */
void collide_calc_poly_edge_normal(int edge_bit, float *out, TrackPos *poly)
{
    CC_F32 float x = 0.0f, z = 0.0f;
    float *v0 = 0, *v1 = 0;

    if (edge_bit == 1) {
        v1 = PFIELD(TrackPos, poly, quad_v1); v0 = PFIELD(TrackPos, poly, quad_v0);
    } else if (edge_bit == 2) {
        v1 = PFIELD(TrackPos, poly, quad_v2); v0 = PFIELD(TrackPos, poly, quad_v1);
    } else if (edge_bit == 4) {
        v1 = PFIELD(TrackPos, poly, quad_v3); v0 = PFIELD(TrackPos, poly, quad_v2);
    } else if (edge_bit == 8) {
        v1 = PFIELD(TrackPos, poly, quad_v0); v0 = PFIELD(TrackPos, poly, quad_v3);
    }
    if (v0 != 0) {
        x = v1[0] - v0[0];
        z = v1[2] - v0[2];
    }
    out[0] = -z;
    out[2] = x;
    out[1] = 0.0f;
    vmath_vec3_normalize(out);
}

/* 1 = ignore this track poly (no wall, not adjacent to the car sector, flat surface type, or the
   car is above the poly lowest vertex plus a margin); 0 = it can be a wall */
/* 0x45cde0 */
int collide_check_wall_poly_height(Car *car, TrackPos *poly)
{
    unsigned int type;
    CC_F32 float h, m, v;
    CC_F32 double lim;

    if (PFIELD(TrackPos, poly, quad_ptr) != 0 && PFIELD(TrackPos, poly, quad_ptr) != 0)
        type = PFIELD(TrackPos, poly, cell_ptr)[8];
    else
        type = 1;
    type &= 0x1f;
    if (PFIELD(TrackPos, poly, quad_ptr) == 0)
        return 1;
    if (poly->edge_side != 0)
        return 1;
    if (bworldsm_sectors_adjacent(BI(car, 0xfc), poly->sector) == 0)
        return 1;
    if (type == 0 || type == 0xe)
        return 1;
    h = BF(car, 0xc);
    m = PFIELD(TrackPos, poly, quad_v1)[1];
    v = PFIELD(TrackPos, poly, quad_v0)[1];
    m = (v <= m) ? v : m;
    v = PFIELD(TrackPos, poly, quad_v2)[1];
    m = (m <= v) ? m : v;
    v = PFIELD(TrackPos, poly, quad_v3)[1];
    m = (m <= v) ? m : v;
    if (*(short *)((char *)car + 0x1a4) != 0)
        lim = (double)m + DAT_00593915;
    else
        lim = (double)m + DAT_0059391d;
    if (!((double)h >= lim))
        return 1;
    return 0;
}

/* car against the track wall polys: the car box corners, advanced one step by velocity and angular
   velocity, are located on the track; a corner on a wall edge gives a wall normal, and the car is
   pushed out of that plane with collide_body_vs_plane. only the first hit is handled */
/* 0x45cf20 */
void collide_car_vs_track_walls(Car *car)
{
    float c[42], rot[9], m[9], pp[3];
    CC_F32 float pv[3];
    float w[3], n[3], e[3], pl[3];
    float sum = 0.0f;
    CC_F32 float cnt;
    CC_F32 float nl, dist, d;
    unsigned int mask, flags, edges[4], side;
    int ncorn, i, j;
    unsigned char tp[PSIZE(TrackPos)];            /* copy of the TrackPos (car+0xf8), with its block on x86-64 */
    CC_F32 float k = DAT_00593925;

    ncorn = 8;
    memcpy(m, &BF(car, 0x34), 9 * sizeof(float));
    pv[0] = BF(car, 0x14) * k + BF(car, 8);
    pv[1] = BF(car, 0x18) * k + BF(car, 0xc);
    pv[2] = BF(car, 0x1c) * k + BF(car, 0x10);
    if (rbody_build_rotation_from_angles(rot, BF(car, 0x58) * k, BF(car, 0x5c) * k, BF(car, 0x60) * k, &sum) != 0)
        mat3_mul(m, rot, m);
    if (*(short *)((char *)car + 0x1a4) == 0 && fabs(BF(car, 0x80)) > DAT_00593929) {
        float h90 = BF(car, 0x90), h98 = BF(car, 0x98);
        c[0] = -h90; c[1] = 0; c[2] = h98;
        c[3] = h90;  c[4] = 0; c[5] = h98;
        c[6] = h90;  c[7] = 0; c[8] = -h98;
        c[9] = -h90; c[10] = 0; c[11] = -h98;
        c[12] = 0;   c[13] = 0; c[14] = h98;
        c[15] = 0;   c[16] = 0; c[17] = -h98;
        c[18] = -h90; c[19] = 0; c[20] = 0;
        c[21] = h90; c[22] = 0; c[23] = 0;
        ncorn = 8;
    } else {
        collide_get_box_corners(car, c);
        ncorn = 14;
    }
    for (i = 0; i < ncorn; i++) {
        float *cp = &c[i * 3];

        PCOPY(TrackPos, tp, (char *)car + 0xf8);
        mask = 0;
        pp[0] = cp[0] * m[0] + cp[1] * m[3] + cp[2] * m[6] + pv[0];
        pp[1] = cp[0] * m[1] + cp[1] * m[4] + cp[2] * m[7] + pv[1];
        pp[2] = cp[0] * m[2] + cp[1] * m[5] + cp[2] * m[8] + pv[2];
        w[0] = cp[0] * BF(car, 0x34) + cp[1] * BF(car, 0x40) + cp[2] * BF(car, 0x4c) + BF(car, 8);
        w[1] = cp[0] * BF(car, 0x38) + cp[1] * BF(car, 0x44) + cp[2] * BF(car, 0x50) + BF(car, 0xc);
        w[2] = cp[0] * BF(car, 0x3c) + cp[1] * BF(car, 0x48) + cp[2] * BF(car, 0x54) + BF(car, 0x10);
        bworldsm_locate_pos_on_track(pp, (TrackPos *)tp);
        if (collide_check_wall_poly_height(car, (TrackPos *)tp) != 0) {
            flags = bworldsm_calc_edge_flags(pp, &car->track_pos, (TrackPos *)tp);
            memcpy(edges, &DAT_005b098c, 16);
            n[2] = 0.0f; n[1] = 0.0f; n[0] = 0.0f;
            if (flags != 0) {
                cnt = 0.0f;
                for (j = 0; j < 4; j++) {
                    if ((edges[j] & flags) != 0 && PFIELD(TrackPos, &car->track_pos, cell_ptr)[j + 4] != 0) {
                        collide_calc_poly_edge_normal(edges[j], e, &car->track_pos);
                        mask |= edges[j];
                        cnt = 1.0f + cnt;
                        n[0] = n[0] + e[0]; n[1] = n[1] + e[1]; n[2] = n[2] + e[2];
                    }
                }
                if ((*(unsigned int *)&cnt & 0x7fffffff) == 0) {
                    n[0] = BF(car, 8) - pp[0];
                    n[2] = BF(car, 0x10) - pp[2];
                    n[1] = 0.0f;
                    mask = flags;
                } else {
                    if (*(unsigned int *)&cnt != 0x3f800000) {
                        n[0] = n[0] / cnt;
                        n[2] = n[2] / cnt;
                    }
                    n[1] = 0.0f;
                }
            }
        }
        if (mask != 0) {
            nl = vmath_vec3_normalize(n);
            if (nl == 0.0f)
                return;
            memcpy(pl, w, 12);
            if (mask & 1) {
                memcpy(pl, (mask & 2) ? PFIELD(TrackPos, &car->track_pos, quad_v1) : PFIELD(TrackPos, &car->track_pos, quad_v0), 12);
            } else if (mask & 4) {
                memcpy(pl, (mask & 2) ? PFIELD(TrackPos, &car->track_pos, quad_v2) : PFIELD(TrackPos, &car->track_pos, quad_v3), 12);
            } else {
                memcpy(pl, (mask & 2) ? PFIELD(TrackPos, &car->track_pos, quad_v1) : PFIELD(TrackPos, &car->track_pos, quad_v0), 12);
            }
            pl[1] = w[1];
            dist = vmath_vec3_distance(pp, w);
            if (collide_body_vs_plane(car, n, pl, dist, DAT_005b0974) != 0) {
                char *node = (*(char * *)&g_track_nodes) + BI(car, 0xf8) * 0x54;
                float np[3], rel[3], rt[3];

                memcpy(np, node, 12);
                rel[0] = BF(car, 8) - np[0];
                rel[1] = BF(car, 0xc) - np[1];
                rel[2] = BF(car, 0x10) - np[2];
                rt[0] = *(float *)(node + 0x24);
                rt[1] = *(float *)(node + 0x28);
                rt[2] = *(float *)(node + 0x2c);
                d = vec3_dot(rt, rel);
                if (0.0f > d)
                    side = *(unsigned char *)(node + 0x50);
                else
                    side = *(unsigned char *)(node + 0x51);
                if (side == 0 || (int)side >= 8)
                    side = 4;
                BI(car, 0x1c8) = side | 0x40000;
                if (BB(car, 6) != 0) {
                    if ((BB(car, 0x1f8) & 2) != 0)
                        aiphys_on_track_wall_hit(car, n);
                    if ((BB(car, 0x1f8) & 4) != 0)
                        cardyn_update_local_velocity(car);
                }
                return;
            }
        }
    }
}

/* resolve a pair of bodies: up to 33 rounds of collide_resolve_obb_pair while it keeps finding
   contact, then one impulse exchange at the last contact point */
/* 0x45d610 */
void collide_resolve_pair_repeat(void *a, void *b)
{
    int any = 0, r, left = 0x20;

    do {
        r = collide_resolve_obb_pair(a, b);
        if (r != 0)
            any = 1;
        if (r == 0)
            break;
        left--;
    } while (left != -1);
    if (any)
        collide_apply_impulse_pair(a, b, (&g_contact));
}

/* forget the cars collected so far this frame */
/* 0x45d680 */
void collide_reset_car_list(void)
{
    DAT_006816d4 = 0;
}

/* is the circle (center xz, radius) within the box of body (axes +0x34 and +0x4c, half extents
   +0x90/+0x98); out = center - body pos (xz) */
/* 0x45d690 */
int collide_circle_touches_box(void *body, float *center, float radius, float *out)
{
    CC_F32 float d, lim;

    out[0] = center[0] - BF(body, 8);
    out[2] = center[2] - BF(body, 0x10);
    out[1] = 0.0f;
    d = vec3_dot(&BF(body, 0x34), out);
    lim = BF(body, 0x90) + radius;
    if (fabs(d) > lim)
        return 0;
    d = vec3_dot(&BF(body, 0x4c), out);
    lim = BF(body, 0x98) + radius;
    if (fabs(d) > lim)
        return 0;
    return 1;
}

/* car against the dynamic track objects (table at 0x64f1a8, 0x60 bytes each): when close, build a
   temporary body from the entry and resolve the pair */
/* 0x45d740 */
void collide_car_vs_dynamic_objects(Car *car)
{
    int i;

    for (i = 0; i < g_obj_tbl_count; i++) {
        float *e = (float *)((*(char * *)&g_moving_objs) + i * PSIZE(MovingObj));
        float p[3], v[3];
        CC_F32 float r;
        char tmp[0x200];

        if (*(void **)PSLOT(MovingObj, e, 0x5c) == 0 || *(int *)&e[0xc] == 0)
            continue;
        memcpy(p, &e[0], 12);
        memcpy(v, &e[6], 12);
        v[0] = v[0] * e[0xf]; v[1] = v[1] * e[0xf]; v[2] = v[2] * e[0xf];
        p[0] = e[0] + v[0]; p[1] = e[1] + v[1]; p[2] = e[2] + v[2];
        r = vec3_length(&e[0xe]) + BF(car, 0x9c);
        if (vmath_vec3_distance(&BF(car, 8), p) < r) {
            rbody_init(tmp, -1, BF(car, 0x20), e[0xe], e[0xf], e[0x10], 0, 0, 0.87f);
            memcpy(tmp + 0x34, &e[3], 9 * sizeof(float));
            memcpy(tmp + 8, p, 12);
            memcpy(tmp + 0x14, &e[0x11], 12);
            tmp[5] = 1;
            collide_resolve_pair_repeat(car, tmp);
            BP(car, 0x1a8) = 0;   /* the pointer slot impact_other (R09b T11) */
        }
    }
}

/* car against the static track objects of its sector (20-byte entries, flag byte +0x13 & 3):
   cylinder test, then box test; the hit animation kind decides the response */
/* 0x45d8c0 */
void collide_car_vs_track_objects(Car *car)
{
    char *sector = PFIELD(TrackPos, &car->track_pos, sector_ptr);
    int count = BI(sector, 0x5a8), i;
    CC_F32 float k = DAT_0059392d;

    for (i = 0; i < count; i++) {
        unsigned int pos[3];
        short rs;
        CC_F32 float rad;
        float c[3];
        CC_F32 float dist;
        float out[3], n[3], pt[3];
        int mode;

        if ((*(unsigned char *)(*(char **)PSLOT_DATA(sector + 0x5ac) + i * 0x14 + 0x13) & 3) == 0)
            continue;
        bworldsm_get_object_pos_radius(&car->track_pos, i, pos, &rs);
        rad = ((int)rs << 8) * k;
        c[0] = (int)pos[0] * k;
        c[1] = (int)pos[1] * k;
        c[2] = (int)pos[2] * k;
        dist = cc_sqrt((c[2] - BF(car, 0x10)) * (c[2] - BF(car, 0x10)) + (c[0] - BF(car, 8)) * (c[0] - BF(car, 8)));
        if (!(rad + BF(car, 0x9c) > dist))
            continue;
        if (!(rad * DAT_00593931 > BF(car, 0xdc)))
            continue;
        if (collide_circle_touches_box(car, c, rad, out) == 0)
            continue;
        mode = world_start_object_hit_anim(car, i);
        if (BB(car, 6) != 0)
            ffb_play_track_object_hit(car, mode, cc_fistp(out[0] * DAT_00593935), cc_fistp(out[2] * DAT_00593935));
        if (mode == 1) {
            n[1] = 0.0f;
            n[0] = BF(car, 8) - c[0];
            n[2] = BF(car, 0x10) - c[2];
            vmath_vec3_normalize(n);
            pt[0] = n[0] * rad; pt[1] = n[1] * rad; pt[2] = n[2] * rad;
            pt[0] = c[0] + pt[0]; pt[1] = c[1] + pt[1]; pt[2] = c[2] + pt[2];
            collide_body_vs_plane(car, n, pt, 0.0f, DAT_005b0974);
            if ((BI(car, 0x1ac) & 0x7fffffff) != 0) {
                BI(car, 0x1c8) = 0x6000a;
                BF(car, 0x1bc) = c[0]; BF(car, 0x1c0) = c[1]; BF(car, 0x1c4) = c[2];
                BF(car, 0x1c0) = BF(car, 0xc);
            }
            if (BB(car, 6) != 0)
                aiphys_on_track_object_hit(car);
        } else if (mode == 2) {
            if (BF(car, 0x19c) > DAT_0059393d) {
                BF(car, 0x1ac) = 15.0f;
                memcpy((char *)car + 0x1b0, ((char *)&g_zero_vec), 12);
                BI(car, 0x1c8) = 0x6000b;
                BP(car, 0x1a8) = 0;   /* the pointer slot impact_other (R09b T11) */
                BF(car, 0x1bc) = c[0]; BF(car, 0x1c0) = c[1]; BF(car, 0x1c4) = c[2];
                BF(car, 0x1c0) = BF(car, 0xc);
            }
        } else if (mode < 0) {
            BF(car, 0x1ac) = BF(car, 0x19c) * DAT_00593945 + DAT_00593949;
            memcpy((char *)car + 0x1b0, ((char *)&g_zero_vec), 12);
            BI(car, 0x1c8) = 0x6000a;
            BP(car, 0x1a8) = 0;   /* the pointer slot impact_other (R09b T11) */
            BF(car, 0x1bc) = c[0]; BF(car, 0x1c0) = c[1]; BF(car, 0x1c4) = c[2];
            BF(car, 0x1c0) = BF(car, 0xc);
        }
    }
}

/* the 14 corner / face-center points of the body box (half extents +0x90/94/98): 8 corners, the 4
   centre points of the top (shape kind +0xa0: 1 = tapered cabin, 2 = flat), then 6 face centers */
/* 0x45dc20 */
void collide_get_box_corners(void *body, float *out)
{
    CC_F32 float k;

    out[0] = -BF(body, 0x90);  out[1] = -BF(body, 0x94);  out[2] = BF(body, 0x98);
    out[3] = BF(body, 0x90);   out[4] = -BF(body, 0x94);  out[5] = BF(body, 0x98);
    out[6] = BF(body, 0x90);   out[7] = -BF(body, 0x94);  out[8] = -BF(body, 0x98);
    out[9] = -BF(body, 0x90);  out[10] = -BF(body, 0x94); out[11] = -BF(body, 0x98);
    switch (BI(body, 0xa0)) {
    case 1:
        out[0xc] = -BF(body, 0x90) * DAT_0059394d;
        out[0xd] = BF(body, 0x94) * DAT_00593955;
        out[0xe] = BF(body, 0x98) * DAT_0059395d;
        out[0xf] = BF(body, 0x90) * DAT_0059394d;
        out[0x10] = BF(body, 0x94) * DAT_00593955;
        out[0x11] = BF(body, 0x98) * DAT_0059395d;
        out[0x12] = BF(body, 0x90);
        out[0x13] = BF(body, 0x94);
        out[0x14] = -BF(body, 0x98) * DAT_0059395d;
        out[0x15] = -BF(body, 0x90);
        out[0x16] = BF(body, 0x94);
        out[0x17] = -BF(body, 0x98) * DAT_0059395d;
        break;
    case 2:
        out[0xc] = 0.0f; out[0xd] = BF(body, 0x94); out[0xe] = 0.0f;
        out[0xf] = 0.0f; out[0x10] = BF(body, 0x94); out[0x11] = 0.0f;
        out[0x12] = 0.0f; out[0x13] = BF(body, 0x94); out[0x14] = 0.0f;
        out[0x15] = 0.0f; out[0x16] = BF(body, 0x94); out[0x17] = 0.0f;
        break;
    default:
        out[0xc] = -BF(body, 0x90); out[0xd] = BF(body, 0x94);  out[0xe] = BF(body, 0x98);
        out[0xf] = BF(body, 0x90);  out[0x10] = BF(body, 0x94); out[0x11] = BF(body, 0x98);
        out[0x12] = BF(body, 0x90); out[0x13] = BF(body, 0x94); out[0x14] = -BF(body, 0x98);
        out[0x15] = -BF(body, 0x90); out[0x16] = BF(body, 0x94); out[0x17] = -BF(body, 0x98);
        break;
    }
    k = DAT_00593965;
    out[0x18] = (out[0] + out[3] + out[0xc] + out[0xf]) * k;
    out[0x19] = (out[1] + out[4] + out[0xd] + out[0x10]) * k;
    out[0x1a] = (out[2] + out[5] + out[0xe] + out[0x11]) * k;
    out[0x1b] = (out[6] + out[9] + out[0x12] + out[0x15]) * k;
    out[0x1c] = (out[7] + out[10] + out[0x13] + out[0x16]) * k;
    out[0x1d] = (out[8] + out[0xb] + out[0x14] + out[0x17]) * k;
    out[0x1e] = (out[0] + out[9] + out[0xc] + out[0x15]) * k;
    out[0x1f] = (out[1] + out[10] + out[0xd] + out[0x16]) * k;
    out[0x20] = (out[2] + out[0xb] + out[0xe] + out[0x17]) * k;
    out[0x21] = (out[3] + out[6] + out[0xf] + out[0x12]) * k;
    out[0x22] = (out[4] + out[7] + out[0x10] + out[0x13]) * k;
    out[0x23] = (out[5] + out[8] + out[0x11] + out[0x14]) * k;
    out[0x24] = (out[0xc] + out[0xf] + out[0x12] + out[0x15]) * k;
    out[0x25] = (out[0xd] + out[0x10] + out[0x13] + out[0x16]) * k;
    out[0x26] = (out[0xe] + out[0x11] + out[0x14] + out[0x17]) * k;
    out[0x27] = (out[0] + out[3] + out[6] + out[9]) * k;
    out[0x28] = (out[1] + out[4] + out[7] + out[10]) * k;
    out[0x29] = (out[2] + out[5] + out[8] + out[0xb]) * k;
}

/* add the car to this frame list and resolve it against every car already in it that is close
   enough (box of half-diagonals +0x9c); skipped for network cars the local peer does not own */
/* 0x45e1b0 */
void collide_car_vs_other_cars(Car *car)
{
    int i;
    Car *other;
    CC_F32 float lim;

    ((Car **)&DAT_0068146c)[DAT_006816d4] = car;
    for (i = 0; i < DAT_006816d4; i++) {
        other = ((Car **)&DAT_0068146c)[i];
        if (BB(car, 6) == 0 || g_d651c != 2 || (*(int *)&g_opt_27c4) == 0 ||
            g_local_slot != BI(car, 0x1e8) || BB(other, 6) == 0) {
            lim = BF(car, 0x9c) + BF(other, 0x9c);
            if (fabs(BF(car, 0x10) - BF(other, 0x10)) < lim &&
                fabs(BF(car, 8) - BF(other, 8)) < lim &&
                fabs(BF(car, 0xc) - BF(other, 0xc)) < lim)
                collide_resolve_pair_repeat(car, other);
        }
    }
    DAT_006816d4 = DAT_006816d4 + 1;
}

/* per-car collision step: cooldown (+0x1cc), cars (unless net-restricted), dynamic objects, track
   objects (surface bit 0x40), track walls (bit 0x80), then the off-track position restore */
/* 0x45e2b0 */
void collide_update_car(Car *car)
{
    int do_cars = 1;

    if (BI(car, 0x1cc) > 0)
        BI(car, 0x1cc) = BI(car, 0x1cc) - 1;
    if (BB(car, 4) != 0) {
        if (BI(car, 0x1cc) != 0)
            do_cars = 0;
        if (BB(car, 6) != 0 && g_d651c == 2) {
            if (BI(car, 0x800) == 1 || BI(car, 0x800) == 4)
                do_cars = 0;
            if ((*(int *)&g_opt_27c4) != 0 && g_local_slot != BI(car, 0x1e8))
                do_cars = 0;
        }
        if (do_cars)
            collide_car_vs_other_cars(car);
        collide_car_vs_dynamic_objects(car);
        if ((BB(car, 0x1d4) & 0x40) != 0 && do_cars)
            collide_car_vs_track_objects(car);
        if ((BB(car, 0x1d4) & 0x80) != 0)
            collide_car_vs_track_walls(car);
        rbody_restore_last_pos_when_offtrack(car);
    }
}
