/* seg175: per-wheel skid mark emission (skidemit_*): wheel chain state and mark segments. */
#include "nfs4.h"

/* per-wheel emission state: 16 cars x 4 wheels x 0x34 bytes at 0x8ae384 */
typedef struct SkidWheel {
    int   last_time;        /* 0x00 */
    float left[3];          /* 0x04 */
    float right[3];         /* 0x10 */
    float pos[3];           /* 0x1c */
    unsigned char alpha;    /* 0x28 */
    unsigned char pad[3];
    int   active;           /* 0x2c */
    int   pending;          /* 0x30 */
} SkidWheel;


#define SKID_WHEEL(car, wheel) (&(((SkidWheel *)&g_skid_wheels))[((car) & 15) * 4 + (wheel)])

/* ends the wheel's mark chain */
/* 0x539950 */
void skidemit_clear_wheel_chain(unsigned int car, int wheel)
{
    SkidWheel *w = SKID_WHEEL(car, wheel);
    w->active = 0;
    w->pending = 0;
}

/* edge points of a mark ribbon: center -/+ normalize(to-from) x up * half_width */
/* 0x5399b0 */
void skidemit_compute_edge_points(float *center, float *from, float *to, float *up, float *out6, float half_width)
{
    float dir[3], side[3];

    dir[0] = to[0] - from[0];
    dir[1] = to[1] - from[1];
    dir[2] = to[2] - from[2];
    vmath_vec3_normalize(dir);
    vec3_cross(dir, up, side);
    out6[0] = center[0] - side[0] * half_width;
    out6[1] = center[1] - side[1] * half_width;
    out6[2] = center[2] - side[2] * half_width;
    out6[3] = center[0] + side[0] * half_width;
    out6[4] = center[1] + side[1] * half_width;
    out6[5] = center[2] + side[2] * half_width;
}

/* advances the mark chain of one wheel and emits a mark segment when it moved far enough */
/* 0x539a70 */
void skidemit_update_wheel_mark(unsigned int car, int wheel, float *pos, float *up, int force_break, float strength, float half_width, int kind, int sector)
{
    SkidWheel *w = SKID_WHEEL(car, wheel);
    float p[3];
    float edge[6];
    float dist;
    int alpha;
    int dist_i;

    p[0] = pos[0]; p[1] = pos[1]; p[2] = pos[2];
    alpha = cc_fistp(strength * DAT_005a9770);
    alpha = (alpha << 7) >> 16;          /* original shifts through 32 bits: x >> 9 */
    alpha += 15;
    if (alpha < 15) alpha = 15;
    else if (alpha > 143) alpha = 143;

    if (force_break == 0 && g_frame_tick - w->last_time <= 0)
        return;
    w->last_time = g_frame_tick;

    if (w->active == 0) {
        if (force_break != 0)
            return;
        w->active = 1;
        w->left[0] = p[0]; w->left[1] = p[1]; w->left[2] = p[2];
        w->right[0] = p[0]; w->right[1] = p[1]; w->right[2] = p[2];
        w->pos[0] = p[0]; w->pos[1] = p[1]; w->pos[2] = p[2];
        w->pending = 1;
        w->alpha = 0;
        return;
    }

    dist = vmath_vec3_distance(w->pos, p);
    if (dist > 0.25f && dist <= 8.0f) {
        skidemit_compute_edge_points(p, w->pos, p, up, edge, half_width);
        if (w->pending != 0) {
            skidemit_compute_edge_points(w->pos, w->pos, p, up, w->left, half_width);
            w->pending = 0;
        }
        dist_i = cc_fistp(dist * DAT_005a9774);
        skid_add_mark_segment(w->left, edge, w->alpha, alpha, 1, kind, sector, dist_i);
        w->active = 1;
        w->left[0] = edge[0]; w->left[1] = edge[1]; w->left[2] = edge[2];
        w->right[0] = edge[3]; w->right[1] = edge[4]; w->right[2] = edge[5];
        w->pos[0] = p[0]; w->pos[1] = p[1]; w->pos[2] = p[2];
        w->alpha = (unsigned char)alpha;
    }
    if (force_break != 0 || dist > 8.0f)
        w->active = 0;
}

/* clears all wheel state, then runs a load-abort poll (as the original does) */
/* 0x539ca0 */
void skidemit_init_wheel_state(void)
{
    memclear((((SkidWheel *)&g_skid_wheels)), 0xd00);
    main_poll_load_abort();
}

/* clears all wheel state */
/* 0x539cc0 */
void skidemit_reset_wheel_state(void)
{
    memclear((((SkidWheel *)&g_skid_wheels)), 0xd00);
}

/* empty */
/* 0x539ce0 */
void skidemit_noop(void)
{
}
