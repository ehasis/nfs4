/* seg183: EA heap allocator internals: arenas, free-block list, block headers, mem_alloc / mem_free. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* Block header (16 bytes, user data follows):
     +0 u16 magic ('MB' used, 'BF' free, 'BS' list sentinel)   +2 u16 flags (bit 0-3 arena, 0x100 tag stored,
     0x200 'BEND' guard, 0x800 zero word, 0x4000 = free)        +4 int size
     +8 next block in address order   +0xc previous block   +0x10/+0x14 next/prev in the free list (free blocks) */
/* Arena (at base+0x10 of its memory range; arena table of 16 slots at 0x9e6c4c):
     +0 name  +0x10 free-list sentinel block ('BS', size 0x7fffffff)  +0x20/+0x24 list head/tail (sentinel)
     +0x28 block granularity  +0x2c align  +0x30 tag space  +0x34 id|flags  +0x38 critical section (or 0) */
#define F32(p, o) (*(int *)((char *)(p) + (o)))
/* pointer slots (spec R09b): BP of a block header (HeapBlk: +8 next, +0xc prev; a free one, HeapFreeBlk, also
   +0x10/+0x14 in the free list), AP of the arena record (HeapArena, the free-list sentinel at +0x10 embedded).
   HB_HDR: the room of a block header before the user data (0x10 on i686; on x86-64 the header with its pointer
   block, rounded to 16); the same macro is in seg440 */
#define BP(p, o) (*(char **)PSLOT(HeapBlk, p, o))
#define AP(p, o) (*(char **)PSLOT(HeapArena, p, o))
#define HB_HDR ((PSIZE(HeapBlk) + 0xf) & ~0xf)
#define FU8(p, o) (*(unsigned char *)((char *)(p) + (o)))

/* Win32 imports through the game's import table */
typedef int (__stdcall *iat_vp_fn)(void *);

/* first block of the free list that is >= size (list order); NULL if only the sentinel is left */
/* 0x545440 */
short *heap_find_free_block_fit(char *arena, int size, int from_high)
{
    char *node = arena + 0x10;
    int link = from_high ? 0x14 : 0x10;
    do {
        node = *(char **)PSLOT_RT(HeapBlk, node, link);
    } while (size > F32(node, 4));
    if (*(unsigned short *)node == 0x4253)
        return 0;
    return (short *)node;
}

/* walks the list to the largest block that is >= size; NULL if none */
/* 0x545470 */
short *heap_find_largest_free_block(char *arena, int size, int from_high)
{
    char *node = arena + 0x10;
    char *best = 0;
    int link = from_high ? 0x14 : 0x10;
    int max = size - 1;
    if (max < 0)
        max = 0;
    for (;;) {
        int sz;
        node = *(char **)PSLOT_RT(HeapBlk, node, link);
        sz = F32(node, 4);
        if (max >= sz)
            continue;
        if (*(unsigned short *)node == 0x4253)
            return (short *)best;
        max = sz;
        best = node;
    }
}

/* inserts a block into the free list (kept in address order, searched from the nearer end) */
/* 0x5454c0 */
void heap_insert_free_block(char *arena, short *block)
{
    char *a = arena;
    char *b = (char *)block;
    char *prev, *next;
    int size = (int)(BP(b, 0x8) - b) - HB_HDR;
    uintptr_t head = (uintptr_t)AP(a, 0x20);
    uintptr_t mid = ((uintptr_t)AP(a, 0x24) - head) / 2 + head;
    if ((uintptr_t)b <= mid) {
        next = a + 0x10;
        do {
            next = BP(next, 0x10);
        } while ((uintptr_t)b > (uintptr_t)next);
        prev = BP(next, 0x14);
    } else {
        prev = a + 0x10;
        do {
            prev = BP(prev, 0x14);
        } while ((uintptr_t)b < (uintptr_t)prev);
        next = BP(prev, 0x10);
    }
    BP(b, 0x14) = prev;
    F32(b, 4) = size;
    BP(b, 0x10) = next;
    BP(prev, 0x10) = b;
    BP(next, 0x14) = b;
    *(unsigned short *)b = 0x4246;
    FU8(b, 3) |= 0x40;
}

/* removes a block from the free list, clears its magic and the free flag */
/* 0x545520 */
void heap_unlink_free_block(char *arena, short *block)
{
    char *b = (char *)block;
    char *prev = BP(b, 0x14);
    char *next = BP(b, 0x10);
    (void)arena;
    BP(prev, 0x10) = next;
    BP(next, 0x14) = prev;
    *(unsigned short *)b = 0;
    FU8(b, 3) &= 0xbf;
}

/* writes a used-block header; returns the offset just past the tag (end of the block's trailer area).
   prev goes to +0xc, next to +8 */
