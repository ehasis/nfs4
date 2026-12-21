/* seg204: file_exists (platform library). */
#include "nfs4.h"


/* 1 if the file can be opened (opens it via file_open_read and closes it again) */
/* 0x547de0 */
int file_exists(char *name)
{
    int handle, buf, size, result;
    unsigned int saved;

    saved = g_quiet_flag;
    g_quiet_flag = 0;
    file_open_read(name, &handle, &buf, &size);
    if (handle == 0) {
        result = handle;
    } else {
        file_close(handle);
        result = 1;
    }
    g_quiet_flag = saved;
    return result;
}
