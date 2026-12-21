/* cc.h: the compiler layer (spec R08a T02, D8). What the game needs beyond plain C, in one place, for the GNU
   compilers (Clang and GCC, x86-64 since spec R09c, and ARM64 since spec R11a). Two branches since spec A07 (D6):

   - the product (SSE): C, with the math of the system's libm. The only assembly left is the cpuid of x86-64;
   - the x87 build of verification (CC_X87, -mno-sse, spec R09b D18): __asm__ with the x87 instructions of the original.

   The precision of the x87 (spec A07 D1). The game runs the simulation with the control word at 24 bits, and the menus,
   the loading screen and the drawing of the frame with the one saved at the start (full precision). In the product the
   cc_fpu_* functions, called at the same places, keep that mode in cc_prec24, and the functions whose result depends on
   it (cc_sqrt, cc_exp, cc_acos, cc_scale3_recip) round to float while it is on: the physics, the traces and the replays
   are those of the x87 code.

   Until spec R08c there was also an Open Watcom branch, the #pragma aux of before (the tag ow-final); until spec R09c
   an i686 one (the chain of exception frames at FS:[0], the cpuid probe: the tag i686-final). Some helpers come in two
   forms that differed only in the Open Watcom branch (the order of the x87 operands or the registers of the pointers);
   here they are the same. */
#ifndef CC_H
#define CC_H
#include "plat_cc.h"

#if defined(__GNUC__) && (defined(__x86_64__) || defined(__aarch64__))

/* the x87 build of verification (-mno-sse) */
#if defined(__x86_64__) && !defined(__SSE__)
#define CC_X87 1
#endif

/* a float variable whose every assignment is rounded to float, as Open Watcom's -op does with all of them: on the
   x87 the GNU compilers keep a float in an 80-bit register, unrounded (spec R08b T07b). Volatile: stored and read
   back on every use */
#define CC_F32 volatile

/* a < b as Open Watcom's x87 code has it when a is in ST0: fcomp, fnstsw, sahf and jae to skip, where an unordered
   result (a NaN operand) sets CF and ZF, so the test is true; IEEE's a < b is false (spec R08b T07d). Used where
   the game compares a NaN */
#define CC_ULT(a, b)    (!((a) >= (b)))

#ifdef CC_X87
/* ---- the x87 build of verification ---- */

#define CC_X87_CLOBBERS "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

static inline int cc_fistp(double x)
{
    int r;
    __asm__ volatile ("fistpl %0" : "=m" (r) : "t" (x) : "st");
    return r;
}

/* fpatan: ST1 = atan(ST1 / ST0), popped */
static inline double cc_fpatan_st(double st0, double st1)
{
    double r;
    __asm__ ("fpatan" : "=t" (r) : "0" (st0), "u" (st1) : "st(1)");
    return r;
}

static inline double cc_sin(double x)
{
    double r;
    __asm__ ("fsin" : "=t" (r) : "0" (x));
    return r;
}

static inline double cc_cos(double x)
{
    double r;
    __asm__ ("fcos" : "=t" (r) : "0" (x));
    return r;
}

static inline double cc_sqrt(double x)
{
    double r;
    __asm__ ("fsqrt" : "=t" (r) : "0" (x));
    return r;
}

static inline void cc_fcopy(float *dst, const float *src)
{
    __asm__ volatile ("flds %1\n\tfstps %0" : "=m" (*dst) : "m" (*src));
}

/* the reciprocal stays in the x87 register (80 bits); each product is rounded to float only by its store */
static inline void cc_scale3_recip(float *v, double s)
{
    long double r = 1.0L / (long double)s;

    v[0] = (float)((long double)v[0] * r);
    v[1] = (float)((long double)v[1] * r);
    v[2] = (float)((long double)v[2] * r);
}

/* exp(x) as Open Watcom puts it inline: y = x log2(e); 2^frac(y) - 1 by f2xm1 (frac by fprem: truncated);
   fscale by y (it truncates too) */
static inline double cc_exp(double x)
{
    double r;
    __asm__ ("fld1\n\t"
             "fldl2e\n\t"
             "fmul %%st(2), %%st\n\t"
             "fst %%st(2)\n\t"
             "fprem\n\t"
             "f2xm1\n\t"
             "faddp %%st, %%st(1)\n\t"
             "fscale\n\t"
             "fstp %%st(1)"
             : "=t" (r) : "0" (x) : "st(1)", "st(2)");
    return r;
}

/* tan(x): fptan, and the 1.0 it pushes popped */
static inline double cc_tan(double x)
{
    double r;
    __asm__ ("fptan\n\t"
             "fstp %%st(0)" : "=t" (r) : "0" (x) : "st(1)");
    return r;
}

