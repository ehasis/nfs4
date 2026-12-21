/* seg107: in-race HUD core (hud_*): per-view state blocks, layout tables (hud%d.pos), font/texture
   loading, race/cop panel dispatch, standings, lap delta, start lights.
   Layout notes: one view-state block is 0x60 bytes (24 dwords) at 0x7c3d68 + view*0x60 (view 2 at
   0x7c3e28); layout tables hold 5 modes x 16 elements, element stride 0xa0, mode stride 0x20. */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

#define g_hud_view_state_base ((unsigned int *)&g_hud_view_state)
#define g_hud_standings    ((unsigned int *)&DAT_008108bc)   /* 7 dwords per entry */
#define g_target_entry(view, slot) ((int *)((char *)&DAT_00810abc + (view) * 0x140 + (slot) * 0x28))

typedef void (__stdcall *drawquad_fn)(void *, void *, void *, void *);
typedef void (__stdcall *drawquadmesh_fn)(int, void *, void *);

/* reset the 0x60-byte state block of one view: enable flags, 16 element flags, gauge style */
/* 0x4ce480 */
void hud_reset_state(void)
{
    g_cycle_modes = 1;
    DAT_007c3cac = 1;
    hud_reset_player(0);
    hud_reset_player(1);
    hud_reset_player(2);
    g_hud_mode = 1;
    rs_cam_cfg = 4;
    DAT_007c3db8 = 2;
    DAT_007c3d78 = 1;
    DAT_007c3d7c = 1;
    rs_cfg_3d70 = 0;
    DAT_007c3d74 = 0;
    hud_set_layout(g_conntype == 1, g_scr_w < 0x200);
}

/* initialise one view-state block */
/* 0x4ce520 */
void hud_reset_player(int idx)
{
    unsigned int *s = g_hud_view_state_base + idx * 24;
    int i;

    s[0] = 1;
    s[1] = 0;
    s[0x13] = 1;
    s[0x12] = 0x3f800000;                       /* 1.0f */
    for (i = 0; i < 0x10; i++)
        s[2 + i] = 1;
    s[6] = 0;
    s[0x15] = 2;
    s[0x17] = 0;
    if (g_lang != 0)
        s[0x16] = 3;
    else
        s[0x16] = 1;
    s[0x14] = 1;
}

/* load the HUD font and fill the five font-scale globals from the screen width */
/* 0x4ce5e0 */
void hud_load_font(void)
{
    int w = g_scr_w;

    font_load();
    g_font_color = 0xffc0c0c0;
    font_set_scale(1.0f);
    if (w < 0x200) {
        if (w <= 0x140) {
            (*(unsigned int *)&g_scale_title) = 0x3f800000;      /* 1.0 */
            (*(unsigned int *)&g_scale_a) = 0x3f4ccccd;      /* 0.8 */
            (*(unsigned int *)&g_scale_b) = 0x3f19999a;      /* 0.6 */
            (*(unsigned int *)&g_scale_msg) = 0x3f000000;      /* 0.5 */
            DAT_007cb068 = 0x3f99999a;      /* 1.2 */
            return;
        }
        (*(unsigned int *)&g_scale_title) = 0x3f333333;          /* 0.7 */
        (*(unsigned int *)&g_scale_a) = 0x3f266666;          /* 0.65 */
        (*(unsigned int *)&g_scale_b) = 0x3f000000;          /* 0.5 */
        (*(unsigned int *)&g_scale_msg) = 0x3ecccccd;          /* 0.4 */
        DAT_007cb068 = 0x3f4ccccd;          /* 0.8 */
    } else {
        (*(float *)&DAT_007cb068) = (float)w * DAT_0059967b * DAT_0059967f;
        g_scale_title = (float)w * DAT_0059967f;
        g_scale_a = (float)w * DAT_00599683 * DAT_0059967f;
        g_scale_b = (float)w * DAT_00599687 * DAT_0059967f;
        g_scale_msg = (float)w * DAT_0059968b * DAT_0059967f;
    }
}

/* HUD setup at track load: scale factors, layout tables, textures, minimaps */
/* 0x4ce720 */
void hud_init(void)
{
    int enable, mode;
    CC_F32 float zoom;
    int split;

    DAT_007cb0b4 = 0;
    if (g_scr_w < 0x200)
        mm_b0b8 = 1;
    else
        mm_b0b8 = 0;
    DAT_007cb084 = g_scr_w * DAT_005996a3;
    mm_b088 = g_scr_w * DAT_005996ab;
    mm_b08c = g_scr_h * DAT_005996af;
    mm_b07c = g_scr_h * DAT_00599693;
    mm_b080 = g_scr_h * DAT_0059969b;
    hud_load_layout_pos();
    main_poll_load_abort();
    split = g_conntype == 1;
    hud_set_layout(split, mm_b0b8);
    hud_measure_layout();
    hud_scale_layout_rects();
    hud_load_textures();
    main_poll_load_abort();
    minimap_init_outline_and_colors();
    if (g_conntype == 1) {
        minimap_set_mode(0, DAT_007c3e10, DAT_007c3e14, DAT_007c3de8);
        zoom = DAT_007c3e70;
        mode = DAT_007c3e74;
        enable = DAT_007c3e48;
        minimap_set_mode(1, zoom, mode, enable);
    } else {
        zoom = DAT_007c3db0;
        mode = DAT_007c3db4;
        enable = DAT_007c3d88;
        minimap_set_mode(0, zoom, mode, enable);
    }
    main_poll_load_abort();
    hud_noop();
    screen_setup_view_rects();
    hud_smooth_track_points();
}

