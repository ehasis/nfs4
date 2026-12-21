/* seg499: shape library: canonical Huffman decoder (0x30fb/0x32fb/0x34fb) and RLE decoder (tag 0x4a). */
#include "nfs4.h"

/* ---- bit reader. The original keeps a 32-bit window refilled 16 bits at a time; every decision it
   makes uses only valid bits, so reading from an absolute bit position gives the same results. ---- */
typedef struct {
    const unsigned char *p;   /* start of the bit stream (big-endian bytes) */
    unsigned int pos;         /* bit position */
} HBits;

/* the next n bits (1..32) without consuming them */
static unsigned int hb_peek(HBits *b, int n)
{
    const unsigned char *q = b->p + (b->pos >> 3);
    unsigned int s = b->pos & 7;
    unsigned int w = ((unsigned int)q[0] << 24) | ((unsigned int)q[1] << 16) | ((unsigned int)q[2] << 8) | q[3];

    if (s)
        w = (w << s) | (q[4] >> (8 - s));
    return w >> (32 - n);
}

static unsigned int hb_get(HBits *b, int n)
{
    unsigned int v = hb_peek(b, n);
    b->pos += n;
    return v;
}

/* variable-length number (>= 4): "1xx" = 4..7; otherwise z zeros, a 1, then z+2 bits: (1 << (z+2)) + bits.
   When the 1 is not within the next 16 bits the original counts one extra bit (z+3): reproduced. */
static unsigned int hb_number(HBits *b)
{
    unsigned int w = hb_peek(b, 32), v;
    int z, c;

    if (w & 0x80000000u) {
        b->pos += 3;
        return w >> 29;
    }
    if ((w >> 16) != 0) {
        z = 0;
        while (((w >> (31 - z)) & 1) == 0)
            z++;
        b->pos += z + 1;
        c = z + 2;
    } else {
        z = 16;
        while (hb_peek(b, z + 1) == 0)   /* all zeros so far */
            z++;
        b->pos += z + 1;
        c = z + 3;
    }
    v = hb_get(b, c);
    return v + (1u << c);
}

/* Decode a Huffman-coded block. src: type word (0x30fb / 0x32fb: running sum afterwards / 0x34fb: double
   running sum; bit 0 of byte 0 = 3 extra bytes follow), BE24 unpacked size, then the stream: escape byte,
   code length counts, symbol list (delta coded), data. Returns the unpacked size.
   The original with flag == 0 decodes through uninitialised tables (stack garbage); here it only reads the size. */
