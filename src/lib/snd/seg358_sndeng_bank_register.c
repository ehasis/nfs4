/* seg358: sound engine bank loader: relocates the entry offset table of a bank blob. */
#include "nfs4.h"

/* Walks the u16 entry count at bank+6. The offset table starts at bank+0x14 for bank type 4 and
   at bank+0xc otherwise; each non-zero relative offset is turned into an absolute pointer (in
   place) and the entry is registered. Returns 7 if every registration returned 7, else 8. */
/* 0x563ad0 */
int sndeng_bank_register_entries(void *bank, void *arg)
{
    struct { int tag; int pad[2]; } tmp[256];   /* scratch table handed to sndeng_register_entry */
    char *b = (char *)bank;
    int result = 7;
    int i, off, count;
    char *slot;                 /* an offset-table slot: a relative int, then the entry pointer (R09a) */
    char *entry;

    for (i = 0; i < 256; i++)
        tmp[i].tag = -1;
    count = *(unsigned short *)(b + 6);
    off = 0;
    for (i = 0; i < count; i++, off += 4) {
        if (b[4] == 4) {
            slot = b + off + 0x14;
            if (*(int *)slot == 0)
                continue;
            entry = b + 0x14 + off + *(int *)slot;
        } else {
            slot = b + off + 0xc;
            if (*(int *)slot == 0)
                continue;
            entry = b + 0xc + off + *(int *)slot;
        }
        *(char **)PSLOT_BUF(b, slot) = entry;     /* on x86-64 in the side vector of the bank; the file's offset stays (D36) */
        if (sndeng_register_entry(entry, arg, tmp) != 7)
            result = 8;
    }
    return result;
}
