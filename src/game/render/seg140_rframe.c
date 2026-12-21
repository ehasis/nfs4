/* seg140: render frame (rframe_*): per-frame render node arena, polygon list globals, view layers, frame loop. */
#include "nfs4.h"


#define RECT_MAIN       ((void *)&g_screen_rect)

/* render node arena pointers in the data block (int there): read and written as pointers (R09a) */
#define ARENA_CUR       (*(char **)&g_arena_cursor)
#define ARENA_BASE      (*(char **)&g_node_base)

typedef void (__cdecl *thrash_fn)(void);

/* x87 control word helpers (the original does finit + fldcw/fstcw inline) */

/* arena cursor back to the start of the block (each frame) */
/* 0x510a00 */
void rframe_reset_arena(void)
{
    ARENA_CUR = ARENA_BASE;
}

/* allocates the 8 MB arena; keeps 100 bytes of slack and aligns the cursor to 32.
   x86-64 with the layout (spec R09b T07, D33): a record of the arena takes up to twice its i686 room (an RPoly of
   i686 size n takes RP_SIZE(n): 0x10/0x20 -> 0x40, 0x40 -> 0x80, 0xa0 -> 0xe0, 0xc0 -> 0x100; a ProjVtx 0x1c ->
   0x28), so the arena doubles to 16 MB (from the same game heap, 64 MB by default) and keeps the headroom of the
   original, which takes the 8 MB block of platform_alloc_8mb_block (no caller here since spec A07) */
/* 0x510a10 */
void rframe_init_arena(void)
{
    g_node_limit = 2 * 0x800000;
    ARENA_BASE = mem_alloc(&DAT_0059c662, 2 * 0x800000, 0);
    ARENA_CUR = ARENA_BASE + 0x1f;
    g_node_limit = g_node_limit - 0x64;
    ARENA_CUR = (char *)((uintptr_t)ARENA_CUR & ~(uintptr_t)0x1f);
}

/* 0x510a50 */
void rframe_free_arena(void)
{
    platform_free_block(ARENA_BASE);
    ARENA_BASE = 0;
}

/* one-node list {p, p}; terminates p */
/* 0x510a70 */
RList rframe_make_list_range(RPoly *p)
{
    RList r;

    r.head = p;
    r.tail = p;
    if (p != NULL)
        p->next = NULL;
    return r;
}

/* concatenation a + b (result = b when a is empty) */
/* 0x510ab0 */
RList rframe_select_list_range(RList a, RList b)
{
    RList r;

    if (a.head == NULL) {
        r = b;
    } else {
        if (b.head != NULL) {
            a.tail->next = b.head;
            a.tail = b.tail;
        }
        r = a;
    }
    return r;
}

/* 0x510b00 */
void rframe_clear_list(void)
{
    g_list_tail = NULL;
    g_list_head = NULL;
}

/* appends l to the global list (ignored when either end is NULL) */
/* 0x510b20 */
void rframe_append_list(RList l)
{
    if (l.head != NULL && l.tail != NULL) {
        if (g_list_head == NULL)
            g_list_head = l.head;
        else
            g_list_tail->next = l.head;
        g_list_tail = l.tail;
    }
}

/* bump allocation of a render node (32-byte aligned), linked into the global list.
   On overflow: fatal_error and return 0 (the cursor stays advanced, like the original). */
/* 0x510b60 */
int rframe_alloc_node(int **out, int size)
{
    *out = (int *)ARENA_CUR;
    ARENA_CUR = (char *)*out + size;
    ARENA_CUR = ARENA_CUR + 0x1f;
    ARENA_CUR = (char *)((uintptr_t)ARENA_CUR & ~(uintptr_t)0x1f);
    if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit) {
        fatal_error("Render_GetTm() raM out of raN\n");
        return 0;
    }
    if (g_list_head == NULL)
        g_list_head = (RPoly *)*out;
    else
        g_list_tail->next = (RPoly *)*out;
    g_list_tail = (RPoly *)*out;
    return 1;
}

/* takes the global list (terminating it) */
/* 0x510c00 */
RList rframe_get_list(void)
{
    RList r;
    RPoly *t = g_list_tail;

    r.head = g_list_head;
    r.tail = t;
    if (t != NULL)
        t->next = NULL;
    g_list_tail = t;
    return r;
}

/* collects the zsort layer lists, then clears the layers */
/* 0x510c50 */
RList rframe_get_list_pair_a(int include_far)
{
    RList r;

    r = zsort_collect_layer_lists(include_far);
    zsort_clear_layers(include_far);
    return r;
}

