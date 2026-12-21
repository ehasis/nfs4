/* seg041: career car database (cdb_*): record cache, table files (Players/Car/Unlocked/Tiers/Trophy/TierDef/CircDef),
   iterators, trophy bookkeeping and the damage/tmp files. Original module between carsetup and cardb. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include "plat_io.h"

/* unnamed globals */

/* FILE* of a table, opening it on first use */
#define TABLE_FP(t) (*g_cdb_table_file_ptrs[t] != NULL ? *g_cdb_table_file_ptrs[t] : cdb_get_table_file(t))
/* OS handle of a game FILE (the game read it from inside the FILE) */
#define FILE_HANDLE(fp) fileno(fp)

/* 0x44fed0 */
void cdb_invalidate_cache(void)
{
    cdb_cache_reset();
}

/* table 1 only: copy the cached record for index out; resets the cache if its owner is not the current player */
/* 0x44fee0 */
int cdb_cache_lookup(int table, int index, CdbCar *rec)
{
    int i;

    if (table == 1) {
        if (g_player_id == g_cdb_car_cache[0].rec.player_id) {
            for (i = 0; i < 0x3c; i++) {
                if (g_cdb_car_cache[i].index == index) {
                    memcpy(rec, &g_cdb_car_cache[i].rec, 0xa8);
                    return 1;
                }
            }
        } else {
            cdb_cache_reset();
        }
    }
    return 0;
}

/* table 1 only: store the record unless the index is already cached (then 0) */
/* 0x44ff70 */
unsigned int cdb_cache_touch(int table, unsigned int index, CdbCar *rec)
{
    int i;

    if (table != 1)
        return 0;
    if (g_player_id != g_cdb_car_cache[0].rec.player_id)
        return 0;
    if (g_player_id != rec->player_id)
        return 0;
    for (i = 0; i < 0x3c; i++) {
        if ((unsigned int)g_cdb_car_cache[i].index == index)
            return g_cdb_car_cache[i].index ^ index;
    }
    return cdb_cache_store(1, index, rec);
}

/* table 1: write the record into its slot (existing index, else first free slot) */
/* 0x450000 */
int cdb_cache_store(int table, int index, CdbCar *rec)
{
    int i, free_slot = 0;
    int have_free = 0;

    if (table == 1 && g_player_id == g_cdb_car_cache[0].rec.player_id && g_player_id == rec->player_id) {
        for (i = 0; i < 0x3c; i++) {
            if (g_cdb_car_cache[i].index == -1 && !have_free) {
                have_free = 1;
                free_slot = i;
            }
            if (g_cdb_car_cache[i].index == index)
                break;
        }
        if (i == 0x3c) {
            /* original bug: free_slot is uninitialized (stack garbage) when the cache is full */
            g_cdb_car_cache[free_slot].index = index;
            i = free_slot;
        }
        memcpy(&g_cdb_car_cache[i].rec, rec, 0xa8);
    }
    return 0;
}

/* empty the cache (all indexes -1) and stamp every slot with the current player; returns the last slot number */
/* 0x4500d0 */
int cdb_cache_reset(void)
{
    int i, last = 0;

    memset(g_cdb_car_cache, -1, 0x2850);
    for (i = 0; i < 0x3c; i++) {
        g_cdb_car_cache[i].rec.player_id = g_player_id;
        last = i;
    }
    return last;
}

/* "<DB dir>DB\<name>.CDB" (tables 5/6 live in dir id 9 without the DB subdirectory) */
/* 0x450120 */
void cdb_build_table_path(int table, char *out)
{
    if (table == 5 || table == 6)
        sprintf(out, "%s%s.%s", main_get_dir_string(9), g_cdb_table_names[table], (&g_cdb_ext_cdb));
    else
        sprintf(out, "%sDB\\%s.%s", main_get_dir_string(1), g_cdb_table_names[table], (&g_cdb_ext_cdb));
}

/* path of the .DAM damage file of a car record: table-0 directory + "%04d.DAM" with the serial */
/* 0x450190 */
int cdb_build_car_damage_path(CdbCar *rec, char *path)
{
    char *p;

    cdb_build_table_path(0, path);
    p = strrchr(path, '\\');
    sprintf(p + 1, "%04d.%s", rec->serial, (&g_cdb_ext_dam));
    return 1;
}

/* 0x4501e0 */
int cdb_file_exists(char *path)
{
    FILE *fp;

    fp = nfs4_fopen(path, "rb");
    if (fp == NULL)
        return 0;
    fclose(fp);
    return 1;
}

/* FILE* of a table, opened r+b if the file exists else created w+b */
/* 0x450220 */
void *cdb_get_table_file(int table)
{
    char *mode;

    if (*g_cdb_table_file_ptrs[table] != NULL)
        return *g_cdb_table_file_ptrs[table];
    cdb_build_table_path(table, (&g_cdb_path_buf));
    if (cdb_file_exists((&g_cdb_path_buf)) == 0)
        mode = "w+b";
    else
        mode = "r+b";
    *g_cdb_table_file_ptrs[table] = nfs4_fopen((&g_cdb_path_buf), mode);
    return *g_cdb_table_file_ptrs[table];
}

/* number of records (file size / record size) */
/* 0x4502a0 */
int cdb_get_record_count(int table, int *count)
{
    int recsize;
    FILE *fp;

    recsize = g_cdb_table_recsize[table];
    fp = TABLE_FP(table);
    if (fp == NULL)
        return 0;
    fseek(fp, 0, 2);
    *count = ftell(fp) / recsize;
    return 1;
}

/* drop trailing empty records (first dword 0), then fill empty slots with the last non-empty records */
/* 0x450330 */
int cdb_compact_table(int table)
{
    int *rec;
    FILE *fp;
    int recsize, count, idx, last, ok;

    rec = g_cdb_table_buf_ptrs[table];
    fp = TABLE_FP(table);
    if (fp == NULL)
        return 0;
    recsize = g_cdb_table_recsize[table];
    fseek(fp, 0, 2);
    count = ftell(fp);
    if (count == 0)
        return 1;
    count = count / recsize;
    idx = count;
    if (count == 1)
        return 1;
    while (idx--, 1 < count && cdb_read_record(table, idx, rec) != 0 && *rec == 0)
        count--;
    nfs4_chsize(FILE_HANDLE(fp), count * recsize);
    idx = 1;
    last = count - 1;
    for (;;) {
        if (last <= idx || cdb_read_record(table, idx, rec) == 0)
            break;
        if (*rec == 0) {
            do {
                ok = 0;
                if (last <= idx || cdb_read_record(table, last, rec) == 0)
                    goto next;
                last--;
            } while (*rec == 0);
            ok = 1;
next:
            if (ok) {
                if (cdb_write_record(table, idx, rec) == 0)
                    break;
                *rec = 0;
                if (cdb_write_record(table, last + 1, rec) == 0)
                    break;
            }
        }
        idx++;
    }
    /* same trimming again after the moves */
    fseek(fp, 0, 2);
    count = ftell(fp);
    if (count == 0)
        return 1;
    count = count / recsize;
    idx = count;
    if (count != 1) {
        while (idx--, 1 < count && cdb_read_record(table, idx, rec) != 0 && *rec == 0)
            count--;
        nfs4_chsize(FILE_HANDLE(fp), count * recsize);
        return 1;
    }
    return 1;
}

