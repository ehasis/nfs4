/* seg095: car preview widget of the car selection screens (carview_*): the car picture is 5 textures of
   256x256 drawn as a rotating cylinder with 16x16 quads, dragged with the mouse or spun with the keys. */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>

#define TEX_TABLE(i) ((void *)((char *)&DAT_00741a04 + (i) * 0xc))   /* 5 entries of 0xc bytes: texture slot at +0, handle at +4 */
#define TEX_HANDLE(i) (*(int *)((char *)&DAT_00741a08 + (i) * 0xc))
#define QUAD(n) ((unsigned int *)((char *)&DAT_005b9284 + (n) * 0x20))   /* the 4 vertices of the quad being drawn */
#define QF(n, i) (((float *)QUAD(n))[i])                          /* float field i of vertex n */

/* scale = v + 1.0 */
/* 0x4b1980 */
void carview_set_scale_offset(float v)
{
    DAT_005b9304 = v + 1.0f;
}

/* load the 5 textures of the car picture from path (.qfs, or .fsh when missing) */
/* 0x4b19a0 */
void carview_load_textures(char *path)
{
    char name[12];
    char *ext;
    unsigned char *fsh;
    int i;

    ext = strrchr(path, '.');
    strcpy(ext + 1, "qfs");
    if (file_exists(path) != 0) {
        fsh = file_load_unpacked(path, 0x10);
    } else {
        strcpy(ext + 1, "fsh");
        fsh = (unsigned char *)file_load_alloc(path, 0x10);
    }
    for (i = 0; i < 5; i++) {
        sprintf(name, "%04d", i);
        texture_load_named_texture(fsh, name, 0x100, TEX_TABLE(i), 3);
    }
    mem_free(fsh);
}

/* same file, but update the 5 existing textures */
/* 0x4b1aa0 */
void carview_update_textures(char *path)
{
    char name[12];
    char *ext;
    unsigned char *fsh;
    int i;
    unsigned int *entry;

    ext = strrchr(path, '.');
    strcpy(ext + 1, "qfs");
    if (file_exists(path) != 0) {
        fsh = file_load_unpacked(path, 0x10);
    } else {
        strcpy(ext + 1, "fsh");
        fsh = (unsigned char *)file_load_alloc(path, 0x10);
    }
    for (i = 0; i < 5; i++) {
        sprintf(name, "%04d", i);
        entry = (unsigned int *)(fsh_find_entry_by_tag(fsh, (int *)name));
        thrashed_update_texture_from_image(TEX_HANDLE(i), entry, 0x100, 3);
    }
    mem_free(fsh);
}

/* clip outcode of a vertex (x, y at +0 and +4 as float bits compared as ints, +0xc depth), byte at +0x14 */
static void carview_outcode(int *v)
{
    int zbits = v[3];
    int ybits, xbits;
    int code;

    if ((zbits & 0x80000000) != 0 || zbits >= g_clip_zmax) {
        code = 0x10;
    } else {
        code = 0;
        ybits = v[1];
        if ((ybits & 0x80000000) == 0 && ybits >= g_oc_ymin) {
            if (ybits > g_oc_ymax)
                code = 4;
        } else {
            code = 8;
        }
        xbits = v[0];
        if ((xbits & 0x80000000) == 0 && xbits >= g_oc_xmin) {
            if (xbits > g_oc_xmax)
                code |= 2;
        } else {
            code |= 1;
        }
    }
    *((unsigned char *)v + 0x14) = (unsigned char)code;
}

/* draw the car picture: 5 textures x 16x16 quads of 16x16 texels on a cylinder (perspective unless the
   alternative rendering flag is set), clipped to the widget rectangle */
