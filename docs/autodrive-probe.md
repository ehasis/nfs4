# A02: probe of the input and the AI plan (T01)

Provisional probe in `src/re/autodrive.c`, headless build only (`NFS4H_AUTODRIVE_PROBE=1`; `=2` also forces `g_remote_in = +100` after tick 600, to see the sign of the steering). Hook point: `replay_record_player_input` (seg141), right after `ctrlpoll_fetch_remote_state`.

## The four bytes of the input ring

`ctrlpoll_poll_inputs` (seg112, 0x4df090) builds 4 bytes per local player in `DAT_0081ac38` and `ctrlpoll_submit_input_state` pushes them to the synchronization layer (`inpsync_push_input`) or to the network. On each tick, `ctrlpoll_fetch_remote_state` brings the player's 4 bytes back into `g_remote_in` (0x81a894), and `replay_record_player_input` writes them to the replay ring (or `replay_play_player_input` takes them from the replay).

| Byte | Global | Origin in the poll | Use in the car (`input_apply_state_to_car`, seg049) |
|---|---|---|---|
| 0 | `g_remote_in` (0x81a894) | `(r1 - r0) >> 1` of the two steering bindings (signed, about −127…+127) | `input_top_byte = g_in_dword >> 24` (signed); `cardyn_update_gearbox` ramps `steer_feedback` toward it (`turn_in_ramp`/`turn_out_ramp`) |
| 1 | `g_in_byte0` (0x81a895) | value of the accelerator binding (0…255) | `input_steer = g_accel[byte]` (`accel.txt` table, identity without the file): **accelerator** (the field name is old) |
| 2 | `g_in_byte1` (0x81a896) | value of the brake binding (0…255) | `input_steer_b`: **brake** |
| 3 | `g_in_cmd` (0x81a897) | bits 0x10 and 0x20 of two bindings; low nibble = the last pressed of nine bindings (1…9) | 0x10 → `input_flag_455` (handbrake; the physics zeroes it), 0x20 → `siren_flag`; nibble: 1 focus on the cop, 2 **reposition** (`carupd_respawn_car_offset(car, 1)`), 3/4 gear up/down (`ctrlpoll_nav_step_*`), 5 signal, 6 spikes, 7/8/9 others |

- `ctrlpoll_fetch_remote_state` zeroes the nibble when it repeats (`g_nibble[player]`): a command counts once per press. The pilot sends a command on one tick and 0 on the next.
- **Gear:** with automatic transmission (`trans_mode == 1`), `gear_request` comes from `ctrlpoll_nav_step_value` (0 reverse, 1 neutral, 2 drive) and `cardyn_update_desired_gear` engages drive with the accelerator and reverse with the brake while stopped (swapping accelerator and brake in reverse). The pilot does not need gear commands in automatic.
- **Steering sign (observed, `PROBE=2`):** with `g_remote_in = +100`, the heading error measured in the car's frame (`atan2(v·heading_basis[0..2], v·heading_basis[6..8])`) drops from +0.2° to −25°: the car turns toward the side of `heading_basis[0..2]`. Therefore **steering = +K · error** (positive error = target on the positive side).

## The AI plan on the player's car

The probe, on each simulation tick of the player:
1. on the first tick of the race, fills in the car's AI parameters (`aidrv_init_car_params` with bit 4, "human", briefly cleared; the rest of the AI state was already zeroed by `aitrack_init_car` of the carsetup, which runs for all cars);
2. saves `g_lcg_state`/`g_rand_prod` and a copy of the car (0xad4 bytes);
3. runs `airace_update_car`, `aiphys_ramp_lateral_target(car, 0.2)` and `aitrack_get_steer_target_vector` (the three parts of the plan that the AI physics uses: state, lane/target speed, lateral ramp and heading vector);
4. restores the generator and puts back any byte of the car written outside the AI block (`0x5a8–0x777` and `0x804–0x83f`), logging it as `OUT:`.

The fields the plan needs and that the AI physics maintains on its own cars (`lane_center`, `lateral_pos`, `speed`, `abs_speed`) are updated for **all** cars by `carupd_update_race_state` (seg038): on the player's car they are already valid.

### Log (race_quick.txt, `--det`, script throttle held)

```
probe: start, car 0 racer 0 flags 5 node 1071
probe: tick 0 node 1071 st 0/0 fl 00/00 lane 6 lat 0.00>0.00 tspd 0.00 spd 0.00 tgt 13.3 -2.6 -12.8 err 1.2 in 0/0/0/00
probe: tick 32 node 1071 st 1/0 fl 00/00 lane 6 lat -2.00>-2.00 tspd 72.34 spd 0.00 tgt 14.5 -2.6 -11.2 err 0.2 in 0/255/0/00
probe: tick 672 node 1073 st 1/0 fl 00/00 lane 6 lat -1.80>2.00 tspd 72.34 spd 8.84 tgt 13.6 -2.1 -10.9 err 0.4 in 0/255/0/00
probe: tick 704 node 1074 st 1/0 fl 00/00 lane 6 lat 1.40>2.00 tspd 72.34 spd 10.72 tgt 11.4 -2.0 -13.3 err 2.1 in 0/255/0/00
probe: tick 1184 node 30 st 1/0 fl 00/00 lane 5 lat -2.00>-2.00 tspd 65.10 spd 38.54 tgt 31.1 1.2 -39.6 err 2.5 in 0/255/0/00
probe: tick 1248 node 37 st 1/0 fl 00/00 lane 4 lat -3.60>-4.00 tspd 65.10 spd 21.05 tgt 12.5 0.3 -25.7 err 2.3 in 0/255/0/00
probe: so far: bytes written by the plan in 640 ticks (lcg changed in 0):
probe:   5b8-5b8 5bc-5bc 5c8-5c8 5cc-5cc 6b4-6b5 6b8-6b8 804-80b 81c-81e
probe:   828-82b
```

