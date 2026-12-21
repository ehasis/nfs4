/* seg419: lookup of a record by id in the sound-player table groups. */
#include "nfs4.h"

/* id selects a group (id & 0xff, via sndplay_get_player); a group has a record array (+0) of 0x2c-byte
   records (id at +4) and a signed byte count at +0x16. Returns the record or 0. */
/* 0x56eea0 */
char *plat_find_record_by_id(unsigned int id)
{
    char *grp;
    int i;
    if ((int)id < 0)
        return NULL;
    grp = (char *)sndplay_get_player(id & 0xff);
    if (grp == 0)
        return NULL;
    for (i = 0; i < *(signed char *)(grp + 0x16); i++) {
        char *rec = *(char **)PSLOT(SndPlayer, grp, 0x0) + i * 0x2c;   /* the queue entries (seg224 PL_QUEUE) */
        if (id == *(unsigned int *)(rec + 4))
            return rec;
    }
    return NULL;
}
