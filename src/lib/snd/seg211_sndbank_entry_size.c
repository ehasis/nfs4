/* seg211: sound bank API (sndbank_get_entry_size). */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* size (+4) of entry `index`; -10 not initialised, -7 when the entry lacks flag 2 in byte +3.
   Type 4 banks keep the entry table at +0x14, others at +0xc. */
/* 0x548440 */
int sndbank_get_entry_size(int handle, int index)
{
    char *bank, *entry;

    if (snd_ready_flag == 0)
        return -10;
    bank = BANK_DATA(handle);
    if (*(char *)(bank + 4) == 4)
        entry = *(char **)PSLOT_BUF(bank, bank + index * 4 + 0x14);
    else
        entry = *(char **)PSLOT_BUF(bank, bank + index * 4 + 0xc);
    if ((*(unsigned char *)(entry + 3) & 2) != 0)
        return *(int *)(entry + 4);
    return -7;
}
