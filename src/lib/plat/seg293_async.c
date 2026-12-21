/* seg293: platform library, unpacked file loader and the asynchronous file reader (worker thread + request queue). */
#include "nfs4.h"
#include <stddef.h>
#include <string.h>

/* sndeng_wait_callback_done has no generated prototype (names.tsv convention keep) */
void sndeng_wait_callback_done(void);

/* the game's bcopy(src, dst, n) (0x548660, seg215) */
void bcopy(const void *src, void *dst, unsigned int n);

typedef void (*AsyncCb)(int id);

/* one request (0x28 bytes); the first dword is the link of the elist nodes */
typedef struct AsyncReq {
    struct AsyncReq *next;      /* 0x00 */
    int id;                     /* 0x04 */
    unsigned char *buf;         /* 0x08 caller buffer (type 3 / to_buf) or 0 = allocate */
    int offset;                 /* 0x0c file offset (type 3) / start offset reported by file_open_read (type 1) */
    int size;                   /* 0x10 */
    unsigned int flags;         /* 0x14 mem_alloc flags */
    unsigned char *result;      /* 0x18 allocated buffer, or the reader itself when the caller supplied the buffer */
    char *name;                 /* 0x1c copy of the file name (mem_alloc "asyncfile") */
    int type;                   /* 0x20 1 load, 2 open, 3 read, 4 close; cleared to 0 on failure */
    void *callback;             /* 0x24 AsyncCb or 0 */
} AsyncReq;

/* the reader object (mem_alloc "Gasyncreader", 0x8c + 2*count*0x28 bytes) */
typedef struct AsyncReader {
    HANDLE event;               /* 0x00 wake-up event of the thread (0 = thread not running) */
    int quit;                   /* 0x04 */
    unsigned int file;          /* 0x08 file handle opened by a type 2 request */
    int offset;                 /* 0x0c offset reported by that open */
    int size;                   /* 0x10 */
    struct AsyncReader *self;   /* 0x14 sentinel stored in req->result for caller-supplied buffers */
    AsyncReq *cur;              /* 0x18 request being processed */
    int free_list[7];    /* 0x1c elist of free requests (an EList, seg411; R09b: PSIZE) */
    int done_list[7];    /* 0x38 completed requests without callback */
    int cb_list[7];      /* 0x54 completed requests with callback (drained by the timer) */
    int pending_list[7]; /* 0x70 queued requests (thread pops from the back) */
    AsyncReq slots[1];          /* 0x8c */
} AsyncReader;

int async_pred_id(int *node, void *key);
#define PRED_ID      ((void *)async_pred_id)        /* predicate (node, key): node->id == key (not a named function) */
/* the predicate's key is a request id (a number) carried in the list's void * context (R09a) */
#define ID_KEY(id)   ((void *)(intptr_t)(id))

/* reads up to 256 header bytes at `pos`; the packed size from the header, or `size` when not packed */
/* 0x553ab0 */
unsigned int file_peek_unpacked_size(unsigned int handle, int pos, unsigned int size)
{
    unsigned char hdr[256];
    int n;
    unsigned int result = 0;

    file_set_pos_and_sync(handle, pos);
    n = (int)size - 8;
    if (n >= 256)
        n = 256;
    else if (n <= 8)
        n = 8;
    if (file_read(handle, hdr, n) != 0) {
        result = unpack_get_size(hdr);
        if (result == 0)
            result = size;
    }
    file_set_pos_and_sync(handle, pos);
    return result;
}

/* loads a file; when it is packed, returns the unpacked copy */
/* 0x553b30 */
unsigned char *file_load_unpacked(char *tag, unsigned int flags)
{
    unsigned char *result = NULL;
    unsigned char *packed;
    unsigned char *copy;
    unsigned int usize;
    int psize;

    packed = (unsigned char *)file_load_alloc(tag, flags);
    if (packed == NULL)
        return result;
    usize = unpack_get_size(packed);
    if (usize == 0)
        return packed;
    psize = heap_get_block_size(packed);
    copy = (unsigned char *)mem_alloc(tag, psize, flags ^ 0x10);
    if (copy != NULL) {
        bcopy(packed, copy, (unsigned int)psize);
        mem_free(packed);
        packed = copy;
        result = (unsigned char *)mem_alloc(tag, (int)usize, flags);
        if (result != NULL)
            unpack_decode(packed, result);
    }
    if (packed != NULL)
        mem_free(packed);
    return result;
}

