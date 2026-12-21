/* seg627: PCM queue source, find the stream-table slot of a stream id. */
#include "nfs4.h"

/* table of 32 stream pointers (see sndeng_stream_create); each stream starts with its voice handle */

/* 0x587ec0 */
int pcmsrc_find_queue_slot(unsigned int stream_id)
{
    int i;

    for (i = 0; i < 32; i++) {
        if ((((unsigned int * *)&g_sndeng_streams))[i] != NULL) {
            if (sndeng_voice_index_from_handle(*(((unsigned int * *)&g_sndeng_streams))[i]) == stream_id)
                return i;
        }
    }
    return -1;
}
