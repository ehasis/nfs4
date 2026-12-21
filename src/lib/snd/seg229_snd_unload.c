/* seg229: sound bank unloading. */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* unloads entries 0..count-1 of a bank through the engine, with a scratch table of -1 markers */
/* 0x54a860 */
int snd_clear_bank_entries(int bank, int count)
{
    int tmp[768];      /* every 3rd dword = -1, rest uninitialised (as in the original) */
    int i;

    for (i = 0; i < 256; i++)
        tmp[i * 3] = -1;
    for (i = 0; i < count; i++)
        sndeng_unload_bank_entry(bank, i, tmp);
    return 0;
}

/* 0x54a8ac */
int snd_unload_bank_wrap(int bank)
{
    return snd_unload_bank(bank);
}

/* bank -1 unloads all 0x40 banks; otherwise stops the bank voices, clears its entries and its table slot */
/* 0x54a8b8 */
int snd_unload_bank(int bank)
{
    int i;
    char *hdr, *v;

    if (snd_ready_flag == 0)
        return -10;
    if (bank == -1) {
        for (i = 0; i < 0x40; i++)
            snd_unload_bank(i);
        return 0;
    }
    if (sndeng_check_bank_handle(bank) != 0)
        return -8;
    hdr = BANK_DATA(bank);
    for (v = (((char *)&g_voice_base)); v != (char *)&(&g_banks)[0]; v += 100) {
        if ((*(int *)(v + 7) >> 24) == bank)
            snd_stop_voice(*(unsigned int *)v);
    }
    snd_clear_bank_entries(bank, *(unsigned short *)(hdr + 6));
    BANK_DATA(bank) = 0;
    *(char *)&(&g_banks)[bank * 3 + 2] = 0;
    return 0;
}
