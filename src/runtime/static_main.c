/* static_main.c: main() of the own PE (static build, stage 2c).

   The exe starts in the Open Watcom runtime: its startup (linked by wlink, system nt_win) sets up the OW
   heap, stdio, argv, FPU, threads and exception filter, then calls this main(). Since stage 2b the stateful
   entry points of the game's Watcom 11 C library go to OW's (since spec R08a through src/runtime/nfs4_libc.c), so
   the original start-up of that runtime (entry 0x55a480 -> __NTMain -> __CMain) is no longer needed: main() sets
   the few things it prepared that the game still uses, then calls the game's main() directly.
   What and why: docs/history.md (the static build). */
#include <stdlib.h>
#include <stdint.h>

/* a global of nfs4.exe by its original address: src/data/nfs4_data.c is placed by the linker (stage 3d), with
   original address 0x58f000 at nfs4_data_org (the same as NFS4_VA in src/include/re.h) */
extern char nfs4_data_org[];
#define G(type, addr)   (*(type *)((uintptr_t)nfs4_data_org - 0x58f000UL + (uintptr_t)(addr)))
/* a pointer word of the block: on x86-64 with the layout of the R09b (D21/D31) it lives in the mirror nfs4_data_ptr,
   at twice its offset (src/data/nfs4_data_ptr.c) */
extern void *nfs4_data_ptr[];
#define GP(type, addr)  (*(type *)((uintptr_t)nfs4_data_ptr + 2 * ((uintptr_t)(addr) - 0x58f000UL)))

/* Thread data of the old runtime. What is left of it (errno setters on math/strtol error paths, the C++
   exception runtime) reaches its thread data through the hook [0x5c5f4c]; the file already holds the
   single-thread version (0x560afc), which returns [0x9eed3c]. The original start-up pointed that at a
   zeroed block of [0x5c8e54] = 0xf4 bytes on the main stack. */
#define OLD_TD_SIZE     G(unsigned int, 0x5c8e54)
#define OLD_TD_PTR      GP(void *, 0x9eed3c)
static unsigned char old_thread_data[0x200];

/* FPU control word of the game: its start-up does fninit + fldcw [0x5c7ae8] (0x127f). The OW start-up leaves
   0x027f: same precision (53 bits), rounding and masks; only bit 12 differs (ignored since the 387). In the product
   the word is only the precision mode of cc.h (spec A07 D1), and this is its variable. */
#include "cc.h"
#ifndef CC_X87
__thread int cc_prec24;
int cc_prec24_off;
#endif

/* the only initializer of the game in the runtime's XI table: netmenu_set_flag_ptr (0x47c1f0, seg070.c), and
   int main(int argc, char **argv) of the game (0x4f7de0: game_main, seg129.c). Stage 3c: called
   directly, not through the jmp at their original entries (the original code is going away). */
void netmenu_set_flag_ptr(void);
int game_main(int argc, char **argv);
#define call_game_init()            netmenu_set_flag_ptr()
#define call_game_main(argc, argv)  game_main(argc, argv)

/* Fault log (stage 3c): access violations, illegal instructions and breakpoints go to nfs4_static.log (EIP,
   fault address, top of the stack), first chance, then the search goes on as usual. With the original code
   gone (mkstatic.py --nocode: 0x401000-0x58f000 reserved without access), anything that still runs or reads
   it shows up here. At most LOG_MAX entries. */
#define LOG_MAX 64
#ifdef NFS4_HEADLESS
#include "headless.h"                           /* headless mode (HEADLESS=1 bash tools/build.sh) */
#endif
#include "sdl_plat.h"                           /* SDL build (SDL=1 bash tools/build.sh) */

void fatal_error(char *fmt, ...);              /* seg001 */

/* spec R06 T04 (D3, src/include/re.h): a pointer of the data to code proven dead and taken out of the build */
void re_dead_code(unsigned int addr)
{
    sdlp_log("re_dead_code: 0x%06x", addr);
    fatal_error("re_dead_code: 0x%06x", addr);
}

void nfs4_data_ptr_init(void);                  /* src/data/nfs4_data_ptr.c */

int main(int argc, char **argv)
{
#ifdef NFS4_HEADLESS
    hl_reserve_low();                           /* spec R09b T02 (D23): first, before anything allocates */
#endif
    nfs4_data_ptr_init();                       /* the initialized part of the block (spec A05) and its pointers,
                                                   in the mirror (spec R09b D31): nothing reads the block before */
    if (OLD_TD_SIZE > sizeof(old_thread_data))
        return 3;                               /* the image is not the expected nfs4.exe */
    sdlw_fault_log_install();                   /* R03 T12: the Win32 part of the platform */
    cc_fpu_set_cw(G(unsigned short, 0x5c7ae8));
    OLD_TD_PTR = old_thread_data;
    /* argc/argv: the runtime's own copies (0x9ed630/34), the ones __CMain passed to main (0xa1e340/44),
       and the copies the game reads (0x9ed638/3c: win_init, seg319) */
    G(int, 0x9ed630) = G(int, 0xa1e340) = G(int, 0x9ed638) = argc;
    GP(char **, 0x9ed634) = GP(char **, 0xa1e344) = GP(char **, 0x9ed63c) = argv;
    G(unsigned char, 0x9e6cb4) |= 2;            /* XI 0x55a4f4: flag of the C++ runtime */
    /* R03 T04: the game's critical sections are SDL mutexes (src/include/platform/plat_sys.h); the assembly of seg217 left in
       orig_entries.asm (until R06) still enters and leaves them through these two import slots */
    GP(void *, 0x58f4f0) = (void *)sdlt_cs_enter_std;   /* EnterCriticalSection */
    GP(void *, 0x58f5d0) = (void *)sdlt_cs_leave_std;   /* LeaveCriticalSection */
    sdlf_set_exe_path(argv[0]);                 /* R03 T08: GetModuleFileNameA of the platform */
#ifdef NFS4_HEADLESS
    hl_init();
#endif
#ifndef CC_X87
    /* spec A07 D3, D8: only to compare, as the physics, and with it the replays, is another one without the mode */
    cc_prec24_off = sdlp_cfg_int("Precision24", 1) == 0;
    if (cc_prec24_off)
        sdlp_log("fpu: [SDL] Precision24=0: the simulation without the 24-bit precision of the original");
#endif
    call_game_init();
    return call_game_main(argc, argv);          /* the OW start-up calls exit() with it, like __CMain */
}
