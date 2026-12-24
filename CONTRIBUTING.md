# Contributing to nfs4

Thank you for your interest. The goal of the project is source code that builds and runs like the original game, and
stays portable. Naming, documenting and mapping are means to that end; prefer changes that bring a working, portable
build closer.

## Before you start

- Read [BUILDING.md](BUILDING.md), [docs/architecture.md](docs/architecture.md) and
  [docs/testing.md](docs/testing.md).
- Open an issue first for anything larger than a fix, so the approach can be agreed on.
- Never commit game files (from the game folder or `SaveData`), build output, logs or `local.cfg`.

## What a change must pass

1. **The product is byte-identical unless the change means to alter it.** Build `bash tools/build.sh` before and after
   and compare the SHA-1 of `build/sdl/nfs4_sdl.exe`. Builds are reproducible. When the change is meant to alter the
   executable, say why in the pull request.
2. **The headless network** (`python -I tools/headless_check.py`) passes on every channel. When game code changes, run
   the x87 build too (`X87=1 HEADLESS=1 bash tools/build.sh`, then `--build x87`): it tells a logic difference from a
   floating-point one. Updating a reference with `--update` needs a justification in the pull request; the x87
   references (`tests/headless/ref/`) change only with the x87 build showing the cause.
3. **More builds by kind of change:**
   - floating point, x87 or compiler behaviour: the GCC build (`GCC=1`, `--build gcc`);
   - the platform layer, the game's libc, types or headers: Linux (`--build linux`; `linux-gcc` when compiler behaviour
     is involved);
   - threads, float-to-int conversion, signals or `src/include/cc.h`: Linux ARM64 (`--build linux-arm64`).
4. **The checks at the end of the build** stay clean: no warning, no assembly, no `long` in a declaration, no raw call
   to one of the game's own libc functions, no x87 instruction in the product, no pointer/integer conversion.
5. `python -I tools/ptr64_scan.py check` has nothing pending when the change touches pointers, game objects or the
   data block.

Start one `headless_check.py` that builds at a time: its build regenerates `src/include/data/nfs4_funcs.h`. When many
tracks or cars may be affected, `python -I tools/race_sweep.py` runs a short race on each.

## Sources of truth

Some files are generated; edit their sources and run the tool:

- `symbols/names.tsv` (names and signatures) -> `src/include/data/nfs4_funcs.h` (`tools/gen_re.py`, run by the build);
- `symbols/types/*.tsv` (structs) -> `src/include/data/nfs4_types.h` (`tools/merge_types.py`);
- `symbols/static/datasyms.tsv` (data names) -> `src/include/data/nfs4_data.h` (`python -I tools/datasyms.py header`);
  renaming a data symbol also means editing `src/data/nfs4_data.c`, `nfs4_data_struct.h` and `nfs4_data_fields.h`;
- `symbols/segnames.tsv` (source file slugs and areas) -> the file names (`python -I tools/segnames.py apply`; `check`
  verifies).

## Code conventions

- C, compiled by Clang (GCC as a cross-check), 64-bit. Pointers are stored in pointers; game objects keep the i686
  layout and their pointer slots go through the `ptr64.h` macros (`PSLOT`, `PFIELD`, `PSLOT_DATA`...). See
  [docs/architecture.md](docs/architecture.md).
- Inline assembly only in `src/include/cc.h`; floating point through the `cc.h` functions (never a raw `sqrt` in game
  code); no `lrint`.
- The comment `/* 0xaddr */` on the line before a function definition gives the address of the original function it
  represents. Keep it, and add it to a new function that corresponds to one of the original.
- Refer to data by name (`(uintptr_t)&name` when the address is needed as a number), never by a numeric address.
- No `%ld`/`%lX` in formats: the game's `long` is 32-bit, Linux's is 64-bit.
- Line endings are LF everywhere (`.gitattributes`). Python scripts that write files use `newline=''`.

## Commits

Commits follow [Conventional Commits](https://www.conventionalcommits.org): `type(scope): summary`, in English, with
the types `feat`, `fix`, `refactor`, `perf`, `docs`, `build`, `test` and `chore`, and the area as scope (`render`,
`net`, `audio`, `platform`, `headless`, `tools`...). Example: `fix(net): keep the host's port when a player rejoins`.
Explain in the body what changed in behaviour and what was run to verify it (the networks, the SHA-1 of the product
when it changed on purpose).
