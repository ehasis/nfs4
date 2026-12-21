/* plat_io.h (spec R10a T02): the Watcom/mingw headers of the low-level C library (<io.h>, <direct.h>, <process.h>,
   <dos.h>) that some segments include. They exist only on Windows; elsewhere the functions the game calls from
   them (access, chmod, chsize, mkdir, rmdir, unlink, getcwd, getpid, _dos_getdiskfree) are the game's C library
   (src/runtime/nfs4_libc.c), declared by nfs4_libc.h. */
#ifndef PLAT_IO_H
#define PLAT_IO_H
#ifdef _WIN32
#include <io.h>
#include <direct.h>
#include <process.h>
#include <dos.h>
#else
/* the drive's free space of _dos_getdiskfree (seg087), with the members of the mingw <dos.h> */
struct _diskfree_t {
    unsigned total_clusters;
    unsigned avail_clusters;
    unsigned sectors_per_cluster;
    unsigned bytes_per_sector;
};
#define diskfree_t _diskfree_t      /* the other name of the mingw <dos.h> (seg087) */
#endif
#endif
