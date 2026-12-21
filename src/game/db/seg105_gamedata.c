/* seg105: game data accessors (gamedata_*): track name/text tables, config id <-> index conversion, load hooks. */
#include "nfs4.h"
#include <string.h>


#define CFG_MAGIC 0x18a4
#define I(base, off) (*(int *)((char *)(base) + (off)))
#define RACER(cfg, i) ((char *)(cfg) + (i) * 0x70)   /* racer entry: +0x1170 id, +0x1174 index/slot */

/* directory name of a track */
/* 0x4c6bf0 */
char *gamedata_get_track_dir_name(int track)
{
    return (&g_track_dir_names)[track];
}

/* localized track name (text id 0x12d + track) */
/* 0x4c6c10 */
char *gamedata_get_track_text(int track)
{
    return text_get(track + 0x12d);
}

/* poll abort twice, init controllers, and send the setup table in a network game */
/* 0x4c6c30 */
void gamedata_init_input_after_load(void)
{
    int mode;

    main_poll_load_abort();                       /* result of the first call is ignored */
    if ((short)main_poll_load_abort() != 0)
        return;
    ctrlpoll_init();
    if ((short)main_poll_load_abort() != 0)
        return;
    mode = g_conntype;
    if (mode != 0 && mode != 1 && g_net == 0)
        netsetup_send_setup_table();
}

/* load the track audio unless disabled, then poll for abort */
/* 0x4c6c80 */
void gamedata_load_track_audio(void)
{
    if (g_islan == 0) {
        audio_identity_b(g_track);
        main_poll_load_abort();
    }
}

/* 0x4c6cb0 */
void gamedata_unload_noop(void)
{
}

/* convert car/colour indices in a config block to ids; 0 on failure */
/* 0x4c6cc0 */
int gamedata_config_ids_from_indices(int *cfg)
{
    int *p;

    if (*cfg != CFG_MAGIC)
        return 0;
    p = cardb_get_id_ptr(I(cfg, 0xf3c));
    if (p == NULL)
        return 0;
    I(cfg, 0xf38) = *p;
    p = cardb_get_id_ptr(I(cfg, 0xf90));
    if (p == NULL)
        return 0;
    I(cfg, 0xf8c) = *p;
    if (I(cfg, 0x1100) >= 5) {
        p = cardb_get_id_ptr(I(cfg, 0x1100) - 5);
        if (p == NULL)
            return 0;
        I(cfg, 0x1104) = *p;       /* original reads 0x1100 but writes 0x1104 */
    }
    return 1;
}

/* inverse: ids to indices */
/* 0x4c6d80 */
int gamedata_config_indices_from_ids(int *cfg)
{
    int idx;

    if (*cfg != CFG_MAGIC)
        return 0;
    idx = cardb_id_ptr_to_index((int *)((char *)cfg + 0xf38));
    if (idx < 0)
        return 0;
    I(cfg, 0xf3c) = idx;
    idx = cardb_id_ptr_to_index((int *)((char *)cfg + 0xf8c));
    if (idx < 0)
        return 0;
    I(cfg, 0xf90) = idx;
    if (I(cfg, 0x1100) >= 5) {
        idx = cardb_id_ptr_to_index((int *)((char *)cfg + 0x1104));
        if (idx < 0)
            return 0;
        I(cfg, 0x1104) = idx + 5;
    }
    return 1;
}

/* validate racer ids: map each racer's id to an index, else the slot value must be 50..599 */
/* 0x4c6e30 */
int gamedata_config_validate_racer_ids(int *cfg)
{
    int i, idx, slot;

    if (*cfg != CFG_MAGIC)
        return 0;
    for (i = 0; i < I(cfg, 0x1140); i++) {
        if (I(RACER(cfg, i), 0x1170) < 0)
            continue;
        idx = cardb_id_ptr_to_index((int *)(RACER(cfg, i) + 0x1170));
        if (idx < 0) {
            slot = I(RACER(cfg, i), 0x1174);
            if (slot >= 50 && slot <= 599)
                continue;
            return 0;
        }
        I(RACER(cfg, i), 0x1174) = idx;
    }
    return 1;
}

/* racer index -> id (slots outside 0..49 get id -1) */
/* 0x4c6f40 */
int gamedata_config_racers_to_ids(int *cfg)
{
    int i, *p, slot;

    if (*cfg != CFG_MAGIC)
        return 0;
    for (i = 0; i < I(cfg, 0x1140); i++) {
        slot = I(RACER(cfg, i), 0x1174);
        if (slot < 0 || slot > 49) {
            memset(RACER(cfg, i) + 0x1170, 0xff, 4);
            continue;
        }
        p = cardb_get_id_ptr(slot);
        if (p == NULL)
            return 0;
        I(RACER(cfg, i), 0x1170) = *p;
    }
    return 1;
}

/* 0x4c7040 */
int gamedata_get_locale_setting(void)
{
    return g_lang;
}

/* 0x4c7060 */
char *gamedata_get_locale_string(void)
{
    return (&g_locale_strings)[gamedata_get_locale_setting()];
}

/* 0x4c7080 */
char *gamedata_get_locale_string_by_index(int i)
{
    return (&g_locale_strings)[i];
}
