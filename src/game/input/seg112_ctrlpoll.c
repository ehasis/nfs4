/* seg112: controller polling (ctrlpoll_*): action bindings, per-frame input history rings,
   packed per-player input state. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>

/* binding word: low byte = device kind (index into g_bind_fns, 0 = unused, 4 = keyboard),
   bits 28.. = device id */
typedef int (*bind_fn)(unsigned int binding);


/* call the device read function of a binding */
#define BIND_CALL(b)      (((bind_fn *)&g_bind_fns))[(signed char)(b)]((b))

/* copies the settings of the active controller preset into the action binding slots (the two
   player-1 steering slots swap with g_swap_players) and computes the engine sound slots */
/* 0x4de9b0 */
void ctrlpoll_load_bindings_from_config(void)
{
    unsigned int *s;

    s = (unsigned int *)ctrlpreset_get_settings(g_conntype);
    if (g_conntype == 1) {
        if (g_mirror != 0) {
            ctrlpoll_set_action_binding(1, s[1]);
            ctrlpoll_set_action_binding(0, s[0]);
        } else {
            ctrlpoll_set_action_binding(0, s[1]);
            ctrlpoll_set_action_binding(1, s[0]);
        }
        ctrlpoll_set_action_binding(2, s[2]);
        ctrlpoll_set_action_binding(3, s[3]);
        ctrlpoll_set_action_binding(0x34, s[9]);
        ctrlpoll_set_action_binding(0x35, s[7]);
        ctrlpoll_set_action_binding(4, s[4]);
        ctrlpoll_set_action_binding(5, s[8]);
        ctrlpoll_set_action_binding(8, s[5]);
        ctrlpoll_set_action_binding(9, s[6]);
        ctrlpoll_set_action_binding(7, s[10]);
        ctrlpoll_set_action_binding(0xb, s[0xb]);
        ctrlpoll_set_action_binding(10, s[0xc]);
        ctrlpoll_set_action_binding(0x38, s[0xd]);
        ctrlpoll_set_action_binding(0x3a, s[0xe]);
        ctrlpoll_set_action_binding(6, s[0xf]);
        ctrlpoll_set_action_binding(0xc, s[0x10]);
        ctrlpoll_set_action_binding(0xd, s[0x11]);
        ctrlpoll_set_action_binding(0xe, s[0x12]);
        if (g_mirror == 0) {
            ctrlpoll_set_action_binding(0xf, s[0x14]);
            ctrlpoll_set_action_binding(0x10, s[0x13]);
        } else {
            ctrlpoll_set_action_binding(0x10, s[0x14]);
            ctrlpoll_set_action_binding(0xf, s[0x13]);
        }
        ctrlpoll_set_action_binding(0x11, s[0x15]);
        ctrlpoll_set_action_binding(0x12, s[0x16]);
        ctrlpoll_set_action_binding(0x36, s[0x1c]);
        ctrlpoll_set_action_binding(0x37, s[0x1a]);
        ctrlpoll_set_action_binding(0x13, s[0x17]);
        ctrlpoll_set_action_binding(0x14, s[0x1b]);
        ctrlpoll_set_action_binding(0x17, s[0x18]);
        ctrlpoll_set_action_binding(0x18, s[0x19]);
        ctrlpoll_set_action_binding(0x16, s[0x1d]);
        ctrlpoll_set_action_binding(0x1a, s[0x1e]);
        ctrlpoll_set_action_binding(0x19, s[0x1f]);
        ctrlpoll_set_action_binding(0x39, s[0x20]);
        ctrlpoll_set_action_binding(0x3b, s[0x21]);
        ctrlpoll_set_action_binding(0x15, s[0x22]);
        ctrlpoll_set_action_binding(0x1b, s[0x23]);
        ctrlpoll_set_action_binding(0x1c, s[0x24]);
        ctrlpoll_set_action_binding(0x1d, s[0x25]);
    } else {
        if (g_mirror != 0) {
            ctrlpoll_set_action_binding(1, s[1]);
            ctrlpoll_set_action_binding(0, s[0]);
        } else {
            ctrlpoll_set_action_binding(0, s[1]);
            ctrlpoll_set_action_binding(1, s[0]);
        }
        ctrlpoll_set_action_binding(2, s[2]);
        ctrlpoll_set_action_binding(3, s[3]);
        ctrlpoll_set_action_binding(0x34, s[9]);
        ctrlpoll_set_action_binding(0x35, s[7]);
        ctrlpoll_set_action_binding(4, s[4]);
        ctrlpoll_set_action_binding(5, s[8]);
        ctrlpoll_set_action_binding(8, s[5]);
        ctrlpoll_set_action_binding(9, s[6]);
        ctrlpoll_set_action_binding(7, s[10]);
        ctrlpoll_set_action_binding(10, s[0xc]);
        ctrlpoll_set_action_binding(0xb, s[0xb]);
        ctrlpoll_set_action_binding(0x38, s[0xd]);
        ctrlpoll_set_action_binding(0x3a, s[0xe]);
        ctrlpoll_set_action_binding(6, s[0xf]);
        ctrlpoll_set_action_binding(0xc, s[0x10]);
        ctrlpoll_set_action_binding(0xd, s[0x11]);
        ctrlpoll_set_action_binding(0xe, s[0x12]);
    }
    g_snd_a = ((g_cardb_audio_slot_a == 0) ? 9 : g_cardb_audio_slot_a - 1) * 0x100 + 0x204;
    g_snd_b = ((g_audio_slot_b == 0) ? 9 : g_audio_slot_b - 1) * 0x100 + 0x204;
    g_snd_c = ((g_audio_slot_c == 0) ? 9 : g_audio_slot_c - 1) * 0x100 + 0x204;
}

