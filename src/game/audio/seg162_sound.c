/* seg162: sound queue / speech / impact+distance sound helpers (sound_*). */
#include "nfs4.h"

/* the object that owns a distance-sound channel (a car): a pointer in the first int of each 8-byte pair of
   g_snd_dist_id (slots.tsv) */
#define DIST_ID(ch) (*(void **)PSLOT_DATA((char *)NFS4_BLK(g_snd_dist_id) + (ch) * 8))
#include <stdio.h>
#include <string.h>

/* per-channel (2) sound state, all in .bss */

#define IMPACT_MAX_DIST 0x15f9

/* reset all per-channel sound state; returns 1 (loop counter left in EAX) */
/* 0x525100 */
int sound_reset_state(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        (&g_snd_active)[i] = 0;
        (&g_snd_dist_on)[i * 2] = 0;
        (&g_snd_qcount)[i] = 0;
        (&g_snd_impact_flag)[i] = 0;
    }
    DAT_0087ee68 = 0;
    DAT_0087ee80 = 0;
    DAT_0087f340 = 0;
    DAT_0087f338 = 0;
    DAT_005bf2b4 = 100000;
    DAT_0087ee7c = 0;
    return i - 1;
}

/* stop the auxiliary (siren-like) sound if it is running */
/* 0x525180 */
void sound_stop_aux_sound(void)
{
    if (DAT_0087ee68 != 0) {
        snd_stop_voice(DAT_0087ee64);
        DAT_0087ee68 = 0;
    }
}

/* 0x5251b0 */
void sound_clear_mute_flag(void)
{
    DAT_0087ee80 = 0;
}

/* stop the channel 0 sounds, optionally muting race sounds afterwards */
/* 0x5251c0 */
void sound_stop_channel_sounds(int mute)
{
    (&g_snd_qcount)[0] = 0;
    (&g_snd_active)[0] = 0;
    snd_stop_voice((&g_snd_handle)[0]);
    if (DAT_0087ee68 != 0) {
        snd_stop_voice(DAT_0087ee64);
        DAT_0087ee68 = 0;
    }
    if (mute != 0)
        DAT_0087ee80 = 1;
}

/* entry = {sample, volume, pitch, pan, bank, channel, type, unused}: play it now or queue it */
/* 0x525210 */
void sound_play_queued_sound(unsigned int *entry)
{
    int ch;
    int h;
    unsigned int vol;
    unsigned int *q;
    int n;

    ch = (int)entry[5];
    if (ch > 1)
        ch = 0;
    if (DAT_0087ee80 != 0 && (entry[6] == 5 || entry[6] == 6))
        return;
    if ((&g_snd_active)[ch] == 0) {
        if (DAT_0087ee7c != 0)
            return;
        if ((&g_snd_dist_on)[0] != 0 && entry[6] == 5)
            vol = 0;
        else
            vol = entry[1];
        h = racesnd_play_sfx_alt_volume(entry[4], entry[0], (unsigned short)entry[3], vol, (unsigned char)entry[2]);
        (&g_snd_handle)[ch] = h;
        if (entry[6] == 6 && DAT_0087ee68 == 0) {
            DAT_0087ee64 = racesnd_play_sfx_alt_volume(g_siren_bank, 0x51, (unsigned short)entry[3], 0x4b, 0x40);
            DAT_0087ee68 = 1;
        } else if (entry[6] != 6 && DAT_0087ee68 != 0) {
            snd_stop_voice(DAT_0087ee64);
            DAT_0087ee68 = 0;
        }
        if (entry[6] == 5) {
            if (rand_step() % 100 < 0x1e) {
                unsigned int pan = entry[3];
                racesnd_play_sfx_alt_volume(g_siren_bank, (rand_step() & 3) + 0x39, (unsigned short)pan, 0x7f, 0x40);
            }
        }
        (&g_snd_active)[ch] = 1;
        if (entry[6] == 5 || entry[6] == 6)
            DAT_005bf2b4 = g_frame_tick;
        if (entry[6] == 4 || entry[6] == 3)
            (&g_snd_type)[ch] = (int)entry[6];
    } else if ((&g_snd_qcount)[ch] < 0x12) {
        n = (&g_snd_qcount)[ch];
        (&g_snd_qcount)[ch]++;
        /* the queue is picked by entry[5]==0, not by the clamped channel (original quirk) */
        q = (entry[5] == 0) ? (&g_snd_queue0) : (&g_snd_queue1);
        q += n * 8;
        q[0] = entry[0];
        q[1] = entry[1];
        q[2] = entry[2];
        q[3] = entry[3];
        q[4] = entry[4];
        q[5] = entry[5];
        q[6] = entry[6];
        q[7] = entry[7];
    }
}

