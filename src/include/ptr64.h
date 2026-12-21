/* ptr64.h: the places with a pointer in objects of fixed layout (spec R09b, D15/D16/D28). Included by re.h; the
   constants come from nfs4_types.h (tools/merge_types.py, from the TSV of symbols/types, ptr64.tsv included).

   Every object keeps its i686 body, offsets included, with a 4-byte marker where a pointer was; the pointers of a type
   T live in its block, 8 bytes each in the order of their offsets, at the distance D_T from the start of the object,
   the same for a T on its own and for a T embedded in another struct (D28). An object that lies in the data block (the
   copters and props of its pools, the tables of the block) has its pointers in the mirror of the block instead
   (D21/D31): PSLOT, PSLOTN and PFIELD look where the object is at run time (nfs4_pslot, src/data/nfs4_data_ptr.c).
   Until spec A07 each macro had a second form, the plain i686 access (the i686 build: the tag i686-final).

     PSLOT(T, p, off)      the place of the pointer that in the original is at p + off (off: the literal of the i686
                           offset, lowercase hex, one token: 0x474); read and written as *(X **)PSLOT(...). A T that
                           embeds another struct with pointers names the slots of the sub-objects too, by their offset
                           in T. An off that is not a pointer slot of T does not compile (no P64_<T>_<off>)
     PSLOTN(T, p, off, i)  element i of an array of pointers that starts at off
     PFIELD(T, p, field)   the pointer field of a T by its name: p->field, but for a type embedded in another
                           struct, whose pointers are not C members
     PSIZE(T)              the size of a T object, its pointers included (P32S_<T>: the i686 one)
     PSLOT_SIDE(side, base, off)  a pointer in a buffer with the layout of a file (D17): the 8-byte entry off / 4 of the
                           side table side, allocated with the buffer
     PSLOT_DATA(p)         a pointer word of the data block by its block address p (an access past a name,
                           (char *)&name + off): its place in the mirror nfs4_data_ptr (D21/D31, tools/data_ptr64.py)
     NFS4_BLK(name)        the block address of a name of the data, for an access past it to data that is not a
                           pointer: the name of a pointer word reads the mirror, and this gives the block address of its
                           marker
     DFIELD(T, f)          a pointer member of a C struct laid over the data block (the i686 layout of a table of
                           the block, ((Rec *)&name)[i]): a 4-byte marker
     DPTR(T, lv)           that member, read and written in its place in the mirror: DPTR(void *, tbl[i].buf)
     DATA_CLEARED(p, n)    after a memset / memclear of n bytes of the block at p: the pointers of those words in the
                           mirror are cleared too
     DATA_MOVED(d, s, n)   after a memcpy / bcopy of n bytes of the block from s to d: the pointers of those words are
                           moved in the mirror too
     PCOPY(T, d, s)        a whole T copied: the body and each pointer, wherever the two objects lie (in the data
                           block or not)
     PCLEARED(T, p)        after a memset / memclear of a whole T at p (with its i686 size, which stays): its pointers
                           are cleared too
     PSLOT_RT(T, p, off)   PSLOT with an i686 offset known only at run time (a field table of a file): looked up in the
                           slot list of T (an offset that is not a pointer of T gives p + off)
     ELINK(n)              the link (next) of a node of a generic list (seg411 elist; the word at +0 of the node in the
                           original), read and written: its place in a side table by the node's address (D34)
     ELIST_SLOT(l, i)      the pointer i of a list header (2 head, 3 tail, 4 key fn, 5 user, 6 critical section; the
                           word i of the 0x1c-byte header in the original): its place in a side table (D34)
     PSLOT_BUF(base, addr) the pointer that the game writes at addr (its i686 address) inside a buffer with the layout
                           of a file that starts at base (track blob, engine tables, sound banks, models): its place in
                           the side vector of that buffer (D36), which mem_free drops
     BUF_COPY(dst, src)    after a whole buffer was copied from src to dst (the bank relocation): the side vector of
                           dst becomes a copy of the one of src
     PCLEARED_RANGE(T, p, from, n)  after a memset / memclear of n bytes of a T at p + from (i686 offsets): the
                           pointers of T in that range are cleared too
     PVAR(T)               the type of a local T of a type embedded in others (TrackPos tp -> PVAR(TrackPos) tp): a
                           union with the same fields and the room of PSIZE(T), whose block lies past the body; pass it
                           on as (T *)&tp */
