/* seg001: fatal error reporter (fatal_error). */
#include "nfs4.h"
#include "quickrace.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat_win32.h"
#include "sdl_plat.h"

typedef int (*FilterFn)(char *);
typedef void (*VoidFn)(void);
typedef HANDLE (*HandleFn)(void);


/* format the message, optionally log it, write abortmsg.txt, show a message box and exit */
/* 0x4010e0 */
void fatal_error(char *fmt, ...)
{
    HANDLE cs = NULL;
    va_list ap;

    if (g_fatal_busy)
        return;
    g_fatal_busy = 1;
    if (fmt != NULL) {
        va_start(ap, fmt);
        vsprintf((&DAT_005cb010), fmt, ap);  /* the game CRT took a pointer to the arg pointer */
        va_end(ap);
    } else {
        (&DAT_005cb010)[0] = 0;
    }
    if (g_dbg_output != 0) {
        sdly_debug_output((&DAT_005cb010));     /* spec R03 T09: the platform's */
        if (g_dbg_break != 0)
            sdly_debug_break();
    }
    if ((*(FilterFn *)&g_abort_filter) != NULL && (*(FilterFn *)&g_abort_filter)((&DAT_005cb010)) == 0) {
        g_fatal_busy = 0;
        return;
    }
    if (g_loc_info != 0) {
        if ((*(char **)&g_loc_file1) != NULL)
            sprintf((&DAT_005cb010) + strlen((&DAT_005cb010)), "%s(%d) %s()\n", (*(char **)&g_loc_file1), g_loc_line1, (*(char **)&g_loc_func1));
        if ((*(char **)&g_loc_file2) != NULL)
            sprintf((&DAT_005cb010) + strlen((&DAT_005cb010)), "CALLED FROM %s(%d) %s()\n", (*(char **)&g_loc_file2), g_loc_line2, (*(char **)&g_loc_func2));
    }
    g_fatal_file = nfs4_fopen("abortmsg.txt", "wt");
    if (g_fatal_file != NULL) {
        fputs((&DAT_005cb010), g_fatal_file);
        fclose(g_fatal_file);
    }
    if ((*(VoidFn *)&g_abort_cb1) != NULL)
        (*(VoidFn *)&g_abort_cb1)();
    if ((*(HandleFn *)&g_abort_cb2) != NULL)
        cs = (*(HandleFn *)&g_abort_cb2)();
    if ((*(VoidFn *)&g_abort_cb3) != NULL)
        (*(VoidFn *)&g_abort_cb3)();
    sdlp_show_cursor(1);
    MSGBOX(NULL, (&DAT_005cb010), "Abort message:", 0x11031);
    if (cs != NULL)
        CS_LEAVE((LPCRITICAL_SECTION)cs);
    if (thread_is_current(0) == 0) {
        sdlw_mutex_close((*(void **)&g_main_thread_h));     /* the single-instance mutex (seg129) */
        sdly_exit_process(quickrace_fatal_code());      /* 0; spec A13 */
    }
    exit(quickrace_fatal_code());                           /* 0; spec A13 */
}
