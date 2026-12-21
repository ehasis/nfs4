/* seg171: text tables (textsys.c): loads "<dir>text.<lang>" and serves string #id from it. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>


/* frees the loaded text table */
/* 0x52fe50 */
void textsys_free_table(void)
{
    if (g_text_table != NULL)
        mem_free(g_text_table);
    g_text_table = NULL;
}

/* (re)loads the text file of language index lang; fatal error when it is missing */
/* 0x52fe80 */
void text_load(int lang)
{
    char path[260];
    char *ext;
    char *file;

    textsys_free_table();
    ext = (&DAT_005c2e94)[lang];
    sprintf(path, (&g_text_fmt), main_get_dir_string(9), ext);
    g_text_table = (char *)file_load_alloc(path, 0);
    if (g_text_table == NULL) {
        /* the original's assert-style __FILE__ basename */
        if (strrchr("\\nfs4\\frontend\\Textsys.c", '\\') != NULL)
            file = strrchr("\\nfs4\\frontend\\Textsys.c", '\\') + 1;
        else
            file = "\\nfs4\\frontend\\Textsys.c";
        fatal_error("AMF=%d %s(%d) ", 7, file, 0x34);
    }
}

/* strings for ids >= 0x959 come from fixed tables / other modules */
/* 0x52ff20 */
char *textsys_get_special_string(int id)
{
    if (id >= 0x95a && id <= 0x96e)
        return gfxopt_get_mode_string(id);
    if (id >= 0xa16 && id <= 0xa48)
        return (char *)&DAT_005d4b90 + id * 0x100;
    if (id >= 0x9b2 && id <= 0xa15)
        return (char *)&g_cev_names + (id - 0x9b2) * 0x28;
    if (id >= 0xa49 && id <= 0xa4e)
        return (char *)&DAT_006300a8 + id * 0x80;
    if (id >= 0x96f && id <= 0x9a0) {
        if (cardb_is_locked_by_index(id - 0x96f) == 0)
            return cardb_get_display_name(id - 0x96f);
        if (cardb_flag_0x10(id - 0x96f) != 0)
            return text_get(0x406);
        return text_get(0x407);
    }
    if (id >= 0x9a1 && id <= 0x9b1)
        return ctrlcfg_get_device_name(id - 0x9a1);
    if (id >= 0xa4f && id <= 0xa59)
        return (&g_ptr_table)[id];
    return (&g_empty_str);
}

/* string #id: table offset + base of the loaded file (loaded on demand) */
/* 0x530080 */
char *text_get(int id)
{
    char *base;

    if (id >= 0x959)
        return textsys_get_special_string(id);
    if (g_text_table == NULL)
        text_load(g_lang);
    base = g_text_table;
    return *(int *)(base + id * 4) + base;
}
