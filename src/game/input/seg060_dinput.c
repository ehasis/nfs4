/* seg060: DirectInput setup and device reading (dinput_*): mouse, joysticks, force feedback effects.
   All DirectInput objects are used through their COM vtables (__stdcall, `this` first); Win32 calls
   go through the game's import table (IAT). */
#include "nfs4.h"
#include <string.h>
/* camada 2: the mouse and the controllers from SDL instead of DirectInput (docs/platform/mouse-keyboard.md,
   docs/platform/controllers.md); g_dinput and g_joy_dev[] then only mark what is set up. The headless mode runs the
   DirectInput code of the original, whose DirectInputCreateA the headless runtime makes fail (src/headless/headless.c):
   no mouse and no controllers, but in a debugging session in the window (spec A14), where the player plays as in the
   normal build. SDL_DEVICES is a constant in the normal build, which has none of the DirectInput code */
#include "sdl_plat.h"
#ifdef NFS4_HEADLESS
#define SDL_DEVICES     (sdlp_hl_devices() != 0)
#else
#define SDL_DEVICES     1
#endif
/* with SDL, nothing to acquire (DI_OK), and the effects become the gamepad's rumble (spec R05 T04,
   docs/platform/rumble.md) */
#define JOY_ACQUIRE(d)  (SDL_DEVICES ? 0 : VT(d, VT_ACQUIRE, com1_fn)(d))
#define FF_COMMAND(dev, cmd)  do { if (SDL_DEVICES) sdlp_ffb_command((dev), (cmd)); else \
    VT((&g_joy_dev)[dev], VT_SENDFFCOMMAND, com2_fn)((&g_joy_dev)[dev], (void *)(cmd)); } while (0)

/* ---- COM vtable calls: exact argument counts of the original ---- */
typedef int (__stdcall *com1_fn)(void *);
typedef int (__stdcall *com2_fn)(void *, void *);
typedef int (__stdcall *com3_fn)(void *, void *, void *);
typedef int (__stdcall *com4_fn)(void *, void *, void *, void *);
typedef int (__stdcall *com5_fn)(void *, void *, void *, void *, void *);
#define VT(obj, off, type)  ((type)(*(void ***)(obj))[(off) / 4])

/* DirectInput data formats of dinput.lib (c_dfDIMouse 0x589a00, c_dfDIJoystick 0x589ce0), which the linker of
   nfs4.exe put in .code. Static build: their copy nfs4_cdata in src/data/nfs4_data.c (original 0x589990). */
extern char nfs4_cdata[];
#define DIDF_MOUSE      ((void *)(nfs4_cdata + (0x589a00 - 0x589990)))
#define DIDF_JOYSTICK   ((void *)(nfs4_cdata + (0x589ce0 - 0x589990)))

/* IDirectInput / IDirectInputDevice / IDirectInputEffect vtable offsets */
#define VT_QUERYINTERFACE   0x00
#define VT_RELEASE          0x08
#define VT_CREATEDEVICE     0x0c
#define VT_ENUMDEVICES      0x10
#define VT_GETCAPS          0x0c
#define VT_GETPROPERTY      0x14
#define VT_SETPROPERTY      0x18
#define VT_ACQUIRE          0x1c
#define VT_UNACQUIRE        0x20
#define VT_GETDEVICESTATE   0x24
#define VT_GETDEVICEDATA    0x28
#define VT_SETDATAFORMAT    0x2c
#define VT_SETEVENTNOTIFY   0x30
#define VT_SETCOOPLEVEL     0x34
#define VT_GETOBJECTINFO    0x38
#define VT_CREATEEFFECT     0x48
#define VT_SENDFFCOMMAND    0x58
#define VT_POLL             0x64
/* IDirectInputEffect: Start 0x1c, Stop 0x20, Download 0x28, Unload 0x2c, SetParameters 0x18 */

/* ---- Win32 imports through the game's IAT ---- */
typedef void *(__stdcall *GetModuleHandleA_fn)(const char *);
typedef int   (__stdcall *CloseHandle_fn)(void *);
typedef int   (__stdcall *SwapMouseButton_fn)(int);
typedef void *(__stdcall *CreateEventA_fn)(void *, int, int, const char *);
typedef void *(__stdcall *SetCursor_fn)(void *);
typedef int   (__stdcall *ShowCursor_fn)(int);
typedef int   (__stdcall *DirectInputCreateA_fn)(void *, unsigned int, void *, void *);
#define DirectInputCreateA_thunk ((DirectInputCreateA_fn)RE_IAT(DirectInputCreateA))   /* import thunk in .text */

/* window message handler registry (seg271): stack arguments, callee pops */
typedef void *(__stdcall *win_msg_find_fn)(int);
typedef int (__stdcall *win_msg_set_fn)(int, void *);
void *__stdcall win_msg_handler_find(int msg);
int __stdcall win_msg_handler_set(int msg, void *handler);

/* the two callbacks are called from outside (DirectInput, the window's message table) with all arguments on the
   stack and the callee popping them, which Open Watcom gets from their #pragma aux; a GNU compiler gets the same
   from these __stdcall wrappers (spec R08b T02) */
static int __stdcall dinput_mouse_hide_cursor_cb(int a1, int a2, int a3, int a4, int a5, int a6)
{
    return dinput_mouse_hide_cursor(a1, a2, a3, a4, a5, a6);
}

static int __stdcall dinput_enum_devices_cb_cb(void *instance, void *dinput)
{
    return dinput_enum_devices_cb(instance, dinput);
}
#define DINPUT_CB(f) (f##_cb)
#define win_msg_handler_find_orig(m)    ((win_msg_find_fn)(uintptr_t)win_msg_handler_find)(m)
#define win_msg_handler_set_orig(m, h)  ((win_msg_set_fn)(uintptr_t)win_msg_handler_set)((m), (h))

/* ---- globals ---- */
typedef void (*mouse_cb_fn)(unsigned int);

/* device slot (0x88 bytes): +0 type/flags (8 = force feedback), +4 name[0x32], +0x38 button mask,
   +0x3c POV mask, +0x40 axis mask, +0x44 = 0x4b, +0x48 per axis {deadzone, saturation} */
#define DEV(i)            ((&g_dev_table) + (i) * 0x88)
#define DEV_FLAGS(i)      (*(unsigned int *)(DEV(i) + 0x00))
#define DEV_NAME(i)       (DEV(i) + 0x04)
#define DEV_BTN_MASK(i)   (*(unsigned int *)(DEV(i) + 0x38))
#define DEV_POV_MASK(i)   (*(unsigned int *)(DEV(i) + 0x3c))
#define DEV_AXIS_MASK(i)  (*(unsigned int *)(DEV(i) + 0x40))
#define DEV_AXIS_DZ(i, a) (*(int *)(DEV(i) + 0x48 + (a) * 8))
#define DEV_AXIS_SAT(i,a) (*(int *)(DEV(i) + 0x4c + (a) * 8))

