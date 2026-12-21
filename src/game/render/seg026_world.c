/* seg026: world_* module: track sector table, per-view detail level, chunk quad -> render polygon builders. */
#include "nfs4.h"
#include <math.h>
#include <stdio.h>

/* ---- layout notes ------------------------------------------------------------------------
   Track sector table: 0x5e8-byte records starting at 0x5e05b4 (index = sector number):
     +0x000 int   quad count of each chunk slot (slots 0..10, 4 bytes each)
     +0x02c ptr   quad list of each slot (11 pointers to 13-byte QuadDef records)
     +0x05c int   vertex count of the chunk, indexed by the detail table 0x5aef48 {first, quad slot}[3]
     +0x070 ptr   source vertices (x,y,z floats)        +0x074 ptr  per-vertex attribute (copied to +0x10)
     +0x078 float center x,y,z                           +0x084 float 4 box corners (x,y,z) for the visibility test
     +0x0b4 short[300][2] neighbour list {sector or -1, detail override or -1}
     +0x564 4 object lists {count, 13-int entries*}  (drawn by world_draw_anim_objects)
     +0x5ac ptr   per-sector object table, 0x14-byte entries (+0xe ushort anim slot id, +0x13 flags)
     +0x5b8 int   sound flag, +0x5bc ptr sound object list    +0x5c0 int glow count, +0x5c4 ptr glow list (16-byte entries)
   View records: 0x50-byte WorldView at 0x655a54 (count 0x655a50), current view pointer at 0x655b94.
   Render arena (bump allocator, 32-byte aligned): base 0x828fd0, limit 0x828fd4, current 0x828fd8.
   Animation slots: 0x200 x 3 bytes at 0x64f3c8 {instance (0xff free, 0xfe finished), angle, extra}. */
typedef struct WorldView {
    int   id;          /* 0x00 view id (-1 = unused) */
    int   sector;      /* 0x04 camera sector index (chunk * 8 + slot) */
    int   f08;         /* 0x08 */
    int   prev_chunk;  /* 0x0c */
    int   chunk;       /* 0x10 sector >> 3 */
    int   last_a;      /* 0x14 */
    int   last_b;      /* 0x18 */
    int   near_i;      /* 0x1c 16.16 */
    int   far_i;       /* 0x20 16.16 */
    int   draw_i;      /* 0x24 16.16 */
    float near_f;      /* 0x28 */
    float far_f;       /* 0x2c: z cutoff used by the quad builders */
    float draw_f;      /* 0x30 */
    int   d1_i;        /* 0x34 16.16 */
    int   d0_i;        /* 0x38 16.16 */
    float d1_f;        /* 0x3c detail threshold 1 */
    float d0_f;        /* 0x40 detail threshold 0 */
    int   f44;         /* 0x44 */
    int   f48;         /* 0x48 */
    int   f4c;         /* 0x4c */
} WorldView;


/* 16.16 fixed point multiply with rounding (imul / shr 16 / adc) */
static int fixmul_r(int a, int b)
{
    return (int)(((__int64)a * b + 0x8000) >> 16);
}

/* ---- render arena (bump allocator) ---- */

/* screen-space vertex (0x20 bytes, array indexed by the quad vertex numbers) */
typedef struct SVert {
    float x, y, z;
    int   f0c;
    unsigned char col[4];   /* 0x10 */
    unsigned char out;      /* 0x14 outcode (0x10 = behind camera) */
    unsigned char out_pad[3];
    int   f18, f1c;
} SVert;

/* intermediate vertex (0x1c bytes) of the chunk vertex table used by quads_a / max_quad_vertex_colors: the projected
   record of seg025 (ProjRec). Its pointer +8 is read through QV_SV (PSLOT of ProjRec): the records lie in the data
   block (g_proj_buf, step 0x1c, the pointer in the mirror) or in the render arena (world_build_car_polys, step
   QV_SIZE = PSIZE(ProjVtx), the pointer in the block of the type); spec R09b T06 */
typedef struct QVert {
    float u;           /* 0x00 */
    short sa;          /* 0x04 */
    short sb;          /* 0x06 */
    DFIELD(SVert *, sv); /* 0x08 (read through QV_SV) */
    float v, w;        /* 0x0c, 0x10 */
    unsigned char c1[4]; /* 0x14 */
    unsigned char c2[4]; /* 0x18 */
} QVert;
#define QV_SV(q)       (*(SVert **)PSLOT(ProjVtx, q, 0x8))
#define QV_SIZE        PSIZE(ProjVtx)

#pragma pack(push, 1)
typedef struct QuadDef {   /* 13 bytes */
    unsigned short idx[4];  /* 0x00 vertex numbers (v0, v1, v3, v2 order, see builders) */
    unsigned short tex;     /* 0x08 texture table slot */
    unsigned short uvsel;   /* 0x0a low: uv table select (&0x1fc); high byte = flags 0x80 no-cull, 0x40, 0x20 */
    unsigned char anim;     /* 0x0c texture animation: (n>>3) frames/rate, (n&7) count */
} QuadDef;
#pragma pack(pop)

typedef struct TexEnt {    /* 12 bytes */
    int a, b;
    unsigned char flags;   /* 0x08: 1 animated?, 2, 4, 0x40 (alpha/sorted) */
    unsigned char pad[3];
} TexEnt;

/* The render records built here (PolyRec, QuadRec) are RPoly nodes of the render arena (option B of spec R09b T06,
   as seg059 reads them): on x86-64 with the layout the header keeps its i686 place with a 4-byte marker for each
   pointer, the header pointers live in the block of RPoly right after the header (the members of the P64L branch,
   at P64_RPoly_<off>; the arena is not in the data block, so the members are the places PSLOT(RPoly, ...) gives),
   and the body (+0x20 on) moves past the block by RP_SHIFT. A record keeps the 32-byte step of the arena: RP_SIZE(n)
   is the size of a record of i686 size n (0x40 -> 0x80, 0xc0 -> 0x100 on x86-64). */
#define RP_SHIFT       (PSIZE(RPoly) - 0x20)
#define RP_SIZE(n)     (((n) + RP_SHIFT + 0x1f) & ~0x1f)
/* the place of the link to new records after the list's last record `t` (its next) or, when the list was empty, the
   head variable `h` (a plain RPoly *): on i686 a record and its next have the same address, and the original stored
   both through *t */
#define RP_LINKP(t, h) ((void **)(t) == (void **)(h) ? (void **)(t) : (void **)PSLOT(RPoly, t, 0x0))

typedef struct PolyRec {   /* 0x40 bytes render polygon (x86-64: RP_SIZE(0x40)) */
    unsigned int _p32_next; /* 0x00 */
    short type;            /* 0x04 */
    unsigned short flags;  /* 0x06 */
    unsigned int _p32_v[4]; /* 0x08 */
    unsigned int _p32_tex; /* 0x18 */
    float depth;           /* 0x1c */
    struct PolyRec *next;  /* the block of RPoly: the pointer of 0x00 */
    SVert *v[4];           /* the pointers of 0x08 */
    TexEnt *tex;           /* the pointer of 0x18 */
    float uv[8];           /* 0x20 + RP_SHIFT */
    unsigned char _p64_end[0x10];
} PolyRec;
_Static_assert(__builtin_offsetof(PolyRec, next) == P64_RPoly_0x0 && __builtin_offsetof(PolyRec, v) == P64_RPoly_0x8 &&
               __builtin_offsetof(PolyRec, tex) == P64_RPoly_0x18 && __builtin_offsetof(PolyRec, uv) == 0x20 + RP_SHIFT &&
               sizeof(PolyRec) == RP_SIZE(0x40), "PolyRec: the RPoly layout of x86-64");

#define SECTOR(s)       (&g_sector_base + (s) * 0x5e8)

/* pointer slots of the data block (spec R09a, symbols/ptr64): the render arena's cursor and base are ints there */
#define ARENA_CUR       (*(char **)&g_arena_cursor)
#define ARENA_BASE      (*(char **)&g_node_base)
/* bumps the arena cursor by n bytes, 32-byte aligned */
#define ARENA_BUMP(n)   (ARENA_CUR = (char *)(((uintptr_t)ARENA_CUR + (n) + 0x1f) & ~(uintptr_t)0x1f))
#define ARENA_OVER()    (g_node_limit < (int)(ARENA_CUR - ARENA_BASE))

/* returns 0 for view type 1 or beyond the far threshold, 1 beyond the near threshold, else 2 */
/* 0x433890 */
int world_pick_detail_level(int *view, float dist_sq)
{
    if (*view == 1)
        return 0;
    if ((*(WorldView * *)&DAT_00655b94)->d0_f * (*(WorldView * *)&DAT_00655b94)->d0_f < dist_sq)
        return 0;
    if ((*(WorldView * *)&DAT_00655b94)->d1_f * (*(WorldView * *)&DAT_00655b94)->d1_f < dist_sq)
        return 1;
    return 2;
}

/* applies the detail level, selects the view slot and records the camera's sector */
/* 0x4338f0 */
void world_select_view_sector(void *view, int slot)
{
    int sec;

    world_apply_detail_level();
    world_select_view_slot(slot);
    sec = camera_get_sector_index(*(int *)((char *)view + 4));
    (*(WorldView * *)&DAT_00655b94)->sector = sec;
    if ((sec >> 3) != (*(WorldView * *)&DAT_00655b94)->prev_chunk) {
        int t;
        (*(WorldView * *)&DAT_00655b94)->prev_chunk = sec >> 3;
        t = (*(WorldView * *)&DAT_00655b94)->last_a;
        (*(WorldView * *)&DAT_00655b94)->last_a = -1;
        (*(WorldView * *)&DAT_00655b94)->last_b = t;
    }
    (*(WorldView * *)&DAT_00655b94)->chunk = (*(WorldView * *)&DAT_00655b94)->sector >> 3;
}

