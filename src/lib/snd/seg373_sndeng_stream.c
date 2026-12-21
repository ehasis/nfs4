/* seg373: sound engine streams (sndeng_stream_*): ring queue of buffers per stream, kept in a
   caller-supplied memory block; the stream table holds up to 32 stream pointers.
   Stream layout (bytes): +0 voice handle (-1 = none), +8 short capacity, +0xa short head index,
   +0xc short pending index (-1 = none), +0xe short count, +0x10 int free bytes, +0x14 int queued
   bytes, +0x18 buffer base, +0x1c release callback, +0x20 consume callback,
   +0x28 entries of 12 bytes {int tag, int size, int arg}. */
#include "nfs4.h"


typedef struct SndEntry { int tag; int size; void *arg; } SndEntry;   /* arg: a pointer slot (R09a) */
typedef struct SndStream {
    int voice;                  /* +0x00 */
    int pad04;
    short capacity;             /* +0x08 */
    short head;                 /* +0x0a */
    short pending;              /* +0x0c */
    short count;                /* +0x0e */
    int free_bytes;             /* +0x10 */
    int queued_bytes;           /* +0x14 */
    char *buf;                  /* +0x18 (a pointer slot, R09a) */
    void *release_cb;           /* +0x1c */
    void *consume_cb;           /* +0x20 */
    int pad24;
    SndEntry entries[1];        /* +0x28 */
} SndStream;

/* the request given to sndeng_stream_queue: +4 size, +0xc the argument for the release callback (the
   same struct is in seg224; R09a) */
typedef struct SndQueueItem { int pad0; int size; int pad8; void *arg; } SndQueueItem;

typedef void (*snd_release_fn)(void *arg);
typedef void (*snd_consume_fn)(int stream, int nbytes);

/* the header of a stream for its size: the struct and one more entry (0x34 on i686; on x86-64 the entries and the
   header are larger, the struct is only read in C: R09b) */
#define SND_HDR ((int)(offsetof(SndStream, entries) + sizeof(SndEntry)))

/* the stream table: 32 stream pointers (pointer slots, R09a) */
#define STREAM(i) (((SndStream **)&g_sndeng_streams)[i])

/* bytes of the stream header for nslots entries */
/* 0x565df0 */
int sndeng_stream_header_size(int nslots)
{
    return nslots * (int)sizeof(SndEntry) + SND_HDR;
}

/* header size plus the (always 0) platform extra */
/* 0x565e00 */
int sndeng_stream_buffer_size(int nslots)
{
    return nslots * (int)sizeof(SndEntry) + SND_HDR + mix_nop_ret0();
}

/* build a stream in the memory block buf (size bytes); returns the slot or a negative error */
/* 0x565e18 */
int sndeng_stream_create(void *buf, int size, void *cb, void *arg)
{
    SndStream *s;
    int slot;
    char *base;

    if (snd_ready_flag == 0)
        return -10;
    slot = 0;
    if (STREAM(0) != 0) {
        do {
            slot++;
            if (slot * 4 >= 0x80)
                return -9;
        } while (STREAM(slot) != 0);
    }
    if (mix_nop_ret0() < 0)
        return -6;
    base = (char *)buf + mix_nop_ret0();
    size -= mix_nop_ret0();
    s = (SndStream *)base;
    STREAM(slot) = s;
    s->capacity = (short)((unsigned int)(size - SND_HDR) / (unsigned int)sizeof(SndEntry));
    s->consume_cb = arg;
    s->buf = (char *)buf;
    s->release_cb = cb;
    s->voice = -1;
    return slot;
}

/* bytes queued + free (fields +0x10 and +0x14) */
/* 0x566198 */
int sndeng_stream_queued_bytes(int stream)
{
    SndStream *s = STREAM(stream);

    return s->free_bytes + s->queued_bytes;
}

/* remove the entries whose tag lies in [lo, hi] (release callback called with their arg) and
   compact the others towards the head index (head itself is not changed) */
