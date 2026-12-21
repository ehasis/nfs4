/* seg102: force feedback effects (ffb_*): DirectInput FF effect slots driven from car state. */
#include "nfs4.h"
#include <string.h>

/* ---- raw car fields ---- */
#define CI(car, off) (*(int *)((char *)(car) + (off)))
#define CF(car, off) (*(float *)((char *)(car) + (off)))
#define CS(car, off) (*(short *)((char *)(car) + (off)))
#define CB(car, off) (*(unsigned char *)((char *)(car) + (off)))

/* ---- FF state (0xac bytes cleared by ffb_find_device) ---- */
#define FFB_EFF(dev, k) ((&DAT_00741cd4)[(dev) * 4 + (k)])   /* effect handles, 4 per device */
/* joystick table: stride 0x88 */
#define JOY_FLAGS(dev)  (*(unsigned char *)((char *)&g_dev_base + (dev) * 0x88))
#define JOY_NAME(dev)   ((char *)&DAT_007c3e8c + (dev) * 0x88)
#define JOY_GAIN(dev)   (*(int *)((char *)&g_master_val + (dev) * 0x88))
/* the followed car (int in the data block): read and written as a Car * (R09a) */
#define FFB_CAR         (*(Car **)&g_ffb_car)
/* settings (gain values handed to dinput_ff_update_effect by pointer) */

/* effect 1 re-parameterised (type 1, or 3 on a 'Microsoft' device) */
/* 0x4bfcc0 */
void ffb_reset_vibration_effect(void)
{
    int params[6];
    int duration = 0xffffff, delay = 0, mode;

    if (g_ffb_dev != -1) {
        params[0] = 5000;
        params[1] = 0;
        params[2] = 0;
        params[3] = 0x72e4;
        mode = strstr(JOY_NAME(g_ffb_dev), "Microsoft") ? 3 : 1;
        dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 1), mode, NULL, (unsigned int *)&duration, NULL,
                                (unsigned char *)params, &delay, NULL);
    }
}

/* 0x4bfd60 */
void ffb_start_vibration_effect(int gain)
{
    if (g_ffb_dev != -1) {
        ffb_set_gain(gain);
        if (strstr(JOY_NAME(g_ffb_dev), "Microsoft") == NULL)
            dinput_effect_start(FFB_EFF(g_ffb_dev, 1));
    }
}

/* 0x4bfdc0 */
void ffb_unload_vibration_effect(void)
{
    int mode = -1;

    if (g_ffb_dev != -1) {
        dinput_effect_unload(FFB_EFF(g_ffb_dev, 1));
        dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 1), 0, NULL, NULL, NULL, NULL, &mode, NULL);
    }
}

/* 0x4bfe20 */
void ffb_set_gain(int gain)
{
    if (g_ffb_dev != -1)
        dinput_ff_set_gain(0x10, gain);
}

/* clear the FF state, mark all effect handles invalid and pick the first FF-capable joystick */
/* 0x4bfe50 */
int ffb_find_device(void)
{
    int dev, k;

    memclear(&g_ffb_dev, 0xac);
    g_ffb_dev = -1;
    for (dev = 0; dev < 16; dev++)
        for (k = 0; k < 4; k++)
            FFB_EFF(dev, k) = -1;
    if (DAT_007c4720 != 0) {
        for (dev = 0; dev < g_joy_ndev; dev++) {
            if (JOY_FLAGS(dev) & 8) {
                g_ffb_dev = dev;
                return 1;
            }
        }
    }
    return 0;
}

