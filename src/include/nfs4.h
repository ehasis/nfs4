/* nfs4.h: common header of the recompiled game code (the segment sources: src/game/<area>/segNNN_slug.c,
   src/lib/<area>/segNNN_slug.c). Include it FIRST.

   - Structs: nfs4_types.h (generated from symbols/types/<group>.tsv).
   - Game functions: nfs4_funcs.h (generated from symbols/names.tsv + recomp/sigfix).
   - Addresses of recompiled functions as values: (uintptr_t)name (re.h).
   - Named globals: nfs4_globals.h; unnamed ones: #define DAT_xxxxxxxx DATA(type, 0xxxxxxx) (re.h).
   - C library: the system's (<stdio.h>, <string.h>, <math.h>...), but for the functions that are the game's own,
     called by their names nfs4_<name> (nfs4_fopen, nfs4_rand, nfs4_qsort...): nfs4_libc.h (spec A06). */
#ifndef NFS4_H
#define NFS4_H

#include "nfs4_libc.h"
#include <stddef.h>
#include <string.h>
/* 0x548660, the game's own bcopy (seg215): it picks its copy method from globals. glibc declares another one in
   <strings.h>, so outside Windows the game's has another name, after that header (spec R10a T02) */
#ifndef _WIN32
#include <strings.h>
#define bcopy nfs4_bcopy
#endif
void bcopy(const void *src, void *dst, unsigned int n);

#include "nfs4_types.h"
#include <nfs4_funcs.h>  /* <> so that a build dir with sigfix applied (-i first) wins */
#include "nfs4_globals.h"
#include "re.h"
#include "nfs4_data.h"    /* named data of the game (stage 3d-2, tools/datasyms.py) */
#include "plat_sys.h"     /* system calls: Win32, or the platform layer in the SDL build (spec R03) */

#endif
