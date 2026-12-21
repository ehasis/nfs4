/* Test of the compiler layer (spec R08a T02): each helper of src/include/cc.h with fixed inputs, under the control
   words the game uses (the start-up one, 0x027f, and the race one, single precision). The x87 build and the product
   (tools/test_cc.sh) must print the expected values below, bit for bit; they differ only in the copy of a signaling
   NaN, which the x87 quiets (spec A07 D10).
   Exit code: the number of mismatches. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "cc.h"

#ifndef CC_X87
__thread int cc_prec24;                 /* the precision mode of cc.h: in the game, src/runtime/static_main.c */
int cc_prec24_off;
#endif

#ifdef CC_X87
#define SNAN_COPY   0x7fe00000u
#else
#define SNAN_COPY   0x7fa00000u
#endif

static int g_fail;
static int g_n;

static void check_u32(const char *what, unsigned int got, unsigned int want)
{
    g_n++;
    printf("%-28s %08x%s\n", what, got, got == want ? "" : "  MISMATCH");
    if (got != want) {
        printf("%-28s %08x (expected)\n", "", want);
        g_fail++;
    }
}

/* a value that depends on the CPU: printed, and compared only between the two builds */
static void show_u32(const char *what, unsigned int got)
{
    printf("%-28s %08x (not checked)\n", what, got);
}

static unsigned int f2u(float f)
{
    unsigned int u;
    memcpy(&u, &f, 4);
    return u;
}

/* a double as its two halves, high first */
static void check_dbl(const char *what, double d, unsigned int hi, unsigned int lo)
{
    unsigned int u[2];
    char name[64];

    memcpy(u, &d, 8);
    sprintf(name, "%s.hi", what);
    check_u32(name, u[1], hi);
    sprintf(name, "%s.lo", what);
    check_u32(name, u[0], lo);
}

/* values the optimizer cannot fold */
static volatile double vd[] = { 0.0, 1.5, 2.5, -2.5, 0.7, -3.25, 1e6 + 0.5, 3.0 };
static volatile float vf[] = { 1.0f, 3.0f, 7.0f };

static void run_fpu(const char *mode)
{
    char name[64];
    float v[3];
    float a, b;
    unsigned int sn = 0x7fa00000u;          /* a signaling NaN */

#define NM(s) (sprintf(name, "%s %s", mode, s), name)
    /* fistp: round to nearest even */
    check_u32(NM("fistp 1.5"), (unsigned int)cc_fistp(vd[1]), 2);
    check_u32(NM("fistp 2.5"), (unsigned int)cc_fistp(vd[2]), 2);
    check_u32(NM("fistp -2.5"), (unsigned int)cc_fistp(vd[3]), (unsigned int)-2);
    check_u32(NM("fistp 1e6+.5"), (unsigned int)cc_fistp(vd[6]), 1000000);
    /* fpatan: ST0 first (atan2(-3.25, 1)), and atan2(y, x) */
    check_u32(NM("fpatan_st(1,-3.25)"), f2u((float)cc_fpatan_st(vd[0] + 1.0, vd[5])), 0xbfa2daa4u);
    check_u32(NM("atan2(1,-3.25)"), f2u((float)cc_atan2(vd[0] + 1.0, vd[5])), 0x4035f53fu);
    /* sin, cos, sqrt (x87) */
    check_u32(NM("sin 0.7"), f2u((float)cc_sin(vd[4])), 0x3f24eb73u);
    check_u32(NM("cos 0.7"), f2u((float)cc_cos(vd[4])), 0x3f43ccb3u);
    check_u32(NM("sqrt 3"), f2u((float)cc_sqrt(vd[7])), 0x3fddb3d7u);
    /* float copy: through the FPU a signaling NaN comes out quieted */
    memcpy(&a, &sn, 4);
    cc_fcopy(&b, &a);
    check_u32(NM("fcopy sNaN"), f2u(b), SNAN_COPY);
    b = 0.0f;
    cc_fcopy_s(&a, &b);
    check_u32(NM("fcopy_s sNaN"), f2u(b), SNAN_COPY);
    /* v *= 1/3 with the reciprocal in the register */
    v[0] = vf[0];
    v[1] = vf[1];
    v[2] = vf[2];
    cc_scale3_recip(v, vd[7]);
    check_u32(NM("scale3 1/3"), f2u(v[0]), 0x3eaaaaabu);
    check_u32(NM("scale3 3/3"), f2u(v[1]), 0x3f800000u);
    /* single precision: the reciprocal itself is rounded to 24 bits */
    check_u32(NM("scale3 7/3"), f2u(v[2]), mode[0] == 'g' ? 0x40155556u : 0x40155555u);
#undef NM
}

