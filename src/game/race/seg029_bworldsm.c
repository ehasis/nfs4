/* seg029: bworldsm: moving world objects (animated props), track node/sector lookup, position on the track quads.
   Float notes: the original keeps intermediate x87 results unrounded inside one expression and
   rounds only when a float variable/field is stored; the statements below mirror that. */
#include "nfs4.h"
#include <string.h>

#define SECTOR(i)       ((&g_sector_base) + (i) * 0x5e8)

#define K_VEL_SCALE     64.0f                        /* DAT_00592931 */
#define K_EDGE_EPS      1.5f                         /* DAT_00592935 */
#define K_HALF          0.5f                         /* DAT_005929e9 */
#define K_CELL_SCALE    255.0                        /* DAT_005929f1 (double) */
#define K_PARAM_SCALE   1.52587890625e-05f           /* DAT_005929f9 = 2^-16 */


#define COPY3(dst, src) do { ((unsigned int *)(dst))[0] = ((unsigned int *)(src))[0]; \
                             ((unsigned int *)(dst))[1] = ((unsigned int *)(src))[1]; \
                             ((unsigned int *)(dst))[2] = ((unsigned int *)(src))[2]; } while (0)

/* every moving object back to its t=0 pose, velocity cleared */
/* 0x439120 */
void bworldsm_reset_moving_objects(void)
{
    int i;
    char *obj;

    for (i = 0; i < g_obj_tbl_count; i++) {
        obj = (*(char * *)&g_moving_objs) + i * PSIZE(MovingObj);
        if (*(void **)PSLOT(MovingObj, obj, 0x5c) != 0) {
            anim_eval_pose(*(void **)PSLOT(MovingObj, obj, 0x5c), 1, 0, (float *)obj, (float *)(obj + 0xc));
            *(int *)(obj + 0x44) = 0;
            *(int *)(obj + 0x48) = 0;
            *(int *)(obj + 0x4c) = 0;
        }
    }
}

/* per-frame callback: re-evaluate every animated object, velocity = delta position * 64, nearest node */
/* 0x4391b0 */
int bworldsm_update_moving_objects(int arg)
{
    int i;
    char *obj;
    float *p;
    unsigned int old[3];

    for (i = 0; i < g_obj_tbl_count; i++) {
        obj = (*(char * *)&g_moving_objs) + i * PSIZE(MovingObj);
        p = (float *)obj;
        COPY3(old, p);
        if (*(void **)PSLOT(MovingObj, obj, 0x5c) != 0)
            anim_eval_pose(*(void **)PSLOT(MovingObj, obj, 0x5c), 1, g_frame_tick, p, (float *)(obj + 0xc));
        *(float *)(obj + 0x44) = (p[0] - *(float *)&old[0]) * K_VEL_SCALE;
        *(float *)(obj + 0x48) = (p[1] - *(float *)&old[1]) * K_VEL_SCALE;
        *(float *)(obj + 0x4c) = (p[2] - *(float *)&old[2]) * K_VEL_SCALE;
        *(int *)(obj + 0x34) = world_find_nearest_node(p);
    }
    return arg;
}

/* reset, then register the update callback (priority 0x1e) */
/* 0x439290 */
void bworldsm_start_moving_objects(void)
{
    bworldsm_reset_moving_objects();
    cblist_insert(g_cblist, bworldsm_update_moving_objects, 0, 0x1e);
}

/* 0x4392c0 */
void bworldsm_reset_moving_objects_wrapper(void)
{
    bworldsm_reset_moving_objects();
}

/* 1 if a == b or b is one of the 8 neighbours of sector a */
/* 0x4392d0 */
int bworldsm_sectors_adjacent(int a, int b)
{
    char *sector;
    int i;

    if (a == b)
        return 1;
    sector = SECTOR(a);
    for (i = 0; i < 8; i++) {
        if (*(int *)(sector + 0x5c8 + i * 4) == b)
            return 1;
    }
    return 0;
}