/* release the HUD font */
/* 0x4ce860 */
void hud_free_font(void)
{
    font_free();
}

/* pick gauge styles / panel enables for the split-screen and low-res cases */
/* 0x4ce870 */
void hud_set_layout(int split, int lowres)
{
    if (lowres == 0) {
        if (g_conntype == 1) {
            DAT_007c3e2c = 2;
            DAT_007c3dcc = 2;
            DAT_007c3dd8 = 0;
            DAT_007c3ddc = 0;
            DAT_007c3e38 = 0;
            DAT_007c3e3c = 0;
        } else {
            if (g_hud_mode > 1) {
                g_hud_mode = 1;
                DAT_007c3d74 = 0;
                rs_cfg_3d70 = 0;
            } else if (g_hud_mode == 1) {
                DAT_007c3d74 = 0;
                rs_cfg_3d70 = 0;
            } else {
                DAT_007c3d7c = 0;
                DAT_007c3d78 = 0;
            }
        }
    } else {
        if (split == 0) {
            g_hud_mode = 3;
            if (DAT_007c3d78 != 0) {
                if (g_lang != 0)
                    rs_cam_cfg = 2;
                else
                    rs_cam_cfg = 0;
                rs_cfg_3d70 = 1;
            }
            if (DAT_007c3d7c != 0) {
                DAT_007c3d74 = 1;
                DAT_007c3db8 = 0;
            }
        } else {
            DAT_007c3e2c = 4;
            DAT_007c3dcc = 4;
        }
        DAT_007c3d7c = 0;
        DAT_007c3dd8 = 0;
        DAT_007c3ddc = 0;
        DAT_007c3e38 = 0;
        DAT_007c3e3c = 0;
        DAT_007c3d78 = 0;
    }
    if (g_damage_mode != 0 && g_damage_mode != 2) {
        DAT_007c3de4 = 0;
        DAT_007c3e44 = 0;
        DAT_007c3d84 = 0;
    }
}

/* load hud98.qfs and its textures, compose the gauge atlas */
/* 0x4ce9b0 */
void hud_load_textures(void)
{
    char path[256];
    unsigned char *qfs = 0;

    sprintf(path, "%shud98.qfs", main_get_dir_string(3));
    qfs = file_load_unpacked(path, 0x10);
    if (qfs != 0) {
        main_poll_load_abort();
        texture_load_named_texture(qfs, "1555", 0x20, &DAT_007cb09c, 3);
        texture_load_named_texture(qfs, "Cop5", 0x20, &DAT_007cb0a8, 3);
        main_poll_load_abort();
        hud_compose_gauge_atlas(qfs);
        main_poll_load_abort();
        if (((*(unsigned int *)&g_render_flags) & 1) == 0)
            texture_load_named_texture(qfs, "4444", 0x100, &DAT_007cb090, 7);
        else
            texture_load_named_texture(qfs, "4444", 0x100, &DAT_007cb090, 3);
        main_poll_load_abort();
        if (qfs != 0) {
            mem_free(qfs);
            qfs = 0;
        }
        main_poll_load_abort();
    }
}

/* copy a w x h block of 32-bit pixels between two images (row strides in pixels) */
/* 0x4ceac0 */
void hud_blit_rect_u32(char *src, char *dst, int sx, int sy, int dx, int dy, int src_w, int dst_w, int w, int h)
{
    char *s = src + (sy * src_w + sx) * 4;
    char *d = dst;
    int off = dy * dst_w + dx;

    w <<= 2;
    for (;;) {
        d += off * 4;
        h--;
        if (h == -1)
            break;
        bcopy(s, d, w);
        s += src_w * 4;
        off = dst_w;
    }
}

