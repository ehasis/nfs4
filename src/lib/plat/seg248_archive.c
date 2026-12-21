/* seg248: archive formats (0xc0fb little archive, BIGF), entry lookup, and fx_atan2_16. */
#include "nfs4.h"
#include <string.h>


#define RD32(p) (*(unsigned int *)(p))

static unsigned int be16(const unsigned char *p) { return ((unsigned int)p[0] << 8) | p[1]; }
static unsigned int be24(const unsigned char *p) { return ((unsigned int)p[0] << 16) | ((unsigned int)p[1] << 8) | p[2]; }
static unsigned int be32(const unsigned char *p) { return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3]; }

/* 1 = 0xc0fb archive, 2 = BIGF, 0 = unknown */
/* 0x54bda0 */
int archive_get_format(unsigned int *hdr)
{
    const unsigned char *p = (const unsigned char *)hdr;

    if (be16(p) == 0xc0fb)
        return 1;
    if (be32(p) == 0x42494746)
        return 2;
    return 0;
}

/* directory size in bytes */
/* 0x54be00 */
unsigned int archive_get_header_size(unsigned int *hdr)
{
    const unsigned char *p = (const unsigned char *)hdr;

    switch (archive_get_format(hdr)) {
    case 1:
        return be16(p + 2) + 4;
    case 2:
        return be32(p + 12);
    }
    return 0;
}

/* Finds an entry by name (name != NULL) or by index (name == NULL). Returns a pointer to the entry
   name and stores its offset/size (0 when missing). The name prefilter of the 0xc0fb path compares
   the first dword and walks names with a hand-inlined strlen that assumes long names: reproduced. */
/* 0x54be60 */
unsigned int *archive_find_entry(unsigned int *hdr, unsigned int *name, int index, unsigned int *offset_out, unsigned int *size_out)
{
    unsigned char *base = (unsigned char *)hdr;
    unsigned char *end, *e;
    int count = 0;
    int fmt;

    end = base + archive_get_header_size(hdr);
    fmt = archive_get_format(hdr);
    if (fmt == 1) {
        for (e = base + 6; e < end; ) {
            if (name != NULL) {
                unsigned int key = RD32(name) | 0x20202020;
                for (;;) {
                    unsigned int w;
                    if (end <= e)
                        break;
                    if ((RD32(e + 6) | 0x20202020) == key)
                        break;
                    w = RD32(e + 10);
                    e += 14;
                    if (((w - 0x01010101) & 0x80808080) == 0) {
                        w = RD32(e);
                        e += 4;
                        while (((w - 0x01010101) & 0x80808080) == 0) {
                            w = RD32(e);
                            e += 4;
                        }
                    }
                    if (e[-4] == 0) { e -= 3; continue; }
                    if (e[-3] == 0) { e -= 2; continue; }
                    if (e[-2] == 0) { e -= 1; continue; }
                    if (e[-1] == 0) continue;
                    break;
                }
            }
            if ((name == NULL && count == index) ||
                (name != NULL && nfs4_stricmp((char *)(e + 6), (char *)name) == 0)) {
                if (offset_out != NULL)
                    *offset_out = be24(e);
                if (size_out != NULL)
                    *size_out = be24(e + 3);
                return (unsigned int *)(e + 6);
            }
            e += strlen((char *)(e + 6)) + 7;
            count++;
        }
    } else if (fmt == 2) {
        for (e = base + 16; e < end; ) {
            if ((name == NULL && count == index) ||
                (name != NULL && nfs4_stricmp((char *)(e + 8), (char *)name) == 0)) {
                if (offset_out != NULL)
                    *offset_out = be32(e);
                if (size_out != NULL)
                    *size_out = be32(e + 4);
                return (unsigned int *)(e + 8);
            }
            e += strlen((char *)(e + 8)) + 9;
            count++;
        }
    }
    if (offset_out != NULL)
        *offset_out = 0;
    if (size_out != NULL)
        *size_out = 0;
    return NULL;
}

/* 0x54c0b0 */
unsigned int *archive_find_entry_wrap(unsigned int *hdr, unsigned int *name, int index, unsigned int *offset_out, unsigned int *size_out)
{
    return archive_find_entry(hdr, name, index, offset_out, size_out);
}