/* raises the vertex colour (bytes 0x10..0x12 of the screen vertex) to the max of the quad vertex colours */
static void qv_max_col(QVert *q, int second)
{
    unsigned char *c = second ? q->c2 : q->c1;
    unsigned char b;

    b = QV_SV(q)->col[2];
    if (b < c[2])
        b = c[2];
    QV_SV(q)->col[2] = b;
    b = QV_SV(q)->col[1];
    if (b < c[1])
        b = c[1];
    QV_SV(q)->col[1] = b;
    b = QV_SV(q)->col[0];
    if (b < c[0])
        b = c[0];
    QV_SV(q)->col[0] = b;
}

/* for every visible quad of a chunk slot, max-merges the per-vertex colours into the screen vertices */
/* 0x433950 */
void world_max_quad_vertex_colors(int sector, int slot, char *verts)
{
    char *sec = SECTOR(sector);
    QuadDef *qd = (*(QuadDef **)PSLOT_DATA((unsigned int *)(sec + 0x2c) + (slot)));
    int count = ((int *)sec)[slot];
    int i;

    for (i = 0; i < count; i++) {
        QVert *a = (QVert *)(verts + qd->idx[0] * QV_SIZE);
        QVert *b = (QVert *)(verts + qd->idx[1] * QV_SIZE);
        QVert *c = (QVert *)(verts + qd->idx[2] * QV_SIZE);
        QVert *d = (QVert *)(verts + qd->idx[3] * QV_SIZE);
        SVert *sa = QV_SV(a);

        if (sa->z <= (*(WorldView * *)&DAT_00655b94)->far_f &&
            (sa->out & QV_SV(b)->out & QV_SV(c)->out & QV_SV(d)->out) == 0) {
            if (a->sa == 0) qv_max_col(a, 0);
            if (b->sa == 0) qv_max_col(b, 0);
            if (c->sa == 0) qv_max_col(c, 0);
            if (d->sa == 0) qv_max_col(d, 0);
            if (a->sb == 0) qv_max_col(a, 1);
            if (b->sb == 0) qv_max_col(b, 1);
            if (c->sb == 0) qv_max_col(c, 1);
            if (d->sb == 0) qv_max_col(d, 1);
        }
        qd = (QuadDef *)((char *)qd + 0xd);
    }
}

/* 0xc0-byte record built by world_build_chunk_quads_a: header + four 0x20-byte transformed vertices */
typedef struct QBlk {
    float x, y, z;
    float u;
    int   col;
    int   out;
    float v, w;
} QBlk;

/* an RPoly of the arena, like PolyRec (x86-64: RP_SIZE(0xc0)); the texture +0x18 is written through PSLOT */
typedef struct QuadRec {
    unsigned int _p32_next; /* 0x00 */
    short type;             /* 0x04 */
    unsigned short flags;   /* 0x06 */
    unsigned int _p32_b[4]; /* 0x08 */
    unsigned int _p32_tex;  /* 0x18 */
    int   pad1c;            /* 0x1c */
    struct QuadRec *next;   /* the block of RPoly: the pointer of 0x00 */
    QBlk *b[4];             /* the pointers of 0x08 */
    void *tex;              /* the pointer of 0x18 */
    int   pad20[8];         /* 0x20 + RP_SHIFT */
    QBlk  blk[4];           /* 0x40 + RP_SHIFT */
    unsigned char _p64_end[0x10];
} QuadRec;
_Static_assert(__builtin_offsetof(QuadRec, next) == P64_RPoly_0x0 && __builtin_offsetof(QuadRec, b) == P64_RPoly_0x8 &&
               __builtin_offsetof(QuadRec, tex) == P64_RPoly_0x18 && __builtin_offsetof(QuadRec, blk) == 0x40 + RP_SHIFT &&
               sizeof(QuadRec) == RP_SIZE(0xc0), "QuadRec: the RPoly layout of x86-64");


/* backface test used by the builders: true when the quad faces the camera (or is two-sided) */
#define QUAD_CROSS1(a, b, c) \
    (((c)->x - (b)->x) * ((a)->y - (b)->y) < ((a)->x - (b)->x) * ((c)->y - (b)->y))
#define QUAD_CROSS2(a, c, d) \
    (((d)->x - (c)->x) * ((a)->y - (c)->y) < ((a)->x - (c)->x) * ((d)->y - (c)->y))

/* fills the QBlk of one quad vertex from the chunk vertex and its screen vertex */
static void qblk_fill(QBlk *b, QVert *q)
{
    b->u = q->u;
    b->v = q->v;
    b->w = q->w;
    b->x = QV_SV(q)->x;
    b->y = QV_SV(q)->y;
    b->z = QV_SV(q)->z;
    *(int *)&b->out = *(int *)&QV_SV(q)->out;
}

/* builds 0xc0-byte quad records (copied vertices) for one chunk slot; returns the record count.
   Appends them to the render list: *tailp = last record, *headp set when the list was empty. */
/* 0x433ea0 */
int world_build_chunk_quads_a(int *view, int sector, int slot, char *verts, RPoly **tailp, RPoly **headp)
{
    int built = 0;
    char *sec = SECTOR(sector);
    int count = ((int *)sec)[slot];
    QuadDef *qd = (*(QuadDef **)PSLOT_DATA((unsigned int *)(sec + 0x2c) + (slot)));
    int copy_mode;
    QuadRec *rec;
    char *oldcur;
    void **tail;
    int i;

    copy_mode = (DAT_007c3d4c == 1 && g_render_mode != 0) ? 1 : 0;
    rec = (QuadRec *)ARENA_CUR;
    if ((int)(ARENA_CUR + count * RP_SIZE(0xc0) - ARENA_BASE) <= g_node_limit) {
        for (i = 0; i < count; i++) {
            QVert *v1 = (QVert *)(verts + qd->idx[1] * QV_SIZE);
            QVert *v0 = (QVert *)(verts + qd->idx[0] * QV_SIZE);
            QVert *v3 = (QVert *)(verts + qd->idx[3] * QV_SIZE);
            QVert *v2 = (QVert *)(verts + qd->idx[2] * QV_SIZE);
            SVert *s1 = QV_SV(v1);

            if (s1->z <= (*(WorldView * *)&DAT_00655b94)->far_f) {
                SVert *s0 = QV_SV(v0);
                SVert *s3 = QV_SV(v3);
                if ((QV_SV(v2)->out & s3->out & s1->out & s0->out) == 0) {
                    if ((v2->sa & v1->sa & v0->sa & v3->sa) == 0 &&
                        ((v2->sa | v1->sa | v0->sa | v3->sa) & 0x20) == 0 &&
                        ((((unsigned char *)qd)[0xb] & 0x80) != 0 ||
                         ((s0->out | s1->out | s3->out | QV_SV(v2)->out) & 0x10) != 0 ||
                         QUAD_CROSS1(s1, s0, s3) == g_backface ||
                         QUAD_CROSS2(s1, s3, QV_SV(v2)) == g_backface)) {
                        if (((((TexEnt *)&g_tex_table))[qd->tex].flags & 4) == 0 && *view != 1 && copy_mode) {
                            rec->next = rec + 1;
                            rec->type = 0;
                            *(void **)PSLOT(RPoly, rec, 0x18) = *(void **)PSLOT_DATA(NFS4_BLK(g_quad_tex));
                            rec->flags = 0xa3;
                            rec->b[0] = &rec->blk[0];
                            rec->b[1] = &rec->blk[1];
                            rec->b[2] = &rec->blk[2];
                            rec->b[3] = &rec->blk[3];
                            qblk_fill(&rec->blk[0], v1);
                            qblk_fill(&rec->blk[1], v0);
                            qblk_fill(&rec->blk[2], v3);
                            qblk_fill(&rec->blk[3], v2);
                            rec->blk[0].col = *(int *)v1->c1;
                            rec->blk[1].col = *(int *)v0->c1;
                            rec->blk[2].col = *(int *)v3->c1;
                            rec->blk[3].col = *(int *)v2->c1;
                            built++;
                            rec++;
                        } else {
                            if (v1->sa == 0) qv_max_col(v1, 0);
                            if (v0->sa == 0) qv_max_col(v0, 0);
                            if (v3->sa == 0) qv_max_col(v3, 0);
                            if (v2->sa == 0) qv_max_col(v2, 0);
                        }
                    }
                }
            }
            qd = (QuadDef *)((char *)qd + 0xd);
        }
    }
    oldcur = ARENA_CUR;
    tail = (void **)*tailp;
    if (built != 0) {
        ARENA_BUMP(built * RP_SIZE(0xc0));
        if (ARENA_OVER())
            fatal_error(&DAT_0059286d);
        if (tail == 0)
            tail = (void **)headp;
        *RP_LINKP(tail, headp) = oldcur;
        tail = (void **)(ARENA_CUR - RP_SIZE(0xc0));     /* the last record (its next field) */
    }
    *tailp = (RPoly *)tail;
    return built;
}


/* like quads_a for the 0x20-byte vertex table: builds 0x40-byte polygon records (vertex pointers into
   the table) for one chunk slot; `flags` is OR-ed into every polygon; returns the record count */
