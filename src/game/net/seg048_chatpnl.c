/* seg048: chat panel screen of the network lobby (chatpnl_*): image table, geometry, screen
   init/update/exit, panel drawing, key and mouse handling. Image entries are 10 bytes
   (short x, y, w, h, slot) in the table at 0x681724..0x6817ec. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);



#define IMG_TABLE       ((void *)&DAT_00681724)

#define W16(w, off) (*(short *)((char *)(w) + (off)))
#define W8(w, off)  (*(unsigned char *)((char *)(w) + (off)))
/* g_buttons: the 4 button entries (pointer slots; int in datasyms.tsv) */
#define G_BUTTONS   ((MenuEntry **)&g_buttons)

/* loads one named image and fills the entry at addr; w < 0: width/height from the image */
static void load_entry(short *addr, char *name, int w, int h)
{
    unsigned int *img;
    short *e = addr;
    int slot = thrashed_find_or_load_image_ex(name, &img);

    e[4] = (short)slot;
    e[0] = (short)(img[3] & 0xfff);
    e[1] = (short)((img[3] << 4) >> 0x14);
    if (w < 0) {
        e[2] = *(short *)((char *)img + 4);
        e[3] = *(short *)((char *)img + 6);
    } else {
        e[2] = (short)w;
        e[3] = (short)h;
    }
}

/* loads the ~20 panel images into the entry table (only when not in the in-game window mode) */
/* 0x45e640 */
void chatpnl_load_images(void)
{
    if (g_fe_alt_render_mode != 0)
        return;
    load_entry((short *)&DAT_00681724, (char *)&DAT_0059396e, -1, 0);
    load_entry((short *)&DAT_0068172e, (char *)&DAT_00593973, -1, 0);
    load_entry((short *)&DAT_00681738, (char *)&DAT_00593978, -1, 0);
    load_entry((short *)&DAT_00681742, (char *)&DAT_0059397d, -1, 0);
    load_entry((short *)&DAT_0068174c, (char *)&DAT_00593982, -1, 0);
    load_entry((short *)&DAT_00681756, (char *)&DAT_00593987, -1, 0);
    load_entry((short *)&DAT_00681760, (char *)&DAT_0059398c, -1, 0);
    load_entry((short *)&DAT_0068176a, (char *)&DAT_00593991, -1, 0);
    load_entry((short *)&DAT_0068177e, (char *)&DAT_00593996, -1, 0);
    load_entry((short *)&DAT_00681788, (char *)&DAT_0059399b, -1, 0);
    load_entry((short *)&DAT_00681792, (char *)&DAT_005939a0, 0x15, 0x15);
    load_entry((short *)&DAT_0068179c, (char *)&DAT_005939a5, 0x15, 0x15);
    load_entry((short *)&DAT_006817a6, (char *)&DAT_005939aa, 0xf, 0xf);
    load_entry((short *)&DAT_006817b0, (char *)&DAT_005939af, 0x10, 0x10);
    load_entry((short *)&DAT_006817ba, (char *)&DAT_005939b4, 0x10, 0x10);
    load_entry((short *)&DAT_006817c4, (char *)&DAT_005939b9, 0x10, 0x10);
    load_entry((short *)&DAT_006817ce, (char *)&DAT_005939be, 0x10, 0x10);
    load_entry((short *)&DAT_006817d8, (char *)&DAT_005939c3, 0x10, 0x10);
    load_entry((short *)&DAT_006817e2, (char *)&DAT_005939c8, 0x10, 0x10);
    if ((g_render_flags & 1) == 0)
        load_entry((short *)&DAT_00681774, (char *)&DAT_005939cd, -1, 0);
}

/* widget geometry of the sliding panel: size 0x23d x 0x40, animation state pointers */
/* 0x45ed40 */
void chatpnl_init_geom_a(void *widget)
{
    W16(widget, 0xc) = 0x23d;
    W16(widget, 0xe) = 0x40;
    *(void **)PSLOT(MenuEntry, widget, 0x7c) = (void *)&g_visible;   /* pointer slots of the panel entry (a MenuEntry) */
    *(void **)PSLOT(MenuEntry, widget, 0x84) = (void *)&g_anim_dirty;
    g_visible = 1;
    g_anim_dirty = 1;
}