/* start tracking at a node: nothing located yet */
/* 0x439350 */
void bworldsm_init_track_pos(int node, TrackPos *pos)
{
    pos->node = node;
    pos->sector = node >> 3;
    PFIELD(TrackPos, pos, cell_ptr) = 0;
    PFIELD(TrackPos, pos, quad_v0) = 0;
    PFIELD(TrackPos, pos, quad_v1) = 0;
    PFIELD(TrackPos, pos, quad_v2) = 0;
    PFIELD(TrackPos, pos, quad_v3) = 0;
    PFIELD(TrackPos, pos, sector_ptr) = 0;
    PFIELD(TrackPos, pos, quad_ptr) = 0;
    pos->node_changed = 0;
    pos->quad_changed = 0;
    pos->edge_side = 0;
}

/* which edges of the cell's quad the point lies outside of (bits 0..3), OR the flags of both cells */
/* 0x4393e0 */
unsigned int bworldsm_calc_edge_flags(float *pt, TrackPos *cell, TrackPos *other)
{
    unsigned int flags;
    float *v0, *v1;
    char *c = (char *)cell;
    char *o = (char *)other;

    flags = 0;
    flags |= *(unsigned int *)(o + 0x4c);
    flags |= *(unsigned int *)(c + 0x4c);
    if (PFIELD(TrackPos, cell, quad_ptr) != PFIELD(TrackPos, other, quad_ptr)) {
        v0 = *(float **)PSLOT(TrackPos, c, 0x14);
        v1 = *(float **)PSLOT(TrackPos, c, 0x18);
        if (!(0.0f < (v1[0] - v0[0]) * (pt[2] - v0[2]) - (pt[0] - v0[0]) * (v1[2] - v0[2])))
            flags |= 1;
        v0 = *(float **)PSLOT(TrackPos, c, 0x18);
        v1 = *(float **)PSLOT(TrackPos, c, 0x1c);
        if (!((v1[0] - v0[0]) * (pt[2] - v0[2]) - (pt[0] - v0[0]) * (v1[2] - v0[2]) > K_EDGE_EPS))
            flags |= 2;
        v0 = *(float **)PSLOT(TrackPos, c, 0x1c);
        v1 = *(float **)PSLOT(TrackPos, c, 0x20);
        if (!(0.0f < (v1[0] - v0[0]) * (pt[2] - v0[2]) - (pt[0] - v0[0]) * (v1[2] - v0[2])))
            flags |= 4;
        v0 = *(float **)PSLOT(TrackPos, c, 0x20);
        v1 = *(float **)PSLOT(TrackPos, c, 0x14);
        if (!((v1[0] - v0[0]) * (pt[2] - v0[2]) - (pt[0] - v0[0]) * (v1[2] - v0[2]) > K_EDGE_EPS))
            flags |= 8;
    }
    return flags;
}

/* position and radius of object idx of the sector's object list; -1 when idx is out of range */
/* 0x439520 */
int bworldsm_get_object_pos_radius(TrackPos *tp, int idx, unsigned int *pos, short *radius)
{
    char *sector = PFIELD(TrackPos, tp, sector_ptr);
    char *list;
    unsigned int *rec;

    if (idx < *(int *)(sector + 0x5a8)) {
        list = *(char **)PSLOT_DATA(sector + 0x5ac);
        rec = (unsigned int *)(list + idx * 0x14);
        pos[0] = rec[0];
        pos[1] = rec[1];
        pos[2] = rec[2];
        *radius = *(short *)(list + idx * 0x14 + 0xc);
        if ((*(unsigned char *)(list + idx * 0x14 + 0x13) & 3) == 1)
            *radius = *radius >> 1;
        if ((*(unsigned char *)(list + idx * 0x14 + 0x13) & 3) == 2)
            *radius = *radius * 2;
        return 0;
    }
    return -1;
}

