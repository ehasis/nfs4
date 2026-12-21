/* plat_ini.h: calls into the Modern Patch's ini readers, which use a private register convention
   (hand-written asm in seg380):
     platform_ini_get_int    (0x5669f0): EBP = section, EBX = key, EDX = default         -> EAX
     platform_ini_get_string (0x566a14): EBP = section, EBX = key, EDX = default,
                                         EDI = buffer, ECX = buffer size                 -> EAX
   Both keep every other register, read the environment variable SECTION_KEY first (it overrides the
   default) and then GetPrivateProfileInt/StringA on the game's ini (path at 0x825710).
   Open Watcom cannot pass a parameter in EBP (#pragma aux), so these wrappers load the registers in
   inline asm and call the function by name (through its thunk while it is not recompiled). */
#ifndef PLAT_INI_H
#define PLAT_INI_H
#include "plat_cc.h"

/* their C bodies (seg380), cdecl */
int __cdecl platform_ini_read_int(const char *section, const char *key, int def);
int __cdecl platform_ini_read_string(const char *section, const char *key, const char *def, char *buf, int size);

/* static build (spec R06, D2): the C bodies, directly */
static int re_ini_get_int(const char *section, const char *key, int def)
{
    return platform_ini_read_int(section, key, def);
}

static int re_ini_get_string(const char *section, const char *key, const char *def, char *buf, int size)
{
    return platform_ini_read_string(section, key, def, buf, size);
}

#endif
