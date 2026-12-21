/* seg066: car database (cardb_*). Original module between cr_garag.c and feflag.c. */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>
#include "plat_io.h"
#include <sys/stat.h>

/* ---- globals without a name in nfs4_globals.h ---- */

/* Win32 calls through the original's import table (FIND_*_IAT of plat_sys.h, as seg232.c) */
#define INVALID_H ((void *)-1)

/* (head, tail) pair of a car sublist: passed by value on the stack, returned through the hidden pointer in ESI */
typedef struct CardbPair {
    CarRecord *head;
    CarRecord *tail;
} CardbPair;
CardbPair cardb_list_insert_sorted(CardbPair list, CarRecord *node);
CardbPair cardb_list_concat(CardbPair a, CardbPair b);
CardbPair cardb_list_find_tail(CarRecord *head);
CardbPair cardb_list_extract_flag10(void);
CardbPair cardb_list_extract_class_ff(void);
CardbPair cardb_list_extract_rest(void);

/* deletes (and reports) the marker file dir\exist.nam: 1 if it could be opened */
/* 0x4718a0 */
int cardb_consume_exist_marker(char *dir)
{
    char path[300];
    FILE *f;

    strcpy(path, dir);
    fe_path_add_backslash(path);
    strcat(path, "exist.nam");
    f = nfs4_fopen(path, "wb");   /* the original opens it for writing */
    if (f == NULL)
        return 0;
    fclose(f);
    nfs4_unlink(path);
    return 1;
}

/* out_name = first "Pnnn" for which dir\Pnnn\exist.nam can be consumed no more */
/* 0x471950 */
void cardb_find_free_slot_name(char *dir, char *out_name)
{
    char path[300];
    int i = 0;
    int r;

    do {
        sprintf(out_name, "P%03d", i);
        i++;
        strcpy(path, dir);
        fe_path_add_backslash(path);
        strcat(path, out_name);
        r = cardb_consume_exist_marker(path);
    } while (r != 0);
}

/* name of the next free user car folder under <game dir>\Cars */
/* 0x471a10 */
void cardb_alloc_user_car_dir_name(char *out_name)
{
    char path[300];

    strcpy(path, main_get_dir_string(1));
    fe_path_add_backslash(path);
    strcat(path, "Cars");
    fe_path_add_backslash(path);
    cardb_find_free_slot_name(path, out_name);
}

/* first subdirectory (not "." / "..") of dir, name in the static find buffer; NULL at the end */
/* 0x471ab0 */
char *cardb_find_first_subdir(char *dir)
{
    char path[300];
    int done;

    strcpy(path, dir);
    fe_path_add_backslash(path);
    strcat(path, "*.*");
    g_cardb_subdir_find_handle = FIND_FIRST_IAT(path, &g_cardb_subdir_find_data);
    if (g_cardb_subdir_find_handle != INVALID_H) {
        done = 0;
        while (done == 0) {
            if (((*(unsigned int *)&g_cardb_subdir_find_data) & 0x10) != 0 && strcmp(".", (&g_subdir_name)) != 0 && strcmp("..", (&g_subdir_name)) != 0)
                return (&g_subdir_name);
            done = (FIND_NEXT_IAT(g_cardb_subdir_find_handle, &g_cardb_subdir_find_data) == 0);
        }
        FIND_CLOSE_IAT(g_cardb_subdir_find_handle);
    }
    g_cardb_subdir_find_handle = NULL;
    return NULL;
}

/* next subdirectory of the search started by cardb_find_first_subdir */
/* 0x471bf0 */
char *cardb_find_next_subdir(void)
{
    if (g_cardb_subdir_find_handle == NULL)
        return NULL;
    do {
        if (FIND_NEXT_IAT(g_cardb_subdir_find_handle, &g_cardb_subdir_find_data) == 0) {
            FIND_CLOSE_IAT(g_cardb_subdir_find_handle);
            g_cardb_subdir_find_handle = NULL;
            return NULL;
        }
    } while (((*(unsigned int *)&g_cardb_subdir_find_data) & 0x10) == 0 || strcmp(".", (&g_subdir_name)) == 0 || strcmp("..", (&g_subdir_name)) == 0);
    return (&g_subdir_name);
}

/* first plain file (not a directory) of dir, name in the static find buffer; NULL at the end */
/* 0x471c90 */
char *cardb_find_first_file(char *dir)
{
    char path[300];
    int done;

    strcpy(path, dir);
    fe_path_add_backslash(path);
    strcat(path, "*.*");
    g_cardb_file_find_handle = FIND_FIRST_IAT(path, &g_cardb_file_find_data);
    if (g_cardb_file_find_handle != INVALID_H) {
        done = 0;
        while (done == 0) {
            if (((*(unsigned int *)&g_cardb_file_find_data) & 0x10) == 0)
                return (&g_file_name);
            done = (FIND_NEXT_IAT(g_cardb_file_find_handle, &g_cardb_file_find_data) == 0);
        }
        FIND_CLOSE_IAT(g_cardb_file_find_handle);
    }
    g_cardb_file_find_handle = NULL;
    return NULL;
}

/* next plain file of the search started by cardb_find_first_file */
/* 0x471da0 */
char *cardb_find_next_file(void)
{
    if (g_cardb_file_find_handle == NULL)
        return NULL;
    do {
        if (FIND_NEXT_IAT(g_cardb_file_find_handle, &g_cardb_file_find_data) == 0) {
            FIND_CLOSE_IAT(g_cardb_file_find_handle);
            g_cardb_file_find_handle = NULL;
            return NULL;
        }
    } while (((*(unsigned int *)&g_cardb_file_find_data) & 0x10) != 0);
    return (&g_file_name);
}

/* deletes every file of dir and then the directory itself (the original returns a stray EBX) */
/* 0x471e10 */
void cardb_delete_dir(char *dir)
{
    char path[300];
    char *name;

    name = cardb_find_first_file(dir);
    while (name != NULL) {
        strcpy(path, dir);
        fe_path_add_backslash(path);
        strcat(path, name);
        nfs4_chmod(path, 0x180);
        nfs4_unlink(path);
        name = cardb_find_next_file();
    }
    nfs4_chmod(dir, 0x180);
    nfs4_rmdir(dir);
}

/* *it = head of the car list; the first record or NULL */
/* 0x471ee0 */
CarRecord *cardb_list_begin(CarRecord **it)
{
    *it = g_cardb_car_list;
    if (*it == NULL)
        return NULL;
    return *it;
}

/* *it = next record; NULL at the end */
/* 0x471f20 */
CarRecord *cardb_list_next(CarRecord **it)
{
    if (*it == NULL)
        return NULL;
    *it = (*it)->next;
    if (*it == NULL)
        return NULL;
    return *it;
}

/* list head, also stored in the global cursor */
/* 0x471f70 */
CarRecord *cardb_list_begin_global(void)
{
    CarRecord *r = g_cardb_car_list;

    if (g_cardb_car_list == NULL)
        r = NULL;
    g_cardb_list_cursor = g_cardb_car_list;
    return r;
}

/* advances the global cursor */
/* 0x471f90 */
CarRecord *cardb_list_next_global(void)
{
    if (g_cardb_list_cursor == NULL) {
        g_cardb_list_cursor = NULL;
    } else {
        g_cardb_list_cursor = g_cardb_list_cursor->next;
        if (g_cardb_list_cursor == NULL)
            return NULL;
    }
    return g_cardb_list_cursor;
}

/* predecessor of node in the list (NULL if node is the head or not in the list) */
/* 0x471fc0 */
CarRecord *cardb_list_find_prev(CarRecord *node)
{
    CarRecord *p;

    p = cardb_list_begin_global();
    while (1) {
        if (p == NULL)
            return NULL;
        if (p->next == node)
            break;
        p = cardb_list_next_global();
    }
    return p;
}