/* orientation frame (right, up, forward: 9 floats) and origin of the tracked position */
/* 0x4395f0 */
Vec3f bworldsm_get_node_frame(TrackPos *pos, unsigned int *frame)
{
    TrackNode *nodes = g_track_nodes;
    float *f = (float *)frame;
    float cross[3];
    unsigned int up[3], fwd[3];
    unsigned int org[3];
    Vec3f res;

    if (PFIELD(TrackPos, pos, quad_ptr) == 0 || pos->edge_side != 0) {
        TrackNode *n = &nodes[pos->node];
        f[0] = n->right[0];
        f[1] = n->right[1];
        f[2] = n->right[2];
        f[3] = n->up[0];
        f[4] = n->up[1];
        f[5] = n->up[2];
        f[6] = n->forward[0];
        f[7] = n->forward[1];
        f[8] = n->forward[2];
        COPY3(org, n->pos);
    } else {
        f[3] = pos->quad_param_0;
        up[0] = frame[3];
        f[4] = pos->quad_param_1;
        up[1] = frame[4];
        f[5] = pos->quad_param_2;
        up[2] = frame[5];
        f[6] = pos->quad_param_3;
        fwd[0] = frame[6];
        f[7] = pos->quad_param_4;
        fwd[1] = frame[7];
        f[8] = pos->quad_param_5;
        fwd[2] = frame[8];
        vec3_cross((float *)up, (float *)fwd, cross);
        frame[0] = ((unsigned int *)cross)[0];
        frame[1] = ((unsigned int *)cross)[1];
        frame[2] = ((unsigned int *)cross)[2];
        COPY3(org, PFIELD(TrackPos, pos, quad_v0));
    }
    COPY3(&res, org);
    return res;
}

/* locate pos on the track from node, then the height of pos in the node frame goes to pos[1] */
/* 0x439830 */
void bworldsm_init_pos_and_height(TrackPos *state, float *pos, int node)
{
    float frame[9];
    Vec3f origin;

    bworldsm_init_track_pos(node, state);
    bworldsm_locate_pos_on_track(pos, state);
    origin = bworldsm_get_node_frame(state, (unsigned int *)frame);
    pos[1] = vmath_point_height_in_frame(frame, &origin.x, pos);
}

/* average colour (alpha 0xff) of the 4 vertices of the quad; grey when disabled or no quad */
/* 0x439880 */
unsigned int bworldsm_get_poly_avg_color(TrackPos *poly, int enable)
{
    unsigned short *q;
    unsigned int *colors;
    unsigned int c0, c1, c2, c3;

    if (enable != 0 && PFIELD(TrackPos, poly, quad_ptr) != 0) {
        q = PFIELD(TrackPos, poly, quad_ptr);
        colors = *(unsigned int **)PSLOT_DATA((char *)PFIELD(TrackPos, poly, sector_ptr) + 0x74);
        c0 = colors[q[0]];
        c1 = colors[q[1]];
        c2 = colors[q[2]];
        c3 = colors[q[3]];
        return ((int)((c3 & 0xff0000) + (c1 & 0xff0000) + (c0 & 0xff0000) + (c2 & 0xff0000)) >> 2 & 0xff0000U)
               | 0xff000000
               | ((int)((c3 & 0xff00) + (c0 & 0xff00) + (c1 & 0xff00) + (c2 & 0xff00)) >> 2 & 0xff00U)
               | ((int)((c2 & 0xff) + (c0 & 0xff) + (c1 & 0xff) + (c3 & 0xff)) >> 2 & 0xffU);
    }
    return 0xff7f7f7f;
}

