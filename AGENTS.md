# AGENTS.md: instructions for coding agents

Guide for any agent (Claude Code, Codex and others) working in this repository. Humans: see
[CONTRIBUTING.md](CONTRIBUTING.md); everything there applies to agents too.

## Project

A decompilation of **Need for Speed: High Stakes** (PC, nfs4.exe 4.50 with the community Modern Patch), recompiled
from C into a 64-bit SDL3 game for Windows and Linux (x86-64, ARM64). The goal is **source that builds and runs like
the original**; prefer work that brings a working, portable build closer.

Read first: [README.md](README.md), [BUILDING.md](BUILDING.md), [docs/architecture.md](docs/architecture.md),
[docs/testing.md](docs/testing.md). References such as `spec R09c D38` in comments are explained in
[docs/history.md](docs/history.md).

## Fixed rules

- Generated files are never edited by hand: edit the source of truth and run its tool (CONTRIBUTING.md, "Sources of
  truth").
- **Ask before opening the game visibly** and before touching any file in the game folder (`game_dir` of
  `local.cfg`). Headless runs (`tools/headless_run.py`, `tools/headless_check.py`) run in a sandbox and need no
  confirmation.
- **Observe, do not guess:** when run-time behaviour is unclear, look at the running game with the `nfs4-debug` MCP
  server (docs/testing.md, section 12: stop at a tick or a condition, read the data by name, see the screen, compare two
  runs), record it, or add a log or a probe, instead of reasoning in circles.
- In a visible run, always start `python -I tools/debug/hang_watch.py` beside the game: a hang cannot be reported
  without closing the game, so the dump must be automatic (on Linux: `nfs4_sdl.sh --watch`, or `hang_watch.py` with
  `--map build/linux-sdl/linked.map`).
- Save work in the repository, never only in temporary folders. Never commit `build/`, `ext/`, `local.cfg`, logs or
  game files.
- Commit only when asked. Commits follow Conventional Commits (CONTRIBUTING.md, "Commits"), in English.

## Build and verification

```bash
bash tools/build.sh                    # the product: build/sdl/nfs4_sdl.exe + SDL3.dll (Clang x86-64, SSE, -O2)
HEADLESS=1 FAST=1 bash tools/build.sh  # the headless mode: build/headless-sdl
python -I tools/headless_check.py      # the product's network: the scripts against tests/headless/ref-sse
X87=1 HEADLESS=1 bash tools/build.sh   # the x87 verification build (-mno-sse, -O0): build/x87-headless-sdl
python -I tools/headless_check.py --build x87          # the exact network, against tests/headless/ref
GCC=1 bash tools/build.sh              # the GCC cross-check: build/gcc-sdl (HEADLESS=1: build/gcc-headless-sdl)
python -I tools/headless_check.py --build gcc          # against ref-sse
LINUX=1 bash tools/build.sh            # Linux, in the WSL: build/linux-sdl (HEADLESS=1, GCC=1 as above)
python -I tools/headless_check.py --build linux        # --build linux-gcc for GCC on Linux
ARM64=1 LINUX=1 bash tools/build.sh    # Linux ARM64 through QEMU: build/linux-arm64-sdl
python -I tools/headless_check.py --build linux-arm64  # slow (about 11 minutes)
python -I tools/race_sweep.py          # a short race on every track, both directions (10 s): crashes, hangs, lost cars
python -I tools/headless_run.py --det -- --race --track Uk --auto --ticks 900 --summary r.json --exit   # one race
                                       #   without the menus; --help after --, docs/testing.md section 9
python -I tools/coverage.py --build    # coverage of src/game by the network: build/coverage/report.md
```

Criteria of a change:

- `build/sdl/nfs4_sdl.exe` comes out **byte-identical** (compare the SHA-1) unless the change is meant to alter it.
  Renaming the executable does not alter it: never put the file's own name in the source.
- `headless_check.py` passes on every channel and, **when game code changes**, `--build x87` too. An `--update` of a
  reference needs a justification; in `tests/headless/ref/` only with the x87 build showing the cause. It runs up
  to 8 scripts at the same time, each in its own sandbox (`--jobs`; more games than processors give false
  differences of one tick); still start one `headless_check.py` at a time (each
  regenerates `nfs4_funcs.h`, the Linux one included).
- GCC when the change touches floats, x87 or compiler behaviour; Linux when it touches the platform, the game's libc,
  types or headers; ARM64 when it touches threads, float-to-int conversion, signals or `cc.h`.
- `python -I tools/ptr64_scan.py check` with nothing pending when the change touches pointers, game objects or the
  data block.
- A new headless script enters the network only if it runs code no other script runs (`coverage.py` measures it).

## Conventions and pitfalls

The full list is in [docs/architecture.md](docs/architecture.md). The ones that bite most often:

- **`__watcall`** (the convention of the original, Watcom 11): integers and pointers in EAX, EDX, EBX, ECX, the rest
  on the stack; floats always on the stack, returned in ST0; the callee preserves everything but EAX and the registers
  of its own parameters. It matters for reading the original; the recompiled code uses the compiler's convention. A
  prototype with a parameter too many or too few breaks the caller silently.
- **Line endings** are LF (`.gitattributes` has `* -text`). Windows Python writes CRLF in text mode: use
  `open(..., newline='')`. In Git Bash heredocs, `\0` and `\n` get lost.
- **The game's libc:** the game calls the system libc, except for its own functions declared in
  `src/include/nfs4_libc.h` (`nfs4_fopen` and the other path functions, `nfs4_rand`, `nfs4_qsort`, `nfs4_time`,
  `nfs4_stricmp`...); `tools/libc_check.py` flags a raw call. No `%ld`/`%lX`: the game's `long` is 32-bit.
- **`void` functions called through a pointer:** if the dispatcher uses the value (menu `cb_draw`/`cb_key`, uibind
  +0x18, dialogs, network vtables...), the original returned the EAX of the last call. Return the value of the final
  call and fix the signature in `symbols/names.tsv`.
- **Data by name:** `(uintptr_t)&name` when the address is needed as a number, read back with `(*(type *)(r))`; a
  function as a value is `(uintptr_t)name`. Never numeric addresses.
- **Pointers live in pointers:** never keep a pointer in an `int`. Objects keep the i686 layout and their pointer slots
  live in a separate block (`src/include/ptr64.h`): `PSLOT(T, p, 0xoff)`/`PFIELD` in a typed object,
  `PSLOT_DATA`/`NFS4_BLK`/`DPTR` in the data block, `PSLOT_BUF` in a buffer with a file layout; object sizes by
  `PSIZE(T)` or `sizeof`. Never read or write a pointer slot as `int` (the compiler does not complain and x86-64
  diverges); the address given to `PSLOT_DATA` steps like i686 (`(unsigned int *)p + k`). A fixed-layout place with a
  pointer is listed in `symbols/ptr64/slots.tsv`.
- **Inline asm only in `src/include/cc.h`**, and in the product only `cpuid`; the x87 asm lives in the `CC_X87` branch
  of the verification build. A new `cc.h` function needs both branches. No `lrint` (x87 in mingw): use `cc_fistp`.
- **24-bit precision:** the game simulates with the x87 at 24 bits; in the product `cc_prec24` makes the square root,
  `exp`, `acos` and the reciprocal of `cc_scale3_recip` round to `float`. Use the `cc.h` functions, never a raw `sqrt`
  in game code.
- **ARM64:** a float that may be NaN or out of range becomes an integer through `cc_ftoi`/`cc_ftoi64`. Data handed to
  another thread through an unlocked flag or pointer takes `MEM_PUBLISH()` before the flag is written and
  `MEM_CONSUME()` after it is read (`plat_cc.h`). Signal registers through `plat_sigctx.h`.
- **Source names:** `segNNN_slug.c` in a folder per area; find one with `python -I tools/segnames.py path NNN` (which
  also gives the path of a new file). To change a slug or a folder, edit `symbols/segnames.tsv` and run
  `segnames.py apply`.
- **No assembly files**, no `naked` functions: `tools/static_noasm_check.py` fails the build.
- **Original address:** the `/* 0xaddr */` comment on the line before a definition names the original function it
  represents; no tool reads it. Add it to a new function that corresponds to one of the original.
