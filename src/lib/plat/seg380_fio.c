/* seg380: platform library: DLL loading, file attribute/directory wrappers, and the "fio" file layer
   (32-byte slot table, per-drive critical sections, real files and memory-mapped/memory files). */
#include "nfs4.h"
#include <stdlib.h>
#include <ctype.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* ---- Win32 imports, called through the game's import table (slots in .idata); the file, folder and path calls
   and the last error go through the macros of plat_sys.h (spec R03 T07, T08); these are the DLL loading of the
   THRASH driver (R04) ---- */
typedef void *(__stdcall *iat_h_s_fn)(const char *);                              /* GetModuleHandleA, LoadLibraryA */
typedef void *(__stdcall *iat_getproc_fn)(void *, const char *);                  /* GetProcAddress */

/* ---- fio slot table: 32 bytes per slot on i686 (sizeof(FioSlot) everywhere, R09b T10), handle = ~index ---- */
typedef struct FioSlot {
    unsigned char used;             /* 0x00 */
    unsigned char drive;            /* 0x01 drive index (A=1), selects the critical section */
    unsigned char err;              /* 0x02 "read in progress" flag (fio_take_error_flag clears it) */
    unsigned char pad;              /* 0x03 */
    void *hfile;                    /* 0x04 file handle, -1 for memory files */
    unsigned int flags;             /* 0x08 open flags (bit 11: memory-mapped) */
    unsigned int blksize;           /* 0x0c io chunk size */
    void *hmap;                     /* 0x10 file mapping handle, -1 if none */
    unsigned char *base;            /* 0x14 mapped view / memory base, NULL for plain files */
    int pos;                        /* 0x18 */
    int size;                       /* 0x1c */
} FioSlot;

#define FIO_SLOT(i)   (&(*(FioSlot * *)&g_fio_tab)[i])
#define FIO_IO_PENDING 0x3e5

/* slot of a handle, or NULL when the table/handle/slot is not valid */
static FioSlot *fio_slot(int handle)
{
    int idx = ~handle;

    if ((*(FioSlot * *)&g_fio_tab) == NULL || idx < 0 || idx >= g_fio_nslots || FIO_SLOT(idx)->used == 0)
        return NULL;
    return FIO_SLOT(idx);
}

/* GetModuleHandleA(name), LoadLibraryA(name) when the module is not loaded yet */
/* 0x5668e0 */
void *platform_load_library_if_absent(char *name)
{
    return sdly_lib_load(name);                 /* through the platform (spec R03b T06) */
}

/* GetProcAddress(module loaded if absent, proc), NULL when the module cannot be loaded */
static void *get_proc_address(char *module, char *proc)
{
    void *h = platform_load_library_if_absent(module);

    return sdly_lib_proc(h, proc);
}

/* static build (spec R06, D2): every caller is C */
/* 0x5668fc */
void *platform_get_proc_address(char *module, char *proc)
{
    return get_proc_address(module, proc);
}

/* KERNEL32!SetDllDirectoryA(path) when the OS has it */
/* 0x566914 */
void platform_set_dll_directory(char *path)
{
    int (__stdcall *fn)(char *) = (int (__stdcall *)(char *))platform_get_proc_address(
        &DAT_0059a7f8, &DAT_0059a820);

    if (fn != NULL)
        fn(path);
}

/* 0x566934 */
unsigned int file_get_attributes(char *path)
{
    return FILE_ATTR_IAT(path);
}

/* attributes valid and directory bit set */
/* 0x566940 */
int file_is_directory(char *path)
{
    unsigned int a = file_get_attributes(path);

    return a != 0xffffffff && (a & 0x10) != 0;
}

/* attributes valid and directory bit clear */
/* 0x566958 */
int file_is_regular_file(char *path)
{
    unsigned int a = file_get_attributes(path);

    return a != 0xffffffff && (a & 0x10) == 0;
}

/* 0x566970 */
void file_create_directory(char *path)
{
    DIR_CREATE_IAT(path, NULL);
}

/* 0x566980 */
void file_ensure_directory(char *path)
{
    if (!file_is_directory(path))
        file_create_directory(path);
}

/* builds the ini path in g_ini_path: module path with extension "ini"; if that file does not exist, the bare
   name "nfs4.ini" in the module's directory. The original saves all registers (pushad) and so returns its
   argument unchanged. */
