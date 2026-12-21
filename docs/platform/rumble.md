# Controller rumble in the SDL build (spec R05, T03/T04)

Survey for T03: what the game does with force feedback (FF), observed with the headless SDL probe `NFS4H_FFB_PROBE=1`, and how the SDL build converts it into `SDL_RumbleGamepad`. T04 implements it.

## How the game reaches DirectInput

- **Only through seg060.** seg102 (`src/game/seg102_ffb.c`, the effects logic) calls only the seg060 wrappers: `dinput_ff_create_effect`, `dinput_ff_update_effect`, `dinput_effect_start/stop/unload`, `dinput_ff_set_gain`, `dinput_ff_stop_and_actuators_on` and `dinput_ff_actuators_off`. Outside them there are only two calls to `dinput_ff_set_gain`: `seg074_fesliders.c:171` (the adjustment screen) and `seg103_game_setup.c:372` (the device's saved gain). All the FF COM calls live in `src/game/seg060_dinput.c`:
  - **device:**
    - `SendForceFeedbackCommand` (vtable 0x58), with commands 1 (reset), 2 (stop all), 4/8 (pause and continue) and 0x10/0x20 (actuators on and off): `:633`–`:722`, `:864`;
    - `SetProperty` 7 (`DIPROP_FFGAIN`, `:726`) and 9 (`DIPROP_AUTOCENTER`, `:648`);
    - `CreateEffect` (0x48, `:764`);
  - **effect:** `SetParameters` (0x18), `Start` (0x1c), `Stop` (0x20), `Download` (0x28) and `Unload` (0x2c), in `:833`–`:1000`.
- **Flag 8.** The game only enables FF on a device with flag 8:
  - `ffb_find_device` (`seg102_ffb.c:67`) looks for the first device with the flag;
  - seg060 sets the flag from `DIDC_FORCEFEEDBACK` of `GetCapabilities` (`seg060_dinput.c:486`);
  - the SDL build (`#ifdef NFS4_SDL` in seg060) does not set the flag today, so nothing runs.
- **The menu shows the option when device 0 has flag 8.** The `CTRL1_FORCEFEED` entry is disabled without it, in the menu controls screen (`seg068_ctrlcfg.c:901`) and in the pause one (`seg083_pause.c:512`). The option leads to the adjustment screen (seg074, `fesliders_*`):
  - the master gain goes to the gain of device 0 (`g_master_val`);
  - there is one control per effect: kick (`g_ffb_set_kick`), surface (`g_ffb_set_surf`), RPM (`g_ffb_set_rpm`) and the two condition ones (`g_ffb_set_cond_a/b`, mutually exclusive).

## Effects the game creates

`ffb_create_effects` (`seg102_ffb.c:89`) creates four effects on the device. The type is the index into the `g_effect_guids` table (0x5b2bd0), checked in `nfs4.exe`: 0 constant force, 3 square wave, 4 sine, 9 spring.

| Slot | Type | Used by | Parameters seen (probe, `race_auto.txt`) |
|---|---|---|---|
| 0 | constant force | `ffb_play_kick_effect` (`:779`): hit on car/wall (`ffb_play_collision_kick`, `:272`), hit on a track object (`ffb_play_track_object_hit`, `:320`), landing after a jump (`ffb_update_frame`, `:712`), gear shift (`ffb_play_gear_shift_jolt`, `:351`) | magnitude 3,948–10,000; duration 345–1,000 ms; gain `g_ffb_set_kick` (100 → 10000); 17 kicks in a race |
| 1 | square wave | surface vibration (`ffb_update_surface_vibration`, `:601`), 1st/reverse jolt (`ffb_play_gear_shift_jolt`) | magnitude 1,500–6,000; period 52,632–333,333 µs (19 to 3 Hz); infinite; turns on and off with the surface (49 starts) |
| 2 | sine | engine RPM (`ffb_update_rpm_effect`, `:573`), every 10 ticks | magnitude 1,710–6,033; period 33,333–100,000 µs (30 to 10 Hz); gain `g_ffb_set_rpm` (50 → 5000); 963 updates |
| 3 | spring | condition effects A/B (`:421`, `:488`): wheel centering | 7,122 updates; **out of scope** (a gamepad has no spring): accepted and ignored |

Probe lines (`build/ffb_probe_race_auto.log`, format `ms tick`):
```
265 ms     1 t  ffb probe: SendForceFeedbackCommand 1
265 ms     1 t  ffb probe: SetProperty gain 7500
265 ms     1 t  ffb probe: effect 0 (constant) CreateEffect flags ffffffff dur 200000 gain 10000 dir 0 mag 10000
265 ms     1 t  ffb probe: effect 1 (square) CreateEffect flags ffffffff dur -1 gain 10000 dir 0 mag 10000 off 0 phase 0 period 29412
265 ms     1 t  ffb probe: effect 2 (sine) CreateEffect flags ffffffff dur -1 gain 10000 dir 0 mag 2000 off 0 phase 0 period 100000
265 ms     1 t  ffb probe: effect 3 (spring) CreateEffect flags ffffffff dur -1 gain 10000 dir 0 cond off 0 pos 10000 neg 10000
(race_quick) 922 ms 2457 t  ffb probe: effect 0 (constant) SetParameters flags 41 dur 1000000 gain 10000 dir 7800 mag 10000
(race_quick) 922 ms 2457 t  ffb probe: effect 0 (constant) Start 1 0
(race_quick) 860 ms 2113 t  ffb probe: effect 1 (square) SetParameters flags 100 dur -1 gain 10000 dir 0 mag 2000 off 0 phase 0 period 90909
(race_quick) 469 ms  915 t  ffb probe: effect 2 (sine) SetParameters flags 104 dur -1 gain 5000 dir 0 mag 1710 off 0 phase 0 period 100000
9906 ms 33668 t  ffb probe: SendForceFeedbackCommand 20
```

**Probe observations:**
- **The default preset already binds the controller to the player.** `ffb_find_player_car_for_device` finds the car with no configuration; the probe did not need to force `g_ffb_car`.
- **In the replay the game sends no effect at all:** from tick 32,628 on, only stops.
- **On pause and on exit,** the game stops effects 0 and 2 and the vibration/condition ones (`ffb_pause_*`, `ffb_stop_all_*`). At the end it sends `SendForceFeedbackCommand 0x20` (actuators off, `ffb_actuators_off`, seg134).
- **The gear shift produced no kick in the automatic race.** The jolt only comes out with the RPM and gear of the player's car (`ffb_play_gear_shift_jolt`, called by seg132): left for the visible test.
- **The device gain** comes from the saved configuration (75 → `DIPROP_FFGAIN` 7500).

## Emulation in the SDL build (T04)

**Where:** seg060 under `#ifdef NFS4_SDL`, like the rest of the controllers (`controllers.md`). Each FF COM call becomes a platform call, in `src/sdl/sdl_plat.c` (or in a new `sdl_ffb.c`). The seg102 logic does not change. The SDL headless disables `NFS4_SDL` in seg060 and stays without controllers, so the traces do not change.

| Game call (seg060) | In the SDL build |
|---|---|
| `GetCapabilities` / `dinput_enum_joysticks` | flag 8 on the device when it is a gamepad with `SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN` and `[SDL] Rumble=1` |
| `SendForceFeedbackCommand` 1, 2 | stops all effects of the device |
| `SendForceFeedbackCommand` 4 / 8 | pause / continue (the mix gives zero while paused) |
| `SendForceFeedbackCommand` 0x10 / 0x20 | actuators on / off (off: zero mix) |
| `SetProperty` 7 (`DIPROP_FFGAIN`) | device gain, 0–10000 |
| `SetProperty` 9 (autocenter) | ignored (wheel) |
| `CreateEffect` | registers the slot's effect: type, the slot's `DIEFFECT` (duration, gain, type parameters) |
| `SetParameters` | rereads duration, gain and parameters (magnitude, period) from the slot's `DIEFFECT` |
| `Start` / `Stop` | effect active from now / stopped |
| `Download` / `Unload` | nothing (always "loaded") |

**Mix** (on each update and on each controller read, `sdlp_joy_state`, so that effects with a duration expire):
```
k   = effect gain / 10000 × device gain / 10000 × RumbleGain / 100
constant (kick), until the duration expires:  low += mag × k        high += mag × k / 2
square (surface):                             low += mag × k × g    high += mag × k × (1 − g)
sine (RPM):                                                         high += mag × k / 2
spring:                                       ignored
g = 1 with period ≥ 150,000 µs (up to ~7 Hz, coarse surface), 0 with period ≤ 50,000 µs (20 Hz), linear in between
motor = min(65535, sum × 65535 / 10000)
```
- `SDL_RumbleGamepad(low, high, 250)` only when the mix changes. The 250 ms duration guarantees the controller stops by itself if the game stops updating (hang, focus loss).
- Zero on pause, with the actuators off, on window focus loss (`SDL_EVENT_WINDOW_FOCUS_LOST`) and on exit.
- The direction (0–360°) is ignored: a gamepad has no force axis.

**Configuration** (`[SDL]` section of `nfs4.ini`):
- `Rumble=1`, the default; with 0, no flag 8, today's behavior (the menu without the FF option);
- `RumbleGain=100`;
- `RumbleLog=1` logs to `nfs4_sdl.log` each effect created, the parameters, the start, the stop, the commands and the mix sent.

## The probe

`NFS4H_FFB_PROBE=1`, SDL headless only (`src/re/headless.c`, `hl_DirectInputCreateA`):
- a fake DirectInput with an FF gamepad ("FFB Probe Pad"), with no input (`Poll` fails) and no mouse;
- logs every FF call to `nfs4_headless.log`;
- `hl_game_ffb_probe` (`headless_game.c`) points `g_ffb_car` to the player's car if no controller is bound to the pad.

When off, `DirectInputCreateA` fails as always and the traces do not change. The Win32 headless has no probe.

Example: `NFS4H_FFB_PROBE=1 python -I tools/headless_run.py tests/headless/race_auto.txt --det --timeout 300`.
