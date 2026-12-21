/* seg464: EA sound header tag reader (snd_hdr_next_tag). */
#include "nfs4.h"

/* Reads the next header item at *pp. 0xfc = padding (skipped), 0xff = end of header (returns 0, the
   tag is still stored). Tags 0xfd/0xfe carry no value. Other tags: length byte (0xff = a 4-byte
   big-endian length follows), then a big-endian value of 1..4 bytes (*value) whose address is
   returned in *data; *pp is advanced past the item. data: the address of the caller's pointer
   variable (R09a: void * so that callers with any pointer type need no cast). */
/* 0x5799d0 */
int snd_hdr_next_tag(unsigned char **pp, unsigned int *tag, int *value, void *data)
{
    unsigned char b;
    unsigned int nbytes;
    unsigned char *p;

    while ((b = **pp) == 0xfc)
        *pp = *pp + 1;
    *tag = b;
    if (b == 0xff)
        return 0;
    p = *pp + 1;
    *pp = p;
    if (*tag == 0xfd || *tag == 0xfe)
        return 1;
    nbytes = *p;
    if (nbytes == 0xff) {
        *pp = p + 1;
        nbytes = rt_read_be_signed(p + 1, 4);
        *pp = *pp + 3;
    }
    *pp = *pp + 1;
    if ((int)nbytes >= 0 && (int)nbytes <= 4) {
        *value = rt_read_be_signed(*pp, (int)nbytes);
        *(unsigned char **)data = *pp;
    }
    *pp = *pp + nbytes;
    return 1;
}
