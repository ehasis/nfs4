/* sdl_sys.c: memory, system and messages of the SDL build (spec R03 T09), in place of the Win32 calls of seg418,
   seg217, seg134, seg001, seg129, seg130, seg022 and seg324. Each function has the shape of the call it replaces
   (macros of src/include/platform/plat_sys.h). Compiled with the SDL headers (-ei -zp4, as sdl_plat.c).

   - VirtualAlloc/VirtualFree: page-aligned blocks from SDL_aligned_alloc, zeroed as VirtualAlloc's; the blocks are
     kept in a list, so that VirtualFree of an address that is not a block fails (returns 0) as Windows does: seg217's
     snd_decode_to_pcm16 frees a shifted pointer (original bug) and the block stays. GetSystemInfo: a page of 4096
     bytes, an allocation granularity of 64 KB and the processors of SDL_GetNumLogicalCPUCores;
   - GlobalMemoryStatus: SDL only knows the RAM (SDL_GetSystemRAM): total and free physical memory and page file are
     filled from it, half free, each at most 2 GB - 1 as GlobalMemoryStatus gives a 32-bit program (the game only
     checks for 32 MB free);
   - MessageBoxA: SDL_ShowMessageBox with the buttons (MB_OK, MB_OKCANCEL, MB_YESNO...) and the icon of the type;
     returns the IDOK/IDCANCEL/IDYES... of the button. The text is the game's ANSI (Windows-1252), shown as UTF-8.
     The headless runtime replaces it through its hook (sdly_hook_msgbox);
   - SetEnvironmentVariableA: SDL_setenv_unsafe (the process environment, which the THRASH driver reads);
   - ShellExecuteA of a URL: SDL_OpenURL; GetKeyboardType: an IBM enhanced keyboard (101/102 keys, the type the
     game's Japanese keyboard test does not take); desktop depth: the bits per pixel of SDL's desktop mode (32
     when the video is not up);
   - OutputDebugStringA goes to nfs4_sdl.log; DebugBreak: SDL_TriggerBreakpoint; ExitProcess: _exit. */
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>                     /* _exit (spec R10a T03) */
#endif
#include <SDL3/SDL.h>
#include "sdl_plat.h"
#include "sdl_video.h"

/* dynamic libraries (spec R03b T06, plat_sys.h): the THRASH driver and seg380's lookups. SDL_LoadObject is
   LoadLibrary on Windows (same search order, SetDllDirectoryA included); loading a module that is already loaded
   gives its handle, as GetModuleHandleA did in seg380 (one more reference, never released there, as before) */
void *sdly_lib_load(const char *name)
{
    return SDL_LoadObject(name);
}

void *sdly_lib_proc(void *lib, const char *name)
{
    return lib != NULL ? (void *)SDL_LoadFunction((SDL_SharedObject *)lib, name) : NULL;
}

void sdly_lib_free(void *lib)
{
    if (lib != NULL)
        SDL_UnloadObject((SDL_SharedObject *)lib);
}

/* the THRASH driver (spec R04, D9): built in (src/platform/sdl_video.c) or a DLL; in the headless build also the null
   driver built in (src/headless/nullthrash.c, spec R10a D17), which draws nothing and wants no OpenGL */
static int g_thrash_builtin, g_thrash_gl;
#ifdef NFS4_HEADLESS
static int g_thrash_null;
void *nullthrash_proc(const char *name);
void nullthrash_unload(void);

void sdly_thrash_set_null(void)
{
    g_thrash_builtin = 1;
    g_thrash_gl = 0;
    g_thrash_null = 1;
}
#endif

void sdly_thrash_set_driver(int builtin, int gl)
{
    g_thrash_builtin = builtin != 0;
    g_thrash_gl = gl != 0;
#ifdef NFS4_HEADLESS
    g_thrash_null = 0;
#endif
}

int sdly_thrash_wants_gl(void)
{
#ifdef NFS4_HEADLESS
    if (g_thrash_null)
        return 0;
#endif
    return g_thrash_builtin || g_thrash_gl;
}

int sdly_thrash_is_builtin(void)
{
    return g_thrash_builtin;
}

void *sdly_thrash_load(const char *name)
{
    void *lib;

    if (g_thrash_builtin) {
#ifdef NFS4_HEADLESS
        if (g_thrash_null) {
            sdlp_log("video: the null driver built in (%s)", name);
            return &g_thrash_null;
        }
#endif
        sdlp_log("video: builtin driver (%s)", name);
        return &g_thrash_builtin;           /* a handle that is not 0 */
    }
    lib = sdly_lib_load(name);
    sdlp_log("video: driver DLL %s: %s", name, lib != NULL ? "loaded" : SDL_GetError());
    return lib;
}

