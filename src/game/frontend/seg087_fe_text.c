/* seg087: frontend fonts/text and screen scaling (fe_*). Original module between fefx.c and menucom.c. */
#include "nfs4.h"
#include <ctype.h>
#include "plat_io.h"
#include <string.h>
#include <stdio.h>

/* globals of the frontend text system */

/* two font slots, stride 0x10 at 0x5b8484; in the data block with the i686 layout: the pointers through DPTR (ptr64) */
typedef struct FeFontSlot {
    DFIELD(char *, name);   /* +0  font file name */
    DFIELD(void *, buf);    /* +4  file buffer (0x5b8488) */
    float param3;           /* +8  last value set by fe_text_set_param3 (0x5b848c) */
    DFIELD(void *, obj);    /* +c  sfont object (0x5b8490) */
} FeFontSlot;
#define fe_font_tab ((FeFontSlot *)NFS4_BLK(DAT_005b8484))

/* 0x49d850 */
void fe_font_free_all(void)
{
    unsigned int saved = g_heap_default_flags;
    int i;

    g_heap_default_flags = 0x10;
    for (i = 0; i < 2; i++) {
        if (DPTR(void *, fe_font_tab[i].obj) != 0) {
            sfont_destroy(DPTR(void *, fe_font_tab[i].obj));
            DPTR(void *, fe_font_tab[i].obj) = 0;
        }
        if (DPTR(void *, fe_font_tab[i].buf) != 0) {
            mem_free(DPTR(void *, fe_font_tab[i].buf));
            DPTR(void *, fe_font_tab[i].buf) = 0;
        }
    }
    g_heap_default_flags = saved;
}

/* 0x49d8f0 */
void fe_font_load_all(void)
{
    char path[260];
    int i = 0;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    fe_font_free_all();
    for (i = 0; i < 2; i++) {
        char *name = DPTR(char *, fe_font_tab[i].name);
        char *dir = main_get_dir_string(9);
        sprintf(path, "%s%s", dir, name);
        DPTR(void *, fe_font_tab[i].buf) = file_load_alloc(path, 0x10);
        if (DPTR(void *, fe_font_tab[i].buf) != 0) {
            DPTR(void *, fe_font_tab[i].obj) = sfont_create(DPTR(void *, fe_font_tab[i].buf));
            sfont_set_param(DPTR(void *, fe_font_tab[i].obj), 6, 1);
            sfont_set_clip_rect(DPTR(void *, fe_font_tab[i].obj), 0.0f, 0.0f, 640.0f, 480.0f);
        }
    }
    g_heap_default_flags = saved;
}

/* 0x49d9f0 */
void fe_font_reload_if_lost(void)
{
    unsigned int saved = g_heap_default_flags;
    int lost = 0;
    int i;

    g_heap_default_flags = 0x10;
    for (i = 0; i < 2; i++) {
        if (DPTR(void *, fe_font_tab[i].obj) == 0 || DPTR(void *, fe_font_tab[i].buf) == 0) {
            lost = 1;
            break;
        }
        sfont_release_texture(DPTR(void *, fe_font_tab[i].obj));
        sfont_upload_texture(DPTR(void *, fe_font_tab[i].obj));
    }
    if (lost)
        fe_font_load_all();
    g_heap_default_flags = saved;
}

/* if alpha != 0xff: set alpha to 0xff and scale the 3 color bytes by alpha/255 (original quirk) */
/* 0x49da90 */
void fe_color_apply_alpha(unsigned char *argb)
{
    CC_F32 float f;

    if (argb[3] != 0xff) {
        f = argb[3] * DAT_0059792d;
        argb[3] = 0xff;
        argb[2] = (unsigned char)(int)(argb[2] * f);
        argb[1] = (unsigned char)(int)(argb[1] * f);
        argb[0] = (unsigned char)(int)(argb[0] * f);
    }
}

/* 0x49db30 */
void fe_text_set_color(unsigned int argb)
{
    unsigned int saved = g_heap_default_flags;
    unsigned int c;

    g_heap_default_flags = 0x10;
    if (g_fe_alt_render_mode == 0) {
        c = argb;
        fe_color_apply_alpha((unsigned char *)&c);
        sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xc, c);
    } else {
        g_font_color = argb;
    }
    g_heap_default_flags = saved;
}

/* 0x49dba0 */
void fe_text_set_param1(float v)
{
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (g_fe_alt_render_mode == 0)
        sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 1, cc_fistp(v * DAT_00597935));
    g_heap_default_flags = saved;
}

/* 0x49dc10 */
void fe_text_set_param3(float v)
{
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (g_fe_alt_render_mode == 0) {
        fe_font_tab[g_fe_cur_font].param3 = v;
        sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 3, cc_fistp(v * DAT_00597939));
    }
    g_heap_default_flags = saved;
}

/* 0x49dc90 */
void fe_text_set_param2(float v)
{
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (g_fe_alt_render_mode == 0)
        sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 2, cc_fistp(v * DAT_0059793d));
    g_heap_default_flags = saved;
}

/* 0x49dd00 */
void fe_text_set_params23(float v)
{
    CC_F32 float scale;

    if (g_fe_alt_render_mode == 0) {
        fe_text_set_param2(v);
        fe_text_set_param3(v);
        return;
    }
    if (v < 1.0)
        scale = (v < DAT_00597945) ? g_scale_msg : g_scale_b;
    else
        scale = g_scale_title;
    font_set_scale(scale);
}

