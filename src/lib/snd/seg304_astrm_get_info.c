/* seg304: audio stream wrapper, query the state/position/length of a stream. */
#include "nfs4.h"


/* the runtime's restoring (hi:lo) / div -> 32-bit quotient (rt_udiv64_by_32, stack-args helper) */
static unsigned int udiv64(unsigned int lo, unsigned int hi, unsigned int div)
{
    unsigned int q = 0, rem = hi;
    int i;

    for (i = 0; i < 32; i++) {
        unsigned int top = lo >> 31;

        lo += lo;
        q += q;
        rem += rem;
        rem += top;
        if (rem >= div) {
            q++;
            rem -= div;
        }
    }
    return q;
}

/* (a * 1000) / div with the full 64-bit product (rt_umul32_to_64 + rt_udiv64_by_32) */
static unsigned int mul1000_div(unsigned int a, unsigned int div)
{
    unsigned long long p = (unsigned long long)a * 1000u;

    return udiv64((unsigned int)p, (unsigned int)(p >> 32), div);
}

/* out[0] = state (0 not playing/ended, 1 queued, 2 current, 3 unknown id), out[1] = start ms, out[2] = length ms,
   out[3] = rate*1000/samples; returns -10 if the sound system is down, -8 for a bad handle, else 0 */
/* 0x5563f0 */
int astrm_get_info(unsigned int handle, unsigned int *out)
{
    char *player;
    char *rec;
    unsigned int len;

    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
    if (snd_ready_flag == 0)
        return -10;
    if ((int)handle < 0)
        return -8;
    player = (char *)sndplay_get_player((int)(handle & 0xff));
    if (player == NULL)
        return -8;
    snd_lock();
    rec = plat_find_record_by_id(handle);
    if (rec == NULL) {
        out[0] = 3;
        snd_unlock();
        return 0;
    }
    if (*(int *)(rec + 8) < 0) {
        out[0] = 0;
        snd_unlock();
        return 0;
    }
    if (rec == *(char **)PSLOT(SndPlayer, player, 0x0)) {   /* the current queue (seg224 PL_QUEUE) */
        out[0] = 2;
        len = *(unsigned short *)(player + 0x1c);
    } else {
        out[0] = 1;
        len = *(unsigned short *)(player + 0x20);
    }
    out[1] = mul1000_div(*(unsigned int *)(rec + 0x14), len);
    out[2] = mul1000_div(*(unsigned int *)(rec + 0x18) - *(unsigned int *)(rec + 0x14), len);
    out[3] = (*(unsigned int *)(rec + 0x1c) * 1000u) / len;
    snd_unlock();
    return 0;
}
