/* plat_sys.h: the system calls of the game that go to the platform layer (spec R03), as macros (until spec R07 they
   were the original call in the Win32 build).
   Included by nfs4.h.

   Critical sections (T04). Every one of them is made by seg300's cs_create (a
   CRITICAL_SECTION block of its pool), and the game enters and leaves them in two ways: through its import table
   ((*(fn *)&IAT_EnterCriticalSection)(cs), the CS_*_IAT macros) and by name through <windows.h>
   (EnterCriticalSection(cs), a wlink import: CS_ENTER...). Both are SDL mutexes, kept in the first bytes of the same
   block (src/platform/sdl_thread.c). */
#ifndef PLAT_SYS_H
#define PLAT_SYS_H
#include "plat_cc.h"

void sdlt_cs_init(void *cs);
void sdlt_cs_enter(void *cs);
void sdlt_cs_leave(void *cs);
void sdlt_cs_delete(void *cs);
#define CS_INIT(cs)         sdlt_cs_init((void *)(cs))
#define CS_ENTER(cs)        sdlt_cs_enter((void *)(cs))
#define CS_LEAVE(cs)        sdlt_cs_leave((void *)(cs))
#define CS_DELETE(cs)       sdlt_cs_delete((void *)(cs))
#define CS_INIT_IAT(cs)     sdlt_cs_init((void *)(cs))
#define CS_ENTER_IAT(cs)    sdlt_cs_enter((void *)(cs))
#define CS_LEAVE_IAT(cs)    sdlt_cs_leave((void *)(cs))
#define CS_DELETE_IAT(cs)   sdlt_cs_delete((void *)(cs))

/* Clock (T05): GetTickCount through the game's import table; in the SDL build SDL_GetTicks behind a hook that the
   headless runtime replaces with its virtual clock (src/platform/sdl_plat.c) */
unsigned int sdlp_ticks_ms(void);
#define TICKS_IAT()         sdlp_ticks_ms()

/* INI files (T06): GetPrivateProfileIntA/StringA through the game's import table (the slots the headless runtime
   replaces), GetPrivateProfileSectionA through it, GetPrivateProfileStringA/WritePrivateProfileStringA by name; in the
   SDL build src/platform/sdl_ini.c, the first two behind hooks (sdlp_hook_ini_int/str) */
unsigned int __stdcall sdli_GetPrivateProfileStringA(const char *section, const char *key, const char *def,
                                                      char *buf, unsigned int size, const char *file);
unsigned int __stdcall sdli_GetPrivateProfileIntA(const char *section, const char *key, int def, const char *file);
unsigned int __stdcall sdli_GetPrivateProfileSectionA(const char *section, char *buf, unsigned int size,
                                                       const char *file);
int __stdcall sdli_WritePrivateProfileStringA(const char *section, const char *key, const char *val,
                                              const char *file);
extern unsigned int (__stdcall *sdlp_hook_ini_int)(const char *, const char *, int, const char *);
extern unsigned int (__stdcall *sdlp_hook_ini_str)(const char *, const char *, const char *, char *, unsigned int,
                                                    const char *);
#define INI_INT_IAT(s, k, d, f)             sdlp_hook_ini_int((s), (k), (d), (f))
#define INI_STR_IAT(s, k, d, b, n, f)       sdlp_hook_ini_str((s), (k), (d), (b), (n), (f))
#define INI_SECTION_IAT(s, b, n, f)         sdli_GetPrivateProfileSectionA((s), (b), (n), (f))
#define INI_STR(s, k, d, b, n, f)           sdli_GetPrivateProfileStringA((s), (k), (d), (b), (n), (f))
#define INI_WRITE(s, k, v, f)               sdli_WritePrivateProfileStringA((s), (k), (v), (f))

/* Files and the last error (T07): the Win32 calls of seg380's fio layer through the game's import table, and
   SetLastError/GetLastError (seg191, seg380: the aio worker reads the error of the fio call it made); in the SDL
   build src/platform/sdl_file.c (same shapes, opaque handles) and the per-thread error of src/platform/sdl_thread.c. The open
   goes through a hook (sdlf_hook_open) that the headless runtime's file trace replaces. */
