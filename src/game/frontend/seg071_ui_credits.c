/* seg071: frontend UI helpers (ui_*). Original module between cr_garag.c and feflag.c. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* the game's bcopy(src, dst, n) (watcall, no prototype in the headers) */
void bcopy(const void *src, void *dst, unsigned int n);

/* click-the-photos minigame / credits globals (0x68c81c..0x68c864, 0x7c3cc0..0x7c3ccc) */

/* minigame level table (0x5b3cb8, 20 bytes each) */
typedef struct { int t_wait, t_show, points, count; DFIELD(char *, intro); } MgLevel;
/* credits table (0x5b38dc, 12 bytes each, ends with a NULL tag) */
typedef struct { DFIELD(int *, tag); short text_id; short pad; DFIELD(char *, role); } CredEnt;
/* multiplayer grid lookup table (0x5b482c, 20 bytes each, ends with a NULL name) */
/* g_multgrid: 5 words per grid, all pointers in the original table (value: a word table, extra: the selection
   variable); listed in slots.tsv */
typedef struct { DFIELD(char *, name); DFIELD(void *, list); DFIELD(void *, ptr); DFIELD(void *, value); DFIELD(void *, extra); } MultGrid;
/* the three tables are in the data block, with the i686 layout: their pointers through DPTR (ptr64) */
/* preset table (0x5b3d44, 7 words each, ends with a NULL name) */
#define PRESET_W(p, k) (*(char **)PSLOT_DATA((p) + (k)))   /* pointer word k of a preset (in the data block) */
/* joystick slider entries (0x7266c8[8]) and per-device settings (0x7c3e88 + dev*0x88) */
#define JOYDEV(d) ((char *)&g_dev_base + (d) * 0x88)

/* raw menu entry fields: flags unsigned char at +8, slider fields */
#define EFLAGS(e)    (*((unsigned char *)(e) + 8))
#define FIND(screen, name) ((unsigned char *)ui_find_entry_by_name((screen), (name)))

/* text with a 1-pixel black drop shadow */
/* 0x47db80 */
void ui_draw_text_shadow(unsigned char *text, int x, int y, int font, unsigned int color)
{
    fe_draw_text_aligned(text, x, y, 0, font, 0xff000000);
    fe_draw_text_aligned(text, x + 1, y + 1, 0, font, color);
}

/* number (printf "%d") with drop shadow */
/* 0x47dbd0 */
void ui_draw_number_shadow(int value, int x, int y, int font, unsigned int color)
{
    char buf[52];

    sprintf(buf, (&DAT_00594a26), value);
    ui_draw_text_shadow((unsigned char *)buf, x, y, font, color);
}

/* reset the click-the-photos minigame (full also clears level and score) */
/* 0x47dc20 */
void ui_minigame_reset(int full)
{
    if (full != 0) {
        g_mg_score = 0;
        g_ui_minigame_level = 0;
    }
    g_mg_hits = 0;
    g_mg_timer = 0;
    g_ui_minigame_state = 0;
    g_mg_active = 1;
    g_mg_lives = 5;
    g_mg_hit = 1;
    g_mg_missx = -1;
}

/* load photos.qfs and pick a random photo of the current level into the atlas */
/* 0x47dca0 */
void ui_minigame_pick_photo(void)
{
    char path[260];
    void *saved;
    int *tag;
    unsigned int *fsh;
    unsigned int r;
    char *name = (&DAT_00594a29);
    char *dir;

    saved = g_cached_qfs;
    dir = main_get_dir_string(0xb);
    sprintf(path, (&DAT_00594a34), dir, name);
    g_cached_qfs = menu_load_cached_file(path);
    switch (g_ui_minigame_level) {
    default:
        r = rand_step();
        tag = (&g_cred)[(r % 0x3e) * 3];
        break;
    case 1:
        r = rand_step();
        tag = (&DAT_005b3bd0)[r % 0xc];
        break;
    case 2:
        r = rand_step();
        tag = (&DAT_005b3c00)[r % 0x17];
        break;
    case 3:
        r = rand_step();
        tag = (&DAT_005b3c78)[r % 0xb];
        break;
    case 4:
        r = rand_step();
        tag = (&DAT_005b3c5c)[r % 7];
        break;
    case 5:
        r = rand_step();
        tag = (&DAT_005b3ca4)[r % 5];
        break;
    case 6:
        tag = (int *)(&DAT_00594a39);
        break;
    }
    fsh = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, tag));
    g_cr_slot = (short)thrashed_load_image_into_atlas(fsh, g_cr_slot);
    g_cached_qfs = saved;
}