/* 0x49dd70 */
void fe_text_set_extra_param(int v)
{
    if (g_fe_alt_render_mode != 0) {
        DAT_005c09a4 = v;
        return;
    }
    DAT_0072b5c0 = v;
}

/* scale a 640-based x coordinate to the current viewport width */
/* 0x49dda0 */
int fe_scale_x_to_screen(int x)
{
    int cx, cy, w, h;

    screen_get_clip_rect(&cx, &cy, &w, &h);
    return x * w / 640;
}

/* 0x49ddf0 */
int fe_scale_y_to_screen(int y)
{
    int cx, cy, w, h;

    screen_get_clip_rect(&cx, &cy, &w, &h);
    return y * h / 480;
}

/* 0x49de40 */
int fe_scale_x_from_screen(int x)
{
    int cx, cy, w, h;

    screen_get_clip_rect(&cx, &cy, &w, &h);
    return x * 640 / w;
}

/* 0x49de90 */
int fe_scale_y_from_screen(int y)
{
    int cx, cy, w, h;

    screen_get_clip_rect(&cx, &cy, &w, &h);
    return y * 480 / h;
}

/* 0x49dee0 */
void fe_get_rect_640(unsigned int *a, int *w, int *h, int *d)
{
    dinput_poll_mouse(a, w, h, d);
    if (g_fe_alt_render_mode != 0) {
        *w = fe_scale_x_from_screen(*w);
        *h = fe_scale_y_from_screen(*h);
    }
}

/* 0x49df30 */
void fe_str_to_lower(unsigned char *s)
{
    for (; *s != 0; s++) {
        if (*s >= 0x41 && *s <= 0x5a)
            *s = (unsigned char)tolower(*s);
        if (*s >= 0xc0 && *s <= 0xdf)
            *s += 0x20;
    }
}

/* 0x49df90 */
void fe_text_apply_case(unsigned char *s, int font)
{
    if (font != 0 && font == 1)
        fe_str_to_lower(s);
}

/* blend two 0xRRGGBB colors: c1*(1-t) + c2*t per channel, truncated */
/* 0x49dfc0 */
int fe_pack_rgb(int c1, int c2, float t)
{
    int r1 = (c1 >> 16) & 0xff, g1 = (c1 >> 8) & 0xff, b1 = c1 & 0xff;
    int r2 = (c2 >> 16) & 0xff, g2 = (c2 >> 8) & 0xff, b2 = c2 & 0xff;
    int r = (int)((1.0f - t) * r1 + r2 * t);
    int g = (int)((1.0f - t) * g1 + g2 * t);
    int b = (int)((1.0f - t) * b1 + b2 * t);

    return (r << 16) + (g << 8) + b;
}


/* draw a string one glyph at a time; glyph i fades in as (step - pen/7) goes from 0 to ~30, blending the
   color c1 -> c2 along the string (fe_pack_rgb); while fading a 15 pass glow is drawn around the glyph */
/* 0x49e0b0 */
void fe_draw_text_fade_in(unsigned char *s, int x, int y, int step, int c1, int c2)
{
    CC_F32 float pen = 0.0f;                                   /* pen offset in pixels */
    CC_F32 float saved_scale = fe_font_tab[g_fe_cur_font].param3;
    unsigned int saved = g_heap_default_flags;
    char buf[1024];
    char tmp[8];
    char ch[2];
    float mx, my, w_aa, h_aa, total_w, total_h, w_ch, h_ch;
    CC_F32 float cw;
    unsigned char *p;
    int iv, alpha, ypos, xpos, k, col1, col2;
    float a;
    CC_F32 float inv;

    g_heap_default_flags = 0x10;
    if (s == 0) {
        g_heap_default_flags = saved;
        return;
    }
    strcpy(buf, (char *)s);
    if (g_render_flags & 1)
        render_setstate(0x2bf, 4);
    if (g_fe_alt_render_mode != 0) {
        fe_text_draw((unsigned char *)buf, x, y);
    } else {
        fe_text_apply_case((unsigned char *)buf, g_fe_cur_font);
        strcpy(tmp, &DAT_0059794d);             /* "aa" */
        sfont_measure_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), tmp, &mx, &my, &w_aa, &h_aa);
        strcpy(tmp, &DAT_00597950);             /* "axa": the middle char is replaced per glyph */
        sfont_measure_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), buf, &mx, &my, &total_w, &total_h);
        p = (unsigned char *)buf;
        ch[1] = 0;
        while (*p != 0) {
            ch[0] = *p++;
            tmp[1] = ch[0];
            sfont_measure_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), tmp, &mx, &my, &w_ch, &h_ch);
            cw = w_ch - w_aa;                           /* advance of this glyph */
            iv = (int)(step - pen * DAT_00597955);
            if (iv >= 0)
                a = iv * DAT_0059795d;
            else
                a = 0.1f;
            if (1.0 < a)
                a = 1.0f;
            if (a == 1.0f) {
                alpha = 0xff000000;
                fe_text_set_param3(1.0f);
                ypos = y;
            } else {
                alpha = (int)(a * DAT_00597965) << 24;
                fe_text_set_param3(a);
                ypos = (int)(h_aa * DAT_00597969 * DAT_0059796d + y
                             - h_aa * a * DAT_00597975);
            }
            col1 = fe_pack_rgb(c1, c2, pen / total_w);
            col2 = fe_pack_rgb(c1, c2, (pen + cw) / total_w);
            sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xd, col1 + alpha);
            sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0x10, col1 + alpha);
            sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xe, col2 + alpha);
            sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xf, col2 + alpha);
            sfont_draw_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), (float)x, (float)ypos, 0.0f, ch);
            if (!(g_render_flags & 8) && !(g_render_flags & 1) && a > DAT_0059797d && 1.0 > a) {
                inv = 1.0f - a;
                alpha = (int)(a * DAT_00597985 + DAT_00597989) << 24;
                sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xd, col1 + alpha);
                sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0x10, col1 + alpha);
                sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xe, col2 + alpha);
                sfont_set_param(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), 0xf, col2 + alpha);
                for (k = 0; k < 15; k++) {
                    fe_text_set_param3(inv * DAT_0059798d + 1.0);
                    ypos = (int)(k * 33 * inv + y);
                    sfont_draw_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), (float)x, (float)ypos, 0.0f, ch);
                    xpos = (int)(k * 30 * inv + x);
                    sfont_draw_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), (float)xpos, (float)y, 0.0f, ch);
                    sfont_draw_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), (float)xpos, (float)ypos, 0.0f, ch);
                    xpos = (int)(x - k * 30 * inv);
                    sfont_draw_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), (float)xpos, (float)ypos, 0.0f, ch);
                }
            }
            fe_text_set_param3(saved_scale);
            x = (int)(x + cw);
            pen = pen + cw;
        }
    }
    if (g_render_flags & 1)
        render_setstate(0x2bf, 0);
    g_heap_default_flags = saved;
}

