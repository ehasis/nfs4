/* nfs4_libc.c: the C library functions that are the game's own (spec R08a T03, D9; spec A06 D3-D5), declared in
   nfs4_libc.h. The rest of the C library the game calls directly. Here are:
   - rand/srand (the Watcom LCG) and qsort (the algorithm of the game's 0x5476a8, the same as Open Watcom's): the
     sequence and the order of ties are part of the game's behaviour, and every C library has its own;
   - the functions of a path (fopen, access, mkdir...): the game's paths are those of Windows;
   - time, which the headless runtime replaces;
   - what the C standard does not have: stricmp, strupr, itoa, and the Watcom extensions that are about the system (free
     disk space, stack left, setenv, chsize, spawn), which go to the platform (plat_sys.h, src/platform/sdl_win32.c).
   Until spec R08a these were thunks to Open Watcom's library, and until spec A06 every stateful function went through
   here, sprintf and sscanf with Open Watcom's float conversions.
   This file does not include nfs4.h. The address of each game function is in a comment. tools/test_libc.sh checks rand,
   qsort and the string functions against Open Watcom's results. */
#ifndef _WIN32
#define _GNU_SOURCE                     /* fopencookie (spec R10a T05) */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <io.h>
#include <direct.h>
#include <process.h>
#else
#include <strings.h>                    /* the POSIX ones (spec R10a T03) */
#include <sys/stat.h>
#include <unistd.h>
#include "plat_io.h"                    /* struct _diskfree_t */
#endif
#include "plat_sys.h"
#include "nfs4_libc.h"

/* ---- stdio --------------------------------------------------------------------------------------------------- */

#ifndef _WIN32
/* Outside Windows (spec R10a T05, D15/D16): the game's paths go through the platform's translation (sdlf_path:
   '\' and the case of the names, src/platform/sdl_file.c), and a file opened without "b" is in Windows' text mode: "\n"
   is written as "\r\n", and "\r\n" is read as "\n" (the game writes abortmsg.txt and except.txt so, as on Windows).
   The position (ftell, fseek) is the one in the file, as Windows gives it. */
typedef struct TextFile {
    FILE *f;
    int cr;                         /* a '\r' read and held back: the next byte decides */
} TextFile;

static ssize_t text_read(void *c, char *buf, size_t n)
{
    TextFile *t = (TextFile *)c;
    size_t got = 0;

    while (got < n) {
        int ch = t->cr ? '\r' : fgetc(t->f);

        t->cr = 0;
        if (ch == EOF)
            break;
        if (ch == '\r') {
            int next = fgetc(t->f);

            if (next == '\n') {
                ch = '\n';
            } else if (next != EOF) {
                ungetc(next, t->f);
            }
        }
        buf[got++] = (char)ch;
    }
    return (ssize_t)got;
}

static ssize_t text_write(void *c, const char *buf, size_t n)
{
    TextFile *t = (TextFile *)c;
    size_t i;

    for (i = 0; i < n; i++) {
        if (buf[i] == '\n' && fputc('\r', t->f) == EOF)
            return i > 0 ? (ssize_t)i : -1;
        if (fputc((unsigned char)buf[i], t->f) == EOF)
            return i > 0 ? (ssize_t)i : -1;
    }
    return (ssize_t)n;
}

static int text_seek(void *c, off64_t *off, int whence)
{
    TextFile *t = (TextFile *)c;

    t->cr = 0;
    if (fseeko(t->f, (off_t)*off, whence) != 0)
        return -1;
    *off = (off64_t)ftello(t->f);
    return 0;
}

static int text_close(void *c)
{
    TextFile *t = (TextFile *)c;
    int r = fclose(t->f);

    free(t);
    return r;
}

