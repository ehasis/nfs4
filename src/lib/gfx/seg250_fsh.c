/* seg250: FSH/chunk list walking. */
#include "nfs4.h"

/* walk a chunk chain (low byte = id, bits 8.. = signed byte offset of the next chunk); returns data (chunk+8) of the first id 0x6f chunk, NULL if the chain ends */
/* 0x54c3a0 */
unsigned int *fsh_find_chunk_6f(unsigned int *p)
{
    int next;

    while (p != NULL) {
        if ((*p & 0xff) == 0x6f)
            return p + 2;
        next = (int)*p >> 8;
        if (next == 0)
            return NULL;
        p = (unsigned int *)((char *)p + next);
    }
    return NULL;
}
