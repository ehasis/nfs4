/* seg017: race sound (racesnd_*): session setup, announcer, sfx/speech/engine bank loading, voice slots, engine/horn/surface sounds, music layers. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* ---- part 0: session setup, announcer, bank loading ---- */


/* progress of the loading screen: sum of the first n weights (+ the next one scaled by k, if given) */
#define RS_SUM10 ((&g_p0)[0] + (&g_p0)[1] + (&g_p0)[2] + (&g_p0)[3] + (&g_p0)[4] + \
                  (&g_p0)[5] + (&g_p0)[6] + (&g_p0)[7] + (&g_p0)[8] + (&g_p0)[9])

/* minimum ticks between announcer clips, from the race setup */
/* 0x429d20 */
int racesnd_get_announce_interval(void)
{
    int v;

    v = g_best_lap;
    return v;
}

/* empty (unnamed in names.tsv) */
/* 0x429d40 */
void racesnd_noop2(void)
{
}

/* music and sfx on, then reset the session */
/* 0x429d50 */
void racesnd_reset_session_music_on(void)
{
    g_alt_flag_f1 = 1;
    g_alt_flag_f2 = 1;
    racesnd_reset_session();
}

/* resets the audio state for a new race: voice slots, announcer state of the 8 racers, volumes, cheat keys */
/* 0x429d70 */
void racesnd_reset_session(void)
{
    int i;

    if (ae_enabled != 0) {
        g_glow_mode = 4;
        racesnd_clear_voice_slots();
        racesnd_start_engine_loop_voices();
    }
    sound_reset_state();
    for (i = 0; i < 8; i++) {
        main_poll_load_abort();
        (&rs_ann_a)[i] = 0;
        (&rs_ann_b)[i] = 0;
        (&rs_ann_c)[i] = 0;
        (&rs_ann_lap)[i] = 0;
        (&rs_ann_gap)[i] = 0;
        (&pb_throttle_smooth)[i] = 0;
        (&rs_ann_time)[i] = g_frame_start;
    }
    for (i = 0; i < 0x27; i++)
        rs_slot_flag_cf087 = 0x40;      /* the original rewrites the same byte 0x27 times */
    pb_layers_on = 0;
    rs_ann_interval = racesnd_get_announce_interval();
    siren_reset_beep_counters();
    racesnd_roll_random_state();
    pc_cur_layer = -1;
    if (g_alt_flag_f2 != 0) {
        g_alt_vol_d00 = g_sfx_volume;
        g_alt_vol_d04 = g_set_vol_d04;
    }
    pc_paused = 0;
    snd_set_master_volume(0x78);
    if (ctrlpoll_key_pressed(0x13, 0) != 0) {
        if (ctrlpoll_key_pressed(0x26, 0) != 0) {
            if (ctrlpoll_key_pressed(0x24, 0) != 0)
                g_flags_d30 |= 0x40;
        }
    }
    if (ctrlpoll_key_pressed(0x24, 0) != 0) {
        if (ctrlpoll_key_pressed(0x2e, 0) != 0) {
            if (ctrlpoll_key_pressed(0x11, 0) != 0)
                g_flags_d30 |= 0x80;
        }
    }
}

/* starts the race music (track 0x62), muted when music is off */
/* 0x429ef0 */
void racesnd_start_race_music(void)
{
    int volume;

    if (g_alt_flag_f1 != 0)
        volume = g_audio_music_vol_b;
    else
        volume = 0;
    audio_start_music(0x62, volume, 0);
}

/* fades the master volume out (busy-wait loop), stops and frees every race audio resource */
/* 0x429f20 */
void racesnd_shutdown_race_audio(void)
{
    int vol, i;

    for (vol = 0x7f; vol >= 0; vol--) {
        for (i = 0; i < 0x2fffd; i++)
            ;
        snd_set_master_volume(vol);
    }
    if (ae_enabled != 0) {
        snd_stop_all_voices();
        snd_unload_bank_wrap(-1);
        audio_free_sfx_banks();
    }
    if (pb_layers_on != 0)
        racesnd_stop_music_layers();
    audio_stop_music_wait_a();
    snd_set_master_volume(0x7f);
    sound_stop_aux_sound();
    audioeng_free(0);
    audioeng_free(1);
    airadio_free_car_speech_banks();
    g_alt_flag_f2 = 1;
    g_sfx_volume = g_alt_vol_d00;
    g_alt_flag_f1 = 1;
    g_set_vol_d04 = g_alt_vol_d04;
}

/* race position -> announcer clip id (random variants, different tables for split screen) */
/* 0x429ff0 */
unsigned int racesnd_pick_position_clip(unsigned int position)
{
    unsigned int clip;

    if (g_conntype == 1) {
        if (position == 1) {
            if (rand_step() % 100 <= 0x32)
                clip = 0x21;
            else
                clip = 0x20;
        } else if (standing_get_ranked_count() == position) {
            if (rand_step() % 100 <= 0x32)
                clip = position + 0x20;
            else
                clip = 0x29;
        } else {
            clip = position + 0x20;
        }
        return clip;
    }
    if (standing_get_ranked_count() == 2) {
        if (position == 1)
            return 0x12;
        return 0x1c;
    }
    if (position < 2) {
        if (position == 1)
            clip = rand_step() % 3 + 0x10;
        else
            clip = position + 0x13;
    } else if (position < 3) {
        clip = (rand_step() & 1) + 0x13;
    } else if (position == 3) {
        clip = (rand_step() & 1) + 0x15;
    } else {
        clip = position + 0x13;
    }
    if (standing_get_ranked_count() != position)
        return clip;
    if (rand_step() % 100 <= 0x32 || g_conntype >= 1) {
        if (position >= 2) {
            if (position < 3)
                return 0x13;
            if (position == 3)
                return 0x15;
        }
        return position + 0x13;
    }
    return 0x1c;
}

/* cheat 0x40: flags the racer ranked just ahead of the car (+0x5a9 |= 1, flat tires mask |= 0xf), except special models */
/* 0x42a170 */
void racesnd_flag_car_ahead(Car *car)
{
    Car *ahead = 0;
    int i, place;
    int *id;

    place = g_car_ptrs_all[car->car_id]->place;
    if (place == 1)
        return;
    for (i = 0; i < g_661a64; i++) {
        if (place - 1 == g_car_ptrs_racers[i]->place)
            ahead = g_car_ptrs_racers[i];
    }
    if ((g_flags_d30 & 0x40) != 0 && g_trackmode != 3 && g_conntype <= 1 && (ahead->flags & 4) == 0) {
        id = cardb_get_id_ptr(ahead->setup->car_index);
        if (*id != 1 && *id != 4 && *id != 0x12 && *id != 0x1f) {
            *((unsigned char *)&ahead->ai_flags + 1) |= 1;
            *(unsigned char *)&ahead->flat_tire_mask |= 0xf;
        }
    }
}

/* cheat 0x80: respawns the cars within 10 track sections of the player car (not cops/traffic models) */
/* 0x42a260 */
void racesnd_notify_cars_near_section(Car *car)
{
    Car *other;
    int i, node;

    node = car->track_pos.node;
    if (car->setup->car_index < 0 || car->setup->car_index > 0x31)
        return;
    if (cardb_flag_0x10(car->setup->car_index) != 0)
        return;
    if (g_reverse_dir != 0 && node > 10)
        node -= 10;
    for (i = 0; i < g_all_car_count; i++) {
        if (aitrack_segment_in_range(g_car_ptrs_all_c[i]->track_pos.node, node, 10) != 0) {
            other = g_car_ptrs_all_c[i];
            if (other != 0 && (other->flags & 4) == 0)
                carupd_respawn_car_offset(other, 1);
        }
    }
}

