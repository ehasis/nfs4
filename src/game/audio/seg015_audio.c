/* seg015: audio device/mixer, music streaming, SFX banks and CD audio (audio_*). */
#include "nfs4.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Win32 imports, called through the game's import table (slots in .idata) ---- */
typedef unsigned int (__stdcall *mci_fn)(const char *, char *, unsigned int, void *);   /* mciSendStringA */
typedef unsigned int (__stdcall *tick_fn)(void);                                         /* GetTickCount */
typedef unsigned int (__stdcall *mixnum_fn)(void);                                       /* mixerGetNumDevs */
typedef unsigned int (__stdcall *mixop_fn)(unsigned int, void *, unsigned int);          /* mixerGet*A / mixerSet* */
typedef void *(__stdcall *galloc_fn)(unsigned int, unsigned int);                        /* GlobalAlloc */
typedef void *(__stdcall *gfree_fn)(void *);                                             /* GlobalFree */

/* the sound library creates the music stream and returns its handle in EAX (names.tsv says void) */
typedef int (*sndplay_create_fn)(int *, int, int, int *, int);

/* ---- globals ---- */
#define g_sfx_bank_id(i)      (*(int *)((char *)&g_racesnd_bank_table + (i) * 12))
#define g_sfx_bank_ptr(i)     (*(void * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005cf0a0) + (i) * 12))

/* names.tsv has no prototype for sndplay_stop (convention keep): EAX = player id */
#define SNDPLAY_STOP(id)      ((int (*)(int))(uintptr_t)sndplay_stop)(id)
/* spec R03 T11 (D5): no CD audio in the SDL build. Every MCI command fails as with no CD device
   (MCIERR_INVALID_DEVICE_NAME) and a status reads as empty: no disc, no tracks, never ready. */
static unsigned int cd_mci_none(const char *cmd, char *buf, unsigned int n)
{
    (void)cmd;
    if (buf != NULL && n != 0)
        buf[0] = 0;
    return 263;
}
#define MCI(cmd, buf, n)      cd_mci_none((cmd), (buf), (n))

/* clear audio mode 2 when the driver has no 0x20000 capability */
/* 0x41f3a0 */
void audio_query_flag_0x20000_wrapper(void)
{
    if (g_audio_out_mode == 2) {
        if (audio_query_flag_0x20000() == 0)
            g_audio_out_mode = 0;
    }
}

/* driver capability bit 0x20000 */
/* 0x41f3c0 */
int audio_query_flag_0x20000(void)
{
    unsigned int caps = snd_open_driver_get_caps();
    return (caps & 0x20000) != 0 ? 1 : 0;
}

/* sound quality byte from the quality setting (capped at 4, halved on slow CPUs) */
/* 0x41f3f0 */
void audio_apply_quality_setting(void)
{
    int q = 4;

    cpu_detect_features();
    q = g_audio_quality;
    if (q > 4)
        q = 4;
    if (g_render_flags & 1)
        q = (unsigned int)q >> 1;
    if (q == 4)
        snd_set_quality_byte(0x20);
    else if (q > 1)
        snd_set_quality_byte(0x20);
    else
        snd_set_quality_byte(0x18);
}

/* music volume: CD mixer in CD mode, else the stream level (fade != 0 fades) */
/* 0x41f4c0 */
void audio_set_music_volume(int fade, int volume)
{
    int level = volume * 100 >> 7;

    if (level > 0x7f)
        level = 0x7f;
    if (g_cd_mode == 1) {
        audio_set_cd_mixer_volume(volume);
        return;
    }
    if (fade != 0) {
        snd_fade_stream(g_audio_stream, fade, level);
        return;
    }
    snd_set_stream_level(g_audio_stream, level);
}

/* find the CD-audio mixer control on every mixer device and set (set != 0) or read its volume.
   Faithful to the original: it also writes the control back after a read, and leaks the GlobalAlloc. */
static unsigned int cd_mixer_op(int set, int volume)
{
    (void)set; (void)volume;                    /* spec R03 T11 (D5): no CD audio mixer line */
    return 0;
}

/* set the volume (0..127) of the CD audio mixer line */
/* 0x41f540 */
void audio_set_cd_mixer_volume(int volume)
{
    cd_mixer_op(1, volume);
}

/* read the volume (0..127) of the CD audio mixer line */
/* 0x41f730 */
unsigned int audio_get_cd_mixer_volume(void)
{
    return cd_mixer_op(0, 0);
}