/* effect slot (0x88 bytes): a DIEFFECT (0x34 bytes) followed by its data */
#define EFF(i)            ((&g_effect_table) + (i) * 0x88)
#define EFF_I(i, off)     (*(int *)(EFF(i) + (off)))
#define EFF_U(i, off)     (*(unsigned int *)(EFF(i) + (off)))
#define E_SIZE      0x00
#define E_FLAGS     0x04
#define E_DURATION  0x08
#define E_PERIOD    0x0c
#define E_GAIN      0x10
#define E_TRIGGER   0x14
#define E_REPEAT    0x18
#define E_NAXES     0x1c
/* the pointer fields of a slot (the DIEFFECT pointers lpAxes, lpDirection, lpEnvelope, lpvTypeSpecificParams): the
   table is in the data block, so they are read through PSLOT_DATA (the mirror; spec R09b) */
#define E_AXES      0x20
#define E_DIRS      0x24
#define E_ENVELOPE  0x28
#define E_CBPARAMS  0x2c
#define E_PARAMS    0x30
#define E_TPDATA    0x34    /* 0x30 bytes of type specific data */
#define E_ENV       0x68    /* int[4] envelope copy compared by update_effect */
#define E_DIRECTION 0x78
#define E_RUNNING   0x80
#define E_TYPE      0x84

#define DEV_MOUSE   0x11
#define DEV_KEYBD   0x12
#define DEV_JOY_ALL 0x10
#define DEV_ALL     0x13

/* creates the DirectInput object (once) and the mouse device */
/* 0x46d2f0 */
void dinput_init(void)
{
    int i;
    int hr;

    if (g_dinput != 0)
        return;
    memclear(DEV(0), 0x880);
    for (i = 0; i < 0x10; i++) {
        (&g_joy_dev)[i] = 0;
        *(int *)(DEV(i) + 0x44) = 0x4b;
    }
    for (i = 0; i < 0x1e; i++)
        (&g_effect_obj)[i] = 0;
    g_joy_count = 0;
    if (SDL_DEVICES) {
        g_dinput = (void *)1;
        dinput_init_mouse();
    } else {
        hr = DirectInputCreateA_thunk((*(GetModuleHandleA_fn *)&IAT_GetModuleHandleA)(NULL), 0x500, &g_dinput, NULL);
        if (hr != 0)
            g_dinput = 0;
        else
            dinput_init_mouse();
    }
}

/* releases every device and the DirectInput object */
/* 0x46d3b0 */
void dinput_shutdown(void)
{
    int i;

    if (g_dinput != 0) {
        if (!SDL_DEVICES) {                         /* SDL build: no DirectInput mouse or keyboard device (R03 T10) */
            if (g_mouse_dev != 0) {
                if (g_mouse_event != 0)
                    (*(CloseHandle_fn *)&IAT_CloseHandle)(g_mouse_event);
                VT(g_mouse_dev, VT_UNACQUIRE, com1_fn)(g_mouse_dev);
                VT(g_mouse_dev, VT_RELEASE, com1_fn)(g_mouse_dev);
                g_mouse_dev = 0;
            }
            if (g_kbd_dev != 0) {
                VT(g_kbd_dev, VT_UNACQUIRE, com1_fn)(g_kbd_dev);
                VT(g_kbd_dev, VT_RELEASE, com1_fn)(g_kbd_dev);
                g_kbd_dev = 0;
            }
        }
        if (SDL_DEVICES) {
            sdlp_joy_close_all();
            for (i = 0; i < 0x10; i++)
                (&g_joy_dev)[i] = 0;
        } else {
            for (i = 0; i < 0x10; i++) {
                if ((&g_joy_dev)[i] != 0) {
                    VT((&g_joy_dev)[i], VT_UNACQUIRE, com1_fn)((&g_joy_dev)[i]);
                    VT((&g_joy_dev)[i], VT_RELEASE, com1_fn)((&g_joy_dev)[i]);
                    (&g_joy_dev)[i] = 0;
                }
            }
            VT(g_dinput, VT_RELEASE, com1_fn)(g_dinput);
        }
        g_dinput = 0;
    }
    g_joy_count = 0;
}

/* creates and configures the system mouse (buffered, event driven, exclusive foreground);
   returns 1 on success */
/* 0x46d4a0 */
int dinput_init_mouse(void)
{
    int prop[5];
    void *event;
    int hr;

    if (SDL_DEVICES) {
        /* no DirectInput mouse device, no SwapMouseButton (SDL gives the buttons as the user set them), no
           WM_SETCURSOR handler (SDL hides the system cursor over the window) */
        DAT_00689518 = 0;
        DAT_0068951c = 0;
        dinput_set_mouse_bounds(0, 0, 0x280, 0x1e0);
        return 1;
    } else {

        if (g_dinput == 0) {
            dinput_init();
            if (g_dinput == 0)
                return 0;
        }
        if (g_mouse_dev == 0) {
            /* remember whether the buttons are swapped (and leave them as they were) */
            if ((*(SwapMouseButton_fn *)&IAT_SwapMouseButton)(1) != 0) {
                g_mouse_swapped = 1;
            } else {
                g_mouse_swapped = 0;
                (*(SwapMouseButton_fn *)&IAT_SwapMouseButton)(0);
            }
            hr = VT(g_dinput, VT_CREATEDEVICE, com4_fn)(g_dinput, &DAT_005c95b0, &g_mouse_dev, NULL);
            if (hr != 0)
                return 0;
            hr = VT(g_mouse_dev, VT_SETDATAFORMAT, com2_fn)(g_mouse_dev, DIDF_MOUSE);
            if (hr != 0)
                return 0;
            if (dinput_set_coop_level(DEV_MOUSE, 5) == 0)
                return 0;
            event = (*(CreateEventA_fn *)&IAT_CreateEventA)(NULL, 0, 0, NULL);
            g_mouse_event = event;
            if (event == NULL)
                return 0;
            hr = VT(g_mouse_dev, VT_SETEVENTNOTIFY, com2_fn)(g_mouse_dev, event);
            if (hr != 0)
                return 0;
            prop[0] = 0x14;     /* DIPROPDWORD: dwSize */
            prop[1] = 0x10;     /* dwHeaderSize */
            prop[2] = 0;        /* dwObj */
            prop[3] = 0;        /* dwHow */
            prop[4] = 0x20;     /* dwData: buffer of 32 events */
            hr = VT(g_mouse_dev, VT_SETPROPERTY, com3_fn)(g_mouse_dev, (void *)1, prop);   /* DIPROP_BUFFERSIZE */
            if (hr != 0)
                return 0;
            g_cursor_hook = win_msg_handler_find_orig(0x20);
            win_msg_handler_set_orig(0x20, (void *)(uintptr_t)DINPUT_CB(dinput_mouse_hide_cursor));      /* WM_SETCURSOR */
        }
        if (g_mouse_dev != 0)
            dinput_acquire(DEV_MOUSE);
        DAT_00689518 = 0;
        DAT_0068951c = 0;
        dinput_set_mouse_bounds(0, 0, 0x280, 0x1e0);
        return 1;
    }
}

