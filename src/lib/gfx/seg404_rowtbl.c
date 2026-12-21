/* seg404: row pointer tables (rowtbl_*): a small block allocator over one pool of dwords.
   Block layout (dwords): [size][refcount][size entries...]; a free block has refcount 0. */
#include "nfs4.h"


/* allocate the pool (if not given by rowtbl_init_buffer) and make it one free block */
/* 0x56ad80 */
void rowtbl_init(void)
{
    int *pool = g_rowtbl_pool;

    if (pool == 0)
        g_rowtbl_pool = (int *)mem_alloc("rowtbl", g_rowtbl_pool_size << 2, g_heap_default_flags);
    pool = g_rowtbl_pool;
    pool[1] = 0;
    g_rowtbl_pool_end = pool + g_rowtbl_pool_size;
    pool[0] = g_rowtbl_pool_size - 2;
}

/* 0x56ade0 */
void rowtbl_free(void)
{
    if (g_rowtbl_pool != 0)
        mem_free(g_rowtbl_pool);
    g_rowtbl_pool = 0;
}

/* table of count entries (base + i*step) >> shift. An identical live block is shared (refcount+1);
   the compare uses the unshifted base against entry 0 and the shifted second entry, as the original. */
/* 0x56ae10 */
int *rowtbl_alloc(int base, int step, int shift, int count)
{
    int *p = g_rowtbl_pool;
    int *best = 0;
    int second;
    int *data;
    int i;

    if (p < g_rowtbl_pool_end) {
        second = (step >> shift) + base;
        do {
            int size = p[0];
            if (size >= count) {
                if (p[1] == 0) {
                    if (best == 0)
                        best = p;
                } else if (base == p[2] && second == p[3]) {
                    p[1]++;
                    return p + 2;
                }
            }
            p += size + 2;
        } while (p < g_rowtbl_pool_end);
    }
    if (best == 0)
        return 0;
    if (best[0] >= count + 8) {
        /* split: the rest stays a free block */
        best[count + 2] = best[0] - count - 2;
        best[count + 3] = 0;
    } else {
        count = best[0];
    }
    best[0] = count;
    best[1] = 1;
    data = best + 2;
    for (i = 0; i < count; i++) {
        data[i] = base >> shift;
        base += step;
    }
    return data;
}

/* drop one reference; at zero merge with free neighbours */
/* 0x56aef0 */
void rowtbl_release(int *tbl)
{
    int *blk = tbl - 2;
    int *p, *prev, *next;

    blk[1]--;
    if (blk[1] != 0)
        return;
    p = g_rowtbl_pool;
    prev = 0;
    if (p < blk) {
        do {
            prev = p;
            p += p[0] + 2;
        } while (p < blk);
    }
    next = p + p[0] + 2;
    if (next < g_rowtbl_pool_end && next[1] == 0)
        p[0] += next[0] + 2;
    if (prev == 0 || prev[1] != 0)
        return;
    prev[0] += p[0] + 2;
}

/* use a caller buffer of count dwords as the pool */
/* 0x56af80 */
void rowtbl_init_buffer(int *buf, int count)
{
    g_rowtbl_pool_size = count;
    g_rowtbl_pool = buf;
    buf[1] = 0;
    g_rowtbl_pool_end = buf + count;
    buf[0] = count - 2;
}

/* forward copy of n bytes from src to dst: byte/word/dword steps to align dst to 8, then 64-bit x87 moves in
   128-, 32- and 8-byte blocks, then a 4/2/1 byte tail; returns the end of dst. For dst < src overlapping it
   behaves like memmove, as the original's load-before-store blocks do.
   The original tests n as signed in the alignment steps and the blocks (jl/js) and as unsigned in the tail (jb):
   a negative n copies no block but up to 4+2+1 bytes of tail, and so does this (review R06).
   Unlike bcopy_copy_fpu (fild/fistp, exact), the original moves the 8-byte blocks with fld/fstp qword: a block that
   reads as a signalling NaN comes out quiet (bit 51 set; the invalid exception is masked), and so it does here.
   spec R06 T07: it was assembly (seg404.asm) */
/* 0x56afac */
void *rt_copy_aligned_forward(void *src, void *dst, int n)
{
    char *d = (char *)dst;
    char *s = (char *)src;

    if (((uintptr_t)d & 7) != 0) {
        if (((uintptr_t)d & 1) != 0 && n >= 1) { *d++ = *s++; n -= 1; }
        if (((uintptr_t)d & 2) != 0 && n >= 2) { *(unsigned short *)d = *(unsigned short *)s; d += 2; s += 2; n -= 2; }
        if (((uintptr_t)d & 4) != 0 && n >= 4) { *(unsigned int *)d = *(unsigned int *)s; d += 4; s += 4; n -= 4; }
    }
    while (n >= 8) {
        unsigned int lo = ((unsigned int *)s)[0];
        unsigned int hi = ((unsigned int *)s)[1];

        /* a signalling NaN (exponent all ones, quiet bit 51 clear, mantissa not 0) is made quiet by fld */
        if ((hi & 0x7ff80000u) == 0x7ff00000u && ((hi & 0x0007ffffu) | lo) != 0)
            hi |= 0x00080000u;
        ((unsigned int *)d)[0] = lo;
        ((unsigned int *)d)[1] = hi;
        d += 8; s += 8; n -= 8;
    }
    if ((unsigned int)n >= 4) { *(unsigned int *)d = *(unsigned int *)s; d += 4; s += 4; n -= 4; }
    if ((unsigned int)n >= 2) { *(unsigned short *)d = *(unsigned short *)s; d += 2; s += 2; n -= 2; }
    if ((unsigned int)n >= 1) { *d++ = *s++; }
    return d;
}
