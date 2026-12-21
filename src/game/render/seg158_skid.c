/* seg158: skid mark buffers (skid_*): project mark verts, add mark segment, draw, alloc/reset/free. */
#include "nfs4.h"
#include <math.h>
#include <string.h>

/* per-sector mark buffer (stride 0x3614): pos[3] origin, head, count, 0x200 quads of 12 shorts
   (offset 0x14), 0x200 strength/kind bytes (0x3014), 0x200 pairs of alpha bytes (0x3214) */
#define SKID_STRIDE        0x3614

/* render node arena (rframe): the cursor and base are pointers kept in int words of the data block (slots.tsv) */
#define ARENA_CUR          (*(unsigned char **)&g_arena_cursor)
#define ARENA_BASE         (*(unsigned char **)&g_node_base)

/* the skid quads are RPoly nodes of 0xc0 (option B of spec R09b, D33, as seg059 reads them): the header pointers are
   the members of RPoly, the body (the 4 vertices at +0x40..+0xa0) is shifted by RP_SHIFT (0 on i686, 0x30 on
   x86-64), and a node takes RP_SIZE(0xc0) of the arena (0x100 on x86-64) */
#define RP_SHIFT           (PSIZE(RPoly) - 0x20)
#define RP_BODY(o)         ((o) + RP_SHIFT)
#define RP_SIZE(n)         (((n) + RP_SHIFT + 0x1f) & ~0x1f)

/* converts count short triples to floats (scale * short + origin) and projects them into out */
/* 0x521a50 */
void skid_project_mark_verts(int count, short *pts, float *origin, float *a, float *b, float *out)
{
    short *src = pts;
    float *dst = (&g_skid_tmpverts);
    CC_F32 float ox = origin[0], oy = origin[1], oz = origin[2];
    CC_F32 float scale = DAT_0059ed01;
    int n = count;

    while (--n != -1) {
        dst[0] = (double)src[0] * scale + ox;
        dst[1] = (double)src[1] * scale + oy;
        dst[2] = (double)src[2] * scale + oz;
        src += 3;
        dst += 3;
    }
    clip_transform_project_verts(count, (&g_skid_tmpverts), a, b, out);
}

/* appends the quad (quad_a edge, quad_b edge) to the ring of the sector's buffer.
   Note: the asm uses the 2nd stack arg (kind) only for the ==2 test and the 3rd (sector) as the
   buffer index; seg175's caller passes its (sector, kind) in the slots of (kind, sector). */