/* 0x5661f0 */
int sndeng_stream_purge_range(int stream, int lo, int hi)
{
    SndStream *s;
    int rd, wr, i;
    SndEntry *e;
    int count;

    if (snd_ready_flag == 0)
        return -10;
    s = STREAM(stream);
    snd_lock();
    wr = s->head;
    rd = s->head;
    count = s->count;
    for (i = 0; i < count; i++) {
        e = &s->entries[rd];
        if (e->tag >= lo && e->tag <= hi) {
            s->count--;
            s->free_bytes -= e->size;
            if (s->release_cb != 0)
                ((snd_release_fn)s->release_cb)(e->arg);
        } else {
            s->entries[wr] = *e;
            wr++;
            if (wr >= s->capacity)
                wr = 0;
        }
        rd++;
        if (rd >= s->capacity)
            rd = 0;
    }
    snd_unlock();
    return 0;
}

/* stop the stream's voice, purge everything, release the pending entry, mark the slot unused */
/* 0x5662ac */
int sndeng_stream_destroy(int stream)
{
    SndStream *s;

    if (snd_ready_flag == 0)
        return -10;
    s = STREAM(stream);
    snd_lock();
    snd_stop_voice(s->voice);
    sndeng_stream_purge_range(stream, 0, 0x7fffffff);
    if (s->release_cb != 0 && s->pending >= 0)
        ((snd_release_fn)s->release_cb)(s->entries[s->pending].arg);
    s->voice = -1;
    snd_unlock();
    return 0;
}

/* clear the stream table slot (the memory block is not touched) */
/* 0x56631c */
int sndeng_stream_free_slot(int stream)
{
    if (snd_ready_flag == 0)
        return -10;
    mix_nop_ret0();
    STREAM(stream) = 0;
    return 0;
}

/* release the previously popped entry, then pop the head entry: *plen = its size, returns its arg
   (0 if the queue is empty) */
/* 0x566348 */
short *sndeng_stream_pop(int stream, int *plen)
{
    SndStream *s = STREAM(stream);
    SndEntry *e;

    if (s->pending >= 0) {
        e = &s->entries[s->pending];
        s->pending = -1;
        if (s->release_cb != 0)
            ((snd_release_fn)s->release_cb)(e->arg);
    }
    if (s->count == 0)
        return 0;
    s->pending = s->head;
    e = &s->entries[s->head];
    *plen = e->size;
    s->count--;
    s->head++;
    s->queued_bytes += e->size;
    s->free_bytes -= e->size;
    if (s->head >= s->capacity)
        s->head = 0;
    return (short *)e->arg;
}

/* account nbytes as consumed and notify the consume callback (stream, nbytes) */
/* 0x5663e4 */
void sndeng_stream_consume(int stream, int nbytes)
{
    SndStream *s = STREAM(stream);

    s->queued_bytes -= nbytes;
    if (s->consume_cb != 0)
        ((snd_consume_fn)s->consume_cb)(stream, nbytes);
}

/* ---- spec R06 T08: the functions of this segment that were assembly (orig_entries) ---- */

/* the format of a stream (4 bytes at +0x1c of a player: rate, then the codec flags) and the voice parameters
   (12 bytes at +0x24) of snd_hdr_parse; ext: the 'SCHl' extras at +0x3c of the player */
#define B(p, o)     (((unsigned char *)(p))[o])
#define SB(p, o)    ((signed char)((unsigned char *)(p))[o])
#define W(p, o)     (*(unsigned short *)((unsigned char *)(p) + (o)))
#define D(p, o)     (*(int *)((unsigned char *)(p) + (o)))
/* a pointer slot of a voice (+0x40..+0x54; the voices are in the data block: the mirror, R09b) */
#define VPTR(v, o)  (*(char **)PSLOT_DATA((unsigned char *)(v) + (o)))
typedef int (*snd_alloc_voice_fn)(unsigned int a, unsigned int b, int c, unsigned int *out);
typedef int (*snd_voice_start_fn)(int stream, int voice, int a, int b, int rate, int gain, int c, void *fmt);

