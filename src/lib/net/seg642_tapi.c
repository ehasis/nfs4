/* seg642: the delay load of TAPI32.DLL (spec R06 T06; it was assembly until then). Each TAPI function the modem
   code (seg327) calls has a __stdcall stub: on its first call it asks tapi_load_proc for the address (LoadLibraryA
   of TAPI32.DLL once, then GetProcAddress) and keeps it in its slot g_tapi_pfn_<name>; -1 in the slot means it
   is not there, and the stub returns 0x80000049 without calling. LoadLibraryA and GetProcAddress go through the
   game's import slots (RE_IAT), as the original did. The SDL build has no modem (R03b D1): there tapi_load_proc
   fails at once, so nothing is loaded. Only the stubs the game calls are here (until spec R07, nfs4re.dll and the
   difftest kept the original stubs as code fragments). */
#include "nfs4.h"

#define TAPI_E  ((int)0x80000049)
#define TAPI_MISSING ((void *)(intptr_t)-1)        /* -1 in a slot: the function is not there */

typedef int (__stdcall *tapi_loadlib_fn)(const char *);
typedef void *(__stdcall *tapi_getproc_fn)(int, const char *);

/* the address of TAPI function name into *slot: 0 when found, 0x80000049 when not (the slot then holds 0) or when
   TAPI32.DLL is not there (the slot is left alone) */
/* 0x589cf8 */
int __stdcall tapi_load_proc(const char *name, void **slot)
{
    (void)name;
    (void)slot;
    return TAPI_E;
}

/* 0 when the slot holds the function (loading it on the first call), 0x80000049 when it does not */
static int tapi_ready(void **slot, const char *name)
{
    if (*slot == NULL && tapi_load_proc(name, slot) != 0) {
        *slot = TAPI_MISSING;
        return TAPI_E;
    }
    if (*slot == TAPI_MISSING)
        return TAPI_E;
    return 0;
}

typedef unsigned int tu;
typedef int (__stdcall *tapi1_fn)(tu);
typedef int (__stdcall *tapi2_fn)(tu, tu);
typedef int (__stdcall *tapi3_fn)(tu, tu, tu);
typedef int (__stdcall *tapi4_fn)(tu, tu, tu, tu);
typedef int (__stdcall *tapi5_fn)(tu, tu, tu, tu, tu);
typedef int (__stdcall *tapi6_fn)(tu, tu, tu, tu, tu, tu);
typedef int (__stdcall *tapi7_fn)(tu, tu, tu, tu, tu, tu, tu);
typedef int (__stdcall *tapi9_fn)(tu, tu, tu, tu, tu, tu, tu, tu, tu);

/* the body of a stub: TAPI_FWD(lineName, number of arguments, (arguments)); the slots g_tapi_pfn_* are pointers in
   ints of the data block (slots.tsv), read and written at their place in the mirror (PSLOT_DATA, spec R09b) */
#define TAPI_FWD(fn, n, args) \
    int r = tapi_ready((void **)PSLOT_DATA(&g_tapi_pfn_##fn), &s_tapi_##fn); \
    if (r != 0) \
        return r; \
    return ((tapi##n##_fn)*(void **)PSLOT_DATA(&g_tapi_pfn_##fn)) args

/* 0x589f15 */
int __stdcall tapi_line_answer_stub(tu a, tu b, tu c)
{
    TAPI_FWD(lineAnswer, 3, (a, b, c));
}

/* 0x58a041 */
int __stdcall tapi_line_close_stub(tu a)
{
    TAPI_FWD(lineClose, 1, (a));
}

/* 0x58a349 */
int __stdcall tapi_line_deallocate_call_stub(tu a)
{
    TAPI_FWD(lineDeallocateCall, 1, (a));
}

/* 0x58a50e */
int __stdcall tapi_line_drop_stub(tu a, tu b, tu c)
{
    TAPI_FWD(lineDrop, 3, (a, b, c));
}

/* 0x58b127 */
int __stdcall tapi_line_get_dev_caps_stub(tu a, tu b, tu c, tu d, tu e)
{
    TAPI_FWD(lineGetDevCaps, 5, (a, b, c, d, e));
}

/* 0x58b21d */
int __stdcall tapi_line_get_dev_config_stub(tu a, tu b, tu c)
{
    TAPI_FWD(lineGetDevConfig, 3, (a, b, c));
}

/* 0x58b42e */
int __stdcall tapi_line_get_id_stub(tu a, tu b, tu c, tu d, tu e, tu f)
{
    TAPI_FWD(lineGetID, 6, (a, b, c, d, e, f));
}

/* 0x58b52d */
int __stdcall tapi_line_get_line_dev_status_stub(tu a, tu b)
{
    TAPI_FWD(lineGetLineDevStatus, 2, (a, b));
}

/* 0x58ba9e */
int __stdcall tapi_line_initialize_stub(tu a, tu b, tu c, tu d, tu e)
{
    TAPI_FWD(lineInitialize, 5, (a, b, c, d, e));
}

/* 0x58bba0 */
int __stdcall tapi_line_make_call_stub(tu a, tu b, tu c, tu d, tu e)
{
    TAPI_FWD(lineMakeCall, 5, (a, b, c, d, e));
}

/* 0x58bd6f */
int __stdcall tapi_line_negotiate_api_version_stub(tu a, tu b, tu c, tu d, tu e, tu f)
{
    TAPI_FWD(lineNegotiateAPIVersion, 6, (a, b, c, d, e, f));
}

/* 0x58be19 */
int __stdcall tapi_line_open_stub(tu a, tu b, tu c, tu d, tu e, tu f, tu g, tu h, tu i)
{
    TAPI_FWD(lineOpen, 9, (a, b, c, d, e, f, g, h, i));
}

/* 0x58c911 */
int __stdcall tapi_line_set_dev_config_stub(tu a, tu b, tu c, tu d)
{
    TAPI_FWD(lineSetDevConfig, 4, (a, b, c, d));
}

/* 0x58cb42 */
int __stdcall tapi_line_set_status_messages_stub(tu a, tu b, tu c)
{
    TAPI_FWD(lineSetStatusMessages, 3, (a, b, c));
}

/* 0x58ceb2 */
int __stdcall tapi_line_shutdown_stub(tu a)
{
    TAPI_FWD(lineShutdown, 1, (a));
}

/* 0x58cf3c */
int __stdcall tapi_line_translate_address_stub(tu a, tu b, tu c, tu d, tu e, tu f, tu g)
{
    TAPI_FWD(lineTranslateAddress, 7, (a, b, c, d, e, f, g));
}
