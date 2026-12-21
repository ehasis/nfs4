/* seg165: streamed .mad video playback with up to 10 movie slots (madstrm_*). */
#include "nfs4.h"
#include <string.h>

/* Movie slot (0xe8 bytes each, 10 slots at 0x8981c4):
   +0x00 active  +0x04 name[16]  +0x14 double-size flag  +0x18 frame time (ms)  +0x1c time fraction (16.16)
   +0x20 stream  +0x24 tap (drained after each frame)  +0x28 current MAD chunk  +0x2c stream buffer
   +0x30 previous decoded frame  +0x34/+0x38 params of open_movie  +0x3c/+0x40 params of register_movie
   +0x44.. queue of (time, buffer) pairs, 8 bytes each, buffer pointers of the free list at +0x48+8*i
   +0xc4 frame step (16.16)  +0xc8 width  +0xcc height  +0xd0 clock base  +0xd4  +0xd8 w  +0xdc h
   +0xe0 buffer count  +0xe4 queued frames
   Pointer slots (R09a): +0x20 stream, +0x24 tap, +0x28 chunk, +0x2c stream buffer, +0x30 previous frame,
   +0x48+8*i frame buffers. */
#define MV(m, o, t)     (*(t *)((char *)(m) + (o)))
/* a pointer slot of a movie slot: the slots live in the data block (0x8981c4), their pointers in the mirror
   (spec R09b) */
#define MVP(m, o, t)    (*(t *)PSLOT_DATA((char *)(m) + (o)))
#define SLOT(i)         ((char *)&DAT_008981c4 + (i) * 0xe8)
#define CHUNK(m)        MVP(m, 0x28, int *)
#define TAG_MADm        0x6d44414d
#define TAG_MADe        0x6544414d
#define TAG_MADk        0x6b44414d

/* advance the frame time by one frame step (16.16 accumulator) */
#define ADVANCE(m) do { MV(m, 0x1c, int) += MV(m, 0xc4, int); MV(m, 0x18, int) += MV(m, 0x1c, int) >> 16; \
                        MV(m, 0x1e, short) = 0; } while (0)

/* allocate count frame buffers (w*2*h bytes) and set up the video overlay; returns ret */
/* 0x529fd0 */
int madstrm_init_frame_buffers(char *movie, int x, int y, int w, int h, int count, int ret, int p8, int p9)
{
    int i;

    if (count > 0x10)
        fatal_error((&DAT_0059eff5));
    MV(movie, 0xd8, int) = w;
    MV(movie, 0xdc, int) = h;
    MV(movie, 0xe0, int) = count;
    MV(movie, 0xe4, int) = 0;
    for (i = 0; i < MV(movie, 0xe0, int); i++)
        MVP(movie, 0x48 + i * 8, void *) = mem_alloc((&DAT_0059f024), w * 2 * h, g_heap_default_flags);
    ddovl_init(x, y, MV(movie, 0xd8, int), MV(movie, 0xdc, int), p8, p9);
    return ret;
}

/* free the frame buffers and the overlay surface */
/* 0x52a0a0 */
void madstrm_free_frame_buffers(char *movie)
{
    int i;

    for (i = 0; i < MV(movie, 0xe0, int); i++)
        mem_free(MVP(movie, 0x48 + i * 8, void *));
    ddovl_release_surface();
}

/* next unused frame buffer, or NULL when every buffer is queued */
/* 0x52a0e0 */
void *madstrm_get_free_frame_buffer(char *movie)
{
    if (MV(movie, 0xe4, int) == MV(movie, 0xe0, int))
        return NULL;
    return MVP(movie, 0x48 + MV(movie, 0xe4, int) * 8, void *);
}

