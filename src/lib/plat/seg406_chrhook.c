/* seg406: character hook table (chrhook_*): maps key/char codes to handler slots. */
#include "nfs4.h"

/* the handler table: g_hook_table is an unsigned int of the data block, used as a table of 65 function
   pointers (pointer slots, R09a) */
#define HOOK_TAB ((void **)&g_hook_table)


/* Looks the code up in the byte maps and calls the handler (no arguments reach it:
   the original passes none). Returns 0 when a slot was found, else the code itself. */
/* 0x56c890 */
int chrhook_dispatch(int code)
{
    int slot;
    void (*handler)(void);

    if (code < 0x100) {
        slot = (&g_map_lo)[code];
    } else if (code < 0x10000) {
        slot = (&g_map_hi)[code >> 8];
    } else {
        return code;
    }
    if (slot == 0)
        return code;
    handler = (void (*)(void))HOOK_TAB[slot];
    if (handler != NULL)
        handler();
    return 0;
}

/* Registers handler for code: reuses the slot already holding it, else the first free one. */
/* 0x56c8d0 */
void chrhook_register(int code, void *handler)
{
    int i = 0;
    int firstfree = -1;
    void **tab = HOOK_TAB + 1;

    if (handler != tab[0]) {
        for (;;) {
            if (firstfree == -1 && tab[i] == 0)
                firstfree = i;
            i++;
            if (i >= 0x40) {
                if (firstfree == -1)
                    return;
                tab[firstfree] = handler;
                if (code < 0x100)
                    (&g_map_lo)[code] = (unsigned char)(firstfree + 1);
                else if (code < 0x10000)
                    (&g_map_hi)[code >> 8] = (unsigned char)(firstfree + 1);
                return;
            }
            if (handler == tab[i])
                break;
        }
    }
    if (code < 0x100)
        (&g_map_lo)[code] = (unsigned char)(i + 1);
    else if (code < 0x10000)
        (&g_map_hi)[code >> 8] = (unsigned char)(i + 1);
}

/* Clears the map byte of code. */
/* 0x56c980 */
void chrhook_unregister(int code)
{
    if (code < 0x100)
        (&g_map_lo)[code] = 0;
    else if (code < 0x10000)
        (&g_map_hi)[code >> 8] = 0;
}