void sdlt_set_last_error(unsigned int err);
unsigned int sdlt_get_last_error(void);
void *__stdcall sdlf_CreateFileA(const char *, unsigned int, unsigned int, void *, unsigned int, unsigned int, void *);
int __stdcall sdlf_ReadFile(void *, void *, unsigned int, unsigned int *, void *);
int __stdcall sdlf_WriteFile(void *, const void *, unsigned int, unsigned int *, void *);
unsigned int __stdcall sdlf_SetFilePointer(void *, int, int *, unsigned int);
unsigned int __stdcall sdlf_GetFileSize(void *, unsigned int *);
int __stdcall sdlf_SetEndOfFile(void *);
void *__stdcall sdlf_CreateFileMappingA(void *, void *, unsigned int, unsigned int, unsigned int, const char *);
void *__stdcall sdlf_MapViewOfFile(void *, unsigned int, unsigned int, unsigned int, unsigned int);
int __stdcall sdlf_UnmapViewOfFile(const void *);
int __stdcall sdlf_CloseHandle(void *);
extern void *(__stdcall *sdlf_hook_open)(const char *, unsigned int, unsigned int, void *, unsigned int, unsigned int,
                                         void *);
#define LASTERR_SET_IAT(e)                  sdlt_set_last_error(e)
#define LASTERR_GET_IAT()                   sdlt_get_last_error()
#define FILE_OPEN_IAT(p, a, s, sa, d, f, t) sdlf_hook_open((p), (a), (s), (sa), (d), (f), (t))
#define FILE_READ_IAT(h, b, n, r, o)        sdlf_ReadFile((h), (b), (n), (r), (o))
#define FILE_WRITE_IAT(h, b, n, r, o)       sdlf_WriteFile((h), (b), (n), (r), (o))
#define FILE_SEEK_IAT(h, d, hi, m)          sdlf_SetFilePointer((h), (d), (hi), (m))
#define FILE_SIZE_IAT(h, hi)                sdlf_GetFileSize((h), (hi))
#define FILE_SET_EOF_IAT(h)                 sdlf_SetEndOfFile(h)
#define FILE_MAP_IAT(h, sa, p, hi, lo, n)   sdlf_CreateFileMappingA((h), (sa), (p), (hi), (lo), (n))
#define FILE_VIEW_IAT(m, a, hi, lo, n)      sdlf_MapViewOfFile((m), (a), (hi), (lo), (n))
#define FILE_UNVIEW_IAT(b)                  sdlf_UnmapViewOfFile(b)
#define FILE_CLOSE_IAT(h)                   sdlf_CloseHandle(h)

/* Folders, searches and paths (T08): the Win32 calls of seg380, seg232, seg066, seg134 through the game's import
   table and GetModuleFileNameA by name (seg103, seg179); in the SDL build src/platform/sdl_file.c (same shapes; the
   current folder cannot be set there: SetCurrentDirectoryA has no caller in the game) */
unsigned int __stdcall sdlf_GetFileAttributesA(const char *);
int __stdcall sdlf_CreateDirectoryA(const char *, void *);
int __stdcall sdlf_DeleteFileA(const char *);
int __stdcall sdlf_SetCurrentDirectoryA(const char *);
unsigned int __stdcall sdlf_GetCurrentDirectoryA(unsigned int, char *);
int __stdcall sdlf_GetDiskFreeSpaceA(const char *, unsigned int *, unsigned int *, unsigned int *, unsigned int *);
unsigned int __stdcall sdlf_GetFullPathNameA(const char *, unsigned int, char *, char **);
char *__stdcall sdlf_CharUpperA(char *);
unsigned int __stdcall sdlf_GetModuleFileNameA(void *, char *, unsigned int);
void *__stdcall sdlf_FindFirstFileA(const char *, void *);
int __stdcall sdlf_FindNextFileA(void *, void *);
int __stdcall sdlf_FindClose(void *);
#define FILE_ATTR_IAT(p)                    sdlf_GetFileAttributesA(p)
#define DIR_CREATE_IAT(p, sa)               sdlf_CreateDirectoryA((p), (sa))
#define FILE_DELETE_IAT(p)                  sdlf_DeleteFileA(p)
#define DIR_SET_CWD_IAT(p)                  sdlf_SetCurrentDirectoryA(p)
#define DIR_GET_CWD_IAT(n, b)               sdlf_GetCurrentDirectoryA((n), (b))
#define DISK_FREE_IAT(r, a, b, c, d)        sdlf_GetDiskFreeSpaceA((r), (a), (b), (c), (d))
#define FULL_PATH_IAT(p, n, b, f)           sdlf_GetFullPathNameA((p), (n), (b), (f))
#define CHAR_UPPER_IAT(s)                   sdlf_CharUpperA(s)
#define MODULE_PATH_IAT(m, b, n)            sdlf_GetModuleFileNameA((m), (b), (n))
#define MODULE_PATH(m, b, n)                sdlf_GetModuleFileNameA((m), (b), (n))
#define FIND_FIRST_IAT(p, w)                sdlf_FindFirstFileA((p), (w))
#define FIND_NEXT_IAT(h, w)                 sdlf_FindNextFileA((h), (w))
#define FIND_CLOSE_IAT(h)                   sdlf_FindClose(h)