/* insert the first free buffer into the (time, buffer) queue, sorted by timestamp */
/* 0x52a120 */
void madstrm_queue_frame_by_time(char *movie, int timestamp)
{
    void *buf = MVP(movie, 0x48 + MV(movie, 0xe4, int) * 8, void *);
    int i = MV(movie, 0xe4, int);

    while (i > 0 && timestamp <= MV(movie, 0x3c + i * 8, int)) {
        MV(movie, 0x44 + i * 8, int) = MV(movie, 0x3c + i * 8, int);
        MVP(movie, 0x48 + i * 8, void *) = MVP(movie, 0x40 + i * 8, void *);
        i--;
    }
    MV(movie, 0x44 + i * 8, int) = timestamp;
    MVP(movie, 0x48 + i * 8, void *) = buf;
    MV(movie, 0xe4, int)++;
}

/* start the movie clock; returns its second argument */
/* 0x52a1c0 */
int madstrm_start_clock(char *movie, int val)
{
    MV(movie, 0xd0, unsigned int) = timer_get_tick_ms();
    MV(movie, 0xd4, int) = 0;
    return val;
}

/* milliseconds since madstrm_start_clock */
/* 0x52a200 */
int madstrm_get_elapsed_time(char *movie)
{
    return timer_get_tick_ms() - MV(movie, 0xd0, int);
}

/* release every chunk currently available on the stream */
/* 0x52a230 */
void madstrm_drain_stream(void *stream)
{
    int *chunk;

    for (;;) {
        chunk = (int *)stream_get(stream);
        if (chunk == NULL)
            break;
        stream_release(stream, chunk);
    }
}

/* next MADm/MADe/MADk chunk of the stream (others are released); NULL at the end of the stream */
/* 0x52a260 */
int *madstrm_get_next_chunk(void *stream)
{
    int *chunk;

    for (;;) {
        chunk = (int *)stream_get(stream);
        if (chunk != NULL) {
            if (*chunk == TAG_MADm || *chunk == TAG_MADe || *chunk == TAG_MADk)
                return chunk;
            stream_release(stream, chunk);
        }
        if (stream_isendofstream(stream) != 0)
            return NULL;
    }
}

/* show the newest queued frame whose time has come and drop the older ones; 1 if something was shown */
/* 0x52a2d0 */
int madstrm_present_due_frame(char *movie, int now)
{
    int idx, k;
    void *tmp;

    if (MV(movie, 0xe4, int) == 0)
        return 0;
    if (now < MV(movie, 0x44, int))
        return 0;
    idx = 1;
    while (idx < MV(movie, 0xe4, int) && now >= MV(movie, 0x44 + idx * 8, int))
        idx++;
    vidwall_render_to_tiles(MV(movie, 0x34, int), MV(movie, 0x38, int), MV(movie, 0x3c, int), MV(movie, 0x40, int),
                            MVP(movie, 0x40 + idx * 8, void *), MV(movie, 0xd8, int), MV(movie, 0xdc, int),
                            MV(movie, 0x14, int));
    for (k = 0; k < MV(movie, 0xe0, int) - idx; k++) {
        tmp = MVP(movie, 0x48 + k * 8, void *);
        MV(movie, 0x44 + k * 8, int) = MV(movie, 0x44 + (k + idx) * 8, int);
        MVP(movie, 0x48 + k * 8, void *) = MVP(movie, 0x48 + (k + idx) * 8, void *);
        MVP(movie, 0x48 + (k + idx) * 8, void *) = tmp;
    }
    MV(movie, 0xe4, int) -= idx;
    return 1;
}

/* mark all 10 slots inactive with an empty name; returns its argument */
/* 0x52a400 */
void *madstrm_clear_movie_slots(void *a)
{
    int i;

    for (i = 0; i < 10; i++) {
        MV(SLOT(i), 0, int) = 0;
        MV(SLOT(i), 4, char) = 0;
    }
    return a;
}

/* remember a movie file (name under main_get_dir_string(10)) in a slot if it exists */
/* 0x52a470 */
void madstrm_register_movie(int slot, char *name, int a, int b, int c)
{
    char *m = SLOT(slot);
    char path[260];

    strcpy(path, main_get_dir_string(10));
    strcat(path, name);
    if (file_exists(path) != 0) {
        strncpy(m + 4, name, 0xf);
        MV(m, 0x14, int) = c;
        MV(m, 0x3c, int) = a;
        MV(m, 0x40, int) = b;
    } else {
        MV(m, 4, char) = 0;
    }
}

