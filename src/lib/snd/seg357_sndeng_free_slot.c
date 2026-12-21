/* seg357: sound engine bank slot table (sndeng_*): find a free slot. */
#include "nfs4.h"

/* bank slot table: 64 slots of 12 bytes at 0x9f0038 (first dword = bank pointer, 0 = free) */
#define g_bank_slot_ptr(i) (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (i) * 12))   /* the pointer word of the bank record (R09b T11) */

/* index of the first free bank slot, or -9 when all 64 are in use */
/* 0x563a90 */
int sndeng_find_free_bank_slot(void)
{
    int i = 0;

    while (g_bank_slot_ptr(i) != 0) {
        i++;
        if (i * 12 >= 0x300)
            return -9;
    }
    return i;
}