#ifndef PTR64_H
#define PTR64_H

#include <stddef.h>                    /* ptrdiff_t (spec R10a T09: on Linux no header before it brings it) */

void *nfs4_data_pslot(void *p);             /* src/data/nfs4_data_ptr.c */
void *nfs4_data_blk(void *p);
/* PSLOT_DATA takes the block address of the word: a pointer to 8-byte things there means that the address came from
   pointer arithmetic with the x86-64 stride (char **p; p + k), which misses the block word (R09b T10) */
#define PSLOT_DATA(p)           nfs4_data_pslot((void *)((p) + 0 * sizeof(char[sizeof(*(p)) == 8 ? -1 : 1])))
#define NFS4_BLK(name)          nfs4_data_blk((void *)&(name))
#define DFIELD(T, f)            unsigned int f
#define DPTR(T, lv)             (*(T *)nfs4_data_pslot((void *)&(lv)))
void nfs4_data_cleared(void *p, unsigned int n);
void nfs4_data_moved(void *d, const void *s, unsigned int n);
#define DATA_CLEARED(p, n)      nfs4_data_cleared((void *)(p), (n))
#define DATA_MOVED(d, s, n)     nfs4_data_moved((void *)(d), (const void *)(s), (n))
void nfs4_pcopy(void *d, const void *s, unsigned int n, const unsigned int *slots);
#define PCOPY(T, d, s)          nfs4_pcopy((void *)(d), (const void *)(s), P32S_##T, P64O_##T)
void nfs4_pcleared(void *p, const unsigned int *slots);
#define PCLEARED(T, p)          nfs4_pcleared((void *)(p), P64O_##T)
void nfs4_pcleared_range(void *p, unsigned int from, unsigned int n, const unsigned int *slots);
#define PCLEARED_RANGE(T, p, from, n) nfs4_pcleared_range((void *)(p), (from), (n), P64O_##T)
#define PVAR(T)                 T##_v
#define PSLOT(T, p, off)        nfs4_pslot((void *)(p), (off), P64_##T##_##off)
#define PSLOTN(T, p, off, i)    nfs4_pslot((void *)(p), (off) + (i) * 4, P64_##T##_##off + (i) * 8)
void *nfs4_pslot_rt(void *p, unsigned int off, const unsigned int *slots);
#define PSLOT_RT(T, p, off)     nfs4_pslot_rt((void *)(p), (off), P64O_##T)
void **nfs4_elink(const void *node);
void **nfs4_elist_side(const void *list);
#define ELINK(n)                (*(void **)nfs4_elink((const void *)(n)))
#define ELIST_SLOT(l, i)        (*(void **)(nfs4_elist_side((const void *)(l)) + ((i) - 2)))
void **nfs4_buf_slot(const void *base, ptrdiff_t off);
void nfs4_buf_drop(const void *base);
void nfs4_buf_drop_range(const void *lo, const void *hi);
void nfs4_buf_copy(const void *dst, const void *src);
#define PSLOT_BUF(base, addr)   ((void *)nfs4_buf_slot((const void *)(base), (char *)(addr) - (char *)(base)))
#define BUF_COPY(dst, src)      nfs4_buf_copy((const void *)(dst), (const void *)(src))
#define PSLOT_SIDE(side, base, off) ((void *)((void **)(side) + (off) / 4))
#define PFIELD(T, p, field)     P64F_##T##_##field(p)
#define PSIZE(T)                P64S_##T

#endif