/* copy, apply case, draw with the font object (or the alternate font path) */
/* 0x49e6d0 */
void fe_text_draw(unsigned char *s, int x, int y)
{
    unsigned int saved = g_heap_default_flags;
    char buf[1024];

    if (s != 0 && (g_heap_default_flags = 0x10, *s != 0)) {
        strcpy(buf, (char *)s);
        if (g_render_flags & 1)
            render_setstate(0x2bf, 4);
        if (g_fe_alt_render_mode != 0) {
            int sx = fe_scale_x_to_screen(x);
            int sy = fe_scale_y_to_screen(y);
            font_draw_text(buf, sx, sy);
            font_flush_queued_text();
        } else {
            fe_text_apply_case((unsigned char *)buf, g_fe_cur_font);
            sfont_draw_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), (float)x, (float)y, 0.0f, buf);
            render_setstate(1, 0);
        }
        if (g_render_flags & 1)
            render_setstate(0x2bf, 0);
    }
    g_heap_default_flags = saved;
}

/* 1 if free space (clusters * bytes * sectors) of the current drive is >= bytes; also 1 when the product
   overflows 32 bits; 0 when the query fails */
/* 0x49e800 */
int fe_check_disk_free_space(unsigned int bytes)
{
    char cwd[260];
    struct diskfree_t df;
    unsigned long long p;

    nfs4_getcwd(cwd, 0x103);
    if (nfs4_dos_getdiskfree((unsigned char)cwd[0] - 0x40, &df) != 0)
        return 0;
    p = (unsigned long long)df.avail_clusters * df.bytes_per_sector;
    if ((p >> 32) != 0)
        return 1;
    p = (unsigned long long)(unsigned int)p * df.sectors_per_cluster;
    if ((p >> 32) != 0)
        return 1;
    return (unsigned int)p >= bytes;
}

/* 0x49e870 */
int fe_key_poll_stub(void)
{
    return 0;
}


/* 0x49e880 */
void fe_sync_two_flags_from_setting(void)
{
    if (g_lang != 0) {
        DAT_007c3e20 = 2;
        rs_cam_cfg = 2;
        return;
    }
    DAT_007c3e20 = g_lang;
    rs_cam_cfg = g_lang;
}

/* Alt+P hotkey */
/* 0x49e8c0 */
void fe_check_alt_key_combo(void)
{
    if (input_get_key_state(0x38) != 0) {
        if (input_get_key_state(0x19) != 0)
            fe_trigger_hotkey();
    }
}

/* ascii / extended code -> scan code (only the keys the frontend uses) */
/* 0x49e8f0 */
int fe_key_ascii_to_scan(unsigned int code)
{
    switch (code) {
    case 0x0d:   return 0x1c;
    case 0x1b:   return 0x01;
    case 0x4800: return 0x48;
    case 0x4b00: return 0x4b;
    case 0x4d00: return 0x4d;
    case 0x5000: return 0x50;
    }
    return 0;
}

/* 0x49e980 */
int fe_key_scan_to_ascii(unsigned int scan)
{
    switch (scan) {
    case 0x01: return 0x1b;
    case 0x1c: return 0x0d;
    case 0x48: return 0x4800;
    case 0x4b: return 0x4b00;
    case 0x4d: return 0x4d00;
    case 0x50: return 0x5000;
    }
    return 0;
}


/* 0x49ea00 */
void fe_key_flush_set(int key)
{
    DAT_0072b5cc = key;
    while (kbd_queue_get() != 0)
        ;
}

/* 0x49ea20 */
void fe_key_allow_arrows(void)
{
    g_fe_block_arrows = 0;
}