/* flushes the mouse buffer and sets the position (clamped to the bounds) */
/* 0x46d630 */
void dinput_set_mouse_pos(int x, int y)
{
    unsigned int count = 0xffffffffu;

    if (SDL_DEVICES || g_mouse_dev != 0) {
        if (SDL_DEVICES)                        /* the SDL mouse: flush it, as GetDeviceData with INFINITE */
            sdlp_mouse_poll(g_disp_w, g_disp_h, NULL, NULL, NULL, NULL, 32);
        else
            VT(g_mouse_dev, VT_GETDEVICEDATA, com5_fn)(g_mouse_dev, (void *)0x10, NULL, &count, NULL);
        if (x < g_mouse_minx)
            DAT_00689510 = g_mouse_minx;
        else if (x > g_mouse_maxx)
            DAT_00689510 = g_mouse_maxx;
        else
            DAT_00689510 = x;
        if (y < g_mouse_miny)
            DAT_00689514 = g_mouse_miny;
        else if (y > g_mouse_maxy)
            DAT_00689514 = g_mouse_maxy;
        else
            DAT_00689514 = y;
        if (SDL_DEVICES)
            sdlp_mouse_set_pos(DAT_00689510, DAT_00689514, g_disp_w, g_disp_h);
    }
}

/* stores the mouse bounds and re-clamps the current position */
/* 0x46d6e0 */
void dinput_set_mouse_bounds(int minx, int miny, int maxx, int maxy)
{
    if (SDL_DEVICES || g_mouse_dev != 0)        /* the SDL mouse is always there */
    {
        g_mouse_minx = minx;
        g_mouse_miny = miny;
        g_mouse_maxx = maxx;
        g_mouse_maxy = maxy;
        dinput_set_mouse_pos(DAT_00689510, DAT_00689514);
    }
}

/* reads the buffered mouse events (DIDEVICEOBJECTDATA, 16 bytes: ofs, data, time, seq) */
/* 0x46d730 */
void dinput_poll_mouse(unsigned int *buttons, int *x, int *y, int *wheel)
{
    int events[0x80];           /* 32 events */
    unsigned int count = 0x20;
    unsigned int i;
    unsigned int hr;
    int ofs, v;
    unsigned int bit;

    if (SDL_DEVICES) {
        {
            unsigned char tr[32];
            int n, b, mx, my;

            n = sdlp_mouse_poll(g_disp_w, g_disp_h, &mx, &my, &DAT_0068951c, tr, 32);
            DAT_00689510 = mx < g_mouse_minx ? g_mouse_minx : mx > g_mouse_maxx ? g_mouse_maxx : mx;
            DAT_00689514 = my < g_mouse_miny ? g_mouse_miny : my > g_mouse_maxy ? g_mouse_maxy : my;
            DAT_00689518 &= 0xf;                    /* the same button logic as the DirectInput events below */
            for (i = 0; i < (unsigned int)n; i++) {
                b = tr[i] & 0x7f;
                bit = 1u << b;
                if ((tr[i] & 0x80) != 0)
                    DAT_00689518 |= bit;
                else
                    DAT_00689518 = (DAT_00689518 ^ bit) | (bit << 8);
            }
        }
    } else {
        if (g_mouse_dev == 0)
            return;
        DAT_0068951c = 0;
        hr = VT(g_mouse_dev, VT_GETDEVICEDATA, com5_fn)(g_mouse_dev, (void *)0x10, events, &count, NULL);
        if (hr != 0) {
            DAT_00689518 = 0;
            if (buttons != NULL)
                *buttons = 0;
            if (wheel != NULL)
                *wheel = DAT_0068951c;
            if (x != NULL)
                *x = DAT_00689510;
            if (y != NULL)
                *y = DAT_00689514;
            /* DIERR_NOTACQUIRED / DIERR_INPUTLOST: acquire again */
            if (hr == 0x8007000c || hr == 0x8007001e)
                dinput_acquire(DEV_MOUSE);
            return;
        }
        DAT_00689518 &= 0xf;
        for (i = 0; i < count; i++) {
            ofs = events[i * 4];
            v = events[i * 4 + 1];
            if (ofs == 0) {                 /* X delta */
                DAT_00689510 += v;
                if (DAT_00689510 < g_mouse_minx)
                    DAT_00689510 = g_mouse_minx;
                else if (DAT_00689510 > g_mouse_maxx)
                    DAT_00689510 = g_mouse_maxx;
            } else if (ofs == 4) {          /* Y delta */
                DAT_00689514 += v;
                if (DAT_00689514 < g_mouse_miny)
                    DAT_00689514 = g_mouse_miny;
                else if (DAT_00689514 > g_mouse_maxy)
                    DAT_00689514 = g_mouse_maxy;
            } else if (ofs == 8) {          /* wheel */
                DAT_0068951c = v;
            } else {
                if (g_mouse_swapped != 0) {
                    if (ofs == 0xc)
                        ofs = 0xd;
                    else if (ofs == 0xd)
                        ofs = 0xc;
                    else if (ofs == 0xe)
                        ofs = 0xf;
                    else if (ofs == 0xf)
                        ofs = 0xe;
                }
                if (ofs >= 0xc && ofs <= 0xf) {
                    bit = 1u << (ofs - 0xc);
                    if ((v & 0x80) != 0)
                        DAT_00689518 |= bit;                         /* pressed */
                    else
                        DAT_00689518 = (DAT_00689518 ^ bit) | (bit << 8);   /* released */
                }
            }
        }
    }
    if (buttons != NULL)
        *buttons = DAT_00689518;
    if (wheel != NULL)
        *wheel = DAT_0068951c;
    if (x != NULL)
        *x = DAT_00689510;
    if (y != NULL)
        *y = DAT_00689514;
    if ((*(mouse_cb_fn *)&g_mouse_cb) != NULL && ((DAT_00689518 >> 8) & 0xf) != 0)
        (*(mouse_cb_fn *)&g_mouse_cb)(DAT_00689518 & 0xf00);
}

