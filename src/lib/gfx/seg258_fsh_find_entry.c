/* seg258: fsh_find_entry_by_tag (two identical copies in the original). */
#include "nfs4.h"

/* data pointer of the entry with the given tag, scanning from the last entry; 0 if none */
/* 0x54cf60 */
void *fsh_find_entry_by_tag(void *fsh, int *tag)
{
    int n, key;
    char *p;

    n = *(int *)((char *)fsh + 8);
    key = *tag;
    if (n == 0)
        return 0;
    p = (char *)fsh + n * 8;
    for (;;) {
        p -= 8;
        n--;
        if (n == 0)
            break;
        if (key == *(int *)(p + 0x10))
            break;
    }
    p = (char *)fsh + n * 8;
    if (key != *(int *)(p + 0x10))
        return 0;
    return (char *)fsh + *(int *)(p + 0x14);
}

/* 0x54cfa0 */
void *fsh_find_entry_by_tag_b(void *fsh, int *tag)
{
    int n, key;
    char *p;

    n = *(int *)((char *)fsh + 8);
    key = *tag;
    if (n == 0)
        return 0;
    p = (char *)fsh + n * 8;
    for (;;) {
        p -= 8;
        n--;
        if (n == 0)
            break;
        if (key == *(int *)(p + 0x10))
            break;
    }
    p = (char *)fsh + n * 8;
    if (key != *(int *)(p + 0x10))
        return 0;
    return (char *)fsh + *(int *)(p + 0x14);
}
