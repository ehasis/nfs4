/* seg018: police siren tone state machine and beep counters (siren_*). */
#include "nfs4.h"


/* start sample `sample` on the voice handle of `slot` (slots 4/5 have their own handles) */
#define PLAY_SLOT(slot, sample) \
    do { \
        if ((slot) == 4) \
            g_voice4 = racesnd_play_sfx(g_siren_bank, (sample), 0, 0, 0x40); \
        else if ((slot) == 5) \
            g_voice5 = racesnd_play_sfx(g_siren_bank, (sample), 0, 0, 0x40); \
        else \
            (&g_voice_n)[(slot) * 2] = racesnd_play_sfx(g_siren_bank, (sample), 0, 0, 0x40); \
    } while (0)

/* fade out the voice of `slot` */
#define STOP_SLOT(slot) \
    do { \
        if ((slot) == 4) \
            snd_fade_volume(g_voice4, 5, -1); \
        else if ((slot) == 5) \
            snd_fade_volume(g_voice5, 5, -1); \
        else \
            snd_fade_volume((&g_voice_n)[(slot) * 2], 5, -1); \
    } while (0)

/* pan used for the beeps: split screen pans player 0 left, others right */
static unsigned short beep_pan(int player)
{
    if (g_conntype == 1)
        return player == 0 ? 0x3fff : 0xc000;
    return 0;
}

/* 0x42e880 */
void siren_reset_beep_counters(void)
{
    (&g_beep_count)[1] = 0;
    (&g_beep_count)[0] = 0;   /* targets (5cf33c) are not reset */
}

/* 0x42e8a0 */
int siren_is_active(int slot)
{
    return (&g_siren_active)[slot];
}

/* 0x42e8c0 */
void siren_start_tone_a(int slot)
{
    (&g_siren_phase)[slot] = 0;
    PLAY_SLOT(slot, 0);
}

/* 0x42e940 */
void siren_stop_to_tone_b_phase(int slot)
{
    (&g_siren_phase)[slot] = 1;
    (&g_siren_ticks)[slot] = 0;
    STOP_SLOT(slot);
}

/* 0x42e9c0 */
void siren_start_tone_b(int slot)
{
    (&g_siren_phase)[slot] = 1;
    PLAY_SLOT(slot, 1);
}

/* 0x42ea40 */
void siren_start_sample_9(int slot)
{
    (&g_siren_phase)[slot] = 1;
    PLAY_SLOT(slot, 9);
}

/* looping sample picked by track (0,5 -> 2; 1 -> 4; 4 -> 3). Other tracks leave the sample
   uninitialized in the original; never reached (siren_activate only calls it for those tracks). */
/* 0x42eaf0 */
void siren_start_track_loop(int slot)
{
    int sample = 0;

    (&g_siren_phase)[slot] = 1;
    switch (g_track) {
    case 0:
    case 5:
        sample = 2;
        break;
    case 1:
        sample = 4;
        break;
    case 4:
        sample = 3;
        break;
    }
    PLAY_SLOT(slot, sample);
}

/* 0x42eba0 */
void siren_stop_to_tone_a_phase(int slot)
{
    (&g_siren_phase)[slot] = 0;
    (&g_siren_ticks)[slot] = 0;
    STOP_SLOT(slot);
}

/* 0x42ec20 */
void siren_activate(int slot, int mode)
{
    unsigned int r;

    if ((&g_siren_active)[slot] != 0)
        return;
    (&g_siren_active)[slot] = 1;
    if (mode != 0) {
        (&g_siren_phase)[slot] = 1;
        (&g_dur_b)[slot] = 0xffffffff;
        siren_start_sample_9(slot);
        return;
    }
    if (g_track == 5 || g_track == 0 || g_track == 1 || g_track == 4) {
        (&g_siren_phase)[slot] = 1;
        (&g_dur_b)[slot] = 0xffffffff;
        siren_start_track_loop(slot);
        return;
    }
    r = rand_step();
    if (r % 100 > 0x32) {
        (&g_siren_phase)[slot] = 1;
        (&g_dur_b)[slot] = rand_step() % 0x3c + 0x78;
        siren_start_tone_b(slot);
        return;
    }
    (&g_dur_a)[slot] = rand_step() % 0x78 + 0xf0;
    (&g_siren_phase)[slot] = 0;
    siren_start_tone_a(slot);
}

