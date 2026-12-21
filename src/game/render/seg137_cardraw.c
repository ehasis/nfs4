/* seg137: car drawing (cardraw_*): license plate, driver offset, model loading, wheels, lighting,
   LOD selection and the per-frame draw of every car. */
#include "nfs4.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>


/* v[0..2] *= 1/s with the reciprocal kept in x87 extended precision (as the original does) */

#define CAR_B(car, off)  (*(unsigned char *)((char *)(car) + (off)))
#define CAR_I(car, off)  (*(int *)((char *)(car) + (off)))
#define CAR_U(car, off)  (*(unsigned int *)((char *)(car) + (off)))
#define CAR_F(car, off)  (*(float *)((char *)(car) + (off)))
#define CAR_P(car, off)  ((float *)((char *)(car) + (off)))
#define CAR_PTR(car, off) (*(char **)PSLOT(Car, car, off))   /* pointer field of a Car (R09b: PSLOT; off a literal) */

/* render node arena (rframe): the cursor and base are pointers kept in int words of the data block (slots.tsv) */
#define ARENA_CUR        (*(char **)&g_arena_cursor)
#define ARENA_BASE       (*(char **)&g_node_base)
#define ARENA_ALIGN(p, n) ((char *)(((uintptr_t)(p) + (n)) & ~(uintptr_t)0x1f))
#define ARENA_OVER()     ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit)
/* the render nodes built here are RPoly nodes of the arena (option B of spec R09b T06/D33, as seg026 and seg059):
   on x86-64 with the layout the header pointers live in the block of RPoly right after the header (PSLOT(RPoly,
   ...), the C members of RPoly), and the body (+0x20 on) moves past the block by RP_SHIFT; a record of i686 size n
   takes RP_SIZE(n) in the arena (0x40 -> 0x80, 0xa0 -> 0xe0, 0xc0 -> 0x100) */
#define RP_SHIFT         (PSIZE(RPoly) - 0x20)
#define RP_SIZE(n)       (((n) + RP_SHIFT + 0x1f) & ~0x1f)
/* the sector records (g_sector_base, stride 0x5e8) lie in the data block: their pointers are in the mirror */
#define SEC_PTR(sec, off) (*(char **)PSLOT_DATA((char *)(sec) + (off)))
/* environment-map record: a pointer kept in an int word of the data block (slots.tsv) */
#define ENV_REC          (*(char **)&DAT_008aa39c)
/* helicopter car table: pointers in int words of the data block (slots.tsv) */
#define HELI_CAR(i)      (((char **)&g_heli_cars)[i])

/* draws the license plate quad of a car; returns the render list with the new polygon */
/* 0x507900 */
RList cardraw_draw_license_plate(int *view, Car *car, float *offset, float *mat, unsigned int depth)
{
    RList list = g_empty_list;
    unsigned int light = car->light_color;
    unsigned int light2 = car->light_color;
    float *pos = NULL;
    int euro = 0;
    int idx = 0;
    int idx2;
    CC_F32 float a[3];
    CC_F32 float b[3];
    float v[12];
    float w[12];
    CC_F32 float sx, h;
    int k;
    unsigned char *flags;
    float *v0, *v1, *v2, *v3;

    if (CAR_I(car, 0x5f4) != 0)
        light = 0xffffffff;
    idx = mrc_find_dummy_by_name(car->model, ":LICENSE");
    if (idx >= 0) {
        pos = &car->model->dummy_pos[0][0] + idx * 3;
        euro = strstr((char *)&car->model->dummy_names[idx], "EURO") != NULL;
        if (car->lod_level < 2u) {
            if (car->lod_level == 1u) {
                idx2 = mrc_find_dummy_by_name(car->model, ":LICMED");
                if (idx2 >= 0)
                    pos = &car->model->dummy_pos[0][0] + idx2 * 3;
            }
        } else if (car->lod_level < 3u) {
            idx2 = mrc_find_dummy_by_name(car->model, ":LICLOW");
            if (idx2 >= 0)
                pos = &car->model->dummy_pos[0][0] + idx2 * 3;
        } else if (car->lod_level == 3u) {
            return list;
        }
    }
    if (pos != NULL && car->dummy_detached[idx] == 0) {
        if (euro) {
            sx = (0.0f <= pos[2]) ? -0.3f : 0.3f;
            h = 0.05f;
        } else {
            sx = (0.0f <= pos[2]) ? -0.2f : 0.2f;
            h = 0.08f;
        }
        a[0] = sx; a[1] = 0; a[2] = 0;
        b[0] = 0; b[1] = h; b[2] = 0;
        for (k = 0; k < 3; k++) {
            v[k] = pos[k] - a[k];
            v[k] = v[k] + b[k];
            v[3 + k] = pos[k] + a[k];
            v[3 + k] = v[3 + k] + b[k];
            v[6 + k] = pos[k] + a[k];
            v[6 + k] = v[6 + k] - b[k];
            v[9 + k] = pos[k] - a[k];
            v[9 + k] = v[9 + k] - b[k];
        }
        mat3_xform_vec3_array_add(4, v, mat, offset, w);
        {
            float rec[32];
            RPoly *poly;
            char *pc;
            char *cur;

            clip_transform_project_verts(4, w, (float *)((char *)view + 0x44), (float *)((char *)view + 0x38), rec);
            flags = (unsigned char *)rec;
            v0 = rec; v1 = rec + 8; v2 = rec + 16; v3 = rec + 24;
            if ((((flags[0x14] | flags[0x34]) | flags[0x54]) | flags[0x74]) & 0x10
                || ((v2[0] - v1[0]) * (v0[1] - v1[1]) < (v2[1] - v1[1]) * (v0[0] - v1[0])) == g_backface
                || ((v3[0] - v2[0]) * (v0[1] - v2[1]) < (v3[1] - v2[1]) * (v0[0] - v2[0])) == g_backface) {
                /* allocate the polygon node (0xc0 bytes, 32-byte aligned; x86-64 RP_SIZE(0xc0)) from the render arena */
                cur = ARENA_CUR;
                ARENA_CUR = ARENA_ALIGN(cur, RP_SIZE(0xc0) + 0x1f);
                if (ARENA_OVER()) {
                    fatal_error("Render_GetTm() raM out of raN\n");
                } else {
                    float *r0, *r1, *r2, *r3;
                    poly = (RPoly *)cur;
                    pc = (char *)poly;
                    r0 = (float *)(pc + (0x40 + RP_SHIFT)); r1 = (float *)(pc + (0x60 + RP_SHIFT));
                    r2 = (float *)(pc + (0x80 + RP_SHIFT)); r3 = (float *)(pc + (0xa0 + RP_SHIFT));
                    poly->type = 0;
                    poly->next = NULL;
                    *(short *)(pc + 6) = 2;
                    poly->mat = (void *)&DAT_00828f5c;
                    poly->verts[0] = r0; poly->verts[1] = r1; poly->verts[2] = r2; poly->verts[3] = r3;
                    *(unsigned int *)(pc + 0x1c) = *(unsigned int *)(rec + 2);
                    memcpy(r0, rec, 0x20);
                    memcpy(r1, rec + 8, 0x20);
                    memcpy(r2, rec + 16, 0x20);
                    memcpy(r3, rec + 24, 0x20);
                    if (g_render_mode == 0) {
                        *(unsigned int *)(r3 + 2) = depth;
                        r2[2] = r3[2];
                        r1[2] = r2[2];
                        r0[2] = r1[2];
                    }
                    if (g_mirror != 0) {
                        r0[6] = car->plate_uv[2]; r0[7] = car->plate_uv[1];
                        r1[6] = car->plate_uv[0]; r1[7] = car->plate_uv[1];
                        r2[6] = car->plate_uv[0]; r2[7] = car->plate_uv[3];
                        r3[6] = car->plate_uv[2]; r3[7] = car->plate_uv[3];
                    } else {
                        r0[6] = car->plate_uv[0]; r0[7] = car->plate_uv[1];
                        r1[6] = car->plate_uv[2]; r1[7] = car->plate_uv[1];
                        r2[6] = car->plate_uv[2]; r2[7] = car->plate_uv[3];
                        r3[6] = car->plate_uv[0]; r3[7] = car->plate_uv[3];
                    }
                    *(unsigned int *)(r0 + 4) = light;
                    *(unsigned int *)(r1 + 4) = light;
                    *(unsigned int *)(r2 + 4) = light2;
                    *(unsigned int *)(r3 + 4) = light2;
                    list = rframe_make_list_range(poly);
                }
            }
        }
    }
    return list;
}

/* keeps '-', digits, A-Z and Latin-1 uppercase; lowercase a-z and 0xe0..0xff are mapped down by 0x20 */
/* 0x507f70 */
unsigned char cardraw_plate_char_upper(unsigned char c)
{
    if (c != '-' && (c < 0x30 || c > 0x39) && (c < 0x41 || c > 0x5a)
        && ((c > 0x60 && c < 0x7b) || ((c < 0xc0 || c > 0xdf) && c > 0xdf)))
        return (unsigned char)(c + 0xe0);
    return c;
}

/* builds the 128x128 license plate atlas (8 racers, 64x32 cells) from plate.fsh glyphs and uploads it */
/* 0x508000 */
void cardraw_load_plate_textures(void)
{
    char name[256];
    char tag[256];
    char path[256];
    int handle;
    short *fsh;
    unsigned char *tbuf;
    unsigned short *atlas;
    int i, len, j, w, h, x0, y0, x, y;
    Car *car;
    int tw, th, e;
    unsigned short *src;
    unsigned short *dst;
    char *en;
    int country = 0;
    int dummy;

    sprintf(path, "%splate.fsh", main_get_dir_string(3));
    fsh = file_load_alloc(path, 0x10);
    tbuf = mem_alloc(&DAT_0059e158, 0x8014, 0x10);
    atlas = (unsigned short *)(tbuf + 0x10);
    memset(atlas, 0xffff, 0x8000);
    for (i = 0; i < g_661a64 && i < 8; i++) {
        car = g_car_ptrs_racers[i];
        w = 0;
        h = 0;
        country = 0;
        dummy = mrc_find_dummy_by_name(car->model, ":LICENSE");
        if (dummy >= 0 && strstr((char *)&car->model->dummy_names[dummy], "EURO") != NULL)
            country = 1;
        strcpy(name, car->setup->name);
        len = strlen(name);
        if (len >= 8)
            len = 7;
        for (j = 0; j < len; j++) {
            if (name[j] == ' ') {
                w += 5;
            } else {
                sprintf(tag, "%04x", cardraw_plate_char_upper(name[j]));
                en = (char *)(fsh_find_entry_by_tag_b(fsh, (int *)tag));
                if (en != 0) {
                    w += *(short *)(en + 4);
                    e = *(short *)(en + 6);
                    if (e < h)
                        e = h;
                    h = e;
                }
            }
        }
        if (w > 0x40)
            w = 0x40;
        if (h > 0x20)
            h = 0x20;
        x0 = (i & 1) ? 0x40 : 0;
        y0 = (i / 2) << 5;
        en = (char *)(fsh_find_entry_by_tag_b(fsh, (int *)&DAT_0059e16c));
        if (en != 0) {
            src = (unsigned short *)(en + 0x10);
            for (y = y0; y < y0 + 0x20 && y < 0x80; y++)
                for (x = x0; x < x0 + 0x40 && x < 0x80; x++) {
                    atlas[y * 0x80 + x] = *src;
                    src++;
                }
        }
        car->plate_uv[0] = (float)x0 * DAT_0059e177;
        car->plate_uv[1] = (float)y0 * DAT_0059e177;
        car->plate_uv[2] = car->plate_uv[0] + DAT_0059e17b;
        car->plate_uv[3] = car->plate_uv[1] + DAT_0059e17f;
        x0 = x0 + (0x20 - w / 2);
        y0 = y0 + (0x10 - h / 2);
        for (j = 0; j < len; j++) {
            sprintf(tag, "%04x", cardraw_plate_char_upper(name[j]));
            en = (char *)(fsh_find_entry_by_tag_b(fsh, (int *)tag));
            if (name[j] == ' ') {
                x0 += 5;
            } else if (en != 0) {
                tw = *(short *)(en + 4);
                th = *(short *)(en + 6);
                src = (unsigned short *)(en + 0x10);
                for (y = y0; y < y0 + th && y < 0x80; y++)
                    for (x = x0; x < x0 + tw && x < 0x80; x++) {
                        dst = &atlas[y * 0x80 + x];
                        *dst = *dst ^ *src;
                        src++;
                    }
                x0 += tw;
            }
        }
    }
    *(int *)tbuf = 0x78;
    *(short *)(tbuf + 6) = 0x80;
    *(short *)(tbuf + 4) = 0x80;
    *(short *)(tbuf + 8) = 0;
    *(short *)(tbuf + 10) = 0;
    *(int *)(tbuf + 12) = 0;
    DAT_00828f5c = 0x80;
    DAT_00828f5e = 0x80;
    DAT_00828f60 = texture_create_texture_from_image(tbuf, &handle, ((char *)&DAT_00828f5c), 0x80, 4, &handle);
    mem_free(tbuf);
    mem_free(fsh);
}

/* driver position offset (z only) from the car model width and the car database category */
/* 0x5084d0 */
void cardraw_calc_driver_offset(Car *car)
{
    CC_F32 float width = car->model->dims[2];
    unsigned int cat = 0;
    CC_F32 float z = 0.0f;
    int idx = car->setup->car_index;

    if (idx >= 0 && idx < 0x32) {
        int id = cardb_id_to_index(car->setup->car_id);
        cat = (unsigned char)cardb_get_field_3b9(id);
    }
    if (cat == 0)
        z = width * DAT_0059e187;
    else if (cat < 2)
        z = -width * DAT_0059e18f;
    else if (cat == 2)
        z = -width * DAT_0059e187;
    car->driver_offset[0] = 0.0f;
    car->driver_offset[1] = 0.0f;
    car->driver_offset[2] = z;
}