/* click-the-photos minigame: state machine (0 get ready, 1 wait, 2 photo shown, 3 level done, 4 game over) */
/* 0x47ddf0 */
void ui_minigame_draw(int x, int y, int w, int h)
{
    int dt, x0, y0, tx, ty;
    unsigned int tint;
    unsigned int r1, r2;

    thrashed_fill_rect_gradient_wh(x, y, w << 2, h << 2, 0xa0000000, 0xa0000000, 0xa0000000, 0xa0000000);
    switch (g_ui_minigame_state) {
    case 0:
        ui_draw_text_shadow((unsigned char *)DPTR(char *, (((MgLevel *)NFS4_BLK(g_mgl)))[g_ui_minigame_level].intro), x + w * 2, y + h / 2, 2, 0xffffeeee);
        if (((g_mg_timer / 32) & 1) != 0) {
            char *text;
            if (g_mg_timer < 0x1a1)
                text = (&DAT_00594a68);
            else
                text = (&DAT_00594a64);
            ui_draw_text_shadow((unsigned char *)text, x + w * 2, y + h + 5, 2, 0xffffeeee);
        }
        ui_draw_number_shadow((0x1e0 - g_mg_timer) / 0xa0 + 1, x + w * 2, y + h + 0x23, 2, 0xffffeeee);
        if (0x1e0 < g_mg_timer) {
            g_mg_timer = 0;
            g_ui_minigame_state = 1;
        }
        break;
    case 1:
        if ((((MgLevel *)NFS4_BLK(g_mgl)))[g_ui_minigame_level].t_wait < g_mg_timer) {
            g_ui_minigame_state = 2;
            g_mg_timer = 0;
            g_mg_missx = -1;
            ui_minigame_pick_photo();
            do {
                r1 = rand_step();
                r2 = rand_step();
                if (g_mg_px != (int)(r1 & 3))
                    break;
            } while (g_mg_py == (int)(r2 & 3));
            g_mg_hit = 0;
            g_mg_px = r1 & 3;
            g_mg_py = r2 & 3;
        }
        if (g_mg_missx != -1) {
            ui_draw_text_shadow((unsigned char *)(&DAT_00594a73), g_mg_missx * w + x + w / 2,
                                y + g_mg_missy * h + h / 2, 2, 0xffffeeee);
        }
        break;
    case 2:
        if ((((MgLevel *)NFS4_BLK(g_mgl)))[g_ui_minigame_level].t_show < g_mg_timer) {
            g_ui_minigame_state = 1;
            if (g_mg_hit == 0) {
                racesnd_play_frontend_sfx(0x15, 0x7f);
                g_mg_lives = g_mg_lives - 1;
                if (g_mg_lives == 0)
                    g_ui_minigame_state = 4;
                g_mg_missx = g_mg_px;
                g_mg_missy = g_mg_py;
            }
            g_mg_timer = 0;
        } else {
            tx = x + g_mg_px * w;
            ty = y + g_mg_py * h;
            if (mouse_poll_click_key() != 0 && g_mg_hit == 0 && tx < cl_mouse_x &&
                cl_mouse_x < tx + w && ty < cl_mouse_y && cl_mouse_y < ty + w) {
                racesnd_play_frontend_sfx(9, 0x7f);
                g_mg_hit = 1;
                g_mg_score = g_mg_score + (((MgLevel *)NFS4_BLK(g_mgl)))[g_ui_minigame_level].points;
                g_mg_hits = g_mg_hits + 1;
                if ((((MgLevel *)NFS4_BLK(g_mgl)))[g_ui_minigame_level].count <= g_mg_hits) {
                    g_ui_minigame_state = 3;
                    g_ui_minigame_level = g_ui_minigame_level + 1;
                    g_mg_timer = 0;
                }
            }
            if (g_mg_hit == 0)
                tint = 0xffffffff;
            else
                tint = 0xffff0000;
            thrashed_draw_image_tinted(g_cr_slot, g_mg_px * w + x, g_mg_py * h + y, tint);
        }
        break;
    case 3:
        if (((g_mg_timer / 32) & 1) != 0)
            ui_draw_text_shadow((unsigned char *)(&DAT_00594a7b), x + w * 2, y + h + 5, 2, 0xffffeeee);
        if (400 < g_mg_timer) {
            g_mg_timer = 0;
            g_mg_hits = 0;
            g_ui_minigame_state = 0;
        }
        break;
    case 4:
        ui_draw_text_shadow((unsigned char *)(&DAT_00594a3e), x + w * 2, y + h + 5, 2, 0xffffeeee);
        if (400 < g_mg_timer) {
            ui_draw_text_shadow((unsigned char *)(&DAT_00594a49), x + w * 2, y + h + 0x14, 2, 0xffffeeee);
            if (mouse_poll_click_key() != 0)
                ui_minigame_reset(1);
        }
        break;
    }
    x0 = x - w / 2;
    y0 = y + h;
    ui_draw_text_shadow((unsigned char *)(&DAT_00594a8b), x0, y0, 2, 0xffffeeee);
    ui_draw_number_shadow(g_mg_score, x0, y0 + 0xf, 2, 0xffffeeee);
    ui_draw_text_shadow((unsigned char *)(&DAT_00594a93), x0, y0 + 0x32, 2, 0xffffeeee);
    ui_draw_number_shadow(g_ui_minigame_level + 1, x0, y0 + 0x41, 2, 0xffffeeee);
    ui_draw_text_shadow((unsigned char *)(&DAT_00594a9a), x0, y0 + 100, 2, 0xffffeeee);
    ui_draw_number_shadow(g_mg_lives, x0, y0 + 0x73, 2, 0xffffeeee);
    if (g_mg_high < g_mg_score)
        g_mg_high = g_mg_score;
    ui_draw_text_shadow((unsigned char *)(&DAT_00594aa7), x0, y0 + 0xdc, 2, 0xffffeeee);
    ui_draw_number_shadow(g_mg_high, x0, y0 + 0xeb, 2, 0xffffeeee);
    dt = g_ticks - g_mg_tick;
    if (6 < dt)
        dt = 6;
    g_mg_tick = g_ticks;
    g_mg_timer = g_mg_timer + dt;
}

