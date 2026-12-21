/* seg008: AI car physics (aiphys_*): recovery state, gear/rpm, steering/throttle controllers and the
   per-frame step of racer and traffic cars. The original was compiled with the frame pointer and
   every float local lives in memory; each float temporary below mirrors one stack slot of the asm.
   Car fields are accessed by raw offset (CF = float, CI = int, CU = unsigned, CB = byte, CW = word). */
#include "nfs4.h"
#include <math.h>

#define CF(c, o) (*(float *)((char *)(c) + (o)))
#define CI(c, o) (*(int *)((char *)(c) + (o)))
#define CU(c, o) (*(unsigned int *)((char *)(c) + (o)))
#define CB(c, o) (*(unsigned char *)((char *)(c) + (o)))
#define CW(c, o) (*(unsigned short *)((char *)(c) + (o)))


/* AI tuning block at 0x5cca40 (set by aiphys_init_params) and per-frame controller outputs */


/* hook_stub_identity_b is really a debug-print stub: the AI code passes one more (double) argument */
typedef int (__cdecl *hook_print_fn)(int, int, int, int, const void *, double);
#define hook_print ((hook_print_fn)(uintptr_t)hook_stub_identity_b)

/* clamp x to [-k, k] the way the original does it (min first, then max; NaN falls out as -k) */
#define CLAMP(x, k) do { if ((x) > (k)) (x) = (k); if (!((x) >= -(k))) (x) = -(k); } while (0)

/* o = v * m for a row vector v[3] and a 3x3 matrix m (row-major), without rounding the partial sums */
#define MULMAT3(o, v, m) \
    (o)[0] = (v)[0] * (m)[0] + (v)[1] * (m)[3] + (v)[2] * (m)[6]; \
    (o)[1] = (v)[0] * (m)[1] + (v)[1] * (m)[4] + (v)[2] * (m)[7]; \
    (o)[2] = (v)[0] * (m)[2] + (v)[1] * (m)[5] + (v)[2] * (m)[8];

/* tuning constants stored by aiphys_init_params: {address, raw float bits} */
static const struct { unsigned int *addr; unsigned int bits; } aiphys_defaults[] = {
    {(unsigned int *)&ai_dt, 0}, {(unsigned int *)&ai_substeps, 0}, {(unsigned int *)&DAT_005cca48, 0x40400000}, {(unsigned int *)&DAT_005cca4c, 0x40a00000},
    {(unsigned int *)&DAT_005cca50, 0x42000000}, {(unsigned int *)&DAT_005cca54, 0x42180000}, {(unsigned int *)&DAT_005cca58, 0x40800000}, {(unsigned int *)&DAT_005cca5c, 0x40200000},
    {(unsigned int *)&DAT_005cca60, 0x3f4ccccd}, {(unsigned int *)&DAT_005cca64, 0x3f4ccccd}, {(unsigned int *)&DAT_005cca68, 0x40a00000}, {(unsigned int *)&DAT_005cca6c, 0x41b2cfdf},
    {(unsigned int *)&DAT_005cca70, 0x3e041893}, {(unsigned int *)&DAT_005cca74, 0x3c449ba6}, {(unsigned int *)&DAT_005cca7c, 0x42000000}, {(unsigned int *)&DAT_005cca80, 0x43700000},
    {(unsigned int *)&DAT_005cca84, 0x41e00000}, {(unsigned int *)&DAT_005cca88, 0x40800000}, {(unsigned int *)&DAT_005cca8c, 0x40c00000}, {(unsigned int *)&DAT_005cca90, 0x40000000},
    {(unsigned int *)&DAT_005cca94, 0x40a00000}, {(unsigned int *)&DAT_005cca9c, 0x3e19999a}, {(unsigned int *)&DAT_005ccaa0, 0x3da3d70a}, {(unsigned int *)&DAT_005ccaa8, 0x41800000},
    {(unsigned int *)&DAT_005ccaac, 0x42180000}, {(unsigned int *)&DAT_005ccab0, 0x40400000}, {(unsigned int *)&DAT_005ccab4, 0x40200000}, {(unsigned int *)&DAT_005ccab8, 0x3fcccccd},
    {(unsigned int *)&DAT_005ccabc, 0x3f4ccccd}, {(unsigned int *)&DAT_005ccac0, 0x41200000}, {(unsigned int *)&DAT_005ccac8, 0x3c23d70a}, {(unsigned int *)&DAT_005ccacc, 0x3ca3d70a},
    {(unsigned int *)&DAT_005ccad4, 0x42000000}, {(unsigned int *)&DAT_005ccad8, 0x42200000}, {(unsigned int *)&DAT_005ccadc, 0x40c00000}, {(unsigned int *)&DAT_005ccae0, 0x40400000},
    {(unsigned int *)&DAT_005ccae4, 0x40400000}, {(unsigned int *)&DAT_005ccae8, 0x3f800000}, {(unsigned int *)&DAT_005ccaec, 0x41200000}, {(unsigned int *)&DAT_005ccaf4, 0x3e4ccccd},
    {(unsigned int *)&DAT_005ccaf8, 0x3d23d70a}, {(unsigned int *)&DAT_005ccb00, 0x42000000}, {(unsigned int *)&DAT_005ccb04, 0x41200000}, {(unsigned int *)&DAT_005ccb08, 0x40a00000},
    {(unsigned int *)&DAT_005ccb0c, 0x40400000}, {(unsigned int *)&DAT_005ccb10, 0x40400000}, {(unsigned int *)&DAT_005ccb14, 0x3e4ccccd}, {(unsigned int *)&DAT_005ccb18, 0x3f800000},
    {(unsigned int *)&DAT_005ccb20, 0x3e4ccccd}, {(unsigned int *)&DAT_005ccb24, 0x3d23d70a}, {(unsigned int *)&DAT_005ccb28, 0}
};

/* empty function */
/* 0x40cd00 */
void aiphys_noop(void)
{
}

/* level start: reset the tuning block */
/* 0x40cd10 */
void aiphys_level_init(void)
{
    aiphys_init_params();
}

/* store the AI tuning constants (raw float bit patterns) and clear the 0x1c bytes after the heading outputs */
/* 0x40cd20 */
void aiphys_init_params(void)
{
    int i;

    for (i = 0; i < sizeof(aiphys_defaults) / sizeof(aiphys_defaults[0]); i++)
        *aiphys_defaults[i].addr = aiphys_defaults[i].bits;
    memclear(((char *)&ai_heading_cur), 0x1c);
}

/* returns its argument */
/* 0x40cf40 */
int aiphys_identity_stub(int x)
{
    return x;
}