/* appends node at the end of the list; an empty list gets node as head (node->next is then left alone) */
/* 0x472000 */
void cardb_list_append(CarRecord *node)
{
    CarRecord *cur;
    CarRecord *tail;
    CarRecord *head;

    cur = cardb_list_begin_global();
    head = node;
    tail = cur;
    if (cur != NULL) {
        while (cur != NULL) {
            tail = cur;
            cur = cardb_list_next_global();
        }
        tail->next = node;
        node->next = NULL;
        head = g_cardb_car_list;
    }
    g_cardb_car_list = head;
}

/* number of cars (set by cardb_count_list) */
/* 0x472060 */
int cardb_get_count(void)
{
    return g_cardb_car_count;
}

/* counts the list and stores the count */
/* 0x472070 */
int cardb_count_list(void)
{
    CarRecord *it;
    CarRecord *r;
    int n = 0;

    r = cardb_list_begin(&it);
    while (r != NULL) {
        n++;
        r = cardb_list_next(&it);
    }
    g_cardb_car_count = n;
    return n;
}

/* removes node from the list */
/* 0x4720b0 */
void cardb_list_unlink(CarRecord *node)
{
    CarRecord *p;

    p = g_cardb_car_list;
    if (g_cardb_car_list == node) {
        g_cardb_car_list = node->next;
    } else {
        for (; p != NULL; p = p->next) {
            if (p->next == node) {
                p->next = node->next;
                return;
            }
        }
    }
}

/* inserts node into the (head, tail) list sorted by name (strcmp of the +0x10 strings); new tail if appended */
/* 0x472110 */
CardbPair cardb_list_insert_sorted(CardbPair list, CarRecord *node)
{
    CarRecord **pp;
    CarRecord *cur;

    node->next = NULL;
    if (list.head == NULL) {
        list.head = node;
        list.tail = node;
        return list;
    }
    pp = &list.head;
    while (1) {
        cur = *pp;
        if (cur == NULL)
            return list;
        if (strcmp(node->name, cur->name) < 0) {
            node->next = cur;
            *pp = node;
            return list;
        }
        if (cur->next == NULL) {
            node->next = NULL;
            list.tail->next = node;
            list.tail = node;
            return list;
        }
        pp = &cur->next;
    }
}

/* joins two (head, tail) lists: a.tail->next = b.head */
/* 0x4721b0 */
CardbPair cardb_list_concat(CardbPair a, CardbPair b)
{
    if (a.head == NULL)
        return b;
    if (b.head != NULL) {
        a.tail->next = b.head;
        a.tail = b.tail;
    }
    return a;
}

/* (head, tail) of the list starting at head; tail is uninitialised (here NULL) for an empty list */
/* 0x472200 */
CardbPair cardb_list_find_tail(CarRecord *head)
{
    CardbPair r;
    CarRecord *p;

    r.head = head;
    r.tail = NULL;
    p = head;
    while (p != NULL) {
        if (p->next == NULL) {
            r.tail = p;
            break;
        }
        p = p->next;
    }
    return r;
}

/* moves the records with flag 0x10 out of the global list into a name-sorted list */
/* 0x472250 */
CardbPair cardb_list_extract_flag10(void)
{
    CardbPair out;
    CarRecord *cur;
    CarRecord *next;

    out.head = NULL;
    out.tail = NULL;
    cur = g_cardb_car_list;
    while (cur != NULL) {
        next = cur->next;
        if ((cur->flags & 0x10) != 0) {
            cardb_list_unlink(cur);
            out = cardb_list_insert_sorted(out, cur);
            next = g_cardb_car_list;   /* the walk restarts at the head */
        }
        cur = next;
    }
    return out;
}

/* moves the records with class 0xff out of the global list into a name-sorted list */
/* 0x4722d0 */
CardbPair cardb_list_extract_class_ff(void)
{
    CardbPair out;
    CarRecord *cur;
    CarRecord *next;

    out.head = NULL;
    out.tail = NULL;
    cur = g_cardb_car_list;
    while (cur != NULL) {
        next = cur->next;
        if (cur->class_id == 0xff) {
            cardb_list_unlink(cur);
            out = cardb_list_insert_sorted(out, cur);
            next = g_cardb_car_list;
        }
        cur = next;
    }
    return out;
}

/* moves the records with class != 0xff and flags 0x10 and 8 clear into a name-sorted list */
/* 0x472360 */
CardbPair cardb_list_extract_rest(void)
{
    CardbPair out;
    CarRecord *cur;
    CarRecord *next;

    out.head = NULL;
    out.tail = NULL;
    cur = g_cardb_car_list;
    while (cur != NULL) {
        next = cur->next;
        if (cur->class_id != 0xff && (cur->flags & 0x10) == 0 && (cur->flags & 8) == 0) {
            cardb_list_unlink(cur);
            out = cardb_list_insert_sorted(out, cur);
            next = g_cardb_car_list;
        }
        cur = next;
    }
    return out;
}

/* sorts the car list: rest (by name), then flag 0x10 cars, then class 0xff cars, then what remains */
/* 0x472400 */
void cardb_sort_list(void)
{
    CardbPair rest, f10, cff, left, acc;

    cardb_clear_index_cache();
    if (g_cardb_car_list != NULL) {
        rest = cardb_list_extract_rest();
        f10 = cardb_list_extract_flag10();
        acc = cardb_list_concat(rest, f10);
        cff = cardb_list_extract_class_ff();
        acc = cardb_list_concat(acc, cff);
        left = cardb_list_find_tail(g_cardb_car_list);
        acc = cardb_list_concat(acc, left);
        g_cardb_car_list = acc.head;
    }
}

/* car stat byte (levels 0..3, stats 0..4) scaled by 0.05; 0 if the car is missing */
/* 0x4724c0 */
float cardb_get_stat_scaled(int car, int level, int stat)
{
    CarRecord *rec;
    CC_F32 float v;

    rec = cardb_get_by_index(car);
    if (rec == NULL) {
        v = 0.0f;
    } else {
        if (stat > 4)
            return 0.0f;
        v = rec->stats[level + stat * 4] * 0.05;
    }
    return v;
}

/* stat 4 of the car at the given level */
/* 0x472530 */
float cardb_get_stat4_scaled(int car, int level)
{
    CC_F32 float v;

    v = cardb_get_stat_scaled(car, level, 4);
    return v;
}

/* level 0 value of a stat */
/* 0x472560 */
float cardb_get_level0_stat_scaled(int car, int stat)
{
    CC_F32 float v;

    v = cardb_get_stat_scaled(car, 0, stat);
    return v;
}

/* display name: ids 500..599 and 50..499 have fixed tables; otherwise the record name (no NULL check) */
/* 0x472590 */
char *cardb_get_display_name(int car)
{
    CarRecord *rec;

    if (car >= 500 && car < 600)
        return (&DAT_005b26c4)[car];
    if (car >= 0x32 && car < 500)
        return &DAT_005b2e28;
    rec = cardb_get_by_index(car);
    return rec->name;
}

/* second name string (+0x315), NULL for a missing car */
/* 0x4725f0 */
char *cardb_get_alt_name(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (rec != NULL)
        return rec->alt_name;
    return NULL;
}

/* art directory path: "<dir 12>Art" or the car dir for flag 4 cars; -1 if the car is missing */
/* 0x472620 */
int cardb_build_art_dir_path(int car, char *out)
{
    CarRecord *rec;

    *out = '\0';
    rec = cardb_get_by_index(car);
    if (rec == NULL)
        return -1;
    if (cardb_flag_0x04(car) == 0)
        sprintf(out, "%sArt", main_get_dir_string(0xc));
    else
        cardb_build_car_dir_path(car, out);
    return 0;
}

/* car directory path: "%sCars\%s" with dir 1, or "%s%s" with dir 4 for plain stock cars; -1 if missing */
/* 0x472690 */
int cardb_build_car_dir_path(int car, char *out)
{
    CarRecord *rec;
    char *folder;
    char *dir;
    char *fmt;

    *out = '\0';
    rec = cardb_get_by_index(car);
    if (rec == NULL)
        return -1;
    if (cardb_flag_0x04(car) == 0 && (rec->flags & 8) == 0) {
        folder = cardb_get_folder_name(car);
        dir = main_get_dir_string(4);
        fmt = &DAT_005944d3;   /* "%s%s" */
    } else {
        folder = cardb_get_folder_name(car);
        dir = main_get_dir_string(1);
        fmt = "%sCars\\%s";
    }
    sprintf(out, fmt, dir, folder);
    return 0;
}