/* load mam.dat/man.dat, open the TierDef/CircDef tables and validate every table header (reset on mismatch) */
/* 0x450590 */
int cdb_init(void)
{
    int magic, recsize;
    char *p;

    cdb_cache_reset();
    if (cdb_load_mam_table() != 0 && cdb_load_man_lines() != 0) {
        cdb_build_table_path(6, (&g_cdb_path_buf));
        g_cdb_file_players[6] = nfs4_fopen((&g_cdb_path_buf), "rb");
        if (g_cdb_file_players[6] == NULL) {
            fclose(g_cdb_file_players[5]);
            g_cdb_file_players[5] = NULL;
        } else {
            if (cdb_read_table_header(6, &magic, &recsize) != 0) {
                if (magic != 4) {
                    fclose(g_cdb_file_players[5]);
                    g_cdb_file_players[5] = NULL;
                    fclose(g_cdb_file_players[6]);
                    g_cdb_file_players[6] = NULL;
                    return 0;
                }
                cdb_build_table_path(5, (&g_cdb_path_buf));
                g_cdb_file_players[5] = nfs4_fopen((&g_cdb_path_buf), "rb");
                if (g_cdb_file_players[5] == NULL)
                    return 0;
                if (cdb_read_table_header(5, &magic, &recsize) != 0 && magic == 2) {
                    cdb_build_table_path(0, (&g_cdb_path_buf));
                    p = strrchr((&g_cdb_path_buf), '\\');
                    *p = '\0';
                    nfs4_mkdir((&g_cdb_path_buf));
                    if (cdb_read_table_header(0, &magic, &recsize) != 0) {
                        if (magic != 0x80001 || recsize != 0x28) {
                            cdb_reset_table_file(0);
                            cdb_reset_table_file(1);
                            cdb_reset_table_file(4);
                            cdb_reset_table_file(3);
                            cdb_reset_table_file(2);
                        }
                        if (cdb_read_table_header(1, &magic, &recsize) != 0) {
                            if (magic != 8 || recsize != 0xa8)
                                cdb_reset_table_file(1);
                            if (cdb_read_table_header(2, &magic, &recsize) != 0) {
                                if (magic != 1 || recsize != 0xc)
                                    cdb_reset_table_file(2);
                                if (cdb_read_table_header(3, &magic, &recsize) != 0) {
                                    if (magic != 7 || recsize != 0x22b0)
                                        cdb_reset_table_file(3);
                                    if (cdb_read_table_header(4, &magic, &recsize) != 0) {
                                        if (magic != 5 || recsize != 0xac)
                                            cdb_reset_table_file(4);
                                        return 1;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            cdb_close_all_files();
        }
    }
    return 0;
}

/* 0x450800 */
int cdb_close_all_files(void)
{
    int i;

    cdb_cache_reset();
    for (i = 0; i < 7; i++) {
        if (g_cdb_file_players[i] != NULL) {
            fclose(g_cdb_file_players[i]);
            g_cdb_file_players[i] = NULL;
        }
    }
    return 1;
}

/* 0x4508d0 */
int cdb_compact_all_tables(void)
{
    cdb_compact_table(0);
    cdb_compact_table(1);
    cdb_compact_table(4);
    cdb_compact_table(3);
    cdb_compact_table(2);
    return 1;
}

/* qsort comparator on two Car-record serials (shorts): by car class, 0 when equal */
/* 0x450910 */
int cdb_compare_car_class(short *car_a, short *car_b)
{
    CdbCar rec_a, rec_b;
    int key_a, key_b, idx_a, idx_b, class_a, class_b;

    key_a = *car_a;
    key_b = *car_b;
    cdb_find_car(NULL, &key_a, 0, &rec_a);
    cdb_find_car(NULL, &key_b, 0, &rec_b);
    idx_a = cardb_id_ptr_to_index(&rec_a.car_id);
    idx_b = cardb_id_ptr_to_index(&rec_b.car_id);
    class_a = cardb_get_class(idx_a);
    class_b = cardb_get_class(idx_b);
    if (class_a == class_b)
        return class_a ^ class_b;
    if (class_a < class_b)
        return -1;
    return 1;
}

/* rebuild the garage car list (ids, serials sorted by class, car indexes, display names) of the current player */
/* 0x4509d0 */
void cdb_build_car_list(void)
{
    CdbCar rec;
    int count, i, key;
    short *ids = (&g_cdb_list_ids);
    short *serials = (&g_garage_carids);
    char *dst;
    char *src;

    cdb_count_matching(1, &g_player_id, NULL, &count);
    for (i = 0; i < count; i++) {
        cdb_find_car(&g_player_id, NULL, i, &rec);
        ids[i] = (short)(i + 0xa16);
        (&g_cdb_list_flags)[i] = 1;
        (&g_cdb_list_colors)[i] = 0xff1a7c6b;
        serials[i] = (short)rec.serial;
    }
    ids[i] = 0;
    nfs4_qsort(serials, count, 2, (int (*)(const void *, const void *))cdb_compare_car_class);
    for (i = 0; i < count; i++) {
        key = serials[i];
        cdb_find_car(&g_player_id, &key, 0, &rec);
        (&g_cdb_list_cars)[i] = cardb_id_ptr_to_index(&rec.car_id);
        src = cardb_get_display_name((&g_cdb_list_cars)[i]);
        dst = (&g_cdb_list_names) + i * 0x100;
        strcpy(dst, src);
    }
    if (g_trackmode == 4) {
        if (cdb_find_car(NULL, &g_cur_carid, 0, &rec) == 0)
            career_select_event_by_id(serials[0]);
    }
}

/* load the .DAM blob of the car (id, serial=unused) into a fresh heap block; missing car/file is not an error */
/* 0x450b50 */
int cdb_load_car_damage_file(int id, int unused, CdbCar *rec, void **data, int *size)
{
    CdbPlayer player;
    FILE *fp = NULL;
    int sz;

    *size = 0;
    *data = NULL;
    if (cdb_find_player_by_id(id, &player) != 0) {
        if (cdb_find_car(&id, &unused, 0, rec) == 0)
            return 1;
        if (cdb_build_car_damage_path(rec, (&g_cdb_path_buf)) != 0) {
            fp = nfs4_fopen((&g_cdb_path_buf), "rb");
            if (fp == NULL)
                return 1;
            fseek(fp, 0, 2);
            sz = ftell(fp);
            fseek(fp, 0, 0);
            *size = sz;
            *data = mem_alloc("", *size, 0x10);
            if (*data != NULL && fread(*data, *size, 1, fp) == 1) {
                fclose(fp);
                return 1;
            }
            if (*data != NULL) {
                mem_free(*data);
                *data = NULL;
            }
            *size = 0;
            if (fp != NULL)
                fclose(fp);
        }
    }
    return 0;
}

/* 0x450cb0 */
int cdb_save_car_damage_file(CdbCar *rec, void *data, unsigned int size)
{
    CdbPlayer player;
    FILE *fp;

    if (cdb_find_player_by_id(rec->player_id, &player) == 0)
        return 0;
    if (cdb_put_car(rec) == 0)
        return 0;
    if (cdb_build_car_damage_path(rec, (&g_cdb_path_buf)) == 0)
        return 0;
    fp = nfs4_fopen((&g_cdb_path_buf), "wb");
    if (fp == NULL)
        return 0;
    if (fwrite(data, size, 1, fp) != 1) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return 1;
}

/* upsert: overwrite the record with the same key(s), else the first free slot (key0==0), else append */
/* 0x450d70 */
int cdb_put_record(int table, int *rec)
{
    int *buf;
    int keycount, idx, free_idx, have_free, r;
    int m0, m1;

    keycount = g_cdb_table_keycount[table];
    if (keycount < 2 || 0 < rec[1]) {
        if (table == 1 && g_player_id != g_cdb_car_cache[0].rec.player_id)
            cdb_cache_reset();
        buf = g_cdb_table_buf_ptrs[table];
        have_free = 0;
        idx = 1;
        while (cdb_read_record(table, idx, buf) != 0) {
            if (*buf == 0) {
                if (have_free == 0) {
                    have_free = 1;
                    free_idx = idx;
                }
            } else {
                m0 = (*rec == *buf);
                m1 = 1;
                if (1 < keycount && rec[1] != buf[1])
                    m1 = 0;
                if (m0 != 0 && m1 != 0) {
                    if (cdb_write_record(table, idx, rec) == 0)
                        return 0;
                    return 1;
                }
            }
            idx++;
        }
        r = free_idx;
        if (have_free == 0) {
            cdb_get_record_count(table, &idx);
            r = idx;
        }
        cdb_write_record(table, r, rec);
        return 1;
    }
    return 0;
}

/* n-th non-empty record whose key0 (and key1 for 2-key tables) match; NULL key matches everything */
/* 0x450ec0 */
int cdb_find_nth(int table, int *key0, int *key1, int n, int *rec)
{
    int keycount, found, idx;
    int m0, m1;

    keycount = g_cdb_table_keycount[table];
    idx = 1;
    found = 0;
    for (;;) {
        if (cdb_read_record(table, idx, rec) == 0)
            return 0;
        if (*rec != 0) {
            m0 = 1;
            if (key0 != NULL && *rec != *key0)
                m0 = 0;
            m1 = 1;
            if (1 < keycount && key1 != NULL && rec[1] != *key1)
                m1 = 0;
            if (m0 != 0 && m1 != 0) {
                if (table == 1 && g_player_id != g_cdb_car_cache[0].rec.player_id)
                    cdb_cache_reset();
                cdb_cache_touch(table, idx, (CdbCar *)rec);
                if (found == n)
                    return 1;
                found++;
            }
        }
        idx++;
    }
}

/* 0x450fc0 */
int cdb_count_matching(int table, int *key0, int *key1, int *count)
{
    int *rec;
    int n;

    *count = 0;
    rec = g_cdb_table_buf_ptrs[table];
    n = 0;
    while (cdb_find_nth(table, key0, key1, n, rec) != 0)
        n++;
    *count = n;
    return 1;
}

/* 0x451030 */
int cdb_find_player(int *key, int n, CdbPlayer *rec)
{
    return cdb_find_nth(0, key, NULL, n, (int *)rec);
}

/* 0x451060 */
int cdb_find_tier(int *key0, int *key1, int n, CdbTier *rec)
{
    return cdb_find_nth(3, key0, key1, n, (int *)rec);
}

/* 0x451090 */
int cdb_find_trophy(int *key0, int *key1, int n, CdbTrophy *rec)
{
    return cdb_find_nth(4, key0, key1, n, (int *)rec);
}

/* 0x4510c0 */
int cdb_find_unlocked(int *key0, int *key1, int n, CdbUnlocked *rec)
{
    return cdb_find_nth(2, key0, key1, n, (int *)rec);
}

/* 0x4510f0 */
int cdb_find_car(int *key0, int *key1, int n, CdbCar *rec)
{
    return cdb_find_nth(1, key0, key1, n, (int *)rec);
}

/* 0x451120 */
int cdb_find_tierdef(int *key0, int n, CdbTierDef *rec)
{
    return cdb_find_nth(5, key0, NULL, n, (int *)rec);
}

/* 0x451150 */
int cdb_find_circdef(int *key0, int n, CdbCircDef *rec)
{
    return cdb_find_nth(6, key0, NULL, n, (int *)rec);
}

/* for every racer of the race: store the car's damage state + saved blob in its Car record / .DAM file */
/* 0x451180 */
void cdb_save_all_race_car_damage(void)
{
    CdbCar rec;
    int i;
    int *key0, *key1;
    int *blob;
    unsigned int size;
    Car *car;

    for (i = 0; i < g_cdb_racer_count; i++) {
        if (i == 0) {
            key1 = &g_cur_carid;
            key0 = NULL;
        } else {
            key1 = NULL;
            key0 = &g_racer_setups[i].cdb_key;
        }
        if (cdb_find_car(key0, key1, 0, &rec) != 0
            && (blob = mrc_save_damage_state(g_car_ptrs_all[i]->model, (int *)&size)) != NULL && size != 0) {
            car = g_car_ptrs_all[i];
            memcpy(rec.damage_state, (char *)car + 0xa74, 0x50);
            memcpy(rec.damage_part, (char *)car + 0x558, 0x28);
            cdb_save_car_damage_file(&rec, blob, size);
            mem_free(blob);
        }
    }
}

/* 0x4512a0 */
int cdb_put_player(CdbPlayer *rec)
{
    return cdb_put_record(0, (int *)rec);
}

/* 0x4512c0 */
int cdb_put_tier(CdbTier *rec)
{
    return cdb_put_record(3, (int *)rec);
}

/* 0x4512e0 */
int cdb_put_trophy(CdbTrophy *rec)
{
    return cdb_put_record(4, (int *)rec);
}

/* 0x451300 */
int cdb_put_unlocked(CdbUnlocked *rec)
{
    return cdb_put_record(2, (int *)rec);
}

/* 0x451320 */
int cdb_put_car(CdbCar *rec)
{
    return cdb_put_record(1, (int *)rec);
}

/* 0x451340 */
int cdb_put_tierdef(CdbTierDef *rec)
{
    return cdb_put_record(5, (int *)rec);
}

/* 0x451360 */
int cdb_put_circdef(CdbCircDef *rec)
{
    return cdb_put_record(6, (int *)rec);
}

/* zero key0 of every matching record; both keys NULL empties the whole table file */
/* 0x451380 */
int cdb_delete_records(int table, int *key0, int *key1)
{
    int *rec;
    int idx, r;
    int m0, m1;

    if (key0 == NULL && key1 == NULL) {
        if (table == 1)
            cdb_cache_reset();
        return cdb_reset_table_file(table);
    }
    if (g_cdb_table_keycount[table] == 1 && key1 != NULL)
        return 0;
    rec = g_cdb_table_buf_ptrs[table];
    idx = 1;
    for (;;) {
        if (cdb_read_record(table, idx, rec) == 0)
            return 1;
        if (*rec != 0) {
            m0 = 1;
            if (key0 != NULL && *key0 != *rec)
                m0 = 0;
            m1 = 1;
            if (key1 != NULL && *key1 != rec[1])
                m1 = 0;
            if (m0 != 0 && m1 != 0) {
                *rec = 0;
                r = cdb_write_record(table, idx, rec);
                if (table == 1)
                    cdb_cache_reset();
                if (r == 0)
                    return 0;
            }
        }
        idx++;
    }
}

/* delete the player's Tiers record (tier id = count) after purging the racers saved in it */
/* 0x4514a0 */
int cdb_delete_tier(int player, int count)
{
    CdbTier tier;
    int r;

    if (count < 1)
        return 0;
    r = cdb_find_tier(&player, &count, 0, &tier);
    if (r == 0)
        return 0;
    r = cdb_purge_tier_entities(&tier);
    r = cdb_delete_records(3, &player, &count);
    return r;
}

/* 0x451510 */
int cdb_delete_player_everywhere(int player)
{
    cdb_delete_records(0, &player, NULL);
    cdb_delete_records(1, &player, NULL);
    cdb_delete_records(4, &player, NULL);
    cdb_delete_records(3, &player, NULL);
    cdb_delete_records(2, &player, NULL);
    return 1;
}

/* 0x451570 */
int cdb_iter_begin(int table, int *cursor, int *rec)
{
    *cursor = 1;
    return cdb_iter_next(table, cursor, rec);
}

/* 0x4515a0 */
int cdb_iter_begin_player(int *cursor, CdbPlayer *rec)
{
    return cdb_iter_begin(0, cursor, (int *)rec);
}

/* 0x4515c0 */
int cdb_iter_begin_tierdef(int *cursor, CdbTierDef *rec)
{
    return cdb_iter_begin(5, cursor, (int *)rec);
}

/* 0x4515f0 */
int cdb_iter_begin_circdef(int *cursor, CdbCircDef *rec)
{
    return cdb_iter_begin(6, cursor, (int *)rec);
}

/* 0x451620 */
int cdb_iter_begin_tier(int *cursor, CdbTier *rec)
{
    return cdb_iter_begin(3, cursor, (int *)rec);
}

/* 0x451650 */
int cdb_iter_begin_unlocked(int *cursor, CdbUnlocked *rec)
{
    return cdb_iter_begin(2, cursor, (int *)rec);
}

/* 0x451680 */
int cdb_iter_begin_trophy(int *cursor, CdbTrophy *rec)
{
    return cdb_iter_begin(4, cursor, (int *)rec);
}

/* 0x4516b0 */
int cdb_iter_begin_car(int *cursor, CdbCar *rec)
{
    return cdb_iter_begin(1, cursor, (int *)rec);
}

/* advance to the next non-empty record (key0 != 0); cursor becomes 0 at the end */
/* 0x4516e0 */
int cdb_iter_next(int table, int *cursor, int *rec)
{
    int r;

    if (*cursor != 0) {
        do {
            r = cdb_read_record(table, *cursor, rec);
            *cursor = *cursor + 1;
            if (r != 0 && *rec != 0)
                return 1;
        } while (r != 0);
        *cursor = 0;
    }
    return 0;
}

/* 0x451750 */
int cdb_iter_next_player(int *cursor, CdbPlayer *rec)
{
    return cdb_iter_next(0, cursor, (int *)rec);
}

/* 0x451770 */
int cdb_iter_next_tierdef(int *cursor, CdbTierDef *rec)
{
    return cdb_iter_next(5, cursor, (int *)rec);
}

/* 0x4517a0 */
int cdb_iter_next_circdef(int *cursor, CdbCircDef *rec)
{
    return cdb_iter_next(6, cursor, (int *)rec);
}

/* 0x4517d0 */
int cdb_iter_next_tier(int *cursor, CdbTier *rec)
{
    return cdb_iter_next(3, cursor, (int *)rec);
}

/* 0x451800 */
int cdb_iter_next_unlocked(int *cursor, CdbUnlocked *rec)
{
    return cdb_iter_next(2, cursor, (int *)rec);
}

/* 0x451830 */
int cdb_iter_next_trophy(int *cursor, CdbTrophy *rec)
{
    return cdb_iter_next(4, cursor, (int *)rec);
}

/* 0x451860 */
int cdb_iter_next_car(int *cursor, CdbCar *rec)
{
    return cdb_iter_next(1, cursor, (int *)rec);
}

/* 0x451890 */
int cdb_find_player_by_id(int id, CdbPlayer *rec)
{
    int cursor, r;

    r = cdb_iter_begin_player(&cursor, rec);
    for (;;) {
        if (r == 0)
            return 0;
        if (rec->player_id == id)
            break;
        r = cdb_iter_next_player(&cursor, rec);
    }
    return 1;
}

/* 0x4518e0 */
int cdb_find_player_by_name(char *name, CdbPlayer *rec)
{
    int cursor, r;

    r = cdb_iter_begin_player(&cursor, rec);
    for (;;) {
        if (r == 0)
            return 0;
        if (nfs4_stricmp(rec->name, name) == 0)
            break;
        r = cdb_iter_next_player(&cursor, rec);
    }
    return 1;
}

/* like cdb_find_player_by_name but skips players with flag bit 0 set */
/* 0x451930 */
int cdb_find_unflagged_player_by_name(char *name)
{
    CdbPlayer rec;
    int cursor, r;

    r = cdb_iter_begin_player(&cursor, &rec);
    for (;;) {
        if (r == 0)
            return 0;
        if (nfs4_stricmp(rec.name, name) == 0 && cdb_record_flag1(&rec) == 0)
            return 1;
        r = cdb_iter_next_player(&cursor, &rec);
    }
}

/* 0x451990 */
int cdb_player_exists(int key)
{
    CdbPlayer rec;

    return cdb_find_player(&key, 0, &rec);
}

/* 0x4519c0 */
int cdb_unlock_all_tierdefs(int player)
{
    CdbTierDef def;
    int i = 0;

    while (cdb_find_tierdef(NULL, i, &def) != 0) {
        cdb_ensure_unlocked(player, def.id);
        i++;
    }
    return 1;
}

/* float at rec+0x20 (truncated) - 1: 0..1 index table 0x5b07d8, 8 gives 0x27, else 0 */
/* 0x451a10 */
int cdb_map_scaled_value_to_code(CdbCircDef *rec)
{
    unsigned int v;

    v = (int)*(float *)((char *)rec + 0x20) - 1;
    if ((int)v < 0)
        return 0;
    if (v == 8)
        return 0x27;
    if (1 < v)
        return 0;
    return (&DAT_005b07d8)[v];
}

/* -1 unless the record kind is 2; then the float at rec+0x20 (truncated) - 1 (0..7) indexes table 0x5b07e0 */
/* 0x451a70 */
int cdb_map_type2_value_to_code(CdbCircDef *rec)
{
    unsigned int v;

    if (cdb_get_record_kind(rec) != 2)
        return -1;
    v = (int)*(float *)((char *)rec + 0x20) - 1;
    if ((int)v < 0)
        return -1;
    if (7 < v)
        return -1;
    return (&DAT_005b07e0)[v];
}

/* 0x451ad0 */
char *cdb_get_kind_text(CdbCircDef *rec)
{
    unsigned int kind;

    kind = cdb_get_record_kind(rec);
    if (kind == 0)
        return text_get(0x30d);
    if (1 < kind) {
        if (kind != 2)
            return &DAT_005934ce;   /* "Huh?!" */
        return text_get(0x1a5);
    }
    return text_get(0x30e);
}

/* mam.dat cell (row = circdef index s, column c) scaled by a per-cell double constant, stored as float */
/* 0x451b30 */
float cdb_get_mam_scaled_s0_c0(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_0].c0 * DAT_005934db;
    return v;
}

/* 0x451b70 */
float cdb_get_mam_scaled_s0_c1(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_0].c1 * DAT_005934e3;
    return v;
}

/* 0x451bb0 */
float cdb_get_mam_scaled_s0_c2(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_0].c2 * DAT_005934eb;
    return v;
}

/* 0x451bf0 */
float cdb_get_mam_scaled_s1_c0(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_1].c0 * DAT_005934f3;
    return v;
}

/* 0x451c30 */
float cdb_get_mam_scaled_s1_c1(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_1].c1 * DAT_005934fb;
    return v;
}

/* 0x451c70 */
float cdb_get_mam_scaled_s1_c2(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_1].c2 * DAT_00593503;
    return v;
}

/* 0x451cb0 */
float cdb_get_mam_scaled_s2_c0(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_2].c0 * DAT_0059350b;
    return v;
}

