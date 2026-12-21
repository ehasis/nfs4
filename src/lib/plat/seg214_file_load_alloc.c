/* seg214: whole-file loader into a heap block (file_load_alloc). */
#include "nfs4.h"

typedef void *(*LoadHook)(short *buf, char *name, unsigned int flags);

/* open + size, mem_alloc(name,size,flags), read, close; then the optional post-load hook */
/* 0x548540 */
short *file_load_alloc(char *name, unsigned int flags)
{
    int handle, buf, size;
    int chunk;
    short *mem;
    void *res;

    sndeng_pump_callback(500);
    mem = NULL;
    if (file_open_read(name, &handle, &buf, &size) == 0 || size == 0) {
        if (handle != 0)
            file_close(handle);
        return NULL;
    }
    chunk = size / 0x10e;
    sndeng_stub_return_0();   /* the original also loads EDX from it; pump_callback ignores EDX */
    sndeng_pump_callback(sndeng_stub_return_1000() + chunk);
    mem = mem_alloc(name, size, flags);
    if (mem != NULL) {
        file_read(handle, mem, size);
        g_last_read_size = size;
    }
    file_close(handle);
    /* the original calls sndeng_stub_nop() here (a bare ret) */
    if ((*(LoadHook *)&g_load_hook) != NULL && mem != NULL) {
        res = (*(LoadHook *)&g_load_hook)(mem, name, flags);
        if (res == NULL)
            mem_free(mem);
        return (short *)res;
    }
    return mem;
}

/* file_load_alloc with the mode flag cleared */
/* 0x548640 */
void *file_load_alloc_nohook(char *name, unsigned int flags)
{
    unsigned int saved;
    void *r;

    saved = g_quiet_flag;
    g_quiet_flag = 0;
    r = file_load_alloc(name, flags);
    g_quiet_flag = saved;
    return r;
}
