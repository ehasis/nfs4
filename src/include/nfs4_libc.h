/* nfs4_libc.h: the C library functions that are the game's own (src/runtime/nfs4_libc.c; spec A06 D3-D5). Included by
   nfs4.h.

   The game calls these by the names below and everything else of the C library (sprintf, sscanf, fread, strtok,
   malloc...) directly. They are the game's because their result is part of its behaviour (rand, qsort: the order of
   ties), because they take a path of Windows (outside Windows it goes through sdlf_path), because the headless runtime
   replaces them (the time), or because the C standard does not have them. tools/libc_check.py, at the end of the build,
   fails on a call of the system's one in the game's code.
   Until spec A06 this header was generated and renamed 106 C library names by #define. */
#ifndef NFS4_LIBC_H
#define NFS4_LIBC_H
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct _diskfree_t;

/* files and directories, on the game's paths; nfs4_fopen without "b" is in the text mode of Windows */
FILE *nfs4_fopen(const char *name, const char *mode);
int nfs4_access(const char *path, int mode);
int nfs4_chmod(const char *path, int mode);
int nfs4_chsize(int fd, int size);
int nfs4_mkdir(const char *path);
int nfs4_rmdir(const char *path);
int nfs4_unlink(const char *path);
char *nfs4_getcwd(char *buf, size_t size);
unsigned nfs4_dos_getdiskfree(unsigned drive, struct _diskfree_t *df);

/* environment, process, time */
int nfs4_setenv(const char *name, const char *value, int overwrite);
int nfs4_getpid(void);
unsigned nfs4_stackavail(void);
time_t nfs4_time(time_t *t);
extern time_t (*nfs4_time_hook)(time_t *);      /* the headless runtime's clock (src/headless/headless.c) */

/* the game's sequence of random numbers, its order of equal elements, its strings */
int nfs4_rand(void);
void nfs4_srand(unsigned int seed);
void nfs4_qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
int nfs4_stricmp(const char *a, const char *b);
char *nfs4_strupr(char *s);
char *nfs4_itoa(int value, char *buf, int radix);

#endif