/* 0x49ea30 */
void fe_key_block_arrows(void)
{
    g_fe_block_arrows = 1;
}

typedef short (__stdcall *getkeystate_t)(int);
#include "sdl_plat.h"
#define ASYNC_KEY(vk) ((short)sdlp_async_key_state(vk))      /* camada 2: SDL's keyboard state */

/* read one key (mouse wheel first, then the keyboard queue) with auto-repeat handling */
/* 0x49ea40 */
unsigned int fe_key_poll(int allow_repeat)
{
    int key, scan = 0, ascii = 0;

    fe_check_alt_key_combo();
    key = mouse_poll_wheel_key();
    g_gl_dblclick = 1;
    if (key == 0) {
        g_gl_dblclick = 0;
        key = (int)kbd_queue_get();
    }
    if (key == 0 && g_ticks > DAT_0072b5c4) {
        DAT_0072b5c4 = g_ticks + 0x28;
        key = fe_key_poll_stub();
    }
    scan = key >> 16;
    ascii = key & 0xffff;
    if (scan == 0x1a && ascii == 0x1b)
        scan = ascii = 0;
    if (scan == 0x0e && ascii == 0x7f)
        scan = ascii = 0;
    if (g_fe_block_arrows != 0 && (scan == 0x48 || scan == 0x50 || scan == 0x4b || scan == 0x4d))
        scan = ascii = 0;
    if (ascii != 0 && scan == 0)
        scan = fe_key_ascii_to_scan(ascii);
    if (scan != 0 && ascii == 0)
        ascii = fe_key_scan_to_ascii(scan);
    if (ascii != 0)
        menu_clear_hint_text();
    g_fe_last_scancode = scan;
    (*(int *)&g_fe_last_ascii) = ascii;
    if (ascii != 0)
        g_last_key = ascii;
    if (allow_repeat != 0 && DAT_0072b5cc != 0) {
        if (DAT_0072b5cc == 0x0d && (ascii == 0x0d || ASYNC_KEY(0x0d) < 0)) {
            while (kbd_queue_get() != 0)
                ;
            return 0;
        }
        if (DAT_0072b5cc == 0x1b && (ascii == 0x1b || ASYNC_KEY(0x1b) < 0)) {
            while (kbd_queue_get() != 0)
                ;
            return 0;
        }
        if (ascii == DAT_0072b5cc) {
            if (DAT_0072b5d0 <= g_ticks && DAT_0072b5c8 < g_ticks) {
                DAT_0072b5c8 = g_ticks + 0x0f;
                return ascii;
            }
            return 0;
        }
    }
    DAT_0072b5cc = ascii;
    DAT_0072b5d0 = g_ticks + 0x2d;
    DAT_0072b5c8 = DAT_0072b5d0 + 0x0f;
    if (ascii != 0)
        mad_reset_idle_timer();
    return ascii;
}

/* 0x49ec60 */
void fe_key_state_init(void)
{
    DAT_0072b5cc = 0;
    DAT_0072b5d0 = 0;
    g_fe_cur_font = -1;
    if (platform_is_variant_4() != 0)
        DAT_005b846c = 0x18;
}

/* Split one token off src into dst: a word, a run of blanks, or a CR LF pair; returns the number of source
   bytes used (before tabs are expanded to 3 spaces in dst).  Quirk kept: a source starting with LF/VT/FF
   yields an empty token (length 0). */
/* 0x49eca0 */
int fe_text_next_token(unsigned char *src, unsigned char *dst)
{
    int n = 0;
    unsigned int pos;
    unsigned char first = src[0];
    char tmp[52];

    if (first == 0) {
        /* empty */
    } else if (first == 0x0d) {
        dst[0] = src[0];
        dst[1] = src[1];
        n = 2;
    } else if (first == 0x09 || first == 0x20) {
        while (src[n] == ' ' || src[n] == '\t') {
            dst[n] = src[n];
            n++;
        }
    } else {
        while (src[n] != 0 && src[n] != ' ' && src[n] != '\t' && src[n] != '\r' && src[n] != '\n') {
            dst[n] = src[n];
            n++;
        }
    }
    dst[n] = 0;
    for (;;) {
        for (pos = 0; dst[pos] != 0; pos++)
            if (dst[pos] == '\t')
                break;
        if (dst[pos] == 0)
            break;
        if (pos != 0)
            memcpy(tmp, dst, pos);
        tmp[pos] = 0;
        strcat(tmp, &DAT_00597995);             /* "   " */
        strcat(tmp, (char *)dst + pos + 1);
        strcpy((char *)dst, tmp);
    }
    return n;
}


/* word wrap s into max_w pixels, drawing (unless nodraw) the lines skip_lines..skip_lines+vis_lines-1;
   out_w = widest line, out_lines = line count, cur_h (really an int pointer) = height of the text.
   Quirk kept: an empty string leaves the last line width uninitialised in the original (0 here). */
