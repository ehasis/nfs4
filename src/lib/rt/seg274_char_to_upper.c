/* seg274: character helper. */
#include "nfs4.h"

/* ASCII a..z to upper case (signed compares, other values unchanged) */
/* 0x551620 */
int char_to_upper(int c)
{
    if (c >= 0x61 && c <= 0x7a)
        c -= 0x20;
    return c;
}
