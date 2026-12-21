/* seg241: sound voice API, start a sound from a request descriptor (snd_play_sound). */
#include "nfs4.h"

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))

/* -10 if the sound system is not initialised, else starts the voice */
/* 0x54b2d0 */
int snd_play_sound(int *desc)
{
    if (snd_ready_flag == 0)
        return -10;
    return snd_start_voice_from_desc(desc);
}

/* desc[0] = entry index, byte desc+4 = bank. Bank data: byte +4 = kind, ushort +6 = entry count,
   entry pointers at +0xc (or +0x14 when kind == 4). -8 on any invalid value. */
/* 0x54b2ec */
int snd_start_voice_from_desc(int *desc)
{
    int bank, entry, count;
    unsigned char *tab;

    bank = *(int *)((char *)desc + 1) >> 24;
    if (sndeng_check_bank_handle(bank) < 0)
        return -8;
    bank = *(int *)((char *)desc + 1) >> 24;
    tab = (unsigned char *)BANK_DATA(bank);
    entry = desc[0];
    if (entry < 0)
        return -8;
    count = *(unsigned short *)(tab + 6);
    if (count <= desc[0])
        return -8;
    if (tab[4] == 4)
        return sndeng_play_entry(*(char **)PSLOT_BUF(tab, tab + 0x14 + desc[0] * 4), desc);
    return sndeng_play_entry(*(char **)PSLOT_BUF(tab, tab + 0xc + desc[0] * 4), desc);
}