/* siren light colors of a cop car; models 0xc, 0xd and 0x16 have them swapped */
/* 0x508590 */
void cardraw_set_siren_colors(Car *car)
{
    unsigned int other = 0xffff8080;
    int idx = car->setup->car_index;
    unsigned int id;

    if (idx >= 0 && idx < 0x32 && (id = car->setup->car_id, id > 0xb) && (id < 0xd || id == 0x16))
        other = 0xff8080ff;
    car->siren_color_a = 0xff8080ff;
    car->siren_color_b = other;
}

/* paints the car colour into the template pixels (ARGB 0xffbe9664) of a TGA texture */
/* 0x508610 */
void cardraw_recolor_texture(Car *car, Mrc *mrc, unsigned char *tex)
{
    int out_a[5];
    int out_b;
    int w, h, n, i;
    unsigned int *px;

    if (tex != NULL && mrc != NULL && mrc->tint_table_c[0] == 0x7f46be1eu) {
        aidrv_get_profile_assets(car, &out_a[0], &out_b);
        w = tex[0xd] * 0x100 + tex[0xc];
        h = tex[0xf] * 0x100 + tex[0xe];
        px = (unsigned int *)(tex + *tex + 0x12);
        n = w * h;
        for (i = 0; n - i != 0 && i <= n; i++) {
            if (*px == 0xffbe9664u)
                *px = out_b;
            px++;
        }
        for (i = 0; i < 0x10; i++)
            mrc->tint_table_c[i] = out_a[0];
    }
}

/* loads <name>.fce from the archive into a new Mrc and its texture <name>00.tga (or the country
   variant for cops), optionally tinted by color; returns NULL on failure */
/* 0x508770 */
Mrc *cardraw_load_fce_model(Car *car, char *name, int max_size, unsigned char *color, char *archive)
{
    unsigned int buf[65];
    int hsv[4];
    int rgba[4];
    unsigned int offset = 0;
    unsigned int size = 0;
    Mrc *mrc;
    void *src;
    unsigned int *found;
    unsigned char *tex;
    int *hsv_p;
    void *copy_out;
    int rc;

    hsv[0] = DAT_00828f68; hsv[1] = DAT_00828f6c;
    hsv[2] = DAT_00828f70; hsv[3] = DAT_00828f74;
    rgba[0] = DAT_00828f78; rgba[1] = DAT_00828f7c;
    rgba[2] = DAT_00828f80; rgba[3] = DAT_00828f84;

    sprintf((char *)buf, "%s.fce", name);
    archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
    if (offset == 0 || size == 0)
        return NULL;
    src = (void *)(archive + offset);
    mrc = mem_alloc(&DAT_0059e19e, size, 0);
    if (mrc == NULL)
        return NULL;
    bcopy(src, mrc, size);
    if (mrc_init_object(mrc) == NULL) {
        mem_free(mrc);
        return NULL;
    }
    if (g_mirror != 0)
        mrc_mirror_model_x(mrc);
    sprintf((char *)buf, "%s00.tga", name);
    if ((CAR_B(car, 0x1f8) & 0x20) == 0) {
        archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
    } else {
        switch (g_track) {
        case 0:
        case 5:
            found = archive_find_entry((unsigned int *)archive, (unsigned int *)&DAT_0059e1b1, 0, &offset, &size);
            if (found == NULL)
                archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
            break;
        case 1:
            found = archive_find_entry((unsigned int *)archive, (unsigned int *)&DAT_0059e1a8, 0, &offset, &size);
            if (found == NULL)
                archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
            break;
        default:
            if (platform_is_variant_4() == 0) {
                archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
            } else {
                found = archive_find_entry((unsigned int *)archive, (unsigned int *)&DAT_0059e1c1, 0, &offset, &size);
                if (found == NULL)
                    archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
            }
            break;
        case 4:
            found = archive_find_entry((unsigned int *)archive, (unsigned int *)&DAT_0059e1b8, 0, &offset, &size);
            if (found == NULL)
                archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
        }
    }
    if (offset == 0 || size == 0)
        return NULL;
    tex = (unsigned char *)(archive + offset);
    hsv_p = NULL;
    if (color != NULL) {
        rgba[0] = color[0];
        rgba[1] = color[1];
        rgba[2] = color[2];
        rgba[3] = color[3];
        mrc_rgb_to_hsv(rgba, hsv);
        hsv_p = hsv;
        CAR_I(car, 0xa20) = hsv[0];
        CAR_I(car, 0xa24) = hsv[1];
        CAR_I(car, 0xa28) = hsv[2];
    }
    copy_out = NULL;
    if (g_conntype != 1 && car == g_car_ptrs_all[g_local_slot])
        copy_out = ((char *)&g_dash_pix_off);
    if ((CAR_B(car, 0x1f8) & 8) != 0)
        cardraw_recolor_texture(car, mrc, tex);
    rc = mrc_init_object_tga(mrc, tex, max_size, 0, (unsigned char *)hsv_p, 1, copy_out);
    if (rc != 0) {
        mrc_free_object(mrc);
        return NULL;
    }
    if (copy_out != NULL)
        dash_load(archive, mrc->texture_handles[0], mrc, (unsigned char *)hsv_p);
    return mrc;
}

/* loads <name>.fce without texture (shares the texture handle of the car's own model) */
/* 0x508ad0 */
Mrc *cardraw_load_fce_simple(Car *car, char *name, char *archive)
{
    unsigned int buf[128];
    unsigned int offset, size;
    Mrc *mrc;
    int handle;

    sprintf((char *)buf, "%s.fce", name);
    archive_find_entry_wrap((unsigned int *)archive, buf, 0, &offset, &size);
    mrc = mem_alloc(&DAT_0059e1d0, size, 0);
    bcopy((void *)(archive + offset), mrc, size);
    handle = (*(Mrc **)PSLOT(Car, car, 0xa18))->texture_handles[0];
    mrc->texture_handles[0] = handle;
    mrc_init_object(mrc);
    if (g_mirror != 0)
        mrc_mirror_model_x(mrc);
    return mrc;
}

/* remembers the frame counter at which the car drawing was last reset */
/* 0x508b80 */
void cardraw_mark_frame(void)
{
    g_last_frame = g_frame_tick;
}

/* picks the car texture size from the 3D card capabilities and resets the lights */
/* 0x508b90 */
void cardraw_init_session(void)
{
    unsigned char *info = ((unsigned char *(*)(void))p_THRASH_about)();

    if ((info[0x75] & 0x80) == 0
        && ((*(unsigned int *)(info + 0x74) & 0xf) != 1 || *(int *)(info + 0x70) <= 0x200000)
        && *(int *)(info + 0x70) <= 0x400000)
        DAT_005bed00 = 0x80;
    else
        DAT_005bed00 = 0x100;
    DAT_005becfc = 0x100;
    mrc_init_light_defaults();
    g_last_frame = g_frame_tick;
}

/* 0x508c20 */
void cardraw_shutdown(void)
{
    dash_unload();
    mrc_init_light_defaults();
}

/* loads cop.fce and its cop.art textures from the archive */
/* 0x508c30 */
int *cardraw_load_cop_art(char *archive)
{
    char name[260];
    unsigned int offset, size;
    Mrc *mrc;
    void *src;

    strcpy(name, "cop.fce");
    archive_find_entry_wrap((unsigned int *)archive, (unsigned int *)name, 0, &offset, &size);
    if (offset == 0 || size == 0)
        return NULL;
    src = (void *)(archive + offset);
    mrc = mem_alloc(&DAT_0059e1d9, size, 0);
    if (mrc == NULL)
        return NULL;
    bcopy(src, mrc, size);
    if (mrc_init_object(mrc) == NULL) {
        mem_free(mrc);
        return NULL;
    }
    strcpy(name, "cop.art");
    archive_find_entry_wrap((unsigned int *)archive, (unsigned int *)name, 0, &offset, &size);
    if (offset == 0 || size == 0)
        return NULL;
    mrc_build_car_textures(mrc, (int *)(archive + offset), 0x20, NULL);
    return (int *)mrc;
}

/* loads the model of a car (own .fce or shared with another car of the same kind) and the wheel sizes */
/* 0x508d70 */
int cardraw_load_car(Car *car, char *archive)
{
    char path[260];
    CC_F32 float wsize[3];
    int tex_size;
    int variant;
    int idx;
    int i, part;
    int found;
    unsigned char *color;
    Car *other;
    char *suffix;
    float *ws;

    wsize[0] = DAT_005bed04;
    wsize[1] = DAT_005bed08;
    wsize[2] = DAT_005bed0c;
    if ((car->flags & 0x20) != 0)
        cardraw_set_siren_colors(car);
    if ((car->flags & 0x20) != 0 && car->model2 == NULL)
        car->model2 = (Mrc *)cardraw_load_cop_art(archive);
    tex_size = DAT_005bed00;
    if (car == g_car_ptrs_all[g_local_slot])
        tex_size = DAT_005becfc;
    if (g_trackmode == 4 && (variant = car->setup->variant) != 0) {
        suffix = cardb_get_path_suffix(g_racer_setups[car->car_id].car_index);
        sprintf(path, "%s%d", suffix, variant);
    } else {
        strcpy(path, cardb_get_path_suffix(g_racer_setups[car->car_id].car_index));
    }
    idx = car->setup->car_index;
    if (idx < 0 || idx > 0x31 || ((car->flags & 0x20) != 0 && car != g_car_ptrs_all[g_local_slot])) {
        found = 0;
        for (i = 0; i < g_all_car_count; i++) {
            other = g_car_ptrs_all[i];
            idx = other->setup->car_index;
            if ((idx < 0 || idx > 0x31 || ((other->flags & 0x20) != 0 && other != g_car_ptrs_all[g_local_slot]))
                && other != car && other->model != NULL && other->setup->car_index == car->setup->car_index) {
                car->model = cardraw_load_fce_simple(other, path, archive);
                found = 1;
                break;
            }
        }
        if (found)
            goto loaded;
        color = NULL;
    } else {
        color = g_racer_setups[car->car_id].paint_rgba;
    }
    car->model = cardraw_load_fce_model(car, path, tex_size, color, archive);
loaded:
    if (car->model == NULL)
        return -1;
    if (car == g_car_ptrs_all[g_local_slot] && g_loaded_flag == 1) {
        g_cardraw_player_mrc = cardraw_load_fce_simple(car, path, archive);
        g_cardraw_player_mrc->texture_handles[0] = DAT_008aa358;
    }
    cardraw_calc_driver_offset(car);
    for (i = 0; i < 4; i++) {
        ws = CAR_P(car, 0xa2c + i * 12);
        ws[0] = wsize[0]; ws[1] = wsize[1]; ws[2] = wsize[2];
    }
    part = mrc_find_part_by_name(car->model, ":HLFW");
    if (part >= 0 || (part = mrc_find_part_by_name(car->model, ":MLFW"), part >= 0))
        mrc_get_part_size(car->model, part, CAR_P(car, 0xa2c));
    part = mrc_find_part_by_name(car->model, ":HRFW");
    if (part >= 0 || (part = mrc_find_part_by_name(car->model, ":MRFW"), part >= 0))
        mrc_get_part_size(car->model, part, CAR_P(car, 0xa38));
    part = mrc_find_part_by_name(car->model, ":HRRW");
    if (part >= 0 || (part = mrc_find_part_by_name(car->model, ":MLRW"), part >= 0))
        mrc_get_part_size(car->model, part, CAR_P(car, 0xa44));
    part = mrc_find_part_by_name(car->model, ":HLRW");
    if (part >= 0 || (part = mrc_find_part_by_name(car->model, ":MRRW"), part >= 0))
        mrc_get_part_size(car->model, part, CAR_P(car, 0xa50));
    car->unk_ad0 = 0;
    idx = car->setup->car_index;
    if (idx >= 0 && idx < 0x32 && cardb_flag_0x08(car->setup->car_index) == 0) {
        if (cardb_flag_0x200(car->setup->car_index) == 0) {
            if (cardb_flag_0x100(car->setup->car_index) != 0)
                car->unk_ad0 = 1;
        } else {
            car->unk_ad0 = 2;
        }
    }
    return 0;
}

/* frees the car's models; other cars that shared the model get NULL */
/* 0x509220 */
void cardraw_free_car(Car *car)
{
    Mrc *mrc = car->model;
    int i;

    if (car == g_car_ptrs_all[g_local_slot] && g_loaded_flag == 1 && g_cardraw_player_mrc != NULL) {
        mrc_free_object(g_cardraw_player_mrc);
        g_cardraw_player_mrc = NULL;
    }
    if (car->model2 != NULL) {
        mrc_free_object(car->model2);
        car->model2 = NULL;
    }
    if (mrc != NULL) {
        mrc_free_object(mrc);
        for (i = 0; i < g_all_car_count; i++) {
            if (g_car_ptrs_all[i]->model == mrc)
                g_car_ptrs_all[i]->model = NULL;
        }
    }
}

/* screen classification bounds (bits 1,2 = x, 4,8 = y, 0x10 = behind) */

/* draws the polygons of one wheel/shadow node (piece table 0x5e05b4, stride 0x5e8) projected
   through a basis m scaled by 1/sx and 1/sz */
