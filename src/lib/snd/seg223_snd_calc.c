/* seg223: sound stream buffer size helpers. */
#include "nfs4.h"

/* n * 0x2c + the player (0x50 on i686) + engine stream buffer size for m slots */
/* 0x549c60 */
int snd_calc_buffer_size_a(int n, int m)
{
    return sndeng_stream_buffer_size(m) + n * 0x2c + PSIZE(SndPlayer);   /* the player (seg224) */
}

/* snd_calc_buffer_size_a plus the stream header size for n+1 requests */
/* 0x549c80 */
int snd_calc_stream_buffer_size(int n, int m)
{
    int a = snd_calc_buffer_size_a(n, m);

    return stream_calc_header_size(n + 1, 1, 1) + a;
}