/* widget geometry of the collapsed variant: 200 x 0x40 and hit rectangles */
/* 0x45ed90 */
void chatpnl_init_geom_b(void *widget)
{
    W16(widget, 0xc) = 200;
    W16(widget, 0xe) = 0x40;
    W16(widget, 0x64) = 0x1b8;
    W16(widget, 0x66) = 0x17c;
    W16(widget, 0x6a) = 200;
    W16(widget, 0x6c) = 0x40;
    W16(widget, 0x70) = 0xcf;
    W16(widget, 0x6e) = 0x19f;
    W16(widget, 0x72) = 0x1d;
    W16(widget, 0x74) = 0x1d;
}

/* clears the host flag and the input buffer, re-inits the chat list */
/* 0x45ee00 */
int chatpnl_clear_input(int p1)
{
    g_d4d3c = 0;
    (&g_input_buf)[0] = 0;
    chatlist_init(p1);
    return 0;
}

/* 0x45ee30 */
int chatpnl_return_zero(void)
{
    return 0;
}

/* screen init: version string, button lookup + click callbacks, window rectangle */
/* 0x45ee50 */
int chatpnl_init_screen(MenuScreen *screen)
{
    int i;
    char *name;
    MenuEntry *btn;

    sprintf((&g_version_str), "Version: %s", &g_local_version);
    if (npsq_get_state(2) != 0) {
        g_conntype = 4;
        g_d6518 = 3;
    }
    W8(screen->parent_panel, 8) &= 0x7e;
    if (g_conntype < 2) {
        memclear((void *)(IMG_TABLE), 200);
        W8(screen->parent_panel, 8) |= 0x81;
        return 0;
    }
    name = menu_get_current_screen_name();
    g_visible = 0;
    if (g_fe_alt_render_mode == 0)
        g_lobby_done = g_fe_alt_render_mode;
    else if (strcmp(name, "pause") == 0)
        g_visible = 1;
    if (g_fe_alt_render_mode == 0) {
        chatpnl_load_images();
        for (i = 0; i < 4; i++) {
            switch (i) {
            case 0:
                btn = ui_find_entry_by_name(screen, "bChat");
                G_BUTTONS[i] = btn;
                *(void **)PSLOT(MenuEntry, G_BUTTONS[i], 0x84) = (void *)chatpnl_send_input_chat;
                break;
            case 1:
                btn = ui_find_entry_by_name(screen, "bWhisper");
                G_BUTTONS[i] = btn;
                *(void **)PSLOT(MenuEntry, G_BUTTONS[i], 0x84) = (void *)chatpnl_send_input_whisper;
                break;
            case 2:
                btn = ui_find_entry_by_name(screen, "bBoot");
                G_BUTTONS[i] = btn;
                *(void **)PSLOT(MenuEntry, G_BUTTONS[i], 0x84) = (void *)chatlist_boot_selected;
                break;
            case 3:
                btn = ui_find_entry_by_name(screen, "bAddRemoveBuddy");
                G_BUTTONS[i] = btn;
                *(void **)PSLOT(MenuEntry, G_BUTTONS[i], 0x84) = (void *)chatlist_toggle_buddy_selected;
                break;
            }
        }
        chatlist_select_default_tab();
    }
    g_win_t = 0x18a;
    g_win_r = 0x266;
    g_win_b = 0x199;
    g_win_l = 0x113;
    return 0;
}

