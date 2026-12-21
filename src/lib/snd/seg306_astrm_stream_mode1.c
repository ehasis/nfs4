/* seg306: audio stream wrapper, open a stream with the "mode 1" arguments. */
#include "nfs4.h"

/* sndplay_create(b, c, d, e, f, ext_stream = a, use_ext = 1); returns its result */
/* 0x556e70 */
int astrm_open_stream_mode1(void *a, int *b, int c, int d, int *e, int f)
{
    return sndplay_create(b, c, d, e, f, a, 1);
}
