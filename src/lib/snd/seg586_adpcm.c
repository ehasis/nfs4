/* seg586: EA ADPCM decoder, f32 stereo: pending-sample copy helper and the memory readers. */
#include "nfs4.h"

/* pointer slot i (dword index) of the decoder state (in the channel table g_mx_chans of the data block, ch + 0xc: by
   PSLOT_DATA, spec R09b): [5] source, [6] destination, [7] data (R09a) */
#define DP(d, i) (*(char **)PSLOT_DATA((char *)(d) + (i) * 4))
/* the slot that holds the address of the read_fn slot of the caller (R09a) */
#define DFN(d, i) (*(void ***)PSLOT_DATA((char *)(d) + (i) * 4))


/* float copy through the x87 stack (fld/fstp: quiets signalling NaNs), as the original does; plain C
   float copies may turn into integer moves depending on register pressure */
/* number of pending stereo frames: a SHORT at dec+0x30 (dec[12], low half) */
#define PENDN(d) (*(short *)((char *)(d) + 0x30))

/* copies min(have,want) stereo frames from the pending buffer to *dst (advancing it), compacts the
   remainder to the start of the pending buffer; returns the number copied. The first loop copies
   the left sample as a float (fld/fstp) and the right one as an int, the second loop both as floats. */
/* 0x583e90 */
int adpcm_copy_pending_stereo(int have, int *pending, int want, char **dst)
{
    float *out = (float *)*dst;
    float *src;
    int n, i;

    n = want;
    if (have < want)
        n = have;
    i = 0;
    src = (float *)pending;
    if (n > 0) {
        do {
            cc_fcopy(out, src);
            ((int *)out)[1] = ((int *)src)[1];
            out += 2;
            src += 2;
            i++;
        } while (i < n);
    }
    if (i < have) {
        float *from = (float *)pending + i * 2;
        float *to = (float *)pending;
        do {
            cc_fcopy(to, from);
            cc_fcopy(to + 1, from + 1);
            to += 2;
            from += 2;
            i++;
        } while (i < have);
    }
    *dst = (char *)out;
    return n;
}

/* decodes 28-frame / 30-byte stereo blocks from a memory buffer into the float destination;
   dec[7] = data, dec[9] = position, dec[10] = loop point, dec[11] = end, PENDN = pending frames
   at dec[13..] (2 floats each) */
/* 0x583f00 */
int adpcm_f32s_read_mem(int *dec, int count, void *dst)
{
    int pos, tail, i, n;
    char *keep;
    int buf[56];

    DP(dec, 6) = dst;
    if (count > 0) {
        do {
            if (PENDN(dec) == 0) {
                if (dec[9] + 0x1b < dec[11]) {
                    pos = (dec[9] * 30) / 28;
                    dec[0] = 28;
                    DP(dec, 5) = DP(dec, 7) + pos;
                    mixer_decode_xa_adpcm_stereo(dec);
                    count -= 28;
                    dec[9] += 28;
                } else {
                    keep = DP(dec, 6);
                    pos = (dec[9] * 30) / 28;
                    dec[0] = 28;
                    DP(dec, 6) = (char *)(dec + 13);
                    DP(dec, 5) = DP(dec, 7) + pos;
                    mixer_decode_xa_adpcm_stereo(dec);
                    dec[9] += 28;
                    PENDN(dec) = (short)(28 - ((short)dec[9] - (short)dec[11]));
                    PENDN(dec) = (short)(PENDN(dec) + 1);
                    dec[9] = (dec[10] / 28) * 28;
                    cc_fcopy((float *)&dec[1], (float *)&dec[0x7b]);
                    dec[2] = dec[0x7c];
                    dec[3] = dec[0x7d];
                    dec[4] = dec[0x7e];
                    if (dec[10] % 28 != 0) {
                        dec[0] = 28;
                        DP(dec, 5) = DP(dec, 7) + (dec[9] * 30) / 28;
                        DP(dec, 6) = (char *)buf;
                        mixer_decode_xa_adpcm_stereo(dec);
                        tail = (dec[9] + 28) - dec[10];
                        dec[9] += 28;
                        for (i = 0; i < tail; i++) {
                            dec[PENDN(dec) * 2 + 13] = buf[56 - 2 * tail + 2 * i];
                            dec[PENDN(dec) * 2 + 14] = buf[56 - 2 * tail + 2 * i + 1];
                            PENDN(dec) = (short)(PENDN(dec) + 1);
                        }
                    }
                    DP(dec, 6) = keep;
                }
            } else {
                n = adpcm_copy_pending_stereo(PENDN(dec), dec + 13, count, &DP(dec, 6));
                PENDN(dec) = (short)(PENDN(dec) - n);
                count -= n;
            }
        } while (count > 0);
    }
    DP(dec, 6) += count * 8;
    for (; count < 0; count++) {
        dec[PENDN(dec) * 2 + 13] = *(int *)DP(dec, 6);
        dec[PENDN(dec) * 2 + 14] = *(int *)(DP(dec, 6) + 4);
        DP(dec, 6) += 8;
        PENDN(dec) = (short)(PENDN(dec) + 1);
    }
    return 1;
}