/* open the movie of a slot again with the parameters saved by the last open */
/* 0x52a550 */
void madstrm_reopen_movie(int slot)
{
    madstrm_open_movie(slot, MV(SLOT(slot), 0x34, int), MV(SLOT(slot), 0x38, int));
}

/* open the movie of a slot: create the stream, read the first MAD chunk, pre-decode the first frames */
/* 0x52a5a0 */
int madstrm_open_movie(int slot, int p2, int p3)
{
    char *m = SLOT(slot);
    char path[260];
    int x, y, sx, sy, idx;
    void *buf;
    int *chunk;

    if (MV(m, 0, int) != 0)
        madstrm_close_movie(m);
    if (MV(m, 4, char) != 0 && g_mad_disabled == 0) {
        strcpy(path, main_get_dir_string(10));
        strcat(path, m + 4);
        MV(m, 0, int) = 1;
        MV(m, 0x34, int) = p2;
        MV(m, 0x38, int) = p3;
        MVP(m, 0x2c, void *) = mem_alloc((&DAT_0059f025), 100000, g_heap_default_flags);
        MVP(m, 0x20, void *) = stream_create(2, 2, 2, MVP(m, 0x2c, int *), 100000);
        MVP(m, 0x24, void *) = stream_taphandle(MVP(m, 0x20, void *), 2);
        stream_setfilter(MVP(m, 0x20, void *), 1, 0xffff, 0x4353, 2);
        stream_queuefile(MVP(m, 0x20, void *), path, 0, 0);
        CHUNK(m) = madstrm_get_next_chunk(MVP(m, 0x20, void *));
        if (CHUNK(m) == NULL)
            fatal_error((&DAT_0059f026));
        MV(m, 0xc4, int) = *(int *)((char *)CHUNK(m) + 0xc);
        MV(m, 0xc8, int) = *(int *)((char *)CHUNK(m) + 0xe) >> 16;
        MV(m, 0xcc, int) = *(int *)((char *)CHUNK(m) + 0x10) >> 16;
        if (MV(m, 0x14, int) == 0) {
            x = (g_disp_w - MV(m, 0xc8, int)) / 2;
            y = (g_disp_h - MV(m, 0xcc, int)) / 2;
        } else {
            x = g_disp_w / 2 - MV(m, 0xc8, int);
            y = g_disp_h / 2 - MV(m, 0xcc, int);
        }
        madstrm_init_frame_buffers(m, x, y, MV(m, 0xc8, int), MV(m, 0xcc, int), 6, 0, MV(m, 0x14, int), 1);
        MV(m, 0x18, int) = 0;
        MV(m, 0x1c, int) = 0;
        buf = madstrm_get_free_frame_buffer(m);
        while (CHUNK(m) != NULL && buf != NULL) {
            chunk = CHUNK(m);
            madcodec_begin_frame((unsigned short *)(chunk + 6), *chunk != TAG_MADk, *((unsigned char *)chunk + 0x15));
            for (sy = 0; sy < MV(m, 0xcc, int); sy += 0x10) {
                for (sx = 0; sx < MV(m, 0xc8, int); sx += 0x10) {
                    idx = (sy * MV(m, 0xc8, int) + sx) / 2;
                    madcodec_decode_macroblock(idx * 4 + MVP(m, 0x30, char *), (unsigned int *)(idx * 4 + (char *)buf), MV(m, 0xc8, int));
                }
            }
            if (*CHUNK(m) != TAG_MADe)
                MVP(m, 0x30, void *) = buf;
            stream_release(MVP(m, 0x20, void *), CHUNK(m));
            madstrm_queue_frame_by_time(m, MV(m, 0x18, int));
            ADVANCE(m);
            buf = madstrm_get_free_frame_buffer(m);
            CHUNK(m) = madstrm_get_next_chunk(MVP(m, 0x20, void *));
        }
        madstrm_start_clock(m, -1);
    }
    return 1;
}

/* 1 if the slot is not playing */
/* 0x52a990 */
int madstrm_slot_is_free(int slot)
{
    if (MV(SLOT(slot), 0, int) != 0)
        return 0;
    return 1;
}

