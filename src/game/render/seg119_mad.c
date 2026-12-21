/* seg119: .mad movie player (mad_*): frame buffers (software overlay or THRASH texture tiles), clock sync with the
   audio stream, MAD chunk decoding loop, and the idle-demo timer of the front end. */
#include "nfs4.h"
#include <string.h>


/* player state (0x81eb2c..0x821560) */
#define g_q_time(k)     (*(int *)((char *)&DAT_0081eb5c + (k) * 8))   /* queue entry k: display time, buffer (at +4) */
#define g_q_buf(k)      (*(void * *)PSLOT_DATA((char *)NFS4_BLK(DAT_0081eb60) + (k) * 8))
#define TILE(r, c)      ((unsigned int *)((char *)&DAT_0081ebe4 + (r) * 0x500 + (c) * 0x80))   /* 4 vertices of 8 dwords */
#define g_tex(r, c)     (*(int *)((char *)&DAT_008213e4 + (r) * 0x28 + (c) * 4))

#define TAG_MADm        0x6d44414d
#define TAG_MADe        0x6544414d
#define TAG_MADk        0x6b44414d

/* THRASH entry points (stdcall pointers in the dynamic import globals) */
#define T_SETSTATE      ((int (__stdcall *)(int, intptr_t))(*(void * *)&p_THRASH_setstate))
#define T_SYNC          ((void (__stdcall *)(int))(*(void * *)&p_THRASH_sync))
#define T_WINDOW        ((void (__stdcall *)(int))(*(void * *)&p_THRASH_window))
#define T_CLEARWINDOW   ((void (__stdcall *)(void))(*(void * *)&p_THRASH_clearwindow))
#define T_TUPDATE       ((void (__stdcall *)(int, void *, int))(*(void * *)&p_THRASH_tupdate))
#define T_SETTEXTURE    ((void (__stdcall *)(int))(*(void * *)&p_THRASH_settexture))
#define T_DRAWQUAD      ((void (__stdcall *)(void *, void *, void *, void *))(*(void * *)&p_THRASH_drawquad))
#define T_FLUSHWINDOW   ((void (__stdcall *)(void))(*(void * *)&p_THRASH_flushwindow))
#define T_PAGEFLIP      ((void (__stdcall *)(void))(*(void * *)&p_THRASH_pageflip))

/* names.tsv declares these with the wrong convention/result: render_talloc takes all 5 args on the stack (ret 0x14),
   astrm_open_stream_mode1 / astrm_queue_item_mode2 return a handle in EAX */
typedef int (__stdcall *talloc_fn)(int, int, int, int, int);
typedef int (*astrm_open_fn)(void *, int *, int, int, int *, int);
typedef int (*astrm_queue_fn)(unsigned int, unsigned short, unsigned int);
int __stdcall render_talloc(int, int, int, int, int);
#define RENDER_TALLOC   ((talloc_fn)(uintptr_t)render_talloc)
#define ASTRM_OPEN1     ((astrm_open_fn)(uintptr_t)astrm_open_stream_mode1)
#define ASTRM_QUEUE2    ((astrm_queue_fn)(uintptr_t)astrm_queue_item_mode2)

/* advance the frame time by one frame step (16.16 accumulator kept in frac) */
#define ADVANCE(time, frac) do { (frac) += g_frame_step; (time) += (frac) >> 16; (frac) &= 0xffff; } while (0)

/* fill one 8-dword vertex of a tile: x, y, z, rhw, color, spec, u, v */
static void put_vertex(unsigned int *v, float x, float y, unsigned int u, unsigned int vv)
{
    *(float *)&v[0] = x;
    *(float *)&v[1] = y;
    v[2] = 0x3f7fff00;
    v[3] = 0x37800080;
    v[4] = 0xffffffff;
    v[5] = 0;
    v[6] = u;
    v[7] = vv;
}

/* set up nframes frame buffers (w*h*2 bytes each) and the output: software overlay, or a grid of 64x64 THRASH
   texture tiles with 4 vertices each. Returns use_textures. */
