/* seg224: sound stream players (sndplay_*): up to 32 players, each with a queue of 0x2c-byte entries.
   Player (bytes): +0 queue entries, +4 stream tap, +8 voice handle, +0xc engine stream, +0x14 state (1 playing,
   2 a new format waits for the queue to drain), +0x16 entry count, +0x17 current entry, +0x1c format (4 bytes)
   and +0x24 voice parameters (12) in use, +0x20 and +0x30 the ones of the last header, +0x3c header extras.
   spec R06 T08: the chunk handlers and the timer routine were assembly (orig_entries); the old names
   sndplay_noop (0x549f40) and sndplay_return_true (0x54a000) were shared epilogues of them. */
#include "nfs4.h"
#include <string.h>


typedef int (*chunk_fn)(int *player, int *chunk);

#define PB(p, o)    (((unsigned char *)(p))[o])
#define PD(p, o)    (*(int *)((unsigned char *)(p) + (o)))
#define PW(p, o)    (*(short *)((unsigned char *)(p) + (o)))
/* pointer slots of a player (a SndPlayer of 0x50 bytes at the start of the caller's buffer, R09b): +0 the queue
   entries, +4 the stream tap */
#define PL_QUEUE(p) (*(unsigned char **)PSLOT(SndPlayer, p, 0x0))
#define PL_TAP(p)   (*(void **)PSLOT(SndPlayer, p, 0x4))
/* the player table: 32 player pointers (pointer slots, R09a) */
#define PLAYER(i)   (((void **)&DAT_009e6fc4)[i])
/* the current queue entry of a player */
#define CUR_ENTRY(pl) (PL_QUEUE(pl) + (signed char)PB(pl, 0x17) * 0x2c)

/* the request of sndeng_stream_queue: +4 size, +0xc the argument for the release callback (the same struct
   is in seg373; R09a) */
typedef struct SndQueueItem { int pad0; int size; int pad8; void *arg; } SndQueueItem;

/* destroys all 32 players */
/* 0x549cb0 */
int sndplay_destroy_all(void)
{
    int id;

    for (id = 0; id < 0x20; id++)
        sndplay_destroy(id);
    return 0;
}

/* player table lookup, NULL for ids outside 0..0x1f */
/* 0x549cc4 */
void *sndplay_get_player(int id)
{
    if (id < 0x20 && id >= 0)
        return PLAYER(id);
    return NULL;
}

/* removes the queue entries whose id (+4) equals entry_id, compacting the 0x2c-byte entries; the
   entry count (+0x16) and current index (+0x17) are fixed up. The player is selected by the low byte. */
/* 0x549cd8 */
void sndplay_remove_queue_entry(unsigned int entry_id)
{
    char *pl = PLAYER(entry_id & 0xff);
    int src = 0, dst = 0, i, k;
    signed char newidx = 0;

    for (i = 0; i < (signed char)pl[0x16]; i++) {
        int *e = (int *)(PL_QUEUE(pl) + src);

        if ((unsigned int)e[1] != entry_id) {
            int *d;

            if ((signed char)pl[0x17] == i)
                pl[0x17] = newidx;
            d = (int *)(PL_QUEUE(pl) + dst);
            for (k = 0; k < 11; k++)
                d[k] = e[k];
            newidx++;
            dst += 0x2c;
        }
        src += 0x2c;
    }
    pl[0x16]--;
    if ((signed char)pl[0x17] > (signed char)pl[0x16])
        pl[0x17]--;
}

/* release callback of the engine stream: arg is the data of a chunk (its +0xc), whose first dword holds the
   player id in its low byte; the chunk goes back to the player's stream tap. spec R06 T08: it was assembly */
/* 0x549d64 */
void sndplay_release_cb(void *arg)
{
    int *chunk = (int *)((char *)arg - 12);
    int *pl = PLAYER(chunk[0] & 0xff);

    stream_release(PL_TAP(pl), chunk);
}

/* stream callback: `amount` bytes of the current queue entry were consumed; entries that reach their
   end are removed, the overflow carries over to the next entry */
/* 0x549d80 */
void sndplay_consume_cb(int voice, unsigned int amount)
{
    int *pl = PLAYER(*(int *)((char *)&DAT_009e7041 + voice) >> 24);
    unsigned int rest;
    char *e;

    do {
        e = (char *)PL_QUEUE(pl);
        rest = 0;
        if (*(unsigned int *)(e + 0x1c) < amount) {
            rest = amount - *(unsigned int *)(e + 0x1c);
            amount -= rest;
        }
        *(unsigned int *)(e + 0x14) += amount;
        *(unsigned int *)(e + 0x1c) -= amount;
        if (*(unsigned int *)(e + 0x14) >= *(unsigned int *)(e + 0x18))
            sndplay_remove_queue_entry(*(unsigned int *)(e + 4));
        amount = rest;
    } while (rest != 0);
}

