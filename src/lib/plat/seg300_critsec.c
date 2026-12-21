/* seg300: pooled critical sections (0x20-byte blocks on a free list, 0x18 used by CRITICAL_SECTION). */
#include "nfs4.h"

typedef void (__stdcall *iat_vp_fn)(void *);

/* pointer slot (spec R09b): the free-list link of a pooled block (CsBlock +0x18); a block is PSIZE(CsBlock) bytes
   (0x20 on i686) */
#define CS_NEXT(b) (*(char **)PSLOT(CsBlock, b, 0x18))

/* Allocates a fresh run of blocks and threads them onto the free list. Note (original bug kept): the count
   becomes the size of the NEW run, not the sum; on failure the head is set to NULL. Returns plat_vm_alloc's result. */
/* 0x555410 */
void *cs_grow_pool(void)
{
    char *chain = g_cs_free_list;
    unsigned int bytes = g_cs_pool_count * PSIZE(CsBlock);
    unsigned int n = g_cs_pool_count;
    char *blk = (char *)plat_vm_alloc(&bytes);
    char *cur = blk;
    if (blk != 0) {
        unsigned int i;
        n = bytes / PSIZE(CsBlock);
        for (i = 0; (int)i < (int)n; i++) {
            *(unsigned int *)(cur + 0x1c) = 0x46524545;      /* "FREE" */
            CS_NEXT(cur) = chain;
            chain = cur;
            cur += PSIZE(CsBlock);
        }
    } else {
        chain = 0;
    }
    g_cs_pool_count = n;
    g_cs_free_list = chain;
    return blk;
}

/* 0x555490 */
void *cs_create(void)
{
    char *cs;
    if (g_main_info_done == 0)
        thread_init_main_info();
    if (g_cs_free_list == 0)
        cs_grow_pool();
    cs = g_cs_free_list;
    if (cs == 0)
        return 0;
    g_cs_free_list = CS_NEXT(cs);
    memclear(cs, 0x18);
    CS_INIT_IAT(cs);
    return cs;
}

/* 0x5554f0 */
void cs_enter(void *cs)
{
    CS_ENTER_IAT(cs);
}

/* 0x555500 */
void cs_leave(void *cs)
{
    CS_LEAVE_IAT(cs);
}

/* 0x555510 */
void cs_destroy(void *cs)
{
    char *old;
    if (cs == 0)
        return;
    CS_DELETE_IAT(cs);
    old = g_cs_free_list;
    *(unsigned int *)((char *)cs + 0x1c) = 0x46524545;
    g_cs_free_list = (char *)cs;
    CS_NEXT(cs) = old;
}