/* 1 if pt is on a side of the node (lateral vector +0x24) whose side type byte is 2 (wall) */
/* 0x4399d0 */
int bworldsm_node_side_test(float *pt, int node)
{
    unsigned char *n = (unsigned char *)&g_track_nodes[node];
    unsigned int npos[3];
    unsigned int right[3];
    float d[3];
    CC_F32 float dot;

    COPY3(npos, n);
    COPY3(right, n + 0x24);
    d[0] = pt[0] - *(float *)&npos[0];
    d[1] = pt[1] - *(float *)&npos[1];
    d[2] = pt[2] - *(float *)&npos[2];
    dot = vec3_dot(d, (float *)right);
    n = (unsigned char *)&g_track_nodes[node];
    if (0.0f >= dot) {
        if (n[0x50] == 2)
            return 1;
        return 0;
    }
    if (n[0x51] == 2)
        return 1;
    return 0;
}

/* 1 when the object (obj+0x44 -> flags bit 0x20) always counts as blocking, else the node side test */
/* 0x439ab0 */
int bworldsm_node_side_test_obj(float *pt, int node, TrackPos *obj)
{
    if (obj != 0 && PFIELD(TrackPos, obj, cell_ptr) != 0 && (PFIELD(TrackPos, obj, cell_ptr)[8] & 0x20) != 0)
        return 1;
    return bworldsm_node_side_test(pt, node);
}

/* side test two nodes ahead of (or behind) the car's current node, depending on its heading */
/* 0x439b00 */
int bworldsm_check_node_ahead(void *car)
{
    int node, step, res, behind;
    TrackPos *cache;
    CC_F32 float dot;
    unsigned int vel[3];

    node = camera_get_sector_index(*(int *)((char *)car + 4));
    behind = 0;
    cache = camera_get_sector_cache(*(int *)((char *)car + 4));
    COPY3(vel, (char *)car + 0x2c);
    dot = vec3_dot((float *)vel, g_track_nodes[node].forward);
    if ((g_reverse_dir == 0 && 0.0f > dot) || (g_reverse_dir != 0 && !(0.0f >= dot)))
        behind = 1;
    if (behind == 0)
        step = 2;
    else
        step = -2;
    node += step;
    if (step < 0) {
        if (node < 0)
            node += g_track_node_count;
    } else if (g_track_node_count <= node) {
        node -= g_track_node_count;
    }
    res = bworldsm_node_side_test((float *)((char *)car + 8), node);
    if (res == 0 && cache != 0)
        res = bworldsm_node_side_test_obj((float *)((char *)car + 8), node, cache);
    return res;
}

/* load heights.sim, or allocate a table filled with the default (10.0f) when it does not exist */
/* 0x439c10 */
void bworldsm_load_node_table(void)
{
    char *path;
    char *name;
    int i;

    path = world_make_track_file_path(&DAT_00592939);
    if (file_exists(path) == 0) {
        g_node_heights = mem_alloc(&DAT_00592996, g_track_node_count << 2, 0);
        if (g_node_heights == 0) {
            name = strrchr(&DAT_00592997, 0x5c);
            if (name != 0)
                name = strrchr(&DAT_005929ad, 0x5c) + 1;
            else
                name = &DAT_005929c3;
            fatal_error(&DAT_005929d9, 1, name, 0x16c);
        }
        for (i = 0; i < g_track_node_count; i++)
            ((unsigned int *)g_node_heights)[i] = 0x41200000;
    } else {
        g_node_heights = file_load_alloc(path, 0);
        if (g_node_heights == 0) {
            name = strrchr(&DAT_00592945, 0x5c);
            if (name != 0)
                name = strrchr(&DAT_0059295b, 0x5c) + 1;
            else
                name = &DAT_00592971;
            fatal_error(&DAT_00592987, 1, name, 0x163);
        }
    }
}

/* 0x439d20 */
void bworldsm_free_node_table(void)
{
    if (g_node_heights != 0) {
        mem_free(g_node_heights);
        g_node_heights = 0;
    }
}

/* 0x439d50 */
void bworldsm_free(void)
{
    camera_stub_nop_d();
    bworldsm_free_node_table();
}