/* clears the binding and history tables, loads bindings and fixed keys, then reads the
   "<dir>accel.txt" table (256 numbers; identity when the file is missing) */
/* 0x4def50 */
void ctrlpoll_init(void)
{
    char path[256];
    short *data = NULL;
    char *tok;
    int i;
    int value;

    ctrlin_init();
    memclear((&DAT_0081aac0), 0x178);
    memclear((&g_nibble), 8);
    memclear((&g_ring), 0x80);
    memclear((&g_ring2), 0x80);
    ctrlpoll_load_bindings_from_config();
    ctrlpoll_init_fixed_key_bindings();
    sprintf(path, &DAT_00599d1b, main_get_dir_string(0));      /* "%saccel.txt" */
    if (file_exists(path) != 0)
        data = file_load_alloc(path, 0x10);
    if (data == NULL) {
        for (i = 0; i < 0x100; i++)
            (&g_accel)[i] = (unsigned char)i;
    } else {
        tok = strtok((char *)data, &DAT_00599d27);              /* " \t\r\n" */
        for (i = 0; i < 0x100; i++) {
            sscanf(tok, &DAT_00599d2c, &value);                  /* "%i" */
            (&g_accel)[i] = (unsigned char)value;
            tok = strtok(NULL, &DAT_00599d2f);
        }
        mem_free(data);
    }
}

/* reads every binding of the local player(s): packs {steer, throttle, brake, buttons|code} into
   g_out, builds the 32-bit action word from the 32 fixed bindings and pushes it into g_ring */
