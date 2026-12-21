/* seg134: platform_*: tick count, 8 MB block alloc/free, DirectX check and driver DLL probing, THRASH driver
   start-up, fatal/warning message boxes, shutdown, variant predicates, and the Modern Patch's start-up code
   (platform_init, ini readers, thrash.ini loader), which the original has as hand-written asm with private
   register conventions: the ini readers are reached through plat_ini.h, platform_read_ini_affinity_and_nomovies
   keeps every register (naked pushad shim) and platform_parse_driver_string takes its string in ESI. */
#include "nfs4.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <ctype.h>
#include "plat_ini.h"
#include "sdl_plat.h"

/* Win32 imports go through the game's import table (__stdcall) */
typedef unsigned int (__stdcall *GetTickCount_fn)(void);
typedef unsigned int (__stdcall *GetVersion_fn)(void);
typedef void *(__stdcall *LoadLibraryA_fn)(const char *);
typedef int   (__stdcall *FreeLibrary_fn)(void *);
typedef void *(__stdcall *GetProcAddress_fn)(void *, const char *);
typedef void  (__stdcall *GlobalMemoryStatus_fn)(void *);
typedef void *(__stdcall *GetDesktopWindow_fn)(void);
typedef void *(__stdcall *GetWindowDC_fn)(void *);
typedef int   (__stdcall *GetDeviceCaps_fn)(void *, int);
typedef int   (__stdcall *RegOpenKeyExA_fn)(unsigned int, const char *, unsigned int, unsigned int, void *);
typedef int   (__stdcall *RegQueryValueExA_fn)(void *, const char *, void *, void *, void *, void *);

/* THRASH entry points (stdcall through function pointers) */
typedef int (__stdcall *t_i2_fn)(int, int);
typedef int (__stdcall *t_i0_fn)(void);
typedef int (__stdcall *t_i1_fn)(int);
typedef int (__stdcall *t_i3_fn)(int, int, int);
typedef unsigned char *(__stdcall *t_about_fn)(void);
#define T_SETSTATE(a, b)  (((int (__stdcall *)(int, intptr_t))p_THRASH_setstate)((a), (b)))
#define T_CLEARWINDOW()   (((t_i0_fn)p_THRASH_clearwindow)())


/* 0x503ef0 */
unsigned int platform_get_tick_count(void)
{
    /* the random seed (seg103): a clock that differs from one start to the next, since SDL_GetTicks starts at 0
       with the game and would repeat (spec R03 T05) */
    return sdlp_seed_ms();
}

/* returns a new 8 MB block from the game heap; *size_out receives its size */
/* 0x503f00 */
void *platform_alloc_8mb_block(unsigned int *size_out)
{
    *size_out = 0x800000;
    return mem_alloc(&DAT_0059c662, 0x800000, 0);
}

/* 0x503f30 */
void platform_free_block(void *p)
{
    if (p != NULL)
        mem_free(p);
}

/* checks that DirectX 6 or later is installed (platform_probe_ddraw_level >= 5), then loads and releases the driver DLL
   to be sure that it exists; both failures show a localized MessageBox and exit */
/* 0x504060 */
void platform_check_directx_and_load_driver(char *dll, int lang)
{
    char buf[256];
    void *lib;

    if (platform_probe_ddraw_level() < 5) {
        sprintf(buf, ((char **)&DAT_005be7f8)[lang]);
        MSGBOX_IAT(NULL, buf, &DAT_0059c663, 0x30);
        plat_exit();
    }
    lib = sdly_thrash_load(dll);                /* the built-in driver or the DLL (spec R04; R03b T06) */
    if (lib == NULL) {
        sprintf(buf, ((char **)&DAT_005be810)[lang], dll);
        MSGBOX_IAT(NULL, buf, &DAT_0059c664, 0x30);
        plat_exit();
    }
    sdly_thrash_free(lib);
}

/* asks THRASH which of 4 render states are supported (table of (state, value) pairs at 0x5be7d8) and stores the bit mask */
/* 0x504140 */
void platform_probe_thrash_states(void)
{
    int i, r;
    int *tab = &DAT_005be7d8;

    DAT_008287c4 = 0;
    for (i = 0; i < 4; i++) {
        r = T_SETSTATE(tab[i * 2], tab[i * 2 + 1]);
        if (r != 0)
            r = 1;
        DAT_008287c4 |= (unsigned int)r << i;
    }
}