/* node of the sector with the smallest XZ distance (squared) to pos */
/* 0x439d60 */
int bworldsm_find_nearest_node_in_sector(float *pos, int sector)
{
    int node, best, i;
    CC_F32 float nx, nz;
    CC_F32 float best_d, d;

    node = sector * 8;
    best = node;
    nx = g_track_nodes[node].pos[0];
    nz = g_track_nodes[node].pos[2];
    best_d = (pos[2] - nz) * (pos[2] - nz) + (pos[0] - nx) * (pos[0] - nx);
    for (i = 1; i < *(int *)(SECTOR(sector) + 0x5a4); i++) {
        node++;
        nx = g_track_nodes[node].pos[0];
        nz = g_track_nodes[node].pos[2];
        d = (pos[2] - nz) * (pos[2] - nz) + (pos[0] - nx) * (pos[0] - nx);
        if (d < best_d) {
            best = node;
            best_d = d;
        }
    }
    return best;
}

/* squared XZ distance from pos to the centre of the sector bounds */
/* 0x439ea0 */
float bworldsm_dist_sq_to_sector_center(float *pos, char *sector)
{
    char *s = sector;
    CC_F32 float dx, dz, r;

    dx = pos[0] - (*(float *)(s + 0x588) + *(float *)(s + 0x594)) * K_HALF;
    dz = pos[2] - (*(float *)(s + 0x590) + *(float *)(s + 0x59c)) * K_HALF;
    r = dx * dx + dz * dz;
    return r;
}

/* which side of the edge node -> node+1 pos is on: 8 or 2 */
/* 0x439f10 */
int bworldsm_node_edge_side(float *pos, int node)
{
    int next;
    CC_F32 float ax, az, bx, bz;

    ax = g_track_nodes[node].pos[0];
    az = g_track_nodes[node].pos[2];
    next = node + 1;
    if (next >= g_track_node_count)
        next = 0;
    bx = g_track_nodes[next].pos[0];
    bz = g_track_nodes[next].pos[2];
    if ((pos[0] - bx) * (az - bz) < (ax - bx) * (pos[2] - bz))
        return 8;
    return 2;
}

/* is (px,pz) inside the convex quad v0..v3 (edge test in XZ, edge a->b fails when it is on the far side) */
#define EDGE_OUT(a, b) ((a[0] - b[0]) * (pz - b[2]) > (px - b[0]) * (a[2] - b[2]))

/* update state (node, sector, cell, quad) for the world position pos: returns 1 when pos is on a road quad,
   0 when it fell back to the nearest node (edge_side set) */