/* acos(x) as IF@DACOS of Open Watcom's math387r.lib: pi/2 - atan(x / sqrt(1 - x*x)) on the x87 (long double: the
   values stay in the registers or go to memory in 80 bits, each operation rounded by the control word); for
   1 - x*x == 0 (or NaN) 0 or pi; |x| > 1 goes to Open Watcom's math error handler there, a NaN here */
static inline double cc_acos(double x)
{
    static const union { unsigned short w[6]; long double v; } pi2 = { { 0xc235, 0x2168, 0xdaa2, 0xc90f, 0x3fff, 0 } };
    long double lx = x, t = 1.0L - lx * lx, r;
    double res;

    if (t == 0.0L || t != t) {
        if (0.0L > lx)
            __asm__ ("fldpi" : "=t" (r));
        else
            r = 0.0L;
    } else if (t < 0.0L) {
        return __builtin_nan("");
    } else {
        __asm__ ("fsqrt" : "=t" (t) : "0" (t));
        __asm__ ("fpatan" : "=t" (r) : "0" (t), "u" (lx) : "st(1)");
        r = pi2.v - r;
    }
    __asm__ ("" : "=t" (res) : "0" (r));    /* the 80-bit result as it is in ST0, as IF@DACOS returns it */
    return res;
}

static inline void cc_fpu_set_cw(unsigned int cw)
{
    unsigned short w = (unsigned short)cw;
    __asm__ volatile ("fldcw %0" : : "m" (w));
}

static inline void cc_fpu_load(void *cw)
{
    __asm__ volatile ("fldcw %0" : : "m" (*(unsigned short *)cw));
}

static inline void cc_fpu_load_w(void *cw)
{
    __asm__ volatile ("fldcw %0\n\tfwait" : : "m" (*(unsigned short *)cw));
}

static inline void cc_fpu_init_load(void *cw)
{
    __asm__ volatile ("finit\n\tfldcw %0" : : "m" (*(unsigned short *)cw) : CC_X87_CLOBBERS);
}

static inline void cc_fpu_init_store(void *cw)
{
    __asm__ volatile ("finit\n\tfstcw %0" : "=m" (*(unsigned short *)cw) : : CC_X87_CLOBBERS);
}

static inline void cc_fpu_init_load_w(void *cw)
{
    __asm__ volatile ("fwait\n\tfinit\n\tfwait\n\tfldcw %0" : : "m" (*(unsigned short *)cw) : CC_X87_CLOBBERS);
}

static inline void cc_fpu_init_store_w(void *cw)
{
    __asm__ volatile ("fwait\n\tfinit\n\tfwait\n\tfstcw %0\n\tfwait" : "=m" (*(unsigned short *)cw) : :
                      CC_X87_CLOBBERS);
}

static inline void cc_fpu_restore(void *cw)
{
    __asm__ volatile ("fwait\n\tfinit\n\tfwait\n\tfldcw %0\n\tfwait" : : "m" (*(unsigned short *)cw) :
                      CC_X87_CLOBBERS);
}

static inline void cc_fpu_game_cw(void *cw)
{
    unsigned int *d = (unsigned int *)cw;
    unsigned int v;

    __asm__ volatile ("finit\n\tfwait\n\tfstcw %0\n\tfwait" : "=m" (*(unsigned short *)cw) : : CC_X87_CLOBBERS);
    v = *(volatile unsigned int *)&d[0];
    d[1] = v;
    v &= 0xfffff0ffu;
    *(volatile unsigned int *)&d[0] = v;
    __asm__ volatile ("fldcw %0\n\tfwait" : : "m" (*(unsigned short *)cw) : "memory");
}

#else
/* ---- the product ---- */

/* 1 while the game has the x87 at 24 bits of precision (spec A07 D1, D7): one per thread, as the control word, and 0 in
   a new thread. Defined in src/runtime/static_main.c (and in the tests) */
extern __thread int cc_prec24;
/* 1 with [SDL] Precision24=0 (spec A07 D3, D8): the mode is never on, to compare the two from outside */
extern int cc_prec24_off;

/* the rounding of a result by the control word: float at 24 bits; at 53 or 64, the double it already is */
static inline double cc_round(double x)
{
    return cc_prec24 ? (double)(float)x : x;
}

/* round to nearest, ties to even, and 0x80000000 for a NaN or a value out of the range of int, as the fistp does (spec
   A07 D9). x + 1.5 * 2^52 has the integer in its low bits, rounded by the addition (the SSE or the NEON in the
   default rounding). No lrint: the one of mingw is an x87 fistp */
