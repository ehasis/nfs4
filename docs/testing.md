# Testing

This document explains how the recompiled game is tested: the headless "network" (scripted runs of the whole game
compared against reference traces), the coverage tool that measures it, the stress mode, and the unit tests of the
platform and compiler layers. Identifiers (script names, options, environment variables) are the ones in the code.

## 1. Why: the headless network

The goal of the project is source code that builds and plays like the original `nfs4.exe`. Since the original
compiler was dropped (spec R07, then R08c), no byte-for-byte comparison with the original executable is possible any
more. What guarantees that a change did not alter the behaviour of the game is the **network** (the "safety net"
of spec R02): a battery of scripted runs of the real game, without a person, a visible window, a GPU or a sound
device, on a deterministic clock. Each run writes a trace of what the game did, and the trace is compared line by line
with a reference trace kept in the repository.

- A change that should not alter behaviour (a refactor, a rename, a compiler flag) must leave every trace equal.
- A change that alters behaviour on purpose must say why, and the references are updated with a justification
  (section 5).
- The traces are fine-grained: menu state, the cars of the race, a hash of everything the game draws and of everything
  it mixes. A change in the recompiled code that matters shows up in some channel.

The network is the main regression test. The unit tests (section 10) cover the platform and the compiler layer under
it.

## 2. Prerequisites

- **An installed copy of the game**: Need for Speed: High Stakes, build 4.50, with the Modern Patch (`nfs4.exe`,
  `Data/`, `SaveData/`, ...). The repository holds no game data of its own beyond what the build needs.
- **`local.cfg`** at the root of the repository, made by copying `local.cfg.example`. It is not in git. The one key
  today is `game_dir`, the folder of the installation:

  ```
  game_dir = <the folder of the installation>
  ```

  Forward slashes work everywhere. On Linux (WSL) a Windows drive path is translated to its WSL path when read.
  `tools/localcfg.py` reads the file; `python -I tools/localcfg.py game_dir` prints the value, and the shell scripts
  use that. A tool that needs the game and finds no `game_dir` stops with a hint.
- **The toolchain**: `tools/build.sh` sources `tools/toolenv.sh`, which puts the portable toolchain of `ext/` on the PATH
  (llvm-mingw with Clang, GCC x86-64, CMake, Ninja, SDL3 for mingw); on Linux it is the system's. Use Git Bash for the
  `.sh` scripts on Windows.
- **The SaveData snapshot** in `tests/headless/savedata`, and optional layers in `tests/headless/savedata-<NAME>` (see
  below).

### The SaveData snapshot

Every run of the game, visible or headless, rewrites files of the player's `SaveData`: `config.dat`, `RECORDS.DAT`,
`replay.rp4`, `ghost.gst`, `CARSPECS/player*.spc`, the career database in `DB/` and more. A run also starts differently
depending on what is there (the starting node of a race, for instance, changed with the saves). For results that can
be compared, every run must start from the same saves.

- **The snapshot** `tests/headless/savedata` holds only the files the game writes: in the root `config.dat`,
  `RECORDS.DAT`, `replay.rp4` and `ghost.gst`; `CARSPECS/player*.spc`; `DB/` (the career database); `SAVES/`; and five
  `CARS/*/car.FEC`. It is 112 files, about 1.7 MB, with only the folders that have files.
- **The list** `tests/headless/savedata.md5` gives the md5 and relative path of each file. `headless_check.py` refuses
  to run when the folder does not match the list exactly (same files, same contents).
- **The references only hold for this snapshot** and for the game data of the Modern Patch. The snapshot is a
  one-time copy of a played `SaveData`, kept in the repository so that anyone with the game gets the same traces; no
  tool recreates it. Never edit it by hand: a change needs new references.
- **A layer** `tests/headless/savedata-<NAME>` holds only the files that differ from the snapshot and is applied over it.
  Its list is `tests/headless/savedata-<NAME>.md5`. There is one: `garage` (`savedata-garage.md5`, 20 files), a
  career with a bought car (the 4th of the garage, without upgrades and damaged), used by `garage.txt`.

### The sandbox

Runs never touch the player's `SaveData`. `tools/headless_run.py` runs the game in a **sandbox**, `build/game-sandbox`
(on Linux, `~/nfs4hs-sandbox`), built from the game folder:

- The folders of the game (`Data`, `drivers`, ...) are junctions to the real ones (symbolic links on Linux). Small
  files (dlls, inis, confs) are copied. Executables, logs and the SaveData are not taken.
- The sandbox's `SaveData` is a folder of its own, in two parts. The part the game only reads (the add-on cars in
  `CARS`, `Carlist.hsc`, the `car.FEC` that are never written) is copied from the game's `SaveData`, again whenever the
  copy differs. The part the game writes is restored from the snapshot (plus the layer, if any) **before every run**:
  whatever else the game created there in the previous run is deleted first. `--keep-save` skips that restore.
- The tool refuses to touch a `SaveData` that is a link; never delete `build/game-sandbox` recursively, because it
  holds junctions into the real game folder. `--real` runs in the game folder itself, with the player's own SaveData:
  use it only on purpose.

## 3. The headless mode

The headless mode runs the whole game with nothing to see or hear, driven by a script, so that tests run unattended.
It is a separate build of the same source (`NFS4_HEADLESS`, `src/headless/`); the product executable does not contain
it. What it does (the header comment of `src/headless/headless.c` is the reference):

- **Window and input:** the window is created and pumped as usual but never shown or activated, and the game cannot move
  the cursor or hook the keyboard. DirectInput fails to create (no mouse, no joystick); keys come from the script and
  enter the game's own keyboard path. Message boxes are logged and answered without showing anything.