/* step the credits index forward (or back while key 0x48 is held), wrapping at the NULL entry */
/* 0x47e430 */
int ui_credits_step_entry(void)
{
    if (input_get_key_state(0x48) == 0) {
        g_ui_credits_index = g_ui_credits_index + 1;
        if (DPTR(int *, (((CredEnt *)NFS4_BLK(g_cred)))[g_ui_credits_index].tag) == NULL)
            g_ui_credits_index = 0;
    } else if (g_ui_credits_index < 1) {
        for (; DPTR(int *, (((CredEnt *)NFS4_BLK(g_cred)))[g_ui_credits_index].tag) != NULL; g_ui_credits_index = g_ui_credits_index + 1)
            ;
        g_ui_credits_index = g_ui_credits_index - 1;
    } else {
        g_ui_credits_index = g_ui_credits_index - 1;
    }
    return g_ui_credits_index;
}

/* credits screen widget: slide-in name/role over the photo, or the minigame */
/* 0x47e4c0 */
void ui_credits_draw(int x, int y, int w, int h)
{
    int x0, y0, t, n, i, xr, xn;
    char *name;

    if (g_cr_enabled == 0)
        return;
    x0 = x + 1 + w * g_cr_xmul;
    y0 = y + 1 + g_cr_ymul * h;
    if ((g_render_flags & 1) != 0)
        goto draw_text;
    if (((mouse_poll_click_key() == 0 || cl_mouse_x <= x0) || x0 + w <= cl_mouse_x) ||
        (cl_mouse_y <= y0 || y0 + h <= cl_mouse_y)) {
        if (g_cr_click != 0)
            goto count_click;
    } else {
        g_cr_click = 1;
count_click:
        if (3 < g_cr_clicks) {
            g_cr_clicks = 0;
            ui_minigame_reset(1);
        }
    }
    if (g_mg_active != 0) {
        ui_minigame_draw(x, y, w, h);
        return;
    }
draw_text:
    name = text_get((((CredEnt *)NFS4_BLK(g_cred)))[g_ui_credits_index].text_id);
    screen_set_clip_rect(x, y, w << 2, h << 2);
    xr = x0;
    xn = x0;
    if (g_cr_timer < 0xb && (g_render_flags & 1) == 0 && (g_render_flags & 8) == 0) {
        t = 10 - g_cr_timer;
        xr = x0 + t * 0x1e;
        xn = x0 + t * -0x1e;
    }
    t = g_cr_timer;
    if (t < 0xf && g_cr_paused == 0 && (g_render_flags & 1) == 0 && (g_render_flags & 8) == 0) {
        if (t < 0xb)
            n = 6;
        else
            n = 6 - (t - 10);
        for (i = 0; i < n; i = i + 1) {
            fe_draw_text_aligned((unsigned char *)(name + 1), (xn + 1 + i * -0x19) - n, y0 + h + 0x1a, 0, 0,
                                 0xffffffff);
            if (g_lang == 0)
                fe_draw_text_aligned((unsigned char *)DPTR(char *, (((CredEnt *)NFS4_BLK(g_cred)))[g_ui_credits_index].role), n + xr + 1 + i * 0x19, y0 + h + 7,
                                     0, 0, 0xff34f9d5);
        }
    }
    ui_draw_text_shadow((unsigned char *)(name + 1), xn, y0 + h + 0x19, 0, 0xffffffff);
    if (g_lang == 0)
        ui_draw_text_shadow((unsigned char *)DPTR(char *, (((CredEnt *)NFS4_BLK(g_cred)))[g_ui_credits_index].role), xr, y0 + h + 5, 0, 0xff34f9d5);
    thrashed_draw_image_tinted(g_cr_slot, x0, y0, 0xffffffff);
    screen_set_clip_rect(0, 0, 0x280, 0x1e0);
}