/* 0x49ee90 */
uintptr_t fe_text_wrap_draw(unsigned char *s, int font, unsigned int color, int x, int y, int max_w, int *out_w,
                       int *cur_h, int *out_lines, int nodraw, int vis_lines, int skip_lines)
{
    int widest = 0, line = 0, visible = 0, linew = 0, toklen, newline, w2;
    unsigned char *p;
    char *endp;
    char linebuf[1024];
    unsigned char tok[100];

    if (out_w != 0)
        *out_w = 5;
    if (cur_h != 0)
        *cur_h = (int)(g_text_alpha * DAT_00597999);
    fe_text_select_font(font);
    if (s == 0)
        return (uintptr_t)g_fe_cur_font;                /* leftover EAX of the original (the font id) */
    if (g_fe_alt_render_mode != 0) {
        if (out_w != 0) {
            *out_w = (int)font_measure_text_width_b((char *)s);
            return (uintptr_t)out_w;                    /* leftover EAX */
        }
        return (uintptr_t)g_fe_cur_font;
    }
    p = s;
    linebuf[0] = 0;
    if (line >= skip_lines && skip_lines + vis_lines > line)
        visible = 1;
    while (*p != 0) {
        toklen = fe_text_next_token(p, tok);
        newline = (tok[0] == '\r');
        if (newline)
            tok[0] = 0;
        endp = linebuf + strlen(linebuf);
        strcat(linebuf, (char *)tok);
        linew = (short)fe_text_width(linebuf, font);
        if (linew > max_w || newline) {
            if (linew > max_w) {
                *endp = 0;                              /* drop the token that did not fit */
                w2 = (short)fe_text_width(linebuf, font);
                if (w2 > widest)
                    widest = w2;
            }
            if (nodraw == 0 && visible) {
                fe_text_set_color(color);
                fe_text_draw((unsigned char *)linebuf, x, y);
            }
            line++;
            if (visible)
                y = (int)(g_text_alpha * DAT_00597999 + y);
            visible = 0;
            if (line >= skip_lines && skip_lines + vis_lines > line)
                visible = 1;
            linebuf[0] = 0;
            if (linew > max_w && tok[0] != ' ' && tok[0] != '\t')
                strcpy(linebuf, (char *)tok);
            linew = (short)fe_text_width(linebuf, font);
        }
        p += toklen;
    }
    if (linew > widest)
        widest = linew;
    if (cur_h != 0)
        *cur_h = (int)((line + 1) * 14 * g_text_alpha);
    if (out_w != 0)
        *out_w = widest;
    if (nodraw == 0 && visible) {
        fe_text_set_color(color);
        fe_text_draw((unsigned char *)linebuf, x, y);
    }
    if (line == 0 && out_w != 0)
        *out_w = linew;
    if (out_lines != 0)
        *out_lines = line + 1;
    return color;
}

/* 0x49f1a0 */
void fe_text_wrap_draw_lines(unsigned char *s, int font, unsigned int color, int x, int y, int max_w, int *out_w,
                             int *cur_h, int *out_lines, int nodraw)
{
    fe_text_wrap_draw(s, font, color, x, y, max_w, out_w, cur_h, out_lines, nodraw, 0x400, 0);
}

/* 0x49f1f0 */
void fe_text_wrap_measure(unsigned char *s, int font, int max_w, int *out_w, int *cur_h, int *out_lines)
{
    fe_text_wrap_draw(s, font, 0, 0, 0, max_w, out_w, cur_h, out_lines, 1, 0x400, 0);
}

/* pixel width of a string in the given font (5 for NULL) */
/* 0x49f240 */
int fe_text_width(char *s, int font)
{
    float x, y, w, h;
    unsigned int saved;

    if (s == 0)
        return 5;
    fe_text_select_font(font);
    if (g_fe_alt_render_mode == 0) {
        saved = g_heap_default_flags;
        g_heap_default_flags = 0x10;
        sfont_measure_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), s, &x, &y, &w, &h);
        g_heap_default_flags = saved;
        return (int)w;
    }
    return (int)(font_measure_text_width_a(s) * DAT_0059799d / g_scr_w);
}

/* width and height of a string through the out pointers (both 0 for NULL/empty) */
/* 0x49f2f0 */
void fe_text_get_extent(char *s, int font, int *w, int *h)
{
    float x, y, fw, fh;
    unsigned int saved = g_heap_default_flags;

    g_heap_default_flags = 0x10;
    if (w != 0)
        *w = 0;
    if (h != 0)
        *h = 0;
    if (s == 0 || *s == 0) {
        g_heap_default_flags = saved;
        return;
    }
    fe_text_select_font(font);
    if (g_fe_alt_render_mode != 0) {
        if (w != 0)
            *w = (int)(font_measure_text_width_a(s) * DAT_005979a1 / g_scr_w);
        g_heap_default_flags = saved;
        return;
    }
    sfont_measure_text(DPTR(void *, fe_font_tab[g_fe_cur_font].obj), s, &x, &y, &fw, &fh);
    g_heap_default_flags = saved;
    if (w != 0)
        *w = (int)fw;
    if (h != 0)
        *h = (int)fh;
}

/* cut s so that it plus "..." fits in max_w, then append "..." */
/* 0x49f400 */
void fe_text_truncate_ellipsis(char *s, int max_w, int font)
{
    int len = strlen(s);
    int ew;

    fe_text_select_font(font);
    if ((short)fe_text_width(s, font) >= max_w) {
        ew = (short)fe_text_width(&DAT_005979a5, font);
        while (len != 0 && (short)fe_text_width(s, font) + ew > max_w) {
            len--;
            s[len] = 0;
        }
        strcat(s, &DAT_005979aa);
    }
}