/* recovery state machine: +0x834 = 1 while recovering, +0x830 = expiry tick, +0x5a8 bit 0x40 = timer armed.
   mode 0: start, 1: stop, 2: toggle/continue (arm if idle, otherwise check the timer) */
/* 0x40cf60 */
void aiphys_set_recovery_state(Car *car, unsigned int mode, int ticks)
{
    char *c = (char *)car;

    if (mode == 0) {
        CI(c, 0x834) = 1;
        if (ticks == 0) {
            CB(c, 0x5a8) &= 0xbf;
        } else {
            CI(c, 0x830) = g_frame_tick + ticks;
            CB(c, 0x5a8) |= 0x40;
        }
        return;
    }
    if (mode < 2) {
        CI(c, 0x834) = 0;
        CB(c, 0x5a8) &= 0xbf;
        return;
    }
    if (CI(c, 0x834) != 1) {
        CI(c, 0x834) = 1;
        if (ticks == 0) {
            CB(c, 0x5a8) &= 0xbf;
        } else {
            CI(c, 0x830) = g_frame_tick + ticks;
            CB(c, 0x5a8) |= 0x40;
        }
        return;
    }
    CI(c, 0x834) = 0;
    if (CB(c, 0x5a8) & 0x40) {
        if (g_frame_tick < CI(c, 0x830))
            CI(c, 0x834) = 1;
    }
}

/* while recovering: re-arm if the timer has not run out, otherwise clear +0x828 */
/* 0x40d080 */
void aiphys_expire_recovery_state(Car *car)
{
    char *c = (char *)car;

    if (CI(c, 0x834) == 1) {
        if ((CB(c, 0x5a8) & 0x40) && g_frame_tick > CI(c, 0x830))
            aiphys_set_recovery_state(car, 1, 0);
        else
            CI(c, 0x828) = 0;
    }
}

/* after an impact: impact normal (+0x1b0) in the body frame; start/stop recovery when driving backwards slowly */
/* 0x40d0e0 */
void aiphys_check_recovery_from_velocity(Car *car)
{
    char *c = (char *)car;
    float t[9];
    CC_F32 float b[3];
    unsigned int state;

    if ((CB(c, 0x1f8) & 2) && (CU(c, 0x1ac) & 0x7fffffff)) {
        mat3_transpose((float *)(c + 0x34), t);
        b[0] = CF(c, 0x1b0) * t[0] + CF(c, 0x1b4) * t[3] + CF(c, 0x1b8) * t[6];
        b[1] = CF(c, 0x1b0) * t[1] + CF(c, 0x1b4) * t[4] + CF(c, 0x1b8) * t[7];
        b[2] = CF(c, 0x1b0) * t[2] + CF(c, 0x1b4) * t[5] + CF(c, 0x1b8) * t[8];
        state = CU(c, 0x834);
        if (state == 0) {
            if (CI(c, 0x824) < 0x41200000 && 0.0f > b[2])    /* speed < 10.0 (compared as int bits) */
                aiphys_set_recovery_state(car, 0, 0xa0);
        } else if (state == 1) {
            aiphys_set_recovery_state(car, 1, 0xa0);    /* the original's compare with b[2] is dead code */
        }
    }
}

/* collision callback for track objects */
/* 0x40d1e0 */
void aiphys_on_track_object_hit(Car *car)
{
    char *c = (char *)car;

    if (((CB(c, 0x1f8) & 2) || (CB(c, 0x1f9) & 2)) && (CU(c, 0x1ac) & 0x7fffffff)
        && !(CF(c, 0x824) >= DAT_005914e0)) {
        aiphys_set_recovery_state(car, 2, 0xa0);
        if (CI(c, 0x834) == 1)
            CI(c, 0x5e4) += 1;
    }
}

/* collision callback for track walls */
/* 0x40d260 */
void aiphys_on_track_wall_hit(Car *car, float *normal)
{
    char *c = (char *)car;
    CC_F32 float d;

    if ((CU(c, 0x1ac) & 0x7fffffff) && !(CF(c, 0x824) >= DAT_005914e8)) {
        d = vec3_dot((float *)(c + 0x4c), normal);
        if (!(d >= DAT_005914f0)) {
            aiphys_set_recovery_state(car, 2, 0xa0);
            if (CI(c, 0x834) == 1)
                CI(c, 0x5e4) += 1;
        }
    }
}

/* pick the gear whose rpm at the current speed is closest to the wanted rpm, then ease +0x4e0 (rpm) towards it */
/* 0x40d2e0 */
void aiphys_update_gear_and_rpm(Car *car)
{
    char *c = (char *)car;
    char *perf;
    CC_F32 double lim;
    CC_F32 float rpm_hold, rpm_want, best, ratio_rpm, diff;
    int target_rpm, gear, i;

    lim = aitrack_get_speed_limit(CI(c, 0xf8)) + DAT_005914f8;
    perf = *(char **)PSLOT(Car, c, 0x474);
    if (fabs(CF(c, 0x804)) > lim) {
        rpm_hold = CI(perf, 0x178) * DAT_00591500;
        lim = CF(c, 0x824) + DAT_00591508;
        if (fabs(CF(c, 0x804)) > lim)
            rpm_want = CI(perf, 0x178) - 200;
        else
            rpm_want = CI(perf, 0x178) * DAT_00591510;
    } else {
        rpm_hold = CI(perf, 0x178) * DAT_00591518;
        rpm_want = CI(perf, 0x178) * DAT_00591520;
    }
    if (CI(c, 0x5d8) > 0) {
        CI(c, 0x5d8) -= ai_substeps;
        target_rpm = cc_ftoi(rpm_hold);
    } else {
        gear = 0;                 /* uninitialised in the original when no gear qualifies */
        target_rpm = 0;
        if (CI(c, 0x834) == 1) {
            gear = 0;
            ratio_rpm = -CF(perf, 0x98) * CF(c, 0x824);
            target_rpm = cc_ftoi(ratio_rpm);
        } else {
            best = 100000.0f;
            for (i = 2; i < CI(perf, 0xc); i++) {
                ratio_rpm = CF(perf, 0x98 + i * 4) * CF(c, 0x824);
                diff = fabs(ratio_rpm - rpm_want);
                if (!(diff >= best)) {
                    best = diff;
                    gear = i;
                    target_rpm = cc_ftoi(ratio_rpm);
                }
            }
        }
        if (target_rpm < CI(perf, 0x174))
            target_rpm = CI(perf, 0x174);
        if (CB(c, 0x453) != gear) {
            CI(c, 0x5d8) = CI(perf, 0x14);
            CB(c, 0x453) = (unsigned char)gear;
            CB(c, 0x44e) = CB(c, 0x453);
        }
    }
    if (target_rpm > CI(c, 0x4e0))
        CI(c, 0x4e0) += (target_rpm - CI(c, 0x4e0)) >> 3;
    else if (target_rpm < CI(c, 0x4e0))
        CI(c, 0x4e0) -= (CI(c, 0x4e0) - target_rpm) >> 3;
}