/* folder name (+0x110); without a record the fixed tables by id range */
/* 0x472720 */
char *cardb_get_folder_name(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (rec != NULL)
        return rec->folder_name;
    if (car < 500)
        return (&DAT_005b2d80)[car];
    if (car < 600)
        return (&DAT_005b26b4)[car];
    return NULL;
}

/* one of four constant strings by record presence and id range */
/* 0x472780 */
char *cardb_get_path_suffix(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (rec != NULL)
        return &DAT_005944d8;
    if (car >= 0x32 && car < 500)
        return &DAT_005944dc;
    if (car >= 500 && car < 600)
        return &DAT_005944e0;
    return &DAT_005944e4;
}

/* car dir path + "\" + suffix + ".VIV" */
/* 0x4727e0 */
void cardb_build_car_file_path(int car, char *out)
{
    char *suffix;

    cardb_get_by_index(car);
    *out = '\0';
    cardb_build_car_dir_path(car, out);
    fe_path_add_backslash(out);
    suffix = cardb_get_path_suffix(car);
    strcat(out, suffix);
    strcat(out, ".VIV");
}

/* car directory path */
/* 0x472880 */
void cardb_get_car_dir_path(int car, char *out)
{
    cardb_get_by_index(car);
    *out = '\0';
    cardb_build_car_dir_path(car, out);
}

/* address of the dimension vector (+0x3ac), no NULL check */
/* 0x4728b0 */
float *cardb_get_color_table_ptr(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->fce_dims;
}

/* 0x4728d0 */
int cardb_get_field_320(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->unk_320;
}

/* 0x472900 */
int cardb_get_field_320_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_get_field_320(idx);
}

/* pointer to the car id (+0x31c) */
/* 0x472920 */
int *cardb_get_id_ptr(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return &rec->id;
}

/* 0x472940 */
int cardb_is_flag40_or_flag4_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    if (cardb_flag_0x40(idx) == 0 && cardb_flag_0x04(idx) == 0)
        return 0;
    return 1;
}

/* 0x472980 */
int cardb_is_flag40_or_flag4_by_id_val(int id)
{
    int local = id;

    return cardb_is_flag40_or_flag4_by_id(&local);
}

/* 0x4729a0 */
int cardb_is_flag20_and_not_flag10(int car)
{
    CarRecord *rec;

    if (cardb_flag_0x10(car) != 0)
        return 0;
    rec = cardb_get_by_index(car);
    return rec->flags & 0x20;
}

/* 0x4729e0 */
int cardb_is_flag20_and_not_flag10_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_is_flag20_and_not_flag10(idx);
}

/* 0x472a00 */
int cardb_flag_0x400(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x400;
}

/* 0x472a30 */
int cardb_flag_0x400_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x400(idx);
}

/* 0x472a50 */
int cardb_flag_0x800(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x800;
}

/* 0x472a80 */
int cardb_flag_0x800_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x800(idx);
}

/* 0x472aa0 */
int cardb_flag_0x1000(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x1000;
}

/* 0x472ad0 */
int cardb_flag_0x1000_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x1000(idx);
}

/* 1 when flag 0x4000 is clear */
/* 0x472af0 */
int cardb_has_single_variant(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if ((rec->flags & 0x4000) == 0)
        return 1;
    return 0;
}

/* 0x472b20 */
int cardb_has_single_variant_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_has_single_variant(idx);
}

/* 0x472b40 */
int cardb_flag_0x2000(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x2000;
}

/* 0x472b70 */
int cardb_flag_0x2000_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x2000(idx);
}

/* 0x472b90 */
int cardb_flag_0x80(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x80;
}

/* 0x472bc0 */
int cardb_flag_0x80_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x80(idx);
}

/* 0x472be0 */
int cardb_flag_0x100(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x100;
}

/* 0x472c10 */
int cardb_flag_0x100_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x100(idx);
}

/* 0x472c30 */
int cardb_flag_0x200(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x200;
}

/* 0x472c60 */
int cardb_flag_0x200_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x200(idx);
}

/* 1 if the car has flag 8 or is the "special" car index */
/* 0x472c80 */
int cardb_flag_8_or_is_special(int car)
{
    if (cardb_flag_0x08(car) != 0)
        return 1;
    if (car == rs_car_skip)
        return 1;
    return 0;
}

/* 0x472cc0 */
int cardb_flag_0x40(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x40;
}

/* 0x472cf0 */
int cardb_flag_0x40_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x40(idx);
}

/* 0x472d10 */
int cardb_flag_0x08(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 8;
}

/* 0x472d40 */
int cardb_flag_0x04(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 4;
}

/* 0x472d70 */
int cardb_flag_0x02(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 2;
}

/* 0x472da0 */
int cardb_flag_0x02_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x02(idx);
}

/* 1 if the car id is a built-in one (< 0x32) */
/* 0x472dc0 */
int cardb_is_builtin_car(int car)
{
    int *id;

    id = cardb_get_id_ptr(car);
    return cardb_id_is_builtin(id);
}

/* 0x472de0 */
int cardb_id_is_builtin(int *id)
{
    if (*id < 0x32)
        return 1;
    return 0;
}

/* 0x472e00 */
int cardb_flag_0x01(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 1;
}

/* 0x472e30 */
int cardb_flag_0x01_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x01(idx);
}

/* 0x472e50 */
int cardb_flag_0x8000(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x8000;
}

/* 0x472e80 */
int cardb_flag_0x8000_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x8000(idx);
}

/* 0x472ea0 */
int cardb_flag_0x10(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->flags & 0x10;
}

/* 0x472ed0 */
int cardb_flag_0x10_by_id(int *id)
{
    int idx;

    idx = cardb_id_ptr_to_index(id);
    return cardb_flag_0x10(idx);
}

/* whether the car may be used in game mode `mode` (decision table over the car id) */
/* 0x472f40 */
int cardb_car_allowed_for_mode(int car, int mode)
{
    unsigned int *id;
    unsigned int v;
    int base;
    int hit;

    id = (unsigned int *)cardb_get_id_ptr(car);
    base = 0;
    switch (mode) {
    case 0: case 1: case 4: case 5:
        base = 1;
        break;
    case 7: case 8: case 9:
        return 0;
    default:
        base = 0;
        break;
    }
    v = *id;
    /* ids 0xc and 0x16 return `base`; 0xb, 0x14, 0x15, 0x20 return 1 only when base == 0 (else 0); others 1 */
    if (v == 0xc || v == 0x16)
        return base;
    hit = (v == 0xb || v == 0x14 || v == 0x15 || v == 0x20);
    if (!hit)
        return 1;
    if (base == 0)
        return 1;
    return 0;
}

/* 0x472fd0 */
int cardb_get_field_3b9(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return (unsigned char)rec->unk_3b9;
}

/* 0x473000 */
int cardb_get_field_3b8(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return (unsigned char)rec->unk_3b8;
}

/* 0x473030 */
int cardb_get_class(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->class_id;
}

/* 0x473060 */
unsigned int cardb_get_flags_low_nibble(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->unk_37c & 0xf;
}

/* number of paint colors + the user slot */
/* 0x473090 */
int cardb_get_color_count(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->color_count + 1;
}

/* 0x4730c0 */
int cardb_get_color_count_minus1(int car)
{
    return cardb_get_color_count(car) - 1;
}

/* user value a (which 0/1), 0 otherwise */
/* 0x4730e0 */
int cardb_get_user_value_a(int car, int which)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (which != 0 && which != 1)
        return 0;
    return rec->user_value_a[which];
}

/* sets user value a and saves the car prefs; 0 ok, -1 failure */
/* 0x473120 */
int cardb_set_user_value_a(int car, int which, short value)
{
    CarRecord *rec;
    int r;

    rec = cardb_get_by_index(car);
    if (which == 0 || which == 1) {
        rec->user_value_a[which] = value;
        r = cardb_save_car_prefs(car);
        game_apply_player_colors();
        if (r == 0)
            return 0;
    }
    return -1;
}