/* per-frame session check; returns the screen result code (0, 3, 6 or 0xb) */
/* 0x45f060 */
int chatpnl_update(MenuScreen *screen)
{
    chatlist_update(screen);
    if ((*(unsigned short *)&g_is_host) == 0 && (*(unsigned short *)&g_hs_flag_ce) == 0x21) {
        packet_wait_all_acks(0x3c, 0x21, 0);
        ui_close();
        return 0xb;
    }
    if (g_d651c == 2 && g_demo == 0 && npsq_get_state(5) == 0) {
        if ((*(unsigned short *)&g_is_host) != 0) {
            if (g_d4d3c != 0 && room_host_game_session() == 0) {
                g_d4d3c = 0;
                npsq_post_command(0x17, 0, 0);
                npsq_post_command(0xf, 0, 0);
            }
        } else if (npsq_has_server_connection() != 0 && (*(int *)&g_ready) != 0) {
            if (room_join_game_session() == 0) {
                g_d4d3c = 0;
                (*(int *)&g_ready) = 0;
                (*(int *)&g_8535ac) = 0;
                npsq_post_command(0x17, 0, 0);
                npsq_post_command(0xf, 0, 0);
            }
        }
    }
    if (g_conntype < 2) {
        if (screen != NULL && screen->parent_panel != NULL)
            W8(screen->parent_panel, 8) |= 0x81;
        return 0;
    }
    if (g_lobby_done == 0 && menucom_poll_state_changes() == 0 && menucom_start_session_handshake() != 0) {
        menucom_finalize_lobby();
        g_lobby_done = 1;
        if (g_d651c == 2) {
            (*(int *)&g_ready) = 0;
            if (g_demo == 0)
                npsq_end_wait(1);
            if ((*(unsigned short *)&g_net_abort) != 0) {
                g_lobby_done = 0;
                npsq_post_command(0x17, 0, 0);
                npsq_post_command(0xf, 0, 0);
                return 0;
            }
        }
        return 6;
    }
    if ((*(unsigned short *)&g_net_abort) != 0) {
        if (g_d651c == 2)
            return 0;
        g_visible = 0;
        g_hover = 0;
        g_d4d3c = 0;
        return 3;
    }
    return 0;
}

/* 0x45f270 */
int chatpnl_exit_screen(MenuScreen *screen)
{
    W8(screen->parent_panel, 8) &= 0x7e;
    g_visible = 0;
    chatlist_exit_noop();
    memclear((void *)(IMG_TABLE), 200);
    return 0;
}

/* 0x45f2b0 */
void chatpnl_toggle_visible(void)
{
    g_visible = (unsigned short)(g_visible == 0);
    g_anim_dirty = 1;
}

/* advances the slide animation of the panel widget (width at +0xc) by a time-based step */
/* 0x45f2e0 */
void chatpnl_calc_anim_phase(void *widget)
{
    float now = (float)g_ticks * DAT_00593a0a;
    int phase;

    if (**(int **)PSLOT(MenuEntry, widget, 0x84) == 0)
        return;
    if (g_anim_last > now) {
        phase = 1;
        g_anim_last = now;
    } else if (now + DAT_00593a0e > g_anim_last) {
        phase = 3;
        g_anim_last = now;
    } else {
        phase = (int)((now - g_anim_last) * DAT_00593a12);
        if ((short)phase != 0)
            g_anim_last = now;
    }
    if ((short)phase > 0x23d)
        phase = 0x23d;
    if (**(short **)PSLOT(MenuEntry, widget, 0x7c) != 0) {
        /* closing: width shrinks towards the collapsed width at +0x6a */
        if (W16(widget, 0xc) > W16(widget, 0x6a))
            W16(widget, 0xc) = (short)(W16(widget, 0xc) - phase);
        if (W16(widget, 0xc) < W16(widget, 0x6a))
            W16(widget, 0xc) = W16(widget, 0x6a);
        if (W16(widget, 0xc) == W16(widget, 0x6a))
            g_anim_dirty = 0;
    } else {
        /* opening: width grows to 0x23d */
        if (W16(widget, 0xc) < 0x23d)
            W16(widget, 0xc) = (short)(W16(widget, 0xc) + phase);
        if (W16(widget, 0xc) > 0x23d) {
            W16(widget, 0xc) = 0x23d;
            g_anim_dirty = 0;
        } else if (W16(widget, 0xc) == 0x23d) {
            g_anim_dirty = 0;
        }
    }
}