/* build the tachometer atlas of hud98.qfs from the car's redline rpm */
/* 0x4ceb30 */
void hud_compose_gauge_atlas(unsigned char *archive)
{
    char *atlas, *ent;
    int i, n, idx, rpm;
    const char *name;
    char buf[8];

    atlas = (char *)(fsh_find_entry_by_tag(archive, (int *)"4444"));
    n = (g_conntype == 1) ? 2 : 1;
    for (i = 0; i < n; i++) {
        idx = g_local_slot;
        if (g_conntype == 1)
            idx = i;
        rpm = g_car_ptrs_all[idx]->perf->engine_redline_rpm * 5 / 6;
        if (rpm > 0x222e) name = "900";
        else if (rpm > 0x203a) name = "850";
        else if (rpm > 0x1e46) name = "800";
        else if (rpm > 0x1c52) name = "750";
        else if (rpm > 0x1a5e) name = "700";
        else if (rpm > 0x186a) name = "650";
        else if (rpm > 0x1676) name = "600";
        else if (rpm > 0x1482) name = "550";
        else if (rpm > 0x128e) name = "500";
        else if (rpm > 0x109a) name = "450";
        else name = "400";
        strcpy(buf, name);
        strcat(buf, (g_scr_w <= 0x140) ? "L" : "H");
        ent = (char *)(fsh_find_entry_by_tag(archive, (int *)buf));
        if (ent != 0) {
            hud_blit_rect_u32(ent + 0x10, atlas + 0x10, (g_opt_mir != 0) ? 0x40 : 0, 0, 0x40, i << 6,
                              0x80, 0x100, 0x40, 0x40);
        }
        if (i == 0) {
            buf[3] = 'B';
            ent = (char *)(fsh_find_entry_by_tag(archive, (int *)buf));
            if (ent != 0)
                hud_blit_rect_u32(ent + 0x10, atlas + 0x10, 0, 0, 0xaf, 0, 0x50, 0x100, 0x50, 0x48);
        }
    }
    if (g_opt_mir != 0) {
        ent = (char *)(fsh_find_entry_by_tag(archive, (int *)"NITE"));
        if (ent != 0)
            hud_blit_rect_u32(ent + 0x10, atlas + 0x10, 0, 0, 0, 0, 0x40, 0x100, 0x40, 0x80);
    }
    if (g_scr_w <= 0x140) {
        ent = (char *)(fsh_find_entry_by_tag(archive, (int *)"LSPD"));
        if (ent != 0) {
            if (g_opt_mir != 0) {
                hud_blit_rect_u32(ent + 0x10, atlas + 0x10, 0x40, 0, 0, 0, 0x80, 0x100, 0x40, 0x40);
                hud_blit_rect_u32(ent + 0x10, atlas + 0x10, 0x40, 0, 0, 0x40, 0x80, 0x100, 0x40, 0x40);
            } else {
                hud_blit_rect_u32(ent + 0x10, atlas + 0x10, 0, 0, 0, 0, 0x80, 0x100, 0x40, 0x40);
                hud_blit_rect_u32(ent + 0x10, atlas + 0x10, 0, 0, 0, 0x40, 0x80, 0x100, 0x40, 0x40);
            }
        }
    }
}

/* state block of a view (view 2 = third block; split screen shifts the index by one) */
/* 0x4cee80 */
unsigned int *hud_get_view_state(int view)
{
    if (view == 2)
        return (unsigned int *)&g_hud_p2;
    if (g_conntype == 1)
        view = view + 1;
    return g_hud_view_state_base + view * 24;
}

/* copy the 4-float scaled rectangle of element `elem` in layout `mode` */
/* 0x4ceed0 */
void hud_get_rect(int elem, int mode, unsigned int *out)
{
    unsigned int *p = (unsigned int *)((char *)(((float *)&g_hud_layout_rects)) + elem * 0xa0 + mode * 0x20);

    out[0] = p[0];
    out[1] = p[1];
    out[2] = p[2];
    out[3] = p[3];
}

/* pointer to the scaled rectangle of an element */
/* 0x4cef10 */
void *hud_get_rect_ptr(int elem, int mode)
{
    return (char *)(((float *)&g_hud_layout_pos)) + elem * 0xa0 + mode * 0x20 + 0x10;
}

/* pointer to the raw layout entry of an element */
/* 0x4cef40 */
void *hud_get_pos_ptr(int elem, int mode)
{
    return (char *)(((float *)&g_hud_layout_pos)) + elem * 0xa0 + mode * 0x20;
}

/* raise the HSV value of a colour to at least 0x50 (racer name colours) */
/* 0x4cef70 */
unsigned int hud_brighten_color(unsigned int argb)
{
    int rgb[4], hsv[4];

    rgb[0] = (int)(argb & 0xff0000) >> 16;
    rgb[1] = (int)(argb & 0xff00) >> 8;
    rgb[2] = argb & 0xff;
    rgb[3] = 0x80;
    mrc_rgb_to_hsv(rgb, hsv);
    if (hsv[2] < 0x50) {
        hsv[2] = 0x50;
        mrc_hsv_to_rgb(hsv, rgb);
        return (rgb[1] << 8) | (rgb[0] << 16) | 0xff000000u | rgb[2];
    }
    return argb;
}

/* fill the standings table (7 dwords per entry) ordered by place; non-finishers appended */
/* 0x4cf010 */
void hud_build_standings(Car *racer)
{
    int my_place = racer->place;
    int count = 0;
    int rank, k;
    unsigned int *e;
    Car *c;

    for (rank = 1; rank <= g_661a64; rank++) {
        for (k = 0; k < g_661a64; k++) {
            if (g_car_ptrs_racers[k]->place != rank)
                continue;
            c = g_car_ptrs_racers[k];
            e = g_hud_standings + count * 7;
            e[5] = c->car_id;
            *(RacerSetup **)PSLOT_DATA(&e[0]) = c->setup;     /* +0: setup pointer (slot; the table lies in the data block, R09b) */
            e[4] = 0;
            e[1] = hud_brighten_color((&g_car_colors)[c->car_id]);
            if (((c->flags & 1) != 0 && c->race_state == 3) || ((c->flags & 1) != 0 && c->race_state == 4)) {
                e[2] = 0;
            } else {
                int gap;
                if (my_place < rank)
                    gap = -hud_calc_gap_to_racer(racer, c);
                else
                    gap = hud_calc_gap_to_racer(c, racer);
                e[2] = gap;
            }
            if (my_place > rank)
                e[3] = 0xffa01010;
            else if (my_place < rank)
                e[3] = 0xff008c00;
            else
                e[3] = 0xfff0f0f0;
            if (g_net_flag_7c4d40 != 0) {
                switch (c->sync.sync_state) {
                case 1: case 3: case 4:
                    e[6] = 0x9ffafa00;
                    break;
                case 2: case 6:
                    e[6] = 0x9f00fa00;
                    break;
                case 5:
                    e[6] = 0x9ffa0000;
                    break;
                default:
                    e[6] = 0xff111111;
                }
            }
            count++;
            break;
        }
    }
    for (k = 0; k < g_661a64; k++) {
        c = g_car_ptrs_racers[k];
        if (c->place == 0 && (c->flags & 1) != 0 && c->race_state == 4) {
            e = g_hud_standings + count * 7;
            e[5] = c->car_id;
            *(RacerSetup **)PSLOT_DATA(&e[0]) = c->setup;     /* +0: setup pointer (slot; the table lies in the data block, R09b) */
            e[2] = 0;
            e[3] = 0xfff0f0f0;
            e[4] = 1;
            e[1] = hud_brighten_color((&g_car_colors)[c->car_id]);
            count++;
        }
    }
    g_hud_standings_count = count;
}

