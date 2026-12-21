/* sdl_file.c: the files of the SDL build (spec R03 T07, D3), in place of the Win32 calls of seg380's fio layer
   (CreateFileA, ReadFile, WriteFile, SetFilePointer, SetEndOfFile, GetFileSize, CloseHandle, CreateFileMappingA,
   MapViewOfFile, UnmapViewOfFile), on SDL_IOStream. Each function has the shape of the call it replaces, so the game
   code keeps its structure (macros FILE_*_IAT of src/include/platform/plat_sys.h). Compiled with the SDL headers (-ei -zp4,
   as sdl_plat.c). The last error goes to the calling thread's (sdlt_set_last_error, the GetLastError of the SDL
   build), with the Win32 codes.

   Semantics (those of the Win32 calls, as the game uses them):
   - a handle is a pointer to our object, a file or a mapping; (void *)-1 is the failure of sdlf_CreateFileA, as
     INVALID_HANDLE_VALUE;
   - open: access bit 31 read, bit 30 write; disposition 1 create new (fails if it exists), 2 create always
     (truncates; ERROR_ALREADY_EXISTS when it existed, the call still succeeds), 3 open existing, 4 open always,
     5 truncate existing. Share modes and the flags (no buffering, sequential, write-through) are not used: SDL opens
     a file being written without sharing, a file only read sharing reads, which is what the game asks for (the aio
     opens read/write without sharing, the archive cache read-only sharing reads). A folder is not a file (fails
     with ERROR_ACCESS_DENIED, as CreateFileA without FILE_FLAG_BACKUP_SEMANTICS);
   - read at or past the end reads 0 bytes and succeeds; the position may go past the end (SetFilePointer), and a
     write there fills the gap with zeros; SetEndOfFile cuts or extends the file at the current position;
   - mapping: there is no memory mapping in SDL, so MapViewOfFile reads the whole file into memory and
     UnmapViewOfFile writes it back if the view was writable (the game maps archives read-only); an empty file
     cannot be mapped (CreateFileMappingA fails, as on Windows);
   - a file named "nul" (any case, no extension: what Windows 11 accepts) in an existing folder is the null device:
     size 0, reads give 0 bytes and succeed, writes are swallowed (with write access), any position can be set, it
     cannot be mapped (ERROR_BAD_EXE_FORMAT). The game opens "nul" to reset its car loader (car3d_reset_load_state);
   - errors as Windows gives them: a missing file ERROR_FILE_NOT_FOUND, a missing folder or a name ending in a
     separator ERROR_PATH_NOT_FOUND, TRUNCATE_EXISTING without write access ERROR_INVALID_PARAMETER;
   - paths are the game's ANSI strings; SDL takes UTF-8: they are converted from and to Windows-1252 (the ANSI code
     page of a western Windows; a character it does not have becomes '?').

   Folders, searches and paths (T08; the Win32 calls of seg380, seg232, seg066, seg103, seg134 and seg179):
   - attributes: SDL tells a folder (FILE_ATTRIBUTE_DIRECTORY) from a file (FILE_ATTRIBUTE_ARCHIVE); the other bits
     (read-only, hidden...) are not known; the game only tests the folder bit;
   - FindFirstFileA/FindNextFileA: the folder is read whole at FindFirstFileA (SDL_EnumerateDirectory), the names
     are matched with the DOS wildcards of Windows (* ?, and "*.*" or "*." as Windows reads them; without regard to
     case; not the 8.3 short names) and given in the order of NTFS (upper-cased names, by code point), "." and ".."
     first in a folder that is not a drive root, as Windows gives them. WIN32_FIND_DATAA gets the attributes, the
     size, the times and the name;
   - CreateDirectoryA needs the parent folder (ERROR_PATH_NOT_FOUND) and fails on an existing path
     (ERROR_ALREADY_EXISTS); DeleteFileA does not remove folders (ERROR_ACCESS_DENIED);
   - the current folder is read (SDL_GetCurrentDirectory, without the final separator, as Windows) but not set:
     SetCurrentDirectoryA has no caller in the game (spec R03 T02) and fails, logged;
   - GetFullPathNameA: the path joined to the current folder and normalized ("." and "..", '/' as '\'), as
     Windows; "nul" gives "\\.\nul". CharUpperA: Windows-1252, as Windows does it;
   - GetDiskFreeSpaceA: fixed, 8 sectors of 512 bytes per cluster and 0x7ffff free clusters (2 GB; the game
     multiplies them in 32 bits);
   - GetModuleFileNameA: SDL_GetBasePath() and the name of the exe from argv[0] (sdlf_set_exe_path);
   - file times: FILETIME (100 ns since 1601) from SDL's times. */
#include <string.h>
#include <SDL3/SDL.h>
#include "sdl_plat.h"

#define MAGIC_FILE      0x454c4946u     /* "FILE" */
#define MAGIC_MAP       0x2050414du     /* "MAP " */
#define BAD_HANDLE      ((void *)-1)

/* Win32 error codes */
#define E_FILE_NOT_FOUND    2
#define E_ACCESS_DENIED     5
#define E_NOT_ENOUGH_MEMORY 8
#define E_INVALID_HANDLE    6
#define E_WRITE_FAULT       29
#define E_READ_FAULT        30
#define E_FILE_EXISTS       80
#define E_NEGATIVE_SEEK     131
#define E_ALREADY_EXISTS    183
#define E_FILE_INVALID      1006

typedef struct SdlFile {
    unsigned int magic;
    SDL_IOStream *io;
    char *path;                 /* UTF-8, for SetEndOfFile's reopen */
    int read, write;
    int null_dev;               /* the "nul" device */
    int maps;                   /* mappings of it: as on Windows they keep it open after CloseHandle */
    int closed;                 /* CloseHandle came while mapped: closed with the last mapping */
} SdlFile;

typedef struct SdlMap {
    unsigned int magic;
    SdlFile *f;
    unsigned char *base;        /* the view (NULL until MapViewOfFile, and after UnmapViewOfFile) */
    unsigned int size;
    int write;
    int closed;                 /* CloseHandle came while viewed: freed by UnmapViewOfFile */
    struct SdlMap *next;        /* every mapping (R03 review 1): the views by base for UnmapViewOfFile */
} SdlMap;

static SDL_SpinLock g_maps_lock;
static SdlMap *g_maps;

/* the hook of the call the headless runtime replaces (src/headless/headless_game.c hl_slot_addr: NFS4H_TRACEFILES) */
void *(__stdcall *sdlf_hook_open)(const char *, unsigned int, unsigned int, void *, unsigned int, unsigned int,
                                  void *) = sdlf_CreateFileA;

static SdlFile *as_file(void *h)
{
    SdlFile *f = h;

    if (f == NULL || f == BAD_HANDLE || (uintptr_t)f < 0x10000 || f->magic != MAGIC_FILE || f->closed)
        return NULL;
    return f;
}

static SdlMap *as_map(void *h)
{
    SdlMap *m = h;

    if (m == NULL || m == BAD_HANDLE || (uintptr_t)m < 0x10000 || m->magic != MAGIC_MAP)
        return NULL;
    return m;
}

static void set_err(unsigned int e)
{
    sdlt_set_last_error(e);
}

