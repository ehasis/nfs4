# SDL3 layer 2: mouse and keyboard plan

Approved by the user on 2026-11-28 (branch `sdl3`). It comes after the first step of layer 2 (window and keyboard through SDL messages, validated in the game; see "SDL3 as the platform in the exe: layer 2" in the project notes).

## How the mouse works in the original

The game does not use the Windows cursor. It reads the mouse through DirectInput in **exclusive** mode (seg060) and receives only raw deltas. With them it moves a cursor of its own, which it draws itself (`render_draw_window_quad`, seg059), in video-mode coordinates (640×480 in the menus) and clamped to the edges (`dinput_set_mouse_bounds`, called with the screen clipping rectangle in seg129). `dinput_poll_mouse` returns:
- the position;
- the buttons: bits 0–3 pressed, bits 8–11 "released", which counts as a click; `g_mouse_cb` is called when any button was released;
- the wheel: the last value in the buffer, 120 per notch.

Who reads it:
- the menus (seg087, seg124 `dinput_set_mouse_pos` to put the cursor over an item);
- the race, where a click chooses the car the camera follows (seg153 `sim_poll_mouse_select_car`);
- the replay (seg141) and the render frame (seg140);
- the cursor drawing (seg059).

Exclusive mode is what trapped the mouse in the window when the game ran windowed.

## Mouse plan

1. **In `src/sdl/sdl_plat.c`:** a mouse state fed by SDL events on the window thread and protected by a lock, because the reader is the main thread. It keeps:
   - the position;
   - a short queue of button changes, in order, so that a press and release between two reads still becomes a click, like the 32-event DirectInput buffer;
   - the wheel, 120 per notch, as in DirectInput.
2. **Absolute mode (default):** the Windows cursor position inside the 4:3 area drawn by the driver becomes a game coordinate, respecting the bounds the game defines. The Windows cursor is hidden over the window, and the game draws its own. When windowed, the mouse leaves the game area freely, and the window can be dragged and resized.
3. **The 4:3 area:** the SDL3 driver publishes the rectangle where it draws as a property of the SDL window, which is the same window on both sides (hosted driver). That way the conversion is correct with any `Scale`/`Render`. Without the SDL3 driver, the computed 4:3 fit is used.
4. **Relative mode (optional, `[SDL] MouseRelative=1`):** captures the mouse and uses raw deltas, like the original.
5. **In seg060, under `NFS4_SDL`:** `dinput_init_mouse`, `dinput_poll_mouse`, `dinput_set_mouse_pos` and `dinput_set_mouse_bounds` now use SDL. `dinput_set_mouse_pos` also moves the Windows cursor to the requested position, only while the window has focus. Removed:
   - the DirectInput mouse device;
   - the `SwapMouseButton` trick (SDL already delivers the buttons swapped);
   - the `WM_SETCURSOR` handler.

   DirectInput remains only for the controllers, until the controllers step.

## Plan for the rest of the keyboard

The essentials are already through SDL and validated. Remaining:
1. `kbd_detect_nec_keyboard` (seg324, `GetKeyboardType`): returns "not NEC" in the SDL build.
2. **Alt+Tab and the Windows key:** the original blocked them in fullscreen with a system hook. They keep working by default, with an optional `[SDL] GrabKeyboard=1` (`SDL_SetWindowKeyboardGrab`) to capture them as in the original.
3. Keys stuck on focus loss: SDL releases the keys, and the game clears `g_key_state` on `WM_ACTIVATE`. Check in the test.

## User decisions

- Mouse in **absolute mode** by default (relative optional).
- **Alt+Tab free** by default (capture optional).

## Validation

- The normal static build stays byte-identical, and `tools/headless_check.py` passes.
- Visible test with the user:
  - menus with the mouse (click and wheel) in fullscreen and windowed;
  - dragging and resizing the window;
  - Alt+Tab and back;
  - a race with a click to switch the camera car;
  - the `MouseRelative=1` mode.

## Cuts after the first implementation (user request, same day)

To reduce the diff, the following were removed:
1. relative mode (`MouseRelative=1`);
2. `GrabKeyboard=1`;
3. the duplicated mouse bounds: `sdl_plat.c` returns only the converted position, and seg060 clamps with the original code;
4. the 4:3 area published by the driver: `sdl_plat.c` computes the mode's 4:3 fit in the window, with the mode size the game passes (`g_disp_w`/`g_disp_h`). It works with any driver; with `Scale=N` in the SDL3 driver the conversion would come out wrong;
5. the SDL version of `win_warp_cursor` and `sdlp_warp_mouse`, dead without the mouse messages;
6. the replacement of the NEC keyboard detector (seg324): on Windows the original `GetKeyboardType` works.

Kept:
- the mouse state in `sdl_plat.c`: position in window pixels, the position requested by the game until the mouse moves, the button queue and the wheel;
- seg060 reading from it;
- the system cursor hidden when the window gains focus;
- flushing the buffer in `dinput_set_mouse_pos`;
- the inverted wheel direction.