/* per-frame announcer of one player: lap / position clips, cheat hooks, speed readout keys */
/* 0x42a340 */
void racesnd_update_player_announcer(Car *car, int player)
{
    int in_view = 0;
    int cid;
    unsigned int place;
    unsigned int e[7];      /* sound_play_queued_sound entry: id, 0x7f, 0x40, pan, bank, player, 0 */
    int v, mode;
    CC_F32 float f;
    unsigned int lapb;

    cid = car->car_id;
    place = g_car_ptrs_all[cid]->place;
    if ((g_flags_d30 & 0x40) != 0 && g_conntype <= 1) {
        if (g_car_ptrs_all[0]->siren_flag != 0) {
            racesnd_flag_car_ahead(g_car_ptrs_all[0]);
        } else if (g_car_ptrs_all[1]->siren_flag != 0 && g_conntype == 1) {
            racesnd_flag_car_ahead(g_car_ptrs_all[1]);
        }
    }
    if ((g_flags_d30 & 0x80) != 0 && g_conntype <= 1) {
        if (g_car_ptrs_all[0]->siren_flag != 0) {
            racesnd_notify_cars_near_section(g_car_ptrs_all[0]);
        } else if (g_car_ptrs_all[1]->siren_flag != 0 && g_conntype == 1) {
            racesnd_notify_cars_near_section(g_car_ptrs_all[1]);
        }
    }
    if (g_trackmode == 3)
        siren_update_beeps(player);
    if (g_conntype != 1 && ((car->flags & 1) == 0 || car->race_state != 3)) {
        if ((car->flags & 0x20) == 0 && g_ai_car_count != 0) {
            if (ctrlpoll_action_down_or_pressed(2, 1) != 0)
                sound_queue_clip_by_value(car, 0, 1);
            if (ctrlpoll_action_down_or_pressed(3, 1) != 0)
                sound_queue_clip_by_index(0, place);
        }
        if (ctrlpoll_action_down_or_pressed(4, 1) != 0) {
            mode = rs_cam_cfg;
            if (mode == 0 || mode == 1 || (mode == 4 && g_lang == 0) || (rs_cfg_3d70 == 0 && g_lang == 0)) {
                if (0.0f >= car->local_vel[2])
                    f = -car->local_vel[2];
                else
                    f = car->local_vel[2];
                v = (int)(f * DAT_005922ed);
            } else {
                if (0.0f >= car->local_vel[2])
                    f = -car->local_vel[2];
                else
                    f = car->local_vel[2];
                v = (int)(f * DAT_005922f1);
            }
            sound_queue_clip_by_range(0, v);
        }
    }
    if (g_conntype <= 1 && car != g_car_ptrs_all[player])
        in_view = 0;
    else if (g_conntype > 1 && car != g_car_ptrs_all[g_local_slot])
        in_view = 0;
    else
        in_view = 1;
    lapb = (&rs_ann_lap)[cid];
    if (g_trackmode != 3 && in_view) {
        if (lapb != car->lap && car->lap > 0
            && (g_frame_tick - (&rs_ann_time)[cid] < rs_ann_interval || rs_ann_interval == 0)) {
            e[4] = rs_ann_bank;
            e[1] = 0x7f;
            e[2] = 0x40;
            if (g_conntype == 1)
                e[3] = player ? 0xc000 : 0x3fff;
            else
                e[3] = 0;
            e[0] = (rand_step() & 1) + 3;
            e[5] = player;
            e[6] = 0;
            sound_play_queued_sound(e);
            rs_ann_interval = g_frame_tick - (&rs_ann_time)[cid];
            (&rs_ann_gap)[cid] = g_frame_tick - (&rs_ann_time)[cid];
        } else if (lapb != car->lap && car->lap > 1 && g_frame_tick - (&rs_ann_time)[cid] < (&rs_ann_gap)[cid]) {
            e[4] = rs_ann_bank;
            e[1] = 0x7f;
            e[2] = 0x40;
            if (g_conntype == 1)
                e[3] = player ? 0xc000 : 0x3fff;
            else
                e[3] = 0;
            e[0] = rand_step() % 3;
            e[5] = player;
            e[6] = 0;
            sound_play_queued_sound(e);
            (&rs_ann_gap)[cid] = g_frame_tick - (&rs_ann_time)[cid];
        }
        if (lapb != car->lap && g_lap_count == car->lap && (g_net_flag_7c4d40 == 0 || g_conntype <= 1)
            && (g_ai_car_count != 0 || g_conntype != 0)) {
            e[4] = rs_ann_bank;
            e[1] = 0x7f;
            e[2] = 0x40;
            if (g_conntype == 1)
                e[3] = player ? 0xc000 : 0x3fff;
            else
                e[3] = 0;
            e[0] = racesnd_pick_position_clip(place) + player * 0x10;
            e[5] = player;
            e[6] = 0;
            sound_play_queued_sound(e);
        }
    }
    if (g_trackmode != 3 && in_view) {
        if (g_lap_count - 1 == car->lap && lapb != car->lap) {
            e[4] = rs_ann_bank;
            e[1] = 0x7f;
            e[2] = 0x40;
            if (g_conntype == 1)
                e[3] = player ? 0xc000 : 0x3fff;
            else
                e[3] = 0;
            e[0] = (rand_step() & 1) + 5;
            e[5] = player;
            e[6] = 0;
            sound_play_queued_sound(e);
        } else if (lapb != car->lap && car->lap != 0 && g_lap_count - 1 > car->lap) {
            e[4] = rs_ann_bank;
            e[1] = 0x7f;
            e[2] = 0x40;
            if (g_conntype == 1)
                e[3] = player ? 0xc000 : 0x3fff;
            else
                e[3] = 0;
            e[0] = car->lap + 6;
            e[5] = player;
            e[6] = 0;
            sound_play_queued_sound(e);
        }
    }
    if (lapb != car->lap) {
        if ((&rs_ann_lap)[cid] == 0)
            (&rs_ann_gap)[cid] = g_frame_tick - (&rs_ann_time)[cid];
        (&rs_ann_lap)[cid] = (unsigned char)car->lap;
        (&rs_ann_time)[cid] = car->lap_start_time;
    }
    sound_update_channel(player);
}

/* loads the front-end sfx bank (<sound dir>fesfx) into slot 0 */
/* 0x42a990 */
void racesnd_load_frontend_sfx_bank(void)
{
    char path[260];

    strcpy(path, main_get_dir_string(6));
    strcat(path, "fesfx");
    audio_load_sfx_bank(path, 0, 0x10);
}

/* loads the engine bank of a car (careng.bnk from its .viv, or the loose sengine/engine/genocar bank)
   into bank slot `slot` (0 = player 1, 1 = player 2 / opponent) */
/* 0x42aa20 */
void racesnd_load_car_engine_bank(char *car_path, int slot)
{
    char viv[260];
    char path[260];
    FILE *fp;
    unsigned int *header;
    unsigned int offset, size;
    char *data, *copy;
    int handle, rc;

    if (ae_enabled == 0)
        return;
    strcpy(viv, car_path);
    strcat(viv, ".viv");
    header = viv_load_header(viv, (void **)&fp);
    if (g_conntype == 1 && slot != 1) {
        viv_find_entry_by_path(header, "scareng.bnk", &offset, &size);
        if (size == 0) {
            strcpy(path, main_get_dir_string(6));
            strcat(path, "sengine");
            audio_load_sfx_bank(path, slot, 0);
            viv_close(header, (void **)&fp);
            return;
        }
        data = (char *)mem_alloc("", size, 0);
    } else if (slot == 0) {
        viv_find_entry_by_path(header, "careng.bnk", &offset, &size);
        if (size == 0) {
            strcpy(path, main_get_dir_string(6));
            strcat(path, "engine");
            audio_load_sfx_bank(path, 0, 0);
            viv_close(header, (void **)&fp);
            return;
        }
        data = (char *)mem_alloc("", size, 0);
    } else {
        viv_find_entry_by_path(header, "ocareng.bnk", &offset, &size);
        if (size == 0) {
            strcpy(path, main_get_dir_string(6));
            strcat(path, "genocar");
            audio_load_sfx_bank(path, slot, 0);
            viv_close(header, (void **)&fp);
            return;
        }
        data = (char *)mem_alloc("", size, 0);
    }
    fseek(fp, offset, 0);
    fread(data, size, 1, fp);
    viv_close(header, (void **)&fp);
    rc = sndbank_open(&handle, data);
    if (rc == 7) {
        copy = (char *)mem_alloc("", sndbank_get_size(handle), 0);
        sndbank_relocate_to(copy, handle);
        mem_free(data);
        data = copy;
    }
    (((int *)&g_racesnd_bank_table))[slot * 3] = handle;
    *(void **)PSLOT_DATA((char *)NFS4_BLK(g_racesnd_bank_table) + slot * 12 + 8) = data;     /* pointer slot (ptr64) */
}

