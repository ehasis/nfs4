/* seg141: replay recording/playback (input ring + RLE blocks, auto camera, save/load of replay files). */
#include "nfs4.h"
#include "autodrive.h"
#include <stdio.h>
#include <string.h>

/* 128 bytes = 4 blocks of 32 controller bytes (4 channels x 32 frames); passed/returned by value */
typedef struct { unsigned char b[128]; } ReplayInput;
ReplayInput replay_read_input_blocks(void);        /* 0x512bc0 */
void replay_record_input_blocks(ReplayInput in);   /* 0x513260 */

#define RING_POS(p)         (*(int *)((char *)&DAT_0082907c + (p) * 4))   /* position in the 32-entry ring of player p */
#define RING_BYTE(blk, p, i) (*(unsigned char *)((char *)&DAT_008290cc + (blk) * 0x20 + (p) * 0x80 + (i)))
#define RING(p)             (((unsigned char *)((char *)&DAT_008290cc + (p) * 0x80)))
#define RLE_SIZE            0x1e000
#define EVT_TAB(row, col)   (*(int *)((char *)&DAT_00848e98 + (row) * 0x40 + (col) * 4))
#define EVT_PENDING(slot)   (*(int *)((char *)&DAT_008524f8 + (slot) * 4))
#define CAM_AUTO(p)         (*(int *)((char *)&DAT_008294cc + (p) * 0x90))
#define CAM_START(p)        (*(int *)((char *)&DAT_008294d0 + (p) * 0x90))
#define CAM_IDX(p)          (*(int *)((char *)&DAT_008294d4 + (p) * 0x90))
#define CAM_HOLD(p)         (*(int *)((char *)&DAT_008294d8 + (p) * 0x90))
#define CAM_FLAG(p, k)      (*(int *)((char *)&DAT_008294dc + (k) * 4 + (p) * 0x90))
#define CAM_PTR_A(p)        (*(int * *)PSLOT_DATA((char *)NFS4_BLK(g_cam_active) + (p) * 4))
#define CAM_PTR_B(p)        (*(int * *)PSLOT_DATA((char *)NFS4_BLK(g_cam_obj_a) + (p) * 4))
#define G_SAVE_BYTES        0x28eac

/* camera mode currently shown to viewer p (0 if no camera object) */
static unsigned int replay_cur_camera(unsigned int p)
{
    if (CAM_PTR_B(p) == 0) {
        if (CAM_PTR_A(p) == 0)
            return 0;
        return *(unsigned int *)CAM_PTR_A(p);
    }
    return *(unsigned int *)CAM_PTR_B(p);
}

/* back to record mode; a leftover 2-player mode > 1 is reset */
/* 0x511730 */
void replay_reset_mode(void)
{
    if (g_playback_mode != 1 && g_playback_mode != 0 && 1 < g_conntype)
        g_conntype = 0;
    g_playback_mode = 0;
}

