/* sdl_ini.c: the game's INI files without Win32 (spec R03 T06, D11): GetPrivateProfileIntA, GetPrivateProfileStringA,
   GetPrivateProfileSectionA and WritePrivateProfileStringA with the same results on the same files, checked against
   Windows by tools/test_sdl_ini.sh. Plain C (stdio), no SDL headers: also built into the test program.

   Semantics (those of Windows, as the test shows them):
   - the file is read whole at every call (no cache); a missing file reads as empty;
   - a name with no '\' or '/' is in the Windows folder (%WINDIR%), as Windows does; any other path is used as given
     (relative to the current folder);
   - lines end with LF or CR LF; blanks (space, tab) around section names, keys and values are dropped; a line
     whose first non-blank is ';' is a comment; "[name]" opens a section (the text after ']' is ignored); a key line
     is "key=value", or "key" alone (no value); lines before the first section belong to no section;
   - section and key names match without regard to case (ASCII); the first section and the first key that match are
     the ones read and written;
   - a value between matching quotes (" or ') loses them when read as a string, not in a section listing;
   - see the functions for the default, truncation and return values. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdl_plat.h"
#ifndef _WIN32
#include <strings.h>
#define strnicmp strncasecmp            /* POSIX (spec R10a T03) */
#endif

/* the hooks of the two calls the headless runtime replaces (src/headless/headless_game.c hl_slot_addr) */
unsigned int (__stdcall *sdlp_hook_ini_int)(const char *, const char *, int, const char *) =
    sdli_GetPrivateProfileIntA;
unsigned int (__stdcall *sdlp_hook_ini_str)(const char *, const char *, const char *, char *, unsigned int,
                                             const char *) = sdli_GetPrivateProfileStringA;

typedef struct {
    char *data;                 /* whole file, NUL-terminated */
    size_t size;
} IniFile;

/* ---- file ---- */

static int is_sep(char c)
{
    return c == '\\' || c == '/';
}

/* the path of an ini file name, as Windows resolves it */
static const char *resolve(const char *file, char *buf, size_t size)
{
    const char *p, *win;

    for (p = file; *p != 0; p++)
        if (is_sep(*p))
            return file;
    win = getenv("WINDIR");
    if (win == NULL)
        win = getenv("SystemRoot");
    if (win == NULL)
        return NULL;                            /* no Windows folder: nothing there */
    snprintf(buf, size, "%s\\%s", win, file);
    return buf;
}

/* fopen of an ini file: outside Windows on the path of the system (spec R10a T05, sdlf_path) */
#ifdef _WIN32
#define ini_fopen(name, mode)   fopen((name), (mode))
#else
static FILE *ini_fopen(const char *name, const char *mode)
{
    char *p = sdlf_path(name);
    FILE *f = fopen(p != NULL ? p : name, mode);

    sdlf_path_free(p);
    return f;
}
#endif

