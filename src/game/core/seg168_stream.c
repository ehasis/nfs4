/* seg168: STREAM_* chunked streaming ring buffer (files/memory -> chunks routed to taps by filters). */
#include "nfs4.h"

/* Stream object (header 0x170 bytes, then requests[0x128 each], filters[0xc], taps[0x10]):
   +0x00 magic 'STRM'  +0x04 critical section  +0x08 requests  +0x0c nreq  +0x10 filters  +0x14 nfilters
   +0x18 taps  +0x1c ntaps  +0x20/+0x24 ring start/end  +0x28 state (0 idle, 1 reading, 2 ring full)
   +0x2c/+0x30 priority normal/greedy  +0x34 greedy level  +0x38 greedy on  +0x3c bytes buffered
   +0x40 oldest unreleased  +0x44 end of parsed chunks  +0x48 end of received data
   +0x4c/+0x50/+0x54 request queue head / current / tail  +0x58 free request list
   +0x5c current file name  +0x160 file handle  +0x164 file offset  +0x168 aio id  +0x16c read size
   Request: +0 id  +4 state (0 free 1 queued 2 active 3 done 4 cancelled)  +8 prev  +0xc next
   +0x10 type (0 file, 1 memory)  +0x14 name  +0x118 mem ptr  +0x11c offset/size  +0x120 length/end id
   +0x124 ring pos where its data starts.  Tap: +0 stream  +4 number  +8 pending bytes  +0xc first chunk. */
#define SI(s, o) (*(int *)((char *)(s) + (o)))
#define SU(s, o) (*(unsigned int *)((char *)(s) + (o)))
/* a pointer field (spec R09a, D8): the stream's critical section, arrays, ring positions and request links, the
   request's links, memory and ring start, the tap's stream and first chunk (symbols/ptr64/slots.tsv). Spec R09b:
   through PSLOT of the minimal types Strm (header), StrmReq and StrmTap (symbols/types/ptr64.tsv); the arrays of
   requests and taps step by PSIZE (the filters have no pointer and keep 0xc), and the header size follows. */
#define SP(s, o) (*(char **)PSLOT(Strm, s, o))         /* a pointer of the stream header */
#define RP(r, o) (*(char **)PSLOT(StrmReq, r, o))      /* a pointer of a request */
#define TP(t, o) (*(char **)PSLOT(StrmTap, t, o))      /* a pointer of a tap */

typedef void (__stdcall *cs_fn)(void *);
typedef void *(*cs_create_fn)(void);
typedef void (*void_fn)(void);
#define cs_create_orig() ((cs_create_fn)(uintptr_t)cs_create)()
#define timer_dispatch_orig() ((void_fn)(uintptr_t)timer_dispatch)()

/* 0 if tap points to a stream tap (tap->stream->magic == 'STRM'), else 1 */
/* 0x52c700 */
int stream_validate_handle(void *tap, char **out_stream, void **out_tap)
{
    int *stream;

    if (tap == NULL)
        return 1;
    stream = *(int **)PSLOT(StrmTap, tap, 0x0);
    if (*stream != 0x4d525453)
        return 1;
    *out_tap = tap;
    *out_stream = (char *)stream;
    return 0;
}

/* 0 if pos lies inside the ring interval [start, end) (wrapping when end < start), else 1 */
/* 0x52c760 */
int stream_ring_pos_outside(char *start, char *end, char *pos)
{
    if (end < start) {
        if (pos < start && end <= pos)
            return 0;
    } else if (pos < start || end <= pos) {
        return 0;
    }
    return 1;
}

/* subtracts nbytes from the buffered count; crossing the greedy level downwards turns greedy on */
/* 0x52c7b0 */
void stream_release_bytes(char *stream, int nbytes)
{
    int old, now;

    CS_ENTER_IAT(SP(stream, 0x4));
    old = SI(stream, 0x3c);
    now = old - nbytes;
    SI(stream, 0x3c) = now;
    CS_LEAVE_IAT(SP(stream, 0x4));
    if (SI(stream, 0x34) <= old && now < SI(stream, 0x34)) {
        SI(stream, 0x38) = 1;
        if (SI(stream, 0x28) == 1)
            aio_set_priority(SI(stream, 0x168), SI(stream, 0x30));
    }
}

/* pops a request from the free list and gives it a new generation id (NULL if none) */
/* 0x52c850 */
unsigned int *stream_alloc_request(char *stream)
{
    unsigned int *req;

    CS_ENTER_IAT(SP(stream, 0x4));
    if (SP(stream, 0x58) == 0) {
        req = NULL;
    } else {
        req = *(unsigned int **)PSLOT(Strm, stream, 0x58);
        SP(stream, 0x58) = RP(req, 0xc);
        g_stream_request_generation = g_stream_request_generation + 0x100;
        if (g_stream_request_generation == 0)
            g_stream_request_generation = 0x100;
        *req = (*req & 0xff) | g_stream_request_generation;
    }
    CS_LEAVE_IAT(SP(stream, 0x4));
    return req;
}

