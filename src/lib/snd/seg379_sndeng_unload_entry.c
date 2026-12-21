/* seg379: sound engine bank entry unloading. */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* Unregisters entry `idx` of bank slot `bank` and clears its offset-table slot. Entries live in
   the table at bank+0xc (bank+0x14 for bank type 4). Returns 0, or -8 for an invalid
   bank/entry. Like the original it reads the slot's type byte before validating `bank`. */
/* 0x566850 */
int sndeng_unload_bank_entry(int bank, int idx, void *arg)
{
    char *b = BANK_DATA(bank);
    char type = b[4];               /* read before the validation, like the original */
    int off;
    char *entry;

    if (sndeng_check_bank_handle(bank) != 0)
        return -8;
    if (idx < 0 || idx >= *(unsigned short *)(b + 6))
        return -8;
    off = (type == 4) ? 0x14 : 0xc;
    entry = *(char **)PSLOT_BUF(b, b + off + idx * 4);
    if (entry == 0)
        return -8;
    sndeng_unregister_entry(entry, arg);
    off = (b[4] == 4) ? 0x14 : 0xc;
    *(char **)PSLOT_BUF(b, b + off + idx * 4) = 0;
    *(int *)(b + off + idx * 4) = 0;    /* the word too, as the i686 leaves it (a new register skips it) */
    return 0;
}