/* credits screen: scrolling text lines (text ids 0x73c..0x93a; '<' gold, '>' white, else wrapped) */
/* 0x47e7b0 */
void ui_credits_draw_scroll_text(int x, int y, int w, int h)
{
    int x0, w0, pos, lo, hi, id, visible, wrapped;
    unsigned char *line;

    if (g_cr_enabled != 1) {
        x0 = x + 2;
        w0 = w + -4;
        pos = g_cr_scroll;
        if ((g_render_flags & 1) == 0 && (g_render_flags & 8) == 0) {
            lo = -0xf;
            hi = h;
        } else {
            lo = 0;
            hi = h + -0xf;
        }
        screen_set_clip_rect(x0, y, w0, h);
        for (id = 0x73c; id < 0x93b; id = id + 1) {
            if (lo < pos && pos < hi)
                visible = 1;
            else
                visible = 0;
            line = (unsigned char *)text_get(id);
            if (*line == '<') {
                if (visible != 0)
                    fe_draw_text_aligned(line + 1, x0 + w0 / 2, pos + y, 0, 1, 0xff34f9d5);
            } else if (*line == '>') {
                if (visible != 0)
                    fe_draw_text_aligned(line + 1, x0 + w0 / 2, pos + y, 0, 0, 0xffffffff);
            } else {
                if ((short)fe_text_width((char *)line, 0) < w + -0x1c) {
                    if (visible != 0)
                        fe_draw_text_aligned(line, x0 + w0 / 2, pos + y, 0, 2, 0xff5abeff);
                } else {
                    if (visible == 0)
                        fe_text_wrap_measure(line, 0, w + -0x1c, (int *)0, &wrapped, (int *)0);
                    else
                        fe_text_wrap_draw_lines(line, 0, 0xff5abeffu, x + 0xe, pos + y, w + -0x1c,
                                                (int *)0, &wrapped, (int *)0, 0);
                    pos = pos + wrapped;
                }
            }
            pos = pos + 0xf;
        }
        if (pos < lo)
            g_cr_scroll = g_cr_scroll0;
        screen_set_clip_rect(0, 0, 0x280, 0x1e0);
        if (input_get_key_state(0x48) == 0) {
            if (input_get_key_state(0x50) != 0) {
                g_cr_scroll = g_cr_scroll - 0x14;
                return;
            }
            if (g_cr_paused == 0)
                g_cr_scroll = g_cr_scroll - 1;
        } else if (g_cr_scroll < g_cr_scroll0) {
            g_cr_scroll = g_cr_scroll + 0x14;
            return;
        }
    }
}

/* per-frame credits screen: PAUSE/CREDITMODE entries, advance to the next photo on timer expiry */
/* 0x47e9e0 */
int ui_credits_update_photo(MenuScreen *screen)
{
    unsigned char *e;
    int t, limit, idx;
    unsigned int *fsh;
    unsigned int r;
    char path[260];
    void *saved;
    char *dir;
    char *name;

    t = g_cr_timer;
    if (g_cr_enabled != 0) {
        if (g_mg_active == 0) {
            e = FIND(screen, (&DAT_00594ac4));
            if (e != NULL)
                EFLAGS(e) &= 0xfe;
            e = FIND(screen, (&DAT_00594aca));
            if (e != NULL)
                EFLAGS(e) &= 0x7e;
            if (g_cr_paused != 0 && input_get_key_state(0x50) == 0) {
                if (input_get_key_state(0x48) == 0) {
                    t = g_cr_timer;
                    if (9 < t)
                        goto done;
                }
            }
            if (input_get_key_state(0x50) == 0 && input_get_key_state(0x48) == 0)
                limit = 0x3c;
            else
                limit = 10;
            t = g_cr_timer + 1;
            if (limit < t) {
                g_cr_timer = 0;
                if (g_cr_click == 0) {
                    g_cr_clicks = 0;
                } else {
                    g_cr_clicks = g_cr_clicks + 1;
                    g_cr_click = 0;
                }
                name = (&DAT_00594ad5);
                saved = g_cached_qfs;
                dir = main_get_dir_string(0xb);
                sprintf(path, (&DAT_00594ae0), dir, name);
                g_cached_qfs = menu_load_cached_file(path);
                idx = ui_credits_step_entry();
                fsh = (unsigned int *)(fsh_find_entry_by_tag_b(g_cached_qfs, DPTR(int *, (((CredEnt *)NFS4_BLK(g_cred)))[idx].tag)));
                g_cr_slot = (short)thrashed_load_image_into_atlas(fsh, g_cr_slot);
                r = rand_step();
                g_cr_xmul = (short)((r & 1) + 1);
                r = rand_step();
                t = g_cr_timer;
                g_cr_ymul = (short)((r & 1) + 1);
                g_cached_qfs = saved;
            }
        } else {
            e = FIND(screen, (&DAT_00594ab3));
            if (e != NULL)
                EFLAGS(e) |= 1;
            e = FIND(screen, (&DAT_00594ab9));
            if (e != NULL)
                EFLAGS(e) |= 0x81;
            t = g_cr_timer;
        }
    }
done:
    g_cr_timer = t;
    return 0;
}