/* loads every speech/siren bank of the cops (officers, dispatcher, helicopter, track-specific lines) with progress updates.
   arg == 1 picks the "A/B/C" officer banks, otherwise "D/E/F" (or officer1-3/dispatch/helicop on tracks >= 10) */
/* 0x42ad90 */
void racesnd_load_cop_speech_banks(int arg)
{
    char dir[260];
    char path[260];
    unsigned int clip;

    switch (g_lang) {
    case 0:
    case 3:
    case 4:
    case 5:
        strcpy(dir, main_get_dir_string(7));
        if (g_track == 0 || g_track == 5)
            strcat(dir, "British\\");
        else
            strcat(dir, "English\\");
        break;
    case 1:
        strcpy(dir, main_get_dir_string(7));
        strcat(dir, "German\\");
        break;
    case 2:
        strcpy(dir, main_get_dir_string(7));
        strcat(dir, "French\\");
        break;
    }
    if (g_track < 10) {
        sprintf(path, arg == 1 ? "%sofficerA" : "%sofficerD", dir);
        audio_load_sfx_bank(path, 0xb, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10]);
        sprintf(path, arg == 1 ? "%sofficerB" : "%sofficerE", dir);
        audio_load_sfx_bank(path, 0xc, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059243d);
        sprintf(path, arg == 1 ? "%sofficerC" : "%sofficerF", dir);
        audio_load_sfx_bank(path, 0xd, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592445);
        sprintf(path, "%sdispA", dir);
        audio_load_sfx_bank(path, 0xe, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059244d);
        sprintf(path, "%shelicop", dir);
        audio_load_sfx_bank(path, 0x1b, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592455);
    } else {
        sprintf(path, "%sofficer1", dir);
        audio_load_sfx_bank(path, 0xb, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10]);
        sprintf(path, "%sofficer2", dir);
        audio_load_sfx_bank(path, 0xc, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059243d);
        sprintf(path, "%sofficer3", dir);
        audio_load_sfx_bank(path, 0xd, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592445);
        sprintf(path, "%sdispatch", dir);
        audio_load_sfx_bank(path, 0xe, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059244d);
        sprintf(path, "%shelicop", dir);
        audio_load_sfx_bank(path, 0x1b, 0);
        main_poll_load_abort();
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592455);
    }
    sprintf(path, "%sC1Tloc%02d", dir, (unsigned int)(&rs_cop_table)[g_track]);
    audio_load_sfx_bank(path, 0x17, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059245d);
    sprintf(path, "%sC2Tloc%02d", dir, (unsigned int)(&rs_cop_table)[g_track]);
    audio_load_sfx_bank(path, 0x18, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592465);
    sprintf(path, "%sC3Tloc%02d", dir, (unsigned int)(&rs_cop_table)[g_track]);
    audio_load_sfx_bank(path, 0x19, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592465);
    sprintf(path, "%sDpTloc%02d", dir, (unsigned int)(&rs_cop_table)[g_track]);
    audio_load_sfx_bank(path, 0x1a, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059246d);
    sprintf(path, "%sHCTloc%02d", dir, (unsigned int)(&rs_cop_table)[g_track]);
    audio_load_sfx_bank(path, 0x1c, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_00592475);
    strcpy(path, main_get_dir_string(6));
    strcat(path, "siren");
    audio_load_sfx_bank(path, 5, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11] * DAT_0059247d);
    clip = rand_step();
    sprintf(path, "%scopspch%d", dir, clip % 6 + 1);
    audio_load_sfx_bank(path, 8, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] + (&g_p0)[11]);
}

/* loads the race banks: engine banks of both players/cars, generic sfx, country/lap voices, tram, rain, voice assistant */
/* 0x42b920 */
void racesnd_load_race_banks(void)
{
    char langdir[260];
    char path[260];
    int car;

    switch (g_lang) {
    case 0:
        strcpy(langdir, main_get_dir_string(7));
        strcat(langdir, "English\\");
        break;
    case 1:
        strcpy(langdir, main_get_dir_string(7));
        strcat(langdir, "German\\");
        break;
    case 2:
        strcpy(langdir, main_get_dir_string(7));
        strcat(langdir, "French\\");
        break;
    case 3:
        strcpy(langdir, main_get_dir_string(7));
        strcat(langdir, "Spanish\\");
        break;
    case 4:
        strcpy(langdir, main_get_dir_string(7));
        strcat(langdir, "Italian\\");
        break;
    case 5:
        strcpy(langdir, main_get_dir_string(7));
        strcat(langdir, "Swedish\\");
        break;
    }
    if (g_conntype == 1) {
        car = g_racer_setups[0].car_index;
        pb_engine_vol0 = (&rs_engine_tbl_a)[*cardb_get_id_ptr(car)];
        cardb_build_car_dir_path(car, path);
        fe_path_add_backslash(path);
        strcat(path, "car");
        audioeng_load_engine(path, 0);
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_005924fd);
        car = g_racer_setups[1].car_index;
        pb_engine_vol1 = (&rs_engine_tbl_a)[*cardb_get_id_ptr(car)];
        cardb_build_car_dir_path(car, path);
        fe_path_add_backslash(path);
        strcat(path, "car");
        audioeng_load_engine(path, 1);
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_00592505);
        if (g_ai_car_count == 0)
            car = g_ai_car_count;
        else
            car = g_racer_setups[3].car_index;
        if (car < 0 || car > 0x31 || car == rs_car_skip)
            car = 0;
        rs_engine_id_c = (&rs_engine_tbl_b)[*cardb_get_id_ptr(car)];
        cardb_build_car_dir_path(car, path);
        fe_path_add_backslash(path);
        strcat(path, "car");
        racesnd_load_car_engine_bank(path, 1);
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_0059250d);
    } else {
        car = g_racer_setups[g_local_slot].car_index;
        pb_engine_vol0 = (&rs_engine_tbl_a)[*cardb_get_id_ptr(car)];
        cardb_build_car_dir_path(car, path);
        fe_path_add_backslash(path);
        strcat(path, "car");
        audioeng_load_engine(path, 0);
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_005924fd);
        car = g_racer_setups[g_local_slot == 0].car_index;
        if (car < 0 || car > 0x31 || car == rs_car_skip)
            car = 0;
        rs_engine_id_c = (&rs_engine_tbl_b)[*cardb_get_id_ptr(car)];
        cardb_build_car_dir_path(car, path);
        fe_path_add_backslash(path);
        strcat(path, "car");
        racesnd_load_car_engine_bank(path, 1);
        loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_00592505);
    }
    main_poll_load_abort();
    strcpy(path, main_get_dir_string(6));
    strcat(path, "Gen");
    audio_load_sfx_bank(path, 2, 0);
    main_poll_load_abort();
    strcpy(path, langdir);
    strcat(path, "cnt");
    strcat(path, (&rs_lang_names)[g_lang]);
    audio_load_sfx_bank(path, 6, 0);
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_00592515);
    main_poll_load_abort();
    strcpy(path, langdir);
    strcat(path, "lap");
    strcat(path, (&rs_lang_names)[g_lang]);
    audio_load_sfx_bank(path, 7, 0);
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_0059251d);
    main_poll_load_abort();
    sprintf(path, "%stram%02d", main_get_dir_string(6), (unsigned int)(&rs_tram_table)[g_track]);
    if (g_opt_dir != 0 && g_opt_mir != 0)
        strcat(path, "nw");
    else if (g_opt_dir != 0)
        strcat(path, "w");
    else if (g_opt_mir != 0)
        strcat(path, "n");
    audio_load_sfx_bank(path, 3, 0);
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_00592525);
    pc_bank_gain = (&rs_ambient_tbl)[g_track];
    main_poll_load_abort();
    strcpy(path, main_get_dir_string(6));
    strcat(path, "rain");
    audio_load_sfx_bank(path, 4, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10] * DAT_0059252d);
    strcpy(path, langdir);
    strcat(path, "vocasst");
    audio_load_sfx_bank(path, 10, 0);
    main_poll_load_abort();
    loadscr_draw_progress_bar(RS_SUM10 + (&g_p0)[10]);
}

