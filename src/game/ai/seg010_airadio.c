/* seg010: airadio.c, police radio chatter (dispatch / cop / helicopter speech and sfx). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* ---- globals ---- */

/* per-car speech bank record (0x24 bytes): bank slot and the 4 .pat samples */
typedef struct ArCarBank {
    int bank;
    struct { int id; DFIELD(void *, buf); } p[4];
} ArCarBank;
#define g_ar_car        ((ArCarBank *)NFS4_BLK(DAT_005ccb98))
/* sound bank table (stride 12): id at +0, loaded buffer at +8 */
typedef struct ArBank { int id; int unk; DFIELD(void *, buf); } ArBank;
#define g_ar_bank       ((ArBank *)NFS4_BLK(g_racesnd_bank_table))
/* both tables are in the data block, with the i686 layout: their pointers through DPTR (ptr64) */


/* assert-style fatal error: fatal_error(fmt, 0xf, __FILE__ basename, line [, extra]) */
#define AR_FATAL(fmt, line, s1, s2, s3) do { \
        char *nm_; \
        if (strrchr(&(*(char *)(s1)), 0x5c) != NULL) nm_ = strrchr(&(*(char *)(s2)), 0x5c) + 1; \
        else nm_ = &(*(char *)(s3)); \
        fatal_error(&(*(char *)(fmt)), 0xf, nm_, line); } while (0)
#define AR_FATAL_X(fmt, line, s1, s2, s3, extra) do { \
        char *nm_; \
        if (strrchr(&(*(char *)(s1)), 0x5c) != NULL) nm_ = strrchr(&(*(char *)(s2)), 0x5c) + 1; \
        else nm_ = &(*(char *)(s3)); \
        fatal_error(&(*(char *)(fmt)), 0xf, nm_, line, extra); } while (0)

/* language letter set is "B"/"E"-like for these language/mode combinations */
#define AR_LANG_DEFAULT() ((g_lang == 0 || g_lang == 5 || g_lang == 3 || g_lang == 4) && \
                           (g_track == 0 || g_track == 5))

/* load IPspch.bnk and the NCCop/%sCop patches of one car's speech .viv into bank slot bank_idx */
/* 0x412a00 */
void airadio_load_car_speech_bank(char *name_a, char *dir, int variant, int bank_idx, int car_slot)
{
    char path[260];
    char path2[260];
    char lname[16];
    unsigned int off, size;
    int *fp;
    unsigned int *hdr;
    int var, handle, status, idx, k;
    char *buf, *p;

    if (ae_enabled == 0)
        return;
    g_ar_car[car_slot].bank = bank_idx;
    sprintf(path, "%s%s.viv", dir, name_a);
    if (AR_LANG_DEFAULT())
        strcpy(lname, "B");
    else
        strcpy(lname, (&g_ar_lang_a)[g_lang]);
    var = variant;
    if (g_track < 10) {
        if (file_exists(path) == 0) {
            sprintf(path, "%sIPspchN%s.viv", main_get_dir_string(6), lname);
        } else {
            if (rand_step() % 100 < 0xf)
                var = 99;
            if (rand_step() % 100 > 0x32 && DAT_005ccdf8 == 0) {
                sprintf(path2, "%sIPspchA%s.viv", dir, lname);
                if (file_exists(path2) != 0) {
                    sprintf(path, "%sIPspchA%s.viv", dir, lname);
                    DAT_005ccdf8 = 1;
                }
            }
        }
        hdr = viv_load_header(path, (void **)&fp);
    } else {
        if (file_exists(path) == 0)
            sprintf(path, "%sIPspch%s.viv", main_get_dir_string(6), lname);
        else if (rand_step() % 100 < 0xf)
            var = 99;
        hdr = viv_load_header(path, (void **)&fp);
    }
    sprintf(path, "IPspch.bnk");
    viv_find_entry_by_path(hdr, path, &off, &size);
    if (size != 0) {
        buf = mem_alloc(&DAT_00591915, size, 0);
        fseek((FILE *)fp, off, 0);
        fread(buf, size, 1, (FILE *)fp);
        status = sndbank_open(&handle, buf);
        p = buf;
        if (status == 7) {
            p = mem_alloc(&DAT_00591916, sndbank_get_size(handle), 0);
            sndbank_relocate_to(p, handle);
            mem_free(buf);
        }
        g_ar_bank[bank_idx].id = handle;
        DPTR(void *, g_ar_bank[bank_idx].buf) = p;
        for (k = 0; k < 4; k++) {
            if (var == 99)
                sprintf(path, "NCCop%d.pat", k);
            else
                sprintf(path, "%sCop%d.pat", (&g_ar_colors)[variant], k);
            viv_find_entry_by_path(hdr, path, &off, &size);
            if (size == 0)
                break;
            buf = mem_alloc(&DAT_0059192f, size, 0);
            fseek((FILE *)fp, off, 0);
            fread(buf, size, 1, (FILE *)fp);
            status = sndbank_add_sample(g_ar_bank[bank_idx].id, &idx, buf);
            p = buf;
            if (status == 7) {
                p = mem_alloc(&DAT_00591930, sndbank_get_entry_size(g_ar_bank[bank_idx].id, idx), 0);
                sndbank_move_entry_to(p, g_ar_bank[bank_idx].id, idx);
                mem_free(buf);
            }
            g_ar_car[car_slot].p[k].id = idx;
            DPTR(void *, g_ar_car[car_slot].p[k].buf) = p;
        }
    }
    viv_close(hdr, (void **)&fp);
}

/* toggle the radio on/off when a player presses the radio key (bit 0x20 of the input words) */
/* 0x412e80 */
void airadio_toggle_on_input(void)
{
    unsigned int bits;

    bits = DAT_00661d10p->flags & 0x20;
    if (g_conntype == 1)
        bits |= DAT_00661d14->flags & 0x20;
    if (bits == 0) {
        DAT_005ace20 = (DAT_005ace20 == 0);
        if (DAT_005ace20 == 0) {
            sound_stop_channel_sounds(1);
            return;
        }
    } else {
        DAT_005ace20 = 1;
    }
    sound_clear_mute_flag();
}

