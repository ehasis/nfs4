/* seg297: platform library, file size queries (open, get the size, close). */
#include "nfs4.h"

/* size of the file `name`; `flag` is passed to file_open_read_with_flag (sets the global at 0x5c39b0 meanwhile) */
/* 0x5552a0 */
int file_get_size_and_free(char *name, int flag)
{
    int handle, buf, size;

    file_open_read_with_flag(name, &handle, &buf, &size, flag);
    if (handle != 0)
        file_close((unsigned int)handle);
    return size;
}

/* 0x5552e0 */
int file_get_size_a(char *name)
{
    return file_get_size_and_free(name, 1);
}

/* 0x5552f0 */
int file_get_size_b(char *name)
{
    return file_get_size_and_free(name, 0);
}