/* marks req queued and appends it at the tail of the request list */
/* 0x52c8f0 */
void stream_enqueue_request(char *stream, void *req)
{
    SI(req, 4) = 1;
    RP(req, 0xc) = 0;
    CS_ENTER_IAT(SP(stream, 0x4));
    if (SP(stream, 0x54) == 0) {
        RP(req, 0x8) = 0;
        SP(stream, 0x4c) = req;
        SP(stream, 0x50) = req;
    } else {
        RP(req, 0x8) = SP(stream, 0x54);
        RP(SP(stream, 0x54), 0xc) = req;
    }
    SP(stream, 0x54) = req;
    CS_LEAVE_IAT(SP(stream, 0x4));
}

/* request for id (slot = id & 0xff, generation must match, not free) or NULL */
/* 0x52c980 */
unsigned int *stream_find_request(char *stream, unsigned int id)
{
    unsigned int *req;

    if (SI(stream, 0xc) <= (int)(id & 0xff))
        return NULL;
    req = (unsigned int *)(SP(stream, 0x8) + (id & 0xff) * PSIZE(StrmReq));
    if (id != *req)
        return NULL;
    if (req[1] == 0)
        return NULL;
    return req;
}

/* unlinks req from the request list, marks it free and pushes it on the free list */
/* 0x52c9f0 */
void stream_free_request(char *stream, void *req)
{
    char *v;

    if (req == SP(stream, 0x4c))
        SP(stream, 0x4c) = RP(req, 0xc);
    else
        RP(RP(req, 0x8), 0xc) = RP(req, 0xc);
    if (req == SP(stream, 0x54))
        SP(stream, 0x54) = RP(req, 0x8);
    else
        RP(RP(req, 0xc), 0x8) = RP(req, 0x8);
    if (req == SP(stream, 0x50)) {
        if (RP(req, 0xc) == 0)
            v = RP(req, 0x8);
        else
            v = RP(req, 0xc);
        SP(stream, 0x50) = v;
    }
    SI(req, 4) = 0;
    RP(req, 0xc) = SP(stream, 0x58);
    SP(stream, 0x58) = req;
}

/* marks a chunk as free: its plain size first, then the mark -2, which lets the worker walk over it
   (stream_start_read). The original writes them the other way round (stream_cancelrequest, stream_kill): between the
   two the worker saw a free chunk whose size still had the tap in its high byte, and walked out of the ring (spec R11a
   T07, D8) */
static void stream_mark_free(int *chunk, int size)
{
    *(volatile int *)&chunk[1] = size;
    MEM_PUBLISH();
    *(volatile int *)&chunk[0] = -2;
}

/* the ring has no room for a read: state 2, unless the oldest chunk was freed meanwhile (0: try again). The original
   sets the state outside the critical section: a chunk freed between the last look and the state, with nothing else to
   free, left the stream stopped for good, since stream_release starts the reading again only from state 2 (H1 of spec
   A01; spec R11a T07, D10) */
static int stream_set_full(char *stream)
{
    int full;

    HL_STRESS_POINT();          /* headless stress: the window of H1 */
    CS_ENTER_IAT(SP(stream, 0x4));
    full = SP(stream, 0x40) == SP(stream, 0x44) || **(int *volatile *)PSLOT(Strm, stream, 0x40) != -2;
    if (full)
        SI(stream, 0x28) = 2;
    CS_LEAVE_IAT(SP(stream, 0x4));
    return full;
}

/* tap number of the first filter (mask, match) that accepts the chunk id; -2 if none */
/* 0x52caa0 */
unsigned int stream_match_filter(char *stream, unsigned int *chunk)
{
    unsigned int *flt;
    int i = 0;

    for (;;) {
        if (SI(stream, 0x14) <= i)
            return 0xfffffffe;
        flt = (unsigned int *)(SP(stream, 0x10) + i * 0xc);
        if ((*chunk & flt[0]) == flt[1])
            break;
        i++;
    }
    return flt[2];
}

/* parses the received data into chunks, tags each with its tap and accounts bytes; 1 when the
   current request's end chunk id was seen */
/* 0x52cb10 */
int stream_dispatch_received_chunks(char *stream)
{
    char *cur = SP(stream, 0x50);
    unsigned int *chunk;
    unsigned int size, tapno;
    int abort_, old, now;
    char *t;

    for (;;) {
        if (SP(stream, 0x48) - SP(stream, 0x44) < 8)
            return 0;
        chunk = *(unsigned int **)PSLOT(Strm, stream, 0x44);
        size = chunk[1];
        if ((size & 0xff000000) != 0) {
            fatal_error((&DAT_0059f0b0));
            return 0;
        }
        if (SP(stream, 0x48) < SP(stream, 0x44) + size)
            return 0;
        tapno = stream_match_filter(stream, chunk);
        if ((int)tapno < 0) {
            if (tapno == 0xfffffffe)
                fatal_error((&DAT_0059f0df));
            CS_ENTER_IAT(SP(stream, 0x4));
            abort_ = SI(cur, 4) == 4;
            if (!abort_) {
                *chunk = 0xfffffffe;
                SP(stream, 0x44) = SP(stream, 0x44) + size;
            }
        } else {
            chunk[1] = chunk[1] | (tapno << 24);
            MEM_PUBLISH();          /* before the end of the chunks moves: stream_kill walks up to it, no lock */
            CS_ENTER_IAT(SP(stream, 0x4));
            abort_ = SI(cur, 4) == 4;
            if (!abort_) {
                t = SP(stream, 0x18) + tapno * PSIZE(StrmTap) - PSIZE(StrmTap);
                SI(t, 8) = SI(t, 8) + size;
                HL_STRESS_POINT();      /* headless stress: the window between the count and the first chunk */
                if (SU(t, 8) == size)
                    TP(t, 0xc) = (char *)chunk;
                SP(stream, 0x44) = SP(stream, 0x44) + size;
                old = SI(stream, 0x3c);
                now = old + size;
                SI(stream, 0x3c) = now;
                if (old < SI(stream, 0x34) && SI(stream, 0x34) <= now)
                    SI(stream, 0x38) = 0;
            }
        }
        CS_LEAVE_IAT(SP(stream, 0x4));
        HL_STREAM_EV('D', stream, chunk, chunk[1], abort_);
        if (abort_)
            break;
        if (*chunk == *(unsigned int *)(cur + 0x120))
            return 1;
    }
    return 0;
}