/* Memory, system and messages (T09): VirtualAlloc/VirtualFree/GetSystemInfo (seg418 through the import table,
   seg217 by name), MessageBoxA (through the import table: seg129, seg130, seg134; by name: seg001), GetKeyboardType
   (seg324) and the RegFlushKey(HKEY_CLASSES_ROOT) of seg271/seg430 (its slot is named IAT_SetThreadExecutionState:
   R03 T01; it does nothing, and the SDL build leaves it out); in the SDL build src/platform/sdl_sys.c */
void *__stdcall sdly_VirtualAlloc(void *, unsigned int, unsigned int, unsigned int);
int __stdcall sdly_VirtualFree(void *, unsigned int, unsigned int);
void __stdcall sdly_GetSystemInfo(void *);
int __stdcall sdly_GetKeyboardType(int);
extern int (__stdcall *sdly_hook_msgbox)(void *, const char *, const char *, unsigned int);
#define VM_ALLOC_IAT(a, n, t, p)            sdly_VirtualAlloc((a), (n), (t), (p))
#define VM_FREE_IAT(a, n, t)                sdly_VirtualFree((a), (n), (t))
#define VM_ALLOC(a, n, t, p)                sdly_VirtualAlloc((a), (n), (t), (p))
#define VM_FREE(a, n, t)                    sdly_VirtualFree((a), (n), (t))
#define SYSINFO_IAT(si)                     sdly_GetSystemInfo(si)
#define MSGBOX_IAT(h, t, c, f)              sdly_hook_msgbox((h), (t), (c), (f))
#define MSGBOX(h, t, c, f)                  sdly_hook_msgbox((h), (t), (c), (f))
#define KBD_TYPE_IAT(n)                     sdly_GetKeyboardType(n)
#define REG_FLUSH_IAT(k)                    ((void)0)

/* Dynamic libraries (spec R03b T06): the THRASH driver DLL (seg316, seg134) and the lookups of seg380
   (platform_get_proc_address: SetDllDirectoryA of kernel32...) load through the platform in the SDL build:
   SDL_LoadObject / SDL_LoadFunction / SDL_UnloadObject (src/platform/sdl_sys.c). In the normal build each file keeps its
   LoadLibraryA / GetProcAddress / FreeLibrary / GetModuleHandleA through the game's import table. */
void *sdly_lib_load(const char *name);
void *sdly_lib_proc(void *lib, const char *name);
void sdly_lib_free(void *lib);
/* the THRASH driver (spec R04, D9): seg134 decides (sdly_thrash_set_driver: built in or a DLL, and whether it
   draws with OpenGL, which the hidden window of the headless SDL build then gets); then load/proc/free give the video
   driver built into the exe (src/include/platform/sdl_video.h; load returns a handle that is not 0 and free does nothing),
   else they are sdly_lib_* on the driver DLL */
void sdly_thrash_set_driver(int builtin, int gl);
#ifdef NFS4_HEADLESS
void sdly_thrash_set_null(void);                /* the null driver built in (spec R10a D17) */
#endif
int sdly_thrash_is_builtin(void);
void *sdly_thrash_load(const char *name);
void *sdly_thrash_proc(void *lib, const char *name);
void sdly_thrash_free(void *lib);

/* The Watcom extensions of the game's C library that are about the system (spec R08a T03): src/runtime/nfs4_libc.c
   calls them, src/platform/sdl_win32.c has them. disk_free: v[] = total clusters, free clusters, sectors per cluster,
   bytes per sector of drive (1 = A:, 0 = the current one), 0 or an error code, as _dos_getdiskfree; stack_avail:
   the bytes of stack left to the calling thread; setenv, file_resize (chsize) and spawnvp as the C library's. */
unsigned int sdlw_disk_free(unsigned int drive, unsigned int v[4]);
unsigned int sdlw_stack_avail(void);
int sdlw_setenv(const char *name, const char *value, int overwrite);
int sdlw_file_resize(int fd, int size);
int sdlw_spawnvp(int mode, const char *path, const char *const *argv);

#ifndef _WIN32
/* the paths outside Windows (spec R10a T05, D15; src/platform/sdl_file.c): the game's path (ANSI, '\' between the names,
   any case) as a path of the system in UTF-8, with the case of the names found; free it with sdlf_path_free */
char *sdlf_path(const char *path);
void sdlf_path_free(char *p);
#endif

#endif