/* 0x434690 */
int world_build_chunk_quads_b(int sector, int slot, char *verts, RPoly **tailp, RPoly **headp, unsigned short flags)
{
    int built = 0;
    char *sec = SECTOR(sector);
    QuadDef *qd = (*(QuadDef **)PSLOT_DATA((unsigned int *)(sec + 0x2c) + (slot)));
    int count = ((int *)sec)[slot];
    int fx;
    PolyRec *rec;
    char *oldcur;
    void **tail;
    int i;

    fx = (((*(unsigned int *)&g_render_flags) & 1) == 0 || DAT_007c3d58 == 0) ? 0 : 1;
    rec = (PolyRec *)ARENA_CUR;
    for (i = 0; oldcur = ARENA_CUR, i < count; i++) {
        SVert *a, *b, *c, *d;

        rec->v[0] = (SVert *)(verts + qd->idx[1] * 0x20);
        a = rec->v[0];
        rec->v[1] = (SVert *)(verts + qd->idx[0] * 0x20);
        b = rec->v[1];
        rec->v[3] = (SVert *)(verts + qd->idx[2] * 0x20);
        d = rec->v[3];
        rec->v[2] = (SVert *)(verts + qd->idx[3] * 0x20);
        c = rec->v[2];
        if (a->z <= (*(WorldView * *)&DAT_00655b94)->far_f) {
            if ((a->out & b->out & c->out & d->out) == 0 &&
                ((((unsigned char *)qd)[0xb] & 0x80) != 0 ||
                 ((b->out | a->out | c->out | d->out) & 0x10) != 0 ||
                 QUAD_CROSS1(a, b, c) == g_backface ||
                 QUAD_CROSS2(a, c, d) == g_backface)) {
                unsigned int uvidx;
                float *tab;

                rec->next = rec + 1;
                rec->tex = (((TexEnt *)&g_tex_table)) + qd->tex;
                uvidx = qd->uvsel & 0x1fc;
                tab = (float *)(g_uv_table + uvidx * 8);
                rec->uv[0] = tab[0];
                rec->uv[1] = tab[1];
                rec->uv[2] = tab[2];
                rec->uv[3] = tab[3];
                rec->uv[4] = tab[4];
                rec->uv[5] = tab[5];
                rec->uv[6] = tab[6];
                rec->uv[7] = tab[7];
                rec->flags = 4;
                if ((int)uvidx >= 0x40)
                    rec->flags |= 0x40;
                if ((((unsigned char *)qd)[0xb] & 0x40) != 0)
                    rec->flags |= 8;
                rec->flags |= flags;
                rec->type = 0;
                if (fx && (a->z + b->z + c->z + d->z) * DAT_0059288d < DAT_00592895)
                    rec->flags |= 0x10;
                if (qd->anim != 0) {
                    if ((((unsigned char *)qd)[0xb] & 0x20) == 0) {
                        /* animated texture: pick frame from the global counter */
                        rec->tex = (((TexEnt *)&g_tex_table)) + (g_frame_tick / (qd->anim >> 3)) % (qd->anim & 7) + qd->tex;
                    } else {
                        /* scrolling texture */
                        CC_F32 float fifteen = 15.0f;
                        float sc = (float)(g_frame_tick & 0x3ff) * DAT_0059289d;
                        CC_F32 float off = sc * fifteen;
                        rec->uv[1] = rec->uv[1] + off;
                        rec->uv[3] = rec->uv[3] + off;
                        rec->uv[5] = rec->uv[5] + off;
                        rec->uv[7] = rec->uv[7] + off;
                        rec->flags |= 0x40;
                    }
                }
                if ((rec->tex->flags & 0x40) != 0) {
                    rec->depth = (float)((a->z + b->z + c->z + d->z) * DAT_0059288d);
                    if ((rec->tex->flags & 2) != 0) {
                        *(int *)&a->col = 0x7f7f7f7f;
                        *(int *)&b->col = 0x7f7f7f7f;
                        *(int *)&c->col = 0x7f7f7f7f;
                        *(int *)&d->col = 0x7f7f7f7f;
                        rec->flags |= 0x81;
                    }
                }
                built++;
                rec++;
            }
        }
        qd = (QuadDef *)((char *)qd + 0xd);
    }
    tail = (void **)*tailp;
    if (built != 0) {
        ARENA_BUMP(built * RP_SIZE(0x40));
        if (ARENA_OVER())
            fatal_error(&DAT_0059286d);
        if (tail == 0)
            tail = (void **)headp;
        *RP_LINKP(tail, headp) = oldcur;
        tail = (void **)(ARENA_CUR - RP_SIZE(0x40));     /* the last record (its next field) */
    }
    *tailp = (RPoly *)tail;
    return built;
}

/* builds `count` 0x40-byte polygon records from the quad list `qd` (0x20-byte vertex table `verts`)
   into `out`; culls back faces / off-screen quads; returns the number of records written */
/* 0x434c20 */
int world_build_poly_records(int count, void *quads, void *out_, char *verts)
{
    QuadDef *qd = quads;
    PolyRec *out = out_;
    int built = 0;
    int fx;
    int i;

    fx = (((*(unsigned int *)&g_render_flags) & 1) == 0 || DAT_007c3d58 == 0) ? 0 : 1;
    for (i = 0; i < count; i++) {
        SVert *a = (SVert *)(verts + qd->idx[1] * 0x20);
        SVert *b = (SVert *)(verts + qd->idx[0] * 0x20);
        SVert *c = (SVert *)(verts + qd->idx[3] * 0x20);
        SVert *d = (SVert *)(verts + qd->idx[2] * 0x20);

        if ((a->out & b->out & c->out & d->out) == 0 &&
            ((((unsigned char *)qd)[0xb] & 0x80) != 0 ||
             ((c->out | b->out | a->out | d->out) & 0x10) != 0 ||
             QUAD_CROSS1(a, b, c) == g_backface ||
             QUAD_CROSS2(a, c, d) == g_backface)) {
            unsigned int uvidx;
            float *tab;

            out->v[0] = a;
            out->v[1] = b;
            out->v[2] = c;
            out->v[3] = d;
            out->next = out + 1;
            out->tex = (((TexEnt *)&g_tex_table)) + qd->tex;
            out->type = 0;
            uvidx = qd->uvsel & 0x1fc;
            tab = (float *)(g_uv_table + uvidx * 8);
            out->uv[0] = tab[0];
            out->uv[1] = tab[1];
            out->uv[2] = tab[2];
            out->uv[3] = tab[3];
            out->uv[4] = tab[4];
            out->uv[5] = tab[5];
            out->uv[6] = tab[6];
            out->uv[7] = tab[7];
            out->flags = 4;
            if ((int)uvidx >= 0x40)
                out->flags |= 0x40;
            if ((((unsigned char *)qd)[0xb] & 0x40) != 0)
                out->flags |= 8;
            if (fx && (a->z + b->z + c->z + d->z) * DAT_005928a5 < DAT_005928ad)
                out->flags |= 0x10;
            if (qd->anim != 0) {
                if ((((unsigned char *)qd)[0xb] & 0x20) == 0) {
                    out->tex = (((TexEnt *)&g_tex_table)) + (g_frame_tick / (qd->anim >> 3)) % (qd->anim & 7) + qd->tex;
                } else {
                    float fr = (float)(qd->anim >> 3);
                    float sc = (float)(g_frame_tick & 0xff) * DAT_005928b5;
                    CC_F32 float off = sc * fr;
                    out->uv[1] = out->uv[1] + off;
                    out->uv[3] = out->uv[3] + off;
                    out->uv[5] = out->uv[5] + off;
                    out->uv[7] = out->uv[7] + off;
                    out->flags |= 0x40;
                }
            }
            if ((out->tex->flags & 0x40) != 0) {
                out->depth = (float)((a->z + b->z + c->z + d->z) * DAT_005928a5);
                if ((out->tex->flags & 2) != 0) {
                    *(int *)&a->col = 0x7f7f7f7f;
                    *(int *)&b->col = 0x7f7f7f7f;
                    *(int *)&c->col = 0x7f7f7f7f;
                    *(int *)&d->col = 0x7f7f7f7f;
                    out->flags |= 0x81;
                }
            }
            built++;
            out++;
        }
        qd = (QuadDef *)((char *)qd + 0xd);
    }
    return built;
}


/* draws one view: selects the camera sector, renders the visible sectors into six polygon lists,
   sorts/classifies them and queues the overlay lists and special glows */
/* 0x435080 */
void world_draw_view(int *view)
{
    RList lists[6];

    if (*view == 0)
        world_select_view_sector(view, view[1]);
    else if (*view == 1)
        world_select_view_sector(view, 1);
    world_render_visible_sectors(view, (short *)(SECTOR((*(WorldView * *)&DAT_00655b94)->chunk) + 0xb4), lists);
    zsort_classify_polys(lists[0].head, g_prim_zref0);
    zsort_classify_polys(lists[1].head, g_prim_zref1);
    zsort_classify_polys(lists[3].head, g_prim_zref3);
    zsort_classify_polys(lists[2].head, g_prim_zref2);
    zsort_append_overlay_list(lists[5], g_overlay_zref);
    zsort_append_overlay_list(lists[4], g_overlay_zref);
    trkfx_queue_special_glow(view);
}

/* for the 300 neighbour sectors of the camera sector plays the object sounds; if none played,
   stops the player's ambient voice slot (0x12 / 0x20) */
/* 0x435180 */
void world_update_sector_sounds(int *view)
{
    short *list;
    int played;
    int i;

    if (*view != 0)
        return;
    world_select_view_sector(view, view[1]);
    list = (short *)(SECTOR((*(WorldView * *)&DAT_00655b94)->chunk) + 0xb4);
    played = 0;
    for (i = 0; i < 300; i++) {
        int s = list[i * 2];
        if (list[i * 2] != -1 && s != -1 && *(int *)(((char *)&DAT_005e0b6c) + s * 0x5e8) != 0)
            played |= world_play_object_sound(view, *(int **)PSLOT_DATA(((char *)NFS4_BLK(DAT_005e0b70)) + s * 0x5e8), played);
    }
    if (played == 0)
        racesnd_stop_voice_slot(view[1] == 0 ? 0x12 : 0x20);
}

