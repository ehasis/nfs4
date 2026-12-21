/* seg022: url_*: open a URL with ShellExecuteA (through the game's import table). */
#include "nfs4.h"
#include "sdl_plat.h"

typedef void *(__stdcall *GetModuleHandleA_fn)(const char *);
typedef void *(__stdcall *ShellExecuteA_fn)(void *, const char *, const char *, const char *, const char *, int);

/* ShellExecuteA(GetModuleHandleA(0), verb at 0x592848, url, 0, 0, SW_SHOWNORMAL); always returns 1 */
/* 0x431790 */
int url_shell_open(char *url)
{
    sdly_open_url(url);                         /* spec R03 T09: SDL_OpenURL */
    return 1;
}