/* 0x4b1ba0 */
void carview_draw_quads(int x, int y, int w, int h, int *rot_x, int *rot_y, float *scale)
{
    CC_F32 float k, kk, cx, cy, s7;
    CC_F32 float x0, x1, y0, y1, a, b;
    int half_h, limit, base_y, base_x;
    int t, c, r, q, cur_y, cur_x;
    int clip_x, clip_y, clip_w, clip_h;

    limit = (0x100 - h) / 2;
    k = 226.95035f;
    kk = k * k;
    cx = (float)(w / 2 + x);
    cy = (float)(h / 2 + y);
    screen_get_clip_rect(&clip_x, &clip_y, &clip_w, &clip_h);
    screen_set_clip_rect(x, y, w, h);
    if (*scale < 1.0f)
        *scale = 1.0f;
    s7 = *scale;
    s7 = (float)w * DAT_005986ff * s7;
    if (*rot_y > limit)
        *rot_y = limit;
    if (-limit > *rot_y) {
        *rot_y = limit;
        *rot_y = -*rot_y;
    }
    render_setstate(0x2c2, 1);
    for (t = 0; t < 1; t++) {
        base_y = t * 0x100 + *rot_y - 0x80;
        for (c = 0; c < 5; c++) {
            base_x = *rot_x + c * 0x100;
            if (base_x < 0)
                base_x = 0x500 - (-base_x) % 0x500;
            else
                base_x = base_x % 0x500;
            base_x -= 0x1a0;
            for (r = 0; r < 0x10; r++) {
                cur_y = base_y + r * 0x10;
                half_h = h / 2;
                if (!(-(half_h + 0x10) <= cur_y) || !(cur_y <= half_h))
                    continue;
                for (q = 0; q < 0x10; q++) {
                    cur_x = base_x + q * 0x10;
                    if (!(cur_x >= -0xb0) || !(cur_x <= 0xa0))
                        continue;
                    x0 = (float)cur_x;
                    x1 = (float)(cur_x + 0x10);
                    y0 = (float)cur_y;
                    y1 = (float)(cur_y + 0x10);
                    a = math_fpass(kk - x0 * x0);
                    b = math_fpass(kk - x1 * x1);
                    if ((g_render_flags & 1) != 0) {
                        /* flat */
                        QF(0, 0) = x0 * s7 + cx;
                        QF(0, 1) = y0 * s7 + cy;
                        QF(1, 0) = x1 * s7 + cx;
                        QF(1, 1) = y0 * s7 + cy;
                        QF(2, 0) = x1 * s7 + cx;
                        QF(2, 1) = y1 * s7 + cy + DAT_00598703;
                        QF(3, 0) = x0 * s7 + cx;
                        QF(3, 1) = y1 * s7 + cy + DAT_00598703;
                    } else {
                        /* cylinder */
                        QF(0, 0) = x0 * k / a * s7 + cx;
                        QF(0, 1) = y0 * k / a * s7 + cy;
                        QF(1, 0) = x1 * k / b * s7 + cx;
                        QF(1, 1) = y0 * k / b * s7 + cy;
                        QF(2, 0) = x1 * k / b * s7 + cx;
                        QF(2, 1) = y1 * k / b * s7 + cy;
                        QF(3, 0) = x0 * k / a * s7 + cx;
                        QF(3, 1) = y1 * k / a * s7 + cy;
                    }
                    /* texture coordinates: cells of 1/16 of the 256x256 texture, the right edge stays below 1.0 */
                    QF(0, 6) = (float)q * DAT_0059870b;
                    QF(1, 6) = QF(0, 6) + DAT_0059870b;
                    QF(0, 7) = (float)r * DAT_0059870b;
                    if (DAT_00598713 < QF(1, 6))
                        QF(1, 6) = 0.9980469f;
                    QF(2, 6) = QF(1, 6);
                    QF(1, 7) = QF(0, 7);
                    QF(3, 6) = QF(0, 6);
                    QF(2, 7) = QF(1, 7) + DAT_0059870b;
                    QF(3, 7) = QF(2, 7);
                    render_setstate(1, TEX_HANDLE(c + t * 5));
                    carview_outcode((int *)QUAD(0));
                    carview_outcode((int *)QUAD(1));
                    carview_outcode((int *)QUAD(2));
                    carview_outcode((int *)QUAD(3));
                    clip_draw_quad(QUAD(0), QUAD(1), QUAD(2), QUAD(3));
                }
            }
        }
    }
    screen_set_clip_rect(clip_x, clip_y, clip_w, clip_h);
    render_set_states_default_c();
}

/* when the wanted car changed (and no transition runs): reload the preview textures of the new car */
/* 0x4b2230 */
void carview_refresh_selection(void)
{
    char path[260];
    char *folder;
    int built;

    if (fewid_trans_is_idle() != 0 && g_scenecar2 != DAT_00741a00) {
        g_scenecar = g_scenecar2;
        DAT_00741a00 = g_scenecar2;
        folder = cardb_get_folder_name(g_scenecar2);
        built = fe_build_car_in_path(g_scenecar, path);
        carview_update_textures(path);
        (void)folder;
        (void)built;
    }
}