/* ---- seg017 part A: voice slots and surface sounds (0x42c510 .. 0x42ce90) ---- */

/* speed * 0x7f / 0xa0000 clamped to 0x7f (the original evaluates the division twice) */
#define PA_SPEED_GAIN(s) (((s) * 0x7f) / 0xa0000 > 0x7f ? 0x7f : ((s) * 0x7f) / 0xa0000)

/* marks every voice slot (0x27) free */
/* 0x42c510 */
void racesnd_clear_voice_slots(void)
{
    int i;

    for (i = 0; i < 0x27; i++) {
        (&g_racesnd_voice_slots)[i * 2] = -1;
        (&g_racesnd_voice_slots)[i * 2 + 1] = -1;
    }
}

/* starts the silent engine loop voices (player 1, and player 2 in split screen) */
/* 0x42c550 */
void racesnd_start_engine_loop_voices(void)
{
    unsigned short pan;
    int h;

    if ((&g_racesnd_voice_slots)[0] == -1) {
        if (g_conntype == 1)
            pan = 0x3fff;
        else
            pan = 0;
        h = racesnd_play_sfx(pb_engine_bank, 0, pan, 0, 0x40);
        (*(int *)&pb_loop_voice0) = h;
        DAT_005cf258 = 0;
    }
    if (g_conntype == 1 && (&g_racesnd_voice_slots)[2] == -1) {
        h = racesnd_play_sfx(pb_engine_bank, 0, 0xc000, 0, 0x40);
        (*(int *)&pb_loop_voice1) = h;
        DAT_005cf260 = 0;
    }
}

/* voice gain from speed; cached per slot while the sample stays the same (slots 8/9 never cached) */
/* 0x42c5e0 */
int racesnd_calc_voice_gain(int slot, int sample, int speed)
{
    int gain;

    if (slot == 8 || slot == 9) {
        gain = PA_SPEED_GAIN(speed);
    } else if ((&g_racesnd_voice_slots)[slot * 2 + 1] == sample) {
        gain = (&DAT_005cf060)[slot];
    } else {
        gain = PA_SPEED_GAIN(speed);
        (&DAT_005cf060)[slot] = (unsigned char)gain;
    }
    return gain;
}

/* picks the one-shot sample for a contact between two surface types, avoiding the previous sample */
/* 0x42c6f0 */
unsigned int racesnd_pick_surface_oneshot_sample(int gain, int surf_a, int surf_b)
{
    int s = 0x1d;
    unsigned int r;

    if (surf_a == 5 && surf_b == 0xc) {
        s = rand_step() % 3 + 0x31;
    } else if (surf_a == 5 && surf_b == 0xd) {
        s = 0x30;
    } else if (surf_a == 0xf) {
        s = 2;
    } else if (surf_a == 6 && surf_b == 0x16) {
        s = 0x12;
    } else if (surf_a == 6 && surf_b == 1) {
        s = 0x1f;
    } else if (surf_a == 5 && surf_b == 0x12) {
        s = 0x1e;
    } else if (surf_a == 5 && surf_b == 0x13) {
        s = 0x1d;
    } else if (surf_a == 5 && surf_b == 8) {
        if (gain > 0x55) {
            s = 0x21;
        } else {
            s = (rand_step() & 1) ? 0x1e : 0x20;
        }
    } else if (surf_a == 5 && surf_b == 0x14) {
        switch (rand_step() & 3) {
        case 0: s = 0x24; break;
        case 1: s = 0x22; break;
        case 2: s = 0x20; break;
        default: s = 0x25; break;
        }
    } else if (surf_a == 5 && surf_b == 0x15) {
        switch (rand_step() & 3) {
        case 1: s = 0x1d; break;
        case 3: s = 0x1e; break;
        default: s = 0x36; break;
        }
    } else if (surf_a == 5 && surf_b == 9) {
        s = (rand_step() & 1) + 0x18;
    } else if (surf_a == 5 && surf_b == 10) {
        s = 0x1d;
    } else if (surf_a == 5 && surf_b == 0xb) {
        s = 99;
    } else if (surf_a == 5 && (surf_b == 1 || surf_b == 7)) {
        if (gain > 0x50)
            s = 0x21;
        else if (gain > 0x16)
            s = 0x22;
        else if (gain > 0x10)
            s = 0x20;
        else
            s = 0x1d;
        if (s == DAT_005ae970 && s != 0x21) {
            if (s < 0x20) {
                if (s == 0x1d)
                    s = (rand_step() & 1) ? 0x22 : 0x20;
            } else if (s == 0x20) {
                s = (rand_step() & 1) ? 0x1d : 0x22;
            } else if (s == 0x22) {
                s = (rand_step() & 1) ? 0x1d : 0x20;
            }
        }
    } else {
        if (gain > 0x41)
            s = 0x21;
        else if (gain > 0x2d)
            s = 0x20;
        else if (gain > 0x1e)
            s = 0x25;
        else if (gain > 0xf)
            s = 0x22;
        else
            s = 0x1e;
        if (s == DAT_005ae970 && s != 0x21) {
            switch (s) {
            case 0x1e:
                s = 0x22;
                break;
            case 0x20:
                r = rand_step();
                s = (r & 1) ? 0x25 : 0x22;
                break;
            case 0x22:
                r = rand_step();
                s = (r & 1) ? 0x1e : 0x25;
                break;
            case 0x25:
                r = rand_step();
                s = (r & 1) ? 0x1e : 0x22;
                break;
            default:
                break;
            }
        }
    }
    if (s != 2)
        DAT_005ae970 = s;
    return (unsigned int)s;
}

/* looping sample of a wheel contact surface pair (default 0x2c) */
/* 0x42ca90 */
int racesnd_pick_surface_loop_sample(int surf_a, int surf_b)
{
    int s = 0x2c;

    if (surf_a == 6 && surf_b == 1) s = 0x2a;
    if (surf_a == 6 && surf_b == 2) s = 0x2f;
    if (surf_a == 6 && surf_b == 3) s = 0x2d;
    if (surf_a == 6 && surf_b == 4) s = 0x2e;
    if (surf_a == 6 && surf_b == 0x10) s = 0x2b;
    if (surf_a == 6 && surf_b == 0x11) s = 0x2c;
    if (surf_a == 5 && (surf_b == 1 || surf_b == 7 || surf_b == 0x10)) s = 0x28;
    if (surf_a == 6 && surf_b == 7) s = 0x29;
    if (surf_a == 5 && surf_b == 0x11) s = 0x2c;
    return s;
}