/* create the four effects (types 0, 3, 4, 9) of the FF device */
/* 0x4bff10 */
void ffb_create_effects(void)
{
    int p[23];
    int h;

    if (ffb_find_device() != 0) {
        p[0] = 0;
        p[1] = 10000;
        p[0xd] = 200;
        p[0xe] = 10000;
        p[0xf] = 2;
        p[0x11] = 0;
        p[0x10] = -1;
        p[0x12] = (JOY_FLAGS(g_ffb_dev) & 2) ? 0x5a : 0;
        h = dinput_ff_create_effect(g_ffb_dev, p);
        FFB_EFF(g_ffb_dev, 0) = (short)h;
        p[0] = 3;
        p[1] = 10000;
        p[2] = 0;
        p[3] = 0;
        p[4] = 0x72e4;
        p[0xd] = 0xffffff;
        h = dinput_ff_create_effect(g_ffb_dev, p);
        FFB_EFF(g_ffb_dev, 1) = (short)h;
        p[0] = 4;
        p[1] = 2000;
        p[2] = 0;
        p[3] = 0;
        p[4] = 100000;
        p[0xd] = 0xffffff;
        h = dinput_ff_create_effect(g_ffb_dev, p);
        FFB_EFF(g_ffb_dev, 2) = (short)h;
        p[0] = 9;
        p[1] = 0;
        p[3] = 10000;
        p[2] = 10000;
        p[5] = 10000;
        p[4] = 10000;
        p[6] = 0;
        p[7] = 0;
        p[9] = 10000;
        p[8] = 10000;
        p[0xb] = 10000;
        p[10] = 10000;
        p[0xc] = 0;
        h = dinput_ff_create_effect(g_ffb_dev, p);
        FFB_EFF(g_ffb_dev, 3) = (short)h;
        ffb_set_gain(JOY_GAIN(g_ffb_dev));
    }
}

/* the three stop_all variants are byte-identical in the original */
/* 0x4c00b0 */
void ffb_stop_all_effects_a(void)
{
    if (g_ffb_dev != -1) {
        ffb_stop_vibration_and_condition();
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 2));
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 0));
    }
}

/* 0x4c00f0 */
void ffb_stop_all_effects_b(void)
{
    if (g_ffb_dev != -1) {
        ffb_stop_vibration_and_condition();
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 2));
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 0));
    }
}

/* 0x4c0130 */
void ffb_stop_all_effects_c(void)
{
    if (g_ffb_dev != -1) {
        ffb_stop_vibration_and_condition();
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 2));
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 0));
    }
}

/* 0x4c0170 */
void ffb_pause_retarget_and_stop(void)
{
    if (g_ffb_dev != -1) {
        FFB_CAR = ffb_find_player_car_for_device();
        g_ffb_surface = 1;
        g_ffb_airborne = 0;
        g_ffb_lowpoint = 0;
        ffb_stop_vibration_and_condition();
        if (strstr(JOY_NAME(g_ffb_dev), "Microsoft") == NULL) {
            dinput_effect_stop(FFB_EFF(g_ffb_dev, 2));
            dinput_effect_stop(FFB_EFF(g_ffb_dev, 0));
            return;
        }
        dinput_ff_stop_and_actuators_on(0x10);
    }
}

/* 0x4c0210 */
void ffb_pause_actuators_off(void)
{
    if (g_ffb_dev != -1) {
        if (strstr(JOY_NAME(g_ffb_dev), "Microsoft") == NULL) {
            ffb_stop_vibration_and_condition();
            dinput_effect_stop(FFB_EFF(g_ffb_dev, 2));
            dinput_effect_stop(FFB_EFF(g_ffb_dev, 0));
            return;
        }
        dinput_ff_actuators_off(0x10);
    }
}

/* find which player drives this FF device through the control bindings; sets FFB_CAR */
/* 0x4c0290 */
Car *ffb_find_player_car_for_device(void)
{
    unsigned int *bind;
    unsigned int player = 0xffffffff;
    int i, mode;

    if (g_ffb_dev != -1) {
        mode = g_conntype;
        switch (mode) {
        case 1:
            bind = (unsigned int *)ctrlpreset_get_settings(mode);
            for (i = 0; i < 0x26; i++) {
                if ((signed char)bind[i] == 1 && (bind[i] >> 0x1c) == (unsigned int)g_ffb_dev)
                    player = (i < 0x13) ? ((bind[i] >> 0x1c) ^ g_ffb_dev) : 1;
            }
            break;
        case 0:
        case 2:
        case 3:
        case 4:
            bind = (unsigned int *)ctrlpreset_get_settings(mode);
            for (i = 0; i < 0x13; i++) {
                if ((signed char)bind[i] == 1 && (bind[i] >> 0x1c) == (unsigned int)g_ffb_dev)
                    player = (*(unsigned int *)&g_local_slot2);
            }
            break;
        default:
            break;
        }
    }
    if (player == 0xffffffff)
        FFB_CAR = 0;
    else
        FFB_CAR = ((Car **)&g_car_ptrs_all)[player];
    return FFB_CAR;
}