/* fade-out alpha of the later phases, at least 0x20 */
static unsigned char notify_fade_alpha(float d)
{
    unsigned char a = (unsigned char)(int)(DAT_00593a2e - (d + DAT_00593a3e) * DAT_00593a2e * DAT_00593a52);

    if (a < 0x20)
        a = 0x20;
    return a;
}
#define NOTIFY_COLOR(a) ((((unsigned int)(a)) << 24) + 0xffffff)

/* "new message" notification image: timeline of eased moves/fades keyed on the float bits of
   the elapsed time (the original compares the raw bits as signed ints) */
/* 0x45f440 */
void chatpnl_draw_notify_anim(void)
{
    CC_F32 float cur;
    CC_F32 float d;
    CC_F32 float t;
    unsigned char alpha;
    int x, y, bits;

    if ((g_notify_flags & 1) == 0) {
        g_notify_flags |= 1;
        g_notify_cur = (float)g_ticks * DAT_00593a16;
    }
    cur = (float)g_ticks * DAT_00593a16;
    if ((g_notify_flags & 2) == 0) {
        g_notify_flags |= 2;
        g_notify_base = cur;
    }
    alpha = 0xff;
    if (cur + DAT_00593a1a > g_notify_cur)
        g_notify_cur = cur + DAT_00593a1a;
    d = cur - g_notify_base;
    g_notify_cur = cur;
    bits = *(int *)&d;

    if (bits < 0x40000000) {
        t = d * DAT_00593a1e + DAT_00593a1e;
        x = (int)(DAT_00593a26 - sin_rev(t) * DAT_00593a22);
        y = (int)(cos_rev(t) * DAT_00593a22 + DAT_00593a2a);
        alpha = (unsigned char)(int)(d * DAT_00593a2e * DAT_00593a1e);
        if (alpha < 0x20)
            alpha = 0x20;
        thrashed_draw_image_tinted(DAT_00681786, x + g_xoff, y, NOTIFY_COLOR(alpha));
        return;
    }
    if (bits < 0x402cf566) {
        t = (d + DAT_00593a32) * DAT_00593a36;
        x = (int)(t * DAT_00593a3a + DAT_00593a26);
        thrashed_draw_image(DAT_00681786, x + g_xoff, 0x196);
        return;
    }
    if (bits < 0x40800000) {
        CC_F32 float t40 = d + DAT_00593a3e;
        CC_F32 float t3c = t40 * DAT_00593a42;
        CC_F32 float t38 = t3c * DAT_00593a46 + DAT_00593a4a;
        y = (int)(DAT_00593a4e - t38 * t40);
        alpha = notify_fade_alpha(d);
        thrashed_draw_image_tinted(DAT_00681786, g_xoff + 0xf5, y, NOTIFY_COLOR(alpha));
        return;
    }
    if (bits < 0x4081b333) {
        t = (d + DAT_00593a56) * DAT_00593a5a * DAT_00593a5e + DAT_00593a62;
        x = (int)(DAT_00593a6a - sin_rev(t) * DAT_00593a66);
        y = (int)(cos_rev(t) * DAT_00593a66 + DAT_00593a6e);
        alpha = notify_fade_alpha(d);
        thrashed_draw_image_tinted(DAT_00681786, x + g_xoff, y, NOTIFY_COLOR(alpha));
        return;
    }
    if (bits < 0x408b4ccd) {
        t = (d + DAT_00593a72) * DAT_00593a76;
        x = (int)(t * DAT_00593a7a + DAT_00593a7e);
        alpha = notify_fade_alpha(d);
        thrashed_draw_image_tinted(DAT_00681786, x + g_xoff, 0x50, NOTIFY_COLOR(alpha));
        return;
    }
    if (bits < 0x40905538) {
        t = (d + DAT_00593a82) * DAT_00593a86;
        x = (int)(t * DAT_00593a8a + DAT_00593a8e);
        y = (int)(t * DAT_00593a92 + DAT_00593a96);
        alpha = notify_fade_alpha(d);
        thrashed_draw_image_tinted(DAT_00681786, x + g_xoff, y, NOTIFY_COLOR(alpha));
        return;
    }
    if (bits < 0x40a6eed2) {
        t = (d + DAT_00593a9a) * DAT_00593a9e;
        x = (int)(t * DAT_00593aa2 + DAT_00593aa6);
        alpha = notify_fade_alpha(d);
        thrashed_draw_image_tinted(DAT_00681786, x + g_xoff, 0x3f, NOTIFY_COLOR(alpha));
        return;
    }
    if (bits > 0x40e6eed2)
        g_notify_base = cur;
}