/* per-view HUD entry: pick the race or cop panel set and flush the queued text */
/* 0x4cf3c0 */
void hud_draw_view(int *view)
{
    int viewer = view[1];
    int *p;
    int x;
    Car *car;

    if (mm_hud_flag2 == 0) {
        p = ((int **)&g_cam_obj_a)[viewer];
        if (p != 0) {
            x = *p;
        } else {
            p = ((int **)&g_cam_active)[viewer];
            x = (p != 0) ? *p : 0;
        }
        if ((x != 0x10 && g_frame_start - 0xc0 <= g_frame_tick) || (viewer != 1 && g_net == 2)) {
            if (hud_blink_phase() != 0) {
                car = (Car *)camera_get_secondary_car(viewer);
                if ((car->flags & 0x20) != 0)
                    hud_draw_cop_panels(view);
                else
                    hud_draw_race_panels(view);
                font_flush_queued_text();
                hud_handle_click(viewer);
            }
        }
    }
}

/* blink toggle (every 0x20 ticks during the last 0x280 ticks of a pursuit countdown); else 1 */
/* 0x4cf490 */
unsigned int hud_blink_phase(void)
{
    int remaining, now;

    if (g_net == 2 && g_ovlpanel != 0 && ovlpanel_is_slid_out() == 0)
        return 0;
    if (g_trackmode == 3 && g_frame_start <= g_frame_tick && (g_net != 2 || g_sim_audio_off == 0)) {
        remaining = g_race_end_time - g_frame_tick;
        if (remaining < 0)
            remaining = 0;
        if (remaining > 0 && remaining < 0x280) {
            now = g_ticks;
            if (now - DAT_007cb064 >= 0x20) {
                DAT_007cb060 = ((*(int *)&DAT_007cb060) == 0) ? 1 : 0;
                DAT_007cb064 = now;
            }
            return DAT_007cb060;
        }
    }
    return 1;
}

/* panels of a normal racer view; returns 1 if the racer already finished (linked) */
/* 0x4cf560 */
int hud_draw_race_panels(int *view)
{
    int viewer = view[1];
    Car *racer = (Car *)camera_get_secondary_car(viewer);
    unsigned int *vs = hud_get_view_state(viewer);
    int lap, blink, level, total, text;

    if (racer->linked_car != 0) {
        if (g_lap_mode == 2)
            hud_draw_lap_delta(viewer, racer);
        if (DAT_007c4cac - 1 > racer->unk_2b0)
            text = 0x3ce;
        else
            text = 0x3cf;
        hud_draw_finish_banner(viewer, text_get(text));
        return 1;
    }
    hud_draw_flash_warning(viewer, racer);
    if (vs[0] != 0) {
        lap = racer->lap_recorded + 1;
        if (lap > g_lap_count)
            lap = g_lap_count;
        if (g_frame_tick - racer->lap_start_time < 0x140 && lap == g_lap_count)
            blink = 1;
        else
            blink = 0;
        hud_draw_lap_panel(viewer, lap, blink);
        hud_draw_lap_delta(viewer, racer);
        hud_draw_tachometer(viewer, racer);
        hud_draw_speedometer(viewer, racer);
        if (g_trackmode == 3) {
            level = racer->cop_nearby_level;
            if (g_frame_tick > g_frame_start
                && ((racer->flags & 1) == 0 || racer->race_state != 3)
                && ((racer->flags & 1) == 0 || racer->race_state != 4)) {
                siren_set_beep_target(level, viewer);
                hud_draw_pursuit_bar(viewer, level);
            }
        }
        hud_draw_damage_panel(viewer, racer);
        if (g_trackmode == 3) {
            total = DAT_007c4cac;
            if ((*(char *)&DAT_007c4cb1) == 0)
                total = 0;
            hud_draw_counter(viewer, 0xc, racer->unk_2b0, total);
        }
        if (g_661a64 > 1) {
            hud_build_standings(racer);
            hud_draw_standings_panel(viewer, standing_get_racer_place(racer));
        }
    }
    return 0;
}