/* per-wheel surface sound: slot < 0 plays a one-shot, otherwise drives the looping voice of the slot */
/* 0x42cb70 */
void racesnd_update_surface_sound(int slot, int surf_a, int surf_b, int speed, int dist_sq, int pan)
{
    int vol, sample, pitch, c, limit;

    if (ae_enabled == 0)
        return;
    dist_sq = dist_sq + dist_sq;
    limit = g_net == 0 ? 0x15f9 : 10000;
    if (limit > dist_sq) {
        int a = g_net == 0 ? 0x15f9 : 10000;
        int b = g_net == 0 ? 0x15f9 : 10000;
        vol = ((a - dist_sq) * 0x7f) / b;
    } else {
        vol = 0;
    }
    if (slot < 0) {
        speed = PA_SPEED_GAIN(speed);
        sample = (int)racesnd_pick_surface_oneshot_sample(speed, surf_a, surf_b);
        if (sample == 2) {
            if (g_conntype == 1)
                return;
            if (camera_get_mode(0) != 1)
                return;
        }
        if (sample == 99) {
            racesnd_play_sfx(pc_bank_ambient, 1, (unsigned short)pan, vol, 0x40);
            return;
        }
        if (sample == 0x1f) {
            c = ((vol * speed) / 0x7f) * 2;
            if (c > 0x7f)
                c = 0x7f;
            racesnd_set_voice_slot(0x1f, 0x1f, 0x40, vol, pan);
            racesnd_set_voice_slot(0x1f, 0x23, 0x40, c, pan);
        } else {
            racesnd_set_voice_slot(0x1f, sample, 0x40, vol, pan);
        }
        return;
    }
    if (speed <= 0) {
        racesnd_stop_voice_slot(slot);
        return;
    }
    sample = racesnd_pick_surface_loop_sample(surf_a, surf_b);
    pitch = racesnd_calc_voice_gain(slot, sample, speed);
    if (slot == 8 || slot == 9 || sample == 0x2f || sample == 0x2e) {
        speed = PA_SPEED_GAIN(speed);
        vol = (vol * speed) / 0x7f;
        if (sample == 0x2e) {
            pitch = vol;
            if (pitch > 0x40)
                pitch = 0x40;
        }
    }
    if (sample == 0x2c) {
        pitch -= 0x3c;
        if (pitch < 0)
            pitch = 0;
    }
    racesnd_set_voice_slot(slot, sample, pitch, vol, pan);
}

/* fades out and frees a voice slot */
/* 0x42cdf0 */
void racesnd_stop_voice_slot(int slot)
{
    if (ae_enabled != 0 && slot != -1 && (&g_racesnd_voice_slots)[slot * 2] != -1) {
        snd_fade_volume((&g_racesnd_voice_slots)[slot * 2], 5, -1);
        (&g_racesnd_voice_slots)[slot * 2] = -1;
        (&g_racesnd_voice_slots)[slot * 2 + 1] = -1;
        pc_play_count = pc_play_count - 1;
    }
}

/* starts or updates the voice of a slot: picks bank and volume scale per slot/sample, restarts the voice when the
   sample changed, else just updates volume/pitch/pan */
/* 0x42ce90 */
void racesnd_set_voice_slot(int slot, int sample, int pitch, int volume, unsigned int pan)
{
    int bank, vol, out, t;
    int h;

    if (pitch < 0) pitch = 0;
    if (pitch > 0x7f) pitch = 0x7f;
    if (volume < 0) volume = 0;
    if (volume > 0x7f) volume = 0x7f;
    vol = volume;
    if ((((*(unsigned int *)&g_flags_d30) & 0x40) || ((*(unsigned int *)&g_flags_d30) & 0x80)) && (slot == 0x10 || slot == 0x11) && sample == 0x7f) {
        bank = pb_engine_bank;
    } else if (slot == 0x12 || slot == 0x13 || slot == 0x1a || slot == 0x20 || slot == 0x21 || slot == 0x24
               || slot == 0x14 || slot == 0x15 || slot == 0x22 || slot == 0x23) {
        bank = pc_bank_ambient;
        if (g_track == 3 && (slot == 0x14 || slot == 0x22)) {
            vol = vol + (vol >> 1);
            if (vol > 0x7f)
                vol = 0x7f;
        }
    } else {
        switch (sample) {
        case 0:
            bank = (&g_racesnd_bank_table)[3];
            break;
        case 2:
            bank = (&g_racesnd_bank_table)[0];
            break;
        case 10:
        case 11:
            bank = pb_engine_bank;
            break;
        case 12:
            bank = (&g_racesnd_bank_table)[15];
            sample = 1;
            break;
        default:
            bank = (&g_racesnd_bank_table)[(&DAT_005aeb54)[slot] * 3];
            break;
        }
    }
    /* volume scale: out = scale * vol >> 14 */
    if (bank == (&g_racesnd_bank_table)[0] && sample == 2) {
        t = pb_engine_vol0 * g_set_vol_d04;
    } else if (bank == (&g_racesnd_bank_table)[66] && sample == 2) {
        t = pb_engine_vol1 * g_set_vol_d04;
    } else if (slot == 8 || slot == 9 || slot == 10 || slot == 11) {
        t = g_set_vol_d04 * 0x41;
    } else if (slot == 0x10 || slot == 0x11) {
        t = g_sfx_volume * 0x50;
    } else {
        out = vol;
        if (bank == pc_bank_ambient)
            goto have_out;
        if ((slot > 3 && slot < 8) || (slot > 0x15 && slot < 0x1a) || (slot > 0x1a && slot < 0x1f)) {
            if (bank == (&g_racesnd_bank_table)[3])
                t = (rs_engine_id_c + 10) * g_sfx_volume;
            else
                t = g_sfx_volume * 0x5f;
            out = (t * vol) >> 14;
            goto have_out;
        }
        if (slot == 0x25 || slot == 0x26)
            t = (rs_engine_id_c + 10) * g_sfx_volume;
        else
            t = g_sfx_volume * 0x32;
    }
    out = (t * vol) >> 14;
have_out:
    if (slot == 0x1f || slot == 0x13 || slot == 0x21) {
        h = racesnd_play_sfx(bank, sample, (unsigned short)pan, out, 0x40);
        pc_play_count = pc_play_count - 1;
        (&g_racesnd_voice_slots)[slot * 2] = h;
        (&g_racesnd_voice_slots)[slot * 2 + 1] = sample;
    } else if ((&g_racesnd_voice_slots)[slot * 2 + 1] != sample) {
        if ((&g_racesnd_voice_slots)[slot * 2] != -1 && slot > 3) {
            snd_stop_voice((&g_racesnd_voice_slots)[slot * 2]);
            pc_play_count = pc_play_count - 1;
        }
        if (slot == 8 || slot == 9 || slot == 10 || slot == 11)
            out = 0;
        h = racesnd_play_sfx(bank, sample, (unsigned short)pan, out, (unsigned char)pitch);
        (&g_racesnd_voice_slots)[slot * 2] = h;
        (&g_racesnd_voice_slots)[slot * 2 + 1] = sample;
    } else {
        if (bank == pc_bank_ambient)
            out = (pc_bank_gain * g_sfx_volume * vol) >> 14;
        snd_set_volume((&g_racesnd_voice_slots)[slot * 2], out);
        snd_set_pitch((&g_racesnd_voice_slots)[slot * 2], pitch);
        if (g_audio_flag_c04 == 0)
            snd_set_pan((&g_racesnd_voice_slots)[slot * 2], 0, 0);
        else
            snd_set_pan((&g_racesnd_voice_slots)[slot * 2], pan, 0);
    }
}

/* part B of seg017: engine/horn voices (racesnd_update_car_engine .. racesnd_stop_player_horn). */
#define pb_max_dist()      (g_net == 0 ? 0x15f9 : 10000)

