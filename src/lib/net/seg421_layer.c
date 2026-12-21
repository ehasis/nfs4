/* seg421: platform library: protocol layer stack of a network object. obj+0x34 = elist of layer nodes
   {next, send_fn, recv_fn, user}; handlers are chained: send goes down (highest index first), receive goes up
   (index 0 first). The "stack" argument is the layer elist itself, stack[7] = index of the handler being run.
   obj+0x8 -> table whose +8 is the final transmit function (obj, buf, len|flags); obj+0x24 = final receive
   callback (obj, data, len); obj+0x28 = "can send" flag. iov entries are 12 bytes {flags, len, ptr}. */
#include "nfs4.h"
#include <malloc.h>

/* the game's bcopy(src, dst, n) (watcall, overlap-safe, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

typedef int (*layer_tx_fn)(NetConn *obj, void *buf, int len);
typedef int (*layer_rx_cb)(NetConn *obj, char *data, int len);
typedef int (*layer_send_h)(NetConn *obj, void *user, int n, unsigned int *iov, int *stack);
typedef int (*layer_recv_h)(NetConn *obj, void *user, int a, int *b, int *stack);

/* the provider table is in the data block, by its block address (netconn_open, VTW): word +8 by PSLOT_DATA (R09b
   review; ((void **)provider)[2] took the x86-64 stride, past the word) */
#define OBJ_TX_FN(o)     (*(layer_tx_fn *)PSLOT_DATA((char *)(o)->provider + 8))
#define OBJ_RX_CB(o)     ((o)->dispatch_cb)
#define OBJ_CANSEND(o)   ((o)->active)
#define OBJ_LAYERS(o)    ((o)->layer_stack)
#define LAYER_CUR(s)     (((int *)(s))[7])
/* pointer slots, by PSLOT (spec R09b): layer node {next, send_fn, recv_fn, user} (LayerNode, 0x10 bytes) and the iov
   entry {flags, len, ptr} (NetIov, 0xc bytes; entry i starts at word IOV_W(i)) */
#define LNODE_SEND(n)    (*(layer_send_h *)PSLOT(LayerNode, n, 0x4))
#define LNODE_RECV(n)    (*(layer_recv_h *)PSLOT(LayerNode, n, 0x8))
#define LNODE_USER(n)    (*(void **)PSLOT(LayerNode, n, 0xc))
#define IOV_W(i)         ((i) * (PSIZE(NetIov) / 4))
#define IOV_PTR(v, i)    (*(unsigned char **)PSLOT(NetIov, &(v)[IOV_W(i)], 0x8))

/* flattens the n iov entries into one buffer (stack buffer if it fits; NULL otherwise, as in the original,
   which then copies to address 0) and calls obj->tx(obj, buf, total | flags); returns its result */
/* 0x56f680 */
int layer_dispatch_gathered(NetConn *obj, int n, unsigned int *iov)
{
    unsigned int flags = 0;
    unsigned int total = 0;
    unsigned char *buf;
    int i;

    if (n > 1) {
        unsigned int size;
        unsigned char *p;
        for (i = 0; i < n; i++) {
            total += iov[IOV_W(i) + 1];
            flags |= iov[IOV_W(i)];
        }
        size = (total + 3) & ~3u;
        if (size < (unsigned int)nfs4_stackavail())
            buf = (unsigned char *)alloca(size);
        else
            buf = NULL;
        p = buf;
        for (i = 0; i < n; i++) {
            bcopy(IOV_PTR(iov, i), p, iov[IOV_W(i) + 1]);
            p += iov[IOV_W(i) + 1];
        }
    } else {
        total = iov[1];
        flags = iov[0];
        buf = IOV_PTR(iov, 0);
    }
    return OBJ_TX_FN(obj)(obj, buf, (int)(total | flags));
}

/* idx == -1: transmit; else run send_fn of layer idx (stack[7] = idx) with its user value */
/* 0x56f760 */
int layer_send_down(NetConn *obj, int idx, int n, unsigned int *iov, int *stack)
{
    int *node;
    if (idx == -1)
        return layer_dispatch_gathered(obj, n, iov);
    LAYER_CUR(stack) = idx;
    node = elist_get_nth(stack, idx);
    if (node == NULL)
        return 0;
    return LNODE_SEND(node)(obj, LNODE_USER(node), n, iov, stack);
}