/* register ffb_update_frame (every 10 ticks) for the current player car */
/* 0x4c03b0 */
void ffb_start_update_callback(void)
{
    int zero = g_net;

    if (g_ffb_dev != -1 && zero == 0) {
        FFB_CAR = ffb_find_player_car_for_device();
        g_ffb_airborne = zero;
        g_ffb_lowpoint = zero;
        g_ffb_surface = 1;
        cblist_insert(g_sim_cblist_a, (void *)ffb_update_frame, FFB_CAR, 10);
        ffb_stop_vibration_and_condition();
    }
}

/* 0x4c0410 */
void ffb_stop_vibration_and_condition(void)
{
    if (g_ffb_dev != -1) {
        ffb_stop_vibration_effect();
        ffb_stop_condition_effect();
        g_ffb_cond_active = 0;
        g_ffb_kick_limit = 0;
        g_ffb_jolt_timer = 0;
    }
}

/* impact kick: direction from the impact vector in the car frame, magnitude/duration from strength */
/* 0x4c0440 */
void ffb_play_collision_kick(Car *car, float x, float y, float z, float strength)
{
    float v[3], m[9];
    CC_F32 float w[3];
    CC_F32 float ang;
    int direction, params[6];
    unsigned int duration, flags;

    (void)y;   /* x, y, z are read together as a Vec3 through &x */
    (void)z;
    flags = CI(car, 0x1c8) & 0xefff0000;
    if (ffb_is_active_for_car(car) == 0)
        return;
    vec3_array_sub(1, &x, (float *)((char *)car + 8), v);
    mat3_transpose((float *)((char *)car + 0x34), m);
    w[0] = v[0] * m[0] + v[1] * m[3] + v[2] * m[6];
    w[1] = v[0] * m[1] + v[1] * m[4] + v[2] * m[7];
    w[2] = v[0] * m[2] + v[1] * m[5] + v[2] * m[8];
    v[0] = w[0];
    v[1] = w[1];
    v[2] = w[2];
    ang = (float)math_atan2(v[0], -v[2]);
    if (ang < 0.0f)
        ang = ang + DAT_00598bf8;
    /* clamp to 0..FEF(0x598bf8) */
    if (!(ang >= 0.0f))
        ang = 0.0f;
    else if (ang > DAT_00598bf8)
        ang = DAT_00598bf8;
    direction = cc_fistp(ang * DAT_00598bfc);
    if (direction < 0)
        direction = 0;
    else if (direction > 0x168)
        direction = 0x168;
    duration = cc_fistp(strength * DAT_00598c00);
    if (duration < 400)
        duration = 400;
    else if (duration > 1000)
        duration = 1000;
    params[0] = cc_fistp(strength) * 1000;
    if (params[0] < 5000)
        params[0] = 5000;
    else if (params[0] > 10000)
        params[0] = 10000;
    if (flags != 0x10000 || (direction = 0, (CI(car, 0x19c) & 0x7fffffff) != 0))
        ffb_play_kick_effect(&direction, &duration, (unsigned char *)params);
}

/* kick when the car hits a track object; the original leaves a stray value in EAX (unused by callers) */
/* 0x4c0630 */
int ffb_play_track_object_hit(Car *car, int mode, int side, int passthrough)
{
    CC_F32 float speed;
    int mag, params[6], direction;
    unsigned int duration;

    if (ffb_is_active_for_car(car) == 0)
        return 0;
    speed = ffb_get_abs_speed_scaled(car);
    mag = (int)speed;
    if (mag == 0)
        return *(int *)&speed;   /* EAX still holds the float bits of the scaled speed */
    duration = 900 - mag * 2;
    if (duration < 200)
        duration = 200;
    params[0] = mag * 0x10 + 7000;
    if (params[0] > 10000)
        params[0] = 10000;
    direction = (side > 0) ? 0x2d : 0x13b;
    if (mode == 0) {
        params[0] >>= 1;
        duration >>= 1;
    }
    if (mode == 2)
        params[0] >>= 1;
    ffb_play_kick_effect(&direction, &duration, (unsigned char *)params);
    return passthrough;
}