/* pick the sound driver caps mask from the output options and start the sound system */
/* 0x41f900 */
void audio_init_system(void)
{
    int i, opt_a, mode, opt_b, rc = 0;
    unsigned int caps, want;

    if (g_audio_out_mode == 1)
        g_audio_flag_c04 = 0;
    else if (g_audio_out_mode == 0)
        g_audio_flag_c04 = 1;
    audio_apply_quality_setting();
    g_audio_cd_door_open = 0;
    for (i = 0; i < 0x1d; i++)
        g_sfx_bank_id(i) = -1;
    opt_a = g_audio_opt_a;
    mode = g_audio_out_mode;
    opt_b = g_audio_opt_b;
    if (mode == 2) {
        g_audio_3d_flag = 1;
        mode = 0;
    } else
        g_audio_3d_flag = 0;
    if (ae_enabled != 0 || g_audio_ok_b != 0) {
        caps = snd_open_driver_get_caps();
        if (opt_a == 0 && mode == 0) {
            want = (caps & 0x808) == 0x808 ? (g_audio_3d_flag != 0 ? 0x20808 : 0x808) : 0xffffffff;
            rc = snd_init(want, -1);
        } else if (opt_a == 0 && mode == 1) {
            want = (caps & 0x804) == 0x804 ? (g_audio_3d_flag != 0 ? 0x20804 : 0x804) : 0xffffffff;
            rc = snd_init(want, -1);
        } else if (opt_a == 1 && mode == 0) {
            want = (caps & 0x802) == 0x802 ? (g_audio_3d_flag != 0 ? 0x20802 : 0x802) : 0xffffffff;
            rc = snd_init(want, -1);
        } else if (opt_a == 1 && mode == 1) {
            want = (caps & 0x801) == 0x801 ? (g_audio_3d_flag != 0 ? 0x20801 : 0x801) : 0xffffffff;
            rc = snd_init(want, -1);
        }
        if (rc < 0) {
            g_audio_ok_b = 0;
            ae_enabled = 0;
        } else {
            snd_set_word_9e6d72(opt_b != 0 ? 0 : -50);
            racesnd_init_music_layers();
        }
    }
}

/* like audio_init_system for a given mode (2 = 3D), without resetting the banks */
/* 0x41fb30 */
void audio_set_output_mode(int mode)
{
    int opt_a, rc = 0;
    unsigned int caps, want;

    if (g_audio_out_mode == 1)
        g_audio_flag_c04 = 0;
    else if (g_audio_out_mode == 0)
        g_audio_flag_c04 = 1;
    opt_a = g_audio_opt_a;
    if (mode == 2) {
        g_audio_3d_flag = 1;
        mode = 0;
    } else
        g_audio_3d_flag = 0;
    if (ae_enabled != 0 || g_audio_ok_b != 0) {
        caps = snd_open_driver_get_caps();
        if (opt_a == 0 && mode == 0) {
            want = (caps & 0x808) == 0x808 ? (g_audio_3d_flag != 0 ? 0x20808 : 0x808) : 0xffffffff;
            rc = snd_init(want, -1);
        } else if (opt_a == 0 && mode == 1) {
            want = (caps & 0x804) == 0x804 ? (g_audio_3d_flag != 0 ? 0x20804 : 0x804) : 0xffffffff;
            rc = snd_init(want, -1);
        } else if (opt_a == 1 && mode == 0) {
            want = (caps & 0x802) == 0x802 ? (g_audio_3d_flag != 0 ? 0x20802 : 0x802) : 0xffffffff;
            rc = snd_init(want, -1);
        } else if (opt_a == 1 && mode == 1) {
            want = (caps & 0x801) == 0x801 ? (g_audio_3d_flag != 0 ? 0x20801 : 0x801) : 0xffffffff;
            rc = snd_init(want, -1);
        }
        if (rc < 0) {
            g_audio_ok_b = 0;
            ae_enabled = 0;
        } else {
            racesnd_init_music_layers();
            snd_open_driver_get_caps();
        }
    }
}

/* close the CD and shut the sound library down */
/* 0x41fd10 */
void audio_shutdown(void)
{
    if (g_audio_cd_open != 0)
        audio_close_cd();
    if (ae_enabled != 0 || g_audio_ok_b != 0)
        snd_shutdown();
}

