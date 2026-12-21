/* Differential test of src/platform/sdl_file.c (spec R03 T07): the same file operations through Windows (CreateFileA,
   ReadFile, WriteFile, SetFilePointer, GetFileSize, SetEndOfFile, CreateFileMappingA, MapViewOfFile,
   UnmapViewOfFile, CloseHandle) and through sdl_file.c, each side on its own copy of the same files ("w_" and "s_");
   return values, last errors, the bytes read and the files left behind must be equal. Run by tools/test_sdl_file.sh,
   in build/unit/sdl_file/work. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdl_plat.h"

/* sdl_file.c reports its errors through sdl_thread.c's per-thread error: one thread here */
static unsigned int g_err;
void sdlt_set_last_error(unsigned int err) { g_err = err; }
unsigned int sdlt_get_last_error(void) { return g_err; }
/* and logs through sdl_plat.c's log */
void sdlp_log(const char *fmt, ...) { (void)fmt; }

static int checks, bad;
static char g_case[256];
static unsigned int g_werr;     /* GetLastError right after the Win32 call (SDL calls Win32 itself and changes it) */
#define W(call) ((call), g_werr = GetLastError())

static void fail(const char *fmt, ...)
{
    va_list ap;

    bad++;
    if (bad > 80)
        return;
    printf("MISMATCH [%s] ", g_case);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

static void same_u(const char *what, unsigned int w, unsigned int s)
{
    checks++;
    if (w != s)
        fail("%s: win %u (0x%x), sdl %u (0x%x)", what, w, w, s, s);
}

static void clear_err(void)
{
    SetLastError(0);
    g_werr = 0;
    g_err = 0;
}

static void same_err(const char *what)
{
    same_u(what, g_werr, g_err);
}

static void put_file(const char *name, const void *data, unsigned int n)
{
    char p[64];
    FILE *f;
    int i;

    for (i = 0; i < 2; i++) {
        sprintf(p, "%s_%s", i ? "s" : "w", name);
        f = fopen(p, "wb");
        if (n)
            fwrite(data, 1, n, f);
        fclose(f);
    }
}

static void del_file(const char *name)
{
    char p[64];

    sprintf(p, "w_%s", name);
    DeleteFileA(p);
    sprintf(p, "s_%s", name);
    DeleteFileA(p);
}

/* the two copies of a file: both missing, or the same bytes */
static void same_files(const char *name)
{
    char p[64];
    static unsigned char a[1 << 16], b[1 << 16];
    unsigned int na = 0, nb = 0;
    FILE *f;
    int ea, eb;

    sprintf(p, "w_%s", name);
    f = fopen(p, "rb");
    ea = f != NULL;
    if (f) { na = (unsigned int)fread(a, 1, sizeof(a), f); fclose(f); }
    sprintf(p, "s_%s", name);
    f = fopen(p, "rb");
    eb = f != NULL;
    if (f) { nb = (unsigned int)fread(b, 1, sizeof(b), f); fclose(f); }
    checks++;
    if (ea != eb || na != nb || memcmp(a, b, na) != 0)
        fail("file %s: win %s %u bytes, sdl %s %u bytes%s", name, ea ? "present" : "missing", na,
             eb ? "present" : "missing", nb, (ea && eb && na == nb) ? " (contents differ)" : "");
}

typedef struct { HANDLE w; void *s; int ok; } Pair;

static Pair open2(const char *name, unsigned int acc, unsigned int disp)
{
    char pw[64], ps[64];
    Pair p;

    if (_stricmp(name, "nul") == 0 || strchr(name, '\\') != NULL || strchr(name, '/') != NULL) {
        strcpy(pw, name);
        strcpy(ps, name);
    } else {
        sprintf(pw, "w_%s", name);
        sprintf(ps, "s_%s", name);
    }
    SetLastError(0x1234);                       /* a stale error: who changes it on success (review 1) */
    g_err = 0x1234;
    W(p.w = CreateFileA(pw, acc, 0, NULL, disp, FILE_ATTRIBUTE_NORMAL, NULL));
    p.s = sdlf_CreateFileA(ps, acc, 0, NULL, disp, FILE_ATTRIBUTE_NORMAL, NULL);
    same_u("open ok", p.w != INVALID_HANDLE_VALUE, p.s != (void *)-1);
    same_err("open error");
    p.ok = p.w != INVALID_HANDLE_VALUE && p.s != (void *)-1;
    if (!p.ok) {
        if (p.w != INVALID_HANDLE_VALUE) CloseHandle(p.w);
        if (p.s != (void *)-1) sdlf_CloseHandle(p.s);
    }
    return p;
}

static void close2(Pair *p)
{
    same_u("close", CloseHandle(p->w) != 0, sdlf_CloseHandle(p->s) != 0);
}

static void read2(Pair *p, unsigned int n)
{
    static char a[4096], b[4096];
    DWORD ga = 0x5a5a;
    unsigned int gb = 0x5a5a;
    int ra, rb;

    memset(a, 0x11, sizeof(a));
    memset(b, 0x11, sizeof(b));
    clear_err();
    W(ra = ReadFile(p->w, a, n, &ga, NULL) != 0);
    rb = sdlf_ReadFile(p->s, b, n, &gb, NULL) != 0;
    same_u("read ok", ra, rb);
    if (!ra || !rb)
        same_err("read error");
    same_u("read count", ga, gb);
    checks++;
    if (memcmp(a, b, n) != 0)
        fail("read bytes differ");
}

static void write2(Pair *p, const char *data, unsigned int n)
{
    DWORD pa = 0x5a5a;
    unsigned int pb = 0x5a5a;
    int ra, rb;

    clear_err();
    W(ra = WriteFile(p->w, data, n, &pa, NULL) != 0);
    rb = sdlf_WriteFile(p->s, data, n, &pb, NULL) != 0;
    same_u("write ok", ra, rb);
    if (!ra || !rb)
        same_err("write error");
    same_u("write count", pa, pb);
}

static void seek2(Pair *p, int dist, unsigned int method)
{
    unsigned int a, b;

    clear_err();
    W(a = SetFilePointer(p->w, dist, NULL, method));
    b = sdlf_SetFilePointer(p->s, dist, NULL, method);
    same_u("seek", a, b);
    if (a == 0xffffffffu || b == 0xffffffffu)
        same_err("seek error");
}

static void size2(Pair *p)
{
    clear_err();
    same_u("size", GetFileSize(p->w, NULL), sdlf_GetFileSize(p->s, NULL));
}

static void eof2(Pair *p)
{
    int a, b;

    clear_err();
    W(a = SetEndOfFile(p->w) != 0);
    b = sdlf_SetEndOfFile(p->s) != 0;
    same_u("set end of file", a, b);
    if (!a || !b)
        same_err("set end of file error");
}

static const char *acc_name(unsigned int acc)
{
    switch (acc) {
    case GENERIC_READ: return "R";
    case GENERIC_WRITE: return "W";
    default: return "RW";
    }
}

/* every disposition x access, on a missing, an empty and a 100-byte file */
static void t_open_modes(void)
{
    static const unsigned int accs[3] = { GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE };
    char data[100];
    int disp, a, kind, i;

    for (i = 0; i < 100; i++)
        data[i] = (char)('A' + i % 26);
    for (kind = 0; kind < 3; kind++) {
        for (disp = 1; disp <= 5; disp++) {
            for (a = 0; a < 3; a++) {
                Pair p;

                sprintf(g_case, "open %s disp %d acc %s", kind == 0 ? "missing" : kind == 1 ? "empty" : "100 bytes",
                        disp, acc_name(accs[a]));
                del_file("m.bin");
                if (kind == 1)
                    put_file("m.bin", "", 0);
                else if (kind == 2)
                    put_file("m.bin", data, 100);
                p = open2("m.bin", accs[a], (unsigned int)disp);
                if (p.ok) {
                    size2(&p);
                    read2(&p, 10);              /* fails on a write-only handle */
                    write2(&p, "0123456789", 10);   /* fails on a read-only handle */
                    seek2(&p, 0, FILE_CURRENT);
                    seek2(&p, 0, FILE_BEGIN);
                    read2(&p, 200);             /* short read at the end */
                    read2(&p, 10);              /* at the end: 0 bytes */
                    seek2(&p, 150, FILE_BEGIN); /* past the end */
                    read2(&p, 10);
                    write2(&p, "xyz", 3);       /* the gap fills with zeros */
                    size2(&p);
                    seek2(&p, -5, FILE_END);
                    read2(&p, 10);
                    seek2(&p, -1000, FILE_CURRENT); /* negative: fails, position unchanged */
                    seek2(&p, 0, FILE_CURRENT);
                    seek2(&p, 40, FILE_BEGIN);
                    eof2(&p);                   /* cut at 40 (needs write access) */
                    size2(&p);
                    seek2(&p, 0, FILE_CURRENT);
                    seek2(&p, 60, FILE_BEGIN);
                    eof2(&p);                   /* extend to 60 */
                    size2(&p);
                    seek2(&p, 0, FILE_BEGIN);
                    read2(&p, 100);
                    close2(&p);
                }
                same_files("m.bin");
            }
        }
    }
    del_file("m.bin");
}

/* mapping: read-only view of an archive, a writable view written back, an empty file, a read-only handle asked for
   a writable mapping */
static void t_mapping(void)
{
    static char data[40000];
    Pair p;
    HANDLE mw;
    void *ms;
    unsigned char *vw, *vs;
    int i;

    for (i = 0; i < (int)sizeof(data); i++)
        data[i] = (char)(i * 7 + (i >> 8));
    put_file("map.bin", data, sizeof(data));

    strcpy(g_case, "map read-only");
    p = open2("map.bin", GENERIC_READ, OPEN_EXISTING);
    if (p.ok) {
        clear_err();
        W(mw = CreateFileMappingA(p.w, NULL, PAGE_READONLY | SEC_COMMIT, 0, 0, NULL));
        ms = sdlf_CreateFileMappingA(p.s, NULL, PAGE_READONLY | SEC_COMMIT, 0, 0, NULL);
        same_u("mapping ok", mw != NULL, ms != NULL);
        vw = mw ? MapViewOfFile(mw, FILE_MAP_READ, 0, 0, sizeof(data)) : NULL;
        vs = ms ? sdlf_MapViewOfFile(ms, FILE_MAP_READ, 0, 0, sizeof(data)) : NULL;
        same_u("view ok", vw != NULL, vs != NULL);
        checks++;
        if (vw && vs && memcmp(vw, vs, sizeof(data)) != 0)
            fail("views differ");
        read2(&p, 100);                         /* the file position is not the view's */
        if (vw) same_u("unmap", UnmapViewOfFile(vw) != 0, vs ? sdlf_UnmapViewOfFile(vs) != 0 : 0);
        if (mw) CloseHandle(mw);
        if (ms) sdlf_CloseHandle(ms);
        close2(&p);
    }
    same_files("map.bin");

    strcpy(g_case, "map writable");
    p = open2("map.bin", GENERIC_READ | GENERIC_WRITE, OPEN_EXISTING);
    if (p.ok) {
        clear_err();
        W(mw = CreateFileMappingA(p.w, NULL, PAGE_READWRITE | SEC_COMMIT, 0, 0, NULL));
        ms = sdlf_CreateFileMappingA(p.s, NULL, PAGE_READWRITE | SEC_COMMIT, 0, 0, NULL);
        same_u("mapping ok", mw != NULL, ms != NULL);
        vw = mw ? MapViewOfFile(mw, FILE_MAP_WRITE, 0, 0, sizeof(data)) : NULL;
        vs = ms ? sdlf_MapViewOfFile(ms, FILE_MAP_WRITE, 0, 0, sizeof(data)) : NULL;
        same_u("view ok", vw != NULL, vs != NULL);
        if (vw && vs) {
            memcpy(vw + 1000, "changed through the view", 24);
            memcpy(vs + 1000, "changed through the view", 24);
            vw[sizeof(data) - 1] = 0x42;
            vs[sizeof(data) - 1] = 0x42;
        }
        if (vw) same_u("unmap", UnmapViewOfFile(vw) != 0, vs ? sdlf_UnmapViewOfFile(vs) != 0 : 0);
        if (mw) CloseHandle(mw);
        if (ms) sdlf_CloseHandle(ms);
        close2(&p);
    }
    same_files("map.bin");

    /* review 1: the file closed before the view, and the mapping closed before the view: the writes still reach
       the file */
    for (i = 0; i < 2; i++) {
        sprintf(g_case, "map writable, %s closed before the view", i == 0 ? "file" : "mapping");
        p = open2("map.bin", GENERIC_READ | GENERIC_WRITE, OPEN_EXISTING);
        if (!p.ok)
            continue;
        mw = CreateFileMappingA(p.w, NULL, PAGE_READWRITE | SEC_COMMIT, 0, 0, NULL);
        ms = sdlf_CreateFileMappingA(p.s, NULL, PAGE_READWRITE | SEC_COMMIT, 0, 0, NULL);
        vw = mw ? MapViewOfFile(mw, FILE_MAP_WRITE, 0, 0, sizeof(data)) : NULL;
        vs = ms ? sdlf_MapViewOfFile(ms, FILE_MAP_WRITE, 0, 0, sizeof(data)) : NULL;
        same_u("view ok", vw != NULL, vs != NULL);
        if (vw == NULL || vs == NULL)
            continue;
        memcpy(vw + 77 + i, "late write", 10);
        memcpy(vs + 77 + i, "late write", 10);
        if (i == 0) {
            close2(&p);
            same_u("close mapping", CloseHandle(mw) != 0, sdlf_CloseHandle(ms) != 0);
        } else {
            same_u("close mapping", CloseHandle(mw) != 0, sdlf_CloseHandle(ms) != 0);
            close2(&p);
        }
        same_u("unmap", UnmapViewOfFile(vw) != 0, sdlf_UnmapViewOfFile(vs) != 0);
        same_files("map.bin");
    }

    strcpy(g_case, "map writable on a read-only handle");
    p = open2("map.bin", GENERIC_READ, OPEN_EXISTING);
    if (p.ok) {
        clear_err();
        W(mw = CreateFileMappingA(p.w, NULL, PAGE_READWRITE | SEC_COMMIT, 0, 0, NULL));
        ms = sdlf_CreateFileMappingA(p.s, NULL, PAGE_READWRITE | SEC_COMMIT, 0, 0, NULL);
        same_u("mapping ok", mw != NULL, ms != NULL);
        if (!mw || !ms) same_err("mapping error");
        if (mw) CloseHandle(mw);
        if (ms) sdlf_CloseHandle(ms);
        close2(&p);
    }

    strcpy(g_case, "map an empty file");
    put_file("empty.bin", "", 0);
    p = open2("empty.bin", GENERIC_READ, OPEN_EXISTING);
    if (p.ok) {
        clear_err();
        W(mw = CreateFileMappingA(p.w, NULL, PAGE_READONLY | SEC_COMMIT, 0, 0, NULL));
        ms = sdlf_CreateFileMappingA(p.s, NULL, PAGE_READONLY | SEC_COMMIT, 0, 0, NULL);
        same_u("mapping ok", mw != NULL, ms != NULL);
        if (!mw || !ms) same_err("mapping error");
        if (mw) CloseHandle(mw);
        if (ms) sdlf_CloseHandle(ms);
        close2(&p);
    }
    del_file("map.bin");
    del_file("empty.bin");
}

/* the null device, folders and missing folders */
static void t_special(void)
{
    static const unsigned int accs[3] = { GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE };
    static const char *names[] = { "nul", "NUL", "Nul", "nul.txt", "sub\\nul", "sub\\NUL", "nosuchdir\\nul", "sub",
                                   "sub\\", "nosuchdir\\f.bin", "sub\\missing.bin" };
    int a, n, disp;

    CreateDirectoryA("sub", NULL);
    for (n = 0; n < (int)(sizeof(names) / sizeof(names[0])); n++) {
        for (a = 0; a < 3; a++) {
            for (disp = 2; disp <= 3; disp++) {
                Pair p;
                HANDLE mw;
                void *ms;

                if (disp == 2 && strncmp(names[n], "sub\\m", 5) == 0)
                    continue;                   /* would create it */
                sprintf(g_case, "%s disp %d acc %s", names[n], disp, acc_name(accs[a]));
                p = open2(names[n], accs[a], (unsigned int)disp);
                if (!p.ok)
                    continue;
                size2(&p);
                read2(&p, 16);
                write2(&p, "0123456789abcdef", 16);
                seek2(&p, 100, FILE_BEGIN);
                seek2(&p, 0, FILE_CURRENT);
                read2(&p, 16);
                clear_err();
                W(mw = CreateFileMappingA(p.w, NULL, PAGE_READONLY, 0, 0, NULL));
                ms = sdlf_CreateFileMappingA(p.s, NULL, PAGE_READONLY, 0, 0, NULL);
                same_u("mapping ok", mw != NULL, ms != NULL);
                if (!mw || !ms) same_err("mapping error");
                if (mw) CloseHandle(mw);
                if (ms) sdlf_CloseHandle(ms);
                close2(&p);
            }
        }
    }
    DeleteFileA("sub\\nul.txt");
    RemoveDirectoryA("sub");
}

/* a few hundred random operations on one file */
static void t_random(void)
{
    static char buf[3000];
    Pair p;
    int i, op;

    srand(12345);
    for (i = 0; i < (int)sizeof(buf); i++)
        buf[i] = (char)rand();
    put_file("r.bin", buf, 1000);
    strcpy(g_case, "random");
    p = open2("r.bin", GENERIC_READ | GENERIC_WRITE, OPEN_EXISTING);
    if (!p.ok)
        return;
    for (i = 0; i < 600; i++) {
        op = rand() % 6;
        sprintf(g_case, "random op %d (%d)", i, op);
        switch (op) {
        case 0: read2(&p, (unsigned int)(rand() % 2500)); break;
        case 1: write2(&p, buf + rand() % 1000, (unsigned int)(rand() % 2000)); break;
        case 2: seek2(&p, rand() % 4000 - 500, (unsigned int)(rand() % 3)); break;
        case 3: size2(&p); break;
        case 4: if (rand() % 8 == 0) eof2(&p); break;
        default: seek2(&p, 0, FILE_CURRENT); break;
        }
    }
    close2(&p);
    same_files("r.bin");
    del_file("r.bin");
}

/* ======== T08: folders, searches and paths ======== */

static void same_s(const char *what, const char *w, const char *s)
{
    checks++;
    if (strcmp(w, s) != 0)
        fail("%s: win \"%s\", sdl \"%s\"", what, w, s);
}

static void t_charupper(void)
{
    int c;

    strcpy(g_case, "CharUpperA");
    for (c = 1; c < 256; c++) {
        char a[2], b[2];
        a[0] = b[0] = (char)c;
        a[1] = b[1] = 0;
        CharUpperA(a);
        sdlf_CharUpperA(b);
        checks++;
        if (a[0] != b[0])
            fail("byte 0x%02x: win 0x%02x, sdl 0x%02x", c, (unsigned char)a[0], (unsigned char)b[0]);
    }
}

static void t_fullpath(void)
{
    static const char *paths[] = { "foo", "foo\\bar.txt", ".\\a\\..\\b", "..\\x", "..\\..\\..\\..\\..\\..\\..\\y",
        "\\abs\\p", "C:\\x\\.\\y\\..\\z", "C:\\..\\..", "a/b/c", "foo\\", "foo\\\\bar", "foo.", "foo. .", "foo .txt",
        "a.\\b", ".", "..", "nul", "NUL", "sub\\nul", "\\\\server\\share\\a\\..\\b", "\\\\server\\share\\..\\..",
        "Data\\Cars\\FM50\\car.VIV", "SaveData\\config.dat", "E:\\Games\\x.ini", "Q:rel\\a", "c:rel",
        "caf\xe9\\\xc0.txt" };
    int i;

    for (i = 0; i < (int)(sizeof(paths) / sizeof(paths[0])); i++) {
        char a[600], b[600], *fa = NULL, *fb = NULL;
        unsigned int ra, rb;

        sprintf(g_case, "GetFullPathNameA %s", paths[i]);
        memset(a, 0x5a, sizeof(a));
        memset(b, 0x5a, sizeof(b));
        clear_err();
        W(ra = GetFullPathNameA(paths[i], sizeof(a), a, &fa));
        rb = sdlf_GetFullPathNameA(paths[i], sizeof(b), b, &fb);
        same_u("length", ra, rb);
        if (ra != 0 && ra < sizeof(a)) {
            same_s("path", a, b);
            same_u("file part", fa ? (unsigned int)(fa - a) : 0xffffffffu, fb ? (unsigned int)(fb - b) : 0xffffffffu);
        }
        /* too small a buffer: the size it needs */
        ra = GetFullPathNameA(paths[i], 4, a, NULL);
        rb = sdlf_GetFullPathNameA(paths[i], 4, b, NULL);
        same_u("length with a small buffer", ra, rb);
    }
}

static void t_cwd_module(char **argv)
{
    char a[600], b[600];
    unsigned int ra, rb;

    strcpy(g_case, "GetCurrentDirectoryA");
    ra = GetCurrentDirectoryA(sizeof(a), a);
    rb = sdlf_GetCurrentDirectoryA(sizeof(b), b);
    same_u("length", ra, rb);
    same_s("folder", a, b);
    same_u("small buffer", GetCurrentDirectoryA(5, a), sdlf_GetCurrentDirectoryA(5, b));

    strcpy(g_case, "GetModuleFileNameA");
    sdlf_set_exe_path(argv[0]);
    clear_err();
    W(ra = GetModuleFileNameA(NULL, a, sizeof(a)));
    rb = sdlf_GetModuleFileNameA(NULL, b, sizeof(b));
    same_u("length", ra, rb);
    same_s("path", a, b);
    memset(a, 0x5a, sizeof(a));
    memset(b, 0x5a, sizeof(b));
    clear_err();
    W(ra = GetModuleFileNameA(NULL, a, 10));
    rb = sdlf_GetModuleFileNameA(NULL, b, 10);
    same_u("truncated length", ra, rb);
    same_err("truncated error");
    checks++;
    if (memcmp(a, b, 11) != 0)
        fail("truncated buffer differs");
}

static void put1(const char *name, const char *data)
{
    FILE *f = fopen(name, "wb");

    fputs(data, f);
    fclose(f);
}

static int is_dir(const char *p)
{
    unsigned int a = GetFileAttributesA(p);

    return a != 0xffffffffu && (a & 0x10) != 0;
}

static void t_attr_dirs(void)
{
    static const char *attr_paths[] = { "dir1", "dir1\\", "dir1\\f.txt", "dir1\\missing", "nodir\\f.txt", "dir1\\sub",
                                        "dir1\\sub\\", "dir1/f.txt", ".", "..", "nul" };
    static const char *mk[] = { "%s_new", "%s_new", "%s_new\\inner", "%s_none\\inner", "%s_slash\\", "%s_f.txt" };
    static const char *del[] = { "%s_f.txt", "%s_f.txt", "%s_new", "%s_none\\x", "%s_new\\inner\\x" };
    static const char *tp[] = { "dir1\\f.txt", "dir1\\missing", "dir1\\sub" };
    char pw[64], ps[64];
    int i, a, b;

    CreateDirectoryA("dir1", NULL);
    CreateDirectoryA("dir1\\sub", NULL);
    put1("dir1\\f.txt", "hello");
    for (i = 0; i < (int)(sizeof(attr_paths) / sizeof(attr_paths[0])); i++) {
        unsigned int x, y;

        sprintf(g_case, "GetFileAttributesA %s", attr_paths[i]);
        clear_err();
        W(x = GetFileAttributesA(attr_paths[i]));
        y = sdlf_GetFileAttributesA(attr_paths[i]);
        same_u("found", x != 0xffffffffu, y != 0xffffffffu);
        if (x == 0xffffffffu || y == 0xffffffffu)
            same_err("error");
        else
            same_u("folder bit", x & 0x10, y & 0x10);
    }
    /* CreateDirectoryA and DeleteFileA: each side its own names */
    for (i = 0; i < (int)(sizeof(mk) / sizeof(mk[0])); i++) {
        sprintf(pw, mk[i], "w");
        sprintf(ps, mk[i], "s");
        if (i == 5) {
            put1(pw, "x");
            put1(ps, "x");
        }
        sprintf(g_case, "CreateDirectoryA %s", mk[i]);
        clear_err();
        W(a = CreateDirectoryA(pw, NULL) != 0);
        b = sdlf_CreateDirectoryA(ps, NULL) != 0;
        same_u("ok", a, b);
        if (!a || !b)
            same_err("error");
        same_u("is a folder now", is_dir(pw), is_dir(ps));
    }
    for (i = 0; i < (int)(sizeof(del) / sizeof(del[0])); i++) {
        sprintf(pw, del[i], "w");
        sprintf(ps, del[i], "s");
        sprintf(g_case, "DeleteFileA %s", del[i]);
        clear_err();
        W(a = DeleteFileA(pw) != 0);
        b = sdlf_DeleteFileA(ps) != 0;
        same_u("ok", a, b);
        if (!a || !b)
            same_err("error");
    }
    RemoveDirectoryA("w_new\\inner");
    RemoveDirectoryA("s_new\\inner");
    RemoveDirectoryA("w_new");
    RemoveDirectoryA("s_new");
    RemoveDirectoryA("w_slash");
    RemoveDirectoryA("s_slash");
    /* the last-write time of seg103 (_lopen + GetFileTime) */
    for (i = 0; i < 3; i++) {
        unsigned int ws[2] = { 0x11111111, 0x22222222 }, ss[2] = { 0x11111111, 0x22222222 };
        HFILE h = _lopen(tp[i], 0);

        sprintf(g_case, "file write time %s", tp[i]);
        if (h != HFILE_ERROR) {
            GetFileTime((HANDLE)(intptr_t)h, NULL, NULL, (FILETIME *)ws);
            _lclose(h);
        }
        sdlf_file_write_time(tp[i], ss);
        same_u("low", ws[0], ss[0]);
        same_u("high", ws[1], ss[1]);
    }
}

/* every entry of a search, in order: names, folder bit, file sizes and write times; the errors */
static void t_find(void)
{
    static const char *files[] = { "a.txt", "B.TXT", "c.Viv", "d.viv", "noext", "two.dots.txt", ".hidden", "x", "xy",
        "xyz.t", "long_name_file.extension", "UPPER.Viv", "mixedCase.TxT", "space name.txt", "_under.txt",
        "9num.txt", "a.b.c.viv", "caf\xe9.txt", "\xc4rger.dat", "zz~.txt", "[br].txt", "e\x80uro.txt",
        "file.vivx" };
    static const char *dirs[] = { "subA", "subb", "sub.dir" };
    static const char *pats[] = { "*", "*.*", "*.viv", "*.VIV", "*.txt", "?.txt", "??.*", "x?", "x??", "*.", "a*",
        "*a*", "*.t?t", "*.tx", "*.txt*", "two.dots.*", "a.txt", "A.TXT", "nomatch*.zzz", "sub*", "*.v?v",
        "?????.*", "*.?", ".*", "c*.viv", "*.dir", "subA", "?", "??", "*?", "*.*.*", "a.*.viv", "*x*.*", "????",
        "*y", "x*.", "*.T", "fd\\*.*", "nodir\\*.*", "fd\\", "fd", "*.*" };
    const int npat = (int)(sizeof(pats) / sizeof(pats[0]));
    char p[300];
    int i, k;

    CreateDirectoryA("fd", NULL);
    for (i = 0; i < (int)(sizeof(files) / sizeof(files[0])); i++) {
        sprintf(p, "fd\\%s", files[i]);
        put1(p, files[i]);
    }
    for (i = 0; i < (int)(sizeof(dirs) / sizeof(dirs[0])); i++) {
        sprintf(p, "fd\\%s", dirs[i]);
        CreateDirectoryA(p, NULL);
    }
    for (k = 0; k < npat; k++) {
        WIN32_FIND_DATAA a;
        unsigned char b[0x140];
        HANDLE ha;
        void *hb;
        int n = 0, ra, rb;

        if (k < npat - 5)                       /* the last five as they are */
            sprintf(p, "fd\\%s", pats[k]);
        else
            strcpy(p, pats[k]);
        snprintf(g_case, sizeof(g_case), "find %.250s", p);
        clear_err();
        W(ha = FindFirstFileA(p, &a));
        hb = sdlf_FindFirstFileA(p, b);
        same_u("found", ha != INVALID_HANDLE_VALUE, hb != (void *)-1);
        if (ha == INVALID_HANDLE_VALUE || hb == (void *)-1) {
            same_err("error");
            if (ha != INVALID_HANDLE_VALUE)
                FindClose(ha);
            if (hb != (void *)-1)
                sdlf_FindClose(hb);
            continue;
        }
        for (;;) {
            char what[64];

            sprintf(what, "entry %d name", n);
            same_s(what, a.cFileName, (char *)b + 0x2c);
            sprintf(what, "entry %d folder bit", n);
            same_u(what, a.dwFileAttributes & 0x10, *(unsigned int *)b & 0x10);
            if (!(a.dwFileAttributes & 0x10)) {
                sprintf(what, "entry %d size", n);
                same_u(what, a.nFileSizeLow, *(unsigned int *)(b + 0x20));
                sprintf(what, "entry %d write time", n);
                same_u(what, a.ftLastWriteTime.dwLowDateTime, *(unsigned int *)(b + 0x14));
            }
            clear_err();
            W(ra = FindNextFileA(ha, &a) != 0);
            rb = sdlf_FindNextFileA(hb, b) != 0;
            n++;
            same_u("next", ra, rb);
            if (!ra || !rb) {
                same_err("end error");
                break;
            }
        }
        FindClose(ha);
        sdlf_FindClose(hb);
    }
}

/* T09: the Desktop folder, against the registry value seg134 reads in the original */
static void t_desktop(void)
{
    char a[0x104], b[0x104];
    DWORD len = sizeof(a);
    HKEY key;

    strcpy(g_case, "Desktop folder");
    memset(a, 0, sizeof(a));
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Shell Folders", 0,
                      KEY_READ, &key) == 0) {
        RegQueryValueExA(key, "Desktop", NULL, NULL, (unsigned char *)a, &len);
        RegCloseKey(key);
    }
    sdlf_desktop_dir(b, sizeof(b));
    same_s("path", a, b);
}

int main(int argc, char **argv)
{
    (void)argc;
    t_open_modes();
    t_mapping();
    t_special();
    t_random();
    t_charupper();
    t_fullpath();
    t_cwd_module(argv);
    t_attr_dirs();
    t_find();
    t_desktop();
    printf("sdl_file: %d checks, %d mismatches\n", checks, bad);
    return bad != 0;
}