/* auto camera: picks the next camera from the event table */
/* 0x511790 */
void replay_update_auto_camera(unsigned int player)
{
    int t, expired, car, ev, k;
    int *cp;

    t = g_frame_tick - g_frame_start;
    if (t < 0)
        t = 0;
    expired = replay_camera_hold_expired(player);
    car = (*(int *)((char *)&g_local_slot2 + player * 4));
    if (t / 0x78 < 600) {
        for (k = 0; k < 0x20; k++)
            CAM_FLAG(player, k) = 1;
        ev = replay_max_event_in_range(car, t / 0x78, CAM_HOLD(player) / 0x78);
        switch (ev) {
        case 4:
            CAM_FLAG(player, 10) = 0;
            CAM_FLAG(player, 12) = 0;
            CAM_FLAG(player, 13) = 0;
            if (CAM_FLAG(player, (&g_cam_tab_auto)[CAM_IDX(player)]) == 0 || expired != 0) {
                replay_next_camera(player);
                return;
            }
            break;
        case 5:
            CAM_FLAG(player, 7) = 0;
            CAM_FLAG(player, 10) = 0;
            CAM_FLAG(player, 12) = 0;
            CAM_FLAG(player, 13) = 0;
            if (CAM_FLAG(player, (&g_cam_tab_auto)[CAM_IDX(player)]) == 0 || expired != 0) {
                replay_next_camera(player);
                return;
            }
            break;
        case 6:
            CAM_FLAG(player, 10) = 0;
            CAM_FLAG(player, 8) = 0;
            CAM_FLAG(player, 18) = 0;
            CAM_FLAG(player, 7) = 0;
            if (CAM_FLAG(player, (&g_cam_tab_auto)[CAM_IDX(player)]) == 0 || expired != 0) {
                replay_next_camera(player);
                return;
            }
            break;
        case 7:
            CAM_FLAG(player, 9) = 0;
            CAM_FLAG(player, 10) = 0;
            CAM_FLAG(player, 12) = 0;
            CAM_FLAG(player, 13) = 0;
            if (CAM_FLAG(player, (&g_cam_tab_auto)[CAM_IDX(player)]) == 0 || expired != 0) {
                replay_next_camera(player);
                return;
            }
            break;
        default:
            if (expired != 0) {
                cp = CAM_PTR_B(player) == 0 ? CAM_PTR_A(player) : CAM_PTR_B(player);
                if (*(int *)(*(char **)PSLOT_DATA((char *)cp + 4) + 0xa08) != 0)   /* cp: a camera object of the data block */
                    CAM_FLAG(player, 9) = 0;
                replay_next_camera(player);
            }
            break;
        case 9:
            k = camera_find_track_cam_index(player);
            if (k != -1 || expired != 0) {
                replay_set_player_camera(player, 0x12);
                return;
            }
            break;
        case 10:
            if ((g_car_ptrs_all[car]->prox_flags & 4) != 0) {
                replay_set_player_camera(player, 0x1f);
                return;
            }
            if (expired == 0)
                return;
            /* fall through */
        case 3:
            CAM_FLAG(player, 1) = 0;
            if (CAM_FLAG(player, (&g_cam_tab_auto)[CAM_IDX(player)]) == 0 || expired != 0) {
                replay_next_camera(player);
                return;
            }
            break;
        }
    }
}

/* run-length encodes 32 bytes into the static buffer 0x852498: n>=2 -> (n, byte) run; -(n) + n literals */
/* 0x511c30 */
unsigned char *replay_rle_encode_block(unsigned char *src, int *out_len)
{
    int n = 0, i = 0, j = 1, o = 0, k;
    unsigned char *out = (&g_out_enc);

    while (j < 0x20) {
        if (src[i] == src[j]) {
            do {
                j++;
            } while (j < 0x20 && src[i] == src[j]);
            n = j - i;
            if (n > 1) {
                out[o++] = (unsigned char)n;
                out[o++] = src[i];
                i = j;
            }
        } else {
            do {
                j++;
            } while (j < 0x20 && src[j - 1] != src[j]);
            n = j - i;
            if (n > 1) {
                n--;
                out[o++] = (unsigned char)-n;
                for (k = 0; k < n; k++)
                    out[o++] = src[i++];
            }
        }
        j = i + 1;
    }
    if (j == 0x20) {
        out[o++] = 0xff;
        out[o++] = src[i];
    }
    *out_len = o;
    return out;
}

/* true when the hold time of the current camera is over */
/* 0x511d90 */
int replay_camera_hold_expired(int player)
{
    return CAM_HOLD(player) < (g_frame_tick - g_frame_start) - CAM_START(player);
}

/* remember when the camera was picked; cams 0x12/0x1f hold 0xa0, others 0x140 */
/* 0x511df0 */
void replay_start_camera_hold(int player, unsigned int cam)
{
    CAM_START(player) = g_frame_tick - g_frame_start;
    if (0x11 < cam && (cam < 0x13 || cam == 0x1f)) {
        CAM_HOLD(player) = 0xa0;
        return;
    }
    CAM_HOLD(player) = 0x140;
}

