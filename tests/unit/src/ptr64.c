/* Test of the macros of src/include/ptr64.h (spec R09b T03, D28): built by tools/test_ptr64.sh (the target ptr64 of
   tests/unit/unit_tests.cmake). It checks that

   - PSLOT of a pointer field of a type never embedded is the C member, at the end of the struct;
   - PSLOT, PFIELD and the slot of the container agree for a TrackPos embedded in a Car (+0xf8, the wheels) and the
     distance is that of a TrackPos on its own;
   - the members of a family (views of one object: the MenuEntry variants) share the block: the pointer of an i686
     offset is at the same place in every member, the header's too;
   - PSLOTN walks an array of pointers (Car callbacks, RPoly verts) and PSIZE is the size of the object;
   - every slot checked lies past the i686 body and inside PSIZE, and a value written by one macro is read by the
     others.
   One line per check; the last line says how many failed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "nfs4_types.h"
#include "ptr64.h"

static int g_fail, g_checks;

/* the objects of the test are not in the data block: the place by the distance of the type (the game's is in
   src/data/nfs4_data_ptr.c, which also looks in the mirror of the block) */
void *nfs4_pslot(void *p, unsigned int off, unsigned int x64)
{
    (void)off;
    return (char *)p + x64;
}

static void check(int ok, const char *what)
{
    g_checks++;
    if (!ok)
        g_fail++;
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

static ptrdiff_t at(const void *base, const void *p)
{
    return (const char *)p - (const char *)base;
}

/* a slot of x86-64 lies past the i686 body and its 8 bytes inside PSIZE; on i686 it is the i686 offset */
static int slot_ok(const void *base, const void *slot, ptrdiff_t i686_off, ptrdiff_t i686_size, ptrdiff_t psize)
{
    ptrdiff_t o = at(base, slot);

    (void)i686_off;
    return o >= i686_size && o + 8 <= psize && o % 4 == 0;
}

int main(void)
{
    Car *c = calloc(1, PSIZE(Car));
    TrackPos *tp = calloc(1, PSIZE(TrackPos));
    RPoly *rp = calloc(1, PSIZE(RPoly));
    MenuEntry *e = calloc(1, PSIZE(MenuEntry));
    void **side;
    char buf[64];
    int i, distinct = 1;
    void *v[10];

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("x86-64 with the layout: PSIZE Car 0x%x TrackPos 0x%x RPoly 0x%x\n", (unsigned)PSIZE(Car),
           (unsigned)PSIZE(TrackPos), (unsigned)PSIZE(RPoly));
    check(sizeof(void *) == 8, "8-byte pointers");
    check(sizeof(Car) == PSIZE(Car), "Car (never embedded): sizeof is PSIZE");
    check(sizeof(TrackPos) == 0x50 && PSIZE(TrackPos) > 0x50, "TrackPos (embedded): sizeof 0x50, PSIZE beyond");

    /* a field of a type never embedded */
    check((void *)PSLOT(Car, c, 0x474) == (void *)&c->perf, "PSLOT(Car, 0x474) is &car->perf");
    check(slot_ok(c, PSLOT(Car, c, 0x474), 0x474, 0xad4, PSIZE(Car)), "PSLOT(Car, 0x474): where it belongs");
    PFIELD(Car, c, perf) = (CarPerf *)(uintptr_t)0x1234;
    check(*(CarPerf **)PSLOT(Car, c, 0x474) == (CarPerf *)(uintptr_t)0x1234, "PFIELD(Car, perf) written, PSLOT read");
    *(Mrc **)PSLOT(Car, c, 0xa18) = (Mrc *)(uintptr_t)0x5678;
    check(c->model == (Mrc *)(uintptr_t)0x5678, "PSLOT(Car, 0xa18) written, the member read");

    /* TrackPos embedded in the Car (+0xf8) and on its own */
    check(PSLOT(TrackPos, &c->track_pos, 0x14) == PSLOT(Car, c, 0x10c),
          "TrackPos at Car+0xf8: PSLOT(TrackPos, 0x14) == PSLOT(Car, 0x10c)");
    check(slot_ok(c, PSLOT(Car, c, 0x10c), 0x10c, 0xad4, PSIZE(Car)), "PSLOT(Car, 0x10c): past the body");
    PFIELD(TrackPos, &c->track_pos, quad_v0) = (float *)(uintptr_t)0xabcd;
    check(*(float **)PSLOT(Car, c, 0x10c) == (float *)(uintptr_t)0xabcd, "PFIELD(TrackPos, quad_v0) == the Car slot");
    check(at(&c->track_pos, PSLOT(TrackPos, &c->track_pos, 0x3c)) == at(tp, PSLOT(TrackPos, tp, 0x3c)),
          "the same distance embedded and on its own (sector_ptr)");
    check(slot_ok(tp, PSLOT(TrackPos, tp, 0x44), 0x44, 0x50, PSIZE(TrackPos)), "TrackPos on its own: inside PSIZE");
    *(unsigned char **)PSLOT(TrackPos, tp, 0x44) = (unsigned char *)(uintptr_t)0x77;
    check(PFIELD(TrackPos, tp, cell_ptr) == (unsigned char *)(uintptr_t)0x77,
          "TrackPos on its own: PSLOT written, PFIELD read");

    /* the wheels: TrackPos[4] at Car+0x2e8, stride 0x50 */
    check(PSLOT(TrackPos, &c->wheels[2], 0x3c) == PSLOT(Car, c, 0x3c4),
          "wheel 2: PSLOT(TrackPos) == PSLOT(Car, 0x3c4)");
    check(PSLOT(TrackPos, &c->wheels[3], 0x44) == PSLOT(Car, c, 0x41c),
          "wheel 3: PSLOT(TrackPos) == PSLOT(Car, 0x41c)");
    for (i = 0; i < 4; i++)
        PFIELD(TrackPos, &c->wheels[i], quad_ptr) = (unsigned short *)(uintptr_t)(0x100 + i);
    check(*(unsigned short **)PSLOT(Car, c, 0x328) == (unsigned short *)(uintptr_t)0x100
          && *(unsigned short **)PSLOT(Car, c, 0x418) == (unsigned short *)(uintptr_t)0x103,
          "the 4 wheels written by PFIELD, read by the Car slots");
    check(PFIELD(Car, c, perf) == (CarPerf *)(uintptr_t)0x1234 && PFIELD(TrackPos, &c->track_pos, quad_v0)
          == (float *)(uintptr_t)0xabcd, "the other slots untouched");

    /* a family: the MenuEntry variants are one object */
    check(PSIZE(MenuEntryText) == PSIZE(MenuEntry) && PSIZE(MenuEntryGraph) == PSIZE(MenuEntry),
          "family MenuEntry: one PSIZE");
    check(PSLOT(MenuEntryCascade, e, 0x5c) == PSLOT(MenuEntryGraph, e, 0x5c)
          && PSLOT(MenuEntryButton, e, 0x5c) == PSLOT(MenuEntry, e, 0x5c),
          "family MenuEntry: 0x5c at one place (Cascade, Graph, Button, the base)");
    check(slot_ok(e, PSLOT(MenuEntry, e, 0x5c), 0x5c, 0x118, PSIZE(MenuEntry)), "family MenuEntry: past the body");
    PFIELD(MenuEntryText, (MenuEntryText *)e, text) = (char *)(uintptr_t)0x31;
    check(PFIELD(MenuEntryGraph, (MenuEntryGraph *)e, title) == (char *)(uintptr_t)0x31,
          "family MenuEntry: Text.text written, Graph.title (also 0x58) read");
    PFIELD(MenuEntryHeader, &e->hdr, help) = (char *)(uintptr_t)0x32;
    check(*(char **)PSLOT(MenuEntryButton, e, 0x14) == (char *)(uintptr_t)0x32
          && PFIELD(MenuEntryHeader, &((MenuEntryList *)e)->hdr, help) == (char *)(uintptr_t)0x32,
          "family MenuEntry: the header's help through the base, Button and List");

    /* arrays of pointers */
    for (i = 0; i < 10; i++) {
        v[i] = PSLOTN(Car, c, 0x580, i);
        *(void **)v[i] = (void *)(uintptr_t)(0x200 + i);
    }
    for (i = 1; i < 10; i++)
        if (at(v[i - 1], v[i]) != (ptrdiff_t)sizeof(void *))
            distinct = 0;
    check(distinct && *(void **)PSLOT(Car, c, 0x584) == (void *)(uintptr_t)0x201
          && *(void **)PSLOT(Car, c, 0x5a4) == (void *)(uintptr_t)0x209, "PSLOTN(Car, 0x580): the 10 callbacks");
    check((void *)PSLOTN(RPoly, rp, 0x8, 3) == (void *)PSLOT(RPoly, rp, 0x14), "PSLOTN(RPoly, 0x8, 3) == PSLOT(0x14)");

    /* a buffer with the layout of a file and its side table */
    side = calloc(sizeof(buf) / 4, sizeof(void *));
    memset(buf, 0, sizeof(buf));
    *(void **)PSLOT_SIDE(side, buf, 0x10) = (void *)buf;
    check(side[4] == (void *)buf && *(int *)(buf + 0x10) == 0, "PSLOT_SIDE: the entry of the side table");

    printf("%d checks, %d failed\n", g_checks, g_fail);
    free(side);
    free(e);
    free(rp);
    free(tp);
    free(c);
    return g_fail != 0;
}
