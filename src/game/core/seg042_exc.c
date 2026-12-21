/* seg042: exception handling helpers (SEH message text: code names, register dump, filter). */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include "plat_win32.h"
#include "sdl_plat.h"

/* The two guarded functions of the original use Watcom C structured exception handling (try/except blocks: a
   __TryInit frame in FS:[0], a filter, __Except). Their original
   filters and except blocks are code fragments of this module, not functions: 0x453988 (filter) and
   exc_log_and_fatal 0x4539c0 (block) for exc_call_guarded, 0x453d79 (filter) and exc_pop_frame_stub 0x453da0
   (block) for exc_set_error_mode_guarded. */
typedef LONG (__stdcall *UnhandledExceptionFilter_fn)(EXCEPTION_POINTERS *);
typedef UINT (__stdcall *SetErrorMode_fn)(UINT);


/* spec R03 T12 (D4): the guard is the platform's (src/platform/sdl_win32.c; since spec R08a T06 a frame of its own in
   the SEH chain with setjmp/longjmp); the game builds the report and handles the crash as before */
static int guard_report(void *ep, int uef, int is_break)
{
    return exc_build_message_filter((void **)ep, uef, is_break);
}

static void guard_crash(void)
{
    FILE *f;

    f = nfs4_fopen(&DAT_0059357c, &DAT_00593578);
    if (f != NULL) {
        fputs((&g_exc_msg), f);
        fflush(f);
        fclose(f);
    }
    g_dbg_output = 0;
    fatal_error(&DAT_00593588, (&g_exc_msg));
}

static void call_guarded(void *fn)
{
    sdlw_call_guarded((void (*)(void))fn, guard_report, guard_crash);
}

/* static build (spec R06, D2): the caller (seg129) is C and is told that every register may change
   (#pragma aux ... modify there), in place of the shim */
/* 0x453950 */
void exc_call_guarded(void *fn)
{
    call_guarded(fn);
}

/* spec R06 T04 (D3): the scope tables of the original guards (0x5b0800, 0x5b0806, read only by the original code of
   exc_call_guarded and exc_set_error_mode_guarded, now C) still point at their filters 0x453988 and 0x453d79;
   that code and the old runtime's frame handler behind it are dead in the static build: the pointers lead here */
/* 0x453988 */
void exc_dead_filter_453988(void)
{
    re_dead_code(0x453988);
}

/* 0x453d79 */
void exc_dead_filter_453d79(void)
{
    re_dead_code(0x453d79);
}

/* Win32 exception code -> name; unknown codes are formatted into g_exc_name_buf */
/* 0x453a10 */
char *exc_get_code_name(unsigned int code)
{
    switch (code) {
    case 0x80000002: return &DAT_005935d8; /* EXCEPTION_DATATYPE_MISALIGNMENT */
    case 0x80000003: return &DAT_005935c0; /* EXCEPTION_BREAKPOINT */
    case 0x80000004: return &DAT_00593794; /* EXCEPTION_SINGLE_STEP */
    case 0xc0000006: return &DAT_005936e4; /* EXCEPTION_IN_PAGE_ERROR */
    case 0xc000001d: return &DAT_005936c4; /* EXCEPTION_ILLEGAL_INSTRUCTION */
    case 0xc0000025: return &DAT_00593754; /* EXCEPTION_NONCONTINUABLE_EXCEPTION */
    case 0xc0000026: return &DAT_00593734; /* EXCEPTION_INVALID_DISPOSITION */
    case 0xc000008c: return &DAT_005935a0; /* EXCEPTION_ARRAY_BOUNDS_EXCEEDED */
    case 0xc000008d: return &DAT_005935f8; /* EXCEPTION_FLT_DENORMAL_OPERAND */
    case 0xc000008e: return &DAT_00593618; /* EXCEPTION_FLT_DIVIDE_BY_ZERO */
    case 0xc000008f: return &DAT_00593638; /* EXCEPTION_FLT_INEXACT_RESULT */
    case 0xc0000090: return &DAT_00593658; /* EXCEPTION_FLT_INVALID_OPERATION */
    case 0xc0000091: return &DAT_00593678; /* EXCEPTION_FLT_OVERFLOW */
    case 0xc0000092: return &DAT_00593690; /* EXCEPTION_FLT_STACK_CHECK */
    case 0xc0000093: return &DAT_005936ac; /* EXCEPTION_FLT_UNDERFLOW */
    case 0xc0000094: return &DAT_005936fc; /* EXCEPTION_INT_DIVIDE_BY_ZERO */
    case 0xc0000095: return &DAT_0059371c; /* EXCEPTION_INT_OVERFLOW */
    case 0xc0000096: return &DAT_00593778; /* EXCEPTION_PRIV_INSTRUCTION */
    case 0xc00000fd: return &DAT_005937ac; /* EXCEPTION_STACK_OVERFLOW */
    }
    sprintf((&g_exc_name_buf), "Unknown exception code %08X", code);
    return (&g_exc_name_buf);
}

