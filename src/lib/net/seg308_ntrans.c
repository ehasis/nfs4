/* seg308: ntrans, the network transport layer: provider registry (vtables at 0x9ec2fc / entries at 0x9ec31c),
   open/close of transport sessions and the thin vtable forwarders used by the session layer. */
#include "nfs4.h"

/* ---- globals (unnamed in nfs4_globals.h) ---- */
#define NT_LIST      ((int *)&g_ntrans_session_list)       /* list of open sessions */
/* the provider tables (spec R09a, D8): int[8] words that hold pointers (notes/nfs4/ptr64/pending/seg308.tsv) */
#define NT_VTBL(i)   (((void ***)&g_ntrans_providers)[i])   /* provider vtable */
#define NT_ENT(i)    (((char **)&g_nt_ent)[i])              /* provider entry: +0 name, +4 address (16 bytes) */

/* session object: +4 kept across open, +8 provider vtable, +0xc provider entry, +0x10 handle, +0x14 arg, +0x18 user
   (pointer fields). The session is the transport session of the data block (seg126 NET_SESS, 0x823d48, 0xb4 bytes),
   the vtables and the provider entries are tables of the block (seg311 tcp_register_provider): their pointer words
   are read at their place in the mirror (PSLOT_DATA, spec R09b) */
#define S_WORD(s, o) (*(void **)PSLOT_DATA((char *)(s) + (o)))
#define S_VT(s)      (*(void ***)PSLOT_DATA((char *)(s) + 8))
#define S_PE(s)      (*(void ***)PSLOT_DATA((char *)(s) + 0xc))
#define S_H(s)       S_WORD(s, 0x10)
#define S_ARG(s)     S_WORD(s, 0x14)
#define S_USER(s)    S_WORD(s, 0x18)
/* word off of a provider vtable or entry (a function, or the entry's name at +0) */
#define VTW(vt, off) (*(void **)PSLOT_DATA((char *)(vt) + (off)))

typedef int (*fn_s_i)(void *);
typedef int (*fn_s_ii)(void *, int);
typedef int (*fn_s_iii)(void *, int, int);
typedef int (*fn_s_ip)(void *, void *);
typedef int (*fn_s_ipi)(void *, void *, int);
typedef int (*fn_s_ipp)(void *, void *, void *);
typedef int (*fn_s_ippp)(void *, void *, void *, void *);
typedef int (*fn_s_ipip)(void *, void *, int, void *);

/* ntrans_addr_equal: compare two 16-byte transport addresses (dword, word, word, 8 bytes) */
/* 0x556ea0 */
int ntrans_addr_equal(int *a, int *b)
{
    unsigned char *pa = (unsigned char *)a, *pb = (unsigned char *)b;
    int i;
    if (*b != *a)
        return 0;
    if (*(unsigned short *)(pb + 4) != *(unsigned short *)(pa + 4))
        return 0;
    if (*(unsigned short *)(pb + 6) != *(unsigned short *)(pa + 6))
        return 0;
    for (i = 0; i < 8; i++)
        if (pa[8 + i] != pb[8 + i])
            return 0;
    return 1;
}

/* ntrans_close_all_sessions: exit handler, closes every open session and destroys the list */
/* 0x556f00 */
void ntrans_close_all_sessions(void)
{
    int *s;
    if (g_nt_init != 0) {
        while ((s = elist_get_nth(NT_LIST, 0)) != 0)
            ntrans_close_session(s);
        elist_destroy_lock(NT_LIST);
        g_nt_init = 0;
    }
}

/* ntrans_foreach_provider: call each provider's enumerate slot (+4), or for providers without one call cb with the
   provider entry address; stops when a call returns 0; returns the last result (1 if none) */
/* 0x556f40 */
int ntrans_foreach_provider(void *cb, int a, int b, unsigned int c)
{
    int res = 1, i;
    for (i = 0; i < g_ntrans_provider_count; i++) {
        void **vt;
        char *ent;
        if (res == 0)
            break;
        vt = NT_VTBL(i);
        if (VTW(vt, 0x4) != 0) {
            res = ((int (*)(void *, int, int, unsigned int))VTW(vt, 0x4))(cb, a, b, c);
        } else if (c <= 0x20) {
            ent = NT_ENT(i);
            res = ((int (*)(void *, char *, int))cb)(ent + 4, (char *)VTW(ent, 0x0), 0xfa);
        }
    }
    return res;
}

/* ntrans_open_session: (re)initialise a session object and let the first provider that matches `addr` (or has an
   open slot at vt+8) open it; on success the session is pushed on the session list */
/* 0x556fd0 */
int ntrans_open_session(void *sess, void *a, void *b, int *addr, int c, void *d, void *e)
{
    int result = 0, i, keep;
    if (g_nt_init == 0) {
        elist_init(NT_LIST, 0, 0);
        plat_register_exit_handler((void *)(uintptr_t)ntrans_close_all_sessions);
        if (g_nt_timeout == 0)
            g_nt_timeout = (g_timer_rate_hz + 9) / 10;
        g_nt_init = 1;
    }
    if (elist_index_of(NT_LIST, (int *)sess) != -1)
        ntrans_close_session(sess);
    keep = *(int *)((char *)sess + 4);
    memclear(sess, 0xb4); DATA_CLEARED(sess, 0xb4);
    *(int *)((char *)sess + 4) = keep;
    for (i = 0; i < g_ntrans_provider_count; i++) {
        void **vt;
        if (result != 0)
            break;
        S_PE(sess) = (void **)NT_ENT(i);
        S_VT(sess) = NT_VTBL(i);
        S_ARG(sess) = a;
        vt = S_VT(sess);
        if (VTW(vt, 0x4) == 0 && ntrans_addr_equal((int *)(NT_ENT(i) + 4), addr) == 0)
            continue;
        result = ((int (*)(void *, void *, int *, int, void *, void *))VTW(S_VT(sess), 0x8))(sess, b, addr, c, d, e);
    }
    if (result != 0)
        elist_push_front(NT_LIST, (int *)sess);
    return result;
}

