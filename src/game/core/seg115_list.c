/* seg115: generic locked list (list_*): optional CRITICAL_SECTION, nodes {prev,next,sortlink,data}. */
#include "nfs4.h"
#include <strings.h>
#include "plat_win32.h"

/* list header (0x30 bytes); the first 0x1c bytes are copied from the creation descriptor */
typedef struct ListHdr {
    int (*cmp)(void *a, void *b, void *arg); /* +0x00 compare fn for sorted iteration */
    void *match;                             /* +0x04 default match fn (key, data) */
    void *iter_cb;                           /* +0x08 default iterate callback (data, index) */
    int (*size_fn)(void *data, void *list);  /* +0x0c item size fn (when item_size == 0) */
    int item_size;                           /* +0x10 */
    int max_count;                           /* +0x14 evict head when reached (0 = unlimited) */
    int use_lock;                            /* +0x18 */
    int count;                               /* +0x1c */
    LPCRITICAL_SECTION cs;                   /* +0x20 */
    int dirty;                               /* +0x24 */
    int *head;                               /* +0x28 */
    int *tail;                               /* +0x2c */
} ListHdr;


/* node words: +0 prev, +4 next, +8 sort link (ListNode, ptr64.tsv), data from +0xc (node + 3); on x86-64 the pointers
   live in the block of the node and the data starts past it, at PSIZE(ListNode) (spec R09b) */
#define NPREV(n)  (*(int **)PSLOT(ListNode, n, 0x0))
#define NNEXT(n)  (*(int **)PSLOT(ListNode, n, 0x4))
#define NSORT(n)  (*(int **)PSLOT(ListNode, n, 0x8))
#define NDATA(n)  ((int *)((char *)(n) + PSIZE(ListNode)))
#define NHDR      (PSIZE(ListNode) + 4)     /* header room of a node: 0x10 on i686 (the original allocates and clears it) */

#define LOCK(l)   do { if ((l)->cs != NULL) CS_ENTER((l)->cs); } while (0)
#define UNLOCK(l) do { if ((l)->cs != NULL) CS_LEAVE((l)->cs); } while (0)

/* five empty stubs */
/* 0x4e4d70 */
void list_stub_noop_a(void)
{
}

/* 0x4e4d80 */
void list_stub_noop_b(void)
{
}

/* 0x4e4d90 */
void list_stub_noop_c(void)
{
}

/* 0x4e4da0 */
void list_stub_noop_d(void)
{
}

/* 0x4e4db0 */
void list_stub_noop_e(void)
{
}

/* create the list header from a descriptor (no-op returning 1 if *handle already exists) */
/* 0x4e4dc0 */
int list_create(void **handle, void *desc)
{
    ListHdr *l;

    if (*handle == NULL) {
        l = mem_alloc((&g_tag_list), sizeof(ListHdr), 0x10);
        if (l == NULL)
            return 0;
        /* the descriptor (ListDesc) keeps its pointers in its block: each one by PSLOT, the ints as bytes */
        l->cmp = *(void **)PSLOT(ListDesc, desc, 0x0);
        l->match = *(void **)PSLOT(ListDesc, desc, 0x4);
        l->iter_cb = *(void **)PSLOT(ListDesc, desc, 0x8);
        l->size_fn = *(void **)PSLOT(ListDesc, desc, 0xc);
        bcopy((char *)desc + 0x10, &l->item_size, 0xc);
        l->count = 0;
        l->head = NULL;
        l->tail = NULL;
        if (*(int *)((char *)desc + 0x18) != 0)     /* ListDesc +0x18: use_lock */
            l->cs = cs_create();
        else
            l->cs = NULL;
        l->dirty = 1;
        *handle = l;
    }
    return 1;
}

/* free every node and the header, release the critical section */
/* 0x4e4e70 */
void list_destroy(void **handle)
{
    ListHdr *l;
    LPCRITICAL_SECTION cs;
    int *n, *next;

    if (handle != NULL && *handle != NULL) {
        l = *handle;
        cs = l->cs;
        if (cs != NULL)
            CS_ENTER(cs);
        *handle = NULL;
        for (n = l->head; n != NULL; n = next) {
            next = NNEXT(n);
            mem_free(n);
        }
        mem_free(l);
        if (cs != NULL)
            CS_LEAVE(cs);
        if (cs != NULL)
            cs_destroy(cs);
    }
}