/* append segment/integer/control register dumps of a CONTEXT to g_exc_msg (each part only if its ContextFlags are set) */
/* 0x453b90 */
void exc_format_registers(unsigned int *context)
{
    /* x86-64 (spec R09b): the CONTEXT of the x86-64 has another layout than the original's (it read the i386 offsets);
       the same three parts by the members, with the 64-bit registers */
    CONTEXT *c = (CONTEXT *)context;

#if defined(__aarch64__) && !defined(_WIN32)
    /* ARM64 (spec R11a T02): no segments; its registers, four per line */
    int i;

    if (c->ContextFlags & CONTEXT_INTEGER)
        for (i = 0; i < 31; i++)
            sprintf((&g_exc_msg) + strlen((&g_exc_msg)), "X%d=%016llX%s", i, (unsigned long long)c->X[i],
                    i % 4 == 3 || i == 30 ? "\n" : "  ");
    if (c->ContextFlags & CONTEXT_CONTROL)
        sprintf((&g_exc_msg) + strlen((&g_exc_msg)), "Pc=%016llX  Sp=%016llX  Cpsr=%08X\n",
                (unsigned long long)c->Pc, (unsigned long long)c->Sp, c->Cpsr);
#else
    if (c->ContextFlags & CONTEXT_SEGMENTS)
        sprintf((&g_exc_msg) + strlen((&g_exc_msg)), "CS=%04X  DS=%04X  ES=%04X  FS=%04X  GS=%04X\n",
                c->SegCs, c->SegDs, c->SegEs, c->SegFs, c->SegGs);
    if (c->ContextFlags & CONTEXT_INTEGER)
        sprintf((&g_exc_msg) + strlen((&g_exc_msg)), "RDI=%016llX  RSI=%016llX  RAX=%016llX  RBX=%016llX\n"
                "RCX=%016llX  RDX=%016llX\n", (unsigned long long)c->Rdi, (unsigned long long)c->Rsi,
                (unsigned long long)c->Rax, (unsigned long long)c->Rbx, (unsigned long long)c->Rcx,
                (unsigned long long)c->Rdx);
    if (c->ContextFlags & CONTEXT_CONTROL)
        sprintf((&g_exc_msg) + strlen((&g_exc_msg)), "Rip=%016llX  Rbp=%016llX  Rsp=%016llX  SS=%04X\n",
                (unsigned long long)c->Rip, (unsigned long long)c->Rbp, (unsigned long long)c->Rsp, c->SegSs);
#endif
}

/* SEH filter: p3 != 0 -> second pass (-1 if p2 else 0); otherwise build the report text, return p2 != 0 */
/* 0x453c90 */
int exc_build_message_filter(void **exc_ptrs, int p2, int p3)
{
    EXCEPTION_RECORD *rec;             /* by its members: on x86-64 ExceptionInformation lies at +0x20 (spec R09b) */
    unsigned int code;

    if (p3 != 0) {
        if (p2 == 0)
            return 0;
        return -1;
    }
    (&g_exc_msg)[0] = 0;
    rec = (EXCEPTION_RECORD *)exc_ptrs[0];
    code = rec->ExceptionCode;
    if (code == 0xc0000005) {
        sprintf((&g_exc_msg), "EXCEPTION_ACCESS_VIOLATION: %s attempted @0x%08X\n",
                rec->ExceptionInformation[0] ? "write" : "read", (unsigned int)rec->ExceptionInformation[1]);
    } else {
        sprintf((&g_exc_msg), "%s \n", exc_get_code_name(code));
    }
    exc_format_registers((unsigned int *)exc_ptrs[1]);
    if (p2 == 0)
        return 0;
    return 1;
}

static void set_error_mode_guarded(void)
{
    g_dbg_break = sdlw_error_mode_probe();      /* spec R03 T12 (D4): the platform's */
}

/* static build (spec R06, D2): as exc_call_guarded */
/* 0x453d30 */
void exc_set_error_mode_guarded(void)
{
    set_error_mode_guarded();
}