static int load(const char *file, IniFile *f)
{
    char path[1024];
    const char *name;
    FILE *fp;
    int n;

    f->data = NULL;
    f->size = 0;
    if (file == NULL || (name = resolve(file, path, sizeof(path))) == NULL || (fp = ini_fopen(name, "rb")) == NULL) {
        f->data = calloc(1, 1);
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (n < 0)
        n = 0;
    f->data = malloc((size_t)n + 1);
    if (f->data == NULL) {
        fclose(fp);
        f->data = calloc(1, 1);
        return 0;
    }
    f->size = fread(f->data, 1, (size_t)n, fp);
    f->data[f->size] = 0;
    fclose(fp);
    return 1;
}

static int save(const char *file, const char *data, size_t size)
{
    char path[1024];
    const char *name = resolve(file, path, sizeof(path));
    FILE *fp;
    int ok;

    if (name == NULL || (fp = ini_fopen(name, "wb")) == NULL)
        return 0;
    ok = fwrite(data, 1, size, fp) == size;
    return fclose(fp) == 0 && ok;
}

/* ---- lines ---- */

typedef struct {
    const char *line, *end;     /* the line without its line end; next = after the line end */
    const char *next;
    int kind;                   /* 0 blank, 1 comment, 2 section, 3 key */
    const char *name, *name_end;        /* section or key name, trimmed */
    const char *val, *val_end;          /* key value, trimmed (NULL: no '=') */
    const char *eq;                     /* the '=' */
} Line;

static int blank(char c)
{
    return c == ' ' || c == '\t';
}

static void trim(const char **b, const char **e)
{
    while (*b < *e && blank(**b))
        (*b)++;
    while (*e > *b && blank((*e)[-1]))
        (*e)--;
}

/* the line at p (p < data end); 0 at the end of the data */
static int next_line(const char *p, const char *end, Line *l)
{
    const char *s, *q;

    if (p >= end)
        return 0;
    l->line = p;
    q = memchr(p, '\n', (size_t)(end - p));
    l->next = q != NULL ? q + 1 : end;
    l->end = q != NULL ? q : end;
    if (l->end > p && l->end[-1] == '\r')
        l->end--;
    l->name = l->name_end = l->val = l->val_end = l->eq = NULL;
    for (s = p; s < l->end && blank(*s); s++)
        ;
    if (s == l->end) {
        l->kind = 0;
    } else if (*s == ';') {
        l->kind = 1;
    } else if (*s == '[') {
        const char *b = s + 1, *e = l->end;

        q = memchr(b, ']', (size_t)(e - b));
        if (q != NULL)
            e = q;
        trim(&b, &e);
        l->kind = 2;
        l->name = b;
        l->name_end = e;
    } else {
        const char *b = s, *e = l->end;

        q = memchr(b, '=', (size_t)(e - b));
        l->kind = 3;
        if (q != NULL) {
            l->eq = q;
            l->val = q + 1;
            l->val_end = l->end;
            trim(&l->val, &l->val_end);
            e = q;
        }
        trim(&b, &e);
        l->name = b;
        l->name_end = e;
    }
    return 1;
}

/* the name argument, trimmed as the names in the file */
static void trimmed(const char *s, const char **b, const char **e)
{
    *b = s;
    *e = s + strlen(s);
    trim(b, e);
}

static int name_is_t(const Line *l, const char *name)
{
    const char *b, *e;

    trimmed(name, &b, &e);
    if (l->name_end - l->name != e - b)
        return 0;
    return strnicmp(l->name, b, (size_t)(e - b)) == 0;
}

/* first line of the section's body (after its header) in data, or NULL */
static const char *find_section(const IniFile *f, const char *section, const char **header)
{
    const char *p = f->data, *end = f->data + f->size;
    Line l;

    while (next_line(p, end, &l)) {
        p = l.next;
        if (l.kind == 2 && name_is_t(&l, section)) {
            if (header != NULL)
                *header = l.line;
            return p;
        }
    }
    return NULL;
}

/* the key's line in the section body starting at p, or 0 */
static int find_key(const IniFile *f, const char *p, const char *key, Line *out)
{
    const char *end = f->data + f->size;
    Line l;

    while (next_line(p, end, &l)) {
        p = l.next;
        if (l.kind == 2)
            return 0;
        if (l.kind == 3 && l.val != NULL && name_is_t(&l, key)) {     /* a name with no '=' is not a key */
            *out = l;
            return 1;
        }
    }
    return 0;
}

/* ---- reads ---- */

/* a list of NUL-terminated names (sections, keys, "key=value" entries), built whole, then put into the caller's
   buffer as Windows does: it fits when its length (names and their NULs) + 2 <= size, and gets the list's final NUL;
   otherwise the first size - 2 bytes of it, two NULs, and size - 2 is returned. An empty list is one NUL. */
typedef struct {
    char *d;
    unsigned int n, cap;
} List;

static void list_init(List *li)
{
    li->d = NULL;
    li->n = li->cap = 0;
}

static void list_add(List *li, const char *s, const char *e)
{
    unsigned int k = (unsigned int)(e - s);

    if (li->n + k + 1 > li->cap) {
        unsigned int c = (li->n + k + 1) * 2 + 64;
        char *d = realloc(li->d, c);

        if (d == NULL)
            return;
        li->d = d;
        li->cap = c;
    }
    memcpy(li->d + li->n, s, k);
    li->n += k;
    li->d[li->n++] = 0;
}

static unsigned int list_end(List *li, char *buf, unsigned int size)
{
    unsigned int r;

    if (li->n == 0 || size < 2) {
        buf[0] = 0;
        r = 0;
    } else if (li->n + 2 <= size) {
        memcpy(buf, li->d, li->n);
        buf[li->n] = 0;
        r = li->n;
    } else {
        memcpy(buf, li->d, size - 2);
        buf[size - 2] = 0;
        buf[size - 1] = 0;
        r = size - 2;
    }
    free(li->d);
    return r;
}

static unsigned int copy_str(char *buf, unsigned int size, const char *s, const char *e)
{
    unsigned int k = (unsigned int)(e - s);

    if (size == 0)
        return 0;
    if (k > size - 1)
        k = size - 1;
    memcpy(buf, s, k);
    buf[k] = 0;
    return k;
}

unsigned int __stdcall sdli_GetPrivateProfileStringA(const char *section, const char *key, const char *def,
                                                      char *buf, unsigned int size, const char *file)
{
    IniFile f;
    const char *p, *end;
    unsigned int r;
    Line l;

    if (buf == NULL || size == 0)
        return 0;
    load(file, &f);
    end = f.data + f.size;
    if (section == NULL && f.size != 0) {      /* the names of the sections (none in a missing file: the default) */
        List li;

        list_init(&li);
        for (p = f.data; next_line(p, end, &l); p = l.next)
            if (l.kind == 2)
                list_add(&li, l.name, l.name_end);
        r = list_end(&li, buf, size);
    } else if (key == NULL && (p = find_section(&f, section, NULL)) != NULL) {     /* the keys of the section */
        List li;

        list_init(&li);
        for (; next_line(p, end, &l) && l.kind != 2; p = l.next)
            if (l.kind == 3 && l.val != NULL)   /* a name with no '=' is not a key */
                list_add(&li, l.name, l.name_end);
        r = list_end(&li, buf, size);
    } else {
        p = key != NULL ? find_section(&f, section, NULL) : NULL;
        if (p != NULL && find_key(&f, p, key, &l) && l.val != NULL) {
            const char *b = l.val, *e = l.val_end;

            if (e - b >= 2 && (*b == '"' || *b == '\'') && e[-1] == *b) {
                b++;
                e--;
            }
            r = copy_str(buf, size, b, e);
        } else {
            const char *b = def != NULL ? def : "", *e = b + strlen(b);

            while (e > b && e[-1] == ' ')       /* trailing blanks of the default go */
                e--;
            r = copy_str(buf, size, b, e);
        }
    }
    free(f.data);
    return r;
}

unsigned int __stdcall sdli_GetPrivateProfileIntA(const char *section, const char *key, int def, const char *file)
{
    char buf[32], *p;
    unsigned int v = 0;
    int neg = 0, base = 10, d;

    if (sdli_GetPrivateProfileStringA(section, key, "", buf, sizeof(buf), file) == 0)
        return (unsigned int)def;
    /* as RtlCharToInteger with base 0: blanks, sign, then 0x (hex), 0o (octal), 0b (binary) or decimal */
    for (p = buf; *p == ' ' || *p == '\t'; p++)
        ;
    if (*p == '-' || *p == '+')
        neg = *p++ == '-';
    if (p[0] == '0' && p[1] == 'x')             /* lower case only */
        base = 16, p += 2;
    else if (p[0] == '0' && p[1] == 'o')
        base = 8, p += 2;
    else if (p[0] == '0' && p[1] == 'b')
        base = 2, p += 2;
    for (;; p++) {
        if (*p >= '0' && *p <= '9')
            d = *p - '0';
        else if (*p >= 'a' && *p <= 'f')
            d = *p - 'a' + 10;
        else if (*p >= 'A' && *p <= 'F')
            d = *p - 'A' + 10;
        else
            break;
        if (d >= base)
            break;
        v = v * (unsigned int)base + (unsigned int)d;
    }
    return (unsigned int)(neg ? 0 - v : v);
}

unsigned int __stdcall sdli_GetPrivateProfileSectionA(const char *section, char *buf, unsigned int size,
                                                       const char *file)
{
    IniFile f;
    const char *p, *end;
    List li;
    unsigned int r;
    Line l;

    if (buf == NULL || size == 0)
        return 0;
    list_init(&li);
    load(file, &f);
    end = f.data + f.size;
    p = section != NULL ? find_section(&f, section, NULL) : NULL;
    for (; p != NULL && next_line(p, end, &l) && l.kind != 2; p = l.next) {
        char tmp[1024];
        size_t k;

        if (l.kind != 3)
            continue;
        k = (size_t)(l.name_end - l.name);
        if (k > sizeof(tmp) - 2)
            k = sizeof(tmp) - 2;
        memcpy(tmp, l.name, k);
        if (l.val != NULL) {
            size_t v = (size_t)(l.val_end - l.val);

            tmp[k++] = '=';
            if (v > sizeof(tmp) - 1 - k)
                v = sizeof(tmp) - 1 - k;
            memcpy(tmp + k, l.val, v);
            k += v;
        }
        list_add(&li, tmp, tmp + k);
    }
    r = list_end(&li, buf, size);
    free(f.data);
    return r;
}

/* ---- write ---- */

typedef struct {
    char *d;
    size_t n, cap;
} Buf;

static void put(Buf *b, const char *s, size_t k)
{
    if (b->n + k + 1 > b->cap) {
        size_t c = (b->n + k + 1) * 2;
        char *d = realloc(b->d, c);

        if (d == NULL)
            return;
        b->d = d;
        b->cap = c;
    }
    memcpy(b->d + b->n, s, k);
    b->n += k;
}

static void puts_(Buf *b, const char *s)
{
    put(b, s, strlen(s));
}

static void put_entry(Buf *b, const char *key, const char *val)
{
    const char *kb, *ke;

    trimmed(key, &kb, &ke);
    put(b, kb, (size_t)(ke - kb));
    puts_(b, "=");
    puts_(b, val);
    puts_(b, "\r\n");
}

int __stdcall sdli_WritePrivateProfileStringA(const char *section, const char *key, const char *val,
                                              const char *file)
{
    IniFile f;
    Buf b = { NULL, 0, 0 };
    const char *body, *header, *end, *p, *last;
    int ok;
    Line l;

    if (section == NULL)
        return file == NULL;                    /* (NULL, NULL, NULL, file): flush; nothing is cached here */
    if (file == NULL)
        return 0;
    load(file, &f);
    if (f.size != 0 && f.data[f.size - 1] != '\n') {
        /* Windows ends the file with a line end before it changes anything */
        char *d = realloc(f.data, f.size + 3);

        if (d != NULL) {
            f.data = d;
            memcpy(f.data + f.size, "\r\n", 3);
            f.size += 2;
        }
    }
    end = f.data + f.size;
    body = find_section(&f, section, &header);
    if (body == NULL) {
        if (key == NULL || val == NULL) {       /* nothing to delete */
            free(f.data);
            return 1;
        }
        put(&b, f.data, f.size);
        puts_(&b, "[");
        {
            const char *sb, *se;

            trimmed(section, &sb, &se);
            put(&b, sb, (size_t)(se - sb));
        }
        puts_(&b, "]\r\n");
        put_entry(&b, key, val);
    } else if (key == NULL) {                   /* delete the section, header and body */
        put(&b, f.data, (size_t)(header - f.data));
        for (p = body; next_line(p, end, &l) && l.kind != 2; p = l.next)
            ;
        put(&b, p, (size_t)(end - p));
    } else if (find_key(&f, body, key, &l)) {
        if (val == NULL) {                      /* delete the line */
            put(&b, f.data, (size_t)(l.line - f.data));
            put(&b, l.next, (size_t)(end - l.next));
        } else {                                /* the new value right after the '=', up to the old one's end */
            put(&b, f.data, (size_t)(l.eq + 1 - f.data));
            puts_(&b, val);
            put(&b, l.val_end, (size_t)(end - l.val_end));
        }
    } else if (val == NULL) {
        free(f.data);
        return 1;
    } else {
        /* a new key: after the last key of the section (comments and blank lines after it stay after it) */
        last = body;
        for (p = body; next_line(p, end, &l) && l.kind != 2; p = l.next)
            if (l.kind == 3 && l.val != NULL)
                last = l.next;
        put(&b, f.data, (size_t)(last - f.data));
        put_entry(&b, key, val);
        put(&b, last, (size_t)(end - last));
    }
    ok = save(file, b.d != NULL ? b.d : "", b.n);
    free(b.d);
    free(f.data);
    return ok;
}