/* 0x545560 */
int heap_write_block_header(short *hdr, char *tag, int size, int tag_space, unsigned short flags, void *prev, void *next)
{
    char *h = (char *)hdr;
    char *p;
    *(unsigned short *)h = 0x424d;
    *(unsigned short *)(h + 2) = flags;
    F32(h, 4) = size;
    BP(h, 0x8) = (char *)next;
    BP(h, 0xc) = (char *)prev;
    p = h + HB_HDR + size;
    if (flags & 0x200)
        *(unsigned int *)p = 0x444e4542;      /* "BEND" */
    if (flags & 0x800)
        F32(p, 0xc) = 0;
    p += tag_space;
    if (tag != 0 && (flags & 0x100)) {
        strcpy(p, tag);
        p += strlen(tag) + 1;
    }
    return (int)(p - h);
}

/* 0x5455f0 */
int heap_get_tag_space(unsigned int flags)
{
    return F32((&g_heap_arena_table)[flags & 0xf], 0x30);
}

/* 0x545600 */
int heap_calc_tag_space(char *tag, unsigned int flags)
{
    char *arena = (&g_heap_arena_table)[flags & 0xf];
    int extra = 0;
    if (tag != 0 && (FU8(arena, 0x35) & 1))
        extra = strlen(tag) + 1;
    return F32(arena, 0x30) + extra;
}

/* builds the arena in [base, base+size): LOW header block (holds the arena record), one big free block,
   HIGH header block. a5 is stored at +0x28 (block granularity used by mem_alloc), align at +0x2c. */
/* 0x545640 */
int heap_create_arena(unsigned int id, char *name, short *base, int size, int a5, int align, int tag_space, int guard,
                      int a9, int keep_tags, int use_lock, int a12)
{
    char buf[256];
    char *b = (char *)base;
    char *arena, *first, *last;
    unsigned int fl = id;
    unsigned short flags;
    (void)a9;
    if (guard != 0)
        fl |= 0x200;
    if (keep_tags != 0)
        fl |= 0x100;
    first = (char *)((~(uintptr_t)(align - 1U) & ((uintptr_t)b + (align - 1U) + tag_space + (2 * HB_HDR + PSIZE(HeapArena) + 0x10))) - HB_HDR);
    last = b + ((size - (HB_HDR + 0x10)) - tag_space);
    sprintf(buf, "%s LOW", name);
    flags = (unsigned short)fl;
    heap_write_block_header(base, buf, PSIZE(HeapArena), tag_space, flags | 0x8000, 0, first);
    heap_write_block_header((short *)first, 0, (int)(last - HB_HDR - first), tag_space, flags, base, last);
    sprintf(buf, "%s HIGH", name);
    arena = b + 0x10;
    heap_write_block_header((short *)last, buf, 0, tag_space, flags | 0x8010, first, 0);
    (&g_heap_arena_table)[id & 0xf] = arena;
    memclear(arena, PSIZE(HeapArena));
    strcpy(arena, name);
    *(unsigned short *)(b + 0x20) = 0x4253;
    F32(b, 0x24) = 0x7fffffff;            /* sentinel size: ends every size search */
    AP(b + 0x10, 0x8) = b;
    AP(b + 0x10, 0xc) = last;
    AP(b + 0x10, 0x20) = b + 0x20;
    AP(b + 0x10, 0x24) = b + 0x20;
    F32(b, 0x38) = a5;
    F32(b, 0x3c) = align;
    F32(b, 0x40) = tag_space;
    F32(b, 0x44) = fl;
    F32(b, 0x4c) = a12;
    AP(b + 0x10, 0x38) = 0;
    heap_insert_free_block(arena, (short *)first);
    if (use_lock != 0)
        AP(b + 0x10, 0x38) = (char *)cs_create();
    return F32(first, 4);
}

/* 0x545870 */
int heap_destroy_arena(unsigned int id)
{
    char *arena = (&g_heap_arena_table)[id & 0xf];
    if (arena == 0)
        return 0;
    if (AP(arena, 0x38) != 0)
        cs_destroy(AP(arena, 0x38));
    memclear(arena, PSIZE(HeapArena));
    (&g_heap_arena_table)[id & 0xf] = 0;
    return 1;
}

/* first free slot 1..15 of the arena table (16 if none) */
/* 0x5458c0 */
int heap_find_free_arena_slot(void)
{
    int i = 1;
    while (i < 16 && (&g_heap_arena_table)[i] != 0)
        i++;
    return i;
}

/* 0x5458f0 */
int heap_get_default_largest_free(void)
{
    short *blk = heap_find_largest_free_block((&g_heap_arena_table)[g_heap_default_flags & 0xf], 0, 0);
    return blk ? F32(blk, 4) : 0;
}

/* 0x545920 */
int heap_get_largest_free(unsigned int id)
{
    short *blk = heap_find_largest_free_block((&g_heap_arena_table)[id & 0xf], 0, 0);
    return blk ? F32(blk, 4) : 0;
}

/* 0x545940 */
int heap_get_block_size(void *p)
{
    return F32(p, 4 - HB_HDR);
}

/* address of the tag string stored after the user data (0 if the block has none) */
/* 0x545950 */
char *heap_get_block_tag(char *p)
{
    unsigned int fl = *(unsigned short *)(p - HB_HDR + 2);
    if (!(fl & 0x100))
        return 0;
    return heap_get_tag_space(fl) + (p + F32(p, 4 - HB_HDR));
}

