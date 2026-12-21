/* seg061: random number generator seeding (rand_*): two odd multipliers of a multiply-with-carry style generator. */
#include "nfs4.h"


/* both generator words forced odd */
/* 0x46f5a0 */
void rand_set_seed_pair(unsigned int a, unsigned int b)
{
    g_rand_mult = a | 1;
    g_lcg_state = b | 1;
}

/* empty function */
/* 0x46f5d0 */
void rand_nop_stub(void)
{
}

/* seed the generator from one value and run 8 warm-up steps */
/* 0x46f5e0 */
void rand_seed(unsigned int seed)
{
    unsigned int x;
    int i;

    g_lcg_state = 0xf874af01;
    rand_set_seed_pair(seed, seed * 3);
    x = g_lcg_state * g_rand_mult;
    for (i = 0; i < 7; i++)
        x = (x & 0xffff) * g_rand_mult;
    g_lcg_state = x & 0xffff;
    g_rand_prod = x;
}