/* projects one sector-box corner: out-code byte (bit0 left, 1 right, 2 bottom, 3 top... 0x10 behind) */
static int vis_corner_code(float *p)
{
    CC_F32 float zinv, sx, sy;
    int code = 0;
    int zb, xb, yb;

    if ((*(unsigned int *)&p[2] & 0x7fffffff) == 0)
        *(unsigned int *)&p[2] = 0x37800080;
    zinv = 1.0f / p[2];
    sx = g_lens_x * zinv * p[0] + g_proj_ox;
    sy = g_lens_y * zinv * p[1] + g_proj_oy;
    zb = *(int *)&zinv;
    yb = *(int *)&sy;
    xb = *(int *)&sx;
    if ((zb & 0x80000000) != 0 || zb >= g_clip_zmax)
        return 0x10;
    if ((yb & 0x80000000) == 0 && yb >= g_oc_ymin) {
        if (yb > g_oc_ymax)
            code = 4;
    } else {
        code = 8;
    }
    if ((xb & 0x80000000) == 0 && xb >= g_oc_xmin) {
        if (xb > g_oc_xmax)
            code |= 2;
    } else {
        code |= 1;
    }
    return code;
}

/* transforms v by the 3x3 matrix m (row vector * matrix) and adds t: out = v*m + t, via a float temp */
#define XFORM_ADD(out, v, m, t) do { \
        float tmp_[3]; \
        tmp_[0] = (v)[0] * (m)[0] + (v)[1] * (m)[3] + (v)[2] * (m)[6]; \
        tmp_[1] = (v)[0] * (m)[1] + (v)[1] * (m)[4] + (v)[2] * (m)[7]; \
        tmp_[2] = (v)[0] * (m)[2] + (v)[1] * (m)[5] + (v)[2] * (m)[8]; \
        (out)[0] = tmp_[0] + (t)[0]; \
        (out)[1] = tmp_[1] + (t)[1]; \
        (out)[2] = tmp_[2] + (t)[2]; \
    } while (0)

/* tests whether the sector box `box` (4 corners x,y,z) can be seen from the camera `view`
   (mat/trans = camera rotation and translation). Returns 0 when visible, else the AND of the
   corners' out-codes. */
/* 0x435280 */
int world_test_sector_visibility(int *view, float *box, float *mat, float *trans)
{
    CC_F32 float zoom;
    float c[4][3];
    float *vf = (float *)view;
    int code;

    if (!((vf[2] - box[6]) * (box[5] - box[8]) < (box[3] - box[6]) * (vf[4] - box[8])) &&
        !((box[0] - box[3]) * (vf[4] - box[5]) > (vf[2] - box[3]) * (box[2] - box[5])) &&
        !((vf[2] - box[9]) * (box[8] - box[11]) < (box[6] - box[9]) * (vf[4] - box[11])) &&
        ((vf[2] - box[0]) * (box[11] - box[2]) >= (box[9] - box[0]) * (vf[4] - box[2])))
        return 0;
    zoom = camera_get_zoom_scale(view);
    if (1.0f < zoom)
        zoom = 1.0f;
    XFORM_ADD(c[0], box, mat, trans);
    if (!(fabs(c[0][0]) * zoom >= c[0][2]))
        return 0;
    if (!(fabs(c[0][1]) * zoom >= c[0][2]))
        return 0;
    XFORM_ADD(c[1], (box + 3), mat, trans);
    if (!(fabs(c[1][0]) * zoom >= c[1][2]))
        return 0;
    if (!(fabs(c[1][1]) * zoom >= c[1][2]))
        return 0;
    XFORM_ADD(c[2], (box + 6), mat, trans);
    if (!(fabs(c[2][0]) * zoom >= c[2][2]))
        return 0;
    if (!(fabs(c[2][1]) * zoom >= c[2][2]))
        return 0;
    XFORM_ADD(c[3], (box + 9), mat, trans);
    if (!(fabs(c[3][0]) * zoom >= c[3][2]))
        return 0;
    if (!(fabs(c[3][1]) * zoom >= c[3][2]))
        return 0;
    code = vis_corner_code(c[0]);
    code &= vis_corner_code(c[1]);
    code &= vis_corner_code(c[2]);
    code &= vis_corner_code(c[3]);
    return code;
}

/* moves the six per-layer polygon chains (heads/tails) into `out`, sorts them with the zsort passes
   and submits the merged list; clears heads/tails and out */
/* 0x435a30 */
void world_flush_draw_lists(int *view, RPoly **tails, RPoly **heads, RList *out)
{
    RList merged;
    int i;

    merged = g_empty_list;
    for (i = 0; i < 6; i++) {
        if (heads[i] == 0) {
            out[i] = g_empty_list;
        } else {
            out[i].head = heads[i];
            tails[i]->next = 0;
            out[i].tail = tails[i];
        }
        heads[i] = 0;
        tails[i] = 0;
    }
    zsort_classify_polys(out[0].head, g_prim_zref0);
    zsort_classify_polys(out[1].head, g_prim_zref1);
    zsort_classify_polys(out[3].head, g_prim_zref3);
    zsort_classify_polys(out[2].head, g_prim_zref2);
    zsort_append_overlay_list(out[5], g_overlay_zref);
    zsort_append_overlay_list(out[4], g_overlay_zref);
    merged = zsort_collect_layer_lists(0);
    zsort_clear_layers(0);
    out[0] = g_empty_list;
    out[1] = g_empty_list;
    out[3] = g_empty_list;
    out[2] = g_empty_list;
    out[4] = g_empty_list;
    out[5] = g_empty_list;
    rframe_submit_list_or_alt(view, (int *)&merged, 0.0f);
}


/* is the car/object sector within 2 sectors of `sector` or adjacent (so that it must be drawn)? */
static int sector_near(int other, int sector)
{
    int d = other - sector;

    if (d < 1)
        d = -d;
    if (d < 3 || g_max_sector - 2 < d)
        return 1;
    return bworldsm_sectors_adjacent(other, sector) != 0;
}

/* builds the screen vertices of the cars and moving objects near `sector` (aux models and signals)
   and max-merges their vertex colours; src = model vertices, mat/pos = optional transform */
/* 0x435bd0 */
void world_build_object_polys(int sector, int count, float *mat, float *pos, float *src, char *ptr, void *view)
{
    float ident[9];
    float defpos[3];
    int i, j;

    memcpy(ident, &DAT_005b0370, sizeof(ident));
    memcpy(defpos, &DAT_0065a9c0, sizeof(defpos));
    if (count > 499)
        count = 499;
    if (mat == 0)
        mat = ident;
    if (pos == 0)
        pos = defpos;
    for (i = 0; i < g_all_car_count; i++) {
        char *car = (((char * *)&g_car_ptrs_all))[i];

        if (*(int *)(car + 0x90c) != 0 && (*(unsigned char *)(car + 0x1f8) & 0x40) == 0 && car[4] != 0 &&
            sector_near(*(int *)(car + 0xfc), sector)) {
            float cx = *(float *)(car + 8);
            float cy = *(float *)(car + 0xc);
            float cz = *(float *)(car + 0x10);
            CC_F32 float d2;

            (void)cy;
            d2 = (cz - pos[2]) * (cz - pos[2]) + (cx - pos[0]) * (cx - pos[0]);
            if (*(int *)&d2 <= 0x46afc800) {
                if ((*(unsigned char *)(car + 0x1f8) & 0x20) != 0 && *(int *)(car + 0x6ec) != 0 && *(char **)PSLOT(Car, car, 0x764) != 0) {
                    trkproj_set_depth_range(car + 0x6ec, 1.0f, view);
                    mat3_xform_vec3_array_add(count, src, mat, pos, (&g_xform_buf));
                    trkproj_transform_project_verts(car + 0x6ec, count, (&g_xform_buf), (unsigned int *)(((QVert *)&g_proj_buf)), ptr);
                    for (j = 0; j < count; j++) {
                        if ((((QVert *)&g_proj_buf))[j].sa == 0)
                            qv_max_col(&(((QVert *)&g_proj_buf))[j], 0);
                        if ((((QVert *)&g_proj_buf))[j].sb == 0)
                            qv_max_col(&(((QVert *)&g_proj_buf))[j], 1);
                    }
                }
                if (*(int *)(car + 0x5f4) != 0 && *(char **)PSLOT(Car, car, 0x66c) != 0) {
                    trkproj_set_depth_range(car + 0x5f4, 1.0f, view);
                    mat3_xform_vec3_array_add(count, src, mat, pos, (&g_xform_buf));
                    trkproj_transform_project_verts(car + 0x5f4, count, (&g_xform_buf), (unsigned int *)(((QVert *)&g_proj_buf)), ptr);
                    for (j = 0; j < count; j++) {
                        if ((((QVert *)&g_proj_buf))[j].sa == 0)
                            qv_max_col(&(((QVert *)&g_proj_buf))[j], 0);
                    }
                }
            }
        }
    }
    for (i = 0; i < g_copter_count; i++) {
        char *obj = (((char * *)&g_heli_cars))[i];

        if (*(char **)PSLOT_DATA(obj + 0x29c) != 0 && obj[4] != 0 && (*(unsigned char *)(obj + 0x1f0) & 1) != 0 &&
            sector_near(*(int *)(*(char **)PSLOT_DATA(obj + 0x29c) + 0xfc), sector)) {
            trkproj_set_depth_range(obj + 500, 1.0f, view);
            mat3_xform_vec3_array_add(count, src, mat, pos, (&g_xform_buf));
            trkproj_transform_project_verts(obj + 500, count, (&g_xform_buf), (unsigned int *)(((QVert *)&g_proj_buf)), ptr);
            for (j = 0; j < count; j++) {
                if ((((QVert *)&g_proj_buf))[j].sa == 0)
                    qv_max_col(&(((QVert *)&g_proj_buf))[j], 0);
            }
        }
    }
}


