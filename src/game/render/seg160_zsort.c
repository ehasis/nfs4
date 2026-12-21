/* seg160: zsort, depth sorting of the renderer's polygon lists (far buckets, near buckets, layers). */
#include "nfs4.h"

/* RPoly (render polygon list node: next at +0; type 0 = quad, 1 = triangle, 2/3 = variants) and RList come from
   symbols/types/common.tsv. Local views of what zsort reads through RPoly.verts and RPoly.mat: */
typedef struct ZVert { int pad0, pad4; float z; int pad0c; unsigned int flags; } ZVert;   /* z at +8, flags at +0x10 */
typedef struct ZMat { int pad0, pad4; unsigned char flags; unsigned char layer; } ZMat;   /* flags at +8, layer at +9 */
#define PMAT(p) ((ZMat *)(p)->mat)                       /* RPoly.mat is void * in the common type */
/* R09b T07: the buckets (g_sort_buckets, g_far_buckets, g_near_buckets, the layers DAT_0086fab4) are RList arrays
   out of the data block (nfs4_obj_*, nfs4_data_ptr.h): on x86-64 RList and RPoly have their pointers as C members
   (RList 0x18, RPoly next at +0x20, the place of PSLOT(RPoly, n, 0x0) of the producers), so the member accesses and
   the RPoly ** of zsort_insert_sorted_near (a bucket head or a node's next) are right on both; the clears take the
   size of the whole array, PSIZE(RList) per bucket */




/* min/max depth of the list (average z of the vertices, stored in poly->depth) and scale = K / (max - min) */
/* 0x522c80 */
void zsort_compute_depth_range(void *poly_list, float *min_z, float *scale)
{
    RPoly *p = poly_list;
    CC_F32 float maxz = -999999.0f;
    CC_F32 float d;

    *min_z = 999999.0f;
    for (; p; p = p->next) {
        if (p->type == 0 || p->type == 2) {
            ZVert *v0 = p->verts[0], *v1 = p->verts[1], *v2 = p->verts[2], *v3 = p->verts[3];
            d = (v0->z + v1->z + v2->z + v3->z) * g_k_quad_avg;
        } else if (p->type == 1 || p->type == 3) {
            ZVert *v0 = p->verts[0], *v1 = p->verts[1], *v2 = p->verts[2];
            d = (v0->z + v1->z + v2->z) * g_k_tri_avg;
        } else {
            continue;
        }
        if (d < *min_z) *min_z = d;
        if (d > maxz) maxz = d;
        p->depth = d;
    }
    if (maxz - *min_z == 0)
        *scale = 0.0f;
    else
        *scale = g_k_range_num / (maxz - *min_z);
}

/* insertion sort of every poly (types 0..3, others are dropped) into g_sort_buckets, stable for equal depth */
/* 0x522dc0 */
void zsort_bucket_insert_sorted(void *poly_list, float min_z, float scale)
{
    RPoly *p = poly_list;

    while (p) {
        RPoly *next = p->next;
        if (p->type == 0 || p->type == 1 || p->type == 2 || p->type == 3) {
            CC_F32 float depth = p->depth;
            int idx = cc_fistp((depth - min_z) * scale);    /* not clamped */
            RPoly *head = (&g_sort_buckets)[idx].head;
            RPoly *tail = (&g_sort_buckets)[idx].tail;
            RPoly *q = head, *prev = 0;
            while (q && !(depth < q->depth)) {
                prev = q;
                q = q->next;
            }
            if (q == head) {
                p->next = q;
                head = p;
                if (tail == 0) tail = head;
            } else if (q == 0) {
                p->next = 0;
                tail->next = p;
                tail = p;
            } else {
                prev->next = p;
                p->next = q;
            }
            (&g_sort_buckets)[idx].head = head;
            (&g_sort_buckets)[idx].tail = tail;
        }
        p = next;
    }
}

/* joins the 1600 sort buckets (last to first) into one list */
/* 0x522ef0 */
RList zsort_concat_buckets(void)
{
    RList r = g_empty_list;
    RList *b = &(&g_sort_buckets)[1599];
    int i;

    for (i = 0; i < 1600; i++, b--) {
        if (b->head == 0) continue;
        if (r.head == 0)
            r.head = b->head;
        else
            r.tail->next = b->head;
        r.tail = b->tail;
    }
    return r;
}

/* depth-sorts a poly list: returns the sorted list */
/* 0x522f70 */
RList zsort_sort_poly_list(RList list)
{
    float min_z, scale;

    memclear((&g_sort_buckets), 1600 * PSIZE(RList));
    zsort_compute_depth_range(list.head, &min_z, &scale);
    zsort_bucket_insert_sorted(list.head, min_z, scale);
    return zsort_concat_buckets();
}

/* 0x522fd0 */
void zsort_clear_far_buckets(void)
{
    if (g_render_mode == 0)
        memclear((&g_far_buckets), 4000 * PSIZE(RList));
}