/* load the speech bank of every racer (split screen / mode 3 only), slots from 0xf */
/* 0x412f00 */
void airadio_load_all_car_speech(void)
{
    char dir[260];
    char disp[260];
    char namea[260];
    int carid[16];
    int carindex[16];
    char lname[16];
    int slot, i, color, cc, uv;
    int *idptr;

    if (g_trackmode == 3) {
        if (AR_LANG_DEFAULT())
            strcpy(lname, "B");
        else
            strcpy(lname, (&g_ar_lang_b)[g_lang]);
        DAT_005ccdf8 = 0;
        slot = 0xf;
        for (i = 0; i < g_all_car_count; i++) {
            carid[i] = g_car_ptrs_all_c[i]->car_id;
            carindex[i] = g_car_ptrs_all_c[i]->setup->car_index;
            strcpy(disp, cardb_get_display_name(carindex[i]));
            color = nearpt_find_nearest_value(g_racer_setups[i].paint_rgba[0],
                                              g_racer_setups[i].paint_rgba[1],
                                              g_racer_setups[i].paint_rgba[2]);
            if (carindex[i] >= 0 && carindex[i] < 0x32 && cardb_flag_0x10(carindex[i]) == 0) {
                idptr = cardb_get_id_ptr(carindex[i]);
                strcpy(dir, main_get_dir_string(4));
                fe_path_add_backslash(dir);
                strcat(dir, cardb_get_folder_name(carindex[i]));
                fe_path_add_backslash(dir);
                if (g_track < 10)
                    strcpy(namea, "IPspchN");
                else
                    strcpy(namea, "IPspch");
                strcat(namea, lname);
                if ((carid[i] == 0 || carid[i] == 1) && g_conntype == 1) {
                    cc = cardb_get_color_count_minus1(carindex[i]);
                    uv = cardb_get_user_value_b(carindex[i], carid[i]);
                    if (cc == uv || *idptr == 0x2a || *idptr == 0x18) {
                        color = 99;
                        hook_stub_return_arg3(0xb, 1, &DAT_00591942);
                    }
                } else if (carid[i] == g_local_slot) {
                    cc = cardb_get_color_count_minus1(carindex[i]);
                    uv = cardb_get_user_value_b(carindex[i], 0);
                    if (cc == uv || *idptr == 0x2a || *idptr == 0x18) {
                        color = 99;
                        hook_stub_return_arg3(0xb, 1, &DAT_00591970);
                    }
                } else if (*idptr == 0x2a || *idptr == 0x18) {
                    color = 99;
                }
                airadio_load_car_speech_bank(namea, dir, color, slot, carid[i]);
                slot++;
            }
        }
    }
}

/* 0x4132d0 */
void airadio_noop(void)
{
}

/* true when the alternate (track 10..18) banter set applies; any_mode != 0: always, else only languages 1..2 */
/* 0x4132e0 */
int airadio_is_alt_track_mode(int any_mode)
{
    int r;

    r = 0;
    if (aitrack_track_is_10_to_18() != 0) {
        if (any_mode == 0) {
            if (g_lang != 0 && g_lang <= 2)
                r = 1;
        } else {
            r = 1;
        }
    }
    return r;
}

/* queue a random pitched radio sfx (sample 0x20 + rand%12); pan_mode 0 left, 2 centre, else right */
/* 0x413330 */
void airadio_play_random_pitch_sfx(int unused, int pan_mode, Car *car)
{
    unsigned int e[8];

    if (pan_mode == 0)
        e[3] = 0xc000;
    else if (pan_mode == 2)
        e[3] = 0;
    else
        e[3] = 0x3fff;
    e[1] = 0x7f;
    e[2] = 0x40;
    e[0] = rand_step() % 0xc + 0x20;
    e[4] = g_siren_bank;
    e[5] = unused;
    e[6] = 5;
    e[7] = (unsigned int)(uintptr_t)car;   /* queue word 7: a tag, only copied (seg162), never read back as a pointer */
    sound_play_queued_sound(e);
}

/* same with the fixed sample 0x38 */
/* 0x4133b0 */
void airadio_play_fixed_sfx_0x38(int unused, int pan_mode, Car *car)
{
    unsigned int e[8];

    if (pan_mode == 0)
        e[3] = 0xc000;
    else if (pan_mode == 2)
        e[3] = 0;
    else
        e[3] = 0x3fff;
    e[1] = 0x7f;
    e[2] = 0x40;
    e[0] = 0x38;
    e[4] = g_siren_bank;
    e[6] = 5;
    e[5] = unused;
    e[7] = (unsigned int)(uintptr_t)car;   /* queue word 7: a tag, only copied (seg162), never read back as a pointer */
    sound_play_queued_sound(e);
}

/* helicopter banter phrase from the phrase table (the second register argument is ignored) */
/* 0x413420 */
void airadio_play_helicopter_phrase(int phrase, void *ignored)
{
    (void)ignored;
    unsigned int e[8];
    unsigned int count;
    int *tbl;

    if (ae_enabled != 0 && DAT_005ccb94[phrase * 2] != -1) {
        e[7] = 0;
        e[6] = 6;
        e[5] = 0;
        e[2] = 0x40;
        e[1] = 0x7f;
        e[4] = DAT_005cf1dc;
        e[3] = 0;
        tbl = DAT_005ccb94;
        count = tbl[phrase * 2 + 1];
        if (tbl[phrase * 2 + 1] == 0x61)
            e[0] = tbl[phrase * 2] + DAT_005ace24;
        else
            e[0] = tbl[phrase * 2];
        if (count != 99 && count != 0x61 && count != 0x62)
            e[0] += rand_step() % count;
        if ((int)e[4] < 0)
            AR_FATAL((uintptr_t)&DAT_005919d0, 0x3df, (uintptr_t)&DAT_00591991, (uintptr_t)&DAT_005919a6, (uintptr_t)&DAT_005919bb);
        sound_play_queued_sound(e);
    }
}

