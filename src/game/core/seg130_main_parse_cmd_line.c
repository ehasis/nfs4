/* seg130: main_parse_command_line: matches the command line against the switch table (0x5bd198) and,
   when an argument is not understood, shows the usage list in a MessageBox. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

typedef struct CmdSwitch {      /* 12 bytes, table ends with id == -1 */
    int id;                     /* index into the switch flag array */
    DFIELD(char *, name);       /* text after the dash (compared case-insensitively) */
    DFIELD(char *, desc);
} CmdSwitch;
#define g_switches      ((CmdSwitch *)NFS4_BLK(DAT_005bd198))  /* in the data block: pointers by DPTR (ptr64) */

/* returns 1 when every argument is understood (or there are none); otherwise shows the usage and returns 0.
   "-D3D<n>" (case-insensitive) is also accepted: stores n in 0x8287a0 and sets 0x825d4c. */
/* 0x4f8318 */
int main_parse_command_line(int argc, char **argv)
{
    char pad[256];
    char arg[80];
    int ok = 1;
    int i, d3d_val;
    unsigned int n;

    do {
        argc--;
        if (argc == 0)
            break;
        ok = 0;
        for (i = 0; g_switches[i].id != -1; i++) {
            if (nfs4_stricmp(argv[argc] + 1, DPTR(char *, g_switches[i].name)) == 0) {
                (&g_switch_flags)[g_switches[i].id] = 1;
                ok = 1;
                break;
            }
        }
        strcpy(arg, argv[argc]);
        nfs4_strupr(arg);
        if (ok == 0) {
            if (strncmp(arg, "-D3D", 4) == 0) {
                if (sscanf(arg + 4, "%d", &d3d_val) == 1) {
                    DAT_00825d4c = 1;
                    DAT_008287a0 = d3d_val;
                    ok = 1;
                }
            }
        }
    } while (ok != 0);
    if (ok != 0)
        return 1;

    /* usage text: build line, header and one line per switch */
    sprintf((&g_usage_buf), "%s\tBuild: %s  %s  E.A. Seattle\n", &DAT_005bd070, "Feb 16 2001", "12:29:53");
    sprintf((&g_usage_buf) + strlen((&g_usage_buf)), "  %s\t   \t%s\n", "Switch (preceed with dash)", "Description");
    sprintf((&g_usage_buf) + strlen((&g_usage_buf)), "  %s\t   \t%s\n", "=====================",
            "==================================");
    for (i = 0; g_switches[i].id != -1; i++) {
        for (n = 0; 0x23 - strlen(DPTR(char *, g_switches[i].name)) > n; n++)
            pad[n] = ' ';
        pad[n] = 0;
        sprintf((&g_usage_buf) + strlen((&g_usage_buf)), "  %s%s\t\t%s\n", DPTR(char *, g_switches[i].name), pad, DPTR(char *, g_switches[i].desc));
    }
    MSGBOX_IAT(NULL, (&g_usage_buf), ok == 0 ? &DAT_0059a9be : &DAT_0059a9cf, 0);   /* "Invalid argument" / "Usage" (never reached with ok != 0) */
    return 0;
}
