/* seg179: car spec slots (carspec_*): per-player tables of 0x32 entries of 0x24 bytes
   (+0 valid byte, +4 car id, +8 28-byte payload), persisted in carspecs\playerN files. */
#include "nfs4.h"
#include "plat_io.h"
#include <sys/stat.h>
#include "plat_win32.h"


#define CARSPEC_N      0x32
#define CARSPEC_STRIDE 0x24

/* table of a player (player 1 -> second table, anything else -> first) */
#define TABLE(player)  ((player) == 1 ? (&g_carspec_table_p2) : (&g_carspec_table_p1))

/* writes the valid byte of slot idx */
/* 0x53d4b0 */
void carspec_set_valid(int player, int idx, unsigned char valid)
{
    unsigned char *t = TABLE(player);
    t[idx * CARSPEC_STRIDE] = valid;
}

/* reads the valid byte of slot idx */
/* 0x53d4f0 */
unsigned char carspec_get_valid(int player, int idx)
{
    unsigned char *t = TABLE(player);
    return t[idx * CARSPEC_STRIDE];
}

/* address of the id of slot idx */
/* 0x53d530 */
int *carspec_get_id_ptr(int player, int idx)
{
    unsigned char *t = TABLE(player);
    return (int *)(t + idx * CARSPEC_STRIDE + 4);
}

/* slot whose id equals *id, or -1 */
/* 0x53d570 */
int carspec_find_by_id(int player, int *id)
{
    unsigned char *t = TABLE(player);
    int i;

    for (i = 0; i < CARSPEC_N; i++)
        if (*(int *)(t + i * CARSPEC_STRIDE + 4) == *id)
            return i;
    return -1;
}

/* first slot whose valid byte is 0, or -1 */
/* 0x53d5d0 */
int carspec_find_free_slot(int player)
{
    int i;

    for (i = 0; i < CARSPEC_N; i++)
        if (carspec_get_valid(player, i) == 0)
            return i;
    return -1;
}

/* payload (28 bytes) of the slot with this id, or NULL */
/* 0x53d630 */
unsigned char *carspec_get_data_by_id(int player, int *id)
{
    unsigned char *t = TABLE(player);
    int i = carspec_find_by_id(player, id);

    if (i != -1)
        return t + i * CARSPEC_STRIDE + 8;
    return NULL;
}

/* sets id (NULL -> 0) and payload (NULL -> zeros) of slot idx */
/* 0x53d690 */
void carspec_set_entry(int player, int idx, int *id, int *data)
{
    unsigned char *t = TABLE(player);

    if (id == NULL)
        *(int *)(t + idx * CARSPEC_STRIDE + 4) = 0;
    else
        *(int *)(t + idx * CARSPEC_STRIDE + 4) = *id;
    if (data == NULL)
        memset(t + idx * CARSPEC_STRIDE + 8, 0, 0x1c);
    else
        memcpy(t + idx * CARSPEC_STRIDE + 8, data, 0x1c);
}

/* clears the table and fills it with the cars of the car db (max 0x32); returns the count */
/* 0x53d740 */
int carspec_init_from_cardb(int player)
{
    int n = 0, i;
    unsigned char *t = TABLE(player);

    memset(t, 0, 0x708);
    i = 0;
    while (cardb_get_by_index(i) != NULL) {
        if (n < CARSPEC_N) {
            int *id = cardb_get_id_ptr(i);
            carspec_set_entry(player, n, id, (&g_default_data));
            carspec_set_valid(player, n, 1);
            n++;
        }
        i++;
    }
    return n;
}

/* drops slots whose car left the db, adds db cars missing from the table; returns changed flag */
/* 0x53d7e0 */
unsigned char carspec_sync_with_cardb(int player)
{
    unsigned char changed = 0;
    int i, slot;
    int *id;

    for (i = 0; i < CARSPEC_N; i++) {
        if (carspec_get_valid(player, i) != 0 &&
            (id = carspec_get_id_ptr(player, i)) != NULL &&
            cardb_id_ptr_to_index(id) == -1) {
            carspec_set_entry(player, i, NULL, NULL);
            carspec_set_valid(player, i, 0);
            changed = 1;
        }
    }
    i = 0;
    while (cardb_get_by_index(i) != NULL) {
        id = cardb_get_id_ptr(i);
        if (carspec_find_by_id(player, id) == -1 &&
            (slot = carspec_find_free_slot(player)) != -1) {
            carspec_set_entry(player, slot, id, (&g_default_data));
            carspec_set_valid(player, slot, 1);
            changed = 1;
        }
        i++;
    }
    return changed;
}