/* 0x521b00 */
void skid_add_mark_segment(float *quad_a, float *quad_b, char prev_alpha, char alpha, int enable, int kind, int sector, int strength)
{
    CC_F32 float b[6], a[6];
    CC_F32 float lift = DAT_005bee54;
    char *buf;
    float *org;
    CC_F32 double dx, dz;
    int head;
    short *q;
    unsigned char *flags, *nib;

    if (strength < 1)
        strength = 1;
    else if (strength > 15)
        strength = 15;

    b[0] = quad_b[0];
    b[1] = quad_b[1] + lift;
    b[2] = quad_b[2];
    b[3] = quad_b[3];
    b[4] = quad_b[4] + lift;
    b[5] = quad_b[5];
    a[0] = quad_a[0];
    a[1] = quad_a[1] + lift;
    a[2] = quad_a[2];
    a[3] = quad_a[3];
    a[4] = lift + quad_a[4];
    a[5] = quad_a[5];

    if (enable == 0)
        return;
    buf = g_skid_bufs + sector * SKID_STRIDE;
    org = (float *)buf;
    if (*(int *)(buf + 0x10) == 0) {
        float *first = (&g_skid_first_pos) + sector * 0x17a;
        org[0] = first[0];
        org[1] = first[1];
        org[2] = first[2];
    }
    dz = (double)org[2] - (double)a[2];
    dx = (double)org[0] - (double)a[0];
    if (cc_sqrt(dz * dz + dx * dx) > DAT_0059ed05)
        return;
    dz = (double)org[2] - (double)b[2];
    dx = (double)org[0] - (double)b[0];
    if (cc_sqrt(dz * dz + dx * dx) > DAT_0059ed05)
        return;

    head = *(int *)(buf + 0xc);
    q = (short *)(buf + 0x14 + head * 24);
    flags = (unsigned char *)(buf + 0x3214 + head * 2);
    {
        CC_F32 float sc = DAT_0059ed09;
        q[0]  = cc_fistp(((double)a[0] - org[0]) * sc);
        q[1]  = cc_fistp(((double)a[1] - org[1]) * sc);
        q[2]  = cc_fistp(((double)a[2] - org[2]) * sc);
        q[3]  = cc_fistp(((double)a[3] - org[0]) * sc);
        q[4]  = cc_fistp(((double)a[4] - org[1]) * sc);
        q[5]  = cc_fistp(((double)a[5] - org[2]) * sc);
        q[6]  = cc_fistp(((double)b[3] - org[0]) * sc);
        q[7]  = cc_fistp(((double)b[4] - org[1]) * sc);
        q[8]  = cc_fistp(((double)b[5] - org[2]) * sc);
        q[9]  = cc_fistp(((double)b[0] - org[0]) * sc);
        q[10] = cc_fistp(((double)b[1] - org[1]) * sc);
        q[11] = cc_fistp(((double)b[2] - org[2]) * sc);
    }
    flags[0] = (unsigned char)prev_alpha;
    flags[1] = (unsigned char)alpha;

    nib = (unsigned char *)(buf + 0x3014 + head);
    *nib = (unsigned char)((*nib & 0x0f) | ((strength & 0x0f) << 4));
    if (kind == 2) {
        *nib = (unsigned char)((*nib & 0xf0) | 2);
    } else {
        unsigned int r = rand_step();
        *nib = (unsigned char)((*nib & 0xf0) | (r & 1));
    }
    *(int *)(buf + 0xc) = (*(int *)(buf + 0xc) + 1) % 0x200;
    if (*(int *)(buf + 0x10) < 0x200)
        (*(int *)(buf + 0x10))++;
}