/* brake/throttle limit from the performance record (+0x18c), reduced in some states; 0 when coasting */
/* 0x40d550 */
float aiphys_get_throttle(Car *car, float speed_err)
{
    char *c = (char *)car;
    char *perf;
    CC_F32 float m;

    if (CB(c, 0x451) == 0xff && !(CU(c, 0x804) & 0x7fffffff) && !(fabs(speed_err) >= DAT_00591528))
        return 0.0f;
    CB(c, 0x451) = 0xff;
    perf = *(char **)PSLOT(Car, c, 0x474);
    m = CF(perf, 0x18c);
    if (CB(c, 0x1f8) & 0x20)
        m = m * DAT_00591530;
    if (0.0f > CF(c, 0x43c))
        m = m * DAT_00591530;
    if (CB(c, 0x1f9) & 2) {
        m = m * DAT_00591538;
    } else if (CU(c, 0x824) & 0x7fffffff) {
        if (speed_err > DAT_00591540)
            CB(c, 0x451) = 0;
    }
    return m;
}

/* grip table lookup [+0x1d8 * 3 + +0xe0], boosted when +0x4dc is set */
/* 0x40d650 */
float aiphys_get_grip_scale(Car *car)
{
    char *c = (char *)car;
    CC_F32 float v;

    v = (&g_grip_table)[CI(c, 0x1d8) * 3 + CI(c, 0xe0)];
    if (CI(c, 0x4dc) != 0)
        v = (1.0 + v) * DAT_00591544;
    return v;
}

/* world velocity +0x58 into the body frame, scale the lateral part down when the body-frame velocity is
   small, and back to world */
/* 0x40d6b0 */
void aiphys_limit_lateral_velocity(Car *car)
{
    char *c = (char *)car;
    char *perf;
    float t[9];
    float l[3];
    float w[3];
    CC_F32 float a, lim, r, m;
    float *vel = (float *)(c + 0x58);
    float *rot = (float *)(c + 0x34);

    if (CI(c, 0x43c) > 0x410f0cb3)
        return;
    mat3_transpose(rot, t);
    MULMAT3(l, vel, t)
    a = fabs(CF(c, 0x434));
    if (fabs(CF(c, 0x43c)) > a) {
        perf = *(char **)PSLOT(Car, c, 0x474);
        lim = fabs(l[1]) * DAT_00591548 * CF(perf, 0x210) * DAT_00591550;
        if (fabs(CF(c, 0x43c)) < lim && fabs(CF(c, 0x434)) < lim) {
            r = CF(c, 0x43c) / lim;
            r = fabs(r);
            m = (r < DAT_00591558) ? r : DAT_00591558;
            l[1] = l[1] * m;
        }
    } else {
        a = fabs(CF(c, 0x434));
        if (fabs(CF(c, 0x43c)) < a && vec3_length((float *)(c + 0x434)) < DAT_00591560) {
            perf = *(char **)PSLOT(Car, c, 0x474);
            lim = fabs(l[1]) * DAT_00591548 * CF(perf, 0x210) * DAT_00591550;
            if (fabs(CF(c, 0x43c)) < lim && fabs(CF(c, 0x434)) < lim) {
                r = CF(c, 0x43c) / lim;
                r = fabs(r);
                m = (r < DAT_00591558) ? r : DAT_00591558;
                l[1] = l[1] * m;
            }
        }
    }
    MULMAT3(w, l, rot)
    vel[0] = w[0];
    vel[1] = w[1];
    vel[2] = w[2];
}

/* target speed for the AI car from the per-car speed table, with all the scale factors */
/* 0x40d910 */
float aiphys_get_target_speed(Car *car)
{
    char *c = (char *)car;
    char *perf = *(char **)PSLOT(Car, c, 0x474);
    CC_F32 float cap, v, t, a, b, cc, d, m, rr;
    int idx, diff, s, lvl;
    unsigned int d2;

    CB(c, 0x451) = 0;
    if (CB(c, 0x1f8) & 0x20)
        cap = CF(c, 0x6e4);
    else if ((CB(c, 0x1f9) & 2) && CI(c, 0x800) == 1)
        cap = CF(perf, 0x180) * DAT_00591568;
    else
        cap = CF(perf, 0x180);
    if (CB(c, 0x1f9) & 2) {
        if ((CB(c, 0x1f8) & 1) && CF(c, 0x824) > cap)
            return 0.0f;
    } else {
        if ((g_damage_mode == 0 || g_damage_mode == 2) && (CU(c, 0x578) & 0x7fffffff)) {
            t = CF(c, 0x578) * DAT_0059156c;
            t = 1.0 - t;
            cap = cap * t;
        }
        if (CB(c, 0x1f8) & 1) {
            if (!(cap * CF(c, 0x81c) >= CF(c, 0x824)))
                return 0.0f;
        }
    }
    if (CF(c, 0x824) > cap)
        return CF(c, 0x824) * DAT_00591570;
    idx = cc_fistp(CF(c, 0x824) + DAT_00591578);
    if (idx >= 0x6f)
        idx = 0x6f;
    if (!(idx > 0))
        idx = 0;
    v = CF(perf, 0x2a4 + idx * 4);
    if (CI(c, 0xf4) > 100) {
        d2 = (*(unsigned int *)&g_opt_d10);
        if (d2 == 0)
            v = v * DAT_00591580;
        else if (d2 == 1)
            v = v * DAT_00591584;
        if (g_d651c == 2)
            v = v * DAT_00591568;
    }
    v = aiphys_get_grip_scale(car) * v;
    if (CI(c, 0x690) > 0)
        v = v * DAT_00591588;
    if ((CB(c, 0x1f9) & 2) && CI(c, 0x800) == 1) {
        diff = CI(c, 0xf8) - *(int *)((*(char * *)&DAT_00661d08p) + 0xf8);
        if (CB(c, 0x1f8) & 0x80) {
            v = v * DAT_0059158c;
        } else if (diff > -8 && diff < 0x14) {
            s = CI(c, 0x7fa) >> 16;
            if (!(s > 0))
                s = -s;
            if (s > 10) {
                v = v * DAT_00591590;
            } else {
                s = CI(c, 0x7fa) >> 16;
                if (!(s > 0))
                    s = -s;
                if (s > 5)
                    v = v * DAT_00591588;
                else
                    v = v * DAT_00591594;
            }
        } else {
            v = v * DAT_00591598;
        }
    }
    if ((CB(c, 0x1f8) & 0x10) && idx < 2) {
        if (v > DAT_0059159c)
            v = DAT_0059159c;
    }
    if ((CB(c, 0x1f8) & 8) && !(CB(c, 0x1f9) & 2)) {
        lvl = aidrv_get_profile_level_clamped(car);
        if (lvl == 0)
            v = v * DAT_005915a0;
        else if (lvl == 1)
            v = v * DAT_005915a8;
    }
    if ((g_damage_mode == 0 || g_damage_mode == 2) && !(CB(c, 0x1f9) & 2)) {
        t = (CF(c, 0x560) + CF(c, 0x564)) * DAT_005915b0;
        t = t * DAT_005915b8;
        v = (1.0 - t) * v;
        t = DAT_005915b8 * CF(c, 0x57c);
        v = (1.0 - t) * v;
        t = CF(c, 0x578) * DAT_005915bc;
        v = (1.0 - t) * v;
    }
    if (CB(c, 0x1f8) & 1) {
        a = CF(perf, 0x184) + DAT_005915c0;
        b = CF(perf, 0x20c);
        cc = -CF(c, 0x50) * DAT_005915c4;
        d = fabs(cc - a);
        m = !(d >= 0.0f) ? 0.0f : ((d > DAT_005915bc) ? DAT_005915bc : d);
        t = fabs(cc) * m;
        rr = 1.0 - t * b;
        v = v * rr;
    }
    return v;
}

