/* seg079: track selection screen (trksel_*) and the .mnu menu file loader (mnuload_*). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

#define EFLAGS(e)       (*((unsigned char *)(e) + 8))        /* entry flags byte: bit0 disabled, bit7 hidden */
#define FIND(screen, name) ((unsigned char *)ui_find_entry_by_name((MenuScreen *)(screen), (name)))


/* label of an entry: text 0x506, or the track name in career mode */
/* 0x48e060 */
int trksel_update_label_text(void *entry)
{
    *(char **)PSLOT(MenuEntry, entry, 0x58) = text_get(0x506);
    if (g_trackmode == 4)
        *(char **)PSLOT(MenuEntry, entry, 0x58) = gamedata_get_track_text(g_track);
    return 0;
}

/* clear disabled+hidden on the two entries, set both in career mode, then disable `entry` by mode */
/* 0x48e0a0 */
int trksel_enable_by_game_mode_a(void *entry)
{
    unsigned char *a, *b;

    a = g_entry_a;
    EFLAGS(a) &= 0x7e;
    b = g_entry_b;
    EFLAGS(b) &= 0x7e;
    if (g_trackmode == 4) {
        EFLAGS(a) |= 0x81;
        EFLAGS(b) |= 0x81;
    }
    trksel_disable_if_mode_1_2_4(entry);
    return 0;
}

/* 0x48e0f0 */
int trksel_disable_if_mode_1_2_4(void *entry)
{
    EFLAGS(entry) &= 0xfe;
    if (g_trackmode == 1 || g_trackmode == 2 || g_trackmode == 4)
        EFLAGS(entry) |= 1;
    return 0;
}

/* per frame: runs the traffic capture, refreshes the button text and steps the description speech / movie segments */
/* 0x48e130 */
int trksel_update_description_speech(void *screen)
{
    unsigned char *e;

    cardump_run_traffic_capture();
    if (g_cd_mode == 1)
        EFLAGS(g_entry_b) |= 1;
    if (g_playing != g_last_playing) {
        g_last_playing = g_playing;
        e = FIND(screen, "B00");
        if (e != NULL)
            *(char **)PSLOT(MenuEntry, e, 0x5c) = text_get(g_playing != 0 ? 0x143 : 0x144);
    }
    if (g_seg < 4) {
        if (g_started == 0 && g_playing != 0
            && (madstrm_slot_is_free(g_seg) != 0 || sound_speech_is_playing() != 0)) {
            g_started = 1;
            vidwall_show_mode6();
        }
        if (g_playing != 0 && sound_speech_is_playing() != 0 && g_started != 0)
            DAT_00728ce0 += 1;
        if (DAT_00728ce0 > 0x23) {
            g_seg += 1;
            DAT_00728ce0 = 0;
            if (g_seg < 4) {
                g_started = 0;
                vidwall_start_movie(g_seg);
                /* the original also passes G_SEG as an extra (ignored) argument: compiled-out debug hook */
                hook_stub_return_arg3(0xe, 1, &DAT_00596e81);   /* "going to next audio segment %d\n" */
                sound_start_description_speech(g_seg, 0x33, g_lang);
            } else {
                g_seg = 0;
                g_playing = 0;
                madstrm_close_all_movies();
            }
        }
    }
    return 0;
}

/* 0x48e290 */
int trksel_set_screen_data(void *screen)
{
    ((MenuScreen *)screen)->uibind_table = (void *)&DAT_005b7e74;
    return 0;
}

/* 0x48e2b0 */
int trksel_reset_description_state(void)
{
    sound_close_speech();
    madstrm_close_all_movies();
    DAT_00728ce0 = 0;
    g_seg = 0;
    g_playing = 0;
    g_last_playing = 0;
    return 0;
}

/* LOCATION_TRACKS_LIST callback: restart the speech and movies for the selected track; returns its argument */
/* 0x48e300 */
int trksel_restart_track_speech(int arg)
{
    g_seg = 0;
    g_playing = 0;
    madstrm_close_all_movies();
    sound_finish_speech();
    sound_close_speech();
    sound_open_track_speech(g_lang, g_track);
    vidwall_show_track_movies();
    return arg;
}

