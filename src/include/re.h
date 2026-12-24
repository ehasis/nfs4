/* re.h: what the recompiled code keeps of the original's addresses (spec R07: the static SDL build is the only one;
   nfs4re.dll, the difftest and their shims went with the compatibility with the original, tag compat-original).

   A comment with the address, (slash-star) 0xaddr (star-slash), on the line right before the definition of a recompiled function says which address of
   nfs4.exe it stands for (a function, or a code fragment the original reaches by address, spec R06). Only for the
   reader, names.tsv, decomp/ and Ghidra: no tool reads it. Until spec R08a T05 these were marker macros read by
   tools/gen_re.py (git history; until R07 they also made the hook table of nfs4re.dll); the data and code
   references became plain C in T04 (below). */
#ifndef RE_H
#define RE_H
#include <stdint.h>

/* spec R06 T05: an import of the game called through its slot of the import table, IAT_<name> (datasyms.tsv),
   which is what the import thunks of the original (jmp dword ptr [slot], 0x58e8xx) did; cast it to the function
   type at the call. The slot is read at every call, as by the thunk. */
#define RE_IAT(name)    (*(void **)&IAT_##name)
/* spec R06 T04 (D3): code proven dead and taken out of the build; a pointer of the game's data that still names it
   goes to a function of a code fragment (spec R06) that calls this (src/runtime/static_main.c): log and fatal_error */
void re_dead_code(unsigned int addr);

/* The data of nfs4.exe (src/data/nfs4_data.c, .idata/.data/.bss in their original layout) is placed by the linker,
   not at the original addresses; nfs4_data_org is original address 0x58f000. The block is a struct with a field per
   name (nfs4_data_struct.h, made by tools/gen_data.py until spec R08a), and nfs4_data.h reads the names as fields
   (nfs4_data_fields.h). A raw address (NFS4_VA, DATA) does not compile: every datum goes through its name.
   A datum chosen at run time (a table of addresses, a helper that takes one; stage 3d-3b) is the address of the
   field as a number, (uintptr_t)&name, read or written through a cast, (*(type *)(r)); arithmetic on it
   (r + i * 0x50) moves inside the datum. The address of a recompiled function as a value (callbacks, function
   tables) is (uintptr_t)name, the function itself, like the pointers in the data (src/data/nfs4_data.c). Until
   spec R08a T04 these went through macros of this file (git history); their types (R09, 64 bits) are still the 32-bit
   integer. */
struct nfs4_data_t;
extern struct nfs4_data_t nfs4_data_org;
#define NFS4_VA(addr)       NFS4_VA_not_in_the_static_build(addr)
#define DATA(type, addr)    (*(type *)NFS4_VA(addr))

/* the game's stdout: the one of the system's C library (needs <stdio.h>) */
#define NFS4_STDOUT         ((void *)stdout)

/* the inline assembly (cc_fistp, the x87 control word...): the compiler layer (spec R08a) */
#include "cc.h"

/* the places with a pointer in objects of fixed layout, for x86-64 (PSLOT, PF, PSIZE: spec R09b) */
#include "ptr64.h"

/* Hooks of the headless build's deterministic clock (src/headless/headless.c, NFS4H_DET=1): the game's time only moves
   where the main thread waits for it. HL_IDLE() in a loop that waits on the clock, HL_FRAME(n) once per frame of a
   loop that does not wait (n ticks of 128 Hz), HL_ADVANCE_MS(ms) where the game sleeps for real. Empty in every
   other build (the code is the same as without them). HL_AIO_BEGIN/END bracket one request of an aio worker,
   callback included: with the deterministic clock every request finishes before the clock moves (headless.c).
   HL_STREAM_CREATED(s) registers a stream of seg168 for the probe of spec A01 (its state goes to the log on a
   clock fallback, the watchdog, a failed check and the script's dump). */
#ifdef NFS4_HEADLESS
extern int hl_det;
void hl_idle(void);
void hl_frame(int ticks);
void hl_advance_ms(int ms);
void hl_aio_begin(void);
void hl_aio_end(void);
void hl_stream_created(void *stream);
void hl_stream_ev(int code, void *stream, intptr_t a, intptr_t b, intptr_t c);
void hl_stress_here(void);
void hl_sim_tick(void);
#define HL_IDLE()           hl_idle()
#define HL_FRAME(n)         hl_frame(n)
#define HL_ADVANCE_MS(ms)   hl_advance_ms(ms)
#define HL_AIO_BEGIN()      hl_aio_begin()
#define HL_AIO_END()        hl_aio_end()
#define HL_STREAM_CREATED(s) hl_stream_created(s)
/* one event of seg168 into the probe's ring (spec A01 T03): a letter, the stream and three values */
#define HL_STREAM_EV(code, s, a, b, c) hl_stream_ev((code), (void *)(s), (intptr_t)(a), (intptr_t)(b), (intptr_t)(c))
/* a point of the stress mode (NFS4H_STRESS) inside a known race window (spec A01); nothing without it */
#define HL_STRESS_POINT()   hl_stress_here()
/* before every simulation tick: a stop of the debugging channel (src/headless/hl_debug.c, spec A14) */
#define HL_SIM_TICK()       hl_sim_tick()
#else
#define HL_IDLE()           ((void)0)
#define HL_FRAME(n)         ((void)0)
#define HL_ADVANCE_MS(ms)   ((void)0)
#define HL_AIO_BEGIN()      ((void)0)
#define HL_AIO_END()        ((void)0)
#define HL_STREAM_CREATED(s) ((void)0)
#define HL_STREAM_EV(code, s, a, b, c) ((void)0)
#define HL_STRESS_POINT()   ((void)0)
#define HL_SIM_TICK()       ((void)0)
#endif

#endif