/* engine sound of a player's car: layered engine loop (audioeng_set_params), scrape/flat tire/damage one-shots,
   ambient layers, engine loop voice volume/pitch/pan */
/* 0x42d2e0 */
void racesnd_update_car_engine(Car *car, int dist_sq, int speed_gain, int doppler, int pan, int pan2, int approach, int player)
{
    int base, maxd, spd, a, gate, shift, surf, side_hit, pitch, off_pan;
    int e, g, f, thr, rpmidx, k, num, den, pitchmul, nlayers;
    int flag_split;
    int cnt;
    unsigned char layer;
    float pos[3];
    int pan_out = 0;

    base = player != 0 ? pb_engine_vol1 : pb_engine_vol0;
    if (ae_enabled == 0)
        return;
    racesnd_update_player_announcer(car, player);
    racesnd_update_zone_ambient_loops(car, pan2, player);
    ((void (**)(Car *, int, int))&g_racesnd_ambient_track_table)[g_track](car, pan2, player);
    if ((g_conntype == 1 && player == 0) || g_conntype != 1)
        racesnd_tick_delayed_event();
    maxd = pb_max_dist();
    spd = cc_ftoi(car->local_vel[2]);
    if (spd <= 0)
        spd = -spd;
    a = spd * 2;                      /* pitch/volume driver */
    nlayers = 8 - a / 16;
    if (nlayers < 3)
        nlayers = 3;
    k = (a * 11) >> 3;
    if (dist_sq < maxd) {
        g = ((maxd - dist_sq) * 0x7f) / maxd;
        e = ((maxd - dist_sq) * k) / maxd;
    } else {
        g = 0;
        e = 0;
    }
    k = e;
    if (k > 0x7f)
        k = 0x7f;
    pitch = 0x40;
    pitchmul = (speed_gain * doppler) / 0x10000;
    if (pitchmul > 100)
        pitchmul = 100;
    if (pitchmul < 0)
        pitchmul = 0;
    pos[0] = *(float *)((char *)car + 8);
    pos[1] = *(float *)((char *)car + 0xc);
    pos[2] = *(float *)((char *)car + 0x10);
    side_hit = bworldsm_node_side_test_obj(pos, car->track_pos.node, &car->track_pos);
    layer = (unsigned char)racesnd_calc_music_layer(car);
    if (g_conntype != 1) {
        racesnd_set_music_layer(layer);
        pb_layers_on = 1;
    }
    if (side_hit != 0) {
        a += 0x1e;
        pitch = 0x5e;
    }
    if (g_conntype == 1) {
        flag_split = 1;
        pan_out = player != 0 ? 0xc000 : 0x3fff;
    } else {
        flag_split = 0;
    }
    surf = car->surface_type;
    if ((unsigned int)(surf - 2) <= 0xb) {
        switch (surf) {
        case 2: case 10: case 11: case 13:
            a += a / 4;
            pitch = 0x18;
            break;
        case 12:
            a += a / 4;
            pitch = 0x18;
            /* fall through */
        case 7:
            pb_scrape_counter = (pb_scrape_counter + 1) % nlayers;
            if (pb_scrape_counter == 0 && *(int *)&car->lowest_point_height < 0x3e4ccccd && g_track != 0x12) {
                racesnd_play_sfx(pb_engine_bank, 0x1c, flag_split ? pan_out : 0,
                                 g_sfx_volume * 0x32 * k >> 0xe,
                                 (surf == 7 || surf == 0xc) ? 0x28 : 0x40);
            }
            break;
        default:
            break;
        }
    }
    if (car->flat_tire_mask != 0 && car->airborne_count == 0
        && DAT_00592535 < (double)*(float *)((char *)car + 0x80)
        && DAT_0059253d < (double)car->speed_xz
        && (pb_scrape_counter = (pb_scrape_counter + 1) % nlayers, pb_scrape_counter == 0)
        && *(int *)&car->lowest_point_height < 0x3e4ccccd) {
        racesnd_play_sfx(pb_engine_bank, 0x1d, flag_split ? pan_out : 0,
                         g_sfx_volume * 0x32 * k >> 0xe, 0x40);
    }
    if ((g_track == 3 && car->track_pos.node > 0x240 && car->track_pos.node < 0x251)
        || (g_track == 6 && car->track_pos.node >= 0x24b && car->track_pos.node <= 0x259)) {
        if (car->track_pos.node_changed != 0) {
            if (pb_bridge_pitch == 0)
                pb_bridge_pitch = 0x1e;
            else
                pb_bridge_pitch = 0;
        }
    } else {
        pb_bridge_pitch = 0;
    }
    a += pb_bridge_pitch;
    pitch = pb_bridge_pitch + 0x40;
    if (a > 0x7f)
        a = 0x7f;
    if (camera_get_mode(player) == 1 || camera_get_mode(player) == 2) {
        shift = 0x7f - base;
        dist_sq = 0;
    } else {
        if (dist_sq <= 0x31 && dist_sq > 0)
            shift = ((base >> 1) * (0x31 - dist_sq)) / 0x31;
        else
            shift = 0;
        a = (a * 6) / 10;
    }
    if (shift + base > 0x7f)
        shift = 0x7f - base;
    cnt = (&pb_throttle_smooth)[car->car_id];
    thr = (unsigned char)car->throttle;
    if (thr >= cnt)
        (&pb_throttle_smooth)[car->car_id] = cnt + (thr - cnt) / 2;
    else
        (&pb_throttle_smooth)[car->car_id] = cnt + (thr - cnt) / 8;
    thr = (&pb_throttle_smooth)[car->car_id];
    if (thr > 0xff)
        thr = 0xff;
    f = 0x7f;
    gate = ((pitchmul + 0x28) * g) / 0x80;
    if (gate > 0x7f)
        gate = 0x7f;
    if (gate < 0)
        gate = 0;
    f = (f * gate) >> 7;
    a = (a * gate) >> 7;
    num = g_racer_setups[car->car_id].trans_mode == 1 ? 0x82 : 0x73;
    den = ((car->perf->engine_redline_rpm >> 1) + car->perf->engine_redline_rpm) * 100;
    rpmidx = (num * ((car->rpm - (car->perf->engine_min_rpm >> 1)) * 0x200)) / den;
    if (rpmidx < 0x1ff && rpmidx < 0) {
        rpmidx = 0;
    } else {
        rpmidx = (num * ((car->rpm - (car->perf->engine_min_rpm >> 1)) * 0x200)) / den;
        if (rpmidx >= 0x1ff)
            rpmidx = 0x1ff;
    }
    if ((g_damage_mode == 0 || g_damage_mode == 2)
        && DAT_00592545 < (double)car->damage_d
        && rand_step() % 100 > 0x5a) {
        rpmidx -= 0x28;
        if (rpmidx < 0)
            rpmidx = 0;
        if (rand_step() % 100 > 0x5f) {
            unsigned int r = rand_step();
            racesnd_play_sfx(pb_engine_bank, 0x12, 0,
                             f * (((player != 0 ? pb_engine_vol1 : pb_engine_vol0) + shift) * g_set_vol_d04) >> 0xe,
                             (unsigned char)(r & 0x7f));
        }
    }
    audioeng_set_params((((player != 0 ? pb_engine_vol1 : pb_engine_vol0) + shift) * g_set_vol_d04 * f) >> 0xe,
                        (unsigned short)rpmidx, thr >> 1, dist_sq, doppler, (unsigned short)pan, approach, player);
    if (g_net == 2 || g_net == 3)
        off_pan = pan;
    else
        off_pan = 0;
    if (g_conntype == 1) {
        if (g_audio_flag_c04 == 0)
            off_pan = g_audio_flag_c04;
        else
            off_pan = player != 0 ? 0xc000 : 0x3fff;
    }
    if (g_conntype == 1 && player != 0) {
        snd_set_volume(pb_loop_voice1, (a * ((pb_engine_vol1 + 0x19) * g_set_vol_d04)) >> 0xe);
        snd_set_pitch(pb_loop_voice1, pitch);
        snd_set_pan(pb_loop_voice1, off_pan, 0);
    } else {
        snd_set_volume(pb_loop_voice0, (a * ((pb_engine_vol0 + 0x19) * g_set_vol_d04)) >> 0xe);
        snd_set_pitch(pb_loop_voice0, pitch);
        snd_set_pan(pb_loop_voice0, off_pan, 0);
    }
}