/* 0x42ed40 */
void siren_deactivate(int slot)
{
    (&g_siren_active)[slot] = 0;
    (&g_siren_phase)[slot] = 0;
    (&g_dur_a)[slot] = 0xf0;
    (&g_dur_b)[slot] = 0x78;
    (&g_siren_ticks)[slot] = 0;
    STOP_SLOT(slot);
}

/* 0x42ede0 */
void siren_update(int slot, int volume, int gain, unsigned int pan)
{
    int pitch, idx, vol;

    if ((&g_siren_active)[slot] == 0)
        return;
    if ((&g_siren_phase)[slot] == 0) {
        (&g_siren_ticks)[slot]++;
        if ((unsigned int)(&g_siren_ticks)[slot] == (&g_dur_a)[slot]) {
            siren_stop_to_tone_b_phase(slot);
            (&g_dur_b)[slot] = rand_step() % 0x3c + 0x78;
            siren_start_tone_b(slot);
        }
    } else {
        (&g_siren_ticks)[slot]++;
        if ((unsigned int)(&g_siren_ticks)[slot] == (&g_dur_b)[slot]) {
            siren_stop_to_tone_a_phase(slot);
            (&g_dur_a)[slot] = rand_step() % 0x78 + 0xf0;
            siren_start_tone_a(slot);
        }
    }
    pitch = (gain * 0x40) / 0x10000;     /* original rounding differs only for values clamped to 0 */
    if (pitch < 0)
        pitch = 0;
    if (pitch > 0x7f)
        pitch = 0x7f;
    if (slot == 4)
        idx = 0x10;
    else if (slot == 5)
        idx = 0x11;
    else
        idx = slot + 0x1b;
    snd_set_pitch((((unsigned int *)&g_racesnd_voice_slots))[idx * 2], pitch);
    if ((&g_dur_b)[slot] == 0xffffffff)
        vol = g_sfx_volume * 0x3f;
    else
        vol = g_sfx_volume * 0x55;
    snd_set_volume((((unsigned int *)&g_racesnd_voice_slots))[idx * 2], (vol * volume) >> 14);
    if (g_audio_flag_c04 == 0)
        pan = 0;
    snd_set_pan((((unsigned int *)&g_racesnd_voice_slots))[idx * 2], pan, 0);
}

/* 0x42efb0 */
void siren_update_beeps(int player)
{
    unsigned short pan = beep_pan(player);
    int vol;

    if ((&g_beep_count)[player] != 0 && snd_handle_expired((&g_beep_handle)[player]) != 0) {
        vol = g_sfx_volume * 0x7f >> 7;
        if ((&g_beep_target)[player] < (&g_beep_count)[player])
            (&g_beep_handle)[player] = racesnd_play_sfx(g_siren_bank, 0x43, pan, vol, 0x40);
        else
            (&g_beep_handle)[player] = racesnd_play_sfx(g_siren_bank, 0x42, pan, vol, 0x40);
        (&g_beep_count)[player]--;
    }
}

/* 0x42f080 */
void siren_start_beeps(int count, int player)
{
    unsigned short pan = beep_pan(player);

    (&g_beep_count)[player] = count;
    (&g_beep_handle)[player] = racesnd_play_sfx(g_siren_bank, 0x43, pan, g_sfx_volume * 0x7f >> 7, 0x40);
}

/* 0x42f100 */
void siren_set_beep_target(int count, int player)
{
    if ((&g_beep_target)[player] != count) {
        if ((&g_beep_target)[player] < count)
            siren_start_beeps(count, player);
        (&g_beep_target)[player] = count;
    }
}

/* 0x42f150 */
void siren_play_bank_sample(unsigned int sample)
{
    racesnd_play_sfx(g_siren_bank, sample, 0, g_sfx_volume * 0x7f >> 7, 0x40);
}