/* allocate the music stream buffer and create the stream player */
/* 0x41fd40 */
void audio_create_stream(void)
{
    unsigned int params[5];
    int size;

    if (g_islan == 0 && g_audio_ok_b != 0) {
        snd_init_play_params(params);
        size = snd_calc_stream_buffer_size(1, 300);
        size += 0x32000;
        g_audio_stream_buf = mem_alloc((&DAT_00592028), size, 0);
        g_audio_stream = ((sndplay_create_fn)(uintptr_t)sndplay_create_simple)((int *)params, 0x14, 300, (int *)g_audio_stream_buf, size);
        if (g_audio_stream < 0) {
            mem_free(g_audio_stream_buf);
            g_audio_stream_buf = NULL;
        }
    }
}

/* returns its argument */
/* 0x41fdd0 */
int audio_create_stream_wrapper(int a)
{
    audio_create_stream();
    return a;
}

/* 0x41fdf0 */
void audio_noop_a(void)
{
}

/* 0x41fe00 */
void audio_noop_b(void)
{
}

/* switch the music to the track of a game state (0x10 show, 0x20 menu, 0x40 credits, 0x80 garage) */
/* 0x41fe10 */
void audio_select_music_by_state(unsigned int state)
{
    int menu_state = g_audio_menu_state;

    if (g_cd_mode != 1 && state != 0 && menu_state <= 0 && state != g_audio_cur_state) {
        if (state < 0x20) {
            if (state == 0x10 && menu_state != 5) {
                audio_stop_music_wait_b();
                audio_start_music(0x5d, g_music_vol, 1);
            }
        } else if (state == 0x20) {
            audio_stop_music_wait_b();
            audio_start_music(0x62, g_music_vol, 1);
        } else if (state == 0x40) {
            if (menu_state != 7) {
                audio_stop_music_wait_b();
                audio_start_music(0x5c, g_music_vol, 1);
            }
        } else if (state == 0x80) {
            if (menu_state != 6) {
                audio_stop_music_wait_b();
                audio_start_music(0x5e, g_music_vol, 1);
            }
        }
        g_audio_cur_state = state;
    }
}

/* poll the menu music: CD polling, or restart the stream when it has run out */
/* 0x41ff30 */
void audio_poll_music_a(void)
{
    if (g_audio_music_src != 0) {
        if (g_audio_music_src == 3) {
            audio_poll_cd();
        } else if (g_audio_ok_b != 0) {
            sndplay_get_info(g_audio_stream, &g_audio_stream_info);
            if ((int)g_audio_stream_info < 2) {
                sndplay_queue_file(g_audio_stream, 0, (unsigned int *)(&g_audio_stream_name), 0);
                audio_set_music_volume(0, g_music_vol);
            }
        }
    }
}

/* poll the race music: when the stream ends queue the next gameN.asf */
/* 0x41ffa0 */
void audio_poll_music_next_game_track(void)
{
    int n, vol;

    if (g_audio_music_src != 0) {
        if (g_audio_music_src == 3) {
            audio_poll_cd();
        } else {
            if (g_audio_ok_b == 0)
                return;
            sndplay_get_info(g_audio_stream, &g_audio_stream_info);
            if ((int)g_audio_stream_info < 1) {
                if (g_audio_music_vol_b == 0)
                    return;
                n = g_audio_game_track;
                if (n == 0) {
                    n = (rand_step() & 0xf) + 1;
                    sprintf((&g_audio_stream_name), (&DAT_00592029), main_get_dir_string(5), n);
                } else
                    sprintf((&g_audio_stream_name), (&DAT_00592036), main_get_dir_string(5), n);
                sndplay_queue_file(g_audio_stream, 0, (unsigned int *)(&g_audio_stream_name), 0);
                vol = g_alt_flag_f1 != 0 ? g_audio_music_vol_b : 0;
                audio_set_music_volume(0, vol);
            }
        }
    }
}