/* ---- ANSI (Windows-1252) and UTF-8 ---- */

/* the code points of 0x80-0x9f in Windows-1252 (0 = not defined: kept as the C1 control) */
static const unsigned short cp1252_80[32] = {
    0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
    0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e,
    0x0178
};

static unsigned int ansi_to_cp(unsigned char c)
{
    if (c >= 0x80 && c < 0xa0 && cp1252_80[c - 0x80] != 0)
        return cp1252_80[c - 0x80];
    return c;
}

/* a code point in Windows-1252, '?' when it has none */
static unsigned char cp_to_ansi(unsigned int cp)
{
    int i;

    if (cp < 0x80 || (cp >= 0xa0 && cp < 0x100))
        return (unsigned char)cp;
    for (i = 0; i < 32; i++) {
        if (cp1252_80[i] == cp)
            return (unsigned char)(0x80 + i);
    }
    if (cp >= 0x80 && cp < 0xa0)
        return (unsigned char)cp;
    return '?';
}

/* next code point of a UTF-8 string (a bad byte is taken as Latin-1) */
static unsigned int utf8_next(const unsigned char **pp)
{
    const unsigned char *p = *pp;
    unsigned int c = *p++;

    if (c >= 0xc0 && c < 0xe0 && (p[0] & 0xc0) == 0x80) {
        c = ((c & 0x1f) << 6) | (p[0] & 0x3f);
        p += 1;
    } else if (c >= 0xe0 && c < 0xf0 && (p[0] & 0xc0) == 0x80 && (p[1] & 0xc0) == 0x80) {
        c = ((c & 0x0f) << 12) | ((p[0] & 0x3f) << 6) | (p[1] & 0x3f);
        p += 2;
    } else if (c >= 0xf0 && c < 0xf8 && (p[0] & 0xc0) == 0x80 && (p[1] & 0xc0) == 0x80 && (p[2] & 0xc0) == 0x80) {
        c = ((c & 0x07) << 18) | ((p[0] & 0x3f) << 12) | ((p[1] & 0x3f) << 6) | (p[2] & 0x3f);
        p += 3;
    }
    *pp = p;
    return c;
}

/* the game's path (ANSI, Windows-1252) as UTF-8, for SDL; SDL_free it */
char *sdlf_utf8(const char *path)
{
    const unsigned char *p;
    char *out, *o;

    out = SDL_malloc(SDL_strlen(path) * 3 + 1);
    if (out == NULL)
        return NULL;
    for (p = (const unsigned char *)path, o = out; *p != 0; p++) {
        unsigned int c = ansi_to_cp(*p);
        if (c < 0x80) {
            *o++ = (char)c;
        } else if (c < 0x800) {
            *o++ = (char)(0xc0 | (c >> 6));
            *o++ = (char)(0x80 | (c & 0x3f));
        } else {
            *o++ = (char)(0xe0 | (c >> 12));
            *o++ = (char)(0x80 | ((c >> 6) & 0x3f));
            *o++ = (char)(0x80 | (c & 0x3f));
        }
    }
    *o = 0;
    return out;
}

/* a UTF-8 string of SDL into the game's ANSI, at most size bytes with the NUL; returns its length */
static unsigned int from_utf8(const char *u, char *buf, unsigned int size)
{
    const unsigned char *p = (const unsigned char *)u;
    unsigned int n = 0;

    while (*p != 0) {
        unsigned char c = cp_to_ansi(utf8_next(&p));
        if (buf != NULL && n + 1 < size)
            buf[n] = (char)c;
        n++;
    }
    if (buf != NULL && size > 0)
        buf[n < size ? n : size - 1] = 0;
    return n;
}

/* ---- the paths of the system (spec R10a T05, D15) ----
   The game writes Windows paths: '\' between the names, maybe a drive letter, and any case. On Windows a path goes
   to SDL as it is (in UTF-8). Elsewhere sdlf_path also turns '\' into '/', drops a drive letter ("X:"), and, when
   the path does not exist as written, takes each of its names as the one of its folder that differs only in case
   (as NTFS finds it); a name not there stays as written (a file to create keeps the case the game asked for). Two
   names of a folder that differ only in case are ambiguous: the first in the folder's order is taken, and the case
   is logged once. The paths the platform gives the game back (the exe, the current folder) have '\' too. */
#ifdef _WIN32
#define path_u8(p)  sdlf_utf8(p)
#else
#include <dirent.h>

static unsigned int upper_cp(unsigned int c);

/* two UTF-8 names equal without regard to case (Windows-1252's upper case, as NTFS) */
static int same_name(const char *a, const char *b)
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;

    while (*p != 0 && *q != 0)
        if (upper_cp(utf8_next(&p)) != upper_cp(utf8_next(&q)))
            return 0;
    return *p == 0 && *q == 0;
}

/* the name of folder dir ("" the current one) that is name (len bytes) without regard to case, into found;
   0 when there is none */
static int find_name(const char *dir, const char *name, size_t len, char *found, size_t size)
{
    char want[256];
    DIR *d;
    struct dirent *e;
    int n = 0;
    static int logged;

    if (len >= sizeof(want))
        return 0;
    SDL_memcpy(want, name, len);
    want[len] = 0;
    d = opendir(dir[0] != 0 ? dir : ".");
    if (d == NULL)
        return 0;
    while ((e = readdir(d)) != NULL) {
        if (!same_name(e->d_name, want))
            continue;
        if (n++ == 0) {
            SDL_strlcpy(found, e->d_name, size);
        } else if (!logged) {
            logged = 1;
            sdlp_log("sdlf_path: '%s' differs only in case from another name in '%s' (the first is taken)", want,
                     dir[0] != 0 ? dir : ".");
        }
    }
    closedir(d);
    return n != 0;
}

