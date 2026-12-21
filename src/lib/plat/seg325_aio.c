/* seg325: asynchronous file I/O (aio): channels with a worker thread each, request pool, memory-mapped archive cache. */
#include "nfs4.h"
#include <string.h>
#include <strings.h>

/* ---- Win32 imports, called through the game's import table ---- */
typedef void (__stdcall *iat_vp_fn)(void *);                       /* Enter/LeaveCriticalSection */

/* completion callback of a request: eax = id, edx = status, ebx = user data */
typedef void (*AioCb)(int id, int status, void *user);

/* request (0x30 bytes); lives on the free list, a channel's pending list or its done list */
typedef struct AioRequest {
    struct AioRequest *next;    /* 0x00 list link */
    unsigned int id;            /* 0x04 (generation << 5) | channel */
    unsigned int type;          /* 0x08 0 open, 1 close, 2 read, 3 write, 4 size, 5 set eof, 6 exists, 7 delete, 9 cache open, 10 evict */
    unsigned char flags;        /* 0x0c bit0 owns path buffer, bit1 cancelled, bit2 callback armed, bit3 callback fired */
    unsigned char pad0d[3];
    signed char status;         /* 0x10 0 queued, 1 done, -2 failed */
    unsigned char priority;     /* 0x11 */
    unsigned char pad12[2];
    unsigned int error;         /* 0x14 GetLastError of a failed operation */
    int handle;                 /* 0x18 */
    void *user;                 /* 0x1c */
    AioCb cb;                   /* 0x20 */
    int a24;                    /* 0x24 open flags / offset / result */
    int a28;                    /* 0x28 size / count */
    void *p2c;                  /* 0x2c path or buffer or cache entry */
} AioRequest;

/* channel (0x68 bytes), one per drive */
typedef struct AioChannel {
    int active;                 /* 0x00 worker thread running */
    int thread[PSIZE(ThreadRec) / 4];   /* 0x04 thread record (R09b: its handle by PSLOT, seg191) */
    AioRequest *cur;            /* 0x18 request being processed */
    int pending[7];      /* 0x1c sorted list (an EList, seg411) */
    int done[7];         /* 0x38 list sharing the pending list's lock */
    void *work_event;           /* 0x54 */
    void *cs;                   /* 0x58 */
    void *ready_event;          /* 0x5c */
    unsigned int gen;           /* 0x60 request id generation */
    int level;                  /* 0x64 minimum priority served */
} AioChannel;

/* memory-mapped archive cache entry (0x118 bytes) */
typedef struct AioCacheEntry {
    struct AioCacheEntry *next; /* 0x00 */
    int id;                     /* 0x04 unique negative id */
    int drive;                  /* 0x08 */
    int handle;                 /* 0x0c */
    char *mapped;               /* 0x10 */
    char name[0x104];           /* 0x14 */
} AioCacheEntry;

/* context of the cache search callback (stack of aio_open_path) */
typedef struct AioOpenCtx {
    char *archive;              /* "" matches every cache entry */
    char *member;
    unsigned int handle;
    int status;
} AioOpenCtx;


#define CHANNEL_OF(id)   ((*(AioChannel * *)&g_aio_channels) + ((id) & 0x1f))
#define CH_LOCK(ch)      ((ch)->active ? elist_lock((ch)->pending) : 0)
#define CH_UNLOCK(ch, v) do { if ((ch)->active) elist_unlock((ch)->pending, (v)); } while (0)
int aio_pred_id(int *node, void *key);
#define PRED_ID_MATCH    ((void *)aio_pred_id)   /* original predicate: node->id == key */
int aio_pred_cache_id(int *node, void *key);
#define PRED_CACHE_MATCH ((void *)aio_pred_cache_id)   /* original predicate: entry->id == key */
/* the predicates' key is a request or cache id (a number) carried in the list's void * context (R09a) */
#define ID_KEY(id)       ((void *)(intptr_t)(int)(id))

typedef unsigned int (*AioSortKeyFn)(int);