/* 0x566998 */
int platform_init_ini_path(int arg)
{
    char *start = (&DAT_00825710);
    char *p;
    const char *s;
    unsigned int n = MODULE_PATH_IAT(NULL, start, 0x104);

    p = start + n;
    for (;;) {
        if (p <= start) goto bare;
        if (p[-1] == '.') break;
        if (p[-1] == '\\') goto bare;
        p--;
    }
    *(unsigned int *)p = 0x00696e69;                    /* "ini" */
    if (file_is_regular_file(start))
        return arg;
    while (p > start && p[-1] != '\\')
        p--;
bare:
    s = &DAT_0059a704;                          /* "nfs4.ini" */
    while ((*p++ = *s++) != 0)
        ;
    return arg;
}

/* ---- the Modern Patch's ini readers and string helpers (hand-written asm in the original) ----
   Each one has a private register convention; the C body does the work and a naked shim at the original
   entry keeps the convention (see src/include/platform/plat_ini.h for the ini readers). */
typedef unsigned int (__stdcall *iat_ini_int_fn)(const char *, const char *, int, const char *);
typedef unsigned int (__stdcall *iat_ini_str_fn)(const char *, const char *, const char *, char *, unsigned int,
                                                 const char *);

/* copies src to dst up to n bytes; on the NUL (copied too) it stops without counting it. Returns how far both
   pointers moved, which is also how much n went down (the asm leaves ESI/EDI on the NUL). No NUL within n bytes:
   n bytes copied and no terminator, like the original. */
static unsigned int copy_string_n(const char *src, char *dst, unsigned int n)
{
    unsigned int k = 0;

    for (; n != 0; n--, k++) {
        if ((dst[k] = src[k]) == 0)
            break;
    }
    return k;
}

/* the value of the environment variable SECTION_KEY (upper case), or NULL. The name is built in 256 bytes, with
   the same overflow as the original for longer names. */
static char *getenv_override(const char *section, const char *key)
{
    char buf[256];
    char *d = buf;
    unsigned int n = 256, k;

    k = copy_string_n(section, d, n);
    d += k;
    n -= k;
    *d++ = '_';
    n--;
    copy_string_n(key, d, n);
    for (d = buf; (*d = (char)char_to_upper((unsigned char)*d)) != 0; d++)
        ;
    return getenv(buf);
}

/* the environment variable becomes the default, so a key in the ini still wins. platform_ini_read_int/_string are the
   C bodies of platform_ini_get_int/_string (plat_ini.h): the static build calls them directly (spec R06, D2) */
int __cdecl platform_ini_read_int(const char *section, const char *key, int def)
{
    char *env = getenv_override(section, key);

    if (env != NULL)
        def = atoi(env);
    return (int)INI_INT_IAT(section, key, def, (&DAT_00825710));
}

int __cdecl platform_ini_read_string(const char *section, const char *key, const char *def, char *buf, int size)
{
    char *env = getenv_override(section, key);

    if (env != NULL)
        def = env;
    return (int)INI_STR_IAT(section, key, def, buf, (unsigned int)size, (&DAT_00825710));
}


/* drive letter of a path (upper case), 0 for paths with '|' or when the full path has no "X:" prefix */
/* 0x566c50 */
int file_get_drive_letter(char *path)
{
    char buf[0x105];
    char *filepart;
    char *s = path;
    const char *use;
    int n;

    for (;;) {                                           /* strchr(path, '|') */
        if (*s == '|') break;
        if (*s == 0) { s = NULL; break; }
        s++;
    }
    if (s != NULL)
        return 0;
    use = path;
    if (use == NULL)
        use = &DAT_005aaa64;                     /* "." (dead: path was dereferenced above) */
    n = (int)FULL_PATH_IAT(use, 0x105, buf, &filepart);
    CHAR_UPPER_IAT(buf);
    if (n > 1 && buf[1] == ':')
        return (unsigned char)buf[0];
    return 0;
}

/* SetLastError(0); GetDiskFreeSpaceA; free_clusters * sectors_per_cluster * bytes_per_sector or 0 */
/* 0x566ce0 */
int file_get_total_bytes_free(char *root)
{
    unsigned int spc, bps, freec, totc;
    int ok;

    LASTERR_SET_IAT(0);
    ok = DISK_FREE_IAT(root, &spc, &bps, &freec, &totc);
    if (!ok)
        return 0;
    return (int)(freec * spc * bps);
}

/* drive letter - 0x40 (A=1), 0 for none */
/* 0x566d30 */
int file_drive_index_of_path(char *path)
{
    int c = file_get_drive_letter(path);

    if (c != 0)
        c -= 0x40;
    return c;
}