/* 0x451cf0 */
float cdb_get_mam_scaled_s2_c1(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_2].c1 * DAT_00593513;
    return v;
}

/* 0x451d30 */
float cdb_get_mam_scaled_s2_c2(CdbCircDef *obj)
{
    CC_F32 float v;

    v = g_cdb_mam_table[obj->mam_index_2].c2 * DAT_0059351b;
    return v;
}

/* read mam.dat: 3 runs of 11 dwords (columns c0, c1, c2) into g_cdb_mam_table */
/* 0x451d70 */
int cdb_load_mam_table(void)
{
    char path[260];
    int value;
    unsigned int i;
    FILE *fp;

    memset(g_cdb_mam_table, 0, 0x84);
    sprintf(path, "%smam.dat", main_get_dir_string(9));
    fp = nfs4_fopen(path, "rb");
    for (i = 0; i <= 10; i++) {
        if (fread(&value, 4, 1, fp) != 1)
            return 0;
        g_cdb_mam_table[i].c0 = value;
    }
    for (i = 0; i <= 10; i++) {
        if (fread(&value, 4, 1, fp) != 1)
            return 0;
        g_cdb_mam_table[i].c1 = value;
    }
    for (i = 0; i <= 10; i++) {
        if (fread(&value, 4, 1, fp) != 1)
            return 0;
        g_cdb_mam_table[i].c2 = value;
    }
    fclose(fp);
    return 1;
}