/* the original's "glide env failed" path: strrchr dance on the source file name, then fatal_error */
static void glide_failed(char *a, char *b, char *c, char *d, int line)
{
    char *p = strrchr(a, '\\');
    if (p == NULL)
        p = c;
    else
        p = strrchr(b, '\\') + 1;
    fatal_error(d, 0x10, p, line);
}

/* starts the THRASH backend: driver 0 = Glide-like (state 3/4/6), 1/2 = 3dfx, 3 = Direct3D (needs 8 bpp desktop);
   anything else is fatal. lang selects the message language */
/* 0x5041c0 */
void platform_init_thrash_driver(int driver, int lang)
{
    int r;
    unsigned char *about;

    g_fpu_skip = 0;
    switch ((unsigned int)driver) {
    case 0:
        thrash_init_driver(DAT_0082879c);
        vid_install_backend_hooks();
        if (platform_init_glide_env() == 0)
            glide_failed(&DAT_0059c665, &DAT_0059c67b, &DAT_0059c691, &DAT_0059c6a7, 0x11a);
        T_SETSTATE(10, 2);
        T_SETSTATE(3, 0);
        T_CLEARWINDOW();
        T_SETSTATE(4, 0);
        g_gfx_zbuf = 0;
        g_render_mode = 0;
        T_SETSTATE(6, 0);
        T_SETSTATE(2, 0);
        g_render_ready = 0;
        DAT_008287d8 = 0;
        render_init_shade_tables();
        g_vmem = 0x400000;
        g_fpu_skip = 0;
        return;
    case 1:
    case 2:
        nfs4_setenv(&DAT_0059c6b8, &DAT_0059c6b6, 1);
        thrash_init_driver(DAT_0082879c);
        vid_install_backend_hooks();
        if (platform_init_glide_env() == 0)
            glide_failed(&DAT_0059c6c6, &DAT_0059c6dc, &DAT_0059c6f2, &DAT_0059c708, 0x136);
        T_SETSTATE(10, 2);
        T_CLEARWINDOW();
        T_SETSTATE(4, 1);
        g_gfx_zbuf = 1;
        g_render_mode = 1;
        T_SETSTATE(2, 0);
        T_SETSTATE(0x15, 4);
        g_render_ready = 1;
        DAT_008287d8 = 1;
        g_vmem = 0x800000;
        g_fpu_skip = 0;
        return;
    case 3:
        break;
    default:
        platform_fatal_msgbox(lang, 5);
        plat_exit();
        return;
    }
    /* driver 3: desktop must have at least 8 bits per pixel */
    if (sdly_desktop_bpp() < 8) {               /* spec R03 T09: SDL's desktop mode */
        MSGBOX_IAT(NULL, ((char **)&DAT_005be828)[lang], &DAT_0059c717, 0x30);
        plat_exit();
    }
    thrash_init_driver(DAT_0082879c);
    vid_install_backend_hooks();
    if (platform_init_glide_env() == 0)
        glide_failed(&DAT_0059c718, &DAT_0059c72e, &DAT_0059c744, &DAT_0059c75a, 0x15b);
    ((t_i1_fn)p_THRASH_selectdisplay)(DAT_008287a0);
    ((t_i3_fn)p_THRASH_setvideomode)(1, 2, 1);
    platform_probe_thrash_states();
    T_SETSTATE(10, 2);
    T_SETSTATE(0x68, 0);
    T_CLEARWINDOW();
    T_SETSTATE(4, 1);
    g_gfx_zbuf = 1;
    g_render_mode = 1;
    T_SETSTATE(6, 1);
    T_SETSTATE(2, 0);
    r = T_SETSTATE(0x15, 4);
    if (r != 0) {
        DAT_008287d8 = 1;
        g_render_ready = 1;
    } else {
        DAT_008287d8 = r;
        g_render_ready = 0;
    }
    about = ((t_about_fn)p_THRASH_about)();
    if ((*(unsigned int *)(about + 0x74) & 0xf) == 1) {
        g_vmem = 0x800000;
        return;
    }
    g_vmem = *(int *)(about + 0x70) / 2;
}

/* fatal start-up error: writes the code after the '#' of the localized "Warning #" caption (in the data segment!),
   shows the "files are corrupted" box and exits */