int main(void)
{
    unsigned int cw[2];
    unsigned short w;
    unsigned int out[4];
    volatile unsigned int x;

    /* the control word of Open Watcom's start-up (53 bits, round to nearest, all masked) */
    cc_fpu_set_cw(0x027f);
    run_fpu("start");
    /* the game's race control word: precision and rounding cleared (24 bits, nearest) */
    cw[0] = 0xdead0000u;
    cw[1] = 0;
    cc_fpu_game_cw(cw);
    check_u32("game_cw cw[0]", cw[0], 0xdead007fu);
    check_u32("game_cw cw[1]", cw[1], 0xdead037fu);
    run_fpu("game");
    /* the stores and loads of the control word */
    w = 0x027f;
    cc_fpu_init_load(&w);
    cw[0] = 0;
    cc_fpu_init_store(cw);
    check_u32("init_store", cw[0], 0x037f);
    cw[0] = 0x027f;
    cc_fpu_load(cw);
    cc_fpu_load_w(cw);
    cc_fpu_init_load_w(cw);
    cw[0] = 0;
    cc_fpu_init_store_w(cw);
    check_u32("init_store_w", cw[0], 0x037f);
    cw[0] = 0x007f;
    cc_fpu_restore(cw);
    w = 0;
    cw[0] = 0x027f;
    cc_fpu_load_w(cw);
    {
        /* precision after a reload: 1/3 rounded by the 53-bit precision, not the 24-bit one */
        double t = vd[7];
        check_dbl("1/3 at 0x027f", 1.0 / t, 0x3fd55555u, 0x55555555u);
    }
    /* integers */
    check_u32("div64 (5:0)/7", cc_div64(5, 0, 7), 0xb6db6db6u);
    check_u32("div64 (0:100)/7", cc_div64(0, 100, 7), 14);
    check_u32("bswap32", cc_bswap32(0x12345678u), 0x78563412u);
    check_u32("bswap16", cc_bswap16(0xabcd), 0xcdab);
    x = 0;
    check_u32("cas 0->5 old", (unsigned int)cc_cas(&x, 0, 5), 0);
    check_u32("cas 0->5 now", (unsigned int)x, 5);
    check_u32("cas 0->7 old", (unsigned int)cc_cas(&x, 0, 7), 5);
    check_u32("cas 0->7 now", (unsigned int)x, 5);
    cc_ainc(&x);
    check_u32("ainc", (unsigned int)x, 6);
    check_u32("has_cpuid", cc_has_cpuid() != 0, 1);
    cc_cpuid(out, 0);
    check_u32("cpuid(0) max leaf>0", out[0] != 0, 1);
    show_u32("div_keeps_flags", (unsigned int)cc_div_keeps_flags());
    show_u32("cpuid(0) ebx", out[1]);
    cc_emms();
    /* fistp at the edges: ties to even, the ends of the range, out of it and NaN (0x80000000) */
    {
        static volatile double e[] = { 0.5, -0.5, 1.4999999999999998, -1.5, 3.5, 0.49999999999999994, -0.0,
                                       2147483646.5, 2147483647.0, 2147483647.4999998, 2147483647.5, 2147483648.0,
                                       -2147483647.5, -2147483648.0, -2147483648.5, -2147483648.5000005,
                                       -2147483649.0, 4294967297.0, 1e300, -1e300, 5e-324 };
        static const unsigned int want[] = { 0, 0, 1, (unsigned int)-2, 4, 0, 0,
                                             0x7ffffffeu, 0x7fffffffu, 0x7fffffffu, 0x80000000u, 0x80000000u,
                                             0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u,
                                             0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u, 0 };
        volatile double zero = 0.0;
        char name[64];
        int i;

        for (i = 0; i < (int)(sizeof(e) / sizeof(e[0])); i++) {
            sprintf(name, "fistp edge %d", i);
            check_u32(name, (unsigned int)cc_fistp(e[i]), want[i]);
        }
        check_u32("fistp inf", (unsigned int)cc_fistp(1.0 / zero), 0x80000000u);
        check_u32("fistp -inf", (unsigned int)cc_fistp(-1.0 / zero), 0x80000000u);
        check_u32("fistp NaN", (unsigned int)cc_fistp(zero / zero), 0x80000000u);
    }
    check_u32("after emms fistp", (unsigned int)cc_fistp(vd[1]), 2);
    /* the cut towards zero out of the range and for a NaN (spec R11a T05): 0x80000000 on every processor */
    {
        static volatile double e[] = { 2.9, -2.9, 2147483647.9, -2147483648.9, 2147483648.0, -2147483649.0, 1e300,
                                       -1e300, 0.0 };
        static const unsigned int want[] = { 2, (unsigned int)-2, 0x7fffffffu, 0x80000000u, 0x80000000u, 0x80000000u,
                                             0x80000000u, 0x80000000u, 0x80000000u };
        static volatile double q[] = { -1.5, 4294967298.5, 9223372036854775808.0, -1e300, 0.0 };
        static const unsigned long long wantq[] = { (unsigned long long)-1, 4294967298ull, 1ull << 63, 1ull << 63,
                                                    1ull << 63 };
        int i, bad = 0;

        e[8] = e[8] / e[8];                     /* a NaN */
        q[4] = e[8];
        for (i = 0; i < 9; i++)
            bad += (unsigned int)cc_ftoi(e[i]) != want[i];
        check_u32("ftoi edges", (unsigned int)bad, 0);
        for (i = 0, bad = 0; i < 5; i++)
            bad += (unsigned long long)cc_ftoi64(q[i]) != wantq[i];
        check_u32("ftoi64 edges", (unsigned int)bad, 0);
    }
    printf("%d checks, %d mismatches\n", g_n, g_fail);
    return g_fail;
}
