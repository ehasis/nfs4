/* seg159: track props (prop_*): reset/free, find free slot, place on track node, load fce/art, spawn. */
#include "nfs4.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

/* prop slot: struct of 0x3bc bytes in an array at 0x86d508 (10 max), pointer table at 0x86fa60 */
#define PROP_SIZE      0x3bc
#define F(p, off, type) (*(type *)((char *)(p) + (off)))
#define FP(p, off, type) (*(type *)PSLOT_DATA((char *)(p) + (off)))   /* pointer field: the props are in the data block */

#define PROP_ACTIVE(p)  F(p, 4, unsigned char)
#define PROP_TYPE(p)    F(p, 0x1e0, int)
#define PROP_ART(p)     FP(p, 0x1e8, int *)
#define PROP_MRC(p)     FP(p, 0x300, Mrc *)

/* resets every prop: rbody state, placed on the last track nodes, inactive */
/* 0x5223f0 */
void prop_reset_all(void)
{
    int i;

    for (i = 0; i < g_prop_count; i++) {
        char *p = (&g_prop_table)[i];
        int node;
        float v[3];
        char *nodes;

        rbody_reset_state(p);
        node = (*(int *)&g_track_node_count) - 10;
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 0.0f;
        nodes = (*(char * *)&g_track_nodes);
        v[0] = (double)F(nodes, node * 0x54 + 0x48, int) * F(nodes, node * 0x54 + 0x3c, float) + DAT_0059ed3e;
        v[2] = (double)i * DAT_0059ed3e;
        rbody_place_on_track_node(p, node, v, g_reverse_dir);
        F(p, 0xf0, int) = F(p, 0xf8, int);
        PROP_ACTIVE(p) = 0;
    }
}

/* 0x5224d0 */
void prop_noop(void)
{
}

/* frees the shared art buffers (once per distinct pointer) and the mrc objects, empties the table */
/* 0x5224e0 */
void prop_free_all(void)
{
    int i, j;
    int *art;

    for (i = 0; i < g_prop_count; i++) {
        art = PROP_ART((&g_prop_table)[i]);
        if (art == 0)
            continue;
        mem_free(art);
        for (j = i + 1; j < g_prop_count; j++) {
            if (art == PROP_ART((&g_prop_table)[j]))
                PROP_ART((&g_prop_table)[j]) = 0;
        }
    }
    for (i = 0; i < g_prop_count; i++) {
        if (PROP_MRC((&g_prop_table)[i]) != 0) {
            mrc_free_object(PROP_MRC((&g_prop_table)[i]));
            PROP_MRC((&g_prop_table)[i]) = 0;
        }
    }
    g_prop_count = 0;
}

/* first inactive prop or NULL */
/* 0x5225d0 */
void *prop_find_free_slot(void)
{
    int i;

    for (i = 0; i < g_prop_count; i++) {
        if (PROP_ACTIVE((&g_prop_table)[i]) == 0)
            return (&g_prop_table)[i];
    }
    return 0;
}

/* activates the prop and puts its rbody on a track node */
/* 0x522620 */
void prop_place_on_track_node(void *prop, int node, float *pos)
{
    PROP_ACTIVE(prop) = 1;
    rbody_place_on_track_node(prop, node, pos, g_reverse_dir);
    F(prop, 0xf0, int) = F(prop, 0xf8, int);
}

/* loads "<dir><name>.fce" of the prop type */
/* 0x522670 */
void *prop_load_fce(int type)
{
    char path[0x100];
    void *r;

    sprintf(path, "%s%s.fce", main_get_dir_string(3), (&g_prop_defs) + type * 0x1c);
    r = file_load_alloc(path, 0x10);
    return r;
}

/* returns the art buffer already loaded for this type, else loads "<dir><name>.art" */
/* 0x5226d0 */
void *prop_load_art(int type)
{
    char path[0x100];
    void *r;
    int i;

    for (i = 0; i < g_prop_count; i++) {
        char *p = (&g_prop_table)[i];
        if (PROP_MRC(p) == 0)
            continue;
        if (PROP_TYPE(p) == type) {
            r = PROP_ART(p);
            return r;
        }
    }
    sprintf(path, "%s%s.art", main_get_dir_string(3), (&g_prop_defs) + type * 0x1c);
    r = file_load_alloc(path, 0x10);
    return r;
}