/* draws the sliding chat panel (images, gradient edges, text panels, input line, chat list) */
/* 0x45f990 */
int chatpnl_draw(void *screen, int p2, int p3)
{
    int x0, y1, xr, y2, p;

    (void)p2;  /* register params of the original, unused */
    (void)p3;
    fe_draw_text_aligned((unsigned char *)(&g_version_str), 0x21c, 3, 0, 0, 0xffffe440);
    if (g_conntype < 2)
        return 0;
    if (g_fe_alt_render_mode != 0) {
        MenuScreen *cur = menu_get_current_screen();
        if (strcmp(cur->name, "pause") == 0)
            return chatpnl_draw_ingame_window();
        return 0;
    }
    x0 = W16(screen, 0xc) - 200;
    g_xoff = x0;
    if (DAT_0068172c == 0) {
        if (g_conntype < 2)
            return 0;
        chatpnl_load_images();
    }
    thrashed_draw_image(DAT_0068174a, DAT_00681742 + x0, DAT_00681744);
    thrashed_draw_image(DAT_00681740, DAT_00681738 + x0, DAT_0068173a);
    if (W16(screen, 0xc) < 0x23d) {
        thrashed_draw_image(DAT_0068172c, DAT_00681724 + x0, DAT_00681726);
        thrashed_draw_image(DAT_00681736, DAT_0068172e + x0, DAT_00681730);
        y1 = DAT_00681726 + DAT_0068172a;
        xr = DAT_00681724 + DAT_00681728;
        y2 = DAT_00681730;
        thrashed_fill_rect_hgradient(DAT_00681724 + x0, y1, xr, y2, 0xff001129, 0xff001129);
        p = xr + x0 - 3;
        thrashed_fill_rect_hgradient(p, y1, p + 1, y2, 0xff00105b, 0xff00105b);
        thrashed_fill_rect_hgradient(p + 1, y1, p + 2, y2, 0xff000008, 0xff000008);
        thrashed_fill_rect_hgradient(p + 2, y1, p + 3, y2, 0xff00315b, 0xff00315b);
        chatpnl_draw_text_panel(x0 + 0x113, 0x77, 0x153, 0x78);
        chatpnl_draw_text_panel(x0 + 0x113, 0x10e, 0x153, 0x78);
        chatpnl_draw_icon_at(g_xoff + 0x16c, 0x110);
        thrashed_draw_image(DAT_00681754, x0 + 0x10a, 0x105);
        chatpnl_draw_input_frame();
        chat_update(x0 + 0x113, 0x10e);
        chat_draw_input_line((&g_input_buf), x0 + 0x113, 0x18a);
        chatlist_draw(x0);
    }
    chatpnl_draw_spin_button(x0);
    chatpnl_draw_notify_anim();
    return 0;
}

/* 0x45fc90 */
void chatpnl_draw_icon_at(int x, int y)
{
    thrashed_draw_image(DAT_0068175e, x - 3, y + 1);
}

/* outline of the chat input box */
/* 0x45fcc0 */
void chatpnl_draw_input_frame(void)
{
    thrashed_draw_rect_outline(g_xoff + 0x113, 0x18a, 0x153, 0xf, 0xff004b5a);
    thrashed_draw_rect_outline(g_xoff + 0x114, 0x18b, 0x151, 0xd, 0xffffffff);
}

