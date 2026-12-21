/* seg100: fog control (fog_*): amount/color getters and setters on top of render_setstate. */
#include "nfs4.h"


/* last percent stored by fog_set_amount*, -1 after reset */
/* 0x4bfac0 */
int fog_get_amount(void)
{
    return g_fog_amount;
}

/* gray ARGB color built from byte 2 of the fog color (alpha 0xff) */
/* 0x4bfad0 */
unsigned int fog_get_gray_color(void)
{
    unsigned char c[4];

    c[3] = 0xff;
    c[2] = (unsigned char)(g_fog_color >> 16);
    c[1] = c[2];
    c[0] = c[2];
    return *(unsigned int *)c;
}

/* store the fog color and forward it to the renderer (state 0xf) */
/* 0x4bfb00 */
void fog_set_color(int color)
{
    if (g_render_ready != 0) {
        g_fog_color = color;
        render_setstate(0xf, color);
    }
}

/* percent 0..100 -> renderer state 0xe; non-zero percent is inverted and clamped to 1..100, times 5 */
/* 0x4bfb30 */
void fog_set_amount(int percent)
{
    if (g_render_ready != 0) {
        g_fog_amount = percent;
        if (percent != 0) {
            percent = 100 - percent;
            if (percent > 100 || percent < 1) {
                if (percent > 100)
                    percent = 100;
                else
                    percent = 1;
            }
        }
        percent = percent * 5;
        render_setstate(0xe, percent);
    }
}

/* like fog_set_amount (but always inverts/clamps) and multiplies by scale; stored amount untouched */
/* 0x4bfbb0 */
void fog_set_amount_scaled(int percent, int scale)
{
    if (g_render_ready != 0) {
        percent = 100 - percent;
        if (percent > 100 || percent < 1) {
            if (percent > 100)
                percent = 100;
            else
                percent = 1;
        }
        percent = percent * 5;
        percent = percent * scale;
        render_setstate(0xe, percent);
    }
}

/* 0x4bfc30 */
void fog_set(int color, int percent)
{
    fog_set_amount(percent);
    fog_set_color(color);
}

/* amount = -1, color = 0, renderer fog state 0xe = 0; returns its argument */
/* 0x4bfc50 */
int fog_reset(int unused)
{
    g_fog_amount = -1;
    g_fog_color = 0;
    render_setstate(0xe, 0);
    return unused;
}