/* projects the cars (aux models, signals) and moving objects near `sector` into a fresh vertex block
   (count 0x1c-byte entries from the render arena) and builds their quads (list index 5);
   returns the number of quads built. tails/heads are the six polygon list chains. */
/* 0x436430 */
int world_build_car_polys(int *view, int count, int sector, char *ptr, RPoly **tails, RPoly **heads, char *srec, int slot)
{
    int total = 0;
    char *out;
    int n = 0;
    int i;

    out = ARENA_CUR;
    ARENA_BUMP(count * QV_SIZE);
    if (ARENA_OVER()) {
        fatal_error(&DAT_0059286d);
        return 0;
    }
    if (out == 0)
        return total;
    for (i = 0; i < g_all_car_count; i++) {
        char *car = (((char * *)&g_car_ptrs_all))[i];

        if (*(int *)(car + 0x90c) != 0 && (*(unsigned char *)(car + 0x1f8) & 0x40) == 0 && car[4] != 0 &&
            sector_near(*(int *)(car + 0xfc), sector)) {
            float cx = *(float *)(car + 8);
            float cz = *(float *)(car + 0x10);
            float *sp = (float *)(SECTOR(sector) + 0x78);
            CC_F32 float d2;

            d2 = (cz - sp[2]) * (cz - sp[2]) + (cx - sp[0]) * (cx - sp[0]);
            if (*(int *)&d2 > 0x46afc800)
                continue;
            if ((*(unsigned char *)(car + 0x1f8) & 0x20) != 0 && *(int *)(car + 0x6ec) != 0 && *(char **)PSLOT(Car, car, 0x764) != 0) {
                trkproj_set_depth_range(car + 0x6ec, 1.0f, view);
                trkproj_transform_project_verts(car + 0x6ec, count, *(float **)PSLOT_DATA(srec + 0x70), (unsigned int *)out, ptr);
                world_max_quad_vertex_colors(sector, slot, out);
                world_max_quad_vertex_colors(sector, slot + 1, out);
                world_max_quad_vertex_colors(sector, 7, out);
                world_max_quad_vertex_colors(sector, 8, out);
                world_max_quad_vertex_colors(sector, 9, out);
            }
            if (*(int *)(car + 0x5f4) != 0 && *(char **)PSLOT(Car, car, 0x66c) != 0) {
                float scale = 1.0f - ((float)n / (float)g_all_car_count) * DAT_005928b9;

                trkproj_set_depth_range(car + 0x5f4, scale, view);
                trkproj_transform_project_verts(car + 0x5f4, count, *(float **)PSLOT_DATA(srec + 0x70), (unsigned int *)out, ptr);
                total += world_build_chunk_quads_a(view, sector, slot, out, &tails[5], &heads[5]);
                total += world_build_chunk_quads_a(view, sector, slot + 1, out, &tails[5], &heads[5]);
                total += world_build_chunk_quads_a(view, sector, 7, out, &tails[5], &heads[5]);
                total += world_build_chunk_quads_a(view, sector, 8, out, &tails[5], &heads[5]);
                total += world_build_chunk_quads_a(view, sector, 9, out, &tails[5], &heads[5]);
                if (slot == 4)
                    total += world_build_chunk_quads_a(view, sector, 6, out, &tails[5], &heads[5]);
                n++;
            }
        }
    }
    for (i = 0; i < g_copter_count; i++) {
        char *obj = (((char * *)&g_heli_cars))[i];

        if (*(char **)PSLOT_DATA(obj + 0x29c) != 0 && obj[4] != 0 && (*(unsigned char *)(obj + 0x1f0) & 1) != 0 &&
            sector_near(*(int *)(*(char **)PSLOT_DATA(obj + 0x29c) + 0xfc), sector)) {
            trkproj_set_depth_range(obj + 500, 1.0f, view);
            trkproj_transform_project_verts(obj + 500, count, *(float **)PSLOT_DATA(srec + 0x70), (unsigned int *)out, ptr);
            total += world_build_chunk_quads_a(view, sector, slot, out, &tails[5], &heads[5]);
            total += world_build_chunk_quads_a(view, sector, slot + 1, out, &tails[5], &heads[5]);
            total += world_build_chunk_quads_a(view, sector, 7, out, &tails[5], &heads[5]);
            total += world_build_chunk_quads_a(view, sector, 8, out, &tails[5], &heads[5]);
            total += world_build_chunk_quads_a(view, sector, 9, out, &tails[5], &heads[5]);
            if (slot == 4)
                total += world_build_chunk_quads_a(view, sector, 6, out, &tails[5], &heads[5]);
        }
    }
    return total;
}


/* queues every glow sprite (x,y,z ints + index) of a sector */
/* 0x436980 */
void world_queue_sector_glows(void *view, int sector)
{
    int n = *(int *)(((char *)&DAT_005e0b74) + sector * 0x5e8);
    int *e = *(int **)PSLOT_DATA(((char *)NFS4_BLK(DAT_005e0b78)) + sector * 0x5e8);

    while (--n != -1) {
        glow_queue_sprite(view, *(Vec3i *)e, *(unsigned short *)((char *)e + 0xc));
        e += 4;
    }
}

/* reserves `bytes` (32-byte aligned) from the render arena; fatal error when the arena is exhausted */
#define ARENA_ALLOC(dst, bytes) do { \
        (dst) = (void *)ARENA_CUR; \
        ARENA_BUMP(bytes); \
        if (ARENA_OVER()) \
            fatal_error(&DAT_0059286d); \
    } while (0)

/* rel = P - camera position (float stores), then t = rel * camera matrix */
#define REL_XFORM(t, rel, P, vf, vm) do { \
        (rel)[0] = (P)[0] - (vf)[2]; \
        (rel)[1] = (P)[1] - (vf)[3]; \
        (rel)[2] = (P)[2] - (vf)[4]; \
        (t)[0] = (rel)[0] * (vm)[0] + (rel)[1] * (vm)[3] + (rel)[2] * (vm)[6]; \
        (t)[1] = (rel)[0] * (vm)[1] + (rel)[1] * (vm)[4] + (rel)[2] * (vm)[7]; \
        (t)[2] = (rel)[0] * (vm)[2] + (rel)[1] * (vm)[5] + (rel)[2] * (vm)[8]; \
    } while (0)

/* draws a list of `objlist` = {count, entries} track objects (13-int entries: type, anim slot index, ...):
   projects each object's vertices into a fresh 0x20-byte vertex block, builds its polygon records
   and appends them to the list (*tailp / *headp). `mode` selects the visibility rule of type-5
   objects. Returns the sum of the objects' polygon counts. */
