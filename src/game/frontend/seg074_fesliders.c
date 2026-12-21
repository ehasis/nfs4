/* seg074: frontend force-feedback / controller sliders screen (fesliders_*). */
#include "nfs4.h"
#include <string.h>
#include <strings.h>

/* the first word of each slider record (stride 0x1c, g_slider_master..g_slider_v4) is the widget (pointer slot) */
#define SLD(v)      (*(void **)PSLOT_DATA(NFS4_BLK(v)))   /* widget word of a uibind entry (int in the data block; ptr64) */


/* restore the saved slider values */
/* 0x486be0 */
int fesliders_restore_saved(void)
{
    bcopy((&g_saved), (&g_ffb_set_kick), 20);
    g_master_val = g_saved_master;
    return 1;
}

/* master slider moved: store the value and set the anchor of all five sliders */
/* 0x486c20 */
void fesliders_master_changed(void *slider)
{
    CC_F32 float v = 0;
    int t;
    unsigned char anchor = 0xff;

    v = (float)slider_get_value(slider, 0);
    g_master_val = (int)(v * g_k_master_scale);
    t = (int)(v * g_k_anchor_mul + g_k_anchor_add);
    anchor = (unsigned char)t;
    slider_set_anchor(SLD(g_slider_v0), anchor, 1);
    slider_set_anchor(SLD(g_slider_v1), anchor, 1);
    slider_set_anchor(SLD(g_slider_v2), anchor, 1);
    slider_set_anchor(SLD(g_slider_v3), anchor, 1);
    slider_set_anchor(SLD(g_slider_v4), anchor, 1);
}

/* 0x486ce0 */
void fesliders_set_value1(void *slider)
{
    (*(unsigned int *)&g_ffb_set_surf) = (int)((float)slider_get_value(slider, 0) * g_k_set1);
}

/* 0x486d10 */
void fesliders_set_value0(void *slider)
{
    (*(unsigned int *)&g_ffb_set_kick) = (int)((float)slider_get_value(slider, 0) * g_k_set0);
}

/* 0x486d40 */
void fesliders_set_value2(void *slider)
{
    (*(unsigned int *)&g_ffb_set_rpm) = (int)((float)slider_get_value(slider, 0) * g_k_set2);
}

/* sliders 3 and 4 are mutually exclusive: setting one zeroes the other */
/* 0x486d70 */
void fesliders_set_value3_exclusive(void *slider)
{
    int v = (int)((float)slider_get_value(slider, 0) * g_k_set3);

    slider_set_callback(SLD(g_slider_v3), 0);
    slider_set_callback(SLD(g_slider_v4), 0);
    if (v != 0) {
        g_ffb_set_cond_a = v;
        g_ffb_set_cond_b = 0;
        slider_set_value(SLD(g_slider_v4), 0.0f, 0);
    }
    slider_set_callback(SLD(g_slider_v4), (void *)(uintptr_t)fesliders_set_value4_exclusive);
    slider_set_callback(SLD(g_slider_v3), (void *)(uintptr_t)fesliders_set_value3_exclusive);
}

/* 0x486e00 */
void fesliders_set_value4_exclusive(void *slider)
{
    int v = (int)((float)slider_get_value(slider, 0) * g_k_set4);

    slider_set_callback(SLD(g_slider_v3), 0);
    slider_set_callback(SLD(g_slider_v4), 0);
    if (v != 0) {
        g_ffb_set_cond_b = v;
        g_ffb_set_cond_a = 0;
        slider_set_value(SLD(g_slider_v3), 0.0f, 0);
    }
    slider_set_callback(SLD(g_slider_v4), (void *)(uintptr_t)fesliders_set_value4_exclusive);
    slider_set_callback(SLD(g_slider_v3), (void *)(uintptr_t)fesliders_set_value3_exclusive);
}

/* flag a widget for redraw (byte at +0x59) unless in game */
/* 0x486e90 */
void fesliders_mark_widget_dirty(void *widget)
{
    if (g_fe_alt_render_mode == 0)
        *(unsigned char *)((char *)widget + 0x59) = 1;
}

/* 0x486eb0 */
int fesliders_refresh_master(void *slider)
{
    fesliders_mark_widget_dirty(slider);
    slider_set_value(slider, (float)g_master_val * g_k_ref_m, 0);
    return 0;
}

/* 0x486ef0 */
int fesliders_refresh_value1(void *slider)
{
    fesliders_mark_widget_dirty(slider);
    slider_set_value(slider, (float)(*(unsigned int *)&g_ffb_set_surf) * g_k_ref1, 0);
    return 0;
}

/* 0x486f30 */
int fesliders_refresh_value0(void *slider)
{
    fesliders_mark_widget_dirty(slider);
    slider_set_value(slider, (float)(*(unsigned int *)&g_ffb_set_kick) * g_k_ref0, 0);
    return 0;
}

/* 0x486f70 */
int fesliders_refresh_value2(void *slider)
{
    fesliders_mark_widget_dirty(slider);
    slider_set_value(slider, (float)(*(unsigned int *)&g_ffb_set_rpm) * g_k_ref2, 0);
    return 0;
}

/* 0x486fb0 */
int fesliders_refresh_value3(void *slider)
{
    fesliders_mark_widget_dirty(slider);
    slider_set_value(slider, (float)g_ffb_set_cond_a * g_k_ref3, 0);
    return 0;
}

/* 0x486ff0 */
int fesliders_refresh_value4(void *slider)
{
    fesliders_mark_widget_dirty(slider);
    slider_set_value(slider, (float)g_ffb_set_cond_b * g_k_ref4, 0);
    return 0;
}

/* 0x487030 */
int fesliders_set_default_focus(void *screen)
{
    *(void **)PSLOT(MenuScreen, screen, 0x2c) = &g_slider_master;
    return 0;
}

/* screen init: tag the sliders with ids and snapshot the current values */
/* 0x487050 */
int fesliders_screen_init(int init)
{
    if (init != 0) {
        if (g_fe_alt_render_mode != 0)
            fe_text_set_params23(0.6f);
        *(short *)((char *)SLD(g_slider_master) + 0x5c) = 0;
        *(short *)((char *)SLD(g_slider_v0) + 0x5c) = 2;
        *(short *)((char *)SLD(g_slider_v1) + 0x5c) = 3;
        *(short *)((char *)SLD(g_slider_v2) + 0x5c) = 4;
        *(short *)((char *)SLD(g_slider_v3) + 0x5c) = 6;
        *(short *)((char *)SLD(g_slider_v4) + 0x5c) = 7;
        bcopy((&g_ffb_set_kick), (&g_saved), 20);
        g_saved_master = g_master_val;
    }
    return 0;
}

/* 0x4870e0 */
int fesliders_apply_master(void)
{
    dinput_ff_set_gain(0, g_master_val);
    return 0;
}