- **Video:** the null THRASH driver (`src/headless/nullthrash.c`), built into the executable. It draws nothing but gives
  the game valid answers (modes, textures, a writable 2D buffer) and hashes what the game hands to it.
- **Sound:** off by default (the state of a failed sound initialisation). With the deterministic clock, a null sound
  driver mixes on the virtual clock and hashes the result (`NFS4H_SOUND=0` keeps sound off).
- **Movies:** off (`NoMovies=1`) unless a script turns them on with `#! ini NoMovies=0`.
- **Watchdog:** `NFS4H_TIMEOUT` seconds of real time (default 300), then exit code 124 after a thread dump.
- **Log:** `nfs4_headless.log` in the run folder: the script steps, the frontend state on every change and, during a
  race, once a second, the simulation tick, lap, track node, speed and position of the player's car. When a race starts
  it names the track and weather (`race track <TR*.INI> weather <0|1|2>`).

### The deterministic clock

`headless_run.py --det` (`NFS4H_DET=1`) replaces the game's timers with a virtual clock. Game time moves only where
the main thread waits for it, in fixed steps (the game's 128 Hz tick), so a run does not depend on the machine or on
thread scheduling. The script runs in lock step with the main thread, and its waits count virtual time. Other sources
of non-determinism are removed: the wall clock (`time()`, `GetLocalTime`) is 2000-01-01 plus the virtual time; sound is
mixed on the virtual clock; before each tick the main thread waits for the asynchronous I/O queues to drain (a 5 s
real-time limit logs a warning); and the game's own clock-polling waits (music fade, movie, 3D car loading) have hooks
that advance the clock.

A deterministic run ends with `clock: N virtual ticks, 0 by the fallback`. If the clock does not move for 2 s of real
time, a helper thread advances one tick and logs where the main thread was: a "fallback tick" means a wait without a
hook, so the run is not deterministic, and the network treats it as a failure. Three runs of a script give identical
traces on one build; `race.txt` takes about 1.6 s of real time for about 30 s of game time.

### Building

```
HEADLESS=1 bash tools/build.sh             # build/headless-sdl
HEADLESS=1 FAST=1 bash tools/build.sh      # the same, recompiling only what changed (Ninja)
```

`headless_check.py` builds what it needs (with `FAST=1`) unless `--no-build` is given. The other builds: `X87=1
HEADLESS=1` → `build/x87-headless-sdl` (the x87 verification build, `-mno-sse`, `-O0`, headless only); `GCC=1
HEADLESS=1` → `build/gcc-headless-sdl`; on Linux `build/linux-headless-sdl` and `build/linux-gcc-headless-sdl` (from
Git Bash, `LINUX=1` runs the build in the WSL); `ARM64=1 LINUX=1 HEADLESS=1` → `build/linux-arm64-headless-sdl`.

### Running one script

```
python -I tools/headless_run.py tests/headless/race.txt
python -I tools/headless_run.py tests/headless/race.txt --det --trace race.trace
```

`tools/headless_run.py` copies the executable into the sandbox as `nfs4_sdl_h.exe` (`nfs4_sdl_h` on Linux), runs
it there with `NFS4H_SCRIPT=<script>`, waits, and prints the exit code and the logs (`nfs4_headless.log`,
`nullthrash.log`, `nfs4_fault.log` of faults). Without `--det` the run uses the real clock and is not deterministic.
Main options:

- `--det`: the deterministic clock. `--trace <file>` copies the per-tick trace to a file.
- `--channels <letters>`: the trace channels to write (default all); `--fine`: the hash channels (R, A) once per
  virtual tick instead of per 32 ticks, to find the frame of a difference (compare it with a `--fine` run of the
  reference build).
- `--wav <file>`: also write the audio the game mixed; `--no-sound`: sound off (no channel A).
- `--timeout <s>` (watchdog, default 300); `--ini "Key=Value;Key=Value"` (`[NFS4]` overrides, also `NFS4H_INI`);
  `--exe <path>`; `--game <dir>` (overrides `game_dir`).
- `--build clang|gcc|x87|linux|linux-gcc|linux-arm64`: which build's executable to run (default `clang`, or `linux`
  when started on Linux). Started on Windows with a Linux build, the command is forwarded to the WSL (`tools/wsl.py`).
- `--savedata <NAME>`: start from the snapshot with the layer `tests/headless/savedata-<NAME>` over it (or a
  `#! savedata NAME` line in the script); `--keep-save`, `--real`: see section 2.
- `--record`, `--watch`, `--sdl`: the visible modes (sections 4 and 11).

Exit codes of the game under a script: 0 for a clean exit, 3 for a failed wait (`FAIL` in the log, with a thread dump),
124 for the watchdog.

## 4. Scripts

A script is a text file, one command per line. `#` starts a comment at the start of a line or before a blank (so `#3`
is an argument). The full list of commands, with their semantics, is the comment at the top of
`src/headless/headless.c`; the groups are:

- **Time:** `wait <ms>` (virtual with `--det`), `waitticks <n>` (n ticks of the 128 Hz clock).
- **Keys:** `key <name> [count]` (press 60 ms, release 40 ms), `down`, `up`, `char`, `hold <name> <ms>`,
  `holdsim <name> <n>` (hold for n simulation ticks; a race runs at 64 per second, independent of the machine). Key
  names: `enter esc space tab backspace up down left right pgup pgdn home end insert delete shift ctrl alt f1..f12`,
  `a..z`, `0..9`, or a virtual key number `0xNN`.