/* creates count props of the type */
/* 0x522780 */
void prop_spawn_type(int type, int count)
{
    int *art;
    int *first_tex = 0;
    Mrc *mrc = 0;
    int i;

    art = prop_load_art(type);
    for (i = 0; i < count; i++) {
        char *p = (&g_prop_pool) + g_prop_count * PROP_SIZE;

        (&g_prop_table)[g_prop_count] = p;
        F(p, 0x1dc, int) = g_prop_count;
        g_prop_count = g_prop_count + 1;
        PROP_TYPE(p) = type;
        PROP_ART(p) = art;
        mrc = prop_load_fce(PROP_TYPE(p));
        PROP_MRC(p) = mrc;
        mrc_init_object(mrc);
        if (i == 0) {
            mrc_build_car_textures(mrc, art, 0x20, 0);
            first_tex = (int *)((char *)mrc + 0x1f38);
        } else {
            memcpy((char *)mrc + 0x1f38, first_tex, 0x100);
        }
        if (PROP_MRC(p) != 0) {
            Mrc *m = PROP_MRC(p);
            rbody_init(p, g_prop_count, (float)F((&g_prop_defs), PROP_TYPE(p) * 0x1c + 0x10, int),
                       F(m, 0x4c, float), F(m, 0x50, float), F(m, 0x54, float), 0, 0,
                       F((&g_prop_defs), PROP_TYPE(p) * 0x1c + 0x18, float));
        }
        F(p, 7, unsigned char) = 0;
        F(p, 6, unsigned char) = 0;
        F(p, 0x2c, float) = F((&g_prop_defs), PROP_TYPE(p) * 0x1c + 0x14, float);
    }
}

/* clears the table and spawns 6 props of type 0 or 1 (race mode 3 only) */
/* 0x522910 */
void prop_init_all(void)
{
    int i;

    for (i = 0; i < 10; i++)
        (&g_prop_table)[i] = 0;
    g_prop_count = 0;
    memclear((&g_prop_pool), 0x2558); DATA_CLEARED((&g_prop_pool), 0x2558);
    if (g_trackmode == 3) {
        unsigned int track = (*(unsigned int *)&g_track);

        if (track == 10 || track == 14)
            prop_spawn_type(0, 6);
        else
            prop_spawn_type(1, 6);
    }
    prop_noop();
}

/* hooks the rbody/collision/damping callbacks of every prop into the frame callback lists */
/* 0x5229a0 */
void prop_register_callbacks(void)
{
    int i;

    for (i = 0; i < g_prop_count; i++) {
        char *p = (&g_prop_table)[i];

        cblist_insert(g_sim_cblist_a, rbody_update_ground_state, p, 6);
        cblist_insert(g_cblist, rbody_integrate_position, p, 0x1e);
        cblist_insert(g_cblist, rbody_integrate_orientation_64, p, 0x1e);
        cblist_insert(g_sim_cblist_a, rbody_step, p, 0x1e);
        cblist_insert(g_sim_cblist_a, collide_update_car, p, 0x28);
        cblist_insert(g_sim_cblist_a, prop_damp_velocity, p, 0x1e);
    }
}

/* draws the prop body polys with its stored lighting value */
/* 0x522a70 */
void prop_apply_collision(void *prop, int *view)
{
    cardraw_draw_body_polys(prop, view, F(prop, 0x1f0, float), &DAT_008aa360);
}

/* returns b (the original also incremented its local copies) */
/* 0x522aa0 */
int prop_return_second_arg(int a, int b)
{
    (void)a;
    return b;
}

/* updates lighting + mrc transform of the prop for this view */
/* 0x522ad0 */
void prop_update_transform(void *prop, int *view)
{
    CC_F32 float r;

    F(prop, 0x274, unsigned int) = bworldsm_get_poly_avg_color((TrackPos *)((char *)prop + 0xf8), 1);
    cardraw_set_lighting(F(prop, 0x274, unsigned int));
    r = mrc_transform_all_parts(FP(prop, 0x300, Mrc *), (float *)((char *)prop + 0x34), (float *)((char *)prop + 8),
                                (float *)((char *)view + 0x44), (float *)((char *)view + 0x38), 0);
    F(prop, 0x1f0, float) = r;
    if (!(F(prop, 0xdc, float) >= DAT_0059ed5e))
        prop_apply_collision(prop, view);
}

/* damps the prop velocity; small values snap to zero */
/* 0x522b70 */
void prop_damp_velocity(void *prop)
{
    if (F(prop, 0x1a4, short) != 0) {
        float *v = (float *)((char *)prop + 0x58);
        CC_F32 float k = DAT_0059ed66;
        CC_F32 float x = v[0] * k, y = v[1] * k, z = v[2] * k;

        v[2] = z;
        v[1] = y;
        v[0] = x;
        return;
    }
    rbody_damp_velocity_in_ground_frame(prop);
    if (!(fabs(F(prop, 0x14, float)) >= DAT_0059ed6a))
        F(prop, 0x14, int) = 0;
    if (!(fabs(F(prop, 0x18, float)) >= DAT_0059ed6a))
        F(prop, 0x18, int) = 0;
    if (!(fabs(F(prop, 0x1c, float)) >= DAT_0059ed6a))
        F(prop, 0x1c, int) = 0;
    /* original bugs: the three tests on 0x58/0x5c/0x60 all clear 0x5c */
    if (!(fabs(F(prop, 0x58, float)) >= DAT_0059ed6e))
        F(prop, 0x5c, int) = 0;
    if (!(fabs(F(prop, 0x5c, float)) >= DAT_0059ed6e))
        F(prop, 0x5c, int) = 0;
    if (!(fabs(F(prop, 0x60, float)) >= DAT_0059ed6e))
        F(prop, 0x5c, int) = 0;
}
