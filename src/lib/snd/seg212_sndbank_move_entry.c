/* seg212: sound bank API (sndbank_move_entry_to). */
#include "nfs4.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))


/* copies the entry data to dest and repoints the entry slot */
/* 0x5484b0 */
int sndbank_move_entry_to(void *dest, int handle, int index)
{
    int size;
    char *bank;

    if (snd_ready_flag == 0)
        return -10;
    size = sndbank_get_entry_size(handle, index);
    if (size < 0)
        return size;
    bank = BANK_DATA(handle);
    if (*(char *)(bank + 4) == 4) {
        bcopy(*(void **)PSLOT_BUF(bank, bank + index * 4 + 0x14), dest, size);
        *(void **)PSLOT_BUF(bank, bank + index * 4 + 0x14) = dest;
    } else {
        bcopy(*(void **)PSLOT_BUF(bank, bank + index * 4 + 0xc), dest, size);
        *(void **)PSLOT_BUF(bank, bank + index * 4 + 0xc) = dest;
    }
    return 0;
}