/* 0x545990 */
void *mem_alloc(char *tag, int size, unsigned int flags)
{
    char *arena = (&g_heap_arena_table)[flags & 0xf];
    char *cs = AP(arena, 0x38);
    char *ret = 0;
    char *blk;
    int need, gran, avail, sz;
    unsigned int f2;
    if (cs)
        CS_ENTER_IAT(cs);
    sz = size;
    if (sz < 8) {
        if (sz < 0) {
            cs = AP(arena, 0x38);
            if (cs)
                CS_LEAVE_IAT(cs);
            return 0;
        }
        sz = 8;
    }
    gran = F32(arena, 0x28) - 1;
    need = ((heap_calc_tag_space(tag, flags) + sz + HB_HDR + gran) & ~gran) - HB_HDR;
    if (flags & 0x20)
        blk = (char *)heap_find_largest_free_block(arena, need, flags & 0x10);
    else
        blk = (char *)heap_find_free_block_fit(arena, need, flags & 0x10);
    if (blk) {
        heap_unlink_free_block(arena, (short *)blk);
        avail = F32(blk, 4) - need;
        if (avail > HB_HDR + 0x30) {
            if (flags & 0x10) {
                /* high allocation: the used block is carved from the end, the front stays free */
                char *low = blk;
                avail &= ~gran;
                blk += avail;
                BP(BP(low, 0x8), 0xc) = blk;
                BP(blk, 0x8) = BP(low, 0x8);
                BP(blk, 0xc) = low;
                heap_write_block_header((short *)low, 0, 0, 0, 0, BP(low, 0xc), blk);
                heap_insert_free_block(arena, (short *)low);
            } else {
                char *rest = blk + HB_HDR + need;
                BP(BP(blk, 0x8), 0xc) = rest;
                heap_write_block_header((short *)rest, 0, 0, 0, 0, blk, BP(blk, 0x8));
                heap_insert_free_block(arena, (short *)rest);
                BP(blk, 0x8) = rest;
            }
        }
        f2 = flags | (F32(arena, 0x34) & 0x700);
        if (tag == 0)
            f2 &= ~0x100u;
        heap_write_block_header((short *)blk, tag, size, F32(arena, 0x30), (unsigned short)f2, BP(blk, 0xc),
                                BP(blk, 0x8));
        ret = blk + HB_HDR;
    }
    cs = AP(arena, 0x38);
    if (cs)
        CS_LEAVE_IAT(cs);
    return ret;
}

/* frees a block and merges it with free neighbours; always returns 1 (EAX), also for NULL */
/* 0x545b30 */
int mem_free(void *p)
{
    char *arena, *hdr, *prev, *next, *cs;
    if (p == 0)
        return 1;
    /* the side vectors of a buffer with the layout of a file (D36): the one of the block and those keyed by an address
       inside it (the sample headers of a sound bank); the block ends at the next header, which a block in use keeps */
    nfs4_buf_drop_range(p, BP((char *)p - HB_HDR, 0x8));
    arena = (&g_heap_arena_table)[*(unsigned short *)((char *)p - (HB_HDR - 2)) & 0xf];
    cs = AP(arena, 0x38);
    if (cs)
        CS_ENTER_IAT(cs);
    hdr = (char *)p - HB_HDR;
    prev = BP(hdr, 0xc);
    next = BP(hdr, 0x8);
    if (FU8(prev, 3) & 0x40) {
        char *pp;
        heap_unlink_free_block(arena, (short *)prev);
        pp = BP(prev, 0xc);
        hdr = prev;
        BP(hdr, 0x8) = next;
        BP(pp, 0x8) = hdr;
        BP(next, 0xc) = hdr;
        prev = pp;
    }
    if (FU8(next, 3) & 0x40) {
        heap_unlink_free_block(arena, (short *)next);
        next = BP(next, 0x8);
        BP(hdr, 0xc) = prev;
        BP(hdr, 0x8) = next;
        BP(next, 0xc) = hdr;
    }
    heap_insert_free_block(arena, (short *)hdr);
    cs = AP(arena, 0x38);
    if (cs)
        CS_LEAVE_IAT(cs);
    return 1;
}

/* frees every block in the arena by walking the +8 chain (reproduced as is: reads the next link after the free) */
/* 0x545be0 */
void heap_free_all_in_arena(unsigned int id)
{
    char *node = AP((&g_heap_arena_table)[id & 0xf], 0x8);
    while (node != 0) {
        mem_free(node + HB_HDR);
        node = BP(node, 0x8);
    }
}

/* stack convention, callee pops (pointer-table entry for the C runtime); callers: none direct */
/* 0x545c20 */
void *__stdcall mem_malloc(int size)
{
    return mem_alloc(0, size, g_heap_default_flags);
}

/* 0x545c40 */
int __stdcall mem_free_thunk(void *p)
{
    return mem_free(p);
}
