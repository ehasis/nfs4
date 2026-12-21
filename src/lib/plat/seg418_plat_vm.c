/* seg418: platform virtual memory (VirtualAlloc / VirtualFree) wrappers. */
#include "nfs4.h"


/* rounds *size up to a whole number of pages and commits that much; returns the block */
/* 0x56ee10 */
void *plat_vm_alloc(unsigned int *size)
{
    if (g_page_size == 0) {
        unsigned int si[9];                       /* SYSTEM_INFO */
        SYSINFO_IAT(si);
        g_page_size = si[1];
    }
    *size = (unsigned int)((((int)*size + g_page_size - 1) / g_page_size) * g_page_size);
    return VM_ALLOC_IAT(0, *size, 0x3000, 4);   /* MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE */
}

/* returns VirtualFree's result (EAX passes through) */
/* 0x56ee80 */
int plat_vm_free(void *p)
{
    return VM_FREE_IAT(p, 0, 0x8000);         /* MEM_RELEASE */
}