/* 0x4e80d0 */
int mad_init_frame_buffers(int x, int y, int w, int h, int nframes, int use_textures, int double_size, int flags)
{
    int i, r, c, scale, rem;
    unsigned int *t;

    if (nframes > 0x10)
        fatal_error((&DAT_0059a102));
    g_vx = x;
    g_vy = y;
    g_vw = w;
    DAT_0081eb40 = h;
    g_tex_mode = use_textures;
    g_nframes = nframes;
    g_nqueued = 0;
    g_shown = 0;
    DAT_0081eb54 = 0;
    DAT_0081eb58 = 0;
    for (i = 0; i < g_nframes; i++)
        g_q_buf(i) = mem_alloc((NFS4_BLK(DAT_0059a131)), g_vw * 2 * DAT_0081eb40, g_heap_default_flags);
    if (g_tex_mode == 0) {
        ddovl_init(g_vx, g_vy, g_vw, DAT_0081eb40, double_size, flags);
    } else {
        scale = double_size == 0 ? 1 : 2;
        DAT_00821524 = surf_alloc(0x40, 0x40, 0x10, g_heap_default_flags);
        render_reset_textures();
        T_SETSTATE(2, 1);
        T_SETSTATE(7, 1);
        T_SETSTATE(0xd, 0);
        g_tilesx = (g_vw + 0x3f) / 0x40;
        g_tilesy = (DAT_0081eb40 + 0x3f) / 0x40;
        for (r = 0; r < g_tilesy; r++) {
            for (c = 0; c < g_tilesx; c++) {
                CC_F32 float x0, y0, x1, y1;

                g_tex(r, c) = RENDER_TALLOC(0x40, 0x40, 4, 0, 0);
                t = TILE(r, c);
                x0 = (float)((scale << 6) * c + g_vx);
                y0 = (float)((scale << 6) * r + g_vy);
                x1 = (float)((scale << 6) * (c + 1) + g_vx);
                y1 = (float)((scale << 6) * (r + 1) + g_vy);
                put_vertex(t + 0, x0, y0, 0, 0);
                put_vertex(t + 8, x1, y0, 0x3f800000, 0);
                put_vertex(t + 16, x1, y1, 0x3f800000, 0x3f800000);
                put_vertex(t + 24, x0, y1, 0, 0x3f800000);
            }
        }
        /* partial last column / row: clip the quad to the video size */
        rem = w % 0x40;
        if (rem > 0) {
            for (r = 0; r < g_tilesy; r++) {
                t = TILE(r, g_tilesx - 1);
                *(float *)&t[8] = (float)(scale * g_vw + g_vx - 1);
                *(float *)&t[16] = (float)(scale * g_vw + g_vx - 1);
                *(float *)&t[14] = (float)(((double)rem - 1.0 / (double)scale) * DAT_0059a132);
                *(float *)&t[22] = (float)(((double)rem - 1.0 / (double)scale) * DAT_0059a132);
            }
        }
        rem = h % 0x40;
        if (rem > 0) {
            for (c = 0; c < g_tilesx; c++) {
                t = TILE(g_tilesy - 1, c);
                *(float *)&t[17] = (float)(scale * DAT_0081eb40 + g_vy - 1);
                *(float *)&t[25] = (float)(scale * DAT_0081eb40 + g_vy - 1);
                *(float *)&t[23] = (float)(((double)rem - 1.0 / (double)scale) * DAT_0059a132);
                *(float *)&t[31] = (float)(((double)rem - 1.0 / (double)scale) * DAT_0059a132);
            }
        }
    }
    return use_textures;
}

/* free the frame buffers and the overlay / texture tiles */
/* 0x4e8920 */
void mad_free_frame_buffers(void)
{
    int i;

    for (i = 0; i < g_nframes; i++)
        mem_free(g_q_buf(i));
    if (g_tex_mode == 0) {
        ddovl_release_surface();
    } else {
        surf_free(DAT_00821524);
        T_SYNC(0);
        render_reset_textures();
    }
}

/* next unused frame buffer, or 0 when all are queued */
/* 0x4e8980 */
char *mad_get_free_frame_buffer(void)
{
    if (g_nqueued == g_nframes)
        return 0;
    return g_q_buf(g_nqueued);
}

/* insert the first free buffer into the (time, buffer) queue, sorted by time */
/* 0x4e89b0 */
void mad_queue_frame(int timestamp)
{
    int n = g_nqueued;
    void *buf = g_q_buf(n);
    int i = n;

    while (i > 0 && timestamp <= g_q_time(i - 1)) {
        g_q_time(i) = g_q_time(i - 1);
        g_q_buf(i) = g_q_buf(i - 1);
        i--;
    }
    g_q_time(i) = timestamp;
    g_q_buf(i) = buf;
    g_nqueued = n + 1;
}