/* sends *list to the renderer and empties it */
/* 0x510c90 */
void rframe_submit_list(int *view, int *list)
{
    render_submit_draw_list(view, *(RList *)list);
    *(RList *)list = g_empty_list;
}

/* 0x510cd0 */
void rframe_submit_list_or_alt(int *view, int *list, float arg)
{
    if (g_render_mode == 0)
        zsort_classify_polys(((RList *)list)->head, arg);
    else
        render_submit_draw_list(view, *(RList *)list);
    *(RList *)list = g_empty_list;
}

/* 0x510d30 */
void rframe_submit_list_or_alt2(int *view, int *list, float depth)
{
    if (g_render_mode == 0)
        zsort_merge_list_at_depth(*(RList *)list, depth);
    else
        render_submit_draw_list(view, *(RList *)list);
    *(RList *)list = g_empty_list;
}

/* view points at {id, arg}; in split screen the rect depends on arg */
/* 0x510d90 */
void rframe_set_clip_view_a(int *view)
{
    void *rect;

    if (g_conntype == 1)
        rect = (char *)&DAT_00853ab0 + view[1] * 32;
    else
        rect = &g_screen_rect;
    screen_set_clip_from_rect(rect);
}

/* 0x510dc0 */
void rframe_set_clip_view_b(int *view)
{
    void *rect;

    if (g_conntype == 1)
        rect = (char *)&DAT_00853a30 + view[1] * 32;
    else
        rect = &DAT_00853a10;
    screen_set_clip_from_rect(rect);
}

/* 1 when the second (mirror) view should be drawn */
/* 0x510df0 */
int rframe_second_view_enabled(void)
{
    if (g_conntype == 1)
        return 0;
    if (mm_hud_flag2 != 0)
        return 0;
    if (camera_driver_view_active(0) == 0)
        return 0;
    if ((*(int *)&g_view_ok) == 0)
        return 0;
    return 1;
}

/* draws every layer of one view: sky, world, skids, cars, particles, weather, HUD */
/* 0x510e30 */
void rframe_draw_view_layers(int view)
{
    int *v = (&g_view_id);

    if (view == 0)
        render_identity_a(0);
    render_invalidate_state_cache();
    zsort_clear_layers(1);
    zsort_clear_near_buckets();
    zsort_clear_far_buckets();
    if (view == 0 && (g_render_flags & 1))
        ((thrash_fn)p_THRASH_clearwindow)();
    if (g_render_flags & 1)
        render_setstate(6, 1);
    g_cur_list = sky_draw(v);
    rframe_submit_list(v, (int *)&g_cur_list);
    if (view == 0) {
        render_identity_b(0);
        render_identity_a(1);
    }
    if (g_render_flags & 1)
        render_setstate(6, 1);
    if (g_render_mode == 0) {
        world_draw_view(v);
        if (view == 0) {
            render_identity_b(1);
            render_identity_a(2);
        }
        skid_draw_view(v);
        cardraw_draw_all(v);
        particle_draw_view(v);
        g_cur_list = zsort_concat_far_buckets();
    } else {
        world_draw_view(v);
        g_cur_list = rframe_get_list_pair_a(1);
        rframe_submit_list(v, (int *)&g_cur_list);
        if (view == 0) {
            render_identity_b(1);
            render_identity_a(2);
        }
        skid_draw_view(v);
        g_cur_list = rframe_get_list_pair_a(1);
        rframe_submit_list(v, (int *)&g_cur_list);
        cardraw_draw_all(v);
        g_cur_list = rframe_get_list_pair_a(1);
        rframe_submit_list(v, (int *)&g_cur_list);
        particle_draw_view(v);
        g_cur_list = zsort_concat_near_buckets();
    }
    rframe_submit_list(v, (int *)&g_cur_list);
    g_cur_list = weather_draw_view(v);
    rframe_submit_list(v, (int *)&g_cur_list);
    g_cur_list = weather_draw_splash_layer(v);
    rframe_submit_list(v, (int *)&g_cur_list);
    g_cur_list = particle_get_view_pos(v);
    rframe_submit_list(v, (int *)&g_cur_list);
    if (view == 0) {
        if (g_conntype != 1) {
            render_set_states_default_a();
            dash_draw(v);
        }
        screen_set_clip_from_rect(RECT_MAIN);
        render_set_states_default_a();
        hud_draw_view(v);
        render_init_states();
        rframe_set_clip_view_b(v);
    } else if (view == 1) {
        rframe_set_clip_view_a(v);
        render_set_states_default_a();
        hud_draw_frame_box();
        render_init_states();
        rframe_set_clip_view_b(v);
    }
    if (view == 0)
        render_identity_b(2);
    if (g_render_flags & 1)
        render_setstate(6, 0);
}