/* idx == layer count: final receive callback with (data = b[2], len = b[1]); else recv_fn of layer idx */
/* 0x56f7c0 */
int layer_recv_up(NetConn *obj, int idx, int a, int *b, int *stack)
{
    int *node;
    if (idx == elist_count(stack))
        return ((layer_rx_cb)OBJ_RX_CB(obj))(obj, *(char **)PSLOT(NetIov, b, 0x8), b[1]);
    LAYER_CUR(stack) = idx;
    node = elist_get_nth(stack, idx);
    if (node == NULL)
        return 0;
    return LNODE_RECV(node)(obj, LNODE_USER(node), a, b, stack);
}

/* copies the iov (with room for one extra entry per layer) to a stack buffer and sends from the top layer */
/* 0x56f830 */
int layer_send_copy(NetConn *obj, int n, unsigned int *iov, int *stack)
{
    int count = elist_count(stack);
    unsigned int size = ((unsigned int)(n + count) * PSIZE(NetIov) + 3) & ~3u;
    unsigned char *buf;
    if (size < (unsigned int)nfs4_stackavail())
        buf = (unsigned char *)alloca(size);
    else
        buf = NULL;
    bcopy(iov, buf, n * PSIZE(NetIov));
    return layer_send_down(obj, count - 1, n, (unsigned int *)buf, stack);
}

/* 0x56f8b0 */
int layer_recv_first(NetConn *obj, int a, int *b, int *stack)
{
    return layer_recv_up(obj, 0, a, b, stack);
}

/* allocates the layer list (0x20 bytes, "LAYER") at obj+0x34 and initialises it; returns 1/0 */
/* 0x56f8c0 */
int layer_stack_create(NetConn *obj)
{
    OBJ_LAYERS(obj) = mem_alloc("LAYER", 0x20, g_heap_default_flags);   /* an elist (0x1c, its pointers in the side table, D34) + the current layer */
    if (OBJ_LAYERS(obj) == 0)
        return 0;
    elist_init((int *)OBJ_LAYERS(obj), 0, 0);
    return 1;
}

/* 0x56f900 */
void layer_stack_destroy(NetConn *obj)
{
    if (OBJ_LAYERS(obj) != 0) {
        elist_destroy_lock((int *)OBJ_LAYERS(obj));
        mem_free(OBJ_LAYERS(obj));
        OBJ_LAYERS(obj) = 0;
    }
}

/* data arrived for obj: through the layers if any (struct b = {0, len, data}), else the final callback */
/* 0x56f930 */
int layer_notify_recv(NetConn *obj, char *data, int len)
{
    int b[PSIZE(NetIov) / 4];
    if (OBJ_LAYERS(obj) != 0) {
        b[0] = 0;
        b[1] = len;
        *(char **)PSLOT(NetIov, b, 0x8) = data;          /* pointer slot of the {flags, len, ptr} entry */
        return layer_recv_first(obj, 1, b, (int *)OBJ_LAYERS(obj));
    }
    return ((layer_rx_cb)OBJ_RX_CB(obj))(obj, data, len);
}

/* pushes a new layer node {next, send_fn, recv_fn, user} at the front (creating the list if needed); 1 = ok */
/* 0x56f970 */
int layer_add_handler(NetConn *obj, void *send_fn, void *recv_fn, void *user)
{
    int ok = 1;
    int *node;
    if (OBJ_LAYERS(obj) == 0) {
        ok = layer_stack_create(obj);
        if (ok == 0)
            return 0;
    }
    node = (int *)mem_alloc("LAYER", PSIZE(LayerNode), g_heap_default_flags);
    LNODE_SEND(node) = (layer_send_h)send_fn;
    LNODE_USER(node) = user;
    LNODE_RECV(node) = (layer_recv_h)recv_fn;
    elist_push_front((int *)OBJ_LAYERS(obj), node);
    return ok;
}

/* sends the iov through all layers (or straight out when there are none); 0 if obj missing or cannot send */
/* 0x56f9f0 */
int layer_send(NetConn *obj, int n, unsigned int *iov)
{
    if (obj == 0 || OBJ_CANSEND(obj) == 0)
        return 0;
    if (OBJ_LAYERS(obj) == 0)
        return layer_dispatch_gathered(obj, n, iov);
    return layer_send_copy(obj, n, iov, (int *)OBJ_LAYERS(obj));
}

/* continue to the next lower layer */
/* 0x56fa20 */
int layer_send_next(NetConn *obj, int n, unsigned int *iov, int *stack)
{
    return layer_send_down(obj, LAYER_CUR(stack) - 1, n, iov, stack);
}

/* continue to the next upper layer */
/* 0x56fa40 */
int layer_recv_next(NetConn *obj, int a, int *b, int *stack)
{
    return layer_recv_up(obj, LAYER_CUR(stack) + 1, a, b, stack);
}