/* elist_foreach callback: try to open "member" of a cached archive (names equal, or any archive when the name is empty) */
/* 0x55ce20 */
int aio_cache_open_member(int *node, int *context)
{
    AioCacheEntry *entry = (AioCacheEntry *)node;
    AioOpenCtx *ctx = (AioOpenCtx *)context;
    int dflt = (*ctx->archive == 0) ? 1 : 0;
    unsigned int off, size;

    if (dflt == 0 && strcmp(entry->name, ctx->archive) != 0)
        return 1;
    if (archive_find_entry((unsigned int *)entry->mapped, (unsigned int *)ctx->member, 0, &off, &size) == 0)
        return dflt;
    ctx->status = fio_open_memory(entry->mapped + off, size, entry->drive, 0, &ctx->handle);
    return 0;
}

/* sort key of the pending list: priority in the top byte, then the id counter */
/* 0x55cec0 */
unsigned int aio_request_sort_key(int *req)
{
    AioRequest *r = (AioRequest *)req;

    return ((unsigned int)r->priority << 24) | (((int)r->id >> 5) & 0xffffff);
}

/* lazy init of a channel: lists, events, lock, worker thread */
/* 0x55cef0 */
void aio_channel_init(int channel)
{
    AioChannel *ch = (*(AioChannel * *)&g_aio_channels) + channel;
    int lockv;
    void *cs;

    if (ch->active != 0)
        return;
    lockv = elist_lock((&g_aio_free_list));
    ch->cur = NULL;
    elist_init(ch->pending, (void *)aio_request_sort_key, 0);
    elist_init_shared_lock(ch->done, 0, 0, ch->pending);
    ch->work_event = event_create();
    ch->ready_event = event_create_b();
    cs = cs_create();
    ch->gen = 1;
    ch->level = 0xff;
    ch->cs = cs;
    /* the channel index (a number) travels in the void * argument of the thread (R09a) */
    if (thread_create_ex((void *)aio_worker_thread, (void *)(intptr_t)channel, 0, 1, -1, ch->thread) != 0) {
        event_wait_b(ch->ready_event);
        event_reset(ch->ready_event);
    }
    elist_unlock((&g_aio_free_list), lockv);
}

/* take a request from the free list and fill it in; returns 0 when the pool is empty */
/* 0x55cfe0 */
void *aio_request_alloc(int type, unsigned char priority, void *user_data, unsigned int channel)
{
    AioRequest *req = (AioRequest *)elist_pop_front((&g_aio_free_list));
    AioChannel *ch = (*(AioChannel * *)&g_aio_channels) + channel;
    int lockv;

    if (req == NULL)
        return NULL;
    if (ch->active == 0)
        aio_channel_init(channel);
    req->status = 0;
    req->error = 0;
    req->handle = 0;
    req->cb = NULL;
    req->a24 = 0;
    req->a28 = 0;
    req->p2c = NULL;
    req->user = user_data;
    req->priority = priority;
    req->type = type;
    req->flags &= 0xf0;
    lockv = CH_LOCK(ch);
    req->id = (ch->gen << 5) | channel;
    ch->gen = (ch->gen + 1) & 0xffffff;
    if (ch->gen == 0)
        ch->gen = 1;
    CH_UNLOCK(ch, lockv);
    return req;
}

/* queue a request on its channel and wake the worker; returns the id */
/* 0x55d0d0 */
unsigned int aio_request_submit(void *req)
{
    AioRequest *r = (AioRequest *)req;
    AioChannel *ch = CHANNEL_OF(r->id);

    elist_insert_sorted(ch->pending, (int *)r);
    event_set(ch->work_event);
    return r->id;
}

/* give the request its own copy of the path (NULL -> empty string) */
/* 0x55d110 */
void aio_request_set_path(void *req, char *path)
{
    AioRequest *r = (AioRequest *)req;
    unsigned int len, size;

    if (path == NULL)
        path = (char *)&DAT_005aa7dc;
    len = strlen(path) + 1;
    size = len;
    r->flags |= 1;
    r->p2c = plat_vm_alloc(&size);
    bcopy(path, r->p2c, len);
}

/* open "archive|member" (from a cached archive) or a plain file; returns the handle (0 = failed) */
/* 0x55d160 */
unsigned int aio_open_path(char *path, unsigned int flags, int cache)
{
    char buf[0x100];
    AioOpenCtx ctx;
    char *bar = strchr(path, '|');

    ctx.archive = buf;
    ctx.member = path;
    ctx.status = 0;
    ctx.handle = 0;
    if (bar == NULL) {
        ctx.status = fio_open(path, flags, 0, &ctx.handle);
        buf[0] = 0;
    } else {
        int n = (int)(bar - path);

        strncpy(buf, path, n);
        buf[n] = 0;
        ctx.member = bar + 1;
    }
    if (cache != 0 && ctx.status == 0)
        elist_foreach((&g_aio_cache_list), (void *)aio_cache_open_member, &ctx);
    return ctx.handle;
}