/* file_load_unpacked with the global at 0x5c39b0 cleared meanwhile */
/* 0x553c00 */
unsigned char *file_load_unpacked_nodefer(char *tag, unsigned int flags)
{
    unsigned int saved = g_quiet_flag;
    unsigned char *r;

    g_quiet_flag = 0;
    r = file_load_unpacked(tag, flags);
    g_quiet_flag = saved;
    return r;
}

/* 0x553c30 */
int plat_return_zero_553c30(void)
{
    return 0;
}

/* abort the request the thread is working on and wait until the thread has left it */
/* 0x553c40 */
void async_cancel_current(void)
{
    AsyncReq *cur;

    if ((*(AsyncReader * *)&g_async_reader) == NULL)
        return;
    cur = (*(AsyncReader * *)&g_async_reader)->cur;
    if (cur != NULL)
        cur->type = 0;
    event_set_arg2((&g_thread_rec), (*(AsyncReader * *)&g_async_reader)->event);
    while ((*(AsyncReader * *)&g_async_reader)->event != 0 && cur != NULL && cur == (*(AsyncReader * *)&g_async_reader)->cur)
        thread_sleep(0);
}

/* timer callback: hand the completed requests that have a callback to it */
/* 0x553c90 */
int async_dispatch_completed(void)
{
    AsyncReq *req;

    if (elist_count((*(AsyncReader * *)&g_async_reader)->cb_list) == 0)
        return 0;
    req = (AsyncReq *)elist_pop_back((*(AsyncReader * *)&g_async_reader)->cb_list);
    while (req != NULL) {
        if (req->result == NULL || req->result == (unsigned char *)(*(AsyncReader * *)&g_async_reader)->self)
            elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
        else
            elist_push_front((*(AsyncReader * *)&g_async_reader)->done_list, (int *)req);
        /* the request is read again after being linked into the list (as the original does) */
        ((AsyncCb)req->callback)(req->id);
        req = (AsyncReq *)elist_pop_back((*(AsyncReader * *)&g_async_reader)->cb_list);
    }
    return 0;
}

/* create the reader (count*2 request slots), the completion timer and the worker thread */
/* 0x553d10 */
void async_init(int count, int unused, unsigned int flags)
{
    int n = count + count;

    (void)unused;
    int size;
    AsyncReq *slot;

    if ((*(AsyncReader * *)&g_async_reader) != NULL)
        async_shutdown();
    size = n * (int)sizeof(AsyncReq) + (int)offsetof(AsyncReader, slots);     /* n * 0x28 + 0x8c on i686 */
    (*(AsyncReader * *)&g_async_reader) = (AsyncReader *)mem_alloc((&g_tag_reader), size, flags);
    memclear((*(AsyncReader * *)&g_async_reader), (unsigned int)size);
    (*(AsyncReader * *)&g_async_reader)->self = (*(AsyncReader * *)&g_async_reader);
    elist_init((*(AsyncReader * *)&g_async_reader)->free_list, 0, 0);
    elist_init((*(AsyncReader * *)&g_async_reader)->done_list, 0, 0);
    elist_init((*(AsyncReader * *)&g_async_reader)->cb_list, 0, 0);
    elist_init((*(AsyncReader * *)&g_async_reader)->pending_list, 0, 0);
    slot = (*(AsyncReader * *)&g_async_reader)->slots;
    do {
        elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)slot);
        slot++;
        n--;
    } while (n != 0);
    timer_register((void *)async_dispatch_completed, 4, 3);
    thread_create((void *)async_thread_proc, 0, 1, -1, (&g_thread_rec));
    while ((*(AsyncReader * *)&g_async_reader)->event == 0)
        thread_sleep(0);
}

/* free everything the queue holds (names, result buffers) and the reader itself */
static void async_drain_list(int *list)
{
    AsyncReq *req = (AsyncReq *)elist_pop_front(list);

    while (req != NULL) {
        if (req->name != NULL)
            mem_free(req->name);
        if (req->result != NULL)
            mem_free(req->result);
        elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
        req = (AsyncReq *)elist_pop_front(list);
    }
}