/* 0x451ee0 */
int cdb_free_man_lines(void)
{
    if (g_cdb_man_text != NULL)
        free(g_cdb_man_text);
    g_cdb_man_text = NULL;
    memset(NFS4_BLK(g_cdb_man_lines), 0, 200); DATA_CLEARED(NFS4_BLK(g_cdb_man_lines), 200);
    return 1;
}

/* load man.dat whole and split it at CR (CR LF line ends) into g_cdb_man_lines */
/* 0x451f20 */
int cdb_load_man_lines(void)
{
    char path[260];
    FILE *fp;
    unsigned int size;
    char *p;

    cdb_free_man_lines();
    sprintf(path, "%sman.dat", main_get_dir_string(9));
    fp = nfs4_fopen(path, "rb");
    if (fp == NULL)
        return 0;
    fseek(fp, 0, 2);
    size = ftell(fp);
    fseek(fp, 0, 0);
    g_cdb_man_text = (char *)malloc(size + 1);
    if (g_cdb_man_text == NULL)
        return 0;
    fread(g_cdb_man_text, size, 1, fp);
    fclose(fp);
    g_cdb_man_line_count = 0;
    p = g_cdb_man_text;
    do {
        (&g_cdb_man_lines)[g_cdb_man_line_count] = p;
        g_cdb_man_line_count++;
        for (; *p != '\r'; p++)
            ;
        *p = '\0';
        p += 2;
    } while (p < g_cdb_man_text + size);
    return 1;
}