/* inverse of the encoder: expands to 32 bytes in 0x8524d8, *consumed = bytes read */
/* 0x511e70 */
unsigned char *replay_rle_decode_block(unsigned char *src, int *consumed)
{
    int o = 0, i = 0, k;
    unsigned char *out = (&g_out_dec);
    unsigned char c;

    while (o < 0x20) {
        c = src[i];
        if ((signed char)c < 1) {
            i++;
            for (k = 0; k < -(int)(signed char)c; k++) {
                out[o] = src[i];
                o++;
                i++;
            }
        } else {
            for (k = 0; k < (signed char)c; k++) {
                out[o] = src[i + 1];
                o++;
            }
            i += 2;
        }
    }
    *consumed = i;
    return out;
}

/* 0x511f30 */
void replay_nop(void)
{
}

/* max event code of table rows start..start+count-1 (rows < 600) for a car */
/* 0x511f40 */
int replay_max_event_in_range(int player, int start, int count)
{
    int best = 0;

    for (; start < 600 && 0 < count; count--) {
        if (best < EVT_TAB(start, player))
            best = EVT_TAB(start, player);
        start++;
    }
    return best;
}

/* playback: next controller sample of a player from the ring (refilled from the RLE buffer) */
/* 0x511fa0 */
void replay_play_player_input(unsigned int player)
{
    int mode;

    if (RING_POS(player) == 0) {
        if ((&g_rle_buf)[g_cur_blk] == 0) {
            g_playback_mode = 3;
        } else {
            ReplayInput in = replay_read_input_blocks();
            memcpy(RING(player), &in, sizeof(in));
        }
    }
    mode = g_conntype;
    g_remote_in = RING_BYTE(0, player, RING_POS(player));
    g_in_byte0 = RING_BYTE(1, player, RING_POS(player));
    g_in_byte1 = RING_BYTE(2, player, RING_POS(player));
    g_in_cmd = RING_BYTE(3, player, RING_POS(player));
    RING_POS(player)++;
    if ((mode < 2 || g_local_slot != (int)player) && g_conntype != 0) {
        if (g_conntype == 1 && CAM_AUTO(player) != 0 && g_net_sync_on != 0)
            replay_update_auto_camera(player);
    } else if (CAM_AUTO(0) != 0 && g_net_sync_on != 0) {
        replay_update_auto_camera(0);
    }
    if (RING_POS(player) == 0x20)
        RING_POS(player) = 0;
}

/* menu mouse: returns 1 on a second click (button released) on the same item */
/* 0x512110 */
int replay_poll_menu_click(void)
{
    int result = 0, idx, x, y;
    unsigned int buttons;

    idx = g_ui_sel;
#ifdef NFS4_HEADLESS
    /* D34 (R08b): the headless runtime has no mouse device and dinput_poll_mouse returns without writing the
       outputs; the original reads these locals uninitialized. A mouse at rest: off the screen, no button */
    x = y = -0x4000;
    buttons = 0;
#endif
    dinput_poll_mouse(&buttons, &x, &y, NULL);
    if (hud_hit_test_button(&idx, x, y) != 0 && buttons == 0) {
        if (DAT_00829070 == 0 || g_ui_sel != idx)
            result = 0;
        else
            result = 1;
        if (replay_camera_allowed() != 0)
            g_ui_sel = idx;
    }
    DAT_00829070 = (int)buttons;
    return result;
}

/* 0x5121a0 */
int replay_camera_allowed(void)
{
    return 1;
}

/* switch every viewer to the auto camera (menu mode 0xf) */
static void replay_enter_auto_cameras(int ncams)
{
    int p, k;

    for (p = 0; p < ncams; p++) {
        CAM_AUTO(p) = 1;
        CAM_IDX(p) = 0;
        replay_start_camera_hold(p, (&g_cam_tab_auto)[CAM_IDX(p)]);
        for (k = 0; k < 0x20; k++)
            CAM_FLAG(p, k) = 1;
        camera_set_mode(p, (&g_cam_tab_auto)[CAM_IDX(p)]);
        camera_update_mode((&g_cam_tab_menu)[g_ui_cam], p);
    }
}