/* side vector (+0x24 of the track node two ahead of or behind the car, by driving side) dotted with the velocity */
/* 0x40dd90 */
float aiphys_get_lane_side_dist(Car *car)
{
    char *c = (char *)car;
    int x, idx;
    char *node;
    float side[3];
    CC_F32 float r;

    x = ((CB(c, 0x5a9) & 2) == 0) ^ g_reverse_dir;
    if (x) {
        idx = CI(c, 0xf8) + 2;
        if (!(idx < g_track_node_count))
            idx = idx - g_track_node_count;
    } else {
        idx = CI(c, 0xf8) - 2;
        if (idx < 0)
            idx = idx + g_track_node_count;
    }
    node = (char *)g_track_nodes + idx * 0x54;
    side[0] = CF(node, 0x24);
    side[1] = CF(node, 0x28);
    side[2] = CF(node, 0x2c);
    r = vec3_dot((float *)(c + 0x14), side);
    return r;
}

/* heading error in turns (wrapped to about [-0.5, 0.5]) between the car's yaw and the steering target */
/* 0x40dfa0 */
void aiphys_compute_heading_error(Car *car)
{
    char *c = (char *)car;
    CC_F32 double ang, a, e, e2;
    Vec3f tv;

    if (CI(c, 0x208) > 0)
        ang = CI(c, 0x208) * DAT_005915c8;
    else
        ang = (CI(c, 0x208) + 0x200) * DAT_005915d0 + DAT_005915d8;
    ai_heading_want = ang;
    tv = aitrack_get_steer_target_vector(car);
    *(Vec3f *)(c + 0x80c) = tv;
    a = cc_fpatan_st(CF(c, 0x814), CF(c, 0x80c)) * DAT_005915e0;
    ai_heading_cur = a;
    if (0.0 > a)
        ai_heading_cur = 1.0 + ai_heading_cur;
    e = ai_heading_want - ai_heading_cur;
    ai_heading_err = e;
    if (!(e >= DAT_005915e8))
        ai_heading_err = 1.0 + e;
    e2 = ai_heading_err;
    if (e2 > DAT_005915d8)
        ai_heading_err = e2 + DAT_005915f0;
}

/* acceleration from the force block, integrate velocities, apply damping and the steering command */
/* 0x40e0a0 */
void aiphys_integrate_motion(Car *car)
{
    char *c = (char *)car;
    float *m = (float *)(c + 0x34);
    float *lin = (float *)(c + 0x428);
    float *ang = (float *)(c + 0x2dc);
    float *g = (&ai_force);
    float *nm = (float *)(c + 0xa4);
    float t[3], w[3];
    CC_F32 float dt, damp;
    int i, v;

    MULMAT3(t, lin, m)
    memcpy(c + 0x2d0, t, 12);
    MULMAT3(t, g, nm)
    CF(c, 0x2d0) = CF(c, 0x2d0) + t[0];
    CF(c, 0x2d4) = CF(c, 0x2d4) + t[1];
    CF(c, 0x2d8) = CF(c, 0x2d8) + t[2];
    MULMAT3(w, ang, m)
    CF(c, 0x2dc) = w[0];
    CF(c, 0x2e0) = w[1];
    CF(c, 0x2e4) = w[2];
    dt = ai_dt;
    CF(c, 0x14) = CF(c, 0x2d0) * dt + CF(c, 0x14);
    CF(c, 0x18) = CF(c, 0x2d4) * dt + CF(c, 0x18);
    CF(c, 0x1c) = CF(c, 0x2d8) * dt + CF(c, 0x1c);
    CF(c, 0x58) = CF(c, 0x2dc) * dt + CF(c, 0x58);
    CF(c, 0x5c) = CF(c, 0x2e0) * dt + CF(c, 0x5c);
    CF(c, 0x60) = dt * CF(c, 0x2e4) + CF(c, 0x60);
    if ((*(unsigned int *)&ai_damp) & 0x7fffffff) {
        damp = ai_damp;
        for (i = 0; i < ai_substeps; i++) {
            CF(c, 0x14) = CF(c, 0x14) * damp;
            CF(c, 0x18) = CF(c, 0x18) * damp;
            CF(c, 0x1c) = CF(c, 0x1c) * damp;
        }
    }
    if (!(CB(c, 0x1f9) & 2)) {
        v = cc_fistp(ai_heading_err * DAT_005915f8 * DAT_005915fc) * 0xff >> 16;
        if (v < -0x7f)
            v = -0x7f;
        else if (v > 0x7f)
            v = 0x7f;
        CI(c, 0x464) = v;
    }
}