/* 0x566d40 */
void file_set_current_directory(char *path)
{
    LASTERR_SET_IAT(0);
    DIR_SET_CWD_IAT(path);
}

/* 0x566d60 */
void file_get_current_directory(char *buf)
{
    LASTERR_SET_IAT(0);
    DIR_GET_CWD_IAT(0x1ff, buf);
}

/* creates the table lock, allocates nslots (default 64) slots and clears the table and the drive locks.
   An existing table is shut down first (which also destroys the table lock: the original then enters a NULL
   lock; reproduced). */
/* 0x566da0 */
void fio_init(int nslots)
{
    unsigned int size;

    if (g_fio_cs == NULL)
        g_fio_cs = cs_create();
    if ((*(FioSlot * *)&g_fio_tab) != NULL)
        fio_shutdown();
    CS_ENTER_IAT(g_fio_cs);
    if (nslots == 0)
        nslots = 0x40;
    size = (unsigned int)nslots * sizeof(FioSlot);     /* 32 bytes on i686 (R09b T10) */
    (*(FioSlot * *)&g_fio_tab) = (FioSlot *)plat_vm_alloc(&size);
    g_fio_nslots = nslots;
    if ((*(FioSlot * *)&g_fio_tab) != NULL) {
        memclear((*(FioSlot * *)&g_fio_tab), size);
        memclear((&g_drive_cs), 32 * sizeof(void *));
    }
    CS_LEAVE_IAT(g_fio_cs);
}

/* closes every open slot, frees the table and the drive locks and the table lock */
/* 0x566e30 */
void fio_shutdown(void)
{
    int i, j;

    if ((*(FioSlot * *)&g_fio_tab) == NULL)
        return;
    CS_ENTER_IAT(g_fio_cs);
    i = 0;
    if (g_fio_nslots > 0) {
        do {
            if (FIO_SLOT(i)->used != 0)
                fio_close(~i);
            i++;
        } while (i < g_fio_nslots);
    }
    plat_vm_free((*(FioSlot * *)&g_fio_tab));
    (*(FioSlot * *)&g_fio_tab) = NULL;
    for (j = 0; j < 32; j++) {
        void *cs = (&g_drive_cs)[j];
        if (cs != NULL) {
            cs_destroy(cs);
            (&g_drive_cs)[j] = NULL;
        }
    }
    CS_LEAVE_IAT(g_fio_cs);
    cs_destroy(g_fio_cs);
    g_fio_cs = NULL;
}

/* first free slot (table created on demand), cleared and marked used; returns nslots when full */
/* 0x566ee0 */
int fio_alloc_slot(void)
{
    int i, n;

    if ((*(FioSlot * *)&g_fio_tab) == NULL)
        fio_init(0);
    CS_ENTER_IAT(g_fio_cs);
    i = 0;
    n = g_fio_nslots;
    if (n > 0) {
        FioSlot *tab = (*(FioSlot * *)&g_fio_tab);
        int off = 0;
        n *= sizeof(FioSlot);
        do {
            if (((unsigned char *)tab)[off] == 0)
                break;
            off += sizeof(FioSlot);
            i++;
        } while (off < n);
    }
    if (i < g_fio_nslots) {
        memclear(FIO_SLOT(i), sizeof(FioSlot));
        FIO_SLOT(i)->used = 1;
    }
    CS_LEAVE_IAT(g_fio_cs);
    return i;
}

/* 0x566f70 */
int file_delete(char *path)
{
    LASTERR_SET_IAT(0);
    return FILE_DELETE_IAT(path);                       /* DeleteFileA result stays in EAX (aio worker uses it) */
}

/* opens a file into a new slot; flags: 1 read, 2 write, 4/8 share read/write, 0x10 create, 0x20 truncate/always,
   0x100 no buffering, 0x200 sequential, 0x400 write-through, 0x800 memory-map; blk = chunk size (rounded up to the
   sector size); *out_handle = ~slot. Returns 1 on success, 0 on failure. */