/* show the newest queued frame whose time has come, drop the older ones; 1 if one was shown */
/* 0x4e8a30 */
int mad_present_due_frame(int time)
{
    int idx, r, c, k;
    void *tmp;

    if (g_nqueued == 0)
        return 0;
    if (time < g_q_time(0))
        return 0;
    idx = 1;
    while (idx < g_nqueued && time >= g_q_time(idx))
        idx++;
    if (g_tex_mode == 0) {
        ddovl_present_frame((unsigned int *)g_q_buf(idx - 1));
    } else {
        gfx_set_surface(DAT_00821524);
        T_WINDOW(2);
        T_CLEARWINDOW();
        for (r = 0; r < g_tilesy; r++) {
            for (c = 0; c < g_tilesx; c++) {
                yuv_blit_frame(c * -0x40, r * -0x40, g_q_buf(idx - 1), g_vw, DAT_0081eb40, 0);
                T_TUPDATE(g_tex(r, c), *(char **)PSLOT(SoftSurf, DAT_00821524, 0x20) + 0x10, 0);   /* SoftSurf +0x20: image */
                T_SETTEXTURE(g_tex(r, c));
                T_DRAWQUAD(TILE(r, c), TILE(r, c) + 8, TILE(r, c) + 16, TILE(r, c) + 24);
            }
        }
        T_FLUSHWINDOW();
        T_PAGEFLIP();
    }
    /* bookkeeping: the two words before the queue (0x81eb54/58) accumulate the lag and the skipped entries */
    DAT_0081eb58 += time - g_q_time(idx - 1);
    DAT_0081eb54 += idx - 1;
    g_shown++;
    for (k = 0; k < g_nframes - idx; k++) {
        tmp = g_q_buf(k);
        g_q_time(k) = g_q_time(k + idx);
        g_q_buf(k) = g_q_buf(k + idx);
        g_q_buf(k + idx) = tmp;
    }
    g_nqueued -= idx;
    return 1;
}

/* 3 in texture mode, else the overlay's status */
/* 0x4e8cc0 */
int mad_get_display_status(void)
{
    if (g_tex_mode != 0)
        return 3;
    return ddovl_get_mode();
}

/* remember the audio stream used for sync (-1 = none) and start the clock */
/* 0x4e8ce0 */
void mad_start_clock(int audio_handle)
{
    g_audio_handle = audio_handle;
    g_audio_sync = audio_handle >= 0 ? 1 : 0;
    g_clock_base = timer_get_tick_ms();
    g_audio_pos = 0;
    g_drift = 0;
}

/* elapsed ticks, corrected toward the audio stream position (1/8 smoothing, reset when the drift grows) */
/* 0x4e8d30 */
int mad_get_clock(void)
{
    unsigned int info[4];
    int now, clk, pos, drift, a;

    now = timer_get_tick_ms();
    clk = now - g_clock_base;
    if (g_audio_sync != 0) {
        astrm_get_info(g_audio_handle, info);
        pos = (int)info[1];
        if (pos > g_audio_pos) {
            g_audio_pos = pos;
            drift = g_drift;
            drift = drift - drift / 8 + (pos - clk);
            a = drift > 0 ? drift : -drift;
            if (a > 0x108) {
                g_clock_base = g_clock_base - drift / 8;
                drift = 0;
                clk = now - g_clock_base;
            }
            g_drift = drift;
        }
    }
    return clk;
}

/* any key press sets the abort flag */
/* 0x4e8e00 */
void mad_poll_abort_key(void)
{
    if (fe_key_poll(1) != 0)
        g_abort = 1;
}

/* release every chunk currently available on the stream (audio chunks are dropped) */
/* 0x4e8e20 */
void mad_drain_stream(void *stream)
{
    int *chunk;

    for (;;) {
        chunk = (int *)stream_get(stream);
        if (chunk == NULL)
            break;
        stream_release(stream, chunk);
    }
}

/* next MADm/MADe/MADk chunk (counted in g_nvideo), others are released; NULL at the end of the stream */
/* 0x4e8e50 */
int *mad_get_next_video_chunk(void *stream)
{
    int *chunk;

    for (;;) {
        chunk = (int *)stream_get(stream);
        if (chunk != NULL) {
            if (*chunk == TAG_MADm || *chunk == TAG_MADe || *chunk == TAG_MADk) {
                g_nvideo++;
                return chunk;
            }
            stream_release(stream, chunk);
        }
        if (stream_isendofstream(stream) != 0)
            return NULL;
    }
}

