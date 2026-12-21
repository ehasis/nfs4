/* seg266: file handle layer over fio_* (open for read / write / mapped, close, read, write, seek). */
#include "nfs4.h"

typedef int (*FileFallbackCb)(void *mem, char *path);

/* Opens path for reading. *handle_out = handle (0 on failure), *buf_out = fallback offset (0),
   *size_out = file size; buf_out/size_out may be NULL. Falls back to DAT_005c4284 + callback. */
/* 0x54d640 */
int file_open_read(char *path, int *handle_out, int *buf_out, int *size_out)
{
    int dummy_buf;
    unsigned int dummy_size;
    unsigned int flags = 0x205;
    int result = 0;
    int off;

    if (buf_out == NULL)
        buf_out = &dummy_buf;
    if (size_out == NULL)
        size_out = (int *)&dummy_size;
    *size_out = 0;
    *buf_out = 0;
    if (fio_open(path, flags, 0, (unsigned int *)handle_out) == 0) {
        if ((*(FileFallbackCb *)&DAT_005c4308) != NULL && DAT_005c4284 != 0) {
            if (fio_open(&DAT_005c4284, flags, 0, (unsigned int *)handle_out) != 0) {
                DAT_005c4310 = fio_read(*handle_out, DAT_005c4304, DAT_005c4310);
                if (DAT_005c4310 != 0) {
                    off = (*(FileFallbackCb *)&DAT_005c4308)(DAT_005c4304, path);
                    *buf_out = off;
                    if (off != 0 && fio_seek(*handle_out, off) != 0) {
                        *size_out = *DAT_005c430c;
                        return 1;
                    }
                }
                fio_close(*handle_out);
                *handle_out = 0;
                return 0;
            }
        }
        return result;
    }
    result = 1;
    if (fio_get_info(*handle_out, NULL, NULL, (unsigned int *)size_out, NULL) == 0) {
        fio_close(*handle_out);
        *handle_out = 0;
        *size_out = 0;
        return 0;
    }
    return result;
}

/* file_open_read with the mode flag set to flag (the original leaves file_open_read's result in EAX) */
/* 0x54d790 */
int file_open_read_with_flag(char *path, int *handle_out, int *buf_out, int *size_out, int flag)
{
    unsigned int saved;
    int r;

    saved = g_quiet_flag;
    g_quiet_flag = flag;
    r = file_open_read(path, handle_out, buf_out, size_out);
    g_quiet_flag = saved;
    return r;
}

/* create/truncate for writing; *size_out = size, *a = 0 */
/* 0x54d7c0 */
int file_open_write(char *path, int *handle_out, int *a, int *size_out)
{
    int dummy_a;
    unsigned int dummy_size;
    int result;

    if (a == NULL)
        a = &dummy_a;
    if (size_out == NULL)
        size_out = (int *)&dummy_size;
    result = fio_open(path, 0x232, 0, (unsigned int *)handle_out);
    if (result == 0) {
        *handle_out = 0;
        *size_out = 0;
    } else {
        result = 1;
        if (fio_get_info(*handle_out, NULL, NULL, (unsigned int *)size_out, NULL) == 0) {
            fio_close(*handle_out);
            *handle_out = 0;
            result = 0;
            *size_out = 0;
            *a = 0;
            return result;
        }
    }
    *a = 0;
    return result;
}

/* opens path memory-mapped; returns the view pointer (0 on failure) */
/* 0x54d850 */
void *file_open_mapped(char *path, unsigned int *handle_out, int *buf_out, int *size_out)
{
    int dummy_buf;
    unsigned int dummy_size;
    unsigned int flags = 0x805;
    char *result = 0;
    void *mem;
    int off;

    if (buf_out == NULL)
        buf_out = &dummy_buf;
    if (size_out == NULL)
        size_out = (int *)&dummy_size;
    *size_out = 0;
    *buf_out = 0;
    if (fio_open(path, flags, 0, handle_out) == 0) {
        if ((*(FileFallbackCb *)&DAT_005c4308) != NULL && DAT_005c4284 != 0) {
            if (fio_open(&DAT_005c4284, flags, 0, handle_out) != 0) {
                mem = fio_get_memory_ptr(*handle_out);
                off = (*(FileFallbackCb *)&DAT_005c4308)(mem, path);
                *buf_out = off;
                result = (char *)mem + off;
                *size_out = *DAT_005c430c;
                return result;
            }
        }
        return result;
    }
    if (fio_get_info(*handle_out, NULL, NULL, (unsigned int *)size_out, NULL) == 0) {
        fio_close(*handle_out);
        *handle_out = 0;
        *size_out = 0;
    } else {
        result = (char *)fio_get_memory_ptr(*handle_out);
    }
    return result;
}

/* 0x54d940 */
int file_close(unsigned int handle)
{
    return fio_close(handle);
}

/* 0x54d950 */
int file_read(unsigned int handle, void *buf, unsigned int n)
{
    return fio_read(handle, buf, n);
}

/* 0x54d960 */
int file_write(unsigned int handle, void *buf, unsigned int n)
{
    return fio_write(handle, buf, n);
}

/* seek, then (if the seek succeeded) re-read the position; returns fio_tell's value, 0 on seek failure */
/* 0x54d970 */
int file_set_pos_and_sync(unsigned int handle, int pos)
{
    if (fio_seek(handle, pos) == 0)
        return 0;
    return fio_tell(handle);
}