/* 0x553e20 */
void async_shutdown(void)
{
    AsyncReader *r = (*(AsyncReader * *)&g_async_reader);

    if (r == NULL)
        return;
    r->quit = 1;
    async_cancel_current();
    while ((*(AsyncReader * *)&g_async_reader)->event != 0)
        thread_sleep(0);
    MEM_CONSUME();
    async_drain_list((*(AsyncReader * *)&g_async_reader)->pending_list);
    async_drain_list((*(AsyncReader * *)&g_async_reader)->done_list);
    async_drain_list((*(AsyncReader * *)&g_async_reader)->cb_list);
    timer_unregister((void *)async_dispatch_completed);
    elist_destroy_lock((*(AsyncReader * *)&g_async_reader)->free_list);
    elist_destroy_lock((*(AsyncReader * *)&g_async_reader)->done_list);
    elist_destroy_lock((*(AsyncReader * *)&g_async_reader)->pending_list);
    elist_destroy_lock((*(AsyncReader * *)&g_async_reader)->cb_list);
    if ((*(AsyncReader * *)&g_async_reader)->file != 0)
        file_close((*(AsyncReader * *)&g_async_reader)->file);
    mem_free((*(AsyncReader * *)&g_async_reader));
    (*(AsyncReader * *)&g_async_reader) = NULL;
}

/* strdup into "asyncfile" memory */
static char *async_copy_name(char *name, unsigned int flags)
{
    char *copy = (char *)mem_alloc((&g_tag_file), (int)strlen(name) + 1, flags);

    strcpy(copy, name);
    return copy;
}

/* queue "load file `name`" (type 1); the thread allocates the buffer. Returns the request id (0 = no free slot) */
/* 0x553fb0 */
int async_queue_load_file(char *name, int alloc_flags, void *callback)
{
    AsyncReq *req = (AsyncReq *)elist_pop_front((*(AsyncReader * *)&g_async_reader)->free_list);

    if (req == NULL)
        return 0;
    req->buf = NULL;
    req->offset = 0;
    req->size = 0;
    req->type = 1;
    req->result = NULL;
    req->flags = (unsigned int)alloc_flags;
    req->callback = callback;
    req->id = g_async_next_id;
    g_async_next_id = g_async_next_id + 1;
    req->name = async_copy_name(name, g_heap_default_flags);
    elist_push_front((*(AsyncReader * *)&g_async_reader)->pending_list, (int *)req);
    event_set_arg2((&g_thread_rec), (*(AsyncReader * *)&g_async_reader)->event);
    return req->id;
}

/* 0x554070 */
int async_queue_load_file_nocb(char *name, int alloc_flags)
{
    return async_queue_load_file(name, alloc_flags, 0);
}

/* like async_queue_load_file, into the caller's buffer `dest_buf` */
/* 0x554080 */
int async_queue_load_file_to_buf(char *name, void *dest_buf, void *callback)
{
    AsyncReq *req = (AsyncReq *)elist_pop_front((*(AsyncReader * *)&g_async_reader)->free_list);

    if (req == NULL)
        return 0;
    req->offset = 0;
    req->size = 0;
    req->type = 1;
    req->result = NULL;
    req->id = g_async_next_id;
    req->buf = (unsigned char *)dest_buf;
    req->callback = callback;
    req->flags = g_heap_default_flags;
    g_async_next_id = g_async_next_id + 1;
    req->name = async_copy_name(name, g_heap_default_flags);
    elist_push_front((*(AsyncReader * *)&g_async_reader)->pending_list, (int *)req);
    event_set_arg2((&g_thread_rec), (*(AsyncReader * *)&g_async_reader)->event);
    return req->id;
}

/* 0x554140 */
int async_queue_load_file_to_buf_nocb(char *name, void *dest_buf)
{
    return async_queue_load_file_to_buf(name, dest_buf, 0);
}

/* queue "open file `name`" (type 2; NULL name just closes the previous one) */
/* 0x554150 */
void async_queue_open_file(char *name)
{
    AsyncReq *req = (AsyncReq *)elist_pop_front((*(AsyncReader * *)&g_async_reader)->free_list);

    if (req == NULL)
        return;
    req->buf = NULL;
    req->offset = 0;
    req->size = 0;
    req->type = 2;
    req->callback = 0;
    req->id = g_async_next_id;
    req->result = NULL;
    req->flags = g_heap_default_flags;
    g_async_next_id = g_async_next_id + 1;
    if (name == NULL)
        req->name = NULL;
    else
        req->name = async_copy_name(name, g_heap_default_flags);
    elist_push_front((*(AsyncReader * *)&g_async_reader)->pending_list, (int *)req);
    event_set_arg2((&g_thread_rec), (*(AsyncReader * *)&g_async_reader)->event);
}

/* 0x554230 */
void plat_call_return_zero(void)
{
    plat_return_zero_553c30();
}

