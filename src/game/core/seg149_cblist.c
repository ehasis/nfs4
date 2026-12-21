/* seg149: callback list (cblist_*): sorted array of {priority, fn, arg} entries, called every frame. */
#include "nfs4.h"


typedef void (*cb_fn)(void *);

/* list layout: [0]=capacity, [1]=count, entries at +8, stride 16: {key, fn, arg, pad} (CbEntry, ptr64.tsv: on x86-64
   the step is PSIZE(CbEntry) and fn/arg live in the block of the entry; spec R09b) */
#define ENTRY(l, i) ((int *)((char *)(l) + 8 + (i) * PSIZE(CbEntry)))
/* pointer slots of an entry: +4 fn, +8 arg */
#define EFN(l, i)   (*(void **)PSLOT(CbEntry, ENTRY(l, i), 0x4))
#define EARG(l, i)  (*(void **)PSLOT(CbEntry, ENTRY(l, i), 0x8))

/* nonzero when this object must skip the update this frame (updates spread over 32/n frames) */
/* 0x5191e0 */
int cblist_skip_this_frame(int n, int id)
{
    int v = g_frame_tick / 2;
    v += id;
    return (v % (32 / n)) != 0;
}

/* allocate a list for 'capacity' entries (+1 spare slot); the tag argument is ignored by the original */
/* 0x519240 */
int *cblist_create(char *tag, int capacity)
{
    int *list;
    int i;

    list = (int *)mem_alloc((&g_cb_tag), capacity * PSIZE(CbEntry) + (8 + PSIZE(CbEntry)), 0);   /* + 0x18 on i686 */
    list[0] = capacity;
    list[1] = 0;
    for (i = 0; i < list[0]; i++) {
        ENTRY(list, i)[0] = 0x7ffe;
        EFN(list, i) = 0;
    }
    (void)tag;
    return list;
}

/* 0x5192d0 */
void cblist_destroy(int *list)
{
    if (list != NULL)
        mem_free(list);
}

/* insert {priority, fn, arg} keeping ascending priority order (after equal keys) */
/* 0x519300 */
void cblist_insert(int *list, void *fn, void *arg, int priority)
{
    int pos = 0;
    int i, j;

    list[1]++;
    for (i = 0; i < list[1]; i++) {
        pos = i;
        if (priority < ENTRY(list, i)[0]) {
            for (j = list[1] - 1; j > i; j--)
                memcpy(ENTRY(list, j), ENTRY(list, j - 1), PSIZE(CbEntry));
            break;
        }
    }
    ENTRY(list, pos)[0] = priority;
    EFN(list, pos) = fn;
    EARG(list, pos) = arg;
}

/* remove the entry with matching fn/arg. Original bug: if none matches, the last entry is dropped. */
/* 0x5193e0 */
void cblist_remove(int *list, void *fn, void *arg)
{
    int i, j;

    if (list == NULL)
        return;
    if (list[1] == 0)
        return;
    for (i = 0; i < list[1]; i++) {
        if (EFN(list, i) == fn && EARG(list, i) == arg) {
            for (j = i; j < list[1] - 1; j++)
                memcpy(ENTRY(list, j), ENTRY(list, j + 1), PSIZE(CbEntry));
            break;
        }
    }
    ENTRY(list, list[1])[0] = 0x7ffe;
    list[1]--;
}

/* 0x5194f0 */
void cblist_call_all(int *list)
{
    int i;

    for (i = 0; i < list[1]; i++) {
        if (EFN(list, i) != 0)
            ((cb_fn)EFN(list, i))(EARG(list, i));
    }
}