/* enumerates the game controllers once (IDirectInput::EnumDevices with dinput_enum_devices_cb);
   returns the number of joysticks */
/* 0x46da70 */
int dinput_enum_joysticks(void)
{
    if (g_dinput == 0) {
        dinput_init();
        if (g_dinput == 0)
            return 0;
    } else if (g_joy_enumerated != 0) {
        return g_joy_count;
    }
    g_joy_enumerated = 1;
    if (g_joy_count == 0) {
        /* DIEnumDevices(DIDEVTYPE_JOYSTICK = 4, callback, g_dinput, DIEDFL_ATTACHEDONLY = 1) */
        if (SDL_DEVICES) {
            {                                       /* what dinput_enum_devices_cb does for each device */
                int n = sdlp_joy_open_all(), kind;

                for (; g_joy_count < n; g_joy_count++) {
                    strncpy(DEV_NAME(g_joy_count), sdlp_joy_name(g_joy_count), 0x32);
                    DEV(g_joy_count)[0x35] = 0;
                    kind = sdlp_joy_kind(g_joy_count);
                    DEV_FLAGS(g_joy_count) = kind == 4 ? 4 : kind == 6 ? 2 : 1;
                    if (sdlp_ffb_capable(g_joy_count))     /* rumble as force feedback (spec R05 T04) */
                        DEV_FLAGS(g_joy_count) |= 8;
                    (&g_joy_dev)[g_joy_count] = (void *)(uintptr_t)(g_joy_count + 1);
                }
            }
        } else {
            VT(g_dinput, VT_ENUMDEVICES, com5_fn)(g_dinput, (void *)4, (void *)(uintptr_t)DINPUT_CB(dinput_enum_devices_cb), g_dinput, (void *)1);
        }
        dinput_query_joystick_caps(0x10);
    }
    if (g_joy_count != 0) {
        dinput_acquire(DEV_JOY_ALL);
        dinput_ff_reset_all();
    }
    return g_joy_count;
}

/* queries the capabilities of joystick dev (0x10 = all) and fills the button/POV/axis masks of its
   slot; returns the slot or NULL */
/* 0x46db00 */
char *dinput_query_joystick_caps(int dev)
{
    unsigned int caps[11];          /* DIDEVCAPS: size, flags, type, axes, buttons, povs, ... */
    unsigned int objinst[79];       /* DIDEVICEOBJECTINSTANCE (0x13c bytes) */
    unsigned int axis_ofs[8];
    unsigned int found;
    int i, hr;
    void *d;

    memcpy(axis_ofs, (&g_axis_obj_ofs2), sizeof(axis_ofs));
    if (dev > 0x10 || dev < 0)
        return NULL;
    if (dev == 0x10) {
        for (i = 0xf; i > 0; i--)
            dinput_query_joystick_caps(i);
        return dinput_query_joystick_caps(0);
    }
    if (g_dinput == 0) {
        dinput_init();
        if (g_dinput == 0)
            return NULL;
    }
    if ((&g_joy_dev)[dev] == 0)
        return NULL;
    dinput_acquire(dev);
    if (DEV_BTN_MASK(dev) == 0 && DEV_AXIS_MASK(dev) == 0) {
        if (SDL_DEVICES) {
            sdlp_joy_caps(dev, &DEV_BTN_MASK(dev), &DEV_POV_MASK(dev), &DEV_AXIS_MASK(dev));
            for (i = 0; i < 8; i++) {
                if ((DEV_AXIS_MASK(dev) & (1u << i)) != 0) {
                    dinput_read_axis_prop(dev, i, 0);
                    dinput_read_axis_prop(dev, i, 1);
                }
            }
        } else {
            caps[0] = 0x2c;
            d = (&g_joy_dev)[dev];
            hr = VT(d, VT_GETCAPS, com2_fn)(d, caps);
            if (hr != 0)
                return NULL;
            if ((caps[1] & 0x100) != 0)             /* DIDC_FORCEFEEDBACK */
                DEV_FLAGS(dev) |= 8;
            objinst[0] = 0x13c;
            found = 0;
            for (i = 0; found < caps[4] && i < 0x20; i++) {         /* buttons */
                d = (&g_joy_dev)[dev];
                hr = VT(d, VT_GETOBJECTINFO, com4_fn)(d, objinst, (void *)(uintptr_t)(i + 0x30), (void *)1);
                if (hr == 0) {
                    DEV_BTN_MASK(dev) |= 1u << (i & 0x1f);
                    found++;
                }
            }
            found = 0;
            for (i = 0; found < caps[5] && i < 4; i++) {            /* POV hats */
                d = (&g_joy_dev)[dev];
                hr = VT(d, VT_GETOBJECTINFO, com4_fn)(d, objinst, (void *)(uintptr_t)(i * 4 + 0x20), (void *)1);
                if (hr == 0) {
                    DEV_POV_MASK(dev) |= 1u << (i & 0x1f);
                    found++;
                }
            }
            found = 0;
            for (i = 0; found < caps[3] && i < 8; i++) {            /* axes */
                d = (&g_joy_dev)[dev];
                hr = VT(d, VT_GETOBJECTINFO, com4_fn)(d, objinst, (void *)(uintptr_t)axis_ofs[i], (void *)1);
                if (hr == 0) {
                    DEV_AXIS_MASK(dev) |= 1u << (i & 0x1f);
                    found++;
                    dinput_read_axis_prop(dev, i, 0);
                    dinput_read_axis_prop(dev, i, 1);
                }
            }
        }
    }
    return DEV(dev);
}

/* Poll + GetDeviceState (0x50 bytes) of joystick dev into state[0..19]; also builds the previous
   copy (state[0x14..0x1b]), the button-edge mask (state[0x1c]) and the 8-way POV codes
   (state[0x1d..0x20]); NULL on failure */