/* play a .mad file: queue it on a stream, pre-decode frames, then decode/present in step with the clock until
   the end, or until *abort_flag / a key press. The first decode of the original reads an uninitialised "previous
   frame" pointer (harmless for a key frame): it is 0 here. */
/* 0x4e8ec0 */
void mad_play_stream(char *path, int *abort_flag, int p3, int p4, int p5)
{
    int *mem, *abuf, *chunk;
    void *tap, *tap_audio;
    unsigned int qres;
    int audio_h, bufsz, x, y, time, now, presented, sy, sx, idx, handle;
    int frac;
    char *buf, *prev = 0;
    unsigned int params[5];
    unsigned int info[4];

    mem = mem_alloc((&DAT_0059a13a), 0x100000, g_heap_default_flags);
    tap = stream_create(2, 2, 2, mem, 0x100000);
    tap_audio = stream_taphandle(tap, 2);
    stream_setfilter(tap, 1, 0xffff, 0x4353, 2);
    qres = stream_queuefile(tap, path, 0, 0);
    chunk = mad_get_next_video_chunk(tap);
    if (chunk == NULL)
        fatal_error((&DAT_0059a13b));
    g_frame_step = chunk[3];
    g_mw = *(int *)((char *)chunk + 0xe) >> 16;
    g_mh = *(int *)((char *)chunk + 0x10) >> 16;
    g_nvideo = 1;
    g_nkeyskip = 0;
    g_neskip = 0;
    if (p4 == 0) {
        x = (g_disp_w - g_mw) / 2;
        y = (g_disp_h - g_mh) / 2;
    } else {
        x = g_disp_w / 2 - g_mw;
        y = g_disp_h / 2 - g_mh;
    }
    mad_init_frame_buffers(x, y, g_mw, g_mh, 6, p3, p4, p5);
    time = 0;
    frac = 0;
    buf = mad_get_free_frame_buffer();
    while (chunk != NULL && buf != 0) {
        madcodec_begin_frame((unsigned short *)(chunk + 6), *chunk != TAG_MADk, *((unsigned char *)chunk + 0x15));
        for (sy = 0; sy < g_mh; sy += 0x10) {
            for (sx = 0; sx < g_mw; sx += 0x10) {
                idx = (sy * g_mw + sx) / 2;
                madcodec_decode_macroblock(idx * 4 + prev, (unsigned int *)(idx * 4 + buf), g_mw);
            }
        }
        if (*chunk != TAG_MADe)
            prev = buf;
        stream_release(tap, chunk);
        mad_queue_frame(time);
        ADVANCE(time, frac);
        buf = mad_get_free_frame_buffer();
        chunk = mad_get_next_video_chunk(tap);
    }
    snd_init_play_params(params);
    bufsz = snd_calc_buffer_size_a(1, 0x1e);
    abuf = mem_alloc((&DAT_0059a15a), bufsz, g_heap_default_flags);
    handle = ASTRM_OPEN1(tap_audio, (int *)params, 1, 0x1e, abuf, bufsz);
    if (stream_gettable(tap_audio) == 0)
        audio_h = -1;
    else
        audio_h = ASTRM_QUEUE2(handle, 0, qres);
    mad_start_clock(audio_h);
    g_abort = 0;
    while (chunk != NULL && g_abort == 0) {
        timer_dispatch(0);
        if (ddovl_get_mode() == 2)
            *abort_flag = 1;
        now = mad_get_clock();
        if (*chunk == TAG_MADe && (*abort_flag != 0 || time - now < 0x85)) {
            g_neskip++;
            ADVANCE(time, frac);
            stream_release(tap, chunk);
            chunk = mad_get_next_video_chunk(tap);
            if (chunk == NULL)
                break;
        }
        if (time - now < 0x43) {
            do {
                if (*chunk == TAG_MADe)
                    g_neskip++;
                else
                    g_nkeyskip++;
                ADVANCE(time, frac);
                stream_release(tap, chunk);
                chunk = mad_get_next_video_chunk(tap);
            } while (chunk != NULL && *chunk != TAG_MADk);
            if (chunk == NULL)
                break;
        }
        while ((buf = mad_get_free_frame_buffer()) == 0) {
            now = mad_get_clock();
            mad_present_due_frame(now);
            HL_IDLE();                  /* headless: the movie clock moves with the virtual clock */
        }
        madcodec_begin_frame((unsigned short *)(chunk + 6), *chunk != TAG_MADk, *((unsigned char *)chunk + 0x15));
        presented = 0;
        for (sy = 0; sy < g_mh; sy += 0x10) {
            for (sx = 0; sx < g_mw; sx += 0x10) {
                idx = (sy * g_mw + sx) / 2;
                madcodec_decode_macroblock(idx * 4 + prev, (unsigned int *)(idx * 4 + buf), g_mw);
            }
            if (presented == 0) {
                now = mad_get_clock();
                presented = mad_present_due_frame(now);
            }
        }
        if (*chunk != TAG_MADe)
            prev = buf;
        stream_release(tap, chunk);
        mad_queue_frame(time);
        if (audio_h < 0)
            mad_drain_stream(tap_audio);
        ADVANCE(time, frac);
        chunk = mad_get_next_video_chunk(tap);
        mad_poll_abort_key();
    }
    for (;;) {
        now = mad_get_clock();
        if (now >= time)
            break;
        mad_present_due_frame(now);
        timer_dispatch(0);
        HL_IDLE();
    }
    if (audio_h >= 0) {
        do {
            astrm_get_info(audio_h, info);
            timer_dispatch(0);
            mad_poll_abort_key();
            if (info[0] == 3)
                break;
            HL_IDLE();
        } while (g_abort == 0);
    }
    sndplay_destroy(handle);
    stream_destroy(tap);
    mem_free(mem);
    mem_free(abuf);
    mad_free_frame_buffers();
}