/* PAUSE button: flip the pause flag and set the label (text 10 / 11) */
/* 0x47ebe0 */
int ui_credits_toggle_pause(void *widget)
{
    int id;
    char *label;

    if (g_cr_paused == 0)
        id = 0xb;
    else
        id = 10;
    g_cr_paused = (g_cr_paused == 0);
    label = text_get(id);
    *(char **)PSLOT(MenuEntry, widget, 0x5c) = label;
    return 2;
}

/* credits screen init: reset state, load the first photo, hook the PAUSE button */
/* 0x47ec30 */
int ui_credits_screen_init(MenuScreen *screen)
{
    unsigned char *e;
    char path[260];
    void *saved;
    int slot;
    char *dir;
    char *name;

    g_cr_click = 0;
    g_cr_clicks = 0;
    g_mg_active = 0;
    g_cr_scroll0 = 200;
    g_cr_ymul = 1;
    g_cr_xmul = 1;
    if (g_cr_paused == 0) {
        g_cr_scroll = 200;
        g_ui_credits_index = g_cr_paused;
        g_cr_enabled = g_cr_paused;
    }
    fe_key_block_arrows();
    name = (&DAT_00594ae5);
    saved = g_cached_qfs;
    dir = main_get_dir_string(0xb);
    sprintf(path, (&DAT_00594af0), dir, name);
    g_cached_qfs = menu_load_cached_file(path);
    slot = thrashed_find_or_load_image((char *)DPTR(int *, (((CredEnt *)NFS4_BLK(g_cred)))[g_ui_credits_index].tag));
    g_cr_slot = (short)slot;
    g_cached_qfs = saved;
    e = FIND(screen, (&DAT_00594af5));
    if (e != NULL) {
        *(void **)PSLOT(MenuEntry, e, 0x84) = (void *)ui_credits_toggle_pause;
        *(char **)PSLOT(MenuEntry, e, 0x5c) = text_get(10);
        EFLAGS(e) &= 0xfe;
    }
    e = FIND(screen, (&DAT_00594afb));
    if (e != NULL)
        EFLAGS(e) &= 0x7e;
    return 0;
}

/* callback that just re-allows the arrow keys */
/* 0x47ed60 */
int ui_allow_arrow_keys_cb(void)
{
    fe_key_allow_arrows();
    return 0;
}

/* 1 if `name` is one of the space-separated words of `list` */
/* 0x47ed80 */
int ui_str_list_contains(char *list, char *name)
{
    char buf[512];
    char *tok;

    if (list != NULL && name != NULL) {
        strcpy(buf, list);
        for (tok = strtok(buf, " "); tok != NULL; tok = strtok(NULL, " ")) {
            if (strcmp(tok, name) == 0)
                return 1;
        }
    }
    return 0;
}

/* index (relative to the screen's first entry) of the entry whose codelink list has `name`; -1 if none */
/* 0x47ee00 */
int ui_find_entry_index_by_name(MenuScreen *rec, char *name)
{
    int i = 0;

    for (;;) {
        int first = rec->first_entry;
        if (g_menu_entries[i + first].hdr.kind == 0)
            return -1;
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &g_menu_entries[i + first].hdr, codelink), name) != 0)
            break;
        i = i + 1;
    }
    return i;
}

/* the entry of the screen whose codelink list has `name`; NULL if none */
/* 0x47ee80 */
MenuEntry *ui_find_entry_by_name(MenuScreen *rec, char *name)
{
    int i = rec->first_entry;

    for (;;) {
        if (g_menu_entries[i].hdr.kind == 0)
            return (MenuEntry *)0;
        if (ui_str_list_contains(PFIELD(MenuEntryHeader, &g_menu_entries[i].hdr, codelink), name) != 0)
            break;
        i = i + 1;
    }
    return g_menu_entries + i;
}

/* word 7 of an entry record, only for the kinds 4, 6, 0x16, 0x1e, 0x1f; else 0 */
/* 0x47ef10 */
unsigned int ui_entry_kind_get_field7(unsigned int *p)
{
    switch (p[0]) {
    case 4:
    case 6:
    case 0x16:
    case 0x1e:
    case 0x1f:
        return p[7];
    }
    return 0;
}

/* enable two named entries depending on game state */
/* 0x47ef50 */
int ui_enable_entries_by_state(MenuScreen *screen)
{
    unsigned char *e;

    e = FIND(screen, (&DAT_00595150));
    if (e != NULL && g_islan != 0)
        EFLAGS(e) |= 1;
    e = FIND(screen, (&DAT_00595157));
    if (e != NULL && 1 < g_conntype)
        EFLAGS(e) |= 0x81;
    return 0;
}