/* remember the font slot (the two big fonts 0x12/0x24 map to 0) */
/* 0x49f4b0 */
void fe_text_select_font(int font)
{
    if (font == 0x12 || font == 0x24)
        font = 0;
    g_fe_cur_font = font;
}

/* 0x49f4e0 */
void fe_nop(void)
{
}

/* 0x49f4f0 */
void fe_draw_text_truncated(char *s, int x, int y, int font, int align, unsigned int color, int max_w)
{
    char buf[256];

    if (s != 0) {
        strcpy(buf, s);
        fe_text_truncate_ellipsis(buf, max_w, font);
        fe_draw_text_aligned((unsigned char *)buf, x, y, font, align, color);
    }
}

/* compare "m/d/y" strings (locale 0 only): year, then month, then day.  For other locales the original
   compares uninitialised stack; zeros here. */
/* 0x49f590 */
int fe_compare_date_strings(char *a, char *b)
{
    int a1 = 0, a2 = 0, a3 = 0, b1 = 0, b2 = 0, b3 = 0;

    if ((unsigned int)g_lang == 0) {
        sscanf(a, &DAT_005979ae, &a1, &a2, &a3);
        sscanf(b, &DAT_005979b7, &b1, &b2, &b3);
    }
    if (a3 < b3) return -1;
    if (a3 > b3) return 1;
    if (a1 < b1) return -1;
    if (a1 > b1) return 1;
    if (a2 < b2) return -1;
    if (a2 > b2) return 1;
    return 0;
}

/* compare "h:m:s" strings (locale 0 only) */
/* 0x49f680 */
int fe_compare_time_strings(char *a, char *b)
{
    int a1 = 0, a2 = 0, a3 = 0, b1 = 0, b2 = 0, b3 = 0;

    if ((unsigned int)g_lang == 0) {
        sscanf(a, &DAT_005979c0, &a1, &a2, &a3);
        sscanf(b, &DAT_005979c9, &b1, &b2, &b3);
    }
    if (a1 < b1) return -1;
    if (a1 > b1) return 1;
    if (a2 < b2) return -1;
    if (a2 > b2) return 1;
    if (a3 < b3) return -1;
    if (a3 > b3) return 1;
    return 0;
}

/* compare two floats read with %f (locale 0 only; unparsable = 0) */
/* 0x49f770 */
int fe_compare_float_strings(char *a, char *b)
{
    float fa = 0.0f, fb = 0.0f;

    if ((unsigned int)g_lang == 0) {
        if (sscanf(a, &DAT_005979d2, &fa) != 1)
            fa = 0.0f;
        if (sscanf(b, &DAT_005979d5, &fb) != 1)
            fb = 0.0f;
    }
    if (fa < fb)
        return -1;
    if (fa == fb)
        return 0;
    return 1;
}

/* format a dollar amount for the locale in DAT_007c3c10 (exchange rates in the original constants) */
/* 0x49f820 */
void fe_format_currency(char *out, float amount)
{
    CC_F32 float f;

    switch ((unsigned int)g_lang) {
    case 0:
        sprintf(out, &DAT_005979d8, (double)amount);
        break;
    case 1:
        sprintf(out, &DAT_005979df, (double)amount * DAT_00597a2d);
        break;
    case 2:
        sprintf(out, &DAT_005979e8, (double)amount * DAT_00597a35);
        break;
    case 3:
        if (platform_is_variant_0() != 0)
            sprintf(out, &DAT_005979f0, (double)amount * DAT_00597a3d);
        else
            sprintf(out, &DAT_005979fc, (double)amount);
        break;
    case 4:
        sprintf(out, &DAT_00597a04, (double)(amount * DAT_00597a45));
        break;
    case 5:
        f = amount * DAT_00597a4d * DAT_00597a55;
        if (1.0 >= f)
            sprintf(out, &DAT_00597a1a, (double)(f * DAT_00597a5d));
        else
            sprintf(out, &DAT_00597a0c, (double)f);
        break;
    case 6:
        sprintf(out, &DAT_00597a24, (double)amount * DAT_00597a65);
        break;
    }
}

/* draw s at x,y; align 1/4 = right aligned, 2/5 = centred; nothing if empty or alpha is 0 */
/* 0x49f990 */
void fe_draw_text_aligned(unsigned char *s, int x, int y, int font, int align, unsigned int color)
{
    if (font == 0x12 || font == 0x24)
        font = 0;
    if (s == 0 || *s == 0 || (color & 0xff000000) == 0)
        return;
    fe_text_select_font(font);
    if (align == 1 || align == 4)
        x -= (short)fe_text_width((char *)s, font);
    else if (align == 2 || align == 5)
        x -= (short)fe_text_width((char *)s, font) / 2;
    fe_text_set_color(color);
    fe_text_draw(s, x, y);
}