/* playback UI: keyboard/mouse navigation of the replay control bar */
/* 0x5121d0 */
void replay_update_playback_controls(void)
{
    int ncams, p;

    ncams = 1;
    if (g_conntype == 1)
        ncams = 2;
    if (0 < g_ui_cam_req && g_ui_cam_dirty != 0) {
        g_ui_cam = g_ui_cam_req;
        for (p = 0; p < ncams; p++) {
            CAM_AUTO(p) = 0;
            camera_set_mode(p, (&g_cam_tab_menu)[g_ui_cam]);
            camera_update_mode((&g_cam_tab_menu)[g_ui_cam], p);
            if ((&g_cam_tab_menu)[g_ui_cam] == 9)
                camera_pick_mode9_path_start(p);
        }
    }
    g_ui_cam_dirty = 0;
    if (0 < g_playback_evt) {
        g_playback_evt--;
        goto done;
    }
    if (ctrlpoll_key_pressed(0x4b, 1) != 0) {
        replay_step_camera_menu(-1);
        hud_set_mouse_to_button(g_ui_sel);
        goto done;
    }
    if (ctrlpoll_key_pressed(0x4d, 1) != 0) {
        replay_step_camera_menu(1);
        hud_set_mouse_to_button(g_ui_sel);
        goto done;
    }
    if (ctrlpoll_key_pressed(0x50, 1) == 0) {
        if (ctrlpoll_key_pressed(0x1c, 1) == 0 && replay_poll_menu_click() == 0 &&
            ctrlpoll_key_pressed(0x48, 1) == 0)
            goto done;
        g_playback_evt = 8;
        rframe_cursor_timer_start();
        switch (g_ui_sel) {
        case 0:
            if (replay_camera_allowed() != 0 && camera_select_special_buffers() == 0) {
                g_ui_cam = (g_ui_cam + 1) % 9;
                g_ui_cam_dirty = 1;
                g_ui_cam_req = g_ui_cam;
                if ((&g_cam_tab_menu)[g_ui_cam] == 0xf)
                    replay_enter_auto_cameras(ncams);
            }
            break;
        case 1:
            g_playback_speed = (g_playback_speed + 1) % 4;
            break;
        case 2:
            goto toggle;
        case 3:
            g_playback_evt = 0x18;
            sim_handle_exit_action(7);
            ctrlpoll_key_pressed(0x1c, 1);
            fe_key_flush_set(0xd);
            break;
        case 4:
            sim_enter_pause();
            ctrlpoll_key_pressed(0x1c, 1);
            fe_key_flush_set(0xd);
            break;
        }
    } else {
        rframe_cursor_timer_start();
        g_playback_evt = 8;
        if (g_ui_sel == 0) {
            if (replay_camera_allowed() != 0) {
                g_ui_cam--;
                g_ui_cam_dirty = 1;
                if (g_ui_cam < 0)
                    g_ui_cam = 8;
                g_ui_cam_req = g_ui_cam;
                if ((&g_cam_tab_menu)[g_ui_cam] == 0xf)
                    replay_enter_auto_cameras(ncams);
            }
            goto done;
        }
        if (g_ui_sel < 2) {
            g_playback_speed--;
            if (g_playback_speed < 0)
                g_playback_speed = 3;
            goto done;
        }
        if (g_ui_sel != 2)
            goto done;
toggle:
        (*(unsigned char *)&g_ui_toggle) ^= 1;
    }
done:
    if (g_sim_audio_off != 0)
        camera_update_all();
}

/* swap the live game state with the loaded replay state and start playback; always succeeds */
/* 0x512690 */
int replay_begin_playback(void)
{
    int ok = 1;
    char buf1[0x3c7 * 4], buf2[0x18 * 4 + 2], buf3[0x10 * 4 + 2];

    memcpy(buf1, ((char *)&g_lang), sizeof(buf1));
    memcpy(buf2, ((char *)&g_ko_ev_a), sizeof(buf2));
    memcpy(buf3, ((char *)&g_ko_ev_b), sizeof(buf3));
    memcpy(&g_backup_hdr, (&DAT_008295ec), 0x629 * 4);
    memcpy(((char *)&g_lang), buf1, sizeof(buf1));
    memcpy(((char *)&g_ko_ev_a), buf2, sizeof(buf2));
    memcpy(((char *)&g_ko_ev_b), buf3, sizeof(buf3));
    g_end_time = DAT_0082ae94;
    g_cur_blk = 0;
    g_net = 2;
    g_playback_mode = 2;
    if (ok == 0) {
        g_playback_mode = 0;
        g_net = 0;
    }
    g_slide = 0;
    return ok;
}