/* user value b (which 0/1), -1 otherwise */
/* 0x473180 */
int cardb_get_user_value_b(int car, int which)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (which != 0 && which != 1)
        return -1;
    return rec->user_value_b[which];
}

/* 0x4731d0 */
char *cardb_get_string_off31(int car, int n)
{
    return cardb_get_string(car, n + 0x1f);
}

/* 0x4731f0 */
int cardb_set_user_value_b(int car, int which, short value)
{
    CarRecord *rec;
    int r;

    rec = cardb_get_by_index(car);
    if (which == 0 || which == 1) {
        rec->user_value_b[which] = value;
        r = cardb_save_car_prefs(car);
        game_apply_player_colors();
        if (r == 0)
            return 0;
    }
    return -1;
}

/* RGBA of paint color idx; the last index (count - 1) is the user slot `slot`; -1 if out of range */
/* 0x473250 */
int cardb_get_color_rgba(int car, int idx, int slot, unsigned char *r, unsigned char *g, unsigned char *b, unsigned char *a)
{
    CarRecord *rec;
    int count;

    rec = cardb_get_by_index(car);
    count = cardb_get_color_count(car);
    if (idx > count)
        return -1;
    if (count - 1 == idx) {
        if (slot < 0 || slot > 1)
            return -1;
        *r = rec->user_colors_rgba[slot * 4];
        *g = rec->user_colors_rgba[slot * 4 + 1];
        *b = rec->user_colors_rgba[slot * 4 + 2];
        *a = rec->user_colors_rgba[slot * 4 + 3];
    } else {
        *r = rec->colors_rgba[idx * 4];
        *g = rec->colors_rgba[idx * 4 + 1];
        *b = rec->colors_rgba[idx * 4 + 2];
        *a = rec->colors_rgba[idx * 4 + 3];
    }
    return 0;
}

/* stores the user color of slot 0/1, saves the prefs; 0 ok, -1 failure */
/* 0x473360 */
int cardb_set_user_color(int car, int slot, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    CarRecord *rec;
    int res;

    rec = cardb_get_by_index(car);
    if (slot < 0 || slot > 1)
        return -1;
    rec->user_colors_rgba[slot * 4] = r;
    rec->user_colors_rgba[slot * 4 + 1] = g;
    rec->user_colors_rgba[slot * 4 + 2] = b;
    rec->user_colors_rgba[slot * 4 + 3] = a;
    res = cardb_save_car_prefs(car);
    if (res != 0)
        return -1;
    game_apply_player_colors();
    return 0;
}

/* car id 0..0x31 -> list position, else -1 */
/* 0x473410 */
int cardb_id_to_index(int id)
{
    if (id < 0)
        return -1;
    if (id > 0x31)
        return -1;
    return (&g_cardb_id_to_index)[id];
}

/* 0x473450 */
int cardb_id_ptr_to_index(int *id)
{
    if (*id < 0)
        return -1;
    if (*id > 0x31)
        return -1;
    return (&g_cardb_id_to_index)[*id];
}

/* 0x473490 */
void cardb_clear_index_cache(void)
{
    memset(NFS4_BLK(g_cardb_index_cache), 0, 200); DATA_CLEARED(NFS4_BLK(g_cardb_index_cache), 200);
}

/* selects the car id of table entry `slot` (id, index, class globals) */
/* 0x4734b0 */
void cardb_select_car_from_table(int slot)
{
    DAT_007c4b3c = (&DAT_005b2e2c)[slot];
    g_cur_caridx = cardb_id_ptr_to_index(&DAT_007c4b3c);
    DAT_007c4b44 = cardb_get_class(g_cur_caridx);
}

/* record at list position 0..0x31 (cached in g_cardb_index_cache), NULL if missing */
/* 0x4734f0 */
CarRecord *cardb_get_by_index(int index)
{
    int pos = 0;
    CarRecord *it;
    CarRecord *r;

    if (index < 0)
        return NULL;
    if (index > 0x31)
        return NULL;
    if (g_cardb_index_cache[index] != NULL)
        return g_cardb_index_cache[index];
    r = cardb_list_begin(&it);
    for (; r != NULL && pos != index; pos++)
        r = cardb_list_next(&it);
    g_cardb_index_cache[index] = r;
    return r;
}

/* string n of the record's string table, or an empty constant */
/* 0x473580 */
char *cardb_get_string(int car, int n)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (rec == NULL)
        return (&g_str_empty_a);
    if (rec->string_table.count - 1 < n)
        return (&g_str_empty_b);
    return cardb_stringtable_get(&rec->string_table, n);
}

/* 0x4735d0 */
char *cardb_stringtable_get(CarStringTable *tbl, int n)
{
    if (tbl->count - 1 < n)
        return NULL;
    return (char *)PFIELD(CarStringTable, tbl, data) + PFIELD(CarStringTable, tbl, offsets)[n];
}

/* list position of the car with this name, -1 if none */
/* 0x473610 */
int cardb_find_index_by_name(char *name)
{
    int pos = 0;
    CarRecord *it;
    CarRecord *r;

    r = cardb_list_begin(&it);
    while (r != NULL) {
        if (strcmp(name, r->name) == 0)
            break;
        r = cardb_list_next(&it);
        pos++;
    }
    if (r != NULL)
        return pos;
    return -1;
}

/* frees the whole list (deleting the directory of flag 8 cars) */
/* 0x473670 */
int cardb_free_all_cars(void)
{
    CarRecord *rec;

    while (1) {
        rec = g_cardb_car_list;
        if (rec == NULL)
            break;
        g_cardb_car_list = rec->next;
        if ((rec->flags & 8) != 0)
            cardb_delete_car_dir(rec);
        cardb_free_car_strings(rec);
        mem_free(rec);
    }
    return 0;
}

/* 0x4736d0 */
int cardb_free_car_strings(CarRecord *car)
{
    if (car == NULL)
        return -1;
    cardb_free_stringtable(&car->string_table);
    return 0;
}

/* sets the string table from the raw file image (count at +0x3be, offsets at +0x3c0); the first arg is the record */
/* 0x473710 */
int cardb_init_stringtable(CarRecord *tbl, void *data)
{
    PFIELD(CarStringTable, &tbl->string_table, data) = data;
    tbl->string_table.count = *(short *)((char *)PFIELD(CarStringTable, &tbl->string_table, data) + 0x3be);
    PFIELD(CarStringTable, &tbl->string_table, offsets) = (int *)((char *)PFIELD(CarStringTable, &tbl->string_table, data) + 0x3c0);
    return 1;
}

/* 0x473770 */
int cardb_free_stringtable(CarStringTable *tbl)
{
    if (PFIELD(CarStringTable, tbl, data) != NULL)
        mem_free(PFIELD(CarStringTable, tbl, data));
    return 0;
}

/* 0 if the car is available; 1 for locked built-in cars (unlock bits in DAT_007c480c) */
/* 0x4737a0 */
int cardb_is_locked(CarRecord *car)
{
    unsigned int id;

    if ((car->flags & 1) == 0)
        return 0;
    if (cardb_id_is_builtin(&car->id) == 0)
        return 0;
    if ((*(unsigned int *)&DAT_007c480c) != 0) {
        id = car->id;
        if (id < 0x27) {
            if (id < 0x18) {
                if (id == 0x14 && ((*(unsigned int *)&DAT_007c480c) & 8) != 0)
                    return 0;
            } else if (id < 0x19) {
                if (((*(unsigned int *)&DAT_007c480c) & 1) != 0)
                    return 0;
            } else {
                if (id != 0x24)
                    return 1;
                if (((*(unsigned int *)&DAT_007c480c) & 0x10) != 0)
                    return 0;
            }
        } else if (id < 0x28) {
            if (((*(unsigned int *)&DAT_007c480c) & 4) != 0)
                return 0;
        } else if (id < 0x2a) {
            if (id != 0x29)
                return 1;
            if (((*(unsigned int *)&DAT_007c480c) & 1) != 0)
                return 0;
        } else if (id < 0x2b) {
            if (((*(unsigned int *)&DAT_007c480c) & 2) != 0)
                return 0;
        } else if (id == 0x31 && ((*(unsigned int *)&DAT_007c480c) & 0x20) != 0) {
            return 0;
        }
    }
    return 1;
}