static inline int cc_fistp(double x)
{
    union { double d; unsigned long long u; } v;

    if (!(x >= -2147483648.5 && x < 2147483647.5))
        return (int)0x80000000u;
    v.d = x + 6755399441055744.0;
    return (int)(unsigned int)v.u;
}

/* atan(st1 / st0) in the quadrant of the two, as fpatan */
static inline double cc_fpatan_st(double st0, double st1)
{
    return __builtin_atan2(st1, st0);
}

static inline double cc_sin(double x)
{
    return __builtin_sin(x);
}

static inline double cc_cos(double x)
{
    return __builtin_cos(x);
}

static inline double cc_tan(double x)
{
    return __builtin_tan(x);
}

static inline double cc_sqrt(double x)
{
    return cc_round(__builtin_sqrt(x));
}

/* the bits as they are: a signaling NaN, which the x87 quiets, stays so (spec A07 D10) */
static inline void cc_fcopy(float *dst, const float *src)
{
    __builtin_memcpy(dst, src, sizeof(*dst));
}

/* the reciprocal rounded by the control word; each product rounded to float */
static inline void cc_scale3_recip(float *v, double s)
{
    double r = cc_round(1.0 / s);

    v[0] = (float)(v[0] * r);
    v[1] = (float)(v[1] * r);
    v[2] = (float)(v[2] * r);
}

/* exp(x) = 2^(x log2(e)), with the product and the result rounded by the control word, as Open Watcom's sequence */
static inline double cc_exp(double x)
{
    return cc_round(__builtin_exp2(cc_round(x * 1.4426950408889634)));
}

/* acos(x): at 24 bits pi/2 - atan(x / sqrt(1 - x*x)) with each operation rounded, as IF@DACOS of Open Watcom; 0 for a
   NaN and a NaN for |x| > 1, as in the x87 branch */
static inline double cc_acos(double x)
{
    float t;

    if (x != x)
        return 0.0;
    if (!cc_prec24)
        return __builtin_acos(x);
    t = (float)(x * x);
    t = (float)(1.0 - t);
    if (t == 0.0f)
        return x < 0.0 ? 3.141592653589793 : 0.0;
    if (t < 0.0f)
        return __builtin_nan("");
    t = (float)__builtin_sqrt(t);
    return (float)(1.5707963267948966 - __builtin_atan2(x, t));
}

/* the control word: only its precision field counts (bits 8-9: 0 is 24 bits); the game never changes the rounding. The
   words stored in the game's data are those of the x87 (0x037f after finit) */
static inline void cc_fpu_set_cw(unsigned int cw)
{
    cc_prec24 = (cw & 0x300) == 0 && !cc_prec24_off;
}

static inline void cc_fpu_load(void *cw)
{
    cc_fpu_set_cw(*(unsigned short *)cw);
}

static inline void cc_fpu_load_w(void *cw)
{
    cc_fpu_load(cw);
}

static inline void cc_fpu_init_load(void *cw)
{
    cc_fpu_load(cw);
}

static inline void cc_fpu_init_store(void *cw)
{
    cc_fpu_set_cw(0x037f);
    *(unsigned short *)cw = 0x037f;
}

static inline void cc_fpu_init_load_w(void *cw)
{
    cc_fpu_load(cw);
}

static inline void cc_fpu_init_store_w(void *cw)
{
    cc_fpu_init_store(cw);
}

static inline void cc_fpu_restore(void *cw)
{
    cc_fpu_load(cw);
}

/* the word after finit saved in cw[1], and the one of the simulation (precision and rounding fields cleared) in cw[0]
   and in use */
static inline void cc_fpu_game_cw(void *cw)
{
    unsigned int *d = (unsigned int *)cw;

    cc_fpu_init_store(cw);
    d[1] = d[0];
    d[0] &= 0xfffff0ffu;
    cc_fpu_load(cw);
}
#endif

/* ---- both ---- */

static inline double cc_atan2(double y, double x)
{
    return cc_fpatan_st(x, y);
}

static inline void cc_fcopy_s(const float *src, float *dst)
{
    cc_fcopy(dst, src);
}

/* a float or double to int and to long long, cut towards zero, where the value may be a NaN or out of the range (a
   speed, a division): x86 gives 0x80000000 (0x8000000000000000), and the game was written on that. Plain C on x86-64;
   on ARM64, whose conversion saturates and takes a NaN to 0, with the range tested (spec R11a T05) */