/* 0x46dda0 */
unsigned int *dinput_poll_joystick(int dev, unsigned int *state)
{
    int hr, i;
    unsigned int v;
    void *d;
    unsigned char *btn;

    if (dev >= 0x10 || dev < 0)
        return NULL;
    if ((&g_joy_dev)[dev] == 0)
        return NULL;
    if (state == NULL)
        return NULL;
    d = (&g_joy_dev)[dev];
    if (SDL_DEVICES) {
        if (sdlp_joy_state(dev, state) == 0)        /* gone: no state, as a failed DirectInput read */
            return NULL;
    } else {
        hr = VT(d, VT_POLL, com1_fn)(d);
        if (hr != 0) {
            if ((unsigned int)hr == 0x8007001e)
                dinput_acquire(dev);
            else if ((unsigned int)hr == 0x8007000c)
                dinput_acquire(dev);
            return NULL;
        }
        d = (&g_joy_dev)[dev];
        hr = VT(d, VT_GETDEVICESTATE, com3_fn)(d, (void *)0x50, state);
        if (hr != 0) {
            if ((unsigned int)hr == 0x8007001e)
                dinput_acquire(dev);
            return NULL;
        }
    }
    state[0x14] = state[0];
    state[0x15] = state[1];
    state[0x16] = state[2];
    state[0x17] = state[3];
    state[0x18] = state[4];
    state[0x19] = state[5];
    state[0x1a] = state[6];
    state[0x1b] = state[7];
    state[0x1c] = 0;
    btn = (unsigned char *)state + 0x30;
    for (i = 0; i < 0x20; i++) {
        if ((btn[i] & 0x80) == 0) {
            (&g_joy_prev_btn)[dev * 0x20 + i] = 0;
        } else {
            if ((&g_joy_prev_btn)[dev * 0x20 + i] == 0)
                btn[i] ^= 0x80;                     /* first poll of a press: hide it */
            else
                state[0x1c] |= 1u << (i & 0x1f);    /* held since the last poll */
            (&g_joy_prev_btn)[dev * 0x20 + i] = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        v = state[i + 8];
        if ((DEV_POV_MASK(dev) & (1u << (i & 0x1f))) == 0 || v > 0xfffe) {
            state[i + 0x1d] = 0;
        } else if (v == 0) {
            state[i + 0x1d] = 1;
        } else if (v == 4500) {
            state[i + 0x1d] = 2;
        } else if (v == 9000) {
            state[i + 0x1d] = 3;
        } else if (v == 13500) {
            state[i + 0x1d] = 4;
        } else if (v == 18000) {
            state[i + 0x1d] = 5;
        } else if (v == 22500) {
            state[i + 0x1d] = 6;
        } else if (v == 27000) {
            state[i + 0x1d] = 7;
        } else if (v == 31500) {
            state[i + 0x1d] = 8;
        } else {
            state[i + 0x1d] = 0;
        }
    }
    return state;
}

/* reads the deadzone (saturation == 0) or saturation of an axis and caches it in the slot;
   saturation is stored as 100 - v */
/* 0x46e0d0 */
int dinput_read_axis_prop(int dev, int axis, int saturation)
{
    int v;

    v = dinput_axis_prop_deadzone(dev, axis, 1, saturation, 0);
    if (saturation == 0) {
        DEV_AXIS_DZ(dev, axis) = v;
    } else {
        v = 100 - v;
        DEV_AXIS_SAT(dev, axis) = v;
    }
    return v;
}

/* sets the deadzone or saturation of an axis (saturation is inverted: 100 - value) */
/* 0x46e160 */
void dinput_write_axis_prop(int dev, int axis, int saturation, int value)
{
    if (saturation == 1)
        value = 100 - value;
    dinput_axis_prop_deadzone(dev, axis, 0, saturation, value);
}

/* DISFFC_RESET (1) for every force feedback joystick */
/* 0x46e1a0 */
void dinput_ff_reset_all(void)
{
    int i;

    if (g_joy_count == 0)
        dinput_enum_joysticks();
    for (i = 0; i < g_joy_count; i++) {
        if ((&g_joy_dev)[i] != 0 && (DEV_FLAGS(i) & 8) != 0)
            FF_COMMAND(i, 1);
    }
}

/* DIPROP_AUTOCENTER (9) on or off; dev 0x10 / 0x13 = all 16 */
/* 0x46e210 */
void dinput_set_autocenter(int dev, int on)
{
    int prop[5];
    int i;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < 0x10; i++)
            dinput_set_autocenter(i, on);
    } else if (dev < 0x10 && dev >= 0 && (&g_joy_dev)[dev] != 0 && (DEV_FLAGS(dev) & 8) != 0) {
        prop[0] = 0x14;
        prop[1] = 0x10;
        prop[2] = 0;
        prop[3] = 0;
        prop[4] = (on != 0) ? 1 : 0;
        if (!SDL_DEVICES) {                         /* SDL build: a gamepad has no centering spring */
            VT((&g_joy_dev)[dev], VT_SETPROPERTY, com3_fn)((&g_joy_dev)[dev], (void *)9, prop);
        }
    }
}

/* DISFFC_PAUSE (4) */
/* 0x46e2d0 */
void dinput_ff_pause(int dev)
{
    int i;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < 0x10; i++)
            dinput_ff_pause(i);
    } else if (dev < 0x10 && dev >= 0 && (&g_joy_dev)[dev] != 0 && (DEV_FLAGS(dev) & 8) != 0) {
        FF_COMMAND(dev, 4);
    }
}

/* DISFFC_CONTINUE (8) */
/* 0x46e350 */
void dinput_ff_continue(int dev)
{
    int i;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < 0x10; i++)
            dinput_ff_continue(i);
    } else if (dev < 0x10 && dev >= 0 && (&g_joy_dev)[dev] != 0 && (DEV_FLAGS(dev) & 8) != 0) {
        FF_COMMAND(dev, 8);
    }
}

/* stops all effects, then DISFFC_SETACTUATORSON (0x10) */
/* 0x46e3d0 */
void dinput_ff_stop_and_actuators_on(int dev)
{
    int i;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < 0x10; i++)
            dinput_ff_stop_and_actuators_on(i);
    } else if (dev < 0x10 && dev >= 0 && (&g_joy_dev)[dev] != 0 && (DEV_FLAGS(dev) & 8) != 0) {
        dinput_ff_stop_all_effects(dev);
        FF_COMMAND(dev, 0x10);
    }
}

/* DISFFC_SETACTUATORSOFF (0x20) */
/* 0x46e450 */
void dinput_ff_actuators_off(int dev)
{
    int i;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < 0x10; i++)
            dinput_ff_actuators_off(i);
    } else if (dev < 0x10 && dev >= 0 && (&g_joy_dev)[dev] != 0 && (DEV_FLAGS(dev) & 8) != 0) {
        FF_COMMAND(dev, 0x20);
    }
}

/* DIPROP_FFGAIN (7) = clamp(gain, 0, 100) * 100; every effect is unloaded before and downloaded
   again after the property is set */
