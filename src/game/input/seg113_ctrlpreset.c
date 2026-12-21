/* seg113: controller presets (ctrlpreset_*: default bindings per detected game controller) and the
   unused panorama_* helpers. A settings block is 19 dwords (0x4c bytes) of control bindings
   (player<<28 | code); settings live in 0x7c4724 (one player) or 0x7c4770/0x7c47bc (two players).
   The device slots (0x88 bytes each from 0x7c3e88) hold: +0 type, +4 name, +0x38 button bits,
   +0x39 more button bits, +0x40 has-axes flag. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define DEV_PTR(i)      ((unsigned char *)&g_dev_base + (i) * 0x88)
#define DEV_TYPE(i)     (*(unsigned int *)DEV_PTR(i))
#define DEV_FLAGS(i)    (DEV_PTR(i)[0x38])
#define DEV_FLAGS2(i)   (DEV_PTR(i)[0x39])
#define DEV_AXES(i)     (*(int *)(DEV_PTR(i) + 0x40))


typedef void (*preset_fn)(int, int);

/* sprintf dir/format, load the file, 4 named textures into the panorama texture table (dead code) */
/* 0x4df910 */
void panorama_load_textures(int index)
{
    char path[260];
    short *fsh;
    int i;

    sprintf(path, &DAT_00599d34, main_get_dir_string(0xb), index);
    fsh = file_load_alloc(path, 0x10);
    for (i = 0; i < 4; i++) {
        sprintf(path, &DAT_00599d39, i);
        texture_load_named_texture(fsh, path, 0x100, (&g_pano_tex) + i * 0xc, 3);
    }
    mem_free(fsh);
}