/* loads a replay file (default: <dir>replay.rp4) into the save area; returns 1 when valid */
/* 0x512770 */
int replay_load_file(char *path)
{
    char name[256];
    int handle = 0, ok = 1, buf = 0, size;

    if (path == NULL)
        sprintf(name, "%sreplay.%s", main_get_dir_string(1), "rp4");
    else
        strcpy(name, path);
    strcpy((&g_replay_path), name);
    file_open_read(name, &handle, &buf, &size);
    if (handle == 0) {
        ok = handle;
    } else {
        file_read(handle, (&DAT_008295ec), G_SAVE_BYTES);
        if (DAT_0082ae90 != 0)
            ghost_read_from_stream(handle);
        file_close(handle);
        if (gamedata_config_indices_from_ids((&DAT_008295ec)) == 0)
            ok = 0;
        if (gamedata_config_validate_racer_ids((&DAT_008295ec)) == 0)
            ok = 0;
    }
    return ok;
}

/* next auto camera (or restart the hold when not in auto mode) */
/* 0x512880 */
void replay_next_camera(int player)
{
    if (CAM_AUTO(player) == 0) {
        replay_start_camera_hold(player, replay_cur_camera(player));
    } else {
        do {
            CAM_IDX(player) = (CAM_IDX(player) + 1) % 0x15;
        } while (CAM_FLAG(player, (unsigned int)(&g_cam_tab_auto)[CAM_IDX(player)]) == 0);
        replay_set_player_camera(player, (&g_cam_tab_auto)[CAM_IDX(player)]);
    }
}

/* keep the largest pending event code of a slot */
/* 0x512980 */
void replay_note_event(int value, int slot)
{
    if (EVT_PENDING(slot) < value)
        EVT_PENDING(slot) = value;
}

/* clear/reset the buffers and camera state according to the mode; returns 7 (last loop index) */
/* 0x5129b0 */
int replay_reset_buffers(void)
{
    int r, i, j;

    if (g_playback_mode == 0 || g_playback_mode == 1) {
        for (i = 0; i < RLE_SIZE; i++)
            (&g_rle_buf)[i] = 0;
        for (i = 0; i < 0x10; i++)
            EVT_PENDING(i) = 0;
        g_cur_blk = 0;
        g_wr_pos = 0;
        for (i = 0; i < 0x10; i++)
            EVT_TAB(0, i) = 0xc;
        for (i = 1; i < 600; i++)
            for (j = 0; j < 0x10; j++)
                EVT_TAB(i, j) = 0;
    } else if (g_playback_mode == 2 || g_playback_mode == 3) {
        g_ui_toggle = 0;
        DAT_008290b4 = 0;
        g_playback_evt = 0;
        g_ui_cam_dirty = 0;
        g_cur_blk = 0;
        g_ui_sel = 2;
        if (g_playback_mode == 3) {
            g_ui_cam_dirty = (unsigned int)(g_ui_cam != 0);
        } else {
            g_playback_speed = 2;
            g_ui_cam_req = 0;
            g_ui_cam = 0;
        }
    }
    for (i = 0; i < 2; i++) {
        CAM_AUTO(i) = 1;
        CAM_START(i) = 0;
        CAM_IDX(i) = 0;
        CAM_HOLD(i) = 0;
        for (j = 0; j < 0x20; j++)
            CAM_FLAG(i, j) = 1;
    }
    r = 0;
    for (i = 0; i < 8; i++) {
        RING_POS(i) = 0;
        r = i;
    }
    return r;
}

/* decodes the next 4 RLE blocks of the buffer (one ring refill); returned by value */
/* 0x512bc0 */
ReplayInput replay_read_input_blocks(void)
{
    ReplayInput out;
    unsigned char blk[4][32];
    int used, i;

    for (i = 0; i < 4; i++) {
        memcpy(blk[i], replay_rle_decode_block((&g_rle_buf) + g_cur_blk, &used), 32);
        g_cur_blk += used;
    }
    memcpy(out.b, blk, 128);
    return out;
}