/* generic phrase player: channel 0 dispatch, 1 cop (voice by cop index), 2 helicopter */
/* 0x413550 */
void airadio_play_phrase(int is_location, unsigned int channel, int phrase, Car *car)
{
    unsigned int e[8];
    unsigned int count;
    int *ent;
    int loc;
    int sel;
    int vbank;
    int off;

    if (ae_enabled == 0)
        return;
    e[5] = 0;
    e[6] = 5;
    e[0] = phrase;
    e[7] = (unsigned int)(uintptr_t)car;   /* queue word 7: a tag, only copied (seg162), never read back as a pointer */
    loc = is_location;
    if (is_location == 0) {
        ent = &DAT_005ccb94[phrase * 2];
        if (ent[0] == -1)
            return;
        count = ent[1];
        if (ent[1] == 0x61) {
            e[0] = ent[0] + DAT_005ace24;
        } else {
            if (ent[1] == 99) {
                if (car == NULL)
                    off = 0;
                else
                    off = (car->cop_index + DAT_005ccdfc) % 8;
            } else {
                off = (int)(rand_step() % count);
            }
            e[0] = ent[0] + off;
        }
    }
    if (phrase == 0xf || phrase == 0x10 || phrase == 0x8b || phrase == 0x8a)
        loc = 1;
    if (channel == 0) {
        e[3] = 0xc000;
        e[2] = 0x40;
        e[1] = 0x73;
        e[4] = DAT_005cf140;
        if (loc != 0)
            e[4] = DAT_005cf1d0;
    } else if (channel == 2) {
        e[6] = 6;
        e[3] = 0;
        e[2] = 0x40;
        e[1] = 0x7f;
        e[4] = DAT_005cf1dc;
        if (loc != 0)
            e[4] = DAT_005cf1e8;
    } else {
        vbank = 0;
        sel = car->cop_index % 8;
        switch (sel) {
        case 0: vbank = loc == 0 ? 0xb : 0x17; e[2] = 0x40; break;
        case 1: vbank = loc == 0 ? 0xd : 0x19; e[2] = 0x40; break;
        case 2: vbank = loc == 0 ? 0xc : 0x18; e[2] = 0x40; break;
        case 3: vbank = loc == 0 ? 0xb : 0x17; e[2] = 0x50; break;
        case 4: vbank = loc == 0 ? 0xd : 0x19; e[2] = 0x50; break;
        case 5: vbank = loc == 0 ? 0xc : 0x18; e[2] = 0x50; break;
        case 6: vbank = loc == 0 ? 0xb : 0x17; e[2] = 0x40; break;
        case 7: vbank = loc == 0 ? 0xc : 0x18; e[2] = 0x40; break;
        }
        e[3] = 0x3fff;
        e[1] = 0x7f;
        e[4] = g_ar_bank[vbank].id;
    }
    if ((int)e[4] < 0) {
        if (loc == 0) {
            if (channel == 0)
                AR_FATAL((uintptr_t)&DAT_00591bc5, 0x46b, (uintptr_t)&DAT_00591b86, (uintptr_t)&DAT_00591b9b, (uintptr_t)&DAT_00591bb0);
            else if (channel > 1) {
                if (channel == 2)
                    AR_FATAL((uintptr_t)&DAT_00591c42, 0x46e, (uintptr_t)&DAT_00591c03, (uintptr_t)&DAT_00591c18, (uintptr_t)&DAT_00591c2d);
            } else
                AR_FATAL_X((uintptr_t)&DAT_00591cbe, 0x471, (uintptr_t)&DAT_00591c7f, (uintptr_t)&DAT_00591c94, (uintptr_t)&DAT_00591ca9, car->cop_index);
        } else {
            if (channel == 0) {
                AR_FATAL((uintptr_t)&DAT_00591a4c, 0x45c, (uintptr_t)&DAT_00591a0d, (uintptr_t)&DAT_00591a22, (uintptr_t)&DAT_00591a37);
            } else if (channel < 2) {
                AR_FATAL_X((uintptr_t)&DAT_00591b49, 0x462, (uintptr_t)&DAT_00591b0a, (uintptr_t)&DAT_00591b1f, (uintptr_t)&DAT_00591b34, car->cop_index);
            } else if (channel == 2) {
                AR_FATAL((uintptr_t)&DAT_00591acb, 0x45f, (uintptr_t)&DAT_00591a8c, (uintptr_t)&DAT_00591aa1, (uintptr_t)&DAT_00591ab6);
            }
        }
    }
    sound_play_queued_sound(e);
}

/* phrase from the per-car IPspch bank (voice variants by cop index) */
/* 0x413a80 */
void airadio_play_car_speech(int unused, unsigned int channel, int phrase, Car *car, int car_slot)
{
    unsigned int e[8];
    int bank;
    unsigned int s;
    int *ent;
    int special;

    bank = g_ar_bank[g_ar_car[car_slot].bank].id;
    if (ae_enabled != 0 && DAT_005ccb94[phrase * 2] != -1) {
        ent = &DAT_005ccb94[phrase * 2];
        s = ent[0] + rand_step() % (unsigned int)ent[1];
        e[5] = unused;
        e[6] = 5;
        special = (ent[1] == 0x62);
        if (channel == 0) {
            if (special)
                s = g_ar_car[car_slot].p[0].id;
            e[3] = 0xc000;
            e[2] = 0x40;
            e[1] = 0x73;
            e[0] = s;
        } else {
            if (channel == 2) {
                e[6] = 6;
                e[3] = 0;
                e[2] = 0x40;
                e[0] = s;
            } else {
                switch (car->cop_index % 8) {
                case 0:
                    if (special) s = g_ar_car[car_slot].p[1].id;
                    e[2] = 0x40; e[0] = s; break;
                case 1:
                    e[0] = special ? (unsigned int)g_ar_car[car_slot].p[3].id : s + 0x20;
                    e[2] = 0x40; break;
                case 2:
                    e[0] = special ? (unsigned int)g_ar_car[car_slot].p[2].id : s + 0x10;
                    e[2] = 0x40; break;
                case 3:
                    if (special) s = g_ar_car[car_slot].p[1].id;
                    e[2] = 0x50; e[0] = s; break;
                case 4:
                    e[0] = special ? (unsigned int)g_ar_car[car_slot].p[3].id : s + 0x20;
                    e[2] = 0x50; break;
                case 5:
                    e[0] = special ? (unsigned int)g_ar_car[car_slot].p[2].id : s + 0x10;
                    e[2] = 0x50; break;
                case 6:
                    if (special) s = g_ar_car[car_slot].p[1].id;
                    e[2] = 0x40; e[0] = s; break;
                case 7:
                    e[0] = special ? (unsigned int)g_ar_car[car_slot].p[2].id : s + 0x10;
                    e[2] = 0x40; break;
                }
                e[3] = 0x3fff;
            }
            e[1] = 0x7f;
        }
        e[4] = bank;
        e[7] = (unsigned int)(uintptr_t)car;   /* queue word 7: a tag, only copied (seg162), never read back as a pointer */
        if (bank < 0)
            AR_FATAL_X((uintptr_t)&DAT_00591d38, 0x4ef, (uintptr_t)&DAT_00591cf9, (uintptr_t)&DAT_00591d0e, (uintptr_t)&DAT_00591d23, car_slot);
        sound_play_queued_sound(e);
    }
}

/* cop callout: two phrases picked by team (mode 0 first, otherwise the second) */
/* 0x413da0 */
void airadio_play_cop_callout(Car *car, int mode)
{
    int a, b, phrase;

    a = b = 0;
    if (DAT_005cce24 == 0) {
        a = 3;
        b = 0xb;
    } else if (DAT_005cce24 == 1) {
        a = 4;
        b = 0xc;
    }
    if (mode == 0) {
        if (rand_step() % 100 > 0x32) {
            airadio_play_phrase(0, 0, b, car);
            return;
        }
        if (rand_step() % 100 > 0x32)
            airadio_play_phrase(0, 0, a, car);
        phrase = 0xd;
    } else {
        if (rand_step() % 100 > 0x32 && car != NULL)
            airadio_play_phrase(0, 0, a, car);
        phrase = 10;
    }
    airadio_play_phrase(0, 0, phrase, car);
}

/* cop warning with a cool-down (car->radio_timer); returns whether it was played */
/* 0x413e80 */
int airadio_play_timed_warning(Car *car)
{
    int phrase, ok;

    phrase = 0;
    if (DAT_005cce24 == 0)
        phrase = 0x27;
    else if (DAT_005cce24 == 1)
        phrase = 0x28;
    ok = car->radio_timer <= g_frame_tick;
    if (ok) {
        car->radio_timer = g_frame_tick + 0x78;
        airadio_play_phrase(0, 1, phrase, car);
    }
    return ok;
}

/* 0x413ef0 */
void airadio_play_dispatch_phrase(int phrase)
{
    airadio_play_phrase(0, 0, phrase, NULL);
}