/* offset of the named entry (0 if name is NULL or missing); its size goes to DAT_009e7f98 */
/* 0x54c0c0 */
int archive_find_offset_by_name(unsigned int *hdr, unsigned int *name)
{
    unsigned int offset = 0;

    if (name == NULL)
        return 0;
    archive_find_entry_wrap(hdr, name, 0, &offset, &DAT_009e7f98);
    return offset;
}

/* hdr + offset of entry index, 0 if missing */
/* 0x54c0f0 */
void *archive_get_entry_ptr_by_index(void *hdr, int index)
{
    unsigned int offset;
    void *r;

    r = archive_find_entry_wrap((unsigned int *)hdr, NULL, index, &offset, &DAT_009e7f98);
    if (r != 0)
        r = (char *)hdr + offset;
    return r;
}

/* hdr + offset of the named entry, 0 if missing */
/* 0x54c120 */
void *archive_get_entry_ptr_by_name(void *hdr, char *name)
{
    int offset;

    offset = archive_find_offset_by_name((unsigned int *)hdr, (unsigned int *)name);
    if (offset == 0)
        return 0;
    return (char *)hdr + offset;
}

/* out[i] = entry pointer of the i-th name of a comma separated list (the list is patched in place
   while scanning and restored) */
/* 0x54c140 */
void archive_get_entry_ptrs_from_list(void *hdr, char *names, void **out)
{
    char *start = names;
    char *p, *comma;

    for (;;) {
        p = start;
        for (;;) {
            if (*p == ',') { comma = p; break; }
            if (*p == 0) { comma = NULL; break; }
            p++;
            if (*p == ',') { comma = p; break; }
            if (*p++ == 0) { comma = NULL; break; }
        }
        if (comma != NULL)
            *comma = 0;
        *out++ = archive_get_entry_ptr_by_name(hdr, start);
        if (comma == NULL)
            break;
        *comma = ',';
        start = comma + 1;
    }
}

/* number of directory entries */
/* 0x54c190 */
unsigned int archive_get_entry_count(unsigned int *hdr)
{
    const unsigned char *p = (const unsigned char *)hdr;

    switch (archive_get_format(hdr)) {
    case 1:
        return be16(p + 4);
    case 2:
        return be32(p + 8);
    }
    return 0;
}

/* copies the name of entry index to dst ("" when missing; the original then returns NULL, not dst) */
/* 0x54c1f0 */
char *archive_copy_entry_name(void *hdr, int index, char *dst)
{
    unsigned int *name;

    name = archive_find_entry((unsigned int *)hdr, NULL, index, NULL, NULL);
    if (name == NULL) {
        *dst = 0;
        return NULL;
    }
    strcpy(dst, (char *)name);
    return dst;
}

/* 16-bit angle (0x2000 = 45 degrees) of the vector (b, a): octant folding + table interpolation */
/* 0x54c260 */
int fx_atan2_16(int a, int b)
{
    unsigned int flags = 0;
    unsigned int rem, q, den, frac;
    int iv, t, idx, i;

    if (b < 0) {
        flags = 2;
        b = -b;
    }
    if (a < 0) {
        a = -a;
        flags |= 4;
    }
    if (a == b) {
        iv = 0x2000;
        switch (flags) {
        case 2: return 0x8000 - iv;
        case 4: return -iv;
        case 6: return iv - 0x8000;
        }
        return iv;
    }
    if (b < a) {
        flags |= 1;
        t = a;
        a = b;
        b = t;
    }
    /* (a << 32) / b with the runtime's restoring division (rt_udiv64_by_32): 32-bit remainder wraps */
    den = (unsigned int)b;
    rem = (unsigned int)a;
    q = 0;
    for (i = 0; i < 32; i++) {
        q += q;
        rem += rem;
        if (rem >= den) {
            q++;
            rem -= den;
        }
    }
    idx = q >> 24;
    frac = (q >> 8) & 0xffff;
    iv = (&g_atan_tbl)[idx] + (int)(((unsigned int)((&g_atan_tbl)[idx + 1] - (&g_atan_tbl)[idx]) * frac) >> 16);
    switch (flags) {
    case 1: return 0x4000 - iv;
    case 2: return 0x8000 - iv;
    case 3: return iv + 0x4000;
    case 4: return -iv;
    case 5: return iv - 0x4000;
    case 6: return iv - 0x8000;
    case 7: return -0x4000 - iv;
    }
    return iv;
}