/* look a request up (running one, pending list, done list); *in_pending = -1 running, 1 pending, 0 done.
   The caller holds the channel lock. */
/* 0x55d240 */
int *aio_find_request(int *channel, unsigned int id, int *in_pending)
{
    AioChannel *ch = (AioChannel *)channel;
    int *node;

    *in_pending = 0;
    if (ch->active == 0)
        return NULL;
    if (ch->cur != NULL && id == ch->cur->id) {
        *in_pending = -1;
        return (int *)ch->cur;
    }
    node = elist_find_first(ch->pending, PRED_ID_MATCH, ID_KEY(id));
    if (node != NULL) {
        *in_pending = 1;
        return node;
    }
    return elist_find_first(ch->done, PRED_ID_MATCH, ID_KEY(id));
}

/* worker thread of one channel: serve requests until the quit flag is set */
/* 0x55d2d0 */
void aio_worker_thread(int channel)
{
    AioChannel *ch = (*(AioChannel * *)&g_aio_channels) + channel;
    AioRequest *req;
    int lockv;

    ch->active = 1;
    event_set_b(ch->ready_event);
    if (g_aio_quit == 0) {
        do {
            lockv = CH_LOCK(ch);
            req = (AioRequest *)elist_pop_front(ch->pending);
            ch->cur = req;
            if (req != NULL && (int)req->priority > ch->level) {
                elist_insert_sorted(ch->pending, (int *)req);
                ch->cur = NULL;
                req = ch->cur;
            }
            if (ch->cur != NULL)
                HL_AIO_BEGIN();             /* headless: a request in flight, until its callback is done */
            CH_UNLOCK(ch, lockv);
            if (ch->cur == NULL) {
                event_wait(ch->work_event);
            } else {
                if ((req->flags & 2) == 0) {
                    switch (req->type) {
                    case 0: {                       /* open */
                        unsigned int mode;
                        int cache;

                        if (req->a24 & 1) {
                            cache = 1;
                            mode = 5;
                        } else {
                            cache = 0;
                            mode = 3;
                            if (req->a24 & 2)
                                mode = 0x13;
                            if (req->a24 & 4)
                                mode |= 0x20;
                        }
                        if (req->a24 & 8)
                            mode |= 0x800;
                        if (req->a24 & 0x10)
                            mode |= 0x100;
                        if (req->a24 & 0x20)
                            mode |= 0x200;
                        req->handle = aio_open_path((char *)req->p2c, mode, cache);
                        if (req->handle == 0) {
                            req->status = -2;
                            req->error = plat_get_last_error();
                        } else {
                            req->status = 1;
                        }
                        break;
                    }
                    case 1:                         /* close: done by aio_collect_result */
                        req->status = 1;
                        break;
                    case 2:                         /* read */
                        if (fio_seek(req->handle, req->a24) != 0) {
                            req->a28 = fio_read(req->handle, req->p2c, req->a28);
                            req->status = 1;
                        }
                        req->error = plat_get_last_error();
                        if (req->error != 0)
                            req->status = -2;
                        break;
                    case 3:                         /* write */
                        if (fio_seek(req->handle, req->a24) != 0) {
                            req->a28 = fio_write(req->handle, req->p2c, req->a28);
                            req->status = 1;
                        }
                        req->error = plat_get_last_error();
                        if (req->error != 0)
                            req->status = -2;
                        break;
                    case 4: {                       /* size */
                        unsigned int size;

                        if (fio_get_info(req->handle, NULL, NULL, &size, NULL) != 0) {
                            req->status = 1;
                            req->a24 = size;
                        } else {
                            req->status = -2;
                            req->a24 = 0;
                            req->error = plat_get_last_error();
                        }
                        break;
                    }
                    case 5:                         /* set end of file */
                        if (fio_truncate(req->handle, req->a28) != 0)
                            req->status = 1;
                        else
                            req->status = -2;
                        if (req->status == -2)
                            req->error = plat_get_last_error();
                        break;
                    case 6:                         /* exists: try to open it */
                        req->handle = aio_open_path((char *)req->p2c, 5, 1);
                        if (req->handle != 0) {
                            fio_close(req->handle);
                            req->a24 = 1;
                        } else {
                            req->a24 = 0;
                        }
                        req->status = 1;
                        break;
                    case 7:                         /* delete */
                        if (file_delete((char *)req->p2c) == 0) {
                            req->status = -2;
                            req->error = plat_get_last_error();
                        } else {
                            req->status = 1;
                        }
                        break;
                    case 8:
                        req->error = 0;
                        req->status = 1;
                        break;
                    case 9: {                       /* cache open: map a whole archive */
                        AioCacheEntry *entry = (AioCacheEntry *)req->p2c;

                        if (entry != NULL) {
                            entry->handle = aio_open_path(entry->name, 0x805, 1);
                            if (entry->handle != 0) {
                                req->status = 1;
                                entry->mapped = (char *)fio_get_memory_ptr(entry->handle);
                            } else {
                                req->status = -2;
                                req->error = plat_get_last_error();
                            }
                        }
                        break;
                    }
                    case 10:                        /* evict from the cache list */
                        elist_remove((&g_aio_cache_list), (int *)req->p2c);
                        req->status = 1;
                        break;
                    default:
                        break;
                    }
                }
                lockv = CH_LOCK(ch);
                elist_push_front(ch->done, (int *)req);
                ch->cur = NULL;
                CH_UNLOCK(ch, lockv);
                if (req->cb != NULL) {
                    req->flags |= 8;
                    if (req->flags & 2)
                        req->cb(req->id, -1, req->user);
                    else
                        req->cb(req->id, req->status, req->user);
                }
                event_set_b(ch->ready_event);
                HL_AIO_END();
            }
        } while (g_aio_quit == 0);
    }
    MEM_PUBLISH();
    ch->active = 0;
}