/* <main dir 1> + "carspecs\" + name + suffix into a static buffer */
/* 0x53d900 */
char *carspec_build_path(char *name)
{
    (&g_path_buf)[0] = 0;
    strcpy((&g_path_buf), main_get_dir_string(1));
    strcat((&g_path_buf), "carspecs\\");
    strcat((&g_path_buf), name);
    strcat((&g_path_buf), (&g_suffix));
    return (&g_path_buf);
}

/* copies 0x24-byte records from a file buffer into the table (max 0x32) */
/* 0x53d9c0 */
void carspec_load_from_buffer(int player, void *buf, unsigned int size)
{
    int n = 0, off = 0;
    unsigned char *t = TABLE(player);

    if (size > 0x23) {
        for (; off < (int)size && n < CARSPEC_N; n++) {
            memcpy(t + n * CARSPEC_STRIDE, (char *)buf + off, CARSPEC_STRIDE);
            off += CARSPEC_STRIDE;
        }
    }
}

/* loads the player's carspec file (or defaults from the car db) and saves when it changed */
/* 0x53da50 */
void carspec_load_player(int player)
{
    int size = 0;
    void *buf = NULL;
    char *name = NULL;
    char *path;
    int exists;
    unsigned char changed = 0;
    unsigned char *t = NULL;
    char exe[0x100];

    if (player == 0) {
        name = "player1";
        t = (&g_carspec_table_p1);
    } else if (player == 1) {
        name = "player2";
        t = (&g_carspec_table_p2);
    }
    if (game_name_length_ok(name) == 0)
        return;
    memset(t, 0, 0x708);
    path = carspec_build_path(name);
    MODULE_PATH((HMODULE)0, exe, 0xf9);
    exists = file_exists(path);
    if (exists != 0 && game_is_file_older_than(path, exe) != 0) {
        nfs4_unlink(path);
        exists = 0;
    }
    if (exists == 0) {
        carspec_init_from_cardb(player);
    } else {
        size = file_get_size_a(path);
        buf = file_load_alloc_nohook(path, 0x10);
        if (buf == NULL) {
            carspec_init_from_cardb(player);
            return;
        }
        if (size > 0)
            carspec_load_from_buffer(player, buf, size);
        mem_free(buf);
        changed = carspec_sync_with_cardb(player);
        if (changed == 0)
            return;
    }
    carspec_save_player(player);
}

/* syncs and writes the player's table to its carspec file; returns the save result */
/* 0x53db90 */
int carspec_save_player(int player)
{
    int result = 0;
    char *name = NULL;
    unsigned char *t = NULL;

    if (player == 0) {
        name = "player1";
        t = (&g_carspec_table_p1);
    } else if (player == 1) {
        name = "player2";
        t = (&g_carspec_table_p2);
    }
    if (name != NULL) {
        if (game_name_length_ok(name) != 0 && t != NULL) {
            char *path = carspec_build_path(name);

            if (file_exists(path) != 0) {
                if (nfs4_access(path, 2) != 0)
                    nfs4_chmod(path, 0x180);
            }
            carspec_sync_with_cardb(player);
            result = file_save_buffer(path, t, 0x708);
        }
    }
    return result;
}

/* 1 if any of the 0x32 entries differ, else 0 */
/* 0x53dc60 */
unsigned char carspec_tables_differ(unsigned char *a, unsigned char *b)
{
    int i;

    for (i = 0; i < CARSPEC_N; i++)
        if (memcmp(b + i * CARSPEC_STRIDE, a + i * CARSPEC_STRIDE, CARSPEC_STRIDE) != 0)
            return 1;
    return 0;
}

/* copies the 0x32 entries from src to dst; returns the last index (49) */
/* 0x53dcd0 */
int carspec_copy_table(void *dst, void *src)
{
    int i, last = 0;

    for (i = 0; i < CARSPEC_N; i++) {
        memcpy((char *)dst + i * CARSPEC_STRIDE, (char *)src + i * CARSPEC_STRIDE, CARSPEC_STRIDE);
        last = i;
    }
    return last;
}

/* copies each selected car's payload (or the default) to the race setup */
/* 0x53dd40 */
void carspec_load_selected_data(void)
{
    unsigned char *p = NULL;

    if (cardb_get_by_index(g_cur_caridx) != NULL)
        p = carspec_get_data_by_id(0, cardb_get_id_ptr(g_cur_caridx));
    if (p == NULL)
        p = (unsigned char *)(&g_default_data);
    memcpy((((unsigned char *)&g_sel_data_p1)), p, 0x1c);

    p = NULL;
    if (cardb_get_by_index(g_s_carsel2) != NULL)
        p = carspec_get_data_by_id(1, cardb_get_id_ptr(g_s_carsel2));
    if (p == NULL)
        p = (unsigned char *)(&g_default_data);
    memcpy((((unsigned char *)&g_sel_data_p2)), p, 0x1c);
}
