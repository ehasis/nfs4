/* seg019: audioeng.c, per-player engine sound state (rpm/throttle layered loops) and its mixer callback. */
#include "nfs4.h"
#include <string.h>
#include <stdio.h>

/* one engine voice entry (stride 12) of the engine state */
typedef struct AEVoice {
    signed char vol;        /* +0x1c current volume of the voice */
    signed char pitch;      /* +0x1d */
    short bend;             /* +0x1e */
    short pan;              /* +0x20 */
    short pad;
    int handle;             /* +0x24 sound handle, -1 = none */
} AEVoice;

/* 0x1ac byte engine sound state of one player */
typedef struct AEState {
    unsigned char bank;     /* +0x00 sfx bank id */
    unsigned char pad1[3];
    int volume;             /* +0x04 */
    int throttle;           /* +0x08 0..0x7f, below 4 = 0 */
    short bend;             /* +0x0c */
    short pan_l;            /* +0x0e */
    short pan_r;            /* +0x10 */
    unsigned char pitch;    /* +0x12 */
    signed char nlayers;    /* +0x13 */
    short rpm_prev;         /* +0x14 */
    unsigned short rpm;     /* +0x16 */
    short rpm_idx;          /* +0x18 table index used by the mixer */
    short pad2;
    AEVoice voice[16];      /* +0x1c */
    AEVoice voice2[16];     /* +0xdc, only freed/initialised here */
    unsigned char flag[16]; /* +0x19c */
} AEState;


/* parameters of snd_play_sound (filled by snd_init_play_params) */
typedef struct AEPlay {
    int sound;
    unsigned char bank, v5, v6, v7, v8, pitch, v10, flag;
    short bend;
    short pad;
    short pan;
    short pan2;
} AEPlay;

/* the original's assert-style __FILE__ basename, then fatal_error("AMF=%d %s(%d) ") */
#define AE_FATAL(code, line) do { \
        char *file_; \
        if (strrchr("\\nfs4\\game\\audioeng.c", '\\') != NULL) \
            file_ = strrchr("\\nfs4\\game\\audioeng.c", '\\') + 1; \
        else \
            file_ = "\\nfs4\\game\\audioeng.c"; \
        fatal_error("AMF=%d %s(%d) ", code, file_, line); } while (0)

/* sets the engine state of a player from the physics values (volume, rpm index, throttle, pans, doppler pitch) */
/* 0x42f190 */
void audioeng_set_params(unsigned int volume, unsigned short rpm, int throttle, int dist_sq,
                         int approach, unsigned short pan, int doppler, int player)
{
    AEState *st;
    int t, sh;
    int pitch_gain;

    if ((((AEState * *)&g_audioeng_state))[player] == 0)
        return;
    if (g_conntype == 1) {
        if (player == 0)
            pan = 0x3fff;
        else
            pan = 0xc000;
    }
    st = (((AEState * *)&g_audioeng_state))[player];
    st->rpm = rpm;
    st->bend = (short)(approach >> 4);
    t = (throttle >> 5) + throttle;
    if (t > 0x7f)
        t = 0x7f;
    st = (((AEState * *)&g_audioeng_state))[player];
    st->throttle = t;
    if (st->throttle < 4)
        st->throttle = 0;
    if (dist_sq != 0) {
        sh = doppler < 0 ? 0xb : 0xa;
        pitch_gain = (doppler >> sh) + 0x2c;
        (((AEState * *)&g_audioeng_state))[player]->pitch = (unsigned char)pitch_gain;
        (((AEState * *)&g_audioeng_state))[player]->pan_l = pan;
        t = 0x3fff - (dist_sq << 9);
        if (t < 0)
            t = 0;
        (((AEState * *)&g_audioeng_state))[player]->pan_r = (short)t;
    } else {
        (((AEState * *)&g_audioeng_state))[player]->pitch = 0x1e;
        (((AEState * *)&g_audioeng_state))[player]->pan_l = (g_conntype == 1) ? pan : 0;
        (((AEState * *)&g_audioeng_state))[player]->pan_r = 0x3fff;
    }
    st = (((AEState * *)&g_audioeng_state))[player];
    if (st->pitch >= 0x7f)
        st->pitch = 0x7f;
    (((AEState * *)&g_audioeng_state))[player]->volume = (int)volume;
}

/* timer callback: ramps the volume/pan/pitch/bend of every engine layer voice towards the target,
   starting voices on demand and stopping silent ones. A null state of player 0 stops the whole loop. */
