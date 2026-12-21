/* seg411: platform library: EA compressed-data front end (unpack_decode/get_size) and the "elist" singly linked
   list with an optional critical section.
   List layout (int[7]): [0] count, [1] flags (bit0 = stop/dirty, bit1 = owns the critical section), [2] head,
   [3] tail, [4] key/compare function (node, user) -> unsigned, [5] user value, [6] CRITICAL_SECTION *.
   Node: next pointer at +0. */
#include "nfs4.h"
#include "plat_win32.h"

typedef unsigned int (*elist_key_fn)(int *node, void *user);

/* the default key of a list: the node itself (0x56dda0, a lone ret that leaves the node in EAX; spec R06 T07: it
   was assembly) */
/* 0x56dda0 */
unsigned int elist_key_self(int *node, void *user)
{
    (void)user;
    return (unsigned int)(uintptr_t)node;   /* the key is the node's address (a number) */
}
typedef int (*elist_pred_fn)(int *node, void *ctx);

/* pointer slots of the list (R09a): [2] head, [3] tail, [4] key fn, [5] user, [6] CRITICAL_SECTION *; node next.
   On x86-64 with the layout (D34) the five pointers of a list and the link of a node live in side tables of the
   runtime, by the address of the list or of the node (ELIST_SLOT, ELINK in ptr64.h): a list keeps its 0x1c bytes of
   the i686 and a node its own layout, wherever they lie (data block, typed objects, C structs) */
#define L_COUNT(l)  (l)[0]
#define L_FLAGS(l)  (l)[1]
#define L_HEAD(l)   (*(int **)&ELIST_SLOT(l, 2))
#define L_TAIL(l)   (*(int **)&ELIST_SLOT(l, 3))
#define L_KEYFN(l)  ELIST_SLOT(l, 4)
#define L_USER(l)   ELIST_SLOT(l, 5)
#define L_CS(l)     ELIST_SLOT(l, 6)
#define NEXT(n)     (*(int **)&ELINK(n))
#define L_FLAGB(l)  (((unsigned char *)(l))[4])
#define LOCK(l)     CS_ENTER((LPCRITICAL_SECTION)L_CS(l))
#define UNLOCK(l)   CS_LEAVE((LPCRITICAL_SECTION)L_CS(l))

/* true for the compression tags the library knows (header byte0 & 0xfe, byte1 0xfb or 0x32) */
static int unpack_tag_ok(unsigned char *src, unsigned char *tag)
{
    if (src[1] != 0xfb && src[1] != 0x32)
        return 0;
    *tag = src[0] & 0xfe;
    return *tag == 0x10 || *tag == 0x18 || *tag == 0x30 || *tag == 0x32 || *tag == 0x34 || *tag == 0x46 || *tag == 0x4a;
}

/* decompress an EA packed image (refpack 0x10, dxt 0x18, huffman 0x30/0x32/0x34, pair 0x46, rle 0x4a);
   returns the decoder's result, for 0x4a the big-endian 24-bit size from bytes 2..4, 0 if unknown */
/* 0x56dc70 */
unsigned int unpack_decode(unsigned char *src, unsigned char *dst)
{
    unsigned char tag;
    unsigned int size;
    if (!unpack_tag_ok(src, &tag))
        return 0;
    switch (tag) {
    case 0x10:
        return shp_decode_refpack((unsigned short *)src, (unsigned int *)dst, 1);
    case 0x18:
        return shp_decode_dxt(src, (unsigned short *)dst, 1);
    case 0x46:
        return (unsigned int)shp_decode_pairenc(src, dst);
    case 0x4a:
        size = ((unsigned int)src[2] << 16) | ((unsigned int)src[3] << 8) | src[4];   /* read before decoding */
        shp_decode_rle_4a((unsigned int *)src, (unsigned int *)dst);
        return size;
    default:
        return shp_decode_huffman(src, dst, 1);
    }
}

/* same header check; returns the big-endian 24-bit unpacked size from bytes 2..4 (0 for an unknown header) */
/* 0x56dd30 */
unsigned int unpack_get_size(unsigned char *src)
{
    unsigned char tag;
    if (!unpack_tag_ok(src, &tag))
        return 0;
    return ((unsigned int)src[2] << 16) | ((unsigned int)src[3] << 8) | src[4];
}

/* follows next up to n+1 times (node->next, then n more); stops at NULL */
/* 0x56ddb0 */
void *elist_node_advance(void *node, int n)
{
    int *p = NEXT(node);
    if (p != NULL) {
        while (--n != -1) {
            p = NEXT(p);
            if (p == NULL)
                break;
        }
    }
    return p;
}