/* on the ground and upright: clear slip, damp the body-frame velocities and rebuild the world velocities */
/* 0x40e340 */
void aiphys_apply_ground_contact(Car *car)
{
    char *c = (char *)car;
    float *rot = (float *)(c + 0x34);
    float *lv = (float *)(c + 0x434);
    float *la = (float *)(c + 0x440);
    double t;
    CC_F32 float a;

    if (CW(c, 0x1a4) != 0)
        return;
    if (CI(c, 0x80) < 0x3f666666)
        return;
    CI(c, 0x510) = 0;
    CI(c, 0x514) = 0;
    CI(c, 0x4e4) = 0;
    CI(c, 0x500) = 0;
    CI(c, 0x464) = 0;
    CB(c, 0x450) = 0;
    CB(c, 0x454) = 0;
    CB(c, 0x455) = 0;
    CB(c, 0x451) = 0xff;
    CB(c, 0x4ec) |= 2;
    if (!(CF(c, 0x19c) >= DAT_00591600))
        CF(c, 0x43c) = CF(c, 0x43c) * DAT_00591608;
    else
        CF(c, 0x43c) = CF(c, 0x43c) * DAT_00591610;
    CF(c, 0x434) = CF(c, 0x434) * DAT_00591618;
    CF(c, 0x444) = CF(c, 0x444) * DAT_00591620;
    t = CF(c, 0x43c);
    if (!(t >= DAT_00591628) && t > DAT_00591630)
        CF(c, 0x43c) = t * DAT_00591620;
    else
        CF(c, 0x514) = fabs(CF(c, 0x43c)) * DAT_00591638;
    if (fabs(CF(c, 0x444)) > DAT_00591640)
        CF(c, 0x514) = fabs(CF(c, 0x444)) + CF(c, 0x514);
    a = fabs(CF(c, 0x434));
    if (fabs(CF(c, 0x43c)) < a) {
        CF(c, 0x510) = fabs(CF(c, 0x434));
        CF(c, 0x514) = fabs(CF(c, 0x434));
        CF(c, 0x434) = CF(c, 0x434) * DAT_00591640;
    }
    {
        float *vel = (float *)(c + 0x14);
        float *avl = (float *)(c + 0x58);
        MULMAT3(vel, lv, rot)
        MULMAT3(avl, la, rot)
    }
}


/* fills `flag` for the "slip" boost of the drive_* controllers: depends on the profile level and the tick */
#define SLIP_PERMIT(car, flag) do { \
    unsigned int lvl_ = aidrv_get_profile_level_clamped(car); \
    (flag) = 0; \
    if (lvl_ == 0) (flag) = 1; \
    else if (lvl_ == 1) { if (g_frame_tick & 0x20) (flag) = 1; } \
    else { if (!(g_frame_tick & 0x60)) (flag) = 1; } \
} while (0)

/* the original's inline random number: advances g_rand_state and returns 14 * (middle 16 bits) >> 16 */
#define AI_RAND(out) do { \
    unsigned int prod_ = g_lcg_state * g_rand_mult; \
    g_rand_prod = prod_; \
    g_lcg_state = prod_ & 0xffff; \
    (out) = (((g_rand_prod & 0x00ffff00) >> 8) * 14) >> 16; \
} while (0)

/* steering/throttle controller that follows the racing line */
/* 0x40e610 */
void aiphys_drive_on_line(Car *car)
{
    char *c = (char *)car;
    char *perf;
    int dir;
    CC_F32 float one, lane, steer, rot, spd;
    CC_F32 float rr;
    CC_F32 float gs, w, slip, k, z;
    CC_F32 float ret0;
    CC_F32 float err_a, err_b, lat, h, q, f18, f10, f40, f1c, f4c;

    ret0 = 0.0f;
    dir = (((CB(c, 0x5a9) & 2) != 0) ^ g_reverse_dir) ? -1 : 1;
    ai_damp = 0;
    lane = aiphys_get_lane_side_dist(car);
    one = 1.0f;
    steer = -ai_heading_err * DAT_005cca5c;
    CLAMP(steer, DAT_005cca60);
    err_a = CF(c, 0x818) - CF(c, 0x828);
    lat = -err_a * DAT_005cca4c;
    CLAMP(lat, DAT_005cca50);
    spd = CF(c, 0x19c) * DAT_00591658;
    CLAMP(lat, spd);
    if (!(CF(c, 0x824) >= DAT_005cca6c)) {
        h = CF(c, 0x824) * DAT_005cca70;
        CLAMP(lat, h);
        h = CF(c, 0x824) * DAT_005cca74;
        CLAMP(steer, h);
    }
    err_b = CF(c, 0x444) - steer;
    rot = -err_b * DAT_005cca68;
    CLAMP(rot, DAT_005cca64);
    f18 = CF(c, 0x43c) * DAT_00591660 + 1.0;
    if ((CB(c, 0x1f9) & 2) && CI(c, 0x800) == 1)
        f18 = 10.0f;
    f10 = DAT_005cca54 * f18;
    f40 = DAT_005cca58 * f18;
    if (!(1.0 >= CF(c, 0x81c))) {
        f10 = f10 * CF(c, 0x81c);
        f40 = CF(c, 0x81c) * f40;
    }
    q = lane - lat;
    f1c = (float)(-dir) * q * f40;
    CLAMP(f1c, f10);
    f1c = f1c * one;
    f4c = dir * CF(c, 0x804) - dir * CF(c, 0x820);
    if (!(0.0f >= f4c))
        rr = aiphys_get_target_speed(car);
    else
        rr = -aiphys_get_throttle(car, f4c);
    if (0.0f > rr)
        ret0 = 1.0f;
    if (!((CB(c, 0x1f9) & 2) && CI(c, 0x800) == 1)) {
        if (CI(c, 0x824) > 0x410f0cb3 && !(0.0f >= rr)) {
            perf = *(char **)PSLOT(Car, c, 0x474);
            gs = aiphys_get_grip_scale(car);
            w = -CF(perf, 0x1fc);
            slip = sin_rev(fabs(ai_heading_err * DAT_00591664)) * gs * w * DAT_00591668 * DAT_0059166c
                   * CF(*(char **)PSLOT(Car, c, 0x474), 0x200);
            if (g_damage_mode == 0 || g_damage_mode == 2) {
                k = (CF(c, 0x558) + CF(c, 0x55c) + CF(c, 0x568) + CF(c, 0x56c)) * DAT_00591670;
                k = k * DAT_00591678;
                slip = (1.0 + k) * slip;
            }
            if (0.0f > slip) {
                rr = rr + slip;
                hook_print(0xc, 1, 0x3c, CI(c, 0x2a4) + 0xb, (const void *)&DAT_00591648, (double)slip);
            }
        }
    }
    if (!((CB(c, 0x1f9) & 2) && CI(c, 0x800) == 1)) {
        if (0.0f > CF(c, 0x43c))
            *(unsigned int *)&rr ^= 0x80000000u;
    }
    if (!((CB(c, 0x1f9) & 2) && CI(c, 0x800) == 1))
        rr = rr * one;
    z = fabs(lane) + DAT_0059167c;
    if (!(0.0f >= z)) {
        CF(c, 0x510) = z * DAT_00591680;
        if (*(unsigned int *)&ret0 & 0x7fffffff)
            CF(c, 0x514) = z * DAT_00591658;
        else
            CI(c, 0x514) = 0;
    } else {
        CI(c, 0x510) = 0;
        CI(c, 0x514) = 0;
    }
    CI(c, 0x428) = 0;
    CI(c, 0x42c) = 0;
    CI(c, 0x430) = 0;
    (&ai_force)[0] = dir * f1c;
    DAT_005ccb40 = 0;
    (&ai_force)[2] = dir * rr;
    CI(c, 0x2dc) = 0;
    CF(c, 0x2e0) = rot;
    CI(c, 0x2e4) = 0;
}