/* 0x5092f0 */
void cardraw_submit_wheel_polys(int *view, float a, int node, float p0, float p1, float p2, float p3, float p4,
                                float p5, float p6, float p7, float p8, float ox, float oy, float oz,
                                float sx, float sy, float sz, unsigned int color, void *material)
{
    float m[9];
    float tm[9];
    CC_F32 float e[3];
    CC_F32 float l[3];
    float t[3];
    CC_F32 float invz;
    char *nb;
    int nverts, nfaces;
    char *faces;
    char *cur, *scr_buf, *flag_buf, *vbuf, *pnode;
    float *vp;
    float *sv;
    unsigned char *fl;
    RList list;
    int j, idx;
    unsigned short *q;
    float *rec;
    float *vtx;
    unsigned int bits;
    unsigned int f;
    float *mat;
    float *tr;

    (void)sy;
    m[0] = p0; m[1] = p1; m[2] = p2; m[3] = p3; m[4] = p4; m[5] = p5; m[6] = p6; m[7] = p7; m[8] = p8;
    nb = (char *)&g_sector_base + node * 0x5e8;
    nfaces = *(int *)(nb + 0x584);
    nverts = *(int *)(nb + 0x68);
    faces = SEC_PTR(nb, 0x5a0);
    list = g_empty_list;
    if (sx == 0.0f || sz == 0.0f)
        return;
    cc_scale3_recip(&m[0], sx);
    cc_scale3_recip(&m[6], sz);
    mat3_transpose(m, tm);
    cur = ARENA_CUR;
    scr_buf = cur;
    ARENA_CUR = cur + nverts * 8;
    ARENA_CUR = ARENA_ALIGN(ARENA_CUR, 0x1f);
    if (ARENA_OVER()) {
        fatal_error("Render_GetTm() raM out of raN\n");
        return;
    }
    cur = ARENA_CUR;
    flag_buf = cur;
    ARENA_CUR = cur + nverts;
    ARENA_CUR = ARENA_ALIGN(ARENA_CUR, 0x1f);
    if (ARENA_OVER()) {
        fatal_error("Render_GetTm() raM out of raN\n");
        return;
    }
    vp = (float *)SEC_PTR(nb, 0x70);
    sv = (float *)scr_buf;
    fl = (unsigned char *)flag_buf;
    while (--nverts != -1) {
        e[0] = vp[0] - ox;
        e[1] = vp[1] - oy;
        e[2] = vp[2] - oz;
        l[0] = e[0] * tm[0] + e[1] * tm[3] + e[2] * tm[6];
        l[1] = e[0] * tm[1] + e[1] * tm[4] + e[2] * tm[7];
        l[2] = e[0] * tm[2] + e[1] * tm[5] + e[2] * tm[8];
        sv[0] = (l[0] + 1.0) * DAT_0059e217;
        sv[1] = (l[2] + 1.0) * DAT_0059e217;
        *fl = 0;
        if (0.0f <= sv[0]) {
            if (*(int *)&sv[0] > 0x3f800000)
                *fl |= 4;
        } else {
            *fl |= 1;
        }
        if (0.0f <= sv[1]) {
            if (*(int *)&sv[1] > 0x3f800000)
                *fl |= 8;
        } else {
            *fl |= 2;
        }
        sv += 2;
        vp += 3;
        fl++;
    }
    list = g_empty_list;
    mat = (float *)((char *)view + 0x44);
    tr = (float *)((char *)view + 0x38);
    while (--nfaces != -1) {
        q = (unsigned short *)(SEC_PTR(nb, 0x3c) + *(unsigned short *)(faces + 0xa) * 13);
        if (((((unsigned char *)flag_buf)[q[1]] & ((unsigned char *)flag_buf)[q[0]] & ((unsigned char *)flag_buf)[q[2]]
              & ((unsigned char *)flag_buf)[q[3]]) == 0)
            && *(short *)(faces + 0xe) >= 0x2000) {
            cur = ARENA_CUR;
            vbuf = cur;
            ARENA_CUR = ARENA_ALIGN(cur, 0x9f);
            if (ARENA_OVER()) {
                fatal_error("Render_GetTm() raM out of raN\n");
            } else {
                pnode = ARENA_CUR;
                ARENA_CUR = ARENA_ALIGN(pnode, RP_SIZE(0x40) + 0x1f);
                if (ARENA_OVER()) {
                    fatal_error("Render_GetTm() raM out of raN\n");
                } else {
                    for (j = 0; j < 4; j++) {
                        CC_F32 float x, y, z;

                        idx = q[j];
                        memcpy(t, SEC_PTR(nb, 0x70) + idx * 12, 12);
                        t[1] = t[1] + DAT_005bee58;
                        x = t[0]; y = t[1]; z = t[2];
                        t[0] = (x * mat[0] + y * mat[3] + z * mat[6]) + tr[0];
                        t[1] = (x * mat[1] + y * mat[4] + z * mat[7]) + tr[1];
                        t[2] = (x * mat[2] + y * mat[5] + z * mat[8]) + tr[2];
                        if ((*(unsigned int *)&t[2] & 0x7fffffff) == 0)
                            *(unsigned int *)&t[2] = 0x37800080;
                        invz = 1.0f / t[2];
                        rec = (float *)(vbuf + j * 0x20);
                        *(unsigned int *)&rec[3] = *(unsigned int *)&invz;
                        *(unsigned int *)&rec[2] = *(unsigned int *)&t[2];
                        rec[0] = g_lens_x * invz * t[0] + g_proj_ox;
                        rec[1] = g_lens_y * invz * t[1] + g_proj_oy;
                        bits = *(unsigned int *)&rec[3];
                        if ((bits & 0x80000000u) == 0 && (int)bits < g_clip_zmax) {
                            f = 0;
                            bits = *(unsigned int *)&rec[1];
                            if ((bits & 0x80000000u) == 0 && (int)bits >= g_oc_ymin) {
                                if ((int)bits > g_oc_ymax)
                                    f = 4;
                            } else {
                                f = 8;
                            }
                            bits = *(unsigned int *)&rec[0];
                            if ((bits & 0x80000000u) == 0 && (int)bits >= g_oc_xmin) {
                                if ((int)bits > g_oc_xmax)
                                    f |= 2;
                            } else {
                                f |= 1;
                            }
                        } else {
                            f = 0x10;
                        }
                        *(unsigned char *)&rec[5] = (unsigned char)f;
                        vtx = (float *)scr_buf + idx * 2;
                        *(unsigned int *)&rec[6] = *(unsigned int *)&vtx[0];
                        *(unsigned int *)&rec[7] = *(unsigned int *)&vtx[1];
                    }
                    if ((((unsigned char *)vbuf)[0x14] & ((unsigned char *)vbuf)[0x34] & ((unsigned char *)vbuf)[0x54]
                         & ((unsigned char *)vbuf)[0x74]) == 0) {
                        RPoly *poly = (RPoly *)pnode;

                        poly->type = 0;
                        poly->next = NULL;
                        *(short *)((char *)poly + 6) = 0x82;
                        poly->verts[0] = vbuf + 0x20;
                        poly->verts[1] = vbuf;
                        poly->verts[2] = vbuf + 0x60;
                        poly->verts[3] = vbuf + 0x40;
                        poly->mat = material;
                        *(unsigned int *)(vbuf + 0x70) = color;
                        *(unsigned int *)(vbuf + 0x50) = *(unsigned int *)(vbuf + 0x70);
                        *(unsigned int *)(vbuf + 0x30) = *(unsigned int *)(vbuf + 0x50);
                        *(unsigned int *)(vbuf + 0x10) = *(unsigned int *)(vbuf + 0x30);
                        if (list.head != NULL) {
                            list.tail->next = poly;
                            list.tail = poly;
                        } else {
                            list.tail = poly;
                            list.head = list.tail;
                        }
                    }
                }
            }
        }
        faces += 0x18;
    }
    if (list.head != NULL)
        rframe_submit_list_or_alt2(view, (int *)&list, a - DAT_0086fa94);
}

/* 4 wheel contact points: corners at y = -half-height, rotated into the world, with their height above the ground plane in out[i*3+1] */
/* 0x5099c0 */
void cardraw_calc_wheel_points(Car *car, float *out)
{
    CC_F32 float half[3];
    float pts[12];
    int i;

    half[0] = CAR_F(car, 0x90);
    half[1] = CAR_F(car, 0x94);
    half[2] = CAR_F(car, 0x98);
    pts[0] = -half[0];
    pts[1] = -half[1];
    pts[2] = half[2];
    pts[3] = half[0];
    pts[4] = -half[1];
    pts[5] = half[2];
    pts[6] = half[0];
    pts[7] = -half[1];
    pts[8] = -half[2];
    pts[9] = -half[0];
    pts[10] = -half[1];
    pts[11] = -half[2];
    mat3_xform_vec3_array_add(4, pts, CAR_P(car, 0x34), CAR_P(car, 8), out);
    for (i = 0; i < 4; i++)
        out[i * 3 + 1] = vmath_point_height_in_frame(CAR_P(car, 0xa4), CAR_P(car, 0xc8), &out[i * 3]);
}

/* orthonormal basis (rows in m) built from the car orientation, up (0,1,0) and the car's third axis */
/* 0x509ab0 */
void cardraw_build_basis(Car *car, float *m)
{
    memcpy(m, CAR_P(car, 0x34), 9 * sizeof(float));
    m[3] = 0.0f;
    m[4] = 1.0f;
    m[5] = 0.0f;
    if (CAR_I(car, 0x44) < 0x3f000000) {
        if (CAR_I(car, 0x38) <= 0x3f000000) {
            vec3_cross(CAR_P(car, 0x4c), m + 3, m);
            vmath_vec3_normalize(m);
            vec3_cross(m, m + 3, m + 6);
            vmath_vec3_normalize(m + 6);
            return;
        }
        vec3_cross(m + 3, CAR_P(car, 0x4c), m);
        vmath_vec3_normalize(m);
        vec3_cross(m, m + 3, m + 6);
        vmath_vec3_normalize(m + 6);
    } else {
        vec3_cross(CAR_P(car, 0x34), m + 3, m + 6);
        vmath_vec3_normalize(m + 6);
        vec3_cross(m + 3, m + 6, m);
        vmath_vec3_normalize(m);
    }
}

/* classifies a projected vertex (record of 8 floats, flags byte at +0x14): bits 1,2 = x, 4,8 = y, 0x10 = behind */
static void cardraw_set_vertex_flags(float *rec)
{
    unsigned int bits;
    unsigned int f;

    bits = *(unsigned int *)&rec[3];
    if ((bits & 0x80000000u) == 0 && (int)bits < g_clip_zmax) {
        f = 0;
        bits = *(unsigned int *)&rec[1];
        if ((bits & 0x80000000u) == 0 && (int)bits >= g_oc_ymin) {
            if ((int)bits > g_oc_ymax)
                f = 4;
        } else {
            f = 8;
        }
        bits = *(unsigned int *)&rec[0];
        if ((bits & 0x80000000u) == 0 && (int)bits >= g_oc_xmin) {
            if ((int)bits > g_oc_xmax)
                f |= 2;
        } else {
            f |= 1;
        }
    } else {
        f = 0x10;
    }
    *(unsigned char *)&rec[5] = (unsigned char)f;
}

/* car shadow / underbody: either 4 wheel-contact points as one projected quad (close), or the shadow
   textured onto the track pieces under the car (far) */
/* 0x509be0 */
void cardraw_draw_body_polys(void *body, int *view, float a, void *b)
{
    Car *car = (Car *)body;
    float m[9];
    CC_F32 float ext[3];
    CC_F32 float d1, d2, d3, d4, v, r, fade;
    unsigned int color;
    int i, node;
    RList list;
    float pts[12];
    CC_F32 float pts2[12];
    CC_F32 float t[3];
    CC_F32 float invz;
    char *vbuf, *pnode;
    int neg;
    float *rec;
    float *mat;
    float *tr;

    if (CAR_PTR(car, 0x138) == 0 || CAR_PTR(car, 0x134) == 0)
        return;
    if ((g_render_flags & 1) == 0 && a < camera_get_zoom_scale(view) * DAT_0059e21f
        && *view != 1) {
        color = (*(unsigned int *)&DAT_005bec68);
        ext[0] = CAR_F(car, 0x90);
        ext[1] = CAR_F(car, 0x94);
        ext[2] = CAR_F(car, 0x98);
        cardraw_build_basis(car, m);
        d1 = vec3_dot(m, CAR_P(car, 0x34));
        d2 = vec3_dot(m, CAR_P(car, 0x40));
        d3 = vec3_dot(m + 6, CAR_P(car, 0x4c));
        d4 = vec3_dot(m + 6, CAR_P(car, 0x40));
        d1 = fabs(d1) * CAR_F(car, 0x90);
        d2 = fabs(d2) * CAR_F(car, 0x94);
        d3 = fabs(d3) * CAR_F(car, 0x98);
        d4 = fabs(d4) * CAR_F(car, 0x94);
        ext[0] = ((d1 >= d2) ? d1 : d2) + DAT_0059e227;
        ext[2] = ((d3 >= d4) ? d3 : d4) + DAT_0059e227;
        v = CAR_F(car, 0xdc) * DAT_0059e22b;
        if (v >= 0.0f)
            r = (v <= DAT_0059e22f) ? v : DAT_0059e22f;
        else
            r = 0.0f;
        fade = 1.0 - r;
        ext[0] = ext[0] * fade;
        ext[2] = ext[2] * fade;
        v = CAR_F(car, 0xdc) * DAT_0059e233;
        if (v >= 0.0f)
            r = (v <= DAT_0059e22f) ? v : DAT_0059e22f;
        else
            r = 0.0f;
        fade = 1.0 - r;
        color = ((((color >> 24) & 0xff) * cc_fistp(fade * DAT_0059e237)) << 8 & 0xff000000u)
                | (color & 0xffffff);
        cardraw_submit_wheel_polys(view, a, CAR_I(car, 0xfc), m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8],
                                   CAR_F(car, 8), CAR_F(car, 0xc), CAR_F(car, 0x10), ext[0], ext[1], ext[2], color,
                                   b);
        for (i = 0; i < 8; i++) {
            node = *(int *)(CAR_PTR(car, 0x134) + 0x5c8 + i * 4);
            if (node != -1)
                cardraw_submit_wheel_polys(view, a, node, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8],
                                           CAR_F(car, 8), CAR_F(car, 0xc), CAR_F(car, 0x10), ext[0], ext[1], ext[2],
                                           color, b);
        }
    } else {
        cardraw_calc_wheel_points(car, pts);
        for (i = 0; i < 4; i++) {
            *(unsigned int *)&pts2[i * 3] = *(unsigned int *)&pts[i * 3];
            *(unsigned int *)&pts2[i * 3 + 1] = *(unsigned int *)&pts[i * 3 + 1];
            *(unsigned int *)&pts2[i * 3 + 2] = *(unsigned int *)&pts[i * 3 + 2];
        }
        for (i = 0; i < 4; i++)
            pts2[i * 3 + 1] = DAT_005bee58 + pts2[i * 3 + 1];
        vbuf = ARENA_CUR;
        ARENA_CUR = ARENA_ALIGN(vbuf, 0x9f);
        if (ARENA_OVER()) {
            fatal_error("Render_GetTm() raM out of raN\n");
            return;
        }
        pnode = ARENA_CUR;
        ARENA_CUR = ARENA_ALIGN(pnode, RP_SIZE(0xa0) + 3);
        if (ARENA_OVER()) {
            fatal_error("Render_GetTm() raM out of raN\n");
            return;
        }
        neg = (0.0f > CAR_F(car, 0x44));
        mat = (float *)((char *)view + 0x44);
        tr = (float *)((char *)view + 0x38);
        for (i = 0; i < 4; i++) {
            CC_F32 float x = pts2[i * 3], y = pts2[i * 3 + 1], z = pts2[i * 3 + 2];

            t[0] = x * mat[0] + y * mat[3] + z * mat[6];
            t[1] = x * mat[1] + y * mat[4] + z * mat[7];
            t[2] = x * mat[2] + y * mat[5] + z * mat[8];
            t[0] = t[0] + tr[0];    /* this path rounds the rotated point to float before adding the offset */
            t[1] = t[1] + tr[1];
            t[2] = t[2] + tr[2];
            if ((*(unsigned int *)&t[2] & 0x7fffffff) == 0)
                *(unsigned int *)&t[2] = 0x37800080;
            invz = 1.0f / t[2];
            rec = (float *)(vbuf + i * 0x20);
            *(unsigned int *)&rec[3] = *(unsigned int *)&invz;
            *(unsigned int *)&rec[2] = *(unsigned int *)&t[2];
            rec[0] = g_lens_x * invz * t[0] + g_proj_ox;
            rec[1] = g_lens_y * invz * t[1] + g_proj_oy;
            cardraw_set_vertex_flags(rec);
        }
        {
            float *v0 = (float *)vbuf, *v1 = v0 + 8, *v2 = v0 + 16, *v3 = v0 + 24;
            unsigned char *fl = (unsigned char *)vbuf;
            int skip = 0;

            if (((fl[0x14] | fl[0x34]) | fl[0x54] | fl[0x74]) & 0x10) {
                skip = 0;
            } else {
                int draw;

                if (((v2[0] - v1[0]) * (v0[1] - v1[1]) < (v2[1] - v1[1]) * (v0[0] - v1[0])) == g_backface)
                    draw = 0;
                else if (((v3[0] - v2[0]) * (v0[1] - v2[1]) < (v3[1] - v2[1]) * (v0[0] - v2[0])) == g_backface)
                    draw = 0;
                else
                    draw = 1;
                skip = (draw != neg);
            }
            if (skip)
                return;
        }
        {
            RPoly *poly = (RPoly *)pnode;

            poly->type = 0;
            poly->next = NULL;
            *(short *)((char *)poly + 6) = 0x80;
            poly->verts[0] = vbuf;
            poly->verts[1] = vbuf + 0x20;
            poly->verts[2] = vbuf + 0x40;
            poly->verts[3] = vbuf + 0x60;
            poly->mat = b;
            *(unsigned int *)(vbuf + 0x70) = (*(unsigned int *)&DAT_005bec68);
            *(unsigned int *)(vbuf + 0x50) = *(unsigned int *)(vbuf + 0x70);
            *(unsigned int *)(vbuf + 0x30) = *(unsigned int *)(vbuf + 0x50);
            *(unsigned int *)(vbuf + 0x10) = *(unsigned int *)(vbuf + 0x30);
            poly->depth = 0.0f;
            list = rframe_make_list_range(poly);
            if (list.head != NULL)
                rframe_submit_list_or_alt2(view, (int *)&list, a - DAT_0086fa94);
        }
    }
}