/* unlinks node (no lock): fixes count/head/tail, clears node->next, sets flag bit0; returns 1 if it was in the list */
/* 0x56ddd0 */
int elist_unlink_node(int *list, int *node)
{
    int r = 0;
    if (node != NULL && (unsigned int)L_COUNT(list) > 0) {
        int *head = L_HEAD(list);
        if (node == head) {
            int *tail = L_TAIL(list);
            r = 1;
            L_COUNT(list) = L_COUNT(list) - 1;
            if (head == tail) {
                L_HEAD(list) = 0;
                L_TAIL(list) = L_HEAD(list);
            } else {
                L_HEAD(list) = NEXT(head);
            }
        } else {
            int *prev = head;
            int *cur;
            if (NEXT(head) != 0) {
                do {
                    if (node == NEXT(prev))
                        break;
                    prev = NEXT(prev);
                } while (NEXT(prev) != 0);
            }
            cur = NEXT(prev);
            if (cur != NULL && node == cur) {
                r = 1;
                L_COUNT(list) = L_COUNT(list) - 1;
                NEXT(prev) = NEXT(cur);
                if (node == L_TAIL(list))
                    L_TAIL(list) = prev;
            }
        }
        if (r != 0) {
            NEXT(node) = 0;
            L_FLAGB(list) |= 1;
        }
    }
    return r;
}

/* empty list that owns a new critical section; cmp_fn default = stub at 0x56dda0 */
/* 0x56de80 */
void elist_init(int *list, void *cmp_fn, void *user)
{
    void *cs = cs_create();
    L_COUNT(list) = 0;
    L_FLAGS(list) = 2;
    L_HEAD(list) = 0;
    L_TAIL(list) = 0;
    L_CS(list) = cs;
    if (cmp_fn == 0)
        cmp_fn = (void *)elist_key_self;
    L_USER(list) = user;
    L_KEYFN(list) = cmp_fn;
}

/* empty list that shares the critical section of another list (does not own it) */
/* 0x56dec0 */
void elist_init_shared_lock(int *list, void *cmp_fn, void *user, int *other)
{
    void *cs = L_CS(other);
    L_COUNT(list) = 0;
    L_FLAGS(list) = 0;
    L_HEAD(list) = 0;
    L_TAIL(list) = 0;
    L_CS(list) = cs;
    if (cmp_fn == 0)
        cmp_fn = (void *)elist_key_self;
    L_USER(list) = user;
    L_KEYFN(list) = cmp_fn;
}

/* frees the critical section if the list owns it (flag bit1), then clears the pointer */
/* 0x56df00 */
void elist_destroy_lock(int *list)
{
    if (L_FLAGS(list) & 2)
        cs_destroy(L_CS(list));
    L_CS(list) = 0;
}

/* 0x56df30 */
void elist_push_front(int *list, int *node)
{
    LOCK(list);
    if (node != NULL) {
        NEXT(node) = L_HEAD(list);
        L_HEAD(list) = node;
        L_COUNT(list) = L_COUNT(list) + 1;
        if (NEXT(node) == 0)
            L_TAIL(list) = node;
        L_FLAGB(list) |= 1;
    }
    UNLOCK(list);
}

/* 0x56df70 */
void elist_push_back(int *list, int *node)
{
    LOCK(list);
    if (node != NULL) {
        int *tail = L_TAIL(list);
        NEXT(node) = 0;
        L_TAIL(list) = node;
        L_COUNT(list) = L_COUNT(list) + 1;
        if (tail == NULL) {
            L_HEAD(list) = node;
            L_FLAGB(list) |= 1;
        } else {
            NEXT(tail) = node;
            L_FLAGB(list) |= 1;
        }
    }
    UNLOCK(list);
}

/* removes and returns the head (NULL if empty); the flag bit0 is set either way */
/* 0x56dfd0 */
int *elist_pop_front(int *list)
{
    int *head;
    LOCK(list);
    head = L_HEAD(list);
    if (head != NULL) {
        int *next;
        if (head == L_TAIL(list)) {
            L_TAIL(list) = 0;
            next = L_TAIL(list);
        } else {
            next = NEXT(head);
        }
        L_HEAD(list) = next;
        L_COUNT(list) = L_COUNT(list) - 1;
        NEXT(head) = 0;
    }
    L_FLAGB(list) |= 1;
    UNLOCK(list);
    return head;
}

