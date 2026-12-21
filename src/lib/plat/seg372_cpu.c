/* seg372: platform library, CPUID helpers (EFLAGS ID-bit test, cpuid instruction, 386 divide test). */
#include "nfs4.h"

/* 0x565d80 */
unsigned int cpu_has_cpuid(void)
{
    return cc_has_cpuid();
}

/* 0x565d9d */
void cpu_cpuid(unsigned int *out, unsigned int leaf)
{
    cc_cpuid(out, leaf);
}

/* 0x565dbf */
int cpu_stub_return_1(void)
{
    return cc_div_keeps_flags();
}