/* min/max clamp as the original does it (fcom/jae sequence): lo if v < lo (or NaN), hi if v > hi */
static float cardraw_clamp(float v, float lo, float hi)
{
    if (v >= lo) {
        if (v <= hi)
            return v;
        return hi;
    }
    return lo;
}

/* v = v * m (row vector times 3x3), all three results computed before storing */
static void cardraw_vec_mul_mat(float *v, float *m)
{
    CC_F32 float r0 = v[0] * m[0] + v[1] * m[3] + v[2] * m[6];
    CC_F32 float r1 = v[0] * m[1] + v[1] * m[4] + v[2] * m[7];
    CC_F32 float r2 = v[0] * m[2] + v[1] * m[5] + v[2] * m[8];

    v[0] = r0;
    v[1] = r1;
    v[2] = r2;
}

#define GL_CT(c)        ((&g_ctype_tbl)[(unsigned char)((c) + 1)])
#define GL_MODEL(car)   (*(unsigned char **)PSLOT(Car, car, 0xa18))

/* colour scaled by 0xa6/256 per channel pair (packed multiply, as the original) */
static unsigned int cardraw_glow_dim(unsigned int c)
{
    unsigned int hi = ((c & 0xff00ff00) >> 8) * 0xa6;
    unsigned int lo = (c & 0x00ff00ff) * 0xa6;

    return (hi & 0xff00ff00) | ((lo >> 8) & 0x00ff00ff);
}

/* alpha byte from a float: round to nearest, clamp to 0..255 */
static int cardraw_glow_alpha(float v)
{
    int r = cc_fistp(v);

    if (r < 0)
        return 0;
    if (r > 0xff)
        return 0xff;
    return r;
}

/* ground glow quad under the light (only for close cars and lights with a valid 3rd name letter):
   the wheel nearest to the light supplies the node; the quad polygons are merged into `list` */
static void cardraw_glow_ground(int *view, Car *car, unsigned char *name, float lx, float lz, Vec3f wp,
        unsigned int color, float size, int flag, RList *list)
{
    char *wheel;
    RPoly *poly;

    if (CAR_I(car, 0x908) >= 0x42c80000)
        return;
    if (GL_CT(name[2]) & 0xc0) {
        if (name[2] != 'N') {
            if (0.0f >= lz) {
                if (0.0f > lx)
                    wheel = (char *)car + 0x3d8;
                else
                    wheel = (char *)car + 0x388;
            } else {
                if (0.0f > lx)
                    wheel = (char *)car + 0x2e8;
                else
                    wheel = (char *)car + 0x338;
            }
            poly = (RPoly *)glow_queue_car_ground_quad(view, wp, cardraw_glow_dim(color), (TrackPos *)wheel, size,
                (float *)((char *)car + 0x34), flag);
            if (poly != NULL) {
                RList nr = rframe_make_list_range(poly);

                *list = rframe_select_list_range(*list, nr);
            }
        }
    }
}

/* headlight/tail/brake/signal/reverse glows of one car: a billboard per light dummy (name letters
   H,T,S,R,B,P select the kind, 2nd letter the colour), ground quads, and the headlight beams */
/* 0x50a3b0 */
void cardraw_draw_light_glows(int *view, Car *car, float *m, float *pos, float depth, unsigned int light)
{
    RList list = g_empty_list;
    unsigned char *model;
    unsigned char *name;
    CC_F32 float fog, kcol, speed, phase;
    CC_F32 float t;
    CC_F32 float c6e, size, alpha_f, ratio;
    float dir[3];
    CC_F32 double c, mult;
    Vec3f dummy, wp;
    int fogi, dtick, dirint, alpha_i, i, signal, v5, v6, n, digit;
    unsigned int color, fc, bcolor;
    unsigned int lsum;

    fogi = fog_get_amount();
    fog = (float)fogi;
    model = GL_MODEL(car);
    lsum = (light & 0xff) + ((light >> 16) & 0xff) + ((light >> 8) & 0xff);
    kcol = (float)((double)(int)lsum * DAT_0059e23f);
    kcol = (float)(1.0 - kcol * DAT_0059e247);
    kcol = cardraw_clamp(kcol, DAT_0059e24f, 1.0f);
    speed = 0.0f;
    alpha_i = 0;
    phase = 0.0f;
    if ((double)fog > DAT_0059e257) {
        dtick = g_frame_tick - CAR_I(car, 0x9b8);
        dirint = cc_fistp(1.0 + vec3_dot(CAR_P(car, 0x14), CAR_P(car, 0x4c)));
        speed = (fog + DAT_0059e25f) * DAT_0059e263;
        speed = cardraw_clamp(speed, 0.0f, 1.0f);
        if (CAR_I(car, 0x5f4) == 1)
            speed = (float)(speed * DAT_0059e267);
        if (dtick < 0)
            dtick = 0;
        CAR_I(car, 0x9b4) += dirint * dtick;
        CAR_I(car, 0x9b4) &= 0x7ff;
        CAR_I(car, 0x9b8) = g_frame_tick;
        phase = (float)((double)CAR_I(car, 0x9b4) * DAT_0059e26f);
        alpha_f = speed * DAT_0059e277;
        alpha_i = cardraw_glow_alpha(alpha_f);
    }
    for (i = 0; i < *(int *)(GL_MODEL(car) + 0x58); i++) {
        CC_F32 float s90 = 1.0f;

        color = 0xffffff;
        if (CAR_B(car, 0xa74 + i) != 0)
            continue;
        model = GL_MODEL(car);
        name = model + 0xa28 + i * 0x40;
        if (name[0] != 'H' && name[0] != 'T' && name[0] != 'S' && name[0] != 'R' && name[0] != 'B'
            && name[0] != 'P')
            continue;
        dummy = *(Vec3f *)(model + 0x5c + i * 12);
        if (GL_CT(name[4]) & 0x20)
            digit = name[4] - 0x30;
        else
            digit = 5;
        s90 = (float)digit * DAT_0059e27b;
        wp.x = dummy.x * m[0] + dummy.y * m[3] + dummy.z * m[6] + pos[0];
        wp.y = dummy.x * m[1] + dummy.y * m[4] + dummy.z * m[7] + pos[1];
        wp.z = dummy.x * m[2] + dummy.y * m[5] + dummy.z * m[8] + pos[2];
        switch (name[1]) {
        case 'B': color = 0x0000ff; break;
        case 'O': color = 0xe4a400; break;
        case 'R': color = 0xff0000; break;
        case 'W': color = 0xffffff; break;
        case 'Y': color = 0xffff00; break;
        default: break;
        }
        if (name[0] == 'P') {
            /* parking/position light: needs a signal state; faces forward */
            if (CAR_I(car, 0x5f4) == 0)
                continue;
            dir[0] = ((float *)view)[2] - wp.x;
            dir[1] = ((float *)view)[3] - wp.y;
            dir[2] = ((float *)view)[4] - wp.z;
            vmath_vec3_normalize(dir);
            t = (float)vec3_dot(CAR_P(car, 0x4c), dir);
            if (0.0f > dummy.z)
                *(unsigned int *)&t ^= 0x80000000u;
            if (!(0.0f >= t)) {
                if (t > DAT_0059e27f)
                    c = 1.0;
                else
                    c = t * DAT_0059e287;
                c6e = (float)c;
                size = t * DAT_0059e28f * kcol * s90;
                alpha_f = c6e * DAT_0059e297 * kcol;
                fc = color | (cardraw_glow_alpha(alpha_f) << 24);
                glow_queue_billboard(view, wp.x, wp.y, wp.z, fc, size, depth, 0.0f);
                cardraw_glow_ground(view, car, name, dummy.x, dummy.z, wp, fc, size, 1, &list);
            }
        } else if (name[0] == 'R') {
            /* reverse light: only in reverse gear */
            if (CAR_B(car, 0x453) != 0)
                continue;
            dir[0] = ((float *)view)[2] - wp.x;
            dir[1] = ((float *)view)[3] - wp.y;
            dir[2] = ((float *)view)[4] - wp.z;
            vmath_vec3_normalize(dir);
            t = (float)-vec3_dot(CAR_P(car, 0x4c), dir);
            if (!(0.0f >= t)) {
                if (t > DAT_0059e27f)
                    c = 1.0;
                else
                    c = t * DAT_0059e287;
                c6e = (float)c;
                size = (DAT_0059e29b >= t ? DAT_0059e29b : t) * DAT_0059e247 * kcol * s90;
                alpha_f = c6e * DAT_0059e29f * kcol;
                fc = color | (cardraw_glow_alpha(alpha_f) << 24);
                glow_queue_billboard(view, wp.x, wp.y, wp.z, fc, size, depth, 0.0f);
                cardraw_glow_ground(view, car, name, dummy.x, dummy.z, wp, fc, size, 0, &list);
            }
        } else if (name[0] == 'B') {
            /* brake light */
            if (CAR_B(car, 0x451) == 0)
                continue;
            dir[0] = ((float *)view)[2] - wp.x;
            dir[1] = ((float *)view)[3] - wp.y;
            dir[2] = ((float *)view)[4] - wp.z;
            vmath_vec3_normalize(dir);
            t = (float)-vec3_dot(CAR_P(car, 0x4c), dir);
            if (!(0.0f >= t)) {
                if (t > DAT_0059e27f)
                    c = 1.0;
                else
                    c = t * DAT_0059e287;
                c6e = (float)c;
                size = (DAT_0059e29b >= t ? DAT_0059e29b : t) * DAT_0059e28f * kcol * s90;
                alpha_f = c6e * DAT_0059e2a3 * kcol;
                fc = color | (cardraw_glow_alpha(alpha_f) << 24);
                glow_queue_billboard(view, wp.x, wp.y, wp.z, fc, size, depth, 0.0f);
                cardraw_glow_ground(view, car, name, dummy.x, dummy.z, wp, fc, size, 0, &list);
            }
        } else if (name[0] == 'T') {
            /* tail light: on with signal or brake, brighter when braking */
            if (CAR_I(car, 0x5f4) == 0 && CAR_B(car, 0x451) == 0)
                continue;
            dir[0] = ((float *)view)[2] - wp.x;
            dir[1] = ((float *)view)[3] - wp.y;
            dir[2] = ((float *)view)[4] - wp.z;
            vmath_vec3_normalize(dir);
            t = (float)-vec3_dot(CAR_P(car, 0x4c), dir);
            if (!(0.0f >= t)) {
                CC_F32 float lvl;

                if (t > DAT_0059e27f)
                    c = 1.0;
                else
                    c = t * DAT_0059e287;
                c6e = (float)c;
                size = (DAT_0059e29b >= t ? DAT_0059e29b : t) * DAT_0059e28f * kcol * s90;
                if (CAR_B(car, 0x451) != 0)
                    lvl = 198.0f;
                else
                    lvl = 128.0f;
                alpha_f = lvl * c6e * kcol;
                fc = color | (cardraw_glow_alpha(alpha_f) << 24);
                glow_queue_billboard(view, wp.x, wp.y, wp.z, fc, size, depth, 0.0f);
                cardraw_glow_ground(view, car, name, dummy.x, dummy.z, wp, fc, size, 0, &list);
            }
        } else if (name[0] == 'H') {
            /* headlight: on/blinking per the signal state, plus the light beam */
            signal = CAR_I(car, 0x5f4);
            if ((CAR_B(car, 0x1f8) & 0x20) != 0 && CAR_I(car, 0x6ec) != 0 && (GL_CT(name[3]) & 0xc0) != 0
                && name[3] != 'N') {
                char want, have;

                if (GL_CT(name[6]) & 0x20)
                    v6 = name[6] - 0x30;
                else
                    v6 = 0;
                if (GL_CT(name[5]) & 0x20)
                    v5 = name[5] - 0x30;
                else
                    v5 = 5;
                n = 1 << (v5 & 0x1f);
                ratio = (float)((double)((g_frame_tick + v6 * 3) % n) / (double)n);
                if (ratio > DAT_0059e267)
                    want = 'E';
                else
                    want = 'O';
                if ((GL_CT(name[3]) & 0xc0) == 0)
                    have = 'N';
                else
                    have = name[3];
                if (have == want)
                    signal = 2;
                else
                    signal = 0;
            }
            if (signal != 0) {
                dir[0] = ((float *)view)[2] - wp.x;
                dir[1] = ((float *)view)[3] - wp.y;
                dir[2] = ((float *)view)[4] - wp.z;
                vmath_vec3_normalize(dir);
                t = (float)vec3_dot(CAR_P(car, 0x4c), dir);
                if (!(0.0f >= t)) {
                    if (t > DAT_0059e27f)
                        c = 1.0;
                    else
                        c = t * DAT_0059e287;
                    c6e = (float)c;
                    if (signal == 2)
                        mult = 1.5;
                    else
                        mult = 1.0;
                    size = t * DAT_0059e28f * mult * kcol * s90;
                    alpha_f = c6e * DAT_0059e2a3 * kcol;
                    fc = color | (cardraw_glow_alpha(alpha_f) << 24);
                    glow_queue_billboard(view, wp.x, wp.y, wp.z, fc, size, depth, 0.0f);
                    cardraw_glow_ground(view, car, name, dummy.x, dummy.z, wp, fc, size, 1, &list);
                }
                if ((double)fog > DAT_0059e257) {
                    bcolor = color | ((unsigned int)alpha_i << 24);
                    glow_queue_beam_polys(view, wp.x, wp.y, wp.z, CAR_P(car, 0x34), bcolor, 0x40c00000u, 0.1f,
                        0.75f, phase, -0.4f);
                }
            }
        } else if (name[0] == 'S' && (CAR_B(car, 0x1f8) & 0x20) != 0 && CAR_I(car, 0x6ec) != 0) {
            /* strobe/siren light: blinks with a triangle wave */
            if (GL_CT(name[6]) & 0x20)
                v6 = name[6] - 0x30;
            else
                v6 = 0;
            if (GL_CT(name[5]) & 0x20)
                v5 = name[5] - 0x30;
            else
                v5 = 5;
            n = 1 << (v5 & 0x1f);
            ratio = (float)((double)((g_frame_tick + v6 * 3) % n) / (double)n);
            ratio = ratio * DAT_0059e2a7;
            if (!(1.0f >= ratio))
                ratio = (float)(DAT_0059e2af - ratio);
            if ((GL_CT(name[3]) & 0xc0) == 0 || name[3] != 'O') {
                CC_F32 double u = 1.0 - ratio;

                size = (DAT_0059e29b >= u ? DAT_0059e29b : u) * DAT_0059e2b7 * kcol * s90;
                alpha_f = u * DAT_0059e2bf * kcol;
            } else {
                size = (DAT_0059e29b >= ratio ? DAT_0059e29b : ratio) * DAT_0059e2b7 * kcol * s90;
                alpha_f = ratio * DAT_0059e29f * kcol;
            }
            fc = color | (cardraw_glow_alpha(alpha_f) << 24);
            glow_queue_billboard(view, wp.x, wp.y, wp.z, fc, size, 0.0f, -0.75f);
        }
    }
    list = zsort_sort_poly_list(list);
    rframe_submit_list_or_alt2(view, (int *)&list, CAR_F(car, 0x908) - DAT_0086fa94);
}