/* 0x413f20 */
void airadio_play_cop_phrase_by_team(Car *car)
{
    int phrase;

    phrase = 0;
    if (DAT_005cce24 == 0)
        phrase = 3;
    else if (DAT_005cce24 == 1)
        phrase = 4;
    airadio_play_phrase(0, 0, phrase, car);
}

/* announce a location {ushort loc, byte kind}; a repeated location of a cop is dropped (loc[0] = 0xffff) */
/* 0x413f90 */
void airadio_play_location_report(unsigned int channel, unsigned short *loc, Car *car)
{
    int a, b;
    int idx;

    if (loc[0] != 0xffff && (channel != 2 || g_track < 10)) {
        if (channel == 1 && car != NULL) {
            idx = car->cop_index * 4;
            if (loc[0] == *(unsigned short *)(&(&g_ar_lastloc)[idx]) && (char)loc[1] == (char)(&g_ar_lastloc)[idx + 2]) {
                loc[0] = 0xffff;
                return;
            }
            *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = loc[0];
            (&g_ar_lastloc)[car->cop_index * 4 + 2] = (unsigned char)loc[1];
        } else if (channel == 2) {
            DAT_005cce20 = loc[0];
            DAT_005cce22 = (unsigned char)loc[1];
        }
        if (g_aicar_track_flag == 1 && airadio_is_alt_track_mode(1) == 0) {
            a = 0x8a;
            b = 0x8b;
        } else {
            a = 0x10;
            b = 0xf;
        }
        switch ((char)loc[1]) {
        case 2:
        case 6:
            airadio_play_phrase(0, channel, a, car);
            break;
        case 3:
        case 4:
        case 5:
        case 7:
        case 8:
        case 9:
            airadio_play_phrase(0, channel, b, car);
        }
        airadio_play_phrase(1, channel, (int)(short)(loc[0] & 0xff), car);
    }
}

/* speed report of target_car (speed in the unit set in DAT_007c3dc0) */
/* 0x4140e0 */
void airadio_play_speed_report(unsigned int channel, Car *target_car, Car *car)
{
    CC_F32 double v;
    int mph, phrase;

    if (target_car == NULL)
        return;
    if (airadio_is_alt_track_mode(1) != 0) {
        v = ((Car *)target_car)->abs_speed;   /* widened float compared with double constants */
        if (v > DAT_00591d78)
            phrase = 0x44;
        else if (v > DAT_00591d80)
            phrase = 0x43;
        else if (v > DAT_00591d88)
            phrase = 0x42;
        else if (v > DAT_00591d90)
            phrase = 0x41;
        else
            return;
        airadio_play_phrase(0, channel, phrase, car);
        return;
    }
    if (rs_cam_cfg == 2 || rs_cam_cfg == 3 || (rs_cam_cfg == 4 && g_lang != 0))
        mph = (int)(((Car *)target_car)->abs_speed * DAT_00591d98);
    else
        mph = (int)(((Car *)target_car)->abs_speed * DAT_00591d9c);
    if (mph > 0x118) phrase = 0x85;
    else if (mph > 0x104) phrase = 0x84;
    else if (mph > 0xf0) phrase = 0x83;
    else if (mph > 0xdc) phrase = 0x82;
    else if (mph > 200) phrase = 0x81;
    else if (mph > 0xb4) phrase = 0x80;
    else if (mph > 0xa0) phrase = 0x7f;
    else if (mph > 0x8c) phrase = 0x7e;
    else if (mph > 0x78) phrase = 0x7d;
    else if (mph > 100) phrase = 0x7c;
    else return;
    airadio_play_phrase(0, channel, phrase, car);
}

/* reset the per-car banks, load them, pick the team / voices / phrase table for the session */
/* 0x414370 */
void airadio_init_session(void)
{
    int i, k;
    int *voices;

    for (i = 0; i < 0x10; i++) {
        g_ar_car[i].bank = -1;
        for (k = 0; k < 4; k++) {
            g_ar_car[i].p[k].id = -1;
            DPTR(void *, g_ar_car[i].p[k].buf) = NULL;
        }
    }
    airadio_load_all_car_speech();
    switch (g_track) {
    case 0:
    case 2:
    case 3:
    case 6:
        DAT_005ace24 = 2;
        DAT_005cce24 = 0;
        voices = (&g_ar_voices_0);
        break;
    case 1:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
        DAT_005cce24 = 1;
        DAT_005ace24 = (rand_step() % 100 < 0x33);
        voices = (&g_ar_voices_alt);
        break;
    case 10:
    case 0xb:
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x11:
        DAT_005ace24 = 2;
        DAT_005cce24 = 0;
        if (g_lang == 0)
            voices = (&g_ar_voices_0);
        else
            voices = (&g_ar_voices_1);
        break;
    default:
        DAT_005cce24 = 1;
        DAT_005ace24 = (rand_step() % 100 < 0x33);
        voices = (&g_ar_voices_alt);
    }
    g_rand_prod = g_lcg_state * g_rand_mult;
    g_lcg_state = g_rand_prod & 0xffff;
    DAT_005ccdfc = ((((g_rand_prod & 0xffff00) >> 8) * 100) >> 16) & 3;
    for (i = 0; i < g_num_cops; i++)
        (&g_ar_voice)[i] = voices[(i + DAT_005ccdfc) % 8];
    racesnd_load_cop_speech_banks(DAT_005cce24);
    if (aitrack_track_is_10_to_18() == 0)
        DAT_005ccb94 = &DAT_005ac940;
    else
        DAT_005ccb94 = &DAT_005ac5f0;
}

/* clear the last-location table, enable the radio and name the cop racers "<text>%d" */
/* 0x414590 */
void airadio_reset_and_name_racers(void)
{
    int i;
    Car *car;

    for (i = 0; i < 8; i++)
        *(unsigned short *)(&(&g_ar_lastloc)[i * 4]) = 0xffff;
    DAT_005ace20 = 1;
    sound_clear_mute_flag();
    for (i = 0; i < g_num_cops; i++) {
        car = g_car_ptrs_cops[i];
        if ((car->flags & 4) == 0)
            sprintf(car->setup->name, "%s%d", text_get(0x739), (&g_ar_voice)[i]);
    }
}

/* free the per-car speech samples; returns 15 (last loop index, left in EAX) */
/* 0x414640 */
int airadio_free_car_speech_banks(void)
{
    int i, k;

    for (i = 0; i < 0x10; i++) {
        if (g_ar_car[i].bank != -1) {
            for (k = 0; k < 4; k++) {
                if (DPTR(void *, g_ar_car[i].p[k].buf) != NULL) {
                    g_ar_car[i].p[k].id = -1;
                    mem_free(DPTR(void *, g_ar_car[i].p[k].buf));
                    DPTR(void *, g_ar_car[i].p[k].buf) = NULL;
                }
            }
        }
    }
    return i - 1;
}

/* 0x414710 */
void airadio_cop_start_announce(Car *car)
{
    if (airadio_is_alt_track_mode(1) == 0) {
        airadio_play_dispatch_phrase(0);
        airadio_play_car_speech(0, 0, 0x76, NULL, car->car_id);
        airadio_play_random_pitch_sfx(0, 0, 0);
    }
}

