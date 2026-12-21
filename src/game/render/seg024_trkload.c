/* seg024: track loading helpers (trkload_*): colour adjust/grayscale of the track colour tables, chunk pointer fixups after load. */
#include "nfs4.h"
#include <stdio.h>
#include <strings.h>


/* pointer slots (spec R09a, symbols/ptr64): the load cursor (an unsigned int in the data block), the entries
   pointer of a {count, entries} table (+4), an entry's sub-array pointers (+0x1c, +0x24, +0x28, +0x30), a sector
   record's pointers into the track blob (by their data names, stride 0x5e8) */
#define LOADCUR (*(char **)&g_load_cursor)
#define TENT(t) (*(char **)PSLOT_DATA((char *)(t) + 4))   /* the tables lie in the data block (sector records, g_obj_tbl_count) */
#define EP(e, o) (*(char **)PSLOT_BUF(g_track_blob, (char *)(e) + (o)))   /* an entry of the track blob (layout of the
                                                                           file): its pointers in the side vector (D36) */
/* a moving object (g_moving_objs, mem_alloc of 0x60 each, MovingObj in ptr64.tsv): its animation at +0x5c (spec R09b) */
#define MOBJ(i) (g_moving_objs + (i) * PSIZE(MovingObj))
#define MOBJ_ANIM(o) (*(char **)PSLOT(MovingObj, o, 0x5c))
#define SECP(name, i) (*(char **)PSLOT_DATA((char *)NFS4_BLK(name) + (i) * 0x5e8))

/* scale one channel: <100 darkens, >100 lerps toward 255 */
#define ADJ(v, pct) \
    do { if ((pct) != 100) { \
        if ((pct) < 101) (v) = ((int)((v) * (pct))) / 100; \
        else (v) = (v) + (int)(((pct) - 100) * (0xff - (v))) / 100; } } while (0)

/* applies the global R/G/B percentages to count ARGB entries */
/* 0x432230 */
void trkload_adjust_colors(int count, unsigned int *colors)
{
    int i;
    unsigned int r, g, b;

    for (i = 0; i < count; i++) {
        r = (*colors >> 16) & 0xff;
        g = (*colors >> 8) & 0xff;
        b = *colors & 0xff;
        ADJ(r, DAT_005ba2f0);
        ADJ(g, DAT_005ba2f4);
        ADJ(b, DAT_005ba2f8);
        *colors = (g << 8) | (*colors & 0xff000000) | (r << 16) | b;
        colors++;
    }
}

/* runs trkload_adjust_colors over every entry (stride 0x34) of a {count, entries} table */
/* 0x4323a0 */
char *trkload_adjust_colors_table(int *tbl)
{
    int n = *tbl;
    char *last = TENT(tbl);
    char *cur = TENT(tbl);

    while (--n != -1) {
        trkload_adjust_colors(*(int *)(cur + 0x20), *(unsigned int **)PSLOT_BUF(g_track_blob, cur + 0x28));
        last = cur;
        cur += 0x34;
    }
    return last;
}

/* colour adjust over the object table and every sector's tables */
/* 0x4323f0 */
void trkload_adjust_all_colors(void)
{
    int i;

    trkload_adjust_colors_table((int *)&g_obj_tbl_count);
    for (i = 0; i <= g_max_sector; i++) {
        trkload_adjust_colors_table(((int *)((char *)&DAT_005e0b18 + (i) * 0x5e8)));
        trkload_adjust_colors_table(((int *)((char *)&DAT_005e0b20 + (i) * 0x5e8)));
        trkload_adjust_colors_table(((int *)((char *)&DAT_005e0b28 + (i) * 0x5e8)));
        trkload_adjust_colors(*(int *)((char *)NFS4_BLK(DAT_005e060c) + i * 0x5e8), *(unsigned int **)PSLOT_DATA((char *)NFS4_BLK(DAT_005e0628) + i * 0x5e8));
    }
}

/* every entry becomes the gray (R+G+B)/3, alpha 0xff */
/* 0x432480 */
void trkload_grayscale_colors(int count, unsigned int *colors)
{
    int i;
    unsigned int v;

    for (i = 0; i < count; i++) {
        v = (((*colors >> 16) & 0xff) + ((*colors >> 8) & 0xff) + (*colors & 0xff)) / 3;
        *colors = (v << 8) | (v << 16) | 0xff000000 | v;
        colors++;
    }
}

/* runs trkload_grayscale_colors over every entry of a {count, entries} table */
/* 0x432510 */
char *trkload_grayscale_table(int *tbl)
{
    int n = *tbl;
    char *last = TENT(tbl);
    char *cur = TENT(tbl);

    while (--n != -1) {
        trkload_grayscale_colors(*(int *)(cur + 0x20), *(unsigned int **)PSLOT_BUF(g_track_blob, cur + 0x28));
        last = cur;
        cur += 0x34;
    }
    return last;
}