/* starts a voice for the stream: allocates it (sndeng_alloc_voice), resets the stream queue, fills the voice
   entry of g_voice_base from par and ext and starts it through 0x57c5f4. Returns the voice handle, -10 (engine
   off), -9 (no voice) or the error of the start (the voice is released). Under snd_lock. */
/* 0x565ec4 */
int sndeng_stream_start_voice(int stream, void *fmt, unsigned char *par, unsigned char *ext)
{
    SndStream *s;
    unsigned char *v;
    unsigned int handle;
    int voice, gain, r;

    if (snd_ready_flag == 0)
        return -10;
    s = STREAM(stream);
    snd_lock();
    /* the third argument goes sign-extended in EBX, as in the original (the prototype says char) */
    voice = ((snd_alloc_voice_fn)sndeng_alloc_voice)(D(par, 0), 1, SB(par, 6), &handle);
    if (voice < 0) {
        snd_unlock();
        return -9;
    }
    s->voice = handle;
    s->head = 0;
    s->count = 0;
    s->free_bytes = 0;
    s->pad04 = 0;
    s->queued_bytes = 0;
    s->pending = -1;
    s->pad24 = D(fmt, 0);
    v = (unsigned char *)&g_voice_base + voice * 100;
    B(v, 0xa) = 0xff;
    B(v, 0xf) = B(ext, 7);
    W(v, 0x5c) = W(par, 4);
    W(v, 0x60) = W(ext, 0xc);
    D(v, 0x14) = 0;
    D(v, 0x20) = 0;
    D(v, 0x28) = 0x7fffffff;
    D(v, 0x24) = 0x7f0000;
    D(v, 0x1c) = SB(ext, 8) << 16;
    B(v, 0x2c) = B(par, 7);
    B(v, 0x2e) = B(par, 8);
    B(v, 0x30) = 1;
    B(v, 0x31) = 0;
    B(v, 0x32) = 0;
    B(v, 0x33) = 1;
    B(v, 0x2f) = B(ext, 9);
    B(v, 0x34) = B(par, 9);
    B(v, 0x35) = B(ext, 0xa);
    W(v, 0x5a) = (unsigned short)(SB(par, 0xa) * 100);
    B(v, 0x37) = 0;
    B(v, 0x36) = 0;
    VPTR(v, 0x40) = 0;
    VPTR(v, 0x44) = 0;
    VPTR(v, 0x48) = 0;
    VPTR(v, 0x4c) = 0;
    VPTR(v, 0x50) = 0;
    VPTR(v, 0x54) = 0;
    B(v, 0x3d) = B(ext, 7);
    W(v, 0x5e) = 0;
    sndeng_update_voice_pitch(voice);
    sndeng_update_voice_volume(voice);
    gain = (int)((unsigned int)SB(v, 0x34) * (unsigned int)DAT_009f033c * (unsigned int)SB(v, 0x35)) / 0x3f01;
    r = ((snd_voice_start_fn)(uintptr_t)mix_voice_start)(stream, voice, SB(v, 0xf), SB(v, 0x2d), W(v, 0x62),
                                                            gain, SB(par, 0xb), fmt);
    if (r < 0) {
        sndeng_release_voice_state(voice);
        snd_unlock();
        return r;
    }
    snd_unlock();
    return s->voice;
}

/* queues a buffer (item[1] bytes, item[3] the argument given back to the release callback) at the tail of the
   stream; returns its tag (a running number), -10 (engine off) or -13 (full). Under snd_lock. */
/* 0x5660d8 */
int sndeng_stream_queue(int stream, void *item_)
{
    const SndQueueItem *item = (const SndQueueItem *)item_;
    SndStream *s;
    SndEntry *e;
    int idx, tag;

    if (snd_ready_flag == 0)
        return -10;
    s = STREAM(stream);
    snd_lock();
    if (s->count >= s->capacity - 1) {
        snd_unlock();
        return -13;
    }
    idx = s->head + s->count;
    if (idx >= s->capacity)
        idx -= s->capacity;
    e = &s->entries[idx];
    e->size = item->size;
    e->arg = item->arg;
    e->tag = s->pad04;
    s->count++;
    s->free_bytes += item->size;
    tag = s->pad04;
    s->pad04++;
    snd_unlock();
    return tag;
}