/* per-frame update of a channel: retire the finished sound, start the next queued one */
/* 0x5254a0 */
void sound_update_channel(int ch)
{
    int c;
    unsigned int *q;
    int i;

    sound_poll_impact_sounds();
    c = ch;
    if (ch > 1)
        c = 0;
    if ((&g_snd_active)[c] != 0) {
        if (snd_handle_expired((&g_snd_handle)[c]) != 0) {
            if ((&g_snd_qcount)[0] == 0 && DAT_0087ee68 != 0) {
                snd_stop_voice(DAT_0087ee64);
                DAT_0087ee68 = 0;
            }
            (&g_snd_active)[c] = 0;
            if ((&g_snd_type)[c] != 0 && (&g_snd_type)[c] == 4)
                (&g_snd_type)[c] = 0;
        }
    }
    if ((&g_snd_qcount)[c] != 0 && (&g_snd_active)[c] == 0) {
        q = (c == 0) ? (&g_snd_queue0) : (&g_snd_queue1);
        sound_play_queued_sound(q);
        (&g_snd_qcount)[c]--;
        if ((&g_snd_qcount)[c] != 0) {
            for (i = 0; i < (&g_snd_qcount)[c]; i++) {
                q = (c == 0) ? (&g_snd_queue0) : (&g_snd_queue1);
                q += i * 8;
                q[0] = q[8];
                q[1] = q[9];
                q[2] = q[10];
                q[3] = q[11];
                q[4] = q[12];
                q[5] = q[13];
                q[6] = q[14];
                q[7] = q[15];
            }
        }
    }
}

/* update volume/pitch/pan of the running distance sound of a channel */
/* 0x5256a0 */
void sound_update_distance_sound(void *id, unsigned int pan, int pitch, int dist, int ch)
{
    int vol;

    if (snd_handle_expired((&g_snd_dist_handle)[ch]) == 0 || (&g_snd_dist_on)[ch * 2] == 0) {
        if ((&g_snd_dist_on)[ch * 2] != 0) {
            if (DIST_ID(ch) != id)
                return;
            if (dist < IMPACT_MAX_DIST)
                vol = ((IMPACT_MAX_DIST - dist) * 0x7f) / IMPACT_MAX_DIST;
            else
                vol = 0;
            snd_set_volume((&g_snd_dist_handle)[ch], g_set_vol_d08 * 0x7f * vol >> 14);
            snd_set_pitch((&g_snd_dist_handle)[ch], (pitch * 64) / 65536);
            if (g_audio_flag_c04 == 0)
                pan = 0;
            snd_set_pan((&g_snd_dist_handle)[ch], pan, 0);
        }
    } else {
        (&g_snd_dist_on)[ch * 2] = 0;
        if ((&g_snd_active)[ch] != 0)
            snd_set_volume((&g_snd_handle)[ch], g_set_vol_d08 * 0x3f01 >> 14);
    }
}

/* start a random (non-repeating) distance sound on the car bank */
/* 0x525800 */
void sound_start_distance_sound(void *id, unsigned short pan, int pitch, int dist, int ch)
{
    unsigned int s;
    int p;
    int vol;

    if ((&g_snd_dist_on)[ch * 2] == 0) {
        s = rand_step() % 10;
        while (s == DAT_005bf2ac)
            s = rand_step() % 10;
        (&g_snd_dist_on)[ch * 2] = 1;
        DIST_ID(ch) = id;
        vol = ((IMPACT_MAX_DIST - dist) * 0x7f) / IMPACT_MAX_DIST;
        p = (pitch * 64) / 65536;
        if (p > 0x7f)
            p = 0x7f;
        if ((&g_snd_active)[0] != 0 && ch == 0)
            snd_set_volume((&g_snd_handle)[0], 0);
        if (DAT_0087ee60 != 0 && ch == 0)
            snd_set_volume((&g_snd_handle2)[0], 0);
        (&g_snd_dist_handle)[ch] = racesnd_play_sfx_alt_volume(DAT_005cf0f8, s, pan, vol, (unsigned char)p);
        DAT_005bf2ac = s;
    }
}

/* clear the impact-sound flags of every channel whose impact sound has finished; returns 1 */
/* 0x525930 */
int sound_poll_impact_sounds(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (snd_handle_expired((&g_snd_impact_handle)[i]) != 0 && (&g_snd_impact_on)[i * 2] != 0) {
            (&g_snd_impact_flag)[i] = 0;
            DAT_0087ee7c = 0;
            (&g_snd_impact_on)[i * 2] = 0;
        }
    }
    return i - 1;
}