/* builds the poly list of all skid quads near the view and submits it */
/* 0x521e80 */
void skid_draw_view(int *view)
{
    RList list;                   /* first, last node (an RList: rframe_submit_list reads it as one) */
    unsigned char *first = 0, *last = 0;
    int sector, k, idx;
    short *cell;
    CC_F32 float zoom;
    float *vf = (float *)view;

    sector = camera_get_sector_index(view[1]) >> 3;
    cell = (short *)((&g_skid_cells) + sector * 0x5e8);
    zoom = camera_get_zoom_scale(view);
    switch ((*(unsigned int *)&g_glow_disable)) {
    case 0:
        if (view[0] == 1)
            zoom = zoom * DAT_0059ed2d;
        break;
    case 1:
        zoom = zoom * DAT_0059ed31;
        if (view[0] == 1)
            return;
        break;
    case 2:
        return;
    default:
        break;
    }

    for (k = 0; k <= g_max_sector; k++) {
        char *buf;
        int n, cnt;
        CC_F32 double dx, dz;

        idx = cell[k * 2];
        if (idx < 0 || idx > g_max_sector)
            continue;
        buf = g_skid_bufs + idx * SKID_STRIDE;
        dz = (double)*(float *)(buf + 8) - (double)vf[4];
        dx = (double)*(float *)buf - (double)vf[2];
        if (!(cc_sqrt(dz * dz + dx * dx) <= (double)zoom * DAT_0059ed39))
            continue;
        n = *(int *)(buf + 0x10) << 2;
        if (n == 0)
            continue;
        cnt = *(int *)(buf + 0x10);
        skid_project_mark_verts(n, (short *)(buf + 0x14), (float *)buf, (float *)(view + 0x11), (float *)(view + 0xe), (&g_skid_outverts));
        if ((int)(ARENA_CUR + cnt * RP_SIZE(0xc0) - ARENA_BASE) <= g_node_limit) {
            unsigned char *p = ARENA_CUR;
            int made = 0;
            unsigned char *vert = (unsigned char *)(&g_skid_outverts);
            unsigned char *nib = (unsigned char *)(buf + 0x3014);
            unsigned char *alp = (unsigned char *)(buf + 0x3214);

            while (--cnt != -1) {
                if ((vert[0x14] & vert[0x34] & vert[0x54] & vert[0x74]) == 0) {
                    unsigned int lvl = *nib >> 4;
                    if (first == 0)
                        first = p;
                    else
                        ((RPoly *)last)->next = (RPoly *)p;
                    last = p;
                    ((RPoly *)p)->next = 0;
                    *(short *)(p + 4) = 0;
                    *(short *)(p + 6) = 0xc0;
                    ((RPoly *)p)->verts[0] = p + RP_BODY(0x40);
                    ((RPoly *)p)->verts[1] = p + RP_BODY(0x60);
                    ((RPoly *)p)->verts[2] = p + RP_BODY(0x80);
                    ((RPoly *)p)->verts[3] = p + RP_BODY(0xa0);
                    memcpy(p + RP_BODY(0x40), vert + 0x00, 0x20);
                    memcpy(p + RP_BODY(0x60), vert + 0x20, 0x20);
                    memcpy(p + RP_BODY(0x80), vert + 0x40, 0x20);
                    memcpy(p + RP_BODY(0xa0), vert + 0x60, 0x20);
                    ((RPoly *)p)->mat = (&g_skid_palette) + (*nib & 0xf) * 12;
                    *(int *)(p + RP_BODY(0x58)) = 0;
                    *(int *)(p + RP_BODY(0x5c)) = 0;
                    *(int *)(p + RP_BODY(0x78)) = 0x3f800000;
                    *(int *)(p + RP_BODY(0x7c)) = 0;
                    *(int *)(p + RP_BODY(0x98)) = 0x3f800000;
                    *(float *)(p + RP_BODY(0x9c)) = (float)(int)lvl;
                    *(int *)(p + RP_BODY(0xb8)) = 0;
                    *(float *)(p + RP_BODY(0xbc)) = (float)(int)lvl;
                    *(unsigned int *)(p + RP_BODY(0x70)) = ((unsigned int)alp[0] << 24) | 0xffffff;
                    *(unsigned int *)(p + RP_BODY(0x50)) = *(unsigned int *)(p + RP_BODY(0x70));
                    *(unsigned int *)(p + RP_BODY(0xb0)) = ((unsigned int)alp[1] << 24) | 0xffffff;
                    *(unsigned int *)(p + RP_BODY(0x90)) = *(unsigned int *)(p + RP_BODY(0xb0));
                    p += RP_SIZE(0xc0);
                    made++;
                }
                vert += 0x80;
                nib++;
                alp += 2;
            }
            ARENA_CUR = ARENA_CUR + made * RP_SIZE(0xc0);
            ARENA_CUR = ARENA_CUR + 0x1f;
            ARENA_CUR = (unsigned char *)((uintptr_t)ARENA_CUR & ~(uintptr_t)0x1f);
            if (g_node_limit < (int)(ARENA_CUR - ARENA_BASE))
                fatal_error("CRender_GetTm() raM out of raN\n");
        }
    }

    list.head = (RPoly *)first;
    list.tail = (RPoly *)last;
    if (last != 0)
        ((RPoly *)last)->next = 0;
    if (g_render_mode != 0)
        rframe_submit_list(view, (int *)&list);
    else
        zsort_classify_polys(first, DAT_0086fa90);
}

/* allocates the per-sector buffers and clears the ring head/count of each */
/* 0x522300 */
void skid_alloc_buffers(void)
{
    int i;
    int size = (g_max_sector + 1) * SKID_STRIDE;

    g_skid_bufs = mem_alloc(&DAT_0059ed3d, size, 0);
    for (i = 0; g_max_sector + 1 > i; i++) {
        *(int *)(g_skid_bufs + i * SKID_STRIDE + 0xc) = 0;
        *(int *)(g_skid_bufs + i * SKID_STRIDE + 0x10) = 0;
    }
}

/* empties every sector buffer */
/* 0x522370 */
void skid_reset_buffers(void)
{
    int i;

    for (i = 0; g_max_sector + 1 > i; i++) {
        *(int *)(g_skid_bufs + i * SKID_STRIDE + 0xc) = 0;
        *(int *)(g_skid_bufs + i * SKID_STRIDE + 0x10) = 0;
    }
}

/* frees the buffers if allocated */
/* 0x5223c0 */
void skid_free_buffers(void)
{
    if (g_skid_bufs != 0) {
        mem_free(g_skid_bufs);
        g_skid_bufs = 0;
    }
}
