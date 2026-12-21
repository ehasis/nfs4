/* seg330: sound bank query (snd_bank_has_entry). */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* 1 when entry `index` of the bank has a data pointer, 0 when empty/out of range, -8 bad bank */
/* 0x55ffa0 */
int snd_bank_has_entry(int bank, int index)
{
    char *hdr;

    if (snd_ready_flag == 0)
        return -10;
    if (sndeng_check_bank_handle(bank) != 0)
        return -8;
    hdr = BANK_DATA(bank);
    if (index < (int)*(unsigned short *)(hdr + 6)) {
        if (*(char *)(hdr + 4) == 4) {
            if (*(char **)PSLOT_BUF(hdr, hdr + index * 4 + 0x14) != 0)
                return 1;
        } else if (*(char **)PSLOT_BUF(hdr, hdr + index * 4 + 0xc) != 0) {
            return 1;
        }
    }
    return 0;
}