/* start a random impact sound; cls selects the sample range */
/* 0x5259b0 */
void sound_start_impact_sound(int ch, unsigned int cls, int dist)
{
    int base;
    unsigned int range;
    int vol;
    int id;
    unsigned short pan;
    int h;

    if (g_net != 0)
        return;
    if (cls == 0 || cls > 2) {
        base = 0x20;
        range = 8;
    } else if (cls == 1) {
        base = 0x30;
        range = 7;
    } else {
        base = 0x28;
        range = 1;
    }
    vol = ((IMPACT_MAX_DIST - dist) * 0x7f) / IMPACT_MAX_DIST;
    (&g_snd_impact_vol)[ch] = vol;
    id = base + rand_step() % range;
    if (DAT_007c4cac == 1 && (id == 0x30 || id == 0x32 || id == 0x36))
        id = 0x31;
    while (range != 1 && id == DAT_005bf2b0)
        id = base + rand_step() % range;
    if (g_conntype == 1)
        pan = (ch == 0) ? 0x3fff : 0xc000;
    else
        pan = 0;
    (&g_snd_impact_on)[ch * 2] = 1;
    if ((&g_snd_active)[0] != 0 && ch == 0)
        snd_set_volume((&g_snd_handle)[0], 0);
    if (DAT_0087ee60 != 0 && ch == 0)
        snd_set_volume((&g_snd_handle2)[0], 0);
    DAT_0087ee7c = 1;
    h = racesnd_play_sfx_alt_volume(DAT_005cf0f8, id, pan, vol, 0x40);
    (&g_snd_impact_handle)[ch] = h;
    if (base == 0x30)
        (&g_snd_impact_flag)[ch] = 1;
    DAT_005bf2b0 = id;
}

/* queue a voice clip of the given type on a channel (only when the race clock allows it) */
/* 0x525b60 */
void sound_queue_voice_clip(int clip, int channel, int type)
{
    unsigned int e[8];   /* e[7] stays uninitialised, as in the original */

    if (g_frame_start <= g_frame_tick) {
        e[1] = 0x7f;
        e[2] = 0x40;
        if (g_conntype == 1)
            e[3] = (channel == 0) ? 0x3fff : 0xc000;
        else
            e[3] = 0;
        e[0] = clip;
        e[4] = DAT_005cf110;
        e[5] = channel;
        e[6] = type;
        (&g_snd_type)[channel] = type;
        sound_play_queued_sound(e);
    }
}

/* idx 1 -> clip 1 (70%) or 10/11; idx 8 -> clip 8/9; else clip idx */
/* 0x525be0 */
void sound_queue_clip_by_index(int channel, int idx)
{
    int clip;

    if ((&g_snd_type)[channel] == 0) {
        if (idx == 1) {
            if (rand_step() % 100 < 0x47)
                clip = 1;
            else
                clip = (rand_step() & 1) + 10;
            sound_queue_voice_clip(clip, channel, 4);
        } else {
            if (idx == 8)
                clip = (rand_step() & 1) + 7;
            else
                clip = idx - 1;
            sound_queue_voice_clip(clip + 1, channel, 4);
        }
    }
}

/* announce the gap to the leader (banded by 64) for a racer; returns the gap */
/* 0x525c70 */
int sound_queue_clip_by_value(Car *car, int channel, int enable)
{
    int gap;
    int i;
    int clip;

    if ((car->flags & 1) == 0 || car->race_state != 3) {
        for (i = 0; i < g_661a64; i++) {
            if (g_car_ptrs_racers[i]->place == 1) {
                gap = hud_calc_gap_to_racer(g_car_ptrs_racers[i], car);
                break;
            }
        }
        if ((&g_snd_type)[channel] == 0) {
            if (car->node == 0)
                gap = 0x380;
            if (enable != 0) {
                if (gap < 0x40 && car->place != 1)
                    gap = 0x40;
                if (gap < 0x40 && car->place == 1) {
                    clip = (rand_step() & 1) + 10;
                } else {
                    if (gap > 0x300) {
                        sound_queue_voice_clip((rand_step() & 1) + 0x1d, channel, 4);
                        return gap;
                    }
                    rand_step();   /* result unused in the original */
                    clip = gap / 64 + 0x10;
                }
                sound_queue_voice_clip(clip, channel, 4);
            }
        }
    } else {
        gap = 0;
    }
    return gap;
}

