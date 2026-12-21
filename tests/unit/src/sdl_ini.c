/* Differential test of src/platform/sdl_ini.c (spec R03 T06): the same reads and writes through Windows
   (GetPrivateProfile*, WritePrivateProfileStringA) and through sdl_ini.c, on copies of the same files; return values,
   buffers and the files written must be equal. Run by tools/test_sdl_ini.sh, in build/unit/sdl_ini/work.
   usage: sdl_ini_test.exe [game ini files to read all keys of ...] */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned int __stdcall sdli_GetPrivateProfileStringA(const char *, const char *, const char *, char *, unsigned int,
                                                      const char *);
unsigned int __stdcall sdli_GetPrivateProfileIntA(const char *, const char *, int, const char *);
unsigned int __stdcall sdli_GetPrivateProfileSectionA(const char *, char *, unsigned int, const char *);
int __stdcall sdli_WritePrivateProfileStringA(const char *, const char *, const char *, const char *);

static int checks, bad;

static void show(const char *tag, const char *b, unsigned int n)
{
    unsigned int i;

    printf("      %s [", tag);
    for (i = 0; i < n; i++) {
        if (b[i] == '\r')
            printf("\\r");
        else if (b[i] == '\n')
            printf("\\n");
        else
            putchar(b[i] == 0 ? '|' : b[i]);
    }
    printf("]\n");
}

static void fail(const char *what)
{
    bad++;
    if (bad <= 60)
        printf("MISMATCH %s\n", what);
}

static const char *q(const char *s)
{
    return s == NULL ? "NULL" : s;
}

/* a writable copy of a string, for the Windows side: with an empty key its GetPrivateProfileStringA writes a NUL at
   the key (seen in RtlUnicodeStringToAnsiString), and a string literal is read-only in a GNU build (spec R08c T09; in
   Open Watcom's the literals were writable). Four slots, reused in turn */
static char *wr(const char *s)
{
    static char slot[4][2048];
    static int n;

    if (s == NULL)
        return NULL;
    n = (n + 1) % 4;
    return strncpy(slot[n], s, sizeof(slot[n]) - 1);
}

/* string read: return value and the buffer up to the return value + 2 (the NULs) */
static void t_str(const char *file, const char *sec, const char *key, const char *def, unsigned int size)
{
    char a[2048], b[2048], what[512];
    unsigned int ra, rb, n;

    memset(a, 0x5a, sizeof(a));
    memset(b, 0x5a, sizeof(b));
    ra = GetPrivateProfileStringA(wr(sec), wr(key), wr(def), a, size, file);
    rb = sdli_GetPrivateProfileStringA(sec, key, def, b, size, file);
    checks++;
    n = ra + 2 < size ? ra + 2 : size;
    if (ra != rb || memcmp(a, b, n) != 0) {
        snprintf(what, sizeof(what), "string %s [%s] %s def=%s size=%u: win %u, sdl %u", file, q(sec), q(key),
                 q(def), size, ra, rb);
        fail(what);
        if (bad <= 60) {
            show("win", a, n);
            show("sdl", b, n);
        }
    }
}

static void t_int(const char *file, const char *sec, const char *key, int def)
{
    unsigned int ra = GetPrivateProfileIntA(wr(sec), wr(key), def, file);
    unsigned int rb = sdli_GetPrivateProfileIntA(sec, key, def, file);
    char what[512];

    checks++;
    if (ra != rb) {
        snprintf(what, sizeof(what), "int %s [%s] %s def=%d: win %d, sdl %d", file, q(sec), q(key), def, (int)ra,
                 (int)rb);
        fail(what);
    }
}

static void t_sec(const char *file, const char *sec, unsigned int size)
{
    char a[8192], b[8192], what[512];
    unsigned int ra, rb, n;

    memset(a, 0x5a, sizeof(a));
    memset(b, 0x5a, sizeof(b));
    ra = GetPrivateProfileSectionA(wr(sec), a, size, file);
    rb = sdli_GetPrivateProfileSectionA(sec, b, size, file);
    checks++;
    n = ra + 2 < size ? ra + 2 : size;
    if (ra != rb || memcmp(a, b, n) != 0) {
        snprintf(what, sizeof(what), "section %s [%s] size=%u: win %u, sdl %u", file, q(sec), size, ra, rb);
        fail(what);
        if (bad <= 60) {
            show("win", a, n);
            show("sdl", b, n);
        }
    }
}

static char *read_all(const char *path, int *n)
{
    FILE *f = fopen(path, "rb");
    char *d;

    *n = -1;
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    d = malloc(*n + 1);
    fread(d, 1, *n, f);
    fclose(f);
    return d;
}

static void write_file(const char *path, const char *s)
{
    FILE *f = fopen(path, "wb");

    fputs(s, f);
    fclose(f);
}