/* tyre depression of one wheel: the stored value, or up.y scaled when airborne/leaning, clamped to [-0.15, 0]; 0 off-road */
/* 0x50ba00 */
float cardraw_clamp_wheel_value(Car *car, int wheel)
{
    float v = *(float *)((char *)car + 0x9a4 + wheel * 4);
    CC_F32 float result;
    TrackPos *w = &car->wheels[wheel];

    if (PFIELD(TrackPos, w, quad_ptr) != NULL && (PFIELD(TrackPos, w, cell_ptr)[8] & 0x1f) != 0
        && (PFIELD(TrackPos, w, cell_ptr)[8] & 0x1f) != 0xe) {
        if (*(unsigned short *)((char *)car + 0x1a4) != 0 || CAR_I(car, 0x80) < 0x3f666666)
            v = CAR_F(car, 0x80) * DAT_0059e2c7;
        result = cardraw_clamp(v, DAT_0059e2c7, 0.0f);
    } else {
        result = 0.0f;
    }
    return result;
}

/* wheel jitter blend values from a random step, once per frame */
/* 0x50bb40 */
void cardraw_update_wheel_blend(Car *car)
{
    CC_F32 float r, k;

    if (g_last_frame != g_frame_tick) {
        r = rand_step_keep_arg();
        k = -(1.0 - r);
        CAR_F(car, 0x9a0) = fabs(CAR_F(car, 0x984)) * k;
        CAR_F(car, 0x99c) = fabs(CAR_F(car, 0x984)) * -r;
    }
}

/* front wheel spin angle (turns, wrapped to [0,1)) and the wheel matrices (spin * steer, with camber) */
/* 0x50bbb0 */
void cardraw_update_wheel_spin_a(Car *car, float *out_a, float *out_b, float *out_c, int flag)
{
    float rx[9];
    float ry[9];
    float m[9];
    CC_F32 float v;
    int dt;

    v = CAR_F(car, 0x43c) * DAT_0059e2cb + CAR_I(car, 0x4e8) * DAT_0059e2cf;
    dt = g_frame_tick - g_last_frame;
    v = cardraw_clamp(v, DAT_0059e2db, DAT_0059e2d7);
    if ((*(unsigned int *)&v & 0x7fffffff) != 0 && dt > 0 && (CAR_B(car, 0x4ec) & 1) == 0)
        CAR_F(car, 0x998) = dt * DAT_0059e2df * v + CAR_F(car, 0x998);
    while (CAR_F(car, 0x998) > 1.0f)
        CAR_F(car, 0x998) = CAR_F(car, 0x998) + DAT_0059e2e7;
    while (CAR_F(car, 0x998) < DAT_0059e2ef)
        CAR_F(car, 0x998) = 1.0 + CAR_F(car, 0x998);
    mat3_make_rot_x(rx, CAR_F(car, 0x998));
    if (flag == 0 || CAR_I(car, 0x464) == 0) {
        memcpy(m, rx, sizeof(m));
        memcpy(out_c, &g_identity3, sizeof(m));
    } else {
        mat3_make_rot_y(ry, (float)(CAR_I(car, 0x464) * 0x24) * DAT_0059e2f7);
        memcpy(out_c, ry, sizeof(m));
        mat3_mul(rx, ry, m);
    }
    memcpy(out_a, m, sizeof(m));
    memcpy(out_b, m, sizeof(m));
    if (g_damage_mode == 0 || g_damage_mode == 1) {
        if ((CAR_U(car, 0x568) & 0x7fffffff) != 0)
            mat3_rotate_z(out_b, CAR_F(car, 0x568) * DAT_0059e2ff, out_b);
        if ((CAR_U(car, 0x56c) & 0x7fffffff) != 0)
            mat3_rotate_z(out_a, CAR_F(car, 0x56c) * DAT_0059e2ff, out_a);
    }
}

/* rear wheel spin angle and matrices */
/* 0x50bdd0 */
void cardraw_update_wheel_spin_b(Car *car, float *out_a, float *out_b)
{
    float m[9];
    CC_F32 float v;
    int dt;

    v = CAR_F(car, 0x43c) * DAT_0059e307 + CAR_I(car, 0x4e4) * DAT_0059e30f;
    dt = g_frame_tick - g_last_frame;
    v = cardraw_clamp(v, DAT_0059e31b, DAT_0059e317);
    if (CAR_B(car, 0x455) != 0)
        v = cardraw_clamp(v, DAT_0059e323, DAT_0059e31f);
    if ((*(unsigned int *)&v & 0x7fffffff) != 0 && dt > 0 && (CAR_B(car, 0x4ec) & 2) == 0)
        CAR_F(car, 0x994) = dt * DAT_0059e327 * v + CAR_F(car, 0x994);
    while (CAR_F(car, 0x994) > 1.0f)
        CAR_F(car, 0x994) = CAR_F(car, 0x994) + DAT_0059e32f;
    while (CAR_F(car, 0x994) < DAT_0059e337)
        CAR_F(car, 0x994) = 1.0 + CAR_F(car, 0x994);
    mat3_make_rot_x(m, CAR_F(car, 0x994));
    memcpy(out_a, m, sizeof(m));
    memcpy(out_b, m, sizeof(m));
    if (g_damage_mode == 0 || g_damage_mode == 1) {
        if ((CAR_U(car, 0x570) & 0x7fffffff) != 0)
            mat3_rotate_z(out_a, CAR_F(car, 0x570) * DAT_0059e33f, out_a);
        if ((CAR_U(car, 0x574) & 0x7fffffff) != 0)
            mat3_rotate_z(out_b, CAR_F(car, 0x574) * DAT_0059e33f, out_b);
    }
}

/* body pitch/roll clamp and the body rotation matrix; also the body offset caused by the tilt */
/* 0x50bfa0 */
void cardraw_update_body_tilt(Car *car, float *rot, float *m, float *pos)
{
    float mz[9];
    float mx[9];
    float v[3];
    CC_F32 float a;

    if ((car->flags & 1) != 0 && CAR_I(car, 0x2ac) == 3 && CAR_F(car, 0x19c) < DAT_0059e347)
        CAR_F(car, 0x974) = 0.0f;
    CAR_F(car, 0x974) = cardraw_clamp(CAR_F(car, 0x974), DAT_0059e353, DAT_0059e34f);
    CAR_F(car, 0x978) = cardraw_clamp(CAR_F(car, 0x978), DAT_0059e35b, DAT_0059e357);
    mat3_make_rot_z(mz, CAR_F(car, 0x978));
    mat3_make_rot_x(mx, CAR_F(car, 0x974));
    mat3_mul(mz, mx, rot);
    if (CAR_F(car, 0x80) >= DAT_0059e35f) {
        v[0] = 0.0f;
        v[2] = 0.0f;
        a = sin_rev(fabs(CAR_F(car, 0x978))) * CAR_F(car, 0x90);
        /* b stays unrounded on the x87 stack in the original */
        v[1] = (sin_rev(fabs(CAR_F(car, 0x974))) * CAR_F(car, 0x98) >= a)
                   ? sin_rev(fabs(CAR_F(car, 0x974))) * CAR_F(car, 0x98) : a;
        cardraw_vec_mul_mat(v, rot);
        cardraw_vec_mul_mat(v, m);
        pos[0] = v[0] + CAR_F(car, 8);
        pos[1] = v[1] + CAR_F(car, 0xc);
        pos[2] = v[2] + CAR_F(car, 0x10);
    } else {
        mat3_mul(rot, m, m);
        memcpy(rot, &g_identity3, 9 * sizeof(float));
    }
}

/* out = in * m + t (row vector times 3x3 plus translation) */
static void cardraw_xform_point(float *out, float *in, float *m, float *t)
{
    CC_F32 float x = in[0], y = in[1], z = in[2];

    out[0] = (x * m[0] + y * m[3] + z * m[6]) + t[0];
    out[1] = (x * m[1] + y * m[4] + z * m[7]) + t[1];
    out[2] = (x * m[2] + y * m[5] + z * m[8]) + t[2];
}

/* adds the averaged light (sums / count) to the packed colour, per channel clamped to 0..255, alpha 0xff */
static unsigned int cardraw_add_light(unsigned int color, int sr, int sg, int sb, int count)
{
    int r, g, b;

    sr = sr / count;
    sg = sg / count;
    sb = sb / count;
    r = ((int)color >> 16 & 0xff) + sr;
    r = (r < 0) ? 0 : (r > 0xff ? 0xff : r);
    g = ((int)color >> 8 & 0xff) + sg;
    g = (g < 0) ? 0 : (g > 0xff ? 0xff : g);
    b = (color & 0xff) + sb;
    b = (b < 0) ? 0 : (b > 0xff ? 0xff : b);
    return ((r & 0xff) << 16) | 0xff000000u | ((g & 0xff) << 8) | (b & 0xff);
}

/* light from the track-side lights of the 7 nodes around the car, added to colour.
   NOTE: the original skips a sector equal to the previous node's and leaves that slot of its
   seen-sector table uninitialised (stack garbage), so the next node is processed again; the garbage
   is treated as 0 here (never equal). */
