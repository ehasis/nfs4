# SDL3 layer 2: timer plan

Survey of 2026-11-28 (branch `sdl3`), after sound. **Status:** plan approved by the user on 2026-11-28, with decisions 1(a) and 2 (all call sites, except the random seed). **Done and validated in the game (steps 1 to 3); result in "Result" at the end and in the project notes.**

## How it works today

### The 128 Hz clock (seg216)

- **Start:** `timer_start(0x80)`, in `platform_init` (`seg134.c:407`; again at `seg134.c:687`, when video returns).
  1. `timeGetDevCaps` and `timeBeginPeriod(1)`;
  2. period in 16.16: `g_period16 = 1000·65536 / rate` (7.8125 ms);
  3. creates the tick thread (`timer_thread_main`, priority 2) and registers `timer_stop` as an exit handler;
  4. arms the first firing and waits for the first tick (up to 5 s).
- **Firing:** `timer_mm_callback` (0x548850), called by winmm, is **a one-shot `timeSetEvent` that re-arms itself**. On each firing:
  1. advances the target time (`g_next_time += period`, with the accumulated fraction);
  2. computes the delay until it, `g_next_time − GetTickCount() − 1` (minimum 1 ms; if it falls more than 1 s behind, it resynchronizes and counts it in `g_late_ticks`), and re-arms the `timeSetEvent`;
  3. wakes three threads through Win32 events:
     - **tick thread** (`g_timer_event`, unless `g_timer_pause_count` ≠ 0);
     - **user callback thread** (`g_cb_event`);
     - **network timer thread** (`timer_wake_thread`, seg303).
- **Tick thread** (`timer_thread_main`, 0x5486c0), on each wake-up:
  - `g_ticks++` and `g_ms_count++`;
  - accumulates `g_pit_accum` from `GetTickCount` (not read anywhere else);
  - runs the up to 8 callbacks of the `g_tickreg` table (seg265). Today there is only one: `tick_timer_callback` (seg044), which counts sub-ticks and, every 4 ticks (32 Hz), wakes the **controller reading thread** (`g_tick_event`).
- **User callback thread** (`timer_callback_thread_main`): runs `g_timer_user_callback` on each wake-up. Today that is `snd_serve_locked` (the sound `serve`).
- **Stop:** `timer_stop`: `timeKillEvent`, `timeEndPeriod`, wakes the tick thread so it exits, and waits.

### Who uses it

- **`g_ticks` is the game clock:** read in 38 files (main loop, physics, menus, network, replays). Only the tick thread increments it, so the interface is narrow: it is enough that it keeps rising at 128 Hz.
- **Network timer (seg303):** a thread that runs up to 8 callbacks under `g_timer_cs` on each wake-up:
  - `TIMER_POLL_ALL` of seg309;
  - `sess_poll_all` of seg424, in the network session.
- **`GetTickCount`:** 21 calls in 8 files, **all through the same IAT slot** (`IAT_GetTickCount`, 0x58f5ac):

  | File | Calls | Function | Use |
  |---|---|---|---|
  | seg216 | 7 | 128 Hz clock | `timeSetEvent` delay, `g_pit_accum`, wait for the first tick |
  | seg271 | 4 | `ddraw_lock_surface` / `ddraw_unlock_surface` | how long the surface stays locked |
  | seg081 | 3 | `menu_run_entry_tick_callbacks`, `menu_init_entries` | menu animation, `(t << 6) / 1000` |
  | seg127 | 2 | `ras_hangup_and_wait` | wait for the dial-up (RAS) connection to hang up |
  | seg311 | 2 | `tcp_connect` | 1 s deadline of the TCP connection |
  | seg015 | 1 | `audio_poll_cd` | CD music pacing, `(t << 6) / 1000` |
  | seg134 | 1 | `platform_get_tick_count` | **random generator seed** (seg103, 3 callers) |
  | seg303 | 1 | `timer_get_tick_ms` | network clock (seg119), video duration (seg165), session announcement (seg310) |
- **Headless:** the deterministic clock (`src/re/headless.c`, `NFS4H_DET=1`) replaces `GetTickCount` and `timeSetEvent` in the IAT. The SDL build and headless are mutually exclusive (`SDL=1 goes alone`), so there is no conflict.

### The problem in the original

`GetTickCount` advances in steps of **15 to 16 ms, even with `timeBeginPeriod(1)`** (measured on this machine). Since the delay of each firing is computed from it, the ticks **hit the average of 128 per second but come out irregular**. In a simulation of `timer_mm_callback` (Python, with `GetTickCount` in steps of 15.625 ms and a precise 1 ms `timeSetEvent`), the intervals between ticks came out at 1, 6–7 and 14–15 ms, instead of a steady 7.8 ms. **This is a simulation:** step 1 measures it in the game.