/* 0x46e4d0 */
void dinput_ff_set_gain(int dev, int gain)
{
    int prop[5];
    int i;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < 0x10; i++)
            dinput_ff_set_gain(i, gain);
        return;
    }
    if (dev >= 0x10 || dev < 0)
        return;
    if ((&g_joy_dev)[dev] == 0)
        return;
    if ((DEV_FLAGS(dev) & 8) == 0)
        return;
    prop[0] = 0x14;
    prop[1] = 0x10;
    prop[2] = 0;
    prop[3] = 0;
    if (gain > 100)
        prop[4] = 10000;
    else if (gain < 0)
        prop[4] = 0;
    else
        prop[4] = gain * 100;
    for (i = 0; i < g_effect_count; i++)
        dinput_effect_unload((short)i);
    if (SDL_DEVICES) {
        sdlp_ffb_gain(dev, prop[4]);
    } else {
        VT((&g_joy_dev)[dev], VT_SETPROPERTY, com3_fn)((&g_joy_dev)[dev], (void *)7, prop);
    }
    for (i = 0; i < g_effect_count; i++)
        dinput_effect_download((short)i);
}

/* builds the DIEFFECT of the next free slot from the game's effect parameters
   (params[0] type, [1..0xc] type specific data, [0xd] duration, [0xe] gain, [0xf] axes mode,
   [0x10] trigger button, [0x11] repeat, [0x12] direction) and creates the effect;
   returns the slot index or -1 */
/* 0x46e630 */
int dinput_ff_create_effect(int dev, int *params)
{
    int n;
    int hr;
    int cb;

    if (g_effect_count >= 0x1e || dev >= 0x10 || dev < 0)
        return -1;
    if ((&g_joy_dev)[dev] == 0 || (DEV_FLAGS(dev) & 8) == 0)
        return -1;
    n = g_effect_count;
    if (params[0xd] == 0xffffff)
        EFF_I(n, E_DURATION) = -1;
    else
        EFF_I(n, E_DURATION) = params[0xd] * 1000;
    EFF_I(n, E_GAIN) = params[0xe];
    if (params[0x10] == -1)
        EFF_I(n, E_TRIGGER) = -1;
    else
        EFF_I(n, E_TRIGGER) = params[0x10] + 0x30;
    EFF_I(n, E_REPEAT) = params[0x11];
    EFF_I(n, E_DIRECTION) = params[0x12] * 100;
    if (params[0xf] == 0) {
        *(int **)PSLOT_DATA(EFF(n) + E_AXES) = (&g_axes_scratch);
        (&g_axes_scratch)[0] = 0;
        EFF_I(n, E_NAXES) = 1;
    } else if (params[0xf] == 1) {
        EFF_I(n, E_NAXES) = 1;
        (&g_axes_scratch)[0] = 4;
        *(int **)PSLOT_DATA(EFF(n) + E_AXES) = (&g_axes_scratch);
    } else {
        *(int **)PSLOT_DATA(EFF(n) + E_AXES) = (&g_axes_scratch);
        (&g_axes_scratch)[0] = 0;
        (&g_axes_scratch)[1] = 4;
        EFF_I(n, E_NAXES) = 2;
    }
    memcpy(EFF(n) + E_TPDATA, params + 1, 0x30);
    EFF_I(n, E_SIZE) = 0x34;
    EFF_I(n, E_FLAGS) = 0x22;               /* DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS */
    EFF_I(n, E_PERIOD) = 2000;
    EFF_I(n, 0x7c) = 0;
    *(char **)PSLOT_DATA(EFF(n) + E_ENVELOPE) = 0;
    EFF_I(n, E_RUNNING) = 0;
    *(char **)PSLOT_DATA(EFF(n) + E_PARAMS) = EFF(n) + E_TPDATA;
    *(char **)PSLOT_DATA(EFF(n) + E_DIRS) = EFF(n) + E_DIRECTION;
    *(char **)PSLOT_DATA(EFF(n) + E_PARAMS) = EFF(n) + E_TPDATA;
    EFF_I(n, E_TYPE) = params[0];
    switch (params[0]) {
    case 0: cb = 4; break;
    case 1: cb = 8; break;
    case 2: cb = 0x10; break;
    case 3: case 4: case 5: case 6: case 7: cb = 0x10; break;
    case 8: case 10: case 11: case 12: cb = 0x18; break;
    case 9: cb = 0x30; break;
    default: return -1;
    }
    EFF_I(n, E_CBPARAMS) = cb;
    if (SDL_DEVICES) {
        sdlp_ffb_create(dev, n, params[0], EFF(n));    /* no DirectInput effect object: the slot is the effect */
        hr = 0;
    } else {
        hr = VT((&g_joy_dev)[dev], VT_CREATEEFFECT, com5_fn)((&g_joy_dev)[dev], (&g_effect_guids)[params[0]],
                                                          EFF(n), &(&g_effect_obj)[n], NULL);
    }
    if (hr != 0)
        return -1;
    dinput_effect_unload((short)g_effect_count);
    n = g_effect_count;
    g_effect_count = n + 1;
    return n;
}

/* IDirectInputEffect::Start(1, 0); records whether the effect is running */
/* 0x46e960 */
void dinput_effect_start(short eff)
{
    int hr;
    void *e;

    if (eff >= 0) {
        if (SDL_DEVICES) {
            sdlp_ffb_start(eff);
            hr = 0;
        } else {
            e = (&g_effect_obj)[eff];
            hr = VT(e, 0x1c, com3_fn)(e, (void *)1, NULL);
        }
        if (hr == 0)
            EFF_I(eff, E_RUNNING) = 1;
        else
            EFF_I(eff, E_RUNNING) = 0;
    }
}

/* IDirectInputEffect::Stop */
/* 0x46e9d0 */
void dinput_effect_stop(short eff)
{
    void *e;

    if (eff >= 0) {
        if (SDL_DEVICES) {
            sdlp_ffb_stop(eff);
        } else {
            e = (&g_effect_obj)[eff];
            VT(e, 0x20, com1_fn)(e);
        }
        EFF_I(eff, E_RUNNING) = 0;
    }
}

/* DISFFC_STOPALL (2) and clears the running flags. The original leaves a leftover value in EAX
   (loop counter or dev * 0x11 ...) that nobody uses; reproduced. */
/* 0x46ea10 */
int dinput_ff_stop_all_effects(int dev)
{
    int i;
    int ret;

    if (dev == DEV_JOY_ALL || dev == DEV_ALL) {
        for (i = 0; i < g_joy_count; i++)
            dinput_ff_stop_all_effects(i);
        return i;
    }
    ret = dev;
    if (dev < 0x10 && dev >= 0 && (&g_joy_dev)[dev] != 0) {
        ret = dev * 0x11;
        if ((DEV_FLAGS(dev) & 8) != 0) {
            FF_COMMAND(dev, 2);
            for (i = 0; i < 0x1e; i++)
                EFF_I(i, E_RUNNING) = 0;
            ret = 0x1d;
        }
    }
    return ret;
}