/* clip outcode of one projected vertex (z bits at +0xc, y at +4, x at +0, compared as int bit patterns) */
static unsigned char pano_outcode(unsigned int *v)
{
    int zb = (int)v[3], yb = (int)v[1], xb = (int)v[0];
    unsigned char code;

    if ((zb & 0x80000000) != 0 || zb >= g_clip_zmax)
        return 0x10;
    code = 0;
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

/* draws a 4x1 strip of 16x16 grids of 16px quads with a spherical projection around the centre of
   the rect (x,y,w,h); scroll_y clamped to +-0x20, zoom to >= 1 (dead code: no callers) */
/* 0x4df9c0 */
void panorama_draw(int x, int y, int w, int h, int *scroll_x, int *scroll_y, float *zoom)
{
    CC_F32 float k = 181.56029f;           /* 0x43358f6f */
    CC_F32 float sq = k * k;
    float cx = (float)(w / 2 + x);
    float cy = (float)(h / 2 + y);
    CC_F32 float zz;
    int cl_x, cl_y, cl_w, cl_h;
    int a, b, tx, ty, px, py, bx, by;
    unsigned int *v0 = &DAT_005bc898;
    unsigned int *v1 = &DAT_005bc8b8;
    unsigned int *v2 = &DAT_005bc8d8;
    unsigned int *v3 = &DAT_005bc8f8;

    screen_get_clip_rect(&cl_x, &cl_y, &cl_w, &cl_h);
    screen_set_clip_rect(x, y, w, h);
    if (*zoom < 1.0f)
        *zoom = 1.0f;
    zz = *zoom;
    zz = (float)w * DAT_00599d40 * zz;
    if (*scroll_y > 0x20)
        *scroll_y = 0x20;
    else if (*scroll_y < -0x20)
        *scroll_y = -0x20;
    for (a = 0; a < 1; a++) {
        by = a * 0x100 + *scroll_y - 0x80;
        for (b = 0; b < 4; b++) {
            bx = ((b * 0x100 + *scroll_x) & 0x3ff) - 0x180;
            for (ty = 0; ty < 0x10; ty++) {
                py = by + ty * 0x10;
                if (py < -0x70 || py > 0x60)
                    continue;
                for (tx = 0; tx < 0x10; tx++) {
                    CC_F32 float fx, fx1, fy, fy1, d0, d1, u, v, ua, va;
                    px = bx + tx * 0x10;
                    if (px < -0x90 || px > 0x80)
                        continue;
                    fx = (float)px;
                    fx1 = (float)(px + 0x10);
                    fy = (float)py;
                    fy1 = (float)(py + 0x10);
                    d0 = (float)math_fpass(sq - fx * fx);
                    d1 = (float)math_fpass(sq - fx1 * fx1);
                    (*(float *)&DAT_005bc898) = fx * k / d0 * zz + cx;
                    DAT_005bc89c = fy * k / d0 * zz + cy;
                    (*(float *)&DAT_005bc8b8) = fx1 * k / d1 * zz + cx;
                    DAT_005bc8bc = fy * k / d1 * zz + cy;
                    (*(float *)&DAT_005bc8d8) = fx1 * k / d1 * zz + cx;
                    DAT_005bc8dc = fy1 * k / d1 * zz + cy;
                    (*(float *)&DAT_005bc8f8) = fx * k / d0 * zz + cx;
                    DAT_005bc8fc = fy1 * k / d0 * zz + cy;
                    /* texture coords: step is the double at 0x599d44 (x87 intermediates unrounded) */
                    u = (float)(tx * DAT_00599d44);
                    DAT_005bc8b0 = u;
                    ua = (float)(u + DAT_00599d44);
                    v = (float)(ty * DAT_00599d44);
                    va = (float)(ty * DAT_00599d44 + DAT_00599d44);
                    DAT_005bc910 = u;
                    DAT_005bc8d0 = ua;
                    DAT_005bc8b4 = v;
                    DAT_005bc8d4 = v;
                    DAT_005bc8f0 = ua;
                    DAT_005bc8f4 = va;
                    DAT_005bc914 = va;
                    render_setstate(1, *(int *)((char *)&DAT_0081acc4 + (a * 4 + b) * 0xc));
                    *(unsigned char *)((char *)v0 + 0x14) = pano_outcode(v0);
                    *(unsigned char *)((char *)v1 + 0x14) = pano_outcode(v1);
                    *(unsigned char *)((char *)v2 + 0x14) = pano_outcode(v2);
                    *(unsigned char *)((char *)v3 + 0x14) = pano_outcode(v3);
                    clip_draw_quad(v0, v1, v2, v3);
                }
            }
        }
    }
    screen_set_clip_rect(cl_x, cl_y, cl_w, cl_h);
}

/* pointer to the 0x4c-byte binding set of the (one/two player) mode */
/* 0x4e0330 */
void *ctrlpreset_get_settings(int two_player)
{
    if (two_player == 1)
        return (&g_settings_2p);
    return (&g_settings_1p);
}

/* for each player: no device -> keyboard defaults; else named preset, else generic by device type */
/* 0x4e0360 */
void ctrlpreset_apply_defaults_for_devices(int two_player)
{
    int i;
    int count = (two_player == 1) ? 2 : 1;

    for (i = 0; i < count; i++) {
        if (DEV_TYPE(i) == 0) {
            ctrlpreset_load_default_keyboard(two_player, i == 0 ? 2 : 1);
            if (two_player == 1)
                return;
        } else if (ctrlpreset_apply_named_device(two_player, i) == 0) {
            unsigned int type = DEV_TYPE(i);
            if (type < 2)
                ctrlpreset_apply_generic_caps_c(two_player, i);
            else if (type < 3)
                ctrlpreset_apply_generic_caps_b(two_player, i);
            else if (type == 4)
                ctrlpreset_apply_generic_caps_a(two_player, i);
            else
                ctrlpreset_apply_generic_caps_c(two_player, i);
        }
    }
}

/* copy a binding set into the settings: one player 0x4c; two players slot 0/1 = 0x4c, else 0x98 */
/* 0x4e0450 */
void ctrlpreset_store_settings(int two_player, void *src, unsigned int player)
{
    void *dst;
    unsigned int n;

    if (two_player == 1) {
        if (player == 0) {
            bcopy(src, (&g_settings_2p), 0x4c);
            return;
        }
        if (player < 2) {
            n = 0x4c;
            dst = (&g_settings_2p_b);
        } else {
            n = 0x98;
            dst = (&g_settings_2p);
        }
    } else {
        n = 0x4c;
        dst = (&g_settings_1p);
    }
    bcopy(src, dst, n);
}

/* resets the settings to the keyboard defaults (original behaviour), then copies them out */
/* 0x4e04d0 */
void ctrlpreset_get_settings_copy(int two_player, void *dst, unsigned int player)
{
    void *src;
    unsigned int n;

    ctrlpreset_load_default_keyboard(two_player, player);
    if (two_player == 1) {
        if (player == 0) {
            bcopy((&g_settings_2p), dst, 0x4c);
            return;
        }
        if (player < 2) {
            n = 0x4c;
            src = (&g_settings_2p_b);
        } else {
            n = 0x98;
            src = (&g_settings_2p);
        }
    } else {
        n = 0x4c;
        src = (&g_settings_1p);
    }
    bcopy(src, dst, n);
}

/* find the first of 14 known device names in the slot name; apply its preset */
/* 0x4e0550 */
int ctrlpreset_apply_named_device(int two_player, int slot)
{
    int i;

    for (i = 0; i < 14; i++) {
        if (strstr((char *)DEV_PTR(slot) + 4, ((char **)&g_named_tbl)[i * 2]) != NULL) {
            ((preset_fn *)&g_named_tbl)[i * 2 + 1](two_player, slot);
            return 1;
        }
    }
    return 0;
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e05d0 */
void ctrlpreset_apply_device_a(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x102;
    s[4] = pl + 0x202;
    s[5] = pl + 0x702;
    s[6] = pl + 0x602;
    s[7] = pl + 0x302;
    s[8] = pl + 0x402;
    s[10] = pl + 0x902;
    s[11] = pl + 0x802;
    s[12] = pl + 0x502;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e06c0 */
void ctrlpreset_apply_device_b(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x17f0001;
    s[3] = pl + 0x180ff01;
    s[4] = pl + 0x2;
    s[5] = pl + 0x502;
    s[6] = pl + 0x202;
    s[7] = pl + 0x102;
    s[8] = pl + 0x402;
    s[10] = pl + 0x302;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0790 */
void ctrlpreset_apply_device_c(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x102;
    s[4] = pl + 0x902;
    s[5] = pl + 0x202;
    s[6] = pl + 0x302;
    s[8] = pl + 0x602;
    s[10] = pl + 0x402;
    s[12] = pl + 0x502;
    s[9] = pl + 0x503;
    s[13] = pl + 0x703;
    s[14] = pl + 0x303;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0890 */
void ctrlpreset_apply_device_d(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x102;
    s[4] = pl + 0x202;
    s[5] = pl + 0x502;
    s[6] = pl + 0x402;
    s[7] = pl + 0x302;
    s[8] = pl + 0x702;
    s[10] = pl + 0x902;
    s[11] = pl + 0x802;
    s[12] = pl + 0x602;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0980 */
void ctrlpreset_apply_device_e(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x102;
    s[4] = pl + 0x902;
    s[5] = pl + 0x280ff01;
    s[6] = pl + 0x27f0001;
    s[7] = pl + 0xa02;
    s[8] = pl + 0x302;
    s[10] = pl + 0x502;
    s[11] = pl + 0x402;
    s[12] = pl + 0x802;
    s[13] = pl + 0x57f0001;
    s[14] = pl + 0x580ff01;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0a90 */
void ctrlpreset_apply_device_f(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x202;
    s[5] = pl + 0x402;
    s[6] = pl + 0x502;
    s[8] = pl + 0x302;
    s[9] = pl + 0x503;
    s[13] = pl + 0x703;
    s[14] = pl + 0x303;
    s[10] = pl + 0x102;
    s[11] = pl + 0x602;
    s[12] = pl + 0x103;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0b90 */
void ctrlpreset_apply_device_g(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x27f0001;
    s[3] = pl + 0x280ff01;
    s[4] = pl + 0x2;
    s[5] = pl + 0x102;
    s[6] = pl + 0x302;
    s[7] = pl + 0x202;
    s[8] = pl + 0x802;
    s[9] = pl + 0x402;
    s[10] = pl + 0x702;
    s[11] = pl + 0x602;
    s[12] = pl + 0x502;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0c90 */
void ctrlpreset_apply_device_h(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x202;
    s[4] = pl + 0x102;
    s[10] = pl + 0x302;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0d30 */
void ctrlpreset_apply_device_i(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x17f0001;
    s[3] = pl + 0x2;
    s[4] = pl + 0x180ff01;
    s[5] = pl + 0x602;
    s[6] = pl + 0x702;
    s[7] = pl + 0x402;
    s[8] = pl + 0x102;
    s[9] = pl + 0x302;
    s[10] = pl + 0x202;
    s[12] = pl + 0x502;
    s[13] = pl + 0x802;
    s[14] = pl + 0x902;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0e40 */
void ctrlpreset_apply_device_j(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2;
    s[3] = pl + 0x302;
    s[4] = pl + 0x202;
    s[5] = pl + 0x402;
    s[6] = pl + 0x702;
    s[8] = pl + 0x502;
    s[10] = pl + 0x102;
    s[11] = pl + 0x602;
    s[9] = pl + 0x503;
    s[13] = pl + 0x703;
    s[14] = pl + 0x303;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e0f40 */
void ctrlpreset_apply_device_k(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x17f0001;
    s[3] = pl + 0x180ff01;
    s[4] = pl + 0x2;
    s[5] = pl + 0x702;
    s[6] = pl + 0x602;
    s[8] = pl + 0x102;
    s[9] = pl + 0x302;
    s[10] = pl + 0x202;
    s[11] = pl + 0x402;
    s[12] = pl + 0x502;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e1030 */
void ctrlpreset_apply_device_l(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x17f0001;
    s[3] = pl + 0x180ff01;
    s[4] = pl + 0x302;
    if (DEV_FLAGS(player) & 0x20)
        s[5] = pl + 0x502;
    if (DEV_FLAGS(player) & 0x10)
        s[6] = pl + 0x402;
    s[8] = pl + 0x102;
    s[10] = pl + 0x2;
    s[9] = pl + 0x202;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e1130 */
void ctrlpreset_apply_device_m(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    if (DEV_AXES(player) != 0) {
        s[0] = pl + 0x80ff01;
        s[1] = pl + 0x7f0001;
    }
    if (DEV_AXES(player) != 0) {
        s[2] = pl + 0x17f0001;
        s[3] = pl + 0x180ff01;
        s[5] = pl + 0x2;
        s[6] = pl + 0x102;
    } else {
        s[2] = pl + 0x2;
        s[3] = pl + 0x102;
    }
    if (DEV_FLAGS(player) & 0x8)
        s[4] = pl + 0x302;
    if (DEV_FLAGS(player) & 0x4)
        s[10] = pl + 0x202;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* per-controller preset: overwrite binding dwords (player<<28 | code) of the current settings */
/* 0x4e1250 */
void ctrlpreset_apply_device_n(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    s[0] = pl + 0x80ff01;
    s[1] = pl + 0x7f0001;
    s[2] = pl + 0x2ff0001;
    s[3] = pl + 0x2;
    s[4] = pl + 0x202;
    s[7] = pl + 0x102;
    s[8] = pl + 0x302;
    s[9] = pl + 0x503;
    s[13] = pl + 0x703;
    s[14] = pl + 0x303;
    s[10] = pl + 0x802;
    s[12] = pl + 0x602;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* load the default keyboard bindings (one player: 19 dwords; two players: 2 x 19, player 2 = both) */
/* 0x4e1340 */
void ctrlpreset_load_default_keyboard(int two_player, unsigned int player)
{
    unsigned int one[19];
    unsigned int two[38];
    int i;

    for (i = 0; i < 19; i++)
        one[i] = (&g_default_1p)[i];
    for (i = 0; i < 38; i++)
        two[i] = (&g_default_2p)[i];
    if (two_player == 1) {
        if (player == 2)
            ctrlpreset_store_settings(1, two, player);
        else
            ctrlpreset_store_settings(1, two + player * 19, player);
    } else {
        ctrlpreset_store_settings(two_player, one, 0);
    }
}

/* bindings from the device capability bits (type 4 devices) */
/* 0x4e13d0 */
void ctrlpreset_apply_generic_caps_a(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    if (DEV_AXES(player) != 0) {
        s[0] = pl + 0x80ff01;
        s[1] = pl + 0x7f0001;
    }
    if (DEV_FLAGS(player) & 1)
        s[2] = pl + 0x2;
    if (DEV_FLAGS(player) & 2)
        s[3] = pl + 0x102;
    if (DEV_FLAGS(player) & 4)
        s[10] = pl + 0x202;
    if (DEV_FLAGS(player) & 8)
        s[12] = pl + 0x302;
    if (DEV_FLAGS(player) & 0x10)
        s[8] = pl + 0x402;
    if (DEV_FLAGS(player) & 0x20)
        s[4] = pl + 0x502;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* bindings from the device capability bits, with extra axes (type 2 devices) */
/* 0x4e1510 */
void ctrlpreset_apply_generic_caps_b(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    if (DEV_AXES(player) != 0) {
        s[0] = pl + 0x80ff01;
        s[1] = pl + 0x7f0001;
    }
    if (DEV_AXES(player) != 0) {
        s[2] = pl + 0x17f0001;
        s[3] = pl + 0x180ff01;
    }
    if (DEV_FLAGS(player) & 1)
        s[4] = pl + 0x2;
    if (DEV_FLAGS(player) & 2)
        s[7] = pl + 0x102;
    if ((DEV_FLAGS(player) & 4) && (DEV_FLAGS(player) & 8)) {
        s[5] = pl + 0x202;
        s[6] = pl + 0x302;
    }
    if (DEV_FLAGS(player) & 0x10)
        s[8] = pl + 0x402;
    if (DEV_FLAGS(player) & 0x80)
        s[10] = pl + 0x702;
    if (DEV_FLAGS2(player) & 1)
        s[11] = pl + 0x802;
    if (DEV_FLAGS2(player) & 2)
        s[12] = pl + 0x902;
    ctrlpreset_store_settings(two_player, s, player != 0);
}

/* bindings from the device capability bits (type <2 and the default case) */
/* 0x4e16d0 */
void ctrlpreset_apply_generic_caps_c(int two_player, int player)
{
    unsigned int s[19];
    unsigned int pl = (unsigned int)player << 28;

    ctrlpreset_get_settings_copy(two_player, s, player != 0);
    if (DEV_AXES(player) != 0) {
        s[0] = pl + 0x80ff01;
        s[1] = pl + 0x7f0001;
    }
    if (DEV_AXES(player) != 0) {
        s[2] = pl + 0x17f0001;
        s[3] = pl + 0x180ff01;
    }
    if (DEV_FLAGS(player) & 1)
        s[4] = pl + 0x2;
    if (DEV_FLAGS(player) & 2)
        s[7] = pl + 0x102;
    if ((DEV_FLAGS(player) & 4) && (DEV_FLAGS(player) & 8)) {
        s[5] = pl + 0x202;
        s[6] = pl + 0x302;
    }
    if (DEV_FLAGS(player) & 0x10)
        s[8] = pl + 0x402;
    if (DEV_FLAGS(player) & 0x20)
        s[10] = pl + 0x502;
    if (DEV_FLAGS(player) & 0x40)
        s[11] = pl + 0x602;
    if (DEV_FLAGS(player) & 0x80)
        s[12] = pl + 0x702;
    ctrlpreset_store_settings(two_player, s, player != 0);
}