/* short jolt on gear change, scaled by rpm */
/* 0x4c0700 */
void ffb_play_gear_shift_jolt(Car *car)
{
    unsigned char prev = g_ffb_lastgear;
    int params[6], direction;
    unsigned int duration;

    if (ffb_is_active_for_car(car) == 0)
        return;
    if (g_ffb_lastgear == 100) {
        g_ffb_lastgear = CB(car, 0x453);
        return;
    }
    if (CI(car, 0x43c) < 0x3dcccccd)
        return;
    g_ffb_lastgear = CB(car, 0x453);
    if (CB(car, 0x453) < 2) {
        if (CB(car, 0x453) == 1)
            return;
        if (CI(car, 0x43c) > 0x3f800000) {
            g_ffb_jolt_timer = 0x20;
            params[0] = 0x1388;
            params[1] = 0;
            params[2] = 0;
            params[3] = 0x9c40;
            dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 1), 1, NULL, NULL, NULL, (unsigned char *)params,
                                    NULL, NULL);
            g_ffb_vib_active = 1;
        }
        return;
    }
    direction = (CB(car, 0x453) < prev) ? 0xb5 : 1;
    if (CI(car, 0x4e0) < 2000) {
        params[0] = 0x1068;
        duration = 100;
    } else if (CI(car, 0x4e0) < 3000) {
        params[0] = 0x1450;
        duration = 150;
    } else if (CI(car, 0x4e0) < 4000) {
        params[0] = 0x1838;
        duration = 200;
    } else {
        params[0] = 0x1c20;
        duration = 250;
    }
    ffb_play_kick_effect(&direction, &duration, (unsigned char *)params);
}

/* *trunc_out = trunc(clamped steering force); *abs_out = |*trunc_out| (helper of the condition updaters) */
/* 0x4c08b0 */
void ffb_trunc_and_abs_pair(Car *car, int *abs_out, int *trunc_out)
{
    float f = CF(car, 0x974);
    CC_F32 float g;

    if (CS(car, 0x1a4) != 0)
        f = DAT_0067613c * CF(car, 0x440) * DAT_00598c08;
    g = -f;
    g = (DAT_00598c10 / DAT_0067613c) * g;
    if (*(int *)&g > 0x461c4000)
        g = 10000.0f;
    else if (g < DAT_00598c14)
        g = -10000.0f;
    *trunc_out = (int)g;
    *abs_out = *trunc_out;
    if (*abs_out < 0)
        *abs_out = -*abs_out;
}

/* condition effect (spring/damper type 9 slot) from the lateral force; used when DAT_007c4714 is set */
/* 0x4c0960 */
void ffb_update_condition_effect_a(Car *car)
{
    int gain, absF = 0, sgnF = 0, jitter = 0, mag = 0, spd, n;
    int params[12];
    CC_F32 float f1;
    CC_F32 float f2, f3, fs;

    gain = (*(int *)&g_ffb_set_cond_a);
    f1 = CF(car, 0x978);
    if (CS(car, 0x1a4) != 0)
        f1 = -CF(car, 0x448) * DAT_00676140 * DAT_00598c18;
    ffb_trunc_and_abs_pair(car, &absF, &sgnF);
    f2 = -f1;
    f2 = (DAT_00598c20 / DAT_00676140) * f2;
    if (*(int *)&f2 > 0x461c4000)
        f2 = 10000.0f;
    else if (f2 < DAT_00598c24)
        f2 = -10000.0f;
    jitter = (int)f2;
    mag = jitter;
    spd = (int)ffb_get_abs_speed_scaled(car) << 5;
    if (spd != 0) {
        f3 = spd * DAT_00598c28 + DAT_00598c2c;
        if (*(int *)&f3 < 0x41a00000)
            f3 = 20.0f;
        n = cc_fistp(f3) - 1;
        fs = CF(car, 0x55c) + CF(car, 0x560);
        if ((*(int *)&fs & 0x7fffffff) != 0)
            jitter += cc_fistp((double)(g_tick_total % n) * (fs * DAT_00598c30) / f3);
        fs = CF(car, 0x558) + CF(car, 0x564);
        if ((*(int *)&fs & 0x7fffffff) != 0)
            jitter -= cc_fistp((double)((g_tick_total + 0x40) % n) * (fs * DAT_00598c30) / f3);
    }
    if (mag < 0)
        mag = -mag;
    if (mag < 0xfa)
        mag = 0xfa;
    else if (mag > 10000)
        mag = 10000;
    mag = (int)(mag - (CF(car, 0x9c0) + CF(car, 0x9bc)) * DAT_00598c20);
    if (mag < -10000)
        mag = -10000;
    if (g_tick_total < g_ffb_kick_limit)
        gain = 0;
    if (JOY_FLAGS(g_ffb_dev) & 2) {
        if ((jitter > 0) == (sgnF > 0))
            jitter += sgnF / 2;
        if ((mag > 0) == (absF > 0))
            mag += absF / 2;
    }
    params[0] = jitter;
    params[1] = mag;
    params[2] = mag;
    params[3] = mag;
    params[4] = mag;
    params[5] = 0;
    params[6] = sgnF;
    params[7] = absF;
    params[8] = absF;
    params[9] = absF;
    params[10] = absF;
    params[11] = 0;
    dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 3), 1, NULL, NULL, &gain, (unsigned char *)params, NULL, NULL);
    g_ffb_cond_active = 1;
}