/* 0x50c200 */
unsigned int cardraw_apply_track_lighting(Car *car, unsigned int color)
{
    int sum_r = 0, sum_g = 0, sum_b = 0;
    int count = 0;
    int idx = 0;
    char *seen[8];
    int k, n, nobj, c, w, r, g, b;
    char *sec;
    char *ent;
    float lp[3];
    float cp[3];
    CC_F32 float d;

    memset(seen, 0, sizeof(seen));
    for (k = -3; k < 4; k++) {
        if (k < 0) {
            if (CAR_I(car, 0xf8) + k < 0)
                n = CAR_I(car, 0xf8) + k + g_track_node_count;
            else
                n = CAR_I(car, 0xf8) + k;
        } else if (CAR_I(car, 0xf8) + k < g_track_node_count) {
            n = CAR_I(car, 0xf8) + k;
        } else {
            n = (CAR_I(car, 0xf8) + k) - g_track_node_count;
        }
        sec = (char *)&g_sector_base + (n >> 3) * 0x5e8;
        nobj = *(int *)(sec + 0x5c0);
        if ((idx == 0 || seen[idx - 1] != sec) && (seen[idx] = sec, nobj != 0)) {
            ent = SEC_PTR(sec, 0x5c4);
            while (--nobj != -1) {
                c = glow_get_active_color(*(unsigned short *)(ent + 0xc));
                if (c != 0) {
                    lp[0] = *(int *)ent * DAT_0059e367;
                    lp[1] = *(int *)(ent + 4) * DAT_0059e367;
                    lp[2] = *(int *)(ent + 8) * DAT_0059e367;
                    *(unsigned int *)&cp[0] = CAR_U(car, 8);
                    *(unsigned int *)&cp[1] = CAR_U(car, 0xc);
                    *(unsigned int *)&cp[2] = CAR_U(car, 0x10);
                    d = vmath_vec3_distance(cp, lp);
                    if (*(int *)&d < 0x41800000) {
                        w = 0x10000 - cc_fistp(d * DAT_0059e36b * DAT_0059e36f);
                        r = (c >> 16) & 0xff;
                        g = (c >> 8) & 0xff;
                        b = c & 0xff;
                        r = (w * r) >> 16;
                        g = (w * g) >> 16;
                        b = (w * b) >> 16;
                        sum_r += r;
                        sum_g += g;
                        sum_b += b;
                        count++;
                    }
                }
                ent += 0x10;
            }
        }
        idx++;
    }
    if (count != 0)
        color = cardraw_add_light(color, sum_r, sum_g, sum_b, count);
    return color;
}

/* adds one light contribution (colour scaled by f) to the sums */
static void cardraw_acc_light(unsigned int c, float f, int *sr, int *sg, int *sb, int *count)
{
    int r = (int)c >> 16 & 0xff;
    int g = (int)c >> 8 & 0xff;
    int b = c & 0xff;

    r = cc_fistp(r * f);
    g = cc_fistp(g * f);
    b = cc_fistp(b * f);
    *sr += r;
    *sg += g;
    *sb += b;
    (*count)++;
}

/* light from the cops' light bars / signals (aux transforms of the other cars) and from the world
   light objects, added to colour */
/* 0x50c580 */
unsigned int cardraw_apply_object_lighting(Car *car, unsigned int color)
{
    int sum_r = 0, sum_g = 0, sum_b = 0;
    int count = 0;
    float cp[3];
    float p[3];
    CC_F32 float f, f1;
    unsigned int c;
    int i;
    Car *pc;
    char *b;
    char *o;

    cp[0] = CAR_F(car, 8);
    cp[1] = CAR_F(car, 0xc);
    cp[2] = CAR_F(car, 0x10);
    for (i = 0; i < g_all_car_count; i++) {
        pc = g_car_ptrs_all[i];
        if (pc->active == 0 || car == pc)
            continue;
        if ((pc->flags & 0x20) != 0 && CAR_I(pc, 0x6ec) != 0 && CAR_PTR(pc, 0x764) != 0) {
            b = (char *)pc + 0x6ec;
            c = *(unsigned int *)(b + 0x70);
            cardraw_xform_point(p, cp, (float *)(b + 0x28), (float *)(b + 0x58));
            if (0.0f > p[2]) {
                *(unsigned int *)&p[2] ^= 0x80000000u;
                c = *(unsigned int *)(b + 0x74);
            }
            /* NOTE: a failed range test skips this car's second (signal) light as well */
            if ((p[2] < *(float *)(b + 0x64)) || (p[2] > *(float *)(b + 0x6c)) || (fabs(p[0]) > p[2])
                || (fabs(p[1]) > p[2]))
                continue;
            f = 1.0 - p[2] / *(float *)(b + 0x6c);
            cardraw_acc_light(c, f, &sum_r, &sum_g, &sum_b, &count);
        }
        if (CAR_I(pc, 0x5f4) != 0 && CAR_PTR(pc, 0x66c) != 0) {
            b = (char *)pc + 0x5f4;
            cardraw_xform_point(p, cp, (float *)(b + 0x28), (float *)(b + 0x58));
            if (!(p[2] < *(float *)(b + 0x64)) && !(p[2] > *(float *)(b + 0x6c)) && !(fabs(p[0]) > p[2])
                && !(fabs(p[1]) > p[2])) {
                f1 = 1.0 - p[2] / *(float *)(b + 0x6c);
                f = (1.0 - fabs(p[0]) / p[2]) * f1;
                cardraw_acc_light(*(unsigned int *)(b + 0x70), f, &sum_r, &sum_g, &sum_b, &count);
            }
        }
    }
    for (i = 0; i < g_copter_count; i++) {
        o = HELI_CAR(i);
        if (*(char *)(o + 4) != 0 && (*(unsigned char *)(o + 0x1f0) & 1) != 0) {
            b = o + 0x1f4;
            cardraw_xform_point(p, cp, (float *)(b + 0x28), (float *)(b + 0x58));
            if (!(p[2] < *(float *)(b + 0x64)) && !(p[2] > *(float *)(b + 0x6c))
                && (p[1] * p[1] + p[0] * p[0] <= *(float *)(b + 0x84) * *(float *)(b + 0x84))) {
                f = 1.0 - p[2] / *(float *)(b + 0x6c);
                cardraw_acc_light(*(unsigned int *)(b + 0x70), f, &sum_r, &sum_g, &sum_b, &count);
            }
        }
    }
    if (count != 0)
        color = cardraw_add_light(color, sum_r, sum_g, sum_b, count);
    return color;
}

/* draws the model attached to the linked car (cardraw_load: model2 of car->linked_car), with lighting */
/* 0x50cc00 */
void cardraw_draw_attached_model(Car *car, int *view)
{
    float pos[3];
    float p[3];
    float d[3];
    unsigned int ambient;
    Mrc *mrc;
    RList list;
    RList copy;
    unsigned int c;

    memcpy(pos, CAR_P(car, 0x960), sizeof(pos));
    ambient = bworldsm_get_poly_avg_color(&car->track_pos, 1);
    mrc = *(Mrc **)PSLOT(Car, CAR_PTR(car, 0xa14), 0xa1c);
    if (*view != 1 && mrc != NULL) {
        cardraw_xform_point(p, pos, (float *)((char *)view + 0x44), (float *)((char *)view + 0x38));
        if (*(int *)&p[2] > 0x42c80000)
            return;
        if (-mrc->dims[2] > p[2])
            return;
        mrc_reset_draw_list();
        mrc_init_light_defaults();
        mrc_set_backface_flip(g_backface);
        if (g_opt_mir != 0 && *view != 1) {
            c = cardraw_apply_object_lighting(car, ambient);
            ambient = cardraw_apply_track_lighting(car, c);
        }
        mrc_set_lighting_mode(DAT_007c3d34 != 0 ? 1 : 0);
        mrc_set_light_dir(&g_light_vec);
        mrc_set_ambient_color(ambient);
        mrc_set_poly_default_colors(0x4f4f4f4f, 0x7f7f7f7f);
        d[0] = *(float *)((char *)view + 8) - pos[0];
        d[1] = *(float *)((char *)view + 0xc) - pos[1];
        d[2] = *(float *)((char *)view + 0x10) - pos[2];
        mrc_make_env_matrix_from_angles(d);
        if ((g_render_flags & 1) != 0) {
            mrc_set_lighting_mode(0);
            mrc_set_ambient_color(0xffffffff);
        }
        pos[1] = pos[1] + mrc->dims[1];
        mrc_transform_all_parts(mrc, CAR_P(car, 0x93c), pos, (float *)((char *)view + 0x44),
                                (float *)((char *)view + 0x38), *(int *)(ENV_REC + 4));
        list = mrc_get_draw_list();
        if (g_render_mode == 0) {
            copy = list;
            list = zsort_sort_poly_list(copy);
        }
        mrc_flush_draw_list(view, &list, p[2] - DAT_0086fa94);
    }
}

/* draws the ghost/replay car's wheels from the interpolated pose, LOD chosen by distance */
/* 0x50ce40 */
void cardraw_draw_player_wheels(int *view, Car *car)
{
    int pose_rot[9];
    int pose_pos[3];
    float m[9];
    float p[3];
    float d[3];
    CC_F32 float scale = 1.0f;
    int env_tex = *(int *)(ENV_REC + 4);
    Mrc *mrc;
    int i, idx, lod = 0, part;
    CC_F32 float dist;
    float *tb;
    RList list;
    RList copy;

    if (ghost_get_interpolated_pose(pose_pos, pose_rot) == 0)
        return;
    mrc = g_cardraw_player_mrc;
    if (mrc == NULL || mrc->num_parts <= 0)
        return;
    for (i = 0; i < 9; i++)
        m[i] = pose_rot[i] * DAT_0059e3b3;
    for (i = 0; i < 3; i++)
        p[i] = pose_pos[i] * DAT_0059e3b3;
    if (vmath_vec3_distance(CAR_P(car, 8), p) >= DAT_0059e3b7
        || vmath_vec3_distance(CAR_P(car, 0x34), m) >= DAT_0059e3bf
        || vmath_vec3_distance(CAR_P(car, 0x40), m + 3) >= DAT_0059e3bf
        || !(vmath_vec3_distance(CAR_P(car, 0x4c), m + 6) < DAT_0059e3bf)) {
        if ((car->flags & 0x10) != 0)
            scale = 1.5f;
        dist = vmath_vec3_distance(p, (float *)((char *)view + 8));
        if (-CAR_F(car, 0x98) > dist)
            return;
        idx = DAT_007c3d2c * 0x10 + view[0] * 0x30;
        tb = (float *)(&DAT_005bec6c + idx);
        if (tb[3] * scale < dist)
            return;
        if (dist > tb[0])
            lod = 1;
        if (tb[1] * scale < dist)
            lod = 2;
        if (tb[2] * scale < dist)
            lod = 3;
        mrc_reset_draw_list();
        mrc_init_light_defaults();
        mrc_set_backface_flip(view[0] == 1 ? 1 : 0);
        mrc_set_lighting_mode(DAT_007c3d34 != 0 ? 1 : 0);
        mrc_set_light_dir(&g_light_vec);
        mrc_set_ambient_color(0xffffffff);
        mrc_set_poly_default_colors(0x7f7f7f7f, 0xffffffff);
        mrc_set_poly_alphas(0x8f, 0x4f);
        if (g_flag_7c3d38 == 0)
            env_tex = 0;
        if (env_tex != 0) {
            d[0] = *(float *)((char *)view + 8) - p[0];
            d[1] = *(float *)((char *)view + 0xc) - p[1];
            d[2] = *(float *)((char *)view + 0x10) - p[2];
            mrc_make_env_matrix_from_angles(d);
        }
#define PW_PART(name, env)                                                                                     \
    part = mrc_find_part_by_name(car->model, name);                                                          \
    if (part >= 0)                                                                                           \
        mrc_transform_part(mrc, part, NULL, mrc->part_pos[0] + part * 3, m, p, (float *)((char *)view + 0x44), \
                           (float *)((char *)view + 0x38), env);
        switch (lod) {
        case 0:
            PW_PART(":HB", env_tex)
            PW_PART(":HLFW", 0)
            PW_PART(":HRFW", 0)
            PW_PART(":HLRW", 0)
            PW_PART(":HRRW", 0)
            break;
        case 1:
            PW_PART(":MB", env_tex)
            PW_PART(":MLFW", 0)
            PW_PART(":MRFW", 0)
            PW_PART(":MRRW", 0)
            PW_PART(":MLRW", 0)
            break;
        case 2:
            PW_PART(":LB", env_tex)
            break;
        case 3:
            PW_PART(":TB", 0)
        }
#undef PW_PART
        mrc_set_poly_alphas(0xff, 0x7f);
        list = mrc_get_draw_list();
        if (g_render_mode == 0) {
            copy = list;
            list = zsort_sort_poly_list(copy);
        }
        cardraw_xform_point(p, p, (float *)((char *)view + 0x44), (float *)((char *)view + 0x38));
        mrc_flush_draw_list(view, &list, p[2] - DAT_0086fa94);
    }
}

/* lighting mode, light direction and ambient colour for the following model draws */
/* 0x50d6b0 */
void cardraw_set_lighting(unsigned int ambient)
{
    mrc_set_lighting_mode(DAT_007c3d34 != 0 ? 1 : 0);
    mrc_set_light_dir(&g_light_vec);
    mrc_set_ambient_color(ambient);
}

/* tints the car (default poly colours) from the track colour under it; w1/w2 fade with distance from the
   road edge (probed 7 nodes each way) */
