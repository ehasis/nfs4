/* seg251: file_load_with_default_ext. */
#include "nfs4.h"
#include <string.h>


/* copy name to a 512-byte buffer, append the default extension if the last component has no '.' */
/* 0x54c4a0 */
void *file_load_with_default_ext(char *name, unsigned int arg)
{
    char buf[512];
    char *p;
    char c;

    strcpy(buf, name);
    p = buf + strlen(buf) - 1;
    if (p > buf) {
        for (;;) {
            c = *p;
            if (c == '.' || c == ':' || c == '/' || c == 0x5c)
                break;
            p--;
            if (p <= buf)
                break;
        }
    }
    /* empty name: the original reads buf[-1] here (stack garbage) */
    if (*p != '.')
        strcat(buf, DAT_005c3ac4);
    return file_load_unpacked(buf, arg);
}