/* 0x4738b0 */
int cardb_is_locked_by_index(int index)
{
    CarRecord *car;

    car = cardb_get_by_index(index);
    if (car != NULL)
        return cardb_is_locked(car);
    return 0;
}

/* 1 if the car with id 0x25 exists */
/* 0x4738f0 */
int cardb_has_car_id_0x25(void)
{
    int id = 0x25;

    if (cardb_id_ptr_to_index(&id) == -1)
        return 0;
    return 1;
}

/* the original compares the ids of every pair of cars and does nothing with the result; only its
   calls (they fill the index cache) are observable */
/* 0x473920 */
void cardb_noop_pair_loop(void)
{
    int count;
    int i;
    int j;

    count = cardb_get_count();
    for (i = 0; i < count; i++) {
        cardb_get_id_ptr(i);
        for (j = i + 1; j < count; j++)
            cardb_get_id_ptr(j);
    }
}

/* ---- part B globals ---- */
/* the game's own qsort (Watcom library, register convention): base, count, size, comparator */
typedef void (*game_qsort_fn)(void *base, unsigned n, unsigned size, void *cmp);
/* the game's qsort (0x5476a8): src/runtime/nfs4_libc.c, the same order of ties */
#include <stdlib.h>
#define game_qsort ((game_qsort_fn)nfs4_qsort)

/* path of the Cars folder: "<dir 1>Cars" (primary) or "<dir 4>" (alternate root) */
/* 0x473990 */
void cardb_make_cars_root_path(int primary, char *out)
{
    char *dir;
    char *fmt;

    if (primary == 0) {
        dir = main_get_dir_string(4);
        fmt = &DAT_005944f3;   /* "%s" */
    } else {
        dir = main_get_dir_string(1);
        fmt = "%sCars";
    }
    sprintf(out, fmt, dir);
}

/* thin wrapper over cdb_find_man_line, its result is used by cardb_load_all_cars */
/* 0x4739e0 */
int cardb_call_452030(char *a)
{
    return cdb_find_man_line(a);
}

/* first car folder (not "traffic") of the primary (1) or alternate (0) root; full path in g_cardb_dir_path_buf */
/* 0x473a00 */
char *cardb_find_first_car_dir(int primary)
{
    char *name;

    DAT_0068a5bc = (primary == 0);
    cardb_make_cars_root_path(DAT_0068a5bc, (&g_cardb_dir_path_buf));
    fe_path_add_backslash((&g_cardb_dir_path_buf));
    name = cardb_find_first_subdir((&g_cardb_dir_path_buf));
    if (name != NULL && nfs4_stricmp(name, "traffic") == 0)
        name = cardb_find_next_subdir();
    if (name == NULL) {
        if (DAT_0068a5bc != 0)
            return NULL;
        /* the original then appends the returned buffer to itself (name == the buffer): reproduced */
        name = cardb_find_first_car_dir(0);
        if (name == NULL)
            return NULL;
    }
    strcat((&g_cardb_dir_path_buf), name);
    return (&g_cardb_dir_path_buf);
}

/* next car folder; moves on to the alternate root when the primary one is exhausted */
/* 0x473ac0 */
char *cardb_find_next_car_dir(void)
{
    char *name;

    cardb_make_cars_root_path(DAT_0068a5bc, (&g_cardb_dir_path_buf));
    fe_path_add_backslash((&g_cardb_dir_path_buf));
    name = cardb_find_next_subdir();
    if (name != NULL && nfs4_stricmp(name, "traffic") == 0)
        name = cardb_find_next_subdir();
    if (name == NULL) {
        if (DAT_0068a5bc != 0)
            return NULL;
        name = cardb_find_first_car_dir(0);
        if (name == NULL)
            return NULL;
        return (&g_cardb_dir_path_buf);
    }
    strcat((&g_cardb_dir_path_buf), name);
    return (&g_cardb_dir_path_buf);
}

/* 1 if the car has an interior file (the path as built, else with the extension "qfs") */
/* 0x473b80 */
int cardb_has_interior_fsh(int car)
{
    char path[260];
    char *dot;

    if (g_islan != 0)
        return 0;
    if (fe_build_car_in_path(car, path) != 0)
        return 0;
    dot = strrchr(path, '.');
    if (file_exists(path) == 0) {
        strcpy(dot + 1, "qfs");
        if (file_exists(path) == 0)
            return 0;
    }
    return 1;
}

/* 0x473c20 */
int cardb_has_sh_qfs(int car)
{
    char path[260];

    if (g_islan != 0)
        return 0;
    if (fe_build_car_sh_path(car, path) != 0)
        return 0;
    return file_exists(path) != 0;
}

/* 0x473c80 */
int cardb_has_sl_qfs(int car)
{
    char path[260];

    if (fe_build_car_sl_path(car, path, 1) != 0)
        return 0;
    return file_exists(path) != 0;
}

/* 0x473cd0 */
int cardb_has_h_qfs(int car)
{
    char path[260];

    if (fe_build_car_h_path(car, path) != 0)
        return 0;
    return file_exists(path) != 0;
}

/* scans both Cars roots, loads every car description (fedata.<lang> file or entry of car.VIV), builds the list,
   the enable lists, the id->index map and the class lists */