/* panels of a cop view (racer flag 0x20): target marker, timer, gauges, counter, roster, map */
/* 0x4cf750 */
int hud_draw_cop_panels(int *view)
{
    int viewer = view[1];
    Car *racer = (Car *)camera_get_secondary_car(viewer);
    unsigned int *vs = hud_get_view_state(viewer);
    int i, lap, elapsed, remaining, show, total, have_target;
    int cx, cy, cw, ch;

    if (racer->linked_car != 0) {
        if (g_lap_mode == 2)
            hud_draw_lap_delta(viewer, racer);
        return 1;
    }
    if (g_trackmode == 3) {
        for (i = 0; i < g_661a64; i++) {
            if (((RacerSetup **)&g_target_setup)[i] != 0 && g_target_entry(viewer, i)[0] == 7) {
                screen_get_clip_rect(&cx, &cy, &cw, &ch);
                hud_draw_target_marker(view, i, cw);
                break;
            }
        }
    }
    if (vs[0] != 0) {
        lap = g_lap_count;
        for (i = 0; i < g_661a64; i++) {
            if (g_car_ptrs_racers[i]->lap_recorded + 1 < lap && g_car_ptrs_racers[i]->race_state != 4)
                lap = g_car_ptrs_racers[i]->lap_recorded + 1;
        }
        hud_draw_lap_panel(viewer, lap, 0);
        hud_draw_tachometer(viewer, racer);
        hud_draw_speedometer(viewer, racer);
        if (g_frame_tick < g_frame_start) {
            elapsed = 0;
            remaining = g_race_end_time - g_frame_start;
        } else {
            elapsed = g_frame_tick - g_frame_start;
            remaining = g_race_end_time - g_frame_tick;
            if (remaining < 0)
                remaining = 0;
        }
        if (g_lap_mode == 0) {
            show = 0;
        } else {
            show = 1;
            if (remaining > 0 && remaining < 0x280 && remaining % 0x40 < 3)
                racesnd_play_sfx_6_or_7(0);
        }
        hud_draw_time_panel(viewer, elapsed, 0xffc0c0c0, show, remaining, 0xff808080);
        hud_draw_damage_panel(viewer, racer);
        have_target = 0;
        for (i = 0; i < g_661a64; i++) {
            if (g_target_entry(viewer, i)[0] == 7)
                have_target = 1;
        }
        if (have_target && racer->target != 0)
            hud_draw_track_map(viewer, racer, racer->target, 0x8f004f00);
        total = DAT_007c4ca8;
        if ((*(char *)&DAT_007c4cb0) == 0)
            total = 0;
        hud_draw_counter(viewer, 0xd, racer->unk_2b4, total);
        if ((*(int *)((char *)&g_spike_slots + racer->cop_index * 0x50)) == 0)
            hud_draw_box_a(viewer);
        if (vs[10] != 0)
            hud_draw_roster_list(viewer);
    }
    return 0;
}

/* lap / minimap frame of a view, then the lap counter text */
/* 0x4cfa30 */
void hud_draw_lap_panel(unsigned int view, int lap, int blink)
{
    unsigned int *vs = hud_get_view_state(view);
    int mode = vs[1];
    int split = g_conntype == 1;
    Car *player = (Car *)camera_get_secondary_car(view);
    int drawn = 0;
    float r[4];

    if (vs[8] != 0) {
        if (minimap_is_windowed(view) != 0) {
            hud_get_rect(6, mode, (unsigned int *)r);
            if (split && view == 1) {
                r[0] = r[0] + g_scr_h * DAT_00599713;
                r[2] = g_scr_h * DAT_00599713 + r[2];
            }
            hud_draw_panel_frame(r[1], r[0], r[3] - r[1], r[2] - r[0], 0x2f007f00, 1);
            drawn = 1;
        }
        minimap_draw(view, player);
    }
    if (g_trackmode != 3 || g_lap_mode != 1) {
        if (!drawn) {
            hud_get_rect(9, mode, (unsigned int *)r);
            if (split && view == 1) {
                r[0] = r[0] + g_scr_h * DAT_00599713;
                r[2] = g_scr_h * DAT_00599713 + r[2];
            }
            hud_draw_panel_frame(r[1], r[0], r[3] - r[1], r[2] - r[0], 0x5f10063f, 1);
        }
        if (blink == 0 || (g_frame_tick & 0x10) == 0)
            hud_draw_lap_text(lap, g_lap_count, r);
    }
}