/* button callback: toggle the track description speech + movies */
/* 0x48e350 */
int trksel_toggle_description_speech(int arg)
{
    (void)arg;
    if (g_playing == 1) {
        g_seg = 0;
        g_playing = 0;
        madstrm_close_all_movies();
        sound_finish_speech();
        vidwall_show_mode6();
    } else {
        g_seg = 0;
        g_playing = 1;
        g_started = 0;
        vidwall_start_movie(0);
        sound_start_description_speech(g_seg, 0x33, g_lang);
    }
    return 0;
}

/* 0x48e3e0 */
int trksel_screen_init(void *screen)
{
    unsigned char *e;

    DAT_00728ce0 = 0;
    g_playing = 0;
    g_last_playing = 0;
    g_seg = 0;
    e = FIND(screen, "B00");
    if (e != NULL)
        *(char **)PSLOT(MenuEntry, e, 0x5c) = text_get(0x144);
    sound_open_track_speech(g_lang, g_track);
    e = FIND(screen, "B00");
    if (e != NULL)
        *(void **)PSLOT(MenuEntry, e, 0x84) = (void *)(uintptr_t)trksel_toggle_description_speech;   /* trksel_toggle_description_speech */
    e = FIND(screen, "LOCATION_TRACKS_LIST");
    if (e != NULL)
        *(void **)PSLOT(MenuEntry, e, 0x58) = (void *)(uintptr_t)trksel_restart_track_speech;   /* trksel_restart_track_speech */
    return 0;
}

/* ---- .mnu loader ---- */
#define TYPE_ID(i)      (*(int *)((char *)&g_type_table + (i) * 12))       /* entry type table: id, name, template */
#define TYPE_NAME(i)    (*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b64b8) + (i) * 12))
#define TYPE_TMPL(i)    (*(void * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b64bc) + (i) * 12))
#define FIELD_TYPE(i)   (*(int *)((char *)&DAT_005b6694 + (i) * 16))       /* field table: type filter, name, kind, address */
#define FIELD_NAME(i)   (*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005b6698) + (i) * 16))
#define FIELD_KIND(i)   (*(int *)((char *)&DAT_005b669c + (i) * 16))
#define FIELD_ADDR(i)   (*(char **)PSLOT_DATA((char *)NFS4_BLK(DAT_005b66a0) + (i) * 16))       /* pointer slot: address of the field in g_menu_entries[0] */
#define TEXT_NAME(i)    (*(char * *)PSLOT_DATA((char *)NFS4_BLK(DAT_005c09a8) + (i) * 4))     /* 0x93b names "kText..." / "kMenu..." */
#define ENT(i)          ((unsigned char *)&g_menu_entries[i])
/* the place of a pointer field (kinds 4 and 5) of an entry, at dst = entry + the i686 offset of the field table: the
   offset is known only at run time, so on x86-64 its place is looked up in the slot list of MenuEntry (PSLOT_RT) */
#define PSLOT_MNUFIELD(dst, ei, fi) \
    PSLOT_RT(MenuEntry, ENT(ei), (unsigned int)(FIELD_ADDR(fi) - (char *)&g_menu_entries[0]))
#define FLAGS_PATH      (*(char **)&g_flags_path)                         /* pointer slot; int in datasyms.tsv */

/* entry type id of a [section] name, -1 if unknown */
/* 0x48e490 */
int mnuload_find_entry_type_id(char *name)
{
    int i = 0;

    while (TYPE_ID(i) != 0) {
        if (nfs4_stricmp(name, TYPE_NAME(i)) == 0)
            return TYPE_ID(i);
        i++;
    }
    return -1;
}

/* index of the field `name` valid for type_id (filter 1 = any type), -1 if none */
/* 0x48e500 */
int mnuload_find_field_index(char *name, int type_id)
{
    int i = 0;

    while (FIELD_TYPE(i) != 0) {
        if (nfs4_stricmp(name, FIELD_NAME(i)) == 0 && (FIELD_TYPE(i) == type_id || FIELD_TYPE(i) == 1))
            return i;
        i++;
    }
    return -1;
}

