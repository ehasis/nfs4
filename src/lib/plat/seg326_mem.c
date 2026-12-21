/* seg326: heap block verification: tail magic + CRC16 check, installed as the file-load hook. */
#include "nfs4.h"


/* block data ends with a 12 byte trailer: [size-12] magic, [size-4] crc16 of the first size-12 bytes */
/* 0x55e280 */
int mem_block_has_tail_magic(char *block)
{
    int size = heap_get_block_size(block);
    if (size < 12)
        return 0;
    return *(unsigned int *)(block + size - 12) == g_tail_magic;
}

/* 0x55e2e0 */
int mem_block_crc_ok(char *block)
{
    int size = heap_get_block_size(block);
    if (!mem_block_has_tail_magic(block))
        return 1;                       /* no trailer: nothing to check */
    return *(unsigned int *)(block + size - 4) == crc16_calc((unsigned char *)block, size - 12);
}

/* returns block if valid (and trims its trailer), else 0 */
/* 0x55e340 */
void *mem_verify_block(void *block)
{
    int ok;
    if (!block)
        return block;
    ok = mem_block_has_tail_magic((char *)block);
    if (!ok) {
        if (g_strict == 0)
            return block;
        heap_get_block_size(block);
        return NULL;
    }
    ok = mem_block_crc_ok((char *)block);
    if (!ok)
        return NULL;
    mem_resize_block(block, heap_get_block_size(block) - g_tail_size);
    return block;
}

/* 0x55e3a0 */
void mem_install_verify_hook(void)
{
    (*(void **)&g_load_hook) = (void *)(uintptr_t)mem_verify_block;     /* pointer slot (slots.tsv) */
}