/* stop every worker, free the pools */
/* 0x55d650 */
void aio_shutdown(void)
{
    AioCacheEntry *entry;
    AioChannel *ch;
    int i;

    if ((*(AioChannel * *)&g_aio_channels) == NULL)
        return;
    while ((entry = (AioCacheEntry *)elist_pop_front((&g_aio_cache_list))) != NULL) {
        fio_close(entry->handle);
        plat_vm_free(entry);
    }
    g_aio_quit = 1;
    for (i = 0; i != 0x20; i++) {
        ch = (*(AioChannel * *)&g_aio_channels) + i;
        if (ch->active == 0)
            continue;
        event_set(ch->work_event);
        if (ch->active != 0) {
            do {
                thread_sleep(0);
            } while (ch->active != 0);
        }
        MEM_CONSUME();
        event_close(ch->work_event);
        event_set_and_close(ch->ready_event);
        elist_destroy_lock(ch->done);
        elist_destroy_lock(ch->pending);
    }
    plat_vm_free(g_aio_reqpool);
    plat_vm_free((*(AioChannel * *)&g_aio_channels));
    elist_destroy_lock((&g_aio_free_list));
    elist_destroy_lock((&g_aio_cache_list));
    cs_destroy(g_aio_cs);
    (*(AioChannel * *)&g_aio_channels) = NULL;
}

/* allocate the channel table and the request pool (once) */
/* 0x55d730 */
int aio_init(int max_files, int unused, int max_requests)
{
    unsigned int size;
    unsigned int n;
    char *p;

    (void)unused;
    if ((*(AioChannel * *)&g_aio_channels) == NULL) {
        if (max_files == 0)
            max_files = 0x40;
        if (max_requests == 0)
            max_requests = 0x40;
        fio_init(max_files);
        elist_init((&g_aio_free_list), 0, 0);
        elist_init((&g_aio_cache_list), 0, 0);
        size = 32 * sizeof(AioChannel);            /* 0xd00 on i686 */
        (*(AioChannel * *)&g_aio_channels) = plat_vm_alloc(&size);
        memclear((*(AioChannel * *)&g_aio_channels), size);
        size = max_requests * sizeof(AioRequest);
        g_aio_reqpool = plat_vm_alloc(&size);
        memclear(g_aio_reqpool, size);
        n = size / sizeof(AioRequest);
        p = (char *)g_aio_reqpool;
        while (n-- != 0) {
            elist_push_front((&g_aio_free_list), (int *)p);
            p += sizeof(AioRequest);
        }
        g_aio_cs = cs_create();
        g_aio_cache_seq = -1;
        plat_register_exit_handler((void *)(uintptr_t)aio_shutdown);
    }
    return 1;
}