/* free every node, keep the header */
/* 0x4e4f10 */
void list_clear(void **handle)
{
    ListHdr *l;
    int *n, *next;

    if (handle != NULL && *handle != NULL) {
        l = *handle;
        LOCK(l);
        for (n = l->head; n != NULL; n = next) {
            next = NNEXT(n);
            mem_free(n);
        }
        l->head = NULL;
        l->tail = NULL;
        l->count = 0;
        l->dirty = 1;
        UNLOCK(l);
    }
}

/* append a copy of item; evicts the head first when max_count is reached */
/* 0x4e4fc0 */
int list_push(void **handle, void *item)
{
    ListHdr *l;
    int *node, *old;
    int n;

    if (handle == NULL || *handle == NULL)
        return 0;
    l = *handle;
    if (l->item_size != 0)
        n = l->item_size;
    else
        n = l->size_fn(item, l);
    node = mem_alloc((&g_tag_node), n + NHDR, 0x10);
    if (node == NULL)
        return 0;
    memclear(node, NHDR);   /* the whole header, its block included */
    bcopy(item, NDATA(node), n);
    LOCK(l);
    if (l->max_count != 0 && l->max_count <= l->count) {
        old = l->head;
        list_unlink_node(l, l->head);
        mem_free(old);
    }
    l->count = l->count + 1;
    NPREV(node) = l->tail;
    if (l->tail != NULL)
        NNEXT(l->tail) = node;
    l->tail = node;
    if (l->head == NULL)
        l->head = node;
    NNEXT(node) = 0;
    l->dirty = 1;
    UNLOCK(l);
    return 1;
}

/* overwrite the node matching key with data (or copy_cb(data, dst)); reallocates the node when the
   size fn reports a bigger item. Original bug: the reallocated node's +4 (next) is set to the
   previous node instead of the next one. */
/* 0x4e5110 */
int list_update(void **handle, void *key, void *data, void *copy_cb)
{
    ListHdr *l;
    int *node;
    int size, newsize, oldsize;
    int *prev, *next;

    if (handle == NULL || *handle == NULL)
        return 0;
    l = *handle;
    size = l->item_size;
    LOCK(l);
    node = list_find_node(l, key, NULL);
    if (node == NULL) {
        UNLOCK(l);
        return 0;
    }
    if (size == 0) {
        newsize = l->size_fn(data, l);
        oldsize = l->size_fn(NDATA(node), l);
        size = newsize;
        if (newsize > oldsize) {
            prev = NPREV(node);
            next = NNEXT(node);
            mem_free(node);
            node = mem_alloc((&g_tag_node2), size + NHDR, 0x10);
            NPREV(node) = prev;
            if (prev == NULL)
                l->head = node;
            else
                NNEXT(prev) = node;
            NNEXT(node) = prev;
            if (next == NULL)
                l->tail = node;
            else
                NPREV(next) = node;
        }
    }
    if (copy_cb != NULL)
        ((void (*)(void *, void *))copy_cb)(data, NDATA(node));
    else
        bcopy(data, NDATA(node), size);
    l->dirty = 1;
    UNLOCK(l);
    return 1;
}

/* remove (and free) the node matching key */
/* 0x4e52a0 */
int list_remove(void **handle, void *key)
{
    ListHdr *l;
    int *node;

    if (handle == NULL || *handle == NULL)
        return 0;
    l = *handle;
    LOCK(l);
    node = list_find_node(l, key, NULL);
    if (node == NULL) {
        UNLOCK(l);
        return 0;
    }
    list_unlink_node(l, node);
    UNLOCK(l);
    mem_free(node);
    return 1;
}

/* find the node matching key; copy its data to out (item_size bytes) */
/* 0x4e5350 */
int list_find(void **handle, void *key, void *out, void *match)
{
    ListHdr *l;
    int *node;

    if (handle == NULL || *handle == NULL)
        return 0;
    if (key == 0)
        return 0;
    l = *handle;
    LOCK(l);
    node = list_find_node(l, key, match);
    if (node == NULL) {
        UNLOCK(l);
        return 0;
    }
    if (out != NULL)
        bcopy(NDATA(node), out, l->item_size);
    UNLOCK(l);
    return 1;
}

/* remove the node matching key (or the head when key is NULL), copying its data to out */
/* 0x4e5420 */
int list_pop(void **handle, void *key, void *out)
{
    ListHdr *l;
    int *node;

    if (handle == NULL || *handle == NULL)
        return 0;
    if (list_count(handle) == 0)
        return 0;
    l = *handle;
    LOCK(l);
    if (key == NULL) {
        node = l->head;
    } else {
        node = list_find_node(l, key, NULL);
        if (node == NULL) {
            UNLOCK(l);
            return 0;
        }
    }
    if (node == NULL) {
        UNLOCK(l);
        return 0;
    }
    if (out != NULL)
        bcopy(NDATA(node), out, l->item_size);
    list_unlink_node(l, node);
    UNLOCK(l);
    mem_free(node);
    return 1;
}