/* 0x566f90 */
int fio_open(char *path, unsigned int flags, unsigned int blk, unsigned int *out_handle)
{
    int slot = fio_alloc_slot();
    unsigned int attrs = 0x80, access = 0, share = 0, disp;
    unsigned int spc, bps, freec, totc;
    char root[8];
    FioSlot *s;
    void *h;
    int drive;

    *out_handle = 0;
    LASTERR_SET_IAT(0);
    if (slot < 0 || slot >= g_fio_nslots)
        return 0;
    if (flags & 1)
        access = 0x80000000;
    if (flags & 2)
        access |= 0x40000000;
    if (flags & 4)
        share |= 1;
    if (flags & 8)
        share |= 2;
    if (flags & 0x10)
        disp = (flags & 0x20) ? 2 : 1;
    else
        disp = (flags & 0x20) ? 5 : 3;
    if (flags & 0x100)
        attrs |= 0x20000000;
    if (flags & 0x200)
        attrs |= 0x08000000;
    if (flags & 0x400)
        attrs |= 0x80000000;
    FIO_SLOT(slot)->flags = flags;
    FIO_SLOT(slot)->drive = (unsigned char)file_drive_index_of_path(path);
    drive = FIO_SLOT(slot)->drive;
    if ((&g_drive_cs)[drive] == NULL)
        (&g_drive_cs)[drive] = cs_create();
    drive = FIO_SLOT(slot)->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    root[0] = (char)(FIO_SLOT(slot)->drive + 0x40);     /* " :\" with the drive letter */
    root[1] = ':'; root[2] = '\\'; root[3] = 0;
    if (!DISK_FREE_IAT(root, &spc, &bps, &freec, &totc))
        bps = 0x800;
    h = FILE_OPEN_IAT(path, access, share, NULL, disp, attrs, NULL);
    s = FIO_SLOT(slot);
    s->hfile = h;
    if (h == (void *)-1) {
        s->used = 0;
        CS_LEAVE_IAT((&g_drive_cs)[drive]);
        return 0;
    }
    if (blk != 0 && bps != 0) {
        if (blk > bps)
            s->blksize = (blk + bps - 1) / bps * bps;
        else
            s->blksize = bps;
    } else {
        s->blksize = 0x4000;
    }
    s = FIO_SLOT(slot);
    s->size = (int)FILE_SIZE_IAT(s->hfile, NULL);
    s = FIO_SLOT(slot);
    if (flags & 0x800) {
        unsigned int prot, acc;
        if (flags & 2) { acc = 2; prot = 0x08000004; }
        else           { acc = 4; prot = 0x08000002; }
        s->hmap = FILE_MAP_IAT(s->hfile, NULL, prot, 0, 0, NULL);
        s = FIO_SLOT(slot);
        if (s->hmap != NULL)
            s->base = (unsigned char *)FILE_VIEW_IAT(s->hmap, acc, 0, 0, (unsigned int)s->size);
        s = FIO_SLOT(slot);
        if (s->base == NULL)
            s->flags &= ~0x800u;
    } else {
        s->hmap = (void *)-1;
        s->base = NULL;
        s->flags &= ~0x800u;
    }
    *out_handle = ~(unsigned int)slot;
    CS_LEAVE_IAT((&g_drive_cs)[FIO_SLOT(slot)->drive]);
    return 1;
}

/* flags/blksize/size of a slot; *free_bytes = free clusters * bytes per sector of its drive (the original forgets
   the sectors-per-cluster factor) */
/* 0x567300 */
int fio_get_info(int handle, unsigned int *flags, unsigned int *blksize, unsigned int *size, int *free_bytes)
{
    int idx = ~handle;
    int ret = 1;
    FioSlot *s = fio_slot(handle);
    int drive;

    if (s == NULL)
        return 0;
    drive = s->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    LASTERR_SET_IAT(0);
    if (flags != NULL)
        *flags = FIO_SLOT(idx)->flags;
    if (blksize != NULL)
        *blksize = FIO_SLOT(idx)->blksize;
    if (size != NULL)
        *size = (unsigned int)FIO_SLOT(idx)->size;
    if (free_bytes != NULL) {
        unsigned int spc, bps, freec, totc;
        char root[8];
        root[0] = (char)(drive + 0x40);
        root[1] = ':'; root[2] = '\\'; root[3] = 0;
        if (DISK_FREE_IAT(root, &spc, &bps, &freec, &totc))
            *free_bytes = (int)(freec * bps);
        else
            ret = 0;
    }
    CS_LEAVE_IAT((&g_drive_cs)[drive]);
    return ret;
}

/* reads up to n bytes at the slot position (clamped to the size) in blksize chunks (ReadFile) or from the mapped
   memory (bcopy); returns the number of bytes read */
