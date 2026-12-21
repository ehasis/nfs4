/* plat_win32.h (spec R10a T02, D11): the types, constants and structures of the Win32 headers that the game code
   uses, on every system, in the sizes and layouts of Win64. Until spec R10a the generated nfs4_funcs.h and 25
   segments included <windows.h>; the game's system calls already went to the platform layer (plat_sys.h, spec R03),
   so what is left of Win32 in the game is these names:
   - the handles (HANDLE, HMODULE, HWND) as pointers, FARPROC, and the integers (BOOL, BYTE, WORD, DWORD, LONG, UINT)
     in their Win32 sizes (DWORD and LONG are 32 bits: unsigned long and long of Win64, unsigned int and int here, the
     same machine type);
   - CRITICAL_SECTION as the Win64 block of 40 bytes: the game keeps its critical sections in a pool of them, and the
     platform keeps an SDL mutex in its first bytes (src/platform/sdl_thread.c);
   - EXCEPTION_RECORD, CONTEXT and EXCEPTION_POINTERS with the members seg042 reads (exc_build_message_filter,
     exc_format_registers), at their Win64 offsets: on Windows the platform hands it the system's records, elsewhere
     it builds them from a signal (src/platform/sdl_posix.c);
   - MSG and LPCOMMPROP of the dead modem code (seg327), and __int64.
   Never include <windows.h> in a file that includes this one. */
#ifndef PLAT_WIN32_H
#define PLAT_WIN32_H
#include "plat_cc.h"
#include <stddef.h>
#include <stdint.h>
#ifndef _WIN32
#include <alloca.h>                 /* the mingw headers declare alloca in <malloc.h>, glibc in <alloca.h> */
#endif

#ifndef __int64
#define __int64 long long
#endif

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef int LONG;
typedef unsigned int UINT;
typedef BYTE *LPBYTE;
typedef void *LPVOID;
typedef void *HANDLE;
typedef void *HMODULE;
typedef void *HWND;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t (*FARPROC)();

/* the critical section: Win64's RTL_CRITICAL_SECTION (40 bytes) */
typedef struct _RTL_CRITICAL_SECTION {
    void *DebugInfo;
    LONG LockCount;
    LONG RecursionCount;
    HANDLE OwningThread;
    HANDLE LockSemaphore;
    uintptr_t SpinCount;
} CRITICAL_SECTION, *LPCRITICAL_SECTION;

/* the exception record and the register context of x86-64 (winnt.h), with the members up to Rip */
typedef struct _EXCEPTION_RECORD {
    DWORD ExceptionCode;
    DWORD ExceptionFlags;
    struct _EXCEPTION_RECORD *ExceptionRecord;
    void *ExceptionAddress;
    DWORD NumberParameters;
    uintptr_t ExceptionInformation[15];
} EXCEPTION_RECORD;

#if defined(__aarch64__) && !defined(_WIN32)
/* ARM64 (spec R11a T02): the registers of its own, as in the CONTEXT of Windows on ARM64, up to Pc */
#define CONTEXT_ARM64       0x00400000
#define CONTEXT_CONTROL     (CONTEXT_ARM64 | 0x1)
#define CONTEXT_INTEGER     (CONTEXT_ARM64 | 0x2)

typedef struct _CONTEXT {
    DWORD ContextFlags;
    DWORD Cpsr;
    uint64_t X[31];                 /* X[29] the frame pointer, X[30] the link register */
    uint64_t Sp;
    uint64_t Pc;
} CONTEXT;
#define CONTEXT_PC(c)       ((c)->Pc)
#define CONTEXT_SP(c)       ((c)->Sp)
#else
#define CONTEXT_AMD64       0x00100000
#define CONTEXT_CONTROL     (CONTEXT_AMD64 | 0x1)
#define CONTEXT_INTEGER     (CONTEXT_AMD64 | 0x2)
#define CONTEXT_SEGMENTS    (CONTEXT_AMD64 | 0x4)

typedef struct _CONTEXT {
    uint64_t P1Home, P2Home, P3Home, P4Home, P5Home, P6Home;
    DWORD ContextFlags;
    DWORD MxCsr;
    WORD SegCs, SegDs, SegEs, SegFs, SegGs, SegSs;
    DWORD EFlags;
    uint64_t Dr0, Dr1, Dr2, Dr3, Dr6, Dr7;
    uint64_t Rax, Rcx, Rdx, Rbx, Rsp, Rbp, Rsi, Rdi;
    uint64_t R8, R9, R10, R11, R12, R13, R14, R15;
    uint64_t Rip;
} CONTEXT;                          /* the rest of Win64's CONTEXT (the floating point state) is not read */
#define CONTEXT_PC(c)       ((c)->Rip)
#define CONTEXT_SP(c)       ((c)->Rsp)
#endif

typedef struct _EXCEPTION_POINTERS {
    EXCEPTION_RECORD *ExceptionRecord;
    CONTEXT *ContextRecord;
} EXCEPTION_POINTERS;

/* the modem code of seg327 (dead in the SDL build): the shape of its message loop and of GetCommProperties */
typedef struct { LONG x, y; } POINT;
typedef struct tagMSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
    DWORD lPrivate;
} MSG;
typedef void *LPCOMMPROP;

/* the Win64 layouts */
_Static_assert(sizeof(CRITICAL_SECTION) == 40, "CRITICAL_SECTION");
_Static_assert(offsetof(EXCEPTION_RECORD, ExceptionAddress) == 0x10, "EXCEPTION_RECORD");
_Static_assert(offsetof(EXCEPTION_RECORD, ExceptionInformation) == 0x20, "EXCEPTION_RECORD");
#ifdef CONTEXT_AMD64
_Static_assert(offsetof(CONTEXT, ContextFlags) == 0x30, "CONTEXT");
_Static_assert(offsetof(CONTEXT, SegCs) == 0x38, "CONTEXT");
_Static_assert(offsetof(CONTEXT, SegSs) == 0x42, "CONTEXT");
_Static_assert(offsetof(CONTEXT, Rax) == 0x78, "CONTEXT");
_Static_assert(offsetof(CONTEXT, Rdi) == 0xb0, "CONTEXT");
_Static_assert(offsetof(CONTEXT, Rip) == 0xf8, "CONTEXT");
#else
_Static_assert(offsetof(CONTEXT, Pc) == 0x108, "CONTEXT");
#endif
_Static_assert(sizeof(MSG) == 48, "MSG");

#endif
