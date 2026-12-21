/* seg520: THRASH display mode search. */
#include "nfs4.h"

typedef int *(__stdcall *about_fn)(void);
#define THRASH_ABOUT ((about_fn)p_THRASH_about)

/* find the 1-based index of a driver mode with size w x h, depth bpp (the table stores depth-1 rounded to
   even... compared as ((v + 1) & ~1) == bpp), usable (+0x10 != 0) and with at least min_mem video memory:
   flag != 0 compares against the entry's +0x18, flag == 0 against +0x14. Returns 0 when none matches. */
/* 0x5808f0 */
int thrash_find_display_mode(int w, int h, unsigned int bpp, int min_mem, int flag)
{
    int *about = THRASH_ABOUT();
    int i = 1;
    int result = 0;

    if (about[0x3c / 4] >= 1) {
        char *tbl = *(char **)PSLOT(ThAbout, about, 0x40);   /* about+0x40: the mode table (pointer, ThAbout D35) */
        int *e = (int *)(tbl + 0x28);
        int off = 0x28;

        for (;;) {
            if (w == e[0] && h == e[1] && (unsigned int)((e[2] + 1) & ~1) == bpp && e[4] != 0) {
                if (flag != 0 && min_mem < e[6]) {
                    result = i;
                    break;
                }
                if (flag == 0 && min_mem < *(int *)(tbl + off + 0x14)) {
                    result = i;
                    break;
                }
            }
            e = (int *)((char *)e + 0x28);
            i++;
            off += 0x28;
            if (i > about[0x3c / 4])
                break;
        }
    }
    return result;
}