/* IDirectInputEffect::Download */
/* 0x46eac0 */
void dinput_effect_download(short eff)
{
    void *e;

    if (eff >= 0) {
        if (!SDL_DEVICES) {                         /* SDL build: nothing to download */
            e = (&g_effect_obj)[eff];
            VT(e, 0x28, com1_fn)(e);
        }
    }
}

/* IDirectInputEffect::Unload */
/* 0x46eaf0 */
void dinput_effect_unload(short eff)
{
    void *e;

    if (eff >= 0) {
        if (!SDL_DEVICES) {                         /* SDL build: nothing to unload */
            e = (&g_effect_obj)[eff];
            VT(e, 0x2c, com1_fn)(e);
        }
    }
}

/* updates the changed parameters of an effect (each optional pointer argument: direction in
   degrees 0..360, duration in 1/1000 s (0xffffff = infinite), gain 0..100, type specific data,
   start delay (trigger button), envelope[4]) with IDirectInputEffect::SetParameters, then
   starts/downloads it according to mode (1, 2 = start if not running, 3 = download);
   returns 1 if parameters were sent, 0 otherwise */
/* 0x46eb20 */
int dinput_ff_update_effect(short eff, int mode, int *direction, unsigned int *duration, int *gain,
                            unsigned char *type_params, int *start_delay, int *envelope)
{
    unsigned int flags = 0;
    unsigned int g;
    void *e;

    if (eff < 0)
        return 0;
    if (direction != NULL) {
        if (*direction > 0x168)
            *direction = 0x168;
        else if (*direction < 0)
            *direction = 0;
        *direction = *direction * 100;
        if (EFF_I(eff, E_DIRECTION) != *direction) {
            EFF_I(eff, E_DIRECTION) = *direction;
            flags |= 0x40;                      /* DIEP_DIRECTION */
        }
    }
    if (duration != NULL) {
        if (*duration == 0xffffff) {
            *duration = 0xffffffffu;
        } else {
            if (*duration > 0x5dc)
                *duration = 0x5dc;
            *duration = *duration * 1000;
        }
        if (EFF_U(eff, E_DURATION) != *duration) {
            EFF_U(eff, E_DURATION) = *duration;
            flags |= 1;                         /* DIEP_DURATION */
        }
    }
    if (gain != NULL) {
        g = *gain * 100;
        if (g > 10000)
            g = 10000;
        if (EFF_U(eff, E_GAIN) != g) {
            EFF_U(eff, E_GAIN) = g;
            flags |= 4;                         /* DIEP_GAIN */
        }
    }
    if (type_params != NULL) {
        if (memcmp(EFF(eff) + E_TPDATA, type_params, EFF_I(eff, E_CBPARAMS)) != 0) {
            memcpy(EFF(eff) + E_TPDATA, type_params, EFF_I(eff, E_CBPARAMS));
            flags |= 0x100;                     /* DIEP_TYPESPECIFICPARAMS */
        }
    }
    if (start_delay != NULL && *start_delay < 0x20) {
        if (*start_delay == -1)
            EFF_I(eff, E_TRIGGER) = -1;
        else
            EFF_I(eff, E_TRIGGER) = *start_delay + 0x30;
        flags |= 8;                             /* DIEP_TRIGGERBUTTON */
    }
    if (envelope != NULL
        && (EFF_I(eff, E_ENV) != envelope[0] || EFF_I(eff, E_ENV + 4) != envelope[1]
            || EFF_I(eff, E_ENV + 8) != envelope[2] || EFF_I(eff, E_ENV + 12) != envelope[3])) {
        EFF_I(eff, E_ENV) = envelope[0];
        EFF_I(eff, E_ENV + 4) = envelope[1];
        EFF_I(eff, E_ENV + 8) = envelope[2];
        EFF_I(eff, E_ENV + 12) = envelope[3];
        flags |= 0x80;                          /* DIEP_ENVELOPE (the DIEFFECT has no envelope pointer: bug) */
    }
    if (flags == 0) {
        if (mode == 1) {
            if (dinput_effect_is_running(eff) == 0)
                dinput_effect_start(eff);
        }
        if (mode == 3)
            dinput_effect_download(eff);
        return 0;
    }
    if (SDL_DEVICES) {
        sdlp_ffb_params(eff, EFF(eff));
    } else {
        e = (&g_effect_obj)[eff];
        VT(e, VT_SETPROPERTY, com3_fn)(e, EFF(eff), (void *)(uintptr_t)flags);       /* SetParameters (same slot, 0x18) */
    }
    if (mode == 3) {
        dinput_effect_download(eff);
    } else if (mode == 1 || mode == 2) {
        if (dinput_effect_is_running(eff) == 0)
            dinput_effect_start(eff);
    }
    return 1;
}

/* SetCooperativeLevel with the game window: dev < 0x10 joystick, 0x10 all joysticks, 0x11 mouse,
   0x12 keyboard; returns 1 on success, 0 on failure (or no window) */
/* 0x46ef20 */
int dinput_set_coop_level(int dev, int flags)
{
    int i;
    void *d;

    if (win_get_hwnd() == 0)
        return 0;
    if (dev < 0x10) {
        if ((&g_joy_dev)[dev] != 0) {
            d = (&g_joy_dev)[dev];
            if (VT(d, VT_SETCOOPLEVEL, com3_fn)(d, win_get_hwnd(), (void *)(uintptr_t)flags) != 0)
                return 0;
        }
    } else if (dev == 0x10) {
        for (i = 0; i < 0x10; i++)
            dinput_set_coop_level(i, flags);
    } else if (dev == DEV_MOUSE) {
        if (VT(g_mouse_dev, VT_SETCOOPLEVEL, com3_fn)(g_mouse_dev, win_get_hwnd(), (void *)(uintptr_t)flags) != 0)
            return 0;
    } else if (dev == DEV_KEYBD) {
        if (VT(g_kbd_dev, VT_SETCOOPLEVEL, com3_fn)(g_kbd_dev, win_get_hwnd(), (void *)(uintptr_t)flags) != 0)
            return 0;
    }
    return 1;
}

/* Acquire: dev < 0x10 joystick, 0x10 all joysticks, 0x11 mouse, 0x12 keyboard, 0x13 all;
   returns the number of devices acquired (or 0/1 for a single device) */