/* 0x57ce90 */
unsigned int shp_decode_huffman(unsigned char *src, unsigned char *dst, int flag)
{
    unsigned int size, hdr;
    const unsigned char *data;
    HBits bits;
    unsigned char esc, flags[256], list[512], tbl_len[256], tbl_sym[256];
    int cnt[40];
    unsigned int limit[40];
    int base[40];
    int L, lmax, total, code, i, k, esc_len = 0, idx;
    int pos_sym;
    unsigned char *out;

    if (src == NULL)
        return 0;
    hdr = (((unsigned int)src[0] << 8) | src[1]) & 0xfeff;
    if (src[0] & 1) {
        data = src + 8;
        size = ((unsigned int)src[5] << 16) | ((unsigned int)src[6] << 8) | src[7];
    } else {
        data = src + 5;
        size = ((unsigned int)src[2] << 16) | ((unsigned int)src[3] << 8) | src[4];
    }
    if (flag == 0)
        return size;

    bits.p = data;
    bits.pos = 0;
    esc = (unsigned char)hb_get(&bits, 8);

    /* code length counts: for each length L the number of codes, until the code space is full */
    for (i = 0; i < 40; i++) {
        cnt[i] = 0;
        limit[i] = 0xffffffffu;
        base[i] = 0;
    }
    code = 0;
    total = 0;
    L = 0;
    for (;;) {
        int n, shift;
        unsigned int lim;
        L++;
        base[L] = code * 2 - total;
        n = (int)hb_number(&bits) - 4;
        code = code * 2 + n;
        total += n;
        cnt[L] = n;
        lim = 0;
        shift = 16 - L;
        if (n != 0)
            lim = ((unsigned int)code << shift) & 0xffff;
        limit[L] = lim;
        if (n != 0 && lim == 0)
            break;
        if (L >= 30)
            break;
    }
    lmax = L;
    limit[lmax] = 0xffffffffu;

    /* symbol list: delta coded positions among the byte values not used yet (cyclic) */
    memset(flags, 0, sizeof(flags));
    {
        unsigned char sym = 0xff;
        for (i = 0; i < total && i < 512; i++) {
            int d = (int)hb_number(&bits) - 3;
            do {
                sym++;
                if (flags[sym] == 0)
                    d--;
            } while (d != 0);
            flags[sym] = 1;
            list[i] = sym;
        }
    }

    /* fast table for codes up to 8 bits: 0x40 = longer code, 0x60 = escape symbol */
    memset(tbl_len, 0x40, sizeof(tbl_len));
    memset(tbl_sym, 0, sizeof(tbl_sym));
    pos_sym = 0;
    idx = 0;
    for (L = 1; L <= lmax && L <= 8; L++) {
        int fill = 1 << (8 - L);
        for (k = 0; k < cnt[L]; k++) {
            unsigned char s = list[idx++];
            unsigned char len = (unsigned char)L;
            if (s == esc) {
                esc_len = L;
                len = 0x60;
            }
            for (i = 0; i < fill; i++) {
                tbl_sym[pos_sym] = s;
                tbl_len[pos_sym] = len;
                pos_sym++;
            }
        }
    }

    out = dst;
    for (;;) {
        unsigned int top = hb_peek(&bits, 8);
        unsigned char len = tbl_len[top];
        unsigned char sym;

        if (len <= 8) {
            bits.pos += len;
            *out++ = tbl_sym[top];
            continue;
        }
        if (len == 0x60) {
            L = esc_len;
        } else {
            unsigned int p16 = hb_peek(&bits, 16);
            L = 9;
            while (limit[L] <= p16)
                L++;
        }
        code = (int)hb_get(&bits, L);
        sym = list[code - base[L]];
        if (sym != esc) {
            *out++ = sym;
            continue;
        }
        /* escape: run of the previous byte, a literal byte, or end */
        {
            int n = (int)hb_number(&bits) - 4;
            if (n != 0) {
                unsigned char prev = out[-1];
                while (n-- > 0)
                    *out++ = prev;
                continue;
            }
            if (hb_get(&bits, 1) == 0) {
                *out++ = (unsigned char)hb_get(&bits, 8);
                continue;
            }
            break;
        }
    }

    if (hdr == 0x32fb) {
        unsigned char acc = 0;
        unsigned int j;
        for (j = 0; j < size; j++) {
            acc = (unsigned char)(acc + dst[j]);
            dst[j] = acc;
        }
    } else if (hdr == 0x34fb) {
        unsigned char a = 0, c = 0;
        unsigned int j;
        for (j = 0; j < size; j++) {
            c = (unsigned char)(c + dst[j]);
            a = (unsigned char)(a + c);
            dst[j] = a;
        }
    }
    return size;
}

/* RLE (tag 0x4a): header 'K1' (BE16 size at +2, data at +4) or BE24 size at +2 (data at +5).
   Each command byte: top 2 bits opcode, low 6 bits count n. 0: copy n bytes; 1: read a fill byte and
   fill n; 2: fill n with the PREVIOUS fill byte (initially 0); 3: copy one byte, then n-1 more output
   bytes made of the high nibble of that first byte plus the nibbles of following source bytes. */
/* 0x57e250 */
unsigned int shp_decode_rle_4a(unsigned int *src, unsigned int *dst)
{
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dst;
    unsigned char fill = 0;
    int size, rem, n;
    unsigned int op;

    if (((s[0] << 8) | s[1]) == 0x4b31) {
        size = (s[2] << 8) | s[3];
        s += 4;
    } else {
        size = (s[2] << 16) | (s[3] << 8) | s[4];
        s += 5;
    }
    rem = size;
    while (rem > 0) {
        unsigned char b = *s++;
        n = b & 0x3f;
        op = b >> 6;
        if (op == 0) {
            memcpy(d, s, n);
            s += n;
            rem -= n;
            d += n;
        } else if (op == 1 || op == 2) {
            if (op == 1)
                fill = *s++;
            memset(d, fill, n);
            rem -= n;
            d += n;
        } else {
            unsigned char first = *s++;
            unsigned char hi;
            *d++ = first;
            rem -= n;
            hi = first & 0xf0;
            n--;
            while (n > 0) {
                unsigned char v = *s;
                *d++ = (unsigned char)((v >> 4) | hi);
                s++;
                n--;
                if (n > 0) {
                    *d++ = (unsigned char)((v & 0x0f) | hi);
                    n--;
                }
            }
        }
    }
    return size;
}
