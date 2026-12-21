/* seg023: BIGF archive builder (bigf_*): doubly linked node lists of named blobs, serialized to/from BIGF images. */
#include "nfs4.h"
#include <string.h>

/* node layout: name[0x20] size+0x20 data+0x24 next+0x28 prev+0x2c; list: magic, head, tail */
/* pointer slots (spec R09a/R09b): the node's data, next and prev (BigfNode), the list's head and tail (BigfList), both
   in symbols/types/ptr64.tsv, by PSLOT */
#define NDATA(n) (*(void **)PSLOT(BigfNode, n, 0x24))
#define NEXT(n) (*(char **)PSLOT(BigfNode, n, 0x28))
#define PREV(n) (*(char **)PSLOT(BigfNode, n, 0x2c))
#define LHEAD(l) (*(char **)PSLOT(BigfList, l, 0x4))
#define LTAIL(l) (*(char **)PSLOT(BigfList, l, 0x8))
#define BIGF_MAGIC 0x42494746


/* reverses the 4 bytes of *p in place */
/* 0x4317d0 */
void bigf_swap32(unsigned int *p)
{
    unsigned int tmp;
    int i;

    for (i = 0; i < 4; i++)
        *((unsigned char *)&tmp + (3 - i)) = *((unsigned char *)p + i);
    *p = tmp;
}

/* zeroed 0x30-byte node */
/* 0x431820 */
void *bigf_alloc_node(void)
{
    void *dst = mem_alloc((&DAT_0059284d), PSIZE(BigfNode), 0x10);
    memset(dst, 0, PSIZE(BigfNode));
    return dst;
}

/* clears name/size, frees data then the node */
/* 0x431860 */
void bigf_free_node(char *node)
{
    *node = '\0';
    *(int *)(node + 0x20) = 0;
    if (NDATA(node) != 0) {
        mem_free(NDATA(node));
        NDATA(node) = 0;
    }
    mem_free(node);
}

/* 0x4318b0 */
int bigf_is_last_node(char *node)
{
    if (NEXT(node) == 0)
        return 1;
    return 0;
}

/* walks next from node (exclusive), returns the first with stricmp(name) == 0 */
/* 0x4318e0 */
char *bigf_find_node_by_name(char *name, char *node)
{
    do {
        node = NEXT(node);
        if (node == NULL)
            return NULL;
    } while (nfs4_stricmp(name, node) != 0);
    return node;
}

/* 0x431920 */
char *bigf_find_last_node(char *node)
{
    char *cur;

    do {
        cur = node;
        node = NEXT(cur);
    } while (NEXT(cur) != 0);
    return cur;
}

/* unlinks and frees the node called name (after head); 1 on success */
/* 0x431950 */
int bigf_unlink_named_node(char *name, char *head)
{
    char *node;
    char *prev;

    if (bigf_is_last_node(head) == 0) {
        prev = bigf_find_node_before_name(name, head);
        if (NEXT(prev) != 0) {
            node = NEXT(prev);
            NEXT(prev) = NEXT(node);
            if (NEXT(prev) != 0)
                PREV(NEXT(prev)) = prev;
            bigf_free_node(node);
            return 1;
        }
    }
    return 0;
}

/* the node whose next is called name, or the last node if none */
/* 0x4319c0 */
char *bigf_find_node_before_name(char *name, char *node)
{
    for (;;) {
        if (NEXT(node) == 0)
            return node;
        if (nfs4_stricmp(name, NEXT(node)) == 0)
            break;
        node = NEXT(node);
    }
    return node;
}

/* new node (name copied, no length check) linked after `after` */
/* 0x431a10 */
char *bigf_insert_node_after(char *name, unsigned int size, void *data, char *after)
{
    char *node = bigf_alloc_node();

    if (node == NULL)
        return NULL;
    strcpy(node, name);
    *(unsigned int *)(node + 0x20) = size;
    NDATA(node) = data;
    if (NEXT(after) != 0)
        PREV(NEXT(after)) = node;
    NEXT(node) = NEXT(after);
    PREV(node) = after;
    NEXT(after) = node;
    return node;
}

/* 0x431ab0 */
void *bigf_alloc_head_node(void)
{
    void *p = bigf_alloc_node();

    if (p == NULL)
        return NULL;
    return p;
}

/* frees head and every node after it */
/* 0x431ae0 */
void bigf_free_node_chain(char *head)
{
    char *next = NEXT(head);
    char *n;

    bigf_free_node(head);
    while (next != NULL) {
        n = NEXT(next);
        bigf_free_node(next);
        next = n;
    }
}

/* nodes after the head sentinel */
/* 0x431b20 */
int bigf_count_entries(void *list)
{
    char *node = NEXT(LHEAD(list));
    int n = 0;

    for (; node != 0; node = NEXT(node))
        n++;
    return n;
}

/* 0x431b60 */
int bigf_remove_entry(void *list, char *name)
{
    int r = bigf_unlink_named_node(name, LHEAD(list));

    if (r == 0)
        return 0;
    LTAIL(list) = bigf_find_last_node(LHEAD(list));
    return r;
}

/* 0x431bb0 */
char *bigf_find_entry(void *list, char *name)
{
    return bigf_find_node_by_name(name, LHEAD(list));
}

/* copies data into a new heap block and appends a node at the tail; 0 on failure */
/* 0x431bd0 */
int bigf_add_entry_copy(void *list, char *name, unsigned int size, void *data)
{
    void *copy = mem_alloc((&g_tag_data), size, 0x10);
    char *node;

    if (copy == NULL)
        return 0;
    memcpy(copy, data, size);
    node = bigf_insert_node_after(name, size, copy, LTAIL(list));
    if (node == NULL)
        return 0;
    LTAIL(list) = node;
    return 1;
}

