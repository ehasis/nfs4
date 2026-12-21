/* seg500: shape library: EA RefPack (0x10fb) decoder. */
#include "nfs4.h"

/* RefPack decode. src: header (flags byte 0x10|1 = extra 3-byte compressed size, 0xfb), BE24 unpacked
   size; returns the unpacked size (0 when src is NULL). flag == 0: only read the size, do not decode. */
/* 0x57e3e4 */
unsigned int shp_decode_refpack(unsigned short *src, unsigned int *dst, int flag)
{
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dst;
    unsigned char *r;
    unsigned int size = 0;
    unsigned int cmd, n, off, len;

    if (s == NULL)
        return 0;
    {
        unsigned char b0 = s[0];
        s += 2;
        if (b0 & 1)
            s += 3;
    }
    size = ((unsigned int)s[0] << 16) | ((unsigned int)s[1] << 8) | s[2];
    s += 3;
    if (flag == 0)
        return size;

    for (;;) {
        cmd = s[0];
        if (cmd < 0x80) {
            /* 2-byte command: 0-3 literals, then copy 3..10 bytes from offset up to 0x7ff */
            n = cmd & 3;
            off = ((cmd >> 5) << 8) | s[1];
            len = ((cmd & 0x1c) >> 2) + 3;
            s += 2;
        } else if (cmd < 0xc0) {
            /* 3-byte command */
            n = (s[1] >> 6) & 3;
            off = ((unsigned int)(s[1] & 0x3f) << 8) | s[2];
            len = (cmd & 0x3f) + 4;
            s += 3;
        } else if (cmd < 0xe0) {
            /* 4-byte command */
            n = cmd & 3;
            off = ((cmd & 0x10) << 12) | ((unsigned int)s[1] << 8) | s[2];
            len = (s[3] | (((cmd >> 2) & 3) << 8)) + 5;
            s += 4;
        } else if (cmd < 0xfc) {
            /* literal run of 4..128 bytes (in dwords) */
            n = ((cmd & 0x1f) + 1) * 4;
            s++;
            while (n--)
                *d++ = *s++;
            continue;
        } else {
            /* stop code: 0-3 trailing literals */
            n = cmd & 3;
            s++;
            while (n--)
                *d++ = *s++;
            break;
        }
        while (n--)
            *d++ = *s++;
        r = d - 1 - off;
        while (len--)
            *d++ = *r++;
    }
    return size;
}
