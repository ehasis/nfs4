/* seg429: THRASH driver slots: copy the table of driver function pointers in and out of one of 8 saved slots. */
#include "nfs4.h"

/* The 35 words of one slot (stride 0x8c at 0x5c3d20) in order; word 14 (0x5c3d58) is not part of the copy.
   Each entry is the address of the live global that mirrors the word (0x5c3d18 = driver id, the rest are
   the p_THRASH_* pointers). */
#define SLOT_BASE   (uintptr_t)&DAT_005c3d20
#define SLOT_WORDS  35
static unsigned int *const slot_map[SLOT_WORDS] = {
    (unsigned int *)&g_thrash_dll, (unsigned int *)&p_THRASH_about, (unsigned int *)&p_THRASH_is, (unsigned int *)&p_THRASH_init, (unsigned int *)&p_THRASH_restore, (unsigned int *)&p_THRASH_selectdisplay, (unsigned int *)&p_THRASH_setvideomode, (unsigned int *)&p_THRASH_talloc,
    (unsigned int *)&p_THRASH_tupdate, (unsigned int *)&p_THRASH_treset, (unsigned int *)&p_THRASH_window, (unsigned int *)&p_THRASH_clearwindow, (unsigned int *)&p_THRASH_flushwindow, (unsigned int *)&p_THRASH_pageflip, NULL,        (unsigned int *)&p_THRASH_sync,
    (unsigned int *)&p_THRASH_clip, (unsigned int *)&p_THRASH_setstate, (unsigned int *)&p_THRASH_settexture, (unsigned int *)&p_THRASH_lockwindow, (unsigned int *)&p_THRASH_unlockwindow, (unsigned int *)&p_THRASH_readrect, (unsigned int *)&p_THRASH_writerect, (unsigned int *)&p_THRASH_drawquad,
    (unsigned int *)&p_THRASH_drawquadmesh, (unsigned int *)&p_THRASH_drawtri, (unsigned int *)&p_THRASH_drawtrimesh, (unsigned int *)&p_THRASH_drawtristrip, (unsigned int *)&p_THRASH_drawtrifan, (unsigned int *)&p_THRASH_drawline, (unsigned int *)&p_THRASH_drawlinemesh, (unsigned int *)&p_THRASH_drawlinestrip,
    (unsigned int *)&p_THRASH_drawpoint, (unsigned int *)&p_THRASH_drawpointmesh, (unsigned int *)&p_THRASH_drawpointstrip
};

/* make `slot` (0..7, anything else = 0) the current driver and load its pointers into the live globals */
/* 0x573950 */
void thrash_load_slot(int slot)
{
    unsigned int *tbl;
    int k;

    if (slot >= 8 || slot < 0)
        slot = 0;
    g_thrash_slot = slot;
    tbl = &(*(unsigned int *)(SLOT_BASE)) + slot * SLOT_WORDS;
    for (k = 0; k < SLOT_WORDS; k++)
        if (k != 14)
            *(void **)slot_map[k] = *(void **)PSLOT_DATA(&tbl[k]);     /* pointer words (ptr64) */
}

/* inverse of thrash_load_slot: save the live driver pointers into `slot` */
/* 0x573b40 */
void thrash_save_slot(int slot)
{
    unsigned int *tbl;
    int k;

    if (slot >= 8 || slot < 0)
        slot = 0;
    tbl = &(*(unsigned int *)(SLOT_BASE)) + slot * SLOT_WORDS;
    for (k = 0; k < SLOT_WORDS; k++)
        if (k != 14)
            *(void **)PSLOT_DATA(&tbl[k]) = *(void **)slot_map[k];
}

/* number of driver slots */
/* 0x573d40 */
int thrash_get_slot_count(void)
{
    return 8;
}