#ifdef __x86_64__
#define cc_ftoi(x)      ((int)(x))
#define cc_ftoi64(x)    ((long long)(x))
#else
static inline int cc_ftoi(double x)
{
    return x > -2147483649.0 && x < 2147483648.0 ? (int)x : (int)0x80000000u;
}

static inline long long cc_ftoi64(double x)
{
    return x >= -9223372036854775808.0 && x < 9223372036854775808.0 ? (long long)x : (long long)(1ull << 63);
}
#endif

/* after the MMX code of the original; the C of mmx_emu.h does not touch the registers */
static inline void cc_emms(void)
{
#ifdef CC_X87
    __asm__ volatile ("emms");
#endif
}

/* x86-64 (spec R09b T02, D24): the SEH is by tables, no chain of frames in FS:[0]; the guard of sdl_win32.c is a
   __try/__except (Clang) or the top-level filter (GCC). The head reads as NULL ("as before" in the test of the guard);
   the set and the unwind of the chain went with the i686 build (spec R09c, the tag i686-final) */
static inline void *cc_seh_head(void)
{
    return (void *)0;
}

/* hi:lo / d, for hi < d (the quotient fits in 32 bits; the divl faults otherwise) */
static inline unsigned int cc_div64(unsigned int hi, unsigned int lo, unsigned int d)
{
#ifdef CC_X87
    unsigned int q, r;
    __asm__ ("divl %4" : "=a" (q), "=d" (r) : "0" (lo), "1" (hi), "rm" (d));
    return q;
#else
    return (unsigned int)((((unsigned long long)hi << 32) | lo) / d);
#endif
}

static inline unsigned int cc_bswap32(unsigned int v)
{
    return __builtin_bswap32(v);
}

static inline unsigned short cc_bswap16(unsigned short v)
{
    return __builtin_bswap16(v);
}

static inline unsigned int cc_cas(volatile unsigned int *p, unsigned int cmp, unsigned int xchg)
{
    return __sync_val_compare_and_swap(p, cmp, xchg);
}

static inline void cc_ainc(volatile unsigned int *p)
{
    __sync_fetch_and_add(p, 1);
}

/* every x86-64 processor has cpuid (on ARM64 the one of cc_cpuid below): the ID bit of EFLAGS (0x200000) always toggles */
static inline unsigned int cc_has_cpuid(void)
{
    return 0x00200000u;
}

#ifdef __x86_64__
static inline void cc_cpuid(unsigned int *out, unsigned int leaf)
{
    unsigned int a, b, c, d;
    __asm__ volatile ("cpuid" : "=a" (a), "=b" (b), "=c" (c), "=d" (d) : "0" (leaf));
    out[0] = a;
    out[1] = b;
    out[2] = d;
    out[3] = c;
}
#else
/* ARM64 (spec R11a D4): the game sees one x86 processor, always the same, so that it takes the paths it takes on a PC
   of today: GenuineIntel, family 6, with TSC, CMOV, MMX, SSE and SSE2 */
static inline void cc_cpuid(unsigned int *out, unsigned int leaf)
{
    out[0] = out[1] = out[2] = out[3] = 0;
    if (leaf == 0) {
        out[0] = 1;                             /* the highest leaf */
        out[1] = 0x756e6547u;                   /* "Genu" */
        out[2] = 0x49656e69u;                   /* "ineI" */
        out[3] = 0x6c65746eu;                   /* "ntel" */
    } else if (leaf == 1) {
        out[0] = 0x6d8u;                        /* family 6, model 13, stepping 8 */
        out[2] = 0x07808111u;                   /* FPU, TSC, CX8, CMOV, MMX, FXSR, SSE, SSE2 */
    }
}
#endif

/* the test of the Cyrix processors (5 / 2 by an 8-bit div leaves the flags as they were): 1 on the processors of
   today, a constant in the product (spec A07 D4) */
#ifdef CC_X87
static inline int cc_div_keeps_flags(void)
{
    int r;
    __asm__ volatile ("xorl %%eax, %%eax\n\t"
                      "sahf\n\t"
                      "movl $5, %%eax\n\t"
                      "movl $2, %%ebx\n\t"
                      "divb %%bl\n\t"
                      "lahf\n\t"
                      "cmpb $2, %%ah\n\t"
                      "movl $0, %%eax\n\t"
                      "jne 1f\n\t"
                      "movl $1, %%eax\n"
                      "1:"
                      : "=a" (r) : : "ebx", "cc");
    return r;
}
#else
static inline int cc_div_keeps_flags(void)
{
    return 1;
}
#endif

#else
#error "cc.h: Clang or GCC for x86-64 or ARM64 (the i686 build: the tag i686-final)"
#endif

#endif