/* 0x4df090 */
void ctrlpoll_poll_inputs(void)
{
    unsigned int *bind = (&DAT_0081aac0);
    unsigned char *out = (&DAT_0081ac38);
    unsigned char buttons, code;
    unsigned int word;
    int player, r0, r1, i;

    ctrlin_poll_joysticks();
    for (player = 0; player < 2; player++) {
        buttons = 0;
        code = 0;
        r0 = BIND_CALL(bind[0]);
        bind++;
        r1 = BIND_CALL(bind[0]);
        bind++;
        out[0] = (unsigned char)((r1 - r0) >> 1);
        out[1] = (unsigned char)BIND_CALL(bind[0]);
        bind++;
        out[2] = (unsigned char)BIND_CALL(bind[0]);
        bind++;
        if ((char)bind[0] != 0 && BIND_CALL(bind[0]) != 0)
            buttons |= 0x10;
        bind++;
        if ((char)bind[0] != 0 && BIND_CALL(bind[0]) != 0)
            buttons |= 0x20;
        bind++;
        for (i = 1; i <= 9; i++) {          /* nine more bindings: the last one pressed gives the code */
            if ((char)bind[0] != 0 && BIND_CALL(bind[0]) != 0)
                code = (unsigned char)i;
            bind++;
        }
        out[3] = buttons | code;
        out += 4;
        if (g_conntype != 1) {
            bind += 15;
            break;
        }
    }
    word = 0;
    for (i = 0; i < 0x20; i++) {
        word >>= 1;
        if ((char)bind[0] != 0 && ctrlin_binding_active(bind[0]) != 0)
            word |= 0x80000000u;
        bind++;
    }
    /* the word first, then the counter that shows it: the original counts first, and the game's thread could read the
       word of 32 polls ago (spec R11a T07, D8) */
    *(volatile unsigned int *)&(&g_ring)[(g_frame_timer + 1) & 0x1f] = word;
    MEM_PUBLISH();
    *(volatile int *)&g_frame_timer = g_frame_timer + 1;
    ctrlpoll_submit_input_state();
}

/* fetches the remote input of a player into g_remote_in; keeps the nibble state of the player
   (an unchanged non-zero nibble is cleared from the received byte) */
/* 0x4df400 */
void ctrlpoll_fetch_remote_state(int player)
{
    inpsync_get_current_input(player, ((unsigned int *)&g_remote_in));
    if ((&g_nibble)[player] == 0) {
        (&g_nibble)[player] = g_in_cmd & 0xf;
        return;
    }
    (&g_nibble)[player] = g_in_cmd & 0xf;
    g_in_cmd &= 0xf0;
}

/* menu navigation: nibble 3 steps the index up (below count - 1), nibble 4 steps it down.
   Only AL of the result is used by the caller. */
/* 0x4df460 */
unsigned char ctrlpoll_nav_step_index(unsigned char index, int count)
{
    if ((g_in_cmd & 0xf) == 3) {
        if ((int)index < count - 1)
            index++;
    } else if ((g_in_cmd & 0xf) == 4) {
        if (index > 0)
            index--;
    }
    return index;
}

/* nibble 3: 0 -> 1, 1 -> 2; nibble 4: 1 -> 0, above 1 -> 1 */
/* 0x4df4b0 */
unsigned char ctrlpoll_nav_step_value(unsigned char value)
{
    if ((g_in_cmd & 0xf) == 3) {
        if (value == 0)
            value = 1;
        else if (value == 1)
            value = 2;
    } else if ((g_in_cmd & 0xf) == 4) {
        if (value == 1)
            value = 0;
        else if (value > 1)
            value = 1;
    }
    return value;
}

/* bit test in the second history ring (twin of ctrlpoll_action_down_or_pressed, no callers):
   edge == 0 held, else newly pressed (not set in the previous frame) */
/* 0x4df520 */
int ctrlpoll_action2_down_or_pressed(unsigned char bit, int edge)
{
    unsigned int mask = 1u << (bit & 0x1f);
    unsigned int cur = (&g_ring2)[g_sim_input_frame & 0x1f];

    if (edge != 0) {
        if ((cur & mask & ~(&g_ring2)[(g_sim_input_frame - 1) & 0x1f]) != 0)
            return 1;
    } else if ((cur & mask) != 0) {
        return 1;
    }
    return 0;
}

/* action bit in the history ring: edge == 0 held now, edge != 0 newly pressed (not set in the
   previous frame) */
/* 0x4df590 */
int ctrlpoll_action_down_or_pressed(unsigned char bit, int edge)
{
    unsigned int mask = 1u << (bit & 0x1f);
    unsigned int cur = (&g_ring)[g_sim_input_frame & 0x1f];

    if (edge != 0) {
        if ((cur & mask & ~(&g_ring)[(g_sim_input_frame - 1) & 0x1f]) != 0)
            return 1;
    } else if ((cur & mask) != 0) {
        return 1;
    }
    return 0;
}