/* per-car hook from input_apply_state_to_car: record or play back */
/* 0x512d00 */
void replay_process_car(Car *car)
{
    if (car == g_car_ptrs_all[g_local_slot] && g_net == 0)
        ghost_record_car_sample(car);
    if (g_playback_mode == 0 || g_playback_mode == 1) {
        replay_record_player_input(car->racer_index);
        replay_record_frame_events();
    } else {
        replay_play_player_input(car->racer_index);
    }
}

/* recording: store the player's sample in the ring; when 32 are collected, RLE them into the buffer */
/* 0x512d70 */
void replay_record_player_input(int player)
{
    ReplayInput in;

    ctrlpoll_fetch_remote_state(player);
    autodrive_input(player);    /* spec A02: the AI may drive the player's car */
    RING_BYTE(0, player, RING_POS(player)) = g_remote_in;
    RING_BYTE(1, player, RING_POS(player)) = g_in_byte0;
    RING_BYTE(2, player, RING_POS(player)) = g_in_byte1;
    RING_BYTE(3, player, RING_POS(player)) = g_in_cmd;
    RING_POS(player)++;
    if (RING_POS(player) == 0x20) {
        RING_POS(player) = 0;
        memcpy(&in, RING(player), sizeof(in));
        replay_record_input_blocks(in);
    }
}

/* reads each car's damage record from the replay file (after the state) and applies it */
/* 0x512e40 */
void replay_load_car_damage(void)
{
    int i;
    unsigned int handle;
    int buf, v[3];
    Car *car;
    int *blob;

    file_open_read((&g_replay_path), (int *)&handle, &buf, v);
    file_set_pos_and_sync(handle, G_SAVE_BYTES);
    for (i = 0; i < g_cdb_racer_count; i++) {
        v[1] = 0;
        v[2] = 0;
        car = g_car_ptrs_all[i];
        carsetup_clear_damage_state(car);
        file_read(handle, &v[2], 4);
        file_read(handle, car->dummy_detached, 0x50);
        file_read(handle, car->damage_a, 0x28);
        if (v[2] != 0) {
            blob = mem_alloc("", v[2], 0x10);
            file_read(handle, blob, v[2]);
            mrc_apply_damage_state(car->model, blob, 1.0);
            mem_free(blob);
        }
    }
    file_close(handle);
}

/* appends the per-car damage records to a replay file */
/* 0x512f40 */
void replay_write_car_data(void *file, int offset)
{
    char name80[80], name40[40];
    int i;
    void *data;
    unsigned int size;
    FILE *f;

    if (file != 0) {
        f = (FILE *)file;
        fseek(f, offset, 0);
        for (i = 0; i < DAT_0082a72c; i++) {
            data = NULL;
            size = 0;
            cdb_load_tmp_file(i, &data, &size, name80, name40);
            fwrite(&size, 4, 1, f);
            fwrite(name80, 0x50, 1, f);
            fwrite(name40, 0x28, 1, f);
            if (data != NULL && size != 0) {
                fwrite(data, size, 1, f);
                mem_free(data);
            }
        }
    }
}

/* a replay can be saved when recording is active and nobody has finished/wrecked flags set */
/* 0x513030 */
int replay_can_save(void)
{
    if (g_be8 != 0 && (g_conntype < 2 || g_net_flag_7c4d40 == 0)) {
        if (raceres_any_player_flag() != 0)
            return 0;
        return 1;
    }
    return 0;
}