/* aio callback: the file open finished, remember the handle and start reading */
/* 0x52cd00 */
int stream_file_open_callback(int a, int b, char *stream)
{
    (void)a;
    SI(stream, 0x160) = aio_collect_result(SI(stream, 0x168));
    if (SI(stream, 0x160) == 0) {
        fatal_error((&DAT_0059f105), (char *)(stream + 0x5c));
        return 0;
    }
    stream_start_read(stream, SI(stream, 0x30));
    return b;
}

/* aio callback: the old file was closed, open the new one (stream+0x5c) */
/* 0x52cd80 */
int stream_begin_file_open(int a, int b, char *stream)
{
    (void)a;
    aio_collect_result(SI(stream, 0x168));
    SI(stream, 0x168) = aio_queue_open((char *)(stream + 0x5c), 1, (unsigned char)SI(stream, 0x30), stream);
    if (SI(stream, 0x168) == 0) {
        fatal_error((&DAT_0059f128));
        return 0;
    }
    aio_set_callback(SI(stream, 0x168), (void *)stream_file_open_callback);
    return b;
}

/* aio callback: a read finished; account the bytes, dispatch chunks and continue or finish */
/* 0x52ce20 */
int stream_read_complete_callback(int a, int b, char *stream)
{
    (void)a;
    char *cur = SP(stream, 0x50);
    int eof, n, r;

    if (SI(cur, 0x10) == 1) {
        n = SI(stream, 0x16c);
        if (SI(stream, 0x164) + n < SI(cur, 0x11c))
            eof = 0;
        else
            eof = 1;
    } else {
        n = aio_collect_result(SI(stream, 0x168));
        if (n < SI(stream, 0x16c))
            eof = 1;
        else
            eof = 0;
    }
    SI(stream, 0x164) = SI(stream, 0x164) + n;
    SP(stream, 0x48) = SP(stream, 0x48) + n;
    HL_STREAM_EV('c', stream, n, eof, SI(cur, 4));
    r = stream_dispatch_received_chunks(stream);
    if (SI(cur, 4) == 4) {
        stream_advance_request(stream, SI(stream, 0x30));
        return 0;
    }
    if (!eof && r == 0) {
        stream_start_read(stream, SI(stream, 0x30));
        return b;
    }
    CS_ENTER_IAT(SP(stream, 0x4));
    if (SI(cur, 4) != 4)
        SI(cur, 4) = 3;
    CS_LEAVE_IAT(SP(stream, 0x4));
    stream_advance_request(stream, SI(stream, 0x30));
    return 0;
}

/* moves on to the next queued request (opening/closing files as needed), or goes idle */
/* 0x52cf60 */
void stream_advance_request(char *stream, int priority)
{
    int done;
    char *next, *req = 0;
    void *cb;

    CS_ENTER_IAT(SP(stream, 0x4));
    if (SP(stream, 0x50) == 0) {
        done = 1;
    } else if (SI(SP(stream, 0x50), 4) == 1) {
        done = 0;
    } else {
        next = RP(SP(stream, 0x50), 0xc);
        if (next == 0) {
            done = 1;
        } else {
            SP(stream, 0x50) = next;
            done = 0;
        }
    }
    if (done) {
        SI(stream, 0x28) = 0;
    } else {
        req = SP(stream, 0x50);
        RP(req, 0x124) = SP(stream, 0x44);
        SI(req, 4) = 2;
    }
    CS_LEAVE_IAT(SP(stream, 0x4));
    HL_STREAM_EV('A', stream, req, done, SP(stream, 0x44));
    if (!done) {
        SP(stream, 0x48) = SP(stream, 0x44);
        if (SI(req, 0x10) == 1) {
            SI(stream, 0x164) = 0;
        } else {
            SI(stream, 0x164) = SI(req, 0x11c);
            if (strcmp((char *)(req + 0x14), (char *)(stream + 0x5c)) != 0) {
                strcpy((char *)(stream + 0x5c), (char *)(req + 0x14));
                if (SI(stream, 0x160) == 0) {
                    SI(stream, 0x168) = aio_queue_open((char *)(stream + 0x5c), 1, (unsigned char)priority, stream);
                    if (SI(stream, 0x168) == 0) {
                        fatal_error((&DAT_0059f14f));
                        return;
                    }
                    cb = (void *)stream_file_open_callback;
                } else {
                    SI(stream, 0x168) = aio_queue_close(SI(stream, 0x160), (unsigned char)priority, stream);
                    if (SI(stream, 0x168) == 0) {
                        fatal_error((&DAT_0059f176));
                        return;
                    }
                    cb = (void *)stream_begin_file_open;
                }
                aio_set_callback(SI(stream, 0x168), cb);
                return;
            }
        }
        stream_start_read(stream, priority);
    }
}

