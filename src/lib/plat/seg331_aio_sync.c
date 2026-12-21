/* seg331: synchronous wrappers over the aio queue: queue a request, wait for it, collect the result. */
#include "nfs4.h"

/* aio_queue_read / aio_queue_write */
typedef unsigned int (*AioQueueXferFn)(unsigned int handle, int offset, void *buf, int size, unsigned char priority, void *user);

/* state of one chunked transfer (stack of aio_sync_transfer, passed to the queue function as user data) */
typedef struct AioXfer {
    int priority;       /* 0x00 */
    int handle;         /* 0x04 */
    int offset;         /* 0x08 */
    int remaining;      /* 0x0c bytes still to transfer */
    int done;           /* 0x10 bytes transferred */
    int chunk;          /* 0x14 size of the request in flight (<= 0x2000) */
    char *buf;          /* 0x18 */
    AioQueueXferFn fn;  /* 0x1c */
    unsigned int req;   /* 0x20 request in flight, 0 when none */
} AioXfer;

/* completion of one chunk: collect it, advance, queue the next chunk and re-arm */
/* 0x560010 */
void aio_chunk_done_cb(int id, int status, void *state)
{
    AioXfer *xf = (AioXfer *)state;
    int n = aio_collect_result(id);

    xf->req = 0;
    if (status != 1) {
        xf->remaining = 0;
        return;
    }
    xf->offset += n;
    xf->done += n;
    xf->buf += n;
    if (n < xf->chunk)
        xf->remaining = 0;          /* short transfer ends the loop */
    else
        xf->remaining -= n;
    if (xf->remaining <= 0)
        return;
    if (xf->remaining > 0x2000)
        xf->chunk = 0x2000;
    else
        xf->chunk = xf->remaining;
    xf->req = xf->fn(xf->handle, xf->offset, xf->buf, xf->chunk, xf->priority, xf);
    if (xf->req == 0) {
        xf->remaining = 0;
        return;
    }
    aio_set_callback(xf->req, (void *)(uintptr_t)aio_chunk_done_cb);
}

/* read/write size bytes in chunks of at most 0x2000 and wait; returns the bytes transferred */
/* 0x5600a0 */
int aio_sync_transfer(int handle, int offset, void *buf, int size, unsigned char priority, void *fn)
{
    AioXfer xf;

    xf.priority = priority;
    xf.handle = handle;
    xf.offset = offset;
    xf.buf = buf;
    xf.remaining = size;
    xf.done = 0;
    xf.fn = (AioQueueXferFn)fn;
    xf.chunk = size;
    if (xf.chunk > 0x2000)
        xf.chunk = 0x2000;
    xf.req = xf.fn(handle, offset, buf, xf.chunk, priority, &xf);
    if (xf.req == 0)
        return xf.done;
    aio_set_callback(xf.req, (void *)(uintptr_t)aio_chunk_done_cb);
    while (xf.remaining != 0 || xf.req != 0)
        aio_wait(xf.req);
    return xf.done;
}

/* open a file and wait; *out_handle = handle (0 on failure), returns 1 on success */
/* 0x560140 */
int aio_sync_open(char *path, unsigned int flags, unsigned char priority, unsigned int *out_handle)
{
    unsigned int id = aio_queue_open(path, flags, priority, 0);
    int ok = 0;

    if (id == 0) {
        *out_handle = id;
        return 0;
    }
    aio_wait(id);
    if (aio_get_status(id) == 1)
        ok = 1;
    *out_handle = aio_collect_result(id);
    return ok;
}

/* 0x560180 */
int aio_sync_read(int handle, int offset, void *buf, int size, unsigned char priority)
{
    return aio_sync_transfer(handle, offset, buf, size, priority, (void *)(uintptr_t)aio_queue_read);
}

/* 0x5601a0 */
int aio_sync_write(int handle, int offset, void *buf, int size, unsigned char priority)
{
    return aio_sync_transfer(handle, offset, buf, size, priority, (void *)(uintptr_t)aio_queue_write);
}

/* 0x5601c0 */
int aio_sync_close(unsigned int handle, unsigned char priority)
{
    unsigned int id = aio_queue_close(handle, priority, 0);

    if (id == 0)
        return 0;
    aio_wait(id);
    return aio_collect_result(id);
}

/* 0x5601f0 */
int aio_sync_get_size(unsigned int handle, unsigned char priority)
{
    unsigned int id = aio_queue_get_size(handle, priority, 0);

    if (id == 0)
        return 0;
    aio_wait(id);
    return aio_collect_result(id);
}

/* 0x560220 */
int aio_sync_set_eof(unsigned int handle, int size, unsigned char priority)
{
    unsigned int id = aio_queue_set_eof(handle, size, priority, 0);

    if (id == 0)
        return 0;
    aio_wait(id);
    return aio_collect_result(id);
}

/* map an archive into the cache and wait; *out_id = cache id (0 on failure), returns 1 on success */
/* 0x560250 */
int aio_sync_cache_open(char *path, unsigned int mem_flags, unsigned char priority, unsigned int *out_id)
{
    unsigned int id = aio_queue_cache_open(path, mem_flags, priority, 0);
    int ok = 0;

    if (id == 0) {
        *out_id = id;
        return 0;
    }
    aio_wait(id);
    if (aio_get_status(id) == 1)
        ok = 1;
    *out_id = aio_collect_result(id);
    return ok;
}

/* 0x560290 */
int aio_sync_evict_cache(int arg, unsigned char priority)
{
    unsigned int id = aio_queue_evict_cache(arg, priority, 0);

    if (id == 0)
        return 0;
    aio_wait(id);
    return aio_collect_result(id);
}

/* 0x5602c0 */
int aio_sync_file_exists(char *path, unsigned char priority)
{
    unsigned int id = aio_queue_file_exists(path, priority, 0);

    if (id == 0)
        return 0;
    aio_wait(id);
    return aio_collect_result(id);
}

/* 0x5602f0 */
int aio_sync_delete_file(char *path, unsigned char priority)
{
    unsigned int id = aio_queue_delete_file(path, priority, 0);

    if (id == 0)
        return 0;
    aio_wait(id);
    return aio_collect_result(id);
}
