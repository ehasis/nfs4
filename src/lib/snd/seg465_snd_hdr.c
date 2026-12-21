/* seg465: EA sound headers (3D buffer create/remove) and fixed-point sin/cos by quadrant. */
#include "nfs4.h"

/* direct sound callbacks (stdcall, callee pops) */
typedef int (__stdcall *snd_create3d_fn)(int, int, int, int, int, int, void *);
typedef int (__stdcall *snd_removebuf_fn)(int);

/* Parses the header (tags 0x81 bits, 0x82 channels, 0x83, 0x84 rate, 0x85, 0x86/0x87, 0x88 offset,
   0x8a data, 0x92 type, 0x93 buffer slot) and, for type 2, creates the 3D buffer and marks the
   state byte 3. Always returns 8. A missing 0x8a/0x93 tag makes the original dereference NULL.
   arg3 (EBX) is clobbered by the original and never read (declared by the caller-side sigfix). */
/* 0x579a80 */
int snd_hdr_create_3d_buffer(unsigned char *hdr, char *base, void *arg3)
{
    unsigned char *cursor = hdr;
    unsigned int tag = 0;
    int value = 0;
    unsigned char *data = NULL;
    int v88 = 0, v85 = 0, v92 = 0;
    int bits = 0x10, ch = 1, rate = 0x5622, v83 = 0, v86 = -1, v87 = -1;
    unsigned char *d8a = NULL;     /* the 0x8a value field: gets the data pointer (a slot of the bank, R09a) */
    int *d93 = NULL;
    unsigned char *state = NULL;
    int fmt = 0;

    (void)arg3;
    for (;;) {
        if (snd_hdr_next_tag(&cursor, &tag, &value, &data) == 0)
            break;
        if (tag == 0x88)
            v88 = value;
        else if (tag == 0x8a)
            d8a = data;
        else if (tag == 0x93)
            d93 = (int *)data;
        else if (tag == 0x85)
            v85 = value;
        else if (tag == 0x81)
            bits = value;
        else if (tag == 0x82)
            ch = value;
        else if (tag == 0x84)
            rate = value;
        else if (tag == 0x83)
            v83 = value;
        else if (tag == 0x86)
            v86 = value;
        else if (tag == 0x87)
            v87 = value;
        else if (tag == 0x92) {
            v92 = value;
            state = data;
        } else if (tag == 0xfe)
            break;
    }
    *(char **)PSLOT_BUF(hdr, d8a) = base + v88;   /* in the side vector of the sample header (D36) */
    if (v92 == 2) {
        if (v83 == 7) {
            fmt = 3;
        } else if (v83 == 9) {
            fmt = 4;
        } else if (v83 == 0) {
            if (bits == 0x10)
                fmt = 0;
            else if (bits == 8)
                fmt = v92;
            /* else: the original passes uninitialised stack as the format */
        }
        *d93 = (*(snd_create3d_fn *)&p_iSNDdirectcreate3dbuf)(ch, fmt, rate, v85, v86, v87, *(char **)PSLOT_BUF(hdr, d8a));
        if (*d93 != 0)
            *state = 3;
    }
    return 8;
}

/* Scans the header for 0x92 (type, and the address after it) and 0x93 (buffer slot); for type 3 marks
   that byte 2 and removes the direct buffer, returning its result (0 otherwise). */
/* 0x579c5c */
int snd_hdr_remove_direct_buf(unsigned char *hdr, void *arg)
{
    unsigned char *cursor = hdr;
    unsigned char *state = NULL;
    (void)arg;
    unsigned int tag = 0;
    int value = 0;
    unsigned char *data = NULL;
    int type = 0;
    int *d93 = NULL;

    for (;;) {
        if (snd_hdr_next_tag(&cursor, &tag, &value, &data) == 0)
            break;
        if (tag == 0x93) {
            d93 = (int *)data;
        } else if (tag == 0x92) {
            type = value;
            state = cursor;
        } else if (tag == 0xfe)
            break;
    }
    if (type != 3)
        return 0;
    *state = 2;
    return (*(snd_removebuf_fn *)&p_iSNDdirectremovebuf)(*d93);
}

/* angle bits 8..9 select the quadrant, bits 0..7 index the 257-entry sine table (sin = tab[i], cos = tab[256 - i]) */
/* 0x579cf0 */
void fx_sincos_quadrant(unsigned int angle, int *sin_out, int *cos_out)
{
    unsigned int i = angle & 0xff;
    int s = (&g_sin_tbl)[i];
    int c = (&g_sin_tbl)[0x100 - i];

    switch ((int)angle >> 8 & 3) {
    case 0:
        *sin_out = s;
        *cos_out = c;
        break;
    case 1:
        *sin_out = c;
        *cos_out = -s;
        break;
    case 2:
        *sin_out = -s;
        *cos_out = -c;
        break;
    default:
        *sin_out = -c;
        *cos_out = s;
        break;
    }
}