/* 'SCHl' chunk: parses the header into +0x20 (format), +0x30 (voice parameters) and the current entry's +0x18,
   releases the chunk and stores the encoded size in the entry's +0x10. When the format or the parameters differ
   from the ones in use: if a voice is playing (+0x1c nonzero) the player waits for the queue to drain (state 2),
   else the new ones are taken. A player not playing starts its voice. Returns 0. spec R06 T08: it was assembly */
/* 0x549dc4 */
int sndplay_handle_header_chunk(int *player, int *chunk)
{
    unsigned char *e = CUR_ENTRY(player);
    unsigned char *pl = (unsigned char *)player;
    int out;

    snd_hdr_parse((unsigned char *)(chunk + 2), pl + 0x20, pl + 0x30, &out);
    PD(e, 0x18) = out;
    stream_release(PL_TAP(player), chunk);
    PD(e, 0x10) = sndeng_calc_encoded_size((unsigned short *)(pl + 0x20));
    if (memcmp(pl + 0x1c, pl + 0x20, 4) != 0 || memcmp(pl + 0x24, pl + 0x30, 12) != 0) {
        if (PW(pl, 0x1c) != 0) {
            pl[0x14] = 2;
            return 0;
        }
        PD(pl, 0x1c) = PD(pl, 0x20);
        memcpy(pl + 0x24, pl + 0x30, 12);
    }
    if (pl[0x14] != 1) {
        player[2] = sndeng_stream_start_voice(player[3], pl + 0x1c, pl + 0x24, pl + 0x3c);
        pl[0x14] = 1;
    }
    return 0;
}

/* 'SCCl' chunk: releases it and stores its count into the current queue entry; returns 1 */
/* 0x549eb0 */
int sndplay_handle_count_chunk(int *player, int *chunk)
{
    stream_release(PL_TAP(player), chunk);
    *(int *)(PL_QUEUE(player) + (signed char)((char *)player)[0x17] * 0x2c + 0x24) = chunk[2];
    return 1;
}

/* 'SCDl' chunk: queues its data (chunk[2] bytes from chunk + 0xc) on the engine stream, with the chunk's first
   dword set to the current entry's id (for sndplay_release_cb); the entry counts the bytes (+0x1c) and the chunks
   (+0x20) and keeps the tag (+0xc, and +8 while that is negative). Returns 1. spec R06 T08: it was assembly */
/* 0x549ee8 */
int sndplay_handle_data_chunk(int *player, int *chunk)
{
    unsigned char *e = CUR_ENTRY(player);
    SndQueueItem item;

    item.size = chunk[2];
    item.arg = chunk + 3;
    chunk[0] = PD(e, 4);
    PD(e, 0x1c) += item.size;
    PD(e, 0x20)++;
    PD(e, 0xc) = sndeng_stream_queue(player[3], &item);
    if (PD(e, 8) < 0)
        PD(e, 8) = PD(e, 0xc);
    return 1;
}

/* 'SCEl' chunk: releases it and moves to the next queue entry; returns 1. spec R06 T08: it was assembly */
/* 0x549f58 */
int sndplay_handle_end_chunk(int *player, int *chunk)
{
    stream_release(PL_TAP(player), chunk);
    PB(player, 0x17)++;
    return 1;
}

/* routes a stream chunk by its tag: 'SCDl' 0x549ee8, 'SCHl' 0x549dc4, 'SCEl' 0x549f58, 'SCCl' count
   chunk; unknown tags are released and give 1 */
/* 0x549f70 */
int sndplay_dispatch_chunk(int *player, int *chunk)
{
    int tag = chunk[0];

    if (tag == 0x6c444353)
        return ((chunk_fn)(uintptr_t)sndplay_handle_data_chunk)(player, chunk);
    if (tag == 0x6c484353)
        return ((chunk_fn)(uintptr_t)sndplay_handle_header_chunk)(player, chunk);
    if (tag == 0x6c454353)
        return ((chunk_fn)(uintptr_t)sndplay_handle_end_chunk)(player, chunk);
    if (tag == 0x6c434353)
        return sndplay_handle_count_chunk(player, chunk);
    stream_release(PL_TAP(player), chunk);
    return 1;
}

/* whether the player's current entry still has to be fed: 0 when it has no encoded size or its time limit
   (+0x28, a short; negative: none) was reached (then cleared) or its stream ended (state 2, then cleared); 1
   otherwise. The time is the bytes the tap holds (at most 4000000) * 1000 / the encoded size.
   spec R06 T08: it was assembly (with the old sndplay_check_entry_alive 0x54a030 in it) */