/* 0x50d6f0 */
int cardraw_adjust_car_color(int *view, Car *car, unsigned int color)
{
    int w1 = 0x100;
    int w2 = 0x100;
    int node = CAR_I(car, 0xf8);
    int env = *(int *)(ENV_REC + 4);
    int *car_hsv = &CAR_I(car, 0xa20);
    int i, a, b, k, v, s;
    float d[3];
    int rgb[4], hsv[4], trk[4], hsv2[4], h[4], out[4];
    unsigned int col_a, col_b;

    if (view[0] == 1)
        return 0;
    if (g_flag_7c3d38 == 0)
        return 0;
    if (CAR_I(car, 0x910) != 0) {
        for (i = 1; i < 8; i++) {
            a = node + i;
            if (!(a < g_track_node_count))
                a -= g_track_node_count;
            b = node - i;
            if (b < 0)
                b += g_track_node_count;
            if (bworldsm_node_side_test(CAR_P(car, 8), a) == 0)
                break;
            if (bworldsm_node_side_test(CAR_P(car, 8), b) == 0)
                break;
        }
        w1 = 0x100 - (i << 4);
        w2 = 0x100 - (i << 5);
    }
    d[0] = *(float *)((char *)view + 8) - CAR_F(car, 8);
    d[1] = *(float *)((char *)view + 0xc) - CAR_F(car, 0xc);
    d[2] = *(float *)((char *)view + 0x10) - CAR_F(car, 0x10);
    mrc_make_env_matrix_from_angles(d);
    rgb[0] = (int)color >> 16 & 0xff;
    rgb[1] = (int)color >> 8 & 0xff;
    rgb[2] = color & 0xff;
    rgb[3] = 0;
    mrc_rgb_to_hsv(rgb, hsv);
    trk[0] = g_bg_r;
    trk[1] = g_bg_g;
    trk[2] = g_bg_b;
    trk[3] = 0;
    if (CAR_I(car, 0x910) != 0) {
        for (k = 0; k < 3; k++)
            trk[k] = (0x100 - w2) * rgb[k] / 256 + trk[k] * w2 / 256;
    }
    mrc_rgb_to_hsv(trk, hsv2);

    /* body colour: darker saturation, brightness reduced by the car's own colour value */
    h[0] = hsv2[0];
    h[1] = hsv2[1] * 0x60 / 256;
    h[2] = hsv2[2] * hsv[2] / 512 + 0x80 - (car_hsv[2] >> 2);
    h[3] = 0;
    if (h[0] < 0) h[0] = 0; else if (h[0] > 0xff) h[0] = 0xff;
    if (h[1] < 0) h[1] = 0; else if (h[1] > 0xff) h[1] = 0xff;
    if (h[2] < 0x7f) h[2] = 0x7f; else if (h[2] > 0xff) h[2] = 0xff;
    v = h[2];
    mrc_hsv_to_rgb(h, out);
    col_a = ((v & 0xff) << 24) | ((out[0] & 0xff) << 16) | ((out[1] & 0xff) << 8) | (out[2] & 0xff);

    /* second colour: half saturation, no car-colour term */
    h[0] = hsv2[0];
    h[1] = hsv2[1] >> 1;
    h[2] = hsv2[2] * hsv[2] / 512 + 0x80;
    h[3] = 0;
    if (h[0] < 0) h[0] = 0; else if (h[0] > 0xff) h[0] = 0xff;
    if (h[1] < 0) h[1] = 0; else if (h[1] > 0xff) h[1] = 0xff;
    if (h[2] < 0x7f) h[2] = 0x7f; else if (h[2] > 0xff) h[2] = 0xff;
    v = h[2];
    mrc_hsv_to_rgb(h, out);
    col_b = ((v & 0xff) << 24) | ((out[0] & 0xff) << 16) | ((out[1] & 0xff) << 8) | (out[2] & 0xff);

    if (w1 < 0x100) {
        s = w1 << 8;
        if (!(s < 0x10000))
            s = 0xffff;
        s = (s >> 8) & 0xff;
        col_a = (((col_a & 0xff00ff00u) >> 8) * s & 0xff00ff00u) | (((col_a & 0x00ff00ffu) * s) >> 8 & 0x00ff00ffu);
        col_b = (((col_b & 0xff00ff00u) >> 8) * s & 0xff00ff00u) | (((col_b & 0x00ff00ffu) * s) >> 8 & 0x00ff00ffu);
    }
    mrc_set_poly_default_colors(col_a, col_b);
    return env;
}

/* average ground colour under the car: the car's own polygon sample and each wheel's (its sample, or the car's if the wheel has no quad) */
/* 0x50dc00 */
unsigned int cardraw_avg_wheel_ground_color(Car *car)
{
    unsigned int base = bworldsm_get_poly_avg_color(&car->track_pos, 1);
    unsigned int c[4];
    int i, r, g, b;

    for (i = 0; i < 4; i++)
        c[i] = (PFIELD(TrackPos, &car->wheels[i], quad_ptr) != 0) ? bworldsm_get_poly_avg_color(&car->wheels[i], 1) : base;
    b = (c[0] & 0xff) + (c[1] & 0xff) + (c[2] & 0xff) + (c[3] & 0xff);
    g = ((c[0] >> 8) & 0xff) + ((c[1] >> 8) & 0xff) + ((c[2] >> 8) & 0xff) + ((c[3] >> 8) & 0xff);
    r = ((c[0] >> 16) & 0xff) + ((c[1] >> 16) & 0xff) + ((c[2] >> 16) & 0xff) + ((c[3] >> 16) & 0xff);
    r >>= 2;
    g >>= 2;
    b >>= 2;
    return ((r & 0xff) << 16) | 0xff000000u | ((g & 0xff) << 8) | (b & 0xff);
}

/* part transform with the car matrix (mat3 at pos) */
#define CARD_PART(rot, env) \
    mrc_transform_part(mrc, part, rot, (float *)((char *)mrc + 0x120 + part * 12), mat3, pos, vmat, vtrans, env)
#define CARD_PART_FLAGGED(rot) \
    mrc_transform_part_flagged(mrc, part, rot, (float *)((char *)mrc + 0x120 + part * 12), mat3, pos, vmat, vtrans, 0)
/* wheel part: rot0 = its spin matrix, offset by blend + tyre depression (clamped) */
#define CARD_WHEEL(tbl, maskbit, blend, wheelno, rot) \
    part = mrc_find_part_by_name(car->model, (((char **)(tbl))[lod])); \
    if (part >= 0 && (CAR_U(car, 0xa0c) & (maskbit)) == 0) { \
        w = 0.0f; \
        w = w + CAR_F(car, blend); \
        w = cardraw_clamp_wheel_value(car, wheelno) + w; \
        w = cardraw_clamp(w, DAT_0059e3cf, DAT_0059e3cb); \
        memcpy(tmp, (char *)mrc + 0x120 + part * 12, 12); \
        tmp[1] = tmp[1] + w; \
        mrc_transform_part(mrc, part, rot, tmp, rot_m, pos0, vmat, vtrans, 0); \
    }
#define CARD_WHEEL_MID(tbl, maskbit, wheelno, rot) \
    part = mrc_find_part_by_name(car->model, (((char **)(tbl))[lod])); \
    if (part >= 0 && (CAR_U(car, 0xa0c) & (maskbit)) == 0) { \
        memcpy(tmp, (char *)mrc + 0x120 + part * 12, 12); \
        tmp[1] = tmp[1] + CAR_F(car, 0x9a0); \
        tmp[1] = cardraw_clamp_wheel_value(car, wheelno) + tmp[1]; \
        mrc_transform_part(mrc, part, rot, tmp, rot_m, pos0, vmat, vtrans, 0); \
    }

/* draws one LOD of the car model: lighting, body tilt, wheel spin/steer, all the model parts, then the
   light glows, the shadow polygons and the license plate; returns the render list */
/* 0x50dd60 */
RList cardraw_draw_car_lod(Car *car, int *view, int lod)
{
    float dir[3];
    RList list = g_empty_list;
    Mrc *mrc = car->model;
    CC_F32 float depth = 0.0f;
    int near_;
    int part;
    int flag_b = 0;
    int env;
    int linked;
    int fixed_light;
    float rot_m[9];      /* car orientation */
    float rot_i[9];      /* tilt matrix (identity unless lod < 2) */
    float mat3[9];       /* rot_i * rot_m */
    float spin_a[9];     /* wheel spin matrices (cardraw_update_wheel_spin_a/b) */
    float spin_b[9];
    float spin_c[9];
    float spin_d[9];
    float spin_e[9];
    float tmp9[9];
    float tmp[3];
    float pos0[3];       /* car position */
    float pos[3];        /* car position shifted by the body tilt */
    CC_F32 float w;
    float *vmat = (float *)((char *)view + 0x44);
    float *vtrans = (float *)((char *)view + 0x38);
    RList a;
    RList r;

    memcpy(dir, &DAT_005bee44, sizeof(dir));
    near_ = camera_get_zoom_scale(view) * *(float *)((char *)&DAT_005beccc + view[0] * 0x18 + DAT_007c3d2c * 8)
            > car->view_distance;
    part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bed14)[lod]));
    mrc_reset_draw_list();
    mrc_init_light_defaults();
    mrc_set_backface_flip(view[0] == 1 ? 1 : 0);
    if (part < 0)
        return list;
    if (car->unk_ad0 == 0) {
        flag_b = 1;
    } else if (car->unk_ad0 < 2) {
        flag_b = (car->setup->flag_24 == 0) ? 1 : 0;
    } else if (car->unk_ad0 == 2) {
        flag_b = 0;
    }
    if (flag_b && (g_render_flags & 1) != 0)
        near_ = 0;
    if (lod == 3)
        near_ = 0;
    mrc_set_poly_alphas(DAT_005bed10,
                        near_ == 0 ? DAT_005bed10 : DAT_005bed11);
    car->light_color = cardraw_avg_wheel_ground_color(car);
    if (g_opt_mir != 0 && view[0] != 1 && *(int *)&car->view_distance < 0x42c80000) {
        car->light_color = cardraw_apply_object_lighting(car, car->light_color);
        car->light_color = cardraw_apply_track_lighting(car, car->light_color);
    }
    cardraw_set_lighting(car->light_color);
    if (lod < 3)
        env = cardraw_adjust_car_color(view, car, car->light_color);
    else
        env = 0;
    memcpy(rot_m, CAR_P(car, 0x34), sizeof(rot_m));
    memcpy(pos0, CAR_P(car, 8), sizeof(pos0));
    memcpy(rot_i, &g_identity3, sizeof(rot_i));
    memcpy(pos, CAR_P(car, 8), sizeof(pos));
    if (lod < 2)
        cardraw_update_body_tilt(car, rot_i, rot_m, pos);
    mat3_mul(rot_i, rot_m, mat3);
    cardraw_update_wheel_blend(car);
    cardraw_update_wheel_spin_a(car, spin_a, spin_b, spin_c, lod == 0);
    cardraw_update_wheel_spin_b(car, spin_d, spin_e);
    if (near_ != 0) {
        fixed_light = (flag_b && car->linked_car != NULL && g_opt_mir != 0) ? 1 : 0;
        if (fixed_light) {
            cardraw_set_lighting(0xffffffff);
            mrc_set_light_dir(dir);
        }
        part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bedc4)[lod]));
        if (part >= 0)
            CARD_PART(NULL, env);
        if (CAR_I(car, 0x5f4) != 0 || car->setup->car_id == 1) {
            part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bee14)[lod]));
            if (part >= 0) {
                mrc_set_lighting_mode(0);
                mrc_set_ambient_color(0xffffffff);
                CARD_PART(NULL, env);
                if (fixed_light) {
                    cardraw_set_lighting(0xffffffff);
                    mrc_set_light_dir(dir);
                } else {
                    cardraw_set_lighting(car->light_color);
                }
            }
        }
        linked = (car->linked_car != NULL) ? (car->linked_car->flags & 1) : 0;
        if (camera_get_zoom_scale(view) * *(float *)((char *)&DAT_005becd0 + view[0] * 0x18 + DAT_007c3d2c * 8)
            > car->view_distance) {
            part = mrc_find_part_by_name(car->model, (((char **)&DAT_005beda4)[lod]));
            if (part >= 0 && linked == 0) {
                mat3_make_rot_z(tmp9, (float)(-car->steer_feedback << 7) * DAT_0059e3c7);
                CARD_PART_FLAGGED(tmp9);
                part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bedb4)[lod]));
                if (part >= 0) {
                    mat3_make_rot_y(tmp9, car->steer_angle_988);
                    CARD_PART_FLAGGED(tmp9);
                }
            }
            if (linked != 0) {
                part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bed94)[lod]));
                if (part >= 0)
                    CARD_PART_FLAGGED(NULL);
            }
        }
        if (fixed_light)
            cardraw_set_lighting(car->light_color);
        if (g_render_mode != 0) {
            list = mrc_get_draw_list();
            mrc_flush_draw_list(view, &list, car->view_distance - DAT_0086fa94);
            mrc_reset_draw_list();
            list = g_empty_list;
        }
    }
    part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bedd4)[lod]));
    if (part >= 0 && car->part_detached[part] == 0)
        CARD_PART(NULL, env);
    part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bede4)[lod]));
    if (part >= 0 && car->part_detached[part] == 0)
        CARD_PART(NULL, env);
    part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bedf4)[lod]));
    if (part >= 0) {
        mat3_make_rot_x(tmp9, car->body_pitch_96c);
        CARD_PART(tmp9, env);
    }
    part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bed14)[lod]));
    if (part >= 0)
        depth = CARD_PART(NULL, env);
    if (flag_b) {
        part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bee04)[lod]));
        if (part >= 0)
            CARD_PART(NULL, env);
    }
    part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bed84)[lod]));
    if (part >= 0 && (CAR_I(car, 0x5f4) != 0 || CAR_I(car, 0x6ec) != 0))
        CARD_PART(NULL, env);
    if (g_render_mode != 0) {
        part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bee24)[lod]));
        if (part >= 0 && (CAR_U(car, 0xa0c) & 2) == 0)
            mrc_transform_part(mrc, part, spin_c, (float *)((char *)mrc + 0x120 + part * 12), rot_m, pos0, vmat,
                               vtrans, 0);
        part = mrc_find_part_by_name(car->model, (((char **)&DAT_005bee34)[lod]));
        if (part >= 0 && (CAR_U(car, 0xa0c) & 1) == 0)
            mrc_transform_part(mrc, part, spin_c, (float *)((char *)mrc + 0x120 + part * 12), rot_m, pos0, vmat,
                               vtrans, 0);
    }
    CARD_WHEEL(&DAT_005bed24, 1, 0x99c, 0, spin_b)
    CARD_WHEEL(&DAT_005bed34, 2, 0x99c, 1, spin_a)
    CARD_WHEEL(&DAT_005bed44, 8, 0x9a0, 3, spin_e)
    CARD_WHEEL(&DAT_005bed54, 4, 0x9a0, 2, spin_d)
    CARD_WHEEL_MID(&DAT_005bed74, 8, 3, spin_e)
    CARD_WHEEL_MID(&DAT_005bed64, 4, 2, spin_d)
    list = mrc_get_draw_list();
    cardraw_draw_light_glows(view, car, mat3, pos, depth, car->light_color);
    cardraw_draw_body_polys(car, view, car->view_distance, &DAT_008aa360);
    if ((car->flags & 1) != 0) {
        a = list;
        r = cardraw_draw_license_plate(view, car, pos, mat3, *(unsigned int *)&depth);
        list = rframe_select_list_range(r, a);   /* (new range, previous list): the caller pushes the plate list last */
    }
    if (g_render_mode == 0)
        car->view_distance = depth;
    return list;
}
#undef CARD_PART
#undef CARD_PART_FLAGGED
#undef CARD_WHEEL
#undef CARD_WHEEL_MID
#undef PN

