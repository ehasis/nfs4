/* seg210: sound bank API (sndbank_add_sample). */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* registers a sample in the first free entry slot (+0x14 == 0) of the bank */
/* 0x548380 */
int sndbank_add_sample(int handle, int *out_index, void *data)
{
    int tmp[768];      /* scratch table for sndeng_register_entry: every 3rd dword = -1, rest uninitialised */
    int i, idx, r;
    char *bank, *slot;

    if (snd_ready_flag == 0)
        return -10;
    if (sndeng_check_bank_handle(handle) != 0)
        return -8;
    for (i = 0; i < 256; i++)
        tmp[i * 3] = -1;
    bank = BANK_DATA(handle);
    slot = bank;
    idx = 0;
    for (;;) {
        if (idx >= (int)*(unsigned short *)(bank + 6))
            return -9;
        if (*(char **)PSLOT_BUF(bank, slot + 0x14) == 0)
            break;
        slot += 4;
        idx++;
    }
    r = sndeng_register_entry(data, data, tmp);
    if (r >= 0) {
        *(void **)PSLOT_BUF(bank, slot + 0x14) = data;
        *out_index = idx;
    }
    return r;
}
