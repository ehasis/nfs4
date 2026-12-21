/* seg194: 3x3 matrix builders (rotation about X/Y/Z, axis-angle); angles in revolutions. */
#include "nfs4.h"
#include <string.h>


/* rotation about X: [1 0 0; 0 c s; 0 -s c] */
/* 0x546c50 */
void mat3_make_rot_x(float *m, float turns)
{
    float s, c;
    sincos_rev(&turns, &s, &c);
    m[0] = 1.0f; m[1] = 0.0f; m[2] = 0.0f;
    m[3] = 0.0f; m[4] = c;    m[5] = s;
    m[6] = 0.0f; m[7] = -s;   m[8] = c;
}

/* rotation about Y: [c 0 -s; 0 1 0; s 0 c] */
/* 0x546cb0 */
void mat3_make_rot_y(float *m, float turns)
{
    float s, c;
    sincos_rev(&turns, &s, &c);
    m[1] = 0.0f; m[0] = c;    m[3] = 0.0f;
    m[4] = 1.0f; m[5] = 0.0f; m[2] = -s;
    m[7] = 0.0f; m[6] = s;    m[8] = c;
}

/* rotation about Z: [c s 0; -s c 0; 0 0 1] */
/* 0x546d10 */
void mat3_make_rot_z(float *m, float turns)
{
    float s, c;
    sincos_rev(&turns, &s, &c);
    m[0] = c;    m[1] = s;    m[2] = 0.0f;
    m[3] = -s;   m[4] = c;    m[5] = 0.0f;
    m[6] = 0.0f; m[7] = 0.0f; m[8] = 1.0f;
}

/* Rodrigues rotation matrix for a (normalized here) axis; zero angle (+-0) gives identity.
   The t*axis products stay unrounded in x87 (except tx, which the original stores as a float). */
/* 0x546d70 */
void mat3_make_axis_angle(float *axis, float turns, float *dst)
{
    float s, c, n[3];
    CC_F32 float tx;
    float angle = turns;

    if ((*(unsigned int *)&angle & 0x7fffffffu) == 0) {
        memcpy(dst, (&g_identity3), 9 * sizeof(float));
        return;
    }
    sincos_rev(&angle, &s, &c);
    vec3_normalize(axis, n);
    tx = (1.0f - c) * n[0];
    dst[0] = (1.0f - c) * n[0] * n[0] + c;
    dst[1] = tx * n[1] + s * n[2];
    dst[2] = tx * n[2] - s * n[1];
    dst[3] = (1.0f - c) * n[1] * n[0] - s * n[2];
    dst[4] = (1.0f - c) * n[1] * n[1] + c;
    dst[5] = (1.0f - c) * n[1] * n[2] + s * n[0];
    dst[6] = (1.0f - c) * n[2] * n[0] + s * n[1];
    dst[7] = (1.0f - c) * n[2] * n[1] - s * n[0];
    dst[8] = (1.0f - c) * n[2] * n[2] + c;
}