/* 0 still queued/running, 1 done, -2 failed, -1 cancelled, -3 unknown id */
/* 0x55d810 */
int aio_get_status(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;
    int lockv, flag, result;

    lockv = CH_LOCK(ch);
    node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
    if (flag == 0) {
        if (node == NULL)
            result = -3;
        else if (node->flags & 2)
            result = -1;
        else
            result = node->status;
    } else {
        result = 0;
    }
    CH_UNLOCK(ch, lockv);
    return result;
}

/* GetLastError value stored by the worker */
/* 0x55d8d0 */
int aio_get_error(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;
    int lockv, flag;
    int result = 0;

    lockv = CH_LOCK(ch);
    node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
    if (node != NULL)
        result = node->error;
    CH_UNLOCK(ch, lockv);
    return result;
}

/* channel index of an existing request, else 0 */
/* 0x55d950 */
unsigned int aio_get_request_channel(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;
    int lockv, flag;
    unsigned int result;

    lockv = CH_LOCK(ch);
    node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
    if (node != NULL)
        result = id & 0x1f;
    else
        result = 0;
    CH_UNLOCK(ch, lockv);
    return result;
}

/* cancel a request that is not running: flag it, move it to the done list and fire its callback with -1 */
/* 0x55da00 */
void aio_cancel(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;
    int lockv, flag;

    lockv = CH_LOCK(ch);
    node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
    if (node != NULL && flag != 0) {
        int proceed = 1;

        switch (node->type) {
        case 1: case 5: case 7: case 10:
            proceed = 0;
            break;
        case 2: case 3:
            if (node == ch->cur)
                fio_take_error_flag(ch->cur->handle);
            break;
        default:
            if (node->type > 10)
                proceed = 0;
            break;
        }
        if (proceed) {
            node->flags |= 2;
            if (elist_remove(ch->pending, (int *)node) != 0) {
                elist_push_front(ch->done, (int *)node);
                if (node->cb != NULL) {
                    node->flags |= 8;
                    node->cb(node->id, -1, node->user);
                }
            }
        }
    }
    CH_UNLOCK(ch, lockv);
}

/* take a finished request off the done list, return its result by type and recycle it */
/* 0x55db00 */
int aio_collect_result(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *req;
    AioCacheEntry *entry;
    int result = 0;

    req = ch != NULL ? (AioRequest *)elist_remove_first_match(ch->done, PRED_ID_MATCH, ID_KEY(id)) : NULL;
    switch (req->type) {
    case 0:                                         /* open: handle (cancelled: close it) */
        if ((req->flags & 2) != 0 && req->handle != 0)
            fio_close(req->handle);
        else
            result = req->handle;
        break;
    case 1:                                         /* close */
        result = fio_close(req->handle);
        break;
    case 2: case 3:
        result = req->a28;
        break;
    case 4: case 6:
        result = req->a24;
        break;
    case 8:
        break;
    case 9:                                         /* cache open: keep the entry, return its id */
        entry = (AioCacheEntry *)req->p2c;
        if (entry != NULL) {
            if ((req->flags & 2) == 0 && req->status == 1) {
                elist_push_back((&g_aio_cache_list), (int *)entry);
                result = entry->id;
            } else {
                if (entry->handle != 0)
                    fio_close(entry->handle);
                mem_free(entry);
            }
        }
        break;
    case 10:                                        /* evict: close and free the entry */
        entry = (AioCacheEntry *)req->p2c;
        if (entry != NULL) {
            fio_close(entry->handle);
            result = 1;
            mem_free(entry);
        }
        break;
    default:                                        /* 5, 7 and unknown: 1 when done */
        result = (req->status == 1) ? 1 : 0;
        break;
    }
    if (req->flags & 1)
        plat_vm_free(req->p2c);
    req->id = 0;
    elist_push_back((&g_aio_free_list), (int *)req);
    return result;
}

