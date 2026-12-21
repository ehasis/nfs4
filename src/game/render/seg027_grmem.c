/* seg027: aligned graphics memory bump allocator (grmem_*) over the render arena. */
#include "nfs4.h"


/* *out = cursor; advances by size rounded up to 32 (only the low byte is masked, as in the original); fatal error when over the limit */
/* 0x439020 */
int grmem_alloc_aligned(int *out, int size)
{
    *out = g_arena_cursor;
    g_arena_cursor = g_arena_cursor + size;
    g_arena_cursor = g_arena_cursor + 0x1f;
    *(unsigned char *)&g_arena_cursor &= 0xe0;
    if (g_arena_cursor - g_node_base > g_node_limit) {
        fatal_error("Render_GetTm() raM out of raN\n");
        return 0;
    }
    return 1;
}

/* *out = cursor without advancing; returns 1 if size bytes still fit */
/* 0x439090 */
int grmem_can_alloc(int *out, int size)
{
    *out = g_arena_cursor;
    if (g_arena_cursor + size - g_node_base > g_node_limit)
        return 0;
    return 1;
}
