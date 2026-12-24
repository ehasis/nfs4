/* seg130: the command line. The original matched it against a table of switches with one entry (PatchRestart, whose
   flag nothing read) plus -D3D<n> (the monitor, which [NFS4] ThrashDriver=name@n still sets), and showed the usage in
   a MessageBox for anything else. Since spec A13 the arguments are those of src/runtime/quickrace.c, and a wrong one
   ends the game with a message in the terminal. */
#include "nfs4.h"
#include "quickrace.h"

/* returns 1 when every argument is understood (or there are none), else 0 */
/* 0x4f8318 */
int main_parse_command_line(int argc, char **argv)
{
    return quickrace_parse(argc, argv);
}
