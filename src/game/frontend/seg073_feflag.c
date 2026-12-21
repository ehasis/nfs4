/* seg073: frontend flag parsing (FeFlag.c). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>


/* parses one flag value from str and ORs it into *flags; fatal error (AMF=4) when it does not parse.
   unused (EDX) is a real register parameter of the original that is never read. */
/* 0x486b00 */
int feflag_parse_flag(unsigned int *flags, int unused, char *str, const char *line)
{
    char buf[1024];
    unsigned int value;
    char *file;

    (void)unused; (void)line;
    strcpy(buf, str);       /* unbounded copy, like the original */
    if (sscanf(buf, (&g_flag_fmt), &value) == 1) {
        *flags = *flags | value;
    } else {
        /* the original's assert-style __FILE__ basename */
        if (strrchr("\\nfs4\\frontend\\FeFlag.c", '\\') != NULL)
            file = strrchr("\\nfs4\\frontend\\FeFlag.c", '\\') + 1;
        else
            file = "\\nfs4\\frontend\\FeFlag.c";
        fatal_error("AMF=%d %s(%d) ", 4, file, 0xd0);
    }
    return 0;
}

/* flag word of a frontend object: obj[0] is passed along, flags live at obj + 8 bytes */
/* 0x486bb0 */
void feflag_parse_flag_obj(unsigned int *obj, char *str, const char *line)
{
    feflag_parse_flag(obj + 2, *obj, str, line);
}