/* 0x549fc8 */
int sndplay_check_entry_alive(int *player)
{
    unsigned char *e = CUR_ENTRY(player);
    unsigned int n;

    if (PD(e, 0x10) == 0)
        return 0;
    if (PW(e, 0x28) < 0)
        return 1;
    if (PW(e, 0x28) == 0)
        return 0;
    n = (unsigned int)stream_gettable(PL_TAP(player));
    if (n > 4000000)
        n = 4000000;
    if (n * 1000 / (unsigned int)PD(e, 0x10) >= (unsigned int)(int)PW(e, 0x28)) {
        PW(e, 0x28) = 0;
        return 0;
    }
    if ((unsigned char)stream_state(PL_TAP(player)) != 2)
        return 1;
    PW(e, 0x28) = 0;
    return 0;
}

/* the timer routine of the players (nothing while the video owns DirectDraw): for each active player, a format
   change waiting for the queue to drain restarts the engine stream and the voice once it drained; then, unless
   the current entry is done, up to 10 chunks (or, while playing, as many as the engine queue takes) go from the
   stream tap to sndplay_dispatch_chunk, under snd_lock, until one returns 0. Returns 0.
   spec R06 T08: it was assembly (with the old sndplay_update_all 0x54a0f0 in it) */
/* 0x54a068 */
int sndplay_update_all(void)
{
    int i, n, d;
    int *c;
    unsigned char *pl;

    if (vid_has_ddraw_state() != 0)
        return 0;
    for (i = 0; i < 0x20; i++) {
        pl = PLAYER(i);
        if (pl == NULL || pl[0x16] == 0)
            continue;
        if (pl[0x14] == 2) {
            if (sndeng_stream_queued_bytes_locked(PD(pl, 0xc)) > 0)
                continue;
            PD(pl, 0x1c) = PD(pl, 0x20);
            sndeng_stream_destroy(PD(pl, 0xc));
            PD(pl, 8) = sndeng_stream_start_voice(PD(pl, 0xc), pl + 0x1c, pl + 0x24, pl + 0x3c);
            pl[0x14] = 1;
        }
        if (sndplay_check_entry_alive((int *)pl) != 0)
            continue;
        if (pl[0x14] == 1) {
            n = sndeng_stream_free_entries(PD(pl, 0xc));
            if (n == 0)
                continue;
        } else
            n = 10;
        snd_lock();
        d = 0;
        do {
            c = stream_get(PL_TAP(pl));
            n--;
            if (c != 0)
                d = sndplay_dispatch_chunk((int *)pl, c);
        } while (d != 0 && n > 0);
        snd_unlock();
    }
    return 0;
}

/* number of used player slots */
/* 0x54a130 */
int sndplay_count_active(void)
{
    int i, n = 0;

    for (i = 0; i < 0x20; i++) {
        if (PLAYER(i) != 0)
            n++;
    }
    return n;
}

/* creates a player in the first free slot. buf: player struct (0x50 bytes), then nentries * 0x2c queue
   bytes, the engine stream buffer and (unless ext_stream/use_ext) the stream tap memory, bufsize in total.
   Returns the slot id or -10 (not initialised), -9 (no slot), or the engine error. The first player
   arms the timer callback 0x54a068. */
/* 0x54a150 */
int sndplay_create(int *fmt, int nentries, int a, int *buf, int bufsize, void *ext_stream, int use_ext)
{
    char *b = (char *)buf;
    char *pool;
    int slot, rest, sz1, sz2, i, h;

    if (snd_ready_flag == 0)
        return -10;
    for (slot = 0; slot < 0x20; slot++) {
        if (PLAYER(slot) == 0)
            break;
    }
    if (slot >= 0x20)
        return -9;
    PL_QUEUE(buf) = (unsigned char *)(b + PSIZE(SndPlayer));
    pool = b + PSIZE(SndPlayer) + nentries * 0x2c;
    rest = bufsize - PSIZE(SndPlayer) - nentries * 0x2c;
    sz1 = sndeng_stream_buffer_size(a);
    {
        char *sbuf = pool;

        pool += sz1;
        rest -= sz1;
        sz2 = sndeng_stream_buffer_size(a);
        buf[3] = sndeng_stream_create(sbuf, sz2, (void *)sndplay_release_cb, (void *)sndplay_consume_cb);
    }
    if (buf[3] < 0)
        return buf[3];
    (&g_stream_owner)[buf[3]] = (unsigned char)slot;
    if (use_ext != 0) {
        PL_TAP(buf) = ext_stream;
        b[0x18] = 1;
    } else {
        PL_TAP(buf) = stream_create(nentries + 1, 1, 1, (int *)pool, rest);
        b[0x18] = 0;
        h = stream_buffersize(PL_TAP(buf)) / 3;
        /* the original passes the tap where sndeng_stream_set_greedy takes a player id (so it gives -8): a
           number on purpose (R09a) */
        sndeng_stream_set_greedy((int)(uintptr_t)PL_TAP(buf), h);
    }
    buf[4] = 0;
    buf[2] = -1;
    b[0x15] = (char)nentries;
    for (i = 0; i < 5; i++)
        buf[0xf + i] = fmt[i];
    if (sndplay_count_active() == 0) {
        timer_register(sndplay_update_all, 0, 1);
        g_snd_hook_ac = (uintptr_t)sndplay_destroy_all;          /* sndplay_destroy_all */
    }
    PLAYER(slot) = buf;
    sndplay_stop(slot);
    return slot;
}