/* copy s into the 64 KB string pool; NULL when it does not fit */
/* 0x48e570 */
char *mnuload_pool_store_string(char *s)
{
    char *p = NULL;

    if (g_pool_off + strlen(s) + 1 < 0x10000) {
        p = (&g_mnuload_string_pool) + g_pool_off;
        strcpy(p, s);
        g_pool_off = g_pool_off + strlen(s) + 1;
    }
    return p;
}

/* 0x48e600 */
char *mnuload_get_type_name(int type_id)
{
    int i = 0;

    while (TYPE_ID(i) != 0) {
        if (TYPE_ID(i) == type_id)
            return TYPE_NAME(i);
        i++;
    }
    return NULL;
}

/* copy the default template of the type into entry slot entry_idx */
/* 0x48e670 */
void mnuload_init_entry_from_type(int entry_idx, int type_id)
{
    int i = 0;

    while (TYPE_ID(i) != 0 && TYPE_ID(i) != type_id)
        i++;
    if (TYPE_ID(i) != 0)
        PCOPY(MenuEntry, &g_menu_entries[entry_idx], TYPE_TMPL(i));
}

/* 1 if s looks like "[name]" */
/* 0x48e720 */
int mnuload_is_section_header(char *s)
{
    if (s[0] == '[' && s[strlen(s) - 1] == ']')
        return 1;
    return 0;
}

/* " 0x%X" first, then " %d" (the original: %lX and %ld, its long has 32 bits); 0 when neither parses */
/* 0x48e760 */
int mnuload_parse_int(char *s)
{
    int v;

    if (sscanf(s, " 0x%X", (unsigned int *)&v) == 1)
        return v;
    if (sscanf(s, " %d", &v) == 1)
        return v;
    return 0;
}

/* 0x48e7c0 */
float mnuload_parse_float(char *s)
{
    float v;
    CC_F32 float r;

    if (sscanf(s, " %f", &v) == 1)
        r = v;
    else
        r = 0.0f;
    return r;
}

/* value of the index-th token of a comma list: "kEnum<n>" -> n, "kText*"/"kMenu*" -> index in the name table; -1 past the end */
/* 0x48e800 */
int mnuload_get_list_item_value(char *list, int index)
{
    char buf[1024];
    char *tok;
    int i, n, k;

    strcpy(buf, list);
    i = 0;
    tok = strtok(buf, ",");
    while (tok != NULL) {
        if (i == index) {
            if (sscanf(tok, "kEnum%d", &n) == 1)
                return n;
            if (strstr(tok, "kText") == tok || strstr(tok, "kMenu") == tok) {
                for (k = 0; k < 0x93b; k++) {
                    if (strcmp(tok, TEXT_NAME(k)) == 0)
                        return k;
                }
            }
        }
        tok = strtok(NULL, ",");
        i++;
    }
    return -1;
}

/* 0x48e910 */
int mnuload_count_list_items(char *list)
{
    int n = 0;

    while (mnuload_get_list_item_value(list, n) != -1)
        n++;
    return n;
}

/* index-th token parsed as "%d" into *out (preset -1); 1 on success */
/* 0x48e940 */
int mnuload_get_list_short(char *list, int index, int *out)
{
    char buf[1024];
    char *tok;
    int i, n;

    *out = -1;
    strcpy(buf, list);
    i = 0;
    tok = strtok(buf, ",");
    while (tok != NULL) {
        if (i == index && sscanf(tok, "%d", &n) == 1) {
            *out = n;
            return 1;
        }
        tok = strtok(NULL, ",");
        i++;
    }
    return 0;
}

/* 0x48e9f0 */
int mnuload_count_list_shorts(char *list)
{
    int n = 0, v;

    while (mnuload_get_list_short(list, n, &v) != 0)
        n++;
    return n;
}