/* 0x439fe0 */
int bworldsm_locate_pos_on_track(float *pos, TrackPos *state)
{
    int best_sector = -1;
    int step = 0;
    int cur, lo, hi, i, node;
    CC_F32 float px, pz;
    CC_F32 float best_d = 0.0f, d;
    char *sector;
    char *cell;
    unsigned short *quad;
    float *verts, *v0, *v1, *v2, *v3;
    CC_F32 float min_x, min_z;
    unsigned char xc, zc;

    px = pos[0];
    pz = pos[2];
    if (PFIELD(TrackPos, state, quad_ptr) != 0) {
        v0 = PFIELD(TrackPos, state, quad_v0);
        v1 = PFIELD(TrackPos, state, quad_v1);
        if (!EDGE_OUT(v0, v1)) {
            v2 = PFIELD(TrackPos, state, quad_v2);
            if (!EDGE_OUT(v1, v2)) {
                v3 = PFIELD(TrackPos, state, quad_v3);
                if (!EDGE_OUT(v2, v3) && !EDGE_OUT(v3, v0)) {
                    state->quad_changed = 0;
                    state->node_changed = 0;
                    return 1;
                }
            }
        }
    }
    lo = state->node >> 3;
    hi = lo + 1;
    if (hi > g_max_sector)
        hi = 0;
    for (;;) {
        if (step > g_max_sector) {
            node = bworldsm_find_nearest_node_in_sector(pos, best_sector);
            bworldsm_init_track_pos(node, state);
            COPY3(state->pos, pos);
            state->edge_side = bworldsm_node_edge_side(pos, state->node);
            return 0;
        }
        if ((step & 1) == 0) {
            cur = lo;
            lo--;
            if (lo < 0)
                lo = g_max_sector;
        } else {
            cur = hi;
            hi++;
            if (g_max_sector < hi)
                hi = 0;
        }
        step++;
        sector = SECTOR(cur);
        verts = *(float **)PSLOT_DATA(sector + 0x70);
        if (!(pz < *(float *)(sector + 0x590)) && !(pz > *(float *)(sector + 0x59c))
            && !(px < *(float *)(sector + 0x588)) && !(px > *(float *)(sector + 0x594))) {
            min_x = *(float *)(sector + 0x588);
            xc = (unsigned char)cc_ftoi((px - min_x) * K_CELL_SCALE / (*(float *)(sector + 0x594) - min_x));
            min_z = *(float *)(sector + 0x590);
            zc = (unsigned char)cc_ftoi((pz - min_z) * K_CELL_SCALE / (*(float *)(sector + 0x59c) - min_z));
            for (i = 0; i < *(int *)(sector + 0x584); i++) {
                cell = *(char **)PSLOT_DATA(sector + 0x5a0) + i * 0x18;
                if (zc < (unsigned char)cell[0] || zc > (unsigned char)cell[1]
                    || xc < (unsigned char)cell[2] || xc > (unsigned char)cell[3])
                    continue;
                quad = (unsigned short *)(*(char **)PSLOT_DATA(sector + 0x3c) + *(unsigned short *)(cell + 10) * 13);
                v0 = (float *)((char *)verts + quad[0] * 12);
                v1 = (float *)((char *)verts + quad[1] * 12);
                v2 = (float *)((char *)verts + quad[2] * 12);
                v3 = (float *)((char *)verts + quad[3] * 12);
                if (EDGE_OUT(v0, v1) || EDGE_OUT(v1, v2) || EDGE_OUT(v2, v3) || EDGE_OUT(v3, v0))
                    continue;
                node = bworldsm_find_nearest_node_in_sector(pos, cur);
                PFIELD(TrackPos, state, cell_ptr) = (unsigned char *)cell;
                state->sector = cur;
                PFIELD(TrackPos, state, sector_ptr) = sector;
                if (PFIELD(TrackPos, state, quad_ptr) != quad) {
                    state->quad_changed = 1;
                    PFIELD(TrackPos, state, quad_ptr) = quad;
                }
                if (state->node != node) {
                    state->node_changed = 1;
                    state->node = node;
                }
                COPY3(state->pos, pos);
                state->quad_param_0 = (float)((*(short *)(cell + 0xc)) * 2) * K_PARAM_SCALE;
                state->quad_param_1 = (float)((*(short *)(cell + 0xe)) * 2) * K_PARAM_SCALE;
                state->quad_param_2 = (float)((*(short *)(cell + 0x10)) * 2) * K_PARAM_SCALE;
                state->quad_param_3 = (float)((*(short *)(cell + 0x12)) * 2) * K_PARAM_SCALE;
                state->quad_param_4 = (float)((*(short *)(cell + 0x14)) * 2) * K_PARAM_SCALE;
                state->quad_param_5 = (float)((*(short *)(cell + 0x16)) * 2) * K_PARAM_SCALE;
                PFIELD(TrackPos, state, quad_v0) = v0;
                PFIELD(TrackPos, state, quad_v1) = v1;
                PFIELD(TrackPos, state, quad_v2) = v2;
                PFIELD(TrackPos, state, quad_v3) = v3;
                state->edge_side = 0;
                return 1;
            }
        }
        if (best_sector == -1) {
            best_sector = cur;
            best_d = bworldsm_dist_sq_to_sector_center(pos, sector);
        } else {
            d = bworldsm_dist_sq_to_sector_center(pos, sector);
            if (d < best_d) {
                best_sector = cur;
                best_d = d;
            }
        }
    }
}
