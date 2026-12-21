/* seg298: platform library, read a whole file into a caller buffer. */
#include "nfs4.h"


/* reads the whole file `name` into `buf`; returns buf (0 if the file is missing or empty) */
/* 0x555300 */
void *file_read_whole(char *name, void *buf)
{
    int handle, fbuf, size;

    sndeng_pump_callback(0x190);
    file_open_read(name, &handle, &fbuf, &size);
    if (size == 0)
        return 0;       /* the original does not close the handle here */
    sndeng_pump_callback((unsigned int)(size / 450 + 0x190));
    file_read((unsigned int)handle, buf, (unsigned int)size);
    (*(int *)&g_last_read_size) = size;
    file_close((unsigned int)handle);
    return buf;
}

/* file_read_whole with the global at 0x5c39b0 cleared meanwhile */
/* 0x555380 */
void *file_read_whole_nodefer(char *name, void *buf)
{
    unsigned int saved = g_quiet_flag;
    void *r;

    g_quiet_flag = 0;
    r = file_read_whole(name, buf);
    g_quiet_flag = saved;
    return r;
}