/* start a music track: CD track in CD mode, else build the .asf path and queue it on the stream */
/* 0x4200a0 */
void audio_start_music(int track, int volume, int menu_flag)
{
    int n;

    if (g_cd_mode == 1) {
        n = menu_flag != 0 ? g_audio_cd_track_menu : g_audio_cd_track_game;
        if (n == 0)
            g_audio_cd_cur_track = -2;
        else if (n == 1)
            g_audio_cd_cur_track = -1;
        else
            g_audio_cd_cur_track = n - 1;
        audio_set_cd_mixer_volume(volume);
        audio_play_cd_track(g_audio_cd_cur_track);
        return;
    }
    if (g_audio_cd_open != 0)
        audio_close_cd();
    if (g_audio_ok_b == 0)
        return;
    if (menu_flag != 0) {
        n = g_audio_menu_state;
        if (n == 0) {
            if (track == 0x5d) {
                sprintf((&g_audio_stream_name), "%sshow.asf", main_get_dir_string(5));
                g_audio_cur_state = 0x10;
                g_audio_music_src = 1;
            } else if (track == 0x5c) {
                sprintf((&g_audio_stream_name), "%scredits.asf", main_get_dir_string(5));
                g_audio_cur_state = 0x40;
                g_audio_music_src = 1;
            } else if (track == 0x5e) {
                sprintf((&g_audio_stream_name), "%sgarage1.asf", main_get_dir_string(5));
                g_audio_cur_state = 0x80;
                g_audio_music_src = 1;
            } else {
                n = (rand_step() & 3) + 1;
                sprintf((&g_audio_stream_name), "%smenu%d.asf", main_get_dir_string(5), n);
                g_audio_cur_state = 0x20;
                g_audio_music_src = 1;
            }
        } else {
            switch (n) {
            case 1: sprintf((&g_audio_stream_name), "%smenu1.asf", main_get_dir_string(5)); break;
            case 2: sprintf((&g_audio_stream_name), "%smenu2.asf", main_get_dir_string(5)); break;
            case 3: sprintf((&g_audio_stream_name), "%smenu3.asf", main_get_dir_string(5)); break;
            case 4: sprintf((&g_audio_stream_name), "%smenu4.asf", main_get_dir_string(5)); break;
            case 5: sprintf((&g_audio_stream_name), "%sshow.asf", main_get_dir_string(5)); break;
            case 6: sprintf((&g_audio_stream_name), "%sgarage1.asf", main_get_dir_string(5)); break;
            case 7: sprintf((&g_audio_stream_name), "%scredits.asf", main_get_dir_string(5)); break;
            default: break;
            }
            g_audio_cur_state = 0x20;
            g_audio_music_src = 1;
        }
    } else {
        n = g_audio_game_track;
        if (n == 0) {
            n = (rand_step() & 0xf) + 1;
            sprintf((&g_audio_stream_name), "%sgame%d.asf", main_get_dir_string(5), n);
        } else
            sprintf((&g_audio_stream_name), "%sgame%d.asf", main_get_dir_string(5), n);
        g_audio_music_src = 2;
    }
    snd_set_master_volume(0);
    sndplay_queue_file(g_audio_stream, 0, (unsigned int *)(&g_audio_stream_name), 0);
    audio_set_music_volume(1, 0);
    snd_set_master_volume(0x7f);
    audio_set_music_volume(100, volume);
}

/* stop the music (CD: only when the track changed), fade the stream out and recreate it */
/* 0x420470 */
void audio_stop_music_wait_a(void)
{
    if (g_audio_music_src == 3) {
        if (g_audio_cd_track_menu != g_audio_cd_track_game)
            audio_stop_cd();
    } else {
        if (g_audio_cd_open != 0)
            audio_close_cd();
        snd_fade_stream(g_audio_stream, 1000, 0);
        while (sndplay_get_voice_pan(g_audio_stream) > 0) {
            timer_dispatch(0);
            HL_IDLE();                   /* headless: the fade moves with the virtual clock */
        }
        SNDPLAY_STOP(g_audio_stream);
        audio_free_stream_buffer();
        audio_create_stream();
        g_audio_music_src = 0;
    }
}

/* stop the music and wait for the fade (same as _c) */
/* 0x420500 */
void audio_stop_music_wait_b(void)
{
    if (g_audio_music_src == 3) {
        audio_stop_cd();
        return;
    }
    if (g_audio_cd_open != 0)
        audio_close_cd();
    g_audio_music_src = 0;
    snd_fade_stream(g_audio_stream, 1000, 0);
    while (sndplay_get_voice_pan(g_audio_stream) > 0) {
        timer_dispatch(0);
        HL_IDLE();                   /* headless: the fade moves with the virtual clock */
    }
    SNDPLAY_STOP(g_audio_stream);
    audio_free_stream_buffer();
    audio_create_stream();
}

/* separate copy of audio_stop_music_wait_b */
/* 0x420570 */
void audio_stop_music_wait_c(void)
{
    if (g_audio_music_src == 3) {
        audio_stop_cd();
        return;
    }
    if (g_audio_cd_open != 0)
        audio_close_cd();
    g_audio_music_src = 0;
    snd_fade_stream(g_audio_stream, 1000, 0);
    while (sndplay_get_voice_pan(g_audio_stream) > 0) {
        timer_dispatch(0);
        HL_IDLE();                   /* headless: the fade moves with the virtual clock */
    }
    SNDPLAY_STOP(g_audio_stream);
    audio_free_stream_buffer();
    audio_create_stream();
}