/* frees consumed ring space (and wraps the pending tail), then starts the next read of up to
   0x2000 bytes (file: async aio read; memory: direct copy) */
/* 0x52d150 */
void stream_start_read(char *stream, int priority)
{
    int *hdr;
    int room;
    char *req, *nxt;
    unsigned int used, i;
    unsigned int *s, *d;
    unsigned char *sb, *db;

again:
    while (SP(stream, 0x40) != SP(stream, 0x44)) {
        hdr = *(int **)PSLOT(Strm, stream, 0x40);
        if (*hdr == -1) {
            SP(stream, 0x40) = SP(stream, 0x20);
        } else {
            if (*hdr != -2)
                break;
            MEM_CONSUME();                      /* freed by the other side: its size only after the mark */
            SP(stream, 0x40) = SP(stream, 0x40) + hdr[1];
        }
    }
    CS_ENTER_IAT(SP(stream, 0x4));
    while (req = SP(stream, 0x4c), nxt = RP(req, 0xc), nxt != 0 && SI(nxt, 4) != 1
           && stream_ring_pos_outside(SP(stream, 0x40), SP(stream, 0x48), RP(nxt, 0x124) - 1) == 0)
        stream_free_request(stream, req);
    CS_LEAVE_IAT(SP(stream, 0x4));
    HL_STREAM_EV('S', stream, SP(stream, 0x40), SP(stream, 0x44), SP(stream, 0x48));
    if (SP(stream, 0x40) <= SP(stream, 0x48)) {
        room = (int)(SP(stream, 0x24) - SP(stream, 0x48)) - 8;
        if (!(0x1fff < room)) {
            used = (unsigned int)(SP(stream, 0x48) - SP(stream, 0x44));
            if ((int)(SP(stream, 0x40) - SP(stream, 0x20)) < (int)(used + 1)) {
                HL_STREAM_EV('F', stream, room, used, 1);
                if (!stream_set_full(stream))
                    goto again;
                return;
            }
            /* wrap: move the unparsed bytes to the ring start and mark the old tail with -1 */
            s = *(unsigned int **)PSLOT(Strm, stream, 0x44);
            d = *(unsigned int **)PSLOT(Strm, stream, 0x20);
            for (i = used >> 2; i != 0; i--)
                *d++ = *s++;
            sb = (unsigned char *)s;
            db = (unsigned char *)d;
            for (i = used & 3; i != 0; i--)
                *db++ = *sb++;
            s = *(unsigned int **)PSLOT(Strm, stream, 0x44);
            s[0] = 0xffffffff;
            s[1] = 8;
            MEM_PUBLISH();      /* the mark of the wrap before the end of the chunks moves, as above */
            HL_STREAM_EV('W', stream, s, used, SP(stream, 0x20));
            SP(stream, 0x44) = SP(stream, 0x20);
            SP(stream, 0x48) = SP(stream, 0x44) + used;
            room = (int)(SP(stream, 0x40) - SP(stream, 0x48)) - 1;
        }
    } else {
        room = (int)(SP(stream, 0x40) - SP(stream, 0x48)) - 1;
    }
    if (room < 0x2000) {
        HL_STREAM_EV('F', stream, room, SP(stream, 0x40), 2);
        if (!stream_set_full(stream))
            goto again;
        return;
    }
    HL_STREAM_EV('Q', stream, SP(stream, 0x48), room, SI(SP(stream, 0x50), 0x10));
    req = SP(stream, 0x50);
    if (SI(req, 0x10) != 1) {
        SI(stream, 0x16c) = 0x2000;
        SI(stream, 0x168) = aio_queue_read(SI(stream, 0x160), SI(stream, 0x164), *(void **)PSLOT(Strm, stream, 0x48),
                                           SI(stream, 0x16c), (unsigned char)priority, stream);
        if (SI(stream, 0x168) != 0) {
            aio_set_callback(SI(stream, 0x168), (void *)stream_read_complete_callback);
            return;
        }
        fatal_error((&DAT_0059f19e));
        return;
    }
    if (SI(req, 0x11c) < SI(stream, 0x164) + room)
        room = SI(req, 0x11c) - SI(stream, 0x164);
    SI(stream, 0x16c) = room;
    used = *(unsigned int *)(stream + 0x16c);
    s = *(unsigned int **)PSLOT(StrmReq, req, 0x118);
    d = *(unsigned int **)PSLOT(Strm, stream, 0x48);
    for (i = used >> 2; i != 0; i--)
        *d++ = *s++;
    sb = (unsigned char *)s;
    db = (unsigned char *)d;
    for (i = used & 3; i != 0; i--)
        *db++ = *sb++;
    RP(req, 0x118) = RP(req, 0x118) + SI(stream, 0x16c);
    stream_read_complete_callback(0, 0, stream);
}

/* size of the stream header + request, filter and tap arrays */
/* 0x52d420 */
int stream_calc_header_size(int nreq, int nfilters, int ntaps)
{
    return ntaps * PSIZE(StrmTap) + nreq * PSIZE(StrmReq) + PSIZE(Strm) + nfilters * 0xc;
}