FILE *nfs4_fopen(const char *name, const char *mode)                    /* 0x546118 */
{
    static const cookie_io_functions_t io = {text_read, text_write, text_seek, text_close};
    char m[8], *path;
    FILE *f, *tf;
    TextFile *t;
    size_t i, j;

    for (i = j = 0; mode[i] != 0 && j < sizeof(m) - 2; i++)
        if (mode[i] != 't')
            m[j++] = mode[i];
    m[j] = 0;
    if (strchr(m, 'b') == NULL)
        strcat(m, "b");                         /* the file in binary; the cookie does the text */
    path = sdlf_path(name);
    f = fopen(path != NULL ? path : name, m);
    sdlf_path_free(path);
    if (f == NULL || strchr(mode, 'b') != NULL)
        return f;
    t = malloc(sizeof(*t));
    if (t == NULL) {
        fclose(f);
        return NULL;
    }
    t->f = f;
    t->cr = 0;
    m[strcspn(m, "b")] = 0;
    tf = fopencookie(t, mode[0] == 'r' && strchr(mode, '+') == NULL ? "r" : mode[0] == 'a' ? "a+" : "w+", io);
    if (tf == NULL)
        text_close(t);
    else
        setvbuf(tf, NULL, _IONBF, 0);           /* through to the file at once: ftell gives its bytes */
    return tf;
}

/* a function of a path, on its translation */
#define ON_PATH(call, path, ...)                                \
    do {                                                        \
        char *p_ = sdlf_path(path);                             \
        int r_ = call(p_ != NULL ? p_ : (path), ##__VA_ARGS__); \
        sdlf_path_free(p_);                                     \
        return r_;                                              \
    } while (0)
#else
FILE *nfs4_fopen(const char *name, const char *mode)                    /* 0x546118 */
{
    return fopen(name, mode);
}
#define ON_PATH(call, path, ...)    return call((path), ##__VA_ARGS__)
#endif

/* ---- files and directories ----------------------------------------------------------------------------------- */

int nfs4_access(const char *path, int mode)                             /* 0x560530 */
{
    ON_PATH(access, path, mode);
}

#ifndef _WIN32
/* Windows' chmod only sets or clears the read-only attribute (S_IWRITE, 0x80, of the game's 0x180): the same here
   on the write bits, the rest of the mode as it is (spec R10a review 1: a folder given 0x180 kept no x bit) */
static int win_chmod(const char *path, int mode)
{
    struct stat st;

    if (stat(path, &st) != 0)
        return -1;
    return chmod(path, (mode & 0x80) ? (st.st_mode | S_IWUSR) & 07777
                                     : st.st_mode & 07777 & ~(mode_t)(S_IWUSR | S_IWGRP | S_IWOTH));
}
#endif

int nfs4_chmod(const char *path, int mode)                              /* 0x5515c0 */
{
#ifdef _WIN32
    return chmod(path, mode);
#else
    ON_PATH(win_chmod, path, mode);
#endif
}

int nfs4_chsize(int fd, int size)                                       /* 0x54d100 */
{
    return sdlw_file_resize(fd, size);
}

int nfs4_mkdir(const char *path)                                        /* 0x54ce60 */
{
#ifdef _WIN32
    return mkdir(path);
#else
    ON_PATH(mkdir, path, 0777);                 /* the mode of the folder: 0777 less the umask */
#endif
}

int nfs4_rmdir(const char *path)                                        /* 0x551600 */
{
    ON_PATH(rmdir, path);
}

int nfs4_unlink(const char *path)                                       /* 0x551790 */
{
    ON_PATH(unlink, path);
}

char *nfs4_getcwd(char *buf, size_t size)                               /* 0x553960 */
{
#ifdef _WIN32
    return getcwd(buf, size);
#else
    char *r = getcwd(buf, size), *p;

    for (p = r; p != NULL && *p != 0; p++)      /* '\' between the names, as the game reads them (spec R10a T05) */
        if (*p == '/')
            *p = '\\';
    return r;
#endif
}

/* 0x553a00: the free space of a drive (1 = A:, 0 = the current one); 0 or an error code */
unsigned nfs4_dos_getdiskfree(unsigned drive, struct _diskfree_t *df)
{
    unsigned v[4];
    unsigned r = sdlw_disk_free(drive, v);

    if (r == 0) {
        df->total_clusters = v[0];
        df->avail_clusters = v[1];
        df->sectors_per_cluster = v[2];
        df->bytes_per_sector = v[3];
    }
    return r;
}

/* ---- environment, process, time ------------------------------------------------------------------------------ */

int nfs4_setenv(const char *name, const char *value, int overwrite)     /* 0x55aa70 */
{
    return sdlw_setenv(name, value, overwrite);
}

int nfs4_getpid(void)                                                   /* 0x54da40 */
{
    return (int)getpid();
}

/* 0x55989d plat_exit: `xor eax,eax; call exit` */
void plat_exit(void)
{
    exit(0);
}

/* 0x55a450 rt_spawn_va: spawnlp(mode, path, arg0, ..., NULL) */
int rt_spawn_va(int mode, char *path, ...)
{
    const char *argv[32];
    va_list ap;
    int n = 0;

    va_start(ap, path);
    while (n < 31 && (argv[n] = va_arg(ap, const char *)) != NULL)
        n++;
    va_end(ap);
    argv[n] = NULL;
    return sdlw_spawnvp(mode, path, argv);
}

/* 0x56ce30: the bytes of stack left to the calling thread */
unsigned nfs4_stackavail(void)
{
    return sdlw_stack_avail();
}

/* the game keeps the time in 32 bits, as Open Watcom's time_t; x86-64 mingw has only the 64-bit one (spec R09a; where
   the game keeps the time in an int is R09b). The i686 build had the 32-bit one until spec R09c (D24 of spec R08b) */
/* 0x555270. The headless runtime's deterministic clock replaces it (src/headless/headless.c) */
time_t (*nfs4_time_hook)(time_t *) = time;

time_t nfs4_time(time_t *t)
{
    return nfs4_time_hook(t);
}

/* ---- rand ---------------------------------------------------------------------------------------------------- */
/* Open Watcom keeps the state per thread; every caller of the game runs on the main thread (seg038, seg103, seg166),
   so one copy is the same. */

static unsigned int g_rand_next = 1;

int nfs4_rand(void)                                                     /* 0x54cfec */
{
    g_rand_next = g_rand_next * 1103515245u + 12345u;
    return (int)((g_rand_next >> 16) & 0x7fff);
}

void nfs4_srand(unsigned int seed)                                      /* 0x54d010 */
{
    g_rand_next = seed;
}

/* ---- strings ------------------------------------------------------------------------------------------------- */

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

int nfs4_stricmp(const char *a, const char *b)                          /* 0x547580 */
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;

    for (; lower(*p) == lower(*q); p++, q++) {
        if (*p == 0)
            return 0;
    }
    return lower(*p) - lower(*q);
}

