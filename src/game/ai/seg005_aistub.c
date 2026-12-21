/* seg005: AI stubs (aistub_*): empty or trivial replacements of removed AI code. */
#include "nfs4.h"

/* cdecl, 4 stack args; the original does local ++ on copies and returns the last arg */
/* 0x409e90 */
int aistub_identity_a(int a, int b, int c, int d)
{
    (void)a; (void)b; (void)c;
    return d;
}

/* 0x409ed0 */
void aistub_noop_a(void)
{
}

/* 0x409ee0 */
void aistub_noop_b(void)
{
}

/* 0x409ef0 */
void aistub_noop_c(void)
{
}

/* 0x409f00 */
void aistub_noop_d(void)
{
}

/* 0x409f10 */
void aistub_noop_e(void)
{
}

/* 0x409f20 */
void aistub_noop_f(void)
{
}

/* 0x409f30 */
void aistub_noop_g(void)
{
}

/* x in EAX, returned unchanged */
/* 0x409f40 */
int aistub_identity_b(int x)
{
    return x;
}
