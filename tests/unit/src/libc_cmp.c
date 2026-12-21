/* Probe of the C library (spec R08b T01, D20; spec A06 D9): the functions the game asks for a number, on frozen inputs,
   each result written to a file that tools/libc_cmp.py checks against a frozen digest (tools/test_libc_cmp.sh):
   - sprintf with the float formats of the game and of the headless channels, on the values of the reference traces
     (input file, P lines: float bit patterns), random floats and doubles, and boundary values;
   - sscanf "%f" / " %f" and strtod, on the decimal numbers of the text files the game reads and on round trips of
     random floats (input file, S lines), and on random strings;
   - exp, acos, tan, floor and ceil, on random and boundary inputs.
   Since spec A06 the game's sprintf and sscanf are the system's: the digest of their groups is that of the UCRT, and
   holds as long as every system (the UCRT, glibc) gives the same text, which the one set of reference traces depends
   on. exp, acos and tan are those of cc.h: in the x87 build Open Watcom's sequences, with its results bit for bit, and
   in the product the libm of the system, with the same results in float (spec A07 T02).
   Each group runs under the game's start-up control word (0x027f) and the race's (0x007f, single precision); the
   inputs are built once, under the first.
   Usage: libc_cmp <input file> <output file>. Every output line is "<group> <input> = <result>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include "cc.h"

#ifndef CC_X87
__thread int cc_prec24;                 /* the precision mode of cc.h: in the game, src/runtime/static_main.c */
int cc_prec24_off;
#endif

static FILE *g_out;

/* a generator of its own: the same sequence in both builds */
static unsigned int g_seed = 0x2545f491u;
static unsigned int rnd32(void)
{
    g_seed ^= g_seed << 13;
    g_seed ^= g_seed >> 17;
    g_seed ^= g_seed << 5;
    return g_seed;
}

static unsigned int f2u(float f)
{
    unsigned int u;
    memcpy(&u, &f, 4);
    return u;
}

static float u2f(unsigned int u)
{
    float f;
    memcpy(&f, &u, 4);
    return f;
}

static double u2d(unsigned int hi, unsigned int lo)
{
    unsigned int u[2];
    double d;
    u[0] = lo;
    u[1] = hi;
    memcpy(&d, u, 8);
    return d;
}

static void put_d(double d)
{
    unsigned int u[2];
    memcpy(u, &d, 8);
    fprintf(g_out, "%08x%08x", u[1], u[0]);
}

/* ---- sprintf ----------------------------------------------------------------------------------------------- */

static const char *const g_fmts[] = { "%f", "%.6f", "%.2f", "%.1f", "%5.2f", "%.0f", "%0.2f", "%.3f", "%g" };
#define NFMT ((int)(sizeof(g_fmts) / sizeof(g_fmts[0])))

static void pr_one(const char *grp, double d)
{
    char buf[512];
    int i, r;

    for (i = 0; i < NFMT; i++) {
        r = sprintf(buf, g_fmts[i], d);
        fprintf(g_out, "%s %s ", grp, g_fmts[i]);
        put_d(d);
        fprintf(g_out, " = %d %s\n", r, buf);
    }
}

static unsigned int *g_pvals;
static int g_npvals;
static char **g_svals;
static int g_nsvals;

/* the inputs, built once under the start-up control word: the probe's own arithmetic must not differ between
   the builds; each value carries the name of its group */
struct dval { const char *grp; double d; };
static struct dval *g_pin, *g_min;
static int g_npin, g_nmin, g_cpin, g_cmin;

static void add_d(struct dval **a, int *n, int *cap, const char *grp, double d)
{
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 4096;
        *a = realloc(*a, *cap * sizeof(**a));
    }
    (*a)[*n].grp = grp;
    (*a)[*n].d = d;
    (*n)++;
}

#define ADDP(g, d) add_d(&g_pin, &g_npin, &g_cpin, g, d)
#define ADDM(g, d) add_d(&g_min, &g_nmin, &g_cmin, g, d)

