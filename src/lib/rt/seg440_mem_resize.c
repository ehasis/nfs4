/* seg440: EA heap helper (block resize in place). */
#include "nfs4.h"
#include <strings.h>

typedef void (__stdcall *CritSec_fn)(void *);

/* pointer slots (spec R09b), as in seg183: BP of a block header (HeapBlk +8 next, +0xc prev), AP of the arena
   (HeapArena +0x38 critical section); HB_HDR the room of a header before the user data (0x10 on i686) */
#define BP(p, o) (*(char **)PSLOT(HeapBlk, p, o))
#define AP(p, o) (*(void **)PSLOT(HeapArena, p, o))
#define HB_HDR ((PSIZE(HeapBlk) + 0xf) & ~0xf)

/* resize the block of p in place (header at p-0x10: +4 data offset, +8 next block, flags at -0xe); rounds to the arena granularity, moves the tag area, and splits off a free tail > 0x40 bytes */
/* 0x574aa0 */
void *mem_resize_block(void *p, int newsize)
{
    unsigned int flags = *(unsigned short *)((char *)p - (HB_HDR - 2));
    char *arena = ((char **)&g_heap_arena_table)[flags & 0xf];
    char *hdr = (char *)p - HB_HDR;
    char *block;
    char *tail;
    int want, n, align, avail;

    if (AP(arena, 0x38) != NULL)
        CS_ENTER_IAT(AP(arena, 0x38));
    block = BP(hdr, 0x8);
    if (block[3] & 0x40) {
        heap_unlink_free_block(arena, (short *)block);
        block = BP(block, 0x8);
        BP(hdr, 0x8) = block;
    }
    want = newsize;
    if (newsize < 8) {
        if (newsize == -1)
            want = 0x40000000;
        else if (newsize >= 0)
            want = 8;
    }
    n = heap_calc_tag_space(heap_get_block_tag(p), flags);
    align = *(int *)(arena + 0x28) - 1;
    avail = (int)(block - hdr) - HB_HDR;
    want = ((want + n + HB_HDR + align) & ~align) - HB_HDR;
    if (avail < want) {
        newsize = avail - n;
        want = avail;
    }
    bcopy((char *)p + *(int *)(hdr + 4), (char *)p + newsize, n);
    *(int *)(hdr + 4) = newsize;
    if (avail - want > HB_HDR + 0x30) {
        tail = (char *)p + want + HB_HDR;
        heap_write_block_header((short *)tail, NULL, 0, 0, 0, hdr, block);
        heap_insert_free_block(arena, (short *)tail);
        BP(block, 0xc) = tail;
        BP(hdr, 0x8) = tail;
    }
    if (AP(arena, 0x38) == NULL)
        return p;
    CS_LEAVE_IAT(AP(arena, 0x38));
    return p;
}