/* 0x567440 */
int fio_read(int handle, void *buf, unsigned int n)
{
    int idx = ~handle;
    FioSlot *s = fio_slot(handle);
    int total = 0;
    int drive;
    unsigned int chunk, nread;
    char *dst = (char *)buf;

    if (s == NULL)
        return 0;
    drive = s->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    LASTERR_SET_IAT(0);
    s = FIO_SLOT(idx);
    if (s->pos > s->size)
        s->pos = s->size;
    s = FIO_SLOT(idx);
    if ((int)(s->pos + n) > s->size)
        n = (unsigned int)(s->size - s->pos);
    s = FIO_SLOT(idx);
    chunk = s->blksize;
    s->err = 1;
    if (n != 0) {
        for (;;) {
            if (FIO_SLOT(idx)->err == 0)
                break;
            if (chunk > n)
                chunk = n;
            s = FIO_SLOT(idx);
            if (s->base == NULL) {
                if (!FILE_READ_IAT(s->hfile, dst, chunk, &nread, NULL)) {
                    if (LASTERR_GET_IAT() == FIO_IO_PENDING) {
                        thread_sleep(1);
                        if (n != 0) continue;
                        break;
                    }
                    total = 0;
                    break;
                }
            } else {
                bcopy(s->base + s->pos, dst, chunk);
                thread_sleep(0);
                nread = chunk;
            }
            s = FIO_SLOT(idx);
            s->pos += (int)nread;
            total += (int)nread;
            dst += nread;
            if (s->pos > s->size)
                s->pos = s->size;
            if (chunk > nread)
                break;
            n -= nread;
            if (n == 0)
                break;
        }
    }
    FIO_SLOT(idx)->err = 0;
    CS_LEAVE_IAT((&g_drive_cs)[drive]);
    return total;
}

/* writes n bytes at the slot position in blksize chunks (WriteFile) or into the memory buffer (bcopy, clamped to
   the size); the file size grows with the position; returns the number of bytes written */
/* 0x567610 */
int fio_write(int handle, void *buf, unsigned int n)
{
    int idx = ~handle;
    FioSlot *s = fio_slot(handle);
    int total = 0;
    int drive;
    unsigned int chunk, nwritten;
    char *src = (char *)buf;

    if (s == NULL)
        return 0;
    drive = s->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    LASTERR_SET_IAT(0);
    s = FIO_SLOT(idx);
    if (s->pos > s->size)
        s->pos = s->size;
    s = FIO_SLOT(idx);
    chunk = s->blksize;
    if (s->base != NULL && (int)(s->pos + n) > s->size)
        n = (unsigned int)(s->size - s->pos);
    for (;;) {
        if (n == 0)
            break;
        if (chunk > n)
            chunk = n;
        s = FIO_SLOT(idx);
        if (s->base == NULL) {
            if (!FILE_WRITE_IAT(s->hfile, src, chunk, &nwritten, NULL)) {
                if (LASTERR_GET_IAT() != FIO_IO_PENDING) {
                    total = 0;
                    break;
                }
                thread_sleep(1);
                continue;
            }
        } else {
            bcopy(src, s->base + s->pos, chunk);
            thread_sleep(0);
            nwritten = chunk;
        }
        s = FIO_SLOT(idx);
        s->pos += (int)nwritten;
        total += (int)nwritten;
        src += nwritten;
        if (chunk > nwritten)
            n = 0;
        else
            n -= nwritten;
        s = FIO_SLOT(idx);
        if (s->pos > s->size)
            s->size = s->pos;
    }
    CS_LEAVE_IAT((&g_drive_cs)[drive]);
    return total;
}

/* sets the position (clamped to [0,size]); SetFilePointer for real files. The return value is 1 for real files
   and uninitialised stack garbage for memory files in the original (0 here). */
/* 0x5677a0 */
int fio_seek(int handle, int pos)
{
    int idx = ~handle;
    FioSlot *s = fio_slot(handle);
    int ret = 0;
    int drive;

    if (s == NULL)
        return 0;
    drive = s->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    LASTERR_SET_IAT(0);
    s = FIO_SLOT(idx);
    s->pos = pos;
    if (pos > s->size)
        s->pos = s->size;
    else if (pos < 0)
        s->pos = 0;
    s = FIO_SLOT(idx);
    if (s->base == NULL) {
        unsigned int r = FILE_SEEK_IAT(s->hfile, s->pos, NULL, 0);
        ret = 1;
        FIO_SLOT(idx)->pos = (int)r;
    }
    CS_LEAVE_IAT((&g_drive_cs)[drive]);
    return ret;
}