/* copy the callbacks of the preset named like the screen (table 0x5b3d44) into the screen */
/* 0x47efb0 */
void ui_apply_named_preset(MenuScreen *rec)
{
    unsigned int *p = (unsigned int *)NFS4_BLK(g_presets);  /* block words (4 bytes): the flags word p[6] is not a pointer (ptr64, R09b T10) */

    for (;;) {
        if (PRESET_W(p, 0) == NULL)
            return;
        if (nfs4_stricmp(PRESET_W(p, 0), rec->name) == 0)
            break;
        p = p + 7;
    }
    *(char **)PSLOT(MenuScreen, rec, 0x0) = PRESET_W(p, 1);
    *(char **)PSLOT(MenuScreen, rec, 0x4) = PRESET_W(p, 2);     /* unk_04 (int in the TSV) holds a function pointer in the gridtest preset */
    *(char **)PSLOT(MenuScreen, rec, 0x8) = PRESET_W(p, 3);
    *(char **)PSLOT(MenuScreen, rec, 0xc) = PRESET_W(p, 4);
    *(char **)PSLOT(MenuScreen, rec, 0x10) = PRESET_W(p, 5);
    if ((*(unsigned int *)(p + 6) & 1) != 0)
        *(unsigned char *)&rec->flags = *(unsigned char *)&rec->flags | 4;
    rec->music_state = (short)(*(unsigned short *)(p + 6) & 0xf0);
}

/* 1 if the preset named `name` has flag bit 1 */
/* 0x47f060 */
int ui_named_preset_flag2(char *name)
{
    unsigned int *p = (unsigned int *)NFS4_BLK(g_presets);

    for (;;) {
        if (PRESET_W(p, 0) == NULL)
            return 0;
        if (nfs4_stricmp(PRESET_W(p, 0), name) == 0)
            break;
        p = p + 7;
    }
    if ((*(unsigned int *)(p + 6) & 2) == 0)
        return 0;
    return 1;
}

/* track list slot: enable (flag 1, text id idx+0x12d) */
/* 0x47f0b0 */
void ui_list_enable_slot(int idx)
{
    (&DAT_005b4742)[idx] = 1;
    (&DAT_005b471a)[idx] = (short)idx + 0x12d;
}

/* track list slot: disable; then (single player or alt) move the selection to the next enabled slot */
/* 0x47f0e0 */
void ui_list_disable_slot(int idx)
{
    int i;

    (&DAT_005b4742)[idx] = 0;
    if (g_conntype < 2 || g_is_host != 0) {
        for (i = g_track; (((short *)&DAT_005b4742))[i] == 0; i = (i + 1) % 0x13)
            ;
        g_track = i;
    }
}

/* store the pair (a, b) of slot idx */
/* 0x47f150 */
void ui_list_set_pair(int idx, unsigned short a, unsigned short b)
{
    (&DAT_005b476a)[idx] = a;
    (&DAT_005b4792)[idx] = b;
}

/* pair array 1 or 2 (0x5b476a / 0x5b4792), else NULL */
/* 0x47f180 */
void *ui_list_get_pair_array(unsigned int which)
{
    if (which != 0) {
        if (which < 2)
            return (((char *)&DAT_005b476a));
        if (which == 2)
            return (((char *)&DAT_005b4792));
    }
    return (void *)0;
}

/* multiplayer grid table lookup by name: value field */
/* 0x47f1c0 */
void *ui_multgrid_get_value(char *name)
{
    int i = 0;

    if (name != NULL) {
        for (; DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name) != NULL; i = i + 1) {
            if (strcmp(name, DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name)) == 0)
                break;
        }
        if (DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name) != NULL)
            return DPTR(void *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].value);
    }
    return (void *)0;
}

/* multiplayer grid table lookup by name: ptr field */
/* 0x47f250 */
void *ui_multgrid_get_ptr(char *name)
{
    int i = 0;

    if (name != NULL) {
        for (; DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name) != NULL; i = i + 1) {
            if (strcmp(name, DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name)) == 0)
                break;
        }
        if (DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name) != NULL)
            return DPTR(void *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].ptr);
    }
    return (void *)0;
}

/* number of u16 entries (until 0) of the list of the named grid */
/* 0x47f2e0 */
int ui_multgrid_count_entries(char *name)
{
    void *list;
    void *out;
    int n;

    list = ui_multgrid_get_list(name, &out);
    for (n = 0; *(short *)((char *)list + n * 2) != 0; n = n + 1)
        ;
    return n;
}

/* multiplayer grid table lookup by name: list field; the extra field goes to *out */
/* 0x47f320 */
void *ui_multgrid_get_list(char *name, void *out)
{
    int i = 0;

    if (name != NULL) {
        for (; DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name) != NULL; i = i + 1) {
            if (strcmp(name, DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name)) == 0)
                break;
        }
        if (DPTR(char *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].name) != NULL) {
            *(void **)out = DPTR(void *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].extra);
            return DPTR(void *, (((MultGrid *)NFS4_BLK(g_multgrid)))[i].list);
        }
    }
    return (void *)0;
}