- **Menu navigation by name:**
  - `focus <target>` puts the mouse on an entry of the current screen, where the arrow keys would put it, and waits
    until the menu's own hover selects it. The target is a prefix of a name of the entry's codelink, `#index`, or
    `>screen` (the screen the button leads to). `click <target>` is `focus` plus Enter. `answer <n>` does the same for
    button n of the open dialog and logs the button's text. They fail (exit code 3) for a target that is `not found`
    or `not selectable`, a dialog that is up or missing, or a selection that does not settle.
  - `select <codelink> [n] [key]` and `selectidx <i> [n] [key]` press a key until the selected entry matches (the
    older way, still used). `waitmenu <screen> [ms]` waits for a screen to be current with its selection still for
    300 ms. `dismissui [key]` and `waitui [off]` handle frontend dialogs.
- **Race:** `waitrace [ms]`, `waitsim <n> [ms]` (n more simulation ticks), `atsim <n> [ms]` (until the simulation tick
  reaches n), `waitover [ms]`, `waitreplay [ms]` (the replay of a finished race plays), `seed <n>` (the race's random
  seed), `autodrive <0|1|2>` (section 9).
- **Control:** `log <text>`, `close` (WM_CLOSE: the game's abrupt exit path), `kill <code>`, `dump` (log every thread's
  instruction pointer and stack), `end`.

A wait that times out, or a select that does not find its entry, is a failure: `FAIL` in the log, a thread dump and
exit code 3.

**Directives** at the top of a script, as `#! <name> <value>` lines (read by `headless_check.py` and
`headless_run.py`; an unknown directive is an error):

- `#! ini Key=Value;Key=Value`: `[NFS4]` overrides for the run.
- `#! env NAME=Value;NAME=Value`: environment of the run (for example `NFS4H_MMX=0`, the non-MMX code paths).
- `#! timeout 300`: the watchdog of the run in seconds (default 120 in the network).
- `#! channels MC`: the channels the script writes and checks (default all).
- `#! savedata NAME`: start from the snapshot with the layer `tests/headless/savedata-NAME`.
- `#! tol C=0.001`: tolerance for numbers in the lines of that channel (default exact). No script uses one: every
  difference that appeared was fixed at its cause.

### The scripts in `tests/headless`

The 25 scripts of the network (`SCRIPTS` in `tools/headless_check.py`), each with a reference in both `ref-sse/` and
`ref/`:

- Single race: `race` (the whole loop: menus, race, pause, quit), `race_quick` (leaves from the pause straight to the
  system), `race_nommx` (`race_quick` with `NFS4H_MMX=0`: the non-MMX mixer kernels), `race_auto` (driven to the finish
  by the autopilot, then the replay), `race_snow` (snow track, weather, camera), `race_options` (track, laps, night,
  weather, opponents, assists, restart).
- Other modes, driven by the autopilot to the end of the first race: `tournament`, `knockout` (it does not go on to
  the next round, which depends on a result that differs between float builds), `pursuit_auto`, `pursuit_getaway`,
  `pursuit_timetrap` (Hot Pursuit with the player as the racer); `pursuit_cop` is Hot Pursuit as a cop, short, without
  the autopilot.
- Career: `career` (short run of the snapshot's profile), `career_auto` (first race to the finish, saved),
  `career_screens` (standings, trophies, abandoning a circuit, a new profile), `garage` (the `garage` layer).
- Menus and screens: `boot_movies` (opening movies on, MAD decoding into the 2D buffer), `options`, `opt_controls`,
  `opt_display`, `loadsave` (replays the snapshot's saved replay), `save_names` (names typed into dialogs and the files
  they write, channel F), `car_screens` (credits, transmission, colours, tuning, compare, showcase), `testdrive`
  (showcase, slides, a test drive), `split` (split screen; only car 1 is driven, there is no DirectInput in headless).

Files in `tests/headless` that are **not** part of the network: `boot.txt` (start, sit on the main menu, close the
window), `explore.txt` (walk down the main menu logging each selection), `rec1.txt` (the first recording, made by the
record mode), and `focus/` (the proofs of `focus`/`click`/`answer`: `proof.txt` and the failure cases
`err_disabled.txt`, `err_missing.txt`, `err_nobuttons.txt`, `err_nodialog.txt`).

### Writing and recording a script

- **Record:** `python -I tools/headless_run.py --record <out.txt>` runs the game visible and as usual, with none of the
  headless substitutions, and writes the keys that reach the window as a script: `down`/`up` with the real intervals,
  `waitmenu` at screen changes, `waitrace` at the start of a race; selections go in as comments. Keyboard only; close
  the game from its menu, and run `hang_watch.py` beside it (section 11). A recorded script is a starting point: keys are
  stamped with the tick they arrived on, not the tick the simulation consumed them, so a long recorded race does not
  reproduce exactly.
- **Watch:** `headless_run.py <script> --watch` plays a script on the visible game; the player's first Esc cancels
  the script (and does not reach the game) and the player goes on alone.
- **Write by hand with `focus`/`click`/`answer`:** run the draft with `--det`, read the `FAIL`, and fix the targets
  reported `not selectable` (each screen has its own, depending on the mode and profile). `answer <n>` logs the text of
  the dialog's buttons, which is how to discover them (the monitor samples every 20 ms of real time and can miss short
  dialogs). Buttons with a list (`arrowtab`/`blist`) change value with Enter; a cascade opens with Enter, the arrow
  chooses, Enter closes; lists (`droplist`) and sliders take the arrows after `focus`. In the key list of the controls
  screen the row follows the cursor's height (`focus #0` is the middle, row 9), and a key bound to another action leaves
  that action unbound and disables `done`.
- Wait on game state (`waitmenu`, `waitrace`, `waitsim`, `waitui`), never on fixed real-time waits.
- A new script enters the network only if it executes code no other script executes (section 8), has references made
  with `--update` (section 5) in both folders, and passes in every build that runs it.

## 5. Traces and channels

The headless exe writes a trace (`NFS4H_TRACE`, default `nfs4_trace.txt`), one line per event, in the form
`<channel> <virtual tick> <g_ticks> ...`. The trace is written by the main thread. Each channel is compared on its own,
and a failure shows the first differing lines of each channel that differs, so the area of a regression is visible at
once.