/* removes and returns the tail (NULL if empty); walks from the head to find its predecessor */
/* 0x56e030 */
int *elist_pop_back(int *list)
{
    int *tail;
    LOCK(list);
    tail = L_TAIL(list);
    if (tail != NULL) {
        int *head = L_HEAD(list);
        L_COUNT(list) = L_COUNT(list) - 1;
        if (tail == head) {
            L_HEAD(list) = 0;
            L_TAIL(list) = L_HEAD(list);
        } else {
            int *prev;
            L_TAIL(list) = head;
            for (;;) {
                int *nxt;
                prev = L_TAIL(list);
                nxt = NEXT(prev);
                if (tail == nxt)
                    break;
                L_TAIL(list) = nxt;
            }
            NEXT(prev) = 0;
        }
        NEXT(tail) = 0;
    }
    L_FLAGB(list) |= 1;
    UNLOCK(list);
    return tail;
}

/* inserts node before the first element whose key is >= the node's key (key fn (node, user), unsigned) */
/* 0x56e0a0 */
void elist_insert_sorted(int *list, int *node)
{
    LOCK(list);
    if (node != NULL) {
        unsigned int key = ((elist_key_fn)L_KEYFN(list))(node, L_USER(list));
        int *prev = NULL;
        int *cur;
        L_COUNT(list) = L_COUNT(list) + 1;
        cur = L_HEAD(list);
        while (cur != NULL) {
            if (((elist_key_fn)L_KEYFN(list))(cur, L_USER(list)) >= key)
                break;
            prev = cur;
            cur = NEXT(cur);
        }
        NEXT(node) = cur;
        if (prev == NULL)
            L_HEAD(list) = node;
        else
            NEXT(prev) = node;
        if (cur == NULL)
            L_TAIL(list) = node;
        L_FLAGB(list) |= 1;
    }
    UNLOCK(list);
}

/* locked unlink; NOTE the original returns the caller's EDI (garbage) for node == NULL, we return 0 */
/* 0x56e120 */
int elist_remove(int *list, int *node)
{
    int r = 0;
    LOCK(list);
    if (node != NULL)
        r = elist_unlink_node(list, node);
    UNLOCK(list);
    return r;
}

/* 0x56e170 */
int elist_count(int *list)
{
    return L_COUNT(list);
}

/* position of node (0 = head) walking while the key does not exceed the node's key; -1 if not found */
/* 0x56e180 */
int elist_index_of(int *list, int *node)
{
    int *l = list;
    int r = 0;
    LOCK(l);
    if (node == NULL) {
        r = -1;
    } else {
        elist_key_fn fn = (elist_key_fn)L_KEYFN(l);
        int *cur = L_HEAD(l);
        unsigned int key = 0;
        if (fn != NULL)
            key = fn(node, L_USER(l));
        while (cur != NULL) {
            if (cur == node)
                break;
            if (fn != NULL && fn(cur, L_USER(l)) > key)
                break;
            cur = NEXT(cur);
            r++;
        }
        if (cur != node)
            r = -1;
    }
    UNLOCK(l);
    return r;
}

/* key of the head node (-1 if the list is empty) */
/* 0x56e200 */
unsigned int elist_head_key(int *list)
{
    int *l = list;
    unsigned int r = (unsigned int)-1;
    int *head;
    LOCK(l);
    head = L_HEAD(l);
    if (head != NULL)
        r = ((elist_key_fn)L_KEYFN(l))(head, L_USER(l));
    UNLOCK(l);
    return r;
}

/* byte-identical twin of elist_head_key */
/* 0x56e250 */
unsigned int elist_head_key2(int *list)
{
    int *l = list;
    unsigned int r = (unsigned int)-1;
    int *head;
    LOCK(l);
    head = L_HEAD(l);
    if (head != NULL)
        r = ((elist_key_fn)L_KEYFN(l))(head, L_USER(l));
    UNLOCK(l);
    return r;
}

/* first node for which pred(node, ctx) is nonzero (ctx in EBX); with pred == NULL the head */
/* 0x56e2a0 */
int *elist_find_first(int *list, void *pred, void *ctx)
{
    int *l = list;
    int *node;
    LOCK(l);
    node = L_HEAD(l);
    while (node != NULL) {
        if (pred == 0)
            break;
        if (((elist_pred_fn)pred)(node, ctx) != 0)
            break;
        node = NEXT(node);
    }
    UNLOCK(l);
    return node;
}