/* play movie `name` from the movie directory (if the file exists and movies are not disabled); returns 1 */
/* 0x4e94a0 */
int mad_play_file(char *name)
{
    char path[260];
    int abort_flag[2];
    int p3, p5, p4;

    if (g_mad_disabled == 0) {
        strcpy(path, main_get_dir_string(10));
        strcat(path, name);
        if (file_exists(path) != 0) {
            kbd_flush_queue();
            thrashed_clear_and_flip_restore_state();
            audio_free_stream_buffer();
            if ((g_render_flags & 1) != 0 || (g_render_flags & 8) != 0) {
                p5 = 1;
                p3 = 0;
            } else {
                p5 = g_mad_disabled;
                p3 = 1;
            }
            abort_flag[0] = 0;
            abort_flag[1] = 0;
            p4 = g_audio_quality - 1;
            if (p4 <= 1) {
                p4 = 1;
                abort_flag[0] = 1;
            }
            if (p4 > 3)
                p4 = 3;
            mad_play_stream(path, abort_flag, p3, p4, p5);
            thrashed_clear_and_flip_reset_cursors();
            kbd_flush_queue();
            audio_create_stream();
        }
    }
    return 1;
}

/* idle timer = current tick */
/* 0x4e95f0 */
void mad_reset_idle_timer(void)
{
    g_idle_since = g_ticks;
}

/* front-end idle demo: after 0x1400 idle ticks play the next demo movie (cycle of 4) and restart the music */
/* 0x4e9610 */
int mad_idle_demo_update(void)
{
    if (g_mad_disabled != 0)
        return 0;
    if (g_demo_blocked != 0)
        return 0;
    if (ui_is_active() != 0)
        mad_reset_idle_timer();
    if (g_cd_mode == 1) {
        mad_reset_idle_timer();
        return 0;
    }
    if (cl_mouse_x != g_idle_x || cl_mouse_y != g_idle_y) {
        g_idle_x = cl_mouse_x;
        g_idle_y = cl_mouse_y;
        mad_reset_idle_timer();
        return 0;
    }
    if (g_ticks - g_idle_since < 0x1400)
        return 0;
    audio_stop_music_wait_b();
    switch ((unsigned int)g_demo_next) {
    case 0: mad_play_file("NFStitle.mad"); break;
    case 1: mad_play_file("demoav1.mad"); break;
    case 2: mad_play_file("demoav2.mad"); break;
    case 3: mad_play_file("demoav3.mad"); break;
    default: break;
    }
    audio_start_music(0x62, g_music_vol, 1);
    g_demo_next = (g_demo_next + 1) % 4;
    mad_reset_idle_timer();
    return 1;
}