/* controller used at low speed or in recovery: steer with the heading error, target speed or reverse */
/* 0x40eba0 */
void aiphys_drive_low_speed(Car *car)
{
    char *c = (char *)car;
    CC_F32 float a, b, rot, d, e;
    CC_F32 float r;
    CC_F32 float h, t14, t34, c1, c2, q;

    a = -ai_heading_err * DAT_005ccab4;
    ai_damp = 0;
    CLAMP(a, DAT_005ccab8);
    t14 = fabs(CF(c, 0x19c) * DAT_005ccacc);
    CLAMP(a, t14);
    h = ai_heading_err;
    if (0.0f > h)
        b = -cc_sin((h + 1.0) * DAT_00591688) * CF(c, 0x43c);
    else
        b = cc_sin(h * DAT_00591688) * CF(c, 0x43c);
    CLAMP(b, DAT_005ccaa8);
    t34 = fabs(CF(c, 0x19c) * DAT_005ccac8);
    CLAMP(b, t34);
    c1 = CF(c, 0x444) - a;
    rot = -c1 * DAT_005ccac0;
    CLAMP(rot, DAT_005ccabc);
    c2 = CF(c, 0x434) - b;
    d = -c2 * DAT_005ccab0;
    CLAMP(d, DAT_005ccaac);
    e = fabs(CF(c, 0x804));
    if (e > DAT_00591690)
        e = DAT_00591690;
    r = 0.0f;
    if (CI(c, 0x834) == 0) {
        q = e - CF(c, 0x43c);
        if (!(1.0 >= q))
            r = aiphys_get_target_speed(car);
        else
            r = -aiphys_get_throttle(car, q);
    } else {
        if (!(-e >= CF(c, 0x43c)))
            r = aiphys_get_target_speed(car);
        else
            r = -aiphys_get_throttle(car, 0.0f);
        *(unsigned int *)&r ^= 0x80000000u;
    }
    CF(c, 0x428) = d;
    CI(c, 0x42c) = 0;
    CF(c, 0x430) = r;
    (*(unsigned int *)&ai_force) = 0;
    DAT_005ccb40 = 0;
    DAT_005ccb44 = 0;
    CI(c, 0x2dc) = 0;
    CF(c, 0x2e0) = rot;
    CI(c, 0x2e4) = 0;
    if (CB(c, 0x1f8) & 8)
        aiphys_limit_lateral_velocity(car);
}

/* controller that corrects the lane position (with the random "slip" boost for weak drivers) */
/* 0x40ee90 */
void aiphys_drive_correct_lane(Car *car)
{
    char *c = (char *)car;
    char *perf;
    int flag, flag2;
    unsigned int n, d2, val;
    CC_F32 float one, ang, g, s, t, u, v, w, x, y, z, q, r, e, h, k, p;
    CC_F32 float aa;
    CC_F32 float mm, w2;

    one = 1.0f;
    flag = 0;
    ang = math_atan2(CF(c, 0x434), CF(c, 0x43c));
    g = aiphys_get_grip_scale(car);
    ai_damp = 1.0 - (1.0 - one) * DAT_005916a0;
    s = -ai_heading_err * DAT_005ccae0;
    CLAMP(s, DAT_005ccae4);
    t = s * DAT_005916a8;
    u = fabs(CF(c, 0x19c) * DAT_005ccaf8);
    CLAMP(s, u);
    CLAMP(t, DAT_005ccad4);
    CLAMP(t, CF(c, 0x19c));
    v = fabs(CF(c, 0x19c) * DAT_005ccaf4);
    CLAMP(t, v);
    w = CF(c, 0x444) - s;
    x = -w * DAT_005ccaec;
    x = x * DAT_005916b0;
    CLAMP(x, DAT_005ccae8);
    y = CF(c, 0x434) - t;
    z = -y * DAT_005ccadc;
    CLAMP(z, DAT_005ccad8);
    q = fabs(CF(c, 0x804)) - CF(c, 0x43c);
    if (!(1.0 >= q)) {
        r = aiphys_get_target_speed(car);
        if ((CB(c, 0x1f8) & 8) && CI(c, 0xf4) < 0x14 && !(r < CF(*(char **)PSLOT(Car, c, 0x474), 0x2a4)
                                                          || r > CF(*(char **)PSLOT(Car, c, 0x474), 0x2a4))) {
            AI_RAND(val);
            if (val == CU(c, 0x1e8)) {
                z = z + DAT_005916b8;
                x = z * DAT_005916b0 + x;
                flag = 1;
            }
        }
    } else {
        r = -aiphys_get_throttle(car, q);
    }
    e = fabs(ang) * DAT_005916bc * -CF(c, 0x434) * g * CF(*(char **)PSLOT(Car, c, 0x474), 0x1fc);
    z = z + e;
    if (CI(c, 0x824) > 0x410f0cb3) {
        perf = *(char **)PSLOT(Car, c, 0x474);
        h = fabs(ang) * DAT_005916bc * -CF(c, 0x43c) * g * CF(perf, 0x1fc) * DAT_005916c0;
        if (g_damage_mode == 0 || g_damage_mode == 2) {
            k = (CF(c, 0x558) + CF(c, 0x55c) + CF(c, 0x568) + CF(c, 0x56c)) * DAT_005916c8;
            k = k * DAT_005916c0;
            h = (1.0 + k) * h;
        }
        r = r + h;
        hook_print(0xc, 1, 0x3c, CI(c, 0x2a4) + 0xb, (const void *)&DAT_00591694, (double)h);
    }
    x = x - CF(c, 0x434) * DAT_005916d0;
    CI(c, 0x510) = 0;
    CI(c, 0x514) = 0;
    r = r * one;
    z = z * one;
    mm = (DAT_005916b8 >= one) ? DAT_005916b8 : one;
    x = mm * x;
    w2 = fabs(CF(c, 0x434));
    aa = fabs(e) + w2 + DAT_005916d8;
    if (!(0.0 >= aa)) {
        if (*(int *)&aa > 0x40000000)
            CF(c, 0x510) = aa * DAT_005916c0;
        CF(c, 0x514) = aa * DAT_005916b8;
        if (1.0f > g) {
            flag2 = 0;
            n = (g_frame_tick >> 2) & 7;
            if (!(g >= n * DAT_005916c8) && (CB(c, 0x1f8) & 8)) {
                SLIP_PERMIT(car, flag2);
                if (flag2) {
                    p = 1.0f;
                    if (g_damage_mode == 0 || g_damage_mode == 2) {
                        k = (CF(c, 0x568) + CF(c, 0x56c) + CF(c, 0x570) + CF(c, 0x574)) * DAT_005916c8;
                        p = 1.0 - k * DAT_005916b8;
                    }
                    d2 = (*(unsigned int *)&g_opt_d10);
                    if (d2 == 0) {
                        z = p * DAT_005916e0 * z;
                        x = (DAT_005916e8 - p) * DAT_005916f0 * x;
                    } else if (d2 == 1) {
                        z = p * DAT_005916f8 * z;
                        x = (DAT_005916e8 - p) * DAT_00591700 * x;
                    } else if (d2 == 2) {
                        z = p * DAT_00591708 * z;
                        x = (DAT_005916e8 - p) * DAT_00591710 * x;
                    }
                }
            }
        }
    }
    if (flag)
        CF(c, 0x514) = 10.0f;
    CF(c, 0x428) = z;
    CI(c, 0x42c) = 0;
    CF(c, 0x430) = r;
    (*(unsigned int *)&ai_force) = 0;
    DAT_005ccb40 = 0;
    DAT_005ccb44 = 0;
    CI(c, 0x2dc) = 0;
    CF(c, 0x2e0) = x;
    CI(c, 0x2e4) = 0;
}