/* time panel of a view: elapsed time plus the mode-dependent reference time (leader gap, best lap...) */
/* 0x4cfbe0 */
void hud_draw_lap_delta(int view, Car *racer)
{
    unsigned int *vs = hud_get_view_state(view);
    int elapsed, shown = 0, gap = 0, best, i, show;
    int blink = 0;
    unsigned int color;

    if (g_frame_tick < g_frame_start)
        elapsed = 0;
    else if ((racer->flags & 1) == 0 || racer->race_state != 3)
        elapsed = g_frame_tick - racer->lap_start_time;
    else
        elapsed = racer->lap_times[racer->lap_recorded - 1];
    if (g_trackmode == 3 && g_lap_mode == 1)
        elapsed = g_frame_tick - g_frame_start;
    color = 0xff808080;
    best = 0x7fffffff;
    /* NOTE: the original leaves `shown` (and `gap` in the mode-0 paths without a match) uninitialised;
       0 is what the stack slot holds in the normal call chains (lap number < 2 is forced to 0). */
    switch (vs[0x15]) {
    case 0:
        if (g_661a64 > 1) {
            if (racer->place == 1) {
                for (i = 0; i < g_661a64; i++) {
                    if (g_car_ptrs_racers[i]->place == 2) {
                        gap = -hud_calc_gap_to_racer(racer, g_car_ptrs_racers[i]);
                        break;
                    }
                }
            } else {
                for (i = 0; i < g_661a64; i++) {
                    if (g_car_ptrs_racers[i]->place == 1) {
                        gap = hud_calc_gap_to_racer(g_car_ptrs_racers[i], racer);
                        break;
                    }
                }
            }
            if (gap > 0)
                color = 0x9ffa0000;
            else
                color = 0x9f00fa00;
            shown = gap;
        }
        break;
    case 1:
        for (i = 0; i < racer->lap_recorded; i++) {
            if (racer->lap_times[i] < best)
                best = racer->lap_times[i];
        }
        if ((racer->lap_recorded != 0 && g_frame_tick - racer->lap_start_time < 0xc0)
            || ((racer->flags & 1) != 0 && racer->race_state == 3)) {
            if (elapsed <= best)
                blink = 1;
        }
        if (racer->lap_recorded != 0)
            shown = best;
        if (shown < 2)
            shown = 0;
        break;
    case 2:
        if ((racer->lap_recorded != 0 && g_frame_tick - racer->lap_start_time < 0xc0)
            || ((racer->flags & 1) != 0 && racer->race_state == 3)) {
            if (elapsed <= g_best_lap)
                blink = 1;
        }
        for (i = 0; i < racer->lap_recorded; i++) {
            if (racer->lap_times[i] < best)
                best = racer->lap_times[i];
        }
        if (g_best_lap == 0) {
            if (racer->lap_recorded != 0)
                shown = best;
        } else {
            shown = g_best_lap;
            if (racer->lap_recorded != 0 && best <= g_best_lap)
                shown = best;
        }
        if (shown < 2)
            shown = 0;
        break;
    case 3:
        if (racer->lap_recorded != 0)
            shown = racer->lap_times[racer->lap_recorded - 1];
        if (shown < 2)
            shown = 0;
        break;
    case 4:
        shown = g_frame_tick - g_frame_start;
        if (g_frame_start < g_frame_tick)
            color = 0xff808080;
        else
            color = 0x9ffa0000;
        break;
    }
    show = 1;
    if (g_trackmode == 3) {
        blink = 0;
        color = 0xff808080;
        if (g_lap_mode == 0) {
            show = 0;
        } else {
            if (g_frame_tick < g_frame_start) {
                shown = g_race_end_time - g_frame_start;
            } else {
                shown = g_race_end_time - g_frame_tick;
                if (shown < 0)
                    shown = 0;
            }
            if (shown > 0 && shown < 0x280 && shown % 0x40 < 3)
                racesnd_play_sfx_6_or_7(0);
        }
    }
    if (blink != 0 && (g_frame_tick & 0x10) != 0)
        hud_draw_time_panel(view, elapsed, 0xffc0c0c0, 0, 0, 0);
    else
        hud_draw_time_panel(view, elapsed, 0xffc0c0c0, show, shown, color);
}

/* flip the mirror flag (single player, overlay mode 0 only) */
/* 0x4d0010 */
void hud_toggle_mirror(void)
{
    if (g_conntype != 1 && g_net == 0)
        g_view_ok = (g_view_ok == 0);
}

/* flip the enable flag of a view's state block (view 0, or any view in split screen) */
/* 0x4d0040 */
void hud_toggle_view_enabled(int view)
{
    unsigned int *vs = hud_get_view_state(view);

    if (view == 0 || g_conntype == 1)
        *vs = (*vs == 0);
}

/* ++counter mod 3; returns (old + 1) / 3 */
/* 0x4d0080 */
int hud_step_mod3(void)
{
    int n = DAT_007cb0b4 + 1;

    DAT_007cb0b4 = n % 3;
    return n / 3;
}

/* fill a roster slot (<8): racer setup, kind, and the "<distance> <unit>" label */
/* 0x4d00b0 */
void hud_set_target_entry(int view, int slot, int kind, Car *racer)
{
    unsigned int *vs;
    char unit;
    CC_F32 float k;
    char *t_cop, *t_unit1, *t_unit2;
    int d1, d2;
    int *ent;

    if (slot >= 8)
        slot = 7;
    if (racer != 0) {
        ((RacerSetup **)&g_target_setup)[slot] = racer->setup;
        (&g_target_unk)[slot] = racer->unk_2b0;
        ent = g_target_entry(view, slot);
        ent[0] = kind;
        *(Car **)PSLOT_DATA(&ent[9]) = racer;     /* +0x24: racer pointer (the table lies in the data block, R09b) */
        vs = g_hud_view_state_base + view * 24;
        if (vs[0x16] == 0 || vs[0x16] == 1 || (vs[0x16] == 4 && g_lang == 0)) {
            unit = 'M';
            *(unsigned int *)&k = 0x400f295f;         /* 2.2369: m/s -> mph */
        } else {
            unit = 'K';
            *(unsigned int *)&k = 0x40666666;         /* 3.6: m/s -> km/h */
        }
        if (racer->cop_group != 0 && *(int *)((char *)racer->cop_group + 0x2c) > 0x40000000) {
            t_cop = text_get(0x38e);
            t_unit1 = text_get(unit == 'M' ? 0x386 : 0x387);
            d2 = (int)(*(float *)((char *)racer->cop_group + 0x2c) * k);
            t_unit2 = text_get(unit == 'M' ? 0x386 : 0x387);
            d1 = (int)(racer->abs_speed * k);
            sprintf((char *)(ent + 1), "%d %s", d1, t_unit2, d2, t_unit1, t_cop);
            return;
        }
        t_unit1 = text_get(unit == 'M' ? 0x386 : 0x387);
        d1 = (int)(racer->abs_speed * k);
        sprintf((char *)(ent + 1), "%d %s", d1, t_unit1);
        return;
    }
    ((RacerSetup **)&g_target_setup)[slot] = 0;
}