/* 0x42f350 */
void audioeng_mix_callback(void)
{
    int player, i, half, idx, cvol, vol, ctl, newv;
    unsigned char *tbl;
    unsigned char pitch;
    unsigned short pan;
    AEState *st;
    AEVoice *v;
    AEPlay pp;

    for (player = 0; player < 2 && (((AEState * *)&g_audioeng_state))[player] != 0; player++) {
        st = (((AEState * *)&g_audioeng_state))[player];
        st->rpm_prev = (short)st->rpm;
        st->rpm_idx = st->rpm_prev;
        for (i = 0; i < st->nlayers; i++) {
            if (i > 7) {
                half = 1;
                idx = i - 8;
            } else {
                half = 0;
                idx = i;
            }
            tbl = (&ae_tables)[player * 2 + half];
            if ((signed char)tbl[0x20 + idx] < 0)
                continue;
            cvol = *(signed char *)(*(unsigned char **)PSLOT_BUF(tbl, tbl + 0x128 + idx * 4) + st->rpm_idx);
            pitch = (*(unsigned char **)PSLOT_BUF(tbl, tbl + 0x148 + idx * 4))[st->rpm_idx];
            vol = (cvol * st->volume) >> 7;
            vol = ((&ae_gain_tbl)[half == 0 ? 0x7f - st->throttle : st->throttle] * vol) >> 7;
            v = &st->voice[i];
            if (vol == 0) {
                if (v->handle != -1) {
                    snd_stop_voice(v->handle);
                    v->handle = -1;
                }
                continue;
            }
            if (camera_get_mode(player) == 1 || camera_get_mode(player) == 2)
                vol = (vol * 5) >> 2;
            if (vol > 0x7f)
                vol = 0x7f;
            if ((signed char)tbl[0x20 + idx] < 0x40)
                ctl = st->pitch;
            else
                ctl = (0x7f - st->pitch) >> 1;
            vol = ((&ae_gain_tbl)[ctl] * vol) >> 7;
            pan = (unsigned short)st->pan_l;
            snd_init_play_params((unsigned int *)&pp);
            pp.bank = st->bank;
            pp.sound = (signed char)tbl[0x20 + idx];
            pp.v8 = 0;
            pp.pitch = pitch;
            pp.bend = st->bend;
            pp.flag = 1;
            pp.pan2 = 0;
            if (v->handle == -1) {
                pp.pan = (short)pan;
                v->handle = snd_play_sound((int *)&pp);
                st->flag[i] = 2;
                v->vol = 0;
                v->pan = (short)pan;
                v->pitch = pitch;
                v->bend = st->bend;
            } else {
                if (v->vol != vol) {
                    if (v->vol > vol)
                        newv = (v->vol - 2 < vol) ? vol : v->vol - 2;
                    else
                        newv = (v->vol + 2 > vol) ? vol : v->vol + 2;
                    v->vol = (signed char)newv;
                    snd_set_volume(v->handle, v->vol);
                }
                if (v->pan != (short)pan) {
                    snd_set_pan(v->handle, pan, 0);
                    v->pan = (short)pan;
                }
                if (v->pitch != (int)pitch) {
                    snd_set_pitch(v->handle, pitch);
                    v->pitch = pitch;
                }
                if (v->bend != st->bend) {
                    snd_set_bend(v->handle, (unsigned short)st->bend);
                    v->bend = st->bend;
                }
            }
        }
    }
}

/* loads a file into the heap; fatal error (AMF=%d, line 0x1ca) when it is missing */
/* 0x42fa10 */
void audioeng_load_file_or_die(char *path)
{
    short *data;

    data = file_load_alloc(path, 0);
    if (data == 0)
        AE_FATAL(0x10, 0x1ca);
}

/* allocs the 0x1ac state of a player, loads the engine bank plus the layer tables (careng/engine .ltb/.ctb,
   from the car .viv or the common files), relocates them and registers the mixer callback.
   Returns 1 when the bank was loaded, 0 when audio is off or the player already has a state. */
