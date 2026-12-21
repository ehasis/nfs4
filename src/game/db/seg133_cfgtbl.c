/* seg133: cfgtbl_* car-performance config table: text parser (int/float arrays, key matching),
   defaults, serializer. The table has 0x14-byte entries at 0x5bd414 (name == NULL ends it). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* one entry of the table at 0x5bd414 */
typedef struct CfgEntry {
    DFIELD(char *, name);   /* +0x00 (pointer word of the data block: DPTR, spec R09b) */
    short num;          /* +0x04 printed as "(%d)" in the key */
    short pad6;         /* +0x06 */
    int offset;         /* +0x08 byte offset of the value inside CarPerf */
    short type;         /* +0x0c 0..3 ints (also index into g_cfg_elem_size), 4 float, 5 fixed */
    short count;        /* +0x0e number of elements */
    short found;        /* +0x10 set when the key was read from the text */
    short pad12;        /* +0x12 */
} CfgEntry;
/* the table lies in the data block with the i686 layout: its name pointers through DPTR (ptr64) */
#define CFG ((CfgEntry *)NFS4_BLK(g_cfg_tbl))


/* parse up to `count` ints from `line` (delimiters ", \t\n\r") into dst with elem_size 1/2/4;
   0 if exactly count values parsed, else 1 */
/* 0x502f40 */
int cfgtbl_parse_int_array(char *line, void *dst, unsigned int elem_size, int count)
{
    char buf[1000];
    int val;
    char *tok;
    char *s = buf;
    int n = count;
    unsigned int esz = elem_size;

    strcpy(buf, line);
    for (;;) {
        tok = strtok(s, ", \t\n\r");
        if (tok == NULL || n == 0)
            break;
        if (sscanf(tok, "%d", &val) != 1)
            return 1;
        if (esz == 1)
            *(char *)dst = (char)val;
        else if (esz == 2)
            *(short *)dst = (short)val;
        else if (esz == 4)
            *(int *)dst = val;
        dst = (char *)dst + esz;
        n--;
        s = NULL;
    }
    return n != 0;
}

/* same for 4-byte floats ("%f"); elem_size is ignored */
/* 0x503040 */
int cfgtbl_parse_float_array(char *line, void *dst, unsigned int elem_size, int count)
{
    char buf[1000];
    unsigned int val;
    char *tok;
    char *s = buf;
    int n = count;

    (void)elem_size;
    strcpy(buf, line);
    for (;;) {
        tok = strtok(s, ", \t\n\r");
        if (tok == NULL || n == 0)
            break;
        if (sscanf(tok, "%f", (float *)&val) != 1)
            return 1;
        *(unsigned int *)dst = val;
        dst = (char *)dst + 4;
        n--;
        s = NULL;
    }
    return n != 0;
}

/* index of the first entry whose num is 0x43, or -1 */
/* 0x503100 */
int cfgtbl_find_first_type_c_entry(void)
{
    int i = 0;

    for (;;) {
        if (DPTR(char *, CFG[i].name) == NULL)
            return -1;
        if (CFG[i].num == 0x43)
            break;
        i++;
    }
    return i;
}

/* first entry whose "(num)" text occurs in the line: store its index, return 1 */
/* 0x503160 */
int cfgtbl_match_line_key(char *line, int *out_index)
{
    char buf[100];
    int i = 0;

    memcpy(buf, (&g_cfg_keybuf), 100);
    for (;;) {
        if (DPTR(char *, CFG[i].name) == NULL)
            return 0;
        sprintf(buf, "(%d)", CFG[i].num);
        if (strstr(line, buf) != NULL)
            break;
        i++;
    }
    *out_index = i;
    return 1;
}

/* copy the next line of text to out: skips leading CR/LF/NUL, drops spaces, lower-cases (the
   original name says "upper" but it calls tolower); returns the new position */
/* 0x5031f0 */
int cfgtbl_read_line_upper(char *text, unsigned char *out, int len, int pos)
{
    int n = 0;
    unsigned char c;
    unsigned char *t = (unsigned char *)text;

    *out = 0;
    if (pos <= len - 1) {
        for (;;) {
            c = t[pos];
            if ((c == 0 || c == 0x0d || c == 0x0a) && len - 1 > pos)
                pos++;
            else
                break;
        }
        while (c != 0x0d && c != 0x0a && len - 1 > pos) {
            if (c != 0x20) {
                out[n] = (unsigned char)tolower(c);
                n++;
            }
            pos++;
            c = t[pos];
        }
        g_cfg_line_count++;
        out[n] = 0;
    }
    return pos;
}

/* all != 0: copy the whole default block; else copy defaults for entries not found in the text */
/* 0x5032b0 */
void cfgtbl_apply_defaults(CarPerf *dst, int all)
{
    char *d = (char *)dst;
    int i;
    unsigned int size;

    if (d == NULL)
        return;
    if (all != 0) {
        memcpy(d, (&g_cfg_defaults), 0x464);
        return;
    }
    for (i = 0; DPTR(char *, CFG[i].name) != NULL; i++) {
        if (CFG[i].found != 0)
            continue;
        size = (&g_cfg_elem_size)[CFG[i].type] * CFG[i].count;
        memcpy(d + CFG[i].offset, (&g_cfg_defaults) + CFG[i].offset, size);
        if (CFG[i].num == 1) {
            size = (&g_cfg_elem_size)[CFG[i].type] * CFG[i].count;
            memcpy(d + CFG[i].offset, (&g_cfg_defaults1) + CFG[i].offset, size);
        }
    }
}

/* parse the whole config text into dst; returns the number of entries not found (defaults applied).
   The original takes 5 arguments but the last two are unused. */