/* first letter of the index-th token: L -> 1, R -> 2, C -> 4 (either case) into *out; 1 on success */
/* 0x48ea30 */
int mnuload_get_list_align(char *list, int index, int *out)
{
    char buf[1024];
    char *tok;
    int i;
    unsigned char c;

    *out = 0;
    strcpy(buf, list);
    i = 0;
    tok = strtok(buf, ",");
    while (tok != NULL) {
        if (i == index)
            break;
        tok = strtok(NULL, ",");
        i++;
    }
    if (tok == NULL)
        return 0;
    c = (unsigned char)*tok;
    if (c == 'L' || c == 'l') {
        *out = 1;
        return 1;
    }
    if (c == 'R' || c == 'r') {
        *out = 2;
        return 1;
    }
    if (c == 'C' || c == 'c') {
        *out = 4;
        return 1;
    }
    return 0;
}

/* 0x48eb30 */
int mnuload_count_list_aligns(char *list)
{
    int n = 0, v;

    while (mnuload_get_list_align(list, n, &v) != 0)
        n++;
    return n;
}

/* store the parsed value of a .mnu key into the field of entry entry_idx (kind from the field table) */
/* 0x48eba0 */
void mnuload_store_field_value(int entry_idx, int field_idx, char *value)
{
    char *dst;
    unsigned char *grid;
    int n, i, v, k;
    char *a, *txt;
    CC_F32 float f;

    dst = (char *)ENT(entry_idx) + (FIELD_ADDR(field_idx) - (char *)NFS4_BLK(g_menu_entries));
    grid = ENT(entry_idx);
    switch (FIELD_KIND(field_idx)) {
    case 0:
        *(unsigned char *)dst = (unsigned char)mnuload_parse_int(value);
        return;
    case 1:
        *(short *)dst = (short)mnuload_parse_int(value);
        return;
    case 2:
    case 3:
        *(int *)dst = mnuload_parse_int(value);
        return;
    case 4:
        *(char **)PSLOT_MNUFIELD(dst, entry_idx, field_idx) = mnuload_pool_store_string(value);
        return;
    case 5:
        txt = NULL;
        a = mnuload_pool_store_string(value);
        if (sscanf(a, "kEnum%d", &k) == 1) {
            txt = text_get(k);
        } else if (strstr(a, "kText") == a || strstr(a, "kMenu") == a) {
            for (k = 0; k < 0x93b; k++) {
                if (strcmp(a, TEXT_NAME(k)) == 0) {
                    txt = text_get(k);
                    break;
                }
            }
        }
        *(char **)PSLOT_MNUFIELD(dst, entry_idx, field_idx) = txt != NULL ? txt : a;
        return;
    case 6:
        f = mnuload_parse_float(value);
        *(float *)dst = f;
        return;
    case 7:
        strcpy(dst, value);
        return;
    case 8:
        n = mnuload_count_list_items(value);
        while (grid_get_col_count(grid) < n)
            grid_add_column(grid);
        for (i = 0; i < n; i++)
            grid_set_column_title_id(grid, i, mnuload_get_list_item_value(value, i));
        return;
    case 9:
        n = mnuload_count_list_shorts(value);
        while (grid_get_col_count(grid) < n)
            grid_add_column(grid);
        for (i = 0; i < n; i++) {
            if (mnuload_get_list_short(value, i, &v) != 0)
                grid_set_column_width(grid, i, v);
        }
        return;
    case 10:
        n = mnuload_count_list_aligns(value);
        while (grid_get_col_count(grid) < n)
            grid_add_column(grid);
        for (i = 0; i < n; i++) {
            if (mnuload_get_list_align(value, i, &v) != 0)
                grid_set_column_align(grid, i, v);
        }
        return;
    case 11:
        feflag_parse_flag_obj((unsigned int *)ENT(entry_idx), value, FLAGS_PATH);
        return;
    case 12:
        n = mnuload_count_list_items(value);
        *(int *)dst = mnuload_get_list_item_value(value, 0);
        return;
    }
}

/* read the next "key=value" line: skips blank and ';' lines, drops spaces/tabs of the key; 0 at EOF.
   A line without '=' that is not a "[section]" is skipped after plat_wait_poll_true(). */