/* the game's path (ANSI, Windows-1252) as a path of the system in UTF-8; free it with sdlf_path_free */
char *sdlf_path(const char *path)
{
    char *u = sdlf_utf8(path), *out, *p;
    const char *s;
    size_t size, ulen;

    if (u == NULL)
        return NULL;
    for (p = u; *p != 0; p++)
        if (*p == '\\')
            *p = '/';
    if (((u[0] | 0x20) >= 'a' && (u[0] | 0x20) <= 'z') && u[1] == ':')      /* the drive letter */
        SDL_memmove(u, u + 2, SDL_strlen(u + 2) + 1);
    if (u[0] == 0 || SDL_GetPathInfo(u, NULL))
        return u;                               /* as written */
    /* name by name, from the root or the current folder; a folder's name may grow (UTF-8 of another length) */
    ulen = SDL_strlen(u);
    size = ulen * 2 + 260;
    out = SDL_malloc(size);
    if (out == NULL)
        return u;
    out[0] = 0;
    s = u;
    if (*s == '/')
        SDL_strlcpy(out, "/", size);
    for (;;) {
        char name[256], *cand;
        const char *e;
        size_t len, at;

        while (*s == '/')
            s++;
        if (*s == 0)
            break;
        for (e = s; *e != 0 && *e != '/'; e++)
            ;
        len = (size_t)(e - s);
        at = SDL_strlen(out);
        if (at > 0 && out[at - 1] != '/')
            out[at++] = '/', out[at] = 0;
        if ((len == 1 && s[0] == '.') || (len == 2 && s[0] == '.' && s[1] == '.')) {
            SDL_strlcat(out, len == 1 ? "." : "..", size);
            s = e;
            continue;
        }
        cand = SDL_malloc(at + len + 1);
        if (cand != NULL) {
            SDL_memcpy(cand, out, at);
            SDL_memcpy(cand + at, s, len);
            cand[at + len] = 0;
        }
        if (cand != NULL && SDL_GetPathInfo(cand, NULL)) {
            SDL_memcpy(out + at, s, len);
            out[at + len] = 0;
        } else {
            if (at > 1)
                out[at - 1] = 0;                /* the folder, without its final '/' (the root keeps it) */
            if (find_name(out, s, len, name, sizeof(name))) {
                if (at > 1)
                    out[at - 1] = '/';
                SDL_strlcpy(out + at, name, size - at);
            } else {                            /* not there: the rest as written */
                if (at > 1)
                    out[at - 1] = '/';
                SDL_strlcpy(out + at, s, size - at);
                SDL_free(cand);
                break;
            }
        }
        SDL_free(cand);
        s = e;
    }
    if (ulen > 1 && u[ulen - 1] == '/' && out[0] != 0 && out[SDL_strlen(out) - 1] != '/')
        SDL_strlcat(out, "/", size);            /* a final separator */
    SDL_free(u);
    return out;
}

/* a path of the system given back to the game: '\' between the names (in place) */
static void to_game_seps(char *s)
{
    for (; *s != 0; s++)
        if (*s == '/')
            *s = '\\';
}
#define path_u8(p)  sdlf_path(p)

void sdlf_path_free(char *p)
{
    SDL_free(p);
}
#endif

/* the kind of what is at a UTF-8 path: SDL_PATHTYPE_NONE when nothing */
static SDL_PathType path_type(const char *u)
{
    SDL_PathInfo info;

    if (!SDL_GetPathInfo(u, &info))
        return SDL_PATHTYPE_NONE;
    return info.type;
}

/* ---- the null device ---- */

static Sint64 SDLCALL null_size(void *ud)
{
    (void)ud;
    return 0;
}

static Sint64 SDLCALL null_seek(void *ud, Sint64 off, SDL_IOWhence whence)
{
    Sint64 *pos = ud;

    if (whence == SDL_IO_SEEK_CUR)
        off += *pos;
    if (off < 0) {
        SDL_SetError("negative seek");
        return -1;
    }
    *pos = off;                                 /* SEEK_SET, and SEEK_END from the size 0 */
    return off;
}

static size_t SDLCALL null_read(void *ud, void *ptr, size_t n, SDL_IOStatus *status)
{
    (void)ud; (void)ptr; (void)n;
    *status = SDL_IO_STATUS_EOF;
    return 0;
}

static size_t SDLCALL null_write(void *ud, const void *ptr, size_t n, SDL_IOStatus *status)
{
    (void)ud; (void)ptr; (void)status;
    return n;
}

static bool SDLCALL null_close(void *ud)
{
    SDL_free(ud);
    return true;
}

static SDL_IOStream *null_open(void)
{
    SDL_IOStreamInterface iface;
    Sint64 *pos = SDL_calloc(1, sizeof(*pos));
    SDL_IOStream *io;

    if (pos == NULL)
        return NULL;
    SDL_INIT_INTERFACE(&iface);
    iface.size = null_size;
    iface.seek = null_seek;
    iface.read = null_read;
    iface.write = null_write;
    iface.close = null_close;
    io = SDL_OpenIO(&iface, pos);
    if (io == NULL)
        SDL_free(pos);
    return io;
}

static int is_sep(char c)
{
    return c == '\\' || c == '/';
}

/* the last component of a path */
static const char *base_name(const char *name)
{
    const char *b = name, *p;

    for (p = name; *p != 0; p++) {
        if (is_sep(*p) || (*p == ':' && p == name + 1))
            b = p + 1;
    }
    return b;
}

static int is_nul(const char *name)
{
    const char *b = base_name(name);

    return (b[0] | 0x20) == 'n' && (b[1] | 0x20) == 'u' && (b[2] | 0x20) == 'l' && b[3] == 0;
}

/* the folder part of a UTF-8 path exists (a path with no folder part: the current folder, which does) */
static int folder_exists(const char *u)
{
    const char *b = base_name(u);
    size_t n = (size_t)(b - u);
    char *dir;
    int ok;

    if (n == 0)
        return 1;
    if (n == 3 && u[1] == ':')                  /* "C:\\" */
        return 1;
    dir = SDL_malloc(n + 1);
    if (dir == NULL)
        return 1;
    SDL_memcpy(dir, u, n);
    dir[n] = 0;
    if (n > 1 && is_sep(dir[n - 1]))
        dir[n - 1] = 0;
    ok = path_type(dir) == SDL_PATHTYPE_DIRECTORY;
    SDL_free(dir);
    return ok;
}

void *__stdcall sdlf_CreateFileA(const char *name, unsigned int access, unsigned int share, void *sa,
                                 unsigned int disp, unsigned int flags, void *tmpl)
{
    int rd = (access & 0x80000000u) != 0, wr = (access & 0x40000000u) != 0;
    int create = 0, truncate = 0, existed;
    const char *mode;
    SDL_PathType t;
    SDL_IOStream *io;
    SdlFile *f;
    char *u;

    (void)share; (void)sa; (void)flags; (void)tmpl;
    if (disp == 5 && !wr) {                     /* TRUNCATE_EXISTING needs write access */
        set_err(87);                            /* ERROR_INVALID_PARAMETER */
        return BAD_HANDLE;
    }
    if (name == NULL || name[0] == 0 || is_sep(name[SDL_strlen(name) - 1])) {
        set_err(3);                             /* ERROR_PATH_NOT_FOUND: no file name */
        return BAD_HANDLE;
    }
    if (is_nul(name)) {
        u = path_u8(name);
        existed = u == NULL || folder_exists(u);
        SDL_free(u);
        if (!existed) {
            set_err(3);
            return BAD_HANDLE;
        }
        f = SDL_calloc(1, sizeof(*f));
        if (f == NULL || (f->io = null_open()) == NULL) {
            SDL_free(f);
            set_err(E_NOT_ENOUGH_MEMORY);
            return BAD_HANDLE;
        }
        f->magic = MAGIC_FILE;
        f->read = rd;
        f->write = wr;
        f->null_dev = 1;
        set_err(0);
        return f;
    }
    if ((u = path_u8(name)) == NULL) {
        set_err(E_NOT_ENOUGH_MEMORY);
        return BAD_HANDLE;
    }
    t = path_type(u);
    existed = t != SDL_PATHTYPE_NONE;
    if (t == SDL_PATHTYPE_DIRECTORY) {
        SDL_free(u);
        set_err(E_ACCESS_DENIED);
        return BAD_HANDLE;
    }
    switch (disp) {
    case 1:                                     /* CREATE_NEW */
        if (existed) {
            SDL_free(u);
            set_err(E_FILE_EXISTS);
            return BAD_HANDLE;
        }
        create = truncate = 1;
        break;
    case 2:                                     /* CREATE_ALWAYS */
        create = truncate = 1;
        break;
    case 3:                                     /* OPEN_EXISTING */
        break;
    case 4:                                     /* OPEN_ALWAYS */
        create = !existed;
        truncate = create;
        break;
    case 5:                                     /* TRUNCATE_EXISTING (write access checked above) */
        truncate = existed;
        break;
    default:
        SDL_free(u);
        set_err(87);                            /* ERROR_INVALID_PARAMETER */
        return BAD_HANDLE;
    }
    if (!existed && !folder_exists(u)) {
        SDL_free(u);
        set_err(3);                             /* ERROR_PATH_NOT_FOUND */
        return BAD_HANDLE;
    }
    if (!existed && !create) {
        SDL_free(u);
        set_err(E_FILE_NOT_FOUND);
        return BAD_HANDLE;
    }
    /* always readable when written (SetEndOfFile and the mapping read the file back); the access the game asked for
       is checked by our calls, from f->read/f->write */
    if (truncate)
        mode = "w+b";
    else
        mode = wr ? "r+b" : "rb";
    io = SDL_IOFromFile(u, mode);
    if (io == NULL) {
        SDL_free(u);
        set_err(existed ? E_ACCESS_DENIED : 3);  /* ERROR_PATH_NOT_FOUND: the folder is missing */
        return BAD_HANDLE;
    }
    f = SDL_calloc(1, sizeof(*f));
    if (f == NULL) {
        SDL_CloseIO(io);
        SDL_free(u);
        set_err(E_NOT_ENOUGH_MEMORY);
        return BAD_HANDLE;
    }
    f->magic = MAGIC_FILE;
    f->io = io;
    f->path = u;
    f->read = rd;                               /* what the game asked for, as Windows checks it */
    f->write = wr;
    /* on success Windows sets the last error: 183 when CREATE_ALWAYS/OPEN_ALWAYS found the file, else 0 */
    set_err(existed && (disp == 2 || disp == 4) ? E_ALREADY_EXISTS : 0);
    return f;
}