/* condition effect as above but the offset comes from the surface type; used when DAT_007c4718 is set */
/* 0x4c0cb0 */
void ffb_update_condition_effect_b(Car *car)
{
    int gain, absF = 0, sgnF = 0, x, y = 0, spd, n;
    int params[12];
    CC_F32 float f3, fs;

    gain = (*(int *)&g_ffb_set_cond_b);
    ffb_trunc_and_abs_pair(car, &absF, &sgnF);
    x = 10000;
    switch (g_ffb_surface) {
    case 2:
    case 5:
    case 0xd:
        x = 8000;
        break;
    case 3:
    case 6:
        x = 9000;
        break;
    case 8:
        x = -7500;
        break;
    case 9:
    case 0xf:
        x = -8000;
        break;
    default:
        break;
    }
    if (*(int *)((char *)car->perf + 0x1ec) != 0)
        x += (x < 0) ? 0x5dc : -0x5dc;
    spd = (int)ffb_get_abs_speed_scaled(car) << 5;
    x += (x < 0) ? spd : -spd;
    x = (int)(x - (CF(car, 0x9c0) + CF(car, 0x9bc)) * DAT_00598c34);
    if ((CB(car, 0xa0c) & 3) != 0 && CI(car, 0xa0c) != 3)
        y = (CB(car, 0xa0c) & 1) ? -10000 : 10000;
    if (spd != 0) {
        f3 = spd * DAT_00598c38 + DAT_00598c3c;
        if (*(int *)&f3 < 0x41a00000)
            f3 = 20.0f;
        n = cc_fistp(f3) - 1;
        fs = CF(car, 0x55c) + CF(car, 0x560);
        if ((*(int *)&fs & 0x7fffffff) != 0)
            y += cc_fistp((double)(g_tick_total % n) * (fs * DAT_00598c40) / f3);
        fs = CF(car, 0x558) + CF(car, 0x564);
        if ((*(int *)&fs & 0x7fffffff) != 0)
            y -= cc_fistp((double)((g_tick_total + 0x40) % n) * (fs * DAT_00598c40) / f3);
    }
    if (CI(car, 0xe0) == 1) {
        x -= 1000;
    } else if (CI(car, 0xe0) == 2) {
        x -= 1000;
        if (x > 0)
            x = -x;
    }
    if (x > 10000)
        x = 10000;
    else if (x < -10000)
        x = -10000;
    if (g_tick_total < g_ffb_kick_limit)
        gain = 0;
    if (JOY_FLAGS(g_ffb_dev) & 2) {
        if ((y > 0) == (sgnF > 0))
            y += sgnF / 2;
        if ((x > 0) == (absF > 0))
            x += absF / 2;
    }
    params[0] = y;
    params[1] = x;
    params[2] = x;
    params[3] = x;
    params[4] = x;
    params[5] = 0;
    params[6] = sgnF;
    params[7] = absF;
    params[8] = absF;
    params[9] = absF;
    params[10] = absF;
    params[11] = 0;
    dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 3), 1, NULL, NULL, &gain, (unsigned char *)params, NULL, NULL);
    g_ffb_cond_active = 1;
}

/* engine rpm vibration (periodic effect slot 2) */
/* 0x4c1030 */
void ffb_update_rpm_effect(Car *car)
{
    int rpm = CI(car, 0x4e0);
    int period = 10 + rpm / 0x177;
    int over = rpm - 5000;
    unsigned int mag;
    int params[4];

    if (over < 0)
        over = 0;
    mag = (10 << ((over / 0xb4) & 0x1f)) + 0x6a4;
    if (mag > 5000)
        mag = 5000;
    if (g_damage_mode == 0 || g_damage_mode == 2) {
        mag = (unsigned int)(long long)(CF(car, 0x57c) * DAT_00598c44 + (double)mag);
        if (mag > 10000)
            mag = 10000;
    }
    params[0] = (int)mag;
    params[1] = 0;
    params[2] = 0;
    params[3] = cc_ftoi(DAT_00598c48 / (double)period + DAT_00598c50);
    dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 2), 1, NULL, NULL, &g_ffb_set_rpm, (unsigned char *)params, NULL,
                            NULL);
}

