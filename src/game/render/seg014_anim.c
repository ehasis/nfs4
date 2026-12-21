/* seg014: animation (.can) instance pool: load/free anim files, start/stop instances, key lookup and pose evaluation. */
#include "nfs4.h"
#include <stdio.h>

typedef struct AnimKey {
    int pos[3];            /* fixed 16.16 position (float-scaled when evaluated) */
    short quat[4];         /* compressed quaternion */
} AnimKey;                 /* 20 bytes */

typedef struct AnimFile {
    unsigned int tag;
    unsigned short count;      /* number of keys */
    unsigned short interval;   /* ticks per key; 1..400 else 6 */
    AnimKey keys[1];
} AnimFile;

typedef struct AnimInst {
    DFIELD(AnimFile *, file);  /* 0 = free; the pool is in the data block (g_anim_inst): i686 layout, DPTR (ptr64) */
    int start_tick;       /* tick at which it started, -1 when free */
    int unused;
    int mode;
    int flags;            /* bit0: mirror matrix */
    int extra;
} AnimInst;               /* 24 bytes */

#define ANIM_MAX_INST 256
#define ANIM_MAX_FILES 7

static int anim_interval(AnimFile *f)
{
    int iv = f->interval;
    if (iv >= 1 && iv <= 400)
        return f->interval;
    return 6;
}

/* m[3..5] <- m[6..8], m[6..8] <- -old m[3..5] (ints) */
static void anim_mirror_i(int *m)
{
    int t;
    t = m[3]; m[3] = m[6]; m[6] = t; m[6] = -m[6];
    t = m[4]; m[4] = m[7]; m[7] = t; m[7] = -m[7];
    t = m[5]; m[5] = m[8]; m[8] = t; m[8] = -m[8];
}

/* free all instances */
/* 0x41e6f0 */
void anim_clear_instances(void)
{
    int i;
    for (i = 0; i < ANIM_MAX_INST; i++) {
        DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[i].file) = NULL;
        (((AnimInst *)&g_anim_inst))[i].start_tick = -1;
        (((AnimInst *)&g_anim_inst))[i].unused = 0;
    }
}

/* load dir<NN>.can files (first try "<dir>00a.can"), rescale their key positions; returns count */
/* 0x41e760 */
int anim_load_files(char *dir)
{
    char path[256];
    int i, k;
    AnimFile *f;

    anim_clear_instances();
    for (i = 0; i < ANIM_MAX_FILES; i++) {
        main_poll_load_abort();
        (((AnimFile * *)&g_anim_files))[i] = NULL;
    }
    i = 0;
    if (g_load_abort == 0) {
        sprintf(path, "%s%02da.can", dir, i);
        while (i < ANIM_MAX_FILES && file_exists(path)) {
            CC_F32 float x, y, z;
            f = (AnimFile *)file_load_alloc(path, 0);
            (((AnimFile * *)&g_anim_files))[i] = f;
            for (k = 0; k < f->count; k++) {
                x = (double)f->keys[k].pos[0] * DAT_00592010;
                y = (double)f->keys[k].pos[1] * DAT_00592010;
                z = (double)f->keys[k].pos[2] * DAT_00592010;
                x = x * DAT_00592018;
                y = y * DAT_00592018;
                z = z * DAT_00592018;
                f->keys[k].pos[0] = cc_fistp((double)x * DAT_00592020);
                f->keys[k].pos[1] = cc_fistp((double)y * DAT_00592020);
                f->keys[k].pos[2] = cc_fistp((double)z * DAT_00592020);
            }
            i++;
            sprintf(path, "%s%02d.can", dir, i);
        }
    }
    return i;
}

/* free the loaded anim files */
/* 0x41e940 */
void anim_free_files(void)
{
    int i;
    for (i = 0; i < ANIM_MAX_FILES; i++) {
        if ((((AnimFile * *)&g_anim_files))[i] != NULL) {
            mem_free((((AnimFile * *)&g_anim_files))[i]);
            (((AnimFile * *)&g_anim_files))[i] = NULL;
        }
    }
}