/* ntrans_close_session: close a session through the provider (vt+0xc) and drop it from the list; 0 if not listed */
/* 0x557120 */
int ntrans_close_session(void *sess)
{
    int r;
    if (elist_index_of(NT_LIST, (int *)sess) == -1)
        return 0;
    r = ((fn_s_i)VTW(S_VT(sess), 0xc))(sess);   /* the original also loads EDX=sess, which the callee preserves */
    elist_remove(NT_LIST, (int *)sess);
    return r;
}

/* the ntrans_sess_vcall_XX / ntrans_prov_vcall_XX wrappers forward their register arguments to slot XX of the
   session's provider vtable (sess+8) or of the provider entry (sess+0xc, with the handle sess+0x10 as first arg) */
/* 0x557160 */
int ntrans_sess_vcall_10(void *sess, void *a, int b, void *c)
{
    return ((fn_s_ipip)VTW(S_VT(sess), 0x10))(sess, a, b, c);
}

/* 0x557170 */
int ntrans_sess_vcall_14(void *sess, void *a, void *b)
{
    return ((fn_s_ipp)VTW(S_VT(sess), 0x14))(sess, a, b);
}

/* 0x557180 */
int ntrans_sess_vcall_18(void *sess, void *a, void *b)
{
    return ((fn_s_ipp)VTW(S_VT(sess), 0x18))(sess, a, b);
}

/* 0x557190 */
int ntrans_sess_vcall_1c(void *sess, void *a, void *b, void *c)
{
    return ((fn_s_ippp)VTW(S_VT(sess), 0x1c))(sess, a, b, c);
}

/* 0x5571a0 */
int ntrans_sess_vcall_20(void *sess, void *a, int b)
{
    return ((fn_s_ipi)VTW(S_VT(sess), 0x20))(sess, a, b);
}

/* 0x5571b0 */
int ntrans_sess_vcall_24(void *sess, int a)
{
    return ((fn_s_ii)VTW(S_VT(sess), 0x24))(sess, a);
}

/* 0x5571c0 */
int ntrans_sess_vcall_28(void *sess)
{
    return ((fn_s_i)VTW(S_VT(sess), 0x28))(sess);
}

/* returns 1 (without calling) when the session is not on the list */
/* 0x5571d0 */
int ntrans_sess_vcall_2c_checked(void *sess)
{
    if (elist_index_of(NT_LIST, (int *)sess) == -1)
        return 1;
    return ((fn_s_i)VTW(S_VT(sess), 0x2c))(sess);
}

/* 0x557200 */
int ntrans_sess_vcall_30(void *sess, void *a, int b)
{
    return ((fn_s_ipi)VTW(S_VT(sess), 0x30))(sess, a, b);
}

/* 0x557210 */
int ntrans_sess_vcall_34(void *sess, void *a)
{
    return ((fn_s_ip)VTW(S_VT(sess), 0x34))(sess, a);
}

/* optional slots: 0 when the provider has no such function */
/* 0x557220 */
int ntrans_sess_vcall_3c_opt(void *sess, int a, int b)
{
    void *fn = VTW(S_VT(sess), 0x3c);
    if (fn == 0)
        return 0;
    return ((fn_s_iii)fn)(sess, a, b);
}

/* stores a into sess+0x18 (user callback), then calls slot 0x44 */
/* 0x557240 */
int ntrans_sess_vcall_44_opt(void *sess, void *a, int b)
{
    void **vt = S_VT(sess);
    S_USER(sess) = a;
    if (VTW(vt, 0x44) == 0)
        return 0;
    return ((fn_s_ipi)VTW(vt, 0x44))(sess, a, b);
}

/* 0x557260 */
int ntrans_sess_vcall_48_opt(void *sess, int a, int b)
{
    void *fn = VTW(S_VT(sess), 0x48);
    if (fn == 0)
        return 0;
    return ((fn_s_iii)fn)(sess, a, b);
}

/* 0x557280 */
int ntrans_prov_vcall_5c_opt(void *sess, void *a, int b)
{
    void **pe = S_PE(sess);
    if (VTW(pe, 0x5c) == 0)
        return 0;
    return ((fn_s_ipi)VTW(pe, 0x5c))(S_H(sess), a, b);
}

/* 0x5572a0 */
int ntrans_prov_vcall_40(void *sess, void *a, void *b)
{
    return ((fn_s_ipp)VTW(S_PE(sess), 0x40))(S_H(sess), a, b);
}

/* 0x5572b0 */
int ntrans_prov_vcall_38_opt(void *sess, void *a, int b, void *c)
{
    void **pe = S_PE(sess);
    if (VTW(pe, 0x38) == 0)
        return 0;
    return ((fn_s_ipip)VTW(pe, 0x38))(S_H(sess), a, b, c);
}

/* 0x5572d0 */
int ntrans_prov_vcall_3c_opt(void *sess)
{
    void **pe = S_PE(sess);
    if (VTW(pe, 0x3c) == 0)
        return 0;
    return ((fn_s_i)VTW(pe, 0x3c))(S_H(sess));
}

/* 0x5572f0 */
int ntrans_prov_vcall_24_opt(void *sess)
{
    void **pe = S_PE(sess);
    if (VTW(pe, 0x24) == 0)
        return 0;
    return ((fn_s_i)VTW(pe, 0x24))(S_H(sess));
}