/* road surface vibration: speed bucket -> frequency/magnitude, adjusted by surface type (slot 1) */
/* 0x4c11b0 */
void ffb_update_surface_vibration(Car *car)
{
    CC_F32 float speed;
    int active = 0, type, mag;
    int params[4];

    speed = ffb_get_abs_speed_scaled(car);
    if (*(int *)&speed < 0x40000000) {
        ffb_stop_vibration_effect();
        return;
    }
    if (*(int *)&speed < 0x40a00000) { type = 5; mag = 0x9c4; }
    else if (*(int *)&speed < 0x41200000) { type = 6; mag = 3000; }
    else if (*(int *)&speed < 0x41700000) { type = 7; mag = 0xdac; }
    else if (*(int *)&speed < 0x41a00000) { type = 8; mag = 4000; }
    else if (*(int *)&speed < 0x41f00000) { type = 9; mag = 0x1194; }
    else if (*(int *)&speed < 0x42200000) { type = 10; mag = 5000; }
    else if (*(int *)&speed < 0x42700000) { type = 11; mag = 0x1194; }
    else if (*(int *)&speed < 0x42a00000) { type = 12; mag = 4000; }
    else if (*(int *)&speed < 0x42c80000) { type = 13; mag = 4000; }
    else if (*(int *)&speed < 0x430c0000) { type = 14; mag = 0xdac; }
    else if (*(int *)&speed < 0x432a0000) { type = 15; mag = 0xdac; }
    else if (*(int *)&speed < 0x43480000) { type = 16; mag = 0xdac; }
    else { type = 17; mag = 3000; }
    g_ffb_surface = CI(car, 0x1d8);
    if (CI(car, 0xa0c) != 0)
        g_ffb_surface = 0x12;
    switch (g_ffb_surface) {
    default:
        ffb_stop_vibration_effect();
        break;
    case 2:
        mag -= 500;
        type += 1;
        active = 1;
        break;
    case 3:
        mag -= 1000;
        type -= 2;
        active = 1;
        break;
    case 4:
    case 6:
    case 0xb:
        break;
    case 5:
    case 0xd:
        mag -= 0x5dc;
        type += 4;
        active = 1;
        break;
    case 7:
    case 0xc:
        mag += 2000;
        type -= 5;
        active = 1;
        break;
    case 9:
    case 0xf:
        type -= 3;
        active = 1;
        break;
    case 0x10:
        mag += 1000;
        type += 1;
        active = 1;
        break;
    case 0x12:
        mag += 6000;
        type = ((unsigned int)(type - 5) <= 10) ? type - 5 : 10;
        active = 1;
        break;
    case 0x14:
        mag -= 2000;
        type = ((unsigned int)(type - 5) <= 5) ? type - 5 : 5;
        active = 1;
        break;
    }
    if (active && (g_ffb_vib_active == 0 || g_ffb_vib_type != type || g_ffb_vib_mag != mag)) {
        params[0] = mag;
        params[1] = 0;
        params[2] = 0;
        params[3] = cc_ftoi(DAT_00598c58 / (double)(long long)type + DAT_00598c60);
        dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 1), 1, NULL, NULL, &g_ffb_set_surf, (unsigned char *)params,
                                NULL, NULL);
        g_ffb_vib_active = 1;
    }
    g_ffb_vib_mag = mag;
    g_ffb_vib_type = type;
}

/* 1 only for the followed car, with a device present, not in a menu mode and a nonzero device gain */
/* 0x4c14e0 */
int ffb_is_active_for_car(Car *car)
{
    if (FFB_CAR == 0 || FFB_CAR != car || g_ffb_dev == -1 || g_net != 0 || JOY_GAIN(g_ffb_dev) == 0)
        return 0;
    return 1;
}

/* 0x4c1530 */
void ffb_set_target_car(Car *car)
{
    FFB_CAR = car;
    g_ffb_surface = 1;
    g_ffb_airborne = 0;
    g_ffb_lowpoint = 0;
}