/* 12-byte list header: magic, head, tail */
/* 0x431c60 */
unsigned int *bigf_create_list(void)
{
    unsigned int *p = mem_alloc((&DAT_0059284f), PSIZE(BigfList), 0x10);
    void *head;

    if (p == NULL)
        return NULL;
    *p = BIGF_MAGIC;
    LHEAD(p) = 0;
    LTAIL(p) = 0;
    head = bigf_alloc_head_node();
    if (head == NULL) {
        mem_free(p);
        return NULL;
    }
    LHEAD(p) = head;
    LTAIL(p) = LHEAD(p);
    return p;
}

/* 0x431cf0 */
void bigf_destroy_list(unsigned int *list)
{
    if (list != NULL) {
        if (LHEAD(list) != 0) {
            bigf_free_node_chain(LHEAD(list));
            LHEAD(list) = 0;
            *list = 0;
            LTAIL(list) = 0;
        }
        mem_free(list);
    }
}

/* 0x10 + sum(strlen(name) + 1 + 8); 0 if the magic is wrong */
/* 0x431d40 */
int bigf_calc_dir_size(int *list)
{
    int size;
    char *node;

    if (*list != BIGF_MAGIC)
        return 0;
    size = 0x10;
    node = LHEAD(list);
    while (node = NEXT(node), node != NULL)
        size += strlen(node) + 1 + 8;
    return size;
}

/* sum of node sizes; 0 if any entry has size 0 */
/* 0x431da0 */
int bigf_calc_data_size(void *list)
{
    int total = 0;
    char *node = LHEAD(list);

    for (;;) {
        node = NEXT(node);
        if (node == 0)
            return total;
        if (*(int *)(node + 0x20) == 0)
            break;
        total += *(int *)(node + 0x20);
    }
    return 0;
}

/* writes the BIGF image (big-endian header, directory of offset/size/name, then data) into buf */
/* 0x431df0 */
int bigf_serialize(unsigned int *buf, int *list, unsigned int size)
{
    char *node;
    int count, data_size;
    unsigned int dir_size, tmp, nent;
    char *dir;
    char *data;

    count = bigf_count_entries(list);
    dir_size = bigf_calc_dir_size(list);
    data_size = bigf_calc_data_size(list);
    if (count < 1)
        return 0;
    if (dir_size < 0x10)
        return 0;
    if (size < dir_size + data_size)
        return 0;
    memset(buf, 0, size);
    dir = (char *)(buf + 4);
    data = (char *)buf + dir_size;
    nent = 0;
    for (node = NEXT(LHEAD(list)); node != NULL; node = NEXT(node)) {
        tmp = data - (char *)buf;
        bigf_swap32(&tmp);
        *(unsigned int *)dir = tmp;
        tmp = *(unsigned int *)(node + 0x20);
        bigf_swap32(&tmp);
        *(unsigned int *)(dir + 4) = tmp;
        strcpy(dir + 8, node);
        memcpy(data, NDATA(node), *(unsigned int *)(node + 0x20));
        nent++;
        data += *(int *)(node + 0x20);
        dir += strlen(node) + 1 + 8;
    }
    tmp = BIGF_MAGIC;
    bigf_swap32(&tmp);
    buf[0] = tmp;
    tmp = size;
    bigf_swap32(&tmp);
    buf[1] = tmp;
    tmp = nent;
    bigf_swap32(&tmp);
    buf[2] = tmp;
    tmp = dir_size;
    bigf_swap32(&tmp);
    buf[3] = tmp;
    return 1;
}

/* allocates and serializes the list; returns the image, size in *out_size */
/* 0x432070 */
unsigned int *bigf_build_image(int *list, unsigned int *out_size)
{
    int dir, data;
    unsigned int size;
    unsigned int *buf;

    *out_size = 0;
    bigf_count_entries(list);
    dir = bigf_calc_dir_size(list);
    data = bigf_calc_data_size(list);
    size = dir + data;
    buf = mem_alloc((&g_tag_image), size, 0x10);
    if (buf != NULL) {
        if (bigf_serialize(buf, list, size) != 0) {
            *out_size = size;
            return buf;
        }
        mem_free(buf);
    }
    return NULL;
}

/* adds a copy of every entry of an image to the list; 0 on failure */
/* 0x432100 */
int bigf_import_entries(void *list, int *image)
{
    unsigned int hdr[3];       /* [0] swapped first dword (unused), [1] offset, [2] size */
    unsigned int name[8];
    unsigned int count;
    int i;

    hdr[0] = *(unsigned int *)image;
    bigf_swap32(&hdr[0]);
    count = archive_get_entry_count((unsigned int *)image);
    for (i = 0; ; i++) {
        if ((int)count <= i)
            return 1;
        archive_copy_entry_name(image, i, (char *)name);
        archive_find_entry_wrap((unsigned int *)image, name, i, &hdr[1], &hdr[2]);
        if (hdr[2] != 0) {
            if (bigf_add_entry_copy(list, (char *)name, hdr[2], (char *)image + hdr[1]) == 0)
                return 0;
        }
    }
}

/* new list filled from an image; NULL (list destroyed) on failure */
/* 0x4321c0 */
unsigned int *bigf_load_from_image(int *image)
{
    unsigned int first;
    unsigned int *list;

    first = *(unsigned int *)image;
    bigf_swap32(&first);
    list = bigf_create_list();
    if (list != NULL) {
        if (bigf_import_entries(list, image) != 0)
            return list;
        bigf_destroy_list(list);
    }
    return NULL;
}
