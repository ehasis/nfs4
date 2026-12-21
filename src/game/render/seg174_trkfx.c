/* seg174: track special effects (trkfx_*): scenery particle emitters, glow queueing for the special object, reset. */
#include "nfs4.h"


#define GLOW_COLOR 0xfffdc762u

/* per-sector pointer table (int words in the data block; layout slot, slots.tsv) */
#define SECTOR_TBL(i)      (((char **)&g_sector_tbl)[i])
/* emitter slot: +0 int, +4 pointer to the emitter definition (layout slot, slots.tsv) */
#define EMITTER_DEF(slot)  (*(char **)PSLOT_DATA((char *)(slot) + 4))   /* slot: in g_emitter_slots (ptr64) */

/* position of the special object's glow: obj[0..2] + obj[6..8]*scale_a*obj[15] + obj[9..11]*scale_b*obj[16] */
static void glow_pos(const float *obj, float *q, const float *ka, const double *kb)
{
    CC_F32 float p[3], a[3], b[3];
    int i;

    for (i = 0; i < 3; i++) {
        p[i] = obj[i];
        a[i] = obj[6 + i];
        b[i] = obj[9 + i];
    }
    a[0] = a[0] * (obj[15] * *ka);
    a[1] = a[1] * (obj[15] * *ka);
    a[2] = a[2] * (obj[15] * *ka);
    b[0] = b[0] * (obj[16] * *kb);
    b[1] = b[1] * (obj[16] * *kb);
    b[2] = b[2] * (obj[16] * *kb);
    p[0] = p[0] + a[0];
    p[1] = p[1] + a[1];
    p[2] = p[2] + a[2];
    p[0] = p[0] + b[0];
    p[1] = p[1] + b[1];
    p[2] = p[2] + b[2];
    q[0] = p[0];
    q[1] = p[1];
    q[2] = p[2];
}

/* spawns up to emitter->+4->+4 particles around the y axis rotated by angle_rev, stops when the pool refuses one */
/* 0x539090 */
void trkfx_spawn_emitter_burst(void *emitter, int *pos, float angle_rev)
{
    int count = *(int *)(EMITTER_DEF(emitter) + 4);
    float axis1[3], axis2[3];
    CC_F32 float c, s;

    c = cos_rev(angle_rev);
    s = sin_rev(angle_rev);
    axis1[0] = c;
    axis1[1] = 0.0f;
    axis1[2] = s;
    axis2[0] = s;
    axis2[1] = 0.0f;
    axis2[2] = c;
    while (--count != -1) {
        if (particle_spawn(EMITTER_DEF(emitter), pos, 1.0f, axis1, axis2, &g_zero_vec) == 0)
            break;
    }
}

/* marks the track sectors of the active camera(s) and spawns bursts for free scenery emitter slots; track 3 also emits the special object's spin particles */
/* 0x539120 */
void trkfx_update_emitters(void)
{
    char *list0, *list1;
    int i, j, k, s, type;

    list0 = &g_skid_cells + (camera_get_sector_index(0) >> 3) * 0x5e8;
    list1 = 0;
    if (g_conntype == 1)
        list1 = &g_skid_cells + (camera_get_sector_index(1) >> 3) * 0x5e8;
    for (i = 0; i <= g_max_sector; i++)
        SECTOR_TBL(i) = 0;
    for (i = 0; i <= g_max_sector; i++) {
        if (list0 != 0 && (s = *(short *)(list0 + i * 4)) != -1 && g_max_sector >= s)
            SECTOR_TBL(s) = (&g_sector_base) + s * 0x5e8;
        if (list1 != 0 && (s = *(short *)(list1 + i * 4)) != -1 && s <= g_max_sector)
            SECTOR_TBL(s) = (&g_sector_base) + s * 0x5e8;
    }
    for (j = 0; j <= g_max_sector; j++) {
        char *sec = SECTOR_TBL(j);

        if (sec == 0)
            continue;
        for (k = 0; k < *(int *)(sec + 0x5c0); k++) {
            char *ents = *(char **)PSLOT_DATA(sec + 0x5c4);   /* sec: a sector of the data block */

            type = *(unsigned short *)(ents + k * 16 + 0xc) - 100;
            if (type >= 0 && type < 6) {
                int *slot = (&g_emitter_slots) + type * 2;

                if (*slot == 0) {
                    float pos[3];
                    CC_F32 float ang;

                    ang = (float)*(unsigned short *)(ents + k * 16 + 0xe) * g_k_angle;
                    pos[0] = (double)*(int *)(ents + k * 16) * g_k_pos;
                    pos[1] = (double)*(int *)(ents + k * 16 + 4) * g_k_pos;
                    pos[2] = (double)*(int *)(ents + k * 16 + 8) * g_k_pos;
                    trkfx_spawn_emitter_burst(slot, (int *)pos, ang);
                }
            }
        }
    }
    if (g_track == 3) {
        float *obj;
        float q[3];

        obj = (float *)(g_moving_objs + 3 * PSIZE(MovingObj));
        if (camera_slot_in_view_list(((int *)obj)[13] >> 3) != 0) {
            glow_pos(obj, q, &g_k_scale_a, &g_k_scale_b);
            particle_emit_random_spin(9, q[0], q[1], q[2]);
        }
        obj = (float *)(g_moving_objs + 7 * PSIZE(MovingObj));
        if (camera_slot_in_view_list(((int *)obj)[13] >> 3) != 0) {
            glow_pos(obj, q, &g_k_scale_a, &g_k_scale_b);
            particle_emit_random_spin(9, q[0], q[1], q[2]);
        }
    }
}

/* queues the billboard and beam glow of the two special-object lights for camera cam (hardware renderer, track 3) */
/* 0x5395c0 */
void trkfx_queue_special_glow(void *cam)
{
    int n;

    if (g_render_mode != 0 && g_track == 3 && g_opt_mir != 0) {
        float *obj;
        float q[3];
        CC_F32 float rf;

        for (n = 0; n < 2; n++) {
            obj = (float *)(g_moving_objs + (n == 0 ? 3 * PSIZE(MovingObj) : 7 * PSIZE(MovingObj)));
            if (camera_slot_in_view_list(((int *)obj)[13] >> 3) != 0) {
                glow_pos(obj, q, &g_k_glow_a, &g_k_glow_b);
                glow_queue_billboard(cam, q[0], q[1], q[2], GLOW_COLOR, 2.0f, 0.0f, 0.0f);
                rf = (float)(g_frame_tick & 0x3f) * g_k_rand;
                glow_queue_beam_polys(cam, q[0], q[1], q[2], obj + 3, GLOW_COLOR, 0x41700000u, 0.5f, 1.75f, rf, 0.0f);
            }
        }
    }
}

/* clears the per-sector table and sets the 4 effect color bytes (0,0,0,0 on track 4, else ff,7f,0,0) */
/* 0x5398c0 */
void trkfx_reset(void)
{
    int i;

    for (i = 0; i <= g_max_sector; i++)
        SECTOR_TBL(i) = 0;
    if (g_track == 4) {
        DAT_005c3246 = 0;
        DAT_005c3245 = 0;
        DAT_005c3244 = 0;
        DAT_005c3247 = 0;
    } else {
        DAT_005c3246 = 0;
        DAT_005c3245 = 0x7f;
        DAT_005c3244 = 0xff;
        DAT_005c3247 = 0;
    }
}

/* empty function */
/* 0x539940 */
void trkfx_noop(void)
{
}