/* 0x452030 */
int cdb_find_man_line(char *name)
{
    int i = 0;

    for (;;) {
        if (g_cdb_man_line_count <= i)
            return -1;
        if (nfs4_stricmp(name, (&g_cdb_man_lines)[i]) == 0)
            break;
        i++;
    }
    return i;
}

/* 0x452080 */
char *cdb_get_man_line(int index)
{
    if (g_cdb_man_line_count - 1 < index)
        return NULL;
    return (&g_cdb_man_lines)[index];
}

/* 0x4520b0 */
float cdb_get_record_float_a4(CdbCar *rec)
{
    return rec->repair_cost_total;
}

/* 0x4520d0 */
int cdb_get_record_dword_94(CdbCar *rec, int idx)
{
    return rec->stat_values[idx];
}

/* half of cardb_get_field_39c_0 (price?) of the car with serial `car`; 2.0 if the record is missing */
/* 0x4520f0 */
float cdb_get_car_half_value(int car)
{
    CdbCar rec;
    int idx, v;
    CC_F32 float r;

    if (cdb_find_car(NULL, &car, 0, &rec) == 0) {
        r = 2.0f;
    } else {
        idx = cardb_id_ptr_to_index(&rec.car_id);
        v = cardb_get_field_39c_0(idx);
        r = (float)(v / 2);
    }
    return r;
}

/* new Car record for the player: serial taken from counter record 0 (rec[1]++) */
/* 0x452170 */
int cdb_create_car_record(CdbPlayer *player, int key2, CdbCar *rec)
{
    int counter[0x2a];

    memset(rec, 0, 0xa8);
    if (cdb_read_record(1, 0, counter) == 0)
        return 0;
    rec->serial = counter[1];
    counter[1] = counter[1] + 1;
    if (cdb_write_record(1, 0, counter) == 0)
        return 0;
    rec->player_id = player->player_id;
    rec->car_id = key2;
    if (cdb_put_car(rec) == 0)
        return 0;
    return 1;
}

/* 0x452230 */
void cdb_set_player_flag2(CdbPlayer *player_rec, int on)
{
    *(unsigned char *)&player_rec->flags = (unsigned char)player_rec->flags & 0xfd;
    if (on != 0)
        *(unsigned char *)&player_rec->flags = (unsigned char)player_rec->flags | 2;
    cdb_put_player(player_rec);
}

/* 0x452260 */
unsigned int cdb_record_flag2(CdbPlayer *rec)
{
    return rec->flags & 2;
}

/* 0x452280 */
void cdb_set_player_flag1(CdbPlayer *player_rec)
{
    *(unsigned char *)&player_rec->flags = (unsigned char)player_rec->flags | 1;
    cdb_put_player(player_rec);
}

/* 0x4522a0 */
unsigned int cdb_record_flag1(CdbPlayer *rec)
{
    return rec->flags & 1;
}