/* destroy the music stream and free its buffer */
/* 0x4205e0 */
void audio_free_stream_buffer(void)
{
    if (g_islan == 0) {
        if (g_audio_cd_open != 0)
            audio_close_cd();
        if (g_audio_ok_b != 0 && g_audio_stream_buf != NULL) {
            sndplay_destroy(g_audio_stream);
            mem_free(g_audio_stream_buf);
            g_audio_stream_buf = NULL;
        }
    }
}

/* free all 29 SFX banks */
/* 0x420630 */
void audio_free_sfx_banks(void)
{
    int i;

    for (i = 0; i < 0x1d; i++) {
        if (g_sfx_bank_ptr(i) != NULL) {
            g_sfx_bank_id(i) = -1;
            mem_free(g_sfx_bank_ptr(i));
            g_sfx_bank_ptr(i) = NULL;
        }
    }
}

/* unload and free SFX bank 0 */
/* 0x4206b0 */
void audio_free_sfx_bank0(void)
{
    snd_unload_bank_wrap(-1);
    if (g_sfx_bank_ptr(0) != NULL) {
        g_sfx_bank_id(0) = -1;
        mem_free(g_sfx_bank_ptr(0));
        g_sfx_bank_ptr(0) = NULL;
    }
}

/* load a sound bank file (path + extension) into slot */
/* 0x4206f0 */
void audio_load_sfx_bank(char *path, int slot, unsigned int flags)
{
    char buf[260];
    short *data, *mem;
    int handle, rc, size;

    if (ae_enabled != 0) {
        strcpy(buf, path);
        strcat(buf, (&DAT_005920e8));
        if (file_exists(buf) == 0) {
            g_sfx_bank_id(slot) = -1;
            g_sfx_bank_ptr(slot) = NULL;
        } else {
            data = file_load_alloc(buf, flags);
            rc = sndbank_open(&handle, data);
            mem = data;
            if (rc == 7) {
                size = sndbank_get_size(handle);
                mem = mem_alloc((&DAT_005920ed), size, flags);
                sndbank_relocate_to(mem, handle);
                mem_free(data);
            }
            g_sfx_bank_id(slot) = handle;
            g_sfx_bank_ptr(slot) = mem;
        }
    }
}

/* poll "status cdaudio ready" until "true" (at most 501 tries) */
/* 0x420840 */
void audio_wait_cd_ready(void)
{
    char buf[128];
    int done = 0, tries = 0;

    if (g_audio_cd_nodrive == 0) {
        while (done == 0) {
            MCI("status cdaudio ready", buf, 0x80);
            if (strcmp((&DAT_00592103), buf) == 0)
                done = 1;
            tries++;
            if (tries > 500)
                done = 1;
        }
    }
}

/* number of CD tracks (also kept in a global); returns it in EAX */
/* 0x4208c0 */
int audio_query_cd_track_count(void)
{
    char buf[128];

    MCI("status cdaudio number of tracks", buf, 0x80);
    g_audio_cd_ntracks = atoi(buf);
    return g_audio_cd_ntracks;
}

/* random CD track without repeats until all have been played (shuffle table) */
/* 0x420900 */
int audio_pick_random_cd_track(void)
{
    int n, i, pick, v;

    n = audio_query_cd_track_count();
    if (g_audio_rnd_left == 0 || n != g_audio_rnd_ntracks) {
        g_audio_rnd_ntracks = n;
        g_audio_rnd_left = n;
        for (i = 0; n > i; i++)
            (&g_audio_rnd_tab)[i] = i + 1;
    }
    pick = rand_step() % (unsigned int)g_audio_rnd_left;
    v = (&g_audio_rnd_tab)[pick];
    for (i = pick; i < g_audio_rnd_left - 1; i++)
        (&g_audio_rnd_tab)[i] = (&g_audio_rnd_tab)[i + 1];
    g_audio_rnd_left--;
    (&g_audio_rnd_tab)[g_audio_rnd_left] = v;
    return v;
}