/* appends a whole list to the far bucket for the given depth (only in mode 0) */
/* 0x522ff0 */
void zsort_merge_list_at_depth(RList list, float depth)
{
    int idx;

    if (g_render_mode == 0) {
        idx = cc_fistp((depth + g_zdepth_bias) * g_k_far_bias_scale);
        if (idx < 0) idx = 0;
        else if (idx > 0xf9f) idx = 0xf9f;
        (&g_far_buckets)[idx] = rframe_select_list_range((&g_far_buckets)[idx], list);
    }
}

/* puts every poly of the list into the far bucket for its depth (mode 0 only) */
/* 0x523090 */
void zsort_bucket_poly_list(void *poly_list, float ref_z)
{
    RPoly *p = poly_list;
    RPoly *next;
    CC_F32 float d;
    int idx;

    if (g_render_mode != 0) return;
    for (; p; p = next) {
        next = p->next;
        p->next = 0;
        if (p->type == 0) {
            ZVert *v0 = p->verts[0], *v1 = p->verts[1], *v2 = p->verts[2], *v3 = p->verts[3];
            d = (v0->z + v1->z + v2->z + v3->z) * DAT_0059ed82;
            if (p->mat) {
                unsigned int fl = PMAT(p)->flags;
                if (fl & 0x20) d = d + DAT_0059ed8a;
                if (fl & 0x80) d = (ref_z + DAT_0059ed8a) + d;
            }
            idx = cc_fistp((d - ref_z + g_zdepth_bias) * DAT_0059ed8e);
            if (idx < 0) idx = 0;
            else if (idx > 0xf9f) idx = 0xf9f;
        } else if (p->type == 1) {
            ZVert *v0 = p->verts[0], *v1 = p->verts[1], *v2 = p->verts[2];
            d = (v0->z + v1->z + v2->z) * DAT_0059ed92;
            idx = cc_fistp((d - ref_z + g_zdepth_bias) * DAT_0059ed8e);
            if (idx < 0) idx = 0;
            else if (idx > 0xf9f) idx = 0xf9f;
        } else {
            idx = 0;
        }
        if ((&g_far_buckets)[idx].head)
            (&g_far_buckets)[idx].tail->next = p;
        else
            (&g_far_buckets)[idx].head = p;
        (&g_far_buckets)[idx].tail = p;
    }
}

/* joins the 4000 far buckets (last to first) into one list; empty in mode != 0 */
/* 0x523290 */
RList zsort_concat_far_buckets(void)
{
    RList r = g_empty_list;
    RList *b = &(&g_far_buckets)[3999];
    int i;

    if (g_render_mode == 0) {
        for (i = 0; i < 4000; i++, b--) {
            if (r.head != 0) {
                if (b->head) {
                    r.tail->next = b->head;
                    r.tail = b->tail;
                }
            } else {
                r = *b;
            }
        }
    }
    return r;
}

/* 0x523320 */
void zsort_clear_near_buckets(void)
{
    if (g_render_mode != 0)
        memclear((&g_near_buckets), 1600 * PSIZE(RList));
}

/* mode 0: far buckets; else inserts each poly into its near bucket, sorted far to near (stable) */
/* 0x523340 */
void zsort_insert_sorted_near(void *poly_list, float ref_z)
{
    RPoly *p = poly_list;
    RPoly *next;
    int idx;

    if (g_render_mode == 0) {
        zsort_bucket_poly_list(poly_list, ref_z);
        return;
    }
    for (; p; p = next) {
        RPoly *slot_node;
        RPoly **slot;
        next = p->next;
        idx = cc_fistp(p->depth * DAT_0059ed9a);
        if (idx < 0) idx = 0;
        else if (idx > 0x63f) idx = 0x63f;
        if ((&g_near_buckets)[idx].head == 0) {
            p->next = 0;
            (&g_near_buckets)[idx].head = p;
            (&g_near_buckets)[idx].tail = p;
        } else {
            slot = &(&g_near_buckets)[idx].head;
            for (;;) {
                if (*slot == 0) break;
                slot_node = *slot;
                if (slot_node->depth < p->depth) {
                    p->next = slot_node;
                    *slot = p;
                    break;
                }
                if (slot_node->next == 0) {
                    p->next = 0;
                    (&g_near_buckets)[idx].tail->next = p;
                    (&g_near_buckets)[idx].tail = p;
                    break;
                }
                slot = &slot_node->next;
            }
        }
    }
}

/* joins the 1600 near buckets (last to first); empty in mode 0 */
/* 0x523450 */
RList zsort_concat_near_buckets(void)
{
    RList r = g_empty_list;
    RList *b = &(&g_near_buckets)[1599];
    int i;

    if (g_render_mode != 0) {
        for (i = 0; i < 1600; i++, b--) {
            if (b->head == 0) continue;
            if (r.head == 0)
                r.head = b->head;
            else
                r.tail->next = b->head;
            r.tail = b->tail;
        }
    }
    return r;
}

/* 0x5234e0 */
void zsort_clear_layers(int clear_far)
{
    if (g_render_mode != 0) {
        if (clear_far)
            memclear((&g_far_buckets), 4000 * PSIZE(RList));
        memclear((&DAT_0086fab4), 256 * PSIZE(RList));
    }
}