int __stdcall sdlf_ReadFile(void *h, void *buf, unsigned int n, unsigned int *got, void *ov)
{
    SdlFile *f = as_file(h);
    size_t r;

    (void)ov;
    if (got != NULL)
        *got = 0;
    if (f == NULL) {
        set_err(E_INVALID_HANDLE);
        return 0;
    }
    if (!f->read) {
        set_err(E_ACCESS_DENIED);
        return 0;
    }
    if (n == 0)
        return 1;
    r = SDL_ReadIO(f->io, buf, n);
    if (got != NULL)
        *got = (unsigned int)r;
    if (r < n && SDL_GetIOStatus(f->io) == SDL_IO_STATUS_ERROR) {
        set_err(E_READ_FAULT);
        return 0;
    }
    return 1;
}

int __stdcall sdlf_WriteFile(void *h, const void *buf, unsigned int n, unsigned int *put, void *ov)
{
    SdlFile *f = as_file(h);
    size_t r;

    (void)ov;
    if (put != NULL)
        *put = 0;
    if (f == NULL) {
        set_err(E_INVALID_HANDLE);
        return 0;
    }
    if (!f->write) {
        set_err(E_ACCESS_DENIED);
        return 0;
    }
    if (n == 0)
        return 1;
    r = SDL_WriteIO(f->io, buf, n);
    if (put != NULL)
        *put = (unsigned int)r;
    if (r < n) {
        set_err(E_WRITE_FAULT);
        return 0;
    }
    return 1;
}

unsigned int __stdcall sdlf_SetFilePointer(void *h, int dist, int *dist_high, unsigned int method)
{
    SdlFile *f = as_file(h);
    Sint64 base, pos;

    if (f == NULL) {
        set_err(E_INVALID_HANDLE);
        return 0xffffffffu;
    }
    if (dist_high != NULL)                      /* not used by the game: 32-bit positions */
        *dist_high = 0;
    if (method == 0)
        base = 0;
    else if (method == 1)
        base = SDL_TellIO(f->io);
    else if (method == 2)
        base = SDL_GetIOSize(f->io);
    else {
        set_err(87);
        return 0xffffffffu;
    }
    if (base < 0) {
        set_err(E_INVALID_HANDLE);
        return 0xffffffffu;
    }
    pos = base + dist;
    if (pos < 0) {
        set_err(E_NEGATIVE_SEEK);
        return 0xffffffffu;
    }
    if (SDL_SeekIO(f->io, pos, SDL_IO_SEEK_SET) < 0) {
        set_err(E_INVALID_HANDLE);
        return 0xffffffffu;
    }
    return (unsigned int)pos;
}

unsigned int __stdcall sdlf_GetFileSize(void *h, unsigned int *high)
{
    SdlFile *f = as_file(h);
    Sint64 size;

    if (high != NULL)
        *high = 0;
    if (f == NULL || (size = SDL_GetIOSize(f->io)) < 0) {
        set_err(E_INVALID_HANDLE);
        return 0xffffffffu;
    }
    return (unsigned int)size;
}

/* SDL has no truncate: the part before the position is read, the file reopened empty and that part written back;
   a position past the end extends the file with zeros */
int __stdcall sdlf_SetEndOfFile(void *h)
{
    SdlFile *f = as_file(h);
    Sint64 pos, size;
    SDL_IOStream *io;
    void *keep = NULL;

    if (f == NULL) {
        set_err(E_INVALID_HANDLE);
        return 0;
    }
    if (!f->write) {
        set_err(E_ACCESS_DENIED);
        return 0;
    }
    if (f->null_dev)
        return 1;
    pos = SDL_TellIO(f->io);
    size = SDL_GetIOSize(f->io);
    if (pos < 0 || size < 0) {
        set_err(E_INVALID_HANDLE);
        return 0;
    }
    if (pos == size)
        return 1;
    if (pos > size) {
        static const char zeros[4096];
        Sint64 left = pos - size;

        SDL_SeekIO(f->io, size, SDL_IO_SEEK_SET);
        while (left > 0) {
            size_t n = left > (Sint64)sizeof(zeros) ? sizeof(zeros) : (size_t)left;
            if (SDL_WriteIO(f->io, zeros, n) != n) {
                set_err(E_WRITE_FAULT);
                return 0;
            }
            left -= (Sint64)n;
        }
        return 1;
    }
    if (pos > 0) {
        keep = SDL_malloc((size_t)pos);
        if (keep == NULL) {
            set_err(E_NOT_ENOUGH_MEMORY);
            return 0;
        }
        if (SDL_SeekIO(f->io, 0, SDL_IO_SEEK_SET) != 0 || SDL_ReadIO(f->io, keep, (size_t)pos) != (size_t)pos) {
            SDL_free(keep);
            set_err(E_READ_FAULT);
            return 0;
        }
    }
    SDL_CloseIO(f->io);
    io = SDL_IOFromFile(f->path, "w+b");
    if (io == NULL) {                           /* the file is gone: the handle reads nothing more */
        f->io = SDL_IOFromConstMem("", 0);
        f->read = f->write = 0;
        SDL_free(keep);
        set_err(E_ACCESS_DENIED);
        return 0;
    }
    f->io = io;
    if (keep != NULL) {
        size_t w = SDL_WriteIO(io, keep, (size_t)pos);
        SDL_free(keep);
        if (w != (size_t)pos) {
            set_err(E_WRITE_FAULT);
            return 0;
        }
    }
    return 1;
}