- **`M`: menu and player.** The frontend screen, selection and dialog, plus, in a race, the simulation tick, end of
  race, lap, track node, speed and position of the player's car. One line on every tick in which something changed.
- **`C`: cars.** Every car of the race: id, lap, node, race position, state, speed and x/y/z. Every 16 simulation
  ticks.
- **`R`: render.** A hash of what the game handed to the null THRASH driver, in four parts: vertices, textures, the 2D
  buffer and states. Per window of 32 ticks (a quarter second).
- **`A`: audio.** The audio mixed by the null sound driver: frames, sum of the absolute sample values, and a hash. Per
  window of 32 ticks.
- **`F`: saved files.** The md5 of every file of the sandbox's `SaveData` that the run changed, written at the end by
  `headless_run.py`. The SDL build's own `config_sdl.dat` shows as `config.dat`.

The channels to write can be chosen with `NFS4H_CHANNELS`, `--channels` (on `headless_run.py` and `headless_check.py`)
or `#! channels` in a script. Probes of the null driver for finding a difference: `NULLTHRASH_FRAMELOG=<file>` (counts
and hashes per frame) and `NULLTHRASH_CALLFRAME=<n>` (every call and vertex of frame n, written to `<file>.calls`).

### The references

- **`tests/headless/ref-sse/`**: the reference traces of the **product** (x86-64 with SSE). The Clang build, the GCC
  build, and the Linux and ARM64 builds are all compared against these, exactly.
- **`tests/headless/ref/`**: the references of the **x87 verification build**. They were inherited from the old i686
  build, which was proved equal to the original, and are **frozen** (only the text of the floats changed once, in spec
  A06). They are the exact link with the original's floating-point behaviour.

Why two sets: the original computes with the x87 FPU and the product with SSE, which differ at the last digit. Against
the x87 references the SSE build differs first in channel R (vertex hashes, from matrix arithmetic) and hundreds of ticks
later in the last digit of a car's position; the end of long AI races changes (in `knockout` the player is eliminated
with SSE and goes through with x87). The SSE references were accepted on three proofs: the x87 build matching `ref/` on
every script, the GCC SSE build giving traces identical to the Clang SSE ones, and a played test of the product.

- **The x87 tells logic from float.** When the SSE network differs after a change, run the x87 network. If the x87
  still matches `ref/`, the difference is only float; if it fails too, the logic changed. That is why the x87 runs
  whenever game code changes.
- **`--update` needs a justification.** It rewrites the references from the current run. Use it only when the change
  is on purpose, and say why in the commit. For `ref/` (the x87), only with the x87 build showing the cause; the
  frozen set should not move because of a mere SSE difference.
- **References are exact.** All scripts compare with no tolerance. A reference that changes is a change in behaviour
  and should be explained, not absorbed.

## 6. Running the network

```
python -I tools/headless_check.py                       # the product (Clang): builds, runs all 25 scripts, compares
python -I tools/headless_check.py --no-build            # the executable already built
python -I tools/headless_check.py race.txt split.txt    # only these scripts
python -I tools/headless_check.py --channels M race.txt # only channel M of that script
python -I tools/headless_check.py --skip C              # all channels but C
python -I tools/headless_check.py --update              # write the traces of this run as the new references
python -I tools/headless_check.py --build x87           # the x87 build against tests/headless/ref
python -I tools/headless_check.py --build gcc           # the GCC build against ref-sse
python -I tools/headless_check.py --build linux         # Linux (Clang), in the WSL, against ref-sse
python -I tools/headless_check.py --build linux-gcc     # Linux (GCC)
python -I tools/headless_check.py --build linux-arm64   # ARM64 by QEMU, in the WSL, against ref-sse
python -I tools/headless_check.py --stress 10           # stress mode (section 9)
```

For each script the check runs `headless_run.py --det` with the script's directives, then compares the trace with the
reference. A script passes only if:

- the game exits with code 0 and shows no abort message box (a crash can still exit 0; the check fails that too);
- there was no fallback tick of the clock;
- no aio request was left unfinished;
- no stream probe line (`probe: stream ... corrupt|stalled`) was logged;
- every selected channel equals the reference.

Output per script is `ok`, `FAIL` with the first differing lines of each channel, or `ref` (with `--update`). The
failed run's output stays in `build/headless-fails/`. The exit code is 0 when all is equal, 1 for a difference or a
failed run, 2 for a setup problem (for example the snapshot is missing or does not match its list).

Notes on the options: `--update` writes whole references, so it cannot be combined with `--channels`, `--skip` or
`--stress`; `--tol "C=0.001 M=0.01"` adds tolerances (the network uses none); `--stress N`, `--stress-pct` and
`--stress-seed` are section 9.

A check builds once and then runs up to 8 scripts at the same time, a third of the processors at most, each in a sandbox
of its own (`build/game-sandbox-j1`...; `--jobs N` changes it, `--jobs 1` is one by one; the stress mode always is).

**Do not run more games than the machine has processors.** Overloaded, a script that goes through the menus (`car_screens`,
`race_options`) comes out one tick off now and then, on channels `M`, `R` and `A` from some line on: a race between
threads of the headless mode that also happens in the builds before spec A13, seen in 8 of 108 runs with 24 games on 24
processors and in none of 96 with 8 or 16. Run the script alone before blaming a change.

**Start one check that builds at a time.** Its build regenerates `nfs4_funcs.h` when a signature changed, and the Linux
one does so in the same source tree. With everything built, checks of different builds can run at the same time with
`--no-build`, their sandboxes having different names, as long as the processors are enough for all.

### Which build to run for which change

The criteria that a change must meet:

- The product, `build/sdl/nfs4_sdl.exe`, comes out **byte-for-byte identical** to the one before the change
  (compare the SHA-1), unless the change is on purpose.
- `headless_check.py` passes (all channels).
- **When game code changes**, also `--build x87`: the x87 says whether a difference of the SSE build is logic or only
  float. When code changes on purpose, the network is the guarantee of behaviour; a reference changed with `--update`
  needs a justification (for `ref/`, only with the x87 showing the cause).
- **When the change touches floats, x87 or compiler behaviour**, also `--build gcc`, the cross-check against `ref-sse`.
- **When the change touches the platform, the game's libc, types or headers**, also `--build linux` (and `linux-gcc`
  when it touches the compiler), against the same `ref-sse`, with no references of its own. A new `long` in a
  declaration fails the build (`tools/lp64_check.py`: `long` has 8 bytes on Linux).
- **When the change touches threads, float-to-integer conversion, signals or `cc.h`**, also `--build linux-arm64`.
- Pointer-to-integer conversions are `-Werror` in the build itself.
- `python -I tools/ptr64_scan.py check` with nothing pending when the change touches pointers, game objects or the
  data block.

## 7. Linux and ARM64

The Linux builds run the same network against the same `ref-sse`, with no references of their own, on Clang and GCC. On
Windows they run in the WSL.

- **Environment:** the WSL is Ubuntu with the toolchain from apt (Clang and lld, GCC, CMake, Ninja, `libsdl3-dev`,
  gdb). The WSL reads the same source tree; git runs only on Windows.
- **Game copy:** `python -I tools/linux_game.py` copies the game folder to `~/nfs4hs` on the Linux file system (names
  are case-sensitive there). It refreshes only what changed (size and date), `--check` only lists differences, our
  executables and logs are left out, and the copy is read-only for the tests. The sandbox is `~/nfs4hs-sandbox`, with
  symbolic links to the copy's folders.
- **Builds and runs:** `LINUX=1 bash tools/build.sh` (with `HEADLESS=1`, `GCC=1` as above) gives `build/linux-sdl`,
  `build/linux-headless-sdl`, `build/linux-gcc-*`. `headless_run.py` and `headless_check.py` take `--build
  linux|linux-gcc|linux-arm64`; started on Windows they hand the command to the WSL's `python3` (`tools/wsl.py`). The
  run uses `SDL_VIDEO_DRIVER=offscreen` and `SDL_AUDIO_DRIVER=dummy`.
- **Hang dumps** go through gdb (`tools/debug/thread_dump_gdb.py`); the executable calls `prctl(PR_SET_PTRACER_ANY)` so
  gdb can attach under `ptrace_scope` 1. The executable is a PIE loaded above 4 GB: the headless reserves the free
  address space below 4 GB and logs the run's base (`image base`), which `headless_run.py` adds to the map's addresses.
- **ARM64:** the same network passes under QEMU.
  - `bash tools/linux/arm64_env.sh` (in the WSL) sets up `~/nfs4-arm64` with the Ubuntu ARM64 libraries (`sysroot/`)
    and `qemu-aarch64` (`host/`), without `sudo` and without changing apt; `FORCE=1` redoes it. Run a program with
    `~/nfs4-arm64/qemu <program>`.
  - Build: `ARM64=1 LINUX=1 bash tools/build.sh` (cross Clang, `cmake/linux-arm64-clang.cmake`) →
    `build/linux-arm64-sdl`, and with `HEADLESS=1` `build/linux-arm64-headless-sdl`. Clang only, no x87. Check:
    `python -I tools/headless_check.py --build linux-arm64`, about 10 minutes. The unit tests run there too
    (`ARM64=1 bash tools/test_cc.sh` and the others).
  - **Slowness factor:** `headless_run.py` sets `NFS4H_SLOW=20` for this build. It multiplies every real-time limit of
    the headless (the watchdog, the clock's 2 s fallback, the 5 s aio wait); setting `NFS4H_SLOW` overrides it (capped
    at 100).
  - QEMU does not show memory-ordering errors (an x86 PC orders more strictly than ARM), has no `process_vm_readv`, and
    gdb does not work for an emulated process.
- **What depends on the processor:** `cpuid` (a fixed processor with MMX, SSE and SSE2 on ARM64), signal registers
  (`plat_sigctx.h`), the size of `pthread_mutex_t`. Float-to-integer conversions that can be NaN or out of range use
  `cc_ftoi`/`cc_ftoi64` (ARM saturates where x86 gives 0x80000000), and data passed between threads by an unlocked
  flag uses `MEM_PUBLISH()`/`MEM_CONSUME()` (`plat_cc.h`).
- **A pitfall:** in Git Bash, a `/dev/null` argument passed on to the WSL turns into `nul` and creates a file with that
  name at the root.

## 8. Coverage

`python -I tools/coverage.py --build` measures which code of the game (`src/game`) the scripts of the network run.

