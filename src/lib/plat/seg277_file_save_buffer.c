/* seg277: platform library, write a buffer to a file. */
#include "nfs4.h"


/* creates `name` and writes `size` bytes; returns what file_write returned (0 if the file cannot be created) */
/* 0x551720 */
int file_save_buffer(char *name, void *data, unsigned int size)
{
    int handle, a, fsize;
    int n;

    if (file_open_write(name, &handle, &a, &fsize) == 0)
        return 0;
    n = file_write((unsigned int)handle, data, size);
    file_close((unsigned int)handle);
    return n;
}

/* file_save_buffer with the global at 0x5c39b0 cleared meanwhile */
/* 0x551770 */
int file_save_buffer_quiet(char *name, void *data, unsigned int size)
{
    unsigned int saved = g_quiet_flag;
    int r;

    g_quiet_flag = 0;
    r = file_save_buffer(name, data, size);
    g_quiet_flag = saved;
    return r;
}