/* 0x504530 */
void platform_fatal_msgbox(int lang, int code)
{
    char *p = ((char **)&DAT_005be858)[lang];

    for (;; p++) {
        if (*p == '#')
            break;
        if (*p == '\0') {
            p = NULL;
            break;
        }
    }
    sprintf(p + 1, &DAT_0059c769, code);
    MSGBOX_IAT(NULL, ((char **)&DAT_005be840)[lang], ((char **)&DAT_005be858)[lang], 0x31);
    plat_exit();
}

/* warns when the THRASH texture memory (+0x70 of the THRASH_about struct) is below 2 MB; the original prints with
   fwprintf to the game's stdout stream (narrow format given to the wide function: original bug) */
/* 0x5045c0 */
void platform_warn_low_texture_ram(int lang)
{
    unsigned char *about = ((t_about_fn)p_THRASH_about)();
    int mem = *(int *)(about + 0x70);

    if (mem < 0x200000)
        fprintf((FILE *)NFS4_STDOUT, "%s: At %d %s\n\n",     /* DAT_0059c76c: "At %ld" */
                 ((char **)&DAT_005be888)[lang], mem, ((char **)&DAT_005be870)[lang]);
}

/* warns (MessageBox, Cancel exits) when free RAM + page file < 32 MB or free disk space < 1 MB */
/* 0x504640 */
void platform_check_system_resources(int lang)
{
    unsigned int ms[8];      /* MEMORYSTATUS */
    unsigned int avail;

    ms[0] = 0x20;
    sdly_GlobalMemoryStatus(ms);                /* spec R03 T09: from SDL_GetSystemRAM */
    avail = ms[3] + ms[5];   /* dwAvailPhys + dwAvailPageFile */
    if (avail < 0x2000000) {
        if (MSGBOX_IAT(NULL, ((char **)&DAT_005be8a0)[lang], ((char **)&DAT_005be8b8)[lang], 0x31) == 2)
            plat_exit();
    }
    if (fe_check_disk_free_space(0x100000) == 0) {
        if (MSGBOX_IAT(NULL, ((char **)&DAT_005be8d0)[lang], ((char **)&DAT_005be8e8)[lang], 0x31) == 2)
            plat_exit();
    }
}

/* __stdcall callback (ret 0x18, 6 stack args, passed as a pointer by platform_init): kinds 0 and 1 store the
   FOURCC 'DQMB' (0x424d5144) through the 6th arg; every kind returns 1 (the original also post-increments
   copies of its args for other kinds, which has no effect). The kind is the 4th stack arg, the output the 6th. */
/* 0x504720 */
int __stdcall platform_on_power_broadcast(void *a0, void *a1, int a2, int kind, int a4, unsigned int *out)
{
    (void)a0; (void)a1; (void)a2; (void)a4;
    if (kind == 0 || kind == 1)
        *out = 0x424d5144;
    return 1;
}

/* ---- Modern Patch start-up code (hand-written asm in the original; private register conventions) ---------- */
typedef unsigned int (__stdcall *GetPrivateProfileStringA_fn)(const char *, const char *, const char *, char *,
                                                               unsigned int, const char *);
typedef unsigned int (__stdcall *GetPrivateProfileIntA_fn)(const char *, const char *, int, const char *);
typedef unsigned int (__stdcall *GetPrivateProfileSectionA_fn)(const char *, char *, unsigned int, const char *);
typedef int   (__stdcall *SetEnvironmentVariableA_fn)(const char *, const char *);
typedef void *(__stdcall *GetCurrentProcess_fn)(void);

/* rt_copy_string_n_regs (0x566a8c): copies up to n bytes of src (NUL included) to dst; on the NUL it stops with
   the pointer ON the NUL and n not decremented for it. Returns the new dst; *n is the count left. */
static char *copy_n(char *dst, const char *src, int *n)
{
    char c;

    while (*n != 0) {
        c = *src++;
        *dst++ = c;
        if (c == 0)
            return dst - 1;
        (*n)--;
    }
    return dst;
}

/* rt_strlower_regs (0x566aac): tolower on each byte, NUL included */
static void str_lower(char *s)
{
    for (;; s++) {
        *s = (char)tolower((unsigned char)*s);
        if (*s == 0)
            break;
    }
}

/* [NFS4] Variant (0 if missing) -> g_variant; the value stays in EAX */
/* 0x5047a0 */
int platform_read_ini_variant(void)
{
    return g_variant = re_ini_get_int((&g_ini_nfs4), (&DAT_0059a768), 0);
}

