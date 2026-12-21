/* Test of the game's C library (spec R08a T03): src/runtime/nfs4_libc.c against Open Watcom's own functions, which the
   game ran on until then (the thunks of gen_re.py), built by Open Watcom (tools/test_libc.sh):
   - rand/srand: the same sequences;
   - strtok: the same tokens, on its own state;
   - qsort: the same final order (ties tagged) and the same sequence of comparisons, for many sizes, element sizes
     and alignments, with many equal keys;
   - stricmp (the value, not only its sign), strupr, itoa;
   - strstr and strncmp against a plain definition with unsigned bytes (OW 2.0's own are wrong for bytes >= 0x80).
   Since spec A06 the game uses the system's strtok, strstr, strncmp and sprintf: their groups test those, with the
   same digests.
   Each group also prints a digest of the results of nfs4_libc.c (spec R08c T05, D39): built by Open Watcom, with
   Open Watcom's functions as the oracle, its digests are those of Open Watcom's own results, and they are frozen in
   tests/unit/ref/libc.txt; built by a GNU compiler (no oracle: the system's functions are others), only the digests
   are made, and tools/test_libc.sh compares them with the frozen ones.
   Exit code: the number of failed groups. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

int nfs4_rand(void);
void nfs4_srand(unsigned int seed);
void nfs4_qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
int nfs4_stricmp(const char *a, const char *b);
char *nfs4_strupr(char *s);
char *nfs4_itoa(int value, char *buf, int radix);

/* the platform functions of nfs4_libc.c are not under test */
unsigned int sdlw_disk_free(unsigned int drive, unsigned int v[4]) { (void)drive; (void)v; return 1; }
unsigned int sdlw_stack_avail(void) { return 0; }
int sdlw_setenv(const char *n, const char *v, int o) { (void)n; (void)v; (void)o; return -1; }
int sdlw_file_resize(int fd, int size) { (void)fd; (void)size; return -1; }
int sdlw_spawnvp(int mode, const char *path, const char *const *argv) { (void)mode; (void)path; (void)argv; return -1; }
#ifndef _WIN32
/* the translation of the paths (spec R10a T05) has its own test (sdl_path): here the path as given (spec R10a T09) */
char *sdlf_path(const char *path) { return strdup(path); }
void sdlf_path_free(char *p) { free(p); }
#endif

#define ORACLE 0        /* the oracle, Open Watcom's own functions, went with spec R08c (the tag ow-final) */
#ifndef _WIN32
/* the dead oracle calls compile outside Windows too (spec R10a T03): glibc has none of these */
#include <strings.h>
#define stricmp strcasecmp
#define strupr nfs4_strupr
#define itoa nfs4_itoa
#endif

static int g_fail;
static unsigned int g_dig;             /* digest of the results of nfs4_libc.c in the current group */

static void dig(unsigned int v)
{
    g_dig = (g_dig ^ v) * 16777619UL + 0x9e3779b9UL;
}

static void dig_mem(const void *p, size_t n)
{
    const unsigned char *b = p;

    while (n--)
        dig(*b++);
}

static void report(const char *what, int bad, int n)
{
    printf("%-10s %8d checks  %s\n", what, n, bad ? "FAIL" : "ok");
    printf("digest %-10s %08x\n", what, g_dig);
    g_dig = 0;
    if (bad)
        g_fail++;
}

/* a generator of its own (not rand: that is under test) */
static unsigned int g_seed = 12345;
static unsigned int rnd(unsigned int n)
{
    g_seed = g_seed * 69069UL + 1;
    return (unsigned int)((g_seed >> 8) % n);
}

static void test_rand(void)
{
    static const unsigned int seeds[] = { 1, 0, 2, 12345, 0x7fffffff, 0xffffffffu, 1000 };
    int n = 0;
    int bad = 0, i, k;

    for (i = 0; i < (int)(sizeof(seeds) / sizeof(seeds[0])); i++) {
        if (ORACLE)
            srand(seeds[i]);
        nfs4_srand(seeds[i]);
        for (k = 0; k < 5000; k++, n++) {
            int r = nfs4_rand();
            dig((unsigned long)r);
            if (ORACLE && rand() != r)
                bad = 1;
        }
    }
    report("rand", bad, n);
}

