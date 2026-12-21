/* seg601: LPC codec: queue-fed reader producing 32-bit float samples, and its init. */
#include "nfs4.h"

/* pointer words of the decoder object (R09a; R09b: the object is in the mixer channel, g_mx_chans + 0xc of the
   data block, so they are read in the mirror by PSLOT_DATA): [0] the byte pointer of the bit reader, [0x351] (+0xd44)
   the source packet in the callback and queue modes (the end in samples in the memory mode) */
#define BS_PTR(d)  (*(unsigned char **)PSLOT_DATA(d))
#define LPC_SRC(d) (*(unsigned char **)PSLOT_DATA((char *)(d) + 0x351 * 4))

#define DEC_POS16(dec)  (*(unsigned short *)((char *)(dec) + 0xd54))   /* samples consumed of the packet */
#define DEC_REM16(dec)  (*(unsigned short *)((char *)(dec) + 0xd56))   /* samples left in the decoded frame */

/* read `count` float samples from the sound engine stream queue; returns the number of samples
   consumed since the last call (released to the stream at the next call) */
/* 0x586800 */
int lpc_read_queue_f32(int *dec, unsigned int count, int *dst)
{
    float *out = (float *)dec + 0x1a1;
    int left = (int)count;
    char *d = (char *)dst;

    if (dec[0x354] != 0) {
        sndeng_stream_consume(dec[0x353], dec[0x354]);
        dec[0x354] = 0;
    }
    while (left > 0) {
        int n;

        if (DEC_POS16(dec) >= dec[0x352]) {
            short *pkt = sndeng_stream_pop(dec[0x353], &dec[0x352]);

            LPC_SRC(dec) = (unsigned char *)pkt;
            if (pkt == 0) {
                if (dec[0x354] != 0)
                    memset(d, 0, left * 4);
                DEC_POS16(dec) = 0;
                dec[0x352] = 0;
                return dec[0x354];
            }
            if (*(char *)pkt != 0) {
                lpc_init_frame_header((unsigned char *)pkt + 1, dec);
            } else {
                dec[1] = ((unsigned char *)pkt)[1];
                dec[2] = 8;
                BS_PTR(dec) = LPC_SRC(dec) + 2;
            }
            DEC_POS16(dec) = 0;
        }
        if (DEC_REM16(dec) == 0) {
            lpc_decode_frame(dec, 0);
            DEC_REM16(dec) = 0x1b0;
        }
        n = dec[0x352] - DEC_POS16(dec);
        if (n > left)
            n = left;
        if (DEC_REM16(dec) < n)
            n = DEC_REM16(dec);
        memcpy(d, out + (0x1b0 - DEC_REM16(dec)), n * 4);
        DEC_POS16(dec) += n;
        DEC_REM16(dec) -= n;
        dec[0x354] += n;
        d += n * 4;
        left -= n;
    }
    return dec[0x354];
}

/* init a decoder object (dec) fed by the sound engine stream `stream_id`; returns the object size */
/* 0x5869e0 */
int lpc_init_queue_f32(unsigned int stream_id, int *dec, void *u1, int u2, int s1, int s2,
                       void **out_read, void **out_getpos)
{
    int slot = pcmsrc_find_queue_slot(stream_id);

    (void)u1; (void)u2; (void)s1; (void)s2;

    LPC_SRC(dec) = 0;
    dec[0x352] = 0;
    DEC_POS16(dec) = 0;
    DEC_REM16(dec) = 0;
    dec[0x353] = slot;
    dec[0x354] = 0;
    *out_read = (void *)(uintptr_t)lpc_read_queue_f32;
    *out_getpos = 0;
    return 0xd58;
}