/* three nested outlines plus alternating scanline fill (unless g_gfx_flags & 1) */
/* 0x45fd10 */
void chatpnl_draw_text_panel(int x, int y, int w, int h)
{
    int i, n;
    unsigned int color;

    y++;
    h -= 2;
    thrashed_draw_rect_outline(x, y, w, h, 0xff004bbe);
    w -= 2;
    h -= 2;
    y++;
    x++;
    thrashed_draw_rect_outline(x, y, w, h, 0xff000006);
    w -= 2;
    h -= 2;
    y++;
    x++;
    thrashed_draw_rect_outline(x, y, w, h, 0xff000006);
    if ((g_render_flags & 1) == 0) {
        x += 2;
        y += 2;
        w -= 4;
        h -= 4;
        n = 1;
        for (i = 0; i < h; i++) {
            if (n % 4 < 2)
                color = 0xff02132a;
            else
                color = 0xff000f26;
            thrashed_draw_line(x, y, x + w, y, color, color);
            y++;
            n++;
        }
    }
}

/* up/down scroll arrows of one of the two list panels (which == 1: lower chat panel) */
/* 0x45fe20 */
void chatpnl_draw_scroll_arrows(int which, int hover_up, int hover_down)
{
    short up[5], down[5];

    bcopy((void *)&DAT_006817b0, up, 10);
    if (which == 1)
        up[1] = 0x10e;
    else
        up[1] = 0x77;
    up[0] = (short)(g_xoff + 0x267);
    if (up[0] < 0x280) {
        if (hover_up == 0)
            up[4] = DAT_006817cc;
        else if (mouse_point_in_xywh(up[0], up[1], up[2], up[3]) != 0)
            up[4] = DAT_006817c2;
        thrashed_draw_image(up[4], up[0], up[1]);
        bcopy((void *)&DAT_006817ce, down, 10);
        if (which == 1)
            down[1] = 0x176;
        else
            down[1] = 0xdf;
        down[0] = (short)(g_xoff + 0x267);
        if (hover_down == 0)
            down[4] = DAT_006817ea;
        else if (mouse_point_in_xywh(down[0], down[1], down[2], down[3]) != 0)
            down[4] = DAT_006817e0;
        thrashed_draw_image(down[4], down[0], down[1]);
        thrashed_fill_rect_hgradient(up[0], up[1] + up[3], up[0] + up[2], down[1], 0xff0851bd, 0xff0851bd);
    }
}

/* in-game (pause menu) chat window: framed translucent box, hover test, scaled text */
/* 0x45ffa0 */
int chatpnl_draw_ingame_window(void)
{
    int l, t, r, b;

    if ((*(unsigned short *)&g_net_abort) != 0 || g_d6518 == 0)
        return 0;
    l = 0x280 / 2 - 0xa9;
    t = 0x119;
    r = 0x280 / 2 + 0xaa;
    b = 0x1a0;
    g_win_t = t;
    g_win_b = b;
    g_win_l = l;
    g_win_r = r;
    thrashed_fill_rect_gradient(l, t, r, b, 0x7f000008, 0x7f000008, 0x7f000011, 0x7f000011);
#define G(x1, y1, x2, y2, c) thrashed_fill_rect_gradient(x1, y1, x2, y2, c, c, c, c)
    G(l - 2, t - 2, r + 2, t - 1, 0xff000040);
    G(l - 1, t - 1, r + 1, t, 0xff000008);
    G(l - 2, t - 1, l - 1, b + 2, 0xff000040);
    G(l - 1, t, l, b + 1, 0xff000008);
    G(r + 2, t - 1, r + 1, b + 2, 0xff000040);
    G(r + 1, t, r, b + 1, 0xff000008);
    G(l + 0x59, t, l + 0x5a, b - 0x11, 0xff000040);
    G(l + 0x5a, t, l + 0x5b, b - 0x11, 0xff000008);
    G(l + 0x5b, t, l + 0x5c, b - 0x11, 0xff000040);
    G(l, b - 0x11, r, b - 0x10, 0xff000008);
    G(l - 1, b - 0x10, r + 1, b - 0xf, 0xff000040);
    G(l, b - 0xf, r, b - 0xe, 0xff000008);
    G(l - 2, b + 1, r + 2, b + 2, 0xff000040);
    G(l - 1, b, r + 1, b + 1, 0xff000008);
    if (mouse_point_in_xywh(l, t, r - l, b - t) != 0 && ui_is_active() == 0) {
        if ((*(unsigned short *)&g_net_abort) == 0 && g_d6518 != 0) {
            g_hover = 1;
        } else {
            g_hover = 0;
            g_visible = 0;
        }
        G(l - 1, b - 0xf, r + 1, b - 0xe, 0xffffffff);
        G(l - 1, b - 0xf, l, b + 1, 0xffffffff);
        G(r, b - 0xf, r + 1, b + 1, 0xffffffff);
        G(l - 1, b, r + 1, b + 1, 0xffffffff);
    } else {
        g_hover = 0;
    }
#undef G
    font_save_scale();
    fe_text_set_params23(0.6f);
    chat_update(l, t - 2);
    chat_draw_input_line((&g_input_buf), l + 2, b - 0xe);
    font_restore_scale();
    return 0;
}