/* [NFS4] OwnHeapLimitMb (default 64), clamped to 32..512 MB; returns bytes */
/* 0x5047c0 */
int platform_read_heap_limit(void)
{
    int mb = re_ini_get_int((&g_ini_nfs4), (&DAT_0059a758), 0x40);

    if (mb <= 0x20)
        mb = 0x20;
    if (mb >= 0x200)
        mb = 0x200;
    return mb << 20;
}

/* [NFS4] SingleProcAffinity: KERNEL32!SetProcessAffinityMask(GetCurrentProcess(), 1) when the export exists;
   [NFS4] NoMovies -> 0x825d54 */
static void read_affinity_and_nomovies(void)
{

    /* spec R03 T09 (D8): SingleProcAffinity is left out (the SDL timer needs the other cores; the sdl3 driver gave
       them back anyway); the key is still read */
    re_ini_get_int((&g_ini_nfs4), (&DAT_0059a730), 0);
    g_demo_blocked = re_ini_get_int((&g_ini_nfs4), (&DAT_0059a724), 0);
}

/* static build (spec R06, D2): the caller (main, seg129) is C */
/* 0x5047f8 */
void platform_read_ini_affinity_and_nomovies(void)
{
    read_affinity_and_nomovies();
}

int __stdcall render_talloc(int, int, int, int, int);
int __stdcall win_msg_handler_set(int, void *);
/* x87 start-up control word: finit, save the control word at 0x821560 (dword, copied to 0x821564 for
   platform_shutdown), clear precision and rounding bits and load it back */

/* start-up: window/video defaults, ini and THRASH driver settings, the game heap (>= 26 MB or fatal), DirectX and
   driver checks, video mode and view, message/keyboard hooks, timer, async I/O, input, the car database (fatal if
   it fails or is empty), records, config, audio, the network packet state and its thread, render hooks, and
   finally the x87 control word: finit, then precision and rounding bits cleared (24-bit precision, round to
   nearest) - the game runs its float code in that mode. Registers that the original leaves over from one call to
   the next are passed explicitly (they are noted at each call). */
/* 0x504898 */
void platform_init(void)
{
    unsigned int flags, bit;
    int heap;

    g_disp_w = 0x280;
    g_disp_h = 0x1e0;
    g_default_bpp = 0x10;
    (*(int *)&g_config) = 1;
    DAT_005bef98 = 1;
    DAT_005bef9c = 1;
    g_mode_cur = 1;
    plat_check_single_instance((&DAT_005bd084));
    platform_read_ini_variant();
    platform_load_thrash_ini();
    DAT_0082879c = (&g_driver_path);
    /* bsf: index of the lowest set bit of the THRASH type flags, 0 when none */
    flags = (*(unsigned int *)&g_render_flags);
    bit = 0;
    if (flags != 0)
        while (((flags >> bit) & 1) == 0)
            bit++;
    (*(unsigned int *)&DAT_008287bc) = bit;
    if (g_render_flags & 1)
        g_uv_table = (&DAT_005af96c);
    platform_check_system_resources(g_language);
    heap = heap_alloc_and_init(platform_read_heap_limit());
    DAT_00828820 = heap;
    if (heap < 0x19ce000)
        main_show_error_and_exit((&DAT_0059a5dc));
    platform_check_directx_and_load_driver(DAT_0082879c, g_language);
    fhandle_set_vtable(&DAT_005c59f4);
    platform_init_thrash_driver(DAT_008287bc, g_language);
    if (DAT_008287bc != 0)
        platform_warn_low_texture_ram(g_language);
    screen_set_video_mode(DAT_005bef9c);
    /* EDX = 0x10 is still the value loaded for screen_set_video_mode */
    DAT_005bef98 = screen_find_video_mode(DAT_005befa0, 0x10);
    screen_setup_view_rects();
    /* EDX = 0x3c (loaded before screen_setup_view_rects) and EBX = 0 (loaded before screen_find_video_mode) */
    screen_apply_view(&DAT_008539d0, 0x3c, 0);
    screen_set_clip_from_rect(&DAT_008539d0);   /* takes the address of the view rect */
    (*(unsigned int *)&g_k_depth_scale) = 0x3f800000;     /* 1.0f */
    (*(unsigned int *)&g_k_depth_bias) = 0;
    /* WM_POWERBROADCAST -> platform_on_power_broadcast; win_msg_handler_set (seg271) is stdcall */
    win_msg_handler_set(0x218, (void *)(uintptr_t)platform_on_power_broadcast);
    g_esc_exits = 0;
    timer_start(0x80);
    /* the original stores EDX after the call: the 0x80 it loaded for timer_start, which keeps EDX */
    g_timer_rate_hz = 0x80;                     /* timer rate (Hz) */
    win_install_keyboard_hook(1, NULL);
    /* EBX = 0 left from the keyboard hook call */
    async_init(0x14, 0x2000, 0);
    dinput_init();
    cardb_purge_user_car_dirs();
    if (cardb_load_all_cars() != 0)
        platform_fatal_msgbox(g_language, 6);
    if (cardb_get_count() == 0)
        platform_fatal_msgbox(g_language, 7);
    results_load_records();
    game_load_config_file();
    audio_query_flag_0x20000_wrapper();
    audio_init_system();
    audio_create_stream();
    packet_reset_state(1);
    /* EBX = 1 and ECX = -1 are loaded before packet_reset_state, which keeps them, for thread_create */
    thread_create(tick_worker_thread_loop, 0, 1, -1, &DAT_008287a4);
    if (g_render_flags & 1)
        mrc_set_show_flagged_polys(1);
    mrc_set_texture_alloc_hook((void *)(uintptr_t)render_talloc);    /* render_talloc */
    clip_init_recip_table();
    cc_fpu_game_cw(((short *)&g_cw_cur));
}