(`st` = `cop_ai_state`/`next` at +0x688, `fl` = bytes 0/1 of `ai_flags`, `lat` = `lateral_cur` > `target_lateral`, `tspd` = `target_speed`, `spd` = `speed`, `tgt` = heading vector in world space, `err` = heading error in degrees, `in` = the 4 bytes of the ring.)

- The plan goes from state 0 to 1 (normal race), picks a lane (`lat` alternates between −2 and +2 on lane changes), gives the target speed from the speeds file (72.3 → 65.1 in the curve) and a heading vector ahead in the lane. The speeds are in the same unit as the car's `speed` (`aitraf` copies one into the other).
- **Bytes written by the plan:** only inside the AI block (`gate_state`, `lane_left/right`, `stuck_time`, `stuck_node`, `target_speed`, `target_lateral`, `speed_scale`, `lateral_cur`). No `OUT:`.
- **Generator:** unchanged over the script's 1490 ticks (the state 0 draw and the state 2 draw exist, which is why save/restore stays, D8).
- **Trace:** `race_quick.txt --det` with the probe on gives the **same trace** byte for byte as without it (`build/a02_rq_off.trace` × `build/a02_rq_probe.trace`): the AI state left on the player's car is read by nobody else in this stretch.
- `headless_check.py` with the probe off: OK, 16 of 16.

### Paths that can move the car (to be neutralized in mode 2)

The plan has three paths that reposition the car directly (`carupd_respawn_car_offset`), without going through the input ring (the replay would not see them):
- `airace_check_stuck_and_reset`: no node progress for 0x280 ticks (`stuck_time` +0x6b4, `stuck_node` +0x6b8);
- `aitrack_get_steer_target_vector`: `unk_838` > 1000 (invalid lane) and `hit_count` (+0x5e4) > 8.

## Chosen path

### Mode 2 (default): plan on the car itself, controller, player physics

The plan runs **on the player's own car** (no need for the ghost car), as in the probe, with:
- generator saved and restored (D8);
- the guard on bytes outside the AI block kept (puts them back and logs once, if any appear);
- the plan's repositionings neutralized before each call (`stuck_time = g_frame_tick`, `hit_count` ≤ 8, `unk_838` ≤ 1000), and its own "stuck" detector that sends ring command 2 (the replay records it);
- controller: steering `g_remote_in = clamp(K · error)`, with the heading error of the plan's vector in the car's frame; accelerator/brake (`g_in_byte0`/`g_in_byte1`) from the difference between `target_speed` and `speed`; `g_in_cmd` = 0 except for repositioning; gear by the automatic (T03 checks against the race's `trans_mode`).

### Mode 1 (optional): the player's car becomes an AI racer

What an AI racer has that the player does not (carsetup, `kind & 2`, and `carsetup_set_update_callbacks`):
- `flags`: player `0x05` (1 racer, 4 human); AI `0x0b` (1, 2 AI, 8 AI racer). The physics switches by itself: `cardyn_step_physics` diverts to `aiphys_step_car` with `flags & 2`, checked every tick;
- `callbacks[2]`: `input_apply_state_to_car` → `airace_update_car`. `carupd_call_input_callback` reads the pointer on every tick, so the swap works mid-race (the cblist holds `carupd_call_input_callback`, not the callback); `callbacks[1]` (replay) becomes `NULL` on the AI;
- lists: `g_car_ptrs_ai[g_cops_a++]` and `g_car_ptrs_ai_racers[g_ai_racer_count++]`; `g_car_ptrs_racers` and `g_car_ptrs_setup_racers` the player already has (the latter is what the camera and HUD use through `racer_index`);
- AI parameters (`aidrv_init_car_params` without bit 4) and `airace_init_car_flags` (which the player already receives, since it has `flags & 1`).

`aicop_swap_player_cop` (seg007) does the same between two cops (callbacks, bits 2/4 of `flags`, states, `racer_index`, the `cop_racers`, `setup_racers` and `ai` lists, gear). What is missing for mode 1: undoing it when leaving the race (restoring `flags`, `callbacks[2]` and removing the car from the AI lists), and observing the replay (the player stops recording input: `input_apply_state_to_car`, which calls `replay_process_car`, does not run), the HUD (gear, rpm) and the camera (T04).

### Mode 1 observed (T04)

Done at the end of `carsetup_set_update_callbacks` of the player's car (`autodrive_car_setup`), when all cars are already registered, loaded and with the AI state zeroed: `flags` 0x05 → 0x0b, `callbacks[1]` = NULL, `callbacks[2]` = `airace_update_car`, the car enters `g_car_ptrs_ai` and `g_car_ptrs_ai_racers` (6 AI cars in the simple race, counting the player) and receives the AI parameters. There is nothing to undo on leaving: carsetup rebuilds flags and lists on every race. Switching back mid-race (`ad_make_player`) is left for the T05 key.

`race_auto.txt` with `autodrive 1` (`build/a02_tracks/race_auto_m1.txt`): exit code 0, 3 runs per build and the same trace in the normal headless and SDL builds. The car races like the opponents (speed 40 to 69, against 20 to 35 in mode 2), without repositioning, and finishes the two laps in ~14,700 ticks (mode 2 takes ~28,000).

- **Replay:** the player does not record input (`input_apply_state_to_car`, which calls `replay_process_car`, does not run). On playback after the finish, the car remains an AI racer (playback does not redo the carsetup), and the AI drives it again: at playback tick 1502 it is at node 101 at 48, instead of repeating a recorded race. It is not a faithful playback, but it does not crash or hang.
- **HUD and camera:** cannot be seen in headless; left for the visible test (T05 and the manual test plan).