/* builds a stream in mem (mem_size bytes); returns the tap array (0 and a fatal error if the
   parameters are invalid) */
/* 0x52d470 */
void *stream_create(int nreq, int nfilters, int ntaps, int *mem, int mem_size)
{
    int hdr, i;
    int *req, *flt;
    char *m = (char *)mem;
    void *cs;

    hdr = stream_calc_header_size(nreq, nfilters, ntaps);
    if (mem_size - hdr < 0x6000) {
        fatal_error((&DAT_0059f1c5));
        return 0;
    }
    if (nreq < 2) {
        fatal_error((&DAT_0059f1ee));
        return 0;
    }
    if (0x100 < nreq) {
        fatal_error((&DAT_0059f225));
        return 0;
    }
    if (nfilters < 1 || 0x10 < nfilters) {
        fatal_error((&DAT_0059f248));
        return 0;
    }
    if (ntaps < 1 || nfilters < ntaps) {
        fatal_error((&DAT_0059f273));
        return 0;
    }
    *mem = 0x4d525453;
    cs = cs_create_orig();
    SP(m, 0x4) = cs;
    SP(m, 0x8) = (char *)mem + PSIZE(Strm);
    mem[3] = nreq;
    SP(m, 0x10) = SP(m, 0x8) + nreq * PSIZE(StrmReq);
    mem[5] = nfilters;
    SP(m, 0x18) = SP(m, 0x10) + nfilters * 0xc;
    mem[7] = ntaps;
    SP(m, 0x20) = SP(m, 0x18) + ntaps * PSIZE(StrmTap);
    SP(m, 0x24) = m + mem_size;
    mem[10] = 0;
    mem[0xb] = 0x96;
    mem[0xc] = 0x32;
    mem[0xd] = 0;
    mem[0xe] = 0;
    mem[0xf] = 0;
    SP(m, 0x40) = SP(m, 0x20);
    SP(m, 0x44) = SP(m, 0x20);
    SP(m, 0x48) = SP(m, 0x20);
    SP(m, 0x4c) = 0;
    SP(m, 0x50) = 0;
    SP(m, 0x54) = 0;
    SP(m, 0x58) = SP(m, 0x8);
    memset(mem + 0x17, 0, 0x104);
    mem[0x58] = 0;
    for (i = 0; i < nreq; i++) {
        req = (int *)(SP(m, 0x8) + i * PSIZE(StrmReq));
        req[0] = i;
        req[1] = 0;
        RP(req, 0xc) = SP(m, 0x8) + (i + 1) * PSIZE(StrmReq);
    }
    RP(SP(m, 0x8) + (nreq - 1) * PSIZE(StrmReq), 0xc) = 0;
    for (i = 0; i < nfilters; i++) {
        flt = (int *)(SP(m, 0x10) + i * 0xc);
        flt[0] = 0;
        flt[1] = 0;
        flt[2] = 1;
    }
    for (i = 0; i < ntaps; i++) {
        flt = (int *)(SP(m, 0x18) + i * PSIZE(StrmTap));
        TP(flt, 0x0) = m;
        flt[1] = i + 1;
        flt[2] = 0;
    }
    HL_STREAM_CREATED(mem);                 /* headless: the probe of spec A01 */
    return SP(m, 0x18);
}

/* sets filter filter_no (1-based): chunk ids with (id & mask) == match go to tap tap_no */
/* 0x52d7b0 */
void stream_setfilter(void *tap, int filter_no, int mask, int match, int tap_no)
{
    char *stream;
    void *t;
    int *flt;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f29b));
        return;
    }
    if (filter_no < 1 || SI(stream, 0x14) < filter_no) {
        fatal_error((&DAT_0059f2c5));
        return;
    }
    if (filter_no == SI(stream, 0x14) && (mask != 0 || match != 0)) {
        fatal_error((&DAT_0059f2ef));
        return;
    }
    if ((tap_no < 1 && tap_no != -1 && tap_no != -2) || SI(stream, 0x1c) < tap_no) {
        fatal_error((&DAT_0059f31c));
        return;
    }
    if (SI(stream, 0x28) != 0) {
        fatal_error((&DAT_0059f343));
        return;
    }
    flt = (int *)(SP(stream, 0x10) + (filter_no - 1) * 0xc);
    flt[0] = mask;
    flt[1] = match;
    flt[2] = tap_no;
}

/* waits for the stream to stop reading, then invalidates it and releases its resources */
/* 0x52d8c0 */
void stream_destroy(void *tap)
{
    char *stream;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f379));
        return;
    }
    stream_kill(tap);
    while (SI(stream, 0x28) == 1) {
        if (thread_is_current(0) != 0)
            timer_dispatch_orig();
        thread_sleep(0);
    }
    /* the worker writes the idle state inside the section: let it leave before the section goes (spec R11a T07, D8) */
    CS_ENTER_IAT(SP(stream, 0x4));
    CS_LEAVE_IAT(SP(stream, 0x4));
    SI(stream, 0) = 0;
    cs_destroy(SP(stream, 0x4));
    aio_sync_close(SI(stream, 0x160), 'd');
}

