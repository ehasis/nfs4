/* seg039: hook stubs (hook_stub_*): trivial functions returning one of their arguments. */
#include "nfs4.h"

/* 0x44f0f0 */
uintptr_t hook_stub_identity_a(const void *a)
{
    return (uintptr_t)a;              /* a log string in the original (R09a: a pointer) */
}

/* watcall: a in EAX, b in EDX */
/* 0x44f110 */
int hook_stub_return_arg2(int a, int b)
{
    (void)a;
    return b;
}

/* 0x44f140 */
uintptr_t hook_stub_return_arg3(int a, int b, const void *c)
{
    (void)a; (void)b;
    return (uintptr_t)c;              /* c: a log string in the original (R09a: a pointer) */
}

/* 0x44f170 */
int hook_stub_identity_b(int a, int b, int c, int d, int e)
{
    (void)a; (void)b; (void)c; (void)d;
    return e;
}

/* 0x44f1c0 */
int hook_stub_identity_c(int a, int b)
{
    (void)a;
    return b;
}

/* 0x44f1f0 */
int hook_stub_identity_d(int a, int b)
{
    (void)a;
    return b;
}