static void build_printf_inputs(void)
{
    static const double edges[] = { 0.0, -0.0, 0.5, -0.5, 1.5, 2.5, 0.05, 0.15, 0.25, 0.35, 0.005, 0.015, 0.125,
                                    0.0005, 0.0000005, 0.0000015, 0.0000025, 999999.5, 1e-7, 1e7, 16777216.0,
                                    16777217.0, 4294967296.0, 1e15, 1e17, 1e20, 123456789.123456789 };
    int i, k;

    for (i = 0; i < g_npvals; i++)
        ADDP("p.ref", (double)u2f(g_pvals[i]));
    for (i = 0; i < (int)(sizeof(edges) / sizeof(edges[0])); i++) {
        ADDP("p.edge", edges[i]);
        ADDP("p.edge", -edges[i]);
    }
    /* halfway cases of each precision: (10 k + 5) / 10^(n+1), as double and as float */
    for (i = 0; i < 4000; i++) {
        double p = 10.0, v;
        volatile float vf;      /* Open Watcom does not round (double)(float)v to float without a store */
        int n = (int)(rnd32() % 7);
        for (k = 0; k < n; k++)
            p *= 10.0;
        v = ((double)(rnd32() % 100000) * 10.0 + 5.0) / p;
        vf = (float)v;
        ADDP("p.half", v);
        ADDP("p.half", (double)vf);
    }
    /* random finite floats of every exponent */
    for (i = 0; i < 20000; i++) {
        unsigned int u = rnd32();
        if ((u & 0x7f800000u) != 0x7f800000u)
            ADDP("p.rndf", (double)u2f(u));
    }
    /* random floats in the range of the game's values (2^-31 <= |x| < 2^20) */
    for (i = 0; i < 20000; i++) {
        unsigned int u = rnd32();
        u = (u & 0x807fffffu) | ((0x60u + (u >> 23) % 0x33u) << 23);
        ADDP("p.rndg", (double)u2f(u));
    }
    /* random doubles, |x| < 2^67 */
    for (i = 0; i < 20000; i++) {
        unsigned int hi = rnd32(), lo = rnd32();
        hi = (hi & 0x800fffffu) | ((0x3a0u + (hi >> 20) % 0xa3u) << 20);
        ADDP("p.rndd", u2d(hi, lo));
    }
    ADDP("p.spec", (double)u2f(0x7f800000u));
    ADDP("p.spec", (double)u2f(0xff800000u));
    ADDP("p.spec", (double)u2f(0x7fc00000u));
    ADDP("p.spec", (double)u2f(0x00000001u));
    ADDP("p.spec", (double)u2f(0x007fffffu));
}

static void test_printf(const char *cwname)
{
    char grp[32];
    int i;

    for (i = 0; i < g_npin; i++) {
        sprintf(grp, "%s.%s", g_pin[i].grp, cwname);
        pr_one(grp, g_pin[i].d);
    }
}

/* ---- sscanf / strtod ---------------------------------------------------------------------------------------- */

static void sc_one(const char *grp, const char *s)
{
    float f = 0.0f;
    char *end;
    double d;
    int r;

    r = sscanf(s, "%f", &f);
    fprintf(g_out, "%s %%f [%s] = %d %08x\n", grp, s, r, r == 1 ? f2u(f) : 0u);
    f = 0.0f;
    r = sscanf(s, " %f", &f);
    fprintf(g_out, "%s _%%f [%s] = %d %08x\n", grp, s, r, r == 1 ? f2u(f) : 0u);
    d = strtod(s, &end);
    fprintf(g_out, "%s strtod [%s] = %d ", grp, s, (int)(end - s));
    put_d(d);
    fprintf(g_out, "\n");
}

static char **g_sin;
static const char **g_sgrp;
static int g_nsin, g_csin;

static void add_s(const char *grp, const char *s)
{
    size_t n = strlen(s) + 1;
    if (g_nsin == g_csin) {
        g_csin = g_csin ? g_csin * 2 : 4096;
        g_sin = realloc(g_sin, g_csin * sizeof(*g_sin));
        g_sgrp = realloc(g_sgrp, g_csin * sizeof(*g_sgrp));
    }
    g_sin[g_nsin] = malloc(n);
    memcpy(g_sin[g_nsin], s, n);
    g_sgrp[g_nsin] = grp;
    g_nsin++;
}

static void build_scan_inputs(void)
{
    char s[64];
    int i, k, n;

    /* S lines of the input file: the game's text files and round trips of random floats (tools/libc_cmp.py) */
    for (i = 0; i < g_nsvals; i++)
        add_s("s.file", g_svals[i]);
    /* random decimals: up to 9 digits before and 12 after the point, sometimes a sign or an exponent */
    for (i = 0; i < 30000; i++) {
        unsigned int r = rnd32();
        char *p = s;
        if (r & 1)
            *p++ = '-';
        n = 1 + (int)(rnd32() % 9);
        for (k = 0; k < n; k++)
            *p++ = (char)('0' + rnd32() % 10);
        if (r & 2) {
            *p++ = '.';
            n = (int)(rnd32() % 13);
            for (k = 0; k < n; k++)
                *p++ = (char)('0' + rnd32() % 10);
        }
        if ((r & 0x1c) == 0) {
            int e = (int)(rnd32() % 81) - 40;
            *p++ = 'e';
            if (e < 0) {
                *p++ = '-';
                e = -e;
            }
            if (e >= 10)
                *p++ = (char)('0' + e / 10);
            *p++ = (char)('0' + e % 10);
        }
        *p = 0;
        add_s("s.rnd", s);
    }
}

static void test_scan(const char *cwname)
{
    char grp[32];
    int i;

    for (i = 0; i < g_nsin; i++) {
        sprintf(grp, "%s.%s", g_sgrp[i], cwname);
        sc_one(grp, g_sin[i]);
    }
}

/* ---- math --------------------------------------------------------------------------------------------------- */