/* the same write on win.ini-copy a (Windows) and b (sdl_ini.c); the files must stay equal */
static void t_write(const char *fa, const char *fb, const char *sec, const char *key, const char *val)
{
    int ra = WritePrivateProfileStringA(wr(sec), wr(key), wr(val), fa) != 0;
    int rb = sdli_WritePrivateProfileStringA(sec, key, val, fb) != 0;
    int na, nb;
    char *a, *b, what[512];

    WritePrivateProfileStringA(NULL, NULL, NULL, fa);           /* flush Windows' cache */
    a = read_all(fa, &na);
    b = read_all(fb, &nb);
    checks++;
    if (ra != rb || na != nb || (na > 0 && memcmp(a, b, na) != 0)) {
        snprintf(what, sizeof(what), "write [%s] %s=%s: win %d (%d bytes), sdl %d (%d bytes)", q(sec), q(key),
                 q(val), ra, na, rb, nb);
        fail(what);
        if (bad <= 60) {
            if (a != NULL)
                show("win", a, na);
            if (b != NULL)
                show("sdl", b, nb);
        }
    }
    free(a);
    free(b);
}

static const char EDGE[] =
    "; comment at the top\r\n"
    "top=before any section\r\n"
    "[Sect]\r\n"
    "key1=value1\r\n"
    "  Key2  =   spaced value   \r\n"
    "quoted=\"  in quotes  \"\r\n"
    "squote='single'\r\n"
    "mismatch=\"abc'\r\n"
    "onlyquote=\"\r\n"
    "empty=\r\n"
    "noeq\r\n"
    "dup=first\r\n"
    "dup=second\r\n"
    "semi=a;b ;c\r\n"
    "eq=a=b\r\n"
    "tab\t=\ttabbed\t\r\n"
    " ;indented comment=1\r\n"
    "\r\n"
    "[sect]\r\n"
    "dup=other section\r\n"
    "[ Spaced Section ]\r\n"
    "x=1\r\n"
    "[NoClose\r\n"
    "y=2\r\n"
    "[after]extra\r\n"
    "z=3\r\n"
    "num1=42\r\n"
    "num2=  -17\r\n"
    "num3=+8\r\n"
    "num4=0x10\r\n"
    "num5=12abc\r\n"
    "num6=abc\r\n"
    "num7=\r\n"
    "num8=99999999999\r\n"
    "num9= 5 6\r\n"
    "num10=\"12\"\r\n"
    "num11=010\r\n"
    "num12=0b101\r\n"
    "num13=0o17\r\n"
    "num14=0X1f\r\n"
    "num15=-0x10\r\n"
    "num16=0x\r\n"
    "[Empty]\r\n"
    "\r\n"
    "[last]\n"
    "lf=only lf\n"
    "k=v";

static const char *SECS[] = { "Sect", "sect", "SECT", " Sect ", "Spaced Section", " Spaced Section ", "NoClose",
                               "NoClose\r", "after", "Empty", "last", "missing", "", NULL };
static const char *KEYS[] = { "key1", "KEY1", "Key2", " key2 ", "quoted", "squote", "mismatch", "onlyquote", "empty",
                              "noeq", "dup", "semi", "eq", "tab", ";indented comment", "top", "x", "y", "z", "lf",
                              "k", "num1", "missing", "", NULL };
static const char *NUMS[] = { "num1", "num2", "num3", "num4", "num5", "num6", "num7", "num8", "num9", "num10", "num11", "num12", "num13", "num14", "num15", "num16",
                              "missing", "x", NULL };

static void edge_reads(const char *file)
{
    static const unsigned int sizes[] = { 1, 2, 3, 4, 6, 9, 256 };
    const char *defs[] = { NULL, "", "dflt", "dflt   ", "  dflt", "\"q\"", NULL };
    int i, j, k, d;

    for (i = 0; SECS[i] != NULL; i++)
        for (j = 0; KEYS[j] != NULL; j++)
            for (k = 0; k < 7; k++)
                t_str(file, SECS[i], KEYS[j], "dflt", sizes[k]);
    for (d = 0; d < 6; d++)
        for (k = 0; k < 7; k++) {
            t_str(file, "Sect", "missing", defs[d], sizes[k]);
            t_str(file, "missing", "x", defs[d], sizes[k]);
        }
    for (k = 0; k < 7; k++) {
        t_str(file, NULL, NULL, "dflt", sizes[k]);
        t_str(file, NULL, "key1", "dflt", sizes[k]);
        for (i = 0; SECS[i] != NULL; i++)
            t_str(file, SECS[i], NULL, "dflt", sizes[k]);
    }
    for (i = 0; SECS[i] != NULL; i++) {
        for (j = 0; NUMS[j] != NULL; j++) {
            t_int(file, SECS[i], NUMS[j], 77);
            t_int(file, SECS[i], NUMS[j], -3);
        }
        for (k = 0; k < 7; k++)
            t_sec(file, SECS[i], sizes[k]);
        t_sec(file, SECS[i], 4096);
    }
}