/* stores the normal (+0x2c) and greedy (+0x30) aio priorities */
/* 0x52d950 */
void stream_setpriority(void *handle, int a, int b)
{
    char *stream;
    void *t;

    if (stream_validate_handle(handle, &stream, &t) != 0) {
        fatal_error((&DAT_0059f3a1));
        return;
    }
    SI(stream, 0x2c) = a;
    SI(stream, 0x30) = b;
}

/* sets the greedy level; switches greedy state if the buffered amount now falls on the other side */
/* 0x52d9a0 */
void stream_setgreedylevel(void *tap, int level)
{
    char *stream;
    int old, buffered, was, now;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f3cd));
        return;
    }
    old = SI(stream, 0x34);
    SI(stream, 0x34) = level;
    buffered = SI(stream, 0x3c);
    was = buffered < old;
    now = buffered < level;
    if (was != now)
        stream_setgreedystate(tap, now);
}

/* sets the greedy flag; turning it on while reading raises the aio priority */
/* 0x52da30 */
void stream_setgreedystate(void *tap, int state)
{
    char *stream;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f3fc));
        return;
    }
    SI(stream, 0x38) = state;
    if (state != 0) {
        if (SI(stream, 0x28) != 1)
            return;
        aio_set_priority(SI(stream, 0x168), SI(stream, 0x30));
    }
}

/* address of tap number tap_no (1-based) */
/* 0x52daa0 */
void *stream_taphandle(void *tap, int tap_no)
{
    char *stream;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f42b));
        return 0;
    }
    if (0 < tap_no && tap_no <= SI(stream, 0x1c))
        return SP(stream, 0x18) + (tap_no * PSIZE(StrmTap) - PSIZE(StrmTap));
    fatal_error((&DAT_0059f455));
    return 0;
}

/* tap number of a tap handle */
/* 0x52db10 */
int stream_tapnum(void *handle)
{
    char *stream;
    void *t;

    if (stream_validate_handle(handle, &stream, &t) == 0)
        return SI(t, 4);
    fatal_error((&DAT_0059f47c));
    return 0;
}

/* queues a file request (name, byte offset, length); starts streaming if idle; returns its id */
/* 0x52db50 */
unsigned int stream_queuefile(void *tap, char *filename, unsigned int offset, unsigned int length)
{
    char *stream;
    int prev, prio;
    void *t;
    unsigned int *req;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f4a3));
        return 0;
    }
    req = stream_alloc_request(stream);
    if (req == NULL)
        return 0;
    req[4] = 0;
    strncpy((char *)(req + 5), filename, 0x103);
    req[0x47] = offset;
    req[0x48] = length;
    stream_enqueue_request(stream, req);
    CS_ENTER_IAT(SP(stream, 0x4));
    prev = SI(stream, 0x28);
    if (prev == 0)
        SI(stream, 0x28) = 1;
    CS_LEAVE_IAT(SP(stream, 0x4));
    HL_STREAM_EV('q', stream, req[0], prev, SP(stream, 0x50));
    if (prev == 0) {
        if (SI(stream, 0x38) == 0)
            prio = SI(stream, 0x2c);
        else
            prio = SI(stream, 0x30);
        stream_advance_request(stream, prio);
    }
    return *req;
}

/* queues a memory request (chunks at mem, size bytes or scanned up to the chunk end_id); returns its id */
/* 0x52dc50 */
unsigned int stream_queuemem(void *tap, unsigned int *mem, unsigned int size, unsigned int end_id)
{
    char *stream;
    int prev, total;
    void *t;
    unsigned int *req, *p, sz;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f4cd));
        return 0;
    }
    req = stream_alloc_request(stream);
    if (req == NULL)
        return 0;
    if (size == 0) {
        total = 0;
        for (p = mem; *p != end_id; p = (unsigned int *)((char *)p + sz)) {
            sz = p[1];
            total += sz;
        }
        size = total + p[1];
    }
    req[4] = 1;
    RP(req, 0x118) = (char *)mem;
    req[0x47] = size;
    req[0x48] = end_id;
    stream_enqueue_request(stream, req);
    CS_ENTER_IAT(SP(stream, 0x4));
    prev = SI(stream, 0x28);
    if (prev == 0)
        SI(stream, 0x28) = 1;
    CS_LEAVE_IAT(SP(stream, 0x4));
    if (prev == 0)
        stream_advance_request(stream, 0);
    return *req;
}

