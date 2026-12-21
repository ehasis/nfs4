/* seg104: ghost car recording/playback (ghost_*): packs car samples (position/rotation) into 18-byte
   records, unpacks and interpolates them, loads/saves the ghost file. */
#include "nfs4.h"
#include <stdio.h>




/* writes the ghost buffer to a file; always returns 0 */
/* 0x4c62f0 */
int ghost_save_file(char *path)
{
    int last;

    if (path != NULL && g_conntype == 0) {
        last = g_last_rec;
        if (g_trackmode != 1 && g_trackmode != 4 && g_trackmode != 2) {
            if (gamedata_config_ids_from_indices((int *)(&g_rec_buf)))
                file_save_buffer(path, (&g_rec_buf), last * 18 + 0x18a8);
        }
    }
    return 0;
}

/* rotation matrix (9 ints) -> quaternion stored at rec+10 */
/* 0x4c6360 */
void ghost_pack_rotation(void *rec, int *mat)
{
    quat_fx_from_mat3(mat, (short *)((char *)rec + 10));
}

/* record -> position: node position (fixed point, rounded) + 16.8 deltas */
/* 0x4c6380 */
Vec3i ghost_unpack_position(short *rec)
{
    Vec3i r;
    float *np;
    int bx, by, bz;

    np = (float *)((char *)g_track_nodes + rec[1] * 84);
    bx = cc_fistp(np[0] * g_k_node_fix);
    np = (float *)((char *)g_track_nodes + rec[1] * 84);
    by = cc_fistp(np[1] * g_k_node_fix);
    np = (float *)((char *)g_track_nodes + rec[1] * 84);
    bz = cc_fistp(np[2] * g_k_node_fix);
    r.x = bx + (rec[2] << 8);
    r.y = by + (rec[3] << 8);
    r.z = bz + (rec[4] << 8);
    return r;
}

/* stores node, flags and the position relative to the node as 16.8 deltas */
/* 0x4c6480 */
void ghost_pack_position(short *rec, float x, float y, float z, int node, short flags)
{
    float base[3];

    memcpy(base, (char *)g_track_nodes + node * 84, 12);
    x = x - base[0];
    y = y - base[1];
    z = z - base[2];
    rec[1] = (short)node;
    rec[0] = flags;
    rec[2] = (short)(cc_fistp(x * g_k_delta_fix) >> 8);
    rec[3] = (short)(cc_fistp(y * g_k_delta_fix) >> 8);
    rec[4] = (short)(cc_fistp(z * g_k_delta_fix) >> 8);
}

/* interpolates position and rotation between records a and b (t in 1/0x10000ths) */
/* 0x4c6540 */
void ghost_interpolate_poses(int *a, int *b, int t, int *out_pos, int *out_rot)
{
    Vec3i pa, pb;
    short q[4];

    pa = ghost_unpack_position((short *)a);
    pb = ghost_unpack_position((short *)b);
    quat_fx_lerp_pose((int *)((char *)a + 10), (int *)((char *)b + 10), (int *)&pa, (int *)&pb, t, q, out_pos);
    quat_fx_to_mat3((int *)q, out_rot);
}

/* recorded sample idx, NULL when out of range */
/* 0x4c65a0 */
unsigned char *ghost_get_record_ptr(int idx)
{
    if (idx >= 0x3840)
        return 0;
    return (&g_rec_array) + idx * 18;
}

/* loaded sample idx, clamped to the last-but-one record */
/* 0x4c65e0 */
unsigned char *ghost_get_loaded_record_ptr(int idx)
{
    int i;

    if (g_loaded_count - 1 > idx)
        i = idx;
    else
        i = g_loaded_count - 2;
    return (&g_loaded_array) + i * 18;
}

/* clears the ghost buffer and restores the header backup */
/* 0x4c6620 */
void ghost_reset_buffers(void)
{
    if (g_net == 0) {
        memclear((&g_rec_buf), 0x40d28);
        memcpy((&g_rec_buf), (((unsigned char *)&g_backup_hdr)), 0x629 * 4);
    }
}

/* saves to "<dir 1>ghost.gst" if saving is enabled */
/* 0x4c6660 */
void ghost_save_default_file(void)
{
    char path[256];

    if (g_net == 0 && g_be8 != 0) {
        sprintf(path, "%sghost.gst", main_get_dir_string(1));
        ghost_save_file(path);
    }
}

/* seeks to arg and writes header + loaded records */
/* 0x4c66b0 */
void ghost_write_to_stream(void *fh, int arg)
{
    if (fh != 0) {
        fseek(fh, arg, 0);
        fwrite((&g_loaded_hdr), g_loaded_count * 18 + 0x18a8, 1, fh);
    }
}