/* aligned text plus a text cursor (box outline) at character index cursor_pos */
/* 0x49fa40 */
void fe_draw_text_with_cursor(unsigned char *s, int x, int y, int font, int align, int c,
                              unsigned int cursor_pos, int w, int extra, int show_cursor)
{
    char buf[1024];
    int curx, w1;
    unsigned int len;

    fe_text_select_font(font);
    if (align == 1 || align == 4)
        x -= (short)fe_text_width((char *)s, font);
    else if (align == 2 || align == 5)
        x -= (short)fe_text_width((char *)s, font) / 2;
    fe_text_set_extra_param(extra);
    fe_text_set_color(c);
    fe_text_draw(s, x, y);
    if (show_cursor == 0)
        return;
    len = strlen((char *)s);
    if (len > cursor_pos) {
        strcpy(buf, (char *)s);
        buf[cursor_pos + 1] = 0;
        w1 = (short)fe_text_width(buf, font);
        buf[cursor_pos] = 0;
        curx = (short)fe_text_width(buf, font) - 1;
        w = w1 - curx;
        if (w < 1)
            w = 7;
    } else {
        curx = (short)fe_text_width((char *)s, font) + (cursor_pos - strlen((char *)s)) * 7;
        w = 7;
    }
    thrashed_draw_rect_outline(x + curx, y + 2, w, 12, extra);
}

/* draw the characters of s one below the other (line step = 0.4 * the value at 0x5c70c4) */
/* 0x49fbb0 */
void fe_draw_text_vertical(char *s, int x, int y, int font, int align, unsigned int color)
{
    short len, i;
    int step, dx;
    char buf[4];

    fe_text_select_font(font);
    step = (int)(DAT_005c70c4 * DAT_00597a75);   /* 0x553a70 is a getter of this global */
    len = (short)strlen(s);
    if (align == 1 || align == 4)
        y -= len * step;
    else if (align == 2 || align == 5)
        y -= (len * step) / 2;
    for (i = 0; i < len; i++) {
        strncpy(buf, s, 1);
        sprintf(buf, &DAT_00597a6d, (unsigned char)s[i]);
        dx = x - (short)fe_text_width(buf, font) / 2;
        fe_text_set_color(color);
        fe_text_draw((unsigned char *)buf, dx, i * step + y);
    }
}

/* 0x49fce0 */
void fe_trigger_hotkey(void)
{
    sim_save_screenshot_tga();
}

/* 0x49fcf0 */
unsigned int fe_stub_return_0x17(void)
{
    return 0x17;
}

typedef int (*cheat_cb_t)(char *, int);

/* call fn(name, value) for the "TR 00-15" entry and for the 22 cheat entries (names stored as chars+9) */
/* 0x49fd00 */
int fe_run_for_each_cheat(void *fn)
{
    cheat_cb_t cb = (cheat_cb_t)fn;
    char buf[256];
    int i, last = 0;
    unsigned int j;

    cb(&DAT_00597a7d, 0x30);
    for (i = 0; i < 0x16; i++) {
        strcpy(buf, ((char **)&DAT_005b856c)[i]);
        for (j = 0; strlen(buf) > j; j++)
            buf[j] -= 9;
        cb(buf, ((int *)&DAT_005b85c4)[i]);
        last = i;
    }
    return last;                                        /* leftover EAX of the original: the last index */
}

/* set the upgrade level of the current car record and play the sound */
/* 0x49fdc0 */
void fe_cheat_apply_effect(int v)
{
    CdbCar car;

    cdb_find_car(0, &g_cur_carid, 0, &car);
    car.upgrade_level = v;
    cdb_put_car(&car);
    racesnd_play_frontend_sfx(0x15, 0x7f);
}

/* advance *pos in the encoded cheat string if key (upper case) matches; 1 when the whole string matched */
/* 0x49fe20 */
int fe_cheat_match_key(int key, int *pos, char *seq)
{
    int c = char_to_upper(key) + 9;

    if ((unsigned char)seq[*pos] == c) {
        (*pos)++;
        if (seq[*pos] == 0)
            return 1;
    } else {
        *pos = 0;
    }
    return 0;
}

#define cheat_pos ((int *)&DAT_0072b5dc)