/* 0x473d20 */
int cardb_load_all_cars(void)
{
    char path[301];       /* full path of the car folder, then of its fedata file */
    char viv_path[300];
    CarRecord *rec;
    CarRecord *it;
    CarRecord *found;
    unsigned char *data;
    unsigned *hdr;
    FILE *fp;
    char *dir;
    char *name;
    char *p;
    int n;
    int dup;
    unsigned size;
    unsigned offset;
    int i;
    int j;
    int lvl;
    int k;

    cardb_clear_index_cache();
    n = cardb_count_list();
    dir = cardb_find_first_car_dir(1);
    while (dir != NULL) {
        dup = 0;
        strcpy(path, dir);
        name = strrchr(dir, '\\');
        if (name == NULL)
            name = dir;
        else
            name++;
        found = cardb_list_begin(&it);
        while (found != NULL) {
            if (nfs4_stricmp(found->folder_name, name) == 0) {
                dup = 1;
                break;
            }
            found = cardb_list_next(&it);
        }
        if (dup == 0) {
            n++;
            fe_path_add_backslash(path);
            sprintf(path + strlen(path), "fedata.%s", gamedata_get_locale_string_by_index(g_language));
            fp = nfs4_fopen(path, "rb");
            if (fp != NULL) {
                hdr = NULL;
                fseek(fp, 0, 2);
                size = ftell(fp);
                offset = 0;
            } else {
                strcpy(viv_path, path);
                p = strrchr(viv_path, '\\');
                p++;
                sprintf(p, "car.VIV");
                hdr = viv_load_header(viv_path, (void **)&fp);
                if (hdr == NULL) {
                    n--;
                    goto next_dir;
                }
                p = strrchr(path, '\\');
                p++;
                viv_find_entry_by_path(hdr, p, &offset, &size);
            }
            if (size == 0) {
                if (hdr == NULL)
                    fclose(fp);
                else
                    viv_close(hdr, (void **)&fp);
                n--;
                goto next_dir;
            }
            rec = mem_alloc((&g_mem_tag_rec), PSIZE(CarRecord), 0);
            data = mem_alloc((&g_mem_tag_data), size + 1, 0);
            if (rec == NULL || data == NULL) {
                if (hdr == NULL)
                    fclose(fp);
                else
                    viv_close(hdr, (void **)&fp);
                if (rec != NULL)
                    mem_free(rec);
                if (data != NULL)
                    mem_free(data);
                return -1;
            }
            memset(rec, 0, PSIZE(CarRecord));
            fseek(fp, offset, 0);
            fread(data, size, 1, fp);
            if (hdr == NULL)
                fclose(fp);
            else
                viv_close(hdr, (void **)&fp);
            memcpy(rec, data + 2, 0x3bc);   /* the body from the file image (its pointer words are markers on x86-64) */
            *(unsigned char *)&rec->unk_37c &= 0xf0;
            rec->unk_37c |= (int)*(short *)data & 0xf;
            if (rec->marker != '\n') {
                mem_free(rec);
                if (data != NULL)
                    mem_free(data);
                n--;
                goto next_dir;
            }
            if (g_quit_type != 0 && rec->id != 0x10) {
                mem_free(rec);
                if (data != NULL)
                    mem_free(data);
                n--;
                goto next_dir;
            }
            if (cardb_init_stringtable(rec, data) == 0) {
                mem_free(data);
                mem_free(rec);
                return -1;
            }
            strcpy(rec->alt_name, rec->folder_name);   /* overflows into id for names over 6 chars, as the original */
            strcpy(rec->name, cardb_stringtable_get(&rec->string_table, 2));
            strcpy(rec->folder_name, name);
            strcpy(rec->folder_name_copy, name);
            strncpy(rec->type_tag, &DAT_00594521, 4);
            rec->next = NULL;
            cardb_list_append(rec);
            rec->unk_320 = cardb_call_452030(cardb_stringtable_get(&rec->string_table, 0));
            if (cardb_has_h_qfs(n - 1) != 0)
                *((unsigned char *)&rec->flags + 1) |= 4;
            if (cardb_has_interior_fsh(n - 1) != 0)
                *((unsigned char *)&rec->flags + 1) |= 0x10;
            if (cardb_has_sh_qfs(n - 1) != 0)
                *((unsigned char *)&rec->flags + 1) |= 8;
            if (cardb_has_sl_qfs(n - 1) != 0)
                *((unsigned char *)&rec->flags + 1) |= 0x20;
            g_cardb_cur_car = rec;
            cardb_load_car_colors(n - 1);
            cardb_load_car_prefs(n - 1);
            if ((rec->flags & 0x4000) == 0) {
                /* make every stat non-decreasing over the levels (only the first 4 stats) */
                for (lvl = 1; lvl < 4; lvl++)
                    for (j = 0; j < 4; j++)
                        if (rec->stats[j * 4 + lvl] < rec->stats[j * 4 + lvl - 1])
                            rec->stats[j * 4 + lvl] = rec->stats[j * 4 + lvl - 1];
            }
        }
next_dir:
        dir = cardb_find_next_car_dir();
    }
    cardb_count_list();
    cardb_sort_list();
    DAT_0068a022 = 0x2f8;
    DAT_0068a024 = 0x2f4;
    DAT_0068a026 = 0x2f5;
    DAT_0068a028 = 0x2f6;
    DAT_0068a02a = 0x2f7;
    DAT_005b30fc = 0xff1a7c6b;
    DAT_005b3100 = 0xff1a7c6b;
    DAT_005b3104 = 0xff1a7c6b;
    DAT_005b3108 = 0xff1a7c6b;
    DAT_005b310c = 0xff1a7c6b;
    i = 0;
    while (cardb_get_count() > i) {
        rec = cardb_get_by_index(i);
        if (cardb_flag_0x10(i) != 0)
            break;
        (&DAT_0068a02c)[i] = (short)(i + 0x96f);
        (&g_cardb_enable_list1)[i] = 1;
        (&DAT_005b3110)[i] = 0xff1a7c6b;
        if (cardb_is_locked(rec) != 0) {
            (&g_cardb_enable_list1)[i] = 0;
            (&DAT_005b3110)[i] = 0xff908080;
        }
        i++;
    }
    (&DAT_0068a02c)[i] = 0;
    i = 0;
    while (cardb_get_count() > i) {
        rec = cardb_get_by_index(i);
        if (*cardb_get_id_ptr(i) == 0x21) {
            rs_car_skip = i;
            break;
        }
        (&DAT_00689fc0)[i] = (short)(i + 0x96f);
        (&g_cardb_enable_list2)[i] = 1;
        (&DAT_005b2f08)[i] = 0xff1a7c6b;
        (&g_row_color)[i] = 0xff1a7c6b;
        if (cardb_is_locked(rec) != 0) {
            (&g_cardb_enable_list2)[i] = 0;
            (&DAT_005b2f08)[i] = 0xff908080;
        }
        i++;
    }
    (&DAT_00689fc0)[i] = 0;
    memset((&g_cardb_id_to_index), 0xff, 200);
    found = cardb_list_begin(&it);
    k = 0;
    while (found != NULL) {
        (&g_cardb_id_to_index)[found->id] = k;
        k++;
        found = cardb_list_next(&it);
    }
    cardb_build_class_lists();
    cardb_noop_pair_loop();
    carspec_load_player(0);
    carspec_load_player(1);
    cdb_build_car_list();
    return 0;
}

/* qsort comparator on CarRecord **: by display name */
/* 0x474500 */
int cardb_compare_by_name(CarRecord **a, CarRecord **b)
{
    return strcmp((*a)->name, (*b)->name);
}

/* 1 if the car is shown in the selection lists of the current mode */
/* 0x474540 */
int cardb_is_car_selectable(int car)
{
    int f04;
    int builtin;
    int f01;
    int f40;

    f04 = cardb_flag_0x04(car);
    builtin = cardb_is_builtin_car(car);
    f01 = cardb_flag_0x01(car);
    f40 = cardb_flag_0x40(car);
    if (g_trackmode != 3 || cardb_is_flag20_and_not_flag10(car) == 0) {
        if (cardb_flag_0x10(car) != 0)
            return 0;
        if (cardb_flag_8_or_is_special(car) != 0)
            return 0;
        if (f04 != 0 || builtin == 0 || f01 != 0 || f40 != 0) {
            if ((*(unsigned int *)&g_conntype) == 0) {
                if (f40 != 0 && builtin != 0 && f01 == 0 && f04 == 0)
                    return 1;
                return g_cur_caridx == car;
            }
            if ((*(unsigned int *)&g_conntype) != 1)
                return 0;
            if (f40 != 0 && builtin != 0 && f01 == 0 && f04 == 0)
                return 1;
            if (g_cur_caridx == car)
                return 1;
            return g_s_carsel2 == car;
        }
        return 1;
    }
    return 0;
}

/* buckets the selectable cars by class (list 0 = all) and sorts every bucket by name */
/* 0x474640 */
int cardb_build_class_lists(void)
{
    int n;
    int i;
    int c;
    int k;
    CarRecord *car;

    n = cardb_get_count() - DAT_005b31d4;
    memclear(NFS4_BLK(g_cardb_class_lists), 1000); DATA_CLEARED(NFS4_BLK(g_cardb_class_lists), 1000);
    memclear((&g_class_count), 0x14);
    for (i = 0; i < n; i++) {
        if (cardb_is_car_selectable(i) != 0) {
            c = cardb_get_class(i) + 1;
            car = cardb_get_by_index(i);
            k = (&g_class_count)[c];
            (&g_class_count)[c] = k + 1;
            g_cardb_class_lists[c][k] = car;
            car = cardb_get_by_index(i);
            (&g_class_count)[0]++;
            g_cardb_class_lists[0][(&g_class_count)[0] - 1] = car;
        }
    }
    for (i = 0; i < 5; i++)
        game_qsort(g_cardb_class_lists[i], (&g_class_count)[i], sizeof(CarRecord *),    /* the mirror (R09b T10) */
                   (void *)(uintptr_t)cardb_compare_by_name);
    return (&g_class_count)[0];
}

/* class list entry n of list `list` -> its car index (0 when empty) */
/* 0x474790 */
int cardb_get_list_car_id(int list, int n)
{
    CarRecord *car;

    car = g_cardb_class_lists[n][list];
    if (car == NULL)
        return 0;
    return cardb_id_ptr_to_index(&car->id);
}