void *__stdcall sdlf_CreateFileMappingA(void *h, void *sa, unsigned int prot, unsigned int size_high,
                                        unsigned int size_low, const char *name)
{
    SdlFile *f = as_file(h);
    Sint64 size;
    SdlMap *m;
    int wr = (prot & 0xff) == 0x04;             /* PAGE_READWRITE */

    (void)sa; (void)size_high; (void)size_low; (void)name;
    if (f == NULL) {
        set_err(E_INVALID_HANDLE);
        return NULL;
    }
    if (!f->read || (wr && !f->write)) {        /* a view reads the file; a writable one writes it */
        set_err(E_ACCESS_DENIED);
        return NULL;
    }
    if (f->null_dev) {
        set_err(193);                           /* ERROR_BAD_EXE_FORMAT */
        return NULL;
    }
    size = SDL_GetIOSize(f->io);
    if (size <= 0) {
        set_err(E_FILE_INVALID);
        return NULL;
    }
    m = SDL_calloc(1, sizeof(*m));
    if (m == NULL) {
        set_err(E_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    m->magic = MAGIC_MAP;
    m->f = f;
    f->maps++;
    m->size = (unsigned int)size;
    m->write = wr;
    SDL_LockSpinlock(&g_maps_lock);
    m->next = g_maps;
    g_maps = m;
    SDL_UnlockSpinlock(&g_maps_lock);
    return m;
}

static void file_free(SdlFile *f)
{
    f->magic = 0;
    SDL_CloseIO(f->io);
    SDL_free(f->path);
    SDL_free(f);
}

/* a mapping out of the list, freed (and its file, when that was closed already) */
static void map_free(SdlMap *m)
{
    SdlMap **pp;

    SDL_LockSpinlock(&g_maps_lock);
    for (pp = &g_maps; *pp != NULL; pp = &(*pp)->next) {
        if (*pp == m) {
            *pp = m->next;
            break;
        }
    }
    SDL_UnlockSpinlock(&g_maps_lock);
    if (--m->f->maps == 0 && m->f->closed)
        file_free(m->f);
    m->magic = 0;
    SDL_free(m);
}

void *__stdcall sdlf_MapViewOfFile(void *hmap, unsigned int acc, unsigned int off_high, unsigned int off_low,
                                   unsigned int n)
{
    SdlMap *m = as_map(hmap);
    Sint64 keep;

    (void)off_high; (void)off_low;              /* the game maps from the start */
    if (m == NULL || m->closed) {
        set_err(E_INVALID_HANDLE);
        return NULL;
    }
    if (m->base != NULL)                        /* one view per mapping in the game */
        return m->base;
    if (n == 0 || n > m->size)
        n = m->size;
    m->base = SDL_malloc(n);
    if (m->base == NULL) {
        set_err(E_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    keep = SDL_TellIO(m->f->io);
    if (SDL_SeekIO(m->f->io, 0, SDL_IO_SEEK_SET) != 0 || SDL_ReadIO(m->f->io, m->base, n) != n) {
        SDL_free(m->base);
        m->base = NULL;
        set_err(E_READ_FAULT);
        return NULL;
    }
    SDL_SeekIO(m->f->io, keep, SDL_IO_SEEK_SET);
    m->size = n;
    m->write = m->write && (acc & 2) != 0;      /* FILE_MAP_WRITE */
    return m->base;
}

int __stdcall sdlf_UnmapViewOfFile(const void *base)
{
    SdlMap *m;
    int ok = 1;

    if (base == NULL) {
        set_err(487);                           /* ERROR_INVALID_ADDRESS */
        return 0;
    }
    SDL_LockSpinlock(&g_maps_lock);
    for (m = g_maps; m != NULL; m = m->next) {
        if (m->base == base)
            break;
    }
    SDL_UnlockSpinlock(&g_maps_lock);
    if (m == NULL) {
        set_err(487);
        return 0;
    }
    if (m->write) {                             /* a writable view goes back into the file */
        Sint64 keep = SDL_TellIO(m->f->io);
        if (SDL_SeekIO(m->f->io, 0, SDL_IO_SEEK_SET) != 0 || SDL_WriteIO(m->f->io, m->base, m->size) != m->size) {
            set_err(E_WRITE_FAULT);
            ok = 0;
        }
        SDL_SeekIO(m->f->io, keep, SDL_IO_SEEK_SET);
    }
    SDL_free(m->base);
    m->base = NULL;
    if (m->closed)
        map_free(m);
    return ok;
}

/* CloseHandle of a file or a mapping */
int __stdcall sdlf_CloseHandle(void *h)
{
    SdlFile *f = as_file(h);
    SdlMap *m = as_map(h);

    if (f != NULL) {
        if (f->maps > 0)                        /* mapped: open until the last mapping goes (R03 review 1) */
            f->closed = 1;
        else
            file_free(f);
        return 1;
    }
    if (m != NULL) {
        if (m->base != NULL) {                  /* still viewed: Windows keeps the view; freed at the unmap */
            m->closed = 1;
            return 1;
        }
        map_free(m);
        return 1;
    }
    set_err(E_INVALID_HANDLE);
    return 0;
}

/* ======== folders, searches and paths (T08) ======== */

#define MAGIC_FIND      0x444e4946u     /* "FIND" */
#define ATTR_DIR        0x10
#define ATTR_FILE       0x20            /* FILE_ATTRIBUTE_ARCHIVE: what a file usually has */

/* upper case of a code point, as Windows (and NTFS) does it for Windows-1252's characters */
static unsigned int upper_cp(unsigned int c)
{
    if ((c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7))
        return c - 0x20;
    switch (c) {
    case 0xff: return 0x178;
    case 0x161: return 0x160;
    case 0x153: return 0x152;
    case 0x17e: return 0x17d;
    }
    return c;
}

static unsigned char upper_ansi(unsigned char c)
{
    return cp_to_ansi(upper_cp(ansi_to_cp(c)));
}

/* CharUpperA of a string, in place */
char *__stdcall sdlf_CharUpperA(char *s)
{
    unsigned char *p;

    for (p = (unsigned char *)s; *p != 0; p++)
        *p = upper_ansi(*p);
    return s;
}

/* ---- the exe and the current folder ---- */

static char g_exe_name[260];

void sdlf_set_exe_path(const char *argv0)
{
    const char *b = argv0 != NULL ? base_name(argv0) : "";

    SDL_strlcpy(g_exe_name, b, sizeof(g_exe_name));
}

/* a result of n characters into buf of size bytes, as GetModuleFileNameA: truncated, it returns size */
static unsigned int put_trunc(const char *s, unsigned int n, char *buf, unsigned int size)
{
    if (size == 0) {
        set_err(122);                           /* ERROR_INSUFFICIENT_BUFFER */
        return 0;
    }
    if (n < size) {
        SDL_memcpy(buf, s, n + 1);
        return n;
    }
    SDL_memcpy(buf, s, size - 1);
    buf[size - 1] = 0;
    set_err(122);
    return size;
}

unsigned int __stdcall sdlf_GetModuleFileNameA(void *module, char *buf, unsigned int size)
{
    char full[600];
    const char *base = SDL_GetBasePath();
    unsigned int n;

    (void)module;                               /* the game asks only for its exe (NULL) */
    n = from_utf8(base != NULL ? base : "", full, sizeof(full));
    if (n > sizeof(full) - 1)                   /* from_utf8 gives the whole length: cut (R03 review 1) */
        n = sizeof(full) - 1;
    SDL_strlcpy(full + n, g_exe_name, sizeof(full) - n);
#ifndef _WIN32
    to_game_seps(full);
#endif
    return put_trunc(full, (unsigned int)SDL_strlen(full), buf, size);
}

/* the current folder in ANSI, without the final separator but on a root ("C:\"), as Windows */
static unsigned int cwd_ansi(char *buf, unsigned int size)
{
    char *u = SDL_GetCurrentDirectory();
    unsigned int n;

    if (u == NULL) {
        if (size > 0)
            buf[0] = 0;
        return 0;
    }
    n = from_utf8(u, buf, size);
    SDL_free(u);
    if (n >= size)
        n = size - 1;
#ifndef _WIN32
    to_game_seps(buf);
#endif
    while (n > 1 && is_sep(buf[n - 1]) && !(n == 3 && buf[1] == ':'))
        buf[--n] = 0;
    return n;
}

unsigned int __stdcall sdlf_GetCurrentDirectoryA(unsigned int size, char *buf)
{
    char cwd[600];
    unsigned int n = cwd_ansi(cwd, sizeof(cwd));

    if (n + 1 > size)
        return n + 1;                           /* the size it needs, buf untouched */
    SDL_memcpy(buf, cwd, n + 1);
    return n;
}

/* SetCurrentDirectoryA: cut (no caller in the game; SDL cannot set the current folder) */
int __stdcall sdlf_SetCurrentDirectoryA(const char *path)
{
    static int logged;

    if (!logged) {
        logged = 1;
        sdlp_log("sdlf_SetCurrentDirectoryA(%s): not supported in the SDL build", path != NULL ? path : "(null)");
    }
    set_err(120);                               /* ERROR_CALL_NOT_IMPLEMENTED */
    return 0;
}

/* ---- full paths ---- */

/* GetFullPathNameA: the path joined to the current folder, '/' as '\', "." and ".." resolved, the dots and spaces
   at the end of a name dropped; the drive letter is what the game wants of it (file_get_drive_letter) */
unsigned int __stdcall sdlf_GetFullPathNameA(const char *path, unsigned int size, char *buf, char **filepart)
{
    char in[1200], out[1200], cwd[600];
    unsigned int n, root, i, j, start, unc_root = 0;
    int trailing;

    if (filepart != NULL)
        *filepart = NULL;
    if (path == NULL || path[0] == 0) {
        set_err(123);                           /* ERROR_INVALID_NAME */
        return 0;
    }
    if (is_nul(path)) {                         /* the device, with the name as given; no file part */
        SDL_snprintf(out, sizeof(out), "\\\\.\\%s", base_name(path));
        n = (unsigned int)SDL_strlen(out);
        if (n + 1 > size)
            return n + 1;
        SDL_memcpy(buf, out, n + 1);
        return n;
    }
    cwd_ansi(cwd, sizeof(cwd));
    if (is_sep(path[0]) && is_sep(path[1])) {   /* UNC (or \\.\) */
        SDL_strlcpy(in, path, sizeof(in));
    } else if (path[0] != 0 && path[1] == ':') {
        if (is_sep(path[2]))
            SDL_strlcpy(in, path, sizeof(in));
        else if (cwd[1] == ':' && upper_ansi((unsigned char)path[0]) == upper_ansi((unsigned char)cwd[0]))
            SDL_snprintf(in, sizeof(in), "%s\\%s", cwd, path + 2);
        else
            SDL_snprintf(in, sizeof(in), "%c:\\%s", upper_ansi((unsigned char)path[0]), path + 2);
    } else if (is_sep(path[0])) {
        if (cwd[1] == ':')
            SDL_snprintf(in, sizeof(in), "%c:%s", cwd[0], path);
        else
            SDL_strlcpy(in, path, sizeof(in));
    } else {
        SDL_snprintf(in, sizeof(in), "%s\\%s", cwd, path);
    }
    for (i = 0; in[i] != 0; i++) {
        if (in[i] == '/')
            in[i] = '\\';
    }
    /* the root that ".." does not go above: "X:\", "\\server\share" or "\" */
    if (in[1] == ':') {
        root = 3;
    } else if (in[0] == '\\' && in[1] == '\\') {
        int seps = 0;
        for (root = 2; in[root] != 0; root++) {
            if (in[root] == '\\' && ++seps == 2)
                break;
        }
    } else {
        root = 1;
    }
    unc_root = root;
    trailing = SDL_strlen(in) > root && in[SDL_strlen(in) - 1] == '\\';
    SDL_memcpy(out, in, root);
    out[root] = 0;
    n = root;
    start = root;
    i = root;
    while (in[i] != 0) {
        unsigned int len;
        while (in[i] == '\\')
            i++;
        for (j = i; in[j] != 0 && in[j] != '\\'; j++)
            ;
        len = j - i;
        if (len == 0)
            break;
        if (len == 1 && in[i] == '.') {
            /* nothing */
        } else if (len == 2 && in[i] == '.' && in[i + 1] == '.') {
            if (n > start) {                    /* back over the last component and its separator */
                while (n > start && out[n - 1] != '\\')
                    n--;
                if (n > start)
                    n--;
                out[n] = 0;
            }
        } else {
            if (n > 0 && out[n - 1] != '\\')
                out[n++] = '\\';
            SDL_memcpy(out + n, in + i, len);
            n += len;
            while (n > start && (out[n - 1] == '.' || out[n - 1] == ' '))
                n--;
            out[n] = 0;
        }
        i = j;
    }
    if (trailing && n > root && out[n - 1] != '\\')
        out[n++] = '\\';
    out[n] = 0;

    if (n + 1 > size)
        return n + 1;
    SDL_memcpy(buf, out, n + 1);
    if (filepart != NULL && n > 0 && buf[n - 1] != '\\' && n != unc_root) {
        char *b = buf + n;
        while (b > buf && b[-1] != '\\')
            b--;
        *filepart = b;
    }
    return n;
}

/* ---- attributes, folders, deleting ---- */

/* the path as UTF-8 without its final separators (but a root keeps it); SDL_free it */
static char *utf8_trim(const char *path)
{
    char *u = path_u8(path);
    size_t n;

    if (u == NULL)
        return NULL;
    n = SDL_strlen(u);
    while (n > 1 && is_sep(u[n - 1]) && !(n == 3 && u[1] == ':'))
        u[--n] = 0;
    return u;
}

/* the error of a path where nothing is: the file or the folder is missing */
static void set_missing(const char *u)
{
    set_err(folder_exists(u) ? E_FILE_NOT_FOUND : 3);
}

unsigned int __stdcall sdlf_GetFileAttributesA(const char *path)
{
    SDL_PathInfo info;
    char *u;

    if (path == NULL || (u = utf8_trim(path)) == NULL) {
        set_err(E_FILE_NOT_FOUND);
        return 0xffffffffu;
    }
    if (is_nul(path) && folder_exists(u)) {     /* the null device */
        SDL_free(u);
        return ATTR_FILE;
    }
    if (!SDL_GetPathInfo(u, &info)) {
        set_missing(u);
        SDL_free(u);
        return 0xffffffffu;
    }
    SDL_free(u);
    return info.type == SDL_PATHTYPE_DIRECTORY ? ATTR_DIR : ATTR_FILE;
}

int __stdcall sdlf_CreateDirectoryA(const char *path, void *sa)
{
    char *u;
    int ok;

    (void)sa;
    if (path == NULL || (u = utf8_trim(path)) == NULL) {
        set_err(3);
        return 0;
    }
    if (path_type(u) != SDL_PATHTYPE_NONE) {
        SDL_free(u);
        set_err(E_ALREADY_EXISTS);
        return 0;
    }
    if (!folder_exists(u)) {                    /* Windows does not make the parents; SDL would */
        SDL_free(u);
        set_err(3);
        return 0;
    }
    ok = SDL_CreateDirectory(u);
    SDL_free(u);
    if (!ok)
        set_err(E_ACCESS_DENIED);
    return ok ? 1 : 0;
}

int __stdcall sdlf_DeleteFileA(const char *path)
{
    SDL_PathType t;
    char *u;
    int ok;

    if (path == NULL || (u = path_u8(path)) == NULL) {
        set_err(E_FILE_NOT_FOUND);
        return 0;
    }
    t = path_type(u);
    if (t == SDL_PATHTYPE_NONE) {
        set_missing(u);
        SDL_free(u);
        return 0;
    }
    if (t == SDL_PATHTYPE_DIRECTORY) {          /* SDL_RemovePath would take an empty folder */
        SDL_free(u);
        set_err(E_ACCESS_DENIED);
        return 0;
    }
    ok = SDL_RemovePath(u);
    SDL_free(u);
    if (!ok)
        set_err(E_ACCESS_DENIED);               /* read-only, or open without sharing */
    return ok ? 1 : 0;
}

int __stdcall sdlf_GetDiskFreeSpaceA(const char *root, unsigned int *spc, unsigned int *bps, unsigned int *freec,
                                     unsigned int *totc)
{
    (void)root;
    if (spc != NULL) *spc = 8;
    if (bps != NULL) *bps = 512;
    if (freec != NULL) *freec = 0x7ffff;
    if (totc != NULL) *totc = 0xfffff;
    return 1;
}

/* the last-write FILETIME of a file that can be opened (seg103: _lopen + GetFileTime); 0 when there is none */
int sdlf_file_write_time(const char *path, unsigned int *ft)
{
    SDL_PathInfo info;
    char *u;
    int ok;

    if (path == NULL || (u = path_u8(path)) == NULL)
        return 0;
    ok = SDL_GetPathInfo(u, &info) && info.type == SDL_PATHTYPE_FILE;
    SDL_free(u);
    if (ok)
        SDL_TimeToWindows(info.modify_time, (Uint32 *)&ft[0], (Uint32 *)&ft[1]);
    return ok;
}

/* ---- searches ---- */

typedef struct FindEntry {
    char name[260];             /* ANSI */
    SDL_PathInfo info;
} FindEntry;

typedef struct SdlFind {
    unsigned int magic;
    FindEntry *e;
    int n, cap, next;
    const char *pattern;        /* during FindFirstFileA */
} SdlFind;

/* the DOS wildcards Windows reads a pattern with (FsRtlIsNameInExpression); a literal character is 0x100 + it */
#define W_STAR      1           /* '*' */
#define W_DOS_STAR  2           /* '*' before '.': any characters up to the last dot of the name */
#define W_DOS_QM    3           /* '?': one character, or none before a dot or at the end */
#define W_DOS_DOT   4           /* '.' before a wildcard or at the end: a dot, or nothing at the end */

static int match_at(const unsigned short *e, const unsigned char *n, const unsigned char *last_dot)
{
    for (;;) {
        unsigned short t = *e;

        if (t == 0) {
            while (*n == '.')                   /* dots left at the end of the name do not count (what makes
                                                   "?" find "." and ".." on Windows) */
                n++;
            return *n == 0;
        }
        if (t == W_STAR) {
            const unsigned char *k;
            for (k = n;; k++) {
                if (match_at(e + 1, k, last_dot))
                    return 1;
                if (*k == 0)
                    return 0;
            }
        }
        if (t == W_DOS_STAR) {
            const unsigned char *k, *end = last_dot != NULL && last_dot >= n ? last_dot
                                                                             : n + SDL_strlen((const char *)n);
            for (k = n; k <= end; k++) {
                if (match_at(e + 1, k, last_dot))
                    return 1;
            }
            return 0;
        }
        if (t == W_DOS_QM) {
            if (*n != 0 && *n != '.')
                n++;
            e++;
            continue;
        }
        if (t == W_DOS_DOT) {
            if (*n == '.')
                n++;
            else if (*n != 0)
                return 0;
            e++;
            continue;
        }
        if (*n == 0 || upper_ansi(*n) != upper_ansi((unsigned char)(t - 0x100)))
            return 0;
        e++;
        n++;
    }
}

static int dos_match(const char *pattern, const char *name)
{
    unsigned short e[300];
    const unsigned char *p = (const unsigned char *)pattern, *last_dot = NULL, *q;
    int i = 0;

    for (; *p != 0 && i < 299; p++) {
        if (*p == '?')
            e[i++] = W_DOS_QM;
        else if (*p == '*')
            e[i++] = p[1] == '.' ? W_DOS_STAR : W_STAR;
        else if (*p == '.' && (p[1] == '?' || p[1] == '*' || p[1] == 0))
            e[i++] = W_DOS_DOT;
        else
            e[i++] = (unsigned short)(0x100 + *p);
    }
    e[i] = 0;
    for (q = (const unsigned char *)name; *q != 0; q++) {
        if (*q == '.')
            last_dot = q;
    }
    return match_at(e, (const unsigned char *)name, last_dot);
}

/* NTFS order: the upper-cased names, by code point */
static int SDLCALL find_cmp(const void *a, const void *b)
{
    const unsigned char *x = (const unsigned char *)((const FindEntry *)a)->name;
    const unsigned char *y = (const unsigned char *)((const FindEntry *)b)->name;

    for (;; x++, y++) {
        unsigned int cx = upper_cp(ansi_to_cp(*x)), cy = upper_cp(ansi_to_cp(*y));
        if (cx != cy)
            return cx < cy ? -1 : 1;
        if (*x == 0)
            return 0;
    }
}

static FindEntry *find_add(SdlFind *f, const char *name, const SDL_PathInfo *info)
{
    if (f->n == f->cap) {
        int cap = f->cap ? f->cap * 2 : 64;
        FindEntry *e = SDL_realloc(f->e, (size_t)cap * sizeof(*e));
        if (e == NULL)
            return NULL;
        f->e = e;
        f->cap = cap;
    }
    SDL_strlcpy(f->e[f->n].name, name, sizeof(f->e[f->n].name));
    f->e[f->n].info = *info;
    return &f->e[f->n++];
}

static SDL_EnumerationResult SDLCALL find_cb(void *ud, const char *dirname, const char *fname)
{
    SdlFind *f = ud;
    char name[260], *full = NULL;
    SDL_PathInfo info;

    from_utf8(fname, name, sizeof(name));
    if (!dos_match(f->pattern, name))
        return SDL_ENUM_CONTINUE;
    if (SDL_asprintf(&full, "%s%s", dirname, fname) < 0 || full == NULL || !SDL_GetPathInfo(full, &info))
        SDL_zero(info);
    SDL_free(full);
    find_add(f, name, &info);
    return SDL_ENUM_CONTINUE;
}

/* WIN32_FIND_DATAA: attributes 0x00, creation/access/write FILETIME 0x04/0x0c/0x14, size high/low 0x1c/0x20,
   name 0x2c (260), short name 0x130 (14); 0x140 bytes */
static void find_fill(const FindEntry *e, unsigned char *wfd)
{
    Uint32 *w = (Uint32 *)wfd;

    SDL_memset(wfd, 0, 0x140);
    w[0] = e->info.type == SDL_PATHTYPE_DIRECTORY ? ATTR_DIR : ATTR_FILE;
    SDL_TimeToWindows(e->info.create_time, &w[1], &w[2]);
    SDL_TimeToWindows(e->info.access_time, &w[3], &w[4]);
    SDL_TimeToWindows(e->info.modify_time, &w[5], &w[6]);
    if (e->info.type != SDL_PATHTYPE_DIRECTORY) {
        w[7] = (Uint32)(e->info.size >> 32);
        w[8] = (Uint32)e->info.size;
    }
    SDL_strlcpy((char *)wfd + 0x2c, e->name, 260);
}

/* "." and ".." first (those of them the pattern matches) */
static void find_add_dots(SdlFind *f, const char *pattern, const char *dir_u)
{
    SDL_PathInfo info;
    FindEntry dots[2];
    int k = 0, i;
    char *up = NULL;

    if (dos_match(pattern, ".")) {
        if (!SDL_GetPathInfo(dir_u, &info))
            SDL_zero(info);
        SDL_strlcpy(dots[k].name, ".", sizeof(dots[k].name));
        dots[k++].info = info;
    }
    if (dos_match(pattern, "..")) {
        if (SDL_asprintf(&up, "%s..", dir_u) < 0 || up == NULL || !SDL_GetPathInfo(up, &info))
            SDL_zero(info);
        SDL_free(up);
        SDL_strlcpy(dots[k].name, "..", sizeof(dots[k].name));
        dots[k++].info = info;
    }
    for (i = 0; i < k; i++) {                   /* room at the end, then everything moves down */
        if (find_add(f, "", &dots[i].info) == NULL)
            return;
    }
    for (i = f->n - 1; i >= k; i--)
        f->e[i] = f->e[i - k];
    for (i = 0; i < k; i++)
        f->e[i] = dots[i];
}

void *__stdcall sdlf_FindFirstFileA(const char *pattern, void *wfd)
{
    SdlFind *f;
    const char *b;
    char dir_ansi[600], full[600], *u;
    size_t dn;

    if (pattern == NULL || pattern[0] == 0) {
        set_err(E_FILE_NOT_FOUND);
        return BAD_HANDLE;
    }
    b = base_name(pattern);
    if (*b == 0) {                              /* "dir\": no name to look for */
        set_err(87);                            /* ERROR_INVALID_PARAMETER */
        return BAD_HANDLE;
    }
    dn = (size_t)(b - pattern);
    if (dn > sizeof(dir_ansi) - 3)
        dn = sizeof(dir_ansi) - 3;
    SDL_memcpy(dir_ansi, pattern, dn);
    dir_ansi[dn] = 0;
    if (dn == 0)
        SDL_strlcpy(dir_ansi, ".\\", sizeof(dir_ansi));
    else if (!is_sep(dir_ansi[dn - 1]))         /* "C:name": taken in the drive's root */
        SDL_strlcat(dir_ansi, "\\", sizeof(dir_ansi));
    u = path_u8(dir_ansi);
    if (u == NULL || path_type(u) != SDL_PATHTYPE_DIRECTORY) {
        SDL_free(u);
        set_err(3);                             /* ERROR_PATH_NOT_FOUND */
        return BAD_HANDLE;
    }
    f = SDL_calloc(1, sizeof(*f));
    if (f == NULL) {
        SDL_free(u);
        set_err(E_NOT_ENOUGH_MEMORY);
        return BAD_HANDLE;
    }
    f->magic = MAGIC_FIND;
    f->pattern = b;
    SDL_EnumerateDirectory(u, find_cb, f);
    f->pattern = NULL;
    if (f->n > 1)
        SDL_qsort(f->e, (size_t)f->n, sizeof(*f->e), find_cmp);
    full[0] = 0;
    sdlf_GetFullPathNameA(dir_ansi, sizeof(full), full, NULL);
    if (!(SDL_strlen(full) == 3 && full[1] == ':') && SDL_strcmp(full, "\\") != 0)
        find_add_dots(f, b, u);
    SDL_free(u);
    if (f->n == 0) {
        SDL_free(f->e);
        f->magic = 0;
        SDL_free(f);
        set_err(E_FILE_NOT_FOUND);
        return BAD_HANDLE;
    }
    find_fill(&f->e[0], wfd);
    f->next = 1;
    return f;
}

int __stdcall sdlf_FindNextFileA(void *h, void *wfd)
{
    SdlFind *f = h;

    if (f == NULL || f == BAD_HANDLE || (uintptr_t)f < 0x10000 || f->magic != MAGIC_FIND) {
        set_err(E_INVALID_HANDLE);
        return 0;
    }
    if (f->next >= f->n) {
        set_err(18);                            /* ERROR_NO_MORE_FILES */
        return 0;
    }
    find_fill(&f->e[f->next++], wfd);
    return 1;
}

int __stdcall sdlf_FindClose(void *h)
{
    SdlFind *f = h;

    if (f == NULL || f == BAD_HANDLE || (uintptr_t)f < 0x10000 || f->magic != MAGIC_FIND) {
        set_err(E_INVALID_HANDLE);
        return 0;
    }
    f->magic = 0;
    SDL_free(f->e);
    SDL_free(f);
    return 1;
}

/* the user's Desktop folder (T09: seg134's Shell Folders value), without the final separator */
void sdlf_desktop_dir(char *buf, unsigned int size)
{
    const char *u = SDL_GetUserFolder(SDL_FOLDER_DESKTOP);
    unsigned int n;

    if (size == 0)
        return;
    buf[0] = 0;
    if (u == NULL)
        return;
    n = from_utf8(u, buf, size);
    if (n >= size)
        n = size - 1;
    while (n > 3 && is_sep(buf[n - 1]))
        buf[--n] = 0;
}