- It builds an instrumented headless executable in `build/cov-headless-sdl` (Clang source-based coverage on the game
  code only; the product and the network's builds are untouched), runs every script of the network on it with its
  directives, checks each trace against `ref-sse` so the coverage is that of the same run, and writes
  `build/coverage/report.md` (totals, per segment, per script with its run time and the functions, regions and lines
  **only that script** executes, and the largest dead functions) and `build/coverage/functions.tsv` (every function of
  `src/game` with segment, name, address, regions, lines, runs and scripts).
- Without `--build` it uses the executable already built; `--report-only` rebuilds only the report from the profiles of
  the last run; script names limit the run.
- `NFS4_COVERAGE` makes the headless write its profile before the process ends, so a probe script that ends in `kill`
  or a failure also leaves coverage. Profiles are `build/coverage/prof/<script>.profdata`; per-line counts come from
  `llvm-cov show` on `build/cov-headless-sdl/nfs4_sdl.exe` with `-instr-profile=<that file>`.
- The reading threads (`stream`, `aio`, `elist`) run outside the deterministic clock, so region counts vary by about ±2
  between runs; function and line counts do not.

**The rule for new scripts (spec A09, D9):** a new script enters the network only if it executes code that the other
scripts do not execute, and the coverage report is how that is measured. The 25 scripts reach about 60% of the
functions and 69% of the lines of `src/game`.

## 9. Stress mode, the autopilot and races from the command line

### Stress mode (spec A01)

```
python -I tools/headless_check.py --stress 15 --stress-pct 50
```

Stress mode looks for thread races. It runs N rounds of the scripts that use streams (`boot_movies`, `split`, `career`,
`race`, or the scripts named) on each build, with its own seed per round (`--stress-seed`, default 1) and a share of
perturbed points (`--stress-pct`, default 10).

- Each round sets `NFS4H_STRESS=<seed>,<percent>`. The headless then perturbs the order of the threads after each aio
  request (callback included) and each `LeaveCriticalSection` of the game: `SwitchToThread`, `Sleep(0)`, a short busy
  wait or, only on the worker, `Sleep(1)`. In the SDL build the hook is `sdlt_hook_cs_leave` in `sdl_thread.c`, which
  exists only in the headless build.
- With the virtual clock a game without a race gives the reference trace with or without the stress, so the criteria
  of the network apply: exit code, fallback tick, an aio that does not finish, a differing channel, an abort message
  box. A per-tick invariant (`hl_stream_check`) checks the stream ring; a `probe: stream ... corrupt|stalled` line fails
  the round, and the log then also holds the state of each stream, the last 400 stream events and the thread priorities.
- `HL_STRESS_POINT()` is a stress point in game code inside a known race window (empty outside the headless). The
  report gives the failure rate per script and build; each failure's output and trace go to `build/headless-fails/`
  with the seed in the name. The seed fixes the sequence of decisions but not which thread meets which, so a failure
  does not always repeat from its seed.

### The autopilot (spec A02)

The game's own AI can drive the player's car to the finish line, so scripts can cover the end of a race, the replay,
the results and the career or tournament that follows (`src/runtime/autodrive.c`; headless and SDL builds only, never
in a network game).

- In a script: `autodrive <0|1|2>`. `0` is off; `2` is the useful mode: the AI plans and a controller drives through
  the player's input ring, on the player's own physics; `1` makes the player's car an AI racer (takes effect when a race
  loads). `NFS4H_AUTODRIVE` sets the mode at start; in the SDL build `[SDL] AutoDrive` and the Pause/Break key do.
- Scripts that use it: `race_auto`, `career_auto`, `tournament`, `knockout`, `pursuit_auto`, `pursuit_getaway`,
  `pursuit_timetrap`; they wait for the end of the race (`waitover`), then the replay (`waitreplay`), and leave
  through the pause menu. Its parameters can be changed without a rebuild with `"name=value;..."` in
  `NFS4H_AUTODRIVE_TUNE` (headless) or `[SDL] AutoDriveTune`.
- It is not a driving test (it does not brake before curves for the player's physics, nor shift manually): it exists to
  get the game through a whole race the same way every time.

### A race from the command line (spec A13)

The game, visible or headless, starts straight in a race with `--race` (`src/runtime/quickrace.c`). It is the short way
to a track, a car or a place where something is wrong:

```bash
nfs4_sdl.exe --list                       # the tracks and the cars
nfs4_sdl.exe --race --track Snowy --car LDIA --night --weather
nfs4_sdl.exe --race --track Hills --opponents 0 --node 420 --camera chase
nfs4_sdl.exe --race --pursuit classic --track Hometown --car PDIA
```

`--help` lists every option. Run the game from its folder. For the headless build, the arguments go after `--`, and no
script is needed:

```bash
python -I tools/headless_run.py --det -- --race --track Uk --auto --laps 1 --summary build/r.json --exit
python -I tools/headless_run.py --det --driver builtin -- --race --track Uk --node 300 --camera near --auto \
    --ticks 800 --shot 700:build/a.png --shot 790:build/b.png --exit
python -I tools/headless_run.py my_script.txt --det -- --race --track Uk      # a script for the race itself
```

- **What is not given has a fixed default** (Hills, car 14, 2 laps, 7 opponents of class AA, seed 1, automatic gears, the
  tuning the car comes with), not the last choice in the menus: the same command makes the same race for everybody.
  Controls, cameras, video and sound are the player's.
- **It leaves nothing behind.** Until the menus open, the race writes neither the options nor the records and unlocks, and
  then the player's choices are back. `replay.rp4` and `ghost.gst` are written as after any race. With `--exit` the game
  ends with the race; without it, the replay, the results and the menus follow.
- **Places on the track** are nodes: `--node N` puts the player there, the grid around it. The headless log and the
  summary give the node of a car.
- **Ticks** are those of the simulation, 64 a second; the start lights take the first 512 (320 in the
  getaway). `--ticks N` ends the race there, `--shot TICK:FILE` saves the first frame drawn from that tick on (only the
  built-in video driver draws: `--driver builtin` in the headless build).
- **`--summary FILE`** is JSON: how the race ended (`finished`, `quit`, `ticks`), the tick, the options and every car with
  its place, state (0 racing, 1 out, 2 eliminated, 3 finished, 4 wrecked, 7 caught), lap, node, position, speed and lap
  times in ticks (without the start lights). The file is empty while the race runs: still empty at the
  end means a crash.
- **Exit codes:** 2 for a wrong argument (with a message, never a window), 3 for a file that could not be written, 4 when
  the game stopped with its abort message (a crash or a fatal error; without `--race` it is 0, as in the original).
- With the deterministic clock and the same build, two runs give the same summary and the same images.

`tools/race_sweep.py` runs many of them, 8 at a time, and reports crashes, hangs, faults and cars that end up nowhere
(38 races, the 19 tracks in both directions, in about 10 s):

```bash
python -I tools/race_sweep.py
python -I tools/race_sweep.py --tracks Hills --cars all
python -I tools/race_sweep.py --options "--pursuit classic" "--split --night"
```

## 10. Unit tests

The unit tests live in `tests/unit`, built by CMake: `tests/unit/unit_tests.cmake` is included by `CMakeLists.txt`
with `-DNFS4_UNIT_TESTS=ON` instead of the game, with the flags of the game and of the platform. Each `tools/test_*.sh`
configures a CMake tree through `tools/unit_build.sh` (`build/unit/cmake-clang`, `cmake-gcc` or `cmake-x87`), builds
its target into `build/unit/<test>/` and runs it. Sources are in `tests/unit/src/`; outputs frozen from the original
compiler's builds are in `tests/unit/ref/`. Each script exits with 0 when everything passes.

- **Compiler layer (`tools/test_cc.sh`):** every helper of `src/include/cc.h` with fixed inputs, under the control
  words the game uses, with the flags of the game (`-O0`) and of the platform (`-O2`), by Clang, GCC and the x87
  build. The output must match the frozen one line by line: `tests/unit/ref/cc.txt` (x87) and `cc-sse.txt` (product;
  they differ only in the copy of a signaling NaN).
- **The game's libc (`tools/test_libc.sh`):** `src/runtime/nfs4_libc.c` against plain definitions (`strstr`,
  `strncmp`) and the digests frozen in `tests/unit/ref/libc.txt` (`qsort`, `stricmp`, `strupr`, `itoa`, `sprintf`...).