/* grayscale pass, same tables as trkload_adjust_all_colors */
/* 0x432560 */
void trkload_grayscale_all(void)
{
    int i;

    trkload_grayscale_table((int *)&g_obj_tbl_count);
    for (i = 0; i <= g_max_sector; i++) {
        trkload_grayscale_table(((int *)((char *)&DAT_005e0b18 + (i) * 0x5e8)));
        trkload_grayscale_table(((int *)((char *)&DAT_005e0b20 + (i) * 0x5e8)));
        trkload_grayscale_table(((int *)((char *)&DAT_005e0b28 + (i) * 0x5e8)));
        trkload_grayscale_colors(*(int *)((char *)NFS4_BLK(DAT_005e060c) + i * 0x5e8), *(unsigned int **)PSLOT_DATA((char *)NFS4_BLK(DAT_005e0628) + i * 0x5e8));
    }
}

/* lays out the entries (stride 0x34) of a {count, entries} table and their sub-arrays sequentially at the load cursor */
/* 0x4325f0 */
void trkload_fix_chunk_pointers(int *tbl)
{
    int i;
    unsigned char *e;

    if (*tbl == 0)
        return;
    TENT(tbl) = LOADCUR;
    LOADCUR += *tbl * 0x34;
    for (i = 0; i < *tbl; i++) {
        e = (unsigned char *)TENT(tbl) + i * 0x34;
        if (*(int *)(e + 0x18) == 0) {
            EP(e, 0x1c) = 0;
        } else {
            EP(e, 0x1c) = LOADCUR;
            LOADCUR += *(int *)(e + 0x18);
        }
        EP(e, 0x24) = LOADCUR;
        EP(e, 0x28) = LOADCUR + *(int *)(e + 0x20) * 0xc;
        EP(e, 0x30) = EP(e, 0x28) + *(int *)(e + 0x20) * 4;
        LOADCUR = EP(e, 0x30) + *(int *)(e + 0x2c) * 0xd;
    }
}

/* copies n bytes from the load cursor to dst and advances the cursor */
/* 0x432780 */
void trkload_read_bytes(void *dst, int n)
{
    bcopy(LOADCUR, dst, n);
    LOADCUR += n;
}

/* loads the track file blob, reads its header and sector table, and assigns the sequential pointers */
/* 0x4327b0 */
void trkload_parse_track_file(void)
{
    int hdr[9];
    int i, j;
    int base;
    char *p;


    LOADCUR = (char *)file_load_alloc(trkload_get_track_file(&DAT_00592851), 0);
    g_track_blob = (void *)LOADCUR;
    trkload_read_bytes(hdr, 0x24);
    g_max_sector = hdr[7];
    g_track_node_count = hdr[8];
    g_track_nodes = (TrackNode *)LOADCUR;
    LOADCUR += g_track_node_count * 0x54;
    trkload_read_bytes((void *)&g_sector_base, (g_max_sector + 1) * 0x5e8);
    for (i = 0; i <= g_max_sector; i++) {
        base = i * 0x5e8;
        SECP(DAT_005e0624, i) = LOADCUR;
        p = LOADCUR + (*(unsigned int *)((char *)&DAT_005e060c + (i) * 0x5e8)) * 12;
        SECP(DAT_005e0628, i) = p;
        p += (*(unsigned int *)((char *)&DAT_005e060c + (i) * 0x5e8)) * 4;
        SECP(DAT_005e0b54, i) = p;
        p += (*(unsigned int *)((char *)&DAT_005e0b38 + (i) * 0x5e8)) * 24;
        SECP(DAT_005e0b60, i) = p;
        p += (*(unsigned int *)((char *)&DAT_005e0b5c + (i) * 0x5e8)) * 20;
        SECP(DAT_005e0b68, i) = p;
        p += (*(unsigned int *)((char *)&DAT_005e0b64 + (i) * 0x5e8)) * 20;
        SECP(DAT_005e0b70, i) = p;
        SECP(DAT_005e0b78, i) = p + (*(unsigned int *)((char *)NFS4_BLK(DAT_005e0b6c) + (i) * 0x5e8)) * 16;
        LOADCUR = p + (*(unsigned int *)((char *)&DAT_005e0b6c + (i) * 0x5e8)) * 16 + (*(unsigned int *)((char *)&DAT_005e0b74 + (i) * 0x5e8)) * 16;
        for (j = 0; j <= 10; j++) {
            if ((*(int *)((char *)&g_sector_base + base + j * 4)) == 0) {
                (*(char **)PSLOT_DATA((char *)NFS4_BLK(DAT_005e05e0) + base + j * 4)) = 0;
            } else {
                (*(char **)PSLOT_DATA((char *)NFS4_BLK(DAT_005e05e0) + base + j * 4)) = LOADCUR;
                LOADCUR += (*(int *)((char *)&g_sector_base + base + j * 4)) * 0xd;
            }
        }
        trkload_fix_chunk_pointers(((int *)((char *)&DAT_005e0b18 + (i) * 0x5e8)));
        trkload_fix_chunk_pointers(((int *)((char *)&DAT_005e0b20 + (i) * 0x5e8)));
        trkload_fix_chunk_pointers(((int *)((char *)&DAT_005e0b28 + (i) * 0x5e8)));
        trkload_fix_chunk_pointers(((int *)((char *)&DAT_005e0b30 + (i) * 0x5e8)));
    }
    trkload_read_bytes((void *)&g_obj_tbl_count, 4);
    trkload_fix_chunk_pointers((int *)&g_obj_tbl_count);
    trkload_read_bytes((void *)&g_prop_tbl_count, 4);
    trkload_fix_chunk_pointers((int *)&g_prop_tbl_count);
    g_dyn_count = g_prop_tbl_count;
}

