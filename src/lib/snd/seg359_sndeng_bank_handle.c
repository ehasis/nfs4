/* seg359: sound engine bank handle validation. */
#include "nfs4.h"

#define g_bank_slot_ptr(i) (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (i) * 12))   /* the pointer word of the bank record (R09b T11) */
#define g_bank_slot_flag(i) (*(unsigned char *)((char *)&DAT_009f0040 + (i) * 12))

/* 0 = valid, -8 = bad index or empty slot, -0x12 = slot flag byte set */
/* 0x563bd0 */
int sndeng_check_bank_handle(int bank)
{
    if (bank < 0 || bank >= 64 || g_bank_slot_ptr(bank) == 0)
        return -8;
    if (g_bank_slot_flag(bank) != 0)
        return -0x12;
    return 0;
}
