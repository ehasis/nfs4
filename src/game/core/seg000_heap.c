/* seg000: the game's main heap bootstrap (heap_*): creates the arena over a malloc'ed block. */
#include "nfs4.h"
#include <malloc.h>


int heap_arena_cb_ret0(void);
/* creates the EA heap arena (id 0) over buf, then snapshots the arena table pointer.
   Returns heap_create_arena's result (left in EAX by the original; the main init checks it). */
/* 0x401020 */
int heap_init_arena(void *buf, int size)
{
    int r = heap_create_arena(0, (&g_heap_name), (short *)buf, size, 8, 0x20, 0, 0, 0, 0, 1, (int)(uintptr_t)heap_arena_cb_ret0);
    g_heap_arena_copy = (*(int *)&g_heap_arena_table);
    return r;
}

/* malloc(size) from the C runtime and build the arena over it (when the malloc succeeded).
   Returns 0 when the malloc failed, else heap_init_arena's result: the main init (0x504898) stores it
   and quits with "Cannot allocate at least 26MiB" when it is below 0x19ce000. */
/* 0x401060 */
int heap_alloc_and_init(unsigned int size)
{
    g_heap_block = malloc(size);
    if (g_heap_block == NULL)
        return 0;
    return heap_init_arena(g_heap_block, size);
}

/* default 16 MB heap */
/* 0x401080 */
int heap_init_default_16mb(void)
{
    return heap_alloc_and_init(0x1000000);
}

/* 0x4010a0 */
int heap_init_size(unsigned int size)
{
    return heap_alloc_and_init(size);
}

/* releases the block from heap_alloc_and_init */
/* 0x4010b0 */
void heap_free_block(void)
{
    if (g_heap_block != NULL) {
        free(g_heap_block);
        g_heap_block = NULL;
    }
}

/* spec R06 T05: the arena callback of heap_init_arena (0x401010, was assembly): returns 0 */
/* 0x401010 */
int heap_arena_cb_ret0(void)
{
    return 0;
}