/* wait until the request leaves the pending state, then return its status */
/* 0x55dc50 */
int aio_wait(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    int pending, flag, lockv;
    AioRequest *node;

    if (id == 0 || ch->active == 0)
        return -3;
    do {
        lockv = CH_LOCK(ch);
        node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
        pending = flag & (node != NULL ? 1 : 0);
        CH_UNLOCK(ch, lockv);
        if (pending != 0) {
            if (thread_is_current(0) != 0) {
                timer_dispatch(0);
                thread_sleep(1);
            } else {
                AioChannel *c2 = CHANNEL_OF(id);

                event_wait_b(c2->ready_event);
                event_reset(c2->ready_event);
            }
        }
    } while (pending != 0);
    return aio_get_status(id);
}

/* user data passed at alloc time */
/* 0x55dd30 */
void *aio_get_user_data(unsigned int id)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;
    int lockv, flag;
    void *result = NULL;

    lockv = CH_LOCK(ch);
    node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
    if (node != NULL)
        result = node->user;
    CH_UNLOCK(ch, lockv);
    return result;
}

/* arm a completion callback; a request that already finished calls it immediately */
/* 0x55ddb0 */
void aio_set_callback(unsigned int id, void *cb)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;
    int lockv, flag;

    lockv = CH_LOCK(ch);
    node = (AioRequest *)aio_find_request((int *)ch, id, &flag);
    if (node != NULL) {
        node->flags |= 4;
        if (flag != 0) {
            node->cb = (AioCb)cb;
        } else {
            node->cb = NULL;
            node->flags |= 8;
            ((AioCb)cb)(node->id, node->status, node->user);
        }
    }
    CH_UNLOCK(ch, lockv);
}

/* change the priority of a pending request and resort it */
/* 0x55de60 */
void aio_set_priority(unsigned int id, unsigned int priority)
{
    AioChannel *ch = CHANNEL_OF(id);
    AioRequest *node;

    if (ch != NULL) {
        node = (AioRequest *)elist_remove_first_match(ch->pending, PRED_ID_MATCH, ID_KEY(id));
        if (node != NULL) {
            node->priority = (unsigned char)priority;
            aio_request_submit(node);
        }
    }
}

/* queue: does the file exist (type 6) */
/* 0x55deb0 */
unsigned int aio_queue_file_exists(char *path, unsigned char priority, void *user_data)
{
    void *req = aio_request_alloc(6, priority, user_data, aio_path_channel(path));

    aio_request_set_path(req, path);
    return aio_request_submit(req);
}

/* queue: delete a file (type 7) */
/* 0x55dee0 */
unsigned int aio_queue_delete_file(char *path, unsigned char priority, void *user_data)
{
    void *req = aio_request_alloc(7, priority, user_data, aio_path_channel(path));

    aio_request_set_path(req, path);
    return aio_request_submit(req);
}

/* queue: open a file (type 0) */
/* 0x55df10 */
unsigned int aio_queue_open(char *path, unsigned int flags, unsigned char priority, void *user_data)
{
    void *req = aio_request_alloc(0, priority, user_data, aio_path_channel(path));

    aio_request_set_path(req, path);
    ((AioRequest *)req)->a24 = flags;
    return aio_request_submit(req);
}

/* queue: close a handle (type 1) */
/* 0x55df40 */
unsigned int aio_queue_close(unsigned int handle, unsigned char priority, void *user_data)
{
    void *req = aio_request_alloc(1, priority, user_data, fio_get_drive(handle));

    ((AioRequest *)req)->handle = handle;
    return aio_request_submit(req);
}

/* queue: read size bytes at offset into buf (type 2) */
/* 0x55df60 */
unsigned int aio_queue_read(unsigned int handle, int offset, void *buf, int size, unsigned char priority, void *user_data)
{
    AioRequest *req = (AioRequest *)aio_request_alloc(2, priority, user_data, fio_get_drive(handle));

    req->handle = handle;
    req->a24 = offset;
    req->p2c = buf;
    req->a28 = size;
    return aio_request_submit(req);
}

/* queue: write size bytes at offset from buf (type 3) */
/* 0x55dfb0 */
unsigned int aio_queue_write(unsigned int handle, int offset, void *buf, int size, unsigned char priority, void *user_data)
{
    AioRequest *req = (AioRequest *)aio_request_alloc(3, priority, user_data, fio_get_drive(handle));

    req->handle = handle;
    req->a24 = offset;
    req->p2c = buf;
    req->a28 = size;
    return aio_request_submit(req);
}

