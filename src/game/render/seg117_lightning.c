/* seg117: weather lightning bolts (node pool of 0xf0 nodes, recursive branch building, spawn, update, draw). */
#include "nfs4.h"



#define NODE_COUNT 0xf0

/* node layout (dwords): [0]=life [1]=is_root [2]=size(f) [3]=angle(f) [4..6]=pos(f) [7]=child count [8..11]=child ptrs */
/* child pointer j of a node (dwords [8..]; layout slot, slots.tsv). The pool lies in the data block (0x81b00c), so on
   x86-64 the child pointers live in the mirror of the block (spec R09b) */
#define NCHILD(n, j) (*(int **)PSLOT_DATA((unsigned int *)((n) + 8) + (j)))

/* the segments drawn are RPoly nodes of 0xc0 (option B of spec R09b, D33, as seg059 reads them): the header
   pointers are the members of RPoly, the body (the 4 vertices at +0x40..+0xa0) is shifted by RP_SHIFT (0 on i686,
   0x30 on x86-64), and a node asks rframe_alloc_node for RP_NODE(0xc0) (0x100 on x86-64 after its rounding) */
#define RP_SHIFT     (PSIZE(RPoly) - 0x20)
#define RP_BODY(o)   ((o) + RP_SHIFT)
#define RP_NODE(n)   ((n) + RP_SHIFT)

/* screen vertex (8 dwords): sx sy z rcp color flags(byte) ... */
typedef struct { float sx, sy, z, rcp; unsigned int color; unsigned char flags; unsigned char pad[11]; } LVert;

/* project a node position with the camera matrix (cam+0x44), fill sx/sy/z/rcp */
static void project_vertex(LVert *v, float *pos, float *m)
{
    CC_F32 float t[3];
    CC_F32 float rcp;

    t[0] = pos[0] * m[0] + pos[1] * m[3] + pos[2] * m[6];
    t[1] = pos[0] * m[1] + pos[1] * m[4] + pos[2] * m[7];
    t[2] = pos[0] * m[2] + pos[1] * m[5] + pos[2] * m[8];
    if ((*(unsigned int *)&t[2] & 0x7fffffff) == 0)
        *(unsigned int *)&t[2] = 0x37800080;
    rcp = 1.0f / t[2];
    v->rcp = rcp;
    v->sx = g_proj_ox + g_lens_x * rcp * t[0];
    v->z = t[2];
    v->sy = g_proj_oy + g_lens_y * rcp * t[1];
}

/* clip outcode of a projected vertex (compares float bit patterns as ints, like the original) */
static unsigned char clip_flags(LVert *v)
{
    int b;
    unsigned char f;

    b = *(int *)&v->rcp;
    if ((b & 0x80000000) || b >= g_clip_zmax)
        return 0x10;
    f = 0;
    b = *(int *)&v->sy;
    if ((b & 0x80000000) || b < g_oc_ymin)
        f = 8;
    else if (b > g_oc_ymax)
        f = 4;
    b = *(int *)&v->sx;
    if ((b & 0x80000000) || b < g_oc_xmin)
        f |= 1;
    else if (b > g_oc_xmax)
        f |= 2;
    return f;
}

/* clears the whole pool and the active root */
/* 0x4e6b50 */
void lightning_clear_pool(void)
{
    memclear((&DAT_0081b00c), 0x2d00); DATA_CLEARED(&DAT_0081b00c, 0x2d00);
    g_root = NULL;
}

/* if a bolt is active: copies its position, alpha = life*510/lifemax (max 255); returns 1, else 0 */
/* 0x4e6b70 */
int lightning_get_active_params(int *pos, int *alpha)
{
    int *root = g_root;
    int a;

    if (root == NULL)
        return 0;
    pos[0] = root[4];
    pos[1] = root[5];
    pos[2] = root[6];
    a = (root[0] * 2 * 0xff) / g_life_max;
    if (a >= 0xff)
        a = 0xff;
    *alpha = a;
    return 1;
}

/* a free node (life == 0) of the pool: the LAST free one wins the scan; NULL if none */
/* 0x4e6bd0 */
int *lightning_alloc_node(void)
{
    int *found = NULL;
    int i;
    int *node;

    for (i = 0; i < NODE_COUNT; i++) {
        node = &(&DAT_0081b00c)[i * 12];
        if (node[0] == 0)
            found = node;
    }
    return found;
}