/* draws view 0 (main) or 1 (mirror/second); arg = split-screen half */
/* 0x511120 */
void rframe_render_view(int view, int arg)
{
    rframe_reset_arena();
    g_view_id = view;
    g_view_arg = arg;
    camera_view_hook((&g_view_id), 0);
    render_set_flip_flag((&g_view_id));
    if (view == 0) {
        if (rframe_second_view_enabled()) {
            g_k_depth_bias = 0.2f;
            g_k_depth_scale = 0.8f;
        } else {
            g_k_depth_bias = 0.0f;
            g_k_depth_scale = 1.0f;
        }
        world_update_sector_sounds((&g_view_id));
        rframe_draw_view_layers(view);
    } else if (view == 1) {
        g_k_depth_bias = 0.0f;
        g_k_depth_scale = 0.2f;
        world_update_sector_sounds((&g_view_id));
        rframe_draw_view_layers(view);
    } else {
        return;
    }
    camera_view_hook((&g_view_id), 2);
    render_submit_draw_list((&g_view_id), g_cur_list);
}

/* stops the idle-cursor timer and re-samples the mouse */
/* 0x511210 */
void rframe_cursor_timer_clear(void)
{
    g_cursor_timer = 0;
    dinput_poll_mouse(&g_mouse_btn, &DAT_00829064, &DAT_00829068, NULL);
}

/* arms the idle-cursor timer (0x280 ticks) and re-samples the mouse */
/* 0x511240 */
void rframe_cursor_timer_start(void)
{
    g_cursor_timer = g_ticks + 0x280;
    dinput_poll_mouse(&g_mouse_btn, &DAT_00829064, &DAT_00829068, NULL);
}

/* mouse moved or button changed: restart the timer; timer expired: clear it */
/* 0x511270 */
void rframe_update_cursor_idle(void)
{
    int x, y, dx, dy;
    unsigned int btn;

    screen_set_clip_from_rect(RECT_MAIN);
#ifdef NFS4_HEADLESS
    /* D34 (R08b): the headless runtime has no mouse device and dinput_poll_mouse returns without writing the
       outputs; the original reads these locals uninitialized. A mouse at rest: the last position and buttons */
    x = DAT_00829064;
    y = DAT_00829068;
    btn = g_mouse_btn;
#endif
    dinput_poll_mouse(&btn, &x, &y, NULL);
    dx = x - DAT_00829064;
    if (x - DAT_00829064 <= 0)
        dx = -dx;
    dy = y - DAT_00829068;
    if (y - DAT_00829068 <= 0)
        dy = -dy;
    if (dx > 1 || dy > 1 || g_mouse_btn != btn) {
        rframe_cursor_timer_start();
    } else if (g_cursor_timer != 0 && g_ticks >= g_cursor_timer) {
        rframe_cursor_timer_clear();
    }
    if (g_cursor_timer != 0) {
        g_thrashed_cursor_type = 0;
        render_draw_window_quad();
    }
}

/* 0x511320 */
void rframe_draw_overlays(void)
{
    screen_set_clip_from_rect(RECT_MAIN);
    render_set_states_default_a();
    hud_draw_start_lights();
    if (g_net == 2) {
        if (g_cursor_timer != 0)
            hud_draw_menu_buttons();
        if (g_ovlpanel != 0)
            ovlpanel_draw();
    }
    rframe_update_cursor_idle();
}

/* 0x511370 */
void rframe_present_frame(int flag)
{
    int f = (flag == 0) ? 1 : 0;

    render_present_frame(f, f);
    dash_update_texture();
}

/* 0x5113b0 */
void rframe_end_frame(void)
{
    render_call_window_helper();
    render_inc_frame_counter();
}

/* 0x5113c0 */
void rframe_enter_pause_state(void)
{
    menu_reenter_root_screen();
}

/* 0x5113d0 */
void rframe_leave_pause_state(void)
{
    menu_close_dialog();
    rframe_cursor_timer_clear();
}