/* cop event 4: pursuit started */
/* 0x414760 */
void airadio_cop_event_4(Car *car)
{
    int loc;
    int alt;
    unsigned int r;
    int phrase, id;

    if (airadio_is_alt_track_mode(1) == 0) {
        if (g_lap_mode == 1 && *(int *)((char *)car->target->cop_group + 0x2c) < 0x40000001) {
            *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
            airadio_play_car_speech(0, 1, 0x23, car, car->target->car_id);
            loc = aitrack_lookup_section_ahead(car);
            airadio_play_location_report(1, (unsigned short *)&loc, car);
            airadio_play_random_pitch_sfx(0, 1, car);
            airadio_play_dispatch_phrase(0);
            if (rand_step() % 100 < 0x33) {
                airadio_play_cop_phrase_by_team(car);
                id = car->target->car_id;
                phrase = 0x26;
            } else {
                id = car->target->car_id;
                phrase = 0x76;
            }
            airadio_play_car_speech(0, 0, phrase, car, id);
            if (rand_step() % 100 > 0x32)
                airadio_play_location_report(0, (unsigned short *)&loc, car);
        } else {
            alt = (rand_step() % 100 > 0x32);
            *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
            airadio_play_timed_warning(car);
            if (alt == 0) {
                id = car->target->car_id;
                phrase = 0x23;
            } else {
                id = car->target->car_id;
                phrase = 0x75;
            }
            airadio_play_car_speech(0, 1, phrase, car, id);
            loc = aitrack_lookup_section_ahead(car);
            airadio_play_location_report(1, (unsigned short *)&loc, car);
            if (rand_step() % 100 > 0x1e)
                airadio_play_speed_report(1, car->target, car);
            if (alt != 0) {
                r = rand_step();
                if (r % 100 > 0x3c) {
                    if (rand_step() % 100 < 0x33)
                        phrase = 0x8c;
                    else
                        phrase = 0x77;
                    airadio_play_phrase(0, 1, phrase, car);
                }
            }
            airadio_play_random_pitch_sfx(0, 1, car);
            airadio_play_dispatch_phrase(0);
            if (alt == 0 && rand_step() % 100 < 0x33) {
                airadio_play_cop_phrase_by_team(car);
                id = car->target->car_id;
                phrase = 0x26;
            } else {
                id = car->target->car_id;
                phrase = 0x76;
            }
            airadio_play_car_speech(0, 0, phrase, car, id);
            if (rand_step() % 100 > 0x32)
                airadio_play_location_report(0, (unsigned short *)&loc, car);
        }
    } else {
        *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
        airadio_play_timed_warning(car);
        airadio_play_car_speech(0, 1, 0x23, car, car->target->car_id);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        if (rand_step() % 100 > 0x1e)
            airadio_play_speed_report(1, car->target, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_dispatch_phrase(0);
        airadio_play_cop_phrase_by_team(car);
        airadio_play_car_speech(0, 0, 0x26, car, car->target->car_id);
        if (rand_step() % 100 > 0x32)
            airadio_play_location_report(0, (unsigned short *)&loc, car);
    }
    airadio_play_random_pitch_sfx(0, 0, car);
}

/* 0x414b30 */
void airadio_cop_event_6(Car *car)
{
    int loc, phrase, id;

    if (g_snd_qcount + 4 < 0xe) {
        *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
        airadio_play_timed_warning(car);
        airadio_play_car_speech(0, 1, 0x24, car, car->target->car_id);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        if (g_snd_qcount + 3 < 0xe) {
            airadio_play_dispatch_phrase(1);
            airadio_play_cop_phrase_by_team(car);
            if (airadio_is_alt_track_mode(1) == 0) {
                id = car->target->car_id;
                phrase = 0x7b;
            } else {
                id = car->target->car_id;
                phrase = 0x26;
            }
            airadio_play_car_speech(0, 0, phrase, car, id);
            if (rand_step() % 100 > 0x32)
                airadio_play_location_report(0, (unsigned short *)&loc, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
        airadio_play_random_pitch_sfx(0, 0, car);
    }
}

/* 0x414c70 */
void airadio_cop_event_7(Car *car)
{
    int id, phrase;

    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        if (airadio_is_alt_track_mode(1) == 0) {
            if (rand_step() % 100 < 0x33) {
                airadio_play_phrase(0, 1, 0x7a, car);
                id = car->target->car_id;
                if (rand_step() % 100 < 0x33)
                    phrase = 0x79;
                else
                    phrase = 0x78;
                airadio_play_car_speech(0, 1, phrase, car, id);
            } else {
                airadio_play_phrase(0, 1, 0x29, car);
            }
        } else {
            airadio_play_phrase(0, 1, 0x29, car);
        }
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_cop_callout(car, 10);
        airadio_play_random_pitch_sfx(0, 0, car);
    }
}

/* 0x414d80 */
void airadio_cop_event_5(Car *car)
{
    int loc, phrase, id;
    unsigned int r;

    r = rand_step();
    r = r % 100;
    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x2a, car);
        airadio_play_car_speech(0, 1, 0x24, car, car->target->car_id);
        if ((int)r < 0x33) {
            airadio_play_speed_report(1, car->target, car);
        } else {
            loc = aitrack_lookup_section_ahead(car);
            airadio_play_location_report(1, (unsigned short *)&loc, car);
        }
        airadio_play_random_pitch_sfx(0, 1, car);
        if (g_snd_qcount + 3 < 0xe && rand_step() % 100 > 0x32) {
            airadio_play_dispatch_phrase(1);
            airadio_play_cop_phrase_by_team(car);
            if (airadio_is_alt_track_mode(1) == 0) {
                id = car->target->car_id;
                phrase = 0x7b;
            } else {
                id = car->target->car_id;
                phrase = 0x26;
            }
            airadio_play_car_speech(0, 0, phrase, car, id);
            if ((int)r > 0x32)
                airadio_play_location_report(0, (unsigned short *)&loc, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
        airadio_play_random_pitch_sfx(0, 0, car);
    }
}

/* 0x414f00 */
void airadio_cop_event_0xb(Car *car)
{
    int phrase;

    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        if ((car->target->flags & 1) == 0 || car->target->race_state != 4)
            phrase = 0x2d;
        else
            phrase = 0x2e;
        airadio_play_phrase(0, 1, phrase, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_cop_callout(car, 1);
        airadio_play_random_pitch_sfx(0, 0, car);
    }
}

/* 0x414fa0 */
void airadio_cop_event_0x18(Car *car)
{
    int loc;

    if (g_snd_qcount + 4 < 0xe) {
        airadio_play_timed_warning(car);
        airadio_play_phrase(0, 1, 0x2b, car);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        if (g_snd_qcount + 4 < 0xe) {
            airadio_play_dispatch_phrase(2);
            airadio_play_cop_phrase_by_team(car);
            airadio_play_phrase(0, 0, 0x2c, car);
            airadio_play_location_report(0, (unsigned short *)&loc, car);
            airadio_play_random_pitch_sfx(0, 0, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
    }
}

/* cop event 3: `unused` is really the cop car, `car` its target */
/* 0x415070 */
void airadio_cop_event_3(Car *unused, Car *car)
{
    unsigned int rec;
    int node;

    if (g_snd_qcount + 2 < 0xe) {
        *(unsigned short *)(&(&g_ar_lastloc)[unused->cop_index * 4]) = 0xffff;
        airadio_play_timed_warning(unused);
        airadio_play_car_speech(0, 1, 0x25, unused, car->car_id);
        node = *(int *)((char *)unused + 0xf8);
        rec = *(unsigned int *)(g_aicar_section_table + node * 4);   /* {ushort loc, byte kind, byte x} */
        airadio_play_location_report(1, (unsigned short *)&rec, unused);
        airadio_play_random_pitch_sfx(0, 1, unused);
        airadio_play_cop_callout(unused, 1);
        airadio_play_random_pitch_sfx(0, 0, unused);
    }
}

/* 0x415140 */
void airadio_cop_event_unused(Car *car)
{
    int loc;

    if (airadio_is_alt_track_mode(1) != 0) {
        if (airadio_is_alt_track_mode(1) == 0 && g_snd_qcount + 4 < 0xe) {
            if (airadio_play_timed_warning(car) != 0)
                airadio_play_cop_callout(car, 0);
            airadio_play_phrase(0, 1, 0x4a, car);
            loc = aitrack_lookup_section_ahead(car);
            airadio_play_location_report(1, (unsigned short *)&loc, car);
            airadio_play_random_pitch_sfx(0, 1, car);
            airadio_play_cop_callout(car, 1);
        }
    }
}

/* 0x4151f0 */
void airadio_cop_event_1(Car *car)
{
    int loc;

    if (airadio_is_alt_track_mode(1) == 0 && g_snd_qcount + 4 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x2f, car);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_cop_callout(car, 1);
    }
}

/* 0x415280 */
void airadio_cop_event_0xf(Car *car)
{
    unsigned int rec;
    int node;

    if (airadio_is_alt_track_mode(1) == 0 && g_snd_qcount + 4 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_phrase(0, 1, 0x8f, car);
        node = *(int *)((char *)car + 0xf8);
        rec = *(unsigned int *)(g_aicar_section_table + node * 4);
        airadio_play_location_report(1, (unsigned short *)&rec, car);
        if (rand_step() % 100 > 0x32)
            airadio_play_phrase(0, 1, 0x8e, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_cop_callout(car, 1);
    }
}

/* 0x415360 */
void airadio_cop_event_default(Car *a, Car *b)
{
    (void)a; (void)b;
}

/* 0x415390 */
void airadio_cop_event_9(Car *car)
{
    (void)car;
}

/* 0x4153b0 */
void airadio_cop_event_10(Car *car)
{
    (void)car;
}

/* helicopter announces the suspect location; returns the alt-mode flag when set, else the car */
/* 0x4153d0 */
uintptr_t airadio_announce_suspect_location(Car *car)
{
    int loc, alt, a, phrase;

    a = 0;
    if (DAT_005cce24 == 0)
        a = 8;
    else if (DAT_005cce24 == 1)
        a = 7;
    alt = airadio_is_alt_track_mode(0);
    if (alt != 0)
        return alt;
    if (g_snd_qcount + 4 < 0xe) {
        airadio_play_phrase(0, 0, 5, NULL);
        phrase = a;
        if (rand_step() % 100 < 0x33)
            phrase = 6;
        airadio_play_phrase(0, 0, phrase, NULL);
        airadio_play_phrase(0, 0, 0x4d, NULL);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(0, (unsigned short *)&loc, NULL);
        airadio_play_helicopter_phrase(0x65, 0);
        if (rand_step() % 100 > 0x32)
            airadio_play_helicopter_phrase(0x52, 0);
        airadio_play_random_pitch_sfx(0, 2, 0);
    }
    return (uintptr_t)car;      /* the original returns the car pointer in EAX; no caller uses it */
}

/* 0x4154e0 */
void airadio_cop_event_0x1c(int flag, Car *car)
{
    if (flag == 0 && rand_step() % 100 > 0x32 && airadio_is_alt_track_mode(0) != 0)
        return;
    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x3b, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        if (flag == 0) {
            if (g_snd_qcount + 2 < 0xe) {
                airadio_play_cop_phrase_by_team(car);
                airadio_play_phrase(0, 0, 0x45, car);
                airadio_play_random_pitch_sfx(0, 0, car);
                return;
            }
            airadio_play_cop_callout(car, 1);
        } else if (g_snd_qcount + 2 < 0xe) {
            airadio_play_cop_phrase_by_team(car);
            airadio_play_phrase(0, 0, 0x3a, car);
            airadio_play_random_pitch_sfx(0, 0, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
    }
}

/* 0x4155f0 */
void airadio_cop_event_0x1b(int flag, Car *car)
{
    if (flag == 0 && rand_step() % 100 > 0x32 && airadio_is_alt_track_mode(0) != 0)
        return;
    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x36, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        if (flag == 0) {
            airadio_play_cop_callout(car, 1);
        } else if (g_snd_qcount + 2 < 0xe) {
            airadio_play_cop_phrase_by_team(car);
            airadio_play_phrase(0, 0, 0x32, car);
            airadio_play_random_pitch_sfx(0, 0, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
    }
}

/* 0x4156d0 */
void airadio_cop_event_0x10(Car *car, int arg)
{
    int loc, phrase;

    if (g_snd_qcount + 4 < 0xe) {
        *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        if (arg == 0)
            phrase = 0x38;
        else if (arg == 1)
            phrase = 0x37;
        else
            phrase = 0x39;
        airadio_play_phrase(0, 1, phrase, car);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        if (g_snd_qcount + 3 < 0xe) {
            airadio_play_dispatch_phrase(0);
            if (arg == 0)
                phrase = 0x34;
            else if (arg == 1)
                phrase = 0x33;
            else
                phrase = 0x35;
            airadio_play_phrase(0, 0, phrase, car);
            airadio_play_random_pitch_sfx(0, 0, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
    }
}

/* 0x4157e0 */
void airadio_cop_event_0x13(Car *car)
{
    int loc;

    if (g_snd_qcount + 4 < 0xe) {
        *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x3d, car);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        if (g_snd_qcount + 3 < 0xe) {
            airadio_play_dispatch_phrase(0);
            airadio_play_phrase(0, 0, 0x3c, car);
            if (rand_step() % 100 > 0x32)
                airadio_play_location_report(0, (unsigned short *)&loc, car);
            airadio_play_random_pitch_sfx(0, 0, car);
        } else {
            airadio_play_cop_callout(car, 1);
        }
    }
}

/* 0x4158d0 */
void airadio_cop_event_0(Car *car)
{
    int loc;

    if (g_snd_qcount + 4 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x31, car);
        if (rand_step() % 100 > 0x32) {
            airadio_play_phrase(0, 1, 0x30, car);
            loc = aitrack_lookup_section_ahead(car);
            airadio_play_location_report(1, (unsigned short *)&loc, car);
            airadio_play_random_pitch_sfx(0, 1, car);
        }
    }
}

/* cop event 0x19: two cops collided (stops the radio, per-voice phrases for both) */
/* 0x415970 */
void airadio_cop_event_0x19(Car *car, Car *other)
{
    int base, loc;

    base = 0;
    if (DAT_005cce24 == 0)
        base = DAT_005ccdfc + 0x19;
    else if (DAT_005cce24 == 1)
        base = DAT_005ccdfc + 0x11;
    sound_stop_channel_sounds(0);
    if (airadio_is_alt_track_mode(1) != 0) {
        airadio_play_phrase(0, 1, base + other->cop_index, car);
        airadio_play_phrase(0, 1, 0x22, car);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_phrase(0, 1, base + car->cop_index, other);
        airadio_play_phrase(0, 1, 0x21, other);
        return;
    }
    airadio_play_phrase(0, 1, base + car->cop_index, car);
    airadio_play_phrase(0, 1, DAT_005ccdfc + other->cop_index + 0x6c, car);
    airadio_play_phrase(0, 1, 0x22, car);
    loc = aitrack_lookup_section_ahead(car);
    airadio_play_location_report(1, (unsigned short *)&loc, car);
    airadio_play_random_pitch_sfx(0, 1, car);
    airadio_play_phrase(0, 1, base + car->cop_index, other);
    airadio_play_phrase(0, 1, 0x21, other);
    airadio_play_phrase(0, 1, 0x74, other);
}

/* 0x415b30 */
void airadio_cop_event_0xe(Car *car)
{
    int loc;

    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x3e, car);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        airadio_play_random_pitch_sfx(0, 1, car);
    }
}

/* 0x415bb0 */
void airadio_cop_event_0x11(Car *car)
{
    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        airadio_play_phrase(0, 1, 0x3f, car);
        airadio_play_random_pitch_sfx(0, 1, car);
    }
}

/* 0x415c10 */
void airadio_cop_event_0x14(Car *car)
{
    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_play_timed_warning(car) != 0)
            airadio_play_cop_callout(car, 0);
        if (airadio_is_alt_track_mode(1) == 0) {
            if (rand_step() % 100 < 0x33)
                airadio_play_car_speech(0, 1, 0x89, car, car->target->car_id);
            else
                airadio_play_phrase(0, 1, 0x40, car);
        } else {
            airadio_play_phrase(0, 1, 0x40, car);
        }
        airadio_play_random_pitch_sfx(0, 1, car);
    }
}

/* player event 0: helicopter + dispatch phrases; returns its argument */
/* 0x415cd0 */
void *airadio_player_event_0(void *a)
{
    int phrase;

    phrase = 0;
    if (DAT_005cce24 == 0)
        phrase = 0x4f;
    else if (DAT_005cce24 == 1)
        phrase = 0x4e;
    if (g_snd_qcount < 0xe) {
        airadio_play_helicopter_phrase(phrase, a);
        if (airadio_is_alt_track_mode(0) == 0)
            airadio_play_phrase(0, 0, 0xe, NULL);
        airadio_play_helicopter_phrase(0x50, a);
        airadio_play_random_pitch_sfx(0, 2, 0);
    }
    return a;
}

/* 0x415d60 */
void airadio_player_event_1(void)
{
    if (g_snd_qcount + 1 < 0xe) {
        airadio_play_helicopter_phrase(0x51, 0);
        airadio_play_random_pitch_sfx(0, 2, 0);
    }
    if (g_snd_qcount + 2 < 0xe && airadio_is_alt_track_mode(0) == 0) {
        airadio_play_dispatch_phrase(0);
        airadio_play_phrase(0, 0, 0x4c, NULL);
        airadio_play_random_pitch_sfx(0, 0, 0);
    }
}

/* 0x415e00 */
void *airadio_player_event_2(void *a)
{
    return a;
}

/* 0x415e20 */
void *airadio_player_event_3(void *a)
{
    return a;
}

/* 0x415e40 */
Car *airadio_player_event_4(void *a, Car *b)
{
    (void)a;
    return b;
}

/* player event 5: a = helicopter-like object (its +0x29c points at the target car), b = car */
/* 0x415e70 */
void airadio_player_event_5(void *a, Car *b)
{
    int phrase, id;
    unsigned int loc;
    int team_phrase;

    team_phrase = 0;
    if (DAT_005cce24 == 0)
        team_phrase = 0x4f;
    else if (DAT_005cce24 == 1)
        team_phrase = 0x4e;
    if (g_snd_qcount + 3 < 0xe) {
        airadio_play_helicopter_phrase(team_phrase, 0);
        if (airadio_is_alt_track_mode(1) == 0) {
            if (rand_step() % 100 < 0x33) {
                id = (*(Car **)PSLOT_DATA((char *)a + 0x29c))->car_id;    /* heli +0x29c: its target (the copter is in the data block) */
                if (rand_step() % 100 < 0x33)
                    phrase = 0x86;
                else
                    phrase = 0x88;
                airadio_play_car_speech(0, 2, phrase, NULL, id);
            } else {
                airadio_play_helicopter_phrase(0x58, 0);
            }
        } else {
            airadio_play_helicopter_phrase(0x58, 0);
        }
        loc = aitrack_lookup_section_ahead(b);
        if ((short)(unsigned short)loc > 0xf && (short)(unsigned short)loc < 0x20)
            loc = (loc & 0xffff0000u) | (unsigned short)((unsigned short)loc - 0x10);
        airadio_play_location_report(2, (unsigned short *)&loc, b);
        airadio_play_random_pitch_sfx(0, 2, 0);
        if (g_snd_qcount + 2 < 0xe && airadio_is_alt_track_mode(0) == 0) {
            airadio_play_dispatch_phrase(0);
            airadio_play_phrase(0, 0, 0x4b, NULL);
            airadio_play_location_report(0, (unsigned short *)&loc, NULL);
        } else {
            airadio_play_cop_callout(0, 1);
        }
        airadio_play_random_pitch_sfx(0, 0, 0);
    }
}

/* player event 6 (also run by event 7); returns b */
/* 0x415fe0 */
Car *airadio_player_event_6(void *a, Car *b)
{
    int loc;

    if (g_snd_qcount + 3 < 0xe) {
        if (airadio_is_alt_track_mode(1) == 0) {
            if (rand_step() % 100 < 0x33)
                airadio_play_car_speech(0, 2, 0x87, NULL, (*(Car **)PSLOT_DATA((char *)a + 0x29c))->car_id);
            else
                airadio_play_helicopter_phrase(0x57, 0);
        } else {
            airadio_play_helicopter_phrase(0x57, 0);
        }
        loc = aitrack_lookup_section_ahead(b);
        airadio_play_location_report(2, (unsigned short *)&loc, b);
        airadio_play_random_pitch_sfx(0, 2, 0);
        airadio_play_cop_callout(0, 1);
        airadio_play_random_pitch_sfx(0, 0, 0);
    }
    return b;
}

/* 0x4160c0 */
Car *airadio_player_event_7(void *a, Car *b)
{
    airadio_player_event_6(a, b);
    return b;
}

/* 0x416100 */
void airadio_player_event_8(void *a, Car *b)
{
    (void)a; (void)b;
    if (g_snd_qcount + 1 < 0xe) {
        airadio_play_helicopter_phrase(0x58, 0);
        airadio_play_random_pitch_sfx(0, 2, 0);
    }
}

/* helicopter reports for racer events 1..0x12 (speed bands for event 0xe) */
/* 0x4161a0 */
void airadio_play_racer_event_speech(void *a, Car *car, int event)
{
    int team_phrase, loc, mph, phrase;

    team_phrase = 0;
    if (DAT_005cce24 == 0)
        team_phrase = 0x4f;
    else if (DAT_005cce24 == 1)
        team_phrase = 0x4e;
    if (g_snd_qcount + 2 >= 0xe)
        return;
    switch (event) {
    default:
        return;
    case 1:
        if (airadio_is_alt_track_mode(2) != 0)
            return;
        loc = aitrack_lookup_section_ahead(car);
        if (DAT_0087ee68 != 0)
            return;
        if ((short)(unsigned short)loc % 0x10 == (int)(short)DAT_005cce20 % 0x10)
            return;
        airadio_play_helicopter_phrase(0x66, a);
        airadio_play_location_report(2, (unsigned short *)&loc, car);
        return;
    case 7:
        airadio_play_helicopter_phrase(team_phrase, a);
        airadio_play_helicopter_phrase(0x54, a);
        return;
    case 8:
        airadio_play_helicopter_phrase(team_phrase, a);
        airadio_play_helicopter_phrase(0x55, a);
        return;
    case 10:
        airadio_play_helicopter_phrase(team_phrase, a);
        airadio_play_helicopter_phrase(0x67, a);
        return;
    case 0xb:
        airadio_play_helicopter_phrase(team_phrase, a);
        airadio_play_helicopter_phrase(0x68, a);
        return;
    case 0xd:
        airadio_play_helicopter_phrase(team_phrase, a);
        airadio_play_helicopter_phrase(0x69, a);
        return;
    case 0xe:
        break;
    case 0xf:
        airadio_play_helicopter_phrase(0x57, a);
        return;
    case 0x10:
        airadio_play_helicopter_phrase(0x59, a);
        return;
    case 0x11:
        airadio_play_helicopter_phrase(0x5a, a);
        return;
    case 0x12:
        airadio_play_helicopter_phrase(team_phrase, a);
        airadio_play_helicopter_phrase(0x57, a);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(2, (unsigned short *)&loc, car);
        return;
    }
    if (rs_cam_cfg == 2 || rs_cam_cfg == 3 || (rs_cam_cfg == 4 && g_lang != 0))
        mph = (int)(car->abs_speed * DAT_00591da8);
    else
        mph = (int)(car->abs_speed * DAT_00591dac);
    if (mph > 0x118) phrase = 100;
    else if (mph > 0x104) phrase = 99;
    else if (mph > 0xf0) phrase = 0x62;
    else if (mph > 0xdc) phrase = 0x61;
    else if (mph > 200) phrase = 0x60;
    else if (mph > 0xb4) phrase = 0x5f;
    else if (mph > 0xa0) phrase = 0x5e;
    else if (mph > 0x8c) phrase = 0x5d;
    else if (mph > 0x78) phrase = 0x5c;
    else if (mph > 100) phrase = 0x5b;
    else return;
    airadio_play_helicopter_phrase(phrase, a);
}

/* 0x4164c0 */
void airadio_noop_stub_a(int a, int b)
{
    (void)a; (void)b;
}

/* 0x4164f0 */
void airadio_player_event_9(void *a, Car *b)
{
    (void)a; (void)b;
}

/* 0x416520 */
void airadio_player_event_10(void *a, Car *b)
{
    (void)a; (void)b;
}

/* 0x416550 */
void airadio_play_two_sfx(int a)
{
    (void)a;
    airadio_play_random_pitch_sfx(0, 0, 0);
    airadio_play_random_pitch_sfx(0, 2, 0);
}

/* random chatter for a cop (called now and then by the cop AI) */
/* 0x416590 */
void airadio_play_random_chatter(Car *car)
{
    int loc, a, phrase;

    a = 0;
    if (DAT_005cce24 == 0)
        a = 8;
    else if (DAT_005cce24 == 1)
        a = 7;
    if (airadio_is_alt_track_mode(0) != 0)
        return;
    *(unsigned short *)(&(&g_ar_lastloc)[car->cop_index * 4]) = 0xffff;
    if (car->cop_group != NULL && rand_step() % 100 > 0x32) {
        airadio_play_cop_phrase_by_team(car);
        if (rand_step() % 100 > 0x32) {
            phrase = a;
            if (rand_step() % 100 < 0x33)
                phrase = 6;
            airadio_play_phrase(0, 0, phrase, car);
        }
        airadio_play_phrase(0, 0, 0x48, car);
        airadio_play_fixed_sfx_0x38(0, 1, car);
        airadio_play_car_speech(0, 1, 0x23, car, car->target->car_id);
        loc = aitrack_lookup_section_ahead(car);
        airadio_play_location_report(1, (unsigned short *)&loc, car);
        if (rand_step() % 100 < 0x33) {
            if (airadio_is_alt_track_mode(1) == 0)
                airadio_play_phrase(0, 1, 0x8e, car);
        } else {
            airadio_play_speed_report(1, car->target, car);
        }
        airadio_play_random_pitch_sfx(0, 1, car);
        airadio_play_cop_callout(car, 1);
        if (rand_step() % 100 > 0x32)
            airadio_play_phrase(0, 0, 0x49, car);
        airadio_play_random_pitch_sfx(0, 0, car);
        return;
    }
    if (rand_step() % 100 < 0x33 && airadio_is_alt_track_mode(1) == 0) {
        airadio_play_cop_phrase_by_team(car);
        if (rand_step() % 100 > 0x32) {
            phrase = a;
            if (rand_step() % 100 < 0x33)
                phrase = 6;
            airadio_play_phrase(0, 0, phrase, car);
        }
        airadio_play_phrase(0, 0, 0x48, car);
        airadio_play_fixed_sfx_0x38(0, 1, car);
        airadio_play_phrase(0, 1, 0x6b, car);
    } else {
        airadio_play_cop_phrase_by_team(car);
        if (rand_step() % 100 > 0x32) {
            phrase = a;
            if (rand_step() % 100 < 0x33)
                phrase = 6;
            airadio_play_phrase(0, 0, phrase, car);
        }
        airadio_play_phrase(0, 0, 0x47, car);
        airadio_play_fixed_sfx_0x38(0, 1, car);
        if (airadio_is_alt_track_mode(1) == 0 && g_lang == 0)
            airadio_play_phrase(0, 1, 0x8d, car);
    }
    loc = aitrack_lookup_section_ahead(car);
    airadio_play_location_report(1, (unsigned short *)&loc, car);
    airadio_play_random_pitch_sfx(0, 1, car);
}