/* number of nodes */
/* 0x4e5530 */
int list_count(void **handle)
{
    if (handle != NULL && *handle != NULL)
        return ((ListHdr *)*handle)->count;
    return 0;
}

/* return the dirty flag and clear it */
/* 0x4e5560 */
int list_take_dirty(void **handle)
{
    ListHdr *l;
    int r;

    if (handle == NULL || *handle == NULL)
        return 0;
    l = *handle;
    LOCK(l);
    r = l->dirty;
    l->dirty = 0;
    UNLOCK(l);
    return r;
}

/* set the dirty flag */
/* 0x4e55e0 */
int list_mark_dirty(void **handle)
{
    if (handle != NULL && *handle != NULL) {
        ((ListHdr *)*handle)->dirty = 1;
        return 1;
    }
    return 0;
}

/* call cb(data, index) per node until it returns 0. order 0 = head to tail, 1 = tail to head,
   2/3 = ascending/descending by header cmp(a, b, arg) (temporary sort chain through node+8) */
/* 0x4e5630 */
void list_iterate(void **handle, int order, void *cb, void *arg)
{
    ListHdr *l;
    int *node, *n, *p, *prev, *sh;
    int idx, want, r;
    int (*fn)(void *, int);

    if (handle == NULL || *handle == NULL)
        return;
    l = *handle;
    LOCK(l);
    if (l->count == 0) {
        UNLOCK(l);
        return;
    }
    if (cb == NULL) {
        if (l->iter_cb == NULL) {
            UNLOCK(l);
            return;
        }
        cb = l->iter_cb;
    }
    fn = (int (*)(void *, int))cb;
    switch (order) {
    case 0:
        node = l->head;
        idx = 0;
        while (node != NULL && fn(NDATA(node), idx) != 0) {
            node = NNEXT(node);
            idx++;
        }
        break;
    case 1:
        node = l->tail;
        idx = 0;
        while (node != NULL && fn(NDATA(node), idx) != 0) {
            node = NPREV(node);
            idx++;
        }
        break;
    case 2:
    case 3:
        want = (order == 3) ? -1 : 1;
        sh = l->head;
        NSORT(sh) = 0;
        node = sh;
        for (;;) {
            n = NNEXT(node);
            if (n == NULL)
                break;
            p = sh;
            prev = NULL;
            while (p != NULL) {
                r = l->cmp(NDATA(n), NDATA(p), arg);
                if (r == want) {
                    if (prev == NULL)
                        sh = n;
                    else
                        NSORT(prev) = n;
                    NSORT(n) = p;
                    break;
                }
                if (NSORT(p) == 0) {
                    NSORT(n) = 0;
                    NSORT(p) = n;
                    break;
                }
                prev = p;
                p = NSORT(p);
            }
            node = n;
        }
        node = sh;
        idx = 0;
        while (idx < l->count && node != NULL && fn(NDATA(node), idx) != 0) {
            node = NSORT(node);
            idx++;
        }
        break;
    default:
        break;
    }
    UNLOCK(l);
}

/* first node whose match(key, data) returns exactly 1 (match defaults to the header's) */
/* 0x4e5880 */
void *list_find_node(void *list, void *key, void *match)
{
    ListHdr *l = list;
    int *node;

    if (l != NULL && l->count != 0) {
        if (match == NULL) {
            if (l->match == NULL)
                return NULL;
            match = l->match;
        }
        for (node = l->head; node != NULL; node = NNEXT(node)) {
            if (((int (*)(void *, void *))match)(key, NDATA(node)) == 1)
                return node;
        }
    }
    return NULL;
}

/* unlink node from the list (does not free it) */
/* 0x4e58f0 */
void list_unlink_node(void *list, int *node)
{
    ListHdr *l = list;

    if (l != NULL && node != NULL) {
        if (l->head == node)
            l->head = NNEXT(node);
        if (l->tail == node)
            l->tail = NPREV(node);
        if (NNEXT(node) != 0)
            NPREV(NNEXT(node)) = NPREV(node);
        if (NPREV(node) != 0)
            NNEXT(NPREV(node)) = NNEXT(node);
        l->count--;
        l->dirty = 1;
    }
}