/* opponent engine loop voice: volume from distance (sample 1 uses limit/16 and is scaled by the last speed),
   pitch rev*doppler>>16, then racesnd_set_voice_slot; stops the slot when silent */
/* 0x42dbc0 */
void racesnd_update_opponent_engine(int slot, int sample, int rev, int doppler, int dist_sq, int pan, int speed)
{
    int vol;

    if (ae_enabled == 0)
        return;
    if (sample == 1) {
        if (dist_sq < pb_max_dist() >> 4)
            vol = (((pb_max_dist() >> 4) - dist_sq) * 0x7f) / (pb_max_dist() >> 4);
        else
            vol = 0;
    } else {
        if (dist_sq < pb_max_dist())
            vol = ((pb_max_dist() - dist_sq) * 0x7f) / pb_max_dist();
        else
            vol = 0;
        vol = ((rev + 0x28) * vol) / 0x80;
        if (vol > 0x7f)
            vol = 0x7f;
        if (vol < 0)
            vol = 0;
    }
    if (speed <= 0)
        speed = -speed;
    pb_last_speed = speed / 0x10000;
    if (pb_last_speed > 0x28)
        pb_last_speed = 0x28;
    if (sample == 1)
        vol = (vol * pb_last_speed) / 0x28;
    if (vol > 0x7f)
        vol = 0x7f;
    if (vol == 0 && slot != -1) {
        if ((&g_racesnd_voice_slots)[slot * 2] != -1)
            racesnd_stop_voice_slot(slot);
    } else {
        racesnd_set_voice_slot(slot, sample, (rev * doppler) / 0x10000, vol, pan);
    }
}

/* distance volume (limit - dist_sq) * 0x7f / limit; stops the slot when silent else racesnd_set_voice_slot */
/* 0x42ddd0 */
void racesnd_set_voice_by_distance(int slot, int sample, int pitch, int doppler, int dist_sq, int pan)
{
    int vol;

    if (ae_enabled == 0)
        return;
    if (dist_sq < pb_max_dist())
        vol = ((pb_max_dist() - dist_sq) * 0x7f) / pb_max_dist();
    else
        vol = 0;
    if (vol > 0x7f)
        vol = 0x7f;
    if (vol == 0 && slot != -1) {
        if ((&g_racesnd_voice_slots)[slot * 2] != -1)
            racesnd_stop_voice_slot(slot);
    } else {
        racesnd_set_voice_slot(slot, sample, (pitch * doppler) / 0x10000, vol, pan);
    }
}

/* distance check, then racesnd_update_surface_sound(slot, .., speed >> 4, ..); stops the slot when silent */
/* 0x42dec0 */
void racesnd_update_opponent_surface_sound(int slot, int surf_a, int surf_b, int speed, int dist_sq, int pan)
{
    int vol;

    if (ae_enabled == 0)
        return;
    if (dist_sq < pb_max_dist())
        vol = ((pb_max_dist() - dist_sq) * 0x7f) / pb_max_dist();
    else
        vol = 0;
    if (vol == 0 && slot != -1) {
        if ((&g_racesnd_voice_slots)[slot * 2] != -1)
            racesnd_stop_voice_slot(slot);
    } else {
        racesnd_update_surface_sound(slot, surf_a, surf_b, speed >> 4, dist_sq, pan);
    }
}

/* horn voice: slot 0x10 (0x11 for player 1 in split screen), sample 3, or 0x7f when cheat flags 0x40/0x80 are set */
/* 0x42df90 */
void racesnd_update_player_horn(int player, int dist_sq, int pitch, int pan)
{
    int vol;
    int slot;

    if (ae_enabled == 0)
        return;
    if (dist_sq < pb_max_dist())
        vol = ((pb_max_dist() - dist_sq) * 0x7f) / pb_max_dist();
    else
        vol = 0;
    slot = (player == 0 || g_conntype != 1) ? 0x10 : 0x11;
    if ((((*(unsigned int *)&g_flags_d30) & 0x40) != 0 || ((*(unsigned int *)&g_flags_d30) & 0x80) != 0) && g_conntype < 2)
        racesnd_set_voice_slot(slot, 0x7f, pitch, vol, pan);
    else
        racesnd_set_voice_slot(slot, 3, pitch, vol, pan);
}

/* stops the horn voice of a player */
/* 0x42e0b0 */
void racesnd_stop_player_horn(int player)
{
    if (ae_enabled == 0)
        return;
    racesnd_stop_voice_slot((player == 0 || g_conntype != 1) ? 0x10 : 0x11);
}

/* ---- seg017 part C: race sound effects, pause/resume, music layers (0x42e0f0..0x42e820) ---- */


/* parameters of snd_play_sound (filled by snd_init_play_params), 0x14 bytes */
typedef struct pc_Play {
    int sound;
    unsigned char bank, v5, v6, v7, volume, pitch, v10, flag;
    short bend;
    short pad;
    short pan;
    short pan2;
} pc_Play;

/* plays a front-end UI sample on bank 0 at DAT_007c3d00*0x32*volume>>14 */
/* 0x42e0f0 */
void racesnd_play_frontend_sfx(unsigned int sample, int volume)
{
    pc_Play p;

    if (g_fe_alt_render_mode == 0 && ae_enabled != 0) {
        snd_init_play_params((unsigned int *)&p);
        p.bank = (*(unsigned char *)&g_racesnd_bank_table);
        p.sound = (int)sample;
        p.volume = (unsigned char)(g_sfx_volume * 0x32 * volume >> 14);
        p.flag = 1;
        p.pan = 0;
        p.pitch = 0x40;
        snd_play_sound((int *)&p);
        pc_play_count++;
    }
}

/* wrong-way beep: sample 5 of the generic bank */
/* 0x42e170 */
void racesnd_play_wrong_way_beep(void)
{
    racesnd_play_sfx(pb_engine_bank, 5, 0, g_sfx_volume * 0x7f >> 7, 0x40);
}

/* sample 6 (flag 0) or 7 of the generic bank */
/* 0x42e1a0 */
void racesnd_play_sfx_6_or_7(int flag)
{
    int sample;
    int volume = g_sfx_volume * 0x7f >> 7;

    if (flag == 0)
        sample = 6;
    else
        sample = 7;
    racesnd_play_sfx(pb_engine_bank, sample, 0, volume, 0x40);
}

/* starts a sound of a bank; the volume is scaled for the ambient bank; returns the voice handle (-1 audio off) */
/* 0x42e1f0 */
int racesnd_play_sfx(int bank, int sample, unsigned short pan, int volume, unsigned char pitch)
{
    pc_Play p;
    int handle;

    if (ae_enabled == 0)
        return -1;
    snd_init_play_params((unsigned int *)&p);
    p.bank = (unsigned char)bank;
    p.sound = sample;
    if (bank == -1)
        return 0;
    if (bank == pc_bank_ambient)
        p.volume = (unsigned char)(pc_bank_gain * g_sfx_volume * volume >> 14);
    else
        p.volume = (unsigned char)volume;
    p.flag = 1;
    p.pan = (short)pan;
    p.pitch = pitch;
    handle = snd_play_sound((int *)&p);
    pc_play_count++;
    return handle;
}

