/* seg316: THRASH video driver loader: LoadLibrary of the driver DLL and GetProcAddress of every _THRASH_* export. */
#include "nfs4.h"
#include <stdio.h>
#include <stdlib.h>

/* Win32 imports, called through the game's import table */
typedef int (__stdcall *iat1_fn)(int);
typedef int (__stdcall *iat2_fn)(int, int);
/* through the platform: the driver built into the exe, or the DLL by SDL_LoadObject (spec R04, D9; R03b T06) */
#define THR_LOAD(n)     sdly_thrash_load((const char *)(n))
#define THR_PROC(h, n)  sdly_thrash_proc((h), (const char *)(n))
#define THR_FREE(h)     sdly_thrash_free((h))
/* g_thrash_dll (0x5c3d18, int in the data block) holds the driver handle: read and written as a pointer */
#define THR_DLL         (*(void **)&g_thrash_dll)


typedef int (__stdcall *thrash_setstate_fn)(int, int);
typedef int *(__stdcall *thrash_about_fn)(void);

/* {export name (string in .data), p_THRASH_* slot that receives the address}, in the original order */
static const struct { const char *name; void *slot; } thrash_exports[33] = {
    { (const char *)&DAT_005aa4c0, (void *)&p_THRASH_about }, { (const char *)&DAT_005aa4d0, (void *)&p_THRASH_clearwindow }, { (const char *)&DAT_005aa4e8, (void *)&p_THRASH_clip }, { (const char *)&DAT_005aa4f8, (void *)&p_THRASH_drawline },
    { (const char *)&DAT_005aa50c, (void *)&p_THRASH_drawlinemesh }, { (const char *)&DAT_005aa524, (void *)&p_THRASH_drawlinestrip }, { (const char *)&DAT_005aa53c, (void *)&p_THRASH_drawpoint }, { (const char *)&DAT_005aa550, (void *)&p_THRASH_drawpointstrip },
    { (const char *)&DAT_005aa56c, (void *)&p_THRASH_drawpointmesh }, { (const char *)&DAT_005aa588, (void *)&p_THRASH_drawquad }, { (const char *)&DAT_005aa59c, (void *)&p_THRASH_drawquadmesh }, { (const char *)&DAT_005aa5b4, (void *)&p_THRASH_drawtri },
    { (const char *)&DAT_005aa5c8, (void *)&p_THRASH_drawtrifan }, { (const char *)&DAT_005aa5e0, (void *)&p_THRASH_drawtrimesh }, { (const char *)&DAT_005aa5f8, (void *)&p_THRASH_drawtristrip }, { (const char *)&DAT_005aa610, (void *)&p_THRASH_flushwindow },
    { (const char *)&DAT_005aa628, (void *)&p_THRASH_init }, { (const char *)&DAT_005aa638, (void *)&p_THRASH_is }, { (const char *)&DAT_005aa648, (void *)&p_THRASH_lockwindow }, { (const char *)&DAT_005aa660, (void *)&p_THRASH_pageflip },
    { (const char *)&DAT_005aa674, (void *)&p_THRASH_readrect }, { (const char *)&DAT_005aa688, (void *)&p_THRASH_restore }, { (const char *)&DAT_005aa69c, (void *)&p_THRASH_selectdisplay }, { (const char *)&DAT_005aa6b4, (void *)&p_THRASH_setstate },
    { (const char *)&DAT_005aa6c8, (void *)&p_THRASH_settexture }, { (const char *)&DAT_005aa6e0, (void *)&p_THRASH_setvideomode }, { (const char *)&DAT_005aa6f8, (void *)&p_THRASH_sync }, { (const char *)&DAT_005aa708, (void *)&p_THRASH_talloc },
    { (const char *)&DAT_005aa71c, (void *)&p_THRASH_treset }, { (const char *)&DAT_005aa730, (void *)&p_THRASH_tupdate }, { (const char *)&DAT_005aa744, (void *)&p_THRASH_unlockwindow }, { (const char *)&DAT_005aa75c, (void *)&p_THRASH_window },
    { (const char *)&DAT_005aa770, (void *)&p_THRASH_writerect }
};

/* load the driver DLL (second try: name with the suffix of the format string at 0x5aa4bc) and resolve all exports;
   returns 1 when the DLL loaded */
/* 0x55a580 */
int thrash_load_driver(char *name)
{
    char buf[512];
    int ok, i;
    int *id;

    THR_DLL = THR_LOAD(name);
    if (THR_DLL == 0) {
        sprintf(buf, &DAT_005aa4bc, name);
        THR_DLL = THR_LOAD(buf);
    }
    ok = THR_DLL != 0;
    if (ok) {
        for (i = 0; i < 33; i++)
            *(void **)thrash_exports[i].slot = THR_PROC(THR_DLL, thrash_exports[i].name);
    }
    g_thrash_is_fx = 0;
    if (ok) {
        if ((*(thrash_setstate_fn *)&p_THRASH_setstate) != NULL)
            (*(thrash_setstate_fn *)&p_THRASH_setstate)(0x1f, 0x68);
        if ((*(thrash_about_fn *)&p_THRASH_about) != NULL) {
            id = (*(thrash_about_fn *)&p_THRASH_about)();
            if (id != NULL && (*id == 0x33444658 || *id == 0x33444632)) {
                g_thrash_is_fx = 1;
                return 1;
            }
        }
    }
    return ok;
}

/* FreeLibrary the driver, clear the handle and reset the function table to slot 0 (then save it into the saved slot) */
/* 0x55a960 */
void thrash_unload_driver(void)
{
    void *dll = THR_DLL;
    int slot = g_thrash_slot;

    if (dll != 0)
        THR_FREE(dll);
    THR_DLL = 0;
    thrash_load_slot(0);
    thrash_save_slot(slot);
}

/* pick the driver name ("!name" forces it, else env THRASH_DRIVERNAME overrides), unload the previous one, load */
/* 0x55a9a0 */
int thrash_init_driver(char *name)
{
    char *env;

    if (*name == '!') {
        name++;
    } else {
        env = getenv(&DAT_005aa788);
        if (env != NULL)
            name = env;
    }
    if (g_thrash_slot == 0)
        g_thrash_slot = 1;
    if (THR_DLL != 0)
        thrash_unload_driver();
    return thrash_load_driver(name);
}