/* recursive: allocs a node under parent, jitters its angle, places it, and builds children */
/* 0x4e6c30 */
int lightning_build_branch(int *parent, int **out_node, unsigned int depth, unsigned int split_depth, float spread)
{
    int *node;
    int r;
    float *nf, *pf;

    if (depth == 0)
        return 0;
    *out_node = lightning_alloc_node();
    node = *out_node;
    if (node == NULL)
        return 0;
    nf = (float *)node;
    pf = (float *)parent;
    node[0] = parent[0];
    node[1] = 0;
    r = (int)(rand_step() % 5) - 2;
    nf[3] = spread * DAT_0059a032 * r + pf[3];
    nf[4] = cos_rev(nf[3]) * g_len_scale + pf[4];
    nf[6] = sin_rev(nf[3]) * g_len_scale + pf[6];
    sky_set_cloud_vert_height(&nf[4]);
    nf[2] = (1.0 - (double)(int)depth / DAT_005bcef0) * g_size_scale;
    node[7] = 0;
    if (depth == split_depth && (rand_step() % depth) != 0) {
        /* split in two: one full-depth branch and one half-depth with reduced spread */
        node = *out_node;
        node[7] += lightning_build_branch(node, &NCHILD(node, 0), depth - 1,
                                          (int)((double)(int)split_depth * DAT_0059a03a), g_spread);
        {
            CC_F32 float sp2 = g_spread * DAT_0059a042;
            node = *out_node;
            node[7] += lightning_build_branch(node, &NCHILD(node, 1), (int)depth >> 1,
                                              (int)((double)(int)split_depth * DAT_0059a04a), sp2);
        }
    } else {
        node = *out_node;
        node[7] += lightning_build_branch(node, &NCHILD(node, 0), depth - 1, split_depth, g_spread);
    }
    return 1;
}

/* starts a new bolt at (x,y,z) with the given angle; becomes the active root */
/* 0x4e6e00 */
void lightning_spawn(float x, float y, float z, float angle)
{
    int *node = lightning_alloc_node();
    float *nf;
    int split;

    if (node == NULL)
        return;
    nf = (float *)node;
    node[0] = g_life_max;
    node[1] = 1;
    nf[4] = x;
    nf[5] = y;
    nf[6] = z;
    nf[3] = angle;
    node[2] = 0;
    split = (int)((double)DAT_005bcef0 * DAT_0059a052);
    node[7] = 0;
    node[7] += lightning_build_branch(node, &NCHILD(node, 0), DAT_005bcef0, split, g_spread);
    g_root = node;
}

/* random +-1 jitter of every live node, ages it, clears the root when its life runs out.
   The original leaves the loop counter in EAX (always 0xef); reproduced. */
/* 0x4e6eb0 */
int lightning_update(int unused)
{
    int i;
    int *node;
    int jx, jz;

    (void)unused;

    for (i = 0; i < NODE_COUNT; i++) {
        node = &(&DAT_0081b00c)[i * 12];
        if (node[0] == 0)
            continue;
        jx = (int)(rand_step() % 3) - 1;
        jz = (int)(rand_step() % 3) - 1;
        ((float *)node)[4] = jx * ((float *)node)[2] + ((float *)node)[4];
        ((float *)node)[6] = jz * ((float *)node)[2] + ((float *)node)[6];
        node[0]--;
        if (g_root == node && node[0] == 0)
            g_root = NULL;
    }
    return NODE_COUNT - 1;
}

/* draws every live node as segments (quads of 0xc0 bytes in the render frame) to its children.
   Returns 0xef like the original (leftover loop counter). */
/* 0x4e6f80 */
int lightning_draw(void *cam)
{
    int i, j;
    int *node;
    LVert a, b;
    float *m = (float *)((char *)cam + 0x44);
    int alpha;
    unsigned int color;
    int *q;
    LVert *v0, *v1, *v2, *v3;

    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    for (i = 0; i < NODE_COUNT; i++) {
        node = &(&DAT_0081b00c)[i * 12];
        if (node[0] == 0)
            continue;
        alpha = (node[0] * 0x1fe) / g_life_max;
        if (alpha > 0xfe)
            alpha = 0xff;
        color = (unsigned int)alpha << 24 | 0xe2e2ff;
        if (node[1] != 0)
            color = 0;
        project_vertex(&a, (float *)&node[4], m);
        a.flags = clip_flags(&a);
        for (j = 0; j < node[7]; j++) {
            int *child = NCHILD(node, j);
            project_vertex(&b, (float *)&child[4], m);
            b.flags = clip_flags(&b);
            if ((a.flags & b.flags) != 0)
                continue;
            if (rframe_alloc_node(&q, RP_NODE(0xc0)) == 0)
                continue;
            v0 = (LVert *)((char *)q + RP_BODY(0x40));
            v1 = (LVert *)((char *)q + RP_BODY(0x60));
            v2 = (LVert *)((char *)q + RP_BODY(0x80));
            v3 = (LVert *)((char *)q + RP_BODY(0xa0));
            *(short *)((char *)q + 4) = 0;
            ((RPoly *)q)->next = 0;
            *(short *)((char *)q + 6) = 9;
            ((RPoly *)q)->mat = 0;
            ((RPoly *)q)->verts[0] = v0;
            ((RPoly *)q)->verts[1] = v1;
            ((RPoly *)q)->verts[2] = v2;
            ((RPoly *)q)->verts[3] = v3;
            memcpy(v1, &a, 0x20);
            memcpy(v0, v1, 0x20);
            memcpy(v3, &b, 0x20);
            memcpy(v2, v3, 0x20);
            v0->color = color;
            v1->color = color;
            v2->color = color;
            v3->color = color;
            v1->sx = v1->sx + 1.0f;
            v1->sy = v1->sy + 1.0f;
            v2->sx = v2->sx + 1.0f;
            v2->sy = v2->sy + 1.0f;
            v1->flags = clip_flags(v1);
            v2->flags = clip_flags(v2);
        }
    }
    return NODE_COUNT - 1;
}