/* 0x48ef10 */
int mnuload_read_key_value(void *fp, char *key, char *value, int *lineno)
{
    char line[0x502];
    int i, k, len;
    char c;

    memcpy(line, &DAT_00728cf0, 0x502);
    for (;;) {
        *key = '\0';
        *value = '\0';
        if (fgets(line, 0x501, (FILE *)fp) == NULL)
            return 0;
        *lineno += 1;
        len = (int)strlen(line);
        for (i = len - 1; i > -1; i--) {
            if (line[i] == '\n' || line[i] == '\r')
                line[i] = '\0';
        }
        if (strlen(line) == 0)
            continue;
        if (line[0] == ';')
            continue;
        i = 0;
        k = 0;
        while (line[i] != '\0') {
            c = line[i++];
            key[k++] = c;
            if (c == '=') {
                k--;
                break;
            }
            if (c == ' ' || c == '\t')
                k--;
        }
        key[k] = '\0';
        if (k == 0)
            continue;
        if (line[i] == '\0' && key[k - 1] != ']') {
            plat_wait_poll_true();
            continue;
        }
        break;
    }
    while (line[i] != '\0') {
        c = line[i++];
        if (c == ' ' || c == '\t')
            continue;
        i--;
        break;
    }
    k = 0;
    while (line[i] != '\0')
        value[k++] = line[i++];
    value[k] = '\0';
    return 1;
}

/* screen load callback: called once (flag bit1) with the screen in EAX and EDX */
typedef void (*screen_cb_t)(MenuScreen *, MenuScreen *);

/* 0x48f100 */
void mnuload_call_screen_load_cb(MenuScreen *screen)
{
    if ((screen->flags & 2) == 0) {
        if (screen->cb_load != NULL)
            ((screen_cb_t)screen->cb_load)(screen, screen);
        *(unsigned char *)&screen->flags |= 2;
        if (screen->uibind_table != NULL)
            uibind_bind_screen_table(screen);
    }
}

/* 0x48f150 */
void mnuload_call_screen_unload_cb(MenuScreen *screen)
{
    unsigned char *s = (unsigned char *)screen;

    if ((*(unsigned short *)(s + 0x1e) & 2) != 0) {
        if (*(void **)PSLOT(MenuScreen, s, 0x4) != NULL)
            ((screen_cb_t)*(void **)PSLOT(MenuScreen, s, 0x4))((MenuScreen *)s, (MenuScreen *)s);
        s[0x1e] &= 0xfd;
    }
}

/* load <dir>\<name>.mnu (and every screen it links through "nextmenu") into the screen / entry tables.
   reset clears the tables first; add_panels = 1 appends the PlayPan / CommPan panel entries.
   Returns 1 (also when the screen is already loaded). */