/* key callback for the joystick screen's cancel button: Enter clears the cancel flag, then default button key, whose
   value menu_handle_key uses (the EAX of the original's last call, spec A10) */
/* 0x47f3c0 */
int ui_forward_key_clear_flag(void *a, MenuScreen *b, short key)
{
    if (key == 0xd)
        g_joy_cancel = 0;
    return fewid_button_key((MenuEntryButton *)a, b, key);
}

/* write the two axis values (a, b scaled by the slider factor, truncated) to the device if they changed */
/* 0x47f400 */
void ui_joy_commit_axis_pair(float a, float b, int dev, int axis)
{
    int *p = (int *)(JOYDEV(dev) + 0x48 + axis * 8);
    int v1 = (int)(a * DAT_00595f92);
    int v2 = (int)(b * DAT_00595f92);

    if (p[1] != v1) {
        p[1] = v1;
        dinput_write_axis_prop(dev, axis, 1, p[1]);
    }
    if (p[0] != v2) {
        p[0] = v2;
        dinput_write_axis_prop(dev, axis, 0, p[0]);
    }
}

/* index 0..7 of the slider entry pointer `v` in the table 0x7266c8 (0 if absent) */
/* 0x47f4a0 */
unsigned int ui_find_slot_index_of_value(void *v)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (v == (void *)(&g_sld)[i])
            return i;
    }
    return 0;
}

/* two-thumb axis slider changed: keep the thumbs consistent (1-v0 vs v1), cache and commit */
/* 0x47f560 */
void ui_joy_axis_slider_changed(void *slider)
{
    void *callback;
    unsigned int dev;
    CC_F32 float v0, v1;
    CC_F32 float d;
    float *cache = &DAT_007266e8;

    callback = *(void **)PSLOT(MenuEntry, slider, 0x88);
    dev = ui_find_slot_index_of_value(slider);
    v0 = slider_get_value(slider, 0);
    v1 = slider_get_value(slider, 1);
    d = (float)fabs((1.0 - v0) - v1);
    if (!((1.0 - v0) < v1) && *(int *)&d >= 0x3dcccccd)
        goto commit;
    slider_set_callback(slider, (void *)0);
    if (v0 == cache[dev * 2]) {
        if (v1 != cache[dev * 2 + 1]) {
            v1 = (float)((1.0 - v0) + DAT_00595f96);
            slider_set_value(slider, v1, 1);
        }
    } else {
        v0 = (float)((1.0 - v1) + DAT_00595f96);
        slider_set_value(slider, v0, 0);
    }
    slider_set_callback(slider, callback);
commit:
    v0 = slider_get_value(slider, 0);
    v1 = slider_get_value(slider, 1);
    cache[dev * 2] = v0;
    cache[dev * 2 + 1] = v1;
    ui_joy_commit_axis_pair(v0, v1, DAT_0072672c, dev);
}

/* draw callback of a joystick slider: refresh its third thumb from the polled state, then draw. menu_draw_entries
   uses the value: the slider_draw one, the EAX of the original's last call (spec A10) */
/* 0x47f6a0 */
int ui_apply_slot_setting(void *obj, int arg)
{
    void *callback;
    unsigned int idx;
    CC_F32 float v;

    idx = ui_find_slot_index_of_value(obj);
    callback = *(void **)PSLOT(MenuEntry, obj, 0x88);
    slider_set_callback(obj, (void *)0);
    dinput_poll_joystick(DAT_0072672c, &DAT_00726730);
    v = (float)(1.0 - (float)(&DAT_00726780)[idx] * DAT_00595f9a);
    slider_set_value(obj, v, 2);
    slider_set_callback(obj, callback);
    return slider_draw(obj, arg);
}

/* enable/disable the 8 axis sliders for device `dev` and load their values */
/* 0x47f730 */
void ui_joy_setup_axis_sliders(int init, int dev)
{
    short n = 0;
    char *devp = (char *)0;
    int i;
    int *vals;

    if (init != 0) {
        g_joy_prev_dev = dev;
        DAT_0072672c = dev;
        devp = JOYDEV(dev);
        for (i = 0; i < 8; i++) {
            if ((&g_sld)[i] == NULL)
                continue;
            if (g_fe_alt_render_mode == 0)
                (&g_sld)[i][0x59] = 1;
            if (devp == NULL || (*(unsigned int *)(devp + 0x40) & (1 << (i & 0x1f))) == 0) {
                slider_set_callback((&g_sld)[i], (void *)0);
                *(void **)PSLOT(MenuEntry, (&g_sld)[i], 0x44) = (void *)slider_draw;
                (&g_sld)[i][8] |= 0x80;
            } else {
                vals = (int *)(JOYDEV(DAT_0072672c) + 0x48 + i * 8);
                slider_set_callback((&g_sld)[i], (void *)ui_joy_axis_slider_changed);
                *(void **)PSLOT(MenuEntry, (&g_sld)[i], 0x44) = (void *)ui_apply_slot_setting;
                (&g_sld)[i][8] &= 0x7f;
                *(short *)((&g_sld)[i] + 0x5c) = n;
                n = n + 1;
                slider_set_callback((&g_sld)[i], (void *)0);
                slider_set_value((&g_sld)[i], (float)vals[1] * DAT_00595f9e, 0);
                slider_set_value((&g_sld)[i], (float)vals[0] * DAT_00595f9e, 1);
                slider_set_callback((&g_sld)[i], (void *)ui_joy_axis_slider_changed);
            }
        }
    }
}