/* x87 reset + control word restore (finit; fldcw [0x821564]) as in the original's inline code */

/* 0x504b00 */
void platform_shutdown(void)
{
    cc_fpu_restore(((short *)&g_cw_saved));
    results_save_and_free_records();
    audio_free_stream_buffer();
    audio_shutdown();
    thread_terminate(&DAT_008287a4);
    win_remove_keyboard_hook();
    ffb_actuators_off();
    dinput_shutdown();
    fhandle_free_table();
    ((t_i0_fn)p_THRASH_restore)();
}

/* 0x504b50 */
int platform_get_flag_8287e4(void)
{
    return DAT_008287e4;
}

/* 0x504b60 */
int platform_return_zero(void)
{
    return 0;
}

/* DDRAW.DLL!SetAppCompatData(12, 0) when the export exists (DirectDrawLagFix) */
/* 0x504b70 */
void platform_set_ddraw_compat_data(void)
{
}

/* ThrashDriver string -> g_driver_dir: '/' becomes '\\', '@' ends the name; "name@N" also sets the display
   number 0x8287a0 = atoi(N). At most 51 bytes are copied (no NUL then). String in ESI (Modern Patch asm). */
void platform_parse_driver_string(const char *s);

/* 0x504b90 */
void platform_parse_driver_string(const char *s)
{
    char *d = (&g_driver_dir);
    int n = 0x34;
    char c;

    if (*s == 0)
        return;
    for (;;) {
        if (--n == 0)
            break;
        c = *s++;
        if (c == '/')
            c = '\\';
        if (c == '@')
            c = 0;
        *d++ = c;
        if (c == 0)
            break;
    }
    if (s[-1] == '@' && *s >= '0' && *s <= '9')
        DAT_008287a0 = atoi(s);
}

/* reads [NFS4] ThrashDriver (default "dx6"), builds <exe dir>\drivers\<driver>\thrash.ini in g_driver_path and
   reads from it [THRASH] Type (d = 8, v = 4, s = 1 -> 0x8287c0), FogSupport (-> 0x8287d4), DirectDrawLagFix,
   the [ENV] section (each name=value becomes an environment variable) and File; the DLL search directory becomes
   the driver's folder and g_driver_path ends as <exe dir>\drivers\<driver>\<File>. */