static void m_one(const char *grp, double x)
{
    volatile double vx = x, r;
    volatile float rf;

    r = cc_exp(vx);
    fprintf(g_out, "%s exp ", grp);
    put_d(x);
    fprintf(g_out, " = ");
    put_d(r);
    rf = (float)cc_exp(vx);
    fprintf(g_out, " %08x\n", f2u(rf));
    if (x >= -1.0 && x <= 1.0) {
        r = cc_acos(vx);
        fprintf(g_out, "%s acos ", grp);
        put_d(x);
        fprintf(g_out, " = ");
        put_d(r);
        rf = (float)cc_acos(vx);
        fprintf(g_out, " %08x\n", f2u(rf));
    }
    r = cc_tan(vx);
    fprintf(g_out, "%s tan ", grp);
    put_d(x);
    fprintf(g_out, " = ");
    put_d(r);
    rf = (float)cc_tan(vx);
    fprintf(g_out, " %08x\n", f2u(rf));
    r = floor(vx);
    fprintf(g_out, "%s floor ", grp);
    put_d(x);
    fprintf(g_out, " = ");
    put_d(r);
    rf = (float)floor(vx);
    fprintf(g_out, " %08x\n", f2u(rf));
    r = ceil(vx);
    fprintf(g_out, "%s ceil ", grp);
    put_d(x);
    fprintf(g_out, " = ");
    put_d(r);
    rf = (float)ceil(vx);
    fprintf(g_out, " %08x\n", f2u(rf));
}

static void build_math_inputs(void)
{
    static const double edges[] = { 0.0, -0.0, 0.5, 1.0, -1.0, 0.99999994, 1.0000001, 2.0, 88.0, 88.72, 89.0, 709.0,
                                    710.0, -87.0, -103.0, -745.0, 1.5707963267948966, 1.5707964, 3.141592653589793,
                                    0.7853981633974483, 1e-8, 1e-300, 1e10, 1e18, 1e19, 4503599627370496.5,
                                    8388607.5, 8388608.5, 0.49999999999999994, 2.5, -2.5 };
    int i;

    for (i = 0; i < (int)(sizeof(edges) / sizeof(edges[0])); i++) {
        ADDM("m.edge", edges[i]);
        ADDM("m.edge", -edges[i]);
    }
    /* random floats in the game's range (the arguments are floats or float expressions): 2^-23 <= |x| < 2^8 */
    for (i = 0; i < 30000; i++) {
        unsigned int u = rnd32();
        u = (u & 0x807fffffu) | ((0x68u + (u >> 23) % 0x1fu) << 23);
        ADDM("m.rndf", (double)u2f(u));
    }
    /* random doubles in [-1, 1] (acos) and in [-50, 50] */
    for (i = 0; i < 30000; i++) {
        double x = (double)rnd32() / 4294967296.0 * 2.0 - 1.0;
        ADDM("m.rndd", x);
        ADDM("m.rndd", x * 50.0);
    }
}

static void test_math(const char *cwname)
{
    char grp[32];
    int i;

    for (i = 0; i < g_nmin; i++) {
        sprintf(grp, "%s.%s", g_min[i].grp, cwname);
        m_one(grp, g_min[i].d);
    }
}

/* ---- input ---------------------------------------------------------------------------------------------------- */

static void read_input(const char *path)
{
    FILE *fp = fopen(path, "rb");
    char line[256];
    int cp = 0, cs = 0;

    if (!fp) {
        fprintf(stderr, "libc_cmp: cannot open %s\n", path);
        exit(2);
    }
    while (fgets(line, sizeof(line), fp)) {
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = 0;
        if (line[0] == 'P' && line[1] == ' ') {
            if (g_npvals == cp) {
                cp = cp ? cp * 2 : 4096;
                g_pvals = realloc(g_pvals, cp * sizeof(*g_pvals));
            }
            g_pvals[g_npvals++] = (unsigned int)strtoul(line + 2, NULL, 16);
        } else if (line[0] == 'S' && line[1] == ' ') {
            if (g_nsvals == cs) {
                cs = cs ? cs * 2 : 4096;
                g_svals = realloc(g_svals, cs * sizeof(*g_svals));
            }
            g_svals[g_nsvals] = malloc(n - 1);
            memcpy(g_svals[g_nsvals], line + 2, n - 1);
            g_nsvals++;
        }
    }
    fclose(fp);
}

int main(int argc, char **argv)
{
    static const unsigned int cws[2] = { 0x027f, 0x007f };
    static const char *const cwnames[2] = { "cw27f", "cw07f" };
    int c;

    if (argc != 3) {
        fprintf(stderr, "usage: libc_cmp <input file> <output file>\n");
        return 2;
    }
    read_input(argv[1]);
    g_out = fopen(argv[2], "wb");
    if (!g_out) {
        fprintf(stderr, "libc_cmp: cannot write %s\n", argv[2]);
        return 2;
    }
    cc_fpu_set_cw(0x027f);
    build_printf_inputs();
    build_scan_inputs();
    build_math_inputs();
    for (c = 0; c < 2; c++) {
        cc_fpu_set_cw(cws[c]);
        test_printf(cwnames[c]);
        test_scan(cwnames[c]);
        test_math(cwnames[c]);
    }
    cc_fpu_set_cw(0x027f);
    fclose(g_out);
    printf("libc_cmp: %d reference floats, %d strings from the game's files\n", g_npvals, g_nsvals);
    return 0;
}