/* first free instance or -1 */
/* 0x41e990 */
int anim_find_free_instance(void)
{
    int i;
    for (i = 0; i < ANIM_MAX_INST; i++) {
        if (DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[i].file) == NULL)
            break;
    }
    if (i == ANIM_MAX_INST)
        return -1;
    return i;
}

/* start an instance of file_index; returns the instance (AL) or 0xff */
/* 0x41e9f0 */
unsigned char anim_start(int file_index)
{
    int inst = anim_find_free_instance();

    if (inst == -1)
        return 0xff;
    if (file_index >= 0x100)    /* original bound (only 7 files exist) */
        return 0xff;
    DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file) = (((AnimFile * *)&g_anim_files))[file_index];
    if (DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file) == NULL)
        return 0xff;
    (((AnimInst *)&g_anim_inst))[inst].start_tick = g_frame_tick;
    (((AnimInst *)&g_anim_inst))[inst].mode = 2;
    (((AnimInst *)&g_anim_inst))[inst].flags = 1;
    (((AnimInst *)&g_anim_inst))[inst].extra = 0;
    return (unsigned char)inst;
}

/* 0x41ead0 */
void anim_set_instance_params(int inst, int mode, int flags, int extra)
{
    (((AnimInst *)&g_anim_inst))[inst].mode = mode;
    (((AnimInst *)&g_anim_inst))[inst].flags = flags;
    (((AnimInst *)&g_anim_inst))[inst].extra = extra;
}

/* 0x41eb40 */
int anim_stop(int inst)
{
    if (DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file) == NULL)
        return -1;
    DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file) = NULL;
    (((AnimInst *)&g_anim_inst))[inst].start_tick = -1;
    (((AnimInst *)&g_anim_inst))[inst].unused = 0;
    return 1;
}

/* key index for a tick; -1 when mode 2 (no loop) is past the end */
/* 0x41ebc0 */
int anim_get_key_index(void *file, int mode, int tick)
{
    AnimFile *f = (AnimFile *)file;
    int iv = anim_interval(f);
    int idx = tick / iv;

    if (mode == 2 && f->count - 1 <= idx)
        return -1;
    idx = idx % (f->count - 1);
    return idx;
}

/* interpolated position + rotation matrix at tick; 0 when finished (mode 2) */
/* 0x41ec50 */
int anim_eval_pose(void *file, int mode, int tick, float *out_pos, float *out_matrix)
{
    AnimFile *f = (AnimFile *)file;
    AnimKey *keys = f->keys;
    int iv = anim_interval(f);
    int idx = tick / iv;
    int next;
    CC_F32 float t;
    float q0[4], q1[4], p0[3], p1[3], qout[4];
    int i;

    if (mode == 2 && f->count - 1 <= idx)
        return 0;
    idx = idx % (f->count - 1);
    next = idx + 1;
    t = (double)(tick % iv) / (double)iv;
    for (i = 0; i < 4; i++)
        q0[i] = (double)(keys[idx].quat[i] << 2) * DAT_00592024;
    for (i = 0; i < 4; i++)
        q1[i] = (double)(keys[next].quat[i] << 2) * DAT_00592024;
    for (i = 0; i < 3; i++)
        p0[i] = (double)keys[idx].pos[i] * DAT_00592024;
    for (i = 0; i < 3; i++)
        p1[i] = (double)keys[next].pos[i] * DAT_00592024;
    quat_lerp_pose(q0, q1, p0, p1, t, qout, out_pos);
    quat_to_mat3(qout, out_matrix);
    return 1;
}

/* fixed-point position lerp between neighbouring keys. The original passes UNINITIALISED stack
   locals as the quaternion inputs (only the position output is meaningful). */