/* like drive_correct_lane but with the boosted tuning set (used while the car is allowed to catch up) */
/* 0x40f570 */
void aiphys_drive_boosted(Car *car)
{
    char *c = (char *)car;
    int flag, flag2;
    unsigned int n, d2, val;
    CC_F32 float one, g, s, t, u, v, w, y, z, q, r, a, b, mm;

    one = 1.0f;
    flag = 0;
    ai_damp = 1.0 - (1.0 - one) * DAT_00591718;
    s = -ai_heading_err * DAT_005ccb0c;
    CLAMP(s, DAT_005ccb10);
    t = s * DAT_00591720;
    u = fabs(CF(c, 0x19c) * DAT_005ccb24);
    CLAMP(s, u);
    CLAMP(t, DAT_005ccb00);
    CLAMP(t, CF(c, 0x19c));
    v = fabs(CF(c, 0x19c) * DAT_005ccb20);
    CLAMP(t, v);
    w = CF(c, 0x444) - s;
    y = -w * DAT_005ccb18;
    CLAMP(y, DAT_005ccb14);
    a = CF(c, 0x434) - t;
    b = -a * DAT_005ccb08;
    CLAMP(b, DAT_005ccb04);
    q = fabs(CF(c, 0x804)) - CF(c, 0x43c);
    if (!(1.0 >= q)) {
        r = aiphys_get_target_speed(car);
        if ((CB(c, 0x1f8) & 8) && CI(c, 0xf4) < 0x14 && !(r < CF(*(char **)PSLOT(Car, c, 0x474), 0x2a4)
                                                          || r > CF(*(char **)PSLOT(Car, c, 0x474), 0x2a4))) {
            AI_RAND(val);
            if (val == CU(c, 0x1e8)) {
                b = b + DAT_00591728;
                y = b * DAT_00591730 + y;
                flag = 1;
            }
        }
    } else {
        r = -aiphys_get_throttle(car, q);
    }
    r = r * one;
    b = b * one;
    mm = (DAT_00591728 >= one) ? DAT_00591728 : one;
    y = mm * y;
    z = fabs(CF(c, 0x434)) + DAT_00591738;
    if (!(0.0 >= z)) {
        CF(c, 0x510) = z;
        CF(c, 0x514) = z;
        g = aiphys_get_grip_scale(car);
        if (1.0f > g) {
            flag2 = 0;
            n = (g_frame_tick >> 2) & 7;
            if (!(g >= n * DAT_00591740) && (CB(c, 0x1f8) & 8)) {
                SLIP_PERMIT(car, flag2);
                if (flag2) {
                    d2 = (*(unsigned int *)&g_opt_d10);
                    if (d2 == 0) {
                        b = b * DAT_00591748;
                        y = y * DAT_00591750;
                    } else if (d2 == 1) {
                        b = b * DAT_00591758;
                        y = y * DAT_00591760;
                    } else if (d2 == 2) {
                        b = b * DAT_00591768;
                        y = y * DAT_00591770;
                    }
                }
            }
        }
    } else {
        CI(c, 0x510) = 0;
        CI(c, 0x514) = 0;
    }
    if (flag)
        CF(c, 0x514) = 10.0f;
    CF(c, 0x428) = b;
    CI(c, 0x42c) = 0;
    CF(c, 0x430) = r;
    (*(unsigned int *)&ai_force) = 0;
    DAT_005ccb40 = 0;
    DAT_005ccb44 = 0;
    CI(c, 0x2dc) = 0;
    CF(c, 0x2e0) = y;
    CI(c, 0x2e4) = 0;
}

/* a car that follows another one (replay/ghost): copy its kinematic state and re-seat it on the track */
/* 0x40fa70 */
void aiphys_copy_state_from_target(Car *car)
{
    char *c = (char *)car;
    char *t;

    if (*(char **)PSLOT(Car, c, 0x5b0) != 0) {
        t = *(char **)PSLOT(Car, c, 0x5b0);
        memcpy(c + 8, t + 8, 12);
        memcpy(c + 0x34, t + 0x34, 36);
        memcpy(c + 0x58, t + 0x58, 12);
        memcpy(c + 0x14, t + 0x14, 12);
        CI(c, 0x1fc) = CI(t, 0x1fc);
        CI(c, 0x200) = CI(t, 0x200);
        memclear(c + 0xf8, 0x50); PCLEARED(TrackPos, c + 0xf8);   /* the TrackPos of the car, its pointers too */
        CI(c, 0xf8) = CI(t, 0xf8);
        CI(c, 0xf4) = CI(t, 0xf4);
        bworldsm_init_track_pos(CI(c, 0xf8), (TrackPos *)(c + 0xf8));
        CB(c, 0x451) = CB(t, 0x451);
    }
}