/* spinning refresh button: hover test, rotating image, pulsing overlay */
/* 0x4603d0 */
void chatpnl_draw_spin_button(int x)
{
    int a, v, hit;
    unsigned int color;

    a = (g_ticks * 2) % 0x200;
    v = a % 0x200;
    if (v >= 0x100)
        v = 0x1ff - v;
    color = ((unsigned int)v << 24) + 0xffffff;
    hit = mouse_point_in_xywh(x + 0xcf, 0x19f, 0x1d, 0x1d);
    if (hit == 0) {
        if ((g_render_flags & 1) != 0) {
            thrashed_draw_image(DAT_00681768, x + 0xcf, 0x19f);
            return;
        }
        g_spin_angle -= 5;
        thrashed_draw_image_rotated(DAT_00681768, x + 0xde, 0x1ae, 0, g_spin_angle, 1.0f);
    } else {
        if ((g_render_flags & 1) != 0) {
            thrashed_draw_image(DAT_00681772, x + 0xcf, 0x19f);
            return;
        }
        if (DAT_0068177c != 0)
            thrashed_draw_image_tinted(DAT_0068177c, x + 0xbd, 0x18d, color);
        g_spin_angle -= 10;
        thrashed_draw_image_rotated(DAT_00681772, x + 0xde, 0x1ae, 0, g_spin_angle, 1.0f);
    }
}

/* 0x460540 */
void chatpnl_draw_image_centered_x(int x, int y)
{
    thrashed_draw_image(DAT_006817ae, x - (DAT_006817aa >> 1), y);
}

/* marker image centered on x, optionally with a pulsing overlay */
/* 0x460580 */
void chatpnl_draw_marker(int pulse, int x, int y)
{
    int a, v;

    y -= 5;
    x -= DAT_006817a0 >> 1;
    if (pulse != 0) {
        if ((g_render_flags & 1) != 0) {
            thrashed_draw_image(DAT_006817a4, x, y);
            return;
        }
        a = (g_ticks * 2) % 0x200;
        v = a % 0x200;
        if (v >= 0x100)
            v = 0x1ff - v;
        thrashed_draw_image(DAT_0068179a, x, y);
        thrashed_draw_image_tinted(DAT_006817a4, x, y, ((unsigned int)v << 24) + 0xffffff);
        return;
    }
    thrashed_draw_image(DAT_0068179a, x, y);
}

/* key handler: returns 2 when consumed */
/* 0x460660 */
int chatpnl_handle_key(short key)
{
    int res = 0;
    MenuScreen *cur;

    chatlist_handle_key((int)key);
    if (g_fe_alt_render_mode == 0)
        res = chatpnl_handle_scroll_click(key);
    if (res == 0) {
        if (g_fe_alt_render_mode != 0) {
            cur = menu_get_current_screen();
            if (strcmp(cur->name, "pause") != 0)
                return 0;
            if (chatpnl_hit_test_window() == 0)
                return 0;
        }
        res = chat_edit_input_key((int)key, (&g_input_buf));
    }
    if (res == 0)
        res = 2;
    return res;
}