## Plan

1. **Measure the original in the current SDL build:** a probe (`sdlp_tick_probe`, SDL build only and only with `[SDL] TickLog=1`) called by the tick thread. Every 10 s it writes to `nfs4_sdl.log` the histogram of the intervals between ticks, measured with `SDL_GetTicksNS`. It confirms or refutes the simulation, and serves to validate step 2. A headless test does not work here (headless has its own clock); it is a short visible test.
2. **Timer through SDL** (`sdl_plat.c`; in seg216, under `NFS4_SDL`), touching only the firing:
   - `sdlp_timer_start(fn)` / `sdlp_timer_stop()` with `SDL_AddTimerNS`. The callback calls `timer_mm_callback` (wake the three threads) and returns the interval until the **next absolute target time** (`target += 7,812,500 ns`; the interval is `target − SDL_GetTicksNS()`), with no accumulated error. SDL3 schedules the next firing from the time it processes the previous one, which is why the interval is computed from the target. The resynchronization after more than 1 s stays as in the original;
   - only `timeSetEvent`/`timeKillEvent` go away. **`timeBeginPeriod(1)`/`timeEndPeriod` stay** (they guarantee the ~1 ms `Sleep(1)` of `thread_sleep` in the game's wait loops, without depending on the `SDL_TIMER_RESOLUTION` hint); the winmm import may disappear in the threads phase. The rest of seg216 (threads, events, `g_tickreg`, pause) does not change.
   - **Plan B,** if the histogram still shows deviations above ~1 ms: a dedicated thread with `SDL_DelayNS` until the target time.
3. **`GetTickCount` → `SDL_GetTicks` through the IAT slot,** without touching the 8 files: at startup, `sdl_plat.c` points `IAT_GetTickCount` to `sdlp_ticks_ms()` (`SDL_GetTicks` truncated to 32 bits), with `VirtualProtect`, like the headless `hl_replace`. It covers the 21 calls at once.
   - **Exception: the random seed.** `platform_get_tick_count` (seg134) stays on the Windows `GetTickCount` (one line under `NFS4_SDL`): `SDL_GetTicks` starts from zero when SDL starts, and the seed would come out similar on every launch of the game.
   - The game only uses differences. The `(t << 6) / 1000` in seg015/seg081 overflows after 2³² / 64 ms ≈ 18.6 h of clock, which is less likely when starting from zero.
   - Steps 2 and 3 go together, in a single build, validated with the probe.
4. **Left for the threads phase** (seg191): `CreateThread`, Win32 events (including `PulseEvent` and `WaitForMultipleObjects`), `TerminateThread`, priorities and critical sections. Until then the timer keeps waking the threads through Win32 events.

## Decisions (made on 2026-11-28: 1(a) and all call sites, except the seed)

1. **Tick spacing:**
   - (a) regular, 7.8125 ms (**recommended**): the same average of 128/s, with less variation in frame pacing;
   - (b) reproduce the original's irregularity (only makes sense if the game depends on it, and nothing indicates that).
2. **Reach of `GetTickCount`:**
   - all call sites in the game (**recommended**: removes the Windows clock from the SDL build);
   - or only seg216.

## Validation

- The normal static build stays byte-identical, and `tools/headless_check.py` passes.
- Visible test with the probe on, before and after:
  - the interval histogram (expected after: almost everything at 7–8 ms);
  - 128 ticks/s on average, in a long session;
  - the race, menus and sound as before (the sound `serve` depends on the timer);
  - Alt+Tab and minimize.
- Compare the feeling of smoothness with the current build.

## Result (2026-11-28)

Two visible sessions on the same exe, with `TickLog=1`, histogram per 10 s window:

| | Original (`Clock=0`, 76 s) | SDL (`Clock=1`, 67 s) |
|---|---|---|
| Ticks/s | 127.4–128.1 | 127.9–128.0 |
| Intervals in the 7 ms bin | ~3% | ~84% (the rest at 6 and 8 ms) |
| Interval range | 0.6–15.7 ms (one spike of 61.7) | 6.3–9.4 ms (5.5–13.4 in the opening window) |
| Mean deviation from 7.8125 ms | 3.96 ms | 0.16 ms |
| SDL callback delay | — | mean 0.1 ms, maximum 2.3 ms, 0 resynchronizations |

The simulation was confirmed. Plan B was not needed. Both sessions exited with code 0, no hangs and no audio dropouts; the user felt the game was smoother with the SDL clock.