/* one frame of AI physics for a racer: pick the controller, then integrate */
/* 0x40fb90 */
void aiphys_step_racer_car(Car *car)
{
    char *c = (char *)car;
    char *node;
    CC_F32 float g, t;

    if (CW(c, 0x1a4) != 0)
        return;
    if (CI(c, 0x44) < 0x3e99999a) {
        rbody_damp_velocity_in_ground_frame(car);
        return;
    }
    if (CB(c, 0x46f) != 0) {
        aiphys_apply_ground_contact(car);
        aiphys_update_gear_and_rpm(car);
        return;
    }
    aiphys_ramp_lateral_target(car, 0.2f);
    aiphys_update_gear_and_rpm(car);
    aiphys_expire_recovery_state(car);
    aiphys_compute_heading_error(car);
    g = aiphys_get_grip_scale(car);
    if (CI(c, 0x834) == 1 || 0.0f > CF(c, 0x43c)) {
        aiphys_drive_low_speed(car);
        aiphys_integrate_motion(car);
        return;
    }
    if (!(CB(c, 0x1f9) & 2)) {
        node = (char *)g_track_nodes + CI(c, 0xf8) * 0x54;
        if (-((float)CI(node, 0x44) * CF(node, 0x38)) > CF(c, 0x818))
            goto boosted_or_lane;
        if ((float)CI(node, 0x48) * CF(node, 0x3c) < CF(c, 0x818))
            goto boosted_or_lane;
        if (g * DAT_00591778 < fabs(ai_heading_err))
            goto boosted_or_lane;
        if (g_frame_tick < CI(c, 0x5e8))
            goto boosted_or_lane;
        if (CF(c, 0x19c) > DAT_00591780) {
            t = CF(c, 0x43c) * DAT_00591788;
            if (fabs(CF(c, 0x434)) > t)
                goto boosted_or_lane;
        }
    }
    if (!(CF(c, 0x824) >= DAT_00591790)) {
        aiphys_drive_low_speed(car);
        aiphys_integrate_motion(car);
        return;
    }
    aiphys_drive_on_line(car);
    aiphys_integrate_motion(car);
    return;
boosted_or_lane:
    if (g_frame_tick < CI(c, 0x5e8))
        aiphys_drive_boosted(car);
    else
        aiphys_drive_correct_lane(car);
    aiphys_integrate_motion(car);
}

/* one frame of AI physics for a traffic car */
/* 0x40fd90 */
void aiphys_step_traffic_car(Car *car)
{
    char *c = (char *)car;

    if (CW(c, 0x1a4) != 0)
        return;
    if (CI(c, 0x44) < 0x3e99999a) {
        rbody_damp_velocity_in_ground_frame(car);
        return;
    }
    if (CB(c, 0x46f) != 0) {
        aiphys_apply_ground_contact(car);
        aiphys_update_gear_and_rpm(car);
        return;
    }
    aiphys_ramp_lateral_target(car, 0.2f);
    aiphys_update_gear_and_rpm(car);
    aiphys_expire_recovery_state(car);
    aiphys_compute_heading_error(car);
    if (CI(c, 0x834) == 1 || !(CF(c, 0x824) >= DAT_00591798)) {
        aiphys_drive_low_speed(car);
    } else {
        aiphys_drive_on_line(car);
        if (CI(c, 0x804) == 0x428f0cb3)
            (&ai_force)[2] = (&ai_force)[2] * DAT_005917a0;
    }
    aiphys_integrate_motion(car);
}

/* move the lateral offset +0x828 towards its target +0x808 by `step` (or take the speed-file lateral offset) */
/* 0x40fe70 */
void aiphys_ramp_lateral_target(Car *car, float step)
{
    char *c = (char *)car;

    if (CB(c, 0x5a9) & 0x80) {
        CF(c, 0x808) = aitrack_get_speed_file_lateral(CI(c, 0xf8), (CB(c, 0x5aa) & 1) ? 1 : 0);
    } else {
        if (!(CF(c, 0x828) < CF(c, 0x808) || CF(c, 0x828) > CF(c, 0x808)))
            return;
        if (!(CF(c, 0x828) >= CF(c, 0x808))) {
            CF(c, 0x828) = CF(c, 0x828) + step;
            if (CF(c, 0x828) > CF(c, 0x808))
                CF(c, 0x828) = CF(c, 0x808);
            return;
        }
        CF(c, 0x828) = CF(c, 0x828) - step;
        if (CF(c, 0x828) >= CF(c, 0x808))
            return;
    }
    CF(c, 0x828) = CF(c, 0x808);
}

/* top-level AI physics step of one car: body-frame velocities, then the traffic / follower / racer step */
/* 0x40ff70 */
void aiphys_step_car(unsigned int *car)
{
    char *c = (char *)car;
    char *perf;
    float t[9];
    float *rot = (float *)(c + 0x34);
    float *vel = (float *)(c + 0x14);
    float *avl = (float *)(c + 0x58);
    float *lv = (float *)(c + 0x434);
    float *la = (float *)(c + 0x440);
    int n = 0x20;
    int s;

    if (cblist_skip_this_frame(n, car[0]) != 0)
        return;
    ai_substeps = 0x20 / n;
    ai_dt = 1.0 / n;
    if (CB(c, 0x5a8) & 4)
        return;
    if (CB(c, 5) != 0 || !(CF(c, 0x80) >= DAT_005917a8)) {
        CI(c, 0x4e4) = 0;
        CI(c, 0x500) = 0;
        CI(c, 0x510) = 0;
        CI(c, 0x514) = 0;
        CI(c, 0x4ec) = 0;
        perf = *(char **)PSLOT(Car, c, 0x474);
        if (CI(perf, 0x174) + 0x1f4 < CI(c, 0x4e0))
            CI(c, 0x4e0) -= 0x1f4;
        else
            CI(c, 0x4e0) = CI(perf, 0x174);
        rbody_damp_velocity_in_ground_frame(car);
        return;
    }
    CI(c, 0x2cc) = 0;
    CI(c, 0x4ec) = 0;
    CI(c, 0x4e4) = 0;
    CI(c, 0x510) = 0;
    CI(c, 0x514) = 0;
    if (g_net_sync_on == 0) {
        CI(c, 0x14) = 0;
        CI(c, 0x18) = 0;
        CI(c, 0x1c) = 0;
        CI(c, 0x58) = 0;
        CI(c, 0x5c) = 0;
        CI(c, 0x60) = 0;
        return;
    }
    if (CW(c, 0x1a4) != 0)
        return;
    mat3_transpose(rot, t);
    MULMAT3(lv, vel, t)
    MULMAT3(la, avl, t)
    if (CB(c, 0x1f9) & 2) {
        s = CI(c, 0x800);
        if (s == 1 || s == 4 || s == 5)
            aiphys_step_traffic_car((Car *)car);
        return;
    }
    if (CB(c, 0x5a8) & 0x80) {
        aiphys_copy_state_from_target((Car *)car);
        return;
    }
    aiphys_step_racer_car((Car *)car);
}