/* variant that first drains the pending frames, then decodes exactly the number of frames needed
   (not whole blocks); at the end of the data it stores the history for the loop in dec[0x7b..0x7e]
   and writes the ORIGINAL address of adpcm_f32s_read_mem through the pointer dec[0x7f] */
/* 0x584130 */
int adpcm_f32s_read_mem_exact(int *dec, int count, void *dst)
{
    int n, i, m, edi, off, count2, r0, k;
    int *p, *out, *from, *to;

    DP(dec, 6) = dst;
    n = PENDN(dec);
    if (n >= count) {
        i = 0;
        p = dec + 13;
        if (count > 0) {
            do {
                out = (int *)DP(dec, 6);
                out[0] = p[0];
                out[1] = p[1];
                p += 2;
                i++;
                DP(dec, 6) += 8;
            } while (i < count);
        }
        from = dec + 13 + i * 2;
        to = dec + 13;
        m = 0;
        while (i < PENDN(dec)) {
            cc_fcopy((float *)to, (float *)from);
            m++;
            to[1] = from[1];
            from += 2;
            i++;
            to += 2;
        }
        PENDN(dec) = (short)m;
        return 1;
    }
    p = dec + 13;
    for (i = 0; i < PENDN(dec); i++) {
        out = (int *)DP(dec, 6);
        out[0] = p[0];
        out[1] = p[1];
        p += 2;
        DP(dec, 6) += 8;
    }
    n = PENDN(dec);
    count -= n;
    edi = dec[10] - dec[9] - 27;
    if (edi > count)
        edi = count;
    if (edi < 0)
        edi = 0;
    dec[0] = edi;
    DP(dec, 5) = DP(dec, 7) + (dec[9] * 30) / 28;
    mixer_decode_xa_adpcm_stereo(dec);
    dec[9] = (dec[9] + edi) - dec[0];
    r0 = dec[0];
    off = r0 * 8;
    m = 0;
    k = 0;
    while (off < 0) {
        cc_fcopy((float *)&dec[13 + k], (float *)(DP(dec, 6) + off));
        cc_fcopy((float *)&dec[14 + k], (float *)(DP(dec, 6) + off + 4));
        m++;
        k += 2;
        r0++;
        off += 8;
    }
    count2 = count - edi;
    DP(dec, 6) -= k * 4;
    PENDN(dec) = (short)m;
    if (dec[10] - dec[9] < 28) {
        cc_fcopy((float *)&dec[0x7b], (float *)&dec[1]);
        dec[0x7c] = dec[2];
        dec[0x7d] = dec[3];
        dec[0x7e] = dec[4];
        *DFN(dec, 0x7f) = (void *)(uintptr_t)adpcm_f32s_read_mem;
        if (count2 > 0)
            adpcm_f32s_read_mem(dec, count2, DP(dec, 6));
    }
    return 1;
}

/* open of the f32 stereo decoder over memory with a loop (dec[10] = a1, dec[11] = a2): installs
   adpcm_f32s_read_mem_exact and keeps its slot in dec[0x7f]; no get_pos. Returns the state size. spec R06 T10: it was assembly (orig_entries) */
/* 0x584318 */
int adpcm_f32s_open_loop(int unused, int *dec, void *base, int arg, int a1, int a2, void **read_fn, void **getpos_fn)
{
    (void)unused;
    dec[9] = 0;
    *(short *)&dec[12] = 0;
    dec[1] = 0;
    dec[2] = 0;
    dec[3] = 0;
    dec[4] = 0;
    DP(dec, 7) = base;
    dec[8] = arg;
    dec[10] = a1;
    dec[11] = a2;
    DFN(dec, 0x7f) = read_fn;
    *read_fn = (void *)(uintptr_t)adpcm_f32s_read_mem_exact;
    *getpos_fn = 0;
    return 0x200;
}