/* queue a read (type 3) of `size` bytes at reader offset + `len` into `dest` */
/* 0x554240 */
int async_queue_read(int len, void *dest, int size, void *callback)
{
    AsyncReq *req = (AsyncReq *)elist_pop_front((*(AsyncReader * *)&g_async_reader)->free_list);

    if (req == NULL)
        return 0;
    req->id = g_async_next_id;
    g_async_next_id = g_async_next_id + 1;
    req->type = 3;
    req->result = NULL;
    req->name = NULL;
    req->callback = callback;
    req->offset = (*(AsyncReader * *)&g_async_reader)->offset + len;
    req->buf = (unsigned char *)dest;
    req->flags = g_heap_default_flags;
    req->size = size;
    elist_push_front((*(AsyncReader * *)&g_async_reader)->pending_list, (int *)req);
    event_set_arg2((&g_thread_rec), (*(AsyncReader * *)&g_async_reader)->event);
    return req->id;
}

/* 0x5542e0 */
int async_queue_read_a(int offset, void *dest, int size)
{
    return async_queue_read(offset, dest, size, 0);
}

/* the three parameters are really (dest, size, callback): the wrapper shifts them and passes offset 0 */
/* 0x5542f0 */
int async_queue_read_b(void *dest, int size, void *callback)
{
    return async_queue_read(0, dest, size, callback);
}

/* 0x554300 */
int async_queue_read_c(void *dest, int size)
{
    return async_queue_read(0, dest, size, 0);
}

/* cancel request `id` wherever it is (pending, done, callback list) */
/* 0x554320 */
void async_cancel_request(int id)
{
    AsyncReq *req;

    req = (AsyncReq *)elist_remove_first_match((*(AsyncReader * *)&g_async_reader)->pending_list, PRED_ID, ID_KEY(id));
    if (req != NULL) {
        if (req->type == 1 || req->type == 2) {
            if (req->name != NULL) {
                mem_free(req->name);
                req->name = NULL;
            }
        }
        elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
        return;
    }
    async_cancel_current();   /* cancels whatever is current, not necessarily `id` */
    req = (AsyncReq *)elist_remove_first_match((*(AsyncReader * *)&g_async_reader)->done_list, PRED_ID, ID_KEY(id));
    if (req == NULL)
        req = (AsyncReq *)elist_remove_first_match((*(AsyncReader * *)&g_async_reader)->cb_list, PRED_ID, ID_KEY(id));
    if (req == NULL)
        return;
    if (req->result != NULL && req->result != (unsigned char *)(*(AsyncReader * *)&g_async_reader)->self)
        mem_free(req->result);
    req->result = NULL;
    elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
}

/* take the finished request `id` from the done list; its result buffer if it succeeded, else 0 */
/* 0x5543f0 */
void *async_take_completed_buffer(int id)
{
    AsyncReq *req = (AsyncReq *)elist_remove_first_match((*(AsyncReader * *)&g_async_reader)->done_list, PRED_ID, ID_KEY(id));

    if (req == NULL)
        return NULL;
    elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
    if (req->type == 0)
        return NULL;
    return req->result;
}

/* 0 = not finished, 1 = finished ok, -1 = failed */
/* 0x554440 */
int async_poll_completed(int id)
{
    AsyncReq *req = (AsyncReq *)elist_remove_first_match((*(AsyncReader * *)&g_async_reader)->done_list, PRED_ID, ID_KEY(id));

    if (req == NULL)
        return 0;
    elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
    if (req->type != 0)
        return 1;
    return -1;
}