/* queues an item (mode 0: file name src with offset/length, mode 1: memory block; other modes store
   the 4th argument directly) into the player; returns the new entry id, -10/-8, -13 when the queue is
   full, or -1 when the stream refused it. Under snd_lock. */
/* 0x54a2e0 */
unsigned int sndplay_queue_item(unsigned int player, unsigned short rate, unsigned int *src, unsigned int size, int mode)
{
    char *pl;
    unsigned int *e;
    unsigned int r;

    if (snd_ready_flag == 0)
        return 0xfffffff6;
    pl = (char *)sndplay_get_player(player);
    if (pl == NULL)
        return 0xfffffff8;
    snd_lock();
    if ((signed char)pl[0x16] >= (signed char)pl[0x15]) {
        snd_unlock();
        return 0xfffffff3;
    }
    e = (unsigned int *)(PL_QUEUE(pl) + (signed char)pl[0x16] * 0x2c);
    if (mode == 0) {
        r = stream_queuefile(PL_TAP(pl), (char *)src, size, 0x6c454353);
        *e = r;
    } else if (mode == 1) {
        r = stream_queuemem(PL_TAP(pl), src, 0, 0x6c454353);
        *e = r;
    } else {
        *e = size;
    }
    if (*e != 0) {
        *(int *)(pl + 0x10) += 0x100;
        if (*(int *)(pl + 0x10) < 0)
            *(int *)(pl + 0x10) = 0;
        e[1] = *(unsigned int *)(pl + 0x10) | player;
        *(unsigned short *)(e + 10) = rate;
        pl[0x16]++;
        e[4] = 0;
        e[2] = 0xffffffff;
        e[3] = 0xffffffff;
        e[5] = 0;
        e[7] = 0;
        e[8] = 0;
        e[9] = 0;
        snd_unlock();
        return e[1];
    }
    snd_unlock();
    return 0xffffffff;
}

/* sndplay_create with a private stream */
/* 0x54a434 */
int sndplay_create_simple(int *fmt, int nentries, int a, int *buf, int bufsize)
{
    return sndplay_create(fmt, nentries, a, buf, bufsize, 0, 0);
}

/* stops the player, drops the timer callback with the last player, frees its stream and its slot */
/* 0x54a448 */
int sndplay_destroy(int id)
{
    char *p;

    if (snd_ready_flag == 0)
        return -10;
    p = (char *)sndplay_get_player(id);
    if (p == NULL)
        return -8;
    sndplay_stop(id);
    if (sndplay_count_active() == 1) {
        timer_unregister(sndplay_update_all);
        g_snd_hook_ac = 0;
    }
    sndeng_stream_free_slot(*(int *)(p + 0xc));
    if (p[0x18] == 0)
        stream_destroy(PL_TAP(p));
    PLAYER(id) = 0;
    return 0;
}

/* sndplay_queue_item in file mode */
/* 0x54a4c0 */
unsigned int sndplay_queue_file(unsigned int player, unsigned short rate, unsigned int *name, unsigned int size)
{
    return sndplay_queue_item(player, rate, name, size, 0);
}

/* resets a player: kills its voice and stream, clears count/index/state and the queue bookkeeping */
/* 0x54a4c8 */
int sndplay_stop(int id)
{
    char *p;

    if (snd_ready_flag == 0)
        return -10;
    p = (char *)sndplay_get_player(id);
    if (p == NULL)
        return -8;
    if (*(int *)(p + 8) >= 0)
        sndeng_stream_destroy(*(int *)(p + 0xc));
    *(int *)(p + 8) = -1;
    if (p[0x18] == 0)
        stream_kill(PL_TAP(p));
    p[0x16] = 0;
    p[0x17] = 0;
    p[0x14] = 0;
    memset(p + 0x1c, 0, 4);
    memset(p + 0x20, 0, 4);
    memset(p + 0x24, 0, 0xc);
    memset(p + 0x30, 0, 0xc);
    return 0;
}