static void test_strtok(void)
{
    static const char *const text[] = { "a b  c", "  lead and trail  ", ",,x,,y,z,,", "", "   ", "one",
                                        "k=v;k2=v2\t; x", "\xe9t\xe9 \xff\x80 a" };
    static const char *const delim[] = { " ", " \t", ",", "=;\t ", "", "\x80\xff " };
    char a[64], b[64];
    char *ta, *tb;
    int n = 0;
    int bad = 0, i, j;

    for (i = 0; i < (int)(sizeof(text) / sizeof(text[0])); i++) {
        for (j = 0; j < (int)(sizeof(delim) / sizeof(delim[0])); j++) {
            strcpy(a, text[i]);
            strcpy(b, text[i]);
            ta = ORACLE ? strtok(a, delim[j]) : NULL;
            tb = strtok(b, delim[j]);
            for (;;) {
                n++;
                dig(tb == NULL ? 0xffffffffUL : (unsigned long)(tb - b));
                if (tb != NULL)
                    dig_mem(tb, strlen(tb));
                if (ORACLE && ((ta == NULL) != (tb == NULL)
                               || (ta != NULL && (ta - a != tb - b || strcmp(ta, tb) != 0)))) {
                    bad = 1;
                    break;
                }
                if (tb == NULL) {
                    /* one more call after the end */
                    tb = strtok(NULL, delim[j]);
                    dig(tb == NULL);
                    if (ORACLE && (strtok(NULL, delim[j]) == NULL) != (tb == NULL))
                        bad = 1;
                    break;
                }
                ta = ORACLE ? strtok(NULL, delim[j]) : NULL;
                tb = strtok(NULL, delim[j]);
            }
        }
    }
    report("strtok", bad, n);
}

/* qsort: elements of `size` bytes, the key in the first byte (few distinct values: many ties), the rest a tag; the
   comparator logs the offsets it is given (the pivot kept out of the array, on the stack of each qsort, as a mark) */
static size_t g_size;
static size_t g_count;
static char *g_base;

static unsigned int where(const void *x)
{
    const char *p = x;

    return p >= g_base && p < g_base + g_count * g_size ? (unsigned long)(p - g_base) : 0xfffffUL;
}

static unsigned int g_log;
static int g_calls;

static int cmp_key(const void *x, const void *y)
{
    const unsigned char *p = x, *q = y;

    g_log = g_log * 31 + where(x) * 7 + where(y);
    g_calls++;
    return (int)p[0] - (int)q[0];
}

static void test_qsort(void)
{
    static const size_t sizes[] = { 4, 4, 2, 8, 12, 3, 1, 16 };
    static unsigned char buf[2][4 * 1200 + 64];
    int n = 0;
    int bad = 0, si, rep, off;
    size_t count, k, j;

    for (si = 0; si < (int)(sizeof(sizes) / sizeof(sizes[0])); si++) {
        size_t size = sizes[si];
        g_size = size;
        for (rep = 0; rep < 60; rep++) {
            unsigned int la, lb;
            int ca, cb;
            int keys = 1 + (int)rnd(rep < 30 ? 4 : 200);

            count = rep < 40 ? (size_t)rep : (size_t)rnd((unsigned int)(4 * 1200 / size));
            g_count = count;
            off = si == 1 ? 2 : 0;          /* 4-byte elements off a 4-byte boundary */
            for (k = 0; k < count; k++) {
                unsigned char *e = buf[0] + off + k * size;
                e[0] = (unsigned char)rnd((unsigned int)keys);
                for (j = 1; j < size; j++)
                    e[j] = (unsigned char)(k >> (8 * ((j - 1) % 2)));
            }
            memcpy(buf[1], buf[0], sizeof(buf[0]));
            g_base = (char *)buf[0] + off;
            g_log = 0;
            g_calls = 0;
            if (ORACLE)
                qsort(buf[0] + off, count, size, cmp_key);
            la = g_log;
            ca = g_calls;
            g_base = (char *)buf[1] + off;
            g_log = 0;
            g_calls = 0;
            nfs4_qsort(buf[1] + off, count, size, cmp_key);
            lb = g_log;
            cb = g_calls;
            n += cb;
            dig(lb);
            dig((unsigned long)cb);
            dig_mem(buf[1] + off, count * size);    /* not the tail: that holds the previous round's elements */
            if (ORACLE && (la != lb || ca != cb || memcmp(buf[0], buf[1], sizeof(buf[0])) != 0)) {
                if (!bad)
                    printf("  qsort: size %u count %u keys %d: calls %d/%d log %08x/%08x\n", (unsigned)size,
                           (unsigned)count, keys, ca, cb, la, lb);
                bad = 1;
            }
        }
    }
    report("qsort", bad, n);
}

static void rnd_str(char *s, int len, int hi)
{
    static const char pool[] = "aAbBzZ09 _-@[`{~";
    int i;

    for (i = 0; i < len; i++)
        s[i] = hi && rnd(4) == 0 ? (char)(0x80 + rnd(0x80)) : pool[rnd(sizeof(pool) - 1)];
    s[len] = 0;
}