void *sdly_thrash_proc(void *lib, const char *name)
{
#ifdef NFS4_HEADLESS
    if (g_thrash_null)
        return lib != NULL ? nullthrash_proc(name) : NULL;
#endif
    if (g_thrash_builtin)
        return lib != NULL ? sdlv_thrash_proc(name) : NULL;
    return sdly_lib_proc(lib, name);
}

/* spec A13, --shot: whether the driver can save a frame (only the built-in one), and the frame just drawn as a PNG */
int sdly_can_save_frame(void)
{
#ifdef NFS4_HEADLESS
    if (g_thrash_null)
        return 0;
#endif
    return g_thrash_builtin;
}

int sdly_save_frame(const char *path)
{
    return sdly_can_save_frame() && sdlv_save_frame(path);
}

#ifdef NFS4_HEADLESS
int sdly_save_front(const char *path)
{
    return sdly_can_save_frame() && sdlv_save_front(path);
}
#endif

void sdly_thrash_free(void *lib)
{
#ifdef NFS4_HEADLESS
    if (g_thrash_null) {
        nullthrash_unload();
        return;
    }
#endif
    if (!g_thrash_builtin)
        sdly_lib_free(lib);
}

/* ---- memory ---- */

#define PAGE        4096

typedef struct VmBlock {
    void *p;
    struct VmBlock *next;
} VmBlock;

static SDL_SpinLock g_vm_lock;
static VmBlock *g_vm;

void *__stdcall sdly_VirtualAlloc(void *addr, unsigned int size, unsigned int type, unsigned int prot)
{
    VmBlock *b;
    void *p;
    size_t n = ((size_t)size + PAGE - 1) / PAGE * PAGE;

    (void)addr; (void)type; (void)prot;         /* the game asks for a new committed read/write block */
    if (n == 0 || n < size) {                   /* 0, or a size that wraps around (R03 review 1) */
        sdlt_set_last_error(n == 0 ? 87 : 8);   /* ERROR_INVALID_PARAMETER, ERROR_NOT_ENOUGH_MEMORY */
        return NULL;
    }
    b = SDL_malloc(sizeof(*b));
    p = b != NULL ? SDL_aligned_alloc(PAGE, n) : NULL;
    if (p == NULL) {
        SDL_free(b);
        sdlt_set_last_error(8);                 /* ERROR_NOT_ENOUGH_MEMORY */
        return NULL;
    }
    SDL_memset(p, 0, n);
    b->p = p;
    SDL_LockSpinlock(&g_vm_lock);
    b->next = g_vm;
    g_vm = b;
    SDL_UnlockSpinlock(&g_vm_lock);
    return p;
}

int __stdcall sdly_VirtualFree(void *p, unsigned int size, unsigned int type)
{
    VmBlock *b, **pp;

    (void)size; (void)type;                     /* MEM_RELEASE of a whole block */
    SDL_LockSpinlock(&g_vm_lock);
    for (pp = &g_vm; (b = *pp) != NULL; pp = &b->next) {
        if (b->p == p) {
            *pp = b->next;
            break;
        }
    }
    SDL_UnlockSpinlock(&g_vm_lock);
    if (b == NULL) {
        sdlt_set_last_error(487);               /* ERROR_INVALID_ADDRESS */
        return 0;
    }
    SDL_aligned_free(b->p);
    SDL_free(b);
    return 1;
}

/* SYSTEM_INFO, 36 bytes */
void __stdcall sdly_GetSystemInfo(void *si)
{
    Uint32 *s = si;

    SDL_memset(si, 0, 36);
    s[1] = PAGE;                                /* dwPageSize */
    s[2] = 0x10000;                             /* lpMinimumApplicationAddress */
    s[3] = 0x7ffeffff;                          /* lpMaximumApplicationAddress */
    s[5] = (Uint32)SDL_GetNumLogicalCPUCores(); /* dwNumberOfProcessors */
    s[4] = s[5] >= 32 ? 0xffffffffu : (1u << s[5]) - 1;    /* dwActiveProcessorMask */
    s[6] = 586;                                 /* dwProcessorType: PROCESSOR_INTEL_PENTIUM */
    s[7] = 0x10000;                             /* dwAllocationGranularity */
    s[8] = 6;                                   /* wProcessorLevel */
}

