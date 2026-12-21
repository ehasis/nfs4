/* plat_cc.h (spec R10a T02): the calling convention keywords of the Win32 code (__stdcall, __cdecl) are empty
   outside Windows, where x86-64 has a single convention (the System V ABI); on Win64 they are already ignored. The
   headers of the platform (plat_sys.h, plat_net.h, plat_ini.h, plat_win32.h, sdl_plat.h) and cc.h include this one. */
#ifndef PLAT_CC_H
#define PLAT_CC_H
#ifndef _WIN32
#define __stdcall
#define __cdecl
#endif

/* The order of the memory between threads that share data by a plain flag or pointer, without a lock (spec R11a T07).
   x86 shows the writes of a thread to the others in their order, and the game was written on that; ARM64 does not.
   MEM_PUBLISH goes before the write of the flag: what was written (and read) before it is done. MEM_CONSUME goes after
   the read of the flag: what is read after it is read after it. On x86-64 they have no instruction, and only keep the
   compiler from moving the accesses across them (review 1) */
#ifdef __aarch64__
#define MEM_PUBLISH()   __atomic_thread_fence(__ATOMIC_RELEASE)
#define MEM_CONSUME()   __atomic_thread_fence(__ATOMIC_ACQUIRE)
#else
#define MEM_PUBLISH()   __atomic_signal_fence(__ATOMIC_SEQ_CST)
#define MEM_CONSUME()   __atomic_signal_fence(__ATOMIC_SEQ_CST)
#endif
#endif
