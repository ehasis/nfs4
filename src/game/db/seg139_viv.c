/* seg139: VIV (BIGF-style) archive header loading and entry lookup. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

static unsigned int bswap32(unsigned int v)
{
    return (v << 24) | ((v & 0xff00) << 8) | ((v & 0xff0000) >> 8) | (v >> 24);
}

/* opens the archive, reads the BE header size at +0xc, loads the whole header, swaps dwords 0/2/3 */
/* 0x510620 */
unsigned int *viv_load_header(char *path, void **file_out)
{
    unsigned int size;
    unsigned int *dst;

    *file_out = nfs4_fopen(path, &DAT_0059e523);
    if (*file_out == 0)
        return NULL;
    fseek(*file_out, 0xc, 0);
    if (fread((char *)&size, 4, 1, *file_out) != 1) {
        fclose(*file_out);
        *file_out = 0;
        return NULL;
    }
    size = bswap32(size);
    dst = mem_alloc(&DAT_0059e526, size + 0x10, 0x10);
    if (dst == NULL) {
        fclose(*file_out);
        *file_out = 0;
        return NULL;
    }
    memset(dst, 0, size + 0x10);
    fseek(*file_out, 0, 0);
    if (fread((char *)dst, size + 0x10, 1, *file_out) != 1) {
        fclose(*file_out);
        *file_out = 0;
        memset(dst, 0, size + 0x10);
        mem_free(dst);
        return NULL;
    }
    dst[0] = bswap32(dst[0]);
    dst[3] = bswap32(dst[3]);
    dst[2] = bswap32(dst[2]);
    return dst;
}

/* 0x510850 */
void viv_close(void *header, void **file)
{
    mem_free(header);
    if (file != NULL && *file != 0) {
        fclose(*file);
        *file = 0;
    }
}

/* looks up the basename (after the last backslash, at most 29 chars copied) */
/* 0x510890 */
void viv_find_entry_by_path(void *header, char *path, unsigned int *offset, unsigned int *size)
{
    char name[32];
    char *slash = strrchr(path, '\\');
    char *base = path;

    if (slash != NULL)
        base = slash + 1;
    strncpy(name, base, 0x1d);
    viv_find_entry(header, name, offset, size);
}

/* entries start at header+0x10: BE offset, BE size, NUL-terminated name; count at header+8 */
/* 0x5108f0 */
void viv_find_entry(void *header, char *name, unsigned int *offset, unsigned int *size)
{
    unsigned int *ent = (unsigned int *)((char *)header + 0x10);
    unsigned int i = 0;
    char *p;

    while (1) {
        if (*(unsigned int *)((char *)header + 8) <= i) {
            *offset = 0;
            *size = 0;
            return;
        }
        if (nfs4_stricmp(name, (char *)(ent + 2)) == 0)
            break;
        for (p = (char *)(ent + 2); *p != '\0'; p++)
            ;
        ent = (unsigned int *)(p + 1);
        i++;
    }
    *offset = bswap32(ent[0]);
    *size = bswap32(ent[1]);
}