/* read hud0..4.pos: 16 named entries per file (y0 x0 w h as fractions of the screen) */
/* 0x4d0310 */
int hud_load_layout_pos(void)
{
    char path[256];
    char name[128];
    short *file = 0;
    char *text, *tok;
    float w, h;
    float *pos;
    int i, j;

    memset((((float *)&g_hud_layout_pos)), 0, 0xa00);
    for (i = 0; i < 5; i++) {
        sprintf(path, "%shud%d.pos", main_get_dir_string(3), i);
        file = file_load_alloc(path, 0x10);
        text = (char *)file;
        ((char *)file)[heap_get_block_size(file) - 1] = 0;
        tok = strtok(text, ": -(,)\t\n\r");
        for (j = 0; j < 0x10; j++) {
            pos = (((float *)&g_hud_layout_pos)) + j * 40 + i * 8;
            sscanf(tok, "%s", name);
            tok = strtok(0, ": -(,)\t\n\r");
            sscanf(tok, "%f", &pos[1]);
            tok = strtok(0, ": -(,)\t\n\r");
            sscanf(tok, "%f", &pos[0]);
            tok = strtok(0, ": -(,)\t\n\r");
            sscanf(tok, "%f", &w);
            pos[3] = pos[1] + w;
            tok = strtok(0, ": -(,)\t\n\r");
            sscanf(tok, "%f", &h);
            pos[2] = pos[0] + h;
            tok = strtok(0, ": -(,)\t\n\r");
        }
        mem_free(file);
    }
    return 4;                                       /* the original returns the last loop index */
}

/* scale the normalized layout to the screen: round, clamp to [0, w-1] x [0, h-1] */
/* 0x4d0550 */
int hud_scale_layout_rects(void)
{
    int i, j, v;
    float *r;
    float *p;
    CC_F32 double d;
    CC_F32 float lim;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 0x10; j++) {
            r = (((float *)&g_hud_layout_rects)) + i * 8 + j * 40;
            p = (((float *)&g_hud_layout_pos)) + i * 8 + j * 40;
            v = cc_fistp((double)g_scr_w * p[1]);
            r[1] = (float)v;
            v = cc_fistp((double)g_scr_w * p[3]);
            r[3] = (float)v;
            v = cc_fistp((double)g_scr_h * p[0]);
            r[0] = (float)v;
            v = cc_fistp((double)g_scr_h * p[2]);
            r[2] = (float)v;
            d = r[1];
            if (0.0 >= d) d = 0.0;
            r[1] = (float)d;
            d = r[0];
            if (0.0 >= d) d = 0.0;
            r[0] = (float)d;
            lim = (float)(g_scr_w - 1);
            if (r[3] >= lim)
                r[3] = lim;
            lim = (float)(g_scr_h - 1);
            if (r[2] >= lim)
                r[2] = lim;
        }
    }
    return 4;
}

/* time gap between two racers (positive = a behind b) from their progress rates */
/* 0x4d0760 */
int hud_calc_gap_to_racer(Car *racer_a, Car *racer_b)
{
    int node_a, node_b, diff, ival;
    int fin_a, fin_b;
    CC_F32 float f8, rate_a, rate_b;

    if (g_frame_start >= g_frame_tick)
        return 0;
    node_a = (racer_a->flags & 0x200) ? racer_a->sync.seg_index : racer_a->node;
    node_b = (racer_b->flags & 0x200) ? racer_b->sync.seg_index : racer_b->node;
    if (node_b == 0 || node_a == 0)
        return 0;
    diff = node_a - node_b;
    ival = (int)racer_b->speed;
    f8 = (float)ival;
    f8 = f8 * DAT_00599787 * DAT_0059978b;
    fin_b = (racer_b->flags & 1) != 0 && racer_b->race_state == 3;
    fin_a = (racer_a->flags & 1) != 0 && racer_a->race_state == 3;
    if (fin_b && fin_a)
        return racer_a->progress_time - racer_b->progress_time;
    /* progress rates (nodes per tick); the original divides with fdivrp, i.e. nodes / time */
    if (fin_b)
        rate_b = (double)racer_b->progress_total / (double)(racer_b->progress_time - g_frame_start);
    else
        rate_b = (double)node_b / (double)(g_frame_tick - g_frame_start);
    if (fin_a)
        rate_a = (double)racer_a->progress_total / (double)(racer_a->progress_time - g_frame_start);
    else
        rate_a = (double)node_a / (double)(g_frame_tick - g_frame_start);
    if (!(1.0 < f8)) {
        if (rate_a > DAT_00599793)
            return (int)((double)diff / rate_a);
        if (rate_b > DAT_00599793)
            return (int)((double)diff / rate_b);
        return 0;
    }
    if (f8 >= rate_b)
        return (int)((double)diff / f8);
    return (int)((double)diff / rate_b);
}