/* draws a car with the LOD part set found in its model (falls back to the other detail levels) */
/* 0x50ed00 */
void cardraw_draw_car(Car *car, int *view)
{
    static const int lod_of[7] = {3, 2, 1, 0, 1, 2, 3};
    static const char *const part_of[7] = {":TB", ":LB", ":MB", ":HB", ":MB", ":LB", ":TB"};
    RList list;
    RList copy;
    CC_F32 float f;
    int j;

    DAT_005bed11 = 0x3f;
    DAT_005bed10 = 0xff;
    if (CAR_I(car, 0x1cc) != 0 && CAR_I(car, 0x1d0) != 0) {
        if ((g_render_flags & 1) == 0) {
            f = 1.0 - (double)CAR_I(car, 0x1cc) / (double)CAR_I(car, 0x1d0);
            DAT_005bed10 = (unsigned char)cc_fistp(f * DAT_0059e3ef);
            DAT_005bed11 = (unsigned char)cc_fistp(DAT_005bed11 * f);
        } else {
            if (g_frame_tick != CAR_I(car, 0x918))
                CAR_I(car, 0x914) = CAR_I(car, 0x914) + 1;
            CAR_I(car, 0x918) = g_frame_tick;
            if ((CAR_B(car, 0x914) & 1) != 0 && g_nav_enable_a == 0)
                return;
        }
    }
    if ((unsigned int)car->lod_level > 3)
        return;
    for (j = 3 - car->lod_level; j < 7; j++) {
        if (mrc_find_part_by_name(car->model, (char *)part_of[j]) >= 0) {
            list = cardraw_draw_car_lod(car, view, lod_of[j]);
            if (g_render_mode == 0) {
                copy = list;
                list = zsort_sort_poly_list(copy);
            }
            mrc_flush_draw_list(view, &list, car->view_distance - DAT_0086fa94);
            return;
        }
    }
}

/* projects one bounding-box corner e (rotated by m, offset by p) into the 0x20-byte vertex record rec;
   returns the (zero-fixed) view depth */
static float cardraw_project_corner(float *rec, float *e, float *m, float *p)
{
    CC_F32 float t[3];
    CC_F32 float invz;

    t[0] = (e[0] * m[0] + e[1] * m[3] + e[2] * m[6]) + p[0];
    t[1] = (e[0] * m[1] + e[1] * m[4] + e[2] * m[7]) + p[1];
    t[2] = (e[0] * m[2] + e[1] * m[5] + e[2] * m[8]) + p[2];
    if ((*(unsigned int *)&t[2] & 0x7fffffff) == 0)
        *(unsigned int *)&t[2] = 0x37800080;
    invz = 1.0f / t[2];
    *(unsigned int *)&rec[3] = *(unsigned int *)&invz;
    *(unsigned int *)&rec[2] = *(unsigned int *)&t[2];
    rec[0] = g_lens_x * invz * t[0] + g_proj_ox;
    rec[1] = g_lens_y * invz * t[1] + g_proj_oy;
    cardraw_set_vertex_flags(rec);
    return t[2];
}

/* the 8 corners of a box with half-extents h */
static void cardraw_box_corners(float *e, float *h)
{
    e[0] = -h[0]; e[1] = h[1]; e[2] = h[2];
    e[3] = h[0];  e[4] = h[1]; e[5] = h[2];
    e[6] = h[0];  e[7] = h[1]; e[8] = -h[2];
    e[9] = -h[0]; e[10] = h[1]; e[11] = -h[2];
    e[12] = -h[0]; e[13] = -h[1]; e[14] = h[2];
    e[15] = h[0];  e[16] = -h[1]; e[17] = h[2];
    e[18] = h[0];  e[19] = -h[1]; e[20] = -h[2];
    e[21] = -h[0]; e[22] = -h[1]; e[23] = -h[2];
}

/* the camera's display mode of the viewer (0 if none) */
static int cardraw_view_mode(int *view)
{
    int *p = (&g_cam_obj_a)[view[1]];

    if (p == NULL)
        p = (&g_cam_active)[view[1]];
    return p == NULL ? 0 : *p;
}

/* LOD (-1 = not drawn, 1 near, 2 far) and distance estimate of a non-car object from its bounding box */
/* 0x50ef80 */
int cardraw_calc_object_lod(int *view, void *obj, float *dist)
{
    float h[3];
    float e[24];
    float p[3];
    float m[9];
    float rec[8 * 8];
    CC_F32 float sum;
    CC_F32 float far_d;
    int lod = -1;
    int mode, i;
    unsigned char *fl = (unsigned char *)rec;

    *dist = 0.0f;
    if (CAR_B(obj, 4) == 0)
        return lod;
    mode = cardraw_view_mode(view);
    if (camera_get_target_car(view[1]) == obj && (mode == 1 || mode == 2 || view[0] == 1))
        return lod;
    memcpy(h, CAR_P(obj, 0x90), sizeof(h));
    cardraw_box_corners(e, h);
    cardraw_xform_point(p, CAR_P(obj, 8), (float *)((char *)view + 0x44), (float *)((char *)view + 0x38));
    mat3_mul(CAR_P(obj, 0x34), (float *)((char *)view + 0x44), m);
    sum = 0.0f;
    for (i = 0; i < 8; i++)
        sum = sum + cardraw_project_corner(&rec[i * 8], &e[i * 3], m, p);
    sum = sum * DAT_0059e3f7;
    if ((fl[0x14] & fl[0x34] & fl[0x54] & fl[0x74]) == 0 || (fl[0x94] & fl[0xb4] & fl[0xd4] & fl[0xf4]) == 0) {
        far_d = 100.0f;
        if (g_conntype == 1 || g_opt_mir != 0)
            far_d = far_d * DAT_0059e3ff;
        far_d = camera_get_zoom_scale(view) * far_d;
        *dist = sum;
        if (sum < far_d)
            lod = 1;
        else
            lod = 2;
    }
    return lod;
}

/* draws one non-car object (copter rotors) of the object list with its LOD */
/* 0x50f3c0 */
void cardraw_draw_object(void *obj, int *view)
{
    RList list;
    RList copy;
    CC_F32 float d;

    if (CAR_B(obj, 4) == 0)
        return;
    CAR_I(obj, 0x33c) = 0;
    d = vmath_vec3_distance(CAR_P(obj, 8), (float *)((char *)view + 8));
    if (d > *(float *)((char *)&DAT_005bec78 + DAT_007c3d2c * 0x10 + view[0] * 0x30))
        return;
    CAR_I(obj, 0x338) = cardraw_calc_object_lod(view, obj, CAR_P(obj, 0x33c));
    mrc_reset_draw_list();
    mrc_init_light_defaults();
    mrc_set_backface_flip(g_backface);
    switch (CAR_I(obj, 0x338)) {
    case 0:
    case 1:
        copter_draw_rotor_set_a((char *)obj, (char *)view);
        break;
    case 2:
    case 3:
        copter_draw_rotor_set_l((char *)obj, (char *)view);
    }
    list = mrc_get_draw_list();
    if (g_render_mode == 0) {
        copy = list;
        list = zsort_sort_poly_list(copy);
    }
    mrc_flush_draw_list(view, &list, CAR_F(obj, 0x33c) - DAT_0086fa94);
}
/* draws one prop of the extra object list */
/* 0x50f4f0 */
void cardraw_draw_extra_object(void *obj, int *view)
{
    RList list;
    RList copy;
    CC_F32 float d;

    if (CAR_B(obj, 4) == 0)
        return;
    CAR_I(obj, 0x1f0) = 0;
    d = vmath_vec3_distance(CAR_P(obj, 8), (float *)((char *)view + 8));
    if (d > *(float *)((char *)&DAT_005bec78 + DAT_007c3d2c * 0x10 + view[0] * 0x30))
        return;
    CAR_I(obj, 0x1ec) = 1;
    mrc_reset_draw_list();
    mrc_init_light_defaults();
    mrc_set_backface_flip(g_backface);
    switch (CAR_I(obj, 0x1ec)) {
    case 0:
    case 1:
    case 2:
    case 3:
        prop_update_transform(obj, view);
    }
    list = mrc_get_draw_list();
    if (g_render_mode == 0) {
        copy = list;
        list = zsort_sort_poly_list(copy);
    }
    mrc_flush_draw_list(view, &list, CAR_F(obj, 0x1f0) - DAT_0086fa94);
}

/* LOD of a car for this view (0 best .. 3, -1 = not drawn) and its distance estimate (for sorting) */
/* 0x50f5f0 */
unsigned int cardraw_calc_car_lod(int *view, Car *car, float *dist)
{
    float zoom = camera_get_zoom_scale(view);
    CC_F32 float scale = 1.0f;
    CC_F32 float t1;
    CC_F32 float t2, t3, t4;
    float h[3];
    float e[24];
    float p[3];
    float m[9];
    float sum;
    float *gv = &DAT_00828e54;
    unsigned char *fl = (unsigned char *)gv;
    int mode, i, found;
    Car *target;
    short *sec;
    int idx;

    mode = cardraw_view_mode(view);
    target = camera_get_target_car(view[1]);
    if (car->active == 0)
        return (unsigned int)-1;
    if (target == car && (mode == 1 || view[0] == 1 || mode == 2))
        return (unsigned int)-1;
    if (world_sector_visible_from_view(view, CAR_I(car, 0xf8) >> 3) == 0)
        return (unsigned int)-1;
    *dist = 0.0f;
    sec = (short *)((char *)&g_sector_base + (camera_get_sector_index(view[1]) >> 3) * 0x5e8 + 0xb4);
    if (sec != NULL) {
        found = 0;
        for (i = 0; i <= g_max_sector; i++) {
            if (sec[i * 2] == CAR_I(car, 0xf8) >> 3) {
                found = 1;
                break;
            }
        }
        if (!found)
            return (unsigned int)-1;
    }
    if ((car->flags & 0x10) != 0)
        scale = 1.5f;
    idx = DAT_007c3d2c * 0x10 + view[0] * 0x30;
    *(unsigned int *)&t1 = *(unsigned int *)((char *)&DAT_005bec6c + idx);
    t2 = *(float *)((char *)&DAT_005bec70 + idx) * scale;
    t3 = *(float *)((char *)&DAT_005bec74 + idx) * scale;
    t4 = *(float *)((char *)&DAT_005bec78 + idx) * scale;
    if (g_conntype == 1 || g_opt_mir != 0) {
        t1 = t1 * DAT_0059e407;
        t2 = t2 * DAT_0059e407;
        t3 = DAT_0059e407 * t3;
    }
    if (*(unsigned int *)&zoom != 0x3f800000) {
        t1 = t1 * zoom;
        t2 = t2 * zoom;
        t3 = t3 * zoom;
        t4 = t4 * zoom;
    }
    memcpy(h, CAR_P(car, 0x90), sizeof(h));
    cardraw_box_corners(e, h);
    cardraw_xform_point(p, CAR_P(car, 8), (float *)((char *)view + 0x44), (float *)((char *)view + 0x38));
    mat3_mul(CAR_P(car, 0x34), (float *)((char *)view + 0x44), m);
    sum = 0.0f;
    for (i = 0; i < 8; i++)
        sum = sum + cardraw_project_corner(&gv[i * 8], &e[i * 3], m, p);
    if ((fl[0x14] & fl[0x34] & fl[0x54] & fl[0x74]) != 0 && (fl[0x94] & fl[0xb4] & fl[0xd4] & fl[0xf4]) != 0)
        return (unsigned int)-1;
    sum = sum * DAT_0059e40f;
    *dist = sum;
    if ((mode == 0x10 || mode == 0x11) && target == car)
        return DAT_007c3d2c != 0 ? 1 : 0;
    if (car->linked_car != NULL)
        return DAT_007c3d2c != 0 ? 1 : 0;
    if ((*(unsigned int *)&t1 & 0x7fffffff) != 0 && sum < t1)
        return 0;
    if (sum < t2)
        return 1;
    if (sum < t3)
        return 2;
    if (sum < t4)
        return 3;
    return (unsigned int)-1;
}

/* qsort comparator: farther cars (larger view_distance) first */
/* 0x50fc00 */
int cardraw_cmp_dist_desc(Car **a, Car **b)
{
    int r = 0;
    Car *x = *a;
    Car *y = *b;

    if (x->view_distance > y->view_distance)
        r = -1;
    if (x->view_distance < y->view_distance)
        r = 1;
    return r;
}

/* per-frame draw of every car (far to near), the player's ghost wheels, spikes, flares and the objects */
/* 0x50fc70 */
void cardraw_draw_all(int *view)
{
    Car *car;
    int i;
    Car **order = (Car **)&DAT_00828f88;

    for (i = 0; i < g_all_car_count; i++) {
        car = g_car_ptrs_all[i];
        order[i] = car;
        car->view_distance = 0.0f;
        if (car->active != 0)
            car->lod_level = cardraw_calc_car_lod(view, car, &car->view_distance);
    }
    /* order: the Car * table of the block, read through its name (the mirror on x86-64): elements of a pointer */
    nfs4_qsort(order, g_all_car_count, sizeof(Car *), (int (*)(const void *, const void *))cardraw_cmp_dist_desc);
    for (i = 0; i < g_all_car_count; i++) {
        car = order[i];
        if (car->active != 0 && car->lod_level > -1) {
            if ((car->flags & 0x20) == 0 && car->linked_car != NULL && CAR_I(car, 0x930) != 0
                && CAR_I(car, 0x934) != 0)
                cardraw_draw_attached_model(car, view);
            cardraw_draw_car(car, view);
        }
    }
    if (g_loaded_flag == 1)
        cardraw_draw_player_wheels(view, g_car_ptrs_all[g_local_slot]);
    spikes_draw(view);
    flare_draw_all(view);
    for (i = 0; i < g_copter_count; i++)
        cardraw_draw_object(HELI_CAR(i), view);
    for (i = 0; i < g_prop_count; i++)
        cardraw_draw_extra_object((&g_prop_table)[i], view);
    g_last_frame = g_frame_tick;
}