/* periodic callback (every 10 ticks): dispatches the effect updaters for the followed car */
/* 0x4c1570 */
void ffb_update_frame(void)
{
    Car *car = FFB_CAR;
    int params[6], direction;
    unsigned int duration;

    if (ffb_is_active_for_car(car) == 0 || car != FFB_CAR)
        return;
    if (g_net > 1 && g_playback_speed != 2) {
        ffb_stop_vibration_effect();
        ffb_stop_condition_effect();
        return;
    }
    if (0.0f > CF(car, 0xdc)) {
        if (g_ffb_lowpoint != 0)
            return;
        ffb_stop_vibration_effect();
        ffb_stop_condition_effect();
        g_ffb_lowpoint = 1;
        return;
    }
    g_ffb_lowpoint = 0;
    if (CS(car, 0x1a4) != 0) {
        ffb_stop_vibration_effect();
        ffb_stop_condition_effect();
        g_ffb_airborne = 1;
        return;
    }
    if (g_ffb_airborne != 0) {
        if ((CI(car, 0x19c) & 0x7fffffff) != 0) {
            params[0] = 10000;
            duration = 500;
            direction = (g_tick_total & 1) ? 0x2d : 0x13b;
            ffb_play_kick_effect(&direction, &duration, (unsigned char *)params);
            g_ffb_kick_cd = 2;
        }
        g_ffb_airborne = 0;
    }
    if (g_ffb_jolt_timer != 0) {
        g_ffb_jolt_timer = g_ffb_jolt_timer - 1;
        if (g_ffb_jolt_timer == 0)
            ffb_stop_vibration_effect();
    }
    if (g_ffb_airborne == 0 && g_ffb_lowpoint == 0 && g_ffb_set_surf != 0)
        ffb_update_surface_vibration(car);
    if (g_ffb_kick_cd > 0) {
        g_ffb_kick_cd = g_ffb_kick_cd - 1;
    } else {
        if ((*(int *)&g_ffb_set_cond_a) != 0)
            ffb_update_condition_effect_a(car);
        else if ((*(int *)&g_ffb_set_cond_b) != 0)
            ffb_update_condition_effect_b(car);
        g_ffb_kick_cd = 0;
    }
    if (g_ffb_set_rpm != 0)
        ffb_update_rpm_effect(car);
}

/* 0x4c1740 */
void ffb_actuators_off(void)
{
    if (g_ffb_dev != -1)
        dinput_ff_actuators_off(0x10);
}

/* play a one-shot kick on effect slot 0; rate limited, direction mirrored for non-Microsoft FF wheels */
/* 0x4c1760 */
void ffb_play_kick_effect(int *direction, unsigned int *duration, unsigned char *params)
{
    if (g_ffb_set_kick != 0 && g_tick_total >= g_ffb_kick_limit) {
        g_ffb_kick_limit = ((int)*duration >> 3) + g_tick_total;
        if (JOY_FLAGS(g_ffb_dev) & 2) {
            if (*direction == 0 || *direction == 0x168 || *direction == 0xb4)
                *direction = (g_tick_total & 1) ? 0x5a : 0x10e;
            else if (*direction > 0 && *direction < 0xb4)
                *direction = 0x5a;
            else
                *direction = 0x10e;
        }
        dinput_ff_update_effect(FFB_EFF(g_ffb_dev, 0), 1, direction, duration, &g_ffb_set_kick, params, NULL, NULL);
    }
}

/* 0x4c1850 */
void ffb_stop_vibration_effect(void)
{
    if (g_ffb_vib_active != 0)
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 1));
    g_ffb_vib_type = 0;
    g_ffb_vib_mag = 0;
    g_ffb_vib_active = 0;
}

/* 0x4c1890 */
void ffb_stop_condition_effect(void)
{
    if (g_ffb_cond_active != 0)
        dinput_effect_stop(FFB_EFF(g_ffb_dev, 3));
    g_ffb_cond_active = 0;
}

/* |speed| (car+0x43c or +0x19c depending on a mode flag) times a constant */
/* 0x4c18c0 */
float ffb_get_abs_speed_scaled(Car *car)
{
    CC_F32 float v;

    if (g_local_slot < g_ai_car_base)
        v = CF(car, 0x43c);
    else
        v = CF(car, 0x19c);
    if (v < 0.0f)
        v = -v;
    v = v * DAT_00598c68;
    return v;
}
