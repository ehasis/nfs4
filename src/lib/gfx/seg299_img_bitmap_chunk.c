/* seg299: image record chain walking (img_find_bitmap_chunk). Platform library. */
#include "nfs4.h"

/* Walks the chain of image records (next = signed offset in the top 24 bits of the first dword,
   0 ends it) and returns the first one whose tag byte is a bitmap kind (0x22-0x24, 0x29, 0x2a,
   0x2c-0x2e), or NULL. The original also does a dead lookup in the tag->class table first. */
/* 0x5553a0 */
unsigned int *img_find_bitmap_chunk(unsigned int *rec)
{
    unsigned int tag;
    int next;

    if (rec == NULL)
        return NULL;
    do {
        tag = *rec & 0xff;
        if (tag == 0x22 || tag == 0x24 || tag == 0x23 || tag == 0x29 || tag == 0x2a ||
            tag == 0x2c || tag == 0x2d || tag == 0x2e)
            return rec;
        next = (int)*rec >> 8;
        if (next != 0)
            rec = (unsigned int *)((char *)rec + next);
        else
            rec = NULL;
    } while (rec != NULL);
    return NULL;
}