/* 0x504bdc */
void platform_load_thrash_ini(void)
{
    char drv[0x34], type[0x10], file[0x40];
    char env[0x2000];
    char *path = (&g_driver_path), *d, *name_end, *p, *name;
    int n, flags;
    char c;

    re_ini_get_string((&g_ini_nfs4), (&DAT_0059a770), (&DAT_0059a780), drv, 0x34);
#ifdef NFS4_HEADLESS
    /* the record and watch modes show the game as the normal build: its driver choice (review 1 of spec R07) */
    if (sdlp_hl_visible()) {
#endif
    /* the SDL build draws with the driver built into the exe and leaves [NFS4] ThrashDriver to the original, which
       shares nfs4.ini; [SDL] ThrashDll=<name> loads the DLL of drivers/<name>/ instead (spec R04, D1) */
    if (sdlp_cfg_str("ThrashDll", file, sizeof(file)) != NULL && file[0] != 0) {
        strncpy(drv, file, sizeof(drv) - 1);
        drv[sizeof(drv) - 1] = 0;
        sdly_thrash_set_driver(0, 1);
    } else {
        sdly_thrash_set_driver(1, 1);
    }
#ifdef NFS4_HEADLESS
    }
#endif
    str_lower(drv);
    platform_parse_driver_string(drv);
#ifdef NFS4_HEADLESS
    /* the headless SDL build: "null" is the null driver built into the exe (spec R10a D17; until then the DLL of
       drivers/null), "builtin" the video driver built in (spec R04, D6), any other the DLL of [NFS4] ThrashDriver;
       any driver but the null one draws with OpenGL on the hidden window */
    if (!sdlp_hl_visible()) {
        if (strcmp(drv, "null") == 0)
            sdly_thrash_set_null();
        else
            sdly_thrash_set_driver(strcmp(drv, "builtin") == 0, 1);
    }
#endif
    if (sdly_thrash_is_builtin()) {
        /* what the DLL's thrash.ini declares: Type=d3d, FogSupport=1; no [ENV], no DLL folder (spec R04, D10) */
        (*(int *)&g_render_flags) = 8;
        g_gfx_fog = 1;
        strcpy(path, "builtin");
        return;
    }

    n = (int)MODULE_PATH_IAT(NULL, path, 0xf0);
    d = path + n;
    n = 0x104 - n;
    while (*d != '\\') {            /* back to the last backslash of the exe path */
        d--;
        n++;
    }
    d++;
    n--;
    d = copy_n(d, (&DAT_0059a784), &n);             /* "drivers\\" */
    d = copy_n(d, (&g_driver_dir), &n);
    name_end = d + 1;                           /* just after the '\\' of "\\thrash.ini" */
    copy_n(d, (&DAT_0059a790), &n);                 /* "\\thrash.ini" */

    INI_STR_IAT((&g_ini_thrash), (&DAT_0059a7ac), NULL, type, 0x10, path);
    str_lower(type);
    flags = type[0] == 'd' ? 8 : type[0] == 'v' ? 4 : type[0] == 's' ? 1 : 0;
    (*(int *)&g_render_flags) = flags;
    g_gfx_fog = INI_INT_IAT((&g_ini_thrash), (&DAT_0059a7b4), 0, path) != 0;
    if (INI_INT_IAT((&g_ini_thrash), (&DAT_0059a7c0), 0, path) != 0)
        platform_set_ddraw_compat_data();

    if (INI_SECTION_IAT((&DAT_0059a7d4), env, 0x2000, path) != 0) {
        p = env;
        while (*p != 0) {
            name = p;
            do {
                c = *p++;
            } while (c != '=' && c != 0);
            if (c == 0)                 /* no '=': skip the entry */
                continue;
            p[-1] = 0;
            sdly_SetEnvironmentVariableA(name, p);
            while (*p++ != 0)
                ;
        }
    }

    INI_STR_IAT((&g_ini_thrash), (&DAT_0059a7a4), NULL, file, 0x40, path);
    str_lower(file);
    *name_end = 0;                              /* <exe dir>\drivers\<driver>\ */
    platform_set_dll_directory(path);
    n = (int)(path + 0x103 - name_end);
    copy_n(name_end, file, &n);
}

/* reads the Desktop shell folder path from the registry into 0x828690 (key left open: original leak); returns the buffer */
/* 0x504dd0 */
char *platform_get_desktop_dir(void)
{
    unsigned int len = 0x104;

    memset(&DAT_00828690, 0, 0x104);
    (void)len;
    sdlf_desktop_dir(&DAT_00828690, 0x104);     /* spec R03 T09 (D10): SDL_GetUserFolder */
    return &DAT_00828690;
}