/* 0x48f190 */
int mnuload_load_menu_file(char *name, int reset, int add_panels)
{
    char path[256], key[256], value[1024];
    int i, j, first_new, cur, type_id, field, line;
    FILE *fp;
    unsigned char *e;

    type_id = 0;
    if (reset != 0) {
        g_pool_off = 0;
        g_menu_screen_count = 0;
        g_cur_entry = -1;
        for (i = 0; i < 2000; i++)
            g_menu_entries[i].hdr.kind = 0;
    } else {
        i = 0;
        while (i < g_menu_screen_count && nfs4_stricmp(name, g_menu_screens[i].name) != 0)
            i++;
        if (i < g_menu_screen_count)
            return 1;
    }
    first_new = g_menu_screen_count;
    memset(&g_menu_screens[g_menu_screen_count], 0, PSIZE(MenuScreen));
    g_menu_screens[g_menu_screen_count].name = name;
    g_menu_screen_count += 1;
    ui_apply_named_preset(&g_menu_screens[g_menu_screen_count - 1]);
    cur = g_menu_screen_count - 1;
    for (; cur < g_menu_screen_count; cur++) {
        strcpy(path, main_get_dir_string(8));
        fe_path_add_backslash(path);
        sprintf(path + strlen(path), "%s.mnu", g_menu_screens[cur].name);
        fp = nfs4_fopen(path, "rb");
        if (fp == NULL)
            continue;
        line = 0;
        FLAGS_PATH = path;
        g_menu_screens[cur].first_entry = (short)(g_cur_entry + 1);
        while (mnuload_read_key_value(fp, key, value, &line) != 0) {
            if (mnuload_is_section_header(key) == 0) {
                type_id = g_menu_entries[g_cur_entry].hdr.kind;
                field = mnuload_find_field_index(key, type_id);
                if (field == -1) {
                    if (nfs4_stricmp(key, "flags") == 0)
                        mnuload_store_field_value(g_cur_entry, 0, value);
                } else {
                    mnuload_store_field_value(g_cur_entry, field, value);
                    if (FIELD_TYPE(field) == 6 && strcmp(FIELD_NAME(field), "nextmenu") == 0
                        && **(char **)PSLOT(MenuEntry, ENT(g_cur_entry), 0x60) != '\0') {
                        j = 0;
                        while (j < g_menu_screen_count && nfs4_stricmp(*(char **)PSLOT(MenuEntry, ENT(g_cur_entry), 0x60), g_menu_screens[j].name) != 0)
                            j++;
                        if (j == g_menu_screen_count) {
                            memset(&g_menu_screens[g_menu_screen_count], 0, PSIZE(MenuScreen));
                            g_menu_screens[g_menu_screen_count].name = *(char **)PSLOT(MenuEntry, ENT(g_cur_entry), 0x60);
                            g_menu_screen_count += 1;
                            ui_apply_named_preset(&g_menu_screens[g_menu_screen_count - 1]);
                        }
                    }
                }
            } else {
                key[strlen(key) - 1] = '\0';
                type_id = mnuload_find_entry_type_id(key + 1);
                if (g_cur_entry < 2000) {
                    g_cur_entry += 1;
                    mnuload_init_entry_from_type(g_cur_entry, type_id);
                    g_menu_entries[g_cur_entry].hdr.screen_index = (short)cur;
                }
            }
        }
        fclose(fp);
        if (g_fe_alt_render_mode == 0 && add_panels == 1) {
            if (g_cur_entry < 2000) {
                g_cur_entry += add_panels;
                mnuload_init_entry_from_type(g_cur_entry, 0x28);
                e = ENT(g_cur_entry);
                g_menu_entries[g_cur_entry].hdr.screen_index = (short)cur;
                strcpy((char *)e + 0x5a, "PlayPan");
                *(short *)(e + 0x0c) = 0xd1;
                *(short *)(e + 0x0e) = 0x92;
                *(short *)(e + 0x64) = 0x152;
                *(short *)(e + 0x66) = 0xfa;
                *(short *)(e + 0x6c) = 0x92;
                *(char **)PSLOT(MenuEntry, e, 0x18) = *(char **)&DAT_005be934;   /* codelink (pointer slot) */
                *(short *)(e + 0x6a) = 0x97;
                *(short *)(e + 0x70) = 0x141;
                *(short *)(e + 0x6e) = (short)0xfff0;
                *(short *)(e + 0x58) = 1;
                *(short *)(e + 0x68) = 1;
                *(short *)(e + 0x74) = 0x10;
                *(short *)(e + 0x72) = 0x11;
            }
            if (g_cur_entry < 2000) {
                g_cur_entry += 1;
                mnuload_init_entry_from_type(g_cur_entry, 0x28);
                e = ENT(g_cur_entry);
                g_menu_entries[g_cur_entry].hdr.screen_index = (short)cur;
                strcpy((char *)e + 0x5a, "CommPan");
                *(short *)(e + 0x58) = 2;
                *(short *)(e + 0x68) = 1;
                *(short *)(e + 0x10) = 1;
                *(unsigned char **)PSLOT(MenuEntry, e, 0x18) = e + 0x5a;
                chatpnl_init_geom_b(e);
            }
        }
        g_cur_entry += 1;
        mnuload_init_entry_from_type(g_cur_entry, 0);
    }
    for (cur = first_new; cur < g_menu_screen_count; cur++) {
        mnuload_call_screen_load_cb(&g_menu_screens[cur]);
        menu_init_entries(&g_menu_screens[cur], 1);
    }
    return 1;
}