/* new Players record: id taken from counter record 0 (rec[1]++); unlocks the default TierDefs */
/* 0x4522c0 */
int cdb_create_player(CdbPlayer *id_out)
{
    int counter[10];
    CdbTierDef def;
    int cursor, r;

    if (cdb_read_record(0, 0, counter) == 0)
        return 0;
    id_out->player_id = counter[1];
    counter[1] = counter[1] + 1;
    if (cdb_write_record(0, 0, counter) == 0)
        return 0;
    cdb_put_player(id_out);
    r = cdb_iter_begin_tierdef(&cursor, &def);
    while (r != 0) {
        if (def.unlocked_by_default != 0)
            cdb_ensure_unlocked(id_out->player_id, def.id);
        r = cdb_iter_next_tierdef(&cursor, &def);
    }
    return 1;
}

/* 0x452380 */
int cdb_ensure_unlocked(int player, int defid)
{
    CdbUnlocked rec;

    if (cdb_find_unlocked(&player, &defid, 0, &rec) == 0) {
        rec.player_id = player;
        rec.tierdef_id = defid;
        return cdb_put_unlocked(&rec);
    }
    return 1;
}

/* delete every opponent entity saved in the tier record's grid (entries 1..num_racers of the current circuit) */
/* 0x4523d0 */
int cdb_purge_tier_entities(CdbTier *tier_rec)
{
    CdbCircDef circ;
    CdbTierDef def;
    int i;

    if (tier_rec->current_circuit != -1) {
        if (cdb_find_tierdef(&tier_rec->tierdef_id, 0, &def) == 0)
            return 0;
        if (cdb_find_circdef(def.circdef_ids + tier_rec->current_circuit, 0, &circ) == 0)
            return 0;
        for (i = 0; i < circ.num_racers; i++)
            cdb_delete_player_everywhere(tier_rec->racers[i + 1].entity_id);
    }
    return 1;
}

/* 0x452480 */
int cdb_init_trophy_record(CdbTrophy *rec, int player, int key2)
{
    memset(rec, -1, 0xac);
    memset(rec->unk_80, 0, 0x14);
    memset(rec->attempts, 0, 0x14);
    rec->unk_94 = 0;
    rec->unk_98 = 0;
    rec->unk_30 = 0;
    rec->unk_38 = -1;
    rec->unk_40 = 0;
    rec->unk_3c = -1;
    rec->score_sum_win = 0.0f;
    rec->score_sum_other = 0.0f;
    rec->win_count = 0;
    rec->other_count = 0;
    rec->player_id = player;
    rec->tierdef_id = key2;
    return key2;    /* original leaves key2 in EAX */
}

/* 0x452560 */
void cdb_init_trophy_record_fwd(int *rec, int a, int b)
{
    cdb_init_trophy_record((CdbTrophy *)rec, a, b);
}

/* record a race result (result 0 = win) for circuit idx of the player's Trophy record; a win flags the opponent
   car record, a loss deletes the current race car record */
/* 0x452590 */
int cdb_record_trophy_result(int player, int key2, int idx, int a, int result, float score)
{
    CdbPlayer pl;
    CdbTrophy tr;
    CdbCar car;
    int found;

    cdb_find_player(&player, 0, &pl);
    found = cdb_find_trophy(&player, &key2, 0, &tr);
    if (found == 0) {
        cdb_init_trophy_record(&tr, player, key2);
        if (cdb_put_trophy(&tr) == 0)
            return 0;
    }
    tr.unk_3c = cdb_get_trophy_best(player, key2);
    tr.unk_34 = idx;
    tr.attempts[idx] = tr.attempts[idx] + 1;
    if (tr.best_result[idx] == -1 || result <= tr.best_result[idx]) {
        tr.best_result[idx] = result;
        tr.best_aux[idx] = a;
    }
    tr.last_result[idx] = result;
    tr.last_aux[idx] = a;
    if (result == 0) {
        tr.score_sum_win = tr.score_sum_win + score;
        tr.win_count = tr.win_count + 1;
        cdb_find_car(&g_racer_setups[1].cdb_key, NULL, 0, &car);
        car.player_id = player;
        car.flags = car.flags | 1;
        cdb_put_car(&car);
    } else {
        tr.score_sum_other = tr.score_sum_other + score;
        tr.other_count = tr.other_count + 1;
        cdb_delete_records(1, &player, &g_cur_carid);
    }
    cdb_build_car_list();
    cdb_put_trophy(&tr);
    tr.unk_40 = 0;
    if (tr.unk_30 == 0 && cdb_get_trophy_best(player, key2) != -1)
        tr.unk_40 = 1;
    if (cdb_put_trophy(&tr) == 0)
        return 0;
    return 1;
}

/* same as cdb_record_trophy_result without the car record handling; adds score to the per-circuit sum */
/* 0x452750 */
int cdb_record_trophy_result_simple(int player, int key2, int idx, int a, int result, float score)
{
    CdbTrophy tr;
    int found;

    found = cdb_find_trophy(&player, &key2, 0, &tr);
    if (found == 0) {
        cdb_init_trophy_record(&tr, player, key2);
        if (cdb_put_trophy(&tr) == 0)
            return 0;
    }
    tr.unk_3c = cdb_get_trophy_best(player, key2);
    tr.unk_34 = idx;
    tr.attempts[idx] = tr.attempts[idx] + 1;
    if (tr.best_result[idx] == -1 || result <= tr.best_result[idx]) {
        tr.best_result[idx] = result;
        tr.best_aux[idx] = a;
    }
    tr.last_result[idx] = result;
    tr.last_aux[idx] = a;
    ((float *)tr.unk_80)[idx] = ((float *)tr.unk_80)[idx] + score;
    *(float *)&tr.unk_94 = *(float *)&tr.unk_94 + score;
    cdb_put_trophy(&tr);
    tr.unk_40 = 0;
    if (tr.unk_30 == 0 && cdb_get_trophy_best(player, key2) != -1)
        tr.unk_40 = 1;
    if (cdb_put_trophy(&tr) == 0)
        return 0;
    return 1;
}

/* 0x452880 */
void cdb_clear_pending_state(void)
{
    g_pend_circuit = 0;
    g_cdb_pending_178 = -1;
    g_cdb_pending_17c = -1;
    g_cdb_pending_180 = -1;
    g_cdb_pending_184 = -1;
    g_cdb_pending_188 = -1;
    g_cdb_pending_18c = -1;
    g_cdb_pending_flag = 0;
}

/* 0x4528c0 */
void cdb_set_pending_ab(int a, int b)
{
    g_cdb_pending_flag = 1;
    g_pend_circuit = a;
    g_cdb_pending_178 = b;
}

/* 0x4528f0 */
void cdb_set_pending_184(int a)
{
    g_cdb_pending_flag = 1;
    g_cdb_pending_184 = a;
}

/* 0x452910 */
void cdb_set_pending_cd(int a, int b)
{
    g_cdb_pending_flag = 1;
    g_cdb_pending_17c = a;
    g_cdb_pending_180 = b;
}

/* 0x452940 */
void cdb_set_pending_f(int a)
{
    g_cdb_pending_flag = 1;
    g_cdb_pending_18c = a;
}

/* 0x452960 */
void cdb_set_pending_e(int a)
{
    g_cdb_pending_flag = 1;
    g_cdb_pending_188 = a;
}