/* cancels a request: queued ones are freed, active ones are marked cancelled and their chunks discarded */
/* 0x52dd70 */
void stream_cancelrequest(void *tap, unsigned int req_id)
{
    char *stream, *tent, *first;
    int skip, i, sz;
    void *t;
    unsigned int *req;
    int *start, *lo, *hi, *p;
    unsigned int mask;
    int pend;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f4f6));
        return;
    }
    CS_ENTER_IAT(SP(stream, 0x4));
    req = stream_find_request(stream, req_id);
    if (req == NULL || req[1] == 4) {
        skip = 1;
    } else if (req[1] == 1) {
        stream_free_request(stream, req);
        skip = 1;
    } else {
        req[1] = 4;
        start = *(int **)PSLOT(Strm, stream, 0x40);
        lo = start;
        if (req != *(unsigned int **)PSLOT(Strm, stream, 0x4c))
            lo = (int *)RP(req, 0x124);
        if (RP(req, 0xc) == 0 || SI(RP(req, 0xc), 4) == 1)
            hi = *(int **)PSLOT(Strm, stream, 0x44);
        else
            hi = (int *)RP(RP(req, 0xc), 0x124);
        skip = 0;
    }
    CS_LEAVE_IAT(SP(stream, 0x4));
    if (skip)
        return;
    HL_STREAM_EV('X', stream, req_id, lo, hi);
    for (i = 0; i < SI(stream, 0x1c); i++) {
        tent = SP(stream, 0x18) + i * PSIZE(StrmTap);
        /* spec A01 (review): the same race as in stream_get below: the original reads the tap's pending bytes and
           first chunk outside the critical section, and the worker's dispatch sets the first chunk of an empty
           tap only after it added to the pending bytes; here both are read inside the section. The normal build
           keeps the original. */
        CS_ENTER_IAT(SP(stream, 0x4));
        pend = SI(tent, 8);
        first = TP(tent, 0xc);
        CS_LEAVE_IAT(SP(stream, 0x4));
        if (0 < pend) {
            if (stream_ring_pos_outside((char *)start, (char *)lo, first) == 0) {
                while (stream_ring_pos_outside((char *)lo, (char *)hi, TP(tent, 0xc)) != 0) {
                    p = stream_get(tent);
                    stream_release(tent, p);
                    if (SI(tent, 8) < 1)
                        break;
                }
            } else {
                mask = SI(tent, 4) << 24;
                p = lo;
                while (p != hi) {
                    MEM_CONSUME();
                    if (*p == -1) {
                        p = *(int **)PSLOT(Strm, stream, 0x20);
                    } else {
                        sz = p[1] & 0xffffff;
                        if (((unsigned int)p[1] & 0xff000000) == mask) {
                            CS_ENTER_IAT(SP(stream, 0x4));
                            SI(tent, 8) = SI(tent, 8) - sz;
                            CS_LEAVE_IAT(SP(stream, 0x4));
                            stream_release_bytes(stream, sz);
                            stream_mark_free(p, sz);
                        }
                        p = (int *)((char *)p + sz);
                    }
                }
            }
        }
    }
}

/* cancels everything: all requests, all pending chunks, all counters */
/* 0x52dfb0 */
void stream_kill(void *tap)
{
    char *stream;
    int i;
    void *t;
    unsigned int *req, u;
    int *p;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f524));
        return;
    }
    req = *(unsigned int **)PSLOT(Strm, stream, 0x54);
    if (req == NULL)
        return;
    HL_STREAM_EV('K', stream, SP(stream, 0x40), SP(stream, 0x44), SI(stream, 0x28));
    while (req[1] == 1 || req[1] == 2) {
        stream_cancelrequest(tap, *req);
        req = *(unsigned int **)PSLOT(Strm, stream, 0x54);
    }
    while (SP(stream, 0x4c) != SP(stream, 0x50))
        stream_free_request(stream, SP(stream, 0x4c));
    SI(SP(stream, 0x50), 4) = 4;
    for (i = 0; i < SI(stream, 0x1c); i++)
        SI(SP(stream, 0x18) + i * PSIZE(StrmTap), 8) = 0;
    stream_release_bytes(stream, SI(stream, 0x3c));
    p = *(int **)PSLOT(Strm, stream, 0x40);
    while (p != *(int **)PSLOT(Strm, stream, 0x44)) {
        MEM_CONSUME();                          /* the header after the end it was compared with */
        if (*p == -1) {
            p = *(int **)PSLOT(Strm, stream, 0x20);
        } else {
            u = p[1];
            stream_mark_free(p, u & 0xffffff);
            p = (int *)((char *)p + (u & 0xffffff));
        }
    }
    if (SI(stream, 0x28) == 2)
        SI(stream, 0x28) = 0;
    HL_STREAM_EV('k', stream, SP(stream, 0x40), SP(stream, 0x44), SI(stream, 0x28));
}

/* next chunk of this tap (NULL if none pending); advances the tap to its following chunk */
/* 0x52e0f0 */
int *stream_get(void *tap)
{
    char *stream, *tent, *chunk;
    int rem;
    void *t;
    unsigned int sz;
    int *p;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f549));
        return 0;
    }
    tent = t;
    /* spec A01 (D1): the original reads the tap's pending bytes (+8) and first chunk (+0xc) outside the stream's
       critical section, while the aio worker's stream_dispatch_received_chunks, inside it, adds to the pending
       bytes first and only then sets the first chunk of a tap that was empty. A read in between saw bytes pending
       with the old first chunk: 0 in a new stream (crash), else the chunk handed out last (a walk through garbage,
       a chunk released twice, a pending count gone negative that wedges the stream). Here both are read, and the
       count taken, inside the section; the walk below stays outside: the chunks it crosses were dispatched before
       the count read here. The normal build keeps the original. */
    CS_ENTER_IAT(SP(stream, 0x4));
    if (SI(tent, 8) == 0) {
        CS_LEAVE_IAT(SP(stream, 0x4));
        return 0;
    }
    chunk = TP(tent, 0xc);
    HL_STREAM_EV('g', stream, tent, chunk, SI(chunk, 4));
    sz = SI(chunk, 4) & 0xffffff;
    SI(chunk, 4) = sz;
    rem = SI(tent, 8) - sz;
    SI(tent, 8) = rem;
    CS_LEAVE_IAT(SP(stream, 0x4));
    HL_STREAM_EV('h', stream, chunk, sz, rem);
    if (0 < rem) {
        p = (int *)(chunk + sz);
        while (((unsigned int)p[1] & 0xff000000) != (unsigned int)(SI(tent, 4) << 24)) {
            if (*p == -1)
                p = *(int **)PSLOT(Strm, stream, 0x20);
            else
                p = (int *)((char *)p + (p[1] & 0xffffff));
        }
        TP(tent, 0xc) = (char *)p;
        HL_STREAM_EV('G', stream, chunk, rem, p);
    }
    return (int *)chunk;
}