/* free entries of the stream queue (one is always kept free), -10 when the engine is off */
/* 0x566170 */
int sndeng_stream_free_entries(int stream)
{
    SndStream *s;

    if (snd_ready_flag == 0)
        return -10;
    s = STREAM(stream);
    return s->capacity - s->count - 1;
}

/* sndeng_stream_queued_bytes under snd_lock, -10 when the engine is off */
/* 0x5661a8 */
int sndeng_stream_queued_bytes_locked(int stream)
{
    int r;

    if (snd_ready_flag == 0)
        return -10;
    snd_lock();
    r = sndeng_stream_queued_bytes(stream);
    snd_unlock();
    return r;
}

/* the defaults of the voice parameters of a stream header (snd_hdr_parse) */
/* 0x566400 */
int snd_hdr_defaults(unsigned char *par)
{
    D(par, 0) = -1;
    B(par, 6) = 0;
    W(par, 4) = 0;
    B(par, 7) = 0x7f;
    B(par, 8) = 0x40;
    B(par, 9) = 0;
    B(par, 0xa) = 0;
    B(par, 0xb) = 0;
    return 0;
}

/* parses the tags of a stream header ('SCHl' body; 8 bytes of preamble when hdr[3] & 2, else 4): fmt gets the
   rate (default 22050, tag 0x84), the channels (low 2 bits, tag 0x82) and the codec bits (from tag 0x83: 5 ->
   0x18, 7 -> 0x0c, 9 -> 0x10; without it, from the sample bits of tag 0x81: 8 -> 0x08, 16 -> 0); par the voice
   parameters (snd_hdr_defaults, then tags 5, 6, 0x0a, 0x13, 0x91); *out the tag 0x85 (0 by default). Returns 0. */
/* 0x566428 */
int snd_hdr_parse(unsigned char *hdr, unsigned char *fmt, unsigned char *par, int *out)
{
    unsigned char *p;
    unsigned int tag;
    int value, bits, codec;
    unsigned char *data;

    snd_hdr_defaults(par);
    bits = 16;
    codec = 0;
    p = hdr + ((hdr[3] & 2) ? 8 : 4);
    W(fmt, 0) = 22050;
    B(fmt, 2) = (unsigned char)((B(fmt, 2) & 0xfc) | 1);
    *out = 0;
    while (snd_hdr_next_tag(&p, &tag, &value, &data) != 0) {
        switch (tag) {
        case 0x81: bits = value; break;
        case 0x83: codec = value; break;
        case 0x91: B(par, 0xb) = (unsigned char)value; break;
        case 0x82: B(fmt, 2) = (unsigned char)((B(fmt, 2) & 0xfc) | (value & 3)); break;
        case 0x84: W(fmt, 0) = (unsigned short)value; break;
        case 0x85: *out = value; break;
        case 0x13: B(par, 9) = (unsigned char)value; break;
        case 0x0a: B(par, 0xa) = (unsigned char)value; break;
        case 0x05: D(par, 0) = value; break;
        case 0x06: B(par, 6) = (unsigned char)value; break;
        }
    }
    if (codec != 0) {
        if (codec == 5)
            W(fmt, 2) = (unsigned short)((W(fmt, 2) & 3) | 0x18);
        else if (codec == 7)
            W(fmt, 2) = (unsigned short)((W(fmt, 2) & 3) | 0x0c);
        else if (codec == 9)
            W(fmt, 2) = (unsigned short)((W(fmt, 2) & 3) | 0x10);
    } else if (bits == 16)
        W(fmt, 2) &= 3;
    else if (bits == 8)
        W(fmt, 2) = (unsigned short)((W(fmt, 2) & 3) | 8);
    return 0;
}
