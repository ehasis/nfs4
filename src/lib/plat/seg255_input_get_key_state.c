/* seg255: keyboard state table. */
#include "nfs4.h"

/* byte of the key-state table at 0x5c3ad0 */
/* 0x54ce50 */
unsigned int input_get_key_state(int key)
{
    return (&g_key_state)[key];
}
