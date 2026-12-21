/* seg249: FSH image archive accessors (header: count at +8, entries of tag/offset from +0x10). */
#include "nfs4.h"

/* 0x54c344 */
int fsh_get_count(void *fsh)
{
    return *(int *)((char *)fsh + 8);
}

/* pointer to the data of entry index, 0 if out of range */
/* 0x54c348 */
void *fsh_get_entry_data(void *fsh, unsigned int index)
{
    if (index >= *(unsigned int *)((char *)fsh + 8))
        return 0;
    return (char *)fsh + *(int *)((char *)fsh + 0x14 + index * 8);
}

/* *out = tag of entry index, 0 if out of range */
/* 0x54c355 */
void fsh_get_entry_tag(void *fsh, unsigned int index, unsigned int *out)
{
    if (index >= *(unsigned int *)((char *)fsh + 8)) {
        *out = 0;
        return;
    }
    *out = *(unsigned int *)((char *)fsh + 0x10 + index * 8);
}
