/* seg057: controller input (ctrlin_*): joystick polling, device list, binding queries. */
#include "nfs4.h"

/* per-device state: 16 devices x 0x84 bytes at 0x682b84 */
typedef int (*binding_fn)(unsigned int);

/* clears the device states and terminates the device list */
/* 0x4668c0 */
void ctrlin_init(void)
{
    memclear(&g_joy_state, 0x840);
    (*(unsigned char *)&g_dev_list) = 0xff;
}

/* polls every registered joystick into its state block; derives menu navigation bits */
/* 0x4668e0 */
void ctrlin_poll_joysticks(void)
{
    signed char *p;
    unsigned int *st;
    int dev, i;

    g_nav_bits = 0;
    for (p = (&g_dev_list); (dev = *p) > -1; p++) {
        st = dinput_poll_joystick(dev, (unsigned int *)((&g_joy_state) + dev * 0x84));
        if (st == NULL) {
            memclear((&g_joy_state) + *p * 0x84, 0x84);
            for (i = 0; i < 8; i++)
                *(int *)((&g_joy_state) + 0x50 + *p * 0x84 + i * 4) = 0x7f;
        } else if ((g_nav_enable_a != 0 || g_net >= 2) && g_nav_bits == 0) {
            if (input_get_key_state(0xf) == 0) {
                if ((int)st[0] < 0x7f)
                    g_nav_bits |= 4;
                else if ((int)st[0] > 0x17d)
                    g_nav_bits |= 8;
                if ((int)st[1] < 0x7f)
                    g_nav_bits |= 1;
                else if ((int)st[1] > 0x7f)
                    g_nav_bits |= 2;
                if (st[0x1c] != 0)
                    g_nav_bits |= 0x10;
            }
        }
    }
}

/* appends dev to the 0xff-terminated device list if absent */
/* 0x466a20 */
void ctrlin_register_device(int dev)
{
    signed char *p;

    for (p = (&g_dev_list); *p > -1 && *p != dev; p++)
        ;
    if (*p < 0) {
        *p++ = (signed char)dev;
        *p = (signed char)-1;
    }
}

/* binding: bits 28.. device, bits 8..27 button index; 0xff if pressed */
/* 0x466a70 */
int ctrlin_joy_button_down(unsigned int binding)
{
    if ((&g_joy_state)[0x30 + (binding >> 28) * 0x84 + ((binding << 4) >> 12)] != 0)
        return 0xff;
    return 0;
}

/* hat/POV state of the device (index = bits 20..27) equals value in bits 8..19 */
/* 0x466ab0 */
int ctrlin_joy_pov_matches(unsigned int binding)
{
    int r;

    if (((binding << 12) >> 20) ==
        *(unsigned int *)((&g_joy_state) + 0x74 + (binding >> 28) * 0x84 + ((binding << 4) >> 24) * 4))
        r = 0xff;
    else
        r = 0;
    return r;
}

/* axis (bits 24..27 of device state +0x50) >> 8, mapped with the two range bytes to 0..255 */
/* 0x466b00 */
int ctrlin_get_axis_value(unsigned int binding)
{
    int v;
    unsigned int lo, hi;

    v = *(int *)((&g_joy_state) + 0x50 + (binding >> 28) * 0x84 + ((binding << 4) >> 28) * 4) >> 8;
    lo = (binding << 8) >> 24;
    hi = (binding << 16) >> 24;
    if (lo < hi) {
        if (v < (int)lo)
            v = 0;
        else if (v > (int)hi)
            v = 0xff;
        else if (lo != 0)
            v = (v - lo) * 2;
    } else if (lo > hi) {
        if (v < (int)hi)
            return 0xff;
        if (v > (int)lo)
            v = 0;
        else if (lo == 0xff)
            v = lo - v;
        else
            v = (lo - v) * 2;
    } else {
        v = 0;
    }
    return v;
}

/* keyboard scancode (bits 8..15) down; clears the flag at 0x5c3b07 when it is */
/* 0x466c00 */
int ctrlin_key_down(unsigned int binding)
{
    if ((&g_key_state)[((binding << 8) >> 16) & 0xff] == 0)
        return 0;
    g_key_flag = 0;
    return 0xff;
}

/* dispatch on binding type (low byte): 4 key / joystick nav emulation, 1 axis, else table */
/* 0x466c40 */
int ctrlin_binding_active(unsigned int binding)
{
    signed char type = (signed char)binding;
    unsigned int key;

    if (type == 4) {
        key = (binding << 8) >> 16;
        if ((&g_key_state)[key] != 0)
            return 0xff;
        if (g_nav_bits != 0) {
            if (key == 0x4b && (g_nav_bits & 4)) return 0xff;
            if (key == 0x4d && (g_nav_bits & 8)) return 0xff;
            if (key == 0x48 && (g_nav_bits & 1)) return 0xff;
            if (key == 0x50 && (g_nav_bits & 2)) return 0xff;
            if (key == 0x1c && (g_nav_bits & 0x10)) return 0xff;
        }
        return 0;
    }
    if (type == 1) {
        if (ctrlin_get_axis_value(binding) > 0x80)
            return 0xff;
        return 0;
    }
    return (((binding_fn *)&g_bind_fns))[type](binding);
}

/* table filler for unsupported binding types */
/* 0x466d30 */
int ctrlin_stub_return0(void)
{
    return 0;
}