/* play a CD track (-2 resume the saved one, -1 random) through mci */
/* 0x4209d0 */
void audio_play_cd_track(int track)
{
    char cmd[256];
    int ntracks, t;

    if (g_cd_mode == 1) {
        if (g_audio_cd_open == 0)
            audio_open_cd();
        if (g_audio_music_src != 3) {
            g_audio_music_src = audio_cd_has_tracks();
            if (g_audio_music_src == 0) {
                audio_open_cd_door_menu(0);
            } else {
                g_audio_music_src = 3;
                ntracks = audio_query_cd_track_count();
                if (ntracks == 0)
                    return;
                (void)MCI("set cdaudio time format tmsf", NULL, 0);
                if (track == -2) {
                    if (g_audio_cd_track_menu != g_audio_cd_track_game || ntracks < g_audio_cd_last_track)
                        g_audio_cd_last_track = 1;
                    sprintf(cmd, "play cdaudio from %d", g_audio_cd_last_track);
                } else if (track == -1) {
                    t = audio_pick_random_cd_track();
                    if (t == ntracks)
                        sprintf(cmd, "play cdaudio from %d", t);
                    else
                        sprintf(cmd, "play cdaudio from %d to %d", t, t + 1);
                } else if (ntracks < track) {
                    track = 1;
                    sprintf(cmd, "play cdaudio from %d", track);
                } else if (track == ntracks) {
                    sprintf(cmd, "play cdaudio from %d", track);
                } else {
                    sprintf(cmd, "play cdaudio from %d to %d", track, track + 1);
                }
                (void)MCI(cmd, NULL, 0);
            }
        }
    }
}

/* stop the CD; remember the current track when no fixed track is configured */
/* 0x420b90 */
void audio_stop_cd(void)
{
    char buf[128];

    g_audio_music_src = 0;
    if (g_audio_cd_track_menu == 0 && g_audio_cd_track_game == 0) {
        MCI("status cdaudio current track", buf, 0x80);
        g_audio_cd_last_track = atoi(buf);
    }
    MCI("stop cdaudio", NULL, 0);
}

/* 0x420c10 */
void audio_noop_c(void)
{
}

/* 0x420c20 */
void audio_noop_d(void)
{
}

/* every 128 ticks (64 per second): check the CD is ready (else show the insert-CD menu), restart when stopped */
/* 0x420c30 */
void audio_poll_cd(void)
{
    char buf[128];
    int now, rc;

    now = (int)((TICKS_IAT() << 6) / 1000);
    if (g_audio_cd_door_open == 0) {
        if (g_fe_alt_render_mode != 0) {
            if (g_audio_cd_tick_cnt != 0) {
                g_audio_cd_tick_cnt = (g_audio_cd_tick_cnt + 1) % 0x80;
                return;
            }
            g_audio_cd_tick_cnt = 1;
        } else {
            if (g_audio_cd_poll_last + 0x80 > now)
                return;
            g_audio_cd_poll_last = now;
        }
        MCI("status cdaudio ready", buf, 0x80);
        rc = strcmp((&DAT_0059220e), buf);
        if (rc == 0) {
            if (g_fe_alt_render_mode == 0)
                g_audio_cd_flag6c = 0;
        } else {
            if (g_audio_cd_flag68 == 0 && g_fe_alt_render_mode != 0) {
                g_audio_cd_flag68 = 1;
                return;
            }
            if (g_fe_alt_render_mode == 0 && g_audio_cd_flag6c == 0) {
                g_audio_cd_flag6c = 1;
                audio_show_insert_cd_menu();
                return;
            }
        }
        (void)MCI("status cdaudio mode", buf, 0x80);
        if (strcmp(buf, "stopped") == 0) {
            g_audio_music_src = 0;
            g_audio_cd_last_track = 1;
            audio_play_cd_track(g_audio_cd_cur_track);
        }
    }
}

/* 0x420dc0 */
int audio_return_one_a(void)
{
    return 1;
}

/* wait for the drive, then: more than one track on the disc? */
/* 0x420e40 */
int audio_cd_has_tracks(void)
{
    char buf[132];
    int n;

    audio_wait_cd_ready();
    MCI("status cdaudio number of tracks", buf, 0x80);
    n = atoi(buf);
    return n > 1 ? 1 : 0;
}

