/* plat_sigctx.h (spec R11a T02): the registers in the context of a signal, by processor, for the handlers of
   src/platform/sdl_posix.c and src/headless/hl_posix.h, and the read of an address that may be bad (process_vm_readv). Linux (x86-64 and ARM64), outside Windows only; the including file
   defines _GNU_SOURCE before its first header. */
#ifndef PLAT_SIGCTX_H
#define PLAT_SIGCTX_H
#include <signal.h>
#include <stdint.h>
#include <sys/uio.h>
#include <ucontext.h>
#include <unistd.h>

#if defined(__x86_64__)

#define SIGCTX_PC(uc)   ((uint64_t)(uc)->uc_mcontext.gregs[REG_RIP])
#define SIGCTX_SP(uc)   ((uint64_t)(uc)->uc_mcontext.gregs[REG_RSP])

/* what a memory fault was doing, as ExceptionInformation[0] of Windows: 0 a read, 1 a write, 8 an instruction fetch
   (the error code of the page fault: bit 1 a write, bit 4 an instruction fetch) */
static inline unsigned int sigctx_access(const ucontext_t *uc)
{
    greg_t err = uc->uc_mcontext.gregs[REG_ERR];

    return (err & 0x10) ? 8 : (err & 2) ? 1 : 0;
}

#elif defined(__aarch64__)

#define SIGCTX_PC(uc)   ((uint64_t)(uc)->uc_mcontext.pc)
#define SIGCTX_SP(uc)   ((uint64_t)(uc)->uc_mcontext.sp)

/* the same from the syndrome register (ESR_EL1), a record of the list in __reserved (asm/sigcontext.h): the class in
   bits 26-31 (0x20 and 0x21 an instruction abort, 0x24 and 0x25 a data abort), and bit 6 of a data abort a write. A
   read when the record is not there */
static inline unsigned int sigctx_access(const ucontext_t *uc)
{
    const unsigned char *p = (const unsigned char *)uc->uc_mcontext.__reserved;
    const unsigned char *end = p + sizeof(uc->uc_mcontext.__reserved);

    while (end - p >= 16) {
        const struct _aarch64_ctx *h = (const struct _aarch64_ctx *)p;

        if (h->magic == ESR_MAGIC) {
            uint64_t esr = ((const struct esr_context *)p)->esr;
            unsigned int ec = (unsigned int)(esr >> 26) & 0x3f;

            if (ec == 0x20 || ec == 0x21)
                return 8;
            return (ec == 0x24 || ec == 0x25) && (esr & 0x40) ? 1 : 0;
        }
        if (h->magic == 0 || h->size < 16 || h->size > (size_t)(end - p))
            break;
        p += h->size;
    }
    return 0;
}

#else
#error "plat_sigctx.h: the registers of this processor"
#endif

/* process_vm_readv of this process, for an address that may be bad: the kernel reads it, so a bad one is an error and
   not a signal. On ARM64 (spec R11a T04) through a pipe, since qemu-user has no such call (ENOSYS), nor has macOS: one
   part of at most 4096 bytes. Safe in a signal handler */
#ifndef __x86_64__
static inline ssize_t vm_read_pipe(const struct iovec *local, const struct iovec *remote)
{
    int fd[2];
    ssize_t r;

    if (pipe(fd) != 0)
        return -1;
    r = write(fd[1], remote->iov_base, remote->iov_len);
    if (r > 0)
        r = read(fd[0], local->iov_base, (size_t)r);
    close(fd[0]);
    close(fd[1]);
    return r;
}
#define process_vm_readv(pid, local, nlocal, remote, nremote, flags) vm_read_pipe(local, remote)
#endif

#endif