/* the start-light countdown: backing quad, four lights, glow of the active one */
/* 0x4d09b0 */
void hud_draw_start_lights(void)
{
    CC_F32 float x, y, gx;
    unsigned int gcolor;
    unsigned char step;

    if (g_trackmode == 3 && (*(char *)&g_net_byte) == 0)
        return;
    if (g_net == 2 && g_ovlpanel != 0 && ovlpanel_is_slid_out() == 0)
        return;
    if (g_frame_tick < g_frame_start + 0x20 && g_frame_start - 0xe0 < g_frame_tick && g_glow_mode <= 3) {
        x = 224.0f;
        y = 144.0f;
        DAT_005ba334 = mm_b088 * x;
        DAT_005ba338 = mm_b08c * y;
        DAT_005ba354 = (x + DAT_0059979b) * mm_b088;
        DAT_005ba378 = (y + DAT_0059979f) * mm_b08c;
        DAT_005ba358 = DAT_005ba338;
        DAT_005ba374 = DAT_005ba354;
        DAT_005ba394 = DAT_005ba334;
        DAT_005ba398 = DAT_005ba378;
        render_setstate(1, 0);
        ((drawquad_fn)p_THRASH_drawquad)(&DAT_005ba334, &DAT_005ba354,
                                         &DAT_005ba374, &DAT_005ba394);
        render_setstate(1, g_tex_ui);
        hud_draw_light(0xffff0000, x, y);
        x = x + DAT_0059979f;
        hud_draw_light(0xffff0000, x, y);
        x = x + DAT_0059979f;
        hud_draw_light(0xffff0000, x, y);
        x = x + DAT_0059979f;
        hud_draw_light(0xff00ff00, x, y);
        x = 224.0f;
        step = g_glow_mode;
        gx = x;
        if (step == 3)
            gcolor = 0xa0ff0000;
        if (step == 2) {
            gcolor = 0xa0ff0000;
            gx = gx + DAT_0059979f;
        }
        if (step == 1) {
            gcolor = 0xa0ff0000;
            gx = gx + DAT_005997a3;
        }
        if (step == 0) {
            gcolor = 0xa000ff00;
            gx = gx + DAT_005997a7;
        }
        hud_draw_light_glow(gcolor, 72.0f, gx + DAT_005997af, y + DAT_005997ab);
    }
}

/* additive glow square (4 equal vertex colours) around a light */
/* 0x4d0c10 */
void hud_draw_light_glow(unsigned int color, float size, float x, float y)
{
    CC_F32 float xs, ys, dx, dy;
    int i;

    for (i = 0; i < 4; i++)
        (*(unsigned int *)((char *)&DAT_005ba3c4 + i * 0x20)) = color;
    xs = x * mm_b088;
    ys = y * mm_b08c;
    dx = size * mm_b088;
    dy = mm_b08c * size;
    DAT_005ba3b4 = xs;
    DAT_005ba3b8 = ys;
    DAT_005ba3d4 = xs + dx;
    DAT_005ba3d8 = ys;
    DAT_005ba3f4 = xs + dx;
    DAT_005ba3f8 = ys + dy;
    DAT_005ba414 = xs;
    DAT_005ba418 = ys + dy;
    render_setstate(0x68, 1);
    render_setstate(1, DAT_008aa3c8);
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_set_modulate_color(color);
    ((drawquad_fn)p_THRASH_drawquad)(&DAT_005ba3b4, &DAT_005ba3d4,
                                     &DAT_005ba3f4, &DAT_005ba414);
    render_setstate(0x68, 0);
}

/* one start light: two 6-vertex quad meshes (second one only re-submitted with state 0x2bf in 3D mode) */
/* 0x4d0d20 */
void hud_draw_light(unsigned int color, float x, float y)
{
    CC_F32 float xs, ys, dx, dy;
    int i;

    for (i = 0; i < 6; i++)
        (*(unsigned int *)((char *)&DAT_005ba504 + i * 0x20)) = color;
    xs = x * mm_b088;
    ys = y * mm_b08c;
    dx = mm_b088 * DAT_005997b3 * DAT_005997b7;
    dy = DAT_005997b3 * mm_b08c;
    DAT_005ba434 = xs;
    DAT_005ba438 = ys;
    DAT_005ba454 = xs + dx;
    DAT_005ba458 = ys;
    DAT_005ba474 = xs + dx;
    DAT_005ba478 = ys + dy;
    DAT_005ba494 = xs;
    DAT_005ba498 = ys + dy;
    DAT_005ba4b4 = xs + dx + dx;
    DAT_005ba4b8 = ys;
    DAT_005ba4d4 = xs + dx + dx;
    DAT_005ba4d8 = ys + dy;
    ((drawquadmesh_fn)p_THRASH_drawquadmesh)(2, &DAT_005ba434, &DAT_005ba5b4);
    DAT_005ba4f4 = xs;
    DAT_005ba4f8 = ys;
    DAT_005ba514 = xs + dx;
    DAT_005ba518 = ys;
    DAT_005ba534 = xs + dx;
    DAT_005ba538 = ys + dy;
    DAT_005ba554 = xs;
    DAT_005ba558 = ys + dy;
    DAT_005ba574 = xs + dx + dx;
    DAT_005ba578 = ys;
    DAT_005ba594 = xs + dx + dx;
    DAT_005ba598 = ys + dy;
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(0x2bf, 1);
    ((drawquadmesh_fn)p_THRASH_drawquadmesh)(2, &DAT_005ba4f4, &DAT_005ba5b4);
    if (((*(unsigned int *)&g_render_flags) & 1) != 0)
        render_setstate(0x2bf, 0);
}
