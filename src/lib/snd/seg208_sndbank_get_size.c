/* seg208: sound bank API (sndbank_get_size). */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* size field (+8) of the bank header; -10 when the sound library is not initialised */
/* 0x548280 */
int sndbank_get_size(int handle)
{
    if (snd_ready_flag == 0)
        return -10;
    return *(int *)(BANK_DATA(handle) + 8);
}