static void test_strings(void)
{
    char a[40], b[40], c[40];
    int n;
    int bad, i, r;
    static const int vals[] = { 0, 1, -1, 7, -7, 255, 1000, -32768, 0x7fffffff, (int)0x80000000u, 123456789 };
    static const int radix[] = { 2, 8, 10, 16, 36 };

    for (bad = 0, n = 0, i = 0; i < 20000; i++, n++) {
        rnd_str(a, (int)rnd(6), i & 1);
        strcpy(b, a);
        if (rnd(3) == 0)
            rnd_str(b, (int)rnd(6), i & 2);
        else if (b[0] != 0)
            b[rnd((unsigned int)strlen(b))] ^= 0x20;
        r = nfs4_stricmp(a, b);
        dig((unsigned long)r);
        if (ORACLE && stricmp(a, b) != r)
            bad = 1;
    }
    report("stricmp", bad, n);
    for (bad = 0, n = 0, i = 0; i < 5000; i++, n++) {
        rnd_str(a, (int)rnd(20), 1);
        strcpy(b, a);
        if (nfs4_strupr(b) != b)
            bad = 1;
        dig_mem(b, strlen(b) + 1);
        if (ORACLE && (strupr(a) != a || strcmp(a, b) != 0))
            bad = 1;
    }
    report("strupr", bad, n);
    for (bad = 0, n = 0, i = 0; i < (int)(sizeof(vals) / sizeof(vals[0])); i++) {
        int k;
        for (k = 0; k < (int)(sizeof(radix) / sizeof(radix[0])); k++, n++) {
            if (nfs4_itoa(vals[i], b, radix[k]) != b)
                bad = 1;
            dig_mem(b, strlen(b) + 1);
            if (ORACLE && (itoa(vals[i], a, radix[k]), strcmp(a, b) != 0))
                bad = 1;
        }
    }
    report("itoa", bad, n);
    /* strstr and strncmp: unsigned bytes, the plain definition */
    for (bad = 0, n = 0, i = 0; i < 20000; i++, n++) {
        const char *want = NULL;
        size_t la, lb, k;

        rnd_str(a, (int)rnd(12), 1);
        rnd_str(b, (int)rnd(3), 1);
        if (rnd(2) && strlen(a) >= 2) {
            k = rnd((unsigned int)strlen(a) - 1);
            memcpy(b, a + k, 1 + rnd(2));
            b[1 + (rnd(2) & (strlen(a + k) > 1))] = 0;
        }
        la = strlen(a);
        lb = strlen(b);
        for (k = 0; k + lb <= la; k++)
            if (memcmp(a + k, b, lb) == 0) {
                want = a + k;
                break;
            }
        dig(strstr(a, b) == NULL ? 0xffffffffUL : (unsigned long)(strstr(a, b) - a));
        if (strstr(a, b) != want)
            bad = 1;
        strcpy(c, a);
        if (rnd(2))
            rnd_str(c, (int)rnd(12), 1);
        k = rnd(14);
        r = strncmp(a, c, k);
        {
            int w = 0;
            size_t m;
            for (m = 0; m < k; m++) {
                if ((unsigned char)a[m] != (unsigned char)c[m]) {
                    w = (int)(unsigned char)a[m] - (int)(unsigned char)c[m];
                    break;
                }
                if (a[m] == 0)
                    break;
            }
            if ((r > 0) != (w > 0) || (r < 0) != (w < 0))     /* the sign: the value is the library's */
                bad = 1;
            dig((unsigned long)w);
        }
    }
    report("strstr/ncmp", bad, n);
}

static int vs(char *buf, const char *fmt, ...)
{
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = vsprintf(buf, fmt, ap);
    va_end(ap);
    return r;
}

static void test_printf(void)
{
    char a[128], b[128];
    int bad = 0;

    sprintf(b, "%d %5.2f %s %x %c|", -12, 3.14159, "abc", 0xbeef, 'Q');
    dig_mem(b, strlen(b) + 1);
    if (ORACLE)
        sprintf(a, "%d %5.2f %s %x %c|", -12, 3.14159, "abc", 0xbeef, 'Q');
    else
        strcpy(a, b);
    if (strcmp(a, b) != 0)
        bad = 1;
    vs(b, "%d %5.2f %s %x %c|", -12, 3.14159, "abc", 0xbeef, 'Q');
    dig_mem(b, strlen(b) + 1);
    if (strcmp(a, b) != 0)
        bad = 1;
    report("sprintf", bad, 2);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    test_rand();
    test_strtok();
    test_qsort();
    test_strings();
    test_printf();
    printf("%d groups failed\n", g_fail);
    return g_fail;
}
