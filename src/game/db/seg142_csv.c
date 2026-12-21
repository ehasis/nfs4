/* seg142: CSV text parsing helpers (csv_*): number reading and cell lookup on in-memory buffers. */
#include "nfs4.h"
#include <string.h>
#include <stdlib.h>

/* true for '0'-'9', '-' and '+' */
/* 0x5135e0 */
unsigned char csv_is_number_char(unsigned char c)
{
    if (c < '0' || c > '9') {
        if (c == '-')
            return 1;
        if (c != '+')
            return 0;
    }
    return 1;
}

/* skips to the next number char (skipping /.../ comments), reads the digits, advances *cursor */
/* 0x513620 */
int csv_read_number(char **cursor)
{
    char text[256];
    int n = 0;
    unsigned char *p;
    int value;

    main_poll_load_abort();
    p = (unsigned char *)*cursor;
    while (!csv_is_number_char(*p)) {
        unsigned char ch = *p++;
        if (ch == '/') {
            do {
                ch = *p++;
            } while (ch != '/');
        }
    }
    while (csv_is_number_char(*p))
        text[n++] = *p++;
    text[n++] = '\0';
    value = atoi(text);
    *cursor = (char *)p;
    return value;
}

/* rows = 1 + number of '\n'; cols = 1 + commas in the first line (both 0 for an empty buffer) */
/* 0x5136d0 */
void csv_count_rows_cols(char *buf, int len, int *rows, int *cols)
{
    char *end = buf + len;
    char *p;

    if (len == 0) {
        *rows = 0;
        *cols = 0;
        return;
    }
    *cols = 1;
    *rows = 1;
    for (p = buf; p != end && *p != '\n' && *p != '\r'; p++) {
        if (*p == ',')
            *cols = *cols + 1;
    }
    p = buf;
    if (buf == end)
        return;
    do {
        if (*p == '\n')
            *rows = *rows + 1;
        p++;
    } while (p != end);
}

/* finds the first cell equal to text (scanning column by column); returns 1 and sets row and col */
/* 0x513780 */
int csv_find_cell(char *buf, int len, char *text, int *row, int *col)
{
    char cell[256];
    int nrows = 0, ncols = 0;
    int r, c;

    csv_count_rows_cols(buf, len, &nrows, &ncols);
    for (c = 0; c < ncols; c++) {
        for (r = 0; r < nrows; r++) {
            if (csv_get_cell(buf, len, r, c, cell) != 0 && strcmp(text, cell) == 0) {
                *row = r;
                *col = c;
                return 1;
            }
        }
    }
    return 0;
}

/* copies cell (row, col) to out; returns 1 if non-empty. A cell that ends at the end of the buffer
   loses its last char (original bug, reproduced). */
/* 0x513830 */
unsigned int csv_get_cell(char *buf, int len, int row, int col, char *out)
{
    char *end = buf + len;
    char *line, *cell, *p, *q;
    int i, n;

    *out = '\0';
    if (buf == NULL)
        return 0;
    line = buf;
    for (i = 0; i < row; i++) {
        p = line;
        while (1) {
            if (p == end)
                return 0;
            if (*p == '\n')
                break;
            p++;
        }
        line = p + 1;
    }
    cell = line;
    if (line == end)
        return 0;
    for (i = 0; i < col; i++) {
        p = cell;
        while (1) {
            if (p == end || *p == '\n' || *p == '\r')
                return 0;
            if (*p == ',')
                break;
            p++;
        }
        cell = p + 1;
    }
    q = cell;
    if (cell == end)
        return 0;
    for (; q != end; q++) {
        if (*q == ',' || *q == '\r' || *q == '\n')
            goto found;
    }
    q = q - 1;
found:
    n = (int)(q - cell);
    if (n > 0) {
        strncpy(out, cell, n);
        out[n] = '\0';
        return 1;
    }
    return 0;
}