/* speed-unit dependent clip choice from val+3 */
/* 0x525dc0 */
void sound_queue_clip_by_range(int channel, int val)
{
    int v;

    v = val + 3;
    if ((&g_snd_type)[channel] == 0 && v > 0x31) {
        if ((v < 0xd2 &&
             (rs_cam_cfg == 0 || rs_cam_cfg == 1 ||
              (rs_cam_cfg == 4 && g_lang == 0) ||
              (rs_cfg_3d70 == 0 && g_lang == 0))) ||
            (v < 0x136 &&
             (rs_cam_cfg != 0 && rs_cam_cfg != 1 &&
              (rs_cam_cfg != 4 || g_lang != 0) &&
              (rs_cfg_3d70 != 0 || g_lang != 0))))
            v = v / 10 + 0x2b;
        else
            v = 0x4a;
        sound_queue_voice_clip(v, channel, 4);
    }
}

/* load path + ".bnk" as the speech sound bank; 1 on success */
/* 0x525eb0 */
int sound_open_speech_file(char *path)
{
    char buf[260];
    short *data;
    int handle;
    int status;
    short *reloc;

    if (ae_enabled != 0) {
        strcpy(buf, path);
        strcat(buf, ".bnk");
        if (file_exists(buf) != 0 && DAT_0087f340 == 0) {
            data = file_load_alloc(buf, 0);
            status = sndbank_open(&handle, data);
            if (status == 7) {
                reloc = mem_alloc(&DAT_0059edeb, sndbank_get_size(handle), 0);
                sndbank_relocate_to(reloc, handle);
                mem_free(data);
                data = reloc;
            }
            if (status >= 0) {
                DAT_0087f340 = 1;
                DAT_0087f34c = handle;
                DAT_0087f354 = data;
                return 1;
            }
        }
    }
    return 0;
}

/* 0x525fd0 */
void sound_play_speech_clip(int clip)
{
    DAT_0087f334 = racesnd_play_sfx_alt_volume(DAT_0087f34c, clip, 0, 0x7f, 0x40);
    DAT_0087f338 = 1;
    DAT_0087f33c = clip;
}

/* per-frame speech update: next sequential clip, or finish and restore the music volume */
/* 0x526020 */
void sound_update_speech(void)
{
    if (DAT_0087f338 != 0) {
        if (DAT_0087f344 == 0x33) {
            if (DAT_0087f348 == 0 && snd_handle_expired(DAT_0087f334) == 0)
                return;
            snd_fade_volume(DAT_0087f334, 0, -1);
        } else {
            if (DAT_0087f348 == 0) {
                if (snd_handle_expired(DAT_0087f334) == 0)
                    return;
                DAT_0087f33c++;
                if (snd_bank_has_entry(DAT_0087f34c, DAT_0087f33c) != 0) {
                    sound_play_speech_clip(DAT_0087f33c);
                    return;
                }
                DAT_0087f348 = 1;
                return;
            }
            snd_fade_volume(DAT_0087f334, 0, -1);
            snd_unload_bank_wrap(DAT_0087f34c);
            if (DAT_0087f354 != NULL) {
                mem_free(DAT_0087f354);
                DAT_0087f354 = NULL;
            }
            DAT_0087f340 = 0;
        }
        DAT_0087f338 = 0;
        DAT_0087f348 = 0;
        audio_set_music_volume(100, g_music_vol);
    }
}

/* 0x526130 */
void sound_finish_speech(void)
{
    if (DAT_0087f338 != 0) {
        DAT_0087f348 = 1;
        sound_update_speech();
        audio_set_music_volume(100, g_music_vol);
    }
}

/* open "<dir>Audio\<language>\Track<id>" as the speech bank */
/* 0x526160 */
void sound_open_track_speech(int lang, int track)
{
    char buf[260];

    sprintf(buf, "%sAudio\\%s\\%s%02d", main_get_dir_string(0xc), (&DAT_005bf2b8)[lang], "Track", (&g_slide_names)[track]);
    if (sound_open_speech_file(buf) != 0)
        DAT_0087f340 = 1;
}

/* 0x5261d0 */
void sound_close_speech(void)
{
    if (DAT_0087f340 != 0) {
        sound_finish_speech();
        snd_unload_bank_wrap(DAT_0087f34c);
        if (DAT_0087f354 != NULL) {
            mem_free(DAT_0087f354);
            DAT_0087f354 = NULL;
        }
        DAT_0087f340 = 0;
    }
}

/* 0x526220 */
int sound_speech_is_playing(void)
{
    return snd_handle_expired(DAT_0087f334);
}