/* 0x41eeb0 */
int anim_eval_pos_orient(void *file, unsigned int flags, int tick, int *out_a, int *out_progress, int *out_length)
{
    AnimFile *f = (AnimFile *)file;
    AnimKey *keys = f->keys;
    int iv = anim_interval(f);
    int idx = tick / iv;
    int next, t;
    int p0[3], p1[3];
    int q0[2] = {0, 0}, q1[2] = {0, 0};   /* uninitialised in the original */
    short qout[4];

    flags &= 2;
    if (flags != 0 && f->count - 1 <= idx)
        return 0;
    idx = idx % (f->count - 1);
    next = idx + 1;
    t = (((tick % iv) << 16) / iv);
    p0[0] = keys[idx].pos[0]; p0[1] = keys[idx].pos[1]; p0[2] = keys[idx].pos[2];
    p1[0] = keys[next].pos[0]; p1[1] = keys[next].pos[1]; p1[2] = keys[next].pos[2];
    quat_fx_lerp_pose(q0, q1, p0, p1, t, qout, out_a);
    *out_progress = tick % (iv * (f->count - 1));
    *out_length = iv * (f->count - 1);
    return 1;
}

/* tick position in the loop and number of key intervals of an instance */
/* 0x41f010 */
void anim_get_progress(int inst, int *out_tick_in_loop, int *out_key_count)
{
    int delta = g_frame_tick - (((AnimInst *)&g_anim_inst))[inst].start_tick;
    AnimFile *f = DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file);
    int iv = anim_interval(f);
    int idx = delta / iv;

    idx = idx % (f->count - 1);
    *out_tick_in_loop = idx;
    *out_key_count = f->count - 1;
}

/* position and matrix of the LAST key. Returns its 'a' argument (original quirk: dead pointer increments). */
/* 0x41f0e0 */
int anim_get_key_transform(void *file, int a, int b, int *out_pos, int *out_mat)
{
    AnimFile *f = (AnimFile *)file;
    int last = f->count - 1;
    (void)b;   /* unused in the original too */
    short q[4];

    memcpy(q, f->keys[last].quat, 8);
    memcpy(out_pos, f->keys[last].pos, 12);
    quat_fx_to_mat3((int *)q, out_mat);
    return a;
}

/* last-key transform of an animation file, optionally mirrored (flags bit0) */
/* 0x41f170 */
int anim_get_key_transform_inst(int inst, int a, int flags, int *out_pos, int *mat)
{
    anim_get_key_transform((((AnimFile * *)&g_anim_files))[inst], a, g_ticks, out_pos, mat);
    if (flags & 1)
        anim_mirror_i(mat);
    return 1;
}

/* evaluate an instance at the current tick; -1 if inactive, 0 if it just finished (and is freed) */
/* 0x41f220 */
int anim_update_instance(int inst, float *out_pos, float *out_mat)
{
    int delta, r;
    CC_F32 float t;

    if (anim_instance_is_active(inst) != 1)
        return -1;
    delta = g_frame_tick - (((AnimInst *)&g_anim_inst))[inst].start_tick;
    r = anim_eval_pose(DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file), (((AnimInst *)&g_anim_inst))[inst].mode, delta, out_pos, out_mat);
    if (r == 0) {
        (((AnimInst *)&g_anim_inst))[inst].start_tick = -1;
        DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file) = NULL;
        return 0;
    }
    if ((((AnimInst *)&g_anim_inst))[inst].flags & 1) {
        t = out_mat[3]; out_mat[3] = out_mat[6]; out_mat[6] = -t;
        t = out_mat[4]; out_mat[4] = out_mat[7]; out_mat[7] = -t;
        t = out_mat[5]; out_mat[5] = out_mat[8]; out_mat[8] = -t;
    }
    return 1;
}

/* 0x41f360 */
int anim_instance_is_active(int inst)
{
    if (DPTR(AnimFile *, (((AnimInst *)&g_anim_inst))[inst].file) == NULL)
        return 0;
    return 1;
}