/* per-tick update of every playing movie: skip late frames, decode the next frame, present due frames.
   Returns 1 as soon as one movie reaches its end (and is closed), else 0. */
/* 0x52a9d0 */
int madstrm_update_playback(void)
{
    int i, now, sy, sx, idx, presented;
    char *m;
    void *buf;
    int *chunk;

    for (i = 0; i < 10; i++) {
        m = SLOT(i);
        if (MV(m, 0, int) == 0)
            continue;
        now = madstrm_get_elapsed_time(m);
        if (*CHUNK(m) == TAG_MADe) {
            ADVANCE(m);
            stream_release(MVP(m, 0x20, void *), CHUNK(m));
            CHUNK(m) = madstrm_get_next_chunk(MVP(m, 0x20, void *));
            if (CHUNK(m) == NULL) {
                madstrm_close_movie(m);
                return 1;
            }
        }
        if (MV(m, 0x18, int) - now < 0x43) {
            do {
                ADVANCE(m);
                stream_release(MVP(m, 0x20, void *), CHUNK(m));
                CHUNK(m) = madstrm_get_next_chunk(MVP(m, 0x20, void *));
                if (CHUNK(m) == NULL)
                    break;
            } while (*CHUNK(m) != TAG_MADk);
            if (CHUNK(m) == NULL) {
                madstrm_close_movie(m);
                return 1;
            }
        }
        buf = madstrm_get_free_frame_buffer(m);
        if (buf == NULL) {
            now = madstrm_get_elapsed_time(m);
            madstrm_present_due_frame(m, now);
            continue;
        }
        chunk = CHUNK(m);
        madcodec_begin_frame((unsigned short *)(chunk + 6), *chunk != TAG_MADk, *((unsigned char *)chunk + 0x15));
        presented = 0;
        for (sy = 0; sy < MV(m, 0xcc, int); sy += 0x10) {
            for (sx = 0; sx < MV(m, 0xc8, int); sx += 0x10) {
                idx = (sy * MV(m, 0xc8, int) + sx) / 2;
                madcodec_decode_macroblock(MVP(m, 0x30, char *) + idx * 4, (unsigned int *)((char *)buf + idx * 4), MV(m, 0xc8, int));
            }
            if (presented == 0) {
                now = madstrm_get_elapsed_time(m);
                presented = madstrm_present_due_frame(m, now);
            }
        }
        if (*CHUNK(m) != TAG_MADe)
            MVP(m, 0x30, void *) = buf;
        stream_release(MVP(m, 0x20, void *), CHUNK(m));
        madstrm_queue_frame_by_time(m, MV(m, 0x18, int));
        madstrm_drain_stream(MVP(m, 0x24, void *));
        ADVANCE(m);
        CHUNK(m) = madstrm_get_next_chunk(MVP(m, 0x20, void *));
        if (CHUNK(m) == NULL) {
            madstrm_close_movie(m);
            return 1;
        }
    }
    return 0;
}

/* close a movie: stop it, destroy the stream, free the buffers.
   The "emptying frame" loop of the original never runs (its counter starts equal to its limit). */
/* 0x52acf0 */
void madstrm_close_movie(char *movie)
{
    int now;

    if (MV(movie, 0, int) != 0) {
        MV(movie, 0, int) = 0;
        madstrm_get_elapsed_time(movie);
        now = MV(movie, 0x18, int);
        while (now < MV(movie, 0x18, int)) {
            ((int (*)(int, ...))(uintptr_t)hook_stub_return_arg3)(0xe, 1, (&DAT_0059f045), now);
            madstrm_present_due_frame(movie, now);
            timer_dispatch(0);
            now = madstrm_get_elapsed_time(movie);
        }
        stream_destroy(MVP(movie, 0x20, void *));
        mem_free(MVP(movie, 0x2c, void *));
        madstrm_free_frame_buffers(movie);
    }
}

/* close every playing movie */
/* 0x52ad90 */
void madstrm_close_all_movies(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (MV(SLOT(i), 0, int) != 0)
            madstrm_close_movie(SLOT(i));
    }
}