/* every key of every section of a real file, as Windows lists them */
static void all_keys(const char *file)
{
    char secs[16384], keys[16384], *s, *k;

    GetPrivateProfileStringA(NULL, NULL, "", secs, sizeof(secs), file);
    t_str(file, NULL, NULL, "", sizeof(secs) > 2048 ? 2048 : sizeof(secs));
    for (s = secs; *s != 0; s += strlen(s) + 1) {
        GetPrivateProfileStringA(s, NULL, "", keys, sizeof(keys), file);
        t_str(file, s, NULL, "", 2048);
        t_sec(file, s, 8192);
        for (k = keys; *k != 0; k += strlen(k) + 1) {
            t_str(file, s, k, "dflt", 256);
            t_str(file, s, k, "dflt", 8);
            t_int(file, s, k, 12345);
        }
    }
}

static void writes(void)
{
    char a[MAX_PATH], b[MAX_PATH];

    GetFullPathNameA("w_a.ini", sizeof(a), a, NULL);
    GetFullPathNameA("w_b.ini", sizeof(b), b, NULL);
    write_file(a, EDGE);
    write_file(b, EDGE);
    t_write(a, b, "Sect", "key1", "new value");
    t_write(a, b, "SECT", "KEY2", "replaced");
    t_write(a, b, "Sect", "brandnew", "nv");
    t_write(a, b, "Empty", "first", "1");
    t_write(a, b, "last", "added", "after no newline");
    t_write(a, b, "NewSec", "a", "b");
    t_write(a, b, " Spaced New ", " k2 ", "  v  ");
    t_write(a, b, "Sect", "dup", "changed");
    t_write(a, b, "Sect", "noeq", "now");
    t_write(a, b, "Sect", "key1", NULL);
    t_write(a, b, "Sect", "missing", NULL);
    t_write(a, b, "missing", "x", NULL);
    t_write(a, b, "after", NULL, NULL);
    t_write(a, b, "missing", NULL, NULL);
    t_write(a, b, "track glows", "glow0", "[255,255,255,255], 0, 0, 0, 1.00, (0, 0), T0");
    t_write(a, b, "track glows", "glow1", "[1,2,3,4], 1, 2, 3, 0.50, (1, 1), T1");
    t_write(a, b, "track glows", "glow0", "[9,9,9,9], 0, 0, 0, 1.00, (0, 0), T0");
    t_write(a, b, "Sect", "", "emptykey");
    /* a file that does not exist yet */
    GetFullPathNameA("w_new_a.ini", sizeof(a), a, NULL);
    GetFullPathNameA("w_new_b.ini", sizeof(b), b, NULL);
    DeleteFileA(a);
    DeleteFileA(b);
    t_write(a, b, "track glows", "glow0", "v0");
    t_write(a, b, "track glows", "glow1", "v1");
    t_write(a, b, "other", "k", "v");
    /* LF-only file, no newline at its end */
    GetFullPathNameA("w_lf_a.ini", sizeof(a), a, NULL);
    GetFullPathNameA("w_lf_b.ini", sizeof(b), b, NULL);
    write_file(a, "[s]\nk=v\n[t]\nx=1");
    write_file(b, "[s]\nk=v\n[t]\nx=1");
    t_write(a, b, "s", "k2", "v2");
    t_write(a, b, "t", "y", "2");
    t_write(a, b, "s", "k", "w");
}

int main(int argc, char **argv)
{
    char full[MAX_PATH];
    int i;

    write_file("edge.ini", EDGE);
    GetFullPathNameA("edge.ini", sizeof(full), full, NULL);
    edge_reads(full);
    /* a relative path with a folder (as the tracks' Tr.ini), and a bare name (the Windows folder) */
    CreateDirectoryA("sub", NULL);
    write_file("sub\\rel.ini", EDGE);
    t_str("sub\\rel.ini", "Sect", "key1", "dflt", 256);
    t_str("sub/rel.ini", "Sect", "key1", "dflt", 256);
    t_str(".\\edge.ini", "Sect", "key1", "dflt", 256);
    t_str("edge.ini", "Sect", "key1", "dflt", 256);         /* bare: looked for in the Windows folder */
    t_str("nfs4_no_such_file.ini", "Sect", "key1", "dflt", 256);
    t_int("sub\\rel.ini", "after", "num2", 5);
    /* a missing file */
    t_str("sub\\missing.ini", "Sect", "key1", "dflt", 256);
    t_sec("sub\\missing.ini", "Sect", 256);
    t_str("sub\\missing.ini", NULL, NULL, "dflt", 256);
    writes();
    for (i = 1; i < argc; i++) {
        GetFullPathNameA(argv[i], sizeof(full), full, NULL);
        all_keys(full);
    }
    printf("sdl_ini: %d checks, %d mismatches\n", checks, bad);
    return bad != 0;
}