/* best result of circuit idx (tierdef id = `unused`), clamped to 3 for kind 0 records; -1 if none */
/* 0x452980 */
int cdb_get_trophy_clamped_value(int player, int unused, int idx)
{
    CdbCircDef circ;
    CdbTrophy tr;
    CdbTierDef def;
    int v;

    if (cdb_find_trophy(&player, &unused, 0, &tr) == 0)
        return -1;
    if (tr.best_result[idx] == -1)
        return -1;
    v = tr.best_result[idx];
    cdb_find_tierdef(&unused, 0, &def);
    cdb_find_circdef(def.circdef_ids + idx, 0, &circ);
    if (cdb_get_record_kind(&circ) == 0) {
        if (v < 3)
            return v;
    } else if (v == 0) {
        return 0;
    }
    return 3;
}

/* 0x452a60 */
int cdb_get_trophy_pair(int player, int unused, int idx, int *val_out, int *count_out)
{
    CdbCircDef circ;
    CdbTrophy tr;
    CdbTierDef def;

    *count_out = -1;
    *val_out = -1;
    if (cdb_find_trophy(&player, &unused, 0, &tr) != 0 && tr.best_result[idx] != -1) {
        *count_out = tr.best_result[idx];
        *val_out = tr.best_aux[idx];
        cdb_find_tierdef(&unused, 0, &def);
        cdb_find_circdef(def.circdef_ids + idx, 0, &circ);
        if (cdb_get_record_kind(&circ) == 0)
            return 1;
        if (*count_out == 0)
            return 1;
    }
    return 0;
}

/* 0x452b40 */
int cdb_get_trophy_pair_simple(int player, int unused, int idx, int *val_out, int *count_out)
{
    CdbTrophy tr;

    if (cdb_find_trophy(&player, &unused, 0, &tr) == 0)
        return 0;
    if (tr.last_result[idx] == -1)
        return 0;
    *count_out = tr.last_result[idx];
    *val_out = tr.last_aux[idx];
    return 1;
}

/* 1 if the tierdef exists and every circuit of the trophy record has a result */
/* 0x452bb0 */
int cdb_tier_slots_all_set(CdbTrophy *rec)
{
    CdbTierDef def;
    int i;

    if (cdb_find_tierdef(&rec->tierdef_id, 0, &def) == 0)
        return 0;
    for (i = 0; i < def.circuit_count; i++) {
        if (rec->best_result[i] == -1)
            return 0;
    }
    return 1;
}

/* worst (max) result over the circuits of the tierdef for kind 0 circuits; -1 if any is missing or a
   non-zero kind circuit was not won */
/* 0x452c20 */
int cdb_get_trophy_best(int player, int tierdef)
{
    CdbCircDef circ;
    CdbTrophy tr;
    CdbTierDef def;
    int best, i;

    if (cdb_find_tierdef(&tierdef, 0, &def) == 0)
        return -1;
    if (cdb_find_trophy(&player, &tierdef, 0, &tr) == 0)
        return -1;
    best = 0;
    for (i = 0; i < def.circuit_count; i++) {
        cdb_find_circdef(def.circdef_ids + i, 0, &circ);
        if (tr.best_result[i] == -1)
            return -1;
        if (cdb_get_record_kind(&circ) == 0) {
            if (best < tr.best_result[i])
                best = tr.best_result[i];
        } else if (tr.best_result[i] != 0) {
            return -1;
        }
    }
    return best;
}

/* cell [a*0x80 + b*0x10 + c] of the current player's Tiers record `tier`; -1 if missing */
/* 0x452d30 */
int cdb_get_tier_cell(int tier, int a, int b, int c)
{
    CdbTier rec;

    if (tier < 0)
        return -1;
    if (cdb_find_tier(&g_player_id, &tier, 0, &rec) == 0)
        return -1;
    return rec.cells[b * 0x10 + a * 0x80 + c];
}

/* per column (0..num_racers) sum of the scores of the events of circuit idx into out[col*2] (out[col*2+1] = col) */
/* 0x452da0 */
int cdb_sum_tier_scores(CdbTier *tier_rec, int idx, int *out, int *max_out, int limit)
{
    CdbCircDef circ;
    CdbTierDef def;
    int key, ev, col, events;
    int *o = out;
    int *slot;
    int i;

    for (i = 0; i < 8; i++)
        o[i * 2] = 0;
    if (cdb_find_tierdef(&tier_rec->tierdef_id, 0, &def) == 0)
        return 0;
    if (def.circuit_count <= idx)
        return 0;
    key = def.circdef_ids[idx];
    if (cdb_find_circdef(&key, 0, &circ) == 0)
        return 0;
    if (tier_rec->cells[idx * 0x80] == -1)
        return 0;
    if (max_out != NULL)
        *max_out = circ.num_racers;
    if (limit == -1)
        events = circ.event_count;
    else
        events = limit + 1;
    ev = 0;
    while (ev < events && tier_rec->cells[idx * 0x80 + ev * 0x10] != -1) {
        col = 0;
        while (col < circ.num_racers + 1 && tier_rec->cells[idx * 0x80 + ev * 0x10 + col] != -1) {
            slot = &o[col * 2];
            if (circ.kind == 2)
                *slot = *slot + (tier_rec->cells[idx * 0x80 + ev * 0x10 + col] == 0);
            else
                *slot = *slot + (&DAT_005b87f8)[tier_rec->cells[idx * 0x80 + ev * 0x10 + col]];
            o[col * 2 + 1] = col;
            col++;
        }
        ev++;
    }
    return 1;
}

/* qsort comparator on the first dword, descending */
/* 0x452f80 */
int cdb_compare_int_desc(int *a, int *b)
{
    if (*a == *b)
        return 0;
    if (*b < *a)
        return -1;
    return 1;
}

/* rank (ties share the rank) of column col by cdb_sum_tier_scores of circuit idx */
/* 0x452fd0 */
int cdb_rank_tier_score(CdbTier *tier_rec, int idx, int col, int *rank_out)
{
    int pairs[16];
    int maxr, rank, i;

    memset(pairs, 0, 0x40);
    *rank_out = -1;
    if (cdb_sum_tier_scores(tier_rec, idx, pairs, &maxr, -1) != 0) {
        nfs4_qsort(pairs, maxr + 1, 8, (int (*)(const void *, const void *))cdb_compare_int_desc);
        rank = 0;
        for (i = 0; i < maxr + 1; i++) {
            if (i != 0 && pairs[i * 2] != pairs[i * 2 - 2])
                rank = i;
            if (pairs[i * 2 + 1] == col) {
                *rank_out = rank;
                return 1;
            }
        }
    }
    return 0;
}

/* 0x453090 */
int cdb_get_record_kind(CdbCircDef *rec)
{
    return rec->kind;
}

/* first event slot of the tier's current circuit whose cell is still -1; -1 if none */
/* 0x4530b0 */
int cdb_find_free_tier_slot(CdbTier *tier_rec)
{
    CdbCircDef circ;
    CdbTierDef def;
    int key, i;

    if (tier_rec->current_circuit != -1) {
        if (cdb_find_tierdef(&tier_rec->tierdef_id, 0, &def) != 0 && tier_rec->current_circuit < def.circuit_count) {
            key = def.circdef_ids[tier_rec->current_circuit];
            if (cdb_find_circdef(&key, 0, &circ) != 0) {
                for (i = 0; i < circ.event_count; i++) {
                    if (tier_rec->cells[tier_rec->current_circuit * 0x80 + i * 0x10] == -1)
                        return i;
                }
            }
        }
    }
    return -1;
}