/* worker thread: pop requests from the pending list and run them until the quit flag is set */
/* 0x5544a0 */
void async_thread_proc(void)
{
    char name[256];
    unsigned int handle;
    AsyncReq *req;
    HANDLE ev;
    int t;

    ev = event_create();
    (*(AsyncReader * *)&g_async_reader)->event = ev;
    (*(AsyncReader * *)&g_async_reader)->cur = NULL;
    (*(AsyncReader * *)&g_async_reader)->quit = 0;
    while ((*(AsyncReader * *)&g_async_reader)->quit == 0) {
        HL_AIO_BEGIN();                     /* headless: counted before the pop, so no request is ever unseen */
        req = (AsyncReq *)elist_pop_back((*(AsyncReader * *)&g_async_reader)->pending_list);
        if (req == NULL) {
            HL_AIO_END();
            event_wait((*(AsyncReader * *)&g_async_reader)->event);
            continue;
        }
        (*(AsyncReader * *)&g_async_reader)->cur = req;
        switch (req->type) {
        case 1:   /* load a whole file (or its first `size` bytes into the caller's buffer) */
            strcpy(name, req->name);
            mem_free(req->name);
            req->name = NULL;
            file_open_read(name, (int *)&handle, &req->offset, &req->size);
            req->result = NULL;
            if (handle == 0) {
                req->buf = NULL;
            } else {
                t = req->size / 270 + sndeng_stub_return_1000();
                if (req->buf == NULL) {
                    req->buf = (unsigned char *)mem_alloc(name, req->size, req->flags);
                    req->result = req->buf;
                } else {
                    req->result = (unsigned char *)(*(AsyncReader * *)&g_async_reader)->self;
                }
                sndeng_run_callback_locked(t);
                sndeng_wait_callback_done();
                fio_lock((int)handle);
                file_set_pos_and_sync(handle, req->offset);
                if (file_read(handle, req->buf, (unsigned int)req->size) == 0)
                    req->type = 0;
                fio_unlock((int)handle);
                file_close(handle);
                handle = 0;
                if (req->type == 0 && req->result != (unsigned char *)(*(AsyncReader * *)&g_async_reader)->self) {
                    mem_free(req->result);
                    req->result = NULL;
                    req->buf = NULL;
                }
            }
            if (req->callback != 0)
                elist_push_front((*(AsyncReader * *)&g_async_reader)->cb_list, (int *)req);
            else
                elist_push_front((*(AsyncReader * *)&g_async_reader)->done_list, (int *)req);
            break;
        case 2:   /* open the file the following reads refer to */
            if ((*(AsyncReader * *)&g_async_reader)->file != 0)
                file_close((*(AsyncReader * *)&g_async_reader)->file);
            (*(AsyncReader * *)&g_async_reader)->file = 0;
            if (req->name != NULL) {
                t = sndeng_stub_return_1000();
                sndeng_run_callback_locked(t);
                sndeng_wait_callback_done();
                file_open_read(req->name, (int *)&(*(AsyncReader * *)&g_async_reader)->file, &(*(AsyncReader * *)&g_async_reader)->offset, &(*(AsyncReader * *)&g_async_reader)->size);
                mem_free(req->name);
                req->name = NULL;
            }
            elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
            break;
        case 3:   /* read from the open file */
            if ((*(AsyncReader * *)&g_async_reader)->file == 0) {
                req->type = 0;
            } else {
                t = req->size / 270 + sndeng_stub_return_1000();
                sndeng_run_callback_locked(t);
                sndeng_wait_callback_done();
                fio_lock((int)(*(AsyncReader * *)&g_async_reader)->file);
                file_set_pos_and_sync((*(AsyncReader * *)&g_async_reader)->file, req->offset);
                if (file_read((*(AsyncReader * *)&g_async_reader)->file, req->buf, (unsigned int)req->size) == 0)
                    req->type = 0;
                fio_unlock((int)(*(AsyncReader * *)&g_async_reader)->file);
            }
            if (req->callback != 0)
                elist_push_front((*(AsyncReader * *)&g_async_reader)->cb_list, (int *)req);
            else
                elist_push_front((*(AsyncReader * *)&g_async_reader)->done_list, (int *)req);
            break;
        case 4:   /* close the open file */
            if ((*(AsyncReader * *)&g_async_reader)->file != 0)
                file_close((*(AsyncReader * *)&g_async_reader)->file);
            (*(AsyncReader * *)&g_async_reader)->file = 0;
            elist_push_front((*(AsyncReader * *)&g_async_reader)->free_list, (int *)req);
            break;
        default:
            break;
        }
        (*(AsyncReader * *)&g_async_reader)->cur = NULL;
        HL_AIO_END();
        thread_sleep(1);
    }
    if ((*(AsyncReader * *)&g_async_reader)->file != 0)
        file_close((*(AsyncReader * *)&g_async_reader)->file);
    (*(AsyncReader * *)&g_async_reader)->file = 0;
    (*(AsyncReader * *)&g_async_reader)->cur = NULL;
    event_close((*(AsyncReader * *)&g_async_reader)->event);
    MEM_PUBLISH();
    (*(AsyncReader * *)&g_async_reader)->event = 0;
}

/* spec R06 T05: the predicate PRED_ID (0x553c20, was assembly): node->id == key */
/* 0x553c20 */
int async_pred_id(int *node, void *key)
{
    if ((int)(intptr_t)key != ((AsyncReq *)node)->id)     /* the field: past the 8-byte link on x86-64 (R09b T10) */
        return 0;
    return 1;
}
