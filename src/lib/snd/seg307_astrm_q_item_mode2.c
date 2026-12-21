/* seg307: audio stream wrapper, queue an item with mode 2. */
#include "nfs4.h"

/* sndplay_queue_item(handle, x, src = NULL, y, mode = 2); returns the queue entry id */
/* 0x556e90 */
unsigned int astrm_queue_item_mode2(unsigned int handle, unsigned short x, unsigned int y)
{
    return sndplay_queue_item(handle, x, NULL, y, 2);
}
