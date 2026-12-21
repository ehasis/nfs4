/* seg265: tick callback table (8 entries) run by the timer thread (fflush at 0x54d560 is the Watcom runtime). */
#include "nfs4.h"

/* the 8 tick callbacks: function pointers in an int[8] of the data block (slots.tsv) */
#define TICKREG ((void **)&g_tickreg)


/* add cb unless present; first free slot */
/* 0x54d570 */
void tickreg_add(void *cb)
{
    int i;

    for (i = 0; i < 8; i++)
        if (cb == TICKREG[i])
            return;
    for (i = 0; i < 8; i++)
        if (TICKREG[i] == 0) {
            TICKREG[i] = cb;
            return;
        }
}

/* clear the first slot holding cb */
/* 0x54d5c0 */
void tickreg_remove(void *cb)
{
    int i;

    for (i = 0; i < 8; i++)
        if (cb == TICKREG[i]) {
            TICKREG[i] = 0;
            return;
        }
}

/* 0x54d5f0 */
void tickreg_clear(void)
{
    int i;

    for (i = 0; i < 8; i++)
        TICKREG[i] = 0;
}

/* 0x54d610 */
int tickreg_count(void)
{
    int n = 0;
    int i;

    for (i = 0; i < 8; i++)
        if (TICKREG[i] != 0)
            n++;
    return n;
}