/* reads header + loaded records from an open handle */
/* 0x4c6700 */
void ghost_read_from_stream(int fh)
{
    if (fh != 0) {
        file_read(fh, (&g_loaded_hdr), 0x18a8);
        file_read(fh, (&g_loaded_array), g_loaded_count * 18);
        g_loaded_flag = 1;
    }
}

/* 0x4c6760 */
void *ghost_return_arg(void *x)
{
    return x;
}

/* loads a ghost file into the loaded buffers; returns 1 on success */
/* 0x4c6780 */
int ghost_load_file(char *path)
{
    unsigned char keep[0x3c7 * 4];

    memcpy(keep, (((unsigned char *)&g_lang)), sizeof(keep));
    if (!file_exists(path) || (unsigned int)file_get_size_a(path) > 0x40d28)
        return 0;
    memclear((&g_loaded_hdr), 0x40d28);
    file_read_whole(path, (&g_loaded_hdr));
    if (!gamedata_config_validate_racer_ids((int *)(&g_loaded_hdr)))
        return 0;
    memcpy((((unsigned char *)&g_backup_hdr)), (&g_loaded_hdr), 0x629 * 4);
    memcpy((((unsigned char *)&g_lang)), keep, sizeof(keep));
    g_loaded_flag = 1;
    return 1;
}

/* 0x4c6830 */
int ghost_clear_loaded_flag(void)
{
    g_loaded_flag = 0;
    return 0;
}

/* records one sample (position, flags, rotation) of the car every 8 ticks */
/* 0x4c6850 */
void ghost_record_car_sample(void *car)
{
    int idx;
    unsigned char *rec, *prev;
    float pos[3];
    int mat[9];
    int i;
    char *c = (char *)car;

    if (g_net == 0) {
        idx = g_frame_tick / 8;
        rec = ghost_get_record_ptr(idx);
        if (rec != NULL) {
            memcpy(pos, c + 8, 12);
            ghost_pack_position((short *)rec, pos[0], pos[1], pos[2], *(int *)(c + 0xf8), (short)*(int *)(c + 0xf4));
            for (i = 0; i < 9; i++)
                mat[i] = cc_fistp(*(float *)(c + 0x34 + i * 4) * g_k_mat_fix);
            ghost_pack_rotation(rec, mat);
            prev = ghost_get_record_ptr(idx - 1);
            if (prev != NULL)
                quat_fx_flip_to_shortest((int *)(prev + 10), (int *)(rec + 10));
            g_last_rec = idx;
        }
    }
}

/* playback pose at the current tick; 0 if no ghost is loaded */
/* 0x4c69f0 */
int ghost_get_interpolated_pose(int *out_pos, void *out_rot)
{
    int idx = g_frame_tick / 8;
    int one = g_loaded_flag;
    unsigned char *a, *b;

    if (one != 1)
        return 0;
    a = ghost_get_loaded_record_ptr(idx);
    b = ghost_get_loaded_record_ptr(idx + one);
    ghost_interpolate_poses((int *)a, (int *)b, (g_frame_tick & 7) << 13, out_pos, (int *)out_rot);
    return 1;
}

/* velocity vector between the current and the next loaded record; also outputs flags/node */
/* 0x4c6a70 */
Vec3f ghost_get_velocity_dir(short *flags_out, short *node_out)
{
    int idx = g_frame_tick / 8;
    short *a = (short *)ghost_get_loaded_record_ptr(idx);
    short *b = (short *)ghost_get_loaded_record_ptr(idx + 1);
    Vec3f v;

    if (flags_out != NULL)
        *flags_out = a[1];
    if (node_out != NULL)
        *node_out = a[0];
    if (a == b) {
        memcpy(&v, (&g_zero_vec), 12);
    } else {
        Vec3i p0, p1;
        CC_F32 float x0, y0, z0, x1, y1, z1;

        p0 = ghost_unpack_position(a);
        x0 = p0.x * g_k_fix_to_f;
        p0 = ghost_unpack_position(a);
        y0 = p0.y * g_k_fix_to_f;
        p0 = ghost_unpack_position(a);
        z0 = p0.z * g_k_fix_to_f;
        p1 = ghost_unpack_position(b);
        x1 = p1.x * g_k_fix_to_f;
        p1 = ghost_unpack_position(b);
        y1 = p1.y * g_k_fix_to_f;
        p1 = ghost_unpack_position(b);
        z1 = p1.z * g_k_fix_to_f;
        v.x = (x1 - x0) * g_k_vel_scale;
        v.y = (y1 - y0) * g_k_vel_scale;
        v.z = (z1 - z0) * g_k_vel_scale;
    }
    return v;
}
