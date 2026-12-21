/* seg215: platform library, bcopy: overlap-safe copy that picks the method from the CPU flags. */
#include "nfs4.h"



/* copy n bytes src -> dst. dst inside (src, src+n): backwards byte copy; else MMX copy if 0x5c3958, else
   FPU (64-bit fild/fistp) copy if 0x5c3950, else dword copy */
/* 0x548660 */
void bcopy(const void *src, void *dst, unsigned int n)
{
    if ((uintptr_t)dst > (uintptr_t)src && (uintptr_t)dst < (uintptr_t)src + n) {
        const char *s = (const char *)src + n;
        char *d = (char *)dst + n;

        while (n-- != 0)
            *--d = *--s;
        return;
    }
    if (g_mmx_flag != 0) {
        bcopy_copy_mmx(dst, (void *)src, n);
        cc_emms();
    } else if (g_fpu_flag != 0) {
        bcopy_copy_fpu(dst, (void *)src, n);
    } else {
        bcopy_copy_dword(dst, (void *)src, n);
    }
}