/* MEMORYSTATUS, 32 bytes */
void __stdcall sdly_GlobalMemoryStatus(void *ms)
{
    Uint32 *m = ms;
    Uint64 ram = (Uint64)SDL_GetSystemRAM() << 20;
    Uint32 total = ram > 0x7fffffff ? 0x7fffffffu : (Uint32)ram;

    m[0] = 32;                                  /* dwLength */
    m[1] = 50;                                  /* dwMemoryLoad, % */
    m[2] = total;                               /* dwTotalPhys */
    m[3] = total / 2;                           /* dwAvailPhys */
    m[4] = total;                               /* dwTotalPageFile */
    m[5] = total / 2;                           /* dwAvailPageFile */
    m[6] = 0x7ffe0000;                          /* dwTotalVirtual */
    m[7] = 0x7ffe0000 / 2;                      /* dwAvailVirtual */
}

/* ---- messages ---- */

int __stdcall sdly_MessageBoxA(void *hwnd, const char *text, const char *caption, unsigned int type)
{
    /* the buttons of MB_OK .. MB_RETRYCANCEL, with their IDs; the first is the default */
    static const struct { int n; const char *t[3]; int id[3]; } sets[6] = {
        { 1, { "OK" }, { 1 } },
        { 2, { "OK", "Cancel" }, { 1, 2 } },
        { 3, { "Abort", "Retry", "Ignore" }, { 3, 4, 5 } },
        { 3, { "Yes", "No", "Cancel" }, { 6, 7, 2 } },
        { 2, { "Yes", "No" }, { 6, 7 } },
        { 2, { "Retry", "Cancel" }, { 4, 2 } },
    };
    SDL_MessageBoxButtonData buttons[3];
    SDL_MessageBoxData data;
    unsigned int kind = type & 0xf, icon = type & 0xf0;
    char *t, *c;
    int i, hit = -1;

    (void)hwnd;
    if (kind > 5)
        kind = 0;
    t = sdlf_utf8(text != NULL ? text : "");
    c = sdlf_utf8(caption != NULL ? caption : "Error");
    SDL_zero(data);
    data.flags = icon == 0x10 ? SDL_MESSAGEBOX_ERROR : icon == 0x30 ? SDL_MESSAGEBOX_WARNING
                                                                    : SDL_MESSAGEBOX_INFORMATION;
    data.title = c != NULL ? c : "";
    data.message = t != NULL ? t : "";
    data.numbuttons = sets[kind].n;
    data.buttons = buttons;
    for (i = 0; i < sets[kind].n; i++) {
        SDL_zero(buttons[i]);
        buttons[i].buttonID = sets[kind].id[i];
        buttons[i].text = sets[kind].t[i];
        if (i == 0)
            buttons[i].flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
        if (i == sets[kind].n - 1 && sets[kind].n > 1)
            buttons[i].flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
    }
    sdlp_log("MessageBox [%s] %s", data.title, data.message);
    if (!SDL_ShowMessageBox(&data, &hit) || hit < 0)
        hit = sets[kind].id[sets[kind].n - 1];  /* closed: the last button, as Esc (MB_OK: OK) */
    SDL_free(t);
    SDL_free(c);
    return hit;
}

/* the game's message boxes go through this (the headless runtime answers them) */
int (__stdcall *sdly_hook_msgbox)(void *, const char *, const char *, unsigned int) = sdly_MessageBoxA;

/* ---- system ---- */

int __stdcall sdly_SetEnvironmentVariableA(const char *name, const char *value)
{
    int ok;

    if (value == NULL)
        ok = SDL_unsetenv_unsafe(name) == 0;
    else
        ok = SDL_setenv_unsafe(name, value, 1) == 0;
    return ok;
}

int sdly_open_url(const char *url)
{
    char *u = sdlf_utf8(url != NULL ? url : "");
    int ok = u != NULL && SDL_OpenURL(u);

    if (!ok)
        sdlp_log("SDL_OpenURL(%s): %s", u != NULL ? u : "", SDL_GetError());
    SDL_free(u);
    return ok;
}

/* GetKeyboardType(0) type, (1) subtype, (2) function keys */
int __stdcall sdly_GetKeyboardType(int which)
{
    return which == 0 ? 4 : which == 1 ? 0 : which == 2 ? 12 : 0;
}

int sdly_desktop_bpp(void)
{
    const SDL_DisplayMode *m;
    SDL_DisplayID d;

    if (!SDL_WasInit(SDL_INIT_VIDEO))
        return 32;
    d = SDL_GetPrimaryDisplay();
    m = d != 0 ? SDL_GetDesktopDisplayMode(d) : NULL;
    return m != NULL ? (int)SDL_BITSPERPIXEL(m->format) : 32;
}

void sdly_debug_output(const char *s)
{
    sdlp_log("debug: %s", s != NULL ? s : "");
}

void sdly_debug_break(void)
{
    SDL_TriggerBreakpoint();
}

void sdly_exit_process(int code)
{
#ifndef _WIN32
    sdlw_beat_close();                          /* spec R10b T01: _exit skips the atexit that removes it */
#endif
    _exit(code);
}