/* 0x436a20 */
int world_draw_anim_objects(int *view, RPoly **tailp, RPoly **headp, int sector, int *objlist, int mode)
{
    float *vf = (float *)view;
    float *vm = vf + 0x11;
    int mirror;
    char *srec;
    int total = 0;
    void **tail;
    int count;
    int *a4;

    mirror = (g_opt_mir != 0 && *view != 1) ? 1 : 0;
    srec = &g_sector_base + sector * 0x5e8;
    tail = (void **)*tailp;
    count = objlist[0];
    a4 = *(int **)PSLOT_DATA(objlist + 1);       /* entries pointer (slot) */
    for (;;) {
        int *dst;
        int *cur;
        int n;
        /* the entry's pointer slots (+0x1c object/pose, +0x24 vertices, +0x28 attributes, +0x30 quads) are read
           through pointer types, in the side vector of the track blob (D36): *(T **)PSLOT_BUF(g_track_blob, a4 + k) */

        if (--count == -1) {
            *tailp = (RPoly *)tail;
            return total;
        }
        if (a4[0] == 4) {
            char *objtab;
            char *slot;
            int idx;

            ARENA_ALLOC(dst, a4[8] * 0x20);
            objtab = *(char **)PSLOT_DATA(srec + 0x5ac);
            idx = *(unsigned short *)(a4[1] * 0x14 + objtab + 0xe);
            slot = &g_anim_slots + idx * 3;
            if ((unsigned char)slot[0] == 0xff) {
                float rel[3], t[3];

                REL_XFORM(t, rel, ((float *)(a4 + 3)), vf, vm);
                camview_project_verts_with_attr(vm, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
                if (mirror)
                    world_build_object_polys(sector, a4[8], 0, (float *)(a4 + 3), *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
            } else if ((unsigned char)slot[0] == 0xfe) {
                float rel[3], t[3], m[9], tmp[9];

                slot[2] = (char)a4[2];
                world_apply_two_rotations_b((int)(signed char)slot[2] << 8, (int)(signed char)slot[1] << 8, m);
                REL_XFORM(t, rel, ((float *)(a4 + 3)), vf, vm);
                mat3_mul(m, vm, tmp);
                camview_project_verts_with_attr(tmp, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
                if (mirror)
                    world_build_object_polys(sector, a4[8], m, (float *)(a4 + 3), *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
            } else {
                float pos[3], m[9];

                if (anim_update_instance((int)(signed char)slot[0], pos, m) == 1) {
                    float rel[3], t[3], tmp[9];
                    int prog, keys;

                    slot[2] = (char)a4[2];
                    pos[0] = pos[0] + ((float *)(a4 + 3))[0];
                    pos[1] = pos[1] + ((float *)(a4 + 3))[1];
                    pos[2] = pos[2] + ((float *)(a4 + 3))[2];
                    anim_get_progress((int)(signed char)slot[0], &prog, &keys);
                    world_apply_two_rotations((prog << 16) / keys, (int)(signed char)slot[2] << 8, (int)(signed char)slot[1] << 8, m);
                    REL_XFORM(t, rel, pos, vf, vm);
                    mat3_mul(m, vm, tmp);
                    camview_project_verts_with_attr(tmp, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
                    if (mirror)
                        world_build_object_polys(sector, a4[8], m, pos, *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
                } else {
                    anim_stop((int)(signed char)slot[0]);
                    slot[0] = (char)0xfe;
                    continue;   /* same object again, count already consumed (original quirk) */
                }
            }
        } else if (a4[0] == 3) {
            float pos[3], m[9], rel[3], t[3], tmp[9];

            anim_eval_pose(*(void **)PSLOT_BUF(g_track_blob, a4 + 7), 1, g_frame_tick, pos, m);
            ARENA_ALLOC(dst, a4[8] * 0x20);
            REL_XFORM(t, rel, pos, vf, vm);
            mat3_mul(m, vm, tmp);
            camview_project_verts_with_attr(tmp, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
            if (mirror)
                world_build_object_polys(sector, a4[8], m, pos, *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
        } else if (a4[0] == 5) {
            float *p = *(float **)PSLOT_BUF(g_track_blob, a4 + 7);

            if (mode == 1) {
                CC_F32 float r0 = p[0] - vf[2];
                CC_F32 float r1 = p[1] - vf[3];
                CC_F32 float r2 = p[2] - vf[4];

                if (!(r1 * r1 + r0 * r0 + r2 * r2 <= DAT_005928bd)) {
                    a4 += 0xd;
                    continue;
                }
            } else {
                if (world_sector_visible_from_view(view, ((int *)p)[0xd] >> 3) == 0 || mode == 0) {
                    a4 += 0xd;
                    continue;
                }
            }
            {
                float rel[3], t[3], tmp[9];

                ARENA_ALLOC(dst, a4[8] * 0x20);
                REL_XFORM(t, rel, p, vf, vm);
                mat3_mul(p + 3, vm, tmp);
                camview_project_verts_with_attr(tmp, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
                if (mirror)
                    world_build_object_polys(sector, a4[8], p + 3, p, *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
            }
        } else if (a4[0] == 2) {
            float rel[3], t[3], m[9], tmp[9];
            CC_F32 float dx, dz, ang;
            float *op = (float *)(a4 + 3);

            dx = op[0] - vf[2];
            dz = op[2] - vf[4];
            ang = (float)math_atan2(dx, dz);
            mat3_make_rot_y(m, ang);
            ARENA_ALLOC(dst, a4[8] * 0x20);
            REL_XFORM(t, rel, op, vf, vm);
            mat3_mul(m, vm, tmp);
            camview_project_verts_with_attr(tmp, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
            if (mirror)
                world_build_object_polys(sector, a4[8], m, op, *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
        } else if (a4[0] == 6) {
            char *p = *(char **)PSLOT_BUF(g_track_blob, a4 + 7);
            float rel[3], t[3], tmp[9];

            if (world_sector_visible_from_view(view, *(int *)(p + 0xfc)) == 0) {
                a4 += 0xd;
                continue;
            }
            ARENA_ALLOC(dst, a4[8] * 0x20);
            REL_XFORM(t, rel, ((float *)(p + 8)), vf, vm);
            mat3_mul((float *)(p + 0x34), vm, tmp);
            camview_project_verts_with_attr(tmp, t, a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), *(float **)PSLOT_BUF(g_track_blob, a4 + 10), (float *)dst);
            if (mirror)
                world_build_object_polys(sector, a4[8], (float *)(p + 0x34), (float *)(p + 8), *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
        } else {
            int *p;
            int c = a4[8];
            float *attr = *(float **)PSLOT_BUF(g_track_blob, a4 + 10);

            ARENA_ALLOC(dst, a4[8] * 0x20);
            clip_transform_project_verts(a4[8], *(float **)PSLOT_BUF(g_track_blob, a4 + 9), vm, (float *)((char *)view + 0x38), (float *)dst);
            p = dst;
            while (--c != -1) {
                p += 8;
                p[-4] = *(int *)attr;
                attr++;
            }
            if (mirror)
                world_build_object_polys(sector, a4[8], 0, 0, *(float **)PSLOT_BUF(g_track_blob, a4 + 9), (char *)dst, view);
        }
        /* polygon records of the object (type 4 and 3/2/5/6/default all end up here) */
        cur = (int *)ARENA_CUR;
        if (g_node_limit < (int)((char *)cur + a4[0xb] * RP_SIZE(0x40) - ARENA_BASE)) {
            a4 += 0xd;
            continue;
        }
        n = world_build_poly_records(a4[0xb], *(void **)PSLOT_BUF(g_track_blob, a4 + 0xc), cur, (char *)dst);
        if (n != 0) {
            int *old;
            void **d;

            ARENA_ALLOC(old, n * RP_SIZE(0x40));
            d = tail == 0 ? (void **)headp : tail;
            *RP_LINKP(d, headp) = old;
            tail = (void **)(ARENA_CUR - RP_SIZE(0x40));     /* the last record (its next field) */
        }
        total += a4[0xb];
        a4 += 0xd;
    }
}



/* renders every visible sector in the camera neighbour list: transforms the chunk vertices, builds
   the quads for each layer (six polygon chains), glows and animated objects, flushing the lists when
   they get big; finally writes the six chains to out[] */
/* 0x437770 */
void world_render_visible_sectors(int *view, short *neigh, RList *out)
{
    RPoly *heads[6];
    RPoly *tails[6];
    int mirror;
    int total = 0;
    int n, k;

    mirror = (g_opt_mir != 0 && *view != 1) ? 1 : 0;
    for (k = 0; k < 6; k++) {
        heads[k] = 0;
        tails[k] = heads[k];
    }
    for (n = 0; n <= g_max_sector; n++) {
        int sector = neigh[n * 2];
        float *sp;
        CC_F32 float d2;
        int lvl, slot, next, count;
        int *dst;
        char *srec;
        int *tab;

        if (sector == -1)
            continue;
        sp = (float *)(SECTOR(sector) + 0x78);
        d2 = (((float *)view)[4] - sp[2]) * (((float *)view)[4] - sp[2]) +
             (((float *)view)[2] - sp[0]) * (((float *)view)[2] - sp[0]);
        if (!((*(WorldView * *)&DAT_00655b94)->draw_f * (*(WorldView * *)&DAT_00655b94)->draw_f >= d2))
            continue;
        if (world_test_sector_visibility(view, (float *)(SECTOR(sector) + 0x84),
                                         (float *)((char *)view + 0x44), (float *)((char *)view + 0x38)) != 0)
            continue;
        lvl = *(int *)(neigh + n * 2) >> 16;
        if (lvl == -1)
            lvl = world_pick_detail_level(view, d2);
        if (*view == 1)
            lvl = 0;
        tab = (int *)((char *)(&g_detail_slots) + lvl * 12);
        slot = tab[1];
        next = (sector + 1 > g_max_sector) ? 0 : sector + 1;
        {
            float *np = (float *)(SECTOR(next) + 0x78);
            world_pick_detail_level(view, (((float *)view)[4] - np[2]) * (((float *)view)[4] - np[2]) +
                                          (((float *)view)[2] - np[0]) * (((float *)view)[2] - np[0]));
        }
        srec = SECTOR(sector);
        count = *(int *)(srec + tab[0] * 4 + 0x5c);
        dst = (int *)ARENA_CUR;
        ARENA_BUMP(count * 0x20);
        if (ARENA_OVER())
            fatal_error(&DAT_0059286d);
        if (dst == 0)
            continue;
        {
            float *attr = *(float **)PSLOT_DATA(srec + 0x74);
            int *p;
            int c;

            clip_transform_project_verts(count, *(float **)PSLOT_DATA(srec + 0x70), (float *)((char *)view + 0x44),
                                         (float *)((char *)view + 0x38), (float *)dst);
            p = dst;
            c = count;
            while (--c != -1) {
                p += 8;
                p[-4] = *(int *)attr;
                attr++;
            }
        }
        total += world_build_chunk_quads_b(sector, slot, (char *)dst, &tails[0], &heads[0], 0);
        total += world_build_chunk_quads_b(sector, slot + 1, (char *)dst, &tails[1], &heads[1], 0);
        total += world_build_chunk_quads_b(sector, 7, (char *)dst, &tails[1], &heads[1], 0);
        total += world_build_chunk_quads_b(sector, 8, (char *)dst, &tails[3], &heads[3], 0);
        total += world_build_chunk_quads_b(sector, 9, (char *)dst, &tails[2], &heads[2], 0);
        if (g_opt_mir == 0 && g_opt_dir == 0)
            total += world_build_chunk_quads_b(sector, 10, (char *)dst, &tails[0], &heads[0], 0);
        if (slot == 4)
            total += world_build_chunk_quads_b(sector, 6, (char *)dst, &tails[4], &heads[4], 0x80);
        if (mirror)
            total += world_build_car_polys(view, count, sector, (char *)dst, tails, heads, srec, slot);
        if (*(int *)(srec + 0x5c0) != 0)
            world_queue_sector_glows(view, sector);
        total += world_draw_anim_objects(view, &tails[1], &heads[1], sector, (int *)(srec + 0x564), 2);
        total += world_draw_anim_objects(view, &tails[3], &heads[3], sector, (int *)(srec + 0x56c), 2);
        total += world_draw_anim_objects(view, &tails[2], &heads[2], sector, (int *)(srec + 0x574), 2);
        if (g_opt_mir == 0 && g_opt_dir == 0)
            total += world_draw_anim_objects(view, &tails[0], &heads[0], sector, (int *)(srec + 0x57c), 2);
        if ((lvl == 2 || total > 400) && g_render_mode != 0) {
            world_flush_draw_lists(view, tails, heads, out);
            total = 0;
        }
    }
    if (g_obj_tbl_count != 0)
        world_draw_anim_objects(view, &tails[2], &heads[2], 0, &g_obj_tbl_count, DAT_0064f3c0);
    if (g_dyn_count != 0)
        world_draw_anim_objects(view, &tails[2], &heads[2], 0, &g_prop_tbl_count, 2);
    for (k = 0; k < 6; k++) {
        if (heads[k] == 0) {
            out[k] = g_empty_list;
        } else {
            out[k].head = heads[k];
            tails[k]->next = 0;
            out[k].tail = tails[k];
        }
    }
}



/* plays one track object's sound; slot 0x13 for type-1 objects (rate limited by a random phase),
   0x12 for the others (only the first one: `already`). Returns the updated `already` flag. */
/* 0x437d00 */
int world_play_object_sound(void *view, int *obj, int already)
{
    int out[3];
    int dist, vol, pos, pan;

    dist = racesnd_calc_approx_dist_and_pan((float *)((char *)view + 8), obj, out);
    vol = (dist >> 12) * (dist >> 12) >> 10;
    if (vol == 0)
        vol = 0x7f;
    else if (0x10000 / vol < 0x7f)
        vol = 0x10000 / vol;
    else
        vol = 0x7f;
    pos = out[0] / 1024 + 0x40;
    if (g_mirror != 0)
        pos = 0x7f - pos;
    pan = racesnd_byte_to_pan(pos, out[1]);
    if (*(short *)((char *)obj + 0xe) == 1) {
        if ((int)(g_snd_frame & 0x3f) / 8 == g_snd_phase) {
            racesnd_set_voice_scaled(0x13, *(unsigned short *)(obj + 3), 0x40, 0x10000, vol, pan, *(int *)(*(WorldView * *)&DAT_00655b94) - 0x10);
            g_snd_phase = rand_step() & 7;
        }
    } else if (already == 0) {
        already = 1;
        racesnd_set_voice_scaled(0x12, *(unsigned short *)(obj + 3), 0x40, 0x10000, vol, pan, *(int *)(*(WorldView * *)&DAT_00655b94) - 0x10);
    }
    return already;
}

/* selects view record `idx` as the current one (copies slot 0's +4 field when DAT_00828fe8 == 1) */
/* 0x437e80 */
void world_select_view_slot(int idx)
{
    if (g_view_id == 1)
        (((WorldView *)&DAT_00655a54))[idx].sector = (((WorldView *)&DAT_00655a54))[0].sector;
    (*(WorldView * *)&DAT_00655b94) = &(((WorldView *)&DAT_00655a54))[idx];
}


/* a car hit a track object: starts the object's hit animation (type 2 objects) depending on speed.
   Returns -1 started/stopped, 0 busy, 1 ignore, 2 solid (type 3) */
/* 0x437ed0 */
int world_start_object_hit_anim(Car *car, int obj)
{
    char *objtab = *(char **)PSLOT(Car, car, 0x134);
    char *ent;
    unsigned char type;
    int thr, speed, result;
    CC_F32 float a;
    char *p;

    objtab = *(char **)PSLOT_DATA(objtab + 0x5ac);
    ent = objtab + obj * 0x14;
    type = ent[0x13] & 3;
    if ((*(unsigned char *)((char *)car + 0x1f8) & 2) == 0)
        thr = 0xb;
    else
        thr = 0;
    a = fabs(*(float *)((char *)car + 0x14));
    speed = cc_fistp(fabs(*(float *)((char *)car + 0x1c)) + a);
    p = (&g_anim_slots) + *(unsigned short *)(ent + 0xe) * 3;
    result = 0;
    if (type == 2) {
        if (*(unsigned char *)p == 0xff) {
            int file;
            if (speed < thr)
                return 1;
            file = speed < 0x19 ? 2 : 3;
            (&g_anim_slots)[*(unsigned short *)(ent + 0xe) * 3] = anim_start(file);
            if ((signed char)*p >= 0) {
                int ang;
                int x = cc_fistp(*(float *)((char *)car + 0x1c) * DAT_005928c1) >> 8;
                int y = cc_fistp(*(float *)((char *)car + 0x14) * DAT_005928c1) >> 8;
                ang = fx_atan2_16(y, x);
                p[1] = (char)(ang >> 8);
                anim_set_instance_params((int)(signed char)*p, 2, 0, (int)(signed char)p[1]);
                p[2] = 0;
                return -1;
            }
            *p = (char)0xfe;
            return -1;
        }
    } else {
        if (type == 3)
            return 2;
        result = 1;
    }
    return result;
}

/* builds Ry(-(t*a + (1-t)*b scaled)) * m * Ry(c) into m (a,b,c in 1/65536 turns-ish ints) */
/* 0x4380e0 */
void world_apply_two_rotations(int a, int b, int c, float *m)
{
    float m1[9], m2[9], m3[9];
    CC_F32 float t0, t1, t2, t3, t4;

    t0 = (float)b * DAT_005928c5;
    t1 = (float)c * DAT_005928c5;
    t2 = (float)a * DAT_005928c5;
    t3 = 1.0f - t2;
    t4 = -t1 * t3 + -t0 * t2;
    mat3_make_rot_y(m1, t4);
    mat3_make_rot_y(m2, (float)c);
    mat3_mul(m1, m, m3);
    mat3_mul(m3, m2, m);
}

/* m = Ry(-a') * Rx(0.25) * Ry(b'), a' = a*k, b' = b*k */
/* 0x4381a0 */
void world_apply_two_rotations_b(int a, int b, float *m)
{
    float m1[9], m2[9], m3[9];
    CC_F32 float ta, tb;

    ta = (float)a * DAT_005928c9;
    tb = (float)b * DAT_005928c9;
    mat3_make_rot_x(m, 0.25f);
    mat3_make_rot_y(m1, -ta);
    mat3_make_rot_y(m2, tb);
    mat3_mul(m1, m, m3);
    mat3_mul(m3, m2, m);
}

/* sets the detail level (0..3) read by world_apply_detail_level */
/* 0x438230 */
void world_set_detail_level(int level)
{
    g_cfg_7c3d3c = level;
}

/* derives the view draw distances from the detail table and the detail level */
/* 0x438250 */
void world_apply_detail_level(void)
{
    int lvl = g_cfg_7c3d3c - 1;
    int *tab;
    int t;
    int i;

    if (lvl < 0)
        lvl = 0;
    tab = g_opt_mir != 0 ? (&g_detail_tab_b) : (&g_detail_tab_a);
    t = tab[lvl];
    if (g_conntype == 1) {
        DAT_00655ac8 = DAT_00655a78 = fixmul_r(t, 0x1b80000);
        DAT_00655ad8 = DAT_00655a88 = fixmul_r(tab[lvl], 0x3c0000);
        DAT_00655adc = DAT_00655a8c = fixmul_r(tab[lvl], 0x5c0000);
    } else {
        DAT_00655a78 = fixmul_r(t, 0x1f40000);
        DAT_00655a88 = fixmul_r(tab[lvl], 0x6e0000);
        DAT_00655a8c = fixmul_r(tab[lvl], 0x960000);
    }
    if (g_cfg_7c3d3c == 0) {
        DAT_00655a8c = DAT_00655a88 = DAT_00655a78;
        if (g_conntype == 1)
            DAT_00655adc = DAT_00655ad8 = DAT_00655ac8;
    }
    for (i = 0; i < DAT_00655a50; i++) {
        WorldView *v = &(((WorldView *)&DAT_00655a54))[i];
        v->near_f = (float)v->near_i * DAT_005928cd;
        v->far_f = (float)v->far_i * DAT_005928cd;
        v->draw_f = (float)v->draw_i * DAT_005928cd;
        v->d0_f = (float)v->d0_i * DAT_005928cd;
        v->d1_f = (float)v->d1_i * DAT_005928cd;
    }
}

/* cycles the detail level 0..3 and re-applies it */
/* 0x438550 */
void world_next_detail_level(void)
{
    g_cfg_7c3d3c = (g_cfg_7c3d3c + 1) % 4;
    world_apply_detail_level();
}

/* builds "<dir>\<track>\Tr<name>" into the shared path buffer 0x64f1c0 and returns it */
/* 0x438590 */
char *world_make_track_dir_path(char *name)
{
    char *track = gamedata_get_track_dir_name(g_track);
    char *dir = main_get_dir_string(2);

    sprintf(&DAT_0064f1c0, "%s%s\\Tr%s", dir, track, name);
    return &DAT_0064f1c0;
}

/* builds "<dir><track>\<name>" into the shared path buffer 0x64f2c0 and returns it */
/* 0x4385d0 */
char *world_make_track_file_path(char *name)
{
    char *track = gamedata_get_track_dir_name(g_track);
    char *dir = main_get_dir_string(2);

    sprintf(&DAT_0064f2c0, "%s%s\\%s", dir, track, name);
    return &DAT_0064f2c0;
}


/* loads the track: animations, views, textures, track data, camera table, node table */
/* 0x438610 */
void world_load_track(void)
{
    world_reset_anim_slots(0);
    g_world_flag = 0x1234;
    if (g_load_abort == 0) {
        anim_load_files(world_make_track_dir_path(&DAT_005928e3));
        if (g_load_abort == 0) {
            world_reset_views(0);
            if (g_conntype == 1) {
                world_init_view(1, 0x10);
                world_init_view(2, 0x20);
            } else {
                world_init_view(0, 0x10);
                world_init_view(3, 0x10);
            }
            world_select_view_slot(0);
            world_apply_detail_level();
            world_load_and_free_textures();
            if (g_track == 10 && (g_opt_dir != 0 || g_opt_mir != 0))
                DAT_0064f3c0 = 0;
            else if (g_track == 4 || g_track == 12 || g_track == 16 || g_track == 9)
                DAT_0064f3c0 = 1;
            else
                DAT_0064f3c0 = 2;
            trkload_load_track_data();
            camera_load_track_camera_table();
            bworldsm_load_node_table();
            fog_reset(g_track);
        }
    }
}

/* frees *pp (if set) and clears it */
/* 0x438720 */
void world_free_ptr(void **pp)
{
    if (*pp != 0) {
        mem_free(*pp);
        *pp = 0;
    }
}

/* releases the track: textures archive, track data, node table, views, animations */
/* 0x438750 */
void world_unload_track(void)
{
    g_world_flag = 0;
    if (g_qfs0 != 0)
        world_free_ptr(&g_qfs0);
    trkload_free();
    bworldsm_free();
    world_reset_views_wrapper(0);
    anim_free_files();
}

#define g_slot_tex(i)   (&(((TexEnt *)&g_tex_table))[(i)])

/* loads the track texture archive: entry 1 (when the "mirror" key is held on track 9) and entries 7..n
   into the 12-byte texture table at 0x64f9d0, honouring <mirrored>/<nonmirrored> chunks.
   Returns the count (or the slot index when the load was aborted) */
/* 0x438790 */
int world_load_track_textures(void *archive)
{
    int count = fsh_get_count(archive);
    CC_F32 float prog, step;
    int total = 0;
    int shift = 0;
    int slot;
    int i;
    unsigned int *data;
    unsigned int *chunk;
    char tag[8];

    prog = g_p4 * DAT_00592915 +
           (g_p0 + g_p1 + g_p2 + g_p3);
    step = (g_p4 * DAT_0059291d +
            (g_p0 + g_p1 + g_p2 + g_p3)) -
           (g_p4 * DAT_00592915 +
            (g_p0 + g_p1 + g_p2 + g_p3));
    if (count != 0)
        step = step / (float)count;
    if (g_track == 9 && g_opt_mir == 0 && g_mirror == 0 && ctrlpoll_key_pressed(0x20, 0) != 0)
        shift = 1;
    if (shift != 0) {
        data = (unsigned int *)(fsh_get_entry_data(archive, 1));
        slot = 1;
        if (data != 0) {
            if (((*(unsigned int *)&g_render_flags) & 1) != 0 && (*data & 0xff) == 0x7b)
                texture_load_paletted_texture((unsigned int *)data, (unsigned short *)g_slot_tex(slot));
            else
                total += texture_load_named_texture(0, (char *)data, 0x80, g_slot_tex(slot), 3);
        }
    }
    slot = 7;
    for (i = 7;; i++) {
        int cnt = fsh_get_count(archive);

        if (cnt <= i)
            return cnt;
        main_poll_load_abort();
        prog = prog + step;
        loadscr_draw_progress_bar(prog);
        data = (unsigned int *)(fsh_get_entry_data(archive, i));
        if (data == 0)
            continue;
        chunk = fsh_find_chunk_6f(data);
        if (chunk != 0) {
            if (g_mirror != 0) {
                if (strstr((char *)chunk, &DAT_005928e4) != 0)
                    continue;
            } else {
                if (strstr((char *)chunk, &DAT_005928f2) != 0)
                    continue;
                if (shift != 0 && strstr((char *)chunk, &DAT_005928fd) != 0) {
                    memcpy(g_slot_tex(slot), g_slot_tex(1), sizeof(TexEnt));
                    slot++;
                    continue;
                }
            }
        }
        if (((*(unsigned int *)&g_render_flags) & 1) != 0 && (*data & 0xff) == 0x7b)
            texture_load_paletted_texture((unsigned int *)data, (unsigned short *)g_slot_tex(slot));
        else
            total += texture_load_named_texture(0, (char *)data, 0x80, g_slot_tex(slot), (*data & 0xff) == 0x7d ? 7 : 3);
        if ((*data & 0xff) == 0x7d)
            g_slot_tex(slot)->flags |= 0x40;
        fsh_get_entry_tag(archive, i, (unsigned int *)tag);
        tag[4] = 0;
        if (nfs4_stricmp(tag, &DAT_0059290b) == 0)
            g_slot_tex(slot)->flags |= 0x20;
        if (nfs4_stricmp(tag, &DAT_00592910) == 0)
            g_slot_tex(slot)->flags |= 0x80;
        slot++;
        if (g_load_abort != 0)
            return slot - 1;
    }
}

/* loads "0.qfs" of the track into the global archive pointer */
/* 0x438ac0 */
void world_load_qfs0(void)
{
    g_qfs0 = 0;
    main_poll_load_abort();
    if (g_load_abort == 0)
        g_qfs0 = file_load_with_default_ext(trkload_get_track_file(&DAT_00592925), 0);
}

/* loads the textures of the "0.qfs" archive, then frees the archive */
/* 0x438b00 */
void world_load_and_free_textures(void)
{
    if (g_qfs0 != 0) {
        world_load_track_textures(g_qfs0);
        world_free_ptr(&g_qfs0);
        g_qfs0 = 0;
    }
}

/* marks the 0x200 object animation slots (3 bytes each: instance, angle, extra) as free; returns the last index */
/* 0x438b30 */
int world_reset_anim_slots(int dummy)
{
    int i;

    for (i = 0; i < 0x200; i++) {
        (&g_anim_slots)[i * 3] = (char)0xff;
        (&g_anim_slots)[i * 3 + 1] = 0;
        (&g_anim_slots)[i * 3 + 2] = 0;
        dummy = i;
    }
    return dummy;
}

/* resets the animation slots, selects view slot 0 and clears the animation instances */
/* 0x438ba0 */
void world_reset_state(int dummy)
{
    world_reset_anim_slots(dummy);
    world_select_view_slot(0);
    anim_clear_instances();
}

/* calls world_reset_views */
/* 0x438bc0 */
void world_reset_views_wrapper(int dummy)
{
    world_reset_views(dummy);
}

/* clears the view table: count 0, magic 0x1234, four ids = -1; returns 3 */
/* 0x438bd0 */
int world_reset_views(int dummy)
{
    int i;

    DAT_00655a50 = 0;
    g_view_magic = 0x1234;
    for (i = 0; i < 4; i++) {
        (((WorldView *)&DAT_00655a54))[i].id = -1;
        dummy = i;
    }
    return dummy;
}

/* appends view record `id` of draw-distance profile `type` (0 normal, 1/2 split screen, 3 small) */
/* 0x438c30 */
void world_init_view(int type, int id)
{
    WorldView *v = &(((WorldView *)&DAT_00655a54))[DAT_00655a50];

    v->last_a = -1;
    v->last_b = -1;
    v->f44 = 0;
    v->f08 = 1;
    v->sector = 0;
    v->id = id;
    switch (type) {
    case 0:
        v->near_i = 0xfffb0000;
        v->far_i = 0x1f40000;
        v->draw_i = 0x1f40000;
        v->d1_i = 0x6e0000;
        v->d0_i = 0x960000;
        v->f44 = 2000;
        v->f48 = 0x2a;
        break;
    case 1:
    case 2:
        v->near_i = 0xfffb0000;
        v->far_i = 0x1900000;
        v->draw_i = 0x1b80000;
        v->d1_i = 0x3c0000;
        v->d0_i = 0x5c0000;
        v->f44 = 700;
        v->f48 = 0x18;
        break;
    case 3:
        v->near_i = 0xfffb0000;
        v->far_i = 0x960000;
        v->draw_i = 0x640000;
        v->d1_i = 0x280000;
        v->d0_i = 0x500000;
        v->f44 = 0xfa;
        v->f48 = 6;
        break;
    }
    v->near_f = (float)v->near_i * DAT_0059292d;
    v->far_f = (float)v->far_i * DAT_0059292d;
    v->draw_f = (float)v->draw_i * DAT_0059292d;
    v->d0_f = (float)v->d0_i * DAT_0059292d;
    v->d1_f = (float)v->d1_i * DAT_0059292d;
    DAT_00655a50++;
}

/* is `sector` (in the camera sector neighbour list) visible from `view` and within draw distance? */
/* 0x438de0 */
int world_sector_visible_from_view(void *view, int sector)
{
    short *list;
    int i;
    float *p;
    CC_F32 float d2;

    list = (short *)(SECTOR(camera_get_sector_index(*(int *)((char *)view + 4)) >> 3) + 0xb4);
    i = 0;
    while (i <= g_max_sector && list[i * 2] != sector) {
        if (sector == -1 || g_max_sector == i)
            return 0;
        i++;
    }
    if (world_test_sector_visibility((int *)view, (float *)(SECTOR(sector) + 0x84),
                                     (float *)((char *)view + 0x44), (float *)((char *)view + 0x38)) != 0)
        return 0;
    p = (float *)(SECTOR(sector) + 0x78);
    d2 = (*(float *)((char *)view + 0x10) - p[2]) * (*(float *)((char *)view + 0x10) - p[2]) +
         (*(float *)((char *)view + 8) - p[0]) * (*(float *)((char *)view + 8) - p[0]);
    if ((*(WorldView * *)&DAT_00655b94)->draw_f * (*(WorldView * *)&DAT_00655b94)->draw_f >= d2)
        return 1;
    return 0;
}

/* index (multiple of 4) of the track node nearest to pos in the XZ plane */
/* 0x438f10 */
int world_find_nearest_node(float *pos)
{
    int best = 0;
    CC_F32 float bestd;
    int i;
    float *n0 = (float *)g_track_nodes;
    int n = g_track_node_count;

    bestd = (pos[2] - n0[2]) * (pos[2] - n0[2]) + (pos[0] - n0[0]) * (pos[0] - n0[0]);
    for (i = 4; i < n; i += 4) {
        float *np = (float *)((char *)g_track_nodes + i * 0x54);
        float d = (pos[2] - np[2]) * (pos[2] - np[2]) + (pos[0] - np[0]) * (pos[0] - np[0]);
        if (d < bestd) {
            best = i;
            bestd = d;
        }
    }
    return best;
}