/* 0x46f020 */
int dinput_acquire(unsigned int dev)
{
    int total;
    int i;
    void *d;

    if (g_dinput == 0)
        return 0;
    total = 0;
    if (dev == DEV_ALL) {
        total += dinput_acquire(DEV_MOUSE);
        total += dinput_acquire(DEV_KEYBD);
        total += dinput_acquire(DEV_JOY_ALL);
        return total;
    }
    if (dev < DEV_MOUSE) {
        if (dev == DEV_JOY_ALL) {
            for (i = 0; i < 0x10; i++) {
                if ((&g_joy_dev)[i] != 0) {
                    d = (&g_joy_dev)[i];
                    if (dinput_hr_is_ok_or_noeffect(JOY_ACQUIRE(d), i) != 0)
                        total++;
                }
            }
            return total;
        }
    } else if (dev < DEV_KEYBD) {
        if (g_mouse_dev == 0)
            return 0;
        return dinput_hr_is_ok_or_noeffect(VT(g_mouse_dev, VT_ACQUIRE, com1_fn)(g_mouse_dev), dev);
    } else if (dev == DEV_KEYBD) {
        if (g_kbd_dev == 0)
            return 0;
        return dinput_hr_is_ok_or_noeffect(VT(g_kbd_dev, VT_ACQUIRE, com1_fn)(g_kbd_dev), dev);
    }
    if ((int)dev > 0x13)
        return 0;
    if ((&g_joy_dev)[dev] != 0) {
        d = (&g_joy_dev)[dev];
        return dinput_hr_is_ok_or_noeffect(JOY_ACQUIRE(d), dev);
    }
    return total;
}

/* 1 for DI_OK (0) and DI_NOEFFECT/S_FALSE (1), else 0. The second parameter (the device being
   acquired) is only kept in a local by the original. */
/* 0x46f190 */
int dinput_hr_is_ok_or_noeffect(int hr, int dev)
{
    (void)dev;
    if (hr == 0)
        return 1;
    if (hr == 1)
        return hr;
    return 0;
}

/* running flag of an effect slot (0 when the slot has no effect type) */
/* 0x46f1f0 */
int dinput_effect_is_running(short eff)
{
    if (eff < 0)
        return 0;
    if (EFF_I(eff, E_TYPE) == 0)
        return 0;
    return EFF_I(eff, E_RUNNING);
}

/* GetModuleHandle-less WM_SETCURSOR handler: forwards its 6 stack arguments to the previous
   handler, then hides the cursor. All arguments on the stack, callee pops (ret 0x18). */
/* 0x46f240 */
int dinput_mouse_hide_cursor(int a1, int a2, int a3, int a4, int a5, int a6)
{
    if (!SDL_DEVICES) {                         /* SDL build: never installed (dinput_init_mouse; R03 T10) */
        if (g_cursor_hook != NULL)
            ((int (__stdcall *)(int, int, int, int, int, int))g_cursor_hook)(a1, a2, a3, a4, a5, a6);
        (*(SetCursor_fn *)&IAT_SetCursor)(NULL);
        (*(ShowCursor_fn *)&IAT_ShowCursor)(0);
    }
    return 1;
}

/* IDirectInput::EnumDevices callback (called by DirectInput: stack arguments, callee pops):
   names and classifies the device, creates it (CreateDevice, SetDataFormat, QueryInterface for the
   Device2 interface) into the next joystick slot; returns 1 to continue, 0 to stop */
/* 0x46f290 */
int dinput_enum_devices_cb(void *instance, void *dinput)
{
    void *dev;
    unsigned char kind;
    int hr;

    DEV_NAME(g_joy_count)[0] = 0;
    strncpy(DEV_NAME(g_joy_count), (char *)instance + 0x12c, 0x32 - strlen(DEV_NAME(g_joy_count)));
    DEV(g_joy_count)[0x35] = 0;
    kind = (unsigned char)(*(unsigned short *)((char *)instance + 0x24) >> 8);
    if (kind == 4)
        DEV_FLAGS(g_joy_count) = 4;
    else if (kind == 6)
        DEV_FLAGS(g_joy_count) = 2;
    else
        DEV_FLAGS(g_joy_count) = 1;
    hr = VT(dinput, VT_CREATEDEVICE, com4_fn)(dinput, (char *)instance + 4, &dev, NULL);
    if (hr != 0)
        return 1;
    if (VT(dev, VT_SETDATAFORMAT, com2_fn)(dev, DIDF_JOYSTICK) != 0) {
        VT(dev, VT_RELEASE, com1_fn)(dev);
        return 1;
    }
    if (VT(dev, VT_QUERYINTERFACE, com3_fn)(dev, &DAT_005c95c0, &(&g_joy_dev)[g_joy_count]) != 0) {
        VT(dev, VT_RELEASE, com1_fn)(dev);
        return 1;
    }
    if (dinput_set_coop_level(g_joy_count, 9) == 0)
        return 0;
    VT(dev, VT_RELEASE, com1_fn)(dev);
    g_joy_count = g_joy_count + 1;
    return 1;
}

/* DIPROPDWORD get/set of the deadzone (saturation == 0, prop 5) or saturation (prop 6) of an
   axis, value 0..100 scaled x100; returns the value (0..100) or -1 */
/* 0x46f430 */
int dinput_axis_prop_deadzone(int dev, int axis, int get, int saturation, int value)
{
    int prop[5];
    int hr;
    void *d;

    if (dev < 0x10 && dev >= 0 && axis <= 8 && (&g_joy_dev)[dev] != 0) {
        /* (the original has an unreachable "dev == 0x10 / 0x13: recurse" loop here) */
        prop[0] = 0x14;
        prop[1] = 0x10;
        if (axis == 8) {
            prop[2] = 0;
            prop[3] = 0;
        } else {
            prop[2] = (int)(&g_axis_obj_ofs)[axis];
            prop[3] = 1;
        }
        d = (&g_joy_dev)[dev];
        if (get == 0) {
            if (value < 0)
                value = 0;
            else if (value > 100)
                value = 100;
            prop[4] = value * 100;
            if (SDL_DEVICES) {
                hr = sdlp_joy_prop(dev, axis, saturation, &prop[4], 1);
            } else {
                hr = VT(d, VT_SETPROPERTY, com3_fn)(d, (void *)(uintptr_t)(saturation == 0 ? 5 : 6), prop);
            }
        } else {
            if (SDL_DEVICES) {
                hr = sdlp_joy_prop(dev, axis, saturation, &prop[4], 0);
            } else {
                hr = VT(d, VT_GETPROPERTY, com3_fn)(d, (void *)(uintptr_t)(saturation == 0 ? 5 : 6), prop);
            }
        }
        if (hr >= 0)
            return prop[4] / 100;
    }
    return -1;
}
