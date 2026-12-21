/* seg232: platform library, directory enumeration (FindFirstFileA/FindNextFileA, files only). */
#include "nfs4.h"
#include <string.h>

/* the Win32 calls go through the FIND_*_IAT/FILE_ATTR_IAT macros of plat_sys.h (spec R03 T08) */
#define WFD_NAME     0x2c                         /* WIN32_FIND_DATAA.cFileName (struct is 0x140 bytes) */
#define INVALID_H    ((void *)-1)

/* next file (not a directory) of the current search as a full path, or NULL at the end (closes the search) */
/* 0x54ab80 */
char *file_find_next(void)
{
    unsigned char wfd[0x140];
    char *found = NULL;
    unsigned int attr;

    if (g_find_handle != INVALID_H) {
        while (found == NULL) {
            if (FIND_NEXT_IAT(g_find_handle, wfd) == 0) {
                FIND_CLOSE_IAT(g_find_handle);
                g_find_handle = INVALID_H;
                return NULL;
            }
            (&g_full_path)[g_dir_len] = 0;
            strncpy((&g_full_path), (&g_dir_buf), (unsigned int)g_dir_len);
            strncat((&g_full_path), (char *)wfd + WFD_NAME, 0x104);
            attr = FILE_ATTR_IAT((&g_full_path));
            if (attr != 0xffffffffu && (attr & 0x10) == 0)
                found = (&g_full_path);
        }
    }
    return found;
}

/* starts a search with `pattern` (e.g. "dir\*.sav"); returns the first file or NULL */
/* 0x54ac30 */
char *file_find_first(char *pattern)
{
    unsigned char wfd[0x140];
    int i;
    unsigned int attr;
    void *h;

    if (g_find_handle != INVALID_H)
        FIND_CLOSE_IAT(g_find_handle);
    strncpy((&g_dir_buf), pattern, 0x104);
    /* directory prefix: back from the terminator to the last '\' or ':' (index 0 is never tested) */
    i = (int)strlen((&g_dir_buf));
    while (i > 0) {
        char c = (&g_dir_buf)[i];
        if (c == '\\' || c == ':')
            break;
        i--;
    }
    if (i != 0)
        i++;
    g_dir_len = i;
    h = FIND_FIRST_IAT((&g_dir_buf), wfd);
    g_find_handle = h;
    if (h == INVALID_H)
        return NULL;
    (&g_full_path)[g_dir_len] = 0;
    strncpy((&g_full_path), (&g_dir_buf), (unsigned int)g_dir_len);
    strncat((&g_full_path), (char *)wfd + WFD_NAME, 0x104);
    attr = FILE_ATTR_IAT((&g_full_path));
    if (attr != 0xffffffffu && (attr & 0x10) == 0)
        return (&g_full_path);
    return file_find_next();
}