/* queue: file size (type 4) */
/* 0x55e000 */
unsigned int aio_queue_get_size(unsigned int handle, unsigned char priority, void *user_data)
{
    AioRequest *req = (AioRequest *)aio_request_alloc(4, priority, user_data, fio_get_drive(handle));

    req->handle = handle;
    return aio_request_submit(req);
}

/* queue: set end of file (type 5) */
/* 0x55e020 */
unsigned int aio_queue_set_eof(unsigned int handle, int size, unsigned char priority, void *user_data)
{
    AioRequest *req = (AioRequest *)aio_request_alloc(5, priority, user_data, fio_get_drive(handle));

    req->handle = handle;
    req->a28 = size;
    return aio_request_submit(req);
}

/* queue: map a whole archive into the cache (type 9); returns 0 when the entry cannot be allocated */
/* 0x55e070 */
unsigned int aio_queue_cache_open(char *path, unsigned int mem_flags, unsigned char priority, void *user_data)
{
    AioCacheEntry *entry = (AioCacheEntry *)mem_alloc(path, sizeof(AioCacheEntry), mem_flags);   /* 0x118 on i686 */
    AioRequest *req;
    int channel;

    if (entry == NULL)
        return 0;
    channel = aio_path_channel(path);
    CS_ENTER_IAT(g_aio_cs);
    entry->id = g_aio_cache_seq;
    g_aio_cache_seq--;
    CS_LEAVE_IAT(g_aio_cs);
    entry->handle = 0;
    entry->mapped = NULL;
    entry->drive = channel;
    strcpy(entry->name, path);
    req = (AioRequest *)aio_request_alloc(9, priority, user_data, channel);
    req->p2c = entry;
    return aio_request_submit(req);
}

/* queue: evict the cache entry with this id (type 10); 0 when there is none */
/* 0x55e120 */
unsigned int aio_queue_evict_cache(int arg, unsigned char priority, void *user_data)
{
    AioCacheEntry *entry = (AioCacheEntry *)elist_find_first((&g_aio_cache_list), PRED_CACHE_MATCH, ID_KEY(arg));
    AioRequest *req;

    if (entry == NULL)
        return 0;
    req = (AioRequest *)aio_request_alloc(10, priority, user_data, fio_get_drive(entry->handle));
    req->p2c = entry;
    return aio_request_submit(req);
}

/* run fn(level, arg) under the channel lock when level <= the channel's level (no callers found) */
/* 0x55e170 */
int aio_call_on_channel(void *func, int channel, int level, int arg)
{
    int (*fn)(int, int) = (int (*)(int, int))func;
    AioChannel *ch;
    int result = 0;

    if (channel >= 0 && channel <= 0x1f) {
        ch = (*(AioChannel * *)&g_aio_channels) + channel;
        if (ch->active == 0)
            aio_channel_init(channel);
        CS_ENTER_IAT(ch->cs);
        if (level <= ch->level) {
            int old = ch->level;

            ch->level = level;
            result = fn(level, arg);                 /* ebx/ecx survive the call: fn takes two register args at most */
            ch->level = old;
            event_set(ch->work_event);
        }
        CS_LEAVE_IAT(ch->cs);
    }
    return result;
}

/* channel of a path: 0 for "archive|member", else the drive index */
/* 0x55e220 */
int aio_path_channel(char *path)
{
    if (strchr(path, '|') != NULL)
        return 0;
    return file_drive_index_of_path(path);
}

/* spec R06 T05: the predicates PRED_ID_MATCH and PRED_CACHE_MATCH (were assembly): node->id == key */
/* 0x55ceb0 */
int aio_pred_id(int *node, void *key)
{
    if ((int)(intptr_t)key != (int)((AioRequest *)node)->id)     /* the field: past the 8-byte link on x86-64 (R09b T10) */
        return 0;
    return 1;
}

/* 0x55cee0 */
int aio_pred_cache_id(int *node, void *key)
{
    if ((int)(intptr_t)key != ((AioCacheEntry *)node)->id)          /* the field (R09b T10) */
        return 0;
    return 1;
}