/* draw callback: spin, outline, picture, and mouse dragging of the rotation */
/* 0x4b2290 */
int carview_draw(MenuEntry *w, int selected)
{
    int click;
    int dx, dy;
    unsigned int color;

    click = mouse_poll_click_key() == 0xd ? 1 : 0;
    carview_refresh_selection();
    DAT_00741a4c = selected;
    DAT_005b9308 = DAT_005b9308 + DAT_00741a50;
    DAT_005b930c = DAT_005b930c + DAT_00741a54;
    color = 0xff000040;
    if (selected != 0)
        color = 0xffffffff;
    if ((g_render_flags & 1) != 0)
        render_setstate(6, 1);
    thrashed_draw_rect_outline(w->hdr.x, w->hdr.y, 0x140, 0xc0, color);
    if ((g_render_flags & 1) != 0)
        render_setstate(6, 0);
    carview_draw_quads(w->hdr.x, w->hdr.y, 0x140, 0xc0, &DAT_005b9308, &DAT_005b930c, &DAT_005b9304);
    if (DAT_00741a40 == 0) {
        if (click != 0 && DAT_00741a4c != 0) {
            DAT_00741a44 = cl_mouse_x;
            DAT_00741a50 = 0.0f;
            DAT_00741a48 = cl_mouse_y;
            DAT_00741a54 = 0.0f;
            DAT_00741a40 = 1;
            *((unsigned char *)w + 8) |= 0x20;
        }
    } else {
        if (click == 0) {
            DAT_00741a40 = 0;
            *((unsigned char *)w + 8) &= 0xdf;
            return 0;
        }
        dx = cl_mouse_x - DAT_00741a44;
        dy = cl_mouse_y - DAT_00741a48;
        DAT_005b9308 += dx;
        DAT_005b930c += dy;
        DAT_00741a44 = cl_mouse_x;
        DAT_00741a48 = cl_mouse_y;
    }
    return 0;
}

/* keys: Left/Right add a rotation speed, Space reverses it a bit; clamp |speed| to 10; 2 = handled */
/* 0x4b24b0 */
int carview_key(int a, int b, short key)
{
    int handled = 0;
    CC_F32 float add = 0.0f;
    CC_F32 float add_y = 0.0f;
    CC_F32 float mag, t;

    (void)a;
    (void)b;
    if (DAT_00741a4c != 0) {
        if (key == 0x4b00) {
            handled = 2;
            add = 2.0f;
        }
        if (key == 0x4d00) {
            handled = 2;
            add = -2.0f;
        }
        if (key == 0x20) {
            handled = 2;
            if (0.0f <= DAT_00741a50)
                t = -add;
            else
                t = add;
            add = t * DAT_0059871b + add;
        }
        DAT_00741a50 = DAT_00741a50 + add;
        DAT_00741a54 = DAT_00741a54 + add_y;
        if (DAT_00741a50 <= 0.0f)
            mag = -DAT_00741a50;
        else
            mag = DAT_00741a50;
        if (mag > DAT_00598723) {
            if (0.0f <= DAT_00741a50)
                DAT_00741a50 = 10.0f;
            else
                DAT_00741a50 = -10.0f;
        }
    }
    return handled;
}

/* state code of the widget: 6 dragging, 5 selected, -3 otherwise */
/* 0x4b25c0 */
int carview_get_state_code(void)
{
    if (DAT_00741a40 != 0)
        return 6;
    if (DAT_00741a4c != 0)
        return 5;
    return -3;
}

/* hit rectangle = widget position, fixed size 320x192 */
/* 0x4b2600 */
int carview_layout(MenuEntry *w)
{
    w->hdr.rect_x = w->hdr.x;
    w->hdr.rect_y = w->hdr.y;
    w->hdr.rect_w = 0x140;
    w->hdr.rect_h = 0xc0;
    return 0;
}

/* widget callback that returns its argument */
/* 0x4b2650 */
int carview_stub_ret_arg_4b2650(int w)
{
    return w;
}

/* widget callback that returns its argument */
/* 0x4b2670 */
int carview_stub_ret_arg_4b2670(int w)
{
    return w;
}

/* init: textures of the current car, scale 1, rotation from the car record, no spin; returns the widget */
/* 0x4b2690 */
MenuEntry *carview_init(MenuEntry *w)
{
    char path[260];
    int built;

    DAT_00741a00 = g_scenecar;
    built = fe_build_car_in_path(g_scenecar, path);
    carview_load_textures(path);
    DAT_005b9304 = 1.0f;
    DAT_005b930c = 0;
    DAT_005b9308 = (unsigned short)cardb_get_field_384(g_scenecar);
    DAT_00741a54 = 0.0f;
    DAT_00741a50 = 1.0f;
    (void)built;
    return w;
}

/* set the spin speeds */
/* 0x4b2700 */
void carview_set_spin(float a, float b)
{
    DAT_00741a54 = b;
    DAT_00741a50 = a;
}

/* returns the bits of its stack argument (the original also adds 1.0 to its own copy) */
/* 0x4b2720 */
int carview_stub_ret_arg_4b2720(float v)
{
    int bits = *(int *)&v;

    v = 1.0f + v;
    return bits;
}

/* returns 0.0 */
/* 0x4b2740 */
float carview_stub_ret_zero_f(void)
{
    return 0.0f;
}