/* clears the per-car enable flags of the lists (list 1 / list 2, selected by bits 1 / 2 of `flags`) for every
   car matching a condition, then moves the current selections to the next enabled entries */
#define FILT2(mask, C1, C2) \
    if ((flags & (mask)) != 0) { \
        if ((flags & 1) != 0) { \
            for (i = 0; i < n; i++) { \
                if (C1) \
                    (&g_cardb_enable_list1)[i] = 0; \
            } \
        } \
        if ((flags & 2) != 0) { \
            for (i = 0; i < n; i++) { \
                if (C2) \
                    (&g_cardb_enable_list2)[i] = 0; \
            } \
        } \
    }
#define FILT1(mask, C) FILT2(mask, C, C)

/* 0x4747e0 */
void cardb_apply_list_filter(unsigned int flags, int advance)
{
    int n;
    int i;
    int k;
    int start;
    CarRecord *car;
    CdbCar rec;

    n = cardb_get_count() - DAT_005b31d4;
    if (g_d651c == 2)
        flags |= 0x100000;
    if ((flags & 4) != 0) {
        if ((flags & 1) != 0)
            memset((&g_enable_list0), 1, n * 2 + 10);   /* sic: bytes, so the entries become 0x0101 */
        if ((flags & 2) != 0)
            memset((&g_cardb_enable_list2), 1, n * 2);
        if (g_d651c != 2)
            return;
    }
    if (g_d651c == 2) {
        for (i = 0; i < n; i++) {
            if (cardb_flag_0x04(i) != 0 || (cardb_is_builtin_car(i) == 0) || cardb_flag_0x40(i) != 0) {
                (&g_cardb_enable_list1)[i] = 0;
                (&g_cardb_enable_list2)[i] = 0;
            }
        }
    }
    if ((flags & 8) != 0) {
        for (i = 0; i < n; i++) {
            car = cardb_get_by_index(i);
            if ((car->flags & 1) != 0 && cardb_is_locked(car) != 0) {
                if ((flags & 1) != 0)
                    (&g_cardb_enable_list1)[i] = 0;
                if ((flags & 2) != 0)
                    (&g_cardb_enable_list2)[i] = 0;
            }
        }
    }
    if ((flags & 0x2000000) != 0) {
        k = 0;
        while (k < 0x32 && cdb_find_nth(1, &g_player_id, NULL, k, (int *)&rec) != 0) {
            i = (&g_cardb_id_to_index)[rec.car_id];
            if (i != -1)
                (&g_cardb_enable_list2)[i] = 1;
            k++;
        }
    }
    FILT2(0x10, cardb_get_class(i) == 0, cardb_get_class(i) == 0 && cardb_flag_0x10(i) == 0)
    FILT2(0x20, cardb_get_class(i) == 1, cardb_get_class(i) == 1 && cardb_flag_0x10(i) == 0)
    FILT2(0x40, cardb_get_class(i) == 2, cardb_get_class(i) == 2 && cardb_flag_0x10(i) == 0)
    FILT2(0x80, cardb_get_class(i) == 3, cardb_get_class(i) == 3 && cardb_flag_0x10(i) == 0)
    FILT2(0x100000,
          (cardb_flag_0x04(i) != 0 || cardb_is_builtin_car(i) == 0 || cardb_flag_0x01(i) != 0 || cardb_flag_0x40(i) != 0),
          (cardb_flag_0x04(i) != 0 || cardb_is_builtin_car(i) == 0))
    FILT1(0x200000, cardb_flag_0x800(i) == 0)
    FILT1(0x400000, cardb_flag_0x2000(i) == 0)
    FILT1(0x800000, cardb_flag_0x400(i) == 0)
    FILT1(0x1000000, cardb_flag_0x1000(i) == 0)
    FILT1(0x4000, cardb_flag_0x01(i) != 0)
    FILT1(0x8000, cardb_is_flag20_and_not_flag10(i) != 0)
    FILT1(0x10000, cardb_flag_0x10(i) != 0)
    FILT1(0x20000, cardb_flag_0x10(i) == 0)
    FILT1(0x40000, cardb_is_builtin_car(i) == 0)
    FILT1(0x80000, cardb_flag_0x02(i) == 0)
    FILT1(0x4000000, cardb_car_allowed_for_mode(i, g_track) == 0)
    if ((flags & 0x100) != 0)
        (&g_enable_list0)[0] = 0;
    if ((flags & 0x200) != 0)
        (&g_enable_list0)[1] = 0;
    if ((flags & 0x400) != 0)
        (&g_enable_list0)[2] = 0;
    if ((flags & 0x800) != 0)
        (&g_enable_list0)[3] = 0;
    if ((flags & 0x1000) != 0)
        (&g_enable_list0)[4] = 0;
    if ((flags & 0x2000) != 0) {
        for (i = 0; i < n; i++)
            (&g_cardb_enable_list1)[i] = 0;
    }
    start = g_opt_d04;
    if (advance != 0) {
        do {
            if ((&g_enable_list0)[g_opt_d04] != 0)
                break;
            g_opt_d04 = (g_opt_d04 + 1) % (n + 5);
        } while (g_opt_d04 != start);
        k = g_cur_caridx;
        do {
            if ((&g_cardb_enable_list2)[k] != 0)
                break;
            k = (k + 1) % n;
        } while (g_cur_caridx != k);
        if (g_cur_caridx != k)
            g_cur_caridx = k;
        k = g_s_carsel2;
        do {
            if ((&g_cardb_enable_list2)[k] != 0)
                break;
            k = (k + 1) % n;
        } while (g_s_carsel2 != k);
        if (g_s_carsel2 != k)
            g_s_carsel2 = k;
    }
}

/* removes the car's folder (the pre-existing part A prototype takes only the record) */
/* 0x475370 */
int cardb_delete_car_dir(CarRecord *rec)
{
    char path[300];
    int car;

    car = cardb_id_ptr_to_index(&rec->id);
    cardb_build_car_dir_path(car, path);
    cardb_delete_dir(path);
    return 0;
}

/* frees the user-made (flag 8) records, purges the leftover user car folders, then reloads everything */
/* 0x4753b0 */
int cardb_reload_cars(void)
{
    CarRecord *node;
    CarRecord *prev;

    node = cardb_list_begin_global();
    while (node != NULL) {
        if ((node->flags & 8) == 0) {
            node = cardb_list_next_global();
        } else {
            prev = cardb_list_find_prev(node);
            if (prev == NULL)
                g_cardb_car_list = node->next;
            else
                prev->next = node->next;
            cardb_free_car_strings(node);
            mem_free(node);
            node = cardb_list_begin_global();
        }
    }
    cardb_purge_user_car_dirs();
    cardb_load_all_cars();
    return 0;
}

/* reads the paint colors (and the dimensions) of the car's car.fce */
/* 0x475430 */
int cardb_load_car_colors(int car)
{
    char path[300];
    CarRecord *rec;
    int count;

    rec = cardb_get_by_index(car);
    cardb_build_car_dir_path(car, path);
    fe_path_add_backslash(path);
    strcat(path, cardb_get_path_suffix(car));
    mrc_load_viv_car_colors(path, rec->colors_rgba, 0x10, &count, (char *)rec->fce_dims);
    rec->color_count = count;
    return 0;
}

/* writes the user prefs file: version 2, user values b, user colors, user values a; 1 when it cannot be opened */
/* 0x4754e0 */
int cardb_write_prefs_file(char *path, CarRecord *rec)
{
    int version = 2;
    FILE *fp;

    fp = nfs4_fopen(path, "wb");
    if (fp != NULL) {
        fwrite(&version, 4, 1, fp);
        fwrite(rec->user_value_b, 4, 1, fp);
        fwrite(rec->user_colors_rgba, 8, 1, fp);
        fwrite(rec->user_value_a, 4, 1, fp);
        fclose(fp);
    }
    return fp == NULL;
}

