# nfs4

A decompilation of **Need for Speed: High Stakes** (PC, 1999; executable version 4.50 with the community Modern
Patch), recompiled from C into a native 64-bit game that plays like the original, on Windows and Linux.

<p align="center">
  <img src="docs/images/game-day.jpg" alt="The recompiled game: a daytime race seen from the cockpit" width="49%">
  <img src="docs/images/game-night.jpg" alt="The recompiled game: a night race in the rain" width="49%">
</p>

You need your own copy of the game. This repository holds no game assets: the executable it builds reads the models,
tracks, sounds and videos from an installed game folder.

## Status

- **The whole program is C source.** All 6,299 functions of the original executable (the game and the EA libraries
  linked into it) were recompiled, in 471 source files that follow the original link segments; 6,291 of them carry
  descriptive names. There is no assembly left and no part of the original executable is loaded at run time.
- **64-bit, on SDL3.** Windows x86-64 (Clang, with GCC as a cross-check) and Linux x86-64; Linux ARM64 builds and
  passes the tests under QEMU. Video, sound, input, files, threads and the network go through SDL3 and a built-in
  OpenGL video driver that replaces the old THRASH driver DLLs.
- **Plays like the original**: the career, tournaments, Hot Pursuit, test drive, the garage and LAN multiplayer over
  TCP/IP, which also talks to the original game.
- **Checked by a deterministic test network.** Scripted headless runs of the game are compared, trace by trace,
  against references; an x87 build of the same code reproduces the floating-point results of the original 32-bit
  game. See [docs/testing.md](docs/testing.md).
- Not done yet: macOS. Some annotations in `symbols/` and comments still point to the design specs of the project
  (`spec R09c D38`): [docs/history.md](docs/history.md) summarizes them.

## Quick start (Windows)

1. Install the toolchain under `ext/` as described in [BUILDING.md](BUILDING.md).
2. `bash tools/build.sh` (from Git Bash) builds `build/sdl/nfs4_sdl.exe` and `SDL3.dll`.
3. Copy `local.cfg.example` to `local.cfg` and set `game_dir` to your game folder.
4. `python -I tools/install_sdl.py` backs up your `SaveData` and copies the build into the game folder as
   `nfs4_sdl.exe`; run it from there.

To skip the menus, `nfs4_sdl.exe --race --track Snowy --car LDIA` starts straight in a race; `--help` lists the options
and `--list` the tracks and cars ([docs/testing.md](docs/testing.md), section 9).

Linux and ARM64: see [BUILDING.md](BUILDING.md).

## Repository layout

- `src/game/<area>/segNNN_slug.c`: the game (segments 000-182), in 10 areas (`frontend`, `ai`, `race`, `render`,
  `hud`, `audio`, `net`, `input`, `db`, `core`).
- `src/lib/<area>/`: the EA libraries linked into the game (segments 183-642): `plat`, `gfx`, `snd`, `net`, `video`,
  `math`, `rt`.
- `src/data/`: the data sections of the original executable, as one C struct with the original layout.
- `src/include/`: common headers; `platform/` the platform layer's, `data/` the generated ones.
- `src/platform/`: the SDL3 platform layer and the built-in video driver. `src/runtime/`: start-up, the game's own C
  library functions, the autopilot. `src/headless/`: the headless mode of the tests.
- `symbols/`: the hand-edited tables the build reads: function names and signatures (`names.tsv`), segment names
  (`segnames.tsv`), structs (`types/`), data names (`static/datasyms.tsv`), the 64-bit pointer slots (`ptr64/`).
- `tests/`: the headless scripts and reference traces, and the unit tests. `tools/`: build, generators, checks, test
  runners and debugging aids.
- `docs/`: [architecture](docs/architecture.md), [testing](docs/testing.md), [texture packs](docs/texture-packs.md),
  [history](docs/history.md), the
  [autopilot probe](docs/autodrive-probe.md) and, in `docs/platform/`, the contracts the platform layer implements:
  the THRASH video driver ([driver side](docs/platform/video-driver-contract.md),
  [game side](docs/platform/video-game-contract.md)), sound ([driver](docs/platform/sound-contract.md),
  [game](docs/platform/sound-game-contract.md), [plan](docs/platform/sound-plan.md)), the
  [timer](docs/platform/timer.md), [controllers](docs/platform/controllers.md),
  [mouse and keyboard](docs/platform/mouse-keyboard.md) and [rumble](docs/platform/rumble.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Coding agents read [AGENTS.md](AGENTS.md).

## Legal

Need for Speed and Need for Speed: High Stakes are trademarks of Electronic Arts Inc. This is a fan project for
preservation, study and interoperability, not affiliated with or endorsed by Electronic Arts. The original work of the
project is under the MIT License ([LICENSE](LICENSE)); [NOTICE](NOTICE) says which parts are derived from the original
executable and are not covered by it.