/* feed one typed key to the cheat code matchers (the original returns leftover EAX values that nobody uses) */
/* 0x49ff10 */
int fe_cheat_check_key(int key)
{
    int ret, i, flag = 0, k, id, v;
    CdbPlayer player;
    CdbCar car;

    if (key == 0)
        return 0;
    key = char_to_upper(key);
    if (!((g_conntype == 0 || g_conntype == 1)
          && (g_trackmode == 3 || g_trackmode == 0 || g_trackmode == 4))) {
        g_flags_d30 &= 2;
        return key;
    }
    ret = fe_cheat_match_key(key, &DAT_0072b5d8, &DAT_005b8560);
    if (ret != 0) {
        racesnd_play_frontend_sfx(0x15, 0x7f);
        DAT_007c480c |= 1;
        ret = cardb_load_all_cars();
    }
    if (g_final_unlock == 0)
        return ret;
    /* "TR" + two digits (0..14) state machine */
    switch (DAT_0072b5a4) {
    case 0:
        if (key == 0x54)
            DAT_0072b5a4++;
        break;
    case 1:
        if (key == 0x52)
            DAT_0072b5a4++;
        else
            DAT_0072b5a4 = 0;
        break;
    case 2:
        if (key >= 0x30 && key <= 0x39) {
            DAT_0072b5a4++;
            DAT_0072b5a8 = (key - 0x30) * 10;
        } else {
            DAT_0072b5a4 = 0;
        }
        break;
    case 3:
        if (key >= 0x30 && key <= 0x39) {
            DAT_0072b5a8 += key - 0x30;
            if (DAT_0072b5a8 >= 0 && DAT_0072b5a8 < 0xf) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                g_flags_d30 |= 2;
                DAT_007c4d34 = DAT_0072b5a8;
            }
        }
        DAT_0072b5a4 = 0;
        break;
    }
    for (i = 0; i < 0x16; i++) {
        if (fe_cheat_match_key(key, &cheat_pos[i], ((char **)&DAT_005b856c)[i]) == 0)
            continue;
        switch (i) {
        case 0:
            if ((DAT_007c480c & 1) == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                DAT_007c480c |= 1;
                flag = 1;
            }
            break;
        case 1:
            if ((DAT_007c480c & 2) == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                DAT_007c480c |= 2;
                flag = 2;
            }
            break;
        case 2:
            if ((DAT_007c480c & 4) == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                DAT_007c480c |= 4;
                flag = 3;
            }
            break;
        case 3:
            if ((DAT_007c480c & 8) == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                DAT_007c480c |= 8;
                flag = 4;
            }
            break;
        case 4:
            if ((DAT_007c480c & 0x10) == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                DAT_007c480c |= 0x10;
                flag = 5;
            }
            break;
        case 5:
            if ((DAT_007c480c & 0x20) == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                DAT_007c480c |= 0x20;
                flag = 6;
            }
            break;
        case 6:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            DAT_007c480c |= 0x3f;
            flag = 1;
            break;
        case 7:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            (*(int *)&g_s_mask_4810) = -1;
            for (k = 0; k < 0x13; k++)
                ui_list_enable_slot(k);
            break;
        case 8:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 1;
            break;
        case 9:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 4;
            break;
        case 10:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 8;
            break;
        case 11:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 0x10;
            break;
        case 12:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 0x20;
            break;
        case 13:
            if (g_trackmode == 4) {
                cdb_find_player_by_id(g_player_id, &player);
                id = *cardb_get_id_ptr(g_car_mode12);
                cdb_create_car_record(&player, id, &car);
                v = cardb_get_user_value_b(g_car_mode12, 0);
                cardb_get_color_rgba(g_car_mode12, v, 0, &car.color_rgba[0], &car.color_rgba[1],
                                     &car.color_rgba[2], &car.color_rgba[3]);
                cdb_put_car(&car);
                cdb_build_car_list();
                racesnd_play_frontend_sfx(0x15, 0x7f);
            }
            break;
        case 14:
            if (g_trackmode == 4)
                fe_cheat_apply_effect(0);
            break;
        case 15:
            if (g_trackmode == 4)
                fe_cheat_apply_effect(1);
            break;
        case 16:
            if (g_trackmode == 4)
                fe_cheat_apply_effect(2);
            break;
        case 17:
            if (g_trackmode == 4)
                fe_cheat_apply_effect(3);
            break;
        case 18:
            if (g_trackmode == 4 && career_adjust_career_value(g_player_id, 5000000.0f) == 0)
                racesnd_play_frontend_sfx(0x15, 0x7f);
            break;
        case 19:
            cdb_unlock_all_tierdefs(g_player_id);
            racesnd_play_frontend_sfx(0x15, 0x7f);
            break;
        case 20:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 0x40;
            break;
        case 21:
            racesnd_play_frontend_sfx(0x15, 0x7f);
            g_flags_d30 |= 0x80;
            break;
        }
    }
    ret = i - 1;                                        /* leftover EAX: last loop index */
    if (flag == 0)
        return ret;
    cardb_load_all_cars();
    id = -1;
    switch (flag - 1) {
    case 0: id = DAT_005b846c; break;
    case 1: id = DAT_005b8470; break;
    case 2: id = DAT_005b8474; break;
    case 3: id = DAT_005b8478; break;
    case 4: id = DAT_005b847c; break;
    case 5: id = DAT_005b8480; break;
    }
    ret = id;
    if (id != -1)
        ret = cardb_id_ptr_to_index(&id);               /* the original only stores this under an always false flag */
    return ret;
}

/* append a backslash unless the path already ends with one (also appended to an empty path) */
/* 0x4a0540 */
void fe_path_add_backslash(char *path)
{
    int len = strlen(path);

    if (len != 0 && path[len - 1] == '\\')
        return;
    strcat(path, &DAT_00597a87);
}

/* copy src to dst in 512 byte blocks: -1 if either open fails (handles leaked), 1 on a short write, else 0 */
/* 0x4a05b0 */
int fe_copy_file(char *dst, char *src)
{
    FILE *fs, *fd;
    char buf[512];
    int result;
    unsigned int n, w;

    fs = nfs4_fopen(src, &DAT_00597a89);
    fd = nfs4_fopen(dst, &DAT_00597a8c);
    if (fs == 0 || fd == 0)
        return -1;
    result = 0;
    for (;;) {
        n = fread(buf, 1, 0x200, fs);
        if (n == 0)
            break;
        w = fwrite(buf, 1, n, fd);
        if (n != w) {
            result = 1;
            break;
        }
    }
    fclose(fs);
    fclose(fd);
    return result;
}

/* index of the 12-byte entry whose dword at +8 equals value, or -1 */
/* 0x4a0660 */
int fe_find_index_by_field8(void *table, int count, int value)
{
    int i;

    for (i = 0; i < count; i++)
        if (*(int *)((char *)table + i * 12 + 8) == value)
            return i;
    return -1;
}