/* device list click: default popup-list handler, then rebuild the sliders if the device changed */
/* 0x47f8f0 */
int ui_joy_list_click_refresh(void *a, MenuScreen *b, unsigned short c)
{
    int r;

    r = fewid_popuplist_key((MenuEntryDroplist *)a, b, c);
    if (g_joy_prev_dev != DAT_0072672c)
        ui_joy_setup_axis_sliders(b != NULL, DAT_0072672c);   /* only tested for nonzero */
    return r;
}

/* device list key: default button key handler, then rebuild the sliders if the device changed */
/* 0x47f940 */
int ui_joy_list_key_refresh(void *a, MenuScreen *b, short key)
{
    int r;

    r = fewid_button_key((MenuEntryButton *)a, b, key);
    if (g_joy_prev_dev != DAT_0072672c)
        ui_joy_setup_axis_sliders(b != NULL, DAT_0072672c);   /* only tested for nonzero */
    return r;
}

/* joystick setup screen init: find the 8 axis sliders, back up the device settings */
/* 0x47f990 */
int ui_joy_screen_init(MenuScreen *screen)
{
    unsigned char *e;
    int i;

    if (screen != NULL) {
        if (g_fe_alt_render_mode != 0)
            fe_text_set_params23(0.6f);
        ctrlcfg_init_device_slots();
        g_joy_cancel = 1;
        e = FIND(screen, (&DAT_00595fa2));
        if (e != NULL)
            *(void **)PSLOT(MenuEntry, e, 0x48) = (void *)ui_forward_key_clear_flag;
        for (i = 0; i < g_joy_ndev; i = i + 1)
            bcopy(JOYDEV(i) + 0x48, (char *)&DAT_007267b4 + i * 0x40, 0x40);
        memclear(NFS4_BLK(g_sld), 0xec);
        DATA_CLEARED(NFS4_BLK(g_sld), 0xec);
        (&g_sld)[0] = FIND(screen, (&DAT_00595fae));
        (&g_sld)[1] = FIND(screen, (&DAT_00595fba));
        (&g_sld)[2] = FIND(screen, (&DAT_00595fc6));
        (&g_sld)[3] = FIND(screen, (&DAT_00595fd2));
        (&g_sld)[4] = FIND(screen, (&DAT_00595fe1));
        (&g_sld)[5] = FIND(screen, (&DAT_00595ff0));
        (&g_sld)[6] = FIND(screen, (&DAT_00595fff));
        (&g_sld)[7] = FIND(screen, (&DAT_0059600c));
        ui_joy_setup_axis_sliders(screen != NULL, 0);   /* the original passes the screen pointer; only != 0 is tested */
        e = FIND(screen, (&DAT_00596019));
        if (e != NULL) {
            if (g_fe_alt_render_mode == 0)
                *(void **)PSLOT(MenuEntry, e, 0x48) = (void *)ui_joy_list_click_refresh;
            else
                *(void **)PSLOT(MenuEntry, e, 0x48) = (void *)ui_joy_list_key_refresh;
        }
    }
    return 0;
}

/* on cancel (flag clear): restore the backed-up axis settings and re-apply them to the device */
/* 0x47fb20 */
int ui_joy_screen_restore_saved(void)
{
    int d, a;

    if (g_joy_cancel == 0) {
        for (d = g_joy_cancel; d < g_joy_ndev; d = d + 1) {
            bcopy((char *)&DAT_007267b4 + d * 0x40, JOYDEV(d) + 0x48, 0x40);
            for (a = 0; a < 8; a = a + 1) {
                if (((1 << (a & 0x1f)) & *(unsigned int *)(JOYDEV(d) + 0x40)) != 0) {
                    dinput_write_axis_prop(d, a, 1, *(int *)((char *)&DAT_007267b8 + d * 0x40 + a * 8));
                    dinput_write_axis_prop(d, a, 0, *(int *)((char *)&DAT_007267b4 + d * 0x40 + a * 8));
                }
            }
        }
    }
    return 0;
}