/* mode 0: far buckets; else polys go to the near buckets (material flag 0x40), a layer (all vertex
   flag bytes 0xff) or the far buckets by depth. Types 2/3 that don't qualify for a layer are dropped. */
/* 0x523520 */
void zsort_classify_polys(void *poly_list, float ref_z)
{
    RPoly *p = poly_list;
    RPoly *next;
    CC_F32 float d;
    int idx;

    if (g_render_mode == 0) {
        zsort_bucket_poly_list(poly_list, ref_z);
        return;
    }
    for (; p; p = next) {
        ZVert *v0, *v1, *v2, *v3;
        unsigned int m, a;
        next = p->next;
        v0 = p->verts[0]; v1 = p->verts[1]; v2 = p->verts[2]; v3 = p->verts[3];
        if (p->mat && (PMAT(p)->flags & 0x40)) {
            p->next = 0;
            zsort_insert_sorted_near(p, 0.0f);
            continue;
        }
        p->next = 0;
        if (p->type == 0)
            a = v0->flags & v1->flags & v2->flags & v3->flags;
        else
            a = v0->flags & v1->flags & v2->flags;
        m = a >> 24;
        if (m == 0xff && (p->mat == 0 || !(PMAT(p)->flags & 4))) {
            idx = PMAT(p)->layer;    /* NULL material would crash here in the original too */
            if ((&DAT_0086fab4)[idx].head)
                (&DAT_0086fab4)[idx].tail->next = p;
            else
                (&DAT_0086fab4)[idx].head = p;
            (&DAT_0086fab4)[idx].tail = p;
            continue;
        }
        if (p->type == 0) {
            d = (v0->z + v1->z + v2->z + v3->z) * DAT_0059eda2;
        } else if (p->type == 1) {
            d = (v0->z + v1->z + v2->z) * DAT_0059edb2;
        } else {
            continue;
        }
        idx = cc_fistp((d - ref_z + g_zdepth_bias) * DAT_0059edaa);
        if (idx < 0) idx = 0;
        else if (idx > 0xf9f) idx = 0xf9f;
        if ((&g_far_buckets)[idx].head)
            (&g_far_buckets)[idx].tail->next = p;
        else
            (&g_far_buckets)[idx].head = p;
        (&g_far_buckets)[idx].tail = p;
    }
}

/* appends a list to the overlay list (mode != 0) or sorts it into the far buckets (mode 0) */
/* 0x5237a0 */
void zsort_append_overlay_list(RList list, float ref_z)
{
    if (list.head) {
        if (g_render_mode == 0)
            zsort_bucket_poly_list(list.head, ref_z);
        else
            g_overlay_list = rframe_select_list_range(g_overlay_list, list);
    }
}

/* concatenates layers 0..255 (and the far buckets if include_far) into one list; empty in mode 0 */
/* 0x523810 */
RList zsort_collect_layer_lists(int include_far)
{
    RList r;
    int i;

    if (g_render_mode == 0) {
        r = g_empty_list;
    } else {
        r = (&DAT_0086fab4)[0];
        for (i = 1; i < 256; i++) {
            RList *b = &(&DAT_0086fab4)[i];
            if (r.head != 0) {
                if (b->head) {
                    r.tail->next = b->head;
                    r.tail = b->tail;
                }
            } else {
                r = *b;
            }
        }
        if (include_far) {
            RList *b = &(&g_far_buckets)[3999];
            for (i = 0; i < 4000; i++, b--) {
                if (r.head != 0) {
                    if (b->head) {
                        r.tail->next = b->head;
                        r.tail = b->tail;
                    }
                } else {
                    r = *b;
                }
            }
        }
    }
    return r;
}

/* sets the depth bias / scale parameters (floats at 0x86fa8c..0x86fab0) for the current mode */
/* 0x523900 */
void zsort_init_depth_params(void)
{
    if (g_render_mode == 0) {
        g_prim_zref0 = 0.0f;
        DAT_0086fa9c = 12.0f;
        DAT_0086fa94 = 10.0f;
        g_prim_zref3 = 9.5f;
        DAT_0086fa98 = 9.0f;
        g_prim_zref1 = 5.5f;
        DAT_0086fa90 = 5.5f;
        g_overlay_zref = 4.0f;
        g_prim_zref2 = 3.0f;
        g_zdepth_bias = 12.0f;
    } else {
        g_overlay_zref = 4.0f;
        DAT_0086fa90 = 6.0f;
        DAT_0086fa94 = 0.0f;
        DAT_0086fa98 = 0.0f;
        DAT_0086fa9c = 0.0f;
        g_prim_zref3 = 6.0f;
        g_prim_zref0 = 0.0f;
        g_prim_zref2 = 0.0f;
        g_zdepth_bias = 6.0f;
        g_prim_zref1 = 10.0f;
    }
}

/* 0x5239d0 */
void zsort_reset(void)
{
    zsort_init_depth_params();
}

/* 0x5239e0 */
void zsort_noop(void)
{
}