/* probes the installed DirectDraw: 0 none/failed, 1 no IDirectDraw2, 3 no 2nd interface on a surface, 5 full (DirectX 6) */
/* 0x504e40 */
int platform_probe_ddraw_level(void)
{
    typedef int (__stdcall *create_fn)(void *, void **, void *);
    typedef int (__stdcall *qi_fn)(void *, void *, void **);
    typedef int (__stdcall *rel_fn)(void *);
    typedef int (__stdcall *coop_fn)(void *, void *, unsigned int);
    typedef int (__stdcall *surf_fn)(void *, void *, void **, void *);
    /* spec R03 T09 (D8): no DirectDraw in the SDL build; the answer of a machine with DirectX 6 or later */
    return 5;
}

/* sets the Glide/3dfx environment variables, starts the video mode and the platform layer (timer, memory, keyboard,
   mouse); returns 1 when the video system is up */
/* 0x505090 */
int platform_init_glide_env(void)
{
    int saved;

    thread_init_main_info();
    if (g_vid_state == 0) {
        nfs4_setenv(&DAT_0059c8ab, &DAT_0059c8aa, 1);
        nfs4_setenv(&DAT_0059c8bc, &DAT_0059c8bb, 1);
        nfs4_setenv(&DAT_0059c8d6, &DAT_0059c8d4, 1);
        nfs4_setenv(&DAT_0059c8eb, &DAT_0059c8e9, 1);
        nfs4_setenv(&DAT_0059c8fa, &DAT_0059c8f8, 1);
        if (getenv(&DAT_0059c909) != NULL) {
            nfs4_setenv(&DAT_0059c915, &DAT_0059c914, 1);
        } else if (getenv(&DAT_0059c920) != NULL) {
            nfs4_setenv(&DAT_0059c92e, &DAT_0059c92d, 1);
        }
        if (getenv(&DAT_0059c93b) != NULL) {
            nfs4_setenv(&DAT_0059c947, &DAT_0059c946, 1);
        } else if (getenv(&DAT_0059c952) != NULL) {
            nfs4_setenv(&DAT_0059c960, &DAT_0059c95f, 1);
        }
        if (getenv(&DAT_0059c96d) != NULL) {
            nfs4_setenv(&DAT_0059c979, &DAT_0059c978, 1);
        } else if (getenv(&DAT_0059c984) != NULL) {
            nfs4_setenv(&DAT_0059c992, &DAT_0059c991, 1);
        }
        if (getenv(&DAT_0059c99f) != NULL) {
            nfs4_setenv(&DAT_0059c9ab, &DAT_0059c9aa, 1);
        } else if (getenv(&DAT_0059c9b5) != NULL) {
            nfs4_setenv(&DAT_0059c9c3, &DAT_0059c9c2, 1);
        }
        nfs4_setenv(&DAT_0059c9d1, &DAT_0059c9cf, 0);
        nfs4_setenv(&DAT_0059c9ed, &DAT_0059c9eb, 0);
        vid_set_mode(g_disp_w, g_disp_h, g_default_bpp);
    }
    if (g_vid_state == 0)
        return 0;
    vid_set_palette_conv(0, 0x100, &DAT_005c5a28);
    timer_start(g_timer_rate_hz);
    cpu_detect_features();
    saved = (*(int *)&g_heap_default_flags);
    (*(int *)&g_heap_default_flags) = 0x10;
    plat_init_state_block();
    fhandle_init_table();
    (*(int *)&g_heap_default_flags) = saved;
    if (DAT_005c390c == 0)
        mouse_init_limits();
    kbd_init_raw();
    kbd_detect_nec_keyboard();
    plat_set_poll_callback((void *)(uintptr_t)kbd_get_char_pass);
    aio_init(0, 0, 0);
    mem_install_verify_hook();
    return 1;
}

/* 0x505320 */
int platform_is_variant_0(void)
{
    return g_variant == 0;
}

/* 0x505340 */
int platform_is_variant_1(void)
{
    return g_variant == 1;
}

/* 0x505360 */
int platform_is_variant_2(void)
{
    return g_variant == 2;
}

/* 0x505380 */
int platform_is_variant_4(void)
{
    return g_variant == 4;
}

/* 0x5053a0 */
int platform_is_variant_5(void)
{
    return g_variant == 5;
}

/* 0x5053c0 */
int platform_is_variant_6(void)
{
    return g_variant == 6;
}

/* 0x5053e0 */
int platform_is_variant_7(void)
{
    return g_variant == 7;
}