/* current position: SetFilePointer(h,0,NULL,FILE_CURRENT) for real files (0 on error), stored in the slot */
/* 0x567870 */
int fio_tell(int handle)
{
    int idx = ~handle;
    FioSlot *s = fio_slot(handle);

    if (s == NULL)
        return 0;
    LASTERR_SET_IAT(0);
    s = FIO_SLOT(idx);
    if (s->base == NULL) {
        unsigned int r = FILE_SEEK_IAT(s->hfile, 0, NULL, 1);
        s = FIO_SLOT(idx);
        s->pos = (int)r;
        if (r == 0xffffffff)
            s->pos = 0;
    }
    return FIO_SLOT(idx)->pos;
}

/* unmaps/closes the mapping and the file under the drive lock and frees the slot */
/* 0x567900 */
int fio_close(int handle)
{
    int idx = ~handle;
    FioSlot *s = fio_slot(handle);
    int drive;

    if (s == NULL)
        return 0;
    drive = s->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    LASTERR_SET_IAT(0);
    s = FIO_SLOT(idx);
    if (s->hmap != (void *)-1) {
        FILE_UNVIEW_IAT(s->base);
        FILE_CLOSE_IAT(FIO_SLOT(idx)->hmap);
    }
    s = FIO_SLOT(idx);
    if (s->hfile != (void *)-1)
        FILE_CLOSE_IAT(s->hfile);
    CS_LEAVE_IAT((&g_drive_cs)[drive]);
    FIO_SLOT(idx)->used = 0;
    return 1;
}

/* 0x5679c0 */
int fio_lock(int handle)
{
    FioSlot *s = fio_slot(handle);

    if (s == NULL)
        return 0;
    CS_ENTER_IAT((&g_drive_cs)[s->drive]);
    return 1;
}

/* 0x567a10 */
int fio_unlock(int handle)
{
    FioSlot *s = fio_slot(handle);

    if (s == NULL)
        return 0;
    CS_LEAVE_IAT((&g_drive_cs)[s->drive]);
    return 1;
}

/* a slot over caller memory (no file handle, mapping flag set); *out_handle = ~slot */
/* 0x567a60 */
int fio_open_memory(void *ptr, unsigned int size, int drive, int blk, unsigned int *out_handle)
{
    int slot = fio_alloc_slot();
    int ret = 0;
    FioSlot *s;

    if (slot >= 0 && slot < g_fio_nslots) {
        if ((&g_drive_cs)[drive] == NULL)
            (&g_drive_cs)[drive] = cs_create();
        s = FIO_SLOT(slot);
        s->hfile = (void *)-1;
        s->flags = 0x800;
        s->drive = (unsigned char)drive;
        if (blk == 0)
            blk = 0x4000;
        s = FIO_SLOT(slot);
        s->hmap = (void *)-1;
        s->pos = 0;
        s->blksize = (unsigned int)blk;
        s->base = (unsigned char *)ptr;
        s->size = (int)size;
        *out_handle = ~(unsigned int)slot;
        ret = 1;
    }
    return ret;
}

/* 0x567b10 */
void *fio_get_memory_ptr(int handle)
{
    FioSlot *s = fio_slot(handle);

    if (s == NULL)
        return NULL;
    return s->base;
}

/* real files only: SetEndOfFile at the current position, then SetFilePointer(pos); returns SetEndOfFile's result */
/* 0x567b50 */
int fio_truncate(int handle, int pos)
{
    int idx = ~handle;
    FioSlot *s = fio_slot(handle);
    int ret;
    int drive;

    if (s == NULL)
        return 0;
    drive = s->drive;
    CS_ENTER_IAT((&g_drive_cs)[drive]);
    LASTERR_SET_IAT(0);
    s = FIO_SLOT(idx);
    if (s->base == NULL) {
        unsigned int r;
        ret = FILE_SET_EOF_IAT(s->hfile);
        r = FILE_SEEK_IAT(FIO_SLOT(idx)->hfile, pos, NULL, 0);
        FIO_SLOT(idx)->pos = (int)r;
    } else {
        ret = 0;
    }
    CS_LEAVE_IAT((&g_drive_cs)[drive]);
    return ret;
}

/* returns the slot's error byte and clears it */
/* 0x567c00 */
int fio_take_error_flag(int handle)
{
    FioSlot *s = fio_slot(handle);
    int v;

    if (s == NULL)
        return 0;
    v = s->err;
    if (v != 0)
        s->err = 0;
    return v;
}

/* 0x567c40 */
int fio_get_drive(int handle)
{
    FioSlot *s = fio_slot(handle);

    if (s == NULL)
        return 0;
    return s->drive;
}
