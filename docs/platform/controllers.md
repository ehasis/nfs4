# SDL3 layer 2: controllers plan

Approved by the user on 2026-11-28 (branch `sdl3`), after the window, keyboard and mouse.

## How it works in the original

The game treats any controller as a DirectInput device (seg060), enumerated once at startup (`dinput_enum_joysticks`, called by `game_refresh_joystick_config` in seg103). On each read (`dinput_poll_joystick`) it receives a `DIJOYSTATE` (0x50 bytes):
- 8 axes from 0 to 65535: X, Y, Z, Rx, Ry, Rz and 2 sliders;
- 4 POVs in hundredths of a degree (0xffffffff = released);
- 32 buttons (0x80 = pressed).

seg060 itself adds the previous copy, the held-button mask and the 8-direction POV codes, and hides the first press of each button. On top of that:
- **commands** (seg057, seg068): each command points to "device N, axis/button/POV M";
- **dead zone and saturation** per axis, which the game adjusts (seg071, seg103) and DirectInput applies;
- **force feedback** (seg102), which is only enabled on devices with flag 8 (FF).

`game_refresh_joystick_config` compares the type, the button, POV and axis masks, and the name of each device with what is saved in the configuration. If anything changed, it discards the saved commands and applies the default preset (seg113), which for a gamepad (type 4) is: X axis on the steering wheel, button 0 to accelerate, button 1 to brake, and so on.

The user's controller is an Xbox One Controller (a gamepad in SDL, with rumble and no wheel force feedback). Through DirectInput it appears with both triggers on a single axis (Z) and without rumble.

## User decisions

1. Gamepad layout **identical to DirectInput's**, with no separate triggers.
2. Rumble and force feedback **deferred**.
3. A controller that disconnects **stays out until the game is restarted** (as with enumerating only once).

## Plan

1. **In `src/sdl/sdl_plat.c`:** controllers through SDL, opened at enumeration (up to 16), each returning a `DIJOYSTATE` equal to DirectInput's.
   - **Gamepads** through the SDL gamepad API, in the layout DirectInput gives the Xbox controller:
     - axes: X/Y = left stick, Z = triggers combined (left rises, right falls, centered at rest), Rx/Ry = right stick;
     - buttons: A, B, X, Y, LB, RB, Back, Start, L3, R3;
     - POV 0 = d-pad.
   - **Other devices** (wheels, joysticks) through the SDL joystick API: up to 8 axes, 32 buttons and 4 hats, in SDL order.
   - The type comes from SDL: gamepad, wheel, other. The game picks the default preset from it.
2. **Dead zone and saturation:** stored and applied in `sdl_plat.c` as DirectInput did (0 to 10000, around the axis center), with the values the game defines.
3. **In seg060, under `NFS4_SDL`:**
   - DirectInput is no longer created (the mouse already came from SDL);
   - the COM calls for enumeration, capabilities, reading, axis properties, acquire and shutdown move to SDL;
   - the rest of the game logic stays as is;
   - the force feedback functions do not change: without flag 8 on the device, they already do nothing.
4. **Disconnection:** reading a controller that disappeared fails, and the game zeroes its state, as with a failing read in DirectInput. It does not come back until restart.

## Expected effects

On the first launch of the SDL build, the game sees a "new" device (the SDL name is different) and applies the default gamepad preset. This only happens in the `SaveData` of the test folder.

## Validation

- The normal static build stays byte-identical, and `tools/headless_check.py` passes.
- Visible test with the user:
  - menus with the controller;
  - race with the default preset;
  - controls screen: assigning axes and buttons, dead zone;
  - controller and keyboard together.