/* result handler of the insert-CD menu (button 0 = use CD, 1 = use game music) */
/* 0x420e90 */
int audio_cd_menu_callback_a(unsigned int result, unsigned char *out)
{
    int volume, btn, ret = 0;

    volume = g_fe_alt_render_mode != 0 ? g_audio_music_vol_b : g_music_vol;
    if (result == 0 || (result != 1 && result != 3))
        return ret;
    if (result == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            g_cd_mode = 1;
            g_audio_cd_pref = 1;
            (&g_audio_menu_str)[0] = text_get(0xab);
            (&g_audio_menu_str)[1] = (&DAT_00592255);
            if (g_fe_alt_render_mode == 0)
                menu_redraw_frame();
            else
                rframe_draw_frame(1);
            audio_close_cd_door();
            if (audio_cd_has_tracks() != 0) {
                audio_start_music(0x62, volume, g_fe_alt_render_mode == 0 ? 1 : 0);
                if (out != NULL)
                    *out = 1;
            } else {
                audio_open_cd_door_menu(2);
                if (out != NULL)
                    *out = 0;
            }
        } else if (btn == 1) {
            g_cd_mode = 0;
            g_audio_cd_pref = 0;
            (&g_audio_menu_str)[0] = text_get(0xab);
            (&g_audio_menu_str)[1] = (&DAT_00592256);
            if (g_fe_alt_render_mode == 0)
                menu_redraw_frame();
            else
                rframe_draw_frame(1);
            audio_close_cd_door();
            if (audio_return_one_a() != 0) {
                audio_close_cd();
                audio_start_music(0x62, volume, g_fe_alt_render_mode == 0 ? 1 : 0);
                if (out != NULL)
                    *out = 1;
            } else {
                audio_open_cd_door_menu(1);
                if (out != NULL)
                    *out = 0;
            }
        } else if (out != NULL)
            *out = 0;
        return 2;
    }
    g_cd_mode = 0;
    g_audio_cd_pref = 0;
    (&g_audio_menu_str)[0] = text_get(0xab);
    (&g_audio_menu_str)[1] = (&DAT_00592257);
    if (g_fe_alt_render_mode == 0)
        menu_redraw_frame();
    else
        rframe_draw_frame(1);
    audio_close_cd_door();
    if (audio_return_one_a() != 0) {
        audio_close_cd();
        audio_start_music(0x62, volume, g_fe_alt_render_mode == 0 ? 1 : 0);
        if (out != NULL)
            *out = 1;
    } else {
        audio_open_cd_door_menu(1);
        if (out != NULL)
            *out = 0;
    }
    return 2;
}

/* result handler of the door-open menu (button 0 = game music, 1 = CD) */
/* 0x421130 */
int audio_cd_menu_callback_b(unsigned int result, unsigned char *out)
{
    int volume, btn, ret = 0;

    volume = g_fe_alt_render_mode != 0 ? g_audio_music_vol_b : g_music_vol;
    if (result == 0 || (result != 1 && result != 3))
        return ret;
    if (result == 1) {
        btn = ui_get_selected_button();
        if (btn == 0) {
            g_audio_cd_pref = btn;
            g_cd_mode = btn;
            (&g_audio_menu_str)[0] = text_get(0xab);
            (&g_audio_menu_str)[1] = (&DAT_00592258);
            if (g_fe_alt_render_mode == 0)
                menu_redraw_frame();
            else
                rframe_draw_frame(1);
            audio_close_cd_door();
            if (audio_return_one_a() != 0) {
                audio_close_cd();
                audio_start_music(0x62, volume, g_fe_alt_render_mode == 0 ? 1 : 0);
                if (out != NULL)
                    *out = 1;
            } else {
                audio_open_cd_door_menu(3);
                if (out != NULL)
                    *out = 0;
            }
        } else if (btn == 1) {
            g_audio_cd_pref = btn;
            g_cd_mode = btn;
            (&g_audio_menu_str)[0] = text_get(0xab);
            (&g_audio_menu_str)[1] = (&DAT_00592259);
            if (g_fe_alt_render_mode == 0)
                menu_redraw_frame();
            else
                rframe_draw_frame(1);
            audio_close_cd_door();
            if (audio_cd_has_tracks() != 0) {
                audio_start_music(0x62, volume, g_fe_alt_render_mode == 0 ? 1 : 0);
                if (out != NULL)
                    *out = 1;
            } else {
                audio_open_cd_door_menu(0);
                if (out != NULL)
                    *out = 0;
            }
        } else if (out != NULL)
            *out = 0;
        return 2;
    }
    g_cd_mode = 1;
    g_audio_cd_pref = 1;
    (&g_audio_menu_str)[0] = text_get(0xab);
    (&g_audio_menu_str)[1] = (&DAT_0059225a);
    if (g_fe_alt_render_mode == 0)
        menu_redraw_frame();
    else
        rframe_draw_frame(1);
    audio_close_cd_door();
    if (audio_cd_has_tracks() != 0) {
        audio_start_music(0x62, volume, g_fe_alt_render_mode == 0 ? 1 : 0);
        if (out != NULL)
            *out = 1;
    } else {
        audio_open_cd_door_menu(0);
        if (out != NULL)
            *out = 0;
    }
    return 2;
}