- **The system's libc and libm (`tests/unit/src/libc_cmp.c`, target `libc_cmp`):** the numbers the game asks of
  `sprintf`, `sscanf`, `strtod`, `exp`, `acos`, `tan`, `floor`, `ceil` on frozen inputs, with digests in
  `tests/unit/ref/libc_cmp*.digest`. The script that checks them is not part of this repository.
- **Exception guard (`tools/test_sdl_exc.sh`):** an access violation reaches the report once with its code and address;
  a handled exception does not; a breakpoint is reported as one; a report returning -1 continues; nested guards.
  Frozen in `tests/unit/ref/sdl_exc.txt`. Run it without a debugger.
- **Platform against Win32 (differential):** `tools/test_sdl_file.sh` (`sdl_file.c` against the Win32 file calls: open
  dispositions, reads and writes past the end, truncation, mappings, the null device, folders), `tools/test_sdl_ini.sh`
  (`sdl_ini.c` against `GetPrivateProfile*`, on edge cases and every key of the game's own ini files when `game_dir`
  is set), `tools/test_sdl_net.sh` (`sdl_net.c` against winsock on loopback: TCP, `select`, the game's length prefix,
  UDP, errors; the frozen trace `tests/unit/ref/sdl_net.txt` is the contract on both systems, `SDLNET_VERBOSE=1`
  prints it), and `tools/test_sdl_path.sh` (paths outside Windows: backslash to slash, drive removed, case-insensitive
  lookup, the text mode of `nfs4_fopen`; Linux only).
- **Texture packs (`tools/test_sdl_texpack.sh`):** `sdl_texpack.c`: the identity of a texture, `pack.ini` (valid, broken and
  hostile: paths that leave the pack), the images known by their names, the order of the packs and the reading of the images.
- **Making a texture pack (`python -I tools/test_texpack.py`):** `texpack.py` on images made by the test, with small programs
  in the place of the upscalers: the methods, what is made again, and every mistake it has to tell.
- **Type layouts (`tools/test_types.sh`):** regenerates `nfs4_types.h` and `nfs4_types_check.c` from the type tables
  and compiles them with the game's flags; the build fails if a struct size or field offset differs (static asserts).
- **`ptr64.h` macros (`tools/test_ptr64.sh`):** `PSLOT`, `PFIELD`, `PSLOTN` and `PSIZE` agree with each other, with the
  container of an embedded type and across a family sharing a block, and every slot lies past the i686 body.

On Linux the scripts use the two compilers of the system, with no x87. Checks that run at the end of `tools/build.sh`
and fail the build: `tools/libc_check.py`, `tools/nox87_check.py`, `tools/static_noasm_check.py`,
`tools/lp64_check.py`, `tools/clang_pe_check.py`.

## 11. Visible runs and hangs

Visible runs are for a person to play and to record scripts; they are not part of the network. Ask before opening the
visible game and before touching files of the game folder.

- **Always run `python -I tools/debug/hang_watch.py` beside a visible game.** A person cannot report a freeze without
  closing the game, so the dump must be automatic. It finds the game executable (`nfs4_sdl.exe`, or `nfs4_sdl_h.exe`
  in the sandbox) and, on a freeze, dumps every thread (instruction pointer and stack) and kills the game. The dump
  goes to `build/debug` (`--out`). `--pid N` watches that process, when several games run. A
  game stopped by the debugging server (section 12) is not a hang to it.
  - **Windows triggers**, whichever first: the window is "not responding" for `--hung` seconds (default 10); no CPU for
    `--idle` seconds (default 20); Ctrl+Alt+F12.
  - **Linux triggers:** the heartbeat of the window thread (a counter in `/dev/shm/nfs4_sdl.<pid>.beat`) stopped for
    `--hung` + 5 seconds; no CPU for `--idle` seconds; or Enter in the watcher's terminal (Wayland has no global
    hotkey). The dump goes through gdb; pass `--map <linked.map>` when the executable is a copy without its map.
  - Like the Windows one, the Linux watcher does not catch a frozen main thread while the window thread is alive.
    `NFS4SDL_TESTHANG=<s>` (outside Windows) freezes the window thread on purpose, to test the watcher.
