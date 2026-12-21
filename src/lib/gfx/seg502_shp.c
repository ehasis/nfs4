/* seg502: shape library: pair-encoding (byte pair) decoder. */
#include "nfs4.h"


/* expand one symbol through the pair tables into the output */
/* 0x57e970 */
void shp_pairenc_emit(unsigned char sym)
{
    for (;;) {
        if (g_pe_kind[sym] == 0) {
            *g_pe_out++ = sym;
            return;
        }
        shp_pairenc_emit(g_pe_left[sym]);
        sym = g_pe_right[sym];
    }
}

/* header: 2 bytes (0x47fb: 3 more), BE24 unpacked size, escape byte, pair count, pairs (code,left,right);
   the original leaves the table pointers (0xa1e314/1c/20) pointing into its dead stack frame. */
/* 0x57e9c0 */
int shp_decode_pairenc(unsigned char *src, unsigned char *dst)
{
    unsigned char left[256], right[256], kind[256];
    int size = 0;
    unsigned char *s;
    unsigned int hdr, i, count, code;

    g_pe_out = dst;
    g_pe_kind = kind;
    g_pe_left = left;
    g_pe_right = right;
    s = src;
    if (src != NULL) {
        hdr = ((unsigned int)s[0] << 8) + s[1];
        s += 2;
        if (hdr == 0x47fb)
            s += 3;
        size = (int)(((unsigned int)s[0] << 16) | ((unsigned int)s[1] << 8) | s[2]);
        s += 3;
        for (i = 0; i < 256; i++)
            kind[i] = 0;
        kind[s[0]] = 1;           /* escape byte */
        s++;
        count = *s++;
        for (i = 0; i < count; i++) {
            code = s[0];
            left[code] = s[1];
            right[code] = s[2];
            kind[code] = 0xff;
            s += 3;
        }
        for (;;) {
            code = *s++;
            if (kind[code] == 0) {
                *g_pe_out++ = (unsigned char)code;
            } else if (kind[code] == 0xff) {
                shp_pairenc_emit(left[code]);
                shp_pairenc_emit(right[code]);
            } else {
                code = *s++;
                if (code == 0)
                    break;
                *g_pe_out++ = (unsigned char)code;
            }
        }
    }
    g_pe_src = s;
    return size;
}