/* one full frame: both views, then pause/menu handling and overlays; flag = pause/menu frame */
/* 0x5113e0 */
void rframe_draw_frame(int flag)
{
    if (g_fpu_skip == 0)
        cc_fpu_init_load((unsigned short *)&g_cw_saved);
    render_identity_a(3);
    render_init_states();
    if (g_conntype == 1) {
        rframe_present_frame(mm_hud_flag2);
        screen_set_clip_from_rect(RECT_MAIN);
        screen_draw_border_quads();
        rframe_render_view(0, 0);
        rframe_render_view(0, 1);
    } else {
        rframe_present_frame(mm_hud_flag2);
        screen_set_clip_from_rect(RECT_MAIN);
        screen_draw_border_quads();
        rframe_render_view(0, 0);
        if (rframe_second_view_enabled())
            rframe_render_view(1, 0);
    }
    rframe_end_frame();
    if (flag != 0) {
        if (mm_hud_flag2 == 0) {
            mm_hud_flag2 = 1;
            rframe_enter_pause_state();
        }
        render_sync_window();
        render_set_states_default_b();
        if (g_menu_active == 0)
            menu_pump_frame();
        render_flush_and_flip();
        render_init_states();
    } else if (mm_hud_flag2 != 0) {
        mm_hud_flag2 = flag;
        rframe_leave_pause_state();
    }
    if (mm_hud_flag2 == 0)
        rframe_draw_overlays();
    render_identity_b(3);
    if (g_fpu_skip == 0) {
        cc_fpu_init_store((unsigned short *)&g_cw_cur);
        g_cw_saved = g_cw_cur;
        g_cw_cur &= 0xfffff0ff;
        cc_fpu_load((unsigned short *)&g_cw_cur);
    }
}

/* 0x511530 */
void rframe_nop(void)
{
}

/* module init after loading; each step is followed by the load-abort poll */
/* 0x511540 */
void rframe_load_modules(void)
{
    camera_stub_nop_a();
    main_poll_load_abort();
    skid_alloc_buffers();
    main_poll_load_abort();
    skidemit_init_wheel_state();
    main_poll_load_abort();
    hud_init();
    main_poll_load_abort();
    particle_reset_all_a();
    main_poll_load_abort();
}

/* 0x511580 */
void rframe_unload_modules_a(void)
{
    render_reset_pixel_sample_call();
    main_poll_load_abort();
    sky_reset_lightning();
    main_poll_load_abort();
    weather_init_params();
    main_poll_load_abort();
    zsort_reset();
    main_poll_load_abort();
    trkfx_reset();
    rframe_cursor_timer_clear();
    rframe_reset_arena();
}

/* 0x5115c0 */
void rframe_reset_modules(void)
{
    render_reset_pixel_sample_a();
    camera_stub_nop_c();
    skid_reset_buffers();
    skidemit_reset_wheel_state();
    particle_reset_all_b();
    sky_reset_lightning_wrapper();
    weather_reset();
    rframe_cursor_timer_clear();
}

/* 0x5115f0 */
void rframe_reset_texture_state(void)
{
    texture_call_46cea0();
    main_poll_load_abort();
    mm_hud_flag2 = 0;
    main_poll_load_abort();
    rframe_reset_arena();
}

/* per-frame callback (cblist 0x853b90, priority 100) */
/* 0x511620 */
void rframe_per_frame_update(int a)
{
    (void)a;
    screen_update_letterbox();
    render_update_pixel_sample_enable();
    sky_update_lightning();
    lightning_update(0);
    particle_update_all();
    flare_update_all();
}

/* per-frame callback (cblist 0x853b94, priority 100) */
/* 0x511660 */
void rframe_per_frame_update_b(int a)
{
    (void)a;
    trkfx_update_emitters();
    flare_spawn_particles();
}

/* registers the callbacks (the function addresses are the ORIGINAL ones) */
/* 0x511690 */
void rframe_register_callbacks(void)
{
    cblist_insert(g_cblist, (void *)camera_update_all, 0, 6);
    cblist_insert(g_cblist, (void *)rframe_per_frame_update, 0, 100);
    cblist_insert(g_sim_cblist_a, (void *)rframe_per_frame_update_b, 0, 100);
}

/* 0x5116e0 */
void rframe_unload_modules_b(void)
{
    render_reset_pixel_sample_b();
    texture_call_nop_a();
    skid_free_buffers();
    skidemit_noop();
    hud_free_font();
    particle_clear_particles();
    trkfx_noop();
    zsort_noop();
}

/* 0x511710 */
void rframe_init(void)
{
    render_init_driver();
    rframe_init_arena();
}

/* 0x511720 */
void rframe_shutdown(void)
{
    rframe_free_arena();
    render_noop_b();
}
