/* seg047: blob file handling (open with 16-byte header check, close, size, body read, offset table). */
#include "nfs4.h"
#include <string.h>


/* opens path, reads the 16-byte header (magic + version 0xb); returns the handle or 0 */
/* 0x45e4c0 */
unsigned int blob_open_checked(char *path)
{
    int buf, sz;

    if (g_blob_handle != 0)
        blob_close(g_blob_handle);
    file_open_read(path, (int *)&g_blob_handle, &buf, &sz);
    if (file_read(g_blob_handle, (&g_blob_hdr), 0x10) != 0) {
        if (strncmp((&g_blob_hdr), &DAT_00593969, 4) == 0 && g_blob_version == 0xb)
            return g_blob_handle;
    }
    file_close(g_blob_handle);
    g_blob_handle = 0;
    return 0;
}

/* 0x45e560 */
void blob_close(unsigned int handle)
{
    file_close(handle);
    g_blob_handle = 0;
}

/* 0x45e580 */
int blob_get_size(void)
{
    return g_blob_size;
}

/* seeks past the 16-byte header and reads size-0x10 bytes into dst */
/* 0x45e5a0 */
int blob_read_body(unsigned int handle, void *dst)
{
    file_set_pos_and_sync(handle, 0x10);
    file_read(handle, dst, g_blob_size - 0x10);
    return 1;
}

/* 0x45e5e0 */
int blob_get_field_8(void)
{
    return g_blob_field8;
}

/* self-relative offset table entry */
/* 0x45e600 */
char *blob_offset_table_get(char *base, int idx)
{
    return base + *(int *)(base + idx * 4);
}
