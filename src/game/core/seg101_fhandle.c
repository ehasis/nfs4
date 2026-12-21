/* seg101: file handle table glue (fhandle_*): vtable pointer and the handle index table. */
#include "nfs4.h"


/* stores the vtable used by the handle-table helpers */
/* 0x4bfc90 */
void fhandle_set_vtable(void *vtable)
{
    (*(void * *)&g_drv) = vtable;
}

/* creates the free-index table (sfont_init_index_table(0)) */
/* 0x4bfca0 */
void fhandle_init_table(void)
{
    sfont_init_index_table(0);
}

/* frees the index table */
/* 0x4bfcb0 */
void fhandle_free_table(void)
{
    sfont_free_index_table();
}