char *nfs4_strupr(char *s)                                              /* 0x55a500 */
{
    unsigned char *p;

    for (p = (unsigned char *)s; *p != 0; p++) {
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
    }
    return s;
}

/* 0x57893c. Negative only in base 10, digits in lower case */
char *nfs4_itoa(int value, char *buf, int radix)
{
    char tmp[34];
    char *p = buf;
    unsigned int v = (unsigned int)value;
    int n = 0;

    if (radix == 10 && value < 0) {
        *p++ = '-';
        v = 0u - v;
    }
    do {
        tmp[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[v % (unsigned int)radix];
        v /= (unsigned int)radix;
    } while (v != 0);
    while (n > 0)
        *p++ = tmp[--n];
    *p = 0;
    return buf;
}

/* ---- qsort --------------------------------------------------------------------------------------------------- */
/* 0x5476a8, the game's (Watcom 11) and Open Watcom 2.0's qsort: Bentley-McIlroy partitioning with the pivot out of
   line for 4-byte elements (swapped to the base for the others), a pseudomedian of 9 above 42 elements and of 3
   above 29, a shell sort of steps 3 and 1 below 16, and the larger partition on a stack. The order of the
   comparisons, and so the order of equal elements, is the game's. */
typedef int (*nfs4_cmp_fn)(const void *, const void *);

static void swap_bytes(char *a, char *b, size_t n)
{
    char t;

    while (n-- != 0) {
        t = *a;
        *a++ = *b;
        *b++ = t;
    }
}

/* 0x547630 qsort_median3 */
static char *med3(char *a, char *b, char *c, nfs4_cmp_fn cmp)
{
    if (cmp(a, b) > 0) {
        if (cmp(a, c) <= 0)
            return a;
        if (cmp(b, c) <= 0)
            return c;
        return b;
    }
    if (cmp(a, c) >= 0)
        return a;
    if (cmp(b, c) <= 0)
        return b;
    return c;
}

void nfs4_qsort(void *in_base, size_t n, size_t size, nfs4_cmp_fn cmp)
{
    char *base = (char *)in_base;
    char *p1, *p2, *pa, *pb, *pc, *pd, *pn, *pv, *mid;
    unsigned int v;
    int r, word, shell;
    size_t count, s, rr;
    unsigned int sp = 0;
    char *base_stack[32];
    size_t num_stack[32];

    /* 4-byte elements on a 4-byte boundary: swapped as words, and the pivot kept out of line */
    word = (((size_t)base | size) & 3) == 0 && size == 4;
#define EXCH(a, b) do { if (word) { unsigned int t_ = *(unsigned int *)(a); *(unsigned int *)(a) = \
        *(unsigned int *)(b); *(unsigned int *)(b) = t_; } else swap_bytes((a), (b), size); } while (0)
    for (;;) {
        while (n > 1) {
            if (n < 16) {
                for (shell = (int)size * 3; shell > 0; shell -= 2 * (int)size) {
                    for (p1 = base + shell; p1 < base + n * size; p1 += shell) {
                        for (p2 = p1; p2 > base && cmp(p2 - shell, p2) > 0; p2 -= shell)
                            EXCH(p2, p2 - shell);
                    }
                }
                break;
            }
            mid = base + (n >> 1) * size;
            if (n > 29) {
                p1 = base;
                p2 = base + (n - 1) * size;
                if (n > 42) {
                    s = (n >> 3) * size;
                    p1 = med3(p1, p1 + s, p1 + 2 * s, cmp);
                    mid = med3(mid - s, mid, mid + s, cmp);
                    p2 = med3(p2 - 2 * s, p2 - s, p2, cmp);
                }
                mid = med3(p1, mid, p2, cmp);
            }
            if (!word) {
                pv = base;
                EXCH(pv, mid);
            } else {
                pv = (char *)&v;
                v = *(unsigned int *)mid;
            }
            pa = pb = base;
            pc = pd = base + (n - 1) * size;
            count = n;
            for (;;) {
                while (count != 0 && (r = cmp(pb, pv)) <= 0) {
                    if (r == 0) {
                        EXCH(pa, pb);
                        pa += size;
                    }
                    pb += size;
                    count--;
                }
                while (count != 0 && (r = cmp(pc, pv)) >= 0) {
                    if (r == 0) {
                        EXCH(pc, pd);
                        pd -= size;
                    }
                    pc -= size;
                    count--;
                }
                if (count == 0)
                    break;
                EXCH(pb, pc);
                pb += size;
                count--;
                if (count == 0)
                    break;
                pc -= size;
                count--;
            }
            pn = base + n * size;
            s = (size_t)((int)(pa - base) < (int)(pb - pa) ? pa - base : pb - pa);
            if (s > 0)
                swap_bytes(base, pb - s, s);
            s = (size_t)(pd - pc) < (size_t)(pn - pd - size) ? (size_t)(pd - pc) : (size_t)(pn - pd - size);
            if (s > 0)
                swap_bytes(pb, pn - s, s);
            rr = (size_t)(pb - pa);
            s = (size_t)(pd - pc);
            if (s >= rr) {                      /* the larger partition on the stack */
                base_stack[sp] = pn - s;
                num_stack[sp] = s / size;
                n = rr / size;
            } else {
                if (rr <= size)
                    break;
                base_stack[sp] = base;
                num_stack[sp] = rr / size;
                base = pn - s;
                n = s / size;
            }
            sp++;
        }
        if (sp == 0)
            break;
        sp--;
        base = base_stack[sp];
        n = num_stack[sp];
    }
#undef EXCH
}