/* kind 0x32: car description (CDes), 0x34: MDes, 0x33: resume with clip `car` */
/* 0x526230 */
void sound_start_description_speech(int car, unsigned int kind, int lang)
{
    char path[260];

    if (DAT_0087f338 != 0)
        sound_finish_speech();
    if (kind < 0x33) {
        if (kind == 0x32 && car >= 0) {
            if (car > 0x31)
                return;
            if (cardb_flag_0x04(car) == 0)
                sprintf(path, "%sAudio\\%s", main_get_dir_string(0xc), (&DAT_005bf2b8)[lang]);
            else
                cardb_build_art_dir_path(car, path);
            sprintf(path + strlen(path), "\\%sCDes", cardb_get_alt_name(car));
            if (sound_open_speech_file(path) != 0) {
                audio_set_music_volume(100, g_music_vol / 2);
                DAT_0087f344 = kind;
                sound_play_speech_clip(0);
                return;
            }
        }
    } else if (kind < 0x34) {
        if (DAT_0087f340 != 0) {
            audio_set_music_volume(100, g_music_vol / 2);
            DAT_0087f344 = kind;
            sound_play_speech_clip(car);
            return;
        }
    } else {
        if (kind != 0x34)
            return;
        if (car >= 0) {
            if (car > 0x31)
                return;
            if (cardb_flag_0x04(car) == 0)
                sprintf(path, "%sAudio\\%s", main_get_dir_string(0xc), (&DAT_005bf2b8)[lang]);
            else
                cardb_build_art_dir_path(car, path);
            sprintf(path + strlen(path), "\\%sMDes", cardb_get_alt_name(car));
            if (sound_open_speech_file(path) != 0) {
                audio_set_music_volume(100, g_music_vol / 2);
                DAT_0087f344 = kind;
                sound_play_speech_clip(0);
                return;
            }
        }
    }
}

/* per-frame: timers, speech and music polling */
/* 0x526460 */
void sound_tick(void)
{
    timer_dispatch(0);
    sound_update_speech();
    audio_poll_music_a();
}

/* load the music/stream bank file for the stream slot idx */
/* 0x526480 */
void sound_play_stream_file(int idx)
{
    char path[260];

    sprintf(path, "%s%s\\%s", main_get_dir_string(7), (&DAT_005bf2b8)[g_lang], (&g_stream_names)[idx]);
    if (g_conntype == 1 && g_trackmode != 4)
        strcat(path, "sp");
    if (idx == 0) {
        audio_load_sfx_bank(path, 1, 0);
    } else {
        audio_load_sfx_bank(path, 2, 0);
        DAT_0087f340 = 1;
    }
}

/* 0x526550 */
void sound_play_bank_sound_a(int a, int b)
{
    int bank;

    bank = DAT_005cf0a4;
    if (a > 4)
        bank = pb_engine_bank;
    DAT_0087f334 = racesnd_play_sfx_alt_volume(bank, b * 0x10 + a, 0, 0x7f, 0x40);
}

/* 0x5265a0 */
void sound_play_bank_sound_b(unsigned int a, unsigned int b)
{
    unsigned int id;

    id = a;
    if (a > 0x30) {
        if (a < 0x32) {
            id = b + 0x30;
        } else if (a == 0x40) {
            if (b == 1) {
                b = rand_step() & 1;
                id = b + 0x40;
            } else if (b == 8) {
                id = (rand_step() & 1) + 0x48;
            } else {
                id = b + 0x40;
            }
        }
    }
    DAT_0087f334 = racesnd_play_sfx_alt_volume(pb_engine_bank, id, 0, 0x7f, 0x40);
}

/* 0x526630 */
int sound_stop_speech_sound(void)
{
    return snd_fade_volume(DAT_0087f334, 0, -1);
}

/* 0x526650 */
int sound_speech_sound_state(void)
{
    return snd_handle_expired(DAT_0087f334);
}

/* release the sound banks and their buffers; returns 0 */
/* 0x526660 */
int sound_free_banks(void)
{
    if (DAT_005cf0ac != NULL) {
        snd_unload_bank_wrap(DAT_005cf0a4);
        mem_free(DAT_005cf0ac);
        DAT_005cf0ac = NULL;
    }
    if (DAT_0087f340 != 0 && DAT_005cf0b8 != NULL) {
        snd_unload_bank_wrap(pb_engine_bank);
        mem_free(DAT_005cf0b8);
        DAT_005cf0b8 = NULL;
    }
    DAT_0087f340 = 0;
    return 0;
}