/* writes <dir>replay.rp4: state block (0x28eac bytes), then car damage data or ghost data */
/* 0x513070 */
void replay_save_to_file(void)
{
    char name[256];
    FILE *f;

    if (replay_can_save() != 0) {
        sprintf(name, "%sreplay.%s", main_get_dir_string(1), "rp4");
        if (g_playback_mode == 0)
            g_end_time = g_frame_tick;
        memcpy((&DAT_008295ec), &g_backup_hdr, 0x629 * 4);
        DAT_0082a5cc = 2;
        if (g_loaded_flag == 1 && g_trackmode != 4)
            DAT_0082ae90 = 1;
        else
            DAT_0082ae90 = 0;
        DAT_0082ae94 = g_end_time;
        gamedata_config_ids_from_indices((&DAT_008295ec));
        gamedata_config_racers_to_ids((&DAT_008295ec));
        file_save_buffer(name, (&DAT_008295ec), G_SAVE_BYTES);
        if (g_trackmode == 4) {
            f = nfs4_fopen(name, "rb+");
            if (f != NULL) {
                replay_write_car_data(f, G_SAVE_BYTES);
                fclose(f);
            }
        } else if (g_loaded_flag == 1) {
            f = nfs4_fopen(name, "rb+");
            if (f != NULL) {
                ghost_write_to_stream(f, G_SAVE_BYTES);
                fclose(f);
            }
        }
    }
}

/* switch viewer to camera cam, applying it only if it differs from the current one */
/* 0x5131b0 */
void replay_set_player_camera(unsigned int player, unsigned int cam)
{
    int mode;

    replay_start_camera_hold(player, cam);
    if (replay_cur_camera(player) != cam) {
        if (cam == 0x1f) {
            mode = 0x1f;
        } else {
            camera_set_mode(player, cam);
            mode = 0;
        }
        camera_set_override_mode(player, mode);
        camera_update_mode(cam, player);
        if (cam == 9)
            camera_pick_mode9_path_start(player);
    }
}

/* recording: RLE-encode 4 blocks onto the buffer; when it is full, stop recording (mode 1) */
/* 0x513260 */
void replay_record_input_blocks(ReplayInput in)
{
    int len, i;
    unsigned char *enc;

    if (g_wr_pos + 0x80 < RLE_SIZE) {
        for (i = 0; i < 4; i++) {
            enc = replay_rle_encode_block(&in.b[i * 32], &len);
            memcpy((&g_rle_buf) + g_wr_pos, enc, len);
            g_wr_pos += len;
        }
    } else {
        g_end_time = g_frame_tick;
        g_playback_mode = 1;
    }
}

/* 0x5133a0 */
void replay_autosave_if_idle(void)
{
    if (g_load_abort == 0 && (g_playback_mode == 1 || g_playback_mode == 0))
        replay_save_to_file();
}

/* recording: classify per-car events of the current time slot (row = time/0x78) */
/* 0x5133e0 */
void replay_record_frame_events(void)
{
    int row, car, c, found;
    Car *pc;

    if (g_playback_mode == 0) {
        row = 0;
        if (-1 < g_frame_tick - g_frame_start)
            row = g_frame_tick - g_frame_start;
        row = row / 0x78;
        if (row < 299) {
            for (car = 0; car < g_all_car_count; car++) {
                pc = g_car_ptrs_all[car];
                c = 0xd;
                found = 0;
                for (;;) {
                    c--;
                    if (c == 0 || found != 0)
                        break;
                    switch (c) {
                    case 6:
                        if (0x20 < (unsigned short)pc->airborne_count)
                            found = c;
                        break;
                    case 7:
                        if (pc->crash_timer != 0)
                            found = c;
                        break;
                    case 8:
                        found = c;
                        break;
                    case 9:
                        if (camera_find_track_cam_index(pc->racer_index & 1) != -1)
                            found = c;
                        break;
                    case 10:
                        if (EVT_PENDING(car) != 0) {
                            found = EVT_PENDING(car);
                            EVT_PENDING(car) = 0;
                        }
                        break;
                    case 11:
                        if ((pc->flags & 1) != 0 && pc->race_state == 3)
                            found = c;
                        break;
                    }
                }
                if (EVT_TAB(row, car) < found)
                    EVT_TAB(row, car) = found;
            }
        }
    }
}

/* menu selection step with wrap 0..4 (skipping disallowed entries) */
/* 0x513580 */
void replay_step_camera_menu(int dir)
{
    int v = g_ui_sel;

    do {
        v += dir;
        if (4 < v)
            v = 0;
        if (v < 0)
            v = 4;
    } while (replay_camera_allowed() == 0 && v != g_ui_sel);
    g_ui_sel = v;
}
