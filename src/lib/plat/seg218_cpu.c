/* seg218: platform library, CPU feature detection (CPUID vendor/family/feature flags into globals). */
#include "nfs4.h"
#include <string.h>


/* detect the CPU: vendor string, family/model/stepping and the feature flag globals */
/* 0x549400 */
void cpu_detect_features(void)
{
    unsigned int regs[4];
    unsigned int leaf, edx;
    int maxleaf, count;

    g_cpu_stepping = 0;
    g_cpu_model = 0;
    g_cpu_family = 0;
    g_cpu_is_amd = 0;
    g_cpu_is_cyrix = 0;
    g_cpu_is_intel = 0;
    g_cpu_cmov = 0;
    g_cpu_tsc = 0;
    g_mmx_flag = 0;
    g_cpu_family6 = 0;
    g_fpu_flag = 0;
    (&g_cpu_vendor)[0] = 0;
    if (cpu_has_cpuid() == 0) {
        g_cpu_is_cyrix = cpu_stub_return_1();
        return;
    }
    cpu_cpuid(regs, 0);
    maxleaf = (int)regs[0];
    memcpy((&g_cpu_vendor), &regs[1], 12);     /* ebx, edx, ecx */
    (&g_cpu_vendor)[12] = 0;
    if (maxleaf <= 0)
        return;
    if (strcmp((&g_cpu_vendor), "GenuineIntel") == 0)
        g_cpu_is_intel = 1;
    else if (strcmp((&g_cpu_vendor), "AuthenticAMD") == 0)
        g_cpu_is_amd = 1;
    else if (strcmp((&g_cpu_vendor), "CyrixInstead") == 0)
        g_cpu_is_cyrix = 1;
    leaf = g_cpu_is_amd != 0 ? 0x80000001u : 1u;
    cpu_cpuid(regs, leaf);
    edx = regs[2];
    g_cpu_family = (regs[0] & 0xf00) >> 8;
    g_cpu_model = (regs[0] & 0xf0) >> 4;
    g_cpu_stepping = regs[0] & 0xf;
    count = 0;
    if (g_cpu_family >= 5) {
        count++;
        g_fpu_flag = 1;
    }
    if (g_cpu_family >= 6) {
        count++;
        g_cpu_family6 = 1;
    }
    g_cpu_3dnow = (edx & 0x80000000u) != 0;
    g_mmx_flag = (edx & 0x800000u) != 0;
    count += g_mmx_flag;
    g_cpu_tsc = (edx & 0x10u) != 0;
    g_cpu_cmov = (edx & 0x8000u) != 0;
    count += (edx & 0x2000000u) != 0;       /* SSE */
    count += (edx & 0x4000000u) != 0;       /* SSE2 */
    g_audio_quality = count;
}

/* store the sound quality byte (always returns 0) */
/* 0x5499b0 */
int snd_set_quality_byte(unsigned char q)
{
    g_snd_byte_9ef372 = q;
    return 0;
}