/* 0x503480 */
int cfgtbl_parse_text(CarPerf *dst, char *text, int len, int unused4, int unused5)
{
    unsigned char line[2000];
    unsigned int pos;
    int idx;
    int missing;
    char *p;

    (void)unused4;
    (void)unused5;
    cfgtbl_clear_found_flags();
    pos = 0;
    g_cfg_line_count = 0;
    while ((unsigned int)(len - 1) > pos) {
        pos = (unsigned int)cfgtbl_read_line_upper(text, line, len, (int)pos);
        if (line[0] == 0)
            continue;
        if (cfgtbl_match_line_key((char *)line, &idx) == 0)
            continue;
        CFG[idx].found = 1;
        if ((unsigned int)(len - 1) > pos)
            pos = (unsigned int)cfgtbl_read_line_upper(text, line, len, (int)pos);
        p = (char *)dst + CFG[idx].offset;
        switch (CFG[idx].type) {
        case 0:
        case 1:
        case 2:
        case 3:
            cfgtbl_parse_int_array((char *)line, p, (&g_cfg_elem_size)[CFG[idx].type],
                                   CFG[idx].count);
            break;
        case 4:
            cfgtbl_parse_float_array((char *)line, p, (&g_cfg_elem_size)[CFG[idx].type],
                                     CFG[idx].count);
            break;
        default:
            break;
        }
    }
    missing = 0;
    for (idx = 0; DPTR(char *, CFG[idx].name) != NULL; idx++) {
        if (CFG[idx].found == 0)
            missing++;
    }
    if (missing != 0)
        cfgtbl_apply_defaults(dst, 0);
    return missing;
}

/* clear the found flag of every entry */
/* 0x5037c0 */
void cfgtbl_clear_found_flags(void)
{
    int i;

    for (i = 0; DPTR(char *, CFG[i].name) != NULL; i++)
        CFG[i].found = 0;
}


/* dump every entry as text ("name(num)\r\n" followed by its values) into a new heap string;
   `unnamed_value` is the %d argument printed for entries with num == 0 */
/* 0x503820 */
char *cfgtbl_serialize(void *src, int *out_len, int unnamed_value)
{
    char buf[2000];
    char **parts;
    char *result = NULL;
    int n, i, count, len;

    *out_len = 0;
    if (src == 0)
        return NULL;
    n = 0;
    while (DPTR(char *, CFG[n].name) != NULL)
        n++;
    parts = (char **)mem_alloc((&DAT_0059be8b), n * (int)sizeof(char *), 0x10);   /* n << 2 on i686 */
    if (parts == NULL)
        return NULL;
    memset(parts, 0, n * (int)sizeof(char *));
    for (i = 0; DPTR(char *, CFG[i].name) != NULL; i++) {
        count = CFG[i].count;
        sprintf(buf, "%s(%d)\r\n", DPTR(char *, CFG[i].name), CFG[i].num);
        if (CFG[i].num == 0) {
            sprintf(buf + strlen(buf), (&DAT_0059be95), unnamed_value);
        } else {
            char *base = (char *)src + CFG[i].offset;
            switch (CFG[i].type) {
            case 0:
                while (count != 0) {
                    sprintf(buf + strlen(buf), (&DAT_0059be98), *(int *)base);
                    base += 4;
                    if (--count != 0)
                        strcat(buf, (&DAT_0059be9b));
                }
                break;
            case 1:
                while (count != 0) {
                    sprintf(buf + strlen(buf), (&DAT_0059be9d), (int)*(unsigned char *)base);
                    base += 1;
                    if (--count != 0)
                        strcat(buf, (&DAT_0059bea0));
                }
                break;
            case 2:
                while (count != 0) {
                    sprintf(buf + strlen(buf), (&DAT_0059bea2), (int)*(short *)base);
                    base += 2;
                    if (--count != 0)
                        strcat(buf, (&DAT_0059bea5));
                }
                break;
            case 3:
                while (count != 0) {
                    sprintf(buf + strlen(buf), "%d", *(int *)base);     /* DAT_0059bea7: "%ld" */
                    base += 4;
                    if (--count != 0)
                        strcat(buf, (&DAT_0059beab));
                }
                break;
            case 4:
                while (count != 0) {
                    sprintf(buf + strlen(buf), (&DAT_0059bead), (double)*(float *)base);
                    base += 4;
                    if (--count != 0)
                        strcat(buf, (&DAT_0059beb0));
                }
                break;
            case 5:
                while (count != 0) {
                    /* 16.16 fixed point shown as a float */
                    sprintf(buf + strlen(buf), (&DAT_0059beb2),
                            (double)*(int *)base * (double)DAT_0059bebc);
                    base += 4;
                    if (--count != 0)
                        strcat(buf, (&DAT_0059beb5));
                }
                break;
            default:
                break;
            }
        }
        strcat(buf, (&DAT_0059beb7));
        len = (int)strlen(buf);
        parts[i] = (char *)mem_alloc((&DAT_0059beba), len + 1, 0x10);
        if (parts[i] == NULL)
            goto cleanup;
        *out_len += len;
        strcpy(parts[i], buf);
    }
    result = (char *)mem_alloc((&DAT_0059bebb), *out_len + 1, 0x10);
    if (result != NULL) {
        *result = 0;
        for (i = 0; i < n; i++)
            strcat(result, parts[i]);
    }
cleanup:
    for (i = 0; i < n; i++) {
        if (parts[i] != NULL)
            mem_free(parts[i]);
    }
    mem_free(parts);
    return result;
}

/* sprintf(buf, "%s(%d)", entry name, entry num) */
/* 0x503ea0 */
void cfgtbl_format_key_name(char *buf, int index)
{
    sprintf(buf, "%s(%d)", DPTR(char *, CFG[index].name), CFG[index].num);
}