/* 0x42fa90 */
int audioeng_load_engine(char *car_path, int player)
{
    char vivpath[260];
    char tmp[260];
    char path[260];
    int ret = 0;
    int bank_loaded;
    int slot;
    unsigned char *ltb = 0, *ctb = 0;
    unsigned char *tbl;
    unsigned int *header;
    void *fp;               /* the FILE * of viv_load_header (seg139) */
    unsigned int offset, size;
    int k, j;

    slot = (player == 0) ? 0 : 0x16;
    if (ae_enabled == 0)
        return 0;
    if ((((AEState * *)&g_audioeng_state))[player] != 0)
        return 0;
    strcpy(vivpath, car_path);
    strcat(vivpath, ".viv");
    (((AEState * *)&g_audioeng_state))[player] = (AEState *)mem_alloc("", 0x1ac, 0);
    if ((((AEState * *)&g_audioeng_state))[player] == 0)
        AE_FATAL(0xb, 0x1f0);
    memset((((AEState * *)&g_audioeng_state))[player], 0, 0x1ac);
    bank_loaded = 0;
    sprintf(tmp, "%sengine", main_get_dir_string(6));
    if (bank_loaded == 0) {
        racesnd_load_car_engine_bank(car_path, slot);
        ret = 1;
        (((AEState * *)&g_audioeng_state))[player]->bank = (((unsigned char *)&g_racesnd_bank_table))[slot * 12];
        bank_loaded = 1;
    }
    header = viv_load_header(vivpath, &fp);
    viv_find_entry_by_path(header, "careng.ltb", &offset, &size);
    if (size != 0) {
        ltb = (unsigned char *)mem_alloc("", size, 0);
        if (ltb == 0)
            AE_FATAL(0xc, 0x216);
        fseek((FILE *)fp, offset, 0);
        fread(ltb, size, 1, (FILE *)fp);
    } else {
        strcpy(path, main_get_dir_string(6));
        strcat(path, "engine.ltb");
        ltb = (unsigned char *)file_load_alloc(path, 0);
        if (ltb == 0)
            AE_FATAL(0xf, 0x220);
    }
    viv_find_entry_by_path(header, "careng.ctb", &offset, &size);
    if (size != 0) {
        ctb = (unsigned char *)mem_alloc("", size, 0);
        if (ctb == 0)
            AE_FATAL(0xd, 0x234);
        fseek((FILE *)fp, offset, 0);
        fread(ctb, size, 1, (FILE *)fp);
    } else {
        strcpy(path, main_get_dir_string(6));
        strcat(path, "engine.ctb");
        ctb = (unsigned char *)file_load_alloc(path, 0);
        if (ctb == 0)
            AE_FATAL(0xe, 0x23e);
    }
    viv_close(header, &fp);
    if (bank_loaded != 0 && ctb != 0 && ltb != 0) {
        for (k = 0; k < 2; k++) {
            tbl = (k == 0) ? ctb : ltb;
            (&ae_tables)[player * 2 + k] = tbl;
            if (tbl[5] == 0) {
                /* the tables store offsets: turn the 8 + 8 entries into pointers (on x86-64 in the side vector of the
                   table, D36: the file's offset stays in the word) */
                for (j = 0; j < 8; j++) {
                    *(unsigned char **)PSLOT_BUF(tbl, tbl + 0x128 + j * 4) = tbl + 0x128 + j * 4 + *(int *)(tbl + 0x128 + j * 4);
                    *(unsigned char **)PSLOT_BUF(tbl, tbl + 0x148 + j * 4) = tbl + 0x148 + j * 4 + *(int *)(tbl + 0x148 + j * 4);
                }
                tbl[5] = 1;
            }
        }
        (((AEState * *)&g_audioeng_state))[player]->volume = 0;
        (((AEState * *)&g_audioeng_state))[player]->rpm_prev = 0;
        (((AEState * *)&g_audioeng_state))[player]->nlayers = 0;
        for (j = 0; j < 16; j++) {
            /* the original indexes the table flag byte with j / 8 (not j % 8) */
            if ((signed char)(&ae_tables)[player * 2 + (j > 7)][0x20 + j / 8] >= 0)
                (((AEState * *)&g_audioeng_state))[player]->nlayers = (signed char)(j + 1);
            (((AEState * *)&g_audioeng_state))[player]->voice[j].handle = -1;
            (((AEState * *)&g_audioeng_state))[player]->voice2[j].handle = -1;
        }
        if ((g_conntype != 1 && player == 0) || player == 1)
            snd_add_update_callback((void *)audioeng_mix_callback);
    }
    return ret;
}

/* silences a player's engine sound (volume 0) */
/* 0x4300f0 */
void audioeng_mute(int player)
{
    if ((((AEState * *)&g_audioeng_state))[player] != 0)
        (((AEState * *)&g_audioeng_state))[player]->volume = 0;
}

/* empty */
/* 0x430120 */
void audioeng_noop(void)
{
}

/* stops every voice of a player, unregisters the callback and frees the tables and the state */
/* 0x430130 */
void audioeng_free(int player)
{
    int j;

    if ((((AEState * *)&g_audioeng_state))[player] == 0)
        return;
    (((AEState * *)&g_audioeng_state))[player]->volume = 0;
    for (j = 0; j < 16; j++) {
        if ((((AEState * *)&g_audioeng_state))[player]->voice[j].handle != -1) {
            snd_stop_voice((((AEState * *)&g_audioeng_state))[player]->voice[j].handle);
            if ((((AEState * *)&g_audioeng_state))[player]->voice2[j].handle != -1)
                snd_stop_voice((((AEState * *)&g_audioeng_state))[player]->voice2[j].handle);
            (((AEState * *)&g_audioeng_state))[player]->voice[j].handle = -1;
            (((AEState * *)&g_audioeng_state))[player]->voice2[j].handle = -1;
        }
    }
    if ((g_conntype != 1 && player == 0) || player == 1)
        snd_remove_update_callback((void *)audioeng_mix_callback);
    mem_free((&ae_tables)[player * 2]);
    mem_free((&ae_tables)[player * 2 + 1]);
    mem_free((((AEState * *)&g_audioeng_state))[player]);
    (((AEState * *)&g_audioeng_state))[player] = 0;
}