/* reads the three prefs blocks after the version dword; nonzero on failure */
/* 0x475590 */
int cardb_read_prefs_body(int *fp, CarRecord *rec)
{
    unsigned n;
    char version[4];

    fseek((FILE *)fp, 0, 0);
    n = fread(version, 4, 1, (FILE *)fp);
    if (n == 1) {
        fread(rec->user_value_b, 4, 1, (FILE *)fp);
        fread(rec->user_colors_rgba, 8, 1, (FILE *)fp);
        fread(rec->user_value_a, 4, 1, (FILE *)fp);
    }
    return n != 1;
}

/* 0 when the file has version 2 and its body could be read, else -1 */
/* 0x475630 */
int cardb_read_prefs(int *fp, CarRecord *rec)
{
    int version;
    int err;

    fseek((FILE *)fp, 0, 0);
    fread(&version, 4, 1, (FILE *)fp);
    if (version == 2)
        err = cardb_read_prefs_body(fp, rec);
    else
        err = 1;
    if (err == 0)
        return 0;
    return -1;
}

/* "<dir 1>Cars\<folder>\car.FEC" */
/* 0x4756a0 */
void cardb_make_fec_path(int car, char *out)
{
    char *folder;
    char *dir;

    folder = cardb_get_folder_name(car);
    dir = main_get_dir_string(1);
    sprintf(out, "%sCars\\%s\\car.FEC", dir, folder);
}

/* loads the user prefs of a car from its car.FEC; rewrites the file when it has an older version */
/* 0x4756e0 */
int cardb_load_car_prefs(int car)
{
    char path[300];
    CarRecord *rec;
    FILE *fp;
    int version;
    int old;
    int err;

    rec = cardb_get_by_index(car);
    cardb_make_fec_path(car, path);
    fp = nfs4_fopen(path, "rb");
    if (fp != NULL) {
        fread(&version, 4, 1, fp);
        old = (version != 2);
        err = cardb_read_prefs((int *)fp, rec);
        fclose(fp);
        if (err != 0)
            return -1;
        if (old != 0 && cardb_write_prefs_file(path, rec) != 0)
            return -1;
    }
    return 0;
}

/* 0x4757b0 */
int cardb_save_car_prefs(int car)
{
    char path[300];
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    cardb_make_fec_path(car, path);
    if (cardb_write_prefs_file(path, rec) != 0)
        return -1;
    return 0;
}

/* "<dir 0>\data\plac.viv" in a static buffer */
/* 0x475800 */
char *cardb_get_plac_viv_path(void)
{
    strcpy((&g_plac_path), main_get_dir_string(0));
    fe_path_add_backslash((&g_plac_path));
    strcat((&g_plac_path), "data\\plac.viv");
    return (&g_plac_path);
}

/* reverses the 4 bytes of *p */
/* 0x475870 */
void cardb_bswap32(unsigned int *p)
{
    unsigned char *src = (unsigned char *)p;
    unsigned int out;
    int i;

    for (i = 0; i < 4; i++)
        ((unsigned char *)&out)[3 - i] = src[i];
    *p = out;
}

/* writes `value` as a big-endian dword */
/* 0x4758c0 */
void cardb_write_be32(int *fp, unsigned int value)
{
    cardb_bswap32(&value);
    fwrite(&value, 4, 1, (FILE *)fp);
}

/* appends carp.txt (next to the viv) to the viv and patches the two big-endian size dwords of its header */
/* 0x475900 */
void cardb_append_carp_txt(char *viv_path)
{
    char chunk[512];
    char txt_path[256];
    FILE *viv;
    FILE *txt;
    char *name;
    int viv_size;
    int txt_size;
    unsigned got;

    strcpy(txt_path, viv_path);
    name = strrchr(txt_path, '\\');
    name++;
    strcpy(name, "carp.txt");
    viv = nfs4_fopen(viv_path, "r+b");
    txt = nfs4_fopen(txt_path, "rb");
    fseek(viv, 0, 2);
    viv_size = ftell(viv);
    fseek(txt, 0, 2);
    txt_size = ftell(txt);
    fseek(txt, 0, 0);
    do {
        got = fread(chunk, 1, 0x200, txt);
        if (got == 0)
            break;
        fwrite(chunk, 1, got, viv);
    } while (got == 0x200);
    fclose(txt);
    fseek(viv, 0x10, 0);
    cardb_write_be32((int *)viv, viv_size);
    fseek(viv, 0x14, 0);
    cardb_write_be32((int *)viv, txt_size);
    fclose(viv);
}

/* record being built by the car loader / its setters */
/* 0x475a70 */
CarRecord *cardb_cur_get(void)
{
    return g_cardb_cur_car;
}

/* 0x475a80 */
void cardb_cur_set_id(int *id)
{
    CarRecord *rec;

    rec = cardb_cur_get();
    if (rec != NULL)
        rec->id = *id;
}

/* 0x475ab0 */
void cardb_cur_set_name(char *fmt)
{
    CarRecord *rec;

    rec = cardb_cur_get();
    if (rec != NULL)
        sprintf(rec->name, fmt, 0x100);
}

/* 0x475af0 */
void cardb_cur_set_class(int cls)
{
    CarRecord *rec;

    rec = cardb_cur_get();
    if (rec != NULL)
        rec->class_id = cls;
}

/* 0x475b20 */
void cardb_cur_set_3b9(unsigned char v)
{
    CarRecord *rec;

    rec = cardb_cur_get();
    if (rec != NULL)
        rec->unk_3b9 = v;
}

/* 0x475b50 */
void cardb_cur_set_flags(unsigned int flags)
{
    CarRecord *rec;

    rec = cardb_cur_get();
    if (rec != NULL)
        rec->flags = flags;
}

/* 0x475b80 */
void cardb_cur_set_flag8(void)
{
    CarRecord *rec;

    rec = cardb_cur_get();
    if (rec != NULL)
        *(unsigned char *)&rec->flags |= 8;
}

/* 0x475bb0 */
int cardb_ret_true(void)
{
    return 1;
}

/* rotation word of the car record; 0x80 when there is no such car */
/* 0x475bd0 */
unsigned int cardb_get_field_384(int car)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    if (rec == NULL)
        return 0x80;
    return (unsigned short)rec->unk_384;   /* and eax,0xffff */
}

/* deletes the "Pnnn" folders of <dir 1>Cars (user cars) that contain a Car.viv */
/* 0x475c10 */
void cardb_purge_user_car_dirs(void)
{
    char path[300];
    char *name;

    sprintf(path, "%sCars", main_get_dir_string(1));
    name = cardb_find_first_subdir(path);
    while (name != NULL) {
        if (nfs4_stricmp(name, "P911") != 0 && name[0] == 'P' &&
            ((&g_ctype_tbl)[(unsigned char)(name[1] + 1)] & 0x20) != 0 &&
            ((&g_ctype_tbl)[(unsigned char)(name[2] + 1)] & 0x20) != 0 &&
            ((&g_ctype_tbl)[(unsigned char)(name[3] + 1)] & 0x20) != 0) {
            FILE *fp;

            sprintf(path, "%sCars", main_get_dir_string(1));
            fe_path_add_backslash(path);
            strcat(path, name);
            fe_path_add_backslash(path);
            strcat(path, "Car.viv");
            fp = nfs4_fopen(path, "rb");
            if (fp != NULL) {
                fclose(fp);
                sprintf(path, "%sCars", main_get_dir_string(1));
                fe_path_add_backslash(path);
                strcat(path, name);
                cardb_delete_dir(path);
            }
        }
        name = cardb_find_next_subdir();
    }
}

/* 0x475df0 */
int cardb_get_field_39c(int car, int n)
{
    CarRecord *rec;

    rec = cardb_get_by_index(car);
    return rec->price[n];
}

/* 0x475e20 */
int cardb_get_field_39c_by_id(int *id, int n)
{
    return cardb_get_field_39c(cardb_id_ptr_to_index(id), n);
}

/* 0x475e50 */
int cardb_get_field_39c_0(int car)
{
    return cardb_get_field_39c(car, 0);
}

/* 0x475e70 */
int cardb_get_field_39c_0_by_id(int *id)
{
    return cardb_get_field_39c_by_id(id, 0);
}