/* key 0xd (click): hit tests the four 16x16 scroll arrows */
/* 0x4606f0 */
int chatpnl_handle_scroll_click(short key)
{
    if (key == 0xd && g_gl_dblclick != 0 && g_fe_alt_render_mode == 0) {
        if (mouse_point_in_xywh(g_xoff + 0x267, 0x10e, 0x10, 0x10) != 0) {
            chat_handle_scroll_key(0x4800);
            return 2;
        }
        if (mouse_point_in_xywh(g_xoff + 0x267, 0x176, 0x10, 0x10) != 0) {
            chat_handle_scroll_key(0x5000);
            return 2;
        }
        if (mouse_point_in_xywh(g_xoff + 0x267, 0x77, 0x10, 0x10) != 0) {
            chatlist_handle_scroll_key(0x4800);
            return 2;
        }
        if (mouse_point_in_xywh(g_xoff + 0x267, 0xdf, 0x10, 0x10) != 0) {
            chatlist_handle_scroll_key(0x5000);
            return 2;
        }
    }
    return 0;
}

/* mouse over the chat window (two layouts) and no UI active; sets and returns g_hover */
/* 0x460800 */
int chatpnl_hit_test_window(void)
{
    if (g_fe_alt_render_mode != 0) {
        if (mouse_point_in_xywh(g_win_l, g_win_t, g_win_r - g_win_l, g_win_b - g_win_t) != 0 && ui_is_active() == 0) {
            g_hover = 1;
        } else {
            g_hover = 0;
        }
    } else {
        if (mouse_point_in_xywh(g_xoff + 0x10a, 0x105, 0x175, 0xb7) != 0 && ui_is_active() == 0) {
            g_hover = 1;
        } else {
            g_hover = 0;
        }
    }
    return g_hover;
}

/* true for the chat/whisper/buddy buttons; otherwise refreshes the lobby list in online mode */
/* 0x4608c0 */
int chatpnl_is_chat_button(int *entry)
{
    if (*entry != 0x28 && ui_str_list_contains(PFIELD(MenuEntryHeader, &((MenuEntry *)entry)->hdr, codelink), "bChat") == 0 &&
        ui_str_list_contains(PFIELD(MenuEntryHeader, &((MenuEntry *)entry)->hdr, codelink), "bWhisper") == 0 &&
        ui_str_list_contains(PFIELD(MenuEntryHeader, &((MenuEntry *)entry)->hdr, codelink), "bAddRemoveBuddy") == 0) {
        if (g_d651c != 2)
            return 0;
        if (lobby_list_take_dirty() != 0)
            lobby_list_find_by_name(&g_roomname);
    }
    return 1;
}

/* returns the signed short at 0x681714 (the visible word, read as the high half of 0x681712) */
/* 0x460940 */
int chatpnl_get_spin_angle_hi(void)
{
    return (*(short *)&g_visible);
}

/* 0x460950 */
int chatpnl_get_dirty_flag(void)
{
    return g_anim_dirty;
}

/* 0x460960 */
void chatpnl_draw_window_corner(void)
{
    mouse_set_position(0, g_win_l + 10, g_win_t + 10);
}

/* 0x460990 */
int chatpnl_get_window_width(void)
{
    return g_win_r - g_win_l;
}

/* button table entry idx: optional +0x5c value, bit0 of +8 = !hide, bit7 = !enable */
/* 0x4609b0 */
void chatpnl_set_button_flags(int idx, int hide, int enable, char *val)
{
    MenuEntry *btn = G_BUTTONS[idx];

    if (val != NULL)
        ((MenuEntryButton *)btn)->text = val;
    if (hide != 0)
        W8(btn, 8) &= 0xfe;
    else
        W8(btn, 8) |= 0x01;
    if (enable != 0)
        W8(btn, 8) &= 0x7f;
    else
        W8(btn, 8) |= 0x80;
}

/* click callback of bChat */
/* 0x460a10 */
int chatpnl_send_input_chat(void)
{
    if ((&g_input_buf)[0] != 0) {
        chat_send_message(0, (&g_input_buf), 0);
        (&g_input_buf)[0] = 0;
    }
    return 0;
}

/* click callback of bWhisper */
/* 0x460a50 */
int chatpnl_send_input_whisper(void)
{
    if ((&g_input_buf)[0] != 0) {
        chatlist_send_chat((&g_input_buf));
        (&g_input_buf)[0] = 0;
    }
    return 0;
}