- **On Linux**, `nfs4_sdl.sh --watch` of the Linux package (`tools/linux/`) opens the game with the watcher beside it
  (it needs `gdb`).
- **The options of a run by hand:** `headless_run.py --sdl` starts with those of the game folder
  (`SaveData/config_sdl.dat`: controls, video, volumes), which it only reads; `--keep-save` keeps those of the last run.
- **The product in the sandbox:** `python -I tools/headless_run.py --sdl --keep-save` runs the normal build
  (`build/sdl`) visibly in the sandbox with its built-in video driver (on Linux add `--build linux`, and run
  `hang_watch.py` with `--map build/linux-sdl/linked.map`). `--record` and `--watch` are visible runs too.
- A script that stalls writes its own thread dump when the watchdog fires; `tools/debug/eip.py <pid>` inspects a hung
  process from outside before it is killed.

## 12. The debugging server (spec A14)

A live session of the game for an agent, or for a script of your own: stop it at a tick or when a condition holds, read and
change its data by name, see the screen, press keys, go back in time, and find the first tick where two runs part. It
works on the headless build only; the product has none of it.

```bash
HEADLESS=1 FAST=1 bash tools/build.sh               # build/headless-sdl; also with X87=1 or GCC=1
python -I tools/debug/mcp_test.py                   # the tests: 13 cases, about 15 s (--build x87, --build gcc)
```

There are three layers:

- **The channel** (`src/headless/hl_debug.c`, whose header comment has its commands): with `headless_run.py --debug` the
  game listens on 127.0.0.1 instead of reading a script. It only stops, goes on, and reads and writes memory.
- **The client** (`tools/debug/gamelink.py`, class `Game`), with the names and types of the data (`gamedata.py`, from
  `symbols/` and the `linked.map` of the build).
- **The MCP server** (`tools/debug/mcp_server.py`): the client as tools for an agent. Claude Code finds it in `.mcp.json`
  and asks once to approve it. It needs only Python. It runs on Windows, with the builds of Windows.

### The tools

| Tool | What it does |
|---|---|
| `start` | a game with the arguments of section 9 (`--race ...`), stopped before its first tick; without arguments, in the menus |
| `run` | goes on for n ticks, or until conditions hold: `g_cars[0].speed_xz > 40`, `g_cars[0].lap changed` |
| `read`, `write`, `find` | the data by name; `find` searches the names, the old names, the notes and the fields |
| `cars` | place, lap, node, speed and position of every car |
| `command` | a command of the scripts (section 4): `click B01`, `key esc`, `holdsim up 128` |
| `screenshot` | the last frame presented |
| `rewind` | back to a tick of the race: plays the session again up to there |
| `compare` | runs two sessions to the first tick where they differ, and names what differs |
| `log`, `sessions`, `stop` | the logs (also of a game that crashed), what is open, the end |
| `attach`, `resume`, `wait`, `pause` | for a game in its window, below |

- **A game is stopped between two calls**, before a simulation tick or between two ticks of the clock. The clock is the
  deterministic one (section 3), so a session can be stopped for as long as needed and still be the same run.
- **Names:** `g_cars[0].pos[1]`, `g_car_ptrs_all[2]->perf` (a pointer is followed by `.` too), `DAT_007c4ce4` (an old
  name), `g_cam_active[0][0] as int[90]` for data without a good type (the last `[0]` is
  what the pointer points to).
- **Only what is there between two ticks can be seen.** A value that the game sets and clears within a tick never shows:
  `g_cars[0].impact_strength` is always 0 for a condition. Use one that stays: `g_cars[0].impact_pos[0] changed` stops at
  every hit.
- **An example,** "why does car 3 leave the road?": `start` with `--race --track Snowy --auto`, `run` until
  `g_cars[3].respawn_count changed`, `rewind` to some ticks before, `run` a few ticks at a time with `cars`, `read` and
  `screenshot`.
- **Did a change alter the race?** Keep the old `nfs4_sdl.exe` with its `linked.map` in a folder; `start` one session with
  `exe` and one without, `run` both to the same tick, and `compare` with scope `all`. A version from before the server
  has no channel.
- **Float or logic?** `compare` a `clang` and an `x87` session: they part in the last digits at once, so give a
  `tolerance`, or only some `fields` (`["pos"]`).
- What two equal runs have different in the data block (threads, dates of files, what is left on the stack) is left out
  of `compare`: the list `DIFFER` of `gamedata.py`, with the reasons.
- The sessions run in sandboxes of their own (`build/game-sandbox-mcp1`...), at most 8, and end with the server.

### In the window

A person plays and the agent looks. Ask before opening it (section 11). Either `start` with `window`, or start the game by
hand and use `attach`:

```bash
python -I tools/headless_run.py --debug --window -- --race --track Snowy --car LDIA
```

It is the game as usual, with the player's options, mouse, controllers and sound, in the sandbox. `resume` lets the
player play, with conditions if wanted; `wait` waits for them; `pause` stops it. While it is stopped its clock, sound and
rumble stand still, so the race goes on from the same point. When the server ends the game goes on, and `attach` can
take it again. There is no `rewind` or `compare` there: a person does not play the same race twice. The server runs
`hang_watch.py` beside it. `python -I tools/debug/mcp_test.py window` tests it on the screen.

### From Python

```python
import sys; sys.path.insert(0, 'tools/debug')
from gamelink import Game
with Game(['--race', '--track', 'Snowy', '--auto'], name='mine') as g:
    g.load_race()
    print(g.run(5000, until=['g_cars[0].speed_xz > 40']), g.read('g_cars[0].pos'))
```