/* append to the stream: u16 0x50 + car+0xa74 (0x50), u16 0x28 + car+0x558 (0x28), u32 size, blob */
/* 0x453170 */
int cdb_write_tmp_stream(void *fp, int idx, void *data, int size)
{
    Car *car;
    int v;

    fseek(fp, 0, 2);
    car = g_car_ptrs_all[idx];
    v = 0x50;
    if (fwrite(&v, 2, 1, fp) == 1 && fwrite((char *)car + 0xa74, 0x50, 1, fp) == 1) {
        v = 0x28;
        if (fwrite(&v, 2, 1, fp) == 1 && fwrite((char *)car + 0x558, 0x28, 1, fp) == 1
            && fwrite(&size, 4, 1, fp) == 1) {
            if (size != 0 && fwrite(data, size, 1, fp) != 1)
                return 0;
            return 1;
        }
    }
    return 0;
}

/* 0x453270 */
int cdb_save_tmp_file(int id, void *data, int size)
{
    char path[300];
    char *p;
    FILE *fp;
    int r;

    cdb_build_table_path(0, path);
    p = strrchr(path, '\\');
    sprintf(p + 1, "%d.tmp", id);
    fp = nfs4_fopen(path, "wb");
    if (fp == NULL)
        return 0;
    r = cdb_write_tmp_stream(fp, id, data, size);
    fclose(fp);
    if (r == 0)
        return 0;
    return 1;
}

/* mirror of cdb_write_tmp_stream: buf80/buf40 receive the two fixed blocks, data/size the heap blob */
/* 0x453310 */
int cdb_read_tmp_stream(void *fp, void **data, unsigned int *size, char *buf80, char *buf40)
{
    unsigned int sz;
    char *blob;
    short h;

    if (fread(&h, 2, 1, fp) == 1 && h == 0x50 && fread(buf80, 0x50, 1, fp) == 1
        && fread(&h, 2, 1, fp) == 1 && h == 0x28 && fread(buf40, 0x28, 1, fp) == 1
        && fread(&sz, 4, 1, fp) == 1) {
        blob = NULL;
        if (sz == 0) {
store:
            *size = sz;
            *data = blob;
            return 1;
        }
        blob = mem_alloc("", sz, 0x10);
        if (blob != NULL) {
            if (fread(blob, sz, 1, fp) == 1)
                goto store;
            mem_free(blob);
        }
    }
    return 0;
}

/* 0x453430 */
int cdb_load_tmp_file(int id, void **data, unsigned int *size, char *buf80, char *buf40)
{
    char path[300];
    char *p;
    FILE *fp;
    int r;

    *size = 0;
    *data = NULL;
    cdb_build_table_path(0, path);
    p = strrchr(path, '\\');
    sprintf(p + 1, "%d.tmp", id);
    fp = nfs4_fopen(path, "rb");
    if (fp != NULL) {
        r = cdb_read_tmp_stream(fp, data, size, buf80, buf40);
        fclose(fp);
        if (r != 0)
            return 1;
    }
    return 0;
}

/* 0x4534e0 */
int cdb_get_const_25000(void)
{
    return 25000;
}

/* bucket (0,1,2) of the s1_c1 mam value against two double thresholds */
/* 0x4534f0 */
int cdb_classify_mam_s1_c1(CdbCircDef *obj)
{
    CC_F32 float v;
    int r;

    v = cdb_get_mam_scaled_s1_c1(obj);
    if (v < DAT_00593553) {
        r = 0;
    } else {
        if (v < DAT_0059355b)
            return 1;
        r = 2;
    }
    return r;
}

/* 0x453550 */
char *cdb_get_mam_class_text(CdbCircDef *obj)
{
    int c;

    c = cdb_classify_mam_s1_c1(obj);
    return text_get((&DAT_005b0798)[c]);
}

/* 0x453580 */
char *cdb_get_indexed_text(int idx)
{
    return text_get((&DAT_005b0788)[idx]);
}

/* read the 12-byte header (magic, ?, recsize) of the table file; a short read rebuilds the file (tables 0-4) */
/* 0x4535a0 */
int cdb_read_table_header(int table, int *magic, int *recsize)
{
    FILE *fp;

    fp = TABLE_FP(table);
    if (fp == NULL)
        return 0;
    for (;;) {
        fseek(fp, 0, 0);
        if (fread((&g_cdb_hdr_buf), 0xc, 1, fp) == 1) {
            *magic = (&g_cdb_hdr_buf)[0];
            *recsize = (&g_cdb_hdr_buf)[2];
            return 1;
        }
        if (table == 5 || table == 6)
            break;
        if (cdb_reset_table_file(table) == 0)
            return 0;
    }
    return 0;
}

/* 0x453660 */
int cdb_write_record(int table, int index, int *rec)
{
    FILE *fp;

    cdb_cache_store(table, index, (CdbCar *)rec);
    fp = TABLE_FP(table);
    if (fp != NULL && cdb_seek_record(table, index) != 0 && fwrite(rec, g_cdb_table_recsize[table], 1, fp) == 1)
        return 1;
    return 0;
}

/* 0x4536f0 */
int cdb_read_record(int table, int index, int *rec)
{
    FILE *fp;

    if (cdb_cache_lookup(table, index, (CdbCar *)rec) != 0)
        return 1;
    fp = TABLE_FP(table);
    if (fp != NULL && cdb_seek_record(table, index) != 0 && fread(rec, g_cdb_table_recsize[table], 1, fp) == 1)
        return 1;
    return 0;
}

/* 0x453790 */
int cdb_seek_record(int table, int index)
{
    int recsize;
    FILE *fp;

    recsize = g_cdb_table_recsize[table];
    fp = TABLE_FP(table);
    if (fp == NULL)
        return 0;
    fseek(fp, index * recsize, 0);
    return 1;
}

/* truncate the table file and write a fresh header (magic, 1, recsize); table 1 also deletes all .DAM files */
/* 0x453800 */
int cdb_reset_table_file(int table)
{
    char path[300];
    int *buf;
    FILE *fp;
    char *name;

    buf = g_cdb_table_buf_ptrs[table];
    memset(buf, 0, g_cdb_table_recsize[table]);
    buf[0] = *(&g_cdb_table_magic)[table];
    buf[2] = g_cdb_table_recsize[table];
    buf[1] = 1;
    fp = TABLE_FP(table);
    if (fp != NULL) {
        nfs4_chsize(FILE_HANDLE(fp), 0);
        if (table == 1) {
            sprintf(path, "%sDB\\*.DAM", main_get_dir_string(1));
            name = cardb_find_first_file(path);
            while (name != NULL) {
                sprintf(path, "%sDB\\%s", main_get_dir_string(1), name);
                nfs4_unlink(path);
                name = cardb_find_next_file();
            }
        }
        if (cdb_seek_record(table, 0) != 0 && fwrite(buf, g_cdb_table_recsize[table], 1, fp) == 1)
            return 1;
    }
    return 0;
}