/* gives a chunk back: marks it free (-2), releases its bytes, restarts reading if the ring was full */
/* 0x52e200 */
void stream_release(void *tap, int *chunk)
{
    char *stream;
    int prev, prio, size;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) != 0) {
        fatal_error((&DAT_0059f56d));
        return;
    }
    if (chunk < *(int **)PSLOT(Strm, stream, 0x20) || (int *)(SP(stream, 0x24) - 8) < chunk) {
        fatal_error((&DAT_0059f595));
        return;
    }
    if (*chunk == -2) {
        fatal_error((&DAT_0059f5d1));
        return;
    }
    size = chunk[1];            /* before the mark: the original reads it after, when the chunk may be written over */
    MEM_PUBLISH();                              /* the chunk was read: the worker may write over it */
    *chunk = -2;
    stream_release_bytes(stream, size);
    CS_ENTER_IAT(SP(stream, 0x4));
    prev = SI(stream, 0x28);
    if (prev == 2)
        SI(stream, 0x28) = 1;
    CS_LEAVE_IAT(SP(stream, 0x4));
    HL_STREAM_EV('R', stream, chunk, size, prev);
    if (prev == 2) {
        if (SI(stream, 0x38) == 0)
            prio = SI(stream, 0x2c);
        else
            prio = SI(stream, 0x30);
        stream_start_read(stream, prio);
    }
}

/* pending bytes of the tap */
/* 0x52e300 */
int stream_gettable(void *tap)
{
    char *stream;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) == 0)
        return SI(t, 8);
    fatal_error((&DAT_0059f603));
    return 0;
}

/* stream state (0 idle, 1 reading, 2 ring full) */
/* 0x52e340 */
int stream_state(void *handle)
{
    char *stream;
    void *t;

    if (stream_validate_handle(handle, &stream, &t) == 0)
        return SI(stream, 0x28);
    fatal_error((&DAT_0059f62c));
    return 0;
}

/* 1 if the stream is idle and the tap has nothing pending */
/* 0x52e380 */
int stream_isendofstream(void *tap)
{
    char *stream;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) == 0) {
        if (SI(stream, 0x28) == 0) {
            MEM_CONSUME();                      /* the pending bytes after the state: none left once idle */
            if (SI(t, 8) == 0)
                return 1;
            return 0;
        }
    } else {
        fatal_error((&DAT_0059f652));
    }
    return 0;
}

/* ring buffer size in bytes */
/* 0x52e3e0 */
int stream_buffersize(void *tap)
{
    char *stream;
    void *t;

    if (stream_validate_handle(tap, &stream, &t) == 0)
        return (int)(SP(stream, 0x24) - SP(stream, 0x20));
    fatal_error((&DAT_0059f680));
    return 0;
}

/* bytes currently buffered */
/* 0x52e420 */
int stream_bufferusage(void *handle)
{
    char *stream;
    void *t;

    if (stream_validate_handle(handle, &stream, &t) == 0)
        return SI(stream, 0x3c);
    fatal_error((&DAT_0059f6ab));
    return 0;
}

/* id of the request that produced the tap's first pending chunk */
/* 0x52e460 */
int stream_taprequestid(void *handle)
{
    char *stream, *next, *pos, *start, *end;
    int *cur;
    void *t;

    if (stream_validate_handle(handle, &stream, &t) != 0) {
        fatal_error((&DAT_0059f6d7));
        return 0;
    }
    if (SI(t, 8) == 0)
        return 0;
    CS_ENTER_IAT(SP(stream, 0x4));
    pos = TP(t, 0xc);
    cur = *(int **)PSLOT(Strm, stream, 0x4c);
    start = SP(stream, 0x40);
    next = RP(cur, 0xc);
    while (next != 0 && SI(RP(cur, 0xc), 4) != 1) {
        end = RP(RP(cur, 0xc), 0x124);
        if (stream_ring_pos_outside(start, end, pos) != 0)
            break;
        cur = (int *)RP(cur, 0xc);
        next = RP(cur, 0xc);
        start = end;
    }
    CS_LEAVE_IAT(SP(stream, 0x4));
    return *cur;
}

/* state of the request with this id (0 if unknown) */
/* 0x52e540 */
int stream_requeststate(void *handle, unsigned int id)
{
    char *stream;
    void *t;
    unsigned int *req;

    if (stream_validate_handle(handle, &stream, &t) != 0) {
        fatal_error((&DAT_0059f704));
        return 0;
    }
    req = stream_find_request(stream, id);
    if (req == NULL)
        return 0;
    return req[1];
}