/* sets the action bit in the current and previous history entries (held without an edge) */
/* 0x4df600 */
void ctrlpoll_set_action_held(unsigned char bit)
{
    int prev = (g_sim_input_frame - 1) & 0x1f;
    int cur = g_sim_input_frame & 0x1f;

    (&g_ring)[prev] |= 1u << (bit & 0x1f);
    (&g_ring)[cur] |= 1u << (bit & 0x1f);
}

/* 1 when the action bit changed this frame (or the entry changed) or has been held for more than
   `delay` frames (counter g_repeat_count), else 0 */
/* 0x4df660 */
int ctrlpoll_action_auto_repeat(unsigned char bit, int delay)
{
    int count = g_repeat_count;
    int ret;

    if (((&g_ring)[g_sim_input_frame & 0x1f] & (1u << (bit & 0x1f))) != 0
        && ((&g_ring)[g_sim_input_frame & 0x1f] != (&g_ring)[(g_sim_input_frame - 1) & 0x1f] || (count++ > delay))) {
        ret = 1;
        count = 0;
    } else {
        ret = 0;
    }
    g_repeat_count = count;
    return ret;
}

/* keyboard scancode < 0x80: edge == 0 key is down, else 1 once per press (latched) */
/* 0x4df6e0 */
int ctrlpoll_key_pressed(int scancode, int edge)
{
    if (scancode < 0x80) {
        (&g_key_latch)[scancode] &= (&g_key_state)[scancode];
        if (edge == 0) {
            if ((&g_key_state)[scancode] != 0)
                return 1;
            return 0;
        }
        if ((&g_key_state)[scancode] != 0 && (&g_key_latch)[scancode] == 0) {
            (&g_key_latch)[scancode] = 0xff;
            return 1;
        }
    }
    return 0;
}

/* bit 0 of the current history entry */
/* 0x4df760 */
unsigned int ctrlpoll_get_action0_state(void)
{
    return (&g_ring)[g_sim_input_frame & 0x1f] & 1;
}

/* stores the binding of an action; devices other than none (0) and keyboard (4) are registered
   (device id = bits 28..31) */
/* 0x4df780 */
void ctrlpoll_set_action_binding(int action, unsigned int binding)
{
    (&DAT_0081aac0)[action] = binding;
    if ((char)binding != 0 && (char)binding != 4)
        ctrlin_register_device(binding >> 0x1c);
}

/* fixed keyboard bindings (low byte 4 = keyboard, bits 8.. = scancode) */
/* 0x4df7d0 */
void ctrlpoll_init_fixed_key_bindings(void)
{
    DAT_0081ab3c = 0x104;
    DAT_0081ab54 = 0x5804;
    DAT_0081ab58 = 0x5704;
    DAT_0081ab74 = 0x4e04;
    DAT_0081ab78 = 0x4a04;
    DAT_0081ab70 = 0xf04;
    DAT_0081ab5c = 0x3d04;
    DAT_0081ab68 = 0x3f04;
    DAT_0081ab6c = 0x4004;
    DAT_0081ab64 = 0x4104;
    DAT_0081ab8c = 0x4204;
    DAT_0081ab80 = 0x4304;
    DAT_0081ab88 = 0x4404;
    DAT_0081ab38 = 0;
}

/* pushes the packed state of the local player(s) to the input sync layer (or the network);
   in some game modes it only counts idle frames */
/* 0x4df880 */
void ctrlpoll_submit_input_state(void)
{
    if (g_net == 2 || g_net == 3) {
        if (g_nav_enable_a == 0 && g_sim_audio_off == 0) {
            g_idle_count++;
            return;
        }
    } else {
        if (g_no_send != 0)
            return;
        if (g_conntype == 1) {
            if (inpsync_push_input(0, (unsigned int *)&(&DAT_0081ac38)[0]) != 0)
                inpsync_push_input(1, (unsigned int *)&(&DAT_0081ac38)[4]);
        } else if (g_conntype == 0) {
            inpsync_push_input(g_local_slot, (unsigned int *)&(&DAT_0081ac38)[0]);
        } else {
            netsetup_send_input((unsigned int *)&(&DAT_0081ac38)[0]);
        }
    }
}