/* allocates the moving-object array; for each type-3 object entry computes its bounding box size */
/* 0x432bc0 */
void trkload_build_moving_objects(void)
{
    int i, k;
    int *e;
    float *v;
    CC_F32 float mn[3], mx[3];
    CC_F32 double scale;

    if (g_obj_tbl_count == 0)
        return;
    g_moving_objs = (unsigned char *)mem_alloc(&DAT_00592856, g_obj_tbl_count * PSIZE(MovingObj), 0);
    memclear(g_moving_objs, g_obj_tbl_count * PSIZE(MovingObj));
    for (i = 0; i < g_obj_tbl_count; i++) {
        e = (int *)(g_obj_tbl_entries + i * 0x34);
        MOBJ_ANIM(MOBJ(i)) = 0;
        if (e[8] != 0 && e[0] == 3) {
            e[0] = 5;
            *(int *)(MOBJ(i) + 0x30) = (g_track == 3) ? 1 : 0;
            MOBJ_ANIM(MOBJ(i)) = EP(e, 0x1c);
            EP(e, 0x1c) = (char *)MOBJ(i);
            v = *(float **)PSLOT_BUF(g_track_blob, g_obj_tbl_entries + i * 0x34 + 0x24);
            mn[0] = v[0]; mn[1] = v[1]; mn[2] = v[2];
            mx[0] = mn[0]; mx[1] = mn[1]; mx[2] = mn[2];
            for (k = 1; k < e[8]; k++) {
                v += 3;
                if (v[0] < mn[0]) mn[0] = v[0];
                if (v[1] < mn[1]) mn[1] = v[1];
                if (v[2] < mn[2]) mn[2] = v[2];
                if (v[0] > mx[0]) mx[0] = v[0];
                if (v[1] > mx[1]) mx[1] = v[1];
                if (v[2] > mx[2]) mx[2] = v[2];
            }
            scale = DAT_00592859;
            /* the original keeps the float difference unrounded on the x87 stack */
            *(float *)(MOBJ(i) + 0x38) = ((double)mx[0] - (double)mn[0]) * scale;
            *(float *)(MOBJ(i) + 0x3c) = ((double)mx[1] - (double)mn[1]) * scale;
            *(float *)(MOBJ(i) + 0x40) = ((double)mx[2] - (double)mn[2]) * scale;
        }
    }
}

/* initialises dynamic body instances (stride 0x224) from the property table entries' specs
   (the original passes a leftover ECX as a third dynprop_init_body argument, which is unused) */
/* 0x432e40 */
void trkload_init_sector_instances(void)
{
    int i, k;
    unsigned int *spec;
    unsigned int *dst;

    for (i = 0; i < g_dyn_count; i++) {
        spec = *(unsigned int **)PSLOT_BUF(g_track_blob, g_prop_tbl_entries + i * 0x34 + 0x1c);
        dynprop_init_body((void *)((char *)&g_dyn_bodies + i * 0x224), spec);
        dst = (unsigned int *)((char *)&DAT_005cf58c + i * 0x224);
        for (k = 0; k < 0x12; k++)
            dst[k] = spec[k];
        EP(g_prop_tbl_entries + i * 0x34, 0x1c) = (char *)&g_dyn_bodies + i * 0x224;
    }
}

/* parse, sky, colour passes, moving objects, instances, with abort polls between */
/* 0x432f00 */
void trkload_load_track_data(void)
{
    main_poll_load_abort();
    trkload_parse_track_file();
    main_poll_load_abort();
    sky_init();
    trkload_adjust_all_colors();
    main_poll_load_abort();
    if ((*(unsigned int *)&g_render_flags) & 1)
        trkload_grayscale_all();
    trkload_build_moving_objects();
    trkload_init_sector_instances();
    main_poll_load_abort();
}

/* frees the loaded track blob and the moving-object array */
/* 0x432f40 */
void trkload_free(void)
{
    if (g_track_blob != NULL) {
        mem_free(g_track_blob);
        g_track_blob = NULL;
    }
    if (g_moving_objs != NULL) {
        mem_free(g_moving_objs);
        g_moving_objs = NULL;
    }
}

/* resolves the track file path; tries the variant path first when DAT_007c4cf8 is set */
/* 0x432f80 */
char *trkload_get_track_file(char *name)
{
    char buf[256];
    char *path;

    if (g_opt_mir != 0) {
        sprintf(buf, &DAT_00592861, name);
        path = world_make_track_dir_path(buf);
        if (file_exists(path) != 0)
            return path;
    }
    return world_make_track_dir_path(name);
}
