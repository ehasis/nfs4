/* seg209: sound bank API (sndbank_relocate_to). */
#include "nfs4.h"

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* the bank table (12 bytes per handle): +0 the bank data pointer (a pointer slot, R09a) */
#define BANK_DATA(h)    (*(char **)PSLOT_DATA((char *)NFS4_BLK(g_banks) + (h) * 12))


/* copies the bank to dest and rebases its entry pointers (+0xc, or +0x14 for type 4 banks) */
/* 0x5482b0 */
int sndbank_relocate_to(void *dest_, int handle)
{
    char *dest = (char *)dest_;
    char *old, *p;
    int size, off, i;

    if (snd_ready_flag == 0)
        return -10;
    size = sndbank_get_size(handle);
    if (size < 0)
        return size;
    bcopy(BANK_DATA(handle), dest, size);
    BUF_COPY(dest, BANK_DATA(handle));      /* the side vector of the bank goes with the copy (D36) */
    old = BANK_DATA(handle);
    off = 0;
    for (i = 0; i < (int)*(unsigned short *)(old + 6); i++) {
        if (*(char *)(old + 4) == 4) {
            p = *(char **)PSLOT_BUF(old, old + off + 0x14);
            if (p != 0)
                *(char **)PSLOT_BUF(dest, dest + off + 0x14) = dest + (p - old);
        } else {
            p = *(char **)PSLOT_BUF(old, old + off + 0xc);
            if (p != 0)
                *(char **)PSLOT_BUF(dest, dest + off + 0xc) = dest + (p - old);
        }
        off += 4;
    }
    BANK_DATA(handle) = dest;
    return 0;
}
