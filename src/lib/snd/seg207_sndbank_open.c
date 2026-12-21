/* seg207: sound bank API (sndbank_open). */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 and +4 the bank data pointer (pointer slots, R09a) */
#define BANK_DATA(h)    (*(void **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))
#define BANK_DATA2(h)   (*(void **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12 + 4))

/* opens a bank: allocates a slot, stores the bank pointer twice, registers its entries */
/* 0x548230 */
int sndbank_open(int *out_handle, void *data)
{
    int slot;

    if (snd_ready_flag == 0)
        return -10;
    slot = sndeng_find_free_bank_slot();
    *out_handle = slot;
    BANK_DATA(slot) = data;
    BANK_DATA2(slot) = data;
    g_snd_hook_a0 = (uintptr_t)snd_unload_bank_wrap;   /* snd_unload_bank_wrap */
    return sndeng_bank_register_entries(data, data);
}