/* "insert the CD" menu */
/* 0x4213c0 */
void audio_show_insert_cd_menu(void)
{
    if (g_audio_cd_open == 0)
        audio_open_cd();
    g_audio_cd_door_open = 1;
    (&g_audio_menu_str)[0] = text_get(0xe0);
    (&g_audio_menu_str)[1] = (&DAT_0059225b);
    (&g_audio_menu_str)[2] = text_get(0x2a1);
    (&g_audio_menu_str)[3] = text_get(0x2a0);
    ui_show_menu(2, &g_audio_menu_str, 2, &(&g_audio_menu_str)[2], 0, 0, 0, audio_cd_menu_callback_a);
}

/* show a message, open the CD door, then the door-open menu */
/* 0x421440 */
void audio_eject_cd_and_prompt(void)
{
    char *msg;
    int i;

    if (g_audio_cd_open == 0)
        audio_open_cd();
    g_audio_cd_door_open = 1;
    msg = text_get(0xab);
    ui_show_message(1, &msg, 1000, 1, 0);
    if (g_fe_alt_render_mode == 0) {
        for (i = 0; i < 0xf; i++)
            menu_redraw_frame();
    } else {
        for (i = 0; i < 0xf; i++)
            rframe_draw_frame(1);
    }
    (void)MCI("set cdaudio door open", NULL, 0);
    ui_message_reset_timer();
    (&g_audio_menu_str)[0] = text_get(0xde);
    (&g_audio_menu_str)[1] = text_get(0xdf);
    (&g_audio_menu_str)[2] = text_get(0x32e);
    (&g_audio_menu_str)[3] = text_get(0x2fd);
    ui_show_menu(2, &g_audio_menu_str, 2, &(&g_audio_menu_str)[2], 0, 0, 0, audio_cd_menu_callback_b);
}

/* open the CD door and show the menu for case a (0 insert CD, 3/2 messages only, else door menu) */
/* 0x421550 */
void audio_open_cd_door_menu(int a)
{
    void *cb;

    if (g_audio_cd_open == 0)
        audio_open_cd();
    g_audio_cd_door_open = 1;
    (void)MCI("set cdaudio door open", NULL, 0);
    if (a == 3) {
        (&g_audio_menu_str)[0] = text_get(0xe1);
        (&g_audio_menu_str)[1] = text_get(0xe0);
    } else {
        if (a == 2) {
            (&g_audio_menu_str)[0] = text_get(0xe2);
            (&g_audio_menu_str)[1] = text_get(0xe0);
            return;
        }
        if (a == 0) {
            (&g_audio_menu_str)[0] = text_get(0xe0);
            (&g_audio_menu_str)[1] = (&DAT_00592288);
            (&g_audio_menu_str)[2] = text_get(0x2a1);
            (&g_audio_menu_str)[3] = text_get(0x2a0);
            cb = (void *)audio_cd_menu_callback_a;
        } else {
            (&g_audio_menu_str)[0] = text_get(0xe0);
            (&g_audio_menu_str)[1] = (&DAT_00592289);
            (&g_audio_menu_str)[2] = text_get(0x2a0);
            (&g_audio_menu_str)[3] = text_get(0x2a1);
            cb = (void *)audio_cd_menu_callback_b;
        }
        ui_show_menu(2, &g_audio_menu_str, 2, &(&g_audio_menu_str)[2], 0, 0, 0, cb);
    }
}

/* close the CD door */
/* 0x4216a0 */
void audio_close_cd_door(void)
{
    if (g_audio_cd_open == 0)
        audio_open_cd();
    g_audio_cd_door_open = 0;
    (void)MCI("set cdaudio door closed", NULL, 0);
}

/* open the cdaudio device */
/* 0x4216e0 */
void audio_open_cd(void)
{
    if (MCI("open cdaudio", NULL, 0) == 0)
        g_audio_cd_open = 1;
}

/* close the cdaudio device */
/* 0x421720 */
void audio_close_cd(void)
{
    if (MCI("close cdaudio", NULL, 0) == 0)
        g_audio_cd_open = 0;
}

/* returns its first argument (second is read and ignored) */
/* 0x421750 */
int audio_identity_a(int a, int b)
{
    (void)b;
    return a;
}

/* 0x421780 */
void audio_noop_e(void)
{
}

/* 0x421790 */
int audio_return_one_b(void)
{
    return 1;
}

/* returns its argument */
/* 0x4217a0 */
int audio_identity_b(int a)
{
    return a;
}