/* like racesnd_play_sfx, volume scaled by DAT_007c3d08*0x7f */
/* 0x42e290 */
int racesnd_play_sfx_alt_volume(int bank, int sample, unsigned short pan, int volume, unsigned char pitch)
{
    pc_Play p;
    int handle;

    if (ae_enabled == 0)
        return -1;
    snd_init_play_params((unsigned int *)&p);
    p.bank = (unsigned char)bank;
    p.sound = sample;
    p.volume = (unsigned char)(g_set_vol_d08 * 0x7f * volume >> 14);
    p.flag = 1;
    p.pan = (short)pan;
    p.pitch = pitch;
    handle = snd_play_sound((int *)&p);
    pc_play_count++;
    return handle;
}

/* 0..255 position to a pan value (inverted when dir <= 0), wraps negatives by 0x10000 */
/* 0x42e310 */
int racesnd_byte_to_pan(int pos, int dir)
{
    int p, pan;

    if (dir > 0)
        p = pos;
    else
        p = 0x7f - pos + 0x80;
    pan = (p << 8) - 0x3ffe;
    if (pan < 0)
        pan += 0x10000;
    return pan;
}

/* pause: silences voices, sirens, ambient loops, both engines, music and master volume */
/* 0x42e360 */
void racesnd_pause_race_audio(void)
{
    pc_paused = 1;
    racesnd_stop_most_voice_slots();
    if (siren_is_active(4) != 0)
        siren_deactivate(4);
    if (siren_is_active(5) != 0)
        siren_deactivate(5);
    racesnd_silence_ambient_loops();
    audioeng_set_params(0, 0, 0, 0, 0, 0, 0, 0);
    snd_set_volume(pb_loop_voice0, 0);
    if (g_conntype == 1) {
        audioeng_set_params(0, 0, 0, 0, 0, 0, 0, 1);
        snd_set_volume(pb_loop_voice1, 0);
    }
    if (g_alt_flag_f1 != 0)
        audio_set_music_volume(0, 0);
    snd_set_master_volume(0);
}

/* resume after pause: master 0x78, music volume restored */
/* 0x42e420 */
void racesnd_resume_race_audio(void)
{
    pc_paused = 0;
    if (g_audio_music_src == 3)
        audio_noop_d();
    snd_set_master_volume(0x78);
    if (g_alt_flag_f1 != 0)
        audio_set_music_volume(0, g_audio_music_vol_b);
}

/* menu volumes: master 0x7f, music reset then CD volume */
/* 0x42e470 */
void racesnd_set_menu_audio_volumes(void)
{
    snd_set_master_volume(0x7f);
    audio_set_music_volume(0, 0);
    audio_set_music_volume(100, g_music_vol);
}

/* stops everything: master 0, music, all voices, master ramp 0..0x7f, music layers */
/* 0x42e4a0 */
void racesnd_stop_all_audio(void)
{
    int i;

    snd_set_master_volume(0);
    audio_stop_music_wait_a();
    snd_stop_all_voices();
    for (i = 0; i < 0x80; i++)
        snd_set_master_volume(i);
    if (pb_layers_on != 0)
        racesnd_stop_music_layers();
    if (g_audio_music_src == 3)
        audio_set_music_volume(100, g_music_vol);
}

/* like racesnd_stop_all_audio (ramp to 0x77) but ends with racesnd_reset_session */
/* 0x42e510 */
void racesnd_stop_all_and_reset(void)
{
    int i;

    snd_set_master_volume(0);
    audio_stop_music_wait_a();
    snd_stop_all_voices();
    for (i = 0; i < 0x78; i++)
        snd_set_master_volume(i);
    if (pb_layers_on != 0)
        racesnd_stop_music_layers();
    racesnd_reset_session();
}

/* initial music layer fx slot setup */
/* 0x42e560 */
void racesnd_init_music_layers(void)
{
    snd_set_flag_9e7f94_on();
    snd_set_fx_slot(0, 0x7f, 0, -1, -1);
    snd_apply_fx_slot(0, 0);
    pc_cur_layer = 0;
}

/* picks the music layer byte of the car's track node (max of both, special ranges on tracks 0xc/0x10 by lap).
   The original leaves 21*node in the upper 24 bits of EAX (callers only use AL); reproduced. */
/* 0x42e5a0 */
unsigned int racesnd_calc_music_layer(Car *car)
{
    int node = *(int *)((char *)car + 0xf8);
    int lap = *(int *)((char *)car + 0x5c4);
    unsigned char a = g_track_nodes[node].music_layer_a;
    unsigned char b = g_track_nodes[node].music_layer_b;
    unsigned char r;

    if (g_track == 0xc && node >= 0x28c && node <= 0x2b8) {
        r = (lap <= 7) ? a : b;
    } else if ((g_track == 0xc && node >= 0x4cd && node <= 0x4f0) ||
               (g_track == 0x10 && node >= 0x53b && node <= 0x55b)) {
        r = (lap <= 5) ? a : b;
    } else {
        r = (a <= b) ? b : a;
    }
    return ((unsigned int)(node * 0x15) & 0xffffff00u) | r;
}

/* switches to the given music layer (fx slot per track table) and fades the layer volume up by 10 per call */
/* 0x42e680 */
void racesnd_set_music_layer(int layer)
{
    unsigned char *tbl = (&pc_layer_tables)[g_track];

    if (pc_cur_layer != layer) {
        if (layer < 3)
            snd_set_flag_9e7f94_on();
        else
            snd_set_flag_9e7f94_off();
        if (tbl[pc_cur_layer] != tbl[layer]) {
            pc_layer_fade = 0;
            snd_apply_fx_slot(0, 0);
            snd_set_fx_slot(0, 0, tbl[layer], -1, -1);
            snd_apply_fx_slot(0, pc_layer_fade);
        }
        pc_cur_layer = layer;
    }
    if (pc_layer_fade < 0x40) {
        pc_layer_fade += 10;
        if (pc_layer_fade > 0x40)
            pc_layer_fade = 0x40;
        snd_apply_fx_slot(0, pc_layer_fade);
    }
}

/* resets the layer fx slot */
/* 0x42e750 */
void racesnd_stop_music_layers(void)
{
    pc_cur_layer = 0;
    snd_set_fx_slot(0, 0x7f, 0, -1, -1);
    snd_apply_fx_slot(0, 0);
}

/* stops voice slots 4..0xb and 0xe..0x26 (keeps 0..3, 0xc, 0xd) */
/* 0x42e790 */
void racesnd_stop_most_voice_slots(void)
{
    int i;

    for (i = 4; i <= 0xb; i++)
        racesnd_stop_voice_slot(i);
    for (i = 0xe; i < 0x27; i++)
        racesnd_stop_voice_slot(i);
}

/* toggles music on/off (volume 0 or the saved music volume) */
/* 0x42e7e0 */
void racesnd_toggle_music(void)
{
    if (g_alt_flag_f1 != 0) {
        audio_set_music_volume(0, 0);
        g_alt_flag_f1 = 0;
        return;
    }
    audio_set_music_volume(0, g_audio_music_vol_b);
    g_alt_flag_f1 = 1;
}

/* toggles sfx/engine volumes between muted (0) and the saved values */
/* 0x42e820 */
void racesnd_toggle_sfx_mute(void)
{
    if (g_alt_flag_f2 != 0) {
        g_alt_vol_d00 = g_sfx_volume;
        g_sfx_volume = 0;
        g_alt_vol_d04 = g_set_vol_d04;
        g_set_vol_d04 = 0;
        g_alt_flag_f2 = 0;
    } else {
        g_sfx_volume = g_alt_vol_d00;
        g_set_vol_d04 = g_alt_vol_d04;
        g_alt_flag_f2 = 1;
    }
}