/* node n steps after the head (0 = head), NULL if empty */
/* 0x56e2e0 */
int *elist_get_nth(int *list, int n)
{
    int *l = list;
    int *r;
    LOCK(l);
    r = L_HEAD(l);
    if (r != NULL && (unsigned int)n > 0)
        r = (int *)elist_node_advance(r, n - 1);
    UNLOCK(l);
    return r;
}

/* sorted list: node whose key equals key, NULL otherwise */
/* 0x56e340 */
int *elist_find_by_key(int *list, unsigned int key)
{
    int *l = list;
    int *node;
    LOCK(l);
    node = L_HEAD(l);
    while (node != NULL) {
        if (((elist_key_fn)L_KEYFN(l))(node, L_USER(l)) >= key)
            break;
        node = NEXT(node);
    }
    if (node != NULL && ((elist_key_fn)L_KEYFN(l))(node, L_USER(l)) != key)
        node = NULL;
    UNLOCK(l);
    return node;
}

/* finds the first node with pred(node, key) != 0 (key in EBX; pred NULL = head) and unlinks it */
/* 0x56e3a0 */
int *elist_remove_first_match(int *list, void *pred, void *key)
{
    int *node;
    LOCK(list);
    node = L_HEAD(list);
    while (node != NULL) {
        if (pred == 0)
            break;
        if (((elist_pred_fn)pred)(node, key) != 0)
            break;
        node = NEXT(node);
    }
    if (node != NULL && elist_unlink_node(list, node) == 0)
        node = NULL;
    UNLOCK(list);
    return node;
}

/* unlinks and returns the n-th node (0 = head) */
/* 0x56e410 */
int *elist_remove_nth(int *list, int n)
{
    int *node;
    LOCK(list);
    node = L_HEAD(list);
    if (node != NULL) {
        if ((unsigned int)n > 0)
            node = (int *)elist_node_advance(node, n - 1);
        if (node != NULL && elist_unlink_node(list, node) == 0)
            node = NULL;
    }
    UNLOCK(list);
    return node;
}

/* unlinks and returns the node n steps after start (n in EBX) */
/* 0x56e480 */
int *elist_remove_after(int *list, int *start, int n)
{
    int *node;
    LOCK(list);
    node = (int *)elist_node_advance(start, n);
    if (node != NULL && elist_unlink_node(list, node) == 0)
        node = NULL;
    UNLOCK(list);
    return node;
}

/* sorted list: unlinks and returns the node whose key equals key */
/* 0x56e4d0 */
int *elist_remove_by_key(int *list, unsigned int key)
{
    int *node;
    LOCK(list);
    node = L_HEAD(list);
    while (node != NULL) {
        if (((elist_key_fn)L_KEYFN(list))(node, L_USER(list)) >= key)
            break;
        node = NEXT(node);
    }
    if (node != NULL) {
        if (((elist_key_fn)L_KEYFN(list))(node, L_USER(list)) != key || elist_unlink_node(list, node) == 0)
            node = NULL;
    }
    UNLOCK(list);
    return node;
}

/* calls fn(node, ctx) (ctx in EBX) on every node until it returns 0 (then bit0 of the flags stops the walk).
   Returns the number of nodes visited if stopped by fn, -1 if the walk completed. The saved bit0 is restored. */
/* 0x56e540 */
int elist_foreach_nolock(int *list, void *fn, void *ctx)
{
    int *l = list;
    int saved;
    int count = 0;
    int *node;
    LOCK(l);
    saved = L_FLAGS(l) & 1;
    L_FLAGB(l) &= 0xfe;
    UNLOCK(l);
    node = L_HEAD(l);
    while (node != NULL) {
        if (L_FLAGB(l) & 1)
            break;
        if (((elist_pred_fn)fn)(node, ctx) == 0)
            L_FLAGB(l) |= 1;
        count++;
        node = NEXT(node);
    }
    LOCK(l);
    if ((L_FLAGB(l) & 1) == 0)
        count = -1;
    L_FLAGS(l) = L_FLAGS(l) | saved;
    UNLOCK(l);
    return count;
}

/* 0x56e5e0 */
int elist_foreach(int *list, void *fn, void *ctx)
{
    int *l = list;
    int r;
    LOCK(l);
    r = elist_foreach_nolock(list, fn, ctx);
    UNLOCK(l);
    return r;
}

/* enters the list's critical section; returns 0 */
/* 0x56e610 */
int elist_lock(int *list)
{
    LOCK(list);
    return 0;
}

/* leaves the critical section (EDX is clobbered by the original: dummy 2nd parameter) */
/* 0x56e630 */
void elist_unlock(int *list, int unused)
{
    (void)unused;
    UNLOCK(list);
}
