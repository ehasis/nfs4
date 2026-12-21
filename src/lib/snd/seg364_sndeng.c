/* seg364: sound engine voice table (sndeng_*): allocation, release, handle lookup. */
#include "nfs4.h"

/* voice table: 32 voices of 100 bytes at 0x9ef3b8 */
#define VOICE(i) ((&g_voice_base) + (i) * 100)

/* 1 if voice `id` is among the first n picked voices */
/* 0x564af0 */
int sndeng_list_has_voice(int id, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if ((&g_pick_list)[i] == id)
            return 1;
    }
    return 0;
}

/* Picks `count` voices from the mask `mask` (bit = voice index): first the idle ones (state byte
   +0xc == 0) with the oldest stamp, then, for the rest, the lowest priority (+0xe) / oldest ones
   even if busy. Marks them busy (+0xc = 1, stamp = tick, priority = prio) and stops the busy
   victims. *out receives the new handle (serial | first voice); the first voice stores it, the
   others point back to it (+0x3c) and are chained in +0x3b... Returns the first voice index or -9. */
/* 0x564b1c */
int sndeng_alloc_voice(unsigned int mask, unsigned int count, char prio, unsigned int *out)
{
    int nb = (int)count;
    int result = -9;
    int k = 0;                      /* voices picked so far */
    int i, j, m, sel, pri, p;
    unsigned int best;
    unsigned char *v;

    for (i = 0; i < nb; i++)
        (&g_pick_list)[i] = -1;
    g_voice_serial += 0x20;
    if (g_voice_serial < 0)
        g_voice_serial = 0;

    /* pass 1: idle voices, oldest first */
    for (j = 0; j < nb; j++) {
        best = 0xffffffff;
        sel = -1;
        for (i = 0; i < (*(signed char *)&g_snd_byte_9ef372); i++) {
            v = VOICE(i);
            if (((1u << (i & 31)) & mask) != 0 && v[0xc] == 0 && sndeng_list_has_voice(i, k) == 0 &&
                *(unsigned int *)(v + 0x10) < best) {
                best = *(unsigned int *)(v + 0x10);
                sel = i;
            }
        }
        if (sel >= 0)
            (&g_pick_list)[k++] = (signed char)sel;
    }

    /* pass 2: steal busy voices, lowest priority first, then oldest */
    for (m = k; m < nb; m++) {
        pri = 0x66;
        sel = -1;
        best = 0xffffffff;
        for (i = 0; i < (*(signed char *)&g_snd_byte_9ef372); i++) {
            v = VOICE(i);
            if (((1u << (i & 31)) & mask) != 0 && sndeng_list_has_voice(i, k) == 0) {
                p = v[0xe];
                if (p < pri) {
                    pri = p;
                    sel = i;
                    best = *(unsigned int *)(v + 0x10);
                } else if (p == pri && *(unsigned int *)(v + 0x10) < best) {
                    best = *(unsigned int *)(v + 0x10);
                    sel = i;
                }
            }
        }
        if (sel >= 0) {
            (&g_pick_list)[k++] = (signed char)sel;
            if (k >= nb)
                break;
        }
    }

    if (k != nb)
        return result;

    *out = (unsigned int)g_voice_serial | (unsigned int)(&g_pick_list)[0];
    result = (&g_pick_list)[0];
    for (i = 0; i < k; i++) {
        unsigned int handle;

        v = VOICE((&g_pick_list)[i]);
        handle = *(unsigned int *)v;
        if (v[0xc] == 1) {
            /* victim: stop it (a follower voice stores its leader's handle via +0x3c) */
            if ((int)handle < 0)
                handle = *(unsigned int *)VOICE((signed char)v[0x3c]);
            snd_stop_voice(handle);
            if (snd_handle_expired(handle) != 1) {
                /* could not stop it: undo the claims made so far and fail */
                for (i = i - 1; i >= 0; i--)
                    VOICE((&g_pick_list)[i])[0xc] = 0;
                return -9;
            }
        }
        v[0xc] = 1;
        *(int *)(v + 0x10) = g_snd_dword_9ef378;
        v[0xe] = (unsigned char)prio;
    }
    *(unsigned int *)VOICE((&g_pick_list)[0]) = *out;
    for (i = 1; i < k; i++) {
        VOICE((&g_pick_list)[0])[3 + i] = (unsigned char)(&g_pick_list)[i];
        *(int *)VOICE((&g_pick_list)[i]) = -1;
        VOICE((&g_pick_list)[i])[0x3c] = (unsigned char)(&g_pick_list)[0];
    }
    return result;
}

/* Frees a voice. A lone voice (no group) just goes idle with the tick as stamp; for a group
   (+0x37 != 0) the voice is only really released once the whole group (+0x36 = leader marker)
   is done: states 1 = playing, 2 = finished but kept until the group ends. */
/* 0x564e04 */
void sndeng_release_voice_state(int voice)
{
    unsigned char *v = VOICE(voice);
    unsigned char group = v[0x37];
    int i, nactive = 0, leader = -1;
    unsigned char *l;

    if (group == 0) {
        v[0xc] = 0;
        *(int *)(v + 0x10) = g_snd_dword_9ef378;
        return;
    }
    for (i = 0; i < 32; i++) {
        unsigned char *w = VOICE(i);
        if (w[0x37] == group && *(int *)w >= 0 && w[0xc] != 0) {
            nactive++;
            if (w[0x36] != 0)
                leader = i;
        }
    }
    if (nactive != 1) {
        l = VOICE(leader);          /* leader == -1 reads the bytes before the table, like the original */
        if (l[0xc] == 2 && voice != leader && nactive == 2) {
            v[0xc] = 0;
            *(int *)(v + 0x10) = g_snd_dword_9ef378;
            l[0xc] = 0;
            *(int *)(l + 0x10) = g_snd_dword_9ef378;
            return;
        }
        if (l[0xc] == 1 && voice == leader) {
            l[0xc] = 2;
            return;
        }
    }
    v[0xc] = 0;
    *(int *)(v + 0x10) = g_snd_dword_9ef378;
}

/* voice index of a handle (low 5 bits), or -8 if the voice is idle or holds another handle */
/* 0x564f18 */
unsigned int sndeng_voice_index_from_handle(unsigned int handle)
{
    unsigned char *v;
    int idx;

    if ((int)handle < 0)
        return (unsigned int)-8;
    idx = handle & 0x1f;
    v = VOICE(idx);
    if (v[0xc] == 0)
        return (unsigned int)-8;
    if (handle != *(unsigned int *)v)
        return (unsigned int)-8;
    return (unsigned int)idx;
}
